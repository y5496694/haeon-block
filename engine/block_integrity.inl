// A vehicle is a mechanical assembly, independent of ignition, driver or wiring.
// Components retain their mass, colliders and cables at 1% until hammer repair.
static bool vehicleAnchor(int k){
    return k==Control||oldBody(k)||tyre(k)||k==RailTruck||k==FloatPod||
           k==VectorJet||k==Airfoil||k==Rotor||k==ScrewPod;
}
bool vehicleMember(int id)const{
    if(!live(id))return false;
    auto g=groups();
    for(int i=0;i<size();++i)
        if(live(i)&&vehicleAnchor(parts[i].type)&&g.same(id,i))return true;
    return false;
}
void checkRemoval(int id)const{
    if(!vehicleMember(id))return;
    for(auto& e:bonds)require(e.a!=id&&e.b!=id,"탈것 부품은 드라이버로 먼저 분리하세요");
}
bool faultsChanged=false;
void wearVehicle(World& w,Part& p,float wear){
    if(p.failed||wear<=0)return;
    p.hp=std::max(.01f,p.hp-wear);
    if(p.hp>.010001f)return;
    p.fail();
    faultsChanged=true;
    note(w,string(p.spec().label)+" 고장 · 망치로 수리하세요","crack");
}
