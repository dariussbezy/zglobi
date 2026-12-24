#include "audio.h"

#include <atomic>
#include <cmath>
#include <cstdint>

namespace zg {
namespace {

struct Event {
    int kind;
    float a, b;
};
const uint32_t kRing = 64;
Event ring[kRing];
std::atomic<uint32_t> head{0}, tail{0};
std::atomic<bool> soundOn{true}, musicOn{true};
std::atomic<float> musicEnergy{0};

enum Wave { kBloop, kThud, kPluck, kNoise, kPad };
struct Voice {
    bool on = false;
    int wave = 0;
    float wait = 0, t = 0, dur = 0.3f, f0 = 440, f1 = 440, amp = 0.3f, ph = 0, lp = 0;
    bool music = false;
};
const int kVoices = 40;
Voice voices[kVoices];
uint32_t noiseSeed = 0x1234567;
float duck = 1, musicGain = 0, dc = 0;

float noise() {
    noiseSeed ^= noiseSeed << 13;
    noiseSeed ^= noiseSeed >> 17;
    noiseSeed ^= noiseSeed << 5;
    return (float)(int32_t)noiseSeed / 2147483648.0f;
}
float midi(float n) { return 440.0f * std::pow(2.0f, (n - 69) / 12); }
float penta(int step) {
    static const int s[5] = {0, 2, 4, 7, 9};
    int o = step >= 0 ? step / 5 : -((4 - step) / 5);
    return midi(60 + 12 * o + s[step - o * 5]);
}

void play(int wave, float f0, float f1, float dur, float amp, float wait = 0, bool music = false) {
    Voice* pick = nullptr;
    float worst = -1;
    for (auto& v : voices) {
        if (!v.on) {
            pick = &v;
            break;
        }
        float done = v.t / v.dur;
        if (done > worst) {
            worst = done;
            pick = &v;
        }
    }
    *pick = Voice();
    pick->on = true;
    pick->wave = wave;
    pick->f0 = f0;
    pick->f1 = f1;
    pick->dur = dur;
    pick->amp = amp;
    pick->wait = wait;
    pick->music = music;
}

void handle(const Event& e) {
    switch (e.kind) {
        case kSfxDrop: play(kBloop, 300 - e.a * 90, 190 - e.a * 50, 0.13f, 0.20f); break;
        case kSfxThud: play(kThud, 165 - e.a * 85, 60, 0.10f + 0.10f * e.a, 0.10f + 0.34f * e.b); break;
        case kSfxMerge: {
            // Tonul coboara cu marimea, urca odata cu seria.
            float f = penta(8 - (int)e.a + (int)e.b * 2);
            float big = e.a / 11;
            play(kBloop, f * 0.55f, f, 0.20f + 0.22f * big, 0.34f);
            play(kPluck, f * 2, f * 2, 0.35f, 0.13f, 0.03f);
            if (e.a > 5) play(kThud, 120, 45, 0.35f, 0.30f + 0.25f * big);
            break;
        }
        case kSfxPop:
            play(kNoise, 2600, 700, 0.07f, 0.20f);
            play(kBloop, 330 + e.a * 40, 820 + e.a * 60, 0.09f, 0.22f);
            break;
        case kSfxTap: play(kPluck, 660, 660, 0.10f, 0.12f); break;
        case kSfxTurbo:
            for (int i = 0; i < 8; i++) play(kPluck, penta(5 + i), penta(5 + i), 0.30f, 0.16f, i * 0.055f);
            play(kBloop, 110, 440, 0.50f, 0.25f);
            break;
        case kSfxGift:
            for (int i = 0; i < 3; i++) play(kPluck, penta(9 + i * 2), penta(9 + i * 2), 0.35f, 0.15f, 0.30f + i * 0.09f);
            break;
        case kSfxShake:
            for (int i = 0; i < 6; i++) play(kThud, 140, 70, 0.10f, 0.26f, i * 0.12f);
            break;
        case kSfxWiden: play(kBloop, 160, 420, 0.32f, 0.26f); break;
        case kSfxOver:
            for (int i = 0; i < 4; i++) play(kBloop, penta(7 - i * 2) * 1.05f, penta(7 - i * 2) * 0.94f, 0.42f, 0.26f, i * 0.19f);
            break;
        case kSfxRecord:
            for (int i = 0; i < 5; i++) play(kPluck, penta(5 + i * 2), penta(5 + i * 2), 0.60f, 0.18f, i * 0.10f);
            break;
        case kSfxWarn: play(kPluck, 520, 520, 0.12f, 0.16f); break;
    }
}

// Un mic marimba generativ: patru acorduri, arpegii care nu se repeta identic.
struct Sequencer {
    float next = 0;
    int step = 0;
    void tick(float dt, float energy) {
        next -= dt;
        if (next > 0) return;
        next += lerp(0.36f, 0.24f, energy);
        static const int roots[4] = {48, 45, 41, 43};
        static const int chord[4][5] = {{0, 4, 7, 11, 14}, {0, 3, 7, 10, 14}, {0, 4, 7, 11, 14}, {0, 5, 7, 10, 14}};
        int bar = (step / 16) % 4, s = step % 16;
        float root = (float)roots[bar];
        if (s == 0) {
            play(kPad, midi(root), midi(root), 5.4f, 0.060f, 0, true);
            play(kPad, midi(root + 7), midi(root + 7), 5.4f, 0.040f, 0, true);
        }
        if (s % 8 == 0) play(kPluck, midi(root), midi(root), 0.9f, 0.11f, 0, true);
        float chance = s % 2 == 0 ? 0.72f : 0.28f + 0.5f * energy;
        if (noise() * 0.5f + 0.5f < chance) {
            int k = (int)((noise() * 0.5f + 0.5f) * 4.99f);
            float n = root + 24 + chord[bar][k];
            play(kPluck, midi(n), midi(n), 0.7f, 0.055f + 0.03f * (s % 4 == 0), 0, true);
        }
        step++;
    }
    static float lerp(float a, float b, float t) { return a + (b - a) * t; }
} seq;

float render(Voice& v, float dt) {
    if (v.wait > 0) {
        v.wait -= dt;
        return 0;
    }
    float k = v.t / v.dur;
    if (k >= 1) {
        v.on = false;
        return 0;
    }
    float out = 0, atk = std::fmin(1.0f, v.t / 0.004f);
    switch (v.wave) {
        case kBloop: {
            float f = v.f0 + (v.f1 - v.f0) * (1 - std::exp(-k * 7));
            v.ph += f * dt;
            float p = v.ph * 6.2831853f;
            float env = atk * (1 - k) * (1 - k);
            out = (std::sin(p) + 0.22f * std::sin(2 * p) * (1 - k)) * env;
            break;
        }
        case kThud: {
            float f = v.f1 + (v.f0 - v.f1) * std::exp(-k * 5);
            v.ph += f * dt;
            v.lp += (noise() - v.lp) * 0.08f;
            out = (std::sin(v.ph * 6.2831853f) + v.lp * 1.2f * (1 - k)) * atk * std::exp(-k * 4) * (1 - k);
            break;
        }
        case kPluck: {
            v.ph += v.f0 * dt;
            float p = v.ph * 6.2831853f;
            out = (std::sin(p) * std::exp(-k * 4.5f) + 0.28f * std::sin(p * 3.98f) * std::exp(-k * 16)) * atk * (1 - k);
            break;
        }
        case kNoise: {
            float f = v.f0 + (v.f1 - v.f0) * k;
            v.lp += (noise() - v.lp) * std::fmin(1.0f, f * dt * 6);
            out = v.lp * atk * (1 - k) * (1 - k);
            break;
        }
        case kPad: {
            v.ph += v.f0 * dt;
            float p = v.ph * 6.2831853f;
            float env = std::sin(k * 3.14159f);
            out = (std::sin(p) + 0.35f * std::sin(p * 2.003f) + 0.5f * std::sin(p * 1.004f)) * env * env;
            break;
        }
    }
    v.t += dt;
    return out * v.amp;
}

}  // namespace

void sfx(Sfx kind, float a, float b) {
    uint32_t h = head.load(std::memory_order_relaxed);
    if (h - tail.load(std::memory_order_acquire) >= kRing) return;
    ring[h % kRing] = {(int)kind, a, b};
    head.store(h + 1, std::memory_order_release);
}

void audioSettings(bool sound, bool music, float energy) {
    soundOn.store(sound, std::memory_order_relaxed);
    musicOn.store(music, std::memory_order_relaxed);
    musicEnergy.store(energy, std::memory_order_relaxed);
}

void audioRender(float* out, int frames, float rate) {
    bool snd = soundOn.load(std::memory_order_relaxed), mus = musicOn.load(std::memory_order_relaxed);
    float energy = musicEnergy.load(std::memory_order_relaxed);
    uint32_t t = tail.load(std::memory_order_relaxed), h = head.load(std::memory_order_acquire);
    for (; t != h; t++) {
        Event e = ring[t % kRing];
        if (snd) handle(e);
    }
    tail.store(t, std::memory_order_release);
    float dt = 1 / rate;
    if (mus) seq.tick(frames * dt, energy);
    for (int i = 0; i < frames; i++) {
        float s = 0, m = 0;
        for (auto& v : voices) {
            if (!v.on) continue;
            float x = render(v, dt);
            if (v.music) m += x;
            else s += x;
        }
        musicGain += ((mus ? 1.0f : 0.0f) - musicGain) * dt * 4;
        duck += ((std::fabs(s) > 0.05f ? 0.55f : 1.0f) - duck) * dt * 12;
        float x = s + m * musicGain * duck * 0.8f;
        dc += (x - dc) * dt * 20;
        out[i] = std::tanh((x - dc) * 1.1f) * 0.85f;
    }
}

}  // namespace zg
