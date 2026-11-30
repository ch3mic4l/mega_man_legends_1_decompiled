/* DATA-OK: synthetic fixtures. Family 830 (280 B, MATCHING, two copies: st04 Stg_watch_turn_to_home_facing, st10 Stg_watch_turn_to_home_facing; both
 * bodies changed in m7-stgunblock4 r1's formlint repair). The model is written from the st04 asm with the record's
 * asm offsets (PS1-layout), never from the C:
 *   s = lbu +0x0A. s == 1: the turn below. s >= 2 (or not 0): return. s == 0: sb s + 1 at +0x0A, sb 0 at +0xAC;
 *   t = Bearing_step_yaw(r+0x14, r+0x354, lh +0x56, 0x800); t < 0: t = -(a second call), else a second call; sh t >>> 3
 *   at +0x64, sh 0x1E at +0x34C. Turn: d = Bearing_step_yaw(r+0x14, r+0x354, lh +0x56, lh +0x64); sh (lhu +0x56 + d) &
 *   0xFFF at +0x56; d << 16 == 0: lhu +0x348 | 2 stored, lbu +0x0A + 1 (a reload) stored. */
#include "functest.h"
#include "wraps.h"
#include "ovl/stgrec.h"
#include "runtime.h"
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

void st04__Stg_watch_turn_to_home_facing(StgRec *);
void st10__Stg_watch_turn_to_home_facing(StgRec *);

#define WT_REC 0x150000u
#define WT_LEN 0x360u
typedef struct {
    s32 a, b, base, lim;
    u8 rec[WT_LEN];
} WtCall;
static WtCall wt_want[4], wt_got[4], *wt_log;
static unsigned wt_n_want, wt_n_got, *wt_n;
static u8 *wt_ram;
static unsigned wt_case;

static void w16(u8 *p, u32 v) { u16 x = (u16)v; memcpy(p, &x, 2); }
static u32 r16(const u8 *p) { u16 x; memcpy(&x, p, 2); return x; }
static s32 s16at(const u8 *p) { return (s16)r16(p); }

/* Bearing_step_yaw: logged with the record; the result comes from a table by case and call number, and each call
 * rewrites +0x56, +0x64 and +0x0A so the later reads must reload them. */
static s32 wt_turn(SVECTOR *a, SVECTOR *b, s16 base, s32 lim) {
    static const s32 res[] = {0, 0x10000, -0x10000, 0x123, -0x456, 0x7FFF0000, -1, 0x2468, -0x8000, 0x30000, 8, -9};
    u8 *r = wt_ram + WT_REC;
    unsigned k = *wt_n;
    WtCall *e = &wt_log[k < 4 ? k : 3];
    (*wt_n)++;
    e->a = (s32)((u8 *)a - wt_ram);
    e->b = (s32)((u8 *)b - wt_ram);
    e->base = base;
    e->lim = lim;
    memcpy(e->rec, r, WT_LEN);
    w16(r + 0x56 /* PS1-layout */, 0x0700u + wt_case * 5 + k);
    w16(r + 0x64 /* PS1-layout */, 0x0040u + wt_case + k * 3);
    if (wt_case % 6 == 5) r[0x0A] /* PS1-layout */ = (u8)(r[0x0A] /* PS1-layout */ + 0x10);
    return res[(wt_case + k * 5) % 12];
}

static void model(void) {
    u8 *r = wt_ram + WT_REC;
    u32 s = r[0x0A]; /* PS1-layout */
    s32 d;
    if (s != 1) {
        s32 t;
        if (s >= 2 || s != 0) return;
        /* PS1-layout: the record's asm offsets (the header comment lists them) */
        r[0x0A] /* PS1-layout */ = (u8)(s + 1);
        r[0xAC] /* PS1-layout */ = 0;
        t = wt_turn((SVECTOR *)(r + 0x14 /* PS1-layout */), (SVECTOR *)(r + 0x354 /* PS1-layout */), (s16)s16at(r + 0x56 /* PS1-layout */), 0x800);
        if (t < 0) {
            t = -wt_turn((SVECTOR *)(r + 0x14 /* PS1-layout */), (SVECTOR *)(r + 0x354 /* PS1-layout */), (s16)s16at(r + 0x56 /* PS1-layout */), 0x800);
        } else {
            t = wt_turn((SVECTOR *)(r + 0x14 /* PS1-layout */), (SVECTOR *)(r + 0x354 /* PS1-layout */), (s16)s16at(r + 0x56 /* PS1-layout */), 0x800);
        }
        w16(r + 0x64 /* PS1-layout */, (u32)t >> 3);
        w16(r + 0x34C /* PS1-layout */, 0x1E);
    }
    d = wt_turn((SVECTOR *)(r + 0x14 /* PS1-layout */), (SVECTOR *)(r + 0x354 /* PS1-layout */), (s16)s16at(r + 0x56 /* PS1-layout */), s16at(r + 0x64 /* PS1-layout */));
    w16(r + 0x56 /* PS1-layout */, (r16(r + 0x56 /* PS1-layout */) + (u32)d) & 0xFFF);
    if (((u32)d << 16) == 0) {
        w16(r + 0x348 /* PS1-layout */, r16(r + 0x348 /* PS1-layout */) | 2);
        r[0x0A] /* PS1-layout */ = (u8)(r[0x0A] /* PS1-layout */ + 1);
    }
}

static void run(void (*fn)(StgRec *)) {
    u8 *keep = malloc(PS1_RAM_SIZE), *want = malloc(PS1_RAM_SIZE);
    static const u8 st[] = {0, 1, 2, 3, 0xFF, 0x81};
    FT_CHECK(keep && want);
    if (!keep || !want) { free(keep); free(want); return; }
    memcpy(keep, ps1ram, PS1_RAM_SIZE);
    for (wt_case = 0; wt_case < 240; wt_case++) {
        unsigned j;
        u8 *r = ps1ram + WT_REC;
        for (j = 0; j < WT_LEN; j++) r[j] = (u8)(j * 67 + wt_case * 23 + 11);
        r[0x0A] /* PS1-layout */ = st[(wt_case / 2) % 6];
        if (wt_case % 2 == 0) r[0x0A] /* PS1-layout */ = (u8)(wt_case % 4 == 0 ? 0 : 1);
        memcpy(want, ps1ram, PS1_RAM_SIZE);
        memset(wt_want, 0, sizeof wt_want);
        memset(wt_got, 0, sizeof wt_got);
        wt_n_want = wt_n_got = 0;
        wt_ram = want; wt_log = wt_want; wt_n = &wt_n_want;
        model();
        wt_ram = ps1ram; wt_log = wt_got; wt_n = &wt_n_got;
        fn((StgRec *)(ps1ram + WT_REC));
        FT_CHECK(memcmp(ps1ram, want, PS1_RAM_SIZE) == 0);
        FT_CHECK(wt_n_got == wt_n_want);
        FT_CHECK(memcmp(wt_got, wt_want, sizeof wt_got) == 0);
    }
    memcpy(ps1ram, keep, PS1_RAM_SIZE);
    free(keep);
    free(want);
}

void functest_st04_Stg_watch_turn_to_home_facing(void) {
    FtTurn *old = ft_hook_Bearing_step_yaw;
    ft_hook_Bearing_step_yaw = wt_turn;
    run(st04__Stg_watch_turn_to_home_facing);
    run(st10__Stg_watch_turn_to_home_facing);
    ft_hook_Bearing_step_yaw = old;
}
