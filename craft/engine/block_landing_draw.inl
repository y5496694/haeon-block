    // A scorched service hatch on the exposed side of the overturned ship.
    if(t<5.45f&&!v.playing())return;
    frame=M::pose({5.6f,S::floorY,-6.17f});
    box(Steel,{0,.92f,-.32f},{2.28f,1.87f,1.25f});
    box(Orange,{0,.86f,.32f},{2.08f,1.74f,.14f});
    box(Ink,{0,.81f,.415f},{1.84f,1.58f,.08f});
    for(float side:{-1.f,1.f}){
        box(Hot,{side*1.04f,1.64f,.43f},{.12f,.13f,.13f});
        box(Grey,{side*1.04f,.81f,.43f},{.09f,.88f,.15f});
    }
    frame=frame*M::pose({-.98f,0,.53f},Q::axis(up,-1.94f*(v.playing()?1:v.beat(5.5f,6.3f))));
    box(Alloy,{.98f,.87f,0},{1.94f,1.65f,.14f});
    box(DarkBlue,{.95f,1.13f,-.09f},{1.45f,.59f,.08f});
    box(Orange,{.95f,.41f,-.09f},{1.86f,.17f,.08f});
    if(v.playing()||t<5.6f)return;
    auto ease=[&](float a,float b){return v.beat(a,b);};
    auto pulse=[&](float a,float b,float c,float d){return ease(a,b)-ease(c,d);};
    float crawl=1-ease(7.94f,8.96f),examine=pulse(13.96f,14.83f,17.25f,18.19f);
    float shock=pulse(15.27f,15.51f,16.79f,17.66f),scratch=pulse(17.33f,18.17f,20.31f,21.05f);
    float search=pulse(24.36f,24.98f,26.06f,26.7f),carry=pulse(25.94f,26.7f,30.37f,31.f);
    float wipe=pulse(28.39f,28.88f,29.93f,30.52f),stow=ease(29.97f,30.79f);
    float walk=pulse(23.32f,23.77f,24.57f,24.99f)+pulse(31,31.81f,34.63f,35.4f);
    float yaw=180-17*ease(8.17f,9.7f)+29*ease(11.36f,13.52f)-12*ease(14.13f,15.26f)
              -180*ease(22.82f,23.77f)+192*ease(26.06f,27.21f)-43*ease(30.88f,31.82f)-149*ease(34.53f,35.93f);
    float sway=sinf(7*t),swing=walk*sway;
    float lean=-68*crawl-35*search-9*examine+12*shock-5*walk-4*scratch;
    float bob=.071f*fabsf(swing)-.65f*crawl-.19f*search+.019f*sinf(t*4);
    if(v.cover)yaw=158;
    M root=M::pose(v.landingFeet(),Q::axis(up,yaw*rad));
    M torso=root*M::pose({0,.97f+bob,0},Q::euler({lean,search*11*sway,crawl*5*sway+scratch*6}))*M::pose({0,-.97f,0});
    auto segment=[&](int paint,V a,V b,float size,float depth){
        V d=(b-a).unit(),axis=cross(up,d);
        auto q=Q::axis(axis.sq()<1.e-7f?right:axis.unit(),acosf(std::clamp(d.y,-1.f,1.f)));
        prim(0,paint,(a+b)*.5f,{size,(a-b).len()+.065f,depth},q);
    };
    float brush=sinf((t-28.75f)*10);
    V guide=mix(V{-.21f,1.63f,-.92f},V{-.07f,1.61f,-.21f},stow);
    for(float side:{-1.f,1.f}){
        frame=root;
        float k=side*sway;
        V hip{side*.234f,.974f+bob,0};
        V foot=mix(V{side*.26f,.16f+walk*.26f*std::max(0.f,side*cosf(t*7)),.52f*side*swing},
                   V{side*.28f,.19f,.89f+.26f*k},crawl);
        V knee=mix(mix(hip,foot,.5f)+front*(.09f+search*.24f),V{.27f*side,.21f,.35f+k*.23f},crawl);
        segment(DarkBlue,hip,knee,.406f,.47f);
        segment(DarkBlue,knee,foot,.41f,.45f);
        box(Steel,knee+front*.18f,{.33f,.21f,.12f});
        box(Ink,foot+front*.04f,{.45f,.28f,.61f},{-55*crawl,0,0});
        frame=torso;
        V shoulder{side*.663f,1.88f,0};
        V hand{side*.68f,1.f,side*swing*-.45f};
        hand=mix(hand,V{side*.63f,2.14f+.32f*k,-.61f+.145f*k},crawl);
        hand=mix(hand,V{side*(.35f+.49f*shock),1.86f+.36f*shock+.13f*k,-.84f},examine);
        hand=mix(hand,V{side*.29f,1.69f+.025f*sway,-.94f},scratch);
        hand=mix(hand,V{.42f*side,2.19f+.16f*k,-.78f+.17f*k},search);
        if(side<0)hand=mix(hand,guide+V{-.26f,-.21f,0},carry);
        else {
            hand=mix(hand,V{.22f,1.4f,-.76f},carry);
            hand=mix(hand,guide+V{.16f+brush*.34f,.22f,-.09f},wipe);
        }
        V elbow=mix(shoulder,hand,.51f)+V{side*(.072f+.22f*scratch+.1f*examine),-.24f*(examine+carry+search)-.21f*crawl,.1f};
        segment(DarkBlue,shoulder,elbow,.36f,.41f);
        segment(DarkBlue,elbow,hand,.32f,.355f);
        box(Orange,shoulder,{.395f,.28f,.49f});
        box(White,shoulder-up*.134f,{.399f,.065f,.5f});
        segment(Orange,mix(elbow,hand,.55f),mix(elbow,hand,.68f),.341f,.365f);
        box(Skin,hand,{.33f,.32f,.34f},{12*examine,0,side*17*shock});
        box(Skin,hand+V{side*-.166f,.02f,-.035f},{.11f,.16f,.19f});
    }
    frame=torso;
    box(DarkBlue,{0,1.48f,0},{1,1.12f,.68f});
    box(Orange,{0,1.95f,0},{1.04f,.24f,.7f});
    box(White,{0,1.8f,0},{1.03f,.065f,.7f});
    box(Ink,{0,1.07f,0},{1.02f,.17f,.71f});
    box(Steel,{0,1.53f,.38f},{.72f,.79f,.21f});
    box(Ivory,{0,1.54f,.5f},{.59f,.56f,.05f});
    for(int j=0;j<3;++j)box(j==2?Glow:Ink,{0,1.7f-.14f*j,.54f},{.43f,.07f,.04f});
    for(float s:{-1.f,1.f}){
        V broken=mix(V{s*.069f,1.56f,-.404f},V{s*.18f,1.88f,-1.08f},scratch);
        cord(Ink,{s*.34f,2.04f,-.39f},broken,.033f);
        box(Red,broken,{.113f,.142f,.082f},{0,0,17*s});
        cyl(Red,broken+front*.064f,.08f,.05f,{90,0,0});
        if(s<0)box(Red,broken+V{-.035f,-.089f,0},{.053f,.073f,.078f},{0,0,-12});
    }
    box(Skin,{0,2.07f,0},{.38f,.24f,.39f});
    float glance=32*pulse(9.25f,9.98f,10.42f,11.36f)-41*pulse(10.86f,11.57f,12.41f,13.56f)
                +23*pulse(12.8f,13.8f,14.2f,14.87f)+examine*17*sinf(t*4)+23*pulse(21.04f,21.65f,22.92f,23.6f);
    float pitch=(v.cover?5.f:0.f)+42*crawl+11*pulse(10.4f,11.43f,13.61f,14.37f)-24*examine-22*scratch+10*shock-18*carry-5*walk-7*ease(35,35.9f);
    frame=torso*M::pose({0,2.37f,0},Q::euler({pitch+2*sinf(t*4),glance,-10*scratch+4*sway*examine}),one*.82f);
    box(Skin,{},{.89f,.82f,.8f});
    box(Ink,{0,.371f,.021f},{.986f,.252f,.906f});
    box(Ink,{0,.117f,.339f},{.936f,.51f,.22f});
    box(Ink,{.22f,.255f,-.39f},{.45f,.19f,.13f},{0,0,-12});
    float talk=v.caption().empty()?0:.061f*fabsf(sinf(t*13));
    float worry=pulse(8,8.8f,11,12)+scratch;
    box(Earth,{0,-.256f,-.405f},{.29f-.12f*shock,.043f+talk+.115f*shock,.035f});
    for(float s:{-1.f,1.f}){
        box(White,{s*.206f,-.022f,-.403f},{.13f+.071f*shock,.141f+.072f*shock,.026f});
        box(Ink,{s*.205f-.0009f*glance,-.024f,-.422f},{.096f-.029f*shock,.121f-.026f*shock,.038f});
        box(Ink,{s*.207f,.108f+.088f*shock+.025f*worry,-.421f},{.205f,.044f,.043f},{0,0,(6-25*worry-10*shock)*s});
        box(Grey,{s*.434f,.144f,-.063f},{.082f,.3f,.58f});
        box(Skin,{s*.461f,-.056f,0},{.103f,.218f,.24f});
        box(Earth,{s*.327f,-.334f,-.393f},{.19f,.1f,.042f});
    }
    if(carry>0){
        float size=ease(25.96f,26.34f)*(1-ease(30.34f,30.84f));
        if(size>.001f){
            frame=torso*M::pose(guide,Q::euler({-13+12*stow,11+19*stow,7-17*stow}),one*size);
            box(Ivory,{},{.59f,.77f,.141f});
            for(float sign:{-1.f,1.f})box(Orange,{0,0,.088f*sign},{.64f,.81f,.042f});
            box(DarkBlue,{-.295f,0,0},{.112f,.82f,.223f});
            box(White,{.031f,.079f,-.12f},{.327f,.102f,.025f});
            box(White,{.031f,.079f,-.12f},{.104f,.327f,.025f});
            box(Ink,{.035f,-.213f,-.12f},{.31f,.045f,.025f});
            box(Sun,{.192f,-.41f,0},{.077f,.182f,.041f});
        }
        if(t>28.9f&&t<30.3f){
            frame=torso;
            for(int i=0;i<42;i++){
                float a=t-28.9f-(i%3)*.31f-i*.002f;
                if(a<=0||a>=.59f)continue;
                box(i%3?Dune:Ivory,guide+V{cosf(i*23.f)*(.16f+1.21f*a),.21f+a*(.62f+i%5*.28f)-2.92f*a*a,-.2f-a*.48f},one*(.043f-.061f*a));
            }
        }
    }
