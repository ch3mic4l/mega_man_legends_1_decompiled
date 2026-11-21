/* DATA-OK: synthetic PS1-layout records. Assembly model: motion and fAC
 * snapshots; f08 0/1/2/3/default; scene modes 3/4, every key arm and the
 * two-setter transition; 837C before the unsigned animation comparison and signed
 * sub+2 argument. Call-boundary images preserve order and callee effects. */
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

void st17__St17_group_09_step_scene_scripts(StgRec *);
static void effects(u8 *p, u8 *sc, unsigned n, int kind) {
    if (!mode) return;
    p[8] /* PS1-layout */ = (n & 1) ? 0xFF : 0x7F;
    p[0x14] /* PS1-layout */ ^= 0x31; p[0x54] /* PS1-layout */ ^= 0x73; p[SUB] /* PS1-layout */ ^= 0x37; p[0x15F] /* PS1-layout */ ^= 0x55;
    half(p, SUB + 2, mode == 1 ? 0x8000 : 0xFFFF);
    p[0xAC] /* PS1-layout */ = (u8)(0x80 + n); p[0xAD] /* PS1-layout */ = mode == 2 ? p[0xAC] /* PS1-layout */ : (u8)(p[0xAC] /* PS1-layout */ + 1);
    if (mode == 3 && kind != FTG_ST17_837C) { sc[9] /* PS1-layout */ = 3; word(sc, 0x10, 0x8C); }
    if (kind == FTG_ST17_837C && mode == 3) { p[0xAC] /* PS1-layout */ = 0xFF; p[0xAD] /* PS1-layout */ = 0; }
}
static void model(void) {
    u8 *p = expected + GUARD;
    s32 key;
    copies(p); p[0xAD] /* PS1-layout */ = p[0xAC] /* PS1-layout */;
    switch (p[8] /* PS1-layout */) {
    case 0:
        p[0] /* PS1-layout */ |= 2; add(FTG_F9C4, 0, 0, 0, 0);
        colors(p); p[0xAC] /* PS1-layout */ = 1; p[0xAD] /* PS1-layout */ = 0xFF; half(p, SUB + 2, 0);
        add(FTG_ST17_832C, 0, 1, SUB, 1); add(FTG_ST17_8354, 0, 1, SUB, 0); p[8] /* PS1-layout */++; break;
    case 1:
        p[0xAD] /* PS1-layout */ = 0xFF;
        if (scene_expected[9] == 3) {
            key = getword(scene_expected, 0x10);
            if (key == 0x37) add(FTG_ST17_832C, 0, 1, SUB, 3);
            else if (key == 0x41) { add(FTG_ST17_8354, 0, 1, SUB, 2); p[8] /* PS1-layout */++; }
        }
        break;
    case 2:
        if (scene_expected[9] == 3 && getword(scene_expected, 0x10) == 0x73) add(FTG_ST17_8354, 0, 1, SUB, 0);
        else if (scene_expected[9] == 4 && getword(scene_expected, 0x10) == 1) {
            p[0xAC] /* PS1-layout */ = 2; add(FTG_ST17_832C, 0, 1, SUB, 1); add(FTG_ST17_8354, 0, 1, SUB, 1); p[8] /* PS1-layout */++;
        }
        break;
    case 3:
        key = getword(scene_expected, 0x10);
        if (key == 0xA || key == 0x28) add(FTG_ST17_8354, 0, 1, SUB, 3);
        else if (key == 0x1E || key == 0x4B) add(FTG_ST17_8354, 0, 1, SUB, 1);
        else if (key == 0x5A) add(FTG_ST17_832C, 0, 1, SUB, 3);
        break;
    }
    add(FTG_ST17_837C, 0, 1, SUB, 0);
    if (p[0xAC] /* PS1-layout */ != p[0xAD] /* PS1-layout */) add(FTG_22A8, 0, 0, p[0xAC] /* PS1-layout */, (s16)gethalf(p, SUB + 2));
    else add(FTG_2488, 0, 0, 0, 0);
}
static void run(unsigned state, s32 key, unsigned scene_mode, unsigned seed) {
    setup(state, key, scene_mode, seed); begin_model(); model();
    memcpy(ps1ram + BASE, initial, SIZE); memcpy(D_800C4C48, scene_initial, sizeof scene_initial);
    st17__St17_group_09_step_scene_scripts((StgRec *)(ps1ram + BASE + GUARD)); finish();
}
void functest_st17_St17_group_09_step_scene_scripts(void) {
    static const s32 keys[] = {-1, 0, 1, 2, 9, 10, 11, 0x1D, 0x1E, 0x1F, 0x27, 0x28, 0x29,
        0x36, 0x37, 0x38, 0x40, 0x41, 0x42, 0x4A, 0x4B, 0x4C, 0x59, 0x5A, 0x5B,
        0x72, 0x73, 0x74, 0x10001, 0x7FFFFFFF, -0x7FFFFFFF - 1};
    static const u8 scene_modes[] = {2, 3, 4, 5, 0x83};
    unsigned state, k, m;
    ft_gen_hook = hook;
    for (mode = 0; mode < 4; mode++) for (state = 0; state < 256; state++)
    for (k = 0; k < sizeof keys / sizeof keys[0]; k++) for (m = 0; m < sizeof scene_modes; m++)
        run(state, keys[k], scene_modes[m], state + k + m);
    ft_gen_hook = NULL;
}
