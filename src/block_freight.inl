// Mine workshops pack materials into transferable goods. Only the manifest
// of destinations already served is personal. The crates are normal items.
struct Consignment { int first,units,second,extra,payment; };
static constexpr Consignment routes[]={
    {IronBar,4,Copper,6,160},
    {GoldBar,4,Diamond,1,280},
    {UraniumBar,2,Chip,4,460},
    {BearPelt,2,Carbon,3,560}
};
static_assert(std::size(routes)==NivalisCase-TerraCase+1);
static bool isShipment(int k){return k>=TerraCase&&k<=NivalisCase;}
bool canPackFreight()const{
    if(station!=ShopDesk||voyage.orbital)return false;
    auto shop=townsfolk.find(vendorId);
    return shop!=townsfolk.end()&&shop->second.style==Foundry;
}
bool acceptsShipment(const Citizen& v,int k)const{
    return isShipment(k)&&voyage.orbital&&k==TerraCase+voyage.planet&&v.style==TerraTrader+voyage.planet;
}
bool wantsShipment(const Citizen& v)const{
    int k=TerraCase+voyage.planet;
    return acceptsShipment(v,k)&&stock[k]>0;
}
bool lastDelivery(int k)const{
    return tale.portsServed!=15&&(tale.portsServed|(1<<(k-TerraCase)))==15;
}
string routeCost(int kind)const{
    auto r=routes[kind-TerraCase];
    return itemLabel(r.first)+" "+std::to_string(r.units*craftBatch)+" + "+
           itemLabel(r.second)+" "+std::to_string(r.extra*craftBatch);
}
ShopRow packingOffer(int i)const{
    auto r=routes[i];
    ShopRow row;
    row.kind=TerraCase+i;
    row.available=std::min(stock[r.first]/r.units,stock[r.second]/r.extra);
    row.cost=r.payment*craftBatch;
    if(row.available<craftBatch){
        int missing=std::max(0,r.units*craftBatch-stock[r.first]);
        int other=std::max(0,r.extra*craftBatch-stock[r.second]);
        row.reason="재료 부족  ·  ";
        if(missing)row.reason+=itemLabel(r.first)+" "+std::to_string(missing);
        if(missing&&other)row.reason+=", ";
        if(other)row.reason+=itemLabel(r.second)+" "+std::to_string(other);
    }else if(stock[row.kind]>100000000-craftBatch)row.reason="가방이 가득 찼습니다";
    return row;
}
void packOrder(World& w,const ShopRow& row){
    int n=row.kind-TerraCase;
    auto r=routes[n];
    for(int i=0;i<r.units*craftBatch;++i)consume(r.first);
    for(int i=0;i<r.extra*craftBatch;++i)consume(r.second);
    refund(row.kind,craftBatch);
    craftStatus=string(portName(n))+" 동쪽 상선에 판매  ·  "+std::to_string(row.cost)+" 코인";
    combatSound(w,"click",-9);
}
void deliverOrder(World& w,const ShopRow& row){
    bool all=lastDelivery(row.kind);
    tale.portsServed|=1<<(row.kind-TerraCase);
    if(all){
        refund(StarVest);refund(Orrery);
        craftStatus="4개 항구 납품 완료  ·  4급 방어구와 행성 모형 획득";
        note(w,craftStatus);
    }else{
        craftStatus=string(portName(voyage.planet))+" 납품  +"+std::to_string(row.cost)+
            " 코인  ·  "+std::to_string(tale.deliveryCount())+"/4항";
        combatSound(w,"click",-9);
    }
}
