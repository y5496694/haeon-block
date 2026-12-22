    if(y.voyage.active&&y.voyage.playing()&&eyePosition.y>-15&&eyePosition.y<380){
        for(const auto& f:y.wildlife){
            if(!f.airborne()||!f.hp)continue;
            float range=(eyePosition-f.p).sq();
            if(range>69*69||range<.08f)continue;
            bool close=range<22*22,detail=range<39*39;
            float stroke=sinf(f.phase),trail=sinf(f.phase-.83f);
            if(f.species==B::DriftBloom){
                frame=M::pose(f.p,Q::euler({6*stroke,f.phase*31.f,7*trail}));
                box(Glow,{},one*.52f,{0,42,0});
                auto core=frame;
                for(int j=0;j<6;++j){
                    frame=core*M::pose({},Q::axis(up,j*pi/3));
                    box(j%2?Ivory:Foam,{0,.23f,-.51f},{.388f,.204f,.68f},{23+8*stroke,0,0});
                    if(detail)box(j%2?Mint:Glow,{0,.41f,-.78f},{.25f,.147f,.21f},{28,0,0});
                    if(detail&&j%2==0){
                        V root{0,-.2f,-.16f},tip{.135f*trail,-.82f,-.27f-.1f*stroke};
                        cord(Mint,root,tip,.054f);box(Glow,tip,one*.126f);
                    }
                    if(close){
                        float k=fmodf(y.voyage.clock*.006f+j*.26f,1.f);
                        box(Bright,{.36f*trail,.53f+k*.88f,-.28f-k*.5f},one*(.09f*(1-k)+.026f));
                    }
                }
                frame=core;
                box(Sun,up*.31f,{.35f,.22f,.35f},{0,31,0});
                if(detail)localLight({f.p,{.17f,1.2f,1.65f},up,5,-2});
                continue;
            }
            if(f.species==B::LunaMoth){
                frame=M::pose(f.p,f.facing()*Q::axis(right,.29f));
                box(Plum,{},{.162f,.19f,.59f});
                for(float side:{-1.f,1.f}){
                    V at{side*.28f,.19f*stroke,0};
                    box(Mint,at,{.62f,.052f,.48f},{0,side*13,side*stroke*49});
                    box(Glow,at+V{side*.19f,.22f*stroke,-.086f},{.23f,.081f,.44f},{0,side*13,side*stroke*49});
                    box(Blue,{.21f*side,.18f*trail,.28f},{.41f,.07f,.272f},{0,-22*side,side*trail*47});
                    if(close){
                        cord(Plum,{0,0,-.23f},{side*.21f,.13f,-.43f},.042f);
                        box(Sun,{side*.21f,.13f,-.43f},one*.083f);
                    }
                }
                if(detail)localLight({f.p,{.57f,1.67f,1.32f},up,4,-2});
            }else{
                const bool eagle=f.species==B::GoldenEagle,gull=f.species==B::Gull;
                const float scale=eagle?1.36f:gull?.99f:.69f;
                const int coat=f.hurt>9?Hot:eagle?Bark:gull?Ivory:DarkBlue;
                const int throat=eagle?Sun:gull?White:Red;
                float speed=B::flat(f.v).len();
                float bank=std::clamp(dot(f.facing()*right,f.v)*-7.f,-32.f,32.f);
                float pitch=std::clamp(f.v.y*4.f,-29.f,26.f);
                float glide=(eagle||gull)&&speed>3.f&&fabsf(f.v.y)<1.3f?.17f:1.f;
                frame=M::pose(f.p+up*(.054f*trail*glide),f.facing()*Q::euler({pitch,0,bank}),one*scale);
                M body=frame;
                box(coat,{},{.57f,.53f,1.18f},{6,0,0});
                box(eagle?Earth:Ivory,{0,-.16f,-.08f},{.5f,.32f,.95f});
                box(eagle?Dune:coat,{0,.19f,-.57f},{.5f,.47f,.53f});
                box(throat,{0,-.008f,-.658f},{.48f,.186f,.3f});
                box(eagle?Sun:Orange,{0,.117f,-.91f},{.21f,.142f,.316f});
                if(detail&&eagle)box(Sun,{0,.027f,-1.041f},{.165f,.19f,.14f},{21,0,0});
                for(float side:{-1.f,1.f}){
                    if(detail){
                        V eye{side*.24f,.226f,-.7f};
                        box(Ink,eye,one*.125f);
                        if(close)box(Bright,eye+V{side*.06f,.027f,-.036f},one*.046f);
                        if(speed<1.65f)box(Orange,{side*.142f,-.37f,.12f},{.073f,.18f,.16f});
                    }
                    if(gull||eagle)box(eagle?Dune:Ivory,{side*.12f,.01f,.708f},{.32f,.096f,.57f},{-6,side*13,side*4});
                    else box(Blue,{side*.23f,0,.82f},{.119f,.101f,.87f},{0,side*23,0});
                    // Two hinges carry the leading edge and the trailing flight feathers.
                    float flap=stroke*glide*46.f+6.f;
                    frame=body*M::pose({side*.218f,.117f,-.16f},Q::axis(front,-side*flap*rad));
                    box(gull?Alloy:coat,{side*.41f,0,.078f},{.89f,.151f,.628f},{0,-side*11,0});
                    frame=frame*M::pose({side*.812f,0,.164f},Q::axis(front,-side*(trail*glide*32.f-14.f)*rad));
                    box(eagle?Earth:gull?Ivory:Blue,{side*.355f,0,.116f},{.784f,.115f,.458f},{0,-side*17,0});
                    if(detail){
                        for(int j=0;j<3;++j)box(j==0&&eagle?Sun:Ink,
                            {side*(.793f-j*.087f),-.013f,.131f+j*.186f},{.46f,.089f,.153f},{0,-side*(12+j*10),0});
                    }else box(Ink,{side*.801f,0,.24f},{.34f,.098f,.386f},{0,-side*19,0});
                    frame=body;
                }
            }
            if(f.fed&&detail){
                frame=M::pose(f.p+up*(f.info().extent.y+.63f),Q::axis(up,w.yaw*rad));
                box(Red,{},V{.193f,.193f,.069f},{0,0,45});
                for(float side:{-1.f,1.f})box(Red,{side*.08f,.074f,0},{.143f,.13f,.07f});
            }
        }
        frame={};
    }
