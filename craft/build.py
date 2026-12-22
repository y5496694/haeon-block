"""Turn the patched, pinned solo export into a standalone Narae Domain site."""
from pathlib import Path
from yard import rebuild
import base64
import gzip
import hashlib
import json
import os
import re

ROOT=Path(__file__).resolve().parent
SRC=ROOT/'src'
OUT=Path(os.environ.get('CRAFT_SITE',ROOT/'site'))
OUT.mkdir(exist_ok=True,parents=True)
base=gzip.decompress((SRC/'base.html.gz').read_bytes())
if hashlib.sha256(base).hexdigest()!='ede92816460fb245d8fd08b6d504f55ddc5450d6a043352b21b549b3874201de':
    raise SystemExit('Unexpected base export')
page=base.decode('utf8')


def src(name):
    return (SRC/name).read_text(encoding='utf8')


def change(old,new):
    global page
    if page.count(old)!=1:
        raise SystemExit(f'Expected one match for {old[:72]!r}, got {page.count(old)}')
    page=page.replace(old,new)


def span(a,b,new):
    start=page.index(a)
    change(page[start:page.index(b,start)],new)


# Reuse the original pixel lettering for 해온 and draw 크래프트 on the same grid.
def glyph(x,rectangles):
    return ''.join(f'M{x+l} {y}h{w}v{h}h-{w}z' for l,y,w,h in rectangles)


name=glyph(39,[(1,0,13,2.5),(11,2,3,9),(1,5,11,2.5),(0,13,15,2.5)])
name+=glyph(57,[(0,1,8,2.5),(5.5,3,2.5,5),(0,6,8,2.5),(0,8,2.5,5),(0,12,8,2.5),(9,0,2.5,16),(11,6,3,2.5),(13.5,0,2.5,16)])
name+=glyph(76,[(1,0,13,2.5),(3,2,2.7,7),(9.3,2,2.7,7),(1,8,13,2.5),(0,13,15,2.5)])
name+=glyph(94,[(1,0,13,2.4),(1,2,3,7),(3,4,10,2.4),(1,8,13,2.5),(0,13,15,2.5)])
page=re.sub(r'<path id="titleLast" d="[^"]+"/>', '<path id="titleLast" d="'+name+'"/>',page)
page=page.replace('viewBox="-1 -1 74 19"','viewBox="-1 -1 111 19"').replace('해온 블럭','해온 크래프트')
span('<script>\n// A previously opened School','<style>*','')
span('<script>var Haeon=', '</script>', '<script>'+src('haeon.js')+'\n')
change('sights||$("kitHud").hidden||s.bagOpen||s.driver||s.carried||s.skyRide||s.storyScene||s.questOpen',
       'sights||$("kitHud").hidden||s.bagOpen||s.carried||s.skyRide||s.storyScene||s.questOpen')
change('V 시점 · 1~9 선택','V 시점 전환 (탑승 중 가능) · 1~9 선택')
change('<canvas id="world"', '<style>\n'+src('settings.css')+'\n'+src('gear.css')+'</style>\n'+src('gear.html')+'\n<canvas id="world"')
change('<canvas id="world"', '<style>\n'+src('panels.css')+'</style>\n'+src('garage.html')+'\n<canvas id="world"')
change('let stats;', 'let stats;\n'+src('gear.js')+'\n'+src('garage.js'))
change('    pressed.clear();return input;', '    pressed.clear();return garage.input(shifter.input(input));')
change('    stats={blocks:yard?', '    shifter.sync(s.state);garage.sync(s.state);\n    stats={blocks:yard?')
change('else if(yard&&playing&&!paused&&!yard.open()&&!yard.closing())toggle();','else if(yard&&playing&&!paused&&!yard.open()&&!yard.closing()&&!$("hcGarage").open)toggle();')
change('else if(prompt.includes("복귀"))use("portal","우주선으로 복귀","복귀");', '''else if(prompt.includes("복귀"))use("portal","출발지로 복귀","복귀");
            else if(prompt.includes("새별항"))use("portal","우주 마을로 이동","우주");''')
