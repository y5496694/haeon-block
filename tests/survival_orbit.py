"""Docking on a shared orbital deck with independent pilots and passengers."""
from survival_vehicles import orbit, step, hud, use, simulate, person, room, machine


def terra():
    data = orbit()
    data["surfaces"]["0"]["blocks"]["parts"][0]["navigation"]["position"] = [0, 3690, 0]
    return data


def trial():
    dock = dict(buttons=["F"])
    wait = step(a={}, b={})
    fast = dict(wait, persist=False)
    launch, refused, guide, *_, ready = simulate(
        terra(), wait, step(a={}, b=dock), step(a=dock, b={}), *([fast] * 100), wait)
    assert hud(launch, "a")["dockState"] == 1 and hud(launch, "b")["dockState"] == 4
    assert hud(refused, "a")["dockState"] == 1 and hud(guide, "a")["dockState"] == 2
    for actor in ("a", "b"):
        info = hud(ready, actor)
        assert info["dockState"] == 3 and abs(info["dockDistance"] - 258) < 1
    _, split, both, city = simulate(ready["checkpoint"], wait, step(a={}, b=dock), step(a=dock, b={}), wait)
    assert split["players"]["a"]["planet"] == 0 and split["players"]["b"]["planet"] == 4
    assert hud(split, "a")["driver"] == "sseat" and hud(split, "b")["orbitalCity"] == "새별항"
    assert both["players"]["a"]["at"] != both["players"]["b"]["at"]
    for actor in ("a", "b"):
        x, y, z = both["players"][actor]["at"]
        assert y == 26 and (x-1)**2 + (z-63)**2 < 13
        info = hud(city, actor)
        assert info["planetIndex"] == 0 and info["worldZone"] == 4
        assert info["blockCoins"] == 99 and info["shardCount"] == 7 and not info["space"]
    parked = city["checkpoint"]["surfaces"]
    assert parked["4"]["blocks"]["voyage"]["orbital"] and len(parked["0"]["blocks"]["parts"]) >= 6
    saved, _, returned = simulate(city["checkpoint"], wait, step(a=use, b=use), wait)
    assert hud(saved, "a")["worldZone"] == 4 and hud(saved, "b")["worldZone"] == 4
    assert returned["players"]["a"]["ride"] == "sseat"
    assert returned["players"]["b"]["ride"] == "sguest" and hud(returned, "b")["passenger"]
    assert all(hud(returned, p)["space"] and hud(returned, p)["dockState"] == 3 for p in ("a", "b"))
    print("Shared orbital port, pilot guidance, passenger docking, separation, reconnect and seating OK")


def party_arrivals():
    # All ships reach the same physical port, but seats on the parked ships
    # remain private to each return route until someone actually takes one.
    crew = "abcdefghijkl"
    data = room({u: person(i*23, 1, u+"seat", 3601) for i, u in enumerate(crew)})
    for i, u in enumerate(crew):
        machine(data, u, 23*i, 4, "starframe")
    for part in data["surfaces"]["0"]["blocks"]["parts"]:
        if part["kind"] == "starframe":
            part["navigation"]["position"] = [0, 4870, -802]
    wait = step(**{u: {} for u in crew})
    arrive = step(**{u: dict(buttons=["F"]) for u in crew})
    leave = step(**{u: use for u in crew})
    ready, landed = simulate(data, wait, arrive)
    for u in crew:
        assert hud(ready, u)["dockState"] == 3 and hud(landed, u)["worldZone"] == 4
    assert len({tuple(landed["players"][u]["at"]) for u in crew}) == len(crew)
    saved, back = simulate(landed["checkpoint"], wait, leave)
    for u in crew:
        assert hud(saved, u)["worldZone"] == 4 and hud(back, u)["driver"] == u+"seat"
    # Sorting this passenger before the pilot must not clear automatic guidance.
    data = terra()
    people = data["profiles"]
    people["a"], people["b"] = people["b"], people["a"]
    pair = step(a={}, b={})
    _, guide, *_, docked = simulate(data, pair, step(a={}, b=dict(buttons=["F"])),
                                   *([dict(pair, persist=False)] * 100), pair)
    assert hud(guide, "b")["dockState"] == 2 and hud(docked, "a")["dockState"] == 3
    print("12 ships, 12 different arrivals, restart, return and passenger-first approach OK")


if __name__ == "__main__":
    trial()
    party_arrivals()
