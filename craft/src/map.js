    function teammates(expanded,dpi,yaw){
        if(!packet?.players?.[packet.id])return;
        const team=Object.entries(packet.players),self=packet.players[packet.id];
        const a=yaw*Math.PI/180,c=Math.cos(a),sn=Math.sin(a);
        const k=(expanded?(packet.zone>=4?.69:.42):2)*scale;
        plot.save();
        plot.setTransform(dpi,0,0,dpi,137*dpi,112*dpi);
        plot.beginPath();plot.rect(-137,-112,274,224);plot.clip();
        const used=[];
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
            const u=Math.min(133-w/2,Math.max(-133+w/2,x));
            let v=y<-84?y+16:y-16;
            for(let j=0;j<=14;j++){
                const t=v+(j%2?1:-1)*Math.ceil(j/2)*13;
                if(Math.abs(t)>104||used.some(b=>Math.abs(b[1]-t)<12&&Math.abs(u-b[0])<(w+b[2])/2+1))continue;
                v=t;break;
            }
            used.push([u,v,w]);plot.strokeStyle=color;plot.lineWidth=.8;
            plot.beginPath();plot.moveTo(x,y);plot.lineTo(u,v);plot.stroke();
            plot.fillStyle='#192126ef';plot.fillRect(u-w/2,v-5.7,w,11.4);
            plot.fillStyle=color;plot.fillText(label,u,v+.4,w-3);
        }
        plot.restore();
    }
