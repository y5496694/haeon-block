// Surface fauna share the combat, persistence and drop paths used by fish.
// The home is stable across chunk unloads. Never reseed on a player's roof.
bool wildBed(const Animal& f,V center)const{
    float half=f.info().extent.y;
    V foot=center-up*half;
    if(!voxelSolid(foot-up*.18f)||waterAt(foot+up*.15f))return false;
    for(float dy=.12f;dy<2*half;dy+=.65f)if(voxelSolid(foot+up*dy))return false;
    return !voxelSolid(foot+up*(2*half-.03f));
}
void seedMeadow(V origin){
    if(origin.y<-.5f||origin.y>86)return;
    auto place=[&](int species,float x,float z){
        V home{x,0,z};
        if(flat(home-origin).sq()>39*39)return;
        auto c=Voyage::gridAt(home);
        auto it=voyage.chunks.find(Voyage::key(c.x,c.z));
        if(it==voyage.chunks.end())return;
        c.y=it->second.seabed[(c.z&15)*16+(c.x&15)]-1;
        if(c.y<0)return;
        int type=voyage.block(c);
        if(type!=Voyage::Grass&&type!=Voyage::Ice&&type!=Voyage::Sand&&type!=Voyage::Rock)return;
        int mask=voyage.maskAt(c),col=Voyage::bitAt(home);
        if(mask&&!(mask&(col|(col<<4))))return;
        Animal f;f.species=species;
        home.y=c.y*2+(mask&&!(mask&(col<<4))?1.f:2.f)+f.info().extent.y;
        if(fabsf(home.y-origin.y)>17||!wildBed(f,home))return;
        for(auto& b:wildlife)if(flat(b.home-home).sq()<.01f&&!b.marine())return;
        for(auto& b:parts)if(b.alive&&(b.center()-home).sq()<12)return;
        unsigned h=Voyage::hash(c.x+189,c.z-23);
        f.p=f.home=home;f.hp=f.info().health;
        f.phase=float(h%600)*.01f;f.yaw=float((h>>7)%360);
        wildlife.push_back(f);
    };
    if(!voyage.planet){
        place(Hare,15.5f,6.5f);place(Hare,17.5f,7.5f);
        place(Stag,20.5f,-9.5f);place(Fox,24.5f,2.5f);place(Boar,22.5f,-16.5f);
    }
    int cx=int(floorf(origin.x/18)),cz=int(floorf(origin.z/18));
    for(int i=cx-3;i<=cx+3;++i)for(int j=cz-3;j<=cz+3;++j){
        unsigned h=Voyage::hash(i+voyage.planet*291,j-502);
        int x=i*18+3+int(h%12),z=j*18+3+int((h>>8)%12);
        if((!voyage.planet&&abs(x)<28&&abs(z)<24)||Voyage::castleLand(Voyage::cell(x),Voyage::cell(z)))continue;
        int kind=Hare+int((h>>23)%4);
        if(voyage.planet==3&&kind==Boar)kind=Fox;
        if(voyage.planet==1&&kind==Stag)kind=Hare;
        place(kind,x+.5f,z+.5f);
        if(kind==Hare||((h&1)&&kind==Stag))place(kind,x+2.5f,z+1.5f);
    }
}
static int bait(int species){
    if(species==Swallow)return Wheat;
    if(species==Gull||species==CaveBear)return Fillet;
    if(species==GoldenEagle)return GameMeat;
    if(species==LunaMoth)return CloudFlower;
    return species==Hare?Carrot:species==Stag?Apple:species==Boar?Chanterelle:species==Fox?GameMeat:-1;
}
static bool accepts(const Animal& f,int k){
    return k>=0&&(bait(f.species)==k||(k==WildBerry&&(f.species==Stag||f.species==Hare)));
}
int fieldTarget(const World& w)const{
    if(driver>=0||grip>=0||bagOpen||!bare()||swimming)return -1;
    V from=w.player.feet+up*1.5f;
    V dir=Q::euler({w.pitch,w.yaw,0})*front;
    int chosen=-1;
    float best=100.f;
    for(int i=0;i<int(wildlife.size());++i){
        const auto& f=wildlife[i];
        if(!f.hp||f.marine()||(bait(f.species)<0&&f.species!=DriftBloom))continue;
        V d=f.p-from;
        if(d.sq()>4.6f*4.6f)continue;
        float range=d.len(),angle=dot(dir,d.unit());
        if(angle<.76f||range<.01f)continue;
        float score=range+8*(1-angle);
        if(score>=best||cover(from,d.unit(),range).distance<range-.04f)continue;
        best=score;chosen=i;
    }
    return chosen;
}
bool feedWild(World& w){
    int k=item();
    if(k!=Hands&&(k<0||k>=Count||!stock[k]))return false;
    int i=fieldTarget(w);
    if(i>=0&&k==Hands&&wildlife[i].species==DriftBloom){
        auto& flower=wildlife[i];
        dropItem(flower.p,CloudFlower);
        flower.hp=0;flower.returnIn=5400;
        hitHand=12;note(w,"구름꽃을 땄습니다","click");
        return true;
    }
    if(i<0||!accepts(wildlife[i],k))return false;
    auto& f=wildlife[i];
    if(f.fed){note(w,"아직 배가 부릅니다");return true;}
    if(f.anger){note(w,"지금은 경계하고 있습니다");return true;}
    consume(k);hitHand=12;
    f.hp=f.info().health;f.friendId=w.local;f.fed=3600;
    if(f.species==CaveBear){
        f.hunting=false;f.windup=f.burst=0;f.v={};
        note(w,"동굴곰이 생선을 먹고 진정했습니다 · 1분간 안전");
        combatSound(w,"click",-7);return true;
    }
    if(f.bird())dropItem(f.p,Feather);
    note(w,string(f.info().name)+"에게 먹이를 줬습니다 · 1분간 동행");
    combatSound(w,"click",-7);return true;
}
void fieldInfo(World& w){
    auto& s=w.state;
    int target=fieldTarget(w);
    int count=0,flock=0;
    denInfo(w);
    nightInfo(w);
    for(auto& f:wildlife)if(!f.marine()&&f.hp){
        float distance=(f.p-w.player.feet).sq();
        if(f.cavern()||f.nocturnal())continue;
        if(f.airborne()){if(distance<64*64)++flock;}
        else if(distance<39*39)++count;
    }
    s["skyLife"]=flock;
    s["landCount"]=count;s["wildName"]="";s["wildTrust"]=0;
    if(target<0)return;
    auto& f=wildlife[target];
    string name=f.info().name;
    s["wildName"]=name;s["wildTrust"]=f.fed;
    if(f.species==CaveBear){
        if(f.fed)s["worldAction"]=name+"  ·  휴식 "+std::to_string((f.fed+59)/60)+"초";
        else if(f.anger)s["worldAction"]=name+"  ·  분노";
        else if(accepts(f,item())){s["worldAction"]=name+"  ·  우클릭 생선 살 주기";s["farmAction"]="먹이 주기";}
        else if(item()==Hands)s["worldAction"]=name+"  ·  생선 살로 진정시키기";
        return;
    }
    if(f.species==DriftBloom){
        if(item()==Hands){s["worldAction"]="구름꽃  ·  우클릭 채집";s["farmAction"]="채집";}
        return;
    }
    if(!s.str("worldAction").empty())return;
    if(f.hunting)s["worldAction"]=name+(f.burst||f.windup?"  ·  돌진!":"  ·  경계 중");
    else if(f.fed)s["worldAction"]=name+(w.local==f.friendId?"  ·  동행 ":"  ·  배부름 ")+std::to_string((f.fed+59)/60)+"초";
    else if(accepts(f,item())){
        s["worldAction"]=name+"  ·  우클릭 먹이 주기";s["farmAction"]="먹이 주기";
    }else if(item()==Hands)s["worldAction"]=name+"  ·  좋아하는 먹이 "+itemLabel(bait(f.species));
}
// Probe the actual metre-wide cut within each cell. A missing floor causes
// a fall rather than snapping the animal to an underground cave.
void walkWild(Animal& f,V velocity,const vector<Solid>& obstacles){
    const auto& size=f.info().extent;
    float half=size.y,radius=std::min(size.x,half);
    V foot=f.p-up*half;
    bool grounded=voxelSolid(foot-up*.06f);
    V step=flat(velocity)*dt;
    V candidate=foot+step;
    if(step.sq()>.000001f){
        V ahead=candidate+step.unit()*(radius*.86f);
        float climb=grounded?1.01f:.05f;
        float aheadY=terrainHeight(ahead+up*climb);
        if(aheadY>foot.y+climb||aheadY<foot.y-2.1f||waterAt(ahead+up*.16f)||
           voxelSolid(ahead+up*(climb+.04f))||voxelSolid(ahead+up*(half*2+climb-.04f))){
            candidate=foot;velocity.x=velocity.z=0;f.burst=0;
            f.yaw+=7;
        }
    }
    float floor=terrainHeight(candidate+up*(grounded?1.01f:.05f));
    if(floor>foot.y+(grounded?1.03f:.1f)){candidate=foot;floor=terrainHeight(foot);velocity.x=velocity.z=0;}
    velocity.y=std::max(-25.f,velocity.y-24.f*dt);
    if(grounded&&f.species==Hare&&step.sq()>.00016f&&f.cool==0){
        velocity.y=3.35f;f.cool=23;
    }
    candidate.y+=velocity.y*dt;
    if(candidate.y<floor){candidate.y=floor;velocity.y=std::max(0.f,velocity.y);}
    if(voxelSolid(candidate+up*(half*2-.03f))&&velocity.y>0){candidate.y=foot.y;velocity.y=0;}
    V next=candidate+up*half;
    for(auto& shape:obstacles){
        V gap=shape.rotation.inverse()*(next-shape.center);
        if(fabsf(gap.x)>shape.half.x+radius||fabsf(gap.z)>shape.half.z+radius||fabsf(gap.y)>shape.half.y+half)continue;
        V n=sphereBox(next,radius,shape);
        if(n.sq()>.5f){velocity-=n*std::min(0.f,dot(velocity,n));f.burst=0;}
    }
    if(!voxelSolid(next))f.p=next;
    else if(voxelSolid(f.p)){
        f.hp=0;f.returnIn=180;f.fed=0;f.friendId.clear();
    }
    f.v=velocity;
}
void meadowTurn(World& w,Animal& f,const vector<Solid>& obstacles){
    if(f.fed&&!--f.fed)f.friendId.clear();
    if(f.anger)--f.anger;
    const auto& info=f.info();
    bool angry=f.anger&&info.damage;
    World* other=nullptr;
    float best=1.e6f;
    bool tempted=false;
    auto notice=[&](World& visitor){
        if(visitor.yard->driver>=0||visitor.yard->swimming||(angry&&visitor.yard->respawnShield))return;
        V d=visitor.player.feet-f.p;
        bool friendNear=f.fed&&visitor.local==f.friendId;
        bool lure=friendNear||(!f.fed&&!f.anger&&accepts(f,visitor.yard->item()));
        float reach=friendNear?18.f:angry?15.f:lure?9.f:f.fed?0.f:f.anger?9.f:f.species==Boar?0.f:5.2f;
        if(d.sq()>reach*reach||fabsf(d.y)>5)return;
        float priority=d.sq()-(friendNear?500.f:lure?100.f:0.f);
        if(priority>=best)return;
        V to=vitalCenter(visitor)-f.p;
        if(cover(f.p,to.unit(),to.len()).distance<to.len()-.015f)return;
        best=priority;other=&visitor;tempted=lure;
    };
    if(fight)for(auto* visitor:fight->actors)notice(*visitor);
    else notice(w);
    f.hunting=angry&&other;
    float phase=solarClock*.008f+f.home.x*.52f+f.home.z*.18f;
    bool quiet=f.species==Fox?!night():night();
    V route=flat(f.home-f.p)+V{4.2f*cosf(phase),0,3.7f*sinf(phase*.71f)};
    float speed=std::min(1.f,route.len())*info.speed*(quiet?.22f:.67f);
    if(sinf(phase*1.62f)>(quiet?-.35f:.63f))speed=0;
    V dir=route.unit();
    if(!f.hunting)f.windup=f.burst=0;
    if(other){
        V to=vitalCenter(*other)-f.p;
        float distance=flat(to).len();
        dir=flat(to).unit();speed=info.speed;
        if(tempted){
            speed=std::min(info.speed*1.6f,std::max(0.f,(distance-1.95f)*2.7f));
        }else if(!f.hunting){
            dir=-dir;speed=info.speed*1.93f;
        }else if(f.burst){
            --f.burst;dir=f.rush;speed=11;
            if(to.len()<=info.reach&&dot(dir,to)>-.04f){
                if(fight)fight->add(nullptr,other,Harm::Collision,info.damage,dir*7+up*2,-to);
                else{hurtPlayer(w,info.damage,Harm::Collision,-to);knock+=dir*7+up*2;}
                f.burst=0;f.v=-dir*2;
            }
        }else if(f.windup){
            speed=0;
            if(!--f.windup){f.rush=dir;f.burst=27;f.cool=105;}
        }else if(f.cool>40){speed=.8f;dir=-dir;}
        else if(!f.cool&&distance<5.3f)f.windup=28;
        else speed*=1.42f;
    }else if(f.fed)speed=0;
    V wanted=dir*speed;
    // Give several animals following the same hand room to stand side by side.
    if(tempted)for(const auto& peer:wildlife){
        if(&peer==&f||!peer.hp||peer.marine()||peer.airborne()||fabsf(peer.p.y-f.p.y)>1.4f)continue;
        V gap=flat(f.p-peer.p);
        float margin=info.extent.x+peer.info().extent.x+.51f;
        if(gap.sq()<margin*margin)wanted+=gap.unit()*(margin-gap.len())*4.f;
    }
    V v=mix(flat(f.v),wanted,f.burst?.6f:f.hurt?.055f:.18f);
    f.phase=std::remainder(f.phase+(.021f+.074f*v.len()),2*pi);
    if(dir.sq()>.01f&&(speed>.12f||other))
        f.yaw+=std::clamp(std::remainder(azimuth(dir)-f.yaw,360.f),-10.f,10.f);
    f.yaw=std::remainder(f.yaw,360.f);
    v.y=f.v.y;
    walkWild(f,v,obstacles);
}
