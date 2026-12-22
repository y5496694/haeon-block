    if(y.voyage.active&&y.voyage.playing()&&eyePosition.y<5.f){
        using Ocean=B::Voyage;
        const auto& sea=y.voyage;
        const float swell=sea.clock/60.f;
        for(auto& [k,ch]:sea.chunks){
            if(ch.gardens.empty()||B::flat(V{32.f*k.first+16,0,32.f*k.second+16}-eyePosition).sq()>44*44)continue;
            for(auto cell:ch.gardens){
                V root=cell.center()+up;
                float d=(root-eyePosition).sq();
                if(d>21*21)continue;
                int garden=sea.seaPlant(cell);
                if(!garden)continue;
                unsigned seed=Ocean::hash(cell.x+41,cell.z);
                frame=M::pose(root,Q::axis(up,(seed%360)*rad));
                float wave=sinf(swell*1.52f+cell.x*.38f+cell.z*.57f);
                if(garden==1){
                    for(int j=-1;j<=1;++j){
                        float h=1.18f+.13f*((seed>>(j+4))%5);
                        float drift=.26f*j+.17f*wave;
                        V stem{.36f*j,0,0},bend=stem+V{drift*.38f,.53f*h,.07f*j};
                        V tip=bend+V{drift*.77f,.45f*h,.13f*wave};
                        cord(Pine,stem,bend,.13f);
                        cord(Leaf,bend,tip,.135f);
                        if(d<14*14){
                            box(j?Leaf:Mint,bend+V{.14f,.08f,0},{.22f,.5f,.085f},{0,15,-41});
                            box(Leaf,tip-right*.08f,{.18f,.46f,.08f},{0,0,26-19*wave});
                        }
                    }
                }else if(garden==2){
                    int m=seed%2?Orange:Red;
                    box(m,{0,.44f,0},{.29f,.92f,.24f});
                    for(float side:{-1.f,1.f}){
                        box(m,{side*.38f,.48f,0},{.64f,.17f,.22f},{0,0,17*side});
                        box(m,{side*.67f,.84f,0},{.18f,.66f,.22f});
                        if(d<16*16)box(Sun,{side*.67f,1.17f,0},{.19f,.13f,.24f});
                    }
                    box(Ivory,{0,.98f,0},one*.25f);
                }else{
                    for(int j=-1;j<=1;++j){
                        float h=1.12f+.18f*j+.075f*wave;
                        V p{.48f*j,h,.18f*wave};
                        cord(Plum,{.38f*j,0,0},p,.27f);
                        box(Glow,p,{.33f,.21f,.33f},{0,31.f*j,0});
                        if(d<12*12)hoop(Ivory,p+up*.15f,.35f);
                    }
                    if(d<9*9)localLight({root+up*1.64f,{.32f,1.15f,1.73f},up,4,-2});
                }
            }
        }
        for(auto& f:y.wildlife){
            float d=(f.p-eyePosition).sq();
            if(!f.marine()||!f.hp||d>34*34||d<.14f)continue;
            float stroke=sinf(f.phase),tail=sinf(f.phase-.8f);
            float pitch=std::clamp(f.v.y*6.f,-22.f,22.f);
            frame=M::pose(f.p,f.facing()*Q::axis(right,pitch*rad));
            auto tint=[&](int paint){return f.hurt>9?int(Hot):paint;};
            auto eyes=[&](float width,float h,float z,float dim){
                for(float side:{-1.f,1.f}){
                    box(Ivory,{width*side,h,z},one*dim);
                    box(f.hunting?Hot:Ink,{(width+.06f*dim)*side,h,z-.22f*dim},one*(.79f*dim));
                }
            };
            if(f.species==B::Sunfish){
                int coat=tint(int(f.home.x)%2?Orange:Blue);
                box(coat,{},{.61f,.77f,1.18f});
                box(Sun,{0,.45f,.02f},{.12f,.22f,.71f},{-20,0,0});
                box(Ivory,{0,0,-.15f},{.64f,.78f,.21f});
                box(Sun,{.17f*tail,0,.78f},{.17f,.59f,.49f},{0,tail*28.f,0});
                if(d<22*22){
                    eyes(.27f,.09f,-.43f,.153f);
                    for(float side:{-1.f,1.f})box(Sun,{side*.34f,-.064f,.12f},{.21f,.11f,.5f},{0,side*23,side*stroke*21});
                }
            }else if(f.species==B::RayFish){
                box(tint(Blue),{},{.95f,.43f,1.88f});
                box(White,{0,-.2f,-.21f},{.89f,.18f,1.44f});
                for(float side:{-1.f,1.f}){
                    V wing{side*.83f,.19f*stroke,.03f};
                    box(tint(DarkBlue),wing,{.93f,.21f,1.53f},{0,-19*side,stroke*side*24});
                    box(Mint,{side*1.51f,.41f*stroke+.1f*tail,.29f},{.58f,.14f,.85f},{0,-22*side,tail*side*42});
                    for(int i=0;i<3;++i)box(Glow,wing+V{0,.132f,.38f*i-.4f},one*.104f);
                }
                eyes(.37f,.18f,-.69f,.19f);
                cord(DarkBlue,{0,.07f,.71f},{tail*.26f,.04f,2.37f},.12f);
            }else if(f.species==B::Jelly){
                float pulse=.9f+.12f*stroke;
                box(tint(Plum),{0,.24f,0},{pulse,.52f,pulse});
                box(Glow,{0,.52f,0},{.59f,.16f,.59f});
                hoop(Mint,{0,.018f,0},pulse*1.24f);
                for(int j=0;j<5;++j){
                    V p{.34f*sinf(j*1.257f),0,.34f*cosf(j*1.257f)};
                    V b=p+V{stroke*.13f,-.53f,0};
                    cord(j%2?Glow:Mint,p,b,.085f);
                    if(d<20*20)cord(Ivory,b,b+V{tail*.21f,-.44f-.094f*stroke,0},.056f);
                }
                if(d<11*11)localLight({f.p+up*.51f,{.57f,1.33f,2.46f},up,5,-2});
            }else if(f.species==B::Shark){
                box(tint(Steel),{0,0,0},{1.31f,1.18f,2.68f});
                box(tint(Alloy),{0,0,-1.43f},{1.2f,.75f,1.19f});
                box(Ivory,{0,-.48f,-.09f},{1.22f,.4f,2.49f});
                box(DarkBlue,{0,.79f,.13f},{.16f,.91f,.64f},{23,0,0});
                for(float side:{-1.f,1.f}){
                    box(Steel,{side*.92f,-.14f,-.16f},{1.07f,.17f,.77f},{0,-29*side,side*(-14+stroke*6)});
                    for(int j=0;j<3;++j)box(DarkBlue,{side*.663f,.24f,.36f*j-.76f},{.067f,.56f,.09f},{-16,0,0});
                }
                box(Steel,{.25f*stroke,.05f,1.75f},{.62f,.72f,1.3f},{0,stroke*23,0});
                for(float s:{-1.f,1.f})box(DarkBlue,{.44f*stroke+.23f*tail,.36f*s,2.39f},
                    {.18f,.88f,.44f},{s*25,tail*29,0});
                eyes(.54f,.17f,-1.7f,.24f);
            }else{
                box(tint(Plum),{},{1.67f,1.47f,1.87f});
                box(DarkBlue,{0,.21f,-.85f},{1.54f,.82f,.67f});
                box(Blue,{tail*.21f,0,1.24f},{.39f,1.23f,.74f},{0,tail*32,0});
                eyes(.68f,.35f,-.98f,.39f);
                V lure{.21f*tail,1.02f+stroke*.085f,-1.21f};
                cord(Plum,{0,.69f,-.25f},{0,1.51f,-.52f},.1f);
                cord(Plum,{0,1.51f,-.52f},lure,.09f);
                box(f.windup?Hot:Glow,lure,one*.34f,{0,36,0});
                if(d<17*17)localLight({frame*lure,{.07f,2.47f,2.8f},up,6,-2});
            }
            if(!f.info().damage)continue;
            bool shark=f.species==B::Shark;
            float z=shark?-1.86f:-1.04f;
            float gap=f.windup||f.burst?.49f:.14f;
            box(Ink,{0,-.29f-gap*.5f,z},{1.06f,gap,.38f});
            box(Ivory,{0,-.34f-gap,z},{1.11f,.19f,.45f});
            for(int j=-2;j<=2;++j)box(Bright,{j*.19f,-.33f,z-.22f},{.113f,.185f,.079f},{0,0,14});
            if(f.windup){
                float rise=f.info().extent.y+1.2f+.1f*sinf(swell*20);
                box(Hot,{0,rise,0},{.21f,.51f,.21f});
                box(Hot,{0,rise-.47f,0},one*.21f);
            }
            if(f.hurt||f.hunting){
                frame=M::pose(f.p+up*(f.info().extent.y+.54f),Q::axis(up,w.yaw*rad));
                float health=f.hp/f.info().health;
                box(Ink,{},{2.16f,.18f,.05f});
                box(Hot,{health-1,0,0},{2*health,.126f,.064f});
            }
        }
        frame={};
    }
