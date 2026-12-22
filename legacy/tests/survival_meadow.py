"""Shared foraging, trust, movement, charging wildlife and hunting."""
from survival_combat import simulate
from survival_vehicles import person, room, kit
from survival_market import enter, press, turn, view


def field(x=15.5,z=10,pitch=-17,food="wildBerry"):
    a=person(x,z,angle=pitch)
    b=person(x+1.1,z,angle=pitch)
    for p in (a,b):
        kit(p).update(first=True,stock={food:1} if food else {},equipped=food or "@hand",
                      bar=[food or "@hand"]+["@hand"]*8)
    return room({"a":a,"b":b})


def mob(msg,kind=5,who="a"):
    return next(f for f in msg["views"][who]["blocks"]["wildlife"] if f[0]==kind)


def trial():
    pick={"buttons":["RMB"]}
    raw=field(13.2,14.9,-30,"")
    raw["profiles"]["b"]["at"][0]=13.55
    a,b=simulate(raw,turn(frames=2),turn(pick,pick))
    for who in ("a","b"):
        assert view(a,who)["farmAction"]=="채집"
        bag=kit(b["views"][who])
        assert sum(d["count"] for d in bag["drops"] if d["kind"]=="wildBerry")==3
        assert len(bag["ecology"]["foraged"])==1
    c=simulate(b["checkpoint"],turn(pick,pick,frames=5))[-1]
    assert sum(d["count"] for d in kit(c["views"]["b"])["drops"] if d["kind"]=="wildBerry")==3
    print("Concurrent harvest, single shared stack and persisted cooldown OK")

    near,friend=simulate(field(),turn(frames=2),turn(pick))
    assert "토끼" in view(near)["wildName"]
    assert mob(friend)[15]==3600 and mob(friend)[16]=="a" and mob(friend)==mob(friend,5,"b")
    assert "wildBerry" not in kit(friend["views"]["a"])["stock"]
    assert kit(friend["views"]["b"])["stock"]["wildBerry"]==1
    away=friend["checkpoint"]
    for who in ["a","b"]:
        p=away["profiles"][who]
        p["at"]=p["blocks"]["voyage"]["at"]=[15.5,6,15 if who=="a" else 4]
    follow=simulate(away,*[turn(frames=6)]*12)[-1]
    assert mob(follow)[15]==3528 and mob(follow)[2][2]>mob(friend)[2][2]+2
    assert mob(follow)==mob(follow,5,"b")
    print("One dose, correct owner, follow after rejoin and shared trust clock OK")

    bush=field(22.5,-13.75,-23,"")
    kit(bush["profiles"]["a"])["armor"]={"tier":1,"charge":1}
    hit={"buttons":["LMB"]}
    _,strike=simulate(bush,turn(frames=2),turn(hit))
    assert mob(strike,8)[4]==72 and mob(strike,8)[17]>0
    charge=simulate(strike["checkpoint"],*[turn(frames=6)]*9)[-1]
    assert mob(charge,8)[9]>0 and mob(charge,8)==mob(charge,8,"b")
    assert view(charge)["armorLoss"]>0 and not view(charge,"b")["armorLoss"]
    print("Provoked boar, single shared charge and armor OK")

    hunt=field(22.5,-9,-11,"sniperKit")
    for p in hunt["profiles"].values():p["blocks"]["combat"]={"gun":4,"zoom":1}
    shot,dead=simulate(hunt,turn({"holdScope":True},frames=2),turn(dict(hit,holdScope=True),frames=6))
    assert "멧돼지" in view(shot)["combatTarget"]
    assert view(dead)["hitType"]=="kill" and not view(dead)["bounty"]
    assert not mob(dead,8)[4] and mob(dead,8)==mob(dead,8,"b")
    for who in ("a","b"):
        assert sum(d["count"] for d in kit(dead["views"][who])["drops"] if d["kind"]=="gameMeat")==4
    print("Shot above sea level, meat loot shared, no crime OK")

    city=room({"a":person(153,20),"b":person(121,20)})
    kit(city["profiles"]["a"])["stock"]={"gameMeat":1}
    scroll={"hover":90,"wheel":-4}
    stock,buy,_,sold=simulate(city,turn(frames=3),turn(enter()),turn(scroll),turn(scroll),
                             turn(press(61)),turn(press(80)),turn(press(60)))[-4:]
    assert "꼬치" in view(stock)["makeName1"] and "고기" in view(stock)["makeName4"]
    assert kit(buy["views"]["a"])["stock"]["forestSpit"]==1
    assert kit(sold["views"]["a"])["stock"]=={"forestSpit":1}
    assert view(buy)["blockCoins"]<view(sold)["blockCoins"]<view(stock)["blockCoins"]
    assert view(sold,"b")["blockCoins"]==99
    print("Grocer buys meat and sells cooked skewers with isolated balances OK")


if __name__=="__main__":
    trial()
