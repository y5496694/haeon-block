// The room binds this context during a planet step. Avatars do not own
// terrain while another player is active, so deaths are resolved after the
// sweep and under the victim's own visit to the planet.
struct PeerImpact {
    World* source;
    World* victim;
    Harm cause;
    float damage;
    V push,from;
};
struct Firefight {
    const vector<World*>& actors;
    vector<PeerImpact> queue;
    World* owner(const string& id)const{
        for(auto* w:actors)if(w->local==id)return w;
        return nullptr;
    }
    void add(World* who,World* victim,Harm cause,float damage,V push,V from){
        // Simultaneous pellets hit armour as a single volley. Distinct
        // shooters retain separate credit, even during the same tick.
        if(cause==Harm::Pellets)for(auto& hit:queue){
            if(hit.source==who&&hit.victim==victim&&hit.cause==cause){
                hit.damage+=damage;hit.push+=push;return;
            }
        }
        queue.push_back({who,victim,cause,damage,push,from});
    }
};
Firefight* fight=nullptr;
const Round* resolving=nullptr;
int respawnShield=0;
World* bulletOwner()const{
    if(!fight||!resolving||resolving->enemy||resolving->owner.empty())return nullptr;
    return fight->owner(resolving->owner);
}
void markStrike(HitKind kind){
    if(!fight||!resolving)confirmHit(kind);
    else if(auto* source=bulletOwner())source->yard->confirmHit(kind);
}
static V vitalCenter(const World& actor){
    return actor.player.feet+up*(actor.player.height*(actor.yard->driver>=0?.39f:.51f));
}
void aimAtPeers(const World& w,V from,V dir,bool enemy,ContactPoint& nearest)const{
    if(!fight)return;
    for(int i=0;i<int(fight->actors.size());++i){
        const auto& other=*fight->actors[i];
        if(!enemy&&(resolving?other.local==resolving->owner:&other==&w))continue;
        if(other.yard->respawnShield)continue;
        const auto& body=other.player;
        float radius=std::max(.49f,body.radius);
        float half=body.height*(other.yard->driver>=0?.39f:.5f);
        float t=rayBox(from-vitalCenter(other),dir,{radius,half,radius},nearest.distance);
        if(t<nearest.distance){nearest=ContactPoint{t};nearest.peer=i;}
    }
}
bool swingAtPeer(World& w,V hand,V forward,float nearest){
    if(!fight)return false;
    bool bat=item()==Bat;
    float reach=bat?4.5f:toolGroup(item())>=0?3.65f:3.15f;
    World* victim=nullptr;
    for(auto* other:fight->actors){
        if(other==&w||other->yard->respawnShield)continue;
        V d=vitalCenter(*other)-hand;
        float l=d.len();
        if(l>reach||l>=nearest||fabsf(d.y)>2.05f||dot(flat(d).unit(),forward)<(bat?.45f:.73f))continue;
        if(cover(hand,d.unit(),l).distance<l-.001f)continue;
        victim=other;nearest=l;
    }
    if(!victim)return false;
    float damage=bat?55.f:toolGroup(item())>=0?22.f:14.f;
    V axis=(vitalCenter(*victim)-hand).unit();
    fight->add(&w,victim,Harm::Sword,damage,flat(axis).unit()*(bat?6.f:2.3f),-axis);
    sparks.push_back({vitalCenter(*victim)-axis*.42f,11,false,-axis,true});
    combatSound(w,"hammer");
    return true;
}
void applyImpact(World& w,const PeerImpact& hit){
    if(schoolCreative)return;
    if(respawnShield)return;
    if(driver<0&&rowing<0){
        knock+=flat(hit.push);
        if(knock.len()>38)knock=knock.unit()*38;
        if(hit.push.y>0){
            w.player.velocity.y=std::max(w.player.velocity.y,hit.push.y);
            w.player.grounded=false;
            standingBlock=standingSeat=-1;
        }
    }
    if(hit.damage<=0||(!hit.source&&stun))return;
    auto before=armor;
    bool absorbed=before.absorb(hit.damage)<hit.damage;
    V where=w.player.feet;
    hurtPlayer(w,hit.damage,hit.cause,hit.from,true);
    if(hit.source&&hit.source!=&w){
        auto& history=hit.source->yard->tale.assaults;
        if(!history.contains(w.local))crimeAt(*hit.source,where,40);
        history[w.local]=300;
        if(respawnShield)crimeAt(*hit.source,where,300);
        auto& shooter=*hit.source->yard;
        if(absorbed)shooter.armorHit(before);
        shooter.confirmHit(respawnShield?KillHit:SoldierHit);
        if(respawnShield)note(*hit.source,"상대 탐험가 처치","crack");
    }
}
