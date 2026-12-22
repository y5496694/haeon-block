if (w.yard) {
    const auto gold = RGB(255, 196, 56), white = RGB(249, 251, 252), cyan = RGB(78, 244, 214),
               navy = RGB(16, 33, 52), slate = RGB(40, 62, 81), dim = RGB(183, 203, 217),
               orange = RGB(255, 117, 54);
    auto num = [](float v) { return std::to_string(int(roundf(v))); };
    auto bar = [&](float a, float y, float width, float value, COLORREF color) {
        block(a, y, a + width, y + 7, slate);
        if (value > 0) block(a, y, a + width * sat(value), y + 7, color);
    };
    auto panel = [&](float l, float top, float r, float b, COLORREF accent) {
        block(l, top, r, b, navy);
        block(l, top, l + 4, b, accent);
    };
    using B = BlockYard;
    auto& y = *w.yard;
    if(y.inScene()){
#include "block_voyage_hud.inl"
    }else if(!s.integer("storyScene")&&!y.dragon.phase){
    const bool seated = !s.str("driver").empty(), wire = s.str("tool") == "wire", hold = y.grip >= 0;
    auto fixed = [](double v, int n) {
        char buf[32];
        std::snprintf(buf, sizeof(buf), "%.*f", n, double(v));
        return string(buf);
    };
    auto batteryPercent=[&](double n){return fixed(float(n),1)+"%";};
    if(s.yes("meterVisible")&&!y.palette&&!y.bagOpen){
        panel(W-272,24,W-22,96,cyan);
        text(W-253,37,"배터리",17,white);text(W-41,36,batteryPercent(s.num("meterCharge")),18,cyan,2);
        bar(W-253,73,211,s.num("meterCharge")*.01f,cyan);
    }
    float wireY = W < 1190 ? 184.f : s.integer("warning") ? 84.f : 37.f;
    if (w.messageUntil > w.frame && !w.message.empty() && !w.paused && !y.palette && y.zoom < .1f) {
        float span = std::min(300.f, 36.f + float(w.message.size()) * 3.5f);
        if (wire)
            text(mid, wireY + 61, w.message, 17, gold, 1, false, true);
        else {
            panel(mid - span, 148, mid + span, 190, gold);
            text(mid, 156, w.message, 18, white, 1);
        }
    }
    float raidPanelRight = std::max(258.f,22.f+132.f/scale);
    if(!w.paused&&!y.palette&&!y.bagOpen){
        if(!y.bigMap&&!y.quests.open&&s.integer("bounty")>0&&s.yes("voyage")&&!s.yes("space")){
            int rank=s.integer("policeStars");
            float top=s.yes("meterVisible")?111.f:27.f;
            auto accent=rank?orange:s.yes("policeCaution")?gold:cyan;
            auto hunters=s.str("hunterStatus");
            panel(W-260,top,W-22,top+(hunters.empty()?66:92),accent);
            if(!hunters.empty())text(W-243,top+61,hunters,15,orange);
            string title=rank?"★ ×"+num(rank)+"   경찰 레이드":"현상금   "+std::to_string(s.integer("bounty"));
            text(W-243,top+7,title,18,accent);
            text(W-243,top+36,s.str("policeStatus"),15,white);
            if(rank)text(W-36,top+36,std::to_string(s.integer("bounty")),15,gold,2);
        }
        if(y.raidWave){
            panel(22,229,raidPanelRight,310,red);
            text(36,240,"★ ×"+num(y.raidWave)+"    병정 레이드",19,gold);
            text(36,275,(scale<.59f?"남은 적 ":"남은 병정 ")+num(s.num("soldiers")+y.raidReserve),16,white);
            text(raidPanelRight-14,275,"처치 "+num(y.raidKills),16,white,2);
        }
        if(s.yes("raidNearby")&&!y.raidReport&&!seated&&!hold&&!y.bigMap&&y.zoom<.1f&&(s.yes("canRaid")||!y.raidWave))
            text(mid,93,!s.yes("canRaid")?"황금별에 가까이 가세요":y.raidWave?"E    레이드 종료":"E    병정 레이드 시작",19,gold,1,false,true);
        if(!s.str("pickup").empty())text(mid,116,s.str("pickup"),18,cyan,1,false,true);
        if(s.num("mining")>0)bar(mid-71,475,142,s.num("mining"),gold);
    }
    if (!s.str("driveMode").empty() && !s.yes("jetFlight") && !w.paused && !y.bigMap && !y.bagOpen && !y.palette) {
        int level = s.integer("driveAccent");
        auto ink = level == 3 ? dim : level == 2 ? RGB(255,132,93) : level == 1 ? gold : cyan;
        float half = std::max(182.f, 107.f / scale);
        float top = W < 2 * (half + 285) ? 102.f : 22.f;
        float left = mid-half, edge = mid+half;
        panel(left,top,edge,top+70,ink);
        text(mid-64,top+7,num(s.num("speed")*3.6f),34,white,2);
        text(mid-58,top+23,"km/h",15,dim);
        block(mid+9,top+10,mid+11,top+51,slate);
        text(mid+24,top+5,s.str("driveStatus"),19,ink);
        text(mid+24,top+30,s.str("driveExtra"),15,dim);
        bar(left+15,top+56,edge-left-30,s.num("driveLoad"),ink);
    }
    if(s.yes("jetFlight")&&!w.paused&&!y.bigMap&&!y.bagOpen&&!y.palette){
        bool space=s.yes("space"),locked=s.integer("route",-1)>=0;
        auto courseColor=locked?RGB(81,255,153):cyan;
        // Match the HUD font's ten-pixel minimum on low resolution displays.
        float readoutWidth=std::max(254.f,164.f/scale);
        panel(mid-readoutWidth,22,mid+readoutWidth,space?120:92,courseColor);
        text(mid,30,s.str("flightLabel"),17,courseColor,1);
        string height=s.num("altitude")>=10000?B::distanceReadout(s.num("altitude")):num(s.num("altitude"))+" m";
        text(mid,57,"고도 "+height+"    "+num(s.num("flightSpeed"))+" m/s    기수 "+num(s.num("jetPitch"))+"°    연료 "+fixed(s.num("reactorFuel"),1),17,white,1);
        if(space){
            text(mid,89,s.str("navTargets"),15,dim,1);
            if(!s.str("dockLabel").empty()){
                panel(mid-readoutWidth,124,mid+readoutWidth,156,cyan);
                text(mid,129,s.str("dockLabel"),16,cyan,1);
            }
            if(!y.mountAiming()){
                for(float d:{-1.f,1.f}){
                    block(mid+std::min(5*d,11*d),404,mid+std::max(5*d,11*d),406,white);
                    block(mid-1,405+std::min(5*d,11*d),mid+1,405+std::max(5*d,11*d),white);
                }
            }
            if(!s.str("navTitle").empty()){
                float infoWidth=std::max(219.f,124.f/scale);
                panel(mid-infoWidth,541,mid+infoWidth,locked?624:611,courseColor);
                text(mid,552,s.str("navTitle"),19,locked?courseColor:white,1);
                text(mid,581,s.str("navHint"),16,dim,1);
                if(locked)bar(mid-197,607,394,s.num("routeProgress"),courseColor);
            }
        }
    }
    if (!y.palette && !y.bigMap&&!y.bagOpen&&(!seated || y.mountAiming())) {
        auto tone = y.mountAiming() ? cyan : hold ? (s.yes("canFit") ? cyan : red) : wire ? gold : white;
        if (!y.armed() || y.zoom <= .52f || y.gun == B::Sniper) {
            block(mid - 2, 403, mid + 2, 407, tone);
            float gap = y.mountAiming() ? 13.f : y.crosshairGap(w.player);
            if (y.mountAiming()) {
                for (float d : {-1.f, 1.f}) {
                    block(mid + 30*d - 6, 404, mid + 30*d + 6, 406, cyan);
                    block(mid - 1, 405 + 30*d - 5, mid + 1, 405 + 30*d + 5, cyan);
                }
            }
            for (float a : {-1.f, 1.f}) {
                block(mid + a * gap - 3, 404, mid + a * gap + 3, 406, tone);
                block(mid - 1, 405 + a * gap - 3, mid + 1, 405 + a * gap + 3, tone);
            }
        }
        if (y.armed() && y.zoom > .1f && y.gun == B::Sniper) {
            float length = 175 * smooth(y.zoom);
            for (float side : {-1.f,1.f}) {
                block(mid+side*16,404,mid+side*(16+length),406,coal);
                block(mid-1,405+side*16,mid+1,405+side*(16+length),coal);
                for (int n=1; n<=4; ++n) {
                    float delta = side * (16 + length * n/5);
                    block(mid+delta-1,399,mid+delta+1,411,coal);
                    block(mid-6,405+delta-1,mid+6,405+delta+1,coal);
                }
            }
            block(mid-2,403,mid+2,407,red);
        }
        if(y.armed()&&y.loading&&!w.paused&&!y.quests.open&&!s.integer("storyScene")){
            text(mid,538,"재장전  "+s.str("reloadClock"),16,white,1,false,true);
            bar(mid-60,561,120,y.reloadProgress(),gold);
        }
        if (y.hitMark && !y.palette && !w.paused) {
            auto mark = y.hitShape();
            bool kill = y.hitKind == B::KillHit;
            auto color = y.hitKind == B::BlockHit ? white : RGB(255, 39, 49);
            // Four independent diagonal strokes leave the front sight unobscured.
            for (float dx : {-1.f, 1.f}) for (float dy : {-1.f, 1.f}) {
                auto point = [&](float r) -> POINT { return {x(mid + dx*r), x(405 + dy*r)}; };
                vector<POINT> stroke{point(mark.inner), point(mark.outer)};
                path(stroke, RGB(35, 20, 28), mark.width+2.4f);
                path(stroke, color, mark.width);
                if (kill) {
                    stroke[0] = point(mark.outer + 3);
                    stroke[1] = point(mark.outer + 6);
                    path(stroke, coal, mark.width);
                    path(stroke, white, mark.width*.62f);
                }
            }
        }
        if(y.armorFeedback&&!y.palette&&!w.paused) {
            panel(mid-94,336,mid+94,367,cyan);
            text(mid,341,s.str("armorHitText"),16,y.armorTargetLeft?cyan:gold,1);
        }
        if (!s.str("combatTarget").empty()) {
            float top = y.zoom > .1f ? 37.f : y.raidWave ? 91.f : 446.f;
            panel(mid-112,top,mid+112,top+44,cyan);
            text(mid,top+6,s.str("combatTarget")+"    "+num(100*s.num("combatHP"))+"%",17,white,1);
            bar(mid-102,top+32,204,s.num("combatHP"),gold);
        } else if (!seated && wire) {
            bool cut = y.wiring && y.wireAim >= 0;
            bool invalid = s.yes("wireLinked");
            auto label = [&](int i) { return string(y.parts[i].spec().label); };
            string prompt = !y.portAimed() ? (y.source < 0 ? "첫 번째 단자를 조준하세요"
                                                           : label(y.source) + "  →  다음 단자 선택")
                          : y.source < 0 ? label(y.aim) + "    ·    좌클릭 / E  시작"
                          : y.aim == y.source ? label(y.aim) + "    ·    같은 단자 선택 시 취소"
                          : s.yes("wireLinked") ? "이미 연결됨    ·    다른 단자를 선택하세요"
                          : label(y.source) + "  →  " + label(y.aim) + "    ·    좌클릭 / E  연결";
            bool cutOnly = cut && !y.portAimed() && y.source < 0;
            if (!cutOnly) text(mid, wireY, prompt, 20, invalid ? gold : white, 1, false, true);
            if (cut) {
                auto e = y.wires[y.wireAim];
                text(mid, wireY + (cutOnly ? 0 : 29), "우클릭  제거    ·    " + label(e.a) + "  ↔  " + label(e.b), 19, gold, 1, false, true);
            }
        } else if (!seated && y.wireAim >= 0) {
            text(mid, wireY, "전선   ·   E / Delete   분리", 19, gold, 1, false, true);
        } else if ((!s.yes("linePanel")||s.num("mining")>0) && !seated && (!hold || y.building) && !s.str("target").empty() && (!y.voyage.aimType||s.num("mining")>0)) {
            bool battery = y.live(y.aim) && y.parts[y.aim].type == B::Battery;
            string info = s.str("target");
            if(s.yes("benchAim"))info+="   우클릭";
            if (s.yes("opening")) info += s.yes("opened") ? "   E 닫기" : "   E 열기";

            info += "    내구도 " + num((1-s.num("mining"))*100) + "%";
            if (!battery && s.num("load") > 0) info += "    하중 " + num(s.num("load") * 100) + "%";
            if (s.yes("fusion") || s.yes("uranium"))
                info += "    우라늄 " + fixed(s.num("fuel"),1) + (s.yes("fusion") ? " / 120    E 충전" : "");
            else if (s.num("fuel") > 0) info += "    연료 " + num(s.num("fuel"));
            float halfWidth = s.yes("opening") ? 210.f : battery ? 170.f : s.num("fuel") > 0 ? 200.f : 154.f;
            bool supply = s.num("targetRated") > 0;
            bool support = s.num("targetSupport") > 0;
            if (supply) halfWidth = s.yes("fusion") ? 286.f : 218.f;
            if (s.yes("uranium")) halfWidth = 210.f;
            block(mid - halfWidth, 438, mid + halfWidth, supply || support ? 503 : 472, navy);
            if (supply)
                text(mid, 472,
                     "현재 " + fixed(s.num("targetOutput"), 2) + "     정격 " + fixed(s.num("targetRated"), 2) +
                         " %/s",
                     17, cyan, 1);
            if (support) text(mid, 472, "차체 지지 질량  " + fixed(s.num("targetSupport"), 1), 16, cyan, 1);
            text(mid, 444, info, 16, white, 1);
        }
    }
    if (!w.paused && !y.palette && !y.bagOpen && !y.bigMap && !y.quests.open) {
        for (const auto& arc : s.at("damageArcs").items()) {
            float angle = (arc[0].f() + w.yaw) * rad;
            float radius = arc[1].f(), span = arc[2].f() * rad, width = arc[3].f();
            float strength = arc[4].f();
            if (strength < .07f) continue;
            auto point = [&](float a, float r) -> POINT {
                return {x(mid + sinf(angle+a)*r), x(405 - cosf(angle+a)*r)};
            };
            vector<POINT> curve;
            curve.reserve(17);
            for (int i = -8; i <= 8; ++i) curve.push_back(point(span*i/8, radius));
            auto ink = RGB(172+int(83*strength), 42+int(24*strength), 42);
            path(curve,RGB(62,19,25),width+3);
            path(curve,ink,width);
            if (strength > .32f) {
                float spread = std::min(span*.64f,.106f);
                vector<POINT> pointer{point(-spread,radius+9),point(0,radius+17),point(spread,radius+9)};
                path(pointer,RGB(71,22,19),6);
                path(pointer,strength>.7f?RGB(255,241,211):ink,3.5f);
            }
        }
        if (y.painTicks > 0) {
            float offset = s.yes("swim") ? 222.f : y.voyage.active && !seated ? 94.f : 0.f;
            string label = s.str("damageCause");
            if (!label.empty()) label += "  ";
            text(mid-offset,620-16.f*(1-y.pain()),label+"−"+num(std::max(1.f,s.num("loss"))),
                 20,RGB(255,122,98),1,false,true);
        }
    }
    constexpr COLORREF colors[] = {RGB(248, 68, 49),   RGB(255, 185, 45),  RGB(41, 213, 178), RGB(64, 147, 254),
                                   RGB(255, 239, 208), RGB(128, 156, 179), RGB(176, 126, 237)};
    auto icon = [&](int type, float cx, float cy, float factor = 1.f, int tint = -1) {
        auto r = [&](float l, float t, float a, float b, COLORREF color, float skew = 0.f) {
            block(cx + l * factor, cy + t * factor, cx + a * factor, cy + b * factor, color, skew * factor);
        };
        COLORREF paint = tint >= 0 ? colors[tint] : type < B::Count ? colors[B::catalog[type].paint] : gold;
        if (type == B::Hammer || type == B::Bat) {
            r(-9, -9, -4, 15, orange, 11);
            r(-10, 6, -3, 15, white, 4);
            if (type == B::Hammer) {
                r(-8, -14, 17, -4, colors[5], 4);
                r(9, -14, 14, -4, gold, 4);
            } else {
                r(-2, -17, 8, 0, colors[4], 8);
                r(3, -14, 13, -10, colors[0], 2);
            }
        } else if (type == B::Joiner) {
            r(-12,0,-3,15,colors[5]);
            r(-17,11,0,16,orange);
            r(-19,-13,4,1,orange);
            r(-19,-10,-14,-3,cyan);
            r(4,-10,11,-3,colors[5]);
            r(11,-8,23,-5,white);
        } else if (type == B::Fusion) {
            r(-15,-14,15,14,navy);
            r(-17,-16,17,-10,paint);
            r(-17,10,17,16,paint);
            r(-14,-9,-11,9,dim);
            r(11,-9,14,9,dim);
            r(-9,-2,9,2,cyan,10);
            r(-9,-2,9,2,cyan,-10);
            r(-4,-4,4,4,white);
        } else if (type == B::Uranium) {
            r(-11,-14,11,15,paint);
            r(-12,-14,12,-10,white);
            r(-12,11,12,15,white);
            r(-6,-18,6,-14,coal);
            r(-8,-8,8,9,RGB(167,245,78));
            r(-3,-6,3,-2,coal);
            r(-6,2,-2,6,coal);
            r(2,2,6,6,coal);
        } else if (B::opening(type)) {
            r(-16,-17,16,17,paint);
            r(-12,-13,12,13,navy);
            r(-1,-13,1,13,white);
            if (type==B::Pane) r(-12,-2,12,2,white);
            else r(4,1,8,5,gold);
        } else if (type == B::MachineGun) {
            r(-18,9,10,15,paint);
            r(-11,-2,4,10,colors[5]);
            r(-18,-12,7,0,paint);
            r(6,-10,22,-4,white);
            r(18,-11,22,-3,orange);
            r(-12,-6,-4,4,navy);
            r(-16,-16,-5,-12,white);
        } else if (B::floorKind(type)) {
            const auto& spec = B::catalog[type];
            float w = 5.f + spec.w * 2.2f, d = 3.f + spec.d * .95f;
            float lip = spec.h > 1 ? 8.f : 4.f;
            r(-w, d-3, w, d+lip-3, navy);
            r(-w, -d-3, w, d-3, paint);
            for (int j = 0; j < std::min(4,spec.w); ++j)
                for (int k=0; k<std::min(3,spec.d); ++k) {
                    float px = w*((2.f*j+1)/std::min(4,spec.w)-1);
                    float py = d*((2.f*k+1)/std::min(3,spec.d)-1)-3;
                    r(px-1.65f,py-1.4f,px+1.65f,py+1.4f,white);
                }
            r(-w,d+lip-4,w,d+lip-2,cyan);
        } else if (B::wallKind(type)) {
            float halfW = 9.f + B::catalog[type].w * 1.6f, halfH = 4.f + B::catalog[type].h * 1.9f;
            r(-halfW,-halfH,halfW,halfH,paint);
            r(-halfW,-1,halfW,1,navy);
            r(-1,-halfH,1,-1,navy);
            r(-halfW*.5f,1,-halfW*.5f+2,halfH,navy);
            r(halfW*.5f,1,halfW*.5f+2,halfH,navy);
        } else if (type == B::Wheels || type == B::Boat || type == B::Skids) {
            r(-17, -7, 16, 6, paint);
            r(-15, -10, -2, -7, white);
            r(-9, -14, 7, -7, colors[5], 3);
            r(-5, -13, 5, -9, cyan);
            if (type == B::Wheels)
                for (int k : {-1, 1}) {
                    r(k * 11 - 5, 2, k * 11 + 5, 12, coal);
                    r(k * 11 - 2, 5, k * 11 + 2, 9, white);
                }
            else if (type == B::Boat) {
                r(-12, 6, 13, 10, white, 4);
                r(-18, 12, 18, 14, cyan);
            } else {
                r(-15, 10, 15, 13, white);
                r(-12, -17, 14, -15, gold);
            }
        } else if (type == B::Propeller) {
            r(-20, -4, 20, 1, white, -4);
            r(-14, -14, -8, 13, orange, 22);
            r(-4, -6, 4, 3, cyan);
        } else if (type == B::Wire) {
            r(-15, -10, -11, 8, orange);
            r(-15, 5, 15, 9, orange);
            r(10, -10, 15, 8, orange);
            r(-18, -13, -8, -5, cyan);
            r(8, -13, 18, -5, cyan);
        } else if (type == B::Count + 5) {
            r(-17, -10, 17, -2, gold);
            r(-17, 5, 17, 13, colors[0]);
            r(-13, -15, -6, -9, gold);
            r(6, -15, 13, -9, gold);
        } else {
            float half = type == B::Post ? 8 : type == B::Pin ? 10 : 17;
            float h = type == B::Beam || type == B::Deck || type == B::Plate ? 7 : 12;
            r(-half, -h, half, h, paint);
            r(-half, h - 4, half, h, colors[5]);
            if (type == B::Battery || type == B::Generator || type == B::Rotor) {
                r(-13, -6, 13, 5, coal);
                for (int j = 0; j < 4; j++)
                    r(-11 + 6 * j, -4, -7 + 6 * j, 3, cyan);
            } else if (type == B::Solar) {
                r(-14, -8, 14, 7, navy);
                r(-14, -1, 14, 0, white);
                for (int k : {-1, 1})
                    r(k * 5, -8, k * 5 + 1, 7, white);
            } else if (type == B::Motor || type == B::Control) {
                for (int j = -1; j <= 1; j++)
                    r(-10, 4 * j - 5, 10, 4 * j - 3, navy);
            } else if (type == B::Fuel) {
                r(-8, -8, -4, 6, white, 12);
                r(4, -8, 8, 6, white, -12);
            } else
                for (int i = 0; i < (half > 11 ? 3 : 1); i++) {
                    float pos = half > 11 ? (i - 1) * 11.f : 0;
                    r(pos - 3, -h - 4, pos + 3, -h, paint);
                }
        }
    };
    auto gunIcon = [&](int k, float cx, float cy, float size) {
        auto r = [&](float l,float t,float a,float b,COLORREF color) {
            block(cx+l*size,cy+t*size,cx+a*size,cy+b*size,color);
        };
        COLORREF accent = k == B::Pistol ? white : k == B::Shotgun ? red : k == B::Bazooka ? cyan : gold;
        r(-9,0,-3,14,colors[5]);
        if (k != B::Pistol) {
            r(-23,-5,-10,4,colors[5]);
            r(-23,-7,-19,8,dim);
            r(2,0,8,10,colors[5]);
            r(10,-5,24,0,dim);
            if (k != B::Shotgun) r(-6,-12,6,-7,white);
        }
        r(-12,-7,13,2,accent);
        r(-8,-5,1,-2,navy);
        if (k == B::Sniper) {r(-12,-14,11,-8,cyan); r(18,-4,32,-1,white);}
        if (k == B::Shotgun) r(6,1,18,5,orange);
        if (k == B::Bazooka) r(12,-9,24,5,cyan);
    };
    auto itemBadge=[&](int k,float cx,float cy,float size){
        if(k==B::Workbench){
            for(float dx:{-12.f,6.f})block(cx+dx*size,cy,cx+(dx+6)*size,cy+13*size,RGB(164,102,62));
            block(cx-17*size,cy-8*size,cx+17*size,cy+1*size,gold);
            block(cx+1*size,cy-15*size,cx+13*size,cy-8*size,dim);return;
        }
        if(k==B::Apple){
            block(cx-11*size,cy-9*size,cx+11*size,cy+12*size,red);
            block(cx-8*size,cy-6*size,cx-3*size,cy-1*size,white);
            block(cx,cy-15*size,cx+10*size,cy-9*size,RGB(126,210,64));return;
        }
        if(k==B::RepairKit)k=B::Hammer;
        if(k==B::ScrewKit)k=B::Joiner;
        if(k==B::Club)k=B::Bat;
        if(k==B::WireKit)k=B::Wire;
        if(k>=B::RifleKit&&k<=B::SniperKit){gunIcon(k-B::RifleKit,cx,cy,size);return;}
        string art=B::sprite(k);
        if(!art.empty()){
            for(size_t i=0;i+4<art.size();i+=5){
                unsigned rgb=std::strtoul(B::pigments[art[i+4]-65],nullptr,16);
                float l=cx+2*size*(art[i]-74),t=cy+2*size*(art[i+1]-74);
                block(l,t,l+2*size*(art[i+2]-65),t+2*size*(art[i+3]-65),RGB(rgb>>16,rgb>>8,rgb));
            }
            return;
        }
        if(k==B::Gun){gunIcon(y.gun,cx,cy,size);return;}
        if(k==B::Hands){
            block(cx-13*size,cy-8*size,cx+13*size,cy+14*size,RGB(242,169,104));
            for(int i=0;i<4;++i)block(cx+(-13+i*7)*size,cy-13*size,cx+(-8+i*7)*size,cy,RGB(255,208,145));
        }else if(B::ramp(k)){
            for(int i=0;i<9;++i)block(cx+(i-4)*4*size,cy+(10-i*(1.2f+B::catalog[k].h*.28f))*size,cx+(i-3)*4*size,cy+12*size,i%3?dim:gold);
        }else if(B::natural(k)){
            static constexpr COLORREF shade[]={RGB(114,195,84),RGB(164,102,62),RGB(118,143,158),RGB(242,199,105),RGB(123,78,49),RGB(40,163,78),RGB(240,250,255),RGB(113,134,154),RGB(71,101,130),RGB(255,200,73),RGB(120,209,238),RGB(255,111,43)};
            block(cx-14*size,cy-12*size,cx+14*size,cy+14*size,shade[k-B::TurfCube]);
            block(cx-14*size,cy+7*size,cx+14*size,cy+14*size,k==B::TurfCube?RGB(144,89,50):slate);
        }else icon(k,cx,cy,size);
    };
    if(!y.palette&&y.zoom<.5f&&!y.bigMap&&!y.quests.open){
        if(!y.bagOpen){
            bool food=y.voyage.active&&!seated&&!y.aimThrow;
            float hpLeft=mid-(food?231.f:139.f);
            if(y.armor.tier){
                text(hpLeft,633,num(y.armor.tier)+"급",14,cyan,0,false,true);
                bar(hpLeft+34,639,200,y.armor.charge,y.armor.delay?gold:cyan);
                text(hpLeft+244,628,num(y.armor.display()),17,cyan,0,false,true);
            }
            text(hpLeft,654,"HP",16,white,0,false,true);
            bar(hpLeft+34,661,200,y.health/100,y.health<28?red:cyan);
            if (s.num("lossTail") > 0) {
                float edge = hpLeft + 34 + 2*y.health;
                block(edge,661,edge + 2*s.num("lossTail"),668,RGB(255,103,71));
            }
            text(hpLeft+244,650,num(y.health),19,white,0,false,true);
            if(food){
                text(mid+66,654,"포만감",16,white,0,false,true);
                bar(mid+123,661,78,y.fullness/100,y.fullness<20?red:gold);
                text(mid+242,652,num(y.fullness),18,white,2,false,true);
            }
            if(y.voyage.active&&!s.yes("jetFlight")){
                text(25,y.quests.folded?285:309,s.str("clockText")+(!s.str("waterInfo").empty()?"    "+s.str("waterInfo"):s.num("depth")>0?"    지하 "+num(s.num("depth"))+" m":s.yes("dusk")?"    밤":s.num("skyGlow")>.5f?(s.num("skyEast")>0?"    새벽":"    노을"):"    낮"),16,white,0,false,true);
                if(s.yes("swim")){
                    int p=s.integer("waterPressure");
                    bool low=s.yes("ascendNow");
                    string title=low?(p?"즉시 부상":"탈진 주의"):p?std::to_string(p/10)+"."+std::to_string(p%10)+" bar":"수영";
                    auto tint=low?red:p>=28?gold:cyan;
                    text(mid-91,601,title,16,tint,2,false,true);
                    bar(mid-80,608,190,s.num("breath")*.01f,tint);
                    text(mid+120,601,num(s.num("breath"))+"%",16,white,0,false,true);
                }
            }
            if(s.yes("linePanel")&&!seated&&!hold){
                auto accent=s.integer("lineLevel")==2?RGB(255,115,86):s.integer("lineLevel")?gold:cyan;
                block(mid-250,490,mid+250,562,navy);
                block(mid-250,490,mid-246,562,accent);
                text(mid-232,498,s.str("lineTitle"),16,white);
                text(mid+234,498,s.str("lineDetail"),16,accent,2);
                text(mid-232,527,s.str("lineHelp"),15,dim);
                if(s.yes("machineAim")&&!s.yes("linePreview"))
                    text(mid+234,527,string(s.yes("benchAim")?"우클릭 열기   ":"")+(s.yes("takeGoods")?"E 회수   Z 회전":"Z 회전"),14,white,2);
                if(!s.yes("linePreview"))bar(mid-232,551,466,s.num("lineProgress"),accent);
            }else if(s.str("decorAction").empty()&&!s.str("planIssue").empty()&&!seated&&!hold&&s.num("mining")<=0&&s.str("combatTarget").empty()){
                text(mid,510,s.str("planIssue"),18,RGB(255,145,106),1,false,true);
            }else if(!s.str("worldAction").empty()&&!seated&&!hold){
                float growth=s.num("cropGrowth",-1);
                auto ink=s.yes("cropPaused")?orange:growth>=0&&growth<1?cyan:gold;
                text(mid,510,s.str("worldAction"),18,ink,1,false,true);
                if(growth>=0)bar(mid-72,535,144,growth,ink);
            }
            if (!seated) {
                if (y.armed()) text(mid+368,618,s.str("gunName")+"   "+num(s.num("ammo"))+" / "+num(s.num("magazine")),16,white,2,false,true);
                else text(mid+367,654,s.str("mode"),16,white,2,false,true);
            }
            if(y.aimThrow)bar(mid+162,661,127,y.throwPower,gold);
        }
        for(int j=0;j<9;++j){
            int k=y.hot[j];bool on=j==y.activeSlot;
            float cx=mid+82*(j-4);
            block(cx-39,692,cx+39,782,on?gold:slate);
            block(cx-36,695,cx+36,779,on?RGB(40,67,89):navy);
            const int amount=y.voyage.active&&k>=0&&k<B::Count?y.stock[k]:0;
            if(amount<1000)text(cx-31,698,num(j+1),14,on?gold:dim);
            if(k==B::Hands)continue;
            itemBadge(k,cx,729,.94f);
            text(cx,752,y.slotLabel(k),13,white,1,false,false,69);
            if(k<B::Count){
                string quantity=amount>=100000000?"1억":amount>=10000?std::to_string(amount/10000)+"만":std::to_string(amount);
                text(cx+31,697,y.voyage.active?quantity:"∞",14,gold,2);
            }
        }
    }
    if(y.bagOpen){
        panel(mid-448,107,mid+448,641,cyan);
        if(y.voyage.active){
            text(mid-422,122,"인벤토리",22,white);
            const string balance=std::to_string(y.tale.coins);
            text(mid-422,158,(balance.size()<=6?"코인  ":"")+balance,15,gold);
        }else text(mid-422,133,y.shelf?"전체 부품    /    "+string(B::shelfNames[y.shelfGroup])+"   "+num(s.integer("shelfTotal")):"인벤토리",22,white);
        if(!y.shelf){
            block(mid-311,118,mid-176,184,slate);
            text(mid-243,126,y.armor.tier?s.str("armorLabel"):"방어구",15,cyan,1,false,false,128);
            text(mid-243,154,y.voyage.active?(y.armor.tier?"해제":"최고 등급 장착"):"등급 변경",14,white,1);
        }
        text(mid+409,141,"Tab    닫기",16,dim,2);
        if(y.voyage.active){
            block(mid-167,117,mid+312,191,slate);
            block(mid-149,134,mid-125,168,red);
            for(int i=0;i<3;++i)for(int j=0;j<2;++j)block(mid-145+j*10,138+i*10,mid-139+j*10,144+i*10,orange);
            text(mid-111,125,"블록 목걸이 조각   "+num(y.tale.total())+" / 300",17,white);
            text(mid+297,126,"마을  "+num(s.integer("townCount"))+"   ›",16,cyan,2);
            text(mid-111,155,s.str("shardList"),14,dim);
        }
        int columns=y.voyage.active?4:6;
        float sizeX=y.voyage.active?138:142;
        for(int j=0;j<y.pageSize();++j){
            int k=y.bagItem(y.bagPage*y.columns()+j);
            float cx=mid-426+(j%columns+.5f)*sizeX,top=201+(j/columns)*90;
            if(k<0){block(cx-66,top,cx+66,top+84,navy);continue;}
            block(cx-68,top,cx+68,top+84,k==(y.shelf?y.selection:y.hot[y.activeSlot])?RGB(52,89,114):slate);
            if(y.station==B::Chest&&y.voyage.active&&y.matchesChest(k))block(cx-67,top+3,cx-62,top+81,cyan);
            itemBadge(k,cx,top+28,1.04f);
            text(cx,top+54,k==B::Hands?"칸 비우기":B::itemLabel(k),15,white,1,false,false,126);
            if(y.voyage.active&&k<B::Count)text(cx+59,top+6,std::to_string(y.stock[k]),14,cyan,2);
        }
        if(y.voyage.active){
            block(mid+137,201,mid+423,556,navy);
            string heading=y.ring?"‹  화로    3 × 3":y.atBench?s.str("stationLabel"):"수작업   2 × 2";
            if(s.yes("colorPage"))heading="‹    "+B::itemLabel(B::Color0+y.blockColor)+"    ›";
            if(y.station==B::Chest){
                text(mid+211,211,heading,17,gold,1);
                block(mid+290,206,mid+414,245,slate);
                text(mid+352,215,s.str("chestSort")+"  ↕",15,cyan,1);
            }else text(mid+280,210,heading,18,gold,1);
            if(!y.atBench){
                int side=y.ring?3:2;
                for(int j=0;j<side*side;++j){
                    float gap=y.ring?56.f:80.f,r=gap*.5f-3;
                    float cx=mid+280+gap*(j%side-(side-1)*.5f),cy=334+gap*(j/side-(side-1)*.5f);
                    int kind=y.handGrid[j];
                    block(cx-r,cy-r,cx+r,cy+r,slate);
                    if(kind<0)text(cx,cy-10,y.ring&&j==4?"":"+",16,dim,1);
                    else{itemBadge(kind,cx,cy-8,y.ring?.76f:1);text(cx,cy+9,B::itemLabel(kind),12,white,1);}
                }
                text(mid+280,427,s.str("gridText"),15,white,1);
                block(mid+155,462,mid+405,516,y.gridReady()?cyan:slate);
                text(mid+280,478,s.str("gridName"),17,y.gridReady()?navy:dim,1);
                text(mid+280,527,y.craftStatus.empty()?"재료를 고른 뒤 칸을 클릭":y.craftStatus,14,cyan,1);
            }else{
                for(int j=0;j<5;++j){
                    auto n=std::to_string(j);int k=s.integer("makeKind"+n,-1);if(k<0)continue;
                    float top=250+j*50;
                    block(mid+146,top,mid+414,top+46,slate);
                    itemBadge(k,mid+170,top+22,.75f);
                    text(mid+196,top+2,s.str("makeName"+n),15,white);
                    string cost=s.str("makeCost"+n);
                    text(mid+196,top+24,cost,cost.size()>47?11:13,s.yes("makeOk"+n)?cyan:dim);
                }
                if(y.station==B::Chest&&s.integer("makeKind0",-1)<0)text(mid+280,341,"왼쪽에서 보관할 물건 선택",16,dim,1);
                if(y.station==B::Chest){
                    block(mid+146,506,mid+277,550,slate);
                    block(mid+283,506,mid+414,550,slate);
                    text(mid+211,518,s.str("chestDeposit"),15,gold,1);
                    text(mid+349,518,s.str("chestWithdraw"),15,cyan,1);
                }
                if(s.yes("shopOpen")){
                    bool sale=s.yes("selling");
                    if(s.yes("canPack")){
                        bool packing=s.yes("packing");
                        block(mid+146,506,mid+222,550,sale?cyan:gold);
                        text(mid+184,518,sale?"구매":"판매",16,navy,1);
                        block(mid+228,506,mid+322,550,packing?cyan:slate);
                        text(mid+275,518,packing?"구매":"화물 포장",16,packing?navy:cyan,1);
                        block(mid+328,506,mid+414,550,slate);
                        text(mid+371,518,"수량 ×"+num(y.craftBatch),15,gold,1);
                    }else{
                    block(mid+146,506,mid+296,550,sale?cyan:gold);
                    text(mid+221,518,sale?"구매로 전환":"판매로 전환",16,navy,1);
                    block(mid+302,506,mid+414,550,slate);
                    text(mid+358,518,"수량 ×"+num(y.craftBatch),16,gold,1);
                    }
                    if(!s.integer("planCount"))text(mid+280,332,"판매할 물품이 없습니다",16,dim,1);
                }else if(y.batchStation()){
                    block(mid+146,506,mid+296,550,y.onlyReady?cyan:slate);
                    text(mid+221,518,y.onlyReady?"✓  제작 가능":"제작 가능만",16,y.onlyReady?navy:white,1);
                    block(mid+302,506,mid+414,550,y.craftBatch==1?slate:gold);
                    text(mid+358,518,num(y.craftBatch)+"회 제작",16,y.craftBatch==1?gold:navy,1);
                    if(s.integer("planCount")==0){
                        text(mid+280,332,"제작 가능한 항목이 없습니다",16,white,1);
                        text(mid+280,359,"필터를 끄거나 수량을 바꿔 보세요",14,dim,1);
                    }
                }
                if(int max=s.integer("maxPlanRow");max>0){
                    float sz=std::max(18.f,250.f*5/(max+5)),start=250+(250-sz)*(5*y.benchPage+y.planOffset)/max;
                    block(mid+417,250,mid+422,500,slate);
                    block(mid+417,start,mid+422,start+sz,cyan);
                    if(!s.yes("batchStation")&&y.station!=B::Chest)text(mid+280,518,"휠로 목록 스크롤",15,dim,1);
                }
            }
        }
        if(y.pages()>1){
            float sz=360.f*4/(y.pages()+3),top=200+(360-sz)*y.bagPage/(y.pages()-1);
            float pos=mid+(y.voyage.active?127.f:425.f);
            block(pos,200,pos+5,560,slate);block(pos,top,pos+5,top+sz,gold);
        }
        if(y.shelf){
            for(int i=0;i<B::shelfCount;++i){
                float x=mid-426+142.f*i;
                block(x+3,571,x+139,622,i==y.shelfGroup?gold:slate);
                text(x+71,585,B::shelfNames[i],17,i==y.shelfGroup?navy:white,1);
            }
        }else if(y.station==B::Chest&&y.voyage.active){
            int matches=s.integer("chestMatching");
            block(mid-426,571,mid-208,622,matches?cyan:slate);
            text(mid-317,585,"같은 물품 보관  "+num(matches)+"종",16,matches?navy:dim,1);
            block(mid+245,571,mid+426,622,slate);
            text(mid+335,585,"모두 꺼내기",16,s.integer("planCount")?gold:dim,1);
            text(mid+18,583,y.craftStatus.empty()?"왼쪽 넣기   ·   오른쪽 꺼내기":y.craftStatus,15,white,1);
            text(mid+18,605,"같은 물품 보관 시 선택 칸 제외",13,dim,1);
        }else if(s.yes("dropReady")){
            text(mid-261,584,s.str("dropHint"),16,y.discard?gold:dim,1,false,false,317);
            for(int i=0;i<4;++i){
                float left=mid-94+130*i;
                bool selected=i<3&&y.discard==B::discardSize(45+i);
                block(left+3,571,left+127,622,selected?gold:slate);
                string label=i==3?"코인":B::discardLabel(B::discardSize(i+45));
                text(left+65,585,label,17,selected?navy:i==3&&!y.discard?dim:white,1);
            }
        }else if(s.yes("shopOpen")){
            text(mid,583,s.str("craftNote"),16,cyan,1);
        }else if(y.batchStation()){
            string help="레시피 "+num(s.integer("planCount"))+"개    ·    휠로 스크롤    ·    선택 시 "+num(y.craftBatch)+"회 제작";
            text(mid,583,y.craftStatus.empty()?help:y.craftStatus,16,y.craftStatus.empty()?dim:cyan,1);
        }else text(mid,583,y.atBench&&!y.craftStatus.empty()?y.craftStatus:num(y.activeSlot+1)+"번 칸에 넣을 아이템 선택     ·     휠로 스크롤",16,dim,1);
    }
    if(!y.palette&&!w.paused&&!y.bagOpen&&(!s.yes("space")||y.bigMap)){
            int savedDC=SaveDC(dc);
            float f=y.bigMap?2.55f:.78f,ox=y.bigMap?mid:126,oy=y.bigMap?359:105;
            IntersectClipRect(dc,x(ox-137*f),x(oy-112*f),x(ox+137*f),x(oy+148*f));
            auto tint=[](int rgb){return RGB((rgb>>16)&255,(rgb>>8)&255,rgb&255);};
            auto point=[&](V p){return POINT{x(ox+p.x*f),x(oy+p.z*f)};};
            auto fill=[&](int color){
                SelectObject(dc,GetStockObject(NULL_PEN));
                SelectObject(dc,GetStockObject(DC_BRUSH));
                SetDCBrushColor(dc,tint(color));
            };
            auto polygon=[&](int color,std::initializer_list<V> vertices){
                POINT points[12];
                int n=0;
                for(auto p:vertices)points[n++]=point(p);
                fill(color);
                Polygon(dc,points,n);
            };
            auto circle=[&](int color,V p,float radius,bool ring){
                if(ring){
                    SelectObject(dc,GetStockObject(NULL_BRUSH));
                    SelectObject(dc,GetStockObject(DC_PEN));
                    SetDCPenColor(dc,tint(color));
                }else fill(color);
                V corner{radius,0,radius};
                auto a=point(p-corner),b=point(p+corner);
                Ellipse(dc,a.x,a.y,b.x,b.y);
            };
            auto label=[&](int color,V p,int px,const string& title){
                // The ten-pixel GDI font minimum otherwise merges the range and legend.
                if (!y.bigMap && scale < .96f && p.z >= 125) {
                    bool enemy = y.raidWave && p.x > 0;
                    bool shortLabel = enemy && p.x < 50;
                    float center = enemy ? (shortLabel ? -1.f : 72.f) : p.x;
                    float size = std::max(10.f/scale,px*.84f);
                    text(ox+center*f,oy+p.z*f-size*.55f,shortLabel ? "적" : title,
                         int(px*.84f),tint(color),1);
                } else text(ox+p.x*f,oy+p.z*f-px*.57f*f,title,int(px*(y.bigMap?1.6f:.84f)),tint(color),1);
            };
            y.drawRaidMap(w,polygon,circle,label);
            RestoreDC(dc,savedDC);
    }
    if (y.raidWave && !y.bigMap && !y.bagOpen && !y.quests.open) {
        // Use the same projected helmet positions as the browser. Drawing after
        // the world pass keeps the last two targets visible through cover.
        float half = std::min(38.f, std::max(34.f,17.f/scale));
        float lastX = -200, lastY = -200;
        for (auto pin : y.raidPins(w,W/810.f)) {
            float label = std::clamp(pin.labelX, half+1, W-half-1);
            if (pin.y < 366 && label < raidPanelRight+half+4)
                label = std::min(W-half-1, raidPanelRight+half+4);
            if (fabsf(label-lastX) < 2*half+2 && fabsf(pin.y-lastY) < 30)
                label = std::min(W-half-1, lastX+2*half+2);
            lastX = label;
            lastY = pin.y;
            float base = pin.x + std::clamp((label-pin.x)*.5f,-16.f,16.f);
            if (fabsf(label - pin.x) > 4.f) {
                vector<POINT> line{{x(label),x(pin.y-27)},{x(base),x(pin.y-19)}};
                path(line,navy,4.f);
                path(line,white,2.f);
            }
            POINT points[]{{x(base-13),x(pin.y-21)},{x(base+13),x(pin.y-21)},{x(pin.x),x(pin.y)}};
            auto brush = CreateSolidBrush(RGB(255,32,53));
            auto pen = CreatePen(PS_SOLID,std::max(1L,x(1.7f)),coal);
            auto oldBrush = SelectObject(dc,brush), oldPen = SelectObject(dc,pen);
            Polygon(dc,points,3);
            SelectObject(dc,oldBrush);SelectObject(dc,oldPen);
            DeleteObject(brush);DeleteObject(pen);
            block(label-half,pin.y-53,label+half,pin.y-26,navy);
            block(label-half,pin.y-53,label+half,pin.y-50,RGB(255,44,59));
            text(label,pin.y-39-std::max(9.f,5.f/scale),num(pin.meters)+" m",18,white,1);
        }
    }
    if (y.raidReport && !w.paused && !y.palette && !seated && y.zoom<.1f && !hold) {
        float top=w.messageUntil>w.frame ? 201.f : 76.f;
        float side=std::min(244.f, mid-8);
        auto tint=y.raidRecord?gold:cyan;
        block(mid-side,top,mid+side,top+222,navy);
        block(mid-side,top,mid+side,top+54,slate);
        // The same masked soldier and red headband as the raid switch.
        float badge=mid-side+35;
        block(badge-14,top+17,badge+14,top+39,coal);
        block(badge-16,top+14,badge+16,top+22,red);
        for(float d:{-6.f,6.f})block(badge+d-3,top+26,badge+d+3,top+30,gold);
        text(mid-side+67,top+10,"병정 레이드 종료",25,white);
        if (y.raidRecord) {
            block(mid+side-107,top+10,mid+side-18,top+44,gold);
            text(mid+side-62,top+15,"신기록",18,navy,1);
        }
        block(mid-1,top+73,mid+1,top+143,slate);
        text(mid-side*.5f,top+69,"도달 단계",18,dim,1);
        text(mid+side*.5f,top+69,"병정 처치",18,dim,1);
        text(mid-side*.5f,top+94,"×"+std::to_string(y.raidLast.wave),42,gold,1);
        text(mid+side*.5f,top+94,std::to_string(y.raidLast.kills)+"명",42,white,1);
        block(mid-side+19,top+159,mid+side-19,top+160,slate);
        text(mid-side+26,top+174,"최고 기록",19,tint);
        text(mid+side-26,top+172,"×"+std::to_string(y.raidBest.wave)+"    ·    "+std::to_string(y.raidBest.kills)+"명",22,white,2);
        block(mid-side,top+217,mid-side+side*2*y.raidReport/B::reportTicks,top+222,tint);
    }
    if (!w.paused && y.palette && y.item() == B::Gun) {
        panel(mid-440,232,mid+440,555,gold);
        text(mid-412,255,"블록 무기고",27,white);
        text(mid+412,263,"좌클릭  선택     휠 클릭 / Esc  닫기",17,dim,2);
        for (int i=0; i<B::WeaponCount; ++i) {
            float l = mid-416+i*168.f, center = l+80;
            bool active = y.hover == i || (y.hover < 0 && y.gun == i);
            auto& spec = B::guns[i];
            block(l,310,l+160,488,active ? gold : slate);
            block(l+3,313,l+157,485,active ? RGB(53,77,99) : navy);
            gunIcon(i,center,358,1.87f);
            text(center,396,spec.label,20,active ? gold : white,1);
            text(center,427,spec.style,16,dim,1);
            text(center,454,num(float(y.ammo[i]))+"  /  "+num(float(spec.capacity)),16,cyan,1);
        }
        text(mid,510,"각 무기의 남은 탄약이 유지됩니다.   R  재장전",17,dim,1);
    } else if (!w.paused && y.palette) {
        panel(mid - 528, 65, mid + 528, 791, gold);
        text(mid - 505, 82, "부품 작업대", 29, white);
        block(mid-298,76,mid+64,125,y.hover==B::shelfButton?gold:cyan);
        text(mid-117,89,"전체 부품   ·   경사 / 생산 / 우주선   ›",18,navy,1);
        text(mid + 503, 93, "좌클릭  선택      휠 클릭 / Esc  닫기", 17, dim, 2);
        text(mid - 504, B::wallTop-31, "벽 블록     가로 × 높이", 19, cyan);
        text(mid + 498, B::wallTop-30, "벽의 양끝은 옆으로 연결    가운데는 위로 쌓기", 16, dim, 2);
        text(mid - 504, B::floorTop-31, "바닥 블록     가로 × 세로", 19, gold);
        text(mid + 498, B::floorTop-30, "가장자리는 옆으로 연결    가운데는 위로 쌓기    휠 회전", 16, dim, 2);
        for (int i = 0; i < B::Count + 2; i++) {
            if(i>B::Uranium&&i<B::Count)continue;
            int tile = i < B::Count ? i : i - B::Count + B::MachineGun + 1;
            float a = mid - 507 + 146.f * (tile % 7), b = B::partsTop + B::partsPitch * (tile / 7);
            bool selected = i == y.hover || (y.hover < 0 && i == y.selection);
            if (i >= B::Door && i < B::Count) {
                a = mid-507+(i-B::Door)*204.f;
                block(a,724,a+196,778,selected ? gold : slate);
                block(a+2,726,a+194,776,selected ? RGB(63,83,101) : slate);
                icon(i,a+28,751,.99f);
                text(a+53,729,B::catalog[i].label,17,selected ? gold : white);
                text(a+53,752,i==B::Fusion ? "최대 +160 %/s" : i==B::Uranium ? "핵융합 전용" : "E  열기 / 닫기",
                     15,i==B::Fusion ? cyan : dim);
                continue;
            }
            if (B::wallKind(i) || B::floorKind(i)) {
                bool floor = B::floorKind(i);
                int k = i - (floor ? B::FloorFirst : B::WallFirst);
                a = mid-411 + (k%9)*103.f;
                b = (floor ? B::floorTop : B::wallTop) + (k/9)*B::panelPitch;
                auto spec = B::catalog[i];
                if (k%9 == 0) text(mid-503,b+16,"두께 "+num(1+k/9)+(floor ? "단" : "칸"),17,white);
                block(a,b,a+96,b+B::panelPitch-6,selected ? gold : slate);
                block(a+2,b+2,a+94,b+B::panelPitch-8,selected ? RGB(63,83,101) : slate);
                icon(i,a+48,b+16,.74f);
                text(a+48,b+31,num(spec.w)+" × "+num(floor ? spec.d : spec.h/.75f),17,selected ? gold : white,1);
                continue;
            }
            block(a, b, a + 138, b + B::partsPitch-6, selected ? gold : slate);
            block(a + 2, b + 2, a + 136, b + B::partsPitch-8, selected ? RGB(63, 83, 101) : slate);
            icon(i < B::Count ? i : i == B::Count ? B::Count + 5 : B::Wire, a + 69, b + 24);
            bool supply = i == B::Solar || i == B::Generator;
            if (supply) text(a + 69, b + 60, i == B::Solar ? "최대 +0.65 %/s" : "최대 +8.00 %/s", 14, cyan, 1);
            text(a + 69, b + (supply ? 38 : 47),
                 i < B::Count    ? B::catalog[i].label
                 : i == B::Count ? "분해 도구"
                                 : "전선 도구",
                 18, selected ? gold : white, 1);
        }
        bool hot=y.hover==B::glueRecipe;
        block(mid+309,724,mid+505,778,hot ? gold : y.sticky ? cyan : slate);
        block(mid+311,726,mid+503,776,hot ? RGB(63,83,101) : slate);
        text(mid+407,729,y.sticky ? "끈적이  ON" : "끈적이  OFF",17,y.sticky ? cyan : white,1);
        text(mid+407,752,"T  옆면 부착",15,gold,1);
    }
    }
    if(auto mark=y.trailPin(w,W/810);mark.z!=0){
        float x=std::clamp(mark.x*W,118.f,std::max(118.f,W-118)),t=mark.y*810;
        string label=s.str("trailLabel");
        block(x-108,t-40,x+108,t-7,navy);
        block(x-108,t-41,x+108,t-38,gold);
        if(mark.z==1)for(int i=0;i<9;++i)block(x-9+i,t-7+i,x+9-i,t-6+i,gold);
        else label=mark.z<0?"◀  "+label:label+"  ▶";
        text(x,t-34,label,16,gold,1);
    }
    if(auto call=y.guardCall(w,W/810);call.z>0){
        float x=std::clamp(call.x*W,124.f,std::max(124.f,W-124)),t=call.y*810;
        block(x-117,t-53,x+117,t-12,navy);
        block(x-117,t-54,x+117,t-50,orange);
        for(int i=0;i<11;++i)block(x-11+i,t-12+i,x+11-i,t-10+i,navy);
        text(x,t-45,B::guardCry,19,white,1);
    }
#include "block_chronicle_hud.inl"
#include "block_quest_hud.inl"
    auto button = [&](float top, string caption, bool focus = false) {
        block(mid - 166, top, mid + 166, top + B::pauseButtonHeight, focus ? gold : slate);
        text(mid, top + 13, caption, 21, focus ? navy : white, 1);
    };
    if (w.paused) {
        if (s.yes("helpOpen")) {
            panel(mid - 398, 83, mid + 398, 738, gold);
            text(mid, 112, "해온 블럭  /  도움말", 29, gold, 1);
            int line = 0;
            if(y.voyage.active){
                for(string tip:{"클릭 / Space    다음 컷       K    도입부 건너뛰기",
                    "WASD    이동       마우스    둘러보기       Shift    달리기",
                    "Space    점프 · 물에서 떠오르기       V    1인칭 / 3인칭",
                    "블록을 겨냥하고 좌클릭을 누르고 있으면 손으로 캡니다.",
                    "판자 4개로 작업대 제작    ·    사과를 들고 우클릭해 먹기",
                    "Tab    인벤토리       1–9 / 휠    선택       G    들기 · 던지기",
                    "블록을 놓을 면을 가리키고 우클릭하세요.",
                    "창의 모드에서는 모든 도구와 블록을 사용할 수 있습니다.",
                    "설정에서 생존 모드로 돌아오면 탐험하던 자리에서 이어집니다.",
                    "F5    저장       F9    불러오기       F11    전체화면"})
                    text(mid,175 + 45.f*line++,tip,18,white,1);
            }else for (string tip : {"WASD  이동     마우스  조준     Shift  달리기     Space  점프",
                               "Tab  인벤토리     1–9  슬롯 선택      V  시점     M  지도",
                               "망치 휠 클릭  제거 / 빈 곳은 작업대    E  문과 창문 열기·닫기",
                               "휠  회전    B  아래 결합    C  색상    들고 1  미리보기    우클릭  미리보기 취소",
                               "G  들기 / 던지기     좌클릭  들고 바로 배치     F  내려놓기     X  한 개 분리",
                               "G 길게  힘 조절과 궤적 확인     우클릭  취소     E  급유·탑승",
                               "2  결합 공구    좌클릭 두 번으로 결합    우클릭 분리    4  전선",
                               "블록 들고 좌클릭  타격    우클릭  배치    Z  회전    G  들기",
                               "5  블록 건    좌클릭 사격    우클릭 조준    휠 클릭 총기 선택    R 재장전",
                               "탑승 후 E  시동     E 길게  하차     W S  전후진     A D  방향",
                               "Shift 달리기 + C 슬라이딩    Ctrl 앉기 / 차 뒤에서 밀기",
                               "L 시험장 순환    경사 블록은 Tab    K 북문 성채    황금별 블록에서 E 레이드",
                               "F5 저장     F9 불러오기     망치 Ctrl+R 초기화     F1 화면 표시     F11 전체화면"})
                text(mid, 163 + 37.f * line++, tip, 18, white, 1);
            button(656, "돌아가기", true);
        } else {
            panel(mid - 224, 112, mid + 224, 675, gold);
            text(mid, 146, "해온 블럭  /  설정", 29, gold, 1);
            int j = 0;
            for (string item : {"계속하기", "도움말", "저장", "불러오기",
                                y.desktopFullscreen ? "창 모드   F11" : "전체화면   F11", y.voyage.active?"창의 모드로 이동":"생존 모드로 이동", "종료"}) {
                if(!w.local.empty()){
                    if(j==2)item="서버 자동 저장";
                    if(j==3)item="멀티 생존 진행 중";
                    if(j==5)item="서버에서 나가기";
                }
                button(B::pauseTop + B::pausePitch * j, item, j == 0);
                j++;
            }
        }
    }
#include "block_trade_hud.inl"
    GdiFlush();
    // ResolvePS combines GDI pixels, menu dimming, scope and damage at display resolution.
    blockEffects = {1.f, (w.paused || y.palette) ? 155.f / 255 : 0.f,
                    y.zoom > .1f && y.gun == B::Sniper ? smooth(y.zoom) : 0.f,
                    y.pain()};
    if(y.inScene()){
        // Opaque black in the comic ink must not key through to the 3D sky.
        float background=y.voyage.panel<13?1.f:(w.paused?.6f:0.f);
        blockEffects={1.f,background,0,0};
    }
    if(y.bagOpen||y.bigMap||y.quests.open)blockEffects={1.f,.45f,0.f,0.f};
    return bits;
}
