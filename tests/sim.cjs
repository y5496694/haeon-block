const fs=require('node:fs'),path=require('node:path'),assert=require('node:assert/strict');
const home=path.resolve('.'),site=path.resolve(process.env.CRAFT_SITE||'site');
const html=fs.readFileSync(path.join(site,'index.html'),'utf8'), pack=fs.readFileSync(path.join(site,html.match(/const filename="\.\/(game-\w+)"/)[1]+'.bin'));
const files=JSON.parse(html.split('window.localGame=')[1].split(';')[0]);
module.exports=async()=>{
 const root=home;
 const buf=pack;
  function get(f){let [start,n]=files[f];return buf.subarray(start,start+n)}
 const m=await require(path.join(root,'src/haeon.js'))({wasmBinary:get('haeon.wasm')});
 const original=JSON.parse(get('game.json'));
 m.FS.mkdir('/game');
 m.FS.mkdir('/game/assets');
 for(let f of Object.keys(files))if(f.startsWith('assets/'))m.FS.writeFile('/game/'+f,get(f));
 const run=operation=>{
    const bytes=Buffer.from(JSON.stringify(operation)+'\0'),p=m._malloc(bytes.length);
    m.HEAPU8.set(bytes,p);
    let r=JSON.parse(m.UTF8ToString(m._hn(p)));
    m._free(p);if(r?.error)throw Error(r.error+' '+JSON.stringify(operation).slice(0,100));return r;
 };
 const snap=()=>run({op:'state'}).snapshot;
 const init=(game=original,mode="Yard")=>{m.FS.writeFile('/game/game.json',JSON.stringify(game));run({op:'init'});run({op:'step',buttons:[mode],frames:1});};
 const step=(buttons=[],frames=1,opts={})=>run({op:'step',buttons,move:[0,0],frames,...opts});
 const state=()=>run({op:'draw',map:false}).state;
 const cmd=(cmd,id,opts={})=>run({op:'block',cmd,id,...opts});
 init();
 return {state,init,snap,step,cmd,run,original};
};
