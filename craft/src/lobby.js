const multiplayer=(()=>{
    const panel=$('hcLobby'),note=$('lobbyNote'),button=$('multiplayer'),badge=$('netBadge');
    const modeName=m=>m==='Yard'?'창의':'서바이벌';
    let user,device,room,sid,mode='Yard',source=null,started=false,owner=false;
    let busy=false,waiting=false,lastPoll=0,sequence=0,failed=0,stopped=false;
    const edges=[];
    const tag=(n,id)=>n+' #'+id.slice(-5).toUpperCase();
    function show(id){
        for(const key of ['identity','browse','hosting'])$(key).hidden=key!==id;
        $('who').hidden=id==='identity';
        $('lobbyTitle').textContent=id==='hosting'?'방 만들기':'멀티 플레이';
        note.textContent='';
    }
    async function request(action,data={},keepalive=false){
        const abort=new AbortController(),timer=setTimeout(()=>abort.abort(),action==='step'?6500:18000);
        try{
            const response=await fetch('./api/lobby',{method:'POST',credentials:'omit',keepalive,signal:abort.signal,
                headers:{'Content-Type':'text/plain;charset=UTF-8'},
                body:JSON.stringify({action,token:user?.token,code:room?.code,sid,...data})});
            if(!response.ok)throw Error('서버에 연결하지 못했습니다.');
            const answer=await response.json();
            if(answer.error)throw Error(answer.error);
            return answer;
        }finally{clearTimeout(timer)}
    }
    function task(fn){return async e=>{
        if(busy)return;
        panel.setAttribute('aria-busy','true');busy=true;note.textContent='연결 중…';
        try{await fn(e);if(note.textContent==='연결 중…')note.textContent=''}
        catch(ex){note.textContent=ex.name==='AbortError'?'연결이 지연됩니다. 잠시 뒤 다시 시도하세요.':ex.message}
        finally{busy=false;panel.removeAttribute('aria-busy')}
    }}
    async function signIn(name){
        if(!device){
            device=panel.dataset.craftSession;
            delete panel.dataset.craftSession;
            if(!device)try{device=localStorage.getItem('haeon.craft.device')}catch{}
            if(!device){
                const res=await fetch('./api/device',{cache:'force-cache',credentials:'omit'});
                device=(await res.json()).key;
                try{localStorage.setItem('haeon.craft.device',device)}catch{}
            }
        }
        user=await request('login',{device,name});
        if(!user.uid){chooseName();return}
        $('who').textContent=tag(user.name,user.uid);
        await list();
    }
    function chooseName(){
        show('identity');$('nickname').value='';$('known').replaceChildren();
        for(const u of user?.profiles||[]){
            const b=document.createElement('button');b.textContent=tag(u.name,u.uid);
            b.onclick=task(()=>signIn(u.name));$('known').append(b);
        }
        $('nickname').focus();
    }
    async function list(){
        show('browse');
        const data=await request('list'),box=$('roomList');
        $('netLabel').textContent=data.network?'같은 네트워크의 방':'최근에 입장한 방';
        box.replaceChildren();
        for(const r of data.rooms){
            const b=document.createElement('button'),info=document.createElement('small');
            b.textContent=r.title;
            info.textContent=[modeName(r.mode),r.owner,r.count+'/'+r.limit].join(' · ');
            b.append(info);b.onclick=task(()=>join(r.code));box.append(b);
        }
        if(!data.rooms.length){
            const label=document.createElement('span');
            label.textContent=data.network?'열린 방이 없습니다. 새 방을 만들어 보세요.':'방을 만들거나 방장이 알려 준 코드로 입장하세요.';
            box.append(label);
        }
    }
    function pick(kind,snap=null,file=''){
        mode=kind;source=snap;
        for(const m of ['Yard','Story'])$('multi'+m).setAttribute('aria-pressed',String(m===kind));
        $('mapSource').textContent=source?'내 맵 · '+file+' · '+modeName(kind):'새 '+modeName(kind)+' 맵에서 시작합니다.';
        $('freshWorld').hidden=!source;
        $('ownSlot').hidden=!readSlot(mode).snapshot;
    }
    button.onclick=task(async()=>{
        panel.showModal();show('identity');note.textContent='로그인 확인 중…';
        await signIn();
    });
    $('lobbyClose').onclick=()=>panel.close();
    panel.oncancel=e=>{if(busy)e.preventDefault()};
    $('who').onclick=chooseName;
    $('login').onclick=task(()=>signIn($('nickname').value));
    $('nickname').onkeydown=e=>{if(e.key==='Enter'&&!e.isComposing)$('login').click()};
    $('refreshRooms').onclick=$('backRooms').onclick=task(list);
    $('newRoom').onclick=()=>{show('hosting');$('roomTitle').value=user.name+'의 월드';pick('Yard')};
    $('multiYard').onclick=()=>pick('Yard');$('multiStory').onclick=()=>pick('Story');
    $('freshWorld').onclick=()=>pick(mode);
    $('ownSlot').onclick=()=>pick(mode,readSlot(mode).snapshot,'브라우저 저장');
    $('openMine').onclick=()=>$('ownMap').click();
    $('ownMap').onchange=async e=>{
        const file=e.target.files[0];e.target.value='';if(!file)return;
        try{
            if(file.size>5000000)throw Error();
            const raw=JSON.parse(await file.text()),s=raw.snapshot||raw;
            const savedMode=s.blocks?.playKit?.survival?'Story':'Yard';
            if(!validSave(s,slot(savedMode))||s.revision!==game.revision)throw Error();
            pick(savedMode,s,file.name);note.textContent='';
        }catch{note.textContent='해온 크래프트에서 저장한 5MB 이하의 맵 파일을 선택하세요.'}
    };
    $('joinRoom').onclick=task(()=>join($('joinCode').value.trim().toUpperCase()));
    $('joinCode').onkeydown=e=>{if(e.key==='Enter')$('joinRoom').click()};
    $('hostRoom').onclick=task(async()=>{
        const data=await request('create',{mode,title:$('roomTitle').value,snapshot:source});
        begin(data);
    });
    async function join(code){begin(await request('join',{code}))}
    function apply(data){
        if(data.wait)return;
        if(data.base!==undefined){
            if(packet?.view.frame!==data.base){packet=null;return}
            const prior=packet.view,delta=data.view;
            data.view={...prior,...delta,state:{...prior.state,...delta.state},blocks:{...prior.blocks,...delta.blocks}};
            if(data.partUpdates)for(const [i,part] of data.partUpdates)data.view.blocks.parts[i]=part;
        }
        packet=data;
        const before=[...look];
        const adjusted=run({op:'replica',id:user.uid,packet:data});
        if(!started||adjusted[0]!==before[0]||adjusted[1]!==before[1])look=adjusted;
        const count=data.view.state.population;
        const status=room.title+' · '+count+'/'+room.limit;
        if(badge.textContent!==status)badge.textContent=status;
    }
    function begin(data){
        sid=data.sid;room=data.room;owner=data.host;mode=room.mode;
        resetInput();gpu.clear();run({op:'reset'});apply(data);
        started=true;online=true;playing=true;source=null;
        panel.close();$('intro').hidden=true;$('hud').hidden=false;badge.hidden=false;
        $('load').hidden=$('reset').hidden=true;$('save').hidden=!owner;
        $('save').textContent='내 맵으로 저장';
        $('save').onclick=download;
        $('returnSolo').textContent='방 나가기';
        $('returnSolo').onclick=()=>leave(false);
        if(owner){
            const end=document.createElement('button');end.id='roomEnd';end.textContent='방 종료';
            end.onclick=async()=>{if(await craftConfirm('모든 플레이어가 퇴장합니다. 맵을 저장했다면 방을 종료하세요.'))leave(true)};
            $('returnSolo').after(end);
        }
        document.title='해온 크래프트 · '+room.title;
        $('heading').textContent=room.title+' · '+room.code;
        resize();hc.reset();if(!touch)grab();audioStart().catch(console.warn);
        last=performance.now();requestAnimationFrame(loop);
    }
    async function download(){
        if(!owner||!packet)return;
        let snapshot;
        try{
            snapshot=(await request('download')).snapshot;
            if(!snapshot?.blocks)throw Error();
        }catch{$('heading').textContent='맵 저장에 실패했습니다. 다시 시도하세요.';return}
        const a=document.createElement('a');a.download='haeon-'+mode+'-'+Date.now()+'.json';
        a.href=URL.createObjectURL(new Blob([JSON.stringify({game:slot(mode),snapshot})],{type:'application/json'}));
        document.body.append(a);a.click();a.remove();setTimeout(()=>URL.revokeObjectURL(a.href),25000);
        if(paused)toggle();yard.notify('맵을 파일로 저장했습니다.');
    }
    async function leave(end){
        stopped=true;
        try{await request(end?'end':'leave',{})}catch{}
        location.reload();
    }
    window.addEventListener('pagehide',()=>{if(online&&!stopped)request('leave',{},true).catch(()=>{})});
    function poll(now,input){
        if(stopped)return;
        if(input&&(input.buttons?.length||input.wheel||input.use)&&edges.length<20)edges.push({...input,look:[...look]});
        if(waiting||now-lastPoll<(paused?340:58))return;
        if(paused)edges.length=0;
        waiting=true;lastPoll=now;
        const msg={...(edges.shift()||input||{}),aspect:Math.max(.4,Math.min(3,innerWidth/innerHeight)),seq:++sequence};
        if(msg.buttons)msg.buttons=msg.buttons.slice(0,16);
        if(msg.wheel)msg.wheel=Math.max(-8,Math.min(8,msg.wheel));
        request('step',{frame:packet?.view.frame,input:msg}).then(data=>{
            if(!stopped){apply(data);failed=0}
        }).catch(e=>{
            failed++;badge.textContent='재연결 중 · '+e.message;
            if(failed>=5||/종료|입장|찾을 수/.test(e.message)){
                stopped=true;if(!paused)toggle();$('heading').textContent='연결이 끊겼습니다 · 방 나가기를 눌러 주세요.';
            }
        }).finally(()=>waiting=false);
    }
    return {poll,tag};
})();
