#include "render.h"

#include <algorithm>
#include <cstring>

#include "font_data.h"

namespace zg {

static uint32_t pack(Color c, float alpha) {
    auto b = [](float x) { return (uint32_t)(clampf(x, 0, 1) * 255 + 0.5f); };
    return b(c.r) | b(c.g) << 8 | b(c.b) << 16 | b(c.a * alpha) << 24;
}

void DrawList::clear() {
    v.clear();
    i.clear();
    alpha = 1;
    zoom = 1;
}

uint32_t DrawList::vert(Vec2 p, float u, float vv, Color c, Color c2, float mode, const float* prm) {
    ZGVertex x;
    x.x = origin.x + (p.x - origin.x) * zoom;
    x.y = origin.y + (p.y - origin.y) * zoom;
    x.u = u;
    x.v = vv;
    for (int k = 0; k < 4; k++) x.p[k] = prm ? prm[k] : 0;
    x.mode = mode;
    x.col = pack(c, alpha);
    x.col2 = pack(c2, alpha);
    x.pad = 0;
    v.push_back(x);
    return (uint32_t)v.size() - 1;
}

void DrawList::tri(uint32_t a, uint32_t b, uint32_t c) {
    i.push_back(a);
    i.push_back(b);
    i.push_back(c);
}

void DrawList::quad(Vec2 a, Vec2 b, Vec2 c, Vec2 d, Color ca, Color cb, Color cc, Color cd) {
    uint32_t k = vert(a, 0, 0, ca, ca, 0);
    vert(b, 0, 0, cb, cb, 0);
    vert(c, 0, 0, cc, cc, 0);
    vert(d, 0, 0, cd, cd, 0);
    tri(k, k + 1, k + 2);
    tri(k, k + 2, k + 3);
}

void DrawList::shape(float cx, float cy, float hw, float hh, float rad, float extra, float margin, float angle, Color a, Color b, float mode) {
    const float prm[4] = {hw, hh, std::min(rad, std::min(hw, hh)), extra};
    float x = hw + margin, y = hh + margin;
    float ca = std::cos(angle), sa = std::sin(angle);
    const float us[4] = {-x, x, x, -x}, vs[4] = {-y, -y, y, y};
    uint32_t k = (uint32_t)v.size();
    for (int q = 0; q < 4; q++)
        vert({cx + us[q] * ca - vs[q] * sa, cy + us[q] * sa + vs[q] * ca}, us[q], vs[q], a, b, mode, prm);
    tri(k, k + 1, k + 2);
    tri(k, k + 2, k + 3);
}

void DrawList::rrect(float cx, float cy, float hw, float hh, float rad, Color top, Color bottom, float soft, float angle) {
    shape(cx, cy, hw, hh, rad, soft, soft + 1.5f, angle, top, bottom, 3);
}

void DrawList::frame(float cx, float cy, float hw, float hh, float rad, float width, Color c) {
    shape(cx, cy, hw, hh, rad, width, 1.5f, 0, c, c, 4);
}

void DrawList::ellipse(Vec2 c, float rx, float ry, Color col, float angle) {
    // Elipsa ca disc intins: mode 5 foloseste coordonate normalizate.
    const float prm[4] = {0, 0, 0, 0};
    float mx = rx + 1.5f, my = ry + 1.5f, ca = std::cos(angle), sa = std::sin(angle);
    const float us[4] = {-mx, mx, mx, -mx}, vs[4] = {-my, -my, my, my};
    uint32_t k = (uint32_t)v.size();
    rx = std::max(rx, 0.05f);
    ry = std::max(ry, 0.05f);
    for (int q = 0; q < 4; q++)
        vert({c.x + us[q] * ca - vs[q] * sa, c.y + us[q] * sa + vs[q] * ca}, us[q] / rx, vs[q] / ry, col, col, 5, prm);
    tri(k, k + 1, k + 2);
    tri(k, k + 2, k + 3);
}

void DrawList::line(Vec2 a, Vec2 b, float width, Color c) {
    Vec2 d = b - a;
    float l = len(d);
    rrect((a.x + b.x) / 2, (a.y + b.y) / 2, l / 2 + width / 2, width / 2, width / 2, c, c, 0, std::atan2(d.y, d.x));
}

void DrawList::polyline(const Vec2* p, int n, float width, Color c, bool closed, const float* taper) {
    // Banda continua cu margine moale: fara suprapuneri vizibile la culori transparente.
    if (n < 2) return;
    float h = width / 2;
    uint32_t first = (uint32_t)v.size();
    int count = closed ? n + 1 : n;
    for (int k = 0; k < count; k++) {
        int at = k % n;
        Vec2 a = closed ? p[(at + n - 1) % n] : p[std::max(at - 1, 0)];
        Vec2 b = closed ? p[(at + 1) % n] : p[std::min(at + 1, n - 1)];
        Vec2 d = b - a;
        float l = std::max(len(d), 1e-4f);
        Vec2 nr{-d.y / l, d.x / l};
        float k2 = std::max(taper ? h * taper[at] : h, 0.4f);
        const float off[4] = {-k2 - 0.6f, -k2 + 0.4f, k2 - 0.4f, k2 + 0.6f};
        for (int q = 0; q < 4; q++) vert(p[at] + nr * off[q], 0, 0, q == 0 || q == 3 ? fade(c, 0) : c, c, 0);
        if (k)
            for (int q = 0; q < 3; q++) {
                uint32_t o = first + (k - 1) * 4 + q;
                tri(o, o + 1, o + 5);
                tri(o, o + 5, o + 4);
            }
    }
    if (!closed && !taper && c.a > 0.95f) {
        disc(p[0].x, p[0].y, h, c);
        disc(p[n - 1].x, p[n - 1].y, h, c);
    }
}

void DrawList::arc(Vec2 c, float r, float a0, float a1, float width, Color col) {
    Vec2 pts[33];
    int n = (int)clampf(std::fabs(a1 - a0) * 6 + 3, 4, 32);
    for (int k = 0; k <= n; k++) {
        float a = lerpf(a0, a1, (float)k / n);
        pts[k] = c + Vec2{std::cos(a), std::sin(a)} * r;
    }
    polyline(pts, n + 1, width, col);
}

static const GlyphRow* findGlyph(int font, unsigned code) {
    static const int per = (int)(sizeof(kGlyphs) / sizeof(kGlyphs[0])) / 2;
    const GlyphRow* g = kGlyphs + font * per;
    if (code >= 32 && code < 127) return g + (code - 32);
    for (int k = 95; k < per; k++)
        if (g[k].code == code) return g + k;
    return g + ('?' - 32);
}

static unsigned nextCode(const char*& s) {
    unsigned c = (unsigned char)*s++;
    if (c < 0x80) return c;
    int extra = c >= 0xF0 ? 3 : c >= 0xE0 ? 2 : 1;
    c &= 0x3F >> extra;
    while (extra-- && *s) c = c << 6 | ((unsigned char)*s++ & 0x3F);
    return c;
}

float DrawList::textWidth(Font f, const std::string& s, float size) {
    float w = 0;
    for (const char* p = s.c_str(); *p;) w += findGlyph(f, nextCode(p))->adv * size;
    return w;
}

float DrawList::capHeight(Font f, float size) { return kFonts[f].cap * size; }

float DrawList::text(Font f, const std::string& s, float x, float y, float size, Color c, Align al, float grow) {
    float w = textWidth(f, s, size);
    if (al == kCenter) x -= w / 2;
    if (al == kRight) x -= w;
    const float k = size / kFonts[f].px;
    // grow ingroasa litera (in puncte); folosit pentru contururi.
    const float prm[4] = {grow / k / (2 * kAtlasSpread), 0, 0, 0};
    for (const char* p = s.c_str(); *p;) {
        const GlyphRow* g = findGlyph(f, nextCode(p));
        if (g->w) {
            float gx = x + g->ox * size, gy = y + g->oy * size, gw = g->w * k, gh = g->h * k;
            float u0 = (float)g->x / kAtlasW, v0 = (float)g->y / kAtlasH;
            float u1 = (float)(g->x + g->w) / kAtlasW, v1 = (float)(g->y + g->h) / kAtlasH;
            uint32_t q = vert({gx, gy}, u0, v0, c, c, 1, prm);
            vert({gx + gw, gy}, u1, v0, c, c, 1, prm);
            vert({gx + gw, gy + gh}, u1, v1, c, c, 1, prm);
            vert({gx, gy + gh}, u0, v1, c, c, 1, prm);
            tri(q, q + 1, q + 2);
            tri(q, q + 2, q + 3);
        }
        x += g->adv * size;
    }
    return w;
}

const uint8_t* atlasPixels(int* w, int* h) {
    static std::vector<uint8_t> px;
    if (px.empty()) {
        px.reserve(kAtlasW * kAtlasH);
        for (unsigned k = 0; k < kAtlasRleLen; k++) {
            if (kAtlasRle[k]) px.push_back(kAtlasRle[k]);
            else px.insert(px.end(), kAtlasRle[++k], 0);
        }
        px.resize(kAtlasW * kAtlasH);
    }
    *w = kAtlasW;
    *h = kAtlasH;
    return px.data();
}

// Scris in subsetul comun GLSL ES 3 / Metal. Gazda defineste vec2/vec3/vec4 si zg_atan2.
// Culoarea iese premultiplicata cu alfa.
const char* shaderCommon() {
    return R"SHADER(
float zg_hash(vec2 p) {
    return fract(sin(dot(p, vec2(41.3, 289.1))) * 43758.5453);
}
vec3 zg_hue(float h) {
    vec3 k = abs(fract(vec3(h, h + 0.6667, h + 0.3333)) * 6.0 - 3.0) - 1.0;
    return clamp(k, vec3(0.0), vec3(1.0));
}
vec4 zg_jelly(vec2 q, vec4 col, vec4 deep, vec4 prm) {
    float r = length(q);
    float aa = max(fwidth(r), 0.0005);
    float edge = clamp((1.0 - r) / aa + 0.5, 0.0, 1.0);
    vec3 base = col.rgb;
    vec3 dark = deep.rgb;
    if (prm.x > 1.5 && prm.x < 2.5) {
        // Curcubeu: benzi care curg incet prin jeleu.
        float h = q.y * 0.42 + q.x * 0.16 + 0.05 * sin(q.x * 5.0 + prm.y) + prm.y * 0.045;
        base = mix(zg_hue(h), vec3(1.0, 0.95, 0.85), 0.30);
        dark = zg_hue(h) * 0.78;
    } else if (prm.x > 2.5) {
        // Perla: irizatii slabe.
        base = mix(base, zg_hue(q.x * 0.35 - q.y * 0.3 + prm.y * 0.03), 0.16);
    }
    vec2 light = vec2(-0.52, -0.85);
    float away = dot(q, -light);
    vec3 c = mix(base, dark, smoothstep(0.35, 1.05, r) * (0.85 - 0.45 * clamp(away, 0.0, 1.0)));
    // Lumina trece prin jeleu si se aduna pe partea opusa.
    float glow = smoothstep(0.05, 0.95, away) * (1.0 - smoothstep(0.80, 1.0, r));
    c = mix(c, min(base * 1.22 + 0.16, vec3(1.0)), glow * 0.72);
    // Buza interioara, ca la o gelatina turnata in forma.
    float lip = smoothstep(0.82, 0.90, r) * (1.0 - smoothstep(0.92, 0.985, r));
    c += lip * 0.20 * (0.35 + max(away, 0.0));
    if (prm.x > 0.5 && prm.x < 1.5) {
        // Cosmos: nebuloasa si stele.
        float n = sin(q.x * 3.1 + q.y * 2.3 + prm.y * 0.2) * sin(q.y * 4.3 - q.x * 1.7);
        c += vec3(0.42, 0.12, 0.50) * smoothstep(0.1, 1.0, n) * 0.6;
        vec2 g = q * 6.0;
        vec2 id = floor(g);
        float hs = zg_hash(id);
        vec2 at = vec2(0.25 + 0.5 * zg_hash(id + 7.0), 0.25 + 0.5 * zg_hash(id + 19.0));
        float tw = 0.65 + 0.35 * sin(prm.y * 2.0 + hs * 40.0);
        float s = (1.0 - smoothstep(0.03, 0.12, length(fract(g) - at))) * step(0.45, hs) * tw;
        c += vec3(1.0, 0.95, 0.85) * s * (1.0 - smoothstep(0.7, 0.95, r));
    }
    // Reflexii: o fereastra moale si un punct.
    vec2 w = q - vec2(-0.36, -0.60);
    w = vec2(w.x * 0.86 - w.y * 0.51, w.x * 0.51 + w.y * 0.86);
    float spec = 1.0 - smoothstep(0.55, 1.0, length(w / vec2(0.30, 0.135)));
    float spot = 1.0 - smoothstep(0.5, 1.0, length((q - vec2(-0.72, -0.27)) / vec2(0.075, 0.095)));
    c = mix(c, vec3(1.0), clamp(spec * 0.80 + spot * 0.75, 0.0, 1.0));
    c = mix(c, vec3(1.0), clamp(prm.z, 0.0, 1.0));
    float a = edge * col.a * mix(0.90, 0.985, smoothstep(0.2, 0.95, r));
    return vec4(clamp(c, vec3(0.0), vec3(1.0)) * a, a);
}
vec4 zg_shade(vec2 uv, vec4 col, vec4 col2, vec4 prm, float mode, float texel) {
    float a = 1.0;
    vec4 c = col;
    if (mode < 0.5) {
        a = 1.0;
    } else if (mode < 1.5) {
        float d = texel - 0.502 + prm.x;
        a = clamp(d / max(fwidth(texel), 0.004) + 0.5, 0.0, 1.0);
    } else if (mode < 2.5) {
        return zg_jelly(uv, col, col2, prm);
    } else if (mode < 4.5) {
        vec2 q = abs(uv) - prm.xy + vec2(prm.z);
        float d = length(max(q, vec2(0.0))) + min(max(q.x, q.y), 0.0) - prm.z;
        float aa = max(length(fwidth(uv)) * 0.7071, 0.0005);
        if (mode > 3.5) {
            d = abs(d + prm.w * 0.5) - prm.w * 0.5;
            a = clamp(0.5 - d / aa, 0.0, 1.0);
        } else if (prm.w > 0.0) {
            a = 1.0 - smoothstep(-prm.w, prm.w, d);
        } else {
            a = clamp(0.5 - d / aa, 0.0, 1.0);
        }
        c = mix(col, col2, clamp(uv.y / max(2.0 * prm.y, 0.001) + 0.5, 0.0, 1.0));
    } else {
        float r = length(uv);
        a = clamp((1.0 - r) / max(fwidth(r), 0.0005) + 0.5, 0.0, 1.0);
    }
    a *= c.a;
    return vec4(c.rgb * a, a);
}
)SHADER";
}

}  // namespace zg
