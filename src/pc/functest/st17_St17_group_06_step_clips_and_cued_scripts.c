/* DATA-OK: synthetic PS1-layout records. Assembly model: six-state/default
 * dispatch, state-0 fallthrough and rereads, signed-byte completion flag,
 * 16-bit timer increment, six scene keys, ordered two-helper arm at 87,
 * then 7330 and unsigned-animation/signed-parameter tail. */
#include "functest.h"
#include "wraps.h"
#include "runtime.h"
#include "scene.h"
#include <stdint.h>
#include <string.h>
extern u8 D_800C4C48[];
extern s32 D_800C4C58;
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

void st17__St17_group_06_step_clips_and_cued_scripts(StgRec *);
static void effects(u8 *p, u8 *sc, unsigned n, int kind) {
    if (!mode) return;
    p[8] /* PS1-layout */ = (n & 1) ? 0xFF : 0x7F;
    p[0x14] /* PS1-layout */ ^= 0x31; p[0x54] /* PS1-layout */ ^= 0x73; p[0x15F] /* PS1-layout */ ^= 0x55;
    half(p, SUB, mode == 1 ? 0x92 : mode == 2 ? 0xFFFF : 0x8092);
    half(p, SUB + 2, mode == 1 ? 0x8000 : 0xFFFF);
    p[0xAC] /* PS1-layout */ = (u8)(0x80 + n); p[0xAD] /* PS1-layout */ = mode == 2 ? p[0xAC] /* PS1-layout */ : (u8)(p[0xAC] /* PS1-layout */ + 1);
    if (mode == 3 && kind != FTG_ST17_7330) word(sc, 0x10, 0x87);
}
static void model(void) {
    u8 *p = expected + GUARD;
    s32 key;
    copies(p); p[0xAD] /* PS1-layout */ = p[0xAC] /* PS1-layout */;
    switch (p[8] /* PS1-layout */) {
    case 0:
        p[0] /* PS1-layout */ |= 2; add(FTG_F9C4, 0, 0, 0, 0);
        colors(p); p[0xAC] /* PS1-layout */ = 6; p[0xAD] /* PS1-layout */ = 0xFF; half(p, SUB + 2, 0x37); half(p, SUB, 0);
        add(FTG_ST17_72E0, 0, 1, SUB, 0); add(FTG_ST17_7308, 0, 1, SUB, 0); p[8] /* PS1-layout */++;
        if (gethalf(p, SUB) == 0x92) p[8] /* PS1-layout */++;
        break;
    case 1: if (gethalf(p, SUB) == 0x92) p[8] /* PS1-layout */++; break;
    case 2: p[0xAC] /* PS1-layout */ = 7; half(p, SUB + 2, 0); p[8] /* PS1-layout */++; break;
    case 3: if (p[0xA7] /* PS1-layout */ == 0xFF) p[8] /* PS1-layout */++; break;
    case 4: p[0xAC] /* PS1-layout */ = 8; p[8] /* PS1-layout */++; break;
    }
    half(p, SUB, (u16)(gethalf(p, SUB) + 1));
    key = getword(scene_expected, 0x10);
    if (key == 0x1E || key == 0x37 || key == 0x91) add(FTG_ST17_7308, 0, 1, SUB, 1);
    else if (key == 0x87) { add(FTG_ST17_72E0, 0, 1, SUB, 1); add(FTG_ST17_7308, 0, 1, SUB, 0); }
    else if (key == 0x2D || key == 0xAF) add(FTG_ST17_7308, 0, 1, SUB, 0);
    add(FTG_ST17_7330, 0, 1, SUB, 0);
    if (p[0xAC] /* PS1-layout */ != p[0xAD] /* PS1-layout */) add(FTG_22A8, 0, 0, p[0xAC] /* PS1-layout */, (s16)gethalf(p, SUB + 2));
    else add(FTG_2488, 0, 0, 0, 0);
}
static void run(unsigned state, s32 key, u16 timer, u8 flag, unsigned seed) {
    setup(state, key, 3, seed); half(initial + GUARD, SUB, timer); initial[GUARD + 0xA7] = flag;
    begin_model(); model();
    memcpy(ps1ram + BASE, initial, SIZE); memcpy(D_800C4C48, scene_initial, sizeof scene_initial);
    st17__St17_group_06_step_clips_and_cued_scripts((StgRec *)(ps1ram + BASE + GUARD)); finish();
}
static u32 agetword(const u8 *p, unsigned o) { u32 v; memcpy(&v, p + o, 4); return v; }
/* The function reads the scene key as Scene_work.f10, the overlays' second link name for D_800C4C48 (config/link_aliases.us.txt,
 * include/scene.h; m7-sceneal1), while this test sets it through D_800C4C48. alias_checks proves the two names reach the same ps1ram
 * bytes (tools/pc/gen_syms.py gives them one slot): the same address, every field written through the bytes read back through the
 * typed record, and fields stored through the record read back through the bytes and main's scalar name for +0x10 (D_800C4C58,
 * by value: its address is the array's business, extentlint). */
