// A driver and the occupied patrol vehicle are one replicated actor.
// The unit is support for the officers on foot, never a second raid.
static bool patrolVehicle(const Citizen& v){return v.job==PoliceCar||v.job==PoliceHeli;}
#include "block_fleet.inl"
static bool traffic(const Citizen& v){return patrolVehicle(v)||v.job==CivilCar||serviceLine(v);}
static V cabHalf(const Citizen& v){
    return helicopter(v)?V{2.f,2.1f,3.f}:V{2.f,1.48f,3.f};
}
static float cabinRay(const Citizen& v,V from,V dir,float limit){
    Q turn=Q::axis(up,-v.yaw*rad);
    V h=cabHalf(v);
    return rayBox(turn*(from-v.feet-up*h.y),turn*dir,h,limit);
}
static V boulevard(V center,float distance){
    // Follow the four perimeter streets between the towers and city wall.
    constexpr float side=98.f;
    float d=fmodf(distance+side*4,side*4);
    if(center.y==Voyage::orbitalDeck*2){
        // The phase range also appears in saved traffic records.
        float a=(d-49.f)*(tau/392.f);
        return center+V{cosf(a),0,sinf(a)}*72.f;
    }
    int arm=std::clamp(int(d/side),0,3);
    V p{49,0,d-arm*side-49};
    if(fabsf(p.z)>46.f){
        float arc=(fabsf(p.z)-46.f)*(tau/24.f);
        p={46.f+3.f*cosf(arc),0,(p.z<0?-1.f:1.f)*(46.f+3.f*sinf(arc))};
    }
    return center+Q::axis(up,-arm*tau*.25f)*p;
}
static float trafficPhase(const Citizen& v){
    return v.job==CivilCar?49.f+98.f*v.persona:v.job==PoliceCar?49.f:0.f;
}
void addTraffic(V center){
    if(!voyage.orbital&&center.y==6.f){
        V track=townLineStart(center);
        addLine(CivilRail,track+V{0,.32f,36},track);
        addLine(CivilHeli,center+V{-26,0,0},center);
    }
    for(int n=1;n<=3;++n){
        string key="towncar/"+std::to_string(n)+"/"+citizenKey(center);
        if(townsfolk.contains(key))continue;
        float start=49.f+n*98;
        auto& v=ensureCitizen(key,CivilCar,boulevard(center,start));
        v.phase=start;v.end=center;v.yaw=180.f-n*90.f;v.persona=n;
    }
    for(int mode:{PoliceCar,PoliceHeli}){
        bool air=mode==PoliceHeli;
        string key=(air?"air/":"car/")+citizenKey(center);
        if(townsfolk.contains(key))continue;
        V start=air?center+V{27,29,0}:boulevard(center,49);
        auto& v=ensureCitizen(key,mode,start);
        v.phase=air?0.f:49.f;v.end=center;v.yaw=180;
    }
}
void enlistTraffic(World& w){
    for(auto& [id,v]:townsfolk){
        if(!patrolVehicle(v)||!v.available())continue;
        V d=absv(v.end-w.player.feet);
        if(std::max(d.x,d.z)>78||d.y>38)continue;
        float yaw=v.yaw;
        assignOfficer(v,w,tale.stars);
        v.cooldown+=38;v.yaw=yaw;
    }
}
bool vehicleWitness(const Citizen& v,V p)const{
    if(v.job!=PoliceHeli)return false;
    V eye=v.feet+up*.4f,delta=p+up*1.45f-eye;
    if(flat(delta).sq()>34*34||fabsf(delta.y)>35)return false;
    return cover(eye,delta.unit(),delta.len()).distance>=delta.len()-.35f;
}
bool streetClear(const Citizen& v,V p,V direction,float next,World& w)const{
    // Test the lane ahead along its bend, not straight through a corner wall.
    V edge=boulevard(v.end,next+2.43f*v.dir);
    V tangent=flat(boulevard(v.end,next+2.7f*v.dir)-edge).unit();
    for(int side:{-1,0,1}){
        V check=edge+cross(up,tangent)*(1.22f*side);
        if(!voxelSolid(check-up*.16f)||voxelSolid(check+up*.42f)||voxelSolid(check+up*2.16f))return false;
        V from=p+up*1.25f+cross(up,direction)*(1.22f*side);
        V path=check+up*1.25f-from;
        if(cover(from,path.unit(),path.len()).part>=0)return false;
    }
    auto ahead=[&](V at,float extra){
        V d=at-p;
        return fabsf(d.y)<2.57f&&dot(direction,d)>0&&
               fabsf(dot(cross(up,direction),d))<1.94f+extra&&dot(direction,d)<3.5f+extra;
    };
    for(const auto& [_,g]:townsfolk)
        if(&v!=&g&&g.hp>0&&ahead(g.feet,traffic(g)?2.f:0.f))return false;
    if(fight){
        for(auto* actor:fight->actors)if(ahead(actor->player.feet,0))return false;
    }else if(ahead(w.player.feet,0))return false;
    return true;
}
void driveTraffic(World& w,Citizen& v){
    if(serviceLine(v)){driveLine(v);return;}
    bool air=v.job==PoliceHeli;
    World* foe=patrolVehicle(v)&&v.alert?(fight?fight->owner(v.foe):&w):nullptr;
    if(foe&&(!foe->yard->tale.stars||foe->state.yes("space")||flat(foe->player.feet-v.end).sq()>103*103))foe=nullptr;
    V to=v.feet;
    if(air){
        // Orbit during normal duty, then take up a moving firing position.
        v.phase=std::remainder(v.phase+(foe?.29f:.41f)*dt,tau);
        V orbit{cosf(v.phase),0,sinf(v.phase)};
        V destination=v.end+up*29.f+orbit*27.f;
        if(foe)destination=foe->player.feet+orbit*14.f+up*29.f;
        destination.y=std::clamp(destination.y,v.end.y+29.f,v.end.y+48.f);
        V travel=destination-v.feet;
        if(travel.sq()>.001f){
            V move=travel.unit()*std::min(travel.len(),dt*(foe?18.f:11.5f));
            V test=v.feet+move;
            if(voxelSolid(test+move.unit()*3.3f+up*.5f)||cover(v.feet+up*1.45f,move.unit(),3.4f).part>=0){
                if(v.feet.y<v.end.y+54&&!voxelSolid(v.feet+up*4))test=v.feet+up*(6.f*dt);
                else test=v.feet;
            }
            to=test;
        }
    }else{
        bool stop=foe&&flat(foe->player.feet-to).sq()<18*18;
        if(v.windup)--v.windup;
        else if(!stop){
            float speed=foe?14.f:v.job==CivilCar&&v.alert?12.f:8.7f;
            float next=fmodf(v.phase+392.f+v.dir*speed*dt,392.f);
            V p=boulevard(v.end,next),move=flat(p-to);
            if(move.sq()>.00001f){
                V heading=move.unit();
                V candidate=to+heading*std::min(move.len(),speed*dt);
                if(streetClear(v,candidate,heading,next,w)){to=candidate;v.phase=next;}
                else{v.dir=-v.dir;v.windup=24;}
            }
        }
    }
    V facing=air&&foe?foe->player.feet-to:to-v.feet;
    if(flat(facing).sq()>.00001f)v.yaw+=std::clamp(std::remainder(azimuth(facing)-v.yaw,360.f),-5.f,5.f);
    v.feet=to;v.push={};
    if(!foe)return;
    V muzzle=v.feet+up*(air?.22f:2.43f),delta=vitalCenter(*foe)-muzzle;
    float range=air?57.f:37.f;
    if(!v.cooldown&&delta.sq()<range*range&&cover(muzzle,delta.unit(),delta.len()).distance>=delta.len()-.1f){
        enemyVolley(w,v,muzzle,delta);
        v.cooldown=air?108:92;
    }
}
void wreckTraffic(World& w,Citizen& v){
    V h=cabHalf(v),p=v.feet+up*h.y;
    scatter(p,h,Q::axis(up,v.yaw*rad),5,v.push*.38f);
    sparks.push_back({p,fuelFlashTicks,true,up,false,true});
    combatSound(w,"blast");
    dropItem(p,IronBar,2);dropItem(p,Copper,1);
    for(int j=0;j<size();++j){
        if(!flammable(j))continue;
        V d=parts[j].visualPoint(parts[j].center())-p;
        if(d.sq()<fuelRadius*fuelRadius&&cover(p,d.unit(),d.len()).part==j)ignite(j,6);
    }
}
