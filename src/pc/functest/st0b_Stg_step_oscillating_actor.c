/* DATA-OK: synthetic fixtures. Family 828 (288 B, MATCHING, two copies: st0b Stg_step_oscillating_actor, st0d Stg_step_oscillating_actor; both
 * bodies changed in m7-stgunblock4 r1's formlint repair). The model is written from the st0b asm with the record's and
 * the table entry's asm offsets (PS1-layout), never from the C:
 *   Actor_move_by_heading(r, lh h+0, 0, 0); sh (lhu r+0x56 + lhu h+6) & 0xFFF at r+0x56.
 *   lh h+4 <= 0: return. q = (lh h+8 << 6) / lh h+4; v = lhu h+0xA + ((lh h+2 * lh D_800BBCF8[q]) >> 12);
 *   sh v at r+0x16; sw v << 16 at r+0x20. n = lhu h+8 + 1; sh n at h+8, then sh (s16)n % lh h+4 (a reload) at h+8. */
#include "functest.h"
#include "wraps.h"
#include "ovl/stgrec.h"
#include "runtime.h"
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

void st0b__Stg_step_oscillating_actor(StgRec *, StgTabRec *);
void st0d__Stg_step_oscillating_actor(StgRec *, StgTabRec *);

#define OS_REC 0x150000u
#define OS_TAB 0x150200u
#define OS_SIN 0x0BBCF8u /* D_800BBCF8 */
typedef struct {
    s32 rec, a, b, c;
    u8 r[0x60], h[0x0C];
} OsCall;
static OsCall os_want, os_got, *os_log;
static unsigned os_n_want, os_n_got, *os_n;
static u8 *os_ram;
static unsigned os_case;

static void w16(u8 *p, u32 v) { u16 x = (u16)v; memcpy(p, &x, 2); }
static u32 r16(const u8 *p) { u16 x; memcpy(&x, p, 2); return x; }
static s32 s16at(const u8 *p) { return (s16)r16(p); }

/* Actor_move_by_heading: logged with both records; it rewrites h+6 and r+0x56 so the later step must reload them. */
static void os_move(u8 *rec, s32 a, s32 b, s32 c) {
    (*os_n)++;
    os_log->rec = (s32)(rec - os_ram);
    os_log->a = a; os_log->b = b; os_log->c = c;
    memcpy(os_log->r, os_ram + OS_REC, sizeof os_log->r);
    memcpy(os_log->h, os_ram + OS_TAB, sizeof os_log->h);
    w16(os_ram + OS_TAB + 6 /* PS1-layout */, 0x0123u + os_case * 13);
    w16(os_ram + OS_REC + 0x56 /* PS1-layout */, 0x0F80u + os_case);
}

static void model(void) {
    u8 *r = os_ram + OS_REC, *h = os_ram + OS_TAB;
    s32 f04, q, v, n;
    /* PS1-layout: the asm offsets of the record (r) and of the table entry (h) */
    os_move(r, s16at(h + 0 /* PS1-layout */), 0, 0);
    w16(r + 0x56 /* PS1-layout */, (r16(r + 0x56 /* PS1-layout */) + r16(h + 6 /* PS1-layout */)) & 0xFFF);
    f04 = s16at(h + 4 /* PS1-layout */);
    if (f04 <= 0) return;
    q = (s32)((u32)s16at(h + 8 /* PS1-layout */) << 6) / f04;
    v = (s32)r16(h + 0x0A /* PS1-layout */) + ((s16at(h + 2 /* PS1-layout */) * s16at(os_ram + OS_SIN + (u32)q * 2)) >> 12);
    w16(r + 0x16 /* PS1-layout */, (u32)v);
    {
        u32 w = (u32)v << 16;
        memcpy(r + 0x20 /* PS1-layout */, &w, 4);
    }
    n = (s32)r16(h + 8 /* PS1-layout */) + 1;
    w16(h + 8 /* PS1-layout */, (u32)n);
    w16(h + 8 /* PS1-layout */, (u32)((s16)n % s16at(h + 4 /* PS1-layout */)));
}

static void run(void (*fn)(StgRec *, StgTabRec *)) {
    u8 *keep = malloc(PS1_RAM_SIZE), *want = malloc(PS1_RAM_SIZE);
    static const s16 per[] = {0, -3, 1, 2, 7, 64, 65, 100, 0x7FFF, -0x8000};
    FT_CHECK(keep && want);
    if (!keep || !want) { free(keep); free(want); return; }
    memcpy(keep, ps1ram, PS1_RAM_SIZE);
    for (os_case = 0; os_case < 260; os_case++) {
        unsigned j;
        s32 f04 = per[os_case % 10], f08;
        u8 *h = ps1ram + OS_TAB;
        for (j = 0; j < 0x60; j++) ps1ram[OS_REC + j] = (u8)(j * 89 + os_case * 31 + 5);
        for (j = 0; j < 0x0C; j++) h[j] = (u8)(j * 41 + os_case * 17 + 9);
        for (j = 0; j < 0x90; j++) w16(ps1ram + OS_SIN + j * 2, (u32)(j * 0x3B1 + os_case * 0x77) ^ (j & 1 ? 0x8000u : 0));
        /* the index q stays in 0..65 (the table entries filled above): f08 from -1 up to f04, or 0x7FFF with f04 0x7FFF */
        f08 = f04 > 0 ? (s32)((os_case / 10) % (unsigned)(f04 < 64 ? f04 + 1 : 66)) - (os_case % 3 == 0 && f04 > 64 ? 1 : 0) : (s32)os_case;
        if (f04 == 0x7FFF && os_case % 4 == 1) f08 = 0x7FFF;
        if (f04 > 0 && f04 < 64) f08 = (s32)((os_case / 10) % (unsigned)f04);
        w16(h + 4 /* PS1-layout */, (u32)f04);
        w16(h + 8 /* PS1-layout */, (u32)f08);
        memcpy(want, ps1ram, PS1_RAM_SIZE);
        memset(&os_want, 0, sizeof os_want);
        memset(&os_got, 0, sizeof os_got);
        os_n_want = os_n_got = 0;
        os_ram = want; os_log = &os_want; os_n = &os_n_want;
        model();
        os_ram = ps1ram; os_log = &os_got; os_n = &os_n_got;
        fn((StgRec *)(ps1ram + OS_REC), (StgTabRec *)(ps1ram + OS_TAB));
        FT_CHECK(memcmp(ps1ram, want, PS1_RAM_SIZE) == 0);
        FT_CHECK(os_n_got == os_n_want);
        FT_CHECK(memcmp(&os_got, &os_want, sizeof os_got) == 0);
    }
    memcpy(ps1ram, keep, PS1_RAM_SIZE);
    free(keep);
    free(want);
}

void functest_st0b_Stg_step_oscillating_actor(void) {
    FtMove *old = ft_hook_Actor_move_by_heading;
    ft_hook_Actor_move_by_heading = os_move;
    run(st0b__Stg_step_oscillating_actor);
    run(st0d__Stg_step_oscillating_actor);
    ft_hook_Actor_move_by_heading = old;
}
