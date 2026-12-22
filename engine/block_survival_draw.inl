            if(b.materialKit>=B::IronWheels){
                int grade=(b.materialKit-B::IronWheels)%3;
                for(float side:{-1.f,1.f})box(grade==0?Alloy:grade==1?Sun:Glow,
                    {side*(a*.5f-.15f),h+.018f,0},{.24f,.05f,d*.7f});
            }
            if(b.type==B::WoodDoor)m=Bark;
            if(b.type==B::Cookpot){
                box(Stone,{0,.47f,0},{1.9f,.94f,1.9f});
                for(int j=0;j<3;++j)box(j==0?Ink:j==1?Orange:Sun,{0,.42f,-.953f-.015f*j},{1.2f-.32f*j,.72f-.18f*j,.03f});
                box(Rubber,up*.96f,{2,.14f,2});cyl(Ink,up*1.31f,1.48f,.61f);
                cyl(Steel,up*1.60f,1.59f,.14f);box(Bark,up*1.73f,{.55f,.14f,.21f});
                for(float side:{-1.f,1.f})box(Bark,{side*.83f,1.38f,0},{.34f,.17f,.58f});
                continue;
            }
            if(b.type==B::Bookshelf){
                box(Bark,{0,1.5f,.42f},{2,3,.16f});
                for(float side:{-1.f,1.f})box(Earth,{side*.91f,1.5f,0},{.18f,3,1});
                for(int row=0;row<4;++row){
                    box(Bark,up*(.09f+row*.94f),{2,.18f,1});
                    if(row==3)break;
                    int tones[]={DarkBlue,Mint,Plum,Red,Leaf,Sun,Steel};
                    for(int i=0;i<6;++i){
                        float height=.49f+.084f*((i+row)%4);V foot{-.66f+i*.26f,.18f+row*.94f,-.08f};
                        box(tones[(row*2+i)%7],foot+up*(height*.5f),{.239f,height,.68f});
                        box(Ivory,foot+V{0,height-.12f,-.35f},{.20f,.056f,.026f});
                    }
                }
                continue;
            }
            if(b.type==B::Planter){
                box(Earth,{0,.29f,0},{.74f,.58f,.74f});box(Orange,up*.57f,{.91f,.18f,.91f});
                box(Bark,up*.67f,{.77f,.05f,.77f});
                for(float side:{-1.f,0.f,1.f}){
                    V bud{side*.28f,side==0?1.46f:1.18f,side*.21f};
                    cord(Leaf,up*.65f,bud,.086f);
                    box(Mint,bud+V{.1f,-.24f,0},{.22f,.12f,.16f},{0,0,20});
                    box(side==0?Red:Ivory,bud,{.36f,.27f,.32f},{0,35*side,0});
                    box(Sun,bud+V{0,.043f,-.16f},one*.15f);
                }
                continue;
            }
            if(b.type==B::WindChime){
                box(Bark,up*.115f,{2,.23f,1});
                box(Earth,up*.265f,{1.79f,.09f,.72f});
                for(float side:{-1.f,1.f}){
                    box(Bark,{side*.84f,1.54f,0},{.16f,2.61f,.22f});
                    box(Amber,{side*.84f,2.51f,0},{.19f,.17f,.24f});
                }
                box(Earth,up*2.84f,{1.97f,.24f,.47f});
                box(Dune,up*2.98f,{1.8f,.09f,.53f});
                for(int n=-1;n<=1;++n){
                    V hook{n*.53f,2.74f,0};
                    float sway=sinf(.04f*w.frame+n*2.3f)*.158f;
                    V tip=hook+V{sway,n?-.99f:-.61f,sway*.53f};
                    cord(Sun,hook,tip,.036f);
                    if(n){
                        box(n>0?Blue:Mint,tip-up*.27f,{.2f,.69f,.08f},{0,18*n*1.f,31*sway});
                        box(Ivory,tip-up*.56f,{.19f,.16f,.094f},{0,0,31*sway});
                        box(Sun,tip,{.243f,.087f,.153f});
                    }else{
                        for(float side:{-1.f,1.f})box(Glow,tip,{.26f,.73f,.19f},{0,0,45*side});
                        box(Sun,tip,{.254f,.254f,.25f});
                        cord(Sun,tip,tip-up*.81f,.04f);
                        box(Amber,tip-up*.81f,one*.19f,{0,45,45});
                        if(!previewModel)localLight({frame*tip,{.27f,1.56f,2.47f},up,6,-2});
                    }
                }
                continue;
            }
            if(b.type==B::TableLamp){
                bool lit=y.lampLit(b);
                box(lit?Glow:Glass,up*.65f,{.64f,.94f,.64f});
                if(lit)localLight({frame*(up*.65f),{.6f,2.34f,1.94f},up,8,-2});
                for(float sx:{-1.f,1.f})for(float sz:{-1.f,1.f})
                    box(Bark,{sx*.34f,.65f,sz*.34f},{.09f,1,.09f});
                for(float ry:{.12f,1.17f}){
                    box(Ink,up*ry,{.91f,.21f,.91f});
                    box(Sun,up*ry,{.94f,.055f,.94f});
                }
                box(Steel,up*1.36f,{.35f,.26f,.17f});continue;
            }
            if(b.type==B::Plank){
                for(int j=0;j<4;++j){
                    prim(4,portable+terrainArt::Timber,{0,.25f,j*.5f-.75f},{2,.5f,.493f});
                    for(float x:{-.85f,.85f})cyl(Steel,{x,.5f,j*.5f-.75f},.067f,.022f);
                }
                continue;
            }
            if(b.type==B::Stick||b.type==B::Pebble){
                if(b.type==B::Stick)box(Bark,{0,.12f,0},{.27f,.24f,2});
                else{box(Stone,{0,.25f,0},{.92f,.5f,.83f});box(Grey,{-.07f,.5f,0},{.68f,.27f,.62f});}
                continue;
            }
            if(b.type>=B::CoalOre&&b.type<=B::UraniumOre){
                terrainBox(B::Voyage::CoalRock+b.type-B::CoalOre,up,one*2,true);
                continue;
            }
            if(b.type>=B::Coal&&b.type<=B::CopperBar){
                static constexpr int metal[]={Ink,Orange,Alloy,Sun,Glow,Leaf,Orange};
                int mat=metal[b.type-B::Coal];
                box(mat,up*h*.34f,{1,h*.68f,d});
                box(mat,up*h*.82f,{.84f,h*.36f,d-.18f});
                box(b.type==B::Coal?Steel:White,{-.29f,h,0},{.07f,.014f,d*.53f});
                continue;
            }
            if(b.type==B::TarRoad||b.type==B::Chip||b.type==B::Plastic||b.type==B::Tar){
                box(b.type==B::Chip?Pine:b.type==B::Plastic?Ivory:Rubber,up*h*.5f,{a,h,d});
                if(b.type==B::TarRoad)box(Ivory,{0,h,0},{.11f,.02f,2.24f});
                if(b.type==B::Chip){
                    box(Ink,{0,h,0},{.55f,.05f,.78f});
                    for(int j=0;j<5;++j)box(Sun,{0,h,j*.16f-.32f},{.89f,.032f,.067f});
                }
                continue;
            }
            if(b.type==B::Chest){
                bool stocked=!y.contents(b.id).empty();
                bool open=y.bagOpen&&y.station==B::Chest&&y.chestId==b.id;
                for(int j=0;j<3;++j)
                    prim(4,portable+terrainArt::Timber,up*(.19f+.36f*j),{1.97f,.348f,1.97f});
                box(Ink,up*1.098f,{2,.088f,2});
                box(Steel,up*.08f,{2,.115f,2});
                for(float side:{-1.f,1.f}){
                    box(Steel,{side*.74f,.57f,0},{.135f,1.12f,2.015f});
                    box(Ink,{side*.986f,.64f,0},{.052f,.32f,.77f});
                    box(Alloy,{side*1.026f,.64f,0},{.07f,.13f,.6f});
                    box(Sun,{0,.99f,side},{.34f,.25f,.09f});
                    box(stocked?Glow:Ink,{0,.97f,side*1.057f},{.174f,.09f,.039f});
                }
                if(open&&stocked){
                    box(Sun,up*1.152f,{1.38f,.1f,1.21f});
                    box(Glow,{.38f,1.24f,0},{.37f,.2f,.58f},{0,25,0});
                    box(Alloy,{-.31f,1.23f,0},{.42f,.16f,.88f},{0,-9,0});
                }
                auto baseFrame=frame;
                if(open){
                    V hinge{0,1.14f,-.962f};
                    frame=frame*M::pose(hinge,Q::axis(right,-1.28f))*M::pose(-hinge,{});
                }
                prim(4,portable+terrainArt::Timber,up*1.348f,{2,.388f,2});
                for(float side:{-1.f,1.f}){
                    box(Steel,{side*.74f,1.35f,0},{.135f,.414f,2.022f});
                    box(Sun,{0,1.25f,side},{.34f,.22f,.09f});
                }
                frame=baseFrame;
                continue;
            }
            if(b.type==B::Bed){
                box(Bark,up*.36f,{2,.28f,4});
                for(float x:{-.85f,.85f})for(float z:{-1.85f,1.85f})box(Bark,{x,.2f,z},{.26f,.4f,.26f});
                box(Ivory,up*.65f,{1.94f,.31f,3.95f});
                box(Red,{0,.8f,.51f},{1.97f,.31f,2.93f});
                box(White,{0,.9f,-1.42f},{1.53f,.2f,.79f});
                continue;
            }
            if(b.type==B::Rowboat){
                box(Earth,up*.18f,{3.9f,.36f,5.93f});
                for(float side:{-1.f,1.f}){
                    box(Bark,{side*1.84f,.72f,0},{.31f,.93f,6});
                    box(Bark,{0,.72f,side*2.82f},{3.58f,.93f,.34f});
                    box(Earth,{0,.85f,side*1.23f},{3.51f,.18f,.67f});
                    box(Sun,{side*1.83f,1.15f,0},{.35f,.1f,.34f});
                }
                box(Earth,up*.85f,{3.51f,.18f,.67f});
                continue;
            }
            if(b.type==B::Torch){
                torchModel(i*2.67f,false);
                continue;
            }
            if(b.type==B::Starframe){
                // Centre spar and tapered sweep built from individual load-bearing panels.
                box(DarkBlue,{0,.53f,.21f},{3.93f,1.04f,7.5f});
                box(Ivory,{0,1.11f,.09f},{3.94f,.47f,7.76f});
                box(Steel,{0,.7f,-3.61f},{2.84f,.77f,.78f});
                box(Ink,{0,.83f,-3.98f},{1.8f,.4f,.2f});
                box(Glow,{0,.92f,-4.09f},{1.45f,.12f,.066f});
                for(float side:{-1.f,1.f}){
                    for(int j=0;j<6;j++){
                        float x=side*(2.31f+j*.66f),length=6.7f-.71f*j;
                        float z=3.38f-length*.5f;
                        box(Steel,{x,.71f,z},{.678f,.31f,length});
                        box(j==4?Orange:Ivory,{x,.95f,z},{.663f,.2f,length-.04f});
                        box(DarkBlue,{x,1.05f,3.04f},{.66f,.093f,.58f});
                        box(j%3==0?Glow:Alloy,{x,.86f,z-length*.5f},{.61f,.2f,.097f});
                    }
                    box(Ink,{side*1.964f,.8f,-.1f},{.19f,.33f,6.75f});
                    box(Orange,{side*1.66f,1.349f,0},{.18f,.039f,7.46f});
                    box(Blue,{side*1.62f,1.71f,3.18f},{.148f,1.57f,1.52f},{18,0,-side*17});
                    box(Orange,{side*1.81f,2.36f,3.4f},{.174f,.27f,1.48f},{18,0,-side*17});
                    box(side<0?Hot:Glow,{side*5.968f,.98f,1.65f},{.098f,.19f,1.85f});
                    for(int j=0;j<3;++j)box(Ink,{side*1.17f,.66f,3.98f},{.69f,.116f,.087f});
                }
                for(int x=-2;x<2;++x)for(int z=-4;z<4;++z)cyl(Alloy,{x+.5f,1.394f,z+.5f},.54f,.1f);
                continue;
            }
            if(b.type==B::Jet){
                box(Ink,up*.24f,{1.92f,.48f,1.96f});
                cyl(Steel,{0,.97f,0},1.68f,1.89f,{90,0,0});
                for(float z:{-.74f,.41f,.87f})cyl(z>.7f?Rubber:Orange,{0,.97f,z},1.765f,.2f,{90,0,0});
                for(float side:{-1.f,1.f}){
                    cyl(Ink,{0,.97f,side*.984f},1.42f,.14f,{90,0,0});
                    for(int j=0;j<8;++j){
                        float t=j*tau/8+b.spin;
                        box(Alloy,{.38f*sinf(t),.97f+.38f*cosf(t),side*1.069f},{.12f,.53f,.072f},{0,0,-t/rad});
                    }
                    cyl(b.on?Glow:Steel,{0,.97f,side*1.12f},.57f,.13f,{90,0,0});
                }
                if(b.on){
                    float n=b.rpm,f=1+.073f*sinf(w.frame*1.346f+i);
                    float flame=.34f+3.97f*n*f;
                    for(int j=0;j<6;++j){
                        float frac=(j+.5f)/6.f;
                        float width=(1.11f-frac*.87f)*f;
                        box(j<2?White:j<4?Glow:Blue,{0,.97f,1.14f+frac*flame},{width,width,flame*.201f});
                    }
                    for(float side:{-1.f,1.f})box(Amber,{side*.56f,.97f,1.08f+flame*.21f},{.114f,.22f,flame*.42f});
                    localLight({frame*V{0,.97f,1.5f},{.31f,2.3f,4.5f},up,5,-2});
                }
                continue;
            }
            if(b.type==B::Carbon){
                box(Rubber,up*.2f,{1,.4f,2});
                for(int j=0;j<8;++j)box(j%2?Steel:DarkBlue,{0,.411f,j*.24f-.84f},{.94f,.023f,.098f});
                box(Mint,{-.34f,.433f,0},{.082f,.031f,1.96f});
                continue;
            }
            if(b.type==B::OilRig){
                float cycle=b.process*tau/75.f;
                box(Ink,up*.23f,{2,.46f,2});
                for(float side:{-1.f,1.f})for(float z:{-.62f,.62f}){
                    box(Steel,{side*.58f,1.52f,z},{.186f,2.5f,.18f},{0,0,side*13});
                    for(int j=0;j<3;j++)box(j%2?Orange:Alloy,{0,1.07f+.72f*j,z},{1.47f-.24f*j,.123f,.19f});
                }
                box(Sun,{0,2.83f,0},{.46f,.35f,1.83f},{16*sinf(cycle),0,0});
                cyl(Orange,{0,2.7f,-.72f},.61f,.62f,{0,0,90});
                cyl(Alloy,{0,1.62f+.19f*sinf(cycle),0},.16f,2.63f);
                cyl(Plum,{0,.64f,0},.59f,.38f);
                box(b.on?Glow:Red,{0,.29f,.994f},{.68f,.11f,.061f});
                box(Ink,{0,.83f,-.91f},{1.38f,.65f,.19f});
                if(b.cargo>=0)box(Plum,{0,.81f,-1.025f},{.7f,.52f,.13f});
                continue;
            }
            if(b.type==B::Reservoir||b.type==B::Crude){
                cyl(Rubber,up*.93f,1.86f,1.86f);
                for(float y1:{.12f,1.76f})cyl(Steel,up*y1,1.96f,.2f);
                cyl(Orange,{-.38f,1.91f,.34f},.41f,.17f);
                float level=1.36f*float(b.crudeUnits)/32;
                for(float side:{-1.f,1.f}){
                    box(Plum,{0,.93f,side*.925f},{1.01f,1.36f,.11f});
                    if(level>0)box(Amber,{0,.25f+level*.5f,side*.99f},{.31f,level,.047f});
                    box(b.on?Glow:Red,{side*.66f,1.46f,side*.69f},{.2f,.18f,.18f});
                }
                box(Mint,{0,1.884f,-.3f},{.12f,.04f,.73f});
                for(float side:{-1.f,1.f})box(Mint,{side*.15f,1.89f,-.52f},{.45f,.042f,.128f},{0,-side*45,0});
                continue;
            }
            if(B::machine(b.type)&&b.type!=B::Refinery){
                const int light=b.on?Glow:Red;
                const float progress=sat(float(b.process)/B::cycleFrames(b.type));
                if(B::slopeBelt(b.type)){
                    float sign=B::rising(b.type)?1.f:-1.f;
                    box(B::liquidBelt(b.type)?Plum:Rubber,{0,1.34f,0},{1.82f,.27f,2.77f},{sign*45,0,0});
                    for(float side:{-1.f,1.f}){
                        box(Steel,{side*.868f,1.4f,0},{.24f,.34f,2.72f},{sign*45,0,0});
                        box(B::liquidBelt(b.type)?Plum:Sun,{side*.87f,1.53f,0},{.24f,.095f,2.72f},{sign*45,0,0});
                        box(Ink,{side*.852f,1.08f,-sign*.86f},{.225f,2.13f,.21f});
                        box(DarkBlue,{side*.85f,.123f,0},{.27f,.246f,2});
                    }
                    for(int j=0;j<8;j++){
                        float z=.99f-(j+b.spin)*.244f;
                        box(B::liquidBelt(b.type)?Plum:Steel,{0,1.552f-sign*z,z},{1.48f,.05f,.139f},{sign*45,0,0});
                    }
                    for(float side:{-1.f,1.f})cord(light,{side*.46f,1.43f,.21f*sign},{0,1.64f+sign*.26f,-.26f},.092f);
                }else if(B::belt(b.type)){
                    box(Ink,{0,.27f,0},{1.94f,.48f,1.97f});
                    for(float side:{-1.f,1.f}){
                        box(Steel,{side*.858f,.32f,0},{.266f,.52f,1.994f});
                        box(Sun,{side*.865f,.53f,0},{.272f,.064f,1.98f});
                        for(int j=-1;j<=1;++j){
                            cyl(Rubber,{side,.28f,.59f*j},.39f,.07f,{0,0,90});
                            cyl(Alloy,{side*1.043f,.28f,.59f*j},.21f,.025f,{0,0,90});
                        }
                    }
                    for(int r=0;r<8;++r){
                        float z=.875f-r*.25f-b.spin*.25f;
                        box(r%2?DarkBlue:Rubber,{0,.504f,z},{1.41f,.094f,.22f});
                        if((r%4)==1)for(float side:{-1.f,1.f})
                            box(b.on?Mint:Alloy,{side*.18f,.565f,z},{.46f,.024f,.082f},{0,-side*31,0});
                    }
                    box(light,{-.865f,.602f,.56f},{.14f,.04f,.38f});
                    if(b.type==B::OilBelt){
                        box(Plum,{0,.581f,0},{.96f,.073f,1.99f});
                        for(float side:{-1.f,1.f})cyl(Ink,{side*.58f,.623f,0},.17f,2,{90,0,0});
                    }
                    if(b.type==B::Splitter||b.type==B::Merger){
                        int signal=b.type==B::Splitter?Sun:Mint;
                        box(signal,{0,.59f,0},{1.98f,.062f,.12f});
                        for(float side:{-1.f,1.f})for(float z:{-1.f,1.f}){
                            float q=b.type==B::Splitter?1.f:-1.f;
                            box(signal,{side*.63f,.601f,z*.14f},{.42f,.062f,.12f},{0,z*side*q*45,0});
                        }
                    }
                }else if(b.type==B::Miner){
                    box(Ink,{0,.25f,0},{1.98f,.5f,1.98f});
                    box(Steel,{0,.48f,0},{1.9f,.12f,1.9f});
                    for(float side:{-1.f,1.f})for(float z:{-.7f,.7f}){
                        box(Sun,{side*.785f,1.15f,z},{.27f,1.45f,.31f});
                        for(int j=0;j<3;++j)box(Ink,{side*.785f,.76f+j*.29f,z},{.278f,.107f,.325f});
                    }
                    box(Steel,{0,1.81f,0},{1.99f,.28f,1.98f});
                    box(Orange,{0,1.96f,0},{1.93f,.103f,1.93f});
                    cyl(Rubber,{0,1.53f,0},.97f,.34f);
                    float stroke=.073f*(1+cosf(progress*tau*5));
                    cyl(Alloy,{0,1.08f+stroke,0},.24f,1.1f);
                    for(int j=0;j<4;++j)
                        box(j==0?Sun:Steel,{0,.59f+stroke+.18f*j,0},{.34f+.12f*j,.15f,.29f},{0,progress*1440+40*j,0});
                    box(Ink,{0,1.81f,1},{1.48f,.24f,.04f});
                    for(int j=0;j<8;++j)box(j<8*progress?light:Grey,{.16f*j-.56f,1.81f,1.031f},{.123f,.12f,.053f});
                    if(b.vein.sq()){
                        V n=b.q().inverse()*(b.vein-(b.p+up));
                        if(fabsf(n.y)<.2f)box(Steel,up*1.1f+n*.38f,{.55f+.17f*fabsf(n.x),.55f,.55f+.17f*fabsf(n.z)});
                    }
                }
                if(!B::belt(b.type)){
                    box(Ink,{0,h+.024f,0},{1.12f,.08f,1.44f});
                    box(light,{0,h+.076f,.12f},{.14f,.036f,.8f});
                    for(float side:{-1.f,1.f})box(light,{side*.177f,h+.08f,-.32f},{.58f,.04f,.147f},{0,-side*45,0});
                    box(Ink,{0,.8f,-1},{1.24f,.68f,.05f});
                    box(Sun,{0,.486f,-1.023f},{1.3f,.097f,.082f});
                    box(light,{-.76f,h+.084f,.68f},{.24f,.13f,.23f});
                }
                if(b.cargo>=0){
                    // The inlet vector lets an item turn the corner on a side-fed belt.
                    V p=B::belt(b.type)?up*(.635f+B::inletHeight(b.type)*(1-progress)+B::outletHeight(b.type)*progress)+
                        mix(b.inlet*.96f,front*.96f,progress):
                        b.type==B::Miner?V{0,.585f,-.82f}:V{0,.56f,progress>=1?-.86f:.87f};
                    int k=b.cargo;
                    int ore=k==B::IronOre||k==B::IronBar?Alloy:k==B::GoldOre||k==B::GoldBar?Sun:
                        k==B::Copper||k==B::CopperBar?Orange:k==B::Diamond?Glow:k==B::Coal?Ink:Leaf;
                    if(k==B::Crude||k==B::OilFuel||k==B::Plastic||k==B::Tar){
                        int material=k==B::Crude?Plum:k==B::OilFuel?Sun:k==B::Plastic?Ivory:Ink;
                        if(k==B::Crude){
                            for(int j=-1;j<=1;++j)box(j==0?Plum:DarkBlue,p+V{0,.125f+(.03f*j),.23f*j},{.84f,.21f,.31f});
                            box(Glow,p+V{.18f,.245f,0},{.064f,.044f,.4f});
                        }else{
                            box(material,p+up*.26f,{.68f,.48f,.58f});
                            box(k==B::OilFuel?Orange:Steel,p+up*.3f,{.69f,.086f,.59f});
                        }
                    }else if(k==B::IronBar||k==B::GoldBar||k==B::CopperBar||k==B::UraniumBar){
                        box(ore,p+up*.112f,{.83f,.21f,.48f});
                        box(ore,p+up*.249f,{.72f,.105f,.37f});
                        box(White,p+V{-.21f,.31f,0},{.11f,.02f,.27f});
                    }else{
                        box(k==B::Coal||k==B::Diamond||k==B::Copper?ore:Stone,p+up*.286f,one*.55f);
                        for(float side:{-1.f,1.f}){
                            box(ore,p+V{side*.116f,.568f,side*.109f},{.18f,.04f,.164f});
                            box(ore,p+V{side*.12f,.333f,.282f},{.157f,.173f,.048f});
                            box(ore,p+V{side*.284f,.219f,.07f},{.044f,.211f,.204f});
                        }
                    }
                }
                if(b.type!=B::Furnace)continue;
            }
            if(b.type==B::Furnace){
                box(Stone,up,{1.98f,2,1.98f});
                for(int j=0;j<4;++j)box(Steel,up*(.18f+.51f*j),{2,.32f,2});
                box(Ink,{0,2,0},{1.27f,.02f,1.27f});
                for(float side:{1.f}){
                    box(Ink,{0,.79f,side},{1.4f,.94f,.045f});
                    if(b.on&&b.cargo>=0&&b.process<B::cycleFrames(B::Furnace))for(int j=0;j<5;++j)box(j%2?Hot:Amber,{j*.25f-.5f,.54f,side*1.029f},{.15f,.39f+.16f*sinf(j*6.98f+w.frame*.12f),.03f});
                }
                continue;
            }
            if(b.type==B::Industry){
                box(DarkBlue,up*.68f,{2.89f,1.36f,1.93f});
                box(Steel,up*1.45f,{3,.19f,2});
                for(float side:{-1.f,1.f}){
                    box(Ink,{0,.83f,side*.97f},{2.5f,.77f,.044f});
                    box(Glow,{-.54f,1.04f,side},{1.03f,.075f,.035f});
                    box(Orange,{1,.92f,side},{.17f,.29f,.035f});
                }
                box(Ink,{-.44f,1.75f,-.56f},{1.73f,.53f,.34f});
                box(Glow,{-.44f,1.78f,-.38f},{1.43f,.24f,.04f});
                for(int j=0;j<5;++j)box(Alloy,{-.95f+.28f*j,1.57f,.49f},{.21f,.06f,.54f});
                continue;
            }
            if(b.type==B::Refinery){
                box(Ink,up*.31f,{3,.62f,3});
                for(int j=0;j<3;++j){
                    V dir=j==0?front:j==1?-right:right;
                    box(j==0?Sun:j==1?Ivory:Steel,dir*1.345f+up*.61f,{.51f,.51f,.51f});
                    box(b.on?Glow:Red,dir*1.36f+up*.91f,{.36f,.14f,.36f});
                }
                box(Plum,{0,.62f,1.4f},{.82f,.41f,.26f});
                for(int j=0;j<3;++j){
                    V base=j==0?V{-.77f,0,-.49f}:j==1?V{.7f,0,-.56f}:V{0,0,.74f};
                    float height=3.36f-j*.52f;
                    cyl(Steel,base+up*(.6f+height*.5f),1.26f,height);
                    for(float l:{.16f,.86f})cyl(j==0?Orange:j==1?Sun:Blue,base+up*(.6f+height*l),1.33f,.21f);
                    cyl(Ink,base+up*(height+.59f),.84f,.1f);
                }
                continue;
            }
            if(b.type==B::Hydro){
                float rate=y.waterPower(b.p);
                box(DarkBlue,up*.16f,{2,.32f,2});
                for(float side:{-1.f,1.f})box(Steel,{side*.85f,.78f,0},{.29f,1.37f,.59f});
                cyl(Orange,up*1.13f,.31f,2,{0,0,90});
                for(int j=0;j<8;++j){
                    float r=j*.785398f+rate*w.frame*.064f;
                    box(j%2?Alloy:Blue,{0,1.13f+.42f*cosf(r),.42f*sinf(r)},{1.21f,.82f,.11f},{r/rad,0,0});
                }
                box(rate>0?Glow:Red,{0,.21f,1},{.56f,.09f,.033f});
                continue;
            }
