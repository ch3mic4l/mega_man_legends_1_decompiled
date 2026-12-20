/* DATA-OK: synthetic fixtures. Family 446 (612 B, MATCHING, three copies: st09 Stg_ground_obj_mode6_set_walk_frames, st13 Stg_ground_obj_mode6_set_walk_frames,
 * st1a Stg_ground_obj_mode6_set_walk_frames; the st09 and st1a bodies changed in m7-stgunblock4 r1's formlint repair). The model is written
 * from the st09 asm with the record's asm offsets (PS1-layout), never from the C:
 *   lbu +0x03 != 0: v = Bearing_step_yaw(rec+0x14, rec+0x398, lh +0x56, 0x100); sh (lhu +0x56 + v) & 0xFFF at +0x56.
 *   lb +0xA7 >= 0: return. lbu +0x03 == 0: sh (lhu +0x34A & 0x1F) + 0x1E at +0x34C, then the tail.
 *   Else for rsin, then rcos, of lh +0x56 + 0x800: t = v * 6; t < 0: a second call, d = -((v * 6) >> 12); else a
 *   second call, d = (v * 3) >>> 11 (srl); (s16)d != 0: |lh +0x14 - lh +0x398| (rsin) or |lh +0x18 - lh +0x39C|
 *   (rcos) divided by (s16)d (div, quotient). The larger by (s16) compare (the rcos one when the rsin one is lower)
 *   is stored at +0x34C. Tail: sb 8 at +0xAC, lbu +0x09 + 1 stored. */
#include "functest.h"
#include "wraps.h"
#include "ovl/stgrec.h"
#include "runtime.h"
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

void st09__Stg_ground_obj_mode6_set_walk_frames(StgRec *);
void st13__Stg_ground_obj_mode6_set_walk_frames(StgRec *);
void st1a__Stg_ground_obj_mode6_set_walk_frames(StgRec *);
s32 rsin(s32 a);
s32 rcos(s32 a);

#define WF_REC 0x150000u
#define WF_LEN 0x3A0u
typedef struct {
    s32 a, b, base, lim;
    u8 rec[WF_LEN];
} WfCall;
static WfCall wf_want, wf_got, *wf_log;
static unsigned wf_n_want, wf_n_got, *wf_n;
static u8 *wf_ram;
static unsigned wf_case;

static void w16(u8 *p, u32 v) { u16 h = (u16)v; memcpy(p, &h, 2); }
static u32 r16(const u8 *p) { u16 h; memcpy(&h, p, 2); return h; }
static s32 s16at(const u8 *p) { return (s16)r16(p); }

/* Bearing_step_yaw: logged once with its arguments and the record; returns a turn step and rewrites +0x14 so the later
 * distance must reload it. */
static s32 wf_turn(SVECTOR *a, SVECTOR *b, s16 base, s32 lim) {
    u8 *r = wf_ram + WF_REC;
    (*wf_n)++;
    wf_log->a = (s32)((u8 *)a - wf_ram);
    wf_log->b = (s32)((u8 *)b - wf_ram);
    wf_log->base = base;
    wf_log->lim = lim;
    memcpy(wf_log->rec, r, WF_LEN);
    w16(r + 0x14 /* PS1-layout */, 0x0300u + wf_case * 37);
    return (s32)(wf_case * 0x111u) - 0x900;
}

static s32 divisor(s32 (*trig)(s32), s32 angle) {
    s32 v = trig(angle);
    if (v * 6 < 0) {
        v = trig(angle);
        return -((v * 6) >> 12);
    }
    v = trig(angle);
    return (s32)((u32)(v * 3) >> 11);
}

