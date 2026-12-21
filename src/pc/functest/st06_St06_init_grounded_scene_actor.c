/* DATA-OK: synthetic record images and scripted callee returns, derived by hand from the asm; no game data. */
/* Equivalence test of st06's St06_init_grounded_scene_actor and its twin St06_init_grounded_scene_actor_b in grounded_scene_actor.c. The record set-up is modelled from the asm, in its order: sh 0x80 at +0x64, lbu/ori 2/sb +0; jal Table_lookup_entry_stage(rec, 0); sw 0x02000200 at +0x158, sw 0x200
 * at +0x15C, sh 0x4210 at +0x15E; jal Record_height_probe(rec); sh v0 at +0x16, sw v0 << 16 at +0x20, sw &D_x at +0x78, sh 0 at +0x6E/+0xB0/+0xB2,
 * sw 0 at +0x10, sh 0 at +0x54/+0x58, sw 0 at +0x44/+0x48, sb 1 at +0x08, sb 0 at +0x09, sh 0 at +0x0A; jal Actor_anim_select_yaw_pose(rec, 2, 0). The
 * callees are recording doubles: order, arguments and the record as each call sees it are checked, then the whole 0x400-byte image. */
#include "ftcov.h"
#include "common.h"
#include "ovl/stgrec.h"

void st06__St06_init_grounded_scene_actor(StgRec *);
void st06__St06_init_grounded_scene_actor_b(StgRec *, s32);
#define REC 0x1a0000u

static long long ret8e6c;
static long long effect(unsigned n, int kind, long long a, long long b, long long c) {
    (void)n; (void)a; (void)b; (void)c;
    return kind == FTG_8E6C ? ret8e6c : 0;
}

static void twin(StgRec *r) { st06__St06_init_grounded_scene_actor_b(r, 0x5a5a); }

static void run_case(void (*fn)(StgRec *), u32 data) {
    static const u32 rets[] = {0, 1, 0x7fff, 0x8000, 0xffff, 0xfffffff0u, 0x12345678u};
    static const u8 f00s[] = {0, 2, 0xfd, 0xff, 0x41};
    u8 saved[FTC_SNAP], init[FTC_SNAP], at1[FTC_SNAP], at2[FTC_SNAP], ex[FTC_SNAP];
    u8 *r = ps1ram + REC;
    unsigned ri, fi;
    memcpy(saved, r, sizeof saved);
    for (ri = 0; ri < 7; ri++) for (fi = 0; fi < 5; fi++) {
        u32 v = rets[ri];
        ftc_fill(init, sizeof init, ri * 5 + fi + 40);
        init[0] = f00s[fi]; /* PS1-layout */
        memcpy(at1, init, sizeof at1);
        ftc_put16(at1, 0x64, 0x80);
        at1[0] |= 2;
        memcpy(at2, at1, sizeof at2);
        ftc_put32(at2, 0x158, 0x02000200u);
        ftc_put32(at2, 0x15C, 0x200u);
        ftc_put16(at2, 0x15E, 0x4210u);
        memcpy(ex, at2, sizeof ex);
        ftc_put16(ex, 0x16, v);
        ftc_put32(ex, 0x20, v << 16);
        ftc_put32(ex, 0x78, data);
        ftc_put16(ex, 0x6E, 0);
        ftc_put16(ex, 0xB0, 0);
        ftc_put16(ex, 0xB2, 0);
        ftc_put32(ex, 0x10, 0);
        ftc_put16(ex, 0x54, 0);
        ftc_put16(ex, 0x58, 0);
        ftc_put32(ex, 0x44, 0);
        ftc_put32(ex, 0x48, 0);
        ex[0x08] = 1;
        ex[0x09] = 0;
        ftc_put16(ex, 0x0A, 0);
        memcpy(r, init, sizeof init);
        ftc_begin(REC);
        ftc_effect = effect;
        ret8e6c = (long long)(s32)v;
        fn((StgRec *)r);
        ftc_end();
        FT_CHECK(ftc_n == 3);
        FT_CHECK(ftc_is(0, FTG_F9C4, ftc_p(REC), 0, 0));
        FT_CHECK(ftc_is(1, FTG_8E6C, ftc_p(REC), 0, 0));
        FT_CHECK(ftc_is(2, FTG_22A8, ftc_p(REC), 2, 0));
        FT_CHECK(memcmp(ftc_log[0].snap, at1, sizeof at1) == 0);
        FT_CHECK(memcmp(ftc_log[1].snap, at2, sizeof at2) == 0);
        FT_CHECK(memcmp(ftc_log[2].snap, ex, sizeof ex) == 0);
        FT_CHECK(memcmp(r, ex, sizeof ex) == 0);
    }
    memcpy(r, saved, sizeof saved);
}

void functest_st06_St06_init_grounded_scene_actor(void) {
    run_case(st06__St06_init_grounded_scene_actor, PS1_A(ps1ram + 0x125458u)); /* &St06_grounded_scene_actor_collision_bounds (overlay data lives in ps1ram) */
    run_case(twin, PS1_A(ps1ram + 0x125470u));                /* St06_init_grounded_scene_actor_b, &St06_grounded_scene_actor_b_collision_bounds */
}
