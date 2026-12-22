"""Loopback regression for the actual binary and two independent WebSocket clients."""
import asyncio
import json
import sys
import tempfile
from pathlib import Path

from aiohttp import ClientSession, WSMsgType, web

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "cli"))
from survival import Server


class Player:
    def __init__(self, name):
        self.name, self.token, self.uid = name, "", ""
        self.seq, self.view, self.players = 0, {}, {}

    async def join(self, session, url, revision):
        self.ws = await session.ws_connect(url + "/room", compress=15)
        await self.ws.send_json({"join": self.name, "resume": self.token, "revision": revision})
        hello = await self.ws.receive_json(timeout=5)
        if self.uid:
            assert hello["id"] == self.uid
        self.token, self.uid = hello["resume"], hello["id"]
        self.seq = 0
        await self.next()

    async def next(self, predicate=lambda: True, limit=80):
        for _ in range(limit):
            packet = await self.ws.receive_json(timeout=7)
            self.players = packet["players"]
            if "base" in packet:
                assert packet["base"] == self.view["frame"]
                for k, v in packet["view"].items():
                    if k in ("blocks", "state"):
                        self.view[k].update(v)
                    else:
                        self.view[k] = v
            else:
                self.view = packet["view"]
            if predicate():
                return
        raise AssertionError((self.name, self.view["frame"], self.view["state"].get("targetVoxel")))

    async def send(self, **kw):
        self.seq += 1
        await self.ws.send_json(dict(seq=self.seq, **kw))
        await self.next(lambda: self.view["ack"] == self.seq)

    @property
    def kit(self):
        return self.view["blocks"]["playKit"]

    @property
    def land(self):
        return self.view["blocks"]["voyage"]


