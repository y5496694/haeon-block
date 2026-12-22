// A loose purse moves like an item, but is never a buildable catalog entry.
static constexpr int purseKind=-2;
static constexpr int ownerDelay=180;
static string dropOwner(const World& w){return w.local.empty()?"@solo":w.local;}
static string lootTitle(int kind){return kind==purseKind?"블록 코인":itemLabel(kind);}
static int pileLimit(int kind){return kind==purseKind?Chronicle::coinLimit:stackLimit;}
int discard=0;
bool personalBag()const{return voyage.active&&bagOpen&&!atBench&&!shelf;}
static int discardSize(int key){return key==45?1:key==46?10:key==47?-1:0;}
static string discardLabel(int size){return size<0?"전부":std::to_string(size)+"개";}
void giveAway(World& w,int kind){
    if(!personalBag()||!discard||driver>=0||grip>=0||w.state.yes("space"))return;
    const bool money=kind==purseKind;
    if(!money&&(kind<0||kind>=Count))return;
    int available=money?tale.coins:stock[kind];
    if(!available)return;
    int n=discard<0?available:std::min(discard,available);
    V start=w.player.feet+up*1.12f,aim=Q::axis(up,w.yaw*rad)*front;
    // Sweep the short release arc. No throwing a stack through a closed vault.
    float distance=std::min(1.95f,cover(start,aim,2.28f).distance-.33f);
    V at=start;
    for(float m=.16f;m<=distance;m+=.16f){
        V p=start+aim*m;
        if(voxelSolid(p)||voxelSolid(p-up*.18f)||voxelSolid(p+up*.18f))break;
        at=p;
    }
    if(money)tale.coins-=n;
    else{
        stock[kind]-=n-1;
        consume(kind);
    }
    dropItem(at,kind,n,dropOwner(w));
    discard=0;
    craftStatus=lootTitle(kind)+" "+std::to_string(n)+"개 내려놓음";
    voyage.notice=craftStatus;voyage.toast=72;
}
void spillInventory(World& w){
    if(!voyage.active)return;
    V at=w.player.feet;
    // On a fall through the bottom, leave the pile on the reachable surface.
    if(at.y<Voyage::base*Voyage::unit-1)at.y=road(at);
    if(voyage.orbital&&road(at)<10)at=Voyage::airlock()+V{0,0,4};
    tale.lastDeath=at;
    tale.deathPlanet=voyage.zone();
    auto owner=dropOwner(w);
    if(armor.tier)++stock[CopperVest+armor.tier-1];
    armor=Armor{};
    for(int k=0;k<Count;++k)if(stock[k]){
        dropItem(at+up*.94f,k,stock[k],owner);
        stock[k]=0;
    }
    if(tale.coins>0)dropItem(at+up*1.1f,purseKind,tale.coins,owner);
    tale.coins=0;
    std::fill(hot,hot+9,int(Hands));
    std::fill(handGrid,handGrid+9,-1);
    discard=bagPage=loading=0;
    bagOpen=bigMap=atBench=ring=false;
    station=buildRecipe=-1;
    armorFeedback=0;
    equip(0);
}
void lootState(World& w)const{
    auto& s=w.state;
    bool here=voyage.active&&tale.deathPlanet==voyage.zone();
    s["deathPlanet"]=voyage.active?tale.deathPlanet:-1;
    s["deathPoint"]=here?tale.lastDeath.json():J{};
    s["deathMeters"]=here?int(roundf((tale.lastDeath-w.player.feet).len())):-1;
    s["discardQty"]=personalBag()?discard:0;
    s["dropReady"]=personalBag()&&driver<0&&grip<0&&!s.yes("space");
    s["dropHint"]=discard?discardLabel(discard)+" 내려놓을 물품 선택":craftStatus.empty()?"물품 내려놓기":craftStatus;
}
