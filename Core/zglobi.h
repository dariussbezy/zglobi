// API C al nucleului Zglobi. Aplicatia iOS si previzualizarea web folosesc exact aceleasi functii.
#pragma once
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    float x, y;        // puncte pe ecran
    float u, v;        // coordonate locale (depind de mode)
    float p[4];        // parametri de forma
    float mode;        // 0 culoare, 1 text, 2 jeleu, 3 dreptunghi rotunjit, 4 contur
    uint32_t col;      // RGBA8, r in octetul cel mai putin semnificativ
    uint32_t col2;
    float pad;
} ZGVertex;

enum { ZG_TOUCH_DOWN = 0, ZG_TOUCH_MOVE = 1, ZG_TOUCH_UP = 2, ZG_TOUCH_CANCEL = 3 };
enum { ZG_HAPTIC_LIGHT = 0, ZG_HAPTIC_MEDIUM, ZG_HAPTIC_HEAVY, ZG_HAPTIC_SUCCESS, ZG_HAPTIC_WARNING, ZG_HAPTIC_TICK };

// lang: 0 romana, 1 engleza (folosita doar pana cand jucatorul alege alta).
void zg_init(uint32_t seed, int lang);
void zg_load(const char* data, int length);
int zg_save(char* out, int capacity);     // intoarce lungimea; 0 daca nu incape
int zg_take_dirty(void);                  // 1 daca s-a schimbat ceva ce merita salvat

void zg_resize(float width, float height, float safeTop, float safeBottom);
void zg_touch(int phase, float x, float y);
void zg_pause(void);                      // aplicatia pleaca in fundal
void zg_update(float dt);

void zg_draw(void);
const ZGVertex* zg_vertices(void);
int zg_vertex_count(void);
const uint32_t* zg_indices(void);
int zg_index_count(void);
int zg_is_night(void);

const uint8_t* zg_atlas(int* width, int* height);
const char* zg_shader_common(void);       // corpul comun al shaderului (GLSL si Metal)

// Se poate apela din firul audio; mono, aditiv peste liniste.
void zg_audio(float* out, int frames, float sampleRate);
// -1 daca nu e nimic; altfel tip * 1000 + intensitate (0..100).
int zg_poll_haptic(void);

int zg_score(void);
// Folosite doar de teste si capturi.
void zg_debug(int command, float a, float b);

#ifdef __cplusplus
}
#endif
