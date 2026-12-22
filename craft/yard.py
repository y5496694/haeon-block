"""Starter builds use the same individual pieces, joins and cables as players."""
import json
import math
from garage import builds

def rebuild(raw):
    data=json.loads(raw)
    yard=data['blocks']
    yard['garage']=builds()
    yard.update(waterCenter=[-14,.87,125],waterSize=[132,216])
    # Remove the fixed rim from the previous training pool.
    for name in ('box_dock_1','box_light_1','box_orange_1'):
        e=data['entities'][name]
        e['instances']=[p for p in e['instances'] if not(abs(p[0])<41 and 15<p[2]<144 and p[1]<1)]
        if not e['instances']:del data['entities'][name]
    pieces=[]
    wires=yard['wires']
    pilots={'airframe','cargoBase'}
    for part in yard['parts']:
        name=part['id']
        kind=part['kind']
        x,y,z=part['at']
        paint=part.get('paint',0)
        yaw=part.get('yaw',0)
        ang=math.radians(yaw)
        def add(suffix,kind,dx,height,dz,color=paint):
            px=x+dx*math.cos(ang)+dz*math.sin(ang)
            pz=z+dz*math.cos(ang)-dx*math.sin(ang)
            pieces.append(dict(id=name+suffix,kind=kind,at=[round(px,3),height,round(pz,3)],paint=color,yaw=yaw))
        if kind=='wheels':
            if name=='kit':
                for dx in (-1.5,1.5):
                    add('C'+str(dx),'steerTyre',dx,0,-2,1)
                    add('D'+str(dx),'driveTyre',dx,0,2,0)
                continue
            # Two-steer, two-drive amphibious runabout. All four tyres touch the floor.
            for j,dz in enumerate((-2,0,2)):add('Deck'+str(j),'plate',0,1.08,dz)
            for j,dx in enumerate((-1.5,1.5)):
                add('Steer'+str(j),'steerTyre',dx,0,-2,1)
                add('' if not j else 'B','driveTyre',dx,0,2)
            wires.append(dict(a=name,b=name+'B'))
            if name=='chassis':
                for j,dz in enumerate((-2,2)):add('Float'+str(j),'floatPod',0,.30,dz,5)
                add('Screw','screwPod',-.5,.30,0,2)
                add('Fin','fin',.5,.30,0,1)
                wires.append(dict(a='pack',b=name+'Screw'))
        elif name in pilots:
            for j,dz in enumerate((-2,0,2)):add('Deck'+str(j),'plate',0,.75,dz)
            for j,dz in enumerate((-1,1)):
                for k,dx in enumerate((-1,1) if name=='cargoBase' else (0,)):
                    add(f'Runner{j}_{k}','brick',dx,0,dz,5)
            if name=='airframe':add('Tail','tailFan',1.5,1.17,2,1)
        elif kind=='boat':
            for j,dz in enumerate((-2,0,2)):add('Deck'+str(j),'plate',0,y+.78,dz)
            for j,dz in enumerate((-1,1)):add('Float'+str(j),'floatPod',0,y,dz,4)
            add('','screwPod',-1.5,y,1,2)
            add('Rudder','fin',1.5,y,1,1)
        else:
            if name=='cargo':part['kind']='brick'
            if name in ('pilot','rotor','liftCell','blades','cargoPilot','cargoCell','wingL','wingR',
                        'rotorL','rotorR','bladeL','bladeR','cargo'):
                part['at'][1]=round(y+.02,3)
            pieces.append(part)
    yard['parts']=pieces
    assert len(set(p['id'] for p in pieces))==len(pieces)
    return json.dumps(data,ensure_ascii=False,separators=(',',':')).encode('utf8')
