    if(y.voyage.active&&y.voyage.playing()&&eyePosition.y<-3){
        using Sea=B::Voyage;
        float time=w.frame/60.f;
        for(auto [k,deck]:y.voyage.harbors){
            V origin=Sea::harborPoint(k,deck);
            if((eyePosition-origin).sq()>48*48)continue;
            bool online=y.voyage.pressurized(Sea::pump(k,deck));
            int led=online?Glow:Hot;
            V tint=online?V{.8f,2.55f,3.f}:V{3,.45f,.12f};
            frame=M::pose(origin);
            auto lamp=[&](V p){return y.voyage.block(Sea::gridAt(p+origin))==Sea::Lamp;};
            if(lamp({0,13,0})){
                float wave=fmodf(time*.51f,1.f);
                hoop(led,{0,14.25f,0},3.f+wave*2.2f);
                localLight({origin+up*14.5f,tint,up,10,-2});
            }
            if(online){
                cyl(DarkBlue,{0,.02f,0},1.86f,.045f);
                for(int i=0;i<3;++i)hoop(i?Glow:Ivory,{0,.076f,0},1.61f-i*.45f);
                box(Bright,{0,.089f,0},{.35f,.04f,.35f},{0,45.f+time*25.f,0});
                localLight({origin+up*2.4f,{1.5f,2.5f,2.85f},up,11,-2});
            }else{
                for(float side:{-1.f,1.f})for(float axis:{-1.f,1.f})
                    box(Hot,{side*1.15f,.08f,axis*1.16f},{.14f,.1f,.7f},{0,45.f*side*axis,0});
            }
            for(float side:{-1.f,1.f}){
                for(int j=0;j<4;++j){
                    float z=-16.f-j*2;
                    if(!lamp({side*4,-1,z}))continue;
                    box(Steel,{side*4,.015f,z},{1.95f,.04f,1.95f});
                    box(led,{side*3.3f,.056f,z},{.13f,.056f,1.86f});
                    box(Ivory,{side*4.12f,.054f,z},{.15f,.05f,1.5f},{0,42*side,0});
                }
                if(lamp({side*8,3,-22})){
                    localLight({origin+V{side*6,4,-21},tint,up,9,-2});
                    for(int j=0;j<10;++j){
                        float h=fmodf(j*.31f+time*.26f,1.f);
                        box(ClearMint,{side*8+sinf(j+h*9)*.44f,4.16f+h*8,-22+cosf(j+h*7)*.48f},
                            one*(.23f-.12f*h),{j*19.f,45,0});
                    }
                }
            }
            for(int i=0;i<4;++i){
                Q q=Q::axis(up,i*pi*.5f);
                frame=M::pose(origin,q);
                if(!lamp(q*V{0,5,-14}))continue;
                localLight({frame*V{0,3.45f,-13},tint,up,9,-2});
                if(online)box(ClearMint,{0,2,-14.f},{1.98f,3.96f,.034f});
                for(float side:{-1.f,1.f}){
                    box(led,{.946f*side,2,-14},{.099f,4,1.91f});
                    for(float face:{-1.f,1.f}){
                        box(DarkBlue,{side*1.32f,2,-14+face*1.02f},{.58f,4,.08f});
                        for(int j=0;j<5;++j)
                            box(j==int(time*4)%5?Bright:led,{side*1.32f,.56f+.73f*j,-14+face*1.08f},
                                {.36f,.12f,.09f},{0,0,side*24});
                    }
                }
            }
            frame=M::pose(origin);
            for(float dx:{-1.f,1.f})for(float dz:{-1.f,1.f}){
                if(!lamp({dx*6,5,dz*8}))continue;
                localLight({frame*V{dx*6,3.7f,dz*8},{2.9f,2.04f,1.48f},up,10,-2});
                box(Ink,{dx*4.96f,4.86f,dz*8},{.12f,1.22f,3.68f});
                for(int j=-1;j<=1;++j)
                    box(j?Ivory:led,{dx*4.86f,4.9f,dz*8+.86f*j},{.12f,j?.32f:.76f,.68f});
            }
            frame={};
        }
    }
