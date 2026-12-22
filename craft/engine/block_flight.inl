// The engine switch and destination selection share E. Keep a long press
// for leaving the control seat and a short press for the highlighted body.
static V flightRay(const World& w){
    return Q::euler({std::clamp(w.pitch,-89.f,89.f),w.yaw,0})*front;
}
static float azimuth(V u){return atan2f(-u.x,-u.z)/rad;}
static float elevation(V u){return asinf(std::clamp(u.y,-1.f,1.f))/rad;}
static float steerToward(float start,float end,float rate){
    return std::remainder(start+std::clamp(std::remainder(end-start,360.f),-rate*dt,rate*dt),360.f);
}
bool requestDock(World& w,bool freighter=false){
    if(!voyage.active||voyage.zone()!=0||!live(driver)||!w.state.yes("space")||dragon.phase||mountAiming())return false;
    auto g=groups();
    for(int j=0;j<size();++j){
        auto& wing=parts[j];
        if(!live(j)||!spaceCore(wing.type)||!wing.orbit||!g.same(driver,j))continue;
        auto& nav=wing.nav;
        int id=nav.nearest();
        if(nav.course>=0)return false;
        if(nav.approach>=0){
            if(!passenger()){nav.clear();note(w,"도킹 접근 취소");}
            return false;
        }
        if(nav.portDelta(id).len()<=dockRange&&wing.v.sq()<=18*18){
            shuttle(w,bodyCount+id,freighter);
            return true;
        }
        if(passenger()||!parts[driver].on)return false;
        if(nav.altitude(id)>15800||nav.altitude(id)<escapeHeight-2){
            note(w,"행성 성층권에서 도킹할 수 있습니다","deny");return false;
        }
        nav.clear();nav.approach=id;
        nav.boost=std::min(cruiseLimit,wing.v.len());
        note(w,string(portName(id))+" 자동 접근  ·  F 취소","click");
        return false;
    }
    return false;
}
bool toggleRoute(World& w){
    if(!live(driver)||!w.state.yes("space")||mountAiming())return false;
    auto g=groups();
    for(int i=0;i<size();++i)if(live(i)&&spaceCore(parts[i].type)&&parts[i].orbit&&g.same(i,driver)){
        auto& nav=parts[i].nav;
        if(nav.approach>=0)return true;
        if(nav.course>=0){nav.clear();note(w,"항로 취소 · 자유 비행");return true;}
        if(!parts[driver].on)return false;
        int id=nav.aim(flightRay(w));
        if(id<0)return false;
        if(nav.altitude(id)<=arrivalHeight+100){
            note(w,id==0?"테라를 향해 비행하면 대기권으로 진입합니다":"이미 이 행성의 성층권입니다");
            return true;
        }
        nav.clear();nav.course=id;
        note(w,string(planets[id].name)+" 항로 지정 · W 가속");
        return true;
    }
    return false;
}
// Orbit is virtual. Translate the whole ship together to a clear pad in
// the same yard, retaining the cargo, wiring, fuel and damage.
bool returnToYard(World& w,Rigid& r){
    V origin=parts[r.wing].p;
    for(int slot=0;slot<48;++slot){
        V offset=V{-32.f-19.f*(slot%8),.03f,-35.f-18.f*(slot/8)}-V{origin.x,r.minY,origin.z};
        bool clear=true;
        for(int id:r.ids){
            Part test=parts[id];test.p+=offset;
            if(blocked(test,id)){clear=false;break;}
        }
        if(!clear)continue;
        for(int id:r.ids){
            auto& b=parts[id];
            b.p+=offset;b.v={};b.on=false;b.rpm=b.spinRate=b.pitch=b.bank=0;
            b.orbit=false;b.nav=Navigation{};b.hoverHeight=-1;b.pivot={};b.frameAnchor=-1;
        }
        r.v={};r.pivot+=offset;r.minY=.03f;
        if(live(driver)){w.pitch=-14;w.yaw=parts[driver].yaw;}
        note(w,"창의 모드 · 착륙장에 도착했습니다");
        return true;
    }
    note(w,"착륙 공간을 찾지 못했습니다","deny");
    return false;
}
void flyJet(World& w,Rigid& r,bool piloted,const Input& in){
    auto& wing=parts[r.wing];
    for(int i:r.ids)if(!parts[i].failed&&(r.gear==AirGear?parts[i].type==Airfoil:spaceCore(parts[i].type)))r.pivot+=parts[i].p;
    r.pivot=r.pivot/float(r.wings);
    bool orbit=wing.orbit;
    if(orbit&&!voyage.active&&piloted&&std::find(in.buttons.begin(),in.buttons.end(),"F")!=in.buttons.end()){
        returnToYard(w,r);
        return;
    }
    auto& nav=wing.nav;
    float altitude=r.pivot.y;
    bool active=r.controller>=0&&r.jets>0;
    if(!active||!piloted)nav.clear();
    bool transfer=orbit&&nav.course>=0&&nav.charge==chargeTicks;
    bool docking=orbit&&nav.approach>=0;
    float throttle=active&&piloted?(transfer||docking?1.f:in.forward):0;
    for(int i:r.ids)if(parts[i].type==Jet){
        auto& motor=parts[i];
        float target=motor.on?(throttle>0?.22f+.78f*throttle:.08f):0.f;
        motor.rpm+=std::clamp(target-motor.rpm,-dt*2.8f,dt*2.35f);
        motor.spin=std::remainder(motor.spin+motor.rpm*dt*55,tau);
    }
    float speed=r.v.len();
    bool runway=!orbit&&r.minY<road(wing.p)+.24f;
    float authority=active&&piloted?sat(.65f+speed/22.f):0.f;
    float pitchInput=piloted?float(in.jump)-float(in.sprint):0;
    float turn=piloted?-in.side*(orbit?74.f:58.f)*authority*dt:0.f;
    float pitch=wing.pitch;
    bool guided=docking||(orbit&&nav.course>=0&&(transfer||throttle>.05f));
    V dockVelocity{};
    V bearing=docking?nav.rendezvous(dockVelocity):guided?nav.relative(nav.course).unit():front;
    if(guided){
        turn=std::remainder(steerToward(wing.yaw,azimuth(bearing),80)-wing.yaw,360.f);
        pitch=steerToward(pitch,elevation(bearing),64);
    }else{
        if(orbit||speed>1.5f||!runway)pitch+=pitchInput*dt*(orbit?54.f:56.f)*authority;
        if((piloted&&in.push)||(runway&&speed<1.5f)||(!active&&!orbit))
            pitch+=std::clamp(-pitch,-dt*53.f,dt*53.f);
    }
    turnAssembly(r,r.pivot,turn);
    if(runway)pitch=std::max(0.f,pitch);
    pitch=std::clamp(pitch,orbit?-89.f:-82.f,orbit?89.f:82.f);
    wing.pitch=pitch;
    wing.bank+=((guided?std::clamp(turn*14.f,-20.f,20.f):piloted?-32.f*in.side*authority:0)-wing.bank)*.073f;
    V heading=(r.seat>=0?parts[r.seat]:wing).q()*Q::axis(right,pitch*rad)*front;
    float thrust=0;
    if(active&&throttle>0)for(int i:r.ids)if(parts[i].type==Jet&&parts[i].on)
        thrust+=parts[i].rpm*2250.f;
    float accel=thrust/std::max(1.f,r.mass);
    float lift=orbit?1.f:sat(speed*speed*float(r.wings)*.21f/std::max(1.f,r.mass));
    float loss=(orbit?0: .033f+speed*.0026f)+(throttle<0?-throttle*1.75f:0);
    speed=std::clamp(speed+(accel-speed*loss)*dt,0.f,orbit?cruiseLimit:112.f);
    V direction=r.v.len()>.05f?r.v.unit():heading;
    float correction=active?sat(dt*(orbit?2.4f:8.f+lift*2.f)):0;
    direction=mix(direction,heading,correction).unit();
    if(runway&&speed<7&&throttle>0)direction=flat(heading).unit();
    r.v=direction*speed;
    if(!orbit)r.v.y-=w.physics.gravity*dt*(1.f-lift*(active?1.f:.43f));
    if(runway&&throttle<=0&&speed<14)r.v*=.94f;
    if(voyage.orbital&&altitude>=190&&r.v.y>0)r.v.y=0;
    if(!orbit&&!voyage.orbital&&altitude+r.v.y*dt>=escapeHeight){
        if(r.gear!=AirGear&&active&&speed>=escapeSpeed&&r.v.y>=15.f){
            orbit=true;nav=Navigation{};
            if(piloted)note(w,"블록 테라 성층권 · 행성을 바라보고 E");
        }else if(r.v.y>0)r.v.y=std::min(r.v.y,std::max(0.f,(escapeHeight-.02f-altitude)/dt));
    }
    if(orbit){
        if(nav.course>=0&&!transfer){
            if(speed>=cruiseLimit-.05f&&throttle>=.98f){
                if(++nav.charge==chargeTicks){
                    nav.departure=std::max(0.f,nav.altitude(nav.course)-arrivalHeight);
                    nav.boost=cruiseLimit;
                    note(w,string(planets[nav.course].name)+" 고속 항행 시작");
                }
            }else nav.charge=0;
        }
        if(docking){
            r.v=dockVelocity;
            if(nav.approach<0)note(w,"도킹 준비 완료  ·  F 입항","click");
        }else if(transfer){
            // Integrate real remaining distance. Thrust ramps up, and braking
            // starts at a fixed distance from the destination's outer shell.
            int id=nav.course;
            float gap=nav.altitude(id)-arrivalHeight;
            nav.boost=std::min({transferSpeed,nav.boost+warpAcceleration*dt,approachSpeed+std::max(0.f,gap)*brakeRate});
            nav.advance(bearing,std::clamp(nav.boost*dt,0.f,std::max(0.f,gap)));
            r.v=bearing*cruiseLimit;
            if(gap<=nav.boost*dt+.02f){
                nav.clear();r.v={};
                note(w,string(planets[id].name)+" 성층권 도착 · 자유 비행");
            }
        }else nav.advance(r.v,dt);
        // Other worlds currently end at the stratosphere. Slide across the
        // inner flight limit while retaining the tangential part of velocity.
        for(int k=1;k<bodyCount;++k)if(float h=nav.altitude(k);h<escapeHeight){
            V radial=nav.relative(k).unit();
            nav.advance(radial,h-escapeHeight);
            r.v-=radial*std::max(0.f,dot(r.v,radial));
        }
        float h=nav.altitude(0);
        if(h<=cloudTop&&dot(r.v,nav.relative(0))>0){
            if(!voyage.active&&returnToYard(w,r))return;
            // Remap to the saved surface frame only inside the opaque layer.
            // A side-on approach to the sphere becomes a local downward dive.
            float radialSpeed=std::max(1.f,dot(r.v,nav.relative(0).unit()));
            float descent=std::clamp(asinf(sat(radialSpeed/std::max(1.f,r.v.len())))/rad,12.f,82.f);
            wing.pitch=pitch=-descent;
            r.v=(wing.q()*Q::axis(right,pitch*rad)*front)*std::min(112.f,r.v.len());
            float dy=h-r.pivot.y;
            for(int i:r.ids)parts[i].p.y+=dy;
            r.pivot.y=h;
            orbit=false;nav.clear();
            if(piloted)note(w,"블록 테라 · 대기권 재진입");
        }
    }
    for(int i:r.ids)if(spaceCore(parts[i].type)){
        parts[i].orbit=orbit;parts[i].nav=nav;
    }
    if(piloted&&!turretView(w)){
        if(guided){
            w.yaw=steerToward(w.yaw,azimuth(bearing),93);
            w.pitch=steerToward(w.pitch,elevation(bearing),72);
        }else{
            w.yaw=std::remainder(w.yaw+turn,360.f);
            if(!orbit&&r.v.y<0&&pitch<-28&&altitude>cloudBase&&altitude<cloudTop)
                w.pitch=steerToward(w.pitch,pitch*.8f-8,48);
            else if(pitchInput!=0||in.push)
                w.pitch=steerToward(w.pitch,orbit&&(pitch<0||dragon.open)?pitch:pitch*.7f-13,62);
        }
    }
}

