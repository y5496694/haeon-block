"""Shared air supply, distinct errands and submarine equipment stock."""
from survival_combat import simulate
from survival_vehicles import person, room, kit
from survival_market import enter, press, turn, vendor, view


def trial():
    data = room({"a": person(-67, 46, y=-32), "b": person(-67, 29, y=-32)})
    for p in data["profiles"].values():
        kit(p)["ecology"] = {"swim": 41}
    start, talk, sale, quest = simulate(
        data, turn(frames=4), turn(enter(), enter()), turn(press(60), enter()), turn(b=enter()))
    assert all(view(start, k)["inHabitat"] and view(start, k)["breath"] > 41 for k in ("a", "b"))
    assert vendor(start, 4)["armor"]["tier"] == 4
    assert "잠수 상점" in view(talk)["stationLabel"] and view(talk, "b")["lineName"] == "장로 누리"
    assert kit(sale["views"]["a"])["stock"]["oxygen"] == 1
    assert view(quest, "b")["blockCoins"] == 99 and view(quest, "b")["jobsActive"] == 1
    assert not view(quest)["jobsActive"]
    save = quest["checkpoint"]
    voyage = save["surfaces"]["0"]["blocks"]["voyage"]
    assert voyage["base"] == -36
    voyage["edits"].append([-3, 1, 4926, 0])
    wet = simulate(save, turn(frames=6))[-1]
    for name in ("a", "b"):
        assert view(wet, name)["underwater"] and not view(wet, name)["inHabitat"]
        assert not view(wet, name)["harborOnline"]
        assert view(wet, name)["breath"] < view(quest, name)["breath"]
    save = wet["checkpoint"]
    save["surfaces"]["0"]["blocks"]["voyage"]["edits"] = [[-3, 1, 4926, 10]]
    dry = simulate(save, turn(frames=6))[-1]
    assert all(view(dry, name)["inHabitat"] and not view(dry, name)["swim"] for name in ("a", "b"))
    assert vendor(dry, 4)["sold"] == {"oxygen": 1}
    assert kit(dry["views"]["b"])["tale"]["cities"][0]["deck"] == -16
    assert view(dry, "b")["jobsActive"] == 1
    print("Harbor shared air, tier IV outfitter, personal elder quest, stock and breach recovery OK")


if __name__ == "__main__":
    trial()
