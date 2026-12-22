const assert=require('node:assert/strict'),fs=require('node:fs');
require('./sim.cjs')().then(({state,init,snap,step,cmd,run,original})=>{
 const part=(id,v=snap())=>{let p=v.blocks.parts.find(x=>x.id===id);assert(p,id);return p};
 const reload=v=>{run({op:'restore',snapshot:v});step()};
 const reset=()=>init(original);
 const mount=i=>{step(['Demo'+String.fromCharCode(65+i)]);let s=state();assert.equal(s.driver,original.blocks.garage[i].seat,i+' '+run({op:'draw'}).message);return s};
 const fail=(...ids)=>{let v=snap();for(let id of ids)part(id,v).failed=true;reload(v);return state()};
 const checkFault=id=>{let p=part(id);assert(p.failed&&Math.abs(p.hp-.01)<.001&&!p.on,id+' '+p.hp+' '+p.failed)};
 let a=snap();
 const sizes=()=>{let b=snap().blocks;return [b.links.length,b.wires.length,b.parts.length]};
 let originalSize=sizes();
 cmd('impact','chassis',{velocity:[130,0,0]});checkFault('chassis');assert.deepEqual(sizes(),originalSize);
 cmd('impact','chassis',{velocity:[0,0,40]});checkFault('chassis');assert.deepEqual(sizes(),originalSize);
 for(let [k,o] of [['scrap',{}],['detach',{}],['grab',{single:true}]]){
    assert.throws(()=>cmd(k,'chassis',o),/드라이버/);
 }
 cmd('join','chassis',{to:'chassisDeck2'});checkFault('chassis');
 cmd('repair','chassis');assert.equal(part('chassis').hp,1);
 cmd('separate','chassis');assert(sizes()[0]<originalSize[0]);
 console.log('PASS heavy impacts, unbroken bonds, screwdriver separation, hammer repair');
 for(let target of ['tail','chassis','chassisSteer0','drive','pack','helm']){
    reset();mount(5);const data=sizes();let b=fail(target);checkFault(target);assert.deepEqual(sizes(),data);
    assert.equal(b.running,['tail','chassis','chassisSteer0'].includes(target),target);
    assert.equal(b.gearMode,b.running?1:0);
    if(target==='pack'||target==='helm')assert.equal(b.gearMask,1);
    if(target==='drive')assert.equal(b.gearMask,5);
    if(target==='helm')assert.throws(()=>cmd('switch','helm',{on:true}));
    if(target==='chassis'){fs.writeFileSync('work/broken.json',JSON.stringify({snapshot:snap(),game:'haeon:solo:'+original.revision+':Yard'}))}
 }
 console.log('PASS seat, engine, battery, noncritical parts, partial steering');
 reset();mount(5);step([],45,{move:[0,1]});let normal=state().speed;
 reset();mount(5);fail('chassis');step([],45,{move:[0,1]});let reduced=state().speed;assert(reduced>0&&reduced<normal);
 assert(!fail('chassisB').running);console.log('PASS two wheels vs one',normal,reduced);
 reset();mount(13);step([],60,{jump:true});let before=state().climb;
 let b=fail('bladeL');console.log('blade',b.gearMode,b.running,part('bladeR').on);
 assert.equal(b.gearMode,4);assert(b.running&&part('bladeR').on&&!part('bladeL').on);
 step([],40,{jump:true});console.log('lift',before,state().climb);assert(state().climb<before);
 assert(!fail('bladeR').running);
 reset();mount(4);let v=snap();part('garage4-cell',v).charge=35;reload(v);step([],25);
 const g=part('garage4-gen');assert(g.output>0);b=fail('garage4-gen');assert(b.running);
 let charge=part('garage4-cell').charge;step([],40,{move:[0,1]});
 assert.equal(part('garage4-gen').output,0);assert(part('garage4-cell').charge<charge);assert(state().speed>1);
 console.log('PASS generator outage with working battery');
 reset();cmd('spawn','fuelTest',{kind:'fuel',at:[1.5,1.5,-1.5]});let fuel=snap();part('fuelTest',fuel).ignition=1;
 const edges=fuel.blocks.links.length;assert(edges>originalSize[0]);reload(fuel);step([],5);checkFault('fuelTest');assert.equal(sizes()[0],edges);assert.equal(sizes()[1],originalSize[1]);
 console.log('PASS fuel blast');
 for(let enemy of [true,false]){
    reset();let f=snap();part('drive',f).failed=true;
    f.blocks.combat.rounds=[{at:[-3.5,2.05,1],v:[160,0,0],life:60,enemy,kind:0}];
    reload(f);step([],2);checkFault('drive');assert(part('pack').hp<1,'bullet behind red engine');
 }
 console.log('PASS NPC and player bullet penetration');
 let speeds=[];
 for(let offshore of [false,true]){
    reset();let f=snap(),ids=new Set(['helm']);
    for(let i=0;i<9;i++)for(let e of f.blocks.links)if(ids.has(e.a)||ids.has(e.b)){ids.add(e.a);ids.add(e.b)}
    for(let id of ids)part(id,f).at[2]+=offshore?20:0;
    f.blocks.driver='helm';reload(f);cmd('switch','helm',{on:true});step([],40,{move:[0,1]});speeds.push(state().speed);
 }
 console.log('land/wet speeds',speeds);assert(speeds[1]<speeds[0]*.35);
 for(let [i,t] of original.blocks.garage.entries()){
   reset();let s=mount(i);assert.equal(s.gearMode,t.gear,t.label);
   step([],68,{move:[0,1],jump:t.gear>=4&&t.gear<=6,sprint:t.gear===3});let u=state();
   console.log(t.label,u.speed.toFixed(2),u.climb.toFixed(2),u.failedCount);
   assert.equal(u.gearMode,t.gear);assert(u.speed>.05||u.climb>.05,t.label);
 }
 reset();mount(11);step([],470,{sprint:true});let d=state().subDepth;console.log('depth',d,state().subClearance);
 assert(d>30);step([],640,{jump:true});assert(state().subDepth<2);
 for(const i of [0,5,7,14,15]){
    reset();const id=mount(i).driver;cmd('switch',id,{on:false});step(['Exit']);
    const z=part(id).at[2];step([],60,{push:true,move:[0,1]});const nz=part(id).at[2];
    assert(nz<z-.5);step([],60,{push:true,move:[0,-1]});assert(part(id).at[2]>nz+.5);
 }
 console.log('PASS ground/water push/pull');
 reset();mount(16);step([],72,{move:[0,1],jump:true});for(let j=0;j<10&&!state().space;j++)step([],360,{move:[0,1]});
 assert(state().space);const orbit=snap();fs.writeFileSync('work/orbit.json',JSON.stringify({snapshot:orbit,game:'haeon:solo:'+original.revision+':Yard'}));
 step(['F']);assert(!state().space&&!state().voyage&&state().driver==='garage16-seat'&&!state().running);assert(snap().at[1]<3);
 console.log('PASS space to creative return');
}).catch(e=>{console.log(e.stack.slice(0,520));process.exitCode=1});
