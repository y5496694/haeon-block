// The two terminal pads share a clock, corridor and obstruction scan.
// A passenger keeps a seat through a diversion. +/-1 reserves, +/-2 flies,
// +/-3 returns from a closed landing pad. The sign gives the current leg.
static constexpr int portCycle=900,portWait=300;
int skyTrip=0,skySeat=0,landAt=0;
bool onShuttle()const{return abs(skyTrip)>=2;}
int airTime()const{return voyage.clock%portCycle;}

struct SkyCorridor {
    int stamp=-1,revision=-1,count=-1,closed=0;
    float low=6,high=78,cruise=112;
};
mutable SkyCorridor corridor;

const SkyCorridor& flightPath()const{
    auto& line=corridor;
    if(line.stamp==voyage.clock&&line.revision==voyage.revision&&line.count==size())return line;
    line={};line.stamp=voyage.clock;line.revision=voyage.revision;line.count=size();
    V ground=voyage.skyPort(false),roof=voyage.skyPort(true),mid=(ground+roof)*.5f;
    // Both shafts stay vertical until the folded fans clear the surrounding
    // towers. A blocked pad becomes a holding point above the obstruction.
    auto check=[&](V p,V e){
        float top=p.y+e.y;
        if(top<=ground.y+.04f||p.y-e.y>122||fabsf(p.x-mid.x)>19+e.x||fabsf(p.z-mid.z)>42+e.z)return;
        auto shaft=[&](V pad,int bit,float& hover){
            if(top<=pad.y+.04f)return;
            float x=fabsf(p.x-pad.x)-e.x,z=fabsf(p.z-pad.z)-e.z;
            bool hull=x<2.36f&&z<5.6f;
            bool rotors=x<8.2f&&z<4.1f&&top>pad.y+4;
            if(!hull&&!rotors)return;
            hover=std::max(hover,std::max(top+3,pad.y+10));
            line.closed|=bit;
        };
        shaft(ground,1,line.low);
        shaft(roof,2,line.high);
        line.cruise=std::max(line.cruise,top+6);
    };
    for(auto& b:parts){
        if(!b.alive||b.orbit||fabsf(b.p.x-mid.x)>60||fabsf(b.p.z-mid.z)>84)continue;
        Q q=b.tilt()*b.q();
        V center=b.visualPoint(b.center());
        V x=absv(q*right),y=absv(q*up),z=absv(q*front);
        b.solids([&](V offset,V half){check(center+q*offset,x*half.x+y*half.y+z*half.z);});
    }
    // The original pads and their shafts are clear by construction. Read
    // actual additions, including cut cells and unloaded destination chunks.
    for(V pad:{ground,roof}){
        auto lo=Voyage::gridAt(pad-V{10,0,8}),hi=Voyage::gridAt(pad+V{10,0,8});
        auto a=Voyage::key(lo.x,lo.z),b=Voyage::key(hi.x,hi.z);
        for(int x=a.first;x<=b.first;++x)for(int z=a.second;z<=b.second;++z){
            auto it=voyage.edits.find({x,z});
            if(it==voyage.edits.end())continue;
            auto& edits=it->second;
            for(auto j=edits.lower_bound(Voyage::addr(0,lo.y,0));j!=edits.end();++j){
                auto [n,value]=*j;
                if(!(value&255))continue;
                Voyage::Cell cell{x*16+(n&15),Voyage::base+n/256,z*16+((n>>4)&15)};
                Voyage::cuts(cell,value>>8,[&](Voyage::Cut c){check(c.center,c.half);});
            }
        }
        // Allow local damage, but require at least one support below each skid.
        for(float side:{-1.f,1.f}){
            bool support=false;
            for(float end:{-1.f,1.f}){
                V p=pad+V{side*1.53f,-.12f,end*2.48f};
                auto c=Voyage::gridAt(p);
                auto it=voyage.edits.find(Voyage::key(c.x,c.z));
                if(it==voyage.edits.end()){support=true;break;}
                auto tile=it->second.find(Voyage::addr(c.x,c.y,c.z));
                if(tile==it->second.end()||((tile->second&255)&&
                   (!(tile->second>>8)||((tile->second>>8)&Voyage::bitAt(p))))){support=true;break;}
            }
            if(!support){
                bool high=pad.y>50;
                line.closed|=high?2:1;
                float& hover=high?line.high:line.low;
                hover=std::max(hover,pad.y+10);
            }
        }
    }
    return line;
}
static string flightNotice(int blocked){
    return blocked==1?"지상 헬기장 장애물 · 바닥과 상공 확인":
           blocked==2?"공중 헬기장 장애물 · 바닥과 상공 확인":"헬기장 두 곳 모두 운항 중지";
}

