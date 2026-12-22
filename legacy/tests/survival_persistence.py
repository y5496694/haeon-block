"""Local save pressure, disconnects between ticks and atomic room recovery."""
import asyncio
from contextlib import asynccontextmanager
from hashlib import sha256
import json
from pathlib import Path
import sys
import tempfile
from threading import Event
from unittest.mock import patch

from aiohttp import ClientSession, web
from survival_combat import game, revision
from survival_server import Player, Server
from survival_vehicles import person, room
import survival


ALPHA, BETA = "35"*32, "72"*32


def uid(token):
    return sha256(bytes.fromhex(token)).hexdigest()[:24]


def seed(path):
    data = room({uid(ALPHA): person(5, 2), uid(BETA): person(7, 2)})
    path.write_text(json.dumps(data), encoding="utf8")


def headers(token):
    return {"X-Haeon-Profile": token, "X-Haeon-Window": "23"*12}


async def wait_for(condition):
    async with asyncio.timeout(3):
        while not condition():
            await asyncio.sleep(.004)


@asynccontextmanager
async def playing(server):
    runner = web.AppRunner(server.app(), access_log=None)
    await runner.setup()
    try:
        await web.TCPSite(runner, "127.0.0.1", 0).start()
        yield f"http://127.0.0.1:{runner.addresses[0][1]}"
    finally:
        await runner.cleanup()


async def delayed_disk(path):
    seed(path)
    old = path.read_bytes()
    save = survival.save_checkpoint
    release, busy = Event(), Event()
    frames = []

    def slow(file, data):
        assert not busy.is_set(), "parallel saves"
        busy.set()
        frames.append(data["frame"])
        try:
            assert release.wait(8), "the room waited for the disk"
            save(file, data)
        finally:
            busy.clear()

    server = Server(game, path, 3)
    a, other = Player("선장"), Player("승객")
    a.token = ALPHA
    with patch.object(survival, "save_checkpoint", slow):
        async with ClientSession() as session:
            async with playing(server) as url:
                async def poll(seq, **keys):
                    body = dict(revision=revision, input=dict(seq=seq, **keys))
                    async with session.post(url+"/survival", headers=headers(BETA), json=body) as r:
                        r.raise_for_status()
                        packet = await r.json()
                    assert packet["view"]["ack"] == seq
                    return packet["view"]

                try:
                    await asyncio.wait_for(a.join(session, url, revision), 3)
                    await wait_for(busy.is_set)
                    await poll(1, buttons=["Tab"])
                    await a.send(buttons=["Tab"])
                    assert a.view["state"]["bagOpen"]
                    await a.send(buttons=["Close"])
                    await poll(2, buttons=["Close"])
                    # Trigger multiple save requests while the first is still on disk.
                    for _ in range(2):
                        await other.join(session, url, revision)
                        await a.next(lambda: len(a.players) == 3)
                        await other.ws.close()
                        await a.next(lambda: len(a.players) == 2)
                    await poll(3, trade={"to": a.uid, "kind": -2, "qty": 17})
                    await a.next(lambda: bool(a.view["trade"]))
                    await a.send(trade={"ticket": a.view["trade"]["ticket"], "accept": True})
                    assert a.kit["tale"]["coins"] == 116
                    assert (await poll(4))["state"]["blockCoins"] == 82
                    assert len(frames) == 1 and server.frame > frames[0]+30 and path.read_bytes() == old
                    # Wait for the shutdown checkpoint to enter the pending slot.
                    server.stop.set()
                    await wait_for(lambda: server.pending and server.pending["frame"] == server.frame)
                    assert busy.is_set()
                finally:
                    release.set()
    if server.error:
        raise server.error
    saved = json.loads(path.read_text(encoding="utf8"))
    assert len(frames) == 2 and frames[-1] == saved["frame"] == server.frame
    assert set(saved["profiles"]) == {uid(ALPHA), uid(BETA), other.uid}
    retry = Server(game, path, 3)
    async with ClientSession() as session, playing(retry) as url:
        b = Player("항해사")
        b.token = BETA
        await a.join(session, url, revision)
        await b.join(session, url, revision)
        assert not a.view["trade"] and [p.kit["tale"]["coins"] for p in (a, b)] == [116, 82]
    assert retry.error is None
    print("Stalled save, mixed clients, merged checkpoints, final flush and restarted trade balances OK", frames)


