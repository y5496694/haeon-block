const multiplayer=(()=>{
    const panel=$('hcLobby'),note=$('lobbyNote'),button=$('multiplayer'),badge=$('netBadge');
    const modeName=m=>m==='Yard'?'창의':'서바이벌';
    let user,device,room,sid,mode='Yard',source=null,started=false,owner=false;
    let busy=false,waiting=false,lastPoll=0,sequence=0,failed=0,stopped=false;
    const edges=[];
    let retry=null,retryAfter=0,latency=0,rosterAt=-Infinity,zip=typeof DecompressionStream==='function';
    const party=document.createElement('div');
    party.id='roomParty';party.hidden=true;party.setAttribute('aria-label','멀티 플레이 정보');
    const here=document.createElement('div'),names=document.createElement('div'),invite=document.createElement('button');
    const summary=document.createElement('div'),again=document.createElement('button');
    summary.className='roomSummary';invite.type=again.type='button';again.hidden=true;
    invite.textContent='방 코드 복사';again.textContent='다시 연결';
    summary.append(here,invite,again);party.append(summary,names);
    $('heading').after(party);
    invite.onclick=async()=>{
        try{await navigator.clipboard.writeText(room.code);invite.textContent='복사 완료'}
        catch{
            const range=document.createRange(),sel=getSelection();
            range.selectNodeContents(here);sel.removeAllRanges();sel.addRange(range);
            invite.textContent=document.execCommand('copy')?'복사 완료':'길게 눌러 복사';
        }
        setTimeout(()=>invite.textContent='방 코드 복사',2200);
    };
    function roster(rows){
        if(!rows)return;
        const zones=['테라','아우룸','비올라','니발리스','새별항','금환시','자운항','은설시'];
        const lines=rows.map(([uid,name,z,host])=>tag(name,uid)+(uid===user.uid?' · 나':'')+(host?' · 방장':'')+
            '   '+(mode==='Story'?zones[z]:'창의 모드')).join('\n');
        if(names.textContent!==lines)names.textContent=lines;
    }
    const tag=(n,id)=>n+' #'+id.slice(-5).toUpperCase();
    function show(id){
        for(const key of ['identity','browse','hosting'])$(key).hidden=key!==id;
        $('who').hidden=id==='identity';
        $('schoolServer').hidden=id==='hosting';
        $('lobbyTitle').textContent=id==='hosting'?'방 만들기':'멀티 플레이';
        note.textContent='';
    }
    async function request(action,data={},keepalive=false){
        const abort=new AbortController(),timer=setTimeout(()=>abort.abort(),action==='step'?6500:18000);
        try{
            const response=await fetch('./api/lobby',{method:'POST',credentials:'omit',keepalive,signal:abort.signal,
                headers:{'Content-Type':'text/plain;charset=UTF-8'},
                body:JSON.stringify({action,v:2,zip,token:user?.token,code:room?.code,sid,...data})});
            if(!response.ok)throw Error('서버에 연결하지 못했습니다.');
            let answer;
            if(response.headers.get('content-type')?.includes('application/octet-stream')){
                try{answer=await new Response(response.body.pipeThrough(new DecompressionStream('gzip'))).json()}
                catch{zip=false;throw Error('압축을 끄고 다시 연결합니다.')}
            }else answer=await response.json();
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
        if(!matchMedia('(pointer:coarse)').matches)$('nickname').focus({preventScroll:true});
    }
    async function list(auto=false){
        if(!auto)show('browse');
        const data=await request('list'),box=$('roomList');
        if(!panel.open||$('browse').hidden)return;
        const signature=JSON.stringify(data.rooms);
        if(auto&&(busy||box.contains(document.activeElement)||signature===box.dataset.rooms))return;
        box.dataset.rooms=signature;
        $('netLabel').textContent=data.network?'같은 네트워크의 방':'최근에 입장한 방';
        box.replaceChildren();
        for(const r of data.rooms){
            const b=document.createElement('button'),info=document.createElement('small');
            b.textContent=r.title;
            info.textContent=[modeName(r.mode),r.owner,r.count+'/'+r.limit].join(' · ');
            b.append(info);b.onclick=task(()=>join(r.code));box.append(b);
            b.disabled=r.count>=r.limit&&!r.mine;
            if(b.disabled)info.textContent+=' · 만원';
            if(r.mine)info.textContent+=' · 다시 입장';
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
        panel.showModal();show('identity');panel.scrollTop=0;note.textContent='프로필 확인 중…';
        await signIn();
    });
    $('lobbyClose').onclick=()=>panel.close();
    panel.oncancel=e=>{if(busy)e.preventDefault()};
    $('who').onclick=chooseName;
    $('login').onclick=task(()=>signIn($('nickname').value));
    $('nickname').onkeydown=e=>{if(e.key==='Enter'&&!e.isComposing)$('login').click()};
    $('refreshRooms').onclick=$('backRooms').onclick=task(()=>list());
    let refreshing=false;
    setInterval(async()=>{
        if(!panel.open||$('browse').hidden||document.hidden||busy||refreshing)return;
        refreshing=true;
        try{await list(true)}catch{}finally{refreshing=false}
    },5000);
    $('roomTitle').onkeydown=e=>{if(e.key==='Enter'&&!e.isComposing)$('hostRoom').click()};
    $('joinCode').oninput=e=>{if(!e.isComposing)e.target.value=e.target.value.toUpperCase().replace(/[\s-]/g,'').slice(0,8)};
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
    $('joinRoom').onclick=task(()=>{
        const code=$('joinCode').value.trim().toUpperCase();
        if(!/^[A-F0-9]{8}$/.test(code))throw Error('방 코드 8자리를 확인하세요.');
        return join(code);
    });
    $('joinCode').onkeydown=e=>{if(e.key==='Enter'&&!e.isComposing)$('joinRoom').click()};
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
            for(const [group,keys] of Object.entries(data.removed||{}))
                for(const key of keys)delete data.view[group][key];
            for(const [field,changes] of Object.entries(data.rows||{})){
                const rows=data.view.blocks[field]=prior.blocks[field].slice();
                for(const [i,fields,removed] of changes){
                    const record=rows[i]={...rows[i],...fields};
                    if(removed)for(const key of removed)delete record[key];
                }
            }
            if(data.fauna){
                const list=data.view.blocks.wildlife=prior.blocks.wildlife.slice();
                for(const [i,row] of data.fauna)list[i]=row;
            }
            if(data.partUpdates){
                const rows=data.view.blocks.parts=prior.blocks.parts.slice();
                for(const [i,part] of data.partUpdates)rows[i]=part;
            }
        }
        if(data.roster)roster(data.roster);
        else if(!paused&&Object.keys(data.players).length!==Object.keys(packet?.players||{}).length)
            roster(Object.entries(data.players).map(([uid,p])=>[uid,p.name,p.planet,owner&&uid===user.uid]));
        // Only the reconstructed snapshot crosses the JS/WASM boundary.
        const {view,id,zone,revision,players}=data;
        const next={view,id,zone,revision,players};
        const before=[...look];
        const adjusted=run({op:'replica',id:user.uid,packet:next});
        packet=next;
        if(!started||adjusted[0]!==before[0]||adjusted[1]!==before[1])look=adjusted;
        const count=data.view.state.population;
        const status=room.title+' · '+count+'/'+room.limit+(latency?' · '+Math.round(latency/10)*10+' ms':'');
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
        $('heading').textContent=room.title+' · '+modeName(mode);
        here.textContent=room.code;party.hidden=false;
        roster(Object.entries(data.players).map(([uid,p])=>[uid,p.name,p.planet,owner&&uid===user.uid]));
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
    again.onclick=async()=>{
        if(!stopped||again.disabled)return;
        again.disabled=true;
        try{
            const resumed=await request('join',{code:room.code,roster:true});
            sid=resumed.sid;packet=null;started=false;apply(resumed);started=true;
            stopped=false;retry=null;retryAfter=failed=sequence=0;edges.length=0;
            again.hidden=true;$('heading').textContent=room.title+' · '+modeName(mode);
        }catch(e){$('heading').textContent=e.message}
        finally{again.disabled=false}
    };
    function poll(now,input){
        if(stopped)return;
        if(input&&(input.buttons?.length||input.wheel||input.use||input.trade)&&edges.length<20)edges.push({...input,look:[...look]});
        if(waiting||now<retryAfter||now-lastPoll<(paused?200:edges.length?23:hc.settings.Lite?66:48))return;
        if(paused)edges.length=0;
        waiting=true;lastPoll=now;
        const msg=retry||{...(edges.shift()||input||{}),aspect:Math.max(.4,Math.min(3,innerWidth/innerHeight)),seq:++sequence};
        if(msg.buttons)msg.buttons=msg.buttons.slice(0,16);
        if(msg.wheel)msg.wheel=Math.max(-8,Math.min(8,msg.wheel));
        const start=performance.now(),roster=paused&&now-rosterAt>850;
        request('step',{frame:packet?.view.frame,input:msg,roster}).then(data=>{
            if(stopped)return;
            retry=null;failed=0;
            const elapsed=performance.now()-start;
            latency=latency?latency*.78+elapsed*.22:elapsed;
            if(data.roster)rosterAt=now;
            try{apply(data)}catch(e){packet=null;throw e}
        }).catch(e=>{
            if(stopped)return;
            // Duplicate sequence numbers are ignored on the server. Resend
            // only discrete actions, never stale continuous movement.
            if(!paused&&(msg.use||msg.buttons?.length||msg.wheel||msg.trade))retry=msg;
            failed++;retryAfter=performance.now()+Math.min(2200,160*2**(failed-1));
            badge.textContent='재연결 중 · '+failed+'회';
            if(failed>=5||/종료|입장|찾을 수|만료/.test(e.message)){
                stopped=true;if(!paused)toggle();again.hidden=false;
                $('heading').textContent='연결이 끊겼습니다 · '+e.message;
            }
        }).finally(()=>waiting=false);
    }
    return {poll,tag};
})();
