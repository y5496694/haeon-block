// Hotbar assignments use stable catalogue keys in saves. Each world owns its
// own stock, constructed parts, wiring and terrain differences.
J alternate;
#include "block_catalogue.inl"
bool inScene()const{return voyage.active&&!voyage.playing();}
bool terrainEnabled()const{return !voyage.chunks.empty();}
static string itemKey(int n){
    static constexpr const char* keys[]={"@hammer","@join","@bat","@wire","@gun","@hand"};
    return n>=0&&n<Count?catalog[n].key:n>=Count&&n<=Hands?keys[n-Count]:"@hand";
}
static int lookupItem(const string& name){
    for(int k=0;k<=Hands;++k)if(itemKey(k)==name)return k;
    return Hands;
}
void equip(int n){
    if(grip>=0||n<0||n>8)return;
    int k=hot[n];
    if(k<0||k>Hands)k=Hands;
    if(voyage.active&&k>=Count&&k!=Hands)k=Hands;
    if(voyage.active&&k<Count&&!stock[k]){k=Hands;hot[n]=Hands;}
    if(k<Count)selectPart(actual(k));
    else choose(k==Wire||k==Hands?0:k-Count);
    equipped=k;activeSlot=n;wiring=k==Wire||k==WireKit;
    if(k>=RifleKit&&k<=SniperKit){if(gun!=k-RifleKit)loading=0;gun=k-RifleKit;}
    if(k<Count)selection=actual(k);
}
void consume(int kind){
    if(schoolCreative||!voyage.active||stock[kind]<=0||--stock[kind])return;
    for(int& slotKind:hot)if(slotKind==kind)slotKind=Hands;
    if(equipped==kind){equipped=Hands;wiring=false;source=-1;zoom=0;}
    bagPage=std::min(bagPage,pages()-1);
}
void refund(int kind,int count=1){
    if(kind<0||kind>=Count)return;
    stock[kind]+=count;
    if(voyage.active)quests.credit(kind,stock[kind]);
    if(voyage.active&&!armorItem(kind)&&std::find(hot,hot+9,kind)==hot+9)
        for(int j=1;j<9;++j)if(hot[j]==Hands){hot[j]=kind;break;}
    voyage.notice=string(catalog[kind].label)+"  +"+std::to_string(count);
    voyage.toast=61;
}
J saveKit()const{
    J bar=A{},owned=J::obj();
    for(int k:hot)bar.push(itemKey(k));
    for(int i=0;i<Count;++i)if(stock[i])owned[catalog[i].key]=stock[i];
    return J{{"armor",armor.save()},{"tale",tale.save()},{"guide",quests.save()},{"blueprint",buildRecipe},{"paintChoice",blockColor},{"drops",saveDrops()},{"survival",voyage.active},{"bar",bar},{"stock",owned},{"focus",activeSlot},
             {"equipped",equipped<0?"":itemKey(equipped)},{"first",firstPerson},{"skyTrip",skyTrip},{"skySeat",skySeat},{"landAt",landAt},{"row",bagPage},{"hunger",fullness},{"fruit",leafPicks},{"ecology",saveEcology()}};
}
void restoreEquipped(const J& kit){
    activeSlot=std::clamp(kit.integer("focus"),0,8);
    for(int j=0;j<9&&j<int(kit.at("bar").size());++j)hot[j]=lookupItem(kit.at("bar")[j].text());
    if(!kit.str("equipped").empty())equipped=lookupItem(kit.str("equipped"));
    if(voyage.active&&(equipped<0|| (equipped>=Count&&equipped!=Hands)))equipped=Hands;
    if(placing())selection=actual(equipped);
}
void loadKit(World& w,const J& s,bool survival,Voyage* previous=nullptr){
    corridor={};
    alternate=s.at("otherMode");
    auto& kit=s.at("playKit");
    buildRecipe=kit.integer("blueprint",-1);blockColor=std::clamp(kit.integer("paintChoice"),0,6);
    armor.load(kit.at("armor"));
    firstPerson=kit.yes("first");loadDrops(kit.at("drops"));
    fullness=std::clamp(kit.num("hunger",100),0.f,100.f);leafPicks=std::clamp(kit.integer("fruit"),0,2);
    bagPage=std::clamp(kit.integer("row",4*kit.integer("page")),0,int(Count));
    for(int i=0;i<Count;++i)stock[i]=std::clamp(kit.at("stock").integer(catalog[i].key),0,100000000);
    bagPage=std::min(bagPage,pages()-1);
    if(s.has("playKit")){voyage.preserveSites(s);voyage.preserveMineParts(s);voyage.preserveSkyParts(s);voyage.restore(s.at("voyage"),previous);}
    voyage.active=survival;
    if(survival){
        skyTrip=voyage.skyAxis?std::clamp(kit.integer("skyTrip"),-3,3):0;
        skySeat=std::clamp(kit.integer("skySeat"),0,7);
        landAt=std::max(0,kit.integer("landAt"));
        quests.load(kit.at("guide"));tale.load(kit.at("tale"));dragon.load(s.at("dragon"));
        for(int i=0;i<8;++i)surfaces[i]=s.at("surfaces")[i];
        std::fill(hot,hot+9,int(Hands));
        voyage.started=true;
        water={0,0,0};waterHalf={500000,0,500000};hill={};extent=500000;
        equipped=Hands;w.spawn={.75f,Voyage::floorY,4.25f};
        if(!s.has("voyage"))voyage.pos=w.spawn;
    }else if(w.data.at("blocks").yes("castle")){
        voyage.landscape(w);voyage.pos=w.player.feet;
    }
    if(survival||w.data.at("blocks").yes("castle"))voyage.stream();
    // Older creative saves can contain cut supports still holding scenery.
    if(!survival)for(auto& [key,edits]:voyage.edits)if(voyage.chunks.contains(key))
        for(auto [a,t]:edits)if(!t&&Voyage::base+a/256>=0)lostSupports.push_back({key.first*16+(a&15),Voyage::base+a/256,key.second*16+((a>>4)&15)});
    loadEcology(w,kit.at("ecology"));
    if(voyage.orbital&&homeBed.empty())w.spawn=homePoint=Voyage::airlock();
}
void switchWorld(World& w,bool survival){
    if(survival==voyage.active)return;
    J dest=std::move(alternate);alternate=J{};
    bagOpen=palette=bigMap=false;
    J currentSave=save();
    currentSave["pausedFeet"]=w.player.feet.json();
    currentSave["pausedLook"]=A{w.pitch,w.yaw};
    currentSave["pausedTime"]=w.frame;
    currentSave["pausedVelocity"]=w.player.velocity.json();
    currentSave["pausedSpawn"]=w.spawn.json();
    currentSave["pausedGround"]=w.player.grounded;
    if(!dest.object())dest=J{{"playKit",J{{"survival",true}}},{"parts",A{}},{"links",A{}},{"wires",A{}},{"toolLayout",2}};
    auto best=raidBest;
    stand(w);
    w.spawn=vec(dest.at("pausedSpawn"),{.75f,Voyage::floorY,4.25f});
    w.player.feet=vec(dest.at("pausedFeet"),w.spawn);
    w.player.velocity=vec(dest.at("pausedVelocity"));
    w.player.grounded=dest.yes("pausedGround",true);
    w.pitch=dest.at("pausedLook")[0].f(-16);
    w.yaw=dest.at("pausedLook")[1].f();
    w.frame=dest.integer("pausedTime");
    w.state=J::obj();
    auto next=std::make_unique<BlockYard>(w,dest);
    *this=std::move(*next);
    alternate=std::move(currentSave);
    mergeRaidBest(w,best);
    w.message.clear();w.prompt.clear();
    sync(w);
}
bool voyageTick(World& w,const Input& in){
    auto has=[&](const string& k){return std::find(in.buttons.begin(),in.buttons.end(),k)!=in.buttons.end();};
    if(has("Title")||has("TitlePortrait")){
        switchWorld(w,true);
        voyage.cover=true;voyage.portraitCover=has("TitlePortrait");voyage.panel=13;voyage.clock=557;
        voyage.pos=Voyage::plaza({68,14});voyage.stream();
        voyage.hud(w);return true;
    }
    if(voyage.cover){
        if(!has("Story")&&!has("Yard"))return true;
        voyage.cover=false;voyage.panel=0;voyage.clock=0;
        voyage.pos=w.player.feet;voyage.stream();
        voyage.hud(w);
    }
    for(auto& b:in.buttons)if(b=="Story"||b=="Yard"){
        switchWorld(w,b=="Story");return true;
    }
    if(inScene()){
        ++w.frame;voyage.update(w,in);
        if(voyage.playing()){quests.speak();w.player.feet=voyage.pos;target(w);sync(w);}
        else {voyage.hud(w);questState(w.state);}
        return true;
    }
    if(voyage.active&&scriptTick(w,in))return true;
    if(voyage.active&&!tale.cities.empty()&&bagOpen&&!shelf&&(has("K")||(has("LMB")&&in.hover==43))){
        bagOpen=false;quests.open=true;tale.page=int(tale.cities.size())-1;sync(w);return true;
    }
    if(!onShuttle()&&voyage.hasGuide()&&!bagOpen&&!bigMap&&!palette){
        if(quests.open||has("K")||has("QuestToggle")){
            int row=has("LMB")&&in.hover>=240&&in.hover<240+citizens?in.hover-240:-1;
            if(quests.open&&tale.page>=0)for(int i=0;i<citizens;++i)
                if(has(std::to_string(i+1)))row=i;
            if(has("K")){quests.open=!quests.open;tale.page=quests.open&&tale.tracking()?tale.trackedTown:-1;}
            else if(quests.open&&row>=0&&tale.page>=0)tale.trackRow(row);
            else if(quests.open&&(in.wheel||has("Prev")||has("Next")||has("LMB"))){
                int pages=1+int(tale.cities.size());
                int delta=in.wheel?-in.wheel:has("Prev")?-1:1;
                tale.page=(tale.page+1+pages+std::clamp(delta,-1,1))%pages-1;
            }
            else if(has("Close")||has("RMB"))quests.open=false;
            else if(has("QuestToggle")&&!quests.open)quests.folded=!quests.folded;
            sync(w);return true;
        }
    }
    if(!onShuttle()&&(has("Tab")||has("Inventory"))&&!palette&&grip<0&&driver<0){
        if(shelf)closeShelf();else if(bagOpen)bagOpen=false;else openBag();
        sync(w);return true;
    }
    if(bagOpen){
        int pick=in.hover;
        if(!shelf)for(int n=0;n<9;++n)if(has(std::to_string(n+1)))equip(n);
        int delta=in.wheel? -in.wheel:has("Prev")?-1:has("Next")?1:0;
        if(delta&&atBench&&pick==90){
            int row=std::clamp(5*benchPage+planOffset+delta,0,maxPlanRow());
            benchPage=row/5;planOffset=row%5;
        }else if(delta)bagPage=std::clamp(bagPage+delta,0,pages()-1);
        if(shelf){
            if(has("Close")||has("RMB"))closeShelf();
            else if(has("LMB"))browseShelf(w,pick);
        }else if(has("Close")||has("RMB"))bagOpen=false;
        else if(has("LMB")){
            if(personalBag()&&pick>=45&&pick<=47){
                int size=discardSize(pick);
                discard=discard==size?0:size;craftStatus.clear();
            }
            else if(personalBag()&&pick==48)giveAway(w,purseKind);
            else if(personalBag()&&discard&&pick>=0&&pick<pageSize())giveAway(w,bagItem(pick+columns()*bagPage));
            else if(pick>=120&&pick<129)equip(pick-120);
            else if(pick==40||pick==41)bagPage=(bagPage+pages()+(pick==40?-1:1))%pages();
            else if(pick==42)bagOpen=false;
            else if(pick==44)armorSlot(w);
            else if(pick>=50)craftFromBag(w,pick);
            else if(pick>=0&&pick<pageSize()){
                int kind=bagItem(pick+columns()*bagPage);
                if(station==Chest&&kind>=0&&kind<Count&&stock[kind]>0){
                    moveStack(kind,true);
                }else if(armorItem(kind))changeArmor(w,kind-CopperVest+1);
                else if(kind>=0){
                    hot[activeSlot]=kind;equip(activeSlot);
                    note(w,std::to_string(activeSlot+1)+(kind==Hands?"번 칸 비움":"  "+itemLabel(kind)));
                }
            }
        }
        sync(w);return true;
    }
    if(has("M")||has("Map")){bigMap=!bigMap;sync(w);return true;}
    if(bigMap){
        if(has("Close"))bigMap=false;
        sync(w);return true;
    }
    if(terrainEnabled()){voyage.pos=w.player.feet;voyage.stream();}
    if(!voyage.active)return false;
    ++w.frame;++voyage.clock;quests.speak();
    if(dragon.phase&&live(driver)&&w.state.yes("space")){
        dragonTick(w,in);sync(w);return true;
    }
    V prev=w.player.feet;
    living(w,in);hungerTick(w,in);
    tick(w,in);
    explore(w,prev);watchRift(w);
    settlePlacedBlocks();
    if(voyage.coastDirty)refreshWater();
    voyage.pos=w.player.feet;voyage.look={w.pitch,w.yaw,0};
    voyage.stream();
    return true;
}
static const vector<int>& creativeItems(){
    static const auto items=[](){
        vector<int> list{Hands,Hammer,Joiner,Bat,Wire,Gun};
        for(int i=Ramp1;i<=Ramp8;++i)list.push_back(i);
        for(int i=TurfCube;i<=MarkerCube;++i)list.push_back(i);
        for(int i=0;i<Count;++i)
            if(!oldBody(i)&&!smallWood(i)&&!(i>=TurfCube&&i<=Ramp8))list.push_back(i);
        return list;
    }();
    return items;
}
int bagItem(int n)const{
    if(shelf){const auto& items=shelfItems(shelfGroup);return n>=0&&n<int(items.size())?items[n]:-1;}
    if(!voyage.active){
        const auto& items=creativeItems();
        return n>=0&&n<int(items.size())?items[n]:-1;
    }
    if(n==0)return Hands;
    for(int i=0;i<Count;++i)if(stock[i]&&!--n)return i;
    return -1;
}
int columns()const{return 8;}
int pageSize()const{return 4*columns();}
int pages()const{
    int n=shelf?int(shelfItems(shelfGroup).size()):voyage.active?1+int(std::count_if(stock,stock+Count,[](int i){return i>0;})):int(creativeItems().size());
    return std::max(1,(n+columns()-1)/columns()-3);
}
int bagAt(float x,float y)const{
    if(y>=692&&y<782&&x>=-369&&x<369)return 30+int((x+369)/82);
    if(voyage.active&&station==Chest&&atBench&&y>=570&&y<=625){
        if(x>=-426&&x<-208)return 85;
        if(x>=245&&x<426)return 86;
        return -1;
    }
    if(personalBag()&&y>=570&&y<=625&&x>=-94&&x<426)return 45+int((x+94)/130);
    if(y>=570&&y<=625)return shelf&&x>=-426&&x<426?shelfFirst+int((x+426)/142):-1;
    if(!shelf&&x>=-311&&x<=-176&&y>=118&&y<=184)return 44;
    if(voyage.active&&y>=114&&y<=192&&x>-160&&x<315)return 43;
    if(y>=122&&y<=184&&x>324&&x<426)return 42;
    if(x<-426||x>=426||y<200||y>=560)return -1;
    if(!voyage.active)return int((x+426)/142)+6*int((y-200)/90);
    if(x<126)return int((x+426)/138)+4*int((y-200)/90);
    if(atBench){
        if(y>=250&&y<500)return 60+int((y-250)/50);
        if(station==Chest){
            if(y>=505&&y<=552&&x>=146&&x<=414)return x<280?82:83;
            return y<247&&x>=290?84:-1;
        }
        if(y>=505&&y<=552&&x>=146&&x<=414&&station==ShopDesk&&canPackFreight())
            return x<226?80:x<326?87:81;
        if(y>=505&&y<=552&&(batchStation()||station==ShopDesk)&&x>=146&&x<=414)return x<300?80:81;
        if(y>=505)return -1;
        if(y<247)return x<280?69:68;
    }else{
        if(ring&&y<250)return 79;
        if(ring&&x>=196&&x<364&&y>=252&&y<420)return 70+int((x-196)/56)+3*int((y-252)/56);
        if(!ring&&x>=200&&x<360&&y>=254&&y<414)return 50+int((x-200)/80)+2*int((y-254)/80);
        if(y>=462&&y<521)return 54;
    }
    return -1;
}
// Use a short noun on narrow hotbar slots. Keep full names in
// inventory, tooltips and accessibility labels on every display.
string slotLabel(int k)const{
    if(k==Hands)return "";
    int g=toolGroup(k);
    if(g>=0){
        static constexpr const char* kinds[]={"곡괭이","삽","도끼","괭이"};
        return kinds[g];
    }
    if(k==Gun){
        static constexpr const char* weapons[]={"블록건","샷건","바주카","권총","저격총"};
        return weapons[gun];
    }
    if(ramp(k))return std::to_string(int(catalog[k].h))+"/8";
    if(wallKind(k)||floorKind(k)){
        string size=itemLabel(k);
        return size.substr(size.find(' ')+1);
    }
    if(k>=Color0&&k<=Color6){
        static constexpr const char* color[]={"빨강","노랑","민트","파랑","아이보리","회색","보라"};
        return color[k-Color0];
    }
    if(k==GemWheels)return "차대";
    if(k==GemBoat)return "선체";
    if(k==GemSkids)return "헬기";
    if(smallWood(k))return "작은원목";
    switch(k){
        case TerraCase:return "테라행";case AurumCase:return "아우룸행";
        case ViolaCase:return "비올라행";case NivalisCase:return "니발리스행";
        case DriveTyre:return "구동륜";case SteerTyre:return "조향륜";case TrackUnit:return "궤도";
        case RailTruck:return "철도륜";case FloatPod:return "부력";case ScrewPod:return "추진기";
        case TrimTank:return "평형수";case TailFan:return "꼬리날개";case VectorJet:return "자세제어";
        case Airfoil:return "주날개";case Elevon:return "보조익";
        case Pin:return "1×1"; case Brick:return "2×2"; case Deck:return "상판"; case Post:return "기둥";
        case HallClock:return "시계";case WayFlag:return "깃발";case Aquarium:return "수조";
        case StreetLight:return "가로등";case Orrery:return "행성";case DeepPearl:return "진주";case TableLamp:return "등불";
        case BendRail:return "곡선"; case CrossRail:return "교차";
        case Rail:return "선로"; case Locomotive:return "열차";
        case Wheels:return "차대"; case Motor:return "엔진"; case Control:return "제어석";
        case Generator:return "발전기"; case Solar:return "태양광"; case Skids:return "헬기";
        case Rotor:return "로터"; case Boat:return "선체"; case Submarine:return "잠수함"; case MachineGun:return "머신건";
        case Door:return "문"; case Pane:return "창문"; case Fusion:return "핵융합"; case Uranium:return "우라늄";
        case Paving:return "포장"; case MarkerCube:return "표지";
        case CoalOre:return "석탄원석"; case CopperOre:return "구리원석"; case IronOre:return "철광석";
        case GoldOre:return "금광석"; case DiamondOre:return "다이아"; case UraniumOre:return "우라늄";
        case IronBar:return "철주괴"; case GoldBar:return "금주괴"; case CopperBar:return "구리주괴";
        case UraniumBar:return "우라늄"; case Diamond:return "다이아";
        case Industry:return "첨단제작"; case Refinery:return "정제기"; case Hydro:return "수력";
        case Rowboat:return "나무배"; case WoodDoor:return "판자문"; case TarRoad:return "도로";
        case Can:return "빈통"; case Bucket:return "양동이";
        case WaterPail:return "물통"; case OilPail:return "석유통"; case Seed:return "밀씨앗";
        case BakedPotato:return "군감자"; case RepairKit:return "망치"; case RifleKit:return "블록건";
        case ScrewKit:case Joiner:return "결합"; case Miner:return "채굴기"; case Conveyor:return "벨트";
        case UpBelt:return "벨트↑"; case DownBelt:return "벨트↓"; case Splitter:return "분할기";
        case Merger:return "병합기"; case OilRig:return "시추기"; case Reservoir:return "저장통";
        case OilBelt:return "원유벨트"; case OilUp:return "원유↑"; case OilDown:return "원유↓";
        case Carbon:return "탄소섬유"; case Starframe:return "뼈대"; case Jet:return "제트";
        default:return itemLabel(k);
    }
}
void sharedState(World& w){
    auto& s=w.state;
    voyage.hud(w);
    questState(s);taleState(w);dragonInfo(w);
    s["handsId"]=int(Hands);
    s["canPlace"]=placing();
    s["dropCount"]=int(pickups.size());lootState(w);
    float nearest=6.f*6;
    string loot;
    for(auto& a:pickups){
        float d=(a.p-w.player.feet-up).sq();
        if(d<nearest){
            nearest=d;loot=lootTitle(a.kind)+" ×"+std::to_string(a.count);
        }
    }
    s["nearLoot"]=loot;
    s["useItem"]=isResource(equipped)||live(rowing);
    if(bagOpen&&voyage.active){
        for(int j=0;j<9;j++)s["handArt"+std::to_string(j)]=sprite(handGrid[j]);
    }
    s["farmAction"]="";s["cropGrowth"]=-1;s["cropPaused"]=false;
    if(voyage.active){environmentInfo(w);survivalInfo(s);}
    else s["worldAction"]="";
    factoryInfo(w);
    s["mode"]=voyage.active&&!schoolCreative?"생존":"창의";s["firstPerson"]=firstPerson;
    s["shelf"]=shelf;
    if(shelf){
        s["shelfGroup"]=shelfGroup;s["shelfSelection"]=selection;
        s["shelfTotal"]=int(shelfItems(shelfGroup).size());
        for(int i=0;i<shelfCount;++i)s["shelfName"+std::to_string(i)]=shelfNames[i];
    }
    s["bagOpen"]=bagOpen;s["mapOpen"]=bigMap;s["focusSlot"]=activeSlot;
    s["bagPage"]=bagPage;s["bagPages"]=pages();
    s["pickup"]=voyage.toast?voyage.notice:loot;
    for(int i=0;i<9;++i){
        string j=std::to_string(i);
        s["hotName"+j]=hot[i]==Hands?"":itemLabel(hot[i]);
        s["hotLabel"+j]=slotLabel(hot[i]);
        s["hotId"+j]=hot[i];
        s["hotArt"+j]=sprite(hot[i]);
        s["hotQty"+j]=hot[i]<Count?stock[hot[i]]:-1;
    }
    if(bagOpen)for(int i=0;i<pageSize();++i){
        int k=i<pageSize()?bagItem(i+bagPage*columns()):-1;
        string j=std::to_string(i);
        s["bagName"+j]=itemLabel(k);s["bagId"+j]=k;s["bagArt"+j]=sprite(k);
        if(station==Chest&&voyage.active)s["bagMatch"+j]=matchesChest(k);
        s["bagQty"+j]=voyage.active&&k>=0&&k<Count?stock[k]:-1;
    }
    int nearby=-1;float d=100;
    for(int i=0;i<size();++i)if(live(i)&&parts[i].type==Control&&parts[i].on){
        float r=(parts[i].p-w.player.feet).sq();if(r<d){nearby=i;d=r;}
    }
    int seat=live(driver)?driver:nearby;
    int battery=live(aim)&&parts[aim].type==Battery?aim:-1;
    if(battery<0&&live(seat)){
        auto g=groups(true);float best=1e12f;
        for(int i=0;i<size();++i)if(live(i)&&parts[i].type==Battery&&g.same(i,seat)){
            float r=(parts[i].p-parts[seat].p).sq();
            if(r<best){battery=i;best=r;}
        }
    }
    s["meterVisible"]=live(battery);
    s["meterName"]=name(battery);
    s["meterCharge"]=live(battery)?parts[battery].charge:0.;
    s["targetVoxel"]=voyage.aimType==Voyage::Wood&&voyage.maskAt(voyage.aim)?"작은 원목":Voyage::labels[voyage.aimType];
    if(voyage.aimType)s["target"]=s.str("targetVoxel");
    s["mining"]=voyage.aimType?cellWear(voyage.aim):live(aim)?1-parts[aim].hp:wallAim>=0?1-fort[wallAim].hp:0.f;
    s["punch"]=hitHand;
    for(int i=1;i<=7;++i)s["inv"+std::to_string(i)]=stock[TurfCube+i-1];
}