change('key("Space","jump",s.swim?', 'if(!s.space)key("Space","jump",s.swim?')
change('if(!held&&!wire&&(s.canEnter||s.standingSeat))use("enter",', '''if(s.space&&!held&&!wire&&s.canEnter)use("enter","우주선 제어석에 다시 탑승","재탑승");
            else if(!held&&!wire&&(s.canEnter||s.standingSeat))use("enter",''')
change('if(s.space&&s.dockState===3)key(','''if(s.space&&s.driver&&!s.voyage)key("KeyF","travel","창의 모드 착륙장으로 귀환","extra","귀환");
        if(s.space&&s.dockState===3)key(''')
change('if(!s.jetFlight&&!s.space)key("Exit"', 'if(s.space||!s.jetFlight||!s.voyage)key("Exit"')
change('if(!active.has("MMB"))key("ControlLeft"', 'if(s.canPush||s.pushing||!active.has("MMB"))key("ControlLeft"')
change('key("MMB","cut","가리킨 부품 제거","extra");','if(!s.canPush&&!s.pushing)key("MMB","cut","가리킨 부품 제거","extra");')
change('s.swim?"잠수":s.canPush||s.pushing?"밀기":"길게 앉기","extra"', 's.canPush||s.pushing?"누른 채 이동 · 밀기와 당기기":s.swim?"잠수":"길게 앉기","extra",s.canPush||s.pushing?"밀기":""')
change('put("danger",s.warning?"분리 위험 "+s.warning+"   ·   망치로 수리":"");','put("danger",s.failedCount?"고장 "+s.failedCount+"개 · 망치로 수리":s.warning?"손상 · 과하중 "+s.warning+"개":"");')
change('put("targetInfo",showLine||touch&&s.skyRide?"":touchHint(blocked?s.planIssue:info));', '''if(s.space&&!s.driver&&s.standingBlock&&!held&&!showLine&&!s.palette)
            info=s.canEnter?(touch?"갑판 · 재탑승 버튼으로 복귀":"갑판 · E로 재탑승"):"갑판 · 제어석으로 이동";
        const fault=s.failedPart&&!seat&&!held&&!s.palette;
        put("targetInfo",fault?s.target+" · 고장 1% · "+(touch?"망치로 수리":"망치 우클릭 수리"):s.pushing?"이동 방향으로 밀기 · 뒤로 당기기":showLine||touch&&s.skyRide?"":touchHint(blocked?s.planIssue:info));''')
change('if(document.hidden)resetInput();','if(document.hidden){shifter.cancel();resetInput();}')
change('    loops.clear();gpu.clear();resetInput();','    shifter.cancel();loops.clear();gpu.clear();resetInput();')
change('            use(action?s.route>=0?', '            if(!s.gearManual)use(action?s.route>=0?')
# Keep all 32 inventory actions distinct from the nine quick slots.
change('s.shelf&&i<24','s.shelf&&i<32')
change('bar=action>=30&&action<39','bar=action>=120&&action<129')
change('bar?action-30:action','bar?action-120:action')
change('bar?i+30:i','bar?i+120:i')
change('bagCells=makeCells(24,false)','bagCells=makeCells(32,false)')
change('b.hidden=!!s.voyage&&i>=16;if(!b.hidden)fillCell(b,i,false);','b.hidden=false;fillCell(b,i,false);')
change('const lines=!bar&&!plan&&!s.voyage&&touch&&stackedBag.matches?2:1;', 'const lines=1;')
change('    $("craftBatch").onpointerdown=e=>pick(e,81);','''    $("craftParts").onpointerdown=e=>pick(e,89);
    $("craftBatch").onpointerdown=e=>pick(e,81);''')
change('<button hidden id="craftReady"', '<button hidden id="craftParts" aria-pressed="false">탈것</button><button hidden id="craftReady"')
change('                b.lastElementChild.textContent=s["makeCost"+i];',r'''                const price=s["makeCost"+i]||"";
                b.lastElementChild.textContent=s.vehiclePlans
                    ?price.trim().replace(/([가-힣])(\d+)/g,"$1 $2").replace(/(\d) (?=[가-힣])/g,"$1 · ")
                    :price;''')
