/* DATA-OK: synthetic PS1-layout records. Assembly model checks the motion
 * snapshots, f08 0/1/2/3/default, ordered initialization, all six scene-key
 * checks (including 55's two calls), final 8504, and callback-written reloads. */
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

void st17__St17_group_09_step_timed_text(StgRec *);
static void effects(u8 *p, u8 *sc, unsigned n, int kind) {
    (void)kind;
    if (!mode) return;
    p[8] /* PS1-layout */ = (n & 1) ? 0xFF : 0x7F; p[0xD] /* PS1-layout */ = (u8)(0x81 + n);
    p[0x14] /* PS1-layout */ ^= 0x31; p[0x54] /* PS1-layout */ ^= 0x73; p[SUB] /* PS1-layout */ ^= 0x37; p[0x15F] /* PS1-layout */ ^= 0x55;
    if (mode >= 2) { static const u32 keys[] = {0x55, 0xA, 0xAA, 0x96}; word(sc, 0x10, keys[(n + mode) & 3]); }
}
static void model(void) {
    u8 *p = expected + GUARD;
    s32 key;
    copies(p);
    switch (p[8] /* PS1-layout */) {
    case 0:
        p[0] /* PS1-layout */ |= 2; add(FTG_F9C4, 0, 0, 0, 0);
        colors(p); half(p, 0x44, 0); half(p, 0x46, 0); half(p, 0x48, 0); p[0xC] /* PS1-layout */ = p[0xD] /* PS1-layout */ = 0;
        add(FTG_ST17_84C4, SUB, 0, 0, 0); add(FTG_ST17_84E4, SUB, 0, 0, 0);
        add(FTG_22A8, 0, 0, 3, 0); p[8] /* PS1-layout */++; break;
    case 1: case 3: add(FTG_2488, 0, 0, 0, 0); break;
    }
    key = getword(scene_expected, 0x10);
    if (key == 0xA || key == 0x69) add(FTG_ST17_84E4, SUB, 0, 1, 0);
    else if (key == 0x55) { add(FTG_ST17_84E4, SUB, 0, 0, 0); add(FTG_ST17_84C4, SUB, 0, 1, 0); }
    else if (key == 0x96) add(FTG_ST17_84E4, SUB, 0, 0, 0);
    else if (key == 0xA0 || key == 0xAA) add(FTG_ST17_84C4, SUB, 0, 1, 0);
    add(FTG_ST17_8504, 0, 1, SUB, 0);
}
static void run(unsigned state, s32 key, unsigned seed) {
    setup(state, key, 3, seed); begin_model(); model();
    memcpy(ps1ram + BASE, initial, SIZE); memcpy(D_800C4C48, scene_initial, sizeof scene_initial);
    st17__St17_group_09_step_timed_text((StgRec *)(ps1ram + BASE + GUARD)); finish();
}
void functest_st17_St17_group_09_step_timed_text(void) {
    static const s32 keys[] = {-1, 0, 9, 10, 11, 0x54, 0x55, 0x56, 0x68, 0x69, 0x6A,
        0x95, 0x96, 0x97, 0x9F, 0xA0, 0xA1, 0xA9, 0xAA, 0xAB, 0x10055, 0x7FFFFFFF, -0x7FFFFFFF - 1};
    unsigned state, k;
    ft_gen_hook = hook;
    for (mode = 0; mode < 4; mode++) for (state = 0; state < 256; state++)
        for (k = 0; k < sizeof keys / sizeof keys[0]; k++) run(state, keys[k], state + k);
    ft_gen_hook = NULL;
}
