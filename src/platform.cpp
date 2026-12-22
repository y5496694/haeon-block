#include "blocks.hpp"
#include "platform.hpp"
#include "afterglow.hpp"
#include "windows/blocks_resource.h"
#include <shobjidl.h>
#include <wincodec.h>
#include <wrl/client.h>
#include <mmsystem.h>
#include <xinput.h>
#pragma comment(lib, "xinput9_1_0.lib")
#include <cstring>
#include <sstream>

namespace hn {
using Microsoft::WRL::ComPtr;
void checkHr(HRESULT hr, const char* purpose) {
    if (FAILED(hr)) {
        std::ostringstream s;
        s << purpose << " (HRESULT 0x" << std::hex << uint32_t(hr) << ")";
        throw std::runtime_error(s.str());
    }
}
std::wstring wide(const string& s) {
    int n = MultiByteToWideChar(CP_UTF8, 0, s.data(), int(s.size()), nullptr, 0);
    std::wstring r(n, 0);
    MultiByteToWideChar(CP_UTF8, 0, s.data(), int(s.size()), r.data(), n);
    return r;
}
string narrow(const std::wstring& s) {
    int n = WideCharToMultiByte(CP_UTF8, 0, s.data(), int(s.size()), nullptr, 0, nullptr, nullptr);
    string r(n, 0);
    WideCharToMultiByte(CP_UTF8, 0, s.data(), int(s.size()), r.data(), n, nullptr, nullptr);
    return r;
}
fs::path executableFolder() {
    std::wstring buf(32768, L'\0');
    buf.resize(GetModuleFileNameW(nullptr, buf.data(), DWORD(buf.size())));
    return fs::path(buf).parent_path();
}
static ComPtr<IWICImagingFactory> imaging() {
    ComPtr<IWICImagingFactory> factory;
    checkHr(CoCreateInstance(CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&factory)),
            "WIC initialization");
    return factory;
}
Pixels decodeImage(const string& bytes) {
    auto wic = imaging();
    ComPtr<IWICStream> stream;
    ComPtr<IWICBitmapDecoder> dec;
    checkHr(wic->CreateStream(&stream), "Image stream");
    checkHr(stream->InitializeFromMemory((BYTE*)bytes.data(), DWORD(bytes.size())), "Image data");
    checkHr(wic->CreateDecoderFromStream(stream.Get(), nullptr, WICDecodeMetadataCacheOnLoad, &dec),
            "Image decoder");
    ComPtr<IWICBitmapFrameDecode> frame;
    checkHr(dec->GetFrame(0, &frame), "Image frame");
    UINT w = 0, h = 0;
    frame->GetSize(&w, &h);
    require(w && h && w <= 16384 && h <= 16384, "Image size out of range");
    ComPtr<IWICFormatConverter> conv;
    checkHr(wic->CreateFormatConverter(&conv), "RGBA converter");
    checkHr(conv->Initialize(frame.Get(), GUID_WICPixelFormat32bppRGBA, WICBitmapDitherTypeNone, nullptr, 0,
                             WICBitmapPaletteTypeCustom),
            "RGBA initialization");
    Pixels p{int(w), int(h), vector<unsigned char>(size_t(w) * h * 4)};
    checkHr(conv->CopyPixels(nullptr, w * 4, UINT(p.data.size()), p.data.data()), "Image decode");
    return p;
}
void savePng(const fs::path& file, int w, int h, const void* pixels, unsigned stride) {
    auto wic = imaging();
    ComPtr<IWICStream> stream;
    checkHr(wic->CreateStream(&stream), "PNG stream");
    checkHr(stream->InitializeFromFilename(file.c_str(), GENERIC_WRITE), "Open PNG");
    ComPtr<IWICBitmapEncoder> enc;
    checkHr(wic->CreateEncoder(GUID_ContainerFormatPng, nullptr, &enc), "PNG codec");
    checkHr(enc->Initialize(stream.Get(), WICBitmapEncoderNoCache), "PNG encoder");
    ComPtr<IWICBitmapFrameEncode> frame;
    checkHr(enc->CreateNewFrame(&frame, nullptr), "PNG frame");
    checkHr(frame->Initialize(nullptr), "PNG header");
    checkHr(frame->SetSize(w, h), "PNG dimensions");
    auto fmt = GUID_WICPixelFormat32bppBGRA;
    checkHr(frame->SetPixelFormat(&fmt), "PNG format");
    require(fmt == GUID_WICPixelFormat32bppBGRA, "BGRA PNG unavailable");
    checkHr(frame->WritePixels(h, stride, stride * h, (BYTE*)pixels), "PNG pixels");
    checkHr(frame->Commit(), "PNG commit");
    checkHr(enc->Commit(), "PNG finalization");
}
Hud::Hud(int w, int h) : width(w), height(h), scale(h / 810.f) {
    dc = CreateCompatibleDC(nullptr);
    BITMAPINFO info{};
    auto& header = info.bmiHeader;
    header.biSize = sizeof(header);
    header.biWidth = w;
    header.biHeight = -h;
    header.biPlanes = 1;
    header.biBitCount = 32;
    bitmap = CreateDIBSection(dc, &info, DIB_RGB_COLORS, (void**)&bits, nullptr, 0);
    require(dc && bitmap && bits, "HUD surface");
    original = SelectObject(dc, bitmap);
    SetBkMode(dc, TRANSPARENT);
}
Hud::~Hud() {
    SelectObject(dc, original);
    DeleteObject(bitmap);
    DeleteDC(dc);
    for (auto& [_, f] : fonts)
        DeleteObject(f);
}
void Hud::print(int x, int y, string label, int size, bool center, bool gold) {
    if (label.empty()) return;
    auto text = wide(label);
    if (!fonts.contains(size))
        fonts[size] =
            CreateFontW(-std::max(10, int(size * scale + .5f)), 0, 0, 0, size >= 17 ? FW_BOLD : FW_MEDIUM,
                        FALSE, FALSE, FALSE, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                        ANTIALIASED_QUALITY, DEFAULT_PITCH, L"Malgun Gothic");
    auto old = SelectObject(dc, fonts[size]);
    SIZE extent{};
    GetTextExtentPoint32W(dc, text.c_str(), int(text.size()), &extent);
    if (center) x -= extent.cx / 2;
    SetTextColor(dc, gold ? RGB(255, 214, 126) : RGB(255, 247, 225));
    TextOutW(dc, x, y, text.c_str(), int(text.size()));
    SelectObject(dc, old);
}
void Hud::diamond(int x, int y, int r, bool full) {
    int h = int(r * .72f);
    POINT xy[] = {{x, y - r}, {x + h, y}, {x, y + r}, {x - h, y}};
    auto pen = CreatePen(PS_SOLID, std::max(1, int(scale * 1.5f)), RGB(255, 220, 152));
    auto brush = CreateSolidBrush(RGB(255, 211, 89));
    auto a = SelectObject(dc, pen);
    auto b = SelectObject(dc, full ? brush : GetStockObject(HOLLOW_BRUSH));
    Polygon(dc, xy, 4);
    SelectObject(dc, a);
    SelectObject(dc, b);
    DeleteObject(pen);
    DeleteObject(brush);
}
// Race instruments are drawn at the output resolution, independent of scene supersampling.
const void* Hud::race(const World& w) {
    const auto& s = w.state;
    const auto& route = w.course;
    auto phase = s.str("phase");
    bool ready = phase == "ready", summary = w.won;
    float W = width / scale, mid = W * .5f;
    const COLORREF snow = RGB(248, 251, 253), aqua = RGB(103, 255, 214), yellow = RGB(238, 255, 94),
                   coal = RGB(13, 20, 27), red = RGB(255, 80, 52);
    auto x = [&](float v) { return LONG(roundf(v * scale)); };
    auto text = [&](float left, float top, const string& str, int px, COLORREF tint, int alignment = 0,
                    bool italic = false, bool outline = false, float maxWidth = 0) {
        const bool korean = w.yard && std::any_of(str.begin(), str.end(), [](unsigned char ch){return ch >= 128;});
        int k = px + 1000 + (italic ? 500 : 0) + (korean ? 2000 : 0);
        if (!fonts.contains(k))
            fonts[k] = CreateFontW(-std::max(10L, x(float(px))), 0, 0, 0, px >= 18 ? 800 : 600, italic, FALSE,
                                   FALSE, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                                   ANTIALIASED_QUALITY, DEFAULT_PITCH, korean ? L"Malgun Gothic" : L"Bahnschrift");
        auto old = SelectObject(dc, fonts[k]);
        auto label = wide(str);
        SIZE b{};
        GetTextExtentPoint32W(dc, label.c_str(), int(label.size()), &b);
        // GDI clamps fonts to ten pixels on small windows. Measure the
        // resulting glyphs so inventory captions stay inside their own slot.
        if(maxWidth>0&&b.cx>x(maxWidth)){
            SIZE dots{};
            GetTextExtentPoint32W(dc,L"…",1,&dots);
            int fit=0;
            GetTextExtentExPointW(dc,label.c_str(),int(label.size()),std::max(0L,x(maxWidth)-dots.cx),&fit,nullptr,&b);
            label.resize(fit);
            while(!label.empty()&&label.back()==L' ')label.pop_back();
            label+=L"…";
            GetTextExtentPoint32W(dc,label.c_str(),int(label.size()),&b);
        }
        int p = x(left) - alignment * b.cx / 2;
        if (outline) {
            SetTextColor(dc, RGB(12, 28, 42));
            int edge = std::max(1L, x(1.3f));
            for (int i : {-edge, 0, edge})
                for (int j : {-edge, 0, edge})
                    if (i || j) TextOutW(dc, p + i, x(top) + j, label.c_str(), int(label.size()));
        } else if (tint != coal) {
            SetTextColor(dc, RGB(3, 8, 12));
            TextOutW(dc, p + 1, x(top) + 2, label.c_str(), int(label.size()));
        }
        SetTextColor(dc, tint);
        TextOutW(dc, p, x(top), label.c_str(), int(label.size()));
        SelectObject(dc, old);
    };
    auto block = [&](float l, float t, float r, float b, COLORREF tint, float slant = 0) {
        if (slant == 0 && w.yard) {
            RECT bounds{x(l), x(t), x(r), x(b)};
            SetDCBrushColor(dc,tint);
            FillRect(dc, &bounds, static_cast<HBRUSH>(GetStockObject(DC_BRUSH)));
            return;
        }
        POINT pts[] = {{x(l + slant), x(t)}, {x(r + slant), x(t)}, {x(r), x(b)}, {x(l), x(b)}};
        auto brush = CreateSolidBrush(tint);
        auto a = SelectObject(dc, brush), q = SelectObject(dc, GetStockObject(NULL_PEN));
        Polygon(dc, pts, 4);
        SelectObject(dc, a);
        SelectObject(dc, q);
        DeleteObject(brush);
    };
    auto path = [&](vector<POINT>& xy, COLORREF c, float size) {
        auto pen = CreatePen(PS_SOLID, std::max(1L, x(size)), c);
        auto a = SelectObject(dc, pen);
        Polyline(dc, xy.data(), int(xy.size()));
        SelectObject(dc, a);
        DeleteObject(pen);
    };
    auto clock = [](int ticks) {
        if (!ticks) return string("--:--.---");
        auto ms = ticks * 1000LL / 60;
        return std::to_string(ms / 60000) + ":" + std::to_string(100 + ms / 1000 % 60).substr(1) + "." +
               std::to_string(1000 + ms % 1000).substr(1);
    };
#include "block_hud.inl"
#include "shift_hud.inl"
    int laps = w.data.at("circuit").integer("laps");
    if (ready || summary) {
        for (int j = 0; j < 3; j++)
            block(67 + j * 15, 69, 76 + j * 15, 94, j == 2 ? yellow : aqua, 11);
        text(129, 73, "H A E O N     /     M O T O R S P O R T", 15, snow);
        if (ready) {
            text(63, 219, "01      /      SOLO TIME ATTACK", 18, aqua);
            text(61, 238, "N A R A E", 40, aqua, 0, true);
            text(51, 276, "HORIZON", 87, snow, 0, true);
            text(66, 376, "C O S T A    V E L A", 30, snow);
            text(68, 433, "VENTO GT       /       1.90 KM       /       " + std::to_string(laps) + " LAPS", 17,
                 snow);
            block(63, 512, 297, 572, yellow, 14);
            text(182, 530, "W    /    DRIVE     >>", 22, coal, 1, true);
            text(66, 601, "G    /    WATCH DEMO", 15, snow);
            text(67, 748,
                 "W S   THROTTLE / BRAKE      A D   STEER      SPACE   DRIFT    N   NITRO      C   CAMERA      "
                 "E   RECOVER",
                 15, snow);
        } else {
            text(61, 186, s.yes("demo") ? "DEMO     /     COSTA VELA" : "COSTA VELA     /     TIME ATTACK", 18,
                 aqua);
            text(57, 219, "FINISH", 89, snow, 0, true);
            text(68, 344, "TOTAL    " + clock(s.integer("elapsed")), 36, snow);
            for (int i = 0; i < std::min(5, laps); i++) {
                int t = s.integer("lap" + std::to_string(i + 1));
                text(70, 420 + 43.f * i,
                     "0" + std::to_string(i + 1) + "       " + clock(t) +
                         (t == s.integer("best") ? "     BEST" : ""),
                     23, t == s.integer("best") ? yellow : snow);
            }
            text(69, 707, "R     /     RACE AGAIN", 22, aqua);
        }
    } else {
        block(44, 38, 49, 116, aqua, 8);
        text(71, 37, "L A P", 15, aqua);
        text(68, 57, "0" + std::to_string(s.integer("lap")), 55, snow, 0, true);
        text(141, 82, "/  0" + std::to_string(laps), 22, snow, 0, true);
        text(66, 127, "COSTA  VELA", 15, snow);
        text(W - 46, 34, clock(s.integer("current")), 39, snow, 2, true);
        text(W - 46, 85, "BEST     " + clock(s.integer("best")), 18, aqua, 2);
        text(W - 46, 112, "TOTAL    " + clock(s.integer("elapsed")), 16, snow, 2);
        block(mid - 173, 44, mid + 173, 48, coal);
        block(mid - 173, 44, mid - 173 + 346 * s.num("progress") / route.length, 48, aqua);
        for (int a = 1; a < 3; a++)
            block(mid - 173 + a * 115, 41, mid - 171 + a * 115, 51, snow);
        text(mid, 61,
             s.yes("auto") ? "D E M O     /     G   TO DRIVE"
                           : "S E C T O R    0" + std::to_string(1 + s.integer("sector")),
             14, snow, 1);
        // North-up minimap, derived from the physical centreline.
        V lo = route.path.front(), hi = lo;
        for (auto v : route.path)
            for (int j : {0, 2}) {
                lo[j] = std::min(lo[j], v[j]);
                hi[j] = std::max(hi[j], v[j]);
            }
        V center = (hi + lo) * .5f;
        float zoom = 168.f / std::max(hi.x - lo.x, hi.z - lo.z);
        auto map = [&](V p) {
            return POINT{x(141 + (p.x - center.x) * zoom), x(662 + (p.z - center.z) * zoom)};
        };
        vector<POINT> xy, activePath;
        for (size_t j = 0; j < route.path.size(); j += 3) {
            auto pt = map(route.path[j]);
            xy.push_back(pt);
            if (route.arc[j] <= s.num("progress")) activePath.push_back(pt);
        }
        xy.push_back(xy.front());
        path(xy, coal, 8);
        path(xy, snow, 3);
        if (activePath.size() > 1) path(activePath, aqua, 4);
        auto a = map(w.player.feet);
        float h = s.num("heading");
        vector<POINT> arrow;
        for (float angle : {h - 2.48f, h, h + 2.48f})
            arrow.push_back({a.x + x(sinf(angle) * 10), a.y - x(cosf(angle) * 10)});
        path(arrow, coal, 11);
        path(arrow, yellow, 6);
        float sx = W - 155;
        for (int j = 0; j < 45; j++) {
            float ang = (j * 5.65f - 214) * rad;
            float r = 109;
            vector<POINT> tick;
            for (float d : {r - (j % 5 == 0 ? 19 : 11), r})
                tick.push_back({x(sx + cosf(ang) * d), x(669 + sinf(ang) * d)});
            path(tick, j * 188 < s.num("rpm") ? (j > 37 ? red : aqua) : RGB(105, 123, 127), 4);
        }
        text(mid, 682,
             s.integer("boost") > 0 ? "BOOST"
             : s.yes("drifting")    ? "DRIFT"
                                    : "N   /   NITRO    " + std::to_string(s.integer("nitro")),
             19, s.integer("boost") > 0 || s.yes("drifting") ? yellow : snow, 1, true);
        block(mid - 98, 713, mid + 98, 719, coal);
        float fill = s.integer("boost") > 0 ? s.num("boost") / 132.f : s.num("charge");
        if (fill > .005f) block(mid - 98, 713, mid - 98 + fill * 196, 719, aqua);
        for (int i = 0; i < 3; i++)
            block(mid - 97 + 66 * i, 726, mid - 39 + 66 * i, 734, i < s.integer("nitro") ? yellow : coal, 3);
        int gear = s.integer("gear");
        text(sx, 609, std::to_string(s.integer("speed")), 76, snow, 1, true);
        text(sx, 691, "K M / H", 14, snow, 1);
        block(sx - 21, 719, sx + 12, 756, yellow, 8);
        text(sx, 723, gear < 0 ? "R" : std::to_string(gear), 28, coal, 1, true);
        if (phase == "count" || w.frame - s.integer("start") < 49)
            text(mid, 185, phase == "count" ? std::to_string((s.integer("count") + 49) / 50) : "GO", 103,
                 yellow, 1, true);
        else if (s.yes("wrong"))
            text(mid, 163, "WRONG WAY    /    E", 31, yellow, 1, true);
        else if (w.frame - s.integer("lapFrame", -500) < 145)
            text(mid, 153, "LAP    " + clock(s.integer("last")), 36, aqua, 1, true);
        else if (w.frame - s.integer("splitFrame", -500) < 92)
            text(mid, 153, "SPLIT    " + clock(s.integer("split")), 29, aqua, 1, true);
        if (s.integer("speed") > s.integer("guide") + 6)
            text(mid, 231, "BRAKE     " + std::to_string(s.integer("guide")), 23, yellow, 1, true);
        if (!w.caption().empty()) text(mid, 716, w.caption(), 17, snow, 1);
    }
    if (w.paused) text(mid, 347, "P A U S E      /      P", 36, snow, 1);
    GdiFlush();
    for (int y = 0; y < height; ++y) {
        float edge = sat(1 - std::min(y, height - y) / (245.f * scale));
        for (int i = 0; i < width; ++i) {
            auto& pixel = bits[y * width + i];
            int lum = int(std::max({pixel & 255u, (pixel >> 8) & 255u, (pixel >> 16) & 255u}));
            float gradient = ready || summary ? .9f * (1 - smooth(i / (width * .61f))) : edge * edge * .51f;
            int a = std::max(lum > 8 ? std::min(255, lum * 2) : 0, int(255 * gradient));
            pixel = (pixel & 0xffffffu) | (uint32_t(a) << 24);
        }
    }
    return bits;
}
const void* Hud::draw(const World& w) {
    if (w.yard && !w.hud && !w.paused && !w.yard->palette) {
        if (cache == "hidden") return nullptr;
        cache = "hidden";
        blockEffects = {};
        std::memset(bits, 0, size_t(width) * height * 4);
        return bits;
    }
    auto& h = w.data.at("hud");
    string msg = w.caption();
    int count = int(w.state.num(h.str("counter", "score")));
    string id = J(A{w.hud, w.won, w.paused, w.objective, w.prompt, msg, count, w.yaw, w.player.feet.json(),
                    w.data.str("revision"), w.data.str("title")})
                    .dump();
    for (auto& target : h.at("targets").items()) {
        auto& e = w.entities.at(target.text());
        if (e.loaded && e.visible) id += e.id;
    }
    if (w.yard) id += w.state.dump() + (w.yard->desktopFullscreen ? "full" : "window");
    if ((w.yard || w.settings().yes("afterglow") || w.data.has("circuit")) && !w.won) id += std::to_string(w.frame);
    if (id == cache) return nullptr;
    cache = id;
    blockEffects = {};
    std::memset(bits, 0, size_t(width) * height * 4);
    if (!w.hud && !(w.yard && (w.paused || w.yard->palette))) return bits;
    if (w.yard || w.settings().yes("afterglow") || w.data.has("circuit")) return race(w);
    auto u = [&](float a) { return int(a * scale + .5f); };
    int mid = width / 2;
    if (w.won) {
        diamond(mid, height / 2 - u(100), u(17), true);
        print(mid, height / 2 - u(64), h.str("chapter", w.data.str("title")), 18, true, true);
        print(mid, height / 2 - u(22), h.str("ending", "COMPLETE"), 40, true);
        if (w.data.has("gallery")) print(mid, height / 2 + u(28), msg, 21, true, true);
        print(mid, height / 2 + u(65), "R     /     다시 시작", 16, true);
    } else {
        print(u(47), u(31), h.str("chapter", w.data.str("title")), 17, false, true);
        print(u(46), u(59), w.objective, 25);
        for (int i = 0; i < h.integer("count"); i++)
            diamond(u(54 + 28.f * i), u(114), u(9), i < count);
        if (h.yes("compass", true)) {
            for (int i = 0; i < 24; i++) {
                float a = std::remainder(i * pi / 12 + w.yaw * rad, tau);
                if (fabsf(a) > .63f) continue;
                int x = mid + u(a * 313);
                if (i % 6 == 0)
                    print(x, u(39), string(1, "NESW"[i / 6]), 14, true);
                else {
                    RECT rr{x, u(44), x + u(2), u(50)};
                    FillRect(dc, &rr, HBRUSH(GetStockObject(WHITE_BRUSH)));
                }
            }
            for (auto& target : h.at("targets").items()) {
                auto& e = w.entities.at(target.text());
                if (!e.visible || !e.loaded) continue;
                auto dir = e.pos - w.player.feet;
                float a = std::remainder(atan2f(dir.x, -dir.z) + w.yaw * rad, tau);
                diamond(mid + u(std::clamp(a, -.7f, .7f) * 313), u(30), u(6), true);
            }
        }
        if (!w.shot.has("sequence") && h.yes("reticle", true)) {
            int r = std::max(2, u(2.4f));
            Ellipse(dc, mid - r, height / 2 - r, mid + r + 1, height / 2 + r + 1);
        }
        print(u(46), height - u(54),
              h.str("help", "WASD   이동       SHIFT   달리기       SPACE   점프       E   상호작용"), 15);
        print(width - u(152), height - u(54), h.str("location"), 15, true);
        if (!w.prompt.empty())
            print(mid, height / 2 + u(50), (w.data.has("gallery") ? "" : "[ E ]   ") + w.prompt, 19, true);
        if (!msg.empty()) print(mid, height - u(149), msg, 21, true, true);
        if (w.paused) print(mid, height / 2 - u(72), "P   /   일시 정지", 25, true);
    }
    GdiFlush();
    // Convert text coverage and a restrained edge fade into premultiplied BGRA.
    for (int y = 0; y < height; y++) {
        float edge = sat(1 - std::min(y, height - 1 - y) / (180 * scale));
        int a = w.won ? 126 : int(166 * edge * edge);
        for (int x = 0; x < width; x++) {
            uint32_t& p = bits[y * width + x];
            int lum = int(std::max({p & 255u, (p >> 8) & 255u, (p >> 16) & 255u}));
            p = (p & 0xffffffu) | (uint32_t(lum + a * (255 - lum) / 255) << 24);
        }
    }
    return bits;
}

