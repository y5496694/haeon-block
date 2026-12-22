// The persistent key is the person's home, never a player's quest index.
// A town shares combat and deaths. Its residents keep each player's quests.
bool needEscorts=true;
static string citizenKey(V home,bool below=false){
    return (below?"underground/":home.y==Voyage::orbitalDeck*2?"port/":home.y==Voyage::skyDeck*2?"sky/":"r/")+std::to_string(int(home.x))+"/"+std::to_string(int(home.z));
}
const Citizen* residentAt(V home,bool below=false)const{
    auto i=townsfolk.find(citizenKey(home,below));
    return i==townsfolk.end()?nullptr:&i->second;
}
Citizen& ensureCitizen(const string& id,int job,V home){
    auto [i,added]=townsfolk.try_emplace(id);auto& g=i->second;
    if(added){
        g.id=id;g.job=job;g.feet=g.home=home;
        g.hp=g.maxHp=job==Shopkeeper?110.f:job==Escort||officer(g)||job==Hunter?100.f:70.f;
        g.armor.tier=job==Shopkeeper?4:job==Escort?2:officer(g)?1:0;
        g.rifle=job==Shopkeeper||traffic(g);g.role=g.rifle?Gunner:Sword;
        if(traffic(g)){g.hp=g.maxHp=job==PoliceHeli?210.f:165.f;g.armor.tier=job==CivilCar?0:2;}
    }
    return g;
}
static string citizenName(const Citizen& g){
    if(g.job==Pirate)return g.persona==0?"검은돛 선장":string("해적 ")+roleLabel(g);
    if(g.job==CivilCar)return "주민 자동차";
    if(g.job==Motorist)return g.atWheel?"운전 중인 차주":"차주";
    if(patrolVehicle(g))return g.job==PoliceHeli?"경찰 헬기":"경찰 순찰차";
    if(g.job==Hunter)return hunterName(g.role);
    if(officer(g))return g.alert?"경찰 기동대":"순찰 경찰";
    return g.job==Shopkeeper?vendorName(g.style):g.job==Escort?"상인 경호병":locals[g.persona];
}
J marketSave(bool shops)const{
    J list=A{};
    for(const auto& [id,v]:townsfolk){
        if((v.job==Shopkeeper)!=shops||(v.job==Pirate&&v.hp<=0))continue;
        if((v.job==Hunter||v.job==Responder)&&(!v.alert||v.hp<=0))continue;
        J data{{"id",id},{"job",v.job},{"home",v.home.json()},{"at",v.feet.json()},{"dir",v.dir},
            {"step",v.phase},{"yaw",v.yaw},{"hp",v.hp},{"armor",v.armor.save()}};
        if(shops){
            J sold=J::obj();
            for(auto [k,n]:v.bought)if(n>0)sold[itemKey(k)]=n;
            data["style"]=v.style;data["restock"]=v.restock;data["sold"]=std::move(sold);
        }else if(v.job==Pirate){
            data["rideKey"]=v.rideKey;data["offset"]=v.end.json();data["atWheel"]=v.atWheel;
            data["persona"]=v.persona;data["role"]=v.role;data["burst"]=v.burst;
            data["cooldown"]=v.cooldown;
        }else if(v.job==Escort)data["employer"]=v.employer;
        else if(officer(v)||traffic(v)||v.job==Hunter){
            data["role"]=v.role;data["beat"]=v.end.json();data["return"]=v.returning;
            data["target"]=v.foe;data["burst"]=v.burst;
            if(v.job==CivilCar)data["color"]=v.persona;
        }else if(v.job==Motorist){
            data["temper"]=v.persona;data["rideKey"]=v.rideKey;
            data["atWheel"]=v.atWheel;data["claim"]=v.claim;
        }else data["persona"]=v.persona;
        if(v.alert||v.hurt||v.windup||v.anger||v.respawn||v.push.sq()>.0001f||v.impactWait){
            data["target"]=v.foe;data["alert"]=v.alert;data["anger"]=v.anger;data["provoked"]=v.provoked;
            data["respawn"]=v.respawn;data["hurt"]=v.hurt;data["push"]=v.push.json();
            data["cooldown"]=v.cooldown;data["windup"]=v.windup;data["muzzle"]=v.muzzle;
            data["lastBody"]=v.lastBody;data["impactWait"]=v.impactWait;
        }
        list.push(std::move(data));
    }
    return list;
}
void marketLoad(const J& list,bool shops){
    for(const auto& d:list.items()){
        int style=d.integer("style",-1),job=shops?int(Shopkeeper):d.integer("job",-1);
        string key=d.str("id");
        if(key.empty()||townsfolk.contains(key))continue;
        if(shops?(style<0||style>=VendorStyles):(job<Escort||job>Pirate))continue;
        auto& v=ensureCitizen(key,job,vec(d.at("home")));
        v.style=style;v.feet=vec(d.at("at"),v.home);v.dir=d.integer("dir")<0?-1:1;
        v.phase=d.num("step");v.yaw=d.num("yaw",180);v.armor.load(d.at("armor"),v.armor.tier);
        if(shops){
            v.restock=std::clamp(d.integer("restock"),0,21600);
            if(v.restock)for(auto lot:merchandise(style)){
                int n=std::clamp(d.at("sold").integer(itemKey(lot.kind)),0,lot.limit);
                if(n)v.bought[lot.kind]=n;
            }
        }else if(job==Pirate){
            v.rideKey=d.str("rideKey");v.end=vec(d.at("offset"));v.atWheel=d.yes("atWheel");
            v.persona=std::clamp(d.integer("persona"),0,6);
            v.maxHp=v.persona?85.f:115.f;
            v.role=std::clamp(d.integer("role"),0,int(RoleCount)-1);v.rifle=v.role!=Sword;
            v.burst=std::clamp(d.integer("burst"),0,3);
        }else if(job==Escort){
            v.employer=d.str("employer");v.rifle=v.dir>0;v.role=v.rifle?Gunner:Sword;
        }else if(officer(v)||traffic(v)||v.job==Hunter){
            v.role=std::clamp(d.integer("role"),0,int(RoleCount)-1);v.rifle=v.role!=Sword&&v.role!=Runner;
            v.end=vec(d.at("beat"),v.home);v.returning=d.yes("return");v.burst=std::clamp(d.integer("burst"),0,5);
            if(job==CivilCar)v.persona=std::clamp(d.integer("color"),1,3);
        }else if(job==Motorist){
            v.persona=std::clamp(d.integer("temper"),1,2);
            v.rideKey=d.str("rideKey");v.claim=std::clamp(d.integer("claim"),0,150);
            v.atWheel=d.yes("atWheel");
        }else v.persona=std::clamp(d.integer("persona"),0,citizens-1);
        v.respawn=std::clamp(d.integer("respawn"),0,7200);
        v.hp=v.respawn?0:std::clamp(d.num("hp",v.maxHp),.01f,v.maxHp);
        v.alert=std::clamp(d.integer("alert"),0,2400);v.foe=d.str("target");
        v.anger=std::clamp(d.integer("anger"),0,300);v.provoked=std::clamp(d.integer("provoked"),0,250);
        v.cooldown=std::clamp(d.integer("cooldown"),0,190);v.hurt=std::clamp(d.integer("hurt"),0,15);
        v.muzzle=std::clamp(d.integer("muzzle"),0,5);v.windup=std::clamp(d.integer("windup"),0,25);
        v.push=vec(d.at("push"));v.lastBody=d.integer("lastBody");v.impactWait=std::clamp(d.integer("impactWait"),0,12);
    }
}
World* civilShooter(World& w)const{
    if(resolving&&resolving->enemy)return nullptr;
    if(fight)return bulletOwner();
    return &w;
}
void woundCitizen(World& w,Citizen& g,float amount,V impulse,World* offender){
    if(g.hp<=0||amount<=0)return;
    g.push+=impulse;
    if(g.push.len()>30)g.push=g.push.unit()*30;
    float spill=g.armor.absorb(amount);
    g.hp=std::max(0.f,g.hp-spill);g.hurt=9;g.windup=0;
    if(offender){
        auto& origin=*offender->yard;
        if(spill<amount)origin.armorHit(g.armor);
        origin.confirmHit(g.hp<=0?KillHit:SoldierHit);
        if(g.job==Pirate){
            if(g.foe!=offender->local)g.burst=0;
            g.foe=offender->local;
            g.alert=60;
        }else if(g.job==Hunter){
            // A teammate can help clear a hostile posse without committing
            // a civilian assault or stealing the original target's contract.
            g.anger=120;
        }else if(officer(g)||patrolVehicle(g)){
            // A finite detachment can be defeated. Shooting a pursuer
            // already assigned to this player does not create a new raid.
            if(!g.alert||g.foe!=offender->local){
                crimeAt(*offender,g.feet,80,true);
                if(g.hp<=0)crimeAt(*offender,g.feet,300,true);
                if(!g.alert&&g.hp>0){
                    float yaw=g.yaw;
                    assignOfficer(g,*offender,origin.tale.stars);
                    if(traffic(g))g.yaw=yaw;
                }
            }
        }else{
            bool same=g.foe==offender->local&&g.anger;
            if(!same)g.provoked=0;
            g.foe=offender->local;g.anger=300;
            g.provoked=std::min(250,g.provoked+int(ceilf(std::min(amount,240.f))));
            if(!same)crimeAt(*offender,g.feet,40);
            if(g.provoked>=12||g.hp<=0){
                string crew=g.job==Escort?g.employer:g.id;
                for(auto& [key,member]:townsfolk){
                    if(&member!=&g&&(member.job==Villager||crew!=(member.job==Escort?member.employer:key)))continue;
                    if(member.hp<=0 && &member!=&g)continue;
                    if(!member.alert)member.cooldown=member.job==Shopkeeper?27:17;
                    member.alert=1800;member.foe=offender->local;
                }
            }
            if(g.hp<=0)crimeAt(*offender,g.feet,300);
        }
    }
    if(g.hp>0)return;
    g.alert=0;g.respawn=g.job==Villager?3600:5400;
    V at=g.feet+up*1.18f;
    unsigned seed=Voyage::hash(int(g.home.x)+voyage.clock,int(g.home.z));
    if(g.job==Pirate){
        g.atWheel=false;
        dropItem(at,purseKind,g.persona?12+int(seed%13):85);
        if(!g.persona){
            dropItem(at,Diamond,2);dropItem(at,GoldVest);
            reportSalvage(w,"검은돛 해도 획득  ·  지도에 표시된 심해 신호 두 곳을 조사하세요",at,110);
        }
        else if(g.role==Rocketeer)dropItem(at,BazookaKit);
        else dropItem(at,g.rifle?IronBar:GoldBar,1+int(seed%2));
    }else if(traffic(g))wreckTraffic(w,g);
    else if(g.job==Shopkeeper){
        auto& wares=merchandise(g.style);
        // Loot comes from the shared shelf. A sold-out lot cannot drop.
        int taken=0;
        for(size_t j=0;j<wares.size()&&taken<3;++j){
            auto lot=wares[(j+seed)%wares.size()];
            int n=std::min(lot.limit-g.bought[lot.kind],lot.limit>=10?3:1);
            if(n<=0)continue;
            g.bought[lot.kind]+=n;++taken;dropItem(at,lot.kind,n);
        }
        if(!g.restock)g.restock=21600;
        dropItem(at,purseKind,18+int(seed%20));
    }else if(g.job==Hunter){
        dropItem(at,purseKind,4+3*g.armor.tier+int(seed%6));
        if(g.role==Sharpshooter)dropItem(at,Diamond);
        else if(g.role==Triple)dropItem(at,Chip);
        else dropItem(at,g.rifle?Copper:IronBar,1+int(seed%2));
    }else if(officer(g)){
        dropItem(at,g.rifle?Copper:IronBar,1);
    }else if(g.job==Escort){
        dropItem(at,g.rifle?Copper:IronBar,1+int(seed%2));
    }else dropItem(at,seed%2?Apple:Bread,1);
    collapse(g);battleSound(w,g.feet,"crack");
}
bool walkCitizen(Citizen& g,V goal,float pace){
    V axis=flat(goal-g.feet);
    if(axis.sq()<.03f)return false;
    axis=axis.unit();float sign=g.dir<0?-1.f:1.f;
    for(float rotation:{0.f,.78f*sign,-.78f*sign,1.38f*sign,-1.38f*sign}){
        V stride=Q::axis(up,rotation)*axis;
        V to=g.feet+stride*(dt*pace),nose=to+stride*.58f;
        float level=terrainHeight(nose+up*1.01f);
        if(fabsf(level-g.feet.y)>1.05f)continue;
        nose.y=level;
        if(voxelSolid(nose+up*.48f)||voxelSolid(nose+up*2.36f))continue;
        bool blocked=false;
        for(auto& [id,b]:townsfolk){
            if(&b==&g||b.hp<=0||fabsf(b.feet.y-to.y)>2.48f)continue;
            if(flat(b.feet-to).sq()<1.5f&&dot(stride,b.feet-g.feet)>0){blocked=true;break;}
        }
        if(blocked||cover(g.feet+up*1.38f,stride,.71f).part>=0)continue;
        to.y=terrainHeight(to+up*1.01f);
        if(fabsf(to.y-g.feet.y)>1.05f)continue;
        g.feet=to;g.phase=std::remainder(g.phase+pace*dt*2.5f,6.283185f);
        g.yaw=azimuth(stride);return true;
    }
    return false;
}
bool tickCitizen(World& w,Citizen& g,float close){
    if(g.respawn){
        if(!--g.respawn){
            g.hp=g.maxHp;g.feet=g.home;g.armor={g.armor.tier};g.foe.clear();
            g.alert=g.windup=g.hurt=g.anger=g.provoked=g.muzzle=g.cooldown=g.impactWait=0;
            g.push={};g.phase=trafficPhase(g);g.dir=1;
        }
        return true;
    }
    auto dec=[](int& n){if(n)--n;};
    dec(g.cooldown);dec(g.hurt);dec(g.muzzle);dec(g.impactWait);dec(g.anger);
    bool pursuit=officer(g)||patrolVehicle(g)||g.job==Hunter;
    if(!pursuit)dec(g.alert);
    if(!g.anger)g.provoked=0;
    if(!g.alert&&!g.anger&&g.hp<g.maxHp)g.hp=std::min(g.maxHp,g.hp+.085f);
    if(close>120*120&&!(voyage.orbital&&traffic(g)))return true;
    if(traffic(g)){driveTraffic(w,g);return true;}
    if(g.job==Motorist&&ownerTick(w,g))return true;
    if(g.push.sq()>.0001f||g.feet.y>road(g.feet)+.01f){
        displace(g);
        if(g.push.sq()>4.f||g.feet.y>road(g.feet)+.1f)return true;
    }
    World* targetPlayer=g.alert?(fight?fight->owner(g.foe):&w):nullptr;
    if(!pursuit&&targetPlayer&&targetPlayer->yard->respawnShield){g.alert=0;targetPlayer=nullptr;}
    if(pursuit&&g.alert&&!targetPlayer)return true;
    if(targetPlayer&&(pursuit||(targetPlayer->player.feet-g.home).sq()<81*81)){
        auto& victim=*targetPlayer;
        V eye=g.feet+up*1.71f,delta=vitalCenter(victim)-eye;
        float distance=delta.len();
        float firingDistance=g.job!=Hunter?33.f:g.role==Shotgunner?15.f:g.role==Sharpshooter?60.f:28.f;
        bool sight=distance<firingDistance+5&&cover(eye,delta.unit(),distance).distance>=distance-.1f;
        if(flat(delta).sq()>.001f)g.yaw=azimuth(delta);
        if(g.rifle&&sight&&distance<firingDistance){
            if(!g.cooldown)enemyVolley(w,g,eye,delta);
            bool moving=false;
            if(g.job==Hunter&&distance>4&&g.cooldown>22&&!g.muzzle&&g.role!=Sharpshooter){
                V side=cross(up,flat(delta).unit())*float(g.dir);
                V step=side+(distance>firingDistance*.72f?flat(delta).unit()*.62f:V{});
                moving=walkCitizen(g,g.feet+step,2.6f);
                if(!moving||g.cooldown==32)g.dir=-g.dir;
                g.yaw=azimuth(delta);
            }
            if(!moving)g.phase=0;
        }else if(!g.rifle&&sight&&distance<3.1f&&fabsf(delta.y)<1.83f){
            if(!g.cooldown&&!g.windup)g.windup=13;
            if(g.windup&&!--g.windup){
                float damage=g.job==Hunter?19.f:g.job==Escort||officer(g)?16.f:9.f;
                if(fight)fight->add(nullptr,&victim,Harm::Sword,damage,flat(delta).unit()*3,-delta);
                else hurtPlayer(w,damage,Harm::Sword,-delta);
                g.cooldown=46;battleSound(w,g.feet,"hammer",-13);
            }
            g.phase=0;
        }else{
            g.windup=0;
            V destination=victim.player.feet;
            if(g.job==Hunter&&!g.rifle&&distance>8)
                destination+=cross(up,flat(delta).unit())*(4.f*g.dir);
            float pace=g.job==Hunter?(g.rifle?6.4f:8.55f):officer(g)?7.1f:g.job==Escort?6.6f:4.45f;
            if(!walkCitizen(g,destination,pace))g.phase=0;
        }
        return true;
    }
    g.windup=0;
    if(g.job==Patrol){patrolStreet(w,g);return true;}
    if(g.job==Responder||g.job==Hunter)return true;
    V destination=g.home;
    if(g.job==Escort){
        auto it=townsfolk.find(g.employer);
        if(it!=townsfolk.end()&&it->second.hp>0)destination+=it->second.feet-it->second.home;
    }
    bool walking=g.job==Shopkeeper&&g.style==Peddler&&flat(destination-g.feet).sq()<=36;
    if(!walking&&flat(destination-g.feet).sq()>.18f){
        if(!walkCitizen(g,destination,3.7f))g.phase=0;
        return true;
    }
    if(g.job==Escort)g.yaw=180.f-27.f*g.dir;
    return false;
}
