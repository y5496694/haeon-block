    if(y.voyage.active&&y.voyage.playing()&&eyePosition.y<-9.f){
        const float t=y.voyage.clock/60.f;
        for(const auto& f:y.wildlife){
            if(!f.hp||!f.cavern())continue;
            float range=(eyePosition-f.p).sq();
            if(range>37*37||range<.16f)continue;
            bool bear=f.species==B::CaveBear,detail=range<21*21;
            float gait=std::min(1.f,B::flat(f.v).len()*.41f);
            float wave=sinf(f.phase)*gait,breathe=sinf(t*2+f.home.x);
            float ready=f.windup?smooth(1.f-f.windup/(bear?42.f:27.f)):0.f;
            // Play out the swing after contact consumes the damage window.
            int follow=bear?f.cool-118:f.burst;
            float attack=follow>0&&follow<=23?sinf(pi*follow/(bear?13.f:23.f)):0.f;
            float bob=fabsf(wave)*.068f+breathe*.026f;
            int hide=f.hurt>9?Hot:bear?Earth:Spruce;
            int eyes=f.hunting?Hot:f.fed?Ink:Amber;
            M base=M::pose(f.p+up*bob,f.facing());
            if(bear){
                // Rise onto the rear legs, sweep the forepaws, return to all fours.
                float rear=ready+sat((follow-6)/7.f);
                float rest=f.fed?smooth((3600-f.fed)/29.f)*smooth(f.fed/39.f):0.f;
                float sit=.26f*rest;
                M trunk=base*M::pose({0,.11f+.34f*rear-sit,0},Q::axis(right,.45f*rear-.14f*attack));
                frame=trunk;
                box(hide,{0,0,.12f},{1.68f,1.43f,2.29f});
                box(hide,{0,.32f,-.46f},{1.79f,1.12f,1.36f});
                box(Bark,{0,.04f,.99f},{1.43f,1.22f,.76f});
                box(Dune,{0,-.14f,-1.04f},{1.08f,.62f,.19f});
                for(float side:{-1.f,1.f}){
                    for(float fore:{-1.f,1.f}){
                        float swing=.53f*fore*side*wave;
                        if(fore<0)swing+=rear*1.08f+attack*(1.35f+.39f*side)+sit*1.9f;
                        V hip{.56f*side,fore<0?.04f:-.09f,.74f*fore};
                        frame=(fore<0?trunk:base)*M::pose(hip,Q::axis(right,swing));
                        box(hide,{0,-.37f,0},{.62f,.93f,.75f});
                        box(Bark,{0,-.87f,-.09f},{.66f,.39f,.86f});
                        if(detail)for(int j=-1;j<=1;++j)
                            box(Ivory,{.174f*j,-.92f,-.55f},{.094f,.108f,.22f},{-11,0,0});
                    }
                }
                frame=trunk*M::pose({0,.38f,-1.12f},Q::euler({-21*rear-4+4*breathe-8*sit+rest*3*sinf(7*t),3*wave,0}));
                box(hide,{},{1.28f,1.07f,1.12f});
                box(Dune,{0,-.174f,-.65f},{.77f,.51f,.56f});
                box(Ink,{0,-.053f,-.939f},{.39f,.23f,.13f});
                if(detail)box(Bark,{0,-.307f,-.937f},{.43f,.064f,.043f});
                if(f.fed>3400&&detail){
                    float bite=smooth((f.fed-3400)/96.f);
                    V morsel{0,-.36f+.043f*sinf(t*7),-.984f};
                    box(Ivory,morsel,{.86f*bite,.16f,.19f},{0,0,-11});
                    box(Skin,morsel+front*.069f,{.77f*bite,.097f,.12f},{0,0,-11});
                }
                for(float side:{-1.f,1.f}){
                    box(Bark,{side*.56f,.55f,.13f},{.39f,.414f,.37f},{0,0,-side*12});
                    if(detail)box(Skin,{side*.55f,.588f,-.07f},{.198f,.222f,.05f});
                    box(eyes,{side*.39f,.11f,-.57f},{.174f,f.fed?.048f:.154f,.084f});
                    if(detail){
                        box(Bark,{side*.4f,.27f,-.57f},{.37f,.109f,.111f},{0,0,side*(f.hunting?22.f:5.f)});
                        if(!f.fed)box(Bright,{side*.363f,.148f,-.621f},one*.05f);
                        if(f.hunting)box(White,{side*.28f,-.45f,-.78f},{.092f,.17f,.114f});
                    }
                }
            }else{
                // The raptor coils before a leap. Its tail follows the hips
                // with a delay instead of rotating as a single rigid stick.
                float coil=ready*.33f;
                M trunk=base*M::pose({0,.09f-coil,0},Q::axis(right,.16f-.13f*attack+.06f*wave));
                frame=trunk;
                box(hide,{0,0,.13f},{1.13f,1.01f,1.92f});
                box(Dune,{0,-.34f,-.13f},{.87f,.44f,1.49f});
                for(int j=0;j<5;++j)
                    box(j%2?Orange:Red,{0,.52f,.34f*j-.6f},{.194f,.48f-.05f*j,.259f},{-22,0,0});
                frame=trunk*M::pose({0,.123f,.94f});
                for(int j=0;j<4;++j){
                    frame=frame*M::pose({},Q::euler({-4+3*breathe,7*sinf(f.phase-.69f*j)+3*wave,0}));
                    float width=.67f-j*.15f;
                    box(j==3?Orange:hide,{0,0,.266f},{width,width,.646f});
                    frame=frame*M::pose({0,0,.53f});
                }
                for(float side:{-1.f,1.f}){
                    float swing=side*wave,foot=std::max(0.f,side*cosf(f.phase))*gait;
                    V hip{side*.515f,.06f-coil,.29f};
                    V knee{side*.551f,-.47f-coil*.62f,.04f-.27f*swing-.29f*coil};
                    V heel{side*.531f,-1.066f+foot*.29f+attack*.27f,.36f-.56f*swing};
                    frame=base;
                    cord(hide,hip,knee,.44f);
                    cord(Pine,knee,heel,.293f);
                    box(hide,heel+front*.19f,{.43f,.233f,.72f});
                    if(detail){
                        for(float claw:{-.12f,.12f})box(Ivory,heel+V{claw,-.04f,-.629f},{.103f,.144f,.27f},{-15,0,0});
                        for(int j=0;j<3;++j)box(Pine,{side*.573f,.29f-coil,.44f*j-.42f},{.038f,.54f,.146f},{21,0,0});
                    }
                    frame=trunk*M::pose({side*.47f,-.07f,-.61f},Q::axis(right,.58f+.19f*swing+.93f*attack));
                    box(hide,{0,-.273f,0},{.185f,.61f,.23f});
                    box(Dune,{0,-.54f,-.154f},{.16f,.139f,.42f});
                }
                frame=trunk*M::pose({0,.44f,-.77f},Q::euler({-9-8*attack,5*wave,0}));
                box(hide,{},{.69f,1.04f,.69f},{-26,0,0});
                frame=frame*M::pose({0,.39f,-.43f});
                box(hide,{},{.887f,.651f,.96f});
                box(hide,{0,-.05f,-.658f},{.724f,.38f,.697f});
                box(Red,{0,.417f,.087f},{.22f,.39f,.84f},{-23,0,0});
                box(Orange,{0,.58f,.26f},{.135f,.25f,.62f},{-33,0,0});
                for(float side:{-1.f,1.f}){
                    box(eyes,{side*.423f,.075f,-.408f},{.138f,.19f,.23f});
                    box(Ink,{side*.423f,.07f,-.529f},{.049f,.166f,.038f});
                    if(detail){
                        box(Ink,{side*.196f,.023f,-1.014f},{.105f,.082f,.049f});
                        for(int j=0;j<4;++j)box(White,{side*.295f,-.298f,-.882f+j*.19f},{.094f,.177f,.108f});
                    }
                }
                frame=frame*M::pose({0,-.253f,-.21f},Q::axis(right,-.09f-.48f*ready-.37f*attack));
                box(Dune,{0,-.085f,-.366f},{.64f,.185f,.79f});
                if(detail)box(Red,{0,.01f,-.364f},{.47f,.063f,.63f});
            }
            frame=M::pose(f.p+up*(bear?1.91f+.95f*ready:2.43f),Q::axis(up,w.yaw*rad));
            if(f.hunting||f.hurt){
                float hp=f.hp/f.info().health;
                box(Ink,{},{1.92f,.18f,.069f});
                box(Hot,{(hp-1)*.91f,0,0},{1.82f*hp,.113f,.075f});
            }
            if(f.windup||f.burst){
                box(Amber,up*.54f,{.177f,.44f,.18f});box(Amber,up*.18f,one*.166f);
                localLight({f.p+f.facing()*front*1.92f+up*.67f,{2.1f,.49f,.09f},up,5,-2});
            }else if(f.fed){
                box(Leaf,{},{.23f,.23f,.08f},{0,0,45});
                for(float side:{-1.f,1.f})box(Leaf,{side*.108f,.083f,0},{.16f,.15f,.08f});
            }
        }
        frame={};
    }
