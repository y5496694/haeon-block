const fs=require('node:fs');
const source=fs.readFileSync('tests/test-craft.cjs','utf8');
const start=source.slice(0,source.indexOf("    await screen(p,'title');"));
const end=source.slice(source.indexOf(' } catch(e){await screen'));
const drive=async(p,info,screen,errs,assert)=>{
 await p.tap('#play');await p.tap('#creative');await p.waitForFunction(()=>haeon.stats().frame>45);
 await p.tap('#hcVisit');await p.waitForSelector('#hcGarage[open]');await screen(p,'garage');
 assert.equal(await p.locator('#hcStock button').count(),18);
 await p.locator('#hcGarage nav button').nth(2).tap();
 await p.tap('[data-demo="11"]');await p.waitForFunction(()=>haeon.stats().blocks.gearMode===3);
 await p.keyboard.down('Shift');await p.waitForFunction(()=>haeon.stats().blocks.subDepth>6);await p.keyboard.up('Shift');await screen(p,'dive');
 for(const kind of ['broken','orbit']){
    await p.tap('#pause');await p.locator('input[type=file][accept*="json"]').last().setInputFiles('work/'+kind+'.json');
    await p.waitForSelector('#menu',{state:'hidden',timeout:4000});await p.waitForTimeout(500);
    if(kind==='broken'){
      await p.waitForFunction(()=>haeon.stats().blocks.failedCount>0);await screen(p,'fault');
      assert(await p.evaluate(()=>haeon.stats().blocks.running));
    } else {
      await p.waitForFunction(()=>haeon.stats().blocks.space);
      await p.tap('#buttons [data-key="KeyF"]',{timeout:2000});
      await p.waitForFunction(()=>!haeon.stats().blocks.space&&!haeon.stats().blocks.voyage);
      await p.waitForTimeout(500);await screen(p,'return');
    }
 }
 await p.tap('#buttons [data-key="Exit"]');await p.waitForTimeout(430);
 await p.keyboard.press('j');await p.waitForSelector('#hcGarage[open]');await p.tap('#hcLeave');
 await p.keyboard.press('m');await p.waitForSelector('#chartTools:visible');
 await p.tap('#chartPlus');await p.waitForTimeout(200);await p.tap('#chartClose');
 await p.waitForSelector('#chartTools',{state:'hidden'});
 console.log('PASS garage, damage, dive, orbit, return and map');assert.deepEqual(errs,[]);
};
eval(start+'    await drive(p,info,screen,errs,assert);\n'+end);
