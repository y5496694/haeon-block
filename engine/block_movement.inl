    // Movement, aim origins and player collision share one stance.
    float fullHeight = 2.74f, crouch = 0, skid = 0, sprintBlend = 0;
    int slideFrames = 0, slideDelay = 0;
    static constexpr int slideDuration = 41;
    V slideDir;
    // At 60 Hz, accept taps up to 8 frames before contact and 6 after a ledge.
    static constexpr int jumpWindow = 8, edgeWindow = 6;
    int jumpQueue = 0, edgeGrace = 0;
    bool jumpDown = false;
    float airPose = 0, impactBend = 0, impactRate = 0, leadFoot = 1;
    void resetStride() {
        jumpQueue = edgeGrace = 0;
        jumpDown = false;
        airPose = impactBend = impactRate = 0;
    }
    bool takeOff(World& w, const Input& in) {
        auto& h = w.player;
        bool tap = in.jump && !jumpDown;
        jumpDown = in.jump;
        if (swimming || shoreLaunch || releaseJump || stun || live(pushing)) {
            jumpQueue = edgeGrace = 0;
            return false;
        }
        if (h.grounded) edgeGrace = edgeWindow;
        if (tap) jumpQueue = jumpWindow;
        if (jumpQueue && edgeGrace && (h.grounded || h.velocity.y <= 0)) {
            jumpQueue = edgeGrace = 0;
            // The capsule solver consumes this contact immediately.
            h.grounded = true;
            slideFrames = 0;
            return true;
        }
        if (!h.grounded && edgeGrace) --edgeGrace;
        if (jumpQueue) --jumpQueue;
        return false;
    }
    struct Dust {
        V at, velocity;
        float size;
        int life;
        bool streak;
        int material = 0;
        bool spray = false;
    };
    vector<Dust> dust;
    struct Ripple {
        V at;
        float radius;
        int life;
    };
    vector<Ripple> ripples;
    void ageTrail() {
        std::erase_if(ripples, [](Ripple& r) { return --r.life <= 0; });
        std::erase_if(dust, [](Dust& d) {
            d.at += d.velocity * dt;
            d.velocity.y -= (d.spray ? 17.f : 5.8f) * dt;
            return --d.life <= 0;
        });
    }
    int floorMaterial(V at) const {
        return terrainEnabled() && !live(standingBlock) ?
            voyage.block(Voyage::gridAt(at - up * .12f)) : 0;
    }
    void scatterFeet(World& w, V at, float power, bool spray) {
        Rng rng{uint32_t(w.frame) * 5623u + 431};
        int count = int(6 + power * (spray ? 15 : 10));
        int mat = spray ? 0 : floorMaterial(at);
        for (int i = 0; i < count; ++i) {
            float theta = tau * (i + rng.range(-.3f, .3f)) / count;
            V out{cosf(theta), 0, sinf(theta)};
            V p = at + out * rng.range(.15f, .46f) + up * .075f;
            V v = out * rng.range(.75f, 2.8f) * (.64f + power) +
                  up * rng.range(.86f, spray ? 4.5f : 1.84f) * (.52f + power);
            dust.push_back({p, v, rng.range(.068f, .166f), 18, false, mat, spray});
        }
    }
    void wake(V p, float radius) {
        // Test the surface locally so a tunnel below sea level stays dry.
        if (!waterAt(p) || waterAt(p + up * 2.25f)) return;
        float lo = p.y, hi = lo + 2.25f;
        for (int i = 0; i < 7; ++i) {
            float y = (lo + hi) * .5f;
            (waterAt({p.x, y, p.z}) ? lo : hi) = y;
        }
        p.y = hi + .035f;
        if (ripples.size() >= 10) ripples.erase(ripples.begin());
        ripples.push_back({p, radius, 32});
    }
    void strideContact(World& w, V before, bool supported, float fall, bool jumped) {
        auto& h = w.player;
        if (jumped || (supported && !h.grounded)) leadFoot = sinf(walk) < 0 ? -1.f : 1.f;
        float goal = h.grounded || swimming ? 0.f : 1.f;
        airPose += (goal - airPose) * (goal ? .22f : .43f);
        V travel = flat(h.feet - before);
        bool wet = waterAt(h.feet + up * .04f);
        bool entered = wet && !waterAt(before + up * .04f);
        if (entered) {
            wake(h.feet + up * .04f, 1.8f);
            scatterFeet(w, before + (h.feet-before)*.25f, sat(.24f + fall / 21.f), true);
        } else if (wet && travel.sq() > .00015f && w.frame % 8 == 0) {
            V side = cross(travel.unit(), up) * (sinf(w.frame*.105f) < 0 ? -.48f : .48f);
            wake(h.feet + up * (swimming ? 1.08f : .05f) + side, swimming ? 1.26f : .71f);
        }
        if (!supported && h.grounded && !wet && fall > 4.8f) {
            float power = sat((fall - 4.8f) / 15.f);
            impactRate = .12f + power * .31f;
            scatterFeet(w, h.feet, power, false);
        }
        // Damped compression is cosmetic. Keep the collider and aim ray stable.
        impactRate = (impactRate - impactBend * .076f) * .68f;
        impactBend = sat(impactBend + impactRate);
        if (impactBend < .001f && impactRate <= 0) impactBend = impactRate = 0;
    }
    float stanceDrop() const { return .69f * crouch + .36f * skid; }
    float bodyHeight() const { return std::max(fullHeight - stanceDrop(), fullHeight * .57f); }
    void stand(World& w) {
        w.player.height = fullHeight;
        crouch = skid = sprintBlend = 0;
        slideDelay = slideFrames = 0;
        slideDir = {};
        resetStride();
    }
    void stance(World& w, const Input& in) {
        auto& h = w.player;
        if (driver >= 0) {
            stand(w);
            return;
        }
        if (slideDelay) --slideDelay;
        if (slideFrames) --slideFrames;
        bool wet = afloat(h.feet) && h.feet.y < water.y;
        bool free = grip < 0 && !palette && !wet && !live(pushing) && !in.jump;
        if (!free || !h.grounded) slideFrames = 0;
        bool press = std::find(in.buttons.begin(), in.buttons.end(), "C") != in.buttons.end();
        if (free && h.grounded && !slideDelay && press && in.sprint && runBlend > .69f &&
            flat(h.velocity).len() > 6.4f) {
            slideDir = flat(h.velocity).unit();
            slideFrames = slideDuration;
            slideDelay = 60;
        }
        bool duck = slideFrames || (in.push && !live(pushing) && !palette && !wet && grip < 0);
        float old = crouch, oldSkid = skid;
        crouch = sat(crouch + (duck ? .18f : -.125f));
        skid = sat(skid + (slideFrames ? .18f : -.125f));
        // Stay low until the full capsule can stand up under a deck.
        if (bodyHeight() > h.height + .0001f) {
            auto tall = h;
            tall.height = fullHeight;
            bool blocked = insideFort(tall)||(voyage.active&&inTerrain(tall));
            for (int i = 0; i < size() && !blocked; ++i)
                if (live(i) && !carrying(i) && playerInside(parts[i], tall)) blocked = true;
            if (blocked) {
                crouch = old;
                skid = oldSkid;
            }
        }
        h.height = bodyHeight();
    }
    void footsteps(World& w, V travel, bool sprint) {
        bool moving = w.player.grounded && travel.len() > dt * 6.5f;
        bool running = sprint && moving && !slideFrames && crouch < .05f;
        sprintBlend += (float(running) - sprintBlend) * .22f;
        if (!w.player.grounded || (!running && !slideFrames) || travel.sq() < .0001f || live(standingBlock))
            return;
        V dir = travel.unit(), side = cross(dir, up);
        Rng rng{uint32_t(w.frame) * 293u + 3};
        bool skidMark = slideFrames > 0;
        if (!skidMark && w.frame % 3 != 0) return;
        int material = floorMaterial(w.player.feet);
        bool spray = waterAt(w.player.feet + up * .03f);
        for (int k = 0; k < (skidMark ? 3 : 4); ++k) {
            float lateral = skidMark ? (k % 2 ? .34f : -.34f) : sinf(walk) > 0 ? .26f : -.26f;
            V foot = w.player.feet - dir * (skidMark ? .42f : .36f) + side * lateral + up * .12f;
            bool streak = skidMark && k == 2;
            V v = side * rng.range(-1.55f, 1.55f) - dir * rng.range(.85f, 2.5f) + up * rng.range(.84f, 1.8f);
            dust.push_back({foot, v, rng.range(.076f, .182f), streak ? 9 : 18, streak, material, spray});
        }
    }
    void rotorWash(const World& w, const Part& blade) {
        if (blade.rpm < .55f || (w.frame & 1) || dust.size() >= 56) return;
        const V center = blade.p;
        const float base = afloat({center.x,water.y,center.z}) ? water.y : road(center);
        const float force = blade.rpm * blade.rpm * sat((12.f - (center.y - base)) / 6.f);
        if (force < .16f) return;
        Rng random{uint32_t(w.frame) * 1451u + 571};
        for (int n = 0; n < 3; ++n) {
            float angle = (w.frame % 240) * .57f + n * (tau / 3) + random.range(-.14f,.14f);
            V out{cosf(angle), 0, sinf(angle)};
            V p = center + out * random.range(2.1f, 4.7f);
            bool wet = afloat({p.x, water.y, p.z});
            p.y = wet ? water.y : road(p);
            if (center.y < p.y || center.y - p.y > 12.f) continue;
            if (wet && n == 0 && w.frame % 8 == 0) wake(p - up * .16f, 2.f * force);
            V velocity = out * random.range(6.f, 12.f) + up * (wet ? 4.f : 1.9f);
            dust.push_back({p + up * .12f, velocity * force, random.range(.105f,.24f) * force,
                            18, false, wet ? 0 : floorMaterial(p), wet});
        }
    }
    struct TyreMark {
        V a, b;
        int life;
    };
    vector<TyreMark> tracks;
    void tyreMarks() {
        std::erase_if(tracks, [](TyreMark& mark) { return --mark.life <= 0; });
        for (int i = 0; i < size(); ++i) {
            auto& b = parts[i];
            if (!b.alive || b.type != Wheels) continue;
            bool brakingHard = b.pressure > .56f && flat(b.v).sq() > 81;
            bool sliding = driver >= 0 && (b.drift > .27f || brakingHard) && b.contacts >= 2 &&
                           flat(b.v).sq() > 16 && !carrying(i);
            if (sliding) {
                for (int k : {0, 1}) {
                    V p = b.p + b.q() * V{k ? 1.97f : -1.97f, b.travel[2 * k + 1], 1.89f};
                    if (fabsf(p.y - road(p)) > .22f) {
                        b.marking[k] = false;
                        continue;
                    }
                    p.y = road(p) + .037f;
                    auto& previous = b.lastPatch[k];
                    float length = (p - previous).len();
                    if (b.marking[k] && length > .01f && length < 1.6f) tracks.push_back({previous, p, 224});
                    previous = p;
                    b.marking[k] = true;
                }
            } else b.marking[0] = b.marking[1] = false;
        }
        if (tracks.size() > 480) tracks.erase(tracks.begin(), tracks.end() - 480);
    }
    J stanceSave() const {
        return J{{"crouch", crouch},
                 {"skid", skid},
                 {"slide", slideFrames},
                 {"delay", slideDelay},
                 {"direction", slideDir.json()},
                 {"jumpQueue",jumpQueue},{"edgeGrace",edgeGrace},{"jumpDown",jumpDown},
                 {"airPose",airPose},{"lead",leadFoot},{"bend",impactBend},{"rate",impactRate},
                 {"sprint", sprintBlend}};
    }
    void restoreStance(World& w, const J& s) {
        fullHeight = w.player.height;
        jumpQueue = std::clamp(s.integer("jumpQueue"), 0, jumpWindow);
        edgeGrace = std::clamp(s.integer("edgeGrace"), 0, edgeWindow);
        jumpDown = s.yes("jumpDown");
        airPose = sat(s.num("airPose"));
        leadFoot = s.num("lead") < 0 ? -1.f : 1.f;
        impactBend = sat(s.num("bend"));
        impactRate = std::clamp(float(s.num("rate")), -.5f, .5f);
        dust.clear();
        ripples.clear();
        crouch = sat(s.num("crouch"));
        skid = sat(s.num("skid"));
        sprintBlend = sat(s.num("sprint"));
        slideFrames = std::clamp(s.integer("slide"), 0, slideDuration);
        slideDelay = std::clamp(s.integer("delay"), 0, 60);
        slideDir = flat(vec(s.at("direction"))).unit();
        w.player.height = bodyHeight();
    }
