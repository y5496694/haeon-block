"""Shared pressure hull, helm authority, passenger lock and empty bank."""
from math import dist
from survival_combat import simulate
from survival_takeover import press
from survival_vehicles import person, room, kit, hud, part, step, use


def submarine(depth=1, charge=92, pilot="b"):
    riders = {}
    for name in ["a", "b"]:
        helm = name == pilot
        riders[name] = person(-80 if helm else -78, 0, "helm" if helm else "guest", y=2.46-depth, angle=-17)
        kit(riders[name])["ecology"] = {"swim": 30}
    data = room(riders)
    world = data["surfaces"]["0"]["blocks"]
    world["parts"] = [
        dict(id="shell", kind="submarine", at=[-79, -depth, 2]),
        dict(id="helm", kind="control", at=[-80, 2-depth, 0], on=True),
        dict(id="guest", kind="chair", at=[-78, 2-depth, 0]),
        dict(id="cell", kind="battery", at=[-80, 2-depth, 2], charge=charge),
    ]
    world["links"] = [dict(a="shell", b=k, pins=4) for k in ("helm", "guest", "cell")]
    world["wires"] = [dict(a="cell", b=k) for k in ("helm", "shell")]
    return data


def trial():
    dive = step(a=dict(jump=True), b=dict(sprint=True))
    hold = step(a=dict(sprint=True), b={})
    s = simulate(submarine(31), *[dive]*10)[-1]
    a, b = hud(s, "a"), hud(s, "b")
    assert a["passenger"] and not b["passenger"] and a["submarine"] and b["submarine"]
    assert a["driveMode"] == b["driveMode"] == "sub"
    assert 34 < a["subDepth"] == b["subDepth"] < 36
    assert a["deepSea"] and not a["swim"] and not b["swim"] and b["subPower"]
    assert 90 < part(s, "cell")["charge"] < 92 and a["breath"] > 42 and b["breath"] > 42
    assert abs(dist(s["players"]["a"]["at"], s["players"]["b"]["at"])-2) < .01
    pause = simulate(s["checkpoint"], *[hold]*14)[-1]
    d = hud(pause, "b")["subDepth"]
    assert d-1.4 < b["subDepth"] < d and abs(hud(pause, "a")["climb"]) < .05
    assert pause["players"]["a"]["ride"] == "guest" and pause["players"]["b"]["ride"] == "helm"
    print("Two divers, pilot only valve control, depth hold, breathing and reconnect OK")
    rising = simulate(pause["checkpoint"], *[step(a=dict(sprint=True), b=dict(jump=True))]*12)[-1]
    assert hud(rising, "a")["subDepth"] < d-3
    released = simulate(pause["checkpoint"], step(a=use, b={}), hold)[-1]
    assert not released["players"]["a"]["ride"] and hud(released, "a")["swim"]
    assert released["players"]["a"]["at"][1] < -25
    assert released["players"]["b"]["ride"] == "helm"
    print("Ascent and underwater passenger exit at actual depth OK")

    empty = simulate(submarine(32, .03), *[dive]*10)[-1]
    assert not hud(empty, "b")["subPower"] and hud(empty, "b")["subDepth"] < 31
    assert hud(empty, "b")["driveStatus"] == "비상 부상" and part(empty, "cell")["charge"] == 0
    unplugged = submarine(32)
    unplugged["surfaces"]["0"]["blocks"]["wires"].pop()
    no_power = simulate(unplugged, *[dive]*6)[-1]
    assert not hud(no_power, "a")["subPower"] and hud(no_power, "a")["subDepth"] < 32
    print("Discharged and unplugged emergency surfacing OK")

    # The swimmer keeps the reticle on the helm while buoyancy raises their eyes.
    raid = submarine(33, pilot="a")
    raid["profiles"]["b"] = person(-80, -4, y=-32)
    raid["profiles"]["b"]["look"] = [-6, 180]
    orders = press()
    for tick, order in enumerate(orders):
        order["players"]["b"]["look"] = [-6-2*tick, 180]
    taken = simulate(raid, *orders)[-1]
    assert hud(taken, "b")["bounty"] == 50 and taken["players"]["b"]["ride"] == "helm"
    assert taken["players"]["a"]["ride"] == "guest" and hud(taken, "b")["submarine"]
    print("Underwater helm theft, wanted value and spare seat recovery OK")


if __name__ == "__main__":
    trial()
