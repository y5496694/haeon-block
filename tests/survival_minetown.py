"""Independent mining contracts, two stores and shared underground streets."""
from survival_combat import simulate
from survival_vehicles import person, room, kit
from survival_law import squad
from survival_market import enter, press, turn, vendor, view


def trial():
    data = room({"a": person(51, -50, y=-34), "b": person(51, -41, y=-34)})
    start, talk, sale, quest = simulate(
        data, turn(frames=4), turn(enter(), enter()), turn(press(60), enter()), turn(b=enter()))
    for key in ("a", "b"):
        assert view(start, key)["caveZone"] == "호박등시"
        assert view(start, key)["townCount"] == 1
        city = kit(quest["views"][key])["tale"]["cities"][0]
        assert city["underground"] and city["deck"] == -17
    assert "광산 공방" in view(talk)["stationLabel"]
    assert view(talk, "b")["lineName"] == "장로 누리"
    assert kit(sale["views"]["a"])["stock"]["ironPick"] == 1
    assert view(quest, "b")["blockCoins"] == 99 and view(quest, "b")["jobsActive"] == 1
    assert not view(quest)["jobsActive"] and view(quest)["blockCoins"] < 99
    save = quest["checkpoint"]
    restored = simulate(save, turn(frames=4))[-1]
    assert vendor(restored, 5)["sold"] == {"ironPick": 1}
    assert vendor(restored, 6)["armor"]["tier"] == 4
    assert view(restored, "b")["jobsActive"] == 1
    assert len([p for p in restored["views"]["b"]["blocks"]["townsfolk"]
                if p["id"].startswith("patrol/underground/")]) == 4
    data = room({"a": person(51, -32, y=-34), "b": person(51, -32, y=8)})
    same, menu, receipt = simulate(data, turn(frames=3), turn(enter(), enter()), turn(press(60)))
    assert view(same)["townCount"] == 1 and not view(same, "b")["townCount"]
    assert "광부 식당" in view(menu)["stationLabel"] and not view(menu, "b")["shopOpen"]
    assert vendor(receipt, 6)["sold"] == {"stew": 1}
    assert not kit(receipt["views"]["b"])["stock"].get("stew")
    data = room({"a": person(39, -51, y=-34), "b": person(51, -41, y=-34)})
    kit(data["profiles"]["a"])["tale"]["bounty"] = 1700
    kit(data["profiles"]["b"])["tale"]["bounty"] = 20
    chase = simulate(data, turn(frames=4))[-1]
    assert view(chase)["policeStars"] == 5 and view(chase, "b")["policeCaution"]
    assert len(squad(chase)) == 11 and not squad(chase, "b")
    for officer in squad(chase):
        x, y, z = officer["at"]
        assert y == -34 and (abs(x - 51) <= 4 or abs(z + 41) <= 4)
        assert abs(x - 51) < 17 and abs(z + 41) < 14
    resume = simulate(chase["checkpoint"], turn(frames=2))[-1]
    assert len(squad(resume)) == 11 and not squad(resume, "b")
    print("Mine town shared patrol, vendor stocks, separate depths and personal contracts OK")


if __name__ == "__main__":
    trial()
