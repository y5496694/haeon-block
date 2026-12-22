// Furnishings use the part's transform, including while carried or riding a chassis.
if(b.type>=B::HallClock&&b.type<=B::Orrery){
    const bool detail=previewModel||(eyePosition-b.p).sq()<34*34;
    const float time=w.frame/60.f;
    if(b.type==B::HallClock){
        box(Bark,up*1.86f,{1.36f,3.4f,.69f});
        box(Ink,up*1.23f,{1.09f,1.76f,.73f});
        for(float sign:{-1.f,1.f}){
            box(Bark,{sign*.71f,1.23f,0},{.27f,1.9f,.84f});
            if(detail)cyl(Sun,{sign*.68f,1.23f,0},.15f,1.85f);
        }
        for(float yy:{.17f,2.05f,3.52f}){
            box(Bark,up*yy,{1.91f,.26f,.99f});
            box(Sun,up*(yy+.02f),{1.96f,.058f,1});
        }
        box(Earth,up*3.71f,{1.52f,.18f,.76f});
        float t=(y.clockTicks(w)+10800)*tau/2700.f;
        for(float sign:{-1.f,1.f}){
            V face{0,2.79f,sign*.39f};
            cyl(Sun,face,1.43f,.085f,{90,0,0});
            cyl(Ivory,face+V{0,0,sign*.045f},1.25f,.04f,{90,0,0});
            if(!detail)continue;
            auto radial=[&](float angle){return V{sign*sinf(angle),cosf(angle),0};};
            V hand=face+V{0,0,sign*.087f};
            for(int j=0;j<12;j++){
                auto v=radial(j*tau/12);
                cord(Ink,hand+v*(j%3?.51f:.43f),hand+v*.56f,j%3?.035f:.06f);
            }
            cord(Ink,hand,hand+radial(t/12)*.35f,.082f);
            cord(Red,hand,hand+radial(t)*.51f,.048f);
            prim(2,Sun,hand,one*.12f);
            V hinge{0,1.96f,sign*.416f};
            V bob=hinge+radial(pi+.23f*sinf(time*pi))*1.15f;
            cord(Sun,hinge,bob,.058f);
            cyl(Amber,bob,.43f,.1f,{90,0,0});
            cyl(Sun,bob+V{0,0,sign*.06f},.31f,.038f,{90,0,0});
        }
    }else if(b.type==B::WayFlag){
        static constexpr int cloth[]={Mint,Sun,Blue,Plum,Red,Ivory};
        int stripe=cloth[b.motif];
        box(Ink,{-.99f,.13f,0},{.94f,.26f,.88f});
        cyl(Steel,{-1,.35f,0},.55f,.21f);
        cyl(Bark,{-1,2.08f,0},.17f,3.89f);
        prim(2,Sun,{-1,4.02f,0},one*.34f);
        int n=detail?12:4;
        float width=2.38f/n;
        auto wave=[&](float u){return .19f*sinf(7*u-time*3)*u;};
        for(int j=0;j<n;j++){
            float u=(j+.5f)/n,z0=wave(float(j)/n),z1=wave(float(j+1)/n);
            V c{-1+u*2.38f,3.01f-.08f*u,(z0+z1)*.5f};
            Q rot=Q::axis(up,atan2f(z0-z1,width));
            float dx=sqrtf(width*width+(z1-z0)*(z1-z0))+.012f;
            prim(0,stripe,c,{dx,1.44f-std::max(0.f,u-.74f)*1.76f,.064f},rot);
            if(!detail)continue;
            if(j<2||j==10)prim(0,Ink,c,{dx,.94f,.077f},rot);
            if(j>=3&&j<9&&b.motif<5){
                static constexpr int emblem[][6]={{3,4,5,5,4,3},{1,3,5,5,3,1},{3,1,5,5,1,3},{5,1,1,1,1,5},{4,2,1,1,2,4}};
                prim(0,b.motif==1?Ink:White,c,{dx,.18f*emblem[b.motif][j-3],.083f},rot);
            }
        }
    }else if(b.type==B::Aquarium){
        bool deep=b.motif==1,forest=b.motif==2;
        for(float level:{.17f,2.34f}){
            box(Ink,up*level,{4,.31f,2});
            box(deep?Plum:Sun,up*level,{4.01f,.042f,2.01f});
        }
        box(deep?Grey:Dune,up*.37f,{3.85f,.18f,1.87f});
        for(float x:{-1.91f,1.91f})for(float z:{-.9f,.9f})
            box(Steel,{x,1.26f,z},{.14f,1.9f,.14f});
        // A double-sided background keeps the silhouettes readable. Thin
        // reflected streaks suggest clear glass without the preview stipple.
        box(deep?Ink:forest?Glass:DarkBlue,up*1.29f,{3.74f,1.77f,.085f});
        box(deep?DarkBlue:forest?Mint:Lagoon,up*1.99f,{3.74f,.32f,.094f});
        box(deep?Plum:Glow,up*2.18f,{3.52f,.08f,1.7f});
        box(deep?Plum:Foam,up*2.11f,{3.88f,.054f,1.9f});
        if(detail){
            for(int j=0;j<7;j++){
                float x=-1.6f+j*.52f;
                int mat=forest?(j%2?Pine:Leaf):deep?(j%2?Glass:Plum):(j%2?Red:Orange);
                float height=(.29f+j%3*.13f)*(forest?1.75f:1.f);
                box(deep?Steel:Earth,{x,.47f,0},{.39f,j%2?.23f:.12f,.51f},{0,0,j%2?14.f:-11.f});
                for(float side:{-1.f,1.f}){
                    V base{x,.47f,side*.22f},tip=base+V{.10f*sinf(time*1.7f+j),height,0};
                    cord(mat,base,tip,.103f);
                    box(mat,base*.6f+tip*.4f+right*.1f,{.26f,.096f,.1f},{0,0,29});
                    if(deep)prim(2,Glow,tip,one*.107f);
                }
            }
            auto housing=frame;
            for(float side:{-1.f,1.f}){
                frame=housing*M::pose({},Q::axis(up,side>0?0:pi));
                for(int j=0;j<2;j++){
                    float a=time*(.68f+j*.16f)+j*2.8f+side*.64f;
                    V fish{1.23f*sinf(a),1.11f+j*.5f+.072f*sinf(2*a),.57f+.11f*cosf(a)};
                    auto anchor=frame;
                    frame=anchor*M::pose(fish,Q::axis(up,atan2f(.23f*sinf(a),1.23f*cosf(a))));
                    int mat=deep?DarkBlue:forest?(j?Sun:Plum):j?Orange:Sun;
                    box(mat,{},{.59f,.28f,.21f});
                    box(deep?Plum:Ivory,{-.058f,0,0},{.11f,.29f,.22f});
                    box(mat,{-.39f,0,.075f*sinf(a*11)},{.18f,.23f,.11f},{0,0,45});
                    box(Ink,{.181f,.046f,0},{.065f,.068f,.23f});
                    if(deep){
                        cord(Steel,{.13f,.093f,0},{.31f,.25f,0},.04f);
                        prim(2,Glow,{.31f,.25f,0},one*.105f);
                    }
                    frame=anchor;
                }
                for(int j=0;j<3;j++){
                    float u=fmodf(j/3.f+time*.37f,1.f);
                    prim(2,Foam,{1.57f+.1f*sinf(u*9),.53f+1.57f*u,.61f},one*(.044f+.05f*u));
                }
                box(Foam,{-1.55f,1.77f,.95f},{.047f,.62f,.022f},{0,0,-34});
                box(White,{-1.36f,1.72f,.95f},{.029f,.31f,.021f},{0,0,-34});
                box(Foam,{1.55f,.8f,.95f},{.031f,.48f,.022f},{0,0,-34});
            }
            frame=housing;
        }
    }else if(b.type==B::StreetLight){
        bool lit=y.lampLit(b),blue=b.motif==2;
        cyl(Ink,up*.18f,.92f,.36f);
        cyl(Steel,up*.51f,.56f,.47f);
        cyl(Ink,up*2.05f,.25f,2.94f);
        for(float height:{.74f,3.49f})cyl(Sun,up*height,.4f,.135f);
        for(float height:{3.64f,4.55f})box(Ink,up*height,{1,.17f,1});
        box(lit?(blue?Glow:Bright):Glass,up*4.09f,{.77f,.79f,.77f});
        box(DarkBlue,up*4.69f,{.84f,.105f,.84f});
        if(detail)for(float x:{-.38f,.38f})for(float z:{-.38f,.38f})
            box(Steel,{x,4.1f,z},{.087f,.8f,.087f});
        if(lit)localLight({frame*(up*4.09f),blue?V{.66f,2.1f,3.85f}:V{3.9f,2.26f,.87f},up,12,-2});
    }else{
        const V core=up*1.59f;
        cyl(Ink,up*.14f,1.85f,.28f);
        cyl(Sun,up*.26f,1.65f,.085f);
        cyl(DarkBlue,up*.36f,1.4f,.16f);
        cyl(Bright,up*.45f,.69f,.06f);
        cyl(Glass,up*.76f,.21f,.67f);
        for(int j=0;j<3;++j)hoop(Glow,up*(.56f+j*.11f),.33f-j*.044f);
        static constexpr int surface[]={Blue,Orange,Plum,Foam},land[]={Leaf,Sun,Steel,White};
        int tint=surface[b.motif],accent=land[b.motif];
        auto stand=frame;
        frame=stand*M::pose(core,Q::axis(front,.35f)*Q::axis(up,time*.43f));
        box(tint,{},{.98f,.98f,.98f});
        if(detail){
            for(int side=0;side<4;side++){
                frame=frame*M::pose({},Q::axis(up,pi*.5f));
                if(b.motif==1){
                    for(float band:{-.26f,.12f})box(Sun,{0,band,.49f},{1,.135f,.03f});
                }else{
                    float offset=side%2?-.13f:.17f;
                    box(accent,{offset,.16f,.49f},{.39f,.21f,.04f});
                    box(accent,{offset-.083f,-.037f,.49f},{.21f,.19f,.04f});
                    box(accent,{-offset,-.28f,.49f},{.21f,.17f,.04f});
                }
            }
            if(b.motif==0||b.motif==3)for(float sign:{-1.f,1.f})
                box(White,{0,sign*.5f,0},{.63f,.052f,.69f});
        }
        frame=stand;
        hoop(b.motif==1?Amber:Alloy,core,1.78f,{0,0,-20});
        V moon=core+Q::axis(front,.35f)*V{.88f*cosf(time),0,.88f*sinf(time)};
        box(Bright,moon,one*.18f);
    }
    continue;
}
