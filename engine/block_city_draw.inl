        // Civic beacons use the same locations for interaction, rendering and map pins.
        if(!w.state.yes("space")){
            const auto& a=y.tale;float tm=y.voyage.clock/60.f+a.age/60.f;
            auto person=[&](V p,float yaw,int i,bool taking,float walk=0.f,const B::Citizen* npc=nullptr){
                float side=sinf(tm*2.1f+i);
                int colors[]={Plum,Orange,Mint,White,Sun,Leaf,Blue,Steel,DarkBlue};
                int color=npc&&npc->hurt?Bright:colors[i];bool elder=i==0,hero=i==8;
                M base=M::pose(p,Q::axis(up,yaw*rad));frame=base;
                for(float h:{-1.f,1.f}){
                    box(Ink,{.22f*h,.38f,-.15f*h*walk},{.39f,.75f,.43f},{-24*walk*h,0,0});
                    box(Rubber,{.22f*h,.13f,-.04f-.27f*h*walk},{.41f,.26f,.56f});
                }
                frame=base*M::pose(up*(.024f*side));
                box(color,{0,1.29f,0},{1,1.16f,.63f});
                if(elder)box(Plum,{0,.71f,0},{1.1f,.62f,.71f});
                box(hero?Orange:Ivory,{0,1.77f,0},{1.04f,.19f,.68f});
                box(Ink,{0,1.02f,0},{1.02f,.15f,.65f});
                box(Sun,{0,1.02f,-.35f},{.26f,.154f,.08f});
                if(!hero)box(elder?Amber:White,{-.21f,1.52f,-.34f},{.16f,.16f,.04f},{0,0,45});
                for(float h:{-1.f,1.f}){
                    V hand{h*.65f,.99f,-.045f+side*.055f+.26f*h*walk};
                    if(npc&&npc->alert){
                        float reach=npc->rifle?.85f:npc->windup?.44f:npc->cooldown>35?1.1f:.64f;
                        hand={h*.39f,1.47f+(h>0&&npc->windup?.39f:0.f),-reach};
                        if(h>0&&!npc->rifle)box(Bark,hand+up*.26f,{.17f,1.04f,.17f},{npc->cooldown>35?-66.f:15.f,0,0});
                    }else if(taking)hand={h*.34f,1.5f,-.83f};
                    else if(elder&&h>0)hand={.69f,1.27f,-.42f};
                    else if(a.scene==B::Conversation&&h<0)hand={h*.64f,1.38f+.1f*side,-.53f};
                    cord(color,{h*.61f,1.68f,0},hand,.38f);
                    box(color,{h*.61f,1.65f,0},{.32f,.36f,.41f});
                    box(Skin,hand,one*.32f);
                    if(elder&&h>0&&(!npc||!npc->alert)){
                        box(Bark,{.74f,.96f,-.58f},{.11f,1.98f,.11f});
                        box(Sun,{.74f,1.98f,-.58f},one*.28f,{0,0,45});
                        box(Glow,{.74f,1.98f,-.74f},one*.13f);
                    }
                }
                frame=frame*M::pose({0,2.18f,0},Q::euler({taking?-15.f:side*4,side*6,0}));
                box(Skin,{}, {.81f,.76f,.72f});
                int hair=elder?Alloy:hero?Ink:i%3==0?Bark:i%3==1?Earth:Ink;
                box(hair,{0,.326f,.016f},{.88f,.23f,.82f});
                box(hair,{0,.038f,.275f},{.84f,.58f,.22f});
                for(float h:{-1.f,1.f}){
                    box(hair,{h*.393f,.116f,-.069f},{.081f,.34f,.42f});
                    box(White,{h*.168f,0,-.365f},{.128f,.12f,.025f});
                    box(Ink,{h*.16f,-.01f,-.385f},{.078f,.109f,.02f});
                    box(hair,{h*.176f,.109f,-.378f},{.195f,.04f,.032f},{0,0,h*(hero?-12.f:6.f)});
                    if(elder)box(White,{h*.154f,-.187f,-.409f},{.31f,.101f,.12f},{0,0,-12*h});
                }
                box(Earth,{0,-.228f,-.371f},{.22f,.048f+fabsf(side)*.044f,.033f});
                if(elder){
                    box(Ivory,{0,-.35f,-.323f},{.42f,.245f,.18f});
                    box(White,{0,-.481f,-.341f},{.28f,.149f,.148f});
                    box(Sun,{0,.433f,0},{.91f,.077f,.84f});
                    box(White,{0,.552f,0},{.32f,.21f,.33f});
                }else if(!hero&&i%2){
                    box(color,{0,.416f,0},{.98f,.133f,.96f});
                    box(color,{0,.521f,0},{.79f,.143f,.76f});
                }
                frame={};
            };
            auto civilHealth=[&](const B::Citizen& g){
                frame=M::pose(g.feet+up*3.44f,Q::axis(up,w.yaw*rad));
                box(Ink,{},{1.93f,.34f,.09f});
                float hp=g.hp/g.maxHp;
                box(Hot,{-.88f*(1-hp),-.05f,.068f},{1.76f*hp,.112f,.045f});
                if(g.armor.tier&&g.armor.charge>0)
                    box(Glow,{-.88f*(1-g.armor.charge),.084f,.068f},{1.76f*g.armor.charge,.08f,.045f});
                frame={};
            };
#include "block_market_draw.inl"
            for(const auto& [id,owner]:y.townsfolk)if(owner.job==B::Motorist&&owner.hp>0&&(owner.feet-w.player.feet).sq()<93*93){
                person(owner.feet,owner.yaw,owner.persona,false,sinf(owner.phase),&owner);
                if(owner.alert&&owner.persona==1)civilHealth(owner);
            }
            if(y.voyage.planet&&!y.voyage.orbital){
                frame=M::pose(y.transferPad(w));cyl(DarkBlue,{},4.5f,.1f);
                for(int n=0;n<3;++n)hoop(Glow,up*(.15f+fmodf(n*.48f+tm*.5f,1.45f)),3.8f-.24f*n);
                for(float h:{-1.f,1.f})box(Blue,{h*2.3f,1,0},{.33f,2,.33f});
            }
            for(int n=0;n<int(a.cities.size());++n){
                auto& city=a.cities[n];if(city.zone()!=y.voyage.zone()||(city.plaza()-w.player.feet).len()>156)continue;
                if(city.sky()&&w.player.feet.y<52)continue;
                if(city.underground&&fabsf(city.plaza().y-w.player.feet.y)>18)continue;
                for(int i=0;i<B::citizens;++i){
                    auto* local=y.residentAt(city.resident(i),city.underground);
                    if(local&&local->hp<=0)continue;
                    V p=local?local->feet:city.resident(i);
                    V toward=w.player.feet-p;
                    float dir=local&&local->alert?local->yaw:B::azimuth(toward.sq()<.01f?-front:toward);
                    person(p,dir,i,false,local?sinf(local->phase):0.f,local);
                    if(local&&local->alert){civilHealth(*local);continue;}
                    frame=M::pose(p,Q::axis(up,dir*rad));
                    auto& job=city.jobs[i];
                    if(job.state==2||a.locked(n,i)||a.scene)continue;
                    float lift=3.48f+.102f*sinf(3*tm+i);
                    if(job.state==1&&!y.jobReady(job)){
                        for(int j=-1;j<=1;++j)box(Glow,{.25f*j,lift,0},one*.142f);
                    }else{
                        int tone=job.state?Glow:Amber;
                        box(tone,{0,lift+.26f,0},{.18f,.56f,.18f});
                        box(tone,{0,lift-.19f,0},one*.19f);
                    }
                    if(job.state==1&&B::offers[job.id].type==B::BeaconRun&&!y.jobReady(job)){
                        V station=city.checkpoint(job.progress);
                        frame=M::pose(station,Q::axis(up,-job.progress*pi*.5f));
                        hoop(Glow,up*.09f,9.6f);
                        for(int b=0;b<3;++b){
                            float h=fmodf(tm*2.7f+b*2.4f,7.2f);
                            hoop(b%2?Mint:Glow,up*(h+.3f),7.8f-h*.5f);
                        }
                        frame=M::pose(station+up*(8+.24f*sinf(tm*2)),Q::axis(up,tm));
                        box(Amber,{},one*1.52f,{45,35,45});
                        hoop(Glow,{},4,{0,0,45});
                    }
                    if(job.state==1&&B::offers[job.id].type==B::SkyRun&&!y.jobReady(job)){
                        // Open holographic gates leave the lane clear for traffic.
                        V center=city.checkpoint(job.progress);
                        frame=M::pose(center,Q::axis(up,-job.progress*pi*.5f));
                        for(float side:{-1.f,1.f}){
                            box(Glow,{3.91f*side,2.8f,0},{.11f,5.6f,.11f});
                            for(int b=0;b<3;++b)
                                box(Mint,{3.91f*side,fmodf(tm*2+b*1.8f,5.4f),0},{.23f,.48f,.23f});
                            box(Mint,{side*.7f,5.96f+.14f*sinf(tm*4),0},{1.78f,.31f,.26f},{0,0,side*32});
                        }
                        box(Glow,{0,5.52f,0},{7.86f,.1f,.14f});
                    }
                    if(job.state==1&&B::offers[job.id].type==B::Survey&&!y.jobReady(job)){
                        frame=M::pose(city.plaza()+right*98);
                        box(Glow,up*14,{.32f,64,.32f});
                    }
                }
            }
            if(a.scene==B::Conversation||a.scene==B::FirstShard||a.scene==B::RestorePendant){
                if(a.scene!=B::Conversation){
                    auto hero=w.player.feet;
                    person(hero,180,8,true);
                    float t=a.age/60.f,join=a.scene==B::FirstShard?0:smooth(t/3.f);
                    float lift=a.scene==B::FirstShard?0:smooth((t-3)/6);
                    V pendant=hero+V{0,1.94f+lift*3+.08f*sinf(t*3),1.15f};
                    frame=M::pose(pendant,Q::euler({-9,25*sinf(t*2)+lift*720,7*sinf(t)}));
                    if(a.scene==B::FirstShard){
                        box(Red,{}, {.28f,.231f,.159f});box(Red,{-.092f,-.14f,0},{.1f,.104f,.16f});
                        cyl(Hot,{0,0,.101f},.147f,.088f,{90,0,0});
                        box(Amber,{.129f,.112f,.09f},one*.047f);
                    }else{
                        for(int i=0;i<6;i++){
                            float r=(1-join)*(.44f+i*.093f),ang=i*2.4f+t*3;
                            V q{(i%2-.5f)*.191f+r*cosf(ang),(i/2-1)*.19f+r*sinf(ang),0};
                            box(join<1?Red:Hot,q,{.19f,.19f,.115f});
                            cyl(Red,q+V{0,0,.097f},.137f,.07f,{90,0,0});
                        }
                        if(join>=1){
                            for(float h:{-1.f,1.f})cord(Amber,{0,.29f,0},{.21f*h,.62f,0},.023f);
                            for(int i=0;i<42;i++){
                                float r=fmodf(t*1.65f+i*.14f,1.72f);
                                box(i%2?Amber:Bright,{r*cosf(i*49.f),r*sinf(i*49.f),-.09f},one*(.051f-r*.024f));
                            }
                        }
                    }
                }
                return;
            }
        }
