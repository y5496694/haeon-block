"""City vehicles, takeover, ownership and driveable converted assemblies."""
from math import dist
from survival_citizens import world
from survival_combat import simulate
from survival_market import view,turn
from survival_vehicles import person,room,use,go


def street(x=133,z=78,yaw=-90):
    a=person(x,z)
    a["look"]=[-4,yaw]
    return room({"a":a,"b":person(137,28)})


def owners(packet):
    return [g for g in world(packet)["townsfolk"] if g["job"]==9]


def unobserved(packet):
    save=packet["checkpoint"]
    for g in save["surfaces"]["0"]["blocks"]["townsfolk"]:
        if g["job"] in (3,6,7):g.update(hp=0,respawn=900,alert=0)
    return save


def car(packet):
    return next(p for p in world(packet)["parts"] if p["kind"]=="wheels")


def trial():
    approach=simulate(street(),turn(frames=2))[-1]
    near=approach["checkpoint"]
    next(g for g in near["surfaces"]["0"]["blocks"]["townsfolk"] if g["job"]==3)["at"]=[136,6,66]
    seize=simulate(near,turn(use))[-1]
    assert view(approach)["canHijack"] and "범죄" in view(approach)["townAction"]
    assert sum(g["job"]==8 and g["hp"]>0 for g in world(approach)["townsfolk"])==3
    assert view(seize)["running"] and view(seize)["bounty"]==100
    assert view(seize)["policeStars"]==1 and not view(seize,"b")["bounty"]
    assert owners(seize)[0]["temper"]==1 and owners(seize)[0]["target"]=="a"
    assert sorted(g["kind"] for g in world(seize)["parts"])==["battery","chair","control","engine","wheels"]
    assert len(world(seize)["links"])==4 and len(world(seize)["wires"])==3
    assert world(seize)["parts"]==seize["views"]["b"]["blocks"]["parts"]
    riding=simulate(seize["checkpoint"],*[turn(go,frames=6)]*9)[-1]
    assert car(riding)["at"][0]<car(seize)["at"][0]-3
    assert riding["players"]["a"]["ride"]==seize["players"]["a"]["ride"]
    assert len(world(riding)["parts"])==5
    print("Traffic prompt, crime, shared chassis, battery, wiring, movement and rejoin OK")

    approach=simulate(street(),turn(frames=2))[-1]
    quiet=simulate(unobserved(approach),turn(use))[-1]
    assert view(quiet)["bounty"]==50 and not view(quiet)["policeStars"]
    print("Unobserved hijacking pays half and has no instant police response")
    attempted=simulate(quiet["checkpoint"],*[turn(frames=6)]*12)[-1]
    assert 0<owners(attempted)[0]["claim"]<115
    retry=simulate(attempted["checkpoint"],*[turn(frames=6)]*20)[-1]
    assert not retry["players"]["a"]["seat"] and owners(retry)[0]["atWheel"]
    assert car(retry)["at"][0]<car(quiet)["at"][0]-2
    assert len(world(retry)["parts"])==5
    escape=simulate(attempted["checkpoint"],*[turn(go,frames=6)]*20)[-1]
    assert escape["players"]["a"]["seat"] and not owners(escape)[0]["atWheel"]
    assert not owners(escape)[0]["claim"]
    print("Owner reclaims and drives the real car after reload, prompt acceleration prevents it")

    other=street(88,25,180)
    first,*_,later=simulate(other,turn(frames=2),turn(use),*[turn(frames=6)]*14)
    driver=owners(later)[0]
    assert driver["temper"]==2 and not driver["atWheel"] and dist(driver["at"],driver["home"])>6
    assert later["players"]["a"]["seat"]
    same=street()
    same["profiles"]["b"]=person(133,78)
    same["profiles"]["b"]["look"]=[-4,-90]
    together=simulate(same,turn(frames=2),turn(use,use))[-1]
    assert len(world(together)["parts"])==5 and len(owners(together))==1
    assert sum(view(together,k)["bounty"]>0 for k in "ab")==1
    assert sorted(p["ride"] for p in together["players"].values())==["built2","built3"]
    print("Civilian flight, simultaneous takeover, passenger chair and unique vehicle OK")

    carraid=simulate(street(186,33,0),turn(frames=2),turn(use))[-1]
    assert view(carraid)["bounty"]==200 and view(carraid)["policeStars"]==2
    assert not view(carraid)["patrolCars"] and view(carraid)["running"]
    data=street()
    data["profiles"]["a"]=person(164,33,"",35,-3)
    near,air,*_,high=simulate(data,turn(frames=2),turn(use),*[turn({"jump":True},frames=6)]*9)
    assert "헬기" in view(near)["townAction"] and view(air)["bounty"]==200
    assert len(world(air)["parts"])==6 and not view(air)["patrolHelis"]
    assert high["players"]["a"]["at"][1]>air["players"]["a"]["at"][1]+2
    print("Police vehicle seizure, immediate raid, working helicopter motor and climb OK")


if __name__=="__main__":
    trial()
