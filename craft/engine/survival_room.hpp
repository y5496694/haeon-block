#pragma once
#include "blocks.hpp"

namespace hn {
// One simulation thread owns the whole room. A player retains a private World
// (camera, controls, inventory, quests and health). Each planet owns exactly
// one physical scene. Loaning its containers to an avatar is constant time.
class SurvivalRoom {
    using Y = BlockYard;
    using Land = Y::Voyage;
    using Instance = std::unique_ptr<World>;
    using Party = vector<World*>;
    fs::path folder;
    J game;
    int frame=0;
    bool creative=false;
    std::map<string,Instance> online;
    std::map<string,J> away;
    std::map<int,Instance> surfaces;

    // The host and its local gateway share an ordered, reliable pipe. Cache only
    // the three arrays owned by a surface, never player inventory or controls.
    // A zone that leaves the active set always starts again with a full frame.
    struct AssemblyStream {
        vector<Y::Part> parts;
        vector<Y::Bond> bonds;
        vector<Y::Cable> wires;
        bool ready=false;

        J capture(const Y& yard){
            const auto& now=yard.parts;
            J packet=J::obj();
            // A hull reference depends on another part's ID, type and lifetime.
            // Any such change invalidates the packed live-part indices too.
            bool same=ready&&parts.size()==now.size();
            for(size_t i=0;same&&i<now.size();++i)
                same=parts[i].alive==now[i].alive&&parts[i].id==now[i].id&&parts[i].type==now[i].type;
            auto moved=[&](int i){return parts[i].p!=now[i].p||parts[i].yaw!=now[i].yaw;};
            auto movedEnd=[&](const auto& edge){return moved(edge.a)||moved(edge.b);};
            if(!same||bonds!=yard.bonds||std::any_of(bonds.begin(),bonds.end(),movedEnd)){
                packet["links"]=yard.saveLinks();
                bonds=yard.bonds;
            }
            if(!same||wires!=yard.wires||std::any_of(wires.begin(),wires.end(),movedEnd)){
                packet["wires"]=yard.saveWires();
                wires=yard.wires;
            }
            if(!same){
                packet["parts"]=yard.saveParts();
                parts=now;
                ready=true;
            }else{
                size_t row=0;
                for(size_t i=0;i<now.size();++i)if(now[i].alive){
                    if(parts[i]!=now[i]){
                        J entry=J::list();
                        entry.push(row);
                        entry.push(yard.savePart(now[i]));
                        packet["updates"].push(std::move(entry));
                        parts[i]=now[i];
                    }
                    ++row;
                }
            }
            return packet;
        }
    };
    std::map<int,AssemblyStream> assemblies;

#include "survival_trade.inl"
#include "survival_bag.inl"
    struct Visit {
        Y &a,&b;
        void exchange(){
            using std::swap;
            swap(a.townsfolk,b.townsfolk);swap(a.flagship,b.flagship);swap(a.salvage,b.salvage);swap(a.wildlife,b.wildlife);swap(a.needWildlife,b.needWildlife);
            swap(a.corridor,b.corridor);
            swap(a.parts,b.parts); swap(a.bonds,b.bonds); swap(a.wires,b.wires);
            swap(a.serial,b.serial); swap(a.seamSerial,b.seamSerial);
            swap(a.lostSupports,b.lostSupports);
            swap(a.pickups,b.pickups); swap(a.fort,b.fort); swap(a.guards,b.guards);
            swap(a.carriers,b.carriers); swap(a.castleReady,b.castleReady);
            swap(a.rounds,b.rounds); swap(a.sparks,b.sparks);
            swap(a.fallen,b.fallen); swap(a.debris,b.debris); swap(a.tracks,b.tracks);
            swap(a.foraged,b.foraged); swap(a.fields,b.fields); swap(a.lockers,b.lockers); swap(a.flow,b.flow);
            swap(a.springs,b.springs); swap(a.fluidRevision,b.fluidRevision);
            swap(a.solarClock,b.solarClock); swap(a.day,b.day);
            auto& p=a.voyage; auto& q=b.voyage;
            swap(p.skyAxis,q.skyAxis);swap(p.windows,q.windows);
            swap(p.mineKeep,q.mineKeep);swap(p.mineTowns,q.mineTowns);
            swap(p.caveKeep,q.caveKeep);swap(p.districts,q.districts); swap(p.harbors,q.harbors); swap(p.chunks,q.chunks); swap(p.edits,q.edits);
            swap(p.damage,q.damage); swap(p.grove,q.grove); swap(p.flooded,q.flooded);
            swap(p.revision,q.revision); swap(p.coastDirty,q.coastDirty);
        }
        Visit(World& avatar,World& surface):a(*avatar.yard),b(*surface.yard){exchange();}
        ~Visit(){exchange();}
        Visit(const Visit&)=delete;
    };
    Instance makeWorld(int planet,V at,const J& checkpoint={}){
        if(creative){
            auto w=std::make_unique<World>(game,folder,checkpoint,true);
            require(w->yard&&!w->yard->voyage.active,"Invalid creative world");
            return w;
        }
        J s=checkpoint;
        if(!s.object()){
            s=J{{"at",at.json()},{"spawn",at.json()},{"grounded",true},{"look",A{-16,0}},
                {"state",J::obj()},{"revision",game.str("revision")},
                {"blocks",J{{"toolLayout",2},{"playKit",J{{"survival",true}}},
                    {"voyage",J{{"planet",planet%4},{"orbital",planet>=4},{"panel",14},{"active",true},{"at",at.json()}}}}}};
        }
        require(s.at("blocks").at("playKit").yes("survival"),"Only survival worlds can join");
        auto w=std::make_unique<World>(game,folder,s,true);
        require(w->yard&&w->yard->voyage.playing(),"Missing survival world");
        w->yard->respawnShield=std::clamp(s.integer("respawnShield"),0,110);
        return w;
    }
    World& surface(int planet){
        auto& p=surfaces[planet];
        if(!p)p=makeWorld(planet,planet>=4?Land::airlock():V{1,6,1});
        return *p;
    }
    J profile(const World& w)const{
        // Called outside a visit: the profile never owns copies of resources
        // in containers, the ground, a vehicle or another player's backpack.
        J bag=w.yard->save(true);
        if(w.yard->voyage.zone())bag["surfaces"]=A{w.yard->surfaces[0]};
        auto entry=surfaces.find(w.yard->voyage.zone());
        // References in a profile must survive compaction of the parts array.
        if(entry!=surfaces.end()&&!w.local.empty()){
            auto& yard=*entry->second->yard;
            bag["ride"]=yard.name(w.yard->driver>=0?w.yard->driver:w.yard->rowing);
            int id=w.yard->standingBlock;
            if(bag.str("ride").empty()&&yard.restsOn(w.player,id)&&movingDeck(yard,id)){
                const auto& floor=yard.parts[id];
                bag["deckContact"]=J{{"id",floor.id},{"kind",floor.spec().key},
                    {"offset",(floor.q().inverse()*(w.player.feet-floor.p)).json()},
                    {"yaw",std::remainder(w.yaw-floor.yaw,360.f)}};
            }
        }
        bag["held"]=A{};bag["heldPose"]=A{};bag["placementPreview"]=A{};
        bag["building"]=false;bag["pending"]=false;bag["aimThrow"]=false;
        return {{"at",w.player.feet.json()},{"look",A{w.pitch,w.yaw}},{"velocity",w.player.velocity.json()},
                {"grounded",w.player.grounded},{"spawn",w.spawn.json()},{"blocks",std::move(bag)},
                {"state",J::obj()},{"revision",w.data.str("revision")},{"frame",w.frame},{"respawnShield",w.yard->respawnShield}};
    }
    static Input controls(const J& msg,bool first){
        Input in;
        in.side=std::clamp(msg.at("move")[0].f(),-1.f,1.f);
        in.forward=std::clamp(msg.at("move")[1].f(),-1.f,1.f);
        in.sprint=msg.yes("sprint"); in.jump=msg.yes("jump"); in.use=first&&msg.yes("use");
        in.eHeld=msg.yes("holdE"); in.gHeld=msg.yes("holdG");
        in.scopeHeld=msg.yes("holdScope"); in.fireHeld=msg.yes("holdFire"); in.push=msg.yes("push");
        in.hover=std::clamp(msg.integer("hover",-1),-1,799);
        if(first){
            in.wheel=std::clamp(msg.integer("wheel"),-8,8);
            for(const auto& k:msg.at("buttons").items()){
                auto b=k.text();
                if(b=="Title"||b=="TitlePortrait"||b=="Story"||b=="Yard"||b=="Travel"||
                   b=="TravelNext"||b=="Delete"||b.size()>24||in.buttons.size()>=16)continue;
                in.buttons.push_back(b);
            }
        }
        return in;
    }
#include "survival_takeover.inl"
    bool reclaim(World& w,World& planet,const string& id){
        if(id.empty())return false;
        auto& site=*planet.yard;
        auto& y=*w.yard;
        int wanted=site.index(id);
        if(!site.live(wanted))return false;
        auto frames=site.groups();
        auto available=[&](int i){
            if(site.wheelOwner(i))return false;
            for(auto& [_,guest]:online){
                auto& g=*guest->yard;
                if(guest.get()==&w||g.voyage.zone()!=site.voyage.zone())continue;
                if(g.driver==i||g.rowing==i)return false;
                if(site.live(g.driver)&&site.parts[g.driver].type==Y::Control&&site.parts[i].type==Y::Control&&
                   frames.same(i,g.driver))return false;
                if(std::find(g.held.begin(),g.held.end(),i)!=g.held.end())return false;
            }
            return true;
        };
        int slot=wanted;
        if(!available(slot)){
            slot=-1;
            for(int i=0;i<site.size();++i)if(site.live(i)&&site.parts[i].type==Y::Chair&&
                frames.same(i,wanted)&&available(i)){slot=i;break;}
        }
        if(!site.live(slot))return false;
        if(site.seating(slot))y.driver=slot;
        else if(site.parts[slot].type==Y::Rowboat)y.rowing=slot;
        else return false;
        w.player.feet=site.parts[slot].p+up*(y.rowing>=0?.94f:.46f);
        w.player.velocity=site.parts[slot].v;
        w.player.grounded=false;y.swimming=y.underwater=false;
        return true;
    }
    // A standing traveller has no seat claim. Keep their offset on a vehicle
    // in the private profile so a restart or a short disconnect can resume
    // on the same deck, even if its pilot continued around a bend.
    static bool movingDeck(const Y& site,int id){
        if(!site.live(id))return false;
        auto base=[&](int i){
            int t=site.parts[i].type;
            return Y::vehicleBase(t)||Y::tyre(t)||Y::railDrive(t)||Y::spaceCore(t)||
                   t==Y::FloatPod||t==Y::Rotor||t==Y::Airfoil||t==Y::Rowboat;
        };
        if(base(id))return true;
        if(site.bonds.empty())return false;
        auto groups=site.groups();
        for(int i=0;i<site.size();++i)if(site.live(i)&&base(i)&&groups.same(id,i))return true;
        return false;
    }
    void returnToDeck(World& actor,const Y& site,const J& saved)const{
        auto& player=actor.player;
        auto& rider=*actor.yard;
        if(!player.grounded||rider.onShuttle())return;
        int id=-1;
        auto reset=[&](){
            player.feet=actor.spawn;player.velocity={};player.grounded=false;
            rider.standingBlock=rider.standingSeat=-1;rider.inheritedMotion={};
        };
        if(saved.object()){
            id=site.index(saved.str("id"));
            if(!movingDeck(site,id)||site.parts[id].spec().key!=saved.str("kind")){
                reset();return;
            }
            for(auto& [_,p]:online){
                const auto& other=*p->yard;
                if(other.voyage.zone()==site.voyage.zone()&&std::binary_search(other.held.begin(),other.held.end(),id)){
                    reset();return;
                }
            }
            const auto& floor=site.parts[id];
            player.feet=floor.p+floor.q()*vec(saved.at("offset"));
            actor.yaw=std::remainder(floor.yaw+saved.num("yaw"),360.f);
        }else{
            // Older profiles only stored the world position. A part may
            // have been installed where the character previously stood.
            for(int i=0;i<site.size();++i)if(site.restsOn(player,i)&&movingDeck(site,i)){id=i;break;}
            if(id<0)return;
        }
        const auto& floor=site.parts[id];
        V origin=player.feet;
        auto fits=[&](V step){
            player.feet=origin+floor.q()*step;
            if(!site.restsOn(player,id))return false;
            for(auto& p:site.parts)if(p.alive&&Y::playerInside(p,player))return false;
            for(float dy:{.15f,player.height*.5f,player.height-.05f})
                if(site.voxelSolid(player.feet+up*dy))return false;
            rider.standingBlock=id;
            rider.standingSeat=site.seating(id)?id:-1;
            return true;
        };
        if(fits({}))return;
        // Find a nearby clear spot before the capsule solver can push the
        // avatar down through a solid deck. Never take an occupied seat.
        for(int radius=1;radius<=8;radius++)for(int k=0;k<8;k++)
            if(fits(Q::axis(up,k*tau/8)*right*(radius*.5f)))return;
        reset();
    }
    void placeArrival(World& w,bool spawn){
        int zone=w.yard->voyage.zone();
        Party peers;
        for(auto& [_,guest]:online)
            if(guest->yard->voyage.zone()==zone)peers.push_back(guest.get());
        surface(zone).yard->protectArrival(w,spawn,&peers);
    }
    void connect(const J& users){
        for(auto it=online.begin();it!=online.end();){
            if(users.has(it->first)){++it;continue;}
            std::erase_if(attempts,[&](const auto& row){return row.first==it->first||row.second.pilot==it->first;});
            displayed.erase(it->first);
            away[it->first]=profile(*it->second);
            it=online.erase(it);
        }
        for(auto& [id,msg]:users.fields())if(!online.contains(id)){
            auto cached=away.find(id);
            bool fresh=cached==away.end();
            auto actor=makeWorld(0,{.75f+1.6f*(online.size()%4),6,4.25f+1.6f*(online.size()/4)},
                                 cached==away.end()?J{}:cached->second);
            if(fresh&&creative){
                for(int i=0;i<12;++i){
                    V spot=actor->player.feet+V{-1.7f*float(i%4),0,1.7f*float(i/4)};
                    if(std::none_of(online.begin(),online.end(),[&](auto& peer){return (peer.second->player.feet-spot).sq()<1.7f;})){
                        actor->player.feet=spot;break;
                    }
                }
            }
            if(cached!=away.end()){
                auto& snapshot=cached->second.at("blocks");
                auto ride=snapshot.str("ride");
                auto& region=surface(actor->yard->voyage.zone());
                if(ride.empty())returnToDeck(*actor,*region.yard,snapshot.at("deckContact"));
                else if(!reclaim(*actor,region,ride)){
                    actor->player.feet=actor->spawn;
                    actor->player.velocity={};actor->player.grounded=false;
                }
                away.erase(cached);
            }
            // An offline reservation must never evict a passenger who boarded
            // in the meantime. Keep the seat if possible, otherwise reseat.
            auto& rider=*actor->yard;
            if(rider.skyTrip){
                bool occupied[8]{};
                for(const auto& [_,traveller]:online){
                    auto& other=*traveller->yard;
                    if(other.voyage.zone()==rider.voyage.zone()&&rider.skyTrip*other.skyTrip>0)
                        occupied[other.skySeat]=true;
                }
                if(occupied[rider.skySeat]){
                    int slot=0;
                    while(slot<8&&occupied[slot])++slot;
                    if(slot<8)rider.skySeat=slot;
                    else{rider.skyTrip=rider.landAt=0;actor->player.feet=actor->spawn;actor->player.velocity={};}
                }
            }
            // The gateway supplies this flag, outside its allowlisted browser controls.
            rider.schoolCreative=msg.yes("schoolCreative");
            rider.supplyCreative();
            actor->local=id;
            actor->frame=frame;
            placeArrival(*actor,fresh);
            online.emplace(id,std::move(actor));
        }
    }
    void navigate(World& w,int planet){
        // Leave the ship in its own orbit and return to its actual control
        // block later. The traveller takes their personal kit, never a surface.
        auto& y=*w.yard;
        bool freighter=planet>=4&&y.requestedFreighter;
        y.requestedFreighter=false;
        if(planet==y.voyage.zone()||planet<0||planet>7)return;
        std::erase_if(attempts,[&](const auto& row){return row.first==w.local||row.second.pilot==w.local;});
        auto& source=surface(y.voyage.zone());
        auto& destination=surface(planet);
        if(y.tale.stars||y.tale.hunt.active){
            Visit visit(w,source);
            if(y.tale.stars)y.standDown(w,false);
            if(y.tale.hunt.active)y.endHunt(w);
        }
        y.needEscorts=true;
        auto& home=y.surfaces[0];
        if(planet){
            home=J{{"at",w.player.feet.json()},{"driver",source.yard->name(y.driver)},
                   {"look",A{w.pitch,w.yaw}},{"bed",y.homeBed},{"spawn",y.homePoint.json()}};
        }
        y.driver=y.rowing=y.standingBlock=y.standingSeat=y.source=-1;
        y.homeBed=planet?"":home.str("bed");
        y.homePoint=planet?V{1,6,1}:vec(home.at("spawn"),{.75f,6,4.25f});
        w.spawn=y.homePoint; w.player.feet=w.spawn; w.player.velocity={};
        w.player.grounded=false;
        if(!planet){
            if(!reclaim(w,destination,home.str("driver"))&&home.str("driver").empty())
                w.player.feet=vec(home.at("at"),w.spawn);
            w.look(home.at("look"));
        }
        y.voyage.planet=planet%4;y.voyage.orbital=planet>=4;
        y.voyage.skyAxis=destination.yard->voyage.skyAxis;y.skyTrip=0; y.voyage.pos=w.player.feet;
        if(planet){
            auto& site=*destination.yard;
            site.voyage.pos=w.spawn;site.voyage.stream();
            w.spawn=y.homePoint=w.player.feet=site.transferPad(w);
            // One airlock can unload a full party. Avoid spawning a second
            // explorer inside the first person's camera, even on the same tick.
            if(y.voyage.orbital){
                float best=-1;
                for(float z:{0.f,1.7f,-1.7f})for(float x:{0.f,1.5f,-1.5f,3.f,-3.f}){
                    V candidate=(freighter?Land::freightPad():w.spawn)+V{x,0,z};
                    float free=2.25f;
                    for(const auto& [_,guest]:online)
                        if(guest.get()!=&w&&guest->yard->voyage.zone()==planet)
                            free=std::min(free,(guest->player.feet-candidate).sq());
                    if(free>best){best=free;w.player.feet=candidate;}
                }
            }
            y.voyage.pos=w.player.feet;w.pitch=freighter?-7:y.voyage.orbital?-4:-14;w.yaw=0;
        }
        y.swimming=y.underwater=false; y.meterId.clear();y.watchCell.clear();
        y.pinned=false;y.mountIndex=-1;y.inheritedMotion={};
        y.switchHeld=true; y.useFrames=0; y.knock={}; y.leaveMount(w);
        placeArrival(w,true);
        w.message.clear(); w.state=J::obj();
    }
    void simulate(World& planet,Party party,const J& users,bool first){
        auto& land=planet.yard->voyage;
        std::set<Land::Key> windows;
        for(auto* p:party)windows.insert(Land::key(Land::cell(p->player.feet.x),Land::cell(p->player.feet.z)));
        if(!creative)land.streamParty(windows);
        // Read every pilot before the single shared physics pass. Each chassis
        // chooses its own controller, regardless of the ordering of player IDs.
        for(auto* p:party){
            auto& y=*p->yard;
            auto& msg=users.at(p->local);
            if(first)p->look(msg.at("look"));
            if(!planet.yard->seating(y.driver))y.driver=-1;
            if(!planet.yard->live(y.rowing)||planet.yard->parts[y.rowing].type!=Y::Rowboat)y.rowing=-1;
            y.driveOrder=controls(msg,first);
            if(y.bagOpen||y.bigMap||y.quests.open)y.driveOrder={};
        }
        auto priority=[](World* w){
            if(w->yard->driver>=0||w->yard->rowing>=0)return -2.f;
            if(w->yard->grip>=0)return -1.f;
            return (w->player.feet-Y::castle).sq();
        };
        std::stable_sort(party.begin(),party.end(),[&](auto x,auto z){return priority(x)<priority(z);});
        Y::Firefight combat{party,{}};
        for(auto* actor:party){
            auto& w=*actor; auto& y=*w.yard;
            Visit visit(w,planet);
            y.fight=&combat;
            y.extraTurn=actor!=party.front();
            y.remoteHeld.clear(); y.reservedSeats.clear();
            for(auto* other:party)if(other!=actor){
                auto& q=*other->yard;
                y.remoteHeld.insert(q.held.begin(),q.held.end());
                if(q.driver>=0)y.reservedSeats.insert(q.driver);
                if(q.rowing>=0)y.reservedSeats.insert(q.rowing);
            }
            if(!y.seating(y.driver))y.driver=-1;
            if(y.grip>=0&&(!y.live(y.grip)||std::any_of(y.held.begin(),y.held.end(),[&](int j){return !y.live(j);}))){
                y.grip=-1;y.held.clear();y.building=y.aimThrow=false;
            }
            if(y.bagOpen&&y.station==Y::Chest){
                int j=y.index(y.chestId);
                if(!y.live(j)||(w.player.feet-y.parts[j].p).sq()>144)y.bagOpen=y.atBench=false;
            }
            auto& msg=users.at(w.local);
            y.supplyCreative();
            w.viewportAspect=std::clamp(msg.num("aspect",1.6f),.4f,3.f);
            w.frame=frame-1; y.voyage.clock=land.clock;
            Input action=controls(msg,first);
            if(first)validateBagClick(w,msg,action);
            readTakeover(w,party,action);
            w.tick(action);
            if(w.frame<frame){
                // Opening a menu cannot pause a shared world, grant immunity
                // to enemies, or stop a moving vehicle.
                w.frame=frame; ++y.voyage.clock;
                y.menuTurn=true;
                y.living(w,{}); y.hungerTick(w,{}); y.tick(w,{});
                y.menuTurn=false;
            }
            y.remoteHeld.clear();y.reservedSeats.clear();
            y.extraTurn=false;
            y.fight=nullptr;
        }
        for(auto& hit:combat.queue){
            Visit visit(*hit.victim,planet);
            auto& target=*hit.victim->yard;
            int shield=target.respawnShield;
            target.applyImpact(*hit.victim,hit);
            if(!shield&&target.respawnShield)target.protectArrival(*hit.victim,true,&party);
        }
        // Resolve competing holds after movement and damage, so a single
        // physical seat can change hands only once during this frame.
        if(!attempts.empty())for(auto* p:party)if(attempts.contains(p->local)){
            Visit visit(*p,planet);
            resolveTakeover(*p,party);
        }
        // Dispatch after all actors have fired. A late shooter must not
        // escape the witness check because their victim took the first turn.
        for(auto* p:party){
            Visit visit(*p,planet);
            if(!creative)p->yard->lawTick(*p);
        }
        ++land.clock; planet.frame=frame;
    }
    J portrait(const World& w)const{
        auto& y=*w.yard;
        return {{"at",w.player.feet.json()},{"look",A{w.pitch,w.yaw}},{"velocity",w.player.velocity.json()},
                {"grounded",w.player.grounded},{"armor",y.armor.tier},{"guard",y.armor.display()},
                {"hp",y.health},{"punch",y.hitHand},{"walk",y.walk},{"run",y.runBlend},{"swim",y.swimming},
                {"left",y.leftJab},{"armed",y.armed()},{"aim",y.zoom},{"pain",y.painTicks},
                {"ride",surfaces.at(y.voyage.zone())->yard->name(y.driver>=0?y.driver:y.rowing)},
                {"deck",surfaces.at(y.voyage.zone())->yard->name(y.standingBlock)},
                {"helm",A{y.helmPitch,y.helmYaw}},
                {"crouch",y.crouch},{"grace",y.respawnShield},{"seat",y.driver>=0||y.rowing>=0||y.onShuttle()},{"planet",y.voyage.zone()}};
    }
    J packet(World& w,int ack,bool share){
        auto& y=*w.yard;
        Visit visit(w,surface(y.voyage.zone()));
        y.voyage.pos=w.player.feet; y.voyage.stream();
        Party peers;
        for(auto& [_,other]:online)if(other->yard->voyage.zone()==y.voyage.zone())peers.push_back(other.get());
        Y::Firefight view{peers,{}};
        for(auto* peer:peers)if(peer!=&w){
            if(peer->yard->driver>=0)y.reservedSeats.insert(peer->yard->driver);
            if(peer->yard->rowing>=0)y.reservedSeats.insert(peer->yard->rowing);
        }
        y.fight=&view;y.target(w);y.sync(w);takeoverInfo(w,peers);y.fight=nullptr;
        y.reservedSeats.clear();
        rememberBag(w);
        w.state["respawnShield"]=y.respawnShield;
        w.state["multiplayer"]=true; w.state["population"]=int(online.size());
        J sounds=A{};
        for(auto& s:w.sounds)sounds.push(J{{"asset",s.asset},{"db",s.db},{"loop",s.loop}});
        w.sounds.clear();
        J extra{{"vendor",y.vendorId},{"station",y.station},{"chest",y.chestId},{"page",y.benchPage},{"row",y.planOffset},
                {"mount",y.name(y.mountIndex)},{"discard",y.discard},{"hover",y.hover},{"fire",y.armorFeedback}};
        J grid=A{},bursts=A{},goodsList=A{};
        for(int k=0;k<Y::Count;++k)if(y.stock[k]>0)goodsList.push(A{k,Y::itemLabel(k),y.stock[k]});
        extra["goods"]=std::move(goodsList);
        if(y.bagOpen)for(int i:y.handGrid)grid.push(i);
        extra["grid"]=std::move(grid);
        for(auto& e:y.sparks)bursts.push(A{e.p.json(),e.life,e.blast,e.normal.json(),e.soldier,e.fuel});
        extra["sparks"]=std::move(bursts);
        auto* proposal=offer(w.local);
        J out{{"trade",proposal?proposal->describe(frame):J{}},{"frame",frame},{"ack",ack},
              {"message",w.frame<w.messageUntil?w.message:""},{"spawn",w.spawn.json()}};
        out["sounds"]=std::move(sounds);
        out["state"]=w.state;
        out["ui"]=std::move(extra);
        out["blocks"]=y.save(true,!share);
        return out;
    }
public:
    J exportSlot(const string& uid){
        auto& actor=*online.at(uid);
        int zone=actor.yard->voyage.zone();
        J save=profile(actor);
        J worlds=A{};
        for(int i=0;i<8;++i){
            if(i==zone||!surfaces.contains(i)){worlds.push(J{});continue;}
            J b=surfaces.at(i)->yard->save(true);
            auto& paused=actor.yard->surfaces[i];
            b["pausedFeet"]=paused.at("at");b["pausedLook"]=paused.at("look");
            b["driver"]=paused.at("driver");
            worlds.push(std::move(b));
        }
        Visit visit(actor,surface(zone));
        save["blocks"]=actor.yard->save(true);
        save["blocks"]["surfaces"]=std::move(worlds);
        return save;
    }
    void seed(bool yard,const string& owner,const J& save){
        creative=yard;
        if(!save.object())return;
        auto& b=save.at("blocks");
        require(b.at("parts").array()&&b.at("playKit").yes("survival")!=creative,"Invalid mode");
        auto root=makeWorld(0,{},save);
        frame=root->frame;
        int zone=root->yard->voyage.zone();
        surfaces[zone]=std::move(root);
        away[owner]=save;
        away[owner]["blocks"]["ride"]=b.str("driver");
        if(!creative)for(int i=0;i<8;++i)if(i!=zone&&b.at("surfaces")[i].object()){
            J s=save;s["blocks"]=b.at("surfaces")[i];
            s["blocks"]["playKit"]["survival"]=true;
            surfaces[i]=makeWorld(i,{},s);
        }
    }
    SurvivalRoom(const fs::path& dir,const fs::path& checkpoint):folder(dir),game(readJson(dir/"game.json")){
        require(game.has("blocks"),"Survival requires a block world");
        if(checkpoint.empty())return;
        // Only an absent save means a fresh world. The permissive JSON accessors
        // would otherwise treat a damaged roster or planet table as empty.
        auto saved=readJson(checkpoint);
        require(saved.object()&&saved.at("profiles").object(),"Invalid room or player table");
        require(saved.str("revision")==game.str("revision")&&saved.at("version").real()==1,"Room revision mismatch");
        frame=saved.integer("frame");
        for(auto& [id,profile]:saved["profiles"].members()){
            require(profile.at("blocks").at("playKit").yes("survival"),"Invalid survival profile");
            away.emplace(id,std::move(profile));
        }
        // Early rooms can contain just a roster and no generated regions.
        auto& regions=saved.at("surfaces");
        require(!saved.has("surfaces")||regions.object(),"Invalid room regions");
        for(auto& [key,snap]:regions.fields()){
            require(key.size()==1&&key[0]>='0'&&key[0]<='7'&&snap.object(),"Invalid room region");
            int i=key[0]-'0';
            surfaces[i]=makeWorld(i,{},snap);
        }
    }
    string revision()const{return game.str("revision");}
    J checkpoint()const{
        J profiles=J::obj(),worlds=J::obj();
        for(auto& [id,p]:away)profiles[id]=p;
        for(auto& [id,p]:online)profiles[id]=profile(*p);
        for(auto& [i,p]:surfaces)worlds[std::to_string(i)]=profile(*p);
        return {{"version",1},{"revision",revision()},{"frame",frame},{"profiles",std::move(profiles)},
                {"surfaces",std::move(worlds)}};
    }
    J advance(const J& request){
        auto& users=request.at("players");
        require(users.object()&&users.size()<=12,"Invalid party size");
        connect(users);
        for(int n=0;n<std::clamp(request.integer("frames",3),0,18);++n){
            ++frame;
            if(frame%60==0)std::erase_if(protectedHelms,[&](const auto& row){return row.second<=frame;});
            std::map<int,Party> groups;
            for(auto& [_,p]:online)groups[p->yard->voyage.zone()].push_back(p.get());
            for(auto& [index,group]:groups)simulate(surface(index),group,users,n==0);
            for(auto& [_,p]:online)if(p->yard->requestedPlanet>=0){
                int destination=p->yard->requestedPlanet;p->yard->requestedPlanet=-1;
                navigate(*p,destination);
            }
        }
        tradeStep(users);
        J result{{"frame",frame},{"players",J::obj()},{"views",J::obj()}};
        const bool share=request.yes("shareAssemblies");
        if(share)result["assemblies"]=J::obj();
        else assemblies.clear();
        for(auto& [id,p]:online){
            int zone=p->yard->voyage.zone();
            auto& land=surface(zone);
            result["players"][id]=portrait(*p);
            result["views"][id]=packet(*p,users.at(id).integer("seq"),share);
            if(share){
                string key=std::to_string(zone);
                if(!result["assemblies"].has(key))result["assemblies"][key]=assemblies[zone].capture(*land.yard);
            }
        }
        if(share)std::erase_if(assemblies,[&](const auto& row){
            return !result["assemblies"].has(std::to_string(row.first));
        });
        if(request.yes("persist"))result["checkpoint"]=checkpoint();
        return result;
    }
};
} // namespace hn
