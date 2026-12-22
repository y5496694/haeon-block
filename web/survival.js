// The dedicated room accepts inputs only. A full view is sent on join,
// then top-level patches with separate maps for blocks and HUD readings.
export function survivalRoom({$,game,run,touch,onReady,resetInput,grab,controls}){
    const local=["127.0.0.1","localhost"].includes(location.hostname)&&location.protocol==="http:";
    const localURL="http://127.0.0.1:8731/#multiplayer";
    const nameKey="haeon.explorer."+game.revision;
    let socket=null,ident="",timer,sequence=0,period=50,sent=0,lastView=null,current=null,previous=null;
    let arrival=0,action=null,slots=0,leaving=false,applied=-1,joined=false,lastPilot=null;
    const tags=new Map();
    $("testStart").insertAdjacentHTML("afterend",'<button id="crewStart" type="button">멀티 생존</button>');
    document.body.insertAdjacentHTML("beforeend",
        '<dialog id="crewDoor" class="crewDialog"><form id="joinForm">'+
        '<h2>멀티 생존</h2><p id="crewWhere"></p>'+
        '<label id="crewLabel">탐험가 이름<input id="crewName" required maxlength="12" autocomplete="off" placeholder="이름 입력"></label>'+
        '<p id="crewStatus" role="status"></p><div class="crewActions"><button type="button" id="crewDismiss">뒤로</button>'+
        '<button id="crewJoin">입장</button></div></form></dialog>'+
        '<dialog id="exchange" class="crewDialog"><form id="offerForm"><h2>탐험가 거래</h2>'+
        '<label class="tradePeer">거래 상대<select id="peerChoice" required></select></label>'+
        '<div class="crewFields"><label>보낼 물품<select id="cargoChoice" required></select></label>'+
        '<label>보낼 수량<input id="cargoQty" type="number" required min="1" value="1" step="1" inputmode="numeric"></label></div>'+
        '<label class="tradeSearch">받을 물품 찾기<input type="search" id="wantQuery" placeholder="예) 주괴, 방어구" autocomplete="off"></label>'+
        '<div class="crewFields"><label>받을 물품<select id="wantChoice" required></select></label>'+
        '<label>받을 수량<input id="cargoPrice" type="number" required min="0" max="100000000" step="1" value="0" inputmode="numeric"></label></div>'+
        '<p id="exchangeHelp"></p><div class="crewActions"><button type="button" id="closeTrade">취소</button>'+
        '<button id="sendTrade">제안 보내기</button></div></form></dialog>');
    $("hud").insertAdjacentHTML("beforeend",
        '<button id="crewBar" hidden></button><div id="crewLabels"></div>'+
        '<aside id="offerBox" hidden><strong id="offerFrom"></strong><div id="offerInfo"><span>받기<b id="offerTake"></b></span><span>보내기<b id="offerGive"></b></span></div>'+
        '<div class="crewActions"><button id="offerReject"></button><button id="offerAccept">수락 F7</button></div></aside>');
    $("resume").insertAdjacentHTML("afterend",'<button id="roomExit" hidden>서버에서 나가기</button>');
    const door=$("crewDoor"),trade=$("exchange"),status=$("crewStatus");
    function showDoor(){
        $("crewWhere").textContent=local?"같은 서버에 접속한 탐험가들과 월드를 공유합니다.":"먼저 ‘해온 블럭 - 멀티 서버’를 실행해 주세요.";
        $("crewLabel").hidden=!local;
        $("crewName").disabled=!local;
        $("crewJoin").disabled=false;
        $("crewJoin").textContent=local?"입장":"로컬 서버 열기";
        status.textContent=local?"같은 브라우저에서 같은 이름으로 돌아오면 이어집니다.":"서버 주소  127.0.0.1  /  8731";
        try{$("crewName").value=localStorage.getItem(nameKey)||"";}catch{}
        door.showModal();
    }
    $("crewStart").onclick=showDoor;
    $("crewDismiss").onclick=()=>door.close();
    door.onclose=()=>{if(!joined&&socket){socket.close();socket=null;}};
    window.addEventListener("pagehide",()=>{leaving=true;socket?.close(1000);});
    $("roomExit").onclick=()=>{leaving=true;socket?.close();location.href=location.pathname;};
    function receive(message){
        if(message.id){
            if(message.revision!==game.revision)throw Error("서버 버전이 다릅니다.");
            ident=message.id;slots=message.slots;period=1000/message.hz;
            try{
                const name=$("crewName").value.trim();
                localStorage.setItem(nameKey,name);
                localStorage.setItem(nameKey+"."+name,message.resume);
            }catch{}
            return;
        }
        if(!message.players?.[ident]||!message.view)throw Error("내 탐험가 정보가 없습니다.");
        const v=message.view;
        if(message.base!==undefined){
            if(!lastView||message.base!==lastView.frame)throw Error("월드 정보를 다시 받아야 합니다.");
            const blocks={...lastView.blocks,...v.blocks};
            if(message.partUpdates){
                blocks.parts=blocks.parts.slice();
                for(const [index,part] of message.partUpdates){
                    if(!Number.isInteger(index)||index<0||index>=blocks.parts.length)throw Error("블록 정보가 맞지 않습니다.");
                    blocks.parts[index]=part;
                }
            }
            message.view={...lastView,...v,state:{...lastView.state,...v.state},blocks};
        }
        lastView=message.view;
        previous=current;current=message;arrival=performance.now();
        if(!joined){
            joined=true;clearTimeout(timer);door.close();
            $("hud").classList.add("inCrew");
            $("crewBar").hidden=false;
            for(const key of ["save","load","reset","switchMap"])$(key).hidden=true;
            $("roomExit").hidden=false;
            $("heading").textContent="멀티 생존 · 서버 자동 저장";
            onReady(slots,message.players[ident].look);
        }
    }
    $("joinForm").onsubmit=e=>{
        e.preventDefault();
        if(!local){location.assign(localURL);return;}
        const name=$("crewName").value.trim();
        if(!/^[\p{L}\p{N}_ -]{1,12}$/u.test(name)){status.textContent="이름은 한글, 영문 또는 숫자 등 12자 이내로 입력해 주세요.";return;}
        let token="";
        try{token=localStorage.getItem(nameKey+"."+name)||"";}catch{}
        $("crewJoin").disabled=true;
        status.textContent="지형을 불러오는 중";
        const ws=socket=new WebSocket("ws://"+location.host+"/room?updates=1");
        timer=setTimeout(()=>{if(socket===ws&&!joined)ws.close();},12000);
        ws.onopen=()=>ws.send(JSON.stringify({join:name,resume:token,revision:game.revision}));
        ws.onmessage=e=>{
            if(socket!==ws)return;
            try{receive(JSON.parse(e.data));}catch(error){console.warn(error);ws.close();}
        };
        ws.onclose=e=>{
            if(socket!==ws)return;
            clearTimeout(timer);$("crewJoin").disabled=false;
            if(leaving)return;
            if(!joined){
                status.textContent=e.code===4001?"이미 접속한 탐험가이거나 방이 가득 찼습니다.":e.code===4002?"서버와 게임 버전을 확인해 주세요.":"서버 연결 실패 · 서버를 켜고 다시 시도해 주세요.";
                return;
            }
            resetInput();
            if(trade.open)trade.close();
            $("crewBar").hidden=false;
            $("crewBar").textContent="연결 끊김 · 재접속";
            $("crewBar").onclick=()=>location.replace(location.pathname+"?join=1");
            $("offerBox").hidden=true;document.exitPointerLock?.();
        };
    };
    function peer(id){return current?.players?.[id]?.name||"탐험가";}
    function distance(a,b){return Math.hypot(...a.map((x,i)=>x-b[i]));}
    const coins=-2,limit=100000000;
    const partner=$("peerChoice"),cargo=$("cargoChoice"),request=$("wantChoice");
    const qty=$("cargoQty"),price=$("cargoPrice"),search=$("wantQuery");
    const count=n=>n.toLocaleString("ko-KR");
    let names,peerList="",stockList="",offerPress=null;
    function available(kind){
        if(kind===coins)return lastView.state.blockCoins||0;
        return lastView.ui.goods?.find(row=>row[0]===kind)?.[2]||0;
    }
    function filterRequests(){
        const query=search.value.trim().replaceAll(" ",""),selected=request.value;
        const options=[];
        function match(label,k){
            if(!query||label.replaceAll(" ","").includes(query))options.push(new Option(label,k));
        }
        match("블록 코인",coins);
        names.forEach(match);
        request.replaceChildren(...options);
        if(selected&&options.some(o=>o.value===selected))request.value=selected;
        else if(query&&options.length>1)request.selectedIndex=-1;
        if(query&&request.value&&+price.value===0)price.value=1;
        updateCost();
    }
    function updateCost(){
        const n=available(+cargo.value),q=qty.valueAsNumber,p=price.valueAsNumber;
        if(+qty.max!==n)qty.max=n;
        const invalid=!partner.value?"상대에게 6m 이내로 다가가 거래 상대를 고르세요.":
            !cargo.value?"보낼 물품이나 블록 코인이 없습니다.":
            !Number.isInteger(q)||q<1||q>n?"보낼 수량은 1~"+count(n)+"개입니다.":
            !Number.isInteger(p)||p<0||p>limit?"받을 수량은 0~1억 사이의 정수로 입력하세요.":
            !request.value?"받을 물품을 선택하세요.":
            p&&request.value===cargo.value?"서로 다른 품목을 선택하세요. 선물은 받을 수량을 0으로 설정하세요.":"";
        $("sendTrade").disabled=!!invalid;
        const sent=cargo.selectedOptions[0]?.textContent.split(" ×")[0];
        const msg=invalid||(sent+" ×"+count(q)+(p?" ↔ "+request.selectedOptions[0].textContent+" ×"+count(p):" · 선물"));
        if($("exchangeHelp").textContent!==msg)$("exchangeHelp").textContent=msg;
        $("exchangeHelp").classList.toggle("invalid",!!invalid);
    }
    // Keep an open offer tied to the original explorer and stack, even on a refresh.
    function refreshTrade(initial=false){
        const me=current.players[ident],near=[];
        for(const [id,p] of Object.entries(current.players)){
            if(id===ident||p.seat||p.planet!==me.planet)continue;
            const d=distance(p.at,me.at);
            if(d<=6)near.push([id,p.name,Math.round(d)]);
        }
        const peers=JSON.stringify(near);
        if(initial||peers!==peerList){
            const selected=partner.value;
            partner.replaceChildren(...near.map(([id,name,d])=>new Option(name+" · "+d+"m",id)));
            if(!initial)partner.value=selected;
            peerList=peers;
        }
        const rows=lastView.ui.goods||[],cash=lastView.state.blockCoins||0;
        const stock=JSON.stringify(rows)+"/"+cash;
        if(initial||stockList!==stock){
            const selected=cargo.value;
            const options=rows.map(([k,label,n])=>new Option(label+" ×"+count(n),k));
            if(cash)options.push(new Option("블록 코인 ×"+count(cash),coins));
            cargo.replaceChildren(...options);
            if(!initial)cargo.value=selected;
            stockList=stock;
        }
        updateCost();
    }
    function showTrade(){
        if(!current||current.players[ident].seat||trade.open||current.view.trade||socket.readyState!==1)return;
        names??=run({op:"tradeCatalog"});
        qty.value=1;price.value=0;search.value="";
        filterRequests();request.value=String(coins);
        refreshTrade(true);
        resetInput();trade.showModal();document.exitPointerLock?.();
    }
    cargo.onchange=()=>{qty.value=1;updateCost();};
    request.onchange=()=>{if(+price.value===0)price.value=1;updateCost();};
    search.oninput=filterRequests;
    qty.oninput=price.oninput=partner.onchange=updateCost;
    $("crewBar").onclick=showTrade;
    $("closeTrade").onclick=()=>trade.close();
    trade.onclose=()=>{resetInput();if(!lastView?.state.bagOpen&&socket?.readyState===1)grab();};
    $("offerForm").onsubmit=e=>{
        e.preventDefault();refreshTrade();
        if($("sendTrade").disabled)return;
        action={to:partner.value,kind:+cargo.value,qty:qty.valueAsNumber,want:+request.value,price:price.valueAsNumber};
        trade.close();
    };
    function decide(ok){
        const t=lastView?.trade;
        if(t&&(!ok||(t.to===ident&&available(t.want)>=t.price)))
            action={ticket:t.ticket,[ok?"accept":"cancel"]:true};
    }
    for(const button of [$("offerReject"),$("offerAccept")]){
        button.onpointerdown=()=>{offerPress=lastView?.trade?.ticket;};
        button.onclick=e=>{
            if(!e.detail||offerPress===lastView?.trade?.ticket)decide(button.id==="offerAccept");
            offerPress=null;
        };
    }
    function statusBar(){
        const t=lastView.trade;
        const shield=lastView.state.respawnShield;
        const seated=current.players[ident].seat;
        $("crewBar").hidden=!!(t||seated||lastView.state.gunAiming||lastView.state.zoom>.45);
        if(trade.open){
            if(seated||t)trade.close();else refreshTrade();
        }
        $("crewBar").textContent=shield?"부활 보호 "+Math.ceil(shield/60)+"초 · 공격 시 해제":"멀티 "+lastView.state.population+"/"+slots+"   ·   거래"+(touch?"":"  F6");
        $("offerBox").hidden=!t;
        if(!t)return;
        const buying=t.to===ident,short=buying&&available(t.want)<t.price;
        const item=t.label+" ×"+count(t.qty),cost=t.price?t.cost+" ×"+count(t.price):"없음";
        function set(id,value){if($(id).textContent!==value)$(id).textContent=value;}
        set("offerFrom",peer(buying?t.from:t.to)+(buying?"님의 제안":"님에게 제안 중")+" · "+t.seconds+"초");
        set("offerTake",buying?item:cost);
        set("offerGive",buying?cost:item);
        set("offerReject",(buying?"거절":"취소")+(touch?"":" F8"));
        set("offerAccept",short?"수량 부족":touch?"수락":"수락 F7");
        $("offerAccept").disabled=short;
        $("offerAccept").hidden=!buying;
    }
    function key(e){
        if(trade.open)return true;
        if(!["F6","F7","F8"].includes(e.code))return false;
        e.preventDefault();
        if(!e.repeat){if(e.code==="F6")showTrade();else decide(e.code==="F7");}
        return true;
    }
    function labels(view){
        const active=new Set();
        if(!current||view.state.bagOpen||view.state.mapOpen||view.state.questOpen||view.state.zoom>.45){
            $("crewLabels").hidden=true;return;
        }
        $("crewLabels").hidden=false;
        const dot=(a,b)=>a[0]*b[0]+a[1]*b[1]+a[2]*b[2];
        for(const [id,p] of Object.entries(current.players)){
            if(id===ident)continue;
            const d=p.at.map((v,i)=>v-view.eye[i]);d[1]+=3.5;
            const depth=dot(d,view.forward);if(depth<.1||depth>52)continue;
            const unit=innerHeight*.5/Math.tan(view.fov*Math.PI/360)/depth;
            const x=innerWidth*.5+dot(d,view.right)*unit,y=innerHeight*.5-dot(d,view.up)*unit;
            if(y<42||y>innerHeight||x<0||x>innerWidth)continue;
            if(!tags.has(id)){
                const el=document.createElement("span");el.textContent=p.name;tags.set(id,el);$("crewLabels").append(el);
            }
            const tag=tags.get(id);tag.style.left=x+"px";tag.style.top=y+"px";active.add(id);
        }
        for(const [id,node] of tags)if(!active.has(id)){node.remove();tags.delete(id);}
    }
    function pump(now,look,paused){
        if(!joined||socket.readyState!==1)return current;
        if(now-sent>=period-2&&socket.bufferedAmount<4096){
            let input=paused||trade.open?{}:controls();
            if(input.buttons)input.buttons=input.buttons.filter(b=>!["Y","TravelNext","Travel","Delete","BrowseTool"].includes(b));
            input.hover=Math.max(-1,Math.min(299,input.hover??-1));
            input.wheel=Math.max(-8,Math.min(8,input.wheel??0));
            if(action){input.trade=action;action=null;}
            socket.send(JSON.stringify({...input,aspect:Math.max(.41,Math.min(3,innerWidth/innerHeight)),seq:++sequence}));
            sent=now;
        }
        const players={},r=Math.max(0,Math.min(1,(now-arrival)/period));
        for(const [id,p] of Object.entries(current.players)){
            const old=previous?.players?.[id];
            const at=old&&!p.seat&&!p.deck&&!old.deck&&old.ride===p.ride&&old.planet===p.planet&&distance(old.at,p.at)<5?p.at.map((x,j)=>old.at[j]+r*(x-old.at[j])):p.at;
            players[id]={...p,at};
        }
        if(applied!==current.view.frame){
            const before=lastPilot,me=current.players[ident];
            if(!before||before.ride!==me.ride||before.planet!==me.planet||(!me.seat&&distance(before.at,me.at)>6))
                look.splice(0,2,...me.look);
            else if((me.seat||me.deck||before.deck)&&before.helm&&me.helm){
                const turn=i=>(me.helm[i]-before.helm[i]+540)%360-180;
                look[0]=Math.min(89,Math.max(-89,look[0]+turn(0)));
                look[1]=((look[1]+turn(1))%360+540)%360-180;
            }
            lastPilot=me;
            run({op:"replica",id:ident,packet:{revision:game.revision,view:current.view,players}});
            applied=current.view.frame;
            statusBar();
        }
        run({op:"peerPose",look,players});
        return current;
    }
    return {showDoor,key,pump,labels,busy:()=>trade.open||socket?.readyState!==1,joined:()=>joined};
}
