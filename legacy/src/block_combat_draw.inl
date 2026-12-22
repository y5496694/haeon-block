    // Toy masonry, pennants and soldiers use the same instanced meshes as the workshop.
    auto weapon = [&](int kind, bool firing) {
        bool pistol = kind == B::Pistol, rocket = kind == B::Bazooka, pump = kind == B::Shotgun;
        float length = pistol ? .61f : rocket ? 1.72f : kind == B::Sniper ? 2.07f : 1.33f;
        int paint = pistol ? Alloy : rocket ? Leaf : pump ? Red : kind == B::Sniper ? DarkBlue : Sun;
        box(Ink, {0, .05f, .02f}, {.19f, .46f, .22f}, {13, 0, 0});
        box(paint, {0, .24f, -.24f}, {rocket ? .5f : .29f, rocket ? .51f : .31f, pistol ? .7f : 1.04f});
        box(Steel, {0, .24f, -length + .17f}, {rocket ? .58f : .23f, rocket ? .58f : .23f, .48f});
        box(Ink, {0, .24f, -length - .09f}, {rocket ? .42f : .15f, rocket ? .42f : .15f, .07f});
        if (rocket) {
            box(Steel, {-.33f, .3f, -.25f}, {.22f, .14f, .14f});
            box(Ink, {-.42f, .44f, -.2f}, {.23f, .25f, .5f});
            box(Glow, {-.42f, .44f, .061f}, {.155f, .163f, .026f});
            box(Rubber, {0, .24f, .57f}, {.43f, .43f, .34f});
        } else if (!pistol) {
            box(Ink, {0, .24f, .44f}, {.26f, .27f, .53f});
            box(Steel, {0, .24f, .73f}, {.29f, .42f, .13f});
            box(pump ? Orange : Rubber, {0, .06f, -.47f}, {.25f, pump ? .19f : .53f, .3f});
            if (kind == B::Sniper) {
                box(Ink, {0, .54f, -.27f}, {.24f, .25f, .91f});
                box(Glow, {0, .54f, .19f}, {.16f, .16f, .04f});
                box(Ink, {0, .24f, -1.23f}, {.138f, .147f, 1.19f});
                box(Alloy, {0, .24f, -1.07f}, {.26f, .28f, .096f});
            } else if (kind == B::Rifle) {
                for (float k : {-1.f, 1.f})
                    box(Ink, {k * .112f, .49f, -.22f}, {.04f, .22f, .1f});
                box(Ink, {0, .6f, -.22f}, {.26f, .045f, .1f});
                box(Hot, {0, .5f, -.22f}, one * .037f);
            }
        }
        if (pump || pistol) {
            for (float side : {-1.f, 1.f})
                box(Ink, {side * .096f, .438f, -.04f}, {.055f, .1f, .065f});
            box(Ink, {0, .43f, -length + .07f}, {.06f, .135f, .083f});
        }
        if (pump) box(Orange, {0, .11f, -.95f}, {.29f, .22f, .46f});
        if (firing) {
            box(Amber, {0, .24f, -length - .32f}, {.37f, .37f, .41f});
            box(Bright, {0, .24f, -length - .58f}, {.19f, .19f, .35f});
        }
    };
    for (const auto& m : y.fort) {
        if (m.hp <= 0) continue;
        V h = m.half;
        float height = h.y * 2;
        frame = M::pose(m.center - up * h.y, {});
        damageEdges(h, m.hp, m.hitFrame);
        auto brick = [&](int mat, V pos, V size) { prim(4, mat, pos, size); };
        if (m.kind == B::RaidSwitch) {
            int pulse = y.raidWave ? Hot : Amber;
            box(Ink, {0, .14f, 0}, {2.28f, .28f, 2.28f});
            box(Steel, {0, .36f, 0}, {2.09f, .21f, 2.09f});
            box(DarkBlue, {0, 1.18f, 0}, {1.85f, 1.59f, 1.85f});
            box(Ink, {0, 1.99f, 0}, {2.01f, .22f, 2.01f});
            for (float s : {-1.f, 1.f}) {
                box(pulse, {s * .837f, 1.28f, .943f}, {.105f, 1.31f, .105f});
                box(Sun, {s * .927f, 1.26f, 0}, {.118f, 1.44f, 1.74f});
                for (int j = 0; j < 4; ++j)
                    box(Ink, {s * .991f, .86f + j * .23f, 0}, {.068f, .105f, 1.1f});
            }
            box(Rubber, {0, 1.3f, .956f}, {1.5f, 1.04f, .103f});
            box(Alloy, {0, 1.46f, 1.027f}, {.96f, .47f, .072f});
            box(Ink, {0, 1.36f, 1.07f}, {1.01f, .22f, .058f});
            box(Red, {0, 1.76f, 1.074f}, {1.12f, .17f, .06f});
            for (float s : {-1.f, 1.f})
                box(pulse, {s * .23f, 1.38f, 1.12f}, {.21f, .09f, .042f});
            for (int j = -2; j <= 2; j++)
                box(j <= 0 ? pulse : Grey, {j * .21f, .97f, 1.058f}, {.15f, .084f, .14f});
            cyl(Steel, {0, 2.17f, 0}, 1.42f, .2f);
            cyl(pulse, {0, 2.31f, 0}, 1.18f, .105f);
            frame = M::pose(B::controllerPos + up * (3.54f + .105f * sinf(w.frame * .06f)),
                            Q::axis(up, w.yaw * rad));
            for (int j = 0; j < 5; j++) {
                Q q = Q::axis(front, j * tau / 5);
                for (int k = 0; k < 5; k++)
                    prim(4, pulse, q * up * (.35f + .14f * k), {.77f - .15f * k, .16f, .16f}, q);
            }
            box(pulse, {}, {.85f, .85f, .15f});
            box(Ink, {0, 0, .119f}, {.8f, .44f, .1f});
            box(Red, {0, .21f, .15f}, {.84f, .16f, .11f});
            for (float s : {-1.f, 1.f})
                box(Bright, {s * .184f, 0, .195f}, {.135f, .087f, .05f});
            continue;
        }
        if (m.kind == B::Crate) {
            box(Orange, up * h.y, h * 2);
            for (float k : {-1.f, 1.f}) {
                brick(Ink, {k * h.x * .72f, h.y, 0}, {.2f, height + .08f, h.z * 2 + .08f});
                brick(Sun, {0, h.y, k * h.z}, {h.x * 1.35f, .23f, .08f});
            }
            continue;
        }
        bool tower = m.kind == B::Tower || m.kind == B::Keep;
        bool house = m.kind == B::House;
        bool gate = m.kind == B::Gate;
        bool side = h.z > h.x && !tower;
        int rows = int(ceilf(height / 1.45f));
        float step = height / rows;
        for (int i = 0; i < rows; ++i) {
            int stone = m.hp < .35f ? Steel : i == 0 ? Steel : house ? Ivory : i % 3 ? Grey : Alloy;
            if (tower && (i == 1 || i == rows - 2)) stone = DarkBlue;
            float width = side ? h.z : h.x;
            float seam = width * (i % 2 ? -.32f : .32f);
            for (float k : {-1.f, 1.f}) {
                float span = width - k * seam, offset = seam + k * span * .5f;
                V center{0, (i + .5f) * step, 0}, dim{h.x * 2 - .035f, step - .036f, h.z * 2 - .035f};
                center[side ? 2 : 0] = offset;
                dim[side ? 2 : 0] = span - .035f;
                brick(stone, center, dim);
            }
        }
        if (house) {
            for (int i = 0; i < 5; ++i)
                brick(m.center.z < B::castle.z ? DarkBlue : Red, {0, height + .46f + i * .86f, 0},
                      {h.x * 2 + 1, .88f, h.z * 2 + 1 - 2.48f * i});
            for (float k : {-1.f, 1.f}) {
                brick(Ink, {0, 1.95f, k * h.z}, {2.7f, 3.9f, .16f});
                for (float x : {-4.f, 4.f}) {
                    brick(Glass, {x, 3.6f, k * h.z}, {1.9f, 2.1f, .16f});
                    brick(Sun, {x, 3.6f, k * (h.z + .1f)}, {.15f, 2.1f, .12f});
                }
                for (float z : {-3.f, 0.f, 3.f})
                    brick(Glass, {k * h.x, 3.7f, z}, {.16f, 2.f, 1.42f});
            }
            continue;
        }
        brick(tower || gate ? Sun : Steel, up * (height - .32f), {h.x * 2 + .27f, .23f, h.z * 2 + .27f});
        brick(Ivory, up * (height + .14f), {h.x * 2 + .45f, .35f, h.z * 2 + .45f});
        auto merlon = [&](float x, float z) {
            brick(Alloy, {x, height + .97f, z}, {1.57f, 1.35f, 1.57f});
            cyl(Ivory, {x, height + 1.76f, z}, .84f, .24f);
        };
        if (!tower) {
            int n = gate ? 4 : 2;
            for (int i = 0; i < n; ++i) {
                float t = (i + .5f) / n * 2 - 1;
                merlon(side ? 0 : t * h.x, side ? t * h.z : 0);
            }
            if (gate) {
                brick(DarkBlue, {0, 1.65f, h.z + .1f}, {8, 2.6f, .22f});
                for (int j = -1; j <= 1; ++j)
                    box(Sun, {j * 2.1f, 1.7f, h.z + .28f}, {1.03f, 1.03f, .21f}, {0, 0, 45});
            }
            continue;
        }
        for (float k : {-1.f, 1.f}) {
            int n = m.kind == B::Keep ? 6 : 4;
            for (int i = 0; i < n; ++i)
                merlon((2.f * i / (n - 1) - 1) * (h.x - .73f), k * (h.z - .73f));
            for (int i = 1; i < n - 1; ++i)
                merlon(k * (h.x - .73f), (2.f * i / (n - 1) - 1) * (h.z - .73f));
            for (float a : {-1.f, 1.f}) {
                brick(Ink, {a * h.x * .61f, height - 4, k * h.z}, {.65f, 2.42f, .15f});
                brick(Ink, {k * h.x, height - 4, a * h.z * .59f}, {.15f, 2.42f, .65f});
            }
            brick(Red, {0, height - 3.9f, k * (h.z + .13f)}, {2.61f, 6.3f, .23f});
            box(Sun, {0, height - 4, k * (h.z + .29f)}, {1.36f, 1.36f, .18f}, {0, 0, 45});
        }
        if (m.kind == B::Keep) {
            brick(Ink, {0, 3.7f, h.z + .12f}, {7, 7.4f, .28f});
            for (int i = -3; i <= 3; ++i)
                brick(Orange, {i * .84f, 3.3f, h.z + .29f}, {.78f, 6.6f, .13f});
            for (float k : {-1.f, 1.f}) {
                brick(Steel, {k * 1.56f, 3.9f, h.z + .4f}, {2.84f, .38f, .15f});
                box(Sun, {k * .42f, 3.1f, h.z + .57f}, {.42f, .42f, .32f});
            }
            for (int i = 0; i < 7; ++i)
                brick(DarkBlue, up * (height + .68f + i * 1.1f), {13.f - 1.62f * i, 1.15f, 10.f - 1.19f * i});
            height += 7;
        }
        cyl(Ink, up * (height + 2.9f), .22f, 5.8f);
        cyl(Sun, up * (height + 5.92f), .51f, .45f);
        for (int i = 0; i < 7; ++i)
            brick(i == 0 ? Sun : Red, {.33f + i * .59f, height + 4.45f, .28f * sinf(.09f * w.frame + i * .68f)},
                  {.63f, 2.25f - .1f * i, .25f});
    }
    const auto camera = y.view(w);
