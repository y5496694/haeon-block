const fs=require('node:fs'),assert=require('node:assert/strict');
const idByName=Object.fromEntries([...fs.readFileSync('engine/blocks.hpp','utf8').matchAll(/\{\s*"([^"]+)"\s*,\s*"([^"]+)"\s*,\s*\d+/g)].map(m=>[m[2],m[1]]));
const rows={};
require('./sim.cjs')().then(({init,original,run,snap,state,step})=>{
 const click=n=>step(['LMB'],1,{hover:n});
 for(let k of ['workbench','industry']){
    init(original,'Story');const v=JSON.parse(fs.readFileSync('work/'+k+'.json')).snapshot;
    for(const key of ['can','circuit','goldBar','rail'])v.blocks.playKit.stock[key]=100;
    run({op:'restore',snapshot:v});step();step(['RMB']);click(89);
    const stock=()=>snap().blocks.playKit.stock;
    const list=rows[k]=[];
    const n=state().planPages;
    for(let j=0;j<n;j++){
        for(let i=0;i<5;i++){
            const s=state(),out=s['makeName'+i];if(!out||s.planRow+i<list.length)continue;
            assert.equal(s.planRow+i,list.length);
            const price=s['makeCost'+i].trim();
            const expected={...stock()};
            const [product,q]=out.split(' ×');
            const gain=idByName[product];assert(gain,product);
            expected[gain]=(expected[gain]||0)+Number(q);
            let material=[];
            for(const m of price.matchAll(/([^0-9]+)([0-9]+)/g)){
                const name=m[1].trim(),id=idByName[name];assert(id,name);
                expected[id]-=Number(m[2]);
                material.push(name+' '+m[2]);
            }
            assert(s['makeOk'+i],out+price);
            click(60+i);
            assert.deepEqual(stock(),expected,out);
            list.push('| '+product+' | '+q+' | '+material.join(' · ')+' |');
        }
        click(66);
    }
    assert.equal(list.length,k==='workbench'?11:25);
    console.log('PASS all recipes match displayed cost and output',k,list.length);
 }
 fs.writeFileSync('work/allrecipes.json',JSON.stringify(rows,null,2));
}).catch(e=>{console.log(e.stack.slice(0,800));process.exitCode=1});
