"""The same freighter, quest ledger and police are visible to two explorers."""
from survival_combat import simulate
from survival_market import turn, view, vendor, press
from survival_vehicles import orbit, kit, use
from survival_law import squad


def launch():
    data = orbit()
    data["surfaces"]["0"]["blocks"]["parts"][0]["navigation"]["position"] = [0, 4870, -802]
    return data


def move(save, key, x, z):
    person = save["profiles"][key]
    person["at"] = person["blocks"]["voyage"]["at"] = [x, 26, z]
    person["velocity"] = [0, 0, 0]


def trial():
    board = dict(buttons=["R"])
    city = dict(buttons=["F"])
    wait = turn(frames=4)
    _, split, docked = simulate(launch(), wait, turn(board, city), wait)
    assert split["players"]["a"]["at"] == [97, 26, 9]
    assert split["players"]["b"]["at"] == [1, 26, 63]
    assert all(view(docked, p)["worldZone"] == 4 for p in "ab")
    chart = docked["checkpoint"]
    move(chart, "a", 97, 1)
    move(chart, "b", 1, -2)
    _, talk, bought, quest = simulate(chart, wait, turn(use, use), turn(press(60), use), turn(b=use))
    assert "우주 상인" in view(talk)["stationLabel"] and view(talk, "b")["lineName"] == "장로 누리"
    assert vendor(bought, 11)["sold"] == {"oxygen": 1}
    assert view(quest, "b")["jobsActive"] == 1 and not view(quest)["jobsActive"]
    saved, _, _, paid = simulate(quest["checkpoint"], wait, *[turn(b=use)]*3)
    assert vendor(saved, 11)["sold"] == {"oxygen": 1}
    assert view(paid, "b")["blockCoins"] == 129 and view(paid, "b")["shardCount"] == 8
    assert view(paid)["blockCoins"] == 87 and view(paid)["shardCount"] == 7
    assert kit(paid["views"]["b"])["stock"]["circuit"] == 1
    chart = paid["checkpoint"]
    move(chart, "b", 95, 1)
    _, _, _, race = simulate(chart, turn(b=dict(buttons=['K'])), wait, turn(use, use), turn(press(60), press(60)))
    assert vendor(race, 11)["sold"] == {"oxygen": 3}
    assert kit(race["views"]["a"])["stock"]["oxygen"] == 2
    assert kit(race["views"]["b"])["stock"]["oxygen"] == 1
    chart = race["checkpoint"]
    move(chart, "a", 97, 9)
    move(chart, "b", 1, 63)
    _, _, home = simulate(chart, wait, turn(use, use), wait)
    assert view(home)["driver"] == "sseat" and view(home, "b")["passenger"]
    assert view(home)["blockCoins"] == 75 and view(home, "b")["blockCoins"] == 117
    print("Two gates, common freighter stock, individual quests and coins, reconnection, departure OK")
    data = launch()
    kit(data["profiles"]["a"])["tale"]["bounty"] = 1800
    _, _, alert = simulate(data, wait, turn(board, city), wait)
    assert view(alert)["policeStars"] == 5 and view(alert, "b")["policeStars"] == 0
    assert len(squad(alert)) == 11, len(squad(alert))
    for g in squad(alert):
        x, y, z = g["at"]
        assert 84 <= x <= 111 and y == 26 and abs(z) <= 22, g["at"]
    print("Five-star response on cargo deck with independent wanted levels OK")


def guards():
    from survival_citizens import shoot
    both = dict(buttons=["R"])
    wait = turn(frames=3)
    arrived = simulate(launch(), wait, turn(both, both), wait)[-1]
    data = arrived["checkpoint"]
    move(data, "a", 97, 2)
    move(data, "b", 95, 1)
    player = data["profiles"]["a"]
    player["look"] = [-4, 0]
    kit(player).update(bar=["sniperKit"]+["@hand"]*8, equipped="sniperKit", stock={"sniperKit": 1})
    player["blocks"]["combat"].update(gun=4, zoom=1)
    _, menu, hit = simulate(data, wait, turn(b=use), turn(shoot(), frames=4))
    assert view(menu, "b")["shopOpen"]
    merchant = vendor(hit, 11)
    escorts = [g for g in hit["views"]["a"]["blocks"]["townsfolk"] if g.get("employer") == merchant["id"]]
    assert view(hit)["armorHitTier"] == 4 and merchant["hp"] == 80 and merchant["armor"]["charge"] == 0
    assert not view(hit, "b")["shopOpen"] and view(hit)["policeStars"] == 1
    assert len(escorts) == 2 and all(g["alert"] and g["target"] == "a" for g in escorts)
    saved = hit["checkpoint"]
    saved["profiles"]["a"]["blocks"]["combat"].update(cooldown=0)
    killed = simulate(saved, turn(shoot(), frames=4))[-1]
    assert vendor(killed, 11)["respawn"] > 0 and view(killed)["hitType"] == "kill"
    assert view(killed)["bounty"] == 340 and view(killed, "b")["bounty"] == 0
    drops = kit(killed["views"]["a"])["drops"]
    assert any(d["kind"] == "@coin" for d in drops) and len(drops) >= 3
    print("Armour, retaliation, guards, police witnesses and stock drops on freighter OK")


if __name__ == "__main__":
    trial()
    guards()
