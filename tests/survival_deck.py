"""Physics, heading, jumping and reconnect while standing outside a seat."""
from copy import deepcopy
from math import cos, radians, sin, dist
from survival_vehicles import go, machine, part, person, room, simulate, step, hud
from survival_rail import railway
from survival_switchyard import bend
from survival_corsair import island, relocate


def walking_train():
    data = railway()
    data["profiles"]["c"] = person(6, 14, y=8)
    return data


def feet(frame, who="c"):
    return frame["players"][who]["at"]


def assert_rider(frame, support, offset, who="c", facing=0):
    actor = frame["players"][who]
    body = part(frame, support)
    x, y, z = body["at"]
    dx, dy, dz = offset
    theta = radians(body["yaw"])
    expected = (x+dx*cos(theta)+dz*sin(theta), y+dy, z+dz*cos(theta)-dx*sin(theta))
    assert actor["deck"] == support and actor["grounded"] and not actor["seat"], actor
    assert not actor["ride"] and actor["hp"] == 100
    assert dist(actor["at"], expected) < .012, (actor["at"], expected)
    assert abs((actor["look"][1]-body["yaw"]-facing+180) % 360-180) < .03


def trial():
    run = step(a=go, b={}, c={})
    straight = simulate(walking_train(), *[run]*14)
    for frame in straight:
        assert_rider(frame, "engine", (1, 1.68, 2))
    assert feet(straight[-1])[2] < 4
    saved = straight[-1]["checkpoint"]
    assert saved["profiles"]["c"]["blocks"]["deckContact"]["id"] == "engine"
    opened, closed = simulate(saved, step(a=go, b={}, c={"buttons":["Tab"]}),
                              step(a=go, b={}, c={"buttons":["Tab"]}))
    assert hud(opened, "c")["bagOpen"] and not hud(closed, "c")["bagOpen"]
    for frame in (opened, closed):
        assert_rider(frame, "engine", (1, 1.68, 2))
    walked = simulate(saved, *[step(a=go, b={}, c=go)]*3)[-1]
    assert_rider(walked, "engine", (1, 1.68, .32))
    leap, mid, high = simulate(saved, step(1, a=go, b={}, c={"jump":True}), run, run)
    assert not leap["players"]["c"]["grounded"] and not leap["players"]["c"]["deck"]
    assert leap["views"]["c"]["blocks"]["inheritedMotion"][2] < -14
    assert feet(high)[1] > 9.5 and feet(high)[2] < feet(leap)[2]-2.9
    assert abs(feet(high)[2]+feet(leap)[2]-2*feet(mid)[2]) < .02
    print("Walking, inventory, jumping and horizontal inertia on a moving train OK")

    for left in (True, False):
        data = bend(left)
        data["profiles"]["c"] = person(12 if left else 6, 21 if left else 27, y=8)
        data["profiles"]["c"]["look"] = [-17, 35]
        start = simulate(data, *[run]*14)[-1]
        # A rider leaves while the train is turning and comes back to a new heading.
        crew = step(a=go, b={})
        frames = simulate(start["checkpoint"], *[crew]*10, *[run]*25)
        for frame in frames[10:]:
            assert_rider(frame, "engine", (1, 1.68, 1), facing=35)
        first = frames[10]["players"]["c"]
        last = frames[-1]["players"]["c"]
        assert abs(last["look"][1]-(125 if left else -55)) < .05
        assert abs(last["look"][1]-first["look"][1]-last["helm"][1]+first["helm"][1]) < .02
        assert hud(frames[-1],"b")["passenger"] and hud(frames[-1],"a")["driver"] == "seat"
        restored = simulate(frames[-1]["checkpoint"], run)[0]
        assert_rider(restored, "engine", (1, 1.68, 1), facing=35)
    print("Both bends, relative gaze, seat independence, rejoin and checkpoint OK")

    data = room({"a":person(1, 0, "rguest"), "b":person(0, 0, "rseat"), "c":person(5.2, 5, y=7.15)})
    machine(data, "r", 4, 5, "skids")
    fly = step(a={}, b=dict(move=[.17,1], jump=True), c={})
    frames = simulate(data, *[fly]*16)
    for frame in frames:
        assert_rider(frame,"rbase",(1.2,1.15,0))
    launch = simulate(frames[-1]["checkpoint"], step(1,a={}, b=dict(move=[.17,1],jump=True), c={"jump":True}))[0]
    climb = part(launch, "rbase")["velocity"][1]
    assert climb > 5 and 9.30 < launch["players"]["c"]["velocity"][1] - climb < 9.38
    assert not launch["players"]["c"]["deck"]
    # An older profile inside the rotor motor should find free deck space.
    data["profiles"]["c"] = person(5.2,7,y=7.15)
    old = simulate(data, fly)[0]
    assert old["players"]["c"]["deck"]=="rbase" and abs(feet(old)[1]-7.15)<.01, old["players"]["c"]
    lost = deepcopy(saved)
    lost["surfaces"]["0"]["blocks"].update(parts=[], links=[], wires=[])
    safe = simulate(lost, step(1,a={},b={},c={}))[0]
    assert not safe["players"]["c"]["deck"] and dist(feet(safe),safe["views"]["c"]["spawn"])<.01
    print("Helicopter lift, jump momentum, obstructed old login and missing deck recovery OK")

    truck = room({"a": person(0,1,"lseat"), "b": person(0,1,"lguest"), "c":person(-1.35,7.45,y=7.5)})
    machine(truck, "l", 0, 6)
    scene = truck["surfaces"]["0"]["blocks"]
    scene["parts"].append(dict(id="tank", kind="fuel", at=[1.5, 7.5, 7.5], fuel=30, ignition=26))
    scene["links"].append(dict(a="lbase", b="tank", pins=1))
    frames = simulate(truck,*[run]*6)
    assert all(frame["players"]["c"]["deck"] == "lbase" for frame in frames[:2])
    ejected = frames[-1]["players"]["c"]
    assert not ejected["deck"] and not ejected["grounded"] and ejected["hp"] < 100
    assert ejected["at"][1] > 8 and not frames[-1]["views"]["c"]["blocks"]["standingBlock"]
    print("Explosion releases the standing player from the damaged vehicle OK")

    ferry = room({"a":person(63,7,"fguest"),"b":person(63,7,"fseat"),"c":person(64,9,y=.57)})
    machine(ferry,"f",63,7,"boat")
    for b in ferry["surfaces"]["0"]["blocks"]["parts"]:
        b["at"][1]=-.63 if b["id"]=="fbase" else .57
    frames = simulate(ferry,*[step(a={},b=go,c={})]*12)
    for frame in frames:
        assert_rider(frame,"fbase",(1,1.2,2))
    pirate = simulate(island(), step(2,a={},b={}))[0]
    hull = next(p for p in pirate["views"]["a"]["blocks"]["parts"] if p["kind"]=="boat")
    x,y,z=hull["at"]
    crew = pirate["checkpoint"]
    relocate(crew["profiles"]["b"], x, y+1.2, z, -15, 0)
    crew["profiles"]["b"].update(grounded=True, respawnShield=110)
    frames = simulate(crew,*[step(a={},b={})]*16)
    for frame in frames:
        assert_rider(frame,hull["id"],(0,1.2,0),"b",-hull["yaw"])
    assert dist(feet(frames[0],"b"),feet(frames[-1],"b"))>3
    print("Bobbing boat and turning pirate flagship, no seat or pilot required OK")


if __name__ == "__main__":
    trial()
