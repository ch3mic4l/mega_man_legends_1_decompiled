/* DATA-OK: test fixtures, not game data. The hex literals are record offsets and values derived by hand from the asm. */
/* The asm model of st13 Stg_chase_player_timed and of its 60 B tail (the split symbol func_8010D9F8) with recording doubles for its two callees, shared by
 * st13_Stg_chase_player_timed.c and st13_Stg_actor_update_fade.c (which calls D928 when the byte at +0xA6 is 0). The doubles are wraps.h hooks: Bearing_step_yaw (the turn) and
 * Actor_move_by_heading (the move); both are NULL outside a test. Only static definitions: include it once per translation unit. */
#ifndef ST13_D928_MODEL_H
#define ST13_D928_MODEL_H

#include "functest.h"

#include "common.h"
#include "memmap.h"
#include "ps1ptr.h"
#include "runtime.h"
#include "wraps.h"

#include <stdio.h>
#include <string.h>

#define D9_REC 0x001F0000u /* the record */
#define D9_SZ_R 0x400u
#define D9_MAXCALL 4
#define D9_TURN_B 0x000B51C4u /* Player_work_pos as an offset into ps1ram */
#define D9_NFLAW 20

typedef struct {
    long long v[5]; /* kind (1 turn, 2 move), then the four arguments */
    u8 rec[D9_SZ_R];
} D9Call;
typedef struct {
    int n;
    D9Call c[D9_MAXCALL];
} D9Log;

static D9Log *d9_hook_log; /* where the recording doubles log: the C's log while the production code runs */

static u32 d9_rd16(const u8 *p) { u16 h; memcpy(&h, p, 2); return h; }
static void d9_wr16(u8 *p, u32 v) { u16 h = (u16)v; memcpy(p, &h, 2); }
static u32 d9_rd32(const u8 *p) { u32 w; memcpy(&w, p, 4); return w; }

static u32 d9_hoff(const void *p) {
    const u8 *b = (const u8 *)p;

    return (b >= ps1ram && b < ps1ram + PS1_RAM_SIZE) ? (u32)(b - ps1ram) : 0xFFFFFFFFu;
}

static void d9_log(D9Log *l, const u8 *ram, long long kind, long long a, long long b, long long c, long long d) {
    if (l->n < D9_MAXCALL) {
        D9Call *r = &l->c[l->n];

        memset(r, 0, sizeof *r);
        r->v[0] = kind;
        r->v[1] = a;
        r->v[2] = b;
        r->v[3] = c;
        r->v[4] = d;
        memcpy(r->rec, ram + D9_REC, D9_SZ_R);
    }
    l->n++;
}

/* the turn's result: a fixed function of its two scalar arguments, spread over -0x0C00..+0x0BFF so the 0xFFF mask matters */
static s32 d9_turn_ret(s32 base, s32 lim) {
    return (s32)((((u32)base * 40503u) ^ ((u32)lim * 2531u)) % 0x1800u) - 0x0C00;
}

static s32 d9_h_turn(SVECTOR *a, SVECTOR *b, s16 base, s32 lim) {
    d9_log(d9_hook_log, ps1ram, 1, d9_hoff(a), d9_hoff(b), base, lim);
    return d9_turn_ret(base, lim);
}

static void d9_h_move(u8 *rec, s32 a, s32 b, s32 c) {
    d9_log(d9_hook_log, ps1ram, 2, d9_hoff(rec), a, b, c);
}

static void d9_hooks_on(D9Log *l) {
    d9_hook_log = l;
    ft_hook_Bearing_step_yaw = d9_h_turn;
    ft_hook_Actor_move_by_heading = d9_h_move;
}

static void d9_hooks_off(void) {
    ft_hook_Bearing_step_yaw = NULL;
    ft_hook_Actor_move_by_heading = NULL;
    d9_hook_log = NULL;
}

/* the asm on the image `im`; flaw 0 is the asm, 1.. the model-only controls.
 * D928: when byte +3 is 2 and (word +8) & 0xFFFF00 is 0x60000: byte +0xCB < 0xB4 (unsigned): the turn and move below, then +0xCB += 1; else +0xCB = 0, +9 = 1, +0xA = 0, +0xCA &= 0x7F.
 * Any other record takes the tail (D9F8): the turn and move only. The turn: Bearing_step_yaw(rec + 0x14, Player_work_pos, (s16) +0x56, (s16) +0x382); +0x56 = (+0x56 + result) & 0xFFF;
 * the move: Actor_move_by_heading(rec, (s16) +0x44, 0, 0). */
static void d9_model(u8 *im, D9Log *l, unsigned flaw) {
    u8 *r = im + D9_REC;
    int fast;
    s32 base, lim;

    fast = flaw == 1 ? (r[3] != 2) : (r[3] == 2); /* PS1-layout */
    fast = fast && ((d9_rd32(r + 8) & (flaw == 2 ? 0xFFFFFFu : 0xFFFF00u)) == (flaw == 3 ? 0x70000u : 0x60000u)); /* PS1-layout */
    if (fast && (flaw == 5 ? ((s8)r[0xCB] >= (s8)0xB4) : flaw == 4 ? (r[0xCB] >= 0xB5) : (r[0xCB] >= 0xB4))) { /* PS1-layout */
        if (flaw != 8)
            r[0xCB] = 0; /* PS1-layout */
        r[9] = flaw == 9 ? 0 : 1; /* PS1-layout */
        if (flaw != 10)
            r[0xA] = 0; /* PS1-layout */
        r[0xCA] &= flaw == 11 ? 0xFE : 0x7F; /* PS1-layout */
        return;
    }
    base = (s16)d9_rd16(r + 0x56); /* PS1-layout */
    lim = (s16)d9_rd16(r + 0x382);  /* PS1-layout */
    d9_log(l, im, 1, flaw == 12 ? D9_REC + 0x10 : D9_REC + 0x14, D9_TURN_B, flaw == 13 ? (long long)(u16)base : base, flaw == 14 ? (long long)(u16)lim : lim);
    d9_wr16(r + 0x56, (d9_rd16(r + 0x56) + (u32)d9_turn_ret(flaw == 13 ? (u16)base : base, flaw == 14 ? (u16)lim : lim)) & (flaw == 15 ? 0x7FFu : flaw == 16 ? 0xFFFFu : 0xFFFu)); /* PS1-layout */
    if (flaw != 19 || fast)
        d9_log(l, im, 2, D9_REC, flaw == 17 ? (long long)(u16)d9_rd16(r + 0x44) : (s16)d9_rd16(r + 0x44), flaw == 18 ? 1 : 0, 0); /* PS1-layout */
    if (flaw == 20 || fast)
        r[0xCB] = (u8)(r[0xCB] + (flaw == 7 ? 2 : flaw == 6 ? 0 : 1)); /* PS1-layout */
}

#endif
