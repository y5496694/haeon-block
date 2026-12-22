const {chromium}=require('playwright-core'),assert=require('node:assert/strict'),fs=require('node:fs'),path=require('node:path');
const live=false,pack=false,label=live?'live':'dev',url=live?'https://aiedue.ddns.net/haeon-craft/':'http://127.0.0.1:8756/haeon-craft/';
const screen=(p,id)=>p.screenshot({path:'work/craft-'+label+'-'+id+'.png',scale:'css'});
(async()=>{
 const schoolURL='https://aiedue.ddns.net/school/haeon-join.html';
 const b=await chromium.launch({channel:'chrome',headless:true});
 const pages=[],errors=[];
 let server;
 if(!live){
    server=require('node:child_process').spawn(pack?path.resolve('work/finalpack/HaeonCraft/HaeonCraft.exe'):'python',pack?[]:['-X','utf8','-I','-B','service.py'],{windowsHide:true,stdio:['ignore','pipe','inherit'],env:{...process.env,...pack?{}:{CRAFT_SITE:path.resolve(process.env.CRAFT_SITE||'site'),CRAFT_LOCAL_TEST:'1'},CRAFT_DB:path.resolve('work/demo.sqlite3'),CRAFT_PORT:8756}});
    await new Promise(r=>server.stdout.once('data',r));
 }
 let first;
 try{
   const add=async i=>{
    const p=await b.newPage({viewport:{width:1024,height:600},deviceScaleFactor:1.5,isMobile:true,hasTouch:true,acceptDownloads:true});
    pages.push(p);p.setDefaultTimeout(live?25000:10000);
    p.on('pageerror',e=>{errors.push(e.message);console.log('ERR',e.message.slice(0,180))});
    p.on('console',m=>{if(m.type()==='error')console.log(m.text().slice(0,140))});
    p.on('response',async r=>{if(r.url().endsWith('/lobby')){try{let d=await r.json();if(d.error)console.log('api error',d.error);if(d.room)console.log('joined',d.room.mode,d.room.count);if(d.network!==undefined)console.log('net grouping',d.network)}catch{}}});
    await p.addInitScript(()=>{Object.defineProperty(navigator,'deviceMemory',{get:()=>2});WebAssembly.Instance=new Proxy(WebAssembly.Instance,{construct(){throw RangeError('4KB')}})});
    await p.addInitScript(i=>{
      if(i===1)window.DecompressionStream=undefined;
      const get=window.fetch;
      window.fetch=async function(url,options){
        const res=await get.call(this,url,options);
        if(!String(url).endsWith('/lobby'))return res;
        if(res.headers.get('content-type')==='application/octet-stream')window.binarySeen=true;
        if(window.dropMap&&JSON.parse(options.body).input?.buttons?.includes('M')){
            window.dropMap=false;throw new Error('simulated missing reply');
        }
        return res;
      };
    },i);
    await p.goto(url,{waitUntil:'domcontentloaded'});
    await p.waitForSelector('#multiplayer:visible');
    let eye=await p.evaluate(()=>haeon.stats().eye);
    await p.waitForTimeout(720);assert.notDeepEqual(eye,await p.evaluate(()=>haeon.stats().eye));
    await p.tap('#multiplayer');await p.waitForSelector('#hcLobby:not([aria-busy]) #nickname:visible');
    const school=p.getByRole('link',{name:'에이두 서버',exact:true});
    assert(await school.isVisible());
    assert.equal(await school.getAttribute('href'),schoolURL);
    await p.fill('#nickname','하늘');await p.tap('#login');
    await p.waitForSelector('#hcLobby:not([aria-busy]) #newRoom:visible');
    assert(await school.isVisible());
    return p;
   };
   const a=first=await add(0),other=await add(1);
   const who=p=>p.textContent('#who');let u=await who(a),v=await who(other);
   assert(u&&v&&u!==v);console.log('distinct UIDs');
   let title='연결 시험 '+Date.now().toString().slice(-4);
   await a.tap('#newRoom');await a.fill('#roomTitle',title);await screen(a,'host');
   assert(await a.locator('#schoolServer').isHidden());
   await a.tap('#hostRoom');await a.waitForFunction(()=>haeon.stats()?.players===1);
   await other.tap('#refreshRooms');await other.waitForSelector('#hcLobby:not([aria-busy]) #roomList');
   if(await other.locator('#roomList button').filter({hasText:title}).count()){
      await screen(other,'lobby');
      await other.locator('#roomList button').filter({hasText:title}).first().tap();
   }else{
      console.log('join by code');await other.fill('#joinCode',await a.textContent('#roomParty .roomSummary>div'));await other.tap('#joinRoom');
   }
   for(let p of [a,other])await p.waitForFunction(()=>haeon.stats().players===2);
   console.log('2 players');
   const from=await other.evaluate(()=>haeon.stats().eye);
   await other.keyboard.down('w');await other.waitForTimeout(1400);await other.keyboard.up('w');
   assert.notDeepEqual(from,await other.evaluate(()=>haeon.stats().eye));
   assert.equal(await a.evaluate(()=>window.binarySeen),true);
   assert.equal(await other.evaluate(()=>!!window.binarySeen),false);
   await a.evaluate(()=>window.dropMap=true);
   await a.keyboard.press('m');await a.waitForSelector('#chartTools:visible');await a.waitForTimeout(300);
   console.log('map',await a.evaluate(()=>[raidMap.width,raidMap.height,haeon.stats().blocks.population]));
   assert.equal(await a.evaluate(()=>window.dropMap),false);
   await screen(a,'map');await a.tap('#chartPlus');await a.waitForTimeout(350);await screen(a,'zoom');
   await a.tap('#chartClose');await a.waitForSelector('#chartTools',{state:'hidden'});
   await a.tap('#hcVisit');await a.waitForSelector('#hcGarage[open]');await screen(a,'garage');
   await a.tap('[data-demo="11"]');await a.waitForFunction(()=>haeon.stats().blocks.gearMode===3);
   await a.keyboard.down('Shift');await a.waitForTimeout(1800);await a.keyboard.up('Shift');
   console.log('dive',await a.evaluate(()=>haeon.stats().blocks.subDepth));await screen(a,'dive');
   await other.reload({waitUntil:'domcontentloaded'});await other.tap('#multiplayer');await other.waitForSelector('#hcLobby:not([aria-busy]) #newRoom:visible');
   assert.equal(v,await who(other));console.log('cache OK');
   await other.locator('#roomList button').filter({hasText:title}).first().tap();
   await other.waitForFunction(()=>haeon.stats().players===2);
   console.log('rejoin position',await other.evaluate(()=>haeon.stats().eye));
   await a.tap('#pause');await a.waitForFunction(()=>document.querySelector('#roomParty').textContent.includes('방장'));
   await screen(a,'net-menu');let download=a.waitForEvent('download');await a.tap('#save');
   await (await download).saveAs('work/multi-save.json');
   const close=async p=>{
     await p.tap('#pause');await p.tap('#roomEnd');await p.tap('#hcYes');await p.waitForSelector('#multiplayer:visible');
   };
   await close(a);
   await other.close();pages.pop();
   for(let file of ['multi-save','industry']){
     await a.tap('#multiplayer');await a.waitForSelector('#hcLobby:not([aria-busy]) #newRoom:visible');
     await a.tap('#newRoom');await a.setInputFiles('#ownMap','work/'+file+'.json');
     await a.waitForSelector('#freshWorld:visible');await a.tap('#hostRoom');await a.waitForFunction(()=>haeon.stats().players===1);
     console.log('map restored',file,await a.evaluate(()=>[haeon.stats().blocks.mode,haeon.stats().blocks.driver,haeon.stats().blocks.benchAim]));
     await close(a);
   }
   // The school link must work even while the LAN profile lookup is pending.
   // Intercept navigation so the test never contacts the live school service.
   await a.setViewportSize({width:390,height:844});
   await a.route(schoolURL,route=>route.fulfill({contentType:'text/html',body:'<main id="schoolEntry"></main>'}));
   let release;
   const pending=new Promise(resolve=>{release=resolve});
   await a.route('**/api/lobby',async route=>{await pending;await route.abort().catch(()=>{})});
   try{
     await a.tap('#multiplayer');
     const link=a.locator('#hcLobby[aria-busy=true] #schoolServer');
     await link.waitFor({state:'visible'});
     assert(await link.evaluate(el=>el.getBoundingClientRect().bottom<=innerHeight));
     const nav=a.waitForRequest(req=>req.isNavigationRequest()&&req.url()===schoolURL);
     await link.tap();
     const entry=await nav;
     assert.equal(entry.method(),'GET');assert.equal(entry.postData(),null);
     await a.waitForSelector('#schoolEntry',{state:'attached'});
   }finally{release()}
   console.log('PASS school link with pending local profile');
   assert.deepEqual(errors,[]);console.log('PASS cache, rooms, movement, shared map, sub, rejoin and import of both modes');
 }catch(e){
   for(let [i,p] of pages.entries())if(!p.isClosed()){await screen(p,'error'+i).catch(()=>{});console.log(await p.evaluate(()=>[document.querySelector('#lobbyNote')?.textContent,document.querySelector('#netBadge')?.textContent?.slice(0,4),window.haeon?.stats()?.frame,window.haeon?.stats()?.players]).catch(()=>''))}
   if(first)try{if(await first.isVisible('#netBadge')){if(!await first.isVisible('#roomEnd'))await first.tap('#pause',{timeout:1200});await first.tap('#roomEnd',{timeout:1200});await first.tap('#hcYes',{timeout:1200});await first.waitForTimeout(1000)}}catch{}
   console.log(e.stack.slice(0,630));process.exitCode=1;
 }finally{await b.close();server?.kill()}
})().catch(e=>{console.log(String(e).slice(0,300));process.exitCode=1})
