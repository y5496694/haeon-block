"""One moonfire projectile and one night clock for a whole survival room."""
from survival_combat import simulate
from survival_vehicles import person, room, kit
from survival_market import view, turn
from survival_meadow import mob


def forest(solar=47300):
    a = person(23.5, 0, angle=-6)
    b = person(3.5, 25)
    b["look"] = [-4, 180]
    kit(a).update(stock={"sniperKit": 1}, equipped="sniperKit", bar=["sniperKit"] + ["@hand"] * 8)
    a["blocks"]["combat"] = {"gun": 4, "zoom": 1}
    kit(b)["armor"] = {"tier": 2, "charge": 1}
    data = room({"a": a, "b": b})
    kit(data["surfaces"]["0"])["ecology"] = {"solar": solar, "swim": 100}
    return data


def trial():
    both = simulate(forest(), *[turn(frames=6)] * 19)[-1]
    assert "돌진!" in view(both)["nightThreat"] and "달불!" in view(both, "b")["nightThreat"]
    assert mob(both, 16)[7] and mob(both, 17)[8]
    assert all(mob(both, k) == mob(both, k, "b") for k in (16, 17))
    assert len(mob(both, 17)) == 19
    resume, *hits = simulate(both["checkpoint"], *[turn(frames=6)] * 7)
    assert mob(resume, 17)[8] == mob(both, 17)[8] - 6
    assert mob(resume, 17)[18][2] < mob(both, 17)[18][2] - 1
    assert view(hits[-1])["health"] == 81 and not view(hits[-1])["armorLoss"]
    assert view(hits[-1], "b")["health"] == 100 and view(hits[-1], "b")["armorLoss"] == 16
    assert not view(hits[-1])["bounty"] and not view(hits[-1], "b")["bounty"]
    print("Different targets, single ticking shot, restart mid-flight, armor and bite OK")

    scope = {"holdScope": True}
    fire = {**scope, "buttons": ["LMB"]}
    shot = simulate(forest(), turn(scope, frames=3), turn(fire, frames=6), turn(frames=6))[-1]
    assert not mob(shot, 16)[4] and mob(shot, 16) == mob(shot, 16, "b")
    for p in shot["views"].values():
        assert {d["kind"]: d["count"] for d in kit(p)["drops"]} == {"coal": 2, "powder": 1}

    morning = both["checkpoint"]
    kit(morning["surfaces"]["0"])["ecology"]["solar"] = 64799
    dawn = simulate(morning, turn(frames=1))[-1]
    for p in dawn["views"].values():
        assert p["state"]["clockText"] == "04:00" and not p["state"]["nightEnemies"]
        assert not any(a[0] >= 16 for a in p["blocks"]["wildlife"]) and not kit(p)["drops"]
    print("Shared kill and single loot stack, sunrise clears everyone and live projectile OK")


if __name__ == "__main__":
    trial()
