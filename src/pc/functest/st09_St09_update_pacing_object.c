/* DATA-OK: invented records, handler addresses, callback results and matrix bytes.
 * Assembly oracle: st09 0x115A0C..0x115BCC. Copy 8 bytes +14 -> +2C,
 * 16 bytes +1C -> +34, 8 bytes +54 -> +5C; sw 808080 at +B4 before
 * rand; sh result at +CE; test +BC & 39000000 for sound A3. Dispatch
 * unsigned byte +9 through 11E310. Copy POST-handler +14 -> +AC, call
 * RotMatrix(+54,+8C), write words 11E9B8/BC/C0 = 200, ScaleMatrix.
 * Reload +0 bit 2 for C8CC(rec,50,200,0), then reload bit 1 for
 * 341BC(pos,50,0,E000,+1,rec+BC,29000000|((+3&7F)*2),0,80).
 * The oracle uses byte offsets, not production structs. Recording doubles
 * compare whole RAM/scratchpad at every call; handler changes position,
 * rotation and flags, scaling changes flags, and C8CC toggles bit 1.
 * Sweep all initial/post-handler flag combinations and each sound mask,
 * two placements and both handler entries. The vector padding is preserved.
 */
#include "fullmem.h"
#include "wraps.h"
#include "r4.h"
#include "ovl/stgrec.h"
#include <stdint.h>

