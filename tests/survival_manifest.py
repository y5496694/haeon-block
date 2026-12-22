"""Ground workshop -> real cargo -> private and public orbital sales."""
from survival_market import press, turn, view
from survival_freighter import launch, move
from survival_vehicles import kit, room, person, simulate, use

WAIT = turn(frames=4)
PACK = press(87)
SELL = press(80)
CASES = ("terraCase","aurumCase","violaCase","nivalisCase")
PAY = (160,280,460,560)


def stock(f,k="a"):
    return kit(f["views"][k])["stock"]


def mine():
    data=room({"a":person(50,-50,y=-34), "b":person(52,-50,y=-34)})
    for p in data["profiles"].values():
        kit(p)["stock"]=dict(ironBar=20,copper=30,goldBar=4,diamond=1,bearPelt=2,carbonFiber=3)
    return data


def visitor(x,j):
    p=person(x,1,y=26)
    p["blocks"]["voyage"].update(orbital=True,planet=j)
    return p


def port(j):
    d=room({"a":visitor(96,j),"b":visitor(98,j)})
    d["surfaces"]={str(j+4): visitor(97,j)}
    return d


def trial():
    data=mine()
    _,shop,menu,batch,packed,refused=simulate(
        data,WAIT,turn(use,use),turn(PACK,PACK),turn(press(61),press(81)),
        turn(press(60),press(60)),turn(press(62),press(60)))
    assert view(shop)["canPack"] and view(menu)["packing"] and view(menu)["planCount"]==4
    assert len({view(menu)["makeArt"+str(i)] for i in range(4)})==4
    assert not view(menu)["makeOk2"] and view(menu)["makeOk3"]
    assert "구리 30" in view(batch,"b")["makeCost0"] and "800" in view(batch,"b")["makeName0"]
    assert stock(packed)["aurumCase"]==1 and "goldBar" not in stock(packed)
    assert stock(packed)["terraCase"]==1 and stock(packed)["ironBar"]==16 and stock(packed)["copper"]==24
    assert stock(packed,"b")["terraCase"]==5 and "ironBar" not in stock(packed,"b")
    for k in "ab":
        assert stock(refused,k)==stock(packed,k) and "재료 부족" in view(refused,k)["craftNote"]
        assert view(refused,k)["blockCoins"]==99
    wrong=simulate(data,WAIT,turn(use),turn(PACK),turn(press(61)),turn(SELL),turn(press(64)))[-1]
    assert stock(wrong)["aurumCase"]==1 and view(wrong)["blockCoins"]==99
    assert "상선 전용" in view(wrong)["craftNote"]
    stale=dict(press(60),bagStamp=view(shop)["bagStamp"])
    retry=simulate(data,WAIT,turn(use,use),turn(PACK,PACK),turn(stale))[-1]
    assert stock(retry)==stock(shop) and "다시" in view(retry)["craftNote"]
    print("Workshop, materials, batch, private selection, stale click and refusal OK")

    barter=turn({"trade":{"to":"b","kind":view(menu)["makeKind1"],"qty":1,"price":43}})
    take=turn(b={"trade":{"ticket":1,"accept":True}})
    before,paid,replay=simulate(packed["checkpoint"],barter,take,take)
    assert before["views"]["a"]["trade"]["label"]=="아우룸행 화물"
    assert stock(replay,"b")==stock(paid,"b") and stock(replay,"b")["aurumCase"]==1
    assert "aurumCase" not in stock(replay) and view(replay)["blockCoins"]==142 and view(replay,"b")["blockCoins"]==56
    print("Player-to-player handoff and payment replay protection OK")

    ship=launch()
    for k in "ab":
        ship["profiles"][k]["blocks"]["playKit"]=kit(replay["views"][k])
    board=dict(buttons=["R"])
    docked=simulate(ship,WAIT,turn(board,board),WAIT)[-1]
    assert all(view(docked,k)["worldZone"]==4 and "화물 납품" in view(docked,k)["townGoal"] for k in "ab")
    for k in "ab":
        assert stock(docked,k)==stock(replay,k)
    chart=docked["checkpoint"]
    for k,x in [("a",96),("b",98)]:
        move(chart,k,x,1)
    _,market,sale,first,second=simulate(chart,WAIT,turn(use,use),turn(SELL,SELL),
                                       turn(press(60),press(81)),turn(press(60),press(60)))
    assert not view(market)["canPack"] and "납품" in view(market)["craftNote"]
    assert all("테라행" in view(sale,k)["makeName0"] for k in "ab")
    assert view(second)["blockCoins"]==302 and view(second,"b")["blockCoins"]==856
    assert view(first)["blockCoins"]==302 and "terraCase" not in stock(second,"b")
    assert stock(second,"b")["aurumCase"]==1
    assert all(kit(second["views"][k])["tale"]["portsServed"]==1 for k in "ab")
    print("R docking, two travelers, independent manifest, sale first row, batch and retry OK")

    for j,k in enumerate(CASES):
        d=port(j)
        a=kit(d["profiles"]["a"])
        a["stock"]={k:2}
        a["tale"]["portsServed"]=15-(1<<j)
        b=kit(d["profiles"]["b"])
        other=CASES[(j+1)%4]
        b["stock"]={other:1}
        _,_,offer,finish=simulate(d,WAIT,turn(use,use),turn(SELL,SELL),turn(press(60),press(60)))
        assert view(offer)["makeOk0"] and not view(offer,"b")["makeOk0"]
        assert view(finish)["blockCoins"]==99+PAY[j] and stock(finish)=={k:1,"starVest":1,"orrery":1}
        assert kit(finish["views"]["a"])["tale"]["portsServed"]==15
        assert view(finish,"b")["blockCoins"]==99 and stock(finish,"b")=={other:1}
        assert "전용" in view(finish,"b")["craftNote"]
        again=simulate(finish["checkpoint"],WAIT,turn(use),turn(SELL),turn(press(60)))[-1]
        assert stock(again)=={"starVest":1,"orrery":1} and view(again)["blockCoins"]==99+2*PAY[j]
        a["tale"]["coins"]=999999999
        full=simulate(d,WAIT,turn(use),turn(SELL),turn(press(60)))[-1]
        assert stock(full)=={k:2} and kit(full["views"]["a"])["tale"]["portsServed"]==15-(1<<j)
    print("Four destinations, incorrect port refusal, one-time bonus after reload and wallet cap OK")

    d=port(1)
    d["frame"]=173
    p=d["profiles"]["a"]
    p["blocks"]["health"]=1
    kit(p).update(hunger=0,stock={"aurumCase":4})
    kit(p)["tale"]["portsServed"]=13
    died=simulate(d,turn(frames=6),turn())[-1]
    inventory=kit(died["views"]["a"])
    assert not inventory["stock"] and inventory["tale"]["portsServed"]==13
    assert inventory["tale"]["deathPlanet"]==5
    assert sum(d["count"] for d in inventory["drops"] if d["kind"]=="aurumCase")==4
    print("Death drops freight while preserving personal port record and map location OK")


if __name__=="__main__":
    trial()
