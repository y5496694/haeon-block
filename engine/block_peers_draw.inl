// Remote explorers share the local worker's proportions, armour palette and
// animation phases. Their gait is measured on the server, not by packet rate.
if(!w.local.empty()){
    auto savedFrame=frame;
    for(auto& [who,p]:w.remote.fields()){
        V position=vec(p.at("at"));
        if(who==w.local||(position-w.player.feet).sq()>250*250)continue;
        float phase=p.num("walk"),run=sat(p.num("run")),low=sat(p.num("crouch"));
        bool wet=p.yes("swim"),sit=p.yes("seat"),gun=p.yes("armed");
        float stride=sit?0:run*sinf(phase),bob=sit?-.68f:wet?.04f*sinf(w.frame*.21f):.115f*fabsf(stride)-.51f*low;
        int tier=std::clamp(p.integer("armor"),0,4);
        int trim=!tier?Mint:p.integer("guard")<=0?Grey:tier==1?Orange:tier==2?Ivory:tier==3?Sun:Glow;
        float flash=sat(p.num("pain")/30.f);
        if(flash>.72f)trim=p.num("guard")>0?Glow:Hot;
        M base=M::pose(position,Q::axis(up,p.at("look")[1].f()*rad));
        if(sit){
            int seat=y.index(p.str("ride"));
            if(y.live(seat))base=place(seat)*M::pose({0,y.parts[seat].type==B::Rowboat?.94f:.46f,0},{});
        }else if(!p.str("deck").empty()){
            int support=y.index(p.str("deck"));
            if(y.live(support)){
                const auto& deck=y.parts[support];
                base=place(support)*M::pose(deck.q().inverse()*(position-deck.p),
                                           Q::axis(up,(p.at("look")[1].f()-deck.yaw)*rad));
            }
        }
        for(float side:{-1.f,1.f}){
            float step=stride*side,lift=std::max(0.f,cosf(phase)*side)*run;
            frame=base*M::pose({side*.24f,.99f+bob,0},Q::axis(right,sit?1.48f:wet?-.94f+.32f*sinf(.17f*w.frame)*side:step*.83f+low*.7f+lift*.51f));
            box(DarkBlue,{0,-.24f,0},{.408f,.54f,.414f});
            frame=frame*M::pose({0,-.49f,0},Q::axis(right,sit?-1.29f:-.17f-1.23f*lift-low*1.4f));
            box(Blue,{0,-.196f,0},{.37f,.425f,.355f});
            box(trim,{0,-.27f,0},{.38f,.071f,.39f});
            box(Ink,{0,-.366f,-.08f},{.46f,.31f,.65f});
            box(Steel,{0,-.36f,-.31f},{.444f,.17f,.21f});
        }
        M torsoPose=base*M::pose({0,1+bob,0},Q::euler({wet?-48.f:-14*run-low*17+flash*9,10*stride,3*stride+flash*5}));
        frame=torsoPose;
        box(DarkBlue,{0,.42f,0},{1,1,.68f});
        box(trim,{0,.79f,0},{1.04f,.24f,.705f});
        box(White,{0,.63f,0},{1.03f,.064f,.72f});
        box(Ink,{0,.05f,0},{1.05f,.164f,.73f});
        box(Alloy,{0,.05f,-.37f},{.24f,.137f,.04f});
        box(Ink,{0,.49f,.43f},{.8f,.79f,.24f});
        box(Steel,{0,.49f,.51f},{.71f,.71f,.18f});
        for(int j=-1;j<=1;++j)box(j==-1?Glow:Ink,{0,.49f+.14f*j,.61f},{.43f,.074f,.028f});
        for(float side:{-1.f,1.f}){
            cord(Ink,{side*.33f,.91f,-.38f},{0,.54f,-.39f},.036f);
            box(Red,{side*.069f,.5f,-.407f},{.104f,.14f,.072f},{0,0,side*18});
            if(tier)box(trim,{side*.4f,.657f,0},{.18f,.52f,.92f});
        }
        for(int i=0;i<tier;++i)box(trim,{(i-(tier-1)*.5f)*.13f,.32f,-.36f},{.092f,.134f,.041f});
        frame=torsoPose*M::pose({0,1.235f,0},Q::axis(right,(p.at("look")[0].f()*.42f+(wet?36.f:0))*rad),one*.82f);
        box(Skin,{},{.9f,.83f,.81f});
        box(Ink,{0,.373f,.022f},{.99f,.242f,.907f});
        box(Ink,{0,.114f,.339f},{.939f,.493f,.235f});
        box(Ink,{.225f,.258f,-.39f},{.45f,.19f,.134f},{0,0,-12});
        box(Earth,{0,-.267f,-.404f},{.25f,.04f,.044f});
        box(Skin,{0,-.113f,-.427f},{.102f,.119f,.063f});
        for(float sign:{-1.f,1.f}){
            box(Ink,{sign*.2f,-.022f,-.41f},{.09f,.127f,.042f});
            box(White,{sign*.182f,.008f,-.434f},{.031f,.035f,.01f});
            box(trim,{sign*.48f,.025f,0},{.1f,.245f,.25f});
            float jab=(p.yes("left")==bool(sign<0))?sinf(pi*p.num("punch")/12.f):0;
            float reach=wet?w.frame*.105f+(sign>0?pi:0):gun?1.26f:sit?.69f:-stride*sign*.93f+1.62f*jab;
            frame=torsoPose*M::pose({sign*.65f,.78f,0},Q::axis(right,reach));
            box(Orange,{0,-.217f,0},{.31f,.49f,.384f});
            box(Ivory,{0,-.227f,0},{.318f,.065f,.395f});
            frame=frame*M::pose({0,-.427f,0},Q::axis(right,.29f+.44f*run));
            box(Blue,{0,-.176f,0},{.288f,.398f,.33f});
            box(Ink,{0,-.44f,0},{.32f,.321f,.366f});
        }
        if(gun){
            frame=torsoPose*M::pose({.39f,.63f,-.97f},Q::axis(right,p.at("look")[0].f()*rad));
            box(Ink,{},{.32f,.344f,1.17f});
            box(Steel,{0,0,-.65f},{.17f,.168f,.51f});
            box(Orange,{0,0,-.91f},{.2f,.2f,.143f});
        }
        frame=base;
        if(p.integer("grace")){
            float spin=w.frame*.057f;
            for(int layer=0;layer<2;++layer)for(int j=0;j<10;++j){
                float angle=spin*(layer?1:-1)+j*tau/10;
                box(Glow,{sinf(angle)*.89f,.14f+layer*2.63f+.06f*sinf(angle*2),cosf(angle)*.89f},
                    {.29f,.042f,.051f},{0,angle*deg,0});
            }
        }
        box(Glow,{0,3.15f+bob,0},{.19f,.19f,.19f},{0,w.frame*2.f,45});
    }
    frame=savedFrame;
}
