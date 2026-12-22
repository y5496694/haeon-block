// The catalogue uses the same ids as the engine. No remote assets or animation loop.
const garage=(()=>{
    const button=$('hcVisit'),panel=$('hcGarage'),nav=panel.querySelector('nav'),stock=$('hcStock');
    const list=game.blocks.garage||[];
    let built=false,pending='',tab=0;
    const dark='#22242a',rim='#abb4b5',glass='#b1e2ed',light='#fff3ae';
    function art(model,i){
        const shape=model.shape;
        const paint=['#ffc14e','#90b165','#e67341','#45b9c5','#76a5ee','#ef604a','#5fc5a9'][i%7];
        let data='';
        const box=(x,y,w,h,fill)=>data+='<rect x="'+x+'" y="'+y+'" width="'+w+'" height="'+h+'" fill="'+fill+'"/>';
        function wheel(x){box(x,14,7,6,dark);box(x+1,13,5,8,dark);box(x+2,15,3,4,rim)}
        function cabin(x){box(x,6,12,9,dark);box(x+1,7,4,5,glass);box(x+6,7,5,5,glass);box(x-1,5,13,2,paint)}
        function rotor(x){box(x-1,1,2,6,rim);box(x-8,1,16,1,dark);box(x-1,0,2,2,paint)}
        if(shape==='heli'||shape==='twin'){
            box(3,8,30,3,paint);box(3,5,3,6,paint);box(12,10,21,6,paint);
            box(16,16,2,3,dark);box(28,16,2,3,dark);box(11,19,23,1,dark);
            cabin(20);rotor(24);if(shape==='twin')rotor(8);
            else{box(1,7,7,1,dark);box(4,4,1,7,dark)}
        }else if(['sub','ferry','sail','boat'].includes(shape)){
            box(3,12,32,4,paint);box(6,16,26,3,dark);
            if(shape==='sub'){box(5,10,26,8,paint);box(1,9,2,9,dark);box(17,6,7,5,paint);box(20,3,2,5,paint);box(20,3,5,2,paint);for(let j=0;j<4;j++)box(10+j*5,12,3,3,dark)}
            else if(shape==='sail'){box(16,1,1,12,dark);for(let k=0;k<5;k++)box(18,2+k*2,2+k*2,2,light)}
            else if(i!==7){cabin(15);if(shape==='ferry')cabin(3)}
            else {box(12,9,4,4,dark);for(let j=0;j<5;j++)box(19+j*2,5+j*2,3,2,light)}
            box(2,19,36,1,glass);box(10,21,21,1,'#59b9cc');
        }else if(shape==='space'||shape==='jet'){
            box(5,9,26,6,paint);box(26,10,9,4,glass);box(35,11,3,2,light);box(3,10,4,4,dark);box(0,11,4,2,'#ff963e');
            for(let j=0;j<4;j++){box(15+j*2,3+j*2,6,2,rim);box(15+j*2,19-j*2,6,2,rim)}
            box(5,5,4,6,paint);box(25,8,5,3,dark);
            if(shape==='space'){box(6,5,12,3,paint);box(6,16,12,3,paint);box(3,16,4,3,light)}
        }else if(shape==='bike'){
            wheel(6);wheel(26);box(12,12,15,4,paint);box(9,9,8,3,dark);box(23,7,2,7,rim);box(20,6,6,2,paint);box(25,9,4,2,light);
        }else{
            if(shape==='train'){cabin(6);box(4,4,14,2,paint);box(3,21,33,1,dark)}
            else cabin(17);
            box(3,11,32,5,paint);box(32,12,3,2,light);
            if(i===4||i===2)box(5,6,11,6,rim);
            if(shape==='track'||i===6){box(4,14,30,6,dark);for(let n=6;n<33;n+=5)box(n,15,3,4,rim)}
            else {wheel(6);wheel(24);if(shape==='truck'||shape==='train')wheel(14)}
            if(shape==='amphi')box(3,21,32,1,glass);
        }
        return '<svg viewBox="0 0 40 22" aria-hidden="true" shape-rendering="crispEdges">'+data+'</svg>';
    }
    function render(){
        [...nav.children].forEach((b,j)=>b.setAttribute('aria-pressed',String(tab===j)));
        stock.replaceChildren();
        list.forEach((m,i)=>{
            const category=[0,1,2,2,3,3,3,1][m.gear];
            if(tab&&tab!==category)return;
            const b=document.createElement('button');
            b.type='button';b.dataset.demo=i;
            b.innerHTML=art(m,i)+'<span><b></b><small></small></span>';
            b.querySelector('b').textContent=m.label;
            b.querySelector('small').textContent=m.info;
            b.onclick=()=>{pending='Demo'+String.fromCharCode(65+i);close()};
            stock.appendChild(b);
        });
        stock.scrollTop=0;
    }
    function open(){
        if(button.hidden||panel.open||paused||!playing)return;
        if(!built){
            ['전체 '+list.length,'육상 · 철도','수상 · 잠수','항공 · 우주'].forEach((name,n)=>{
                const b=document.createElement('button');b.type='button';b.textContent=name;
                b.onclick=()=>{tab=n;render()};nav.appendChild(b);
            });
            render();built=true;
        }
        resetInput();panel.showModal();document.exitPointerLock?.();
    }
    function close(){
        resetInput();panel.close();button.blur();
        if(!touch&&playing&&!paused)grab();
    }
    button.dataset.mobile=String(touch);
    button.onclick=open;$('hcLeave').onclick=close;
    panel.oncancel=e=>{e.preventDefault();close()};
    window.addEventListener('keydown',e=>{
        if(!panel.open&&(e.code!=='KeyJ'||button.hidden||paused))return;
        e.stopImmediatePropagation();
        if(e.repeat)return;
        if(e.code==='KeyJ'||e.code==='Escape'){e.preventDefault();panel.open?close():open()}
    },true);
    return {
        sync(s){
            const hide=!playing||paused||$('hud').hidden||!s?.canVisit||s.storyScene||s.mapOpen||s.questOpen||s.bagOpen;
            button.hidden=!!hide;
            if(hide&&panel.open)panel.close();
        },
        input(v){
            if(!panel.open&&!pending)return v;
            const buttons=pending?[pending]:[];pending='';
            return {buttons,move:[0,0],look:v.look,hover:-1};
        }
    };
})();
