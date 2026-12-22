"""Shared survival vehicles and planetary shuttle regression with disposable profiles."""
from math import dist

from survival_combat import actor, revision, simulate


def kit(p):
    return p["blocks"]["playKit"]


def person(x, z, ride="", y=6, angle=-6):
    profile = actor(z)
    pos = [x, y, z]
    profile.update(at=pos, look=[angle, 0])
    profile["blocks"]["ride"] = ride
    profile["blocks"]["voyage"]["at"] = pos
    return profile


def room(players):
    world = actor(5)
    world["blocks"].update(parts=[], links=[], wires=[])
    return dict(version=1, revision=revision, profiles=players, surfaces={"0": world})


def machine(data, code, x, z, body="wheels", power=True):
    scene = data["surfaces"]["0"]["blocks"]
    space = body == "starframe"
    rotor = body == "skids"
    base = 3600 if space else 6
    height = 1.35 if space else 1.15 if rotor else 1.2 if body == "boat" else 1.5

    def part(name, kind, dx, dz, dy=height, support="base", **kw):
        scene["parts"].append(dict(id=code+name, kind=kind, at=[x+dx, base+dy, z+dz], **kw))
        if dy:
            scene["links"].append(dict(a=code+support, b=code+name, pins=4))

    def wire(a, b):
        scene["wires"].append(dict(a=code+a, b=code+b))

    part("base", body, 0, 0, 0)
    if space:
        # The destination lies directly ahead, above the arrival pad.
        scene["parts"][-1].update(orbit=True, navigation={"position": [48500, 92500, -102900]})
    part("seat", "control", -1, -2, on=power)
    part("guest", "chair", 1, -2)
    part("cell", "battery", -1, 0, charge=92)
    wire("seat", "cell")
    if space:
        part("reactor", "fusion", 1, 0, fuel=60)
        part("jet", "jet", -1, 3)
        wire("cell", "reactor")
        wire("reactor", "jet")
    elif rotor:
        part("motor", "motor", 1, 2)
        part("blade", "propeller", 1, 2, height+3.25, "motor")
        wire("cell", "motor")
    else:
        part("axle", "engine", 1, 0)
        wire("cell", "axle")
        wire("cell", "base")


def step(n=6, **inputs):
    return dict(frames=n, players=inputs, persist=True)


def parking():
    data = room({"a": person(-5, -1), "b": person(-3, -1), "c": person(3, -1)})
    for p in data["profiles"].values():
        p["look"] = [-3, 180]
    machine(data, "l", -4, 5)
    machine(data, "r", 4, 5)
    return data


def orbit():
    data = room({"a": person(0, 1, "sseat", 3601), "b": person(0, 1, "sguest", 3601)})
    machine(data, "s", 0, 4, "starframe")
    return data


def part(packet, name):
    return next(row for row in packet["views"]["a"]["blocks"]["parts"] if row["id"] == name)


def hud(packet, actor):
    return packet["views"][actor]["state"]


use = dict(buttons=["E"])
go = dict(move=[0, 1])
sit = dict(a=use, b=use, c=use)


