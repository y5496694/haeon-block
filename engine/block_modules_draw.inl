// Each module has local collision bounds, studs and a preview like a block.
if(b.type>=B::DriveTyre&&b.type<B::Count){
    const auto anchor=frame;
    if(B::tyre(b.type)||b.type==B::RailTruck){
        bool rail=b.type==B::RailTruck,track=b.type==B::TrackUnit;
        box(m,{0,h-.1f,0},{a-.02f,.19f,d-.04f});
        if(track){
            box(Rubber,{0,.41f,0},{.93f,.76f,3.95f});
            for(int j=-4;j<=4;j++)box(Ink,{0,.1f,j*.42f},{.99f,.19f,.23f});
        }
        if(rail)box(Ink,{0,.6f,0},{3.64f,.43f,1.73f});
        for(int j=0;j<(rail?2:track?3:1);j++){
            V hub{rail?(j?1.32f:-1.32f):0,.485f,track?(j-1)*1.31f:0};
            frame=anchor*M::pose(hub,Q::axis(up,b.type==B::SteerTyre?-b.steering*.51f:0)*Q::axis(right,-b.spin));
            cyl(rail?Grey:Rubber,{},track?.8f:.96f,rail?.41f:.86f,{0,0,90});
            for(float sign:{-1.f,1.f}){
                float x=sign*(rail?.219f:.441f);
                cyl(Steel,{x,0,0},.61f,.038f,{0,0,90});
                box(rail?Alloy:b.type==B::SteerTyre?Sun:Orange,{x*1.05f,0,0},{.053f,.49f,.104f});
            }
        }
    }else if(b.type==B::FloatPod||b.type==B::TrimTank){
        box(m,{0,h*.5f,0},{1.97f,h-.03f,1.97f});
        box(Ivory,{0,h*.65f,0},{1.99f,.14f,1.99f});
        for(float x:{-.61f,.61f})box(Steel,{x,h*.5f,0},{.108f,h,1.99f});
        if(b.type==B::TrimTank)box(b.on?Glow:Ink,{0,.53f,.999f},{.88f,.43f,.051f});
    }else if(b.type==B::TailFan||b.type==B::ScrewPod||b.type==B::VectorJet){
        bool tail=b.type==B::TailFan;
        box(m,{0,h*.5f,-.25f},{a*.91f,h*.88f,1.39f});
        box(Steel,{0,h-.06f,0},{a-.02f,.12f,d-.02f});
        frame=anchor*M::pose({0,h*.48f,.69f},Q::axis(up,tail?1.5708f:0));
        cyl(Ink,{},.78f,.20f,{90,0,0});
        frame=frame*M::pose({0,0,.133f},Q::axis({0,0,1},b.spin));
        for(float z:{0.f,90.f})box(Alloy,{},{.65f,.123f,.095f},{0,0,z});
        cyl(b.on?Glow:Sun,{0,0,.046f},.18f,.17f,{90,0,0});
    }else if(b.type==B::Fin||b.type==B::Oar){
        box(m,{0,h-.09f,0},{.97f,.18f,1.96f});
        frame=anchor*M::pose({0,h*.4f,0},Q::axis(up,b.steering*.5f));
        box(b.type==B::Fin?Orange:Bark,{},{.21f,h*.79f,1.67f});
        box(Alloy,{0,0,-.55f},{.27f,h*.78f,.17f});
    }else{
        if(b.type==B::Elevon)frame=anchor*M::pose({},Q::axis(right,b.steering*.36f));
        box(m,{0,h*.5f,0},{a-.01f,h,d-.01f});
        box(Blue,{0,h*.5f,-d*.45f},{a,.36f,.17f});
        for(float x:{-.36f,.36f})box(Sun,{a*x,h*.52f,0},{.13f,h,d});
    }
    frame=anchor;
    if(s.studs)for(int x=0;x<s.w;++x)for(int z=0;z<s.d;++z)
        cyl(m,{x-(a-1)*.5f,h+.04f,z-(d-1)*.5f},.5f,.1f);
    continue;
}
