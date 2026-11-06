/* DATA-OK: synthetic PS1-layout records. Assembly model checks five states
 * plus defaults, state-2 fallthrough, signed movement amount and zero args,
 * scene-byte guard, all ten scene-key checks, and the guarded final 74B8.
 * Every call compares full guarded record/scene images and ordered arguments. */
#include "functest.h"
#include "wraps.h"
#include "runtime.h"
#include <stdint.h>
#include <string.h>
extern u8 D_800C4C48[];
#define BASE 0x140000u
#define SIZE 0x600u
#define GUARD 16u
#define SUB 0x4E0u
#define EMAX 12u
static u8 initial[SIZE], expected[SIZE], scene_initial[64], scene_expected[64];
static struct Event { int kind; unsigned ao, bp; long long b, c; u8 image[SIZE], scene[64]; } events[EMAX];
static unsigned count, calls, mode;
static void half(u8 *p, unsigned o, u16 v) { memcpy(p + o, &v, 2); }
static void word(u8 *p, unsigned o, u32 v) { memcpy(p + o, &v, 4); }
static u16 gethalf(const u8 *p, unsigned o) { u16 v; memcpy(&v, p + o, 2); return v; }
static s32 getword(const u8 *p, unsigned o) { s32 v; memcpy(&v, p + o, 4); return v; }
static void copies(u8 *p) {
    memcpy(p + 0x2C /* PS1-layout */, p + 0x14 /* PS1-layout */, 8); memcpy(p + 0x34 /* PS1-layout */, p + 0x1C /* PS1-layout */, 16); memcpy(p + 0x5C /* PS1-layout */, p + 0x54 /* PS1-layout */, 8);
}
static void colors(u8 *p) {
    word(p, 0x158, 0x02000200); word(p, 0x15C, 0x200); half(p, 0x15E, 0x4210); word(p, 0x78, 0);
}
static void effects(u8 *p, u8 *sc, unsigned n, int kind);
static void add(int kind, unsigned ao, unsigned bp, long long b, long long c) {
    struct Event *e;
    FT_CHECK(count < EMAX); if (count >= EMAX) return;
    e = &events[count]; e->kind = kind; e->ao = ao; e->bp = bp; e->b = b; e->c = c;
    memcpy(e->image, expected, SIZE); memcpy(e->scene, scene_expected, sizeof e->scene);
    effects(expected + GUARD, scene_expected, count++, kind);
}
static long long hook(int k, long long a, long long b, long long c) {
    struct Event *e;
    FT_CHECK(calls < count); if (calls >= count) return 0;
    e = &events[calls];
    FT_CHECK(k == e->kind && (void *)(intptr_t)a == ps1ram + BASE + GUARD + e->ao);
    FT_CHECK(b == (e->bp ? (long long)(intptr_t)(ps1ram + BASE + GUARD + e->b) : e->b) && c == e->c);
    FT_CHECK(memcmp(ps1ram + BASE, e->image, SIZE) == 0);
    FT_CHECK(memcmp(D_800C4C48, e->scene, sizeof e->scene) == 0);
    effects(ps1ram + BASE + GUARD, D_800C4C48, calls++, k);
    return 0;
}
static void setup(unsigned state, s32 key, unsigned scene_mode, unsigned seed) {
    unsigned i;
    for (i = 0; i < SIZE; i++) initial[i] = (u8)(i * 37 + seed * 23);
    for (i = 0; i < sizeof scene_initial; i++) scene_initial[i] = (u8)(i * 19 + seed);
    initial[GUARD + 8] = (u8)state; scene_initial[9] = (u8)scene_mode; word(scene_initial, 0x10, (u32)key);
    count = calls = 0;
}
static void begin_model(void) {
    memcpy(expected, initial, SIZE); memcpy(scene_expected, scene_initial, sizeof scene_initial);
}
static void finish(void) {
    FT_CHECK(calls == count && memcmp(ps1ram + BASE, expected, SIZE) == 0);
    FT_CHECK(memcmp(D_800C4C48, scene_expected, sizeof scene_expected) == 0);
}

