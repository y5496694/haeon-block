    // Included inside BlockYard. The fortress is separate from the movable assemblies.
    enum Weapon { Rifle, Shotgun, Bazooka, Pistol, Sniper, WeaponCount };
    struct WeaponSpec {
        const char *label, *style;
        int capacity, interval, reload, pellets;
        // Cone tangents at the hip and through the sights, then gravity in world units/s².
        float speed, hipSpread, aimedSpread, gravity, damage, wear;
    };
    static constexpr WeaponSpec guns[] = {
        {"블록 건", "레드도트 · 연사", 30, 6, 96, 1, 96, .072f, .0018f, 8.5f, 26, .036f},
        {"블록 샷건", "기계식 · 산탄", 6, 44, 135, 8, 75, .165f, .062f, 14.8f, 16, .011f},
        {"블록 바주카", "범위 폭발", 1, 64, 156, 1, 40, .047f, .001f, 3.7f, 150, .24f},
        {"블록 권총", "기계식 · 단발", 12, 15, 66, 1, 108, .059f, .002f, 14.f, 42, .048f},
        {"블록 저격총", "고배율 · 단발", 5, 69, 139, 1, 192, .116f, .0003f, 6.5f, 115, .18f}};
    int gun = Rifle, cooldown = 0, loading = 0, hitMark = 0, shotsFired = 0;
    int ammo[WeaponCount] = {30, 6, 1, 12, 5};
    // The firing delay is shared across weapon swaps, the visual kick is not.
    int cooldownGun=-1;
    int shotAge()const{
        int interval=guns[gun].interval;
        return cooldown&&cooldownGun==gun&&cooldown<=interval?interval-cooldown:1000;
    }
    float recoil()const{
        static constexpr float duration[]={6,13,17,9,15};
        return 1-smooth(shotAge()/duration[gun]);
    }
    float reloadProgress()const{return loading?1.f-loading/float(guns[gun].reload):0.f;}
    float zoom = 0;
    bool waitRelease = false;
    enum HitKind { NoHit, BlockHit, SoldierHit, KillHit };
    HitKind hitKind = NoHit;
    static int markTicks(HitKind kind) {
        return kind == KillHit ? 21 : kind == SoldierHit ? 11 : kind == BlockHit ? 9 : 0;
    }
    void confirmHit(HitKind kind) {
        // A shotgun volley or explosion gets one marker. Keep the strongest result visible.
        if (hitMark > 0 && kind < hitKind && (hitKind == KillHit || hitMark > 6)) return;
        hitKind = kind;
        hitMark = markTicks(kind);
    }
    struct Marker {
        float inner, outer, width;
    };
    Marker hitShape() const {
        bool kill = hitKind == KillHit;
        float age = float(markTicks(hitKind) - hitMark);
        float pop = 1 - smooth(age / (kill ? 9.f : 5.f));
        float tail = smooth(hitMark / (kill ? 7.f : 4.f));
        float inner = (kill ? 12.f : 9.f) + pop * (kill ? 4.f : 1.5f);
        float length = (kill ? 13.f : 8.f) + pop * (kill ? 5.f : 2.5f);
        return {inner, inner + length * tail, (kill ? 5.f : 3.f) * (.45f + .55f * tail) + pop};
    }
    float spreadCone(const Character& player) const {
        const auto& spec = guns[gun];
        float instability = player.grounded ? 1 + .66f * runBlend + .38f * skid - .19f * crouch : 1.97f;
        float hip = spec.hipSpread * instability;
        float aimed = spec.aimedSpread * (1 + .25f * runBlend);
        return hip + (aimed - hip) * smooth(zoom);
    }
    float crosshairGap(const Character& player) const {
        if (!armed()) return 10.f;
        return 10.f + std::min(36.f, spreadCone(player) * 225.f) * (1 - smooth(zoom));
    }
    static int gunCell(float x, float y) {
        x += 416;
        return y >= 310 && y < 488 && x >= 0 && x < 832 && fmodf(x, 168.f) < 160 ? int(x / 168) : -1;
    }
    bool armed() const { return item() == Gun && !wiring && source < 0 && driver < 0 && grip < 0; }
    enum Structure { Wall, Tower, Gate, House, Keep, Crate, RaidSwitch };
    enum Role { Sword, Gunner, Runner, Triple, Shotgunner, FiveShot, Rocketeer, Sharpshooter, RoleCount };
    struct Masonry {
        V center, half;
        int kind;
        float hp = 1;
        int hitFrame = -1000;
        float fall=0;
    };
    struct Guard {
        V home, end, feet, lastSeen;
        bool rifle, returning = false;
        float hp = 100, yaw = 180, phase = 0;
        int cooldown = 0, alert = 0, hurt = 0, windup = 0;
        V push;
        int lastBody = 0, impactWait = 0;
        int role = Sword, burst = 0, transport = -1, seat = 0, muzzle = 0, breach = 0;
        float maxHp = 100;
        Armor armor;
        int shout=0;
        string foe;
    };
    // Peaceful NPCs share guard hit geometry and armour but never count
    // towards castle kills, raid objectives, or wave replacement.
    enum {Shopkeeper,Escort,Villager,Patrol,Responder,Hunter,PoliceCar,PoliceHeli,CivilCar,Motorist,Pirate};
    struct Citizen: Guard {
        int job=Shopkeeper,style=-1,persona=0,dir=1,restock=0;
        int respawn=0,provoked=0,anger=0;
        string id,employer,rideKey;
        int claim=0,deckRoot=-1;
        bool atWheel=false;
        std::map<int,int> bought;
        bool available()const{return hp>0&&alert==0;}
        Citizen(){rifle=false;}
    };
    std::map<string,Citizen> townsfolk;
    struct Round {
        V p, v;
        int kind, life;
        bool enemy;
        int mount = -1;
        string owner;
    };
    struct Burst {
        V p;
        int life;
        bool blast;
        V normal;
        bool soldier = false, fuel = false;
    };
    vector<Masonry> fort;
    vector<Guard> guards;
    vector<Round> rounds;
    vector<Burst> sparks;
