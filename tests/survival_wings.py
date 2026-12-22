"""Two explorers see the same flying creatures, plants and rewards."""
from math import dist

from survival_combat import simulate
from survival_vehicles import kit, person, room
from survival_market import turn, view
from survival_meadow import mob


def meadow():
    a=person(-8,19,angle=0)
    b=person(-14,20,angle=23)
    for p,k in ((a,"wheat"),(b,"@hand")):
        kit(p).update(first=True,bar=[k]+["@hand"]*8,focus=0,equipped=k,
                      stock={k:1} if k!="@hand" else {})
    return room({"a":a,"b":b})


def trial():
    grab={"buttons":["RMB"]}
    near=simulate(meadow(),*[turn(frames=6)]*25)[-1]
    assert "제비" in view(near)["wildName"] and view(near)["farmAction"]=="먹이 주기"
    assert "구름꽃" in view(near,"b")["wildName"]
    birds=[f for f in near["views"]["a"]["blocks"]["wildlife"] if f[0]==9][:3]
    assert len(birds)==3 and all(dist(l[2],r[2])>.85 for i,l in enumerate(birds) for r in birds[i+1:])
    action=simulate(near["checkpoint"],turn(grab,grab))[-1]
    assert not kit(action["views"]["a"])["stock"].get("wheat")
    tame=mob(action,9)
    assert tame[15:17]==[3600,"a"] and tame==mob(action,9,"b")
    assert not mob(action,13)[4] and mob(action,13)==mob(action,13,"b")
    for who in ("a","b"):
        drops=kit(action["views"][who])["drops"]
        for k in ("feather","cloudFlower"):
            assert sum(d["count"] for d in drops if d["kind"]==k)==1
    back=simulate(action["checkpoint"],turn(frames=6))[-1]
    assert mob(back,9)[15]==3594 and mob(back,13)[11]==mob(action,13)[11]-6
    assert mob(back,9)==mob(back,9,"b")
    print("Shared formation, one flower, one feather, named follower and precise reconnect timers OK")

    hunt=meadow()
    a=hunt["profiles"]["a"]
    a["at"]=a["blocks"]["voyage"]["at"]=[-8,6,20]
    a["look"]=[40,0];a["blocks"]["combat"]={"gun":4,"zoom":1}
    kit(a).update(bar=["sniperKit"]+["@hand"]*8,equipped="sniperKit",stock={"sniperKit":1})
    sight,fallen=simulate(hunt,turn({"holdScope":True},frames=2),turn({"buttons":["LMB"],"holdScope":True},frames=6))
    assert "제비" in view(sight)["combatTarget"]
    assert not mob(fallen,9)[4] and mob(fallen,9)==mob(fallen,9,"b")
    assert not view(fallen)["bounty"] and view(fallen)["hitType"]=="kill"
    assert {d["kind"] for d in kit(fallen["views"]["b"])["drops"]}=={"gameMeat","feather"}
    print("One shooter and observer see the same airborne kill and loot OK")


if __name__=="__main__":
    trial()
