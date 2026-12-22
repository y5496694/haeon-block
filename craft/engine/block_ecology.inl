// Hydrology lives outside the solid voxel map. Only sources are persistent.
// A step down always takes precedence over a lateral step.
using Cell=Voyage::Cell;
struct StreamCell { int spread=0; bool falling=false; int bits=0; };
std::map<Cell,StreamCell> flow;
std::map<Cell,int> springs;
static constexpr int ripeAge=3600;
struct Crop {
    int seed=0,age=0;
    bool ready()const{return age>=ripeAge;}
    int produce()const{return seed==Seed?int(Wheat):seed;}
};
std::map<Cell,Crop> fields;
std::map<Cell,int> foraged;
int wildYield(Cell c)const{
    if(foraged.contains(c))return -1;
    int style=voyage.wildPlant(c);
    return style==Voyage::Bramble?int(WildBerry):style==Voyage::GoldenCap?int(Chanterelle):-1;
}
void pickWild(World& w,Cell c,int kind){
    foraged[c]=120;
    dropItem(voyage.plantRoot(c)+up*.78f,kind,kind==WildBerry?3:2);
    hitHand=12;combatSound(w,"click",-12);
}
std::map<string,std::map<int,int>> lockers;
int fluidRevision=-1,solarClock=6000,rowing=-1;
float swimEnergy=100;
bool shoreLaunch=false,swimming=false,underwater=false,castleReady=false,throwTrim=false;
V homePoint{.75f,Voyage::floorY,4.25f};
string homeBed;
bool night()const{return solarClock>=43200;}
bool aquatic(Cell c)const{
    if(!voyage.active)return afloat(c.center());
    return voyage.ocean(c)||flow.contains(c);
}
bool waterAt(V p)const{
    auto c=Voyage::gridAt(p);
    if(!voyage.active)return afloat(p)&&p.y<=water.y;
    auto it=flow.find(c);
    return voyage.seaAt(p)||(it!=flow.end()&&(Voyage::bitAt(p)&it->second.bits)&&
        p.y<(c.y+1)*2.f-(it->second.falling?.05f:.22f*it->second.spread));
}
// The pressure cost belongs to the sea, including flooded excavations.
// A spring in an underground farm has its own shallow waterline.
float divingDepth(V feet)const{
    V head=feet+up*2.05f;
    return head.y<0&&voyage.seaAt(head)?-head.y:0.f;
}
static float waterLoad(float depth){return sat((depth-18.f)/36.f);}
static float ascentCost(float depth){
    // Integrate the linear extra cost from the current depth to the surface.
    float d=std::max(0.f,depth-18.f),ramp=std::min(36.f,d);
    return (depth*4.5f+4.f*(ramp*ramp/72.f+d-ramp))/4.f;
}
bool irrigated(Cell c)const{
    for(int x=c.x-4;x<=c.x+4;++x)for(int z=c.z-4;z<=c.z+4;++z)
        if(aquatic({x,c.y,z})||aquatic({x,c.y+1,z}))return true;
    return false;
}
float waterPower(V p)const{
    if(!voyage.active)return afloat(p)&&p.y<water.y+1?1.f:0.f;
    auto c=Voyage::gridAt(p+up*.14f);
    float force=0;
    for(auto d:std::array<Cell,6>{{{0,0,0},{1,0,0},{-1,0,0},{0,0,1},{0,0,-1},{0,-1,0}}}){
        Cell t{c.x+d.x,c.y+d.y,c.z+d.z};
        if(voyage.ocean(t))force=std::max(force,Voyage::river(t.x,t.z)?1.f:.7f);
        if(auto w=flow.find(t);w!=flow.end()&&!springs.contains(t))
            force=std::max(force,w->second.falling?1.f:1.f-.08f*w->second.spread);
    }
    return force;
}
void refreshWater(){
    using S=Voyage;
    if(!voyage.active)return;
    voyage.refreshCoast();
    flow.clear();fluidRevision=voyage.revision;
    auto fill=[&](Cell src,int age){
        struct Front{Cell c;int spread,steps;bool down;int bits;};
        vector<Front> pending{{src,0,0,false,255}};
        for(size_t j=0;j<pending.size()&&j<600;++j){
            auto [c,l,n,down,entry]=pending[j];
            if(c.y<=S::base||c.y>=S::roof||l>6||n>age||!voyage.chunks.contains(S::key(c.x,c.z))||
               voyage.ocean(c))continue;
            int open=voyage.openings(c);
            if(!down&&l*.22f>=1.f)open&=15;
            int wet=S::connectedBits(entry,open);
            if(!wet)continue;
            if(auto it=flow.find(c);it!=flow.end()){
                if(it->second.spread<=l&&!(wet&~it->second.bits))continue;
                wet|=it->second.bits;
                l=std::min(l,it->second.spread);
            }
            bool wall=false;
            for(const auto& b:parts)if(b.alive&&b.type!=Hydro&&!poweredHull(b.type)&&b.type!=Rowboat&&
                (wallKind(b.type)||floorPanel(b.type)||natural(b.type)||b.type==Plank||b.type==TarRoad)){
                V q=b.q().inverse()*(c.center()-b.center()),e=b.half();
                if(fabsf(q.x)<e.x+.7f&&fabsf(q.y)<e.y+.96f&&fabsf(q.z)<e.z+.7f){wall=true;break;}
            }
            if(wall)continue;
            Cell lower{c.x,c.y-1,c.z};
            int falls=lower.y>S::base?S::throughFace(wet,4,-1)&voyage.openings(lower):0;
            flow[c]={l,down||falls!=0,wet};
            if(falls){pending.push_back({lower,l,n+1,true,falls});continue;}
            if(l==6)continue;
            for(int axis:{1,2})for(int i:{-1,1}){
                int edge=S::throughFace(wet,axis,i);
                if(edge)pending.push_back({S::adjacent(c,axis,i),l+1,n+1,false,edge});
            }
        }
    };
    for(auto& [c,t]:springs)fill(c,(voyage.clock-t)/5);
}
static int oreDrop(int t){
    if(t>=Voyage::CoalRock&&t<=Voyage::UraniumRock){
        static constexpr int drops[]={Coal,Copper,IronOre,GoldOre,Diamond,UraniumOre};
        return drops[t-Voyage::CoalRock];
    }
    return t==Voyage::Tilled?int(SoilCube):TurfCube+t-1;
}
static int terrainType(int k){
    return natural(k)?k-TurfCube+1:k>=CoalOre&&k<=UraniumOre?Voyage::CoalRock+k-CoalOre:0;
}
static int toolGroup(int k){return k<WoodPick||k>GemHoe?-1:(k-WoodPick)/5;}
float harvestRate(int t)const{
    int need=t==Voyage::Wood||t==Voyage::Leaves?2:
        t==Voyage::Grass||t==Voyage::Soil||t==Voyage::Sand||t==Voyage::Tilled?1:0;
    if(toolGroup(item())==need){
        constexpr float efficiency[]={.41f,.53f,.73f,.87f,1.12f};
        return efficiency[(item()-WoodPick)%5]*(need==0?1.f:1.42f);
    }
    if(t==Voyage::Leaves)return .55f;
    if(t>=Voyage::CoalRock&&t<=Voyage::UraniumRock)return .075f;
    return t==Voyage::Rock||t==Voyage::Metal?.13f:t==Voyage::Wood?.26f:.34f;
}
void spillChest(const string& id,V at){
    if(auto it=lockers.find(id);it!=lockers.end()){
        for(auto [k,n]:it->second)if(n>0)dropItem(at,k,n);
        lockers.erase(it);
    }
    if(id==homeBed){homePoint={.75f,Voyage::floorY,4.25f};homeBed.clear();}
}
// A partial hillside plot can have four different soil heights. Plant and
// drop only on the columns that exist, even at the edge of a terrace.
static float fieldHeight(Cell c,int mask,int column){
    if(!mask||(mask&(16<<column)))return (c.y+1)*Voyage::unit;
    if(mask&(1<<column))return c.y*Voyage::unit+1;
    return c.y*Voyage::unit;
}
V cropTop(Cell c)const{
    int mask=voyage.maskAt(c);
    if(!mask)return c.center()+up;
    V top=c.center()-up;
    for(int column=0;column<4;++column){
        float h=fieldHeight(c,mask,column);
        if(h>top.y)top={c.x*2.f+.5f+(column&1),h,c.z*2.f+.5f+(column>>1)};
    }
    return top;
}
void harvestAt(Cell c,bool replant=false){
    auto it=fields.find(c);if(it==fields.end())return;
    auto& plant=it->second;
    if(replant&&!plant.ready())return;
    V p=cropTop(c)+up*.4f;
    if(plant.ready()){
        creditJob(Field);
        // Reserve one of the normal drops for the next planting.
        if(plant.seed==Seed){
            dropItem(p,Wheat,2);dropItem(p,Seed,replant?1:2);
        }else dropItem(p,plant.seed,replant?2:3);
    }else dropItem(p,plant.seed);
    if(replant)plant.age=0;
    else fields.erase(it);
}
bool plantable(int k)const{return k==Potato||k==Carrot||k==Seed;}
bool garden(World& w){
    auto c=voyage.aim;int k=item(),t=voyage.aimType;
    if(feedWild(w))return true;
    if(k==Hands&&t&&!live(aim)){
        int kind=wildYield(c);
        if(kind>=0){pickWild(w,c,kind);return true;}
    }
    if(k==Bucket&&stock[k]){
        auto sight=view(w);
        for(float d=0;d<=(point-sight.eye).len()+.15f;d+=.15f){
            auto at=Voyage::gridAt(sight.eye+sight.forward*d);
            // Ignore intervening runoff when the player aims at a spring.
            if(!voyage.seaAt(sight.eye+sight.forward*d)&&!springs.contains(at))continue;
            springs.erase(at);refreshWater();
            consume(k);refund(WaterPail);return true;
        }
        if(t==Voyage::Oil){refund(Crude);return true;}
        note(w,"수면 또는 석유층을 조준하세요");return true;
    }
    if(k==WaterPail&&stock[k]){
        auto a=voyage.place;
        if(t&&!voyage.block(a)&&!aquatic(a)&&!fields.contains({a.x,a.y-1,a.z})){
            springs[a]=voyage.clock;refreshWater();consume(k);refund(Bucket);
        }else note(w,"물이 놓일 빈칸을 조준하세요");
        return true;
    }
    if(toolGroup(k)==3&&(t==Voyage::Soil||t==Voyage::Grass)){
        voyage.change(c,Voyage::Tilled,voyage.maskAt(c));hitHand=12;
        chipStrike(w,point,up,Voyage::Tilled,5);
        note(w,irrigated(c)?"젖은 경작지":"마른 경작지 · 물이 필요합니다");return true;
    }
    if(t==Voyage::Tilled&&(toolGroup(k)==3||(plantable(k)&&stock[k]))){
        auto it=fields.find(c);
        if(it!=fields.end()){
            if(toolGroup(k)!=3){note(w,"이미 작물이 자라고 있습니다");return true;}
            if(!it->second.ready()){
                note(w,irrigated(c)?"다 자란 뒤 수확할 수 있습니다":"가까운 곳에 물을 놓아 주세요");
                return true;
            }
            string name=itemLabel(it->second.produce());
            harvestAt(c,true);hitHand=12;
            chipStrike(w,point+up*.22f,up,Voyage::Leaves,2);
            note(w,name+" 수확 · 다시 심었습니다");return true;
        }
        if(toolGroup(k)==3){note(w,"밀 씨앗, 감자, 당근을 심을 수 있습니다");return true;}
        if(voyage.block({c.x,c.y+1,c.z})){note(w,"경작지 위를 비워 주세요","deny");return true;}
        fields[c]={k,0};consume(k);hitHand=12;
        chipStrike(w,point,up,Voyage::Tilled,5);
        note(w,irrigated(c)?"심었습니다":"물이 닿으면 자랍니다");return true;
    }
    if(k==Oxygen){
        if(stock[k]&&swimming&&swimEnergy<99.f){
            swimEnergy=std::min(100.f,swimEnergy+75.f);
            hitHand=12;consume(k);note(w,"비상 산소 공급 · 수영 게이지 회복");
        }else note(w,swimming?"수영 게이지가 가득 찼습니다":"물속에서 사용할 수 있습니다");
        return true;
    }
    if(nutrition(k)>0){
        if(stock[k]&&fullness<99.9f){
            fullness=std::min(100.f,fullness+nutrition(k));
            hitHand=12;note(w,itemLabel(k)+" 먹기");consume(k);
        }
        return true;
    }
    return false;
}
void survivalFort(World& w){
    if(voyage.orbital)return;
    if(castleReady||flat(w.player.feet-castle).sq()>130*130)return;
    castleReady=true;makeCastle();fort.pop_back();
    // Spawn only on discovery. Save both the contents and the physical chest.
    for(int j=0;j<4;++j){
        V p=castle+V{j%2?9.f:-9.f,0,j<2?18.f:-13.f};
        string id=nextId();
        add(J{{"id",id},{"kind","chest"},{"at",p.json()}},true);
        unsigned h=Voyage::hash(voyage.clock+j,w.frame+37*j);
        auto& stash=lockers[id];
        stash[RifleKit+int(h%5)]=1;stash[AmmoBox]=3+int((h>>8)%8);
        stash[j%3==0?Seed:j%3==1?Potato:Carrot]=3+int((h>>9)%4);
        stash[j%2?BakedPotato:Bread]=3+int((h>>12)%6);
        stash[IronBar]=5+int((h>>16)%8);stash[j%2?Diamond:GoldBar]=2+int((h>>24)%4);
    }
}
#include "block_water_access.inl"
void living(World& w,const Input& in){
    if(voyage.revision!=fluidRevision||(!springs.empty()&&voyage.clock%5==0))refreshWater();
    survivalFort(w);
    if(!extraTurn){
        solarClock=(solarClock+1)%64800;
        if(solarClock%60==0){
            for(auto& [cell,timer]:foraged)--timer;
            std::erase_if(foraged,[](const auto& v){return v.second<=0;});
        }
    }
    day=night()?.045f:1.f;
    if(!extraTurn&&voyage.clock%60==0)for(auto& [c,plant]:fields){
        if(plant.ready()||!voyage.chunks.contains(Voyage::key(c.x,c.z))||!irrigated(c))continue;
        if(!voyage.block({c.x,c.y+1,c.z}))plant.age=std::min(ripeAge,plant.age+(night()?15:60));
    }
    if(!homeBed.empty()){
        int id=index(homeBed);
        if(!live(id)){homeBed.clear();homePoint={.75f,Voyage::floorY,4.25f};}
        else if(!carrying(id))homePoint=parts[id].p+up*1.05f;
    }
    if(voyage.orbital&&homeBed.empty())homePoint=Voyage::airlock();
    w.spawn=homePoint;
    auto& h=w.player;
    if(!live(rowing)||driver>=0)rowing=-1;
    bool chestWet=driver<0&&rowing<0&&waterAt(h.feet+up*1.12f);
    shoreLaunch=shoreLaunch&&chestWet&&h.velocity.y>0&&!in.push;
    bool swim=chestWet&&!shoreLaunch;
    if(!swim)swimEnergy=std::min(100.f,swimEnergy+dt*14);
    swimming=swim;
    underwater=driver<0&&rowing<0&&waterAt(h.feet+up*2.05f);
    if(swim){
        float depth=underwater?divingDepth(h.feet):0;
        float reserve=ascentCost(depth)+12;
        float before=swimEnergy;
        swimEnergy=std::max(0.f,before-dt*((in.sprint?8.5f:4.5f)+4*waterLoad(depth)));
        if(depth>2&&before>reserve&&swimEnergy<=reserve)combatSound(w,"click",-8);
        bool tired=swimEnergy<=0;
        float upRate=tired?-1.25f:in.push?-3.4f:in.jump?4.0f:underwater?1.4f:0.f;
        if(!in.push&&!tired&&!underwater&&!in.jump)upRate=waterAt(h.feet+up*1.62f)?.74f:-.65f;
        h.velocity.y=upRate+w.physics.gravity*dt;
        if(tired&&w.frame%45==0){
            hurtPlayer(w,8,Harm::Drowning);
            if(health==100){swimEnergy=100;swimming=underwater=false;}
        }
    }
}
J saveEcology()const{
    J waterList=A{},farm=A{},boxes=J::obj(),picked=A{};
    for(auto& [c,t]:foraged)picked.push(A{c.x,c.y,c.z,t});
    for(auto& [c,t]:springs)waterList.push(A{c.x,c.y,c.z,t});
    for(auto& [c,b]:fields)farm.push(A{c.x,c.y,c.z,itemKey(b.seed),b.age});
    for(auto& [id,items]:lockers){
        J box=J::obj();for(auto [k,n]:items)if(n>0)box[itemKey(k)]=n;
        boxes[id]=box;
    }
    return J{{"water",waterList},{"foraged",picked},{"fields",farm},{"chests",boxes},{"castle",castleReady},{"solar",solarClock},
             {"bed",homeBed},{"home",homePoint.json()},{"swim",swimEnergy},{"shoreLaunch",shoreLaunch},{"swimming",swimming},{"submerged",underwater},{"row",name(rowing)}};
}
void loadEcology(World& w,const J& s){
    if(!voyage.active)return;
    for(auto& v:s.at("foraged").items())if(v.size()==4)
        foraged[{int(v[0].f()),int(v[1].f()),int(v[2].f())}]=std::clamp(int(v[3].f()),1,120);
    for(auto& v:s.at("water").items())springs[{int(v[0].f()),int(v[1].f()),int(v[2].f())}]=int(v[3].f());
    for(auto& v:s.at("fields").items()){
        int k=lookupItem(v[3].text());
        if(plantable(k))fields[{int(v[0].f()),int(v[1].f()),int(v[2].f())}]={k,std::clamp(int(v[4].f()),0,ripeAge)};
    }
    for(auto& [id,m]:s.at("chests").fields())for(auto& [key,val]:m.fields()){
        int k=lookupItem(key);if(k>=0&&k<Count&&val.f()>0)lockers[id][k]=int(val.f());
    }
    solarClock=std::clamp(s.integer("solar",6000),0,64799);swimEnergy=std::clamp(s.num("swim",100),0.f,100.f);
    shoreLaunch=s.yes("shoreLaunch");swimming=s.yes("swimming");underwater=s.yes("submerged");
    homeBed=s.str("bed");homePoint=vec(s.at("home"),homePoint);w.spawn=homePoint;
    if((castleReady=s.yes("castle"))){makeCastle();fort.pop_back();}
}
void environmentInfo(World& w){
    auto& s=w.state;
    s["dusk"]=night();s["swim"]=swimming;s["underwater"]=underwater;s["breath"]=swimEnergy;
    s["rowing"]=live(rowing);s["depth"]=std::max(0,int(-w.player.feet.y));s["flowCells"]=int(flow.size());
    V feet=w.player.feet;
    float depth=underwater?divingDepth(feet):0;
    bool atSea=swimming||live(rowing);
    int bottom=0;
    if(atSea&&voyage.seaAt({feet.x,-.05f,feet.z}))
        bottom=std::max(0,int(-terrainHeight({feet.x,-.2f,feet.z})));
    s["waterDepth"]=int(depth);
    s["seabedDepth"]=bottom;
    s["waterPressure"]=depth>0?int(10+depth+.5f):0; // tenths of a bar
    s["deepSea"]=depth>=30;
    string level=depth>=30?"심해 ":depth>0?"잠수 ":"수면 ";
    if(depth>0)level+=std::to_string(int(depth))+" m";
    if(bottom)level+=(depth>0?"  ·  ":"")+string("수심 ")+std::to_string(bottom)+" m";
    if(s.yes("submarine")){
        depth=s.num("subDepth");
        bottom=int(roundf(depth+s.num("subClearance")));
        s["waterDepth"]=int(depth);s["seabedDepth"]=bottom;
        s["waterPressure"]=int(10+depth+.5f);
        s["deepSea"]=depth>=30;
        level=string(depth>=30?"심해":"잠수함")+"  ·  수심 "+std::to_string(bottom)+" m";
    }
    s["inHabitat"]=voyage.dryCell(Voyage::gridAt(feet+up));
    s["harborOnline"]=false;s["harborDepth"]=0;
    for(auto [k,deck]:voyage.harbors){
        V delta=feet-Voyage::harborPoint(k,deck);
        if(fabsf(delta.y)>14||flat(delta).sq()>32*32)continue;
        s["harborOnline"]=voyage.pressurized(Voyage::pump(k,deck));
        s["harborDepth"]=-2*deck;
        if(s.yes("inHabitat"))level="해저 마을  ·  산소 공급 중";
        else if(!s.yes("harborOnline"))level="침수  ·  광장 바닥 중앙에 조명 설치";
        else level+="  ·  북쪽 도크 "+std::to_string(-2*deck)+" m";
        break;
    }
    s["waterInfo"]=bottom||depth>0||s.num("harborDepth")?level:"";
    int marineCount=0;
    s["seaThreat"]="";
    float nearest=10*10;
    for(auto& f:wildlife){
        if(!f.hp||!f.marine())continue;
        float d=(f.p-feet).sq();
        if(d<32*32)++marineCount;
        if(!swimming||!f.hunting||d>=nearest)continue;
        nearest=d;
        s["seaThreat"]=string(f.info().name)+(f.windup||f.burst?" 돌진!":" 접근");
    }
    s["marineCount"]=marineCount;
    if(!s.str("seaThreat").empty())s["waterInfo"]=s.str("seaThreat")+"  ·  "+std::to_string(int(depth))+" m";
    flagshipInfo(w,s);
    s["caveZone"]="";
    if(!atSea&&!s.yes("submarine")&&!s.yes("inHabitat")&&feet.y<0&&s.str("waterInfo").empty()){
        auto cell=Voyage::gridAt(feet);
        auto key=Voyage::cavernCentre(cell.x,cell.z);
        auto shape=voyage.cavern(cell.x,cell.z,Voyage::altitude(cell.x,cell.z));
        string area;
        if(shape.axis&&fabsf(feet.y-shape.step*2.f)<4.5f)area=shape.axis==1?"야영지 갱도":"심층 갱도";
        else if(shape.lower&&feet.y<-41.f)area="심층 광맥";
        else if(shape.shaft)area="수직 동굴";
        else if(shape.level&&feet.y>=shape.level*2-1&&feet.y<shape.roofY*2)
            area=Voyage::galleryName(voyage.cavernStyle(key));
        auto town=Voyage::mineCentre(cell.x,cell.z);
        if(voyage.mineTowns.contains(town)){
            if(Voyage::mineRoom(town,feet)){CityLog city;city.underground=true;city.body=voyage.planet;city.center=town;area=city.name();}
            else if(fabsf(feet.y-Voyage::galleryY*2)<3&&cell.x<=town.first-9&&cell.x>=town.first-15&&
                    abs(cell.z-town.second)<=1)area="지하 도시 입구";
        }
        if(!area.empty()){
            s["caveZone"]=area;s["waterInfo"]=area+"  ·  지하 "+std::to_string(int(-feet.y))+" m";
        }
    }
    if(voyage.active&&voyage.overSkyDeck(feet)&&!s.yes("space")&&!onShuttle())
        s["waterInfo"]=voyage.skyName()+"  ·  고도 "+std::to_string(int(feet.y))+" m";
    if(voyage.orbital)s["waterInfo"]=string(portName(voyage.planet))+"  ·  "+planets[voyage.planet].name+" 궤도";
    s["ascendNow"]=swimming&&swimEnergy<=(depth>2?ascentCost(depth)+12:20);
    int hour=(solarClock/2700+4)%24,minute=solarClock/45%60;
    s["clockHour"]=hour;
    auto digits=[](int n){return (n<10?"0":"")+std::to_string(n);};
    s["clockText"]=digits(hour)+":"+digits(minute);
    // The existing clock has 16 daylight hours and 8 hours for sleep.
    // Keep the sky continuous across both the sleep threshold and day rollover.
    float angle=pi*(night()?1.f+(solarClock-43200)/21600.f:solarClock/43200.f);
    float elevation=sinf(angle);
    s["skyNight"]=smooth((.17f-elevation)/.39f);
    s["skyGlow"]=1.f-smooth(fabsf(elevation-.055f)/.36f);
    s["skyEast"]=cosf(angle);
    s["skyAltitude"]=elevation;
    s["worldAction"]="";
    bool hoe=toolGroup(item())==3;
    if((voyage.aimType==Voyage::Grass||voyage.aimType==Voyage::Soil)&&hoe){
        s["farmAction"]="경작";s["worldAction"]="우클릭 · 경작";
    }else if(voyage.aimType==Voyage::Tilled){
        auto c=voyage.aim;
        bool wet=irrigated(c);
        string a=wet?"젖은 경작지":"마른 경작지";
        if(auto it=fields.find(c);it!=fields.end()){
            auto& plant=it->second;
            a=itemLabel(plant.produce());
            s["cropGrowth"]=plant.age/float(ripeAge);
            if(plant.ready()){
                a+=hoe?" · 우클릭 수확 후 다시 심기":" · 수확 가능";
                if(hoe)s["farmAction"]="수확 후 다시 심기";
            }else{
                bool covered=voyage.block({c.x,c.y+1,c.z})!=0;
                s["cropPaused"]=!wet||covered;
                a+=" "+std::to_string(plant.age*100/ripeAge)+"%";
                a+=covered?" · 위를 비우세요":!wet?" · 물 필요":night()?" · 밤에는 느리게 성장":" · 성장 중";
            }
        }else if(plantable(item())){
            s["farmAction"]="심기";
            a+=" · 우클릭 심기";
        }
        s["worldAction"]=a;
    }else if(voyage.aimType==Voyage::Oil)s["worldAction"]="석유층  ·  철 양동이";
    else if(voyage.aimType&&voyage.aim.y<-3){
        int patch=voyage.seaPlant(voyage.aim);
        if(patch)s["worldAction"]=patch==3?"발광 산호  ·  바닥 채취로 조명 획득":"해조 군락  ·  바닥 채취로 다시마 획득";
    }
    if(voyage.aimType&&item()==Hands&&!live(aim)){
        int k=wildYield(voyage.aim);
        if(k>=0){s["farmAction"]="채집";s["worldAction"]=itemLabel(k)+"  ·  우클릭 채집";}
    }
    if(live(aim)){
        int k=parts[aim].type;
        if(stationKind(k)||k==Bed||k==Rowboat)s["worldAction"]=itemLabel(k)+(k==Bed?"  ·  휴식":k==Rowboat?"  ·  삽으로 노 젓기":"  ·  열기");
        if(k==Chest)s["worldAction"]=chestHint(parts[aim].id);
        if(k==WindChime)s["worldAction"]="구름꽃 풍경  ·  주변의 새와 달빛나방을 유인";
        if(k==Submarine)s["worldAction"]="잠수함 · 제어석과 배터리를 장착하고 선체까지 배선";
        if(k==Hydro)s["worldAction"]="수력  "+std::to_string(int(waterPower(parts[aim].p)*100))+"%";
    }
    bool nearby=live(boardTarget(w));
    s["canBoard"]=nearby;
    if(live(rowing))s["worldAction"]=hasPaddle()?"WASD 노 젓기 · E 내리기":"노를 저으려면 삽 필요 · E 내리기";
    else if(nearby)s["worldAction"]="E  ·  배 탑승";
    fieldInfo(w);
}
