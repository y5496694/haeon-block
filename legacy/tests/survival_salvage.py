"""Shared pirate chart, independent diving and atomic withdrawal of the reward."""
from survival_corsair import island, pirates, relocate
from survival_market import turn, enter, press, view
from survival_submarine import submarine
from survival_vehicles import kit, room, person, simulate


def world(data):
    return data["surfaces"]["0"]["blocks"]


def wake(data, n=12):
    return simulate(data, *[turn(frames=6)]*n)[-1]


def trial():
    start = simulate(island(), turn(frames=2))[-1]["checkpoint"]
    ship = world(start)
    for g in ship["townsfolk"]:
        if g["id"] == "corsair3":
            x, y, z = g["at"]
            g.update(windup=1, target="a", cooldown=0)
        else:
            g["cooldown"] = 100
    relocate(start["profiles"]["b"], x+.9, y+.02, z, -4, 90)
    warning, dodge, hit = simulate(start, turn(), turn(frames=6), *[turn(frames=3)]*3)[::2]
    for f in (warning, dodge):
        assert view(f, "b")["health"] == 100 and "검격" in view(f, "b")["waterInfo"]
        assert "검격" not in view(f)["waterInfo"]
    assert view(hit, "b")["health"] == 83
    relocate(start["profiles"]["b"], x+.9, y+2.98, z, -4, 90)
    high = simulate(start, turn())[-1]
    assert "검격" not in view(high, "b")["waterInfo"]
    print("Sword windup follows the victim, height check and one strike OK")

    helm = ship["flagship"]
    ship["parts"] = [p for p in ship["parts"] if p["id"] != helm]
    for k in ("links", "wires"):
        ship[k] = [p for p in ship[k] if helm not in (p["a"], p["b"])]
    sunken = simulate(start, turn(frames=2))[-1]
    assert len(pirates(sunken)) == 6 and all("검은돛 해도" in sunken["views"][k]["message"] for k in "ab")
    saved = sunken["checkpoint"]
    for k, x in (("a", -80), ("b", -78)):
        relocate(saved["profiles"][k], x, -35, 2, -5, 0)
    scan = wake(saved)
    assert world(scan["checkpoint"])["salvage"] == dict(cache="", echoes=1)
    assert all("1/2" in view(scan, k)["waterInfo"] for k in "ab")
    print("Captain's lost helm, legacy unlock after reconnect, shared signal OK")

    for charge in (0, 92):
        sub = submarine(36, charge)
        world(sub)["flagship"] = "sunken"
        signals = simulate(sub, *[turn(frames=6)]*12)
        if not charge:
            assert "salvage" not in world(signals[-1]["checkpoint"])
            continue
        assert "%" in view(signals[6], "b")["waterInfo"] and "%" not in view(signals[6], "a")["waterInfo"]
        assert "salvage" not in world(signals[8]["checkpoint"])
        assert world(signals[-1]["checkpoint"])["salvage"]["echoes"] == 1
    print("Powered submarine only, passenger cannot accelerate survey OK")

    divers = room({"a": person(-79, 2, y=-35), "b": person(-67, -19, y=-42)})
    assert "salvage" not in world(wake(divers)["checkpoint"])
    world(divers)["flagship"] = "sunken"
    saved = wake(divers)["checkpoint"]
    assert world(saved)["salvage"] == dict(cache="", echoes=3)
    for k, p in saved["profiles"].items():
        relocate(p, -85+(.69 if k=="b" else -.69), -54, -5, -17, 0)
    found = wake(saved, 4)["checkpoint"]
    chest = world(found)["salvage"]["cache"]
    assert chest and len(world(found)["parts"]) == 1
    assert world(found)["playKit"]["ecology"]["chests"][chest]["deepPearl"] == 4

    world(saved)["parts"] = [dict(id="old",kind="chest",at=[-85,-54,-9])]
    alternate = world(wake(saved, 4)["checkpoint"])
    assert len(alternate["parts"]) == 2 and alternate["parts"][0]["id"] == "old"
    assert alternate["parts"][0]["at"] != alternate["parts"][1]["at"]
    print("Simultaneous scans, unique placement and building collision avoidance OK")

    for k,p in found["profiles"].items():
        relocate(p, -85+(.69 if k=="b" else -.69), -54, -5, -17, 0)
    use = dict(buttons=["RMB"])
    _, menu, race = simulate(found, turn(), turn(use, use), turn(press(64), press(64)))
    assert all(menu["views"][k]["ui"]["chest"] == chest for k in "ab")
    assert "심해 진주" in view(menu)["makeName4"]
    assert sorted(kit(v)["stock"].get("deepPearl", 0) for v in race["views"].values()) == [0,4]
    assert all("보물" not in view(race,k)["waterInfo"] for k in "ab")
    after = race["checkpoint"]
    world(after)["parts"].clear()
    world(after)["playKit"]["ecology"]["chests"].clear()
    spent = wake(after)["checkpoint"]
    assert world(spent)["salvage"]["cache"] == chest and not world(spent)["parts"]
    owner = next(k for k,p in spent["profiles"].items() if kit(p)["stock"].get("deepPearl"))
    for k,p in spent["profiles"].items():
        relocate(p, -67, -32, 46 if k==owner else 29, -7, 0)
    seller = lambda action: turn(**{owner: action})
    sold = simulate(spent, turn(frames=4), seller(enter()), seller(press(80)), seller(press(61)))[-1]
    assert kit(sold["views"][owner])["stock"]["deepPearl"] == 3
    assert view(sold, owner)["blockCoins"] >= 99+108
    print("Concurrent recovery, no regeneration on reload, premium sale at the diving shop OK")

    sites = [(-85,-54,-9), (-83,-56,-17), (-83,-58,13), (-75,-62,-5)]
    for j, (x,y,z) in enumerate(sites):
        data = room({"a":person(x,z,y=y+5), "b":person(x+1,z,y=y+7)})
        sea = world(data)
        sea.update(flagship="wreck", salvage=dict(echoes=3))
        sea["voyage"]["planet"] = j
        data["surfaces"][str(j)] = data["surfaces"].pop("0")
        for p in data["profiles"].values():
            p["blocks"]["voyage"]["planet"] = j
        planet = wake(data, 4)["checkpoint"]["surfaces"][str(j)]["blocks"]
        assert [p["at"] for p in planet["parts"] if p["kind"]=="chest"] == [[x,y,z]]
    print("Different submerged treasure sites on four planetary surfaces OK")


if __name__ == "__main__":
    trial()
