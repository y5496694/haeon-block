// A bounty travels with the explorer. Officers and their assigned targets
// belong to a particular planet, independent of the creative castle raid.
static constexpr int arrestAt=150;
static bool officer(const Citizen& g){return g.job==Patrol||g.job==Responder;}
static int wantedLevel(int amount){
    return 1+int(amount>=arrestAt)+int(amount>=400)+int(amount>=800)+int(amount>=1500);
}
static int responseSize(int stars){return 1+stars*2;}
void addPatrol(V square,V observer){
    if((square-observer).sq()>130*130)return;
    addTraffic(square);
    for(int i=0;i<4;++i){
        V axis=i==0?right:i==1?-front:i==2?-right:front;
        bool pad=square.y==Voyage::skyDeck*2&&i%2;
        V start=square+axis*11+cross(up,axis)*(pad?4.5f:2.f);
        string key="patrol/"+citizenKey(start);
        auto& g=ensureCitizen(key,Patrol,start);
        g.end=start+axis*(pad?16.f:31.f);
        if(!g.alert){g.rifle=i%2==0;g.role=g.rifle?Gunner:Sword;}
    }
}
void minePatrol(V square){
    // Stay on the two clear aisles. Ground traffic runs on the surface.
    for(int i=0;i<4;++i){
        float side=i%2?1.f:-1.f;
        V start=square+(i<2?V{side*15,0,0}:V{side*2,0,-7});
        auto& g=ensureCitizen("patrol/"+citizenKey(start,true),Patrol,start);
        g.end=square+(i<2?V{side*4,0,0}:V{side*2,0,7});
        if(!g.alert){g.rifle=i<2;g.role=g.rifle?Gunner:Sword;}
    }
}
void patrolStreet(World& w,Citizen& g){
    World* watch=nullptr;
    float best=19.f*19;
    auto check=[&](World& player){
        const auto& history=player.yard->tale;
        if(!history.bounty||history.bounty>=arrestAt||history.stars)return;
        float distance=(player.player.feet-g.feet).sq();
        if(distance<best){watch=&player;best=distance;}
    };
    if(fight){for(auto* p:fight->actors)check(*p);}else check(w);
    if(watch){
        V axis=flat(watch->player.feet-g.feet);
        g.phase=0;if(axis.sq()>.01f)g.yaw=azimuth(axis);
        return;
    }
    V dest=g.returning?g.home:g.end;
    if(flat(g.feet-dest).sq()<.24f||!walkCitizen(g,dest,2.6f)){
        g.returning=!g.returning;g.phase=0;
    }
}
bool insideDistrict(V p,string& zone,V& plaza)const{
    int x=Voyage::cell(p.x),z=Voyage::cell(p.z);
    if(voyage.orbital){
        plaza=Voyage::concourse();
        bool ship=p.x>77&&p.x<114&&fabsf(p.z-1)<27;
        if((ship||flat(p-plaza).sq()<84*84)&&fabsf(p.y-plaza.y)<28){
            zone="station/"+std::to_string(voyage.zone());return true;
        }
        return false;
    }
    if(voyage.skyAxis&&!onShuttle()){
        V center=voyage.highPlaza();
        string id=std::to_string(voyage.zone())+"/"+citizenKey(center);
        if(voyage.overSkyDeck(p,id==tale.district?6.f:0.f)){
            zone=id;plaza=center;return true;
        }
    }
    auto mine=Voyage::mineCentre(x,z);
    if(voyage.mineTowns.contains(mine)){
        V center=Voyage::minePoint(mine);
        string id=std::to_string(voyage.zone())+"/"+citizenKey(center,true);
        if(Voyage::mineRoom(mine,p,id==tale.district?6.f:0.f)){zone=id;plaza=center;return true;}
    }
    for(auto j=voyage.districts.lower_bound({x-34,-1000000});j!=voyage.districts.end()&&j->first.first<=x+34;++j){
        if(!j->second||abs(j->first.second-z)>34)continue;
        V center=Voyage::plaza(j->first),d=absv(p-center);
        string id=std::to_string(voyage.zone())+"/"+citizenKey(center);
        // Require a clear exit before a new entry. Stepping back and forth
        // across one pavement tile must not repeatedly dispatch a squad.
        float limit=id==tale.district?63.f:53.f;
        if(d.x<=limit&&d.z<=limit&&d.y<22){
            zone=id;plaza=center;return true;
        }
    }
    return false;
}
void requestPolice(World& player){
    auto& ledger=player.yard->tale;
    if(ledger.stars&&!ledger.dispatch)return;
    ledger.stars=wantedLevel(ledger.bounty);
    ledger.policeBody=voyage.zone();ledger.dispatch=true;ledger.evade=0;ledger.cautionTime=0;
}
void crimeAt(World& culprit,V where,int fine,bool witnessed=false){
    if(!voyage.active||fine<=0)return;
    if(!witnessed)for(auto& [id,g]:townsfolk){
        if((!officer(g)&&!patrolVehicle(g))||g.hp<=0)continue;
        auto canWitness=[&](V point){
            if(g.job==PoliceHeli)return vehicleWitness(g,point);
            V d=g.feet-point;
            return fabsf(d.y)<11&&d.sq()<=34*34;
        };
        if(canWitness(where)||canWitness(culprit.player.feet)){witnessed=true;break;}
    }
    auto& ledger=culprit.yard->tale;
    int price=witnessed?fine:fine/2;
    ledger.bounty=std::min(Chronicle::coinLimit,ledger.bounty+price);
    if(witnessed)requestPolice(culprit);
    note(culprit,string(witnessed?"경찰 목격":"목격 경찰 없음")+"   ·   현상금 +"+std::to_string(price),"deny");
}
void assignOfficer(Citizen& g,World& player,int level){
    g.foe=player.local;g.alert=1800;
    g.armor.tier=std::clamp(level,1,4);
    g.cooldown=26+int(Voyage::hash(int(g.home.x),int(g.home.z))%24);
    g.windup=g.burst=0;
    g.yaw=azimuth(player.player.feet-g.feet);
}
int assignedOfficers(const World& w,float* nearest=nullptr)const{
    int count=0;
    for(const auto& [id,g]:townsfolk){
        if(!officer(g)||!g.alert||g.hp<=0||g.foe!=w.local)continue;
        ++count;
        if(nearest)*nearest=std::min(*nearest,(g.feet-w.player.feet).sq());
    }
    return count;
}
void dispatchOfficers(World& w,V plaza){
    int total=responseSize(tale.stars),assigned=assignedOfficers(w);
    // Two local witnesses can join. Reserve other patrols for other players.
    while(assigned<2){
        float best=42*42;Citizen* choice=nullptr;
        for(auto& [key,g]:townsfolk)if(g.job==Patrol&&g.available()){
            float d=(g.feet-w.player.feet).sq();
            if(d<best&&fabsf(g.feet.y-w.player.feet.y)<16){choice=&g;best=d;}
        }
        if(!choice)break;
        assignOfficer(*choice,w,tale.stars);++assigned;
    }
    V p=w.player.feet;
    auto ready=[&](V at){
        if((at-p).sq()<9*9||voxelSolid(at+up*.4f)||voxelSolid(at+up*2.42f))return false;
        if(!voxelSolid(at-up*.15f))return false;
        for(auto& [_,g]:townsfolk)if(g.hp>0&&(g.feet-at).sq()<2.2f*2.2f)return false;
        return cover(at+up*.3f,up,2.4f).part<0;
    };
    auto mine=Voyage::mineCentre(Voyage::cell(p.x),Voyage::cell(p.z));
    bool below=voyage.mineTowns.contains(mine)&&Voyage::mineRoom(mine,p,11.f);
    bool sky=voyage.overSkyDeck(p)&&!onShuttle();
    for(int j=0;j<((below||sky)?48:total*8)&&assigned<total;++j){
        float angle=j*2.4f+voyage.t()*.03f;
        V at=p+V{cosf(angle),0,sinf(angle)}*(16+2.25f*(j%6));
        if(voyage.orbital){
            // Keep the squad on the same deck. Customs respond inside the
            // vessel so officers never have to chase across vacuum.
            if(p.x>80){
                at=Voyage::freightDesk()+V{(j%5-2)*3.f,0,(j/5%7-2)*3.f};
                if((at-Voyage::freightPad()).sq()<16)continue;
            }else if(flat(p-plaza).len()>52){
                float angle=atan2f(p.z-plaza.z,p.x-plaza.x)+(j%2?1.f:-1.f)*(.18f+.082f*(j/6));
                at=plaza+V{cosf(angle),0,sinf(angle)}*(65.f+(j%6/2)*4.f);
            }else{
                float arm=(j%2?1.f:-1.f)*(11+2.f*(j/4));
                at=plaza+(j%4<2?V{arm,0,3}:V{-3,0,arm});
            }
            if((at-Voyage::airlock()).sq()<16)continue;
        }else if(below){
            // Farther rings in the mine can hit a different, sealed gallery.
            // Use the two cross streets and keep the house doors clear.
            float along=(j%2?1.f:-1.f)*(15.f-3.f*((j/4)%4));
            float lane=(j/16-1)*3.5f;
            at=Voyage::minePoint(mine)+(j%4<2?V{along,0,lane}:V{lane,0,along*.83f});
        }else if(sky){
            // Do not spawn officers on a roof or inside the shuttle cabin.
            float arm=(j%2?1.f:-1.f)*(10+3.f*(j/4));
            float lane=(j%8<4?2.4f:-2.4f);
            at=voyage.highPlaza()+(j%4<2?V{arm,0,lane}:V{lane,0,arm});
            if((at-voyage.skyPort(true)).sq()<8*8)continue;
        }else if(!tale.district.empty()&&j<24){
            float arm=(j%2?1.f:-1.f)*(13+5*(j/4));
            at=plaza+(j%4<2?V{arm,0,2}:V{-2,0,arm});
        }else at.y=terrainHeight(at+up*4);
        if((at-p).sq()>76*76||!ready(at))continue;
        auto key="response/"+w.local+"/"+std::to_string(j);
        auto& g=ensureCitizen(key,Responder,at);
        g.role=assigned%4==0?Runner:tale.stars>=4&&assigned%3==0?FiveShot:
               tale.stars>=3&&assigned%3==1?Shotgunner:tale.stars>=2?Triple:Gunner;
        g.rifle=g.role!=Runner;
        assignOfficer(g,w,tale.stars);++assigned;
    }
    if(assigned){
        if(!below)enlistTraffic(w);
        tale.dispatch=false;
        note(w,"경찰 출동   ★ ×"+std::to_string(tale.stars)+"   ·   "+std::to_string(assigned)+"명","deny");
    }
}
void standDown(World& w,bool cleared){
    for(auto& [id,g]:townsfolk){
        if((!officer(g)&&!patrolVehicle(g))||g.foe!=w.local)continue;
        g.alert=g.windup=g.burst=g.muzzle=0;
        if(g.job==Responder)g.hp=0;
        else g.armor.tier=patrolVehicle(g)?2:1;
    }
    if(cleared){
        int cost=75*tale.stars;
        tale.bounty=std::min(Chronicle::coinLimit,tale.bounty+cost);
        note(w,"경찰 레이드 격퇴   ·   현상금 +"+std::to_string(cost),"click");
    }
    tale.stars=0;tale.policeBody=-1;tale.dispatch=false;tale.evade=0;tale.cautionTime=900;
}
void lawTick(World& w){
    for(auto it=tale.assaults.begin();it!=tale.assaults.end();){
        if(--it->second<=0)it=tale.assaults.erase(it);
        else ++it;
    }
    if(tale.cautionTime)--tale.cautionTime;
    std::erase_if(townsfolk,[](const auto& row){
        const auto& g=row.second;
        return (g.job==Responder||g.job==Hunter)&&(g.hp<=0||!g.alert);
    });
    if(tale.stars&&tale.policeBody!=voyage.zone()){
        tale.stars=0;tale.dispatch=false;tale.evade=0;tale.policeBody=-1;
    }
    V plaza{};string zone;
    if(!w.state.yes("space"))insideDistrict(w.player.feet,zone,plaza);
    bool entering=!zone.empty()&&zone!=tale.district;
    tale.district=zone;
    if(!tale.stars&&entering&&tale.bounty>0&&!tale.cautionTime){
        if(tale.bounty>=arrestAt)requestPolice(w);
        else note(w,"경찰 주의   ·   현상금 "+std::to_string(tale.bounty),"deny");
    }
    huntTick(w);
    if(!tale.stars)return;
    if(tale.dispatch)dispatchOfficers(w,plaza);
    float distance=1e12f;
    int remaining=assignedOfficers(w,&distance);
    if(!remaining&&!tale.dispatch){standDown(w,true);return;}
    if(distance>96*96)++tale.evade;else tale.evade=0;
    if(tale.evade>=900){
        standDown(w,false);note(w,"경찰 추격을 벗어났습니다","click");
    }
}
void lawInfo(const World& w,J& s)const{
    huntInfo(w,s);
    int stars=voyage.active?tale.stars:0;
    bool caution=voyage.active&&!tale.district.empty()&&tale.bounty>0&&tale.bounty<arrestAt&&!stars;
    s["policeStars"]=stars;s["policeCaution"]=caution;
    s["policeRemaining"]=stars?assignedOfficers(w):0;
    s["policeLimit"]=arrestAt;
    int cars=0,air=0;
    if(stars)for(const auto& [id,g]:townsfolk)if(g.hp>0&&g.alert&&g.foe==w.local){
        if(g.job==PoliceCar)++cars;
        if(g.job==PoliceHeli)++air;
    }
    s["patrolCars"]=cars;s["patrolHelis"]=air;
    s["policeStatus"]=stars?(tale.dispatch?"출동 중":tale.evade?"추격 이탈 "+std::to_string((900-tale.evade+59)/60)+"초":
        cars+air?"경찰 "+std::to_string(s.integer("policeRemaining"))+"명 · 지원 "+std::to_string(cars+air)+"대":
        "남은 경찰 "+std::to_string(s.integer("policeRemaining"))+"명"):caution?"경찰 주의":
        tale.cautionTime?"추격 종료":tale.bounty>=arrestAt?"도시 진입 시 수배":"수배 기록";
}
