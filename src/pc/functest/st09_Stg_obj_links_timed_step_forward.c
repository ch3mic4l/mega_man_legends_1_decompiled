/* DATA-OK: synthetic actor images and callee results. m7-d16sweep5 r1: st09 Stg_obj_links_timed_step_forward and Stg_timed_step_back, two
 * timed state machines with the same D16 site (the halfword +0xA = 0 over state and f0B, now STG_SET_BYTE_PAIR).
 * ASM (both): a countdown (u16 at +0x32C, tested as s16) per state; while moving, Actor_move_by_heading(rec, dx, 0, 0),
 * Contact_move_actor(rec), pos.y = Record_height_probe(rec), f20 = pos.y << 16, and when |pos.y - pos2.y| > 0x20: f09 = 0xA, the
 * site, pos.y = pos2.y, f20 = fix2.y. Stg_obj_links_timed_step_forward: state 0 (fAC 0x1C, timer 7, +0x330 = 0) -> 1 -> 2 (timer 6) -> 3
 * (timer 0xA; moving with dx 0xF0 while it counts) -> 4 (timer 7): flags +0x328 |= 0x21 when it runs out.
 * Stg_timed_step_back: state 0 (fAC 0x1D, timer 0xD, +0x330 = 0) -> 1 (moving with dx -0x50 while it counts) -> 2
 * (timer 3) -> 3 (timer 8) -> 4 (timer 4, then return); state 4: flags |= 0x21 when it runs out, then moving with -0x80.
 * The test plans every call with the whole record image (+0..+0x33F) at that call and the final image, over states
 * 0..5, timers and ground heights around the 0x20 limit. Negative controls where the site ran: models with the state
 * byte or f0B not cleared, or with +0x8/+0x9 also cleared (a word store), must each differ (each counted). The record
 * window is saved and put back. */
#include "functest.h"
#include "wraps.h"
#include "common.h"
#include "ovl/stgrec.h"
#include "runtime.h"
#include <stdint.h>
#include <string.h>

void st09__Stg_obj_links_timed_step_forward(StgRec *);
void st09__Stg_timed_step_back(StgRec *);

#define TS_REC 0x140000u
#define TS_WIN 0x340u
#define TS_MOVE 1
#define TS_PROBE 2
#define TS_GROUND 3

static u8 ts_want[TS_WIN];
static struct { int kind; s32 a; u8 img[TS_WIN]; } ts_ev[8];
static unsigned ts_planned, ts_seen;
static s16 ts_ground;

static u16 g16(const u8 *p, unsigned o) { u16 v; memcpy(&v, p + o, 2); return v; }
static void p16(u8 *p, unsigned o, u16 v) { memcpy(p + o, &v, 2); }
static void p32(u8 *p, unsigned o, u32 v) { memcpy(p + o, &v, 4); }
static u32 g32(const u8 *p, unsigned o) { u32 v; memcpy(&v, p + o, 4); return v; }

static void ts_plan(int kind, s32 a) {
    unsigned n = ts_planned++;
    FT_CHECK(n < 8);
    if (n >= 8) return;
    ts_ev[n].kind = kind; ts_ev[n].a = a;
    memcpy(ts_ev[n].img, ts_want, TS_WIN);
}
static void ts_see(int kind, s32 a) {
    unsigned n = ts_seen++;
    FT_CHECK(n < ts_planned);
    if (n >= ts_planned) return;
    FT_CHECK(kind == ts_ev[n].kind && a == ts_ev[n].a);
    FT_CHECK(memcmp(ps1ram + TS_REC, ts_ev[n].img, TS_WIN) == 0);
}
static int ts_isrec(const u8 *r) { return r == ps1ram + TS_REC; }
static void ts_move_hook(u8 *rec, s32 a, s32 b, s32 c) { FT_CHECK(ts_isrec(rec) && b == 0 && c == 0); ts_see(TS_MOVE, a); }
static s32 ts_probe_hook(u8 *rec) { FT_CHECK(ts_isrec(rec)); ts_see(TS_PROBE, 0); return 0x1234; }
static s32 ts_ground_hook(u8 *rec) { FT_CHECK(ts_isrec(rec)); ts_see(TS_GROUND, 0); return ts_ground; }

/* the timer step: returns whether it ran out */
static int ts_tick(void) {
    u16 t = (u16)(g16(ts_want, 0x32C) - 1);
    p16(ts_want, 0x32C, t);
    return (s16)t < 0;
}
/* the moving step; returns whether the site ran */
static int ts_walk(s32 dx) {
    s16 y, y2;
    s32 d;
    ts_plan(TS_MOVE, dx);
    ts_plan(TS_PROBE, 0);
    ts_plan(TS_GROUND, 0);
    y = ts_ground;
    p16(ts_want, 0x16, (u16)y);
    p32(ts_want, 0x20, (u32)(s32)y << 16);
    y2 = (s16)g16(ts_want, 0x2E);
    d = y - y2;
    if (d >= 0 ? d >= 0x21 : y2 - y >= 0x21) {
        ts_want[0x9] = 0xA;
        ts_want[0xA] = 0; ts_want[0xB] = 0; /* the site */
        p16(ts_want, 0x16, (u16)y2);
        p32(ts_want, 0x20, g32(ts_want, 0x38));
        return 1;
    }
    return 0;
}
static void ts_start(u8 fac, u16 timer) {
    ts_want[0xA] = 1; ts_want[0xAC] = fac; p16(ts_want, 0x32C, timer); p16(ts_want, 0x330, 0);
}

