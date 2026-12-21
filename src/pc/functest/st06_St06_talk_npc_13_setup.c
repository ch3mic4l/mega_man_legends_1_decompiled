/* DATA-OK: synthetic record images and scripted callee returns, derived by hand from the asm; no game data. */
/* Equivalence test of st06's St06_talk_npc_13_setup (talk_npc_13.c) and its asm twin St06_talk_npc_14_setup (timed_motion_actors.c), both plain C:
 * the record set-up. Modelled from the asm, in its order: lbu/ori 2/sb +0; jal Table_lookup_entry_stage(rec, 0); sw 0x02000200 at +0x158, sw 0x200 at +0x15C
 * (STG_SET_SCALEZ_COLOUR(rec, 0x200, 0)), sh 0x4210 at +0x15E, sw 0 at +0x78 (delay slot); jal Record_height_probe(rec); sh v0 at +0x16, sw v0 << 16 at
 * +0x20, sw &D_x at +0x10, sh 0 at +0x6E/+0xB0/+0xB2,
 * sb 0 at +0xAC, sb 0xFF at +0xAD. The two callees are recording doubles: the order, the arguments and the record as each call sees it are checked,
 * then the whole 0x400-byte image after the return. Returns cover sign and bits above 16 (the sll of the full v0). */
#include "ftcov.h"
#include "common.h"
#include "ovl/stgrec.h"

void st06__St06_talk_npc_13_setup(StgRec *);
void st06__St06_talk_npc_14_setup(StgRec *);
#define REC 0x1a0000u

static long long ret8e6c;
static long long effect(unsigned n, int kind, long long a, long long b, long long c) {
    (void)n; (void)a; (void)b; (void)c;
    return kind == FTG_8E6C ? ret8e6c : 0;
}

static void run_case(void (*fn)(StgRec *), u32 data) {
    static const u32 rets[] = {0, 1, 0x7fff, 0x8000, 0xffff, 0xfffffff0u, 0x12345678u};
    static const u8 f00s[] = {0, 2, 0xfd, 0xff, 0x41};
    u8 saved[FTC_SNAP], init[FTC_SNAP], at1[FTC_SNAP], at2[FTC_SNAP], ex[FTC_SNAP];
    u8 *r = ps1ram + REC;
    unsigned ri, fi;
    memcpy(saved, r, sizeof saved);
    for (ri = 0; ri < 7; ri++) for (fi = 0; fi < 5; fi++) {
        u32 v = rets[ri];
        ftc_fill(init, sizeof init, ri * 5 + fi);
        init[0] = f00s[fi]; /* PS1-layout */
        memcpy(at1, init, sizeof at1);
        at1[0] |= 2;
        memcpy(at2, at1, sizeof at2);
        ftc_put32(at2, 0x158, 0x02000200u);
        ftc_put32(at2, 0x15C, 0x200u);
        ftc_put16(at2, 0x15E, 0x4210u);
        ftc_put32(at2, 0x78, 0);
        memcpy(ex, at2, sizeof ex);
        ftc_put16(ex, 0x16, v);
        ftc_put32(ex, 0x20, v << 16);
        ftc_put32(ex, 0x10, data);
        ftc_put16(ex, 0x6E, 0);
        ftc_put16(ex, 0xB0, 0);
        ftc_put16(ex, 0xB2, 0);
        ex[0xAC] = 0;
        ex[0xAD] = 0xFF;
        memcpy(r, init, sizeof init);
        ftc_begin(REC);
        ftc_effect = effect;
        ret8e6c = (long long)(s32)v;
        fn((StgRec *)r);
        ftc_end();
        FT_CHECK(ftc_n == 2);
        FT_CHECK(ftc_is(0, FTG_F9C4, ftc_p(REC), 0, 0));
        FT_CHECK(ftc_is(1, FTG_8E6C, ftc_p(REC), 0, 0));
        FT_CHECK(memcmp(ftc_log[0].snap, at1, sizeof at1) == 0);
        FT_CHECK(memcmp(ftc_log[1].snap, at2, sizeof at2) == 0);
        FT_CHECK(memcmp(r, ex, sizeof ex) == 0);
    }
    memcpy(r, saved, sizeof saved);
}

void functest_st06_St06_talk_npc_13_setup(void) {
    run_case(st06__St06_talk_npc_13_setup, PS1_A(ps1ram + 0x12540Cu)); /* &St06_talk_npc_13_reach_box (overlay data lives in ps1ram) */
    run_case(st06__St06_talk_npc_14_setup, PS1_A(ps1ram + 0x1251F8u)); /* &St06_talk_npc_14_reach_box */
}
