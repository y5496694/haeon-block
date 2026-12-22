// Stable flight centres keep a flock intact across chunk boundaries and
// save/load. The moving target follows the terrain, not the camera altitude.
float airFloor(V position)const{
    auto cell=Voyage::gridAt(position);
    auto it=voyage.chunks.find(Voyage::key(cell.x,cell.z));
    if(it==voyage.chunks.end())return 0;
    return std::max(0.f,2.f*it->second.seabed[(cell.z&15)*16+(cell.x&15)]);
}
bool flightRoom(const Animal& f,V p)const{
    V h=f.info().extent;
    if(p.y<h.y+.11f||waterAt(p-up*h.y)||voxelSolid(p)||voxelSolid(p-up*h.y)||voxelSolid(p+up*h.y))return false;
    V tip=f.facing()*right*(h.x*.85f);
    return !voxelSolid(p+tip)&&!voxelSolid(p-tip)&&!voxelSolid(p+f.facing()*front*(h.z*.86f));
}
void seedSky(V observer){
    if(observer.y<-4||observer.y>350)return;
    auto seed=[&](int type,V anchor){
        if((anchor-observer).sq()>57*57)return;
        for(const auto& a:wildlife)if(a.species==type&&(a.home-anchor).sq()<.01f)return;
        Animal f;f.species=type;f.hp=f.info().health;f.home=f.p=anchor;
        unsigned h=Voyage::hash(int(anchor.x*2),int(anchor.z*2));
        f.phase=(h%628)*.01f;f.yaw=float((h>>12)%360);
        for(int step=0;step<9&&!flightRoom(f,f.p);++step)f.p.y+=2;
        if(flightRoom(f,f.p))wildlife.push_back(f);
    };
    auto formation=[&](int species,V center,int size){
        seed(species,center);
        for(int i=1;i<size;++i){
            float wing=i==1?-1.f:1.f;
            seed(species,center+V{wing*2.35f,wing*.67f,2.12f});
        }
    };
    auto blossom=[&](V center){
        seed(DriftBloom,center);
        if(night())seed(LunaMoth,center+V{1.68f,.86f,-.81f});
    };
    if(!voyage.planet){
        formation(Swallow,{-8,14,13},3);
        formation(Gull,{-32,8,11},2);
        seed(GoldenEagle,{-6,29,-27});
        blossom({-14,9,17});
    }
    int cx=int(floorf(observer.x/38)),cz=int(floorf(observer.z/38));
    for(int i=cx-2;i<=cx+2;++i)for(int j=cz-2;j<=cz+2;++j){
        unsigned h=Voyage::hash(i+1861+voyage.planet*62,j-705);
        V p{i*38.f+7.f+h%24,0,j*38.f+7.f+(h>>11)%24};
        if(flat(p-observer).sq()>57*57)continue;
        if((h>>23)%3==1)seed(GoldenEagle,{p.x,112.f+float((h>>16)%28),p.z});
        if(!voyage.planet&&p.sq()<36*36)continue;
        float altitude=airFloor(p);
        int kind=altitude<=2?Gull:altitude>20||voyage.planet==2?GoldenEagle:Swallow;
        if(altitude>=2&&(h>>16)%4==0){
            blossom(p+up*(altitude+3.2f+float(h%6)));
        }else{
            p.y=altitude+(kind==GoldenEagle?14.f:kind==Swallow?8.f:6.f)+float((h>>6)%5);
            formation(kind,p,kind==GoldenEagle?1:2);
        }
    }
}
void flockTurn(World& w,Animal& f,const vector<Solid>& obstacles,const vector<V>& bells){
    if(f.fed&&!--f.fed)f.friendId.clear();
    if(f.anger)--f.anger;
    const auto& info=f.info();
    bool flower=f.species==DriftBloom,moth=f.species==LunaMoth,eagle=f.species==GoldenEagle;
    float time=solarClock/60.f;
    float phase=f.home.x*.035f+f.home.z*.021f;
    float rate=flower?.44f:moth?1.43f:eagle?.365f:f.species==Gull?.42f:.68f;
    float theta=phase+time*rate;
    float radius=flower?.85f:moth?2.1f:eagle?15.f:f.species==Gull?10.2f:7.6f;
    V goal=f.home+V{cosf(theta)*radius,(flower?.55f:moth?.7f:1.74f)*sinf(theta*1.4f),sinf(theta)*radius};
    float speed=info.speed;
    bool descending=false;
    V hand;
    if(!flower){
        float nearest=1.e8f;
        World* attraction=nullptr;
        World* threat=nullptr;
        float close=4.8f*4.8f;
        auto sight=[&](World& visitor){
            V d=vitalCenter(visitor)-f.p;
            float dist=d.sq();
            if(dist>34*34)return;
            bool fed=f.fed&&f.friendId==visitor.local;
            bool lured=!f.fed&&!f.anger&&visitor.yard->driver<0&&
                (accepts(f,visitor.yard->item())||(moth&&visitor.yard->item()==Torch));
            float reach=fed?34.f:eagle?29.f:19.f;
            if((fed||lured)&&dist<reach*reach&&dist<nearest&&
                cover(f.p,d.unit(),d.len()).distance>=d.len()-.02f){
                nearest=dist;attraction=&visitor;
            }else if(!f.fed&&dist<close){threat=&visitor;close=dist;}
        };
        if(fight)for(auto* visitor:fight->actors)sight(*visitor);
        else sight(w);
        if(attraction){
            // Leave a free lane between the camera and the bird's beak.
            V outward=flat(f.p-attraction->player.feet).unit();
            if(outward.sq()<.01f)outward=front;
            goal=attraction->player.feet+outward*(f.fed?3.1f:2.67f)+up*((f.fed?3.25f:1.66f)+.15f*sinf(theta*4));
            hand=-outward;
            descending=true;
        }else if(threat&&!moth){
            goal=f.p+flat(f.p-threat->player.feet).unit()*6+up*4.2f;
            speed*=1.55f;
        }else if(!f.anger&&!f.fed){
            float limit=moth?28*28.f:24*24.f;
            for(V bell:bells){
                float gap=(bell-f.home).sq();
                if(gap>=limit)continue;
                limit=gap;
                float r=moth?1.6f:eagle?5.1f:3.35f;
                goal=bell+V{cosf(theta*1.45f)*r,(moth?.22f:1.4f)+.66f*sinf(theta*3),sinf(theta*1.45f)*r};
                descending=true;
            }
        }
    }
    if(!descending){
        float floor=std::max(airFloor(goal),airFloor(f.p+flat(f.v)*.75f));
        goal.y=std::max(goal.y,floor+(flower?1.75f:moth?1.18f:3.6f));
    }
    V wanted=(goal-f.p).unit()*std::min(speed,(goal-f.p).len()*2.2f);
    // Resolve only nearby copies of the same flock. A single orbit is shared,
    // while wing clearance prevents converging on the same offered food.
    if(!flower)for(const auto& peer:wildlife){
        if(&peer==&f||peer.species!=f.species||!peer.hp)continue;
        V gap=f.p-peer.p;
        float limit=info.extent.x*2.4f+.48f;
        if(gap.sq()<limit*limit)wanted+=gap.unit()*(limit-gap.len())*4.f;
    }
    if(!flightRoom(f,f.p+wanted*.38f))wanted=flat(wanted)*.18f+up*std::max(2.6f,speed);
    V v=mix(f.v,wanted,f.hurt?.08f:flower?.035f:.103f);
    if(v.sq()>18*18)v=v.unit()*18;
    V next=f.p+v*dt;
    for(const auto& shape:obstacles){
        float reach=info.extent.y+.075f;
        V d=shape.rotation.inverse()*(next-shape.center);
        if(fabsf(d.x)>shape.half.x+reach||fabsf(d.y)>shape.half.y+reach||fabsf(d.z)>shape.half.z+reach)continue;
        V n=sphereBox(next,reach,shape);
        if(n.sq()>.5f){v-=n*std::min(0.f,dot(n,v));v.y+=2.f;}
    }
    if(flightRoom(f,next))f.p=next;
    else if(flightRoom(f,f.p+up*.14f)){f.p+=up*.14f;v=up*speed;}
    else if(!flightRoom(f,f.p)){
        // A freshly placed block or tree edit can encase an entire bird.
        f.hp=0;f.returnIn=180;f.fed=0;f.friendId.clear();return;
    }else v=-v*.42f;
    f.v=v;
    V facing=hand.sq()>.01f&&v.sq()<1.f?hand:flat(v);
    if(facing.sq()>.02f)f.yaw+=std::clamp(std::remainder(azimuth(facing)-f.yaw,360.f),-6.f,6.f);
    f.yaw=std::remainder(f.yaw,360.f);
    float frequency=flower?.021f:moth?.36f:eagle?.103f:f.species==Gull?.178f:.32f;
    f.phase=std::remainder(f.phase+frequency+.012f*std::max(0.f,v.y),2*pi);
}
