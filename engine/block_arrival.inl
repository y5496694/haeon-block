// Spawn points are bookmarks, not permanent claims on a volume. A player
// may return after somebody built a wall, parked, or mined the floor away.
bool inTerrain(const Character& h)const{
    auto blocked=[&](V center,V half){
        // Closest point of the capsule axis to a cut voxel, including the
        // rounded head and soles. Exact contact with a floor is allowed.
        V local=h.feet-center;
        local.y=std::clamp(0.f,local.y+h.radius,local.y+h.height-h.radius);
        float radius=h.radius-.003f;
        return (local-clamp(local,-half,half)).sq()<radius*radius;
    };
    if(voyage.active&&!voyage.zone()&&blocked({5,8.125f,-8},{4.1f,2.15f,1.85f}))return true;
    V radius{h.radius,0,h.radius};
    auto a=Voyage::gridAt(h.feet-radius),b=Voyage::gridAt(h.feet+radius+up*h.height);
    for(int x=a.x;x<=b.x;++x)for(int z=a.z;z<=b.z;++z)for(int y=a.y;y<=b.y;++y){
        Voyage::Cell c{x,y,z};
        if(y<Voyage::base)return true;
        if(!voyage.block(c))continue;
        bool overlap=false;
        Voyage::cuts(c,voyage.maskAt(c),[&](Voyage::Cut cut){overlap|=blocked(cut.center,cut.half);});
        if(overlap)return true;
    }
    return false;
}
bool clearArrival(const Character& h)const{
    if(fabsf(h.feet.x)>extent||fabsf(h.feet.z)>extent||insideFort(h)||inTerrain(h))return false;
    for(int i=0;i<size();++i){
        if(!live(i)||carrying(i))continue;
        if(playerInside(parts[i],h))return false;
    }
    return true;
}
bool occupiedByPeer(const Part& block,const World& w)const{
    if(fight)for(auto* other:fight->actors)
        if(other!=&w&&playerInside(block,other->player))return true;
    return false;
}
// Called against the physical surface, which in multiplayer can be owned
// by a different World from the traveller. Never move an occupied seat.
void protectArrival(World& w,bool spawn,const vector<World*>* party=nullptr){
    auto& rider=*w.yard;
    auto& h=w.player;
    if(!voyage.active||rider.driver>=0||rider.rowing>=0||rider.onShuttle())return;
    if(!party&&fight)party=&fight->actors;
    V origin=h.feet;
    auto k=Voyage::key(Voyage::cell(origin.x),Voyage::cell(origin.z));
    if(voyage.hosted){
        if(!voyage.windows.contains(k)){
            auto focus=voyage.windows;focus.insert(k);
            voyage.streamParty(focus);
        }
    }else{
        voyage.pos=origin;voyage.stream();
    }
    auto alone=[&](V p){
        if(party)for(auto* guest:*party)if(guest!=&w){
            V d=guest->player.feet-p;
            if(fabsf(d.y)<h.height&&flat(d).sq()<1.25f*1.25f)return false;
        }
        return true;
    };
    auto supported=[&](V p){
        if(voxelSolid(p-up*.12f))return true;
        Character probe=h;probe.feet=p;probe.grounded=true;
        for(int i=0;i<size();++i)if(restsOn(probe,i))return true;
        // The bookmark is five centimetres above a mattress. Keep that
        // clearance without relaxing support checks for normal movement.
        if(!rider.homeBed.empty()){
            probe.feet.y-=.05f;
            if(restsOn(probe,index(rider.homeBed)))return true;
        }
        return false;
    };
    // A valid saved jump, dive or crouch must resume at its precise position.
    if(clearArrival(h)&&(!spawn||(alone(origin)&&supported(origin))))return;
    Character probe=h;
    probe.height=rider.fullHeight;
    bool underwaterExit=!spawn&&(rider.swimming||waterAt(origin+up*1.1f));
    auto moveTo=[&](V p,bool afloat=false){
        probe.feet=p;
        if(!alone(p)||!clearArrival(probe))return false;
        h.feet=p;h.velocity={};h.grounded=!afloat;
        rider.stand(w);
        rider.deckContact={};
        rider.standingBlock=rider.standingSeat=-1;
        rider.terraceTime=0;rider.terraceOffset=0;rider.cameraReach=1;
        rider.knock=rider.inheritedMotion={};
        rider.swimming=afloat;rider.underwater=afloat&&waterAt(p+up*2.05f);
        rider.voyage.pos=p;
        resolveSupport(h,rider);
        return true;
    };
    // Scan the same storey first. Do not take the highest point of a
    // column in a cave or underneath a city, and do not claim another bed.
    auto nearby=[&](V p,float rise){
        if(underwaterExit&&waterAt(p+up*1.1f)&&moveTo(p,true))return true;
        p.y=terrainHeight(p+up*.35f);
        if(fabsf(p.y-origin.y)>rise||!voxelSolid(p-up*.08f))return false;
        return !waterAt(p+up*1.1f)&&moveTo(p);
    };
    if(nearby(origin,.12f))return;
    // A returning player can be exactly on a voxel boundary. Resolve a
    // shallow contact locally before searching the surrounding street.
    for(float r:{h.radius*.5f,h.radius+.01f})for(int i=0;i<8;++i){
        float a=i*tau/8;
        if(nearby(origin+V{cosf(a),0,sinf(a)}*r,.12f))return;
    }
    // Prefer a sideways correction to stepping up a two-metre ledge.
    if(nearby(origin,2.2f))return;
    for(int ring=1;ring<=12;++ring){
        int n=std::max(1,ring*8);
        for(int i=0;i<n;++i){
            float a=i*tau/n;
            V p=origin+V{cosf(a),0,sinf(a)}*(ring*1.25f);
            if(nearby(p,2.2f))return;
        }
        // A blocked upper floor may be made entirely of player parts.
        // Use only a settled, nearby surface with clear headroom.
        if(ring==3)for(const auto& part:parts)if(part.alive&&part.v.sq()<.01f){
            V top=part.p+up*part.spec().h;
            if(fabsf(top.y-origin.y)>.8f||flat(top-origin).sq()>8*8)continue;
            if(supported(top)&&moveTo(top))return;
        }
    }
    // Last resort for sealed rooms and destroyed foundations: try the
    // exposed roof, then the nearest column with solid ground or open sea.
    for(int ring=0;ring<=8;++ring)for(int i=0;i<std::max(1,ring*6);++i){
        float a=i*tau/std::max(1,ring*6);
        V p=origin+V{cosf(a),0,sinf(a)}*(ring*2.f);
        p.y=terrainHeight({p.x,Voyage::roof*Voyage::unit,p.z});
        if(waterAt(p+up*1.1f)&&waterAt({p.x,-.25f,p.z})&&moveTo({p.x,-1.56f,p.z},true))return;
        if(!voxelSolid(p-up*.08f))continue;
        for(const auto& part:parts)if(part.alive){
            V local=part.q().inverse()*(p-part.p);
            auto e=part.half();
            if(fabsf(local.x)<e.x&&fabsf(local.z)<e.z)
                p.y=std::max(p.y,part.p.y+part.spec().h);
        }
        if(moveTo(p))return;
    }
}
