#include "blocks.hpp"
#include "client.hpp"
#include "geometry.hpp"
#include <iostream>
using namespace hn;

namespace {
J operation(const string& cmd, const string& id = "", const string& to = "") {
    return J{{"op", "block"}, {"cmd", cmd}, {"id", id}, {"to", to}};
}
void run(World& w, int n, Input keys = {}) {
    for (int j = 0; j < n; j++)
        w.tick(keys);
}
void rejected(auto action) {
    bool caught = false;
    try {
        action();
    } catch (const std::runtime_error&) {
        caught = true;
    }
    require(caught, "Invalid action was accepted");
}
void create(World& w, string id, string kind, V at, V velocity = {}) {
    auto op = operation("spawn", id);
    op["kind"] = kind;
    op["at"] = at.json();
    op["velocity"] = velocity.json();
    w.action(op);
}
void attach(World& w, string id, string to, int stud, int socket, int turn = 0) {
    w.action(operation("grab", id));
    auto a = operation("attach", to);
    a["stud"] = stud;
    a["socket"] = socket;
    a["quarter"] = turn;
    w.action(a);
}
const BlockYard::Part& piece(World& w, const string& id) {
    return w.yard->parts[w.yard->get(id)];
}
} // namespace
int main(int argc, char** argv) try {
    require(argc == 2, "Blockyard project required");
    auto root = path(argv[1]);
    auto data = readJson(root / "project.json");
    {
        // A menu click can arrive while the Windows client is waiting on a
        // poll. Keep the selection from mouse-down across the new reply.
        World w(data,root);
        Client client;client.survival=true;
        client.lastView=J{{"frame",8},{"state",J{{"bagStamp",6}}}};
        Input click;click.buttons={"LMB"};click.hover=60;client.sample(click);
        client.lastView=J{{"frame",11},{"state",J{{"bagStamp",11}}}};
        Input later;later.hover=61;client.sample(later);
        auto request=J::parse(client.request(w));
        auto& sent=request.at("input");
        require(request.integer("base")==11&&sent.integer("hover")==60&&sent.integer("bagStamp")==6,
                "Wrong inventory revision on delayed click");
        require(!J::parse(client.request(w)).at("input").has("bagStamp"),"Replayed bag click");
    }
    {
        using B=BlockYard;
        World w(data,root);
        auto action=[&](string key,int hover=-1){Input in;in.buttons={key};in.hover=hover;w.tick(in);};
        action("Story");action("K");
        auto& y=*w.yard;
        y.tale.coins=300;
        y.tale.shards[0]=3;
        y.refund(B::Plank,231);
        y.refund(B::GoldVest);
        action("Tab");action("LMB",44);
        require(y.armor.tier==3&&y.bagAt(-50,600)==45&&y.bagAt(400,600)==48,"Inventory armor and discard targets");
        action("LMB",46);action("LMB",1);
        require(y.stock[B::Plank]==221&&y.pickups.size()==1&&y.pickups[0].count==10,"Manually drop ten planks");
        action("LMB",48);
        require(y.tale.coins==300,"No accidental purse dump on disabled button");
        action("LMB",46);action("LMB",48);
        require(y.tale.coins==290&&y.pickups.back().kind==B::purseKind,"Drop ten coins");
        action("Tab");
        run(w,45);
        require(y.tale.coins==290&&y.stock[B::Plank]==221,"Owner cannot immediately pick up discarded goods");
        w.player.feet={137,6,26};
        y.hurtPlayer(w,199,B::Harm::Gunshot);
        require(y.armor.tier==0&&y.health==100&&y.tale.coins==0&&y.tale.total()==3&&y.tale.deathPlanet==0&&
                y.stock[B::Plank]==0&&y.hot[1]==B::Hands,"Death loses all inventory except the unique pendant");
        World copy(data,root,w.snapshot());auto& b=*copy.yard;
        int wood=0,cash=0,vest=0;
        for(auto& d:b.pickups){
            if(d.kind==B::Plank){wood+=d.count;require(d.count<=100,"Bounded item piles");}
            else if(d.kind==B::purseKind)cash+=d.count;
            else if(d.kind==B::GoldVest)vest+=d.count;
        }
        require(wood==231&&cash==300&&vest==1&&b.tale.deathPlanet==0&&b.tale.lastDeath.x==137,"Reload all dropped amounts and armor");
        copy.local="second";
        copy.player.feet=b.tale.lastDeath;
        run(copy,65);
        require(b.tale.coins==290&&b.stock[B::Plank]==221&&b.stock[B::GoldVest]==1,"Another actor can collect after settling");
    }
    {
        using B=BlockYard;
        World w(data,root);
        auto key=[&](const char* name,int hover=-1){Input in;in.buttons={name};in.hover=hover;w.tick(in);};
        key("Story");key("K");
        auto& y=*w.yard;
        y.refund(B::IronVest);
        key("Tab");key("LMB",1);
        require(y.armor.tier==2&&!y.stock[B::IronVest]&&y.item()==B::Hands,"Put armor on from inventory");
        key("Tab");
        y.hurtPlayer(w,26,B::Harm::Gunshot);
        require(y.health==100&&y.armor.display()==14,"Armor absorbs first hit");
        key("Tab");key("LMB",44);
        require(!y.armor.tier&&y.stock[B::IronVest]==1,"Take off one vest");
        key("LMB",44);key("Tab");
        World restored(data,root,w.snapshot());
        auto& r=*restored.yard;
        require(r.armor.tier==2&&r.armor.display()==14&&r.armor.delay>270,"No armor refill by swapping or reload");
        r.stun=0;r.hurtPlayer(restored,20,B::Harm::Gunshot);
        require(r.armor.points()==0&&fabsf(r.health-94)<.01f,"Carry excess damage into HP");
        for(int i=0;i<300;++i)r.armor.tick();
        require(r.armor.points()==0,"Armor recovery starts after five seconds");
        for(int i=0;i<481;++i)r.armor.tick();
        require(r.armor.display()==40,"Recharge to capacity");
        r.raidWave=12;
        auto guard=r.recruit(B::Gunner,{0,6,0});
        require(guard.armor.tier==4,"High rank reinforcements wear better armor");
    }
    {
        World w(data,root);
        w.player.feet = {-108,0,65};
        w.pitch = -7;
        w.yaw = 0;
        create(w,"edgeWall","wall2x1x4",{-105.4f,0,61});
        run(w,2);
        auto frame = w.frame;
        auto reach = w.yard->cameraReach;
        auto wide = w.camera();
        require(w.state.str("focus")=="edgeWall","Landscape build ray hits the edge of the wall");
        w.setViewportAspect(390.f/844);
        auto portrait = w.camera();
        require(portrait.fov>wide.fov && portrait.eye.x<wide.eye.x &&
                w.state.str("focus").empty(),"Rotate camera and build target together");
        w.setViewportAspect(0);
        require((w.camera().eye-portrait.eye).sq()<.0001f,"Ignore zero-sized viewports");
        w.setViewportAspect(844.f/390);
        require((w.camera().eye-wide.eye).sq()<.0001f && w.state.str("focus")=="edgeWall" &&
                w.frame==frame && w.yard->cameraReach==reach,"Rotation does not tick the simulation");
    }
    {
        World w(data,root);
        create(w,"carrierBase","wheels",{100,0,-90});
        create(w,"deckOne","deck",{100,1.5f,-89});
        create(w,"deckTwo","deck",{100,1.5f,-91});
        create(w,"rover","wheels",{100,2.9f,-90});
        create(w,"roverSeat","control",{100,4.4f,-91});
        create(w,"roverCell","battery",{101,4.4f,-89});
        w.action(operation("wire","roverSeat","roverCell"));
        auto original=w.yard->bonds.size();
        w.action(operation("join","deckOne","rover"));
        require(w.yard->bonds.size()==original+2,"Expected both carrier contacts");
        World copy(data,root,w.snapshot());
        copy.action(operation("separate","rover"));
        auto& y=*copy.yard;
        auto g=y.groups();
        require(y.bonds.size()==original && !g.same(y.get("rover"),y.get("carrierBase")) &&
            g.same(y.get("rover"),y.get("roverSeat")) && y.groups(true).same(y.get("roverSeat"),y.get("roverCell")),
            "Detaching cargo changed its seat, battery or wiring");
    }
    {
        using B=BlockYard;
        using S=B::Voyage;
        World w(data,root);
        auto& y=*w.yard;
        y.switchWorld(w,true);
        Input skip;skip.buttons={"K"};w.tick(skip);
        y.gun=B::Sniper;
        y.triggerGun(w);
        require(y.shotAge()==0&&y.recoil()==1&&y.ammo[B::Sniper]==4,"Shot starts a weapon-specific recoil");
        y.gun=B::Rifle;
        require(y.recoil()==0&&y.shotAge()>100&&y.cooldown>0,"Weapon swap preserves delay without replaying the flash");
        y.gun=B::Sniper;
        y.reload(w);
        require(y.reloadProgress()==0,"Reload progress begins empty");
        y.loading=B::guns[y.gun].reload/2;
        require(y.reloadProgress()>=.5f&&y.reloadProgress()<.51f,"Reload progress tracks magazine");
        y.cooldown=y.loading=0;
        y.rounds.clear();
        std::set<string> toolArt;
        for(int k=B::WoodPick;k<=B::GemHoe;++k){
            auto art=B::sprite(k);
            require(!art.empty()&&art.size()%5==0&&toolArt.insert(art).second,"Unique tool icons");
            require(!y.slotLabel(k).empty()&&y.slotLabel(k).size()<=9,"Short tool label");
            for(size_t j=0;j<art.size();j+=5){
                require(art[j]+art[j+2]-130<=18&&art[j+1]+art[j+3]-130<=18,"Tool icon bounds");
            }
        }
        require(y.slotLabel(B::RifleKit)=="블록건"&&y.slotLabel(B::WaterPail)=="물통","Hotbar nouns");
        S::Cell c{1,2,2};
        y.voyage.change(c,S::Tilled,31);
        require(B::fieldHeight(c,31,0)==6&&B::fieldHeight(c,31,1)==5&&
                B::fieldHeight(c,1,1)==4,"Crops follow each soil column");
        for(int seed:{B::Seed,B::Potato,B::Carrot}){
            y.pickups.clear();
            y.fields[c]={seed,B::ripeAge-1};
            y.harvestAt(c,true);
            require(y.pickups.empty()&&y.fields.at(c).age==B::ripeAge-1,"Hoe cannot uproot an immature crop");
            y.fields.at(c).age=B::ripeAge;
            y.harvestAt(c,true);
            require(y.fields.at(c).seed==seed&&!y.fields.at(c).age,"Same crop replanted");
            auto count=[&](int k){int n=0;for(auto& a:y.pickups)if(a.kind==k)n+=a.count;return n;};
            require(seed==B::Seed?(count(B::Wheat)==2&&count(seed)==1):count(seed)==2,"Reserve one seed from harvest");
            y.harvestAt(c);
            require(y.fields.empty()&&count(seed)==(seed==B::Seed?2:3),"Uprooting returns the remaining seed");
        }
    }
    {
        using B=BlockYard;
        World w(data,root);
        auto& y=*w.yard;
        y.switchWorld(w,true);
        Input skip;skip.buttons={"K"};w.tick(skip);
        y.mineCell(w,{1,2,2},1,front);
        require(y.pickups.size()==1&&y.pickups.front().kind==B::TurfCube,"No crops from grass");
        w.player.feet=B::castle+V{-7,0,47};w.pitch=0;
        y.voyage.pos=w.player.feet;y.voyage.stream();
        y.survivalFort(w);
        require(!y.guards.empty()&&y.lockers.size()==4,"Castle garrison");
        for(int crop:{B::Seed,B::Carrot,B::Potato}){
            bool found=false;
            for(auto& [id,stash]:y.lockers)found|=stash.contains(crop);
            require(found,"Each planting material is available in the fort");
        }
        y.tickGuards(w);
        auto& sentry=y.guards.front();
        require(sentry.shout&&y.guards.back().alert&&y.guardCall(w,1.77f).z>0,"Sentry calls for help");
        auto duration=sentry.shout;
        y.tickGuards(w);
        require(sentry.shout==duration-1,"A single alarm for this sighting");
        y.wound(w,sentry,200,{});
        int crop=y.pickups.back().kind;
        require(crop==B::Seed||crop==B::Potato||crop==B::Carrot,"Castle defender drops planting material");
        require(!sentry.shout,"Dead sentry cannot call");
    }
    {
        using B=BlockYard;
        using S=B::Voyage;
        World w(data,root);
        auto& y=*w.yard;
        y.switchWorld(w,true);
        Input skip;skip.buttons={"K"};w.tick(skip);
        auto& v=y.voyage;
        // Cut a narrow channel across the boundary of two chunks.
        for(int x=30;x<=34;++x){
            for(int z=-1;z<=1;++z){
                v.change({x,-2,z},S::Sand);
                v.change({x,-1,z},S::Sand);
            }
            v.chunks.at(S::key(x,0)).seabed[x&15]=0;
        }
        v.change({31,-1,0},S::Sand,15);
        v.change({32,-1,0},S::Sand,0x55);
        v.change({33,-1,0},S::Air);
        y.refreshWater();
        require(!y.waterAt({63.5f,-.1f,.5f}),"Sealed pockets stay dry");
        v.change({30,-1,0},S::Air);
        y.refreshWater();
        require(y.waterAt({63.5f,-.1f,.5f})&&!y.waterAt({63.5f,-1.5f,.5f}),"Water above a half slab of sand");
        require(!y.waterAt({67,-.1f,.5f}),"Water cannot cross a solid face");
        v.change({32,-1,0},S::Sand,0x33);
        y.refreshWater();
        require(y.waterAt({67,-.1f,.5f})&&y.waterAt({64.5f,-.1f,1.5f})&&!y.waterAt({64.5f,-.1f,.5f}),
                "Fill connected space past a half-width bank across a chunk boundary");
        v.change({32,-1,0},S::Sand);
        y.refreshWater();
        require(!y.waterAt({67,-.1f,.5f}),"Closing a channel refreshes wet cells");
    }
    {
        using B=BlockYard;
        using S=B::Voyage;
        World w(data,root);
        auto& y=*w.yard;
        y.switchWorld(w,true);
        Input skip;skip.buttons={"K"};w.tick(skip);
        auto& v=y.voyage;
        {
            run(w,4);
            auto& p=w.player;
            V spawn=p.feet;
            require(p.grounded,"Spawn has a floor");
            p.feet.y+=.36f;p.velocity=-up*8.f;p.grounded=false;
            y.resetStride();
            Input leap;leap.jump=true;w.tick(leap);
            require(y.jumpQueue>0&&p.velocity.y<0,"Early jump waits for ground contact");
            auto pending=y.stanceSave();
            y.resetStride();y.restoreStance(w,pending);
            run(w,4);
            require(p.velocity.y>6.f&&!y.jumpQueue,"Buffered jump survives restore and launches once");
            run(w,85,leap);
            require(p.grounded,"Holding jump cannot chain launches");
            p.feet=spawn+up*3.f;p.grounded=false;p.velocity={};
            w.tick({});w.tick(leap);
            require(p.velocity.y>7.f,"A brief grace period after leaving an edge");
            run(w,2);w.tick(leap);
            require(p.velocity.y<8.7f&&y.jumpQueue,"No second jump in flight");
            run(w,12);
            require(!y.jumpQueue&&!y.edgeGrace,"An early tap expires");
            run(w,90);
            require(p.grounded,"Landing after a big drop");
            p.feet=spawn+up*.12f;p.grounded=false;p.velocity=-up*13.f;
            y.resetStride();w.tick({});
            require(p.grounded&&y.impactBend>0&&!y.dust.empty(),"Landing compresses the knees and kicks up particles");
            run(w,40);
            require(!y.impactBend&&y.dust.empty(),"Landing feedback expires");
        }
        auto swim=[&](V at){
            w.player.feet=at;w.player.velocity={};w.player.grounded=false;w.yaw=0;w.pitch=0;
            run(w,3);require(y.swimming,"Swimmer in the river");
        };
        swim({-25.25f,-1.6f,1});w.yaw=-90;
        Input inland;inland.forward=1;run(w,83,inland);
        require(!y.swimming&&w.player.feet.x>-23.5f,"Walk from the bay across submerged sand to dry land");
        swim({63,-1.61f,6});
        require(w.immersed({63,-.25f,6})&&!w.immersed({63,.2f,6}),"Only a submerged camera gets underwater fog");
        int beaches=0;
        for(const auto& [key,chunk]:v.chunks)for(auto& rim:chunk.foamTiles){
            V axis=(rim.type<2?-front:right)*(rim.type%2?1.f:-1.f);
            V p=rim.p-up*.14f;
            require(v.seaAt(p)&&!v.seaAt(p+axis),"Foam is limited to a real shoreline");
            ++beaches;
        }
        require(beaches>0,"Shoreline strips cached in the river chunks");
        Input space;space.jump=true;w.tick(space);
        require(y.swimming&&w.player.velocity.y<5,"Space swims up in open water");
        for(int high:{0,1}){
            for(int z=-1;z>=-3;--z)for(int i=-1;i<high;++i)v.change({31,i,z},S::Sand);
            swim({63,-1.61f,.46f});
            Input walk;walk.forward=1;walk.jump=high!=0;w.tick(walk);
            require(y.shoreLaunch&&w.player.velocity.y>6,"Swimmer pushes off bank");
            walk.jump=false;run(w,47,walk);
            require(!y.swimming&&w.player.feet.z<0&&w.player.feet.y>=2*high-.02f,"Swimmer lands on top");
        }
        create(w,"skiff","rowboat",{63,0,7});
        swim({65.6f,-1.61f,7});
        Input board;board.use=true;w.tick(board);
        require(y.live(y.rowing)&&!y.swimming&&!y.hasPaddle(),"Board by hull from water without shovel");
        y.refund(B::WoodSpade);
        require(y.hasPaddle(),"Paddle available in inventory");
        run(w,2);w.tick(board);
        require(!y.live(y.rowing),"Leave rowboat");
    }
    {
        using B=BlockYard;
        using S=B::Voyage;
        World w(data,root);
        auto& y=*w.yard;
        y.switchWorld(w,true);
        Input skip;skip.buttons={"K"};w.tick(skip);
        auto& v=y.voyage;
        for(int x=-1;x<=2;++x)for(int z=-4;z<=1;++z){
            int lo=std::clamp(-2*z-1,0,6),hi=std::clamp(-2*z,0,6);
            for(int j=0;j<=3;++j){
                int m=(hi>2*j?3:0)|(hi>2*j+1?48:0)|(lo>2*j?12:0)|(lo>2*j+1?192:0);
                v.change({x,3+j,z},m?S::Sand:S::Air,m==255?0:m);
            }
        }
        auto& h=w.player;
        h.feet={1,6.01f,1.2f};h.velocity={};w.yaw=w.pitch=0;
        run(w,4);
        for(int dir:{1,-1}){
            Input go;go.forward=float(dir);
            for(int j=0;j<84;++j){
                float eye=h.feet.y+y.terraceOffset,z=h.feet.z;
                w.tick(go);
                require(h.grounded&&dir*(z-h.feet.z)>.08f,"Keep stride on narrow sand steps");
                require(fabsf(h.feet.y+y.terraceOffset-eye)<.21f,"Smooth change in eye and body height");
            }
            require(fabsf(h.feet.y-(dir>0?12:6))<.02f,"Traverse all six steps");
        }
        v.change({0,3,-1},S::Sand);
        Input go;go.forward=1;run(w,22,go);
        require(h.feet.z>0&&h.feet.y<6.1f,"Cannot walk up a two-unit wall");
        go.jump=true;w.tick(go);
        require(!h.grounded&&h.velocity.y>8,"Normal jump clears support");
    }
    {
        using B=BlockYard;
        World w(data,root);
        auto& y=*w.yard;
        w.pitch=30;
        Input menu;menu.buttons={"MMB"};w.tick(menu);
        Input pick;pick.buttons={"LMB"};pick.hover=B::cellAt(-148,97);w.tick(pick);
        require(y.shelf&&y.bagOpen&&!y.palette&&y.item()==B::Hammer,"Hammer opens full catalogue");
        std::set<int> listed;
        for(int section=1;section<B::shelfCount;++section){
            pick.hover=y.bagAt(-355+(section*142.f),593);w.tick(pick);
            for(int k:y.shelfItems(section))require(listed.insert(k).second,"Duplicate hammer item");
        }
        for(int k=0;k<B::Count;++k)require(listed.contains(k)==(k!=B::Apple&&!B::isResource(k)),"Missing buildable part");
        pick.hover=B::shelfFirst+1;w.tick(pick);
        int n=0;while(n<24&&y.bagItem(n)!=B::Ramp4)++n;
        require(n<24,"Ramps in terrain section");
        pick.hover=n;w.tick(pick);
        require(y.item()==B::Hammer&&y.selection==B::Ramp4&&!y.bagOpen&&!y.shelf,"Keep hammer on selection");
        Input roll;roll.wheel=1;w.tick(roll);
        require(y.turn==90&&y.item()==B::Hammer,"Rotate hammer preview");
        y.hot[6]=B::Beam;y.equip(6);w.tick(roll);
        require(y.activeSlot==6&&y.turn==90,"Rotate held item instead of switching slots");
        roll.wheel=-1;w.tick(roll);
        require(y.activeSlot==6&&y.turn==0,"Reverse rotation");
    }
    {
        using S=BlockYard::Voyage;
        World w(data,root);
        auto& y=*w.yard;
        auto& v=y.voyage;
        v.change({4,0,4},S::Wood);v.change({4,1,4},S::Wood);v.change({4,2,4},S::Leaves);
        v.change({5,2,4},S::Leaves);
        v.change({8,0,4},S::Rock);v.change({8,1,4},S::Rock);v.change({9,1,4},S::Rock);
        int first=y.size();
        y.mineCell(w,{4,0,4},1,front);
        y.mineCell(w,{8,0,4},1,front);
        run(w,1);
        require(v.block({4,2,4})==0&&v.block({8,1,4})==0&&v.block({9,1,4})==S::Rock,"Creative cut converts unsupported pieces only");
        require(y.size()>=first+4&&y.groups().same(first,first+1)&&!y.groups().same(first,first+3),"Creative tree bonds and loose stone");
        run(w,12);
        require(y.parts[first].p.y<1.9f,"Creative tree falls");
        w.player.feet=BlockYard::entrance;
        for(auto& m:y.fort)if(m.kind==BlockYard::Tower)m.hp=0;
        run(w,10);
        for(auto& m:y.fort)if(m.kind==BlockYard::Gate)require(m.center.y-m.half.y<6.9f,"Unanchored gate falls");
    }
    {
        using B=BlockYard;
        using Voxel=B::Voyage;
        World w(data,root);
        auto tap=[&](string name){Input in;in.buttons={name};w.tick(in);};
        auto& y=*w.yard;
        tap("Title");require(y.voyage.cover,"Landing screen");
        tap("Story");require(!y.voyage.cover&&y.voyage.panel==0,"Start from cover");
        tap("K");
        auto& v=y.voyage;
        Voxel::Cell rootCell{6,3,-2};
        require(v.block(rootCell)==Voxel::Wood,"Tree at the crash clearing");
        int oldSize=y.size();
        y.mineCell(w,rootCell,1,front);
        y.settlePlacedBlocks();
        require(!v.block({6,4,-2})&&y.size()>=oldSize+4,"The severed trunk must detach");
        bool leaves=false,wood=false;
        for(int i=oldSize;i<y.size();++i){
            leaves|=y.parts[i].type==B::LeafCube;
            wood|=y.parts[i].type==B::WoodCube;
        }
        require(wood&&leaves,"Crown and wood both fall");
        auto connected=y.groups();
        for(int i=oldSize;i<y.size();++i)
            require(connected.same(oldSize,i),"Branches and leaves stay joined to the detached trunk");
        create(w,"stoneA","rock",{5,6,8});
        create(w,"stoneB","rock",{5,8,8});
        require(!y.groups().same(y.index("stoneA"),y.index("stoneB")),"Rocks must stay independent");
        run(w,6);
        require(std::any_of(y.parts.begin()+oldSize,y.parts.end(),[](const auto& p){return p.v.y<-.1f;}),"Gravity after severing");
        run(w,82);
        auto landed=y.groups();
        for(int i=oldSize;i<y.size()-2;++i)
            require(y.live(i)&&landed.same(oldSize,i),"A one-block fall must not shatter the tree");
        World after(data,root,w.snapshot());
        require(!after.yard->voyage.block({6,4,-2}),"No regrowth after loading");
        Voxel::Cell c{0,3,3};
        v.change(c,Voxel::Sand,0x33);
        V top{.5f,9.f,6.5f},open{.5f,9.f,7.5f};
        require(y.terrainHeight(top)==8&&y.terrainHeight(open)==6,"Rectangular sand surface");
        auto a=y.terrainRay(top,-up,5),b=y.terrainRay(open,-up,5);
        require(a.type==Voxel::Sand&&b.type==Voxel::Grass&&fabsf(a.distance-1)<.002f,"Partial voxel picking");
        v.change(c,Voxel::Sand,0x07);
        v.aim=c;v.aimType=Voxel::Sand;v.aimPiece=v.pieceAt(c,{1.5f,6.5f,6.5f});
        y.mineCell(w,c,1,front);
        require(v.maskAt(c)==4&&y.pickups.back().kind==B::SandCube,"Dig one thin strip for a full-sized block");
        World terrain(data,root,w.snapshot());
        require(terrain.yard->voyage.maskAt(c)==4,"Preserve remaining geometry");
        v.change(c,Voxel::Wood,0x55);v.aimType=Voxel::Wood;v.aimPiece=v.pieceAt(c,{.5f,6.5f,6.5f});
        y.mineCell(w,c,1,front);
        require(y.pickups.back().kind==B::SmallLog,"Split wood drops a small log");
        y.refund(B::SmallLog,5);y.openBag();
        y.handGrid[0]=B::SmallLog;y.craftFromBag(w,54);
        require(y.stock[B::SmallLog]==4&&y.stock[B::Plank]==1,"One small log makes one plank");
        for(int j=0;j<4;++j)y.handGrid[j]=B::SmallLog;
        y.craftFromBag(w,54);
        require(!y.stock[B::SmallLog]&&y.stock[B::WoodCube]==1,"Four small logs make a full log");
    }
    {
        using B=BlockYard;
        World w(data,root);
        auto key=[&](const char* k){Input in;in.buttons={k};w.tick(in);};
        key("Story");key("K");
        auto& y=*w.yard;
        w.player.feet={137,6,26};run(w,2);
        require(w.state.integer("townCount")==1&&w.state.integer("jobsAvailable")==1,"Elder is the first contact");
        require(w.state.integer("villageChance")==65,"An unfinished city must not suppress new districts");
        key("Tab");key("K");key("2");
        require(!y.tale.tracking()&&y.quests.open,"Locked residents cannot be tracked");
        require(B::journalHit(0,215)==0&&B::journalHit(0,248)<0&&B::journalHit(0,630)==7,"Journal hit regions");
        Input pick;pick.buttons={"LMB"};pick.hover=240;w.tick(pick);
        require(y.tale.tracking()&&w.state.integer("trailRow")==0,"Click to pin an available resident");
        key("K");
        World pinned(data,root,w.snapshot());
        require(pinned.yard->tale.tracking()&&pinned.yard->tale.trackedPerson==0,"Restore pinned resident");
        key("K");key("1");
        require(!y.tale.tracking()&&y.tale.page==0,"Second press unpins without changing pages");
        key("1");key("K");
        key("E");key("E");key("E");
        require(w.state.integer("jobsActive")==1,"Dialogue accepts request");
        key("E");key("E");
        require(y.tale.total()==0&&y.tale.coins==0,"No payment without delivery");
        y.refund(B::Plank,4);key("E");key("E");key("E");
        require(y.tale.scene==B::FirstShard&&y.tale.total()==1&&!y.stock[B::Plank],"Deliver once and start the shard scene");
        require(y.tale.trackedTown==-1&&y.tale.trackedPerson==-1,"Handing in a pinned request removes the marker");
        key("K");key("E");key("E");
        require(y.tale.total()==1&&y.tale.coins==30&&w.state.integer("jobsAvailable")==7,"No duplicate elder reward");
        key("Tab");key("K");
        require(w.state.integer("townPage")==0,"Personal inventory links to the city's journal");
        World copy(data,root,w.snapshot());
        require(copy.yard->tale.total()==1&&copy.yard->tale.coins==30&&copy.yard->tale.page==0,"The fragment and town journal survive a reload");
        key("1");
        int pinnedId=y.tale.trackedPerson;
        require(pinnedId==1,"First available resident after the elder");
        auto& jobs=y.tale.cities[0].jobs;
        jobs[2].state=1;y.sync(w);
        require(w.state.integer("trailRow")==1&&y.tale.trackedPerson==pinnedId,"Sorting preserves identity");
        key("1");key("K");
        require(y.tale.trackedPerson==2&&w.state.yes("trailActive"),"Tracking survives journal close");
        require(y.trailPin(w,1.8f).z!=0,"Waypoint visible even behind the player");
        for(auto& job:y.tale.cities[0].jobs)job.state=2;
        y.tale.shards[0]=80;
        require(y.voyage.cityRate==65,"Collected shards no longer change district rolls");
    }
    {
        World w(data,root);
        auto key=[](string name){Input i;i.buttons={name};return i;};
        auto feet=w.player.feet;
        w.tick(key("Story"));
        for(int i=0;i<13;++i){
            require(w.state.integer("chapter")==i,"Lost comic page");
            w.tick(key("LMB"));
        }
        run(w,9*60);
        require(w.state.str("line")=="이런.. 여기가 대체 어디야..?"&&!w.state.yes("hasGuide"),"Emergence dialogue");
        run(w,22*60);
        require(w.state.yes("hasGuide")&&w.state.integer("chapter")==13,"Field guide reveal");
        run(w,BlockYard::Voyage::landingFrames-31*60+5);
        require(w.state.str("speech")=="나무..? 그래 나무부터 캐보자.","Playable dialogue");
        w.tick(key("QuestToggle"));
        require(w.state.yes("questFolded"),"Collapse the objective");
        w.tick(key("K"));
        auto before=w.frame;
        run(w,8);
        require(w.frame==before&&w.state.yes("questOpen")&&w.state.integer("questCount")==BlockYard::questCount,"Pause in the journal");
        w.tick(key("Close"));
        require(w.state.integer("chapter")==14,"Expected playable arrival");
        w.pitch=-32;
        Input hand;
        hand.fireHeld=true;
        run(w,1,hand);
        require(!w.yard->debris.empty()&&!w.yard->leftJab,"Impact chips and first punch");
        run(w,12,hand);require(w.yard->leftJab,"Left and right hands must alternate");
        run(w,82,hand);
        require(w.yard->pickups.empty(),"Grass must now take nine unassisted swings");
        run(w,3,hand);
        require(!w.yard->pickups.empty()&&!w.state.integer("inv1"),"Grass should fall before pickup");
        auto goal=w.yard->pickups.front().p;
        w.player.feet={goal.x,6.f,goal.z+1.2f};
        run(w,48);
        require(w.state.integer("inv1")==1,"No grass collected on approach");
        w.player.feet={.75f,6.f,4.25f};w.player.velocity={};
        World copy(data,root,w.snapshot());
        auto& v=copy.yard->voyage;
        require(!v.edits.empty(),"Missing terrain edits");
        auto [chunk,changes]=*v.edits.begin();
        auto index=changes.begin()->first;
        BlockYard::Voyage::Cell c{chunk.first*16+index%16,index/256+BlockYard::Voyage::base,chunk.second*16+index/16%16};
        v.pos.x=-180;v.stream();v.pos.x=.75f;v.stream();
        require(v.chunks.size()==81&&!v.block(c),"Mined block returned");
        copy.tick(key("2"));copy.tick(key("RMB"));
        require(v.block(c)==1&&!copy.yard->stock[BlockYard::TurfCube],"Block placement failed");
        copy.tick(key("Yard"));
        require(!v.active&&(copy.player.feet-feet).sq()<.001f,"Yard did not resume");
        require(copy.state.str("hotName5").empty(),"Unused slots should be blank");
        copy.tick(key("Tab"));copy.tick(key("8"));
        auto slope=key("LMB");slope.hover=7;copy.tick(slope);copy.tick(key("Tab"));
        require(copy.yard->item()==BlockYard::Ramp2,"Choose a placeable slope");
        copy.tick(key("M"));require(copy.state.yes("mapOpen"),"Expanded map");
        copy.tick(key("M"));copy.tick(key("V"));
        require(copy.state.yes("firstPerson"),"First-person yard");
        copy.tick(key("Story"));
        require(v.playing()&&v.block(c)==1,"Survival did not resume");
    }
    {
        using B=BlockYard;
        World w(data,root);
        auto tap=[&](string name,int click=-1){
            Input input;input.buttons={name};input.hover=click;w.tick(input);
        };
        auto& y=*w.yard;
        tap("Story");tap("K");
        y.refund(B::WoodCube,4);y.fullness=43;
        tap("Tab");tap("2");
        for(int i=50;i<=53;++i)tap("LMB",i);
        tap("LMB",54);
        require(y.stock[B::WoodCube]==4&&!y.stock[B::Workbench],"Logs cannot make a workbench");
        for(int i=51;i<=53;++i)tap("LMB",i);
        tap("LMB",54);
        require(y.stock[B::WoodCube]==3&&y.stock[B::Plank]==4,"Split one log into four planks");
        tap("3");
        for(int i=50;i<53;++i)tap("LMB",i);
        tap("LMB",54);
        require(y.stock[B::Plank]==4&&!y.stock[B::Workbench],"Incomplete grid spent planks");
        tap("LMB",53);tap("LMB",54);
        require(y.quests.current==3,"The bench must be placed before the next step");
        require(!y.stock[B::Plank]&&y.stock[B::Workbench]==1,"Workshop requires four planks");
        tap("Tab");tap("3");w.pitch=-24;run(w,2);tap("RMB");run(w,2);
        require(!y.stock[B::Workbench]&&y.live(y.aim)&&y.parts[y.aim].type==B::Workbench,"Place a workbench");
        tap("RMB");require(y.atBench&&y.bagOpen,"Right click workbench");
        tap("LMB",60);
        require(y.stock[B::WoodCube]==1&&y.stock[B::FloorFirst+6]==1,"Workbench crafting");
        tap("Tab");
        y.refund(B::Apple);w.yaw=90;run(w,1);
        for(int i=0;i<9;i++)if(y.hot[i]==B::Apple)y.equip(i);
        tap("RMB");
        require(!y.stock[B::Apple]&&y.fullness>67.f&&y.fullness<=68.f,"Eat an apple");
        World copy(data,root,w.snapshot());
        require(copy.yard->quests.current==4,"Placement progress saved after spending wood");
        require(copy.yard->fullness==y.fullness&&copy.yard->stock[B::FloorFirst+6]==1,"Save crafted items and food");
    }
    {
        using B=BlockYard;
        World w(data,root);
        auto tap=[&](string name,int click=-1){
            Input in;in.buttons={name};in.hover=click;w.tick(in);
        };
        tap("Story");tap("K");
        auto& y=*w.yard;
        create(w,"vault","chest",{3,6,0});
        y.aim=y.index("vault");
        y.refund(B::Coal,23);y.refund(B::IronBar,36);y.refund(B::GlassCube,3);
        y.hot[0]=B::IronBar;y.equip(0);
        y.openBag(B::Chest);
        auto& box=y.lockers["vault"];
        box[B::IronBar]=1;box[B::Coal]=4;
        require(y.bagAt(154,519)==82&&y.bagAt(354,521)==83&&y.bagAt(316,226)==84&&
            y.bagAt(-330,598)==85&&y.bagAt(313,603)==86,"Chest hit regions");
        tap("LMB",85);
        require(y.stock[B::Coal]==0&&box[B::Coal]==27&&y.stock[B::GlassCube]==3&&
            y.stock[B::IronBar]==36&&box[B::IronBar]==1,"Quick store skips selected and new supplies");
        tap("LMB",82);
        int index=0;while(index<16&&y.bagItem(index)!=B::IronBar)++index;
        tap("LMB",index);
        require(y.stock[B::IronBar]==26&&box[B::IronBar]==11,"Deposit 10");
        tap("LMB",84);tap("LMB",83);tap("LMB",60);
        require(y.stock[B::Coal]==1&&box[B::Coal]==26,"Top sorted item, withdraw one");
        tap("LMB",83);tap("LMB",60);
        require(y.stock[B::Coal]==11&&box[B::Coal]==16,"Withdraw 10");
        World copy(data,root,w.snapshot());
        require(copy.yard->lockers.at("vault")==box&&copy.yard->stock[B::IronBar]==26,"Bulk transfers survive reload");
        tap("LMB",86);tap("LMB",86);
        require(box.empty()&&y.stock[B::Coal]==27&&y.stock[B::IronBar]==37,"Take all once");
        y.stock[B::Coal]=99999999;box[B::Coal]=10;tap("LMB",86);
        require(box[B::Coal]==9&&y.stock[B::Coal]==100000000,"Excess stays in chest at the inventory limit");
    }
    {
        using B=BlockYard;
        World w(data,root);
        auto tap=[&](string name,int click=-1){
            Input in;in.buttons={name};in.hover=click;w.tick(in);
        };
        tap("Story");tap("K");
        auto& y=*w.yard;
        y.openBag(B::Furnace);y.refund(B::GoldOre,10);y.refund(B::Coal,9);
        require(y.bagAt(200,527)==80&&y.bagAt(347,522)==81,"Batch controls match the native hit regions");
        tap("LMB",81);tap("LMB",81);tap("LMB",61);
        require(y.craftBatch==10&&y.stock[B::Coal]==9&&y.stock[B::GoldOre]==10&&
                !y.stock[B::GoldBar]&&y.craftStatus.find("1개")!=string::npos,"Batch shortage cannot consume partial payment");
        tap("LMB",80);
        require(y.onlyReady&&y.planCount()==0&&y.planPages()==1,"Empty craftable filter");
        y.refund(B::Coal);tap("LMB",60);
        require(y.stock[B::GoldBar]==10&&!y.stock[B::Coal]&&!y.stock[B::GoldOre]&&
                !y.planCount(),"Filtered item consumes 10 fuel and ore for 10 ingots");
        y.openBag(B::Refinery);y.refund(B::OilPail,5);
        require(y.craftBatch==1&&!y.onlyReady,"New station defaults to a single craft");
        tap("LMB",81);tap("LMB",80);tap("LMB",60);
        require(y.stock[B::Bucket]==5&&y.stock[B::Tar]==5&&y.stock[B::Plastic]==10&&
                y.stock[B::OilFuel]==15&&!y.stock[B::OilPail],"Batch refining byproducts");
    }
    {
        using B=BlockYard;
        World w(data,root);
        auto tap=[&](string name,int click=-1){
            Input in;in.buttons={name};in.hover=click;w.tick(in);
        };
        tap("Story");tap("K");
        auto& y=*w.yard;
        auto make=[&](int kind,int material=-1){
            auto& list=y.menuPlans();
            for(int j=0;j<int(list.size());++j)if(list[j].product==kind&&(material<0||list[j].material==material)){
                y.benchPage=j/5;
                tap("LMB",60+j%5);
                return;
            }
            require(false,"Missing survival recipe");
        };
        y.refund(B::RockCube,8);
        y.openBag(B::Workbench);make(B::Furnace);
        for(int i=70;i<=78;++i)tap("LMB",i);
        tap("LMB",54);
        require(y.ring&&!y.stock[B::Furnace]&&y.stock[B::RockCube]==8,"Reject a full furnace grid");
        tap("LMB",74);tap("LMB",78);tap("LMB",54);
        require(y.stock[B::Furnace]==1&&y.stock[B::RockCube]==0,"Eight stone furnace ring");
        y.refund(B::OilPail);y.openBag(B::Refinery);make(B::Plastic,B::OilPail);
        require(y.stock[B::OilFuel]==3&&y.stock[B::Plastic]==2&&y.stock[B::Tar]==1&&y.stock[B::Bucket]==1,
                "Refining byproducts and bucket return");
        y.openBag(B::Workbench);tap("LMB",68);make(B::Color0);
        require(y.stock[B::Color1]==4&&y.stock[B::Plastic]==1,"Dyeless colored bricks");
        y.openBag(B::Industry);y.refund(B::IronBar,10);y.refund(B::Chip,2);
        make(B::RifleKit);make(B::MachineGun);
        require(!y.stock[B::RifleKit]&&!y.stock[B::MachineGun]&&y.stock[B::IronBar]==10,"Ammo required during assembly");
        y.refund(B::AmmoBox,10);make(B::MachineGun);make(B::RifleKit);
        require(y.stock[B::MachineGun]==1&&y.stock[B::RifleKit]==1&&!y.stock[B::AmmoBox],"Ammo charged once");
        tap("Tab");
        y.hot[0]=B::RifleKit;y.equip(0);
        Input fire;fire.fireHeld=true;run(w,14,fire);
        require(y.ammo[0]<30,"Crafted gun fires without consumables");
        tap("R");run(w,150);
        require(y.ammo[0]==30&&!y.stock[B::AmmoBox],"Reload with empty inventory");
        tap("LMB");require(y.ammo[0]==29,"Fire after reload");
        World saved(data,root,w.snapshot());
        require(saved.yard->stock[B::Color1]==4&&saved.yard->stock[B::MachineGun]==1&&saved.yard->ammo[0]==29,
                "Save survival kit and magazines");
    }
    {
        using B=BlockYard;
        World w(data,root);
        Input in;in.buttons={"Story"};w.tick(in);in.buttons={"K"};w.tick(in);
        auto& y=*w.yard;
        y.voyage.change({2,2,6},B::Voyage::IronRock);
        y.voyage.change({2,3,3},3);
        create(w,"rig","miner",{5,6,13});
        create(w,"low","conveyor",{5,6,11});
        create(w,"rise","beltUp",{5,6,9});
        create(w,"high","conveyor",{5,8,7});
        create(w,"fall","beltDown",{5,6,5});
        create(w,"end","conveyor",{5,6,3});
        create(w,"store","chest",{5,6,1});
        create(w,"pack","battery",{2,6,13});
        w.action(operation("wire","pack","rig"));
        w.action(operation("wire","rig","low"));
        run(w,300);
        require(piece(w,"fall").on&&piece(w,"rise").cargo==B::IronOre,"Shared power on both slope directions");
        World copy(data,root,w.snapshot());
        run(copy,360);
        require(copy.yard->lockers["store"][B::IronOre]==1,"Transfer over a level change and back after save");
        copy.action(operation("unwire","rig","low"));
        run(copy,100);
        require(!piece(copy,"fall").on&&copy.yard->lockers["store"][B::IronOre]==1,"Disconnect stops the entire belt");
    }
    {
        using B=BlockYard;
        World w(data,root);
        Input in;in.buttons={"Story"};w.tick(in);in.buttons={"K"};w.tick(in);
        auto& y=*w.yard;
        // A 24 m wingspan needs a clear approach past the two trees by the wreck.
        create(w,"wing","starframe",{-6,6,24});
        create(w,"second","starframe",{6,6,24});
        require(y.groups().same(y.get("wing"),y.get("second")),"12 m side-by-side starframe connection");
        create(w,"aux","jet",{6,7.35f,27});
        create(w,"seat","control",{-6,7.35f,22});
        create(w,"pack","battery",{-8,7.35f,24});
        create(w,"engine","jet",{-6,7.35f,27});
        create(w,"reactor","fusion",{-4,7.35f,24});
        w.action(operation("wire","seat","pack"));
        w.action(operation("wire","pack","engine"));
        w.action(operation("wire","engine","reactor"));
        w.action(operation("wire","engine","aux"));
        w.player.feet={-6,9,22};
        w.action(operation("enter","seat"));
        auto on=operation("switch","seat");on["on"]=true;
        rejected([&]{w.action(on);});
        y.parts[y.get("reactor")].oil=60;
        w.action(on);
        Input up;up.forward=1;up.jump=true;
        run(w,360,up);
        require(!w.state.yes("space")&&w.state.num("cloudDepth")==0,"No early transition above 200m");
        for(int i=0;i<2400&&w.state.num("cloudDepth")<.91;++i)run(w,1,up);
        require(w.state.integer("jetCount")==2&&!w.state.yes("space")&&w.state.num("cloudDepth")>.9,"Flight through the cloud layer");
        run(w,230,up);
        require(w.state.num("cloudDepth")>.97,"Sustained cloud passage");
        bool thinning=false;
        for(int i=0;i<2300&&!w.state.yes("space");++i){
            run(w,1,up);
            thinning|=w.state.num("cloudDepth")>.25f&&w.state.num("spaceBlend")>.25f;
        }
        require(thinning&&w.state.yes("space")&&w.state.num("altitude")>=3599,"Clouds progressively reveal space");
        run(w,90,up);
        for(float aspect:{390.f/844,320.f/568,16.f/9}){
            w.setViewportAspect(aspect);
            auto camera=w.camera();
            for(auto name:{"wing","second"}){
                auto& wing=piece(w,name);
                for(float side:{-6.f,6.f})for(float end:{-4.f,4.f}){
                    V ray=wing.visualPoint(wing.p+wing.q()*V{side,0,end})-camera.eye;
                    float half=dot(ray,camera.forward)*tanf(camera.fov*rad*.5f);
                    require(fabsf(dot(ray,camera.horizontal))<half*aspect&&fabsf(dot(ray,camera.vertical))<half,
                            "Both frames fit the orbital camera, even with an off-centre pilot");
                }
            }
        }
        World flight(data,root,w.snapshot());
        Input down;down.sprint=true;down.forward=1;
        run(flight,193,down);
        require(flight.state.yes("space")&&flight.state.num("jetPitch")<-75,"Steer after restoring in orbit");
        for(int i=0;i<1700&&flight.state.yes("space");++i)run(flight,1,down);
        require(flight.state.num("cloudDepth")>.97,"Atmospheric entry passes through cloud");
        require(!flight.state.yes("space"),"Atmospheric reentry");
        auto track=[](World& world,int id){
            V target=vec(world.state.at("planet"+std::to_string(id)));
            world.pitch=BlockYard::elevation(target);world.yaw=BlockYard::azimuth(target);
            run(world,1);
            require(world.state.integer("focusPlanet")==id,"Planet under reticle");
            Input e;e.use=true;world.tick(e);
            require(world.state.integer("route")==id,"E selects planet instead of switching off thrust");
        };
        track(w,1);
        Input accelerate;accelerate.forward=1;
        run(w,310,accelerate);
        require(w.state.integer("routeCharge")>100,"Charging at cruise speed");
        run(w,1);
        require(w.state.integer("routeCharge")==0,"Interrupted throttle restarts the ten-second hold");
        run(w,599,accelerate);
        require(!w.state.yes("interplanetary"),"Never depart before ten seconds");
        run(w,1,accelerate);
        require(w.state.yes("interplanetary"),"Continuous full-speed hold");
        int departureEta=w.state.integer("routeEta");
        require(departureEta>10&&departureEta<40,"Interplanetary arrival estimate");
        run(w,340);
        World transit(data,root,w.snapshot());
        require(transit.state.integer("route")==1&&transit.state.num("warpFX")>.95f,"Save in transit");
        Input e;e.use=true;w.tick(e);
        require(w.state.integer("route")==-1&&w.state.num("flightSpeed")<=137,"E cancels high-speed flight");
        int remaining=transit.state.integer("routeEta"),elapsed=0;
        require(remaining>0&&remaining<departureEta&&!w.state.integer("routeEta"),"Restore or cancel arrival clock");
        while(elapsed<1720&&transit.state.integer("route")==1){
            run(transit,1);
            ++elapsed;
        }
        require(std::abs(remaining*60-elapsed)<=61&&std::abs(departureEta*60-elapsed-340)<=61&&
                !transit.state.integer("routeEta"),"Arrival estimate includes acceleration and final braking");
        run(transit,1720-elapsed);
        require(transit.state.integer("nearPlanet")==1&&transit.state.integer("route")==-1&&
                fabsf(transit.state.num("altitude")-BlockYard::arrivalHeight)<1.f,"Stop in destination stratosphere");
        {
            World away(data,root,transit.snapshot());
            away.yard->shuttle(away,1);
            require(away.yard->voyage.planet==1&&away.yard->tale.cities.size()==1,"Orbital transfer discovers Aurum");
            away.yard->refund(B::Plank,5);
            World camp(data,root,away.snapshot());
            camp.yard->shuttle(camp,0);run(camp,2);
            require(camp.state.yes("space")&&camp.yard->stock[B::Plank]==5&&camp.yard->driver>=0,"Return to the same ship with personal inventory");
        }
        track(transit,0);
        run(transit,940,accelerate);run(transit,2020);
        require(transit.state.integer("nearPlanet")==0&&transit.state.yes("space")&&transit.state.integer("route")==-1,
                "Return to Terra in the same spacecraft");
    }
    {
        using B=BlockYard;
        World w(data,root);
        Input in;in.buttons={"Story"};w.tick(in);in.buttons={"K"};w.tick(in);
        auto& y=*w.yard;
        B::Cell c{2,2,5};
        y.voyage.change(c,B::Voyage::IronRock);
        create(w,"rig","miner",{5,6,11});
        create(w,"first","conveyor",{5,6,9});
        create(w,"oven","furnace",{5,6,7});
        create(w,"last","conveyor",{5,6,5});
        create(w,"store","chest",{5,6,3});
        create(w,"supply","battery",{1,6,11});
        run(w,20);
        require(!piece(w,"rig").on&&piece(w,"rig").process==0,"No free mining");
        {
            J info=J::obj();
            auto& rig=y.parts[y.get("rig")];
            y.inspectLine(info,rig,false);
            require(info.str("lineDetail")=="전원 미연결"&&info.integer("lineLevel")==2,"Disconnected source diagnostics");
            auto& inlet=y.parts[y.get("first")];
            using R=B::RouteState;
            require(y.inspectOutlet(rig,0,B::IronOre).status==R::Unwired,"Disconnected receiver");
            require(y.inspectOutlet(rig,0,B::Crude).status==R::Fluid,"Fluid rejected by a dry belt");
            inlet.yaw=180;
            require(y.inspectOutlet(rig,0,B::IronOre).status==R::Direction,"Reverse conveyor diagnosis");
            inlet.yaw=0;inlet.p.y+=2;
            require(y.inspectOutlet(rig,0,B::IronOre).status==R::Height,"Mismatched belt height");
            inlet.p.y-=2;
        }
        // Try the same voxel from an open side while the first rig is off.
        y.voyage.change({3,2,5},0);
        auto another=operation("spawn","duplicate");
        another["at"]=V{7,4,11}.json();another["kind"]="miner";another["vein"]=c.center().json();
        rejected([&]{w.action(another);});
        require(y.ownerOf(c.center())==y.get("rig"),"Exactly one rig per deposit");
        w.action(operation("wire","supply","rig"));
        w.action(operation("wire","rig","first"));
        w.action(operation("wire","first","oven"));
        w.action(operation("wire","oven","last"));
        run(w,204);
        require(piece(w,"first").cargo==B::IronOre&&piece(w,"first").process==24&&
                piece(w,"supply").charge<40,"Production must spend electricity and travel on the input belt");
        {
            J info=J::obj();
            y.inspectLine(info,piece(w,"first"),false);
            require(info.integer("lineReady")==1&&fabsf(info.num("lineProgress")-.4f)<.001f&&
                info.str("lineHelp").find("화로")!=string::npos,"Belt progress and destination");
            require(y.inspectOutlet(piece(w,"rig"),0,B::IronOre).status==B::RouteState::Busy,
                "Read-only query respects occupied inputs");
        }
        w.action(operation("unwire","supply","rig"));
        run(w,90);
        require(piece(w,"first").process==24&&piece(w,"rig").process==24,"Power loss freezes goods");
        World load(data,root,w.snapshot());
        auto& yard=*load.yard;
        require(piece(load,"first").cargo==B::IronOre&&piece(load,"first").process==24,"Cargo save");
        load.action(operation("wire","supply","rig"));
        run(load,200);
        require(piece(load,"last").cargo==B::IronBar&&piece(load,"last").process==14,"Output belt receives an ingot");
        run(load,406);
        require(yard.lockers["store"][B::IronBar]==3&&yard.voyage.block(c)==B::Voyage::IronRock,
                "Repeatable powered extraction, refining and storage");
        load.action(operation("unwire","first","oven"));
        run(load,400);
        require(piece(load,"first").cargo==B::IronOre&&piece(load,"rig").cargo==B::IronOre&&
                yard.lockers["store"][B::IronBar]==3,"Blocked output keeps goods without duplicating");
        yard.removePart(yard.get("rig"));
        require(yard.ownerOf(c.center())<0,"Broken miner releases its claim");
        load.action(another);
        require(yard.ownerOf(c.center())==yard.get("duplicate"),"Second rig can reclaim the deposit");
    }
    {
        using B=BlockYard;
        World w(data,root);
        Input in;in.buttons={"Story"};w.tick(in);in.buttons={"K"};w.tick(in);
        auto& y=*w.yard;
        w.pitch=-24;run(w,2);
        auto c=y.voyage.aim;
        y.voyage.change(c,B::Voyage::IronRock);
        y.refund(B::WoodPick);y.hot[0]=B::WoodPick;y.equip(0);
        Input mine;mine.fireHeld=true;run(w,26,mine);
        require(!y.voyage.block(c)&&y.pickups.size()==1&&y.pickups[0].kind==B::IronOre&&!y.stock[B::IronOre],
                "Pickaxe leaves one ore in the world");
        y.dropItem(c.center(),B::IronOre,227);
        require(y.pickups.size()==3&&y.pickups[0].count==100&&y.pickups[1].count==100&&y.pickups[2].count==28,
                "Local stack limit of 100");
        World copy(data,root,w.snapshot());
        require(copy.yard->pickups.size()==3&&copy.yard->pickups.back().count==28,"Saved item stacks");
    }
    {
        using B=BlockYard;
        World w(data,root);
        Input in;in.buttons={"Story"};w.tick(in);in.buttons={"K"};w.tick(in);
        auto& y=*w.yard;
        y.dropItem({63,3,-3},B::Workbench);
        y.pickups.back().v={0,-1,0};
        run(w,50);
        require(y.pickups.front().p.y<0,"Dropped item never dipped under the river surface");
        run(w,180);
        require(y.pickups.size()==1&&y.pickups.front().p.y>0,"Dropped workbench did not resurface");
        y.springs[{2,5,0}]=y.voyage.clock-110;
        y.refreshWater();
        require(y.flow.contains({2,4,0})&&y.flow.contains({2,3,0})&&!y.flow.contains({3,5,0}),
                "Water falls before spreading");
        for(auto& [c,flow]:y.flow)require(flow.spread<=6,"Bounded flow");
        require(y.irrigated({1,2,0}),"Wet soil near flow");
        create(w,"wheel","hydro",{5,6,1});create(w,"bank","battery",{8,6,1});
        w.action(operation("wire","wheel","bank"));
        run(w,30);
        require(piece(w,"bank").charge>40.1,"Current must charge a connected battery");
        y.springs.clear();y.refreshWater();
        double stored=piece(w,"bank").charge;run(w,30);
        require(piece(w,"bank").charge==stored,"No power on dry land");
        y.voyage.change({1,3,0},B::Voyage::Rock);
        y.mineCell(w,{1,2,0},2.f,{});
        y.settlePlacedBlocks();
        require(!y.voyage.block({1,3,0})&&y.parts.back().type==B::RockCube,"Undermined block becomes a rigid body");
        for(int k=B::Plank;k<B::Count;++k){
            auto a=B::sprite(k);
            require(k>=B::ScrewKit&&k<=B::SniperKit||!a.empty(),"Missing inventory image");
            for(int i=4;i<int(a.size());i+=5)require(a[i]>='A'&&a[i]<'A'+int(std::size(B::pigments)),"Invalid sprite color");
        }
    }
    {
        // A single floor larger than the former part budget, with enough
        // batteries and cross-connections to exercise every part-indexed buffer.
        World w(data,root);
        auto& y = *w.yard;
        const auto initial = y.size();
        const auto oldLinks = y.bonds.size(), oldWires = y.wires.size();
        auto addGrid = [&](string prefix, string kind, int count, float level) {
            for (int i=0; i<count; ++i) {
                // The northeast slalom posts are now solid blocks. Use the open west lot.
                V at{-145.f+2*(i%33),level,-140.f+2*(i/33)};
                y.add(J{{"id",prefix+std::to_string(i)},{"kind",kind},{"at",at.json()}});
            }
        };
        addGrid("tileTest","floor2x2x1",33*33,0);
        const int base = y.size();
        addGrid("gridCell","battery",300,.75f);
        for (int k=0; k<300; ++k)
            for (int d=1; d<=7; ++d) y.cable(base+k,base+(k+d)%300);
        require(y.size()==initial+1389 && y.bonds.size()==oldLinks+2412 && y.wires.size()==oldWires+2100,
                "No ceiling on parts, floor seams, or cables");
        auto watch = operation("monitor","gridCell299");
        watch["on"]=true;
        w.action(watch);
        run(w,3);
        require(w.state.at("batteries").size()==300 && w.state.integer("batteryPage")==75,
                "Last battery remains accessible");
        require(y.alreadyWired(base+32,base+33), "Long cables stay connected");
        rejected([&]{ y.cable(base+33,base+32); });
        World saved(data,root,w.snapshot());
        auto& z=*saved.yard;
        run(saved,2);
        require(z.size()==y.size() && z.bonds.size()==y.bonds.size() && z.wires.size()==y.wires.size() &&
                saved.state.integer("batteryPage")==75 && z.groups(true).same(base,base+299),
                "Large assembly, distant wires and active battery page survive a round trip");
        z.cable(base+32,base+33,true);
        require(!z.alreadyWired(base+33,base+32), "Long wires can still be removed");
        saved.player.feet={-116.96f,0,-62};
        saved.yaw=0;
        saved.pitch=-18;
        run(saved,1);
        require(z.validPlan, "Hammer can preview more blocks after loading a large scene");
        Input place;
        place.buttons={"LMB"};
        run(saved,1,place);
        require(z.size()==y.size()+1, "Hammer places another block after reload");
    }
    {
        using B = BlockYard;
        require(B::cellAt(0,750) == B::Fusion && B::cellAt(210,750) == B::Uranium,
                "Fusion and uranium workbench slots");
        World w(data,root);
        auto& y = *w.yard;
        create(w, "reactor", "fusion", {100,0,-90});
        create(w, "fusionCell", "battery", {103,0,-90});
        create(w, "ore", "uranium", {100,0,-87});
        create(w, "gasCan", "fuel", {102,0,-87});
        create(w, "oilGen", "generator", {104,0,-87});
        require(piece(w,"reactor").rating() == piece(w,"oilGen").rating()*20, "Fusion nameplate");
        w.action(operation("wire","reactor","fusionCell"));
        rejected([&]{w.action(operation("fuel","reactor","gasCan"));});
        rejected([&]{w.action(operation("fuel","oilGen","ore"));});
        rejected([&]{w.action(operation("wire","ore","fusionCell"));});
        run(w,5);
        require(piece(w,"fusionCell").charge == 40 && piece(w,"gasCan").oil == 30, "No cross-fuelling");
        w.action(operation("fuel","reactor","ore"));
        require(y.index("ore") < 0 && piece(w,"reactor").oil == 30, "Consumes one uranium can");
        run(w,15);
        require(fabs(piece(w,"fusionCell").charge-80)<.001 && piece(w,"reactor").output==160,
                "Fusion delivers 160 per second");
        World saved(data,root,w.snapshot());
        run(saved,12);
        double remaining = piece(saved,"reactor").oil;
        run(saved,90);
        require(piece(saved,"fusionCell").charge == 100 && piece(saved,"reactor").output==0 &&
                remaining==piece(saved,"reactor").oil && fabs(remaining-29)<1.e-8,
                "Stored uranium is retained while full");
        auto& core = saved.yard->parts[saved.yard->get("reactor")];
        auto& empty = saved.yard->parts[saved.yard->get("fusionCell")];
        core.oil = 30.;
        for (int i=0; i<18; ++i) {
            empty.charge = 0.;
            run(saved, 38);
            require(empty.charge==100, "A canister should fill 18 cells exactly");
        }
        require(core.oil==0, "No fractional fuel after final cell");
        w.action(operation("unwire","reactor","fusionCell"));
        remaining=piece(w,"reactor").oil;
        run(w,8);
        require(piece(w,"reactor").oil==remaining && piece(w,"reactor").output==0,
                "Disconnected reactor saves fuel");
    }
    {
        World w(data, root);
        auto& y = *w.yard;
        w.player.feet = {100,0,-90};
        w.yaw = w.pitch = 0;
        V outside = w.camera().eye;
        create(w, "backDoor", "door", {100,0,-86.5f});
        run(w, 2);
        auto room = w.camera();
        require(room.eye.z < -87.2f && room.eye.z > -87.4f && room.eye.x > 101.f,
                "Camera stays on the player's side of the closed door");
        require((w.camera().eye - room.eye).sq() == 0, "View queries do not advance camera easing");
        y.toggleOpening(w, y.get("backDoor"));
        run(w, 12);
        float z = w.camera().eye.z;
        require(z > room.eye.z && z < outside.z, "Opening the door releases the camera smoothly");
        World saved(data, root, w.snapshot());
        require((saved.camera().eye - w.camera().eye).sq() < .0001f, "Camera recovery survives restore");
        run(w, 40);
        require((w.camera().eye-outside).sq() < .0001f, "Open door lets the camera pass");
        y.toggleOpening(w, y.get("backDoor"));
        run(w, 12);
        require(w.camera().eye.z < -87.2f, "Closing panels immediately block the view again");
        y.choose(4);
        Input scope;
        scope.scopeHeld = true;
        run(w, 20, scope);
        require((w.camera().eye-w.player.feet-up*2.15f).sq() < .0001f && w.camera().fov == 36,
                "First-person rifle sight remains aligned in a tight room");
    }
    {
        World w(data, root);
        auto& y = *w.yard;
        w.player.feet = {100,0,-90};
        w.pitch = 0;
        w.yaw = 45;
        auto& wall = y.parts[y.add(J{{"id","angledRear"},{"kind","wall8x1x4"},
                                      {"at",V{102.5f,0,-87.5f}.json()},{"yaw",45}})];
        V cam = w.camera().eye;
        require((wall.q().inverse() * (cam - wall.center())).z < -.7f,
                "Camera respects rotated block walls");
        wall.alive = false;
        create(w, "overhead", "floor8x8x1", {100,3.2f,-90});
        w.pitch = -45;
        require(w.camera().eye.y < 3.f, "Low ceilings block raised camera angles");
    }
    {
        World w(data, root);
        auto& y = *w.yard;
        create(w, "landed", "brick", {100,4,-90});
        run(w, 100);
        const auto& part = piece(w,"landed");
        int impact = part.hitFrame;
        float hp = part.hp;
        require(impact > 0 && hp < 1 && part.edgeVisibility(w.frame) == 1,
                "Landing damage briefly outlines a dropped block");
        require(fabsf(part.edgeVisibility(impact+150)-.5f) < .001f, "Impact outline tapers off");
        run(w, 180);
        require(part.edgeVisibility(w.frame) == 0 && part.hp == hp, "Outline expiry does not repair damage");
        y.damage(w, y.get("landed"), 14.f, up);
        require(part.edgeVisibility(w.frame) == 1, "Another impact refreshes the timer");
        y.wearPart(w, y.get("landed"), .01f, {});
        require(part.edgeVisibility(w.frame+200) == 1, "Combat damage replaces impact feedback");
    }
    {
        using B=BlockYard;
        World w(data,root);
        auto& y=*w.yard;
        create(w,"mainUnit","wheels",{100,0,-84});
        create(w,"looseUnit","wheels",{105.35f,0,-84});
        create(w,"mast","brick",{105.35f,1.5f,-84});
        create(w,"extra","brick",{109,0,-84});
        w.action(operation("join","mainUnit","looseUnit"));
        require(piece(w,"looseUnit").p.x==104 && piece(w,"mast").p.x==104,"Whole assembly moves");
        w.action(operation("join","looseUnit","extra"));
        require(piece(w,"extra").p.x==107,"Chain joins from the previous component");
        create(w,"above","brick",{107,1.75f,-84});
        w.action(operation("join","extra","above"));
        require(piece(w,"above").p.y==.75f,"Join vertically");
        create(w,"faraway","beam",{130,0,-84});
        w.action(operation("join","extra","faraway"));
        require(piece(w,"faraway").p.x==110 && y.groups().same(y.get("faraway"),y.get("mainUnit")),
                "Explicit distant join snaps to the chosen face");
        World saved(data,root,w.snapshot());
        auto& z=*saved.yard;
        require(z.groups().same(z.get("above"),z.get("mainUnit")),"Restore chained and vertical bolts");
        require(B::cellAt(-450,752)==B::Door && B::cellAt(-205,752)==B::Pane &&
                B::cellAt(406,752)==B::glueRecipe,"Door, window and adhesive tiles");
    }
    {
        World w(data,root);
        auto& y=*w.yard;
        create(w,"glueWall","wall8x1x8",{100,0,-90});
        int i=y.get("glueWall");
        y.sticky=true;
        y.aim=i;
        y.point={100,3,-89.5f};
        V p;
        y.adhesivePose(BlockYard::MachineGun,p,0);
        create(w,"mountMG","machinegun",p);
        int j=y.get("mountMG");
        y.fasten(i,j,BlockYard::Bond::Glue);
        run(w,80);
        require(piece(w,"mountMG").p.y>1,"Adhesive supports wall-mounted gun");
        World saved(data,root,w.snapshot());
        run(saved,30);
        require(piece(saved,"mountMG").p.y>1,"Adhesive restored");
    }
    for (auto key : {"door","window"}) {
        World w(data,root);
        auto& y=*w.yard;
        create(w,"opening",key,{100,0,-90});
        w.player.feet={100,0,-84};
        int i=y.get("opening");
        auto open=[&] {return y.cover({100,1.56f,-84},front,10).part<0;};
        if (open()) {
            y.toggleOpening(w,i);
            run(w,12);
        }
        require(!open(),"Shutters block fire");
        y.toggleOpening(w,i);
        run(w,12);
        require(open(),"Open aperture clears firing line");
        World saved(data,root,w.snapshot());
        require(piece(saved,"opening").open,"Restored open state");
    }
    {
        using B = BlockYard;
        require(B::cellAt(130, 355) == B::MachineGun, "Machine gun tile");
        for (int k = 0; k < 18; ++k) {
            int kind = B::cellAt(-365 + k%9*103, B::wallTop + 25 + k/9*B::panelPitch);
            require(kind == B::WallFirst+k && B::wallKind(kind), "Wall tile");
            auto spec = B::catalog[kind];
            require(spec.d == 1+k/9 && spec.w == (2 << (k/3%3)) && spec.h == .75f*(2 << (k%3)),
                    "Wall dimensions in building units");
        }
        World w(data, root);
        auto& y = *w.yard;
        create(w, "wall", "wall8x1x4", {100,0,-84});
        y.aim = y.get("wall");
        y.point = {104,1,-84};
        V at;
        y.dockWall(B::type("wall4x1x8"), at, 0);
        require((at - V{106,0,-84}).sq() < .001f, "Continue the wall flush with its end");
        create(w, "wallB", "wall4x1x8", at);
        y.aim = y.get("wall");
        y.point = {100,2,-83.5f};
        y.dockWall(B::type("wall8x1x4"), at, 0);
        create(w, "wallTop", "wall8x1x4", at);
        require(y.lastPins == 8, "Wall stud row");
        World loaded(data,root,w.snapshot());
        require(piece(loaded,"wallTop").p.y == 3, "Restore wall");
    }
    {
        using B = BlockYard;
        int kinds = 0;
        for (int h : {1,2}) for (int width : {1,2,4,8}) for (int depth : {2,4,8}) {
            if (width > depth) continue;
            float x = -365 + kinds%9*103, y = B::floorTop + 25 + kinds/9*B::panelPitch;
            int kind = B::cellAt(x,y);
            require(kind == B::FloorFirst+kinds && B::floorKind(kind), "Floor palette mapping");
            auto spec = B::catalog[kind];
            require(spec.d == depth && spec.w == width && spec.h == .75f*h, "Floor block dimensions");
            ++kinds;
        }
        require(kinds == 18, "Floor sizes");
        World w(data, root);
        auto& y = *w.yard;
        create(w,"foundation","floor8x8x1",{100,0,-84});
        int id = y.get("foundation");
        y.aim = id;
        auto& base = y.parts[id];
        for (float angle : {0.f,37.f,90.f,-151.f}) {
            base.yaw = angle;
            for (int k=B::FloorFirst; k<=B::FloorLast; ++k)
                for (float turn : {0.f,90.f,180.f,270.f})
                    for (V side : {right,-right,front,-front}) {
                        auto panel = base;
                        panel.type = k;
                        panel.yaw = angle+turn;
                        y.point = base.p + base.q() * (side*4.f + up*.5f);
                        y.dockFloor(k,panel.p,panel.yaw);
                        int width = panel.spec().w, depth = panel.spec().d;
                        if (turn == 90 || turn == 270) std::swap(width,depth);
                        int pins = side.x ? depth : width;
                        require(B::pins(panel,base)==pins && B::pins(base,panel)==pins, "Floor edge pins");
                        J pairs = J::list();
                        require(B::edgePins(panel,base,&pairs)==pins && int(pairs.size())==pins, "Floor sockets");
                        for (const auto& pair : pairs.items()) {
                            int a=int(pair[0].f()), b=int(pair[1].f());
                            require(a>=0 && a<width*depth && b>=0 && b<64 &&
                                    fabsf((panel.stud(a)-base.stud(b)).len()-1)<.001f, "Matching seam sockets");
                        }
                    }
        }
        base.yaw=0;
        create(w,"neighbour","floor4x8x1",{106,0,-84});
        require(y.lastPins==8,"Shared edge");
        create(w,"upper","floor8x8x2",{100,.75f,-84});
        require(y.lastPins==64,"Full upper deck");
        create(w,"defence","wall8x1x4",{100,2.25f,-87.5f});
        require(y.lastPins==8,"Walls fit the floor");
        run(w,60);
        World saved(data, root, w.snapshot());
        auto& yard = *saved.yard;
        require(yard.groups().same(yard.get("defence"),yard.get("neighbour")) &&
                piece(saved,"defence").hp==1, "Saved platform stays intact");
        auto p=piece(saved,"upper");
        p.p += V{7,1.5f,7};
        require(B::pins(piece(saved,"upper"),p)==1, "Corner stud on large panels");
    }
    {
        World w(data, root);
        auto& y = *w.yard;
        create(w, "bed", "deck", {100,0,-90});
        create(w, "stand", "control", {98,.6f,-90});
        create(w, "turret", "machinegun", {100,.6f,-90});
        create(w, "bank", "battery", {102,.6f,-90});
        create(w, "rangeTarget", "wall8x2x8", {100,0,-114});
        w.player.feet = {98,0,-86};
        w.action(operation("wire","stand","bank"));
        w.action(operation("enter","stand"));
        auto start = operation("switch","stand");
        start["on"] = true;
        rejected([&] { w.action(start); });
        w.action(operation("wire","bank","turret"));
        w.action(start);
        require(w.state.yes("gunStation") && w.state.yes("gunPower"), "Stationary gun circuit");
        Input trigger;
        trigger.fireHeld = true;
        run(w,3,trigger);
        require(!y.mountShots, "A mount requires a sight");
        w.pitch = w.yaw = 0;
        trigger.scopeHeld = true;
        run(w,30,trigger);
        require(y.mountAiming() && y.mountShots == 8 && piece(w,"rangeTarget").hp < 1 &&
                piece(w,"turret").hp == 1 && piece(w,"bank").charge < 39.8 && y.ammo[0] == 30,
                "Sighted fire hits a panel, leaves the mount and handheld magazine intact");
        World loaded(data,root,w.snapshot());
        require(loaded.state.yes("gunPower") && loaded.yard->mountShots == 8, "Restore turret");
        w.action(operation("unwire","bank","turret"));
        run(w,8,trigger);
        require(!y.mountAiming() && !w.state.yes("gunPower") && y.mountShots == 8, "Cut gun cable");
    }
    for (bool throwing : {false,true}) {
        World w(data,root);
        w.player.feet = {100,0,-90};
        w.pitch = w.yaw = 0;
        create(w,"canister","fuel",{103,0,-90});
        run(w,8);
        w.action(operation("grab","canister"));
        if (throwing) w.action(operation("throw"));
        else {
            Input drop;
            drop.buttons = {"F"};
            run(w,1,drop);
        }
        require(w.yard->index("canister") >= 0 && w.yard->grip < 0, "No ignition on release");
        run(w,115);
        require(w.yard->index("canister") < 0, "Fuel ignites on impact");
    }
    {
        World w(data,root);
        auto& y=*w.yard;
        w.player.feet={-6.2f,0,.9f};
        w.yaw=0;
        Input toggle;
        toggle.use=true;
        require(y.canUseRaid(w),"Approach the raid terminal");
        run(w,3,toggle);
        require(y.raidWave==1 && w.state.integer("alert")==12 && y.driver<0,"E turns on raid once");
        run(w,4);
        for(auto& g:y.guards)g.hp=0;
        run(w,1);
        require(y.nextWave==600 && w.state.integer("raidNext")==10, "Clear starts countdown");
        run(w,599);
        require(y.raidWave==1 && y.nextWave==1,"No early wave");
        run(w,1);
        require(y.raidWave==2 && y.guards.size()==15 && w.state.integer("alert")==15,
                "Next wave brings reinforcements");
        for(auto& g:y.guards)require(g.feet.z < -150,"Only castle spawns");
        w.tick(toggle);
        require(!y.raidWave && !y.nextWave && y.guards.size()==12 && w.state.integer("alert")==0,
                "Switch off resets patrol");
    }
    {
        World w(data,root);
        auto& y=*w.yard;
        w.player.feet={22,0,-164};
        y.guards.resize(1);
        auto& g=y.guards[0];
        g.feet=g.home=g.end={22,0,-182};
        g.alert=1;
        int wall=y.cover(g.feet+up,-front,12).wall;
        require(wall>=0,"Intervening masonry");
        run(w,210);
        require(g.alert>0 && y.fort[wall].hp==0 && g.feet.z>-174.5f,"Pursuit breaches walls");
        w.player.feet={22,0,-90};
        run(w,190);
        require(g.alert>0 && g.feet.z>-151,"Aggro persists out of sight");
    }
    {
        World w(data,root);
        auto& y=*w.yard;
        w.player.feet={100,0,-88};
        y.guards.resize(1);
        auto& g=y.guards.front();
        g.feet=g.home=g.end={100,0,-114};
        g.alert=1;
        create(w,"raidBlock","post",{100,0,-109});
        run(w,160);
        require(y.index("raidBlock")==-1 && g.feet.z>-109,"Pursuit breaks placed blocks");
    }
    {
        World w(data,root);
        auto& y=*w.yard;
        y.raidWave=7;
        y.reinforcements(w);
        w.player.feet={0,0,-95};
        y.stun=900;
        run(w,120);
        require(y.carriers.size()==2 && y.guards.size()==30,"Combined convoy");
        bool present[BlockYard::RoleCount]{};
        for(auto& g:y.guards)present[g.role]=true;
        for(bool found:present)require(found,"Missing soldier role");
        World copy(data,root,w.snapshot());
        require(copy.yard->combatSave().dump()==y.combatSave().dump(),"Raid save including active transports");
        auto convoy = y.raidContacts(w);
        require(convoy.size()==24 && convoy[22].type==BlockYard::Truck && convoy[22].crew==4 &&
                convoy[23].type==BlockYard::Helicopter && convoy[23].crew==4,
                "One marker per occupied vehicle, plus the 22 ground troops");
        require(copy.yard->raidContacts(copy).size()==convoy.size(),"Restore vehicles on map");
        run(w,50);
        require(y.guards[0].transport==0 && y.guards[1].transport==-1,"Car unloads before ramming");
        auto riders=y.raidContacts(w);
        require(riders.size()==27 && riders[25].type==BlockYard::Truck && riders[25].crew==1,
                "Dismounted passengers now have separate dots");
        run(w,46);
        require(y.guards[0].transport==-1 && y.knock.len()>.5f,"Car rams and driver gets out");
        for(auto& m:y.raidContacts(w))require(m.type!=BlockYard::Truck,"No icon for an abandoned car");
        run(w,240);
        require(y.guards[4].transport==1 && y.guards[5].transport==-1 && y.carriers[1].dropped,
                "Helicopter gunner stays aboard after dismount");
        y.damageCarrier(w,1,500,up);
        require(y.carriers[1].hp==0 && y.guards[4].transport==-1,"Destroyed aircraft releases crew");
        for(auto& m:y.raidContacts(w))require(m.type==BlockYard::Infantry,"Destroyed transports leave no map markers");
        y.raidWave=52;
        y.reinforcements(w);
        require(y.guards.size()==60 && y.carriers.size()==5 && y.raidReserve==105,"Bounded late raid");
        y.raidWave=18;
        y.reinforcements(w);
        for(auto& g:y.guards)g.hp=0;
        run(w,12);
        require(!y.nextWave && y.raidReserve==2 && w.state.integer("soldiers")==1 && y.guards[0].feet.z < -161,
                "Reserve arrives from castle before countdown");
        World saved(data,root,w.snapshot());
        require(saved.yard->raidReserve==2,"Reserve count survives restore");
        run(w,24);
        require(y.raidReserve==0 && w.state.integer("soldiers")==3,"Wave keeps growing past 60");
        for(auto& g:y.guards)g.hp=0;
        run(w,1);
        require(y.nextWave==600,"Clear requires defeating reserves too");
    }
    {
        World w(data,root);
        auto& y=*w.yard;
        for(int role:{BlockYard::Triple,BlockYard::FiveShot,BlockYard::Shotgunner,BlockYard::Sharpshooter,BlockYard::Rocketeer}){
            y.rounds.clear();
            BlockYard::Guard g{};
            g.rifle=true;
            g.role=role;
            do y.enemyVolley(w,g,{0,2,-122},front*13); while(g.burst);
            int count=role==BlockYard::Triple?3:role==BlockYard::FiveShot?5:role==BlockYard::Shotgunner?8:1;
            require(int(y.rounds.size())==count && y.rounds.front().enemy && y.rounds.front().kind==y.guardGun(g),
                    "Distinct enemy weapons");
        }
    }
    {
        World w(data,root);
        auto& y=*w.yard;
        require(y.raidContacts(w).empty(),"Map hidden for ordinary patrols");
        y.toggleRaid(w);
        w.player.feet={15,0,9};
        w.yaw=0;
        for(auto& g:y.guards)g.hp=0;
        auto& first=y.guards[0];
        auto& second=y.guards[1];
        first.hp=second.hp=100;
        first.feet=w.player.feet+V{0,0,-25};
        second.feet=w.player.feet+V{200,0,150};
        auto dots=y.raidContacts(w);
        require(dots.size()==2 && dots[0].point.z==-50 && !dots[0].distant &&
                dots[1].distant && dots[1].meters==250 && fabsf(dots[1].point.x-115)<.01f &&
                fabsf(dots[1].point.z-86.25f)<.01f, "Far contacts keep exact distance and bearing");
        w.yaw=90;
        auto rotated=y.raidContacts(w);
        require(fabsf(rotated[0].point.x-50)<.01f && fabsf(rotated[0].point.z)<.01f,
                "The map turns with the view");
        int distances=0;
        y.drawRaidMap(w,[](int,std::initializer_list<V>){},[](int,V,float,bool){},
                      [&](int,V,int px,const string& label){
                          if(px==16 && (label=="25 m" || label=="250 m")) ++distances;
                      });
        require(distances==2,"Distances for the last two contacts");
        w.yaw=0;
        second.feet=w.player.feet+front*200;
        first.feet=w.player.feet+front*150;
        vector<V> dotsDrawn,tags;
        y.drawRaidMap(w,[](int,std::initializer_list<V>){},
                      [&](int color,V p,float,bool ring) { if(color==0xff3747 && !ring)dotsDrawn.push_back(p); },
                      [&](int,V p,int px,const string& label) { if(px==16 && label!="N")tags.push_back(p); });
        require(dotsDrawn.size()==2 && tags.size()==2 && (dotsDrawn[0]-dotsDrawn[1]).len()>20,
                "Two distant guards at the same bearing are both visible");
        for(auto p:dotsDrawn)for(auto tag:tags)
            require(fabsf(p.x-tag.x)>=42 || fabsf(p.z-tag.z)>=23,"Range labels leave the last contacts visible");
        y.wound(w,second,200,up);
        require(y.raidContacts(w).size()==1,"Ragdoll leaves no false contact");
        y.toggleRaid(w);
        require(y.raidContacts(w).empty(),"Switch off removes the map");
    }
    {
        // Pin placement is independent of occlusion, but respects the
        // camera frustum and counts live riders and reserves too.
        World w(data,root);
        auto& y=*w.yard;
        w.player.feet={22,0,-161};
        w.yaw=w.pitch=0;
        y.toggleRaid(w);
        y.guards.resize(3);
        y.guards[0].feet={22,0,-188};
        y.guards[1].feet={22,0,-219};
        const float aspect=16.f/9;
        require(y.raidPins(w,aspect).empty(),"No tags early in a wave");
        y.guards[2].hp=0;
        auto cam=w.camera();
        auto target=y.guards[0].feet+up*3.17f-cam.eye;
        require(y.cover(cam.eye,target.unit(),target.len()).wall>=0,"Test helmet behind masonry");
        auto pins=y.raidPins(w,aspect);
        require(pins.size()==2 && pins[0].meters==27 && pins[1].meters==58 &&
                    fabsf(pins[0].labelX-pins[1].labelX)>=76,"Two separate through-wall range tags");
        y.raidReserve=1;
        require(y.raidPins(w,aspect).empty(),"Not the last two while reinforcements are pending");
        y.raidReserve=0;
        y.guards[1].hp=0;
        y.slot=4;
        y.gun=BlockYard::Sniper;
        y.zoom=1;
        pins=y.raidPins(w,aspect);
        require(pins.size()==1 && fabsf(pins[0].x-720)<.1f && pins[0].y<400,
                "One pin over the helmet when scoped");
        w.yaw=180;
        require(y.raidPins(w,aspect).empty(),"No mirrored tag for a soldier behind the player");
        w.yaw=0;
        y.toggleRaid(w);
        require(y.raidPins(w,aspect).empty(),"No tags when raid ends");
    }
    {
        // A defeat is observed at the tick boundary, including a fatal blow
        // from a soldier currently being iterated or a moving assembly.
        World w(data, root);
        auto& y = *w.yard;
        y.toggleRaid(w);
        for (auto& g : y.guards) {
            y.wound(w, g, 110, up);
            y.wound(w, g, 110, up);
        }
        run(w, 601);
        require(y.raidWave == 2 && y.raidKills == 12, "Count deaths once and carry across waves");
        y.wound(w, y.guards.front(), 200, up);
        World copy(data, root, w.snapshot());
        require(copy.yard->raidKills == 13, "Saved raid keeps the run total");
        w.player.feet = {0, 0, -90};
        y.health = 1;
        y.rounds.push_back({w.player.feet + up + front * 1.1f, -front * 48, BlockYard::Rifle, 50, true});
        y.rounds.push_back({w.player.feet + up + front * 4, -front * 48, BlockYard::Rifle, 50, true});
        run(w, 3);
        require(!y.raidWave && y.raidReport && y.raidRecord && y.raidLast.wave == 2 && y.raidLast.kills == 13,
                "Fatal enemy fire shows stage and kills");
        require(y.rounds.empty() && y.guards.size() == 12 && !w.state.integer("alert") && y.health == 100,
                "Death removes enemy fire and restores patrol");
        require(y.raidContacts(w).empty(),"Death clears map contacts");
        World best(data, root, w.snapshot());
        require(best.yard->raidBest.wave == 2 && best.yard->raidBest.kills == 13 && !best.yard->raidReport,
                "High score persists without replaying a result");
        y.toggleRaid(w);
        require(!y.raidReport && !y.raidKills && y.raidWave == 1, "Restart from a clean run");
        y.stun = 0;
        y.hit(w, front * 50, 30);
        run(w, 1);
        require(!y.raidWave && !y.raidRecord && y.raidLast.wave == 1 && y.raidBest.wave == 2,
                "Collision defeat cannot lower best");
        y.toggleRaid(w);
        y.raidWave = 2;
        y.raidKills = 14;
        y.stun = 0;
        y.health = 5;
        auto& attacker = y.guards[0];
        w.player.feet = {0, 0, -90};
        attacker.feet = w.player.feet + front * 2;
        attacker.windup = 1;
        run(w, 1);
        require(!y.raidWave && y.raidRecord && y.raidBest.kills == 14, "Same wave uses kills as tiebreak");
        y.toggleRaid(w);
        y.raidWave = 18;
        y.reinforcements(w);
        y.stun = 0;
        y.health = 1;
        w.player.feet = y.carriers[0].at - front * 2;
        run(w, 1);
        require(!y.raidWave && y.raidLast.wave == 18 && y.raidBest.wave == 18 && !y.raidBest.kills &&
                    y.carriers.empty() && !y.raidReserve, "Fatal ram clears transports and ranks by wave first");
        y.toggleRaid(w);
        for (auto& g : y.guards) g.hp = 0;
        run(w, 1);
        y.stun = 0;
        y.hurtPlayer(w, 150);
        run(w, 605);
        require(!y.nextWave && !y.raidWave && !y.raidReport && y.raidBest.wave == 18,
                "Death during intermission cancels the next wave");
        y.stun = 0;
        y.hurtPlayer(w, 150);
        run(w, 1);
        require(!y.raidReport, "Ordinary respawn has no raid results");
    }
    {
        // The last can is outside the first blast. Each link must ignite only once.
        for (int kind : {BlockYard::Rifle, BlockYard::Bazooka}) {
            World w(data, root);
            auto& y = *w.yard;
            create(w, "fuelA", "fuel", {100, 0, -110});
            create(w, "fuelB", "fuel", {107, 0, -110});
            create(w, "fuelC", "fuel", {114, 0, -110});
            create(w, "fuelD", "fuel", {130, 0, -110});
            y.rounds.push_back({{100, .61f, -108}, front * y.guns[kind].speed, kind, 120, false});
            run(w, kind == BlockYard::Rifle ? 2 : 6);
            require(y.index("fuelA") < 0 && y.parts[y.get("fuelB")].ignition > 0 &&
                        !y.parts[y.get("fuelC")].ignition, "Direct hit ignites the next can with a delay");
            World copy(data, root, w.snapshot());
            for (auto* game : {&w, &copy}) {
                run(*game, 30);
                auto& yard = *game->yard;
                require(yard.index("fuelB") < 0 && yard.index("fuelC") < 0 && yard.index("fuelD") >= 0,
                        "Fuel chain survives a save and stops across gaps");
            }
            require(std::count_if(y.sparks.begin(), y.sparks.end(), [](auto& s) { return s.fuel; }) == 3,
                    "One detonation per can");
        }
    }
    {
        World w(data, root);
        auto& y = *w.yard;
        w.player.feet = {100, 0, -106};
        create(w, "fuelA", "fuel", {100, 0, -110});
        create(w, "barrier", "post", {104, 0, -110});
        create(w, "fuelB", "fuel", {107, 0, -110});
        y.rounds.push_back({{100, .61f, -108}, front * 96, BlockYard::Rifle, 120, false});
        run(w, 20);
        require(y.index("fuelA") < 0 && y.index("fuelB") >= 0 && y.health < 100,
                "Cover shields a can while the exposed player takes blast damage");
    }
    {
        for (int role : {BlockYard::Sword, BlockYard::Runner}) {
            World w(data, root);
            auto& y = *w.yard;
            V ground{100, 0, -90};
            y.guards = {y.recruit(role, ground + front * 1.5f)};
            auto& g = y.guards.front();
            g.cooldown = 0;
            w.player.feet = ground;
            y.tickGuards(w);
            require(g.windup > 0, "In reach at ground level");
            w.player.feet += up * 2.8f;
            for (int frame = 0; frame < 65; ++frame) y.tickGuards(w);
            require(y.health == 100 && !g.windup && g.alert, "Climbing cancels the attack but not pursuit");
            w.player.feet = ground;
            for (int frame = 0; frame < 16; ++frame) y.tickGuards(w);
            require(y.health == (role == BlockYard::Runner ? 78 : 84), "Melee resumes after landing");
        }
    }
    {
        // The tank sits on the rear beam on the car and on a side stud on the helicopter.
        for (bool air : {false, true}) {
            for (int kind : {BlockYard::Rifle, BlockYard::Bazooka}) {
                World w(data, root);
                auto& y = *w.yard;
                V at = air ? V{-19.5f, 1.15f, 9.5f} : V{.5f, 2.25f, 2.5f};
                create(w, "tank", "fuel", at);
                auto tank = y.get("tank");
                auto mounted = y.vehicleAtTank(tank);
                require(mounted.size() == (air ? 6 : 7), "Tank must snap to the complete vehicle");
                int other = y.get(air ? "chassis" : "airframe");
                int seat = y.get(air ? "pilot" : "helm");
                w.player.feet = y.parts[seat].p + right * 5;
                y.seat(w, seat, true);
                V from = at + up * .61f - front * 2.f;
                y.rounds.push_back({from, front * y.guns[kind].speed, kind, 120, false});
                run(w, 7);
                require(y.index("tank") < 0 && y.driver < 0 && y.health < 100, "Mounted fuel ejects driver");
                for (int j : mounted) {
                    if (j == tank) continue;
                    auto& p = y.parts[j];
                    require(y.live(j) && !p.on && p.tumble && p.v.len() > 3, "Vehicle part launched intact");
                    for (auto e : y.bonds) require(e.a != j && e.b != j, "No residual mechanical links");
                    for (auto e : y.wires) require(e.a != j && e.b != j, "No dangling wires");
                }
                require(y.groups().same(other, y.get(air ? "helm" : "pilot")), "Other vehicle stays assembled");
                World copy(data, root, w.snapshot());
                require(copy.yard->parts[copy.yard->get(air ? "pilot" : "helm")].tumble > 0, "Midair save");
                run(copy, 90);
                for(auto& p:copy.yard->parts) require(!p.tumble, "Tumble finishes");
            }
        }
    }
    {
        World w(data, root);
        auto& y = *w.yard;
        y.raidWave = 7;
        y.reinforcements(w);
        y.guards[2].hp = 25;
        y.disembark(y.guards[3], y.carriers[0]);
        float outside = y.guards[3].hp;
        y.damageCarrier(w, 0, 200, front);
        for (int j=0; j<3; ++j) {
            auto& g=y.guards[j];
            require(g.transport < 0 && g.hp < g.maxHp && g.push.y > 0, "Driver and passengers hit by wreck");
        }
        require(y.guards[3].hp == outside && !y.guards[2].hp && y.raidKills == 1, "Only occupants hit");
        y.damageCarrier(w, 0, 500, up);
        require(y.raidKills == 1 && y.guards[0].hp == y.guards[0].maxHp - 30 && y.guards[0].armor.points()==0, "60 armor then 30 HP, no duplicate blast");
        y.guards[4].hp = 0;
        y.moveCarriers(w);
        require(!y.carriers[1].hp, "Loss of pilot explodes helicopter");
        for (int j=5; j<8; ++j) {
            auto& g=y.guards[j];
            require(g.transport < 0 && g.hp < g.maxHp && g.push.y > 0, "All riders hit before bailout");
        }
    }
    {
        // Park guards in the path of each real assembly, including an unpiloted hull.
        auto ram = [&](string kind, float speed, float z, float height, bool pair = false) {
            World w(data, root);
            auto& y = *w.yard;
            y.guards.resize(pair ? 2 : 1);
            V target = kind == "boat" ? V{0, .49f, 62} : V{100, 0, -110};
            for (int k=0; k<int(y.guards.size()); ++k) {
                auto& g = y.guards[k];
                g.feet = g.home = g.end = target + right*(pair ? (k ? 1.f : -1.f) : 0.f);
            }
            create(w, "ram", kind, target + V{0,height,z}, front * speed);
            run(w, 8);
            auto& g = y.guards.front();
            if (pair) require(y.guards[1].hp<100 && y.guards[1].hp==g.hp, "Both guards receive hull impact");
            if (speed == 0) require(g.hp==100, "No damage from a stationary block");
            else if (g.hp>0) require(g.push.z<0 && g.feet.z<target.z, "Impact displaces soldier");
            else require(!y.fallen.empty() && y.fallen.front().v[BlockYard::HipL].z<0, "Ragdoll inherits impact");
            return g.hp<=0?0.f:g.hp+g.armor.points()-g.armor.maximum();
        };
        require(ram("wheels",23,4,0,true)==0, "Heavy car strike");
        require(ram("skids",12,4,.5f)<100, "Helicopter fuselage");
        require(ram("boat",14,4,0,true)<100, "Boat hull");
        require(ram("pin",130,3,1)<100, "Fast thrown block cannot tunnel");
        require(ram("brick",8,2,0)>ram("weight",8,2,0), "Assembly mass affects damage");
        ram("brick",0,2,0);
    }
    {
        World w(data, root);
        auto& y = *w.yard;
        y.guards.resize(1);
        auto& g = y.guards.front();
        g.feet = g.home = g.end = {100,0,-120};
        create(w, "falling", "weight", {100,5,-120}, -up*18);
        run(w, 12);
        require(g.hp==0 && y.fallen.size()==1, "Falling weight");
    }
    {
        World w(data, root);
        auto& y = *w.yard;
        y.guards.resize(1);
        auto& g = y.guards.front();
        g.feet = g.home = g.end = {104,0,-120};
        create(w, "sweep", "propeller", {100,1,-120});
        auto& rotor = y.parts[y.get("sweep")];
        rotor.spin=-.3f;
        rotor.rpm=1;
        run(w, 1);
        require(g.hp==0 && !y.fallen.empty(), "Rotating blade beyond hub");
    }
    {
        World w(data, root);
        auto& y = *w.yard;
        using B = BlockYard;
        // A miss or an enemy round hitting masonry must not confirm a player hit.
        auto shot = [&](V from, V dir, int kind, bool enemy = false) {
            y.rounds.push_back({from, dir * y.guns[kind].speed, kind, 60, enemy});
        };
        shot({22, 1.5f, -174}, front, B::Rifle, true);
        shot({30, .3f, -120}, up, B::Rifle);
        run(w, 1);
        require(y.hitMark == 0, "False hit indicator");
        shot({30, .3f, -120}, -up, B::Rifle);
        run(w,1);
        require(w.state.str("hitType")=="block","Paving is a destructible block");
        run(w,10);
        shot({22, 1.5f, -174}, front, B::Rifle);
        run(w, 1);
        require(w.state.str("hitType") == "block" && y.hitShape().inner > 0, "White open marker");
        run(w, 10);
        require(!y.hitMark && w.state.str("hitType").empty(), "Marker fades");
        create(w, "markPost", "post", {22, 0, -125});
        shot({22, 1.4f, -124}, front, B::Rifle);
        run(w, 1);
        require(w.state.str("hitType") == "block", "Player-built block confirms hit");
        auto origin = [&] { return y.guards.front().feet + up*1.4f - front; };
        shot(origin(), front, B::Rifle);
        shot({22, 1.5f, -174}, front, B::Rifle);
        run(w, 1);
        require(w.state.str("hitType") == "soldier", "Enemy red overrides white");
        float redSize = y.hitShape().outer;
        shot(origin(), front, B::Sniper);
        shot({22, 1.5f, -174}, front, B::Rifle);
        run(w, 1);
        require(w.state.str("hitType") == "kill" && y.hitShape().outer > redSize, "Large kill marker");
        auto life = y.hitMark;
        shot({22, 1.5f, -174}, front, B::Rifle);
        run(w, 1);
        require(y.hitMark == life-1 && w.state.str("hitType") == "kill", "No retrigger after kill");
        run(w, life);
        require(!y.hitMark, "Single kill pulse");
    }
    {
        World w(data, root);
        auto& y = *w.yard;
        using B = BlockYard;
        w.player.feet = {100, 0, -120};
        w.player.grounded = true;
        w.pitch = w.yaw = 0;
        y.choose(4);
        for (int gun=0; gun<B::WeaponCount; ++gun) {
            y.gun = gun;
            const auto& spec = y.guns[gun];
            auto variance = [&](float zoom) {
                y.zoom = zoom;
                y.rounds.clear();
                for (int n=0; n<32; ++n) {
                    y.ammo[gun] = spec.capacity;
                    y.loading = y.cooldown = 0;
                    y.waitRelease = false;
                    y.triggerGun(w);
                }
                V mean{};
                int count = int(y.rounds.size());
                require(count == spec.pellets*32, "Shot pattern count");
                for (auto& r : y.rounds) mean += r.v.unit();
                mean = mean / float(count);
                float total = 0;
                for (auto& r : y.rounds) total += (r.v.unit()-mean).sq();
                return total / count;
            };
            float loose = variance(0), precise = variance(1);
            require(loose > 4*precise && loose > .0005f, "Aim tightens actual shot pattern");
            y.rounds.clear();
            V at{100, 24, -120};
            y.rounds.push_back({at, front*spec.speed, gun, 120, false});
            for (int frame=0; frame<30; ++frame) y.tickRounds(w);
            require(y.rounds.size()==1 && fabsf(y.rounds[0].p.y-(at.y-spec.gravity*.125f)) < .001f,
                    "Half-second ballistic drop");
        }
        auto drop = [&](int k) {
            auto& spec = y.guns[k];
            return spec.gravity / (spec.speed * spec.speed);
        };
        require(drop(B::Sniper)<drop(B::Rifle) && drop(B::Rifle)<drop(B::Pistol) &&
                drop(B::Pistol)<drop(B::Bazooka) && drop(B::Bazooka)<drop(B::Shotgun), "Drop by ammo type");
    }
    {
        World w(data, root);
        auto& y = *w.yard;
        w.player.feet = {22, 0, -171.5f};
        w.yaw = w.pitch = 0;
        auto section = y.cover(w.player.feet + up, front, 5).wall;
        require(section >= 0, "Wall within reach");
        Input bat;
        bat.buttons = {"3", "LMB"};
        for (int i = 1; i <= 6; ++i) {
            w.tick(bat);
            run(w, 25);
            float hp = y.fort[section].hp;
            require(hp < 1 && (i < 6 ? hp > 0 : hp == 0), "Bat damages masonry in stages");
        }
        require(!y.debris.empty(), "Shattered stone");
        World copy(data, root, w.snapshot());
        require(copy.yard->debris.size() == y.debris.size(), "Shard restore");
        // The alarm now summons other guards who breach additional walls.
        // Isolate the debris already present at the time of the save.
        y.guards.clear();y.rounds.clear();
        run(w, 170);
        require(y.debris.empty(), "Shards expire");
    }
    {
        World w(data, root);
        auto& y = *w.yard;
        w.player.feet = {-7, 0, -159};
        y.rounds.push_back({{-7, 1.4f, -168}, front * 96, BlockYard::Rifle, 100, false});
        run(w, 1);
        require(y.guards[0].hp == 94 && y.guards[0].armor.points()==0 && y.armorFeedback && y.guards[0].push.z < -3, "Bullet knockback");
        y.rounds.push_back({{-7, 1.4f, -168}, front * 40, BlockYard::Bazooka, 100, false});
        run(w, 1);
        require(!y.fallen.empty() && w.player.velocity.y > 0 && y.knock.z > 0, "Shockwave launch");
        run(w, 12);
        require(y.fallen.front().p[BlockYard::Head].y > 3.1f, "Ragdoll rises");
        World copy(data, root, w.snapshot());
        require(copy.yard->fallen.size() == y.fallen.size(), "Restore airborne soldier");
        run(w, 185);
        require(!y.fallen.empty() && y.fallen.front().p[BlockYard::Head].y < 2, "Body lands");
        run(w, 80);
        require(y.fallen.empty(), "Body fades");
    }
    {
        World w(data, root);
        auto& y = *w.yard;
        int wall = y.cover({22, 1.5f, -174}, front, 3).wall;
        y.rounds.push_back({{22, 1.5f, -174}, front * 40, BlockYard::Bazooka, 100, false});
        run(w, 1);
        require(wall >= 0 && !y.fort[wall].hp && !y.debris.empty(), "Single rocket breach");
        create(w, "targetPost", "post", {12, 0, -130});
        y.rounds.push_back({{12, 1.5f, -129}, front * 40, BlockYard::Bazooka, 100, false});
        run(w, 1);
        require(y.index("targetPost") == -1, "One rocket breaks post");
    }
    {
        World w(data, root);
        auto& y = *w.yard;
        w.player.feet = {0, 0, -98};
        w.pitch = w.yaw = 0;
        Input sprint{0, 1, true};
        run(w, 20, sprint);
        require(!y.dust.empty() && y.sprintBlend > .8f, "Sprint trail");
        float before = w.player.feet.z;
        int tint = y.tint;
        sprint.buttons = {"C"};
        w.tick(sprint);
        run(w, 9);
        require(y.slideFrames && w.player.height < 1.8f && y.tint == tint, "Slide lowers hitbox");
        World copy(data, root, w.snapshot());
        require(copy.yard->slideFrames == y.slideFrames && copy.player.height == w.player.height, "Slide restore");
        run(w, 47);
        require(!y.slideFrames && w.player.height == y.fullHeight && before-w.player.feet.z>5.f, "Slide coast");
        Input duck;
        duck.push = true;
        run(w, 12, duck);
        require(w.player.height < 2.2f && y.crouch == 1 && y.pushing < 0, "Ctrl crouch");
        auto hit = y.traceRound(w, w.player.feet + up*2.4f - front*3, front, 8, true);
        require(!hit.player, "Crouch under a shot");
        run(w, 12);
        require(w.player.height == y.fullHeight, "Stand up");
        w.player.feet = {0,0,-100};
        create(w, "deleteMe", "post", {2,0,-105});
        create(w, "neighbor", "post", {3,0,-105});
        Input browse;
        browse.buttons={"BrowseTool"};
        w.tick(browse);
        require(y.palette && y.index("deleteMe")>=0 && y.index("neighbor")>=0,
                "Touching the selected hammer opens the catalogue without removing the target");
        Input closeMenu;closeMenu.buttons={"Close"};w.tick(closeMenu);
        Input middle;
        middle.buttons = {"MMB"};
        w.tick(middle);
        require(y.index("deleteMe") == -1 && y.index("neighbor") >= 0 && !y.palette, "Hammer removes target only");
        w.tick(middle);
        require(y.palette, "Hammer empty aim picker");
    }
    {
        World w(data,root);
        auto& y = *w.yard;
        y.choose(4);
        Input aim;
        aim.scopeHeld=true;
        for(int kind : {BlockYard::Shotgun,BlockYard::Pistol}){
            y.gun=kind;
            run(w,8,aim);
            require(y.zoom==1 && w.camera().fov>40, "Fast iron sights");
            run(w,8);
        }
        y.gun=BlockYard::Sniper;
        run(w,30,aim);
        require(y.zoom==1 && w.camera().fov==16 && y.ammo[y.gun]==5, "Sniper high magnification");
        aim.fireHeld=true;
        run(w,80,aim);
        require(y.shotsFired==1 && y.ammo[y.gun]==4, "Bolt action requires a new click");
    }
    {
        World w(data, root);
        auto& y = *w.yard;
        require(y.extent == 264 && y.guards.size() == 12 && y.fort.size() > 40, "Castle layout");
        V start = y.guards.front().feet;
        run(w, 45);
        require((y.guards.front().feet - start).len() > 1 && w.state.integer("alert") == 0, "Idle patrol");
        auto press = [&](string key, int hover = -1) {
            Input tap;
            tap.buttons = {key};
            tap.hover = hover;
            w.tick(tap);
        };
        press("K");
        require(w.state.yes("atCastle") && w.state.integer("alert") == 0, "Safe castle arrival");
        w.player.feet = {0, 0, -90}; // Isolate weapon timing from the live patrol.
        press("5");
        Input aim;
        aim.scopeHeld = true;
        run(w, 12, aim);
        require(y.zoom > .5f && y.zoom < 1.f && w.camera().fov < 55, "Progressive scope");
        run(w, 25, aim);
        require(w.camera().fov == 36, "Reflex sight fully aimed");
        aim.fireHeld = true;
        run(w, 13, aim);
        require(y.ammo[0] == 27 && y.shotsFired == 3 && !y.rounds.empty(), "Rifle automatic fire");
        press("R");
        require(y.loading && y.ammo[0] == 27, "Manual reload");
        run(w, 96);
        require(!y.loading && y.ammo[0] == 30 && !y.zoom, "Finish reload and release scope");
        for (int k : {1, 2, 3, 4, 0}) {
            press("MMB");
            require(y.palette, "Weapon picker");
            press("LMB", k);
            require(y.gun == k && !y.palette && y.item() == BlockYard::Gun, "Select weapon");
            run(w, 1);
            y.rounds.clear();
            press("LMB");
            require(int(y.rounds.size()) == y.guns[k].pellets && y.ammo[k] == y.guns[k].capacity - 1,
                    "Projectile count");
            if (k == 2) require(y.loading, "Empty launcher reload");
            World copy(data, root, w.snapshot());
            require(copy.yard->combatSave().dump() == y.combatSave().dump() && copy.yard->armed(),
                    "Combat restore");
            run(w, 160);
        }
    }
    {
        World w(data, root);
        auto& y = *w.yard;
        y.guards.resize(1);
        auto& g = y.guards[0];
        w.player.feet = {-7, 0, -158};
        w.yaw = 0;
        run(w, 137);
        require(y.health == 84 && g.feet.z > -162, "Swordsman charge and strike");
        Input bat;
        bat.buttons = {"3", "LMB"};
        w.tick(bat);
        run(w, 25);
        require(g.hp == 65 && g.armor.points()==0, "Bat breaks armor before health");
        w.tick(bat);
        run(w,25);
        require(g.hp==10,"Second bat hit reduces unarmored HP");
        w.tick(bat);
        run(w, 12);
        require(g.hp == 0 && w.state.integer("soldiers") == 0, "Eliminated guard");
    }
    {
        World w(data, root);
        auto& y = *w.yard;
        y.guards.erase(y.guards.begin());
        y.guards.resize(1);
        auto& g = y.guards.front();
        w.player.feet = {4, 0, -158};
        run(w, 35);
        require(g.rifle && !y.rounds.empty() && y.health == 100, "Enemy bullet travels before hit");
        run(w, 45);
        require(y.health == 92, "Rifleman damage");
        g.feet = g.home = g.end = {20, 0, -181};
        g.alert = 0;
        w.player.feet = {20, 0, -168};
        w.yaw = w.pitch = 0;
        run(w, 100);
        require(!g.alert && y.health == 92, "Wall blocks line of sight");
        Input fire;
        fire.scopeHeld = true;
        y.choose(4);
        run(w, 32, fire);
        fire.fireHeld = true;
        run(w, 182, fire);
        float weakest = 1;
        for (auto& m : y.fort)
            weakest = std::min(weakest, m.hp);
        require(g.hp == 100 && weakest > .58f && weakest < .7f && y.loading, "Cover absorbs a magazine");
        run(w, 100);
        require(!y.loading && y.ammo[0] == 30, "Automatic reload");
        run(w, 105, Input{0, 1});
        require(w.player.feet.z > -174.6f, "Player cannot walk through castle walls");
        run(w, 580, fire);
        require(w.state.integer("soldiers") == 0, "Repeated fire breaches wall");
    }
    {
        World w(data, root);
        auto& y = *w.yard;
        w.player.feet = {-7, 0, -158};
        w.pitch = -4;
        w.yaw = 0;
        y.choose(4);
        Input shoot;
        shoot.fireHeld = shoot.scopeHeld = true;
        run(w, 65, shoot);
        require(y.guards[0].hp == 0, "Aimed fire defeats a charging soldier");
        y.guards.clear();
        y.rounds.clear();
        w.player.feet = {12, 0, -120};
        w.pitch = 0;
        create(w, "shield", "post", {12, 0, -130});
        run(w, 16, shoot);
        require(piece(w, "shield").hp < 1 && piece(w, "shield").hp > .8f, "Block wear");
        run(w, 450, shoot);
        require(y.index("shield") == -1, "Sustained fire destroys ordinary block");
    }
    {
        World w(data, root);
        auto& b = *w.yard;
        auto n = b.bonds.size();
        create(w, "base", "plate", {28, 0, 0});
        create(w, "first", "brick", {31, 0, 5});
        create(w, "second", "brick", {35, 0, 7});
        attach(w, "first", "base", 0, 1);
        require(b.lastPins == 2, "Partial two-pin engagement");
        attach(w, "second", "base", 2, 0);
        require(b.lastPins == 4 && b.bonds.size() == n + 2, "Two bricks on one part");
        rejected([&] { create(w, "duplicate", "pin", piece(w, "first").p); });
        w.action(operation("grab", "first"));
        require(b.held.size() == 3, "Lift connected component");
        auto place = operation("place");
        place["at"] = A{32, .42, 0};
        place["yaw"] = 90;
        w.action(place);
        require(b.bonds.size() == n + 2 && b.held.empty(), "Rigid placement changed attachment");
        w.action(operation("detach", "first"));
        require(b.bonds.size() == n + 1, "Detach touched unrelated bond");
        w.action(operation("bond", "base", "first"));
        require(b.bonds.size() == n + 2, "Re-bond");
        auto hit = operation("impact", "first");
        hit["velocity"] = A{11, 0, 0};
        w.action(hit);
        require(piece(w, "first").hp < 1 && b.bonds.size() == n + 2, "Moderate impact wear");
        w.action(operation("repair", "first"));
        require(piece(w, "first").hp == 1 && b.bonds.back().hp == 1, "Hammer");
        hit["velocity"] = A{21, 0, 0};
        w.action(hit);
        require(b.bonds.size() == n + 1, "Impact fracture");
    }
    {
        World w(data, root);
        auto& b = *w.yard;
        run(w, 125);
        require(!b.warning && !b.breaks, "Unloaded supports must be stable");
        attach(w, "testMass", "span", 2, 0);
        run(w, 30);
        require(b.warning && piece(w, "postA").load > 1 && piece(w, "postB").hp < 1, "Overload warning");
        World saved(data, root, w.snapshot());
        run(w, 500);
        run(saved, 500);
        require(b.index("postA") < 0 && b.index("postB") < 0 &&
                (b.index("span") < 0 ? std::any_of(b.pickups.begin(),b.pickups.end(),[](const auto& drop){
                    return drop.kind==BlockYard::Deck&&drop.count>0;
                })||b.stock[BlockYard::Deck]>0 : piece(w,"span").p.y < 1),
                "Support did not collapse");
        require(w.yard->save() == saved.yard->save(), "Loaded structure diverged");
    }
    {
        World w(data, root);
        auto& b = *w.yard;
        w.action(operation("grab", "chassis"));
        require(b.held.size() == 6 && b.wires.size() == data.at("blocks").at("wires").items().size(),
                "Internal loom lost");
        auto place = operation("place");
        place["at"] = A{0, 0, 0};
        w.action(place);
        auto on = operation("switch", "helm");
        on["on"] = true;
        for (auto [a, z] :
             vector<std::pair<string, string>>{{"helm", "pack"}, {"pack", "drive"}, {"drive", "chassis"}}) {
            w.action(operation("unwire", a, z));
            rejected([&] { w.action(on); });
            w.action(operation("wire", z, a));
        }
        w.action(operation("enter", "helm"));
        w.action(on);
        run(w, 39, Input{.48f, 1});
        require(piece(w, "pack").charge < 78 && piece(w, "chassis").p.z < -1 &&
                    fabsf(piece(w, "chassis").yaw) > 1,
                "Steering and drive");
        auto save = w.snapshot();
        World copy(data, root, save);
        run(w, 12, Input{0, 1});
        run(copy, 12, Input{0, 1});
        require(piece(w, "chassis").p.json() == piece(copy, "chassis").p.json(), "Vehicle restore");
        on["on"] = false;
        w.action(on);
        double energy = piece(w, "pack").charge;
        run(w, 12);
        require(piece(w, "pack").charge == energy, "Switched off engine consumption");
        on["on"] = true;
        w.action(on);
        w.action(operation("unwire", "helm", "pack"));
        require(!piece(w, "drive").on && !piece(w, "helm").on, "Unwired motor still running");
    }
    {
        World w(data, root);
        auto sun = operation("sun");
        sun["sunlight"] = 0;
        w.action(sun);
        run(w, 30);
        require(piece(w, "cell").charge == 13, "No fuel or sunlight");
        sun["sunlight"] = 1;
        w.action(sun);
        run(w, 60);
        require(piece(w, "cell").charge > 13.5f, "Solar charge");
        w.action(operation("unwire", "panel", "cell"));
        double start = piece(w, "cell").charge;
        run(w, 30);
        require(piece(w, "cell").charge == start, "Unwired solar panel");
        w.action(operation("fuel", "genset", "can"));
        run(w, 60);
        require(w.yard->index("can") < 0 && piece(w, "cell").charge > start + 7 && piece(w, "genset").oil < 30,
                "Fuel conversion");
        w.action(operation("unwire", "genset", "cell"));
        double left = piece(w, "genset").oil;
        run(w, 60);
        require(piece(w, "genset").oil == left, "Open circuit wasted fuel");
    }
    {
        auto test = [&](float speed) {
            World w(data, root);
            w.player.feet = {-25, 0, 10};
            create(w, "loose", "brick", {-25, 1, 6}, {0, 0, speed});
            run(w, int(ceilf(2.55f * 60 / speed)) + 2);
            return std::pair(100 - w.yard->health, w.yard->knock.len());
        };
        auto slow = test(4), medium = test(13), fast = test(24);
        require(slow.first == 0 && medium.first > 0 && fast.first > medium.first &&
                    fast.second > medium.second && medium.second > 0,
                "Velocity damage");
    }
    {
        World w(data, root);
        auto press = [&](string key) {
            Input in;
            in.buttons = {key};
            w.tick(in);
        };
        auto& b = *w.yard;
        press("G");
        require(b.held.size() == 6 && w.state.yes("circuit"), "Assembly HUD lost circuit");
        press("F");
        require(b.grip < 0, "Click placement of connected assembly");
        w.player.feet = {-24, 0, 15};
        w.pitch = -28;
        w.yaw = 0;
        create(w, "built1", "brick", {-26, 0, 12});
        w.action(operation("grab", "built1"));
        w.tick({});
        require(b.grip >= 0 && b.allowed, "Build tool failed");
        press("1");
        press("Z");
        press("LMB");
        require(b.grip < 0 && piece(w, "built1").yaw == 90, "Mouse build and rotation");
        press("X");
        require(b.held.size() == 1, "Pick one piece");
        press("G");
        require(b.grip < 0 && piece(w, "built1").v.len() > 15, "Throw");
    }
    {
        World w(data, root);
        Input use;
        use.use = true;
        w.tick(use);
        Input key;
        key.buttons = {"E"};
        w.tick(key);
        run(w, 105, Input{0, 1});
        require(w.yard->breaks > 0 && !piece(w, "drive").on, "Physical crash failure");
        Scene scene(w);
        scene.collect(w, 16.f / 9);
        require(scene.instanceCount > 1000, "Missing block draw instances");
        std::cout << "Blockyard: " << scene.instanceCount << " instances; " << scene.draws.size()
                  << " batches\n";
    }
    {
        World w(data, root);
        auto& b = *w.yard;
        size_t n = b.bonds.size();
        create(w, "hanger", "pin", {-18, 0, -8});
        w.action(operation("grab", "hanger"));
        auto a = operation("attach", "span");
        a["stud"] = 0;
        a["socket"] = 2;
        a["below"] = true;
        w.action(a);
        require(b.bonds.size() == n + 1 && fabsf(piece(w, "hanger").p.y - 2.1f) < .001f,
                "Under-face attachment");
        w.action(operation("grab", "hanger"));
        auto build = operation("build");
        build["on"] = true;
        w.action(build);
        Input cancel;
        cancel.buttons = {"RMB"};
        w.tick(cancel);
        require(!b.building && b.held.size() > 1 && b.bonds.size() == n + 1,
                "Cancel deleted existing structure");
    }
    {
        World w(data, root);
        auto& b = *w.yard;
        auto count = w.state.integer("count");
        Input list;
        w.pitch=30; // Open the parts palette on clear sky.
        list.buttons = {"MMB"};
        w.tick(list);
        require(b.palette && BlockYard::cellAt(-440, 211) == 0, "Hammer palette");
        Input pick;
        pick.hover = 2;
        pick.buttons = {"LMB"};
        w.tick(pick);
        require(b.item() == BlockYard::Hammer && b.selection == BlockYard::Beam && !b.palette &&
                    b.grip < 0 && w.state.integer("count") == count, "Wheel picker created a real block");
        Input tool;
        tool.buttons = {"3"};
        w.tick(tool);
        tool.buttons = {"0"};
        w.tick(tool);
        require(b.item() == BlockYard::Bat && !b.showPlan, "Unused number keys changed tools");
        tool.buttons = {"4"};
        w.tick(tool);
        require(b.wiring && w.state.integer("slot") == 4 && !b.showPlan, "Wire shortcut");
        tool.buttons = {"1", "MMB"};
        w.tick(tool);
        require(b.palette && !b.wiring, "Tap hammer from wire mode");
        pick.buttons = {"LMB", "Paint6"};
        w.tick(pick);
        require(!b.palette && b.hammerPaint() == 6, "Select part and swatch together");
        tool.buttons = {"1"};
        w.tick(tool);
        require(b.item() == BlockYard::Hammer && b.selection == BlockYard::Beam, "Lost hammer selection");
        auto recipe = operation("recipe");
        recipe["kind"] = "beam";
        w.action(recipe);
        require(b.building && b.pending && b.grip >= 0, "Explicit preview");
        Input paint;
        paint.wheel = -1;
        paint.buttons = {"7"};
        w.tick(paint);
        require(b.turn == -90 && b.parts[b.grip].paint == 6, "Wheel rotation and preview colour");
        Input cancel;
        cancel.buttons = {"RMB"};
        w.tick(cancel);
        require(!b.building && b.grip == -1 && w.state.integer("count") == count, "Cancel left a part behind");
        w.player.feet = {-34, 0, 14};
        w.pitch = -12;
        w.yaw = 0;
        create(w, "throwBrick", "brick", {-32, 0, 9});
        w.action(operation("grab", "throwBrick"));
        w.tick({});
        require(b.grip >= 0 && !b.building && b.ghost.size() == 1 && (b.ghost[0] - w.player.feet).len() < 2.7f,
                "Hand pose");
        Input hold;
        hold.buttons = {"G"};
        hold.gHeld = true;
        w.tick(hold);
        hold.buttons.clear();
        run(w, 8, hold);
        float weak = b.throwSpeed.len();
        require(b.aimThrow && b.trajectory.size() > 4 && weak > 18, "No trajectory");
        run(w, 45, hold);
        float strong = b.throwSpeed.len();
        require(strong > weak + 18, "Throw charge");
        cancel.gHeld = true;
        w.tick(cancel);
        w.tick({});
        require(b.grip >= 0 && !b.aimThrow && b.trajectory.empty(), "Cancel threw an object");
        hold.buttons = {"G"};
        w.tick(hold);
        hold.buttons.clear();
        run(w, 62, hold);
        w.tick({});
        require(b.grip < 0 && piece(w, "throwBrick").v.len() > 47, "Release under power");
    }
    {
        World w(data, root);
        auto& b = *w.yard;
        w.player.feet = {0, 0, 3.76f};
        w.yaw = 0;
        b.parts[b.get("pack")].charge = 0;
        Input forward;
        forward.push = true;
        forward.side = .45f;
        forward.forward = 1;
        run(w, 120, forward);
        auto& car = piece(w, "chassis");
        require(b.pushing >= 0 && car.p.z < -2 && car.p.x > .3f && car.v.len() < 3 &&
                    piece(w, "pack").charge == 0,
                "Steer while pushing");
    }
    {
        World w(data, root);
        auto& b = *w.yard;
        attach(w, "spareSeat", "kit", 5, 0);
        attach(w, "spareMotor", "kit", 12, 0);
        attach(w, "spareCell", "kit", 14, 0);
        for (auto [a, z] : vector<std::pair<string, string>>{
                 {"spareSeat", "spareCell"}, {"spareCell", "spareMotor"}, {"spareMotor", "kit"}})
            w.action(operation("wire", a, z));
        w.player.feet = {25, 0, 6};
        w.action(operation("enter", "spareSeat"));
        Input engine;
        engine.use = true;
        w.tick(engine);
        run(w, 75, Input{0, 1});
        auto& car = piece(w, "kit");
        require(car.contacts == 4 && car.p.y > .54f && car.v.len() > 10 && b.breaks == 0, "Drive over decks");
        run(w, 60, Input{0, 1});
        require(car.p.z < -21 && car.p.y < .05f, "Roll off decks");
    }
    {
        World w(data, root);
        auto& b = *w.yard;
        w.player.feet = {-16, 0, 6};
        w.action(operation("enter", "pilot"));
        auto on = operation("switch", "pilot");
        on["on"] = true;
        w.action(operation("unwire", "liftCell", "rotor"));
        rejected([&] { w.action(on); });
        w.action(operation("wire", "liftCell", "rotor"));
        w.action(operation("detach", "blades"));
        rejected([&] { w.action(on); });
        w.action(operation("bond", "rotor", "blades"));
        w.action(on);
        Input ascend;
        ascend.jump = true;
        run(w, 110, ascend);
        run(w, 40, Input{.5f, 1});
        auto height = piece(w, "airframe").p.y;
        require(height > 7 && piece(w, "blades").rpm > .99f && piece(w, "liftCell").charge < 88 &&
                    piece(w, "pilot").yaw < -5,
                "Controlled flight");
        World resumed(data, root, w.snapshot());
        run(w, 10);
        run(resumed, 10);
        require(piece(w, "airframe").p.json() == piece(resumed, "airframe").p.json(), "Aircraft save");
        w.action(operation("unwire", "liftCell", "pilot"));
        run(w, 38);
        require(!piece(w, "pilot").on && piece(w, "airframe").p.y < height - 1 && b.driver >= 0,
                "Power loss in flight");
    }
    {
        World w(data, root);
        w.player.feet = {-11, 0, 16};
        w.action(operation("enter", "captain"));
        auto on = operation("switch", "captain");
        on["on"] = true;
        w.action(operation("unwire", "marineCell", "launch"));
        rejected([&] { w.action(on); });
        w.action(operation("wire", "marineCell", "launch"));
        w.action(on);
        run(w, 80, Input{.28f, 1});
        auto& p = piece(w, "launch");
        require(p.p.y > .15f && p.p.y < .8f && p.p.x > 0 && p.yaw < -95 && piece(w, "marineCell").charge < 85,
                "Outboard motor");
    }
    {
        World w(data, root);
        w.player.feet = {-32, 0, 10};
        w.pitch = -19;
        w.yaw = 0;
        create(w, "target", "brick", {-30, 0, 7});
        Input swing;
        swing.buttons = {"3", "LMB"};
        w.tick(swing);
        run(w, 10);
        require(piece(w, "target").v.len() > 10 && piece(w, "target").hp < .7f, "Bat strike");
    }
    {
        World w(data, root);
        auto& b = *w.yard;
        auto all = b.wires.size();
        bool found = false;
        for (int k = -10; k <= 10 && !found; k++)
            for (int h = -42; h <= -22 && !found; h++) {
                w.pitch = float(k);
                w.yaw = float(h);
                b.target(w);
                if (b.wireAim >= 0) {
                    auto e = b.wires[b.wireAim];
                    Input remove;
                    remove.buttons = {"Delete"};
                    w.tick(remove);
                    require(b.wires.size() + 1 == all && b.live(e.a) && b.live(e.b),
                            "Wire removal damaged blocks");
                    found = true;
                }
            }
        require(found, "Wire pick ray missed");
    }
    {
        // Face the 8-wheel hill vehicle. Its right chassis already has a live lead,
        // while the neighbour's exposed jack is just outside the engine's hit box.
        World w(data, root);
        auto& b = *w.yard;
        w.player.feet = {71.37f, 0, 74};
        const int base = b.get("hillR"), motor = b.get("hillDriveR"), pack = b.get("hillPack");
        const auto count = b.wires.size();
        auto click = [&](float pitch, float yaw, string button) {
            w.pitch = pitch;
            w.yaw = yaw;
            Input in;
            if (button == "E") in.use = true;
            else if (!button.empty()) in.buttons = {button};
            w.tick(in);
        };
        click(-5.18f, 0, "4");
        require(b.wiring && b.aim == base && b.wireAim >= 0, "Expected an occupied terminal");
        click(-5.18f, 0, "LMB");
        require(b.source == base && b.wires.size() == count, "Left click cut an existing cable");
        click(8.854f, -26.634f, "E");
        require(b.wiring && b.source < 0 && b.alreadyWired(base, motor) && b.wires.size() == count + 1,
                "Failed to connect an exposed jack");
        click(8.854f, -26.634f, "E");
        click(-5.18f, 0, "LMB");
        require(b.wires.size() == count + 1 && b.source == motor && w.state.yes("wireLinked"),
                "Duplicate click disconnected the cable");
        click(14.677f, -16.063f, "RMB");
        require(b.wiring && b.source < 0 && b.wires.size() == count && b.alreadyWired(base, pack) &&
                    !b.alreadyWired(base, motor) && b.live(base) && b.live(motor),
                "Right click should only cut the highlighted cable and keep wiring active");
        click(8.854f, -26.634f, "LMB");
        click(-40, 140, "RMB");
        require(b.wiring && b.source < 0 && b.wires.size() == count, "Empty click did not cancel the preview");
        click(-40, 140, "RMB");
        require(b.wiring && b.wires.size() == count, "Missed cut exited wiring mode");
        click(-5.18f, 0, "E");
        click(8.854f, -26.634f, "LMB");
        require(b.alreadyWired(base, motor), "Wiring after a cut");
        click(-5.18f, 0, "1");
        require(!b.wiring && b.source < 0 && b.wires.size() == count + 1, "V exit modified wiring");
    }
    {
        World w(data, root);
        Input use;
        use.use = true;
        w.tick(use);
        w.tick(use);
        auto frontId=w.yard->get("nose");
        run(w, 102, Input{0, 1});
        auto& nose=w.yard->parts[frontId];
        require(nose.hp < piece(w,"tail").hp && (nose.alive||std::any_of(w.yard->pickups.begin(),w.yard->pickups.end(),
                    [&](const auto& drop){return drop.kind==nose.type&&drop.count>0;})) && piece(w, "tail").hp < 1,
                "Front/rear impulse falloff");
        bool damaged = false;
        for (auto& p : w.yard->parts)
            if (p.id.starts_with("barrier") && p.hp < 1) damaged = true;
        require(damaged && w.yard->breaks > 0, "Missing equal reaction");
    }
    {
        World w(data, root);
        auto& b = *w.yard;
        w.player.feet = {-12, 0, 3};
        w.pitch = 9;
        w.yaw = 0;
        auto recipe = operation("recipe");
        recipe["kind"] = "pin";
        w.action(recipe);
        Input below;
        below.buttons = {"B"};
        if (!b.under) w.tick(below);
        require(b.under && b.allowed && b.lastPins > 0, "Visual underside socket selection");
        Input click;
        click.buttons = {"LMB"};
        w.tick(click);
        require(b.grip < 0 && fabsf(piece(w, "built1").p.y - 2.1f) < .01f, "Install on underside with mouse");
    }
    {
        World w(data, root);
        w.player.feet = {-32, 0, 10};
        w.pitch = -24;
        w.yaw = 0;
        auto& b = *w.yard;
        auto press = [&](string key) {
            Input button;
            button.buttons = {key};
            w.tick(button);
        };
        press("C");
        press("WheelUp");
        require(b.validPlan && b.plan.yaw == 90, "No free ground plan");
        V intended = b.plan.p;
        int colour = b.hammerPaint(), count = w.state.integer("count");
        press("LMB");
        int base = b.get("built1");
        require(b.grip < 0 && b.parts[base].paint == colour && b.parts[base].yaw == 90 &&
                    (b.parts[base].p - intended).len() < .01f && w.state.integer("count") == count + 1,
                "Hammer should place exactly once at the guide");
        b.parts[base].hp = .51f;
        press("RMB");
        require(b.parts[base].hp > .99f && w.state.integer("count") == count + 1, "Right click repair");
        press("LMB");
        int top = b.get("built2");
        require(b.groups().same(base, top), "Repeat placement did not snap to studs");
        press("3");
        auto take = operation("grab", "built2");
        take["single"] = true;
        w.action(take);
        w.pitch = 30;
        press("LMB");
        require(b.grip == top && !b.building, "Invalid placement should keep the held piece");
        w.pitch = -24;
        press("LMB");
        require(b.grip < 0 && b.item() == BlockYard::Bat && b.groups().same(base, top) &&
                    w.state.integer("count") == count + 2, "Place from hands without hammer");
    }
    {
        World w(data, root);
        create(w, "target", "brick", {-30, 0, -8});
        Body ball;
        ball.shape = Shape::sphere;
        ball.center = {-30, .49f, -11};
        ball.invMass = .3333333f;
        ball.velocity = {0, 0, 28};
        ball.half = one * .38f;
        ball.id = "native";
        int k = w.physics.add(ball);
        run(w, 6);
        require(piece(w, "target").hp < 1 && w.yard->bodyHP.num("native", 1) < 1 &&
                    w.physics.bodies[k].velocity.z < 23,
                "Native body reaction");
    }
    {
        World w(data, root);
        auto& b = *w.yard;
        b.parts[b.get("pack")].charge = 0;
        auto take = operation("grab", "pack");
        take["single"] = true;
        w.action(take);
        auto drop = operation("place");
        drop["at"] = A{29, 0, 0};
        w.action(drop);
        w.player.feet = {-16, 0, 7};
        run(w, 12);
        require(w.state.str("batteryId") == "pack" && w.state.num("charge") == 0 && !w.state.yes("charging"),
                "Empty battery changed ID or refilled");
        w.player.feet = {-6, 0, 5};
        w.action(operation("enter", "helm"));
        require(!w.state.yes("hasCell") && !w.state.yes("running") && w.state.str("batteryId").empty(),
                "Missing battery got fallback charge");
        require(w.state.integer("groundedWheels") == 4 && !w.state.yes("circuit"),
                "Unpowered chassis lost physical contact readings");
        w.action(operation("exit"));
        attach(w, "pack", "chassis", 14, 0);
        w.action(operation("enter", "helm"));
        require(w.state.yes("hasCell") && !w.state.yes("batteryLinked") && w.state.num("charge") == 0,
                "Unwired battery display");
        w.action(operation("exit"));
        auto monitor = operation("monitor", "cell");
        monitor["on"] = true;
        w.action(monitor);
        w.action(operation("fuel", "genset", "can"));
        run(w, 30);
        require(w.state.yes("charging") && fabsf(w.state.num("chargeRate") - 8.65f) < .001f,
                "Live dual charging");
        auto battery = w.state.num("charge");
        w.action(operation("grab", "cell"));
        drop["at"] = A{30, 0, 9};
        w.action(drop);
        w.player.feet = {-11, 0, 16};
        run(w, 25);
        require(w.state.str("batteryId") == "cell" && w.state.num("charge") == battery &&
                    !w.state.yes("charging"),
                "Relocated battery identity");
        World saved(data, root, w.snapshot());
        require(saved.state.str("batteryId") == "cell" && saved.state.num("charge") == battery &&
                    saved.state.yes("pinned"),
                "Lost charge on restore");
    }
    {
        using B = BlockYard;
        for (int kind : {B::Wheels, B::Boat, B::Skids}) {
            World w(data, root);
            auto& y = *w.yard;
            V origin = kind == B::Boat ? V{-8, .47f, 78} : V{-109, 0, -90};
            string key = B::catalog[kind].key;
            // Exercise the actual reticle and both placement paths on all four faces.
            for (bool held : {false, true}) {
                for (int face = 0; face < 4; ++face) {
                    World trial(data, root);
                    auto& yard = *trial.yard;
                    create(trial, "mount", key, origin);
                    trial.yaw = 90.f * face;
                    trial.pitch = -6;
                    auto q = Q::axis(up, trial.yaw * rad);
                    trial.player.feet = B::flat(origin) - q * front * 9.6f - q * right * (held ? 2.45f : 1.96f);
                    if (held) {
                        create(trial, "loose", key, B::flat(origin) + V{8, 0, 16});
                        trial.action(operation("grab", "loose"));
                    } else
                        yard.selectPart(kind);
                    run(trial, 2);
                    int n = face % 2 ? 6 : 4;
                    require(trial.state.integer(held ? "placementPins" : "hammerPins") == n &&
                                trial.state.yes(held ? "placementValid" : "hammerValid"),
                            "Snap preview matches face");
                    Input click;
                    click.buttons = {"LMB"};
                    run(trial, 1, click);
                    auto mount = yard.get("mount");
                    bool found = false;
                    for (auto& edge : yard.bonds)
                        if (edge.a == mount || edge.b == mount)
                            found |= edge.n == n &&
                                     B::coupling(yard.parts[edge.a], yard.parts[edge.b]) != B::NoCoupling;
                    require(found && yard.grip < 0, "Click commits the previewed link");
                }
            }
            create(w, "baseA", key, origin);
            auto a = y.get("baseA");
            y.aim = a;
            auto& base = y.parts[a];
            for (float angle : {0.f, 37.f, 90.f, -172.f}) {
                base.yaw = angle;
                for (V offset : {right * 4, -right * 4, front * 6, -front * 6}) {
                    V at;
                    float yaw = 0;
                    y.point = base.p + base.q() * (offset * .5f) + up * .67f;
                    y.dockFrame(kind, at, yaw);
                    require((at - base.p - base.q() * offset).len() < .001f && yaw == angle,
                            "Snap to any face in vehicle-local space");
                    B::Part other = base;
                    other.p = at;
                    int n = B::pins(base, other) + B::pins(other, base);
                    require(n == (offset.x ? 6 : 4), "Only count the matching edge once");
                    other.p.y += .12f;
                    require(!B::pins(base, other) && !B::pins(other, base), "Frames must be level");
                }
            }
            base.yaw = 0;
            y.point = base.p + up * base.spec().h;
            V plan{1, 2, 3};
            float turn = 90;
            y.dockFrame(kind, plan, turn);
            require((plan - V{1, 2, 3}).sq() == 0 && turn == 90, "Top surface keeps ordinary building");
            create(w, "baseB", key, origin + right * 4);
            create(w, "baseC", key, origin - front * 6);
            create(w, "baseD", key, origin + right * 4 - front * 6);
            require(y.lastPins == 10, "A corner closes both edges");
            auto connected = y.neighbours();
            require(connected[a].right && connected[a].tail && !connected[a].left && !connected[a].nose,
                    "Only touching faces lose exterior trim");
            V deck = origin + up * B::catalog[kind].h;
            create(w, "rigSeat", "control", deck - right + front);
            create(w, "rigCell", "battery", deck - right - front);
            w.action(operation("wire", "rigSeat", "rigCell"));
            if (kind == B::Skids) {
                // Two independent shafts provide enough lift for the 2 by 2 frame.
                for (int i : {0, 1}) {
                    V p = deck + (i ? V{5, 0, 8} : V{1, 0, -2});
                    string n = std::to_string(i);
                    create(w, "shaft" + n, "motor", p);
                    create(w, "blade" + n, "propeller", p + up * 3.25f);
                    w.action(operation("wire", "rigCell", "shaft" + n));
                }
            } else {
                if (kind == B::Wheels) {
                    create(w, "rigEngine", "engine", deck + right * 4);
                    w.action(operation("wire", "rigCell", "rigEngine"));
                }
                for (auto id : {"baseA", "baseB", "baseC", "baseD"})
                    w.action(operation("wire", "rigCell", id));
            }
            w.player.feet = origin - right * 4;
            w.action(operation("enter", "rigSeat"));
            auto start = operation("switch", "rigSeat");
            start["on"] = true;
            w.action(start);
            Input motion;
            motion.jump = kind == B::Skids;
            motion.forward = 1;
            motion.side = .34f;
            run(w, 145, motion);
            require(w.state.integer("chassisCouplers") == 4, "Frame survives a powered turn");
            const auto& first = piece(w, "baseA");
            require((first.p - origin).len() > 2 && (kind != B::Skids || first.p.y > 3), "Expanded rig moves");
            require((piece(w, "baseD").p - first.p - first.q() * V{4, 0, 6}).len() < .008f,
                    "Rigid 2 by 2 footprint");
            auto save = w.snapshot();
            int joints = 0;
            for (const auto& edge : save.at("blocks").at("links").items())
                if (edge.str("a").starts_with("base") && edge.str("kind") == "coupler") {
                    ++joints;
                    require(int(edge.at("sockets").size()) == edge.integer("pins"), "Saved socket pair count");
                }
            require(joints == 4, "All four seams saved");
            World restored(data, root, save);
            auto& copy = *restored.yard;
            require(copy.groups().same(copy.get("baseA"), copy.get("baseD")), "Expanded assembly restored");
            restored.action(operation("detach", "baseD"));
            World split(data, root, restored.snapshot());
            auto& bits = *split.yard;
            require(!bits.groups().same(bits.get("baseA"), bits.get("baseD")), "Detached frame stays loose");
        }
    }
    {
        auto start = [](World& w, string id, V feet) {
            w.player.feet = feet;
            w.action(operation("enter", id));
            auto on = operation("switch", id);
            on["on"] = true;
            w.action(on);
        };
        auto ballast = [](World& w) {
            attach(w, "flatBallastL", "flatBed", 0, 0);
            attach(w, "flatBallastR", "flatBed", 4, 0);
        };
        {
            World w(data, root);
            auto& y = *w.yard;
            start(w, "flatSeat", {109.5f, 0, 72});
            y.guards.resize(2);
            for (int i=0; i<2; ++i) {
                auto& g = y.guards[i];
                g.feet = g.home = g.end = {i ? 117.f : 111.f, 0, 40};
            }
            run(w, 157, Input{0,1});
            require(y.driver >= 0 && y.fallen.size()==2 && w.state.integer("soldiers")==0,
                    "Driven 8-wheel car hits soldiers on both sides");
        }
        auto slideCar = [&](float steer, float initialSpeed, bool braking) {
            World w(data, root);
            auto& y = *w.yard;
            start(w, "flatSeat", {109.5f, 0, 72});
            auto group = y.groups();
            for (int i = 0; i < y.size(); ++i)
                if (group.same(i, y.driver)) {
                    y.parts[i].p.z -= 42.f;
                    y.parts[i].v = front * initialSpeed;
                }
            Input turn;
            turn.side = steer;
            turn.jump = braking;
            run(w, 20, turn);
            float slip = w.state.num("sideSlip");
            bool drifting = braking && steer != 0 && initialSpeed > 10;
            require(w.state.yes("drifting") == drifting, "Drift needs speed, steering and braking");
            require(w.state.num("speed") < initialSpeed, "Braking cannot add energy");
            if (drifting) {
                require(!y.tracks.empty(), "Tyre marks follow rear contact");
                World copy(data, root, w.snapshot());
                run(copy, 4, turn);
                run(w, 4, turn);
                require((piece(copy,"flatL").v-piece(w,"flatL").v).len()<.001f, "Drift save and restore");
                run(w, 26);
                require(!w.state.yes("drifting") && fabsf(w.state.num("sideSlip")) < .2f, "Grip recovery");
            }
            return slip;
        };
        require(slideCar(1, 20, true) < -3 && slideCar(-1, 20, true) > 3, "Rear steps out in both turns");
        require(fabsf(slideCar(0, 20, true)) < .01f && fabsf(slideCar(1, 4, true)) < .1f &&
                fabsf(slideCar(1, 20, false)) < .1f, "Normal cornering and straight stops");
        auto brake = [&](int slope, bool loaded) {
            World w(data, root);
            auto& y = *w.yard;
            if (loaded) ballast(w);
            start(w, "flatSeat", {109.5f, 0, 72});
            auto group = y.groups();
            V target = slope == 0 ? V{114, 0, 25} : V{72, 0, slope * 25.f};
            target.y = y.road(target);
            for (int i = 0; i < y.size(); ++i)
                if (group.same(i, y.driver)) {
                    y.parts[i].p += target - V{114, 0, 67};
                    y.parts[i].v = front * 20.f;
                }
            Input stop;
            stop.jump = true;
            run(w, 12, stop);
            require(w.state.integer("groundedWheels") == 8 &&
                        fabsf(w.state.num("roadGrade") - slope * .2f) < .001f,
                    "Grade contact");
            auto speed = w.state.num("speed"), pressure = w.state.num("brakePressure");
            World copy(data, root, w.snapshot());
            run(copy, 6, stop);
            run(w, 6, stop);
            require(piece(w, "flatL").p.json() == piece(copy, "flatL").p.json(), "Brake restore");
            return std::pair{speed, pressure};
        };
        auto flat = brake(0, false), down = brake(-1, false), uphill = brake(1, false), loaded = brake(0, true);
        std::cout << "Braking after 0.2s from 20 m/s (level, grade -20%, grade +20%, cargo): " << flat.first
                  << " " << down.first << " " << uphill.first << " " << loaded.first << "\n";
        require(down.first > flat.first + 2 && down.second < flat.second && loaded.first > flat.first &&
                    uphill.first < flat.first,
                "Downhill brake response");
        auto drive = [&](bool twin, bool load) {
            World w(data, root);
            if (!twin) w.action(operation("unwire", "flatR", "flatDriveR"));
            if (load) ballast(w);
            start(w, "flatSeat", {109.5f, 0, 72});
            run(w, 120, Input{0, 1});
            require(w.state.integer("motors") == 1 + int(twin) && w.state.integer("axles") == 2 &&
                        w.state.integer("groundedWheels") == 8,
                    "Multi drive");
            float m = load ? 107.f : 65.f;
            require(fabsf(piece(w, "flatL").support - m * .5f) < .01f &&
                        fabsf(piece(w, "flatR").support - m * .5f) < .01f,
                    "Axle load sharing");
            return w.state;
        };
        auto a = drive(false, false), b = drive(true, false), c = drive(true, true);
        require(a.num("speed") < b.num("speed") && a.num("drainRate") < b.num("drainRate") &&
                    c.num("speed") < b.num("speed") && c.num("topSpeed") < b.num("topSpeed"),
                "Weight and motor scaling");
        World stack(data, root);
        create(stack, "boostL", "engine", {110, 2.85f, 68});
        create(stack, "boostR", "engine", {118, 2.85f, 68});
        start(stack, "flatSeat", {109.5f, 0, 72});
        run(stack, 120, Input{0, 1});
        require(stack.state.integer("motors") == 4 && stack.state.integer("installedMotors") == 4 &&
                    stack.state.num("speed") > b.num("speed") && stack.state.num("drainRate") > b.num("drainRate") &&
                    piece(stack, "boostL").on && piece(stack, "boostR").on,
                "Stacked motors must add torque and draw power");
        stack.action(operation("unwire", "flatL", "flatDriveL"));
        run(stack, 1);
        require(stack.state.integer("motors") == 2 && !piece(stack, "boostL").on, "Unpowered motor column");
        stack.action(operation("wire", "flatL", "boostL"));
        stack.action(operation("wire", "flatL", "flatDriveL"));
        run(stack, 1);
        require(stack.state.integer("motors") == 4, "Redundant cable must not double-count motors");
        World hill(data, root);
        start(hill, "hillSeat", {67.5f, 0, 72});
        run(hill, 165, Input{0, 1});
        require(hill.state.num("drainRate") > a.num("drainRate") &&
                    hill.state.num("topSpeed") < a.num("topSpeed") && piece(hill, "hillL").p.y > 3,
                "Climbing power demand");
        // Two panels face opposite ways across the skids. Rendered sockets
        // and cable endpoints must remain fixed relative to the pilot's frame.
        World solar(data, root);
        for (int side : {-1, 1}) {
            string id = side < 0 ? "panelL" : "panelR";
            auto panel = operation("spawn", id);
            panel["kind"] = "solar";
            panel["at"] = A{-21 + side * 2, 1.15f, 7};
            panel["yaw"] = -90 * side;
            solar.action(panel);
            solar.action(operation("wire", id, "liftCell"));
        }
        start(solar, "pilot", {-16, 0, 6});
        Input rise;
        rise.jump = true;
        run(solar, 160, rise);
        require(piece(solar, "airframe").p.y > 4, "Solar aircraft must take off");
        // Both melee roles used to attack the first part on the sight line
        // to the pilot, even when a helicopter was more than ten metres up.
        for (int role : {BlockYard::Sword, BlockYard::Runner}) {
            World flying(data, root);
            start(flying, "pilot", {-16, 0, 6});
            run(flying, 130, rise);
            auto& yard = *flying.yard;
            require(piece(flying, "airframe").p.y > 5, "Airborne before testing melee");
            yard.raidWave = 2;
            V below = BlockYard::flat(flying.player.feet);
            yard.guards = {yard.recruit(role, below)};
            run(flying, 95);
            require(yard.health == 100 && !yard.guards.front().breach && !yard.guards.front().windup,
                    "No hits from beneath an airborne pilot");
            for (auto id : {"pilot", "airframe", "liftCell", "rotor", "blades"})
                require(piece(flying, id).hp == 1, "Distant overhead parts are outside melee reach");
        }
        auto rigidPanels = [](World& w) {
            M base = piece(w, "airframe").visualPose();
            for (float side : {-1.f, 1.f}) {
                string id = side < 0 ? "panelL" : "panelR";
                auto& panel = piece(w, id);
                M expected = base * M::pose({side * 2, 1.15f, 0}, Q::axis(up, -side * 90.f * rad));
                M actual = panel.visualPose();
                require((actual.p - expected.p).len() < .001f && (actual.x - expected.x).len() < .001f &&
                            (actual.y - expected.y).len() < .001f &&
                            (w.yard->jack(w.yard->get(id)) - expected * panel.localJack()).len() < .001f,
                        "Helicopter attachment and cable transform drift");
            }
        };
        for (int i = 0; i < 300; ++i) {
            solar.tick(Input{i < 150 ? 1.f : -1.f, .65f});
            rigidPanels(solar);
            if (i == 120) {
                require(fabsf(piece(solar, "airframe").bank) > 5, "Aircraft should bank");
                World restored(data, root, solar.snapshot());
                rigidPanels(restored);
            }
        }
        auto dismount = [](World& w, bool flying) {
            Input hold;
            hold.use = hold.eHeld = true;
            hold.jump = flying;
            hold.forward = flying ? .45f : 0.f;
            w.tick(hold);
            hold.use = false;
            run(w, 38, hold);
            require(w.yard->driver < 0, "Long E must leave the seat");
        };
        for (bool boat : {false, true}) {
            World idle(data, root);
            string id = boat ? "captain" : "helm", battery = boat ? "marineCell" : "pack";
            start(idle, id, boat ? V{-11, 0, 16} : V{-6, 0, 5});
            dismount(idle, false);
            auto charge = piece(idle, battery).charge;
            run(idle, 60);
            require(piece(idle, id).on && piece(idle, battery).charge < charge &&
                        idle.yard->standingSeat < 0, "Idle engine and battery after exiting");
            idle.action(operation("enter", id));
            idle.tick(Input{0, 0, false, false, true});
            dismount(idle, false);
            require(!piece(idle, id).on, "Exiting must preserve an explicit ignition off");
        }
        World hover(data, root);
        start(hover, "pilot", {-16, 0, 6});
        run(hover, 140, rise);
        dismount(hover, true);
        require(hover.yard->onSeat(hover.player) && hover.state.yes("hoverActive"), "Exit onto control");
        auto targetY = piece(hover, "pilot").hoverHeight;
        World airborne(data, root, hover.snapshot());
        for (int j = 0; j < 300; ++j) {
            airborne.tick({});
            require(airborne.yard->onSeat(airborne.player) && airborne.player.grounded &&
                        piece(airborne, "blades").on && piece(airborne, "pilot").on,
                    "Standing on hovering seat after restore");
        }
        require(fabsf(piece(airborne, "pilot").p.y - targetY) < .04f &&
                    piece(airborne, "liftCell").charge < piece(hover, "liftCell").charge,
                "Unpiloted altitude control and battery");
        airborne.tick(Input{0, 0, false, false, true});
        require(airborne.yard->driver == airborne.yard->get("pilot") && piece(airborne, "pilot").on &&
                    !airborne.state.yes("hoverActive"), "Reboard without toggling ignition");
        hover.yard->parts[hover.yard->get("liftCell")].charge = .002;
        const float upward = piece(hover, "pilot").v.y;
        run(hover, 1);
        require(!piece(hover, "pilot").on && !hover.state.yes("hoverActive") &&
                    !piece(hover, "blades").on && piece(hover, "pilot").v.y < upward,
                "Power loss must immediately end hover and start decelerating");
        // Exiting during a climb leaves upward momentum, even with no lift.
        run(hover, 40);
        require(piece(hover, "pilot").v.y < 0, "Unpowered craft must fall after coasting up");
        // Local footing survives turns, heave, and the gap between adjacent
        // pieces. The worker's own commands never steer the platform.
        for (bool boat : {false, true}) {
            World ride(data, root);
            auto& yard = *ride.yard;
            V at = boat ? V{21, .42f, 99} : V{-90, 0, -10};
            create(ride, "carrier", boat ? "boat" : "wheels", at, {0, 0, -13});
            auto& body = yard.parts[yard.get("carrier")];
            body.steering = .8f;
            float top = body.spec().h;
            create(ride, "deckL", "brick", at + V{-1, top, 0}, {0, 0, -13});
            create(ride, "deckR", "brick", at + V{1, top, 0}, {0, 0, -13});
            ride.player.feet = at + V{-1, top + .75f, 0};
            ride.player.grounded = !boat; // Also cover the first tick after a warp.
            ride.yaw = 0;
            V reference{-1, .75f, 0};
            for (int frame = 0; frame < 45; ++frame) {
                ride.tick({});
                const auto& deck = piece(ride, "deckL");
                const auto& base = piece(ride, "carrier");
                V actual = base.q().inverse() * (ride.player.feet - base.p) - up * top;
                require(ride.player.grounded && yard.standingBlock == yard.get("deckL") &&
                            (actual - reference).len() < .002f && fabsf(ride.yaw - deck.yaw) < .002f &&
                            yard.hits == 0 && yard.health == 100, "Moving deck drift or self-hit");
            }
            require((piece(ride, "carrier").p - at).len() > 3, "Carrier did not move");
            run(ride, 22, Input{1, 0});
            require(yard.standingBlock == yard.get("deckR") && ride.player.grounded,
                    "Transfer to neighbouring moving block");
            World copy(data, root, ride.snapshot());
            run(copy, 15);
            require(copy.state.str("standingBlock") == "deckR", "Standing block restore");
            Input leap;
            leap.jump = true;
            copy.tick(leap);
            require(!copy.player.grounded && copy.yard->standingBlock == -1, "Jump must release platform");
            run(copy, 6);
            require(copy.player.feet.y > piece(copy, "deckR").p.y + 1, "Jump stuck to moving floor");
        }
        World workshop(data, root);
        create(workshop, "walkway", "plate", {-24, 1.15f, 5});
        create(workshop, "workbay", "plate", {-24, 1.15f, 7});
        start(workshop, "pilot", {-16, 0, 6});
        run(workshop, 160, rise);
        workshop.action(operation("exit"));
        run(workshop, 31, Input{-1, 0});
        run(workshop, 27);
        workshop.look(A{-48, -130});
        auto toolInput = [&](string button) {
            Input input;
            input.buttons = {button};
            workshop.tick(input);
        };
        require(workshop.state.str("standingBlock") == "walkway" && workshop.state.yes("hoverActive"),
                "Transfer from pilot seat to helicopter deck");
        toolInput("LMB");
        auto& yard = *workshop.yard;
        require(yard.groups().same(yard.get("built1"), yard.get("pilot")), "Mid-air hammer placement");
        yard.parts[yard.get("built1")].hp = .48f;
        toolInput("RMB");
        require(piece(workshop, "built1").hp == 1 && yard.onTop(workshop.player, yard.get("walkway")),
                "Mid-air hammer repair");
        workshop.look(A{-32, 0});
        run(workshop, 23, Input{0, -1});
        require(workshop.state.str("standingBlock") == "built1" && workshop.player.grounded,
                "Step onto new block");
        workshop.action(operation("scrap", "built1"));
        run(workshop, 25);
        require(workshop.state.str("standingBlock") == "workbay", "Reacquire floor after removal");
        auto flight = [&](bool twin, bool loaded) {
            World w(data, root);
            if (!twin) w.action(operation("unwire", "cargoCell", "rotorR"));
            if (!loaded) w.action(operation("scrap", "cargo"));
            start(w, "cargoPilot", {-75, 0, 5});
            Input climb;
            climb.jump = true;
            run(w, 120, climb);
            require(w.state.integer("rotorPairs") == 1 + int(twin), "Rotor count");
            return w.state;
        };
        auto low = flight(false, true), high = flight(true, true), light = flight(true, false);
        require(low.num("altitude") < .02f && high.num("altitude") > 4 &&
                    light.num("altitude") > high.num("altitude") + 3 &&
                    high.num("drainRate") > low.num("drainRate"),
                "Rotor load margin");
        auto boat = [&](int motors, bool loaded) {
            World w(data, root);
            if (motors == 1) w.action(operation("unwire", "ferryCell", "pontoonR"));
            if (motors == 3) {
                create(w, "extraMotor", "engine", {-23, 1.57f, 22});
                w.action(operation("wire", "extraMotor", "pontoonR"));
            }
            if (loaded) create(w, "freight", "weight", {-29, 2.17f, 22});
            start(w, "ferrySeat", {-24.8f, 0, 16.6f});
            run(w, 90, Input{0, 1});
            require(w.state.integer("marineMotors") == motors && w.state.integer("hulls") == 2,
                    "Multi-hull propulsion count");
            return w.state;
        };
        auto slow = boat(1, false), fast = boat(2, false), boost = boat(3, false), heavy = boat(2, true);
        require(slow.num("speed") < fast.num("speed") && fast.num("speed") < boost.num("speed") &&
                    slow.num("drainRate") < fast.num("drainRate") &&
                    fast.num("drainRate") < boost.num("drainRate") && heavy.num("speed") < fast.num("speed") &&
                    heavy.num("draft") > fast.num("draft"),
                "Draft and propulsion");
        for (int visit = 1; visit <= 6; visit++) {
            World w(data, root);
            Input next;
            next.buttons = {"TravelNext"};
            run(w, visit, next);
            if (visit == 5) {
                require(w.state.yes("atCastle"), "Castle missing from station tour");
                continue;
            }
            Input board;
            board.use = true;
            w.tick(board);
            string seats[] = {"hillSeat", "flatSeat", "cargoPilot", "ferrySeat", "", "helm"};
            require(w.state.str("driver") == seats[visit - 1], "Test station boarding");
        }
    }
    {
        World w(data, root);
        auto& yard = *w.yard;
        auto& parts = yard.parts;
        create(w, "extraA", "battery", {5, 0, 0});
        create(w, "extraB", "battery", {7, 0, -5});
        auto set = [&](string id, double value) { parts[yard.get(id)].charge = value; };
        w.action(operation("wire", "cell", "extraA"));
        w.action(operation("wire", "extraA", "extraB"));
        w.action(operation("wire", "extraB", "cell"));
        auto monitor = operation("monitor", "cell");
        monitor["on"] = true;
        w.action(monitor);
        set("cell", 99.99);
        set("extraA", 20);
        set("extraB", 70);
        w.action(operation("fuel", "genset", "can"));
        require(w.state.integer("batteryCount") == 3 && w.state.num("totalCapacity") == 300 &&
                    fabs(w.state.at("totalCharge").real() - 189.99) < 1.e-6,
                "Loop double counted or inspection charged cells");
        run(w, 60);
        require(piece(w, "cell").charge == 100 && fabs(piece(w, "extraA").charge - 24.32) < .0001 &&
                    fabs(piece(w, "extraB").charge - 74.32) < .0001,
                "Full cell share was not reassigned");
        require(w.state.at("batteries").size() == 3 && fabs(w.state.num("netPercentRate") - 8.65f / 3) < .0001f,
                "Bank readout");
        w.action(operation("unwire", "extraB", "cell"));
        w.action(operation("unwire", "extraA", "extraB"));
        auto removed = piece(w, "extraB").charge;
        run(w, 1);
        require(w.state.num("totalCapacity") == 200 && piece(w, "extraB").charge == removed,
                "Detached battery still charging");
        set("cell", 100);
        set("extraA", 100);
        double fuel = piece(w, "genset").oil;
        run(w, 60);
        require(piece(w, "genset").oil == fuel && !w.state.yes("charging") &&
                    w.state.num("chargePercent") == 100,
                "Fuel wasted with full bank");
    }
    {
        World w(data, root);
        auto& yard = *w.yard;
        create(w, "reserveA", "battery", {112, 2.1f, 68});
        create(w, "reserveB", "battery", {116, 2.1f, 68});
        auto set = [&](string id, double value) { yard.parts[yard.get(id)].charge = value; };
        set("flatPack", 0);
        set("reserveA", .002);
        set("reserveB", 25);
        w.action(operation("wire", "flatPack", "reserveA"));
        w.action(operation("wire", "flatPack", "reserveB"));
        w.player.feet = {109.5f, 0, 72};
        w.action(operation("enter", "flatSeat"));
        auto on = operation("switch", "flatSeat");
        on["on"] = true;
        w.action(on);
        run(w, 60);
        require(piece(w, "flatPack").charge == 0 && piece(w, "reserveA").charge == 0 &&
                    fabs(piece(w, "reserveB").charge - 24.282) < .0001 && w.state.yes("running"),
                "Reserve cell did not keep an empty primary running");
        World copy(data, root, w.snapshot());
        run(copy, 30);
        run(w, 30);
        require(copy.state.at("batteries") == w.state.at("batteries"), "Bank diverged after restore");
        w.action(operation("unwire", "flatPack", "reserveB"));
        require(!w.state.yes("running") && w.state.num("totalCapacity") == 200 &&
                    w.state.num("totalCharge") == 0,
                "Running without usable energy");
        rejected([&] { w.action(on); });
        w.action(operation("wire", "flatPack", "reserveB"));
        w.action(on);
        set("reserveB", .001);
        run(w, 1);
        require(!w.state.yes("running") && w.state.num("totalCharge") == 0, "Bank overdraft");
        set("flatPack", 100);
        set("reserveA", 100);
        set("reserveB", 100);
        create(w, "charger", "generator", {108, 0, 61});
        yard.parts[yard.get("charger")].oil = 10;
        w.action(operation("wire", "charger", "flatPack"));
        w.action(on);
        run(w, 60);
        require(w.state.num("totalCharge") == 300 && fabs(w.state.num("netRate")) < .00001 &&
                    fabs(piece(w, "charger").oil - 9.76f) < .001f,
                "Simultaneous charging and consumption");
    }
    return 0;
} catch (const std::exception& e) {
    std::cerr << e.what() << '\n';
    return 1;
}
