"""City stores, personal contracts, crime and public flight reservations."""
from math import dist

from survival_citizens import world
from survival_combat import simulate
from survival_hijack import car
from survival_law import squad
from survival_market import turn, view, vendor, press
from survival_vehicles import person, room, kit, use, go


def sky(x=137, z=-115, yaw=0):
    player = person(x, z, y=78)
    player["look"] = [-6, yaw]
    return player


def trial():
    data = room({"a": sky(121, -125), "b": sky()})
    start, hello, sale, contract = simulate(
        data, turn(frames=3), turn(use, use), turn(press(60), use), turn(b=use))
    for key in ("a", "b"):
        assert view(start, key)["skyCity"] == "바람누리"
        assert kit(start["views"][key])["tale"]["cities"][0]["deck"] == 39
    assert "비행 공방" in view(hello)["stationLabel"]
    assert view(hello, "b")["lineName"] == "장로 누리"
    assert vendor(sale, 7)["sold"] == {"propeller": 1}
    assert kit(sale["views"]["a"])["stock"]["propeller"] == 1
    assert view(contract, "b")["jobsActive"] == 1 and not view(contract)["jobsActive"]
    restore, one, two, paid = simulate(contract["checkpoint"], turn(frames=4), *[turn(b=use)]*3)
    assert view(restore, "b")["jobsActive"] and vendor(restore, 7)["sold"] == {"propeller": 1}
    assert view(paid, "b")["blockCoins"] == 129 and view(paid, "b")["shardCount"] == 8
    assert view(paid)["blockCoins"] < 99 and view(paid)["shardCount"] == 7
    assert kit(paid["views"]["b"])["stock"]["feather"] == 2

    data = room({"a": sky(153, -125), "b": person(153, -125)})
    above, goods, purchase = simulate(data, turn(frames=3), turn(use, use), turn(press(60)))
    assert "구름 상회" in view(goods)["stationLabel"] and not view(goods, "b")["shopOpen"]
    assert not view(above, "b")["skyCity"] and view(above)["townCount"] == 1
    assert not any(c["deck"] == 39 for c in kit(above["views"]["b"])["tale"]["cities"])
    assert vendor(purchase, 8)["sold"] == {"cloudFlower": 1}
    assert not kit(purchase["views"]["b"])["stock"].get("cloudFlower")
    print("Shared stores, separate layers, quest, income and reconnect OK")

    data = room({"a": sky(182, -113, -90), "b": sky(137, -68, 180)})
    before, seized = simulate(data, turn(frames=3), turn(use))
    assert view(before)["canHijack"] and view(before, "b")["canHijack"]
    assert view(seized)["running"] and view(seized)["policeStars"] == 2
    assert len(squad(seized)) == 5 and not view(seized, "b")["bounty"]
    assert car(seized)["at"][1] >= 78
    assert world(seized)["parts"] == seized["views"]["b"]["blocks"]["parts"]
    assert sorted(p["kind"] for p in world(seized)["parts"]) == ["battery", "chair", "control", "engine", "wheels"]
    away = simulate(seized["checkpoint"], *[turn(go, frames=6)]*8)[-1]
    assert dist(car(away)["at"], car(seized)["at"]) > 2.5 and car(away)["at"][1] > 77
    assert away["players"]["a"]["seat"] and not away["players"]["b"]["seat"]
    data = room({"a": sky(), "b": sky(153, -125)})
    kit(data["profiles"]["a"])["tale"]["bounty"] = 1700
    kit(data["profiles"]["b"])["tale"]["bounty"] = 55
    raid = simulate(data, turn(frames=4))[-1]
    assert view(raid)["policeStars"] == 5 and view(raid, "b")["policeCaution"]
    assert len(squad(raid)) == 11 and not squad(raid, "b")
    assert all(g["at"][1] == 78 and g["armor"]["tier"] == 4 for g in squad(raid))
    traffic = [g for g in world(raid)["townsfolk"] if g["job"] in (6, 7, 8) and "/sky/" in g["id"]]
    assert len(traffic) == 5 and sum(bool(g.get("alert")) for g in traffic) == 2
    print("Shared stolen vehicle, five traffic actors, air support and independent city raid OK")

    # A books the first seat and leaves. B can take the seat, and A must
    # reclaim another one upon reconnecting while still parked at the pad.
    data = room({"a": person(137, -11), "b": person(139, -10)})
    data["surfaces"]["0"]["blocks"]["voyage"]["clock"] = 100
    ready, initial, gone, returned = simulate(
        data, turn(frames=3), turn(use), dict(players={"b": use}, frames=1, persist=True), turn(frames=2))
    assert view(initial)["skySeat"] == view(gone, "b")["skySeat"] == 1
    assert view(returned, "b")["skySeat"] == 1 and view(returned)["skySeat"] == 2
    assert dist(returned["players"]["a"]["at"], returned["players"]["b"]["at"]) > 1
    print("No duplicate helicopter seats when an offline player reconnects OK")


if __name__ == "__main__":
    trial()
