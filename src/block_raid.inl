    // Soldier raid. A zero wave means ordinary independent castle patrols.
    bool canUseRaid(const World& w) const {
        if (voyage.active || fort.empty() || driver >= 0 || grip >= 0 || palette) return false;
        V d = controllerPos - w.player.feet;
        if (fabsf(d.y) > 2.8f || flat(d).sq() > 49) return false;
        if (flat(d).sq() < 3.15f * 3.15f) return true;
        auto c = view(w);
        auto hit = cover(c.eye, c.forward, 15);
        return hit.wall >= 0 && fort[hit.wall].kind == RaidSwitch;
    }
    static const char* roleLabel(const Guard& g) {
        static constexpr const char* names[] = {"블록칼 병정", "블록건 병정", "돌격 칼병정", "3점사 병정",
                                                "샷건 병정",   "5점사 병정",  "바주카 병정", "저격 병정"};
        return names[g.role];
    }
    static int guardGun(const Guard& g) {
        return g.role == Shotgunner     ? Shotgun
               : g.role == Rocketeer    ? Bazooka
               : g.role == Sharpshooter ? Sniper
                                        : Rifle;
    }
    static float rangeOf(const Guard& g) {
        return g.role == Sharpshooter ? 86.f
               : g.role == Rocketeer  ? 45.f
               : g.role == Shotgunner ? 19.f
               : g.rifle              ? 36.f
                                      : 25.f;
    }
    float guardFloor(V p) const { return afloat(p) ? std::max(road(p), water.y - .38f) : road(p); }
    int guardArmorTier()const{return std::clamp(1+std::max(0,raidWave-1)/3,1,4);}
    Guard recruit(int role, V position, int transport = -1, int seat = 0) const {
        Guard g{};
        g.role = role;
        g.armor.tier=guardArmorTier();
        g.rifle = role != Sword && role != Runner;
        g.hp = g.maxHp = 100 + std::min(95, 3 * std::max(0, raidWave - 2));
        g.home = g.feet = g.end = g.lastSeen = position;
        g.transport = transport;
        g.seat = seat;
        g.alert = 120;
        g.cooldown = 26 + int(guards.size() * 7 % 43);
        return g;
    }
    void reinforcements(World& w) {
        guards.clear();
        carriers.clear();
        nextWave = 0;
        int count = std::min(maxRaid, waveSize());
        raidReserve = waveSize() - count;
        auto dispatch = [&](bool air, float lane) {
            int id = int(carriers.size());
            V at{lane, air ? 10.f : 0.f, air ? -176.f : -154.f};
            carriers.push_back({at, {}, 180, air ? 220.f : 150.f, air});
            guards.push_back(recruit(air ? Triple : Runner, at, id, 0));
            guards.push_back(recruit(air ? Sharpshooter : Gunner, at, id, 1));
            guards.push_back(recruit(air ? FiveShot : Runner, at, id, 2));
            guards.push_back(recruit(Shotgunner, at, id, 3));
        };
        if (raidWave >= 4) dispatch(false, 0);
        if (raidWave >= 7) dispatch(true, 18);
        if (raidWave >= 9) dispatch(false, -17);
        if (raidWave >= 12) dispatch(true, -22);
        if (raidWave >= 15) dispatch(false, 17);
        static constexpr int roles[] = {Sword,      Gunner,   Runner,       Triple,
                                        Shotgunner, FiveShot, Sharpshooter, Rocketeer};
        int unlocked = raidWave < 2 ? 2 : raidWave == 2 ? 4 : raidWave < 5 ? 5 : raidWave == 5 ? 7 : 8;
        for (int k = 0; int(guards.size()) < count; ++k) {
            int col = k % 12, row = k / 12;
            float x = (col - 5.5f) * 3.4f;
            V p{x, 0, -168.f + row * 3.f};
            guards.push_back(recruit(roles[(k + raidWave) % unlocked], p));
        }
        note(w, "병정 레이드  ×" + std::to_string(raidWave) + "   성채에서 증원 도착", "hammer");
    }
    // Death can occur inside loops over riders, soldiers or rounds. Replace these
    // containers only at a safe point at the end of the simulation tick.
    void stopRaid() {
        raidWave = raidKills = raidReserve = nextWave = 0;
        carriers.clear();
        std::erase_if(rounds, [](const Round& r) { return r.enemy; });
        patrolSquad();
    }
    void finishDefeat(World& w) {
        raidDefeatPending = false;
        raidLast = {raidWave, raidKills};
        raidReport = reportTicks;
        raidRecord = raidLast.beats(raidBest);
        if (raidRecord) raidBest = raidLast;
        stopRaid();
        rounds.clear();
        hitMark = 0;
        zoom = 0;
        w.player.feet = w.spawn;
        w.player.velocity = knock = inheritedMotion = {};
        standingBlock = standingSeat = -1;
        w.yaw = -32;
        w.pitch = -12;
        w.messageUntil = w.frame;
    }
    void toggleRaid(World& w) {
        if (raidWave) {
            stopRaid();
            note(w, "병정 레이드 종료   ·   성채 순찰 재개", "click");
        } else {
            raidWave = 1;
            raidReport = raidKills = 0;
            raidRecord = false;
            raidLast = {};
            if (std::none_of(guards.begin(), guards.end(), [](const Guard& g) { return g.hp > 0; }))
                patrolSquad();
            for (auto& g : guards)
                if (g.hp > 0) {
                    g.alert = 120;
                    g.lastSeen = w.player.feet;
                }
            note(w, "병정 레이드  ×1   전 병정 추격 시작", "hammer");
        }
    }
    void waveClock(World& w) {
        if (!raidWave) return;
        // Reuse a fallen soldier's slot. Ragdolls have their own lifetime and pose.
        if (raidReserve > 0) {
            if (w.frame % 12) return;
            for (auto& g : guards)
                if (g.hp <= 0) {
                    static constexpr int relief[] = {Runner,    FiveShot, Shotgunner,
                                                     Rocketeer, Triple,   Sharpshooter};
                    int index = waveSize() - raidReserve;
                    float lane = (index * 5 % 12 - 5.5f) * 3.4f;
                    g = recruit(relief[index % 6], {lane, 0, -168.f});
                    --raidReserve;
                    break;
                }
            return;
        }
        if (nextWave) {
            if (!--nextWave) {
                if (raidWave < 1000000) ++raidWave;
                reinforcements(w);
            }
        } else if (std::none_of(guards.begin(), guards.end(), [](const Guard& g) { return g.hp > 0; })) {
            nextWave = intermission;
            note(w, "전원 처치   ·   10초 후 다음 부대 출발", "click");
        }
    }
    // Each obstacle check includes the soldier's width. Low foundations and overhead arches
    // should not catch the same ray as a blocking wall.
    struct Barrier {
        int wall = -1, part = -1;
        bool blocked() const { return wall >= 0 || part >= 0; }
    };
    Barrier barrierAt(V feet, float radius, float height) const {
        if (nearFort(feet)) {
            for (int i = 0; i < int(fort.size()); ++i) {
                auto& m = fort[i];
                if (m.hp <= 0) continue;
                V d = absv(feet + up * (height * .5f) - m.center) - m.half;
                if (d.y < height * .5f - .06f && d.x < radius && d.z < radius) return {i, -1};
            }
        }
        for (int i = 0; i < size(); ++i) {
            auto& b = parts[i];
            if (!b.alive || flat(b.p - feet).sq() > 81 || b.p.y > feet.y + height ||
                b.p.y + b.spec().h <= feet.y + .08f || carrying(i))
                continue;
            V local=b.q().inverse()*(feet+up*(height*.5f)-b.center());
            bool blocked=false;
            b.solids([&](V offset,V half) {
                V delta=absv(local-offset)-half;
                if (delta.x<radius && delta.z<radius && delta.y<height*.5f-.06f) blocked=true;
            });
            if (blocked) return {-1,i};
        }
        return {};
    }
    // A swing has a limited vertical arc as well as a 3D reach. Compare feet
    // for characters and the nearest point on the actual surface for obstacles.
    static bool withinSwing(V offset) { return fabsf(offset.y) <= 1.65f && offset.sq() <= 3.15f * 3.15f; }
    static V guardHand(const Guard& g) { return g.feet + up * 1.53f; }
    bool breachBarrier(World& w, Barrier h, V from, V dir, float damage, bool ram = false) {
        if (!h.blocked() || (h.wall >= 0 && fort[h.wall].kind == RaidSwitch) ||
            (h.part >= 0 && (h.part == driver || reservedSeats.contains(h.part))))
            return false;
        V at;
        if (h.wall >= 0) {
            auto& m = fort[h.wall];
            at = m.center + clamp(from - m.center, -m.half, m.half);
        } else {
            const auto& p = parts[h.part];
            Q rotation = p.tilt() * p.q();
            V center = p.visualPoint(p.center());
            at = center + rotation * clamp(rotation.inverse() * (from - center), -p.half(), p.half());
        }
        if (!ram && !withinSwing(at - from)) return false;
        if (h.wall >= 0)
            wearWall(w, h.wall, damage, dir * 5);
        else
            wearPart(w, h.part, damage * .67f, dir * 5);
        sparks.push_back({at, 16, false, -dir});
        if (fight || (w.player.feet - at).sq() < 45 * 45) battleSound(w, at, "hammer", -13);
        return true;
    }
    bool roomForGuard(V p, const Guard& self) const {
        if (fabsf(p.x) > extent || fabsf(p.z) > extent) return false;
        for (auto& g : guards)
            if (&g != &self && g.transport < 0 && g.hp > 0 && flat(g.feet - p).sq() < 1.55f &&
                flat(g.feet - p).sq() < flat(g.feet - self.feet).sq())
                return false;
        return true;
    }
    void guardStrike(World& victim,const Guard& g,float damage){
        V from=g.feet-victim.player.feet;
        if(fight)fight->add(nullptr,&victim,Harm::Sword,damage,{},from);
        else hurtPlayer(victim,damage,Harm::Sword,from);
    }
    void advanceGuard(World& w, Guard& g, V dir, float stride, World* victim) {
        V side = cross(dir, up);
        float lane = g.home.x < 0 ? -1.f : 1.f;
        for (V move :
             {dir, (dir + side * lane).unit(), (dir - side * lane).unit(), side * lane, -side * lane}) {
            V p = g.feet + move * stride;
            p.y = guardFloor(p);
            auto obstacle = barrierAt(p, .68f, 2.84f);
            if (obstacle.blocked()) {
                if (g.alert && dot(move, dir) > .95f) {
                    if (g.breach) return;
                    if (breachBarrier(w, obstacle, guardHand(g), dir, g.rifle ? .41f : .67f)) {
                        g.breach = g.rifle ? 18 : 25;
                        if (g.rifle) g.muzzle = 4;
                        return;
                    }
                    if (victim && obstacle.part >= 0 && obstacle.part == victim->yard->driver && !g.cooldown &&
                        withinSwing(victim->player.feet - g.feet)) {
                        guardStrike(*victim,g,g.rifle?8:16);
                        g.cooldown = 59;
                    }
                }
                continue;
            }
            if (!roomForGuard(p, g)) continue;
            g.feet = p;
            g.phase = std::remainder(g.phase + stride * 2.5f, tau);
            return;
        }
    }
    void enemyVolley(World& w, Guard& g, V eye, V delta, int buckshot=8) {
        int kind = guardGun(g);
        float speed = kind == Bazooka ? 37.f : kind == Sniper ? 153.f : kind == Shotgun ? 56.f : 39.f;
        float flight = delta.len() / speed;
        V axis = (delta + up * (.5f * guns[kind].gravity * flight * flight)).unit();
        V side = cross(axis, up).unit(), vertical = cross(side, axis);
        V v = axis + side * ((kind == Sniper ? .004f : .017f) * sinf(w.frame * .33f + g.home.x));
        int pellets = kind == Shotgun ? buckshot : 1;
        for (int j = 0; j < pellets; ++j) {
            float a = j * 2.4f;
            V d = v + (side * cosf(a) + vertical * sinf(a)) * (.095f * sqrtf(j / float(std::max(1,pellets-1))));
            rounds.push_back({eye, d.unit() * speed, kind, 140, true});
        }
        int burstSize = g.role == Triple ? 3 : g.role == FiveShot ? 5 : 1;
        if (!g.burst) g.burst = burstSize;
        int delay = kind == Bazooka ? 190 : kind == Sniper ? 152 : kind == Shotgun ? 92 : 76;
        g.cooldown = --g.burst ? 7 : std::max(32, delay - std::min(28, raidWave * 2));
        g.muzzle = 4;
        battleSound(w,eye,kind == Bazooka || kind == Shotgun ? "blast" : "shot", -16);
    }
