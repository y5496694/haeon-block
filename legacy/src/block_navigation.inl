// Planetary coordinates are metres in a common inertial frame. The ship's
// joints stay in the local physics frame so stud spacing never loses precision.
static constexpr float cloudBase=1200,cloudThick=1670,cloudTop=2380,escapeHeight=3600,escapeSpeed=45;
static constexpr float cruiseLimit=136,transferSpeed=7600,arrivalHeight=11500;
static constexpr int bodyCount=4,chargeTicks=600;
static constexpr float warpAcceleration=1460,approachSpeed=350,brakeRate=.21f;

// Continuous estimate for the discrete thrust, speed cap and approach curve.
// A short hop can start braking before the engine reaches transferSpeed.
static int transferSeconds(float distance,float boost){
    if(distance<=0)return 0;
    const double v=std::clamp(boost,cruiseLimit,transferSpeed);
    const double a=warpAcceleration, k=brakeRate, b=approachSpeed;
    const double peak=std::clamp(sqrt(v*v+2*a*(distance+b/k)+(a/k)*(a/k))-a/k,v,double(transferSpeed));
    const double burn=(peak-v)/a;
    const double remaining=std::max(0.,distance-burn*(peak+v)*.5);
    const double braking=std::min(remaining,std::max(0.,(peak-b)/k));
    const double seconds=burn+(remaining-braking)/peak+log1p(k*braking/b)/k;
    return int(std::clamp(ceil(seconds),1.,86400.));
}
struct Planet {const char* name;const char* terrain;V center;float radius;};
static constexpr Planet planets[bodyCount]={
    {"블록 테라","지구 · 바다와 대륙",{0,-14000,0},14000},
    {"아우룸","고리를 두른 가스 행성",{48500,92500,-129000},14600},
    {"비올라","보랏빛 암석 행성",{-94300,224000,-169000},16100},
    {"니발리스","빙하 행성",{25000,476000,-209000},23500}
};
// The four terminals stay fixed in inertial space. Fly along the
// planet's outer shell until the port comes over the horizon.
static constexpr float dockRange=360,mooring=258;
static const char* portName(int i){
    static const char* names[]={"새별항","금환시","자운항","은설시"};
    return names[i];
}
static V orbitalPoint(int i){
    if(!i)return {0,4870,-1060};
    return planets[i].center+(-planets[i].center).unit()*(planets[i].radius+10400);
}
struct Navigation {
    bool operator==(const Navigation&)const = default;
    double x=0,y=escapeHeight,z=0;
    int course=-1,charge=0,approach=-1;
    float boost=0,departure=0;
    V relative(int id)const{
        auto p=planets[id].center;
        return {float(p.x-x),float(p.y-y),float(p.z-z)};
    }
    float altitude(int id)const{return relative(id).len()-planets[id].radius;}
    int nearest()const{
        int k=0;
        for(int i=1;i<bodyCount;++i)if(altitude(i)<altitude(k))k=i;
        return k;
    }
    void advance(V direction,double metres){
        x+=direction.x*metres;y+=direction.y*metres;z+=direction.z*metres;
    }
    V portDelta(int i)const{
        auto p=orbitalPoint(i);
        return {float(p.x-x),float(p.y-y),float(p.z-z)};
    }
    V rendezvous(V& velocity){
        int id=approach;
        V center=planets[id].center,delta=portDelta(id);
        V radial=-relative(id),dest=orbitalPoint(id)-center;
        float radius=radial.len(),target=dest.len();
        V a=radial.unit(),b=dest.unit();
        float cosine=std::clamp(dot(a,b),-1.f,1.f);
        float remaining=std::max(0.f,delta.len()-mooring);
        if(remaining<=.15f){
            velocity={};clear();return delta.unit();
        }
        boost=std::min({boost+dt*550.f,2200.f,16.f+remaining*.56f});
        float travel=std::min(remaining,boost*dt);
        V step=delta.unit()*travel;
        if(cosine<.987f){
            V tangent=b-a*cosine;
            if(tangent.sq()<.00001f)tangent=cross(a,fabsf(a.y)>.8f?right:up);
            float arc=acosf(cosine);
            float fraction=std::min(1.f,travel/hypotf(arc*radius,target-radius));
            float angle=arc*fraction;
            V n=a*cosf(angle)+tangent.unit()*sinf(angle);
            step=n*(radius+(target-radius)*fraction)-radial;
        }
        V direction=step.unit();
        advance(step,1);
        velocity=direction*std::min(cruiseLimit,boost);
        if(remaining<=travel+.15f){velocity={};clear();}
        return direction;
    }
    void clear(){course=approach=-1;charge=0;boost=departure=0;}
    int aim(V ray)const{
        int result=-1;float best=1e30f;
        for(int i=0;i<bodyCount;++i){
            V delta=relative(i);float distance=delta.len();
            float sine=std::min(.999f,planets[i].radius/std::max(1.f,distance));
            float threshold=asinf(sine)+(sine<.07f?.024f:.004f);
            if(dot(delta.unit(),ray)>=cosf(threshold)&&distance<best){best=distance;result=i;}
        }
        return result;
    }
    J save()const{
        return J{{"position",A{x,y,z}},{"course",course},{"approach",approach},{"charge",charge},{"boost",boost},{"departure",departure}};
    }
    void load(const J& j){
        auto& p=j.at("position");
        if(p.size()!=3)return;
        x=p[0].real();y=p[1].real();z=p[2].real();
        if(!std::isfinite(x+y+z)||std::max({fabs(x),fabs(y),fabs(z)})>1.e15){*this=Navigation{};return;}
        int k=j.integer("course",-1);
        int dock=j.integer("approach",-1);
        if(k<0&&dock==nearest()&&altitude(dock)<=15800&&altitude(dock)>=escapeHeight-3){
            approach=dock;boost=std::clamp(j.num("boost"),0.f,2200.f);
        }
        if(k>=0&&k<bodyCount){
            course=k;charge=std::clamp(j.integer("charge"),0,chargeTicks);
            boost=charge==chargeTicks?std::clamp(j.num("boost"),0.f,transferSpeed):0;
            departure=std::max(0.f,j.num("departure"));
        }
    }
};
