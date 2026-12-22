    if(y.voyage.active&&y.voyage.playing()&&eyePosition.y<-13.f){
        using Town=B::Voyage;
        const float time=y.voyage.clock/60.f;
        for(auto k:y.voyage.mineTowns){
            V center=Town::minePoint(k),near=eyePosition-center;
            if(near.sq()>55*55||fabsf(near.y)>17)continue;
            auto lit=[&](int x,int yLevel,int z){
                return y.voyage.block({k.first+x,Town::galleryY+yLevel,k.second+z})==Town::Lamp;
            };
            auto warm=[&](V p,V color,float radius){
                V pos=p+center;
                if((pos-eyePosition).sq()<28*28)localLight({pos,color,up,radius,-2});
            };
            M base=M::pose(center);
            frame=base;
            // The suspended beacon and counter-rotating copper rings turn off
            // with the voxel that anchors the fixture to the vault.
            if(lit(0,5,0)){
                cyl(Steel,up*9.87f,3.04f,.43f);
                cyl(Bark,up*9.43f,1.03f,.88f);
                for(int i=0;i<2;++i){
                    frame=base*M::pose(up*(7.92f-i*2.69f),Q::axis(up,time*(i?.23f:-.22f)));
                    hoop(i?Amber:Sun,{},4.07f);
                    for(int n=0;n<8;++n){
                        float a=n*pi/4;
                        box(i?Dune:Steel,{sinf(a)*2.04f,0,cosf(a)*2.04f},{.239f,.43f,.218f},{0,a/rad,0});
                    }
                }
                frame=base;
                for(int n=0;n<4;++n){
                    V p=Q::axis(up,n*pi/2)*V{1.42f,0,1.42f};
                    cord(Steel,p+up*7.94f,up*9.83f,.13f);
                    cord(Sun,p+up*7.93f,p+up*5.24f,.107f);
                }
                frame=base*M::pose(up*(6.57f+.12f*sinf(time)),Q::axis(up,time*.34f));
                box(Amber,{},{1.83f,1.83f,1.83f},{35,0,45});
                box(Bright,{},{1.93f,1.93f,1.93f},{35,45,45});
                warm({0,5.45f,0},{4.43f,2.39f,.78f},15);
                frame=base;
                for(int j=0;j<18;++j){
                    float step=fmodf(j*.37f+.17f*time,1.f),a=j*2.41f+time*.23f;
                    float r=2.6f+step*1.8f;
                    box(Amber,{cosf(a)*r,7.25f-5.65f*step,sinf(a)*r},one*(.085f-.053f*step));
                }
            }
            if(lit(0,-1,0)){
                cyl(DarkBlue,up*.029f,2.22f,.061f);
                for(int i=0;i<3;++i)hoop(i?Sun:Amber,up*.08f,2.04f-i*.61f);
                box(Amber,up*.088f,{.45f,.042f,.45f},{0,45,0});
            }
            for(int sign:{-1,1}){
                bool north=sign<0;
                if(lit(0,-1,sign*4)){
                    warm({0,3.5f,sign*10.f},north?V{.54f,2.27f,3.28f}:V{3.12f,1.31f,.41f},11);
                    frame=base;
                    for(int j=0;j<5;++j)box(north?Glow:Amber,{(j-2)*.36f,.068f,sign*8.f},{.204f,.07f,1.48f});
                }
                if(lit(0,2,sign*8)){
                    frame=base*M::pose({0,5.9f,sign*14.72f},Q::axis(up,north?pi:0.f));
                    box(Bark,{},{5.92f,2.59f,.37f});
                    box(Ink,{0,0,-.206f},{5.63f,2.31f,.21f});
                    for(float side:{-1.f,1.f}){
                        box(north?Glow:Amber,{side*2.5f,0,-.32f},{.099f,1.92f,.11f});
                        box(Steel,{side*2.21f,.83f,.24f},{.18f,.18f,.91f});
                    }
                    if(north){
                        box(Dune,{-.15f,-.16f,-.36f},{.18f,1.81f,.23f},{0,0,-45});
                        box(Glow,{.38f,.33f,-.36f},{1.88f,.29f,.33f},{0,0,-45});
                        for(float side:{-1.f,1.f})box(Alloy,{.21f+side*.67f,.16f-side*.67f,-.36f},{.51f,.22f,.32f});
                    }else{
                        box(Amber,{0,-.35f,-.37f},{1.71f,.66f,.23f});
                        box(Dune,{0,-.78f,-.37f},{1.1f,.22f,.23f});
                        box(Bright,{0,.01f,-.37f},{2.19f,.16f,.23f});
                        for(int j=-1;j<=1;++j)box(Amber,{j*.48f,.5f+.121f*sinf(j*3+time*2),-.36f},{.12f,.5f,.18f},{0,0,j*12.f});
                    }
                }
                frame=base;
                if(lit(sign*6,-1,0))warm({sign*11.f,2.68f,0},{2.78f,1.72f,.8f},11);
                for(int side:{-1,1}){
                    if(lit(sign*6,-1,side*5))
                        warm({sign*12.f,2.56f,side*10.f},sign<0?V{2.75f,1.68f,.55f}:V{.62f,1.83f,2.36f},8.6f);
                    if(!lit(sign*6,2,side*3))continue;
                    // Hanging pennants number the four houses by their bars.
                    int bars=1+int(sign>0)+int(side>0)*2;
                    V at{sign*14.25f,4.18f,side*4.91f};
                    box(sign>0?DarkBlue:Bark,at,{1.53f,2.48f,.138f});
                    box(Sun,at+up*1.32f,{1.82f,.16f,.18f});
                    for(int j=0;j<bars;++j)
                        box(sign>0?Glow:Amber,at+V{(j-(bars-1)*.5f)*.297f,.1f,-side*.096f},{.144f,.91f,.084f});
                }
            }
            frame=base;
            for(int dx=-14;dx<=-10;dx+=2){
                if(!lit(dx,2,0))continue;
                warm({dx*2.f,3.f,0},{2.43f,1.32f,.44f},8);
                if(!lit(dx,-1,0))continue;
                V c{dx*2.f,.079f,0};
                box(DarkBlue,c,{1.86f,.048f,1.9f});
                for(float sign:{-1.f,1.f})
                    box(Amber,c+V{0,.054f,.344f*sign},{1.19f,.078f,.169f},{0,sign*41,0});
            }
            frame={};
        }
    }