async def reconnect(path):
    seed(path)
    pause, entered, release = asyncio.Event(), asyncio.Event(), asyncio.Event()

    class BetweenTicks(Server):
        async def step(self, inputs, count, persist):
            result = await super().step(inputs, count, persist)
            if pause.is_set():
                entered.set()
                await asyncio.wait_for(release.wait(), 4)
            return result

    server = BetweenTicks(game, path, 2)
    a, b = Player("여름"), Player("가을")
    a.token, b.token = ALPHA, BETA
    async with ClientSession() as session, playing(server) as url:
        await a.join(session, url, revision)
        await b.join(session, url, revision)
        await a.send(trade={"to": b.uid, "kind": -2, "qty": 11})
        await b.next(lambda: bool(b.view["trade"]))
        number = b.view["trade"]["ticket"]
        pause.set()
        await asyncio.wait_for(entered.wait(), 2)
        try:
            await a.ws.close()
            await wait_for(lambda: a.uid not in server.members)
            joined = asyncio.create_task(a.join(session, url, revision))
            await wait_for(lambda: a.uid in server.members)
            b.seq += 1
            await b.ws.send_json(dict(seq=b.seq, trade={"ticket": number, "accept": True}))
            await wait_for(lambda: server.members[b.uid].seq == b.seq)
        finally:
            release.set()
        await joined
        await b.next(lambda: b.view["ack"] == b.seq)
        assert not a.view["trade"] and not b.view["trade"]
        assert [p.kit["tale"]["coins"] for p in (a, b)] == [99, 99]
        await a.send(trade={"to": b.uid, "kind": -2, "qty": 11})
        await b.next(lambda: bool(b.view["trade"]))
        assert b.view["trade"]["ticket"] != number
        await b.send(trade={"ticket": b.view["trade"]["ticket"], "accept": True})
        await a.next(lambda: a.kit["tale"]["coins"] == 88)
        assert b.kit["tale"]["coins"] == 110
    assert server.error is None
    print("Same-tick reconnect cancels the old offer and permits a new one OK")


async def admission(path):
    seed(path)
    server = Server(game, path, 2)
    # Simulate two slow PC request bodies arriving while a browser joins.
    ready, release = asyncio.Event(), asyncio.Event()

    class Request:
        host = "127.0.0.1"

        def __init__(self, token):
            self.headers = headers(token)

        async def json(self):
            ready.set()
            await release.wait()
            return dict(revision=revision, input=dict(seq=1, buttons=["Tab"]))

    async with ClientSession() as session, playing(server) as url:
        other, a = Player("봄"), Player("겨울")
        a.token = ALPHA
        await other.join(session, url, revision)
        requests = []
        for token in (ALPHA, BETA):
            ready.clear()
            requests.append(asyncio.create_task(server.native(Request(token))))
            await ready.wait()
        await a.join(session, url, revision)
        release.set()
        taken, full = await asyncio.gather(*requests, return_exceptions=True)
        assert isinstance(taken, web.HTTPConflict) and isinstance(full, web.HTTPServiceUnavailable)
        await a.send(buttons=["Tab"])
        assert a.view["state"]["bagOpen"] and set(a.players) == {a.uid, other.uid}
    assert server.error is None
    print("Browser slot survives delayed PC requests, capacity and session identity OK")


