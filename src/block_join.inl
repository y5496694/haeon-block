    // Manual face joints live in the same graph as original stud and chassis links.
    // Never run the magnetic alignment during collisions or normal spawning.
    bool verticalJoint(const Bond& e) const {
        const auto& a=parts[e.a];
        return fabsf(a.p.y + a.spec().h - parts[e.b].p.y) < .006f;
    }
    static V alignedHalf(const Part& a, const Part& b) {
        V f=b.half();
        if (fabsf(std::remainder(b.yaw-a.yaw,180.f))>45.f) std::swap(f.x,f.z);
        return f;
    }
    static int faceStrength(const Part& a, const Part& b) {
        if (fabsf(std::remainder(a.yaw-b.yaw,90.f))>.04f) return 0;
        V center=absv(a.q().inverse()*(b.center()-a.center()));
        V e=a.half(), f=alignedHalf(a,b);
        int faces=0;
        float area=1;
        for (int k=0;k<3;++k) {
            float span=e[k]+f[k]-center[k];
            if (span < -.006f) return 0;
            if (span <= .006f) ++faces;
            else area *= std::min(span,2.f*std::min(e[k],f[k]));
        }
        return faces==1 ? std::clamp(int(roundf(area)),1,64) : 0;
    }
    void fasten(int a, int b, Bond::Fastener kind) {
        for (auto& e:bonds)
            if ((e.a==a && e.b==b) || (e.a==b && e.b==a)) {
                e.fastener=kind;
                e.hp=1;
                lastPins=e.n;
                return;
            }
        int n=link(a,b);
        if (!n) {
            n=faceStrength(parts[a],parts[b]);
            require(n>0,"맞닿은 면이 없습니다");
            if (parts[b].p.y<parts[a].p.y) std::swap(a,b);
            bonds.push_back({a,b,n});
        }
        bonds.back().fastener=kind;
        lastPins=n;
    }
    struct JoinPose {
        V at{};
        float turn=0, cost=0;
        bool valid=false;
    };
    static V joinedPoint(const Part& ref, const Part& p, const JoinPose& pose) {
        return pose.at + Q::axis(up,pose.turn*rad)*(p.p-ref.p);
    }
    // Check the entire island before moving any member or repairing any part.
    bool fitsJoin(const World& w, int moving, Groups& g, const JoinPose& pose) const {
        for (int j=0;j<size();++j) if (live(j) && g.same(moving,j)) {
            Part t=parts[j];
            t.p=joinedPoint(parts[moving],t,pose);
            t.yaw+=pose.turn;
            if (t.p.y<road(t.p)-.002f || t.p.y>100 || fabsf(t.p.x)>extent || fabsf(t.p.z)>extent ||
                playerInside(t,w.player)) return false;
            if (nearFort(t.p)) for (const auto& m:fort)
                if (wallPush(m,t).sq()>.000004f) return false;
            V n;
            for (int k=0;k<size();++k)
                if (live(k) && !g.same(moving,k) && overlap(t,parts[k],n)>.002f) return false;
        }
        return true;
    }
    JoinPose joinPose(const World& w, int anchor, int moving, Groups& g) const {
        const auto& a=parts[anchor];
        const auto& b=parts[moving];
        bool chassis=vehicleBase(a.type) && a.type==b.type;
        Part aligned=b;
        aligned.yaw=a.yaw+(chassis ? 0.f : roundf((b.yaw-a.yaw)/90.f)*90.f);
        V e=a.half(), f=alignedHalf(a,aligned);
        V offset=a.q().inverse()*(b.center()-a.center());
        JoinPose best;
        for (int axis : {1,0,2}) {
            if (fabsf(offset[axis]) < .001f) continue;
            V d=offset;
            d[axis]=std::copysign(e[axis]+f[axis],offset[axis]);
            for (int k=0;k<3;++k) if (k!=axis) {
                float grid=f[k]-e[k];
                if (k==1) {
                    if (chassis || fabsf(a.p.y-b.p.y)<.38f) d.y=grid;
                    else d.y=std::clamp(d.y,-e.y-f.y+.25f,e.y+f.y-.25f);
                } else {
                    float reach=e[k]+f[k]-1.f;
                    d[k]=chassis && axis!=1 ? 0.f :
                        std::clamp(roundf(d[k]-grid)+grid,-reach,reach);
                }
            }
            JoinPose p;
            p.cost=(d-offset).sq();
            if (best.valid && p.cost>=best.cost) continue;
            p.turn=std::remainder(aligned.yaw-b.yaw,360.f);
            p.at=a.center()+a.q()*d-up*f.y;
            aligned.p=p.at;
            if (faceStrength(a,aligned) && fitsJoin(w,moving,g,p)) {
                p.valid=true;
                best=p;
            }
        }
        return best;
    }
    // One operation can add many automatic stud contacts. Keep them as a single
    // removable seam. Negative ids are load-bearing vehicle-to-vehicle seams.
    int seamSerial=0;
    bool framePart(int i) const {
        return vehicleBase(parts[i].type);
    }
    void markSeam(size_t start,Groups& before,int a,int b) {
        bool ha=false,hb=false;
        for(int i=0;i<size();++i) if(live(i)&&framePart(i)){
            ha |= before.same(a,i);
            hb |= before.same(b,i);
        }
        int tag=++seamSerial;
        for(size_t k=start;k<bonds.size();++k){
            auto& e=bonds[k];
            if(!before.same(e.a,e.b)) e.seam=ha&&hb ? -tag : tag;
        }
    }
    void separate(World& w,int at) {
        joinAnchor.clear();
        if(!live(at)){note(w,"결합 선택 취소");return;}
        auto before=groups();
        Groups vehicle(size());
        for(auto& e:bonds) if(e.seam>=0) vehicle.join(e.a,e.b);
        int tag=0;
        if(framePart(at)){
            for(auto& e:bonds) if(e.seam<0 && (vehicle.same(at,e.a)||vehicle.same(at,e.b)))
                tag=std::min(tag,e.seam);
        }
        int other=-1;
        if(!tag) for(auto& e:bonds) if(e.a==at||e.b==at){
            int j=e.a==at?e.b:e.a;
            if(e.seam && abs(e.seam)>abs(tag)) tag=e.seam;
            if(!e.seam && (!framePart(at)||framePart(j))) other=j;
        }
        if(!tag && other<0){note(w,"분리할 결합부가 없습니다");return;}
        std::erase_if(bonds,[&](const Bond& e){
            return tag ? e.seam==tag : (e.a==at&&e.b==other)||(e.b==at&&e.a==other);
        });
        auto after=groups();
        std::erase_if(wires,[&](const Cable& e){
            return before.same(e.a,at)&&before.same(e.b,at)&&!after.same(e.a,e.b);
        });
        swing=16;
        power(0,0);
        note(w,tag<0?"적재 결합 분리 · 기존 부품 유지":"결합부 분리","click");
    }
    void driverJoin(World& w, int a, int b) {
        require(live(a) && live(b) && a!=b && grip<0 && driver<0,"서로 다른 부품 두 개를 선택하세요");
        auto g=groups();
        bool same=g.same(a,b);
        if (!same) {
            auto pose=joinPose(w,a,b,g);
            require(pose.valid,"부품이나 플레이어가 겹치지 않게 결합할 공간을 비워 주세요");
            const Part ref=parts[b];
            for (int j=0;j<size();++j) if (live(j) && g.same(b,j)) {
                auto& p=parts[j];
                p.p=joinedPoint(ref,p,pose);
                p.yaw=std::remainder(p.yaw+pose.turn,360.f);
                p.frameYaw+=pose.turn;
                p.pitch=p.bank=0;
                p.tumble=0;
                p.v=parts[a].v;
            }
        }
        if (!same || faceStrength(parts[a],parts[b])) {
            auto first=bonds.size();
            fasten(a,b,Bond::Screw);
            if(same&&bonds.size()>first){
                // A second screw across an already loaded vehicle must release
                // together with the first one, even if it bridges two decks.
                Groups fixed(size());
                for(size_t k=0;k<first;++k)if(bonds[k].seam>=0)fixed.join(bonds[k].a,bonds[k].b);
                if(!fixed.same(a,b))for(size_t k=0;k<first;++k){
                    auto& e=bonds[k];
                    if(e.seam<0&&((fixed.same(a,e.a)&&fixed.same(b,e.b))||(fixed.same(a,e.b)&&fixed.same(b,e.a))))
                        bonds.back().seam=e.seam;
                }
            }
            if (!same) {
                int primary=lastPins;
                for (int j=0;j<size();++j) if (live(j) && g.same(b,j))
                    for (int k=0;k<size();++k) if (live(k) && g.same(a,k)) link(j,k);
                markSeam(first,g,a,b);
                lastPins=primary;
            }
            for (int j : {a,b}) {
                parts[j].hp=1;
                parts[j].stress=0;
            }
            swing=20;
            note(w,same ? "결합부 보강 · 수리 완료" : "결합 완료 · 다음 부품 선택","hammer");
        } else note(w,"같은 조립체 · 기준 부품 변경");
    }
    void joinClick(World& w) {
        require(live(aim),"결합할 부품을 조준하세요");
        int anchor=index(joinAnchor);
        if (anchor==aim) {
            joinAnchor.clear();
            note(w,"결합 선택 취소");
            return;
        }
        if (anchor<0) note(w,"기준 선택 · 붙일 부품을 좌클릭하세요");
        else driverJoin(w,anchor,aim);
        joinAnchor=name(aim);
    }
    string joinHint() const {
        if (item()!=Joiner || driver>=0 || wiring || grip>=0) return "";
        int a=index(joinAnchor);
        if (a<0) return "기준 부품 선택";
        if (a==aim) return "다른 부품 선택";
        if (!live(aim)) return "붙일 부품 선택";
        if (groups().same(a,aim)) return faceStrength(parts[a],parts[aim]) ? "결합부 보강" : "기준 변경";
        return "좌클릭 결합";
    }

    // Adhesive placement locks to the side the reticle actually touched.
    // Set the bottom on a quarter-block grid to allow mounting above empty air.
    void adhesivePose(int kind, V& at, float heading) {
        if (!sticky || !live(aim)) return;
        const auto& a=parts[aim];
        V local=a.q().inverse()*(point-a.p);
        V e=a.half();
        if (local.y<.008f || local.y>a.spec().h-.008f) return;
        float dx=e.x-fabsf(local.x), dz=e.z-fabsf(local.z);
        if (std::min(dx,dz)>.025f) return;
        int axis=dx<dz ? 0 : 2, along=2-axis;
        Part b;
        b.type=kind;
        b.yaw=heading;
        V f=alignedHalf(a,b);
        V offset{};
        offset[axis]=std::copysign(e[axis]+f[axis],local[axis]);
        float reach=e[along]+f[along]-1;
        float pitch=f[along]-e[along];
        offset[along]=std::clamp(roundf(local[along]-pitch)+pitch,-reach,reach);
        offset.y=std::clamp(roundf((local.y-f.y)*4)*.25f,-a.p.y,a.spec().h-.125f);
        at=a.p+a.q()*offset;
        at.y=std::max(at.y,road(at));
        dockPreview=StickyFace;
    }

    bool doorwayOccupied(const World& w, const Part& b) const {
        auto inside=[&](V at,float radius,float h) {
            V v=b.q().inverse()*(at-b.p);
            return fabsf(v.x)<b.half().x+radius && fabsf(v.z)<b.half().z+radius &&
                   v.y<b.spec().h-.03f && v.y+h>0;
        };
        if (inside(w.player.feet,w.player.radius,w.player.height)) return true;
        for (const auto& g:guards)
            if (g.hp>0 && inside(g.feet,.68f,2.84f)) return true;
        return false;
    }
    void toggleOpening(World& w,int i) {
        auto& b=parts[i];
        require((b.center()-w.player.feet).len()<10.f,"조금 더 가까이 이동하세요");
        require(!b.open || !doorwayOccupied(w,b),"통로에 사람이 있습니다");
        b.open=!b.open;
        note(w,string(b.spec().label)+(b.open ? " 열림" : " 닫힘"));
    }
    void tickOpenings(const World& w) {
        for (auto& b:parts) if (b.alive && opening(b.type)) {
            if (!b.open && b.aperture>0 && doorwayOccupied(w,b)) b.open=true;
            b.aperture=sat(b.aperture+(b.open ? .1f : -.1f));
        }
    }