struct Sound::Mixer {
    static constexpr int frames = 1024;
    struct Clip {
        int rate = 0, channels = 0;
        vector<int16_t> samples;
    };
    struct Voice {
        AudioEvent event;
        double cursor = 0;
    };
    std::map<string, Clip> clips;
    vector<Voice> voices;
    HWAVEOUT out = nullptr;
    WAVEHDR headers[4]{};
    int16_t buffers[4][frames * 2]{};
    Mixer() {
        WAVEFORMATEX fmt{WAVE_FORMAT_PCM, 2, 44100, 44100 * 4, 4, 16, 0};
        if (waveOutOpen(&out, WAVE_MAPPER, &fmt, 0, 0, CALLBACK_NULL) != MMSYSERR_NOERROR) {
            out = nullptr;
            return;
        }
        for (int i = 0; i < 4; i++) {
            auto& h = headers[i];
            h.lpData = (LPSTR)buffers[i];
            h.dwBufferLength = sizeof(buffers[i]);
            waveOutPrepareHeader(out, &h, sizeof(h));
        }
    }
    ~Mixer() {
        if (out) {
            waveOutReset(out);
            for (auto& h : headers)
                waveOutUnprepareHeader(out, &h, sizeof(h));
            waveOutClose(out);
        }
    }
    void load(const World& w, const string& key) {
        if (clips.contains(key)) return;
        auto bytes = bytesOf(w.asset(key));
        require(bytes.size() > 36 && bytes.substr(0, 4) == "RIFF" && bytes.substr(8, 4) == "WAVE",
                "Invalid WAV");
        Clip c;
        auto u16 = [&](size_t i) {
            uint16_t v;
            memcpy(&v, &bytes[i], 2);
            return v;
        };
        auto u32 = [&](size_t i) {
            uint32_t v;
            memcpy(&v, &bytes[i], 4);
            return v;
        };
        for (size_t k = 12; k + 8 <= bytes.size();) {
            string id = bytes.substr(k, 4);
            size_t n = u32(k + 4);
            k += 8;
            require(n <= bytes.size() - k, "Short WAV chunk");
            if (id == "fmt " && n >= 16) {
                require(u16(k) == 1 && u16(k + 14) == 16, "Use PCM16 WAV");
                c.channels = u16(k + 2);
                c.rate = int(u32(k + 4));
            } else if (id == "data") {
                c.samples.resize(n / 2);
                memcpy(c.samples.data(), bytes.data() + k, n / 2 * 2);
            }
            k += n + (n & 1);
        }
        require(c.rate > 0 && (c.channels == 1 || c.channels == 2) && c.samples.size() >= size_t(c.channels),
                "Empty WAV");
        clips[key] = std::move(c);
    }
    void update(World& w) {
        if (!out) return;
        for (auto& snd : w.sounds) {
            load(w, snd.asset);
            voices.push_back({snd, 0});
        }
        for (int j = 0; j < 4; j++) {
            auto& h = headers[j];
            if (h.dwFlags & WHDR_INQUEUE) continue;
            float buf[frames * 2]{};
            auto view = w.camera();
            for (auto it = voices.begin(); it != voices.end();) {
                auto& e = it->event;
                auto& clip = clips.at(e.asset);
                float gain = powf(10.f, e.db * .05f), pan = 0;
                float rate = 1;
                if (w.settings().yes("afterglow") && e.loop) {
                    bool driving = w.state.yes("motorOn");
                    if (e.asset == "motor") {
                        rate = std::clamp(w.state.num("rpm", 950) / 3000, .31f, 2.8f);
                        gain *= driving ? .49f + .51f * w.state.num("load") : 0;
                    }
                    if (e.asset == "air") gain *= sat(w.state.num("speed") / 140);
                    if (e.asset == "radio") gain *= driving && !w.state.yes("radioOff") ? 1 : 0;
                    if (e.asset == "skid") gain *= driving ? w.state.num("scrub") : 0;
                    if (e.asset == "siren")
                        gain *= w.state.yes("alert")
                                    ? sat(1 - (vec(w.state.at("patrol")) - w.player.feet).len() / 81)
                                    : 0;
                    if (w.paused) gain *= .2f;
                }
                if (w.data.has("circuit") && e.loop) {
                    if (e.asset == "motor") {
                        rate = std::clamp(w.state.num("rpm", 950) / 3000, .31f, 2.9f);
                        gain *= .48f + .52f * sat(w.state.num("load"));
                    } else if (e.asset == "air")
                        gain *= sat(w.state.num("speed") / 172);
                    else if (e.asset == "skid")
                        gain *= w.state.num("scrub");
                    if (w.won) gain *= .075f;
                }
                if (!e.entity.empty()) {
                    auto& source = w.entity(e.entity);
                    if (!source.loaded) {
                        it = voices.erase(it);
                        continue;
                    }
                    V d = source.pos - view.eye;
                    gain *= source.visible ? sat(1 - d.len() / e.range) : 0;
                    pan = dot(d.unit(), view.horizontal);
                }
                auto total = clip.samples.size() / clip.channels;
                for (int i = 0; i < frames && !w.paused; i++) {
                    if (it->cursor >= total) {
                        if (!e.loop) break;
                        it->cursor = fmod(it->cursor, double(total));
                    }
                    size_t sample = size_t(it->cursor) * clip.channels;
                    buf[2 * i] += gain * clip.samples[sample] * sqrtf(sat((1 - pan) * .5f));
                    buf[2 * i + 1] +=
                        gain * clip.samples[sample + clip.channels - 1] * sqrtf(sat((1 + pan) * .5f));
                    it->cursor += clip.rate * rate / 44100.0;
                }
                if (it->cursor >= total && !e.loop)
                    it = voices.erase(it);
                else
                    ++it;
            }
            for (int i = 0; i < frames * 2; i++)
                buffers[j][i] = int16_t(std::clamp(buf[i], -32767.f, 32767.f));
            waveOutWrite(out, &h, sizeof(h));
        }
    }
};
Sound::Sound(bool enabled) {
    if (enabled) mixer = std::make_unique<Mixer>();
}
Sound::~Sound() = default;
void Sound::update(World& w) {
    if (mixer) mixer->update(w);
    w.sounds.clear();
}
void Sound::clear() {
    if (mixer) {
        mixer->voices.clear();
        mixer->clips.clear();
    }
}

