    // The same simulated joints, debris and aiming geometry are used on D3D and WebGL.
    frame = {};
    for (const auto& chip : y.debris) {
        float f = smooth(chip.life / 24.f);
        int mat = chip.paint == -1 ? Steel : chip.paint == -2 ? Grey : chip.paint == -3 ? Alloy : chip.paint;
        if(chip.terrain){
            using T=B::Voyage;
            static constexpr int colors[]={Ink,Turf,Earth,Stone,Dune,Bark,Pine,White,Steel,DarkBlue,Amber,Glass,Orange,Ink,Orange,Alloy,Sun,Glow,Leaf,Ink,Earth};
            mat=colors[chip.terrain];
            if(chip.terrain>=T::CoalRock&&chip.terrain<=T::UraniumRock&&chip.tumble.x>0)mat=Stone;
            if(chip.terrain==T::Grass&&chip.tumble.x>0)mat=Earth;
            if(chip.terrain==T::Wood&&chip.tumble.y<0)mat=Earth;
            if(chip.terrain==T::Leaves&&chip.tumble.z<0)mat=GrassTop;
        }
        prim(4, mat, chip.at, chip.size * f, Q::euler(chip.angle));
    }
    for (const auto& d : y.fallen) {
        const auto& p = d.p;
        float f = smooth(d.life / 32.f);
        V shoulders = (p[B::ShoulderL] + p[B::ShoulderR]) * .5f, hips = (p[B::HipL] + p[B::HipR]) * .5f;
        V center = (shoulders + hips) * .5f;
        V x = (p[B::ShoulderR] - p[B::ShoulderL]).unit();
        V z = cross(x, shoulders - hips).unit(), u = cross(z, x).unit();
        if (z.sq() < .5f) continue;
        int cloth = d.rifle ? Plum : Red;
        frame = {x * f, u * f, z * f, center};
        box(cloth, {}, {1.07f, 1.14f, .74f});
        box(Ink, {0, -.36f, 0}, {1.13f, .22f, .77f});
        box(Sun, {0, .18f, -.39f}, {.39f, .39f, .08f}, {0, 0, 45});
        V axis = (p[B::Head] - shoulders).unit();
        V back = cross(x, axis).unit();
        if (back.sq() > .5f) {
            frame = {cross(axis, back) * f, axis * f, back * f, mix(center, p[B::Head], f)};
            box(Steel, {}, {1.06f, .84f, .94f});
            box(Ink, {0, -.02f, -.49f}, {1.05f, .34f, .13f});
            box(cloth, {0, .4f, 0}, {1.15f, .21f, 1.01f});
            if (!d.rifle) box(Sun, {0, .58f, 0}, {.23f, .31f, .86f});
        }
        auto limb = [&](int first, int last, int mat, float width) {
            V a = p[first], b = p[last], along = (b - a).unit();
            V rear = cross(x, along);
            if (rear.sq() < .001f) rear = cross(z, along);
            rear = rear.unit();
            frame = {cross(along, rear) * f, along * f, rear * f, mix(center, (a + b) * .5f, f)};
            box(mat, {}, {width, (b - a).len() + .14f, width});
        };
        for (int k : {0, 1}) {
            limb(B::ShoulderL + k, B::ElbowL + k, cloth, .44f);
            limb(B::ElbowL + k, B::WristL + k, Steel, .36f);
            frame.p = mix(center, p[B::WristL + k], f);
            box(Ink, {}, {.4f, .4f, .43f});
            limb(B::HipL + k, B::KneeL + k, DarkBlue, .46f);
            limb(B::KneeL + k, B::BootL + k, DarkBlue, .42f);
            frame.p = mix(center, p[B::BootL + k], f);
            box(Ink, {0, 0, .08f}, {.49f, .39f, .72f});
        }
    }
    frame = {};
    // The contact tracks remain fixed in world space as the rear swings out.
    for (const auto& mark : y.tracks) {
        V along = (mark.b - mark.a).unit(), side = cross(along, up).unit();
        if (side.sq() < .5f) continue;
        float width = .57f * smooth(mark.life / 54.f);
        V mid = (mark.a + mark.b) * .5f;
        frame = {side, cross(side, along), -along, mid};
        float length = (mark.b - mark.a).len();
        prim(4, Rubber, {}, {width, .012f, length + .038f});
        if (mark.life > 191 && (mark.life + w.frame) % 3 == 0) {
            float age = (224 - mark.life) / 33.f;
            float s = .18f + .34f * sinf(age * pi);
            frame = {};
            V plume = mid + up * (.18f + age * 1.23f) + side * (sinf(mid.x * 34.f) * .32f * age);
            box(mark.life % 2 ? Grey : Ivory, plume, one * (s * (1 - age)), {age * 120, 34, 22});
        }
    }
    frame = {};
    for (const auto& ring : y.ripples) {
        float fade = ring.life / 32.f;
        float radius = .19f + ring.radius * (1 - fade*fade);
        for (int k=0; k<12; ++k) {
            if ((k%3 == 0 && fade < .65f) || (k%2 && fade < .28f)) continue;
            float a = k * tau/12 + .17f*fade;
            V p = ring.at + V{cosf(a),0,sinf(a)}*radius;
            if (!y.waterAt(p-up*.085f) || y.waterAt(p+up*.025f)) continue;
            box(k%3 ? Foam : White,p,{.028f+.06f*fade,.013f+.019f*fade,.44f*radius},{0,-a/rad,0});
        }
    }
    for (const auto& mote : y.dust) {
        float t = mote.life / (mote.streak ? 9.f : 18.f);
        if (mote.streak) {
            cord(Amber, mote.at, mote.at - mote.velocity * .21f, .043f * t);
        } else {
            float side = mote.size * t * (2 - t);
            int ink = mote.life > 14 ? Ivory : Grey;
            using Terrain = B::Voyage;
            switch (mote.material) {
                case Terrain::Grass: case Terrain::Leaves: ink = mote.life > 10 ? Leaf : Earth; break;
                case Terrain::Soil: case Terrain::Tilled: ink = Earth; break;
                case Terrain::Sand: ink = mote.life > 13 ? Ivory : Dune; break;
                case Terrain::Wood: ink = Bark; break;
                case Terrain::Ice: ink = White; break;
                case Terrain::Rock: ink = mote.life > 10 ? Alloy : Stone; break;
                default: break;
            }
            if (mote.spray) ink = mote.life > 10 ? White : Foam;
            box(ink, mote.at, V{side, side * (mote.spray ? 1.56f : .84f), side}, mote.velocity * (90 * t));
        }
    }
    for (auto& a : y.sparks) {
        float t = 1 - a.life / (a.fuel ? float(B::fuelFlashTicks) : a.blast ? 26.f : 16.f);
        if (!a.blast) {
            // Bright core, fan of hot streaks, then tumbling flecks falling off the surface.
            V n = a.normal;
            V side = cross(n, fabsf(n.y) > .93f ? front : up).unit(), vertical = cross(n, side);
            int hue = a.soldier ? Hot : Amber;
            float fade = 1 - t;
            if (t < .27f) {
                box(Bright, a.p + n * .08f, one * (.39f - t), {45, t * 180, 45});
                box(hue, a.p + n * .05f, one * (.41f - t), {0, 45, t * 80});
            }
            for (int j = 0; j < 13; ++j) {
                float angle = 2.4f * j + a.p.x * 1.7f;
                V ray = side * cosf(angle) + vertical * sinf(angle);
                V d = ray * (.67f + .23f * sinf(5.61f * j)) + n * (.32f + .09f * (j % 5));
                V pos = a.p + d * (.12f + 1.43f * (1 - fade * fade)) - up * (t * t * .57f);
                if (j % 3 == 0)
                    box(j % 2 ? Steel : Alloy, pos, one * (.135f * fade), d * 360 * t);
                else
                    cord(j % 2 ? hue : Bright, pos, pos - d * (.46f * fade), .074f * fade);
            }
            continue;
        }
        if (a.blast) {
            float r = (a.fuel ? B::fuelRadius : B::blastRadius) * (1 - (1 - t) * (1 - t));
            // Ground pressure ring and an expanding shell of hot block fragments.
            if (a.p.y < y.road(a.p) + 6) {
                V ring = a.p;
                ring.y = y.road(a.p) + .14f;
                for (int j = 0; j < 48; ++j) {
                    float angle = tau * j / 48;
                    Q heading = Q::axis(up, angle);
                    prim(4, t < .36f ? Bright : Amber, ring + heading * front * r,
                         {std::max(.01f, r * .126f), .22f * (1 - t), .39f * (1 - t)}, heading);
                }
            }
            if (a.fuel) {
                // Rising block flames cool into a staggered dark plume.
                for (int j = 0; j < 16; ++j) {
                    float u = sat(t * 1.23f - .015f * j);
                    float angle = 2.4f * j + a.p.x;
                    float drift = (1.1f + .42f * (j % 5)) * (1 - (1 - u) * (1 - u));
                    V rise{cosf(angle) * drift, u * (4.4f + .87f * (j % 7)), sinf(angle) * drift};
                    float size = (1.25f + .23f * (j % 4)) * (1 - u) * (.65f + 1.8f * sinf(pi * u));
                    int tone = u < .16f   ? Bright
                               : u < .41f ? (j % 2 ? Orange : Amber)
                               : u < .61f ? (j % 2 ? Hot : Orange)
                               : j % 2    ? Ink
                                          : Steel;
                    if (size > .035f) box(tone, a.p + rise, one * size, {u * 132, angle * 90, u * 74});
                }
            } else if (t < .6f) {
                float size = 1.5f + 3.9f * sinf(t * 5.23f);
                box(Amber, a.p + up * t * 2, one * size, {0, 80 * t, 33});
                box(Bright, a.p, one * (size * .95f), {50, 100 * t, 0});
            }
        }
        for (int j = 0; j < 44; ++j) {
            V v = V{cosf(2.4f * j), sinf(4.21f * j) + .33f, sinf(2.4f * j)};
            if (a.fuel) {
                if (j >= 26) break;
                v.y = fabsf(v.y) + .25f;
                box(j % 3 ? Amber : Orange, a.p + v * (7.f * t) - up * (5.f * t * t), one * (.52f * (1 - t)),
                    v * (340 * t));
            } else
                box(j % 3 ? Amber : Bright, a.p + v * 9.f * t, one * .94f * (1 - t), v * (210 * t));
        }
    }
