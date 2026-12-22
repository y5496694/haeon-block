// Persistent personal records. These never enter the stack, chest or death-drop paths.
enum GoalKind {Deliver,Make,Dig,Field,Survey,Build,Swim,Climb,Depth,Defend,Walk,Glide,Dive,SkyRun,SkyFerry,BeaconRun,FreightSale,PortStamp};
struct Errand {
    const char* title;
    const char* request;
    GoalKind type;
    int item,goal,reward;
    int coins()const{return 20+10*reward;}
};
static constexpr Errand offers[]={
    {"무너진 다리","다리를 고치려면 판자가 네 장 필요하네.",Deliver,Plank,4,1},
    {"광장 포장","수레바퀴가 빠져서 길을 다시 깔아야 해요.",Deliver,RockCube,8,3},
    {"책방의 서가","아이들이 빌려온 책을 둘 선반을 만들려 해요.",Deliver,Plank,12,3},
    {"안개 등대","밤길을 밝힐 등불을 새로 만들어 주세요.",Make,Torch,4,4},
    {"목수의 견습생","새 창고에 들어갈 나무 문이 필요해요.",Make,WoodDoor,2,5},
    {"깊은 뿌리","광맥이 어디까지 이어지는지 조사해 주세요.",Depth,-1,18,5},
    {"광장의 정원","직접 키운 작물을 수확하는 법을 보여 주세요.",Field,-1,2,6},
    {"탐사 표본","지층을 깨서 돌 단면을 조사해 주세요.",Dig,Voyage::Rock,9,4},
    {"화로의 불씨","대장간에서 쓸 석탄이 부족해요.",Deliver,Coal,6,4},
    {"숙소 복구","빈집에 놓을 침대를 만들어 주세요.",Make,Bed,1,4},
    {"온실 복구","금이 간 온실의 유리를 교체하려 해요.",Deliver,GlassCube,6,6},
    {"야간 순찰","외곽을 돌며 순찰로가 안전한지 확인해 주세요.",Walk,-1,220,4},
    {"전망대","높은 곳에서 바람의 방향을 확인해 주세요.",Climb,-1,30,5},
    {"수로 점검","직접 헤엄쳐서 수로의 흐름을 확인해 주세요.",Swim,-1,10,4},
    {"방어선","광장을 지킬 방벽을 세워 주세요.",Build,-1,5,4},
    {"물자 지원","남는 구리로 통신선을 수리할 수 있어요.",Deliver,Copper,7,5},
    {"철도 복원","철 주괴를 제련해 궤도를 복원해 주세요.",Make,IronBar,5,6},
    {"산등성이 관측","지도에 표시한 동쪽 관측점으로 가 주세요.",Survey,-1,1,4},
    {"견고한 공구","채굴반에 철 곡괭이를 만들어 주세요.",Make,IronPick,1,6},
    {"연료 비축","석유를 정제해 비상 연료를 확보해 주세요.",Make,Plastic,2,7},
    {"야전 식당","오늘따라 손님이 많네요. 빵을 구해 주세요.",Deliver,Bread,2,6},
    {"구조 신호","통신기를 고칠 회로가 필요해요.",Deliver,Chip,2,7},
    {"재건 사업","우리 마을 근처에 건축 블록을 설치해 주세요.",Build,-1,10,6},
    {"비행 관측","이 마을에서 멀리 떨어진 곳까지 탐사해 주세요.",Glide,-1,185,5},
    {"연못 복원","테라의 깨끗한 물을 떠 오세요. 양동이는 돌려드려요.",Deliver,WaterPail,1,5},
    {"숲의 숨결","테라의 큰 나무에서 종자 표본을 찾아 주세요.",Dig,Voyage::Leaves,5,4},
    {"태풍 관측탑","아우룸의 구름 위로 올라가 기류를 기록해 주세요.",Climb,-1,36,6},
    {"고리 중계소","고리의 전파를 수신할 금 도체를 구해 주세요.",Deliver,GoldBar,2,7},
    {"자수정 지층","비올라의 암석을 분석할 지하 표본이 필요해요.",Depth,-1,28,6},
    {"맥동하는 결정","지각 심부를 조사할 다이아몬드 렌즈가 필요해요.",Deliver,Diamond,1,7},
    {"빙원 탐사","동쪽 얼음 표식까지 가서 빙하의 이동을 확인해 주세요.",Survey,-1,1,5},
    {"동결 방지","빙하 도시의 수도관을 녹일 석탄을 부탁해요.",Deliver,Coal,12,6},
    {"성채 정찰","테라의 성을 지키는 병정을 물리쳐 주세요.",Defend,-1,2,6},
    {"보급선","모험가를 위한 상자를 만들어 주세요.",Make,Chest,2,5},
    {"수압 시험","북쪽 선착장의 하중 시험에 쓸 철 주괴가 필요하네.",Deliver,IronBar,3,4},
    {"전망창 교체","폭풍에 금이 간 전망창 여섯 장을 교체해야 해요.",Deliver,GlassCube,6,4},
    {"해구 측량","해구에서 수심 45 m를 기록해 주세요. 잠수함을 써도 돼요.",Dive,-1,45,7},
    {"잠수 훈련","외벽을 헤엄쳐 돌아보고 해류를 기록해 주세요.",Swim,-1,15,4},
    {"비상 전력","공기 펌프에 예비 배터리를 하나 만들어 주세요.",Make,Battery,1,7},
    {"등대지기","귀항 신호를 위한 조명 블록을 가져와 주세요.",Deliver,LightCube,3,4},
    {"수중 중계기","외부의 잠수함과 교신할 회로를 가져와 주세요.",Deliver,Chip,2,6},
    {"터빈 수리","수력 발전기를 만들어 마을에 전기를 공급해 주세요.",Make,Hydro,1,7},
    {"중앙등의 불씨","광장에 밤새 불을 밝힐 석탄 여섯 덩이를 구해 주겠나?",Deliver,Coal,6,4},
    {"빛을 담은 유리","새 갱도에 비상등을 달려고 해요. 조명 블록 세 개를 부탁해요.",Deliver,LightCube,3,4},
    {"아래층의 지도","붉은 광맥을 찾아 지하 58 m까지 내려갔다 와 주세요.",Depth,-1,58,7},
    {"버섯 포자 연구","황금버섯 숲의 꾀꼬리버섯 네 개가 있으면 재배를 시도해 볼게요.",Deliver,Chanterelle,4,5},
    {"광석 운반대","작업장에 설치할 컨베이어벨트 두 개를 만들어 주세요.",Make,Conveyor,2,6},
    {"교대조의 야식","야간 채굴반이 곧 돌아와요. 숲속 모둠 꼬치 두 개가 필요해요.",Deliver,ForestSpit,2,4},
    {"동굴곰의 흔적","수정굴에 사는 곰의 가죽이 있으면 표본을 남길 수 있어요.",Deliver,BearPelt,1,6},
    {"깊은 곳의 칼날","붉은볏 랩터의 송곳니를 갈아 새 조각칼을 만들고 싶어요.",Deliver,RaptorFang,1,7},
    {"관제탑의 잡음","무전이 자꾸 끊기는군. 안테나를 수리할 구리 네 덩이가 필요하네.",Deliver,Copper,4,4},
    {"하늘 정원 보수","발밑으로 계곡이 보이는 유리 길을 고칠 유리 여섯 개를 부탁해요.",Deliver,GlassCube,6,5},
    {"구름 위 한 바퀴","순환도로의 점검 표식을 동쪽부터 시계 방향으로 통과해 주세요. 차로 돌아도 좋아요.",SkyRun,-1,4,7},
    {"구름꽃 수분 실험","바람을 타고 자라는 구름꽃 두 송이면 실험을 시작할 수 있어요.",Deliver,CloudFlower,2,6},
    {"예비 로터 모터","섬 아래 헬기에서 이상한 소리가 나요. 새 로터 모터를 만들어 주세요.",Make,Rotor,1,7},
    {"착륙장 도시락","첫 비행을 마친 조종사에게 모둠 꼬치 두 개를 전해 주려고 해요.",Deliver,ForestSpit,2,5},
    {"정기편 운항 일지","지상행 헬기를 타고 착륙 시각을 기록한 뒤 돌아와 주세요.",SkyFerry,-1,1,5},
    {"풍경 소리","정원의 바람길에 달 풍경을 만들어 주세요.",Make,WindChime,1,6},
    {"뜨거운 햇빛","아우룸의 햇빛으로 항로등을 켜려 해요. 태양광 발전기를 만들어 주세요.",Make,Solar,1,7},
    {"보랏빛 렌즈","비올라의 먼지 구름을 관측할 다이아몬드 렌즈가 필요해요.",Deliver,Diamond,1,7},
    {"눈보라 대비","눈보라에 발이 묶인 조종사들에게 따뜻한 스튜 세 그릇을 부탁해요.",Deliver,Stew,3,6},
    // Keep older offer indexes stable for the saved per-resident ledger.
    {"산소 재고","다음 교대조가 숨 쉴 산소통 두 개가 모자란다네. 동쪽 상선에 들러 보게.",Deliver,Oxygen,2,5},
    {"관측실 증축","광장 근처에 관측실을 올리려 해요. 반경 65m 안에 블록을 여섯 개 놓아 주세요.",Build,-1,6,6},
    {"궤도 등대","북쪽에서 시작해 서쪽, 남쪽, 동쪽 순서로 외곽의 신호등 네 곳을 켜 주세요.",BeaconRun,-1,4,7},
    {"진공 렌즈","블록 테라를 관측할 렌즈를 만들 유리 여덟 개가 필요해요.",Deliver,GlassCube,8,5},
    {"비상 전력","정비창의 보조 회로가 꺼졌어요. 새 배터리를 한 개 만들어 주세요.",Make,Battery,1,7},
    {"상선 첫 거래","동쪽에 정박한 상선에서 물건을 두 개 팔아 주세요. 어떤 짐이든 좋아요.",FreightSale,-1,2,5},
    {"행성 간 등기","다른 행성의 궤도 도시에 한 번 입항해 등기 수신 기록을 받아 오세요.",PortStamp,-1,1,9},
    {"선체 직조","탄소 섬유 세 묶음이면 미세 운석이 뚫은 선체를 덧댈 수 있어요.",Deliver,Carbon,3,7},
    {"금빛 차폐막","아우룸 고리의 빛을 가릴 차폐막에 금 주괴 두 개가 필요해요.",Deliver,GoldBar,2,6},
    {"결정의 산란","비올라의 보랏빛을 분석할 다이아몬드 두 개를 구해 주세요.",Deliver,Diamond,2,8},
    {"얼어붙은 안테나","니발리스의 안테나에 열선을 감을 구리 여덟 개가 필요해요.",Deliver,Copper,8,6}
};
static constexpr int citizens=8;
static constexpr const char* locals[]={"장로 누리","건축가 다온","탐험가 린","연구원 여울","기술자 하루","상인 바다","기록관 솔","대장장이 로운"};
struct Contract {int id=0,state=0,progress=0;float distance=0;};
struct CityLog {
    Voyage::Key center{};
    int body=0,deck=3;
    bool underground=false;
    std::array<Contract,citizens> jobs{};
    int personAt(int row)const{
        for(int state:{1,0,2})for(int i=0;i<citizens;++i)
            if(jobs[i].state==state&&row--==0)return i;
        return -1;
    }
    int paid()const{int count=0;for(auto& c:jobs)count+=c.state==2;return count;}
    bool done()const{return paid()==citizens;}
    V plaza()const{return Voyage::harborPoint(center,deck);}
    bool sky()const{return deck==Voyage::skyDeck;}
    bool orbital()const{return deck==Voyage::orbitalDeck;}
    int zone()const{return body+(orbital()?bodyCount:0);}
    V checkpoint(int i)const{
        if(orbital()){
            static constexpr V beacons[]={{0,0,-71},{-71,0,0},{0,0,71},{71,0,0}};
            return plaza()+beacons[i%4];
        }
        static constexpr V markers[]={{49,0,0},{0,0,49},{-49,0,0},{0,0,-49}};
        return plaza()+markers[i%4];
    }
    V resident(int i)const{
        if(orbital()){
            static constexpr V crew[]={{0,0,-5},{17,0,2},{-25,0,1},{-1,0,-24},
                {33,0,0},{53,0,0},{-2,0,24},{-41,0,0}};
            return plaza()+crew[i];
        }
        if(sky()){
            static constexpr V high[]={{0,0,-5},{16,0,0},{35,0,0},{-16,0,0},
                {-35,0,0},{0,0,16},{0,0,-18},{0,0,26}};
            return plaza()+high[i];
        }
        if(underground){
            static constexpr V mine[]={{0,0,-4},{-12,0,-10},{12,0,-10},{-12,0,10},{12,0,10},{4,0,4},{-10,0,-2},{12,0,-2}};
            return plaza()+mine[i];
        }
        if(deck<0){
            static constexpr V sea[]={{0,0,-8},{-10,0,-8},{10,0,-8},{-10,0,8},{10,0,8},{-10,0,0},{10,0,0},{0,0,2}};
            return plaza()+sea[i];
        }
        static constexpr V offsets[]={{0,0,-6},{15,0,0},{0,0,18},{-18,0,0},{0,0,-30},{36,0,0},{0,0,38},{-37,0,0}};
        return plaza()+offsets[i];
    }
    string name()const{
        if(orbital())return portName(body);
        if(sky())return Voyage::skyName(body);
        if(underground){
            if(!body&&center==Voyage::Key{25,-21})return "호박등시";
            return "광맥시 "+std::to_string(Voyage::hash(center.first,center.second+body*83)%900+100);
        }
        if(deck<0){
            if(!body&&center==Voyage::Key{-34,19})return "산호항";
            return "해연항 "+std::to_string(Voyage::hash(center.first,center.second)%900+100);
        }
        static const char* prefix[]={"새벽","노을","보라","눈꽃"};
        static const char* district[]={"항","숲","나루","언덕","들","기지","성","마루"};
        if(!body&&center==Voyage::Key{68,14})return "새벽시";
        return string(prefix[body])+district[Voyage::hash(center.first,center.second)%8]+" "+std::to_string(Voyage::hash(center.second,center.first)%900+100);
    }
    void assign(bool first){
        if(orbital()){
            for(int i=0;i<citizens;++i)jobs[i].id=61+i;
            if(first)jobs[0].id=0;
            if(body)jobs[3].id=68+body;
            return;
        }
        if(sky()){
            for(int i=0;i<citizens;++i)jobs[i].id=50+i;
            if(first)jobs[0].id=0;
            if(body==1)jobs[4].id=58;
            if(body==2)jobs[3].id=59;
            if(body==3)jobs[5].id=60;
            return;
        }
        if(underground){
            for(int i=0;i<citizens;++i)jobs[i].id=42+i;
            if(first)jobs[0].id=0;
            return;
        }
        if(deck<0){
            for(int i=0;i<citizens;++i)jobs[i].id=34+i;
            if(first)jobs[0].id=0;
            return;
        }
        unsigned seed=Voyage::hash(center.first+body*61,center.second);
        jobs[0].id=first?0:1+int(seed%2);

        jobs[3].id=24+body*2;
        jobs[6].id=25+body*2;
        int pool[][6]={{3,4,9,14,22,33},{5,11,13,17,23,12},{7,8,10,15,16,18},{6,9,11,14,20,23},{15,16,18,19,21,33}};
        int row=0;
        for(int i:{1,2,4,5,7}){
            seed=Voyage::hash(int(seed),i+body);
            int n=seed%6;
            for(int j=0;j<6;++j){
                int id=pool[row][(n+j)%6];bool used=false;
                for(auto& c:jobs)if(c.id==id)used=true;
                if(!used){jobs[i].id=id;break;}
            }
            ++row;
        }
    }
};
enum StoryScene {FreePlay,Conversation,FirstShard,RestorePendant,DragonAppears,DragonBreaksFree,FinalLight,Afterword};
struct Chronicle{
    vector<CityLog> cities;
    int shards[4]{};
    V lastDeath{};
    int deathPlanet=-1;
    int coins=0,bounty=0,portsServed=0;
    int deliveryCount()const{
        int n=0;
        for(int i=0;i<4;++i)if(portsServed&(1<<i))++n;
        return n;
    }
    Hunt hunt;
    int stars=0,policeBody=-1,evade=0,cautionTime=0;
    bool dispatch=false;
    string district;
    std::map<string,int> assaults;
    static constexpr int coinLimit=999999999;
    int scene=0,age=0,town=-1,local=-1,reply=0,page=-1;
    int trackedTown=-1,trackedPerson=-1;
    bool ending=false;
    int total()const{return shards[0]+shards[1]+shards[2]+shards[3];}
    void play(int s){scene=s;age=reply=0;}
    bool locked(int city,int person)const{
        return !cities.empty()&&cities[0].jobs[0].state!=2&&(city!=0||person!=0);
    }
    bool canTrack(int city,int person)const{
        return city>=0&&city<int(cities.size())&&person>=0&&person<citizens&&
               !locked(city,person)&&cities[city].jobs[person].state!=2;
    }
    bool tracking()const{return canTrack(trackedTown,trackedPerson);}
    void unpin(){trackedTown=trackedPerson=-1;}
    void trackRow(int row){
        if(page<0||page>=int(cities.size()))return;
        int person=cities[page].personAt(row);
        if(!canTrack(page,person))return;
        if(trackedTown==page&&trackedPerson==person){unpin();return;}
        trackedTown=page;trackedPerson=person;
    }
    J save()const{
        J list=A{},counts=A{};
        for(int n:shards)counts.push(n);
        for(auto& city:cities){
            J entries=A{};
            for(auto& j:city.jobs)entries.push(A{j.id,j.state,j.progress,j.distance});
            list.push(J{{"x",city.center.first},{"z",city.center.second},{"world",city.body},{"deck",city.deck},{"underground",city.underground},{"jobs",entries}});
        }
        J saved{{"lastDeath",lastDeath.json()},{"deathPlanet",deathPlanet},{"coins",coins},{"bounty",bounty},{"hunt",hunt.save()},
                 {"stars",stars},{"policeBody",policeBody},{"evade",evade},{"dispatch",dispatch},
                 {"district",district},{"cautionTime",cautionTime},{"cities",list},{"trackedTown",trackedTown},{"trackedPerson",trackedPerson},{"page",page},{"shards",counts},{"scene",scene},{"age",age},{"town",town},{"person",local},{"reply",reply},{"ending",ending}};
        if(portsServed)saved["portsServed"]=portsServed;
        return saved;
    }
    void load(const J& s){
        if(!s.object())return;
        coins=std::clamp(s.integer("coins"),0,coinLimit);
        portsServed=s.integer("portsServed")&15;
        bounty=std::clamp(s.integer("bounty"),0,coinLimit);
        hunt.load(s.at("hunt"));
        stars=std::clamp(s.integer("stars"),0,5);district=s.str("district");
        policeBody=s.integer("policeBody",-1);dispatch=s.yes("dispatch");
        evade=std::clamp(s.integer("evade"),0,900);
        cautionTime=std::clamp(s.integer("cautionTime"),0,900);
        lastDeath=vec(s.at("lastDeath"));
        deathPlanet=s.at("lastDeath").size()==3?std::clamp(s.integer("deathPlanet",-1),-1,7):-1;
        for(int i=0;i<4;++i)shards[i]=std::clamp(int(s.at("shards")[i].real()),0,300-total());
        for(auto& r:s.at("cities").items()){
            CityLog city;
            city.center={r.integer("x"),r.integer("z")};
            city.body=std::clamp(r.integer("world"),0,3);
            city.underground=r.yes("underground");
            int deck=r.integer("deck",3);
            city.deck=city.underground?Voyage::galleryY:(deck==Voyage::skyDeck||deck==Voyage::orbitalDeck)?deck:std::clamp(deck,-21,3);
            if(r.at("jobs").size()!=citizens)continue;
            for(int i=0;i<citizens;++i){
                auto& j=r.at("jobs")[i];auto& c=city.jobs[i];
                c.id=std::clamp(int(j[0].real()),0,int(std::size(offers))-1);
                c.state=std::clamp(int(j[1].real()),0,2);c.progress=std::clamp(int(j[2].real()),0,offers[c.id].goal);
                c.distance=std::clamp(j[3].f(),0.f,100000.f);
            }
            cities.push_back(city);
        }
        scene=std::clamp(s.integer("scene"),0,int(Afterword));age=std::clamp(s.integer("age"),0,3000);
        town=s.integer("town",-1);local=s.integer("person",-1);reply=std::clamp(s.integer("reply"),0,2);
        page=std::clamp(s.integer("page",-1),-1,int(cities.size())-1);
        trackedTown=s.integer("trackedTown",-1);trackedPerson=s.integer("trackedPerson",-1);
        if(!tracking())unpin();
        ending=s.yes("ending");
        if(town<0||town>=int(cities.size())||local<0||local>=citizens){
            town=local=-1;if(scene==Conversation)play(FreePlay);
        }
    }
} tale;
J surfaces[8];
static V starGate(){return Voyage::plaza({68,14})+V{-42,0,0};}
bool atStarGate(const World& w)const{
    return voyage.active&&!voyage.zone()&&!onShuttle()&&!w.state.yes("space")&&
           driver<0&&rowing<0&&grip<0&&(w.player.feet-starGate()).sq()<10.f;
}
bool localPort(const World& w)const{
    return voyage.zone()&&driver<0&&((w.player.feet-transferPad(w)).sq()<13||
        (voyage.orbital&&(w.player.feet-Voyage::freightPad()).sq()<13));
}
int jobNow(const Contract& job)const{
    auto& q=offers[job.id];
    return q.type==Deliver?std::min(q.goal,stock[q.item]):job.progress;
}
bool jobReady(const Contract& job)const{return job.state==1&&jobNow(job)>=offers[job.id].goal;}
string demand(const Contract& job)const{
    auto& q=offers[job.id];
    string target;
    switch(q.type){
    case Deliver:target=itemLabel(q.item)+" 전달";break;
    case Make:target=itemLabel(q.item)+" 제작";break;
    case Dig:target=string(Voyage::labels[q.item])+" 채취";break;
    case Field:target="다 자란 작물 수확";break;
    case Survey:target="동쪽 관측점 도착";break;
    case Build:target="마을 65 m 안에 블록 설치";break;
    case Swim:target="수영 시간 (초)";break;
    case Dive:target="최대 잠수 깊이 (m)";break;
    case Climb:target="고도 (m)";break;
    case Depth:target="지하 깊이 (m)";break;
    case Defend:target="성채 병정 처치";break;
    case SkyRun:{
        static const char* points[]={"동쪽","남쪽","서쪽","북쪽"};
        target=job.progress==q.goal?"순환도로 점검":string("순환도로 ")+points[job.progress]+" 표식";
        break;
    }
    case BeaconRun:{
        static const char* route[]={"북쪽","서쪽","남쪽","동쪽"};
        target=job.progress>=q.goal?"궤도 등대":string(route[job.progress])+" 등대";
        break;
    }
    case PortStamp:target="다른 행성 궤도 도시 입항";break;
    case FreightSale:target="동쪽 우주 상선에 판매";break;
    case SkyFerry:target="지상행 헬기 하차";break;
    case Walk:target="도보 이동 (m)";break;
    case Glide:target="광장에서 거리 (m)";break;
    }
    return target+"  "+std::to_string(jobNow(job))+"/"+std::to_string(q.goal);
}
void creditJob(GoalKind kind,int item=-1,int count=1,V at={}){
    if(!voyage.active)return;
    for(auto& city:tale.cities)if(city.zone()==voyage.zone()&&!city.done())
        for(auto& j:city.jobs)if(j.state==1){
            auto& q=offers[j.id];
            if(q.type!=kind||q.item!=item)continue;
            if(kind==Build&&flat(at-city.plaza()).sq()>65*65)continue;
            j.progress=std::min(q.goal,j.progress+count);
        }
}
void explore(World& w,V previous){
    auto p=w.player.feet;
    if(w.state.yes("space"))return;
    auto& cities=tale.cities;
    if(voyage.orbital){
        bool known=false;
        for(auto& c:cities)if(c.orbital()){
            if(c.body==voyage.planet){known=true;continue;}
            for(auto& j:c.jobs)if(j.state==1&&offers[j.id].type==PortStamp&&!j.progress){
                j.progress=1;note(w,c.name()+" 등기 수신 완료","click");
            }
        }
        if(!known){
            CityLog city;city.body=voyage.planet;city.deck=Voyage::orbitalDeck;
            city.assign(cities.empty());cities.push_back(city);
            note(w,city.name()+" 발견  ·  광장 북쪽 정비창과 식당, 동쪽 우주 상선");
        }
    }
    if(!onShuttle()&&voyage.overSkyDeck(p)){
        auto k=voyage.skyKey();
        bool known=false;
        for(auto& c:cities)if(c.sky()&&c.center==k&&c.body==voyage.planet){known=true;break;}
        if(!known){
            CityLog city;city.body=voyage.planet;city.center=k;city.deck=Voyage::skyDeck;
            city.assign(cities.empty());cities.push_back(city);
            note(w,city.name()+" 발견  ·  광장 북쪽에 비행 공방과 구름 상회");
        }
    }
    for(auto [k,present]:voyage.districts){
        if(!present||(p-Voyage::plaza(k)).sq()>74*74)continue;
        bool known=false;
        for(auto& c:cities)if(!c.underground&&!c.sky()&&!c.orbital()&&c.center==k&&c.body==voyage.planet){known=true;break;}
        if(known)continue;
        CityLog city;city.body=voyage.planet;city.center=k;city.assign(cities.empty());
        // A finite garrison can be defeated before discovery. Offer a
        // combat objective only if the local castle still has enough guards.
        if(!city.body&&(cities.empty()||Voyage::hash(k.first,k.second)%3==0)){
            int remaining=0;
            for(auto& guard:guards)if(guard.hp>0)++remaining;
            if(!castleReady||remaining>=2)city.jobs[5].id=32;
        }
        cities.push_back(city);
        note(w,city.name()+" 발견  ·  인벤토리에 마을 등록");
    }
    for(auto [k,deck]:voyage.harbors){
        V delta=p-Voyage::harborPoint(k,deck);
        if(fabsf(delta.y)>14||flat(delta).sq()>26*26)continue;
        bool known=false;
        for(auto& c:cities)if(!c.underground&&!c.sky()&&!c.orbital()&&c.center==k&&c.body==voyage.planet){known=true;break;}
        if(known)continue;
        CityLog city;city.center=k;city.deck=deck;city.body=voyage.planet;city.assign(cities.empty());
        cities.push_back(city);
        note(w,city.name()+" 발견  ·  해저 마을 북쪽에 잠수함 정박 가능");
    }
    if(p.y<-18)for(auto k:voyage.mineTowns){
        if(!Voyage::mineRoom(k,p,1.f))continue;
        bool known=false;
        for(auto& c:cities)if(c.underground&&c.center==k&&c.body==voyage.planet){known=true;break;}
        if(known)continue;
        CityLog city;city.center=k;city.deck=Voyage::galleryY;city.underground=true;
        city.body=voyage.planet;city.assign(cities.empty());
        cities.push_back(city);
        note(w,city.name()+" 발견  ·  북쪽은 공방, 남쪽은 식당");
    }
    for(auto& city:cities)if(city.zone()==voyage.zone()&&!city.done()){
        float dist=flat(p-city.plaza()).len();
        for(auto& j:city.jobs){
            if(j.state!=1){
                if(!j.state&&offers[j.id].type==Defend&&castleReady){
                    int guardsLeft=0;for(auto& g:guards)if(g.hp>0)++guardsLeft;
                    if(guardsLeft<2)j.id=23;
                }
                continue;
            }
            auto& q=offers[j.id];float n=0;
            if(q.type==Defend&&castleReady){
                bool clear=true;for(auto& g:guards)if(g.hp>0){clear=false;break;}
                if(clear)j.progress=q.goal;
            }
            switch(q.type){
            case BeaconRun:
            case SkyRun:
                if((city.sky()||city.orbital())&&j.progress<q.goal&&!onShuttle()&&
                   (w.player.grounded||(live(driver)&&!w.state.yes("aircraft")))){
                    V d=p-city.checkpoint(j.progress);
                    if(fabsf(d.y)<3.f&&flat(d).sq()<5.5f*5.5f){
                        ++j.progress;
                        note(w,string(city.orbital()?"궤도 등대  ":"순환도로 점검  ")+std::to_string(j.progress)+"/4","click");
                    }
                }
                continue;
            case Walk:if(driver<0&&!swimming&&rowing<0&&w.player.grounded)j.distance+=std::min(.2f,flat(previous-p).len());n=j.distance;break;
            case Swim:if(swimming)j.distance+=dt;n=j.distance;break;
            case Dive:n=w.state.yes("submarine")?w.state.num("subDepth"):underwater?divingDepth(p):0;break;
            case Depth:n=-p.y;break;
            case Climb:n=p.y;break;
            case Glide:n=dist;break;
            case Survey:n=flat(p-city.plaza()-right*98).len()<6?1.f:0.f;break;
            default:continue;
            }
            j.progress=std::clamp(int(n),j.progress,q.goal);
        }
    }
}
std::pair<int,int> interlocutor(const World& w)const{
    std::pair<int,int> pair{-1,-1};
    if(driver>=0||grip>=0||rowing>=0||onShuttle())return pair;
    float best=5.25f*5.25f;
    for(int n=0;n<int(tale.cities.size());++n){
        auto& c=tale.cities[n];if(c.zone()!=voyage.zone())continue;
        for(int i=0;i<citizens;++i){
            auto* citizen=residentAt(c.resident(i),c.underground);
            if(citizen&&!citizen->available())continue;
            V home=citizen?citizen->feet:c.resident(i),delta=w.player.feet-home;
            float d=delta.sq();
            if(d<best&&(c.deck<0||c.sky()||c.orbital())){
                bool blocked=fabsf(delta.y)>2.7f;
                for(int j=1;!blocked&&j<7;++j)blocked=voxelSolid(home+up*1.5f+delta*(j/7.f));
                if(blocked)continue;
            }
            if(d<best){best=d;pair={n,i};}
        }
    }
    return pair;
}
void speakCity(World& w){
    auto& c=tale.cities[tale.town];
    auto& j=c.jobs[tale.local];auto& q=offers[j.id];
    if(tale.locked(tale.town,tale.local)||j.state==2){tale.play(FreePlay);return;}
    if(!j.state){
        if(!tale.reply){tale.reply=1;return;}
        j.state=1;tale.play(FreePlay);note(w,string(q.title)+" 수락   ·   K  의뢰 목록");return;
    }
    if(!jobReady(j)){tale.play(FreePlay);return;}
    if(!tale.reply){tale.reply=1;return;}
    if(q.type==Deliver){
        for(int i=0;i<q.goal;++i)consume(q.item);
        if(q.item==WaterPail)refund(Bucket);
    }
    if(tale.trackedTown==tale.town&&tale.trackedPerson==tale.local)tale.unpin();
    j.state=2;int received=std::min(300-tale.total(),q.reward);
    tale.shards[c.body]+=received;
    const int pay=std::min(Chronicle::coinLimit-tale.coins,q.coins());
    tale.coins+=pay;
    if(c.orbital())refund(Chip);
    else if(c.sky())refund(Feather,2);
    else if(c.underground)refund(Torch,2);
    else if(c.deck<0)refund(Oxygen);
    refund(q.reward>5?GoldBar:Apple,q.reward>5?1:2);
    note(w,c.name()+"  ·  "+q.title+" 완료   +"+std::to_string(received)+" 조각  ·  블록 코인 +"+std::to_string(pay));
    tale.play(tale.total()==300&&received?RestorePendant:!j.id?FirstShard:FreePlay);
}

