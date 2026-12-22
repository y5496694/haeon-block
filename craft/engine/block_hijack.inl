// A takeover preserves the route actor's position, angle and part layout.
const Citizen* wheelOwner(int seatId)const{
    if(!live(seatId)||parts[seatId].type!=Control)return nullptr;
    for(const auto& [id,g]:townsfolk)
        if((g.job==Motorist||g.job==Pirate)&&g.hp>0&&g.atWheel&&g.rideKey==parts[seatId].id)return &g;
    return nullptr;
}
const Citizen* takeoverTarget(const World& w)const{
    if(!voyage.active||onShuttle()||w.state.yes("space")||driver>=0||rowing>=0||grip>=0||wiring||source>=0||stun)return nullptr;
    V eye=w.player.feet+up*1.48f;
    V look=Q::euler({w.pitch,w.yaw,0})*front;
    float best=5.8f;
    const Citizen* found=nullptr;
    for(const auto& [key,g]:townsfolk){
        if(g.hp<=0||(!traffic(g)&&!((g.job==Motorist||g.job==Pirate)&&g.atWheel)))continue;
        V d=g.feet+up*(g.atWheel?1.f:cabHalf(g).y)-eye;
        float distance=d.len();
        if(distance>=best||fabsf(d.y)>3.15f||(distance>1.4f&&dot(d.unit(),look)<.42f))continue;
        if(g.atWheel){
            if(seating(aim)&&parts[aim].type==Chair)continue;
            if(index(g.rideKey)<0||terrainRay(eye,d.unit(),distance).type)continue;
        }else if(cover(eye,d.unit(),distance).distance<distance-.25f)continue;
        best=distance;found=&g;
    }
    return found;
}
int assembleTraffic(const Citizen& vehicle){
    vector<Part> plan;
    if(vehicle.job==CivilRail&&!hasTownTrack(vehicle))townTrack(vehicle,plan);
    int rails=int(plan.size());
    fleetParts(vehicle,plan,voyage.clock*dt);
    for(const auto& p:plan){
        if(terrainOverlaps(p))return p.type==Rail?-2:-1;
        V n;
        for(int j=0;j<size();++j)if(live(j)&&overlap(p,parts[j],n)>.002f)return p.type==Rail?-2:-1;
    }
    int first=size(),start=first+rails,helm=-1;
    auto oldLinks=bonds.size(),oldWires=wires.size();
    auto rollback=[&](){parts.resize(first);bonds.resize(oldLinks);wires.resize(oldWires);};
    try{
        for(auto& p:plan){
            if(p.id.empty())p.id=nextId();
            int i=size();parts.push_back(std::move(p));
            if(parts[i].type==Control)helm=i;
            for(int j=start;j<i;++j)link(j,i);
        }
        // The three adjacent plates meet along their sides, where there
        // are no studs. Use the same two screw joints as manual assembly.
        fasten(start,start+1,Bond::Screw);
        fasten(start+1,start+2,Bond::Screw);
        for(int i=start;i<size();++i)if(i!=helm&&parts[i].port())cable(helm,i);
        auto g=groups(),net=groups(true);
        for(int i=start;i<size();++i)if(!g.same(i,helm)){rollback();return -1;}
        if(bus(helm,g,net).gear!=fleetGear(vehicle)){rollback();return -1;}
        return helm;
    }catch(...){rollback();throw;}
}
V roadside(const Part& helm,bool flying)const{
    V away=helm.p+helm.q()*V{1,0,6.5f};
    if(flying)away.y=terrainHeight(away+up*4.f);
    else away.y-=1.5f;
    return away;
}
bool takeTraffic(World& w){
    const auto* found=takeoverTarget(w);
    if(!found)return false;
    auto& v=townsfolk.at(found->id);
    bool police=patrolVehicle(v),again=v.atWheel;
    int helm=again?index(v.rideKey):assembleTraffic(v);
    if(helm<0){note(w,helm==-2?"선로 위에 있는 블록을 치워 주세요":"다른 블록과 겹쳤어요 · 빈 곳에서 다시 탑승하세요","deny");return true;}
    if(again){
        if(carrying(helm)||reservedSeats.contains(helm)){note(w,"현재 탑승할 수 없습니다","deny");return true;}
        v.atWheel=false;
    }
    if(v.job==Pirate){
        if(!live(helm)||parts[helm].type!=Control){v.atWheel=true;return false;}
        try{seat(w,helm,true);}catch(...){v.atWheel=true;throw;}
        switchHeld=true;
        v.end={-2.14f,0,.23f};v.feet=parts[helm].p+parts[helm].q()*v.end;
        // Allow a few seconds to get clear while the deposed captain regains footing.
        v.foe=w.local;v.alert=60;v.cooldown=180;v.push=parts[helm].q()*V{-5,0,0};
        crimeAt(w,v.feet,135);
        note(w,"해적선 강탈  ·  돛으로 항해하거나 시동을 걸 수 있습니다","deny");return true;
    }
    V scene=v.feet;
    seat(w,helm,true);switchHeld=true;
    crimeAt(w,scene,police?200:100,police);
    bool bold=again||v.persona==1;
    string rideName=again?"차량":citizenName(v);
    V drop=roadside(parts[helm],helicopter(v)||v.job==CivilSub);
    if(!again){
        v.hp=0;v.respawn=5400;v.alert=v.windup=v.hurt=v.anger=v.muzzle=0;
        v.push={};v.foe.clear();
    }
    string key="owner/"+name(helm);
    auto& owner=again?v:ensureCitizen(key,police?Responder:Motorist,drop);
    owner.feet=owner.home=drop;owner.foe=w.local;
    owner.persona=bold?1:2;owner.alert=1200;owner.cooldown=22;
    owner.claim=0;owner.rideKey=name(helm);
    if(police){
        owner.rifle=true;owner.role=Gunner;assignOfficer(owner,w,tale.stars);
    }
    note(w,rideName+(police?" 강탈 · 즉시 수배":bold?" 강탈 · 차주가 쫓아옵니다":" 강탈 · 차주가 도망갑니다"),"deny");
    return true;
}
bool ownerTick(World& w,Citizen& g){
    int helm=index(g.rideKey);
    if(!live(helm)||parts[helm].type!=Control){g.atWheel=false;return false;}
    auto& seatPart=parts[helm];
    if(g.atWheel){
        g.feet=seatPart.p+up*.45f;g.yaw=seatPart.yaw;g.phase=0;g.push={};
        if(g.claim>0)--g.claim;
        if(!g.alert)return true;
        // An attacked driver leaves the seat to defend their vehicle.
        g.atWheel=false;g.feet=roadside(seatPart,false);g.claim=0;
    }
    if(!g.alert)return false;
    auto* thief=fight?fight->owner(g.foe):&w;
    if(g.persona!=1&&!g.provoked){
        V away=thief?flat(g.feet-thief->player.feet).unit():front;
        if(g.alert>720&&flat(g.feet-g.home).sq()<35*35){
            if(!walkCitizen(g,g.feet+away*5,6.7f))walkCitizen(g,g.feet+cross(up,away)*4,5.2f);
        }else g.phase=0;
        return true;
    }
    if(!thief||carrying(helm)||seatPart.v.sq()>2.6f*2.6f||fabsf(g.feet.y-seatPart.p.y)>3.5f||
       (thief->yard->driver!=helm&&reservedSeats.contains(helm))||(driver==helm&&thief!=&w)){
        g.claim=0;return false;
    }
    V delta=seatPart.p-g.feet;
    if(flat(delta).sq()>4.9f*4.9f){
        g.claim=0;
        if(flat(delta).sq()<45*45&&walkCitizen(g,seatPart.p,7.45f))return true;
        return false;
    }
    g.phase=0;g.yaw=azimuth(delta);
    if(++g.claim==22&&thief->yard->driver==helm)note(*thief,"차주가 문을 엽니다 · 가속해서 벗어나세요","deny");
    if(g.claim<115)return true;
    if(thief->yard->driver==helm){
        auto& y=*thief->yard;
        y.driver=y.standingSeat=y.standingBlock=y.mountIndex=-1;
        y.useFrames=0;y.switchHeld=true;
        thief->player.feet=g.feet;thief->player.velocity={};
        note(*thief,"차주가 차량을 되찾았습니다","deny");
    }
    g.atWheel=true;g.alert=g.anger=g.provoked=0;g.claim=150;
    g.foe.clear();g.feet=seatPart.p+up*.45f;g.yaw=seatPart.yaw;
    return true;
}
float ownerThrottle(int helm,V axle,V heading)const{
    const auto* g=wheelOwner(helm);
    if(!g||!g->claim)return 0;
    V edge=axle+heading*5.f;
    if(!voxelSolid(edge-up*.16f)||voxelSolid(edge+up*.6f))return 0;
    return .37f;
}