#include "block_transports.inl"
    // A lookout calls the squad, but guards with their own line of sight
    // can engage different intruders. Never use party order for a tie.
    World* spotIntruder(const Guard& g)const{
        V eye=g.feet+up*(g.transport>=0?1.7f:1.95f);
        World* found=nullptr;
        float best=rangeOf(g)*rangeOf(g);
        for(auto* p:fight->actors){
            if(p->yard->respawnShield)continue;
            V delta=vitalCenter(*p)-eye;
            float d=delta.sq();
            if(d>best||(d==best&&(!found||found->local<=p->local)))continue;
            float distance=sqrtf(d);
            if(cover(eye,delta.unit(),distance).distance<distance)continue;
            found=p;best=d;
        }
        return found;
    }
    World* guardTarget(Guard& g){
        if(g.alert){
            auto* target=fight->owner(g.foe);
            if(g.foe.empty()){
                // Older checkpoints stored the quarry's position only.
                float best=6*6;
                for(auto* p:fight->actors){
                    float d=(p->player.feet-g.lastSeen).sq();
                    if(!p->yard->respawnShield&&d<best){target=p;best=d;}
                }
            }
            if(target&&!target->yard->respawnShield)return target;
            // A disconnected, departed or defeated target cannot pass a
            // partially wound-up attack to another player.
            g.foe.clear();g.alert=g.windup=g.burst=g.shout=0;
            g.returning=true;
        }
        return spotIntruder(g);
    }
    void tickGuards(World& w) {
        waveClock(w);
        moveCarriers(w);
        for (auto& g : guards) {
            if (raidDefeatPending) break;
            if (g.hp <= 0) continue;
            g.armor.tick();
            if (g.cooldown) --g.cooldown;
            if (g.impactWait) --g.impactWait;
            if(g.shout)--g.shout;
            if (g.hurt) --g.hurt;
            if (g.breach) --g.breach;
            if (g.muzzle) --g.muzzle;
            bool mounted = g.transport >= 0;
            float floor = guardFloor(g.feet);
            if (!mounted) {
                if (g.push.sq() > 0 || g.feet.y > floor + .001f) displace(g);
                if (g.feet.y < floor) g.feet.y = floor;
                if (g.feet.y > floor + .03f || g.push.sq() > 3.f) {
                    g.windup = 0;
                    continue;
                }
            }
            V eye = g.feet + up * (mounted ? 1.7f : 1.95f);
            World* victim=fight?guardTarget(g):&w;
            V delta = fight ? (victim ? vitalCenter(*victim)-eye : V{})
                            : w.player.feet + up * (w.player.height * .507f) - eye;
            float distance = delta.len();
            bool nearby = victim && distance < rangeOf(g);
            auto coverHit = nearby ? cover(eye, delta.unit(), distance) : ContactPoint{0};
            bool seen = nearby && coverHit.distance >= distance;
            if(seen&&!g.alert&&!raidWave){
                g.shout=156;
                for(auto& ally:guards){
                    if(ally.hp<=0||ally.alert||(ally.feet-g.feet).sq()>96*96)continue;
                    auto* local=fight && &ally!=&g?spotIntruder(ally):nullptr;
                    auto& intruder=local?*local:*victim;
                    ally.alert=120;ally.lastSeen=intruder.player.feet;
                    if(fight)ally.foe=intruder.local;
                    ally.cooldown=std::max(ally.cooldown,28);
                }
            }
            if (victim && (seen || raidWave || g.alert)) {
                if (!g.alert) g.cooldown = std::max(g.cooldown, 28);
                g.alert = 120;
                g.lastSeen = victim->player.feet;
                if(fight)g.foe=victim->local;
            }
            V goal = g.alert ? g.lastSeen : g.returning ? g.home : g.end;
            V step = flat(goal - g.feet), dir = step.unit();
            if (step.sq() > .001f) g.yaw = atan2f(-dir.x, -dir.z) * deg;
            bool canStrike = !mounted && seen && withinSwing(victim->player.feet - g.feet);
            if (!canStrike) g.windup = 0;
            if (g.windup && !--g.windup)
                guardStrike(*victim,g,g.role == Runner ? 22 : 16);
            if (seen && !g.cooldown && !g.hurt) {
                if (g.rifle)
                    enemyVolley(w, g, eye, delta);
                else if (canStrike) {
                    g.windup = 13;
                    g.cooldown = g.role == Runner ? 43 : 59;
                }
            } else if (!seen)
                g.burst = 0;
            if (mounted) continue;
            if (!g.alert && step.len() < .15f) g.returning = !g.returning;
            float stop = g.role == Shotgunner     ? 9.f
                         : g.role == Sharpshooter ? 58.f
                         : g.role == Rocketeer    ? 27.f
                         : g.rifle                ? 19.f
                                                  : 2.2f;
            if (g.windup || (seen && step.len() < stop)) continue;
            if (step.len() < .08f) {
                // Being directly underneath a target does not put its cover in reach.
                if (g.alert && !seen && !g.breach &&
                    breachBarrier(w, {coverHit.wall, coverHit.part}, guardHand(g), up, .64f))
                    g.breach = 22;
                continue;
            }
            float speed = g.role == Runner ? 12.8f : g.rifle ? 3.f : 7.2f;
            if (raidWave)
                speed = std::max(speed, distance > 42 ? 9.f : 5.1f) * (1 + .018f * std::min(raidWave, 14));
            float stride = (g.alert ? speed : 1.85f) * dt;
            advanceGuard(w, g, dir, std::min(stride, step.len()), victim);
        }
    }
