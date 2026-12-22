const fs=require("node:fs");
const source=fs.readFileSync('tests/test-craft.cjs','utf8');
const start=source.slice(0,source.indexOf("    await screen(p,'title');")).replace("hasTouch:true,isMobile:true","hasTouch:false,isMobile:false").replace("1024,height:600","1366,height:768").replace("deviceScaleFactor:1.5","deviceScaleFactor:1");
const end=source.slice(source.indexOf(' } catch(e){await screen'));
const drive=async(p,info,screen,errs,assert)=>{
 await p.click('#play');await p.click('#creative');await p.waitForFunction(()=>haeon.stats().frame>45);
 const check=async n=>{await p.waitForFunction(a=>haeon.stats().blocks.gearMode===a,n,{timeout:3000});console.log(await p.evaluate(()=>haeon.stats().blocks.gearName))};
 await p.keyboard.press('e');await p.waitForSelector('#hcShift:visible',{timeout:3500});await check(1);
 await p.keyboard.down('q');await p.waitForSelector('#hcClutch:visible',{timeout:1500});
 let lock=await p.evaluate(()=>!!document.pointerLockElement);
 console.log('pointer lock',lock);
 let b=await p.locator('[data-gear="2"]').boundingBox();
 if(lock){
   let actual=await p.evaluate(()=>({x:window.lastX,y:window.lastY}));
   console.log('position',actual);
   await p.mouse.move(actual.x+55,actual.y-46,{steps:4});
 }else await p.mouse.move(b.x+b.width/2,b.y+b.height/2);
 await p.waitForTimeout(200);await screen(p,'pc');
 console.log('choice',await p.textContent('#hcGearInfo'));
 await p.keyboard.up('q');await check(2);
 await p.keyboard.down('q');await p.keyboard.press('ArrowLeft');await p.keyboard.up('q');await check(1);
 await p.keyboard.down('q');await p.keyboard.press('0');await p.keyboard.up('q');await check(0);
 assert.deepEqual(errs,[]);console.log('PASS PC Q + mouse, arrow and number keys');
};
eval(start.replace("    let response=await p.goto","    await p.addInitScript(()=>addEventListener('mousemove',e=>{window.lastX=e.clientX;window.lastY=e.clientY},true)); let response=await p.goto")+'    await drive(p,info,screen,errs,assert);\n'+end);
