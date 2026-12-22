// Exercises the shipped WASM with ordinary player input in both modes.
const assert=require('node:assert/strict'),fs=require('node:fs');
require('./sim.cjs')().then(({state,snap,run,original,init,step})=>{
    init(original,'Story');step(['K'],3);
    const base=snap(),restore=snapshot=>run({op:'restore',snapshot});
    function visit(at,yaw=0){
        const v=structuredClone(base);
        v.at=v.blocks.voyage.at=at;v.look=[0,yaw];v.blocks.voyage.look=[0,yaw,0];
        restore(v);step([],4);
    }
    for(const [mode,at,yaw,gear,kind] of [
        ['car',[84,6,29],-90,1,'driveTyre'],['rail',[164,6,69],0,7,'railTruck'],
        ['helicopter',[111,6,33],0,4,'tailFan'],['dive',[-71,-32,20],-90,3,'trimTank']
    ]){
        visit(at,yaw);
        const before=snap(),desc=state().townAction;
        assert(state().canHijack,mode+' '+desc);
        step([],1,{use:true});step([],5);
        const start=snap(),s=state();
        assert(s.driver,mode+' '+run({op:'draw'}).message);
        assert.equal(s.gearMode,gear);assert(s.running);
        assert(start.blocks.parts.some(p=>p.kind===kind));
        assert(!start.blocks.parts.some(p=>['skids','wheels','locomotive','submarine'].includes(p.kind)));
        if(gear===7)assert(s.onRail);
        restore(start);step([],105,{jump:gear===3||gear===4,move:[0,1]});
        const end=snap();assert.equal(state().gearMode,gear);
        assert(Math.hypot(...start.at.map((x,j)=>x-end.at[j]))>1,mode+' failed to move');
        assert.equal(end.blocks.parts.length,start.blocks.parts.length);
        assert.equal(end.blocks.links.length,start.blocks.links.length);
        fs.writeFileSync('work/fleet-'+mode+'.json',JSON.stringify({snapshot:before,game:'haeon:solo:'+original.revision+':Story'}));
        console.log('PASS',mode,desc,'takeover, reload, drive');
    }
    visit([95,6,29]);assert.match(state().townAction,/새별항/);
    fs.writeFileSync('work/fleet-gate.json',JSON.stringify({snapshot:snap(),game:'haeon:solo:'+original.revision+':Story'}));
    step([],1,{use:true});step([],40);
    assert.equal(state().worldZone,4);assert.equal(state().orbitalCity,'새별항');
    assert(snap().blocks.townsfolk.length>=8);
    restore(snap());step([],4);step([],1,{use:true});step([],4);
    assert.equal(state().worldZone,0);assert.deepEqual(snap().at,[95,6,29]);
    console.log('PASS orbital town return after reload');
    const orbit=JSON.parse(fs.readFileSync('work/orbit.json')).snapshot;
    for(const mode of ['Yard','Story']){
        const v=structuredClone(orbit);init(original,mode);
        if(mode==='Story'){v.blocks.voyage={...base.blocks.voyage,at:v.at};v.blocks.playKit=base.blocks.playKit}
        restore(v);step(['Exit']);step([],45);
        assert.equal(state().standingBlock,v.blocks.driver);
        assert(state().space&&state().spaceBlend===1&&!state().driver);
        restore(snap());step([],115,{move:[0,1]});step();
        assert(state().space&&state().standingBlock);
        assert(Math.abs(snap().at[2]-v.at[2])<6);
        step([],1,{use:true});step([],4);assert.equal(state().driver,v.blocks.driver);
        if(mode==='Yard'){step(['F']);assert(!state().space&&snap().at[1]<3);}
        console.log('PASS',mode,'deck walk, edge stop and reboarding');
    }
}).catch(e=>{console.error(String(e.stack).slice(0,800));process.exitCode=1});
