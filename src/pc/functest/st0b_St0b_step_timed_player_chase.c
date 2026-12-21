/* DATA-OK: synthetic records, positions, counters and offsets read by hand from the asm. */
/* Test of st0b `St0b_step_timed_player_chase` (src/ovl/st0b/scene_and_near_actors.c, MATCHING; PC symbol st0b__St0b_step_timed_player_chase), written for
 * m7-mainname15fix r1: it drives every path of the state switch (the local `st`, retyped u8 -> u32 in a920b4c977).
 *   - state 0: state = 1, fAC = 3, f44 = 0x80, f4C = 0x20, the word +0x3E4 = 0, mask 0x200 of the halfword +0x380 set, then state 1;
 *   - state 1: the horizontal squared distance to the player (dx * dx + dz * dz) at most 0x7FFFFF: f44 -= 0x20 when f44 is not 0;
 *     else f44 += 0x10 when f44 < 0x100 (signed); f56 = (f56 + Bearing_step_yaw(pos, player pos, f56, 0x40)) & 0xFFF;
 *     Actor_move_by_heading(rec, f44, 0, 0); the word +0x3E4 at least 0x5AB (unsigned): the halfword +0x380 = (it | 1) & 0xFBFF;
 *   - any other state: nothing in the switch;
 *   - every state: the word +0x3E4 += 1.
 * The two callees are recording doubles (wraps.h); the expectation is that list written out per case, never the C. */
#include "functest.h"
#include "runtime.h"
#include "wraps.h"
#include "ovl/stgrec.h"
#include "plwork.h"
#include <string.h>

void st0b__St0b_step_timed_player_chase(StgRec *rec);
extern u8 Player_work[];

#define REC 0x001F0000u
#define REC_LEN 0x400u

static unsigned g_turns, g_moves;
static SVECTOR *g_turn_a, *g_turn_b;
static s16 g_turn_base;
static s32 g_turn_lim;
static u8 *g_move_rec;
static s32 g_move_a, g_move_b, g_move_c;
#define TURN 0x7F0

static s32 fake_turn(SVECTOR *a, SVECTOR *b, s16 base, s32 lim) { g_turns++; g_turn_a = a; g_turn_b = b; g_turn_base = base; g_turn_lim = lim; return TURN; }
static void fake_move(u8 *rec, s32 a, s32 b, s32 c) { g_moves++; g_move_rec = rec; g_move_a = a; g_move_b = b; g_move_c = c; }

static u16 h16(const u8 *p) { u16 v; memcpy(&v, p, 2); return v; }
static u32 w32(const u8 *p) { u32 v; memcpy(&v, p, 4); return v; }
static void sw32(u8 *p, u32 v) { memcpy(p, &v, 4); }
static void sh16(u8 *p, u16 v) { memcpy(p, &v, 2); }

void functest_st0b_St0b_step_timed_player_chase(void) {
    static const u8 states[] = {0, 1, 2, 3, 0x80, 0xFF};
    static const s16 f44s[] = {0, 0x20, 0xF0, 0xFF, 0x100, 0x7FF0, -0x10};
    static const u32 counters[] = {0, 0x5AA, 0x5AB, 0x5AC, 0x7FFFFFFFu, 0xFFFFFFFFu};
    static const s16 dxs[] = {0, 0x5A0, 0xB60, -0xB60}; /* dx * dx + 0x100: 0x100 and 0x1FA500 near, 0x816500 far */
    u8 rec_saved[REC_LEN], pl_saved[sizeof(PL_WORK)];
    unsigned si, fi, ci, di;
    memcpy(rec_saved, ps1ram + REC, REC_LEN);
    memcpy(pl_saved, Player_work, sizeof(pl_saved));
    ft_hook_Bearing_step_yaw = fake_turn;
    ft_hook_Actor_move_by_heading = fake_move;
    for (si = 0; si < sizeof(states); si++) for (fi = 0; fi < 7; fi++) for (ci = 0; ci < 6; ci++) for (di = 0; di < 4; di++) {
        StgRec *rec = (StgRec *)(ps1ram + REC);
        PL_WORK *pl = (PL_WORK *)Player_work;
        u8 *r = ps1ram + REC;
        u8 exp[REC_LEN];
        u8 st = states[si];
        s16 f44 = f44s[fi];
        u32 ctr = counters[ci];
        s32 dx = dxs[di], dz = 0x10;
        int run1, near;
        unsigned n;
        for (n = 0; n < REC_LEN; n++) r[n] = (u8)(n * 13 + si + fi);
        memset(Player_work, 0, sizeof(pl_saved));
        rec->state = st;
        rec->vel_x = f44;
        rec->f56 = (s16)(0x0F00 + ci);
        rec->pos.x = 0x100; rec->pos.y = 0x55; rec->pos.z = -0x100;
        pl->pos.x = (s16)(0x100 + dx); pl->pos.y = -0x700; pl->pos.z = (s16)(-0x100 + dz);
        sw32(r + 0x3E4, ctr); /* PS1-layout: the counter word */
        sh16(r + 0x380, 0x0C00); /* PS1-layout: the flag halfword (mask 0x400 set, 0x200 clear) */
        memcpy(exp, r, REC_LEN);
        /* the expectation, by hand */
        run1 = 0;
        if (st == 0) {
            exp[0x0A] = 1; exp[0xAC] = 3;
            sh16(exp + 0x44, 0x80); sh16(exp + 0x4C, 0x20);
            sw32(exp + 0x3E4, 0); sh16(exp + 0x380, (u16)(h16(exp + 0x380) | 0x200));
            run1 = 1;
        } else if (st == 1) {
            run1 = 1;
        }
        near = dx * dx + dz * dz <= 0x7FFFFF;
        if (run1) {
            s16 e44 = (s16)h16(exp + 0x44);
            if (near) { if (e44 != 0) e44 = (s16)(e44 - 0x20); }
            else if (e44 < 0x100) e44 = (s16)(e44 + 0x10);
            sh16(exp + 0x44, (u16)e44);
            sh16(exp + 0x56, (u16)((rec->f56 + TURN) & 0xFFF));
            if (w32(exp + 0x3E4) >= 0x5AB) sh16(exp + 0x380, (u16)((h16(exp + 0x380) | 1) & 0xFBFF));
        }
        sw32(exp + 0x3E4, w32(exp + 0x3E4) + 1);
        g_turns = g_moves = 0;
        st0b__St0b_step_timed_player_chase(rec);
        FT_CHECK(memcmp(r, exp, REC_LEN) == 0);
        FT_CHECK(g_turns == (run1 ? 1u : 0u) && g_moves == (run1 ? 1u : 0u));
        if (run1) {
            FT_CHECK(g_turn_a == (SVECTOR *)&rec->pos && g_turn_b == (SVECTOR *)&pl->pos && g_turn_lim == 0x40);
            FT_CHECK(g_turn_base == (s16)(0x0F00 + ci));
            FT_CHECK(g_move_rec == r && g_move_a == (s16)h16(exp + 0x44) && g_move_b == 0 && g_move_c == 0);
        }
    }
    ft_hook_Bearing_step_yaw = NULL;
    ft_hook_Actor_move_by_heading = NULL;
    memcpy(ps1ram + REC, rec_saved, REC_LEN);
    memcpy(Player_work, pl_saved, sizeof(pl_saved));
}
