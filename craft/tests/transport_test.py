"""Start a local room host in memory. No network or profile DB is used."""
from pathlib import Path
import json,sys,copy
sys.path.insert(0,str(Path(__file__).resolve().parents[1]))
import rooms

def rebuild(reply,prior):
    if 'base' not in reply:return copy.deepcopy(reply["view"])
    assert reply["base"]==prior["frame"]
    view=copy.deepcopy(prior)
    for group,value in reply["view"].items():
        if group in ("blocks","state"):view[group].update(value)
        else:view[group]=value
    for group,removed in reply.get("removed",{}).items():
        for k in removed:del view[group][k]
    for i,row in reply.get('fauna',[]):view['blocks']['wildlife'][i]=row
    for field,changes in reply.get('rows',{}).items():
        for i,fields,*removed in changes:
            row=view["blocks"][field][i]
            row.update(fields)
            if removed:
                for k in removed[0]:del row[k]
    return view

def exercise(mode,file=None):
    ids=[str(i).zfill(24) for i in range(8)]
    game=rooms.Room(ids[0],"주인","test",mode,"local","ROOM")
    save=json.loads((Path('work')/file).read_text(encoding='utf8'))['snapshot'] if file else None
    seq=0
    try:
        game.launch(save)
        members={}
        def join(i):
            payload=game.play(ids[i],"친구","join",dict(v=2))
            members[i]=[payload['sid'],payload['view']]
            return payload
        def tick(i,late=.08,**msg):
            nonlocal seq
            seq+=1
            sid,old=members[i]
            game.tick=rooms.now()-late
            data=dict(v=2,frame=old["frame"],sid=sid,input=dict(seq=seq,**msg),roster=True)
            res=game.play(ids[i],"친구","step",data)
            assert not res.get("wait")
            view=members[i][1]=rebuild(res,old)
            assert view==game.world["views"][ids[i]]
            return view,res
        first=join(0)
        if file=="orbit.json":
            join(1)
            assert first["view"]["state"]["space"]
            view,d=tick(0,buttons=['Exit'])
            assert view["state"]["space"] and view["state"]["standingBlock"]
            sid=members[0][0]
            game.play(ids[0],"친구","leave",dict(sid=sid))
            tick(1)
            v=join(0)["view"]
            assert v['state']['standingBlock'] and v['state']['space']
            v,_=tick(0,use=True)
            assert v['state']['space'] and v['state']['driver']
            print("PASS multiplayer ship deck, reconnect and reboard")
        elif file=="fleet-gate.json":
            join(1)
            view,d=tick(0,use=True)
            assert view['state']['worldZone']==4 and len(d["players"])==1 and len(d['roster'])==2
            tick(0)
            view,d=tick(0,use=True)
            assert view['state']['worldZone']==0 and len(d['players'])==2
            assert abs(d['players'][ids[0]]['at'][0]-95)<1
            print("PASS multiplayer gate transfer, zone filtering and return")
        elif file:
            join(1)
            view,d=tick(0,use=True)
            assert view['state']['driver'] and view['state']['running']
            for _ in range(6):
                view,d=tick(0,move=[0,1])
                guest,patch=tick(1,late=0)
                assert view['blocks']['parts']==guest['blocks']['parts']
            print("PASS shared takeover",file,view['state']['gearName'])
        else:
            for i in range(1,8):join(i)
            for j in range(7):
                base=game.world['frame']
                for i in range(8):
                    view,d=tick(i,late=.204 if i==0 else 0,move=[0,1])
                    assert len(d['players'])==8
                    if not i:assert 12<=view["frame"]-base<=13
            x=rooms.Player("test")
            cmd=dict(seq=8,use=True)
            x.queue(cmd);x.queue(cmd)
            assert x.input()['use'] and not x.input().get('use')
            print('PASS 8-player',mode,'delta replay, long polling, edge deduplication')
    finally:game.close()

for mode in ('Story','Yard'):exercise(mode)
for path in ('car','helicopter','dive','rail','gate'):exercise('Story','fleet-'+path+'.json')
exercise('Yard','orbit.json')
