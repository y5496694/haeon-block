"""Stock races, prices and customer isolation on a shared survival planet."""
from survival_combat import simulate
from survival_vehicles import person, room, kit


def enter():
    return {"buttons": ["E"]}


def press(index):
    return {"buttons": ["LMB"], "hover": index}


def turn(a=None, b=None, frames=1):
    return dict(players={"a": a or {}, "b": b or {}}, frames=frames, persist=True)


def vendor(snapshot, style=0):
    return next(v for v in snapshot["views"]["a"]["blocks"]["vendors"] if v["style"] == style)


def view(snapshot, name="a"):
    return snapshot["views"][name]["state"]


def trial():
    data = room({"a": person(12, 20), "b": person(14, 20)})
    before, menu, bought, toggle, sale, batch, failed = simulate(
        data, turn(frames=3), turn(enter(), enter()), turn(press(64), press(64)),
        turn(press(80)), turn(press(60)), turn(press(81)), turn(press(61)))
    assert all(view(menu, name)["shopOpen"] for name in ("a", "b"))
    assert vendor(before)["armor"]["tier"] == 4 and "떠돌이" in view(menu)["stationLabel"]
    assert "방어구" in view(menu)["makeName4"] and view(menu)["makeOk4"]
    price = int(view(menu)["makeCost4"].split()[1])
    winners = [k for k, player in bought["views"].items() if kit(player)["stock"].get("copperVest")]
    assert winners == ["a"], winners
    assert view(bought)["blockCoins"] == 99-price and view(bought, "b")["blockCoins"] == 99
    assert "재고" in view(bought, "b")["craftNote"] and not view(bought, "b")["makeOk4"]
    assert view(toggle)["selling"] and not view(toggle, "b").get("selling")
    assert kit(sale["views"]["a"])["stock"]["plank"] == 11
    assert view(sale)["blockCoins"] > 99-price and view(batch)["craftBatch"] == 5
    assert view(failed)["blockCoins"] == view(sale)["blockCoins"] and "부족" in view(failed)["craftNote"]
    assert kit(failed["views"]["a"])["stock"]["copperVest"] == 1
    assert vendor(failed)["sold"] == {"copperVest": 1}
    reloaded = simulate(failed["checkpoint"], turn(), turn(enter(), enter()))[-1]
    assert not view(reloaded)["makeOk4"] and not view(reloaded, "b")["makeOk4"]
    print("Two customers, last unit race, tier IV merchant, stable sell rows and stock after restart OK")

    restored = failed["checkpoint"]
    for shop in restored["surfaces"]["0"]["blocks"]["vendors"]:
        shop["restock"] = 2
    kit(restored["profiles"]["b"])["tale"]["coins"] = 0
    opened, miss = simulate(restored, turn(frames=3), turn(enter(), enter()), turn(press(64), press(60)))[-2:]
    assert view(opened)["makeOk4"] and not view(opened, "b")["makeOk0"]
    assert view(miss, "b")["blockCoins"] == 0 and not kit(miss["views"]["b"])["stock"].get("apple")
    assert "코인" in view(miss, "b")["craftNote"]
    print("Stock replenishment, insufficient balance and no partial purchase OK")

    city = room({"a": person(153, 20), "b": person(121, 20)})
    market = simulate(city, turn(frames=3), turn(enter(), enter()))[-1]
    assert "식료품" in view(market)["stationLabel"] and "장비" in view(market, "b")["stationLabel"]
    assert "당근" in view(market)["makeName0"] and "철" in view(market, "b")["makeName0"]
    p = vendor(before, 1)["at"]
    camp = room({"a": person(p[0], p[2]+2, y=p[1]), "b": person(1, 1)})
    cave = simulate(camp, turn(frames=3), turn(enter()))[-1]
    assert "광부" in view(cave)["stationLabel"] and "횃불" in view(cave)["makeName0"]
    assert not view(cave, "b")["shopOpen"]
    print("Two city stalls, distinct wares, underground camp and proximity gate OK")


if __name__ == "__main__":
    trial()
