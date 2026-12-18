#pragma once
#include "world.hpp"
#include <numeric>
#include <tuple>

namespace hn {
// One pitch is one world unit. Positions denote the centre of the receiver face.
// Each component is a rigid translation + yaw; individual links retain their own wear.
struct BlockYard {
    enum Kind {
        Pin,
        Brick,
        Beam,
        Plate,
        Deck,
        Post,
        Weight,
        Wheels,
        Motor,
        Battery,
        Control,
        Generator,
        Solar,
        Fuel,
        Skids,
        Rotor,
        Propeller,
        Boat,
        Count
    };
    struct Spec {
        const char *key, *label;
        int w, d;
        float h, mass, limit;
        bool studs;
        int paint;
    };
    static constexpr Spec catalog[Count] = {{"pin", "단위 블록", 1, 1, .75f, 1, 14, true, 0},
                                            {"brick", "정사각 블록", 2, 2, .75f, 3, 40, true, 1},
                                            {"beam", "가로보", 4, 1, .75f, 3, 32, true, 2},
                                            {"plate", "바닥판", 4, 2, .42f, 4, 48, true, 3},
                                            {"deck", "긴 상판", 6, 2, .6f, 6, 68, true, 0},
                                            {"post", "지지 기둥", 1, 1, 2.25f, 2, 11, true, 4},
                                            {"weight", "하중 추", 2, 2, 1.45f, 21, 120, true, 5},
                                            {"wheels", "4륜 차대", 4, 6, 1.5f, 16, 180, true, 3},
                                            {"engine", "구동 엔진", 2, 2, 1.35f, 6, 48, true, 0},
                                            {"battery", "배터리", 2, 2, 1.2f, 5, 48, false, 2},
                                            {"control", "운전 제어석", 2, 2, 1.65f, 4, 40, false, 1},
                                            {"generator", "연료 발전기", 2, 2, 1.7f, 8, 56, false, 4},
                                            {"solar", "태양광 패널", 4, 2, .86f, 4, 26, false, 3},
                                            {"fuel", "연료통", 1, 1, 1.22f, 2, 10, false, 0},
                                            {"skids", "헬기 동체", 4, 6, 1.15f, 10, 150, true, 1},
                                            {"motor", "로터 모터", 2, 2, 3.25f, 6, 42, true, 5},
                                            {"propeller", "프로펠러", 2, 2, .72f, 3, 25, false, 0},
                                            {"boat", "모터보트 선체", 4, 6, 1.2f, 12, 150, true, 3}};
    static constexpr double cellCapacity = 100.;
    static constexpr int cellsPerPage = 4, maxParts = 256;
    int batteryPage = 0;
    struct Part {
        string id;
        int type = 0, paint = 0;
        V p, v;
        float yaw = 0, hp = 1, load = 0, oil = 0, stress = 0, spin = 0;
        double charge = 0;
        bool on = false, alive = true;
        float rpm = 0, steering = 0, pitch = 0, bank = 0, frameYaw = 0;
        float hoverHeight = -1;
        std::array<float, 4> travel{};
        int contacts = 0, shaftMotors = 0;
        float support = 0, pressure = 0, grade = 0, output = 0, topSpeed = 0;
        float rating() const { return type == Solar ? .65f : type == Generator ? 8.f : 0.f; }
        V pivot;
        float lastImpulse = 0;
        double solarIn = 0, fuelIn = 0, drain = 0;
        int hitFrame = -1000;
        const Spec& spec() const { return catalog[type]; }
        V center() const { return p + up * (spec().h * .5f); }
        V half() const { return V{float(spec().w), spec().h, float(spec().d)} * .5f; }
        Q q() const { return Q::axis(up, yaw * rad); }
        // Pitch and bank belong to the vehicle. A rotated attachment keeps
        // its own mounting angle, but never changes the axes of that tilt.
        Q tilt() const {
            auto heading = Q::axis(up, frameYaw * rad);
            return heading * Q::euler({pitch, 0, bank}) * heading.inverse();
        }
        V visualPoint(V world) const {
            return p + pivot + tilt() * (world - p - pivot);
        }
        M visualPose() const {
            return M::pose(visualPoint(p), tilt() * q());
        }
        V localJack() const {
            return {type == Wheels ? -1.67f : 0, spec().h - .15f, spec().d * .5f + .14f};
        }
        V stud(int i) const {
            auto& s = spec();
            return p + q() * V{float(i % s.w) - .5f * (s.w - 1), 0, float(i / s.w) - .5f * (s.d - 1)};
        }
        bool port() const { return (type >= Wheels && type <= Solar) || type == Rotor || type == Boat; }
    };
    struct Bond {
        int a, b, n;
        float hp = 1, load = 0;
    };
    struct Cable {
        int a, b;
    };
    struct Groups {
        vector<int> root;
        explicit Groups(int n) : root(n) { std::iota(root.begin(), root.end(), 0); }
        int find(int i) {
            while (i != root[i]) {
                root[i] = root[root[i]];
                i = root[i];
            }
            return i;
        }
        void join(int a, int b) {
            a = find(a);
            b = find(b);
            root[std::max(a, b)] = std::min(a, b);
        }
        bool same(int a, int b) { return find(a) == find(b); }
    };
    // Moving native rigid bodies share impulse damage with the modular parts.
    J bodyHP = J::obj();
    vector<std::pair<int, V>> nativeStart;
    void wearBody(const Body& b, float impulse) {
        if (b.invMass <= 0 || impulse <= 10.f) return;
        bodyHP[b.id] =
            std::max(0.f, bodyHP.num(b.id, 1.f) - (impulse - 10.f) / (98.f * (1.f + .023f / b.invMass)));
    }
    vector<Part> parts;
    vector<Bond> bonds;
    vector<Cable> wires;
    int grip = -1, driver = -1, source = -1, aim = -1, selection = 1, tint = -1, serial = 0, flash = 0,
        swing = 0, stun = 0, breaks = 0, hits = 0, lastPins = 0, warning = 0;
    float health = 100, day = 1, walk = 0, reach = 11, turn = 0, extent = 48;
    V knock, point, gaitDir{0, 0, -1};
    int standingSeat = -1, standingBlock = -1;
    V inheritedMotion;
    bool releaseMove = false, releaseJump = false;
    bool wiring = false, allowed = false;
    enum Tool { Hammer = Count, Bat };
    static constexpr int tools[] = {Hammer, Bat};
    static constexpr const char* labels[Count + 2] = {
        "단위",   "블록",   "가로보", "바닥판", "상판", "기둥", "추",     "차대", "엔진", "배터리",
        "제어석", "발전기", "태양광", "연료통", "동체", "모터", "회전날", "보트", "망치", "배트"};
    int slot = 0, batFrames = 0, throwFrames = 0, pushing = -1, useFrames = 0, hover = -1,
        originalPaint = -1;
    Part plan;
    bool showPlan = false, validPlan = false, planUnder = false;
    int planPins = 0;
    bool palette = false, dismantle = false, below = false, under = false, pending = false;
    V water, waterHalf, hill;
    float yardGravity = 19.f;
    // The renderer, tyres, walking controller and throw predictor sample the same test hill.
    float road(V p) const {
        if (hill.y <= 0) return 0;
        float along = sat((50.f - fabsf(p.z - hill.z)) / 45.f);
        float across = sat((27.f - fabsf(p.x - hill.x)) / 18.f);
        return hill.y * along * across;
    }
    float gradient(V p, V direction) const {
        return (road(p + direction * 1.89f) - road(p - direction * 1.89f)) / 3.78f;
    }
    static float slopeSin(float grade) { return grade / sqrtf(1.f + grade * grade); }
    static float thrust(float mass, int motors, float traction) {
        return std::min(32.f * traction, 800.f * motors / mass);
    }
    bool afloat(V p) const {
        return waterHalf.x > 0 && waterHalf.z > 0 && fabsf(p.x - water.x) < waterHalf.x &&
               fabsf(p.z - water.z) < waterHalf.z;
    }
    static int cellAt(float x, float y) {
        x += 452;
        y -= 205;
        if (x < 0 || x >= 910 || y < 0 || y >= 420 || fmodf(x, 182.f) > 174 || fmodf(y, 105.f) > 97) return -1;
        return int(y / 105) * 5 + int(x / 182);
    }
    bool building = false, aimThrow = false, strong = false, chargingThrow = false;
    int wireAim = -1;
    float throwPower = .5f;
    static V wirePoint(V a, V b, float t) {
        return mix(a, b, t) + up * (4 * t * (1 - t) * std::min(2.5f, (a - b).len() * .35f + .53f));
    }
    V jack(int i) const {
        auto& b = parts[i];
        return b.visualPose() * b.localJack();
    }
    // The visible jack is outside the body's box. Pick it separately without letting a
    // wire in front of it steal the add action, or reaching through intervening blocks.
    void aimJack(const Camera& c, float range) {
        if ((!wiring && source < 0) || driver >= 0 || grip >= 0 || palette) return;
        for (int i = 0; i < size(); ++i) {
            if (!live(i) || !parts[i].port()) continue;
            V d = jack(i) - c.eye;
            float along = dot(d, c.forward);
            if (along <= .2f || along > range) continue;
            float radius = std::clamp(along * .022f, .22f, .33f);
            if ((d - c.forward * along).sq() > radius * radius) continue;
            aim = i;
            range = along;
        }
    }
    bool portAimed() const { return live(aim) && parts[aim].port(); }
    bool alreadyWired(int a, int b) const {
        if (a > b) std::swap(a, b);
        for (auto e : wires)
            if (e.a == a && e.b == b) return true;
        return false;
    }
    void aimWire(const Camera& c, float range) {
        wireAim = -1;
        if (driver >= 0 || grip >= 0 || palette || (!wiring && source >= 0)) return;
        float best = 1e9f;
        for (int k = 0; k < int(wires.size()); k++) {
            auto e = wires[k];
            V a = jack(e.a), b = jack(e.b), p = a;
            for (int j = 1; j <= 12; j++) {
                V q = wirePoint(a, b, j / 12.f), d = q - p;
                V projected = d - c.forward * dot(d, c.forward);
                float t = sat(dot(c.eye - p, projected) / std::max(1e-8f, projected.sq()));
                V closest = p + d * t - c.eye;
                float along = dot(c.forward, closest);
                if (along > .2f && along < range) {
                    float miss = (closest - c.forward * along).len();
                    // At a crossing prefer the strand under the reticle, then the nearer one.
                    float score = miss / along + along * .00003f;
                    if (miss < .155f && score < best) {
                        wireAim = k;
                        best = score;
                    }
                }
                p = q;
            }
        }
    }
    void cancelThrow() {
        chargingThrow = aimThrow = strong = false;
        throwPower = .5f;
        trajectory.clear();
        collisionTarget.clear();
    }
    float runBlend = 0, driveInput = 0;
    V throwSpeed, landing;
    vector<V> trajectory;
    string collisionTarget, meterId, watchCell;
    bool pinned = false;
    int item() const { return tools[slot]; }
    int hammerPaint() const { return tint >= 0 ? tint : catalog[selection].paint; }
    vector<int> held;
    vector<V> ghost;
    vector<float> angles;
    // World-space snap guide is independent of the pose locked to the hands.
    vector<V> placement;
    vector<float> placementYaw;
    bool carryValid = false, carryUnder = false;
    int carryPins = 0;
    static constexpr float dt = 1.f / 60;
    int size() const { return int(parts.size()); }
    bool live(int i) const { return i >= 0 && i < size() && parts[i].alive; }
    string name(int i) const { return live(i) ? parts[i].id : ""; }
    int index(const string& id) const {
        for (int i = 0; i < size(); i++)
            if (live(i) && parts[i].id == id) return i;
        return -1;
    }
    int get(string id) const {
        int i = index(id);
        require(i >= 0, "Unknown block: " + id);
        return i;
    }
    static int type(const string& key) {
        for (int i = 0; i < Count; i++)
            if (key == catalog[i].key) return i;
        throw std::runtime_error("Unknown part: " + key);
    }
    static V flat(V p) { return {p.x, 0, p.z}; }
    bool carrying(int i) const { return std::find(held.begin(), held.end(), i) != held.end(); }
    bool motorContact(const Bond& e) const {
        int kind = parts[e.a].type;
        return e.hp > 0 && e.n > 0 && parts[e.b].type == kind &&
               (kind == Motor || (kind == Rotor && e.n == 4));
    }
    Groups groups(bool electric = false) const {
        Groups g(size());
        if (electric)
            for (auto e : wires)
                g.join(e.a, e.b);
        // A snapped motor connector conducts only while the joint exists. Never
        // turn a chassis or arbitrary supporting plate into a power cable.
        for (const auto& e : bonds)
            if (!electric || motorContact(e)) g.join(e.a, e.b);
        return g;
    }
    // SAT against upright oriented boxes. Returns minimum translation axis (a -> b).
    static float overlap(const Part& a, const Part& b, V& normal) {
        V d = b.center() - a.center(), A = a.half(), B = b.half();
        float depth = A.y + B.y - fabsf(d.y);
        if (depth < -.001f || fabsf(d.x) > 8 || fabsf(d.z) > 8) return -1;
        normal = up * (d.y < 0 ? -1.f : 1.f);
        auto u = a.q() * right, v = a.q() * front, r = b.q() * right, s = b.q() * front;
        for (V axis : {u, v, r, s}) {
            float proj = dot(d, axis);
            float pen = A.x * fabsf(dot(u, axis)) + A.z * fabsf(dot(v, axis)) + B.x * fabsf(dot(r, axis)) +
                        B.z * fabsf(dot(s, axis)) - fabsf(proj);
            if (pen < depth) {
                depth = pen;
                normal = axis * (proj < 0 ? -1.f : 1.f);
            }
        }
        return depth;
    }
    bool blocked(const Part& a, int omit = -1, bool skipHeld = false) const {
        if (!std::isfinite(a.p.sq()) || a.p.y < road(a.p) - .002f || a.p.y > 100 || fabsf(a.p.x) > extent ||
            fabsf(a.p.z) > extent)
            return true;
        V n;
        for (int i = 0; i < size(); i++)
            if (live(i) && i != omit && !(skipHeld && carrying(i)) && overlap(a, parts[i], n) > .002f)
                return true;
        return false;
    }
    // Ordered front-to-rear connection. Merely driving into a bumper never
    // creates a bond. Only an explicit snap can latch these four sockets.
    static bool tandem(const Part& a, const Part& b) {
        if (a.type != Wheels || b.type != Wheels ||
            fabsf(std::remainder(a.yaw - b.yaw, 360.f)) > .02f) return false;
        V d = a.q().inverse() * (b.p - a.p);
        return fabsf(d.x) < .01f && fabsf(d.y) < .003f && fabsf(d.z - a.spec().d) < .01f;
    }
    static int pins(const Part& a, const Part& b) {
        if (tandem(a, b)) return a.spec().w;
        auto& s = a.spec();
        auto& t = b.spec();
        if (!s.studs || fabsf(a.p.y + s.h - b.p.y) > .003f || fabsf(std::remainder(a.yaw - b.yaw, 90.f)) > .02f)
            return 0;
        if (flat(a.p - b.p).sq() > 65) return 0;
        int n = 0;
        for (int j = 0; j < s.w * s.d; j++) {
            V p = b.q().inverse() * (a.stud(j) - b.p);
            float x = p.x + (t.w - 1) * .5f, z = p.z + (t.d - 1) * .5f;
            if (x > -.003f && z > -.003f && x < t.w - .997f && z < t.d - .997f &&
                fabsf(x - roundf(x)) < .003f && fabsf(z - roundf(z)) < .003f)
                n++;
        }
        return n;
    }
    int link(int a, int b) {
        for (auto& e : bonds)
            if ((e.a == a && e.b == b) || (e.b == a && e.a == b)) return 0;
        int n = pins(parts[a], parts[b]);
        if (!n) {
            std::swap(a, b);
            n = pins(parts[a], parts[b]);
        }
        if (n) bonds.push_back({a, b, n});
        return n;
    }
    int connect(int i) {
        int n = 0;
        for (int j = 0; j < size(); j++)
            if (live(j) && i != j) n += link(i, j);
        return n;
    }
    void isolate(int i) {
        std::erase_if(bonds, [&](Bond e) { return e.a == i || e.b == i; });
        parts[i].on = false;
    }
    void uncable(int i) {
        std::erase_if(wires, [&](Cable e) { return e.a == i || e.b == i; });
        if (source == i) source = -1;
    }
    void cable(int a, int b, bool remove = false) {
        require(a != b && parts[a].port() && parts[b].port(), "전원 단자가 있는 서로 다른 부품을 선택하세요");
        if (a > b) std::swap(a, b);
        for (auto it = wires.begin(); it != wires.end(); ++it)
            if (it->a == a && it->b == b) {
                require(remove, "이미 연결된 전선입니다");
                wires.erase(it);
                return;
            }
        require(!remove, "전선이 없습니다");
        require(wires.size() < 2048, "전선 한도 2048개");
        require((parts[a].p - parts[b].p).len() <= 13.001f, "전선 길이 초과 · 최대 13 m");
        wires.push_back({a, b});
    }
    int add(const J& j, bool restoring = false) {
        Part p;
        p.id = j.str("id");
        p.type = type(j.str("kind"));
        p.p = vec(j.at("at"));
        p.v = vec(j.at("velocity"));
        p.yaw = std::remainder(j.num("yaw"), 360.f);
        p.paint = j.integer("paint", p.spec().paint);
        p.charge = p.type == Battery ? std::clamp(j.at("charge").real(40), 0., cellCapacity) : 0;
        p.oil = p.type == Generator || p.type == Fuel
                    ? std::clamp(j.num("fuel", p.type == Fuel ? 30.f : 0.f), 0.f, 120.f)
                    : 0;
        require(!p.id.empty() && index(p.id) < 0 && p.paint >= 0 && p.paint < 7 && p.v.len() <= 150 &&
                    std::isfinite(p.yaw),
                "Invalid block ID, colour or velocity");
        require(restoring ? std::isfinite(p.p.sq()) : !blocked(p), "블록이 겹치거나 작업장을 벗어납니다");
        if (restoring) {
            p.hp = sat(j.num("hp", 1));
            p.on = j.yes("on");
            p.stress = j.num("stress");
            p.spin = j.num("spin");
            p.rpm = sat(j.num("rpm"));
            p.steering = j.num("steering");
            p.pitch = j.num("pitch");
            p.bank = j.num("bank");
            p.frameYaw = j.num("frameYaw", p.yaw);
            p.hoverHeight = j.num("hoverHeight", -1);
            p.pivot = vec(j.at("pivot"));
            p.lastImpulse = j.num("impulse");
            p.hitFrame = j.integer("hitFrame", -1000);
            for (int k = 0; k < 4; k++)
                p.travel[k] = j.at("travel")[k].f();
            p.contacts = j.integer("contacts");
            p.support = j.num("supportedMass");
            p.pressure = sat(j.num("brakePressure"));
            p.grade = j.num("grade");
            p.topSpeed = j.num("topSpeed");
            p.load = j.num("load");
        }
        int i = 0;
        while (i < size() && live(i))
            i++;
        if (i == size()) {
            require(size() < maxParts, "블록 한도 256개");
            parts.push_back(p);
        } else
            parts[i] = p;
        if (!restoring && j.yes("snap", true)) {
            lastPins = connect(i);
            // A part fitted in motion starts with the velocity of its mount.
            if (lastPins && !j.has("velocity"))
                for (auto& edge : bonds)
                    if (edge.a == i || edge.b == i) {
                        parts[i].v = parts[edge.a == i ? edge.b : edge.a].v;
                        break;
                    }
        }
        return i;
    }
    static void note(World& w, string msg, const char* sound = "click") {
        w.message = msg;
        w.messageUntil = w.frame + 105;
        if (w.sounds.size() < 48 && w.data.at("assets").has(sound)) w.sounds.push_back({sound, -6, false, ""});
    }
    void lift(int i, bool single) {
        require(grip < 0 && driver < 0, "들고 있는 조립체를 먼저 놓으세요");
        if (single) isolate(i);
        auto g = groups();
        held.clear();
        for (int j = 0; j < size(); j++)
            if (live(j) && g.same(i, j)) {
                held.push_back(j);
                parts[j].v = {};
                parts[j].on = false;
                parts[j].rpm = 0;
                parts[j].pitch = parts[j].bank = 0;
                parts[j].pivot = {};
                parts[j].travel = {};
            }
        // Tethers to fixed stations unplug. Internal cables stay with a lifted vehicle.
        std::erase_if(wires, [&](Cable e) { return carrying(e.a) != carrying(e.b); });
        if (parts[i].type == Battery) {
            meterId = watchCell = parts[i].id;
            pinned = true;
        } else if (parts[i].port() || parts[i].type == Skids) {
            meterId = parts[i].id;
            pinned = false;
        }
        grip = i;
        originalPaint = parts[i].paint;
        cancelThrow();
        pending = false;
        turn = 0;
        below = under = false;
        wiring = false;
        building = false;
        aimThrow = false;
        batFrames = 0;
        swing = 0;
        source = -1;
        allowed = false;
    }
    void preview(V at, float targetAngle) {
        ghost.clear();
        angles.clear();
        allowed = true;
        lastPins = 0;
        auto q = Q::axis(up, (targetAngle - parts[grip].yaw) * rad);
        for (int j : held) {
            Part t = parts[j];
            t.p = at + q * (t.p - parts[grip].p);
            t.yaw = std::remainder(t.yaw + targetAngle - parts[grip].yaw, 360.f);
            ghost.push_back(t.p);
            angles.push_back(t.yaw);
            if (blocked(t, -1, true)) allowed = false;
            for (int k = 0; k < size(); k++)
                if (live(k) && !carrying(k)) lastPins += pins(t, parts[k]) + pins(parts[k], t);
        }
    }
    void release(V velocity = {}, bool snap = true) {
        require(grip >= 0 && allowed && ghost.size() == held.size(), "놓을 공간이 부족합니다");
        for (size_t k = 0; k < held.size(); k++) {
            auto& b = parts[held[k]];
            b.p = ghost[k];
            b.yaw = angles[k];
            b.v = velocity;
        }
        if (snap) {
            auto firstNew = bonds.size();
            for (int j : held)
                connect(j);
            for (size_t k = firstNew; k < bonds.size(); ++k) {
                auto& edge = bonds[k];
                if (carrying(edge.a) == carrying(edge.b)) continue;
                auto& anchor = parts[carrying(edge.a) ? edge.b : edge.a];
                for (int j : held) parts[j].v = anchor.v;
                break;
            }
        }
        grip = -1;
        held.clear();
        ghost.clear();
        angles.clear();
        building = aimThrow = false;
        trajectory.clear();
        allowed = false;
        turn = 0;
    }
    void refuel(int gen, int tank) {
        auto& g = parts[gen];
        auto& t = parts[tank];
        require(g.type == Generator && t.type == Fuel && t.oil > 0, "발전기와 연료통을 선택하세요");
        require(!carrying(gen) && (!carrying(tank) || held.size() == 1), "연료통 한 개를 들어 넣으세요");
        require(carrying(tank) || (g.p - t.p).len() <= 5, "연료통을 가까이 옮기세요");
        float use = std::min(120 - g.oil, t.oil);
        require(use > 0, "연료가 가득 찼습니다");
        g.oil += use;
        t.oil -= use;
        if (t.oil < .0001f) {
            isolate(tank);
            uncable(tank);
            t.alive = false;
            if (carrying(tank)) {
                grip = -1;
                held.clear();
                ghost.clear();
                angles.clear();
                building = aimThrow = false;
                trajectory.clear();
                allowed = false;
            }
        }
    }
    struct Circuit {
        int motor = -1, cell = -1, car = -1, rotor = -1, blade = -1, hull = -1;
        vector<int> motors, axles, rotors, blades, hulls, shaftCounts;
        float mass = 0;
        bool aircraft() const { return rotor >= 0 && blade >= 0; }
        bool complete() const { return cell >= 0 && (aircraft() || hull >= 0 || (motor >= 0 && car >= 0)); }
    };
    Circuit bus(int seat, Groups& g, Groups& net) const {
        Circuit c;
        // Each aligned rotor shaft has at most one motor directly beneath it.
        // Zero is the terminator. Indices are stored plus one to include part 0.
        std::array<int, maxParts> shaft{}, blade{};
        for (const auto& e : bonds)
            if (parts[e.a].type == Rotor && e.n == 4 && e.hp > 0) {
                if (parts[e.b].type == Propeller) blade[e.a] = e.b + 1;
                if (motorContact(e)) shaft[e.b] = e.a + 1;
            }
        for (int j = 0; j < size(); j++)
            if (live(j) && g.same(seat, j)) {
                c.mass += parts[j].spec().mass;
                if (!net.same(seat, j)) continue;
                auto& p = parts[j];
                if (p.type == Wheels) {
                    if (c.car < 0) c.car = j;
                    c.axles.push_back(j);
                }
                if (p.type == Boat) {
                    if (c.hull < 0) c.hull = j;
                    c.hulls.push_back(j);
                }
                if (p.type == Motor) {
                    c.motor = j;
                    c.motors.push_back(j);
                }
                if (p.type == Rotor && blade[j]) {
                    c.rotor = j;
                    c.blade = blade[j] - 1;
                    c.blades.push_back(c.blade);
                    int count = 0;
                    for (int k = j; k >= 0; k = shaft[k] - 1) {
                        c.rotors.push_back(k);
                        ++count;
                    }
                    c.shaftCounts.push_back(count);
                }
                // The mounted battery anchors the circuit. Energy belongs to the entire wired bank.
                if (p.type == Battery && c.cell < 0) c.cell = j;
            }
        return c;
    }
    void switchOn(int i, bool value) {
        require(parts[i].type == Control && !carrying(i), "제어석을 선택하세요");
        if (value) {
            auto g = groups(), net = groups(true);
            auto c = bus(i, g, net);
            require(c.complete(), "배선 확인 · 차량은 엔진과 차대, 헬기는 모터와 회전날이 필요합니다");
            double stored = 0;
            for (int k = 0; k < size(); k++)
                if (live(k) && parts[k].type == Battery && net.same(i, k)) stored += parts[k].charge;
            require(stored > 0, "연결된 배터리가 모두 방전됐습니다");
            for (int j = 0; j < size(); j++)
                if (live(j) && parts[j].type == Control && g.same(i, j)) parts[j].on = false;
        }
        parts[i].on = value;
        parts[i].hoverHeight = -1;
    }
    struct BatteryBank {
        vector<int> cells, panels, generators;
        vector<std::pair<int, Circuit>> loads;
        double stored = 0, requested = 0;
    };

