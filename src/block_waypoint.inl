// Persist the resident, never the row number. Accepted requests move to the
// top of the journal and a completed survey leads back to the same resident.
struct Trail {V at;string title;};
Trail destination()const{
    auto& c=tale.cities[tale.trackedTown];int i=tale.trackedPerson;
    auto& job=c.jobs[i];
    if(c.sky()&&voyage.skyAxis&&c.zone()==voyage.zone()&&!onShuttle()&&voyage.pos.y<66)
        return {voyage.skyPort(false),"공중행 헬기장"};
    if(!c.sky()&&c.zone()==voyage.zone()&&!onShuttle()&&voyage.overSkyDeck(voyage.pos))
        return {voyage.skyPort(true),"지상행 헬기장"};
    if(job.state==1&&!jobReady(job)){
        auto type=offers[job.id].type;
        if(type==BeaconRun)return {c.checkpoint(job.progress),"궤도 등대"};
        if(type==PortStamp)return {Voyage::airlock(),"다른 행성으로 출항"};
        if(type==FreightSale)return {Voyage::freightDesk(),"우주 상선"};
        if(type==SkyRun)return {c.checkpoint(job.progress),"순환도로 점검"};
        if(type==SkyFerry)return {voyage.skyPort(true),"지상행 헬기장"};
        if(type==Survey)return {c.plaza()+right*98,"동쪽 관측점"};
        if(type==Defend)return {castle,"성채"};
        if(type==Build)return {c.plaza(),"건설 구역"};
    }
    auto* local=residentAt(c.resident(i),c.underground);
    if(local&&local->respawn)return {local->home,string(locals[i])+" 복귀 "+std::to_string((local->respawn+59)/60)+"초"};
    return {local?local->feet:c.resident(i),locals[i]};
}
void trailInfo(const World& w,J& s)const{
    const auto& city=tale.cities[tale.trackedTown];
    const auto& job=city.jobs[tale.trackedPerson];
    string who=locals[tale.trackedPerson];
    if(city.zone()!=voyage.zone()||s.yes("space")){
        if(job.state==1&&!jobReady(job)&&offers[job.id].type==PortStamp){
            s["townGoal"]="다른 행성에 항로 지정  ·  도착 후 F로 도시 입항";return;
        }
        s["townGoal"]=string(planets[city.body].name)+"   ·   "+city.name()+"   "+who;
        return;
    }
    auto trail=destination();
    s["trailActive"]=true;
    s["trailLabel"]=trail.title+"   "+std::to_string(int(roundf((trail.at-w.player.feet).len())))+" m";
    s["townGoal"]=who+"   "+(jobReady(job)?"보상 받기":!job.state?"의뢰 받기":demand(job));
}
V trailPin(const World& w,float aspect)const{
    if(!w.state.yes("trailActive")||!tale.tracking()||inScene()||tale.scene||quests.open||
       bagOpen||bigMap||palette||w.paused||zoom>.2f||w.state.yes("space"))return {};
    V goal=destination().at;
    if((goal-w.player.feet).sq()<18.f)return {};
    auto cam=w.camera();
    V d=goal+up*4.52f-cam.eye;
    float depth=dot(d,cam.forward),dx=dot(d,cam.horizontal);
    float edge=std::clamp(.113f/std::max(.3f,aspect),.085f,.28f);
    if(depth>.01f){
        float f=.5f/(tanf(cam.fov*rad*.5f)*depth);
        float x=.5f+dx*f/aspect,y=.5f-dot(d,cam.vertical)*f;
        if(x>=edge&&x<=1-edge){
            if(x<.27f&&y<.44f)y=.45f;
            return {x,std::clamp(y,.14f,.74f),1};
        }
    }
    return {dx<0?edge:1-edge,.48f,dx<0?-2.f:2.f};
}
static int journalHit(float x,float y){
    if(fabsf(x)>459||y<194||y>=658)return -1;
    int row=int((y-194)/58);
    return y-194-row*58<53?row:-1;
}
