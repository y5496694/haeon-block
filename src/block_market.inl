// Stalls and travellers belong to the planet. The customer's selection and
// wallet stay with their own inventory even when several people share a shop.
static bool dish(int kind){return (kind>=Stew&&kind<=Toast)||kind==SeaSoup||kind==ForestSpit;}
static int nutrition(int k){
    return k==ForestSpit?94:k==WildBerry?13:k==Chanterelle?7:k==SeaSoup?88:k==Kelp?9:k==Stew?76:k==ApplePie?70:k==Toast?56:k==Apple?25:
        k==Bread||k==BakedPotato?38:k==Potato||k==Carrot?14:0;
}
enum {Peddler,Prospector,Grocer,Outfitter,Marine,Foundry,Canteen,Hangar,CloudStore,
      Shipyard,StarDiner,TerraTrader,AurumTrader,ViolaTrader,NivalisTrader,VendorStyles,ShopDesk=1000};
string vendorId;
bool selling=false,packing=false;
vector<int> saleRows;
static const char* vendorName(int style){
    static const char* names[]={"떠돌이 솔","광부 단","식료품점 새봄","장비점 누리별","잠수 상점 해류","광산 공방 모루","광부 식당 단비","비행 공방 제트","구름 상회 소담",
        "궤도 정비창 루멘","별빛 식당 라온","우주 상인 해솔","우주 상인 금별","우주 상인 보라","우주 상인 설휘"};
    static_assert(std::size(names)==VendorStyles);
    return names[style];
}
static const char* shopSign(int style){
    static const char* names[]={"떠돌이","광부","식료품","장비","잠수","공방","식당","비행 공방","구름 상회",
        "정비창","별빛 식당","우주 상선","우주 상선","우주 상선","우주 상선"};
    static_assert(std::size(names)==VendorStyles);
    return names[style];
}
struct Lot {int kind,limit;};
static const vector<Lot>& merchandise(int style){
    static const vector<Lot> goods[]={
        {{Apple,12},{Bread,10},{StonePick,3},{Torch,15},{CopperVest,1},{Planter,4},{Stick,24},{TableLamp,4},{WayFlag,6},{HallClock,3}},
        {{Torch,25},{Coal,30},{IronPick,4},{Bucket,3},{Stew,4},{IronVest,1},{Diamond,2},{Miner,2},{Fillet,6},{Club,2}},
        {{Carrot,20},{Potato,20},{Seed,10},{Wheat,30},{Stew,6},{ApplePie,6},{Toast,8},{Cookpot,3},{Bookshelf,3},{ForestSpit,4},{WildBerry,14},{Chanterelle,10},{GameMeat,6}},
        {{IronBar,20},{Plastic,25},{Copper,25},{RepairKit,3},{IronVest,2},{Chip,10},{ScrewKit,4},{PistolKit,1},{GoldVest,1}},
        {{Oxygen,16},{LightCube,12},{GlassCube,20},{Battery,4},{Control,4},{Chair,5},{Submarine,2},{Hydro,3},{Chip,12},{SeaSoup,4},{Aquarium,5}},
        {{IronPick,5},{Torch,24},{LightCube,18},{Conveyor,24},{Miner,2},{Chip,10},{RepairKit,3},{GemPick,1},{IronVest,2},{Bucket,3},{Rail,24},{Locomotive,2},{BendRail,8},{CrossRail,4}},
        {{Stew,9},{ForestSpit,5},{Fillet,10},{Chanterelle,14},{BakedPotato,16},{Toast,12},{ApplePie,6},{Cookpot,2},{HallClock,4}},
        {{Propeller,6},{Rotor,5},{IronSkids,2},{Battery,8},{Control,6},{WireKit,10},{Chair,8},{Solar,4},{RepairKit,5},{Chip,10},{Motor,5}},
        {{CloudFlower,6},{Feather,14},{WindChime,4},{Planter,8},{TableLamp,6},{Toast,6},{ApplePie,4},{Stew,6},{ForestSpit,5},{GlassCube,24},{StreetLight,8},{WayFlag,6},{Orrery,2}},
        {{Chip,18},{Battery,6},{WireKit,15},{Jet,4},{RepairKit,6},{Starframe,2},{Fusion,3},{Uranium,6},{MachineGun,4},{Chair,12},{Control,5},{Orrery,3},{StreetLight,8}},
        {{SeaSoup,6},{Toast,14},{ForestSpit,6},{ApplePie,10},{Stew,8},{Carrot,16},{Apple,14},{CloudFlower,6},{Oxygen,12},{Cookpot,2}},
        {{Oxygen,24},{Carbon,12},{UraniumBar,7},{GlassCube,18},{GoldBar,9},{StarVest,2},{Solar,7},{Kelp,20},{Submarine,1}},
        {{Oxygen,24},{GoldBar,14},{Solar,12},{Carbon,12},{Uranium,7},{StarVest,2},{GoldVest,3},{Diamond,3},{MachineGun,2}},
        {{Oxygen,24},{Diamond,7},{Carbon,14},{Chip,9},{UraniumBar,8},{StarVest,2},{GemPick,3},{Miner,5},{Conveyor,34}},
        {{Oxygen,24},{Copper,26},{Uranium,12},{Carbon,8},{Battery,12},{StarVest,2},{IronBar,10},{BearPelt,4},{Stew,16}}
    };
    static_assert(std::size(goods)==VendorStyles);
    return goods[style];
}
static int marketValue(int k){
    switch(k){
        case Starframe:return 630;case Jet:return 445;case Fusion:return 520;case Uranium:return 124;
        case MachineGun:return 310;
        case GoldVest:return 240;case StarVest:return 540;case IronVest:return 98;case CopperVest:return 32;
        case PistolKit:return 145;case Miner:return 118;case IronPick:return 60;case StonePick:return 13;
        case Bucket:return 32;case Cookpot:return 34;case Bookshelf:return 22;case TableLamp:return 30;
        case HallClock:return 54;case WayFlag:return 24;case Aquarium:return 84;
        case StreetLight:return 65;case Orrery:return 125;
        case Planter:return 12;case Stew:return 19;case Toast:return 12;case ApplePie:return 18;
        case Torch:return 4;case Bread:case BakedPotato:return 7;
        case Apple:case Seed:case Carrot:case Potato:return 4;
        case IronOre:return 9;case GoldOre:return 17;case UraniumOre:return 57;
        case Copper:case Coal:return 5;case IronBar:return 12;case GoldBar:return 24;
        case Diamond:return 65;case UraniumBar:return 95;case Carbon:return 58;
        case Chip:return 28;case Plastic:return 8;case ScrewKit:return 46;case RepairKit:return 55;
        case WoodCube:case RockCube:return 4;case Plank:case Stick:case Pebble:return 2;
        case IronSkids:return 166;case Rotor:return 88;case Propeller:return 44;
        case WireKit:return 18;case Solar:return 74;case Motor:return 63;
        case BendRail:return 24;case CrossRail:return 39;case Rail:return 13;case Locomotive:return 238;
        case Conveyor:return 16;case GemPick:return 174;
        case BearPelt:return 76;case RaptorFang:return 99;case Club:return 26;
        case Feather:return 12;case CloudFlower:return 20;case WindChime:return 60;
        case WildBerry:return 5;case Chanterelle:return 8;case GameMeat:return 14;case ForestSpit:return 33;
        case DeepPearl:return 180;case Fillet:return 15;case SeaSoup:return 28;case Kelp:return 6;
        case Oxygen:return 12;case LightCube:return 10;case GlassCube:return 5;
        case Battery:return 60;case Control:return 38;case Chair:return 14;case Submarine:return 182;case Hydro:return 94;
        default:return 3;
    }
}
static int marketPrice(const Citizen& v,int k,bool sell){
    int base=marketValue(k);
    // A local specialty pays more. Even the best resale stays below retail.
    int rate=int(Voyage::hash(int(v.home.x)+k,int(v.home.z))%17);
    if(!sell)return std::max(2,(base*(92+rate)+50)/100);
    bool wanted=(v.style==Grocer&&(nutrition(k)||k==Wheat||k==Seed||k==GameMeat))||
        (v.style==Prospector&&((k>=Coal&&k<=CopperBar)||k==BearPelt||k==RaptorFang))||(v.style==Outfitter&&(armorItem(k)||k==Chip||k==Plastic))||
        (v.style==Shipyard&&(k==Carbon||k==UraniumBar||k==IronBar||k==Chip||k==WireKit))||
        (v.style==StarDiner&&(nutrition(k)||k==GameMeat||k==Kelp||k==Wheat))||
        (v.style==TerraTrader&&(k==RaptorFang||k==BearPelt||k==CloudFlower||k==Feather))||
        (v.style==AurumTrader&&(k==GlassCube||k==IronBar||k==Carbon||k==Kelp))||
        (v.style==ViolaTrader&&(k==GoldBar||k==Solar||k==Copper||k==Oxygen))||
        (v.style==NivalisTrader&&(k==Diamond||k==Battery||k==ForestSpit||k==Plastic))||
        (v.style==Hangar&&(k==IronBar||k==Chip||k==Plastic||k==Copper))||
        (v.style==CloudStore&&(k==Feather||k==CloudFlower||k==WindChime||k==WildBerry||k==ForestSpit))||
        (v.style==Foundry&&(k==IronOre||k==GoldOre||k==Copper||k==Diamond||k==UraniumOre||k==RaptorFang))||
        (v.style==Canteen&&(k==GameMeat||k==Chanterelle||k==WildBerry||k==Kelp||k==Carrot||k==Potato))||
        (v.style==Marine&&(k==DeepPearl||k==Fillet||k==Kelp||k==Copper||k==Diamond||k==GoldBar||k==IronBar))||
        (v.style==Peddler&&(k==WoodCube||k==RockCube||k==Plank||k==Feather||k==CloudFlower||k==WindChime));
    return std::max(1,(base*((wanted?60:37)+rate)+50)/100);
}
void spawnMarkets(V feet){
    auto place=[&](int style,V p){
        // Stations are bounded. Both piers and the two plaza stores must
        // share a single roster even when nobody is standing near a stall.
        if(!voyage.orbital&&(p-feet).sq()>115*115)return;
        string key=std::to_string(style)+"/"+std::to_string(int(p.x))+"/"+std::to_string(int(p.z));
        auto& v=ensureCitizen(key,Shopkeeper,p);
        v.style=style;
        for(int side:{-1,1}){
            V offset=style==Prospector?V{side<0?2.f:4.f,0,side<0?-2.2f:1.6f}:V{side*2.74f,0,-1.76f};
            auto& guard=ensureCitizen(key+(side<0?"/L":"/R"),Escort,p+offset);
            // Older escorts stood in the raised lip of the access ramp.
            if(style==Prospector&&side>0&&fabsf(guard.home.z-p.z-4.2f)<.02f){
                if(!guard.alert&&(guard.feet-guard.home).sq()<.5f)guard.feet=p+offset;
                guard.home=p+offset;
            }
            guard.employer=key;guard.dir=side;guard.rifle=side>0;guard.role=guard.rifle?Gunner:Sword;
        }
    };
    if(voyage.orbital){
        CityLog city;city.deck=Voyage::orbitalDeck;city.body=voyage.planet;
        V square=Voyage::concourse();
        for(int i=0;i<citizens;++i){
            V home=city.resident(i);
            ensureCitizen(citizenKey(home),Villager,home).persona=i;
        }
        place(Shipyard,square+V{-14,0,-12});
        place(StarDiner,square+V{14,0,-12});
        place(TerraTrader+voyage.planet,Voyage::freightDesk());
        addPatrol(square,feet);
        for(int sign:{-1,1}){
            V start=Voyage::freightDesk()+V{sign*6.f,0,-4};
            auto& g=ensureCitizen("customs/"+citizenKey(start),Patrol,start);
            g.end=start+V{0,0,20};
            if(!g.alert){g.rifle=true;g.role=Gunner;}
        }
        return;
    }
    if(!voyage.planet)place(Peddler,{12,6,17});
    int cx=Voyage::cell(feet.x),cz=Voyage::cell(feet.z);
    for(auto i=voyage.districts.lower_bound({cx-70,-1000000});i!=voyage.districts.end()&&i->first.first<=cx+70;++i){
        if(!i->second||abs(i->first.second-cz)>70)continue;
        V square=Voyage::plaza(i->first);
        addPatrol(square,feet);
        CityLog city;city.center=i->first;
        for(int n=0;n<citizens;++n){
            V home=city.resident(n);
            if((feet-home).sq()>120*120)continue;
            auto& g=ensureCitizen(citizenKey(home),Villager,home);g.persona=n;
        }
        place(Grocer,square+V{16,0,-12});place(Outfitter,square+V{-16,0,-12});
        place(Peddler,square+V{0,0,28});
    }
    if(voyage.overSkyDeck(feet,29)){
        CityLog city;city.center=voyage.skyKey();city.deck=Voyage::skyDeck;
        V square=city.plaza();
        for(int n=0;n<citizens;++n){
            V home=city.resident(n);
            ensureCitizen(citizenKey(home),Villager,home).persona=n;
        }
        place(Hangar,square+V{-16,0,-16});
        place(CloudStore,square+V{16,0,-16});
        addPatrol(square,feet);
    }
    if(feet.y<-15)for(auto k:voyage.mineTowns){
        V square=Voyage::minePoint(k),delta=feet-square;
        if(fabsf(delta.y)>16||delta.sq()>62*62)continue;
        CityLog city;city.center=k;city.underground=true;city.deck=Voyage::galleryY;
        for(int n=0;n<citizens;++n){
            V home=city.resident(n);
            ensureCitizen(citizenKey(home,true),Villager,home).persona=n;
        }
        place(Foundry,square+front*12);
        place(Canteen,square-front*12);
        minePatrol(square);
    }
    for(auto [k,deck]:voyage.harbors){
        CityLog city;city.center=k;city.deck=deck;
        V delta=feet-city.plaza();
        if(fabsf(delta.y)>21||delta.sq()>64*64)continue;
        for(int n=0;n<citizens;++n){
            V home=city.resident(n);
            ensureCitizen(citizenKey(home),Villager,home).persona=n;
        }
        place(Marine,city.plaza()+V{0,0,10});
    }
    for(int rx=(cx>>5)-2;rx<=(cx>>5)+2;++rx)for(int rz=(cz>>5)-2;rz<=(cz>>5)+2;++rz){
        unsigned seed=Voyage::hash(rx+6,rz-91);
        if(!Voyage::campSite(rx,rz,seed))continue;
        int x=rx*32+int(seed%9)+6,z=rz*32+int((seed>>4)%7),y=-15-int(seed%12);
        if(Voyage::altitude(x,z)<=0||Voyage::castleLand(x,z))continue;
        place(Prospector,{x*2.f+1,y*2.f,z*2.f+1});
    }
}
bool inShopRange(const World& w,const Citizen& v)const{
    if(v.job!=Shopkeeper||!v.available()||onShuttle()||w.state.yes("space")||driver>=0||grip>=0||rowing>=0)return false;
    V d=w.player.feet-v.feet;
    if(d.sq()>5.25f*5.25f||fabsf(d.y)>2.7f)return false;
    for(int j=1;j<7;++j)if(voxelSolid(v.feet+up*1.55f+d*(j/7.f)))return false;
    return true;
}
const Citizen* nearMarket(const World& w)const{
    const Citizen* best=nullptr;
    for(auto& [id,v]:townsfolk)if(inShopRange(w,v)&&(!best||(v.feet-w.player.feet).sq()<(best->feet-w.player.feet).sq()))best=&v;
    return best;
}
void marketTick(World& w){
    if(!extraTurn){
        auto forPlayers=[&](auto visit){
            if(fight){for(auto* a:fight->actors)visit(a->player.feet);}
            else visit(w.player.feet);
        };
        if(voyage.clock%30==1||needEscorts)forPlayers([&](V p){spawnMarkets(p);});
        needEscorts=false;
        for(auto i=townsfolk.begin();i!=townsfolk.end();){
            auto& v=i->second;
            if(v.job==Pirate){
                if(v.hp<=0){i=townsfolk.erase(i);continue;}
                pirateTurn(w,v);++i;continue;
            }
            if(v.restock&&!--v.restock)v.bought.clear();
            float close=1.e12f;
            forPlayers([&](V p){close=std::min(close,(p-v.feet).sq());});
            if(v.job==Motorist&&(v.hp<=0||(!v.alert&&!v.atWheel&&!v.anger))){i=townsfolk.erase(i);continue;}
            if(!voyage.orbital&&close>155*155&&!v.atWheel&&!v.restock&&!v.respawn&&!v.alert&&v.armor.delay==0&&v.hp==v.maxHp){i=townsfolk.erase(i);continue;}
            v.armor.tick();
            if(tickCitizen(w,v,close)){++i;continue;}
            if(v.job==Shopkeeper&&v.style==Peddler&&close>7*7&&close<105*105){
                V axis=v.home.z==17?right:V{0,0,1};
                V to=v.feet+axis*(.037f*v.dir);
                float h=terrainHeight(to+up*1.1f);
                if(flat(to-v.home).sq()>(v.home.z==17?34.8f:10.f)||fabsf(h-v.feet.y)>1.05f||
                    voxelSolid(to+up*1.4f)||voxelSolid(to+up*2.4f))v.dir=-v.dir;
                else{v.feet=to;v.feet.y=h;v.phase=std::remainder(v.phase+.135f,6.283185f);}
            }else if(v.job==Shopkeeper)v.phase=0;
            ++i;
        }
    }
    if(bagOpen&&station==ShopDesk&&(!townsfolk.contains(vendorId)||!inShopRange(w,townsfolk.at(vendorId)))){
        bagOpen=atBench=false;station=-1;
    }
}
bool openMarket(World& w){
    const auto* v=nearMarket(w);if(!v)return false;
    for(auto& [id,a]:townsfolk)if(v==&a){
        openBag(ShopDesk);vendorId=id;selling=packing=false;saleRows.clear();return true;
    }
    return false;
}
int marketRows()const{
    if(packing)return canPackFreight()?int(std::size(routes)):0;
    if(selling)return int(saleRows.size());
    auto i=townsfolk.find(vendorId);
    return i==townsfolk.end()?0:int(merchandise(i->second.style).size());
}
struct ShopRow{
    int kind=-1,available=0,cost=0;
    string reason;
    bool ok()const{return kind>=0&&reason.empty();}
};
#include "block_freight.inl"
ShopRow offerRow(int i)const{
    if(i<0||i>=marketRows()||!townsfolk.contains(vendorId))return {};
    if(packing)return packingOffer(i);
    auto& v=townsfolk.at(vendorId);ShopRow row;
    if(selling){
        row.kind=saleRows[i];row.available=stock[row.kind];
    }else{
        auto lot=merchandise(v.style)[i];row.kind=lot.kind;
        row.available=lot.limit-(v.bought.contains(row.kind)?v.bought.at(row.kind):0);
    }
    row.cost=marketPrice(v,row.kind,selling)*craftBatch;
    if(selling&&isShipment(row.kind)){
        const int route=row.kind-TerraCase;
        row.cost=routes[route].payment*craftBatch;
        if(!acceptsShipment(v,row.kind)){
            row.reason=string(portName(route))+" 동쪽 우주 상선 전용";return row;
        }
        if(lastDelivery(row.kind)&&(stock[StarVest]>=100000000||stock[Orrery]>=100000000)){
            row.reason="보상 공간이 부족합니다";return row;
        }
    }
    if(row.available<craftBatch)row.reason=selling?"보유 수량이 부족합니다":"상점 재고가 부족합니다";
    else if(!selling&&row.cost>tale.coins)row.reason="블록 코인이 부족합니다";
    else if(!selling&&stock[row.kind]>100000000-craftBatch)row.reason="가방이 가득 찼습니다";
    else if(selling&&tale.coins>Chronicle::coinLimit-row.cost)row.reason="코인 한도에 도달했습니다";
    return row;
}
void tradeAtShop(World& w,int pick){
    if(!townsfolk.contains(vendorId)||!inShopRange(w,townsfolk.at(vendorId))){bagOpen=atBench=false;station=-1;return;}
    if(pick==87&&canPackFreight()){
        packing=!packing;selling=false;saleRows.clear();
        benchPage=planOffset=0;craftBatch=1;return;
    }
    if(pick==80||pick==81){
        if(pick==80){
            selling=!selling;packing=false;craftBatch=1;saleRows.clear();
            // Keep row identities stable even after a stack sells out.
            if(selling){
                int priority=wantsShipment(townsfolk.at(vendorId))?TerraCase+voyage.planet:-1;
                if(priority>=0)saleRows.push_back(priority);
                for(int k=0;k<Count;++k)if(stock[k]>0&&k!=priority)saleRows.push_back(k);
            }
            benchPage=planOffset=0;
        }else craftBatch=craftBatch==1?5:craftBatch==5?10:1;
        return;
    }
    if(pick<60||pick>64)return;
    auto row=offerRow(5*benchPage+planOffset+pick-60);
    if(!row.ok()){craftStatus=row.reason;return;}
    if(packing){packOrder(w,row);return;}
    auto& v=townsfolk.at(vendorId);
    if(selling){
        for(int i=0;i<craftBatch;++i)consume(row.kind);
        tale.coins+=row.cost;
        if(v.style>=TerraTrader)creditJob(FreightSale,-1,craftBatch);
        if(isShipment(row.kind)){deliverOrder(w,row);return;}
        if(auto i=v.bought.find(row.kind);i!=v.bought.end())i->second=std::max(0,i->second-craftBatch);
    }else{
        tale.coins-=row.cost;refund(row.kind,craftBatch);v.bought[row.kind]+=craftBatch;
        if(!v.restock)v.restock=21600;
    }
    craftStatus=itemLabel(row.kind)+" ×"+std::to_string(craftBatch)+(selling?" 판매  +":" 구매  −")+std::to_string(row.cost)+" 코인";
    combatSound(w,"click",-9);
}
void marketInfo(J& s)const{
    auto i=townsfolk.find(vendorId);
    if(i==townsfolk.end())return;
    auto& v=i->second;s["selling"]=selling;
    s["canPack"]=canPackFreight();s["packing"]=packing;
    if(packing){
        s["stationLabel"]="상선 화물 포장  ·  "+std::to_string(tale.deliveryCount())+"/4항";
        s["craftNote"]=craftStatus.empty()?"재료로 포장  ·  4개 항구에 납품하면 우주 방어구와 행성 모형 획득":craftStatus;
        return;
    }
    s["stationLabel"]=string(vendorName(v.style))+(selling?" · 판매":" · 구매");
    string hint=selling?(saleRows.empty()?"판매할 물품이 없습니다":"선택한 물품을 상인에게 판매합니다"):
        v.restock?"재입고까지 "+std::to_string((v.restock+59)/60)+"초":"물품을 선택하면 바로 구매합니다";
    if(wantsShipment(v))hint=selling?"맨 위 화물을 선택해 납품하세요":"판매로 전환해 화물을 납품하세요";
    s["craftNote"]=(craftStatus.empty()?hint:craftStatus)+"   ·   잔액 "+std::to_string(tale.coins)+" 코인";
}
