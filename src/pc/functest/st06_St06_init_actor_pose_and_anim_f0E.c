/* DATA-OK: synthetic record images and scripted callee effects, derived by hand from the asm; no game data. */
/* Equivalence test of st06's St06_init_actor_pose_and_anim_f0E (contribution_talkers.c) and its near-twins St06_init_moving_talk_npc and St06_init_facing_talk_npc (talk_npc_13.c), all
 * FUNCTIONAL: the record set-up. Modelled from the asm of St06_init_actor_pose_and_anim_f0E, in its order:
 * lbu/ori 2/sb +0; jal Table_lookup_entry_stage(rec, 0); then, all read after the call: sw 0x02000200 at +0x158, sw 0x200 at +0x15C, sh 0 at
 * +0x54/+0x58, sw 0 at +0x78/+0x10, sh 0 at +0x44/+0x46, sw (lh +0x14/+0x16/+0x18) << 16 at +0x1C/+0x20/+0x24, sh 0x4210 at +0x15E,
 * halfwords +0x14/+0x16/+0x18 copied to +0x2C/+0x2E/+0x30, +0x54 (already 0)/+0x56/+0x58 (already 0) to +0x5C/+0x5E/+0x60, the three
 * words to +0x34/+0x38/+0x3C, sh 0 at +0x48/+0x4C/+0x4E/+0x50, sb 0 at +9, sh 0x80 at +0x64; jal Actor_anim_select_yaw_pose(rec, lb +0xE, 0);
 * sb 0 at +0xD, sb (lbu +8, reloaded after the call) + 1 at +8. The doubles record order, arguments and the record at each call,
 * and change the record: Table_lookup_entry_stage rewrites the fields read after it (+0xE, +0x14..+0x19, +0x56), Actor_anim_select_yaw_pose rewrites +8 and
 * +0xD, so a read hoisted above a call shows. Cases: halfword signs and the 16-bit top, a signed +0xE, +8 wrapping at 0xFF.
 * St06_init_moving_talk_npc differs only in its constants: sw 0x01D701D7 at +0x158, sw 0x1D7 at +0x15C, sw &St06_moving_and_facing_talk_npc_reach_box at +0x10 (no sw 0 there);
 * St06_init_facing_talk_npc as St06_init_moving_talk_npc without the sb 0 at +9. St06_init_interaction_actor_pose (near_actors.c) as St06_init_actor_pose_and_anim_f0E without the sw at +0x3C
 * (it stores +0x30 twice instead). */
#include "ftcov.h"
#include "common.h"
#include "ovl/stgrec.h"

void st06__St06_init_actor_pose_and_anim_f0E(StgRec *);
void st06__St06_init_moving_talk_npc(StgRec *);
void st06__St06_init_facing_talk_npc(StgRec *);
void st06__St06_init_interaction_actor_pose(StgRec *);
#define REC 0x1a0000u

static u16 e14, e16, e18, e56;
static u8 e0e, e08, e0d;
static long long effect(unsigned n, int kind, long long a, long long b, long long c) {
    u8 *r = ps1ram + REC;
    (void)a; (void)b; (void)c;
    if (n == 0 && kind == FTG_F9C4) {
        /* PS1-layout: the fields read after the call: +0x14..+0x19, +0x56, +0xE */
        ftc_put16(r, 0x14, e14);
        ftc_put16(r, 0x16, e16);
        ftc_put16(r, 0x18, e18);
        ftc_put16(r, 0x56, e56);
        r[0xE] = e0e;
    } else if (n == 1 && kind == FTG_22A8) {
        /* PS1-layout: +8 and +0xD, read after the call */
        r[8] = e08;
        r[0xD] = e0d;
    }
    return 0;
}