change('            scrollRail("kitPlans",s.planRow,s.maxPlanRow,5);','''            $("kitPlans").classList.toggle("vehiclePlans",!!s.vehiclePlans);
            scrollRail("kitPlans",s.planRow,s.maxPlanRow,5);''')
change('            $("craftReady").hidden=$("craftBatch").hidden=!s.batchStation;', '''            $("craftParts").hidden=!s.vehicleBench;
            $("planFoot").classList.toggle("hcParts",!!s.vehicleBench);
            $("craftParts").setAttribute("aria-pressed",String(!!s.vehiclePlans));
            $("craftReady").hidden=$("craftBatch").hidden=!s.batchStation;''')
change('4륜 차대 · 보트 선체 · 헬기 동체를 선택하고 같은 부품의 앞뒤나 양옆을 조준해 확장할 수 있습니다.', '''시승장(J)에서 탈것을 골라 바로 탈 수 있습니다. 하차 후 시동이 꺼진 탈것 가까이에서 Q 또는 밀기 버튼을 누른 채 이동하면 밀거나 당깁니다. 창의 모드 우주에서는 F로 착륙장에 귀환합니다.</p><p>빨간 부품은 고장 상태입니다. 망치를 들고 우클릭 또는 수리 버튼으로 고치세요. 분리는 드라이버로만 가능합니다.</p><p>탈것 · 바닥판에 제어석과 파츠를 결합하세요. 전체 부품 → 탈것·우주에서 고르거나 작업대와 첨단 작업대의 탈것 필터로 제작할 수 있어요.</p>
        <p>제어석·배터리·동력 부품은 전선으로 연결하세요. 주행은 구동 엔진과 구동·조향 바퀴, 항해는 부력 블록과 노 또는 수중 추진기와 방향타가 필요합니다.</p>
        <p>기어봉을 눌러 모드를 선택하세요. PC는 Q를 누른 채 마우스나 방향키로 고른 후 Q를 놓습니다. 중립은 동력을 끕니다. 다시 기어를 넣고 E로 시동을 켜세요.''')
change('<pre id="error"',src('settings.html')+'\n<pre id="error"')
change('<button id="survival"','<button id="hcOpen" hidden type="button">설정</button>\n<button id="survival"')
change("$('play').hidden=show;", "$('hcOpen').hidden=$('play').hidden=show;")
change("$('play').disabled=false;", "$('hcOpen').hidden=$('play').disabled=false;")
change('a.download="haeon-block-', 'a.download="haeon-craft-')
change('const raidKey="haeon:blocks:', 'const raidKey="haeon:craft:')
change('if(current.broken&&!confirm(', 'if(current.broken&&!craftConfirm(')
change('if(!confirm("처음부터','if(!craftConfirm("처음부터')
change('if(saved||confirm(', 'if(saved||craftConfirm(')

# Avoid large base64 strings, four decoded pictures, and parallel audio requests at boot.
start=page.index('{',page.index('window.localGame='))
assets=json.loads(page[start:page.index(';\n',start)])
pack=bytearray()
index={}
for path,b64 in assets.items():
    data=(SRC/'haeon.wasm').read_bytes() if path=='haeon.wasm' else base64.b64decode(b64)
    if path=='game.json':
        data=rebuild(data)
    if path.startswith('assets/story/'):
        (OUT/f'story-{Path(path).stem}.webp').write_bytes(data)
        continue
    if path=='manifest.json':
        continue
    index[path]=[len(pack),len(data)]
    pack.extend(data)
