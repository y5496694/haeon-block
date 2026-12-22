// Wildlife is planet state. One school simulation serves all nearby crews.
// Positions use the centre of the body, including for melee and moving props.
enum Species { Sunfish,RayFish,Jelly,Shark,Angler,Hare,Stag,Fox,Boar,Swallow,Gull,GoldenEagle,LunaMoth,DriftBloom,CaveBear,RedRaptor,CinderHound,MoonSeer,SpeciesCount };
struct SpeciesInfo {
    const char* name;
    V extent;
    float health,speed,reach,damage;
};
static constexpr SpeciesInfo fauna[SpeciesCount]={
    {"노을돔",{.37f,.5f,.78f},18,1.8f,0,0},
    {"청빛 가오리",{1.38f,.34f,1.09f},44,2.25f,0,0},
    {"달빛 해파리",{.52f,.73f,.52f},20,.54f,0,0},
    {"줄무늬 상어",{.84f,.82f,1.96f},92,3.15f,2.72f,24},
    {"심해 아귀",{.91f,.96f,1.31f},67,2.6f,2.34f,18},
    {"솜꼬리토끼",{.33f,.45f,.53f},18,2.3f,0,0},
    {"꽃사슴",{.57f,1.12f,1.13f},55,2.9f,0,0},
    {"불꽃여우",{.42f,.58f,.79f},35,3.1f,0,0},
    {"송곳멧돼지",{.65f,.76f,1.04f},86,2.45f,2.25f,22},
    {"청비제비",{.52f,.31f,.56f},15,5.6f,0,0},
    {"흰갈매기",{.82f,.38f,.82f},24,4.9f,0,0},
    {"황금수리",{1.17f,.57f,1.14f},56,6.8f,0,0},
    {"달빛나방",{.51f,.44f,.38f},12,1.85f,0,0},
    {"구름꽃",{.73f,.78f,.73f},12,.94f,0,0},
    {"동굴곰",{1.02f,1.13f,1.58f},165,3.18f,2.95f,32},
    {"붉은볏 랩터",{.73f,1.24f,1.77f},108,4.33f,2.46f,24},
    {"잿불늑대",{.67f,.86f,1.18f},81,4.94f,2.6f,19},
    {"달불술사",{.74f,1.37f,.65f},65,2.81f,19.5f,16}
};
struct Animal {
    int species=0;
    V home,p,v;
    float hp=0,yaw=0,phase=0;
    int windup=0,burst=0,cool=0,hurt=0,returnIn=0,impact=0;
    V rush;
    int fed=0,anger=0;
    string friendId;
    bool marine()const{return species<=Angler;}
    bool airborne()const{return species>=Swallow&&species<=DriftBloom;}
    bool cavern()const{return species==CaveBear||species==RedRaptor;}
    V orb;
    bool nocturnal()const{return species==CinderHound||species==MoonSeer;}
    bool bird()const{return species>=Swallow&&species<=GoldenEagle;}
    bool hunting=false;
    const SpeciesInfo& info()const{return fauna[species];}
    Q facing()const{return Q::axis(up,yaw*rad);}
    float trace(V eye,V dir,float limit)const{
        Q inv=facing().inverse();
        V from=inv*(eye-p),axis=inv*dir;
        float t=rayBox(from,axis,info().extent,limit);
        if(cavern()){
            bool bear=species==CaveBear;
            float coil=windup?smooth(1.f-windup/(bear?42.f:27.f)):0.f;
            float y=bear?.49f+.78f*coil-(fed?.26f:0):1.13f-.33f*coil;
            t=rayBox(from-V{0,y,bear?-1.27f:-1.61f},axis,
                     bear?V{.637f,.57f,.73f}:V{.45f,.35f,.76f},t);
        }
        return t;
    }
};
vector<Animal> wildlife;
bool needWildlife=true;