#include "block_raid_draw.inl"
#include "block_traffic_draw.inl"
    auto drawTrooper=[&](const B::Guard& g,int duty){
        bool escort=duty==1,police=duty==2,hunter=duty==3,pirate=duty==4||duty==5;
        if(g.hp<=0)return;
        if(dot(g.feet+up*1.5f-camera.eye,camera.forward)<1.2f)return;
        float step = sinf(g.phase), bob = fabsf(step) * .08f;
        static constexpr int uniforms[] = {Red, Plum, Orange, Blue, Leaf, DarkBlue, Steel, Ink};
        int uniform = g.hurt ? Bright : pirate?(duty==5?Plum:Red):hunter?Earth:police?Blue:escort?DarkBlue:uniforms[g.role];
        auto body = B::guardPose(g);
        frame = body;
        for (float k : {-1.f, 1.f}) {
            box(DarkBlue, {.27f * k, .61f, k * step * .16f}, {.47f, .97f, .51f}, {-k * step * 23, 0, 0});
            box(Ink, {.27f * k, .2f + .12f * std::max(k * step, 0.f), k * step * .31f - .1f},
                {.49f, .4f, .79f});
            box(uniform, {k * .71f, 1.86f + bob, 0}, {.42f, .47f, .68f});
            box(Steel, {k * .67f, 1.58f + bob, -.29f}, {.36f, .45f, .77f}, {-21, 0, 0});
            box(Ink, {k * .64f, 1.49f + bob, -.69f}, {.39f, .42f, .42f});
        }
        box(uniform, {0, 1.53f + bob, 0}, {1.07f, 1.16f, .74f});
        box(Ink, {0, 1.12f + bob, 0}, {1.13f, .22f, .77f});
        box(Sun, {0, 1.7f + bob, -.387f}, {.4f, .4f, .08f}, {0, 0, 45});
        if(g.armor.tier){
            int tone=g.armor.charge<=0?Grey:g.armor.tier==1?Orange:g.armor.tier==2?Ivory:g.armor.tier==3?Sun:Glow;
            box(Ink,{0,1.60f+bob,-.42f},{.97f,.69f,.15f});
            for(float sign:{-1.f,1.f})box(tone,{sign*.42f,1.73f+bob,-.48f},{.19f,.67f,.1f});
            for(int j=0;j<g.armor.tier;++j)box(tone,{(j-(g.armor.tier-1)*.5f)*.144f,1.62f+bob,-.51f},{.093f,.20f,.06f});
        }
        box(Steel, {0, 2.43f + bob, 0}, {1.06f, .84f, .94f});
        box(Ink, {0, 2.41f + bob, -.49f}, {1.05f, .34f, .13f});
        for (float k : {-1.f, 1.f})
            box(g.alert ? Hot : Amber, {k * .24f, 2.43f + bob, -.57f}, {.21f, .11f, .065f});
        box(uniform, {0, 2.83f + bob, 0}, {1.15f, .21f, 1.01f});
        if(pirate){
            box(Ink,{0,2.92f,0},{1.54f,.16f,1.41f});
            box(Ink,{0,3.085f,.04f},{1.06f,.32f,1.04f});
            box(duty==5?Sun:Red,{0,3.03f,-.48f},{1.22f,.13f,.14f});
            box(Ivory,{0,3.1f,-.576f},one*.22f,{0,0,45});
            box(Ink,{.24f,2.49f,-.61f},{.39f,.36f,.13f});
            box(Bark,{.09f,2.64f,-.59f},{.86f,.085f,.09f},{0,0,-24});
            box(Sun,{-.56f,2.19f,-.25f},{.14f,.26f,.17f});
            box(Red,{-.18f,1.16f,0},{1.01f,.14f,.86f});
            if(duty==5){
                for(float side:{-1.f,1.f})box(Sun,{side*.73f,2.13f,0},{.48f,.16f,.83f});
                box(Ivory,{-.63f,3.24f,.04f},{.14f,.97f,.32f},{0,0,34});
            }
        }
        if(hunter){
            box(Bark,{0,2.85f,0},{1.62f,.14f,1.42f});
            box(Earth,{0,3.04f,0},{1.06f,.27f,.94f});
            box(Orange,{0,2.96f,0},{1.09f,.11f,.98f});
            box(Plum,{0,2.18f,-.54f},{1.03f,.28f,.17f});
            for(float side:{-1.f,1.f}){
                box(Sun,{side*.25f,2.43f,-.6f},{.25f,.09f,.055f});
                box(Bark,{side*.67f,1.51f,.09f},{.34f,.93f,.19f},{0,0,side*12});
                box(Orange,{side*.73f,1.91f,-.37f},{.31f,.16f,.05f});
            }
            box(Plum,{.41f,1.85f,.62f},{.35f,.97f,.11f},{-23,0,-20});
        }
        if(police){
            box(DarkBlue,{0,2.75f,-.49f},{1.14f,.12f,.5f});
            box(Sun,{0,2.84f,-.62f},{.23f,.23f,.06f},{0,0,45});
            box(DarkBlue,{0,1.64f,.39f},{1.05f,.6f,.06f});
            for(float side:{-1.f,1.f}){
                box(White,{side*.72f,1.92f,-.355f},{.4f,.12f,.08f});
                box(side<0?Hot:Glow,{side*.62f,2.13f,0},{.2f,.16f,.31f});
                box(White,{side*.28f,1.69f,.441f},{.35f,.12f,.07f});
            }
        }
        if(escort){
            box(g.alert?Hot:Mint,{0,2.85f,-.51f},{.43f,.17f,.09f});
            for(float s:{-1.f,1.f})box(Mint,{s*.77f,1.84f,-.35f},{.29f,.14f,.05f});
        }
        if (g.role >= B::Runner) {
            int stripe = g.role == B::Runner ? Bright : g.role == B::Rocketeer ? Hot : Amber;
            for (float k : {-1.f, 1.f})
                box(stripe, {k * .62f, 2.f, -.19f}, {.38f, .115f, .57f});
            int marks = g.role == B::Triple ? 3 : g.role == B::FiveShot ? 5 : 1;
            for (int j = 0; j < marks; ++j)
                box(stripe, {(j - (marks - 1) * .5f) * .147f, 2.83f, -.518f}, {.075f, .174f, .04f});
            if (g.role == B::Sharpshooter) box(Glow, {.24f, 2.43f, -.627f}, {.3f, .28f, .15f});
        }
        if (g.rifle) {
            frame = body * M::pose({.48f, 1.61f + bob, -.75f}, {});
            weapon(B::guardGun(g), g.muzzle > 0);
        } else {
            if(!hunter)box(Sun, {0, 3.01f + bob, 0}, {.23f, .31f, .86f});
            float swing = g.breach > 17     ? -92.f
                          : g.windup        ? g.windup * 4.f
                          : g.cooldown > 36 ? -85.f * (g.cooldown - 36) / 10
                                            : -23.f;
            frame = body * M::pose({.75f, 1.53f + bob, -.8f}, Q::euler({swing, 0, -16}));
            box(Sun, {0, .21f, 0}, {.82f, .15f, .24f});
            box(pirate&&g.windup?Hot:Alloy, {0, 1.14f, 0}, {.34f, 1.76f, .15f});
            box(Bright, {0, 2.06f, 0}, {.2f, .2f, .15f}, {0, 0, 45});
        }
        if(pirate&&g.windup&&g.foe==w.local){
            frame=M::pose(g.feet+up*(4.18f+.12f*sinf(w.frame*.5f)),Q::axis(up,w.yaw*rad));
            box(Hot,{0,.32f,0},{.18f,.49f,.18f});
            box(Sun,{0,-.1f,0},one*.19f);
        }
        if (g.alert && (!g.shout||g.hp<g.maxHp||g.armor.charge<1) && (g.feet - w.player.feet).sq() < 45 * 45) {
            frame = M::pose(g.feet + up * 3.58f, Q::axis(up, w.yaw * rad));
            prim(4, Ink, {}, {1.84f, .17f, .06f});
            if(g.armor.tier&&g.armor.charge>0){
                prim(4,Ink,{0,.16f,0},{1.84f,.135f,.06f});
                prim(4,Glow,{-.87f*(1-g.armor.charge),.16f,.04f},{1.74f*g.armor.charge,.083f,.04f});
            }
            prim(4, Hot, {-.87f * (1 - g.hp / g.maxHp), 0, .04f}, {1.74f * g.hp / g.maxHp, .105f, .04f});
        }
    };
    for(const auto& g:y.guards)drawTrooper(g,false);
    for(const auto& [id,g]:y.townsfolk)
        if((g.job==B::Escort||B::officer(g)||g.job==B::Hunter||g.job==B::Pirate)&&!w.state.yes("space")&&(g.feet-w.player.feet).sq()<94*94&&fabsf(g.feet.y-w.player.feet.y)<25)
            drawTrooper(g,g.job==B::Pirate?(g.persona?4:5):g.job==B::Hunter?3:B::officer(g)?2:1);
    frame = {};
