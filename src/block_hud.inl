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
    const bool seated = !s.str("driver").empty(), wire = s.str("tool") == "wire", hold = y.grip >= 0;
    panel(26, 26, 300, 124, gold);
    static auto mark = static_cast<HICON>(LoadImageW(GetModuleHandleW(nullptr),
        MAKEINTRESOURCEW(IDI_HAEON_BLOCKS), IMAGE_ICON, 48, 48, LR_SHARED));
    if (mark) DrawIconEx(dc, x(42), x(35), mark, x(38), x(38), 0, nullptr, DI_NORMAL);
    text(mark ? 93 : 45, 38, "해온 블럭", 26, white);
    text(45, 78, "HP", 15, dim);
    text(256, 77, num(s.num("health")), 17, white, 1);
    bar(45, 100, 223, s.num("health") * .01f, s.num("health") < 30 ? red : cyan);
    auto fixed = [](double v, int n) {
        char buf[32];
        std::snprintf(buf, sizeof(buf), "%.*f", n, double(v));
        return string(buf);
    };
    bool hasCell = s.yes("hasCell"), powering = s.yes("charging");
    bool multi = s.integer("batteryCount") > 1;
    float charge = s.num("chargePercent"), net = s.num("netPercentRate");
    auto light = powering ? cyan : !hasCell ? dim : charge <= 12 ? red : gold;
    panel(W - 367, 26, W - 26, 174, light);
    string status = !hasCell                   ? "배터리 없음"
                    : !s.yes("batteryLinked")  ? "전선 미연결"
                    : charge <= 0 && !powering ? "배터리 방전"
                    : powering                 ? (net > 0 ? "충전 중" : "전력 공급 중")
                    : s.yes("running")         ? "시동 ON"
                    : s.yes("circuit")         ? "시동 OFF"
                    : s.yes("station")         ? (charge >= 99.999f ? "충전 완료" : "충전 대기")
                                               : "회로 미연결";
    if (powering && s.yes("running")) status = "시동 ON · " + status;
    text(W - 348, 39, status, 18, white);
    auto batteryPercent = [&](double value) {
        if (value > 0 && value < .01) return string("<0.01%");
        if (value < 100 && value > 99.99) return string(">99.99%");
        return fixed(value, multi ? 2 : (value > 99.9 || value < .1 ? 2 : 1)) + "%";
    };
    string percentage = hasCell ? batteryPercent(s.at("chargePercent").real()) : "--";
    text(W - 44, 37, percentage, 22, light, 2);
    bar(W - 346, 72, 300, hasCell ? charge * .01f : 0, light);
    if (powering) {
        float dx = fmodf(w.frame * 2.5f, 300.f);
        block(W - 346 + dx, 72, W - 346 + std::min(300.f, dx + 21), 79, white);
    }
    string id = s.str("batteryId");
    if (id.size() > 14) id = id.substr(0, 12) + "..";
    string batterySummary =
        !hasCell ? "전원 장치 미장착"
        : multi  ? "전체  " + fixed(s.at("totalCharge").real(), 2) + " / " + num(s.num("totalCapacity"))
                 : (s.yes("pinned") ? "고정  " : "배터리  ") + id;
    text(W - 347, 88, batterySummary, 15, dim);
    text(W - 43, 88, !hasCell ? "" : (net > 0 ? "+" : "") + fixed(net, 2) + " %/s", 16,
         net > 0   ? cyan
         : net < 0 ? gold
                   : dim,
         2);
    string sourceText = powering          ? s.str("supply") + "  +" + fixed(s.num("chargeRate"), 2)
                        : s.yes("pinned") ? "I  추적 해제"
                                          : "I  배터리 추적";
    if (!hasCell)
        sourceText = "배터리를 장착하고 E로 배선하세요";
    else if (seated && !powering)
        sourceText = !s.yes("batteryLinked") ? "전원 단자를 연결하세요"
                     : charge <= 0           ? "배터리를 충전하세요"
                     : !s.yes("circuit")     ? "구동 부품과 배선을 확인하세요"
                     : s.yes("running")      ? "구동 중"
                                             : "시동 대기";
    if (multi && (powering || s.num("drainRate") > 0)) {
        sourceText = (powering ? s.str("supply") + "  +" + fixed(s.num("chargeRate"), 2) : "구동 중");
        if (s.num("drainRate") > 0) sourceText += "   소비 " + fixed(s.num("drainRate"), 2);
        sourceText += " /s";
    } else if (powering && s.num("drainRate") > 0)
        sourceText += "   소비  " + fixed(s.num("drainRate"), 2);
    if (s.yes("missingBattery") && s.yes("pinned")) sourceText = "조준한 차체 · 배터리 없음";
    text(W - 347, 111, sourceText, 15, powering ? cyan : dim);
    if (s.num("generationCapacity") > 0 && !y.palette && !w.paused) {
        panel(W - 367, 179, W - 26, 218, cyan);
        text(W - 346, 188, "발전 합계", 16, dim);
        text(W - 44, 188,
             fixed(s.num("generation"), 2) + " / " + fixed(s.num("generationCapacity"), 2) +
                 (multi ? " /s" : " %/s"),
             17, cyan, 2);
    }
    if (multi && !y.palette && !w.paused) {
        const auto& cells = s.at("batteries").items();
        int page = s.integer("batteryPage"), pages = s.integer("batteryPages");
        int start = (page - 1) * B::cellsPerPage;
        int shown = std::min(B::cellsPerPage, int(cells.size()) - start);
        float top = s.num("generationCapacity") > 0 ? 223.f : 179.f;
        panel(W - 367, top, W - 26, top + 43 + shown * 45.f, cyan);
        text(W - 346, top + 9, "배터리별 잔량   " + num(s.num("batteryCount")) + "개", 16, white);
        string sub = pages > 1         ? "N   " + std::to_string(page) + " / " + std::to_string(pages)
                     : s.yes("pinned") ? "I   고정 해제"
                                       : "초당 변화";
        text(W - 44, top + 9, sub, 15, dim, 2);
        for (int k = 0; k < shown; ++k) {
            const auto& p = cells[start + k];
            float row = top + 38 + 45.f * k, level = p.num("charge"), delta = p.num("netRate");
            bool pinned = s.yes("pinned") && p.str("id") == s.str("batteryId");
            string label = p.str("id");
            if (label.size() > 11) label = label.substr(0, 5) + ".." + label.substr(label.size() - 4);
            COLORREF tone = level <= 12 ? red : delta > 0 ? cyan : delta < 0 ? gold : dim;
            COLORREF flow = delta > 0 ? cyan : delta < 0 ? gold : dim;
            block(W - 346, row + 3, W - 340, row + 17, pinned ? gold : tone);
            text(W - 332, row, label, 15, pinned ? gold : white);
            text(W - 145, row, batteryPercent(p.at("charge").real()), 16, level <= 12 ? red : white, 2);
            text(W - 44, row, (delta > 0 ? "+" : "") + fixed(delta, 2) + " %/s", 15, flow, 2);
            bar(W - 346, row + 24, 300, level * .01f, tone);
        }
    }
    block(W - 346, 135, W - 45, 136, slate);
    text(W - 346, 142,
         "블록 " + num(s.num("count")) + "      결합 " + num(s.num("links")) + "      전선 " +
             num(s.num("cables")),
         16, dim);
    if (s.integer("warning")) {
        panel(mid - 158, 31, mid + 158, 70, red);
        text(mid, 38, "분리 위험   " + num(s.num("warning")) + "    /    망치 우클릭 수리", 17, white, 1);
    }
    float wireY = W < 1190 ? 184.f : s.integer("warning") ? 84.f : 37.f;
    if (w.messageUntil > w.frame && !w.message.empty() && !w.paused && !y.palette) {
        float span = std::min(300.f, 36.f + float(w.message.size()) * 3.5f);
        if (wire)
            text(mid, wireY + 61, w.message, 17, gold, 1, false, true);
        else {
            panel(mid - span, 148, mid + span, 190, gold);
            text(mid, 156, w.message, 18, white, 1);
        }
    }
    if (!seated) {
        auto tone = hold ? (s.yes("canFit") ? cyan : red) : wire ? gold : white;
        block(mid - 2, 403, mid + 2, 407, tone);
        for (float a : {-1.f, 1.f}) {
            block(mid + a * 10 - 3, 404, mid + a * 10 + 3, 406, tone);
            block(mid - 1, 405 + a * 10 - 3, mid + 1, 405 + a * 10 + 3, tone);
        }
        if (wire) {
            bool cut = y.wiring && y.wireAim >= 0;
            bool invalid = s.yes("wireTooLong") || s.yes("wireLinked");
            auto label = [&](int i) { return string(y.parts[i].spec().label); };
            string prompt = !y.portAimed() ? (y.source < 0 ? "첫 번째 단자를 조준하세요"
                                                           : label(y.source) + "  →  다음 단자 선택")
                          : y.source < 0 ? label(y.aim) + "    ·    좌클릭 / E  시작"
                          : y.aim == y.source ? label(y.aim) + "    ·    같은 단자 선택 시 취소"
                          : s.yes("wireLinked") ? "이미 연결됨    ·    다른 단자를 선택하세요"
                          : s.yes("wireTooLong") ? "거리 초과    ·    최대 13 m"
                          : label(y.source) + "  →  " + label(y.aim) + "    ·    좌클릭 / E  연결";
            bool cutOnly = cut && !y.portAimed() && y.source < 0;
            if (!cutOnly) text(mid, wireY, prompt, 20, invalid ? gold : white, 1, false, true);
            if (cut) {
                auto e = y.wires[y.wireAim];
                text(mid, wireY + (cutOnly ? 0 : 29), "우클릭  제거    ·    " + label(e.a) + "  ↔  " + label(e.b), 19, gold, 1, false, true);
            }
        } else if (y.wireAim >= 0) {
            text(mid, wireY, "전선   ·   E / Delete   분리", 19, gold, 1, false, true);
        } else if ((!hold || y.building) && !s.str("target").empty()) {
            bool battery = y.live(y.aim) && y.parts[y.aim].type == B::Battery;
            string info = s.str("target");
            if (battery) info += "    잔량 " + batteryPercent(y.parts[y.aim].charge);
            info += "    내구도 " + num(s.num("wear") * 100) + "%";
            if (!battery && s.num("load") > 0) info += "    하중 " + num(s.num("load") * 100) + "%";
            if (s.num("fuel") > 0) info += "    연료 " + num(s.num("fuel"));
            float halfWidth = battery ? 170.f : s.num("fuel") > 0 ? 200.f : 154.f;
            bool supply = s.num("targetRated") > 0;
            bool support = s.num("targetSupport") > 0;
            if (supply) halfWidth = 218;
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
        } else if (type == B::Count + 2) {
            r(-15, -10, -11, 8, orange);
            r(-15, 5, 15, 9, orange);
            r(10, -10, 15, 8, orange);
            r(-18, -13, -8, -5, cyan);
            r(8, -13, 18, -5, cyan);
        } else if (type == B::Count + 3) {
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
    if (seated && !s.yes("aircraft") && !s.yes("boat") && !s.integer("axles")) {
        panel(mid - 324, 676, mid + 324, 783, orange);
        text(mid, 692, "조종석 분리   ·   운전 불가", 24, orange, 1);
        text(mid, 741, "E를 길게 눌러 내린 뒤 망치로 다시 결합하세요.", 18, white, 1);
    } else if (seated) {
        bool fly = s.yes("aircraft"), boat = s.yes("boat");
        panel(mid - 368, 632, mid + 368, 783, cyan);
        float mass = s.num("vehicleMass");
        auto motorCount = [&](const char* connected, const char* installed) {
            auto value = num(s.num(connected));
            if (s.integer(installed) > s.integer(connected)) value += "/" + num(s.num(installed));
            return value;
        };
        string drive =
            fly ? "모터 " + motorCount("rotorMotors", "installedRotorMotors") + "     회전날 " +
                      num(s.num("rotorPairs")) + "     최대 지지 질량 " + num(s.num("liftCapacity"))
            : boat
                ? "선체 " + num(s.num("hulls")) + "     추진 모터 " + num(s.num("marineMotors")) +
                      "     흘수 " + fixed(s.num("draft"), 2) + " m"
                : "차체 " + num(s.num("axles")) + "     모터 " + motorCount("motors", "installedMotors") + "     경사 " +
                      num(s.num("roadGrade") * 100) + "%     제동 " + num(s.num("brakePressure") * 100) + "%";
        bool heavy = (fly && s.integer("rotorPairs") > 0 && mass >= s.num("liftCapacity")) ||
                     (boat && mass > s.num("buoyancy"));
        text(mid, 648, "총질량 " + fixed(mass, 1) + "     " + drive + (heavy ? "     과적" : ""), 18,
             heavy ? orange : white, 1);
        block(mid - 345, 679, mid + 345, 680, slate);
        text(mid - 335, 690, num(s.num("speed") * 3.6f) + " km/h", 30, white);
        string mode =
            fly    ? "고도 " + num(s.num("altitude")) + " m    " + num(s.num("rpm")) + " RPM"
            : boat ? (s.yes("afloat") ? "모터보트  /  항해" : "육상  /  이동 불가")
                   : "접지  " + num(s.num("groundedWheels")) + " / " + num(4 * s.num("axles")) +
                         (s.yes("running") ? "     예상 최고 " + num(s.num("topSpeed") * 3.6f) + " km/h" : "");
        text(mid + 15, 696, mode, 18, gold, 1);
        bool ready = s.yes("circuit") && charge > 0;
        text(mid + 318, 696,
             s.yes("running") ? "E   시동 끄기"
             : ready          ? "E   시동 켜기"
                              : "시동 불가",
             18, ready ? cyan : orange, 2);
        text(mid, 741,
             fly    ? "W S  전후진    A D  회전    Space  상승    Shift  하강    E 길게  하차"
             : boat ? "W S  전후진       A D  조타       E 길게  하선"
                    : "W S  전후진     A D  조향     Space  제동     E 길게  하차",
             18, dim, 1);
    } else if (hold) {
        panel(mid - 444, 676, mid + 444, 784, y.building ? gold : cyan);
        text(mid - 418, 690, s.str("held") + "  × " + num(s.num("carried")), 21, white);
        if (y.building) {
            for (int j = 0; j < 7; j++) {
                float x0 = mid - 146 + 41 * j;
                if (s.integer("paint") == j) block(x0 - 4, 687, x0 + 34, 724, white);
                block(x0, 691, x0 + 30, 720, colors[j]);
                text(x0 + 15, 695, std::to_string(j + 1), 16, navy, 1);
            }
            text(mid + 415, 695,
                 s.yes("canFit") ? (s.yes("under") ? "아래 결합  " : "위 결합  ") + num(s.num("pins")) + " 핀"
                                 : "공간 부족",
                 18, s.yes("canFit") ? cyan : red, 2);
            text(mid, 744,
                 "휠  회전     B  밑면     1~7  색상     좌클릭 / F  배치     우클릭  취소     H  손에 들기",
                 17, dim, 1);
        } else {
            text(mid + 418, 692,
                 y.aimThrow ? (s.yes("canFit") ? "예상 거리   " + num(s.num("throwDistance")) + " m"
                                               : "투척 공간 부족")
                            : y.placement.empty() ? "배치할 곳 조준"
                            : !y.carryValid ? "배치 불가"
                            : y.carryPins ? string(y.carryUnder ? "아래 결합  " : "결합  ") + std::to_string(y.carryPins) + " 핀"
                            : "배치 가능",
                 20, y.aimThrow || y.placement.empty() ? gold : y.carryValid ? cyan : red, 2);
            if (y.aimThrow) {
                text(mid - 126, 693, "힘   " + num(s.num("throwPower") * 100) + " %", 18, gold, 2);
                bar(mid - 100, 702, 245, s.num("throwPower"), gold);
            }
            text(mid, 745,
                 y.aimThrow ? "G 놓기  던지기       우클릭  투척 취소"
                            : "좌클릭  배치    휠  회전    B  밑면    1  색상    G 길게  투척    F  내려놓기    E  급유",
                 17, dim, 1);
        }
    } else {
        bool hammer = y.item() == B::Hammer && !wire && !y.dismantle;
        string hint = y.wiring ? "전선 모드     좌클릭 / E  양쪽 단자 연결     우클릭  조준한 전선 제거     V  종료"
                      : wire ? "좌클릭 / E  다음 단자 연결     우클릭  선택 취소"
                      : !s.str("standingSeat").empty() ? (s.yes("hoverActive") ? "고도 유지 중    ·    E  조종대 재탑승" : "조종대 위    ·    E  재탑승")
                      : y.dismantle ? "분해 도구     좌클릭  한 개 분리     우클릭  종료"
                      : y.pushing >= 0 ? "차량 밀기     W S  전후진     A D  방향 전환     Ctrl 놓기  종료"
                      : s.yes("canPush") ? "시동 꺼짐    ·    Ctrl + WASD  뒤에서 밀기"
                      : hammer ? "좌클릭  배치    우클릭  수리    휠 클릭  부품 변경    휠  회전    C  색상    B  밑면    V  전선"
                               : "좌클릭  배트 휘두르기     G  들기     X  분리     E  상호작용     V  전선";
        float span = std::min(399.f, W * .5f - 14);
        block(mid - span, 639, mid + span, 678, navy);
        text(mid, 648, hint, 17, white, 1);
        for (int j = 0; j < 3; j++) {
            float a = mid - 165 + 112.f * j, cx = a + 53;
            bool on = wire ? j == 2 : j == y.slot;
            block(a, 688, a + 106, 782, on ? gold : slate);
            block(a + 3, 691, a + 103, 779, on ? slate : navy);
            text(a + 10, 695, std::to_string(j + 1), 16, on ? gold : dim);
            icon(j == 2 ? B::Count + 2 : B::tools[j], cx - (j ? 0 : 7), 727);
            if (!j) {
                block(a + 69, 694, a + 99, 722, navy);
                icon(y.selection, a + 84, 709, .63f, y.hammerPaint());
                block(a + 69, 721, a + 99, 724, colors[y.hammerPaint()]);
            }
            text(cx, 750, j == 2 ? "전선" : B::labels[B::tools[j]], 16, on ? gold : white, 1);
        }
        if (hammer && W >= 810) {
            string fit = !y.showPlan ? "배치할 곳 조준" : !y.validPlan ? "공간 부족"
                       : y.planPins ? string(y.planUnder ? "아래 결합  " : "결합  ") + std::to_string(y.planPins) + " 핀"
                                    : "배치 가능";
            panel(mid + 177, 698, mid + 389, 772, colors[y.hammerPaint()]);
            text(mid + 192, 707, s.str("part"), 18, white);
            text(mid + 192, 739, fit, 16, y.validPlan ? cyan : dim);
            text(mid + 372, 709, num(y.turn) + "°", 15, gold, 2);
        }
    }
    auto button = [&](float top, string caption, bool focus = false) {
        block(mid - 166, top, mid + 166, top + 55, focus ? gold : slate);
        text(mid, top + 13, caption, 21, focus ? navy : white, 1);
    };
    if (w.paused) {
        if (s.yes("helpOpen")) {
            panel(mid - 398, 83, mid + 398, 738, gold);
            text(mid, 112, "해온 블럭  /  도움말", 29, gold, 1);
            int line = 0;
            for (string tip : {"WASD  이동     마우스  조준     Shift  달리기     Space  점프",
                               "1  망치    좌클릭  배치    우클릭  수리     2  야구 배트    좌클릭  타격",
                               "망치 + 휠 클릭  부품 목록     분해 도구에서 좌클릭  한 부품 꺼내기",
                               "휠  회전    B  아래 결합    C  색상    들고 1  미리보기    우클릭  미리보기 취소",
                               "G  들기 / 던지기     좌클릭  들고 바로 배치     F  내려놓기     X  한 개 분리",
                               "G 길게  힘 조절과 궤적 확인     우클릭  취소     E  급유·탑승",
                               "3  전선 선택    V  전환    좌클릭 / E  양쪽 단자 연결     우클릭  전선 제거",
                               "I  배터리 고정     N  다음 4개     Y  일조량",
                               "탑승 후 E  시동     E 길게  하차     W S  전후진     A D  방향",
                               "차 뒤 Ctrl + WASD  밀기     헬기 Space  상승 / Shift  하강",
                               "M  경사로 → 평지 → 화물 헬기 → 쌍동선 → 작업장 순서로 이동",
                               "F5  저장     F9  불러오기     R  초기화     F1  화면 표시"})
                text(mid, 170 + 39.f * line++, tip, 18, white, 1);
            button(656, "돌아가기", true);
        } else {
            panel(mid - 224, 170, mid + 224, 629, gold);
            text(mid, 204, "해온 블럭", 29, gold, 1);
            int j = 0;
            for (string item : {"계속하기", "도움말", "저장", "불러오기", "종료"}) {
                button(267 + 68.f * j, item, j == 0);
                j++;
            }
        }
    } else if (y.palette) {
        panel(mid - 477, 112, mid + 477, 692, gold);
        text(mid - 450, 139, "부품 작업대", 29, white);
        text(mid + 441, 152, "좌클릭  선택      휠 클릭 / Esc  닫기", 17, dim, 2);
        for (int i = 0; i < 20; i++) {
            float a = mid - 452 + 182.f * (i % 5), b = 205.f + 105.f * (i / 5);
            bool selected = i == y.hover || (y.hover < 0 && i == y.selection);
            block(a, b, a + 174, b + 97, selected ? gold : slate);
            block(a + 2, b + 2, a + 172, b + 95, selected ? RGB(63, 83, 101) : slate);
            icon(i < B::Count ? i : i == B::Count ? B::Count + 3 : B::Count + 2, a + 87, b + 30);
            bool supply = i == B::Solar || i == B::Generator;
            if (supply) text(a + 87, b + 73, i == B::Solar ? "최대 +0.65 %/s" : "최대 +8.00 %/s", 14, cyan, 1);
            text(a + 87, b + (supply ? 49 : 57),
                 i < B::Count    ? B::catalog[i].label
                 : i == B::Count ? "분해 도구"
                                 : "전선 도구",
                 18, selected ? gold : white, 1);
        }
        text(mid, 643, "선택한 부품은 망치에 기억됩니다. 좌클릭으로 배치하고 우클릭으로 수리하세요.", 17, dim, 1);
    }
    GdiFlush();
    for (int j = 0; j < height; j++)
        for (int i = 0; i < width; i++) {
            auto& px = bits[j * width + i];
            int alpha = (px & 0xffffffu) ? 245 : (w.paused || y.palette ? 155 : 0);
            if (!alpha && s.integer("shake") > 0) {
                float falloff = sat(1 - std::min({i, width - i, j, height - j}) / (103 * scale));
                px = 0xe53029;
                alpha = int(falloff * s.integer("shake") * 7);
            }
            px = (px & 0xffffffu) | (uint32_t(alpha) << 24);
        }
    return bits;
}
