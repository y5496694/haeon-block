"""Two players in the shared mine. Check terrain, rewards, and reconnect."""
from survival_combat import simulate
from survival_vehicles import kit, person, room
from survival_market import turn, view


def cavern():
    return room({"a":person(23,56,angle=-32), "b":person(23,0,y=-34,angle=0)})


def trial():
    walk={"move":[0,1]}
    result=simulate(cavern(),*[turn(walk,frames=6)]*35)[-1]
    loc=result["players"]["a"]["at"]
    assert -16<=loc[1]<=-12 and view(result)["caveZone"]=="야영지 갱도",loc
    assert view(result,"b")["caveZone"]=="청빛 수정굴"
    back=simulate(result["checkpoint"],turn(frames=5))[-1]
    assert back["players"]["a"]["at"]==loc
    assert "34 m" in view(back,"b")["waterInfo"]
    print("Walk into the mine while a second player explores the crystal gallery OK")
    scene=cavern()
    a=scene["profiles"]["a"]=person(27,-.75,y=-34,angle=-47)
    kit(a).update(bar=["gemPick"]+["@hand"]*8,focus=0,equipped="gemPick",stock={"gemPick":1})
    result=simulate(scene,turn(frames=2),turn({"buttons":["LMB"]},frames=4))[-1]
    edits=result["views"]["a"]["blocks"]["voyage"]["edits"]
    assert edits and edits==result["views"]["b"]["blocks"]["voyage"]["edits"]
    assert sum(d['count'] for d in kit(result["views"]["b"])["drops"] if d["kind"]=="lampCube")==1
    back=simulate(result["checkpoint"],turn(frames=5))[-1]
    assert back["views"]["b"]["blocks"]["voyage"]["edits"]==edits
    print("Shared crystal mining and one bonus on reconnect OK")


if __name__=="__main__":
    trial()
