"""Ocean threats update once per world and share combat and loot."""
from survival_combat import simulate
from survival_submarine import submarine
from survival_vehicles import person, room, kit
from survival_market import turn, view


def trench(gun=False):
    crew = {"a": person(-79, -8, y=-36, angle=0), "b": person(-73, -2, y=-34, angle=0)}
    for p in crew.values():
        p["grounded"] = False
    if gun:
        kit(crew["a"]).update(bar=["sniperKit"]+["@hand"]*8, equipped="sniperKit", stock={"sniperKit":1})
        crew["a"]["blocks"]["combat"] = {"gun":4,"zoom":1}
    return room(crew)


def shark(msg, key="a"):
    return next(f for f in msg["views"][key]["blocks"]["wildlife"] if f[1] == [-79, -34, -13])


def trial():
    start = simulate(trench(),turn(frames=6))[-1]
    assert "상어" in view(start)["seaThreat"]
    assert shark(start)[7] == 29 and shark(start) == shark(start,"b")
    last = simulate(start["checkpoint"], *[turn(frames=6)]*8)[-1]
    assert last["players"]["a"]["hp"] == 76 and last["players"]["b"]["hp"] == 100
    assert view(last)["damageCause"] == "물린 상처"
    assert shark(last) == shark(last,"b") and not view(last)["bounty"]
    print("Single windup, nearest swimmer, shared bite and non-criminal damage after restart OK")

    aim = dict(holdScope=True)
    fired, dead = simulate(trench(True),turn(aim,frames=3),turn(dict(buttons=["LMB"],**aim),frames=6))
    assert "상어" in view(fired)["combatTarget"]
    assert view(dead)["hitType"] == "kill" and not view(dead,"b")["hitType"]
    assert shark(dead)[4] == 0 and shark(dead)[11] and shark(dead) == shark(dead,"b")
    for who in ("a","b"):
        drops = kit(dead["views"][who])["drops"]
        assert sum(d["count"] for d in drops if d["kind"]=="fillet")==3
        assert sum(d["count"] for d in drops if d["kind"]=="diamond")==1
    saved = simulate(dead["checkpoint"],turn(frames=6))[-1]
    assert shark(saved)[11] == shark(dead)[11]-6
    assert len([f for f in saved["views"]["a"]["blocks"]["wildlife"] if f[1]==[-79,-34,-13]])==1
    assert view(saved)["bounty"] == 0 and view(saved,"b")["bounty"] == 0
    print("One sniper hit, shared fish drops, killer-only marker and no duplicate spawn on reconnect OK")

    barrier = trench(True)
    hero = barrier["profiles"]["a"]
    hero["at"] = hero["blocks"]["voyage"]["at"] = [-79,-36,-6]
    floor = barrier["surfaces"]["0"]["blocks"]["voyage"]
    floor.update(base=-36, edits=[[-3,-1,(level+36)*256+176+x,3] for x in range(6,11) for level in range(-20,-13)])
    sheltered, impact = simulate(barrier, turn(frames=6),turn(dict(holdScope=True,buttons=["LMB"]),frames=6))
    assert not view(sheltered)["seaThreat"] and shark(sheltered)[7] == 0
    assert shark(impact)[4] == 92 and view(impact)["hitType"]=="block"
    protected = trench()
    kit(protected["profiles"]["a"])["armor"] = dict(tier=2,charge=1)
    defended = simulate(protected,*[turn(frames=6)]*9)[-1]
    assert defended["players"]["a"]["hp"]==100 and view(defended)["armorLoss"]==24
    print("Terrain protects both ways and armor absorbs bites OK")

    charge = simulate(submarine(35), *[turn({},dict(move=[0,1]),frames=6)]*16)[-1]
    assert shark(charge)[4] == 0 and shark(charge)[12] and shark(charge) == shark(charge,"b")
    assert all(charge["players"][name]["hp"]==100 for name in ("a","b"))
    print("Submarine collision, pilot and passenger pressure hull protection OK")


if __name__=="__main__":
    trial()
