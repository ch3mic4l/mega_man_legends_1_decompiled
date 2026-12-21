/* DATA-OK: synthetic record images and scripted callee returns, derived by hand from the asm; no game data. */
/* Equivalence test of st06's St06_init_grounded_actor_facing_F38 (contribution_talkers.c) and its near-twin St06_init_dialog_npc_on_floor (path_movers_and_talkers.c), both FUNCTIONAL: the record
 * set-up. Modelled from the asm, in its order: sh K at +0x56 (-0xC8 / 0x12C), sh 0 at +0x54/+0x58, sh 0x80 at +0x64, sh 0 at +0x48/+0x46/+0x44,
 * lbu/ori 2/sb +0; jal Table_lookup_entry_stage(rec, 0); sw 0x02000200 at +0x158, sw 0x200 at +0x15C, sh 0x4210 at +0x15E, sw 0 at +0x78 (delay slot);
 * jal Record_height_probe(rec); sh v0 at +0x16, sw v0 << 16 at +0x20, sh 0 at +0x6E/+0xB0/+0xB2, sw &D_x at +0x10 (delay slot);
 * jal Actor_anim_select_yaw_pose(rec, 0, 0); sb 0 at +0x09 after the call. The callees are recording doubles: order, arguments and the record as each call
 * sees it are checked, then the whole 0x400-byte image (f09 is written only after the last call). */
#include "ftcov.h"
#include "common.h"
#include "ovl/stgrec.h"

void st06__St06_init_grounded_actor_facing_F38(StgRec *);
void st06__St06_init_dialog_npc_on_floor(StgRec *);
#define REC 0x1a0000u

static long long ret8e6c;
static long long effect(unsigned n, int kind, long long a, long long b, long long c) {
    (void)n; (void)a; (void)b; (void)c;
    return kind == FTG_8E6C ? ret8e6c : 0;
}

static void run_case(void (*fn)(StgRec *), u32 f56, u32 data) {
    static const u32 rets[] = {0, 1, 0x7fff, 0x8000, 0xffff, 0xfffffff0u, 0x12345678u};
    static const u8 f00s[] = {0, 2, 0xfd, 0xff, 0x41};
    u8 saved[FTC_SNAP], init[FTC_SNAP], at1[FTC_SNAP], at2[FTC_SNAP], at3[FTC_SNAP], ex[FTC_SNAP];
    u8 *r = ps1ram + REC;
    unsigned ri, fi;
    memcpy(saved, r, sizeof saved);
    for (ri = 0; ri < 7; ri++) for (fi = 0; fi < 5; fi++) {
        u32 v = rets[ri];
        ftc_fill(init, sizeof init, ri * 5 + fi + 80);
        init[0] = f00s[fi]; /* PS1-layout */
        init[9] = (u8)(0x31 + ri);
        memcpy(at1, init, sizeof at1);
        ftc_put16(at1, 0x56, f56);
        ftc_put16(at1, 0x54, 0);
        ftc_put16(at1, 0x58, 0);
        ftc_put16(at1, 0x64, 0x80);
        ftc_put16(at1, 0x48, 0);
        ftc_put16(at1, 0x46, 0);
        ftc_put16(at1, 0x44, 0);
        at1[0] |= 2;
        memcpy(at2, at1, sizeof at2);
        ftc_put32(at2, 0x158, 0x02000200u);
        ftc_put32(at2, 0x15C, 0x200u);
        ftc_put16(at2, 0x15E, 0x4210u);
        ftc_put32(at2, 0x78, 0);
        memcpy(at3, at2, sizeof at3);
        ftc_put16(at3, 0x16, v);
        ftc_put32(at3, 0x20, v << 16);
        ftc_put16(at3, 0x6E, 0);
        ftc_put16(at3, 0xB0, 0);
        ftc_put16(at3, 0xB2, 0);
        ftc_put32(at3, 0x10, data);
        memcpy(ex, at3, sizeof ex);
        ex[0x09] = 0;
        memcpy(r, init, sizeof init);
        ftc_begin(REC);
        ftc_effect = effect;
        ret8e6c = (long long)(s32)v;
        fn((StgRec *)r);
        ftc_end();
        FT_CHECK(ftc_n == 3);
        FT_CHECK(ftc_is(0, FTG_F9C4, ftc_p(REC), 0, 0));
        FT_CHECK(ftc_is(1, FTG_8E6C, ftc_p(REC), 0, 0));
        FT_CHECK(ftc_is(2, FTG_22A8, ftc_p(REC), 0, 0));
        FT_CHECK(memcmp(ftc_log[0].snap, at1, sizeof at1) == 0);
        FT_CHECK(memcmp(ftc_log[1].snap, at2, sizeof at2) == 0);
        FT_CHECK(memcmp(ftc_log[2].snap, at3, sizeof at3) == 0);
        FT_CHECK(memcmp(r, ex, sizeof ex) == 0);
    }
    memcpy(r, saved, sizeof saved);
}

void functest_st06_St06_init_grounded_actor_facing_F38(void) {
    run_case(st06__St06_init_grounded_actor_facing_F38, 0xff38u, PS1_A(ps1ram + 0x12518Cu)); /* f56 = -0xC8, &St06_grounded_actor_F38_reach_box (overlay data lives in ps1ram) */
    run_case(st06__St06_init_dialog_npc_on_floor, 0x12Cu, PS1_A(ps1ram + 0x1253C4u));  /* f56 = 0x12C, &St06_dialog_npc_on_floor_reach_box */
}
