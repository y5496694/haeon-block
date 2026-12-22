"""Only the room may transfer a live helm. Use throwaway multiplayer checkpoints."""
from survival_vehicles import step, person, room, machine, simulate, hud, go, use


def parked(body="wheels", x=-4, z=5):
    data=room({"a":person(x-1,z-6,"vseat"), "b":person(x-1,z-6)})
    data["profiles"]["b"]["look"]=[-3,180]
    machine(data,"v",x,z,body)
    return data


def hold(start=False,**extra):
    return {"use":start,"holdE":True,**extra}


def press(*guests):
    return [step(2,a={},b={},**{k:{} for k in guests})]+[
        step(6,a={},b=hold(i==0),**{k:hold(i==0) for k in guests}) for i in range(12)]


def check():
    initial,*series=simulate(parked(),*press())
    middle=series[5]
    final=series[-1]
    assert "강탈" in hud(initial,"b")["townAction"]
    assert hud(middle,"b")["takeProgress"]==hud(middle,"a")["takeWarning"]==50
    assert not hud(middle,"b")["bounty"]
    assert series[-2]["players"]["a"]["ride"]=="vseat" and not series[-2]["players"]["b"]["ride"]
    assert final["players"]["a"]["ride"]=="vguest" and hud(final,"a")["passenger"]
    assert final["players"]["b"]["ride"]=="vseat" and hud(final,"b")["running"]
    assert hud(final,"b")["bounty"]==50 and not hud(final,"a")["bounty"]
    assert not hud(final,"b")["policeStars"]
    after=simulate(final["checkpoint"],*[step(6,a={},b=go)]*7)[-1]
    assert after["players"]["b"]["at"][2]<final["players"]["b"]["at"][2]-2
    assert after["players"]["a"]["ride"]=="vguest"
    assert len(after["views"]["a"]["blocks"]["parts"])==5
    print("72 ticks, warning, displaced driver takes free chair, non-witness fine and restart OK")

    def unchanged(snapshot):
        assert snapshot["players"]["a"]["ride"]=="vseat"
        assert not hud(snapshot,"b")["takeProgress"] and not hud(snapshot,"b")["bounty"]
    short=step(3,a={},b=use)
    unchanged(simulate(parked(),short)[-1])
    released=simulate(parked(),*press()[:6],step(2,a={},b={}),*[step(6,a={},b=hold())]*11)[-1]
    unchanged(released)
    turned=simulate(parked(),*press()[:6],step(2,a={},b=hold(look=[-3,0])))[-1]
    unchanged(turned)
    unchanged(simulate(middle["checkpoint"],*[step(6,a={},b=hold())]*8)[-1])
    left=simulate(parked(),*press()[:6],step(4,a={}),*[step(6,a={},b=hold())]*9)[-1]
    unchanged(left)
    away=simulate(parked(),*press()[:3],*[step(6,a=go,b=hold())]*10)[-1]
    unchanged(away)
    for who in "ab":
        data=parked()
        data["profiles"][who]["respawnShield"]=100
        unchanged(simulate(data,*press())[-1])
    far=parked()
    far["profiles"]["b"]=person(-5,-4)
    far["profiles"]["b"]["look"]=[-3,180]
    unchanged(simulate(far,*press())[-1])
    wall=parked()
    wall["surfaces"]["0"]["blocks"]["parts"].append({"id":"stop","kind":"wall2x1x4","at":[-5,6,.4]})
    unchanged(simulate(wall,*press())[-1])
    print("Tap, release, turning, logoff, recovery, driving away, shield, distance and cover interrupt OK")

    contested=parked()
    contested["profiles"]["c"]=person(-5,-1)
    contested["profiles"]["c"]["look"]=[-3,180]
    contested["profiles"]["d"]=person(-3,-1,"vguest")
    contest=press("c")
    for turn in contest:turn["players"]["d"]={}
    clash=simulate(contested,*contest,step(2,a={},b={},c={},d={} ))[-1]
    winners=[who for who in ("b","c") if clash["players"][who]["ride"]=="vseat"]
    assert len(winners)==1 and not clash["players"]["a"]["ride"]
    assert clash["players"]["d"]["ride"]=="vguest"
    assert sum(hud(clash,k)["bounty"] for k in "abcd")==50
    assert not any(hud(clash,k)["takeProgress"] for k in "abcd")
    print("Simultaneous challengers, no duplicated helm, existing passenger retained OK")

    data=parked()
    data["profiles"]["c"]=person(-5,-1)
    data["profiles"]["c"]["look"]=[-3,180]
    commands=press()
    for turn in commands:turn["players"]["c"]={}
    again=[step(6,a={},b={},c=hold(i==0)) for i in range(12)]
    turns=simulate(data,*commands,*again,*[step(6,a={},b={},c={})]*20,*again)
    assert turns[24]["players"]["b"]["ride"]=="vseat" and not hud(turns[24],"c")["bounty"]
    assert turns[-1]["players"]["c"]["ride"]=="vseat" and hud(turns[-1],"c")["bounty"]==50
    stationary=parked()
    stationary["surfaces"]["0"]["blocks"].update(
        parts=[dict(id="vseat",kind="control",at=[-5,6,3])],links=[],wires=[])
    stationary["profiles"]["b"]["look"]=[-15,180]
    fixed=simulate(stationary,*press())[-1]
    assert hud(fixed,"b")["target"]=="운전 제어석"
    unchanged(fixed)
    print("Temporary helm protection expires, stationary controls excluded OK")

    in_city=simulate(parked(x=129,z=29),*press())[-1]
    assert hud(in_city,"b")["bounty"]==100 and hud(in_city,"b")["policeStars"]==1
    assert not hud(in_city,"a")["bounty"]
    heli=simulate(parked("skids"),*press())[-1]
    assert heli["players"]["b"]["ride"]=="vseat" and hud(heli,"b")["running"]
    boat=room({"a":person(-4,-1,"oar"),"b":person(-4,1)})
    boat["profiles"]["b"]["look"]=[-21,180]
    boat["surfaces"]["0"]["blocks"]["parts"]=[dict(kind="rowboat",id="oar",at=[-4,6,5])]
    rowed=simulate(boat,*press())[-1]
    assert rowed["players"]["b"]["ride"]=="oar" and not rowed["players"]["a"]["ride"]
    assert hud(rowed,"b")["bounty"]==50
    motor=simulate(parked("boat"),*press())[-1]
    assert motor["players"]["b"]["ride"]=="vseat" and hud(motor,"b")["bounty"]==50
    star=parked("starframe",0,4)
    # The challenger stands on the battery next to the orbital helm.
    star["profiles"]["b"]=person(-1,4,"",3602.55,angle=-55)
    orbit=simulate(star,*press())[-1]
    assert orbit["players"]["b"]["ride"]=="vseat" and hud(orbit,"b")["bounty"]==50
    assert orbit["players"]["a"]["ride"]=="vguest" and hud(orbit,"b")["space"]
    print("Full crime response, helicopter, rowboat, powered boat and orbital transfer OK")


if __name__=="__main__":
    check()
