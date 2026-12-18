// The C++ block yard owns parts, input semantics, physics and save state.
// This adapter only translates browser input and renders the Korean instruments.
export function blockOverlay($,touch,keys,pressed,grab) {
    const css=document.createElement("link");
    css.rel="stylesheet";css.href="./blocks.css";document.head.append(css);
    document.body.classList.add("yard");
    if(touch)document.body.classList.add("mobile");
    const colors=["#ec6038","#fcb935","#67cdbd","#4286c9","#f0e8d5","#586477","#9559b6"];
    const recipes=["단위 블록","정사각 블록","가로보","바닥판","긴 상판","지지 기둥","하중 추","4륜 차대","구동 엔진","배터리","운전 제어석","연료 발전기","태양광 패널","연료통","헬기 동체","로터 모터","프로펠러","모터보트 선체","분해 도구","전선 도구"];
    const details=["1 × 1","2 × 2","4 × 1","4 × 2","6 × 2","1 × 1","21 kg","4 × 6","적층 가능","100 %","차량 · 항공 · 선박","+8.00 %/s","+0.65 %/s","발전기용","4 × 6","적층 가능","모터 위에 장착","4 × 6","단일 부품 회수","전력 연결"];
    const put=(k,v)=>{const el=$(k);if(el.textContent!==v)el.textContent=v;};
    $("intro").querySelector("header").innerHTML='<svg viewBox="0 0 48 44" width="36" height="34"><path fill="#ffbd32" d="M2 13 24 2l22 11-22 11z"/><path fill="#f97332" d="m2 16 20 10v17L2 32z"/><path fill="#53e1cf" d="M46 16 26 26v17l20-11z"/><ellipse cx="24" cy="11" rx="7" ry="3.7" fill="#fff2cd"/></svg> HAEON BLOCK';
    put("label","PHYSICS SANDBOX");put("title","해온 블럭");
    put("subtitle","직접 조립한 자동차와 헬기, 보트로 시험장을 누벼 보세요.");
    put("instructions",touch?"왼쪽 스틱으로 이동  ·  오른쪽 화면으로 시점 조절  ·  가로 화면 권장":"WASD 이동    ·    마우스 시점    ·    휠 클릭 부품 선택    ·    Esc 도움말");
    put("mode","싱글 플레이");
    $("hud").insertAdjacentHTML("beforeend",`
        <div id="instrument"><strong id="health"></strong><div id="readout"></div></div>
        <div id="status"><b id="danger"></b><div id="wireText"></div><div id="notice"></div></div>
        <div id="power"></div>
        <div id="dock"><div id="action"></div><div id="binding"></div></div>
        <div id="parts" hidden><div><b>부품 작업대</b><button id="dismiss">닫기 ×</button></div><div id="recipes"></div></div>`);
    $("menu").insertAdjacentHTML("beforeend",`<button id="help">도움말</button>
        <div id="guide" hidden>
        <p>WASD 이동 · Shift 달리기 · Space 점프 · M 시험장 이동</p>
        <p>1 망치 · 2 배트 · 휠 클릭 부품 선택 · 좌클릭 배치 / 타격 · 우클릭 수리 · 휠 회전 · C 색상 · B 밑면 결합</p>
        <p>G 조립체 들기 · X 하나만 들기 · 좌클릭 윤곽에 배치 · F 발앞에 놓기 · G 길게 눌렀다 놓아 투척 · 우클릭 취소</p>
        <p>V 전선 모드 · 좌클릭 또는 E로 두 단자 연결 · 우클릭 전선 제거 · I 배터리 추적 · N 다음 배터리 · Y 일조량</p>
        <p>E 탑승 / 시동 / 급유 · E 길게 하차 · Ctrl 밀기 · Space 제동 / 상승 · Shift 하강</p>
        <p>F5 저장 · F9 불러오기 · 저장 데이터는 이 기기의 브라우저에 보관됩니다.</p></div>`);
    $("help").onclick=()=>$("guide").hidden=!$("guide").hidden;
    let s={},wheel=0,hover=-1,closing=false,free=!document.body.requestPointerLock;
    let toast="",until=0;
    function close(i=-1){
        closing=true;hover=i;pressed.add(i<0?"Close":"LMB");grab();
    }
    $("dismiss").onclick=()=>close();
    recipes.forEach((r,i)=>{
        const b=document.createElement("button");
        b.innerHTML="<small>"+String(i+1).padStart(2,"0")+"</small>"+r+"<span>"+details[i]+"</span>";
        b.onclick=()=>close(i);$("recipes").append(b);
    });
    $("parts").oncontextmenu=e=>{e.preventDefault();close();};
    $("world").oncontextmenu=e=>e.preventDefault();
    $("world").onwheel=e=>{
        e.preventDefault();
        if(!$("hud").hidden&&!$("menu").open&&!s.palette)wheel-=Math.sign(e.deltaY);
    };
    // Touch events and keyboard edges share the same button vocabulary.
    const pad=$("buttons");pad.replaceChildren();
    const map={};
    for(const code of ["MMB","Digit1","Digit2","KeyV","KeyX","KeyC","KeyB","KeyZ","KeyF","ControlLeft","KeyM","KeyI","KeyN","KeyY","ShiftLeft","KeyE","KeyG","Space","RMB","LMB"]){
        const el=document.createElement("button");el.dataset.key=code;map[code]=el;pad.append(el);
    }
    function touchKeys(){
        const active=s.driver?{KeyE:"시동",Space:s.aircraft?"상승":"제동",ShiftLeft:s.aircraft?"하강":"",KeyN:s.batteryPages>1?"배터리":""}
            :s.carried?{KeyZ:"회전",KeyF:"놓기",KeyB:"밑면",KeyG:"투척",KeyE:"급유",KeyC:"색상",Digit1:s.building?"":"편집",Space:"점프",RMB:"취소",LMB:"배치"}
            :{MMB:"부품",Digit1:"망치",Digit2:"배트",KeyV:"전선",KeyX:"분리",KeyG:"들기",KeyC:"색상",KeyB:"밑면",KeyZ:"회전",KeyM:"이동",KeyE:"사용",Space:"점프",ControlLeft:s.canPush||s.pushing?"밀기":"",RMB:s.tool==="wire"?"제거":"수리",LMB:s.tool==="bat"?"타격":s.tool==="wire"?"연결":s.dismantle?"분해":"배치"};
        if(s.standingSeat&&!s.carried&&s.tool!=="wire")active.KeyE="재탑승";
        for(const [code,el] of Object.entries(map)){
            el.hidden=!active[code];if(!el.hidden&&el.textContent!==active[code])el.textContent=active[code];
        }
    }
    function read(input){
        input.buttons=[];
        for(const k of pressed)if(k){
            const b=k.replace(/^(Key|Digit)/,"");
            if(/^[1-7BCVZGXFHLYUIMN]$|^(LMB|MMB|RMB|Delete|Close)$/.test(b))input.buttons.push(b);
        }
        input.use=pressed.has("KeyE");input.holdE=keys.has("KeyE");input.holdG=keys.has("KeyG");
        input.push=keys.has("ControlLeft")||keys.has("ControlRight");
        if(s.driver)input.sprint=keys.has("ShiftLeft")||keys.has("ShiftRight");
        input.hover=hover;input.wheel=wheel;hover=-1;wheel=0;
        if(s.palette){input.move=[0,0];input.jump=false;input.use=false;}
    }
    function update(view){
        const before=!!s.palette;s=view.state;
        if(before!==!!s.palette){
            $("parts").hidden=!s.palette;closing=false;
            if(s.palette){keys.clear();document.exitPointerLock?.();}
        }
        if(touch)touchKeys();
        const wire=s.tool==="wire",held=!!s.carried,seat=!!s.driver;
        const pins=s.building?s.pins:held?s.placementPins:s.hammerPins;
        const valid=s.building?s.canFit:held?s.placementValid:s.hammerValid;
        const fit=!(s.building||(held?s.placementPreview:s.hammerPreview))?"배치할 곳 조준":!valid?"배치 불가":pins?(s.placementUnder||s.under?"아래 결합 ":"결합 ")+pins+"핀":"배치 가능";
        $("aim").hidden=seat||s.palette;
        $("aim").style.color=wire?"#ffd162":held||s.hammerPreview?valid?"#71ffe0":"#ff634c":"white";
        put("health",seat?Math.round(s.speed*3.6)+" km/h   ·   "+(s.running?"시동 ON":"시동 OFF"):"체력  "+Math.ceil(s.health)+"  /  100");
        put("readout",seat?(s.aircraft?"로터 "+s.rotorPairs+"  ·  모터 "+s.rotorMotors+"  ·  고도 "+s.altitude.toFixed(1)+" m":s.hulls?"선체 "+s.hulls+"  ·  모터 "+s.marineMotors:"차대 "+s.axles+"  ·  모터 "+s.motors+" / "+s.installedMotors)+"   ·   "+Math.round(s.vehicleMass)+" kg":"블록 "+s.count+"   결합 "+s.links+"   전선 "+s.cables);
        put("danger",s.warning?"분리 위험 "+s.warning+"   ·   망치로 수리":"");
        const source=s.source,port=s.wirePort;
        let prompt=!port?source?"다음 단자를 조준하세요":s.wireAim?"":"첫 번째 단자를 조준하세요":!source?s.target+"  ·  시작 단자 선택":port===source?"같은 단자 선택 시 취소":s.wireLinked?"이미 연결됨":s.wireTooLong?"거리 초과  ·  최대 13 m":s.target+"  ·  연결";
        if(s.wireAim)prompt+=(prompt?"\n":"")+(touch?"제거 버튼":"우클릭")+"  ·  전선 제거";
        put("wireText",wire?prompt:"");
        put("notice",performance.now()<until?toast:view.message||"");
        const energy=s.batteryCount?"배터리 "+s.chargePercent.toFixed(1)+"%  "+(s.netRate>0?"+":"")+s.netRate.toFixed(2)+" /s":s.missingBattery?"배터리 없음":"";
        const cells=s.batteryCount>1?s.batteries.slice((s.batteryPage-1)*4,s.batteryPage*4).map(p=>p.id+"  "+p.charge.toFixed(1)+"%"):[];
        put("power",[energy,...cells,s.generationCapacity?"생산 "+s.chargeRate.toFixed(2)+" / "+s.generationCapacity.toFixed(2):""].filter(Boolean).join("\n"));
        const action=seat?s.aircraft?"헬기":s.hulls?"모터보트":"차량":wire?"전선":held?s.held+" × "+s.carried+"   ·   "+(s.aimThrow?"투척 "+Math.round(s.throwPower*100)+"%   "+s.throwDistance.toFixed(1)+" m":fit):s.dismantle?"분해 도구":s.tool==="bat"?"야구 배트":"망치   /   "+s.part+"   ·   "+fit;
        put("action",s.standingSeat&&!held&&!wire?(s.hoverActive?"고도 유지":"조종대 위")+"  ·  "+(touch?"재탑승":"E 재탑승"):action);
        $("action").style.borderColor=colors[s.paint]||colors[1];
        put("binding",seat?"E 시동   ·   E 길게 하차   ·   "+(s.aircraft?"Space 상승   Shift 하강":"Space 제동"):wire?"좌클릭 / E 연결    우클릭 제거    V 종료":held?"좌클릭 배치    휠 회전    B 밑면    G 길게 투척    F 내려놓기":s.canPush?"Ctrl 밀기   ·   A / D 조향":s.dismantle?"좌클릭 분해   ·   우클릭 취소":s.tool==="bat"?"좌클릭 타격    1 망치":"좌클릭 배치    우클릭 수리    휠 클릭 부품    G 들기    V 전선    E 사용");
    }
    function notify(t){toast=t;until=performance.now()+2100;}
    // Sandboxed domains can allow file downloads while disabling localStorage.
    // Keep the last snapshot for F9 and make the portable file available across tabs.
    let quick="",key,restore,persistent=false;
    const file=document.createElement("input");
    file.type="file";file.accept=".json,application/json";file.hidden=true;
    const openFile=document.createElement("button");
    openFile.textContent="저장 파일 열기";openFile.id="importSave";
    function setupSaves(saveKey,restart){
        key=saveKey;restore=restart;
        try{quick=localStorage.getItem(key)||"";persistent=true;}catch{}
        $("load").after(openFile,file);
        openFile.onclick=()=>file.click();
        if(!persistent){
            put("save","파일 저장");
            put("load","빠른 불러오기");
            $("guide").lastElementChild.textContent="저장하면 JSON 파일이 내려받아집니다. 같은 탭에서는 F9로 복원하고 다시 방문했을 때는 저장 파일 열기를 사용하세요.";
        }
        file.onchange=async()=>{
            const chosen=file.files[0];file.value="";
            if(!chosen)return;
            try{
                if(chosen.size>8*1024*1024)throw Error();
                const doc=JSON.parse(await chosen.text());
                if(doc.game!==key||!Array.isArray(doc.snapshot?.blocks?.parts)||doc.snapshot.blocks.parts.length>256)throw Error();
                await restore(doc.snapshot);
                quick=JSON.stringify(doc.snapshot);
                put("importSave","저장 파일 열기");
                notify("작업장을 불러왔습니다");
            }catch{put("importSave","파일을 확인하고 다시 열기");}
        };
    }
    function save(snapshot){
        quick=JSON.stringify(snapshot);
        if(persistent){
            try{localStorage.setItem(key,quick);notify("이 브라우저에 저장했습니다");return;}
            catch{persistent=false;}
        }
        const data=JSON.stringify({game:key,snapshot});
        const a=document.createElement("a");
        a.href=URL.createObjectURL(new Blob([data],{type:"application/json"}));
        a.download="haeon-block-"+Date.now()+".json";
        document.body.append(a);a.click();a.remove();
        setTimeout(()=>URL.revokeObjectURL(a.href),30000);
        notify("파일 저장  ·  F9로 빠른 불러오기");
    }
    function load(){
        if(quick)return restore(JSON.parse(quick));
        if(!persistent)return file.click();
        notify("저장된 게임이 없습니다");
    }
    return {update,read,open:()=>!!s.palette,closing:()=>closing,close,freeMouse:()=>free=true,get free(){return free;},notify,save,load,setupSaves};
}
