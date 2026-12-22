// Equipment is separate from the hotbar. Damage and the recovery timer
// follow the wearer so swapping two identical vests never restores a shield.
static bool armorItem(int k){return k>=CopperVest&&k<=StarVest;}
struct Armor {
    int tier=0,delay=0;
    float charge=1;
    static int capacity(int level){
        constexpr int hp[]={0,20,40,60,85};
        return hp[std::clamp(level,0,4)];
    }
    int maximum()const{return capacity(tier);}
    float points()const{return charge*maximum();}
    int display()const{return int(ceilf(points()-.0001f));}
    float absorb(float amount){
        if(!tier||amount<=0)return amount;
        delay=300;
        float left=points()-amount;
        charge=std::max(0.f,left)/maximum();
        return std::max(0.f,-left);
    }
    void tick(){
        if(delay)--delay;
        else if(charge<1)charge=std::min(1.f,charge+1.f/480.f);
    }
    J save()const{return J{{"tier",tier},{"charge",charge},{"delay",delay}};}
    void load(const J& s,int fallback=0){
        tier=std::clamp(s.integer("tier",fallback),0,4);
        charge=std::clamp(s.num("charge",1),0.f,1.f);
        delay=std::clamp(s.integer("delay"),0,300);
    }
};
Armor armor;
int armorFeedback=0,armorTargetTier=0,armorTargetLeft=0;
float shieldLoss=0;
void armorHit(const Armor& plates){
    armorFeedback=40;
    armorTargetTier=plates.tier;
    armorTargetLeft=plates.display();
}
void armorStatus(J& s)const{
    s["armorTier"]=armor.tier;s["armorHP"]=armor.points();s["armorMax"]=armor.maximum();
    s["armorDelay"]=armor.delay;s["armorLoss"]=painTicks?shieldLoss:0.f;
    s["armorLabel"]=armor.tier?itemLabel(CopperVest+armor.tier-1):"";
    s["armorHitTier"]=armorFeedback?armorTargetTier:0;
    s["armorHitLeft"]=armorFeedback?armorTargetLeft:0;
    s["armorHitText"]=armorFeedback?std::to_string(armorTargetTier)+"급 방어구 "+
        (armorTargetLeft?std::to_string(armorTargetLeft)+" / "+std::to_string(Armor::capacity(armorTargetTier)):"파괴"):"";
}
void changeArmor(World& w,int next){
    if(next<0||next>4)return;
    int k=CopperVest+next-1,old=armor.tier;
    if(old==next)next=0;
    if(voyage.active){
        if(next&&stock[k]<=0)return;
        if(next)consume(k);
        if(old)++stock[CopperVest+old-1];
    }
    armor.tier=next;
    note(w,next?itemLabel(k)+" 장착":"방어구 해제");
}
void armorSlot(World& w){
    if(armor.tier||!voyage.active){changeArmor(w,voyage.active?0:(armor.tier+1)%5);return;}
    for(int i=StarVest;i>=CopperVest;--i)if(stock[i]){changeArmor(w,i-CopperVest+1);return;}
    note(w,"작업대에서 방어구를 만들어 보세요");
}