static void run_case(void (*fn)(StgRec *), u32 w158, u32 w15c, u32 w10, int clr09, int st3c) {
    static const u16 hv[] = {0, 1, 0x7fff, 0x8000, 0xffff, 0x1234};
    static const u8 bv[] = {0, 0x7f, 0x80, 0xff, 0x05};
    u8 saved[FTC_SNAP], init[FTC_SNAP], at1[FTC_SNAP], mid[FTC_SNAP], at2[FTC_SNAP], ex[FTC_SNAP];
    u8 *r = ps1ram + REC;
    unsigned i, j, n = 0;
    memcpy(saved, r, sizeof saved);
    for (i = 0; i < 6; i++) for (j = 0; j < 5; j++, n++) {
        e14 = hv[i];
        e16 = hv[(i + 1) % 6];
        e18 = hv[(i + j + 2) % 6];
        e56 = hv[(i + 3 * j) % 6];
        e0e = bv[j];
        e08 = bv[(i + j) % 5];
        e0d = (u8)(0x11 * n + 1);
        ftc_fill(init, sizeof init, n);
        init[0] = bv[(j + 1) % 5]; /* PS1-layout */
        memcpy(at1, init, sizeof at1);
        at1[0] |= 2;
        memcpy(mid, at1, sizeof mid);   /* the record as Table_lookup_entry_stage leaves it */
        ftc_put16(mid, 0x14, e14);
        ftc_put16(mid, 0x16, e16);
        ftc_put16(mid, 0x18, e18);
        ftc_put16(mid, 0x56, e56);
        mid[0xE] = e0e;
        memcpy(at2, mid, sizeof at2);
        ftc_put32(at2, 0x158, w158);
        ftc_put32(at2, 0x15C, w15c);
        ftc_put16(at2, 0x54, 0);
        ftc_put16(at2, 0x58, 0);
        ftc_put32(at2, 0x78, 0);
        ftc_put32(at2, 0x10, w10);
        ftc_put16(at2, 0x44, 0);
        ftc_put16(at2, 0x46, 0);
        ftc_put32(at2, 0x1C, (u32)e14 << 16);
        ftc_put32(at2, 0x20, (u32)e16 << 16);
        ftc_put32(at2, 0x24, (u32)e18 << 16);
        ftc_put16(at2, 0x15E, 0x4210u);
        ftc_put16(at2, 0x2C, e14);
        ftc_put16(at2, 0x2E, e16);
        ftc_put16(at2, 0x30, e18);
        ftc_put16(at2, 0x5C, 0);
        ftc_put16(at2, 0x5E, e56);
        ftc_put16(at2, 0x60, 0);
        ftc_put32(at2, 0x34, (u32)e14 << 16);
        ftc_put32(at2, 0x38, (u32)e16 << 16);
        if (st3c) ftc_put32(at2, 0x3C, (u32)e18 << 16);
        ftc_put16(at2, 0x48, 0);
        ftc_put16(at2, 0x4C, 0);
        ftc_put16(at2, 0x4E, 0);
        ftc_put16(at2, 0x50, 0);
        if (clr09) at2[9] = 0;
        ftc_put16(at2, 0x64, 0x80);
        memcpy(ex, at2, sizeof ex);
        ex[0xD] = 0;
        ex[8] = (u8)(e08 + 1);
        memcpy(r, init, sizeof init);
        ftc_begin(REC);
        ftc_effect = effect;
        fn((StgRec *)r);
        ftc_end();
        FT_CHECK(ftc_n == 2);
        FT_CHECK(ftc_is(0, FTG_F9C4, ftc_p(REC), 0, 0));
        FT_CHECK(ftc_is(1, FTG_22A8, ftc_p(REC), (s8)e0e, 0));
        FT_CHECK(memcmp(ftc_log[0].snap, at1, sizeof at1) == 0);
        FT_CHECK(memcmp(ftc_log[1].snap, at2, sizeof at2) == 0);
        FT_CHECK(memcmp(r, ex, sizeof ex) == 0);
    }
    memcpy(r, saved, sizeof saved);
}

void functest_st06_St06_init_actor_pose_and_anim_f0E(void) {
    u32 d440 = PS1_A(ps1ram + 0x125440u); /* &St06_moving_and_facing_talk_npc_reach_box (overlay data lives in ps1ram) */
    run_case(st06__St06_init_actor_pose_and_anim_f0E, 0x02000200u, 0x200u, 0, 1, 1);
    run_case(st06__St06_init_moving_talk_npc, 0x01D701D7u, 0x1D7u, d440, 1, 1);
    run_case(st06__St06_init_facing_talk_npc, 0x01D701D7u, 0x1D7u, d440, 0, 1);
    run_case(st06__St06_init_interaction_actor_pose, 0x02000200u, 0x200u, 0, 1, 0);
}
