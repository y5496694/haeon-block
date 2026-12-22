// Style belongs to the placed piece so a shared room, a reloaded save and
// a moving assembly all show the same choice to every observer.
static int furnishingModes(int kind){
    switch(kind){
        case HallClock:case TableLamp:return 2;
        case Aquarium:return 3;
        case StreetLight:return 4;
        case WayFlag:return 6;
        case Orrery:return bodyCount;
        default:return 0;
    }
}
static constexpr const char* flagNames[]={"기지","광산","항구","역","위험","지도 숨김"};
static constexpr int flagTints[]={0x44f0bb,0xffbf41,0x5dc9ff,0xc899ff,0xff535c};
static constexpr const char* tankThemes[]={"산호초","심해","해초 숲"};
static constexpr const char* lampModes[]={"야간 자동","따뜻한 빛","푸른빛","꺼짐"};
bool lampLit(const Part& b)const{
    if(b.type==StreetLight)return b.motif==0?(voyage.active?night():day<.5f):b.motif!=3;
    return b.type==TableLamp&&b.motif==0;
}
int clockTicks(const World& w)const{
    // The practice yard has no sunrise cycle. Its clock runs while playing.
    return voyage.active?solarClock:(6000+w.frame%64800)%64800;
}
static string clockDigits(int minutes){
    auto two=[](int n){return (n<10?"0":"")+std::to_string(n);};
    return two(minutes/60)+":"+two(minutes%60);
}
string decorLabel(const World& w,const Part& b)const{
    switch(b.type){
        case HallClock:{
            int elapsed=clockTicks(w)/45,minute=(elapsed+240)%1440;
            if(!voyage.active)return b.motif?"경과 "+clockDigits((w.frame/45)%1440):"시험장 시각 "+clockDigits(minute);
            if(!b.motif)return "현재 시각 "+clockDigits(minute);
            return string(night()?"아침까지 ":"밤까지 ")+clockDigits((night()?1440:960)-elapsed);
        }
        case WayFlag:return string("깃발 · ")+flagNames[b.motif];
        case Aquarium:return string("수조 · ")+tankThemes[b.motif];
        case StreetLight:return string("가로등 · ")+lampModes[b.motif];
        case TableLamp:return lampLit(b)?"등불 켜짐":"등불 꺼짐";
        case Orrery:return planets[b.motif].name;
        default:return {};
    }
}
string decorAction(const Part& b)const{
    switch(b.type){
        case HallClock:return b.motif?"시각 보기":voyage.active?"남은 시간":"경과 시간";
        case WayFlag:return "표식 변경";
        case Aquarium:return "환경 변경";
        case StreetLight:return "조명 변경";
        case TableLamp:return lampLit(b)?"끄기":"켜기";
        case Orrery:return "다음 행성";
        default:return {};
    }
}
bool furnishingTarget()const{
    return driver<0&&grip<0&&!wiring&&source<0&&!palette&&!dismantle&&!live(rowing)&&
           live(aim)&&!carrying(aim)&&furnishingModes(parts[aim].type)>0;
}
void decorInfo(World& w)const{
    auto& s=w.state;
    bool active=furnishingTarget()&&!s.yes("talkAvailable")&&!s.yes("canRaid");
    s["decorAction"]=active?decorAction(parts[aim]):"";
    s["decorMode"]=active?parts[aim].motif:-1;
    s["decorLight"]=active&&lampLit(parts[aim]);
    if(active)s["worldAction"]=decorLabel(w,parts[aim])+"  ·  E "+decorAction(parts[aim]);
}
void changeDecor(World& w){
    auto& b=parts[aim];
    b.motif=(b.motif+1)%furnishingModes(b.type);
    auto msg=decorLabel(w,b);
    if(b.type==Orrery)msg+="  ·  "+string(planets[b.motif].terrain);
    if(b.type==WayFlag&&b.motif<5)msg+="  ·  M 지도 표시";
    note(w,msg);
    switchHeld=true;
}
