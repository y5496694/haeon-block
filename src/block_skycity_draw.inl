    if(y.voyage.playing()&&y.voyage.active&&y.voyage.skyAxis&&!w.state.yes("space")&&eyePosition.y>-15){
        auto& city=y.voyage;
        using Port=B::Voyage;
        V plaza=city.highPlaza();
        float time=city.clock/60.f;
        auto visible=[&](V p,float radius){
            V d=p-eyePosition;
            return d.sq()<radius*radius&&(d.sq()<30*30||dot(d,eyeView.forward)>-14);
        };
        auto liftFan=[&](V mast,float d,float phase,bool close){
            M base=frame;
            cyl(Ink,mast-up*.34f,d*.12f,.73f);
            if(close)cyl(Alloy,mast+up*.014f,d*.24f,.19f);
            cyl(Amber,mast+up*.16f,d*.134f,.19f);
            for(int j=0;j<2;++j){
                frame=base*M::pose(mast,Q::axis(up,phase+j*pi*.5f));
                box(Steel,{},{d,.12f,d*.059f});
                if(close)for(float side:{-1.f,1.f})
                    box(Ivory,{side*d*.45f,.021f,0},{d*.085f,.142f,d*.069f});
            }
            frame=base;
        };
        // A truss and two counter-rotating fans on every outboard chassis.
        // Its visible machinery is attached to the lamp in the underside.
        if((plaza-eyePosition).sq()<276*276){
            for(int i=0;i<4;++i)for(int lane:{-18,-6,6,18}){
                Q turn=Q::axis(up,i*pi*.5f);
                V attach=plaza+turn*V{56,-5,2.f*lane};
                V p=attach+turn*V{10,0,0};
                if(!visible(p,208))continue;
                auto cell=Port::gridAt(attach);
                if(city.chunks.contains(Port::key(cell.x,cell.z))&&city.block(cell)!=Port::Lamp)continue;
                bool detail=(eyePosition-p).sq()<83*83;
                int accent=i%2?Orange:Blue;
                frame=M::pose(p,turn);
                box(DarkBlue,{-5.4f,0,0},{10,1.69f,3.91f});
                box(accent,{-5.4f,.13f,0},{10,1.74f,1.42f});
                box(Steel,{},{5.13f,2.86f,15.47f});
                box(Ivory,{0,1.44f,0},{5.4f,.844f,16.17f});
                box(accent,{0,-1.44f,0},{4.82f,.72f,13.74f});
                box(Glass,{0,-.21f,-7.64f},{4.49f,1.92f,2.1f},{-17,0,0});
                box(Bright,{0,-.25f,-8.78f},{2.83f,.21f,.19f});
                for(float side:{-1.f,1.f}){
                    if(detail){
                        cord(Alloy,{-.2f,-1.45f,side*4},{-9.1f,.63f,side*1.11f},.55f);
                        box(DarkBlue,{side*2.575f,.44f,-2},{.26f,1.13f,7.02f});
                        for(int j=0;j<3;++j)
                            box(Glass,{side*2.72f,.42f,-4.08f+j*2.11f},{.14f,.95f,1.76f});
                        box(Rubber,{side*1.8f,-2.05f,0},{.47f,.39f,12.09f});
                        box(Glow,{side*2.59f,-.16f,5.56f},{.22f,.27f,2.1f});
                    }
                    V center{0,3.38f,side*5.34f};
                    cyl(Ink,center-up*1.14f,3.26f,1);
                    cyl(accent,center-up*.68f,3.32f,.25f);
                    hoop(Alloy,center,10.22f);
                    liftFan(center,9.7f,side*time*8.6f+lane*.27f,detail);
                    if(detail)for(int j=0;j<3;++j){
                        float f=fmodf(time*1.39f+j*.333f,1.f);
                        box(j==1?Glow:Ivory,{side*(2.87f+f),-1.3f-f*7.f,side*5.21f},{.085f,.76f*(1-f)+.09f,.085f});
                    }
                }
            }
        }
        // Two colour-coded beacons identify the pavilion aisles from the
        // central road. Stop drawing a sign when its corner post is removed.
        if(visible(plaza+front*10,106)&&eyePosition.y>61){
            for(int side:{-1,1}){
                V mount=plaza+V{side*10.f,5,-10};
                if(city.block(Port::gridAt(mount))!=Port::Metal)continue;
                frame=M::pose(mount);
                int trim=side<0?Amber:Mint;
                box(Ink,{0,-.47f,1.08f},{2.12f,2.1f,.2f});
                for(float sign:{-1.f,1.f})
                    box(trim,{0,sign*.94f-.47f,1.203f},{2.06f,.13f,.1f});
                if(side<0){
                    for(int n=0;n<3;++n){
                        float a=time*1.71f+n*(tau/3);
                        box(Ivory,{.45f*cosf(a),-.47f+.45f*sinf(a),1.24f},{.67f,.21f,.14f},{0,0,a/rad});
                    }
                    box(Sun,{0,-.47f,1.31f},one*.29f);
                }else{
                    for(int n=0;n<5;++n){
                        float a=n*(tau/5);
                        box(White,{.46f*cosf(a),-.47f+.46f*sinf(a),1.24f},one*.36f,{0,0,45});
                    }
                    box(Mint,{0,-.47f,1.31f},one*.42f);
                }
                localLight({mount+V{0,-.5f,1.85f},side<0?V{1.08f,.55f,.19f}:V{.16f,.96f,.78f},up,7.f,-2});
            }
        }
        // Window frames are tied to the individual glass cells. Broken walls
        // keep their openings even when viewed from inside an upper floor.
        if(eyePosition.y>60&&B::flat(eyePosition-plaza).sq()<145*145){
            auto k=city.skyKey();
            for(int x:{-18,-8,8,18})for(int z:{-18,-8,8,18}){
                if(abs(x)+abs(z)<26)continue;
                V site=plaza+V{2.f*x,0,2.f*z};
                if(!visible(site+up*10,101))continue;
                int top=Port::towerHeight(k.first+x,k.second+z,city.planet);
                for(int dir=0;dir<4;++dir){
                    Q rot=Q::axis(up,dir*pi*.5f);
                    V face=site+rot*front*7;
                    if(dot(eyePosition-face,rot*front)<-.2f)continue;
                    bool detail=(eyePosition-face).sq()<43*43;
                    frame=M::pose(face,rot);
                    for(int level=0;level<top;level+=3){
                        for(int col=-2;col<=2;++col){
                            V at{float(col*2),level*2.f+3,0};
                            auto cell=Port::gridAt(frame*(at-front));
                            if(city.block(cell)!=Port::GlassBlock)continue;
                            unsigned seed=Port::hash(cell.x+level*71,cell.z+dir*19);
                            if(detail){
                                box(Alloy,at+V{0,-.92f,-.06f},{2,.16f,.17f});
                                box(Steel,at+V{-.93f,0,-.08f},{.14f,1.96f,.19f});
                            }
                            if(seed%4==0||seed%7==0)
                                box(seed&8?Mint:Sun,at+V{0,.52f,-.065f},{1.48f,.28f,.12f});
                            else if(detail)
                                box(Blue,at+V{0,.37f,-.066f},{1.4f,.17f,.125f});
                        }
                    }
                    if(detail){
                        auto crown=Port::gridAt(frame*V{0,5,1});
                        int material=city.block(crown);
                        if((material==Port::Marker||material==Port::Ice)&&!city.block({crown.x,crown.y-1,crown.z})){
                            box(Steel,{0,4.34f,-.66f},{6.56f,.37f,1.77f});
                            box(Glow,{0,4.26f,-1.56f},{5.84f,.16f,.1f});
                            for(float sign:{-1.f,1.f})box(Amber,{3.12f*sign,2.06f,-.145f},{.21f,4.12f,.35f});
                            localLight({face+up*3.8f+rot*front,{.31f,.68f,.98f},up,5,-2});
                        }
                    }
                }
            }
        }
        if(visible(plaza,133)&&eyePosition.y>66){
            frame=M::pose(plaza);
            for(int q=0;q<4;++q){
                Q angle=Q::axis(up,q*pi*.5f);
                frame=M::pose(plaza,angle);
                for(int j=-10;j<=10;++j){
                    V center{j*4.f,.028f,-49};
                    if(abs(j)>1)box(Ivory,center,{2.21f,.05f,.18f});
                    else for(float side:{-1.f,1.f})
                        box(Ivory,center+right*(side*.9f),{.69f,.05f,6.81f});
                }
                for(float side:{-1.f,1.f})box(Sun,{0,.025f,-49+side*3.82f},{90,.042f,.16f});
                auto mount=plaza+angle*V{8,5,22};
                if(visible(mount,38)&&city.block(Port::gridAt(mount))==Port::Lamp){
                    box(Glow,{8,5,20.96f},{1.16f,.37f,.16f});
                    localLight({mount+angle*V{0,0,-1.5f},{.25f,1.21f,1.61f},up,8,-2});
                }
            }
            frame=M::pose(plaza);
            // A slowly turning gyroscope is suspended over the central crossing.
            if(city.block(Port::gridAt(plaza-up))==Port::Pavement){
                hoop(Amber,up*.069f,9.8f);
                hoop(Ivory,up*.069f,9.1f);
                V point=up*(7.1f+.38f*sinf(time*1.5f));
                hoop(Glow,point,5.9f,{62,time*36,0});
                hoop(Amber,point,6.3f,{-62,-time*36,0});
                box(Blue,point,one*2.45f,{35,time*29,45});
                box(Glow,point,one*2.12f,{-35,time*29,45});
                for(float side:{-1.f,1.f})for(float h:{-1.f,1.f})
                    box(Mint,point+V{side*4.6f,0,h*1.15f},{5.71f,.57f,1.37f},{0,side*h*16,side*12});
                localLight({plaza+up*4.5f,{.16f,.91f,1.95f},up,9,-2});
            }
        }
        for(int dir:{1,-1}){
            V pad=city.skyPort(dir<0);
            if(B::flat(pad-eyePosition).sq()>286*286)continue;
            bool closed=y.flightPath().closed&(dir>0?1:2);
            if(visible(pad,117)){
                frame=M::pose(pad);
                if(city.block(Port::gridAt(pad-up))){
                    hoop(White,up*.05f,10.6f);
                    hoop(closed?Hot:Amber,up*.065f,11.3f);
                    if(closed)for(float angle:{45.f,-45.f})
                        box(Hot,up*.14f,{9.7f,.085f,.56f},{0,angle,0});
                    for(float side:{-1.f,1.f})box(Ivory,{side*1.61f,.04f,0},{.81f,.071f,5.82f});
                    box(Ivory,up*.04f,{3.24f,.071f,.83f});
                    for(int j=0;j<12;++j){
                        float a=j*pi/6;
                        V p{5.99f*cosf(a),.083f,5.99f*sinf(a)};
                        box(closed?(int(time*4+j)%2?Hot:Amber):y.flightPath().closed?Amber:y.airTime()<B::portWait?Glow:j==int(time*6)%12?Bright:Sun,p,{.49f,.103f,.49f});
                    }
                }
            }
            auto ride=y.airTaxi(dir);
            if(!visible(ride.p,195))continue;
            int stripe=((city.clock/B::portCycle)%2==(dir<0))?Blue:Orange;
            bool close=(eyePosition-ride.p).sq()<80*80;
            frame=M::pose(ride.p,ride.rotation());
            bool board=y.airTime()<B::portWait&&!y.flightPath().closed;
            float open=board?smooth(y.airTime()/30.f)*smooth((B::portWait-y.airTime())/30.f):0;
            box(int(time*3)%3?Hot:Bright,{0,4.31f,2.64f},{.42f,.23f,.38f});
            box(Ink,{0,.93f,0},{4.28f,.57f,7.54f});
            box(Ivory,{0,1.47f,.22f},{4.22f,.94f,7.69f});
            box(stripe,{0,1.71f,.25f},{4.32f,.48f,7.86f});
            box(Glass,{0,2.5f,-3.68f},{3.82f,2.23f,2.11f},{-23,0,0});
            box(Ivory,{0,1.49f,-4.1f},{3.84f,.68f,2.27f},{-11,0,0});
            box(Ivory,{0,3.89f,0},{4.42f,.56f,7.7f});
            box(Glass,{0,2.73f,3.66f},{4,1.58f,.51f});
            box(Ink,{0,2.74f,3.95f},{.12f,1.56f,.13f});
            for(float side:{-1.f,1.f}){
                box(Ivory,{side*1.93f,2.71f,3.93f},{.22f,1.68f,.19f});
                box(Hot,{side*1.43f,1.71f,4.21f},{.74f,.24f,.17f});
                box(Amber,{side*.44f,1.69f,4.21f},{.18f,.56f,.16f},{0,0,side*29});
            }
            box(Ink,{0,2.84f,-4.5f},{.16f,2.21f,.24f},{-23,0,0});
            if(close)for(int j=0;j<8;++j){
                V p{j&1?.86f:-.86f,1.66f,(j/2-1.5f)*1.17f};
                box(DarkBlue,p,{1.05f,.27f,.97f});box(Alloy,p+V{0,.41f,.4f},{1.04f,.93f,.21f});
            }
            for(float side:{-1.f,1.f}){
                box(stripe,{side*1.84f,2.62f,-2.97f},{.38f,2.93f,.53f});
                box(stripe,{side*1.84f,2.53f,3.4f},{.38f,2.53f,.52f});
                for(float door:{-1.f,1.f})
                    box(Glass,{side*1.99f,2.72f,.18f+door*(1.545f+.52f*open)},{.21f,1.61f,3.09f-1.04f*open});
                if(open>.01f){
                    box(Glow,{side*2.04f,1.97f,.18f},{.32f,.09f,2.1f*open});
                    box(DarkBlue,{side*(2.02f+.39f*open),1.21f,.18f},{.85f*open,.16f,2.21f});
                }
                box(Ink,{side*1.53f,.24f,0},{.26f,.29f,7.74f});
                box(Bright,{side*1.29f,1.49f,-5.24f},{.65f,.24f,.14f});
                if(close)for(float k:{-1.f,1.f}){
                    box(Steel,{side*1.51f,.55f,k*2.48f},{.22f,.76f,.22f});
                    box(DarkBlue,{side*2.11f,2.73f,k*1.16f},{.142f,1.68f,.133f});
                }
                float spread=smooth((ride.p.y-51)/15.f);
                float wing=3.56f+.56f*spread;
                box(stripe,{side*(wing-1.31f),4.08f,0},{3.3f,.63f,1.43f});
                cyl(Steel,{side*wing,4.44f,0},1.75f,1.11f);
                liftFan({side*wing,5.48f,0},6.43f+1.33f*spread,side*time*13.64f,close);
                box(side<0?Hot:Glow,{side*(wing+.89f),4.39f,0},{.27f,.25f,.36f});
            }
            if(close)localLight({ride.p+up*1.48f,{.19f,.62f,.99f},up,6.4f,-2});
        }
        frame={};
    }
