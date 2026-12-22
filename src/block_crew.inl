// A shared world steps a chassis exactly once. The player holding its
// control seat provides the axes, camera and throttle for this step.
Input driveOrder;
// All walkers use the same two deck poses. The first actor owns the shared
// part list during integration, but each actor owns their boots and facing.
struct DeckContact {
    int support=-1;
    float yaw=0;
    V local,feet,velocity;
} deckContact;
void captureDeck(World& actor)const{
    auto& rider=*actor.yard;
    auto& contact=rider.deckContact;
    contact={};
    resolveSupport(actor.player,rider);
    int id=rider.standingBlock;
    if(!live(id))return;
    const auto& deck=parts[id];
    contact.support=id;
    contact.feet=actor.player.feet;
    contact.local=deck.q().inverse()*(contact.feet-deck.p);
    contact.yaw=deck.yaw;
}
void carryOnDeck(World& actor)const{
    auto& rider=*actor.yard;
    auto& contact=rider.deckContact;
    int id=contact.support;
    if(id<0||id!=rider.standingBlock)return;
    if(!live(id)||carrying(id)||!actor.player.grounded||actor.player.feet!=contact.feet){
        rider.standingBlock=rider.standingSeat=-1;
        contact={};
        return;
    }
    const auto& deck=parts[id];
    V point=deck.p+deck.q()*contact.local;
    contact.velocity=(point-contact.feet)/dt;
    actor.player.feet=point;
    float turn=std::remainder(deck.yaw-contact.yaw,360.f);
    actor.yaw=std::remainder(actor.yaw+turn,360.f);
    if(fight)rider.helmYaw=std::remainder(rider.helmYaw+turn,360.f);
}

float helmYaw=0,helmPitch=0;
World* pilotOf(int root,Groups& group,World& owner) const {
    auto helm=[&](const BlockYard& y){
        return live(y.driver)&&parts[y.driver].type==Control&&group.same(root,y.driver);
    };
    if(helm(*this))return &owner;
    if(fight)for(auto* p:fight->actors)if(helm(*p->yard))return p;
    auto rowingHere=[&](const BlockYard& y){
        return live(y.rowing)&&parts[y.rowing].type==Rowboat&&group.same(root,y.rowing);
    };
    if(rowingHere(*this))return &owner;
    if(fight)for(auto* p:fight->actors)if(rowingHere(*p->yard))return p;
    return nullptr;
}
bool turretView(const World& w)const{
    return fight?w.yard->mountIndex>=0:mountAiming();
}
void followTurn(World& w,float yaw,float pitch){
    auto& rider=*w.yard;
    rider.helmYaw=std::remainder(rider.helmYaw+std::remainder(w.yaw-yaw,360.f),360.f);
    rider.helmPitch=std::remainder(rider.helmPitch+std::remainder(w.pitch-pitch,360.f),360.f);
}
bool strikePedestrian(World& person,World* pilot,const Part& b,V velocity,float mass,int id,Groups& group){
    auto& y=*person.yard;
    if(y.driver>=0||y.rowing>=0||y.stun||y.respawnShield||
        (live(y.standingBlock)&&group.same(y.standingBlock,id)))return false;
    auto& body=person.player;
    V offset=body.feet-b.center(),half=b.half();
    if(offset.sq()>(half+one*3.4f).sq())return false;
    V local=b.q().inverse()*offset;
    if(local.y>=half.y||local.y+body.height<=-half.y||
       flat(local-clamp(local,-half,half)).sq()>body.radius*body.radius)return false;
    // Allow the character to land on a moving deck.
    if(local.y>=half.y-.16f&&body.velocity.y<=0&&velocity.y>=0&&velocity.y<5.5f&&
       fabsf(local.x)<=half.x&&fabsf(local.z)<=half.z)return false;
    for(auto& event:fight->queue)if(event.victim==&person&&event.cause==Harm::Collision)return false;
    float impact=(velocity.len()-5.5f)*std::clamp(mass*.365f,.3f,3.5f);
    V pulse=flat(velocity).unit()*std::min(38.f,impact*1.08f);
    pulse.y=std::clamp(impact*.53f+velocity.y*.12f,2.f,17.f);
    fight->add(pilot,&person,Harm::Collision,impact*2.4f,pulse,-velocity.unit());
    return true;
}