// The transfer pad parks the whole orbital scene, including its linked ship.
// Only personal inventory and story flags travel. Never nest parked snapshots.
void shuttle(World& w,int body,bool freighter=false){
    // Defer transfers until the room has put this surface back in its slot.
    if(w.survivalHost){requestedPlanet=body;requestedFreighter=freighter;return;}
    int previous=voyage.zone();
    J dest=std::move(surfaces[body]);
    if(!dest.object()){
        if(body==0)return;
        dest=J{{"playKit",J{{"survival",true}}},{"parts",A{}},{"links",A{}},{"wires",A{}},{"toolLayout",2},
          {"voyage",J{{"planet",body%bodyCount},{"orbital",body>=bodyCount},{"rate",Voyage::cityRate},{"active",true},{"panel",14},{"at",body>=bodyCount?Voyage::airlock().json():V{1,6,1}.json()},{"look",A{-14,0,0}}}}};
    }
    if(tale.stars)standDown(w,false);
    if(tale.hunt.active)endHunt(w);
    J parked=save(true);
    parked["pausedFeet"]=w.player.feet.json();parked["pausedLook"]=A{w.pitch,w.yaw};
    parked["pausedTime"]=w.frame;parked["pausedVelocity"]=w.player.velocity.json();
    parked["pausedGround"]=w.player.grounded;
    for(auto k:{"bar","stock","focus","equipped","guide","tale","armor","hunger","first","paintChoice","fruit"})
        dest["playKit"][k]=parked.at("playKit").at(k);
    dest["health"]=health;
    dest["voyage"]["rate"]=Voyage::cityRate;
    auto extra=std::move(alternate);
    auto best=raidBest;
    surfaces[previous]=std::move(parked);
    std::array<J,8> cache;
    for(int i=0;i<8;++i)cache[i]=std::move(surfaces[i]);
    w.player.feet=vec(dest.at("pausedFeet"),{1,6,1});
    w.player.velocity=vec(dest.at("pausedVelocity"));w.player.grounded=dest.yes("pausedGround",true);
    w.pitch=dest.at("pausedLook")[0].f(body>=bodyCount?-4:-12);w.yaw=dest.at("pausedLook")[1].f();
    if(body>=bodyCount){
        w.player.feet=freighter?Voyage::freightPad():Voyage::airlock();
        dest["voyage"]["at"]=w.player.feet.json();
        w.player.velocity={};w.player.grounded=true;w.pitch=freighter?-7:-4;w.yaw=0;
    }
    w.frame=dest.integer("pausedTime");w.state=J::obj();
    auto next=std::make_unique<BlockYard>(w,dest);
    *this=std::move(*next);
    alternate=std::move(extra);
    for(int i=0;i<8;++i)surfaces[i]=std::move(cache[i]);
    mergeRaidBest(w,best);
    if(body){
        if(w.player.feet.y<terrainHeight(w.player.feet+up*3))w.player.feet.y=terrainHeight(w.player.feet+up*3);
        explore(w,w.player.feet);
    }
    protectArrival(w,body!=0);
    switchHeld=true;useFrames=0;w.message.clear();
    note(w,freighter?"우주 상선 입항  ·  앞쪽 카운터에서 E 거래":voyage.orbital?string(portName(voyage.planet))+" 우주 마을  ·  남쪽 도킹장에서 E로 귀환":body?string(planets[body].name)+" 지상  ·  파란 전송대에서 E로 귀환":"출발지 복귀");
    sync(w);
}
V transferPad(const World&)const{
    if(voyage.orbital)return Voyage::airlock();
    V p{1,6,1};p.y=terrainHeight({1,86,1});return p;
}
string townLine()const{
    if(tale.scene!=Conversation)return "";
    const auto& city=tale.cities[tale.town];auto& job=city.jobs[tale.local];
    auto& q=offers[job.id];
    if(tale.locked(tale.town,tale.local))return "먼저 "+tale.cities.front().name()+" 광장에서 장로 누리의 의뢰를 마쳐 주세요.";
    if(job.state==2)return "도와주셔서 고마워요. 길을 떠날 땐 식량을 챙기세요.";
    if(!job.state)return tale.reply?"제가 도울게요. 다 되면 이곳으로 돌아오겠습니다.":q.request;
    if(!jobReady(job))return "아직 준비가 덜 됐군요. 다 되면 다시 와 주세요.";
    if(!tale.reply)return "부탁하신 일을 마쳤어요. 이 정도면 될까요?";
    return !job.id?"하늘에서 떨어진 귀한 운석인데, 이걸 주겠네.":"덕분에 마을에 큰 도움이 됐어요. 이 조각들을 받아요.";
}
static constexpr const char* fragmentLines[]={
    "음… 이 조각은? 내 목걸이랑 어째 비슷한…?",
    "뭐야, 내 목걸이 조각 맞잖아? 그런데 이걸로는 턱없이 부족한데…",
    "하늘에서 떨어졌다고? 이 블록 목걸이가 하늘에서…?",
    "어쩌면 지금 이 상황이 이거랑 관련이 있을 수도 있겠어.",
    "다른 주민들도 만나 보자. 목걸이 조각이 더 있을지도 몰라.",
    "대충 계산해 보니… 조각이 300개는 필요하겠어."
};
string storyText()const{
    int beat=tale.age/200;
    switch(tale.scene){
    case Conversation:return townLine();
    case FirstShard:return fragmentLines[std::min(5,beat)];
    case RestorePendant:return beat==0?"드디어 300개… 여기, 마지막 조각까지.":beat==1?"잠깐, 목걸이가 빛나잖아!":"목걸이가 우주로 가려고 하고 있어. 뭔가 단서가 있겠네.";
    case DragonAppears:return beat==0?"웜홀이 벌어지고 있어. 저건… 손인가?":"뭐… 뭐야 이건? 일단 전투!!";
    case DragonBreaksFree:return "웜홀에서 빠져나왔어! 움직임이 훨씬 빨라졌는데?";
    case FinalLight:return beat==0?"이제 끝인가…?":beat==1?"목걸이가 따뜻해. 웜홀이 닫히고 있어.":"아들아, 네 선물이 아빠를 지켜 줬구나. 꼭 돌아갈게.";
    case Afterword:return "축하합니다! 엔딩에 도달했습니다.";
    default:return "";
    }
}
static constexpr int durations[]={0,0,1200,600,400,200,600,0};
bool scriptTick(World& w,const Input& in){
    auto has=[&](const string& key){return std::find(in.buttons.begin(),in.buttons.end(),key)!=in.buttons.end();};
    bool use=in.use||has("E");
    if(tale.scene){
        ++tale.age;
        if(tale.scene==Conversation){
            auto* citizen=residentAt(tale.cities[tale.town].resident(tale.local),tale.cities[tale.town].underground);
            if(citizen&&(!citizen->available()||(w.player.feet-citizen->feet).sq()>7*7))tale.play(FreePlay);
            else if(has("Close")||has("RMB")||has("K"))tale.play(FreePlay);
            else if(use||has("LMB"))speakCity(w);
        }else if(tale.scene==Afterword){
            if(use||has("LMB")||has("K")||tale.age>660)tale.play(FreePlay);
        }else{
            if(use||has("LMB"))tale.age=200*(tale.age/200+1);
            if(has("K")||has("Skip")||tale.age>=durations[tale.scene]){
                int scene=tale.scene;tale.play(FreePlay);
                if(scene==FinalLight){tale.ending=true;tale.play(Afterword);finishDragon(w);}
            }
        }
        sync(w);return true;
    }
    if(!in.eHeld&&!use)switchHeld=false;
    if(bagOpen||bigMap||quests.open||palette)return false;
    if(use&&!switchHeld&&driver<0&&grip<0){
        if(takeShuttle(w)){sync(w);return true;}
        if(onShuttle())return false;
        if(localPort(w)){shuttle(w,0);return true;}
        if(atStarGate(w)){shuttle(w,bodyCount);return true;}
        if(takeoverTarget(w))return false;
        if(openMarket(w)){switchHeld=true;sync(w);return true;}
        auto [n,i]=interlocutor(w);
        if(n>=0){tale.town=n;tale.local=i;tale.play(Conversation);sync(w);return true;}
    }
    if(dragon.phase&&w.state.yes("space"))return false;
    if(has("R")&&w.state.integer("dockState")==3&&requestDock(w,true))return true;
    if(has("F")&&requestDock(w))return true;
    if(w.state.integer("dockState")==2)return false;
    if(use&&!switchHeld&&w.state.yes("space")&&w.state.integer("route",-1)<0&&!mountAiming()){
        int id=w.state.integer("focusPlanet",-1);
        if(id>0&&id==w.state.integer("nearPlanet")&&w.state.num("altitude")<=arrivalHeight+100&&!voyage.planet){
            shuttle(w,id);return true;
        }
    }
    return false;
}
#include "block_waypoint.inl"
void taleState(World& w){
    auto& s=w.state;
    s["storyScene"]=voyage.active?tale.scene:0;s["shardCount"]=tale.total();
    s["townCount"]=int(tale.cities.size());s["planetIndex"]=voyage.planet;
    s["worldZone"]=voyage.zone();s["orbitalCity"]=voyage.orbital?string(portName(voyage.planet)):"";
    s["villageChance"]=Voyage::cityRate;s["blockCoins"]=tale.coins;s["bounty"]=tale.bounty;lawInfo(w,s);
    s["townAction"]="";s["line2"]="";s["lineNote"]="";s["lineName"]="";s["townPage"]=-1;
    s["trailActive"]=false;s["trailLabel"]="";s["trailRow"]=-1;
    s["talkAvailable"]=false;s["nearShop"]=false;s["canHijack"]=false;s["shardList"]="";s["townGoal"]="";
    s["skyCity"]="";s["skyRide"]=false;s["skyPort"]=0;s["skySeconds"]=0;s["skySeat"]=0;
    if(!voyage.active)return;
    s["line2"]=storyText();s["sceneAge"]=tale.age;
    if(tale.scene){
        s["lineName"]="해온";
        if(tale.scene==Conversation){
            auto& c=tale.cities[tale.town];auto& j=c.jobs[tale.local];auto& q=offers[j.id];
            bool locked=tale.locked(tale.town,tale.local);
            bool me=!locked&&((!j.state&&tale.reply)||(jobReady(j)&&!tale.reply));
            s["lineName"]=me?"해온":locals[tale.local];
            if(!locked&&j.state!=2)s["lineNote"]=demand(j)+"  ·  조각 +"+std::to_string(std::min(q.reward,300-tale.total()))+"  ·  블록 코인 +"+std::to_string(q.coins());
        }
        if(tale.scene==Afterword){
            s["lineName"]="해온 블럭";
            s["lineNote"]="이제 건축, 채집, 전투, 우주 탐사를 자유롭게 즐겨 주세요.";
        }
    }else if(atStarGate(w)){
        s["townAction"]="E   우주 마을 · 새별항으로 이동";s["talkAvailable"]=true;
    }else if(localPort(w)){
        s["townAction"]=voyage.orbital&&w.player.feet.x>80?"E   상선  ·  우주선 복귀":voyage.orbital?"E   도킹장  ·  출발지 복귀":"E   전송대  ·  우주선 복귀";s["talkAvailable"]=true;
    }else if(const auto* vehicle=takeoverTarget(w)){
        s["townAction"]=string("E   ")+citizenName(*vehicle)+" 강탈  ·  범죄";
        s["canHijack"]=true;s["talkAvailable"]=true;
    }else if(const auto* vendor=nearMarket(w)){
        s["townAction"]=string("E   ")+vendorName(vendor->style)+"  ·  거래";
        if(vendor->style==Foundry)s["townAction"]=string("E   ")+vendorName(vendor->style)+"  ·  거래 및 화물 포장";
        if(wantsShipment(*vendor))s["townAction"]=string("E   ")+vendorName(vendor->style)+"  ·  화물 판매";
        s["nearShop"]=true;s["talkAvailable"]=true;
    }else if(auto [n,i]=interlocutor(w);n>=0){
        s["townAction"]=string("E   ")+locals[i]+"  ·  대화";s["talkAvailable"]=true;
    }
    shuttleInfo(w,s);
    auto objective=[&](const CityLog& city,int i,string label){
        if(city.zone()==voyage.zone()){
            auto* local=residentAt(city.resident(i),city.underground);
            if(local&&local->respawn)
                return string(locals[i])+" 복귀까지 "+std::to_string((local->respawn+59)/60)+"초";
            if(local&&local->alert)return string(locals[i])+" · 전투 후 대화 가능";
            if(!onShuttle()&&voyage.skyAxis){
                if(!city.sky()&&voyage.overSkyDeck(w.player.feet))return city.name()+"  ·  지상행 헬기 이용";
                if(city.sky()&&w.player.feet.y<66&&(!city.jobs[i].state||jobReady(city.jobs[i])))
                    return city.name()+"  ·  공중행 헬기 이용";
            }
        }
        return label;
    };
    int running=0,possible=0,cleared=0;
    for(int n=0;n<int(tale.cities.size());++n){
        auto& c=tale.cities[n];if(c.done())++cleared;
        for(int i=0;i<citizens;++i){
            auto& j=c.jobs[i];
            if(j.state==1){
                ++running;
                if(c.zone()==voyage.zone()&&s.str("townGoal").empty())
                    s["townGoal"]=objective(c,i,string(locals[i])+"   "+(jobReady(j)?"보상 받기":demand(j)));
            }
            if(!j.state&&!tale.locked(n,i))++possible;
        }
    }
    s["jobsActive"]=running;s["jobsAvailable"]=possible;s["townCleared"]=cleared;
    if(s.str("townGoal").empty()&&driver<0&&!tale.cities.empty()&&tale.cities.front().jobs[0].state==0)
        s["townGoal"]=objective(tale.cities.front(),0,tale.cities.front().name()+" 광장  ·  장로 누리와 대화");
    if(!voyage.planet&&tale.cities.empty()&&!s.yes("jetFlight")&&voyage.playing())
        s["townGoal"]=w.player.feet.y<-20&&!swimming&&
            (w.player.feet-V{23,-34,-28}).sq()<49*49&&voyage.mineTowns.contains({25,-21})?
                "지하 도시   ·   X 23, Z -41에서 동쪽":"동쪽 마을  ·  우주 마을행 전송대 X 95, Z 29";
    if(voyage.orbital&&stock[TerraCase+voyage.planet]>0&&!tale.tracking())
        s["townGoal"]=string("화물 납품  ·  동쪽 상선 X 97, Z -3  ·  ")+vendorName(TerraTrader+voyage.planet);
    if(voyage.orbital&&s.str("townGoal").empty())s["townGoal"]=
        w.player.feet.x>=84?"상선  ·  X 97, Z 9에서 E로 복귀":"북쪽 정비창·식당  ·  동쪽 상선  ·  남쪽 도킹장";
    if(voyage.planet&&s.str("townGoal").empty())s["townGoal"]=string(planets[voyage.planet].name)+"   ·   파란 전송대에서 귀환";
    if(tale.tracking()){
        trailInfo(w,s);
        const auto& city=tale.cities[tale.trackedTown];
        if(jobReady(city.jobs[tale.trackedPerson])||!city.jobs[tale.trackedPerson].state)
            s["townGoal"]=objective(city,tale.trackedPerson,s.str("townGoal"));
    }
    if(tale.total()==300&&!tale.ending&&!s.yes("space")&&!tale.tracking())s["townGoal"]="빛나는 목걸이   ·   우주로 나가기";
    if(quests.open&&tale.page>=0&&tale.page<int(tale.cities.size())){
        auto& c=tale.cities[tale.page];
        s["townPage"]=tale.page;s["townTitle"]=c.name()+(c.orbital()?" 궤도":c.sky()?" 고도 78m":c.underground?" 지하 34m":"")+"   /   "+planets[c.body].name+"    ·    "+std::to_string(c.paid())+"/8 완료   ("+
            std::to_string(int(c.plaza().x))+", "+std::to_string(int(c.plaza().z))+")";
        for(int row=0;row<citizens;++row){
            int i=c.personAt(row);
            auto& j=c.jobs[i];int phase=j.state;
            bool locked=tale.locked(tale.page,i);
            string k=std::to_string(row);auto& q=offers[j.id];
            if(tale.trackedTown==tale.page&&tale.trackedPerson==i&&tale.tracking())s["trailRow"]=row;
            s["townWho"+k]=locals[i];s["townWhat"+k]=locked?"장로의 첫 의뢰를 완료하세요":string(q.title)+"    ·    "+demand(j);
            s["townStep"+k]=locked?"잠김":phase==2?"완료":jobReady(j)?"보상 받기":phase?"진행 중":"수락 가능";
            s["townPay"+k]=locked?"":"+"+std::to_string(q.reward);
        }
    }
    if(quests.open||bagOpen){
        string counts;
        for(int i=0;i<4;++i)counts+=string(i?"    ":"")+planets[i].name+" "+std::to_string(tale.shards[i]);
        s["shardList"]=counts;
    }
}
