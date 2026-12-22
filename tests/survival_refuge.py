"""Safe multiplayer arrivals against a live surface and legacy profiles."""
from math import dist
from survival_combat import actor, simulate
from survival_vehicles import hud, kit, machine, orbit, person, room, step, use


def crate(data, at, zone=0):
    data["surfaces"][str(zone)]["blocks"]["parts"].append(dict(id="crate", kind="chest", at=at))


def refuge():
    data = room(dict(a=person(5, 0), b=person(-5, 4)))
    machine(data, "t", 6, 2)
    crate(data, [-5, 6, 4])
    return data


def check_dry(frame, who, at):
    player = frame["players"][who]
    assert player["grounded"] and not player["seat"] and player["hp"] == 100
    assert abs(player["at"][1] - at[1]) < .01 and 1.2 < dist(player["at"], at) < 4.5


def trial():
    idle = step(a={}, b={})
    for x, z, truck in ((5, 0, True), (-5, 0, True), (4, 2, True), (5, 0, False),
                        (4, 2, False), (.75, 4.25, True)):
        data = room(dict(a=person(x, z), b=person(10, 7)))
        if truck:
            machine(data, "t", x+1, z+2)
        else:
            crate(data, [x, 6, z])
        away, returned, *later = simulate(data, step(b={}), step(1, a={}, b={}), *[idle]*5)
        check_dry(returned, "a", [x, 6, z])
        check_dry(later[-1], "a", [x, 6, z])
        assert later[-1]["players"]["a"]["at"] == returned["players"]["a"]["at"]
        assert kit(later[-1]["views"]["a"])["stock"]["plank"] == 12
    data = room(dict(b=person(-6, 6)))
    home = [.75, 6, 4.25]
    crate(data, home)
    fresh, = simulate(data, idle)
    check_dry(fresh, "a", home)
    assert fresh["checkpoint"]["profiles"]["a"]["spawn"] == home
    print("Legacy offline truck and crate, fresh guest and undisturbed home bookmark OK")

    for bed, blocked in ((False, True), (True, False), (True, True)):
        data = room(dict(a=person(5, 10), b=person(-5, 9)))
        data["frame"] = 179
        x, y, z = (4, 6, 2) if bed else home
        for player in data["profiles"].values():
            player["blocks"]["health"] = 1
            kit(player)["hunger"] = 0
            if bed:
                kit(player)["ecology"] = dict(bed="rest", home=[x, 7.05, z])
        if bed:
            data["surfaces"]["0"]["blocks"]["parts"].append(dict(id="rest", kind="bed", at=[x, y, z]))
        if blocked:
            crate(data, [x, y+int(bed), z])
        first, *settle = simulate(data, step(1, a={}, b={}), *[idle]*4)
        last = settle[-1]
        for who in ("a", "b"):
            assert hud(first, who)["deathPoint"] == data["profiles"][who]["at"]
            assert not kit(last["views"][who])["stock"].get("plank")
            assert dist(last["checkpoint"]["profiles"][who]["spawn"], [x, 7.05 if bed else y, z]) < .08
            if blocked:
                check_dry(last, who, [x, y, z])
        assert dist(last["players"]["a"]["at"], last["players"]["b"]["at"]) >= 1.24
        if not blocked:
            assert any(dist(p["at"], [x, 7, z]) < .02 for p in last["players"].values())
    print("Simultaneous defeat, separate landings and blocked or intact beds OK")

    data = room(dict(a=person(51, -41, y=-34), b=person(-79, 1, y=-43)))
    # An explicit mineKeep indicates construction after town generation.
    data["surfaces"]["0"]["blocks"]["voyage"]["mineKeep"] = []
    crate(data, [51, -34, -41])
    first, last = simulate(data, idle, idle)
    check_dry(last, "a", [51, -34, -41])
    assert hud(last, "a")["caveZone"] == "호박등시"
    assert hud(last, "b")["deepSea"] and dist(last["players"]["b"]["at"], [-79, -43, 1]) < 1
    data = room(dict(a=person(3, 2, y=11), b=person(-3, 7)))
    data["profiles"]["a"].update(grounded=False, velocity=[0, 6, 0])
    leap, = simulate(data, step(1, a={}, b={}))
    assert leap["players"]["a"]["velocity"][1] > 5 and leap["players"]["a"]["at"][1] > 11
    print("Mine plaza stays underground, swimmer keeps depth, jump retains momentum OK")

    data = orbit()
    data["surfaces"]["1"] = actor(1, planet=1)
    data["surfaces"]["1"]["blocks"]["parts"] = []
    crate(data, [1, 6, 1], 1)
    focus = step(1, a=dict(look=[0, 0]), b=dict(look=[0, 0]))
    travel = step(1, a=use, b=use)
    landed = simulate(data, focus, travel, idle)[-1]
    for who in ("a", "b"):
        assert landed["players"][who]["planet"] == 1
        check_dry(landed, who, [1, 6, 1])
    assert dist(landed["players"]["a"]["at"], landed["players"]["b"]["at"]) >= 1.24
    back = simulate(landed["checkpoint"], idle, travel)[-1]
    assert [back["players"][who]["ride"] for who in "ab"] == ["sseat", "sguest"]
    print("Two travellers clear a blocked landing pad and reclaim ship seats after restart OK")

    data = room(dict(a=person(5, 10, angle=-22), b=person(5.5, 4.5)))
    kit(data["profiles"]["a"]).update(stock={"wayFlag": 1}, bar=["wayFlag"]+["@hand"]*8, equipped="wayFlag")
    place = step(1, a=dict(buttons=["RMB"]), b={})
    before, denied = simulate(data, idle, place)
    assert not hud(before, "a")["hammerValid"] and "다른 탐험가" in hud(before, "a")["planIssue"]
    assert not denied["views"]["a"]["blocks"]["parts"] and kit(denied["views"]["a"])["stock"]["wayFlag"] == 1
    data["profiles"]["b"] = person(1, 10)
    before, allowed = simulate(data, idle, place)
    assert hud(before, "a")["hammerValid"] and allowed["views"]["a"]["blocks"]["parts"][0]["at"] == [5.5, 6, 4.5]
    print("Live peer prevents placement without consuming stock, empty site allows it OK")


if __name__ == "__main__":
    trial()
