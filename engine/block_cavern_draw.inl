    // Mineral clusters are anchored to their supporting terrain cell. Their
    // materials, lights and bonus drops all disappear with the same block.
    if(y.voyage.active&&y.voyage.playing()&&eyePosition.y<1.f){
        using Cave=B::Voyage;
        const auto& world=y.voyage;
        float time=world.clock/60.f;
        for(const auto& [id,person]:y.townsfolk){
            if(person.job!=B::Shopkeeper||person.style!=B::Prospector||person.hp<=0)continue;
            V fire=person.home+V{1.75f,1.23f,1.4f};
            if((fire-eyePosition).sq()<21*21)
                localLight({fire,V{2.92f,1.08f,.29f}*(1+.091f*sinf(time*7)+.05f*sinf(time*19)),up,12,-2});
        }
        for(const auto& [key,ch]:world.chunks){
            V center{key.first*32.f+16,0,key.second*32.f+16};
            if(B::flat(center-eyePosition).sq()>48*48)continue;
            for(auto [c,style]:ch.grotto){
                V p=c.center()+up;
                float d=(p-eyePosition).sq();
                if(d>24*24||!world.caveGrowth(c))continue;
                bool close=d<14*14;
                unsigned seed=Cave::hash(c.z,c.x);
                float phase=(seed%77)*.3f+time;
                frame=M::pose(p,Q::axis(up,(seed%360)*rad));
                float height=1.04f+(seed%10)*.114f;
                V color;
                if(style==2){
                    // The golden cup fungi grow in loose rings about the pillars.
                    for(int j=0;j<(close?3:2);++j){
                        float h=(j==0?1.f:j==1?.58f:.37f)*height;
                        V stem{j==0?0.f:j==1?.65f:-.48f,0,j==2?.65f:.12f*j};
                        box(Dune,stem+up*(h*.5f),{.23f,h,.21f});
                        float w=j?.68f:1.09f;
                        box(Amber,stem+up*h,{w,.17f,w});
                        box(Orange,stem+up*(h+.14f),{w*.84f,.18f,w*.84f});
                        if(close)box(Sun,stem+up*(h+.27f),{w*.54f,.1f,w*.54f});
                    }
                    color={2.27f,1.11f,.19f};
                }else if(style==3){
                    for(float sign:{-1.f,1.f}){
                        float h=height*(sign<0?1.42f:.88f);
                        box(Stone,{sign*.43f,h*.27f,0},{.79f,h*.54f,.78f});
                        box(Alloy,{sign*.43f,h*.64f,0},{.51f,h*.42f,.47f});
                        box(Ivory,{sign*.43f,h*.93f,0},{.26f,h*.27f,.23f});
                    }
                    color={.77f,1.1f,1.42f};
                }else{
                    bool red=style==4;
                    int mineral=red?Orange:Blue;
                    for(int j=-1;j<=1;++j){
                        float h=height*(j?.56f:1.12f);
                        V axis{.32f*j,1,.15f*j};
                        V foot{.42f*j,0,-.16f*j},tilt{9.f*j,0,-17.f*j};
                        box(mineral,foot+axis*(h*.45f),{.36f,h,.35f},tilt);
                        box(red?Amber:Glow,foot+axis*(h*.9f),{.31f,h*.39f,.29f},tilt);
                        if(close)box(red?Sun:Foam,foot+axis*(h*1.14f),{.177f,h*.15f,.17f},tilt);
                    }
                    color=red?V{2.17f,.5f,.14f}:V{.09f,1.21f,2.57f};
                }
                if(close&&style!=3)for(int j=0;j<3;++j){
                    float v=fmodf(.29f*time+.37f*j+.05f*(seed%20),1.f);
                    V q{cosf(phase+j)*.67f,height+v*1.83f,sinf(phase+j)*.63f};
                    box(style==1?Glow:Amber,q,one*(.071f-.056f*v));
                }
                if(d<19*19)localLight({p+up*height,color*(.92f+.08f*sinf(phase)),up,8,-2});
            }
        }
        frame={};
    }