Window::Window(int w, int h, const string& title, bool grab) {
    auto module = GetModuleHandleW(nullptr);
    WNDCLASSEXW wc{};
    wc.cbSize = sizeof(wc);
    wc.hInstance = module;
    wc.lpfnWndProc = procedure;
    wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    wc.lpszClassName = L"HaeonNative";
    if (FindResourceW(module, MAKEINTRESOURCEW(IDI_HAEON_BLOCKS), RT_GROUP_ICON)) {
        SetCurrentProcessExplicitAppUserModelID(L"Haeon.Games.Blocks");
        auto icon = [&](int cx, int cy) {
            return static_cast<HICON>(LoadImageW(module, MAKEINTRESOURCEW(IDI_HAEON_BLOCKS), IMAGE_ICON,
                                                GetSystemMetrics(cx), GetSystemMetrics(cy), LR_SHARED));
        };
        wc.hIcon = icon(SM_CXICON, SM_CYICON);
        wc.hIconSm = icon(SM_CXSMICON, SM_CYSMICON);
    }
    RegisterClassExW(&wc);
    DWORD style = WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX;
    RECT rect{0, 0, w, h};
    AdjustWindowRect(&rect, style, FALSE);
    handle = CreateWindowExW(0, wc.lpszClassName, wide(title).c_str(), style, CW_USEDEFAULT, CW_USEDEFAULT,
                             rect.right - rect.left, rect.bottom - rect.top, nullptr, nullptr, module, this);
    require(handle != nullptr, "Create window failed");
    if (wc.hIcon) SendMessageW(handle, WM_SETICON, ICON_BIG, reinterpret_cast<LPARAM>(wc.hIcon));
    if (wc.hIconSm) SendMessageW(handle, WM_SETICON, ICON_SMALL, reinterpret_cast<LPARAM>(wc.hIconSm));
    RAWINPUTDEVICE raw{1, 2, 0, handle};
    RegisterRawInputDevices(&raw, 1, sizeof(raw));
    if (title.find("AFTERGLOW") != string::npos) {
        RECT desktop{};
        SystemParametersInfoW(SPI_GETWORKAREA, 0, &desktop, 0);
        SetWindowPos(handle, nullptr, (desktop.right + desktop.left - rect.right + rect.left) / 2,
                     (desktop.bottom + desktop.top - rect.bottom + rect.top) / 2, 0, 0,
                     SWP_NOSIZE | SWP_NOZORDER);
    }
    ShowWindow(handle, SW_SHOW);
    UpdateWindow(handle);
    if (grab) lock(true);
}
Window::~Window() {
    lock(false);
    if (handle) DestroyWindow(handle);
}
void Window::lock(bool yes) {
    if (locked == yes) return;
    locked = yes;
    if (yes) {
        RECT r;
        GetClientRect(handle, &r);
        MapWindowPoints(handle, nullptr, (POINT*)&r, 2);
        ClipCursor(&r);
        ShowCursor(FALSE);
    } else {
        ClipCursor(nullptr);
        ShowCursor(TRUE);
    }
    dx = dy = 0;
}
void Window::toggleFullscreen() {
    // Borderless on the window's own monitor. No display mode changes.
    RECT bounds{};
    LONG_PTR style=windowStyle;
    if (!fullscreen) {
        MONITORINFO monitor{};
        monitor.cbSize=sizeof(monitor);
        if (!GetMonitorInfoW(MonitorFromWindow(handle, MONITOR_DEFAULTTONEAREST), &monitor) ||
            !GetWindowRect(handle, &windowBounds)) return;
        windowStyle=GetWindowLongPtrW(handle, GWL_STYLE);
        style=(windowStyle & ~LONG_PTR(WS_OVERLAPPEDWINDOW)) | WS_POPUP;
        bounds=monitor.rcMonitor;
    } else {
        bounds=windowBounds;
    }
    bool capture=locked;
    if (capture) lock(false);
    auto previous=SetWindowLongPtrW(handle, GWL_STYLE, style);
    if (previous && SetWindowPos(handle, HWND_TOP, bounds.left, bounds.top, bounds.right-bounds.left,
                                 bounds.bottom-bounds.top, SWP_FRAMECHANGED | SWP_NOOWNERZORDER)) {
        fullscreen=!fullscreen;
    } else if (previous) {
        SetWindowLongPtrW(handle, GWL_STYLE, previous);
    }
    if (capture && focus) lock(true);
}

