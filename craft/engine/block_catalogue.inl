// One catalogue backs the mouse, touch and desktop hammer. A shelf pick
// changes the repeatable blueprint without replacing an inventory slot.
static constexpr int shelfButton=700,shelfFirst=100;
static constexpr const char* shelfNames[]={"전체","지형·경사","건축","가구·자재","전기·생산","탈것·우주"};
static constexpr int shelfCount=6;
bool shelf=false;
int shelfGroup=0,shelfScroll=0;
static int shelfOf(int k){
    if(oldBody(k))return -1;
    if(k>=DriveTyre&&k<Count)return 5;
    if(k<0||k>=Count||k==Apple||isResource(k))return -1;
    if(natural(k)||ramp(k)||smallWood(k)||(k>=CoalOre&&k<=UraniumOre))return 1;
    if(k<=Weight||floorKind(k)||wallKind(k)||k==Door||k==Pane||k==WoodDoor||k==TarRoad||
       (k>=Color0&&k<=Color6))return 2;
    if(railway(k)||k==Locomotive||k==Wheels||k==Motor||k==Skids||k==Propeller||k==Rotor||poweredHull(k)||k==Rowboat||k==MachineGun||
       k==Mast||k==Control||k==Chair||(k>=IronWheels&&k<=GemSkids)||k==Starframe||k==Jet||k==Carbon)return 5;
    if(k==Battery||k==Generator||k==Solar||k==Fuel||k==Fusion||k==Uranium||k==Hydro||
       k==Workbench||k==Industry||k==Chip||linePart(k))return 4;
    return 3;
}
static const vector<int>& shelfItems(int category){
    static const auto sections=[](){
        std::array<vector<int>,shelfCount> lists;
        for(int i=0;i<Count;++i)if(int group=shelfOf(i);group>0)lists[group].push_back(i);
        for(int group=1;group<shelfCount;++group)
            lists[0].insert(lists[0].end(),lists[group].begin(),lists[group].end());
        return lists;
    }();
    return sections[category];
}
void showShelf(){
    palette=false;
    shelfScroll=bagPage;
    openBag();
    shelf=true;
    bagPage=0;
}
void closeShelf(){
    shelf=bagOpen=false;
    bagPage=shelfScroll;
}
void browseShelf(World& w,int pick){
    if(pick==42){closeShelf();return;}
    if(pick>=shelfFirst&&pick<shelfFirst+shelfCount){shelfGroup=pick-shelfFirst;bagPage=0;return;}
    if(pick<0||pick>=pageSize())return;
    int k=bagItem(pick+bagPage*columns());
    if(k<0)return;
    closeShelf();
    selectPart(k);
    target(w);
    note(w,itemLabel(k)+"  ·  휠 회전  ·  좌클릭 배치");
}
