// One gear per control seat. A circuit is evaluated only from parts in the
// same mechanical group. Only powered terminals from that group are counted.
enum Gear { Neutral, RoadGear, WaterGear, DiveGear, RotorGear, AirGear, SpaceGear, RailGear, GearCount };
static constexpr const char* gearNames[]={"중립","주행","항해","잠수","회전익","비행","우주","철도"};
static bool tyre(int k){return k==DriveTyre||k==SteerTyre||k==TrackUnit;}
static bool railDrive(int k){return k==RailTruck||k==Locomotive;}
static bool spaceCore(int k){return k==Starframe||k==VectorJet;}
static bool oldBody(int k){
    return k==Wheels||k==Skids||k==Boat||k==Starframe||k==Submarine||k==Locomotive||k==Rowboat||
           (k>=IronWheels&&k<=GemSkids);
}
struct GearInventory {
    int bladeMounts=0, steering=0, driven=0, tracks=0, fins=0, tanks=0, tails=0, foils=0, planes=0;
    int core=-1,plane=-1,legacyHull=-1,legacySub=-1,floats=0,screws=0;
    bool oldRotor=false,legacyTrain=false,legacyCar=false,sail=false,oar=false,inOrbit=false;
    float minTrack=1e6f,maxTrack=-1e6f,minWing=1e6f,maxWing=-1e6f;
    void trackMount(const Part& p,const Part& seat){
        float x=dot(p.p-seat.p,seat.q()*right);
        minTrack=std::min(x,minTrack);maxTrack=std::max(x,maxTrack);
    }
    void count(const Part& p,int j,const Part& seat,bool wired){
        int k=p.type;
        // Passive elements never need their own cable.
        if(k==SteerTyre)steering++;
        if(k==Fin)fins++;
        if(k==TailFan)tails++;
        if(k==FloatPod)floats++;
        if(k==Mast)sail=true;
        if(k==Oar)oar=true;
        if(k==Elevon)planes++;
        if(k==Skids)oldRotor=true;
        if(k==Airfoil){
            float x=dot(p.p-seat.p,seat.q()*right);
            minWing=std::min(x,minWing);maxWing=std::max(x,maxWing);
            if(plane<0)plane=j;
            ++foils;
        }
        if(spaceCore(k)&&p.orbit)inOrbit=true;
        // Legacy hulls are passive. Their wired jet and reactor supply thrust.
        if(k==Starframe&&core<0)core=j;
        if(!wired)return;
        if(k==TrackUnit)++tracks;
        if(k==DriveTyre)driven++;
        if(k==Wheels)legacyCar=true;
        if(k==Locomotive)legacyTrain=true;
        if(k==ScrewPod)screws++;
        if(k==TrimTank)tanks++;
        if(k==Boat)legacyHull=j;
        if(k==Submarine)legacySub=j;
        if(spaceCore(k)&&core<0)core=j;
    }
};
void selectCircuit(Circuit& c,int seat)const{
    auto& a=c.gearParts;
    const bool power=c.cell>=0;
    auto enable=[&](int gear,bool ready){if(ready)c.gears|=1<<gear;};
    enable(RoadGear,power&&c.motor>=0&&(a.legacyCar||(a.driven&&a.steering)||(a.tracks&&a.minTrack<0&&a.maxTrack>0)));
    const bool marine=a.floats&&a.fins&&a.screws&&power;
    c.manual=a.floats&&(a.oar||(a.sail&&a.fins))&&!marine&&a.legacyHull<0;
    enable(WaterGear,marine||c.manual||(power&&a.legacyHull>=0));
    enable(DiveGear,(marine&&a.tanks)||(power&&a.legacySub>=0));
    enable(RotorGear,power&&c.blade>=0&&(a.oldRotor||a.tails||a.bladeMounts>=2));
    enable(AirGear,power&&a.minWing<0&&a.maxWing>0&&a.planes&&a.fins&&!c.jets.empty());
    enable(SpaceGear,power&&a.core>=0&&c.isotope>0&&!c.jets.empty());
    enable(RailGear,power&&c.train>=0&&(a.legacyTrain||c.motor>=0));
    int g=parts[seat].gear;
    if(g<0){
        g=Neutral;
        for(int i=RoadGear;i<GearCount;++i)if(c.gears&(1<<i)){g=i;break;}
    }
    if(a.inOrbit&&(c.gears&(1<<SpaceGear))){c.gears=1<<SpaceGear;g=SpaceGear;}
    c.gear=(c.gears&(1<<g))?g:Neutral;
    // Project the inventory to one active drivetrain before power and physics.
    if(c.gear!=RoadGear){c.axles.clear();c.car=-1;}
    if(c.gear!=RailGear)c.train=-1;
    if(c.gear!=WaterGear&&c.gear!=DiveGear){c.hull=-1;c.hulls.clear();}
    if(c.gear!=RotorGear){
        c.blades.clear();c.rotors.clear();c.shaftCounts.clear();c.blade=c.rotor=-1;
    }
    if(c.gear==AirGear)c.wing=a.plane;
    else if(c.gear==SpaceGear)c.wing=a.core;
    else {c.wing=-1;c.jets.clear();}
    if(c.gear!=WaterGear&&c.gear!=RoadGear&&c.gear!=DiveGear){c.motors.clear();c.motor=-1;}
    if(c.gear!=WaterGear)c.manual=false;
}
void shiftGear(World& w,int next){
    if(!live(driver)||passenger()||next<0||next>=GearCount)return;
    auto g=groups(),net=groups(true);
    auto c=bus(driver,g,net);
    if(!(c.gears&(1<<next))){note(w,"사용할 수 없는 모드입니다","deny");return;}
    auto& seat=parts[driver];
    seat.gear=next;
    seat.hoverHeight=-1;
    useFrames=0;
    handVelocity=handWheel=0;
    if(next==Neutral||c.manual)seat.on=false;
    if(next==WaterGear&&c.gearParts.floats&&!c.gearParts.screws)seat.on=false;
    for(int j=0;j<size();++j)if(live(j)&&g.same(driver,j)){
        auto& p=parts[j];
        p.steering=p.pressure=p.drift=0;
        if(p.type==Propeller||p.type==Jet)p.rpm=p.spinRate=0;
        if(p.type==Control&&j!=driver)p.on=false;
    }
    w.yaw=seat.yaw;
    w.pitch=firstPerson?-12.f:-15.f;
    note(w,string("기어  ·  ")+gearNames[next]);
}
