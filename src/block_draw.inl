// Instanced toy geometry. Shared bevels catch a highlight even on untextured blocks.
namespace {
enum Paint {
    Red,
    Sun,
    Mint,
    Blue,
    Ivory,
    Steel,
    Plum,
    Ink,
    Rubber,
    Grey,
    Alloy,
    Orange,
    Glass,
    Glow,
    Hot,
    Bright,
    Amber,
    DarkBlue,
    Skin,
    Leaf,
    White,
    Lagoon,
    Foam,
    SwatchCount
};
void setupBlocks(Scene& scene, const BlockYard& yard) {
    if (yard.hill.y > 0) {
        Mesh ramp;
        grid(ramp, 54, 100, [&](float u, float v) {
            V p = yard.hill + V{54 * u - 27, 0, 100 * v - 50};
            p.y = yard.road(p) + .014f;
            V normal = V{-yard.gradient(p, right), 1, yard.gradient(p, front)}.unit();
            return Vertex{p, normal, u, v};
        });
        scene.hillMesh = scene.addMesh(std::move(ramp));
    }
    scene.blockMesh[0] = scene.makeMesh(J{{"kind", "roundbox"}});
    const char* kinds[] = {"column", "ball", "ring", "box"};
    for (int i = 0; i < 4; i++)
        scene.blockMesh[i + 1] =
            scene.makeMesh(J{{"kind", kinds[i]}, {"sides", 20}, {"size", i == 2 ? A{1, .06, 1} : A{1, 1, 1}}});
    scene.blockBase = int(scene.materials.size());
    const char* colors[] = {"#ff452c", "#ffb31a", "#12c3a1", "#2872e8", "#fff0cc", "#52667d",
                            "#a969f5", "#19283a", "#242f40", "#7993a5", "#ccdce5", "#ff7718",
                            "#194460", "#1bffe0", "#ff130b", "#fffbda", "#ffb631", "#173671",
                            "#ffb67a", "#85dd48", "#f6fbff", "#108faf", "#73e3e2"};
    for (int k = 0; k < SwatchCount; k++) {
        Material m;
        m.base = color(colors[k]);
        m.roughness = .31f;
        if (k == Rubber) m.roughness = .86f;
        if (k == Lagoon) {
            m.roughness = .16f;
            m.metal = .26f;
        }
        if (k == Steel || k == Alloy || k == Grey) {
            m.metal = .44f;
            m.roughness = .415f;
        }
        if (k == Glass) {
            m.roughness = .08f;
            m.metal = .42f;
        }
        if (k >= Glow && k <= Amber) {
            m.emission = k == Hot ? 1.05f : 1.32f;
            m.style = 4;
        }
        scene.materials.push_back(m);
    }
}
template <class Emit> void drawBlocks(Scene& scene, const World& w, Emit emit) {
    using B = BlockYard;
    const auto& y = *w.yard;
    DrawPart part;
    M frame;
    auto prim = [&](int k, int mat, V p, V dim, Q q = Q{}) {
        part.shadow = mat < Glow || mat > Amber;
        emit(scene.blockMesh[k], scene.blockBase + mat, frame * M::pose(p, q, dim), part);
    };
    auto box = [&](int m, V p, V d, V angles = V{}) { prim(0, m, p, d, Q::euler(angles)); };
    auto cyl = [&](int m, V p, float diameter, float height, V angles = V{}) {
        prim(1, m, p, {diameter, height, diameter}, Q::euler(angles));
    };
    auto hoop = [&](int m, V p, float d, V angles = V{}) { prim(3, m, p, one * d, Q::euler(angles)); };
    auto cord = [&](int m, V a, V b, float dia) {
        V u = (b - a).unit(), axis = cross(up, u);
        float len = (b - a).len();
        if (len < .001f) return;
        auto q = Q::axis(axis.sq() < 1e-7f ? right : axis.unit(), acosf(std::clamp(u.y, -1.f, 1.f)));
        prim(1, m, (a + b) * .5f, {dia, len, dia}, q);
    };
    if (scene.hillMesh >= 0) {
        emit(scene.hillMesh, scene.blockBase + Steel, frame, part);
        for (int i = -10; i < 10; i++) {
            V p = y.hill + V{0, 0, 5.f * i + 2.5f};
            p.y = y.road(p) + .04f;
            float angle = atanf(y.gradient(p, front));
            auto q = Q::axis(right, angle);
            for (float s : {-1.f, 1.f}) {
                prim(4, i % 2 ? White : Orange, p + right * (s * 8.25f), {.48f, .035f, 4.99f / cosf(angle)}, q);
                prim(4, White, p + right * (s * 7.65f), {.11f, .027f, 5.f / cosf(angle)}, q);
            }
            prim(4, Sun, p, {.2f, .028f, 2.6f}, q);
        }
    }
    if (y.waterHalf.x > 0) {
        V p = y.water;
        prim(4, Lagoon, p - up * .06f, {y.waterHalf.x * 2, .12f, y.waterHalf.z * 2});
        for (int i = 0; i < 138; i++) {
            float a = i * 79.6f, s = sinf(a + w.frame * .032f);
            V at =
                p + V{.94f * sinf(a) * y.waterHalf.x, .014f + s * .01f, .95f * cosf(i * 15.2f) * y.waterHalf.z};
            prim(4, i % 7 ? Foam : White, at, {.56f + s * .38f, .022f, .075f}, Q::axis(up, .24f * s));
        }
    }
    auto place = [&](int i) {
        for (size_t j = 0; j < y.held.size() && j < y.ghost.size(); j++)
            if (y.held[j] == i) {
                int anchor = y.building ? y.aim : y.standingBlock;
                auto q = Q::axis(up, y.angles[j] * rad);
                if (!y.live(anchor)) return M::pose(y.ghost[j], q);
                const auto& base = y.parts[anchor];
                return M::pose(base.visualPoint(y.ghost[j]), base.tilt() * q);
            }
        return y.parts[i].visualPose();
    };
    auto jack = [&](int i) {
        return place(i) * y.parts[i].localJack();
    };
    auto assemblies = y.groups();
    for (int i = 0; i < y.size(); i++)
        if (y.live(i)) {
            auto& b = y.parts[i];
            auto& s = b.spec();
            float a = float(s.w), d = float(s.d), h = s.h;
            frame = place(i);
            int m = b.paint;
            bool lifting = y.carrying(i);
            bool danger = b.hp < .62f || b.load >= .75f || b.stress > .65f;
            if (danger && sinf(w.frame * .19f) > .58f) m = Red;
            if (lifting && y.building && !y.allowed) m = Red;
            if (b.type == B::Wheels) {
                box(Ink, {0, .81f, 0}, {3.18f, .48f, 5.65f});
                box(m, {0, 1.24f, 0}, {3.97f, .51f, 5.97f});
                for (float sign : {-1.f, 1.f}) {
                    box(Grey, {0, .97f, sign * 3}, {3.54f, .26f, .24f});
                    for (float side : {-1.f, 1.f}) {
                        box(Ink, {side * 1.21f, 1.28f, sign * 2.99f}, {.84f, .39f, .15f});
                        box(sign < 0 ? Bright : Hot, {side * 1.21f, 1.28f, sign * 3.08f}, {.68f, .21f, .08f});
                    }
                    for (int k = -2; k <= 2; k++)
                        box(Ink, {k * .24f, 1.26f, sign * 2.98f}, {.14f, .23f, .09f});
                    box(Sun, {sign * 1.98f, 1.29f, 0}, {.09f, .26f, 1.88f});
                    for (float end : {-1.f, 1.f}) {
                        const auto base = frame;
                        int k = (sign > 0 ? 2 : 0) + (end > 0 ? 1 : 0);
                        auto axle = lifting ? base : M::pose(b.p, b.q());
                        V wheel{sign * 1.97f, .79f + b.travel[k], end * 1.89f};
                        frame = axle;
                        cord(Grey, {sign * 1.1f, 1.03f, end * 1.89f}, wheel, .21f);
                        frame = axle * M::pose(wheel, Q::axis(up, end < 0 ? -b.steering * .48f : 0) *
                                                          Q::axis(right, -b.spin));
                        cyl(Rubber, {}, 1.55f, .81f, {0, 0, 90});
                        for (int j = 0; j < 16; j++) {
                            float angle = j * 22.5f;
                            box(Ink, Q::axis(right, angle * rad) * V{0, .763f, 0}, {.86f, .092f, .205f},
                                {angle, 0, 0});
                        }
                        cyl(Grey, {sign * .423f, 0, 0}, 1.03f, .083f, {0, 0, 90});
                        cyl(Ink, {sign * .48f, 0, 0}, .83f, .06f, {0, 0, 90});
                        for (int j = 0; j < 3; j++)
                            box(Alloy, {sign * .534f, 0, 0}, {.09f, .86f, .094f}, {j * 60.f, 0, 0});
                        cyl(Sun, {sign * .595f, 0, 0}, .35f, .13f, {0, 0, 90});
                        frame = base;
                        frame = axle;
                        box(m, {sign * 2, 1.66f + b.travel[k], end * 1.89f}, {.9f, .16f, 1.86f});
                        frame = base;
                    }
                }
            } else if (b.type == B::Boat) {
                box(m, {0, .59f, 0}, {3.77f, .88f, 5.54f});
                box(Ivory, {0, 1.06f, 0}, {3.95f, .28f, 5.91f});
                box(Ink, {0, .57f, -2.62f}, {3.37f, .73f, 1.19f}, {-24, 0, 0});
                box(m, {0, 1.12f, -2.92f}, {3.49f, .43f, 1.29f}, {-12, 0, 0});
                for (float k : {-1.f, 1.f}) {
                    box(Ivory, {k * 1.89f, 1.08f, 0}, {.25f, .76f, 5.93f});
                    box(Rubber, {k * 2.02f, .95f, 0}, {.12f, .15f, 5.94f});
                    box(Orange, {k * 1.95f, 1.33f, .73f}, {.16f, .19f, 2.7f});
                    box(Glass, {k * .83f, 1.71f, -2.37f}, {1.63f, .91f, .114f}, {-24, 6 * k, 0});
                    cord(Grey, {k * 1.72f, 1.28f, -2.64f}, {k * 1.61f, 2.16f, -2.17f}, .099f);
                    hoop(Sun, {k * 1.57f, 1.44f, 1.81f}, .63f, {0, 0, 90});
                }
                box(Steel, {0, 1.14f, 2.94f}, {1.54f, .48f, .35f});
                auto f = frame;
                frame = f * M::pose({0, .66f, 3.27f}, Q::axis(up, b.steering * .49f));
                box(Ink, {0, .61f, 0}, {1.07f, 1.1f, .78f});
                box(Red, {0, .89f, 0}, {1.13f, .28f, .83f});
                box(Alloy, {0, .89f, .43f}, {.62f, .09f, .03f});
                box(Grey, {0, -.24f, 0}, {.36f, .82f, .38f});
                for (int j = 0; j < 3; j++) {
                    auto q = Q::axis(-front, j * tau / 3 + b.spin);
                    prim(0, Alloy, V{0, -.33f, .23f} + q * V{0, .23f, 0}, {.17f, .45f, .08f}, q);
                }
                frame = f;
                if (!lifting && y.afloat(b.p) && b.v.len() > .6f) {
                    float speed = sat(b.v.len() * .1f);
                    frame = M::pose({b.p.x, y.water.y + .04f, b.p.z}, b.q());
                    for (float side : {-1.f, 1.f})
                        for (int j = 0; j < 25; j++) {
                            float t = fmodf(j * .04f + w.frame * .023f, 1.f);
                            prim(2, j % 2 ? White : Foam,
                                 {side * (1.82f + 1.7f * t), .06f + sinf(54 * t) * .032f, -.56f + t * 8.21f},
                                 V{.23f + sinf(t * 76) * .1f, .09f, .94f} * (speed * (1 - .61f * t)));
                        }
                    frame = f;
                }
            } else if (b.type == B::Skids) {
                box(m, {0, .86f, 0}, {3.91f, .56f, 5.94f});
                box(Ink, {0, .58f, 0}, {3.21f, .35f, 5.25f});
                for (float k : {-1.f, 1.f}) {
                    cord(Ink, {k * 1.87f, .107f, -2.95f}, {k * 1.87f, .107f, 3.02f}, .22f);
                    cord(Ink, {k * 1.87f, .107f, -2.95f}, {k * 1.87f, .37f, -3.33f}, .22f);
                    for (float l : {-1.f, 1.f}) {
                        cord(Grey, {k * 1.36f, .72f, l * 1.91f}, {k * 1.87f, .13f, l * 1.91f}, .16f);
                        box(Ivory, {k * 1.944f, .86f, l * 1.4f}, {.08f, .33f, 1.31f});
                    }
                    box(m, {k * 1.48f, 1.44f, -2.26f}, {.63f, .82f, 1.53f}, {12, 0, 0});
                    box(k > 0 ? Glow : Hot, {k * 1.58f, 1.52f, -3.045f}, {.38f, .15f, .095f});
                }
                box(m, {0, 1.06f, 4.46f}, {.43f, .46f, 4.12f}, {-13, 0, 0});
                box(m, {0, 2.03f, 6.2f}, {.19f, 1.89f, .96f}, {20, 0, 0});
                box(Ink, {0, 2.93f, 6.47f}, {.21f, .23f, 1.03f});
                box(Ivory, {0, 1.78f, 5.4f}, {2.67f, .16f, .59f});
                cyl(Grey, {.16f, 2.14f, 6.21f}, .46f, .55f, {0, 0, 90});
                for (int j = 0; j < 3; j++) {
                    auto q = Q::axis(right, j * tau / 3 - b.spin);
                    prim(0, Ink, V{.45f, 2.14f, 6.21f} + q * V{0, .52f, 0}, {.06f, .98f, .18f}, q);
                    prim(0, Sun, V{.45f, 2.14f, 6.21f} + q * V{0, .94f, 0}, {.065f, .16f, .19f}, q);
                }
            } else if (b.type == B::Rotor) {
                box(m, {0, .71f, 0}, {1.96f, 1.42f, 1.96f});
                cyl(Ink, {0, 1.75f, 0}, 1.56f, 1.08f);
                for (int j = 0; j < 5; j++)
                    cyl(Grey, {0, 1.53f + j * .17f, 0}, 1.79f, .078f);
                cyl(Alloy, {0, 2.66f, 0}, .41f, 1.05f);
                for (float k : {-1.f, 1.f})
                    for (float l : {-1.f, 1.f}) {
                        cord(Steel, {k * .86f, 1.2f, l * .84f}, {k * .37f, 3.12f, l * .38f}, .143f);
                        cyl(Sun, {k * .72f, 1.5f, l * .71f}, .26f, .26f);
                    }
                box(Ink, {0, 3.12f, 0}, {1.99f, .26f, 1.99f});
                box(b.on ? Glow : Amber, {0, 2.93f, .74f}, {.72f, .12f, .07f});
            } else if (b.type == B::Propeller) {
                box(Steel, {0, .102f, 0}, {1.98f, .204f, 1.98f});
                cyl(Ink, {0, .27f, 0}, 1.32f, .28f);
                // Keep the mounting plate fixed. The rotor mast clears the
                // highest control deck within this rotor's sweep.
                auto plate = frame;
                float mast = 0;
                for (int k = 0; k < y.size(); ++k) {
                    const auto& seat = y.parts[k];
                    if (!y.live(k) || seat.type != B::Control || !assemblies.same(i, k)) continue;
                    if (B::flat(seat.p - b.p).sq() < 6.4f * 6.4f && seat.p.y <= b.p.y)
                        mast = std::max(mast, seat.p.y + seat.spec().h + 2.82f - b.p.y);
                }
                if (mast > .01f) {
                    cyl(Alloy, {0, .36f + mast * .5f, 0}, .47f, mast + .08f);
                    cyl(Ink, {0, .34f + mast * .27f, 0}, .68f, mast * .54f);
                    cyl(Sun, {0, .34f + mast * .54f, 0}, .71f, .1f);
                    frame = plate * M::pose(up * mast);
                }
                cyl(m, {0, .52f, 0}, .95f, .38f);
                cyl(Ivory, {0, .73f, 0}, .43f, .136f);
                auto root = frame;
                for (int j = 0; j < 3; j++) {
                    frame = root * M::pose({}, Q::axis(up, j * tau / 3 + b.spin));
                    box(Grey, {.67f, .48f, 0}, {1.05f, .2f, .27f});
                    box(Ink, {2.93f, .47f, .05f}, {3.91f, .11f, .52f}, {8, 0, 0});
                    box(Ivory, {4.24f, .466f, .05f}, {.17f, .13f, .55f}, {8, 0, 0});
                    box(Sun, {4.91f, .47f, .05f}, {.43f, .13f, .54f}, {8, 0, 0});
                    cyl(Alloy, {.76f, .626f, 0}, .18f, .12f);
                }
                frame = plate;
            } else if (b.type == B::Control) {
                box(m, {0, .2f, 0}, {1.96f, .36f, 1.96f});
                box(Rubber, {0, .45f, .16f}, {1.41f, .27f, 1.16f});
                box(Ink, {0, .98f, .76f}, {1.37f, 1.23f, .27f}, {8, 0, 0});
                box(m, {0, 1.42f, .87f}, {1.17f, .48f, .26f}, {8, 0, 0});
                for (float k : {-1.f, 1.f}) {
                    box(m, {k * .856f, .625f, .04f}, {.22f, .69f, 1.63f});
                    box(Steel, {k * .856f, 1, .02f}, {.27f, .13f, 1.52f});
                }
                box(Steel, {0, .77f, -.82f}, {1.67f, 1.09f, .32f});
                box(b.on ? Glow : Amber, {0, 1.18f, -.62f}, {.67f, .15f, .068f});
                hoop(Ink, {0, 1.12f, -.52f}, .72f, {65, 0, 0});
                box(Alloy, {0, 1.12f, -.52f}, {.7f, .075f, .085f});
                if (i == y.standingSeat && y.onSeat(w.player)) {
                    // Fold-out step matches the top of the seat collision box.
                    box(Steel, {0, h - .07f, 0}, {1.97f, .14f, 1.97f});
                    for (float sign : {-1.f, 1.f}) {
                        box(Sun, {sign * .9f, h + .004f, 0}, {.09f, .008f, 1.92f});
                        box(Ink, {sign * .84f, 1.28f, .02f}, {.12f, .56f, 1.24f});
                    }
                }
            } else if (b.type == B::Solar) {
                box(Ink, {0, .18f, 0}, {3.85f, .29f, 1.84f});
                for (float k : {-1.f, 1.f})
                    box(Grey, {k * 1.38f, .4f, 0}, {.19f, .59f, 1.52f});
                auto f = frame;
                frame = frame * M::pose({0, .63f, 0}, Q::axis(right, 11 * rad));
                box(Alloy, {0, 0, 0}, {3.98f, .13f, 1.97f});
                for (int j = 0; j < 8; j++)
                    for (int k = 0; k < 4; k++)
                        box((k + j) % 3 ? DarkBlue : Blue, {(j - 3.5f) * .482f, .08f, (k - 1.5f) * .47f},
                            {.46f, .04f, .448f});
                frame = f;
            } else {
                box(m, {0, h * .5f, 0}, {a - .035f, h - .034f, d - .035f});
                if (b.type == B::Post || b.type == B::Weight) {
                    for (float k : {.12f, h - .12f})
                        box(b.type == B::Post ? Steel : Ink, {0, k, 0}, {a, .185f, d});
                    for (float k : {-1.f, 1.f})
                        for (int l = -1; l <= 1; l++) {
                            box(b.type == B::Post ? Orange : Sun, {l * a * .222f, h * .5f, k * d * .49f},
                                {a * .125f, .37f, .046f}, {0, 0, -20});
                            box(b.type == B::Post ? Orange : Sun, {k * a * .49f, h * .5f, l * d * .222f},
                                {.046f, .37f, a * .125f}, {20, 0, 0});
                        }
                }
                if (b.type == B::Motor || b.type == B::Generator) {
                    box(Ink, {0, h - .12f, 0}, {1.95f, .26f, 1.95f});
                    for (int j = -3; j <= 3; j++)
                        box(Grey, {j * .245f, h + .06f, 0}, {.116f, .14f, b.type == B::Motor ? .34f : 1.29f});
                    for (float k : {-1.f, 1.f}) {
                        box(Ink, {k * .99f, h * .5f, 0}, {.065f, h * .61f, 1.47f});
                        for (int j = -2; j <= 2; j++)
                            box(Grey, {k * 1.035f, h * .5f, j * .26f}, {.05f, h * .51f, .107f});
                        cyl(Steel, {k * .56f, h * .44f, .98f}, .48f, .24f, {90, 0, 0});
                        cyl(Ink, {k * .56f, h * .44f, 1.11f}, .349f, .055f, {90, 0, 0});
                    }
                    if (b.type == B::Generator) {
                        cyl(Red, {-.56f, h + .15f, .48f}, .54f, .2f);
                        box(Ink, {0, .44f, 1}, {.26f, .64f, .09f});
                        if (b.oil > .01f)
                            box(Amber, {0, .14f + b.oil * .0025f, 1.065f}, {.17f, b.oil * .005f, .05f});
                    }
                }
                if (b.type == B::Battery) {
                    box(Ink, {0, h - .113f, 0}, {2, .23f, 2});
                    for (float k : {-1.f, 1.f}) {
                        cyl(k > 0 ? Red : Grey, {k * .57f, h, 0}, .41f, .29f);
                        box(Ink, {0, .56f, k * .998f}, {1.62f, .72f, .077f});
                        for (int j = 0; j < 5; j++)
                            box(b.on && j == (w.frame / 7) % 5 ? Bright
                                : b.charge > j * 20            ? Glow
                                                               : Steel,
                                {(j - 2) * .272f, .56f, k * 1.05f}, {.191f, .48f, .046f});
                    }
                }
                if (b.type == B::Fuel) {
                    cyl(Ink, {-.27f, h, .15f}, .33f, .21f);
                    for (float k : {-1.f, 1.f}) {
                        box(Sun, {0, .6f, k * .495f}, {.7f, .15f, .046f}, {0, 0, 45});
                        box(Sun, {0, .6f, k * .495f}, {.7f, .15f, .046f}, {0, 0, -45});
                    }
                }
            }
            if (b.port()) {
                auto p = b.localJack();
                cyl(Ink, p, .36f, .2f, {90, 0, 0});
                bool hovered = (y.wiring || y.source >= 0) && y.aim == i;
                prim(2, hovered ? Bright : b.on || y.source == i ? Glow : Amber, p,
                     one * (hovered ? .39f : .275f));
            }
            for (int x = 0; x < s.w; x++)
                for (int z = 0; z < s.d; z++) {
                    V p{x - (a - 1) * .5f, 0, z - (d - 1) * .5f};
                    if (s.studs) {
                        cyl(m, p + up * (h + .083f), .588f, .185f);
                        cyl(m, p + up * (h + .18f), .545f, .018f);
                    }
                    if (b.type != B::Wheels) {
                        cyl(Ink, p, .67f, .025f);
                        hoop(m, p - up * .018f, .72f);
                    }
                }
            if (!lifting && b.hitFrame >= 0 && w.frame >= b.hitFrame && w.frame - b.hitFrame < 13 &&
                b.lastImpulse > 12) {
                float t = (w.frame - b.hitFrame) / 13.f;
                for (int l = 0; l < 12; l++) {
                    V scatter = {sinf(l * 3.48f), cosf(l * 7.3f) * .45f + .56f, cosf(l * 3.48f)};
                    box(l % 3 ? Amber : Bright, V{0, h * .48f, 0} + scatter * (1 + t * 2.2f) - up * t * t,
                        one * (.113f * (1 - t)), {l * 23.f, t * 260, 0});
                }
            }
            if ((i == y.aim && (y.grip < 0 || y.building)) || (lifting && y.building) || danger ||
                y.source == i) {
                int c = danger ? Hot : lifting && !y.allowed ? Hot : y.wiring ? Amber : Glow;
                float gap = .045f + (danger ? .21f * (1 + sinf(w.frame * .19f)) : 0);
                for (float k : {-1.f, 1.f}) {
                    box(c, {k * (a * .5f + gap), .081f, 0}, {.042f, .064f, d + gap * 2});
                    box(c, {0, .081f, k * (d * .5f + gap)}, {a + gap * 2, .064f, .042f});
                }
                if (danger) {
                    float t = (w.frame % 48) / 48.f;
                    prim(3, Hot, {0, .08f + t * h, 0}, {a * 1.16f + .65f * t, .48f, d * 1.16f + .65f * t});
                }
            }
        }
    frame = {};
    for (const auto& joint : y.bonds) {
        if (!B::tandem(y.parts[joint.a], y.parts[joint.b])) continue;
        frame = place(joint.a);
        for (float side : {-1.f, 1.f}) {
            box(Ink, {side * 1.99f, 1.24f, 3}, {.13f, .41f, 1.18f});
            box(Steel, {side * 2.06f, 1.24f, 3}, {.06f, .31f, 1.02f});
            box(joint.hp < .45f ? Hot : Glow, {side * 2.1f, 1.24f, 3}, {.033f, .18f, .29f});
        }
    }
    frame = {};
    auto guide = [&](const B::Part& p, bool valid) {
        if (y.live(y.aim)) {
            const auto& mount = y.parts[y.aim];
            frame = M::pose(mount.visualPoint({}), mount.tilt());
        }
        V e = p.half();
        int paint = valid ? Glow : Hot;
        for (float i : {-1.f, 1.f})
            for (float j : {-1.f, 1.f}) {
                V foot = p.p + p.q() * V{i * e.x, .045f, j * e.z};
                V across = p.q() * right * (-i * std::min(.48f, e.x * .8f));
                V along = p.q() * front * (j * std::min(.48f, e.z * .8f));
                cord(paint, foot, foot + across, .046f);
                cord(paint, foot, foot + along, .046f);
                V top = foot + up * (p.spec().h - .04f);
                cord(paint, foot, top, .028f);
                cord(valid ? p.paint : Hot, top, top + across, .061f);
                cord(valid ? p.paint : Hot, top, top + along, .061f);
            }
        frame = {};
    };
    if (!w.paused) {
        if (y.showPlan) guide(y.plan, y.validPlan);
        for (size_t j = 0; j < y.held.size() && j < y.placement.size(); ++j) {
            auto p = y.parts[y.held[j]];
            p.p = y.placement[j];
            p.yaw = y.placementYaw[j];
            guide(p, y.carryValid);
        }
    }
    auto cable = [&](V a, V b, int c, bool selected = false) {
        V p = a;
        for (int j = 1; j <= 12; j++) {
            float t = j / 12.f;
            V v = B::wirePoint(a, b, t);
            cord(selected ? Amber : Ink, p, v, selected ? .213f : .105f);
            cord(selected ? Bright : c, p + up * .03f, v + up * .03f, selected ? .138f : .082f);
            if (j == 2 || j == 10) prim(2, Ink, v, one * .15f);
            p = v;
        }
    };
    for (int i = 0; i < int(y.wires.size()); i++) {
        auto e = y.wires[i];
        cable(jack(e.a), jack(e.b), y.parts[e.a].on || y.parts[e.b].on ? Glow : Orange, i == y.wireAim);
    }
    if (y.source >= 0 && y.aim != y.source && !w.state.yes("wireLinked"))
        cable(jack(y.source), y.portAimed() ? jack(y.aim) : y.point, w.state.yes("wireTooLong") ? Hot : Glow);
    if (y.aimThrow && !y.trajectory.empty()) {
        auto& t = y.trajectory;
        for (size_t j = 1; j < t.size(); j++) {
            float r = j == t.size() - 1 ? .15f : .105f + .025f * sinf(w.frame * .22f - j);
            prim(2, j % 3 == 0 ? Bright : Glow, t[j], one * r);
            if (j % 2) cord(Glow, mix(t[j - 1], t[j], .23f), t[j], .037f);
        }
        V mark = y.landing;
        hoop(Amber, mark, 1.58f);
        hoop(Bright, mark, .82f);
        cyl(Amber, mark + up * .065f, .29f, .14f);
        cord(Amber, mark, mark + up * 1.5f, .05f);
        for (int j = 0; j < 4; j++) {
            auto q = Q::axis(up, j * .5f * pi);
            prim(0, Amber, mark + q * V{.92f, .02f, 0}, {.54f, .055f, .105f}, q);
        }
    }
    // Articulated worker. The boot follows a planted arc and the knee bends on recovery.
    bool seated = y.driver >= 0, carrying = y.grip >= 0 && !y.building, pushing = y.pushing >= 0;
    bool hammer = (y.item() == B::Hammer || y.building || y.swing > 0) && !y.wiring;
    bool bat = (y.item() == B::Bat || y.batFrames > 0) && !y.wiring;
    float gait = seated ? 0 : y.runBlend;
    float phase = y.walk, stride = sinf(phase) * gait;
    float bob = seated ? -.68f : fabsf(stride) * .105f;
    float swing = y.swing / 23.f, batTime = 1 - y.batFrames / 25.f;
    float strike = bat ? sinf(pi * sat(batTime)) : 0;
    float release = y.throwFrames / 17.f;
    float lean = pushing ? -22.f : seated ? 0.f : carrying ? -3.f : -gait * 12.f - 6 * strike;
    auto root = M::pose(w.player.feet, Q::axis(up, w.yaw * rad));
    if (seated) root = place(y.driver) * M::pose({0, .46f, 0}, {});
    else if (y.onTop(w.player, y.standingBlock)) {
        const auto& deck = y.parts[y.standingBlock];
        root = place(y.standingBlock) * M::pose(deck.q().inverse() * (w.player.feet - deck.p),
                                                Q::axis(up, (w.yaw - deck.yaw) * rad));
    }
    frame = root;
    auto link = [&](int m, V a, V b, float width, float depth) {
        V u = (b - a).unit(), axis = cross(up, u);
        auto q = Q::axis(axis.sq() < 1e-7f ? right : axis.unit(), acosf(std::clamp(u.y, -1.f, 1.f)));
        prim(0, m, (a + b) * .5f, {width, (b - a).len() + .1f, depth}, q);
    };
    for (float k : {-1.f, 1.f}) {
        float step = k * stride, recover = std::max(0.f, k * cosf(phase)) * gait;
        // Positive cosine is swing, negative cosine is stance. A planted boot
        // travels opposite the worker in local space, including when backing up.
        V hip{k * .232f, .975f + bob, y.gaitDir.z * step * .067f};
        V foot{k * .25f + y.gaitDir.x * step * .32f, .178f + .46f * recover,
               y.gaitDir.z * (.68f * step - .11f * recover)};
        V knee = mix(hip, foot, .48f) + V{0, .075f * recover, -.09f - .28f * recover};
        if (seated) {
            knee = {k * .26f, .30f, -.53f};
            foot = {k * .26f, -.09f, -.66f};
        }
        link(DarkBlue, hip, knee, .406f, .414f);
        link(Blue, knee, foot, .37f, .344f);
        box(Ink, knee + front * .17f, {.375f, .277f, .15f}, {-16 * recover, 0, 0});
        box(Sun, mix(foot, knee, .32f), {.39f, .071f, .386f});
        auto boot = frame;
        frame = root * M::pose(foot, Q::axis(right, -recover * .69f));
        box(Ink, {0, 0, -.081f}, {.455f, .271f, .646f});
        box(Rubber, {0, -.123f, -.084f}, {.463f, .098f, .677f});
        box(Steel, {0, .035f, -.278f}, {.44f, .177f, .257f});
        frame = boot;
    }
    frame = root *
            M::pose({.043f * stride, .96f + bob, 0},
                    Q::euler({lean, stride * 9 + strike * (batTime < .36f ? -19.f : 28.f), -stride * 3})) *
            M::pose({0, -.96f, 0}, {});
    box(Blue, {0, 1.373f, 0}, {.99f, .94f, .643f});
    box(Ink, {0, 1.03f, 0}, {1.06f, .147f, .693f});
    box(Orange, {0, 1.51f, 0}, {1.05f, .704f, .686f});
    for (float k : {-1.f, 1.f})
        box(Ivory, {k * .295f, 1.54f, 0}, {.117f, .661f, .713f});
    box(Ivory, {0, 1.37f, 0}, {1.085f, .119f, .716f});
    box(Ink, {0, 1.501f, .375f}, {.764f, .693f, .32f});
    box(Steel, {0, 1.51f, .456f}, {.635f, .539f, .296f});
    for (int k = -1; k <= 1; k++)
        box(Glow, {0, 1.529f + k * .103f, .612f}, {.35f, .04f, .04f});
    cyl(Ink, {0, 2.15f, 0}, .97f, .664f);
    box(Glass, {0, 2.16f, -.29f}, {.96f, .39f, .574f});
    box(Glow, {0, 2.17f, -.58f}, {.66f, .087f, .052f});
    cyl(Sun, {0, 2.513f, 0}, 1.106f, .305f);
    prim(2, Sun, {0, 2.55f, 0}, {1.096f, .50f, 1.096f});
    cyl(Orange, {0, 2.399f, -.08f}, 1.242f, .096f);
    box(Sun, {0, 2.712f, 0}, {.207f, .166f, .92f});
    box(Ivory, {0, 2.545f, .56f}, {.445f, .178f, .035f});
    auto torso = frame;
    for (float k : {-1.f, 1.f}) {
        frame = torso;
        cyl(Steel, {k * .508f, 2.16f, 0}, .39f, .136f, {0, 0, 90});
        V shoulder = torso * V{k * .598f, 1.713f, 0};
        float frontSwing = k * stride * y.gaitDir.z;
        V hand{k * .725f, .988f + bob + .31f * gait + .22f * fabsf(frontSwing), -.28f - .68f * frontSwing};
        float pound = sinf(swing * pi);
        if (seated)
            hand = {k * .35f, .71f, -.68f};
        else if (pushing)
            hand = {k * .49f, 1.12f + bob * .27f, -.78f};
        else if (carrying)
            hand = {k * .454f, 1.33f + (y.aimThrow ? .22f : 0) + bob * .86f, -.955f};
        else if (release > 0)
            hand = {k * .63f, 1.04f + release * .78f, -.2f - release * .83f};
        else if (k > 0 && hammer)
            hand = {.87f + .15f * pound, 1.36f + bob + .43f * pound, -.61f - .18f * frontSwing - .29f * pound};
        else if (k > 0 && bat)
            hand = {.92f - 1.1f * smooth((batTime - .19f) * 2.7f) * strike, 1.31f + bob + .36f * strike,
                    -.58f - .51f * strike};
        V wrist = root * hand;
        V elbow = mix(shoulder, wrist, .49f) + root.dir({k * .162f, -.17f, .247f});
        if (carrying || pushing) elbow = mix(shoulder, wrist, .5f) + root.dir({k * .22f, -.23f, .02f});
        frame = {};
        link(Blue, shoulder, elbow, .38f, .38f);
        link(Ivory, mix(shoulder, elbow, .69f), mix(shoulder, elbow, .74f), .398f, .396f);
        link(DarkBlue, elbow, wrist, .325f, .327f);
        link(Orange, mix(elbow, wrist, .68f), mix(elbow, wrist, .81f), .36f, .36f);
        frame = root * M::pose(hand, {});
        box(Rubber, {}, {.353f, .324f, .356f});
        box(Steel, {-k * .159f, .082f, -.064f}, {.116f, .195f, .19f});
        for (int j = -1; j <= 1; j++)
            box(Ink, {j * .097f, .085f, -.167f}, {.083f, .161f, .093f});
        if (k < 0 || seated || carrying || pushing || release > 0) continue;
        if (hammer) {
            float angle = -.90f + .28f * stride + 1.24f * sinf(pi * (1 - swing) * 2.f) * pound;
            frame = frame * M::pose({}, Q::axis(up, -.53f) * Q::axis(right, angle));
            cyl(Orange, {0, .35f, 0}, .15f, 1.48f);
            cyl(Ink, {0, -.15f, 0}, .185f, .57f);
            for (int j = 0; j < 4; j++)
                cyl(Grey, {0, -.19f - j * .067f, 0}, .197f, .023f);
            cyl(Sun, {0, -.444f, 0}, .216f, .074f);
            box(Steel, {0, 1.055f, 0}, {.806f, .364f, .411f});
            box(Alloy, {.42f, 1.055f, 0}, {.2f, .444f, .466f});
            box(Ink, {.534f, 1.055f, 0}, {.066f, .366f, .388f});
            for (float side : {-1.f, 1.f})
                box(Grey, {-.486f, .983f, side * .137f}, {.31f, .161f, .144f}, {0, 0, 24});
            box(Sun, {0, 1.055f, 0}, {.181f, .387f, .439f});
            box(Ink, {0, 1.263f, 0}, {.105f, .039f, .20f});
            if (y.swing > 0)
                for (int j = 0; j < 9; j++) {
                    float t = 1 - swing;
                    V p = {sinf(j * 2.4f), cosf(j * 2.4f), sinf(j * 5.71f)};
                    prim(2, Amber, V{.4f, 1.06f, 0} + p * t * .96f, one * (.13f * (1 - t) + .001f));
                }
        } else if (bat) {
            float swingAngle = std::clamp((batTime - .16f) * 3.2f, 0.f, 1.f);
            float yaw = -.68f + strike * (swingAngle * 2.85f - 1.25f);
            frame = frame * M::pose({}, Q::axis(up, yaw) * Q::axis(right, -.57f - 1.13f * strike));
            cyl(Ink, {0, .03f, 0}, .154f, .87f);
            cyl(Sun, {0, -.412f, 0}, .232f, .073f);
            for (int j = 0; j < 6; j++)
                cyl(Orange, {0, .38f + j * .096f, 0}, .166f + .025f * j, .11f);
            cyl(Skin, {0, 1.428f, 0}, .313f, 1.09f);
            cyl(Red, {0, 1.68f, 0}, .328f, .191f);
            cyl(Ivory, {0, 1.84f, 0}, .328f, .07f);
            prim(2, Skin, {0, 1.97f, 0}, {.31f, .15f, .31f});
        }
    }
}
} // namespace
