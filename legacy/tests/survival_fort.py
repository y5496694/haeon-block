"""Fort alarms, independent player targets, queued attacks and personal mission credit."""
from copy import deepcopy

from survival_vehicles import go, hud, machine, person, room, simulate, step


def scenario():
    # The driver is always first in the shared simulation, 167 m from the gate.
    data = room(dict(a=person(-5, 0, "tseat"), b=person(-7, -166.8, y=0)))
    machine(data, "t", -4, 2)
    return data


def squad(frame):
    return frame["checkpoint"]["surfaces"]["0"]["blocks"]["combat"]["guards"]


def mission(data):
    for profile in data["profiles"].values():
        jobs = [[0, 2, 0, 0] for _ in range(7)] + [[32, 1, 0, 0]]
        profile["blocks"]["playKit"]["tale"]["cities"] = [dict(x=54, z=-10, world=0, jobs=jobs)]


def quest(frame, who):
    return frame["views"][who]["blocks"]["playKit"]["tale"]["cities"][0]["jobs"][-1][2]


def alarm():
    data = scenario()
    data["profiles"]["c"] = person(4, -187, y=0)
    frames = simulate(data, *[step(a={}, b={}, c={})]*9)
    assert frames[0]["players"]["a"]["seat"]
    sword, rifle, *_ = squad(frames[0])
    assert sword["shout"] and sword["target"] == "b" and rifle["target"] == "c"
    assert all(g["alert"] and g["target"] in ("b", "c") for g in squad(frames[0]))
    assert [frames[-1]["players"][i]["hp"] for i in "abc"] == [100, 84, 92]
    for who in "abc":
        shots = [s for f in frames for s in f["views"][who]["sounds"] if s["asset"] == "shot"]
        assert bool(shots) == (who != "a")
    protected = scenario()
    protected["profiles"]["b"]["respawnShield"] = 100
    safe, = simulate(protected, step(a={}, b={}))
    assert not any(g["alert"] for g in squad(safe))
    print("Three explorers at two gates, independent melee and rifle targets, grace and local sound OK")


def sight_and_reach():
    data = simulate(scenario(), step(1, a={}, b={}))[0]["checkpoint"]
    for g in data["surfaces"]["0"]["blocks"]["combat"]["guards"][1:]:
        g["hp"] = 0
    # A falling player is visible but still well above the sword arc.
    data["profiles"]["b"] = person(-7, -166.8, y=12)
    high = simulate(data, *[step(a={}, b={})]*8)[-1]
    assert squad(high)[0]["target"] == "b" and not squad(high)[0]["windup"]
    assert high["players"]["b"]["hp"] == 100 and high["players"]["b"]["at"][1] > 5
    # C is closer but behind the tower, B farther along the unblocked road.
    data["profiles"]["b"] = person(9, -169, y=0)
    data["profiles"]["c"] = person(-7, -182, y=0)
    seen, = simulate(data, step(a={}, b={}, c={}))
    assert squad(seen)[0]["target"] == "b"
    print("Vertical sword reach and nearer player behind the gate tower OK")


def pursuit():
    start = scenario()
    attack = simulate(start, *[step(a={}, b={})]*7)[-1]
    assert squad(attack)[0]["windup"] == 1
    data = attack["checkpoint"]
    data["profiles"]["c"] = person(-7, -167.5, y=0)
    again, = simulate(data, step(2, a={}, b={}, c={}))
    assert again["players"]["b"]["hp"] == 84 and again["players"]["c"]["hp"] == 100
    assert squad(again)[0]["target"] == "b"
    # First sight of a new intruder never transfers a queued sword strike.
    changed, gone = simulate(data, step(2, a={}, c={}), step(2, a={}))
    assert squad(changed)[0]["target"] == "c" and changed["players"]["c"]["hp"] == 100
    assert all(not g["alert"] and not g["windup"] for g in squad(gone))
    # Last position is enough to restore an older room's unfinished attack.
    old = deepcopy(data)
    for guard in old["surfaces"]["0"]["blocks"]["combat"]["guards"]:
        guard.pop("target", None)
    legacy, = simulate(old, step(2, a={}, b={}, c={}))
    assert legacy["players"]["b"]["hp"] == 84 and legacy["players"]["c"]["hp"] == 100
    # The target escaped normal sight but is still on this planet.
    data["profiles"]["b"] = person(5, 8)
    chase, = simulate(data, step(2, a={}, b={}, c={}))
    g = squad(chase)[0]
    assert g["target"] == "b" and g["last"][2] > 0 and g["at"][2] > -169
    start["profiles"]["b"]["blocks"]["health"] = 2
    killed = simulate(start, *[step(a={}, b={})]*8)[-1]
    assert killed["players"]["b"]["grace"] and not any(g["alert"] for g in squad(killed))
    assert abs(hud(killed, "b")["deathPoint"][2]+166.8) < .01
    print("Pursuit through restart, legacy room, distance, disconnect, death point and reacquisition OK")


def credit():
    data = scenario()
    mission(data)
    shooter = data["profiles"]["b"]
    shooter["look"] = [-10, 0]
    shooter["blocks"]["playKit"].update(bar=["rifleKit"]+["@hand"]*8, equipped="rifleKit", stock=dict(rifleKit=1))
    volley = step(a={}, b=dict(buttons=["LMB"], holdScope=True))
    hit, *_, killed = simulate(data, *[volley]*5)
    assert hud(hit, "b")["armorHitTier"] == 1 and hud(hit, "a")["armorHitTier"] == 0
    assert not squad(killed)[0]["hp"] and hud(killed, "b")["hitType"] == "kill"
    assert [quest(killed, p) for p in "ab"] == [0, 1]
    # B drives a second truck into a wounded pursuer. A still owns the first
    # simulation turn, but neither the kill marker nor the reward belongs to A.
    saved = simulate(scenario(), step(a={}, b={}))[0]["checkpoint"]
    saved["profiles"]["b"] = person(4, 4, "rseat")
    machine(saved, "r", 5, 6)
    mission(saved)
    guard = saved["surfaces"]["0"]["blocks"]["combat"]["guards"][0]
    guard.update(at=[5, 6, -4], target="b", last=[4, 8, 4], hp=5, alert=120)
    crash = simulate(saved, *[step(a={}, b=go)]*5)[-1]
    assert not squad(crash)[0]["hp"] and hud(crash, "b")["hitType"] == "kill"
    assert not hud(crash, "a")["hitType"] and [quest(crash, p) for p in "ab"] == [0, 1]
    print("Fort quest credit and armor hit feedback for the actual shooter and second driver OK")


if __name__ == "__main__":
    alarm()
    sight_and_reach()
    pursuit()
    credit()
