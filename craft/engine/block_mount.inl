    // The sight belongs to a powered mount. Steering still uses the frame axes.
    static constexpr int mountInterval = 4;
    static constexpr float mountHeight = 1.78f;
    int mountIndex = -1, mountDelay = 0, mountShots = 0;
    bool poweredMount(int id) const {
        return live(driver) && parts[driver].on && live(id) && parts[id].type == MachineGun &&
               parts[id].on && parts[id].poweredBy == driver;
    }
    bool mountAiming() const { return poweredMount(mountIndex); }
    static V mountPivot(const Part& part) {
        return part.visualPoint(part.p + up * mountHeight);
    }
    static Q mountRotation(const World& w) {
        return Q::euler({std::clamp(w.pitch, -87.f, 84.f), w.yaw, 0});
    }
    void leaveMount(World& w) {
        if (mountIndex >= 0 && live(driver)) {
            w.yaw = parts[driver].frameYaw;
            w.pitch = w.state.yes("aircraft") ? -18.f : -13.f;
        }
        mountIndex = -1;
    }
    ContactPoint mountTarget(const World& w, const Camera& c) const {
        auto frame = groups();
        return traceRound(w, c.eye, c.forward, 220.f, false, &frame, mountIndex);
    }
    void tickMount(World& w, const Input& in, bool scope) {
        if (!live(driver) || !scope || !parts[driver].on) {
            leaveMount(w);
            return;
        }
        if (!mountAiming()) {
            for (int i = 0; i < size(); ++i)
                if (poweredMount(i)) {
                    mountIndex = i;
                    break;
                }
            if (!mountAiming()) {
                leaveMount(w);
                return;
            }
        }
        if (mountDelay || (!in.fireHeld && std::find(in.buttons.begin(), in.buttons.end(), "LMB") == in.buttons.end()))
            return;
        Camera c = view(w);
        auto hit = mountTarget(w, c);
        V target = c.eye + c.forward * hit.distance;
        for (int i = 0; i < size(); ++i) {
            if (!poweredMount(i)) continue;
            // Sweep from the breech to include obstacles closer than the muzzle.
            V origin = mountPivot(parts[i]);
            V direction = (target - origin).unit();
            if (dot(direction, c.forward) < .15f) direction = c.forward;
            Rng pattern{0x9e3779b9u * uint32_t(++mountShots)};
            V wobble = (c.vertical * pattern.range(-1, 1) + c.horizontal * pattern.range(-1, 1)) * .003f;
            rounds.push_back({origin, (direction + wobble).unit() * 145.f, Rifle, 108, false, i,w.local});
            respawnShield=0;
            ++shotsFired;
        }
        mountDelay = mountInterval;
        battleSound(w,w.player.feet,"shot",-4);
    }
