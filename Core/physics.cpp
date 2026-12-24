#include "physics.h"

#include <algorithm>

namespace zg {

static const int kSubsteps = 5;
static const float kMaxSpeed = 2200.0f;
static const float kMaxRise = 780.0f;   // o bila mica strivita nu are voie sa tasneasca din pahar
static const float kFriction = 0.35f;
static const float kCore = 0.70f;

static int ringCount(float r) {
    int n = (int)std::lround(2 * kPi * r / 8.5f);
    n = std::max(12, std::min(kMaxRing - 2, n));
    return n & ~1;
}

static void setMaterial(Blob& b, float radius) {
    b.rTarget = radius;
    b.n = ringCount(radius);
    // Masa creste mai lent decat aria, ca bilele mici sa nu fie strivite de cele mari.
    b.mass = std::pow(radius / 12.0f, 1.55f) / (float)b.n;
    // Cele mici sunt mai ferme, cele mari tremura lent.
    b.stiff = 46.0f * std::pow(12.0f / radius, 0.30f);
}

void World::refresh(Blob& b) {
    Vec2 c, vel;
    b.lo = {1e9f, 1e9f};
    b.hi = {-1e9f, -1e9f};
    for (int i = 0; i < b.n; i++) {
        c += b.p[i];
        vel += b.v[i];
        b.lo.x = std::min(b.lo.x, b.p[i].x);
        b.lo.y = std::min(b.lo.y, b.p[i].y);
        b.hi.x = std::max(b.hi.x, b.p[i].x);
        b.hi.y = std::max(b.hi.y, b.p[i].y);
    }
    b.c = c * (1.0f / b.n);
    b.vel = vel * (1.0f / b.n);
}

Blob& World::spawn(int tier, float radius, Vec2 at) {
    Blob b;
    b.id = nextId++;
    b.tier = tier;
    setMaterial(b, radius);
    b.r = radius;
    for (int i = 0; i < b.n; i++) {
        float a = 2 * kPi * i / b.n;
        b.p[i] = b.q[i] = at + Vec2{std::cos(a), std::sin(a)} * radius;
    }
    refresh(b);
    b.blinkIn = 1.0f + (float)(b.id * 37 % 40) * 0.1f;
    blobs.push_back(b);
    return blobs.back();
}

// Distanta de la o in directia d pana la iesirea din cercul (c, r); 0 daca nu-l atinge.
static float rayExit(Vec2 o, Vec2 d, Vec2 c, float r) {
    Vec2 m = c - o;
    float along = dot(m, d);
    float h2 = r * r - (dot(m, m) - along * along);
    if (h2 <= 0) return 0;
    float t = along + std::sqrt(h2);
    return t > 0 ? t : 0;
}

Blob World::makeMerged(const Blob& a, const Blob& b, int tier, float radius) {
    Blob m;
    m.id = nextId++;
    m.tier = tier;
    setMaterial(m, radius);
    float ma = a.mass * a.n, mb = b.mass * b.n;
    Vec2 at = (a.c * ma + b.c * mb) * (1.0f / (ma + mb));
    Vec2 vel = (a.vel * ma + b.vel * mb) * (1.0f / (ma + mb));
    m.r = std::min(radius, a.r * 1.12f);
    for (int i = 0; i < m.n; i++) {
        float ang = 2 * kPi * i / m.n;
        Vec2 d{std::cos(ang), std::sin(ang)};
        float t = std::max(rayExit(at, d, a.c, a.r), rayExit(at, d, b.c, b.r));
        t = std::max(t, a.r * 0.62f);
        // Conturul "arahida" al celor doua, usor rotunjit spre cercul final.
        t = lerpf(t, a.r * 1.1f, 0.18f);
        m.p[i] = m.q[i] = at + d * t;
        m.v[i] = vel * 0.6f;
    }
    refresh(m);
    m.landed = a.landed || b.landed;
    m.blinkIn = 1.5f;
    return m;
}

float World::wallX(float y) const {
    float t = -y / height;
    return floorHalf + (topHalf - floorHalf) * t;
}

int World::pick(Vec2 at, float slack) const {
    int best = -1;
    float bestD = 1e9f;
    for (size_t i = 0; i < blobs.size(); i++) {
        float d = len(at - blobs[i].c) - blobs[i].r;
        if (d < slack && d < bestD) {
            bestD = d;
            best = (int)i;
        }
    }
    return best;
}

void World::push(Vec2 at, float radius, float speed) {
    for (auto& b : blobs) {
        for (int i = 0; i < b.n; i++) {
            Vec2 d = b.p[i] - at;
            float l = len(d);
            if (l < radius && l > 0.001f) {
                float k = 1 - l / radius;
                b.v[i] += d * (speed * k / l);
            }
        }
    }
}

void World::poke(Vec2 at, Vec2 delta, float radius) {
    for (auto& b : blobs) {
        for (int i = 0; i < b.n; i++) {
            float l = len(b.p[i] - at);
            if (l < radius) b.v[i] += delta * (1 - l / radius);
        }
    }
}

void World::compact() {
    blobs.erase(std::remove_if(blobs.begin(), blobs.end(), [](const Blob& b) { return b.dead; }), blobs.end());
}

void World::solveInternal(Blob& b, float h) {
    const int n = b.n;
    // 1. Muchii.
    float rest = 2 * b.r * std::sin(kPi / n);
    for (int i = 0; i < n; i++) {
        int j = i + 1 == n ? 0 : i + 1;
        Vec2 d = b.p[j] - b.p[i];
        float l = len(d);
        if (l < 1e-5f) continue;
        Vec2 corr = d * (0.5f * 0.12f * (l - rest) / l);
        b.p[i] += corr;
        b.p[j] -= corr;
    }
    // 2. Arie.
    float area = 0, g2 = 0;
    Vec2 grad[kMaxRing];
    for (int i = 0; i < n; i++) {
        int j = i + 1 == n ? 0 : i + 1;
        int k = i == 0 ? n - 1 : i - 1;
        area += cross(b.p[i] - b.p[0], b.p[j] - b.p[0]);
        grad[i] = {0.5f * (b.p[j].y - b.p[k].y), -0.5f * (b.p[j].x - b.p[k].x)};
        g2 += dot(grad[i], grad[i]);
    }
    area *= 0.5f;
    float target = 0.5f * n * b.r * b.r * std::sin(2 * kPi / n);
    if (g2 > 1e-4f) {
        float lam = clampf(0.30f * (target - area) / g2, -0.4f, 0.4f);
        for (int i = 0; i < n; i++) b.p[i] += grad[i] * lam;
    }
    // 3. Potrivire de forma: rotatia optima in 2D are solutie directa.
    Vec2 c;
    for (int i = 0; i < n; i++) c += b.p[i];
    c = c * (1.0f / n);
    float sd = 0, sc = 0;
    float ca = std::cos(2 * kPi / n), sa = std::sin(2 * kPi / n);
    Vec2 u{1, 0};
    for (int i = 0; i < n; i++) {
        Vec2 d = b.p[i] - c;
        sd += dot(u, d);
        sc += cross(u, d);
        u = {u.x * ca - u.y * sa, u.x * sa + u.y * ca};
    }
    float rot = std::atan2(sc, sd);
    b.rot = rot;
    float k = b.stiff * h;
    k = std::min(k * k, 0.5f);
    u = {std::cos(rot), std::sin(rot)};
    float dev = 0;
    for (int i = 0; i < n; i++) {
        Vec2 e = c + u * b.r - b.p[i];
        dev += dot(e, e);
        b.p[i] += e * k;
        u = {u.x * ca - u.y * sa, u.x * sa + u.y * ca};
    }
    b.squash = std::sqrt(dev / n) / b.r;
    b.c = c;
}

void World::solveWalls(Blob& b, float) {
    float slope = (topHalf - floorHalf) / height;
    float inv = 1.0f / std::sqrt(1 + slope * slope);
    Vec2 nl{inv, -slope * inv}, nr{-inv, -slope * inv}, nf{0, -1};
    Vec2 ol{-floorHalf, 0}, orr{floorHalf, 0}, of{0, 0};
    // Al patrulea plan e un tavan invizibil, mult deasupra: scuturarea nu arunca bile afara.
    const Vec2 ns[4] = {nl, nr, nf, {0, 1}};
    const Vec2 os[4] = {ol, orr, of, {0, -(height + 260)}};
    for (int w = 0; w < 4; w++) {
        Vec2 nrm = ns[w];
        // Miezul: limiteaza cat de turtita poate ajunge o bila.
        float dc = dot(b.c - os[w], nrm) - b.r * 0.60f;
        if (dc < 0) {
            Vec2 fix = nrm * (-dc * 0.35f);
            for (int i = 0; i < b.n; i++) b.p[i] += fix;
            b.c += fix;
        }
        for (int i = 0; i < b.n; i++) {
            float d = dot(b.p[i] - os[w], nrm);
            if (d >= 0) continue;
            b.p[i] -= nrm * d;
            Vec2 mv = b.p[i] - b.q[i];
            Vec2 tan = mv - nrm * dot(mv, nrm);
            float tl = len(tan);
            if (tl > 1e-6f) {
                float f = std::min(1.0f, kFriction * 1.6f * (-d) / tl + 0.02f);
                b.p[i] -= tan * f;
            }
            b.touching = true;
        }
    }
}

// Impinge particulele lui A care au intrat in poligonul lui B. Intoarce daca exista contact.
static bool ringVsPoly(Blob& A, Blob& B, float margin) {
    bool hit = false;
    float reach = 0;
    for (int i = 0; i < B.n; i++) {
        Vec2 d = B.p[i] - B.c;
        reach = std::max(reach, dot(d, d));
    }
    reach = std::sqrt(reach) + margin;
    reach *= reach;
    float wa = 1.0f / A.mass, wb = 1.0f / B.mass;
    for (int i = 0; i < A.n; i++) {
        Vec2 p = A.p[i];
        if (p.x < B.lo.x - margin || p.x > B.hi.x + margin || p.y < B.lo.y - margin || p.y > B.hi.y + margin) continue;
        Vec2 dc = p - B.c;
        if (dot(dc, dc) > reach) continue;
        bool in = false;
        float best = 1e9f, bt = 0;
        int be = 0;
        for (int e = 0, f = B.n - 1; e < B.n; f = e++) {
            Vec2 a = B.p[f], b = B.p[e];
            if ((a.y > p.y) != (b.y > p.y) && p.x < (b.x - a.x) * (p.y - a.y) / (b.y - a.y) + a.x) in = !in;
            Vec2 ab = b - a;
            float t = clampf(dot(p - a, ab) / std::max(dot(ab, ab), 1e-6f), 0, 1);
            Vec2 off = p - (a + ab * t);
            float d2 = dot(off, off);
            if (d2 < best) {
                best = d2;
                bt = t;
                be = f;
            }
        }
        if (!in) {
            if (best < margin * margin) hit = true;
            continue;
        }
        hit = true;
        int e0 = be, e1 = be + 1 == B.n ? 0 : be + 1;
        Vec2 on = B.p[e0] * (1 - bt) + B.p[e1] * bt;
        Vec2 d = on - p;  // de la particula spre suprafata: directia de iesire
        float pen = len(d);
        float w0 = (1 - bt) * (1 - bt) * wb, w1 = bt * bt * wb;
        float ws = wa + w0 + w1;
        if (pen > 1e-5f) {
            Vec2 lam = d * (1.0f / ws);
            A.p[i] += lam * wa;
            B.p[e0] -= lam * (wb * (1 - bt));
            B.p[e1] -= lam * (wb * bt);
            // Frecare pozitionala pe tangenta.
            Vec2 nrm = d * (1 / pen);
            Vec2 mb = (B.p[e0] - B.q[e0]) * (1 - bt) + (B.p[e1] - B.q[e1]) * bt;
            Vec2 rel = (A.p[i] - A.q[i]) - mb;
            Vec2 tan = rel - nrm * dot(rel, nrm);
            float tl = len(tan);
            if (tl > 1e-6f) {
                float f = std::min(1.0f, kFriction * pen / tl + 0.01f);
                Vec2 ft = tan * (f / ws);
                A.p[i] -= ft * wa;
                B.p[e0] += ft * (wb * (1 - bt));
                B.p[e1] += ft * (wb * bt);
            }
        }
    }
    return hit;
}

void World::solvePair(int ia, int ib, float) {
    Blob &A = blobs[ia], &B = blobs[ib];
    const float m = A.tier == B.tier ? 1.2f : 0.4f;
    if (A.lo.x > B.hi.x + m || B.lo.x > A.hi.x + m || A.lo.y > B.hi.y + m || B.lo.y > A.hi.y + m) return;
    // Miezurile rigide.
    Vec2 d = B.c - A.c;
    float l = len(d), min = kCore * (A.r + B.r);
    if (l < min) {
        Vec2 nrm = l > 1e-3f ? d * (1 / l) : Vec2{0, -1};
        float wa = 1.0f / (A.mass * A.n), wb = 1.0f / (B.mass * B.n);
        float push = 0.4f * (min - l) / (wa + wb);
        Vec2 fa = nrm * (-push * wa), fb = nrm * (push * wb);
        for (int i = 0; i < A.n; i++) A.p[i] += fa;
        for (int i = 0; i < B.n; i++) B.p[i] += fb;
        A.c += fa;
        B.c += fb;
    }
    bool h1 = ringVsPoly(A, B, m);
    bool h2 = ringVsPoly(B, A, m);
    if (h1 || h2) {
        A.touching = B.touching = true;
        if (A.tier == B.tier && !A.dead && !B.dead) {
            for (auto& c : merges)
                if (c.a == ia || c.b == ia || c.a == ib || c.b == ib) return;
            merges.push_back({ia, ib});
        }
    }
}

void World::substep(float h) {
    const int count = (int)blobs.size();
    if (magnet > 0) {
        for (int i = 0; i < count; i++)
            for (int j = i + 1; j < count; j++) {
                if (blobs[i].tier != blobs[j].tier) continue;
                Vec2 d = blobs[j].c - blobs[i].c;
                float l = len(d), gap = l - blobs[i].r - blobs[j].r;
                if (l < 1 || gap > 90) continue;
                Vec2 a = d * (magnet * (1 - std::max(gap, 0.0f) / 90) * h / l);
                for (int k = 0; k < blobs[i].n; k++) blobs[i].v[k] += a;
                for (int k = 0; k < blobs[j].n; k++) blobs[j].v[k] -= a;
            }
    }
    Vec2 acc = Vec2{0, gravity} + shake;
    for (auto& b : blobs) {
        float g = 1 - std::exp(-h * 10);
        b.r += (b.rTarget - b.r) * g;
        for (int i = 0; i < b.n; i++) {
            b.v[i] += acc * h;
            float s2 = dot(b.v[i], b.v[i]);
            if (s2 > kMaxSpeed * kMaxSpeed) b.v[i] = b.v[i] * (kMaxSpeed / std::sqrt(s2));
            b.q[i] = b.p[i];
            b.p[i] += b.v[i] * h;
        }
        solveInternal(b, h);
        b.lo = {1e9f, 1e9f};
        b.hi = {-1e9f, -1e9f};
        for (int i = 0; i < b.n; i++) {
            b.lo.x = std::min(b.lo.x, b.p[i].x);
            b.lo.y = std::min(b.lo.y, b.p[i].y);
            b.hi.x = std::max(b.hi.x, b.p[i].x);
            b.hi.y = std::max(b.hi.y, b.p[i].y);
        }
    }
    for (int i = 0; i < count; i++)
        for (int j = i + 1; j < count; j++) solvePair(i, j, h);
    for (auto& b : blobs) solveWalls(b, h);

    float inv = 1 / h;
    // Amortizare interna: apropie vitezele de miscarea rigida, ca unda sa se stinga.
    float kd = 1 - std::exp(-h * 7.5f);
    float air = std::exp(-h * 0.25f);
    for (auto& b : blobs) {
        Vec2 c, vm;
        for (int i = 0; i < b.n; i++) {
            b.v[i] = (b.p[i] - b.q[i]) * inv;
            b.v[i].y = std::max(b.v[i].y, -kMaxRise);
            b.v[i].x = clampf(b.v[i].x, -1300, 1300);
            c += b.p[i];
            vm += b.v[i];
        }
        c = c * (1.0f / b.n);
        vm = vm * (1.0f / b.n);
        float L = 0, I = 0;
        for (int i = 0; i < b.n; i++) {
            Vec2 d = b.p[i] - c;
            L += cross(d, b.v[i] - vm);
            I += dot(d, d);
        }
        float om = I > 0 ? L / I : 0;
        b.omega = om;
        float omd = om * std::exp(-h * 0.8f);
        for (int i = 0; i < b.n; i++) {
            Vec2 d = b.p[i] - c;
            Vec2 rigid = vm + Vec2{-d.y, d.x} * omd;
            b.v[i] = (b.v[i] + (rigid - b.v[i]) * kd) * air;
        }
        b.c = c;
        b.vel = vm;
    }
}

void World::step(float dt) {
    merges.clear();
    std::vector<Vec2> before(blobs.size());
    for (size_t i = 0; i < blobs.size(); i++) {
        before[i] = blobs[i].vel;
        blobs[i].touching = false;
        blobs[i].age += dt;
    }
    float h = dt / kSubsteps;
    for (int s = 0; s < kSubsteps; s++) substep(h);
    Vec2 acc = Vec2{0, gravity} + shake;
    for (size_t i = 0; i < blobs.size(); i++) {
        Blob& b = blobs[i];
        refresh(b);
        Vec2 dv = b.vel - before[i] - acc * dt;
        b.impact = b.touching ? std::max(0.0f, len(dv) - gravity * dt * 1.5f) : 0;
        if (b.touching) b.landed = true;
    }
}

static Vec2 catmull(Vec2 a, Vec2 b, Vec2 c, Vec2 d, float t) {
    float t2 = t * t, t3 = t2 * t;
    return (b * 2 + (c - a) * t + (a * 2 - b * 5 + c * 4 - d) * t2 + (b * 3 - a - c * 3 + d) * t3) * 0.5f;
}

Vec2 blobEdge(const Blob& b, float t) {
    t -= std::floor(t);
    float f = t * b.n;
    int i = (int)f;
    float k = f - i;
    i %= b.n;
    return catmull(b.p[(i + b.n - 1) % b.n], b.p[i], b.p[(i + 1) % b.n], b.p[(i + 2) % b.n], k);
}

Vec2 blobMap(const Blob& b, float u, float v, float tilt) {
    float rad = std::sqrt(u * u + v * v);
    if (rad < 1e-5f) return b.c;
    float ang = std::atan2(v, u) + tilt - b.rot;
    Vec2 e = blobEdge(b, ang / (2 * kPi));
    return b.c + (e - b.c) * rad;
}

}  // namespace zg