static int ts_model_24C0(void) {
    switch (ts_want[0xA]) {
    case 0: ts_start(0x1C, 7); /* fallthrough */
    case 1: if (!ts_tick()) return 0; ts_want[0xA] = 2; p16(ts_want, 0x32C, 6); /* fallthrough */
    case 2: if (!ts_tick()) return 0; ts_want[0xA] = 3; p16(ts_want, 0x32C, 0xA); /* fallthrough */
    case 3:
        if (!ts_tick()) return ts_walk(0xF0);
        ts_want[0xA] = 4; p16(ts_want, 0x32C, 7); /* fallthrough */
    case 4: if (ts_tick()) p16(ts_want, 0x328, (u16)(g16(ts_want, 0x328) | 0x21)); return 0;
    default: return 0;
    }
}
static int ts_model_back(void) {
    switch (ts_want[0xA]) {
    case 0: ts_start(0x1D, 0xD); /* fallthrough */
    case 1:
        if (!ts_tick()) return ts_walk(-0x50);
        ts_want[0xA] = 2; p16(ts_want, 0x32C, 3); /* fallthrough */
    case 2: if (!ts_tick()) return 0; ts_want[0xA] = 3; p16(ts_want, 0x32C, 8); /* fallthrough */
    case 3: if (!ts_tick()) return 0; ts_want[0xA] = 4; p16(ts_want, 0x32C, 4); return 0;
    case 4:
        if (ts_tick()) p16(ts_want, 0x328, (u16)(g16(ts_want, 0x328) | 0x21));
        return ts_walk(-0x80);
    default: return 0;
    }
}

static void ts_run(void (*fn)(StgRec *), int (*model)(void), unsigned salt) {
    static const u16 timers[] = {0, 1, 2, 0x8000, 0x7FFF, 0xFFFF};
    static const s16 deltas[] = {0, 0x20, 0x21, -0x20, -0x21, 0x7FFF, -0x8000, 5};
    static const s16 y2s[] = {0, 0x100, -0x100, 0x7FF0};
    u8 saved[TS_WIN], alt[TS_WIN];
    FtMove *o1 = ft_hook_Actor_move_by_heading; FtProbeRec *o2 = ft_hook_Contact_move_actor, *o3 = ft_hook_Record_height_probe;
    unsigned s, t, d, y, i, seed = salt, sites = 0, st_ctl = 0, b_ctl = 0, w_ctl = 0;

    memcpy(saved, ps1ram + TS_REC, TS_WIN);
    ft_hook_Actor_move_by_heading = ts_move_hook; ft_hook_Contact_move_actor = ts_probe_hook; ft_hook_Record_height_probe = ts_ground_hook;
    for (s = 0; s < 6; s++)
    for (t = 0; t < sizeof timers / sizeof timers[0]; t++)
    for (d = 0; d < sizeof deltas / sizeof deltas[0]; d++)
    for (y = 0; y < sizeof y2s / sizeof y2s[0]; y++) {
        u8 *rec = ps1ram + TS_REC;
        u8 pre_a, pre_b;
        int site;
        seed++;
        for (i = 0; i < TS_WIN; i++) rec[i] = (u8)(i * 37 + seed * 11 + 1) | 1; /* every byte non-zero */
        rec[0xA] = (u8)s; /* PS1-layout: the state byte */
        p16(rec, 0x32C, timers[t]);
        p16(rec, 0x2E, (u16)y2s[y]);
        ts_ground = (s16)(y2s[y] + deltas[d]);
        memcpy(ts_want, rec, TS_WIN);
        ts_planned = ts_seen = 0;
        site = model();
        pre_a = rec[0xA]; pre_b = rec[0xB]; /* PS1-layout: state, f0B */
        fn((StgRec *)rec);
        FT_CHECK(ts_seen == ts_planned);
        FT_CHECK(memcmp(rec, ts_want, TS_WIN) == 0);
        if (site) {
            sites++;
            memcpy(alt, ts_want, TS_WIN); alt[0xA] = pre_a ? pre_a : 1; /* the state byte kept (it was 1, 3 or 4 there) */
            FT_CHECK(memcmp(rec, alt, TS_WIN) != 0); st_ctl++;
            memcpy(alt, ts_want, TS_WIN); alt[0xB] = pre_b; /* f0B kept (seeded non-zero) */
            FT_CHECK(memcmp(rec, alt, TS_WIN) != 0); b_ctl++;
            memcpy(alt, ts_want, TS_WIN); alt[0x8] = 0; alt[0x9] = 0; /* a word store over +0x8..+0xB */
            FT_CHECK(memcmp(rec, alt, TS_WIN) != 0); w_ctl++;
        }
    }
    FT_CHECK(sites > 0 && st_ctl == sites && b_ctl == sites && w_ctl == sites);
    ft_hook_Actor_move_by_heading = o1; ft_hook_Contact_move_actor = o2; ft_hook_Record_height_probe = o3;
    memcpy(ps1ram + TS_REC, saved, TS_WIN);
}

void functest_st09_Stg_obj_links_timed_step_forward(void) { ts_run(st09__Stg_obj_links_timed_step_forward, ts_model_24C0, 0); }
void functest_st09_Stg_timed_step_back(void) { ts_run(st09__Stg_timed_step_back, ts_model_back, 1000); }