#include "block_impacts.inl"
    bool ironSight() const { return gun == Pistol || gun == Shotgun; }
    float aimFov() const {
        return gun == Pistol    ? 41.f
               : gun == Shotgun ? 46.f
               : gun == Bazooka ? 32.f
               : gun == Rifle   ? 36.f
                                : 16.f;
    }
    float aimSensitivity() const { return mountAiming() ? .74f : 1 - (1 - aimFov() / 55.f) * smooth(zoom); }
    const char* sightName() const {
        return ironSight() ? "iron" : gun == Bazooka ? "launcher" : gun == Rifle ? "redDot" : "scope";
    }
    static constexpr V castle{0, 0, -212};
    static constexpr V entrance{0, 0, -139};
    static constexpr V controllerPos{-8.10f, 0, -.8f};
    struct Carrier {
        V at, velocity;
        float yaw = 180, hp = 150;
        bool airborne = false, dropped = false;
        int age = 0, empty = 0, ram = 0;
        Q facing() const { return Q::axis(up, yaw * rad); }
        V center() const { return at + up * (airborne ? 1.19f : .87f); }
        V half() const { return airborne ? V{1.92f, 1.17f, 3.03f} : V{1.94f, .86f, 3.12f}; }
    };
    vector<Carrier> carriers;
    struct RaidScore {
        int wave = 0, kills = 0;
        bool beats(RaidScore other) const {
            return wave > other.wave || (wave == other.wave && kills > other.kills);
        }
        J save() const { return J{{"wave", wave}, {"kills", kills}}; }
        static RaidScore read(const J& doc) {
            int stage = std::clamp(doc.integer("wave"), 0, 1000000);
            return {stage, stage ? std::clamp(doc.integer("kills"), 0, 1000000000) : 0};
        }
    };
    RaidScore raidBest, raidLast;
    int raidWave = 0, nextWave = 0, raidReserve = 0, raidKills = 0, raidReport = 0;
    bool raidDefeatPending = false, raidRecord = false;
    static constexpr int reportTicks = 600;
    void mergeRaidBest(World& w, RaidScore score) {
        if (score.beats(raidBest)) {
            raidBest = score;
            raidRecord = false;
            w.state["raidBestWave"] = raidBest.wave;
            w.state["raidBestKills"] = raidBest.kills;
        }
    }
    int waveSize() const { return 12 + 3 * (raidWave - 1); }
    bool switchHeld = false;
    static constexpr int maxRaid = 60, intermission = 600;
    void makeCastle() {
        auto build = [&](int kind, float x, float z, float width, float height, float depth, float base = 0) {
            fort.push_back({castle + V{x, base + height * .5f, z}, V{width, height, depth} * .5f, kind});
        };
        for (float side : {-1.f, 1.f}) {
            for (int j = 0; j < 10; j++)
                build(Wall, side * 42, -27 + 6.f * j, 3, 8, 6);
            for (float z : {-36.f, 36.f})
                build(Tower, side * 42, z, 10, 15, 12);
            build(Tower, side * 10, 36, 8, 13, 9);
            for (int j = 0; j < 4; ++j)
                build(Wall, side * (16.875f + 5.75f * j), 36, 5.75f, 8, 3);
            for (float z : {-11.f, 12.f})
                build(House, side * 21, z, 13, z > 0 ? 6.f : 8.f, 12);
            for (float z : {-22.f, 23.f})
                build(Crate, side * 13, z, 4, 2.3f, 3);
            build(Crate, side * 6, 1, 3.5f, 1.55f, 4);
        }
        for (int j = -5; j <= 5; j++)
            build(Wall, j * (74.f / 11), -36, 74.f / 11, 8, 3);
        build(Gate, 0, 36, 12, 3.5f, 3, 7);
        build(Keep, 0, -24, 17, 16, 14);
        fort.push_back({controllerPos + up * 1.05f, {.96f, 1.05f, .96f}, RaidSwitch});
        patrolSquad();
    }
    void patrolSquad() {
        guards.clear();
        auto patrol = [&](bool rifle, float x, float z, float x2, float z2) {
            V home = castle + V{x, 0, z};
            guards.push_back({home, castle + V{x2, 0, z2}, home, home, rifle});
            guards.back().armor.tier=1;
            guards.back().role = rifle ? Gunner : Sword;
            guards.back().cooldown = 20 + int(guards.size()) * 3;
        };
        patrol(false, -7, 43, 7, 43);
        patrol(true, 4, 30, -4, 30);
        for (float s : {-1.f, 1.f}) {
            patrol(false, 19 * s, 26, 5 * s, 26);
            patrol(true, 9 * s, 4, 9 * s, 21);
            patrol(false, 34 * s, -22, 34 * s, 22);
            patrol(true, 28 * s, -24, 17 * s, -24);
            patrol(false, 11 * s, -12, 2 * s, -12);
        }
    }
    // Intersect a finite ray with a box in its local coordinates. No tunnelling across thin plates.
    static float rayBox(V o, V d, V h, float limit) {
        float nearT = 0, farT = limit;
        for (int j = 0; j < 3; ++j) {
            if (fabsf(d[j]) < 1e-6f) {
                if (fabsf(o[j]) > h[j]) return limit;
                continue;
            }
            float a = (-h[j] - o[j]) / d[j], b = (h[j] - o[j]) / d[j];
            nearT = std::max(nearT, std::min(a, b));
            farT = std::min(farT, std::max(a, b));
            if (nearT > farT) return limit;
        }
        return nearT;
    }
#include "block_wildlife.inl"
    struct ContactPoint {
        float distance;
        int wall = -1, part = -1, soldier = -1;
        bool player = false;
        int carrier = -1;
        bool terrain = false;
        int peer = -1;
        const Citizen* npc=nullptr;
        int animal=-1;
    };
#include "block_pvp.inl"
    ContactPoint cover(V from, V dir, float distance, Groups* frame = nullptr, int mount = -1) const {
        ContactPoint hit{distance};
        if (from.z - distance < -165 || (from - controllerPos).sq() < (distance + 4) * (distance + 4))
            for (int i = 0; i < int(fort.size()); ++i) {
                const auto& m = fort[i];
                if (m.hp <= 0) continue;
                float t = rayBox(from - m.center, dir, m.half, hit.distance);
                if (t < hit.distance) hit = {t, i};
            }
        for (int i = 0; i < size(); ++i) {
            const auto& b = parts[i];
            if (!b.alive || (from - b.p).sq() > (distance + 6) * (distance + 6)) continue;
            if (frame && frame->same(mount, i)) continue;
            Q inv = (b.tilt() * b.q()).inverse();
            V o=inv*(from-b.visualPoint(b.center())), d=inv*dir;
            b.solids([&](V offset,V half){
                float t=rayBox(o-offset,d,half,hit.distance);
                if (t<hit.distance) hit={t,-1,i};
            });
        }
        if(terrainEnabled()){
            auto ground=terrainRay(from,dir,hit.distance);
            if(ground.type){hit={ground.distance};hit.terrain=true;}
        }else if (dir.y < 0 && from.y >= 0 && -from.y / dir.y < hit.distance) hit = {-from.y / dir.y};
        if (hill.y > 0 && fabsf(from.x - hill.x) < 27 + hit.distance &&
            fabsf(from.z - hill.z) < 50 + hit.distance)
            for (float t = 0; t < hit.distance; t += .25f) {
                V p = from + dir * t;
                if (p.y < hillSurface(p)&&hillSurface(p)>0) {
                    hit = {t};
                    break;
                }
            }
        return hit;
    }
    ContactPoint traceRound(const World& w, V from, V dir, float distance, bool enemy,
                            Groups* frame = nullptr, int mount = -1) const {
        auto hit = cover(from, dir, distance, frame, mount);
        if (enemy && !fight) {
            auto& h = w.player;
            V half{h.radius, h.height * .5f, h.radius};
            float t = rayBox(from - h.feet - up * half.y, dir, half, hit.distance);
            if (t < hit.distance) hit = {t, -1, -1, -1, true};
        } else if(!enemy) {
            for (int i = 0; i < int(carriers.size()); ++i) {
                const auto& car = carriers[i];
                if (car.hp <= 0) continue;
                Q inv = car.facing().inverse();
                float t = rayBox(inv * (from - car.center()), inv * dir, car.half(), hit.distance);
                if (t < hit.distance) hit = {t, -1, -1, -1, false, i};
            }
            for (int i = 0; i < int(guards.size()); ++i) {
                auto& g = guards[i];
                if (g.hp <= 0) continue;
                float t = rayBox(from - g.feet - up * 1.42f, dir, {.68f, 1.42f, .68f}, hit.distance);
                if (t < hit.distance) hit = {t, -1, -1, i};
            }
            for(const auto& [id,g]:townsfolk){
                if(g.hp<=0||(g.feet-from).sq()>(hit.distance+5)*(hit.distance+5))continue;
                float t=traffic(g)?cabinRay(g,from,dir,hit.distance):rayBox(from-g.feet-up*1.4f,dir,{.66f,1.4f,.66f},hit.distance);
                if(t<hit.distance){hit={t};hit.npc=&g;}
            }
            for(int i=0;i<int(wildlife.size());++i){
                const auto& f=wildlife[i];
                if(f.hp<=0||(f.p-from).sq()>(hit.distance+3)*(hit.distance+3))continue;
                float t=f.trace(from,dir,hit.distance);
                if(t<hit.distance){hit={t};hit.animal=i;}
            }
        }
        aimAtPeers(w,from,dir,enemy,hit);
        return hit;
    }
