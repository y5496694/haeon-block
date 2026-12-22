"""Shared patrol routes and mobile police units on a disposable city surface."""
from math import dist
from survival_citizens import armed, shoot, world
from survival_combat import simulate
from survival_law import town, squad
from survival_market import turn, view
from survival_vehicles import person, room


def unit(packet,job,actor="a"):
    return next(g for g in packet["views"][actor]["blocks"]["townsfolk"] if g["job"]==job)


def without_foot(packet, no_air=False):
    save=packet["checkpoint"]
    for g in save["surfaces"]["0"]["blocks"]["townsfolk"]:
        if g["job"]==3 or (no_air and g["job"]==7):
            g.update(hp=0,respawn=600,alert=0)
    return save


def trial():
    start,*_,end=simulate(town(),turn(frames=3),*[turn(frames=6)]*10)
    for job in (6,7):
        a=unit(start,job)
        b=unit(end,job)
        assert not b.get("alert") and b["armor"]["tier"]==2
        assert dist(a["at"],b["at"])>6, (a,b)
        assert unit(end,job,"b")==b
    assert unit(end,6)["at"][1]==6 and unit(end,7)["at"][1]>31
    loaded=simulate(end["checkpoint"],turn(frames=5))[-1]
    for job in (6,7):
        assert .3<dist(unit(end,job)["at"],unit(loaded,job)["at"])<1.1
    print("Ground and airborne patrol motion, replicated positions and route continuity OK")

    # Put the actual car a few metres before each corner. A forward test
    # through the perimeter wall can otherwise trap it on the same street.
    for arm in range(4):
        save=end["checkpoint"]
        g=next(g for g in save["surfaces"]["0"]["blocks"]["townsfolk"] if g["job"]==6)
        x,z=49,45
        for _ in range(arm):x,z=-z,x
        g.update(step=arm*98+94,at=[137+x,6,29+z],dir=1)
        corner=simulate(save,*[turn(frames=6)]*10)[-1]
        after=unit(corner,6)
        assert after["dir"]==1 and 8<(after["step"]-g["step"])%392<9,after
    print("All four boulevard turns clear walls and towers OK")

    # No police on foot. Only the helicopter has a sight line to this crime.
    caught=simulate(without_foot(start),turn(shoot(),frames=4))[-1]
    assert view(caught)["bounty"]==340 and view(caught)["policeStars"]==2
    assert view(caught)["patrolCars"]==1 and view(caught)["patrolHelis"]==1
    assert not view(caught,"b")["patrolCars"] and not view(caught,"b")["patrolHelis"]
    for job in (6,7):
        g=unit(caught,job)
        assert g["target"]=="a" and g["alert"]
    reload=caught["checkpoint"]
    for g in reload["surfaces"]["0"]["blocks"]["townsfolk"]:
        if g["job"]==7:g["cooldown"]=0
        if g["job"]==4:g["cooldown"]=160
    covering=simulate(reload,turn(frames=1))[-1]
    assert unit(covering,7)["muzzle"]>0 and world(covering)["combat"]["rounds"]
    assert len(squad(covering))==5
    clear=covering["checkpoint"]
    for g in clear["surfaces"]["0"]["blocks"]["townsfolk"]:
        if g["job"]==4:g.update(hp=0,alert=0,respawn=600)
    end=simulate(clear,turn(frames=2))[-1]
    assert not view(end)["policeStars"] and not view(end)["patrolHelis"]
    assert not unit(end,6).get("alert") and not unit(end,7).get("alert")
    print("Helicopter witness, private backup fire, finite raid and stand down OK")

    # With no helicopter or officers on foot the car is too far from downtown.
    normal=simulate(town(),turn(frames=2))[-1]
    half=simulate(without_foot(normal,True),turn(shoot(),frames=4))[-1]
    assert view(half)["bounty"]==170 and not view(half)["policeStars"]

    data=room({"a":person(186,39),"b":armed(186,44)})
    road=simulate(data,turn(frames=2))[-1]
    seen=simulate(without_foot(road,True),turn(b=shoot(),frames=5))[-1]
    assert view(seen,"b")["bounty"]==40 and view(seen,"b")["patrolCars"]==1
    assert not view(seen,"b")["patrolHelis"]
    print("Car alone witnesses street assault and backs up the ground squad OK")

    data=room({"a":person(181,31),"b":armed(186,43,"sniperKit",4)})
    ready=simulate(data,turn(frames=3))[-1]
    hit=simulate(without_foot(ready,True),turn(b=shoot(),frames=5))[-1]
    car=unit(hit,6)
    assert 0<car["hp"]<165 and car["target"]=="b",car
    assert view(hit,"b")["armorHitTier"]==2 and view(hit,"b")["bounty"]==80
    assert view(hit,"b")["patrolCars"]==1 and not view(hit,"b")["patrolHelis"]
    assert not view(hit)["bounty"]
    done=hit["checkpoint"]
    done["profiles"]["b"]["blocks"]["combat"].update(zoom=1,cooldown=0)
    wreck=simulate(done,turn(b=shoot(),frames=6))[-1]
    assert unit(wreck,6)["hp"]==0 and unit(wreck,6)["respawn"]>0,unit(wreck,6)
    assert not view(wreck,"b")["patrolCars"] and view(wreck,"b")["policeStars"]==1
    again=simulate(wreck["checkpoint"],turn(frames=4))[-1]
    assert unit(again,6)["respawn"]<unit(wreck,6)["respawn"]
    print("No witness outside radius, car armor and destruction by second player, respawn delay OK")


if __name__=="__main__":
    trial()