void st17__func_8010761C(StgRec *);
enum { MOVE = -108 };
static void effects(u8 *p, u8 *sc, unsigned n, int kind) {
    (void)kind;
    if (!mode) return;
    p[8] /* PS1-layout */ = (n & 1) ? 0xFF : 0x7F; p[0xC] /* PS1-layout */ ^= 0x37; p[0xD] /* PS1-layout */ ^= 0x72;
    p[0x14] /* PS1-layout */ ^= 0x31; p[0x54] /* PS1-layout */ ^= 0x73; p[SUB] /* PS1-layout */ ^= 0x37; p[0x15F] /* PS1-layout */ ^= 0x55;
    half(p, 0x48, mode == 1 ? 0x8000 : 0xFFFF);
    if (mode >= 2) { sc[9] /* PS1-layout */ = mode == 2 ? 6 : 5; word(sc, 0x10, 0xDA); }
}
static void move(u8 *p, s32 b, s32 c, s32 d) {
    FT_CHECK(d == 0); hook(MOVE, (long long)(intptr_t)p, b, c);
}
static void model(void) {
    u8 *p = expected + GUARD;
    s32 key;
    copies(p);
    switch (p[8] /* PS1-layout */) {
    case 0:
        p[0] /* PS1-layout */ |= 2; add(FTG_F9C4, 0, 0, 0, 0);
        colors(p); half(p, 0x44, 0); half(p, 0x46, 0); half(p, 0x48, 0); p[0xC] /* PS1-layout */ = p[0xD] /* PS1-layout */ = 0;
        add(FTG_ST17_7478, SUB, 0, 0, 0); add(FTG_ST17_7498, SUB, 0, 0, 0);
        add(FTG_22A8, 0, 0, 1, 0); p[8] /* PS1-layout */++; break;
    case 2:
        half(p, 0x48, 0x20); p[8] /* PS1-layout */++;
        add(MOVE, 0, 0, (s16)gethalf(p, 0x48), 0); add(FTG_2488, 0, 0, 0, 0); break;
    case 3: add(MOVE, 0, 0, (s16)gethalf(p, 0x48), 0); add(FTG_2488, 0, 0, 0, 0); break;
    case 1: case 4: add(FTG_33A28, 0, 0, 0, 0); add(FTG_346C, 0, 0, 0, 0); break;
    }
    if (scene_expected[9] != 6) return;
    key = getword(scene_expected, 0x10);
    if (key == 0x2D || key == 0xA0 || key == 0xC8) add(FTG_ST17_7478, SUB, 0, 1, 0);
    else if (key == 0x35 || key == 0xA8 || key == 0xD0) add(FTG_ST17_7478, SUB, 0, 0, 0);
    else if (key == 0x41) add(FTG_ST17_7498, SUB, 0, 2, 0);
    else if (key == 0x96 || key == 0xE6) add(FTG_ST17_7498, SUB, 0, 0, 0);
    else if (key == 0xDA) add(FTG_ST17_7498, SUB, 0, 1, 0);
    add(FTG_ST17_74B8, 0, 1, SUB, 0);
}
static void run(unsigned state, s32 key, unsigned scene_mode, u16 speed, unsigned seed) {
    setup(state, key, scene_mode, seed); half(initial + GUARD, 0x48, speed); begin_model(); model();
    memcpy(ps1ram + BASE, initial, SIZE); memcpy(D_800C4C48, scene_initial, sizeof scene_initial);
    st17__func_8010761C((StgRec *)(ps1ram + BASE + GUARD)); finish();
}
void functest_st17_func_8010761C(void) {
    static const s32 keys[] = {-1, 0, 0x2C, 0x2D, 0x2E, 0x34, 0x35, 0x36, 0x40, 0x41, 0x42,
        0x95, 0x96, 0x97, 0x9F, 0xA0, 0xA1, 0xA7, 0xA8, 0xA9, 0xC7, 0xC8, 0xC9,
        0xCF, 0xD0, 0xD1, 0xD9, 0xDA, 0xDB, 0xE5, 0xE6, 0xE7, 0x1002D, 0x7FFFFFFF, -0x7FFFFFFF - 1};
    static const u8 states[] = {0, 1, 2, 3, 4, 5, 0x7F, 0x80, 0xFF};
    static const u8 scene_modes[] = {5, 6, 7, 0x86};
    static const u16 speeds[] = {0, 1, 0x7FFF, 0x8000, 0xFFFF};
    unsigned s, k, m, v;
    ft_gen_hook = hook; ft_hook_func_8002FEA4 = move;
    for (mode = 0; mode < 4; mode++) for (s = 0; s < sizeof states; s++)
    for (k = 0; k < sizeof keys / sizeof keys[0]; k++) for (m = 0; m < sizeof scene_modes; m++)
    for (v = 0; v < sizeof speeds / sizeof speeds[0]; v++) run(states[s], keys[k], scene_modes[m], speeds[v], s + k + m + v);
    mode = 0;
    for (s = 0; s < 256; s++) run(s, 0, 6, 0x8000, s);
    ft_hook_func_8002FEA4 = NULL; ft_gen_hook = NULL;
}
