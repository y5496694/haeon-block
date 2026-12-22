"""Two devices with the same nickname. No live accounts or network requests."""
from pathlib import Path
from tempfile import TemporaryDirectory
import sys,secrets
sys.path.insert(0,str(Path(__file__).resolve().parents[1]))
import rooms

def denied(fn):
    try:fn()
    except rooms.Problem:return
    raise AssertionError('should have been rejected')

def run():
    first=secrets.token_hex(32)
    second=secrets.token_hex(32)
    def signin(device,name=None):
        return rooms.login(dict(device=rooms.bootstrap(device),name=name))
    a=signin(first,"단풍")
    b=signin(second,"단풍")
    assert a['uid']!=b['uid'] and signin(first)['uid']==a['uid']
    assert signin(first,"낙엽")['uid']!=a['uid']
    assert signin(first,"단풍")['uid']==a['uid']
    def api(user,action,net="A",**data):
        return rooms.handle(dict(action=action,token=user['token'],**data),net)
    denied(lambda:api(a,'create','',title='맵',mode='Yard'))
    for mode in ['Yard','Story']:
        start=api(a,'create',title='숲',mode=mode)
        code=start['room']['code']
        assert api(b,'list')['rooms'][0]['code']==code
        assert not api(b,'list','B')['rooms']
        denied(lambda:api(b,'join','B',code=code))
        joined=api(b,'join',code=code)
        assert len(joined['players'])==2
        assert len(set(tuple(p['at']) for p in joined['players'].values()))==2
        denied(lambda:api(b,'end',code=code,sid=joined['sid']))
        denied(lambda:api(b,'download',code=code,sid=joined['sid']))
        denied(lambda:api(b,'step','B',code=code,sid=joined['sid']))
        denied(lambda:api(a,'step',code=code,sid=joined['sid']))
        assert api(a,'download',code=code,sid=start['sid'])['snapshot']['blocks']['playKit']['survival']==(mode=='Story')
        api(b,'leave',code=code,sid=joined['sid'])
        api(a,'end',code=code,sid=start['sid'])
        assert not api(a,'list')['rooms']
        denied(lambda:api(b,'join',code=code))
        print('PASS',mode,'network filtering, UID separation, host-only saves and shutdown')

with TemporaryDirectory() as d:
    rooms.DATABASE=Path(d)/'tests.sqlite3'
    try:run()
    finally:
        for room in rooms.rooms.values():room.close()
