    if(y.voyage.active&&y.voyage.playing()&&y.night()){
        float t=y.voyage.clock/60.f;
        for(const auto& f:y.wildlife){
            if(!f.hp||!f.nocturnal())continue;
            bool wolf=f.species==B::CinderHound;
            float range=(eyePosition-f.p).sq();
            if(!wolf&&f.burst&&(eyePosition-f.orb).sq()<40*40){
                // A bright core and a tapering tail show direction even from the side.
                frame=M::pose(f.orb);
                box(Bright,{},one*.31f,{t*224,39,t*143});
                hoop(Glow,{},.58f,{40,t*145,37});
                for(int j=1;j<=5;++j)
                    box(j<3?Glow:Plum,-f.rush*(.3f*j),one*(.28f-j*.042f),{j*39.f,t*165,45});
                localLight({f.orb,{.25f,1.36f,2.83f},up,5.8f,-2});
            }
            if(range>42*42||range<.16f)continue;
            bool detail=range<24*24;
            float stride=std::min(1.f,B::flat(f.v).len()*.34f);
            float step=sinf(f.phase)*stride,breathe=sinf(3.6f*t+f.home.x);
            float ready=f.windup?smooth(1.f-f.windup/(wolf?30.f:61.f)):0.f;
            float bite=wolf&&f.burst?sinf(pi*f.burst/18.f):0.f;
            int shell=f.hurt>8?Hot:wolf?Steel:Plum;
            M root=M::pose(f.p,f.facing());
            if(wolf){
                float lift=.032f*breathe+.061f*fabsf(step)-.24f*ready;
                M trunk=root*M::pose({0,.085f+lift,0},Q::axis(right,.08f*step-.18f*ready+.17f*bite));
                frame=trunk;
                box(Ink,{0,.02f,0},{.92f,.8f,1.9f});
                box(shell,{0,.12f,-.44f},{1.18f,.95f,.81f});
                box(shell,{0,.01f,.68f},{1.02f,.76f,.58f});
                for(int j=0;j<4;++j){
                    float h=.39f-.063f*j;
                    box(Ink,{0,.48f-.04f*j,-.66f+.34f*j},{.31f,h+.11f,.34f},{30,0,0});
                    box(j==0?Bright:Amber,{0,.57f-.074f*j,-.58f+.34f*j},{.17f,h,.145f},{30,0,0});
                }
                frame=trunk*M::pose({0,.016f,.93f},Q::euler({-27+18*breathe,22*sinf(t*3),0}));
                box(Ink,{0,0,.41f},{.33f,.35f,.92f});
                box(Amber,{0,.05f,.87f},{.25f,.23f,.34f},{-22,0,0});
                for(float side:{-1.f,1.f}){
                    for(float fore:{-1.f,1.f}){
                        float swing=side*fore*.69f*step+fore*(.53f*bite-.38f*ready);
                        frame=root*M::pose({.40f*side,.035f+lift,.63f*fore},Q::axis(right,swing));
                        box(shell,{0,-.14f,0},{.39f,.49f,.44f});
                        frame=frame*M::pose({0,-.33f,0},Q::axis(right,-swing*.48f));
                        float calf=.36f+lift;
                        box(Ink,{0,-calf*.5f,.03f},{.25f,calf+.12f,.28f});
                        box(shell,{0,-calf,-.074f},{.36f,.29f,.54f});
                        if(detail)box(Amber,{0,.09f-calf,-.15f},{.37f,.064f,.31f});
                    }
                    frame=trunk;
                    for(int j=0;j<3;++j)box(Amber,{.474f*side,.09f,.043f+j*.116f},{.055f,.34f,.053f},{-25,0,0});
                }
                frame=trunk*M::pose({0,.35f,-.97f-.19f*bite},Q::axis(right,-.12f-.14f*bite));
                box(Ink,{},{1.03f,.79f,.8f});
                box(shell,{0,.29f,-.1f},{.95f,.29f,.77f});
                box(shell,{0,-.11f,-.56f},{.65f,.33f,.52f});
                box(Rubber,{0,-.006f,-.81f},{.43f,.19f,.13f});
                for(float side:{-1.f,1.f}){
                    box(shell,{.375f*side,.49f,.08f},{.265f,.54f,.33f},{17,0,-14*side});
                    box(Orange,{.38f*side,.51f,-.066f},{.116f,.36f,.08f},{17,0,-14*side});
                    box(f.windup?Bright:Amber,{.316f*side,.08f,-.422f},{.275f,.113f,.074f},{0,0,side*19});
                    if(detail)box(Ivory,{.252f*side,-.324f,-.675f},{.1f,.21f,.11f});
                }
                frame=frame*M::pose({0,-.247f,-.24f},Q::axis(right,-.14f-.42f*ready-.59f*bite));
                box(Hot,{0,-.07f,-.236f},{.47f,.131f,.49f});
                box(Ink,{0,-.19f,-.258f},{.54f,.17f,.59f});
                if(detail)localLight({f.p+f.facing()*front*1.57f+up*.63f,{1.66f+ready*2,.43f,.09f},up,3.79f+ready*2,-2});
            }else{
                // A broken stone robe surrounds the suspended core.
                frame=root*M::pose(up*(.13f*breathe+.19f*ready),Q::axis(front,.08f*step));
                M robe=frame;
                box(Ink,{0,.01f,0},{1.22f,.95f,.78f});
                box(DarkBlue,{0,-.46f,0},{1.03f,.34f,.69f});
                hoop(Glow,{0,-.56f,0},1.24f,{0,t*36,0});
                for(int j=0;j<7;++j){
                    float a=j*tau/7+t*.84f;
                    box(j%2?DarkBlue:shell,{.461f*cosf(a),-.85f+.078f*sinf(2*t+j),.39f*sinf(a)},
                        {.31f,.45f,.31f},{0,-a/rad,0});
                }
                box(shell,{0,.73f,0},{1.18f,.88f,.94f});
                box(DarkBlue,{0,.72f,-.416f},{.965f,.73f,.36f});
                box(Ink,{0,.66f,-.57f},{.754f,.57f,.19f});
                box(f.windup?Bright:Glow,{0,.68f,-.688f},{.267f,.267f,.098f},{0,0,45});
                box(Plum,{0,.68f,-.755f},{.103f,.26f,.029f});
                box(Amber,{0,1.116f,-.34f},{1.11f,.082f,.49f});
                hoop(Plum,{0,.72f,.42f},1.82f,{90,0,t*52});
                for(float side:{-1.f,1.f}){
                    frame=robe;
                    box(shell,{.577f*side,1.13f,0},{.235f,.59f,.29f},{-17,0,-26*side});
                    box(Glow,{.752f*side,1.44f,.09f},{.18f,.21f,.19f},{-13,0,-26*side});
                    box(DarkBlue,{.73f*side,.183f,0},{.43f,.45f,.67f},{0,0,-20*side});
                    V hand={side*(.94f-.49f*ready),-.184f+.6f*ready+.11f*step*side,-.51f-.5f*ready};
                    box(shell,hand,{.43f,.54f,.41f},{-33,0,side*15});
                    box(Glow,hand+front*.176f,{.24f,.27f,.23f},{0,0,45});
                    if(detail)for(int j=-1;j<=1;++j)box(Ink,hand+V{j*.141f,.136f,-.27f},{.115f,.27f,.16f},{-16,0,0});
                }
                box(Glow,{0,.023f,-.432f},one*.272f,{32,t*78,45});
                if(f.windup){
                    V focus=f.p+up*.41f+f.rush*1.33f;
                    frame=M::pose(focus);
                    hoop(Glow,{},.58f+ready*.72f,{90,f.yaw,t*132});
                    box(Bright,{},one*(.09f+.28f*ready),{t*120,27,45});
                    for(int j=1;j<6;++j)box(Glow,f.rush*(.42f*j),one*(.079f+.026f*sinf(15*t-j)),{45,0,45});
                }
                if(detail)localLight({f.p+f.facing()*front*1.5f+up*.91f,{.34f,1.22f+ready,2.39f+ready},up,4.8f+ready,-2});
            }
            frame=M::pose(f.p+up*(wolf?1.6f:2.04f),Q::axis(up,w.yaw*rad));
            if(f.hunting||f.hurt){
                float hp=f.hp/f.info().health;
                box(Ink,{},{1.81f,.18f,.069f});
                box(Hot,{(hp-1)*.85f,0,0},{1.7f*hp,.113f,.075f});
            }
            if(f.windup){
                box(wolf?Amber:Glow,up*.55f,{.156f,.46f,.17f});
                box(wolf?Amber:Glow,up*.17f,one*.146f);
            }
        }
        frame={};
    }