struct LandHit{int type=0;Cell cell,free;float distance=0;};
LandHit terrainRay(V start,V direction,float limit)const{
    if(!terrainEnabled())return {};
    Cell c=Voyage::gridAt(start),free=c;
    float distance=0;
    for(int n=0;distance<limit&&n<768;++n){
        V sample=start+direction*(distance+.0001f);
        Cell entered=Voyage::gridAt(sample);
        if(!(entered==c)){free=c;c=entered;}
        int kind=voyage.block(c),mask=kind?voyage.maskAt(c):0;
        if(kind&&(!mask||(mask&Voyage::bitAt(sample))))return {kind,c,free,distance};
        float next=1.e9f;
        for(int i=0;i<3;++i){
            float d=direction[i];if(fabsf(d)<1e-6f)continue;
            float pitch=mask?1:Voyage::unit;
            float f=((floorf(sample[i]/pitch)+(d>0))*pitch-start[i])/d;
            if(f>distance)next=std::min(next,f);
        }
        distance=next;
    }
    return {};
}
bool voxelSolid(V p)const{
    Cell c=Voyage::gridAt(p);
    if(!voyage.block(c))return false;
    int mask=voyage.maskAt(c);
    return !mask||(mask&Voyage::bitAt(p));
}
float terrainHeight(V p)const{
    Cell c=Voyage::gridAt(p+up*.13f);
    auto k=Voyage::key(c.x,c.z);
    if(!voyage.chunks.contains(k)){
        if(voyage.orbital)return 0;
        if(!voyage.active)return hillSurface(p);
        return Voyage::altitude(c.x,c.z)*Voyage::unit;
    }
    c.y=std::min(c.y,Voyage::roof-1);
    float h=0;
    int column=Voyage::bitAt({p.x,0,p.z});
    for(;c.y>=(voyage.active?Voyage::base:0);--c.y){
        if(!voyage.block(c))continue;
        int mask=voyage.maskAt(c);
        if(!mask||(mask&(column<<4))){h=(c.y+1)*Voyage::unit;break;}
        if(mask&column){h=c.y*Voyage::unit+1;break;}
    }
    return voyage.active||h<0?h:std::max(h,hillSurface(p));
}
float trackHeight(V p)const{
    float h=road(p);
    for(auto& b:parts)if(b.alive&&ramp(b.type)){
        V d=b.q().inverse()*(p-b.p);
        if(fabsf(d.x)<=2&&fabsf(d.z)<=4&&d.y>-.8f)
            h=std::max(h,b.p.y+b.spec().h*(4-d.z)/8);
    }
    return h;
}
bool terrainOverlaps(const Part& b)const{
    auto e=b.half();
    if(fabsf((b.q()*right).z)>.7f)std::swap(e.x,e.z);
    auto a=Voyage::gridAt(b.center()-e+one*.01f),z=Voyage::gridAt(b.center()+e-one*.01f);
    for(int x=a.x;x<=z.x;++x)for(int y=a.y;y<=z.y;++y)for(int k=a.z;k<=z.z;++k)
        if(voyage.block({x,y,k})){
            Cell cell{x,y,k};
            bool overlap=false;
            Voyage::cuts(cell,voyage.maskAt(cell),[&](Voyage::Cut cut){
                V d=absv(cut.center-b.center())-cut.half-e;
                if(std::max({d.x,d.y,d.z})<-.005f)overlap=true;
            });
            if(overlap)return true;
        }
    return false;
}
float cellWear(Cell c)const{
    auto it=voyage.damage.find(Voyage::key(c.x,c.z));
    if(it==voyage.damage.end())return 0;
    auto d=it->second.find(Voyage::addr(c.x,c.y,c.z));
    return d==it->second.end()?0:d->second;
}
#include "block_forest.inl"
// Defer insertion
// until the physics pass finishes, since adding a part can reallocate parts.
vector<Cell> lostSupports;
#include "block_yard_gravity.inl"
void settlePlacedBlocks(){
    settleTrees();
    for(Cell c:lostSupports){
        while(++c.y<Voyage::roof){
            auto k=Voyage::key(c.x,c.z);
            auto e=voyage.edits.find(k);
            int t=voyage.block(c);
            if(!t||t==Voyage::Tilled||t==Voyage::Oil||e==voyage.edits.end()||
               !e->second.contains(Voyage::addr(c.x,c.y,c.z))||voyage.block({c.x,c.y-1,c.z}))break;
            int kind=t>=Voyage::CoalRock&&t<=Voyage::UraniumRock?CoalOre+t-Voyage::CoalRock:oreDrop(t);
            if(!terrainType(kind))break;
            float hp=1-cellWear(c);
            voyage.change(c,0);
            V base=c.center()-up;
            add(J{{"id",nextId()},{"kind",catalog[kind].key},{"at",base.json()},{"hp",hp}},true);
        }
    }
    lostSupports.clear();
}
void mineCell(World& w,Cell c,float loss,V push,bool recover=true){
    if((!voyage.active&&c.y<0)||(voyage.orbital&&Voyage::dockFloor(c)))return;
    int kind=voyage.block(c);
    if(!kind||c.y<=Voyage::base||c.y>=Voyage::roof|| (mineral(kind)&&ownerOf(c.center())>=0))return;
    auto k=Voyage::key(c.x,c.z);
    if(!voyage.chunks.contains(k))return;
    int id=Voyage::addr(c.x,c.y,c.z);
    float wear=cellWear(c)+loss;
    if(kind==Voyage::Oil)return;
    int mask=voyage.maskAt(c);
    auto piece=voyage.pieceAt(c,c==voyage.aim?point: c.center());
    if(c==voyage.aim&&voyage.aimType==kind&&mask)piece=voyage.aimPiece;
    int resource=kind==Voyage::Wood&&mask?int(SmallLog):oreDrop(kind);
    if(wear<1){voyage.damage[k][id]=wear;return;}
    if(recover){
        if(c.y<=Voyage::galleryY&&voyage.caveGrowth(c)){
            for(auto& [root,style]:voyage.chunks.at(k).grotto)if(root==c){
                dropItem(root.center()+up*1.52f,style==2?Chanterelle:style==3?Pebble:style==4?Coal:LightCube,style==2?2:1);
                break;
            }
        }
        int wild=wildYield(c);
        if(wild>=0)pickWild(w,c,wild);
        int gardenType=voyage.seaPlant(c);
        if(gardenType)dropItem(c.center()+up*1.4f,gardenType==3?LightCube:Kelp,gardenType==1?2:1);
    }
    harvestAt(c);springs.erase(c);
    int remains=mask&~piece.bits;
    voyage.change(c,remains?kind:0,remains);creditJob(Dig,kind);
    lostSupports.push_back(c);
    if(recover){
        dropItem(piece.center,resource);
        if(voyage.active&&resource==LeafCube&&++leafPicks>=3){leafPicks=0;dropItem(c.center(),Apple);}
    }
    ++breaks;
    scatter(piece.center,piece.half,{},catalog[resource].paint,push,false,kind);
    combatSound(w,"crack");
    if(c==voyage.aim)voyage.aimType=0;
}
void grabResource(World& w,bool fromGround){
    int mask=fromGround?voyage.maskAt(voyage.aim):0;
    int k=fromGround?(mask&&voyage.aimType==Voyage::Wood?int(SmallLog):oreDrop(voyage.aimType)):item();
    if(fromGround){
        if(!voyage.aimType||voyage.aimType==Voyage::Oil||voyage.aim.y<=Voyage::base)return;
        if(voyage.orbital&&Voyage::dockFloor(voyage.aim)){note(w,"고정된 도킹장 바닥입니다","deny");return;}
        if(mineral(voyage.aimType)&&deposit(voyage.aim)){note(w,"원석은 곡괭이로 캐거나 채굴기를 설치하세요");return;}
    }else if(!placing()||(voyage.active&&!stock[k]))return;
    // A stack item starts directly in the grip, even under a cave ceiling.
    V at=fromGround?voyage.aim.center()-up:w.player.feet;
    if(fromGround){
        harvestAt(voyage.aim);
        int rest=mask&~voyage.aimPiece.bits;
        voyage.change(voyage.aim,rest?voyage.aimType:0,rest);
    }
    int i;
    try{
        i=add(J{{"id",nextId()},{"kind",catalog[k].key},{"at",at.json()},{"snap",false}},!fromGround);
        lift(i,false);
    }catch(...){
        if(fromGround)voyage.change(voyage.aim,voyage.aimType,mask);
        throw;
    }
    if(!fromGround)consume(k);
    else if(fromGround){
        lostSupports.push_back(voyage.aim);
        voyage.aimType=0;
    }
    target(w);
}
bool itemControls(World& w,const Input& in,bool left,bool put,bool grab){
    auto has=[&](const string& k){return std::find(in.buttons.begin(),in.buttons.end(),k)!=in.buttons.end();};
    if(has("Z")||has("WheelUp")||has("WheelDown")){
        turn=std::remainder(turn+(has("WheelDown")?-90.f:90.f),360.f);
        target(w);return true;
    }
    if(grab){
        if(placing()&&(!voyage.active||stock[item()]))grabResource(w,false);
        else if(live(aim)){lift(aim,false);return true;}
        else if(voyage.aimType)grabResource(w,true);
        return true;
    }
    if(put&&voyage.active&&garden(w))return true;
    if(put&&item()==RepairKit){if(live(aim))repair(w,aim);return true;}
    if(put&&placing()){
        int k=item();
        if(voyage.active&&!stock[k]){note(w,"보유한 블록이 없습니다","deny");return true;}
        target(w);
        if(!showPlan||!validPlan){note(w,planMessage(),"deny");return true;}
        if((voyage.active||mineral(terrainType(k)))&&terrainType(k)&&!treePart(k)&&k!=RockCube&&voyage.aimType&&fabsf(plan.p.y-voyage.place.y*2.f)<.01f&&voyage.place.y>Voyage::base&&voyage.place.y<Voyage::roof&&
            !voyage.block(voyage.place)&&voyage.chunks.contains(Voyage::key(voyage.place.x,voyage.place.z)))
            {springs.erase(voyage.place);voyage.change(voyage.place,terrainType(k));}
        else{
            int j=add(J{{"id",nextId()},{"kind",catalog[k].key},{"at",plan.p.json()},{"yaw",plan.yaw},{"paint",plan.paint},{"vein",plan.vein.json()}});
            if(dockPreview==StickyFace&&live(aim))fasten(aim,j,Bond::Glue);
        }
        consume(k);creditJob(Build,-1,1,plan.p);
        hitHand=12;combatSound(w,"hammer");return true;
    }
    if(!left&&!in.fireHeld)return false;
    if(hitHand>0)return true;
    hitHand=12;
    leftJab=pairedHands()&&combo&&!leftJab;
    combo=pairedHands()?23:0;
    float scale=pairedHands()?1.f/3.f:1.f;
    V push=view(w).forward;
    if(batGuard(w))return true;
    if(live(aim)){
        int t=parts[aim].type;
        float hit=smallWood(t)?harvestRate(Voyage::Wood):terrainType(t)?harvestRate(terrainType(t)):toolGroup(item())==2&&(t==Plank||t==Bed||t==WoodDoor)?.68f:.31f;
        int material=smallWood(t)?int(Voyage::Wood):terrainType(t);
        if(t==Plank||t==WoodDoor||t==Bed||t==Chest||t==Workbench)material=Voyage::Wood;
        chipStrike(w,parts[aim].visualPoint(point),-push,material,parts[aim].paint);
        wearPart(w,aim,hit*scale,push*3);
    }else if(wallAim>=0){
        if(fort[wallAim].kind!=RaidSwitch)
            chipStrike(w,point,-push,fort[wallAim].kind==Crate?Voyage::Wood:Voyage::Rock,5);
        wearWall(w,wallAim,.58f*scale,push*5);
    }else if(voyage.aimType){
        int k=voyage.aimType;
        if(mineral(k)&&deposit(voyage.aim)){
            if(ownerOf(voyage.aim.center())>=0){note(w,"연결된 채굴기를 먼저 옮기세요");return true;}
            if(toolGroup(item())!=0){note(w,"원석 채굴에는 곡괭이가 필요합니다");return true;}
        }
        if(fields.contains(voyage.aim)){
            harvestAt(voyage.aim);
            chipStrike(w,point+up*.16f,up,Voyage::Leaves,2);
        }
        else if(k!=Voyage::Oil&&voyage.aim.y>Voyage::base){
            V normal=(voyage.place.center()-voyage.aim.center()).unit();
            if(normal.sq()<.5f)normal=-push;
            chipStrike(w,point,normal,k,catalog[oreDrop(k)].paint);
            mineCell(w,voyage.aim,harvestRate(k)*scale,push*3);
        }
    }else return true;
    combatSound(w,"hammer",-14);
    return true;
}
void terrainBodies(World& w){
    if(!terrainEnabled())return;
    auto p=w.player.feet;
    auto c=Voyage::gridAt(p);
    for(int x=c.x-2;x<=c.x+2;++x)for(int z=c.z-2;z<=c.z+2;++z)
        for(int y=c.y-2;y<=c.y+3;++y){
            Cell at{x,y,z};if(!voyage.block(at))continue;
            Voyage::cuts(at,voyage.maskAt(at),[&](Voyage::Cut piece){
                Body b;b.center=piece.center;b.half=piece.half;w.physics.bodies.push_back(b);
            });
        }
    if(voyage.active&&!voyage.zone()){
        Body wreck;wreck.center={5,8.125f,-8};wreck.half={4.1f,2.15f,1.85f};
        w.physics.bodies.push_back(wreck);
    }
}
