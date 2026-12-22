"""Authoritative game rooms for the loopback Narae origin. No user code runs on the host."""
import hashlib, json, os, re, secrets, shutil, sqlite3, subprocess, threading, time, unicodedata, sys
from collections import deque
from pathlib import Path
from wire import controls, changes, AssemblyCache, encode

BASE=Path(sys.executable if getattr(sys,'frozen',False) else __file__).resolve().parent
DATABASE=Path(os.environ.get('CRAFT_DB', BASE/'profiles.sqlite3'))
NODE=str(BASE/'runtime'/'node.exe') if getattr(sys,'frozen',False) else shutil.which("node") or r"C:\Program Files\nodejs\node.exe"
lock=threading.RLock()
sessions={}
devices={}
rooms={}
now=time.monotonic
class Problem(ValueError): pass

def label(s,n):
    if not isinstance(s,str): raise Problem("이름을 확인하세요.")
    s=unicodedata.normalize('NFC',s.strip())
    if not 1<=len(s)<=n or not re.fullmatch(r'[\w .가-힣ㄱ-ㅎㅏ-ㅣ-]+',s):
        raise Problem(f"한글, 영문, 숫자, 띄어쓰기 등으로 {n}자 이내로 적어 주세요.")
    return s

def bootstrap(key):
    handle=secrets.token_hex(32)
    with lock:devices[handle]=(key,now())
    return handle

def login(data):
    key=data.get("device","")
    if not isinstance(key,str) or not re.fullmatch('[a-f0-9]{64}',key):raise Problem('기기 저장소를 확인하세요.')
    with lock:
        if key in devices:key=devices[key][0]
    device=hashlib.sha256(key.encode()).hexdigest()
    with lock,sqlite3.connect(DATABASE) as db:
        db.execute("CREATE TABLE IF NOT EXISTS users(device TEXT, name TEXT, uid TEXT UNIQUE, seen INTEGER, PRIMARY KEY(device,name))")
        name=data.get("name")
        if name is not None:
            name=label(name,12)
            db.execute("INSERT INTO users VALUES(?,?,?,?) ON CONFLICT(device,name) DO UPDATE SET seen=excluded.seen",
                (device,name,secrets.token_hex(12),time.time_ns()))
        rows=db.execute("SELECT name,uid FROM users WHERE device=? ORDER BY seen DESC LIMIT 16",(device,)).fetchall()
        if not rows:return {}
        name,uid=rows[0]
        token=secrets.token_urlsafe(28)
        sessions[token]=[uid,name,now()]
        return dict(name=name,uid=uid,token=token,profiles=[dict(name=n,uid=u) for n,u in rows])

# One bounded watchdog across all workers. Never wait behind the room
# lock held by the very request that may be stuck in a pipe read.
pending={}
watcher=None
def watch():
    while True:
        time.sleep(.4)
        with lock:
            expired=[p for p,deadline in pending.items() if now()>deadline]
            for child in expired:
                pending.pop(child,None)
                try:child.kill()
                except OSError:pass

def arm(child):
    global watcher
    with lock:
        if watcher is None:
            watcher=threading.Thread(target=watch,daemon=True)
            watcher.start()
        pending[child]=now()+12

class Player:
    def __init__(self,name):
        self.name=name
        self.last=now()
        self.sid=secrets.token_urlsafe(18)
        self.seq=0
        self.held={}
        self.edges=deque(maxlen=24)
        self.sent=None
    def queue(self,msg):
        if msg.get('seq',0)<=self.seq:return
        frame=controls(msg,self.seq)
        self.seq=frame['seq']
        self.held={k:v for k,v in frame.items() if k not in ('use','buttons','wheel','hover','trade','bagStamp')}
        if frame.get('use') or frame.get('buttons') or frame.get('wheel') or 'trade' in frame:
            self.edges.append(frame)
    def input(self):
        if now()-self.last>1:
            self.edges.clear()
            return {}
        return self.edges.popleft() if self.edges else self.held

