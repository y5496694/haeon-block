    // A broken ring radiates out from each echo. The gold return leaves
    // the ordinary, fully movable chest unobstructed for opening and pickup.
    if(eyePosition.y<-4.f&&y.voyage.playing()&&y.chartActive()){
        int nearest=y.closestEcho(w.player.feet);
        for(int n=0;n<3;++n){
            if(nearest<0||(n==2?nearest!=2:(y.salvage.mask&(1<<n))!=0))continue;
            bool gold=n==2;
            V site=y.sounding(n);
            if((site-eyePosition).sq()>36*36)continue;
            float t=y.voyage.clock/60.f+n*2.15f;
            float pulse=t*.59f-floorf(t*.59f);
            float scale=gold?1.43f:1.f;
            int tint=gold?Sun:Glow;
            V core=site+up*((gold?2.7f:0.f)+.18f*sinf(t*2.8f));
            frame=M::pose(core,Q::axis(up,t*.88f));
            box(tint,{},{.64f,.64f,.64f},{45,0,35});
            for(float side:{-1.f,1.f}){
                box(Bright,up*(side*.82f),one*.26f,{0,0,45});
                box(gold?Orange:Mint,up*(side*.62f),{.54f,.07f,.54f},{0,45,0});
            }
            for(int i=0;i<16;++i){
                float a=i*tau/16;
                V radial{cosf(a),0,-sinf(a)};
                float r=scale*(.82f+pulse*1.57f);
                box(tint,radial*r-up*(.63f-.62f*pulse),{.085f,.1f,r*.24f},{0,a/rad,0});
                float rise=t*.34f+i*.387f;rise-=floorf(rise);
                box(i%2?Bright:tint,radial*(scale*.92f+.14f*sinf(t*2+i))+up*(4.7f*rise-.7f),
                    one*(.05f+.09f*(1-rise)),{0,0,t*45});
            }
            if((core-eyePosition).sq()<16*16)
                localLight({core,gold?V{2.7f,1.64f,.33f}:V{.26f,2.11f,2.77f},up,7,-2});
        }
        frame={};
    }