#include "block_sights.inl"
    for(const auto& r:y.rounds){
        bool rocket=r.kind==B::Bazooka;
        V p=r.p,d=r.v.unit();
        float size=rocket?.54f:r.enemy?.265f:.18f;
        float tail=rocket?1.3f:.68f,nose=.38f;
        // A player round starts at the character, behind the visible muzzle.
        // Clip the near segment and blend its tracer onto the simulated path.
        // Collision, damage, gravity and enemy tracers still use r.p and r.v.
        if(!r.enemy&&r.mount<0&&(y.firstPerson||y.zoom>.52f)){
            float z=dot(p-camera.eye,camera.forward);
            V from=(r.kind==y.gun&&barrelExit.sq()>0)?barrelExit:camera.eye+camera.forward;
            float travel=z-dot(from-camera.eye,camera.forward);
            if(travel<=.045f)continue;
            float blend=smooth(travel/(rocket?5.f:3.5f));
            V visual=from+d*(travel/std::max(.5f,dot(camera.forward,d)));
            p=mix(visual,r.p,blend);
            float scale=std::min(1.f,z*tanf(camera.fov*rad*.5f)*.062f/size);
            size*=scale;nose*=scale;
            tail=std::min(tail,travel*.85f);
            d=mix((p-from).unit(),d,blend).unit();
        }
        box(r.enemy?Hot:Amber,p,one*size,{0,w.frame*14.f,0});
        if(rocket)box(Ink,p+d*nose,one*(.78f*size));
        cord(r.enemy?Hot:Bright,p,p-d*tail,size*.33f);
    }