rev=hashlib.sha256(pack).hexdigest()[:12]
(OUT/f'game-{rev}.bin').write_bytes(pack)
(OUT/f'game-{rev}.gz').write_bytes(gzip.compress(pack,compresslevel=9,mtime=0))
span('window.localGame=', '// Shared by the browser', 'window.localGame='+json.dumps(index)+';\nlet gamePack;\n')
span('        const data=atob(window.localGame[path]);','    const opts=start===undefined', '''        const [offset,size]=window.localGame[path];
        if(!gamePack)throw Error("Game data unavailable");
        return gamePack.subarray(offset+(start||0),offset+(start||0)+(len||size));
    }
''')
change('const mod=await loadHaeon();','''async function loadPack(){
    const filename="./game-@REV@";
    if(typeof DecompressionStream==="function"){
        try{
            const res=await fetch(filename+".gz",{credentials:"omit"});
            if(!res.ok)throw Error("Compressed data "+res.status);
            const bytes=new Uint8Array(await new Response(res.body.pipeThrough(new DecompressionStream("gzip"))).arrayBuffer());
            if(bytes.length===@LENGTH@)return bytes;
        }catch(e){console.warn("Trying uncompressed game",e.message);}
    }
    const {raw}=await fetchAsset(filename+".bin",{credentials:"omit"});
    if(raw.length!==@LENGTH@)throw Error("Incomplete game data");
    return raw;
}
gamePack=await loadPack();
$("label").textContent="게임 엔진 준비 중";
const mod=await loadHaeon();'''.replace('@REV@',rev).replace('@LENGTH@',str(len(pack))))
change('if(!info)files.set(key,bytes);','if(!info)files.set(key,bytes.slice());')
change('await prepare(mod,bytes);','await prepare(mod,bytes);\nconst craftRoom=(await bytes("room.json")).slice();\ngamePack=null;')
change('new TextDecoder().decode(await bytes("room.json"))','new TextDecoder().decode(craftRoom)')
span('    const chapter=$("label").textContent;\n    $("label").textContent="항해 일지', '    $("intro").classList.add("space");',
     '''    for(let i=0;i<4;i++)document.documentElement.style.setProperty("--art"+i,"url(./story-"+i+".webp)");
''')

# Rendering, simulation cadence, input and UI. Keep 60 Hz world ticks independent of drawing.
change('function blockLogo(){',src('settings.js')+'\nfunction blockLogo(){')
change('if(!window.AudioContext)return;', 'if(!window.AudioContext||!hc.settings.Sound)return;')
change('    sounds.push(...events);','    if(!hc.settings.Sound||!audio)return;\n    sounds.push(...events);')
change('if(race&&audio)(paused?', 'if(audio&&hc.settings.Sound)(paused?')
change('    paused=!paused;resetInput();', '    shifter.cancel();paused=!paused;resetInput();hc.reset();last=performance.now();acc=0;')
change('window.onkeydown=e=>{','window.onkeydown=e=>{\n    if($("craftSettings").open||$("hcConfirm").open)return;')
change('        drawRaidMap(view.raidMap);','        if(view.mapUpdated!==false)drawRaidMap(view.raidMap);')
change('    const maxPixels=yard&&touch?850000:game.quality==="low"?580000:game.quality==="high"?3000000:1500000;',
       '    const maxPixels=playing?hc.pixels*1000:Math.max(380000,Math.min(hc.pixels*1000,850000));')
change('    playing=true;$("intro").hidden=true;', '    playing=true;resize();hc.reset();$("intro").hidden=true;')
change('    acc+=Math.min(.12,(now-last)/1000);last=now;', '''    if(paused||document.hidden||!hc.due(now)){requestAnimationFrame(loop);return;}
    acc+=Math.max(0,Math.min(.15,(now-last)/1000));last=now;''')
change('    render();requestAnimationFrame(loop);','    render();hc.frame(now,stats?.blocks);requestAnimationFrame(loop);')
change('    gpu.render(s);mix(s.sounds);','    if(!playing||!s.state?.voyage||s.state.chapter>=13)gpu.render(s);mix(s.sounds);')
change('window.haeon={stats:', 'window.haeon={performance:hc.info,stats:')
change('    const s=run({op:"draw",...view()});','''    hc.beforeRender();
    const s=run({op:"draw",...view(),limit:playing?hc.settings.Distance:0,simple:hc.settings.Simple,
        shadows:hc.settings.Shade,map:hc.mapDue(!!stats?.blocks?.mapOpen)});''')

