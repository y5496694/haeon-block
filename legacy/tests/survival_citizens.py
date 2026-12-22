"""Neutral NPCs, coordinated defense and shared loot in the native survival room."""
from survival_combat import simulate
from survival_vehicles import person, room, kit
from survival_market import view, turn, vendor, enter


def armed(x, z, item="rifleKit", gun=0):
    p=person(x, z, angle=-4)
    kit(p).update(bar=[item]+["@hand"]*8, equipped=item, stock={item:1})
    p["blocks"]["combat"].update(gun=gun, zoom=1)
    return p


def world(snapshot):
    return snapshot["views"]["a"]["blocks"]


def detail(snapshot):
    owner=vendor(snapshot)["id"]
    return [c for c in world(snapshot)["townsfolk"] if c.get("employer")==owner]


def cityperson(snapshot, pos=0):
    return next(c for c in world(snapshot)["townsfolk"] if c.get("persona")==pos)


def shoot():
    return dict(buttons=["LMB"], holdScope=True)


def trial():
    # The first avatar advances the world but the *second* opens fire.
    data=room({"a":person(16,17),"b":armed(12,23)})
    before, menu, hit=simulate(data,turn(frames=2),turn(enter()),turn(b=shoot(),frames=6))
    assert view(menu)["shopOpen"] and len(detail(menu))==2
    shop=vendor(hit)
    assert shop["hp"]==110 and shop["armor"]["tier"]==4 and 0<shop["armor"]["charge"]<1
    assert view(hit,"b")["armorHitTier"]==4 and view(hit,"b")["armorHitLeft"]==59
    assert view(hit,"b")["bounty"]==20 and view(hit)["bounty"]==0
    assert not view(hit)["shopOpen"] and not view(hit)["nearShop"]
    assert shop["target"]=="b" and all(g["target"]=="b" and g["alert"] for g in detail(hit))
    assert {g["dir"] for g in detail(hit)}=={-1,1}
    assert not world(hit)["combat"]["guards"]
    restored=simulate(hit["checkpoint"], *[turn(frames=6)]*10)[-1]
    assert restored["players"]["b"]["hp"]<100 and restored["players"]["a"]["hp"]==100
    assert vendor(restored)["target"]=="b" and not view(restored,"b")["shopOpen"]
    print("Shared tier IV shop, two escorts, attack interrupts trade, shooter attribution and counterfire after restart OK")

    data=room({"a":armed(12,22,"sniperKit",4),"b":person(17,15)})
    hit=simulate(data,turn(frames=2),turn(shoot(),frames=4))[-1]
    assert vendor(hit)["hp"]==80 and vendor(hit)["armor"]["charge"]==0
    assert view(hit)["armorHitTier"]==4 and view(hit)["armorHitLeft"]==0
    saved=hit["checkpoint"]
    kit(saved["profiles"]["a"])["stock"]["sniperKit"]=1
    saved["profiles"]["a"]["blocks"]["combat"].update(cooldown=0)
    killed=simulate(saved,turn(shoot(),frames=4))[-1]
    assert not vendor(killed)["hp"] and vendor(killed)["respawn"]>0
    assert view(killed)["hitType"]=="kill" and view(killed)["bounty"]==170
    drops=kit(killed["views"]["a"])["drops"]
    assert any(x["kind"]=="@coin" for x in drops) and len(drops)>=3
    assert not view(killed,"b")["nearShop"] and not view(killed)["nearShop"]
    saved=killed["checkpoint"]
    after=simulate(saved,turn(frames=2))[-1]
    assert vendor(after)["respawn"]>0 and len(kit(after["views"]["a"])["drops"])==len(drops)
    next(v for v in saved["surfaces"]["0"]["blocks"]["vendors"] if v["style"]==0)["respawn"]=2
    live=simulate(saved,turn(frames=4))[-1]
    assert vendor(live)["hp"]==110 and vendor(live)["armor"]["charge"]==1
    assert vendor(live)["sold"]==vendor(killed)["sold"]
    print("Armor spill, kill marker, coin and stock drops exactly once, respawn and depletion OK")

    city=room({"a":armed(137,28,"sniperKit",4),"b":person(141,23)})
    before, dead=simulate(city,turn(frames=3),turn(shoot(),frames=4))
    assert view(before,"b")["talkAvailable"]
    assert cityperson(dead)["respawn"]>0 and not view(dead,"b")["talkAvailable"]
    saved=dead["checkpoint"]
    next(c for c in saved["surfaces"]["0"]["blocks"]["townsfolk"] if c.get("persona")==0)["respawn"]=2
    revived,dialog=simulate(saved,turn(frames=3),turn(b=enter()))
    assert view(revived,"b")["talkAvailable"] and view(dialog,"b")["storyScene"]==1
    print("Quest giver death, shared unavailability, recovery and dialogue OK")

    street=room({"a":person(137,25),"b":person(141,23)})
    hit=simulate(street,turn(frames=2),turn({"buttons":["LMB"]}))[-1]
    assert cityperson(hit)["hp"]==56 and cityperson(hit)["alert"]>0
    assert not view(hit,"b")["talkAvailable"]
    reply=simulate(hit["checkpoint"],*[turn(frames=6)]*6)[-1]
    assert reply["players"]["a"]["hp"]<100 and reply["players"]["b"]["hp"]==100
    print("Unarmed attack, hostile resident, close-up retaliation and bystander safety OK")

    data=room({"a":armed(12,23,"bazookaKit",2),"b":person(28,15)})
    blast=simulate(data,turn(frames=2),turn(shoot(),frames=6),turn(frames=6))[-1]
    assert vendor(blast)["hp"]==45 and len(detail(blast))==2
    for member in [vendor(blast),*detail(blast)]:
        assert member["at"][1]>6 and not member["armor"]["charge"] and member["target"]=="a"
    data=room({"a":person(1,4),"b":person(5,4)})
    escort=simulate(data,turn(),*[turn(frames=6)]*10)[-1]
    for member in [vendor(escort),*detail(escort)]:
        assert member["at"][0]>member["home"][0]+1.5 and not member.get("alert")
    print("Explosion radius, simultaneous knockback and peaceful escort movement OK")


if __name__=="__main__":
    trial()
