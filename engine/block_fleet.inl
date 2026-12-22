// One lightweight route actor per vehicle. The renderer and the takeover
// transaction consume exactly the same modular layout, including orientation.
static bool helicopter(const Citizen& v){return v.job==CivilHeli||v.job==PoliceHeli;}
static bool serviceLine(const Citizen& v){return v.job==CivilRail||v.job==CivilSub||v.job==CivilHeli;}
static int fleetGear(const Citizen& v){
    return helicopter(v)?RotorGear:v.job==CivilRail?RailGear:v.job==CivilSub?DiveGear:RoadGear;
}
static void fleetParts(const Citizen& v,vector<Part>& out,float time){
    int gear=fleetGear(v);
    int color=patrolVehicle(v)?5:v.job==CivilSub?1:v.job==CivilRail?4:v.job==CivilHeli?3:v.persona;
    Q turn=Q::axis(up,v.yaw*rad);
    auto put=[&](int k,float x,float h,float z,int paint=-1){
        Part& p=out.emplace_back();
        p.type=k;p.p=v.feet+turn*V{x,h,z};p.frameYaw=p.yaw=v.yaw;
        p.paint=paint<0?p.spec().paint:paint;p.hp=std::clamp(v.hp/v.maxHp,.02f,1.f);
        if(k==Battery)p.charge=92;
        if(k==Control){p.gear=gear;p.activeGear=gear;}
        p.on=p.port()||k==Propeller;
        if(k==Propeller){p.rpm=.95f;p.spin=std::remainder(time*29.f,tau);}
        if(k==TailFan||k==ScrewPod)p.spin=std::remainder(time*37.f,tau);
        if(tyre(k)||k==RailTruck)p.spin=std::remainder((k==RailTruck?-v.feet.z:v.phase)*1.85f,tau);
    };
    float base=gear==RotorGear?.75f:gear==DiveGear?.78f:1.08f;
    for(float z:{-2.f,0.f,2.f})put(Plate,0,base,z,color);
    float h=base+.42f;
    put(Control,-1,h,-2,color);
    put(Chair,1,h,-2,color);
    put(Battery,-1,h,0);
    if(gear==RotorGear){
        for(float z:{-1.f,1.f})put(Brick,0,0,z,5);
        put(Rotor,1,h,0);put(Propeller,1,h+3.25f,0,color);
        put(TailFan,1.5f,h,2,1);
    }else if(gear==DiveGear){
        for(float z:{-1.f,1.f})put(FloatPod,0,0,z,color);
        put(ScrewPod,-1.5f,0,1);put(Fin,1.5f,0,1);
        put(TrimTank,1,h,0,color);
    }else{
        put(Motor,1,h,0);
        if(gear==RailGear){
            put(RailTruck,0,0,0);
            for(float x:{-1.f,1.f})put(Chair,x,h,2,color);
        }else for(float x:{-1.5f,1.5f}){
            put(SteerTyre,x,0,-2);put(DriveTyre,x,0,2);
        }
    }
}
static V townLineStart(V town){return town+V{27,0,0};}
static string trackKey(const Citizen& v){return "track/"+v.id+"/";}
bool hasTownTrack(const Citizen& v)const{
    if(!size())return false;
    auto prefix=trackKey(v);
    for(const Part& p:parts)if(p.alive&&p.id.starts_with(prefix))return true;
    return false;
}
static void townTrack(const Citizen& v,vector<Part>& plan){
    for(int n=-5;n<=5;++n){
        auto& p=plan.emplace_back();p.type=Rail;p.paint=p.spec().paint;
        p.id=trackKey(v)+std::to_string(n);p.p=v.end+V{0,0,float(n*8)};
    }
}
void addLine(int kind,V home,V center){
    auto key=(kind==CivilRail?"train/":kind==CivilSub?"dive/":"heli/")+citizenKey(center);
    if(townsfolk.contains(key))return;
    auto& v=ensureCitizen(key,kind,home);
    v.end=center;v.phase=0;v.yaw=kind==CivilHeli?90.f:0.f;
}
// Stop at both termini for boarding. The short vertical routes keep the
// approach clear of the market roofs and the pressure hall's north gate.
void driveLine(Citizen& v){
    bool train=v.job==CivilRail,sub=v.job==CivilSub;
    float wait=train?5.f:12.f,trip=train?9.f:7.f,half=wait+trip;
    float t=fmodf(v.phase+dt,half*2);
    float u=sat(((t<half?t:2*half-t+wait)-wait)/trip);
    float f=u*u*(3-2*u);
    V to=v.home+(train?V{0,0,-72}:up*(sub?std::max(0.f,-.6f-v.home.y):30.f))*f;
    V move=to-v.feet;
    if(move.sq()>.000001f){
        V check=to+(train?move.unit()*2.97f:V{});
        if(voxelSolid(check+up*(train?1.5f:move.y>0?(sub?2.87f:5.1f):.04f)))return;
        if(train)for(float side:{-1.9f,1.9f}){
            V column=check+right*side;
            if(voxelSolid(column+up*.06f)||voxelSolid(column+up*2.8f))return;
        }
        for(int i=0;i<size();++i)if(live(i)&&!railway(parts[i].type)&&(parts[i].p-check).sq()<9.f)return;
    }
    v.phase=t;v.feet=to;v.push={};
}
