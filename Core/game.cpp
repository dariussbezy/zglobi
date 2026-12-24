#include "game.h"

#include <algorithm>
#include <cstdio>
#include <cstring>
#include <sstream>

namespace zg {

const float kRadius[kTiers] = {15, 20, 25.5f, 32, 39, 46.5f, 55, 64, 74, 84, 95, 106};

static const float kStep = 1.0f / 120;
static const float kOverLimit = 2.6f;
static const float kTurboTime = 10;
static const float kWidenTime = 12;
static const float kTimedLength = 120;

float Game::rnd() {
    rng ^= rng << 13;
    rng ^= rng >> 17;
    rng ^= rng << 5;
    return (float)(rng & 0xFFFFFF) / 16777216.0f;
}

void Game::haptic(int kind, int strength) {
    if (set.haptics && haptics.size() < 6) haptics.push_back(kind * 1000 + std::max(0, std::min(100, strength)));
}

void Game::init(uint32_t seed, int lang) {
    rng = seed ? seed : 1;
    for (int i = 0; i < 8; i++) rnd();
    set.lang = lang;
    enterMenu();
}

void Game::resize(float W, float H, float top, float bottom) {
    L.W = W;
    L.H = H;
    L.top = top;
    L.bottom = bottom;
    // Compozitia de baza: 393 x 759 puncte utile (iPhone 15 Pro fara zonele rezervate).
    L.u = std::min(W / 393, (H - top - bottom) / 748);
    float u = L.u;
    L.cx = W / 2;
    L.abilY = H - bottom - 38 * u;
    L.stripY = L.abilY - 66 * u;
    L.turboY = L.stripY - 34 * u;
    L.counterY = L.turboY - 17 * u;
    L.floorY = L.counterY - 9 * u;
    L.hudY = top + 6 * u;
}

float Game::dropLimit(int tier) const { return w.wallX(-w.height) - kRadius[tier] - 5; }

int Game::randomTier() {
    // Primele bile sunt mici; apoi apar si cele de rang 4 si 5.
    static const int weight[5] = {30, 27, 21, 14, 8};
    int kinds = run.drops < 4 ? 2 : run.drops < 12 ? 4 : 5, total = 0;
    for (int i = 0; i < kinds; i++) total += weight[i];
    int r = (int)(rnd() * total);
    for (int i = 0; i < kinds; i++) {
        if (r < weight[i]) return i;
        r -= weight[i];
    }
    return 0;
}

// ---------------------------------------------------------------- salvare

std::string Game::packRun() const {
    std::ostringstream o;
    o.precision(4);
    o << run.score << ' ' << run.timeLeft << ' ' << run.turbo << ' ' << run.turboT << ' ';
    for (int a : run.abil) o << a << ' ';
    o << run.cur << ' ' << run.next << ' ' << run.drops << ' ' << run.merges << ' ' << run.top << ' ' << run.bestCombo << ' ';
    int n = 0;
    for (auto& b : w.blobs) n += !b.dead;
    o << n;
    for (auto& b : w.blobs)
        if (!b.dead) o << ' ' << b.tier << ' ' << (int)std::lround(b.c.x) << ' ' << (int)std::lround(b.c.y);
    return o.str();
}

bool Game::unpackRun(const std::string& s) {
    std::istringstream in(s);
    Run r;
    r.active = true;
    int n = 0;
    in >> r.score >> r.timeLeft >> r.turbo >> r.turboT;
    for (int& a : r.abil) in >> a;
    in >> r.cur >> r.next >> r.drops >> r.merges >> r.top >> r.bestCombo >> n;
    if (!in || n < 0 || n > 200) return false;
    auto okTier = [](int t) { return t >= 0 && t < kTiers; };
    if (!okTier(r.cur) || !okTier(r.next) || !okTier(r.top) || r.score < 0) return false;
    w.blobs.clear();
    for (int i = 0; i < n; i++) {
        int t;
        float x, y;
        in >> t >> x >> y;
        if (!in || !okTier(t)) return false;
        float R = kRadius[t];
        y = clampf(y, -700, -R * 0.7f);
        float lim = std::max(w.wallX(y) - R * 0.8f, 0.0f);
        // Porneste putin mai mica si creste la loc, ca gramada sa nu explodeze.
        Blob& b = w.spawn(t, R * 0.86f, {clampf(x, -lim, lim), y});
        b.rTarget = R;
        b.landed = true;
    }
    for (int& a : r.abil) a = std::max(0, std::min(9, a));
    r.turbo = clampf(r.turbo, 0, 1);
    r.turboT = clampf(r.turboT, 0, kTurboTime);
    run = r;
    return true;
}

std::string Game::save() {
    if (screen == kPlay && run.active && !ending) saved[run.mode] = packRun();
    std::ostringstream o;
    o << "zglobi 1\n";
    o << "set " << set.sound << ' ' << set.music << ' ' << set.haptics << ' ' << set.night << ' ' << set.lang << '\n';
    o << "best " << best[0] << ' ' << best[1] << ' ' << best[2] << '\n';
    o << "stat " << seen << ' ' << games << ' ' << totalMerges << ' ' << tutorial << ' ' << mode << '\n';
    for (int i = 0; i < kModes; i++)
        if (!saved[i].empty()) o << "run " << i << ' ' << saved[i] << '\n';
    return o.str();
}

void Game::load(const std::string& s) {
    std::istringstream in(s);
    std::string line;
    if (!std::getline(in, line) || line != "zglobi 1") return;
    while (std::getline(in, line)) {
        std::istringstream l(line);
        std::string key;
        l >> key;
        if (key == "set") {
            Settings t;
            l >> t.sound >> t.music >> t.haptics >> t.night >> t.lang;
            if (l) set = t;
            set.lang = set.lang ? 1 : 0;
        } else if (key == "best") {
            for (int& b : best) {
                int v;
                if (l >> v) b = std::max(0, v);
            }
        } else if (key == "stat") {
            l >> seen >> games >> totalMerges >> tutorial >> mode;
            mode = std::max(0, std::min(kModes - 1, mode));
        } else if (key == "run") {
            int m = -1;
            l >> m;
            std::string rest;
            std::getline(l, rest);
            if (m >= 0 && m < kModes) saved[m] = rest;
        }
    }
}

// ---------------------------------------------------------------- flux

void Game::open(Panel p) {
    panel = p;
    panelT = 0;
    pressed = kActNone;
    aiming = false;
}

void Game::enterMenu() {
    screen = kMenu;
    panel = panelUnder = kNone;
    run = Run();
    ending = targeting = aiming = false;
    combo = comboT = shakeT = widenT = danger = 0;
    w.blobs.clear();
    w.magnet = 0;
    popups.clear();
    menuSpawn = 0.1f;
}

void Game::leaveRun() {
    if (run.active && !ending) saved[run.mode] = packRun();
    dirty = true;
    enterMenu();
}

void Game::startRun(int m, bool fresh) {
    enterMenu();
    screen = kPlay;
    mode = m;
    bool resumed = false;
    if (!fresh && !saved[m].empty()) resumed = unpackRun(saved[m]);
    if (!resumed) {
        w.blobs.clear();
        run = Run();
        run.active = true;
        run.timeLeft = kTimedLength;
        run.cur = randomTier();
        run.next = randomTier();
        saved[m].clear();
        games++;
    }
    run.mode = m;
    shown = (float)run.score;
    dropX = dropLag = dropV = 0;
    cool = 0.25f;
    heldT = 0;
    record = timeUp = false;
    endT = 0;
    dirty = true;
}

void Game::act(int a) {
    if (a == kActNone) return;
    if (a < kActAbility0) {
        sfx(kSfxTap);
        haptic(ZG_HAPTIC_TICK, 60);
    }
    switch (a) {
        case kActPlay: startRun(mode, false); break;
        case kActNew: startRun(mode, true); break;
        case kActMode0: case kActMode1: case kActMode2:
            mode = a - kActMode0;
            dirty = true;
            break;
        case kActSettings:
            panelUnder = panel;
            open(kSettings);
            break;
        case kActHelp:
            panelUnder = panel;
            open(kHelp);
            break;
        case kActPause:
            if (!ending) open(kPause);
            dirty = true;
            break;
        case kActResume: panel = kNone; break;
        case kActRestart: startRun(run.mode, true); break;
        case kActMenu: leaveRun(); break;
        case kActClose: {
            Panel back = panelUnder;
            panelUnder = kNone;
            open(back);
            break;
        }
        case kActSound: set.sound = !set.sound; dirty = true; break;
        case kActMusic: set.music = !set.music; dirty = true; break;
        case kActHaptics:
            set.haptics = !set.haptics;
            haptic(ZG_HAPTIC_MEDIUM, 80);
            dirty = true;
            break;
        case kActNight: set.night = !set.night; dirty = true; break;
        case kActLang: set.lang = !set.lang; dirty = true; break;
        case kActAbility0: case kActAbility1: case kActAbility2: case kActAbility3: useAbility(a - kActAbility0); break;
    }
}

void Game::touch(int phase, float x, float y) {
    Vec2 wp = toWorld(x, y);
    if (phase == ZG_TOUCH_DOWN) {
        pressed = kActNone;
        for (size_t i = buttons.size(); i-- > 0;) {
            const Button& b = buttons[i];
            if (std::fabs(x - b.x) <= b.hw + 4 && std::fabs(y - b.y) <= b.hh + 4) {
                pressed = b.action;
                pressT = 0;
                break;
            }
        }
        lastTouch = wp;
        lastTouchT = clock;
        if (pressed != kActNone || panel != kNone) return;
        if (screen == kMenu) {
            poking = true;
            w.push(wp, 60, 160);
            return;
        }
        if (ending || !run.active || y > L.counterY) return;
        if (targeting) {
            int k = w.pick(wp, 10);
            if (k >= 0) {
                targeting = false;
                run.abil[kPopOne]--;
                popBlob(w.blobs[k], true);
                w.compact();
                haptic(ZG_HAPTIC_HEAVY, 90);
                dirty = true;
            }
            return;
        }
        aiming = true;
        dropX = wp.x;
    } else if (phase == ZG_TOUCH_MOVE) {
        if (aiming) dropX = wp.x;
        if (poking) {
            float dt = std::max((float)(clock - lastTouchT), 0.008f);
            Vec2 v = (wp - lastTouch) * (1 / dt);
            float l = len(v);
            if (l > 900) v = v * (900 / l);
            w.poke(wp, v * 0.35f, 46);
            lastTouch = wp;
            lastTouchT = clock;
        }
        if (pressed != kActNone) {
            bool in = false;
            for (auto& b : buttons)
                if (b.action == pressed && std::fabs(x - b.x) <= b.hw + 24 && std::fabs(y - b.y) <= b.hh + 24) in = true;
            if (!in) pressed = kActNone;
        }
    } else {
        int a = pressed;
        pressed = kActNone;
        poking = false;
        bool wasAiming = aiming;
        aiming = false;
        if (phase == ZG_TOUCH_CANCEL) return;
        if (a != kActNone) act(a);
        else if (wasAiming) drop();
    }
}

void Game::drop() {
    if (screen != kPlay || !run.active || ending || panel != kNone || targeting || cool > 0) return;
    float lim = dropLimit(run.cur);
    float x = clampf(dropX, -lim, lim);
    Blob& b = w.spawn(run.cur, kRadius[run.cur], {x, dropY()});
    for (int i = 0; i < b.n; i++) b.v[i] = {0, 260};
    seen |= 1u << b.tier;
    run.cur = run.next;
    run.drops++;
    run.next = randomTier();
    cool = 0.46f;
    heldT = 0;
    if (tutorial < 6) tutorial++;
    sfx(kSfxDrop, (float)b.tier / 5);
    haptic(ZG_HAPTIC_LIGHT, 45);
    dirty = true;
}

void Game::addScore(int pts) {
    run.score += pts;
    if (run.score > best[run.mode]) {
        if (best[run.mode] > 0 && !record) {
            record = true;
            popups.push_back({{0, lineY() + 60}, T("Record nou!", "New best!"), 0, 34, hex(0xFFC21A)});
            sfx(kSfxRecord);
            haptic(ZG_HAPTIC_SUCCESS, 100);
        }
        best[run.mode] = run.score;
    }
}

void Game::addTurbo(float v) {
    if (run.turboT > 0) return;
    run.turbo += v;
    if (run.turbo < 1) return;
    run.turbo = 1;
    run.turboT = kTurboTime;
    // Turbo aduce si o abilitate: cea din care ai cele mai putine.
    int k = 0;
    for (int i = 1; i < kAbilities; i++)
        if (run.abil[i] < run.abil[k]) k = i;
    if (run.abil[k] < 9) run.abil[k]++;
    bump[k] = 1;
    popups.push_back({{0, -w.height * 0.62f}, "TURBO ×2", 0, 46, hex(0xFFB400)});
    sfx(kSfxTurbo);
    sfx(kSfxGift);
    haptic(ZG_HAPTIC_SUCCESS, 100);
}

void Game::splash(Vec2 at, float r, Color c, int n) {
    for (int i = 0; i < n && drips.size() < 160; i++) {
        float a = rnd() * 2 * kPi, s = 90 + rnd() * 260;
        drips.push_back({at + Vec2{std::cos(a), std::sin(a)} * (r * 0.8f), {std::cos(a) * s, std::sin(a) * s - 90}, 1.8f + rnd() * (1.5f + r * 0.055f), 0, 0.45f + rnd() * 0.4f, c});
    }
}

void Game::popBlob(Blob& b, bool score) {
    b.dead = true;
    splash(b.c, b.r, tierColor(b.tier), 10 + (int)(b.r / 5));
    ripples.push_back({b.c, b.r, 0, tierColor(b.tier)});
    sfx(kSfxPop, 6 - (float)b.tier * 0.5f);
    w.push(b.c, b.r * 2.2f, 170);
    if (score) {
        int pts = (b.tier + 1) * 10;
        addScore(pts);
        popups.push_back({b.c, "+" + num(pts), 0, 22, mix(tierDeep(b.tier), hex(0x1B2550), 0.25f)});
    }
}

void Game::merge(const Contact& c) {
    if (w.blobs[c.a].dead || w.blobs[c.b].dead) return;
    Blob A = w.blobs[c.a], B = w.blobs[c.b];
    w.blobs[c.a].dead = w.blobs[c.b].dead = true;
    bool playing = screen == kPlay && run.active && !ending;
    int t = A.tier + 1;
    Vec2 mid = (A.c + B.c) * 0.5f;
    if (playing) {
        combo = comboT > 0 ? combo + 1 : 1;
        comboT = 1.25f;
        run.bestCombo = std::max(run.bestCombo, (int)combo);
        run.merges++;
        totalMerges++;
    }
    Vec2 at = mid;
    if (t < kTiers) {
        Blob m = w.makeMerged(A, B, t, kRadius[t]);
        m.mood = kHappy;
        m.moodT = 1.1f;
        at = m.c;
        w.blobs.push_back(m);
        if (!(seen >> t & 1) && playing) {
            seen |= 1u << t;
            discT[t] = 1;
            if (t >= 5) popups.push_back({{0, -w.height * 0.78f}, std::string(T("Nou: ", "New: ")) + tierName(t, set.lang), 0, 28, tierDeep(t)});
        }
    } else {
        for (int i = 0; i < 4; i++) splash(mid, 40.0f + i * 14, tierColor((i * 3) % 9), 18);
        w.push(mid, 260, 420);
    }
    Color col = tierColor(std::min(t, kTiers - 1));
    splash(at, kRadius[A.tier], tierColor(A.tier), 5 + A.tier);
    ripples.push_back({at, kRadius[std::min(t, kTiers - 1)], 0, col});
    if (t >= 5) quake = std::max(quake, (t - 3) * 0.9f);
    if (!playing) {
        if (screen == kMenu) return;
        return;
    }
    int base = t < kTiers ? t * (t + 1) / 2 * 5 : 1000;
    float mult = (1 + 0.5f * (combo - 1)) * (run.turboT > 0 ? 2 : 1);
    int pts = (int)std::lround(base * mult);
    addScore(pts);
    run.top = std::max(run.top, std::min(t, kTiers - 1));
    std::string label = "+" + num(pts);
    popups.push_back({at, label, 0, 20.0f + std::min(t, 10) * 1.6f, mix(tierDeep(std::min(t, kTiers - 1)), hex(0x1B2550), 0.2f)});
    if (combo >= 3) popups.push_back({at + Vec2{0, -30}, T("serie ×", "combo ×") + std::to_string((int)combo), 0, 18, hex(0xE0447C)});
    dirty = true;
    addTurbo(0.020f + 0.006f * t + 0.008f * (combo - 1));
    sfx(kSfxMerge, (float)t, combo - 1);
    haptic(t < 4 ? ZG_HAPTIC_LIGHT : t < 7 ? ZG_HAPTIC_MEDIUM : ZG_HAPTIC_HEAVY, 55 + t * 4);
}

void Game::useAbility(int k) {
    if (screen != kPlay || !run.active || ending || panel != kNone) return;
    if (targeting && k == kPopOne) {
        targeting = false;
        sfx(kSfxTap);
        return;
    }
    if (run.abil[k] <= 0 || (k == kShake && shakeT > 0) || ((k == kPopOne || k == kShake) && w.blobs.empty())) {
        haptic(ZG_HAPTIC_TICK, 30);
        bump[k] = -1;
        return;
    }
    targeting = false;
    switch (k) {
        case kSwap:
            std::swap(run.cur, run.next);
            heldT = 0;
            run.abil[k]--;
            sfx(kSfxTap);
            haptic(ZG_HAPTIC_LIGHT, 70);
            break;
        case kShake:
            shakeT = 0.95f;
            run.abil[k]--;
            sfx(kSfxShake);
            haptic(ZG_HAPTIC_HEAVY, 100);
            break;
        case kWiden:
            widenT = kWidenTime;
            run.abil[k]--;
            sfx(kSfxWiden);
            haptic(ZG_HAPTIC_MEDIUM, 90);
            break;
        case kPopOne:
            targeting = true;  // se scade abia cand alegi bila
            sfx(kSfxTap);
            break;
    }
    dirty = true;
}

void Game::beginEnd(bool timeout) {
    if (ending) return;
    ending = true;
    timeUp = timeout;
    targeting = aiming = false;
    endT = 0.7f;
    saved[run.mode].clear();
    sfx(kSfxOver);
    haptic(ZG_HAPTIC_WARNING, 100);
    dirty = true;
}

void Game::finish() {
    run.active = false;
    open(kOver);
    if (record) sfx(kSfxRecord);
    dirty = true;
}

// ---------------------------------------------------------------- timp

void Game::fixedStep(float dt) {
    // Peretii se deschid lin.
    float open = widenT > 0 ? 1.0f : 0.0f;
    if (iconMode) w.floorHalf = w.topHalf = 118;
    else {
    w.floorHalf += (126 + 18 * open - w.floorHalf) * dt * (open > 0 ? 7 : 2.2f);
    w.topHalf += (158 + 19 * open - w.topHalf) * dt * (open > 0 ? 7 : 2.2f);
    }
    w.shake = {};
    if (shakeT > 0) {
        float s = std::sin((0.95f - shakeT) * 2 * kPi * 4.2f);
        w.shake = {s * 5200, -1500 - 1500 * std::fabs(s)};
        quake = std::max(quake, 3.0f);
    }
    w.magnet = run.turboT > 0 && !ending ? 700 : 0;
    w.step(dt);

    // Loviturile: sunet, fete surprinse, vibratie fina.
    for (auto& b : w.blobs) {
        if (b.impact > 150 && b.age > 0.05f) {
            float k = clampf((b.impact - 150) / 700, 0, 1);
            if (b.moodT <= 0 || b.mood != kHappy) {
                b.mood = kSurprised;
                b.moodT = 0.35f + 0.3f * k;
            }
            if (k > 0.08f && shakeT <= 0 && screen == kPlay) {
                sfx(kSfxThud, (float)b.tier / 11, k);
                if (k > 0.3f) haptic(ZG_HAPTIC_LIGHT, (int)(20 + 50 * k));
            }
            b.tiltV += (b.id % 2 ? 1 : -1) * k * 5;
        }
        b.tiltV += (-b.tilt * 160 - b.tiltV * 9 + clampf(b.omega, -6, 6) * 14) * dt;
        b.tilt += b.tiltV * dt;
    }
    std::vector<Contact> todo = w.merges;
    for (auto& c : todo) merge(c);
    if (!todo.empty()) w.compact();
}

void Game::update(float dt) {
    dt = clampf(dt, 0, 0.1f);
    // Ceasul ecranului are mici abateri; le lipim de cadenta reala ca sa nu tremure miscarea.
    if (std::fabs(dt - 1.0f / 120) < 0.0012f) dt = 1.0f / 120;
    else if (std::fabs(dt - 1.0f / 60) < 0.0020f) dt = 1.0f / 60;
    clock += dt;
    pressT += dt;
    panelT += dt;
    audioSettings(set.sound, set.music, run.turboT > 0 && panel == kNone ? 1.0f : 0.0f);
    for (float& b : bump) b += (0 - b) * std::min(1.0f, dt * 6);
    for (float& t : discT) t = std::max(0.0f, t - dt * 0.8f);
    if (panel != kNone && screen == kPlay && !(panel == kOver)) return;  // pauza opreste lumea

    // Efecte.
    for (auto& p : popups) p.t += dt;
    for (auto& r : ripples) r.t += dt * 2.6f;
    for (auto& q : drips) {
        q.t += dt;
        q.v.y += 900 * dt;
        q.p += q.v * dt;
        if (q.p.y > 0) {
            q.p.y = 0;
            q.v = {q.v.x * 0.3f, -q.v.y * 0.2f};
        }
    }
    popups.erase(std::remove_if(popups.begin(), popups.end(), [](const Popup& p) { return p.t > 1.25f; }), popups.end());
    ripples.erase(std::remove_if(ripples.begin(), ripples.end(), [](const Ripple& p) { return p.t > 1; }), ripples.end());
    drips.erase(std::remove_if(drips.begin(), drips.end(), [](const Drip& p) { return p.t > p.life; }), drips.end());
    quake *= std::exp(-dt * 7);

    bool playing = screen == kPlay && run.active;
    if (playing) {
        shown += (run.score - shown) * std::min(1.0f, dt * 10);
        if (std::fabs(run.score - shown) < 1) shown = (float)run.score;
        comboT = std::max(0.0f, comboT - dt);
        if (!ending) {
            cool = std::max(0.0f, cool - dt);
            if (cool < 0.25f) heldT += dt;
            shakeT = std::max(0.0f, shakeT - dt);
            widenT = std::max(0.0f, widenT - dt);
            if (run.turboT > 0) {
                run.turboT -= dt;
                run.turbo = std::max(0.0f, run.turboT / kTurboTime);
                if (run.turboT <= 0) run.turboT = run.turbo = 0;
            }
            if (run.mode == kTimed) {
                float was = run.timeLeft;
                run.timeLeft = std::max(0.0f, run.timeLeft - dt);
                if (run.timeLeft < 10 && (int)was != (int)run.timeLeft) {
                    sfx(kSfxWarn);
                    haptic(ZG_HAPTIC_TICK, 70);
                }
                if (run.timeLeft <= 0) beginEnd(true);
            }
            float lim = dropLimit(run.cur), want = clampf(dropX, -lim, lim), old = dropLag;
            dropLag += (want - dropLag) * std::min(1.0f, dt * 38);
            dropV += ((dropLag - old) / std::max(dt, 1e-4f) - dropV) * std::min(1.0f, dt * 14);
        }
    } else if (screen == kMenu) {
        // In meniu bilele cad singure si se unesc; le poti impinge cu degetul.
        menuSpawn -= dt;
        if (menuSpawn <= 0) {
            menuSpawn = w.blobs.size() < 9 ? 0.32f : 2.6f;
            float area = 0;
            for (auto& b : w.blobs) area += b.r * b.r;
            if (area < 19000) {
                int t = (int)(rnd() * rnd() * 7.5f);
                float lim = dropLimit(t);
                w.spawn(t, kRadius[t], {(rnd() * 2 - 1) * lim * 0.9f, dropY() - 40});
            } else {
                size_t big = 0;
                for (size_t i = 0; i < w.blobs.size(); i++)
                    if (w.blobs[i].tier > w.blobs[big].tier) big = i;
                popBlob(w.blobs[big], false);
                w.compact();
            }
        }
    }

    acc += dt;
    int steps = 0;
    while (acc >= kStep * 0.999f && steps < 6) {
        fixedStep(kStep);
        acc -= kStep;
        steps++;
    }
    if (steps == 6) acc = 0;

    // Fetele.
    Vec2 look{dropLag, dropY()};
    for (auto& b : w.blobs)
        if (!b.landed && screen == kPlay) look = b.c;
    float worst = 0;
    int overs = 0;
    for (auto& b : w.blobs) {
        b.moodT = std::max(0.0f, b.moodT - dt);
        if (b.moodT <= 0) b.mood = b.landed ? kCalm : kSurprised;
        b.blinkIn -= dt;
        if (b.blinkIn <= 0) {
            b.blink = 1;
            b.blinkIn = 1.8f + rnd() * 3.5f;
        }
        b.blink = std::max(0.0f, b.blink - dt * 6.5f);
        Vec2 d = look - b.c;
        float l = std::max(len(d), 1.0f);
        Vec2 g = d * (std::min(1.0f, l / 60) / l);
        b.gaze += (g - b.gaze) * std::min(1.0f, dt * 9);
        bool over = playing && !ending && b.landed && b.age > 0.9f && b.lo.y < lineY() && shakeT <= 0;
        b.overTime = over ? b.overTime + dt : std::max(0.0f, b.overTime - dt * 3);
        if (over) overs++;
        if (b.overTime > 0.35f || b.squash > 0.24f) {
            b.mood = kScared;
            b.moodT = 0.1f;
        }
        worst = std::max(worst, b.overTime);
    }
    danger = clampf(worst / kOverLimit, 0, 1);
    if (playing && !ending && danger > 0.25f) {
        warnIn -= dt;
        if (warnIn <= 0) {
            sfx(kSfxWarn);
            haptic(ZG_HAPTIC_TICK, 60);
            warnIn = lerpf(0.6f, 0.22f, danger);
        }
    }
    if (playing && !ending && worst >= kOverLimit) {
        if (run.mode == kRelax) {
            // In Relax nu pierzi: se sparg cele trecute de linie si cateva mici.
            std::vector<int> order;
            for (size_t i = 0; i < w.blobs.size(); i++) order.push_back((int)i);
            std::sort(order.begin(), order.end(), [&](int a, int b) {
                bool oa = w.blobs[a].overTime > 0, ob = w.blobs[b].overTime > 0;
                if (oa != ob) return oa;
                return w.blobs[a].tier < w.blobs[b].tier;
            });
            for (int i = 0; i < std::min((int)order.size(), overs + 6); i++) popBlob(w.blobs[order[i]], false);
            w.compact();
            quake = 6;
            haptic(ZG_HAPTIC_HEAVY, 100);
        } else {
            beginEnd(false);
        }
    }
    if (ending && run.active) {
        endT -= dt;
        if (endT <= 0) {
            if (w.blobs.empty()) {
                finish();
            } else {
                size_t top = 0;
                for (size_t i = 0; i < w.blobs.size(); i++)
                    if (w.blobs[i].c.y < w.blobs[top].c.y) top = i;
                popBlob(w.blobs[top], false);
                w.compact();
                endT = w.blobs.empty() ? 0.45f : std::max(0.035f, 1.3f / (w.blobs.size() + 8));
            }
        }
    }
}

}  // namespace zg

