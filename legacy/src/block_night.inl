// Nocturnal encounters share a home and a single combat clock across the room.
// End the night without a kill, loot or a projectile surviving until morning.
void clearNight(){
    std::erase_if(wildlife,[](const Animal& f){return f.nocturnal();});
}
bool wardLight(const Part& b)const{
    return (b.type==Torch||lampLit(b))&&b.alive&&!waterAt(b.center());
}
static bool warded(V p,const vector<V>& lamps){
    for(V light:lamps)if((p-light).sq()<=7*7)return true;
    return false;
}
bool nightSettlement(V p)const{
    if(!voyage.planet&&flat(p-V{3,6,5}).sq()<19*19)return true;
    int x=Voyage::cell(p.x),z=Voyage::cell(p.z);
    for(auto it=voyage.districts.lower_bound({x-31,-1000000});it!=voyage.districts.end()&&it->first.first<=x+31;++it){
        if(it->second&&abs(it->first.second-z)<=31)return true;
    }
    return false;
}
bool nightShelter(V p,const vector<V>& lamps)const{
    return nightSettlement(p)||warded(p,lamps);
}
void seedNight(V origin){
    if(origin.y<0||origin.y>78)return;
    auto place=[&](int kind,float x,float z){
        V home{x,0,z};
        if(flat(home-origin).sq()>34*34||flat(home-origin).sq()<11*11)return;
        Cell c=Voyage::gridAt(home);
        if(Voyage::castleLand(c.x,c.z)||nightSettlement(home))return;
        auto it=voyage.chunks.find(Voyage::key(c.x,c.z));
        if(it==voyage.chunks.end())return;
        for(auto& other:wildlife)if(other.nocturnal()&&flat(other.home-home).sq()<10*10)return;
        c.y=it->second.seabed[(c.z&15)*16+(c.x&15)]-1;
        if(c.y<0)return;
        int type=voyage.block(c);
        if(type!=Voyage::Grass&&type!=Voyage::Sand&&type!=Voyage::Rock&&type!=Voyage::Ice)return;
        int mask=voyage.maskAt(c),bit=Voyage::bitAt(home);
        if(mask&&!(mask&(bit|(bit<<4))))return;
        Animal f;f.species=kind;
        home.y=2.f*c.y+(mask&&!(mask&(bit<<4))?1:2)+f.info().extent.y;
        if(fabsf(home.y-origin.y)>11)return;
        if(fight)for(auto* other:fight->actors)if((other->player.feet-home).sq()<11*11)return;
        f.p=f.home=home;
        if(!denRoom(f))return;
        for(auto& b:parts)if(wardLight(b)&&(b.center()-home).sq()<9*9)return;
        unsigned seed=Voyage::hash(c.x-143,c.z+58);
        f.hp=f.info().health;f.phase=(seed%600)*.01f;f.cool=38;
        f.yaw=azimuth(flat(origin-home).unit());
        wildlife.push_back(f);
    };
    if(!voyage.planet){
        place(CinderHound,23.5f,-12.5f);
        place(MoonSeer,3.5f,37.5f);
    }
    int x=int(floorf(origin.x/29)),z=int(floorf(origin.z/29));
    for(int a=x-2;a<=x+2;++a)for(int b=z-2;b<=z+2;++b){
        unsigned h=Voyage::hash(a+voyage.planet*271,b+725);
        int px=a*29+4+int(h%21),pz=b*29+4+int((h>>7)%21);
        if(!voyage.planet&&abs(px)<39&&abs(pz)<48)continue;
        place((h>>17)%5<2?MoonSeer:CinderHound,px+.5f,pz+.5f);
    }
}
void nightImpact(World& w,World& victim,const Animal& f,V dir){
    bool bite=f.species==CinderHound;
    Harm type=bite?Harm::Bite:Harm::Moonfire;
    V push=flat(dir).unit()*(bite?5.5f:3.6f)+up*(bite?2.f:.62f);
    if(fight)fight->add(nullptr,&victim,type,f.info().damage,push,-dir);
    else if(!stun){
        hurtPlayer(w,f.info().damage,type,-dir);
        if(!respawnShield)knock+=push;
    }
}
// One slow, straight shot per caster. A hit that staggers the caster also
// breaks the spell. A sweep against cover comes before the nearest player.
void moonShot(World& w,Animal& f,const vector<V>& lamps){
    float travel=15.f*dt;
    float reach=cover(f.orb,f.rush,travel).distance;
    World* hit=nullptr;
    auto test=[&](World& guest){
        if(guest.yard->respawnShield||guest.yard->driver>=0||guest.yard->health<=0)return;
        V p=vitalCenter(guest);
        if((p-f.orb).sq()>3*3)return;
        float r=guest.player.radius+.15f;
        float d=rayBox(f.orb-p,f.rush,{r,guest.player.height*.51f+.11f,r},reach);
        if(d<reach&&!nightShelter(p,lamps)){reach=d;hit=&guest;}
    };
    if(fight)for(auto* guest:fight->actors)test(*guest);
    else test(w);
    f.orb+=f.rush*reach;
    --f.burst;
    if(hit)nightImpact(w,*hit,f,f.rush);
    if(!f.burst||reach<travel||nightShelter(f.orb,lamps)||waterAt(f.orb)){
        sparks.push_back({f.orb,14,false,-f.rush,false});
        f.burst=0;
    }
}
void nightTurn(World& w,Animal& f,const vector<Solid>& obstacles,const vector<V>& lamps){
    bool wolf=f.species==CinderHound;
    const auto& info=f.info();
    if(f.anger)--f.anger;
    if(f.burst&&!wolf)moonShot(w,f,lamps);
    V light{};
    float nearest=8.4f*8.4f;
    for(V p:lamps)if((p-f.p).sq()<nearest){nearest=(p-f.p).sq();light=p;}
    bool flee=nearest<8.4f*8.4f;
    V muzzle=f.p+up*(wolf?.16f:.41f);
    World* target=nullptr;
    float best=1.e6f;
    auto seek=[&](World& guest){
        auto& kit=*guest.yard;
        if(kit.respawnShield||kit.driver>=0||kit.health<=0||kit.swimming||guest.player.feet.y<0)return;
        V toward=vitalCenter(guest)-muzzle;
        float d=toward.sq();
        float limit=(wolf?15.f:21.f)+(f.anger||f.hunting?5.f:0.f);
        if(d>=best||d>limit*limit||fabsf(toward.y)>(wolf?3.4f:7.f)||
           (guest.player.feet-f.home).sq()>31*31||nightShelter(vitalCenter(guest),lamps))return;
        if(wolf&&(f.burst||f.windup)&&d>1&&dot(flat(toward).unit(),f.rush)<.47f)return;
        if(cover(muzzle,toward.unit(),toward.len()).distance<toward.len()-.02f)return;
        best=d;target=&guest;
    };
    if(!flee){
        if(fight)for(auto* guest:fight->actors)seek(*guest);
        else seek(w);
    }
    f.hunting=target!=nullptr;
    float time=voyage.clock*.009f+f.home.x*.17f;
    V roam=flat(f.home-f.p)+V{2.4f*cosf(time),0,1.8f*sinf(time)};
    V face=roam.unit(),want=face*std::min(1.34f,roam.len());
    V to=target?vitalCenter(*target)-muzzle:V{};
    if(flee){
        f.windup=0;
        if(wolf)f.burst=0;
        face=flat(f.p-light).unit();
        want=face*info.speed;
    }else if(wolf&&f.burst){
        --f.burst;face=f.rush;want=face*10.8f;
        if(target&&to.sq()<info.reach*info.reach&&fabsf(to.y)<1.55f){
            nightImpact(w,*target,f,face);
            f.burst=0;want={};f.v=-face*2;
        }
    }else if(f.windup){
        face=flat(f.rush).unit();want={};
        if(!--f.windup){
            if(wolf){
                f.burst=18;f.cool=96;
                if(voxelSolid(f.p-up*(info.extent.y+.06f)))f.v.y=3.65f;
            }else{
                f.burst=100;f.orb=muzzle;f.cool=153;
            }
            combatSound(w,wolf?"hammer":"click",-14);
        }
    }else if(target){
        face=flat(to).unit();
        float d=flat(to).len();
        if(!f.cool&&d<=(wolf?4.48f:info.reach)&&fabsf(to.y)<(wolf?1.55f:6.5f)){
            f.rush=wolf?face:to.unit();
            if(f.rush.sq()<.5f)f.rush=f.facing()*front;
            f.windup=wolf?30:61;want={};
        }else if(wolf){
            want=face*(f.cool>51?-2.18f:std::clamp(2.85f*(d-2.55f),0.f,info.speed));
        }else{
            // Strafe during recovery and retreat from a player closing in.
            float pace=std::clamp((d-12.f)*.35f,-1.f,1.f);
            want=face*pace+cross(up,face)*(f.cool?.78f*sinf(time*2.6f):0.f);
            want=want*(info.speed/std::max(1.f,want.len()));
        }
    }
    if(nightSettlement(f.p)){
        f.windup=0;
        if(wolf)f.burst=0;
        want=flat(f.home-f.p).unit()*info.speed;
    }
    V velocity=mix(flat(f.v),want,f.hurt?.095f:wolf&&f.burst?.64f:.23f);
    velocity.y=f.v.y;
    if(face.sq()>.05f)f.yaw=std::remainder(f.yaw+std::clamp(std::remainder(azimuth(face)-f.yaw,360.f),-11.f,11.f),360.f);
    f.phase=std::remainder(f.phase+.016f+flat(velocity).len()*.069f,2*pi);
    int travel=f.burst;
    walkWild(f,velocity,obstacles);
    if(!wolf&&f.hp)f.burst=travel;
}
void nightInfo(World& w)const{
    auto& s=w.state;
    s["nightThreat"]="";s["nightEnemies"]=0;
    if(!night()||w.player.feet.y<0)return;
    int n=0;
    const Animal* focus=nullptr;
    float best=1.e6f;
    for(const auto& f:wildlife)if(f.nocturnal()&&f.hp){
        float d=(f.p-w.player.feet).sq();
        if(d>39*39)continue;
        ++n;
        if(f.windup||f.burst)d*=.1f;
        if((f.hunting||f.windup||f.burst)&&d<best){best=d;focus=&f;}
    }
    s["nightEnemies"]=n;
    if(!focus||driver>=0||swimming||respawnShield||!s.str("waterInfo").empty())return;
    bool wolf=focus->species==CinderHound;
    string msg=string(focus->info().name)+(focus->windup||focus->burst?
        (wolf?"  ·  돌진!":"  ·  달불!"): "  ·  "+std::to_string(int((focus->p-w.player.feet).len()+.5f))+" m");
    s["nightThreat"]=msg;s["waterInfo"]=msg;
}
