"""Bounty-specific pursuit, group variation and cooperation in a local room."""
from math import dist
from survival_citizens import armed, shoot, world
from survival_combat import simulate
from survival_market import turn, view
from survival_vehicles import person, kit, room


def frontier(bounty=20, serial=0, delay=2, other=0):
    r=room({"a":armed(5,9,"sniperKit",4),"b":armed(16,12,"sniperKit",4)})
    for key,value in (("a",bounty),("b",other)):
        kit(r["profiles"][key])["tale"].update(bounty=value,hunt=dict(delay=delay,serial=serial))
    return r


def hunters(snapshot, name="a"):
    return [g for g in world(snapshot)["townsfolk"] if g["job"]==5 and g["target"]==name]


def last_member(snap, at, charge=0, role=1):
    saved=snap["checkpoint"]
    surface=saved["surfaces"]["0"]["blocks"]
    survivor=hunters(snap)[0]
    survivor.update(at=at,home=at,role=role,armor={"tier":2,"charge":charge,"delay":180},
                    hp=100,cooldown=60)
    surface["townsfolk"]=[g for g in surface["townsfolk"] if g["job"]!=5]+[survivor]
    return saved


def trial():
    peaceful=simulate(frontier(0),turn(frames=6))[-1]
    assert not hunters(peaceful) and not view(peaceful)["hunterCount"]
    assert not view(peaceful)["hunterWarning"]
    wanted=frontier(20,delay=-1)
    scheduled=simulate(wanted,turn())[-1]
    first=kit(scheduled["views"]["a"])["tale"]["hunt"]["delay"]
    assert 60*71<first<60*103
    assert not hunters(scheduled)
    heads,spawned=simulate(frontier(20),turn(),turn())
    assert view(heads)["hunterWarning"]==1 and not hunters(heads)
    assert 1<=view(spawned)["hunterCount"]==len(hunters(spawned))<=3
    assert all(dist(g["at"],spawned["players"]["a"]["at"])>=19 for g in hunters(spawned))
    assert not view(spawned,"b")["hunterCount"] and not hunters(spawned,"b")
    restored=simulate(spawned["checkpoint"],turn(frames=3))[-1]
    assert [(g["id"],g["role"]) for g in hunters(restored)]==[(g["id"],g["role"]) for g in hunters(spawned)]
    assert not view(restored)["policeStars"] and not view(restored)["raidWave"]
    print("Clean record, automatic scheduling, personal warning, spawn distance and restart OK")

    sizes=set()
    for serial in range(6):
        result=simulate(frontier(1700,serial,other=40),turn(frames=3))[-1]
        group=hunters(result)
        sizes.add(len(group))
        assert 3<=len(group)<=7 and 1<=len(hunters(result,"b"))<=3
        assert all(c["armor"]["tier"]>=3 for c in group) and group[0]["armor"]["tier"]==4
        assert all(c["target"]=="b" for c in hunters(result,"b"))
        assert {g["role"] for g in group}.issuperset({2,3,7})
        assert not view(result)["policeStars"]
    assert len(sizes)>=2,sizes
    print("Independent two-player contracts, varying armed parties and level scaling OK",sorted(sizes))

    saved=last_member(spawned,[5,6,4])
    kill=simulate(saved,turn(shoot(),frames=4))[-1]
    assert view(kill)["hitType"]=="kill" and not view(kill)["hunterCount"]
    assert not hunters(kill) and view(kill)["bounty"]==20 and not view(kill)["policeStars"]
    assert "@coin" in [x["kind"] for x in kit(kill["views"]["a"])["drops"]]
    next_hunt=kit(kill["views"]["a"])["tale"]["hunt"]
    assert not next_hunt["active"] and next_hunt["delay"]>6000
    fresh=simulate(frontier(20),turn(frames=3))[-1]
    helped=simulate(last_member(fresh,[16,6,7]),turn(b=shoot(),frames=4))[-1]
    assert view(helped,"b")["hitType"]=="kill" and not view(helped,"b")["bounty"]
    assert not hunters(helped) and view(helped)["bounty"]==20
    print("Last hunter down, co-op protection, coin drop and no new civilian fine OK")

    saved=last_member(simulate(frontier(20),turn(frames=3))[-1],[5,6,7],1,2)
    strike=simulate(saved,*[turn(frames=6)]*15)[-1]
    assert strike["players"]["a"]["hp"]<100 and strike["players"]["b"]["hp"]==100
    saved["profiles"]["a"]["blocks"]["health"]=2
    death=simulate(saved,*[turn(frames=6)]*15)[-1]
    assert view(death)["deathPoint"] and not hunters(death)
    assert view(death)["bounty"]==20 and not view(death)["hunterCount"]
    saved=last_member(simulate(frontier(),turn(frames=3))[-1],[109,6,7],1)
    kit(saved["profiles"]["a"])["tale"]["hunt"]["lost"]=719
    escaped=simulate(saved,turn(frames=3))[-1]
    assert not hunters(escaped) and view(escaped)["bounty"]==20
    print("Pursuit melee attribution, death termination and escape OK")


if __name__=="__main__":
    trial()
