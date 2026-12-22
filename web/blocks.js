// The C++ block yard owns parts, input semantics, physics and save state.
// This adapter only translates browser input and renders the Korean instruments.
export function blockOverlay($,touch,keys,pressed,grab) {
    const css=document.createElement("link");
    css.rel="stylesheet";css.href="./blocks.css";if(!window.localGame)document.head.append(css);
    document.body.classList.add("yard");
    if(touch)document.body.classList.add("mobile");
    const svg=body=>'<svg viewBox="0 0 64 52" fill="none" aria-hidden="true">'+body+'</svg>';
    const hammer=svg('<g transform="rotate(34 32 23)"><path d="M26 12h10v38H26z" fill="#a86c37"/><path d="M27 27h8v21h-8z" fill="#ffbf39"/><path d="M26 47h10v4H26z" fill="#e0f4ff"/><path d="M12 4h34l7 10-12-3-6 8H12z" fill="#c8dfed"/><path d="M14 14h24l-3 6H14z" fill="#7195ad"/><path d="M10 3h8v17h-8z" fill="#f7fdff"/><path d="M23 4h12v10H23z" fill="#ffb831"/></g>');
    const joinIcon=svg('<path fill="#293e54" d="M15 20h15v25H15z"/><path fill="#ff973b" d="M6 6h31v18H6zM9 38h26v10H9z"/><path fill="#7794aa" d="M37 9h9v12h-9z"/><path fill="#e2f6ff" d="M46 12h16v6H46z"/><path fill="#69f8dc" d="M8 9h6v12H8z"/>');
    const bat=svg('<path d="M8 43 28 23 43 4q6-6 11-1t2 10L36 29 14 48Z" fill="#eeb171"/><path d="M12 47 54 9l3-4q4 4-2 10L16 49Z" fill="#b57242"/><path d="m31 19 9 7 6-5-10-8Z" fill="#ff5944"/><path d="m8 43 6 6 14-13-6-6Z" fill="#d7edf2"/><path d="m18 34 6 6m-10-2 6 6m-14 0 7 7" stroke="#5b81a1" stroke-width="3"/>');
    const gunIcon=i=>svg('<path fill="#93acbf" d="M17 24h9v20h-9zM30 25h8v14h-8z"/>'+
        (i===3?'':'<path fill="#93acbf" d="M3 17h17v10H8v6H3zM40 18h21v6H40zM22 7h15v7H22z"/>')+
        '<path d="M14 14h32v15H14z" fill="'+["#ffbe28","#ff6555","#51e6c5","#f1ffff","#61c5ff"][i]+'"/>'+
        (i===4?'<path fill="#61c5ff" d="M16 5h25v7H16zM59 17h5v9h-5z"/>':'')+
        (i===2?'<path fill="#51e6c5" d="M45 10h14v23H45z"/>':'')+
        '<path d="M18 18h12v5H18z" fill="#192839"/>');
    const partIcon=(i,c)=>{
        const box='<path d="m5 18 28-12 27 12-28 12Z" fill="'+c+'"/><path d="m5 18 27 12 28-12v18L32 48 5 36Z" fill="'+c+'"/><path d="M32 30 5 18v18l27 12Z" fill="#162741" opacity=".25"/><path d="m32 30 28-12v18L32 48Z" fill="#101d32" opacity=".5"/>';
        const studs='<g fill="'+c+'" stroke="#fff6" stroke-width="1.4"><ellipse cx="20" cy="15" rx="6" ry="3"/><ellipse cx="33" cy="9" rx="6" ry="3"/><ellipse cx="33" cy="21" rx="6" ry="3"/><ellipse cx="46" cy="15" rx="6" ry="3"/></g>';
        if(i===18)return svg('<path fill="'+c+'" d="M9 36h36v10H9zM7 9h29v14H7z"/><path fill="#7c9ab5" d="M18 22h15v14H18z"/><path d="M36 15h22" stroke="#effaff" stroke-width="8"/><path d="M56 8v14" stroke="#ffa238" stroke-width="5"/><path fill="#0e2438" d="M12 13h11v15H12z"/>');
        if(i>=19&&i<floorStart){
            const {w,h,d}=walls[i-19],x=12+2*w,y=6+1.85*h;
            return svg('<g transform="translate(32 25)"><rect x="'+(-x)+'" y="'+(-y)+'" width="'+(2*x)+'" height="'+(2*y)+'" fill="'+c+'"/><path d="M-'+x+' 0H'+x+'M0 0V-'+y+'M-'+x/2+' 0V'+y+'M'+x/2+' 0V'+y+'" stroke="#0d253bbb" stroke-width="2"/><path d="M-'+x+' -'+y+'l5 -'+(2*d)+'h'+(2*x)+'l-5 '+(2*d)+'z" fill="#e2f5ff"/></g>');
        }
        if(i===doorIndex+2)return svg('<rect x="11" y="6" width="42" height="40" rx="5" fill="#122639" stroke="#809fbc" stroke-width="4"/><path fill="'+c+'" d="M6 2h52v9H6zM6 40h52v9H6z"/><g fill="none" stroke="#44f7eb" stroke-width="2.8"><ellipse cx="32" cy="25" rx="18" ry="7" transform="rotate(35 32 25)"/><ellipse cx="32" cy="25" rx="18" ry="7" transform="rotate(-35 32 25)"/></g><circle cx="32" cy="25" r="6" fill="#edffff"/>');
        if(i===doorIndex+3)return svg('<path d="M26 7V3h12v4" fill="none" stroke="#abb8cf" stroke-width="4"/><rect x="15" y="7" width="34" height="42" rx="5" fill="'+c+'"/><path d="M14 11h36M14 45h36" stroke="#cbdbeb" stroke-width="5"/><rect x="21" y="16" width="22" height="23" rx="3" fill="#b8fa53"/><g fill="#182835"><path d="M28 19h8l-2 6h-4zm-2 16-4-7h7l2 3zm12 0 4-7h-7l-2 3z"/><circle cx="32" cy="28" r="2"/></g>');
        if(i===doorIndex||i===doorIndex+1)return svg('<rect x="10" y="2" width="44" height="48" rx="2" fill="'+c+'"/><path fill="#112c43" d="M15 7h34v38H15z"/><path stroke="#bde2ec" stroke-width="3" d="M32 7v38'+(i===doorIndex?'':'M15 26h34')+'"/>'+(i===doorIndex?'<path fill="#ffca4e" d="M36 24h5v10h-5z"/>':''));
        if(i>=floorStart&&i<doorIndex){
            const {w,d,h}=floors[i-floorStart],x=6+2.66*w,y=3+1.55*d,lip=4*h;
            let p='<rect x="'+(-x)+'" y="'+(-y)+'" width="'+(2*x)+'" height="'+(2*y+lip)+'" rx="2" fill="#1b3041"/>'+
                  '<rect x="'+(-x)+'" y="'+(-y)+'" width="'+(2*x)+'" height="'+(2*y)+'" rx="2" fill="'+c+'"/>'+
                  '<path d="M-'+x+' '+(y+lip)+'H'+x+'" stroke="#72f7df" stroke-width="2"/>';
            const cols=Math.min(4,w),rows=Math.min(3,d);
            for(let j=0;j<cols;j++)for(let k=0;k<rows;k++)
                p+='<ellipse cx="'+(x*((2*j+1)/cols-1))+'" cy="'+(y*((2*k+1)/rows-1))+'" rx="2.6" ry="1.8" fill="#edffff"/>';
            return svg('<g transform="translate(32 21)">'+p+'</g>');
        }
        if(i===factoryPaint.length+1)return svg('<path d="M9 10Q8 49 28 25T56 41" stroke="#54edd4" stroke-width="6"/><circle cx="9" cy="10" r="6" fill="#ffc738"/><circle cx="56" cy="41" r="6" fill="#ffc738"/>');
        if(i===factoryPaint.length)return svg('<path d="M10 19h44v12H10z" fill="#b7d6e9"/><path d="m28 6 8 6v34h-8Z" fill="#ffc238"/><path d="m6 22 17 7-17 6m52-13-17 7 17 6" fill="#ff7448"/>');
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
        castle:'<path d="M3 21V5h4v4h3V5h4v4h3V5h4v16h-7v-6h-4v6Z"/>',
        scope:'<circle cx="12" cy="12" r="8"/><path d="M12 1v7m0 8v7M1 12h7m8 0h7"/>',
        shoot:'<path d="M3 8h18v6H9v6H5v-6H3zM12 5h5"/>',
        jump:'<circle cx="13" cy="4" r="2.5" fill="currentColor" stroke="none"/><path d="m4 10 6-2 5 1 4-6M12 9l-2 6-5 5m5-5 6-1 2 5M3 23h8"/>',
        place:'<path d="m3 7 9-5 9 5-9 5-9-5v10l9 5m0-10v10m9-15v5m-6 6h8m-4-4v8"/>',
        wrench:'<path d="M20 9a6 6 0 0 1-7 2L5 20a2.1 2.1 0 0 1-3-3l9-8a6 6 0 0 1 7-7l-4 4 4 4 4-4Z"/>',
        turn:'<path d="M5 6a9 9 0 1 1-1 11M2.5 2.5V9H9"/><path d="M9 12h6v6H9z" transform="rotate(35 12 13)"/>',
        grab:'<path d="M5 12V6a1.5 1.5 0 0 1 3 0v5-8a1.5 1.5 0 0 1 3 0v8-7a1.5 1.5 0 0 1 3 0v7-5a1.5 1.5 0 0 1 3 0v8l2-3q4-2 2 3l-5 7H8q-3-3-3-9Z"/>',
        next:'<path d="M4 12h15M12 5l7 7-7 7"/>',
        shop:'<path d="M4 10v11h16V10M2 9l3-6h14l3 6M2 9q1 6 5 1 2 5 5 0 3 5 5 0 4 5 5-1M9 21v-6h6v6"/>',
        talk:'<path d="M5 18a3 3 0 0 1-3-3V6a3 3 0 0 1 3-3h14a3 3 0 0 1 3 3v9a3 3 0 0 1-3 3h-7l-6 4v-4Z"/><path stroke-width="3" d="M7 11v.1m5-.1v.1m5-.1v.1"/>',
        seat:'<path d="M6 3h3v9h9a2 2 0 0 1 2 2v3H7a3 3 0 0 1-3-3V5q0-2 2-2Zm2 14v4m9-4v4"/>',
        exit:'<path d="M10 21H4V3h6m6 4 5 5-5 5M9 12h12"/>',
        door:'<path d="M4 21V3h15v18M2 21h20M9 3v18m5-9h1"/>',
        portal:'<ellipse cx="12" cy="19" rx="10" ry="3"/><path d="M12 16V2m-5 5 5-5 5 5M4 9v4m16-4v4"/>',
        ticket:'<path d="M2 5h20v5a2 2 0 0 0 0 4v5H2v-5a2 2 0 0 0 0-4ZM16 5v2m0 4v2m0 4v2M6 12l2 2 4-4"/>',
        hijack:'<path d="M12 2 1.7 21h20.6L12 2Zm0 7v5m0 3v.1"/>',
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
        sprout:'<path d="M3 21h18M12 21v-8C6 13 3 10 3 5c5 0 9 3 9 8Zm0 3c0-7 3-12 10-12 0 6-3 10-10 10"/>',
        reap:'<path d="M3 17Q14 20 19 4C24 16 13 22 3 17Zm8 2-4 3M5 12V4m-3 1 3 3 3-3m-6 4 3 3 3-3"/>',
        hit:'<path d="M13 3 9 8 3 6l3 6-4 4 7 1 1 5 5-6 6 1-3-6 4-5-7 2Z"/>',
        cargo:'<path d="M2 8l10-5 10 5v10l-10 4-10-4ZM2 8l10 4 10-4M12 12v10M7 6l10 4v4"/>',
        fuel:'<path d="M4 21V4h10v17m-10-8h10M2 21h14m-2-11c7 0 0 9 5 9 3 0 2-6 2-10l-3-4"/>',
        push:'<path d="M5 5 12 12 5 19m7-14 7 7-7 7"/>',
        camera:'<path d="M3 7h4l2-3h6l2 3h4a1 1 0 0 1 1 1v11H2V8a1 1 0 0 1 1-1Z"/><circle cx="12" cy="13" r="3.6"/>',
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
    const walls=[];
    for(const d of [1,2])for(const w of [2,4,8])for(const h of [2,4,8])walls.push({d,w,h});
    const floors=[],floorStart=19+walls.length;
    for(const h of [1,2])for(const w of [1,2,4,8])for(const d of [2,4,8])if(w<=d)floors.push({w,d,h});
    const doorIndex=floorStart+floors.length;
    const factoryPaint=[0,1,2,3,0,4,5,3,0,2,1,4,3,0,1,5,0,3,1,...walls.map(()=>4),...floors.map(()=>5),3,2,6,2];
    const recipes=["단위 블록","정사각 블록","가로보","바닥판","긴 상판","지지 기둥","하중 추","4륜 차대","구동 엔진","배터리","운전 제어석","연료 발전기","태양광 패널","연료통","헬기 동체","로터 모터","프로펠러","모터보트 선체","블록 머신건",...walls.map(({d,w,h})=>"벽 "+w+"×"+d+"×"+h),...floors.map(({w,d,h})=>"바닥 "+w+"×"+d+"×"+h),"블록 문","블록 창문","핵융합 발전기","우라늄통","분해 도구","전선 도구"];
    const details=["1 × 1","2 × 2","4 × 1","4 × 2","6 × 2","1 × 1","21 kg","4 × 6","적층 가능","100 %","차량 · 항공 · 선박","+8.00 %/s","+0.65 %/s","급유 · 충격 폭발","4 × 6","적층 가능","모터 위에 장착","4 × 6","제어석 · 전원",...walls.map(({d})=>"두께 "+d+"칸"),...floors.map(({h})=>"두께 "+h+"단"),"E로 여닫기","E로 여닫기","+160 %/s","핵융합 전용","단일 부품 회수","전력 연결"];
    const put=(k,v)=>{const el=$(k);if(el.textContent!==v)el.textContent=v;};
    $("intro").querySelector("header").innerHTML='<svg viewBox="0 0 48 44" width="36" height="34"><path fill="#ffbd32" d="M2 13 24 2l22 11-22 11z"/><path fill="#f97332" d="m2 16 20 10v17L2 32z"/><path fill="#53e1cf" d="M46 16 26 26v17l20-11z"/><ellipse cx="24" cy="11" rx="7" ry="3.7" fill="#fff2cd"/></svg> HAEON BLOCK';
    document.title="해온 블럭 · 2046";
    put("label","2046    /    마지막 항해");put("title","해온 블럭");
    put("subtitle","귀환을 앞둔 항해사. 목에 걸린 건 아들이 건넨 작은 빨간 블록 하나.");
    put("instructions",touch?"왼쪽 스틱으로 이동  ·  오른쪽 화면으로 시점 조절  ·  가로 화면 권장":"WASD 이동    ·    마우스 시점    ·    Tab 인벤토리    ·    Esc 설정");
    put("mode","싱글 플레이");
    $("hud").insertAdjacentHTML("beforeend",`
        <div id="scopeLens" hidden></div>
        <div id="reloadMeter" hidden><span id="reloadTime"></span><div><i></i></div></div>
        <div id="armorImpact" hidden></div>
        <svg id="hitMarker" aria-hidden="true" viewBox="-50 -50 100 100" fill="none" stroke-linecap="round">
            <path stroke="#23141c"/><path/><path stroke="#0d141b"/><path stroke="#fff"/>
        </svg>
        <aside id="raidInfo">
        <div id="raidHud" hidden>
          <svg viewBox="0 0 80 80" aria-hidden="true"><path fill="#ffca39" d="M40 1 51 25 79 29 59 48 64 76 40 62 16 76 21 48 1 29 29 25Z"/>
          <rect x="25" y="32" width="30" height="22" rx="2" fill="#0e1b2b"/><path fill="#ff5040" d="M24 28h32v8H24Z"/>
          <path fill="white" d="M29 39h8v5h-8zm14 0h8v5h-8z"/><path fill="#ffca39" d="M36 48h8v2h-8z"/></svg>
          <div><b id="raidLevel"></b> 병정 레이드<strong id="raidStatus"></strong><strong id="raidKills"></strong></div>
        </div>
        <div id="raidPrompt" hidden></div>
        <div id="raidBest" hidden></div>
        </aside>
        <canvas id="raidMap" width="548" height="520" hidden aria-label="미니맵"></canvas>
        <div id="chartTools" role="group" aria-label="지도 보기" hidden>
          <button id="chartMinus" aria-label="지도 축소" disabled>−</button>
          <button id="chartReset" aria-label="내 위치 중심으로 지도 초기화">1×</button>
          <button id="chartPlus" aria-label="지도 확대">+</button>
          <button id="chartClose" aria-label="지도 닫기">닫기</button>
          <span id="chartHelp"></span>
        </div>
        <div id="guardCall" hidden></div>
        <div id="trailPin" hidden></div>
        <svg id="raidPins" aria-hidden="true" preserveAspectRatio="none"></svg>
        <div id="raidResult" hidden aria-live="polite">
          <header><svg viewBox="0 0 36 30"><path fill="#091525" d="M3 4h30v25H3z"/><path fill="#ff5344" d="M1 2h34v8H1z"/><path fill="#ffc438" d="M7 15h7v5H7zm15 0h7v5h-7z"/></svg>병정 레이드 종료<b id="raidNew" hidden>신기록</b></header>
          <div><span>도달 단계<strong id="raidReached"></strong></span><span>병정 처치<strong id="raidTotal"></strong></span></div>
          <footer>최고 기록<b id="raidPersonal"></b></footer><i id="raidTimer"></i>
        </div>
        <div id="status"><b id="danger"></b><div id="wireText"></div><div id="notice"></div></div>
        <div id="targetInfo"></div>
        <section id="linePanel" hidden>
          <div><b id="lineTitle"></b><strong id="lineDetail"></strong></div>
          <div><span id="lineHelp"></span><small id="lineKeys"></small></div>
          <i id="lineTrack"><em></em></i>
        </section>
        <button id="relock" hidden>클릭해서 마우스 잠금</button>
        <div id="parts" hidden><div><b>부품 작업대</b><button id="fullShelf">전체 부품　›</button><button id="dismiss">닫기 ×</button></div><div id="recipes"></div><div id="armory" hidden></div></div>`);
    $("menu").insertAdjacentHTML("beforeend",`<button id="help">도움말</button>
        <div id="guide" hidden>
        <p>맨손 · 블록　좌클릭 길게 채집 · 우클릭 놓기 · Z 회전 · Tab 인벤토리 · V 시점 · 1~9 선택 · K 도입부 건너뛰기</p>
        <p>WASD 이동 · Shift 달리기 · Space 점프 · M 지도 · L 시험장 이동</p>
        <p>나뭇잎 3개를 캐면 사과 1개를 얻습니다. 사과를 들고 우클릭하면 포만감이 25만큼 찹니다. 원목 1개를 판자 4개로 쪼개고 수작업 네 칸에 판자를 채워 작업대를 만드세요.</p>
        <p>창의 모드 기본 슬롯　1 망치 · 2 결합 공구 · 3 배트 · 휠 클릭 부품 제거 / 빈 곳에서 목록 · 좌클릭 배치 / 타격 · 우클릭 수리 · 휠 회전 · C 색상 · B 밑면 결합</p>
        <p>2번 결합 공구로 기준 부품과 붙일 부품을 차례로 좌클릭하세요. 마지막 부품에서 계속 연결할 수 있습니다. 우클릭으로 분리합니다. 적재한 차체를 겨누면 부품을 유지한 채 분리하고, 빈 곳을 겨누면 선택을 취소합니다.</p>
        <p>망치나 손에 든 부품은 T로 끈적이를 켜고 옆면에 붙일 수 있습니다. 문과 창문은 E로 여닫습니다.</p>
        <p>우라늄통을 5m 이내에 놓고 핵융합 발전기를 보며 E를 누르세요. 4번 전선으로 배터리에 연결하면 초당 최대 160을 생산합니다.</p>
        <p>블록 머신건과 제어석을 같은 구조물에 붙이고 전선으로 배터리에 연결하세요. 탑승 후 E로 전원을 켜고 우클릭을 누른 채 좌클릭하면 연사합니다.</p>
        <p>바닥 블록은 작업대에서 두께와 가로 × 세로를 선택하세요. 가장자리를 조준하면 옆으로 이어지고 가운데를 조준하면 위에 쌓입니다.</p>
        <p>벽 블록은 양끝을 겨누면 옆으로 이어지고 중앙을 겨누면 위에 쌓입니다. 연료통은 좌클릭으로 설치하세요. 던지거나 F로 떨어뜨리면 충격으로 폭발합니다.</p>
        <p>4륜 차대 · 보트 선체 · 헬기 동체를 선택하고 같은 부품의 앞뒤나 양옆을 조준해 확장할 수 있습니다.</p>
        <p>G 조립체 들기 · X 하나만 들기 · 좌클릭 윤곽에 배치 · F 발앞에 놓기 · G 길게 눌렀다 놓아 투척 · 우클릭 취소</p>
        <p>황금별 블록 근처 E 레이드 시작 / 종료 · 창의 K 북문 성채 · 생존 K 퀘스트 · Alt 누른 채 책 클릭 · 5 블록 건 · 휠 클릭 총기 선택 · 좌클릭 연사 · 우클릭 조준 · Shift 달리기 + C 슬라이딩 · Ctrl 앉기 · R 재장전</p>
        <p>전선 · 좌클릭 또는 E로 두 단자 연결 · 우클릭 전선 제거 · Y 일조량</p>
        <p>E 탑승 / 시동 / 급유 · E 길게 하차 · Ctrl 밀기 · Space 제동 / 상승 · Shift 하강</p>
        <p>공중에서 E를 길게 눌러 조종대 위로 내립니다. 이어진 발판을 걸어 다니며 망치로 조립하거나 수리할 수 있습니다. 높은 턱은 Space로 뛰어넘으세요.</p>
        <p>F5 저장 · F9 불러오기 · 저장 데이터는 이 기기의 브라우저에 보관됩니다.</p></div>`);
    $("help").onclick=()=>$("guide").hidden=!$("guide").hidden;
    let s={},wheel=0,hover=-1,closing=false,bagStamp=-1;
    function lockHint(show,unsupported=false){
        $("relock").hidden=!show||s.palette||s.bagOpen||s.questOpen||bookCursor;
        $("relock").disabled=unsupported;
        put("relock",unsupported?"마우스 잠금 미지원 · 드래그로 시점 이동":"클릭해서 마우스 잠금");
    }
    $("relock").onclick=grab;
    let toast="",until=0;
    function close(i=-1){
        closing=true;hover=i;pressed.add(i<0?"Close":"LMB");grab();
    }
    $("dismiss").onclick=()=>close();
    $("fullShelf").onclick=()=>{hover=700;pressed.add("LMB");};
    recipes.forEach((r,i)=>{
        const b=document.createElement("button");
        b.innerHTML="<small>"+String(i+1).padStart(2,"0")+"</small>"+r+"<span>"+details[i]+"</span>";
        b.insertAdjacentHTML("afterbegin",partIcon(i,colors[factoryPaint[i]??1]));
        b.dataset.recipe=i;
        if(i>=19&&i<doorIndex){
            const floor=i>=floorStart;
            b.className="wallRecipe";
            b.setAttribute("aria-label",r+(floor?" 가로 × 세로 × 두께":" 가로 × 두께 × 높이"));
            const {d,w,h}=floor?floors[i-floorStart]:walls[i-19];
            b.innerHTML=partIcon(i,colors[factoryPaint[i]])+"<b>"+w+" × "+(floor?d:h)+"</b><span>"+details[i]+"</span>";
        }
        b.onclick=()=>touch?chooseRecipe(i):close(i);$("recipes").append(b);
    });
    const recipeButtons=[...$("recipes").children];
    for(const floor of [false,true])for(const n of [1,2]){
        const row=document.createElement("div"),start=(floor?floorStart:19)+(n-1)*9;
        row.className=floor?"wallRow floorRow":"wallRow";
        row.innerHTML=floor?"<b>바닥 "+n+"단 두께<small>가로 × 세로</small></b>":"<b>벽 "+n+"칸 두께<small>가로 × 높이</small></b>";
        for(const b of recipeButtons.slice(start,start+9))row.append(b);
        $("recipes").append(row);
    }
    const fixtures=document.createElement("div");
    fixtures.className="fixtures";
    for(const b of recipeButtons.slice(doorIndex, factoryPaint.length)){
        const caption=document.createElement("b");
        caption.textContent=recipes[Number(b.dataset.recipe)];
        b.replaceChildren(b.querySelector("svg"),caption,b.querySelector("span"));
        fixtures.append(b);
    }
    const stickyButton=document.createElement("button");
    stickyButton.className="glueToggle";
    stickyButton.onclick=()=>close(recipes.length);
    fixtures.append(stickyButton);
    $("recipes").append(fixtures);
    ["블록 건","블록 샷건","블록 바주카","블록 권총","블록 저격총"].forEach((name,i)=>{
        const b=document.createElement("button");
        b.innerHTML=gunIcon(i)+name+"<small>"+["레드도트 · 30","기계식 · 6","범위 폭발 · 1","기계식 · 12","고배율 · 5"][i]+"</small>";
        b.onclick=()=>close(i);
        $("armory").append(b);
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
    const destinations=["조립 작업장","경사 시험장","평지 시험장","헬기장","부두","북문 성채"];
    function chooseRecipe(i){
        recipe=i;
        const color=swatch>=0?swatch:s.part===recipes[i]?s.hammerPaint:factoryPaint[i];
        for(const [k,b] of recipeButtons.entries()){
            b.setAttribute("aria-pressed",String(i===k));
            if(k<factoryPaint.length)b.querySelector("svg").outerHTML=partIcon(k,colors[i===k?color:factoryPaint[k]]);
        }
        for(const [k,b] of [...$("swatches").children].entries()){
            b.disabled=i>=factoryPaint.length;
            b.setAttribute("aria-pressed",String(!b.disabled&&color===k));
        }
    }
    if(touch){
        $("hud").insertAdjacentHTML("beforeend",`
          <div id="utility"><button id="travel"></button><button id="fullscreen"></button></div>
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
        $("guide").insertAdjacentHTML("afterbegin","<p>망치를 눌러 부품과 색상을 고르고 적용하세요. 아래에서 결합면을 올려다보면 밑면에 자동으로 맞춰집니다. 아이템 줄의 ⋯ 버튼으로 인벤토리를 엽니다.</p>");
        function openTravel(show){
            $("mapShade").hidden=!show;
            if(show){keys.clear();pressed.clear();}
        }
        $("travel").onclick=()=>openTravel(true);
        $("cancelTravel").onclick=()=>openTravel(false);
        $("mapShade").onclick=e=>{if(e.target===$("mapShade"))openTravel(false);};
        destinations.forEach((name,i)=>{
            const b=document.createElement("button");
            b.innerHTML=glyph(["home","hill","road","heli","boat","castle"][i])+name;
            b.onclick=()=>{travel=i;openTravel(false);};
            $("destinations").append(b);
        });
    }else{
        $("intro").insertAdjacentHTML("beforeend",'<button id="introFull" type="button"></button>');
        $("pause").insertAdjacentHTML("afterend",'<button id="fullscreen" type="button"></button>');
        $("resume").insertAdjacentHTML("afterend",'<button id="menuFull" type="button"></button>');
    }
    const activeFull=()=>!!(document.fullscreenElement||document.webkitFullscreenElement);
    const displayFull=()=>{
        const active=activeFull(),name=active?"전체화면 종료":"전체화면";
        symbol($("fullscreen"),active?"shrink":"full",name);
        $("fullscreen").setAttribute("aria-pressed",String(active));
        if(!touch){
            $("introFull").innerHTML=glyph(active?"shrink":"full")+name;
            put("menuFull",name+"  ·  F11");
        }
    };
    document.addEventListener("fullscreenchange",displayFull);
    document.addEventListener("webkitfullscreenchange",displayFull);
    displayFull();
    async function toggleFull(){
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
    }
    $("fullscreen").onclick=toggleFull;
    if(!touch){
        $("introFull").onclick=$("menuFull").onclick=toggleFull;
        window.addEventListener("keydown",e=>{
            if(e.code==="F11"&&(activeFull()||document.fullscreenEnabled||document.webkitFullscreenEnabled)){
                e.preventDefault();
                if(!e.repeat)toggleFull();
            }
        });
    }
    const pad=$("buttons");pad.replaceChildren();
    const map={};
    for(const code of ["Space","KeyE","Exit","LMB","RMB","KeyR","KeyZ","KeyT","KeyG","KeyF","Digit1","ControlLeft","ShiftLeft","KeyC","MMB","KeyI","KeyV","KeyK"]){
        const el=document.createElement("button");el.dataset.key=code;map[code]=el;pad.append(el);
    }
    function routeAction(){
        if(!s.space||s.gunAiming)return "";
        if(s.route>=0)return "항로 취소";
        if(s.focusPlanet<0)return "";
        if(s.navHint?.includes("지상 전송"))return "지상 전송";
        return s.navHint?.includes("항로 지정")?"항로 지정":"";
    }
    // Keep the touch prompt and the action under the thumb in sync.
    function touchHint(line){
        if(!touch||!line)return line;
        return line.replace(/W\s*\/\s*S\s+전후진/g,"스틱 전후진").replace(/WASD\s+/g,"스틱으로 ")
            .replace(/Space\s+기수 상승/g,"↑ 기수 상승").replace(/Space\s+/g,"")
            .replace(/Shift\s+/g,"").replace(/S\s+후진/g,"스틱 ↓ 후진")
            .replace(/\bW\s+/g,"스틱 ↑ ").replace(/\bE\s*·?\s+/g,"")
            .replace(/\bK\s+의뢰 목록/g,"책 길게 눌러 의뢰 목록").replace(/\b[FRZ]\s+/g,"").replace(/휠로 좌우 전환/g,"회전 버튼으로 전환")
            .replace(/우클릭\s*·?\s*/g,"").trim();
    }
    function touchKeys(){
        const wire=s.tool==="wire",hammer=s.tool==="hammer"&&!s.dismantle,held=!!s.carried;
        const active=new Set();
        // Several targets can share the use key. Apply only the highest
        // priority binding, so a stationary prompt never rebuilds two SVGs.
        let interaction;
        function bind(code,icon,title,pos,caption=""){
            const el=map[code];active.add(code);
            symbol(el,icon,title);
            if(el.dataset.pos!==pos)el.dataset.pos=pos;
            if((el.dataset.action||"")!==caption)el.dataset.action=caption;
        }
        function key(code,icon,title,pos,caption=""){
            if(code==="KeyE")interaction=[code,icon,title,pos,caption];
            else bind(code,icon,title,pos,caption);
        }
        const use=(icon,label,caption,pos="use")=>key("KeyE",icon,label,pos,caption);
        const shuttle=s.voyage&&s.skyRide;
        const cinematic=s.voyage&&s.chapter<14;
        const stationary=shuttle||s.passenger||s.gunStation&&s.driver||s.storyScene||cinematic;
        $("stick").hidden=!!stationary;
        $("hud").classList.toggle("shuttleRide",!!shuttle);
        $("hud").classList.toggle("seated",!!(s.driver||shuttle));
        function finish(){
            if(interaction)bind(...interaction);
            for(const [code,el] of Object.entries(map)){
                const hide=!active.has(code);
                if(el.hidden!==hide)el.hidden=hide;
            }
        }
        function townKey(){
            if(!s.talkAvailable||held||s.driver)return;
            const prompt=s.townAction||"";
            if(s.skyPort){
                if(shuttle)use("exit","정기편에서 내리기","하차","main");
                else if(s.skySeat)use("close","헬기 예약 취소","취소");
                else if(prompt.includes("예약"))use("ticket","다음 헬기 예약","예약");
                else use("heli","정기편 헬기 탑승","탑승");
            }else if(s.canHijack)use("hijack",touchHint(prompt),"강탈");
            else if(s.nearShop)use("shop",prompt.includes("화물 판매")?"상선에 화물 납품":"상점 거래",prompt.includes("화물 판매")?"납품":"상점");
            else if(prompt.includes("복귀"))use("portal","우주선으로 복귀","복귀");
            else use("talk","주민과 대화","대화");
        }
        if(cinematic){
            if(s.chapter<13)key("LMB","next","다음 컷","main");
            key("KeyK","close","건너뛰기","side");
            return finish();
        }
        if(s.storyScene||s.bossPhase){
            if(s.storyScene){
                use("next","다음 대사","다음","main");key("KeyK","close","닫기","side");
            }else key("LMB","shoot","광탄 발사","main");
            return finish();
        }
        $("destinations").lastElementChild.hidden=!s.castle;
        $("travel").disabled=!!(s.driver||held);
        $("hud").classList.toggle("picking",!!s.palette);
        $("travel").hidden=!!s.voyage;
        if(shuttle){
            townKey();
            return finish();
        }
        if(s.rowing){
            use("exit","배에서 내리기","하차","main");
            return finish();
        }
        if(s.space&&s.dockState===3)key("KeyR","cargo","우주 상선에 도킹","lift","상선");
        if(s.space&&s.dockState>0&&s.dockState<4)
            key("KeyF",s.dockState===2?"close":"travel",s.dockState===3?"도시 도킹":s.dockState===2?"접근 취소":"정거장 자동 접근","extra",s.dockState===3?"도시":s.dockState===2?"취소":"접근");
        if(s.passenger){
            const down=s.space&&s.navHint?.includes("지상 전송");
            use(down?"portal":"exit",down?"지상 전송":"의자에서 내리기",down?"지상":"하차","main");
        }else if(s.driver){
            const action=routeAction();
            use(action?s.route>=0?"close":"travel":"power",action||"시동 전환 · 길게 하차",
                action?(s.route>=0?"취소":action==="지상 전송"?"지상":"항로"):s.running?"끄기":"시동",s.gunPower?"use":"main");
            if(!s.jetFlight&&!s.space)key("Exit","exit",s.train?"열차에서 내리기":"조종석에서 내리기","lift","하차");
            if(!s.gunStation)key("Space",s.aircraft||s.submarine?"up":"stop",s.submarine?"잠수함 부상":s.aircraft?"상승":"제동","jump",s.submarine?"부상":s.aircraft?"상승":"제동");
            if(s.aircraft||s.submarine)key("ShiftLeft","down",s.submarine?"잠수함 잠항":"하강","side",s.submarine?"잠항":"하강");
            if(s.gunPower){
                key("RMB","scope","머신건 자유 조준",s.aircraft||s.submarine?"rotate":"side");
                key("LMB","shoot","머신건 연사","main");
            }
        }else{
            key("Space","jump",s.swim?"수면으로 올라가기 · 물가에서 점프":"점프","jump");
            if(held){
                if(s.aimThrow)key("RMB","close","투척 취소","main");
                else{
                    key("LMB","place","배치","main");
                    key("KeyZ","turn","회전","rotate");
                    key("KeyF","down","내려놓기","side");
                    if(s.building)key("RMB","close","배치 취소","use");
                    else key("Digit1","paint","색상 편집","use");
                    if(s.held==="연료통"||s.held==="우라늄통")use("fuel",s.held==="우라늄통"?"우라늄 충전":"급유",s.held==="우라늄통"?"충전":"급유","extra");
                }
                key("KeyG","throw","길게 눌러 던지기","lift");
            }else if(s.tool==="part"&&s.builder){
                key("LMB","place",s.chosenPart?"건설":"건축 자재","main");
                key("RMB","hit","수리","side");
                key("MMB","paint","건축 자재 변경","extra");
                key("KeyZ","turn","회전","rotate");
            }else if(s.tool==="part"){
                if(s.cropGrowth===1)key("LMB","reap","수확","main");
                else key("LMB","hit",s.cropGrowth>=0?"작물 뽑기":"길게 채집","main");
                key("KeyG","grab","들기","lift");
                if(s.farmAction)key("RMB","sprout",s.farmAction,"side");
                else if(s.benchAim)key("RMB","cargo","보관함 또는 작업대 열기","side","열기");
                else if(s.food||s.useItem||s.worldAction?.includes("침대")||s.worldAction?.includes("나무 배"))key("RMB","place",s.food?"먹기":"사용","side",s.food?"먹기":"사용");
                else if(s["hotId"+s.focusSlot]!==s.handsId){
                    key("RMB","place","놓기","side");
                    key("KeyZ","turn","회전","rotate");
                }
            }else if(s.tool==="join"){
                key("LMB","wrench","결합할 부품 선택","main");
                key("RMB","cut","분리 · 빈 곳은 취소","side");
            }else if(s.tool==="gun"){
                key("LMB","shoot","사격 · 길게 연사 · 밀어서 조준","main",s.ammo+"/"+s.magazine);
                key("RMB","scope","길게 정밀 조준 · 밀어서 조절","side");
                key("KeyR","travel","재장전","lift","장전");
            }else if(wire){
                key("LMB","wire","전선 연결","main");
                key("RMB","cut","전선 제거 · 선택 취소","side");
            }else{
                if(s.dismantle){
                    key("LMB","cut","한 개 분리","main");
                    key("RMB","close","분해 취소","side");
                }else if(hammer){
                    key("LMB","place","블럭 배치","main");
                    if(s.target){key("RMB","wrench","수리","side");key("MMB","cut","가리킨 부품 제거","extra");}
                    if(s.hammerPreview)key("KeyZ","turn","회전","rotate");
                }else key("LMB","hit","타격","main");
                if(s.target&&!s.dismantle)key("KeyG","grab","조립체 들기","lift");
                if(s.targetRated>0||s.wirePort)use("enter","부품 사용","사용");
            }
            if(!held&&!wire&&(s.canEnter||s.standingSeat))use("enter",s.standingSeat?"재탑승":"탑승","탑승");
            if(!held&&s.fusion&&!wire)use("fuel","우라늄 충전","충전");
            if(!held&&s.opening&&!wire)use("door",s.opened?"닫기":"열기",s.opened?"닫기":"열기");
            if(!held){
                if(!active.has("MMB"))key("ControlLeft",s.canPush||s.pushing?"push":"down",s.swim?"잠수":s.canPush||s.pushing?"밀기":"길게 앉기","extra");
                if(s.sprinting&&!active.has("KeyZ"))key("KeyC","down","슬라이딩","rotate");
            }
        }
        if(!held&&!s.driver){
            if(s.machineAim)key("KeyZ","turn","출구 회전","rotate","회전");
            if(s.takeGoods)use("grab","물품 회수","회수");
            if(s.canBoard)use("boat","배에 타기","승선");
            if(s.canEnter&&s.target==="동승 의자"&&!wire)use("seat","동승 의자에 앉기","동승");
            if(s.decorAction&&!wire)use(s.target==="황혼 가로등"||s.target==="유리 등불"?"power":"turn",s.decorAction,"변경");
            if(s.canRaid)use("power",s.raidWave?"레이드 종료":"레이드 시작",s.raidWave?"종료":"시작");
            townKey();
        }
        finish();
    }
    function read(input){
        input.buttons=[];
        for(const k of pressed)if(k){
            const b=k.replace(/^(Key|Digit)/,"");
            if(b==="L")input.buttons.push("TravelNext");
            else if(/^[1-9BCVZGXFHYUIMNRKT]$|^(Tab|LMB|MMB|RMB|Delete|Exit|Close|QuestToggle|BrowseTool)$/.test(b))input.buttons.push(b);
        }
        const blocked=s.palette||s.bagOpen||s.mapOpen||s.questOpen||bookCursor||(touch&&!$("mapShade").hidden);
        input.holdFire=!blocked&&keys.has("LMB");
        input.holdScope=!blocked&&keys.has("RMB");
        input.use=pressed.has("KeyE");input.holdE=keys.has("KeyE");input.holdG=keys.has("KeyG");
        input.push=keys.has("ControlLeft")||keys.has("ControlRight")||keys.has("KeyQ");
        if(!s.driver)input.sprint ||= keys.has("ShiftRight");
        if(s.driver)input.sprint=keys.has("ShiftLeft")||keys.has("ShiftRight");
        if(bagStamp>=0&&input.buttons.includes("LMB"))input.bagStamp=bagStamp;
        input.hover=hover;input.wheel=wheel;hover=-1;wheel=0;bagStamp=-1;
        if(touch&&s.palette&&s.tool!=="gun"&&recipe<factoryPaint.length&&input.buttons.includes("LMB")&&swatch>=0)input.buttons.push("Paint"+swatch);
        if(touch&&!$("mapShade").hidden){
            input.buttons=[];input.jump=input.use=input.push=false;input.move=[0,0];
        }
        if(travel>=0){
            input.buttons=["Travel"];input.hover=travel;travel=-1;
            input.move=[0,0];input.jump=input.use=input.push=false;
        }
        if(s.palette){input.move=[0,0];input.jump=false;input.use=false;}
    }
    const mapCanvas=$("raidMap"),plot=mapCanvas.getContext("2d");
    // Work in the same 274 x 224 coordinates as the terrain renderer. The
    // bottom 36 units hold the compass and ruler, independent of zoom.
    const mapTouches=new Map();
    let scale=1,panX=0,panY=0,dragged=false;
    function setChart(next,x=0,y=0,oldX=x,oldY=y){
        next=Math.max(1,Math.min(4,next));
        const limit=(n,r)=>Math.max(-r,Math.min(n,r));
        panX=limit(x+(panX-oldX)*next/scale,137*(next-1));
        panY=limit(y+(panY-oldY)*next/scale,112*(next-1));
        scale=next;
        put("chartReset",Number(scale.toFixed(1))+"×");
        $("chartPlus").disabled=scale>=4;
        $("chartMinus").disabled=scale<=1;
    }
    function clearChart(){
        mapTouches.clear();dragged=false;setChart(1);
    }
    function mapPoint(e){
        const box=mapCanvas.getBoundingClientRect();
        return {x:274*(e.clientX-box.left)/box.width-137,y:260*(e.clientY-box.top)/box.height-112};
    }
    function mapSpan(){
        const [a,b]=mapTouches.values();
        return b?{x:(a.x+b.x)/2,y:(a.y+b.y)/2,d:Math.max(1,Math.hypot(a.x-b.x,a.y-b.y))}:{...a,d:1};
    }
    mapCanvas.onpointerdown=e=>{
        e.preventDefault();e.stopPropagation();
        if(!s.mapOpen||!e.pointerType){pressed.add("KeyM");return;}
        if(e.button>0||mapTouches.size>=2)return;
        if(!mapTouches.size)dragged=false;
        else dragged=true;
        mapCanvas.setPointerCapture(e.pointerId);
        mapTouches.set(e.pointerId,mapPoint(e));
    };
    mapCanvas.onpointermove=e=>{
        const last=mapTouches.get(e.pointerId);
        if(!last)return;
        const pt=mapPoint(e);
        if(!dragged&&Math.hypot(pt.x-last.x,pt.y-last.y)<4)return;
        dragged=true;
        const old=mapSpan();
        mapTouches.set(e.pointerId,pt);
        const now=mapSpan();
        setChart(scale*now.d/old.d,now.x,now.y,old.x,old.y);
    };
    mapCanvas.onpointerup=e=>{
        if(mapTouches.delete(e.pointerId)&&!dragged&&s.mapOpen)pressed.add("KeyM");
    };
    mapCanvas.onpointercancel=mapCanvas.onlostpointercapture=e=>{
        if(mapTouches.delete(e.pointerId))dragged=true;
    };
    mapCanvas.onwheel=e=>{
        if(!s.mapOpen)return;
        e.preventDefault();e.stopPropagation();
        const pt=mapPoint(e);
        setChart(scale*Math.pow(1.25,-Math.sign(e.deltaY)),pt.x,pt.y);
    };
    $("chartPlus").onclick=()=>setChart(scale*1.5);
    $("chartMinus").onclick=()=>setChart(scale/1.5);
    $("chartReset").onclick=clearChart;
    $("chartClose").onclick=()=>pressed.add("KeyM");
    $("chartHelp").textContent=touch?"두 손가락으로 확대 · 밀어서 이동":"휠로 확대 · 드래그로 이동";
    window.addEventListener("blur",()=>{mapTouches.clear();dragged=true;});
    const mapColors=new Map();
    function drawRaidMap(shapes){
        mapCanvas.hidden=!shapes?.length||(s.space&&!s.mapOpen);
        const expanded=!!s.mapOpen&&!mapCanvas.hidden;
        if($("chartTools").hidden===expanded){
            $("chartTools").hidden=!expanded;
            mapCanvas.setAttribute("aria-label",expanded?"확대 지도":"미니맵");
            clearChart();
        }
        if(mapCanvas.hidden)return;
        plot.setTransform(2,0,0,2,274,224);
        plot.clearRect(-137,-112,274,260);
        plot.textAlign="center";
        plot.textBaseline="middle";
        const compact=touch&&!s.mapOpen;
        let scaled=scale>1;
        if(scaled)plot.setTransform(2*scale,0,0,2*scale,274+2*panX,224+2*panY);
        for(const shape of shapes){
            const [kind,rgb,x,z,r,data]=shape;
            // The last full-width box is the fixed compass strip at y = 112..148.
            if(scaled&&kind==="p"&&x===-137&&r===137&&z>=112&&shape[7]>=112){
                plot.setTransform(2,0,0,2,274,224);
                scaled=false;
            }
            if(!mapColors.has(rgb))mapColors.set(rgb,"#"+rgb.toString(16).padStart(6,"0"));
            plot.fillStyle=mapColors.get(rgb);
            if(kind==="t"){
                if(compact&&z>=125){
                    // Keep the scale and coordinates legible on a 90–110 px minimap.
                    const scale=x<0&&data!=="N";
                    plot.font="bold "+(scale?22:25)+"px 'Malgun Gothic',sans-serif";
                    if(s.raidWave&&x>0){
                        if(x>50)plot.fillText(data,72,130,110);
                        else plot.fillText("적",-1,130,29);
                    }else plot.fillText(data,x,scale?124:z,data==="N"?21:scale?58:150);
                }else{
                    plot.font="bold "+r+"px 'Malgun Gothic',sans-serif";
                    const ruler=scale>1&&x===-58&&z===125;
                    plot.fillText(ruler?Math.round(parseFloat(data)/scale)+" m":data,x,z);
                }
                continue;
            }
            plot.beginPath();
            if(kind==="c"){
                plot.arc(x,z,r,0,Math.PI*2);
                if(data){plot.strokeStyle=plot.fillStyle;plot.stroke();continue;}
            }else{
                plot.moveTo(x,z);
                for(let i=4;i<shape.length;i+=2)plot.lineTo(shape[i],shape[i+1]);
                plot.closePath();
            }
            plot.fill();
        }
    }
    const pinLayer=$("raidPins");
    const pinNodes=Array.from({length:2},()=>{
        const g=document.createElementNS("http://www.w3.org/2000/svg","g");
        g.innerHTML='<path stroke="#fff" stroke-width="2"></path><path fill="#ff2035" stroke="#0d141b" stroke-width="1.7"></path><g><rect x="-34" y="-53" width="68" height="27" rx="3" fill="#0d141b"></rect><path d="M-33 -52h66" stroke="#ff2c3b" stroke-width="3"></path><text y="-33" text-anchor="middle" fill="white" font-weight="800" font-size="18"></text></g>';
        pinLayer.appendChild(g);
        return g;
    });
    function drawRaidPins(view){
        const pins=view.raidPins;
        if(!pins?.length){pinLayer.style.display="none";return;}
        pinLayer.style.display="block";
        pinLayer.setAttribute("viewBox","0 0 "+(810*innerWidth/innerHeight)+" 810");
        pinNodes.forEach((node,i)=>{
            node.style.display=pins[i]?"":"none";
            if(!pins[i])return;
            const [x,y,label,meters]=pins[i],shift=label-x,b=shift*.5;
            node.setAttribute("transform","translate("+x+" "+y+")");
            const [lead,tip,box]=node.children;
            lead.setAttribute("d",Math.abs(shift)>4?"M"+shift+" -26 L"+b+" -20":"");
            tip.setAttribute("d","M"+(b-13)+" -21h26L0 0Z");
            box.setAttribute("transform","translate("+shift+" 0)");
            box.lastElementChild.textContent=meters+" m";
        });
    }
    $("hud").insertAdjacentHTML("beforeend",`
        <div id="voyageHud" hidden>
          <div id="comic"><header><b>항해 일지　/　2046</b><span id="pageNo"></span></header>
            <div id="storyArt"></div><div id="progressTrack"><div></div></div></div>
          <div id="storyLine"></div><small id="storySkip"></small>
        </div>`);
    function voyageHUD(){
        const p=s.chapter;
        $("comic").hidden=p>=13;
        $("storyLine").hidden=$("storySkip").hidden=p===14;
        $("voyageHud").className=p<13?"pages":p===13?"crash":"survive";
        if(p<14){
            if(p<13){
                put("pageNo",String(p+1).padStart(2,"0")+"　/　13");
                const a=$("storyArt").style;
                a.backgroundImage="var(--art"+Math.floor(p/4)+")";
                a.backgroundSize=p===12?"cover":"202% 202%";
                a.backgroundPosition=p===12?"center":(p%2?"99.5%":"0.5%")+" "+(p%4>1?"99.5%":"0.5%");
                $("progressTrack").firstElementChild.style.width=(p+1)*100/13+"%";
            }else $("voyageHud").style.setProperty("--lid",6.5*Math.min(1,Math.max(0,(2150-s.storyClock)/285))+"vh");
            put("storyLine",p===13&&s.line?"해온　"+s.line:s.line);
            put("storySkip",touch?"":(p<13?"클릭 / Space　다음 컷　　　 ":"")+"K　건너뛰기　　 Esc　설정");return;
        }
    }
    // Play both worlds through the same slots, reticle and component palette.
    $("hud").insertAdjacentHTML("beforeend",`
      <div id="painRim" hidden></div><div id="lossValue" hidden></div>
      <div id="damageDial" hidden aria-hidden="true">
        <svg viewBox="-136 -136 272 272" fill="none" stroke-linejoin="round" stroke-linecap="round">
          <g><path stroke="#3e1319"/><path stroke="#ff422a"/><path stroke="#471613" stroke-width="6"/><path stroke-width="3.5"/></g>
          <g><path stroke="#3e1319"/><path stroke="#ff422a"/><path stroke="#471613" stroke-width="6"/><path stroke-width="3.5"/></g>
        </svg>
      </div>
      <div id="questCard" hidden>
        <button id="questBook" type="button" aria-label="불시착 가이드 접기 또는 펼치기">
          <svg viewBox="0 0 48 48" aria-hidden="true">
            <path fill="#ffb23c" d="M7 5h33v38H11l-4-4z"/>
            <path fill="#fff0c6" d="M11 33h27v7H11z"/>
            <path fill="#f17835" d="M9 4h32v31H9z"/>
            <path fill="#415775" d="M8 4h6v31H9l-2 3V6z"/>
            <path fill="white" d="M24 10h6v6h6v6h-6v6h-6v-6h-6v-6h6z"/>
            <path fill="#ed5255" d="M27 35h7v11l-3.5-3-3.5 3z"/>
          </svg>
        </button>
        <div id="questBody"><b id="questTitle"></b><span id="questAmount"></span><div id="questHint"></div><small id="questKeys"></small></div>
        <div id="timeDepth" hidden></div><div id="townGoal" hidden></div>
      </div>
      <div id="questPanel" role="dialog" aria-label="전체 퀘스트" hidden>
        <article><header><b id="journalTitle">불시착 가이드</b><button id="townPagePrev">‹</button><button id="townPageNext">마을 ›</button><span id="questTally"></span><button id="questClose">닫기　×</button></header>
        <div><i id="questTrack"></i></div><ol id="questList"></ol></article>
      </div>
      <section id="townDialog" hidden><div><b id="townSpeaker"></b><small id="townAdvance"></small><p id="townWords"></p><strong id="townNote"></strong></div><aside id="townReward"></aside></section>
      <section id="dragonHUD" hidden>
        <header>
          <b id="dragonName"></b><span id="dragonLife"></span>
          <div><i id="dragonTrack"></i></div>
          <strong id="dragonTell"></strong><b id="dragonTimer"></b>
        </header>
        <em aria-hidden="true"></em>
        <footer>
          <span id="dragonKeys"></span>
          <b id="pilotHealth"></b><div><i id="lifeTrack"></i></div>
        </footer>
      </section>
      <aside id="townAction" hidden></aside>
      <aside id="lawBadge" hidden><b id="lawRank"></b><span id="lawStatus"></span><strong id="lawBounty"></strong><span id="hunterLabel"></span></aside>
      <div id="kitHud">

        <aside id="driveReadout" aria-label="탈것 계기판" hidden>
          <div><b id="driveSpeed"></b> km/h</div>
          <div><b id="driveStatus"></b><small id="driveExtra"></small></div>
          <i><em id="driveLoad"></em></i>
        </aside>
        <div id="jetReadout" hidden>
            <b id="jetStage"></b>
            <div id="jetStats"><span id="jetHeight"></span><span id="jetSpeed"></span><span id="jetPitch"></span><span id="jetFuel"></span><span id="jetPower"></span></div>
            <div id="jetScan"></div>
        </div>
        <div id="routeInfo" hidden><div><b id="routeTitle"></b><div id="routeHint"></div><div id="routeTrack"><i></i></div></div><button id="navAction" hidden></button></div>
        <div id="starSight" hidden></div>
        <section id="kitBag" hidden>
          <header><div id="kitTitle"><b id="bagCaption"></b><button id="armorSlot" type="button" aria-label="방어구 착용 또는 해제"></button></div><button hidden id="kitTowns"><b id="bagPendant"></b><small id="bagSources"></small></button><button id="kitClose">Tab　닫기</button></header>
          <div id="bagBody">
            <div id="kitGrid"></div>
            <div id="craftArea" hidden>
              <div id="kitPersonal"><b id="gridHeading">수작업　2 × 2</b>
                <div id="kitHand"></div><small id="kitCost"></small>
                <button id="kitMake">작업대 만들기</button><small id="kitTip"></small>
              </div>
              <div id="kitStation"><div id="makeHead"><button id="colorPrev" aria-label="이전 색">‹</button><b id="stationTitle">작업대</b><button hidden id="chestSort" title="상자 정렬 방식 변경"></button><button id="colorNext" aria-label="다음 색">›</button></div><div id="kitPlans"></div>
                <div id="planFoot"><span id="kitPlanPage"></span>
                  <button hidden id="chestIn" title="보관할 수량 변경"></button>
                  <button hidden id="chestOut" title="꺼낼 수량 변경"></button>
                  <button hidden id="craftReady" aria-pressed="false">제작 가능만</button>
                  <button hidden id="packFreight" aria-pressed="false" title="행성별 화물 포장">화물 포장</button>
                  <button hidden id="craftBatch" title="제작 횟수 변경">1회 제작</button>
                </div>
              </div>
            </div>
          </div>
          <footer><span id="kitPage"></span>
              <div id="dropTools" hidden>
                <span id="dropHint"></span>
                <button id="dropOne" title="1개를 내려놓을 물품 선택">1개</button>
                <button id="dropTen" title="최대 10개를 내려놓을 물품 선택">10개</button>
                <button id="dropAll" title="한 종류를 전부 내려놓기">전부</button>
                <button id="dropCoins" title="선택한 수량만큼 블록 코인 내려놓기">코인</button>
              </div>
              <div id="chestTools" hidden>
                <button id="chestMatch" title="선택 칸을 제외하고 상자에 이미 들어 있는 종류만 보관"></button>
                <div><b id="chestInfo"></b><small>같은 물품 보관 시 선택 칸 제외</small></div>
                <button id="chestAll">모두 꺼내기</button>
              </div><nav id="shelfTabs" hidden aria-label="부품 종류"></nav></footer>
          <aside id="kitInspect" role="status" hidden><b id="inspectName"></b><span id="inspectNote"></span></aside>
        </section>
        <section id="kitRow">
          <div id="playLine" hidden><b>해온</b><span id="speechText"></span></div>
          <div id="swimMeter" hidden><span id="swimLabel"></span><i><em id="swimLeft"></em></i><span id="swimValue"></span></div>
          <div id="kitHealth">HP <i><em></em></i> <b></b><span id="armorStrip" hidden></span><div id="kitFood" hidden>포만감 <i><em></em></i> <span></span></div><strong></strong></div>
          <div id="kitBar"></div><button type="button" id="kitTouch" aria-label="인벤토리 열기" hidden>⋯</button>
        </section>
        <aside id="kitMeter" hidden><span></span><i><em></em></i></aside>
        <button id="kitView" hidden>시점</button>
      </div>`);
    const handIcon=svg('<path fill="#f2bf89" d="M13 12h10V7h10v4h10v4h9v22l-9 10H20l-9-10H5V21h8z"/><path fill="#ba734b" d="M12 20h16v10H12v-3h13v-4H12zm10-9h3v8h-3zm10 0h3v11h-3zm10 4h3v8h-3zM14 40h35l-6 7H20z"/>');
    const terrainPaint=["#97d858","#a87150","#93a4be","#ffd584","#af7545","#44bb6f","#f6fafa","#62778c","#9cbbcb","#fae776","#96f3ff","#ff8d47"];
    const pixels=["112339","3f5670","7d95aa","becfdd","f7f5df","653522","ae6937","efad5a","ffe387","ffbd24","e95737","842830","ed96b0","8966d6","164b48","32995d","85d952","12cbb0","87f6ff","3988e9","1d4378","613c70","ff8d36","393649"];
    function iconFor(id,art){
        if(id===122)return hammer;
        if(id===123)return joinIcon;
        if(id===124)return partIcon(factoryPaint.length+1);
        if(id===125)return bat;
        if(id>=126&&id<=130)return gunIcon(id-126);
        if(art){
            let body="";
            for(let i=0;i+4<art.length;i+=5){
                const [x,y,w,h,c]=Array.from(art.slice(i,i+5),v=>v.charCodeAt(0)-65);
                body+='<rect x="'+x+'" y="'+y+'" width="'+w+'" height="'+h+'" fill="#'+pixels[c]+'"/>';
            }
            return '<svg viewBox="0 0 18 18" shape-rendering="crispEdges" aria-hidden="true">'+body+'</svg>';
        }
        if(id<0)return "";
        if(id===77)return svg('<path fill="#c7783e" d="M9 23H19V48H9ZM44 23H54V48H44Z"/><path fill="#ffb63b" d="M4 16H60V29H4Z"/><path fill="#cfddea" d="M31 6H54V16H31Z"/>');
        if(id===78)return svg('<path fill="#ff584a" d="M13 13H51V46H13Z"/><path fill="#98de75" d="M30 4H46V13H30Z"/><path fill="white" d="M19 18H26V25H19Z"/>');
        if(id>=s.handsId-5)return [hammer,joinIcon,bat,partIcon(factoryPaint.length+1),gunIcon(s.gun||0),handIcon][id-(s.handsId-5)];
        if(id>=71&&id<=76){
            const h=[1,2,3,4,6,8][id-71]*4;
            return svg('<path fill="#8cd8df" d="M4 41 49 '+(41-h)+'V41Z"/><path fill="#e1fcff" d="M4 41 14 34 59 '+(34-h)+' 49 '+(41-h)+'Z"/><path fill="#408c9d" d="M49 41V'+(41-h)+'l10 -7v'+h+'Z"/>');
        }
        if(id>=59&&id<=70)return partIcon(1,terrainPaint[id-59]);
        return partIcon(id,colors[factoryPaint[id]??1]);
    }
    function pick(e,i,stamp=s.bagStamp){
        e.preventDefault();e.stopPropagation();
        if((s.shelf&&i<24)||i===42||(s.buildMenu&&i>=60&&i<=64))grab();
        bagStamp=stamp??-1;
        hover=i;pressed.add("LMB");
    }
    function scrollList(amount,plan){
        if(!amount)return;
        if(bagStamp>=0&&pressed.has("LMB"))return;
        hover=plan?90:-1;wheel-=amount;
    }
    // Capture on the list, so a stock refresh can't orphan a drag or turn it into a purchase.
    const inspect=$("kitInspect");
    let cancelListPress=null;
    const stackedBag=window.matchMedia?.("(orientation:portrait) and (max-width:620px)")??{matches:false};
    function listPress(e,action,plan){
        if(e.pointerType!=="touch"&&e.pointerType!=="pen"){
            if(action>=0)pick(e,action);
            return;
        }
        e.preventDefault();e.stopPropagation();
        const target=e.currentTarget,id=e.pointerId,bar=action>=30&&action<39;
        const list=$(plan?"kitPlans":bar?"kitBar":"kitGrid");
        const lines=!bar&&!plan&&!s.voyage&&touch&&stackedBag.matches?2:1;
        const step=Math.max(26,list.firstElementChild.getBoundingClientRect().height*.84*lines);
        const startX=e.clientX,startY=e.clientY,stamp=s.bagStamp;
        let row=0,drag=false,held=false;
        list.setPointerCapture(id);
        const hold=action<0?null:setTimeout(()=>{
            held=true;
            if(!s.bagOpen||s.bagStamp!==stamp||target.hidden||target.disabled)return;
            const i=plan?action-60:bar?action-30:action,key=bar?"hot":"bag";
            const qty=s[key+"Qty"+i],hands=s[key+"Id"+i]===s.handsId;
            const name=plan?s["makeName"+i]:hands?target.getAttribute("aria-label"):target.title;
            const note=plan?s["makeCost"+i]:hands?"":s.voyage&&qty>=0?
                "보유 "+qty.toLocaleString("ko-KR")+"개":s.shelf?"건설 부품":"";
            put("inspectName",name);
            put("inspectNote",note);
            inspect.classList.toggle("above",startY>innerHeight*.5);
            inspect.hidden=false;
            target.classList.add("inspecting");
        },420);
        function hide(){
            clearTimeout(hold);
            inspect.hidden=true;
            target.classList.remove("inspecting");
        }
        function move(ev){
            if(ev.pointerId!==id)return;
            const dy=startY-ev.clientY;
            if(!drag&&Math.hypot(startX-ev.clientX,dy)>7){drag=true;hide();}
            if(!drag||bar)return;
            const next=Math.round(dy/step);
            if(row!==next){scrollList(next-row,plan);row=next;}
        }
        function finish(ev){
            if(ev&&ev.pointerId!==id)return;
            if(ev?.type==="pointerup")move(ev);
            list.onpointercancel=list.onlostpointercapture=list.onpointermove=list.onpointerup=null;
            cancelListPress=null;hide();
            if(ev?.type==="pointerup"&&!drag&&!held&&action>=0&&s.bagOpen)pick(ev,action,stamp);
        }
        cancelListPress=finish;
        list.onpointermove=move;
        list.onpointercancel=list.onlostpointercapture=list.onpointerup=finish;
    }
    for(const list of [$("kitGrid"),$("kitPlans")]){
        list.onpointerdown=e=>{
            if(!e.target.closest("button:enabled"))listPress(e,-1,list===$("kitPlans"));
        };
    }
    $("kitHud").addEventListener("pointerdown",e=>{
        if(!cancelListPress)return;
        cancelListPress();
        // A second finger should cancel the gesture, not buy or discard another item.
        if(e.pointerType==="touch"){e.stopPropagation();e.preventDefault();}
    },true);
    $("kitHud").oncontextmenu=e=>{if(s.bagOpen&&touch)e.preventDefault();};
    window.addEventListener("blur",()=>cancelListPress?.());
    function scrollRail(id,offset,limit,rows){
        const el=$(id);
        el.classList.toggle("scrollable",limit>0);
        el.style.setProperty("--railTop",100*offset/(rows+limit)+"%");
        el.style.setProperty("--railHeight",100*rows/(rows+limit)+"%");
    }
    const makeCells=(n,bar)=>Array.from({length:n},(_,i)=>{
        const b=document.createElement("button");
        b.onpointerdown=e=>{
            if(s.bagOpen)return listPress(e,bar?i+30:i,false);
            if(bar){
                e.preventDefault();e.stopPropagation();
                if(touch&&!s.voyage&&s.focusSlot===i&&(s.tool==="gun"||s.tool==="hammer"))pressed.add("BrowseTool");
                else pressed.add("Digit"+(i+1));
            }
        };
        $(bar?"kitBar":"kitGrid").append(b);return b;
    });
    const barCells=makeCells(9,true),bagCells=makeCells(24,false);
    $("kitClose").onpointerdown=e=>pick(e,42);
    $("armorSlot").onpointerdown=e=>pick(e,44);
    const dropKeys=["dropOne","dropTen","dropAll","dropCoins"];
    dropKeys.forEach((id,i)=>$(id).onpointerdown=e=>pick(e,45+i));
    for(let i=0;i<6;i++){
        const tab=document.createElement("button");
        tab.onpointerdown=e=>pick(e,100+i);
        $("shelfTabs").append(tab);
    }
    $("kitBag").onwheel=e=>{
        e.preventDefault();e.stopPropagation();
        scrollList(Math.sign(e.deltaY),!!(s.workshop&&$("craftArea").contains(e.target)));
    };
    $("navAction").onclick=e=>{
        e.stopPropagation();
        if(touch&&routeAction())pressed.add("KeyE");
    };
    $("kitTouch").onpointerdown=e=>{e.stopPropagation();e.preventDefault();pressed.add("Tab");};
    if(touch)put("kitClose","닫기　×");
    if(touch){
        const viewButton=$("kitView");
        $("utility").prepend(viewButton);
        symbol(viewButton,"camera","1인칭 시점 전환");
        viewButton.onclick=()=>pressed.add("KeyV");
    }
    const fillCell=(b,i,bar)=>{
        const key=bar?"hot":"bag",id=s[key+"Id"+i],count=s[key+"Qty"+i],name=s[key+"Name"+i];
        const large=(bar||touch)&&s.voyage&&count>=1000;
        const qty=count<0?"":bar&&!s.voyage?"∞":(!bar&&!touch)||count<10000?count:
            count>=100000000?"1억":Math.floor(count/10000)+"만";
        const sig=[id,count,qty,id===s.handsId-1?s.gun:0].join("/");
        if(sig!==b.dataset.item){
            b.dataset.item=sig;b.disabled=id<0;
            const title=id===s.handsId-1?s.gunName:name;
            b.title=large&&!touch?title+" · "+count.toLocaleString("ko-KR")+"개":title;
            b.classList.toggle("largeQty",large);
            b.innerHTML=id<0?"":(bar?"<kbd>"+(i+1)+"</kbd>":"")+iconFor(id,s[key+"Art"+i])+"<small>"+qty+"</small><span></span>";
            if(bar&&id===s.handsId){
                b.innerHTML="<kbd>"+(i+1)+"</kbd>";b.title="";
            }else if(id>=0){
                const label=bar?(s["hotLabel"+i]||title):id===s.handsId?"칸 비우기":title;
                b.lastElementChild.textContent=label;
                b.classList.toggle("denseCaption",bar&&label.length>=4);
            }
            b.setAttribute("aria-label",id===s.handsId?(bar?(i+1)+"번 빈 칸":"칸 비우기"):
                id<0?"빈 칸":title+(count>=0&&s.voyage?" "+count+"개":""));
        }
        if(!bar)b.classList.toggle("sameStock",!!(s.voyage&&s.chestMode&&s["bagMatch"+i]));
        const active=bar?s.focusSlot===i:id===(s.shelf?s.shelfSelection:s["hotId"+s.focusSlot]);
        if(b.getAttribute("aria-pressed")!==String(active))b.setAttribute("aria-pressed",String(active));
    };
    const craftButton=(container,action)=>{
        const b=document.createElement("button");
        b.onpointerdown=e=>listPress(e,action,true);
        $(container).append(b);return b;
    };
    const handSlots=Array.from({length:9},(_,i)=>{
        const b=craftButton("kitHand",50+i);
        b.onpointerdown=e=>pick(e,(s.ring?70:50)+i);
        return b;
    });
    ["chestIn","chestOut","chestSort","chestMatch","chestAll"].forEach((id,i)=>{
        $(id).onpointerdown=e=>{if(!$(id).disabled)pick(e,82+i);};
    });
    $("craftReady").onpointerdown=e=>pick(e,80);
    $("craftBatch").onpointerdown=e=>pick(e,81);
    $("packFreight").onpointerdown=e=>pick(e,87);
    $("gridHeading").onpointerdown=e=>{if(s.ring)pick(e,79);};
    const planCells=Array.from({length:5},(_,i)=>craftButton("kitPlans",60+i));
    for(const [id,act] of [["kitMake",54],["colorNext",68],["colorPrev",69]])$(id).onpointerdown=e=>pick(e,act);
    function updateCraft(){
        $("bagBody").classList.toggle("survival",!!s.voyage);
        $("craftArea").hidden=!s.voyage;
        if(!s.voyage)return;
        $("kitPersonal").hidden=s.workshop;
        $("kitStation").hidden=!s.workshop;
        if(!s.workshop){
            put("gridHeading",s.ring?"‹  화로　3 × 3":"수작업　2 × 2");
            $("kitHand").classList.toggle("ring",!!s.ring);
            handSlots.forEach((button,i)=>{
                button.hidden=!s.ring&&i>=4;
                const kind=s["handCell"+i];
                const sig=kind+"/"+s.ring;
                if(button.dataset.cell!==sig){
                    button.dataset.cell=sig;
                    button.innerHTML=kind<0?(s.ring&&i===4?"":"＋"):iconFor(kind,s["handArt"+i]);
                    button.setAttribute("aria-pressed",String(kind>=0));
                }
            });
            $("kitMake").classList.toggle("ready",!!s.canMake);
            put("kitCost",s.gridText);
            put("kitMake",s.gridName);
            const hint=touch&&s.dropReady&&s.dropHint===s.craftNote?"":s.craftNote;
            put("kitTip",hint||(touch?s.canMake?"만들기를 눌러 제작":"재료를 고른 뒤 칸을 터치":"재료를 고른 뒤 칸을 클릭"));
        }else{
            scrollRail("kitPlans",s.planRow,s.maxPlanRow,5);
            $("kitPlanPage").hidden=!!(s.batchStation||s.chestMode);
            $("chestIn").hidden=$("chestOut").hidden=$("chestSort").hidden=!s.chestMode;
            if(s.chestMode){
                put("chestIn",s.chestDeposit);put("chestOut",s.chestWithdraw);
                put("chestSort",s.chestSort+" ↕");
                put("chestMatch","같은 물품 보관 "+s.chestMatching+"종");
                put("chestInfo",s.craftNote||(touch&&stackedBag.matches?"위에서 넣기 · 아래에서 꺼내기":"왼쪽 넣기  ·  오른쪽 꺼내기"));
                $("chestMatch").disabled=!s.chestMatching;
                $("chestAll").disabled=!s.planCount;
            }
            $("craftReady").hidden=$("craftBatch").hidden=!s.batchStation;
            const freight=s.shopOpen&&s.canPack;
            $("packFreight").hidden=!freight;
            $("packFreight").setAttribute("aria-pressed",String(!!s.packing));
            put("packFreight",s.packing?"구매":"화물 포장");
            put("craftReady",freight?(s.selling?"구매":"판매"):s.shopOpen?(s.selling?"구매로 전환":"판매로 전환"):"제작 가능만");
            $("craftReady").setAttribute("aria-pressed",String(!!(s.shopOpen?s.selling:s.onlyReady)));
            $("craftBatch").title=s.shopOpen?"거래 수량 변경":"제작 횟수 변경";
            $("kitPlans").classList.toggle("noMaterials",!!s.batchStation&&!s.shopOpen&&s.planCount===0);
            $("craftBatch").classList.toggle("many",s.craftBatch>1);
            put("craftBatch",s.shopOpen?"수량 ×"+s.craftBatch:s.craftBatch+"회 제작");
            put("kitPlanPage",!freight&&s.maxPlanRow>0?(touch?"위아래로 밀기":"휠로 목록 스크롤"):"");
            $("colorNext").hidden=$("colorPrev").hidden=!s.colorPage;
            put("stationTitle",s.chestMode&&!s.planCount?"빈 상자":s.stationLabel+(s.colorPage?"　색 선택":""));
            planCells.forEach((b,i)=>{
                const id=s["makeKind"+i];
                b.hidden=id<0;
                if(b.hidden)return;
                if(b.dataset.recipe!==String(id)){
                    b.dataset.recipe=String(id);
                    b.innerHTML="<b>"+iconFor(id,s["makeArt"+i])+"<strong></strong></b><span></span>";
                }
                b.firstElementChild.lastElementChild.textContent=s["makeName"+i];
                b.lastElementChild.textContent=s["makeCost"+i];
                b.classList.toggle("ready",!!s["makeOk"+i]);
            });
        }
    }
    const bookButton=$("questBook");
    let pressTimer=0,bookCursor=false,journalKey="",journalPage=-1;
    function cancelBook(){
        clearTimeout(pressTimer);
        pressTimer=0;
        bookButton.classList.remove("holding");
    }
    bookButton.onpointerdown=e=>{
        if(e.button>0||pressTimer||s.chapter!==14)return;
        e.preventDefault();e.stopPropagation();
        bookButton.setPointerCapture?.(e.pointerId);
        bookButton.classList.add("holding");
        pressTimer=setTimeout(()=>{
            cancelBook();
            if(s.hasGuide&&!s.questOpen&&!s.bagOpen&&!s.mapOpen)pressed.add("KeyK");
        },500);
    };
    bookButton.onpointerup=e=>{
        if(!pressTimer)return;
        e.preventDefault();e.stopPropagation();
        cancelBook();pressed.add("QuestToggle");
    };
    bookButton.onpointercancel=bookButton.onlostpointercapture=cancelBook;
    bookButton.oncontextmenu=e=>e.preventDefault();
    bookButton.onclick=e=>{if(e.detail===0&&s.chapter===14)pressed.add("QuestToggle");};
    function journalButton(id,press){
        // Scrolling the list may still have momentum when the header is tapped.
        const el=$(id);
        el.onpointerdown=e=>{
            if(!touch||e.button>0)return;
            e.preventDefault();e.stopPropagation();press();
        };
        el.onclick=e=>{if(!touch||!e?.detail)press();};
    }
    journalButton("questClose",()=>{pressed.add("Close");if(!touch)grab();});
    if(!touch){
        document.addEventListener("keydown",e=>{
            if(!e.code.startsWith("Alt")||e.repeat||!s.hasGuide||s.chapter!==14||s.questOpen||s.bagOpen||s.palette||s.mapOpen||!document.pointerLockElement)return;
            e.preventDefault();bookCursor=true;document.exitPointerLock?.();
        });
        document.addEventListener("keyup",e=>{
            if(bookCursor&&e.code.startsWith("Alt")){
                bookCursor=false;
                if(!s.questOpen&&!s.bagOpen&&!s.palette&&!s.mapOpen)grab();
            }
        });
    }
    $("kitTowns").onclick=()=>{if(s.townCount)pressed.add("KeyK");};
    journalButton("townPageNext",()=>{wheel=-1;});
    journalButton("townPagePrev",()=>{wheel=1;});
    $("questPanel").onwheel=e=>{
        if(!s.townCount||!s.questOpen)return;
        const list=$("questList");
        if(list.scrollHeight>list.clientHeight&&list.contains(e.target))return;
        e.preventDefault();wheel=-Math.sign(e.deltaY);
    };
    function storyHUD(){
        const dialog=!!s.storyScene,battle=!!s.bossPhase&&!dialog;
        $("hud").classList.toggle("taleCinema",dialog);
        $("hud").classList.toggle("taleFight",battle);
        $("townDialog").hidden=!dialog;$("dragonHUD").hidden=!battle;
        if(dialog){
            put("townSpeaker",s.lineName);
            put("townWords",s.line2);
            put("townNote",s.lineNote);
            put("townAdvance",touch?"다음 ›":s.storyScene===1?"E   대화 계속　　 우클릭   닫기":"E   다음　　 K   건너뛰기");
            put("townReward",s.storyScene===2||s.storyScene===3?"블록 목걸이 조각　"+s.shardCount+" / 300":"");
        }
        if(battle){
            put("dragonName","우주 드래곤   /   "+s.bossPhase+"단계");
            put("dragonLife",s.bossLife+" / "+s.bossMax);
            $("dragonTrack").style.width=(100*s.bossLife/s.bossMax)+"%";
            $("dragonHUD").classList.toggle("warning",!!s.bossWarning);
            $("dragonHUD").classList.toggle("hit",!!s.bossHit);
            const pending=s.bossTime>0;
            put("dragonTell",pending?s.bossHint:"다음 공격 준비 중");
            put("dragonTimer",pending?(Math.ceil(s.bossTime*10-1e-5)/10).toFixed(1)+"초":"");
            put("dragonKeys",s.bossWarning?"위험! 공격 범위를 벗어나세요":touch?"왼쪽 스틱으로 회피　발사 버튼을 밀어 조준":"WASD 회피　 마우스 조준　 좌클릭 발사");
            put("pilotHealth","HP "+Math.ceil(s.health));
            $("dragonHUD").classList.toggle("critical",s.health<30);
            $("lifeTrack").style.width=s.health+"%";
        }
        const badge=$("lawBadge");
        badge.hidden=!s.voyage||!s.bounty||!!(dialog||battle||s.questOpen||s.bagOpen||s.mapOpen||s.palette||s.space);
        if(!badge.hidden){
            badge.classList.toggle("pursuit",!!s.policeStars);
            badge.classList.toggle("caution",!!s.policeCaution);
            badge.classList.toggle("low",!!s.meterVisible);
            put("lawRank",s.policeStars?"★ ×"+s.policeStars+"  경찰 레이드":"");
            put("lawStatus",s.policeStatus);
            put("hunterLabel",s.hunterStatus||"");
            put("lawBounty","현상금 "+s.bounty.toLocaleString("ko-KR"));
        }
        $("townAction").hidden=!s.voyage||!!(dialog||battle||s.questOpen||s.bagOpen||s.mapOpen||s.palette)||!(s.riftLabel||s.townAction);
        const takeover=s.takeWarning||s.takeProgress||0;
        const townAction=$("townAction");
        townAction.classList.toggle("underThreat",!!s.takeWarning);
        townAction.classList.toggle("switching",takeover>0);
        if(takeover)townAction.style.setProperty("--hold",String(takeover/100));
        if(!townAction.hidden)put("townAction",s.riftLabel?touchHint(s.riftLabel):touchHint(s.townAction));
        $("townGoal").hidden=!s.townGoal||s.questFolded||s.space||s.chapter<14;
        if(!$("townGoal").hidden)put("townGoal",s.townGoal);
        $("kitTowns").hidden=!s.voyage;
        if(s.bagOpen&&s.voyage){
            const compact=touch&&globalThis.innerWidth<760;
            put("bagPendant",compact?"조각 "+s.shardCount+"/300　마을 "+s.townCount+"　코인 "+(s.blockCoins||0).toLocaleString("ko-KR"):"블록 목걸이 조각  "+s.shardCount+" / 300　 ·　마을 "+s.townCount+"  ›");
            put("bagSources","블록 코인  "+(s.blockCoins||0).toLocaleString("ko-KR")+(s.shardCount?"　·　"+s.shardList:""));
        }
    }
    function questHUD(view){
        const full=!!s.questOpen,show=s.hasGuide&&!(touch&&s.skyRide)&&!s.bagOpen&&!s.mapOpen&&!s.palette&&!full&&!(s.zoom>.5);
        $("hud").classList.toggle("journalOpen",full);
        $("questCard").hidden=!show;
        $("questPanel").hidden=!full;
        if(!full){journalKey="";journalPage=-1;}
        const pin=$("trailPin");
        pin.hidden=!show||!view.trailPin?.length||!!s.storyScene;
        if(!pin.hidden){
            const [x,y,dir]=view.trailPin;
            pin.style.left=x*100+"%";pin.style.top=y*100+"%";
            pin.classList.toggle("pointDown",dir===1);
            put("trailPin",(dir<0?"◀  ":"")+s.trailLabel+(dir===2?"  ▶":""));
        }
        $("playLine").hidden=!(show&&s.speech&&s.chapter===14&&!s.swim&&!s.pain);
        if(!show)cancelBook();
        if(!s.hasGuide){bookCursor=false;return;}
        if(show){
            $("questBody").hidden=!!s.questFolded;
            bookButton.setAttribute("aria-expanded",String(!s.questFolded));
            bookButton.title=(s.questFolded?"펼치기":"접기")+" · 길게 누르면 전체 퀘스트";
            put("questTitle",s.questTitle);
            put("questAmount",s.questGoal>1?s.questNow+" / "+s.questGoal:"");
            put("questHint",s.questHint);
            put("questKeys",touch?"길게 눌러 전체 보기":"Alt + 클릭  접기　 K  전체 보기");
            if(!$("playLine").hidden){
                put("speechText",s.speech);
                $("playLine").style.opacity=String(Math.min(1,(s.speechAge+1)/10,(182-s.speechAge)/18));
            }
        }
        if(full){
            const id=[s.questIndex,s.questCount,s.questNow,s.townPage,s.townCount,s.shardCount,s.jobsActive,s.trailRow].join("/");
            if(journalKey===id)return;
            journalKey=id;
            $("townPagePrev").hidden=$("townPageNext").hidden=!s.townCount;
            const village=s.townPage>=0;
            put("journalTitle",village?s.townTitle:"불시착 가이드");
            put("townPageNext",village?(s.townPage+1)+" / "+s.townCount+"  ›":"마을  ›");
            $("questList").classList.toggle("townList",village);
            if(village){
                put("questTally","조각 "+s.shardCount+" / 300");
                $("questTrack").style.width=s.shardCount/3+"%";
                const list=$("questList");
                const firstView=journalPage!==s.townPage;
                const previousTop=firstView?0:list.scrollTop;
                journalPage=s.townPage;
                list.replaceChildren();
                for(let i=0;i<8;i++){
                    const li=document.createElement("li"),status=s["townStep"+i];
                    li.className=status==="완료"?"done":status==="진행 중"||status==="보상 받기"?"current":"";
                    li.innerHTML="<i></i><div><b></b><small></small></div><span></span>";
                    li.querySelector("i").textContent=status;
                    li.querySelector("b").textContent=s["townWho"+i];
                    li.querySelector("small").textContent=s["townWhat"+i];
                    li.querySelector("span").textContent=s["townPay"+i];
                    if(status!=="잠김"&&status!=="완료"){
                        const pinned=s.trailRow===i;
                        const track=document.createElement("button");
                        track.textContent=pinned?"추적 중":"추적";
                        track.setAttribute("aria-pressed",String(pinned));
                        track.setAttribute("aria-label",s["townWho"+i]+(pinned?" 추적 해제":" 추적"));
                        track.title=touch?track.getAttribute("aria-label"):(i+1)+"  "+track.getAttribute("aria-label");
                        li.classList.add("trackable");li.classList.toggle("tracked",pinned);
                        li.appendChild(track);
                        li.onclick=e=>{e.stopPropagation();hover=240+i;pressed.add("LMB");};
                    }
                    list.appendChild(li);
                }
                const tracked=firstView&&list.querySelector(".tracked");
                list.scrollTop=tracked?Math.max(0,tracked.offsetTop-list.clientHeight*.25):previousTop;
                return;
            }
            journalPage=-1;
            put("questTally",s.questIndex+" / "+s.questCount+" 완료");
            $("questTrack").style.width=s.questIndex/s.questCount*100+"%";
            const list=$("questList");
            list.replaceChildren();
            view.questList.forEach(([title,hint],i)=>{
                const row=document.createElement("li"),now=i===s.questIndex,done=i<s.questIndex;
                row.className=now?"current":done?"done":"";
                row.innerHTML="<i></i><div><b></b><small></small></div><span></span>";
                row.querySelector("i").textContent=done?"✓":String(i+1).padStart(2,"0");
                row.querySelector("b").textContent=title;
                row.querySelector("small").textContent=hint;
                row.querySelector("span").textContent=now?(s.questGoal>1?s.questNow+" / "+s.questGoal:"진행 중"):"";
                list.appendChild(row);
            });
            const active=list.querySelector(".current");
            if(active)list.scrollTop=active.offsetTop+active.offsetHeight<=list.clientHeight?0:Math.max(0,active.offsetTop-list.clientHeight*.35);
        }else journalKey="";
    }
    function damageHUD(yaw){
        const dial=$("damageDial"),arcs=s.damageArcs;
        dial.hidden=!arcs?.length||s.bagOpen||s.mapOpen||s.palette||s.questOpen||s.storyScene||s.bossPhase;
        if(dial.hidden)return;
        const groups=dial.firstElementChild.children;
        for(let i=0;i<groups.length;i++){
            const node=groups[i],cue=arcs[i];
            node.style.display=cue&&cue[4]>.07?"":"none";
            if(!cue||cue[4]<=.07)continue;
            const [bearing,r,span,width,alpha]=cue;
            // The bearing stays in the world when the player turns after a hit.
            node.setAttribute("transform","rotate("+(bearing+yaw)+")");
            node.style.opacity=alpha;
            const angle=span*Math.PI/180,x=Math.sin(angle)*r,y=-Math.cos(angle)*r;
            const d="M"+(-x)+" "+y+" A"+r+" "+r+" 0 0 1 "+x+" "+y;
            const [outline,arc,border,tip]=node.children;
            outline.setAttribute("d",d);outline.setAttribute("stroke-width",width+3);
            arc.setAttribute("d",d);arc.setAttribute("stroke-width",width);
            const arrow=alpha>.32?"M-11 "+(-r-9)+" L0 "+(-r-17)+" 11 "+(-r-9):"";
            border.setAttribute("d",arrow);tip.setAttribute("d",arrow);
            tip.setAttribute("stroke",alpha>.7?"#fff1d3":"#ff422a");
        }
    }
    function kitHUD(notice){
        const pain=s.pain||0;
        $("painRim").hidden=$("lossValue").hidden=pain<=0||s.bagOpen||s.mapOpen||s.palette||s.questOpen;
        if(pain>0){
            $("painRim").style.opacity=pain;
            $("lossValue").style.transform="translate(-50%,"+(-1.5+1.5*pain)+"vh)";
            $("lossValue").style.bottom=s.swim?"29vh":"21.7vh";
            $("lossValue").style.opacity=Math.min(1,3*pain);
            put("lossValue",(s.damageCause?s.damageCause+"  ":"")+"−"+Math.max(1,Math.round(s.loss)));
        }
        const sights=!!(touch&&s.tool==="gun"&&s.zoom>.5&&!s.driver&&!s.carried&&!s.bagOpen);
        $("kitHud").classList.toggle("sightVitals",sights);
        $("kitHud").hidden=!!(s.mapOpen||s.palette||(s.zoom>.5&&!sights));
        if(cancelListPress&&(!s.bagOpen||$("kitHud").hidden))cancelListPress();
        if(touch){
            const button=$("kitView");
            button.hidden=!!(sights||$("kitHud").hidden||s.bagOpen||s.driver||s.carried||s.skyRide||s.storyScene||s.questOpen);
            const first=!!s.firstPerson;
            if(button.getAttribute("aria-pressed")!==String(first)){
                button.setAttribute("aria-pressed",String(first));
                symbol(button,"camera",first?"3인칭 시점으로 전환":"1인칭 시점으로 전환");
            }
        }
        if($("kitHud").hidden)return;
        $("kitTouch").hidden=!touch||sights||!!(s.bagOpen||s.skyRide||s.driver||s.carried);
        $("kitBag").hidden=!s.bagOpen;
        $("timeDepth").hidden=!s.voyage||s.bagOpen||s.jetFlight;
        const drive=$("driveReadout");
        drive.hidden=!s.driveMode||s.jetFlight||s.bagOpen||s.questOpen||s.storyScene||s.bossPhase;
        if(!drive.hidden){
            drive.classList.toggle("diving",!!s.submarine);
            put("driveSpeed",String(Math.round(s.speed*3.6)));
            put("driveStatus",s.driveStatus);
            put("driveExtra",touchHint(s.driveExtra));
            if(drive.getAttribute("data-ink")!==String(s.driveAccent))drive.setAttribute("data-ink",String(s.driveAccent));
            $("driveLoad").style.transform="scaleX("+s.driveLoad+")";
        }
        $("hud").classList.toggle("inOrbit",!!s.space);
        $("jetReadout").hidden=!s.jetFlight||s.bagOpen;
        $("starSight").hidden=!s.space||s.gunAiming;
        $("routeInfo").hidden=!s.space||!s.navTitle||s.gunAiming;
        if(s.jetFlight){
            const height=s.altitude>=10000?Math.round(s.altitude/1000)+" km":Math.round(s.altitude)+" m";
            // Flight messages share the stage line instead of hiding behind it.
            const warning=s.warning?"　분리 위험 "+s.warning:"";
            put("jetStage",touchHint(notice||s.flightLabel)+warning);
            $("jetStage").classList.toggle("warning",!!(s.warning||notice));
            put("jetHeight","고도 "+height);
            put("jetSpeed",Math.round(s.flightSpeed)+" m/s");
            put("jetPitch","기수 "+Math.round(s.jetPitch)+"°");
            put("jetFuel","연료 "+Number(s.reactorFuel).toFixed(1));
            $("jetPower").hidden=!s.meterVisible;
            if(s.meterVisible)put("jetPower","배터리 "+s.meterCharge.toFixed(1)+"%");
            put("jetScan",s.space?[s.navTargets,touchHint(s.dockLabel)].filter(Boolean).join("   ·   "):"");
            if(s.space){
                put("routeTitle",s.navTitle);
                const action=touch?routeAction():"";
                $("navAction").hidden=!action;
                if(action)put("navAction",action);
                const hint=action?s.navHint.split("E ")[0].trim().replace(/·$/,"").trim():s.navHint;
                put("routeHint",touchHint(hint));
                $("routeInfo").classList.toggle("locked",s.route>=0);
                $("routeTrack").hidden=s.route<0;
                $("routeTrack").firstElementChild.style.width=(s.routeProgress*100)+"%";
            }
        }
        $("swimMeter").hidden=!s.voyage||!s.swim||s.bagOpen;
        if(s.voyage){
            const period=s.dusk?"밤":s.skyGlow>.5?(s.skyEast>0?"새벽":"노을"):"낮";
            put("timeDepth",s.clockText+"　"+(s.waterInfo||(s.depth>0?"지하 "+s.depth+" m":period)));
            if(s.swim){
                const p=s.waterPressure||0;
                put("swimLabel",s.ascendNow?(p?"즉시 부상":"탈진 주의"):p?(p/10).toFixed(1)+" bar":"수영");
                put("swimValue",Math.round(s.breath)+"%");
                $("swimLeft").style.width=Math.max(0,s.breath)+"%";
                $("swimMeter").style.color=s.ascendNow?"#ff8064":p>=28?"#ffc75b":"#77ecea";
            }
        }
        $("kitHealth").hidden=!!s.bagOpen;
        barCells.forEach((b,i)=>fillCell(b,i,true));
        if(s.bagOpen){
            updateCraft();
            put("bagCaption",s.shelf?"전체 부품　 /　 "+s["shelfName"+s.shelfGroup]+"　"+s.shelfTotal:"인벤토리");
            $("armorSlot").hidden=!!s.shelf;
            if(!s.shelf){
                const durability=touch&&s.armorTier?Math.ceil(s.armorHP-.0001)+"/"+s.armorMax+" · ":"";
                put("armorSlot",s.armorTier?s.armorTier+"급 "+durability+(s.voyage?"해제":"변경"):s.voyage?"방어구 착용":"방어구 변경");
                $("armorSlot").setAttribute("title",s.armorLabel||"보유 중인 최고 등급 장착");
            }
            $("shelfTabs").hidden=!s.shelf;
            const chestOpen=!!(s.voyage&&s.workshop&&s.chestMode);
            $("kitPage").hidden=!!s.shelf||chestOpen||!!s.dropReady;
            $("dropTools").hidden=!s.dropReady;
            if(s.dropReady){
                put("dropHint",touch&&s.dropHint==="물품 내려놓기"?"길게 눌러 상세 보기 · 내려놓기 수량":s.dropHint);
                $("dropCoins").disabled=!s.discardQty||!s.blockCoins;
                $("kitGrid").classList.toggle("discarding",!!s.discardQty);
                for(let i=0;i<3;++i)$(dropKeys[i]).setAttribute("aria-pressed",String(s.discardQty===[1,10,-1][i]));
            }else $("kitGrid").classList.remove("discarding");
            $("chestTools").hidden=!chestOpen;
            if(s.shelf)Array.from($("shelfTabs").children).forEach((tab,i)=>{
                tab.textContent=s["shelfName"+i];
                tab.setAttribute("aria-pressed",String(s.shelfGroup===i));
            });
            scrollRail("kitGrid",s.bagPage,s.bagPages-1,4);
            put("kitPage",(s.focusSlot+1)+"번 칸에 넣을 아이템 선택"+(s.bagPages>1?(touch?"　·　위아래로 밀기":"　·　휠로 스크롤"):""));
            if(s.workshop&&s.batchStation)put("kitPage",s.planCount===0?"필터를 끄거나 수량을 바꿔 보세요":"레시피 "+s.planCount+"개　·　"+(touch?"밀어서 탐색":"휠로 스크롤")+"　·　선택 시 "+s.craftBatch+"회 제작");
            if(s.workshop&&s.craftNote)put("kitPage",s.craftNote);
            bagCells.forEach((b,i)=>{b.hidden=!!s.voyage&&i>=16;if(!b.hidden)fillCell(b,i,false);});
        }
        const h=$("kitHealth"),m=$("kitMeter");
        h.querySelector("b").textContent=Math.ceil(s.health);
        h.querySelector("em").style.width=s.health+"%";
        h.querySelector("em").style.background=s.health<28?"#ff7160":"#55edd5";
        h.style.setProperty("--lossTail",s.lossTail>0?(s.health+s.lossTail)+"%":"0%");
        $("armorStrip").hidden=!s.armorTier;
        if(s.armorTier){
            put("armorStrip",s.armorTier+"급 "+Math.ceil(s.armorHP-.0001));
            $("armorStrip").style.setProperty("--protection",100*s.armorHP/s.armorMax+"%");
            $("armorStrip").style.setProperty("--shield",s.armorHP<=0?"#ff9971":s.armorDelay?"#ffc978":"#7cdcff");
        }
        const food=$("kitFood");
        food.hidden=!s.voyage||s.aimThrow||s.driver;
        if(!food.hidden){
            food.querySelector("span").textContent=Math.ceil(s.hunger);
            food.querySelector("em").style.width=s.hunger+"%";
            food.querySelector("em").style.background=s.hunger<20?"#ff7059":"#ffbf3e";
        }
        h.querySelector("strong").textContent=s.aimThrow?"투척  "+Math.round(100*s.throwPower)+"%":s.driver?"":s.tool==="gun"?s.gunName+"　"+s.ammo+" / "+s.magazine:s.mode;
        m.hidden=!s.meterVisible||s.bagOpen||s.jetFlight;
        if(!m.hidden){
            m.querySelector("span").textContent="배터리　 "+s.meterCharge.toFixed(1)+"%";
            m.querySelector("em").style.width=s.meterCharge+"%";
        }
    }
    function update(view){
        const cinematic=view.state.voyage&&view.state.chapter<14;
        const before=!!s.palette,wasOpen=s.bagOpen||s.questOpen||s.mapOpen;
        s=view.state;
        $("hud").classList.toggle("storyMode",!!cinematic);
        // Loading a cutscene from inventory must leave the skip controls accessible.
        $("hud").classList.toggle("bigMap",!cinematic&&!!s.mapOpen);
        $("hud").classList.toggle("bagOpen",!cinematic&&!!s.bagOpen);
        $("hud").classList.toggle("dialogMode",!!s.storyScene);
        $("voyageHud").hidden=!cinematic;
        const reloading=s.tool==="gun"&&s.reload&&!s.driver&&!s.carried&&!s.bagOpen&&!s.questOpen&&!s.palette&&
            !s.mapOpen&&!s.storyScene&&!s.bossPhase&&!cinematic;
        $("reloadMeter").hidden=!reloading;
        if(reloading){
            put("reloadTime","재장전　"+s.reloadClock);
            $("reloadMeter").querySelector("i").style.transform="scaleX("+s.reloadProgress+")";
        }
        questHUD(view);storyHUD();
        const shout=$("guardCall");
        shout.hidden=!view.guardCall?.length;
        if(!shout.hidden){
            const [x,y,line]=view.guardCall;
            shout.style.left="clamp(7em,"+x*100+"%,100% - 7em)";
            shout.style.top=y*100+"%";put("guardCall",line);
        }
        if((s.bagOpen||s.questOpen||s.mapOpen)&&!wasOpen){keys.clear();$("relock").hidden=true;if(!touch)document.exitPointerLock?.();}
        if(wasOpen&&!s.bagOpen&&!s.questOpen&&!s.mapOpen&&!bookCursor&&!touch)grab();
        if(cinematic){if(touch)touchKeys();voyageHUD();return;}
        const notice=performance.now()<until?toast:s.tool==="gun"&&s.zoom>.1?"":s.pickup||view.message||"";
        $("status").hidden=!!s.jetFlight;
        kitHUD(notice);
        damageHUD(view.look?.[1]||0);
        drawRaidPins(view);
        drawRaidMap(view.raidMap);
        if(before!==!!s.palette){
            $("parts").hidden=!s.palette;closing=false;
            const guns=s.tool==="gun";
            $("parts").querySelector("b").textContent=guns?"블록 무기고":"부품 작업대";
            $("recipes").hidden=guns;
            $("fullShelf").hidden=guns;
            stickyButton.textContent="끈적이 "+(s.sticky?"ON":"OFF")+"    ·    T";
            stickyButton.setAttribute("aria-pressed",String(!!s.sticky));
            $("armory").hidden=!guns;
            if(touch)$("paintRow").hidden=guns;
            for(const [i,b] of [...$("armory").children].entries())b.setAttribute("aria-pressed",String(i===s.gun));
            if(touch&&s.palette&&!guns){
                swatch=-1;
                chooseRecipe(Math.max(0,recipes.indexOf(s.part)));
                $("recipes").scrollTop=0;
            }
            if(s.palette){keys.clear();$("relock").hidden=true;if(!touch)document.exitPointerLock?.();}
        }
        if(touch)touchKeys();
        const wire=s.tool==="wire",held=!!s.carried,seat=!!s.driver;
        const valid=s.building?s.canFit:held?s.placementValid:s.hammerValid;
        const armed=s.tool==="gun"&&!seat&&!held;
        $("scopeLens").hidden=!armed||s.sight!=="scope"||!s.zoom||s.palette;
        $("scopeLens").style.opacity=s.zoom;
        $("raidHud").hidden=!s.raidWave||s.palette;
        put("raidLevel","×"+s.raidWave);
        put("raidStatus",s.raidNext?"다음 부대  "+s.raidNext+"초":"남은 병정  "+(s.soldiers+s.raidReserve)+"명");
        put("raidKills","누적 처치  "+s.raidKills+"명");
        const best="×"+s.raidBestWave+"   ·   "+s.raidBestKills+"명";
        $("raidResult").hidden=!s.raidReport||s.palette||seat||held||s.zoom>.1;
        $("raidNew").hidden=!s.raidRecord;
        put("raidReached","×"+s.raidLastWave);
        put("raidTotal",s.raidLastKills+"명");
        put("raidPersonal",best);
        $("raidTimer").style.transform="scaleX("+s.raidReport/600+")";
        $("raidBest").hidden=!s.raidBestWave||!s.raidNearby||s.raidWave||s.raidReport||s.palette||seat||held||s.zoom>.1;
        put("raidBest","최고 기록   "+best);
        $("raidPrompt").hidden=!s.raidNearby||s.raidReport||s.palette||seat||held||s.zoom>.1||(s.raidWave&&!s.canRaid);
        put("raidPrompt",s.canRaid?(touch?"전원 버튼":"E")+"   레이드 "+(s.raidWave?"종료":"시작"):"황금별에 다가가세요");
        $("hud").classList.toggle("armed",armed);
        $("hud").classList.toggle("aiming",armed&&s.zoom>.52);
        $("aim").classList.toggle("mountSight",!!s.gunAiming);
        $("aim").hidden=(seat&&!s.gunAiming)||s.palette||(armed&&s.zoom>.52&&s.sight!=="scope");
        $("aim").style.setProperty("--gap",s.gunAiming?"3.8vh":armed?((s.aimGap+3)*200/810)+"vh":"1.7em");
        $("armorImpact").hidden=!s.armorHitTier||s.bagOpen||s.palette||s.mapOpen;
        if(s.armorHitTier){
            put("armorImpact",s.armorHitText);
            $("armorImpact").classList.toggle("broken",!s.armorHitLeft);
        }
        const marker=$("hitMarker");
        marker.style.display=s.hitMark&&(!seat||s.gunAiming)&&!s.palette?"block":"none";
        if(s.hitMark&&(!seat||s.gunAiming)&&!s.palette){
            const stroke=(path,inner,outer,width)=>{
                let d="";
                for(const x of [-1,1])for(const y of [-1,1])d+="M"+x*inner+" "+y*inner+" L"+x*outer+" "+y*outer;
                path.setAttribute("d",d);
                path.setAttribute("stroke-width",width);
            };
            const [outline,hits,edge,tips]=marker.children;
            hits.setAttribute("stroke",s.hitType==="block"?"#f9fbfc":"#ff2731");
            stroke(outline,s.hitInner,s.hitOuter,s.hitWidth+2.4);
            stroke(hits,s.hitInner,s.hitOuter,s.hitWidth);
            edge.style.display=tips.style.display=s.hitType==="kill"?"block":"none";
            if(s.hitType==="kill"){
                stroke(edge,s.hitOuter+3,s.hitOuter+6,s.hitWidth);
                stroke(tips,s.hitOuter+3,s.hitOuter+6,s.hitWidth*.62);
            }
        }
        $("aim").style.color=s.gunAiming?"#71ffe0":wire?"#ffd162":held||s.hammerPreview?valid?"#71ffe0":"#ff634c":"white";
        put("danger",s.warning?"분리 위험 "+s.warning+"   ·   망치로 수리":"");
        const source=s.source,port=s.wirePort;
        let prompt=!port?source?"다음 단자를 조준하세요":s.wireAim?"":"첫 번째 단자를 조준하세요":!source?s.target+"  ·  시작 단자 선택":port===source?"같은 단자 선택 시 취소":s.wireLinked?"이미 연결됨":s.target+"  ·  연결";
        if(s.wireAim)prompt+=(prompt?"\n":"")+(touch?"제거 버튼":"우클릭")+"  ·  전선 제거";
        put("wireText",touch?(wire?(s.wireAim?"전선 제거":source?"다음 단자 선택":"첫 단자 선택"):""):wire?prompt:!held&&s.wireAim?"전선  ·  E / Delete 분리":"");
        put("notice",touchHint(notice));
        let info="";
        if(!wire&&!seat&&!held&&s.target&&!s.palette&&!s.wireAim){
            info=s.target+"   내구도 "+Math.round(s.wear*100)+"%";
            if(s.load>0)info+="   하중 "+Math.round(s.load*100)+"%";
            if(s.targetRated>0)info+="   생산 "+s.targetOutput.toFixed(2)+" / "+s.targetRated.toFixed(2);
            if(s.fusion||s.uranium)info+="   우라늄 "+s.fuel.toFixed(1)+(s.fusion?" / 120    E 충전":"");
            else if(s.fuel>0)info+="   연료 "+s.fuel.toFixed(1);
        }
        if(touch&&info)info=s.fusion?s.target+"   우라늄 "+s.fuel.toFixed(1)+"   "+s.targetOutput.toFixed(1)+" / 160":s.target+"  ·  "+Math.ceil(s.wear*100)+"%";
        if(s.combatTarget&&!s.palette)info=s.combatTarget+"   "+Math.ceil(s.combatHP*100)+"%";
        $("targetInfo").classList.toggle("raidTarget",!!(s.raidWave&&s.combatTarget));
        if(s.opening&&!wire&&!held&&!seat&&!s.palette)info=s.target+"    E "+(s.opened?"닫기":"열기");
        if(s.tool==="join"&&!seat&&!held&&!s.palette)info=(s.target?s.target+"    ":"")+s.joinHint;
        if(s.targetVoxel||s.tool==="part")info=s.mining>0?s.target+"　"+Math.ceil((1-s.mining)*100)+"%":"";
        if(s.worldAction&&s.mining<=0&&!seat&&!held)info=touch?s.worldAction.replace("E  ·  ","").replace("E 회수","회수").replace("Z 회전","회전"):s.worldAction;
        const showLine=!!s.linePanel&&!(touch&&s.skyRide)&&!seat&&!held&&!s.mapOpen&&!s.bagOpen&&!s.palette&&!s.questOpen&&!s.storyScene&&!s.bossPhase;
        $("linePanel").hidden=!showLine;
        if(showLine){
            const panel=$("linePanel");
            if(panel.dataset.level!==String(s.lineLevel))panel.dataset.level=s.lineLevel;
            const wear=s.mining>0&&!s.linePreview?"　"+Math.ceil((1-s.mining)*100)+"%":"";
            put("lineTitle",s.lineTitle+wear);put("lineDetail",s.lineDetail);put("lineHelp",touchHint(s.lineHelp));
            put("lineKeys",!s.machineAim||s.linePreview||touch?"":(s.benchAim?"우클릭 열기　":"")+(s.takeGoods?"E 회수　Z 회전":"Z 회전"));
            $("lineTrack").hidden=!!s.linePreview;
            $("lineTrack").firstElementChild.style.transform="scaleX("+s.lineProgress+")";
        }
        const blocked=s.planIssue&&!s.decorAction&&!showLine&&!seat&&!held&&!s.combatTarget&&s.mining<=0&&
            !s.mapOpen&&!s.bagOpen&&!s.palette&&!s.questOpen&&!s.storyScene;
        $("targetInfo").classList.toggle("planIssue",!!blocked);
        if(touch&&s.decorAction&&s.mining<=0&&!seat&&!held&&!blocked)info=s.worldAction.replace("  ·  E "," · ");
        const showCrop=s.cropGrowth>=0&&!blocked&&!showLine&&info===s.worldAction&&!!info;
        const tag=$("targetInfo");
        tag.classList.toggle("growing",showCrop);
        if(showCrop){
            tag.style.setProperty("--grown",Math.round(s.cropGrowth*1000)/10+"%");
            tag.style.setProperty("--crop-ink",s.cropPaused?"#ff925a":s.cropGrowth===1?"#ffc438":"#4ef4d6");
        }
        if(touch&&s.farmAction&&info===s.worldAction)info=info.replace("우클릭 · ","").replace("우클릭 ","");
        put("targetInfo",showLine||touch&&s.skyRide?"":touchHint(blocked?s.planIssue:info));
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
                const doc=JSON.parse(await chosen.text());
                if(doc.game!==key||!Array.isArray(doc.snapshot?.blocks?.parts))throw Error();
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
    return {update,read,open:()=>!!(s.bagOpen||s.mapOpen||s.questOpen||bookCursor)||!!s.palette||(touch&&!$("mapShade").hidden),closing:()=>closing,
        close:()=>{if(s.bagOpen||s.mapOpen||s.questOpen){pressed.add("Close");if(s.bagOpen||s.mapOpen)grab();}else if(bookCursor){bookCursor=false;grab();}else if(touch&&!$("mapShade").hidden)$("mapShade").hidden=true;else close();},lockHint,notify,save,load,setupSaves};
}
