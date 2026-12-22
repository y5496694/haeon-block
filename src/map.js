    function teammates(expanded,dpi,yaw,shapes){
        if(!packet?.players?.[packet.id])return;
        const team=Object.entries(packet.players),self=packet.players[packet.id];
        const a=yaw*Math.PI/180,c=Math.cos(a),sn=Math.sin(a);
        const k=(expanded?(packet.zone>=4?.69:.42):2)*scale;
        plot.save();
        plot.setTransform(dpi,0,0,dpi,137*dpi,112*dpi);
        plot.beginPath();plot.rect(-137,-112,274,224);plot.clip();
        // Reserve the player's arrow, labels and map icons in zoomed chart units.
        const used=[[panX,panY,24*scale,24*scale]];
        if(expanded)for(const [type,,x,z,r,text] of shapes){
            if(z>=112)continue;
            if(type==='t')used.push([x*scale+panX,z*scale+panY,Math.max(22,text.length*r*.92+9)*scale,(r+7)*scale]);
            if(type==='c'&&!text&&r>=6&&r<18)used.push([x*scale+panX,z*scale+panY,2*r*scale,2*r*scale]);
        }
        let count=0;
        for(const [id,p] of team){
            if(id===packet.id)continue;
            const dx=p.at[0]-self.at[0],dz=p.at[2]-self.at[2];
            let x=(c*dx-sn*dz)*k+panX,y=(sn*dx+c*dz)*k+panY;
            const clamp=Math.max(1,Math.abs(x)/128,Math.abs(y)/103);
            x/=clamp;y/=clamp;
            let color=['#ffe67a','#ffb59b','#acdeff','#c7a9ff','#ffabd8','#b7ff97','#f9f5ea'][count++];
            const size=expanded?3.4:6;
            plot.fillStyle='#1c2222';plot.fillRect(x-size-1,y-size-1,2*size+2,2*size+2);
            plot.fillStyle=color;plot.fillRect(x-size,y-size,size*2,size*2);
            if(!expanded)continue;
            const label=(team.some(([i,t])=>i!==id&&t.name===p.name)?multiplayer.tag(p.name,id):p.name)+'  '+Math.round(Math.hypot(dx,dz))+'m';
            plot.font='bold 7.2px "Malgun Gothic",sans-serif';
            const w=Math.min(115,plot.measureText(label).width+7);
            const bound=t=>Math.min(133-w/2,Math.max(-133+w/2,t));
            let u=bound(x),v=y<-84?y+16:y-16,best=Infinity;
            for(const offset of [0,1,-1,2,-2,3,-3]){
                const X=bound(x+offset*(w/2+12));
                for(let j=-14;j<=14;j++){
                    const Y=y+13*j;
                    if(Math.abs(Y)>104||(!j&&!offset))continue;
                    const cost=Math.hypot(Y-y,X-x)+(Y>y?1:0);
                    if(cost>=best||used.some(b=>Math.abs(b[1]-Y)<(12+b[3])/2+1&&Math.abs(X-b[0])<(w+b[2])/2+2))continue;
                    u=X;v=Y;best=cost;
                }
            }
            used.push([u,v,w,12]);plot.strokeStyle=color;plot.lineWidth=.8;
            plot.beginPath();plot.moveTo(x,y);plot.lineTo(Math.min(u+w/2-2,Math.max(u-w/2+2,x)),v);plot.stroke();
            plot.fillStyle='#192126ef';plot.fillRect(u-w/2,v-5.7,w,11.4);
            plot.fillStyle=color;plot.fillText(label,u,v+.4,w-3);
        }
        plot.restore();
    }
