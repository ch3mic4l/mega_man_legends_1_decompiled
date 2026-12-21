/* DATA-OK: synthetic actor images and callee results. m7-d16sweep5 r1: st09 Stg_actor_wait_or_wake and Stg_actor_wander_walk, two state
 * handlers with D16 sites (the halfword +0xA = 0 over state and f0B, now STG_SET_BYTE_PAIR).
 * ASM Stg_actor_wait_or_wake: state 0: state 1 (2 with f03 & 0x80), fAC 0, +0x32C 0x1E, +0x330 0, f03 &= 0x7F, then the state 1
 * code: +0x32C -= 1 and, below 0 (s16), +0x328 |= 1. State 2: +0x328 |= 0x20; with f03 & 0x20 the site needs
 * Sce_flag_test((u16)f362) != 0; else with (u32)f80 > 0x31FFFF it needs the low 24 bits of +0x33C; else it runs; the
 * site is f09 = 3 and the halfword clear.
 * ASM Stg_actor_wander_walk: state 0: state 1, fAC 1, +0x330 0, then state 1: sound 0xB0 when (s8)fA6 == 1; f56 = (f56 + f66)
 * & 0xFFF; Actor_move_by_heading(rec, 0x34, 0, 0); +0x370 = Contact_move_actor(rec); h = Record_height_probe(rec); pos.y = h, fix.y = h
 * << 16. A height step over 0x20 against pos2.y: pos = pos2, fix = fix2, then (as for a probe & 0xF00 without the
 * step) f09 = 1, the site, f0E = 4 with +0x328 & 0x10, else 2. Otherwise +0x328 & 0x10 sets +0x328 |= 1.
 * The test plans every call with the whole record image (+0..+0x37F) at that call and the final image. Negative
 * controls where a site ran: models with the state byte or f0B not cleared, or with +0x8/+0x9 also cleared (a word
 * store), must each differ (each counted). The record window is saved and put back. */
#include "functest.h"
#include "wraps.h"
#include "common.h"
#include "ovl/stgrec.h"
#include "runtime.h"
#include <stdint.h>
#include <string.h>

void st09__Stg_actor_wait_or_wake(StgRec *);
void st09__Stg_actor_wander_walk(StgRec *);

#define FA_REC 0x140000u
#define FA_WIN 0x380u
#define FA_MOVE 1
#define FA_PROBE 2
#define FA_GROUND 3
#define FA_SOUND 4
#define FA_FLAG 5

static u8 fa_want[FA_WIN];
static struct { int kind; s32 a; u8 img[FA_WIN]; } fa_ev[8];
static unsigned fa_planned, fa_seen;
static s32 fa_ground, fa_probe, fa_flag;

static u16 g16(const u8 *p, unsigned o) { u16 v; memcpy(&v, p + o, 2); return v; }
static u32 g32(const u8 *p, unsigned o) { u32 v; memcpy(&v, p + o, 4); return v; }
static void p16(u8 *p, unsigned o, u16 v) { memcpy(p + o, &v, 2); }
static void p32(u8 *p, unsigned o, u32 v) { memcpy(p + o, &v, 4); }

static void fa_plan(int kind, s32 a) {
    unsigned n = fa_planned++;
    FT_CHECK(n < 8);
    if (n >= 8) return;
    fa_ev[n].kind = kind; fa_ev[n].a = a;
    memcpy(fa_ev[n].img, fa_want, FA_WIN);
}
static void fa_see(int kind, s32 a) {
    unsigned n = fa_seen++;
    FT_CHECK(n < fa_planned);
    if (n >= fa_planned) return;
    FT_CHECK(kind == fa_ev[n].kind && a == fa_ev[n].a);
    FT_CHECK(memcmp(ps1ram + FA_REC, fa_ev[n].img, FA_WIN) == 0);
}
static int fa_isrec(const void *r) { return (const u8 *)r == ps1ram + FA_REC; }
static void fa_move_hook(u8 *rec, s32 a, s32 b, s32 c) { FT_CHECK(fa_isrec(rec) && b == 0 && c == 0); fa_see(FA_MOVE, a); }
static s32 fa_probe_hook(u8 *rec) { FT_CHECK(fa_isrec(rec)); fa_see(FA_PROBE, 0); return fa_probe; }
static s32 fa_ground_hook(u8 *rec) { FT_CHECK(fa_isrec(rec)); fa_see(FA_GROUND, 0); return fa_ground; }
static void fa_sound_hook(s16 id, void *pos) { FT_CHECK((u8 *)pos == ps1ram + FA_REC + 0x14); fa_see(FA_SOUND, id); }
static s32 fa_flag_hook(u32 n) { fa_see(FA_FLAG, (s32)n); return fa_flag; }