# The proxy permits dialogs in the document, but not window.confirm().
change('<dialog id="craftSettings"', '''<dialog id="hcConfirm"><p></p><button id="hcNo">취소</button><button id="hcYes">확인</button></dialog>
<dialog id="craftSettings"''')
change('const hc=(()=>{','''function craftConfirm(message){
    return new Promise(resolve=>{
        const d=$("hcConfirm");d.querySelector("p").textContent=message;
        d.oncancel=e=>{e.preventDefault();$("hcNo").click();};
        $("hcNo").onclick=()=>{d.close();resolve(false);};
        $("hcYes").onclick=()=>{d.close();resolve(true);};
        d.showModal();
    });
}
const hc=(()=>{''')
change('    $(id).onclick=e=>{\n        if(playing)return;', '    $(id).onclick=async e=>{\n        if(playing)return;')
change("$('returnSolo').onclick=()=>{","$('returnSolo').onclick=async()=>{")
page=page.replace('!craftConfirm(', '!await craftConfirm(').replace('saved||craftConfirm(', 'saved||await craftConfirm(')

change('export async function graphics(',src('graphics.js')+'\nexport async function graphics(')
# Compile just the selected material shader. A user can switch lighting without
# needing a second copy of textures or a world restart.
change('void main(){\n    if(pass==4)', '#ifdef CRAFT_LITE\n'+src('lite.glsl')+'\n#else\nvoid main(){\n    if(pass==4)')
change('density))),1.);\n}\n`;','density))),1.);\n}\n#endif\n`;')
change('const program=gl.createProgram(),w=game.world, T=gl.TEXTURE_2D;','''const w=game.world,T=gl.TEXTURE_2D,programs=new Map();
    let program,climate="",lightKey="";''')
change('    const surface=blockOnly?', '''    async function useLighting(lite){
    if(!programs.has(lite)){
    const program=gl.createProgram();
    let surface=blockOnly?''')
change('    const parallel=gl.getExtension(', '''    if(lite)surface=surface.replace("#version 300 es","#version 300 es\\n#define CRAFT_LITE");
    const parallel=gl.getExtension(''')
change('    gl.useProgram(program);','''    programs.set(lite,program);
    }
    program=programs.get(lite);
    gl.useProgram(program);
    uniforms.clear();lightKey=climate="";
    i("planetCount",4);
    f("exposure",w.exposure??1);
    f("envPower",w.environment?(w.ibl??1):0);
    ["albedo","normals","orm","environmentMap","shadows"].forEach((s,j)=>i(s,j));
    }''')
change('    i("planetCount",4);\n    f("exposure",w.exposure??1);f("envPower",w.environment?(w.ibl??1):0);','    await useLighting(hc.settings.Lite);')
change('    ["albedo","normals","orm","environmentMap","shadows"].forEach((s,j)=>i(s,j));\n    const bind=', '    const bind=')
change('    return {render,clear,error:()=>gl.getError()};', '    return {render,clear,useLighting,error:()=>gl.getError()};')
change('const dim=game.quality==="high"?2048:game.quality==="low"?512:1024;','const dim=512;')
change('    let climate="",lightKey="";','    const simple=simpleMeshes(gl);')
change('        // Shadow, depth and colour passes all read the same matrix stream.', '''        const cfg=hc.settings;
        const casting=cfg.Shade&&w.shadows!==false;
        const limited=playing&&!r.state?.titleScreen&&!r.state?.space&&!r.state?.jetFlight&&blend===0&&r.state?.chapter!==13;
        const reach=limited?cfg.Distance:0;
        if(cfg.Lite)f("craftReach",reach);
        // Shadow, depth and colour passes all read the same matrix stream.''')
change('            const b=cache[mesh];','''            const shape=mesh-r.blockIndex;
            const b=cfg.Simple&&r.blockIndex>=0&&shape>=1&&shape<=3?simple[shape]:cache[mesh];''')
