"""Shared chest races, delayed menu input and simultaneous barter decisions."""
import asyncio
from hashlib import sha256
import json
from pathlib import Path
import sys
import tempfile

from aiohttp import ClientSession, web

from survival_combat import game, revision
from survival_server import Player, Server
from survival_vehicles import hud, kit, person, room, simulate, step
from survival_market import enter, press


def chest():
    data = room(dict(a=person(2.32, 4, angle=-17), b=person(3.68, 4, angle=-17)))
    world = data["surfaces"]["0"]["blocks"]
    world["parts"] = [dict(id="safe", kind="chest", at=[3, 6, 0])]
    world["playKit"]["ecology"] = dict(chests=dict(safe=dict(ironBar=13, goldBar=24)))
    return data


def storage(frame):
    return kit(frame["checkpoint"]["surfaces"]["0"])["ecology"]["chests"]["safe"]


def bag(frame, name):
    return kit(frame["views"][name])["stock"]


def tap(cell, stamp):
    return dict(**press(cell), bagStamp=stamp)


def balances(frame):
    return [hud(frame, player)["blockCoins"] for player in "ab"]


def vault():
    ready = step(a={}, b={})
    use = {"buttons": ["RMB"]}
    opened = step(a=use, b=use)
    same = step(a=press(60), b=press(60))
    _, view, race = simulate(chest(), ready, opened, same)
    old = hud(view, "b")["bagStamp"]
    assert old == view["frame"] and hud(view, "a")["makeKind0"] == hud(view, "b")["makeKind0"]
    assert bag(race, "a")["ironBar"] == 13 and bag(race, "b") == {"plank": 12}
    assert storage(race) == {"goldBar": 24} and "다시" in hud(race, "b")["craftNote"]
    # A delayed tap must not follow the row from iron to gold. An unrelated
    # deposit of planks into the same chest can still proceed.
    new = hud(race, "b")["bagStamp"]
    frames = simulate(chest(), ready, opened, step(a=tap(60, old), b={}),
                      step(b=tap(60, old), a={}), step(a={}, b=tap(60, new)), step(a={}, b=tap(1, old)))
    assert bag(frames[3], "b") == {"plank": 12} and storage(frames[3]) == {"goldBar": 24}
    assert storage(frames[4]) == {} and bag(frames[4], "b")["goldBar"] == 24
    assert storage(frames[5]) == {"plank": 1} and bag(frames[5], "b")["plank"] == 11
    restored, = simulate(frames[5]["checkpoint"], ready)
    assert storage(restored) == {"plank": 1} and bag(restored, "b") == bag(frames[5], "b")
    # After both parties choose single units, the same row can be used twice.
    shared = simulate(chest(), ready, opened, step(a=press(83), b=press(83)), same)[-1]
    assert storage(shared)["ironBar"] == 11 and all(bag(shared, p)["ironBar"] == 1 for p in "ab")
    moved = simulate(chest(), ready, opened, step(a=press(83), b={}), step(a=tap(60, old), b={}))[-1]
    assert storage(moved)["ironBar"] == 13
    print("Two withdrawals, old clients, independent rows, quantity change and restart OK")


def stale():
    data = room(dict(a=person(12, 20), b=person(14, 20)))
    frames = simulate(data, step(a={}, b={}), step(a=enter(), b={}), step(a=press(80), b={}),
                      step(a=tap(60, 12), b={}), step(a=tap(60, 18), b={}))
    assert hud(frames[1], "a")["shopOpen"] and hud(frames[2], "a")["selling"]
    assert bag(frames[3], "a")["plank"] == 12 and balances(frames[3]) == [99, 99]
    assert bag(frames[4], "a")["plank"] == 11 and balances(frames[4])[0] > 99
    data = chest()
    held = kit(data["profiles"]["b"])
    held.update(bar=["rifleKit"]+["@hand"]*8, stock=dict(rifleKit=1), equipped="rifleKit")
    toggle = step(a={}, b={"buttons": ["Tab"]})
    opened, closed, retry = simulate(data, toggle, toggle, step(a={}, b=tap(1, 6)))
    assert hud(opened, "b")["bagOpen"] and not hud(closed, "b")["bagOpen"]
    assert hud(retry, "b")["shots"] == 0
    print("Sale versus purchase, delayed inventory click after closing, no stray shot OK")