static void fa_site(u8 f09) { fa_want[0x9] = f09; fa_want[0xA] = 0; fa_want[0xB] = 0; }

static int fa_model_3A68(void) {
    u16 t;
    switch (fa_want[0xA]) {
    case 0:
        fa_want[0xA] = (fa_want[0x3] & 0x80) ? 2 : 1;
        fa_want[0xAC] = 0; p16(fa_want, 0x32C, 0x1E); p16(fa_want, 0x330, 0);
        fa_want[0x3] &= 0x7F;
        /* fallthrough */
    case 1:
        t = (u16)(g16(fa_want, 0x32C) - 1); p16(fa_want, 0x32C, t);
        if ((s16)t < 0) p16(fa_want, 0x328, (u16)(g16(fa_want, 0x328) | 1));
        return 0;
    case 2:
        p16(fa_want, 0x328, (u16)(g16(fa_want, 0x328) | 0x20));
        if (fa_want[0x3] & 0x20) {
            fa_plan(FA_FLAG, g16(fa_want, 0x362));
            if (fa_flag == 0) return 0;
        } else if (g32(fa_want, 0x80) > 0x31FFFFu) {
            if ((g32(fa_want, 0x33C) & ((1u << 24) - 1)) == 0) return 0;
        }
        fa_site(3);
        return 1;
    default:
        return 0;
    }
}

static int fa_model_3CC4(void) {
    s16 y, y2;
    switch (fa_want[0xA]) {
    case 0:
        fa_want[0xA] = 1; fa_want[0xAC] = 1; p16(fa_want, 0x330, 0);
        /* fallthrough */
    case 1:
        if ((s8)fa_want[0xA6] == 1) fa_plan(FA_SOUND, 0xB0);
        p16(fa_want, 0x56, (u16)((g16(fa_want, 0x56) + g16(fa_want, 0x66)) & 0xFFF));
        fa_plan(FA_MOVE, 0x34);
        fa_plan(FA_PROBE, 0);
        p32(fa_want, 0x370, (u32)fa_probe);
        fa_plan(FA_GROUND, 0);
        p16(fa_want, 0x16, (u16)fa_ground);
        p32(fa_want, 0x20, (u32)fa_ground << 16);
        y = (s16)g16(fa_want, 0x16); y2 = (s16)g16(fa_want, 0x2E);
        if (y - y2 >= 0 ? y - y2 >= 0x21 : y2 - y >= 0x21) {
            memmove(fa_want + 0x14, fa_want + 0x2C, 8);  /* pos = pos2 */
            memmove(fa_want + 0x1C, fa_want + 0x34, 16); /* fix = fix2 */
        } else if (!(fa_probe & 0xF00)) {
            if (g16(fa_want, 0x328) & 0x10) p16(fa_want, 0x328, (u16)(g16(fa_want, 0x328) | 1));
            return 0;
        }
        fa_site(1);
        fa_want[0xE] = (g16(fa_want, 0x328) & 0x10) ? 4 : 2;
        return 1;
    default:
        return 0;
    }
}

static unsigned fa_seed;
static void fa_seed_rec(u8 *rec) {
    unsigned i;
    fa_seed++;
    for (i = 0; i < FA_WIN; i++) rec[i] = (u8)(i * 37 + fa_seed * 11 + 1) | 1; /* every byte non-zero */
}
static void fa_check(void (*fn)(StgRec *), int (*model)(void), unsigned *sites) {
    u8 *rec = ps1ram + FA_REC, alt[FA_WIN];
    u8 pre_a = rec[0xA]; /* PS1-layout: state */
    u8 pre_b = rec[0xB]; /* PS1-layout: f0B */
    int site;
    memcpy(fa_want, rec, FA_WIN);
    fa_planned = fa_seen = 0;
    site = model();
    fn((StgRec *)rec);
    FT_CHECK(fa_seen == fa_planned);
    FT_CHECK(memcmp(rec, fa_want, FA_WIN) == 0);
    if (site) {
        ++*sites;
        memcpy(alt, fa_want, FA_WIN); alt[0xA] = pre_a ? pre_a : 1; /* the state byte kept */
        FT_CHECK(memcmp(rec, alt, FA_WIN) != 0);
        memcpy(alt, fa_want, FA_WIN); alt[0xB] = pre_b; /* f0B kept (seeded non-zero) */
        FT_CHECK(memcmp(rec, alt, FA_WIN) != 0);
        memcpy(alt, fa_want, FA_WIN); alt[0x8] = 0; alt[0x9] = 0; /* a word store over +0x8..+0xB */
        FT_CHECK(memcmp(rec, alt, FA_WIN) != 0);
    }
}

