// Use the same clipped terrain boxes as the capsule solver. A swimmer can
// push off a shallow shelf or dry lip, but not open water or high cliffs.
void shoreStep(World& w,V desired,const Input& in,size_t first,size_t end){
    auto& h=w.player;
    if(!voyage.active||in.push||shoreLaunch||h.velocity.y>5.f||(!in.jump&&desired.sq()<.001f))return;
    V sample=h.feet+up*.1f;
    if(!waterAt(sample)||waterAt(h.feet+up*2.05f))return;
    float surface=0;
    if(!voyage.seaAt(sample)){
        Cell c=Voyage::gridAt(sample);
        const auto& waterCell=flow.at(c);
        surface=2.f*(c.y+1)-(waterCell.falling?.05f:.22f*waterCell.spread);
    }
    float reach=h.radius+(in.jump?.28f:.105f),rise=0;
    for(size_t i=first;i<end;++i){
        const auto& b=w.physics.bodies[i];
        float top=b.center.y+b.half.y;
        if(top<=h.feet.y+.08f||top>surface+(in.jump?2.02f:1.02f))continue;
        V toward=flat(b.center+clamp(h.feet-b.center,-b.half,b.half)-h.feet);
        if(toward.sq()>reach*reach||toward.sq()<.00001f)continue;
        if(!in.jump&&dot(desired,toward.unit())<.1f)continue;
        V lip=h.feet+toward+toward.unit()*.045f;
        lip.y=top+.04f;
        if(waterAt(lip+up*1.08f)||voxelSolid(lip)||voxelSolid(lip+up)||voxelSolid(lip+up*(h.height-.05f)))continue;
        rise=std::max(rise,top-h.feet.y);
    }
    // An empty hull has no seat to board. Let a swimmer jump onto its
    // deck to mount the battery and controls before the first launch.
    if(in.jump&&swimEnergy>0)for(int i=0;i<size();++i){
        if(!live(i)||carrying(i))continue;
        const auto& b=parts[i];
        if(!poweredHull(b.type)||!afloat(b.p))continue;
        float top=b.p.y+b.spec().h;
        if(top<surface-.1f||top>surface+2.02f||top<h.feet.y+.08f)continue;
        V onDeck=b.q().inverse()*(h.feet-b.p),half=b.half();
        V toward=flat(clamp(onDeck,-half,half)-onDeck);
        if(toward.sq()>reach*reach||toward.sq()<.00001f)continue;
        rise=std::max(rise,top-h.feet.y);
    }
    if(rise<=0)return;
    // A half-submerged sand step is waist-deep. Let the normal walking
    // controller take over as soon as the boot reaches it.
    if(!in.jump&&rise<=1.015f){
        if(swimming&&treadHeight(w,h.feet+desired*dt,first,end,h.feet.y+1.015f)>h.feet.y+.08f){
            swimming=false;h.grounded=true;h.velocity.y=0;
        }
        return;
    }
    float g=w.physics.gravity;
    h.velocity.y=std::max(in.jump?9.65f:0.f,sqrtf(2*g*(rise+(in.jump?.5f:.25f)))+g*dt*.5f);
    h.grounded=swimming=false;
    shoreLaunch=true;
}
bool hasPaddle()const{
    for(int k=WoodSpade;k<=GemSpade;++k)if(stock[k])return true;
    return false;
}
int boardTarget(const World& w)const{
    if(!voyage.active||driver>=0||live(rowing)||grip>=0||palette||bagOpen||wiring||source>=0)return -1;
    V feet=w.player.feet,from=feet+up*1.48f;
    bool wet=swimming||waterAt(feet+up*.1f);
    if(!wet&&(!live(aim)||parts[aim].type!=Rowboat))return -1;
    int target=-1;
    float best=1e6f;
    for(int i=0;i<size();++i){
        if(!live(i))continue;
        const auto& b=parts[i];
        if(b.type!=Rowboat&&b.type!=FloatPod&&!poweredHull(b.type))continue;
        if(!wet&&(i!=aim||b.type!=Rowboat))continue;
        V delta=b.center()-from,local=b.q().inverse()*(-delta);
        float dist=(local-clamp(local,-b.half(),b.half())).len();
        if(dist>(i==aim?5.f:2.5f))continue;
        float score=dist+(i==aim?0.f:6.f);
        if(score>=best)continue;
        auto hit=cover(from,delta.unit(),delta.len());
        if(hit.terrain||hit.wall>=0)continue;
        int seatId=i;
        if(poweredHull(b.type)||b.type==FloatPod){
            auto group=groups();
            if(hit.part>=0&&!group.same(hit.part,i))continue;
            seatId=-1;
            float nearest=81.f;
            for(int j=0;j<size();++j)if(seating(j)&&!reservedSeats.contains(j)&&group.same(i,j)&&!wheelOwner(j)){
                float d=(feet-parts[j].p).sq();
                if(d>=81.f)continue;
                if(b.type==Submarine&&parts[j].type==Control)d-=90.f;
                if(j==aim)d-=180.f;
                if(d<nearest){seatId=j;nearest=d;}
            }
            if(seatId<0)continue;
        }else if(hit.part>=0&&hit.part!=i)continue;
        best=score;target=seatId;
    }
    return target;
}
void boardFromWater(World& w,int i){
    require(!reservedSeats.contains(i),"이미 탑승 중입니다");
    swimming=underwater=shoreLaunch=false;
    if(seating(i)){seat(w,i,true);return;}
    rowing=i;w.yaw=parts[i].yaw;
    w.player.velocity=knock=inheritedMotion={};
    w.player.grounded=false;
    standingSeat=standingBlock=-1;
}