def trade():
    data = room(dict(a=person(1, 5), b=person(2.5, 5)))
    accept = dict(trade=dict(ticket=1, accept=True))
    cancel = dict(trade=dict(ticket=1, cancel=True))
    for seller, buyer in [("a", "b"), ("b", "a")]:
        gift = dict(trade=dict(to=buyer, kind=-2, qty=40))
        create = step(**{seller: gift, buyer: {}})
        race = step(**{seller: cancel, buyer: accept})
        confirm = step(**{seller: {}, buyer: accept})
        offered, ended, repeated = simulate(data, create, race, confirm)
        assert offered["views"][seller]["trade"] and not ended["views"][buyer]["trade"]
        assert balances(ended) == balances(repeated) == [99, 99]
        pending, paid, replay = simulate(data, step(**{seller: gift, buyer: accept}), confirm, confirm)
        assert balances(pending) == [99, 99] and pending["views"][seller]["trade"]
        assert balances(paid) == balances(replay)
        assert hud(replay, seller)["blockCoins"] == 59 and hud(replay, buyer)["blockCoins"] == 139
        left = simulate(data, create, step(**{buyer: accept}), confirm)[-1]
        assert balances(left) == [99, 99] and not left["views"][seller]["trade"]
    data["frame"] = 173
    victim = data["profiles"]["b"]
    victim["blocks"]["health"] = 1
    kit(victim)["hunger"] = 0
    before, killed = simulate(data, create, confirm)
    assert before["views"]["b"]["trade"] and not killed["views"]["a"]["trade"]
    assert balances(killed) == [99, 0] and killed["players"]["b"]["grace"]
    drops = kit(killed["views"]["b"])["drops"]
    assert {d["kind"]: d["count"] for d in drops} == {"@coin": 99, "plank": 12}
    print("Both ID orders, cancellation priority, fresh offer, replay, disconnect and death drops OK")


def barter():
    data = room(dict(a=person(1, 5), b=person(2.5, 5)))
    kit(data["profiles"]["b"])["stock"]["ironBar"] = 3
    first = simulate(data, step(a={}, b={}))[0]
    goods = {label: kind for kind, label, _ in first["views"]["b"]["ui"]["goods"]}
    plank, iron = goods["판자"], goods["철 주괴"]
    confirm = step(a={}, b=dict(trade=dict(ticket=1, accept=True)))

    def offer(sell, count, buy, price):
        return step(a=dict(trade=dict(to="b", kind=sell, qty=count, want=buy, price=price)), b={})

    proposed, paid, repeated = simulate(data, offer(plank, 5, iron, 2), confirm, confirm)
    assert proposed["views"]["b"]["trade"]["cost"] == "철 주괴"
    for final in (paid, repeated):
        assert balances(final) == [99, 99]
        assert bag(final, "a") == dict(plank=7, ironBar=2)
        assert bag(final, "b") == dict(plank=17, ironBar=1)
        assert not final["views"]["b"]["trade"]
    bought = simulate(data, offer(-2, 7, iron, 3), confirm)[-1]
    assert balances(bought) == [92, 106] and bag(bought, "a")["ironBar"] == 3
    for bad in (offer(plank, 2, iron, 4), offer(plank, 1, plank, 2), offer(-2, 100, iron, 1)):
        refused = simulate(data, bad, confirm)[-1]
        assert balances(refused) == [99, 99]
        assert all(bag(refused, user) == bag(first, user) for user in "ab")
    print("Barter, reverse purchase, replay, identical kinds and stock shortfall OK")


async def network(path):
    # Real Windows poll and WebSocket in the same temporary room.
    browser = Player("보관")
    browser.token = "ad"*32
    token = "74"*32
    data = chest()
    ids = [sha256(bytes.fromhex(key)).hexdigest()[:24] for key in (token, browser.token)]
    data["profiles"] = dict(zip(ids, data["profiles"].values()))
    path.write_text(json.dumps(data), encoding="utf8")
    server = Server(game, path, 2)
    runner = web.AppRunner(server.app(), access_log=None)
    await runner.setup()
    try:
        await web.TCPSite(runner, "127.0.0.1", 0).start()
        url = f"http://127.0.0.1:{runner.addresses[0][1]}"
        async with ClientSession() as session:
            await browser.join(session, url, revision)
            headers = {"X-Haeon-Profile": token, "X-Haeon-Window": "6f"*12}

            async def poll(seq, **keys):
                msg = dict(revision=revision, input=dict(seq=seq, **keys))
                async with session.post(url+"/survival", json=msg, headers=headers) as r:
                    r.raise_for_status()
                    packet = await r.json()
                assert packet["view"]["ack"] == seq
                return packet["view"]

            await poll(1)
            opened = await poll(2, buttons=["RMB"])
            stamp = opened["state"]["bagStamp"]
            assert stamp >= 0
            await browser.send(buttons=["RMB"])
            await browser.send(**tap(60, browser.view["state"]["bagStamp"]))
            assert browser.kit["stock"]["ironBar"] == 13
            delayed = await poll(3, **tap(60, stamp))
            assert "다시" in delayed["state"]["craftNote"] and "goldBar" not in kit(delayed)["stock"]
            taken = await poll(4, **tap(60, delayed["state"]["bagStamp"]))
            assert kit(taken)["stock"]["goldBar"] == 24
            await browser.next(lambda: not browser.view["state"]["planCount"])
            await browser.ws.close()
    finally:
        await runner.cleanup()
        if server.error:
            raise server.error
    saved = json.loads(path.read_text(encoding="utf8"))
    assert kit(saved["profiles"][ids[0]])["stock"] == {"plank": 12, "goldBar": 24}
    assert kit(saved["profiles"][ids[1]])["stock"] == {"plank": 12, "ironBar": 13}
    print("Native and web chest contention, delayed packet, retry and persisted stock OK")


if __name__ == "__main__":
    vault()
    stale()
    trade()
    barter()
    with tempfile.TemporaryDirectory(dir=sys.argv[2]) as temp:
        asyncio.run(network(Path(temp)/"chest.json"))