LRESULT CALLBACK Window::procedure(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    auto self = reinterpret_cast<Window*>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));
    if (msg == WM_NCCREATE) {
        self = (Window*)((CREATESTRUCTW*)lp)->lpCreateParams;
        SetWindowLongPtrW(hwnd, GWLP_USERDATA, LONG_PTR(self));
    }
    if (self) switch (msg) {
        case WM_CLOSE:
            self->open = false;
            return 0;
        case WM_KILLFOCUS:
            self->focus = false;
            self->lock(false);
            memset(self->held, 0, sizeof(self->held));
            return 0;
        case WM_SETFOCUS:
            self->focus = true;
            return 0;
        case WM_LBUTTONDOWN:
            self->clickAt = {short(LOWORD(lp)), short(HIWORD(lp))};
            self->held[VK_LBUTTON] = self->edge[VK_LBUTTON] = true;
            if (!self->choosing) self->lock(true);
            return 0;
        case WM_MBUTTONDOWN:
            self->edge[VK_MBUTTON]=true;
            return 0;
        case WM_MOUSEWHEEL:
            self->scroll+=GET_WHEEL_DELTA_WPARAM(wp);
            return 0;
        case WM_RBUTTONDOWN:
            self->held[VK_RBUTTON] = self->edge[VK_RBUTTON] = true;
            return 0;
        case WM_LBUTTONUP:
        case WM_RBUTTONUP:
            self->held[msg == WM_LBUTTONUP ? VK_LBUTTON : VK_RBUTTON] = false;
            return 0;
        case WM_KEYDOWN:
            if (wp < 256 && !self->held[wp]) {
                self->held[wp] = self->edge[wp] = true;
                if (wp == VK_ESCAPE && !self->workshop) {
                    if (self->locked)
                        self->lock(false);
                    else
                        self->open = false;
                }
            }
            return 0;
        case WM_KEYUP:
            if (wp < 256) self->held[wp] = false;
            return 0;
        case WM_INPUT:
            if (self->locked && self->focus) {
                RAWINPUT in{};
                UINT n = sizeof(in);
                if (GetRawInputData((HRAWINPUT)lp, RID_INPUT, &in, &n, sizeof(RAWINPUTHEADER)) != UINT(-1) &&
                    in.header.dwType == RIM_TYPEMOUSE) {
                    self->dx += in.data.mouse.lLastX;
                    self->dy += in.data.mouse.lLastY;
                }
            }
            break;
        }
    return DefWindowProcW(hwnd, msg, wp, lp);
}
void Window::pump() {
    MSG msg;
    while (PeekMessageW(&msg, nullptr, 0, 0, PM_REMOVE)) {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }
}
bool Window::pressed(int key) {
    bool value = edge[key];
    edge[key] = false;
    return value;
}
void Window::workshopMenu(World& w) {
    workshop = true;
    auto& y = *w.yard;
    if (pressed(VK_F11)) toggleFullscreen();
    if(y.voyage.cover){
        if(!choosing){choosing=true;lock(false);}
        return;
    }
    if (!focus && y.chargingThrow) y.cancelThrow();
    if (pressed(VK_ESCAPE)) {
        if(!w.local.empty()&&w.marketOpen){w.marketOpen=false;return;}
        if (y.aimThrow) y.cancelThrow();
        if(y.quests.open||y.bagOpen||y.bigMap){
            if(!w.local.empty()){edge[VK_ESCAPE]=false;edge[VK_TAB]=y.bagOpen;edge['K']=y.quests.open;edge['M']=y.bigMap;return;}
            if(y.shelf)y.closeShelf();
            y.quests.open=y.bagOpen=y.bigMap=false;
            y.sharedState(w);
        }else if (y.palette)
            y.palette = false;
        else if (w.paused && w.state.yes("helpOpen"))
            w.state["helpOpen"] = false;
        else {
            w.paused = !w.paused;
            w.state["helpOpen"] = false;
        }
        edge[VK_LBUTTON] = false;
    }
    if (w.paused && pressed(VK_LBUTTON)) {
        RECT rect{};
        GetClientRect(handle, &rect);
        auto p = clickAt;
        float a = 810.f / std::max(1L, rect.bottom), px = (p.x - rect.right * .5f) * a, py = p.y * a;
        if (fabsf(px) < 166) {
            if (w.state.yes("helpOpen")) {
                if (py > 656 && py < 715) w.state["helpOpen"] = false;
            } else if (py >= y.pauseTop && py < y.pauseTop + 7*y.pausePitch) {
                int n = int(py - y.pauseTop) / y.pausePitch;
                if ((int(py) - y.pauseTop) % y.pausePitch < y.pauseButtonHeight) {
                    if (n == 0) w.paused = false;
                    if (n == 1) w.state["helpOpen"] = true;
                    if(!w.local.empty()&&n==5){w.exitRoom=true;return;}
                    if (n == 2 && w.local.empty()) {
                        edge[VK_F5] = true;
                        w.paused = false;
                    }
                    if (n == 3 && w.local.empty()) {
                        edge[VK_F9] = true;
                        w.paused = false;
                    }
                    if (n == 4) toggleFullscreen();
                    if(n==5 && w.data.at("blocks").yes("castle")){
                        y.switchWorld(w,!y.voyage.active);
                        w.paused=false;
                        edge[VK_LBUTTON]=false;
                    }
                    if (n == 6) open = false;
                }
            }
        }
    }
    y.desktopFullscreen=fullscreen;
    bookCursor=y.voyage.hasGuide()&&!y.inScene()&&!y.palette&&!y.bagOpen&&!y.bigMap&&!w.paused&&
               (y.quests.open||bookPress||(GetKeyState(VK_MENU)&0x8000));
    if(!focus||!bookCursor)bookPress=0;
    bool cursor = y.palette || w.paused || y.bagOpen || bookCursor;
    if (choosing != cursor) {
        choosing = cursor;
        lock(!cursor && focus);
        dx = dy = scroll = 0;
    }
    if (w.paused) {
        for (int k : {VK_MBUTTON, VK_RBUTTON, VK_CANCEL, VK_SPACE, 69, 71, 70})
            edge[k] = false;
    }
}
Input Window::readInput(World& w) {
    if(w.yard&&w.yard->voyage.cover){
        Input start;
        bool survival=pressed(VK_RETURN)||pressed('1'),yard=pressed('2'),multi=pressed('3');
        if(pressed(VK_LBUTTON)){
            RECT rect{};GetClientRect(handle,&rect);
            float scale=810.f/std::max(1L,rect.bottom),W=rect.right*scale;
            float x=clickAt.x*scale-W*.079f,y=clickAt.y*scale;
            if(x>=0&&x<=std::min(350.f,W*.38f)){
                survival=y>=431&&y<=505;
                yard=y>=517&&y<=591;
                multi=y>=603&&y<=677;
            }
        }
        if(survival||yard||multi){
            start.buttons={multi?"Multi":yard?"Yard":"Story"};
            memset(edge,0,sizeof(edge));dx=dy=0;
        }
        return start;
    }
    if(!w.local.empty()&&w.yard&&w.state.yes("multiplayer")){
#include "block_trade_input.inl"
    }
    float sensitivity = .124f * (w.yard&&!w.yard->voyage.active ? w.yard->aimSensitivity() : 1.f);
    w.yaw = std::remainder(w.yaw - dx * sensitivity, 360.f);
    w.pitch = std::clamp(w.pitch - dy * sensitivity, -89.f, 89.f);
    dx = dy = 0;
    Input keys{float(held['D'] - held['A']), float(held['W'] - held['S']), held[VK_SHIFT], pressed(VK_SPACE),
               pressed('E')};
    if (w.data.has("gallery") && pressed(VK_LBUTTON)) keys.use = true;
    if (w.yard) {
        keys.eHeld = held['E'];
        keys.gHeld = held['G'];
        keys.fireHeld = held[VK_LBUTTON];
        keys.scopeHeld = held[VK_RBUTTON];
        keys.push = held[VK_CONTROL];
        keys.wheel = scroll / WHEEL_DELTA;
        scroll %= WHEEL_DELTA;
        if(bookCursor){
            bool down=pressed(VK_LBUTTON);
            keys.fireHeld=keys.scopeHeld=false;
            auto& log=w.yard->quests;
            if(down){
                RECT rect{};GetClientRect(handle,&rect);
                float unit=810.f/std::max(1L,rect.bottom);
                float x=clickAt.x*unit,y=clickAt.y*unit;
                if(log.open){
                    float offset=x-rect.right*.5f*unit;
                    if(offset>317&&y>=78&&y<=159)keys.buttons.push_back("Close");
                    else if(w.yard->tale.page>=0){
                        int row=w.yard->journalHit(offset,y);
                        if(row>=0){keys.hover=240+row;keys.buttons.push_back("LMB");}
                        else if(y>=663&&y<730)keys.buttons.push_back(offset<0?"Prev":"Next");
                    }
                }else if(x>=22&&x<=74&&y>=222&&y<=274)bookPress=GetTickCount64();
            }
            if(bookPress){
                if(log.open)bookPress=0;
                else if(GetTickCount64()-bookPress>=500){keys.buttons.push_back("K");bookPress=0;}
                else if(!held[VK_LBUTTON]){keys.buttons.push_back("QuestToggle");bookPress=0;}
            }
        }
        if (pressed(VK_MBUTTON)) keys.buttons.push_back("MMB");
        if(pressed(VK_TAB))keys.buttons.push_back("Tab");
        if(w.yard->bagOpen&&keys.wheel&&w.yard->atBench){
            RECT rect{};GetClientRect(handle,&rect);POINT pt{};GetCursorPos(&pt);ScreenToClient(handle,&pt);
            if((pt.x-rect.right*.5f)*810.f/std::max(1L,rect.bottom)>127)keys.hover=90;
        }
        if(w.yard->bagOpen&&edge[VK_LBUTTON]){
            RECT rect{};GetClientRect(handle,&rect);
            float scale=810.f/std::max(1L,rect.bottom);
            keys.hover=w.yard->bagAt((clickAt.x-rect.right*.5f)*scale,clickAt.y*scale);
        }
        if (w.yard->palette) {
            RECT rect{};
            GetClientRect(handle, &rect);
            auto p = clickAt;
            if (!edge[VK_LBUTTON]) {
                GetCursorPos(&p);
                ScreenToClient(handle, &p);
            }
            float scale = 810.f / std::max(1L, rect.bottom);
            keys.hover = (w.yard->item() == BlockYard::Gun ? BlockYard::gunCell : BlockYard::cellAt)((p.x - rect.right * .5f) * scale, p.y * scale);
            keys.side = keys.forward = 0;
            keys.jump = keys.use = false;
        }
        if (w.yard->swimming || !w.state.str("driver").empty()) keys.jump = held[VK_SPACE];
        if (pressed(VK_LBUTTON)) keys.buttons.push_back("LMB");
        if (pressed(VK_RBUTTON)) keys.buttons.push_back("RMB");
        if (pressed(VK_DELETE)) keys.buttons.push_back("Delete");
        for (char k : string("123456789BCVZGXFHLYUIMNRKT"))
            if (pressed(k)) keys.buttons.push_back(k=='L'?"TravelNext":string(1,k));
        return keys;
    }
    if (w.data.has("circuit") || (w.settings().yes("afterglow") && w.state.yes("motorOn"))) {
        keys.side = std::clamp(keys.side + float(held[VK_RIGHT] - held[VK_LEFT]), -1.f, 1.f);
        keys.forward = std::clamp(keys.forward + float(held[VK_UP] - held[VK_DOWN]), -1.f, 1.f);
        keys.jump = held[VK_SPACE];
        XINPUT_STATE pad{};
        auto now = GetTickCount64();
        if (focus && now >= pollAfter) {
            if (XInputGetState(0, &pad) == ERROR_SUCCESS) {
                auto& p = pad.Gamepad;
                float stick = p.sThumbLX / 32768.f;
                stick = std::copysign(sat((fabsf(stick) - .13f) / .87f), stick);
                if (fabsf(stick) > fabsf(keys.side)) keys.side = stick;
                float pedal = (int(p.bRightTrigger) - int(p.bLeftTrigger)) / 255.f;
                if (!keys.forward && fabsf(pedal) > .05f) keys.forward = pedal;
                WORD down = p.wButtons & ~lastPad;
                keys.jump |= bool(p.wButtons & XINPUT_GAMEPAD_A);
                keys.use |= bool(down & XINPUT_GAMEPAD_B);
                if (down & XINPUT_GAMEPAD_Y) keys.buttons.push_back("C");
                if (down & XINPUT_GAMEPAD_X) keys.buttons.push_back("G");
                if (down & XINPUT_GAMEPAD_RIGHT_SHOULDER) keys.buttons.push_back("N");
                lastPad = p.wButtons;
            } else {
                lastPad = 0;
                pollAfter = now + 1000;
            }
        }
    }
    for (auto& [letter, action] : w.data.at("bindings").fields())
        if (letter.size() == 1 && pressed((unsigned char)letter[0])) keys.buttons.push_back(letter);
    return keys;
}
} // namespace hn