void functest_st09_Stg_actor_wait_or_wake(void) {
    static const u8 f03s[] = {0, 0x80, 0x20, 0xA0, 0xFF, 0x7F, 0x5F};
    static const u32 f80s[] = {0, 0x31FFFF, 0x320000, 0xFFFFFFFF};
    static const u32 f33Cs[] = {0, 0x1000000, (1u << 31) | 0x1234, 1};
    static const u16 timers[] = {0, 1, 0x8000, 0x7FFF};
    u8 saved[FA_WIN];
    FtFlagQuery *o1 = ft_hook_Sce_flag_test;
    unsigned s, a, b, c, t, k, sites = 0;

    memcpy(saved, ps1ram + FA_REC, FA_WIN);
    ft_hook_Sce_flag_test = fa_flag_hook;
    for (s = 0; s < 4; s++)
    for (a = 0; a < sizeof f03s; a++)
    for (b = 0; b < sizeof f80s / sizeof f80s[0]; b++)
    for (c = 0; c < sizeof f33Cs / sizeof f33Cs[0]; c++)
    for (t = 0; t < sizeof timers / sizeof timers[0]; t++)
    for (k = 0; k < 2; k++) {
        u8 *rec = ps1ram + FA_REC;
        fa_seed_rec(rec);
        rec[0xA] = (u8)s; rec[0x3] = f03s[a]; /* PS1-layout: state, f03 */
        p32(rec, 0x80, f80s[b]); p32(rec, 0x33C, f33Cs[c]); p16(rec, 0x32C, timers[t]);
        fa_flag = (s32)(k * (fa_seed | 1));
        fa_check(st09__Stg_actor_wait_or_wake, fa_model_3A68, &sites);
    }
    FT_CHECK(sites > 0);
    ft_hook_Sce_flag_test = o1;
    memcpy(ps1ram + FA_REC, saved, FA_WIN);
}

void functest_st09_Stg_actor_wander_walk(void) {
    static const u8 fA6s[] = {1, 0, 0xFF, 0x81};
    static const s32 probes[] = {0, 0x100, 0xF00, 0x1000, -1, 0xFF};
    static const s32 deltas[] = {0, 0x20, 0x21, -0x20, -0x21, 0x10000, 0x10021, -0x7FFF};
    static const u16 flagset[] = {0, 0x10, 0x11, 0xFFFF, 0xFFEF};
    static const s16 y2s[] = {0, 0x100, -0x100};
    u8 saved[FA_WIN];
    FtMove *o1 = ft_hook_Actor_move_by_heading; FtProbeRec *o2 = ft_hook_Contact_move_actor, *o3 = ft_hook_Record_height_probe;
    FtSound *o4 = ft_hook_Sound_queue_command_at;
    unsigned s, a, p, d, f, y, sites = 0;

    memcpy(saved, ps1ram + FA_REC, FA_WIN);
    ft_hook_Actor_move_by_heading = fa_move_hook; ft_hook_Contact_move_actor = fa_probe_hook; ft_hook_Record_height_probe = fa_ground_hook;
    ft_hook_Sound_queue_command_at = fa_sound_hook;
    for (s = 0; s < 3; s++)
    for (a = 0; a < sizeof fA6s; a++)
    for (p = 0; p < sizeof probes / sizeof probes[0]; p++)
    for (d = 0; d < sizeof deltas / sizeof deltas[0]; d++)
    for (f = 0; f < sizeof flagset / sizeof flagset[0]; f++)
    for (y = 0; y < sizeof y2s / sizeof y2s[0]; y++) {
        u8 *rec = ps1ram + FA_REC;
        fa_seed_rec(rec);
        rec[0xA] = (u8)s; rec[0xA6] = fA6s[a]; /* PS1-layout: state, fA6 */
        p16(rec, 0x328, flagset[f]); p16(rec, 0x2E, (u16)y2s[y]);
        fa_probe = probes[p]; fa_ground = y2s[y] + deltas[d];
        fa_check(st09__Stg_actor_wander_walk, fa_model_3CC4, &sites);
    }
    FT_CHECK(sites > 0);
    ft_hook_Actor_move_by_heading = o1; ft_hook_Contact_move_actor = o2; ft_hook_Record_height_probe = o3; ft_hook_Sound_queue_command_at = o4;
    memcpy(ps1ram + FA_REC, saved, FA_WIN);
}
