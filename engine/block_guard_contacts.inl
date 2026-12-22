    // The flight model and renderer use the same height for the rotor hub.
    float rotorMast(int i, Groups& group) const {
        const auto& base = parts[i];
        float mast = 0;
        for (int k = 0; k < size(); ++k) {
            const auto& seat = parts[k];
            if (!live(k) || seat.type != Control || !group.same(i, k)) continue;
            if (flat(seat.p - base.p).sq() < 6.4f * 6.4f && seat.p.y <= base.p.y)
                mast = std::max(mast, seat.p.y + seat.spec().h + 2.82f - base.p.y);
        }
        return mast;
    }
    // Resolve the deepest point on the standing capsule at each motion substep.
    // Recoil is returned in velocity units to the moving rigid body.
    V guardContact(World& w, const Solid& shape, V velocity, V angular, float mass, int sourceId,
                   bool sphere = false, World* pilot=nullptr) {
        V recoil;
        float bound = shape.half.len() + 1.55f;
        auto contact=[&](Guard& g,Citizen* citizen){
            if(citizen&&citizen->job==Pirate&&sourceId>0&&citizen->deckRoot==sourceId)return;
            if ((citizen&&citizen->atWheel) || g.hp <= 0 || g.transport >= 0 || (g.feet + up * 1.42f - shape.center).sq() > bound * bound)
                return;
            V n, at;
            float penetration = 0;
            constexpr float radius = .645f;
            for (float y : {radius, 1.42f, 2.84f - radius}) {
                V p = g.feet + up * y, test = p;
                V normal;
                if (sphere) {
                    V d = p - shape.center;
                    float overlap = shape.half.x + radius - d.len();
                    if (overlap <= 0) continue;
                    normal = d.sq() > .00001f ? d.unit() : up;
                    test += normal * overlap;
                } else
                    normal = sphereBox(test, radius, shape);
                float depth = dot(test - p, normal);
                if (depth > penetration) {
                    penetration = depth;
                    n = normal;
                    at = test - normal * radius;
                }
            }
            if (penetration <= .00001f) return;
            V surface = velocity + cross(angular, at - shape.center);
            float approach = dot(surface - g.push, n);
            // Even slow vehicles push guards out of the way. Do not push them below the road.
            if(!citizen||!traffic(*citizen)){
                g.feet += n * penetration;
                g.feet.y = std::max(g.feet.y, road(g.feet));
            }
            if (approach <= .55f || dot(surface, n) <= .5f || (g.impactWait && g.lastBody == sourceId))
                return;
            float transfer = mass / (mass + 3.f);
            float strength = std::min(28.f, approach * (.32f + .81f * transfer));
            float damage = (approach - .5f) * (1.45f + 1.26f * sqrtf(std::min(64.f, mass)));
            V push = n * strength + up * (std::min(9.f, strength * .43f) * (1 - fabsf(n.y)));
            if (n.y < -.5f && g.feet.y <= road(g.feet) + .03f) {
                // A falling weight on a grounded soldier ejects them to the free side.
                V out = flat(g.feet - shape.center).unit();
                if (out.sq() < .1f) out = right;
                push = out * strength * .57f + up * strength * .3f;
            }
            g.windup = 0;
            g.lastBody = sourceId;
            g.impactWait = 12;
            auto* driverAtImpact=fight?pilot:&w;
            if(citizen)woundCitizen(w,*citizen,damage,push,driverAtImpact);
            else wound(w,g,damage,push,driverAtImpact);
            sparks.push_back({at, 16, false, n, true});
            if (g.hp > 0) battleSound(w,at,"hammer",-12);
            recoil +=
                n * (std::min(std::max(0.f, dot(velocity - recoil, n)), approach) * (1 - transfer) * .86f);
        };
        wildlifeImpact(w,shape,velocity,angular,mass,sphere);
        for(auto& g:guards)contact(g,nullptr);
        for(auto& [id,g]:townsfolk)contact(g,&g);
        return recoil;
    }
    void contactGuards(World& w, Rigid& r, int i, int bodyId, Groups& group, int step, int sub,
                       const Neighbours& joined) {
        auto& b = parts[i];
        bool rotor = b.type == Propeller, tail = b.type == Skids, boat = poweredHull(b.type);
        if (r.v.sq() < .00001f && fabsf(r.yawRate) < .001f && fabsf(b.spinRate) < .001f) return;
        // Skip scenery and parked assemblies without building any contact geometry.
        float range = (tail || rotor) ? 10.f : 7.f;
        if (std::none_of(guards.begin(), guards.end(),
                         [&](const Guard& g) { return g.hp > 0 && (g.feet - b.p).sq() < range * range; })&&
            std::none_of(townsfolk.begin(),townsfolk.end(),[&](const auto& entry){
                const auto& g=entry.second;return g.hp>0&&(g.feet-b.p).sq()<range*range;
            })&&std::none_of(wildlife.begin(),wildlife.end(),[&](const Animal& f){
                return f.hp>0&&(f.p-b.p).sq()<range*range;
            }))
            return;
        Q q = b.tilt() * b.q();
        V base = b.visualPoint(b.p), omega = up * r.yawRate;
        auto strike = [&](V local, V half, Q rotation = Q{}) {
            V center = base + q * local;
            V v = r.v + cross(omega, center - r.pivot);
            V recoil = guardContact(w, {center, half, q * rotation}, v, omega, r.mass, bodyId,false,r.pilot);
            if (b.type == Fuel && r.ids.size() == 1 && recoil.sq() > 0 && v.sq() >= 9.f) ignite(i, 1);
            r.v -= recoil;
        };
        b.solids([&](V offset,V half){ strike(up*(b.spec().h*.5f)+offset, half); });
        if (b.type == Wheels) {
            for (int k = 0; k < (joined.right ? 2 : 4); ++k)
                strike(
                    {k < 2 ? (joined.left ? -2.f : -1.97f) : 1.97f, .79f + b.travel[k], k % 2 ? 1.89f : -1.89f},
                    {.405f, .77f, .77f});
        }
        if (joined.tail || (!rotor && !tail && !boat)) return;
        V hub, axis, arm, half;
        float spin = b.spin, rate = b.spinRate;
        if (rotor) {
            hub = {0, rotorMast(i, group) + .47f, 0};
            axis = up;
            arm = {2.67f, 0, .03f};
            half = {2.46f, .09f, .27f};
        } else if (tail) {
            strike({0, 1.06f, 4.46f}, {.22f, .23f, 2.06f}, Q::axis(right, -13 * rad));
            strike({0, 2.03f, 6.2f}, {.11f, .945f, .48f}, Q::axis(right, 20 * rad));
            hub = {.45f, 2.14f, 6.21f};
            axis = -right;
            arm = up * .52f;
            half = {.04f, .5f, .095f};
        } else if(b.type==Submarine){
            hub={0,.95f,4.18f};
            axis=-front;
            arm=up*.39f;
            half={.1f,.29f,.048f};
        } else {
            strike({0, 1.27f, 3.27f}, {.54f, .55f, .39f});
            hub = {0, .33f, 3.5f};
            axis = -front;
            arm = up * .23f;
            half = {.09f, .225f, .04f};
        }
        // A fast rotor tip can travel farther than the airframe in a tick. Sweep its
        // real three arms separately, avoiding a solid invisible disk between blades.
        float radius = arm.len() + half.len();
        int samples = std::max(1, int(ceilf(fabsf(rate) * radius * dt / (.38f * sub))));
        V center = base + q * hub;
        V spinVelocity = q * axis * rate;
        for (int sample = 1; sample <= samples; ++sample) {
            float remaining = dt * (1 - (step + float(sample) / samples) / sub);
            for (int j = 0; j < 3; ++j) {
                Q rot = q * Q::axis(axis, spin - rate * remaining + j * tau / 3);
                V offset = rot * arm;
                V v = r.v + cross(omega, center + offset - r.pivot) + cross(spinVelocity, offset);
                // The spinning shaft absorbs the blade reaction; it cannot add forward thrust.
                guardContact(w, {center + offset, half, rot}, v, omega + spinVelocity, r.mass, bodyId,false,r.pilot);
            }
        }
    }
