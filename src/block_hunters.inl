// Each warrant belongs to an explorer, not the active camera. Party IDs
// keep two simultaneous posses separate in the same physical scene.
struct Hunt {
    int delay=-1,serial=0,lost=0,planet=-1;
    bool active=false;
    J save()const{
        return J{{"delay",delay},{"serial",serial},{"lost",lost},{"planet",planet},{"active",active}};
    }
    void load(const J& d){
        delay=std::clamp(d.integer("delay",-1),-1,18000);
        serial=std::clamp(d.integer("serial"),0,100000000);
        lost=std::clamp(d.integer("lost"),0,720);
        planet=d.integer("planet",-1);
        active=d.yes("active")&&planet>=0&&planet<=3;
    }
};
static string hunterName(int role){
    switch(role){
        case Runner:return "현상금 사냥꾼 · 추적자";
        case Sharpshooter:return "현상금 사냥꾼 · 저격수";
        case Shotgunner:return "현상금 사냥꾼 · 산탄총";
        case Triple:return "현상금 사냥꾼 · 점사수";
        default:return "현상금 사냥꾼 · 총잡이";
    }
}
unsigned huntSeed(const World& w)const{
    unsigned seed=Voyage::hash(voyage.clock/60+tale.hunt.serial*11,tale.bounty+voyage.zone()*227);
    for(unsigned char c:w.local)seed=seed*33u+c;
    return seed^Voyage::hash(Voyage::cell(w.player.feet.x),Voyage::cell(w.player.feet.z));
}
int hunterCount(const World& w,float& closest)const{
    int n=0;
    for(const auto& [id,g]:townsfolk){
        if(g.job!=Hunter||g.foe!=w.local||g.hp<=0||!g.alert)continue;
        closest=std::min(closest,(g.feet-w.player.feet).sq());
        ++n;
    }
    return n;
}
void endHunt(World& w,bool won=false){
    // May be called from inside a melee hit. Erase outside the actor loop.
    for(auto& [id,g]:townsfolk)if(g.job==Hunter&&g.foe==w.local){g.hp=0;g.alert=0;}
    auto& hunt=tale.hunt;
    hunt.lost=0;hunt.active=false;hunt.planet=-1;
    hunt.delay=tale.bounty?60*(105+int(huntSeed(w)%61)):-1;
    if(won)note(w,"현상금 사냥꾼을 모두 물리쳤습니다","click");
}
bool hunterGround(V at)const{
    if(!voyage.chunks.contains(Voyage::key(Voyage::cell(at.x),Voyage::cell(at.z))))return false;
    if(waterAt(at+up*.3f)||!voxelSolid(at-up*.16f))return false;
    for(float x:{-.42f,.42f})for(float z:{-.42f,.42f}){
        V edge=at+V{x,0,z};
        if(voxelSolid(edge+up*.18f)||voxelSolid(edge+up*1.48f)||voxelSolid(edge+up*2.78f))return false;
    }
    for(auto& [_,g]:townsfolk)if(g.hp>0&&(g.feet-at).sq()<4.84f)return false;
    if(fight)for(auto* p:fight->actors)if((p->player.feet-at).sq()<8*8)return false;
    return cover(at+up*.16f,up,2.72f).part<0;
}
int beginHunt(World& w){
    auto& hunt=tale.hunt;
    const unsigned seed=huntSeed(w);
    int danger=wantedLevel(tale.bounty);
    int wanted=1+danger/2+int(seed%unsigned(3+danger/2));
    int spawned=0;
    V origin=w.player.feet;
    // Use a fan of approaches rather than stacking several enemies at one
    // position. Reject unloaded terrain, deep water and blocked headroom.
    float heading=((seed>>6)%360)*rad;
    for(int j=0;j<48&&spawned<wanted;++j){
        float angle=heading+2.4f*j;
        float distance=origin.y<0?9+float(j%8):20+float((j*13)%17);
        V at=origin+V{cosf(angle),0,sinf(angle)}*distance;
        at.y=terrainHeight(at+up*3.5f);
        if(fabsf(at.y-origin.y)>4.1f||!hunterGround(at))continue;
        unsigned roll=Voyage::hash(int(seed&65535),spawned+91*danger);
        string id="hunter/"+w.local+"/"+std::to_string(hunt.serial)+"/"+std::to_string(spawned);
        auto& g=ensureCitizen(id,Hunter,at);
        g.dir=spawned%2?-1:1;
        g.role=!spawned?(danger>=3?Triple:Gunner):spawned==1?Runner:
            danger>=3&&spawned==2?Sharpshooter:roll%3==0?Runner:roll%3==1?Shotgunner:Gunner;
        g.rifle=g.role!=Runner;
        g.foe=w.local;g.alert=1800;g.yaw=azimuth(origin-at);
        g.armor.tier=std::clamp((danger+1)/2+int(!spawned&&danger>=2),1,4);
        g.cooldown=74+int(roll%33)+spawned*8;
        ++spawned;
    }
    if(spawned){
        hunt.active=true;hunt.planet=voyage.zone();hunt.lost=0;hunt.delay=0;++hunt.serial;
        note(w,"현상금 사냥꾼 "+std::to_string(spawned)+"명이 추격합니다","deny");
    }
    return spawned;
}
void huntTick(World& w){
    auto& hunt=tale.hunt;
    if(hunt.active){
        if(!tale.bounty||hunt.planet!=voyage.zone()){endHunt(w);return;}
        float closest=1.e12f;
        if(!hunterCount(w,closest)){endHunt(w,true);return;}
        if(closest>88*88||w.state.yes("space")){
            if(++hunt.lost>=720){
                endHunt(w);note(w,"현상금 사냥꾼의 추격을 벗어났습니다","click");
            }
        }else hunt.lost=0;
        return;
    }
    if(!tale.bounty){hunt.delay=-1;return;}
    if(hunt.delay<0)hunt.delay=60*(79-7*wantedLevel(tale.bounty)+int(huntSeed(w)%31));
    if(tale.stars||tale.scene||w.state.yes("space")||respawnShield||stun)return;
    if(hunt.delay>0&&--hunt.delay>0)return;
    if(!beginHunt(w))hunt.delay=900;
}
void huntInfo(const World& w,J& s)const{
    const auto& hunt=tale.hunt;
    float closest=1.e12f;
    int n=voyage.active&&hunt.active?hunterCount(w,closest):0;
    int warning=voyage.active&&tale.bounty&&!tale.stars&&!hunt.active&&hunt.delay>0&&hunt.delay<=480?
        (hunt.delay+59)/60:0;
    s["hunterCount"]=n;s["hunterWarning"]=warning;
    s["hunterDistance"]=n?int(roundf(sqrtf(closest))):-1;
    s["hunterStatus"]=n?"사냥꾼 "+std::to_string(n)+"명  ·  "+
        (hunt.lost?"이탈 "+std::to_string((720-hunt.lost+59)/60)+"초":std::to_string(s.integer("hunterDistance"))+" m"):
        warning?"사냥꾼 접근  ·  "+std::to_string(warning)+"초":"";
}
