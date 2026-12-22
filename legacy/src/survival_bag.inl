// Input can spend several frames in a network queue. Bind each visible
// inventory cell and result row to the action the player actually saw.
// Counts stay authoritative: a conveyor adding ore to the same stack
// must not make the rest of an open chest unresponsive.
struct BagLayout {
    struct Cell {
        int kind=-1,quantity=0,option=0;
        bool operator==(const Cell&)const=default;
    };
    int station=-1;
    string source;
    std::array<Cell,23> cells{};
    static int index(int pick){
        if(pick>=0&&pick<16)return pick;
        if(pick>=60&&pick<65)return 16+pick-60;
        return pick==44?21:pick==48?22:-1;
    }
    explicit BagLayout(const Y& y):station(y.station){
        if(station==Y::Chest)source=y.chestId;
        if(station==Y::ShopDesk)source=y.vendorId;
        for(int i=0;i<16;++i){
            int k=y.bagItem(i+y.bagPage*y.columns());
            cells[i]={k,station==Y::Chest?y.depositSize:y.discard,y.activeSlot};
        }
        cells[21]={y.armor.tier};
        cells[22]={Y::purseKind,y.discard};
        if(!y.atBench)return;
        int offset=5*y.benchPage+y.planOffset;
        if(station==Y::Chest){
            auto items=y.chestRows();
            for(int i=0;i<5&&i+offset<int(items.size());++i)
                cells[16+i]={items[offset+i],y.withdrawSize};
        }else for(int i=0;i<5;++i){
            if(station==Y::ShopDesk){
                auto lot=y.offerRow(offset+i);
                cells[16+i]={lot.kind,y.selling?-y.craftBatch:y.craftBatch,lot.cost};
            }else{
                // Distinct recipes can produce the same item.
                cells[16+i]={y.recipeId(offset+i),y.craftBatch,y.blockColor};
            }
        }
    }
    bool same(const BagLayout& other,int i)const{
        return station==other.station&&source==other.source&&cells[i]==other.cells[i];
    }
};
struct DisplayedBag {
    BagLayout layout;
    std::array<int,23> changed{};
    int stamp;
    DisplayedBag(const Y& y,int now):layout(y),stamp(now){changed.fill(now);}
    void update(const Y& y,int now){
        BagLayout current(y);
        for(int i=0;i<int(changed.size());++i)
            if(!layout.same(current,i))changed[i]=stamp=now;
        layout=std::move(current);
    }
};
std::map<string,DisplayedBag> displayed;
void rememberBag(World& w){
    if(!w.yard->bagOpen){
        displayed.erase(w.local);
        w.state["bagStamp"]=-1;
        return;
    }
    auto [entry,created]=displayed.try_emplace(w.local,*w.yard,frame);
    if(!created)entry->second.update(*w.yard,frame);
    w.state["bagStamp"]=entry->second.stamp;
}
void validateBagClick(World& w,const J& msg,Input& action){
    if(std::find(action.buttons.begin(),action.buttons.end(),"LMB")==action.buttons.end())return;
    auto& y=*w.yard;
    auto entry=displayed.find(w.local);
    int i=BagLayout::index(action.hover);
    if(!y.bagOpen&&entry==displayed.end()&&!msg.has("bagStamp"))return;
    if(y.bagOpen&&i<0)return;
    if(y.bagOpen&&entry!=displayed.end()){
        // Old clients have no stamp. Still compare their last published
        // layout with the contents after other players' turns this frame.
        auto& old=entry->second;
        int stamp=msg.integer("bagStamp",old.stamp);
        if(stamp>=old.changed[i]&&stamp<=old.stamp&&old.layout.same(BagLayout(y),i)){
            // The click targets the displayed list, before any coalesced scroll.
            action.wheel=0;
            std::erase(action.buttons,"Next");std::erase(action.buttons,"Prev");
            return;
        }
    }
    // A closed inventory must never convert a delayed withdrawal into a shot.
    std::erase(action.buttons,"LMB");action.fireHeld=false;
    if(y.bagOpen){
        y.craftStatus="목록이 바뀌었습니다. 다시 선택하세요";
        if(y.atBench)y.clampPlans();
    }
}
