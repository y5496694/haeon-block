// All positions here are local to a physical 8 m straight, 8 m crossing,
// or a quarter circle of radius 8 in a 10 x 10 track bed. Ports touch at
// the slab edge. The same centerline drives placement, motion and the map.
static bool railway(int k){return k==Rail||k==BendRail||k==CrossRail;}
static int railLanes(int k){return k==CrossRail?2:1;}
static constexpr float trainLimit=25.f,curveLimit=8.f,bendRadius=8.f;
static float railLength(int k){return k==BendRail?bendRadius*tau*.25f:8.f;}
struct RailPose {V p;float yaw;};
static RailPose localRail(int k,int lane,float step){
    if(k==BendRail){
        float t=step/bendRadius;
        if(step<=0)return {{-3,0,5},0};
        if(step>=railLength(k))return {{5,0,-3},-90};
        return {{5-bendRadius*cosf(t),0,5-bendRadius*sinf(t)},-t/rad};
    }
    if(lane)return {{step-4,0,0},-90};
    return {{0,0,4-step},0};
}
struct RailLeg {int id=-1,lane=0;bool inverted=false;};
RailPose onTrack(RailLeg leg,float at)const{
    const auto& b=parts[leg.id];
    auto pt=localRail(b.type,leg.lane,leg.inverted?railLength(b.type)-at:at);
    return {b.p+up*b.spec().h+b.q()*pt.p,std::remainder(b.yaw+pt.yaw+(leg.inverted?180.f:0.f),360.f)};
}
// Choose the nearest exit, including either axis of a diamond crossing.
// Holding a whole train offsets the anchor by the same rigid transform.
void dockRail(int kind,V& at,float& heading,int heldBase=-1)const{
    const auto& track=parts[aim];
    RailLeg exit;
    float length=railLength(track.type),best=1.e8f;
    for(int lane=0;lane<railLanes(track.type);++lane)for(bool flip:{false,true}){
        RailLeg leg{aim,lane,flip};
        float d=(onTrack(leg,length).p-point).sq();
        if(d<best){exit=leg;best=d;}
    }
    bool flip=std::abs(int(roundf(turn/90)))%2;
    if(kind==Locomotive){
        auto berth=onTrack({aim,exit.lane,false},length*.5f);
        heading=std::remainder(berth.yaw+(flip?180.f:0.f),360.f);
        at=berth.p;
    }else{
        auto port=onTrack(exit,length);
        bool reverse=kind==BendRail&&flip;
        auto inlet=localRail(kind,0,reverse?railLength(kind):0);
        heading=std::remainder(port.yaw-inlet.yaw-(reverse?180.f:0.f),360.f);
        at=port.p-up*track.spec().h-Q::axis(up,heading*rad)*inlet.p;
    }
    if(heldBase<0)return;
    const Part& anchor=parts[heldBase];
    Q rotate=Q::axis(up,(heading-anchor.yaw)*rad);
    at+=rotate*(parts[grip].p-anchor.p);
    heading=std::remainder(heading+parts[grip].yaw-anchor.yaw,360.f);
}
struct RailRoute{
    RailLeg current,next;
    float at=0,remaining=0,bend=1000;
    int direction=0;
    bool crossing=false,blocked=false;
};
struct RailWindow{
    bool aligned=false;
    RailRoute ahead,behind;
};
RailPose advanceRail(const RailRoute& route,float travel)const{
    float dist=route.at+travel,length=railLength(parts[route.current.id].type);
    if(dist>length&&route.next.id>=0)return onTrack(route.next,dist-length);
    return onTrack(route.current,std::min(length,dist));
}
RailLeg connectedTrack(RailLeg from,const vector<int>& local)const{
    auto exit=onTrack(from,railLength(parts[from.id].type));
    for(int i:local){
        const auto& b=parts[i];
        if(i==from.id||(b.p-exit.p).sq()>37.f)continue;
        for(int lane=0;lane<railLanes(b.type);++lane)for(bool flip:{false,true}){
            RailLeg leg{i,lane,flip};
            auto entry=onTrack(leg,0);
            if((exit.p-entry.p).sq()<.0025f&&fabsf(std::remainder(exit.yaw-entry.yaw,360.f))<.25f)return leg;
        }
    }
    return {};
}
// Check only the braking horizon, and only against other solid assemblies.
// Foot traffic, falling debris and sudden impacts still use the contact solver.
RailRoute readRoute(RailLeg current,float at,const vector<int>& local,const vector<int>& obstacles)const{
    RailRoute route;
    route.current=current;
    route.at=at;
    float start=-at;
    Part gauge;
    gauge.type=Locomotive;
    for(int hop=0;hop<=7;++hop){
        const auto& tile=parts[current.id];
        float length=railLength(tile.type);
        if(tile.type==BendRail&&!route.direction){
            route.bend=std::max(0.f,start);
            route.direction=current.inverted?-1:1;
        }
        if(tile.type==CrossRail&&start<8)route.crossing=true;
        if(!obstacles.empty()&&start<30){
            // Sample swept vehicle centers along the actual arc. The leading
            // buffer can meet a wall before the pivot reaches its tile.
            for(float ahead=std::max(start,.35f);ahead<start+length&&ahead<30;ahead+=.8f){
                auto sample=onTrack(current,ahead-start);
                gauge.p=sample.p;
                gauge.yaw=sample.yaw;
                for(int j:obstacles){
                    const auto& other=parts[j];
                    if((gauge.p-other.p).sq()>150.f)continue;
                    V n;
                    if(overlap(gauge,other,n)>.01f){
                        route.remaining=std::max(0.f,ahead-.94f);
                        route.blocked=true;
                        return route;
                    }
                }
            }
        }
        start+=length;
        if(hop==7)break;
        auto next=connectedTrack(current,local);
        if(next.id<0)break;
        if(!hop)route.next=next;
        current=next;
    }
    route.remaining=std::max(0.f,start-4);
    return route;
}
RailWindow railWindow(int train,Groups& group)const{
    const auto& engine=parts[train];
    RailWindow result;
    vector<int> local,obstacles;
    RailLeg nearest;
    float at=0,best=.25f*.25f;
    for(int i=0;i<size();++i){
        const Part& track=parts[i];
        if(!track.alive||carrying(i))continue;
        V d=engine.p-track.p;
        if(!railway(track.type)){
            if(d.sq()<42*42&&d.y<track.spec().h-.025f&&d.y>-.01f-engine.spec().h&&
               track.v.sq()<.16f&&!group.same(train,i))obstacles.push_back(i);
            continue;
        }
        if(fabsf(d.y-track.spec().h)>.075f||d.sq()>74*74||track.v.sq()>.16f)continue;
        local.push_back(i);
        if(d.sq()>39)continue;
        V p=track.q().inverse()*d;
        float length=railLength(track.type);
        for(int lane=0;lane<railLanes(track.type);++lane){
            float along=track.type==BendRail?bendRadius*atan2f(5-p.z,5-p.x):lane?4+p.x:4-p.z;
            if(along<-.025f||along>length+.025f)continue;
            along=std::clamp(along,0.f,length);
            auto sample=localRail(track.type,lane,along);
            float yaw=std::remainder(engine.yaw-track.yaw-sample.yaw,360.f);
            float diff=std::remainder(yaw,180.f);
            if(fabsf(diff)>3.f)continue;
            float score=flat(p-sample.p).sq()+diff*diff*.002f;
            if(score>=best)continue;
            best=score;
            nearest={i,lane,fabsf(yaw)>90};
            at=nearest.inverted?length-along:along;
        }
    }
    if(nearest.id<0)return result;
    result.aligned=true;
    result.ahead=readRoute(nearest,at,local,obstacles);
    nearest.inverted=!nearest.inverted;
    result.behind=readRoute(nearest,railLength(parts[nearest.id].type)-at,local,obstacles);
    return result;
}
void driveTrain(World& w,Rigid& r,Groups& group,bool piloted,const Input& input){
    Part& engine=parts[r.train];
    auto line=railWindow(r.train,group);
    engine.pressure=0;
    if(!line.aligned||fabsf(r.v.y)>2.f){engine.steering=0;return;}
    auto base=advanceRail(line.ahead,0);
    r.rolling=true;
    r.pivot=engine.p;
    r.roadLevel=base.p.y;
    bool parking=!piloted||!engine.on;
    bool brake=parking||input.jump;
    float throttle=brake?0.f:std::clamp(input.forward,-1.f,1.f);
    float velocity=dot(r.v,engine.q()*front);
    float pull=std::clamp(460.f/r.mass,2.5f,13.f);
    if(throttle*velocity<-.01f)brake=true;
    if(brake||fabsf(throttle)<.01f){
        float delta=(brake?23.f:2.4f)*dt;
        velocity-=std::clamp(velocity,-delta,delta);
    }else velocity+=pull*throttle*dt;
    bool reverse=velocity<0;
    const RailRoute& route=reverse?line.behind:line.ahead;
    // Limit speed on entry as well as in the curve, in either direction.
    constexpr float decel=13.f;
    float remaining=route.remaining;
    float cap=std::min(trainLimit,sqrtf(2*decel*remaining+decel*decel*dt*dt)-decel*dt);
    cap=std::min(cap,sqrtf(curveLimit*curveLimit+2*decel*std::max(0.f,route.bend-curveLimit*dt)));
    if(cap<trainLimit&&fabsf(velocity)>cap+.001f)brake=true;
    velocity=std::clamp(velocity,-cap,cap);
    if(remaining<.025f&&fabsf(velocity)>.01f&&remaining<fabsf(velocity)*dt+.002f)velocity=std::copysign(remaining/dt,velocity);
    engine.pressure=brake?1.f:0.f;
    engine.spinRate=velocity/.51f;
    engine.spin=std::remainder(engine.spin+engine.spinRate*dt,tau);
    float lean=line.ahead.bend<=.001f?float(line.ahead.direction):0;
    engine.steering+=(lean-engine.steering)*.18f;
    auto dest=advanceRail(route,fabsf(velocity)*dt);
    float turn=std::remainder(dest.yaw+(reverse?180.f:0.f)-engine.yaw,360.f);
    if(fabsf(turn)>.0001f){
        turnAssembly(r,engine.p,turn);
        if(piloted&&!turretView(w))w.yaw=std::remainder(w.yaw+turn,360.f);
        r.v=(dest.p-engine.p)/dt;
    }else{
        // Avoid quantizing speed by taking a difference of two large positions
        // on a long straight. Keep the mechanical alignment at every join.
        V error=base.p-engine.p;
        if(error.sq()<1.e-10f)error={};
        r.v=engine.q()*front*velocity+error/dt;
    }
}
void railInstruments(J& s,int train,Groups& group)const{
    const Part& engine=parts[train];
    auto line=railWindow(train,group);
    float speed=dot(engine.v,engine.q()*front);
    bool reverse=speed<-.01f;
    const auto& route=reverse?line.behind:line.ahead;
    float left=route.remaining;
    bool end=left<.03f,obstacle=route.blocked&&left<27;
    bool bend=route.bend<18.f&&route.bend<=left;
    s["onRail"]=line.aligned;
    s["railAhead"]=line.ahead.remaining;
    s["railBehind"]=line.behind.remaining;
    s["railCurve"]=bend?route.direction:0;
    s["railCrossing"]=route.crossing;
    s["railBlocked"]=obstacle;
    s["topSpeed"]=trainLimit;
    s["brakePressure"]=engine.pressure;
    s["driveMode"]="train";
    s["driveStatus"]=!line.aligned?"선로 이탈":!s.yes("circuit")?"배선 확인":!engine.on?"전동 열차 · 정지":
        obstacle?"선로 장애물":end&&line.behind.remaining<.03f?"선로 연장 필요":end?"종점 · 후진 가능":
        bend?(route.direction>0?"우회전 구간":"좌회전 구간"):route.crossing?"교차로 · 직진":
        engine.pressure>.1f?"열차 제동":reverse?"열차 후진":speed>.01f?"열차 전진":"전동 열차 · 대기";
    s["driveExtra"]=!line.aligned?"차체를 선로에 놓기":!s.yes("circuit")?"제어석 · 배터리 · 열차":!engine.on?"E  시동":
        obstacle?(end?"장애물 제거 필요":"안전 거리 자동 제동"):
        line.ahead.remaining<.03f&&line.behind.remaining<.03f?"선로 끝에 이어 놓기":!reverse&&end?"S  후진":
        bend?string(reverse?"후진":"전진")+" · 곡선 자동 감속":
        left>46.f?(reverse?"후방 선로  46 m+":"전방 선로  46 m+"):string(reverse?"후방 ":"전방 ")+std::to_string(int(ceilf(left)))+" m · 종점까지";
    s["driveLoad"]=sat(fabsf(speed)/trainLimit);
    s["driveAccent"]=!line.aligned||obstacle?2:!engine.on?3:end||engine.pressure>.1f?1:0;
}