#include "block_mount.inl"
    static bool nearFort(V p) {
        return (fabsf(p.x) < 62 && fabsf(p.z - castle.z) < 58) || flat(p - controllerPos).sq() < 16 * 16;
    }
    // Resolve on the minimum penetration axis for a rotated moving assembly.
    static V wallPush(const Masonry& m, const Part& b) {
        if (m.hp <= 0) return {};
        V d = b.center() - m.center, h = b.half();
        float best = m.half.y + h.y - fabsf(d.y);
        if (best <= 0 || fabsf(d.x) > m.half.x + 5 || fabsf(d.z) > m.half.z + 5) return {};
        V axis = up;
        V x = b.q() * right, z = b.q() * front;
        for (V a : {right, front, x, z}) {
            float overlap =
                dot(absv(a), m.half) + fabsf(dot(x, a)) * h.x + fabsf(dot(z, a)) * h.z - fabsf(dot(a, d));
            if (overlap <= 0) return {};
            if (overlap < best) {
                best = overlap;
                axis = a;
            }
        }
        return axis * (dot(axis, d) < 0 ? -best : best);
    }
    void combatSound(World& w, const char* asset, float db = -6) {
        if (w.sounds.size() < 48 && w.data.at("assets").has(asset)) w.sounds.push_back({asset, db, false, ""});
    }
    // Shared events occur on whichever avatar advances physics first.
    // Deliver them to nearby listeners, independent of simulation order.
    void battleSound(World& w,V at,const char* asset,float db=-6){
        if(!fight){combatSound(w,asset,db);return;}
        for(auto* p:fight->actors){
            float d=(p->player.feet-at).len();
            if(d<96)combatSound(*p,asset,db-std::max(0.f,d-6)*.34f);
        }
    }
    void reload(World& w) {
        if (!loading && ammo[gun] < guns[gun].capacity) {
            loading = guns[gun].reload;
            combatSound(w, "reload");
        }
    }
    void triggerGun(World& w) {
        if (loading || cooldown || waitRelease) return;
        if (!ammo[gun]) {
            reload(w);
            return;
        }
        const auto& spec = guns[gun];
        Camera c = view(w);
        auto hit = traceRound(w, c.eye, c.forward, 190, false);
        V pointOnRay = c.eye + c.forward * hit.distance;
        V origin = w.player.feet + up * (1.95f - stanceDrop());
        if (onTop(w.player, standingBlock)) origin = parts[standingBlock].visualPoint(origin);
        // On the launcher the optic is mounted on the left of the tube.
        float bore = gun == Bazooka ? .33f : 0.f;
        V offset = c.horizontal * (.72f + (bore - .72f) * smooth(zoom));
        if (cover(origin, c.horizontal, offset.len()).distance >= offset.len()) origin += offset;
        V dir = (pointOnRay - origin).unit();
        if (dot(dir, c.forward) < .35f) dir = c.forward;
        if (gun == Pistol || gun == Sniper) waitRelease = true;
        respawnShield=0;
        ++shotsFired;
        Rng pattern{0x9e3779b9u * uint32_t(shotsFired) + uint32_t(gun) * 137u};
        float rotation = tau * pattern.unit();
        float cone = spreadCone(w.player);
        for (int j = 0; j < spec.pellets; ++j) {
            // Uniform area, with a stratified radius for the eight pellets. Replays use
            // the shot counter so reloading a save also restores the shot sequence.
            float a = rotation + j * 2.39996f + (spec.pellets > 1 ? pattern.range(-.24f, .24f) : 0.f);
            float spread = cone * sqrtf((j + pattern.unit()) / spec.pellets);
            V v = dir + (c.horizontal * cosf(a) + c.vertical * sinf(a)) * spread;
            rounds.push_back({origin, v.unit() * spec.speed, gun, gun == Bazooka ? 255 : 132, false,-1,w.local});
        }
        battleSound(w, origin, gun == Bazooka || gun == Shotgun || gun == Sniper ? "blast" : "shot");
        cooldownGun=gun;
        cooldown = spec.interval;
        if (!--ammo[gun]) reload(w);
    }
    void wound(World& w, Guard& g, float amount, V impulse, World* attacker=nullptr) {
        if (g.hp <= 0) return;
        if(!fight)attacker=&w;
        g.push += impulse;
        if (g.push.len() > 30) g.push = g.push.unit() * 30;
        float spill=g.armor.absorb(amount);
        g.hp = std::max(0.f, g.hp - spill);
        g.hurt = 9;
        if(attacker){
            auto& source=*attacker->yard;
            if(spill<amount)source.armorHit(g.armor);
            source.confirmHit(g.hp==0?KillHit:SoldierHit);
            if(fight&&g.foe!=attacker->local){
                g.windup=g.burst=0;
                g.foe=attacker->local;
            }
            g.lastSeen=attacker->player.feet;
            g.alert=150;
        }
        if (g.hp == 0) {
            if (raidWave && !raidDefeatPending) ++raidKills;
            if(voyage.active&&castleReady){
                if(attacker)attacker->yard->creditJob(Defend);
                unsigned h=Voyage::hash(int(g.home.x)+w.frame,int(g.home.z));
                dropItem(g.feet+up*1.18f,h%3==0?Seed:h%3==1?Potato:Carrot,1+int(h>>5&1));
            }
            g.shout=0;g.foe.clear();
            collapse(g);
            battleSound(w,g.feet,"crack");
        }
    }
    bool batWall(World& w) {
        // Find the block under the reticle, then check physical reach from the hand.
        V origin = w.player.feet + up * (1.45f - stanceDrop() * .6f);
        auto c = view(w);
        auto aimHit = cover(c.eye, c.forward, 15);
        V swingDir = (c.eye + c.forward * aimHit.distance - origin).unit();
        auto hit = cover(origin, swingDir, 4.6f);
        if (hit.part >= 0) return false;
        if (hit.wall < 0) {
            swingDir = Q::axis(up, w.yaw * rad) * front;
            hit = cover(origin, swingDir, 4.6f);
        }
        if (hit.wall < 0) return false;
        if (fort[hit.wall].kind == RaidSwitch) return true;
        wearWall(w, hit.wall, .51f, swingDir * 8);
        sparks.push_back({origin + swingDir * hit.distance, 16, false, -swingDir});
        confirmHit(BlockHit);
        if (fort[hit.wall].hp > 0) combatSound(w, "hammer");
        return true;
    }
    bool batGuard(World& w) {
        respawnShield=0;
        V o = w.player.feet + up * (1.45f - stanceDrop() * .6f), forward = Q::axis(up, w.yaw * rad) * front;
        Guard* victim = nullptr;
        float best = 4.5f;
        for (auto& g : guards) {
            V d = g.feet + up * 1.45f - o;
            float l = d.len();
            if (g.hp <= 0 || l >= best || dot(flat(d).unit(), forward) < .42f) continue;
            if (cover(o, d.unit(), l).distance < l) continue;
            best = l;
            victim = &g;
        }
        Citizen* local=nullptr;
        bool club=item()==Bat;
        float reach=club?4.5f:toolGroup(item())>=0?3.65f:3.15f;
        for(auto& [id,g]:townsfolk){
            if(g.hp<=0)continue;
            V d=g.feet+up*1.42f-o;
            float l=d.len();
            if(l>reach||l>=best||fabsf(d.y)>2.05f||dot(flat(d).unit(),forward)<(club?.42f:.73f))continue;
            if(cover(o,d.unit(),l).distance<l-.001f)continue;
            best=l;local=&g;
        }
        Animal* animal=nullptr;
        for(auto& f:wildlife){
            V d=f.p-o;
            float l=d.len();
            if(!f.hp||l>reach+f.info().extent.z*.45f||l>=best||fabsf(d.y)>2.6f)continue;
            if(dot(d.unit(),view(w).forward)<(club?.38f:.64f))continue;
            if(cover(o,d.unit(),l).distance<l-.001f)continue;
            best=l;animal=&f;
        }
        if(swingAtPeer(w,o,forward,best))return true;
        if(animal){
            woundAnimal(w,*animal,club?55.f:toolGroup(item())>=0?22.f:14.f,forward*(club?4.f:1.65f));
            sparks.push_back({animal->p-forward*.37f,12,false,-forward,true});
            combatSound(w,"hammer");return true;
        }
        if(local){
            woundCitizen(w,*local,club?55.f:toolGroup(item())>=0?22.f:14.f,forward*(club?5.5f:2.15f),&w);
            sparks.push_back({local->feet+up*1.4f-forward*.48f,12,false,-forward,true});
            combatSound(w,"hammer");return true;
        }
        if (!victim) return false;
        wound(w, *victim, 55, forward * 4.2f, &w);
        victim->windup = 0;
        victim->cooldown = 36;
        combatSound(w, "hammer");
        return true;
    }
    void hurtPlayer(World& w, float amount, Harm cause = Harm::Other, V from = {}, bool directStrike=false) {
        if ((stun&&!directStrike)||respawnShield) return;
        float loss=cause==Harm::Drowning||cause==Harm::Hunger?amount:armor.absorb(amount);
        signalDamage(loss,cause,from);
        shieldLoss=amount-loss;
        health = std::max(0.f, health - loss);
        ++hits;
        stun = 20;
        flash = 13;
        combatSound(w, "crack", -10);
        if (health <= 0) respawnAfterDefeat(w);
    }
    void respawnAfterDefeat(World& w) {
        skyTrip=landAt=0;
        raidDefeatPending = raidWave > 0;
        health = 100;
        // An invalid placement preview cannot be released. Leave the assembly
        // at its last valid world transform when the worker respawns.
        if (pending) cancelBuild(w);
        if (grip >= 0) {
            if (allowed && ghost.size() == held.size())
                release({}, false);
            else {
                grip = -1;
                held.clear();
                ghost.clear();
                angles.clear();
                building = false;
            }
            cancelThrow();
        }
        spillInventory(w);
        if(tale.stars)standDown(w,false);
        if(tale.hunt.active||tale.bounty)endHunt(w);
        for(auto& [id,g]:townsfolk)if(g.foe==w.local)g.alert=0;
        driver = rowing = -1;
        swimming=underwater=false;
        swimEnergy=100;
        stand(w);
        w.player.feet = w.spawn;
        w.player.velocity = knock = inheritedMotion = {};
        standingBlock = standingSeat = -1;
        if(voyage.active)protectArrival(w,true);
        w.yaw = -32;
        w.pitch = -12;
        stun = 110;
        if(w.survivalHost)respawnShield=110;
        zoom = 0;
        palette = false;
        note(w, respawnNotice(), "crack");
    }
    void wearPart(World& w, int i, float amount, V push) {
        if (!live(i) || i == driver || reservedSeats.contains(i) || carrying(i)) return;
        auto& b = parts[i];
        b.hp = std::max(0.f, b.hp - amount / ((1 + .016f * b.spec().mass)*resilience(b)));
        b.hitFrame = w.frame;
        b.lastImpulse = 0; // A new combat hit replaces the landing feedback.
        if (b.hp > 0) return;
        breakPieces(b, push);
        isolate(i);
        uncable(i);
        b.alive = false;
        ++breaks;
        if (i == source) source = -1;
        if (i == standingBlock) standingSeat = standingBlock = -1;
        combatSound(w, "crack");
    }
    void wearWall(World& w, int i, float amount, V push) {
        auto& m = fort[i];
        if (m.hp <= 0 || m.kind == RaidSwitch) return;
        float armour = m.kind == Crate ? 1 : m.kind == Tower || m.kind == Keep ? 7.f : 3.f;
        m.hp = std::max(0.f, m.hp - amount / armour);
        m.hitFrame = w.frame;
        if (m.hp <= 0) {
            dropItem(m.center,m.kind==Crate?WoodCube:RockCube,std::max(1,int(m.half.x*m.half.y*m.half.z+.5f)));
            scatter(m.center, m.half, {}, 1, push, m.kind != Crate);
            ++breaks;
            combatSound(w, "crack");
        }
    }
    bool flammable(int i) const { return live(i) && parts[i].type == Fuel && parts[i].oil > 0 && !carrying(i); }
    // Store a single ignition time on the live can, so converging blast
    // fronts cannot double-count it or leave a timer on a recycled slot.
    bool ignite(int i, int delay) {
        if (!flammable(i)) return false;
        auto& fuse = parts[i].ignition;
        if (!fuse || delay < fuse) fuse = delay;
        return true;
    }
    // Follow studs and chassis couplers only. A power lead or a nearby parked car
    // must not turn the entire workshop into one vehicle.
    vector<int> vehicleAtTank(int tank) const {
        auto assembly = groups();
        vector<int> ids;
        bool frame = false, rotor = false, blade = false;
        for (int i = 0; i < size(); ++i) {
            if (!live(i) || !assembly.same(tank, i)) continue;
            ids.push_back(i);
            auto type = parts[i].type;
            frame |= type == Wheels || type == Locomotive || type == Skids || poweredHull(type);
            rotor |= type == Rotor;
            blade |= type == Propeller;
        }
        if (!frame && !(rotor && blade)) ids.clear();
        return ids;
    }
    void wreckVehicle(World& w, int tank, const vector<int>& ids) {
        if (ids.empty()) return;
        V center{};
        float mass = 0;
        for (int j : ids) {
            auto& b = parts[j];
            center += b.center() * b.spec().mass;
            mass += b.spec().mass;
        }
        center = center / mass;
        auto contains = [&](int id) { return std::find(ids.begin(), ids.end(), id) != ids.end(); };
        if(fight){
            for(auto* rider:fight->actors){
                auto& y=*rider->yard;
                int id=y.driver>=0?y.driver:y.rowing;
                if(!contains(id))continue;
                auto& place=parts[id];
                rider->player.feet=place.p+up*(place.spec().h+.05f);
                rider->player.grounded=false;
                y.driver=y.rowing=y.standingBlock=y.standingSeat=-1;
                y.useFrames=0;y.mountIndex=-1;
                fight->add(nullptr,rider,Harm::Fuel,55,flat(place.v)+place.q()*right*10+up*14,
                           parts[tank].center()-place.center());
            }
        }else if (contains(driver)) {
            auto& seat = parts[driver];
            w.player.feet = seat.p + up * (seat.spec().h + .05f);
            w.player.grounded = false;
            w.player.velocity = up * 14;
            knock = flat(seat.v) + seat.q() * right * 10;
            driver = -1;
            useFrames = 0;
            hurtPlayer(w, 55, Harm::Fuel, parts[tank].center() - seat.center());
        }
        if (contains(standingBlock) || contains(standingSeat)) {
            standingSeat = standingBlock = -1;
            inheritedMotion = {};
        }
        for(auto& [key,g]:townsfolk)if(g.job==Pirate&&g.hp>0&&contains(index(g.rideKey)))
            woundCitizen(w,g,260,flat(g.feet-center).unit()*11+up*10,civilShooter(w));
        int links = int(bonds.size());
        // Release usable, damaged parts with their own mass and collision shapes.
        // Lighter pieces rise faster than the chassis so they clear each other.
        int n = 0;
        for (int j : ids) {
            auto& b = parts[j];
            isolate(j);
            uncable(j);
            if (j == tank) continue;
            float angle = 2.399963f * (++n);
            V fan{cosf(angle), 0, sinf(angle)};
            V away = flat(b.center() - center);
            V direction = (away + fan * (away.sq() < .25f ? 1.f : .52f)).unit();
            float lift = 1.f / sqrtf(1.f + .16f * b.spec().mass);
            b.v += direction * ((13 + (n % 4) * 2.f) * lift) +
                   up * ((10.f + .8f * (n % 4)) * lift + 4.f + std::clamp(b.p.y - center.y, 0.f, 5.f));
            if (b.v.len() > 100.f) b.v = b.v.unit() * 100.f;
            b.hp = std::max(.025f, b.hp * .55f);
            b.hitFrame = w.frame;
            b.hoverHeight = -1;
            b.rpm = b.pitch = b.bank = b.pressure = b.drift = 0;
            b.tumble = Part::tumbleDuration;
            if ((b.center() - parts[tank].center()).sq() < fuelRadius * fuelRadius) ignite(j, 6 + n % 6);
        }
        breaks += links - int(bonds.size());
        sparks.push_back({center, 26, true, up});
        scatter(center, {1.8f, 1.f, 2.3f}, {}, 5, up * 6);
    }
    void detonateFuel(World& w, int i) {
        if (!flammable(i)) return;
        auto& tank = parts[i];
        V at = tank.visualPoint(tank.center());
        auto wreck = vehicleAtTank(i);
        wreckVehicle(w, i, wreck);
        tank.ignition = 0;
        tank.oil = 0;
        // Remove the source before testing cover. Neighbouring cans are
        // scheduled for later ticks, never recursively detonated.
        wearPart(w, i, 2.f, up * 7);
        sparks.push_back({at, fuelFlashTicks, true, up, false, true});
        explosion(w, at, up, ContactPoint{0}, false, true, wreck);
    }
    void tickFuel(World& w) {
        vector<int> ready;
        for (int i = 0; i < size(); ++i) {
            auto& b = parts[i];
            if (!b.ignition || !flammable(i)) continue;
            if (b.ignition > 1)
                --b.ignition;
            else if (ready.size() < 4)
                ready.push_back(i);
        }
        for (int i : ready)
            detonateFuel(w, i);
    }
    void explosion(World& w, V p, V incoming, const ContactPoint& direct, bool hostile = false,
                   bool fuel = false, const vector<int>& wreck = {}) {
        battleSound(w,p,"blast");
        V origin = fuel ? p : p - incoming * .08f;
        float radius = fuel ? fuelRadius : blastRadius;
        auto falloff = [&](float distance) { return sat(1 - distance / radius); };
        auto visible = [&](V d) {
            return d.len() < radius && cover(origin, d.unit(), d.len()).distance >= d.len();
        };
        auto impulse = [&](V d, float strength) {
            V axis = flat(d).unit();
            if (axis.sq() < .5f) axis = flat(incoming).unit();
            return (axis * 23.f + up * 14.f) * strength;
        };
        // Query cover before cutting the breach, so the rear face still shields this explosion.
        if (!hostile) {
            for (int i = 0; i < int(guards.size()); ++i) {
                auto& g = guards[i];
                if (g.hp <= 0) continue;
                V d = g.feet + up * 1.4f - origin;
                bool struck = i == direct.soldier;
                if (!struck && !visible(d)) continue;
                float f = struck ? 1.f : falloff(d.len());
                wound(w, g, guns[Bazooka].damage * f, impulse(struck ? incoming : d, f), civilShooter(w));
            }
            for(auto& [id,g]:townsfolk){
                if(g.hp<=0)continue;
                V d=g.feet+up*1.4f-origin;
                bool directHit=direct.npc==&g;
                if(!directHit&&!visible(d))continue;
                float f=directHit?1.f:falloff(d.len());
                woundCitizen(w,g,guns[Bazooka].damage*f,impulse(directHit?incoming:d,f),civilShooter(w));
            }
            for(int i=0;i<int(wildlife.size());++i){
                auto& f=wildlife[i];V d=f.p-origin;
                if(!f.hp||(i!=direct.animal&&!visible(d)))continue;
                float power=i==direct.animal?1.f:falloff(d.len());
                woundAnimal(w,f,guns[Bazooka].damage*power,impulse(i==direct.animal?incoming:d,power));
            }
            for (int i = 0; i < int(carriers.size()); ++i) {
                V d = carriers[i].center() - origin;
                if (i == direct.carrier || visible(d))
                    damageCarrier(w, i, i == direct.carrier ? 380.f : 180.f * falloff(d.len()), incoming);
            }
        }
        V playerDelta = w.player.feet + up * (w.player.height * .48f) - origin;
        if(fight){
            auto* shooter=bulletOwner();
            for(int i=0;i<int(fight->actors.size());++i){
                auto* person=fight->actors[i];
                V delta=vitalCenter(*person)-origin;
                bool struck=direct.peer==i;
                if(!struck&&!visible(delta))continue;
                float f=struck?1.f:falloff(delta.len());
                float raw=fuel?55.f:hostile?38.f:guns[Bazooka].damage;
                float damage=(!fuel&&shooter==person)?0.f:std::max(2.f,raw*f);
                fight->add(shooter,person,fuel?Harm::Fuel:Harm::Blast,damage,
                           impulse(struck?incoming:delta,.85f*f),struck?-incoming:-delta);
            }
        }else if (driver < 0 && visible(playerDelta)) {
            V push = impulse(playerDelta, falloff(playerDelta.len()) * .85f);
            knock += flat(push);
            w.player.velocity.y = std::max(w.player.velocity.y, push.y);
            w.player.grounded = false;
            standingBlock = standingSeat = -1;
            flash = std::max(flash, 7);
            if (hostile || fuel)
                hurtPlayer(w, std::max(2.f, (fuel ? 55.f : 38.f) * falloff(playerDelta.len())),
                           fuel ? Harm::Fuel : Harm::Blast, direct.player ? -incoming : -playerDelta);
        }
        for (auto& d : fallen) {
            V away = d.p[HipL] - origin;
            // The fatal hit already supplied the launch velocity.
            if (d.life == fallFrames || !visible(away)) continue;
            for (auto& v : d.v)
                v += impulse(away, falloff(away.len()));
        }
        if(terrainEnabled()){
            auto ground=Voyage::gridAt(origin);
            for(int x=-2;x<=2;++x)for(int z=-2;z<=2;++z)for(int y=-2;y<=2;++y){
                Voyage::Cell c{ground.x+x,ground.y+y,ground.z+z};
                float dist=(c.center()-origin).len();
                if(dist<4.5f)mineCell(w,c,dist<2.8f?1.2f:.42f,(c.center()-origin)*2);
            }
        }
        vector<std::pair<int, float>> exposed;
        for (int i = 0; i < size(); ++i) {
            if (!live(i) || carrying(i) || i == direct.part) continue;
            auto& b = parts[i];
            V d = b.visualPoint(b.center()) - origin;
            if (d.len() > radius + 5) continue;
            auto h = cover(origin, d.unit(), d.len());
            if (h.part == i && h.distance < radius) exposed.emplace_back(i, falloff(h.distance));
        }
        // Mark tanks before damaging mounts. A rocket must not erase the
        // connecting stud before the delayed detonation can break up the vehicle.
        vector<unsigned char> reserved(size());
        for (int j : wreck)
            reserved[j] = true;
        auto prime = [&](int i, int delay) {
            if (!ignite(i, delay) || reserved[i]) return;
            reserved[i] = true;
            for (int j : vehicleAtTank(i))
                reserved[j] = true;
        };
        if (direct.part >= 0) prime(direct.part, 3);
        for (auto [i, f] : exposed)
            prime(i, 5 + int((1 - f) * 8));
        for (auto [i, f] : exposed) {
            if (reserved[i]) continue;
            auto& b = parts[i];
            V push = impulse(b.center() - origin, f);
            b.v += push / std::max(1.f, sqrtf(b.spec().mass * .42f));
            wearPart(w, i, 1.35f * f * f, push * .3f);
        }
        if (direct.part >= 0 && !reserved[direct.part]) wearPart(w, direct.part, 2.f, impulse(incoming, 1));
        for (int i = 0; i < int(fort.size()); ++i) {
            auto& m = fort[i];
            if (m.hp <= 0) continue;
            V d = m.center - origin;
            float f = falloff((d - clamp(d, -m.half, m.half)).len());
            if (i == direct.wall)
                wearWall(w, i, 8.f, impulse(incoming, 1));
            else if (f > 0)
                wearWall(w, i, 1.4f * f * f, impulse(d, f));
        }
    }
    void tickRounds(World& w) {
        tickRemains();
        std::erase_if(sparks, [](Burst& s) { return --s.life <= 0; });
        tickFuel(w);
        Groups frame(0);
        std::erase_if(rounds, [&](Round& r) {
            if (raidDefeatPending) return true;
            resolving=&r;
            // Integrate gravitational drop with the midpoint velocity; sweep the
            // entire segment so even a fast rifle round collides with thin blocks.
            V dv = -up * (guns[r.kind].gravity * dt);
            V segment = (r.v + dv * .5f) * dt;
            r.v += dv;
            V dir = segment.unit();
            float travel = segment.len();
            bool mounted = live(r.mount) && parts[r.mount].type == MachineGun;
            if (mounted && frame.root.empty()) frame = groups();
            auto h = traceRound(w, r.p, dir, travel, r.enemy, mounted ? &frame : nullptr, r.mount);
            r.p += dir * h.distance;
            if (h.distance >= travel) return --r.life <= 0;
            const auto& spec = guns[r.kind];
            if (!r.enemy && (h.terrain || h.wall >= 0 || (live(h.part) && !carrying(h.part) && h.part != driver)))
                markStrike(BlockHit);
            if (r.kind == Bazooka) {
                explosion(w, r.p, dir, h, r.enemy);
            } else if (flammable(h.part)) {
                detonateFuel(w, h.part);
            } else {
                float force = r.enemy             ? 3.2f
                              : r.kind == Sniper  ? 11.f
                              : r.kind == Pistol  ? 5.8f
                              : r.kind == Shotgun ? 1.95f
                                                  : 4.35f;
                V push = flat(dir).unit() * force;
                if(h.peer>=0&&fight){
                    float amount=r.enemy?(r.kind==Sniper?31.f:r.kind==Shotgun?15.f:8.f):spec.damage;
                    Harm cause=r.kind==Sniper?Harm::Sniper:r.kind==Shotgun?Harm::Pellets:Harm::Gunshot;
                    fight->add(bulletOwner(),fight->actors[h.peer],cause,amount,push,-dir);
                }
                if (h.player && !stun) {
                    if (driver < 0) knock += push;
                    hurtPlayer(w, r.kind == Sniper ? 31.f : r.kind == Shotgun ? 15.f : 8.f,
                               r.kind == Sniper ? Harm::Sniper : r.kind == Shotgun ? Harm::Pellets : Harm::Gunshot,
                               -dir);
                }
                if(h.animal>=0)woundAnimal(w,wildlife[h.animal],spec.damage,push);
                if(h.npc)woundCitizen(w,townsfolk.at(h.npc->id),spec.damage,push,civilShooter(w));
                if (h.soldier >= 0) wound(w, guards[h.soldier], spec.damage, push, civilShooter(w));
                if (h.carrier >= 0) damageCarrier(w, h.carrier, spec.damage, dir);
                float wear = r.enemy ? .009f : spec.wear;
                if(h.terrain)mineCell(w,Voyage::gridAt(r.p+dir*.025f),wear*2,push);
                if (h.wall >= 0) wearWall(w, h.wall, wear, push);
                if (h.part >= 0) {
                    auto& b = parts[h.part];
                    if (!carrying(h.part)) b.v += dir * (force * .24f / b.spec().mass);
                    wearPart(w, h.part, wear, push);
                }
            }
            // First-person hits already flash on the HUD. Keep sparks away from the eye.
            if (!h.player)
                sparks.push_back(
                    {r.p, r.kind == Bazooka ? 26 : 16, r.kind == Bazooka, -dir, h.soldier >= 0 || h.player || h.peer>=0 || h.npc || h.animal>=0});
            return true;
        });
        resolving=nullptr;
    }
    bool insideFort(const Character& h) const {
        if (!nearFort(h.feet)) return false;
        for (auto& m : fort)
            if (m.hp > 0 && h.feet.y + h.height > m.center.y - m.half.y && h.feet.y < m.center.y + m.half.y &&
                fabsf(m.center.x - h.feet.x) < m.half.x + h.radius &&
                fabsf(m.center.z - h.feet.z) < m.half.z + h.radius)
                return true;
        return false;
    }
