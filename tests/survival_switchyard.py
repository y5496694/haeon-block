from survival_rail import railway
from survival_vehicles import step, simulate, hud, part, go


def bend(left=False, crossing=True):
    data = railway()
    scene = data["surfaces"]["0"]["blocks"]
    direction = -1 if left else 1
    scene["parts"][2:4] = [
        dict(id="elbow", kind="bendRail", at=[5+3*direction, 6, -5], yaw=-90 if left else 0),
        dict(id="junction", kind="crossRail" if crossing else "rail", at=[5+12*direction, 6, -8],
             yaw=0 if crossing else 90),
        dict(id="end", kind="rail", at=[5+20*direction, 6, -8], yaw=90),
    ]
    for row in [*scene["parts"], *data["profiles"].values()]:
        row["at"][2] += 8 if left else 14
        if left:
            row["at"][0] += 6
    return data


def crossroads():
    from survival_vehicles import person
    data = railway()
    data['profiles']['b'] = person(11, 5, 'pilotB', 8)
    data['profiles']['b']['look'] = [-6, 90]
    scene = data['surfaces']['0']['blocks']
    scene['parts'][1]['kind'] = 'crossRail'
    scene['parts'] += [
        dict(id='east', kind='rail', at=[13, 6, 4], yaw=90),
        dict(id='west', kind='rail', at=[-3, 6, 4], yaw=90),
        dict(id='trainB', kind='locomotive', at=[13, 6.32, 4], yaw=90),
        dict(id='pilotB', kind='control', at=[11, 8, 5], on=True, yaw=90),
        dict(id='guestB', kind='chair', at=[11, 8, 3], yaw=90),
        dict(id='cellB', kind='battery', at=[14, 8, 5], charge=91, yaw=90),
    ]
    scene['links'] += [dict(a='trainB', b=k, pins=4) for k in ('pilotB', 'guestB', 'cellB')]
    scene['wires'] += [dict(a='cellB', b=k) for k in ('pilotB', 'trainB')]
    return data


def trial():
    from math import dist
    cruising = step(a=go, b={"move": [1, -1]})
    reverse = step(a={"move": [0, -1]}, b=go)
    # Reconnect while both riders are turning. Preserve a shared chassis and
    # the camera offset of each explorer through a full forward/reverse trip.
    for left in (False, True):
        scene = bend(left)
        scene["profiles"]["b"]["look"] = [-20, 35]
        sign = 1 if left else -1
        corner = simulate(scene, *[cruising]*24)[-1]
        train = part(corner, "engine")
        assert 37 < train["yaw"]*sign < 55
        assert 7.96 < hud(corner, "a")["speed"] < 8.02 and hud(corner, "a")["railCurve"] == -sign
        pilot, passenger = (corner["players"][k] for k in "ab")
        assert abs(dist(pilot["at"], passenger["at"])-2) < .001
        assert abs(pilot["look"][1]-train["yaw"]) < .01
        assert abs(passenger["look"][1]-35-train["yaw"]) < .01
        after = simulate(corner["checkpoint"], *[cruising]*31)
        assert any(hud(p, "a")["railCrossing"] for p in after)
        end = after[-1]
        assert hud(end, "a")["onRail"] and hud(end, "a")["speed"] < .01
        assert abs(part(end, "engine")["at"][0]-(-9 if left else 25)) < .01
        assert abs(end["players"]["b"]["look"][1]-(35+sign*90)) < .01
        back = simulate(end["checkpoint"], *[reverse]*54)[-1]
        assert abs(part(back, "engine")["at"][2]-(20 if left else 26)) < .01
        assert abs(back["players"]["b"]["look"][1]-35) < .01
        assert hud(back, "b")["passenger"]
        assert len(back["checkpoint"]["surfaces"]["0"]["blocks"]["links"]) == 3
    print("Shared left and right curves, 8 m/s limit, passenger angle, crossing and restart OK")

    # A barrier on the crossing must stop the train before the front reaches
    # the obstacle. Clearing it allows a restart without having to re-board.
    data = bend()
    data["surfaces"]["0"]["blocks"]["parts"].append(
        dict(id="stop", kind="brick", at=[17, 6.32, 6]))
    blocked = simulate(data, *[cruising]*44)[-1]
    assert hud(blocked, "a")["railBlocked"] and hud(blocked, "a")["speed"] < .02
    assert part(blocked, "stop")["hp"] == 1
    save = blocked["checkpoint"]
    blocks = save["surfaces"]["0"]["blocks"]
    blocks["parts"] = [b for b in blocks["parts"] if b["id"] != "stop"]
    cleared = simulate(save, *[cruising]*28)[-1]
    assert not hud(cleared, "a")["railBlocked"]
    assert abs(part(cleared, "engine")["at"][0]-25) < .01
    print("Shared braking for blocked crossing and restart after clearance OK")

    # Take turns through the two axes, then deliberately enter together.
    a = step(a=go, b={})
    b = step(a={}, b=go)
    both = step(a=go, b=go)
    safe = simulate(crossroads(), *[a]*29, *[b]*26)[-1]
    assert abs(part(safe, "engine")["at"][2]+12) < .01
    assert abs(part(safe, "trainB")["at"][0]+3) < .01
    assert len(safe["views"]["a"]["blocks"]["links"]) == 6
    crash = simulate(crossroads(), *[both]*10)[-1]
    assert all(0 < part(crash, key)["hp"] < .8 for key in ("engine", "trainB"))
    assert len(crash["views"]["a"]["blocks"]["links"]) < 6
    assert part(crash, "engine")["at"][2] > 8 and part(crash, "trainB")["at"][0] > 9
    print("Two drivers take turns on crossing, simultaneous impact damages both vehicles OK")


if __name__ == "__main__":
    trial()
