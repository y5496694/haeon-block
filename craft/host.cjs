// Only the parent process can communicate with this room, via JSON lines.
const fs = require('node:fs'), path=require('node:path'), readline=require('node:readline');
const site=process.env.CRAFT_SITE||path.join(__dirname,'site');
(async()=>{
    const html=fs.readFileSync(path.join(site,'index.html'),'utf8');
    const index=JSON.parse(html.split('window.localGame=')[1].split(';')[0]);
    const stem=html.match(/const filename="\.\/(game-\w+)"/)[1];
    const [start,n]=index['game.json'];
    const config=fs.readFileSync(path.join(site,stem+'.bin')).subarray(start,start+n);
    const m=await require('./src/room.js')({wasmBinary:fs.readFileSync(path.join(__dirname,'src','room.wasm'))});
    m.FS.mkdir('/game');m.FS.writeFile('/game/game.json',config);
    for await (const line of readline.createInterface({input:process.stdin})) {
        const input=Buffer.from(line+'\0'), p=m._malloc(input.length);
        m.HEAPU8.set(input,p);
        const result=m.UTF8ToString(m._hn(p));m._free(p);
        if (!process.stdout.write(result+'\n'))await new Promise(resolve=>process.stdout.once('drain',resolve));
    }
})().catch(()=>process.exit(1));
