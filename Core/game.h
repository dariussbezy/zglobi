#pragma once
#include <string>
#include <vector>

#include "audio.h"
#include "physics.h"
#include "render.h"
#include "zglobi.h"

namespace zg {

constexpr int kTiers = 12;
constexpr int kModes = 3;
constexpr int kAbilities = 4;
extern const float kRadius[kTiers];

enum Mode { kClassic = 0, kTimed = 1, kRelax = 2 };
enum Ability { kSwap = 0, kShake = 1, kWiden = 2, kPopOne = 3 };
enum Screen { kMenu, kPlay };
enum Panel { kNone, kPause, kSettings, kOver, kHelp };
enum Mood { kCalm, kHappy, kSurprised, kScared };

enum Action {
    kActNone, kActPlay, kActNew, kActMode0, kActMode1, kActMode2, kActSettings, kActHelp, kActPause, kActResume, kActRestart,
    kActMenu, kActClose, kActSound, kActMusic, kActHaptics, kActNight, kActLang, kActAbility0, kActAbility1, kActAbility2, kActAbility3
};

struct Settings {
    bool sound = true, music = true, haptics = true, night = false;
    int lang = 0;
};

struct Run {
    bool active = false;
    int mode = 0;
    int score = 0;
    float timeLeft = 0;
    float turbo = 0;       // 0..1
    float turboT = 0;      // secunde ramase
    int abil[kAbilities] = {1, 1, 1, 1};
    int cur = 0, next = 0;
    int drops = 0, merges = 0, top = 0, bestCombo = 0;
};

struct Theme {
    Color wallTop, wallBottom, halo, counter, counterLip, well, ink, soft, card, cardInk, cardSoft, glass, glassEdge;
};

struct Button {
    int action;
    float x, y, hw, hh;
};
struct Popup {
    Vec2 at;
    std::string s;
    float t, size;
    Color c;
};
struct Drip {
    Vec2 p, v;
    float r, t, life;
    Color c;
};
struct Ripple {
    Vec2 p;
    float r, t;
    Color c;
};

struct Layout {
    float W = 393, H = 852, top = 59, bottom = 34;
    float u = 1, cx = 196, floorY = 650, counterY = 664, turboY = 680, stripY = 714, abilY = 777, hudY = 70;
};

struct Game {
    // --- stare persistenta
    Settings set;
    int best[kModes] = {0, 0, 0};
    unsigned seen = 0;
    int games = 0, totalMerges = 0, tutorial = 0;
    int mode = kClassic;
    std::string saved[kModes];
    bool dirty = false;

    // --- stare curenta
    Screen screen = kMenu;
    Panel panel = kNone, panelUnder = kNone;
    float panelT = 0;
    World w;
    Run run;
    Layout L;
    uint32_t rng = 1;
    double clock = 0;
    float acc = 0;
    float shown = 0;             // scorul afisat, urca lin
    float dropX = 0, dropV = 0, dropLag = 0;
    float cool = 0, heldT = 0;
    bool aiming = false, poking = false;
    bool targeting = false;
    float combo = 0, comboT = 0;
    float shakeT = 0, widenT = 0;
    float quake = 0;
    float danger = 0, warnIn = 0;
    bool ending = false;         // bilele se sparg pe rand inainte de panoul final
    bool timeUp = false, record = false;
    float endT = 0;
    float bump[kAbilities] = {0, 0, 0, 0};
    float discT[kTiers] = {};
    float menuSpawn = 0;
    int pressed = kActNone;
    float pressT = 0;
    int pressPointer = 0;
    Vec2 lastTouch;
    double lastTouchT = 0;
    std::vector<Button> buttons;
    std::vector<Popup> popups;
    std::vector<Drip> drips;
    std::vector<Ripple> ripples;
    std::vector<int> haptics;
    DrawList d;
    bool iconMode = false;       // doar bilele, pentru iconita aplicatiei

    // --- logica (game.cpp)
    void init(uint32_t seed, int lang);
    void load(const std::string& s);
    std::string save();
    void resize(float W, float H, float top, float bottom);
    void touch(int phase, float x, float y);
    void update(float dt);
    void fixedStep(float dt);
    void act(int action);
    void startRun(int mode, bool fresh);
    void leaveRun();
    void enterMenu();
    void drop();
    void merge(const Contact& c);
    void useAbility(int k);
    void popBlob(Blob& b, bool score);
    void addScore(int pts);
    void addTurbo(float v);
    void beginEnd(bool timeout);
    void finish();
    void splash(Vec2 at, float r, Color c, int n);
    void haptic(int kind, int strength);
    void open(Panel p);
    int randomTier();
    float rnd();
    float dropLimit(int tier) const;
    float lineY() const { return -(w.height - 34); }
    float dropY() const { return -(w.height + 50); }
    std::string packRun() const;
    bool unpackRun(const std::string& s);

    // --- desen (view.cpp)
    void draw();
    Vec2 S(Vec2 p) const { return {L.cx + p.x * L.u, L.floorY + p.y * L.u}; }
    Vec2 toWorld(float x, float y) const { return {(x - L.cx) / L.u, (y - L.floorY) / L.u}; }
    const char* T(const char* ro, const char* en) const { return set.lang ? en : ro; }
    std::string num(int v) const;
    void drawBackdrop(const Theme& t);
    void drawJarBack(const Theme& t);
    void drawJarFront(const Theme& t);
    void drawBlob(const Blob& b);
    void drawOrb(Vec2 at, float r, int tier, bool face, float sx = 1, float sy = 1, int mood = kCalm, float blink = 0);
    void drawEffects();
    void drawHud(const Theme& t);
    void drawCounter(const Theme& t);
    void drawMenu(const Theme& t);
    void drawPanel(const Theme& t);
    void drawAim(const Theme& t);
    void icon(int kind, float x, float y, float s, Color c);
    bool button(int action, float x, float y, float hw, float hh);  // inregistreaza; intoarce daca e apasat
    void bigButton(int action, float x, float y, float hw, float hh, const std::string& label, Color fill, Color lip, Color ink, float size = 24);
    void toggle(int action, float y, const std::string& label, bool on, const Theme& t);
};

const Theme& theme(bool night);
Color tierColor(int t);
Color tierDeep(int t);
const char* tierName(int t, int lang);

enum { kIconPause = 10, kIconGear, kIconHelp, kIconClose, kIconPlay, kIconClock, kIconLeaf, kIconCup };

}  // namespace zg
