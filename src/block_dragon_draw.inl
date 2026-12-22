        if(w.state.yes("space")&&y.dragon.open){
            part.farRange=1450.f;
            auto& boss=y.dragon;
            int id=y.combatWing();
            if(id>=0){
                auto& a=y.tale;
                V origin=w.player.feet-boss.drift;
                V gate=boss.phase?origin+V{0,6,-146}:w.player.feet+boss.absolute(y.parts[id].nav);
                float t=(boss.clock+a.age)/60.f;
                bool final=a.scene==B::FinalLight;
                float age=a.age/60.f;
                float collapse=final?smooth((age-2.1f)/6.1f):0;
                float radius=(boss.phase?44.f:68.f)*(1-collapse);
                if(radius>.15f){
                    V f=(gate-w.player.feet).unit();
                    frame=M::pose(gate,Q::euler({B::elevation(f)+90,B::azimuth(f),0}));
                    cyl(Ink,{},radius*1.84f,.63f);
                    for(int i=0;i<8;i++)hoop(i%4==0?Glow:i%3?Plum:Blue,up*(i*.023f),radius*(1.47f+i*.091f));
                    for(int i=0;i<260;++i){
                        float u=i/260.f,r=radius*(.29f+u*.87f);
                        float alpha=i*2.4f+u*16+t*(1.8f-u);
                        V p{cosf(alpha)*r,1.2f+1.09f*sinf(i*7.f+t),sinf(alpha)*r};
                        prim(4,i%7==0?Bright:i%3?Plum:Glow,p,{radius*(.012f+u*.052f),.68f,radius*(.024f+u*.055f)},Q::axis(up,-alpha));
                    }
                }
                if(boss.phase){
                    float reveal=a.scene==B::DragonAppears?smooth((age-.27f)/3.9f):1;
                    float freed=boss.phase==1?0:a.scene==B::DragonBreaksFree?smooth(age/3.12f):1;
                    V head=origin+boss.face();if(final)head=mix(head,origin+V{0,3,-111},smooth(age/1.67f));head=mix(gate,head,reveal);
                    if(boss.phase==2)head+=front*(1-freed)*16;
                    if(final)head+=up*(age*1.4f);
                    float life=final?1-smooth((age-.8f)/4):reveal;
                    int scales=DarkBlue,armor=Plum;
                    if(life>.001f){
                        frame=M::pose(head,Q::euler({2+3*sinf(t*1.3f),-boss.face().x*.33f,freed*12*cosf(t)}),one*life);
                        auto base=frame;
                        auto chain=[&](int m,V p,V q,float width){
                            V d=(q-p).unit(),axis=cross(up,d);
                            auto rot=Q::axis(axis.sq()<.00001f?right:axis.unit(),acosf(std::clamp(d.y,-1.f,1.f)));
                            prim(0,m,(p+q)*.5f,{width,(q-p).len()+width*.33f,width*.85f},rot);
                        };
                        if(freed>.001f){
                            frame=base*M::pose({0,-6,-16},{},one*freed);
                            box(scales,{0,-5,-4},{19,21,30},{-14,0,0});
                            for(int k=0;k<6;k++){
                                box(armor,{0,-17.f+k*3.4f,8+k*.33f},{12.f-abs(k-3),3.62f,5},{-19,0,0});
                                box(Hot,{0,-16.f+k*3.4f,11+k*.33f},{2.2f,1,1.1f});
                            }
                            V prev{0,-10,-15};
                            for(int j=0;j<17;j++){
                                V next{(j+1)*2.5f*sinf(j*.22f+t),-10.f-j*1.2f+5*sinf(t*1.4f+j*.4f),-19.f-j*4.f};
                                chain(j%2?scales:armor,prev,next,9-j*.44f);
                                box(j%3?Plum:Hot,next+up*(6-j*.21f),{2,6-j*.26f,3},{-25,0,0});prev=next;
                            }
                            auto torso=frame;
                            for(float h:{-1.f,1.f}){
                                frame=torso*M::pose({8*h,1,-4},Q::euler({0,0,h*(13+26*sinf(t*3.14f))}));
                                V elbow{h*19,13,-3};
                                chain(scales,{},elbow,5);chain(armor,elbow,{h*49,10,-9},3);
                                for(int k=0;k<14;++k){
                                    float x=2.9f*k+4,top=x<19?x*.68f:14-.17f*(x-19);
                                    float bottom=-17.f+float(k%4)*2.f+x*.18f;
                                    box(k%4==0?Plum:Ink,{x*h,(top+bottom)*.5f,-6-.18f*x},{3.13f,top-bottom,2.2f});
                                }
                                for(int k=0;k<4;k++){
                                    V tip{h*(8+12.f*k),-18+2.f*k,-6-2.f*k};
                                    chain(armor,elbow,tip,2.1f);chain(Hot,tip,tip+V{2*h,-3,-1},1.05f);
                                }
                                chain(scales,{0,-11,-5},{8*h,-22,-6},6);chain(armor,{8*h,-22,-6},{11*h,-20,2},4);
                            }
                            frame=base;
                        }
                        // Hooked foreclaws grip the rim until the second phase.
                        for(float h:{-1.f,1.f}){
                            V palm=mix(V{h*39,1,-28},V{h*21,-13+4*sinf(t*2),2},freed);
                            V elbow=mix(V{h*24,-9,-23},V{h*17,-15,-16},freed);
                            chain(scales,{h*6,-5,-16},elbow,9);
                            chain(armor,elbow,palm,8);
                            box(scales,palm,{11,12,10},{0,h*18,0});
                            for(int k=-1;k<=1;k++){
                                V finger=palm+V{-3*h,k*3.38f,4.8f};
                                chain(armor,finger,finger+V{-2*h,0,5},3.4f);
                                chain(Ivory,finger+V{-2*h,0,5},finger+V{-5*h,0,5.7f},1.94f);
                            }
                        }
                        box(Ink,{0,1,-7},{23,21,23});
                        box(scales,{0,2,-3},{22,18,20});
                        box(armor,{0,8,1},{16,8,13},{6,0,0});
                        for(float h:{-1.f,1.f}){
                            for(int j=0;j<4;++j)
                                chain(j==3?Ivory:armor,{h*(7+j*2.7f),9+j*3.3f,-6-j*4.f},
                                      {h*(9.7f+j*2.7f),12.3f+j*3.3f,-10-j*4.f},6-j*1.22f);
                            for(int j=0;j<3;++j)
                                chain(j%2?scales:armor,{9*h,5-4.f*j,-5},{h*(17+j),9-6.f*j,-10},5-j*.69f);
                            box(Ink,{h*5.42f,3,7.1f},{8,5.33f,2},{0,0,h*18});
                            box(Hot,{h*5.52f,2.85f,8.31f},{6,2.46f,1},{0,0,h*18});
                            box(Amber,{h*5.16f,2.72f,8.91f},{1.03f,2.37f,.47f});
                            box(armor,{h*5.95f,5.33f,8.44f},{10,2.8f,2.7f},{0,0,h*24});
                            box(scales,{h*8,-1,4},{5,7,9},{0,0,h*24});
                        }
                        box(armor,{0,-.83f,9},{12,5,11});
                        box(scales,{0,-2.5f,12},{14,3,7});
                        for(float h:{-1.f,1.f})box(Ink,{h*3.6f,-1.4f,15.43f},{2.1f,1.13f,1});
                        float jaw=1.2f+fabsf(sinf(t*2.24f))*2+(boss.warning<22?2:0);
                        box(scales,{0,-7-jaw,8},{14,4,14},{jaw*1.53f,0,0});
                        box(Hot,{0,-5-jaw*.4f,6},{10,4+jaw,1.41f});
                        for(int j=-3;j<=3;++j){
                            box(Ivory,{j*1.97f,-4.36f,13},{1.13f,abs(j)==3?3.92f:1.43f,1.34f});
                            box(Ivory,{j*1.97f,-5.09f-jaw,13},{.92f,1.63f,1.32f});
                        }
                        box(boss.hurt?Bright:Hot,{0,8.29f,7.68f},one*3.22f,{0,0,45});box(Amber,{0,8.29f,9.61f},one*1.7f,{0,0,45});
                    }
                    frame={};
                    if(final){
                        if(age>4){
                            float pull=smooth((age-4)/5.f);
                            V relic=mix(gate,origin+V{0,6,-41},pull);
                            M identity{};
                            frame=M::pose(relic,Q::euler({3,310*pull+50,7*sinf(age)}),one*(3.f-2.5f*pull));
                            box(Hot,{},{1.8f,2.7f,.48f});
                            for(float h:{-1.f,1.f}){
                                cord(Amber,{h*.21f,1.31f,0},{h*.87f,2.4f,0},.083f);
                                for(int j=-1;j<=1;++j)cyl(Red,{h*.46f,.87f*j,.37f},.57f,.28f,{90,0,0});
                            }
                            frame=identity;
                        }
                        for(int i=0;i<182;i++){
                            float r=fmodf(age*19+i*.52f,74.f);V d{cosf(i*8.f),sinf(i*8.f),sinf(i*6.3f)};
                            box(i%3==0?Amber:i%3==1?Glow:Bright,head+d*r,one*(1.84f-r*.021f),{t*74,i*77.f,0});
                        }
                    }
                    if(!a.scene){
                        if(boss.hurt>0){
                            for(int n=0;n<18;++n){
                                V trail{cosf(n*11.f),sinf(n*11.f),.47f};
                                float step=.6f*(6-boss.hurt)+n*.11f;
                                box(n%3?Bright:Amber,origin+boss.beam+trail*step+V{0,0,15},one*(.31f+.05f*boss.hurt));
                            }
                        }
                        if(boss.cool>2){
                            for(float h:{-1.f,1.f})cord(Glow,w.player.feet+V{4*h,1.4f,-3},origin+boss.beam,.16f);
                        }
                        V target=origin+boss.strike;
                        float approach=sat(1-float(boss.warning)/boss.lead());
                        if(boss.attack==0||boss.attack==3){
                            int range=boss.attack==3?1:0;
                            for(int i=-range;i<=range;i++){
                                V impact=target+right*(18.f*i);
                                V rock=mix(head+V{i*24.f,32,0},impact,approach)+V{0,0,2.f*std::max(0,-boss.warning)};
                                box(Hot,rock,one*6.84f,{t*83,25,44});box(Stone,rock,one*6.27f,{t*132,11,t*93});
                                for(int k=1;k<=6;++k)box(k%2?Orange:Amber,rock+V{0,k*.72f,-k*2.1f},one*(4.f-.51f*k));
                                if(boss.warning>0)for(int j=0;j<36;++j){
                                    float angle=j*tau/36;
                                    box(Hot,impact+V{cosf(angle)*9,sinf(angle)*9,0},{.23f,.81f,.23f},{0,0,angle/rad});
                                }
                            }
                        }else{
                            V axis=boss.attack==1?up:right;
                            V mouth=head+V{0,-6,9};
                            for(int i=-3;i<=3;++i){
                                V p=target+axis*(i*10.f);
                                cord(Hot,mouth,p,boss.warning>0?.13f:4.5f);
                                if(boss.warning<=0)cord(Amber,mouth,p,2.12f);
                            }
                            for(float h:{-1.f,1.f})box(Hot,target+(boss.attack==1?right:up)*h*7.8f,axis*71+one*.24f);
                        }
                    }
                }
            }
            part.farRange=0;
        }
