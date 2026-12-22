// Session-only input state. Dropping a connection never saves a partial
// command or reserves a shared vehicle for the next login.
struct Takeover {
    string pilot,seat;
    int body=0,held=0;
};
static constexpr int holdToTake=72;
std::map<string,Takeover> attempts;
std::map<std::pair<int,string>,int> protectedHelms;

World* helmTarget(World& w,const Party& party)const{
    auto& y=*w.yard;
    int i=y.aim;
    if(!y.live(i)||y.driver>=0||y.rowing>=0||y.grip>=0||y.carrying(i)||y.wiring||y.source>=0||
       y.bigMap||y.bagOpen||y.quests.open||y.palette||y.tale.scene||y.stun||y.respawnShield||
       y.requestedPlanet>=0||y.painTicks>0)return nullptr;
    const auto& part=y.parts[i];
    if(part.type!=Y::Control&&part.type!=Y::Rowboat)return nullptr;
    auto guard=protectedHelms.find({y.voyage.zone(),part.id});
    if(guard!=protectedHelms.end()&&guard->second>frame)return nullptr;
    World* pilot=nullptr;
    for(auto* other:party){
        auto& p=*other->yard;
        if(other!=&w&&(p.driver==i||p.rowing==i)&&!p.respawnShield&&p.requestedPlanet<0){
            pilot=other;break;
        }
    }
    if(!pilot)return nullptr;
    // A third-person camera can see around cover. Require a second, short
    // unobstructed path from the avatar to the same occupied block.
    V eye=w.player.feet+up*1.5f;
    V d=part.visualPoint(part.center())-eye;
    if(d.sq()>5.1f*5.1f||d.sq()<.001f||y.cover(eye,d.unit(),d.len()).part!=i)return nullptr;
    if(part.type==Y::Control){
        auto group=y.groups();
        bool mobile=false;
        for(int j=0;j<y.size();++j)if(y.live(j)&&Y::vehicleBase(y.parts[j].type)&&group.same(i,j)){
            mobile=true;break;
        }
        if(!mobile)return nullptr; // stationary workshops and turret panels
    }
    return pilot;
}
void readTakeover(World& w,const Party& party,Input& order){
    auto& y=*w.yard;
    bool pressed=order.use||std::find(order.buttons.begin(),order.buttons.end(),"E")!=order.buttons.end();
    auto it=attempts.find(w.local);
    if(!pressed&&(!order.eHeld||it==attempts.end())){
        if(it!=attempts.end())attempts.erase(it);
        return;
    }
    if(party.size()<2||y.driver>=0||y.rowing>=0||y.switchHeld){
        attempts.erase(w.local);return;
    }
    y.target(w);
    auto* pilot=helmTarget(w,party);
    if(!pilot){
        attempts.erase(w.local);return;
    }
    // A tap on the occupied control never toggles the other driver's engine.
    order.use=false;std::erase(order.buttons,string("E"));
    if(!order.eHeld){
        attempts.erase(w.local);
        Y::note(w,"운전 중입니다 · 동승하려면 빈 의자를 선택하세요","deny");
        return;
    }
    string seat=y.name(y.aim);
    if(it!=attempts.end()&&(it->second.seat!=seat||it->second.pilot!=pilot->local||
                           it->second.body!=y.voyage.zone())){
        attempts.erase(it);return;
    }
    if(it==attempts.end())it=attempts.emplace(w.local,Takeover{pilot->local,seat,y.voyage.zone(),0}).first;
    if(++it->second.held==12)Y::note(*pilot,"누군가 운전석을 빼앗으려 합니다","deny");
}
void resolveTakeover(World& w,const Party& party){
    auto it=attempts.find(w.local);
    if(it==attempts.end()||it->second.held<holdToTake)return;
    auto command=it->second;
    attempts.erase(it);
    auto& y=*w.yard;
    y.target(w);
    auto* other=helmTarget(w,party);
    if(!other||other->local!=command.pilot||command.seat!=y.name(y.aim)||
       command.body!=y.voyage.zone())return;
    int helm=y.aim,guest=-1;
    auto& old=*other->yard;
    bool paddle=y.parts[helm].type==Y::Rowboat;
    V origin=w.player.feet,motion=w.player.velocity,where=y.parts[helm].p;
    if(!paddle){
        auto group=y.groups();
        float best=9*9;
        for(int i=0;i<y.size();++i){
            if(!y.live(i)||y.parts[i].type!=Y::Chair||!group.same(helm,i))continue;
            float distance=(y.parts[i].p-where).sq();
            if(distance>=best)continue;
            bool free=true;
            for(auto* p:party)if(p->yard->driver==i){free=false;break;}
            if(free){guest=i;best=distance;}
        }
        y.seat(w,helm,true);
    }else{
        y.boardFromWater(w,helm);
        w.player.feet=where+up*.94f;
    }
    w.player.velocity=y.parts[helm].v;w.player.grounded=false;
    y.useFrames=0;y.switchHeld=true;
    old.driver=guest;old.rowing=old.mountIndex=old.standingBlock=old.standingSeat=-1;
    old.useFrames=0;old.switchHeld=true;old.knock=old.inheritedMotion={};
    old.meterId.clear();old.pinned=false;old.driveOrder={};
    // Prefer a real empty chair. On a single-seater the previous driver
    // takes the attacker's validated position, even on a moving platform.
    other->player.feet=guest<0?origin:y.parts[guest].p+up*.46f;
    other->player.velocity=guest<0?motion:y.parts[guest].v;
    other->player.grounded=false;
    protectedHelms[{command.body,command.seat}]=frame+180;
    y.crimeAt(w,where,100);
    Y::note(w,"운전석 강탈 · 현상금 "+std::to_string(y.tale.bounty),"deny");
    Y::note(*other,guest<0?"운전석을 빼앗겼습니다":"운전석을 빼앗겨 동승석으로 이동했습니다","deny");
}
void takeoverInfo(World& w,const Party& party)const{
    auto& s=w.state;
    s["takeProgress"]=0;s["takeWarning"]=0;
    if(party.size()<2)return;
    if(auto* pilot=helmTarget(w,party)){
        int pct=0;
        auto it=attempts.find(w.local);
        if(it!=attempts.end()&&it->second.pilot==pilot->local)
            pct=it->second.held*100/holdToTake;
        s["canHijack"]=true;s["talkAvailable"]=true;s["takeProgress"]=pct;
        s["worldAction"]="";
        s["townAction"]=pct?"E   강탈 중  "+std::to_string(pct)+"%  ·  길게 누르기":"E   길게 눌러 운전석 강탈  ·  범죄";
    }else if(w.yard->driver>=0||w.yard->rowing>=0){
        int pct=0;
        for(const auto& [id,a]:attempts)if(a.pilot==w.local)pct=std::max(pct,a.held*100/holdToTake);
        if(pct){
            s["takeWarning"]=pct;
            s["townAction"]="운전석 강탈 시도  "+std::to_string(pct)+"%  ·  거리 벌리기";
        }
    }
}