void st09__St09_update_pacing_object(StgRec *);
#define TAB 0x11E310u
#define SCALE 0x11E9B8u
enum { K_RAND, K_SOUND, K_HANDLER, K_ROT, K_SCALE, K_C8, K_EFFECT };
static FmImg saved, start, expected, at_call[7], actual;
static unsigned kinds[7], ncall, next, rec, post_flags, handler_id;
static s32 random_result;
static void put16(u8 *p, u32 at, u16 v) { memcpy(p + at, &v, 2); }
static void put32(u8 *p, u32 at, u32 v) { memcpy(p + at, &v, 4); }
static void change(u8 *p, unsigned kind) {
    unsigned i;
    if (kind == K_HANDLER) {
        for (i = 0; i < 8; i++) p[rec + 0x14 + i] = (u8)(0xA1 + i + handler_id);
        put16(p, rec + 0x56, 0x8034);
        p[rec] = (u8)post_flags;
        p[rec + 1] = 0xE5;
        p[rec + 3] = 0xFD;
    } else if (kind == K_ROT) {
        for (i = 0; i < 32; i++) p[rec + 0x8C + i] = (u8)(0x37 + i * 3);
    } else if (kind == K_SCALE) {
        put16(p, rec + 0x8C, 0x4321);
        p[rec] ^= 3;
    } else if (kind == K_C8) {
        p[rec] ^= 1;
    } else if (kind == K_EFFECT) {
        p[rec + 0xBF] ^= 0x5A;
    }
}
static void expect_call(unsigned kind) {
    FT_CHECK(ncall < 7);
    kinds[ncall] = kind;
    fm_copy(&at_call[ncall++], &expected);
    change(expected.ram, kind);
}
static void observe(unsigned kind) {
    FT_CHECK(next < ncall);
    if (next >= ncall) return;
    FT_CHECK(kinds[next] == kind);
    fm_save(&actual);
    FT_CHECK(fm_equal(&actual, &at_call[next]));
    next++;
    change(ps1ram, kind);
}
static long long generic(int kind, long long a, long long b, long long c) {
    if (kind == FTG_RAND) { observe(K_RAND); return random_result; }
    FT_CHECK(kind == FTG_C8CC);
    FT_CHECK((u8 *)(uintptr_t)a == ps1ram + rec && b == 0x50 && c == 0x200);
    observe(K_C8);
    return 0;
}
static void sound(s16 id, void *p) {
    FT_CHECK(id == 0xA3 && p == ps1ram + rec + 0x14);
    observe(K_SOUND);
}
static void handler(StgRec *p, unsigned id) {
    FT_CHECK((u8 *)p == ps1ram + rec && id == handler_id);
    observe(K_HANDLER);
}
static void first(StgRec *p) { handler(p, 0); }
static void second(StgRec *p) { handler(p, 1); }
static const Ps1FnEntry entries[] = {
    {PS1_KSEG0_BASE | 0x26700u, (void (*)(void))first},
    {PS1_KSEG0_BASE | 0x26704u, (void (*)(void))second},
};
static const char *const names[] = {"pacing_first", "pacing_second"};
static const Ps1FnTable table = {entries, names, 2, NULL, 0};
static MATRIX *rotate(SVECTOR *v, MATRIX *m) {
    FT_CHECK((u8 *)v == ps1ram + rec + 0x54 && (u8 *)m == ps1ram + rec + 0x8C);
    observe(K_ROT);
    return m;
}
static MATRIX *scale(MATRIX *m, VECTOR *v) {
    FT_CHECK((u8 *)m == ps1ram + rec + 0x8C && (u8 *)v == ps1ram + SCALE);
    FT_CHECK(v->vx == 0x200 && v->vy == 0x200 && v->vz == 0x200);
    observe(K_SCALE);
    return m;
}
static s32 effect(u8 *a, s32 b, s32 c, s32 d, s32 e, u8 *f, s32 g, s32 h, s32 i) {
    FT_CHECK(a == ps1ram + rec + 0x14 && b == 0x50 && c == 0 && d == 0xE000);
    FT_CHECK(e == 0xE5 && f == ps1ram + rec + 0xBC && (u32)g == 0x290000FAu && h == 0 && i == 0x80);
    observe(K_EFFECT);
    return 0;
}
void functest_st09_St09_update_pacing_object(void) {
    static const u32 near[] = {0, 1, 0x01000000, 0x08000000, 0x10000000, 0x20000000, 0xC6FFFFFF};
    unsigned place, initial, post, mask, count = 0;
    fm_save(&saved);
    pc_r4_install(&table);
    ft_gen_hook = generic;
    ft_hook_Sound_queue_command_at = sound;
    ft_hook_RotMatrix = rotate;
    ft_hook_ScaleMatrix = scale;
    ft_hook_Nearobj_append_single = effect;
    fm_pattern();
    fm_save(&start);
    for (place = 0; place < 2; place++) for (initial = 0; initial < 4; initial++)
    for (post = 0; post < 4; post++) for (mask = 0; mask < 7; mask++) {
        fm_load(&start);
        rec = 0x140000u + place * 0x10004u;
        post_flags = post;
        handler_id = (initial + post + mask) & 1;
        random_result = (s32)(0x8123B456u + count * 70001u);
        ps1ram[rec] = (u8)initial;
        ps1ram[rec + 9] = (u8)(count % 256);
        put32(ps1ram, rec + 0xBC, near[mask]);
        put32(ps1ram, TAB + ps1ram[rec + 9] * 4u, entries[handler_id].addr);
        fm_save(&expected);
        memcpy(expected.ram + rec + 0x2C, expected.ram + rec + 0x14, 8);
        memcpy(expected.ram + rec + 0x34, expected.ram + rec + 0x1C, 16);
        memcpy(expected.ram + rec + 0x5C, expected.ram + rec + 0x54, 8);
        put32(expected.ram, rec + 0xB4, 0x808080);
        ncall = 0;
        expect_call(K_RAND);
        put16(expected.ram, rec + 0xCE, (u16)random_result);
        if (near[mask] & 0x39000000) expect_call(K_SOUND);
        expect_call(K_HANDLER);
        memcpy(expected.ram + rec + 0xAC, expected.ram + rec + 0x14, 8);
        expect_call(K_ROT);
        put32(expected.ram, SCALE, 0x200);
        put32(expected.ram, SCALE + 4, 0x200);
        put32(expected.ram, SCALE + 8, 0x200);
        expect_call(K_SCALE);
        if (expected.ram[rec] & 2) expect_call(K_C8);
        if (expected.ram[rec] & 1) expect_call(K_EFFECT);
        next = 0;
        st09__St09_update_pacing_object((StgRec *)(ps1ram + rec));
        FT_CHECK(next == ncall);
        fm_save(&actual);
        FT_CHECK(fm_cmp("st09_St09_update_pacing_object", "C", &expected, &actual) == 0);
        actual.scr[FM_FAR_SCR] ^= 1;
        FT_CHECK(!fm_equal(&actual, &expected));
        count++;
    }
    FT_CHECK(count == 224);
    actual.scr[FM_FAR_SCR] ^= 1;
    fm_copy(&expected, &actual);
    count = 0;
    fm_copy(&at_call[0], &actual);
    FT_CHECK(fm_far_controls(&expected, &actual, &at_call[0], &count) == 2 && count == 2);
    ft_gen_hook = NULL;
    ft_hook_Sound_queue_command_at = NULL;
    ft_hook_RotMatrix = NULL;
    ft_hook_ScaleMatrix = NULL;
    ft_hook_Nearobj_append_single = NULL;
    pc_r4_install(NULL);
    fm_load(&saved);
    fm_save(&actual);
    FT_CHECK(fm_equal(&saved, &actual));
}
