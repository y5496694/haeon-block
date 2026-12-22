// A chest shares its stock with the conveyor solver. Sorting only affects
// the view, never the extraction order or the serialized item keys.
int depositSize=1,withdrawSize=0;
bool byQuantity=false;
static int nextTransfer(int n){return n==1?10:n==10?0:1;}
static string transferText(int n){return n?std::to_string(n)+"개":"전부";}
const std::map<int,int>& contents(const string& id)const{
    static const std::map<int,int> empty;
    auto it=lockers.find(id);
    return it==lockers.end()?empty:it->second;
}
string chestHint(const string& id)const{
    auto& items=contents(id);
    if(items.empty())return "빈 상자  ·  열기";
    auto best=std::max_element(items.begin(),items.end(),[](auto& a,auto& b){return a.second<b.second;});
    return "상자  ·  "+itemLabel(best->first)+" ×"+std::to_string(best->second)
        +(items.size()>1?" 외 "+std::to_string(items.size()-1)+"종":"")+"  ·  열기";
}
vector<int> chestRows()const{
    auto& box=contents(chestId);
    vector<int> rows;
    rows.reserve(box.size());
    for(auto [kind,n]:box)if(n>0)rows.push_back(kind);
    if(byQuantity)std::sort(rows.begin(),rows.end(),[&](int a,int b){
        int left=box.at(a),right=box.at(b);
        return left==right?a<b:left>right;
    });
    return rows;
}
bool matchesChest(int k)const{
    return k>=0&&k<Count&&k!=hot[activeSlot]&&stock[k]>0&&contents(chestId).contains(k);
}
int matchingKinds()const{
    int count=0;
    for(auto [k,n]:contents(chestId))if(n>0&&matchesChest(k))++count;
    return count;
}
int transferChest(int k,bool toBox,int limit){
    if(!voyage.active||!bagOpen||station!=Chest||k<0||k>=Count||chestId.empty())return 0;
    int id=index(chestId);
    if(!live(id)||parts[id].type!=Chest)return 0;
    auto& box=lockers[chestId];
    int stored=box.contains(k)?box.at(k):0;
    int available=toBox?stock[k]:stored;
    // Match the save reader's per-item bound. Leave excess at the source.
    int n=std::min(available,100000000-(toBox?stored:stock[k]));
    if(limit)n=std::min(n,limit);
    if(n<=0)return 0;
    if(toBox){
        box[k]=stored+n;
        stock[k]-=n-1;
        consume(k); // Refresh equipment and clear depleted hotbar slots once.
    }else{
        if(stored==n)box.erase(k);else box[k]=stored-n;
        refund(k,n);
    }
    return n;
}
void moveStack(int k,bool toBox){
    int n=transferChest(k,toBox,toBox?depositSize:withdrawSize);
    craftStatus=n?itemLabel(k)+" "+std::to_string(n)+(toBox?"개 보관":"개 꺼냄"):"더 옮길 수 없습니다";
    clampPlans();
}
void chestCommand(int action){
    if(action==82){depositSize=nextTransfer(depositSize);return;}
    if(action==83){withdrawSize=nextTransfer(withdrawSize);return;}
    if(action==84){byQuantity=!byQuantity;planOffset=benchPage=0;return;}
    if(action!=85&&action!=86)return;
    bool toBox=action==85;
    int kinds=0;
    long long total=0;
    for(int k:chestRows()){
        if(toBox&&!matchesChest(k))continue;
        if(int moved=transferChest(k,toBox,0);moved){++kinds;total+=moved;}
    }
    clampPlans();
    if(kinds)craftStatus=std::to_string(kinds)+"종  "+std::to_string(total)+(toBox?"개 보관":"개 꺼냄");
    else craftStatus=toBox?"보관할 같은 물품이 없습니다":"꺼낼 물품이 없습니다";
}
