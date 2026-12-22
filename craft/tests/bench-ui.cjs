const fs=require("node:fs");
const source=fs.readFileSync('tests/test-craft.cjs','utf8');
const start=source.slice(0,source.indexOf("    await screen(p,'title');"));
const end=source.slice(source.indexOf(' } catch(e){await screen'));
const bench=async(p,info,screen,errs,assert)=>{
 await p.tap('#play');await p.tap('#survival');await p.waitForSelector('#storyLine:visible');await p.keyboard.press('k');await p.waitForFunction(()=>haeon.stats().blocks.chapter===14);
 const s=()=>p.evaluate(()=>{let v=haeon.stats().blocks;return [v.stationLabel,v.vehiclePlans,v.planCount,v.craftNote,v.craftBatch,v.onlyReady,v.makeName0,v.makeCost0]});
 for(const kind of ['workbench','industry']){
   await p.tap('#pause');await p.locator('input[type=file][accept*="json"]').last().setInputFiles('work/'+kind+'.json');
   await p.waitForSelector('#menu',{state:'hidden',timeout:4000});
   await p.waitForFunction(()=>haeon.stats().blocks.benchAim);
   await p.tap('#buttons [data-key="RMB"]');await p.waitForSelector('#craftParts',{timeout:2800});
   await p.tap('#craftParts');await p.waitForFunction(()=>haeon.stats().blocks.vehiclePlans);
   if(kind==='industry'){await p.keyboard.press('PageDown');await p.locator('#kitPlans').hover();await p.mouse.wheel(0,300);await p.waitForTimeout(330);}
   console.log(await s());
   if(kind==='industry'){
     const wheel=await p.evaluate(()=>haeon.stats().blocks.planRow);
     for(let i=wheel;i<10;i++){await p.mouse.wheel(0,110);await p.waitForTimeout(115)}
   }
   await p.waitForTimeout(250);console.log(await s());await screen(p,kind);
   await p.locator('#kitPlans button').first().tap();await p.waitForTimeout(280);console.log('product',await s());assert((await s())[3]);
   await p.tap('#craftBatch');await p.waitForTimeout(220);assert.equal((await s())[4],5);
   await p.tap('#craftReady');await p.waitForTimeout(220);assert((await s())[5]&&(await s())[1]);
   await p.tap('#kitClose');await p.waitForTimeout(260);
 }
 assert.deepEqual(errs,[]);console.log('PASS survival touch recipe UI');
};
eval(start+'    await bench(p,info,screen,errs,assert);\n'+end);
