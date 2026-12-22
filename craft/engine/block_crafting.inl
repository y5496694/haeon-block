// Stations and both clients share the same authoritative inventory transaction.
float fullness=100.f;
int leafPicks=0,planOffset=0,benchPage=0,station=-1,blockColor=0;
bool atBench=false,ring=false,onlyReady=false,vehiclePlans=false;
int craftBatch=1;
int handGrid[9]={-1,-1,-1,-1,-1,-1,-1,-1,-1};
string craftStatus,chestId;
struct Recipe{int product,count,material,quantity,second,extra,third,last;};
static bool stationKind(int k){return k==Workbench||k==Furnace||k==Chest||k==Cookpot||k==Industry||k==Refinery;}
const vector<Recipe>& menuPlans(bool hammer=false)const{
    static const vector<Recipe> WorkbenchList={
        {FloorFirst+6,1,WoodCube,2,-1,0,-1,0},
        {WallFirst+4,1,WoodCube,2,-1,0,-1,0},
        {WoodDoor,1,Plank,6,-1,0,-1,0},
        {Pane,1,Plank,2,GlassCube,2,-1,0},
        {Post,2,WoodCube,1,-1,0,-1,0},
        {Furnace,1,RockCube,8,-1,0,-1,0},
        {Chest,1,Plank,8,-1,0,-1,0},
        {Bed,1,Plank,6,-1,0,-1,0},
        {Torch,4,Coal,1,Stick,1,-1,0},
        {FloatPod,2,Plank,5,-1,0,-1,0},
        {Oar,1,Stick,2,Plank,1,-1,0},
        {Fin,1,Plank,2,Stick,1,-1,0},
        {Control,1,Plank,4,Stick,2,-1,0},
        {Bucket,1,IronBar,3,-1,0,-1,0},
        {Club,1,Stick,5,-1,0,-1,0},
        {RepairKit,1,IronBar,2,Stick,2,-1,0},
        {ScrewKit,1,IronBar,1,Stick,1,-1,0},
        {Industry,1,Copper,4,IronBar,4,GoldBar,2},
        {Color0,4,Plastic,1,-1,0,-1,0},
        {Plank,4,WoodCube,1,-1,0,-1,0},
        {Stick,4,Plank,2,-1,0,-1,0},
        {Pebble,6,RockCube,1,-1,0,-1,0},
        {Powder,3,Coal,1,Pebble,2,-1,0},
        {Bread,1,Wheat,3,-1,0,-1,0},
        {Brick,4,RockCube,1,-1,0,-1,0},
        {Paving,2,RockCube,1,SoilCube,1,-1,0},
        {LightCube,2,WoodCube,1,LeafCube,2,-1,0},
        {Plate,1,Plank,2,-1,0,-1,0},
        {Ramp1,1,WoodCube,2,-1,0,-1,0},
        {Ramp2,1,WoodCube,3,-1,0,-1,0},
        {Ramp3,1,WoodCube,4,-1,0,-1,0},
        {Ramp4,1,WoodCube,4,RockCube,1,-1,0},
        {Ramp6,1,WoodCube,4,RockCube,2,-1,0},
        {Ramp8,1,WoodCube,4,RockCube,3,-1,0},
        {WoodPick,1,Plank,3,Stick,2,-1,0},
        {StonePick,1,RockCube,3,Stick,2,-1,0},
        {IronPick,1,IronBar,3,Stick,2,-1,0},
        {GoldPick,1,GoldBar,3,Stick,2,-1,0},
        {GemPick,1,Diamond,3,Stick,2,-1,0},
        {WoodSpade,1,Plank,1,Stick,2,-1,0},
        {StoneSpade,1,RockCube,1,Stick,2,-1,0},
        {IronSpade,1,IronBar,1,Stick,2,-1,0},
        {GoldSpade,1,GoldBar,1,Stick,2,-1,0},
        {GemSpade,1,Diamond,1,Stick,2,-1,0},
        {WoodAxe,1,Plank,3,Stick,2,-1,0},
        {StoneAxe,1,RockCube,3,Stick,2,-1,0},
        {IronAxe,1,IronBar,3,Stick,2,-1,0},
        {GoldAxe,1,GoldBar,3,Stick,2,-1,0},
        {GemAxe,1,Diamond,3,Stick,2,-1,0},
        {WoodHoe,1,Plank,2,Stick,2,-1,0},
        {StoneHoe,1,RockCube,2,Stick,2,-1,0},
        {IronHoe,1,IronBar,2,Stick,2,-1,0},
        {GoldHoe,1,GoldBar,2,Stick,2,-1,0},
        {GemHoe,1,Diamond,2,Stick,2,-1,0},
        {Conveyor,2,IronBar,1,Plank,2,Stick,2},
        {Miner,1,IronBar,4,Copper,3,RockCube,4},
        {UpBelt,2,Conveyor,2,Plank,2,-1,0},
        {DownBelt,2,Conveyor,2,Plank,2,-1,0},
        {CopperVest,1,Copper,4,Plank,2,-1,0},
        {IronVest,1,IronBar,5,Copper,2,-1,0},
        {Chair,1,Plank,4,Stick,2,-1,0},
        {Cookpot,1,RockCube,4,Copper,2,Coal,1},
        {Planter,1,SoilCube,1,LeafCube,2,RockCube,1},
        {Bookshelf,1,Plank,6,Stick,3,-1,0},
        {TableLamp,1,Copper,1,GlassCube,1,Torch,1},
        {Mast,1,Plank,12,Stick,6,Plastic,4},
        {WindChime,1,Feather,2,CloudFlower,1,Plank,2},
        {Rail,4,IronBar,2,Plank,4,-1,0},
        {BendRail,2,Rail,3,Plank,2,-1,0},
        {CrossRail,1,Rail,2,IronBar,1,-1,0},
        {HallClock,1,Plank,4,Copper,3,GlassCube,1},
        {WayFlag,1,Stick,4,LeafCube,3,Plank,2},
        {Aquarium,1,GlassCube,5,Kelp,2,SandCube,2},
        {StreetLight,1,IronBar,2,TableLamp,1,Copper,1},
        {Orrery,1,Chip,1,GoldBar,2,GlassCube,3}
    };
    static const vector<Recipe> KitchenList={
        {Stew,2,Potato,2,Carrot,2,Coal,1},
        {ApplePie,2,Apple,2,Wheat,2,Coal,1},
        {Toast,2,Bread,1,Carrot,1,Coal,1},
        {BakedPotato,2,Potato,2,Coal,1,-1,0},
        {Bread,2,Wheat,4,Coal,1,-1,0},
        {SeaSoup,2,Fillet,2,Kelp,1,Coal,1},
        {ForestSpit,2,GameMeat,2,Chanterelle,1,Coal,1}
    };
    static const vector<Recipe> FurnaceList={
        {IronBar,1,IronOre,1,Coal,1,-1,0},
        {GoldBar,1,GoldOre,1,Coal,1,-1,0},
        {CopperBar,1,Copper,1,Coal,1,-1,0},
        {GlassCube,1,SandCube,1,Coal,1,-1,0},
        {BakedPotato,2,Potato,2,Coal,1,-1,0},
        {UraniumBar,1,UraniumOre,1,Coal,1,-1,0}
    };
    static const vector<Recipe> IndustryList={
        {Chip,2,Copper,3,IronBar,1,GoldBar,1},
        {Battery,1,Chip,1,Copper,2,IronBar,2},
        {WireKit,1,Copper,2,Stick,1,-1,0},
        {Refinery,1,Chip,2,IronBar,5,Copper,3},
        {Hydro,1,Chip,1,IronBar,4,Plank,4},
        {Solar,1,GlassCube,3,Chip,1,Copper,2},
        {Motor,1,IronBar,3,Chip,1,Copper,2},
        {Control,1,Plastic,2,Chip,1,IronBar,2},
        {Generator,1,IronBar,5,Chip,1,Copper,2},
        {Rotor,1,IronBar,4,Chip,1,Copper,3},
        {Propeller,1,IronBar,3,Plastic,2,-1,0},
        {Fusion,1,UraniumBar,3,GoldBar,4,Chip,4},
        {Uranium,1,UraniumBar,1,Can,1,-1,0},
        {Can,2,Plastic,1,-1,0,-1,0},
        {Fuel,1,Can,1,OilFuel,1,-1,0},
        {TarRoad,2,Tar,1,Pebble,2,-1,0},
        {AmmoBox,6,Powder,1,Copper,1,-1,0},
        {RocketShot,2,Powder,2,IronBar,1,-1,0},
        {MachineGun,1,AmmoBox,6,Chip,2,IronBar,6},
        {RepairKit,1,IronBar,2,Stick,2,-1,0},
        {PistolKit,1,AmmoBox,2,IronBar,2,-1,0},
        {RifleKit,1,AmmoBox,4,IronBar,4,Plastic,1},
        {ShotKit,1,AmmoBox,5,IronBar,3,Plank,2},
        {BazookaKit,1,RocketShot,3,IronBar,6,Chip,1},
        {SniperKit,1,AmmoBox,4,GoldBar,2,GlassCube,2},
        {DriveTyre,2,IronBar,3,Plastic,3,-1,0},
        {SteerTyre,2,IronBar,2,Plastic,3,-1,0},
        {TrackUnit,2,IronBar,6,Plastic,4,-1,0},
        {ScrewPod,1,IronBar,2,Copper,2,Plastic,1},
        {TailFan,1,IronBar,1,Plastic,2,-1,0},
        {Airfoil,2,Carbon,2,IronBar,2,-1,0},
        {Elevon,1,IronBar,1,Plastic,1,-1,0},
        {ScrewKit,1,IronBar,1,Plastic,1,-1,0},
        {Pin,6,Plastic,1,-1,0,-1,0},
        {Color0,4,Plastic,1,-1,0,-1,0},
        {Beam,2,Plastic,1,-1,0,-1,0},
        {Plate,1,Plastic,1,-1,0,-1,0},
        {Deck,1,Plastic,2,-1,0,-1,0},
        {Post,1,Plastic,1,-1,0,-1,0},
        {Weight,1,IronBar,3,-1,0,-1,0},
        {Door,1,Plastic,3,-1,0,-1,0},
        {Pane,1,Plastic,1,GlassCube,1,-1,0},
        {LightCube,1,Plastic,1,Chip,1,-1,0},
        {WallFirst+0,1,Plastic,1,-1,0,-1,0},
        {WallFirst+1,1,Plastic,1,-1,0,-1,0},
        {WallFirst+2,1,Plastic,1,-1,0,-1,0},
        {WallFirst+3,1,Plastic,1,-1,0,-1,0},
        {WallFirst+4,1,Plastic,1,-1,0,-1,0},
        {WallFirst+5,1,Plastic,1,-1,0,-1,0},
        {WallFirst+6,1,Plastic,2,-1,0,-1,0},
        {WallFirst+7,1,Plastic,2,-1,0,-1,0},
        {WallFirst+8,1,Plastic,2,-1,0,-1,0},
        {WallFirst+9,1,Plastic,2,-1,0,-1,0},
        {WallFirst+10,1,Plastic,2,-1,0,-1,0},
        {WallFirst+11,1,Plastic,2,-1,0,-1,0},
        {WallFirst+12,1,Plastic,3,-1,0,-1,0},
        {WallFirst+13,1,Plastic,3,-1,0,-1,0},
        {WallFirst+14,1,Plastic,3,-1,0,-1,0},
        {WallFirst+15,1,Plastic,3,-1,0,-1,0},
        {WallFirst+16,1,Plastic,3,-1,0,-1,0},
        {WallFirst+17,1,Plastic,3,-1,0,-1,0},
        {FloorFirst+0,1,Plastic,1,-1,0,-1,0},
        {FloorFirst+1,1,Plastic,1,-1,0,-1,0},
        {FloorFirst+2,1,Plastic,1,-1,0,-1,0},
        {FloorFirst+3,1,Plastic,1,-1,0,-1,0},
        {FloorFirst+4,1,Plastic,1,-1,0,-1,0},
        {FloorFirst+5,1,Plastic,1,-1,0,-1,0},
        {FloorFirst+6,1,Plastic,2,-1,0,-1,0},
        {FloorFirst+7,1,Plastic,2,-1,0,-1,0},
        {FloorFirst+8,1,Plastic,2,-1,0,-1,0},
        {FloorFirst+9,1,Plastic,2,-1,0,-1,0},
        {FloorFirst+10,1,Plastic,2,-1,0,-1,0},
        {FloorFirst+11,1,Plastic,2,-1,0,-1,0},
        {FloorFirst+12,1,Plastic,3,-1,0,-1,0},
        {FloorFirst+13,1,Plastic,3,-1,0,-1,0},
        {FloorFirst+14,1,Plastic,3,-1,0,-1,0},
        {FloorFirst+15,1,Plastic,3,-1,0,-1,0},
        {FloorFirst+16,1,Plastic,3,-1,0,-1,0},
        {FloorFirst+17,1,Plastic,3,-1,0,-1,0},
        {Miner,1,IronBar,5,Chip,2,Copper,3},
        {Conveyor,4,IronBar,2,Copper,1,Plank,2},
        {UpBelt,4,IronBar,3,Copper,1,Plank,3},
        {DownBelt,4,IronBar,3,Copper,1,Plank,3},
        {Splitter,1,Conveyor,2,Chip,1,IronBar,1},
        {Merger,1,Conveyor,2,Chip,1,Copper,2},
        {OilRig,1,IronBar,6,Chip,2,Copper,4},
        {Reservoir,1,IronBar,3,GlassCube,1,-1,0},
        {OilBelt,4,IronBar,2,Copper,1,GlassCube,1},
        {OilUp,4,IronBar,3,Copper,1,GlassCube,2},
        {OilDown,4,IronBar,3,Copper,1,GlassCube,2},
        {Carbon,4,Coal,3,Plastic,2,Tar,1},
        {VectorJet,1,Carbon,8,IronBar,6,UraniumBar,1},
        {Jet,1,Carbon,4,Chip,3,GoldBar,2},
        {GoldVest,1,GoldBar,4,IronBar,4,Plastic,2},
        {StarVest,1,Carbon,5,Diamond,3,Chip,2},
        {TrimTank,1,IronBar,8,GlassCube,4,Chip,2},
        {RailTruck,1,IronBar,4,Plastic,1,-1,0}
    };
    static const vector<Recipe> RefineryList={
        {Plastic,2,Crude,1,-1,0,-1,0},
        {Plastic,2,OilPail,1,-1,0,-1,0}
    };
    if(hammer||station==RepairKit){
        static const vector<Recipe> buildingPlans=[]{
            vector<Recipe> result;
            for(auto list:{&WorkbenchList,&IndustryList})for(auto r:*list){
                int k=r.product;
                if(wallPanel(k)||floorPanel(k)||ramp(k)||k==Plank||k==Post||k==Beam||k==Pin||
                    k==WoodDoor||k==Pane||k==TarRoad||k==Color0||k==LightCube||k==Torch){
                    if(k==Color0&&list==&IndustryList)continue;
                    result.push_back(r);
                }
            }
            return result;
        }();
        return buildingPlans;
    }
    return station==Cookpot?KitchenList:station==Industry?IndustryList:station==Refinery?RefineryList:station==Furnace?FurnaceList:WorkbenchList;
}
// The survival hammer selects a recipe. Payment happens only after the
// placement has passed the same collision checks as ordinary construction.
int buildRecipe=-1;
bool hammerReady()const{
    return voyage.active&&item()==RepairKit&&buildRecipe>=0&&buildRecipe<int(menuPlans(true).size());
}
Recipe chosenPlan()const{
    auto r=menuPlans(true)[buildRecipe];
    if(r.product==Color0)r.product+=blockColor;
    return r;
}
bool affordPlan()const{
    auto r=chosenPlan();
    return stock[r.product]||canCraft(r);
}
void buildWithHammer(World& w){
    if(!hammerReady()){openBag(RepairKit);return;}
    auto r=chosenPlan();selection=r.product;
    target(w);
    if(!affordPlan()){note(w,"부족한 건축 재료 · "+costText(r),"deny");return;}
    if(!showPlan||!validPlan||plan.type!=r.product){note(w,planMessage(),"deny");return;}
    int built=add(J{{"id",nextId()},{"kind",plan.spec().key},{"at",plan.p.json()},
        {"yaw",plan.yaw},{"paint",plan.paint}});
    if(dockPreview==StickyFace&&live(aim))fasten(aim,built,Bond::Glue);
    if(stock[r.product])consume(r.product);
    else{
        for(int n=0;n<r.quantity;++n)consume(r.material);
        for(int n=0;n<r.extra;++n)consume(r.second);
        for(int n=0;n<r.last;++n)consume(r.third);
        if(r.count>1)refund(r.product,r.count-1);
    }
    swing=19;combatSound(w,"hammer");
}
void openBag(int bench=-1){
    discard=0;bagOpen=true;bigMap=false;station=bench;atBench=bench>=0;zoom=0;ring=false;planOffset=benchPage=0;
    craftBatch=1;onlyReady=vehiclePlans=false;
    depositSize=1;withdrawSize=0;byQuantity=false;
    chestId=bench==Chest&&live(aim)?parts[aim].id:"";
    craftStatus.clear();
    std::fill(handGrid,handGrid+9,-1);
}
Recipe gridPlan()const{
    if(ring){
        for(int j=0;j<9;++j)if(handGrid[j]!=(j==4?-1:int(RockCube)))return {};
        return {Furnace,1,RockCube,8,-1,0,-1,0};
    }
    auto count=[&](int k){return std::count(handGrid,handGrid+4,k);};
    if(count(SmallLog)==4)return {WoodCube,1,SmallLog,4,-1,0,-1,0};
    if(count(Plank)==4)return {Workbench,1,Plank,4,-1,0,-1,0};
    if(count(-1)==3){
        if(count(SmallLog))return {Plank,1,SmallLog,1,-1,0,-1,0};
        if(count(WoodCube))return {Plank,4,WoodCube,1,-1,0,-1,0};
        if(count(RockCube))return {Pebble,6,RockCube,1,-1,0,-1,0};
    }
    if(count(-1)==2)for(int i:{0,1})if(handGrid[i]==Plank&&handGrid[i+2]==Plank)
        return {Stick,4,Plank,2,-1,0,-1,0};
    return {};
}
bool canCraft(const Recipe& r)const{
    return r.count&&stock[r.material]>=r.quantity&&(r.second<0||stock[r.second]>=r.extra)&&(r.third<0||stock[r.third]>=r.last);
}
bool gridReady()const{return canCraft(gridPlan());}
string costText(const Recipe& r)const{
    auto label=[&](int k,int n){return k<0?string():" "+itemLabel(k)+std::to_string(n);};
    if(r.product==Furnace)return "돌 8개 · 3×3";
    if(r.product==Plastic)return string(r.material==Crude?"원유통 ":"석유 양동이 ")+std::to_string(r.quantity);
    return label(r.material,r.quantity)+label(r.second,r.extra)+label(r.third,r.last);
}
#include "block_storage.inl"
bool batchStation()const{
    return atBench && (station==Workbench||station==Cookpot||station==Industry||station==Furnace||station==Refinery);
}
Recipe batchPlan(Recipe r)const{
    // Hand-built furnaces still use the stone ring, one at a time.
    if(batchStation()&&r.product!=Furnace){
        r.quantity*=craftBatch;r.extra*=craftBatch;r.last*=craftBatch;r.count*=craftBatch;
    }
    if(r.product==Color0)r.product+=blockColor;
    return r;
}
string refineryYield(int n)const{
    return "기름 "+std::to_string(n*3)+" · 플라스틱 "+std::to_string(n*2)+" · 타르 "+std::to_string(n);
}
string shortMaterials(const Recipe& r)const{
    string missing;
    auto lack=[&](int k,int n){
        if(k<0||n<=stock[k])return;
        if(!missing.empty())missing+=" · ";
        missing+=itemLabel(k)+" "+std::to_string(n-stock[k])+"개";
    };
    lack(r.material,r.quantity);lack(r.second,r.extra);lack(r.third,r.last);
    return missing.empty()?"재료 또는 배치를 확인하세요":missing+" 부족";
}
bool vehicleBench()const{return atBench&&(station==Workbench||station==Industry);}
bool filteredPlans()const{return (onlyReady&&batchStation())||(vehiclePlans&&vehicleBench());}
bool matchingPlan(const Recipe& recipe)const{
    if(onlyReady&&!canCraft(batchPlan(recipe)))return false;
    if(!vehiclePlans||!vehicleBench())return true;
    int k=recipe.product;
    return k>=DriveTyre||k==Control||k==Chair||k==Motor||k==Rotor||k==Propeller||k==Battery||
           k==WireKit||k==ScrewKit||k==Plate||k==Beam||k==Deck||k==Mast||railway(k)||k==Jet||
           k==Fusion||k==Uranium||k==Generator||k==Solar;
}
int recipeId(int row)const{
    auto& menu=menuPlans();
    if(!filteredPlans())return row<int(menu.size())?row:-1;
    for(int id=0;id<int(menu.size());++id)if(matchingPlan(menu[id])&&row--==0)return id;
    return -1;
}
int planCount()const{
    if(station==ShopDesk)return marketRows();
    if(station==Chest)return lockers.contains(chestId)?int(lockers.at(chestId).size()):0;
    auto& menu=menuPlans();
    if(!filteredPlans())return int(menu.size());
    return int(std::count_if(menu.begin(),menu.end(),[&](const Recipe& r){return matchingPlan(r);}));
}
int maxPlanRow()const{return std::max(0,planCount()-5);}
int planPages()const{return std::max(1,(planCount()+4)/5);}
void clampPlans(){
    int row=std::min(5*benchPage+planOffset,maxPlanRow());
    benchPage=row/5;planOffset=row%5;
}
void craftFromBag(World& w,int pick){
    if(!voyage.active||!bagOpen)return;
    craftStatus.clear();
    if(station==ShopDesk){tradeAtShop(w,pick);return;}
    if(!atBench&&((pick>=50&&pick<54)||(ring&&pick>=70&&pick<79))){
        int ix=pick-(ring?70:50);
        int& tile=handGrid[ix];
        int k=ring?int(RockCube):hot[activeSlot];
        if(k==Hands)k=stock[Plank]>=4?Plank:stock[WoodCube]?WoodCube:stock[SmallLog]?SmallLog:Plank;
        if(tile>=0)tile=-1;
        else if(k<Count&&stock[k]>std::count(handGrid,handGrid+9,k))tile=k;
        else craftStatus=itemLabel(k)+" 부족";
        return;
    }
    if(pick==68){blockColor=(blockColor+1)%7;return;}
    if(pick==69){blockColor=(blockColor+6)%7;return;}
    if(ring&&pick==79){openBag(Workbench);benchPage=1;return;}
    Recipe r=gridPlan();
    if(atBench){
        if(station==Chest&&pick>=82&&pick<=86){chestCommand(pick);return;}
        if(vehicleBench()&&pick==89){vehiclePlans=!vehiclePlans;benchPage=planOffset=0;return;}
        if(batchStation()&&(pick==80||pick==81)){
            if(pick==80)onlyReady=!onlyReady;
            else craftBatch=craftBatch==1?5:craftBatch==5?10:1;
            benchPage=planOffset=0;return;
        }
        int n=planPages();
        if(pick==65||pick==66||pick==67){
            planOffset=0;benchPage=(benchPage+n+(pick==65?-1:pick==67?5:1))%n;return;
        }
        if(pick<60||pick>64)return;
        int id=5*benchPage+planOffset+pick-60;
        if(station==Chest){
            auto rows=chestRows();
            if(id>=0&&id<int(rows.size()))moveStack(rows[id],false);
            return;
        }
        id=recipeId(id);
        if(id<0)return;
        r=batchPlan(menuPlans()[id]);
        if(station==RepairKit){
            if(item()!=RepairKit){craftStatus="수리 망치를 선택하세요";return;}
            buildRecipe=id;selection=chosenPlan().product;tint=-1;turn=0;
            atBench=bagOpen=false;station=-1;
            note(w,itemLabel(selection)+"  ·  좌클릭 건설 / 휠 클릭 변경");
            return;
        }
        if(r.product==Furnace){ring=true;atBench=false;return;}
    }else if(pick!=54)return;
    if(!canCraft(r)){craftStatus=r.count?shortMaterials(r):"재료 또는 배치를 확인하세요";return;}
    for(int n=0;n<r.quantity;++n)consume(r.material);
    for(int n=0;n<r.extra;++n)consume(r.second);
    for(int n=0;n<r.last;++n)consume(r.third);
    std::fill(handGrid,handGrid+9,-1);
    if(ring){atBench=true;ring=false;}
    if(r.product==Plastic){
        if(r.material==OilPail)refund(Bucket,r.quantity);
        refund(OilFuel,3*r.quantity);refund(Tar,r.quantity);
    }
    refund(r.product,r.count);creditJob(Make,r.product,r.count);
    craftStatus=r.product==Plastic?refineryYield(r.quantity):voyage.notice;
    if(filteredPlans())clampPlans();
    combatSound(w,"hammer",-10);
}
void survivalInfo(J& s)const{
    s["hunger"]=fullness;
    s["workshop"]=atBench&&bagOpen;
    s["buildMenu"]=station==RepairKit&&atBench&&bagOpen;
    s["builder"]=item()==RepairKit;
    s["chosenPart"]=hammerReady()?itemLabel(chosenPlan().product):"";
    s["food"]=nutrition(item())>0;
    s["shopOpen"]=bagOpen&&station==ShopDesk;
    s["benchAim"]=live(aim)&&stationKind(parts[aim].type);
    if(!bagOpen)return;
    s["stationLabel"]=station==RepairKit?"건축 자재":station==Chest?"상자":station>=0?itemLabel(station):"수작업";
    s["chestMode"]=station==Chest;
    vector<int> stored;
    if(station==Chest){
        stored=chestRows();
        s["chestDeposit"]="넣기 "+transferText(depositSize);
        s["chestWithdraw"]="꺼내기 "+transferText(withdrawSize);
        s["chestSort"]=byQuantity?"많은 순":"종류순";
        s["chestMatching"]=matchingKinds();
        s["stationLabel"]="상자  "+std::to_string(stored.size())+"종";
    }
    s["batchStation"]=batchStation()||station==ShopDesk;s["craftBatch"]=craftBatch;s["onlyReady"]=onlyReady;
    s["vehicleBench"]=vehicleBench();s["vehiclePlans"]=vehiclePlans&&vehicleBench();
    s["planCount"]=planCount();
    s["ring"]=ring;s["craftNote"]=craftStatus;s["woodQty"]=stock[WoodCube];
    if(station==ShopDesk)marketInfo(s);
    auto g=gridPlan();
    s["canMake"]=gridReady();
    s["gridName"]=g.count?itemLabel(g.product)+" ×"+std::to_string(g.count)+" 만들기":"만들기";
    s["gridText"]=ring?"돌 8개 · 가운데는 비우기":g.count?costText(g):"판자 4개 → 작업대";
    s["planRow"]=5*benchPage+planOffset;s["maxPlanRow"]=maxPlanRow();s["planPage"]=benchPage;s["planPages"]=planPages();s["tintChoice"]=blockColor;
    s["colorPage"]=false;
    for(int i=0;i<9;++i)s["handCell"+std::to_string(i)]=handGrid[i];
    for(int j=0;j<5&&atBench;++j){
        int index=5*benchPage+planOffset+j;auto n=std::to_string(j);
        int product=-1,count=0;string price;bool ready=false;
        if(station==ShopDesk){
            auto row=offerRow(index);
            product=row.kind;count=craftBatch;ready=row.ok();
            if(product>=0&&packing)price=routeCost(product);
            else if(isShipment(product)&&selling)price=row.reason.empty()?"납품 "+std::to_string(row.cost)+" 코인 · 보유 "+std::to_string(row.available):row.reason;
            else if(product>=0)price=string(selling?"판매 ":"구매 ")+std::to_string(row.cost)+" 코인 · "+
                (selling?"보유 ":"재고 ")+std::to_string(row.available);
        }else if(station==Chest){
            if(index<int(stored.size()))product=stored[index];
            if(product>=0){count=lockers.at(chestId).at(product);price=std::to_string(withdrawSize?std::min(withdrawSize,count):count)+"개 꺼내기";ready=true;}
        }else if(int id=recipeId(index);id>=0){
            auto base=menuPlans()[id],r=batchPlan(base);
            product=r.product;count=r.count;price=costText(r);ready=canCraft(r);
            if(base.product==Color0)s["colorPage"]=true;
            if(station==RepairKit&&stock[product]){
                ready=true;price="보유 "+std::to_string(stock[product])+"개 · 1개 사용";
            }
        }
        s["makeKind"+n]=product;s["makeArt"+n]=sprite(product);
        s["makeName"+n]=product<0?"":product==Plastic&&station==Refinery?refineryYield(count/2):itemLabel(product)+" ×"+std::to_string(count);
        if(station==ShopDesk&&packing&&isShipment(product)){
            int route=product-TerraCase;
            string mark=(tale.portsServed&(1<<route))?"✓ ":"";
            s["makeName"+n]=mark+slotLabel(product)+" ×"+std::to_string(count)+"  ·  "+
                std::to_string(routes[route].payment*count)+" 코인";
        }
        s["makeCost"+n]=price;s["makeOk"+n]=ready;
    }
}
void hungerTick(World& w,const Input& in){
    if(schoolCreative)return;
    float effort=driver>=0?0.f:std::min(1.f,fabsf(in.forward)+fabsf(in.side));
    fullness=std::max(0.f,fullness-(.085f+effort*(.055f+.16f*sprintBlend)+(in.fireHeld?.05f:0.f))/60.f);
    if(w.frame%180==0){
        if(fullness<=0){
            signalDamage(3,Harm::Hunger);health-=3;flash=10;
            if(health<=0){
                fullness=60;
                respawnAfterDefeat(w);
            }
        }else if(fullness>80&&health<100){
            health=std::min(100.f,health+1);fullness-=.2f;
        }
    }
}
