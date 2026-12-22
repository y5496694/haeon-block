// Instanced toy geometry. Shared bevels catch a highlight even on untextured blocks.
namespace {
#include "block_materials.inl"
enum Paint {
    Red,
    Sun,
    Mint,
    Blue,
    Ivory,
    Steel,
    Plum,
    Ink,
    Rubber,
    Grey,
    Alloy,
    Orange,
    Glass,
    Glow,
    Hot,
    Bright,
    Amber,
    DarkBlue,
    Skin,
    Leaf,
    White,
    Lagoon,
    Foam,
    Turf, GrassTop, Earth, Stone, Dune, Bark, Pine, Spruce,
    PavingA,PavingB,ClearMint,ClearRed,Shallows,GuideTeal,GuideRose,FaultRed,FaultShade,
    SwatchCount
};
void setupBlocks(Scene& scene, const BlockYard& yard) {
    if(yard.waterHalf.x>0&&!yard.voyage.active){
        Mesh ground;
        V c=yard.water,h=yard.waterHalf;
        // One fixed mesh for the pad, shallow beach, slopes and lake bed.
        // Four strips share concentric rectangular rings. Only depth changes
        // need vertices. Avoid tessellating hundreds of metres of flat pad.
        grid(ground,4,16,[&](float u,float v){
            int side=int(roundf(u*4))%4,level=int(roundf(v*16));
            float x=side==0||side==3?-1.f:1.f,z=side<2?-1.f:1.f;
            float inset=level<=1?0.f:6.f+43.f*float(level-2)/14.f;
            V p=level==0?V{x*270,0,z*270}:c+V{x*(h.x-inset),0,z*(h.z-inset)};
            p.y=BlockYard::basin(p,c,h);
            V normal{BlockYard::basin(p-right,c,h)-BlockYard::basin(p+right,c,h),2,
                     BlockYard::basin(p+front,c,h)-BlockYard::basin(p-front,c,h)};
            return Vertex{p,normal.unit(),u,v};
        });
        grid(ground,1,1,[&](float u,float v){
            V p=c+V{(2*u-1)*(h.x-49),0,(2*v-1)*(h.z-49)};
            p.y=-42;
            return Vertex{p,up,u,v};
        });
        scene.yardFloor=scene.addMesh(std::move(ground));
    }
    if (yard.hill.y > 0) {
        Mesh ramp;
        grid(ramp, 54, 100, [&](float u, float v) {
            V p = yard.hill + V{54 * u - 27, 0, 100 * v - 50};
            p.y = yard.road(p)*9.f/yard.hill.y + .014f;
            V normal = V{-yard.gradient(p, right), 1, yard.gradient(p, front)}.unit();
            return Vertex{p, normal, u, v};
        });
        scene.hillMesh = scene.addMesh(std::move(ramp));
    }
    scene.blockMesh[0] = scene.makeMesh(J{{"kind", "roundbox"}});
    const char* kinds[] = {"column", "ball", "ring", "box"};
    for (int i = 0; i < 4; i++)
        scene.blockMesh[i + 1] =
            scene.makeMesh(J{{"kind", kinds[i]}, {"sides", 20}, {"size", i == 2 ? A{1, .06, 1} : A{1, 1, 1}}});
    // Split a plain box into its sides and caps. Side and top grain can use
    // different maps while still submitting only twelve triangles per block.
    Mesh faces[3];
    for(V n:{right,-right,up,-up,front,-front}){
        auto& batch=faces[n.y==0?0:n.y>0?1:2];
        V u=cross(n,n.y==0?up:front),v=cross(u,n);
        grid(batch,1,1,[&](float x,float y){return Vertex{n*.5f+u*(x-.5f)+v*(y-.5f),n,x,y};});
    }
    for(int j=0;j<3;++j)scene.blockMesh[5+j]=scene.addMesh(std::move(faces[j]));
    scene.blockBase = int(scene.materials.size());
    const char* colors[] = {"#ff452c", "#ffb31a", "#12c3a1", "#2872e8", "#fff0cc", "#52667d",
                            "#a969f5", "#19283a", "#242f40", "#7993a5", "#ccdce5", "#ff7718",
                            "#194460", "#1bffe0", "#ff130b", "#fffbda", "#ffb631", "#173671",
                            "#ffb67a", "#85dd48", "#f6fbff", "#108faf", "#73e3e2",
                            "#71bd4f","#85cb58","#925835","#778291","#f6cf81","#68412f","#229c56","#37854b","#627989","#6b8394","#56f5d4","#ff523c","#139fba",
                            "#1f7996","#ad3349","#ed1933","#8a1024"};
    static_assert(std::size(colors)==SwatchCount);
    for (int k = 0; k < SwatchCount; k++) {
        Material m;
        m.base = color(colors[k]);
        m.roughness = .31f;
        if (k == Rubber) m.roughness = .86f;
        if (k == Lagoon || k == Shallows) {
            m.style=20;m.accent=k==Shallows?1.f:0.f;
            m.roughness = .16f;
            m.metal = .26f;
        }
        if (k == Steel || k == Alloy || k == Grey) {
            m.metal = .44f;
            m.roughness = .415f;
        }
        if (k == Glass) {
            m.roughness = .08f;
            m.metal = .42f;
        }
        if (k >= Glow && k <= Amber) {
            m.emission = k == Hot ? 1.05f : 1.32f;
            m.style = 4;
        }
        if(k==ClearMint||k==ClearRed){m.opacity=.32f;m.emission=.32f;}
        if(k==FaultRed||k==FaultShade)m.emission=.36f;
        if(k==GuideTeal||k==GuideRose){m.opacity=.48f;m.emission=.40f;}
        scene.materials.push_back(m);
    }
    terrainArt::install(scene);
}
template <class Emit> void drawBlocks(Scene& scene, const World& w, Emit emit,float aspect,bool full) {
    using B = BlockYard;
    const auto& y = *w.yard;
    DrawPart part;
    M frame;
    bool previewModel=false,failedModel=false;
    auto prim = [&](int k, int mat, V p, V dim, Q q = Q{}) {
        if(previewModel){
            bool trim=mat==Ink||mat==Rubber||mat==Steel||mat==DarkBlue||mat==Bark;
            mat=y.validPlan?(trim?GuideTeal:ClearMint):(trim?GuideRose:ClearRed);
        }
        if(failedModel)mat=(mat==Ink||mat==Rubber||mat==Steel||mat==Grey||mat==DarkBlue)?FaultShade:FaultRed;
        part.shadow = !previewModel && (mat < Glow || mat > Amber);
        emit(scene.blockMesh[k], scene.blockBase + mat, frame * M::pose(p, q, dim), part);
    };
    auto box = [&](int m, V p, V d, V angles = V{}) { prim(0, m, p, d, Q::euler(angles)); };
    auto cyl = [&](int m, V p, float diameter, float height, V angles = V{}) {
        prim(1, m, p, {diameter, height, diameter}, Q::euler(angles));
    };
    auto hoop = [&](int m, V p, float d, V angles = V{}) { prim(3, m, p, one * d, Q::euler(angles)); };
    auto cord = [&](int m, V a, V b, float dia) {
        V u = (b - a).unit(), axis = cross(up, u);
        float len = (b - a).len();
        if (len < .001f) return;
        auto q = Q::axis(axis.sq() < 1e-7f ? right : axis.unit(), acosf(std::clamp(u.y, -1.f, 1.f)));
        prim(1, m, (a + b) * .5f, {dia, len, dia}, q);
    };
    // The frame is the local transform at the bottom of a part or fort section.
    auto damageEdges=[&](V h,float hp,int hitFrame,float visibility=1.f){
        if(hp>=.99999f || hp<=0 || visibility<.01f)return;
        float loss=1-hp;
        float flash=sat(1-(w.frame-hitFrame)/13.f);
        float scale=std::clamp(h.len()*.3f,.72f,2.35f);
        float width=visibility*scale*(.037f+.071f*loss+.054f*flash);
        if(hp<.32f)width*=1+.14f*sinf(w.frame*.245f);
        int color=flash>.75f?Bright:hp<.36f?Hot:hp<.69f?Orange:Amber;
        V half=h+one*(.012f+.013f*flash);
        for(int axis=0;axis<3;++axis){
            int i=(axis+1)%3,j=(axis+2)%3;
            V dim=one*width;
            dim[axis]=2*half[axis]+width;
            for(float a:{-1.f,1.f})for(float b:{-1.f,1.f}){
                V p=up*h.y;
                p[i]+=a*half[i];
                p[j]+=b*half[j];
                prim(4,color,p,dim);
            }
        }
    };
    static constexpr int ores[]={Turf,Earth,Stone,Dune,Bark,Pine,White,PavingA,DarkBlue,Amber,Glass,Orange};
    constexpr int portable=SwatchCount+int(terrainArt::Kinds);
    auto terrainBox=[&](int type,V p,V size,bool loose=false){
        using S=B::Voyage;
        namespace art=terrainArt;
        int base=loose?portable:int(SwatchCount);
        if(type==S::Grass||type==S::Wood){
            bool log=type==S::Wood;
            prim(5,base+(log?art::Trunk:art::Sod),p,size);
            prim(6,base+(log?art::Endgrain:art::Meadow),p,size);
            prim(7,base+(log?art::Endgrain:art::Loam),p,size);
        }else if(type>=S::CoalRock&&type<=S::UraniumRock)
            prim(4,base+art::SeamCoal+type-S::CoalRock,p,size);
        else{
            int material=type==S::Soil?art::Loam:type==S::Sand?art::Beach:type==S::Ice?art::Frost:
                         type==S::Leaves?art::Crown:art::Shale;
            prim(4,base+material,p,size);
        }
    };
    if((y.terrainEnabled()||y.inScene())&&!w.state.yes("space")){
        auto drawWorld=[&](){
#include "block_voyage_draw.inl"
        };
        drawWorld();
        if(y.inScene())return;
        frame={};
        const auto& v=y.voyage;
        if(v.aimType&&y.driver<0&&y.grip<0&&!y.onShuttle()){
            frame=M::pose(v.aimPiece.center-up*v.aimPiece.half.y,{},v.aimPiece.half);
            float d=y.cellWear(v.aim);
            damageEdges(one,1-d,w.frame-18);
            for(int k=0;k<3;++k)for(float a:{-1.012f,1.012f})for(float b:{-1.012f,1.012f}){
                V off=up,dim=one*.021f;off[(k+1)%3]+=a;off[(k+2)%3]+=b;dim[k]=2.025f;
                prim(4,d>0?Amber:Bright,off,dim);
            }
            if(d>0){
                for(int f=0;f<3;++f)for(float sign:{-1.f,1.f}){
                    V p=up;p[f]+=sign*1.013f;
                    for(int branch=0;branch<int(d*6+1);++branch){
                        V a=p;
                        for(int j=0;j<3;++j){
                            float angle=branch*2.4f+j*.65f;
                            V next=a;next[(f+1)%3]+=.27f*cosf(angle);next[(f+2)%3]+=.27f*sinf(angle);
                            cord(Ink,a,next,.034f+.032f*d);a=next;
                        }
                    }
                }
            }
            frame={};
        }
    }
    if(y.voyage.active&&y.voyage.playing()){
#include "block_city_draw.inl"
#include "block_dragon_draw.inl"
        frame={};
    }
    auto incline=[&](int material,float h,bool preview){
        float angle=atanf(h/8.f);
        if(!preview)for(int j=0;j<24;++j){
            float rise=h*(24-j)/24;
            prim(4,material,{0,rise*.5f,-4+(j+.5f)/3},{4,rise,1.f/3});
        }
        prim(4,material,{0,h*.5f+.032f,0},{4,.075f,8/cosf(angle)},Q::axis(right,angle));
        for(float side:{-1.f,1.f}){
            prim(4,preview?material:Sun,{side*1.81f,h*.5f+.09f,0},{.11f,.035f,8/cosf(angle)},Q::axis(right,angle));
            if(preview)cord(material==ClearRed?Hot:Glow,{side*2,h,-4},{side*2,0,4},.055f);
        }
        for(int i=-3;i<=3;++i)prim(4,preview?material:Ink,{0,(4-i)*h/8+.108f,float(i)},
            {3.34f,.035f,.105f},Q::axis(right,angle));
    };
    if(!y.voyage.active&&scene.yardFloor>=0)emit(scene.yardFloor,scene.blockBase+PavingA,M{},part);
    if (!y.voyage.active&&scene.hillMesh >= 0) {
        emit(scene.hillMesh, scene.blockBase + Steel, M::pose({},Q{},{1,y.hill.y/9.f,1}), part);
        for (int i = -10; i < 10; i++) {
            V p = y.hill + V{0, 0, 5.f * i + 2.5f};
            p.y = y.road(p) + .04f;
            float angle = atanf(y.gradient(p, front));
            auto q = Q::axis(right, angle);
            for (float s : {-1.f, 1.f}) {
                prim(4, i % 2 ? White : Orange, p + right * (s * 8.25f), {.48f, .035f, 4.99f / cosf(angle)}, q);
                prim(4, White, p + right * (s * 7.65f), {.11f, .027f, 5.f / cosf(angle)}, q);
            }
            prim(4, Sun, p, {.2f, .028f, 2.6f}, q);
        }
    }
    if (!y.voyage.active&&y.waterHalf.x > 0) {
        V p = y.water;
        prim(4, Lagoon, p - up * .06f, {y.waterHalf.x * 2, .12f, y.waterHalf.z * 2});
        for (int i = 0; i < 138; i++) {
            float a = i * 79.6f, s = sinf(a + w.frame * .032f);
            V at =
                p + V{.94f * sinf(a) * y.waterHalf.x, .014f + s * .01f, .95f * cosf(i * 15.2f) * y.waterHalf.z};
            prim(4, i % 7 ? Foam : White, at, {.56f + s * .38f, .022f, .075f}, Q::axis(up, .24f * s));
        }
    }
    auto place = [&](int i) {
        for (size_t j = 0; j < y.held.size() && j < y.ghost.size(); j++)
            if (y.held[j] == i) {
                int anchor = y.building ? y.aim : y.standingBlock;
                auto q = Q::axis(up, y.angles[j] * rad);
                if (!y.live(anchor)) return M::pose(y.ghost[j], q);
                const auto& base = y.parts[anchor];
                return M::pose(base.visualPoint(y.ghost[j]), base.tilt() * q);
            }
        if(y.dragon.phase&&y.live(y.driver)){
            V pivot=w.player.feet;
            return M::pose(pivot,Q::axis(up,-y.parts[y.driver].frameYaw*rad))*M::pose(-pivot)*y.parts[i].visualPose();
        }
        return y.parts[i].visualPose();
    };
    auto jack = [&](int i) {
        return place(i) * y.parts[i].localJack();
    };
    auto assemblies = y.groups();
    vector<bool> pressureGroups(y.size()),sailGroups(y.size());
    for(int j=0;j<y.size();++j)if(y.live(j)&&y.parts[j].type==B::Mast)
        sailGroups[assemblies.find(j)]=true;
    for(int j=0;j<y.size();++j)if(y.live(j)&&y.parts[j].type==B::Submarine)
        pressureGroups[assemblies.find(j)]=true;
    const auto adjacent = y.neighbours();
    int joining = y.item()==B::Joiner && !y.wiring && y.grip<0 && y.driver<0 ? y.index(y.joinAnchor) : -1;
    const auto eyeView = y.view(w);
    const V eyePosition = eyeView.eye;
    // The survival scene returns before the general light sort. Keep the closest
    // sources first so the web renderer's eight slots serve the player too.
    auto localLight=[&](Light source){
        if(previewModel)return;
        float d=(source.pos-eyePosition).sq();
        if(!full&&d>42*42)return;
        if(!full)source.tint=source.tint*(1-smooth((d-32*32)/(42.f*42-32*32)));
        auto& lights=scene.lights;
        auto at=std::upper_bound(lights.begin(),lights.end(),d,[&](float distance,const Light& other){
            return distance<(other.pos-eyePosition).sq();
        });
        if(at==lights.end()&&lights.size()>=16)return;
        lights.insert(at,source);
        if(lights.size()>16)lights.pop_back();
    };
#include "block_orbit_draw.inl"
    if(!y.voyage.orbital){
#include "block_harbor_draw.inl"
#include "block_cavern_draw.inl"
#include "block_minetown_draw.inl"
#include "block_skycity_draw.inl"
#include "block_den_draw.inl"
#include "block_night_draw.inl"
#include "block_ocean_draw.inl"
#include "block_salvage_draw.inl"
#include "block_meadow_draw.inl"
#include "block_sky_flock_draw.inl"
    }
    auto torchModel=[&](float phase,bool inHand){
        const float t=w.frame*.071f+phase;
        const V wick=frame*V{0,1.45f,0};
        const float distance=(wick-eyePosition).sq();
        cyl(Bark,up*.62f,.21f,1.23f);
        cyl(Ink,up*1.18f,.32f,.32f);
        if(distance<25*25){
            cyl(Alloy,up*1.06f,.34f,.057f);
            cyl(Sun,up*1.32f,.353f,.064f);
        }
        if(y.waterAt(wick)){
            box(Rubber,up*1.39f,{.22f,.14f,.22f});
            return;
        }
        const float flicker=.62f*sinf(t*1.61f)+.38f*sinf(t*3.71f+.82f);
        box(Hot,up*1.42f,{.29f,.27f,.29f});
        box(Amber,{.034f*sinf(t),1.585f,0},{.199f,.30f+.092f*flicker,.199f},{0,0,11*sinf(t)});
        if(distance<21*21){
            box(Bright,{0,1.505f,0},{.14f,.204f,.291f});
            for(int j=0;j<3;++j){
                float age=fmodf(t*.41f+j/3.f,1.f);
                float size=(1-age)*.055f;
                V spark{.21f*sinf(2*t+j)*age,1.68f+age*.73f,.19f*age*cosf(t+j)};
                prim(4,j==2?Hot:Amber,spark,{size,size*1.4f,size});
            }
        }
        localLight({frame*V{0,1.69f,0},V{4,2.13f,.68f}*((inHand?.82f:1.f)*(1+.073f*flicker)),up,inHand?9.f:11.f,-2});
    };
    auto guideAnchor=[&](){
        if(!y.live(y.aim))return M{};
        const auto& mount=y.parts[y.aim];
        return M::pose(mount.visualPoint({}),mount.tilt());
    };
    // Reuse the placed mesh for shaped items. A preview never enters the
    // physics groups, light list, shadow pass, or the player's inventory.
    const int planKind=y.plan.type;
    const bool displayPlan=y.showPlan&&!w.paused&&!y.bagOpen&&!y.bigMap&&!y.quests.open;
    const bool shaped=displayPlan&&!B::wallKind(planKind)&&!B::floorKind(planKind)&&!B::ramp(planKind)&&
        !B::natural(planKind)&&planKind>=B::Post;
    // Route traffic is drawn with the player's actual parts, but it never
    // enters the physics, grouping or network arrays until a player boards.
    vector<B::Part> routes;
    if(y.voyage.active&&!w.state.yes("space")){
        float reach=scene.webSimple?66.f:125.f;
        for(const auto& [key,v]:y.townsfolk)if(B::traffic(v)){
            V delta=v.feet-eyePosition;
            if(v.job==B::CivilRail&&(v.end-eyePosition).sq()<reach*reach&&!y.hasTownTrack(v))
                B::townTrack(v,routes);
            if(v.hp<=0||delta.sq()>reach*reach||dot(delta,eyeView.forward)<-8)continue;
            B::fleetParts(v,routes,w.frame*B::dt);
        }
    }
    const int partCount=y.size(),firstRoute=partCount+int(shaped);
    for(int i=0;i<firstRoute+int(routes.size());++i)
        if(i>=partCount||y.live(i)){
            bool route=i>=firstRoute;
            previewModel=shaped&&i==partCount;
            const auto& b=route?routes[i-firstRoute]:previewModel?y.plan:y.parts[i];
            failedModel=!previewModel&&b.failed;
            auto& s = b.spec();
            // Keep the turret sight clear even when aiming down through the flight deck.
            if (!route && !previewModel && y.mountAiming() && i != y.mountIndex && assemblies.same(y.driver, i)) continue;
            auto joined=(route||previewModel)?B::Neighbours{}:adjacent[i];
            if(previewModel&&y.live(y.aim)&&B::vehicleBase(b.type)){
                auto& base=y.parts[y.aim];
                joined.nose=B::coupling(base,b)==B::Lengthwise;
                joined.tail=B::coupling(b,base)==B::Lengthwise;
                joined.left=B::coupling(base,b)==B::SideBySide;
                joined.right=B::coupling(b,base)==B::SideBySide;
            }
            float a = float(s.w), d = float(s.d), h = s.h;
            frame=route?M::pose(b.p,b.q()):previewModel?guideAnchor()*M::pose(b.p,b.q()):place(i);
            int m = b.paint;
            bool lifting = !route&&!previewModel&&y.carrying(i);
            bool cameraBelow = B::floorKind(b.type) && dot(eyePosition - b.visualPoint(b.p), b.tilt()*up) < .3f;
            if(!lifting&&!failedModel)damageEdges(b.half(),b.hp,b.hitFrame,b.edgeVisibility(w.frame));
            bool danger = b.load >= .75f || b.stress > .65f;
            if (danger && sinf(w.frame * .19f) > .58f) m = Red;
            if (lifting && y.building && !y.allowed) m = Red;
            if(B::ramp(b.type)){incline(m,h,false);continue;}
            if (b.port()) {
                auto p = b.localJack();
                cyl(Ink, p, .36f, .2f, {90, 0, 0});
                bool hovered = (y.wiring || y.source >= 0) && y.aim == i;
                prim(2, hovered ? Bright : b.on || y.source == i ? Glow : Amber, p,
                     one * (hovered ? .39f : .275f));
            }
#include "block_modules_draw.inl"
#include "block_submarine_draw.inl"
#include "block_decor_draw.inl"
#include "block_survival_draw.inl"
#include "block_rail_draw.inl"
            if(b.type==B::Workbench){
                for(float x:{-.78f,.78f})for(float z:{-.78f,.78f}){
                    box(Bark,{x,.69f,z},{.32f,1.38f,.32f});
                    box(Ink,{x,.11f,z},{.36f,.22f,.36f});
                }
                box(Earth,{0,.38f,0},{1.82f,.16f,1.82f});
                box(Ink,{0,1.28f,0},{1.94f,.18f,1.94f});
                for(int row=0;row<4;row++)box(row%2?Earth:Bark,{0,1.457f,row*.5f-.75f},{2,.22f,.484f});
                box(Orange,{0,1.4f,-.985f},{1.93f,.24f,.048f});
                box(Steel,{-.47f,1.6f,-.08f},{.82f,.063f,1.52f});
                for(int i=0;i<3;i++)box(Ink,{-.47f,1.636f,i*.31f-.43f},{.58f,.014f,.035f});
                box(Sun,{.44f,1.61f,.08f},{.127f,.083f,1.13f});
                box(Alloy,{.44f,1.61f,-.41f},{.62f,.105f,.27f});
                continue;
            }
            if(B::smallWood(b.type)){
                terrainBox(B::Voyage::Wood,up*b.half().y,b.half()*1.99f,true);
                continue;
            }
            if(B::natural(b.type)){
                int type=b.type-B::TurfCube+1;
                if(type<=B::Voyage::Ice)terrainBox(type,up,one*1.99f,true);
                else prim(4,ores[type-1],up,one*1.99f);
                continue;
            }
            if(b.type==B::Locomotive){
#include "block_locomotive_draw.inl"
            } else if (b.type == B::Wheels) {
                box(Ink, {0, .81f, 0}, {3.18f, .48f, 5.65f});
                box(m, {0, 1.24f, 0}, {3.97f, .51f, 5.97f});
                for (float sign : {-1.f, 1.f}) {
                    box(Grey, {0, .97f, sign * 3}, {3.54f, .26f, .24f});
                    for (float side : {-1.f, 1.f}) {
                        box(Ink, {side * 1.21f, 1.28f, sign * 2.99f}, {.84f, .39f, .15f});
                        box(sign < 0 ? Bright : Hot, {side * 1.21f, 1.28f, sign * 3.08f}, {.68f, .21f, .08f});
                    }
                    for (int k = -2; k <= 2; k++)
                        box(Ink, {k * .24f, 1.26f, sign * 2.98f}, {.14f, .23f, .09f});
                    box(Sun, {sign * 1.98f, 1.29f, 0}, {.09f, .26f, 1.88f});
                    if (!joined.tail) {
                        if (b.pressure > .16f) {
                            box(Hot, {sign*1.21f,1.05f,3.12f}, {.79f,.14f,.063f});
                            box(Bright, {sign*1.21f,1.28f,3.13f}, {.52f,.06f,.04f});
                        } else if (!lifting && dot(b.v, b.q() * front) < -.32f) {
                            box(Bright, {sign*.69f,1.28f,3.09f}, {.23f,.21f,.086f});
                        }
                    }
                    // A side joint shares a single pair of wheels, without two
                    // overlapping fenders on the deck.
                    if (sign > 0 && joined.right) continue;
                    bool inner = sign < 0 && joined.left;
                    for (float end : {-1.f, 1.f}) {
                        const auto base = frame;
                        int k = (sign > 0 ? 2 : 0) + (end > 0 ? 1 : 0);
                        auto axle = lifting || b.tumble ? base : M::pose(b.p, b.q());
                        V wheel{inner ? -2.f : sign * 1.97f, .79f + b.travel[k], end * 1.89f};
                        frame = axle;
                        cord(Grey, {sign * 1.1f, 1.03f, end * 1.89f}, wheel, .21f);
                        frame = axle * M::pose(wheel, Q::axis(up, end < 0 ? -b.steering * .48f : 0) *
                                                          Q::axis(right, -b.spin));
                        cyl(Rubber, {}, 1.55f, .81f, {0, 0, 90});
                        for (int j = 0; j < 16; j++) {
                            float angle = j * 22.5f;
                            box(Ink, Q::axis(right, angle * rad) * V{0, .763f, 0}, {.86f, .092f, .205f},
                                {angle, 0, 0});
                        }
                        cyl(Grey, {sign * .423f, 0, 0}, 1.03f, .083f, {0, 0, 90});
                        cyl(Ink, {sign * .48f, 0, 0}, .83f, .06f, {0, 0, 90});
                        for (int j = 0; j < 3; j++)
                            box(Alloy, {sign * .534f, 0, 0}, {.09f, .86f, .094f}, {j * 60.f, 0, 0});
                        cyl(Sun, {sign * .595f, 0, 0}, .35f, .13f, {0, 0, 90});
                        frame = base;
                        frame = axle;
                        if (!inner) box(m, {sign * 2, 1.66f + b.travel[k], end * 1.89f}, {.9f, .16f, 1.86f});
                        frame = base;
                    }
                }
            } else if (b.type == B::Mast) {
#include "block_black_sail.inl"
            } else if (b.type == B::Submarine) {
#include "block_submarine_hull.inl"
            } else if (b.type == B::Boat) {
                box(m, {0, .59f, 0}, {3.77f, .88f, 5.54f});
                bool sail=!previewModel&&sailGroups[assemblies.find(i)];
                box(sail?Bark:Ivory, {0, 1.06f, 0}, {3.95f, .28f, 5.91f});
                if(sail){
                    for(int plank=0;plank<4;++plank)
                        box(plank%2?Earth:Bark,{plank-1.5f,1.2f,0},{.98f,.055f,5.96f});
                    for(float sign:{-1.f,1.f})if(!(sign<0?joined.left:joined.right)){
                        box(Earth,{sign*1.98f,.57f,0},{.27f,1.16f,6.04f});
                        box(Sun,{sign*2.13f,1.02f,0},{.08f,.15f,6.04f});
                        box(Bark,{sign*1.99f,1.51f,0},{.34f,.24f,6.06f});
                        for(int j=-1;j<=1;++j){
                            box(Ink,{sign*2.14f,.68f,1.84f*j},{.11f,.62f,1.05f});
                            cyl(Grey,{sign*2.48f,.76f,1.84f*j},.45f,.79f,{0,0,90});
                            cyl(Ink,{sign*2.89f,.76f,1.84f*j},.28f,.045f,{0,0,90});
                        }
                    }
                }
                if (!joined.nose) {
                    box(Ink, {0, .57f, -2.62f}, {3.37f, .73f, 1.19f}, {-24, 0, 0});
                    box(m, {0, 1.12f, -2.92f}, {3.49f, .43f, 1.29f}, {-12, 0, 0});
                }
                for (float k : {-1.f, 1.f}) {
                    if (!(k < 0 ? joined.left : joined.right)) {
                        box(Ivory, {k * 1.89f, 1.08f, 0}, {.25f, .76f, 5.93f});
                        box(Rubber, {k * 2.02f, .95f, 0}, {.12f, .15f, 5.94f});
                        box(Orange, {k * 1.95f, 1.33f, .73f}, {.16f, .19f, 2.7f});
                    }
                    if (!joined.nose&&!sail) {
                        box(Glass, {k * .83f, 1.71f, -2.37f}, {1.63f, .91f, .114f}, {-24, 6 * k, 0});
                        cord(Grey, {k * 1.72f, 1.28f, -2.64f}, {k * 1.61f, 2.16f, -2.17f}, .099f);
                    }
                    if (!(k < 0 ? joined.left : joined.right)) hoop(Sun, {k * 1.57f, 1.44f, 1.81f}, .63f, {0, 0, 90});
                }
                if (!joined.tail) {
                    box(Steel, {0, 1.14f, 2.94f}, {1.54f, .48f, .35f});
                    auto f = frame;
                    frame = f * M::pose({0, .66f, 3.27f}, Q::axis(up, b.steering * .49f));
                    box(Ink, {0, .61f, 0}, {1.07f, 1.1f, .78f});
                    box(Red, {0, .89f, 0}, {1.13f, .28f, .83f});
                    box(Alloy, {0, .89f, .43f}, {.62f, .09f, .03f});
                    box(Grey, {0, -.24f, 0}, {.36f, .82f, .38f});
                    for (int j = 0; j < 3; j++) {
                        auto q = Q::axis(-front, j * tau / 3 + b.spin);
                        prim(0, Alloy, V{0, -.33f, .23f} + q * V{0, .23f, 0}, {.17f, .45f, .08f}, q);
                    }
                    frame = f;
                }
                // Wake follows the direction of travel and only the exposed
                // edges emit foam, even on a raft several hulls wide and long.
                float along = dot(b.v, b.q() * front);
                if (!lifting && y.afloat(b.p) && b.p.y <= y.water.y + .05f && fabsf(along) > .6f) {
                    auto base = frame;
                    float speed = sat(fabsf(along) * .075f), sign = along < 0 ? -1.f : 1.f;
                    bool leading = sign < 0 ? !joined.tail : !joined.nose;
                    bool trailing = sign < 0 ? !joined.nose : !joined.tail;
                    frame = M::pose({b.p.x, y.water.y + .04f, b.p.z}, b.q());
                    for (float side : {-1.f, 1.f}) {
                        if (side < 0 ? joined.left : joined.right) continue;
                        for (int j = 0; j < (trailing ? 22 : 10); ++j) {
                            float t = fmodf(j * .0455f + (w.frame % 1200) * .025f, 1.f);
                            float z = (trailing ? 10.f : 6.f) * t - 3.f;
                            float spread = .25f * t + std::max(0.f, z - 2.f) * .29f;
                            prim(2, j % 2 ? White : Foam,
                                 {side * (1.98f + spread), .06f + sinf(54*t)*.032f, z * sign},
                                 V{.26f+sinf(t*76)*.1f,.09f,.94f} * (speed * (1-.61f*t)));
                        }
                        if (leading && speed > .32f)
                            for (int j=0;j<11;++j) {
                                float t = fmodf((w.frame%630)/21.f + j * .091f + side*.14f + 1.f,1.f);
                                float arc = 4.f * t * (1.f - t);
                                float h = (.5f + .43f * sinf(j * 44.f)) * arc * speed;
                                box(j%3 ? Foam : White,{side*(1.91f+t*1.42f*speed),h,sign*(t*4.6f-2.74f)},
                                    V{.125f,.18f,.22f}*(speed*(1.22f-t)),{t*146,side*23,side*34});
                            }
                    }
                    frame = base;
                }
            } else if (b.type == B::Skids) {
                box(m, {0, .86f, 0}, {3.91f, .56f, 5.94f});
                box(Ink, {0, .58f, 0}, {3.21f, .35f, 5.25f});
                for (float k : {-1.f, 1.f}) {
                    if (k < 0 ? joined.left : joined.right) continue;
                    cord(Ink, {k * 1.87f, .107f, -2.95f}, {k * 1.87f, .107f, 3.02f}, .22f);
                    if (!joined.nose) cord(Ink, {k * 1.87f, .107f, -2.95f}, {k * 1.87f, .37f, -3.33f}, .22f);
                    for (float l : {-1.f, 1.f}) {
                        cord(Grey, {k * 1.36f, .72f, l * 1.91f}, {k * 1.87f, .13f, l * 1.91f}, .16f);
                        box(Ivory, {k * 1.944f, .86f, l * 1.4f}, {.08f, .33f, 1.31f});
                    }
                    if (joined.nose) continue;
                    box(m, {k * 1.48f, 1.44f, -2.26f}, {.63f, .82f, 1.53f}, {12, 0, 0});
                    box(k > 0 ? Glow : Hot, {k * 1.58f, 1.52f, -3.045f}, {.38f, .15f, .095f});
                }
                if (!joined.tail) {
                    box(m, {0, 1.06f, 4.46f}, {.43f, .46f, 4.12f}, {-13, 0, 0});
                    box(m, {0, 2.03f, 6.2f}, {.19f, 1.89f, .96f}, {20, 0, 0});
                    box(Ink, {0, 2.93f, 6.47f}, {.21f, .23f, 1.03f});
                    box(Ivory, {0, 1.78f, 5.4f}, {2.67f, .16f, .59f});
                    cyl(Grey, {.16f, 2.14f, 6.21f}, .46f, .55f, {0, 0, 90});
                    for (int j = 0; j < 3; j++) {
                        auto q = Q::axis(right, j * tau / 3 - b.spin);
                        prim(0, Ink, V{.45f, 2.14f, 6.21f} + q * V{0, .52f, 0}, {.06f, .98f, .18f}, q);
                        prim(0, Sun, V{.45f, 2.14f, 6.21f} + q * V{0, .94f, 0}, {.065f, .16f, .19f}, q);
                    }
                }
            } else if (b.type == B::Rotor) {
                box(m, {0, .71f, 0}, {1.96f, 1.42f, 1.96f});
                cyl(Ink, {0, 1.75f, 0}, 1.56f, 1.08f);
                for (int j = 0; j < 5; j++)
                    cyl(Grey, {0, 1.53f + j * .17f, 0}, 1.79f, .078f);
                cyl(Alloy, {0, 2.66f, 0}, .41f, 1.05f);
                for (float k : {-1.f, 1.f})
                    for (float l : {-1.f, 1.f}) {
                        cord(Steel, {k * .86f, 1.2f, l * .84f}, {k * .37f, 3.12f, l * .38f}, .143f);
                        cyl(Sun, {k * .72f, 1.5f, l * .71f}, .26f, .26f);
                    }
                box(Ink, {0, 3.12f, 0}, {1.99f, .26f, 1.99f});
                box(b.on ? Glow : Amber, {0, 2.93f, .74f}, {.72f, .12f, .07f});
            } else if (b.type == B::Propeller) {
                box(Steel, {0, .102f, 0}, {1.98f, .204f, 1.98f});
                cyl(Ink, {0, .27f, 0}, 1.32f, .28f);
                // Keep the mounting plate fixed. The rotor mast clears the
                // highest control deck within this rotor's sweep.
                auto plate = frame;
                float mast = (route||previewModel)?0.f:y.rotorMast(i, assemblies);
                if (mast > .01f) {
                    cyl(Alloy, {0, .36f + mast * .5f, 0}, .47f, mast + .08f);
                    cyl(Ink, {0, .34f + mast * .27f, 0}, .68f, mast * .54f);
                    cyl(Sun, {0, .34f + mast * .54f, 0}, .71f, .1f);
                    frame = plate * M::pose(up * mast);
                }
                cyl(m, {0, .52f, 0}, .95f, .38f);
                cyl(Ivory, {0, .73f, 0}, .43f, .136f);
                auto root = frame;
                for (int j = 0; j < 3; j++) {
                    frame = root * M::pose({}, Q::axis(up, j * tau / 3 + b.spin));
                    box(Grey, {.67f, .48f, 0}, {1.05f, .2f, .27f});
                    box(Ink, {2.93f, .47f, .05f}, {3.91f, .11f, .52f}, {8, 0, 0});
                    box(Ivory, {4.24f, .466f, .05f}, {.17f, .13f, .55f}, {8, 0, 0});
                    box(Sun, {4.91f, .47f, .05f}, {.43f, .13f, .54f}, {8, 0, 0});
                    cyl(Alloy, {.76f, .626f, 0}, .18f, .12f);
                }
                frame = plate;
            } else if (B::opening(b.type)) {
                bool door=b.type==B::Door||b.type==B::WoodDoor;
                float bottom=door?0.f:.83f;
                float top=h-.26f, thick=top-bottom;
                box(m,{0,h-.13f,0},{3.99f,.26f,.99f});
                if (!door) {
                    box(m,{0,bottom*.5f,0},{3.99f,bottom,.98f});
                    box(Ivory,{0,bottom,0},{3.85f,.11f,1.05f});
                }
                float slide=1.73f*b.aperture, width=1.73f-slide;
                for (float sign : {-1.f,1.f}) {
                    box(m,{sign*1.865f,top*.5f,0},{.27f,top,.985f});
                    box(Ink,{sign*1.723f,bottom+thick*.5f,0},{.065f,thick,.61f});
                    box(b.open?Glow:Amber,{sign*1.865f,bottom+thick*.5f,0},{.125f,.27f,1.01f});
                    if (width>.012f) {
                        float x=sign*(slide+width*.5f), yPanel=bottom+thick*.5f;
                        box(door?DarkBlue:Glass,{x,yPanel,0},{width,thick,.3f});
                        for (int j : {-1,0,1})
                            box(door?m:Grey,{x,yPanel+j*thick*.32f,0},
                                {width*.89f,thick*(door?.28f:.024f),.344f});
                        box(Steel,{sign*(slide+.036f),yPanel,0},{.075f,thick,.42f});
                        if (width>.48f)
                            box(Sun,{sign*(slide+.25f),yPanel-.12f,0},{.12f,door?.52f:.24f,.53f});
                    }
                }
                box(b.open?Glow:Amber,{0,h-.125f,0},{.76f,.067f,1.02f});
            } else if (B::floorKind(b.type)) {
                // Solid, bevelled edge bands distinguish single and double courses.
                box(m, {0,h*.5f,0}, {a-.026f,h-.028f,d-.026f});
                if (h > 1.f) box(Ink, {0,.75f,0}, {a-.017f,.046f,d-.017f});
                for (float end : {-1.f,1.f}) {
                    box(Grey,{0,h-.14f,end*(d*.5f-.019f)},{a-.11f,.078f,.03f});
                    box(Grey,{end*(a*.5f-.019f),h-.14f,0},{.03f,.078f,d-.11f});
                }
            } else if (B::wallKind(b.type)) {
                // Shallow mortar lines keep one panel a single replaceable part.
                box(m, {0, h*.5f, 0}, {a-.018f, h-.018f, d-.018f});
                int courses = int(roundf(h / .75f));
                for (float sign : {-1.f,1.f}) {
                    float z = sign * (d*.5f-.006f);
                    for (int row=0; row<courses; ++row) {
                        if (row) box(Steel, {0,.75f*row,z}, {a-.022f,.033f,.012f});
                        for (int x = row%2 ? 1 : 2; x < s.w; x+=2)
                            box(Steel, {x-a*.5f,.375f+.75f*row,z}, {.032f,.738f,.012f});
                    }
                }
            } else if (b.type == B::MachineGun) {
                M stand = frame;
                box(m, {0,.21f,0}, {1.96f,.4f,1.96f});
                box(Ink, {0,.46f,0}, {1.74f,.16f,1.74f});
                cyl(Grey, {0,.65f,0}, 1.6f,.24f);
                cyl(b.on ? Glow : Orange, {0,.8f,0}, 1.38f,.09f);
                cyl(Ink, {0,1.12f,0}, 1.12f,.6f);
                bool tracking = !previewModel && y.mountAiming() && y.poweredMount(i);
                frame = tracking ? M::pose(B::mountPivot(b), B::mountRotation(w))
                                 : stand * M::pose(up * B::mountHeight);
                for (float side : {-1.f, 1.f}) {
                    box(m, {side*.59f,-.24f,0}, {.17f,.87f,.7f});
                    cyl(Alloy, {side*.71f,-.07f,0}, .36f,.12f,{0,0,90});
                }
                box(Rubber,{.72f,-.17f,.08f},{.48f,.73f,.95f});
                box(m,{.73f,.2f,.08f},{.5f,.1f,.98f});
                for (int k=0;k<4;++k) box(Amber,{.8f,.29f,.38f-.18f*k},{.2f,.09f,.1f});
                float kick = tracking ? .028f*y.mountDelay : 0;
                frame = frame * M::pose({0,0,kick});
                box(Ink,{0,0,.03f},{.93f,.64f,1.65f});
                box(m,{0,.29f,.03f},{.82f,.14f,1.41f});
                box(b.on ? Glow : Amber,{0,.02f,.87f},{.5f,.1f,.05f});
                for (float side : {-1.f,1.f}) {
                    box(Grey,{side*.21f,0,-1.43f},{.29f,.31f,1.61f});
                    for (int n=0;n<4;++n)
                        box(Ink,{side*.21f,0,-.9f-.21f*n},{.35f,.39f,.105f});
                    box(Rubber,{side*.21f,0,-2.14f},{.36f,.4f,.4f});
                    box(Orange,{side*.21f,0,-2.28f},{.38f,.42f,.075f});
                    if (tracking && y.mountDelay >= B::mountInterval-1)
                        box(y.mountDelay == B::mountInterval ? Bright : Amber,{side*.21f,0,-2.51f},{.21f,.21f,.47f});
                }
                frame = stand;
            } else if (b.type == B::Chair) {
                box(Ink,{0,.16f,0},{1.8f,.28f,1.58f});
                box(m,{0,.34f,.04f},{1.66f,.17f,1.46f});
                box(DarkBlue,{0,.47f,0},{1.42f,.2f,1.28f});
                box(m,{0,1.f,.72f},{1.58f,1.24f,.25f},{7,0,0});
                box(DarkBlue,{0,1.04f,.56f},{1.28f,1.07f,.22f},{7,0,0});
                box(Ivory,{0,1.45f,.46f},{.94f,.23f,.18f},{7,0,0});
                for(float sign:{-1.f,1.f}){
                    box(Steel,{sign*.83f,.55f,.09f},{.15f,.66f,.69f});
                    box(m,{sign*.83f,.88f,.06f},{.23f,.14f,1.21f});
                    box(Sun,{sign*.83f,.9f,-.525f},{.21f,.095f,.09f});
                    box(Ink,{sign*.57f,.92f,.431f},{.082f,.88f,.048f},{7,0,sign*9});
                }
                box(Ivory,{0,1.26f,.89f},{.84f,.1f,.045f});
                box(Ivory,{0,1.05f,.86f},{.56f,.1f,.045f});
            } else if (b.type == B::Control) {
                box(m, {0, .2f, 0}, {1.96f, .36f, 1.96f});
                box(Rubber, {0, .45f, .16f}, {1.41f, .27f, 1.16f});
                box(Ink, {0, .98f, .76f}, {1.37f, 1.23f, .27f}, {8, 0, 0});
                box(m, {0, 1.42f, .87f}, {1.17f, .48f, .26f}, {8, 0, 0});
                for (float k : {-1.f, 1.f}) {
                    box(m, {k * .856f, .625f, .04f}, {.22f, .69f, 1.63f});
                    box(Steel, {k * .856f, 1, .02f}, {.27f, .13f, 1.52f});
                }
                box(Steel, {0, .77f, -.82f}, {1.67f, 1.09f, .32f});
                box(b.on ? Glow : Amber, {0, 1.18f, -.62f}, {.67f, .15f, .068f});
                auto dash=frame;
                frame=dash*y.steeringPose(i);
                hoop(Ink, {}, .74f);
                box(Alloy, {}, {.685f, .065f, .058f});
                box(Steel, {0,0,.165f}, {.06f,.062f,.34f});
                cyl(Ink,{},.21f,.11f);
                cyl(b.on?Mint:Orange,{0,.063f,0},.11f,.024f);
                box(Sun,{0,0,-.347f},{.094f,.055f,.063f});
                frame=dash;
                if (i == y.standingSeat && y.onSeat(w.player)) {
                    // Fold-out step matches the top of the seat collision box.
                    box(Steel, {0, h - .07f, 0}, {1.97f, .14f, 1.97f});
                    for (float sign : {-1.f, 1.f}) {
                        box(Sun, {sign * .9f, h + .004f, 0}, {.09f, .008f, 1.92f});
                        box(Ink, {sign * .84f, 1.28f, .02f}, {.12f, .56f, 1.24f});
                    }
                }
            } else if (b.type == B::Fusion) {
                // A suspended core and counter-rotating rings signal actual output.
                int core = b.on ? Glow : b.oil > 0 ? Mint : Glass;
                float phase = b.on ? fmodf(w.frame*3.f,360.f) : 0;
                V hub{0,1.17f,0};
                box(Ink,{0,.19f,0},{1.98f,.38f,1.98f});
                box(m,{0,.38f,0},{1.93f,.15f,1.93f});
                box(Ink,{0,2.04f,0},{1.94f,.2f,1.94f});
                box(m,{0,2.2f,0},{1.99f,.19f,1.99f});
                cyl(Steel,{0,2.308f,0},1.33f,.08f);
                cyl(core,{0,2.355f,0},.92f,.045f);
                cyl(Ink,{0,.5f,0},1.25f,.13f);
                cyl(core,{0,.576f,0},.77f,.036f);
                for(float k : {-1.f,1.f}) {
                    for (float j : {-1.f,1.f}) {
                        V strut{k*.83f,1.18f,j*.83f};
                        box(Steel,strut,{.24f,1.59f,.24f});
                        box(m,strut,{.29f,.91f,.28f});
                        box(core,strut+V{0,0,j*.147f},{.12f,.68f,.025f});
                    }
                    box(Glass,{0,.19f,k*.996f},{1.41f,.245f,.035f});
                    for (int n=0; n<8; ++n)
                        box(b.oil>15*n ? Leaf : Steel,{(n-3.5f)*.16f,.19f,k*1.025f},{.119f,.137f,.037f});
                }
                hoop(b.on ? Glow : Alloy,hub,1.41f,{52,phase,18});
                hoop(b.on ? Bright : m,hub,1.26f,{-52,-phase,9});
                hoop(m,hub,1.54f,{0,0,-16});
                prim(2,core,hub,one*(b.on ? .67f+.055f*sinf(w.frame*.36f) : .56f));
                if (b.on) prim(2,Bright,hub+Q::axis(up,phase*rad)*right*.61f,one*.15f);
            } else if (b.type == B::Uranium) {
                cyl(Ink,{0,.63f,0},.91f,1.2f);
                cyl(m,{0,.635f,0},.934f,.88f);
                for(float y0 : {.1f,1.15f}) {
                    cyl(Steel,{0,y0,0},.98f,.165f);
                    cyl(Leaf,{0,y0+.109f,0},.97f,.057f);
                }
                box(Rubber,{0,1.288f,0},{.58f,.14f,.22f});
                for (float k : {-1.f,1.f}) {
                    box(Ink,{0,.64f,k*.45f},{.62f,.63f,.065f});
                    box(Leaf,{0,.64f,k*.49f},{.53f,.54f,.023f});
                    for (float angle : {0.f,120.f,240.f}) {
                        V center = V{0,.64f,k*.51f}+Q::axis({0,0,1},angle*rad)*up*.158f;
                        box(Ink,center,{.172f,.133f,.024f},{0,0,angle});
                    }
                    cyl(Ink,{0,.64f,k*.515f},.097f,.03f,{90,0,0});
                }
            } else if (b.type == B::Solar) {
                box(Ink, {0, .18f, 0}, {3.85f, .29f, 1.84f});
                for (float k : {-1.f, 1.f})
                    box(Grey, {k * 1.38f, .4f, 0}, {.19f, .59f, 1.52f});
                auto f = frame;
                frame = frame * M::pose({0, .63f, 0}, Q::axis(right, 11 * rad));
                box(Alloy, {0, 0, 0}, {3.98f, .13f, 1.97f});
                for (int j = 0; j < 8; j++)
                    for (int k = 0; k < 4; k++)
                        box((k + j) % 3 ? DarkBlue : Blue, {(j - 3.5f) * .482f, .08f, (k - 1.5f) * .47f},
                            {.46f, .04f, .448f});
                frame = f;
            } else {
                box(m, {0, h * .5f, 0}, {a - .035f, h - .034f, d - .035f});
                if (b.type == B::Post || b.type == B::Weight) {
                    for (float k : {.12f, h - .12f})
                        box(b.type == B::Post ? Steel : Ink, {0, k, 0}, {a, .185f, d});
                    for (float k : {-1.f, 1.f})
                        for (int l = -1; l <= 1; l++) {
                            box(b.type == B::Post ? Orange : Sun, {l * a * .222f, h * .5f, k * d * .49f},
                                {a * .125f, .37f, .046f}, {0, 0, -20});
                            box(b.type == B::Post ? Orange : Sun, {k * a * .49f, h * .5f, l * d * .222f},
                                {.046f, .37f, a * .125f}, {20, 0, 0});
                        }
                }
                if (b.type == B::Motor || b.type == B::Generator) {
                    box(Ink, {0, h - .12f, 0}, {1.95f, .26f, 1.95f});
                    for (int j = -3; j <= 3; j++)
                        box(Grey, {j * .245f, h + .06f, 0}, {.116f, .14f, b.type == B::Motor ? .34f : 1.29f});
                    for (float k : {-1.f, 1.f}) {
                        box(Ink, {k * .99f, h * .5f, 0}, {.065f, h * .61f, 1.47f});
                        for (int j = -2; j <= 2; j++)
                            box(Grey, {k * 1.035f, h * .5f, j * .26f}, {.05f, h * .51f, .107f});
                        cyl(Steel, {k * .56f, h * .44f, .98f}, .48f, .24f, {90, 0, 0});
                        cyl(Ink, {k * .56f, h * .44f, 1.11f}, .349f, .055f, {90, 0, 0});
                    }
                    if (b.type == B::Generator) {
                        cyl(Red, {-.56f, h + .15f, .48f}, .54f, .2f);
                        box(Ink, {0, .44f, 1}, {.26f, .64f, .09f});
                        if (b.oil > .01f)
                            box(Amber, {0, .14f + float(b.oil) * .0025f, 1.065f}, {.17f, float(b.oil) * .005f, .05f});
                    }
                }
                if (b.type == B::Battery) {
                    box(Ink, {0, h - .113f, 0}, {2, .23f, 2});
                    for (float k : {-1.f, 1.f}) {
                        cyl(k > 0 ? Red : Grey, {k * .57f, h, 0}, .41f, .29f);
                        box(Ink, {0, .56f, k * .998f}, {1.62f, .72f, .077f});
                        for (int j = 0; j < 5; j++)
                            box(b.on && j == (w.frame / 7) % 5 ? Bright
                                : b.charge > j * 20            ? Glow
                                                               : Steel,
                                {(j - 2) * .272f, .56f, k * 1.05f}, {.191f, .48f, .046f});
                    }
                }
                if (b.type == B::Fuel) {
                    if (b.ignition) {
                        float flicker = .16f + .08f * sinf(w.frame*2.2f);
                        box(Amber, {-.25f,h+.28f,.14f}, {.31f,.43f+flicker,.33f}, {15,0,24});
                        box(Bright, {-.27f,h+.19f,.15f}, {.25f,.32f,.26f});
                    }
                    cyl(Ink, {-.27f, h, .15f}, .33f, .21f);
                    for (float k : {-1.f, 1.f}) {
                        box(Sun, {0, .6f, k * .495f}, {.7f, .15f, .046f}, {0, 0, 45});
                        box(Sun, {0, .6f, k * .495f}, {.7f, .15f, .046f}, {0, 0, -45});
                    }
                }
            }
            for (int x = 0; x < s.w; x++)
                for (int z = 0; z < s.d; z++) {
                    V p{x - (a - 1) * .5f, 0, z - (d - 1) * .5f};
                    if (s.studs) {
                        cyl(m, p + up * (h + .083f), .588f, .185f);
                        if (!B::floorKind(b.type)) cyl(m, p + up * (h + .18f), .545f, .018f);
                    }
                    if (b.type != B::Wheels && b.type!=B::Locomotive && (!B::floorKind(b.type) || lifting || cameraBelow)) {
                        cyl(Ink, p, .67f, .025f);
                        hoop(m, p - up * .018f, .72f);
                    }
                }
            if (!lifting && b.hitFrame >= 0 && w.frame >= b.hitFrame && w.frame - b.hitFrame < 13 &&
                b.lastImpulse > 12) {
                float t = (w.frame - b.hitFrame) / 13.f;
                for (int l = 0; l < 12; l++) {
                    V scatter = {sinf(l * 3.48f), cosf(l * 7.3f) * .45f + .56f, cosf(l * 3.48f)};
                    box(l % 3 ? Amber : Bright, V{0, h * .48f, 0} + scatter * (1 + t * 2.2f) - up * t * t,
                        one * (.113f * (1 - t)), {l * 23.f, t * 260, 0});
                }
            }
            if ((i == y.aim && (y.grip < 0 || y.building)) || (lifting && y.building) || danger ||
                y.source == i || i == joining) {
                int c = danger ? Hot : lifting && !y.allowed ? Hot : (y.wiring || joining==i) ? Amber : Glow;
                float gap = .045f + (danger ? .21f * (1 + sinf(w.frame * .19f)) : 0);
                for (float k : {-1.f, 1.f}) {
                    box(c, {k * (a * .5f + gap), .081f, 0}, {.042f, .064f, d + gap * 2});
                    box(c, {0, .081f, k * (d * .5f + gap)}, {a + gap * 2, .064f, .042f});
                }
                if (danger) {
                    float t = (w.frame % 48) / 48.f;
                    prim(3, Hot, {0, .08f + t * h, 0}, {a * 1.16f + .65f * t, .48f, d * 1.16f + .65f * t});
                }
            }
        }
    previewModel=failedModel=false;
    frame = {};
    for (const auto& joint : y.bonds) {
        const auto& base = y.parts[joint.a];
        if (joint.fastener!=B::Bond::Standard && (joining>=0 || y.sticky || y.item()==B::Joiner)) {
            const auto& peer=y.parts[joint.b];
            V offset=base.q().inverse()*(peer.center()-base.center()), bounds=base.half();
            V at=clamp(offset,-bounds,bounds);
            frame=place(joint.a);
            int tone=joint.fastener==B::Bond::Glue ? Glow : Amber;
            V f=B::alignedHalf(base,peer);
            for (int axis : {0,2})
                if (fabsf(fabsf(offset[axis])-bounds[axis]-f[axis])<.01f) {
                    V strip{.075f,.075f,.075f};
                    strip[2-axis]=std::min(.55f,2*std::min(bounds[2-axis],f[2-axis]));
                    at.y=std::min(2*bounds.y,offset.y+bounds.y+f.y)+.025f;
                    box(tone,at,strip);
                }
        }
        auto kind = B::coupling(base, y.parts[joint.b]);
        if (!kind) continue;
        bool wide = kind == B::SideBySide;
        frame = place(joint.a) * M::pose({}, Q::axis(up, wide ? pi * .5f : 0.f));
        float seam = wide ? base.half().x : base.half().z;
        float span = wide ? base.half().z : base.half().x;
        float h = base.spec().h;
        if(base.type==B::Starframe){
            if(wide){span=1.44f;h=1.08f;frame=frame*M::pose({-1.73f,0,0},{});}
            else span=1.94f;
        }
        box(Ink, {0, h - .08f, seam}, {span * 2, .15f, .19f});
        for (float side : {-1.f, 1.f}) {
            float x = side * (span - .96f);
            box(Steel, {x, h + .034f, seam}, {.44f, .09f, .87f});
            box(Ink, {x, h + .09f, seam}, {.33f, .047f, .58f});
            box(joint.hp < .45f ? Hot : Glow, {x, h + .12f, seam}, {.22f, .035f, .19f});
        }
    }
    frame = {};
    auto guide = [&](const B::Part& p, bool valid, bool detailed=false) {
        frame=guideAnchor();
        V e = p.half();
        int paint = valid ? Glow : Hot;
        auto anchor=frame;
        frame=frame*M::pose(p.p,p.q());
        if(p.type==B::Locomotive||B::railway(p.type)||B::machine(p.type)||B::vehicleBase(p.type)||p.type==B::Jet||p.type==B::Control||p.type==B::Chair||
           p.type==B::MachineGun||p.type==B::Rowboat||p.type==B::Bed||p.type==B::Solar){
            V q=up*(p.spec().h+.085f);
            cord(paint,q-front*.65f,q+front*.68f,.084f);
            for(float side:{-1.f,1.f})
                cord(paint,q+front*.68f,q+front*.21f+right*(side*.47f),.102f);
        }
        if(!detailed&&B::slopeBelt(p.type))box(valid?ClearMint:ClearRed,{0,1.34f,0},{1.98f,.44f,2.77f},{B::rising(p.type)?45.f:-45.f,0,0});
        else if(B::ramp(p.type))incline(valid?ClearMint:ClearRed,p.spec().h,true);
        else if(!detailed){
            p.solids([&](V off,V half){prim(4,valid?ClearMint:ClearRed,off+up*e.y,half*2.f);});
            if(p.type==B::Wheels)for(float j:{-1.f,1.f})for(float k:{-1.f,1.f})
                cyl(valid?ClearMint:ClearRed,{1.86f*j,.72f,1.88f*k},1.45f,.57f,{0,0,90});
        }
        frame=anchor;
        for (float i : {-1.f, 1.f})
            for (float j : {-1.f, 1.f}) {
                V foot = p.p + p.q() * V{i * e.x, .045f, j * e.z};
                V across = p.q() * right * (-i * std::min(.48f, e.x * .8f));
                V along = p.q() * front * (j * std::min(.48f, e.z * .8f));
                cord(paint, foot, foot + across, .046f);
                cord(paint, foot, foot + along, .046f);
                V top = foot + up * (p.spec().h - .04f);
                cord(paint, foot, top, .028f);
                cord(valid ? p.paint : Hot, top, top + across, .061f);
                cord(valid ? p.paint : Hot, top, top + along, .061f);
            }
        frame = {};
    };
    if (!w.paused) {
        if(displayPlan)guide(y.plan,y.validPlan,shaped);
        for (size_t j = 0; j < y.held.size() && j < y.placement.size(); ++j) {
            auto p = y.parts[y.held[j]];
            p.p = y.placement[j];
            p.yaw = y.placementYaw[j];
            guide(p, y.carryValid);
        }
    }
    if(!w.paused&&w.state.yes("linePanel")&&(w.state.yes("linePreview")||y.live(y.aim))){
        bool preview=w.state.yes("linePreview");
        auto& machine=preview?y.plan:y.parts[y.aim];
        frame=preview?guideAnchor()*M::pose(machine.p,machine.q()):place(y.aim);
        for(int lane=0;lane<w.state.integer("lineLanes");++lane){
            int state=w.state.integer("linePort"+std::to_string(lane));
            int hue=state==2?Glow:state==1?Amber:preview?Ivory:Hot;
            V dir=lane==1?-right:lane==2?right:front;
            V edge=dir*(machine.spec().d*.5f);
            V center=edge+up*(B::slopeBelt(machine.type)?B::outletHeight(machine.type)+.77f:machine.spec().h+.22f);
            float wave=(w.frame%54)/54.f;
            V head=center+dir*(.38f+.28f*wave);
            cord(hue,center-dir*.13f,head,.068f);
            for(float side:{-1.f,1.f})cord(hue,head,head-dir*.32f+cross(up,dir)*(.27f*side),.087f);
        }
        frame={};
    }
    if (joining>=0 && y.live(y.aim) && joining!=y.aim) {
        frame={};
        auto marker = [&](int i){
            const auto& p=y.parts[i];
            return place(i)*V{0,p.spec().h+.28f,0};
        };
        V a=marker(joining), b=marker(y.aim);
        for (int k=0;k<10;++k) cord(k<5 ? Amber : Glow,mix(a,b,k*.1f),mix(a,b,k*.1f+.065f),.059f);
        prim(2,Amber,a,one*.26f);
        prim(2,Glow,b,one*.26f);
    }
    auto cable = [&](V a, V b, int c, bool selected = false) {
        V p = a;
        for (int j = 1; j <= 12; j++) {
            float t = j / 12.f;
            V v = B::wirePoint(a, b, t);
            cord(selected ? Amber : Ink, p, v, selected ? .213f : .105f);
            cord(selected ? Bright : c, p + up * .03f, v + up * .03f, selected ? .138f : .082f);
            if (j == 2 || j == 10) prim(2, Ink, v, one * .15f);
            p = v;
        }
    };
    // An arcing lead between wings can run directly across the flight reticle.
    // Keep the harness visible when the pilot gets out to work on the craft.
    const bool internalWires = y.live(y.driver) && (w.state.yes("jetFlight")||w.state.yes("submarine"));
    for (int i = 0; i < int(y.wires.size()); i++) {
        auto e = y.wires[i];
        // The deck harness runs below the planks. Reveal its arcs when rewiring.
        if(!y.wiring&&y.source<0&&assemblies.same(e.a,e.b)&&sailGroups[assemblies.find(e.a)])continue;
        if (y.mountAiming() && (assemblies.same(y.driver, e.a) || assemblies.same(y.driver, e.b))) continue;
        if (internalWires && assemblies.same(y.driver,e.a) && assemblies.same(y.driver,e.b)) continue;
        cable(jack(e.a), jack(e.b), y.parts[e.a].on || y.parts[e.b].on ? Glow : Orange, i == y.wireAim);
    }
    if (y.source >= 0 && y.aim != y.source && !w.state.yes("wireLinked"))
        cable(jack(y.source), y.portAimed() ? jack(y.aim) : y.point, Glow);
    if (y.aimThrow && !y.trajectory.empty()) {
        auto& t = y.trajectory;
        for (size_t j = 1; j < t.size(); j++) {
            float r = j == t.size() - 1 ? .15f : .105f + .025f * sinf(w.frame * .22f - j);
            prim(2, j % 3 == 0 ? Bright : Glow, t[j], one * r);
            if (j % 2) cord(Glow, mix(t[j - 1], t[j], .23f), t[j], .037f);
        }
        V mark = y.landing;
        hoop(Amber, mark, 1.58f);
        hoop(Bright, mark, .82f);
        cyl(Amber, mark + up * .065f, .29f, .14f);
        cord(Amber, mark, mark + up * 1.5f, .05f);
        for (int j = 0; j < 4; j++) {
            auto q = Q::axis(up, j * .5f * pi);
            prim(0, Amber, mark + q * V{.92f, .02f, 0}, {.54f, .055f, .105f}, q);
        }
    }
    // One miniature per stack. Natural blocks use the same full-size maps as
    // the terrain, while manufactured goods use their inventory silhouettes.
    auto shipmentCase=[&](int k){
        int band=k==B::TerraCase?Mint:k==B::AurumCase?Sun:k==B::ViolaCase?Plum:Glow;
        box(DarkBlue,{},{2.1f,1.4f,1.55f});
        box(Alloy,{0,.67f,0},{2.16f,.21f,1.61f});
        box(Ink,{0,.41f,0},{2.15f,.12f,1.59f});
        for(float side:{-1.f,1.f}){
            box(band,{side*.79f,0,0},{.18f,1.59f,1.68f});
            box(Steel,{side*1.08f,.03f,0},{.16f,.28f,.86f});
            box(Ink,{0,-.06f,side*.8f},{.94f,.75f,.09f});
            box(band,{0,-.06f,side*.85f},{.53f,.53f,.07f},{0,0,45});
            for(int j=0;j<=k-B::TerraCase;++j)
                box(Bright,{(j-(k-B::TerraCase)*.5f)*.19f,-.52f,side*.83f},{.1f,.12f,.11f});
        }
    };
    if(!y.pickups.empty()){
        static constexpr int inks[]={Ink,DarkBlue,Steel,Alloy,Ivory,Bark,Earth,Dune,Ivory,Sun,Red,Plum,Red,Plum,Pine,Leaf,Mint,Mint,Glow,Blue,DarkBlue,Plum,Orange,Rubber};
        auto eye=y.view(w);
        for(auto& loot:y.pickups){
            V relative=loot.p-eye.eye;
            if(relative.sq()>57*57||dot(relative,eye.forward)<-.8f)continue;
            float phase=.049f*w.frame+loot.kind*2.3f;
            V p=loot.p+up*(.164f+.104f*sinf(phase));
            float scale=.264f+(loot.count>1?.039f:0);
            int k=loot.kind,t=B::smallWood(k)?int(B::Voyage::Wood):B::terrainType(k);
            if(k==B::purseKind){
                frame=M::pose(p,Q::euler({0,w.yaw+phase*24,0}),one*scale);
                prim(4,Sun,{}, {1.68f,1.68f,.38f});
                for(float side:{-1.f,1.f}){
                    prim(4,Orange,{0,0,side*.215f},{1.34f,1.34f,.09f});
                    prim(4,Sun,{0,0,side*.29f},{.81f,.81f,.12f},Q::axis(front,.7854f));
                    prim(4,Bright,{0,0,side*.373f},{.32f,.32f,.08f});
                }
            }else if(B::isShipment(k)){
                frame=M::pose(p,Q::axis(up,phase*.69f),one*scale);
                shipmentCase(k);
            }else if(t&&(t<=B::Voyage::Ice||t>=B::Voyage::CoalRock)){
                frame=M::pose(p,Q::euler({0,w.frame*1.27f+loot.kind*41.f,0}),one*scale);
                terrainBox(t,{},one*2,true);
            }else{
                frame=M::pose(p,Q::euler({0,w.yaw+sinf(phase*.66f)*33,0}),one*(scale*4.6f));
                if(k==B::Workbench){
                    frame=frame*M::pose({0,-.22f,0},Q::axis(up,phase*.44f),one*.29f);
                    for(float x:{-.78f,.78f})for(float z:{-.78f,.78f})prim(4,Bark,{x,.66f,z},{.31f,1.32f,.31f});
                    prim(4,Earth,{0,.38f,0},{1.8f,.17f,1.8f});
                    prim(4,Ink,{0,1.22f,0},{2,.19f,2});
                    prim(4,portable+terrainArt::Timber,{0,1.43f,0},{2.08f,.22f,2.08f});
                    prim(4,Orange,{0,1.44f,-1.04f},{1.95f,.21f,.05f});
                    prim(4,Steel,{-.37f,1.64f,0},{.83f,.24f,1.46f});
                    prim(4,Sun,{.5f,1.66f,-.36f},{.52f,.25f,.44f});
                }
                auto art=k==B::Workbench?string():B::pickupArt(k);
                for(size_t i=0;i+4<art.size();i+=5){
                    float a=(art[i+2]-65)*.038f,d=(art[i+3]-65)*.038f;
                    prim(4,inks[art[i+4]-65],{(art[i]-74)*.038f+a*.5f,(74-art[i+1])*.038f-d*.5f,i*.00085f},{a,d,.098f});
                }
            }
            frame={};
            if(relative.sq()<20*20){
                float sparkle=.026f+.025f*sinf(phase*2);
                V star=p+up*.29f+right*(cosf(phase)*.33f)+front*(sinf(phase)*.33f);
                prim(4,Bright,star,{sparkle,.11f,sparkle});
                prim(4,Bright,star,{.099f,sparkle,sparkle});
            }
        }
    }
    // Articulated worker. The boot follows a planted arc and the knee bends on recovery.
    bool seated = y.driver >= 0, carrying = y.grip >= 0 && !y.building, pushing = y.pushing >= 0;
    bool paddling=y.live(y.rowing);
    auto resourceModel=[&](int kind,float swing){
        if(kind==B::RepairKit)return false;
        if(kind==B::Torch){
            const float scale=y.firstPerson?.52f:.72f;
            frame=frame*M::pose({.055f,-scale*.46f,-.13f},Q::euler({-19-28*swing,0,-9}),one*scale);
            torchModel(.43f,true);
            return true;
        }
        if(kind==B::Bucket||kind==B::WaterPail||kind==B::OilPail){
            // The glove grasps a side handle, leaving the opening visible.
            float sway=4.f*sinf(y.walk)*y.runBlend;
            float tilt=y.firstPerson?9.f:-6.f;
            frame=frame*M::pose({-.026f,.115f,-.36f},Q::euler({tilt-21.f*swing,0,sway-8.f}),one*(y.firstPerson?.78f:1.f));
            box(Steel,{0,-.14f,0},{.48f,.09f,.48f});
            for(float sign:{-1.f,1.f}){
                box(Grey,{sign*.22f,.06f,0},{.052f,.37f,.46f});
                box(Alloy,{sign*.23f,.24f,0},{.067f,.057f,.5f});
                box(Steel,{0,.06f,sign*.22f},{.43f,.37f,.052f});
                box(Alloy,{0,.24f,sign*.23f},{.5f,.057f,.067f});
                box(Grey,{sign*.14f,.06f,.299f},{.049f,.064f,.16f});
            }
            box(Ink,{0,.06f,.37f},{.32f,.075f,.07f});
            if(kind!=B::Bucket){
                bool water=kind==B::WaterPail;
                float h=.204f+.011f*sinf(w.frame*.13f);
                box(water?Blue:Ink,{0,.139f,.249f},{.398f,.081f,.013f});
                box(water?Blue:Rubber,{0,h,0},{.4f,.036f,.4f});
                box(water?Foam:Grey,{-.075f,h+.02f,-.079f},{.13f,.01f,.035f});
                box(water?Shallows:Ink,{.087f,h+.02f,.071f},{.079f,.01f,.053f});
            }
            return true;
        }
        int g=B::toolGroup(kind);
        if(g>=0){
            static constexpr int faces[]={Earth,Stone,Alloy,Sun,Mint};
            static constexpr int edges[]={Dune,Grey,White,Ivory,Foam};
            static constexpr int sockets[]={Bark,Ink,Steel,Earth,DarkBlue};
            int grade=(kind-B::WoodPick)%5,mat=faces[grade],edge=edges[grade],rim=sockets[grade];
            float yaw=g==1?-16.f:27.f;
            float pitch=-17.f-(g==1?89.f:71.f)*swing;
            frame=frame*M::pose({0,0,-.085f},Q::euler({pitch,yaw*(1-.86f*swing),-6.f}),one*(y.firstPerson?.72f:1.f));
            box(Bark,{0,.24f,0},{.11f,1.04f,.108f});
            box(Earth,{-.05f,.38f,0},{.019f,.49f,.079f});
            box(rim,{0,-.246f,0},{.146f,.09f,.14f});
            box(mat,{0,.247f,0},{.135f,.06f,.132f});
            box(rim,{0,.611f,0},{.145f,.14f,.14f});
            if(g==0){
                box(mat,{0,.745f,0},{.184f,.18f,.55f});
                for(float sign:{-1.f,1.f}){
                    box(mat,{0,.685f,sign*.33f},{.16f,.171f,.182f},{sign*24,0,0});
                    box(edge,{0,.576f,sign*.44f},{.105f,.175f,.103f},{sign*24,0,0});
                }
                box(rim,{0,.74f,0},{.21f,.207f,.146f});
                box(edge,{-.109f,.74f,0},{.023f,.076f,.076f});
            }else if(g==1){
                box(mat,{0,.87f,0},{.422f,.403f,.088f});
                box(mat,{0,1.105f,0},{.286f,.11f,.088f});
                box(edge,{0,1.164f,0},{.251f,.057f,.072f});
                box(rim,{0,.748f,.049f},{.11f,.236f,.065f});
                for(float sign:{-1.f,1.f})box(edge,{sign*.187f,.876f,.049f},{.045f,.338f,.04f});
            }else if(g==2){
                box(mat,{0,.745f,-.076f},{.192f,.29f,.4f});
                box(mat,{0,.69f,-.312f},{.17f,.466f,.167f});
                box(edge,{0,.69f,-.421f},{.103f,.459f,.079f});
                box(rim,{0,.745f,0},{.228f,.3f,.154f});
                box(edge,{-.118f,.747f,0},{.021f,.08f,.08f});
            }else{
                box(mat,{0,.74f,-.126f},{.164f,.16f,.485f});
                box(rim,{0,.74f,0},{.19f,.184f,.154f});
                box(mat,{0,.635f,-.35f},{.365f,.247f,.113f});
                box(edge,{0,.495f,-.35f},{.38f,.065f,.086f});
            }
            return true;
        }
        if(B::isShipment(kind)){
            frame=frame*M::pose({0,.14f,-.31f},Q::axis(up,-.3f),one*.34f);
            shipmentCase(kind);
            return true;
        }
        if(!B::isResource(kind))return false;
        static constexpr int hues[]={Ink,DarkBlue,Steel,Alloy,Ivory,Bark,Earth,Dune,Ivory,Sun,Red,Plum,Red,Plum,Pine,Leaf,Mint,Mint,Glow,Blue,DarkBlue,Plum,Orange,Rubber};
        auto art=B::sprite(kind);
        for(size_t i=0;i+4<art.size();i+=5){
            float a=(art[i+2]-65)*.034f,d=(art[i+3]-65)*.034f;
            box(hues[art[i+4]-65],{(art[i]-74)*.034f+a*.5f,.2f-(art[i+1]-74)*.034f-d*.5f,-.24f+i*.0006f},{a,d,.113f});
        }
        return true;
    };
#include "block_peers_draw.inl"
#include "block_combat_draw.inl"
    // Draw the driver's forearms in the same physical seat frame as the rim.
    // Do not render the inside of the avatar's head or backpack.
    if(y.firstPerson&&seated&&!y.dragon.phase&&!y.tale.scene){
        if(!y.passenger()){
            const auto seat=place(y.driver),wheel=y.steeringPose(y.driver);
            for(float k:{-1.f,1.f}){
                frame=seat;
                V wrist=wheel*V{k*.342f,.025f,-.042f};
                V elbow{k*.575f,1.07f,.04f};
                cord(DarkBlue,elbow,wrist,.178f);
                cord(Orange,mix(elbow,wrist,.63f),mix(elbow,wrist,.82f),.197f);
                frame=seat*wheel*M::pose({k*.342f,.025f,-.042f});
                box(Rubber,{},{.16f,.16f,.206f});
                box(Steel,{0,.079f,0},{.131f,.031f,.134f});
                box(Ink,{-k*.087f,.018f,-.051f},{.059f,.093f,.10f});
            }
        }
        return;
    }
    // Tuck hand tools inwards in the close shoulder view to keep the
    // crosshair visible while building inside a room.
    float tightView = smooth((1.92f-dot(fromHead,camera.horizontal))/.54f);
    bool screwdriver=y.item()==B::Joiner && !y.building && !y.wiring;
    bool hammer = (y.item() == B::RepairKit || y.item() == B::Hammer || y.building || (y.swing > 0&&!y.bare())) && !y.wiring && !screwdriver;
    bool bat = (y.item() == B::Bat || y.batFrames > 0) && !y.wiring;
    float low = seated ? 0 : y.crouch, slide=seated?0:y.skid;
    float rush=seated?0:y.sprintBlend;
    float airborne = seated || paddling || y.swimming ? 0.f : y.airPose;
    float cushion = seated || paddling || y.swimming ? 0.f : y.impactBend*(1-low);
    float tuck = airborne * smooth((w.player.velocity.y+7.f)/12.f);
    float gait = seated ? 0 : y.runBlend*(1-slide)*(1-airborne);
    float phase = y.walk, stride = sinf(phase) * gait;
    float bob = seated ? -.68f : fabsf(stride) * (.105f+.069f*rush)-.045f*rush-.51f*low-.16f*slide;
    float swing = y.swing / 23.f, batTime = 1 - y.batFrames / 25.f;
    float strike = bat ? sinf(pi * sat(batTime)) : 0;
    float release = y.throwFrames / 17.f;
    float lean = pushing ? -22.f : seated ? 0.f : carrying ? -3.f : -gait * 12.f - 6 * strike - rush*(8.f+4.f*cosf(2*phase))-low*23.f+slide*62.f;
    auto root = M::pose(w.player.feet+up*y.terraceOffset, Q::axis(up, w.yaw * rad));
    float jab=y.pairedHands()&&y.combo&&!carrying&&!seated&&!y.swimming?
        y.handDrive(1)-y.handDrive(-1):0.f;
    float guard=y.pairedHands()&&!carrying&&!seated?sat(y.combo*.16f):0.f;
    float toolDrive=B::toolGroup(y.item())>=0&&!carrying&&!seated&&!y.swimming&&!paddling&&!pushing?y.handDrive(1):0.f;
    float flinch=y.pain()*sinf(y.painTicks*.51f);
    lean+=flinch*7-10*toolDrive-7*fabsf(jab)-cushion*21.f-tuck*9.f+airborne*3.f;
    bob-=cushion*.34f+tuck*.08f;
    if(y.swimming){bob=.045f*sinf(w.frame*.21f);lean=-51.f;}
    if(paddling){bob=-.68f;lean=y.hasPaddle()?8.f*sinf(w.frame*.09f):0.f;root=place(y.rowing)*M::pose({0,.94f,0},{});}
    else if (seated) root = place(y.driver) * M::pose({0, .46f, 0}, {});
    else if (y.onTop(w.player, y.standingBlock)) {
        const auto& deck = y.parts[y.standingBlock];
        root = place(y.standingBlock) * M::pose(deck.q().inverse() * (w.player.feet - deck.p),
                                                Q::axis(up, (w.yaw - deck.yaw) * rad));
    }
    frame = root;
    auto link = [&](int m, V a, V b, float width, float depth) {
        V u = (b - a).unit(), axis = cross(up, u);
        auto q = Q::axis(axis.sq() < 1e-7f ? right : axis.unit(), acosf(std::clamp(u.y, -1.f, 1.f)));
        prim(0, m, (a + b) * .5f, {width, (b - a).len() + .1f, depth}, q);
    };
    for (float k : {-1.f, 1.f}) {
        float step = k * stride, recover = std::max(0.f, k * cosf(phase)) * gait;
        // Positive cosine is swing, negative cosine is stance. A planted boot
        // travels opposite the worker in local space, including when backing up.
        V hip{k * .232f, .975f + bob, y.gaitDir.z * step * .067f};
        V foot{k * .25f + y.gaitDir.x * step * .32f, .178f + (.46f+.175f*rush-.24f*low) * recover,
               y.gaitDir.z * ((.68f+.13f*rush)*step - (.11f+.23f*rush)*recover)};
        hip.z+=low*.15f;
        foot.z+=low*k*.25f;
        V knee = mix(hip, foot, .48f) + V{0, .075f * recover, -.09f - .28f * recover-.39f*low};
        float leading = k*y.leadFoot;
        foot.y += .07f*airborne + tuck*(.28f+.11f*leading);
        foot.z += leading*(-.16f*airborne-.22f*tuck);
        knee.y += .11f*tuck*(leading+1.f);
        knee.z -= .37f*cushion + .14f*airborne + tuck*(.18f+.12f*leading);
        V skidDir=Q::axis(up,-w.yaw*rad)*y.slideDir;
        if(slide>0){
            V sideways=cross(skidDir,up);
            knee=mix(knee,skidDir*.55f+sideways*(k*.32f)+up*(k>0?.57f:.28f),slide);
            foot=mix(foot,skidDir*(k>0?.89f:1.24f)+sideways*(k*.32f)+up*.235f,slide);
        }
        if(y.swimming){
            float kick=k*sinf(w.frame*.17f);
            knee={k*.27f,.87f+.11f*kick,.43f};
            foot={k*.29f,.74f+.22f*kick,1.02f};
        }
        if (seated||paddling) {
            knee = {k * .26f, .30f, -.53f};
            foot = {k * .26f, -.09f, -.66f};
        }
        link(DarkBlue, hip, knee, .406f, .414f);
        link(Blue, knee, foot, .37f, .344f);
        box(Ink, knee + front * .17f, {.375f, .277f, .15f}, {-16 * recover, 0, 0});
        box(Sun, mix(foot, knee, .32f), {.39f, .071f, .386f});
        auto boot = frame;
        frame = root * M::pose(foot, Q::axis(right, -recover * (.69f+.37f*rush)+slide*.88f-tuck*(.36f-.29f*leading)));
        box(Ink, {0, 0, -.081f}, {.455f, .271f, .646f});
        box(Rubber, {0, -.123f, -.084f}, {.463f, .098f, .677f});
        box(Steel, {0, .035f, -.278f}, {.44f, .177f, .257f});
        frame = boot;
    }
    frame = root *
            M::pose({(.043f+.046f*rush) * stride, .96f + bob, .15f*low},
                    Q::euler({lean, stride * (9+6*rush) + strike * (batTime < .36f ? -19.f : 28.f)+jab*24+toolDrive*16,
                              y.swimming?13.f*cosf(w.frame*.105f):-stride*(3+4*rush)+slide*7-jab*5+flinch*4})) *
            M::pose({0, -.96f, 0}, {});
    box(DarkBlue,{0,1.405f,0},{1,.99f,.675f});
    box(Orange,{0,1.79f,0},{1.04f,.24f,.7f});
    box(White,{0,1.64f,0},{1.03f,.063f,.708f});
    box(Ink,{0,1.025f,0},{1.04f,.155f,.71f});
    box(Alloy,{0,1.026f,-.361f},{.24f,.13f,.035f});
    for(float s:{-1.f,1.f}){
        box(Steel,{s*.349f,1.25f,-.338f},{.205f,.18f,.075f});
        box(Orange,{s*.349f,1.32f,-.382f},{.196f,.038f,.016f});
        cord(Ink,{s*.33f,1.91f,-.379f},{0,1.54f,-.39f},.036f);
    }
    if(y.voyage.active&&y.tale.total()<300){
        for(float sign:{-1.f,1.f})box(Red,{sign*.069f,1.502f,-.401f},{.101f,.131f,.075f},{0,0,sign*18});
    }else{
    box(Red,{0,1.41f,-.401f},{.231f,.338f,.075f});
    for(float s:{-1.f,1.f})for(int j=-1;j<=1;++j)cyl(Red,{s*.054f,1.41f+j*.104f,-.46f},.078f,.054f,{90,0,0});
    }
    box(Ink,{0,1.497f,.393f},{.79f,.787f,.24f});
    box(Steel,{0,1.504f,.455f},{.691f,.708f,.229f});
    box(Ivory,{0,1.5f,.56f},{.566f,.54f,.067f});
    for(int j=-1;j<=1;++j)box(j==-1?Glow:Ink,{0,1.5f+.14f*j,.60f},{.421f,.073f,.025f});
    if(int tier=y.armor.tier){
        int tone=y.armor.charge<=0?Grey:tier==1?Orange:tier==2?Ivory:tier==3?Sun:Glow;
        for(float sign:{-1.f,1.f}){
            box(tone,{sign*.40f,1.715f,0},{.18f,.35f,.91f});
            box(Ink,{sign*.326f,1.4f,-.403f},{.166f,.38f,.106f});
            box(tone,{sign*.365f,1.5f,.55f},{.137f,.73f,.154f});
        }
        box(Ink,{0,1.48f,.63f},{.596f,.335f,.049f});
        for(int j=0;j<tier;++j)box(tone,{(j-(tier-1)*.5f)*.133f,1.48f,.66f},{.089f,.218f,.042f});
    }
    auto torso=frame;
    box(Skin,{0,1.94f,0},{.38f,.24f,.39f});
    frame=frame*M::pose({0,2.235f,0},Q::axis(right,(w.pitch*.42f+(y.swimming?36.f:0))*rad),one*.82f);
    box(Skin,{},{.9f,.83f,.81f});
    box(Ink,{0,.373f,.022f},{.99f,.242f,.907f});
    box(Ink,{0,.114f,.339f},{.939f,.493f,.235f});
    box(Ink,{.225f,.258f,-.39f},{.45f,.19f,.134f},{0,0,-12});
    box(Earth,{0,-.267f,-.404f},{.254f,.038f,.044f});
    box(Skin,{0,-.113f,-.427f},{.102f,.119f,.063f});
    for(float s:{-1.f,1.f}){
        box(Ink,{s*.2f,-.022f,-.41f},{.09f,.127f,.042f});
        box(White,{s*.182f,.008f,-.434f},{.031f,.035f,.01f});
        box(Ink,{s*.201f,.103f,-.405f},{.201f,.044f,.041f},{0,0,7*s});
        box(Grey,{s*.432f,.141f,-.061f},{.091f,.31f,.58f});
        box(Skin,{s*.464f,-.061f,0},{.1f,.202f,.24f});
        box(Earth,{s*.327f,-.343f,-.398f},{.19f,.1f,.042f});
    }
    for (float k : {-1.f, 1.f}) {
        frame = torso;
        box(Orange,{k*.572f,1.75f,0},{.31f,.265f,.445f});
        V shoulder = torso * V{k * .598f, 1.713f, 0};
        float frontSwing = k * stride * y.gaitDir.z;
        V hand{k * .725f, .988f + bob + .31f * gait + .22f * fabsf(frontSwing), -.28f - .68f * frontSwing};
        float pound = sinf(swing * pi);
        if (seated)
            hand = y.passenger()?V{k*.54f,.52f,-.33f}:
                    y.steeringPose(y.driver)*V{k*.342f,.025f,-.042f}-up*.46f;
        else if (pushing)
            hand = {k * .49f, 1.12f + bob * .27f, -.78f};
        else if (carrying)
            hand = {k * .454f, 1.33f + (y.aimThrow ? .22f : 0) + bob * .86f, -.955f};
        else if (release > 0)
            hand = {k * .63f, 1.04f + release * .78f, -.2f - release * .83f};
        else if (y.armed()) {
            float lift = y.loading ? .36f * sinf(pi * y.loading / B::guns[y.gun].reload) : 0;
            hand = k > 0 ? V{.75f,1.68f-lift,-.62f} : V{.34f,1.79f-lift,-1.12f};
        }
        else if (k > 0 && (hammer || screwdriver))
            hand = {.87f + .15f * pound, 1.36f + bob + .43f * pound, -.61f - .18f * frontSwing - .29f * pound};
        else if (k > 0 && bat)
            hand = {.92f - 1.1f * smooth((batTime - .19f) * 2.7f) * strike, 1.31f + bob + .36f * strike,
                    -.58f - .51f * strike};
        if(!seated && !carrying && !pushing) {
            if(y.armed()){
                float cycle=rush*cosf(phase*2);
                hand+=V{.065f*stride,.072f*cycle-.13f*rush-y.stanceDrop()*.8f,.11f*rush-.09f*low};
            } else {
                if (k > 0 && (hammer || bat || screwdriver)) hand.x -= .21f*tightView;
                hand.y+=rush*(.22f+.16f*frontSwing);
                hand.z-=rush*(.2f+.14f*frontSwing);
                hand=mix(hand,V{k*.75f,k>0?.72f:.29f,k>0?-.62f:.49f},slide*(1-strike));
            }
        }
        float punch=y.handDrive(k);
        if(y.bare()&&!carrying&&!seated&&!pushing){
            if(k>0&&(y.placing()||B::isResource(y.item())||y.item()==B::Apple||y.hitHand))
                hand={.67f-.4f*punch,1.46f+bob+.12f*punch-y.stanceDrop(),-.75f-punch*.94f};
            V pose{k*(.59f-.40f*punch),1.49f+bob+.22f*punch-y.stanceDrop(),-.67f-1.13f*punch+.13f*fabsf(jab)};
            hand=mix(hand,pose,guard);
            if(toolDrive>0){
                if(k>0)hand={.67f-.35f*toolDrive,1.46f+bob+.29f*sinf(pi*toolDrive)-.15f*toolDrive-y.stanceDrop(),-.75f-.58f*toolDrive};
                else hand+=V{-.08f,.24f,.19f}*toolDrive;
            }
        }
        if(!carrying&&!pushing&&!y.armed()&&!hammer&&!bat&&!screwdriver&&!guard){
            hand += V{k*(airborne*.26f+cushion*.09f), .34f*airborne+.2f*tuck,
                      k*y.leadFoot*(.18f*airborne+.32f*tuck)-.17f*cushion};
        }
        float stroke=w.frame*.105f+(k>0?pi:0);
        if(y.swimming&&!carrying){
            // Forward reach, down through the water, then elbow-led recovery.
            float pull=sinf(stroke),reach=cosf(stroke);
            hand={k*(.63f+.26f*fabsf(pull)),1.41f-.59f*pull,-.57f-1.03f*reach};
        }
        if(paddling&&!y.hasPaddle())hand={k*.59f,.56f,-.48f};
        else if(paddling){
            float stroke=w.frame*.09f;
            hand={k*.86f,.68f+.22f*cosf(stroke),-.47f+.47f*sinf(stroke)};
            V blade=hand+V{k*1.74f,-1.63f,.89f*sinf(stroke)};
            frame=root;
            link(Bark,hand,blade,.13f,.13f);
            link(Earth,mix(hand,blade,.74f),blade,.35f,.28f);
        }
        V wrist = root * hand;
        V elbow = mix(shoulder, wrist, .49f) + root.dir({k * .162f, -.17f, .247f});
        if(y.swimming&&!carrying){
            float recover=std::max(0.f,-sinf(stroke));
            elbow=mix(shoulder,wrist,.47f)+root.dir({k*(.18f+.17f*recover),.1f+.36f*recover,.19f});
        }else if(guard>0)elbow+=root.dir({k*.15f,-.16f,.13f})*(guard*(1-punch));
        if (carrying || pushing) elbow = mix(shoulder, wrist, .5f) + root.dir({k * .22f, -.23f, .02f});
        frame = {};
        link(DarkBlue, shoulder, elbow, .38f, .38f);
        link(Ivory, mix(shoulder, elbow, .69f), mix(shoulder, elbow, .74f), .398f, .396f);
        link(DarkBlue, elbow, wrist, .325f, .327f);
        link(Orange, mix(elbow, wrist, .68f), mix(elbow, wrist, .81f), .36f, .36f);
        frame = root * M::pose(hand, {});
        box(Rubber, {}, {.353f, .324f, .356f});
        box(Steel, {-k * .159f, .082f, -.064f}, {.116f, .195f, .19f});
        for (int j = -1; j <= 1; j++)
            box(Ink, {j * .097f, .085f, -.167f}, {.083f, .161f, .093f});
        if (k < 0 || seated || paddling || carrying || pushing || release > 0) continue;
        if(resourceModel(y.item(),y.handDrive(1)))continue;
        if(y.placing()||y.item()==B::Apple){
            int kind=y.item();
            if(kind==B::Apple){box(Red,{0,.11f,-.25f},{.31f,.32f,.31f});box(Pine,{.06f,.31f,-.25f},{.19f,.08f,.11f});}
            else if(B::ramp(kind)){frame=frame*M::pose({0,0,-.25f},{},one*.085f);incline(Steel,B::catalog[kind].h,false);}
            else if(B::smallWood(kind))terrainBox(B::Voyage::Wood,{0,.1f,-.25f},{.24f,.31f,.24f},true);
            else if(B::natural(kind)&&kind<=B::SnowCube){
                frame=frame*M::pose({0,.1f,-.25f},{},one*.20f);terrainBox(B::terrainType(kind),{},one*2,true);
            }
            else box(B::natural(kind)?ores[kind-B::TurfCube]:y.hammerPaint(),{0,.1f,-.25f},{.41f,.41f,.41f});
        }
        if (y.armed()) {
            bool shot=y.shotAge()<3;
            float reload=sinf(pi*y.reloadProgress());
            frame=frame*M::pose({0,0,.13f*y.recoil()},Q::euler({w.pitch+5*y.recoil()-11*rush,-4*stride,-25.f*reload-9*rush}));
            weapon(y.gun, shot);
        } else if (screwdriver) {
            frame=frame*M::pose({},Q::euler({-18.f+12.f*pound,-13,0}));
            box(Ink,{0,.17f,0},{.26f,.69f,.32f});
            box(Orange,{0,.49f,-.11f},{.47f,.43f,.83f});
            box(Steel,{0,.49f,.32f},{.386f,.357f,.17f});
            box(Glow,{0,.5f,.414f},{.18f,.09f,.025f});
            box(Rubber,{0,-.19f,.08f},{.5f,.23f,.61f});
            cyl(Ink,{0,.49f,-.62f},.303f,.24f,{90,0,0});
            box(Alloy,{0,.49f,-1.01f},{.104f,.104f,.59f},{0,0,720.f*swing});
            box(Grey,{0,.49f,-1.34f},{.086f,.14f,.11f},{0,0,720.f*swing});
        } else if (hammer) {
            float angle = -.90f + .28f * stride + 1.24f * sinf(pi * (1 - swing) * 2.f) * pound;
            frame = frame * M::pose({}, Q::axis(up, -.53f + .97f*tightView) * Q::axis(right, angle));
            cyl(Orange, {0, .35f, 0}, .15f, 1.48f);
            cyl(Ink, {0, -.15f, 0}, .185f, .57f);
            for (int j = 0; j < 4; j++)
                cyl(Grey, {0, -.19f - j * .067f, 0}, .197f, .023f);
            cyl(Sun, {0, -.444f, 0}, .216f, .074f);
            box(Steel, {0, 1.055f, 0}, {.806f, .364f, .411f});
            box(Alloy, {.42f, 1.055f, 0}, {.2f, .444f, .466f});
            box(Ink, {.534f, 1.055f, 0}, {.066f, .366f, .388f});
            for (float side : {-1.f, 1.f})
                box(Grey, {-.486f, .983f, side * .137f}, {.31f, .161f, .144f}, {0, 0, 24});
            box(Sun, {0, 1.055f, 0}, {.181f, .387f, .439f});
            box(Ink, {0, 1.263f, 0}, {.105f, .039f, .20f});
            if (y.swing > 0)
                for (int j = 0; j < 9; j++) {
                    float t = 1 - swing;
                    V p = {sinf(j * 2.4f), cosf(j * 2.4f), sinf(j * 5.71f)};
                    prim(2, Amber, V{.4f, 1.06f, 0} + p * t * .96f, one * (.13f * (1 - t) + .001f));
                }
        } else if (bat) {
            float swingAngle = std::clamp((batTime - .16f) * 3.2f, 0.f, 1.f);
            float yaw = -.68f + .98f*tightView + strike * (swingAngle * 2.85f - 1.25f);
            frame = frame * M::pose({}, Q::axis(up, yaw) * Q::axis(right, -.57f - 1.13f * strike));
            cyl(Ink, {0, .03f, 0}, .154f, .87f);
            cyl(Sun, {0, -.412f, 0}, .232f, .073f);
            for (int j = 0; j < 6; j++)
                cyl(Orange, {0, .38f + j * .096f, 0}, .166f + .025f * j, .11f);
            cyl(Skin, {0, 1.428f, 0}, .313f, 1.09f);
            cyl(Red, {0, 1.68f, 0}, .328f, .191f);
            cyl(Ivory, {0, 1.84f, 0}, .328f, .07f);
            prim(2, Skin, {0, 1.97f, 0}, {.31f, .15f, .31f});
        }
    }
}
} // namespace
