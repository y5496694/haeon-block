"""Two survival swimmers in different pressure zones of the same ocean."""
from survival_combat import simulate
from survival_market import turn, view
from survival_vehicles import person, room, kit


def trial():
    data = room({"a": person(-79, 1, y=-43), "b": person(-79, 3, y=-6)})
    dive = {"push": True}
    up = {"jump": True}
    first, below, back = simulate(data, turn(dive, dive, 6), turn(dive, dive, 6), turn(up, up, 6))
    a, b = view(below), view(below, "b")
    assert a["swim"] and a["underwater"] and a["deepSea"] and a["waterDepth"] >= 40, a.get("waterInfo")
    assert a["seabedDepth"] >= 50 and 50 <= a["waterPressure"] <= 53
    assert b["swim"] and not b["deepSea"] and b["waterDepth"] < 6
    assert a["breath"] < b["breath"] < 100 and not a["ascendNow"]
    assert back["players"]["a"]["at"][1] > below["players"]["a"]["at"][1] < first["players"]["a"]["at"][1]
    restored, = simulate(back["checkpoint"], turn(up, up, 6))
    assert view(restored)["deepSea"] and view(restored)["breath"] < view(back)["breath"]
    assert view(restored)["seabedDepth"] == a["seabedDepth"]
    print("Shared ocean, independent pressure, ascent and host save/restart OK")

    for k in ("a", "b"):
        kit(data["profiles"][k])["ecology"] = {"swim": 52}
    load, = simulate(data, turn(dive, dive))
    assert view(load)["ascendNow"] and not view(load, "b")["ascendNow"]
    print("Deep ascent warning for one swimmer only OK")

    # Both clients see the original 56 m vent. Removing its iron cap must
    # open a flooded cavity on the server and grant ore to just one miner.
    data = room({"a": person(-75, -3, y=-55, angle=-88), "b": person(-74.2, -2.2, y=-44)})
    kit(data["profiles"]["a"]).update(stock={"gemPick": 1}, bar=["gemPick"] + ["@hand"] * 8,
                                      equipped="gemPick", focus=0)
    hit = dict(push=True, holdFire=True, buttons=["LMB"])
    before, cut, *later = simulate(data, turn(dive, dive), turn(hit, dive), *[turn(dive, dive, 6) for _ in range(6)])
    assert view(before)["seabedDepth"] == view(before, "b")["seabedDepth"] == 56
    assert view(later[-1])["seabedDepth"] == view(later[-1], "b")["seabedDepth"] == 58
    assert kit(later[-1]["views"]["a"])["stock"]["ironOre"] == 1
    assert not kit(later[-1]["views"]["b"])["stock"].get("ironOre")
    restored, = simulate(later[-1]["checkpoint"], turn(dive, dive))
    assert view(restored, "b")["seabedDepth"] == 58
    assert kit(restored["views"]["a"])["stock"]["ironOre"] == 1
    print("Mined vent, shared water refill, ore pickup and persistent depth OK")


if __name__ == "__main__":
    trial()
