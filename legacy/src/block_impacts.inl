    // Short-lived collision bodies never consume build slots or participate in wiring.
    static constexpr float blastRadius = 14.f, fuelRadius = 10.f;
    static constexpr int fuelFlashTicks = 42;
    static constexpr int maxChunks = 320, fallFrames = 264;
    struct Chunk {
        V at, velocity, size, angle, tumble;
        int paint, life;
        int terrain=0;
    };
    enum Joint {
        ShoulderL,
        ShoulderR,
        HipL,
        HipR,
        Head,
        ElbowL,
        ElbowR,
        WristL,
        WristR,
        KneeL,
        KneeR,
        BootL,
        BootR,
        JointCount
    };
    struct Doll {
        std::array<V, JointCount> p{}, v{};
        bool rifle = false;
        int life = fallFrames;
    };
    vector<Doll> fallen;
    vector<Chunk> debris;

    void chipStrike(const World& w,V contact,V normal,int material,int paint){
        // The chips share the fragment collision system and its global cap.
        Rng rng{uint32_t(w.frame)*211u+uint32_t(material)*8491u+17};
        int count=7+int(rng.unit()*4);
        int excess=int(debris.size())+count-maxChunks;
        if(excess>0)debris.erase(debris.begin(),debris.begin()+excess);
        for(int n=0;n<count;++n){
            V drift=rng.cube();
            drift-=normal*dot(drift,normal);
            V at=contact+normal*.094f+drift*.22f;
            V speed=normal*rng.range(.65f,2.4f)+up*rng.range(1.f,3.3f)+drift*5.f;
            float d=rng.range(.048f,.145f);
            V shape=material==Voyage::Wood?V{.48f,1.65f,.55f}:V{1,.63f,.79f};
            debris.push_back({at,speed,shape*d,rng.cube()*110,rng.cube()*1200,paint,28+int(14*rng.unit()),material});
        }
    }
    void scatter(V center, V half, Q q, int paint, V impulse, bool stone = false,int terrain=0) {
        int count = std::clamp(int(8 + half.len() * 5), 10, 55);
        int excess = int(debris.size()) + count - maxChunks;
        if (excess > 0) debris.erase(debris.begin(), debris.begin() + excess);
        Rng rng{uint32_t(breaks + 1) * 1777u + uint32_t(shotsFired) * 13u + 91u};
        float unit = std::clamp(cbrtf(half.x * half.y * half.z * 6 / count), .14f, 1.55f);
        for (int n = 0; n < count; ++n) {
            V d = q * (rng.cube() * half * 1.8f);
            V v =
                d.unit() * rng.range(1.6f, 5.6f) + impulse * rng.range(.28f, .82f) + up * rng.range(3.5f, 8.f);
            V size = V{rng.range(.6f, 1.45f), rng.range(.55f, .94f), rng.range(.6f, 1.3f)} * unit;
            int color = stone ? -1 - n % 3 : paint;
            debris.push_back(
                {center + d, v, size, rng.cube() * 95, rng.cube() * 1000, color, 100 + int(rng.unit() * 64),terrain});
        }
    }
    void breakPieces(Part& b, V impact) {
        spillChest(b.id,b.center());
        if(hasGoods(b))takeGoods(b,true);
        dropItem(b.center(),smallWood(b.type)?int(SmallLog):b.materialKit>=0?b.materialKit:b.type>=CoalOre&&b.type<=UraniumOre?oreDrop(terrainType(b.type)):b.type);
        int t=b.type;
        int material=smallWood(t)||t==Workbench||t==Plank||t==Bed||t==WoodDoor||t==Chest?Voyage::Wood:terrainType(t);
        scatter(b.visualPoint(b.center()),b.half(),b.tilt()*b.q(),b.paint,b.v+impact,false,material);
        b.tumble=0;
    }
    void collapse(const Guard& g) {
        Doll doll;
        doll.rifle = g.rifle;
        Q facing = Q::axis(up, g.yaw * rad);
        float step = sinf(g.phase);
        doll.p[Head] = {0, 2.46f, -.03f};
        for (int k : {0, 1}) {
            float s = k ? 1.f : -1.f;
            doll.p[ShoulderL + k] = {s * .62f, 1.88f, 0};
            doll.p[HipL + k] = {s * .28f, 1.05f, 0};
            doll.p[ElbowL + k] = {s * .77f, 1.46f, -.23f};
            doll.p[WristL + k] = {s * .64f, 1.49f, -.7f};
            doll.p[KneeL + k] = {s * .28f, .63f, s * .15f * step - .1f};
            doll.p[BootL + k] = {s * .28f, .24f, s * .31f * step - .04f};
        }
        // A high strike pitches the chest past the planted feet. Limbs retain their own inertia.
        V kick = g.push;
        V spin = cross(up, flat(kick).unit()) * std::min(6.f, 1.7f + kick.len() * .21f) + up * 1.45f;
        for (int j = 0; j < JointCount; ++j) {
            V local = facing * doll.p[j];
            doll.p[j] = g.feet + local;
            doll.v[j] = kick + cross(spin, local - up * 1.36f) + facing * V{(j % 2 ? .7f : -.7f), .4f, 0};
        }
        fallen.push_back(doll);
    }
    // Use a local set of colliders for a whole articulated body or a single chip.
    struct Solid {
        V center, half;
        Q rotation;
    };
    void nearby(vector<Solid>& solids, V at, float range) const {
        solids.clear();
        for (auto& m : fort) {
            V d = absv(at - m.center) - m.half;
            if (m.hp > 0 && d.x < range && d.y < range && d.z < range) solids.push_back({m.center, m.half, {}});
        }
        for (auto& b : parts) {
            if (!b.alive || (b.p - at).sq() > (range + 6) * (range + 6)) continue;
            solids.push_back({b.visualPoint(b.center()), b.half(), b.tilt() * b.q()});
        }
    }
    static V sphereBox(V& p, float radius, const Solid& box) {
        V d = box.rotation.inverse() * (p - box.center);
        V delta = d - clamp(d, -box.half, box.half);
        float l = delta.len();
        if (l >= radius) return {};
        if (l < .00001f) {
            V depth = box.half - absv(d);
            int k = depth.x < depth.z ? 0 : 2;
            if (depth.y < depth[k]) k = 1;
            delta = {};
            delta[k] = d[k] >= 0 ? 1.f : -1.f;
            l = -depth[k];
        } else
            delta = delta / l;
        V normal = box.rotation * delta;
        p += normal * (radius - l);
        return normal;
    }
    static V contactNormal(V& p, float radius, float ground, const vector<Solid>& solids) {
        V normal;
        if (p.y < ground + radius) {
            p.y = ground + radius;
            normal = up;
        }
        for (auto& box : solids) {
            V n = sphereBox(p, radius, box);
            if (n.sq() > 0) normal = n;
        }
        return normal;
    }
    // Distance constraints keep shoulders and pelvis rigid while elbows and knees can fold.
    static void constrain(Doll& doll) {
        auto& p = doll.p;
        auto bind = [&](int a, int b, float length, bool minimum = false) {
            V d = p[b] - p[a];
            float l = d.len();
            if (l < 1e-5f || (minimum && l >= length)) return;
            float wa = a <= HipR ? .45f : 1.f, wb = b <= HipR ? .45f : 1.f;
            V correction = d * ((l - length) / ((wa + wb) * l));
            p[a] += correction * wa;
            p[b] -= correction * wb;
        };
        bind(ShoulderL, ShoulderR, 1.24f);
        bind(HipL, HipR, .56f);
        bind(ShoulderL, HipR, 1.224f);
        bind(ShoulderR, HipL, 1.224f);
        for (int k : {0, 1}) {
            bind(ShoulderL + k, HipL + k, .897f);
            bind(Head, ShoulderL + k, .85f);
            bind(Head, HipL + k, 1.405f, true);
            bind(ShoulderL + k, ElbowL + k, .5f);
            bind(ElbowL + k, WristL + k, .49f);
            bind(ShoulderL + k, WristL + k, .54f, true);
            bind(HipL + k, KneeL + k, .47f);
            bind(KneeL + k, BootL + k, .45f);
            bind(HipL + k, BootL + k, .57f, true);
            bind(WristL + k, Head, .77f, true);
            bind(ElbowL + k, HipL + k, .54f, true);
        }
        bind(KneeL, KneeR, .46f, true);
        bind(BootL, BootR, .5f, true);
    }
    void tickRemains() {
        if (fallen.empty() && debris.empty()) return;
        vector<Solid> solids;
        std::erase_if(debris, [&](Chunk& a) {
            if (--a.life <= 0) return true;
            float radius = .5f * a.size.y;
            a.velocity.y -= yardGravity * dt;
            nearby(solids, a.at, radius + 1.f);
            int steps = std::clamp(int(ceilf(a.velocity.len() * dt / std::max(radius, .1f))), 1, 6);
            for (int s = 0; s < steps; ++s) {
                a.at += a.velocity * (dt / steps);
                V n = contactNormal(a.at, radius, road(a.at), solids);
                if (n.sq() == 0) continue;
                float vn = dot(n, a.velocity);
                if (vn < 0) {
                    a.velocity = (a.velocity - n * vn) * .73f - n * (vn < -1.1f ? vn * .35f : 0);
                    a.tumble *= .67f;
                }
            }
            a.angle += a.tumble * dt;
            return false;
        });
        std::erase_if(fallen, [&](Doll& d) {
            if (--d.life <= 0) return true;
            nearby(solids, d.p[HipL], 4.3f);
            constexpr float h = dt / 2;
            for (int sub = 0; sub < 2; ++sub) {
                auto before = d.p;
                for (int j = 0; j < JointCount; ++j) {
                    d.v[j].y -= yardGravity * h;
                    d.p[j] += d.v[j] * h;
                }
                std::array<V, JointCount> normals{};
                for (int pass = 0; pass < 6; ++pass) {
                    constrain(d);
                    for (int j = 0; j < JointCount; ++j) {
                        float r = j == Head ? .49f : j <= HipR ? .36f : j >= BootL ? .27f : .217f;
                        V n = contactNormal(d.p[j], r, road(d.p[j]), solids);
                        if (n.sq() > 0) normals[j] = n;
                    }
                }
                for (int j = 0; j < JointCount; ++j) {
                    V v = (d.p[j] - before[j]) / h, n = normals[j];
                    if (n.sq() > 0) v = (v - n * std::min(0.f, dot(n, v))) * .73f;
                    d.v[j] = v.len() > 42 ? v.unit() * 42 : v * .997f;
                }
            }
            return false;
        });
    }
    void displace(Guard& g) {
        if (g.push.sq() < .0001f && g.feet.y <= guardFloor(g.feet) + .001f) {
            g.push = {};
            return;
        }
        vector<Solid> solids;
        nearby(solids, g.feet + up * 1.4f, 3.5f);
        g.push.y -= yardGravity * dt;
        g.feet += g.push * dt;
        for (float y : {.61f, 1.42f, 2.23f}) {
            V center = g.feet + up * y;
            V n = contactNormal(center, .61f, guardFloor(g.feet), solids);
            g.feet = center - up * y;
            if (n.sq() > 0) g.push -= n * std::min(0.f, dot(g.push, n));
        }
        g.feet.x = std::clamp(g.feet.x, -extent, extent);
        g.feet.z = std::clamp(g.feet.z, -extent, extent);
        float drag = g.feet.y < guardFloor(g.feet) + .01f ? .84f : .982f;
        g.push.x *= drag;
        g.push.z *= drag;
    }
    J remainsSave() const {
        J bodies = J::list(), chips = J::list();
        for (auto& d : fallen) {
            J joints = J::list();
            for (int j = 0; j < JointCount; ++j)
                joints.push(A{d.p[j].json(), d.v[j].json()});
            bodies.push(J{{"life", d.life}, {"rifle", d.rifle}, {"joints", joints}});
        }
        for (auto& a : debris)
            chips.push(J{{"at", a.at.json()},
                         {"v", a.velocity.json()},
                         {"size", a.size.json()},
                         {"rotation", a.angle.json()},
                         {"spin", a.tumble.json()},
                         {"paint", a.paint},{"terrain",a.terrain},
                         {"life", a.life}});
        return J{{"bodies", bodies}, {"debris", chips}};
    }
    void restoreRemains(const J& s) {
        for (auto& a : s.at("bodies").items()) {
            if (fallen.size() >= guards.size()) break;
            if (a.at("joints").size() != JointCount) continue;
            Doll d;
            d.life = std::clamp(a.integer("life"), 1, fallFrames);
            d.rifle = a.yes("rifle");
            for (int j = 0; j < JointCount; ++j) {
                d.p[j] = vec(a.at("joints")[j][0]);
                d.v[j] = vec(a.at("joints")[j][1]);
            }
            fallen.push_back(d);
        }
        for (auto& a : s.at("debris").items()) {
            if (debris.size() >= maxChunks) break;
            debris.push_back({vec(a.at("at")), vec(a.at("v")), clamp(vec(a.at("size")), one * .02f, one * 3.f),
                              vec(a.at("rotation")), vec(a.at("spin")), std::clamp(a.integer("paint"), -3, 6),
                              std::clamp(a.integer("life"), 1, 164),std::clamp(a.integer("terrain"),0,int(Voyage::Types)-1)});
        }
    }
