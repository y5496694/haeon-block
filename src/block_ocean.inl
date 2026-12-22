J wildlifeSave()const{
    J a=A{};
    for(auto& f:wildlife){
        A row{f.species,f.home.json(),f.p.json(),f.v.json(),f.hp,f.yaw,f.phase,
              f.windup,f.burst,f.cool,f.hurt,f.returnIn,f.impact,f.rush.json(),f.hunting,f.fed,f.friendId,f.anger};
        if(f.species==MoonSeer&&f.burst)row.push_back(f.orb.json());
        a.push(std::move(row));
    }
    return a;
}
void wildlifeLoad(const J& list){
    for(auto& row:list.items()){
        if(row.size()!=15&&row.size()!=18&&row.size()!=19)continue;
        Animal f;f.species=int(row[0].f());
        if(f.species<0||f.species>=SpeciesCount)continue;
        f.home=vec(row[1]);f.p=vec(row[2]);f.v=vec(row[3]);
        if(f.home.sq()>1.e12f||f.p.sq()>1.e12f||f.v.sq()>10000)continue;
        f.hp=std::clamp(row[4].f(),0.f,f.info().health);
        f.yaw=row[5].f();f.phase=row[6].f();
        auto ticks=[&](int n){return int(std::clamp(row[n].f(),0.f,5400.f));};
        f.windup=ticks(7);f.burst=ticks(8);f.cool=ticks(9);f.hurt=ticks(10);
        f.returnIn=ticks(11);f.impact=ticks(12);f.rush=vec(row[13]).unit();f.hunting=row[14].flag();
        if(row.size()>=18&&!f.marine()){
            f.fed=ticks(15);f.friendId=row[16].text();f.anger=ticks(17);
        }
        if(f.species==MoonSeer&&f.burst){
            if(row.size()==19)f.orb=vec(row[18]);
            if(row.size()!=19||f.burst>100||(f.orb-f.p).sq()>36*36||f.rush.sq()<.9f)f.burst=0;
        }
        wildlife.push_back(f);
    }
}
void woundAnimal(World& w,Animal& f,float amount,V push,bool weapon=true){
    if(f.hp<=0||amount<=0)return;
    f.hp=std::max(0.f,f.hp-amount);f.hurt=16;
    f.v+=push*(f.info().damage?.66f:1.f);
    if(amount>=20){f.windup=f.burst=0;f.cool=std::max(f.cool,25);}
    if(!f.marine()){
        f.friendId.clear();f.fed=0;
        f.anger=f.info().damage?660:125;
    }
    if(weapon)markStrike(f.species==DriftBloom?BlockHit:f.hp?SoldierHit:KillHit);
    if(f.hp)return;
    f.returnIn=5400;f.hunting=false;f.burst=f.windup=0;
    if(f.marine())dropItem(f.p,Fillet,f.info().damage?3:f.species==RayFish?2:1);
    else if(f.nocturnal()){
        dropItem(f.p,f.species==CinderHound?Coal:LightCube,2);
        dropItem(f.p+up*.32f,f.species==CinderHound?Powder:CloudFlower);
    }
    else if(f.cavern()){
        dropItem(f.p,GameMeat,f.species==CaveBear?5:3);
        dropItem(f.p+up*.25f,f.species==CaveBear?BearPelt:RaptorFang);
    }
    else if(f.species==DriftBloom)dropItem(f.p,CloudFlower);
    else if(f.species==LunaMoth)dropItem(f.p,LightCube);
    else{
        dropItem(f.p,GameMeat,f.species==Boar?4:f.species==Stag?3:1);
        if(f.bird())dropItem(f.p,Feather,f.species==GoldenEagle?3:1);
    }
    if(f.species==Angler||f.species==Jelly)dropItem(f.p,LightCube);
    if(f.species==Shark)dropItem(f.p,Diamond);
    for(int j=0;j<5;++j){
        V u=V{cosf(1.25f*j),.22f*j,sinf(1.25f*j)}.unit();
        sparks.push_back({f.p+u*.6f,13+j,false,u,true});
    }
    battleSound(w,f.p,"crack",-14);
}
void wildlifeImpact(World& w,const Solid& shape,V velocity,V angular,float mass,bool sphere){
    if(wildlife.empty())return;
    float range=shape.half.len()+1.5f;
    for(auto& f:wildlife){
        if(!f.hp||f.impact||(f.p-shape.center).sq()>range*range)continue;
        V test=f.p;
        float radius=std::max(f.info().extent.x,f.info().extent.y);
        V n;
        if(sphere){
            if((test-shape.center).len()>=shape.half.x+radius)continue;
            n=(test-shape.center).unit();
        }else n=sphereBox(test,radius,shape);
        if(n.sq()<.5f)continue;
        float speed=dot(velocity+cross(angular,f.p-shape.center),n);
        if(speed<1.f)continue;
        f.impact=14;
        woundAnimal(w,f,(speed-.5f)*(1.45f+1.26f*sqrtf(std::min(64.f,mass))),n*std::min(18.f,speed),false);
    }
}
bool swimRoom(const Animal& a,V center)const{
    if(!voyage.seaAt(center))return false;
    auto h=a.info().extent;
    V nose=a.facing()*front*(h.z*.86f);
    if(!voyage.seaAt(center-up*h.y)||!voyage.seaAt(center+up*h.y)||
       !voyage.seaAt(center+nose)||!voyage.seaAt(center-nose))return false;
    V fin=a.facing()*right*(h.x*.91f);
    if(!voyage.seaAt(center+fin)||!voyage.seaAt(center-fin))return false;
    return true;
}
void seedOcean(V origin){
    if(origin.y>12||origin.y<-75)return;
    auto addFish=[&](int type,V home){
        if((home-origin).sq()>37*37)return;
        for(auto& f:wildlife)if((f.home-home).sq()<.001f)return;
        unsigned seed=Voyage::hash(int(home.x*4),int(home.z*4));
        Animal f;f.species=type;f.hp=f.info().health;
        f.p=f.home=home;f.yaw=float(seed%360);f.phase=float(seed%600)*.01f;
        if(swimRoom(f,home))wildlife.push_back(f);
    };
    if(!voyage.planet){
        // A nursery over the western trench. Its predators patrol the outer rim.
        addFish(RayFish,{-79,-13,-6});
        addFish(Shark,{-79,-34,-13});
        addFish(Angler,{-79,-51,-17});
        addFish(Jelly,{-74,-46,2});
        for(int i=0;i<4;++i)addFish(Sunfish,{-82+i*1.7f,-5.f+.48f*(i%2),-6.f+.78f*i});
    }
    int cx=int(floorf(origin.x/14)),cz=int(floorf(origin.z/14));
    for(int x=cx-3;x<=cx+3;++x)for(int z=cz-3;z<=cz+3;++z){
        unsigned seed=Voyage::hash(x+voyage.planet*155,z-223);
        int px=x*14+3+int(seed%9),pz=z*14+3+int((seed>>8)%9);
        if(!voyage.planet&&abs(px+77)<20&&pz>-25&&pz<31)continue;
        V p{px+.5f,0,pz+.5f};
        if(flat(p-origin).sq()>37*37)continue;
        auto c=Voyage::gridAt(p);
        auto it=voyage.chunks.find(Voyage::key(c.x,c.z));
        if(it==voyage.chunks.end())continue;
        int depth=-2*it->second.seabed[(c.z&15)*16+(c.x&15)];
        if(depth<5)continue;
        int d=2+int((seed>>14)%unsigned(depth-4));
        int roll=(seed>>23)%16;
        int kind=roll<3&&d>=12?(d>=32?Angler:Shark):roll<7?Jelly:roll<10?RayFish:Sunfish;
        p.y=-float(d);
        addFish(kind,p);
        if(kind==Sunfish&&roll>=13)for(int i:{-1,1})addFish(kind,p+V{i*1.65f,.33f*i,1.4f});
    }
}
#include "block_meadow.inl"
#include "block_sky_flock.inl"
#include "block_den.inl"
#include "block_night.inl"
void tickWildlife(World& w){
    if(!voyage.active||extraTurn)return;
    auto visit=[&](auto fn){
        if(fight){for(auto* player:fight->actors)fn(*player);}
        else fn(w);
    };
    if(!night())clearNight();
    if(needWildlife||voyage.clock%45==1||solarClock==43200){
        needWildlife=false;
        std::erase_if(wildlife,[&](const Animal& f){
            if(f.returnIn)return false;
            if(f.species==LunaMoth&&!night()&&!f.fed)return true;
            float limit=f.airborne()?73*73.f:56*56.f;
            bool far=true;
            visit([&](World& player){if((player.player.feet-f.home).sq()<limit||(player.player.feet-f.p).sq()<limit)far=false;});
            return far;
        });
        visit([&](World& player){seedOcean(player.player.feet);seedMeadow(player.player.feet);seedSky(player.player.feet);seedDens(player.player.feet);if(night())seedNight(player.player.feet);});
    }
    if(wildlife.empty())return;
    // Gather only active nearby collision shapes once per tick.
    bool ocean=false,land=false;
    for(auto& f:wildlife)if(!f.returnIn){if(f.marine())ocean=true;else land=true;}
    vector<Solid> submerged,obstacles;
    vector<V> bells,lamps;
    for(const Part& b:parts){
        if(!b.alive||(!land&&(!ocean||b.p.y>4)))continue;
        bool close=false;
        visit([&](World& player){if((player.player.feet-b.p).sq()<80*80)close=true;});
        if(!close)continue;
        V center=b.visualPoint(b.center());
        if(b.type==WindChime)bells.push_back(center+up*.55f);
        if(night()&&wardLight(b)&&!carrying(int(&b-parts.data())))lamps.push_back(center);
        Q rotation=b.tilt()*b.q();
        b.solids([&](V offset,V half){
            V p=center+rotation*offset;
            if(ocean&&p.y-half.len()<0)submerged.push_back({p,half,rotation});
            if(land)obstacles.push_back({p,half,rotation});
        });
    }
    for(auto& f:wildlife){
        if(!f.hp){
            if(f.returnIn)--f.returnIn;
            if(f.returnIn)continue;
            f.p=f.home;
            if(!voyage.chunks.contains(Voyage::key(Voyage::cell(f.p.x),Voyage::cell(f.p.z))))continue;
            if(!(f.marine()?swimRoom(f,f.p):f.airborne()?flightRoom(f,f.p):wildBed(f,f.p)))continue;
            if(f.nocturnal()){
                bool safe=nightShelter(f.home,lamps)||!denRoom(f);
                visit([&](World& player){if((player.player.feet-f.home).sq()<11*11)safe=true;});
                if(safe){f.returnIn=180;continue;}
            }
            if(f.cavern()){
                bool safe=true;
                visit([&](World& player){if((player.player.feet-f.home).sq()<7*7)safe=false;});
                if(!safe||!denRoom(f)){f.returnIn=180;continue;}
            }
            f.fed=f.anger=0;f.friendId.clear();f.hunting=false;
            f.hp=f.info().health;f.windup=f.burst=0;f.cool=90;f.v={};
        }
        if(f.impact)--f.impact;
        if(f.hurt)--f.hurt;
        if(f.cool)--f.cool;
        if(f.airborne()){flockTurn(w,f,obstacles,bells);continue;}
        if(f.nocturnal()){nightTurn(w,f,obstacles,lamps);continue;}
        if(f.cavern()){denTurn(w,f,obstacles);continue;}
        if(!f.marine()){meadowTurn(w,f,obstacles);continue;}
        const auto& info=f.info();
        World* target=nullptr;
        float radius=info.damage?(f.hunting?17.f:9.f):4.8f,nearest=radius*radius;
        visit([&](World& player){
            V center=vitalCenter(player);
            float d=(center-f.p).sq();
            if(d>=nearest||player.yard->driver>=0||player.yard->respawnShield||!voyage.seaAt(center))return;
            if((center-f.home).sq()>23*23)return;
            if(info.damage&&!f.hunting){
                V delta=center-f.p;
                if(cover(f.p,delta.unit(),delta.len()).distance<delta.len()-.001f)return;
            }
            target=&player;nearest=d;
        });
        f.hunting=target&&info.damage;
        V to=target?vitalCenter(*target)-f.p:V{};
        float speed=info.speed;
        float angle=voyage.clock*.011f+f.home.x*.13f+f.home.z*.1f;
        float orbit=info.damage?2.1f:f.species==Jelly?1.35f:3.8f;
        V goal=f.home+V{cosf(angle)*orbit,sinf(angle*1.3f)*1.05f,sinf(angle)*orbit};
        V dir=(goal-f.p).unit();
        speed*=std::min(1.f,(goal-f.p).len());
        if(!f.hunting){
            f.windup=f.burst=0;
            if(target){dir=(-to+up*.28f).unit();speed=info.speed*2.3f;}
        }else if(f.burst){
            --f.burst;dir=f.rush;speed=f.species==Shark?13.f:10.f;
            if(to.len()<=info.reach&&dot(dir,to)>-.05f&&cover(f.p,to.unit(),to.len()).distance>=to.len()-.001f){
                if(fight)fight->add(nullptr,target,Harm::Bite,info.damage,dir*4,-to);
                else {hurtPlayer(w,info.damage,Harm::Bite,-to);knock+=flat(dir)*4;}
                f.burst=0;f.v=-dir*3.5f;
            }
        }else if(f.windup){
            dir=to.unit();speed=.12f;
            if(!--f.windup){f.burst=21;f.cool=118;f.rush=dir;}
        }else if(f.cool>54){
            dir=(-to+right*sinf(angle)).unit();speed=info.speed;
        }else{
            dir=to.unit();speed=info.speed*1.24f;
            if(!f.cool&&nearest<5.6f*5.6f&&cover(f.p,dir,to.len()).distance>=to.len()-.001f)
                f.windup=f.species==Shark?34:44;
        }
        f.v=mix(f.v,dir*speed,f.burst?.52f:f.hurt?.045f:.15f);
        f.phase=std::remainder(f.phase+(.03f+.026f*f.v.len()),2*pi);
        if(flat(f.v).sq()>.01f)f.yaw+=std::clamp(std::remainder(azimuth(f.v)-f.yaw,360.f),-9.f,9.f);
        f.yaw=std::remainder(f.yaw,360.f);
        V next=f.p+f.v*dt;
        for(const auto& shape:submerged){
            V gap=shape.rotation.inverse()*(next-shape.center);
            float reach=std::min(.9f,std::max(info.extent.y,info.extent.x));
            if(fabsf(gap.x)>shape.half.x+reach||fabsf(gap.y)>shape.half.y+reach||fabsf(gap.z)>shape.half.z+reach)continue;
            V n=sphereBox(next,reach,shape);
            if(n.sq()>.5f){
                f.v-=n*std::min(0.f,dot(n,f.v));f.burst=0;
            }
        }
        if(swimRoom(f,next))f.p=next;
        else{
            f.burst=0;
            V slide={next.x,f.p.y,next.z};
            if(swimRoom(f,slide)){f.p=slide;f.v.y=0;}
            else if(swimRoom(f,f.p+up*f.v.y*dt)){f.p.y=next.y;f.v.x=f.v.z=0;}
            else if(!voyage.seaAt(f.p)){
                // New construction or a reactivated air pump can displace a fish.
                if(swimRoom(f,f.home))f.p=f.home;
                else{f.hp=0;f.returnIn=240;f.hunting=false;}
            }else f.v=-f.v*.25f;
        }
    }
}
