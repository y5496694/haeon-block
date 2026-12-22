"""Shared railway test with the actual headless survival host."""
from math import dist

from survival_vehicles import room, person, step, part, hud, go, simulate


def railway():
    data = room({"a": person(4, 10, "seat", 8), "b": person(6, 10, "guest", 8)})
    scene = data["surfaces"]["0"]["blocks"]
    scene["parts"] = [dict(id="rail"+str(n), kind="rail", at=[5, 6, 12-n*8], yaw=(n%2)*180)
                      for n in range(4)]
    scene["parts"] += [
        dict(id="engine", kind="locomotive", at=[5, 6.32, 12]),
        dict(id="seat", kind="control", at=[4, 8, 10], on=True),
        dict(id="guest", kind="chair", at=[6, 8, 10]),
        dict(id="cell", kind="battery", at=[4, 8, 13], charge=91),
    ]
    scene["links"] = [dict(a="engine", b=k, pins=4) for k in ("seat", "guest", "cell")]
    scene["wires"] = [dict(a="cell", b=k) for k in ("seat", "engine")]
    return data


def trial():
    opposite = dict(move=[0, -1])
    forward = step(a=go, b=opposite)
    # The passenger alone cannot move the train.
    waiting, = simulate(railway(), step(a={}, b=go))
    assert hud(waiting, "a")["train"] and hud(waiting, "b")["passenger"]
    assert part(waiting, "engine")["at"][2] == 12
    moving = simulate(waiting["checkpoint"], *[forward]*9)[-1]
    assert hud(moving, "a")["speed"] > 9 and part(moving, "cell")["charge"] < 90
    assert abs(dist(*(moving["players"][k]["at"] for k in "ab"))-2) < .01
    assert hud(moving, "a")["railAhead"] > 18
    stopped = simulate(moving["checkpoint"], *[step(a={"jump": True}, b=go)]*5)[-1]
    assert hud(stopped, "a")["speed"] < .01
    assert [stopped["players"][k]["ride"] for k in "ab"] == ["seat", "guest"]
    assert len(stopped["checkpoint"]["surfaces"]["0"]["blocks"]["wires"]) == 2
    print("Railway pilot authority, energy, passenger spacing, braking and checkpoint OK")

    # The full track ends at z=-12. Stop on the last tie under continued input.
    terminal = simulate(stopped["checkpoint"], *[forward]*30)[-1]
    assert abs(part(terminal, "engine")["at"][2]+12) < .002
    assert hud(terminal, "a")["railAhead"] < .002
    exited, = simulate(terminal["checkpoint"], step(1, a=opposite, b={"buttons": ["E"]}))
    assert not exited["players"]["b"]["seat"] and exited["players"]["a"]["ride"] == "seat"
    print("Shared auto-stop and independent disembarking OK")

    gap = railway()
    gap["surfaces"]["0"]["blocks"]["parts"].pop(2)
    end = simulate(gap, *[forward]*21)[-1]
    assert abs(part(end, "engine")["at"][2]-4) < .002 and hud(end, "a")["speed"] < .01
    dark = railway()
    dark["surfaces"]["0"]["blocks"]["wires"].pop()
    powerless, = simulate(dark, forward)
    assert part(powerless, "engine")["at"][2] == 12 and not hud(powerless, "a")["running"]
    print("Train stops at a broken segment and refuses to start without power OK")


if __name__ == "__main__":
    trial()
