// Both pointer and keyboard submit just one gear edge to the simulation.
// Release all old driving inputs; no implicit acceleration after a shift.
const shifter=(()=>{
    const button=$('hcShift'),box=$('hcClutch'),gate=$('hcGate'),knob=$('hcKnob'),info=$('hcGearInfo');
    const names=['중립','주행','항해','잠수','회전익','비행','우주','철도'];
    const need=['동력을 끊고 관성으로 이동','엔진 + 구동·조향 바퀴 또는 좌우 궤도','부력 블록 + 노 또는 방향타와 돛·수중 추진기','부력 블록 + 방향타 + 수중 추진기 + 평형수 탱크','로터 모터 + 프로펠러 + 꼬리 로터 또는 두 번째 로터 세트','좌우 주날개 + 승강 보조익 + 방향타 + 제트 모터','자세 제어기 + 제트 모터 + 우라늄이 든 핵융합 발전기','엔진 + 철도 바퀴 + 선로'];
    const use=['다시 움직이려면 기어를 넣고 시동을 켜세요.','전후진 · 좌우 조향 · 제동','물 위에서 전후진 · 좌우 조향','수중에서 부상 · 잠항','회전수를 높인 뒤 상승 · 하강','가속 후 기수를 들어 이륙','제트 가속 · 기수 조절 · 궤도 진입','선로 위에서 전후진 · 제동'];
    const codes=['N','D','W','S','H','F','O','T'];
    const switches=names.map((name,i)=>{
        const b=document.createElement('button');
        b.type='button';b.dataset.gear=String(i);
        b.innerHTML='<b>'+codes[i]+'</b>'+name;
        b.title=need[i];$('hcGears').appendChild(b);
        b.onclick=e=>{if(!e.detail&&active){pick(i);if(ready(i))finish(true)}};
        return b;
    });
    button.dataset.mobile=String(touch);
    let active=false,keyboard=false,seat='',mode=-1,mask=0,choice=-1,pointer=null,dx=0,dy=0,pending=-1,target='';
    const ready=i=>i>=0&&i<8&&!!(mask&(1<<i));
    function pick(i){
        choice=i;
        switches.forEach((el,j)=>el.classList.toggle('hcPick',i===j&&ready(j)));
        info.dataset.locked=String(i>=0&&!ready(i));
        info.textContent=i<0?'사용할 기어를 선택하세요. 회색 기어는 부품과 배선을 확인하세요.':
            ready(i)?names[i]+'  ·  '+use[i]:names[i]+'  ·  '+need[i];
    }
    function move(x,y){
        const col=Math.min(3,Math.max(0,Math.floor(4*x)));
        const row=y<.38?0:y>.62?1:-1;
        const index=row<0?-1:4*row+col;
        knob.style.left=(12.5+25*col)+'%';
        knob.style.top=(row<0?50:row?67:33)+'%';
        if(choice!==index)pick(index);
    }
    function open(pc){
        if(active||button.hidden||!playing||paused)return;
        resetInput();pointer=null;keyboard=pc;dx=dy=0;
        active=true;box.hidden=false;
        $('hcClutchLabel').textContent=names[mode]+' → 선택 중';
        $('hcShiftTip').textContent=pc?'Q를 누른 채 마우스 이동 · Q를 놓아 변속 · Esc 취소':'기어봉을 끌어 놓거나 원하는 모드를 누르세요.';
        knob.style.left=knob.style.top='50%';pick(-1);
    }
    function finish(commit){
        if(!active)return;
        const selected=choice,ok=commit&&ready(selected)&&selected!==mode;
        active=false;pointer=null;box.hidden=true;resetInput();
        if(ok){pending=selected;target=seat;}
    }
    button.onpointerdown=e=>{e.stopPropagation();e.preventDefault();open(false)};
    button.onclick=e=>{if(!e.detail)open(false)};
    $('hcCancel').onclick=()=>finish(false);
    box.onpointerdown=e=>{if(e.target===box)finish(false)};
    function dragKnob(e){
        const b=gate.getBoundingClientRect();
        move((e.clientX-b.left)/b.width,(e.clientY-b.top)/b.height);
    }
    gate.onpointerdown=e=>{
        if(pointer!==null)return;
        e.preventDefault();pointer=e.pointerId;
        gate.setPointerCapture(pointer);dragKnob(e);
    };
    gate.onpointermove=e=>{if(e.pointerId===pointer)dragKnob(e)};
    gate.onpointerup=e=>{
        if(e.pointerId!==pointer)return;
        pointer=null;dragKnob(e);if(ready(choice))finish(true);
    };
    gate.onpointercancel=()=>finish(false);
    window.addEventListener('mousemove',e=>{
        if(!active||!keyboard)return;
        if(document.pointerLockElement){
            dx=Math.max(-195,Math.min(195,dx+e.movementX));
            dy=Math.max(-90,Math.min(90,dy+e.movementY));
            move(.5+dx/400,.5+dy/190);
        }else dragKnob(e);
    },true);
    for(const type of ['pointermove','pointerdown','mousedown','wheel']){
        window.addEventListener(type,e=>{
            if(active&&!box.contains(e.target)){e.stopImmediatePropagation();if(e.cancelable)e.preventDefault()}
        },{capture:true,passive:false});
    }
    function key(e){
        const down=e.type==='keydown';
        if(!active&&!(down&&!e.repeat&&e.code==='KeyQ'&&!button.hidden&&!paused&&playing))return;
        e.preventDefault();e.stopImmediatePropagation();
        if(!active){open(true);return;}
        if(e.code==='KeyQ'&&!down&&keyboard){finish(true);return;}
        if(!down||e.repeat)return;
        if(e.code==='Escape'){finish(false);return;}
        if(e.code==='Enter'){finish(true);return;}
        let i=choice>=0?choice:mode;
        if(/^Digit[0-7]$/.test(e.code))i=Number(e.code.slice(-1));
        else if(e.code==='ArrowUp')i=i%4;
        else if(e.code==='ArrowDown')i=4+i%4;
        else if(e.code==='ArrowRight')i=(i+1)%8;
        else if(e.code==='ArrowLeft')i=(i+7)%8;
        else return;
        move(((i%4)+.5)/4,i<4?.19:.81);
    }
    window.addEventListener('keydown',key,true);
    window.addEventListener('keyup',key,true);
    window.addEventListener('blur',()=>finish(false));
    function sync(s){
        const hide=!s?.driver||s.passenger||s.mapOpen||s.bagOpen||s.storyScene||s.questOpen||s.gunAiming||!playing||paused||$('hud').hidden;
        if(hide||s.driver!==seat){finish(false);pending=-1;}
        button.hidden=!!hide;
        if(hide)return;
        seat=s.driver;
        if(mode===s.gearMode&&mask===s.gearMask)return;
        mode=s.gearMode;mask=s.gearMask;
        button.querySelector('span').textContent=codes[mode]+' '+names[mode];
        button.dataset.idle=String(mode===0);
        switches.forEach((el,i)=>{
            el.setAttribute('aria-current',String(i===mode));
            el.setAttribute('aria-disabled',String(!ready(i)));
        });
        if(active)pick(choice);
    }
    function input(data){
        if(!active&&pending<0)return data;
        const commands=pending>=0&&seat===target&&ready(pending)?['Gear'+pending]:[];
        pending=-1;
        return {buttons:commands,move:[0,0],look:data.look,hover:-1};
    }
    return {sync,input,cancel(){finish(false);pending=-1;button.hidden=true}};
})();
