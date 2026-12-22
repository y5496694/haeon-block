    V ridingPosition(const Carrier& c, int seatNo) const {
        return c.at + c.facing() * V{(seatNo % 2 ? 1.f : -1.f) * .89f, c.airborne ? 1.03f : 1.19f,
                                     seatNo < 2 ? -1.22f : .99f};
    }
    void disembark(Guard& g, const Carrier& c, bool emergency = false) {
        V across = c.facing() * right * (g.seat % 2 ? 1.f : -1.f);
        V at = c.at;
        for (int k = 0; k < 12; ++k) {
            V dir = Q::axis(up, ((g.seat < 2 ? .51f : -.51f) + k * 2.4f)) * across;
            at = c.at + dir * (3.9f + .19f * k);
            at.y = guardFloor(at);
            if (!barrierAt(at, .7f, 2.84f).blocked() && roomForGuard(at, g)) break;
        }
        at.y = std::max(at.y, c.at.y + (c.airborne ? .84f : .32f));
        g.transport = -1;
        g.feet = at;
        g.push = across * (emergency ? 4.f : 1.4f) + up * (emergency ? 4.f : 1.f) + flat(c.velocity) * .14f;
        g.alert = 120;
        g.windup = 0;
    }
    void damageCarrier(World& w, int i, float damage, V force) {
        auto& c = carriers[i];
        if (c.hp <= 0) return;
        markStrike(BlockHit);
        c.hp = std::max(0.f, c.hp - damage);
        if (c.hp > 0) return;
        scatter(c.center(), c.half(), c.facing(), c.airborne ? 5 : 0, force * 7);
        combatSound(w, "blast");
        sparks.push_back({c.center(), fuelFlashTicks, true, up, false, true});
        // Capture occupants at impact, before normal unloading or pilot-loss handling.
        for (auto& g : guards) {
            if (g.transport != i) continue;
            g.transport = -1;
            if (g.hp <= 0) continue;
            g.feet = ridingPosition(c, g.seat);
            g.windup = 0;
            g.alert = 120;
            V outward = flat(g.feet - c.at).unit();
            V launch = outward * 12.f + up * (c.airborne ? 7.f : 10.f) + c.velocity * .55f + force * 3.f;
            wound(w, g, 90.f, launch, fight?bulletOwner():&w);
        }
        for (int j = 0; j < size(); ++j) {
            if (!flammable(j)) continue;
            V d = parts[j].visualPoint(parts[j].center()) - c.center();
            if (d.len() < fuelRadius && cover(c.center(), d.unit(), d.len()).part == j) ignite(j, 6);
        }
    }
    void moveCarriers(World& w) {
        for (int i = 0; i < int(carriers.size()); ++i) {
            auto& c = carriers[i];
            if (c.hp <= 0) continue;
            ++c.age;
            if (c.ram) --c.ram;
            bool pilot = false, any = false;
            for (const auto& g : guards)
                if (g.hp > 0 && g.transport == i) {
                    any = true;
                    if (g.seat == 0) pilot = true;
                }
            if (!pilot && c.airborne) {
                damageCarrier(w, i, c.hp, up);
                continue;
            }
            if (!any) {
                c.velocity = {};
                if (++c.empty > 180) {
                    scatter(c.center(), c.half(), c.facing(), 5, up);
                    c.hp = 0;
                }
                continue;
            }
            V delta = flat(w.player.feet - c.at);
            float distance = delta.len();
            V dir = delta.unit();
            if (!pilot) {
                for (auto& g : guards)
                    if (g.hp > 0 && g.transport == i) disembark(g, c, true);
                continue;
            }
            if (distance > .2f) {
                float heading = atan2f(-dir.x, -dir.z) * deg;
                float turn = c.airborne ? 3.1f : 2.55f;
                c.yaw = std::remainder(c.yaw + std::clamp(std::remainder(heading - c.yaw, 360.f), -turn, turn),
                                       360.f);
            }
            V forward = c.facing() * front;
            bool abandon = false, unload = false;
            if (c.airborne) {
                // A gunship approaches high, comes down to drop the passengers, then orbits.
                float hover = std::max(guardFloor(c.at), w.player.feet.y) + 9.6f;
                float altitude = hover;
                if (!c.dropped && distance < 28) {
                    altitude = guardFloor(c.at) + 2.65f;
                    unload = c.at.y <= altitude + .17f;
                }
                V travel = c.dropped
                               ? dir * std::clamp((distance - 22) * 1.4f, -9.f, 19.f) + cross(dir, up) * 5.f
                               : dir * std::clamp(distance - 16, 0.f, 19.f);
                travel.y = std::clamp((altitude - c.at.y) * 3, -6.5f, 8.f);
                c.velocity = mix(c.velocity, travel, .11f);
                V next = c.at + c.velocity * dt;
                auto obstacle = barrierAt(next, 1.68f, 2.2f);
                if (obstacle.blocked()) {
                    c.velocity = up * 7;
                    next = c.at + c.velocity * dt;
                    if (distance < 28 && !c.dropped) unload = true;
                }
                c.at = next;
            } else {
                float target = dot(forward, dir) > .42f ? 23.f : 5.f;
                float speed = std::min(target, flat(c.velocity).len() + 16.f * dt);
                c.velocity = forward * speed;
                V next = c.at + c.velocity * dt;
                next.y = guardFloor(next);
                Barrier obstacle = barrierAt(next + forward * 1.6f, 1.94f, 1.72f);
                if (obstacle.blocked()) {
                    if (!c.ram) {
                        breachBarrier(w, obstacle, c.center(), forward, 1.55f, true);
                        c.ram = 22;
                    }
                    c.velocity = {};
                    if (distance < 12 || (obstacle.wall >= 0 && fort[obstacle.wall].kind == RaidSwitch))
                        abandon = true;
                } else
                    c.at = next;
                if (!c.dropped && distance < 19) unload = true;
                V relative = c.facing().inverse() * (w.player.feet - c.at);
                if (fabsf(relative.x) < 2.5f && fabsf(relative.z) < 3.64f && relative.y < 2.f &&
                    relative.y > -2.5f) {
                    if (!c.ram) {
                        hurtPlayer(w, std::clamp(speed * 1.85f, 12.f, 42.f), Harm::Collision, c.at - w.player.feet);
                        if (driver < 0 && (w.player.feet - c.at).sq() < 30) {
                            knock += forward * std::max(6.f, speed * .8f);
                            w.player.velocity.y = 6.2f;
                            w.player.grounded = false;
                        }
                        sparks.push_back({c.center() + forward * 2.7f, 16, false, forward, true});
                        c.ram = 45;
                    }
                    abandon = true;
                }
                if (c.age > 1800 || (c.dropped && distance < 4.f && speed < 7)) abandon = true;
            }
            if (unload) c.dropped = true;
            for (auto& g : guards)
                if (g.transport == i && g.hp > 0) {
                    if (abandon || (unload && g.seat > 0))
                        disembark(g, c);
                    else {
                        g.feet = ridingPosition(c, g.seat);
                        g.push = {};
                    }
                }
            if (abandon) c.velocity = {};
        }
    }
