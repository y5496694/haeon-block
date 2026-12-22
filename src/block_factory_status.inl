// Inspect just the selected machine. Keep diagnostic probes read-only: a
// tooltip must never reserve an inlet, rotate a merger or advance a cycle.
enum class RouteState {Clear,Busy,Unwired,LowPower,Direction,Height,Fluid,Solid,NeedsBelt,Missing,Unstable,InputOnly};
struct LaneView {
    RouteState status=RouteState::Missing;
    int target=-1;
};
LaneView inspectOutlet(const Part& b,int lane,int cargo)const{
    V d=laneDirection(b,lane),small=outletPoint(b,lane,0),large=small+d*.5f;
    LaneView fallback;
    for(int i=0;i<size();++i){
        const auto& t=parts[i];
        if(!live(i)||(&t==&b)||carrying(i)||!linePart(t.type)||t.type==Crude)continue;
        V end=t.type==Refinery?large:small;
        V gap=end-t.p-up*inletHeight(t.type);
        if(flat(gap).sq()>.085f||fabsf(gap.y)>2.12f)continue;
        if(gap.sq()>=.085f||location(end)!=location(t.p)){
            if(fallback.target<0)fallback={RouteState::Height,i};
            continue;
        }
        if(!inputFace(t,d))return {RouteState::Direction,i};
        if(extractor(t.type))return {RouteState::InputOnly,i};
        if(!carriesMaterial(t.type,cargo))return {cargo==Crude?RouteState::Fluid:RouteState::Solid,i};
        if(t.type!=Chest&&t.type!=Reservoir&&!belt(t.type)&&!belt(b.type))return {RouteState::NeedsBelt,i};
        if(t.tumble||t.v.sq()>.04f)return {RouteState::Unstable,i};
        if(t.type!=Chest&&!t.on)return {t.gridSource?RouteState::LowPower:RouteState::Unwired,i};
        if(t.type==Chest){
            const auto& box=contents(t.id);
            if(box.contains(cargo)&&box.at(cargo)>=100000000)return {RouteState::Busy,i};
        }else if(t.type==Reservoir){
            if(b.type==Reservoir)return {RouteState::NeedsBelt,i};
            if(t.crudeUnits>=32)return {RouteState::Busy,i};
        }else if(t.cargo>=0)return {RouteState::Busy,i};
        return {RouteState::Clear,i};
    }
    return fallback;
}
static string outletReason(RouteState r){
    switch(r){
        case RouteState::Clear:return "연결됨";
        case RouteState::Busy:return "다음 칸이 비기를 기다리는 중";
        case RouteState::Unwired:return "다음 설비에 전원을 연결하세요";
        case RouteState::LowPower:return "다음 설비의 전력 부족";
        case RouteState::Direction:return "다음 설비의 입구 방향 확인";
        case RouteState::Height:return "경사 벨트의 높이와 위치 확인";
        case RouteState::Fluid:return "원유 전용 벨트가 필요합니다";
        case RouteState::Solid:return "고체용 벨트가 필요합니다";
        case RouteState::NeedsBelt:return "설비 사이에 벨트를 놓으세요";
        case RouteState::InputOnly:return "채굴·시추 설비는 투입할 수 없습니다";
        case RouteState::Unstable:return "다음 설비를 고정하세요";
        default:return "출구에 벨트나 상자를 놓으세요";
    }
}
void inspectLine(J& s,const Part& b,bool preview)const{
    int type=b.type;
    bool refine=type==Refinery,split=type==Splitter;
    int n=refine||split?3:1;
    int cargo=b.cargo;
    if(type==OilRig||type==Reservoir||liquidBelt(type))cargo=Crude;
    else if(type==Miner&&cargo<0&&b.vein.sq())cargo=oreDrop(feedstock(b,Voyage::gridAt(b.vein)));
    int output=cargo;
    if(type==Furnace&&cargo>=0)output=refined(cargo);
    if(output<0&&belt(type)&&!junction(type))output=IronOre;
    LaneView paths[3];
    int free=0,connected=0,firstIssue=-1;
    for(int j=0;j<n;j++){
        auto path=paths[j]=inspectOutlet(b,j,refine?streams[j]:output);
        bool ok=path.status==RouteState::Clear,occupied=path.status==RouteState::Busy;
        free+=int(ok);connected+=int(ok||occupied);
        s["linePort"+std::to_string(j)]=ok?2:occupied?1:0;
        if(!ok&&(firstIssue<0||(!occupied&&paths[firstIssue].status==RouteState::Busy))&&
           (!refine||preview||b.products[j]>0))firstIssue=j;
    }
    string title=itemLabel(type),detail,help;
    float progress=sat(float(b.process)/cycleFrames(type));
    bool complete=b.process>=cycleFrames(type);
    bool blocked=firstIssue>=0&&!free;
    int level=0; // 0 mint, 1 amber, 2 red
    if(preview){
        detail="배치 미리보기";
        if(refine)help="앞 기름   ·   왼쪽 플라스틱   ·   오른쪽 타르";
        else if(connected)help="배출 연결 "+std::to_string(connected)+" / "+std::to_string(n);
        else if(firstIssue>=0&&paths[firstIssue].target>=0){help=outletReason(paths[firstIssue].status);level=1;}
        else help="화살표 방향으로 배출";
    }else{
        if(cargo>=0&&type!=Reservoir)title+="  ·  "+itemLabel(cargo);
        if(type==Reservoir)title+="  "+std::to_string(b.crudeUnits)+" / 32";
        if(refine)title+="  ·  기름 "+std::to_string(b.products[0])+"   플라스틱 "+std::to_string(b.products[1])+"   타르 "+std::to_string(b.products[2]);
        if(b.tumble||b.v.sq()>.04f){detail="이동 중";help="평평한 곳에 고정하세요";level=1;}
        else if(extractor(type)&&!b.vein.sq()&&b.cargo<0){
            detail="자원 없음";level=2;
            help=type==OilRig?"석유층에 시추기를 붙이세요":"광맥에 채굴기를 붙이세요";
        }else if(!b.on){
            detail=b.gridSource?"전력 부족":"전원 미연결";level=2;
            help=b.gridSource?"발전량과 배터리 잔량 확인":belt(type)?"이어진 벨트 한 곳에 전선을 연결하세요":"발전기나 배터리에 전선을 연결하세요";
        }else if(refine&&firstIssue>=0&&b.products[firstIssue]>0){
            detail=string(firstIssue==0?"앞":firstIssue==1?"왼쪽":"오른쪽")+" · "+itemLabel(streams[firstIssue]);
            help=outletReason(paths[firstIssue].status);level=1;
        }else if(complete&&blocked){
            detail="출구 대기";help=outletReason(paths[firstIssue].status);
            level=paths[firstIssue].status==RouteState::Busy?1:2;
        }else{
            if(!extractor(type)&&b.cargo<0&&!(type==Reservoir&&b.crudeUnits))detail="입력 대기";
            else detail=string(belt(type)?"운송":type==Furnace?"제련":refine?"정제":type==Miner?"채굴":type==OilRig?"시추":"배출")
                       +" "+std::to_string(int(progress*100))+"%";
            if(refine)help="앞 기름   ·   왼쪽 플라스틱   ·   오른쪽 타르";
            else if(split)help="분배 경로 "+std::to_string(connected)+" / 3";
            else if(firstIssue>=0&&paths[0].status!=RouteState::Busy){help=outletReason(paths[0].status);level=1;}
            else if(paths[0].target>=0)help="배출 → "+itemLabel(parts[paths[0].target].type);
        }
    }
    s["linePanel"]=true;s["linePreview"]=preview;s["lineLanes"]=n;
    s["lineTitle"]=title;s["lineDetail"]=detail;s["lineHelp"]=help;
    s["lineProgress"]=progress;s["lineLevel"]=level;s["lineReady"]=free;
}
