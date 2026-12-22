"""Authoritative police encounters. All saves belong to disposable test rooms."""
from survival_citizens import armed, shoot, world, cityperson
from survival_combat import simulate
from survival_market import turn, view
from survival_vehicles import person, kit, room


def town(bounty=0, second=0):
    data=room({"a":armed(137,28,"sniperKit",4),"b":person(141,23)})
    for name,score in zip(("a","b"),(bounty,second)):
        kit(data["profiles"][name])["tale"]["bounty"]=score
    return data


def squad(snapshot, name="a"):
    return [g for g in world(snapshot)["townsfolk"]
            if g["job"] in (3,4) and g.get("alert") and g["hp"]>0 and g.get("target")==name]


def relocate(save, name, x, z):
    avatar=save["profiles"][name]
    avatar["at"]=avatar["blocks"]["voyage"]["at"]=[x,6,z]
    avatar.update(look=[-4,0], velocity=[0,0,0], grounded=True)


def trial():
    normal, murder=simulate(town(),turn(frames=3),turn(shoot(),frames=3))
    assert not view(normal)["policeStars"] and not view(normal)["policeCaution"]
    assert sum(c["job"]==3 for c in world(normal)["townsfolk"])==4
    assert cityperson(murder)["hp"]==0
    assert view(murder)["bounty"]==340 and view(murder)["policeStars"]==2
    assert view(murder)["policeRemaining"]==len(squad(murder))==5
    assert all(c["armor"]["tier"]==2 for c in squad(murder))
    assert not view(murder,"b")["bounty"] and not view(murder,"b")["policeStars"]
    assert not view(murder)["raidWave"]
    again=simulate(murder["checkpoint"],turn(frames=2))[-1]
    assert sorted(c["id"] for c in squad(again))==sorted(c["id"] for c in squad(murder))
    assert view(again)["bounty"]==340
    print("Murder witnessed, exact award, immediate private pursuit, armor, no castle raid and restart OK")

    # Both players share one city, while their bounties and police targets differ.
    caution=simulate(town(149,1500),turn(frames=2))[-1]
    assert view(caution)["policeCaution"] and not view(caution)["policeStars"]
    assert view(caution,"b")["policeStars"]==5 and len(squad(caution,"b"))==11
    assert all(g["armor"]["tier"]==4 for g in squad(caution,"b"))
    pair=simulate(town(150,400),turn(frames=2))[-1]
    assert len(squad(pair,"a"))==5 and len(squad(pair,"b"))==7
    assert not {c["id"] for c in squad(pair,"a")} & {c["id"] for c in squad(pair,"b")}
    print("Below threshold, exact threshold, tier cap and independent simultaneous raids OK")

    # Police in the same street notice a PvP hit, even after both player turns.
    pvp=town()
    pvp["profiles"]["a"]=armed(137,28)
    relocate(pvp,"b",137,25)
    first=simulate(pvp,turn(frames=2),turn(shoot(),frames=3))[-1]
    assert view(first)["policeStars"]==1 and view(first)["bounty"]==40 and len(squad(first))==3
    assert not view(first,"b")["bounty"] and first["players"]["b"]["hp"]<100
    pvp=town()
    relocate(pvp,"b",137,25)
    killed=simulate(pvp,turn(frames=2),turn(shoot(),frames=2))[-1]
    assert view(killed,"b")["deathPoint"]==[137,6,25]
    assert view(killed)["bounty"]==340 and len(squad(killed))==5
    assert not view(killed,"b")["bounty"] and not view(killed,"b")["policeStars"]
    print("PvP assault, kill, witness and shooter account attribution OK")

    # Simulate the last injured officer in a real raid, then fire the last shot.
    start=simulate(town(150),turn(frames=3))[-1]
    saved=start["checkpoint"]
    units=saved["surfaces"]["0"]["blocks"]["townsfolk"]
    # Vehicles support the dismounted squad. Leave both alive to check recall.
    assigned=[c for c in units if c["job"] in (3,4) and c.get("target")=="a" and c.get("alert")]
    for g in assigned[1:]:
        g.update(hp=0,alert=0,respawn=590)
    assigned[0].update(at=[137,6,25],hp=8,armor={"tier":2,"charge":0,"delay":50},cooldown=80)
    result,stable=simulate(saved,turn(shoot(),frames=3),turn(frames=6))
    for snap in (result,stable):
        assert not view(snap)["policeStars"] and not squad(snap)
        assert not view(snap)["patrolCars"] and not view(snap)["patrolHelis"]
        assert view(snap)["bounty"]==300 and "종료" in view(snap)["policeStatus"]
    after=stable["checkpoint"]
    kit(after["profiles"]["a"])["tale"]["cautionTime"]=0
    same=simulate(after,turn(frames=6))[-1]
    assert not view(same)["policeStars"]
    after=same["checkpoint"]
    relocate(after,"a",12,20)
    outside=simulate(after,turn(frames=3))[-1]
    assert not view(outside)["policeStars"]
    after=outside["checkpoint"]
    relocate(after,"a",137,28)
    second=simulate(after,turn(frames=2))[-1]
    assert view(second)["policeStars"]==2 and len(squad(second))==5
    print("Last officer down, increased bounty, no endless restart, exit and reentry OK")

    data=room({"a":armed(12,23),"b":person(16,17)})
    theft=simulate(data,turn(frames=3),turn(shoot(),frames=6))[-1]
    assert view(theft)["bounty"]==20 and not view(theft)["policeStars"]
    far=theft["checkpoint"]
    relocate(far,"a",137,28)
    warning=simulate(far,turn(frames=3))[-1]
    assert view(warning)["policeCaution"] and not squad(warning)
    print("Rural assault pays half and the next town issues a warning OK")


if __name__=="__main__":
    trial()
