    if(!w.state.yes("space"))for(const auto& [id,v]:y.townsfolk){
        if(!B::traffic(v)||v.hp<=0||(v.feet-camera.eye).sq()>129*129||dot(v.feet-camera.eye,camera.forward)<-9)continue;
        bool air=v.job==B::PoliceHeli;
        bool flash=(w.frame/(v.alert?6:23))%2;
        int base=v.hurt?Hot:v.hp<v.maxHp*.32f?Steel:DarkBlue;
        bool civil=v.job==B::CivilCar;
        if(civil&&!v.hurt)base=v.persona==1?Orange:v.persona==2?Leaf:Blue;
        int livery=v.hurt?Orange:civil?base:White;
        auto body=M::pose(v.feet,Q::axis(up,v.yaw*rad));
        frame=body;
        if(air){
            box(base,{0,1.4f,0},{3.5f,1.62f,5.45f});
            box(livery,{0,2.21f,0},{3.57f,.59f,5.15f});
            box(Glass,{0,2.39f,-1.4f},{3.22f,1.14f,2.6f});
            box(Ink,{0,2.33f,-2.71f},{.14f,1.13f,.18f},{-10,0,0});
            box(livery,{0,3.f,0},{3.42f,.25f,4.86f});
            box(base,{0,3.26f,.53f},{2.28f,.44f,2.87f});
            box(base,{0,1.88f,4.42f},{.63f,.68f,4.87f},{-12,0,0});
            box(livery,{0,3.08f,6.54f},{.28f,2.4f,1.12f},{22,0,0});
            box(Hot,{0,4.21f,6.95f},{.35f,.21f,.49f});
            cyl(Steel,{0,3.7f,.05f},.42f,.91f);
            for(float s:{-1.f,1.f}){
                cord(Steel,{1.06f*s,.79f,0},{1.78f*s,.15f,0},.2f);
                cord(Rubber,{1.78f*s,.14f,-2.69f},{1.78f*s,.14f,2.58f},.23f);
                box(s>0?Hot:Glow,{s*1.83f,1.76f,1.68f},{.15f,.24f,.68f});
                box(Sun,{s*1.79f,1.47f,.12f},{.07f,.55f,.55f},{45,0,0});
            }
            for(int j=0;j<4;++j){
                frame=body*M::pose({0,4.04f,0},Q::axis(up,j*tau/4+w.frame*.42f));
                box(Ink,{3.16f,0,0},{6.1f,.14f,.39f});
                box(Sun,{6.07f,0,0},{.49f,.17f,.43f});
                frame=body*M::pose({.21f,3,6.48f},Q::axis(right,j*tau/4-w.frame*.71f));
                box(Steel,{0,.46f,0},{.14f,.95f,.18f});
            }
            frame=body;
            cyl(v.alert?Sun:Bright,{0,.56f,-2.16f},.58f,.39f);
        }else{
            box(Rubber,{0,.57f,0},{2.38f,.67f,4.88f});
            box(base,{0,1.f,0},{2.6f,.86f,4.78f});
            box(Glass,{0,1.81f,.01f},{2.28f,.83f,2.92f});
            box(livery,{0,2.24f,.18f},{2.39f,.19f,2.56f});
            box(Ink,{0,1.72f,1.45f},{2.29f,.8f,.31f},{-16,0,0});
            box(Ink,{0,1.f,-2.42f},{1.27f,.42f,.13f});
            if(!civil)box(Sun,{0,1.45f,-1.88f},{.54f,.07f,.54f},{0,45,0});
            for(float s:{-1.f,1.f}){
                box(livery,{s*1.29f,1.12f,0},{.09f,.69f,3.08f});
                if(!civil)box(Sun,{s*1.35f,1.15f,-.15f},{.08f,.47f,.47f},{45,0,0});
                box(Bright,{s*.93f,1.07f,-2.41f},{.59f,.3f,.11f});
                box(Hot,{s*.9f,1.08f,2.4f},{.61f,.28f,.13f});
                box(Ink,{s*1.13f,1.8f,.06f},{.15f,.93f,.15f});
                box(livery,{s*1.14f,1.79f,-1.34f},{.14f,1.04f,.2f},{23,0,0});
                for(float axle:{-1.f,1.f}){
                    V p{s*1.22f,.56f,axle*1.52f};
                    cyl(Rubber,p,1.13f,.39f,{0,0,90});
                    cyl(Alloy,p+right*(s*.2f),.65f,.08f,{0,0,90});
                    box(Steel,p+right*(s*.25f),{.057f,.14f,.54f},{-v.phase*105.f,0,0});
                }
            }
        }
        if(civil){
            box(Ivory,{0,1.01f,2.46f},{.77f,.26f,.07f});
            box(Ink,{0,2.342f,.21f},{1.8f,.07f,1.45f});
            for(float side:{-1.f,1.f})box(Steel,{side*1.36f,1.77f,-1.19f},{.4f,.19f,.25f});
        }else for(int side:{-1,1}){
            bool on=flash==(side>0);
            int light=side>0?(on?Hot:Red):(on?Glow:Blue);
            box(light,{.43f*side,air?3.27f:2.47f,air?-1.69f:0.f},{.77f,.25f,.4f});
        }
        if(v.alert||v.hurt){
            frame=M::pose(v.feet+up*(air?5.5f:3.4f),Q::axis(up,w.yaw*rad));
            box(Ink,{},{2.69f,.4f,.06f});
            float ratio=v.hp/v.maxHp;
            box(Hot,{-1.27f*(1-ratio),-.084f,.046f},{2.54f*ratio,.126f,.05f});
            if(v.armor.charge>0)box(Glow,{-1.27f*(1-v.armor.charge),.084f,.046f},{2.54f*v.armor.charge,.117f,.05f});
            if(v.muzzle)box(Sun,{0,air?-5.28f:-.97f,0},one*.44f,{0,0,45});
        }
    }
    frame={};
