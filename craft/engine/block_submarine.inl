// A pressure hull uses the same studs, electrical bus and pilot as a boat.
// Motion is controlled by a ballast pump and reversible electric screws.
static bool poweredHull(int kind){return kind==Boat||kind==Submarine;}
static constexpr float subLift=84.f;
static constexpr float subTrim=.94f;

void navigateSub(World& w,Rigid& r,bool piloted,const Input& order){
    auto& keel=parts[r.hull];
    float capacity=0,thrustUnits=0,draft=0;
    for(int i:r.hulls){
        const auto& b=parts[i];
        r.pivot+=b.p;
        capacity+=b.type==Submarine?subLift:56.25f;
        draft+=water.y-b.p.y;
        if(b.type==Submarine&&b.on)thrustUnits+=1;
    }
    float n=float(r.hulls.size());
    r.pivot=r.pivot/n;
    draft/=n;
    if(r.screws&&r.hull>=0&&parts[r.hull].type==FloatPod)thrustUnits=float(r.screws);
    bool loaded=r.mass>capacity;
    bool powered=thrustUnits>0&&!loaded;
    bool helm=powered&&piloted;
    float gas=helm?order.forward:0;
    float rudder=helm?order.side:0;
    float vertical=helm?float(order.jump)-float(order.sprint):0;
    // Bleed momentum when closing both valves. A disconnected or exhausted
    // vessel drops ballast and floats up even if its pilot goes overboard.
    float surface=std::clamp((draft-subTrim)*2.7f,-3.f,4.f);
    float target=powered?vertical*4.8f:surface;
    if(powered&&vertical>=0)target=std::min(target,surface);
    if(loaded)target=-std::min(4.f,1+5.f*(r.mass/capacity-1));
    if(!voyage.active)target=std::max(target,-std::max(0.f,(r.minY-road(keel.p))*2));
    r.v.y+=(target-r.v.y)*std::min(1.f,dt*(powered?4.4f:3.4f));
    auto& tiller=keel.type==FloatPod&&r.seat>=0?parts[r.seat]:keel;
    V forward=tiller.q()*front,side=tiller.q()*right;
    float speed=dot(r.v,forward),slip=dot(r.v,side);
    float push=std::min(18.f,(thrustUnits*448.f+r.motors*258.f)/r.mass);
    speed+=dt*(gas*push-speed*((gas==0?1.65f:.53f)+.042f*fabsf(speed)));
    float yaw=-rudder*dt*(52.f-std::min(21.f,fabsf(speed)*1.4f));
    if(yaw!=0){
        turnAssembly(r,r.pivot,yaw);
        if(voyage.active&&subBlocked(r)){
            turnAssembly(r,r.pivot,-yaw);
            r.yawRate=0;
        }else if(!turretView(w))w.yaw+=yaw;
    }
    r.v=tiller.q()*front*speed+up*r.v.y+tiller.q()*right*(slip*(1-4.f*dt));
    for(int id:r.hulls){
        auto& b=parts[id];
        b.steering+=(rudder-b.steering)*.15f;
        b.pressure=0;
        b.spinRate=b.on?gas*32+vertical*7:0;
        b.spin=std::remainder(b.spin+dt*b.spinRate,tau);
    }
    keel.pitch+=(std::clamp(r.v.y*1.25f,-6.f,6.f)-keel.pitch)*.08f;
    keel.bank+=(-yaw*4.f-keel.bank)*.11f;
}

// Check each oriented component against solid voxels, including the half
// steps of a beach. Test one axis at a time so a hull can slide along a wall.
bool subBlocked(const Rigid& r)const{
    for(int id:r.ids){
        auto& b=parts[id];
        V u=b.q()*right,v=b.q()*front,h=b.half()-one*.005f;
        V center=b.center();
        if(seating(id)){h.y+=.67f;center.y+=.67f;}
        V ext=absv(u)*h.x+absv(v)*h.z+up*h.y;
        auto lo=Voyage::gridAt(center-ext),hi=Voyage::gridAt(center+ext);
        for(int x=lo.x;x<=hi.x;++x)for(int z=lo.z;z<=hi.z;++z)for(int y=lo.y;y<=hi.y;++y){
            Cell at{x,y,z};
            if(!voyage.block(at))continue;
            bool hit=false;
            Voyage::cuts(at,voyage.maskAt(at),[&](Voyage::Cut cut){
                V d=center-cut.center,e=cut.half;
                V gap=absv(d)-ext-e;
                if(gap.x>=0||gap.y>=0||gap.z>=0)return;
                if(fabsf(dot(d,u))>=h.x+dot(e,absv(u))||fabsf(dot(d,v))>=h.z+dot(e,absv(v)))return;
                hit=true;
            });
            if(hit)return true;
        }
    }
    return false;
}

void subInstruments(J& s,int hull)const{
    auto& b=parts[hull];
    float depth=s.num("subDepth"),gap=s.num("subClearance");
    bool wet=s.yes("afloat"),powered=b.on;
    string status="심도 유지";
    int accent=0;
    if(!wet){status="물 밖";accent=2;}
    else if(s.num("vehicleMass")>s.num("buoyancy")){status="과적 · 침하";accent=2;}
    else if(!powered){status=depth>1.5f?"비상 부상":"시동 꺼짐";accent=depth>1.5f?2:3;}
    else if(s.num("chargePercent")<8){status="전력 부족";accent=2;}
    else if(gap<=1.f&&b.v.y<=.05f){status="해저 근접";accent=1;}
    else if(b.v.y<-.24f)status="잠항";
    else if(b.v.y>.24f)status="부상";
    else if(depth<1.5f)status="수면 항해";
    if(passenger())status="동승 · "+status;
    auto metres=[](float x){return std::to_string(int(roundf(x)))+"m";};
    s["driveMode"]="sub";
    s["driveStatus"]=status;
    s["driveExtra"]="깊이 "+metres(depth)+" · 바닥 "+metres(gap);
    s["driveLoad"]=sat(depth/64.f);
    s["driveAccent"]=accent;
}