static string distanceReadout(float metres){
    if(metres<1000)return std::to_string(std::max(0,int(roundf(metres))))+" m";
    return std::to_string(static_cast<long long>(std::round(metres/1000.)))+" km";
}
static string directionMark(V relative,const World& w){
    V u=relative.unit();
    float side=std::remainder(azimuth(u)-w.yaw,360.f),dy=elevation(u)-w.pitch;
    if(fabsf(side)>14.f&&fabsf(u.y)<.992f)return side<0?" →":" ←";
    if(fabsf(dy)>6.f)return dy>0?" ↑":" ↓";
    return " ·";
}
int orbitCore(int support,Groups& g)const{
    if(live(support))for(int j=0;j<size();++j)
        if(live(j)&&parts[j].orbit&&spaceCore(parts[j].type)&&g.same(support,j))return j;
    return -1;
}
void flightInfo(World& w,const Circuit& c,Groups& g)const{
    auto& s=w.state;
    bool seated=live(driver)&&live(c.wing);
    int core=seated?c.wing:orbitCore(live(driver)?driver:standingBlock,g);
    const Part* wing=live(core)?&parts[core]:nullptr;
    bool orbit=wing&&wing->orbit;
    float h=wing?(orbit?wing->nav.altitude(0):wing->p.y):0;
    float blend=smooth((h-cloudTop)/(escapeHeight-cloudTop));
    float cloud=seated?smooth((h-cloudBase)/(cloudThick-cloudBase))*(1.f-blend):0;
    s["jetFlight"]=seated;s["space"]=orbit;s["spaceBlend"]=blend;s["cloudDepth"]=cloud;
    s["jetPitch"]=seated?wing->pitch:0;
    s["jetCount"]=int(c.jets.size());s["reactorFuel"]=c.isotope;
    s["flightLabel"]="";s["navTitle"]="";s["navHint"]="";s["navTargets"]="";
    s["route"]=-1;s["focusPlanet"]=-1;s["warpFX"]=0;s["routeCharge"]=0;s["routeProgress"]=0;
    s["interplanetary"]=false;s["routeEta"]=0;
    s["dockState"]=0;s["dockLabel"]="";s["dockDistance"]=0;s["dockShip"]="";s["dockName"]="";
    if(voyage.orbital){
        // A pressurised district uses walkable local physics, with the
        // orbital renderer and its own planet fixed above the promenade.
        s["jetFlight"]=false;s["space"]=false;s["spaceBlend"]=1;s["cloudDepth"]=0;
        s["nearPlanet"]=voyage.planet;
        for(int i=0;i<bodyCount;++i){
            V d=i==voyage.planet?V{.19f,.51f,-1.f}:
                V{float(i%2?1:-1),.15f+.31f*(i/2),float(i<2?1:-1)};
            d=d.unit();
            s["planet"+std::to_string(i)]=A{d.x,d.y,d.z,i==voyage.planet?.47f:.046f+.013f*i};
        }
        return;
    }
    if(!seated&&!orbit)return;
    const auto& nav=wing->nav;
    int closest=orbit?nav.nearest():0;
    float altitude=orbit?nav.altitude(closest):h;
    s["altitude"]=altitude;
    s["nearPlanet"]=closest;
    s["flightSpeed"]=nav.boost>0?nav.boost:wing->v.len();
    bool entering=orbit?dot(nav.relative(0),wing->v)>0:wing->v.y<0;
    string stage="블록 테라  ·  대기권";
    if(orbit&&h>=escapeHeight-.1f)
        stage=altitude<24000?string(planets[closest].name)+"  ·  성층권":"행성 간 공간  ·  자유 비행";
    else if(h>cloudBase){
        stage=entering?"블록 테라  ·  대기권 재진입":"구름층  ·  3,600 m까지 상승";
        if(!entering&&h>=escapeHeight-110)stage="탈출 속력 45 m/s  ·  상승 15 m/s";
        else if(!entering&&blend>.05f)stage="블록 테라  ·  구름층 상단";
    }
    if(!seated)stage="우주선 갑판  ·  제어석에서 E 재탑승";
    else if(!c.spacecraft())stage="제트 · 배터리 · 핵융합 전원 확인";
    else if(passenger())stage+="  ·  동승 중";
    else if(!parts[driver].on)stage="E 시동  ·  W 가속  ·  Space 기수 상승";
    s["flightLabel"]=stage;
    if(blend<=0)return;
    Navigation prelaunch;
    prelaunch.y=h;
    auto& eye=orbit?nav:prelaunch;
    int focus=orbit&&!mountAiming()?eye.aim(flightRay(w)):-1;
    int id=nav.course;
    s["focusPlanet"]=focus;s["route"]=id;
    string scan;
    for(int i=0;i<bodyCount;++i){
        V v=eye.relative(i),n=v.unit();
        float d=std::max(v.len(),1.f);
        s["planet"+std::to_string(i)]=A{n.x,n.y,n.z,std::min(.97f,planets[i].radius/d)};
        if(!scan.empty())scan+="     ";
        scan+=string(planets[i].name)+directionMark(v,w);
    }
    s["navTargets"]=scan;
    if(!seated){s["navHint"]=stage;s["route"]=-1;s["focusPlanet"]=-1;return;}
    if(!orbit)return;
    if(!voyage.active)s["dockLabel"]="F  창의 모드 착륙장 귀환";
    if(voyage.active&&!voyage.zone()&&id<0&&!dragon.phase&&!mountAiming()&&
       altitude>=escapeHeight-2&&altitude<=15800){
        float distance=nav.portDelta(closest).len();
        bool guided=nav.approach>=0;
        bool docked=!guided&&distance<=dockRange&&wing->v.sq()<=18*18;
        int mode=docked?3:passenger()?4:guided?2:parts[driver].on?1:0;
        s["dockState"]=mode;s["dockDistance"]=distance;s["dockShip"]=wing->id;
        s["dockName"]=portName(closest);
        if(mode){
            string message=string(portName(closest))+"  "+distanceReadout(distance);
            string action=mode==1?"F 자동 접근":mode==2?"F 접근 취소":mode==3?"F 도시 도킹  ·  R 상선":"동승 중";
            s["dockLabel"]=message+"  ·  "+action;
            if((guided||docked)&&!passenger())s["flightLabel"]=guided?"정거장 자동 접근":"도킹 준비 완료";
        }
    }
    int show=id>=0?id:focus;
    if(show>=0){
        float gap=nav.altitude(show);
        bool local=gap<=arrivalHeight+100;
        string name=planets[show].name;
        s["navTitle"]=name+"    "+planets[show].terrain+"    "+distanceReadout(gap);
        if(id<0){
            s["navHint"]=!parts[driver].on?"E 시동":!local?"E  항로 지정":show==0?"테라를 향해 W 비행  ·  대기권 진입":(voyage.active&&!voyage.planet?"E  지상 전송  ·  우주선은 궤도 대기":"성층권  ·  자유 비행");
        }else{
            float distance=std::max(0.f,gap-arrivalHeight);
            float progress=nav.departure>0?sat(1-distance/nav.departure):0;
            bool cruise=nav.charge==chargeTicks;
            s["routeDistance"]=distance;
            s["interplanetary"]=cruise;
            s["routeCharge"]=nav.charge;
            s["routeProgress"]=cruise?progress:float(nav.charge)/chargeTicks;
            s["warpFX"]=cruise?smooth((nav.boost-cruiseLimit)/3800.f):0;
            s["navTitle"]=name+" 성층권까지   "+distanceReadout(distance);
            if(cruise){
                s["flightLabel"]="행성 간 고속 항행";
                int eta=transferSeconds(distance,nav.boost);
                s["routeEta"]=eta;
                string time=eta>=3600?"1시간 이상":eta>=60?std::to_string(eta/60)+"분 "+std::to_string(eta%60)+"초":std::to_string(eta)+"초";
                s["navHint"]=std::to_string(int(progress*100))+"%   ·   약 "+time+" 후 도착   ·   E 취소";
            }else{
                int left=(chargeTicks-nav.charge+59)/60;
                s["navHint"]=string("W 최고속 유지   ")+std::to_string(left)+"초   ·   E 항로 취소";
            }
        }
    }
}
