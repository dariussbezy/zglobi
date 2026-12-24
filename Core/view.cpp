// Tot ce se vede: fundal, pahar, bile, fete, interfata.
#include <algorithm>
#include <cmath>
#include <cstdio>

#include "game.h"

namespace zg {

static const Color kTier[kTiers][2] = {
    {hex(0x5C95F5), hex(0x2A55C9)},  // Afina
    {hex(0x97D64B), hex(0x4C9A1C)},  // Kiwi
    {hex(0xB577EA), hex(0x7431AE)},  // Pruna
    {hex(0xF4525C), hex(0xB4183A)},  // Cireasa
    {hex(0xFF9C3D), hex(0xDB5B0C)},  // Portocala
    {hex(0xFFDC3E), hex(0xE09A00)},  // Lamaie
    {hex(0x3EDDBB), hex(0x0B8F80)},  // Menta
    {hex(0xFF86BC), hex(0xD63684)},  // Zmeura
    {hex(0xB9743F), hex(0x6C3412)},  // Cola
    {hex(0xF6F0FC), hex(0xB6A3DB)},  // Perla
    {hex(0x43359A), hex(0x120B3C)},  // Cosmos
    {hex(0xFFC94A), hex(0xE07A1C)},  // Curcubeu
};
Color tierColor(int t) { return kTier[t][0]; }
Color tierDeep(int t) { return kTier[t][1]; }
const char* tierName(int t, int lang) {
    static const char* n[2][kTiers] = {
        {"Afină", "Kiwi", "Prună", "Cireașă", "Portocală", "Lămâie", "Mentă", "Zmeură", "Cola", "Perlă", "Cosmos", "Curcubeu"},
        {"Blueberry", "Kiwi", "Plum", "Cherry", "Orange", "Lemon", "Mint", "Raspberry", "Cola", "Pearl", "Cosmos", "Rainbow"}};
    return n[lang ? 1 : 0][t];
}
static float skinOf(int t) { return t == 10 ? kCosmos : t == 11 ? kRainbow : t == 9 ? kPearl : kPlain; }

const Theme& theme(bool night) {
    static const Theme day = {hex(0xDCE7F6), hex(0xF3F6FB), hex(0xFFFFFF, 0.75f), hex(0x232C5E), hex(0x39458A), hex(0x171E45), hex(0x1F2858), hex(0x6B78A8), hex(0xF7F9FD), hex(0x1F2858), hex(0x6B78A8), hex(0x8FA9D6, 0.55f), hex(0xFFFFFF, 0.95f)};
    static const Theme night_ = {hex(0x121737), hex(0x283063), hex(0x5A67B8, 0.28f), hex(0x0A0D22), hex(0x2B3570), hex(0x04061A), hex(0xEEF2FF), hex(0x97A3D8), hex(0x232B5A), hex(0xEEF2FF), hex(0x9FABDD), hex(0x8EA0E6, 0.34f), hex(0xDCE5FF, 0.60f)};
    return night ? night_ : day;
}
static const Color kSun = hex(0xFFD23F), kSunLip = hex(0xDE9A00), kInk = hex(0x1F2858), kRose = hex(0xF4466E);

std::string Game::num(int v) const {
    std::string s = std::to_string(v), o;
    int n = (int)s.size();
    for (int i = 0; i < n; i++) {
        if (i && (n - i) % 3 == 0 && s[i - 1] != '-') o += set.lang ? ',' : '.';
        o += s[i];
    }
    return o;
}

static float backOut(float t) {
    t = clampf(t, 0, 1) - 1;
    return 1 + t * t * (2.4f * t + 1.4f);
}
static float easeOut(float t) {
    t = 1 - clampf(t, 0, 1);
    return 1 - t * t * t;
}

// ---------------------------------------------------------------- fetele

// Un loc pe suprafata unei bile: fie bila moale din fizica, fie una desenata simplu.
struct Skinner {
    const Blob* b = nullptr;
    Vec2 at;
    float sx = 1, sy = 1, R = 1, u = 1, tilt = 0;
    Vec2 origin;  // pentru bile moi: conversia lume -> ecran
    Vec2 operator()(float x, float y) const {
        if (!b) return {at.x + x * R * sx, at.y + y * R * sy};
        Vec2 p = blobMap(*b, x, y, tilt);
        return {origin.x + p.x * u, origin.y + p.y * u};
    }
};

struct Look {
    float ex, ey, ew, eh;
    int mouth;
    float mw, my;
};
enum { mSmile, mTooth, mSleepy, mGrump, mOpen, mSour, mSmirk, mCat, mTache, mCalm, mAwe, mGrin };
static const Look kLook[kTiers] = {
    {0.30f, 0.02f, 0.105f, 0.135f, mSmile, 0.13f, 0.26f},
    {0.34f, -0.04f, 0.100f, 0.130f, mTooth, 0.20f, 0.24f},
    {0.31f, 0.00f, 0.100f, 0.125f, mSleepy, 0.11f, 0.30f},
    {0.30f, 0.02f, 0.095f, 0.125f, mGrump, 0.16f, 0.36f},
    {0.33f, -0.06f, 0.085f, 0.115f, mOpen, 0.22f, 0.17f},
    {0.31f, 0.00f, 0.080f, 0.110f, mSour, 0.21f, 0.32f},
    {0.30f, -0.02f, 0.080f, 0.110f, mSmirk, 0.18f, 0.27f},
    {0.35f, 0.02f, 0.080f, 0.115f, mCat, 0.17f, 0.21f},
    {0.29f, -0.08f, 0.075f, 0.100f, mTache, 0.30f, 0.18f},
    {0.28f, 0.02f, 0.070f, 0.085f, mCalm, 0.12f, 0.25f},
    {0.36f, 0.02f, 0.080f, 0.105f, mAwe, 0.075f, 0.32f},
    {0.31f, -0.06f, 0.078f, 0.108f, mGrin, 0.29f, 0.14f},
};

static void curve(DrawList& d, const Skinner& m, float cx, float cy, float w, float bend, float width, Color c, float skew = 0) {
    Vec2 p[15];
    for (int i = 0; i < 15; i++) {
        float t = i / 7.0f - 1;
        p[i] = m(cx + t * w, cy + (1 - t * t) * bend + t * skew);
    }
    d.polyline(p, 15, width, c);
}

// Gura deschisa: jumatate de disc cu limba.
static void openMouth(DrawList& d, const Skinner& m, float cx, float cy, float w, float h, Color ink, Color tongue, bool teeth) {
    const int n = 12;
    uint32_t k = d.vert(m(cx, cy + h * 0.35f), 0, 0, ink, ink, 0);
    for (int i = 0; i <= n; i++) {
        float a = kPi * i / n;
        d.vert(m(cx + std::cos(a) * w, cy + std::sin(a) * h), 0, 0, ink, ink, 0);
        if (i) d.tri(k, k + i, k + i + 1);
    }
    d.tri(k, k + n + 1, k + 1);
    Vec2 rim[n + 1];
    for (int i = 0; i <= n; i++) {
        float a = kPi * i / n;
        rim[i] = m(cx + std::cos(a) * w, cy + std::sin(a) * h);
    }
    float th = std::max(1.0f, m.R * m.u * 0.045f);
    d.polyline(rim, n + 1, th, ink, true);
    Vec2 tp = m(cx, cy + h * 0.72f);
    d.ellipse(tp, w * 0.52f * m.R * m.u * m.sx, h * 0.26f * m.R * m.u * m.sy, tongue);
    if (teeth) {
        Vec2 a = m(cx - w * 0.78f, cy + 0.01f), b = m(cx + w * 0.78f, cy + 0.01f), c = m(cx + w * 0.68f, cy + h * 0.24f), e = m(cx - w * 0.68f, cy + h * 0.24f);
        d.quad(a, b, c, e, hex(0xFFFFFF), hex(0xFFFFFF), hex(0xFFFFFF), hex(0xFFFFFF));
    }
}

static void face(DrawList& d, const Skinner& m, int tier, int mood, float blink, Vec2 gaze) {
    const Look& k = kLook[tier];
    const float R = m.R * m.u;
    Color ink = tier == 10 ? hex(0xF3EEFF) : tier == 9 ? hex(0x4A3B78) : mix(kTier[tier][1], hex(0x140A22), 0.72f);
    Color shine = tier == 10 ? hex(0x2A1E66) : hex(0xFFFFFF);
    Color blush = tier == 9 ? hex(0xFF9CC4, 0.55f) : tier == 3 ? hex(0xFF9A8C, 0.45f) : tier == 10 ? hex(0xE56BC8, 0.45f) : hex(0xFF5C86, 0.38f);
    const float th = std::max(1.3f, R * 0.055f);
    float gx = gaze.x * 0.055f, gy = gaze.y * 0.045f;
    float ew = k.ew, eh = k.eh;
    if (mood == kSurprised) {
        ew *= 1.18f;
        eh *= 1.22f;
    }
    // Obraji.
    if (tier != 5 && tier != 6)
        for (int s = -1; s <= 1; s += 2) {
            Vec2 p = m(s * (k.ex + 0.21f), k.ey + 0.20f);
            d.ellipse(p, 0.105f * R, 0.065f * R, blush);
        }
    if (tier == 6)
        for (int s = -1; s <= 1; s += 2)
            for (int i = 0; i < 3; i++) {
                Vec2 p = m(s * (k.ex + 0.13f + 0.09f * (i % 2 ? 1 : (i ? 2 : 0)) * 0.9f), k.ey + 0.19f + (i == 1 ? 0.07f : 0));
                d.disc(p.x, p.y, R * 0.022f, fade(ink, 0.5f));
            }
    // Ochi.
    int eyes = tier == 10 ? 3 : 2;
    for (int e = 0; e < eyes; e++) {
        float x = e == 2 ? 0 : (e ? k.ex : -k.ex), y = e == 2 ? k.ey - 0.20f : k.ey;
        Vec2 p = m(x + gx, y + gy);
        float w = ew * R, h = eh * R;
        if (mood == kScared) {
            // > <
            int s = e == 2 ? 0 : e ? 1 : -1;
            if (s) {
                Vec2 z[3] = {m(x + s * 0.09f, y - 0.09f), m(x - s * 0.07f, y), m(x + s * 0.09f, y + 0.09f)};
                d.polyline(z, 3, th * 1.15f, ink);
            } else {
                d.disc(p.x, p.y, w * 0.8f, ink);
            }
            continue;
        }
        if (mood == kHappy) {
            curve(d, m, x, y + 0.05f, ew * 1.15f, -0.13f, th * 1.2f, ink);
            continue;
        }
        float lid = 1 - blink;
        if (tier == 2 && mood == kCalm) lid = std::min(lid, 0.52f);
        if (tier == 5 && mood == kCalm) lid = std::min(lid, 0.78f);
        if (lid < 0.22f) {
            curve(d, m, x, y, ew * 1.1f, 0.04f, th, ink);
            continue;
        }
        d.ellipse({p.x, p.y + h * (1 - lid) * 0.5f}, w, std::max(h * lid, th * 0.5f), ink);
        if (lid > 0.45f) {
            float up = h * (1 - lid) * 0.5f;
            d.disc(p.x - w * 0.28f, p.y + up - h * lid * 0.36f, w * 0.36f, shine);
            d.disc(p.x + w * 0.34f, p.y + up + h * lid * 0.34f, w * 0.17f, fade(shine, 0.8f));
        }
        if (tier == 2 && lid < 0.6f) curve(d, m, x, y - 0.005f, ew * 1.35f, 0, th * 0.9f, ink);
        if (tier == 7) {  // gene
            int s = e ? 1 : -1;
            for (int j = 0; j < 2; j++) d.line(m(x + s * (0.065f + j * 0.02f), y - 0.075f + j * 0.05f), m(x + s * (0.135f + j * 0.025f), y - 0.135f + j * 0.075f), th * 0.7f, ink);
        }
    }
    // Sprancene.
    if (tier == 3 && mood != kHappy)
        for (int s = -1; s <= 1; s += 2) d.line(m(s * 0.43f, k.ey - 0.25f), m(s * 0.19f, k.ey - 0.15f), th * 1.25f, ink);
    if (tier == 8)
        for (int s = -1; s <= 1; s += 2) curve(d, m, s * k.ex, k.ey - 0.17f, 0.10f, -0.04f, th * 1.3f, ink);
    // Gura.
    Color tongue = tier == 3 ? hex(0xFF9A9A) : hex(0xFF6F7D);
    if (mood == kSurprised) {
        d.ellipse(m(0, k.my + 0.05f), 0.075f * R, 0.095f * R, ink);
    } else if (mood == kScared) {
        Vec2 z[7];
        for (int i = 0; i < 7; i++) z[i] = m(-0.18f + 0.06f * i, k.my + 0.04f + (i % 2 ? -0.035f : 0.035f));
        d.polyline(z, 7, th, ink);
    } else if (mood == kHappy) {
        openMouth(d, m, 0, k.my - 0.05f, 0.20f, 0.22f, ink, tongue, tier == 11 || tier == 8);
    } else {
        switch (k.mouth) {
            case mSmile: curve(d, m, 0, k.my, k.mw, 0.075f, th, ink); break;
            case mTooth: {
                Vec2 t = m(0.07f, k.my + 0.10f);
                d.rrect(t.x, t.y, R * 0.045f, R * 0.055f, R * 0.018f, hex(0xFFFFFF));
                curve(d, m, 0, k.my, k.mw, 0.085f, th, ink);
                break;
            }
            case mSleepy: curve(d, m, 0, k.my, k.mw, 0.03f, th, ink); break;
            case mGrump: curve(d, m, 0, k.my, k.mw, -0.07f, th, ink); break;
            case mOpen: openMouth(d, m, 0, k.my, k.mw, 0.27f, ink, tongue, false); break;
            case mSour: {
                Vec2 z[7];
                for (int i = 0; i < 7; i++) z[i] = m(-k.mw + k.mw / 3 * i, k.my + (i % 2 ? -0.03f : 0.03f));
                d.polyline(z, 7, th, ink);
                break;
            }
            case mSmirk: curve(d, m, 0.03f, k.my, k.mw, 0.06f, th, ink, -0.05f); break;
            case mCat:
                curve(d, m, -k.mw * 0.5f, k.my, k.mw * 0.5f, 0.07f, th, ink);
                curve(d, m, k.mw * 0.5f, k.my, k.mw * 0.5f, 0.07f, th, ink);
                break;
            case mTache:
                for (int s = -1; s <= 1; s += 2) {
                    Vec2 z[17];
                    float wide[17];
                    for (int i = 0; i < 17; i++) {
                        float t = i / 16.0f;
                        z[i] = m(s * (t * k.mw * 1.05f), k.my + 0.015f + 0.10f * std::sin(t * kPi * 0.95f) - 0.13f * t * t * t);
                        wide[i] = 0.35f + 0.95f * std::sin(std::pow(t, 0.7f) * kPi * 0.93f);
                    }
                    d.polyline(z, 17, th * 2.5f, ink, false, wide);
                    d.disc(z[16].x, z[16].y, th * 0.75f, ink);
                }
                curve(d, m, 0, k.my + 0.18f, 0.09f, 0.04f, th * 0.9f, ink);
                break;
            case mCalm: curve(d, m, 0, k.my, k.mw, 0.05f, th * 0.9f, ink); break;
            case mAwe: d.ellipse(m(0, k.my), k.mw * R, k.mw * 1.15f * R, ink); break;
            case mGrin: openMouth(d, m, 0, k.my, k.mw, 0.28f, ink, tongue, true); break;
        }
    }
}

// Accesorii care depasesc conturul.
static void topping(DrawList& d, const Skinner& m, int tier) {
    float R = m.R * m.u;
    if (tier == 3 || tier == 4) {
        Vec2 a = m(0.02f, -0.94f), b = m(0.05f, -1.12f), c = m(0.16f, tier == 3 ? -1.34f : -1.16f);
        Vec2 st[3] = {a, b, c};
        d.polyline(st, 3, std::max(1.6f, R * 0.075f), hex(0x6B4A1E));
        Vec2 l = m(-0.12f, tier == 3 ? -1.17f : -1.06f), r = m(0.03f, -1.02f);
        d.ellipse(l, R * 0.20f, R * 0.095f, hex(0x4FA82C), std::atan2(r.y - l.y, r.x - l.x) + 0.1f);
    }
    if (tier == 11) {
        const float px[7] = {-0.34f, -0.40f, -0.17f, 0.0f, 0.17f, 0.40f, 0.34f};
        const float py[7] = {-0.86f, -1.24f, -1.07f, -1.34f, -1.07f, -1.24f, -0.86f};
        Vec2 p[7];
        for (int i = 0; i < 7; i++) p[i] = m(px[i], py[i]);
        Color g = hex(0xFFD23F), g2 = hex(0xF0A000);
        Vec2 mid = m(0, -0.86f);
        uint32_t k = d.vert(mid, 0, 0, g2, g2, 0);
        for (int i = 0; i < 7; i++) {
            d.vert(p[i], 0, 0, i % 2 ? g : g2, g, 0);
            if (i) d.tri(k, k + i, k + i + 1);
        }
        d.polyline(p, 7, std::max(1.5f, R * 0.04f), hex(0xC97F00), true);
        for (int i = 1; i < 7; i += 2) d.disc(p[i].x, p[i].y, R * 0.055f, i == 3 ? hex(0xF4466E) : hex(0x5C95F5));
    }
}

void Game::drawBlob(const Blob& b) {
    const int M = std::max(40, std::min(110, b.n * 3));
    const float skin[4] = {skinOf(b.tier), (float)clock, b.mood == kHappy ? clampf(b.moodT - 0.85f, 0, 0.25f) * 2.4f : 0, 0};
    Color c = kTier[b.tier][0], deep = kTier[b.tier][1];
    if (b.overTime > 0.35f) {
        float k = 0.5f + 0.5f * std::sin((float)clock * 14);
        c = mix(c, hex(0xFF3355), 0.35f * k);
    }
    Vec2 ring[111];
    for (int i = 0; i < M; i++) ring[i] = S(blobEdge(b, (float)i / M));
    uint32_t k = d.vert(S(b.c), 0, 0, c, deep, 2, skin);
    float grow = 1.6f / std::max(b.r * L.u, 1.0f);
    for (int i = 0; i < M; i++) {
        float a = 2 * kPi * i / M + b.rot;
        Vec2 t = ring[(i + 1) % M] - ring[(i + M - 1) % M];
        float l = std::max(len(t), 1e-3f);
        Vec2 out{t.y / l, -t.x / l};
        float ca = std::cos(a), sa = std::sin(a);
        d.vert(ring[i], ca, sa, c, deep, 2, skin);
        d.vert(ring[i] + out * 1.6f, ca * (1 + grow), sa * (1 + grow), c, deep, 2, skin);
    }
    for (int i = 0; i < M; i++) {
        uint32_t p = k + 1 + i * 2, q = k + 1 + (i + 1) % M * 2;
        d.tri(k, p, q);
        d.tri(p, p + 1, q + 1);
        d.tri(p, q + 1, q);
    }
    Skinner m;
    m.b = &b;
    m.R = b.r;
    m.u = L.u;
    m.tilt = clampf(b.tilt, -0.5f, 0.5f);
    m.origin = S({0, 0});
    topping(d, m, b.tier);
    face(d, m, b.tier, b.mood, b.blink, b.gaze);
}

void Game::drawOrb(Vec2 at, float r, int tier, bool withFace, float sx, float sy, int mood, float blink) {
    const float skin[4] = {skinOf(tier), (float)clock, 0, 0};
    Color c = kTier[tier][0], deep = kTier[tier][1];
    float e = 1 + 1.6f / std::max(r, 1.0f);
    uint32_t k = d.vert({at.x - r * sx * e, at.y - r * sy * e}, -e, -e, c, deep, 2, skin);
    d.vert({at.x + r * sx * e, at.y - r * sy * e}, e, -e, c, deep, 2, skin);
    d.vert({at.x + r * sx * e, at.y + r * sy * e}, e, e, c, deep, 2, skin);
    d.vert({at.x - r * sx * e, at.y + r * sy * e}, -e, e, c, deep, 2, skin);
    d.tri(k, k + 1, k + 2);
    d.tri(k, k + 2, k + 3);
    if (!withFace) return;
    Skinner m;
    m.at = at;
    m.R = r;
    m.sx = sx;
    m.sy = sy;
    topping(d, m, tier);
    face(d, m, tier, mood, blink, {0, 0.4f});
}

// ---------------------------------------------------------------- pictograme

void Game::icon(int kind, float x, float y, float s, Color c) {
    auto P = [&](float a, float b) { return Vec2{x + a * s, y + b * s}; };
    float w = s * 0.20f;
    auto arrow = [&](Vec2 a, Vec2 b) {
        d.line(a, b, w, c);
        Vec2 v = b - a;
        float l = std::max(len(v), 0.01f);
        v = v * (s * 0.42f / l);
        Vec2 n{-v.y, v.x};
        Vec2 h[3] = {b - v + n * 0.95f, b, b - v - n * 0.95f};
        d.polyline(h, 3, w, c);
    };
    switch (kind) {
        case kSwap:
            arrow(P(-0.8f, -0.38f), P(0.8f, -0.38f));
            arrow(P(0.8f, 0.42f), P(-0.8f, 0.42f));
            break;
        case kShake: {
            Vec2 j[4] = {P(-0.55f, -0.6f), P(-0.38f, 0.62f), P(0.38f, 0.62f), P(0.55f, -0.6f)};
            d.polyline(j, 4, w, c);
            d.disc(x, y + 0.22f * s, 0.24f * s, c);
            d.arc({x, y}, s * 1.0f, -0.55f, 0.55f, w * 0.85f, c);
            d.arc({x, y}, s * 1.0f, kPi - 0.55f, kPi + 0.55f, w * 0.85f, c);
            break;
        }
        case kWiden: {
            d.line(P(-0.30f, -0.72f), P(-0.16f, 0.72f), w, c);
            d.line(P(0.30f, -0.72f), P(0.16f, 0.72f), w, c);
            arrow(P(-0.55f, 0), P(-1.08f, 0));
            arrow(P(0.55f, 0), P(1.08f, 0));
            break;
        }
        case kPopOne: {
            d.disc(x, y, 0.34f * s, c);
            for (int i = 0; i < 8; i++) {
                float a = i * kPi / 4 + kPi / 8;
                Vec2 v{std::cos(a), std::sin(a)};
                d.line(P(v.x * 0.62f, v.y * 0.62f), P(v.x * 0.92f, v.y * 0.92f), w, c);
            }
            break;
        }
        case kIconPause:
            d.line(P(-0.34f, -0.5f), P(-0.34f, 0.5f), w * 1.6f, c);
            d.line(P(0.34f, -0.5f), P(0.34f, 0.5f), w * 1.6f, c);
            break;
        case kIconGear: {
            d.ring(x, y, s * 0.62f, s * 0.30f, c);
            for (int i = 0; i < 8; i++) {
                float a = i * kPi / 4;
                Vec2 v{std::cos(a), std::sin(a)};
                d.line(P(v.x * 0.60f, v.y * 0.60f), P(v.x * 0.86f, v.y * 0.86f), s * 0.25f, c);
            }
            break;
        }
        case kIconHelp: d.text(kDisplay, "?", x, y + s * 0.72f, s * 2.0f, c, kCenter); break;
        case kIconClose:
            d.line(P(-0.5f, -0.5f), P(0.5f, 0.5f), w * 1.2f, c);
            d.line(P(0.5f, -0.5f), P(-0.5f, 0.5f), w * 1.2f, c);
            break;
        case kIconClock:
            d.ring(x, y, s * 0.82f, w, c);
            d.line(P(0, 0), P(0, -0.45f), w, c);
            d.line(P(0, 0), P(0.32f, 0.12f), w, c);
            break;
        case kIconLeaf:
            d.ellipse(P(0.02f, -0.05f), s * 0.80f, s * 0.42f, c, -0.75f);
            d.line(P(-0.45f, 0.45f), P(-0.72f, 0.75f), w, c);
            break;
        case kIconCup: {
            Vec2 j[4] = {P(-0.72f, -0.68f), P(-0.48f, 0.68f), P(0.48f, 0.68f), P(0.72f, -0.68f)};
            d.polyline(j, 4, w, c);
            d.disc(P(-0.10f, 0).x, P(0, 0.30f).y, s * 0.27f, c);
            break;
        }
    }
}

// ---------------------------------------------------------------- piese de interfata

bool Game::button(int action, float x, float y, float hw, float hh) {
    buttons.push_back({action, x, y, hw, hh});
    return pressed == action;
}

void Game::bigButton(int action, float x, float y, float hw, float hh, const std::string& label, Color fill, Color lip, Color ink, float size) {
    float u = L.u;
    bool down = button(action, x, y, hw, hh);
    float depth = 6 * u, off = down ? depth * 0.75f : 0;
    float sq = down ? 1.012f : 1;
    d.rrect(x, y + depth, hw, hh, hh * 0.82f, lip);
    d.rrect(x, y + off, hw * sq, hh, hh * 0.82f, mix(fill, hex(0xFFFFFF), 0.14f), fill);
    d.rrect(x, y + off - hh * 0.62f, hw * 0.86f, hh * 0.11f, hh * 0.11f, hex(0xFFFFFF, 0.40f));
    while (size > 10 && DrawList::textWidth(kDisplay, label, size * u) > hw * 1.72f) size -= 1;
    d.text(kDisplay, label, x, y + off + DrawList::capHeight(kDisplay, size * u) / 2, size * u, ink, kCenter);
}

void Game::toggle(int action, float y, const std::string& label, bool on, const Theme& t) {
    float u = L.u, x = L.cx;
    button(action, x, y, 138 * u, 22 * u);
    d.text(kUI, label, x - 130 * u, y + 6 * u, 17 * u, t.cardInk);
    float kx = x + 106 * u;
    d.rrect(kx, y, 25 * u, 15 * u, 15 * u, on ? hex(0x2FC08E) : mix(t.cardSoft, t.card, 0.45f));
    d.disc(kx + (on ? 10 : -10) * u, y, 11.5f * u, hex(0xFFFFFF));
}

// ---------------------------------------------------------------- scena

void Game::drawBackdrop(const Theme& t) {
    float W = L.W, H = L.H;
    d.quad({0, 0}, {W, 0}, {W, H}, {0, H}, t.wallTop, t.wallTop, t.wallBottom, t.wallBottom);
    d.disc(L.cx, L.floorY - w.height * 0.55f * L.u, 150 * L.u, t.halo, 130 * L.u);
    if (run.turboT > 0 && screen == kPlay) {
        float k = std::min(1.0f, run.turboT) * (0.75f + 0.25f * std::sin((float)clock * 6));
        d.disc(L.cx, L.floorY - w.height * 0.4f * L.u, 170 * L.u, hex(0xFFC21A, 0.42f * k), 150 * L.u);
    }
}

void Game::drawJarBack(const Theme& t) {
    float h = w.height, u = L.u;
    Vec2 a = S({-w.topHalf, -h}), b = S({w.topHalf, -h}), c = S({w.floorHalf, 0}), e = S({-w.floorHalf, 0});
    Color hi = set.night ? hex(0xB9C6FF, 0.05f) : hex(0xFFFFFF, 0.30f), lo = set.night ? hex(0xB9C6FF, 0.13f) : hex(0xBCD0F0, 0.42f);
    d.quad(a, b, c, e, hi, hi, lo, lo);
    // Umbra paharului pe blat.
    d.rrect(L.cx, L.floorY + 9 * u, (w.floorHalf + 16) * u, 4 * u, 4 * u, fade(t.well, 0.45f), fade(t.well, 0.45f), 9 * u);
    // Lumina colorata pe care jeleul o lasa pe perete, prin sticla.
    for (auto& bl : w.blobs) {
        Vec2 p = S(bl.c + Vec2{bl.r * 0.18f, bl.r * 0.26f});
        d.disc(p.x, p.y, bl.r * u * 0.92f, fade(kTier[bl.tier][set.night ? 0 : 1], set.night ? 0.22f : 0.26f), bl.r * u * 0.38f);
    }
}

void Game::drawJarFront(const Theme& t) {
    float h = w.height, u = L.u, th = 9;
    Vec2 lt = S({-w.topHalf - th / 2, -h}), lb = S({-w.floorHalf - th / 2, th / 2 - 1});
    Vec2 rt = S({w.topHalf + th / 2, -h}), rb = S({w.floorHalf + th / 2, th / 2 - 1});
    Vec2 j[4] = {lt, lb, rb, rt};
    Color g = t.glass;
    if (widenT > 0) g = mix(g, hex(0x3EDDBB, 0.8f), std::min(1.0f, widenT) * (widenT < 3 ? 0.5f + 0.5f * std::sin((float)clock * 12) : 1));
    // Contur rotunjit la colturi.
    Vec2 p[22];
    int n = 0;
    p[n++] = j[0];
    for (int c = 1; c <= 2; c++) {
        Vec2 in = j[c - 1] - j[c], out = j[c + 1] - j[c];
        in = in * (9 * u / len(in));
        out = out * (9 * u / len(out));
        for (int i = 0; i <= 7; i++) {
            float s = i / 7.0f;
            p[n++] = j[c] + in * ((1 - s) * (1 - s)) + out * (s * s);
        }
    }
    p[n++] = j[3];
    d.polyline(p, n, th * u, g);
    Vec2 q[22];
    for (int i = 0; i < n; i++) q[i] = p[i] + Vec2{i < n / 2 ? -2.6f * u : 2.6f * u, i > 4 && i < n - 5 ? 2.2f * u : 0};
    d.line(q[0], p[1] + Vec2{-2.6f * u, 0}, 1.8f * u, fade(t.glassEdge, t.glassEdge.a * 0.9f));
    d.line(q[n - 1], p[n - 2] + Vec2{2.6f * u, 0}, 1.8f * u, fade(t.glassEdge, t.glassEdge.a * 0.9f));
    // Buza.
    d.disc(lt.x, lt.y, th * 0.72f * u, mix(g, fade(t.glassEdge, 1), 0.35f));
    d.disc(rt.x, rt.y, th * 0.72f * u, mix(g, fade(t.glassEdge, 1), 0.35f));
    // Reflexia lunga de pe sticla.
    Vec2 r0 = S({-w.topHalf + 15, -h + 34}), r1 = S({-w.wallX(-h * 0.46f) + 13, -h * 0.46f});
    d.line(r0, r1, 5 * u, hex(0xFFFFFF, set.night ? 0.12f : 0.5f));
    Vec2 r2 = S({-w.wallX(-h * 0.40f) + 12.6f, -h * 0.40f}), r3 = S({-w.wallX(-h * 0.35f) + 12, -h * 0.35f});
    d.line(r2, r3, 5 * u, hex(0xFFFFFF, set.night ? 0.10f : 0.42f));

    if (screen == kPlay) {
        // Linia de umplere.
        float ly = lineY(), hw = w.wallX(ly) - 7;
        float k = danger > 0.1f ? 0.55f + 0.45f * std::sin((float)clock * (10 + danger * 14)) : 0;
        Color c = mix(fade(t.soft, 0.42f), hex(0xF4263F, 1), danger > 0.1f ? clampf(danger * 1.5f, 0.4f, 1) * (0.6f + 0.4f * k) : 0);
        for (float x = -hw + 4; x < hw - 4; x += 15) d.line(S({x, ly}), S({std::min(x + 7, hw - 2), ly}), (danger > 0.1f ? 3.2f : 2.2f) * u, c);
        if (danger > 0.25f && !ending) {
            Vec2 at = S({0, ly - 25});
            float left = std::max(0.0f, 2.6f * (1 - danger));
            char buf[16];
            std::snprintf(buf, sizeof buf, "%.1f", left);
            d.text(kDisplay, buf, at.x, at.y + 8 * u, 30 * u, hex(0xF4263F), kCenter);
        }
    }
}

void Game::drawAim(const Theme& t) {
    if (screen != kPlay || !run.active || ending || targeting) return;
    float R = kRadius[run.cur], u = L.u;
    float lim = dropLimit(run.cur), x = clampf(dropLag, -lim, lim), y0 = dropY();
    if (cool < 0.25f && panel == kNone) {
        // Unde ar atinge bila prima data.
        float hit = -R;
        for (auto& b : w.blobs) {
            float dx = std::fabs(b.c.x - x), sum = b.r + R;
            if (dx < sum && b.age > 0.3f) hit = std::min(hit, b.c.y - std::sqrt(sum * sum - dx * dx));
        }
        float a = aiming ? 0.75f : 0.34f;
        float shift = std::fmod((float)clock * 22, 14.0f);
        bool quiet = tutorial < 2 && !aiming;  // punctele ar trece prin textul de inceput
        for (float y = y0 + R + 8 + shift; y < hit - 4 && !quiet; y += 14) {
            Vec2 p = S({x, y});
            float k = clampf((y - y0 - R) / 30, 0, 1);
            d.disc(p.x, p.y, 1.9f * u, fade(t.soft, a * k));
        }
        if (aiming) {
            Vec2 p = S({x, hit});
            d.ring(p.x, p.y, R * u, 2 * u, fade(kTier[run.cur][1], 0.55f));
        }
    }
    float s = backOut(heldT / 0.28f);
    if (heldT > 0) {
        float lean = clampf(std::fabs(dropV) / 1600, 0, 0.16f), breathe = 0.022f * std::sin((float)clock * 4.2f);
        Vec2 p = S({x, y0});
        bool bl = std::fmod((float)clock, 3.4f) < 0.12f;
        drawOrb(p, R * u * s, run.cur, true, 1 + lean + breathe, 1 - lean - breathe, kCalm, bl ? 1.0f : 0.0f);
    }
}

void Game::drawEffects() {
    float u = L.u;
    for (auto& r : ripples) {
        Vec2 p = S(r.p);
        float k = easeOut(r.t);
        d.ring(p.x, p.y, (r.r * (0.9f + 0.55f * k)) * u, 5 * (1 - k) * u + 0.5f, fade(r.c, (1 - r.t) * 0.8f));
    }
    for (auto& q : drips) {
        Vec2 p = S(q.p);
        float k = 1 - q.t / q.life;
        d.disc(p.x, p.y, q.r * u * (0.4f + 0.6f * k), fade(q.c, std::min(1.0f, k * 3)));
        d.disc(p.x - q.r * 0.3f * u, p.y - q.r * 0.3f * u, q.r * 0.25f * u * k, hex(0xFFFFFF, 0.8f * k));
    }
}

static void drawPopups(Game& g) {
    float u = g.L.u;
    Color halo = g.set.night ? hex(0x10143A) : hex(0xFFFFFF);
    for (auto& p : g.popups) {
        float in = backOut(p.t / 0.22f), out = clampf((1.25f - p.t) / 0.35f, 0, 1);
        float size = p.size * u * in;
        if (size < 2) continue;
        Vec2 at = g.S(p.at + Vec2{0, -34 * easeOut(p.t / 1.1f)});
        float half = DrawList::textWidth(kDisplay, p.s, size) / 2 + 10 * u;
        at.x = clampf(at.x, half, g.L.W - half);
        Color c = g.set.night ? mix(p.c, hex(0xFFFFFF), 0.45f) : p.c;
        g.d.text(kDisplay, p.s, at.x, at.y + size * 0.35f, size, fade(halo, out * 0.95f), kCenter, 3.0f * u);
        g.d.text(kDisplay, p.s, at.x, at.y + size * 0.35f, size, fade(c, out), kCenter);
    }
}

void Game::drawHud(const Theme& t) {
    float u = L.u, y = L.hudY, left = L.cx - 176 * u, right = L.cx + 176 * u;
    std::string s = num((int)std::lround(shown));
    float size = 46;
    while (size > 24 && DrawList::textWidth(kDisplay, s, size * u) > 190 * u) size -= 2;
    d.text(kDisplay, s, left, y + 38 * u, size * u, t.ink);
    d.text(kUI, std::string(T("Record ", "Best ")) + num(best[run.mode]), left + 2 * u, y + 60 * u, 15 * u, t.soft);

    // Pauza.
    float px = right - 22 * u, py = y + 24 * u;
    bool down = button(kActPause, px, py, 24 * u, 24 * u);
    d.rrect(px, py, 22 * u, 22 * u, 13 * u, fade(t.ink, down ? 0.24f : 0.11f));
    icon(kIconPause, px, py, 13 * u, t.ink);

    // Urmatoarea bila.
    float nx = px - 62 * u;
    d.disc(nx, py, 27 * u, fade(t.ink, 0.08f));
    float nr = std::min(kRadius[run.next] * 0.72f, 20.0f) * u;
    if (run.active) drawOrb({nx, py}, nr * backOut(0.3f + heldT * 3), run.next, true);
    d.text(kUI, T("urmează", "next"), nx, y + 65 * u, 13 * u, t.soft, kCenter);

    if (run.mode == kTimed) {
        int sec = (int)std::ceil(run.timeLeft);
        char buf[16];
        std::snprintf(buf, sizeof buf, "%d:%02d", sec / 60, sec % 60);
        bool hot = run.timeLeft < 10 && run.active;
        float beat = hot ? 1 + 0.14f * (1 - std::fmod(1 - std::fmod(run.timeLeft, 1.0f), 1.0f)) : 1;
        d.text(kDisplay, buf, right, y + 92 * u, 26 * u * beat, hot ? kRose : t.ink, kRight);
    }
}

void Game::drawCounter(const Theme& t) {
    float W = L.W, u = L.u, y = L.counterY;
    d.quad({0, y}, {W, y}, {W, L.H}, {0, L.H}, t.counter, t.counter, mix(t.counter, t.well, 0.6f), mix(t.counter, t.well, 0.6f));
    d.quad({0, y}, {W, y}, {W, y + 3.5f * u}, {0, y + 3.5f * u}, t.counterLip, t.counterLip, t.counterLip, t.counterLip);
    if (screen != kPlay) return;

    // Bara turbo.
    float hw = 172 * u, ty = L.turboY + 3 * u, hh = 6.5f * u;
    d.rrect(L.cx, ty, hw, hh, hh, t.well);
    float f = clampf(run.turbo, 0, 1);
    if (f > 0.005f) {
        float w2 = std::max(hh, hw * f);
        bool hot = run.turboT > 0;
        Color a = hot ? mix(hex(0xFFE98A), hex(0xFFB400), 0.5f + 0.5f * std::sin((float)clock * 9)) : hex(0xFFD23F);
        d.rrect(L.cx - hw + w2, ty, w2, hh, hh, a, hex(0xFF9D1E));
        d.rrect(L.cx - hw + w2, ty - hh * 0.42f, std::max(w2 - 6 * u, 0.5f), hh * 0.18f, hh * 0.18f, hex(0xFFFFFF, 0.55f));
    }
    // Sirul evolutiei.
    float slot = 352 * u / kTiers;
    for (int i = 0; i < kTiers; i++) {
        float x = L.cx - 176 * u + slot * (i + 0.5f), r = (8.0f + i * 0.52f) * u * (1 + 0.6f * discT[i]);
        float sy = L.stripY;
        if (seen >> i & 1) {
            drawOrb({x, sy}, r, i, false);
        } else {
            d.disc(x, sy, r, t.well);
            d.text(kDisplay, "?", x, sy + 5.2f * u, 15 * u, t.counterLip, kCenter);
        }
    }
    // Abilitati.
    for (int i = 0; i < kAbilities; i++) {
        float x = L.cx + (i - 1.5f) * 89 * u, ay = L.abilY;
        bool active = (i == kPopOne && targeting) || (i == kWiden && widenT > 0) || (i == kShake && shakeT > 0);
        bool have = run.abil[i] > 0 || active;
        bool down = button(kActAbility0 + i, x, ay, 40 * u, 29 * u);
        float b = bump[i];
        float ox = b < 0 ? std::sin(b * 26) * 5 * u : 0, k = b > 0 ? 1 + 0.18f * b : 1;
        Color fill = active ? kSun : have ? hex(0x4C5BB8) : mix(t.counter, t.counterLip, 0.45f);
        Color lip = active ? kSunLip : have ? hex(0x2E3A85) : mix(t.counter, t.counterLip, 0.15f);
        Color ink = active ? kInk : hex(0xFFFFFF, have ? 1 : 0.34f);
        float off = down ? 3.5f * u : 0;
        d.rrect(x + ox, ay + 5 * u, 38 * u * k, 27 * u * k, 17 * u, lip);
        d.rrect(x + ox, ay + off, 38 * u * k, 27 * u * k, 17 * u, mix(fill, hex(0xFFFFFF), 0.10f), fill);
        icon(i, x + ox, ay + off, 13 * u * k, ink);
        // Cate mai ai.
        float bx = x + ox + 32 * u, by = ay + off - 23 * u;
        d.disc(bx, by, 11.5f * u, t.counter);
        d.disc(bx, by, 9.5f * u, run.abil[i] > 0 ? kSun : t.counterLip);
        d.text(kDisplay, std::to_string(run.abil[i]), bx, by + 5.4f * u, 15 * u, run.abil[i] > 0 ? kInk : fade(hex(0xFFFFFF), 0.6f), kCenter);
        if (i == kWiden && widenT > 0) {
            float f2 = widenT / 12;
            d.rrect(x, ay + off + 20 * u, 24 * u * f2, 2 * u, 2 * u, kInk);
        }
    }
}

static void wrapText(DrawList& d, Font f, const std::string& s, float x, float y, float size, float width, float lead, Color c, Align al) {
    std::string line, word;
    auto flush = [&]() {
        d.text(f, line, x, y, size, c, al);
        y += lead;
        line.clear();
    };
    for (size_t i = 0; i <= s.size(); i++) {
        if (i == s.size() || s[i] == ' ') {
            std::string t = line.empty() ? word : line + " " + word;
            if (!line.empty() && DrawList::textWidth(f, t, size) > width) {
                flush();
                line = word;
            } else {
                line = t;
            }
            word.clear();
        } else {
            word += s[i];
        }
    }
    if (!line.empty()) flush();
}

void Game::drawMenu(const Theme& t) {
    float u = L.u, W = L.W;
    // Titlul: fiecare litera salta ca jeleul.
    const char* name = "zglobi";
    static const int tint[6] = {3, 4, 6, 0, 2, 7};
    float size = 104 * u, total = DrawList::textWidth(kDisplay, name, size), x = L.cx - total / 2;
    float ty = L.top + 134 * u;
    for (int i = 0; i < 6; i++) {
        std::string ch(1, name[i]);
        float k = (float)clock * 2.1f - i * 0.55f, hop = std::pow(std::max(0.0f, std::sin(k)), 6.0f);
        float cw = DrawList::textWidth(kDisplay, ch, size);
        float y = ty - hop * 10 * u;
        Color c = kTier[tint[i]][0], dc = kTier[tint[i]][1];
        d.text(kDisplay, ch, x, y + 5 * u, size, dc, kLeft, 1.5f * u);
        d.text(kDisplay, ch, x, y, size, c, kLeft, 1.5f * u);
        x += cw;
    }
    // Setari si ajutor.
    float right = L.cx + 176 * u, iy = L.top + 14 * u;
    struct { int act, ic; float x; } top[2] = {{kActSettings, kIconGear, right - 20 * u}, {kActHelp, kIconHelp, L.cx - 156 * u}};
    for (auto& b : top) {
        bool down = button(b.act, b.x, iy, 24 * u, 24 * u);
        d.rrect(b.x, iy, 21 * u, 21 * u, 13 * u, fade(t.ink, down ? 0.24f : 0.11f));
        icon(b.ic, b.x, iy, 12 * u, t.ink);
    }

    // Moduri.
    static const char* modes[2][3] = {{"Clasic", "2 minute", "Relax"}, {"Classic", "2 minutes", "Relax"}};
    static const int ic[3] = {kIconCup, kIconClock, kIconLeaf};
    float my = L.counterY + 36 * u, hw = 172 * u, cell = hw * 2 / 3;
    d.rrect(L.cx, my, hw, 22 * u, 22 * u, t.well);
    for (int i = 0; i < 3; i++) {
        float cx = L.cx + (i - 1) * cell;
        button(kActMode0 + i, cx, my, cell / 2 - 4, 22 * u);
        bool on = i == mode;
        if (on) d.rrect(cx, my, cell / 2 - 3 * u, 19 * u, 19 * u, hex(0x4C5BB8));
        Color c = hex(0xFFFFFF, on ? 1 : 0.62f);
        float tw = DrawList::textWidth(kUI, modes[set.lang][i], 15 * u);
        icon(ic[i], cx - tw / 2 - 5 * u, my, 8 * u, c);
        d.text(kUI, modes[set.lang][i], cx - tw / 2 + 9 * u, my + 5.4f * u, 15 * u, c);
    }
    bool cont = !saved[mode].empty();
    float by = my + 62 * u;
    if (cont) {
        bigButton(kActPlay, L.cx - 47 * u, by, 125 * u, 28 * u, T("Continuă", "Continue"), kSun, kSunLip, kInk, 28);
        bigButton(kActNew, L.cx + 128 * u, by, 44 * u, 28 * u, T("Nou", "New"), hex(0x4C5BB8), hex(0x2E3A85), hex(0xFFFFFF), 21);
    } else {
        bigButton(kActPlay, L.cx, by, 172 * u, 28 * u, T("Joacă", "Play"), kSun, kSunLip, kInk, 30);
    }
    static const char* blurb[2][3] = {
        {"Unește la nesfârșit, cât încape în pahar", "Cât de mult aduni în două minute?", "Fără final: ce dă pe dinafară se sparge"},
        {"Keep merging for as long as the jar holds", "How much can you score in two minutes?", "No game over: whatever overflows just pops"}};
    std::string line = best[mode] > 0 ? std::string(T("Recordul tău: ", "Your best: ")) + num(best[mode]) : blurb[set.lang][mode];
    d.text(kUI, line, L.cx, by + 53 * u, 14.5f * u, hex(0xFFFFFF, 0.72f), kCenter);
    (void)W;
}

void Game::drawPanel(const Theme& t) {
    if (panel == kNone) return;
    buttons.clear();  // panoul acopera tot
    float u = L.u, in = clampf(panelT / 0.18f, 0, 1);
    Color veil = hex(0x0B0F2A, 0.58f * in);
    d.quad({0, 0}, {L.W, 0}, {L.W, L.H}, {0, L.H}, veil, veil, veil, veil);
    float hh = (panel == kOver ? 226 : panel == kHelp ? 282 : panel == kSettings ? 212 : 172) * u;
    float cy = L.top + (L.H - L.top - L.bottom) * 0.48f, hw = 160 * u;
    d.origin = {L.cx, cy};
    d.zoom = 0.82f + 0.18f * backOut(panelT / 0.30f);
    d.alpha = in;
    d.rrect(L.cx, cy + 10 * u, hw, hh, 30 * u, hex(0x060920, 0.35f), hex(0x060920, 0.35f), 22 * u);
    d.rrect(L.cx, cy, hw, hh, 30 * u, t.card);
    float top = cy - hh;
    auto title = [&](const char* s) { d.text(kDisplay, s, L.cx, top + 50 * u, 32 * u, t.cardInk, kCenter); };
    Color quiet = mix(t.card, t.cardInk, 0.10f), quietLip = mix(t.card, t.cardInk, 0.22f);

    if (panel == kPause) {
        title(T("Pauză", "Paused"));
        bigButton(kActResume, L.cx, top + 100 * u, 130 * u, 27 * u, T("Continuă", "Resume"), kSun, kSunLip, kInk, 25);
        bigButton(kActRestart, L.cx, top + 170 * u, 130 * u, 24 * u, T("Ia-o de la capăt", "Start over"), quiet, quietLip, t.cardInk, 20);
        bigButton(kActSettings, L.cx, top + 233 * u, 130 * u, 24 * u, T("Setări", "Settings"), quiet, quietLip, t.cardInk, 20);
        bigButton(kActMenu, L.cx, top + 296 * u, 130 * u, 24 * u, T("Salvează și ieși", "Save and quit"), quiet, quietLip, t.cardInk, 20);
    } else if (panel == kSettings) {
        title(T("Setări", "Settings"));
        float y = top + 96 * u, s = 48 * u;
        toggle(kActSound, y, T("Sunete", "Sound effects"), set.sound, t);
        toggle(kActMusic, y + s, T("Muzică", "Music"), set.music, t);
        toggle(kActHaptics, y + 2 * s, T("Vibrații", "Haptics"), set.haptics, t);
        toggle(kActNight, y + 3 * s, T("Temă de noapte", "Night theme"), set.night, t);
        float ly = y + 4 * s;
        button(kActLang, L.cx, ly, 138 * u, 22 * u);
        d.text(kUI, T("Limbă", "Language"), L.cx - 130 * u, ly + 6 * u, 17 * u, t.cardInk);
        d.rrect(L.cx + 86 * u, ly, 45 * u, 16 * u, 16 * u, quiet);
        d.text(kUI, T("Română", "English"), L.cx + 86 * u, ly + 5.5f * u, 15 * u, t.cardInk, kCenter);
        bigButton(kActClose, L.cx, top + hh * 2 - 50 * u, 130 * u, 25 * u, T("Gata", "Done"), kSun, kSunLip, kInk, 24);
    } else if (panel == kHelp) {
        title(T("Cum se joacă", "How to play"));
        float y = top + 98 * u;
        drawOrb({L.cx - 96 * u, y}, 19 * u, 1, true);
        d.text(kDisplay, "+", L.cx - 58 * u, y + 9 * u, 28 * u, t.cardSoft, kCenter);
        drawOrb({L.cx - 20 * u, y}, 19 * u, 1, true);
        d.text(kDisplay, "=", L.cx + 22 * u, y + 9 * u, 28 * u, t.cardSoft, kCenter);
        drawOrb({L.cx + 78 * u, y}, 28 * u, 2, true, 1 + 0.05f * std::sin((float)clock * 7), 1 - 0.05f * std::sin((float)clock * 7), kHappy);
        wrapText(d, kUI, T("Trage ca să țintești și ridică degetul ca să-i dai drumul. Două la fel se unesc. Nu trece de linie!", "Drag to aim, lift your finger to drop. Two of a kind merge. Stay below the line!"), L.cx, y + 58 * u, 15.5f * u, 268 * u, 21 * u, t.cardInk, kCenter);
        static const char* what[2][5] = {
            {"Schimbă bila cu următoarea", "Scutură paharul", "Lărgește paharul 12 secunde", "Sparge o bilă la alegere", "Bara plină pornește Turbo: puncte duble, bilele la fel se atrag și primești o abilitate."},
            {"Swap with the next ball", "Shake the jar", "Widen the jar for 12 seconds", "Pop any ball you choose", "A full bar starts Turbo: double points, matching balls attract, and you get an ability."}};
        float iy = y + 148 * u;
        for (int i = 0; i < 4; i++) {
            float yy = iy + i * 42 * u;
            d.rrect(L.cx - 118 * u, yy, 22 * u, 17 * u, 11 * u, hex(0x4C5BB8));
            icon(i, L.cx - 118 * u, yy, 9 * u, hex(0xFFFFFF));
            d.text(kUI, what[set.lang][i], L.cx - 84 * u, yy + 5.5f * u, 15.5f * u, t.cardInk);
        }
        float ty = iy + 4 * 42 * u + 2 * u;
        d.rrect(L.cx, ty - 8 * u, 134 * u, 5 * u, 5 * u, quiet);
        d.rrect(L.cx - 34 * u, ty - 8 * u, 100 * u, 5 * u, 5 * u, hex(0xFFD23F), hex(0xFF9D1E));
        wrapText(d, kUI, what[set.lang][4], L.cx, ty + 20 * u, 14.5f * u, 272 * u, 19 * u, t.cardSoft, kCenter);
        bigButton(kActClose, L.cx, top + hh * 2 - 46 * u, 130 * u, 25 * u, T("Am înțeles", "Got it"), kSun, kSunLip, kInk, 24);
    } else if (panel == kOver) {
        title(timeUp ? T("Timpul a expirat", "Time's up") : T("Paharul e plin!", "The jar is full!"));
        float k = easeOut((panelT - 0.25f) / 0.9f);
        std::string s = num((int)std::lround(run.score * k));
        d.text(kDisplay, s, L.cx, top + 122 * u, 62 * u, t.cardInk, kCenter);
        if (record || (best[run.mode] == run.score && run.score > 0)) {
            float r = backOut((panelT - 1.0f) / 0.3f);
            if (panelT > 1.0f) {
                d.rrect(L.cx, top + 152 * u, 62 * u * r, 14 * u * r, 14 * u, kRose);
                d.text(kDisplay, T("Record nou!", "New best!"), L.cx, top + 152 * u + 5.5f * u * r, 16 * u * r, hex(0xFFFFFF), kCenter);
            }
        } else {
            d.text(kUI, std::string(T("Record ", "Best ")) + num(best[run.mode]), L.cx, top + 156 * u, 16 * u, t.cardSoft, kCenter);
        }
        float oy = top + 226 * u, bob = std::sin((float)clock * 5) * 0.04f;
        drawOrb({L.cx - 84 * u, oy}, 38 * u, run.top, true, 1 + bob, 1 - bob, kHappy);
        float tx = L.cx - 28 * u;
        auto stat = [&](float y, const char* label, const std::string& v) {
            d.text(kUI, label, tx, y, 15 * u, t.cardSoft);
            d.text(kDisplay, v, L.cx + 134 * u, y + 1 * u, 19 * u, t.cardInk, kRight);
        };
        stat(oy - 20 * u, T("Cea mai mare", "Biggest"), tierName(run.top, set.lang));
        stat(oy + 8 * u, T("Uniri", "Merges"), num(run.merges));
        stat(oy + 36 * u, T("Serie", "Combo"), "×" + std::to_string(run.bestCombo));
        bigButton(kActRestart, L.cx, top + 318 * u, 130 * u, 28 * u, T("Încă o dată", "Play again"), kSun, kSunLip, kInk, 26);
        bigButton(kActMenu, L.cx, top + 389 * u, 130 * u, 24 * u, T("Meniu", "Menu"), quiet, quietLip, t.cardInk, 20);
    }
    d.zoom = 1;
    d.alpha = 1;
}

void Game::draw() {
    d.clear();
    buttons.clear();
    const Theme& t = theme(set.night);
    if (iconMode) {
        Layout keep = L;
        L.u = L.W / 176;
        L.cx = L.W - 116 * L.u;
        L.floorY = L.H * 1.02f;
        Color a = hex(0x2C377A), b = hex(0x151B45);
        d.quad({0, 0}, {L.W, 0}, {L.W, L.H}, {0, L.H}, a, a, b, b);
        d.disc(L.W * 0.5f, L.H * 0.3f, L.W * 0.34f, hex(0x7C8BFF, 0.35f), L.W * 0.3f);
        for (auto& bl : w.blobs) drawBlob(bl);
        L = keep;
        return;
    }
    drawBackdrop(t);
    Layout keep = L;
    if (quake > 0.1f) {
        L.cx += std::sin((float)clock * 71) * quake * 0.7f * L.u;
        L.floorY += std::sin((float)clock * 83) * quake * 0.5f * L.u;
    }
    Layout shaken = L;
    drawJarBack(t);
    L = keep;
    drawCounter(t);
    L = shaken;
    for (auto& b : w.blobs) drawBlob(b);
    drawJarFront(t);
    drawEffects();
    drawAim(t);
    L = keep;
    if (screen == kPlay) {
        drawHud(t);
        float u = L.u;
        if (targeting) {
            // Bilele raman aprinse, restul se stinge.
            Vec2 at = S({0, dropY() + 6});
            d.rrect(at.x, at.y, 132 * u, 22 * u, 22 * u, kInk);
            d.text(kDisplay, T("Atinge o bilă s-o spargi", "Tap a ball to pop it"), at.x, at.y + 6.5f * u, 19 * u, hex(0xFFFFFF), kCenter);
            for (auto& b : w.blobs) {
                float k = 0.5f + 0.5f * std::sin((float)clock * 6 + b.id);
                Vec2 rim[48];
                for (int i = 0; i < 48; i++) {
                    Vec2 e = blobEdge(b, i / 48.0f);
                    rim[i] = S(b.c + (e - b.c) * (1 - 3.5f / b.r));
                }
                d.polyline(rim, 48, 2.4f * u, hex(0xFFFFFF, 0.45f + 0.5f * k), true);
            }
        } else if (tutorial < 5 && run.active && !ending && panel == kNone && run.mode != kTimed) {
            const char* s = tutorial < 2 ? T("Trage, țintește, dă drumul", "Drag, aim, let go") : T("Două la fel se unesc", "Two of a kind merge");
            Vec2 at = S({0, -w.height * 0.60f});
            float a = 0.8f + 0.2f * std::sin((float)clock * 3);
            d.text(kDisplay, s, at.x, at.y, 21 * u, fade(t.ink, 0.78f * a), kCenter);
            if (tutorial < 2) {
                float sx = std::sin((float)clock * 1.8f) * 52 * u;
                d.line({at.x - 60 * u, at.y + 32 * u}, {at.x + 60 * u, at.y + 32 * u}, 4 * u, fade(t.soft, 0.35f));
                d.disc(at.x + sx, at.y + 32 * u, 11 * u, fade(t.ink, 0.65f));
            }
        }
    } else {
        drawMenu(t);
    }
    drawPopups(*this);
    drawPanel(t);
}

}  // namespace zg
