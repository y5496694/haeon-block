"""Deterministic multiplayer fixtures for the real C++ survival simulation."""
import json
import subprocess
import sys
import tempfile
from pathlib import Path


game = Path(sys.argv[1]).resolve()
revision = json.loads((game / "game.json").read_text(encoding="utf8"))["revision"]


def actor(z, held="@hand", gun=0, armor=0, planet=0, hp=100):
    stock = {"plank": 12}
    if held != "@hand":
        stock[held] = 1
    pos = [5, 6, z]
    kit = dict(survival=True, bar=[held] + ["@hand"] * 8, focus=0, equipped=held, first=True,
               stock=stock, tale={"coins": 99, "shards": [7, 0, 0, 0]}, armor={"tier": armor, "charge": 1})
    return dict(at=pos, spawn=pos, grounded=True, look=[-4, 0], state={}, revision=revision,
                blocks=dict(toolLayout=2, playKit=kit, voyage=dict(active=True, at=pos, panel=14, planet=planet),
                            health=hp, combat={"gun": gun, "zoom": 1}))


def scene(weapon="rifleKit", gun=0, distance=8, **target):
    # B is closest to the castle and advances the shared world. A fires.
    profiles = {"A": actor(1 + distance, weapon, gun), "B": actor(1, **target)}
    return dict(version=1, revision=revision, profiles=profiles, surfaces={})


def tick(n=6, fire=False, target=None, **kw):
    a = dict(holdScope=True, **kw)
    if fire:
        a.update(buttons=["LMB"])
    return dict(players={"A": a, "B": target or {}}, frames=n, persist=True)


def simulate(data, *steps):
    with tempfile.TemporaryDirectory(dir=sys.argv[2]) as tmp:
        file = Path(tmp) / "room.json"
        file.write_text(json.dumps(data), encoding="utf8")
        cmd = ["bin/HaeonHost.exe", str(game), "--survival", str(file)]
        result = subprocess.run(cmd, capture_output=True, check=True, timeout=25, encoding="utf8",
                                input="".join(json.dumps(step) + "\n" for step in steps))
        ready, *results = [json.loads(row) for row in result.stdout.splitlines()]
        assert ready["ok"] and len(results) == len(steps)
        return results


def trial():
    fired, = simulate(scene(armor=1), tick(1, True))
    save = fired["checkpoint"]
    assert fired["players"]["B"]["hp"] == 100
    assert save["surfaces"]["0"]["blocks"]["combat"]["rounds"][0]["owner"] == "A"
    hit, = simulate(save, tick())
    target = hit["players"]["B"]
    marker = hit["views"]["A"]["state"]
    assert target["hp"] == 94 and not target["guard"] and target["at"][2] < 1
    assert marker["hitType"] == "soldier" and "탐험가" in marker["combatTarget"]
    assert marker["armorHitTier"] == 1 and marker["armorHitLeft"] == 0
    assert hit["views"]["B"]["state"]["armorLoss"] == 20 and not hit["views"]["B"]["state"]["hitType"]
    # Each pellet must count, even when all eight land within one tick.
    volley, = simulate(scene("shotKit", 1, distance=4, armor=4), tick(6, True))
    assert volley["players"]["B"]["hp"] == 57
    assert volley["views"]["A"]["state"]["armorHitTier"] == 4
    print("Rifle, round owner after restart, impact direction, armor break and shotgun OK")

    jab, = simulate(scene("@hand", distance=2), tick(1, True))
    assert jab["players"]["B"]["hp"] == 86 and jab["views"]["A"]["state"]["hitType"] == "soldier"
    windup, swing = simulate(scene("club", distance=2), tick(6, True), tick())
    assert windup["players"]["B"]["hp"] == 100 and swing["players"]["B"]["hp"] == 45
    rear, = simulate(scene("@hand", distance=2), tick(1, True, look=[0, 180]))
    assert rear["players"]["B"]["hp"] == 100
    wall = scene()
    wall["surfaces"]["0"] = actor(5)
    wall["surfaces"]["0"]["blocks"]["voyage"].update(
        base=-36, edits=[[0, 0, (y + 36) * 256 + 34, 3] for y in (3, 4)])
    blocked, later = simulate(wall, tick(6, True), tick())
    assert blocked["views"]["A"]["state"]["hitType"] == "block"
    assert later["players"]["B"]["hp"] == 100
    remote = simulate(scene(planet=1), tick(6, True), tick())[-1]
    assert remote["players"]["B"]["planet"] == 1 and remote["players"]["B"]["hp"] == 100
    assert not remote["views"]["A"]["state"]["hitType"]
    print("Melee reach, direction, windup, terrain cover and planet separation OK")

    blast = simulate(scene("bazookaKit", 2, distance=14, armor=4), tick(6, True), *[tick()] * 4)[-1]
    body = blast["players"]["B"]
    assert body["hp"] == 35 and body["at"][1] > 7 and body["at"][2] < 0
    assert blast["players"]["A"]["hp"] == 100
    killed = simulate(scene(armor=1, hp=3), tick(6, True), tick())[-1]
    attacker, victim = killed["views"]["A"], killed["views"]["B"]
    assert attacker["state"]["hitType"] == "kill" and victim["state"]["deathPoint"] == [5, 6, 1]
    assert victim["state"]["shardCount"] == 7 and not victim["blocks"]["playKit"]["stock"]
    drops = attacker["blocks"]["playKit"]["drops"]
    assert drops == victim["blocks"]["playKit"]["drops"]
    assert {d["kind"]: d["count"] for d in drops} == {"@coin": 99, "plank": 12, "copperVest": 1}
    checkpoint = killed["checkpoint"]
    checkpoint["profiles"]["B"]["at"] = [5, 6, 1]
    checkpoint["profiles"]["A"]["blocks"]["combat"]["cooldown"] = 0
    _, protected, returned = simulate(checkpoint, tick(6, True), tick(), tick(target={"buttons": ["LMB"]}))
    assert protected["views"]["A"]["state"]["shots"] == 2
    assert protected["players"]["B"]["grace"] > 0 and protected["players"]["B"]["hp"] == 100
    assert not returned["players"]["B"]["grace"] and returned["players"]["B"]["hp"] == 100
    print("Rocket impulse, kill marker, shared drops, death point, respawn grace and counterattack OK")


if __name__ == "__main__":
    trial()
