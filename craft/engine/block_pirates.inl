// A single armed flagship patrols each planet. The original helm ID also
// records that it has already spawned, even if salvagers remove every part.
string flagship;
V pirateBay()const{
    static constexpr V ports[]={{-118,0,122},{-106,0,-137},{-120,0,146},{-106,0,-185}};
    return ports[voyage.planet];
}
void launchFlagship(World& w){
    if(!voyage.active||!flagship.empty()||extraTurn)return;
    V port=pirateBay(),at=port+V{12,-.44f,0};
    bool approaching=false,busy=false;
    auto observer=[&](const World& visitor){
        V d=visitor.player.feet-at;
        if(d.sq()<70*70&&fabsf(d.y)<28)approaching=true;
        if(fabsf(d.x)<7&&fabsf(d.z)<13&&fabsf(d.y)<15)busy=true;
    };
    if(fight)for(auto* visitor:fight->actors)observer(*visitor);
    else observer(w);
    if(!approaching||busy)return;
    for(const auto& b:parts)if(b.alive){
        V d=absv(b.center()-at);float h=b.half().len();
        if(d.x<h+7&&d.z<h+13&&d.y<h+14)return;
    }
    // Test the entire slip before changing shared inventory or part IDs.
    for(int dx=-6;dx<6;dx+=2)for(int dz=-12;dz<12;dz+=2){
        V p=at+V{dx+1.f,0,dz+1.f};
        if(!afloat(p)||!voyage.seaAt(p-up*.67f))return;
        for(int j=1;j<=13;j+=2)if(voxelSolid(p+up*float(j)))return;
    }
    auto make=[&](int kind,V pos,int paint){
        Part p;p.type=kind;p.p=pos;p.id=nextId();p.paint=paint;
        if(kind==Battery)p.charge=96;
        if(kind==Generator)p.oil=80;
        if(kind==Fuel)p.oil=30;
        parts.push_back(p);return size()-1;
    };
    int hull[4][3]{};
    for(int z=0;z<4;++z)for(int x=0;x<3;++x){
        int id=make(Boat,at+V{4.f*x-4,0,6.f*z-9},x==1?5:0);
        hull[z][x]=id;
        if(x)fasten(hull[z][x-1],id,Bond::Screw);
        if(z)fasten(hull[z-1][x],id,Bond::Screw);
    }
    auto mount=[&](int kind,int x,int z,int paint){
        int base=hull[(z+12)/6][(x+6)/4];
        int id=make(kind,at+V{float(x),1.2f,float(z)},paint);
        fasten(base,id,Bond::Screw);
        return id;
    };
    int helm=mount(Control,0,7,1);
    flagship=name(helm);
    int bank=mount(Battery,-1,10,2);
    cable(bank,helm);
    for(auto& row:hull)for(int h:row)cable(bank,h);
    cable(bank,mount(Battery,1,10,2));
    cable(bank,mount(Generator,-4,10,4));
    cable(bank,mount(Motor,4,10,0));
    mount(Mast,0,-4,5);mount(Mast,0,4,0);
    for(int side:{-1,1}){
        mount(Chair,side*4,3,3);
        cable(bank,mount(MachineGun,side*4,-4,5));
    }
    int locker=mount(Chest,0,-9,4);
    lockers[name(locker)]={{GoldBar,4},{Diamond,2},{Oxygen,3},{Carbon,2},{GoldVest,1},{ShotKit,1}};
    int barrel=make(Fuel,at+V{3.5f,1.2f,7.5f},0);
    fasten(hull[3][2],barrel,Bond::Screw);
    // Each guard rides one physical section. Breaking the section takes its
    // rider out too. The captain occupies the real control until defeated.
    auto aboard=[&](int n,int anchor,V offset,int role,int tier){
        auto& g=ensureCitizen("corsair"+std::to_string(n),Pirate,port);
        g.persona=n;g.rideKey=name(anchor);g.end=offset;
        g.feet=parts[anchor].p+offset;g.atWheel=n==0;
        g.armor={tier};g.role=role;g.rifle=role!=Sword;
        g.cooldown=44+n*13;g.yaw=n%2?90.f:-90.f;
        g.maxHp=g.hp=n?85.f:115.f;
    };
    aboard(0,helm,up*.48f,Shotgunner,4);
    for(int n=0;n<2;++n){
        float side=n?1.f:-1.f;
        aboard(1+n,hull[0][n*2],{side*.6f,1.2f,-1.1f},n?Triple:Gunner,2);
        aboard(3+n,hull[1][n*2],{side*.3f,1.2f,1.8f},Sword,2);
        aboard(5+n,hull[3][n*2],{side*1.35f,1.2f,-1.85f},n?Gunner:Rocketeer,3);
    }
    combatSound(w,"click",-9);
}
void pirateTurn(World& w,Citizen& g){
    int anchor=index(g.rideKey);
    if(!live(anchor)||parts[anchor].tumble||carrying(anchor)||parts[anchor].p.y<-2.5f){
        woundCitizen(w,g,250,up*6,nullptr);return;
    }
    auto& deck=parts[anchor];
    auto dec=[](int& n){if(n>0)--n;};
    dec(g.hurt);dec(g.cooldown);dec(g.muzzle);dec(g.impactWait);
    g.armor.tick();
    V base=deck.p+deck.q()*g.end;
    if(!g.atWheel){
        // Recover the assigned station after a shove, even on a turning deck.
        g.push*=.86f;g.push.y=0;
        g.feet=base+flat(g.feet-base)*.73f+g.push*dt;
        if((g.feet-base).sq()>1.7f*1.7f)g.feet=base;
    }else g.feet=base;
    V eye=g.feet+up*1.78f;
    World* target=nullptr;
    float best=g.role==Rocketeer?46*46.f:39*39.f;
    auto consider=[&](World& person){
        V center=vitalCenter(person),d=center-eye;
        if(person.yard->respawnShield||d.sq()>=best||center.y<-1.4f||fabsf(d.y)>20)return;
        if(!g.rifle&&fabsf(d.y)>2.1f)return;
        if(cover(eye,d.unit(),d.len()).distance<d.len()-.12f)return;
        best=d.sq();target=&person;
    };
    if(fight)for(auto* person:fight->actors)consider(*person);
    else consider(w);
    if(!target){
        g.alert=g.windup=g.burst=0;g.foe.clear();g.phase=0;
        g.yaw=deck.yaw+(g.persona==0?0.f:g.persona%2?85.f:-85.f);return;
    }
    if(!g.alert||g.foe!=target->local)g.windup=g.burst=0;
    g.alert=60;g.foe=target->local;
    V delta=vitalCenter(*target)-eye;
    g.yaw=azimuth(delta);
    if(g.rifle){
        if(g.cooldown||best>(g.role==Shotgunner?15*15:46*46))return;
        if(g.role==Rocketeer&&best<16*16)return;
        // The captain's compact gun fires half a load at a time on the cramped deck.
        enemyVolley(w,g,eye,delta,4);
        if(g.role==Shotgunner)g.cooldown=120;
        return;
    }
    if(best>3.3f*3.3f){g.windup=0;return;}
    if(g.cooldown)return;
    if(!g.windup)g.windup=16;
    if(!--g.windup){
        if(fight)fight->add(nullptr,target,Harm::Sword,17,flat(delta).unit()*5,-delta);
        else{hurtPlayer(w,17,Harm::Sword,-delta);knock+=flat(delta).unit()*5;}
        g.cooldown=54;
    }
}
void deckStations(Groups& group){
    if(flagship.empty())return;
    for(auto& [id,g]:townsfolk)if(g.job==Pirate){
        int seat=index(g.rideKey);
        g.deckRoot=live(seat)?group.find(seat)+1:-1;
    }
}
bool commanded(const Rigid& r)const{
    if(flagship.empty())return false;
    auto p=townsfolk.find("corsair0");
    if(p==townsfolk.end()||!p->second.atWheel||p->second.hp<=0)return false;
    for(int id:r.ids)if(parts[id].id==flagship)return true;
    return false;
}
void flagshipInfo(World& w,J& s)const{
    int count=0;bool slash=false;
    float nearest=1e8f;
    if(!flagship.empty())for(auto& [key,g]:townsfolk){
        if(g.job!=Pirate||!g.hp)continue;
        ++count;
        slash|=g.windup>0&&g.foe==w.local;
        nearest=std::min(nearest,(w.player.feet-g.feet).sq());
    }
    s["pirateCrew"]=count;
    s["pirateRange"]=count?int(sqrtf(nearest)):-1;
    s["pirateHelm"]=driver>=0&&live(driver)&&parts[driver].id==flagship;
    if(slash)s["waterInfo"]="해적 검격!  ·  뒤로 피하기";
    else if(count&&nearest<65*65&&s.str("seaThreat").empty()&&!s.yes("inHabitat")&&w.player.feet.y>-6.f)
        s["waterInfo"]="해적선  ·  병정 "+std::to_string(count)+"명  ·  "+std::to_string(int(sqrtf(nearest)))+" m";
    else if(!flagship.empty())salvageInfo(w,s);
}