change('        const casting=w.shadows!==false;','')
change('                const m=init.materials[mat],b=cache[id];','                const m=init.materials[mat],b=streams[j].mesh;')
change('if(blockOnly&&denseGround){','if(blockOnly&&denseGround&&!cfg.Lite){')
change('        if(!gl.getShaderParameter(shader,gl.COMPILE_STATUS))', '        if(!parallel&&!gl.getShaderParameter(shader,gl.COMPILE_STATUS))')
change('        gl.attachShader(program,shader);','        gl.attachShader(program,shader);gl.deleteShader(shader);')
change('<canvas id="world"', '<style>'+src('lobby.css')+'</style>\n'+src('lobby.html')+'\n<canvas id="world"')
change('<button id="hcOpen" hidden','<button id="multiplayer" type="button" hidden>멀티 플레이</button>\n<button id="hcOpen" hidden')
change("$('hcOpen').hidden=$('play').hidden=show;", "$('multiplayer').hidden=$('hcOpen').hidden=$('play').hidden=show;")
change("$('hcOpen').hidden=$('play').disabled=false;",src('lobby.js')+'''
$('multiplayer').hidden=$('hcOpen').hidden=$('play').disabled=false;
document.title="해온 크래프트";
let lastPan=0;
function patrolFrame(t){
    if(playing)return;
    if(!document.hidden&&!$('hcLobby').open&&!$('craftSettings').open&&t-lastPan>=(hc.settings.Lite?80:40)){
        lastPan=t;render();
    }
    requestAnimationFrame(patrolFrame);
}
requestAnimationFrame(patrolFrame);''')
change('const s=run({op:"draw",...view(),limit:playing?hc.settings.Distance:0','const s=run({op:"draw",...view(),patrol:playing?0:(performance.now()%76000)*Math.PI/38000,limit:playing?hc.settings.Distance:134')
change('Math.max(380000,Math.min(hc.pixels*1000,850000))','Math.max(258000,Math.min(hc.pixels*1000,850000))')
change('function loop(now){\n    if(paused', '''function loop(now){
    if(online&&paused&&!document.hidden)multiplayer.poll(now,null);
    if(paused''')
change('        if(race&&input.use&&frames>1){','''        if(online){
            run({op:"step",frames:0,look});
            multiplayer.poll(now,input);
        }else if(race&&input.use&&frames>1){''')
change('    function drawRaidMap(shapes){',src('map.js')+'\n    function drawRaidMap(shapes,yaw){')
change('drawRaidMap(view.raidMap);','drawRaidMap(view.raidMap,view.look[1]);')
change('        plot.setTransform(2,0,0,2,274,224);\n        plot.clearRect', '''        const dpi=expanded?Math.max(3,Math.min(6,Math.ceil(mapCanvas.clientWidth*Math.min(2,devicePixelRatio)/274))):1;
        if(mapCanvas.width!==274*dpi){mapCanvas.width=274*dpi;mapCanvas.height=260*dpi}
        plot.setTransform(dpi,0,0,dpi,137*dpi,112*dpi);
        plot.clearRect''')
change('plot.setTransform(2*scale,0,0,2*scale,274+2*panX,224+2*panY);','plot.setTransform(dpi*scale,0,0,dpi*scale,(137+panX)*dpi,(112+panY)*dpi);')
change('plot.setTransform(2,0,0,2,274,224);','plot.setTransform(dpi,0,0,dpi,137*dpi,112*dpi);')
change('plot.font="bold "+r+"px', 'plot.font="bold "+(expanded?Math.max(6.3,r*(z>=112?.66:.78)/(z>=112?1:Math.sqrt(scale))):r*.89)+"px')
change('scale?22:25','scale?20:22')
change('            plot.fill();\n        }\n    }\n    const pinLayer=', '''            plot.fill();
        }
        teammates(expanded,dpi,yaw,shapes);
    }
    const pinLayer=''')
change('if(!mapColors.has(rgb))', '''if(!mapColors.size){
                for(const [key,color] of [[0x102134,'#282c2b'],[0x0c192b,'#202620'],[0x165777,'#326e9b'],[0x1c3845,'#607554'],[0x385365,'#918c7d'],[0x244350,'#73796d'],[0x2b4857,'#535d50'],[0x356b52,'#678854'],[0x54ffdb,'#b9ff91']])mapColors.set(key,color);
            }
            if(!mapColors.has(rgb))''')

raw=page.encode('utf8')
(OUT/'index.html').write_bytes(raw)
print('page',len(raw),'pack',rev,len(pack),'gzip', (OUT/f'game-{rev}.gz').stat().st_size)