def trial():
    data = parking()
    data["profiles"]["d"] = person(-3, -1)
    data["profiles"]["d"]["look"] = [-3, 180]
    free = step(1, a={}, b={}, c={}, d={})
    board = step(1, **sit, d=use)
    initial, seated, _, released = simulate(data, free, board, free, step(a={}, b=use, c={}, d={}))
    assert hud(initial, "b")["target"] == "동승 의자"
    assert hud(seated, "b")["passenger"] and seated["players"]["b"]["ride"] == "lguest"
    assert not seated["players"]["d"]["seat"] and "탑승 중" in seated["views"]["d"]["message"]
    assert not released["players"]["b"]["seat"] and released["players"]["a"]["ride"] == "lseat"
    assert hud(released, "a")["running"]
    # d takes the chair when b is away. Reconnection cannot evict d.
    only = step(a={}, c={}, d=use)
    returned = simulate(seated["checkpoint"], only, free)[-1]
    assert returned["players"]["d"]["ride"] == "lguest"
    assert not returned["players"]["b"]["seat"]
    print("Joint boarding, occupied seat lock, independent exit and reconnect contention OK")

    other_way = dict(move=[0, -1])
    roll = step(a=go, b=other_way, c=other_way)
    start = simulate(parking(), step(1, a={}, b={}, c={}), step(1, **sit), *[roll]*6)[-1]
    a, b, c = (start["players"][k] for k in "abc")
    assert a["at"][2] < 0 and c["at"][2] > 6
    assert abs(dist(a["at"], b["at"])-2) < .01
    assert all(part(start, k+"cell")["charge"] < 91 for k in "lr")
    again = simulate(start["checkpoint"], roll)[0]
    assert [again["players"][k]["ride"] for k in "abc"] == ["lseat", "lguest", "rseat"]
    assert again["players"]["c"]["at"][2] > c["at"][2]
    assert not again["checkpoint"]["profiles"]["a"]["blocks"]["parts"]
    print("Two opposing cars, both battery loads, seat transforms and restart OK")

    road = room({"a": person(0, 1, "dguest"), "b": person(1, 1, "dseat"), "c": person(-1, -3)})
    machine(road, "d", 0, 6)
    collision = simulate(road, *[step(a=other_way, b=go, c={})]*9)[-1]
    assert collision["players"]["c"]["hp"] < 100 and collision["players"]["c"]["at"][2] < -4
    assert collision["players"]["a"]["hp"] == collision["players"]["b"]["hp"] == 100
    assert hud(collision, "b")["running"] and hud(collision, "a")["passenger"]
    print("Driver behind an earlier-sorted passenger, collision damage and knockback OK")

    truck = room({"a": person(0, 1, "lseat"), "b": person(0, 1, "lguest")})
    machine(truck, "l", 0, 6)
    scene = truck["surfaces"]["0"]["blocks"]
    scene["parts"].append(dict(id="tank", kind="fuel", at=[1.5, 7.5, 7.5], fuel=30, ignition=3))
    scene["links"].append(dict(a="lbase", b="tank", pins=1))
    ejected = simulate(truck, step(a={}, b={}), step(a={}, b={}))[-1]
    for occupant in ejected["players"].values():
        assert not occupant["seat"] and occupant["hp"] == 45 and occupant["at"][1] > 10

    ferry = room({"a": person(63, 7, "fguest"), "b": person(63, 7, "fseat")})
    machine(ferry, "f", 63, 7)
    for block in ferry["surfaces"]["0"]["blocks"]["parts"]:
        if block["id"] == "fbase":
            block.update(kind="boat", at=[63, -.63, 7])
        else:
            block["at"][1] = .57
    crossing = simulate(ferry, *[step(a={}, b=go)]*9)[-1]
    assert hud(crossing, "b")["afloat"] and hud(crossing, "b")["speed"] > 10
    assert crossing["players"]["a"]["at"][2] < 0 and hud(crossing, "a")["passenger"]
    print("Both occupants ejected by fuel ignition, independent watercraft passenger and helm OK")

    air = room({"b": person(1, 0, "rguest"), "c": person(0, 0, "rseat"), "a": person(-5, 6, "lseat")})
    machine(air, "r", 4, 5, "skids")
    machine(air, "l", -4, 5)
    flight = step(a={}, b=other_way, c={"jump": True, "move": [.17, 1]})
    flew = simulate(air, *[flight]*18)[-1]
    pilot, guest = flew["players"]["c"], flew["players"]["b"]
    assert abs(dist(guest["at"], pilot["at"])-2) < .01 and pilot["at"][1] > 12
    assert abs(pilot["helm"][1]) > 5 and abs(guest["helm"][1]-pilot["helm"][1]) < .1
    assert hud(flew, "b")["driveMode"] == "chair" and hud(flew, "c")["driveMode"] == "air"
    print("Helicopter climb, passenger, camera rotation and independent ground vehicle OK")

    ship = orbit()
    ship["profiles"]["a"], ship["profiles"]["b"] = ship["profiles"]["b"], ship["profiles"]["a"]
    burn = step(a=other_way, b=dict(move=[.5, 1], jump=True))
    flown = simulate(ship, *[burn]*8)[-1]
    assert hud(flown, "b")["speed"] > 20 and hud(flown, "a")["speed"] == hud(flown, "b")["speed"]
    assert part(flown, "sbase")["navigation"]["position"][2] < -102905
    assert hud(flown, "a")["space"] and hud(flown, "a")["passenger"]
    assert abs(flown["players"]["b"]["helm"][0]) > 5

    launch = orbit()
    for block in launch["surfaces"]["0"]["blocks"]["parts"]:
        block.update(velocity=[0, 39, -65], pitch=31, orbit=False)
    crossed = simulate(launch, step(a=go, b={}))[0]
    assert all(hud(crossed, k)["space"] and hud(crossed, k)["altitude"] > 3600 for k in "ab")
    boosted = orbit()
    for block in boosted["surfaces"]["0"]["blocks"]["parts"]:
        block.update(velocity=[0, 0, -136], pitch=0)
        if block["kind"] == "starframe":
            block.update(navigation=dict(position=[48500, 92500, -90100], course=1, charge=591))
    before, after = simulate(boosted, step(a=go, b={}), step(a=go, b={}))
    for key in "ab":
        assert hud(before, key)["routeCharge"] == 597 and not hud(before, key)["interplanetary"]
        assert hud(after, key)["routeCharge"] == 600 and hud(after, key)["interplanetary"]
    cruise, abort = simulate(after["checkpoint"], step(a=go, b={}), step(a=use, b={}))
    assert hud(cruise, "b")["speed"] > hud(after, "b")["speed"]
    assert all(hud(abort, key)["route"] == -1 for key in "ab")
    print("Shared launch, course charge, restart at warp speed and pilot cancellation OK")

    focus = step(1, a=dict(look=[0, 0]), b=dict(look=[0, 0]))
    for name in ("a", "b"):
        travel = step(1, a=use if name == "a" else {}, b=use if name == "b" else {})
        ship = orbit()
        kit(ship["profiles"][name])["tale"]["coins"] = 142
        during = simulate(ship, focus, travel, step(a={}, b={}))[-1]
        assert during["players"][name]["planet"] == 1 and not during["players"][name]["seat"]
        assert not during["views"][name]["blocks"]["parts"]
        assert set(during["checkpoint"]["surfaces"]) == {"0", "1"}
        back = simulate(during["checkpoint"], step(a={}, b={}), travel)[-1]
        assert back["players"][name]["planet"] == 0
        assert hud(back, name)["space"] and hud(back, name)["blockCoins"] == 142
        assert back["players"]["a"]["ride"] == "sseat" and back["players"]["b"]["ride"] == "sguest"
    print("Orbit, independent pilot and passenger travel, planetary restart and recovery of seats OK")


if __name__ == "__main__":
    trial()
