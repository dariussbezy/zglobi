// Teste de joc: reguli, salvare, rezistenta la date stricate si un bot care joaca partide intregi.
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>

#include "../Core/game.h"

using namespace zg;
static int failures = 0;
#define CHECK(cond, ...)                          \
    do {                                          \
        bool ok_ = (cond);                        \
        std::printf(ok_ ? "  ok   " : "  FAIL "); \
        std::printf(__VA_ARGS__);                 \
        std::printf("\n");                        \
        if (!ok_) failures++;                     \
    } while (0)

static void run(Game& g, float s) {
    for (int i = 0; i < (int)(s * 120); i++) g.update(1.0f / 120);
}
static void setup(Game& g, unsigned seed) {
    g.init(seed, 0);
    g.resize(393, 852, 59, 34);
    g.set.haptics = true;
}
// Unde ar pune bila un jucator atent: langa una la fel, altfel in locul cel mai jos.
static float think(Game& g) {
    int t = g.run.cur;
    float R = kRadius[t], lim = g.dropLimit(t), best = -1e9f, bx = 0;
    for (float x = -lim; x <= lim; x += 5) {
        float hit = -R;
        int on = -1;
        for (size_t i = 0; i < g.w.blobs.size(); i++) {
            auto& b = g.w.blobs[i];
            float dx = std::fabs(b.c.x - x), sum = b.r + R;
            if (dx < sum) {
                float y = b.c.y - std::sqrt(sum * sum - dx * dx);
                if (y < hit) hit = y, on = (int)i;
            }
        }
        float v = hit * 0.6f;
        if (on >= 0) {
            int d = g.w.blobs[on].tier - t;
            v += d == 0 ? 260 : d == 1 ? 40 : d < 0 ? -40 : -8 * d;
        }
        v -= x * 0.05f;
        if (v > best) best = v, bx = x;
    }
    return bx;
}
struct Result {
    int score, drops, top;
    float secs;
    bool sane;
};
static Result playOne(unsigned seed, int skill, int mode) {
    Game g;
    setup(g, seed);
    g.startRun(mode, true);
    float t = 0;
    bool sane = true;
    unsigned r = seed * 7919 + 1;
    while (g.panel != kOver && t < 1500) {
        if (g.cool <= 0 && !g.ending) {
            r = r * 1103515245 + 12345;
            float x = skill ? think(g) : ((r >> 8) % 1000 / 500.0f - 1) * g.dropLimit(g.run.cur);
            Vec2 s = g.S({x, -200});
            g.touch(ZG_TOUCH_DOWN, s.x, s.y);
            g.touch(ZG_TOUCH_UP, s.x, s.y);
            if (skill > 1 && g.danger > 0.3f) {
                g.act(kActAbility0 + (g.run.drops % 2 ? kShake : kWiden));
            }
        }
        for (int i = 0; i < 12; i++) g.update(1.0f / 120);
        t += 0.1f;
        for (auto& b : g.w.blobs) sane = sane && std::isfinite(b.c.x) && std::fabs(b.c.x) < 230 && b.c.y < 5;
    }
    return {g.run.score, g.run.drops, g.run.top, t, sane};
}

