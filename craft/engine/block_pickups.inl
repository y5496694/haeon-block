// Loose loot is deliberately separate from build parts. A stack has one
// transform, no rigid body, no stud graph and no electrical connections.
struct Pickup {
    V p,v;
    int kind=0,count=1,age=0;
    bool resting=false;
    string owner;
    int reserve=0;
};
vector<Pickup> pickups;
static constexpr int stackLimit=100;
#include "block_loot.inl"
void dropItem(V at,int kind,int count=1,const string& owner={}){
    if((kind<0&&kind!=purseKind)||kind>=Count||count<=0)return;
    const int limit=pileLimit(kind);
    // Turn large chest outputs into stacks without creating one body per item.
    for(auto& a:pickups){
        if(a.kind!=kind||!a.owner.empty()||!owner.empty()||a.count>=limit||(a.p-at).sq()>2.75f*2.75f)continue;
        int n=std::min(limit-a.count,count);
        a.count+=n;count-=n;
        if(count==0)return;
    }
    int drawn=0;
    while(count>0){
        int n=std::min(limit,count);
        unsigned h=Voyage::hash(kind+int(pickups.size())*17,voyage.clock);
        float angle=(h%377)*.01667f;
        V side{cosf(angle),0,sinf(angle)};
        V v=side*(.84f+.07f*(h%10))+up*2.9f;
        if(waterAt(at))v.y=-2.4f;
        pickups.push_back({at+side*.085f,v,kind,n,0,false,owner});
        count-=n;
        // Keep extreme creative imports bounded. Refill the last visible
        // stack in batches instead of drawing a million overlapping meshes.
        if(++drawn==100&&count>0){pickups.back().reserve=count;break;}
    }
}
void tickPickups(const World& w){
    if(pickups.empty())return;
    V hero=w.player.feet+up*.92f;
    bool merge=w.frame%24==0;
    // Stacks meeting after a fall (including a fall into the sea) coalesce.
    std::map<std::tuple<int,int,int,int>,size_t> bins;
    for(size_t i=0;i<pickups.size();++i){
        auto& a=pickups[i];
        if(voyage.orbital&&a.p.y<10){
            a.p=Voyage::airlock()+V{0,1.3f,4};a.v={};a.resting=false;
        }
        V offset=hero-a.p;
        if(!extraTurn&&a.age<600)++a.age;
        if(a.age>=ownerDelay&&!a.owner.empty())a.owner.clear();
        if(offset.sq()>96*96)continue;
        if(a.age>24&&driver<0&&(a.owner.empty()||a.owner!=dropOwner(w))&&offset.sq()<2.9f*2.9f){
            bool path=true;
            for(float f=.2f;f<1;f+=.2f)if(voxelSolid(a.p+offset*f)){path=false;break;}
            if(path){
                if(offset.sq()<.53f*.53f){
                    if(a.kind==purseKind){
                        const int n=std::min(Chronicle::coinLimit-tale.coins,a.count);
                        if(n>0){
                            tale.coins+=n;a.count-=n;
                            voyage.notice="블록 코인  +"+std::to_string(n);voyage.toast=75;
                        }
                    }else{
                        int n=std::min(a.count,std::max(0,100000000-stock[a.kind]));
                        if(n>0){refund(a.kind,n);a.count-=n;}
                        if(!a.count&&a.reserve){a.count=std::min(a.reserve,stackLimit);a.reserve-=a.count;}
                    }
                    continue;
                }
                a.p+=offset.unit()*std::min(.34f,offset.len());
                a.v={};a.resting=false;continue;
            }
        }
        if(extraTurn)continue;
        if(!a.resting||merge){
            bool wet=waterAt(a.p-up*.22f);
            a.v.x*=wet?.91f:.964f;a.v.z*=wet?.91f:.964f;
            // Let falling items dip below the surface. Buoyancy and water
            // drag take over gradually and hold the stack above the waterline.
            if(wet)a.v.y=std::min(3.75f,a.v.y*.93f+dt*17);
            else a.v.y=std::max(-21.f,a.v.y-dt*13);
            V next=a.p+a.v*dt;
            if(voxelSolid({next.x,a.p.y,next.z})){next.x=a.p.x;next.z=a.p.z;a.v.x=a.v.z=0;}
            if(a.v.y>0&&voxelSolid(next+up*.2f)){next.y=a.p.y;a.v.y=0;}
            float floor=road(a.p)+.32f;
            // Land on constructed floors and vehicle decks as well as voxels.
            if(a.v.y<=0)for(const auto& b:parts){
                if(!b.alive||fabsf(b.p.x-a.p.x)>8.f||fabsf(b.p.z-a.p.z)>8.f)continue;
                float support=b.p.y+b.spec().h+.32f;
                if(support<=floor||support>std::max(a.p.y+.03f,next.y+.03f))continue;
                V local=b.q().inverse()*(a.p-b.p);
                if(fabsf(local.x)<=b.half().x&&fabsf(local.z)<=b.half().z)floor=support;
            }
            if(next.y<floor){
                next.y=floor;a.v.y=a.v.y<-1.9f?-a.v.y*.21f:0;
                a.v.x*=.65f;a.v.z*=.65f;
            }
            a.p=next;
            a.resting=!wet&&a.v.sq()<.0001f&&next.y<=floor+.001f;
        }
        if(merge&&a.owner.empty()&&!a.reserve&&a.kind!=purseKind&&a.count<stackLimit){
            int x=int(floorf(a.p.x*.5f)),y=int(floorf(a.p.y*.5f)),z=int(floorf(a.p.z*.5f));
            auto key=std::make_tuple(x,y,z,a.kind);
            auto [it,inserted]=bins.try_emplace(key,i);
            if(!inserted){
                auto& other=pickups[it->second];
                int n=std::min(a.count,stackLimit-other.count);
                other.count+=n;a.count-=n;
                if(other.count==stackLimit)it->second=i;
            }
        }
    }
    std::erase_if(pickups,[](const Pickup& a){return a.count<=0;});
}
J saveDrops()const{
    J out=A{};
    for(auto& a:pickups)out.push(J{{"at",a.p.json()},{"velocity",a.v.json()},{"kind",a.kind==purseKind?"@coin":catalog[a.kind].key},{"owner",a.owner},{"reserve",a.reserve},
        {"count",a.count},{"age",a.age}});
    return out;
}
void loadDrops(const J& list){
    pickups.clear();
    for(auto& r:list.items()){
        int kind=r.str("kind")=="@coin"?purseKind:lookupItem(r.str("kind"));
        if(kind>=Count||r.integer("count")<=0)continue;
        pickups.push_back({vec(r.at("at")),vec(r.at("velocity")),kind,
            std::min(pileLimit(kind),r.integer("count")),std::clamp(r.integer("age"),0,600),false,r.str("owner"),
            kind==purseKind?0:std::clamp(r.integer("reserve"),0,100000000)});
    }
}