async def failures(path):
    seed(path)
    old = path.read_bytes()
    before = set(path.parent.iterdir())
    try:
        survival.save_checkpoint(path, {"value": float("nan")})
        raise AssertionError("non-finite save")
    except ValueError:
        pass
    assert path.read_bytes() == old and set(path.parent.iterdir()) == before
    replace = survival.os.replace
    calls = []

    def read_lock(src, dest):
        calls.append(dest)
        if len(calls) < 3:
            raise PermissionError("temporary reader")
        replace(src, dest)

    with patch.object(survival.os, "replace", read_lock):
        survival.save_checkpoint(path, json.loads(old))
    assert len(calls) == 3 and set(path.parent.iterdir()) == before
    for final in (False, True):
        server = Server(game, path, 2)
        a = Player("정비사")
        a.token = ALPHA
        async with ClientSession() as session, playing(server) as url:
            await a.join(session, url, revision)
            await wait_for(lambda: server.saving and server.saving.done())
            await a.send(buttons=["Tab"])
            baseline = path.read_bytes()
            with patch.object(survival.os, "replace", side_effect=OSError("simulated disk full")):
                if final:
                    server.stop.set()
                else:
                    await a.ws.close()
                await wait_for(lambda: server.error)
                assert server.stop.is_set() and isinstance(server.error, survival.SaveError)
                assert "simulated disk full" in str(server.error)
            assert path.read_bytes() == baseline and set(path.parent.iterdir()) == before
    print("Transient read lock retries, bad data, disk full on disconnect or shutdown, previous save kept OK")


async def single_writer(path):
    async def refuse():
        try:
            async with playing(Server(game, path, 2)):
                raise AssertionError("second writer acquired the same save")
        except survival.SaveError as exc:
            assert str(path) in str(exc)

    first = Server(game, path, 2)
    a = Player("유성")
    async with ClientSession() as session:
        async with playing(first) as url:
            await refuse()  # Even before the first checkpoint exists.
            assert not path.exists()
            await a.join(session, url, revision)
            await wait_for(lambda: first.saving and first.saving.done())
            await refuse()  # Replacing the save must not release the lock.
            async with playing(Server(game, path.with_name("다른 월드.json"), 2)) as other:
                await Player("바다").join(session, other, revision)
            await a.send(buttons=["Tab"])
            assert a.view["state"]["bagOpen"]
        async with playing(Server(game, path, 2)) as released:
            b = Player("태양")
            await b.join(session, released, revision)
    assert set(json.loads(path.read_bytes())["profiles"]) == {a.uid, b.uid}
    print("Exclusive save before and after replacement, independent rooms and clean restart OK")


async def invalid_checkpoint(path):
    valid = room({uid(ALPHA): person(5, 2)})
    for damaged in (None, [], {}, dict(valid, profiles=[]), dict(valid, surfaces=[]),
                    dict(valid, profiles={uid(ALPHA): None}), dict(valid, surfaces={"1": None}),
                    dict(valid, surfaces={"8": valid["surfaces"]["0"]}), dict(valid, revision="old")):
        original = json.dumps(damaged).encode("utf8")
        path.write_bytes(original)
        try:
            async with playing(Server(game, path, 2)):
                raise AssertionError("malformed checkpoint accepted")
        except survival.SaveError as exc:
            assert str(path) in str(exc) and path.read_bytes() == original
    # Support the old profiles-only input and release locks after failed opens.
    del valid["surfaces"]
    path.write_text(json.dumps(valid), encoding="utf8")
    async with ClientSession() as session, playing(Server(game, path, 2)) as url:
        a = Player("은하")
        a.token = ALPHA
        await a.join(session, url, revision)
        assert a.kit["tale"]["coins"] == 99
    print("Malformed saves preserved, failed-open locks released, old roster-only save OK")


async def main(path):
    await single_writer(path.with_name("공유 월드.json"))
    await invalid_checkpoint(path.with_name("복구 시험.json"))
    await delayed_disk(path)
    await reconnect(path)
    await admission(path)
    await failures(path)


if __name__ == "__main__":
    with tempfile.TemporaryDirectory(dir=sys.argv[2]) as tmp:
        asyncio.run(main(Path(tmp)/"world.json"))
