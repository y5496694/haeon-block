// Dens belong to a cave sector. Reuse one home key for all explorers,
// even when an animal follows someone into the next gallery.
bool denRoom(const Animal& f)const{
    if(!wildBed(f,f.home))return false;
    for(V side:{right,-right,front,-front}){
        V shoulder=f.home+side*(f.info().extent.x*.85f);
        if(voxelSolid(shoulder)||voxelSolid(shoulder+up*.84f))return false;
    }
    for(auto& part:parts)if(part.alive&&(part.center()-f.home).sq()<16)return false;
    return true;
}
void seedDens(V origin){
    if(origin.y>-14||origin.y<-70||voyage.seaAt(origin+up))return;
    auto near=Voyage::cavernCentre(Voyage::cell(origin.x),Voyage::cell(origin.z));
    auto place=[&](int type,int x,int layer,int z,unsigned seed){
        Animal f;
        f.species=type;
        f.p=f.home=Cell{x,layer,z}.center()+up*(f.info().extent.y-1);
        float distance=(origin-f.home).sq();
        if(distance>36*36||distance<3.4f*3.4f||fabsf(origin.y-f.home.y)>18)return;
        if(!voyage.chunks.contains(Voyage::key(x,z))||voyage.protectedCave(x,z))return;
        if(fight)for(auto* peer:fight->actors)
            if((peer->player.feet-f.home).sq()<3.4f*3.4f)return;
        for(auto& other:wildlife)if(other.cavern()&&(other.home-f.home).sq()<1)return;
        if(voyage.atMine(f.home)||!denRoom(f))return;
        f.hp=f.info().health;
        f.yaw=type==CaveBear?90.f:180.f;
        f.phase=float(seed%628)*.01f;
        wildlife.push_back(f);
    };
    for(int dx=-32;dx<=32;dx+=32)for(int dz=-32;dz<=32;dz+=32){
        int x=near.first+dx,z=near.second+dz;
        unsigned h=Voyage::hash(x+voyage.planet*19,z-313);
        bool first=!voyage.planet&&x==11&&z==-7;
        if(first||h%3==1)place(CaveBear,x+3,Voyage::galleryY,z,h);
        if(first||(h>>7)%3==0)place(RedRaptor,x+14,Voyage::abyssY,z-9,h>>4);
    }
}
void denTurn(World& w,Animal& f,const vector<Solid>& obstacles){
    const bool bear=f.species==CaveBear;
    const auto& info=f.info();
    if(f.fed&&!--f.fed)f.friendId.clear();
    if(f.anger)--f.anger;
    World* target=nullptr;
    float best=1.e6f;
    bool baited=false;
    auto notice=[&](World& visitor){
        if(visitor.yard->driver>=0||visitor.yard->respawnShield||visitor.yard->swimming||visitor.yard->health<=0)return;
        V toward=vitalCenter(visitor)-f.p;
        float d=toward.sq();
        bool tempted=bear&&!f.anger&&visitor.yard->item()==Fillet;
        float reach=f.anger?19.f:tempted?9.f:f.hunting?(bear?12.f:19.f):bear?6.9f:13.8f;
        if(d>=reach*reach||fabsf(toward.y)>3.3f||(visitor.player.feet-f.home).sq()>24*24)return;
        if((f.burst||f.windup)&&flat(toward).sq()>1&&dot(flat(toward).unit(),f.rush)<(bear?.18f:.35f))return;
        if(d>=best||cover(f.p,toward.unit(),toward.len()).distance<toward.len()-.015f)return;
        target=&visitor;best=d;baited=tempted;
    };
    if(!f.fed){
        if(fight)for(auto* peer:fight->actors)notice(*peer);
        else notice(w);
    }
    f.hunting=target&&!baited;
    float clock=voyage.clock*.013f+f.home.z*.18f;
    V route=flat(f.home-f.p)+(bear?V{3.35f*cosf(clock),0,.84f*sinf(clock)}:
                                    V{.66f*sinf(clock),0,3.83f*cosf(clock)});
    V dir=route.unit();
    float speed=f.fed?0.f:std::min(1.f,route.len())*info.speed*(bear?.35f:.56f);
    if(!target&&flat(f.home-f.p).sq()<18&&sinf(clock*1.59f)>.39f)speed=0;
    V to=target?vitalCenter(*target)-f.p:V{};
    if(baited&&!f.burst){
        f.windup=0;dir=flat(to).unit();
        // Leave space for the projecting snout in portrait first-person view.
        speed=std::clamp((flat(to).len()-3.66f)*2.5f,0.f,info.speed*.81f);
    }else if(f.burst){
        // Once committed, the attack never turns to follow a sidestep.
        --f.burst;dir=f.rush;speed=bear?3.65f:12.2f;
        if(target&&to.sq()<=info.reach*info.reach&&fabsf(to.y)<1.9f&&
           (flat(to).sq()<=1||dot(flat(to).unit(),dir)>(bear?.23f:.47f))){
            Harm cause=bear?Harm::Collision:Harm::Bite;
            V impulse=dir*(bear?9.f:5.f)+up*(bear?3.7f:2.f);
            if(fight)fight->add(nullptr,target,cause,info.damage,impulse,-to);
            else{hurtPlayer(w,info.damage,cause,-to);knock+=impulse;}
            f.burst=0;speed=0;f.v=-dir*2;
        }
    }else if(f.windup){
        dir=f.rush;speed=0;
        if(!--f.windup){
            f.burst=bear?13:23;f.cool=bear?131:99;
            if(!bear&&voxelSolid(f.p-up*(info.extent.y+.08f))){
                // A target standing on the first stair needs the higher arc.
                // Leave the rock ceiling and landing collision to walkWild.
                f.v.y=to.y>.45f?8.7f:4.6f;
            }
        }
    }else if(target){
        dir=flat(to).unit();
        float distance=flat(to).len();
        if(f.cool>(bear?68:56)){dir=-dir;speed=info.speed*.57f;}
        else if(!f.cool&&distance<(bear?3.4f:5.9f)&&fabsf(to.y)<1.85f){
            f.windup=bear?42:27;f.rush=dir.sq()>.5f?dir:f.facing()*front;speed=0;
        }else speed=std::clamp((distance-(bear?2.25f:3.4f))*2.85f,0.f,info.speed);
    }
    V velocity=mix(flat(f.v),dir*speed,f.burst?.68f:f.hurt?.08f:.23f);
    velocity.y=f.v.y;
    f.phase=std::remainder(f.phase+.014f+flat(velocity).len()*(bear?.049f:.065f),2*pi);
    if((speed>.1f||target||f.windup)&&dir.sq()>.01f)
        f.yaw=std::remainder(f.yaw+std::clamp(std::remainder(azimuth(dir)-f.yaw,360.f),-12.f,12.f),360.f);
    walkWild(f,velocity,obstacles);
}
void denInfo(World& w)const{
    auto& s=w.state;
    const Animal* closest=nullptr;
    float best=19*19;
    int count=0;
    if(w.player.feet.y<-12)for(const auto& f:wildlife){
        if(!f.hp||!f.cavern())continue;
        V d=f.p-w.player.feet;
        if(fabsf(d.y)>6||d.sq()>36*36)continue;
        ++count;
        if(!f.hunting||d.sq()>=best)continue;
        best=d.sq();closest=&f;
    }
    s["denLife"]=count;
    s["denThreat"]="";
    if(!closest)return;
    bool bear=closest->species==CaveBear;
    string warning=string(closest->info().name)+(closest->windup||closest->burst?
        (bear?" 앞발 공격!":" 도약!"):" 접근");
    s["denThreat"]=warning;
    s["waterInfo"]=warning+"  ·  "+std::to_string(int(sqrtf(best)+.5f))+" m";
}
