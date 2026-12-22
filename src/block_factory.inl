// The ore position is a world-space voxel centre. Link ownership follows the
// physical rig and is rebuilt from live parts, never from a second save registry.
static bool junction(int k){return k==Splitter||k==Merger;}
static bool liquidBelt(int k){return k==OilBelt||k==OilUp||k==OilDown;}
static bool belt(int k){return k==Conveyor||k==UpBelt||k==DownBelt||k==Merger||k==Splitter||liquidBelt(k);}
static bool rising(int k){return k==UpBelt||k==OilUp;}
static bool falling(int k){return k==DownBelt||k==OilDown;}
static bool slopeBelt(int k){return rising(k)||falling(k);}
static bool extractor(int k){return k==Miner||k==OilRig;}
static bool machine(int k){return extractor(k)||belt(k)||k==Furnace||k==Reservoir||k==Refinery;}
static bool linePart(int k){return machine(k)||k==Chest||k==Crude;}
static bool mineral(int t){return t>=Voyage::CoalRock&&t<=Voyage::UraniumRock;}
static int cycleFrames(int k){return k==Miner?180:k==OilRig?225:k==Furnace?150:k==Refinery?180:
    k==Reservoir?30:slopeBelt(k)?85:60;}
static constexpr int streams[]={OilFuel,Plastic,Tar};
static double electricLoad(const Part& b){
    if(extractor(b.type))return b.vein.sq()>0&&b.cargo<0?(b.type==OilRig?.54:.28):.004;
    if(b.type==Furnace||b.type==Refinery)return b.cargo>=0&&b.process<cycleFrames(b.type)?(b.type==Refinery?.61:.22):.004;
    return b.type==Reservoir?.02:slopeBelt(b.type)?.054:.035;
}
static V laneDirection(const Part& b,int lane=0){
    return b.q()*(lane==1?-right:lane==2?right:front);
}
static float outletHeight(int k){return rising(k)?2.f:0.f;}
static float inletHeight(int k){return falling(k)?2.f:0.f;}
static bool outputFace(const Part& b,V dir){
    float facing=dot(laneDirection(b),dir);
    return facing>.97f||((b.type==Splitter||b.type==Refinery)&&fabsf(facing)<.03f);
}
static bool inputFace(const Part& b,V dir){
    float facing=dot(laneDirection(b),dir);
    if(b.type==Splitter||slopeBelt(b.type))return facing>.97f;
    if(b.type==Chest)return true;
    return facing>-.05f;
}
// Look up a neighbour at a particular outlet, independent of construction order.
// A slope's higher end is exactly one terrain voxel above its lower end.
using Network=std::map<std::pair<int,int>,vector<int>>;
static std::pair<int,int> location(V p){return {int(roundf(p.x*2)),int(roundf(p.z*2))};}
static V outletPoint(const Part& b,int lane,float extra){
    return b.p+laneDirection(b,lane)*(b.spec().d*.5f+1+extra)+up*outletHeight(b.type);
}
static bool carriesMaterial(int target,int cargo){
    return junction(target)||target==Chest||cargo<0||
           ((target==Refinery||target==Reservoir||liquidBelt(target))==(cargo==Crude));
}
template<class F>void visitOutlet(const Network& network,const Part& b,int lane,F accept)const{
    V d=laneDirection(b,lane);
    for(float extra:{0.f,.5f}){
        V target=outletPoint(b,lane,extra);
        auto it=network.find(location(target));
        if(it==network.end())continue;
        for(int i:it->second){
            const auto& t=parts[i];
            if((t.type==Refinery)!=(extra>.1f)||!inputFace(t,d))continue;
            if((target-t.p-up*inletHeight(t.type)).sq()<.085f&&accept(i,d))return;
        }
    }
}
void connectBelts(Groups& net)const{
    Network grid;
    for(int i=0;i<size();++i)if(live(i)&&belt(parts[i].type)&&!carrying(i)&&!parts[i].tumble)
        grid[location(parts[i].p)].push_back(i);
    for(auto& [_,ids]:grid)for(int i:ids){
        auto& b=parts[i];
        for(int k=0;k<(b.type==Splitter?3:1);++k)visitOutlet(grid,b,k,[&](int j,V){
            if(!junction(b.type)&&!junction(parts[j].type)&&liquidBelt(b.type)!=liquidBelt(parts[j].type))return false;
            net.join(i,j);return true;
        });
    }
}
int deposit(Cell c)const{
    if(c.y<=Voyage::base||c.y>=Voyage::roof)return 0;
    auto k=Voyage::key(c.x,c.z);
    auto edit=voyage.edits.find(k);
    if(edit!=voyage.edits.end()){
        auto cell=edit->second.find(Voyage::addr(c.x,c.y,c.z));
        if(cell!=edit->second.end()){
            return mineral(cell->second)||cell->second==Voyage::Oil?cell->second:0;
        }
    }
    int t=voyage.block(c);
    if(voyage.active&&!voyage.chunks.contains(k)){
        int h=Voyage::altitude(c.x,c.z);
        if(c.y<h-2){
            auto town=Voyage::mineCentre(c.x,c.z);
            int a=c.x-town.first,b=c.z-town.second;
            int ceiling=a<-9?3:7-int(abs(a)>=7||abs(b)>=6)-int(abs(a)>=9||abs(b)>=8);
            if(c.y>=Voyage::galleryY-(a<-9?1:2)&&c.y<=Voyage::galleryY+ceiling&&
               Voyage::mineFootprint(a,b)&&(voyage.mineTowns.contains(town)||voyage.mineSite(town)))return 0;
            int raw=Voyage::geology(c.x,c.y,c.z,h);
            t=voyage.cavern(c.x,c.z,h).terrain(c.y,raw);
        }
    }
    return mineral(t)||t==Voyage::Oil?t:0;
}
int feedstock(const Part& b,Cell c)const{
    // The creative test pad can drive a demo line before a custom ore
    // block is fitted. Survival still requires a real deposit.
    if(!voyage.active&&voyage.block(c)==Voyage::Pavement)
        return b.type==OilRig?Voyage::Oil:Voyage::IronRock;
    return deposit(c);
}
bool mineContact(const Part& b,V at)const{
    if(at.sq()==0)return false;
    V gap=at-(b.p+up);
    return ((gap+up*2).sq()<.04f ||
        (fabsf(gap.y)<.18f&&((fabsf(fabsf(gap.x)-2)<.18f&&fabsf(gap.z)<.18f)||
                             (fabsf(fabsf(gap.z)-2)<.18f&&fabsf(gap.x)<.18f))))
        &&(b.type==OilRig?feedstock(b,Voyage::gridAt(at))==Voyage::Oil:mineral(feedstock(b,Voyage::gridAt(at))));
}
V findVein(const Part& b)const{
    if(mineContact(b,b.vein))return b.vein;
    // Only deliberately selected wall ore can be drilled from the side.
    V under=Voyage::gridAt(b.p-up).center();
    return mineContact(b,under)?under:V{};
}
int ownerOf(V at,int omit=-1)const{
    if(!at.sq())return -1;
    for(int i=0;i<size();++i)if(i!=omit&&live(i)&&!carrying(i)&&extractor(parts[i].type)&&
        (parts[i].vein-at).sq()<.001f&&mineContact(parts[i],at))return i;
    return -1;
}
void updateClaims(){
    // Reserve the previous owners before checking newly arrived machines.
    std::map<Cell,int> taken;
    for(int i=0;i<size();++i){
        auto& b=parts[i];
        if(!live(i)||!extractor(b.type))continue;
        if(!carrying(i)&&mineContact(b,b.vein)&&taken.emplace(Voyage::gridAt(b.vein),i).second)continue;
        b.vein={};
        if(b.cargo<0)b.process=0;
    }
    for(int i=0;i<size();++i){
        auto& b=parts[i];
        if(!live(i)||!extractor(b.type)||b.vein.sq()||carrying(i))continue;
        auto at=findVein(b);
        if(at.sq()&&taken.emplace(Voyage::gridAt(at),i).second)b.vein=at;
    }
}
void snapFactory(Part& b){
    b.vein={};
    if(!linePart(b.type)||planUnder||dockPreview==StickyFace)return;
    if(voyage.aimType){
        b.p=voyage.place.center()-up;
        if(extractor(b.type)&&deposit(voyage.aim))b.vein=voyage.aim.center();
    }
    if(live(aim)&&linePart(parts[aim].type)){
        auto& near=parts[aim];
        V side=near.q().inverse()*(point-near.p);
        if(std::max(fabsf(side.x),fabsf(side.z))>.69f){
            V d=near.q()*(fabsf(side.x)>fabsf(side.z)?right*std::copysign(1.f,side.x):V{0,0,std::copysign(1.f,side.z)});
            float dy=outputFace(near,d)?outletHeight(near.type)-inletHeight(b.type):inletHeight(near.type)-outletHeight(b.type);
            b.p=near.p+d*((near.spec().w+b.spec().w)*.5f)+up*dy;
        }
    }else if(voyage.aimType&&!extractor(b.type)){
        float best=.82f;
        for(int i=0;i<size();++i)if(live(i)&&!carrying(i)&&linePart(parts[i].type)){
            const auto& near=parts[i];
            if(b.type!=Refinery&&near.type!=Refinery)continue;
            for(V d:{right,-right,front,-front}){
                V p=near.p+d*((near.spec().w+b.spec().w)*.5f);
                float dist=(p-b.p).sq();
                if(dist<best){best=dist;b.p=p;}
            }
        }
    }
    if(extractor(b.type))b.vein=findVein(b);
}
static int refined(int k){
    switch(k){
        case IronOre:return IronBar;
        case GoldOre:return GoldBar;
        case UraniumOre:return UraniumBar;
        case Copper:return CopperBar;
        default:return k; // Coal and diamonds can travel through the line intact.
    }
}
void transferGoods(){
    Network stations;
    vector<int> sources,mergers;
    for(int i=0;i<size();++i){
        auto& b=parts[i];int k=b.type;
        if(!live(i)||!linePart(k)||carrying(i)||b.tumble||b.v.sq()>.04f)continue;
        if(k==Chest){stations[location(b.p)].push_back(i);continue;}
        if(!b.on)continue;
        int limit=cycleFrames(k);
        if(belt(k))b.spin=fmodf(b.spin+8.f/float(limit),1.f);
        if(extractor(k)){
            if(b.cargo<0&&b.vein.sq()&&mineContact(b,b.vein)&&++b.process>=limit)
                b.cargo=k==OilRig?int(Crude):oreDrop(feedstock(b,Voyage::gridAt(b.vein)));
        }else if(k==Reservoir){
            if(b.crudeUnits<32)stations[location(b.p)].push_back(i);
            if(b.crudeUnits>0&&b.process<limit)++b.process;
        }else{
            if(b.cargo<0){
                stations[location(b.p)].push_back(i);
                if(k==Merger)mergers.push_back(i);
            }else if(b.process<limit)++b.process;
            if(b.process==limit&&k==Furnace)b.cargo=refined(b.cargo);
            if(k==Refinery&&b.process==limit&&b.products[0]<=93&&b.products[1]<=94&&b.products[2]<96){
                b.products[0]+=3;b.products[1]+=2;++b.products[2];
                b.cargo=-1;b.process=0;
            }
        }
        if(k==Refinery||b.process>=limit)sources.push_back(i);
    }
    auto deliver=[&](int id,int cargo,int lane){
        auto& b=parts[id];
        bool sent=false;
        visitOutlet(stations,b,lane,[&](int j,V out){
            auto& t=parts[j];
            if(t.type==Chest){
                int& n=lockers[t.id][cargo];
                if(n>=100000000)return false;
                ++n;
            }else if(t.type==Reservoir){
                if(cargo!=Crude||t.crudeUnits>=32||b.type==Reservoir)return false;
                ++t.crudeUnits;
            }else{
                if(t.cargo>=0)return false;
                if(!carriesMaterial(t.type,cargo))return false;
                if(!belt(t.type)&&!belt(b.type))return false;
                if(t.type==Merger){
                    // Prefer the next available side in the merger's own frame.
                    int side=dot(out,laneDirection(t))>.9f?0:dot(out,t.q()*right)>0?1:2;
                    if(side!=t.turnout)return false;
                    t.turnout=(side+1)%3;
                }
                t.cargo=cargo;t.process=0;t.inlet=t.q().inverse()*(-out);
            }
            sent=true;return true;
        });
        return sent;
    };
    auto pump=[&](int i){
        auto& b=parts[i];
        if(b.type==Refinery){
            for(int lane=0;lane<3;++lane)if(b.products[lane]>0&&deliver(i,streams[lane],lane))--b.products[lane];
            return;
        }
        if(b.type==Reservoir){
            if(b.process>=cycleFrames(b.type)&&b.crudeUnits&&deliver(i,Crude,0)){--b.crudeUnits;b.process=0;}
            return;
        }
        if(b.cargo<0||b.process<cycleFrames(b.type))return;
        int paths=b.type==Splitter?3:1;
        for(int k=0;k<paths;k++){
            int lane=(b.turnout+k)%paths;
            if(!deliver(i,b.cargo,lane))continue;
            if(paths>1)b.turnout=(lane+1)%paths;
            b.cargo=-1;b.process=0;break;
        }
    };
    // A merger polls straight, left and right, skipping blocked feeds. It can
    // draw from an adjacent supply chest as well as from an incoming belt.
    for(int pass=0;pass<3;++pass){
        if(pass==0)for(int i:sources)pump(i);
        else if(!mergers.empty())for(int i:sources)if(parts[i].type!=Refinery)pump(i);
        for(int i:mergers){
            auto& b=parts[i];
            if(b.cargo>=0)continue;
            V d=laneDirection(b,b.turnout);
            if(b.turnout==0)d=-d;
            auto it=stations.find(location(b.p+d*2));
            if(it!=stations.end())for(int j:it->second){
                auto& t=parts[j];
                if(t.type!=Chest||fabsf(t.p.y-b.p.y)>.08f)continue;
                auto& box=lockers[t.id];
                auto pick=std::find_if(box.begin(),box.end(),[](auto entry){
                    return entry.second>0;
                });
                if(pick==box.end())continue;
                b.cargo=pick->first;b.inlet=b.q().inverse()*d;b.process=0;
                if(--pick->second<=0)box.erase(pick);
                break;
            }
            b.turnout=(b.turnout+1)%3;
        }
        if(mergers.empty())break;
    }
}
bool hasGoods(const Part& b)const{
    return b.cargo>=0||b.crudeUnits>0||b.products[0]+b.products[1]+b.products[2]>0;
}
void takeGoods(Part& b,bool all){
    auto give=[&](int k,int n=1){if(all)dropItem(b.center(),k,n);else refund(k,n);};
    if(b.crudeUnits){
        int n=all?b.crudeUnits:1;give(Crude,n);b.crudeUnits-=n;
        if(!b.crudeUnits)b.process=0;
    }
    bool output=false;
    for(int i=0;i<3;i++)if(b.products[i]){give(streams[i],b.products[i]);b.products[i]=0;output=true;}
    if(b.cargo>=0&&(!output||all)){give(b.cargo);b.cargo=-1;b.process=0;}
}
bool lineInput(World& w,bool use,bool rotate){
    if(!live(aim)||item()!=Hands||wiring||source>=0||!machine(parts[aim].type))return false;
    auto& b=parts[aim];
    if(rotate){
        b.yaw=std::remainder(b.yaw+90.f,360.f);
        b.frameYaw=b.yaw;
        note(w,"출구 방향 변경");return true;
    }
    if(use&&hasGoods(b)){
        takeGoods(b,false);note(w,voyage.notice);return true;
    }
    return false;
}
#include "block_factory_status.inl"
void factoryInfo(World& w)const{
    auto& s=w.state;
    s["machineAim"]=false;s["takeGoods"]=false;s["linePanel"]=false;
    s["linePreview"]=false;s["lineLanes"]=0;
    string hint;
    if(mineral(voyage.aimType)||voyage.aimType==Voyage::Oil){
        bool used=ownerOf(voyage.aim.center())>=0;
        hint=string(Voyage::labels[voyage.aimType])+(used?"  ·  설비 연결됨  ∞":extractor(item())?"  ·  자동 추출  ∞":
            voyage.aimType==Voyage::Oil?"  ·  철 양동이 우클릭":"  ·  곡괭이로 채굴");
    }
    if(showPlan&&extractor(plan.type)&&(!plan.vein.sq()||ownerOf(plan.vein)>=0))
        hint=plan.vein.sq()?"이미 연결된 설비가 있습니다":plan.type==OilRig?"석유층을 조준하세요":"원석의 윗면이나 옆면을 조준하세요";
    if(live(aim)&&machine(parts[aim].type)){
        const auto& b=parts[aim];
        bool hands=item()==Hands&&!wiring&&source<0;
        s["machineAim"]=hands;s["takeGoods"]=hands&&hasGoods(b);
        hint=itemLabel(b.type)+"  ·  ";
        if(b.type==Reservoir)hint+=std::to_string(b.crudeUnits)+"/32  ";
        if(b.type==Refinery)hint+="기름 "+std::to_string(b.products[0])+"  플라스틱 "+std::to_string(b.products[1])+"  타르 "+std::to_string(b.products[2])+"  ";
        if(extractor(b.type)&&!b.vein.sq()&&b.cargo<0)hint+=b.type==OilRig?"석유층 없음":"광맥 없음";
        else if(!b.on)hint+="전원 필요";
        else if(b.cargo<0&&!extractor(b.type))hint+=b.type==Reservoir&&b.crudeUnits?"배출 중":"입력 대기";
        else{
            int k=b.cargo>=0?b.cargo:b.type==OilRig?int(Crude):oreDrop(feedstock(b,Voyage::gridAt(b.vein)));
            hint+=itemLabel(k)+"  ";
            hint+=b.process>=cycleFrames(b.type)?"출구 대기":std::to_string(100*b.process/cycleFrames(b.type))+"%";
        }
        if(hands)hint+=hasGoods(b)?"  ·  E 회수   Z 회전":"  ·  Z 회전";
    }
    if(!hint.empty())s["worldAction"]=hint;
    if(driver>=0||grip>=0||bagOpen||palette||bigMap||zoom>.1f||quests.open||wiring||source>=0)return;
    if(showPlan&&machine(plan.type)){
        if(validPlan)inspectLine(s,plan,true);
    }else if(live(aim)&&machine(parts[aim].type)&&!armed())inspectLine(s,parts[aim],false);
}
