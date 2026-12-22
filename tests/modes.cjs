const assert=require('node:assert/strict');
require('./sim.cjs')().then(({state,init,snap,step,cmd,run,original})=>{
 const check=(seat,expected,opts={})=>{
    const v=snap();v.blocks.driver=seat;run({op:'restore',snapshot:v});step();
    const start=state();
    console.log(seat,start.gearName,start.gearMask,start.circuit,start.gearManual);
    assert(start.gearMask&(1<<expected));
    if(start.gearMode!==expected)step(['Gear'+expected]);
    if(!state().gearManual)cmd('switch',seat,{on:true});
    step([],38,{move:[0,1],...opts});let b=state();
    console.log('movement',b.gearMode,b.speed.toFixed(2),b.climb.toFixed(2),b.driveStatus,b.onRail,b.afloat);
    assert.equal(b.gearMode,expected);assert(b.speed>.1||b.climb>.1);
    const save=snap();run({op:'restore',snapshot:save});step();assert.equal(state().gearMode,expected);
    step(['Gear0']);assert.equal(state().gearMode,0);assert(!state().running);
    step(['Gear7']);if(!(start.gearMask&128))assert.equal(state().gearMode,0);
 };
 let v=snap();
 for(const [name,gear] of [['helm',1],['captain',2],['pilot',4],['cargoPilot',4],['ferrySeat',2],['flatSeat',1]]){
    run({op:'restore',snapshot:v});check(name,gear,{jump:gear===4});
 }
 const make=(mode)=>{
    let game=structuredClone(original),parts=game.blocks.parts=[],wires=game.blocks.wires=[];
    let water=mode==='dive'||mode==='oar',Z=water?35:0;
    function add(id,kind,x,y,z,extra={}){parts.push({id,kind,at:[x,y,z+Z],...extra})}
    function wire(...names){for(let b of names)wires.push({a:'pilot',b})}
    if(mode==='dive'||mode==='oar'){
        add('f0','floatPod',-1,.25,0);add('f1','floatPod',1,.25,0);
        if(mode==='oar'){
            add('d','plate',0,1.03,0);add('pilot','control',0,1.45,0);add('oar','oar',1.5,1.45,0);
        }else{
            add('screw','screwPod',-2.5,.25,0);add('fin','fin',2.5,.25,0);add('d','deck',0,1.03,0);
            add('pilot','control',0,1.63,0);add('battery','battery',-2,1.63,0);add('t','trimTank',2,1.63,0);wire('battery','t','screw');
        }
    }
    if(mode==='rail'||mode==='track'||mode==='bike'){
        if(mode==='rail'){
            for(const z of [0,8,-8,-16])add('rail'+z,'rail',0,0,z);
            add('bogie','railTruck',0,.32,0);wire('bogie');
        }else if(mode==='track'){
            add('tl','trackUnit',-1.5,0,0);add('tr','trackUnit',1.5,0,0);wire('tl','tr');
        }else{
            add('f','steerTyre',.5,0,-1);add('r','driveTyre',.5,0,1);wire('r');
            add('s','plate',0,1.08,-1);add('t','plate',0,1.08,1);
        }
        let h=mode==='rail'?1.4:mode==='bike'?1.5:1.08;
        add('d','deck',0,h,0);
        add('pilot','control',0,h+.6,0);add('battery','battery',-2,h+.6,0);add('e','engine',2,h+.6,0);wire('e','battery');
    }
    if(mode==='air'){
        add('l','airfoil',-2,0,0);add('r','airfoil',2,0,0);
        add('d','deck',0,.42,0);add('pilot','control',0,1.02,0);add('battery','battery',-2,1.02,0);add('jet','jet',2,1.02,0);
        add('rudder','fin',3.5,.42,0);add('elevon','elevon',-3.5,.42,0,{yaw:90});wire('jet','battery');
    }
    if(mode==='space'){
        for(let j=-2;j<=2;j+=2)add('d'+j,'deck',0,0,j);
        add('pilot','control',0,.6,-1);add('battery','battery',2,.6,-1);add('jet','jet',-2,.6,-1);
        add('core','vectorJet',-1,.6,1);add('f','fusion',1,.6,1,{fuel:60});wire('jet','battery','core','f');
    }
    init(game);
 };
 for(let [mode,gear] of [['oar',2],['dive',3],['rail',7],['track',1],['bike',1],['air',5],['space',6]]){
   console.log(mode);
   try{make(mode);check('pilot',gear,{sprint:gear===3,jump:gear===5||gear===6})}catch(e){console.error(e.message.slice(0,125),e.stack.split('\n')[1]);process.exitCode=1}
 }
 init(original);cmd('enter','helm');step();cmd('switch','helm',{on:true});step([],2);
 cmd('unwire','pack',{to:'drive'});step();console.log('wire break',state().gearMode,state().running,state().gearMask);
 assert(!state().running&&state().gearMode===0);
}).catch(e=>{console.log(e.stack.slice(0,480));process.exitCode=1});