#include "block_impact_draw.inl"
    if(hipView||y.onShuttle())return;
    // At point-blank range the helmet would fill the entire sight line.
    V baseFeet = y.onTop(w.player, y.standingBlock) ? y.parts[y.standingBlock].visualPoint(w.player.feet) : w.player.feet;
    V fromHead = camera.eye - baseFeet - up * (2.15f - y.stanceDrop());
    if(y.firstPerson&&!seated&&y.zoom<=.52f){
        M eye{camera.horizontal,camera.vertical,-camera.forward,camera.eye};
        float bob=sinf(y.walk*2)*y.runBlend*.009f;
        float punch=y.handDrive(1),strike=sinf(pi*y.batFrames/25.f);
        float swing=sinf(pi*y.swing/23.f);
        for(float side:{-1.f,1.f}){
            float motion=y.handDrive(side)+(side>0?strike+swing:0);
            float guard=y.pairedHands()?sat(y.combo*.16f):0.f;
            float recoil=guard*y.handDrive(-side);
            float angle=w.frame*.105f+(side>0?pi:0);
            V fist{side*(.50f-.365f*motion+.046f*recoil),-.43f+bob+.287f*motion+.044f*guard-.043f*recoil,
                   -.85f-.51f*motion+.14f*recoil};
            V rot{16.f-34*strike+22*swing-16*motion,side*16.f*motion,side*(10.f-25*motion)};
            if(B::toolGroup(y.item())>=0&&!carrying&&!paddling&&!y.swimming){
                if(side>0){
                    float arc=sinf(pi*motion);
                    fist={.5f-.30f*motion,-.44f+bob+.105f*motion+.085f*arc,-.88f-.31f*motion};
                    rot={10.f-12.f*motion,6.f+7.f*motion,6.f-12.f*motion};
                }else fist+=V{-.055f,.042f,.084f}*punch;
            }
            // Opposite shoulder rotation pulls the trailing fist out of view
            // as the leading forearm follows an inward arc across the ribs.
            float drive=y.runBlend*(1-.86f*guard)*(1-sat(motion))*(1-sat(2*y.zoom));
            if(!carrying&&!paddling&&!y.swimming&&drive>.001f){
                float step=side*sinf(y.walk-.27f),lift=side*cosf(y.walk-.27f);
                float reach=.5f+.5f*step;
                float strength=drive*(.57f+.43f*y.sprintBlend);
                fist+=V{side*(.19f-.37f*reach),.086f*step+.06f*lift-.05f,-.275f*step+.069f*lift}*strength;
                rot+=V{7+4*lift-14*step,side*(9+22*reach),side*(7+20*reach)}*strength;
            }
            if(y.swimming&&!carrying){
                fist={side*(.43f+.28f*fabsf(sinf(angle))),-.36f-.28f*sinf(angle),-.86f-.43f*cosf(angle)};
                rot={13+30*sinf(angle),side*12,side*25};
            }
            // The vertical field of view is fixed. Move the wrists inwards
            // together with the view model on narrow screens.
            float portrait=smooth((1.04f-aspect)/.63f);
            fist.x*=1-.56f*portrait;
            fist.z-=.17f*portrait;
            fist.y-=.03f*portrait;
            frame=eye*M::pose(fist,Q::euler(rot),one*(1-.52f*portrait));
            box(DarkBlue,{0,-.06f,.39f},{.267f,.282f,.56f});
            box(Orange,{0,0,.165f},{.295f,.31f,.092f});
            box(Ink,{},{.31f,.308f,.27f});
            box(Steel,{-side*.125f,.046f,-.027f},{.122f,.171f,.175f});
            if(side<0||carrying||paddling||resourceModel(y.item(),punch))continue;
            if(y.item()==B::Apple){box(Red,{0,.14f,-.22f},{.29f,.3f,.29f});box(Pine,{.06f,.31f,-.22f},{.16f,.07f,.09f});}
            else if(y.placing()){
                int k=y.item();
                if(B::smallWood(k))terrainBox(B::Voyage::Wood,{0,.14f,-.24f},{.24f,.31f,.24f},true);
                else if(B::ramp(k)){frame=frame*M::pose({0,.12f,-.16f},{},one*.079f);incline(Steel,B::catalog[k].h,false);}
                else if(B::natural(k)&&k<=B::SnowCube){
                    frame=frame*M::pose({0,.145f,-.24f},{},one*.18f);terrainBox(B::terrainType(k),{},one*2,true);
                }
                else box(B::natural(k)?ores[k-B::TurfCube]:y.hammerPaint(),{0,.145f,-.24f},{.36f,.36f,.36f});
            }else if(y.item()==B::RepairKit||y.item()==B::Hammer||y.item()==B::Bat||y.item()==B::Joiner){
                cyl(Orange,{0,.21f,0},.135f,.73f);
                if(y.item()==B::RepairKit||y.item()==B::Hammer)box(Steel,{0,.62f,0},{.28f,.216f,.474f});
                if(y.item()==B::Bat)cyl(Ivory,{0,.83f,0},.226f,.78f);
                if(y.item()==B::Joiner)cyl(Alloy,{0,.706f,0},.09f,.36f);
            }
        }
        return;
    }
    if (y.mountAiming() || y.zoom > .52f ||
        (!seated && (fromHead.sq() < 1.85f || (fromHead.sq() < 8.f && dot(fromHead, camera.horizontal) < .71f))))
        return;
