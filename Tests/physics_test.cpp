// Teste pentru fizica: ruleaza pe orice masina, fara simulator.
#include <algorithm>
#include <chrono>
#include <cstdio>
#include <cstdlib>

#include "../Core/physics.h"

using namespace zg;
static int failures = 0;
#define CHECK(cond, ...)                                   \
    do {                                                   \
        bool ok_ = (cond);                                 \
        std::printf(ok_ ? "  ok   " : "  FAIL ");          \
        std::printf(__VA_ARGS__);                          \
        std::printf("\n");                                 \
        if (!ok_) failures++;                              \
    } while (0)

static float area(const Blob& b) {
    float a = 0;
    for (int i = 0; i < b.n; i++) a += cross(b.p[i], b.p[(i + 1) % b.n]);
    return a / 2;
}
static bool sane(const World& w) {
    for (auto& b : w.blobs)
        for (int i = 0; i < b.n; i++) {
            if (!std::isfinite(b.p[i].x) || !std::isfinite(b.p[i].y)) return false;
            if (b.p[i].y > 1.5f || std::fabs(b.p[i].x) > w.wallX(b.p[i].y) + 2.5f) return false;
        }
    return true;
}

int main() {
    const float dt = 1.0f / 120;
    {
        std::printf("bila care cade si se linisteste\n");
        World w;
        w.spawn(5, 38, {0, -300});
        float maxSq = 0;
        int settle = -1;
        for (int i = 0; i < 600; i++) {
            w.step(dt);
            maxSq = std::max(maxSq, w.blobs[0].squash);
            float ke = 0;
            for (int k = 0; k < w.blobs[0].n; k++) ke = std::max(ke, len(w.blobs[0].v[k]));
            if (ke > 6) settle = i;
        }
        auto& b = w.blobs[0];
        float full = 0.5f * b.n * b.r * b.r * std::sin(2 * kPi / b.n);
        CHECK(maxSq > 0.10f && maxSq < 0.6f, "se turteste vizibil la impact: %.2f", maxSq);
        CHECK(settle / 120.0f < 3.5f, "se linisteste in %.2f s", settle / 120.0f);
        CHECK(std::fabs(area(b) / full - 1) < 0.08f, "aria se pastreaza: %.3f", area(b) / full);
        CHECK(b.squash > 0.005f && b.squash < 0.15f, "sta usor turtita in repaus: %.3f", b.squash);
    }
    {
        std::printf("bila mica prinsa sub cele mari\n");
        World w;
        w.spawn(0, 12, {0, -14});
        for (int i = 0; i < 60; i++) w.step(dt);
        w.spawn(9, 70, {-40, -120});
        w.spawn(10, 80, {30, -320});
        for (int i = 0; i < 900; i++) w.step(dt);
        CHECK(sane(w), "nimic nu iese din pahar");
        float worst = 0;
        for (size_t i = 0; i < w.blobs.size(); i++)
            for (size_t j = i + 1; j < w.blobs.size(); j++) {
                float d = len(w.blobs[i].c - w.blobs[j].c), r = w.blobs[i].r + w.blobs[j].r;
                worst = std::max(worst, 1 - d / r);
            }
        CHECK(worst < 0.42f, "suprapunere maxima intre centre: %.2f", worst);
    }
    {
        std::printf("pahar plin, 60 de bile, cu scuturare\n");
        World w;
        const float R[12] = {12, 16, 21, 26, 32, 38, 45, 53, 61, 70, 80, 90};
        std::srand(4);
        auto t0 = std::chrono::steady_clock::now();
        int steps = 0;
        bool good = true;
        for (int k = 0; k < 60; k++) {
            int t = std::rand() % 5;
            w.spawn(t, R[t], {(float)(std::rand() % 200 - 100), -470});
            for (int i = 0; i < 40; i++, steps++) {
                w.shake = k % 10 == 9 ? Vec2{(i / 6 % 2 ? 1.f : -1.f) * 5000, -2500} : Vec2{};
                w.step(dt);
            }
            good = good && sane(w);
        }
        w.shake = {};
        for (int i = 0; i < 480; i++, steps++) w.step(dt);
        double ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
        float ke = 0;
        for (auto& b : w.blobs) ke = std::max(ke, len(b.vel));
        CHECK(good && sane(w), "stabil si in interior");
        CHECK(ke < 12, "gramada se linisteste (viteza max %.1f)", ke);
        CHECK(ms / steps < 4.0, "cost mediu pe pas: %.3f ms", ms / steps);
    }
    {
        std::printf("fuziune\n");
        World w;
        w.spawn(3, 26, {-26, -26});
        w.spawn(3, 26, {27, -26});
        bool merged = false;
        for (int i = 0; i < 240; i++) {
            w.step(dt);
            if (!merged && !w.merges.empty()) {
                Contact c = w.merges[0];
                Blob m = w.makeMerged(w.blobs[c.a], w.blobs[c.b], 4, 32);
                float wide = m.hi.x - m.lo.x;
                CHECK(wide > 85, "porneste din conturul comun (latime %.0f)", wide);
                w.blobs[c.a].dead = w.blobs[c.b].dead = true;
                w.compact();
                w.blobs.push_back(m);
                merged = true;
            }
        }
        CHECK(merged && w.blobs.size() == 1, "doua identice devin una");
        CHECK(std::fabs(w.blobs[0].r - 32) < 0.1f && w.blobs[0].squash < 0.12f, "ajunge la raza finala, rotunda");
    }
    std::printf(failures ? "\n%d teste picate\n" : "\ntoate testele trec\n", failures);
    return failures ? 1 : 0;
}