// ---------------------------------------------------------------- API C

static zg::Game G;

extern "C" {
void zg_init(uint32_t seed, int lang) { G.init(seed, lang); }
void zg_load(const char* data, int length) { G.load(std::string(data, (size_t)std::max(0, length))); }
int zg_save(char* out, int capacity) {
    std::string s = G.save();
    if ((int)s.size() > capacity) return 0;
    std::memcpy(out, s.data(), s.size());
    return (int)s.size();
}
int zg_take_dirty(void) {
    bool d = G.dirty;
    G.dirty = false;
    return d;
}
void zg_resize(float w, float h, float t, float b) { G.resize(w, h, t, b); }
void zg_touch(int phase, float x, float y) { G.touch(phase, x, y); }
void zg_pause(void) {
    G.touch(ZG_TOUCH_CANCEL, 0, 0);
    if (G.screen == zg::kPlay && G.run.active && !G.ending && G.panel == zg::kNone) G.open(zg::kPause);
    G.dirty = true;
}
void zg_update(float dt) { G.update(dt); }
void zg_draw(void) { G.draw(); }
const ZGVertex* zg_vertices(void) { return G.d.v.data(); }
int zg_vertex_count(void) { return (int)G.d.v.size(); }
const uint32_t* zg_indices(void) { return G.d.i.data(); }
int zg_index_count(void) { return (int)G.d.i.size(); }
int zg_is_night(void) { return G.set.night; }
const uint8_t* zg_atlas(int* w, int* h) { return zg::atlasPixels(w, h); }
const char* zg_shader_common(void) { return zg::shaderCommon(); }
void zg_audio(float* out, int frames, float rate) { zg::audioRender(out, frames, rate); }
int zg_poll_haptic(void) {
    if (G.haptics.empty()) return -1;
    int h = G.haptics.front();
    G.haptics.erase(G.haptics.begin());
    return h;
}
int zg_score(void) { return G.run.score; }
void zg_debug(int c, float a, float b) {
    using namespace zg;
    switch (c) {
        case 1: G.mode = (int)a; G.startRun((int)a, true); break;
        case 2: G.w.spawn((int)a, kRadius[(int)a], {b, G.dropY()}); break;
        case 3: G.run.score = (int)a; break;
        case 4: G.seen = (unsigned)a; break;
        case 5: G.addTurbo(a); break;
        case 6: G.act((int)a); break;
        case 7: G.beginEnd(a > 0); break;
        case 8: G.best[(int)a] = (int)b; break;
        case 9: G.tutorial = (int)a; break;
        case 10: G.run.cur = (int)a; G.run.next = (int)b; break;
        case 12:  // iconita: trei bile inghesuite care umplu patratul
            G.iconMode = true;
            G.enterMenu();
            G.menuSpawn = 1e9f;
            G.w.blobs.clear();
            G.w.floorHalf = G.w.topHalf = 126;
            break;
        case 11: G.dropX = a; G.aiming = true; break;
    }
}
}