class Room:
    def __init__(self,uid,owner,name,mode,network,code):
        self.uid,self.owner,self.name,self.mode,self.network,self.code=uid,owner,name,mode,network,code
        self.members={}
        self.known=set()
        self.lock=threading.RLock()
        self.last=now()
        self.starting=True
        self.closed=False
        self.cache=AssemblyCache()
        self.child=None
    def launch(self,snapshot):
        self.child=subprocess.Popen([NODE,'--max-old-space-size=256','host.cjs'],cwd=BASE,
            stdin=subprocess.PIPE,stdout=subprocess.PIPE,stderr=subprocess.DEVNULL,creationflags=getattr(subprocess,"CREATE_NO_WINDOW",0))
        self.revision=self.call(dict(create=self.mode,owner=self.uid,snapshot=snapshot))["revision"]
        self.tick=now()
    def call(self,command):
        child=self.child
        arm(child)
        try:
            child.stdin.write((encode(command)+'\n').encode())
            child.stdin.flush()
            value=json.loads(child.stdout.readline(32*1024*1024))
            if 'error' in value:raise Problem('맵 데이터와 모드를 확인해 주세요.')
            return value
        except (OSError,ValueError) as e:
            self.close()
            raise Problem("현재 맵을 열 수 없습니다. 저장 파일과 게임 버전을 확인하세요.") from e
        finally:
            with lock:pending.pop(child,None)
    def close(self):
        self.closed=True
        if self.child:
            self.child.kill()
            self.child.wait(3)
            self.child.stdout.close()
            self.child.stdin.close()
            self.child=None
    def prune(self):
        self.members={uid:p for uid,p in self.members.items() if now()-p.last<36}
    def summary(self):
        return dict(code=self.code,title=self.name,owner=self.owner,mode=self.mode,count=len(self.members),limit=8)
    def play(self,uid,name,action,data):
        with self.lock:
            if self.closed:raise Problem("방이 종료됐습니다.")
            self.prune()
            joining=action in ('create','join')
            if joining:
                if uid not in self.members and (len(self.members)>=8 or (uid not in self.known and len(self.known)>=48)):
                    raise Problem("방이 가득 찼습니다.")
                self.known.add(uid)
                self.members[uid]=Player(name)
            p=self.members.get(uid)
            if not p or not joining and data.get('sid')!=p.sid:raise Problem("다시 입장해 주세요.")
            self.last=p.last=now()
            if action=='end' and uid==self.uid:
                self.close()
                return dict(done=True)
            if action=='download' and uid==self.uid:
                return dict(snapshot=self.call(dict(download=uid)))
            if action=='leave':
                self.members.pop(uid)
                return dict(done=True)
            if not joining:p.queue(data.get('input',{}))
            # Coalesce polls in a single 60 Hz timeline, preserving click order.
            current=now()
            elapsed=current-self.tick
            if elapsed<.045 and not joining:
                world=self.world
                if data.get('frame')==world['frame']:return dict(wait=True)
            else:
                # Keep the fractional remainder. A congested tablet may poll only
                # 4-8 times/s. Cap catch-up to avoid simulating a sleeping tab.
                frames=max(1,min(18,int(elapsed*60)))
                self.tick=min(current,max(self.tick+frames/60,current-1/60))
                commands={u:x.input() for u,x in self.members.items()}
                world=self.world=self.cache.unpack(self.call(dict(players=commands,frames=frames,shareAssemblies=True)))
            view=world["views"][uid]
            base=p.sent if p.sent and p.sent['frame']==data.get('frame') else None
            reply=changes(base,view,sparse=True,compact=data.get('v')==2)
            reply['view']['sounds']=view['sounds']
            p.sent=view
            zone=world['players'][uid]['planet']
            players={u:{**v,'name':self.members[u].name} for u,v in world['players'].items() if u in self.members and v['planet']==zone}
            reply.update(players=players,revision=self.revision,id=uid,zone=zone)
            if data.get("roster") is True:
                reply["roster"]=[[u,self.members[u].name,entry['planet'],u==self.uid]
                                 for u,entry in world['players'].items() if u in self.members]
            if joining:reply.update(sid=p.sid,room=self.summary(),host=uid==self.uid)
            self.starting=False
            return reply

def validate(snapshot,mode):
    if snapshot is None:return
    if not isinstance(snapshot,dict):raise Problem("게임 저장 파일을 선택하세요.")
    b=snapshot.get('blocks')
    if not isinstance(b,dict) or not isinstance(b.get('parts'),list) or len(b['parts'])>6000:raise Problem("잘못된 맵이거나 블록이 너무 많습니다.")
    voyage=b.get('voyage') or {}
    if voyage.get('cover') or bool(b.get('playKit',{}).get('survival'))!=(mode=='Story'):
        raise Problem("저장한 게임 모드를 확인하세요.")
    if mode=='Story' and voyage.get('panel',14)<14:raise Problem("서바이벌 도입부 이후 저장한 맵을 선택하세요.")
    b.pop('otherMode',None)

def handle(data,network):
    if not isinstance(data,dict):raise ValueError()
    action=data.get("action")
    if action=="login":return login(data)
    with lock:
        who=sessions.get(data.get('token'))
        if not who:raise Problem("로그인이 만료됐습니다. 다시 접속해 주세요.")
        uid,name,_=who
        who[2]=now()
        if not network:
            raise Problem("접속망을 확인할 수 없습니다. 같은 Wi-Fi에 연결한 뒤 다시 시도하세요.")
        if action=="list":
            show=[dict(r.summary(),mine=uid in r.members) for r in rooms.values() if not r.closed and not r.starting and network==r.network]
            return dict(rooms=show,network=True)
        if action=="create":
            mode=data.get('mode')
            if mode not in ('Yard','Story'):raise ValueError()
            title=label(data.get('title'),24)
            snap=data.get('snapshot')
            validate(snap,mode)
            active=[r for r in rooms.values() if not r.closed]
            if len(active)>=10 or sum(r.uid==uid for r in active)>=3:raise Problem("기존 방을 종료한 뒤 다시 만들어 주세요.")
            while True:
                code=secrets.token_hex(4).upper()
                if code not in rooms:break
            r=Room(uid,name,title,mode,network,code)
            rooms[code]=r
        else:
            r=rooms.get(data.get('code'))
            if not r or r.closed or r.starting or r.network!=network:
                raise Problem("같은 네트워크의 방을 찾을 수 없습니다.")
    if action=="create":
        try:
            with r.lock:
                r.launch(snap)
                return r.play(uid,name,action,data)
        except Exception:
            r.close()
            raise
    if action not in ("join","step","leave","end","download"):raise ValueError()
    if action in ("end","download") and uid!=r.uid:raise Problem("방장만 사용할 수 있습니다.")
    return r.play(uid,name,action,data)

def cleanup():
    while True:
        time.sleep(12)
        with lock:
            for k in list(devices):
                if now()-devices[k][1]>86400:del devices[k]
            for k in list(sessions):
                if now()-sessions[k][2]>3600:del sessions[k]
            copy=list(rooms.values())
        for r in copy:
            with r.lock:
                r.prune()
                if r.closed or now()-r.last>600:
                    r.close()
                    with lock:rooms.pop(r.code,None)
