    // Open-top transport models keep every passenger visible and targetable.
    for (const auto& c : y.carriers) {
        if (c.hp <= 0 || dot(c.at - camera.eye, camera.forward) < -10) continue;
        frame = M::pose(c.at, c.facing());
        auto body = frame;
        int panel = c.hp < 60 ? Steel : c.airborne ? DarkBlue : Red;
        if (c.airborne) {
            box(Ink, {0, .57f, .04f}, {3.76f, .66f, 5.96f});
            box(panel, {0, 1.02f, .12f}, {3.98f, .76f, 5.86f});
            box(Steel, {0, 1.56f, -2.46f}, {3.62f, .68f, 1.01f}, {-13, 0, 0});
            box(Orange, {0, 1.44f, -3.07f}, {2.55f, .31f, .22f});
            box(Glass, {0, 2.08f, -2.55f}, {3.58f, .67f, .12f}, {-21, 0, 0});
            box(Ink, {0, 3.97f, .05f}, {4.04f, .23f, 5.49f});
            box(panel, {0, 4.22f, .16f}, {2.96f, .41f, 3.38f});
            for (float k : {-1.f, 1.f}) {
                cord(Alloy, {1.54f * k, .44f, 0}, {1.98f * k, -.3f, 0}, .22f);
                cord(Steel, {1.98f * k, -.26f, -2.91f}, {1.98f * k, -.26f, 2.8f}, .2f);
                box(Orange, {k * 1.94f, 1.13f, 0}, {.146f, .3f, 4.27f});
                box(Ink, {k * 1.68f, 2.65f, 2.34f}, {.19f, 2.76f, .26f});
                box(k > 0 ? Hot : Glow, {k * 2.04f, 3.98f, 1.64f}, one * .24f);
                box(Bright, {k * 1.42f, 1.36f, -3.04f}, {.45f, .2f, .16f});
                box(Rubber, {k * 1.35f, 4.34f, 1.04f}, {.61f, .48f, 1.97f});
                box(Amber, {k * 1.35f, 4.34f, 2.08f}, {.44f, .29f, .126f});
            }
            box(panel, {0, 1.68f, 5.22f}, {.61f, .72f, 6.08f}, {-11, 0, 0});
            box(Sun, {0, 2.92f, 7.92f}, {.33f, 2.53f, .83f}, {18, 0, 0});
            box(Ink, {0, 2.13f, 6.75f}, {3.47f, .21f, .81f});
            cyl(Steel, {0, 4.71f, 0}, .46f, 1.05f);
            cyl(Sun, {0, 5.22f, 0}, 1.12f, .44f);
            for (int i = 0; i < 4; ++i) {
                frame = body * M::pose({0, 5.16f, 0}, Q::axis(up, i * tau / 4 + w.frame * .39f));
                box(Ink, {3.56f, 0, 0}, {6.52f, .16f, .55f});
                box(Sun, {6.62f, 0, 0}, {.65f, .172f, .57f});
                frame = body * M::pose({.28f, 2.82f, 7.82f}, Q::axis(right, i * tau / 4 - w.frame * .72f));
                box(Rubber, {0, .61f, 0}, {.12f, 1.31f, .27f});
                box(Ivory, {0, 1.14f, 0}, {.13f, .25f, .28f});
            }
        } else {
            box(Ink, {0, .68f, 0}, {3.68f, .65f, 6.37f});
            box(panel, {0, 1.25f, 0}, {3.91f, .82f, 6.22f});
            box(Ink, {0, 1.72f, -2.42f}, {3.77f, .34f, 1.31f});
            box(Sun, {0, 1.91f, -2.47f}, {1.04f, .064f, 1.32f});
            box(Rubber, {0, .96f, -3.23f}, {4.24f, .49f, .41f});
            box(Rubber, {0, 1.39f, -3.17f}, {1.99f, .42f, .23f});
            for (int j = -2; j <= 2; j++)
                box(Steel, {j * .33f, 1.38f, -3.32f}, {.115f, .305f, .09f});
            for (float k : {-1.f, 1.f}) {
                box(Sun, {k * 1.94f, 1.58f, 0}, {.19f, .26f, 4.42f});
                box(Bright, {k * 1.43f, 1.53f, -3.165f}, {.64f, .4f, .25f});
                box(Hot, {k * 1.42f, 1.43f, 3.14f}, {.59f, .32f, .13f});
                box(Steel, {k * 1.82f, 2.18f, 1.97f}, {.23f, 1.41f, .32f});
                for (float end : {-1.f, 1.f}) {
                    V p{k * 1.95f, .85f, end * 2.06f};
                    cyl(Rubber, p, 1.7f, .77f, {0, 0, 90});
                    cyl(Steel, p + right * (k * .41f), 1.06f, .12f, {0, 0, 90});
                    cyl(Ink, p + right * (k * .49f), .58f, .14f, {0, 0, 90});
                    box(Orange, p + right * (k * .572f), {.05f, .13f, .73f},
                        {c.velocity.len() > 1 ? w.frame * 23.f : 0, 0, 0});
                }
            }
            box(Ink, {0, 2.94f, 2.f}, {3.89f, .25f, .27f});
            box(Hot, {0, 3.16f, 2.f}, {1.42f, .24f, .42f});
        }
        frame = body;
        float hp = c.hp / (c.airborne ? 220.f : 150.f);
        damageEdges(c.half(), hp, -1000);
        if (hp < .5f)
            for (int j = 0; j < 6; j++) {
                float t = fmodf(w.frame * .027f + j / 6.f, 1.f);
                box(t < .25f ? Amber : Steel, {.38f * sinf(j * 17.f), 1.85f + t * 3, -2.3f},
                    one * (.55f * (1 - t)), {j * 26.f, t * 165, 0});
            }
    }
    frame = {};
