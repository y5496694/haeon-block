// WebAssembly ABI. Large buffers stay in linear memory, JSON carries metadata.
#include "blocks.hpp"
#include "geometry.hpp"
#include <emscripten.h>
namespace hn {
std::unique_ptr<World> world;
std::unique_ptr<Scene> scene;
J original;
string output, local;
template <class T> double address(const T* p) {
    return double(reinterpret_cast<uintptr_t>(p));
}
J start(const J& save) {
    scene.reset();
    float aspect = world ? world->viewportAspect : 1.6f;
    world = std::make_unique<World>(original, path("/game"), save);
    world->setViewportAspect(aspect);
    scene = std::make_unique<Scene>(*world);
    local = "";
    scene->prepareAvatars();
    J mats = J::list(), embedded = J::obj();
    for (auto& m : scene->materials)
        mats.push(J{{"base", m.base.json()},
                    {"scale", m.scale},
                    {"metal", m.metal},
                    {"rough", m.roughness},
                    {"glow", m.emission},
                    {"style", m.style},
                    {"accent", m.accent},
                    {"opacity", m.opacity},
                    {"albedo", m.albedo},
                    {"normal", m.normal},
                    {"orm", m.orm}});
    for (auto& [key, bytes] : scene->embedded)
        embedded[key] = A{address(bytes.data()), bytes.size()};
    return {{"materials", mats}, {"embedded", embedded}, {"stream", world->streamInfo()}};
}
J collect(float aspect, int height) {
    auto& w = *world;
    auto& s = *scene;
    w.pump();
    s.collect(w, aspect, false, height);
    auto cam = w.camera();
    A meshes, draws, lights, sounds;
    static_assert(sizeof(M) == 48 && sizeof(Vertex) == 32);
    for (int i = 0; i < int(s.meshes.size()); i++) {
        auto& m = s.meshes[i];
        bool skin = s.deformed.contains(i);
        auto& vertices = skin ? s.deformed.at(i) : m.vertices;
        meshes.push_back(A{m.version, address(vertices.data()), vertices.size(), address(m.indices.data()),
                           m.indices.size(), skin});
    }
    for (auto& d : s.draws)
        draws.push_back(A{d.mesh, d.material, address(d.transforms.data()), d.transforms.size(), d.shadow});
    for (auto& l : s.lights) {
        lights.push_back(A{l.pos.json(), l.tint.json(), l.range, l.dir.json(), l.cosAngle});
        if (lights.size() == 8) break;
    }
    for (auto& a : w.sounds)
        sounds.push_back(A{a.asset, a.db, a.loop});
    w.sounds.clear();
    static vector<uint32_t> pixels;
    J flat = J::list();
    if (w.data.has("plane")) {
        auto& p = w.data.at("plane");
        int u = p.integer("ppu");
        int fw = int(p.at("size")[0].f()) * u, fh = int(p.at("size")[1].f()) * u;
        pixels = w.draw2(fw, fh);
        flat = A{address(pixels.data()), fw, fh};
    }
    // Per-frame drawing data stays separate from gameplay state and snapshots.
    J raidMap;
    if(w.yard && !w.yard->inScene() && !w.yard->bagOpen && !w.yard->palette && !w.paused) {
        raidMap=J::list();
        auto polygon=[&](int color,std::initializer_list<V> vertices){
            A points{"p",color};
            points.reserve(2+vertices.size()*2);
            for(auto p:vertices){points.push_back(p.x);points.push_back(p.z);}
            raidMap.push(std::move(points));
        };
        auto circle=[&](int color,V p,float radius,bool ring){
            raidMap.push(A{"c",color,p.x,p.z,radius,ring});
        };
        auto label=[&](int color,V p,int px,const string& title){
            raidMap.push(A{"t",color,p.x,p.z,px,title});
        };
        w.yard->drawRaidMap(w,polygon,circle,label);
    }
    J call=J::list(),quests=J::list(),trail=J::list();
    if(w.yard){
        V waypoint=w.yard->trailPin(w,aspect);
        if(waypoint.z!=0)trail=A{waypoint.x,waypoint.y,waypoint.z};
        V b=w.yard->guardCall(w,aspect);
        if(b.z>0)call=A{b.x,b.y,BlockYard::guardCry};
        if(w.yard->quests.open)for(auto& entry:BlockYard::journal)quests.push(A{entry.title,entry.hint});
    }
    J raidPins=J::list();
    if(w.yard && w.yard->raidWave){
        for(const auto& pin:w.yard->raidPins(w,aspect))
            raidPins.push(A{pin.x,pin.y,pin.labelX,pin.meters});
    }
    return {{"flat", flat},
            {"guardCall",std::move(call)},{"questList",std::move(quests)},{"trailPin",std::move(trail)},
            {"raidPins",std::move(raidPins)},
            {"raidMap", std::move(raidMap)},
            {"frame", w.frame},
            {"look", A{w.pitch, w.yaw}},
            {"cinematic", w.shot.has("sequence")},
            {"forward", cam.forward.json()},
            {"right", cam.horizontal.json()},
            {"up", cam.vertical.json()},
            {"eye", cam.eye.json()},
            {"fov", cam.fov},
            {"far", cam.farPlane},
            {"geometry", s.virtualStats},
            {"draw", draws},
            {"meshes", meshes},
            {"lights", lights},
            {"sounds", sounds},
            {"prompt", w.prompt},
            {"message", w.caption()},
            {"won", w.won},
            {"objective", w.objective},
            {"hud", w.hud},
            {"state", w.state},{"immersed",w.immersed(cam.eye)},{"seaShade",w.seaShade(cam.eye)},
            {"stream", w.streamInfo()}};
}
J execute(const J& op) {
    auto name = op.str("op");
    if (name == "init") {
        original = readJson("/game/game.json");
        return start({});
    }
    if (name == "verifyRace") {
        if (!original.object()) original = readJson("/game/game.json");
        World sim(original, path("/game"));
        return sim.raceOperation(op);
    }
    require(world != nullptr, "Not initialized");
    auto& w = *world;
    if (name == "viewport") {
        w.setViewportAspect(op.num("aspect"));
        return true;
    }
    if (name == "tradeCatalog" && w.yard) {
        // Only public item names. A buyer's stock is private to their own session.
        J names=A{};
        for(int k=0;k<BlockYard::Count;++k)names.push(BlockYard::itemLabel(k));
        return names;
    }
    if (name == "raidBest" && w.yard) {
        w.yard->mergeRaidBest(w, BlockYard::RaidScore::read(op));
        return true;
    }
    if (name == "reset") return start({});
    if (name == "restore") return start(op.at("snapshot"));
    if (name == "peerPose" && !local.empty() && w.yard && w.state.yes("multiplayer")) {
        auto& players=op.at("players");
        if(players.has(local)){
            w.remote=players;
            w.player.feet=vec(players.at(local).at("at"));
        }
        w.look(op.at("look"));
        return true;
    }
    if (name == "replica") {
        local = op.str("id");
        w.replicate(op.at("packet"), local);
        return true;
    }
    if (name == "trial" || name == "rival") return w.raceOperation(op);
    if (name == "draw") return collect(op.num("aspect", 1.6f), op.integer("height", 720));
    if (name == "geometryPage") {
        scene->acceptGeometry({op.str("asset"), op.integer("node")}, path("/cluster.bin"));
        return true;
    }
    if (name == "stream") {
        w.pump();
        return w.streamInfo();
    }
    if (name == "page") {
        w.install(op.str("key"), op.at("page"));
        return true;
    }
    if (name == "step") {
        auto& m = op.at("move");
        Input input{m[0].f(), m[1].f(), op.yes("sprint"), op.yes("jump"), op.yes("use")};
        input.gHeld = op.yes("holdG");
        input.fireHeld = op.yes("holdFire");
        input.scopeHeld = op.yes("holdScope");
        input.eHeld = op.yes("holdE");
        input.push = op.yes("push");
        input.wheel = std::clamp(op.integer("wheel"), -8, 8);
        input.hover = op.integer("hover", -1);
        for (auto& k : op.at("buttons").items())
            input.buttons.push_back(k.text());
        w.look(op.at("look"));
        int n = std::clamp(op.integer("frames", 1), 0, 216000);
        for (int i = 0; i < n && !w.paused && local.empty(); i++) {
            w.tick(input);
            input.buttons.clear();
            if (w.yard) {
                input.use = false;
                input.wheel = 0;
            }
        }
        return w.frame;
    }
    if (name == "wind") return scene->wind(w, op);
    if (name == "pose") return scene->skeleton(w, op.str("id"), op.at("anchors"));
    if (name == "geometry") {
        scene->collect(w, op.num("aspect", 1.6f), false, op.integer("height", 720));
        return scene->virtualStats;
    }
    if (name == "audit") return scene->audit(w);
    if (name == "state" || name == "ray" || name == "sweep" || name == "inspect" || name == "contacts" ||
        name == "path")
        return w.query(op);
    w.action(op);
    return true;
}
extern "C" EMSCRIPTEN_KEEPALIVE const char* hn(const char* json) {
    try {
        output = execute(J::parse(json)).dump();
    } catch (const std::exception& e) {
        output = J{{"error", e.what()}}.dump();
    }
    return output.c_str();
}
} // namespace hn