/* The asm, step by step (r = the record). */
static void model(u8 *r) {
    s32 s1 = 0, s2 = 0, d, dist;
    /* PS1-layout: the record's asm offsets +0x03 .. +0x39C (the header comment lists them) */
    if (r[0x03] /* PS1-layout */ != 0) {
        s32 v = wf_turn((SVECTOR *)(r + 0x14 /* PS1-layout */), (SVECTOR *)(r + 0x398 /* PS1-layout */), (s16)s16at(r + 0x56 /* PS1-layout */), 0x100);
        w16(r + 0x56 /* PS1-layout */, (r16(r + 0x56 /* PS1-layout */) + (u32)v) & 0xFFF);
    }
    if ((s8)r[0xA7] /* PS1-layout */ >= 0) return;
    if (r[0x03] /* PS1-layout */ == 0) {
        w16(r + 0x34C /* PS1-layout */, (r16(r + 0x34A /* PS1-layout */) & 0x1F) + 0x1E);
    } else {
        d = (s16)divisor(rsin, s16at(r + 0x56 /* PS1-layout */) + 0x800);
        if (d != 0) {
            dist = s16at(r + 0x14 /* PS1-layout */) - s16at(r + 0x398 /* PS1-layout */);
            if (dist < 0) dist = -dist;
            s1 = dist / d;
        }
        d = (s16)divisor(rcos, s16at(r + 0x56 /* PS1-layout */) + 0x800);
        if (d != 0) {
            dist = s16at(r + 0x18 /* PS1-layout */) - s16at(r + 0x39C /* PS1-layout */);
            if (dist < 0) dist = -dist;
            s2 = dist / d;
        }
        w16(r + 0x34C /* PS1-layout */, (u32)((s16)s1 < (s16)s2 ? s2 : s1));
    }
    r[0xAC] /* PS1-layout */ = 8;
    r[0x09] /* PS1-layout */ = r[0x09] /* PS1-layout */ + 1;
}

static void run(void (*fn)(StgRec *)) {
    u8 *keep = malloc(PS1_RAM_SIZE), *want = malloc(PS1_RAM_SIZE);
    static const u16 ang[] = {0x000, 0x400, 0x800, 0xC00, 0x123, 0x7FF, 0xFFF, 0x555, 0x200, 0xA00, 0x3FF};
    static const u16 pos[] = {0x0000, 0x7FFF, 0x8000, 0x0100, 0xFF00, 0x1234};
    FT_CHECK(keep && want);
    if (!keep || !want) { free(keep); free(want); return; }
    memcpy(keep, ps1ram, PS1_RAM_SIZE);
    for (wf_case = 0; wf_case < 264; wf_case++) {
        unsigned j;
        u8 *r = ps1ram + WF_REC;
        for (j = 0; j < WF_LEN; j++) r[j] = (u8)(j * 73 + wf_case * 29 + 19);
        /* PS1-layout: the asm offsets of the record */
        r[0x03] /* PS1-layout */ = (u8)(wf_case % 4 == 0 ? 0 : wf_case);
        r[0xA7] /* PS1-layout */ = (u8)(wf_case % 5 == 0 ? 0x7F : 0x80 | wf_case);
        r[0x09] /* PS1-layout */ = (u8)(wf_case % 7 == 0 ? 0xFF : wf_case);
        w16(r + 0x56 /* PS1-layout */, ang[wf_case % 11]);
        w16(r + 0x18 /* PS1-layout */, pos[wf_case % 6]);
        w16(r + 0x398 /* PS1-layout */, pos[(wf_case / 6) % 6]);
        w16(r + 0x39C /* PS1-layout */, pos[(wf_case / 2) % 6]);
        memcpy(want, ps1ram, PS1_RAM_SIZE);
        memset(&wf_want, 0, sizeof wf_want);
        memset(&wf_got, 0, sizeof wf_got);
        wf_n_want = wf_n_got = 0;
        wf_ram = want; wf_log = &wf_want; wf_n = &wf_n_want;
        model(want + WF_REC);
        wf_ram = ps1ram; wf_log = &wf_got; wf_n = &wf_n_got;
        fn((StgRec *)(ps1ram + WF_REC));
        FT_CHECK(memcmp(ps1ram, want, PS1_RAM_SIZE) == 0);
        FT_CHECK(wf_n_got == wf_n_want);
        FT_CHECK(memcmp(&wf_got, &wf_want, sizeof wf_got) == 0);
    }
    memcpy(ps1ram, keep, PS1_RAM_SIZE);
    free(keep);
    free(want);
}

void functest_st09_Stg_ground_obj_mode6_set_walk_frames(void) {
    FtTurn *old_turn = ft_hook_Bearing_step_yaw;
    ft_hook_Bearing_step_yaw = wf_turn;
    run(st09__Stg_ground_obj_mode6_set_walk_frames);
    run(st13__Stg_ground_obj_mode6_set_walk_frames);
    run(st1a__Stg_ground_obj_mode6_set_walk_frames);
    ft_hook_Bearing_step_yaw = old_turn;
}
