import {prepare} from "./core.js";
import {raceOverlay} from "./race.js";
import {graphics} from "./gl.js";
const $=s=>document.getElementById(s);
const canvas=$("world");
let touch=matchMedia("(pointer:coarse)").matches||navigator.maxTouchPoints>0;
function fail(e){
    $("error").hidden=false;$("error").textContent=String(e.stack||e);
    console.error(e);
}
window.addEventListener("unhandledrejection",e=>fail(e.reason));
window.addEventListener("error",e=>fail(e.error||e.message));
const wholeFiles=new Map();
const transfer={requests:0,bytes:0,whole:0};
// Bound the initial burst of large model and texture downloads through the tunnel.
// Retry only reads, never race results or other state-changing requests.
const waiting=[];
let slots=4;
async function fetchAsset(path,opts){
    if(slots>0)slots--;
    else await new Promise(resolve=>waiting.push(resolve));
    try{
        for(let attempt=0;;attempt++){
            let resp;
            try{
                resp=await fetch(path,opts);
                if(resp.ok)return {status:resp.status,raw:new Uint8Array(await resp.arrayBuffer())};
            }catch(error){
                if(attempt>=2||error.name==="AbortError")throw error;
            }
            if(resp&&!resp.ok){
                await resp.body?.cancel();
                if(attempt>=2||!(resp.status===408||resp.status===429||resp.status>=500))
                    throw Error(path+" "+resp.status);
            }
            await new Promise(resolve=>setTimeout(resolve,250*2**attempt));
        }
    }finally{
        if(waiting.length)waiting.shift()();
        else slots++;
    }
}
async function bytes(path,start,len){
    if(wholeFiles.has(path)){
        const source=wholeFiles.get(path);
        return len?source.subarray(start,start+len):source;
    }
    if(window.localGame){
        const data=atob(window.localGame[path]);const bytes=new Uint8Array(data.length);
        for(let i=0;i<data.length;i++)bytes[i]=data.charCodeAt(i);
        if(len)wholeFiles.set(path,bytes);
        return len?bytes.subarray(start,start+len):bytes;
    }
    const opts=start===undefined?{}:{headers:{Range:"bytes="+start+"-"+(start+len-1)}};
    const {status,raw}=await fetchAsset(path,opts);
    if(len&&path.toLowerCase().endsWith(".hvg")){
        transfer.requests++;transfer.bytes+=raw.length;
        if(status===200){
            // Static hosts without byte ranges must download this file only once.
            wholeFiles.set(path,raw);transfer.whole++;
            return raw.subarray(start,start+len);
        }
        if(status!==206 || raw.length!==len)throw Error("Wrong geometry range");
    }
    return raw;
}
async function loadHaeon(){
    if(!window.localGame)return window.Haeon({});
    const binary=await bytes("haeon.wasm");
    // This Emscripten build waits for ready() and ignores the hook's return value.
    // Forward asynchronous failures to the caller as well as factory failures.
    return new Promise((resolve,reject)=>{
        window.Haeon({
            instantiateWasm(imports,ready){
                WebAssembly.instantiate(binary,imports)
                    .then(({instance,module})=>ready(instance,module))
                    .catch(reject);
                return {};
            }
        }).then(resolve,reject);
    });
}
const mod=await loadHaeon();
const {run,fill,game,files,init,geometry,settle}=await prepare(mod,bytes);
// Touch-capable laptops still need mouse capture when a mouse starts play.
if(game.blocks)touch=matchMedia("(pointer:coarse)").matches;
let mouseMode=!touch,lockPending=false;
function sprites(){
    const screen=canvas.getContext("2d"),source=document.createElement("canvas"),ctx=source.getContext("2d");
    return {clear(){},error(){return 0},render(s){
        const [ptr,w,h]=s.flat;
        if(source.width!==w||source.height!==h){source.width=w;source.height=h;}
        const rgba=new Uint8ClampedArray(mod.HEAPU8.buffer,ptr,w*h*4);
        ctx.putImageData(new ImageData(rgba,w,h),0,0);
        const scale=Math.min(canvas.width/w,canvas.height/h);
        screen.imageSmoothingEnabled=false;
        screen.fillStyle="#0c1019";screen.fillRect(0,0,canvas.width,canvas.height);
        screen.drawImage(source,(canvas.width-w*scale)/2,(canvas.height-h*scale)/2,w*scale,h*scale);
    }};
}
function blockLogo(){
    $("title").innerHTML='<svg viewBox="-1 -1 74 19" role="img" aria-label="해온 블럭" xmlns="http://www.w3.org/2000/svg"><defs><path id="titleFirst" d="M2 0h5v2h-5zM0 3h9v2h-9zM1 6h7v2h-7zM1 8h2v4h-2zM6 8h2v4h-2zM1 12h7v2h-7zM10 1h2v14h-2zM12 7h2v2h-2zM14 0h2v16h-2zM20 0h11v2h-11zM20 2h2v3h-2zM29 2h2v3h-2zM20 5h11v2h-11zM24 7h3v2h-3zM18 9h15v2h-15zM20 12h3v4h-3zM22 14h10v2h-10z"/><path id="titleLast" d="M40 0h3v6h-3zM50 0h3v6h-3zM43 1h7v2h-7zM43 4h7v2h-7zM39 7h15v1.6h-15zM40 9.5h13v1.5h-13zM50 11h3v1h-3zM40 12h13v1.5h-13zM40 13.5h3v1h-3zM40 14.5h13v1.5h-13zM56 0h9v2h-9zM62 2h3v1.5h-3zM56 3.5h9v2h-9zM56 5.5h3v1.5h-3zM56 7h9v2h-9zM66 3.5h3v2h-3zM69 0h3v10h-3zM58 11h14v2h-14zM69 13h3v3h-3z"/></defs><g stroke="#11283d" stroke-width="1.35" stroke-linejoin="round"><use href="#titleFirst"/><use href="#titleLast"/><use href="#titleFirst" y=".95"/><use href="#titleLast" y=".95"/></g><use href="#titleFirst" y=".95" fill="#7a9ead"/><use href="#titleLast" y=".95" fill="#d55d20"/><use href="#titleFirst" fill="#fffce9"/><use href="#titleLast" fill="#ffbf32"/></svg>';
}
if(game.blocks?.castle){
    $("intro").classList.add("blockLoading");
    blockLogo();
    $("label").textContent="그래픽 준비 중";
    $("label").setAttribute("role","status");
}
if(game.circuit){
    $("title").textContent="HORIZON";$("label").textContent="N A R A E";
    $("subtitle").textContent="코스타 벨라 준비 중";
}
const gpu=game.plane?sprites():await graphics(canvas,mod,game,init,files);
if(game.blocks?.castle)$("label").textContent="블록 세상 불러오는 중";
let online=JSON.parse(new TextDecoder().decode(await bytes("room.json"))).players;
const preset=game.world.look||[0,0], hud=game.hud||{};
let look=[...preset],last=0,acc=0,playing=false,overlay=true,keys=new Set(),pressed=new Set(),axis=[0,0],drag=null,paused=false;
let audio,clips=new Map(),loops=new Map(),sounds=[],ws,ident,seq=0,lastSend=0,prev,packet,arrival=0,period=50;
document.title=game.title;
if(!game.blocks?.castle||online)$("title").textContent=game.title.split("/")[0].trim().toUpperCase();
$("subtitle").textContent=game.title.split("/").slice(1).join(" / ").trim()||hud.location||hud.objective||"";
$("mode").textContent=online?"CO-OP   /   "+online:"SINGLE PLAYER";
$("instructions").textContent=touch?"왼쪽 이동  ·  오른쪽 시점 조절  ·  버튼으로 상호작용":"WASD 이동     ·     마우스 시점     ·     Space 점프     ·     E 사용";
if(game.gallery){
    $("instructions").textContent=touch?"오른쪽 시점 조절   ·   스캔   ·   Q 장비   ·   T 전원 팩":hud.help;
    document.querySelector('[data-key="KeyE"]').textContent="스캔";
}else if(game.plane){
    $("instructions").textContent=touch?"왼쪽 이동   ·   오른쪽 버튼으로 점프와 사용":hud.help;
}
if(!game.blocks?.castle)$("label").textContent=hud.chapter||"HAEON    /    EXPLORER";
$("chapter").textContent=hud.location||hud.chapter||game.title;
const race=game.circuit?raceOverlay(game,$,touch):null;
const yard=game.blocks?(await import("./blocks.js")).blockOverlay($,touch,keys,pressed,grab):null;
let soloStory=yard&&game.blocks.castle&&!online,crew=null;
let yardStart=false;
function changeMode(mode){
    run({op:"step",buttons:[mode],frames:1});
    look=[...run({op:"state"}).snapshot.look];
}
if(soloStory){
    blockLogo();
    const chapter=$("label").textContent;
    $("label").textContent="항해 일지 불러오는 중";
    const sheets=await Promise.all([0,1,2,3].map(async i=>{
        const data=await bytes("assets/story/"+i+".png");
        const image=new Image();
        image.src=URL.createObjectURL(new Blob([data],{type:"image/png"}));
        await image.decode();
        return image;
    }));
    sheets.forEach((image,i)=>document.documentElement.style.setProperty("--art"+i,"url("+image.src+")"));
    $("label").textContent=chapter;
    $("intro").classList.add("space");
    $("play").insertAdjacentHTML("afterend",'<button id="testStart" type="button" disabled>창의 모드</button>');
    $("testStart").onclick=()=>{yardStart=true;$("play").click();};
    $("resume").insertAdjacentHTML("afterend",'<button id="switchMap" type="button">창의 모드로 이동</button>');
    $("heading").textContent="해온 블럭  /  설정";
    crew=(await import("./survival.js")).survivalRoom({$,game,run,touch,resetInput,grab,controls,
        onReady(n,direction){
            online=n;soloStory=false;look=[...direction];resetInput();
            $("play").click();
        }
    });
    $("switchMap").onclick=()=>{
        changeMode(stats?.blocks?.voyage?"Yard":"Story");
        toggle();render();
    };
}
if(game.blocks?.castle){
    $("intro").classList.remove("blockLoading");
    $("label").removeAttribute("role");
}
if(touch)$("touch").style.display="block";
async function audioStart(){
    if(!window.AudioContext)return;
    audio=new AudioContext();await audio.resume();
    for(const [id,path] of Object.entries(game.assets)){
        if(path.endsWith(".wav"))clips.set(id,await audio.decodeAudioData(files.get(id).slice().buffer));
    }
}
function mix(events){
    sounds.push(...events);
    if(!audio)return;
    sounds=sounds.filter(([key,db,loop])=>{
        if(!clips.has(key))return true;
        if(loop&&loops.has(key))return false;
        const node=audio.createBufferSource(),gain=audio.createGain();
        node.buffer=clips.get(key);node.loop=loop;gain.gain.value=Math.min(1,10**(db/20));
        node.connect(gain).connect(audio.destination);node.start();
        if(loop){
            node.level=gain.gain;node.base=gain.gain.value;
            loops.set(key,node);
        }
        return false;
    });
}
function resize(){
    const maxPixels=yard&&touch?850000:game.quality==="low"?580000:game.quality==="high"?3000000:1500000;
    const resolution=Math.min(devicePixelRatio,Math.sqrt(maxPixels/(innerWidth*innerHeight)));
    canvas.width=Math.max(1,Math.floor(innerWidth*resolution));canvas.height=Math.max(1,Math.floor(innerHeight*resolution));
    if(yard)run({op:"viewport",aspect:canvas.width/canvas.height});
}
resize();
const view=()=>({aspect:canvas.width/canvas.height,height:canvas.height});
async function readyView(){
    if(Object.keys(game.virtualFiles||{}).length)await settle(view());
    render();
}
window.addEventListener("resize",()=>{
    resize();
    if(playing)return;
    // Only an orientation change on the cover needs to reframe the title.
    // A save restore may still have the previous frame's title flag here.
    if(soloStory&&stats?.blocks?.titleScreen)changeMode(innerWidth<innerHeight?"TitlePortrait":"Title");
    readyView().catch(fail);
});
let stats;
// Keep the personal best independent of F5/F9 and game resets. A portable
// snapshot also carries it when browser storage is unavailable.
const raidKey="haeon:blocks:raid-best:v1";
let raidBest={wave:0,kills:0};
function restoreRaidBest(){
    if(!yard||online)return;
    try{
        const r=JSON.parse(localStorage.getItem(raidKey));
        if(Number.isInteger(r?.wave)&&Number.isInteger(r?.kills)&&r.wave>0&&r.wave<=1000000&&r.kills>=0&&r.kills<=1000000000&&
           (r.wave>raidBest.wave||(r.wave===raidBest.wave&&r.kills>raidBest.kills)))raidBest={wave:r.wave,kills:r.kills};
    }catch{}
    if(raidBest.wave)run({op:"raidBest",...raidBest});
}
restoreRaidBest();
function trackRaidBest(s){
    if(online||!s.raidBestWave)return;
    const wave=s.raidBestWave,kills=s.raidBestKills;
    if(wave<raidBest.wave||(wave===raidBest.wave&&kills<=raidBest.kills))return;
    restoreRaidBest();
    if(wave<raidBest.wave||(wave===raidBest.wave&&kills<=raidBest.kills))return;
    raidBest={wave,kills};
    try{localStorage.setItem(raidKey,JSON.stringify(raidBest));}
    catch{yard.notify("브라우저 저장 제한  ·  F5로 최고 기록을 파일에 저장하세요");}
}
function render(){
    const s=run({op:"draw",...view()});
    gpu.render(s);mix(s.sounds);
    if(race){
        race.update(s);
        const a=s.state;
        for(const [key,node] of loops){
            let gain=node.base*(s.won ? .075 : 1);
            if(key==="motor"){
                node.playbackRate.setTargetAtTime(Math.min(2.9,Math.max(.31,(a.rpm||950)/3000)),audio.currentTime,.026);
                gain*=.48+.52*Math.max(0,a.load||0);
            }else if(key==="air")gain*=Math.min(1,(a.speed||0)/172);
            else if(key==="skid")gain*=a.scrub||0;
            node.level.setTargetAtTime(gain,audio.currentTime,.033);
        }
    }
    if(s.stream.requests.length)fill(s.stream);
    if(s.geometry.ready===false)geometry(s.geometry).catch(fail);
    $("goal").textContent=s.won?(hud.ending||"완료")+(game.gallery?"   /   "+s.state.score+" PTS":""):s.objective;
    $("count").textContent=hud.counter?(s.state[hud.counter]||0)+"  /  "+hud.count:"";
    $("toast").textContent=s.message;
    $("hint").textContent=s.prompt;
    $("aim").hidden=hud.reticle===false||s.won||s.cinematic;
    if(yard){
        if(playing&&!paused&&s.frame!==stats?.frame)look=s.look;
        trackRaidBest(s.state);
        const prevOpen=yard.open();
        yard.update(s);
        if(touch&&!prevOpen&&yard.open())clearTouches();
        // Boarding an automatic shuttle or a passenger seat takes control
        // of movement. A finger held through arrival must not start walking.
        if(touch&&stickId!==null&&stick.hidden)centerStick();
        if(padFingers.size)for(const [el,t] of padFingers){
            if(el.hidden||(el.dataset.icon!==t.icon&&t.code!=="KeyG"))releasePad(el,t.id);
        }
    }
    if(crew?.joined())crew.labels(s);
    stats={blocks:yard?s.state:null,race:race?s.state:null,geometry:s.geometry,meshTransfer:{...transfer},frame:s.frame,draws:s.draw.length,eye:s.eye,stream:s.stream,players:packet?Object.keys(packet.players).length:0,zone:packet?.zone??null};
}
// Pointer captures belong to the finger that started the gesture.
let stickId=null,stickRun=false;
const padFingers=new Map();
function centerStick(){
    stickId=null;stickRun=false;axis=[0,0];
    $("stick").firstElementChild.style.transform="";
    $("stick").classList.remove("fullTilt");
}
function clearTouches(){
    centerStick();drag=null;
    for(const [button,t] of padFingers){
        keys.delete(t.code);
        button.classList.remove("heldPad");
    }
    padFingers.clear();
}
function resetInput(){keys.clear();pressed.clear();clearTouches()}
function turn(x,y){
    if(game.plane||race||yard?.open())return;
    const motion=stats?.blocks?.aimSensitivity??1;
    x*=motion;y*=motion;
    look[0]=Math.max(-89,Math.min(89,look[0]-y*.16));look[1]=(look[1]-x*.16)%360;
}
function grab(){
    if(crew?.joined()&&crew.busy())return;
    if(race||game.plane||!mouseMode||lockPending||document.pointerLockElement===canvas)return;
    if(!canvas.requestPointerLock){yard?.lockHint(true,true);return;}
    canvas.focus({preventScroll:true});
    lockPending=true;
    function denied(){lockPending=false;yard?.lockHint(true);}
    try{canvas.requestPointerLock()?.catch(denied);}catch{denied();}
}
canvas.tabIndex=-1;
document.addEventListener("pointerlockerror",()=>{lockPending=false;yard?.lockHint(true);});
document.addEventListener("pointerlockchange",()=>{
    lockPending=false;
    if(document.pointerLockElement===canvas)yard?.lockHint(false);
    else if(yard&&playing&&!paused&&!yard.open()&&!yard.closing()&&!(crew?.joined()&&crew.busy()))toggle();
});
const mouseKeys=["LMB","MMB","RMB"];
function workshopButton(e,down){
    const key=mouseKeys[e.button];
    if(!key)return;
    if(!down)keys.delete(key);
    else if(!keys.has(key)){keys.add(key);pressed.add(key);}
}
canvas.onpointerdown=e=>{
    if(yard && e.pointerType==="mouse" && playing && !paused){
        mouseMode=true;
        if(document.pointerLockElement!==canvas && canvas.requestPointerLock){grab();return;}
        workshopButton(e,true);
        if(!canvas.requestPointerLock){canvas.setPointerCapture(e.pointerId);drag=e;}
        return;
    }
    if(e.pointerType==="mouse"){if(game.gallery&&e.button===0)pressed.add("KeyE");grab();}
    else if(!drag){canvas.setPointerCapture(e.pointerId);drag=e;}
};
// A second mouse button during a drag does not dispatch a second pointerdown.
canvas.addEventListener("mousedown",e=>{
    if(!yard||paused||!playing||document.pointerLockElement!==canvas)return;
    // Cancel default actions here so pointerdown cannot suppress mouseup
    // or the second mousedown while aiming and firing at the same time.
    e.preventDefault();
    workshopButton(e,true);
});
window.addEventListener("mouseup",e=>{
    if(!yard)return;
    workshopButton(e,false);
});
function endDrag(e){if(drag?.pointerId===e.pointerId)drag=null}
canvas.onpointerup=e=>{
    endDrag(e);
    if(yard&&e.pointerType==="mouse")workshopButton(e,false);
};
canvas.onpointercancel=e=>{
    endDrag(e);
    if(yard&&e.pointerType==="mouse")for(const key of mouseKeys)keys.delete(key);
};
canvas.onpointermove=e=>{
    // Chorded mouse buttons can arrive as pointermove with a changed button.
    if(yard&&playing&&!paused&&e.pointerType==="mouse"&&e.button>=0&&
       (document.pointerLockElement===canvas||drag?.pointerId===e.pointerId))
        workshopButton(e,!!(e.buttons&[1,4,2][e.button]));
    if(document.pointerLockElement===canvas&&!paused&&playing)turn(e.movementX,e.movementY);
    else if(drag&&drag.pointerId===e.pointerId){turn((e.clientX-drag.clientX)*1.8,(e.clientY-drag.clientY)*1.8);drag=e;}
};
canvas.onlostpointercapture=endDrag;
const stick=$("stick");
function steer(e){
    if(stickId!==e.pointerId||!stick.hasPointerCapture(e.pointerId))return;
    const b=stick.getBoundingClientRect(),dx=e.clientX-b.left-b.width*.5,dy=e.clientY-b.top-b.height*.5;
    const dist=Math.hypot(dx,dy),limit=yard?Math.max(20,Math.min(b.width,b.height)*.32):38;
    const dead=yard ? .11*limit : 0;
    const scale=Math.max(0,Math.min(1,(dist-dead)/(limit-dead)))/Math.max(dist,.001);
    axis=[dx*scale,-dy*scale];
    const radius=yard?limit*.87:34;
    stick.firstElementChild.style.transform="translate("+axis[0]*radius+"px,"+(-axis[1]*radius)+"px)";
    stickRun=yard&&dist>=limit*(stickRun ? .81 : .94);
    stick.classList.toggle("fullTilt",!!stickRun);
}
stick.onpointerdown=e=>{
    if(stick.hidden||stickId!==null||paused)return;
    stick.setPointerCapture(e.pointerId);stickId=e.pointerId;steer(e);
};
stick.onpointermove=steer;
stick.onpointerup=stick.onpointercancel=stick.onlostpointercapture=e=>{
    if(stickId===e.pointerId)centerStick();
};
for(const name of Object.keys(yard?{}:game.bindings||{})){
    const el=document.createElement("button");el.textContent=name;el.dataset.key="Key"+name;$("buttons").append(el);
}
function releasePad(el,id){
    const active=padFingers.get(el);
    if(!active||active.id!==id)return;
    keys.delete(active.code);el.classList.remove("heldPad");padFingers.delete(el);
}
for(const el of $("buttons").children){
    const code=el.dataset.key;
    el.onpointerdown=e=>{
        if(el.hidden||paused||padFingers.has(el))return;
        el.setPointerCapture(e.pointerId);
        padFingers.set(el,{id:e.pointerId,code,icon:el.dataset.icon,x:e.clientX,y:e.clientY});
        el.classList.add("heldPad");
        keys.add(code);pressed.add(code);
    };
    // Let the firing thumb track a target while the other thumb steers.
    el.onpointermove=e=>{
        const t=padFingers.get(el);
        if(!yard||!t||t.id!==e.pointerId||drag||e.pointerType==="mouse"||paused)return;
        if(!["scope","shoot","hit","throw"].includes(t.icon))return;
        const dx=e.clientX-t.x,dy=e.clientY-t.y;
        t.x=e.clientX;t.y=e.clientY;
        turn(dx*1.8,dy*1.8);
    };
    el.onpointerup=el.onpointercancel=el.onlostpointercapture=e=>releasePad(el,e.pointerId);
}
document.addEventListener("visibilitychange",()=>{
    if(document.hidden)resetInput();
});
function toggle(){
    if(!playing)return;
    paused=!paused;resetInput();
    if(race&&audio)(paused?audio.suspend():audio.resume()).catch(console.warn);
    if(paused){
        if(soloStory)$("switchMap").textContent=stats?.blocks?.voyage?"창의 모드로 이동":"생존 모드로 이동";
        document.exitPointerLock?.();$("menu").showModal();
    }
    else{$("menu").close();if(!yard?.open())grab();}
}
window.onkeydown=e=>{
    if(playing&&yard&&e.ctrlKey&&/^Key[WASDRC]$/.test(e.code))e.preventDefault();
    if(!playing||e.repeat)return;
    if(!paused&&crew?.joined()&&crew.key(e))return;
    if(yard&&!paused&&e.code==="Escape"){
        e.preventDefault();
        if(yard.open())yard.close();
        else toggle();
        return;
    }
    if(race&&e.code.startsWith("Shift")){pressed.add("KeyN");return;}
    if(race&&e.code.startsWith("Arrow"))e.preventDefault();
    if(["F1","Space","F5","F9"].includes(e.code)||(yard&&!paused&&e.code==="Tab"))e.preventDefault();
    if(e.code==="KeyP"){toggle();return}
    if(e.code==="F1"){overlay=!overlay;$("hud").hidden=!overlay;return}
    if(paused)return;
    if(!online&&!yard&&e.code==="KeyR")$("reset").click();
    if(!online&&e.code==="F5")$("save").click();
    if(!online&&e.code==="F9")$("load").click();
    keys.add(e.code);pressed.add(e.code);
};
window.onkeyup=e=>keys.delete(e.code);
window.onblur=()=>{
    resetInput();
    if((race||yard)&&playing&&!paused&&!online)toggle();
};
$("pause").onclick=$("resume").onclick=toggle;
$("menu").oncancel=e=>{e.preventDefault();toggle()};
const saveKey="haeon:"+game.revision;
$("save").onclick=()=>{
    if(online)return;
    const snapshot=run({op:"state"}).snapshot;
    if(yard)yard.save(snapshot);
    else localStorage.setItem(saveKey,JSON.stringify(snapshot));
    if(paused)toggle();
};
async function restart(snapshot){
    if(online)return;
    for(const node of loops.values())node.stop();
    loops.clear();gpu.clear();resetInput();
    run(snapshot?{op:"restore",snapshot}:{op:"reset"});
    restoreRaidBest();
    if(playing&&race)race.begin(run,false,!!snapshot);
    look=[...(snapshot?.look||preset)];
    if(soloStory&&!snapshot&&stats?.blocks?.voyage)changeMode("Story");
    if(paused)toggle();
    await fill();await readyView();
}
$("load").onclick=()=>{
    if(online)return;
    if(yard)return yard.load();
    const state=localStorage.getItem(saveKey);
    if(state)restart(JSON.parse(state));
};
if(yard)yard.setupSaves(saveKey,restart);
$("reset").onclick=async()=>{
    await restart();
    if(race&&playing)pressed.add("KeyE");
};
if(online){
    $("heading").textContent="연결 중  ·  게임 진행 중";
    for(const k of ["save","load","reset"])$(k).hidden=true;
}
function controls(){
    const held=code=>keys.has(code)||pressed.has(code);
    const clamp=x=>Math.max(-1,Math.min(1,x));
    const move=[clamp(axis[0]+Number(keys.has("KeyD"))-Number(keys.has("KeyA"))),
                clamp(axis[1]+Number(keys.has("KeyW"))-Number(keys.has("KeyS")))];
    if(race){
        move[0]=clamp(axis[0]+Number(held("KeyD")||held("ArrowRight"))-Number(held("KeyA")||held("ArrowLeft")));
        move[1]=Number(held("KeyW")||held("ArrowUp"))-Number(held("KeyS")||held("ArrowDown"));
    }
    const drifting=race&&race.controller(move,pressed);
    const buttons=Object.keys(game.bindings||{}).filter(k=>pressed.has("Key"+k));
    const input={move,look,buttons,use:game.gallery||race?pressed.has("KeyE"):held("KeyE"),jump:held("Space")||!!drifting,sprint:keys.has("ShiftLeft")||(yard?stickRun:Math.hypot(...axis)>.92)};
    // At full stick travel, a small sideways thumb drift should not reset
    // the ten-second throttle hold while the autopilot is steering.
    if(yard&&stickRun&&stats?.blocks?.space&&stats.blocks.route>=0&&axis[1]>.76&&
       axis[1]>Math.abs(axis[0])*1.5&&!keys.has("KeyS"))move[1]=1;
    if(yard)yard.read(input);
    pressed.clear();return input;
}
async function unpackGrid(raw){
    const h=new DataView(raw);
    const end=12+h.getUint32(4,true),count=h.getUint16(8,true),flags=h.getUint16(10,true);
    if(h.getUint32(0)!==0x484e5032||end>=raw.byteLength||flags>1||count>512)throw Error("Invalid player block");
    const inflate=bytes=>new Response(new Blob([bytes]).stream().pipeThrough(new DecompressionStream("deflate")));
    const [data,peers]=await Promise.all([inflate(raw.slice(12,end)).json(),
        flags?inflate(raw.slice(end)).arrayBuffer():raw.slice(end)]);
    if(peers.byteLength!==count*51)throw Error("Mismatched player count");
    const v=new DataView(peers);
    data.players={};
    for(let k=0;k<count;k++){
        const o=k*51;
        let id="";
        for(let n=0;n<12;n++)id+=v.getUint8(o+n).toString(16).padStart(2,"0");
        const f=n=>v.getFloat32(o+16+4*n,true);
        data.players[id]={ack:v.getUint32(o+12,true),at:[f(0),f(1),f(2)],look:[f(3),f(4)],
            velocity:[f(5),f(6),f(7)],grounded:!!v.getUint8(o+48),prompt:data.prompts[v.getUint16(o+49,true)]};
    }
    delete data.prompts;
    return data;
}
function connect(){
    const key="haeon.resume."+game.revision;
    let shard=new URLSearchParams(location.search).get("shard");
    const proto=["DecompressionStream" in window?"haeon.grid.v2":"haeon.delta.v1"];
    try {
        let token=sessionStorage.getItem(key);
        if(!token){
            token=Array.from(crypto.getRandomValues(new Uint8Array(32)),n=>n.toString(16).padStart(2,"0")).join("");
            sessionStorage.setItem(key,token);
        }
        proto.push("session."+token);
        shard??=sessionStorage.getItem(key+".shard");
    } catch {}
    const suffix=shard===null?"":"?shard="+encodeURIComponent(shard);
    ws=new WebSocket((location.protocol==="https:"?"wss://":"ws://")+location.host+"/room"+suffix,proto);
    let receiving=Promise.resolve();
    ws.onmessage=e=>{
        receiving=receiving.then(async()=>{
            if(typeof e.data==="string")return apply(JSON.parse(e.data));
            if(ws.protocol!=="haeon.grid.v2")throw Error("Unexpected binary snapshot");
            apply(await unpackGrid(await e.data.arrayBuffer()));
        }).catch(error=>{console.error(error);ws.close()});
    };
    function apply(msg){
        if(msg.id){
            if(msg.revision!==game.revision){ws.close();throw Error("Game revision mismatch")}
            ident=msg.id;period=1000/msg.hz;
            try {sessionStorage.setItem(key+".shard",String(msg.shard))}catch {}
            return;
        }
        if(!msg.players[ident])return;
        if(msg.zone!==undefined && packet?.zone!==msg.zone){
            packet=prev=null;
            try {sessionStorage.setItem(key+".shard",String(msg.zone))}catch {}
        }
        if(msg.base!==undefined){
            if(!packet||packet.world.frame!==msg.base){ws.close();throw Error("Missing previous snapshot")}
            const bodies={...packet.world.bodies};
            for(const id of msg.drop)delete bodies[id];
            for(const [id,changes] of Object.entries(msg.changed))bodies[id]={...bodies[id],...changes};
            msg.world={...packet.world,...msg.world,bodies};
            delete msg.changed;delete msg.drop;delete msg.base;
        }
        if(!packet)look=[...msg.players[ident].look];
        prev=packet;packet=msg;arrival=performance.now();
        $("online").textContent=(msg.zone===undefined?"ONLINE":"WORLD "+(msg.zone+1))+"   •   "+Object.keys(msg.players).length+" / "+online;
        mix(msg.sounds.map(a=>[a.asset,a.db,a.loop]));
    };
    ws.onclose=()=>{$("online").textContent="연결 종료 · 새로 고침으로 재접속";resetInput()};
}
function network(now){
    if(ws.readyState===1&&packet&&now-lastSend>=period-2){
        ws.send(JSON.stringify({...controls(),seq:++seq}));lastSend=now;
    }
    if(!packet)return;
    const t=Math.max(0,Math.min(1,(now-arrival)/period));
    const players={};
    for(const [id,p] of Object.entries(packet.players)){
        const before=prev?.players[id]?.at;
        const at=before&&Math.hypot(...p.at.map((x,j)=>x-before[j]))<5?p.at.map((x,j)=>before[j]+t*(x-before[j])):p.at;
        players[id]={...p,at};
    }
    run({op:"replica",id:ident,packet:{...packet,players,sounds:[]}});
    run({op:"look",look});
}
function loop(now){
    acc+=Math.min(.12,(now-last)/1000);last=now;
    if(crew?.joined())packet=crew.pump(now,look,paused);
    else if(online)network(now);
    else if(!paused&&acc>=1/60){
        const frames=Math.floor(acc*60);acc-=frames/60;
        const input=controls();
        if(race)input.move=input.move.map(v=>Math.round(v*1000)*.001);
        // Recovery is an edge event, even when a slow display batches several ticks.
        let advanced;
        if(race&&input.use&&frames>1){
            run({op:"step",...input,frames:1});
            advanced=run({op:"step",...input,buttons:[],use:false,frames:frames-1});
        }else advanced=run({op:"step",...input,frames});
        if(race)race.record(input,Math.min(frames,advanced-(stats?.frame??0)));
    }else if(paused){acc=0;requestAnimationFrame(loop);return;}
    render();requestAnimationFrame(loop);
}
$("play").onclick=event=>{
    if(playing)return;
    if(yard&&event.pointerType)mouseMode=event.pointerType==="mouse";
    if(race){
        race.begin(run,pressed.has("KeyG"),false);
        if(!pressed.has("KeyG"))pressed.add("KeyE");
    }
    if(soloStory)changeMode(yardStart?"Yard":"Story");
    playing=true;$("intro").hidden=true;$("hud").hidden=false;
    grab();audioStart().catch(console.warn);
    if(online&&!crew?.joined())connect();
    last=performance.now();requestAnimationFrame(loop);
};
if(soloStory)changeMode(innerWidth<innerHeight?"TitlePortrait":"Title");
await readyView();
if(soloStory)$("testStart").disabled=false;
$("play").disabled=false;if(race)race.demo.onclick=()=>{pressed.add("KeyG");$("play").click();};
$("play").textContent=soloStory?"서바이벌":yard?"작업장 입장":race?"레이스 시작":online?"함께 플레이":"플레이";
if(crew&&(location.hash==="#multiplayer"||new URLSearchParams(location.search).has("join")))crew.showDoor();
window.haeon={
    stats:()=>({...stats,glError:gpu.error()}),
    execute:async ops=>{
        if(online||playing)throw Error("Run browser automation on a local, idle single-player export");
        const results=[];
        for(const op of ops){
            if(op.op==="reset"||op.op==="restore"){await restart(op.snapshot);continue}
            if(op.op==="geometry"&&op.wait!==false)results.push(await settle(view()));
            else results.push(run(op));
            await fill();
        }
        await readyView();return results;
    }
};