static void alias_checks(void) {
    u8 saved[sizeof(SceneRec)];
    unsigned i;

    FT_CHECK(sizeof(SceneRec) == 0xA8);
    FT_CHECK((u8 *)&Scene_work == D_800C4C48);
    FT_CHECK((uintptr_t)D_800C4C48 >= (uintptr_t)ps1ram && (uintptr_t)D_800C4C48 + sizeof(SceneRec) <= (uintptr_t)ps1ram + PS1_RAM_SIZE);
    memcpy(saved, D_800C4C48, sizeof saved);

    /* bytes -> record */
    for (i = 0; i < sizeof(SceneRec); i++) D_800C4C48[i] = (u8)(i * 29 + 7);
    FT_CHECK(Scene_work.active == D_800C4C48[0] && Scene_work.mode == D_800C4C48[1]);
    FT_CHECK(Scene_work.state == D_800C4C48[4] && Scene_work.sub == D_800C4C48[5] && Scene_work.f06 == D_800C4C48[6] && Scene_work.f07 == D_800C4C48[7]);
    FT_CHECK(Scene_work.first_selector == D_800C4C48[8] && Scene_work.second_selector == D_800C4C48[9]);
    FT_CHECK(Scene_work.f0A == D_800C4C48[10] && Scene_work.f0B == D_800C4C48[11]);
    FT_CHECK((u32)Scene_work.countdown == agetword(D_800C4C48, 0x0C) && (u32)Scene_work.record_frames == agetword(D_800C4C48, 0x10));
    FT_CHECK((u32)Scene_work.script_total_frames == agetword(D_800C4C48, 0x14) && (u32)Scene_work.script_first_selector_frames == agetword(D_800C4C48, 0x18));
    FT_CHECK((u32)Scene_work.script_second_selector_frames == agetword(D_800C4C48, 0x1C) && Scene_work.slots[0] == agetword(D_800C4C48, 0x24));
    for (i = 0; i < 16; i++) FT_CHECK(Scene_work.slots[i] == agetword(D_800C4C48, 0x24 + 4 * i));
    FT_CHECK(Scene_work.f64 == agetword(D_800C4C48, 0x64));
    FT_CHECK(Scene_work.fA0 == agetword(D_800C4C48, 0xA0) && Scene_work.script_record == agetword(D_800C4C48, 0xA4));

    /* record -> bytes */
    Scene_work.active = 0x5A;
    Scene_work.record_frames = 0x00000087;
    Scene_work.slots[14] = 0x13572468u;
    Scene_work.script_record = 0x8BADF00Du;
    FT_CHECK(D_800C4C48[0] == 0x5A && D_800C4C58 == 0x87 && agetword(D_800C4C48, 0x10) == 0x87u);
    FT_CHECK(agetword(D_800C4C48, 0x28 + 4 * 13) == 0x13572468u && agetword(D_800C4C48, 0xA4) == 0x8BADF00Du);
    word(D_800C4C48, 0x10, 0x2D);
    FT_CHECK(Scene_work.record_frames == 0x2D);

    memcpy(D_800C4C48, saved, sizeof saved);
}
void functest_st17_St17_group_06_step_clips_and_cued_scripts(void) {
    static const s32 keys[] = {-1, 0, 0x1D, 0x1E, 0x1F, 0x2C, 0x2D, 0x2E, 0x36, 0x37, 0x38,
        0x86, 0x87, 0x88, 0x90, 0x91, 0x92, 0xAE, 0xAF, 0xB0, 0x1001E, 0x7FFFFFFF, -0x7FFFFFFF - 1};
    static const u8 states[] = {0, 1, 2, 3, 4, 5, 6, 0x7F, 0x80, 0xFF};
    static const u16 timers[] = {0, 0x91, 0x92, 0x93, 0x8092, 0xFFFF};
    static const u8 flags[] = {0, 0x7F, 0x80, 0xFE, 0xFF};
    unsigned s, k, t, f;
    alias_checks();
    ft_gen_hook = hook;
    for (mode = 0; mode < 4; mode++) for (s = 0; s < sizeof states; s++)
    for (k = 0; k < sizeof keys / sizeof keys[0]; k++) for (t = 0; t < sizeof timers / sizeof timers[0]; t++)
    for (f = 0; f < sizeof flags; f++) run(states[s], keys[k], timers[t], flags[f], s + k + t + f);
    mode = 0;
    for (s = 0; s < 256; s++) run(s, 0, 0xFFFF, 0xFF, s);
    ft_gen_hook = NULL;
}
