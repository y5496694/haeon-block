"""Single-authority den encounters, camp trade and rejoining a hunt."""
from survival_combat import simulate
from survival_vehicles import kit,person,room
from survival_market import enter, press, turn, view
from survival_meadow import mob


def dens():
    a=person(51,-24,y=-58,angle=-7)
    b=person(29,-7,y=-34,angle=-8)
    for p,item in ((a,"sniperKit"),(b,"fillet")):
        kit(p).update(stock={item:1},equipped=item,bar=[item]+["@hand"]*8)
    a["blocks"].update(combat={"gun":4,"zoom":1})
    return room({"a":a,"b":b})


def trial():
    data=dens()
    alerts=simulate(data,*[turn({"holdScope":True},frames=6)]*8)
    prep=alerts[-1]
    assert "랩터" in view(prep)["combatTarget"] and "도약" in view(prep)["denThreat"]
    assert "동굴곰" in view(prep,"b")["wildName"] and view(prep,"b")["farmAction"]=="먹이 주기"
    fire={"buttons":["LMB"],"holdScope":True}
    shot=simulate(prep["checkpoint"],turn(fire,{"buttons":["RMB"]},frames=5))[-1]
    assert not mob(shot,15)[4] and mob(shot,15)==mob(shot,15,"b")
    assert mob(shot,14)[15:17]==[3596,"b"] and mob(shot,14)==mob(shot,14,"b")
    assert not kit(shot["views"]["b"])["stock"].get("fillet")
    for who in ("a","b"):
        drops=kit(shot["views"][who])["drops"]
        assert {d["kind"]:d["count"] for d in drops}=={"gameMeat":3,"raptorFang":1}
        assert not view(shot,who)["bounty"]
    back=simulate(shot["checkpoint"],turn(frames=6))[-1]
    assert mob(back,14)[15]==3590 and mob(back,15)[11]==mob(shot,15)[11]-6
    print("Two levels, simultaneous bear feeding and raptor hunt, common loot and reconnect OK")

    tandem=dens()
    feeder=tandem["profiles"]["a"]=person(28.6,-7,y=-34,angle=-8)
    kit(feeder).update(stock={"fillet":1},equipped="fillet",bar=["fillet"]+["@hand"]*8)
    feed={"buttons":["RMB"]}
    result=simulate(tandem,*[turn(frames=6)]*15,turn(feed,feed))[-1]
    assert sum(kit(result["views"][who])["stock"].get("fillet",0) for who in ("a","b"))==1
    assert mob(result,14)==mob(result,14,"b") and mob(result,14)[15]==3600
    print("Two simultaneous feeding requests use one fillet OK")

    duel=dens()
    kit(duel["profiles"]["a"])["armor"]={"tier":2,"charge":1}
    hit=simulate(duel,*[turn(frames=6)]*14)
    assert any(view(q)["armorLoss"] for q in hit)
    assert all(not view(q,"b")["armorLoss"] and view(q,"b")["health"]==100 for q in hit)
    assert mob(hit[-1],15)==mob(hit[-1],15,"b")
    print("Only the target loses armor on raptor impact OK")

    a=person(23,15,y=-34)
    b=person(22,15,y=-34)
    kit(a)["stock"]={"bearPelt":1}
    kit(b)["stock"]={"raptorFang":1}
    trade=simulate(room({"a":a,"b":b}),turn(frames=3),turn(enter(),enter()),
                   turn(press(80),press(80)),turn(press(60),press(60)))[-1]
    assert view(trade)["blockCoins"]>=144 and view(trade,"b")["blockCoins"]>=158
    assert not kit(trade["views"]["a"])["stock"].get("bearPelt")
    assert not kit(trade["views"]["b"])["stock"].get("raptorFang")
    print("Camp specialty prices for both trophies OK")


if __name__=="__main__":
    trial()