#include "block_raid.inl"
#include "block_minimap.inl"
    void combatState(World& w) const {
        auto& s = w.state;
        int alive = 0, alert = 0;
        for (auto& g : guards)
            if (g.hp > 0) {
                ++alive;
                alert += g.alert > 0;
            }
        s["raidWave"] = raidWave;
        s["raidKills"] = raidKills;
        s["raidBestWave"] = raidBest.wave;
        s["raidBestKills"] = raidBest.kills;
        s["raidLastWave"] = raidLast.wave;
        s["raidLastKills"] = raidLast.kills;
        s["raidRecord"] = raidRecord;
        s["raidReport"] = raidReport;
        s["raidReserve"] = raidReserve;
        s["raidNext"] = (nextWave + 59) / 60;
        s["canRaid"] = canUseRaid(w);
        s["raidNearby"] = !voyage.active && !fort.empty() && flat(w.player.feet - controllerPos).sq() < 100;
        s["raidConsoleX"] = controllerPos.x;
        s["raidConsoleZ"] = controllerPos.z;
        s["raidVehicles"] =
            int(std::count_if(carriers.begin(), carriers.end(), [](const Carrier& c) { return c.hp > 0; }));
        s["castle"] = !fort.empty();
        s["soldiers"] = alive;
        s["alert"] = alert;
        s["atCastle"] = !fort.empty() && (w.player.feet - castle).sq() < 93 * 93;
        s["gun"] = gun;
        s["gunName"] = guns[gun].label;
        s["ammo"] = ammo[gun];
        s["magazine"] = guns[gun].capacity;
        s["reload"] = loading;
        s["reloadProgress"]=reloadProgress();
        int tenths=(loading+5)/6;
        s["reloadClock"]=loading?std::to_string(tenths/10)+"."+std::to_string(tenths%10)+"초":"";
        s["recoil"]=armed()?recoil():0.f;
        s["zoom"] = zoom;
        s["crouching"] = crouch > .1f;
        s["sliding"] = slideFrames > 0;
        s["sprinting"] = sprintBlend > .5f;
        s["playerHeight"] = w.player.height;
        s["sight"] = sightName();
        s["aimSensitivity"] = aimSensitivity();
        s["ragdolls"] = fallen.size();
        s["fragments"] = debris.size();
        s["shots"] = shotsFired;
        s["projectiles"] = rounds.size();
        s["hitMark"] = hitMark;
        s["hitType"] = !hitMark                ? ""
                       : hitKind == KillHit    ? "kill"
                       : hitKind == SoldierHit ? "soldier"
                                               : "block";
        auto mark = hitShape();
        s["hitInner"] = mark.inner;
        s["hitOuter"] = mark.outer;
        s["hitWidth"] = mark.width;
        s["aimGap"] = crosshairGap(w.player);
        s["spread"] = spreadCone(w.player);
        s["bulletGravity"] = guns[gun].gravity;
        s["combatTarget"] = "";
        if (armed() || mountAiming() || (item() == Bat && !wiring && grip < 0 && driver < 0)) {
            auto c = view(w);
            auto h = mountAiming() ? mountTarget(w, c)
                                   : traceRound(w, c.eye, c.forward, armed() ? 165.f : 12.f, false);
            if(h.peer>=0&&fight){
                auto& other=*fight->actors[h.peer]->yard;
                s["combatTarget"]=other.armor.tier?std::to_string(other.armor.tier)+"급 방어구 · 탐험가":"탐험가";
                s["combatHP"]=other.health/100.f;
            }else if(h.animal>=0){
                auto& f=wildlife[h.animal];
                s["combatTarget"]=f.info().name;
                s["combatHP"]=f.hp/f.info().health;
            }else if(h.npc){
                const auto& g=*h.npc;
                s["combatTarget"]=citizenName(g)+(g.armor.tier?" · "+std::to_string(g.armor.tier)+"급 방어구":"");
                s["combatHP"]=g.hp/g.maxHp;
            }else if (h.soldier >= 0) {
                auto& g = guards[h.soldier];
                s["combatTarget"] = roleLabel(g);
                s["combatHP"] = g.hp / g.maxHp;
            } else if (h.carrier >= 0) {
                const auto& car = carriers[h.carrier];
                s["combatTarget"] = car.airborne ? "병정 헬기" : "병정 돌격차";
                s["combatHP"] = car.hp / (car.airborne ? 220.f : 150.f);
            } else if (h.wall >= 0) {
                auto& m = fort[h.wall];
                s["combatTarget"] = m.kind == RaidSwitch ? "레이드 컨트롤러"
                                    : m.kind == Crate    ? "엄폐물"
                                                         : "성채 블록";
                s["combatHP"] = m.hp;
            } else if (h.part >= 0) {
                s["combatTarget"] = parts[h.part].spec().label;
                s["combatHP"] = parts[h.part].hp;
            }
        }
    }
    J combatSave() const {
        J squad = J::list(), walls = J::list(), flying = J::list(), magazines = J::list();
        J rides = J::list();
        for (const auto& c : carriers)
            rides.push(J{{"at", c.at.json()},
                         {"v", c.velocity.json()},
                         {"yaw", c.yaw},
                         {"hp", c.hp},
                         {"air", c.airborne},
                         {"dropped", c.dropped},
                         {"age", c.age},
                         {"empty", c.empty},
                         {"ram", c.ram}});
        for (int n : ammo)
            magazines.push(n);
        J masonry=A{};
        for (auto& m : fort){
            walls.push(m.hp);
            masonry.push(A{m.center.y,m.fall});
        }
        for (auto& g : guards) {
            J guard{{"at", g.feet.json()},
                         {"home", g.home.json()},
                         {"end", g.end.json()},
                         {"role", g.role},
                         {"maxHp", g.maxHp},{"armor",g.armor.save()},
                         {"transport", g.transport},
                         {"seat", g.seat},
                         {"burst", g.burst},
                         {"muzzle", g.muzzle},
                         {"breach", g.breach},
                         {"hp", g.hp},
                         {"rifle", g.rifle},
                         {"yaw", g.yaw},
                         {"phase", g.phase},
                         {"returning", g.returning},
                         {"last", g.lastSeen.json()},
                         {"cooldown", g.cooldown},
                         {"alert", g.alert},{"shout",g.shout},
                         {"hurt", g.hurt},
                         {"push", g.push.json()},
                         {"impactWait", g.impactWait},
                         {"lastBody", g.lastBody},
                         {"windup", g.windup}};
            if(!g.foe.empty())guard["target"]=g.foe;
            squad.push(std::move(guard));
        }
        for (auto& r : rounds)
            flying.push(J{
                {"at", r.p.json()}, {"v", r.v.json()}, {"kind", r.kind}, {"life", r.life}, {"enemy", r.enemy}, {"mount", name(r.mount)}, {"owner",r.owner}});
        return J{{"gun", gun},
                 {"magazines", magazines},
                 {"cooldown", cooldown},
                 {"cooldownGun",cooldown?cooldownGun:-1},
                 {"loading", loading},
                 {"shots", shotsFired},
                 {"mountShots", mountShots},
                 {"mountDelay", mountDelay},
                 {"hitMark", hitMark},
                 {"hitKind", hitMark ? int(hitKind) : 0},
                 {"zoom", zoom},
                 {"waitRelease", waitRelease},
                 {"raidWave", raidWave},
                 {"raidKills", raidKills},
                 {"raidBest", raidBest.save()},
                 {"raidReserve", raidReserve},
                 {"nextWave", nextWave},
                 {"carriers", rides},
                 {"guards", squad},
                 {"remains", remainsSave()},
                 {"walls", walls},{"masonry",masonry},
                 {"rounds", flying}};
    }
    void restoreCombat(const J& s) {
        if (!s.object()) return;
        gun = std::clamp(s.integer("gun"), 0, int(WeaponCount) - 1);
        for (int i = 0; i < WeaponCount; ++i)
            ammo[i] = std::clamp(int(s.at("magazines")[i].f(float(guns[i].capacity))), 0, guns[i].capacity);
        cooldown = std::clamp(s.integer("cooldown"), 0, 160);
        cooldownGun=std::clamp(s.integer("cooldownGun",-1),-1,int(WeaponCount)-1);
        loading = std::clamp(s.integer("loading"), 0, guns[gun].reload);
        mountShots = std::clamp(s.integer("mountShots"), 0, 100000000);
        mountDelay = std::clamp(s.integer("mountDelay"), 0, mountInterval);
        shotsFired = std::clamp(s.integer("shots"), 0, 100000000);
        hitKind = HitKind(std::clamp(s.integer("hitKind"), 0, int(KillHit)));
        hitMark = std::clamp(s.integer("hitMark"), 0, markTicks(hitKind));
        zoom = sat(s.num("zoom"));
        waitRelease = s.yes("waitRelease");
        if (!fort.empty()) {
            raidWave = std::clamp(s.integer("raidWave"), 0, 1000000);
            raidKills = raidWave ? std::clamp(s.integer("raidKills"), 0, 1000000000) : 0;
            raidBest = RaidScore::read(s.at("raidBest"));
            nextWave = raidWave ? std::clamp(s.integer("nextWave"), 0, intermission) : 0;
            raidReserve =
                nextWave ? 0 : std::clamp(s.integer("raidReserve"), 0, std::max(0, waveSize() - maxRaid));
            if (raidWave && s.at("guards").size())
                guards.resize(std::min(size_t(maxRaid), size_t(s.at("guards").size())));
            for (const auto& c : s.at("carriers").items()) {
                if (!raidWave || carriers.size() >= 5) break;
                carriers.push_back({vec(c.at("at")), vec(c.at("v")), c.num("yaw"),
                                    std::clamp(c.num("hp"), 0.f, 220.f), c.yes("air"), c.yes("dropped"),
                                    c.integer("age"), c.integer("empty"), c.integer("ram")});
            }
        }
        restoreRemains(s.at("remains"));
        for (size_t i = 0; i < fort.size(); ++i){
            auto& m=fort[i];
            m.hp=m.kind==RaidSwitch?1.f:sat(s.at("walls")[i].f(1));
            if(!voyage.active&&m.kind!=RaidSwitch&&i<s.at("masonry").size()){
                const auto& pos=s.at("masonry")[i];
                m.center.y=std::clamp(pos[0].f(m.center.y),-72.f,m.center.y);
                m.fall=std::clamp(pos[1].f(),0.f,70.f);
            }
        }
        for (size_t i = 0; i < guards.size(); ++i) {
            auto& g = guards[i];
            auto& a = s.at("guards")[i];
            g.home = vec(a.at("home"), g.home);
            g.end = vec(a.at("end"), g.end);
            g.role = std::clamp(a.integer("role", g.role), 0, int(RoleCount) - 1);
            g.rifle = g.role != Sword && g.role != Runner;
            g.transport = std::clamp(a.integer("transport", -1), -1, int(carriers.size()) - 1);
            g.seat = std::clamp(a.integer("seat"), 0, 3);
            g.muzzle = std::clamp(a.integer("muzzle"), 0, 4);
            g.burst = std::clamp(a.integer("burst"), 0, 4);
            g.breach = std::clamp(a.integer("breach"), 0, 25);
            g.armor.load(a.at("armor"),guardArmorTier());
            g.maxHp = std::clamp(a.num("maxHp", 100), 100.f, 195.f);
            g.feet = vec(a.at("at"), g.home);
            g.push = vec(a.at("push"));
            g.impactWait = std::clamp(a.integer("impactWait"), 0, 12);
            g.lastBody = a.integer("lastBody");
            g.lastSeen = vec(a.at("last"), g.home);
            g.hp = std::clamp(a.num("hp", 100), 0.f, g.maxHp);
            g.yaw = a.num("yaw");
            g.phase = a.num("phase");
            g.returning = a.yes("returning");
            g.cooldown = std::clamp(a.integer("cooldown"), 0, 200);
            g.alert = std::clamp(a.integer("alert"), 0, 150);
            g.foe=g.alert&&g.hp>0?a.str("target"):"";
            g.shout=std::clamp(a.integer("shout"),0,156);
            g.hurt = std::clamp(a.integer("hurt"), 0, 9);
            g.windup = std::clamp(a.integer("windup"), 0, 13);
        }
        for (auto& a : s.at("rounds").items()) {
            if (rounds.size() >= 1024) break;
            rounds.push_back({vec(a.at("at")), vec(a.at("v")),
                              std::clamp(a.integer("kind"), 0, int(WeaponCount) - 1),
                              std::clamp(a.integer("life"), 1, 255), a.yes("enemy"), index(a.str("mount")),a.str("owner")});
        }
    }
