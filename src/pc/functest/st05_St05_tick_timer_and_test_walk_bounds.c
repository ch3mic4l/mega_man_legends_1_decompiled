/* DATA-OK: synthetic PS1-layout record, no game data.
 * st05 St05_tick_timer_and_test_walk_bounds (176 B asm, MATCHING; m7-stgapply70 r1): the phase object's timer and turn test. s = the sub-block (a1), rec = a0.
 * a1 = lhu s. a1 & 0x10: lh s +6; above 0: sh it - 1, return; else sh a1 & 0xFFEF to s. Then lhu s (reloaded) & 8: lh +0x56, lh +0x14,
 * lh +0x18; v = (+0x56 + 0x200) & 0xFFF; jal St05_is_outside_walk_bounds(x +0x14, z +0x18, v / 0x400); nonzero: lhu s (reloaded), & 0xFFF7, sh.
 * The callee is a same-file double (FUNCTEST_OVL_DOUBLES, ft_hook_st05_phase_obj): the hook checks its arguments and the window at the
 * call, rewrites the flags (so the reload after the call shows) and answers 0, 1 or another nonzero value. The test calls the real
 * function (`__real_st05__St05_tick_timer_and_test_walk_bounds`): its own double, for St05_step_object_phase_and_animation's test, would report to the hook instead. */
#include "functest.h"
#include "wraps.h"
#include "runtime.h"
#include <stdint.h>
#include <string.h>

void __real_st05__St05_tick_timer_and_test_walk_bounds(u8 *rec, u16 *sub);
#define REC 0x140000u
#define SUB 0x200u          /* the sub-block's offset in the window */
#define WIN 0x300
static u8 *active, expected[WIN], at_call[WIN];
static unsigned calls, want_calls, answer_i, flip;
static long long want_x, want_z, want_d;
static const s32 answers[] = {0, 1, 0x100, -1};
static unsigned g16(const u8 *p) { u16 v; memcpy(&v, p, 2); return v; }
static void p16(u8 *p, unsigned v) { u16 h = (u16)v; memcpy(p, &h, 2); }
static long long hook(int kind, long long x, long long z, long long d) {
    FT_CHECK(kind == FTG_ST05_953C);
    FT_CHECK(calls == 0 && want_calls == 1);
    calls++;
    FT_CHECK(x == want_x && z == want_z && d == want_d);
    FT_CHECK(memcmp(active, at_call, WIN) == 0);
    p16(active + SUB, g16(active + SUB) ^ flip);
    return answers[answer_i];
}
/* the asm, in its order (PS1-layout offsets as above) */
static void model(u8 *e) {
    u8 *sb = e + SUB;
    unsigned a1 = g16(sb), v;
    s16 c;
    want_calls = 0;
    if (a1 & 0x10) {
        /* PS1-layout: the sub-block's counter at +6 */
        c = (s16)g16(sb + 6);
        if (c > 0) { p16(sb + 6, (unsigned)(c - 1)); return; }
        p16(sb, a1 & 0xFFEF);
    }
    if (!(g16(sb) & 8)) return;
    v = (unsigned)((s16)g16(e + 0x56) + 0x200) & 0xFFF; /* PS1-layout */
    want_x = (s16)g16(e + 0x14); /* PS1-layout */
    want_z = (s16)g16(e + 0x18); /* PS1-layout */
    want_d = v / 0x400;
    want_calls = 1;
    memcpy(at_call, e, WIN);
    p16(sb, g16(sb) ^ flip);
    if (answers[answer_i]) p16(sb, g16(sb) & 0xFFF7);
}
void functest_st05_St05_tick_timer_and_test_walk_bounds(void) {
    static const u16 flags[] = {0x0000, 0x0008, 0x0010, 0x0018, 0xFFFF, 0xFFE7, 0x8018, 0x0118};
    static const u16 counters[] = {0xFFFF, 0, 1, 2, 0x7FFF, 0x8000};
    static const u16 angles[] = {0, 0x1FF, 0x200, 0x5FF, 0x600, 0xA00, 0xDFF, 0xE00, 0xFFFF, 0xFE00, 0x8000, 0x7FFF};
    static const u16 flips[] = {0, 0x0008, 0x0101, 0xFFFF};
    u8 saved[WIN];
    FtGenHook *oldhook = ft_hook_st05_phase_obj;
    unsigned fi, ci, ai, xi, n;
    active = ps1ram + REC;
    memcpy(saved, active, WIN);
    ft_hook_st05_phase_obj = hook;
    for (fi = 0; fi < 8; fi++) for (ci = 0; ci < 6; ci++) for (ai = 0; ai < 12; ai++) for (xi = 0; xi < 16; xi++) {
        answer_i = xi % 4;
        flip = flips[xi / 4];
        for (n = 0; n < WIN; n++) expected[n] = (u8)(n * 37 + fi * 5 + ci * 11 + ai * 3 + xi * 17);
        p16(expected + SUB, flags[fi]);
        p16(expected + SUB + 6, counters[ci]); /* PS1-layout */
        p16(expected + 0x56, angles[ai]); /* PS1-layout */
        p16(expected + 0x14, 0x8000u ^ (ai * 0x1111u + xi)); /* PS1-layout: x */
        p16(expected + 0x18, 0x7F00u + ci * 0x40u - xi); /* PS1-layout: z */
        memcpy(active, expected, WIN);
        calls = 0;
        model(expected);
        __real_st05__St05_tick_timer_and_test_walk_bounds(active, (u16 *)(active + SUB));
        FT_CHECK(calls == want_calls && memcmp(active, expected, WIN) == 0);
    }
    ft_hook_st05_phase_obj = oldhook;
    memcpy(active, saved, WIN);
}
