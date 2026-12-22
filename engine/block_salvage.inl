// The chart belongs to the sea, not to the person who killed the captain.
// Missing captains in older saves also unlock the chart. A cache ID remains
// spent after the physical chest is emptied, carried away or broken.
struct Chart { int mask=0; string cache; } salvage;
int echoIndex=-1,echoFrames=0;
bool chartActive()const{
    if(flagship.empty()||!voyage.active||voyage.orbital)return false;
    auto it=townsfolk.find("corsair0");
    return it==townsfolk.end()||it->second.hp<=0;
}
void reportSalvage(World& w,const string& msg,V at,float radius){
    if(fight){
        for(auto* peer:fight->actors)
            if((peer->player.feet-at).sq()<radius*radius)note(*peer,msg);
    }else note(w,msg);
}
V sounding(int n)const{
    static constexpr V wrecks[]={{-85,-54,-9},{-83,-56,-17},{-83,-58,13},{-75,-62,-5}};
    if(n==2){
        if(!salvage.cache.empty()){
            int id=index(salvage.cache);
            if(live(id))return parts[id].p;
        }
        return wrecks[voyage.planet];
    }
    return n==0?V{-79,-35,2}:V{-67,-42,-19};
}
int closestEcho(V feet)const{
    if(!chartActive())return -1;
    if(salvage.mask==3){
        if(!salvage.cache.empty()){
            auto box=lockers.find(salvage.cache);
            if(box==lockers.end()||!box->second.contains(DeepPearl)||!live(index(salvage.cache)))return -1;
        }
        return 2;
    }
    if(salvage.mask)return salvage.mask==1?1:0;
    return (sounding(1)-feet).sq()<(sounding(0)-feet).sq()?1:0;
}
void placeSalvage(World& w,V origin){
    // Try whole seabed cells, in expanding squares. Never overwrite a
    // player's building or materialise the chest around a submerged diver.
    Part chest;chest.type=Chest;chest.paint=1;
    for(int r=0;r<=4;++r)for(int i=-r;i<=r;++i)for(int j=-r;j<=r;++j){
        if(std::max(abs(i),abs(j))!=r)continue;
        V p{origin.x+2*i,-.25f,origin.z+2*j};
        p.y=terrainHeight(p);
        if(p.y>-30||!voyage.seaAt(p+up*1.8f)||!voxelSolid(p-up*.25f))continue;
        chest.p=p;
        if(blocked(chest)||playerInside(chest,w.player)||occupiedByPeer(chest,w))continue;
        salvage.cache=chest.id=nextId();
        parts.push_back(chest);
        lockers[chest.id]={{DeepPearl,4},{Carbon,3},{UraniumBar,1},{Oxygen,2},{GoldBar,5}};
        reportSalvage(w,"검은돛 보물 발견  ·  심해 진주는 해저 마을에서 비싸게 팔립니다",p,85);
        return;
    }
}
void surveyTrench(World& w){
    V feet=w.player.feet;
    int n=closestEcho(feet);
    if(n<0||!voyage.playing()||feet.y>-20||!voyage.seaAt(feet+up)||health<=0){
        echoFrames=0;return;
    }
    V site=sounding(n);
    float d=(site-feet).sq();
    if(n==2){
        echoFrames=0;
        if(salvage.cache.empty()&&d<20*20&&(voyage.clock%15==0||d<7*7))placeSalvage(w,site);
        return;
    }
    // Only the pilot runs the transducer. Multiple crew members cannot
    // speed it up. Swimmers can read the pulse by approaching the core.
    bool powered=live(driver)&&!passenger()&&w.state.yes("submarine")&&w.state.yes("subPower");
    if((!powered&&(!underwater||live(driver)))||d>(powered?10*10:4*4)){
        echoFrames=0;return;
    }
    int key=voyage.planet*2+n;
    if(key!=echoIndex){echoIndex=key;echoFrames=0;}
    if(++echoFrames<60)return;
    echoFrames=0;
    salvage.mask|=1<<n;
    reportSalvage(w,salvage.mask==3?"신호 2/2  ·  금색 표식 아래에 보물이 있습니다":
        "신호 1/2  ·  다음 심해 신호를 찾으세요",site,110);
}
void salvageInfo(World& w,J& s)const{
    V feet=w.player.feet;
    int n=closestEcho(feet);
    if(n<0||!s.str("seaThreat").empty()||s.yes("inHabitat")||s.num("harborDepth"))return;
    V site=sounding(n);
    float range=(site-feet).len();
    if(range>95||(!s.yes("submarine")&&!swimming&&feet.y>2))return;
    string msg=n==2?"보물":string("심해 신호 ")+(salvage.mask?"1/2":"0/2");
    if(n!=2&&echoFrames&&echoIndex==voyage.planet*2+n)msg="신호 해독  "+std::to_string(echoFrames*100/60)+"%";
    else if(n==2&&range<5&&live(driver))msg="보물 상자  ·  하차 후 열기";
    else{
        msg+="  ·  "+std::to_string(int(range+.5f))+"m";
        if(site.y<0)msg+="  ↓"+std::to_string(int(-site.y+.5f))+"m";
    }
    s["waterInfo"]=msg;
}