    // One interval is solved once per electrical component. Limiting cells take
    // only what they can accept or supply. Their share goes to the rest immediately.
    template <typename Limit, typename Apply>
    static double distribute(const vector<int>& ids, double amount, Limit limit, Apply apply) {
        if (amount <= 0 || ids.empty()) return 0;
        vector<std::pair<double, int>> limits;
        for (int id : ids) {
            double room = limit(id);
            if (room > 0) limits.emplace_back(room, id);
        }
        std::sort(limits.begin(), limits.end());
        double remaining = amount;
        auto count = limits.size();
        for (auto [available, id] : limits) {
            double share = std::min(available, remaining / double(count--));
            apply(id, share);
            remaining -= share;
        }
        return amount - remaining;
    }

    float requestedPower(const Circuit& c, int i, float throttle) const {
        float rate = c.aircraft() ? (1.6f + (driver == i ? fabsf(throttle) * 1.3f + driveInput : 0.f))
                                  : (.36f + (driver == i ? fabsf(throttle) * 2.4f : 0.f));
        if (c.aircraft()) {
            float n = float(c.rotors.size());
            rate *= n * (.72f + .28f * std::clamp(c.mass / (28.f * n), .5f, 2.f));
        } else if (c.hull >= 0) {
            float n = float(c.hulls.size() + c.motors.size());
            rate *= n * (.8f + .2f * std::clamp(c.mass / (21.f * n), .5f, 4.f));
        } else {
            // Uphill work adds mass * g * sin(angle) to the requested tractive effort.
            float grade = gradient(parts[c.car].p, parts[c.car].q() * front);
            float gas = driver == i && driveInput == 0 ? throttle : 0.f;
            float motors = float(c.motors.size());
            float load = std::clamp(c.mass / (37.f * motors), .5f, 5.f);
            float climb = std::max(0.f, slopeSin(grade) * gas);
            rate = motors * (.36f + fabsf(gas) * 2.4f * (.8f + .2f * load)) +
                   2.4f * c.mass * yardGravity * climb / 800.f;
        }

        return rate;
    }

    void balance(BatteryBank& bank, float step) {
        if (bank.cells.empty()) return;
        const double interval = step > 0 ? step : dt;
        const double demand = bank.requested * interval;
        const double space = std::max(0., cellCapacity * bank.cells.size() - bank.stored);
        // Use the available sunlight first. Fuel is consumed only for delivered power.
        auto produce = [&](const vector<int>& ids, double amount) {
            return distribute(
                ids, amount,
                [&](int id) {
                    const auto& p = parts[id];
                    return p.type == Solar ? day * p.rating() * interval
                                           : std::min(p.oil * 3., p.rating() * interval);
                },
                [&](int id, double energy) {
                    auto& p = parts[id];
                    p.output = float(energy / interval);
                    p.on = energy > 0;
                    if (step > 0 && p.type == Generator) p.oil = std::max(0.f, float(p.oil - energy / 3.));
                });
        };
        double solar = produce(bank.panels, space + demand);
        double fuel = produce(bank.generators, space + demand - solar);
        double supplied = solar + fuel;
        // During a zero-duration inspection rates are projected, never committed.
        std::array<double, maxParts> received{};
        double accepted = distribute(
            bank.cells, std::min(space, supplied), [&](int id) { return cellCapacity - parts[id].charge; },
            [&](int id, double energy) { received[id] = energy; });
        double bypass = std::clamp(supplied - accepted, 0., demand);
        distribute(
            bank.cells, demand - bypass, [&](int id) { return parts[id].charge + received[id]; },
            [&](int id, double energy) { parts[id].drain = energy; });
        double remaining = 0;
        for (int k : bank.cells) {
            auto& cell = parts[k];
            double input = received[k], used = cell.drain;
            if (step > 0) {
                cell.charge = std::clamp(cell.charge + input - used, 0., cellCapacity);
                if (cell.charge < 1.e-10) cell.charge = 0;
                if (cellCapacity - cell.charge < 1.e-10) cell.charge = cellCapacity;
            }
            double through = bypass / double(bank.cells.size());
            double rate = (input + through) / interval;
            cell.solarIn = supplied > 0 ? rate * solar / supplied : 0.;
            cell.fuelIn = supplied > 0 ? rate * fuel / supplied : 0.;
            cell.drain = (used + through) / interval;
            cell.on = input > used;
            remaining += cell.charge;
        }
        for (auto& [id, c] : bank.loads) {
            bool running = remaining > 0;
            parts[id].on = running;
            if (c.aircraft()) {
                for (int k : c.rotors)
                    parts[k].on = running;
                for (size_t k = 0; k < c.blades.size(); ++k) {
                    auto& blade = parts[c.blades[k]];
                    blade.on = running;
                    blade.shaftMotors = running ? c.shaftCounts[k] : 0;
                }
            } else {
                for (int k : c.hulls)
                    parts[k].on = running;
                for (int k : c.motors)
                    parts[k].on = running;
                for (int k : c.axles)
                    parts[k].on = running;
            }
        }
    }

