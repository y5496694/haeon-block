const hc=(()=>{
    const options={
        Pixels:[96,144,216,360,576,850,1500],
        Distance:[38,60,90,150,0], Rate:[20,24,30,45,60],Map:[2,5,10,30]
    };
    const labels={Pixels:['최소 · 9.6만','낮음 · 14만','보통 · 22만','중간 · 36만','높음 · 58만','선명 · 85만','최대 · 150만'],
        Distance:['매우 가까이','가까이','보통','멀리','전체'],Rate:options.Rate.map(n=>n+' FPS'),Map:options.Map.map(n=>'초당 '+n+'회')};
    const fields=['Pixels','Distance','Rate','Auto','Simple','Lite','Shade','Map','Sound','Meter'];
    const presets=[
        [144,38,24,true,true,true,false,2,true,false],
        [216,60,30,true,true,true,false,5,true,false],
        [576,150,45,true,true,true,true,10,true,false],
        [1500,0,60,false,false,false,true,30,true,false]
    ];
    const names=['최저','가볍게','균형','선명하게'];
    const weak=(navigator.deviceMemory||8)<=4||(navigator.hardwareConcurrency||8)<=4;
    const recommended=weak?0:touch?1:2;
    const profile=i=>Object.fromEntries(fields.map((name,j)=>[name,presets[i][j]]));
    const key='haeon-craft.graphics.v1';
    function read(){
        try{
            let code=location.hash.startsWith('#hc=')?location.hash.slice(4):localStorage.getItem(key);
            if(!code)return profile(recommended);
            let vs=code.split(',').map(Number);
            if(vs.length===fields.length&&fields.every((k,i)=>(options[k]||[0,1]).includes(vs[i])))
                return Object.fromEntries(fields.map((k,i)=>[k,options[k]?vs[i]:!!vs[i]]));
        }catch{}
        return profile(recommended);
    }
    const settings=read();
    let pixels=settings.Pixels,lastTime=0,drawCount=0,nextFrame=0,fps=0,slow=0,fast=0,measuring=false;
    let lastMap=0,resizePending=false;
    const dialog=$('craftSettings');
    const gear='<svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" aria-hidden="true"><path d="M4 6h6m6 0h4M4 12h1m6 0h9M4 18h9m6 0h1"/><circle cx="13" cy="6" r="2.5"/><circle cx="8" cy="12" r="2.5"/><circle cx="16" cy="18" r="2.5"/></svg>';
    const entry=$('hcOpen');
    const level=c=>presets.findIndex(p=>fields.slice(0,8).every((k,j)=>c[k]===p[j]));
    function summary(){
        entry.innerHTML=gear+'설정<span>'+(names[level(settings)]||'사용자 설정')+'</span>';
        document.documentElement.classList.toggle('hcFast',settings.Lite);
    }
    function persist(){
        const code=fields.map(k=>Number(settings[k])).join(',');
        try{localStorage.setItem(key,code);if(!location.hash.startsWith('#hc='))return;}catch{}
        // Narae Domain keeps the proxy origin opaque. Persist only public display
        // preferences in the URL fragment, never a game save or player identity.
        if(location.hash!=='#hc='+code){
            try{location.replace('#hc='+code);}catch{location.hash='hc='+code;}
        }
    }
    function collect(){
        return Object.fromEntries(fields.map(k=>[k,options[k]?Number($('hc'+k).value):$('hc'+k).checked]));
    }
    function mark(){
        const config=collect(),n=level(config);
        dialog.querySelectorAll('[data-profile]').forEach(b=>b.setAttribute('aria-pressed',Number(b.dataset.profile)===n));
        $('hcNote').textContent=[
            '구형 패드용입니다. 멀리 있는 물체를 줄이고 조작에 필요한 화면을 먼저 그립니다.',
            '태블릿에서 배터리와 발열 부담을 줄입니다.',
            '시야를 넓히고 블록에 실시간 그림자를 더합니다.',
            '원래 조명과 세밀한 모양을 사용합니다. 고성능 기기에 권장합니다.'
        ][n]||'직접 설정한 값입니다. 화면이 끊기면 해상도와 시야 거리를 낮춰 보세요.';
    }
    function display(c){
        for(const k of fields){
            const el=$('hc'+k);
            if(options[k])el.value=c[k];else el.checked=c[k];
        }
        mark();
    }
    function tab(detail){
        $('hcMain').hidden=detail;$('hcDetail').hidden=!detail;
        $('hcPerformance').setAttribute('aria-selected',!detail);
        $('hcExtras').setAttribute('aria-selected',detail);
        dialog.querySelector('.hcBody').scrollTop=0;
    }
    function open(){
        display(settings);tab(false);dialog.showModal();
    }
    for(const [k,vs] of Object.entries(options))vs.forEach((v,j)=>$('hc'+k).add(new Option(labels[k][j],v)));
    dialog.querySelectorAll('[data-profile]').forEach(b=>b.onclick=()=>{
        const c=collect();
        display({...profile(Number(b.dataset.profile)),Sound:c.Sound,Meter:c.Meter});
    });
    dialog.addEventListener('change',mark);
    $('hcPerformance').onclick=()=>tab(false);
    $('hcExtras').onclick=()=>tab(true);
    $('hcClose').onclick=()=>dialog.close();
    $('hcReset').onclick=()=>{display(profile(recommended));tab(false);};
    $('hcApply').onclick=async()=>{
        const selected=collect();
        if(selected.Lite!==settings.Lite){
            const apply=$('hcApply');
            apply.disabled=$('hcClose').disabled=true;
            apply.textContent='조명 준비 중…';
            try{await gpu.useLighting(selected.Lite);}
            catch(e){
                console.warn(e);tab(false);
                $('hcNote').textContent='이 기기에서 조명을 바꿀 수 없어요. 기존 설정을 유지합니다.';
                return;
            }finally{
                apply.disabled=$('hcClose').disabled=false;apply.textContent='적용하기';
            }
        }
        Object.assign(settings,selected);pixels=settings.Pixels;
        persist();summary();dialog.close();reset();resizePending=true;
        if(!playing)render();
        if(audio){
            if(!settings.Sound)audio.suspend().catch(console.warn);
            else if(!paused)audio.resume().catch(console.warn);
        }else if(playing&&settings.Sound)audioStart().catch(console.warn);
    };
    entry.onclick=open;
    $('resume').insertAdjacentHTML('afterend','<button type="button" id="hcPause">'+gear+'설정</button>');
    $('hcPause').onclick=open;
    summary();
    function reset(){
        nextFrame=lastTime=drawCount=slow=fast=0;measuring=false;
        $('hcCounter').hidden=true;
    }
    function due(now){
        const wait=1000/settings.Rate;
        if(now+1<nextFrame)return false;
        nextFrame=nextFrame===0||now-nextFrame>=wait?now+wait:nextFrame+wait;
        return true;
    }
    function frame(now,scene){
        if(!playing||paused||scene?.voyage&&scene.chapter<14){reset();return;}
        if(!measuring){lastTime=now;measuring=true;return;}
        drawCount++;
        if(now-lastTime<1100)return;
        fps=Math.round(drawCount*1000/(now-lastTime));
        lastTime=now;drawCount=0;
        $('hcCounter').hidden=!settings.Meter;
        if(settings.Meter)$('hcCounter').textContent=fps+' FPS';
        if(!settings.Auto)return;
        const rate=settings.Rate;
        slow=fps<rate*.78?slow+1:0;
        fast=fps>=rate*.95?fast+1:0;
        const next=slow>=2?Math.max(72,Math.round(pixels*.71)):fast>=5?Math.min(settings.Pixels,Math.ceil(pixels*1.17)):pixels;
        if(next!==pixels){pixels=next;slow=fast=0;resizePending=true;}
    }
    let fullMap=false;
    function mapDue(expanded){
        const now=performance.now();
        if(fullMap===expanded&&now-lastMap<1000/(expanded?(settings.Lite?10:20):settings.Map))return false;
        lastMap=now;fullMap=expanded;return true;
    }
    dialog.oncancel=e=>{if($('hcApply').disabled)e.preventDefault();};
    function beforeRender(){if(resizePending){resizePending=false;resize();}}
    return {settings,due,frame,reset,mapDue,beforeRender,get pixels(){return pixels;},info:()=>({fps,profile:names[level(settings)]||'사용자 설정',...settings,pixels,width:canvas.width,height:canvas.height})};
})();
