// A combat arena near the selected planet. Positions use the same metres
// as flight. Shots and incoming attacks share one ship-relative reference.
struct Rift {
    bool open=false;
    int body=0,phase=0,hp=0,clock=0,attack=0,warning=0,cool=0,hurt=0,grace=0;
    Navigation gate;
    V drift{},strike{},beam{};
    int maxHp()const{return phase==1?1450:1900;}
    V face()const{
        float t=clock/60.f;
        if(phase==1)return {sinf(t*.7f)*6,7+cosf(t*1.55f)*3,-109};
        return {sinf(t*.74f)*36,7+sinf(t*1.21f)*16,-98+cosf(t*.93f)*27};
    }
    V absolute(const Navigation& p)const{
        return {float(gate.x-p.x),float(gate.y-p.y),float(gate.z-p.z)};
    }
    int lead()const{return phase==1?110:78;}
    bool struck()const{
        V d=drift-strike;
        if(attack==1)return fabsf(d.x)<8;
        if(attack==2)return fabsf(d.y)<7;
        if(attack==3)return d.len()<9||(d+right*18).len()<8||(d-right*18).len()<8;
        return d.len()<9;
    }
    J save()const{
        return J{{"open",open},{"phase",phase},{"body",body},{"hp",hp},{"clock",clock},{"pattern",attack},{"countdown",warning},
         {"cool",cool},{"hurt",hurt},{"grace",grace},{"gate",gate.save()},{"drift",drift.json()},{"strike",strike.json()},{"beam",beam.json()}};
    }
    void load(const J& s){
        open=s.yes("open");phase=std::clamp(s.integer("phase"),0,2);body=std::clamp(s.integer("body"),0,3);
        hp=std::clamp(s.integer("hp"),0,maxHp());clock=std::clamp(s.integer("clock"),0,100000000);
        attack=std::clamp(s.integer("pattern"),0,3);warning=std::clamp(s.integer("countdown"),0,180);
        cool=std::clamp(s.integer("cool"),0,10);hurt=std::clamp(s.integer("hurt"),0,10);
        grace=std::clamp(s.integer("grace"),0,300);
        gate.load(s.at("gate"));drift=vec(s.at("drift"));strike=vec(s.at("strike"));beam=vec(s.at("beam"));
    }
} dragon;
int combatWing()const{
    if(!live(driver))return -1;
    auto g=groups();
    for(int i=0;i<size();++i)if(live(i)&&parts[i].type==Starframe&&parts[i].orbit&&g.same(i,driver))return i;
    return -1;
}
void watchRift(World& w){
    if(tale.ending||tale.total()<300||voyage.zone())return;
    if(!w.state.yes("space")){dragon.open=false;return;}
    int index=combatWing();if(index<0)return;
    auto& nav=parts[index].nav;
    if(nav.course>=0||nav.altitude(nav.nearest())>=24000){dragon.open=false;return;}
    if(!dragon.open||dragon.body!=nav.nearest()){
        dragon.open=true;dragon.body=nav.nearest();
        dragon.gate=nav;
        V heading=parts[index].q()*Q::axis(right,parts[index].pitch*rad)*front;
        dragon.gate.advance(heading,980);
        w.pitch=elevation(heading);w.yaw=azimuth(heading);
        sync(w);
    }
    if(dragon.absolute(nav).len()>1380){
        dragon.gate=nav;dragon.gate.advance(flightRay(w),980);
    }
    if(dragon.grace){--dragon.grace;return;}
    if(dragon.absolute(nav).len()>230)return;
    leaveMount(w);useFrames=0;w.yaw=w.pitch=0;
    dragon.phase=1;dragon.hp=dragon.maxHp();dragon.clock=0;
    dragon.drift=dragon.strike={};dragon.warning=dragon.lead();dragon.hurt=dragon.cool=dragon.attack=0;
    auto g=groups();
    for(int i=0;i<size();++i)if(live(i)&&g.same(i,index)){
        parts[i].v={};parts[i].pitch=parts[i].bank=0;
    }
    w.player.velocity={};tale.play(DragonAppears);combatSound(w,"blast");sync(w);
}
void finishDragon(World& w){
    int index=combatWing();
    if(index>=0){
        auto nav=parts[index].nav;
        V toward=nav.relative(dragon.body).unit();
        nav.advance(toward,nav.altitude(dragon.body)-arrivalHeight);nav.clear();
        auto g=groups();
        for(int i=0;i<size();++i)if(live(i)&&g.same(i,index)){
            parts[i].v={};if(parts[i].type==Starframe)parts[i].nav=nav;
        }
        w.yaw=azimuth(toward);w.pitch=elevation(toward);
    }
    dragon=Rift{};health=100;hitMark=painTicks=0;
}
Camera storyCamera(const World& w)const{
    Camera c;c.fov=53;c.farPlane=1500;
    auto aim=[&](V eye,V target){
        c.eye=eye;c.forward=(target-eye).unit();
        c.horizontal=cross(c.forward,up).unit();c.vertical=cross(c.horizontal,c.forward);
    };
    V hero=w.player.feet;float t=tale.age/60.f;
    if(dragon.phase){
        V source=hero-dragon.drift;
        c.fov=64;
        if(tale.scene==DragonAppears||tale.scene==DragonBreaksFree||tale.scene==FinalLight){
            float pull=tale.scene==FinalLight?smooth(t/9.f):smooth(t/6.f);
            aim(source+V{sinf(t*.83f)*16,9+6*sinf(t*.61f),-70+103*pull},source+V{0,6,-119});
        }else{
            auto q=Q::euler({w.pitch,w.yaw,0});
            c.eye=hero+V{0,5.7f,18.f};
            c.forward=q*front;c.horizontal=q*right;c.vertical=q*up;
        }
        return c;
    }
    if(tale.scene==Afterword){
        auto q=Q::euler({w.pitch,w.yaw,0});
        c.eye=hero-q*front*21.f+q*up*6.f;c.forward=q*front;c.horizontal=q*right;c.vertical=q*up;
    }else if(tale.scene==Conversation&&tale.town>=0){
        V person=tale.cities[tale.town].resident(tale.local);
        V dir=flat(hero-person).unit();if(dir.sq()<.1f)dir=-front;
        V side=cross(dir,up);
        aim(person+dir*3.6f+side*1.63f+up*2.23f,person+up*1.59f);
    }else{
        float lift=tale.scene==RestorePendant?smooth((t-3)/6):0;
        aim(hero+V{1.26f*cosf(t*.45f),2.15f+lift*1.48f,3.75f+lift*3},hero+V{0,1.82f+lift*2.1f,1.07f});
    }
    return c;
}
void dragonTick(World& w,const Input& in){
    auto& b=dragon;++b.clock;
    auto has=[&](const string& key){return std::find(in.buttons.begin(),in.buttons.end(),key)!=in.buttons.end();};
    w.pitch=std::clamp(w.pitch,-36.f,36.f);w.yaw=std::clamp(w.yaw,-46.f,46.f);
    armor.tick();
    if(b.cool)--b.cool;if(b.hurt)--b.hurt;if(hitMark)--hitMark;if(painTicks)--painTicks;
    float y=std::clamp(in.forward+float(in.jump)-float(in.sprint),-1.f,1.f);
    b.drift.x=std::clamp(b.drift.x+in.side*dt*26.f,-28.f,28.f);
    b.drift.y=std::clamp(b.drift.y+y*dt*24.f,-19.f,19.f);
    if(!b.cool&&(in.fireHeld||has("LMB"))){
        bool turret=false;for(int i=0;i<size();++i)if(poweredMount(i))turret=true;
        auto c=storyCamera(w);
        auto ray=c.forward;
        V toward=w.player.feet-b.drift+b.face()-c.eye;
        float along=dot(toward,ray),radius=(toward-ray*along).len();
        b.beam=c.eye+ray*std::max(12.f,along)-w.player.feet+b.drift;
        b.cool=turret?5:7;combatSound(w,"shot",-6);++shotsFired;
        if(along>0&&radius<13){
            b.hp=std::max(0,b.hp-(radius<5?10:6));b.hurt=5;confirmHit(SoldierHit);
            if(!b.hp){
                combatSound(w,"blast");b.hurt=b.cool=0;
                if(b.phase==1){
                    b.phase=2;b.hp=b.maxHp();b.clock=b.attack=0;b.warning=b.lead();b.strike=b.drift;
                    tale.play(DragonBreaksFree);
                }else tale.play(FinalLight);
                return;
            }
        }
    }
    if(--b.warning==0){
        combatSound(w,b.attack==1?"crack":"blast");
        if(b.struck()){
            float loss=b.phase==1?18.f:24.f;
            float spill=armor.absorb(float(loss));
            signalDamage(spill);shieldLoss=loss-spill;health=std::max(0.f,health-spill);
            if(health<=0){
                finishDragon(w);dragon.grace=240;
                note(w,"목걸이가 우주선을 보호했습니다  ·  웜홀로 다시 접근하세요");
                return;
            }
        }
    }
    if(b.warning<=-26){
        b.attack=(b.attack+1)%(b.phase==1?3:4);b.strike=b.drift;b.warning=b.lead();
    }
}
void dragonInfo(World& w){
    auto& s=w.state;s["bossPhase"]=dragon.phase;s["clearedStory"]=tale.ending;s["riftLabel"]="";
    if(!voyage.active||!s.yes("space"))return;
    if(dragon.phase){
        static constexpr const char* patterns[]={"운석 낙하   ·   표적에서 탈출","용의 숨결   ·   좌우 회피","충격파   ·   위아래 회피","운석 군단   ·   상하 회피"};
        s["bossLife"]=dragon.hp;s["bossMax"]=dragon.maxHp();s["bossWarning"]=dragon.warning>0&&dragon.struck();
        s["bossHint"]=patterns[dragon.attack];s["bossTime"]=std::max(0,dragon.warning)/60.f;
        s["bossHit"]=dragon.hurt>0;
        s["navTitle"]="";s["jetFlight"]=true;
    }else if(dragon.open){
        int index=combatWing();if(index<0)return;
        V r=dragon.absolute(parts[index].nav);
        s["riftLabel"]="웜홀 "+directionMark(r,w)+"  "+distanceReadout(r.len())+"   ·   기수를 맞추고 W";
    }
}