    void power(float step, float throttle) {
        std::erase_if(wires, [&](Cable e) { return (parts[e.a].p - parts[e.b].p).len() > 13.001f; });
        auto g = groups(), net = groups(true);
        std::map<int, BatteryBank> banks;
        for (int i = 0; i < size(); ++i) {
            auto& p = parts[i];
            if (p.type != Control) p.on = false;
            p.shaftMotors = 0;
            p.solarIn = p.fuelIn = p.drain = p.output = 0;
            if (!live(i) || carrying(i)) continue;
            if (p.type == Battery) {
                auto& bank = banks[net.find(i)];
                bank.cells.push_back(i);
                bank.stored += p.charge;
            } else if (p.type == Generator)
                banks[net.find(i)].generators.push_back(i);
            else if (p.type == Solar)
                banks[net.find(i)].panels.push_back(i);
        }
        for (int i = 0; i < size(); ++i)
            if (live(i) && parts[i].type == Control && parts[i].on) {
                auto c = bus(i, g, net);
                auto& bank = banks[net.find(i)];
                if (!c.complete() || bank.stored <= 0 || carrying(i)) {
                    parts[i].on = false;
                    continue;
                }
                bank.requested += requestedPower(c, i, throttle);
                bank.loads.emplace_back(i, std::move(c));
            }
        for (auto& [_, bank] : banks)
            balance(bank, step);
        for (auto& p : parts)
            if (p.type == Control && !p.on) p.hoverHeight = -1;
    }
    // Apply a normal impulse at one face. Compute all paths before removing any joints.
    // The shortest bond path and inward depth both attenuate transmitted shock.
    void damage(World& w, int i, float momentum, V dir, bool direct = false) {
        if (!live(i) || carrying(i) || momentum <= 10.f) return;
        auto& p = parts[i];
        V inward = dir.unit();
        vector<int> todo{i}, dist(size(), -1);
        dist[i] = 0;
        for (size_t at = 0; at < todo.size(); at++) {
            int k = todo[at];
            for (auto& e : bonds) {
                int j = e.a == k ? e.b : e.b == k ? e.a : -1;
                if (j >= 0 && dist[j] < 0) {
                    dist[j] = dist[k] + 1;
                    todo.push_back(j);
                }
            }
        }
        float shock = momentum - 10.f;
        int chassisCount = 0;
        vector<float> force(size());
        for (int k : todo) {
            auto& b = parts[k];
            chassisCount += b.type == Wheels;
            float depth = std::max(0.f, dot(b.center() - p.center(), inward));
            float loss = powf(.5f, float(dist[k])) / (1 + .29f * depth);
            force[k] = shock * loss;
            b.lastImpulse = force[k];
            b.hitFrame = w.frame;
            float armour = 1.f + .023f * b.spec().mass;
            float wear = std::min(.94f, force[k] / (98.f * armour));
            b.hp = std::max(.025f, b.hp - wear);
            b.stress = std::max(b.stress, sat(force[k] / 60));
        }
        for (auto& e : bonds)
            if (dist[e.a] >= 0) {
                float resistance = 22 + 12.f * sqrtf(float(e.n));
                // Reinforced end locks and multi-stud mounts carry chassis impacts.
                if (tandem(parts[e.a], parts[e.b])) resistance *= 4.f;
                else if (chassisCount > 1 && (parts[e.a].type == Wheels || parts[e.b].type == Wheels) && e.n >= 2)
                    resistance *= 1.65f;
                e.hp -= std::max(force[e.a], force[e.b]) / resistance;
            }
        int lost = 0;
        std::erase_if(bonds, [&](Bond e) {
            if (e.hp > 0) return false;
            lost++;
            return true;
        });
        if (lost) {
            breaks += lost;
            p.v += inward * std::min(6.f, shock * .035f) + up * 1.25f;
            note(w, "충격으로 결합 분리  × " + std::to_string(lost), "crack");
        }
        if (direct && p.hp <= .026f && i != driver) {
            isolate(i);
            uncable(i);
            p.alive = false;
            breaks++;
            note(w, "파괴 · " + string(p.spec().label), "crack");
        }
    }
    void batStrike(World& w, int i) {
        require(live(i) && !carrying(i) && grip < 0 && driver < 0, "배트로 칠 블록을 선택하세요");
        auto& p = parts[i];
        V origin = w.player.feet + up * 1.4f;
        V nearest = p.center() + p.q() * clamp(p.q().inverse() * (origin - p.center()), -p.half(), p.half());
        require((nearest - origin).len() < 4.6f, "배트가 닿도록 가까이 다가가세요");
        V dir = (flat(p.center() - origin).unit() + up * .33f).unit();
        damage(w, i, 72.f, dir, true);
        if (live(i)) p.v += dir * std::min(44.f, 72.f / p.spec().mass);
        note(w, p.alive ? "강타 · " + string(p.spec().label) : "파괴 · " + string(p.spec().label), "crack");
    }
    void repair(World& w, int i) {
        auto& p = parts[i];
        p.hp = 1;
        p.stress = 0;
        for (auto& e : bonds)
            if (e.a == i || e.b == i) {
                e.hp = 1;
                parts[e.a].stress = 0;
                parts[e.b].stress = 0;
            }
        swing = 23;
        note(w, "수리 완료 · " + string(p.spec().label), "hammer");
    }
    // Load flows downhill once per frame. Each contact shares the weight by
    // stud count, including loose weights resting on a supported slab.
    void strain(World& w) {
        auto mechanical = groups();
        vector<int> order;
        vector<float> weight(size());
        for (int i = 0; i < size(); i++)
            if (live(i)) {
                auto& p = parts[i];
                p.stress = std::max(0.f, p.stress - dt * .44f);
                p.load = 0;
                p.support = 0;
                if (!carrying(i)) {
                    weight[i] = p.spec().mass;
                    order.push_back(i);
                }
            }
        std::stable_sort(order.begin(), order.end(), [&](int a, int b) { return parts[a].p.y > parts[b].p.y; });
        for (auto& e : bonds)
            e.load = 0;
        vector<int> fail;
        // Split vertical reactions between chassis in the same rigid frame, biased by
        // the load above each chassis and by the number of tyres still in contact.
        std::map<int, vector<int>> frames;
        for (int i : order)
            if (parts[i].type == Wheels) frames[mechanical.find(i)].push_back(i);
        for (int i : order) {
            auto& p = parts[i];
            if (p.type == Wheels) {
                auto& axles = frames[mechanical.find(i)];
                if (!axles.empty()) {
                    float total = 0, load = 0, supported = 0;
                    for (int a : axles) {
                        auto& wheel = parts[a];
                        total += weight[a];
                        wheel.support = 0;
                        for (auto pad : wheelPatches(a, mechanical))
                            if (pad.h - wheel.p.y >= -.54f) wheel.support += .25f;
                        supported += wheel.support;
                        load += weight[a] * wheel.support;
                    }
                    for (int a : axles) {
                        auto& wheel = parts[a];
                        if (supported > 0)
                            weight[a] = total * wheel.support *
                                        (.5f / supported + .5f * weight[a] / std::max(.001f, load));
                        wheel.support = weight[a];
                    }
                    axles.clear();
                }
            }
            float above = std::max(0.f, weight[i] - p.spec().mass);
            float ratio = above / p.spec().limit;
            p.load = ratio;
            if (ratio > 1) p.hp -= dt * std::min(2.f, .34f * (ratio - 1) + .135f);
            if (p.hp <= 0) fail.push_back(i);
            if (p.type == Wheels && p.v.y <= 3) {
                auto patches = wheelPatches(i, mechanical);
                int count = 0;
                for (auto pad : patches)
                    if (pad.h - p.p.y >= -.42f) count++;
                for (auto pad : patches)
                    if (pad.id >= 0 && pad.h - p.p.y >= -.42f) weight[pad.id] += weight[i] / std::max(1, count);
                continue;
            }
            if (p.p.y < .002f) continue;
            struct Foot {
                int id, n, link;
            };
            vector<Foot> feet;
            int total = 0;
            for (int k = 0; k < int(bonds.size()); k++) {
                auto& e = bonds[k];
                if (e.b != i || tandem(parts[e.a], parts[e.b])) continue;
                feet.push_back({e.a, e.n, k});
                total += e.n;
            }
            if (!total)
                for (int j : order) {
                    auto& b = parts[j];
                    V n;
                    if (fabsf(b.p.y + b.spec().h - p.p.y) < .012f && overlap(p, b, n) >= -.001f && n.y < -.9f) {
                        feet.push_back({j, 1, -1});
                        total++;
                    }
                }
            for (auto f : feet) {
                float share = weight[i] * f.n / float(total);
                weight[f.id] += share;
                if (f.link < 0) continue;
                auto& e = bonds[f.link];
                float span = flat(p.p - parts[f.id].p).len();
                float leverage = feet.size() == 1 ? 1 + span * .28f : 1;
                e.load = share * leverage / (f.n * 19.f);
                if (e.load > 1) e.hp -= dt * (e.load - .9f) * .5f;
                float risk = std::max(e.load, 1 - e.hp);
                if (risk > .68f || e.hp < .56f) {
                    p.stress = std::max(p.stress, .8f);
                    parts[f.id].stress = std::max(parts[f.id].stress, .8f);
                }
            }
        }
        std::erase_if(bonds, [&](Bond e) {
            if (e.hp > 0) return false;
            breaks++;
            parts[e.b].v += V{2, 1, 0};
            note(w, "결합부 파손 · 하중을 분산하세요", "crack");
            return true;
        });
        for (int i : fail) {
            auto& b = parts[i];
            isolate(i);
            uncable(i);
            b.alive = false;
            if (source == i) source = -1;
            if (driver == i) driver = -1;
            breaks++;
            note(w, "지지대 압괴 · " + b.id, "crack");
        }
    }
    void hit(World& w, V velocity, float mass) {
        float speed = velocity.len();
        if (stun || speed <= 5.5f) return;
        float impact = (speed - 5.5f) * std::clamp(mass * .365f, .3f, 3.5f);
        knock = flat(velocity).unit() * std::min(38.f, impact * 1.08f);
        w.player.velocity.y = std::clamp(impact * .53f + velocity.y * .12f, 2.f, 17.f);
        w.player.grounded = false;
        health = std::max(0.f, health - impact * 2.4f);
        stun = 32;
        flash = 20;
        hits++;
        note(w, "충돌!  체력 -" + std::to_string(int(impact * 2.4f + .5f)), "crack");
        if (health <= 0) {
            health = 100;
            knock = {};
            w.player.feet = w.spawn;
            w.player.velocity = {};
            stun = 110;
            note(w, "작업장 입구에서 다시 시작합니다", "crack");
        }
    }
    // Each tyre has its own contact patch, travel and load path into the blocks below it.
    struct Patch {
        float h = 0;
        int id = -1;
    };
    std::array<Patch, 4> wheelPatches(int i, Groups& group) const {
        auto& b = parts[i];
        std::array<Patch, 4> result{};
        for (int k = 0; k < 4; k++) {
            V pos = b.p + b.q() * V{(k / 2 ? 1.f : -1.f) * 1.97f, 0, (k % 2 ? 1.f : -1.f) * 1.89f};
            result[k].h = road(pos);
            for (int j = 0; j < size(); j++)
                if (live(j) && !carrying(j) && !group.same(i, j)) {
                    auto& block = parts[j];
                    float y = block.p.y + block.spec().h;
                    if (y <= result[k].h || y - b.p.y > .81f || b.p.y - y > .75f || block.v.y > 2.f) continue;
                    V delta = block.q().inverse() * (pos - block.p), half = block.half();
                    V edge = flat(delta - clamp(delta, -half, half));
                    // A round tyre rolls onto the edge before its centre crosses it.
                    float r = std::max(0.f, edge.len() - .23f);
                    if (r > .78f) continue;
                    float support = y + sqrtf(std::max(0.f, .78f * .78f - r * r)) - .78f;
                    if (support > result[k].h) result[k] = {support, j};
                }
        }
        return result;
    }
    struct Rigid {
        vector<int> ids;
        float mass = 0, minY = 1e5f;
        V v;
        int axle = -1, blade = -1, hull = -1, motors = 0, controller = -1;
        vector<int> axles, blades, hulls;
        V pivot;
        float roadLevel = 0;
        bool rolling = false;
    };
    void turnAssembly(Rigid& r, V pivot, float steer) {
        auto q = Q::axis(up, steer * rad);
        for (int i : r.ids) {
            auto& b = parts[i];
            b.p = pivot + q * (b.p - pivot);
            b.yaw = std::remainder(b.yaw + steer, 360.f);
        }
    }
    void suspension(World& w, Rigid& r, Groups& g, bool piloted, const Input& input) {
        auto& axle = parts[r.axle];
        V heading = axle.q() * front, side = axle.q() * right;
        float plane = 0, load = 0, driven = 0, frontOffset = 0, rearOffset = 0;
        int n = 0;
        bool push = false;
        for (int i : r.axles) {
            r.pivot += parts[i].p;
            float offset = dot(parts[i].p - axle.p, heading);
            frontOffset = std::max(frontOffset, offset);
            rearOffset = std::min(rearOffset, offset);
            push |= pushing == i && !parts[i].on;
        }
        r.pivot = r.pivot / float(r.axles.size());
        r.roadLevel = road(r.pivot);
        float grade = gradient(r.pivot, heading);
        float camber = gradient(r.pivot, side);
        float pitch = 0, bank = 0;
        for (int i : r.axles) {
            auto& wheel = parts[i];
            auto pads = wheelPatches(i, g);
            wheel.contacts = 0;
            for (int k = 0; k < 4; k++) {
                auto patch = pads[k];
                V offset = wheel.q() * V{(k / 2 ? 1.f : -1.f) * 1.97f, 0, (k % 2 ? 1.f : -1.f) * 1.89f};
                float depth = patch.h - wheel.p.y - (road(wheel.p + offset) - r.roadLevel);
                if (depth >= -.42f) {
                    plane += depth;
                    wheel.contacts++;
                    n++;
                }
                wheel.travel[k] = std::clamp(depth, -.42f, .81f);
            }
            if (wheel.on) driven += wheel.contacts * .25f;
            load += wheel.support;
            auto& t = wheel.travel;
            pitch += (t[0] + t[2] - t[1] - t[3]) / 7.56f;
            bank += (t[2] + t[3] - t[0] - t[1]) / 7.88f;
            float steerInput = piloted || push ? input.side : 0;
            wheel.steering += (steerInput - wheel.steering) * .23f;
        }
        float count = float(r.axles.size());
        float traction = n / (4.f * count);
        float mass = std::max(r.mass, load);
        float gradeTotal = grade + pitch / count;
        axle.pitch += (atanf(gradeTotal) * deg - axle.pitch) * .31f;
        axle.bank += (atanf(camber + bank / count) * deg - axle.bank) * .31f;
        r.rolling = n > 0 && r.v.y < 6;
        if (!r.rolling) return;
        float h = plane / n;
        if (r.v.y >= -6.f) {
            r.v.y += std::clamp(240 * h - 26 * r.v.y, -w.physics.gravity, 88.f) * dt;
            if (fabsf(h) < .0002f && fabsf(r.v.y) < .01f) r.v.y = 0;
            if (h > .24f) {
                float step = h - .24f;
                for (int j : r.ids)
                    parts[j].p.y += step;
                r.pivot.y += step;
                r.minY += step;
                for (int j : r.axles)
                    for (auto& travel : parts[j].travel)
                        travel -= step;
            }
        } else
            r.v.y -= w.physics.gravity * dt;

        // Motor thrust and rolling resistance compete with downslope gravity.
        // Drag limits speed continuously, including after disconnecting a drive unit.
        float v = dot(r.v, heading);
        bool brake = piloted && input.jump;
        float drive = piloted && !brake ? input.forward : 0.f;
        float pull = thrust(mass, r.motors, driven / count);
        float slope = w.physics.gravity * slopeSin(gradeTotal);
        float top = sqrtf(std::max(0.f, (pull - slope - .55f) / .025f));
        float downhill = sat(-(v < 0 ? -grade : grade) * 5.f);
        float delay = .11f + .16f * sat(mass / (72.f * count)) + .49f * downhill;
        float pressure = brake ? sat(axle.pressure + dt / delay) : std::max(0.f, axle.pressure - dt * 10);
        float braking = std::min(34.f, 1160.f * count / mass) * traction * pressure;
        float effort = drive * pull;
        if (drive < 0 && v < -10) effort *= sat((v + 13.f) / 3.f);
        v += (effort - slope) * dt;
        float coast = push ? 0.f : drive == 0 && !brake ? (piloted ? 1.4f : 2.4f) : .55f;
        float loss = (coast + .025f * v * v + braking) * dt;
        v = std::copysign(std::max(0.f, fabsf(v) - loss), v);
        if (push) {
            float muscle = std::clamp(102.f / mass, .35f, 4.f);
            v += std::clamp(input.forward * 2.45f - v, -muscle * dt, muscle * dt);
            v = std::clamp(v, -2.45f, 2.45f);
        }
        // At the same steering angle a longer wheelbase traces a wider arc.
        // Side-by-side axles keep the original steering response.
        float wheelbase = 3.78f + frontOffset - rearOffset;
        float steer = -axle.steering * std::clamp(v * .3f, -1.f, 1.f) * dt * 86 * traction *
                      (3.78f / wheelbase);
        float slip = dot(r.v, side);
        turnAssembly(r, r.pivot, steer);
        if (piloted) w.yaw += steer;
        if (push) w.yaw = axle.yaw;
        for (int j : r.axles) {
            auto& wheel = parts[j];
            wheel.spin = std::remainder(wheel.spin + v * dt / .78f, tau);
            wheel.pressure = pressure;
            wheel.grade = grade;
            wheel.topSpeed = top;
        }
        r.v = up * r.v.y + axle.q() * front * v +
              axle.q() * right * (slip * (1 - traction * (brake ? .15f : .32f)));
    }
    void liftRotor(World& w, Rigid& r, bool piloted, const Input& input) {
        auto& blade = parts[r.blade];
        float lift = 0;
        for (int i : r.blades) {
            auto& b = parts[i];
            // Extra motors spin up the same shaft faster, without duplicating the blade area.
            b.rpm = sat(b.rpm + dt * (b.on ? 1.55f * sqrtf(float(b.shaftMotors)) : -2.1f));
            b.spin = std::remainder(b.spin + b.rpm * dt * 28.f, tau);
            if (b.on) lift += b.rpm * b.rpm;
            r.pivot += b.p;
        }
        r.pivot = r.pivot / float(r.blades.size());
        // Each motor and four-pin propeller pair can support 48 mass units at full RPM.
        float margin = 48.f * lift / r.mass;
        float authority = sat(margin);
        float climb = piloted ? (input.jump     ? 15.f * sat((margin - 1.f) * .82f)
                                 : input.sprint ? -5.f
                                                : 0.f)
                              : 0.f;
        float yaw = piloted ? -input.side * 83.f * dt * authority : 0;
        // The altitude controller requests lift through the same rotor limits
        // as the pilot. An unpowered or overloaded aircraft can still descend.
        bool altitudeHold = !piloted && live(r.controller) && parts[r.controller].hoverHeight >= 0;
        if (altitudeHold) {
            const auto& seat = parts[r.controller];
            climb = std::clamp(1.4f * (seat.hoverHeight - seat.p.y), -5.f, 5.f);
        }
        float drive = piloted ? input.forward : 0;
        float gravity = w.physics.gravity;
        float accel = std::clamp(gravity + 3.7f * (climb - r.v.y), 0.f, gravity * margin);
        r.v.y += dt * (accel - gravity);
        if (r.minY > 67) r.v.y = std::min(r.v.y, 0.f);
        if (r.minY > road(r.pivot) + .07f) {
            turnAssembly(r, r.pivot, yaw);
            if (piloted) w.yaw += yaw;
            auto heading = piloted ? parts[driver].q() * front : blade.q() * front;
            r.v += (heading * (drive * 19.f) - flat(r.v)) * ((altitudeHold ? 3.8f : 1.35f) * dt * authority);
        }
        blade.pitch += (-10.f * drive * authority - blade.pitch) * .09f;
        blade.bank += (yaw * 7.f - blade.bank) * .12f;
    }
    void navigateBoat(World& w, Rigid& r, bool piloted, const Input& input) {
        auto& hull = parts[r.hull];
        V forward = hull.q() * front;
        float v = dot(r.v, forward), steer = piloted ? input.side : 0;
        float lift = 0, wave = 0, powered = 0, wet = 0;
        for (int i : r.hulls) {
            auto& b = parts[i];
            r.pivot += b.p;
            float ripple =
                .045f * sinf(.08f * w.frame + .39f * b.p.x) + .026f * cosf(.05f * w.frame + .39f * b.p.z);
            float draft = std::clamp(water.y + ripple - b.p.y, 0.f, 1.25f);
            lift += std::max(0.f, 45.f * draft - 6.f * r.v.y);
            wet += sat(draft * 4);
            wave += ripple;
            if (b.on) powered += sat(draft * 4);
        }
        float count = float(r.hulls.size());
        r.pivot = r.pivot / count;
        wet /= count;
        wave /= count;
        r.v.y += w.physics.gravity * (lift / r.mass - 1) * dt;
        float drive = piloted && powered > 0 ? input.forward : 0;
        float thrustUnits = powered + (powered > 0 ? r.motors * wet : 0.f);
        float massRatio = std::clamp(r.mass / (22.5f * count), .65f, 3.f);
        float resistance = .47f / sqrtf(massRatio) + .038f * fabsf(v) + .035f * (count - 1);
        if (r.minY < .015f && r.mass > count * 45.f * water.y) resistance += 4.f;
        v += dt * (drive * 414.f * thrustUnits / r.mass - v * resistance * wet);
        float yaw = -steer * std::clamp(v * .45f, -1.f, 1.f) * dt * 65.f * wet;
        turnAssembly(r, r.pivot, yaw);
        if (piloted) w.yaw += yaw;
        for (int i : r.hulls) {
            auto& b = parts[i];
            b.steering += (steer - b.steering) * .18f;
            b.spin = std::remainder(b.spin + (b.on ? drive * dt * 37 : 0), tau);
        }
        hull.pitch += (drive * 4.4f + wave * 22 - hull.pitch) * .12f;
        hull.bank += (-yaw * 7.5f + wave * 9 - hull.bank) * .11f;
        V side = hull.q() * right;
        r.v = hull.q() * front * v + up * r.v.y + side * (dot(side, r.v) * (1 - .09f * wet));
    }
    void integrate(World& w, const Input& input) {
        auto group = groups();

        std::map<int, Rigid> objects;
        float fastest = 1;
        for (int i = 0; i < size(); i++)
            if (live(i) && !carrying(i)) {
                auto& p = parts[i];
                auto& r = objects[group.find(i)];
                float m = p.spec().mass;
                r.ids.push_back(i);
                if (p.type == Control && p.on) r.controller = i;
                r.mass += m;
                r.minY = std::min(r.minY, p.p.y);
                r.v += p.v * m;
                if (p.type == Wheels) {
                    if (r.axle < 0 || (!parts[r.axle].on && p.on)) r.axle = i;
                    r.axles.push_back(i);
                }
                if (p.type == Motor && p.on) r.motors++;
                if (p.type == Propeller && (p.on || p.rpm > 0)) {
                    if (r.blade < 0 || (!parts[r.blade].on && p.on)) r.blade = i;
                    r.blades.push_back(i);
                }
                if (p.type == Boat && afloat(p.p) && p.p.y < water.y + .055f) {
                    if (r.hull < 0 || (!parts[r.hull].on && p.on)) r.hull = i;
                    r.hulls.push_back(i);
                }
            }
        for (auto& [root, r] : objects) {
            r.v = r.v / r.mass;
            bool piloted = live(driver) && group.same(root, driver);
            if (r.hull >= 0 && r.blade < 0)
                navigateBoat(w, r, piloted, input);
            else if (r.blade >= 0) {
                liftRotor(w, r, piloted, input);
                for (int j : r.ids)
                    if (parts[j].type == Skids) parts[j].spin = parts[r.blade].spin * 2;
            } else {
                if (r.axle >= 0) suspension(w, r, group, piloted, input);
                if (!r.rolling) {
                    if (r.minY <= .002f && r.v.y <= 0) {
                        float f = std::max(0.f, 1 - 12.f * dt / std::max(.01f, flat(r.v).len()));
                        r.v.x *= f;
                        r.v.z *= f;
                    }
                    r.v.y = std::max(-70.f, r.v.y - w.physics.gravity * dt);
                }
            }
            int mount = r.blade >= 0 ? r.blade : r.hull >= 0 ? r.hull : r.axle;
            // The pilot defines forward in flight. Cars and boats use the
            // driving axle or hull, even if the seat faces a different way.
            int heading = r.blade >= 0 && r.controller >= 0 ? r.controller : mount;
            for (int i : r.ids) {
                auto& p = parts[i];
                p.frameYaw = heading >= 0 ? parts[heading].yaw : p.yaw;
                p.pitch = mount >= 0 ? parts[mount].pitch : 0;
                p.bank = mount >= 0 ? parts[mount].bank : 0;
                p.pivot = mount >= 0 ? r.pivot - p.p : V{};
            }
            fastest = std::max(fastest, r.v.len());
        }
        for (auto [id, p] : nativeStart)
            fastest = std::max(fastest, (w.physics.bodies[id].center - p).len() / dt);
        int sub = std::clamp(int(ceilf(fastest * dt / .15f)), 1, 64);
        auto shift = [&](Rigid& r, V d) {
            r.pivot += d;
            for (int i : r.ids)
                parts[i].p += d;
        };
        struct Shock {
            float momentum = 0;
            V dir;
            int part = -1;
        };
        std::map<std::pair<int, int>, Shock> peaks;
        // Equal and opposite normal impulse, once per pair of rigid assemblies per tick.
        auto remember = [&](int i, int other, float impulse, V n, float closing = 12.f) {
            int root = group.find(i);
            auto& peak = peaks[{root, other}];
            // Keep the full physical impulse on both bodies. The bumper absorbs
            // part of a low-speed contact before damage reaches the frame.
            if (parts[i].type == Wheels && objects.at(root).axles.size() > 1 && fabsf(n.y) < .2f) {
                float severity = sat((closing - 2.2f) / 8.f);
                impulse *= .12f + .88f * severity * severity;
            }
            if (impulse <= 10.f || impulse <= peak.momentum) return;
            auto& r = objects.at(root);
            if (parts[i].type == Wheels && fabsf(n.y) < .2f) {
                auto& p = parts[i];
                V direction = p.q().inverse() * (-n);
                float best = 0;
                for (int j : r.ids)
                    if (j != i) {
                        auto& b = parts[j];
                        float along = dot(b.center() - p.center(), -n);
                        float depth = dot(absv(direction), p.half());
                        float edge = along + dot(absv(b.q().inverse() * (-n)), b.half());
                        if (edge >= depth - .05f && along > best && b.p.y - p.p.y < 1.6f) {
                            best = along;
                            i = j;
                        }
                    }
            }
            peak = {impulse, n, i};
        };
        auto lowStep = [&](const Rigid& r, int i, int j) {
            if (parts[i].type != Wheels || !r.rolling) return false;
            auto& floor = parts[j];
            float rise = floor.p.y + floor.spec().h - parts[i].p.y;
            if (rise > .81f || floor.p.y > parts[i].p.y + .32f || fabsf(floor.v.y) > 3) return false;
            // A stack taller than the axle's climb limit is a wall.
            for (auto& e : bonds)
                if (e.a == j && parts[e.b].p.y + parts[e.b].spec().h > parts[i].p.y + .81f) {
                    V n;
                    if (overlap(parts[i], parts[e.b], n) > 0) return false;
                }
            return true;
        };
        for (int step = 0; step < sub; step++) {
            for (auto& [root, r] : objects) {
                shift(r, r.v * (dt / sub));
                if (r.rolling && hill.y > 0) {
                    float next = road(r.pivot);
                    shift(r, up * (next - r.roadLevel));
                    r.roadLevel = next;
                }
                for (int boat : r.hulls)
                    for (int axis : {0, 2}) {
                        float dist = parts[boat].p[axis] - water[axis],
                              edge = fabsf(dist) - waterHalf[axis] + 2.6f;
                        if (edge > 0) {
                            V n{};
                            n[axis] = dist > 0 ? -1.f : 1.f;
                            shift(r, n * edge);
                            if (dot(n, r.v) < 0) {
                                if (fabsf(r.v[axis]) > 4)
                                    remember(boat, -12 - axis, fabsf(r.v[axis]) * r.mass, n);
                                r.v[axis] *= -.23f;
                            }
                        }
                    }
                for (int i : r.ids) {
                    auto& b = parts[i];
                    float ground = r.rolling ? r.roadLevel : road(b.p);
                    if (b.p.y < ground) {
                        if (r.v.y < -5.5f) remember(i, -1, -r.v.y * r.mass, up);
                        shift(r, up * (ground - b.p.y));
                        r.v.y = r.v.y < -6 ? -r.v.y * .11f : std::max(0.f, r.v.y);
                    }
                    for (int k : {0, 2}) {
                        float side = b.p[k] < 0 ? -1.f : 1.f;
                        float edge = fabsf(b.p[k]) - extent;
                        if (edge > 0) {
                            V n{};
                            n[k] = -side;
                            shift(r, n * edge);
                            if (r.v[k] * side > 3.f)
                                remember(i, -2 - k, r.v[k] * side * r.mass, n, r.v[k] * side);
                            if (r.v[k] * side > 0) r.v[k] *= -.18f;
                        }
                    }
                    if (driver < 0 && !stun && r.v.len() > 5.5f &&
                        !(live(standingBlock) && group.same(standingBlock, i))) {
                        auto& h = w.player;
                        V v = b.q().inverse() * (h.feet - b.center()), e = b.half();
                        // A walking or descending capsule may meet a rocking
                        // deck just before the character sweep resolves it.
                        bool landingOnDeck = v.y >= e.y - .16f && h.velocity.y <= 0 &&
                                       r.v.y >= 0 && r.v.y < 5.5f &&
                                       fabsf(v.x) <= e.x && fabsf(v.z) <= e.z;
                        if (!landingOnDeck && v.y < e.y && v.y + h.height > -e.y &&
                            flat(v - clamp(v, -e, e)).sq() <= h.radius * h.radius) {
                            hit(w, r.v, r.mass);
                            remember(i, -7, r.v.len() * r.mass * .32f, -r.v.unit());
                            r.v *= .68f;
                        }
                    }
                }
            }
            // Sweep each dynamic prop over the same substeps as the moving assemblies.
            for (auto& [id, start] : nativeStart) {
                auto& body = w.physics.bodies[id];
                float fraction = (step + 1.f) / sub;
                V center = mix(start, body.center, fraction);
                for (auto& [root, r] : objects)
                    for (int i : r.ids) {
                        auto& p = parts[i];
                        V local = p.q().inverse() * (center - p.center());
                        V half = p.half();
                        V n;
                        float overlapDepth;
                        if (body.shape == Shape::sphere) {
                            V delta = local - clamp(local, -half, half);
                            overlapDepth = body.half.x - delta.len();
                            n = p.q() * delta.unit();
                        } else {
                            // Project a rotating prop's half-extents onto the block's axes.
                            auto q = body.q.inverse() * p.q();
                            V h = half + V{dot(absv(q * right), body.half), dot(absv(q * up), body.half),
                                           dot(absv(q * front), body.half)};
                            V depth = h - absv(local);
                            int k = depth.x < depth.y ? 0 : 1;
                            if (depth.z < depth[k]) k = 2;
                            overlapDepth = depth[k];
                            V axis;
                            axis[k] = local[k] < 0 ? -1.f : 1.f;
                            n = p.q() * axis;
                        }
                        if (overlapDepth <= .0001f || n.sq() < .5f) continue;
                        float inv = r.minY < .002f && n.y > .9f ? 0 : 1 / r.mass;
                        float den = inv + body.invMass;
                        float speed = dot(r.v - body.velocity, n);
                        V fix = n * (overlapDepth * body.invMass / den);
                        shift(r, -n * (overlapDepth * inv / den));
                        if (speed > 0) {
                            float impulse = speed * (speed > 4 ? 1.12f : 1.f) / den;
                            r.v -= n * (impulse * inv);
                            V kick = n * (impulse * body.invMass);
                            body.velocity += kick;
                            // Rebase the segment at this hit so later substeps follow the reflected path.
                            start -= kick * (fraction * dt);
                            body.center += kick * ((1 - fraction) * dt);
                            if (speed > 2.2f) {
                                remember(i, -100 - id, impulse, -n, speed);
                                wearBody(body, impulse);
                            }
                        }
                        start += fix;
                        body.center += fix;
                        center += fix;
                    }
            }
            for (auto it = objects.begin(); it != objects.end(); ++it)
                for (auto jt = std::next(it); jt != objects.end(); ++jt) {
                    auto& a = it->second;
                    auto& b = jt->second;
                    for (int i : a.ids)
                        for (int j : b.ids) {
                            V n;
                            float dep = overlap(parts[i], parts[j], n);
                            if (dep <= .0001f) continue;
                            if (lowStep(a, i, j) || lowStep(b, j, i)) continue;
                            float ia = 1 / a.mass, ib = 1 / b.mass;
                            if (n.y > .9f && a.minY <= .002f) ia = 0;
                            if (n.y < -.9f && b.minY <= .002f) ib = 0;
                            float denom = ia + ib;
                            if (denom <= 0) continue;
                            shift(a, -n * (dep * ia / denom));
                            shift(b, n * (dep * ib / denom));
                            float rel = dot(a.v - b.v, n);
                            if (rel > 0) {
                                float impulse = rel * (rel > 4 ? 1.16f : 1.f) / denom;
                                a.v -= n * (impulse * ia);
                                b.v += n * (impulse * ib);
                                // Coulomb friction for loose blocks resting on other assemblies.
                                V slip = a.v - b.v;
                                slip -= n * dot(slip, n);
                                V shear = slip.unit() * std::min(impulse * .63f, slip.len() / denom);
                                a.v -= shear * ia;
                                b.v += shear * ib;
                                if (rel > 2.2f) {
                                    remember(i, jt->first, impulse, -n, rel);
                                    remember(j, it->first, impulse, n, rel);
                                }
                            }
                        }
                }
        }
        for (auto& [_, r] : objects)
            for (int i : r.ids)
                parts[i].v = r.v;
        for (auto& [pair, peak] : peaks)
            damage(w, peak.part, peak.momentum, peak.dir);
    }
    void choose(int index) {
        require(index == 0 || index == 1, "1 망치 또는 2 배트를 선택하세요");
        if (slot != index) swing = batFrames = 0;
        slot = index;
        wiring = false;
        dismantle = false;
        source = -1;
    }
    void selectPart(int kind) {
        choose(0);
        if (selection != kind) {
            tint = -1;
            turn = 0;
            below = false;
        }
        selection = kind;
    }
    void hammerMode(bool on) {
        if (on) {
            choose(0);
            if (live(grip)) originalPaint = parts[grip].paint;
        }
        below = under = false;
        building = on;
        aimThrow = false;
        trajectory.clear();
    }
    // Grip the near edge of the assembly. This pose follows the hands, never the aiming ray.
    void holdPose(const World& w) {
        auto yaw = Q::axis(up, w.yaw * rad);
        float angle = w.yaw + turn;
        auto rotate = Q::axis(up, (angle - parts[grip].yaw) * rad);
        float bottom = 1e6f, nearEdge = -1e6f, left = 1e6f, rightEdge = -1e6f;
        for (int i : held) {
            auto& p = parts[i];
            V d = yaw.inverse() * (rotate * (p.p - parts[grip].p));
            auto q = (yaw.inverse() * rotate * p.q()).inverse();
            float dx = dot(absv(q * right), p.half()), dz = dot(absv(q * front), p.half());
            left = std::min(left, d.x - dx);
            rightEdge = std::max(rightEdge, d.x + dx);
            nearEdge = std::max(nearEdge, d.z + dz);
            bottom = std::min(bottom, d.y);
        }
        float height = 1.34f + fabsf(sinf(walk)) * runBlend * .09f + (aimThrow ? .22f : 0.f);
        preview(w.player.feet + yaw * V{-(rightEdge + left) * .5f, height - bottom, -.91f - nearEdge}, angle);
        lastPins = 0;
    }
    void projectThrow(const World& w, bool fast) {
        trajectory.clear();
        collisionTarget.clear();
        float elevation = std::clamp(w.pitch + 21.f, -54.f, 58.f);
        V dir = Q::euler({elevation, w.yaw, 0}) * front;
        float mass = 0;
        for (int j : held)
            mass += parts[j].spec().mass;
        throwSpeed =
            dir * ((fast ? 56.f : 19.f + 37.f * throwPower) / sqrtf(1 + std::max(0.f, mass - 4.f) * .014f));
        if (!allowed || !aimThrow) return;
        vector<Part> test;
        for (size_t j = 0; j < held.size(); j++) {
            auto b = parts[held[j]];
            b.p = ghost[j];
            b.yaw = angles[j];
            test.push_back(b);
        }
        int main = int(std::find(held.begin(), held.end(), grip) - held.begin());
        V velocity = throwSpeed;
        trajectory.push_back(test[main].center());
        // The same semi-implicit gravity and SAT bounds as the free-flying assembly.
        for (int tick = 1; tick <= 360; tick++) {
            velocity.y = std::max(-70.f, velocity.y - w.physics.gravity * dt);
            int steps = std::clamp(int(ceilf(velocity.len() * dt / .15f)), 1, 24);
            for (int sub = 0; sub < steps; sub++) {
                for (auto& t : test)
                    t.p += velocity * (dt / steps);
                for (auto& t : test) {
                    if (t.p.y <= road(t.p)) {
                        landing = t.p;
                        landing.y = road(t.p) + .055f;
                        collisionTarget = "ground";
                    } else if (fabsf(t.p.x) > extent || fabsf(t.p.z) > extent) {
                        landing = t.center();
                        collisionTarget = "wall";
                    } else
                        for (int k = 0; k < size(); k++)
                            if (live(k) && !carrying(k)) {
                                auto& p = parts[k];
                                if (fabsf(t.p.x - p.p.x) > 8 || fabsf(t.p.z - p.p.z) > 8) continue;
                                V n;
                                if (overlap(t, p, n) > .0001f) {
                                    collisionTarget = p.id;
                                    landing = t.center() + n * dot(absv(t.q().inverse() * n), t.half());
                                    break;
                                }
                            }
                    if (!collisionTarget.empty()) {
                        trajectory.push_back(landing);
                        return;
                    }
                }
            }
            if (tick % 2 == 0) trajectory.push_back(test[main].center());
        }
    }
    void launch(World& w, bool fast) {
        require(grip >= 0, "먼저 물건을 드세요");
        building = false;
        holdPose(w);
        projectThrow(w, fast);
        release(throwSpeed, false);
        cancelThrow();
        throwFrames = 17;
        note(w, fast ? "강한 투척" : "투척");
    }
    void drop(World& w) {
        if (building) {
            int n = lastPins;
            release();
            note(w, n ? "결합 완료 · 돌기 " + std::to_string(n) + "개" : "배치 완료");
            return;
        }
        holdPose(w);
        require(allowed, "앞에 놓을 공간이 부족합니다");
        float descent = 1.65f;
        for (size_t j = 0; j < held.size(); j++) {
            Part p = parts[held[j]];
            p.p = ghost[j];
            p.yaw = angles[j];
            descent = std::min(descent, p.p.y - road(p.p));
            for (int k = 0; k < size(); k++)
                if (live(k) && !carrying(k)) {
                    auto& b = parts[k];
                    float gap = p.p.y - b.p.y - b.spec().h;
                    if (gap < -.001f || gap >= descent) continue;
                    auto t = p;
                    t.p.y -= gap + .01f;
                    V n;
                    if (overlap(t, b, n) > .0001f) descent = gap;
                }
        }
        for (auto& p : ghost)
            p.y -= descent;
        release({}, false);
        note(w, "내려놓기");
    }
    Camera view(const World& w) const {
        Camera c;
        bool flight = driver >= 0 && w.state.yes("aircraft");
        c.fov = driver >= 0 ? 61.f : grip >= 0 && !building ? 61.f : 55.f;
        c.farPlane = std::max(290.f, extent * 2.8f);
        auto q = Q::euler({std::clamp(w.pitch, -72.f, 35.f), w.yaw, 0});
        c.forward = q * front;
        c.horizontal = q * right;
        c.vertical = q * up;
        V feet = onTop(w.player, standingBlock) ? parts[standingBlock].visualPoint(w.player.feet) : w.player.feet;
        V target = feet +
                   up * (flight        ? 1.17f
                         : driver >= 0 ? .43f
                         : aimThrow    ? 2.14f
                                       : 1.7f) +
                   c.horizontal * (driver >= 0              ? 0
                                   : grip >= 0 && !building ? 2.45f
                                                            : 1.96f);
        bool wide = w.state.integer("axles") > 1 || w.state.integer("hulls") > 1;
        c.eye = target - c.forward * (flight        ? (w.state.integer("rotorPairs") > 1 ? 21.f : 17.f)
                                      : driver >= 0 ? (wide ? 18.5f : 14.f)
                                      : onTop(w.player, standingBlock) ? 9.5f
                                      : grip >= 0 && !building ? 7.4f
                                                               : 6.8f);
        c.eye.y = std::max(c.eye.y, road(c.eye) + .6f);
        return c;
    }
    void target(World& w) {
        auto c = view(w);
        V v = c.forward;
        float range = reach + 6.5f;
        if (v.y < -.01f) range = std::min(range, -c.eye.y / v.y);
        if (hill.y > 0 && fabsf(c.eye.x - hill.x) < 27 + range) {
            for (float t = .1f; t < range; t += .1f) {
                V at = c.eye + v * t;
                if (at.y <= road(at)) {
                    range = t;
                    break;
                }
            }
        }
        aim = -1;
        for (int i = 0; i < size(); i++)
            if (live(i) && !carrying(i)) {
                auto& b = parts[i];
                Q inv = (b.tilt() * b.q()).inverse();
                V o = inv * (c.eye - b.visualPoint(b.center())), d = inv * v, h = b.half();
                float nearT = .15f, farT = range;
                for (int j = 0; j < 3; j++) {
                    if (fabsf(d[j]) < 1e-6f) {
                        if (fabsf(o[j]) > h[j]) farT = -1;
                        continue;
                    }
                    float a = (-h[j] - o[j]) / d[j], z = (h[j] - o[j]) / d[j];
                    nearT = std::max(nearT, std::min(a, z));
                    farT = std::min(farT, std::max(a, z));
                }
                if (nearT < farT && nearT < range) {
                    range = nearT;
                    aim = i;
                }
            }
        point = c.eye + v * range;
        if (live(aim)) {
            const auto& b = parts[aim];
            V pivot = b.p + b.pivot;
            point = pivot + b.tilt().inverse() * (point - pivot);
        }
        if (!live(aim) && source < 0) point.y = road(point);
        aimJack(c, range);
        aimWire(c, range);
        showPlan = validPlan = planUnder = false;
        planPins = 0;
        placement.clear();
        placementYaw.clear();
        carryValid = carryUnder = false;
        carryPins = 0;
        if (grip >= 0) {
            if (!building) {
                if (!aimThrow && (live(aim) || v.y < -.01f)) {
                    alignHeld(w, v);
                    carryValid = allowed;
                    carryPins = lastPins;
                    carryUnder = under;
                    placement.swap(ghost);
                    placementYaw.swap(angles);
                }
                holdPose(w);
                if (aimThrow)
                    projectThrow(w, strong);
                else
                    trajectory.clear();
                return;
            }
            alignHeld(w, v);
        } else if (item() == Hammer && driver < 0 && !wiring && source < 0 && !dismantle &&
                   !palette && (live(aim) || v.y < -.01f)) {
            // The hammer guide is not a world part. It cannot be hit, powered, saved or counted.
            showPlan = true;
            planUnder = underside(v);
            plan.type = selection;
            plan.paint = hammerPaint();
            float base = live(aim) ? parts[aim].yaw : 0;
            plan.yaw = std::remainder(base + turn, 360.f);
            plan.p = {};
            plan.p = snapPoint(plan.stud(0) + up * (planUnder ? plan.spec().h : 0), planUnder);
            if (plan.type == Wheels && !planUnder) dockEnd(plan.p, plan.yaw);
            if (blocked(plan) || playerInside(plan, w.player)) return;
            int alive = 0;
            for (const auto& part : parts)
                if (part.alive) {
                    ++alive;
                    planPins += pins(plan, part) + pins(part, plan);
                }
            validPlan = alive < maxParts && (!planUnder || (plan.spec().studs && planPins));
        }
    }
    bool underside(V v) const {
        return live(aim) && (below || (v.y > .001f && fabsf(point.y - parts[aim].p.y) < .012f));
    }
    void dockEnd(V& at, float& heading) const {
        if (!live(aim) || parts[aim].type != Wheels) return;
        const auto& chassis = parts[aim];
        V local = chassis.q().inverse() * (point - chassis.p);
        if (fabsf(fabsf(local.z) - chassis.half().z) > .02f || local.y >= chassis.spec().h - .01f) return;
        heading = chassis.yaw;
        at = chassis.p + chassis.q() * V{0, 0, std::copysign(float(chassis.spec().d), local.z)};
    }
    V snapPoint(V offset, bool bottom) const {
        Q grid = live(aim) ? parts[aim].q() : Q{};
        V origin = live(aim) ? parts[aim].stud(0) + up * (bottom ? 0 : parts[aim].spec().h) : V{.5f, 0, .5f};
        V aimPoint = point;
        if (bottom) {
            V local = grid.inverse() * (point - parts[aim].p), e = parts[aim].half();
            local.x = std::clamp(local.x, .5f - e.x, e.x - .5f);
            local.z = std::clamp(local.z, .5f - e.z, e.z - .5f);
            aimPoint = parts[aim].p + grid * local;
        }
        V dest = grid.inverse() * (aimPoint + offset - origin);
        V at = origin + grid * V{roundf(dest.x), 0, roundf(dest.z)} - offset;
        if (!live(aim)) at.y += road(at);
        return at;
    }
    void alignHeld(const World& w, V v) {
        under = underside(v);
        int surface = grip;
        auto level = [&](int i) { return parts[i].p.y + (under ? parts[i].spec().h : 0); };
        for (int j : held)
            if (under ? level(j) > level(surface) : level(j) < level(surface)) surface = j;
        float base = live(aim) ? parts[aim].yaw : 0;
        float heading = base + roundf((parts[grip].yaw - base) / 90) * 90 + turn;
        Q delta = Q::axis(up, (heading - parts[grip].yaw) * rad);
        auto& face = parts[surface];
        V offset = delta * (face.stud(0) - parts[grip].p) + up * (under ? face.spec().h : 0);
        V at = snapPoint(offset, under);
        if (parts[grip].type == Wheels && !under) dockEnd(at, heading);
        preview(at, heading);
        if (under && (!face.spec().studs || !lastPins)) allowed = false;
        for (size_t j = 0; j < held.size(); j++) {
            Part t = parts[held[j]];
            t.p = ghost[j];
            t.yaw = angles[j];
            if (playerInside(t, w.player)) allowed = false;
        }
    }
    static bool playerInside(const Part& b, const Character& h) {
        V v = b.q().inverse() * (h.feet - b.center()), e = b.half();
        return v.y < e.y - .03f && v.y + h.height > -e.y &&
               flat(v - clamp(v, -e, e)).sq() <= h.radius * h.radius;
    }
    bool onTop(const Character& h, int i) const {
        if (driver >= 0 || !h.grounded || !live(i) || carrying(i)) return false;
        const auto& b = parts[i];
        V d = b.q().inverse() * (h.feet - b.p);
        auto e = b.half();
        return fabsf(d.y - b.spec().h) < .035f &&
               flat(d - clamp(d, -e, e)).sq() < h.radius * h.radius;
    }
    bool onSeat(const Character& h) const {
        return onTop(h, standingSeat) && parts[standingSeat].type == Control;
    }
    void updateSupport(Character& h) {
        // A fresh spawn or warp can be resting exactly on a moving surface
        // before Physics::move has had a chance to set its grounded flag.
        if (!h.grounded && driver < 0 && fabsf(h.velocity.y) < .001f) {
            Character resting = h;
            resting.grounded = true;
            for (int i = 0; i < size(); ++i) {
                if (!onTop(resting, i) || fabsf(parts[i].v.y) > 1.f) continue;
                if (fabsf(parts[i].p.y + parts[i].spec().h - h.feet.y) < .003f) {
                    h.grounded = true;
                    standingBlock = i;
                    break;
                }
            }
        }
        if (!onTop(h, standingBlock)) {
            standingBlock = -1;
            if (driver < 0 && h.grounded)
                for (int i = 0; i < size(); ++i)
                    if (onTop(h, i)) {
                        standingBlock = i;
                        break;
                    }
        }
        standingSeat = live(standingBlock) && parts[standingBlock].type == Control ? standingBlock : -1;
    }
    // Only step onto a low, adjoining surface. Test headroom both at the
    // riser and at the destination before the normal capsule sweep.
    int deckStep(Character& h, V delta, Groups& group) const {
        if (!live(standingBlock) || delta.sq() < 1e-9f) return -1;
        int step = -1;
        float rise = 0;
        for (int i = 0; i < size(); ++i) {
            if (!live(i) || i == standingBlock || !group.same(standingBlock, i)) continue;
            const auto& b = parts[i];
            float dy = b.p.y + b.spec().h - h.feet.y;
            if (dy < .015f || dy > .91f) continue;
            auto local = b.q().inverse() * (h.feet - b.p);
            auto next = local + b.q().inverse() * delta;
            V e = b.half();
            float gap = flat(next - clamp(next, -e, e)).len();
            if (dy > rise && gap < h.radius && gap < flat(local - clamp(local, -e, e)).len()) {
                step = i;
                rise = dy;
            }
        }
        if (rise <= 0) return -1;
        Character raised = h;
        raised.feet.y += rise + .001f;
        for (int i = 0; i < size(); ++i)
            if (live(i) && !carrying(i) && playerInside(parts[i], raised)) return -1;
        raised.feet += delta;
        for (int i = 0; i < size(); ++i)
            if (live(i) && !carrying(i) && playerInside(parts[i], raised)) return -1;
        h.feet.y = raised.feet.y;
        return step;
    }
    void seat(World& w, int i, bool enter) {
        if (enter) {
            require(driver < 0 && grip < 0 && live(i) && parts[i].type == Control, "제어석을 선택하세요");
            require((w.player.feet - parts[i].p).len() < 9 && !carrying(i), "제어석에 가까이 이동하세요");
            driver = i;
            standingSeat = standingBlock = -1;
            inheritedMotion = {};
            parts[i].hoverHeight = -1;
            useFrames = 0;
            pinned = false;
            meterId = parts[i].id;
            knock = {};
            w.yaw = parts[i].yaw;
            w.pitch = -13;
            auto g = groups(), net = groups(true);
            if (bus(i, g, net).aircraft()) w.pitch = -18;
            source = -1;
            wiring = false;
            w.player.feet = parts[i].p + up * .45f;
            w.player.velocity = {};
        } else {
            require(live(driver), "탑승 중이 아닙니다");
            auto& b = parts[driver];
            auto test = w.player;
            auto g = groups();
            float clearance = 1e6f;
            bool helicopter = false;
            for (int j = 0; j < size(); ++j)
                if (live(j) && g.same(driver, j)) {
                    const auto& p = parts[j];
                    helicopter |= p.type == Skids || p.type == Rotor || p.type == Propeller;
                    clearance = std::min(clearance, p.p.y - road(p.p));
                }
            if (helicopter && clearance > .05f) {
                test.feet = b.p + up * (b.spec().h + .001f);
                for (int j = 0; j < size(); ++j)
                    if (j != driver && live(j))
                        require(!playerInside(parts[j], test), "조종대 위에 서 있을 공간이 부족합니다");
                standingSeat = standingBlock = driver;
                if (b.on) b.hoverHeight = b.p.y;
                w.player.feet = test.feet;
                w.player.velocity = knock = {};
                w.player.grounded = true;
                driver = -1;
                useFrames = 0;
                note(w, b.on ? "조종대 위 하차 · 시동 유지 · E 재탑승" : "조종대 위 하차 · 시동 OFF");
                return;
            }
            bool found = false;
            for (int sign : {-1, 1})
                for (int k = 4; k <= 9 && !found; k++) {
                    test.feet = b.p + b.q() * right * (float(sign * k));
                    test.feet.y = road(test.feet);
                    found = true;
                    for (auto& obj : parts)
                        if (obj.alive && playerInside(obj, test)) found = false;
                    if (fabsf(test.feet.x) > extent || fabsf(test.feet.z) > extent) found = false;
                }
            require(found, "하차 공간이 부족합니다");
            w.player.feet = test.feet;
            w.player.velocity = {};
            driver = -1;
            useFrames = 0;
            note(w, b.on ? "하차 · 시동 유지" : "하차 · 시동 OFF");
        }
    }
    void attach(int targetId, int stud, int socket, int quarter, bool bottom) {
        require(live(grip) && !carrying(targetId), "Hold a separate assembly");
        auto& parent = parts[targetId];
        auto& foot = parts[grip];
        auto& lower = bottom ? foot : parent;
        auto& upper = bottom ? parent : foot;
        require(lower.spec().studs && stud >= 0 && stud < lower.spec().w * lower.spec().d, "Unavailable stud");
        require(socket >= 0 && socket < upper.spec().w * upper.spec().d, "Invalid socket");
        float yaw = parent.yaw + (quarter % 4) * 90.f;
        V offset = Q::axis(up, (yaw - foot.yaw) * rad) * (foot.stud(bottom ? stud : socket) - foot.p);
        preview(parent.stud(bottom ? socket : stud) + up * (bottom ? -foot.spec().h : parent.spec().h) - offset,
                yaw);
        require(allowed && lastPins, "Occupied or incompatible receiver");
        release();
    }
    void sync(World& w) {
        auto g = groups(), net = groups(true);
        int ref = driver >= 0 ? driver : (grip >= 0 ? grip : aim), control = -1, cell = -1;
        float closest = 1e8f;
        int total = 0;
        for (int i = 0; i < size(); i++)
            if (live(i)) {
                total++;
                if (parts[i].type == Control) {
                    float d = flat(parts[i].p - w.player.feet).sq();
                    if (live(ref) && g.same(i, ref)) d -= 10000;
                    if (d < closest) {
                        closest = d;
                        control = i;
                    }
                }
            }
        if (driver >= 0) control = driver;
        // Seat proximity is only for interaction. A meter follows its selected device by ID.
        // Never substitute the nearest powered vehicle for an empty or unplugged one.
        if (pinned && index(watchCell) < 0) {
            pinned = false;
            watchCell.clear();
            meterId.clear();
        }
        if (driver >= 0) {
            pinned = false;
            meterId = name(driver);
        } else if (!pinned && live(ref) &&
                   (parts[ref].port() || parts[ref].type == Skids || parts[ref].type == Propeller))
            meterId = name(ref);
        if (meterId.empty() && live(control)) meterId = name(control);
        int meter = index(pinned ? watchCell : meterId), seatId = -1;
        if (live(meter))
            for (int i = 0; i < size(); i++)
                if (live(i) && parts[i].type == Control && g.same(i, meter)) {
                    seatId = i;
                    if (i == driver || parts[i].on) break;
                }
        Circuit c;
        if (live(seatId)) c = bus(seatId, g, net);
        if (live(meter)) {
            auto& m = parts[meter];
            bool supply = m.type == Solar || m.type == Generator;
            if (m.type == Battery)
                cell = meter;
            else if (!supply && live(c.cell))
                cell = c.cell;
            else
                for (int j = 0; j < size(); j++)
                    if (live(j) && parts[j].type == Battery &&
                        (supply ? net.same(meter, j) : g.same(meter, j))) {
                        if (cell < 0 || parts[j].id == watchCell) cell = j;
                    }
        }
        bool wired = live(cell) && (!live(seatId) || net.same(cell, seatId));
        if (live(cell)) watchCell = name(cell);
        double solar = 0, fuelRate = 0, drain = 0, totalCharge = 0;
        J cells = J::list();
        int focusIndex = 0;
        for (int k = 0; live(cell) && k < size(); k++) {
            if (!live(k) || parts[k].type != Battery || !net.same(k, cell)) continue;
            const auto& battery = parts[k];
            if (k == cell) focusIndex = int(cells.size());
            double incoming = battery.solarIn + battery.fuelIn;
            cells.push(J{{"id", battery.id},
                         {"charge", battery.charge},
                         {"capacity", cellCapacity},
                         {"chargeRate", incoming},
                         {"drainRate", battery.drain},
                         {"netRate", incoming - battery.drain},
                         {"mounted", live(seatId) && g.same(k, seatId)}});
            totalCharge += battery.charge;
            solar += battery.solarIn;
            fuelRate += battery.fuelIn;
            drain += battery.drain;
        }
        const int cellCount = int(cells.size());
        int pages = std::max(1, (cellCount + cellsPerPage - 1) / cellsPerPage);
        if (w.state.str("batteryId") != name(cell)) batteryPage = focusIndex / cellsPerPage;
        batteryPage = std::clamp(batteryPage, 0, pages - 1);
        bool onCable = false;
        for (auto wire : wires)
            if (wire.a == cell || wire.b == cell) onCable = true;
        bool station = live(meter) && (parts[meter].type == Solar || parts[meter].type == Generator ||
                                       (parts[meter].type == Battery && !live(seatId)));
        warning = 0;
        for (auto& p : parts)
            if (p.alive && (p.load >= .75f || p.hp < .62f || p.stress > .65f)) warning++;
        auto& s = w.state;
        s["palette"] = palette;
        s["dismantle"] = dismantle;
        s["canPush"] = behind(w) >= 0;
        s["pushing"] = name(pushing);
        // Instruments measure the hardware still fitted to the frame, even with the power bus open.
        int axle = c.car, hull = c.hull, blade = c.blade;
        bool aircraft = c.aircraft();
        int axles = 0, contacts = 0, hulls = 0, installedMotors = 0, installedRotors = 0;
        float support = 0;
        float altitude = live(seatId) ? parts[seatId].p.y : 0;
        for (int i = 0; live(seatId) && i < size(); i++) {
            if (!live(i) || !g.same(i, seatId)) continue;
            const auto& p = parts[i];
            if (p.type == Motor) ++installedMotors;
            if (p.type == Rotor) ++installedRotors;
            if (p.type == Wheels) {
                axles++;
                support += p.support;
                contacts += p.contacts;
                if (axle < 0) axle = i;
            }
            if (p.type == Boat) hulls++;
            if (p.type == Boat && hull < 0) hull = i;
            if (p.type == Skids || p.type == Rotor) aircraft = true;
            if (p.type == Propeller && blade < 0) blade = i;
            altitude = std::min(altitude, p.p.y);
        }
        s["boat"] = live(hull);
        s["afloat"] = live(hull) && afloat(parts[hull].p) && parts[hull].p.y <= water.y;
        s["aircraft"] = aircraft;
        s["altitude"] = altitude;
        s["climb"] = live(seatId) ? parts[seatId].v.y : 0;
        s["rpm"] = aircraft && live(blade) ? parts[blade].rpm * 267.f : 0;
        s["groundedWheels"] = contacts;
        s["axles"] = axles;
        s["poweredAxles"] = c.axles.size();
        int couplers = 0;
        for (const auto& e : bonds)
            if (live(seatId) && g.same(seatId, e.a) && tandem(parts[e.a], parts[e.b])) ++couplers;
        s["chassisCouplers"] = couplers;
        s["installedMotors"] = installedMotors;
        s["installedRotorMotors"] = installedRotors;
        s["motors"] = c.motors.size();
        s["rotorMotors"] = c.rotors.size();
        s["rotorPairs"] = c.blades.size();
        s["liftCapacity"] = float(c.blades.size()) * 48.f;
        s["hulls"] = hulls;
        s["marineMotors"] = c.hulls.empty() ? 0 : int(c.hulls.size() + c.motors.size());
        s["draft"] = live(hull) && afloat(parts[hull].p) ? std::max(0.f, water.y - parts[hull].p.y) : 0.f;
        s["buoyancy"] = hulls * std::min(1.25f, water.y) * 45.f;
        s["vehicleMass"] = std::max(c.mass, support);
        s["roadGrade"] = live(axle) ? parts[axle].grade : 0.f;
        s["brakePressure"] = live(axle) ? parts[axle].pressure : 0.f;
        s["topSpeed"] = live(axle) ? parts[axle].topSpeed : 0.f;
        s["testHill"] = hill.y > 0;
        float generation = 0, capacity = 0;
        for (int i = 0; live(cell) && i < size(); ++i)
            if (live(i) && net.same(cell, i)) {
                generation += parts[i].output;
                capacity += parts[i].rating();
            }
        s["generation"] = generation;
        s["generationCapacity"] = capacity;
        s["targetSupport"] = live(aim) ? parts[aim].support : 0.f;
        s["targetOutput"] = live(aim) ? parts[aim].output : 0.f;
        s["targetRated"] = live(aim) ? parts[aim].rating() : 0.f;
        s["page"] = 1;
        s["slot"] = wiring || source >= 0 ? 3 : slot + 1;
        s["item"] = wiring || source >= 0 ? "전선" : labels[item()];
        s["hammerPart"] = catalog[selection].key;
        s["hammerPaint"] = hammerPaint();
        s["hammerPreview"] = showPlan;
        s["hammerValid"] = validPlan;
        s["hammerPins"] = planPins;
        s["placementPreview"] = !placement.empty();
        s["placementValid"] = carryValid;
        s["placementPins"] = carryPins;
        s["placementUnder"] = carryUnder;
        s["wireAim"] = wireAim >= 0 ? name(wires[wireAim].a) + " / " + name(wires[wireAim].b) : "";
        s["wirePort"] = portAimed() ? name(aim) : "";
        s["wireLinked"] = source >= 0 && portAimed() && alreadyWired(source, aim);
        s["wireTooLong"] = source >= 0 && portAimed() && (parts[source].p - parts[aim].p).len() > 13.001f;
        s["throwPower"] = aimThrow ? (strong ? 1 : throwPower) : 0.f;
        s["under"] = building && under;
        s["aimThrow"] = aimThrow;
        s["building"] = building;
        s["throwHit"] = aimThrow ? collisionTarget : "";
        s["throwDistance"] = trajectory.empty() ? 0 : (landing - trajectory.front()).len();
        s["health"] = health;
        s["count"] = total;
        s["links"] = bonds.size();
        s["cables"] = wires.size();
        s["driver"] = name(driver);
        s["standingSeat"] = onSeat(w.player) ? name(standingSeat) : "";
        s["standingBlock"] = onTop(w.player, standingBlock) ? name(standingBlock) : "";
        s["rotation"] = turn;
        s["hammerUnder"] = planUnder;
        s["below"] = below;
        s["hoverActive"] = live(seatId) && parts[seatId].on && parts[seatId].hoverHeight >= 0;
        s["hoverHeight"] = live(seatId) ? parts[seatId].hoverHeight : -1;
        s["canEnter"] = live(control) && (parts[control].p - w.player.feet).len() < 9.f;
        s["control"] = name(control);
        s["running"] = live(seatId) && parts[seatId].on;
        s["station"] = station;
        s["hasCell"] = live(cell);
        s["circuit"] = c.complete();
        // Keep charge and batteryId paired for older agents. All composite values are explicit.
        s["charge"] = live(cell) ? parts[cell].charge : 0.;
        s["batteryCount"] = cellCount;
        s["totalCharge"] = totalCharge;
        s["totalCapacity"] = cellCapacity * cellCount;
        s["chargePercent"] = cellCount ? totalCharge * 100. / (cellCapacity * cellCount) : 0.;
        s["netPercentRate"] = cellCount ? (solar + fuelRate - drain) * 100. / (cellCapacity * cellCount) : 0.;
        s["batteryPage"] = batteryPage + 1;
        s["batteryPages"] = pages;
        s["batteries"] = std::move(cells);
        s["batteryId"] = name(cell);
        s["meter"] = name(meter);
        s["pinned"] = pinned;
        s["chargeRate"] = solar + fuelRate;
        s["drainRate"] = drain;
        s["netRate"] = solar + fuelRate - drain;
        s["supply"] = solar > 0 && fuelRate > 0 ? "태양광 + 발전기"
                      : solar > 0               ? "태양광"
                      : fuelRate > 0            ? "발전기"
                                                : "";
        int frameId = -1;
        if (live(aim) && driver < 0) {
            for (int j = 0; j < size(); j++)
                if (live(j) && g.same(j, aim) && parts[j].type == Control) {
                    frameId = j;
                    break;
                }
        }
        bool mounted = false;
        if (live(frameId))
            for (int j = 0; j < size(); j++)
                if (live(j) && g.same(j, frameId) && parts[j].type == Battery) mounted = true;
        s["missingBattery"] = live(frameId) && !mounted;
        s["batteryLinked"] = wired && onCable;
        s["charging"] = solar + fuelRate > 0;
        s["hits"] = hits;
        s["broken"] = breaks;
        s["warning"] = warning;
        s["carried"] = held.size();
        s["pins"] = lastPins;
        s["focus"] = name(aim);
        s["speed"] = live(driver) ? flat(parts[driver].v).len() : flat(w.player.velocity).len();
        s["part"] = catalog[selection].label;
        s["tool"] = (wiring || source >= 0) ? "wire"
                    : grip >= 0             ? (building ? "build" : "carry")
                    : item() == Bat         ? "bat"
                    : item() == Hammer      ? "hammer"
                                            : "part";
        s["target"] = live(aim) ? parts[aim].spec().label : "";
        s["canFit"] = placement.empty() ? allowed : carryValid;
        s["wear"] = live(aim) ? parts[aim].hp : 1;
        s["load"] = live(aim) ? parts[aim].load : 0;
        s["fuel"] = live(aim) ? parts[aim].oil : 0;
        s["source"] = name(source);
        s["shake"] = flash;
        s["held"] = live(grip) ? parts[grip].spec().label : "";
        s["sunlight"] = day;
        s["paint"] = live(grip) ? parts[grip].paint : hammerPaint();
        w.prompt = live(aim) ? string(parts[aim].spec().label) : "";
    }
    void command(World& w, const J& a) {
        auto key = a.str("cmd"), id = a.str("id");
        auto item = [&]() { return get(id); };
        auto second = [&]() { return get(a.str("to")); };
        V v = vec(a.at("velocity"));
        require(v.len() <= 140, "Max block speed 140");
        if (key == "spawn") {
            require(a.has("at"), "Missing block position");
            add(a);
        } else if (key == "bond") {
            int i = item(), j = second();
            require(!carrying(i) && !carrying(j) && i != j, "Invalid endpoints");
            lastPins = link(i, j);
            require(lastPins > 0, "No free aligned studs");
        } else if (key == "detach") {
            int i = item();
            require(!carrying(i), "Place held parts first");
            isolate(i);
        } else if (key == "grab")
            lift(item(), a.yes("single"));
        else if (key == "attach")
            attach(item(), a.integer("stud"), a.integer("socket"), a.integer("quarter"), a.yes("below"));
        else if (key == "place") {
            require(grip >= 0 && a.has("at"), "Hold an assembly and give its bottom centre");
            preview(vec(a.at("at")), a.num("yaw", parts[grip].yaw));
            release(v, a.yes("snap", true));
        } else if (key == "impact") {
            int i = item();
            require(!carrying(i), "Place held parts first");
            parts[i].v += v;
            damage(w, i, parts[i].spec().mass * v.len(), v);
        } else if (key == "repair")
            repair(w, item());
        else if (key == "wire" || key == "unwire")
            cable(item(), second(), key == "unwire");
        else if (key == "fuel")
            refuel(item(), second());
        else if (key == "switch")
            switchOn(item(), a.yes("on"));
        else if (key == "enter")
            seat(w, item(), true);
        else if (key == "exit")
            seat(w, -1, false);
        else if (key == "monitor") {
            pinned = a.yes("on");
            if (pinned) {
                int k = item();
                require(parts[k].type == Battery, "배터리를 선택하세요");
                watchCell = meterId = id;
            } else
                meterId = name(index(w.state.str("control")));
        } else if (key == "select")
            selectPart(type(a.str("kind")));
        else if (key == "cancel") {
            if (aimThrow)
                cancelThrow();
            else
                cancelBuild(w);
        } else if (key == "recipe") {
            selectPart(type(a.str("kind")));
            craft(w, selection);
        } else if (key == "disassemble") {
            pickRecipe(Count);
        } else if (key == "slot") {
            require(grip < 0, "먼저 물건을 놓으세요");
            require(a.integer("page", 1) == 1, "도구는 한 줄만 있습니다");
            if (a.integer("slot") == 3) pickRecipe(Count + 1);
            else choose(a.integer("slot") - 1);
        } else if (key == "build") {
            require(grip >= 0, "먼저 물건을 드세요");
            hammerMode(a.yes("on"));
        } else if (key == "aim") {
            require(grip >= 0, "먼저 물건을 드세요");
            building = false;
            cancelThrow();
            aimThrow = a.yes("on");
            strong = a.yes("strong");
            throwPower = sat(a.num("power", .5f));
        } else if (key == "throw") {
            throwPower = sat(a.num("power", throwPower));
            launch(w, a.yes("strong", strong));
        } else if (key == "bat") {
            int i = item();
            choose(1);
            batStrike(w, i);
            batFrames = 15;
        } else if (key == "sun")
            day = sat(a.num("sunlight"));
        else if (key == "paint") {
            auto paint = a.integer("paint");
            require(paint >= 0 && paint < 7, "Colour 0..6");
            parts[item()].paint = paint;
        } else if (key == "scrap") {
            int i = item();
            require(!carrying(i) && i != driver, "Cannot remove occupied part");
            isolate(i);
            uncable(i);
            parts[i].alive = false;
        } else
            throw std::runtime_error("Unknown block operation");
        power(0, 0);
        target(w);
        sync(w);
    }
    int behind(const World& w) const {
        if (driver >= 0 || grip >= 0 || wiring || palette) return -1;
        for (int i = 0; i < size(); i++)
            if (live(i) && parts[i].type == Wheels && !parts[i].on && flat(parts[i].v).len() < 4) {
                auto& p = parts[i];
                V d = p.q().inverse() * (w.player.feet - p.p);
                if (fabsf(d.x) < 1.87f && fabsf(d.y) < 1.15f && d.z >= 3.34f && d.z < 4.68f) return i;
            }
        return -1;
    }
    string nextId() {
        string id;
        do {
            id = "built" + std::to_string(++serial);
        } while (index(id) >= 0);
        return id;
    }
    void craft(World& w, int kind) {
        require(grip < 0 && driver < 0, "들고 있는 물건부터 놓으세요");
        int i = add(J{{"id", nextId()}, {"kind", catalog[kind].key}, {"at", A{0, 50, 0}},
                       {"paint", hammerPaint()}, {"snap", false}});
        lift(i, false);
        hammerMode(true);
        pending = true;
        selection = kind;
        tint = parts[i].paint;
        dismantle = false;
        palette = false;
        target(w);
    }
    void cancelBuild(World& w) {
        require(grip >= 0, "취소할 부품이 없습니다");
        if (pending && held.size() == 1) {
            uncable(grip);
            isolate(grip);
            parts[grip].alive = false;
            grip = -1;
            pending = false;
            held.clear();
            ghost.clear();
            angles.clear();
        }
        if (live(grip) && originalPaint >= 0) parts[grip].paint = originalPaint;
        hammerMode(false);
        allowed = false;
        lastPins = 0;
        note(w, grip >= 0 ? "배치 취소 · 손에 들고 이동" : "배치 취소");
    }
    void pickRecipe(int recipe) {
        require(recipe >= 0 && recipe <= Count + 1 && grip < 0 && driver < 0, "잘못된 부품 선택");
        palette = false;
        choose(0);
        dismantle = recipe == Count;
        if (recipe == Count + 1) {
            wiring = true;
            return;
        }
        if (!dismantle) selectPart(recipe);
    }
    void wireClick(World& w) {
        require(portAimed(), "전원 단자가 있는 부품을 조준하세요");
        if (source < 0) {
            source = aim;
            note(w, "");
        } else if (source == aim) {
            source = -1;
            note(w, "단자 선택 취소");
        } else {
            // Add is never a toggle. Failed attempts retain the first terminal for retry.
            cable(source, aim);
            if (parts[aim].type == Battery || parts[source].type == Battery) {
                watchCell = meterId = name(parts[aim].type == Battery ? aim : source);
                pinned = true;
            }
            source = -1;
            note(w, "전선 연결 완료");
        }
    }
    void controls(World& w, const Input& in) {
        auto has = [&](string key) {
            return std::find(in.buttons.begin(), in.buttons.end(), key) != in.buttons.end();
        };
        bool left = has("LMB") || has("L"), use = in.use || has("E");
        if (!palette && has("N"))
            batteryPage = (batteryPage + 1) % std::max(1, w.state.integer("batteryPages"));
        if (driver >= 0) {
            bool toggle = false;
            if (use) useFrames = 1;
            if (has("Exit") || (useFrames && in.eHeld && ++useFrames >= 32)) {
                useFrames = 0;
                seat(w, -1, false);
                releaseMove = live(standingSeat) && (fabsf(in.forward) + fabsf(in.side) > .01f);
                releaseJump = live(standingSeat) && in.jump;
                return;
            }
            if (useFrames && !in.eHeld) {
                toggle = true;
                useFrames = 0;
            }
            if (toggle) {
                switchOn(driver, !parts[driver].on);
                note(w, parts[driver].on ? "시동 ON" : "시동 OFF");
            }
            return;
        }
        if (palette) {
            hover = in.hover;
            if (has("MMB") || has("RMB") || has("Close"))
                palette = false;
            else if (left && hover >= 0)
                pickRecipe(hover);
            // Apply the selected swatch after the recipe resets its default paint.
            for (int i = 0; i < 7; ++i)
                if (has("Paint" + std::to_string(i))) tint = i;
            return;
        }
        if (has("MMB") && grip < 0) {
            if (has("1")) choose(0);
            require(item() == Hammer, "1번 망치를 든 뒤 휠을 눌러 주세요");
            choose(0);
            palette = true;
            hover = -1;
            return;
        }
        if ((has("M") || has("Travel")) && grip < 0 && hill.y > 0) {
            V at = w.player.feet;
            bool nearHill = fabsf(at.x - hill.x) < 23, nearFlat = fabsf(at.x - hill.x - 42) < 19;
            bool nearPad = fabsf(at.x + hill.x) < 22;
            bool nearPort = fabsf(at.x + 27) < 10 && at.z > 12;
            int place = nearPort ? 0 : nearPad ? 4 : nearFlat ? 3 : nearHill ? 2 : 1;
            if (has("Travel")) {
                require(in.hover >= 0 && in.hover < 5, "이동할 시험장을 선택하세요");
                place = in.hover;
            }
            V destination = place == 0   ? w.spawn
                            : place == 4 ? V{-24.8f, 0, 16.6f}
                            : place == 3 ? V{-75.f, 0, 5.f}
                                         : V{hill.x + (place == 2 ? 42.f : 0.f) - 4.5f, 0, hill.z + 72.f};
            destination.y = road(destination);
            auto test = w.player;
            test.feet = destination;
            for (auto& b : parts)
                if (b.alive && playerInside(b, test)) throw std::runtime_error("시험장 이동 지점이 막혔습니다");
            w.player.feet = destination;
            w.player.velocity = knock = inheritedMotion = {};
            standingBlock = standingSeat = -1;
            w.yaw = place == 0 ? -32.f : place == 4 ? 180.f : 0.f;
            w.pitch = -13.f;
            pinned = wiring = dismantle = false;
            source = -1;
            meterId.clear();
            static constexpr const char* destinations[] = {
                "조립 작업장", "경사 시험장 · 8륜", "평지 시험장 · 8륜", "헬기장 · 화물 헬기", "부두 · 쌍동선"};
            note(w, destinations[place]);
            return;
        }
        if (has("I")) {
            int target = live(grip) && parts[grip].type == Battery ? grip
                         : live(aim) && parts[aim].type == Battery ? aim
                                                                   : index(w.state.str("batteryId"));
            if (pinned) {
                pinned = false;
                meterId = live(aim) ? name(aim) : name(index(w.state.str("control")));
                note(w, "배터리 추적 해제");
            } else if (live(target)) {
                pinned = true;
                watchCell = meterId = name(target);
                note(w, "배터리 추적 · " + name(target));
            }
        }
        if (has("Y")) {
            day = day > 0 ? 0.f : 1.f;
            note(w, day > 0 ? "일조량 100%" : "일조량 0%");
        }
        if (grip >= 0) {
            if ((aimThrow || has("G")) && (has("RMB") || has("Cancel"))) {
                cancelThrow();
                note(w, "투척 취소");
                return;
            }
            if ((building && has("RMB")) || has("Cancel")) {
                cancelBuild(w);
                return;
            }
            if (has("H") || (!building && (has("1") || has("Slot1"))))
                hammerMode(!building);
            else if (building) {
                for (int j = 0; j < 7; j++)
                    if (has(std::to_string(j + 1))) parts[grip].paint = j;
                if (has("C")) parts[grip].paint = (parts[grip].paint + 1) % 7;
                if (has("B")) below = !below;
            }
            if (!building && !aimThrow && has("B")) below = !below;
            if (has("U")) {
                building = false;
                aimThrow = !aimThrow;
            }
            if (has("G") && in.gHeld) {
                chargingThrow = true;
                throwPower = 0;
                building = false;
                aimThrow = true;
                strong = false;
            }
            if (chargingThrow) {
                if (!in.gHeld) {
                    chargingThrow = false;
                    try {
                        launch(w, false);
                    } catch (...) {
                        cancelThrow();
                        throw;
                    }
                } else
                    throwPower = sat(throwPower + dt / 1.2f);
                return;
            }
            turn = std::remainder(
                turn + 90.f * (in.wheel + int(has("Z") || has("WheelUp")) - int(has("WheelDown"))), 360.f);
            target(w);
            if (use && live(aim) && parts[grip].type == Fuel && parts[aim].type == Generator) {
                refuel(aim, grip);
                note(w, "발전기 급유 완료");
                return;
            }
            if (has("G")) {
                if (!aimThrow) throwPower = 0;
                launch(w, false);
            } else if (left && !building && !aimThrow) {
                // Use the carry camera's actual reticle. Keep the grip on any rejected placement.
                require(!placement.empty(), "놓을 바닥이나 부품을 조준하세요");
                require(carryValid, "배치할 공간이 부족합니다");
                ghost.swap(placement);
                angles.swap(placementYaw);
                allowed = true;
                lastPins = carryPins;
                release();
                note(w, lastPins ? "결합 완료 · 돌기 " + std::to_string(lastPins) + "개" : "배치 완료");
            } else if (has("F") || (left && building))
                drop(w);
            else if (has("Delete") && held.size() == 1) {
                isolate(grip);
                uncable(grip);
                parts[grip].alive = false;
                grip = -1;
                held.clear();
                ghost.clear();
                angles.clear();
                building = aimThrow = false;
                trajectory.clear();
            }
            return;
        }
        if (has("1") || has("Slot1")) choose(0);
        if (has("2") || has("Slot2")) choose(1);
        if (has("3") || has("Slot3")) {
            if (!wiring) pickRecipe(Count + 1);
            target(w);
            return;
        }
        if (has("V")) {
            wiring = !wiring;
            source = -1;
            dismantle = false;
            target(w);
            if (!wiring) return;
        }
        bool cut = wiring ? has("RMB") : (source < 0 && (use || (left && dismantle)));
        if (wireAim >= 0 && (has("Delete") || cut)) {
            wires.erase(wires.begin() + wireAim);
            wireAim = -1;
            source = -1;
            note(w, "조준한 전선 제거");
            return;
        }
        if (wiring || source >= 0) {
            if (has("RMB")) {
                note(w, source >= 0 ? "단자 선택 취소" : "제거할 전선을 조준하세요 · V 종료");
                source = -1;
            } else if (use || left)
                wireClick(w);
            return;
        }
        if (use) {
            if (onSeat(w.player)) {
                seat(w, standingSeat, true);
                return;
            }
            int control = index(w.state.str("control"));
            if (live(aim) && parts[aim].type == Generator) {
                int tank = -1;
                float best = 5.01f;
                for (int i = 0; i < size(); i++)
                    if (live(i) && parts[i].type == Fuel && (parts[i].p - parts[aim].p).len() < best) {
                        tank = i;
                        best = (parts[i].p - parts[aim].p).len();
                    }
                if (tank >= 0) {
                    refuel(aim, tank);
                    note(w, "발전기 급유 완료");
                    return;
                }
            }
            if (live(aim) && parts[aim].port() && parts[aim].type != Control &&
                !((parts[aim].type == Wheels || parts[aim].type == Boat) && live(control) &&
                  groups().same(aim, control))) {
                wireClick(w);
                return;
            }
            seat(w, control, true);
            return;
        }
        if (dismantle && has("RMB")) {
            dismantle = false;
            return;
        }
        if (item() == Hammer && !dismantle) {
            turn = std::remainder(
                turn + 90.f * (in.wheel + int(has("Z") || has("WheelUp")) - int(has("WheelDown"))), 360.f);
            if (has("B")) below = !below;
            if (has("C")) tint = (hammerPaint() + 1) % 7;
        }
        if (has("G") || has("X") || (left && dismantle)) {
            require(live(aim), "블록을 조준하세요");
            lift(aim, has("X") || dismantle);
            dismantle = false;
        } else if (left && item() == Bat) {
            if (!batFrames) batFrames = 25;
        } else if (item() == Hammer && has("RMB")) {
            require(live(aim), "수리할 부품을 조준하세요");
            repair(w, aim);
        } else if (item() == Hammer && left) {
            target(w);
            require(showPlan && validPlan, "배치할 공간이 부족합니다");
            add(J{{"id", nextId()}, {"kind", plan.spec().key}, {"at", plan.p.json()},
                  {"yaw", plan.yaw}, {"paint", plan.paint}});
            swing = 23;
            note(w, string(plan.spec().label) + (lastPins ? " 결합 완료" : " 배치 완료"), "hammer");
        } else if (has("Delete") && live(aim)) {
            isolate(aim);
            uncable(aim);
            parts[aim].alive = false;
        }
    }
    void tick(World& w, const Input& in) {
        auto dec = [](int& n) {
            if (n) n--;
        };
        dec(stun);
        dec(flash);
        dec(swing);
        dec(batFrames);
        dec(throwFrames);
        target(w);
        try {
            if (batFrames == 15 && live(aim)) batStrike(w, aim);
            controls(w, in);
        } catch (const std::runtime_error& e) {
            note(w, e.what(), "deny");
        }
        pushing = in.push ? behind(w) : -1;
        driveInput = in.jump ? 1.4f : 0.f;
        strain(w);
        power(dt, in.forward);
        auto linkCount = bonds.size();
        // Follow just the rigid transform of the supporting surface. Walking
        // is solved afterwards, so crossing a seam can change support each tick.
        updateSupport(w.player);
        V localFeet, surfaceVelocity;
        float oldYaw = 0;
        if (live(standingBlock)) {
            auto& deck = parts[standingBlock];
            oldYaw = deck.yaw;
            localFeet = deck.q().inverse() * (w.player.feet - deck.p);
        }
        integrate(w, in);
        if (live(standingBlock)) {
            auto& deck = parts[standingBlock];
            V carried = deck.p + deck.q() * localFeet;
            surfaceVelocity = (carried - w.player.feet) / dt;
            w.player.feet = carried;
            w.yaw = std::remainder(w.yaw + std::remainder(deck.yaw - oldYaw, 360.f), 360.f);
        }
        // Recompute drive interlocks in the same tick as a crash or stretched cable.
        auto oldSupply = groups();
        auto wireCount = wires.size();
        std::erase_if(wires, [&](Cable e) { return (parts[e.a].p - parts[e.b].p).len() > 13.001f; });
        if (wires.size() != wireCount || bonds.size() != linkCount) power(0, in.forward);
        auto net = groups(true);
        for (int i = 0; i < size(); i++)
            if (live(i) && parts[i].type == Control && parts[i].on && !bus(i, oldSupply, net).complete())
                power(0, 0);
        auto& h = w.player;
        if (driver < 0) {
            auto& bodies = w.physics.bodies;
            auto count = bodies.size();
            for (int i = 0; i < size(); i++)
                if (live(i) && !carrying(i)) {
                    auto& p = parts[i];
                    Body b;
                    b.id = p.id;
                    b.center = p.center();
                    b.half = p.half();
                    b.q = p.q();
                    bodies.push_back(b);
                }
            V desired = Q::axis(up, w.yaw * rad) * V{in.side, 0, -in.forward};
            releaseMove &= live(standingSeat) && desired.sq() > .0001f;
            releaseJump &= live(standingSeat) && in.jump;
            if (releaseMove) desired = {};
            if (desired.sq() > 1) desired = desired.unit();
            desired *= afloat(h.feet) && h.feet.y < water.y ? 3.f : in.sprint ? 9.f : 5.6f;
            if (live(pushing)) {
                auto& rear = parts[pushing];
                V anchor = rear.p - rear.q() * front * 3.76f;
                desired = flat(rear.v) + flat(anchor - h.feet) * 8.f;
                if (desired.len() > 4) desired = desired.unit() * 4;
            }
            V beforeMove = h.feet;
            bool jumping = in.jump && !releaseJump;
            if (h.grounded) inheritedMotion = {};
            int riser = jumping ? -1 : deckStep(h, desired * dt, oldSupply);
            w.physics.move(h, desired + knock + inheritedMotion, jumping, 9.f, dt);
            // A rounded capsule just touching the edge of a stair can lose
            // contact for a tick. Keep the boot sole supported up to its rim.
            if (!jumping && live(standingBlock) && h.velocity.y <= 0 && knock.sq() < .01f) {
                const auto& floor = parts[live(riser) ? riser : standingBlock];
                V local = floor.q().inverse() * (h.feet - floor.p), e = floor.half();
                if (fabsf(local.y - floor.spec().h) < .1f &&
                    flat(local - clamp(local, -e, e)).sq() < h.radius * h.radius) {
                    h.feet.y = floor.p.y + floor.spec().h;
                    h.velocity.y = 0;
                    h.grounded = true;
                }
            }
            if (live(standingBlock) && !h.grounded) {
                inheritedMotion = flat(surfaceVelocity);
                if (inheritedMotion.len() > 55.f) inheritedMotion = inheritedMotion.unit() * 55.f;
                h.velocity.y += std::clamp(surfaceVelocity.y, -20.f, 20.f);
            }
            float surface = afloat(h.feet) ? std::max(0.f, water.y - .38f) : road(h.feet);
            if (surface > 0 && h.feet.y <= surface + .04f && h.velocity.y <= 0) {
                h.feet.y = surface;
                h.velocity.y = 0;
                h.grounded = true;
            }
            bodies.resize(count);
            knock *= h.grounded ? .84f : .975f;
            h.feet.x = std::clamp(h.feet.x, -extent, extent);
            h.feet.z = std::clamp(h.feet.z, -extent, extent);
            if (h.feet.y < -6) {
                h.feet = w.spawn;
                h.velocity = {};
                knock = {};
            }
            updateSupport(h);
            if (h.grounded) inheritedMotion = {};
            V travel = flat(h.feet - beforeMove);
            float distance = std::min(travel.len(), desired.len() * dt);
            float run = std::min(1.f, distance / (9.f * dt));
            runBlend += (run - runBlend) * .19f;
            if (h.grounded && distance > .0001f) {
                gaitDir = Q::axis(up, -w.yaw * rad) * travel.unit();
                walk = std::remainder(walk + distance * (pushing >= 0 ? 3.75f : 1.83f - .34f * run), tau);
            }
        } else {
            h.feet = parts[driver].p + up * .46f;
            h.velocity = parts[driver].v;
            h.grounded = false;
        }
        target(w);
        sync(w);
    }
    J save() const {
        J objects = J::list(), links = J::list(), lines = J::list(), hand = J::list();
        for (auto& b : parts)
            if (b.alive)
                objects.push(J{{"id", b.id},
                               {"kind", b.spec().key},
                               {"at", b.p.json()},
                               {"velocity", b.v.json()},
                               {"yaw", b.yaw},
                               {"paint", b.paint},
                               {"hp", b.hp},
                               {"charge", b.charge},
                               {"on", b.on},
                               {"fuel", b.oil},
                               {"spin", b.spin},
                               {"solarIn", b.solarIn},
                               {"fuelIn", b.fuelIn},
                               {"drain", b.drain},
                               {"rpm", b.rpm},
                               {"steering", b.steering},
                               {"pitch", b.pitch},
                               {"bank", b.bank},
                               {"frameYaw", b.frameYaw},
                               {"hoverHeight", b.hoverHeight},
                               {"pivot", b.pivot.json()},
                               {"travel", A{b.travel[0], b.travel[1], b.travel[2], b.travel[3]}},
                               {"contacts", b.contacts},
                               {"supportedMass", b.support},
                               {"brakePressure", b.pressure},
                               {"grade", b.grade},
                               {"topSpeed", b.topSpeed},
                               {"ratedOutput", b.rating()},
                               {"output", b.output},
                               {"impulse", b.lastImpulse},
                               {"hitFrame", b.hitFrame},
                               {"stress", b.stress},
                               {"load", b.load},
                               {"mass", b.spec().mass},
                               {"capacity", b.spec().limit}});
        for (auto& e : bonds) {
            J pairs = J::list();
            const auto& a = parts[e.a];
            const auto& b = parts[e.b];
            bool hitch = tandem(a, b);
            if (hitch) {
                for (int x = 0; x < a.spec().w; ++x)
                    pairs.push(A{(a.spec().d - 1) * a.spec().w + x, x});
            } else {
                for (int j = 0; j < a.spec().w * a.spec().d; j++)
                    for (int k = 0; k < b.spec().w * b.spec().d; k++)
                        if (flat(a.stud(j) - b.stud(k)).sq() < .0001f) pairs.push(A{j, k});
            }
            links.push(J{{"a", a.id}, {"b", b.id}, {"pins", e.n}, {"sockets", pairs},
                         {"kind", hitch ? "coupler" : motorContact(e) ? "motorContact" : "stud"},
                         {"hp", e.hp}, {"load", e.load}});
        }
        for (auto& e : wires)
            lines.push(J{{"a", name(e.a)},
                         {"b", name(e.b)},
                         {"kind", "wire"},
                         {"length", (parts[e.a].p - parts[e.b].p).len()}});
        for (int i : held)
            hand.push(name(i));
        J path = J::list(), poses = J::list(), guide = J::list();
        for (auto p : trajectory)
            path.push(p.json());
        for (size_t i = 0; i < held.size() && i < ghost.size(); i++)
            poses.push(J{{"id", name(held[i])}, {"at", ghost[i].json()}, {"yaw", angles[i]}});
        for (size_t i = 0; i < held.size() && i < placement.size(); i++)
            guide.push(J{{"id", name(held[i])}, {"at", placement[i].json()}, {"yaw", placementYaw[i]}});
        return J{{"meterId", meterId},
                 {"watchCell", watchCell},
                 {"batteryPage", batteryPage},
                 {"pinned", pinned},
                 {"bodyHP", bodyHP},
                 {"palette", palette},
                 {"dismantle", dismantle},
                 {"pushing", name(pushing)},
                 {"useFrames", useFrames},
                 {"standingSeat", name(standingSeat)},
                 {"standingBlock", name(standingBlock)},
                 {"inheritedMotion", inheritedMotion.json()},
                 {"parts", objects},
                 {"heldPose", poses},
                 {"placementPreview", guide},
                 {"gaitDir", gaitDir.json()},
                 {"trajectory", path},
                 {"landing", trajectory.empty() ? V{}.json() : landing.json()},
                 {"building", building},
                 {"originalPaint", originalPaint},
                 {"pending", pending && grip >= 0},
                 {"below", below},
                 {"aimThrow", aimThrow},
                 {"strong", strong},
                 {"throwPower", throwPower},
                 {"slot", slot},
                 {"page", 0},
                 {"runBlend", runBlend},
                 {"batFrames", batFrames},
                 {"throwFrames", throwFrames},
                 {"links", links},
                 {"wires", lines},
                 {"motorStackContacts", true},
                 {"chassisCouplers", true},
                 {"grip", name(grip)},
                 {"held", hand},
                 {"turn", turn},
                 {"driver", name(driver)},
                 {"wiring", wiring},
                 {"source", name(source)},
                 {"sunlight", day},
                 {"serial", serial},
                 {"health", health},
                 {"knock", knock.json()},
                 {"stun", stun},
                 {"flash", flash},
                 {"swing", swing},
                 {"hits", hits},
                 {"broken", breaks},
                 {"walk", walk},
                 {"selection", catalog[selection].key},
                 {"paint", tint},
                 {"pins", lastPins},
                 {"warning", warning}};
    }
    BlockYard(World& w, const J& restore) {
        auto& config = w.data.at("blocks");
        bool resume = restore.object();
        auto& s = resume ? restore : config;
        meterId = s.str("meterId");
        watchCell = s.str("watchCell");
        batteryPage = std::clamp(s.integer("batteryPage"), 0, (maxParts - 1) / cellsPerPage);
        pinned = s.yes("pinned");
        if (s.at("bodyHP").object()) bodyHP = s.at("bodyHP");
        yardGravity = w.physics.gravity;
        hill = vec(config.at("testHill"));
        hill.y = std::clamp(hill.y, 0.f, 12.f);
        water = vec(config.at("waterCenter"));
        waterHalf = {config.at("waterSize")[0].f() * .5f, 0, config.at("waterSize")[1].f() * .5f};
        extent = std::clamp(config.num("extent", 48), 12.f, 1000.f);
        day = sat(s.num("sunlight", 1));
        serial = s.integer("serial");
        health = std::clamp(s.num("health", 100), 0.f, 100.f);
        knock = vec(s.at("knock"));
        stun = s.integer("stun");
        flash = s.integer("flash");
        swing = s.integer("swing");
        breaks = s.integer("broken");
        hits = s.integer("hits");
        walk = s.num("walk");
        gaitDir = s.has("gaitDir") ? vec(s.at("gaitDir")).unit() : front;
        selection = type(s.str("selection", "brick"));
        tint = std::clamp(s.integer("paint", -1), -1, 6);
        warning = s.integer("warning");
        for (auto& obj : s.at("parts").items())
            add(obj, resume);
        if (resume)
            for (auto& obj : s.at("links").items()) {
                int a = get(obj.str("a")), b = get(obj.str("b")), count = obj.integer("pins");
                require(a != b && count >= 1 && count == pins(parts[a], parts[b]), "Invalid saved joint");
                bonds.push_back({a, b, count, sat(obj.num("hp", 1)), obj.num("load")});
            }
        for (auto& obj : s.at("wires").items())
            cable(get(obj.str("a")), get(obj.str("b")));
        grip = index(s.str("grip"));
        driver = index(s.str("driver"));
        standingSeat = index(s.str("standingSeat"));
        standingBlock = index(s.str("standingBlock", s.str("standingSeat")));
        inheritedMotion = flat(vec(s.at("inheritedMotion")));
        source = index(s.str("source"));
        for (auto& obj : s.at("held").items())
            held.push_back(get(obj.text()));
        require((grip < 0 && held.empty()) || (grip >= 0 && carrying(grip) && driver < 0),
                "Invalid held assembly");
        require(driver < 0 || parts[driver].type == Control, "Invalid driver");
        if (resume && live(driver) && !s.at("parts")[0].has("frameYaw")) {
            auto chassis = groups();
            int heading = driver;
            for (int i = 0; i < size(); ++i)
                if (chassis.same(driver, i) && (parts[i].type == Wheels || parts[i].type == Boat)) {
                    heading = i;
                    break;
                }
            for (int i = 0; i < size(); ++i)
                if (chassis.same(driver, i)) parts[i].frameYaw = parts[heading].yaw;
        }
        // Older builds had no sockets above an engine. Recover resting, aligned
        // stacks once, never reattach an intentionally separated motor on future loads.
        if (resume && !s.yes("motorStackContacts")) {
            for (int i = 0; i < size(); ++i)
                if (parts[i].type == Motor && !carrying(i))
                    for (int j = i + 1; j < size(); ++j)
                        if (parts[j].type == Motor && !carrying(j) && (parts[i].v - parts[j].v).sq() < .01f)
                            link(i, j);
        }
        if (resume && !s.yes("chassisCouplers")) {
            auto frame = groups(), net = groups(true);
            for (int i = 0; i < size(); ++i)
                if (parts[i].type == Wheels && !carrying(i))
                    for (int j = i + 1; j < size(); ++j)
                        if (!carrying(j) && (frame.same(i, j) || net.same(i, j)) &&
                            (tandem(parts[i], parts[j]) || tandem(parts[j], parts[i])))
                            link(i, j);
        }
        // Old part slots map to the hammer with their saved recipe. Only row one had a bat.
        slot = s.integer("page") == 0 && s.integer("slot") == 1 ? 1 : 0;
        originalPaint = std::clamp(s.integer("originalPaint", -1), -1, 6);
        pending = grip >= 0 && s.yes("pending");
        below = s.yes("below");
        building = grip >= 0 && s.yes("building");
        aimThrow = grip >= 0 && !building && s.yes("aimThrow");
        strong = s.yes("strong");
        throwPower = sat(s.num("throwPower", .5f));
        batFrames = s.integer("batFrames");
        throwFrames = s.integer("throwFrames");
        runBlend = s.num("runBlend");
        palette = s.yes("palette");
        dismantle = s.yes("dismantle");
        pushing = index(s.str("pushing"));
        updateSupport(w.player);
        useFrames = 0;
        wiring = s.yes("wiring");
        turn = s.num("turn");
        lastPins = s.integer("pins");
        power(0, 0);
        target(w);
        sync(w);
    }
};
} // namespace hn