struct Shuttle {
    V p;
    float yaw,tilt,bank;
    Q rotation()const{return Q::euler({tilt,yaw,bank});}
};
Shuttle airTaxi(int direction)const{
    const auto& path=flightPath();
    float t=sat((airTime()-portWait)/float(portCycle-portWait));
    float u=direction>0?t:1-t;
    float fly=smooth((u-.36f)/.42f);
    V p=mix(voyage.skyPort(false),voyage.skyPort(true),fly);
    // Obstructions below an airborne vehicle must not move it or its camera.
    p.y=6+(path.cruise-6)*smooth(u/.36f)-(path.cruise-78)*smooth((u-.78f)/.22f);
    p.y=std::max(p.y,u<.5f?path.low:path.high);
    float bend=smooth((u-.36f)/.13f)*smooth((.78f-u)/.17f);
    p.x+=direction*11.5f*bend;
    // Turn above the roofs. No rotating nose sweeps through waiting players
    // or neighbouring low cargo on the platform during boarding.
    float yaw=(direction*voyage.skyAxis<0?0.f:180.f)+180*smooth((t-.46f)/.16f);
    return {p,yaw,4.5f*bend,direction*5.f*bend*cosf(fly*pi)};
}
V cabin(int dir,int seat)const{
    auto flight=airTaxi(dir);
    return flight.p+flight.rotation()*V{seat&1?.86f:-.86f,1.17f,(seat/2-1.5f)*1.17f};
}
int terminal(const World& w)const{
    if(!voyage.active||!voyage.skyAxis||driver>=0||rowing>=0||grip>=0||swimming||onShuttle())return 0;
    for(int dir:{1,-1}){
        V p=w.player.feet-voyage.skyPort(dir<0);
        if(fabsf(p.y)<1.6f&&flat(p).sq()<6.6f*6.6f)return dir;
    }
    return 0;
}
bool openArrival(const World& w,V p)const{
    if(!voxelSolid(p-up*.1f))return false;
    if(fight)for(auto* peer:fight->actors)if(peer!=&w){
        V d=peer->player.feet-p;
        if(fabsf(d.y)<fullHeight&&flat(d).sq()<1.35f*1.35f)return false;
    }
    Character h=w.player;h.feet=p;h.height=fullHeight;
    return clearArrival(h);
}
V shuttleLanding(const World& w,int dir,int seat)const{
    V hub=voyage.skyPort(dir>0);
    for(int i=0;i<8;++i){
        int slot=(seat+i)%8;
        V p=hub+V{slot&1?4.f:-4.f,0,(slot/2-1.5f)*1.86f};
        if(openArrival(w,p))return p;
    }
    for(int i=3;i<=9;++i)for(int dx=-i;dx<=i;++dx)for(int dz=-i;dz<=i;++dz){
        if(std::max(abs(dx),abs(dz))!=i)continue;
        V p=hub+V{dx*2.f,0,dz*2.f};
        if(openArrival(w,p))return p;
    }
    return hub;
}
void disembark(World& w,int destination){
    auto& h=w.player;
    h.feet=shuttleLanding(w,destination,skySeat);
    h.grounded=true;h.velocity=knock=inheritedMotion={};stand(w);
    w.yaw=destination*voyage.skyAxis<0?0.f:180.f;w.pitch=-10;
    skyTrip=landAt=0;skySeat=0;cameraReach=1;
    voyage.pos=h.feet;
    protectArrival(w,true);
    switchHeld=true;
}
int freeCabin(const World& w,int dir,int preferred=0)const{
    bool occupied[8]{};
    if(fight)for(auto* guest:fight->actors){
        auto& other=*guest->yard;
        if(guest!=&w&&dir*other.skyTrip>0)occupied[other.skySeat]=true;
    }
    for(int i=0;i<8;++i)if(!occupied[(preferred+i)%8])return (preferred+i)%8;
    return -1;
}
bool takeShuttle(World& w){
    if(onShuttle()){
        if(airTime()>=portWait||voyage.clock>=landAt)return false;
        if(abs(skyTrip)==3&&(flightPath().closed&(skyTrip>0?1:2)))return true;
        disembark(w,skyTrip>0?-1:1);
        note(w,"탑승을 취소했습니다");return true;
    }
    int dir=terminal(w);
    if(!dir)return false;
    switchHeld=true;
    if(skyTrip){skyTrip=0;note(w,"탑승 예약 취소");return true;}
    if(int closed=flightPath().closed){note(w,flightNotice(closed),"deny");return true;}
    int seat=freeCabin(w,dir);
    if(seat<0){note(w,"이번 헬기는 만석입니다","deny");return true;}
    skySeat=seat;skyTrip=dir;
    if(airTime()<portWait)boardShuttle(w);
    else note(w,"탑승 예약  ·  승강장에서 기다려 주세요");
    return true;
}
void boardShuttle(World& w){
    skyTrip*=2;
    landAt=voyage.clock+(portCycle-airTime());
    int dir=skyTrip>0?1:-1;
    w.player.feet=cabin(dir,skySeat);w.player.grounded=false;
    w.player.velocity=knock=inheritedMotion={};
    w.yaw=dir*voyage.skyAxis<0?0.f:180.f;w.pitch=-16.f;
    standingBlock=standingSeat=pushing=-1;
    batFrames=0;stand(w);zoom=0;cameraReach=1;terraceTime=0;terraceOffset=0;
    voyage.pos=w.player.feet;
    note(w,dir>0?voyage.skyName()+"행 헬기에 탑승했습니다":"지상행 헬기에 탑승했습니다","click");
}
void moveShuttle(World& w){
    const int blocked=flightPath().closed;
    if(!onShuttle()){
        if(!skyTrip)return;
        if(blocked){skyTrip=0;note(w,flightNotice(blocked),"deny");return;}
        if(skyTrip!=terminal(w)||bagOpen||quests.open||tale.scene){skyTrip=0;return;}
        if(airTime()<portWait)boardShuttle(w);
        return;
    }
    auto& h=w.player;
    int dir=skyTrip>0?1:-1;
    bool diverted=abs(skyTrip)==3;
    if(voyage.clock>=landAt||landAt-voyage.clock>portCycle){
        bool unsafe=blocked&(dir>0?2:1);
        // If construction closes the destination in flight, stay with the
        // same physical shuttle through its turnaround and fly back safely.
        int seat=freeCabin(w,-dir,skySeat);
        if(unsafe&&!diverted&&blocked!=3&&seat>=0&&airTime()<portWait){
            skyTrip=-3*dir;dir=-dir;skySeat=seat;
            landAt=voyage.clock+(portCycle-airTime());
            note(w,"착륙 불가 · 탑승한 헬기로 복귀합니다","deny");
        }else{
            disembark(w,dir);
            if(dir<0&&!diverted&&!unsafe)creditJob(SkyFerry);
            if(unsafe)note(w,"비상 하차 · 가까운 안전 지점에 내렸습니다","deny");
            else if(diverted)note(w,"출발 헬기장으로 돌아왔습니다","click");
            else note(w,dir>0?voyage.skyName()+" 도착  ·  중앙대로를 따라 광장으로":"지상 도착","click");
            return;
        }
    }else if(blocked&&!diverted&&airTime()<=portWait){
        disembark(w,-dir);
        note(w,flightNotice(blocked),"deny");return;
    }
    V next=cabin(dir,skySeat);
    h.velocity=(next-h.feet)/dt;
    if(h.velocity.sq()>60*60)h.velocity={};
    h.feet=next;h.grounded=false;
    knock=inheritedMotion={};
    standingBlock=standingSeat=pushing=-1;
    stand(w);zoom=0;
}
void shuttleInfo(const World& w,J& s)const{
    int dir=skyTrip?(skyTrip>0?1:-1):terminal(w);
    bool high=voyage.active&&voyage.overSkyDeck(w.player.feet);
    s["skyCity"]=high?voyage.skyName():"";s["skyRide"]=onShuttle();
    s["skyPort"]=dir;s["skySeat"]=skyTrip?skySeat+1:0;s["skySeconds"]=0;
    if(!dir||tale.scene)return;
    int phase=airTime();
    string name=dir>0?voyage.skyName()+"행":"지상행";
    bool gate=phase<portWait;
    int seconds=((gate?portWait:portCycle)-phase+59)/60;
    string eta=std::to_string(seconds)+"초";
    s["skySeconds"]=seconds;
    int blocked=flightPath().closed;
    string height=std::to_string(int(roundf(w.player.feet.y-1.17f)))+"m";
    s["talkAvailable"]=!onShuttle()||gate;
    if(!onShuttle()&&blocked){
        s["townAction"]=flightNotice(blocked);s["talkAvailable"]=false;
    }else if(onShuttle()&&abs(skyTrip)==3){
        s["townAction"]=name+" 복귀  ·  "+(gate?"출발 ":"도착 ")+eta;
        s["talkAvailable"]=gate&&!(blocked&(dir>0?1:2));
    }else if(onShuttle()&&(blocked&(dir>0?2:1))){
        s["townAction"]="착륙장 막힘  ·  복귀 예정";
    }else if(onShuttle())s["townAction"]=name+(gate?"  ·  출발 "+eta+"  E 하차":"  ·  "+height+"  ·  도착 "+eta);
    else if(skyTrip)s["townAction"]="E 예약 취소  ·  도착 "+eta;
    else s["townAction"]="E "+name+(gate?" 탑승  ·  "+eta:" 예약  ·  "+eta);
}
