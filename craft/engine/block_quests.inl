// Each line describes one milestone. Credits survive spending, dismantling
// and switching worlds. Only the active line is needed in the regular HUD.
struct Quest {
    int item,goal;
    const char *title,*hint,*line;
};
static constexpr int putBench=-1,boardShip=-2,reachOrbit=-3;
static constexpr Quest journal[]={
    {WoodCube,1,"첫 자원","나무를 쳐서 원목 1개 줍기","나무..? 그래 나무부터 캐보자."},
    {Plank,4,"판자 만들기","원목 1개를 판자 4개로 쪼개기","원목을 판자로 쪼개 보자."},
    {Workbench,1,"첫 작업대","수작업 네 칸에 판자 4개 놓기","판자를 한 장씩 놓으면 작업대가 되겠어."},
    {putBench,1,"작업 공간","작업대를 골라 땅에 놓기","평평한 땅에 놓으면 되겠어."},
    {WoodPick,1,"땅속으로","판자 3개와 막대기 2개로 곡괭이 만들기","작업대에서 곡괭이를 만들어 보자."},
    {RockCube,8,"불을 피울 준비","곡괭이로 돌 8개 모으기","돌을 모으면 화로를 만들 수 있겠어."},
    {Furnace,1,"화로 만들기","작업대에서 가운데만 비우고 돌 놓기","가운데는 불이 들어갈 자리야."},
    {IronBar,1,"첫 제련","화로에 철 원석과 석탄 넣기","드디어 금속을 다룰 수 있겠어."},
    {Industry,1,"첨단 작업대","구리 4개와 철 주괴 4개, 금 주괴 2개 조합","이제 우주선 부품을 만들 차례야."},
    {Refinery,1,"석유 정제기","첨단 작업대에서 정제기 만들기","지하에 쓸 만한 석유가 있을 거야."},
    {Plastic,1,"새로운 재료","양동이로 원유를 퍼서 정제하기","연료에 플라스틱까지 얻을 수 있어."},
    {Carbon,8,"탄소 섬유","석탄과 플라스틱, 타르로 8개 모으기","가볍고 튼튼해야 하늘을 날 수 있지."},
    {Fusion,1,"핵융합 발전기","우라늄 주괴와 금 주괴, 회로로 제작","이 정도 출력이면 충분하겠어."},
    {VectorJet,1,"자세 제어기","탄소 섬유와 철, 우라늄 주괴로 제작","이번엔 무사히 돌아갈 수 있을까?"},
    {Jet,1,"추진 장치","첨단 작업대에서 제트 모터 만들기","제트 모터를 기체 뒤에 달자."},
    {boardShip,1,"탑승 준비","조종대와 전원을 연결한 우주선 탑승","배터리와 발전기, 우라늄통도 확인하자."},
    {reachOrbit,1,"블록 테라를 넘어","초속 45 m 이상으로 고도 3,600 m 돌파","이륙 준비 완료. 집으로 가자."}
};
static constexpr int questCount=sizeof(journal)/sizeof(Quest);
struct QuestLog {
    int progress[questCount]{},current=0,spoken=-1,age=0;
    bool open=false,folded=false;
    void credit(int item,int amount=1){
        if(item>=WoodPick&&item<=GemPick)item=WoodPick;
        if(item==Plank&&amount>=4)progress[0]=1;
        for(int i=current;i<questCount;++i){
            auto& q=journal[i];
            if(item==q.item)progress[i]=std::max(progress[i],std::min(amount,q.goal));
        }
        while(current<questCount&&progress[current]>=journal[current].goal)++current;
    }
    void speak(){
        if(age<209)++age;
        if(spoken<0||(age>=209&&spoken<current)){spoken=current;age=0;}
    }
    string speech()const{
        if(spoken<0||age>=182)return "";
        return spoken<questCount?journal[spoken].line:"블록 테라가 저렇게 작아 보이다니…";
    }
    J save()const{
        J counts=A{};
        for(int n:progress)counts.push(n);
        return J{{"progress",counts},{"open",open},{"folded",folded},{"spoken",spoken},{"age",age}};
    }
    void load(const J& data){
        if(!data.object())return;
        for(int i=0;i<questCount;++i)
            progress[i]=std::clamp(int(data.at("progress")[i].real()),0,journal[i].goal);
        while(current<questCount&&progress[current]==journal[current].goal)++current;
        folded=data.yes("folded");open=data.yes("open");
        spoken=std::clamp(data.integer("spoken",-1),-1,current);
        age=std::clamp(data.integer("age"),0,209);
    }
} quests;
void questState(J& s){
    s["hasGuide"]=voyage.hasGuide();
    s["questOpen"]=quests.open;
    if(!voyage.hasGuide())return;
    if(s.yes("jetFlight")&&s.integer("gearMode")==SpaceGear)quests.credit(boardShip);
    if(s.yes("space"))quests.credit(reachOrbit);
    int i=quests.current;
    s["questIndex"]=i;s["questCount"]=questCount;s["questFolded"]=quests.folded;
    s["questTitle"]=i<questCount?journal[i].title:"모든 퀘스트 완료";
    s["questHint"]=i<questCount?journal[i].hint:"블록 테라 궤도 진입 성공";
    s["questNow"]=i<questCount?quests.progress[i]:0;
    s["questGoal"]=i<questCount?journal[i].goal:0;
    s["speech"]=voyage.playing()?quests.speech():"";
    s["speechAge"]=quests.age;
}
