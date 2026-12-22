const fs=require('node:fs'),assert=require('node:assert/strict');
const cost={
 floatPod:[2,{plank:5}],oar:[1,{stick:2,plank:1}],fin:[1,{plank:2,stick:1}],control:[1,{plank:4,stick:2}],
 driveTyre:[2,{ironBar:3,plastic:3}],steerTyre:[2,{ironBar:2,plastic:3}],trackUnit:[2,{ironBar:6,plastic:4}],screwPod:[1,{ironBar:2,copper:2,plastic:1}],
 tailFan:[1,{ironBar:1,plastic:2}],airfoil:[2,{carbonFiber:2,ironBar:2}],elevon:[1,{ironBar:1,plastic:1}],vectorJet:[1,{carbonFiber:8,ironBar:6,uraniumBar:1}],
 trimTank:[1,{ironBar:8,glassCube:4,circuit:2}],railTruck:[1,{ironBar:4,plastic:1}]
};
const counts=new Set();
require('./sim.cjs')().then(({init,original,run,snap,state,step,cmd})=>{
 const click=n=>step(['LMB'],1,{hover:n});
 for(const kind of ['workbench','industry']){
    init(original,'Story');step(['K'],2);
    let v=snap(); const [x,y,z]=v.at;
    cmd('spawn','bench',{kind,at:[x,y,z-3]});step(['V']);step([],1,{look:[-15,0]});
    assert(state().benchAim);
    let save=snap();step(['RMB']);click(89);assert(state().vehiclePlans);
    let stock=()=>snap().blocks.playKit.stock;
    let prev=stock();click(60);assert.deepEqual(stock(),prev);
    click(80);assert.equal(state().planCount,0);
    save.blocks.playKit.stock=Object.fromEntries([...new Set(Object.values(cost).flatMap(c=>Object.keys(c[1])))].map(k=>[k,100]));
    fs.writeFileSync('work/'+kind+'.json',JSON.stringify({snapshot:save,game:'haeon:solo:'+original.revision+':Story'}));
    run({op:'restore',snapshot:save});step();step(['RMB']);click(89);
    let s=state();assert(s.vehiclePlans&&s.workshop);
    console.log(s.stationLabel,s.planCount,s.planPages);
    for(let j=0;j<s.planPages;j++){
        for(let i=0;i<5;i++){
            if(!s['makeOk'+i])continue;
            let name=s['makeName'+i];
            if(kind==='industry'&&name.includes('제어석'))continue;
            const before=stock();
            click(60+i);const after=stock();
            const gain=Object.keys(after).find(k=>after[k]>(before[k]||0));
            assert(gain,name);
            if(!cost[gain])continue;
            const [cnt,loss]=cost[gain];
            const expected={...before,[gain]:(before[gain]||0)+cnt};
            for(let k in loss)expected[k]-=loss[k];
            assert.deepEqual(after,expected,name);counts.add(gain);
        }
        click(66);s=state();
    }
    if(kind==='industry'){
        click(81);click(66);click(66);assert.equal(state().craftBatch,5);
        let before=stock();click(60);let after=stock();assert.equal(after.driveTyre-before.driveTyre,10);
        assert.equal(before.ironBar-after.ironBar,15);assert.equal(before.plastic-after.plastic,15);
    }
    click(80);assert(state().onlyReady&&state().vehiclePlans);assert(state().planCount>0);
    let next=snap();run({op:'restore',snapshot:next});assert.deepEqual(stock(),next.blocks.playKit.stock);
 }
 assert.deepEqual([...counts].sort(),Object.keys(cost).sort());
 console.log('PASS exact costs, outputs, insufficient stock, combined filter, x5, save/load',counts.size);
}).catch(e=>{console.log(e.stack.slice(0,800));process.exitCode=1});
