    if(y.voyage.active&&y.voyage.playing()&&eyePosition.y<98.f&&eyePosition.y>-18.f){
        using Flora=B::Voyage;
        const auto& world=y.voyage;
        const float now=world.clock/60.f;
        for(auto& [key,ch]:world.chunks){
            if(ch.meadow.empty()||B::flat(V{32.f*key.first+16,0,32.f*key.second+16}-eyePosition).sq()>49*49)continue;
            for(auto c:ch.meadow){
                if((c.center()-eyePosition).sq()>27*27)continue;
                int type=world.wildPlant(c);
                if(!type)continue;
                V root=world.plantRoot(c);
                if(y.waterAt(root+up*.2f))continue;
                bool close=(root-eyePosition).sq()<14*14;
                unsigned h=Flora::hash(c.x,c.z);
                float wind=sinf(now*1.9f+.17f*root.x+.23f*root.z);
                frame=M::pose(root,Q::axis(up,(h%360)*rad));
                if(type==Flora::Bramble){
                    box(Pine,{0,.34f,0},{1.08f,.63f,.87f});
                    box(Leaf,{wind*.025f,.73f,0},{.84f,.34f,.73f},{0,13,0});
                    if(!y.foraged.contains(c)){
                        for(int j=0;j<(close?6:3);++j){
                            float a=j*2.39f;
                            V at{cosf(a)*.51f,.55f+(j%3)*.105f,sinf(a)*.45f};
                            box(j%3?Red:Orange,at,one*.195f,{0,31.f*j,0});
                            if(close)box(Mint,at+up*.12f,{.16f,.065f,.133f});
                        }
                    }
                }else if(type==Flora::GoldenCap){
                    if(y.foraged.contains(c))continue;
                    for(int j=0;j<(close?3:2);++j){
                        float height=.32f+.12f*j;
                        V p{.41f*(j-1),0,.24f*(j%2)};
                        box(Ivory,p+up*(height*.5f),{.17f,height,.17f},{0,0,5.f-6*j});
                        box(Orange,p+up*height,{.36f,.16f,.36f},{0,26,0});
                        box(Sun,p+up*(height+.105f),{.49f,.1f,.48f},{0,0,7.f*j-9});
                    }
                }else if(type==Flora::Lupine){
                    int petals=h%3?Plum:Blue;
                    for(int j=0;j<2;++j){
                        V p{.36f*j,.005f,.3f*j};
                        V tip=p+V{wind*.11f,.84f+j*.31f,0};
                        cord(Leaf,p,tip,.066f);
                        box(petals,tip,{.29f,.43f,.3f},{0,0,-7*wind});
                        if(close)box(Ivory,tip+up*.26f,one*.168f);
                    }
                }else if(type==Flora::Spurge){
                    box(Pine,{0,.54f,0},{.45f,1.11f,.45f});
                    box(Leaf,{.33f,.46f,0},{.54f,.23f,.22f});
                    box(Leaf,{.54f,.69f,0},{.23f,.57f,.23f});
                    box(Red,{0,1.16f,0},{.31f,.17f,.31f},{0,24,0});
                }else{
                    bool ice=type==Flora::IceBell;
                    for(int j=0;j<(close?5:3);++j){
                        float a=j*2.4f,lean=(ice?.13f:.34f);
                        V p{lean*sinf(a),.28f+.048f*j,lean*cosf(a)};
                        box(ice?Foam:j%2?Leaf:Pine,p,{.24f,.78f,.14f},{ice?21.f:47.f+wind*5,a/rad,0});
                    }
                    if(ice)box(y.night()?Glow:Blue,{0,.88f,0},one*.29f,{0,45,0});
                }
            }
        }
        for(const auto& f:y.wildlife){
            float d=(f.p-eyePosition).sq();
            if(!f.hp||f.marine()||d>42*42||d<.12f)continue;
            bool hare=f.species==B::Hare,stag=f.species==B::Stag,fox=f.species==B::Fox,boar=f.species==B::Boar;
            if(!hare&&!stag&&!fox&&!boar)continue;
            const bool detail=d<24*24;
            float stride=std::min(1.f,B::flat(f.v).len()*.45f),swing=sinf(f.phase)*stride;
            float idle=sinf(now*1.65f+f.home.z);
            float half=f.info().extent.y;
            int fur=hare?(world.planet==3?White:Ivory):fox?Orange:stag?Earth:Bark;
            if(f.hurt>8)fur=Hot;
            int belly=boar?Earth:Ivory;
            V body=hare?V{.55f,.54f,.76f}:stag?V{.9f,.93f,1.64f}:fox?V{.58f,.59f,1.13f}:V{1.19f,1.02f,1.82f};
            V head=hare?V{.53f,.49f,.5f}:stag?V{.57f,.62f,.71f}:fox?V{.68f,.56f,.61f}:V{.91f,.78f,.72f};
            float lift=.022f*idle+.053f*fabsf(swing),y0=half*.12f;
            frame=M::pose(f.p+up*lift,f.facing());
            M base=frame;
            box(fur,up*y0,body);
            if(detail)box(belly,{0,y0-body.y*.412f,-.043f},{body.x*.84f,body.y*.24f,body.z*.94f});
            for(float sign:{-1.f,1.f}){
                if(stag&&detail)for(int j=0;j<4;++j)
                    box(Ivory,{sign*.455f,.32f+.12f*(j%2),.34f*j-.52f},one*.104f);
                for(float fore:{-1.f,1.f}){
                    float walk=hare?fore*std::clamp(f.v.y*.28f,-1.f,1.f):fore*sign*swing;
                    float width=body.x*(hare&&fore>0?.38f:.23f);
                    float leg=half+y0-body.y*.25f;
                    V hip{sign*body.x*.31f,y0-body.y*.25f,fore*body.z*.335f};
                    frame=base*M::pose(hip,Q::axis(right,walk*.58f));
                    box(fur,{0,-leg*.46f,0},{width,leg*.94f,width*1.08f});
                    if(detail)box(hare?Ivory:Ink,{0,-leg*.92f,-width*.18f},{width*1.07f,leg*.23f,width*(hare?1.89f:1.19f)});
                    frame=base;
                }
            }
            if(fox){
                frame=base*M::pose({0,.13f,.42f},Q::euler({-17+8*idle,swing*21+idle*9,0}));
                box(fur,{0,0,.39f},{.39f,.42f,.78f});
                box(Ivory,{0,0,.89f},{.31f,.33f,.28f});
                frame=base;
            }else box(boar?Earth:White,{0,.16f*half,body.z*.51f},one*(hare?.247f:.29f));
            V neck{0,stag?.55f:hare?.25f:boar?.14f:.22f,-body.z*.43f};
            float nod=boar&&(f.windup||f.burst)?-24.f:stag&&stride<.15f&&!f.fed?-36.f+29.f*idle:idle*6;
            frame=base*M::pose(neck,Q::euler({nod,7*idle,0}));
            if(stag)box(fur,{0,.19f,-.09f},{.47f,.8f,.5f},{-19,0,0});
            frame=frame*M::pose({0,stag?.59f:0,-head.z*.23f});
            box(fur,{},head);
            float snout=boar?.39f:fox?.32f:stag?.34f:.17f;
            box(boar?Earth:belly,{0,-head.y*.24f,-head.z*.5f},{head.x*.73f,head.y*.48f,snout});
            if(detail){
                box(hare?Skin:Ink,{0,-head.y*.15f,-head.z*.5f-snout*.52f},{head.x*.28f,.114f,.096f});
                if(boar)box(Ink,{0,.48f,.61f},{.25f,.24f,1.4f},{4,0,0});
            }
            for(float sign:{-1.f,1.f}){
                V eye{sign*head.x*.34f,.063f,-head.z*.51f};
                box(f.hunting?Hot:Ink,eye,one*(boar?.15f:.113f));
                if(detail)box(Bright,eye+V{.02f,.027f,-.06f},one*.041f);
                V ear{sign*head.x*.395f,head.y*.52f,head.z*.19f};
                if(hare){
                    box(fur,ear+up*.22f,{.142f,.57f,.16f},{-11+idle*8,0,-sign*12});
                    if(detail)box(Skin,ear+V{sign*.02f,.225f,-.094f},{.07f,.41f,.04f},{-11+idle*8,0,-sign*12});
                }else if(stag){
                    box(fur,ear+right*sign*.21f,{.48f,.16f,.22f},{0,0,sign*22});
                    box(Dune,ear+V{sign*.13f,.35f,0},{.105f,.89f,.099f},{11,0,-sign*19});
                    box(Dune,ear+V{sign*.31f,.42f,0},{.47f,.102f,.113f},{0,0,sign*32});
                    if(detail)box(Dune,ear+V{sign*.46f,.62f,0},{.096f,.35f,.1f});
                }else{
                    box(fox?Ink:fur,ear,{.22f,fox?.41f:.245f,.205f},{0,0,-sign*21});
                    if(fox)box(fur,ear+V{0,-.041f,-.032f},{.235f,.31f,.21f},{0,0,-sign*21});
                    if(boar)box(Ivory,{sign*.36f,-.17f,-.45f},{.113f,.4f,.129f},{-19,0,-sign*17});
                }
            }
            float rise=half+(stag?.99f:.57f);
            frame=M::pose(f.p+up*rise,Q::axis(up,w.yaw*rad));
            if(f.fed){
                float pulse=1.f+.13f*idle;
                box(Red,{},V{.22f,.22f,.07f}*pulse,{0,0,45});
                for(float side:{-1.f,1.f})box(Red,V{side*.1f,.08f,0}*pulse,V{.16f,.147f,.07f}*pulse);
            }else if(f.windup||f.burst){
                box(Hot,up*.51f,{.16f,.43f,.16f});box(Hot,up*.18f,one*.16f);
            }
            if(f.hunting||f.hurt){
                float hp=f.hp/f.info().health;
                box(Ink,{},{1.48f,.135f,.06f});
                box(Hot,{(hp-1)*.7f,0,0},{1.4f*hp,.087f,.075f});
            }
        }
        frame={};
    }
