"""An armed ship and its physical loot belong to the shared planet."""
from math import dist
from survival_combat import simulate
from survival_market import turn, enter, view
from survival_vehicles import person, room, kit, part


def pirates(msg,k="a"):
    return [g for g in msg["views"][k]["blocks"]["townsfolk"] if g["id"].startswith("corsair")]


def island():
    data=room({"a":person(-86,122,y=-1.25),"b":person(-84,124,y=-1.25)})
    for p in data["profiles"].values():
        p["grounded"]=False
    return data


def relocate(world,x,y,z,pitch,yaw):
    world["at"]=world["blocks"]["voyage"]["at"]=[x,y,z]
    world["look"]=[pitch,yaw]
    world["velocity"]=[0,0,0]
    world["grounded"]=False


def trial():
    start = simulate(island(),turn(frames=2))[-1]
    hull=start["views"]["a"]["blocks"]
    assert len(pirates(start))==7 and pirates(start)==pirates(start,"b")
    assert len(hull["parts"])==25 and len(hull["links"])==30
    assert len([p for p in hull["parts"] if p["kind"]=="boat"])==12
    assert len([p for p in hull["parts"] if p["kind"]=="mast"])==2
    key=hull["flagship"]
    patrol=simulate(start["checkpoint"],*[turn(frames=6)]*14)[-1]
    assert dist(part(patrol,key)["at"],part(start,key)["at"])>2
    assert pirates(patrol)==pirates(patrol,"b") and len(pirates(patrol))==7
    print("One shared flagship, seven armored pirates, course under sail OK")

    take=start["checkpoint"]
    relocate(take["profiles"]["a"],-103.9,.85,128.6,-16,101)
    relocate(take["profiles"]["b"],-99.36,-1.4,124.65,3,90)
    setup,stolen,cruise=simulate(take,turn(frames=2),turn(enter(),enter()),turn({"move":[0,1]},frames=6))
    assert "선장" in view(setup)["townAction"]
    assert view(stolen)["pirateHelm"] and view(stolen,"b")["passenger"]
    assert view(stolen)["bounty"]>0 and not view(stolen,"b")["bounty"]
    assert not pirates(cruise)[0]["atWheel"]
    again=simulate(cruise["checkpoint"],*[turn({"move":[.22,1]},frames=6)]*5)[-1]
    assert dist(part(again,key)["at"],part(stolen,key)["at"])>.45
    assert view(again)["pirateHelm"] and view(again,"b")["passenger"]
    assert view(again)["driveMode"]=="water" and "돛" in view(again)["driveStatus"]
    print("Live takeover, passenger, bounty, human steering and reconnect OK")

    for p in take["profiles"].values():
        kit(p).update(first=True,armor={"tier":4,"charge":1})
    cruise=simulate(take,*[turn(frames=5)]*3,turn(enter(),enter()),*[turn({"move":[0,1]},frames=6)]*32)
    assert view(cruise[-5])["armorHP"]==85 and 24<view(cruise[-1])["armorHP"]<26
    assert all(view(msg)["pirateHelm"] and view(msg,"b")["passenger"] for msg in cruise[3:])
    assert dist(part(cruise[-1],key)["at"],part(cruise[3],key)["at"])>10
    print("Captain regains footing and counterattacks against both players still aboard OK")

    firefight=simulate(island(),turn(frames=2))[-1]["checkpoint"]
    a=firefight["profiles"]["a"]
    relocate(a,-98,-.8,120.8,12,90)
    kit(a).update(stock={"shotKit":1},bar=["shotKit"]+["@hand"]*8,equipped="shotKit")
    a["blocks"]["combat"]={"gun":1,"zoom":1}
    kill=simulate(firefight,turn({"holdScope":True},frames=2),turn(dict(buttons=["LMB"],holdScope=True),frames=6))[-1]
    assert len(pirates(kill))==6 and view(kill)["hitType"]=="kill" and not view(kill)["bounty"]
    assert pirates(kill)==pirates(kill,"b")
    assert any(d["kind"]=="goldBar" for d in kit(kill["views"]["b"])["drops"])
    print("Ship crew shot, armor, bounty exemption, shared loot OK")


if __name__=="__main__":
    trial()