int main(int argc, char** argv) {
    int rounds = argc > 1 ? std::atoi(argv[1]) : 12;
    {
        std::printf("reguli\n");
        Game g;
        setup(g, 5);
        g.startRun(kClassic, true);
        g.run.cur = 2;
        Vec2 s = g.S({0, -200});
        g.touch(ZG_TOUCH_DOWN, s.x, s.y);
        CHECK(g.w.blobs.empty(), "bila sta pana ridici degetul");
        run(g, 0.5f);
        g.touch(ZG_TOUCH_DOWN, s.x, s.y);
        g.touch(ZG_TOUCH_UP, s.x, s.y);
        CHECK(g.w.blobs.size() == 1, "se lasa la ridicarea degetului");
        run(g, 1.2f);
        g.w.spawn(2, kRadius[2], {4, -300});
        run(g, 2);
        CHECK(g.w.blobs.size() == 1 && g.w.blobs[0].tier == 3, "doua la fel devin rangul urmator");
        CHECK(g.run.score == 30 && g.best[0] == 30, "punctaj si record: %d", g.run.score);
        g.draw();
        int before = g.run.abil[kPopOne];
        g.act(kActAbility3);
        Vec2 at = g.S(g.w.blobs[0].c);
        g.touch(ZG_TOUCH_DOWN, at.x, at.y);
        g.touch(ZG_TOUCH_UP, at.x, at.y);
        CHECK(g.w.blobs.empty() && g.run.abil[kPopOne] == before - 1, "abilitatea Sparge scoate bila aleasa");
        int a = g.run.cur, b = g.run.next;
        g.act(kActAbility0);
        CHECK(g.run.cur == b && g.run.next == a, "abilitatea Schimba");
        int sum = 0, sum2 = 0;
        for (int v : g.run.abil) sum += v;
        g.addTurbo(1.1f);
        for (int v : g.run.abil) sum2 += v;
        CHECK(g.run.turboT > 9 && sum2 == sum + 1, "turbo porneste si da o abilitate");
        g.w.spawn(11, kRadius[11], {-40, -100});
        g.w.spawn(11, kRadius[11], {40, -300});
        run(g, 2.5f);
        CHECK(g.w.blobs.empty() && g.run.score > 1000, "doua Curcubeu explodeaza cu bonus: %d", g.run.score);
    }
    {
        std::printf("salvare\n");
        Game g;
        setup(g, 9);
        g.startRun(kRelax, true);
        for (int i = 0; i < 14; i++) {
            g.dropX = think(g);
            g.cool = 0;
            g.drop();
            run(g, 0.7f);
        }
        run(g, 2);
        g.set.night = true;
        std::string s = g.save();
        size_t n = g.w.blobs.size();
        int score = g.run.score;
        Game h;
        setup(h, 10);
        h.load(s);
        CHECK(h.set.night && h.mode == kRelax, "setarile revin");
        h.startRun(kRelax, false);
        CHECK(h.w.blobs.size() == n && h.run.score == score, "partida revine: %zu bile, %d puncte", n, score);
        run(h, 2);
        CHECK(h.w.blobs.size() + 2 >= n && !h.ending, "gramada ramane linistita dupa incarcare");
        unsigned r = 3;
        for (int k = 0; k < 400; k++) {
            std::string bad = s;
            for (int j = 0; j < 6; j++) {
                r = r * 1103515245 + 12345;
                bad[(r >> 8) % bad.size()] = (char)(32 + (r >> 4) % 90);
            }
            Game q;
            setup(q, 1);
            q.load(bad);
            q.startRun(q.mode, false);
            run(q, 0.1f);
            q.draw();
        }
        CHECK(true, "400 de salvari stricate nu blocheaza jocul");
    }
    {
        std::printf("relax nu se termina\n");
        Game g;
        setup(g, 21);
        g.startRun(kRelax, true);
        for (int i = 0; i < 500; i++) {
            g.dropX = (float)((i * 97) % 260 - 130);
            g.cool = 0;
            g.drop();
            run(g, 0.3f);
        }
        CHECK(g.panel == kNone && g.run.active, "500 de bile aruncate la intamplare, inca se joaca");
    }
    std::printf("bot, %d partide de fiecare fel\n", rounds);
    const char* names[3] = {"la intamplare", "atent", "atent + abilitati"};
    double mean[3];
    for (int skill = 0; skill < 3; skill++) {
        double score = 0, drops = 0, secs = 0;
        int hist[kTiers] = {};
        bool sane = true;
        std::vector<int> all;
        for (int i = 0; i < rounds; i++) {
            Result r = playOne(100 + i, skill, kClassic);
            score += r.score;
            drops += r.drops;
            secs += r.secs;
            hist[r.top]++;
            sane = sane && r.sane;
            all.push_back(r.score);
        }
        std::sort(all.begin(), all.end());
        mean[skill] = score / rounds;
        std::printf("  %-18s scor mediu %6.0f (min %d, max %d), %3.0f bile, %3.0f s, rang maxim:", names[skill], mean[skill], all[0], all.back(), drops / rounds, secs / rounds);
        for (int t = 0; t < kTiers; t++)
            if (hist[t]) std::printf(" %s×%d", tierName(t, 0), hist[t]);
        std::printf("\n");
        CHECK(sane, "nicio bila scapata din pahar");
    }
    CHECK(mean[1] > mean[0] * 1.3, "indemanarea conteaza");
    Result t = playOne(3, 1, kTimed);
    CHECK(t.secs < 125, "modul de 2 minute se termina la timp (%.0f s)", t.secs);
    std::printf(failures ? "\n%d teste picate\n" : "\ntoate testele trec\n", failures);
    return failures ? 1 : 0;
}
