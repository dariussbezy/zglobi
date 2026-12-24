// Lista de desenare: totul devine triunghiuri cu un singur shader.
#pragma once
#include <cstdint>
#include <string>
#include <vector>

#include "physics.h"
#include "zglobi.h"

namespace zg {

struct Color {
    float r = 1, g = 1, b = 1, a = 1;
};
constexpr Color hex(uint32_t c, float a = 1) {
    return {((c >> 16) & 255) / 255.0f, ((c >> 8) & 255) / 255.0f, (c & 255) / 255.0f, a};
}
inline Color fade(Color c, float a) { return {c.r, c.g, c.b, c.a * a}; }
inline Color mix(Color a, Color b, float t) {
    return {lerpf(a.r, b.r, t), lerpf(a.g, b.g, t), lerpf(a.b, b.b, t), lerpf(a.a, b.a, t)};
}

enum Font { kDisplay = 0, kUI = 1 };
enum Align { kLeft = 0, kCenter = 1, kRight = 2 };
enum Skin { kPlain = 0, kCosmos = 1, kRainbow = 2, kPearl = 3 };

struct DrawList {
    std::vector<ZGVertex> v;
    std::vector<uint32_t> i;
    float alpha = 1;      // opacitate globala pentru ce urmeaza
    Vec2 origin;          // scalare fata de un punct (folosit la panouri)
    float zoom = 1;

    void clear();
    uint32_t vert(Vec2 p, float u, float vv, Color c, Color c2, float mode, const float* prm = nullptr);
    void tri(uint32_t a, uint32_t b, uint32_t c);
    void quad(Vec2 a, Vec2 b, Vec2 c, Vec2 d, Color ca, Color cb, Color cc, Color cd);
    void rrect(float cx, float cy, float hw, float hh, float rad, Color top, Color bottom, float soft = 0, float angle = 0);
    void rrect(float cx, float cy, float hw, float hh, float rad, Color c) { rrect(cx, cy, hw, hh, rad, c, c); }
    void frame(float cx, float cy, float hw, float hh, float rad, float width, Color c);
    void disc(float cx, float cy, float r, Color c, float soft = 0) { rrect(cx, cy, r, r, r, c, c, soft); }
    void ellipse(Vec2 c, float rx, float ry, Color col, float angle = 0);
    void ring(float cx, float cy, float r, float width, Color c) { frame(cx, cy, r, r, r, width, c); }
    void line(Vec2 a, Vec2 b, float width, Color c);
    void polyline(const Vec2* p, int n, float width, Color c, bool closed = false, const float* taper = nullptr);
    void arc(Vec2 c, float r, float a0, float a1, float width, Color col);
    float text(Font f, const std::string& s, float x, float y, float size, Color c, Align al = kLeft, float grow = 0);
    static float textWidth(Font f, const std::string& s, float size);
    static float capHeight(Font f, float size);

private:
    void shape(float cx, float cy, float hw, float hh, float rad, float extra, float margin, float angle, Color a, Color b, float mode);
};

const uint8_t* atlasPixels(int* w, int* h);
const char* shaderCommon();

}  // namespace zg
