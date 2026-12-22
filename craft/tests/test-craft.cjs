const {chromium}=require('playwright-core');
const fs=require('node:fs'),path=require('node:path'),assert=require('node:assert/strict');
const site=path.resolve(process.env.CRAFT_SITE||'site');
const live=process.argv.includes('live'), out=live?'live':'dev';
const url=live?'https://aiedue.ddns.net/haeon-craft/':'https://test.local/haeon-craft/';
const screen=async(p,key)=>p.screenshot({path:'work/craft-'+out+'-'+key+'.png',scale:'css'});
async function test(browser){
 const p=await browser.newPage({viewport:{width:1024,height:600},hasTouch:true,isMobile:true,deviceScaleFactor:1.5,acceptDownloads:true});
 const errs=[];
 p.on('pageerror',e=>{errs.push(e.message);console.log('ERR',e.stack.slice(0,450))});
 p.on('console',m=>{if(['error','warning'].includes(m.type()))console.log(m.text().slice(0,220))});
 p.on('response',r=>r.url().startsWith('https:')&&console.log(r.status(),r.url().split('/').at(-1),r.headers()['content-type']));
 p.on('websocket',()=>errs.push('unexpected socket'));
 p.setDefaultTimeout(live?60000:12000);
 await p.addInitScript(()=>{
    WebAssembly.Instance=new Proxy(WebAssembly.Instance,{construct(){throw RangeError('4KB synchronous limit')}});
    Object.defineProperty(navigator,'deviceMemory',{get:()=>2});
 });
 if(process.argv.includes("raw"))await p.addInitScript(()=>{window.DecompressionStream=undefined});
 if(!live)await p.route('**/*',r=>{
    const f=path.join(site,new URL(r.request().url()).pathname.split('/').at(-1)||'index.html');
    if(!fs.existsSync(f))return r.abort();
    return r.fulfill({path:f,headers:{'Access-Control-Allow-Origin':'*','Content-Security-Policy':"sandbox allow-scripts allow-forms allow-downloads allow-pointer-lock allow-orientation-lock; frame-ancestors 'self'"}});
 });
 try{
    let response=await p.goto(url,{waitUntil:'domcontentloaded'});
    assert.equal((await response.body()).toString().replace(/data-craft-session="[a-f0-9]{64}"/,'data-craft-session=""')===fs.readFileSync(path.join(site,'index.html'),'utf8'),true);
    await p.waitForSelector('#play:enabled:visible');
    assert((await p.title()).includes('해온 크래프트'));
    const info=()=>p.evaluate(()=>haeon.performance());
    const state=()=>p.evaluate(()=>{let s=haeon.stats();return [s.frame,s.glError,s.blocks.mode,s.eye,s.blocks.chapter]});
    console.log('initial',await info());
    assert.equal((await info()).profile,'최저');
    await screen(p,'title');await p.tap('#hcOpen');await screen(p,'panel');
    for(const [width,height] of [[390,844],[568,320],[844,390],[1024,600]]){
        await p.setViewportSize({width,height});await p.waitForTimeout(300);
        const box=await p.locator('#craftSettings').boundingBox();
        assert(box&&box.x>=-1&&box.y>=-1&&box.x+box.width<=width+1&&box.y+box.height<=height+1);
        if(width===390||width===568)await screen(p,'panel-'+width);
        await p.tap('#hcExtras');if(width===1024)await screen(p,'detail');
        await p.tap('#hcPerformance');
    }
    await p.tap('[data-profile="1"]');await p.tap('#hcExtras');await p.tap('#hcMeter');await p.tap('#hcApply');
    assert.equal((await info()).Rate,30);console.log('prefs',p.url());
    await p.reload({waitUntil:'domcontentloaded'});await p.waitForSelector('#play:enabled:visible');
    assert.equal((await info()).Meter,true);
    await p.tap('#play');await p.tap('#creative');await p.waitForFunction(()=>haeon.stats().frame>25);
    await p.waitForTimeout(1400);await screen(p,'game');console.log('game',await info());
    let s=await state();assert.equal(s[1],0);assert.equal(s[2],'창의');
    const finger=await p.context().newCDPSession(p),stick=await p.locator('#stick').boundingBox();
    const x=Math.round(stick.x+stick.width/2),y=Math.round(stick.y+stick.height/2);
    const send=(type,touchPoints)=>finger.send('Input.dispatchTouchEvent',{type,touchPoints});
    await send('touchStart',[{x,y}]);await send('touchMove',[{x,y:y-34}]);await p.waitForTimeout(850);await send('touchEnd',[]);await p.waitForTimeout(300);
    let moved=await state();console.log('move',s[3],moved[3]);assert(Math.hypot(...s[3].map((v,i)=>v-moved[3][i]))>0.5);
    await p.tap('#pause');await screen(p,'pause');await p.tap('#hcPause');await p.tap('[data-profile="3"]');await p.tap('#hcApply');
    await p.tap('#resume');await p.waitForTimeout(800);assert.equal((await state())[1],0);assert.equal((await info()).Shade,true);
    await p.tap('#pause');await p.tap('#hcPause');await p.tap('#hcReset');await p.tap('#hcApply');
    await p.tap('#resume');await p.waitForTimeout(1500);assert.equal((await info()).profile,'최저');await screen(p,'minimum');
    await p.tap('#pause');
    let [download]=await Promise.all([p.waitForEvent('download',{timeout:8000}),p.tap('#save')]);
    const data=fs.readFileSync(await download.path());assert(JSON.parse(data).game.endsWith(':Yard'));
    await p.tap('#pause');await p.locator('input[type=file][accept*="json"]').last().setInputFiles({name:'save.json',mimeType:'application/json',buffer:data});
    await p.waitForSelector('#menu',{state:'hidden',timeout:4500});
    await p.reload({waitUntil:'domcontentloaded'});await p.tap('#play');await p.tap('#survival');
    await p.waitForSelector('#storyLine:visible');await p.waitForTimeout(900);await screen(p,'prologue');
    await p.keyboard.press('k');await p.waitForFunction(()=>haeon.stats().blocks.chapter===14);
    await p.waitForTimeout(1400);await screen(p,'survival');let end=await state();console.log('survival',end,await info());assert.equal(end[1],0);
    assert.deepEqual(errs,[]);console.log('PASS public-style sandbox, 4KB, presets, touch, file save/restore, both modes');
 } catch(e){await screen(p,'failure');throw e}
}
(async()=>{const b=await chromium.launch({channel:'chrome',headless:true});try{await test(b)}finally{await b.close()}})().catch(e=>{console.log(e.stack.slice(0,500));process.exitCode=1});
