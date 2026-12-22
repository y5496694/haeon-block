"""Shared flight clock and independent seats on local helicopter routes."""
from survival_combat import simulate
from survival_vehicles import person, room
from survival_market import enter, turn, view


def trial():
    data = room({"a": person(137, -11), "b": person(139, -10)})
    data["surfaces"]["0"]["blocks"]["voyage"]["clock"] = 267
    start, both, fly = simulate(data, turn(frames=3), turn(enter(), enter()), turn(frames=6))
    assert view(start)["skyPort"] == view(start, "b")["skyPort"] == 1
    assert view(both)["skyRide"] and view(both, "b")["skyRide"]
    assert {view(fly)["skySeat"], view(fly, "b")["skySeat"]} == {1, 2}
    assert fly["players"]["a"]["seat"] and fly["players"]["b"]["seat"]
    save = fly["checkpoint"]
    save["surfaces"]["0"]["blocks"]["voyage"]["clock"] = 630
    middle = simulate(save, turn(enter(), enter(), frames=5))[-1]
    for k in ("a", "b"):
        assert middle["players"][k]["at"][1] > 90 and view(middle, k)["skyRide"]
        assert view(middle, k)["skySeat"] == view(fly, k)["skySeat"]
    save = middle["checkpoint"]
    save["surfaces"]["0"]["blocks"]["voyage"]["clock"] = 896
    out, back = simulate(save, turn(frames=6), turn(enter()))
    for k in ("a", "b"):
        assert view(out, k)["skyCity"] == "바람누리" and not view(out, k)["skyRide"]
        assert view(out, k)["skyPort"] == -1 and out["players"][k]["at"][1] == 78
    assert out["players"]["a"]["at"] != out["players"]["b"]["at"]
    assert view(back)["skyRide"] and not view(back, "b")["skyRide"]
    save = back["checkpoint"]
    save["surfaces"]["0"]["blocks"]["voyage"]["clock"] = 1797
    landed = simulate(save, turn(frames=6))[-1]
    assert landed["players"]["a"]["at"][1] == 6 and not view(landed)["skyRide"]
    assert landed["players"]["b"]["at"][1] == 78 and view(landed, "b")["skyCity"]
    # Check all seats of a full server, including assignments on opposite routes.
    party = {str(i): person(134 + (i % 4) * 2, -12 + (i // 4) * 2) for i in range(8)}
    for split in (False, True):
        if split:
            for i in range(4, 8):
                party[str(i)] = person(134 + (i % 4) * 2, -77, y=78)
        group = room(party)
        group["surfaces"]["0"]["blocks"]["voyage"]["clock"] = 244
        setup = dict(players={k: {} for k in party}, frames=2, persist=True)
        board = dict(players={k: enter() for k in party}, frames=1, persist=True)
        group_flight = simulate(group, setup, board, setup)[-1]
        cabins = {(view(group_flight, k)["skyPort"], view(group_flight, k)["skySeat"]) for k in party}
        assert all(view(group_flight, k)["skyRide"] for k in party)
        assert len(cabins) == 8
        assert sum(1 for sign, seat in cabins if sign < 0) == (4 if split else 0)
        if not split:
            group = group_flight["checkpoint"]
            group["surfaces"]["0"]["blocks"]["voyage"]["clock"] = 899
            exit_frame = simulate(group, setup)[-1]
            exits = {tuple(exit_frame["players"][k]["at"]) for k in party}
            assert len(exits) == 8 and all(at[1] == 78 for at in exits)
    print("Shared shuttle seats, clock, checkpoint, independent return and sky district OK")


def disruptions():
    from math import dist
    from survival_vehicles import step, use, kit

    def apron():
        data = room({"a": person(137, -11), "b": person(139, -10)})
        surface(data)["voyage"].update(clock=267, skyAxis=-1, base=-36)
        return data

    def surface(data):
        return data["surfaces"]["0"]["blocks"]

    def edit(x, y, z, value):
        return [x >> 4, z >> 4, (y+36)*256+(z & 15)*16+(x & 15), value]

    def barrier(data, high):
        surface(data)["parts"].append(dict(id="shed", kind="wall8x2x8",
                                           at=[137, 78, -77] if high else [137, 6, -12.75]))

    idle, board = step(3, a={}, b={}), step(1, a=use, b=use)
    for high in (False, True):
        data = apron()
        barrier(data, high)
        denied = simulate(data, idle, board)[-1]
        for who in "ab":
            state = view(denied, who)
            assert not state["skyRide"] and not state["skySeat"] and not state["talkAvailable"]
            assert ("공중 헬기장" if high else "지상 헬기장") in state["townAction"]
            assert denied["players"][who]["at"][1] == 6
    for edits in ([edit(68, 17, -6, 3)], [edit(68, 48, -39, 3 + (15 << 8))],
                  [edit(67, 2, -5, 0), edit(67, 2, -7, 0)]):
        data = apron()
        surface(data)["voyage"]["edits"] = edits
        denied = simulate(data, idle, board)[-1]
        assert "장애물" in view(denied)["townAction"] and not view(denied, "b")["skyRide"]
        surface(data)["voyage"]["edits"] = []
        ready = simulate(data, idle, board)[-1]
        assert view(ready)["skyRide"] and view(ready, "b")["skyRide"]
    print("Ground and destination obstruction, high cut cells, damaged skid support and repair OK")

    for when in (170, 520):
        data = apron()
        surface(data)["voyage"]["clock"] = when
        reserved = simulate(data, idle, board)[-1]
        assert view(reserved)["skySeat"] and view(reserved)["skyRide"] == (when < 300)
        data = reserved["checkpoint"]
        barrier(data, False)
        aborted = simulate(data, idle)[0]
        assert all(not view(aborted, k)["skySeat"] and aborted["players"][k]["at"][1] == 6 for k in "ab")
        assert dist(*[p["at"] for p in aborted["players"].values()]) > 1.2
    print("Construction cancels a booking or a departure without trapping passengers OK")

    data = simulate(apron(), idle, board)[-1]["checkpoint"]
    surface(data)["voyage"]["clock"] = 898
    barrier(data, True)
    held, cancelled = simulate(data, idle, board)
    for snap in (held, cancelled):
        assert {view(snap, k)["skySeat"] for k in "ab"} == {1, 2}
        for k in "ab":
            assert view(snap, k)["skyRide"] and "복귀" in view(snap, k)["townAction"]
            assert kit(snap["views"][k])["skyTrip"] == -3 and snap["players"][k]["at"][1] > 86
    data = held["checkpoint"]
    surface(data)["voyage"]["clock"] = 1798
    returned = simulate(data, idle)[0]
    assert all(not p["seat"] and p["grounded"] and p["at"][1] == 6 for p in returned["players"].values())
    assert dist(*[p["at"] for p in returned["players"].values()]) > 1.2
    print("Occupied approach closes after takeoff, both stay aboard through reversal and restart OK")

    data = apron()
    data["profiles"]["b"] = person(139, -77, y=78)
    both = simulate(data, idle, board)[-1]["checkpoint"]
    surface(both)["voyage"]["clock"] = 597
    surface(both)["parts"] = [dict(id="beam", kind="wall8x2x8", at=[148.5, 108, -28])]
    cross = simulate(both, idle)[-1]
    positions = [p["at"] for p in cross["players"].values()]
    assert min(p[1] for p in positions) > 119
    # Seats rotate with the hull. Check 3D separation and the side of each lane.
    assert dist(*positions) > 20 and positions[1][0] < 137 < positions[0][0]
    assert all(view(cross, k)["skyRide"] for k in "ab")
    print("Separation and raised flight path over a high beam, both directions OK")

    party = {str(i): person(134+(i%4)*2, -12+(i//4)*2) for i in range(8)}
    data = apron()
    data["profiles"] = party
    ready = step(2, **{p: {} for p in party})
    flight = simulate(data, ready, step(1, **{p: use for p in party}))[-1]["checkpoint"]
    surface(flight)["voyage"]["clock"] = 899
    surface(flight)["parts"] = [dict(id="crate", kind="chest", at=[133, 78, -79.8])]
    flight["profiles"]["x"] = person(141, -79.79, y=78)
    move = step(4, **{p: {} for p in flight["profiles"]})
    landed = simulate(flight, move)[-1]
    positions = [p["at"] for p in landed["players"].values()]
    assert all(p[1] == 78 and dist(p, [133, 78, -79.8]) > 1.6 for p in positions)
    assert all(dist(p, q) > 1.3 for i, p in enumerate(positions) for q in positions[:i])
    assert all(not p["seat"] for p in landed["players"].values())
    print("All eight arrivals avoid a blocked exit, each other and a waiting pedestrian OK")


if __name__ == "__main__":
    trial()
    disruptions()
