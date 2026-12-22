    const auto& v=y.voyage;
    if(y.inScene()&&v.panel<13)return;
    using S=B::Voyage;
    float t=v.t();
    auto cam=y.view(w);
    static constexpr int palette[]={Ink,Turf,Earth,Stone,Dune,Bark,Pine,White,Steel,DarkBlue,Amber,Glass,Orange,Ink,Orange,Alloy,Sun,Glow,Leaf,Ink,Earth};
    // Reject whole off-screen chunks before producing their transforms. Retain
    // near chunks that can cast a shadow or contain the camera.
    float vertical=tanf(cam.fov*rad*.5f);
    float horizontal=vertical*aspect;
    auto outside=[&](V delta){
        if(full||B::flat(delta).sq()<110.f*110.f)return false;
        float nearest=std::max(0.f,fabsf(dot(cam.horizontal,delta))-23.f);
        float forward=dot(cam.forward,delta)+23.f+fabsf(cam.forward.y)*78.f;
        return nearest>forward*horizontal;
    };
    // Horizon columns are visual only. Full simulation chunks take over
    // at exactly the same coordinates as the player crosses a chunk edge.
    if(cam.eye.y>-8)for(const auto& [key,tiles]:v.horizonTiles){
        V offset=V{key.first*32.f+16,0,key.second*32.f+16}-cam.eye;
        float r2=B::flat(offset).sq();
        if(r2>(S::horizon+16)*(S::horizon+16)||outside(offset))continue;
        for(auto& t:tiles){
            int mat=t.type==S::Air?Lagoon:t.type==S::Pavement?PavingA:palette[t.type];
            if(t.type==S::Grass)mat=int(SwatchCount)+terrainArt::Meadow;
            prim(4,mat,t.p,t.size);
        }
    }
    // Voxel rows are already merged by chunk. Cull the far side before
    // submitting instances (including the renderer's shadow-only pass).
    for(const auto& [key,chunk]:v.chunks){
        constexpr float span=S::side*S::unit;
        V delta=V{(key.first+.5f)*span,6,(key.second+.5f)*span}-cam.eye;
        if(outside(delta)||(B::flat(delta).sq()>48*48 && dot(cam.forward,B::flat(delta))<-42))continue;
        float range2=delta.x*delta.x+delta.z*delta.z;
        for(auto& tile:chunk.tiles){
            V p=tile.p,d=tile.size;
            if(p.y+d.y*.5f<-2.f&&range2>(cam.eye.y<-4?62*62:42*42))continue;
            if(cam.eye.y>=4.f&&range2>36*36&&p.y+d.y*.5f<-.01f&&tile.type!=S::Pavement)continue;
            if(p.y<-4.f&&fabsf(p.y-cam.eye.y)>34+d.y*.5f)continue;
            if(!full&&(p.y>65||cam.eye.y>65)){
                V offset=p-cam.eye;
                if(offset.sq()>34*34){
                    float reach=(d.x+d.y+d.z)*.5f;
                    float depth=dot(offset,cam.forward)+reach;
                    if(fabsf(dot(offset,cam.vertical))>depth*vertical+reach||
                       fabsf(dot(offset,cam.horizontal))>depth*horizontal+reach)continue;
                }
            }
            int mat=palette[tile.type];
            if(tile.type==S::Marker)mat=v.planet==3?Glow:v.planet==2?Plum:v.planet==1?Sun:Orange;
            if(tile.type==S::Metal&&v.planet==3)mat=Alloy;

            bool close=(p-cam.eye).sq()<38*38;
            if((tile.type>=S::Grass&&tile.type<=S::Ice)||(tile.type>=S::CoalRock&&tile.type<=S::UraniumRock)){
                terrainBox(tile.type,p,d);
            }else if(tile.type==S::Tilled){
                terrainBox(S::Soil,p,d);
                if(close)for(float i=0;i<d.x;i+=2.f){
                    float span=std::min(2.f,d.x-i);
                    V q=p+V{span*.5f-d.x*.5f+i,d.y*.5f,0};
                    auto c=S::gridAt(q-up*.1f);
                    bool wet=y.irrigated(c);
                    int furrows=span>1?5:2;
                    for(int j=0;j<furrows;++j){
                        float x=span*((j+.5f)/furrows-.5f);
                        prim(4,wet?Bark:Dune,q+right*x,{.23f,.085f,d.z-.08f});
                    }
                }
            }else if(tile.type==S::Lamp&&p.y<-1&&close&&v.active){
                // Inlaid amber guide strips mark the shaft and the ramps.
                prim(4,Steel,p,d);
                V top=p+up*(d.y*.5f+.015f);
                prim(4,Ink,top,{d.x*.89f,.036f,d.z*.88f});
                for(float z:{-.23f,.23f})
                    prim(4,Amber,top+up*.026f+V{0,0,d.z*z},{d.x*.77f,.046f,d.z*.15f});
            }else if(tile.type==S::Oil){
                prim(4,Rubber,p,d);
                if(close)for(int j=0;j<int(d.x*.5f);++j){
                    float pulse=sinf(t*1.6f+j+p.z);
                    V film=p+V{1+2*j-d.x*.5f,d.y*.5f,.56f*pulse};
                    prim(4,Ink,film,{1.24f+.16f*pulse,.024f,.62f});
                    prim(4,j%3?DarkBlue:Plum,film+V{.13f,.02f,.17f},{.42f+.27f*pulse,.014f,.064f});
                }
            }else if(tile.type==S::Pavement&&p.y<0){
                int row=S::cell(p.z);
                if(close){
                    for(int i=0;i<int(d.x/2+.5f);++i){
                        float x=p.x-d.x*.5f+i*2+1;
                        int tone=((S::cell(x)+row)&1)?PavingA:PavingB;
                        prim(4,tone,{x,p.y,p.z},{1.986f,d.y,1.986f});
                    }
                    prim(4,Ink,p-up*.05f,d);
                }else prim(4,PavingA,p,d);
            }else prim(4,mat,p,d);
        }
    }
    if(!v.active||v.orbital)return;
    if(cam.eye.y>=-26)for(const auto& [k,chunk]:v.chunks){
        V center{k.first*32.f+16.f,0,k.second*32.f+16.f};
        if(outside(center-cam.eye))continue;
        for(const auto& surface:chunk.waterTiles)
            prim(4,surface.type==S::Sand?Shallows:Lagoon,surface.p,surface.size);
        if((center-cam.eye).sq()>92.f*92.f)continue;
        for(auto& rim:chunk.foamTiles){
            float close=1-smooth(((rim.p-cam.eye).len()-36.f)/32.f);
            if(close<=.025f)continue;
            V normal=(rim.type<2?-front:right)*(rim.type%2?1.f:-1.f);
            float phase=dot(rim.p,V{.49f,0,.73f})+t*1.8f;
            float spread=(.116f+.056f*sinf(phase)+.024f*sinf(.81f*phase+t))*close;
            V dim=rim.size;
            if(rim.type<2)dim.z=spread;else dim.x=spread;
            prim(4,Foam,rim.p+normal*(.50f-.5f*spread),dim);
            if(close>.8f&&sinf(phase)>.42f){
                dim.x*=.62f;dim.z*=.62f;
                prim(4,White,rim.p+normal*(.34f-spread),dim);
            }
        }
    }
    if(w.immersed(cam.eye)){
        if(cam.eye.y<-9){
            // Only nearby vent columns need animated mineral plumes.
            for(auto& [key,chunk]:v.chunks){
                if(chunk.vents.empty()||B::flat(V{key.first*32.f+16,0,key.second*32.f+16}-cam.eye).sq()>46*46)continue;
                for(auto c:chunk.vents){
                    V origin=c.center()+up;
                    float d=(origin-cam.eye).len();
                    if(d>23||v.block(c)!=S::IronRock||!v.seaAt(origin+up*.1f))continue;
                    float seed=S::hash(c.x,c.z)%701*.021f;
                    float strength=1-smooth((d-15)/8);
                    for(int j=0;j<6;++j){
                        float a=seed+j*pi/3;
                        V ray={cosf(a),0,sinf(a)};
                        prim(4,j%2?Ink:Steel,origin+ray*.42f+up*.14f,{.30f,.36f,.33f},Q::axis(up,-a));
                        prim(4,Amber,origin+ray*.19f+up*.034f,{.15f,.043f,.16f});
                    }
                    for(int j=0;j<18;++j){
                        float phase=fmodf(seed+t*.24f+j/18.f,1.f);
                        float a=seed+j*2.4f+t+phase*4;
                        float r=.10f+phase*.68f;
                        V p=origin+V{r*cosf(a)+.65f*phase*phase,phase*6,r*sinf(a)};
                        if(!y.waterAt(p))continue;
                        float size=strength*(.08f+phase*.27f)*(1-smooth((phase-.55f)/.45f));
                        if(size>.01f)prim(4,j%5?Ink:phase<.28f?Amber:Glow,p,one*size,Q::axis(up,a));
                    }
                }
            }
        }
        // Small air pockets rise through water only, clipped at the waterline.
        for(int i=-2;i<=2;++i)for(int j=-2;j<=2;++j){
            int x=int(floorf(cam.eye.x/2))+i,z=int(floorf(cam.eye.z/2))+j;
            float seed=S::hash(x,z)%997*.037f;
            for(int a=0;a<2;++a){
                float loop=t*(.65f+.25f*sinf(seed))+seed+3.5f*a;
                float depth=loop+7.f*floorf((cam.eye.y+3.5f-loop)/7.f);
                V p{x*2.f+cosf(seed)+.16f*sinf(t*2+seed),depth,z*2.f+sinf(seed)};
                if(!y.waterAt(p)||(p-cam.eye).sq()<.48f)continue;
                float scale=(.042f+.023f*sinf(seed+t))*(1-smooth(fabsf(depth-cam.eye.y)/3.5f));
                if(scale>.005f)prim(4,depth<-22&&a?Glow:a?Foam:White,p,one*scale,Q::axis(up,loop));
            }
        }
    }
    for(auto& [c,water]:y.flow){
        V q=c.center();float drop=water.falling?.05f:water.spread*.22f;
        S::cuts(c,water.bits,[&](S::Cut piece){
            float bottom=piece.center.y-piece.half.y;
            float top=std::min(piece.center.y+piece.half.y,q.y+1-drop);
            if(top<=bottom)return;
            V center=piece.center;center.y=(bottom+top)*.5f;
            prim(4,Lagoon,center,{piece.half.x*2,top-bottom,piece.half.z*2});
        });
        if(water.bits!=255)continue;
        if(water.falling){
            for(float dx:{-.65f,.37f})prim(4,Foam,q+V{dx,.64f*sinf(t*7+dx),1.f},{.083f,.48f,.04f});
        }else prim(4,Foam,q+V{.39f*sinf(t*3+q.x),1.02f-drop,.37f},{.66f,.024f,.056f});
    }
    for(auto& [c,plant]:y.fields){
        float dist2=(c.center()-cam.eye).sq();
        if(dist2>65*65||v.block(c)!=S::Tilled)continue;
        bool close=dist2<23*23,ripe=plant.ready(),wheat=plant.seed==B::Seed;
        float g=plant.age/float(B::ripeAge);
        int mask=v.maskAt(c);
        // Resolve the surface per stem so crops on a half-block terrace
        // neither float above the low step nor sink into the high one.
        for(int i=0;i<4;++i){
            float h=B::fieldHeight(c,mask,i);
            if(h<=c.y*S::unit)continue;
            V q{c.x*2.f+.5f+(i&1),h+.03f,c.z*2.f+.5f+(i>>1)};
            float breeze=close?.053f*sinf(t*2.15f+q.x*1.5f+q.z*2.3f):0.f;
            if(wheat){
                int stems=close&&g>.36f?2:1;
                for(int j=0;j<stems;++j){
                    V foot=q+right*(stems==1?0.f:j?.15f:-.15f);
                    float stalk=.16f+g*(1.16f-.09f*((i+j)%3));
                    Q tilt=Q::axis(front,breeze+(j?.07f:-.07f));
                    V axis=tilt*up;
                    prim(4,ripe?Sun:Leaf,foot+axis*(stalk*.5f),{.09f,stalk,.09f},tilt);
                    if(close){
                        float sign=(i+j)%2?1.f:-1.f;
                        Q bend=Q::axis(front,sign*.92f+breeze);
                        float leaf=.17f+.24f*g;
                        prim(4,ripe?Amber:Turf,foot+axis*(stalk*.37f)+(bend*up)*(leaf*.5f),{.085f,leaf,.165f},bend);
                    }
                    if(g>.43f){
                        V tip=foot+axis*stalk;
                        prim(4,ripe?Amber:Turf,tip,{.19f,.39f*g,.19f},tilt);
                        if(close&&ripe)prim(4,Sun,tip+axis*.19f,{.13f,.16f,.15f},tilt);
                    }
                }
            }else{
                bool potato=plant.seed==B::Potato;
                float size=ripe?.43f:.31f*g;
                if(g>.35f)prim(4,potato?Dune:Orange,q+up*(size*.16f),{size,.77f*size,size});
                if(close&&ripe&&potato)prim(4,Earth,q+V{.08f,.24f,-.04f},{.08f,.045f,.07f});
                for(float sign:{-1.f,1.f}){
                    float length=.21f+g*(potato?.42f:.65f);
                    Q tilt=Q::axis(i%2?right:front,(potato?.85f:.42f)*sign+breeze);
                    prim(4,sign<0?Leaf:Turf,q+up*(size*.39f)+(tilt*up)*(length*.5f),
                         {potato?.3f:.115f,length,potato?.26f:.14f},tilt);
                }
                if(close&&!potato)prim(4,Leaf,q+up*(.09f+.53f*g),{.14f,.18f+.86f*g,.14f});
            }
        }
    }
    if(!w.immersed(cam.eye))for(int i=-6;i<=6;++i)for(int j=-6;j<=6;++j){
        int x=int(floorf(v.pos.x/5))+i,z=int(floorf(v.pos.z/5))+j;
        float phase=S::hash(x,z)%271*.1f;
        V p{x*5.f+cosf(phase),.016f,z*5.f+1.6f*sinf(phase+t*.37f)};
        if(v.seaAt(p-up*.1f))prim(4,Foam,p,{.51f+.37f*sinf(t+phase),.017f,.046f});
    }
    // Isolated tufts and flowers above grass. Avoid burying them in a dug pit.
    for(int i=-12;i<=12;++i)for(int j=-12;j<=12;++j){
        int x=S::cell(v.pos.x)+i,z=S::cell(v.pos.z)+j;
        auto h=S::hash(x,z);
        if(h%6 || (abs(x)<2&&abs(z)<4))continue;
        int level=S::altitude(x,z);
        if(v.block({x,level-1,z})!=S::Grass||v.block({x,level,z}))continue;
        V p=S::Cell{x,level,z}.center()-up;
        p.y=y.terrainHeight(p+up*2);
        prim(4,Pine,p+up*.16f,{.09f,.32f,.09f});
        if(h%5==0)prim(4,h%7<4?Sun:White,p+up*.38f,{.3f,.22f,.3f});
        else for(float a:{-1.f,1.f})prim(4,GrassTop,p+V{a*.115f,.12f,0},{.085f,.32f,.11f},Q::axis(front,a*.52f));
    }
    for(int i=0;i<35;++i){
        float dx=cosf(i*35.6f),dz=sinf(i*35.6f);
        V p=V{dx*100,38+float(i%4)*5,dz*100};
        prim(4,White,p,{14.f+float(i%6),2,7});
        prim(4,White,p+V{1,1.7f,0},{7,3,5});
    }
    if(!v.playing()&&t<4.1f){
        V gate{-22,39,-14};
        float radius=13*S::smooth(t*1.15f)*S::smooth((4.1f-t)*.62f);
        frame=M::pose(gate,Q::euler({-25,20,0}));
        prim(1,Ink,{}, {radius*1.64f,.75f,radius*1.64f});
        for(int j=0;j<6;++j)hoop(j%3==1?Blue:j%3?Plum:Glow,up*(j*.12f),radius*(1.22f+j*.13f));
        for(int j=0;j<260;++j){
            float k=(j%53)/53.f, a=j*2.4f+t*(2+k)+k*8;
            float r=radius*(.18f+k*1.03f);
            prim(4,j%7==0?Bright:j%2?Glow:Plum,{r*sinf(a),.95f+sinf(j*.4f+t)*.35f,r*cosf(a)},
                {.35f+r*.13f,.2f,.26f},Q::axis(up,a+.15f));
        }
        frame=M{};
    }
    if(v.planet)return;
    V wreck=v.ship();
    if(t>1||v.playing()){
        float a=v.playing()?4.5f:std::clamp(t-1.f,0.f,4.5f);
        float roll=std::min(a,2.5f)*98+std::max(0.f,a-2.5f)*219;
        Q shipPose=Q::euler({-17+12*sinf(a*4),-105+16*sinf(a*3),roll});
        frame=M::pose(wreck,shipPose);
        box(Ivory,{0,0,0},{3.2f,2.55f,7});
        box(Steel,{0,-.83f,-.35f},{3.31f,1,6.3f});
        box(Orange,{0,.25f,2.1f},{3.36f,2.36f,.72f});
        box(White,{0,.16f,-3.72f},{2.98f,1.97f,2},{-12,0,0});
        box(Glass,{0,.9f,-2.53f},{2.77f,1.41f,2.73f},{-19,0,0});
        box(Glow,{0,.51f,-3.99f},{2.04f,.11f,.09f});
        box(Orange,{0,2,2.56f},{.34f,2.3f,1.8f},{-23,0,0});
        for(float sign:{-1.f,1.f}){
            // The wreck's outboard engines and wings extend beyond the solid
            // cabin. Cut away only the near assembly if it covers the pilot
            // or the sight line, without moving the camera or the build ray.
            if(v.playing()&&!y.inScene()&&y.driver<0&&(cam.eye-wreck).sq()<18.f*18.f){
                Q inv=shipPose.inverse();
                V origin=inv*(cam.eye-wreck);
                auto blocked=[&](V ray){
                    V d=inv*ray;
                    if(B::rayBox(origin-V{sign*2.14f,.22f,2.18f},d,{.9f,.94f,2.52f},1)<1)return true;
                    auto wing=Q::euler({0,sign*23,0});
                    return B::rayBox(wing*(origin-V{sign*3.1f,-.32f,1}),wing*d,{2.36f,.42f,1.65f},1)<1;
                };
                V body=w.player.feet+up*1.48f-cam.eye;
                if(blocked(body)||blocked(body+up*.66f)||
                   blocked(cam.forward*std::max(.3f,dot(cam.forward,body))))continue;
            }
            box(White,{sign*3.1f,-.32f,1},{4.35f,.35f,2.83f},{0,-sign*23,0});
            box(Orange,{sign*4.98f,0,1.8f},{.29f,.81f,2.68f});
            box(Steel,{sign*2.14f,.22f,1.85f},{1.38f,1.41f,4.3f});
            box(Orange,{sign*2.14f,.22f,.01f},{1.46f,1.48f,.28f});
            cyl(Ink,{sign*2.14f,.22f,4.03f},1.27f,.75f,{90,0,0});
            cyl(a<2.5f?Glow:Hot,{sign*2.14f,.22f,4.45f},.96f,.11f,{90,0,0});
            for(int i=0;i<5;++i)box(Ink,{sign*1.63f,.54f,-1.42f+i*.57f},{.08f,.56f,.33f});
        }
        frame=M{};
        if(a>=2.5f){
            for(int i=0;i<49;++i){
                float b=i*57.7f,u=std::min(a-2.5f,1.5f);
                float d=(1.4f+i%10)*u*.64f;
                V p=V{-6,6.22f,-9.f}+V{u*3.8f+cosf(b)*d,std::max(0.f,(10+i%6)*u-10*u*u),sinf(b)*d};
                if(p.x>3.1f&&p.x<7.5f&&p.z>-5.55f)p.x-=4.5f;
                float l=.18f+(i%7)*.1f;
                prim(0,i%3==1?Steel:i%3?White:Orange,p,{l,l*.52f,l*1.85f},Q::euler({u*i*8,i*5.f,u*i*12}));
            }
            for(int i=0;i<32;++i){
                float u=fmodf((v.playing()?t+5.5f:t)*.29f+i*.131f,1.f);
                V p=wreck+V{(v.cover?3.6f:1.8f)+u*3+sinf(i*55.f)*.78f,u*8,-1.5f+cosf(i*11.f)};
                prim(4,u<.22f?(i%2?Amber:Hot):u<.65f?Steel:Grey,p,one*((1-u)*.78f+.2f),Q::axis(front,u*4));
            }
        }
    }
#include "block_landing_draw.inl"
