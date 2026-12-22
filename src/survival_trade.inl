// Only the two participants see a proposal. No stock is put in escrow.
// Both balances, visibility and room membership are rechecked at acceptance.
struct Proposal {
    string from,to;
    int number,expiry,kind,count,want,price;
    bool involves(const string& id)const{return id==from||id==to;}
    J describe(int now)const{
        return {{"from",from},{"to",to},{"ticket",number},{"seconds",(expiry-now+59)/60},
                {"kind",kind},{"qty",count},{"label",Y::lootTitle(kind)},{"want",want},
                {"price",price},{"cost",price?Y::lootTitle(want):""}};
    }
};
vector<Proposal> trades;
int ticket=0;
const Proposal* offer(const string& id)const{
    for(const auto& p:trades)if(p.involves(id))return &p;
    return nullptr;
}
static bool goods(int k){return k==Y::purseKind||(k>=0&&k<Y::Count);}
static int balance(const Y& y,int kind){return kind==Y::purseKind?y.tale.coins:y.stock[kind];}
static bool canMove(const Y& from,const Y& to,int k,int n){
    return goods(k)&&n>0&&n<=100000000&&balance(from,k)>=n&&
           balance(to,k)<=(k==Y::purseKind?Y::Chronicle::coinLimit:100000000)-n;
}
static void pay(Y& from,Y& to,int k,int n){
    if(k==Y::purseKind){from.tale.coins-=n;to.tale.coins+=n;}
    else{from.stock[k]-=n-1;from.consume(k);to.refund(k,n);}
}
bool inReach(const Proposal& p){
    if(frame>=p.expiry||!online.contains(p.from)||!online.contains(p.to)||p.to==p.from)return false;
    auto& a=*online.at(p.from);auto& b=*online.at(p.to);
    auto& x=*a.yard;auto& y=*b.yard;
    if(x.voyage.zone()!=y.voyage.zone()||x.driver>=0||y.driver>=0||x.rowing>=0||y.rowing>=0||
       x.grip>=0||y.grip>=0||x.stun||y.stun||x.tale.scene||y.tale.scene)return false;
    V d=b.player.feet-a.player.feet;
    if(d.sq()>36)return false;
    if(d.sq()<.01f)return true;
    auto& scene=*surface(x.voyage.zone()).yard;
    return scene.cover(a.player.feet+up*1.35f,d.unit(),d.len()).distance>=d.len()-.01f;
}
void tradeStep(const J& users){
    // Resolve only proposals that were already visible when these inputs
    // arrived. A withdrawal in this batch wins over an acceptance.
    std::erase_if(trades,[&](const Proposal& p){
        if(!inReach(p))return true;
        auto& sender=users.at(p.from).at("trade");
        auto& recipient=users.at(p.to).at("trade");
        auto cancels=[&](const J& action){
            return action.integer("ticket")==p.number&&action.yes("cancel");
        };
        auto& a=*online.at(p.from);auto& b=*online.at(p.to);
        if(cancels(sender)||cancels(recipient)){
            Y::note(a,"거래 취소");
            Y::note(b,"거래 취소");
            return true;
        }
        if(recipient.integer("ticket")!=p.number||!recipient.yes("accept"))return false;
        auto& seller=*a.yard;auto& buyer=*b.yard;
        if(canMove(seller,buyer,p.kind,p.count)&&(!p.price||canMove(buyer,seller,p.want,p.price))){
            pay(seller,buyer,p.kind,p.count);
            if(p.price)pay(buyer,seller,p.want,p.price);
            Y::note(a,"거래 완료  ·  "+Y::lootTitle(p.kind)+" ×"+std::to_string(p.count));
            Y::note(b,p.price?"거래가 완료되었습니다":"선물을 받았습니다");
        }else{
            Y::note(a,"수량이 달라져 거래 취소","deny");
            Y::note(b,"잔액 또는 보유 수량 확인","deny");
        }
        return true;
    });
    for(auto& [id,msg]:users.fields()){
        auto& action=msg.at("trade");
        if(!action.has("to")||offer(id))continue;
        auto& me=*online.at(id);
        Proposal p{id,action.str("to"),++ticket,frame+1800,action.integer("kind",-1),action.integer("qty"),
                   action.integer("want",Y::purseKind),action.integer("price")};
        if(!inReach(p)||offer(p.to)){
            Y::note(me,"6m 이내에 거래 가능한 탐험가가 없습니다","deny");
            continue;
        }
        if(p.price<0||p.price>100000000||!goods(p.want)||(p.price&&p.kind==p.want)||
           !canMove(*me.yard,*online.at(p.to)->yard,p.kind,p.count)){
            Y::note(me,"품목과 수량을 확인하세요","deny");
            continue;
        }
        trades.push_back(p);
    }
}
