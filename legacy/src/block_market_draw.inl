            for(const auto& [id,v]:y.townsfolk){
                if(v.job!=B::Shopkeeper||v.hp<=0)continue;
                V toward=w.player.feet-v.feet;
                if(toward.sq()>94*94||fabsf(toward.y)>24)continue;
                bool travelling=v.style==B::Peddler,miner=v.style==B::Prospector,food=v.style==B::Grocer||v.style==B::Canteen,marine=v.style==B::Marine;
                V facing=travelling&&v.phase!=0?(v.home.z==17?right:V{0,0,1})*float(v.dir):toward;
                facing.y=0;
                float dir=v.alert?v.yaw:B::azimuth(facing.sq()<.01f?-front:facing);
                bool hangar=v.style==B::Hangar,flowers=v.style==B::CloudStore;
                bool ship=v.style>=B::TerraTrader,mechanic=v.style==B::Shipyard,diner=v.style==B::StarDiner;
                int trim=ship?Orange:mechanic?Lagoon:diner?Red:hangar?Orange:flowers?Mint:travelling?Orange:miner?Sun:food?Leaf:marine?Mint:Blue;
                person(v.feet,dir,travelling?1:miner?7:food?5:6,false,sinf(v.phase),&v);
                frame=M::pose(v.feet,Q::axis(up,dir*rad));
                box(DarkBlue,{0,1.41f,-.32f},{.94f,.57f,.16f});
                for(float side:{-1.f,1.f}){
                    box(v.armor.charge>0?Glow:Steel,{side*.58f,1.76f,0},{.40f,.18f,.64f});
                    box(Steel,{side*.4f,1.51f,-.41f},{.17f,.36f,.11f});
                }
                for(int i=0;i<4;++i)box(v.armor.charge>i*.25f?Glow:Steel,{-.24f+i*.16f,1.38f,-.416f},{.09f,.18f,.045f});
                box(trim,{0,2.58f,0},{1.19f,.12f,1.14f});
                box(trim,{0,2.71f,0},{.83f,.21f,.76f});
                box(Ink,{0,2.65f,-.39f},{.84f,.09f,.055f});
                if(v.available()&&y.wantsShipment(v)){
                    float high=3.87f+.11f*sinf(w.frame*.078f);
                    box(Mint,{0,high,0},{.14f,.53f,.16f});
                    for(float side:{-1.f,1.f})
                        box(Glow,{side*.17f,high-.18f,0},{.53f,.13f,.16f},{0,0,side*42});
                    box(Sun,{0,high-.56f,0},{.96f,.12f,.38f});
                }
                if(mechanic||ship){
                    box(Ivory,{0,2.34f,0},{1.24f,.98f,1.12f});
                    box(Ink,{0,2.32f,-.55f},{1.16f,.56f,.17f});
                    box(ship?Amber:Glow,{0,2.42f,-.64f},{.89f,.12f,.05f});
                    box(trim,{0,2.72f,0},{.58f,.24f,1.18f});
                    for(float side:{-1.f,1.f}){
                        box(trim,{side*.63f,2.28f,0},{.22f,.56f,.61f});
                        box(Alloy,{side*.43f,1.44f,.57f},{.32f,1.17f,.36f});
                    }
                }
                if(marine){
                    box(DarkBlue,{0,2.31f,-.52f},{1.f,.42f,.19f});
                    for(float side:{-1.f,1.f}){
                        box(Glow,{.235f*side,2.32f,-.63f},{.37f,.24f,.06f});
                        box(Alloy,{.24f*side,1.48f,.6f},{.42f,1.18f,.42f});
                        box(Mint,{.24f*side,1.68f,.6f},{.46f,.23f,.46f});
                    }
                }
                if(hangar){
                    for(float side:{-1.f,1.f}){
                        box(Ink,{side*.59f,2.3f,0},{.25f,.53f,.45f});
                        box(Amber,{side*.23f,2.37f,-.54f},{.43f,.22f,.13f});
                    }
                    box(Ink,{.48f,2.12f,-.36f},{.13f,.12f,.77f});
                }
                if(flowers){
                    for(int i=0;i<5;++i){
                        float angle=i*1.256637f;
                        box(White,{.36f+.18f*cosf(angle),2.72f+.18f*sinf(angle),-.47f},one*.19f);
                    }
                    box(Amber,{.36f,2.72f,-.51f},one*.21f);
                }
                if(v.style==B::Foundry){
                    box(Ink,{0,2.28f,-.49f},{1.1f,.25f,.124f});
                    for(float side:{-1.f,1.f})box(Amber,{side*.246f,2.28f,-.581f},{.38f,.135f,.08f});
                }
                if(v.style==B::Canteen||diner){
                    box(Ivory,{0,2.855f,0},{1.01f,.34f,.9f});
                    box(Red,{0,2.68f,0},{1.05f,.11f,.94f});
                }
                if(miner)box(Glow,{0,2.67f,-.48f},one*.23f);
                if(v.alert){
                    box(Ink,{.15f,1.58f,-.98f},{.32f,.3f,1.18f});
                    box(Steel,{.15f,1.59f,-1.55f},{.24f,.24f,.49f});
                    box(Hot,{.15f,1.79f,-1.f},{.12f,.14f,.21f});
                    if(v.muzzle)box(Sun,{.15f,1.59f,-1.91f},one*.37f,{0,0,45});
                }
                if(travelling||miner){
                    box(Earth,{0,1.39f,.64f},{1.08f,1.26f,.56f});
                    box(Bark,{0,1.61f,.91f},{1.12f,.32f,.15f});
                    box(Ivory,{0,2.07f,.64f},{1.45f,.34f,.39f});
                    for(float side:{-1.f,1.f})box(Bark,{.37f*side,1.61f,.69f},{.12f,1.3f,.75f});
                }
                if(miner){
                    frame=M::pose(v.home+V{1.75f,0,1.4f});
                    for(float side:{-1.f,1.f})box(Bark,{0,.18f+.09f*side,0},{2.15f,.26f,.34f},{0,39*side,0});
                    for(int j=0;j<9;++j){
                        float angle=.698132f*j;
                        box(Stone,{cosf(angle)*1.13f,.16f,sinf(angle)*1.13f},{.53f,.37f,.45f},{0,-40.f*j,0});
                        float rise=fmodf(.73f*j+tm*1.33f,1.f);
                        box(Amber,{cosf(angle+rise)*.4f,.96f+rise*1.53f,sinf(angle+rise)*.4f},one*(.079f*(1-rise)));
                    }
                    for(int j=0;j<5;++j){
                        float height=.74f+.23f*sinf(tm*7+j*2);
                        box(j%2?Hot:Amber,{sinf(j*2.1f)*.39f,height*.5f+.29f,cosf(j*2.1f)*.39f},{.42f,height,.42f},{8.f*j,30.f*j,0});
                    }
                    box(Bright,up*.68f,{.59f,1.12f+.36f*sinf(tm*6),.59f},{0,45,0});
                    box(DarkBlue,{-2.1f,.12f,-3.4f},{1.8f,.22f,3.3f});
                    box(Ivory,{-2.1f,.29f,-4.58f},{1.54f,.35f,.72f});
                }else if(!travelling){
                    frame=M::pose(v.home,Q::axis(up,marine||v.style==B::Foundry?pi:0.f));
                    if(ship||mechanic||diner){
                        int glow=ship?Amber:mechanic?Glow:Hot;
                        for(float side:{-1.f,1.f}){
                            box(Steel,{side*3.68f,2.45f,.59f},{.42f,4.9f,.47f});
                            box(glow,{side*3.68f,2.45f,.86f},{.15f,4.1f,.085f});
                            for(int h=0;h<3;h++){
                                box(DarkBlue,{side*2.99f,.38f+.77f*h,.29f},{.97f,.72f,.91f});
                                box(trim,{side*2.99f,.41f+.77f*h,.79f},{.55f,.14f,.14f});
                            }
                        }
                        box(DarkBlue,{0,5.05f,.9f},{8.17f,.67f,3.8f});
                        box(trim,{0,5.47f,.89f},{8.26f,.28f,3.96f});
                        box(glow,{0,4.89f,2.85f},{7.98f,.14f,.1f});
                        if(diner){
                            cyl(Bright,{0,6.1f,2.52f},1.7f,.69f);
                            hoop(Amber,{0,6.5f,2.52f},1.68f);
                            for(int j=0;j<3;++j)box(Ivory,{.39f*j-.39f,7.1f+.14f*sinf(tm*3+j),2.48f},{.13f,.67f,.14f},{0,0,12.f*sinf(tm+j)});
                        }else{
                            hoop(glow,{0,6.57f,2.5f},2.56f,{90,0,0});
                            box(trim,{0,6.58f,2.5f},one*1.07f,{0,tm*58,45});
                            for(float side:{-1.f,1.f})box(glow,{side*2.14f,6.51f,2.5f},{1.58f,.19f,.2f},{0,0,side*18});
                        }
                    }
                    if(hangar||flowers){
                        box(DarkBlue,{0,4.82f,3.58f},{5.86f,.95f,.22f});
                        for(float side:{-1.f,1.f}){
                            box(trim,{side*1.39f,4.82f,3.74f},{1.7f,.23f,.13f},{0,0,side*16});
                            box(Alloy,{side*2.51f,5.39f,3.58f},{.13f,1.23f,.13f});
                        }
                        box(Glow,{0,4.82f,3.74f},one*.61f,{0,0,45});
                    }
                    box(marine||mechanic||ship||diner?DarkBlue:Earth,{0,.56f,1.56f},{4.6f,1.12f,1.15f});
                    box(Bark,{0,1.16f,1.56f},{4.84f,.15f,1.32f});
                    for(int i=-2;i<=2;++i){
                        box(i%2?Ivory:trim,{.94f*i,.89f,2.15f},{.93f,.53f,.09f});
                        if(ship||mechanic){
                            float x=i*.86f;
                            cyl(Steel,{x,1.61f,1.55f},.55f,.76f);
                            cyl(i%2?Glow:Amber,{x,1.69f,1.55f},.59f,.19f);
                            cyl(Ink,{x,2,1.55f},.33f,.13f);
                        }else if(diner){
                            cyl(Ivory,{i*.83f,1.4f,1.55f},.69f,.22f);
                            box(i%2?Orange:Leaf,{i*.83f,1.62f,1.55f},{.47f,.26f,.41f},{0,i*29.f,0});
                        }else if(marine){
                            box(i%2?Blue:Ivory,{i*.82f,1.65f,1.56f},{.45f,.86f,.43f});
                            box(Glow,{i*.82f,1.86f,1.56f},{.49f,.15f,.46f});
                            box(Steel,{i*.82f,2.12f,1.56f},one*.19f);
                        }else if(hangar){
                            if(!i){
                                box(Blue,{0,1.48f,1.56f},{.93f,.41f,.61f});
                                box(Glow,{0,1.5f,1.88f},{.6f,.14f,.06f});
                            }else if(i%2)box(Steel,{i*.85f,1.53f,1.52f},{.52f,.53f,.63f});
                            else{
                                box(Ink,{i*.85f,1.55f,1.55f},{.3f,.59f,.29f});
                                box(Orange,{i*.85f,1.76f,1.55f},{.46f,.2f,.43f});
                                for(float angle:{0.f,90.f})box(Ivory,{i*.85f,1.91f,1.55f},{1.28f,.09f,.14f},{0,angle+tm*175,0});
                            }
                        }else if(flowers){
                            float height=1.92f+.17f*sinf(i*2.1f);
                            box(Bark,{i*.85f,1.41f,1.56f},{.52f,.33f,.51f});
                            box(Leaf,{i*.85f,1.72f,1.56f},{.09f,.46f,.09f});
                            box(i%2?White:Mint,{i*.85f,height,1.56f},{.37f,.37f,.31f},{0,tm*46.f,45});
                        }else if(food)box(i%2?Red:Orange,{i*.82f,1.49f,1.56f},one*.48f,{0,float(23*i),0});
                        else box(i%2?Steel:Sun,{i*.82f,1.45f,1.56f},{.68f,.41f,.54f});
                    }
                }
                if(v.alert){civilHealth(v);continue;}
                frame=M::pose(v.feet+up*(3.49f+.12f*sinf(tm*3)),Q::axis(up,tm*1.65f));
                box(Sun,{},{.67f,.67f,.17f},{0,0,45});
                box(Ivory,{},{.18f,.43f,.2f});
                frame={};
            }