async def trial(folder, store):
    a, b = Player("하늘"), Player("바다")
    async with ClientSession() as session:
        for attempt in range(6):
            if attempt == 5:
                s = json.loads(store.read_text(encoding="utf8"))
                shooter, target = s["profiles"][a.uid], s["profiles"][b.uid]
                for player, z in ((shooter, 9), (target, 1)):
                    player.update(at=[5, 6, z], look=[-4, 0], respawnShield=0, velocity=[0, 0, 0])
                    player["blocks"].update(health=100, stun=0)
                kit = shooter["blocks"]["playKit"]
                kit["stock"]["rifleKit"] = 1
                kit.update(equipped="rifleKit", bar=["rifleKit"] + ["@hand"] * 8, focus=0, first=True)
                shooter["blocks"]["combat"] = {"gun": 0, "zoom": 1}
                target["blocks"]["playKit"]["armor"] = {"tier": 2, "charge": 1}
                store.write_text(json.dumps(s), encoding="utf8")
            if attempt == 4:
                s = json.loads(store.read_text(encoding="utf8"))
                s["profiles"][a.uid]["at"] = [13, 6, 4]
                s["profiles"][a.uid]["blocks"]["stun"] = 0
                store.write_text(json.dumps(s), encoding="utf8")
            if attempt == 2:
                # A trusted test fixture, never a client command or a real save.
                s = json.loads(store.read_text(encoding="utf8"))
                s["frame"] = 179
                hero = s["profiles"][a.uid]
                hero["at"] = [12, 6, 4]
                hero["blocks"]["health"] = 1
                kit = hero["blocks"]["playKit"]
                kit.update({"hunger": 0, "stock": {"plank": 20}, "armor": {"tier": 2, "charge": .8}})
                kit["tale"].update({"coins": 211, "shards": [5, 2, 0, 0]})
                s["profiles"][b.uid]["at"] = [12, 6, 4]
                store.write_text(json.dumps(s), encoding="utf8")
            server = Server(folder, store, 3)
            runner = web.AppRunner(server.app(), access_log=None)
            await runner.setup()
            site = web.TCPSite(runner, "127.0.0.1", 0)
            await site.start()
            url = f"http://127.0.0.1:{runner.addresses[0][1]}"
            try:
                await a.join(session, url, server.revision)
                if attempt == 5:
                    await b.join(session, url, server.revision)
                    await b.send(buttons=["Tab"])
                    assert b.view["state"]["bagOpen"]
                    await a.send(holdScope=True, look=[-4, 0])
                    await a.next(lambda: a.view["blocks"]["combat"]["zoom"] > .98)
                    await a.send(buttons=["LMB"], holdScope=True, look=[-4, 0])
                    await a.next(lambda: a.view["state"]["hitType"] == "soldier")
                    await b.next(lambda: b.view["state"]["armorLoss"] > 0)
                    assert a.view["state"]["armorHitTier"] == 2 and a.view["state"]["armorHitLeft"] == 14
                    assert b.players[b.uid]["hp"] == 100 and b.players[b.uid]["guard"] == 14
                    assert b.view["state"]["bagOpen"] and not b.view["state"]["hitType"]
                    print("Two live clients saw shooter credit and armor loss with inventory open")
                    break
                if attempt == 4:
                    await b.join(session, url, server.revision)
                    await a.next(lambda: b.uid in a.players)
                    plank = next(b.view["state"][f"hotId{i}"] for i in range(9)
                                 if b.view["state"][f"hotName{i}"] == "판자")
                    await b.send(trade={"to": a.uid, "kind": -2, "qty": 83})
                    assert b.view["trade"]["price"] == 0
                    await a.next(lambda: bool(a.view["trade"]))
                    ticket = a.view["trade"]["ticket"]
                    await b.send(trade={"ticket": ticket, "accept": True})
                    assert b.view["trade"] and b.kit["tale"]["coins"] == 211
                    await a.send(trade={"ticket": ticket, "accept": True})
                    await a.send(trade={"ticket": ticket, "accept": True})
                    assert a.kit["tale"]["coins"] == 83
                    await b.next(lambda: b.kit["tale"]["coins"] == 128)
                    await b.send(trade={"to": a.uid, "kind": plank, "qty": 7, "price": 23})
                    await a.next(lambda: bool(a.view["trade"]))
                    await a.send(trade={"ticket": a.view["trade"]["ticket"], "accept": True})
                    await b.next(lambda: not b.view["trade"])
                    assert a.kit["tale"]["coins"] == 60 and b.kit["tale"]["coins"] == 151
                    assert a.kit["stock"]["plank"] == 7 and b.kit["stock"]["plank"] == 13
                    await b.send(trade={"to": a.uid, "kind": plank, "qty": 12, "price": 999})
                    await a.next(lambda: bool(a.view["trade"]))
                    await a.send(trade={"ticket": a.view["trade"]["ticket"], "accept": True})
                    assert not a.view["trade"] and a.kit["tale"]["coins"] == 60 and a.kit["stock"]["plank"] == 7
                    print("Gift, seller self-approval denial, replay, paid exchange and insufficient coins OK")
                    continue
                if attempt >= 2:
                    await b.join(session, url, server.revision)
                    assert a.view["state"]["deathPoint"] == [12, 6, 4]
                    assert a.view["state"]["shardCount"] == 7
                    assert not a.kit["stock"] and not a.kit["tale"]["coins"]
                    await b.next(lambda: b.kit["tale"]["coins"] == 211 and
                                 b.kit["stock"].get("ironVest") and b.kit["stock"].get("plank") == 20)
                    assert b.view["state"]["deathPoint"] is None
                    assert not b.kit["drops"]
                    if attempt == 2:
                        print("Owner died and kept shards. Second player collected the vest, items and purse.")
                        continue
                    print("Death marker and transferred loot persisted through restart without duplication")
                    continue
                if attempt == 1:
                    assert a.land["edits"] == edits
                    assert a.kit["stock"] == inventory
                    await b.join(session, url, server.revision)
                    assert b.kit["stock"] == inventory_b
                    assert b.land["edits"] == edits
                    print("Server restart restored the shared world and both profiles")
                    continue
                await b.join(session, url, server.revision)
                await a.next(lambda: b.uid in a.players)
                assert len(b.players) == 2 and a.uid != b.uid
                assert b.token not in json.dumps(a.players)
                assert a.kit["survival"] and b.kit["survival"]
                start = b.players[b.uid]["at"]
                t, solar = a.view["frame"], a.kit["ecology"]["solar"]
                await a.send(buttons=["Tab"])
                assert a.view["state"]["bagOpen"]
                await b.send(move=[1, 0], sprint=True)
                await b.next(lambda: b.players[b.uid]["at"][0] > start[0]+3)
                await b.send(move=[0, 0])
                assert not b.view["state"]["bagOpen"]
                await a.next(lambda: a.players[b.uid]["at"][0] > start[0]+3)
                assert a.view["frame"]-t == a.kit["ecology"]["solar"]-solar
                await a.send(buttons=["Close"])
                await a.send(look=[-63, 0], buttons=["V"])
                for _ in range(45):
                    await a.send(look=[-63, 0], holdFire=True)
                    if a.land["edits"]:
                        break
                await a.send(look=[-63, 0])
                edits = a.land["edits"]
                assert edits, (a.view["state"]["targetVoxel"], a.view["state"]["mining"])
                await b.next(lambda: b.land["edits"] == edits)
                await a.next(lambda: bool(a.kit["stock"]))
                inventory = a.kit["stock"]
                inventory_b = b.kit["stock"]
                assert inventory and not inventory_b
                await a.ws.close()
                await b.next(lambda: len(b.players) == 1)
                await a.join(session, url, server.revision)
                assert a.kit["stock"] == inventory and a.land["edits"] == edits
                print("Two clients moved and mined while menus stayed personal, one clock, reconnect OK", inventory)
                for attack in ({"buttons": ["Yard"]}, {"stock": {"gold": 100}}, {"at": [20, 1, 0]}):
                    c = Player("검증")
                    await c.join(session, url, server.revision)
                    await c.ws.send_json(dict(seq=1, **attack))
                    while (msg := await c.ws.receive(timeout=5)).type == WSMsgType.TEXT:
                        pass
                    assert c.ws.close_code == 4002
                print("Rejected creative mode, inventory writes and teleport requests")
            finally:
                await runner.cleanup()
                if server.error:
                    raise server.error
    assert json.loads(store.read_text(encoding="utf8"))["version"] == 1


if __name__ == "__main__":
    with tempfile.TemporaryDirectory(dir=sys.argv[2]) as tmp:
        asyncio.run(trial(Path(sys.argv[1]), Path(tmp)/"room.json"))
