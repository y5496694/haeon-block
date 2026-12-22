    if(y.voyage.active&&!y.voyage.zone()&&!w.state.yes("space")&&(B::starGate()-camera.eye).sq()<145*145){
        frame=M::pose(B::starGate());
        box(Ink,{0,.045f,0},{5,.1f,5});
        for(float side:{-1.f,1.f}){
            box(Mint,{side*2.28f,.12f,0},{.28f,.05f,4.8f});
            box(Mint,{0,.12f,side*2.28f},{4.8f,.05f,.28f});
            box(DarkBlue,{0,2.66f,side*2.33f},{.64f,5.32f,.54f});
            box(Glow,{0,4.99f,side*2.33f},{.73f,.69f,.66f});
        }
        box(White,{0,5.63f,0},{.84f,.54f,5.2f});
        frame=frame*M::pose({0,4.05f+.24f*sinf(w.frame*.044f),0},Q::axis(up,w.frame*.018f));
        box(Glow,{},{1.04f,1.04f,1.04f},{45,0,45});
        for(int i=0;i<8;++i){
            float a=i*tau/8.f;
            box(Mint,{1.29f*cosf(a),.43f*sinf(a),1.29f*sinf(a)},one*.2f);
        }
    }
    if(!w.state.yes("space"))for(const auto& [id,v]:y.townsfolk){
        if(v.job==B::CivilHeli&&(v.home-camera.eye).sq()<60*60){
            frame=M::pose(v.home);
            box(White,{0,.055f,0},{2.6f,.04f,.55f});
            for(float side:{-1.f,1.f})box(White,{side*1.33f,.055f,0},{.58f,.04f,3.8f});
        }
        if(v.job==B::CivilRail)for(float z:{-36.f,36.f}){
            auto stop=v.end+V{0,0,z};
            if((stop-camera.eye).sq()>65*65)continue;
            frame=M::pose(stop);
            for(float side:{-1.f,1.f}){
                box(Sun,{side*2.28f,.045f,0},{.36f,.085f,7.93f});
                for(float t:{-3.f,-1.f,1.f,3.f})box(Ink,{side*2.28f,.095f,t},{.36f,.025f,.64f});
            }
        }
        if(!B::traffic(v)||v.hp<=0||(v.feet-camera.eye).sq()>(scene.webSimple?66*66:125*125)||dot(v.feet-camera.eye,camera.forward)<-8)continue;
        bool air=B::helicopter(v);
        frame=M::pose(v.feet,Q::axis(up,v.yaw*rad));
        // Seated resident, removed along with the actor on takeover.
        float h=air?1.17f:v.job==B::CivilSub?1.2f:1.5f;
        box(B::patrolVehicle(v)?DarkBlue:Leaf,{-1,h+.97f,-2},{.84f,.82f,.53f});
        box(Ivory,{-1,h+1.69f,-2},{.74f,.73f,.74f});
        box(B::patrolVehicle(v)?Blue:Bark,{-1,h+2.01f,-2},{.8f,.21f,.79f});
        for(float side:{-1.f,1.f}){
            box(Ink,{-1+side*.15f,h+1.7f,-2.38f},{.09f,.13f,.05f});
            if(B::patrolVehicle(v))box(((w.frame/15)%2)==(side>0)?Hot:Glow,
                {side*.43f,h+.18f,2},{.77f,.25f,.4f});
        }
        if(v.alert||v.hurt){
            frame=M::pose(v.feet+up*(air?5.7f:4.2f),Q::axis(up,w.yaw*rad));
            box(Ink,{},{2.69f,.4f,.06f});
            float ratio=v.hp/v.maxHp;
            box(Hot,{-1.27f*(1-ratio),-.084f,.046f},{2.54f*ratio,.126f,.05f});
            if(v.armor.charge>0)box(Glow,{-1.27f*(1-v.armor.charge),.084f,.046f},{2.54f*v.armor.charge,.117f,.05f});
            if(v.muzzle)box(Sun,{0,air?-5.28f:-.97f,0},one*.44f,{0,0,45});
        }
    }
    frame={};
