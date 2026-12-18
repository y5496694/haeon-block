#include "blocks.hpp"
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
        require(b.index("postA") < 0 && b.index("postB") < 0 && piece(w, "span").p.y < 1,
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
        float left = piece(w, "genset").oil;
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
        tool.buttons = {"2"};
        w.tick(tool);
        tool.buttons = {"9", "0", "Tab"};
        w.tick(tool);
        require(b.item() == BlockYard::Bat && !b.showPlan, "Unused number keys changed tools");
        tool.buttons = {"3"};
        w.tick(tool);
        require(b.wiring && w.state.integer("slot") == 3 && !b.showPlan, "Wire shortcut");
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
        swing.buttons = {"2", "LMB"};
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
        click(-5.18f, 0, "V");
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
        click(-5.18f, 0, "V");
        require(!b.wiring && b.source < 0 && b.wires.size() == count + 1, "V exit modified wiring");
    }
    {
        World w(data, root);
        Input use;
        use.use = true;
        w.tick(use);
        w.tick(use);
        run(w, 102, Input{0, 1});
        require(piece(w, "nose").hp < piece(w, "tail").hp && piece(w, "tail").hp < 1,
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
        press("2");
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
        for (int visit = 1; visit <= 5; visit++) {
            World w(data, root);
            Input next;
            next.buttons = {"M"};
            run(w, visit, next);
            Input board;
            board.use = true;
            w.tick(board);
            string seats[] = {"hillSeat", "flatSeat", "cargoPilot", "ferrySeat", "helm"};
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
        float fuel = piece(w, "genset").oil;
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
