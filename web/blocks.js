// The C++ block yard owns parts, input semantics, physics and save state.
// This adapter only translates browser input and renders the Korean instruments.
export function blockOverlay($,touch,keys,pressed,grab) {
    const css=document.createElement("link");
    css.rel="stylesheet";css.href="./blocks.css";document.head.append(css);
    document.body.classList.add("yard");
    if(touch)document.body.classList.add("mobile");
    const svg=body=>'<svg viewBox="0 0 64 52" fill="none" aria-hidden="true">'+body+'</svg>';
    const hammer=svg('<g transform="rotate(34 32 23)"><path d="M26 12h10v38H26z" fill="#a86c37"/><path d="M27 27h8v21h-8z" fill="#ffbf39"/><path d="M26 47h10v4H26z" fill="#e0f4ff"/><path d="M12 4h34l7 10-12-3-6 8H12z" fill="#c8dfed"/><path d="M14 14h24l-3 6H14z" fill="#7195ad"/><path d="M10 3h8v17h-8z" fill="#f7fdff"/><path d="M23 4h12v10H23z" fill="#ffb831"/></g>');
    const bat=svg('<path d="M8 43 28 23 43 4q6-6 11-1t2 10L36 29 14 48Z" fill="#eeb171"/><path d="M12 47 54 9l3-4q4 4-2 10L16 49Z" fill="#b57242"/><path d="m31 19 9 7 6-5-10-8Z" fill="#ff5944"/><path d="m8 43 6 6 14-13-6-6Z" fill="#d7edf2"/><path d="m18 34 6 6m-10-2 6 6m-14 0 7 7" stroke="#5b81a1" stroke-width="3"/>');
    const partIcon=(i,c)=>{
        const box='<path d="m5 18 28-12 27 12-28 12Z" fill="'+c+'"/><path d="m5 18 27 12 28-12v18L32 48 5 36Z" fill="'+c+'"/><path d="M32 30 5 18v18l27 12Z" fill="#162741" opacity=".25"/><path d="m32 30 28-12v18L32 48Z" fill="#101d32" opacity=".5"/>';
        const studs='<g fill="'+c+'" stroke="#fff6" stroke-width="1.4"><ellipse cx="20" cy="15" rx="6" ry="3"/><ellipse cx="33" cy="9" rx="6" ry="3"/><ellipse cx="33" cy="21" rx="6" ry="3"/><ellipse cx="46" cy="15" rx="6" ry="3"/></g>';
        if(i===19)return svg('<path d="M9 10Q8 49 28 25T56 41" stroke="#54edd4" stroke-width="6"/><circle cx="9" cy="10" r="6" fill="#ffc738"/><circle cx="56" cy="41" r="6" fill="#ffc738"/>');
        if(i===18)return svg('<path d="M10 19h44v12H10z" fill="#b7d6e9"/><path d="m28 6 8 6v34h-8Z" fill="#ffc238"/><path d="m6 22 17 7-17 6m52-13-17 7 17 6" fill="#ff7448"/>');
        if(i===16)return svg('<path d="M32 28 8 10M32 28l25-18M32 28v18" stroke="#ffca48" stroke-width="9"/><circle cx="32" cy="28" r="9" fill="#eef9ff"/>');
        if(i===12)return svg('<path d="M13 9h47L50 41H3Z" stroke="#c9ddef" stroke-width="3" fill="#3177cc"/><path d="M28 9 18 41M44 9 34 41M8 25h46" stroke="#a1d6ef" stroke-width="2"/>');
        if(i===9)return svg(box+'<path d="M38 5 20 30h11l-3 16 17-24H34z" fill="#fff"/>');
        if(i===7||i===17)return svg(box+studs+(i===7?'<g fill="#071423" stroke="#abc4cf" stroke-width="3"><circle cx="14" cy="34" r="8"/><circle cx="45" cy="40" r="8"/></g>':'<path d="m3 27 29 12 29-12-7 11-22 11-22-11z" fill="#fbfbec"/>'));
        if([8,11,15].includes(i))return svg(box+'<circle cx="33" cy="18" r="14" fill="#526b80" stroke="#e5f4fc" stroke-width="4"/><circle cx="33" cy="18" r="6" fill="#ffca49"/>');
        let scale=i===0?".64 .78":i===2?"1 .52":i===3||i===4?"1 .68":i===5||i===13?".58 1":"1 1";
        return svg('<g transform="translate(32 26) scale('+scale+') translate(-32 -26)">'+box+studs+'</g>');
    };
    const colors=["#f84431","#ffb92d","#29d5b2","#4093fe","#ffefd0","#809cb3","#b07eed"];
    // Each glyph has a stable viewBox. Feedback comes from the ring, not a moving target.
    const shapes={
        jump:'<circle cx="13" cy="4" r="2.5" fill="currentColor" stroke="none"/><path d="m4 10 6-2 5 1 4-6M12 9l-2 6-5 5m5-5 6-1 2 5M3 23h8"/>',
        place:'<path d="m3 7 9-5 9 5-9 5-9-5v10l9 5m0-10v10m9-15v5m-6 6h8m-4-4v8"/>',
        wrench:'<path d="M20 9a6 6 0 0 1-7 2L5 20a2.1 2.1 0 0 1-3-3l9-8a6 6 0 0 1 7-7l-4 4 4 4 4-4Z"/>',
        turn:'<path d="M5 6a9 9 0 1 1-1 11M2.5 2.5V9H9"/><path d="M9 12h6v6H9z" transform="rotate(35 12 13)"/>',
        grab:'<path d="M5 12V6a1.5 1.5 0 0 1 3 0v5-8a1.5 1.5 0 0 1 3 0v8-7a1.5 1.5 0 0 1 3 0v7-5a1.5 1.5 0 0 1 3 0v8l2-3q4-2 2 3l-5 7H8q-3-3-3-9Z"/>',
        enter:'<circle cx="12" cy="12" r="9.5"/><circle cx="12" cy="12" r="2.3"/><path d="m3 9 7 2m4 0 7-2m-9 5v7"/>',
        power:'<path d="M12 2v9M7 5a9 9 0 1 0 10 0"/>',
        throw:'<path d="m3 15 3-5m2-3q7-7 13 2m-5 0h5V4"/><circle cx="6" cy="18" r="3"/>',
        down:'<path d="M12 3v13m-6-6 6 6 6-6M3 17v4h18v-4"/>',
        up:'<path d="M12 21V7m-6 6 6-6 6 6M3 3h18"/>',
        stop:'<circle cx="12" cy="12" r="8"/><path d="M12 8v5m0 3v.1M3 5a12 12 0 0 0 0 14M21 5a12 12 0 0 1 0 14"/>',
        wire:'<path d="m5 6 4-4m0 8 4-4M3 7l5 5 4-4-5-5-4 4Zm2 3c-9 13 17 13 13 2"/><circle cx="18" cy="10" r="2.6"/>',
        cut:'<circle cx="6" cy="6" r="3"/><circle cx="6" cy="18" r="3"/><path d="m8 8 13 12M8 16 21 4"/>',
        close:'<path d="m5 5 14 14M5 19 19 5"/>',
        check:'<path d="m4 12 5 5L20 6"/>',
        travel:'<path d="M21 4v6h-6M3 20v-6h6M4 8a9 9 0 0 1 16-1l1 3M3 14l2 4a9 9 0 0 0 15-2"/>',
        full:'<path d="M3 9V3h6m6 0h6v6M3 15v6h6m6 0h6v-6"/>',
        shrink:'<path d="M9 3v6H3m18 0h-6V3M3 15h6v6m6 0v-6h6"/>',
        pause:'<path stroke-width="4" d="M8 5v14m8-14v14"/>',
        paint:'<path d="M15 21A9.5 9.5 0 1 1 22 11c0 6-9 0-7 6q2 3 0 4Z"/><path stroke-width="3" d="M7 12v.1M10 7v.1M16 8v.1"/>',
        hit:'<path d="M13 3 9 8 3 6l3 6-4 4 7 1 1 5 5-6 6 1-3-6 4-5-7 2Z"/>',
        fuel:'<path d="M4 21V4h10v17m-10-8h10M2 21h14m-2-11c7 0 0 9 5 9 3 0 2-6 2-10l-3-4"/>',
        push:'<path d="M5 5 12 12 5 19m7-14 7 7-7 7"/>',
        heart:'<path fill="currentColor" stroke="none" d="M12 22C-10 7 8-3 12 6c5-9 22 1 0 16Z"/>',
        charge:'<rect x="2" y="6" width="18" height="12" rx="2"/><path d="M23 10v4M12 9l-3 3h4l-2 3"/>',
        home:'<path d="M2 11 12 2l10 9M5 9v12h14V9M10 21v-7h4v7"/>',
        hill:'<path d="M2 20 15 4l7 16H2Zm8-10 4 2 4-2"/>',
        road:'<path d="M3 21 8 3m8 0 5 18M12 3v3m0 5v2m0 5v3"/>',
        heli:'<path d="M5 3h14m-7 0v5m-8 0h11a7 7 0 0 1 7 7H10l-6-5-2 1V6m9 10v4m7-4v4M6 20h15"/>',
        boat:'<path d="M3 12 12 8l9 4-3 5M3 12l3 5M7 9V5h10v5m-5-5V2M2 20q3-3 6 0t6 0 7 0"/>'
    };
    const glyph=name=>'<svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2.1" stroke-linecap="round" stroke-linejoin="round" aria-hidden="true">'+shapes[name]+'</svg>';
    function symbol(el,name,label){
        if(el.dataset.icon===name&&el.getAttribute("aria-label")===label)return;
        el.dataset.icon=name;el.innerHTML=glyph(name);el.setAttribute("aria-label",label);el.title=label;
    }
    const factoryPaint=[0,1,2,3,0,4,5,3,0,2,1,4,3,0,1,5,0,3];
    const recipes=["단위 블록","정사각 블록","가로보","바닥판","긴 상판","지지 기둥","하중 추","4륜 차대","구동 엔진","배터리","운전 제어석","연료 발전기","태양광 패널","연료통","헬기 동체","로터 모터","프로펠러","모터보트 선체","분해 도구","전선 도구"];
    const details=["1 × 1","2 × 2","4 × 1","4 × 2","6 × 2","1 × 1","21 kg","4 × 6","적층 가능","100 %","차량 · 항공 · 선박","+8.00 %/s","+0.65 %/s","발전기용","4 × 6","적층 가능","모터 위에 장착","4 × 6","단일 부품 회수","전력 연결"];
    const put=(k,v)=>{const el=$(k);if(el.textContent!==v)el.textContent=v;};
    $("intro").querySelector("header").innerHTML='<svg viewBox="0 0 48 44" width="36" height="34"><path fill="#ffbd32" d="M2 13 24 2l22 11-22 11z"/><path fill="#f97332" d="m2 16 20 10v17L2 32z"/><path fill="#53e1cf" d="M46 16 26 26v17l20-11z"/><ellipse cx="24" cy="11" rx="7" ry="3.7" fill="#fff2cd"/></svg> HAEON BLOCK';
    put("label","PHYSICS SANDBOX");put("title","해온 블럭");
    put("subtitle","직접 조립한 자동차와 헬기, 보트로 시험장을 누벼 보세요.");
    put("instructions",touch?"왼쪽 스틱으로 이동  ·  오른쪽 화면으로 시점 조절  ·  가로 화면 권장":"WASD 이동    ·    마우스 시점    ·    휠 클릭 부품 선택    ·    Esc 도움말");
    put("mode","싱글 플레이");
    $("hud").insertAdjacentHTML("beforeend",`
        <div id="instrument">
            <div class="brand">${partIcon(1,colors[1])} 해온 블럭</div>
            <div class="row"><small>HP</small><b id="health"></b></div><div class="meter"><i id="life"></i></div>
            <div id="readout"></div><div id="footing"></div>
        </div>
        <div id="status"><b id="danger"></b><div id="wireText"></div><div id="notice"></div></div>
        <div id="power">
            <div class="row"><b id="supply"></b><strong id="charge"></strong></div>
            <div class="meter"><i id="energy"></i></div>
            <div class="row"><span id="battery"></span><span id="rate"></span></div>
            <div id="supplyInfo"></div><div id="gen"></div>
            <div id="bank"></div><div id="bankPage"></div>
        </div>
        <div id="targetInfo"></div>
        <button id="relock" hidden>클릭해서 마우스 잠금</button>
        <div id="dock">
            <div id="vehicle"></div><div id="binding"></div>
            <div id="toolbar">
                <div id="hotbar">
                    <button id="hammerSlot" data-slot="1" aria-label="1 망치"><kbd>1</kbd>${hammer}<span id="miniPart"></span><b>망치</b></button>
                    <button id="batSlot" data-slot="2" aria-label="2 야구 배트"><kbd>2</kbd>${bat}<b>야구 배트</b></button>
                    <button id="wireSlot" data-slot="3" aria-label="3 전선">${partIcon(19)}<kbd>3</kbd><b>전선</b></button>
                </div>
                <div id="selected"><div class="row"><b id="action"></b><strong id="angle"></strong></div><span id="fit"></span></div>
            </div>
            <div id="tints"></div><div id="throwBar" class="meter" hidden><i></i></div>
        </div>
        <div id="parts" hidden><div><b>부품 작업대</b><button id="dismiss">닫기 ×</button></div><div id="recipes"></div></div>`);
    $("menu").insertAdjacentHTML("beforeend",`<button id="help">도움말</button>
        <div id="guide" hidden>
        <p>WASD 이동 · Shift 달리기 · Space 점프 · M 시험장 이동</p>
        <p>1 망치 · 2 야구 배트 · 휠 클릭 부품 선택 · 좌클릭 배치 / 타격 · 우클릭 수리 · 휠 회전 · C 색상 · B 밑면 결합</p>
        <p>G 조립체 들기 · X 하나만 들기 · 좌클릭 윤곽에 배치 · F 발앞에 놓기 · G 길게 눌렀다 놓아 투척 · 우클릭 취소</p>
        <p>3 전선 · V 모드 전환 · 좌클릭 또는 E로 두 단자 연결 · 우클릭 전선 제거 · I 배터리 추적 · N 다음 배터리 · Y 일조량</p>
        <p>E 탑승 / 시동 / 급유 · E 길게 하차 · Ctrl 밀기 · Space 제동 / 상승 · Shift 하강</p>
        <p>공중에서 E를 길게 눌러 조종대 위로 내립니다. 이어진 발판을 걸어 다니며 망치로 조립하거나 수리할 수 있습니다. 높은 턱은 Space로 뛰어넘으세요.</p>
        <p>F5 저장 · F9 불러오기 · 저장 데이터는 이 기기의 브라우저에 보관됩니다.</p></div>`);
    $("help").onclick=()=>$("guide").hidden=!$("guide").hidden;
    let s={},wheel=0,hover=-1,closing=false;
    function lockHint(show,unsupported=false){
        $("relock").hidden=!show||s.palette;
        $("relock").disabled=unsupported;
        put("relock",unsupported?"마우스 잠금 미지원 · 드래그로 시점 이동":"클릭해서 마우스 잠금");
    }
    $("relock").onclick=grab;
    for(const b of $("hotbar").children)b.onclick=()=>{
        pressed.add("Digit"+b.dataset.slot);
        if(touch&&b.dataset.slot==="1")pressed.add("MMB");
    };
    colors.forEach((color,i)=>{
        const b=document.createElement("button");b.textContent=i+1;b.style.background=color;
        b.onclick=()=>pressed.add("Digit"+(i+1));$("tints").append(b);
    });
    let toast="",until=0;
    function close(i=-1){
        closing=true;hover=i;pressed.add(i<0?"Close":"LMB");grab();
    }
    $("dismiss").onclick=()=>close();
    recipes.forEach((r,i)=>{
        const b=document.createElement("button");
        b.innerHTML="<small>"+String(i+1).padStart(2,"0")+"</small>"+r+"<span>"+details[i]+"</span>";
        b.insertAdjacentHTML("afterbegin",partIcon(i,colors[factoryPaint[i]??1]));
        b.onclick=()=>touch?chooseRecipe(i):close(i);$("recipes").append(b);
    });
    $("parts").onauxclick=e=>{if(e.button===1){e.preventDefault();close();}};
    $("parts").oncontextmenu=e=>{e.preventDefault();close();};
    $("world").oncontextmenu=e=>e.preventDefault();
    $("world").onwheel=e=>{
        e.preventDefault();
        if(!$("hud").hidden&&!$("menu").open&&!s.palette)wheel-=Math.sign(e.deltaY);
    };
    // The workshop is a single transaction on touch. A swatch and a part
    // can be chosen in either order without placing anything in the world.
    let recipe=-1,swatch=-1,travel=-1;
    const destinations=["조립 작업장","경사 시험장","평지 시험장","헬기장","부두"];
    function chooseRecipe(i){
        recipe=i;
        const color=swatch>=0?swatch:s.part===recipes[i]?s.hammerPaint:factoryPaint[i];
        for(const [k,b] of [...$("recipes").children].entries()){
            b.setAttribute("aria-pressed",String(i===k));
            if(k<18)b.querySelector("svg").outerHTML=partIcon(k,colors[i===k?color:factoryPaint[k]]);
        }
        for(const [k,b] of [...$("swatches").children].entries()){
            b.disabled=i>=18;
            b.setAttribute("aria-pressed",String(!b.disabled&&color===k));
        }
    }
    if(touch){
        $("hud").insertAdjacentHTML("beforeend",`
          <div id="utility"><button id="travel"></button><button id="fullscreen"></button></div>
          <button id="vitals" aria-label="상태와 배터리 상세" aria-expanded="false">
            ${glyph("heart")}<i><em id="hpBar"></em></i><b id="hpNumber"></b>
            ${glyph("charge")}<i><em id="batteryBar"></em></i><b id="energyNumber"></b>
          </button>
          <div id="mapShade" hidden><div id="travelPanel" role="dialog" aria-label="시험장 이동"><header>시험장 이동<button id="cancelTravel"></button></header><div id="destinations"></div></div></div>`);
        const group=$("utility");
        group.append($("pause"));
        symbol($("pause"),"pause","메뉴");
        symbol($("travel"),"travel","시험장 이동");
        symbol($("cancelTravel"),"close","이동 취소");
        symbol($("dismiss"),"close","작업대 닫기");
        $("parts").insertAdjacentHTML("beforeend",'<div id="paintRow"><div id="swatches"></div><button id="applyPart">'+glyph("check")+'적용</button></div>');
        colors.forEach((color,i)=>{
            const b=document.createElement("button");
            b.style.setProperty("--paint",color);
            b.setAttribute("aria-label",["빨강","노랑","민트","파랑","크림","회색","보라"][i]);
            b.innerHTML=glyph("check");
            b.onclick=()=>{swatch=i;chooseRecipe(recipe);};
            $("swatches").append(b);
        });
        $("applyPart").onclick=()=>close(recipe);
        $("guide").insertAdjacentHTML("afterbegin",'<div id="legend"></div>');
        for(const [icon,caption] of [["jump","점프"],["place","배치"],["turn","회전"],["wrench","수리"],["grab","들기"],["throw","길게 눌러 던지기"],["down","내려놓기"],["enter","탑승"],["power","시동 · 길게 하차"],["travel","시험장 이동"],["wire","전선 연결"],["cut","제거 · 분해"]])
            $("legend").insertAdjacentHTML("beforeend","<span>"+glyph(icon)+caption+"</span>");
        $("guide").insertAdjacentHTML("afterbegin","<p>망치를 눌러 부품과 색상을 고르고 적용하세요. 아래에서 결합면을 올려다보면 밑면에 자동으로 맞춰집니다. 상태 막대를 누르면 배터리 상세 정보가 열립니다.</p>");
        function details(show){
            $("hud").classList.toggle("expanded",show);
            $("vitals").setAttribute("aria-expanded",String(show));
        }
        $("vitals").onclick=()=>details(!$("hud").classList.contains("expanded"));
        $("power").onclick=()=>pressed.add("KeyN");
        $("instrument").onclick=()=>pressed.add("KeyI");
        function openTravel(show){
            $("mapShade").hidden=!show;
            if(show){keys.clear();pressed.clear();details(false);}
        }
        $("travel").onclick=()=>openTravel(true);
        $("cancelTravel").onclick=()=>openTravel(false);
        $("mapShade").onclick=e=>{if(e.target===$("mapShade"))openTravel(false);};
        destinations.forEach((name,i)=>{
            const b=document.createElement("button");
            b.innerHTML=glyph(["home","hill","road","heli","boat"][i])+name;
            b.onclick=()=>{travel=i;openTravel(false);};
            $("destinations").append(b);
        });
        const activeFull=()=>!!(document.fullscreenElement||document.webkitFullscreenElement);
        const displayFull=()=>{
            const active=activeFull();
            symbol($("fullscreen"),active?"shrink":"full",active?"전체화면 종료":"전체화면");
            $("fullscreen").setAttribute("aria-pressed",String(active));
        };
        document.addEventListener("fullscreenchange",displayFull);
        document.addEventListener("webkitfullscreenchange",displayFull);
        displayFull();
        $("fullscreen").onclick=async()=>{
            const root=document.documentElement;
            try{
                if(activeFull())await (document.exitFullscreen||document.webkitExitFullscreen).call(document);
                else{
                    const enter=root.requestFullscreen||root.webkitRequestFullscreen;
                    if(!enter){notify("이 브라우저는 전체화면을 지원하지 않습니다");return;}
                    await enter.call(root);
                }
            }catch{notify("브라우저에서 전체화면이 차단됐습니다");}
            displayFull();
        };
    }
    const pad=$("buttons");pad.replaceChildren();
    const map={};
    for(const code of ["Space","KeyE","LMB","RMB","KeyZ","KeyG","KeyF","Digit1","ControlLeft","ShiftLeft"]){
        const el=document.createElement("button");el.dataset.key=code;map[code]=el;pad.append(el);
    }
    function touchKeys(){
        const wire=s.tool==="wire",hammer=s.tool==="hammer"&&!s.dismantle,held=!!s.carried;
        const active=new Set();
        function key(code,icon,title,pos){
            const el=map[code];active.add(code);
            symbol(el,icon,title);
            if(el.dataset.pos!==pos)el.dataset.pos=pos;
        }
        if(s.driver){
            key("KeyE","power","시동 전환 · 길게 하차","main");
            key("Space",s.aircraft?"up":"stop",s.aircraft?"상승":"제동","jump");
            if(s.aircraft)key("ShiftLeft","down","하강","side");
        }else{
            key("Space","jump","점프","jump");
            if(held){
                if(s.aimThrow)key("RMB","close","투척 취소","main");
                else{
                    key("LMB","place","배치","main");
                    key("KeyZ","turn","회전","rotate");
                    key("KeyF","down","내려놓기","side");
                    if(s.building)key("RMB","close","배치 취소","use");
                    else key("Digit1","paint","색상 편집","use");
                    if(s.held==="연료통")key("KeyE","fuel","급유","extra");
                }
                key("KeyG","throw","길게 눌러 던지기","lift");
            }else if(wire){
                key("LMB","wire","전선 연결","main");
                key("RMB","cut","전선 제거 · 선택 취소","side");
            }else{
                if(s.dismantle){
                    key("LMB","cut","한 개 분리","main");
                    key("RMB","close","분해 취소","side");
                }else if(hammer){
                    key("LMB","place","블럭 배치","main");
                    if(s.target)key("RMB","wrench","수리","side");
                    if(s.hammerPreview)key("KeyZ","turn","회전","rotate");
                }else key("LMB","hit","타격","main");
                if(s.target&&!s.dismantle)key("KeyG","grab","조립체 들기","lift");
                if(s.standingSeat||s.canEnter||s.targetRated>0||s.wirePort)
                    key("KeyE","enter",s.standingSeat?"재탑승":"탑승 · 사용","use");
                if(s.canPush||s.pushing)key("ControlLeft","push","밀기","extra");
            }
        }
        for(const [code,el] of Object.entries(map))el.hidden=!active.has(code);
        $("travel").disabled=!!(s.driver||held);
        $("hud").classList.toggle("picking",!!s.palette);
        const level=x=>Math.max(0,Math.min(x,100))+"%";
        put("hpNumber",String(Math.ceil(s.health)));
        put("energyNumber",s.hasCell?Math.ceil(s.chargePercent)+"%":"—");
        $("hpBar").style.width=level(s.health);
        $("batteryBar").style.width=level(s.hasCell?s.chargePercent:0);
        $("vitals").classList.toggle("charging",!!s.charging);
        $("vitals").classList.toggle("critical",!!s.hasCell&&s.chargePercent<12);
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
        if(touch&&s.palette&&recipe<18&&input.buttons.includes("LMB")&&swatch>=0)input.buttons.push("Paint"+swatch);
        if(touch&&!$("mapShade").hidden){
            input.buttons=[];input.jump=input.use=input.push=false;input.move=[0,0];
        }
        if(travel>=0){
            input.buttons=["Travel"];input.hover=travel;travel=-1;
            input.move=[0,0];input.jump=input.use=input.push=false;
        }
        if(s.palette){input.move=[0,0];input.jump=false;input.use=false;}
    }
    function update(view){
        const before=!!s.palette;s=view.state;
        if(before!==!!s.palette){
            $("parts").hidden=!s.palette;closing=false;
            if(touch&&s.palette){
                swatch=-1;
                chooseRecipe(Math.max(0,recipes.indexOf(s.part)));
                $("recipes").scrollTop=0;
            }
            if(s.palette){keys.clear();$("relock").hidden=true;document.exitPointerLock?.();}
        }
        if(touch)touchKeys();
        const wire=s.tool==="wire",held=!!s.carried,seat=!!s.driver;
        const pins=s.building?s.pins:held?s.placementPins:s.hammerPins;
        const valid=s.building?s.canFit:held?s.placementValid:s.hammerValid;
        const fit=!(s.building||(held?s.placementPreview:s.hammerPreview))?"배치할 곳 조준":!valid?"배치 불가":pins?(s.placementUnder||s.under?"아래 결합 ":"결합 ")+pins+"핀":"배치 가능";
        $("aim").hidden=seat||s.palette;
        $("aim").style.color=wire?"#ffd162":held||s.hammerPreview?valid?"#71ffe0":"#ff634c":"white";
        const percent=x=>x>0&&x<.01?"<0.01%":x.toFixed(x>=99.9||s.batteryCount>1?2:1)+"%";
        const power=x=>(x>0?"+":"")+x.toFixed(2);
        const bar=(id,x)=>$(id).style.width=Math.max(0,Math.min(100,x))+"%";
        put("health",String(Math.ceil(s.health)));
        bar("life",s.health);
        $("life").style.background=s.health<=25?"#ff7463":"#53ebd1";
        put("readout","블록 "+s.count+"    결합 "+s.links+"    전선 "+s.cables);
        put("danger",s.warning?"분리 위험 "+s.warning+"   ·   망치로 수리":"");
        const source=s.source,port=s.wirePort;
        let prompt=!port?source?"다음 단자를 조준하세요":s.wireAim?"":"첫 번째 단자를 조준하세요":!source?s.target+"  ·  시작 단자 선택":port===source?"같은 단자 선택 시 취소":s.wireLinked?"이미 연결됨":s.wireTooLong?"거리 초과  ·  최대 13 m":s.target+"  ·  연결";
        if(s.wireAim)prompt+=(prompt?"\n":"")+(touch?"제거 버튼":"우클릭")+"  ·  전선 제거";
        put("wireText",touch?(wire?(s.wireAim?"전선 제거":source?"다음 단자 선택":"첫 단자 선택"):""):wire?prompt:!held&&s.wireAim?"전선  ·  E / Delete 분리":"");
        put("notice",performance.now()<until?toast:view.message||"");
        const cell=s.hasCell, multi=s.batteryCount>1;
        const powerState=!cell?"배터리 없음":!s.batteryLinked?"전선 미연결":s.charging?
            (s.running?"시동 ON · ":"")+(s.netRate>0?"충전 중":"전력 공급 중"):s.chargePercent<=0?"배터리 방전":
            s.running?"시동 ON":s.circuit?"시동 OFF":s.station?"충전 대기":"회로 미연결";
        put("supply",powerState);put("charge",cell?percent(s.chargePercent):"--");
        bar("energy",s.chargePercent);
        $("power").style.setProperty("--level",!cell?"#a7bdcc":s.charging?"#53ebd1":s.chargePercent<12?"#ff7463":"#ffcb43");
        put("battery",!cell?"배터리 장착 후 배선":multi?"전체  "+s.totalCharge.toFixed(1)+" / "+s.totalCapacity:(s.pinned?"고정  ":"배터리  ")+s.batteryId);
        put("rate",cell?power(s.netPercentRate)+" %/s":"");
        put("supplyInfo",!cell?"":(s.charging?s.supply+"  +"+s.chargeRate.toFixed(2)+"   ":"")+(s.running?"소비  "+s.drainRate.toFixed(2):s.pinned?"I  추적 해제":"I  배터리 추적"));
        put("gen",s.generationCapacity>0?"발전 합계   "+s.generation.toFixed(2)+" / "+s.generationCapacity.toFixed(2)+" /s":"");
        const cells=multi?s.batteries.slice((s.batteryPage-1)*4,s.batteryPage*4):[];
        put("bank",cells.map(p=>p.id+"   "+percent(p.charge)+"   "+power(p.netRate)+"/s").join("\n"));
        put("bankPage",s.batteryPages>1?"N  다음 배터리   "+s.batteryPage+" / "+s.batteryPages:"");
        let info="";
        if(!wire&&!seat&&!held&&s.target&&!s.palette&&!s.wireAim){
            info=s.target+"   내구도 "+Math.round(s.wear*100)+"%";
            if(s.load>0)info+="   하중 "+Math.round(s.load*100)+"%";
            if(s.targetRated>0)info+="   생산 "+s.targetOutput.toFixed(2)+" / "+s.targetRated.toFixed(2);
            if(s.fuel>0)info+="   연료 "+s.fuel.toFixed(1);
        }
        if(touch&&info)info=s.target+"  ·  "+Math.ceil(s.wear*100)+"%";
        put("targetInfo",info);
        const hammer=!wire&&!s.dismantle&&s.tool==="hammer";
        const build=s.building||hammer;
        const below=s.below||s.under||s.placementUnder||s.hammerUnder;
        $("dock").hidden=!!s.palette;
        $("toolbar").hidden=seat;
        $("hotbar").hidden=held;
        $("selected").hidden=seat;
        $("hammerSlot").setAttribute("aria-pressed",String(hammer&&!held));
        $("wireSlot").setAttribute("aria-pressed",String(wire&&!held));
        $("batSlot").setAttribute("aria-pressed",String(s.tool==="bat"&&!held));
        const signature=s.hammerPart+"-"+s.hammerPaint;
        if($("miniPart").dataset.part!==signature){
            $("miniPart").dataset.part=signature;
            $("miniPart").innerHTML=partIcon(recipes.indexOf(s.part),colors[s.hammerPaint]);
            $("miniPart").style.borderColor=colors[s.hammerPaint];
        }
        const action=wire?"전선 모드":held?s.held+" × "+s.carried:s.dismantle?"분해 도구":s.tool==="bat"?"야구 배트":s.part;
        put("action",action);
        if(touch)$("selected").hidden=seat||(!held&&!hammer&&!s.dismantle);
        const placement=s.aimThrow?"투척 "+Math.round(s.throwPower*100)+"%   "+s.throwDistance.toFixed(1)+" m":wire?
            (source?"다음 단자 선택":"단자 연결"):s.dismantle?"단일 부품 분리":s.tool==="bat"?"타격 준비":(below?"밑면 · ":"")+fit;
        put("fit",touch&&hammer?(s.hammerPreview?(valid?pins?"+"+pins:"✓":"×"):""):placement);
        $("fit").style.color=(build||held)&&!valid&&!s.aimThrow?"#ffad92":"#6df4db";
        $("selected").style.borderColor=wire?"#63e2d0":colors[s.paint];
        put("angle",(build||held)&&!s.aimThrow?Math.round((s.rotation+360)%360)+"°":"");
        $("tints").hidden=!s.building;
        if(s.building)for(const [index,b] of [...$("tints").children].entries())b.classList.toggle("picked",index===s.paint);
        $("throwBar").hidden=!s.aimThrow;
        if(s.aimThrow)$("throwBar").firstElementChild.style.width=(s.throwPower*100)+"%";
        $("vehicle").hidden=!seat;
        if(seat){
            const heavy=(s.aircraft&&s.liftCapacity&&s.vehicleMass>=s.liftCapacity)||(s.hulls&&s.vehicleMass>s.buoyancy);
            const spec=s.aircraft?"모터 "+s.rotorMotors+" / "+s.installedRotorMotors+"   회전날 "+s.rotorPairs+"   양력 "+s.liftCapacity:
                s.hulls?"선체 "+s.hulls+"   추진 모터 "+s.marineMotors+"   흘수 "+s.draft.toFixed(2)+" m":
                "차대 "+s.axles+"   모터 "+s.motors+" / "+s.installedMotors+"   경사 "+Math.round(s.roadGrade*100)+"%   제동 "+Math.round(s.brakePressure*100)+"%";
            const mode=s.aircraft?"고도 "+s.altitude.toFixed(1)+" m   "+Math.round(s.rpm)+" RPM":s.hulls?s.afloat?"항해":"육상": "접지 "+s.groundedWheels+" / "+s.axles*4+"   최고 "+Math.round(s.topSpeed*3.6)+" km/h";
            put("vehicle",touch&&!$("hud").classList.contains("expanded")?
                Math.round(s.speed*3.6)+" km/h   "+(s.aircraft?Math.round(s.altitude)+" m   ":"")+(s.running?"ON":"OFF")+(heavy?"  과적":""):
                "총질량 "+Math.round(s.vehicleMass)+"    "+spec+(heavy?"   과적":"")+"\n"+Math.round(s.speed*3.6)+" km/h    "+mode+"    "+(s.running?"시동 ON":"시동 OFF"));
        }
        const hint=seat?"W S 전후진    A D 조향    E 시동    E 길게 하차    "+(s.aircraft?"Space 상승   Shift 하강":s.hulls?"":"Space 제동"):
            wire?"좌클릭 / E 연결    우클릭 제거    V 종료":s.aimThrow?"G 놓기  던지기    우클릭 취소":
            s.building?"휠 회전    B 밑면    1~7 색상    좌클릭 / F 배치    우클릭 취소":
            held?"좌클릭 배치    휠 회전    B 밑면    1 색상    G 길게 투척    F 내려놓기":
            s.canPush?"Ctrl 밀기   ·   A / D 조향":s.dismantle?"좌클릭 분해   ·   우클릭 취소":
            s.tool==="bat"?"좌클릭 타격    1 망치    G 들기    V 전선":"좌클릭 배치    우클릭 수리    휠 클릭 부품    휠 회전    C 색상    B 밑면    V 전선";
        put("binding",(s.standingSeat&&!wire&&!held?"E 재탑승    ":"")+hint);
        put("footing",!s.standingBlock||seat?"":(s.hoverActive?"고도 유지  ·  ":"")+(s.standingSeat?"조종대 위":"블럭 위 작업 중"));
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
    return {update,read,open:()=>!!s.palette||(touch&&!$("mapShade").hidden),closing:()=>closing,
        close:()=>{if(touch&&!$("mapShade").hidden)$("mapShade").hidden=true;else close();},lockHint,notify,save,load,setupSaves};
}
