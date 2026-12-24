// Fizica "jelly": corpuri moi 2D rezolvate cu PBD in pasi mici (small-steps).
// Fiecare bila este un inel de particule tinut impreuna de trei constrangeri:
//   1. muchii elastice      -> pielea nu se intinde la nesfarsit
//   2. arie constanta       -> jeleul e incompresibil, cand e turtit se lateste
//   3. potrivire de forma   -> revine la cerc, cu unda care se stinge
// Contactul e particula-contra-poligon in ambele sensuri, plus un miez rigid mic
// care garanteaza ca doua bile nu pot trece una prin alta.
#pragma once
#include <cmath>
#include <cstdint>
#include <vector>

namespace zg {

struct Vec2 {
    float x = 0, y = 0;
};
inline Vec2 operator+(Vec2 a, Vec2 b) { return {a.x + b.x, a.y + b.y}; }
inline Vec2 operator-(Vec2 a, Vec2 b) { return {a.x - b.x, a.y - b.y}; }
inline Vec2 operator*(Vec2 a, float s) { return {a.x * s, a.y * s}; }
inline Vec2& operator+=(Vec2& a, Vec2 b) { a.x += b.x; a.y += b.y; return a; }
inline Vec2& operator-=(Vec2& a, Vec2 b) { a.x -= b.x; a.y -= b.y; return a; }
inline float dot(Vec2 a, Vec2 b) { return a.x * b.x + a.y * b.y; }
inline float cross(Vec2 a, Vec2 b) { return a.x * b.y - a.y * b.x; }
inline float len(Vec2 a) { return std::sqrt(a.x * a.x + a.y * a.y); }
inline float clampf(float v, float lo, float hi) { return v < lo ? lo : (v > hi ? hi : v); }
inline float lerpf(float a, float b, float t) { return a + (b - a) * t; }

constexpr float kPi = 3.14159265358979f;
constexpr int kMaxRing = 36;

struct Blob {
    int id = 0;
    int tier = 0;
    int n = 0;
    float r = 10;         // raza de repaus curenta (creste spre rTarget dupa fuziune)
    float rTarget = 10;
    float mass = 1;       // masa unei particule
    float age = 0;
    float rot = 0;        // orientarea estimata a materialului
    float omega = 0;
    float stiff = 30;     // pulsatia (rad/s) cu care revine la cerc
    Vec2 c, vel;          // centru si viteza medie
    Vec2 lo, hi;          // cutie de incadrare
    Vec2 p[kMaxRing], q[kMaxRing], v[kMaxRing];
    float squash = 0;     // cat de deformata e (0..1)
    float impact = 0;     // cea mai mare lovitura din ultimul pas fix
    bool touching = false;
    bool landed = false;
    bool dead = false;

    // Stare folosita doar de joc / desen.
    float overTime = 0;
    float blink = 0, blinkIn = 2;
    float mood = 0, moodT = 0;
    float tilt = 0, tiltV = 0;
    Vec2 gaze;
};

struct Contact {
    int a, b;  // indici in World::blobs
};

struct World {
    // Paharul: podea la y = 0 (y creste in jos), pereti inclinati spre exterior.
    float floorHalf = 126, topHalf = 158, height = 372;
    float gravity = 1500;
    float magnet = 0;            // atractie intre bile identice (turbo)
    Vec2 shake;                  // acceleratie aplicata tuturor (scuturare)
    std::vector<Blob> blobs;
    std::vector<Contact> merges; // perechi identice care se ating dupa ultimul pas
    int nextId = 1;

    Blob& spawn(int tier, float radius, Vec2 at);
    // Uneste doua bile: noua bila porneste din conturul comun al celor doua.
    Blob makeMerged(const Blob& a, const Blob& b, int tier, float radius);
    void step(float dt);         // un pas fix (1/120 s), impartit intern
    void push(Vec2 at, float radius, float speed);
    void poke(Vec2 at, Vec2 delta, float radius);
    float wallX(float y) const;  // jumatatea latimii interioare la inaltimea y (<= 0)
    int pick(Vec2 at, float slack) const;
    void compact();

private:
    void substep(float h);
    void solveInternal(Blob& b, float h);
    void solveWalls(Blob& b, float h);
    void solvePair(int ia, int ib, float h);
    void refresh(Blob& b);
};

// Punct pe conturul neted (Catmull-Rom) la unghi de material t in [0, 1).
Vec2 blobEdge(const Blob& b, float t);
// Duce un punct din discul unitate (orientat drept, y in jos) in lume, urmand deformarea.
Vec2 blobMap(const Blob& b, float u, float v, float tilt = 0);

}  // namespace zg
