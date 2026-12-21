/* DATA-OK: synthetic fixtures. Shared test of the family-535 talker turn step (m7-stgunblock1 r1; st06
 * Stg_talker_turn_to_player_request_513C, _51A4 and _53DC: 168 B, the same asm with its own angle global each).
 * The asm, by record byte offsets:
 * v0 = Bearing_step_toward_angle(lh GLOBAL, lh +0x56, lh +0x64); then lhu +0x56 (reloaded after the call) + v0, andi 0xFFF, sh +0x56;
 * when v0 << 16 is nonzero (the low halfword of the turn), Actor_anim_tick_b(rec) and return; else when Camera_is_blending() is
 * nonzero, the same; else Player_post_request(rec + 0x14, 3, 0, lb +0xC (loaded after that query)), Actor_anim_select_yaw_pose(rec, 8, 0),
 * sb 1 at +9, then lbu +8 (after the call) + 1, sb +8.
 * Doubles (ftcov1d_fixture.h, every call logged with the record at its entry): the turn returns a per-case value, among
 * them 0x10000 and -0x10000 (nonzero words whose low halfword is 0: the branch takes the halfword) and values that carry
 * past 0xFFF; it then stores a new +0x56 (the reload); the query returns 0 or nonzero (0x80000000 too) and changes +0xC;
 * the clip double flips +8. The global varies per case (negative too: the lh sign). Every RAM and scratch byte, call
 * order and arguments compared. A test file defines TT_SYM, TT_ENTRY and TT_GLOBAL (the angle global), then includes it. */
#ifndef TALKTURN_H
#define TALKTURN_H
#include "ftcov1d_fixture.h"
#include "common.h"

void TT_SYM(StgRec *r);
extern s16 TT_GLOBAL;

static const s32 tt_turns[] = {0, 0x10000, 1, -1, 0xFFF, 0x8000, 0x12340000, -0x10000};
static const u32 tt_busy[] = {0, 0, 1, 0x80000000u};

static s32 tt_turn_value(void) { return tt_turns[fc_case % 8]; }
static u32 tt_busy_value(void) { return tt_busy[(fc_case >> 3) % 4]; }
static unsigned tt_global_off(void) { return (unsigned)((unsigned char *)&TT_GLOBAL - ps1ram); }

static long long tt_gen(int k, long long a, long long b, long long c) {
    if (k == FTG_TURN1D5C) {
        fc_event(k, a, b, c, 0);
        return tt_turn_value();
    }
    if (k == FTG_63BC8) {
        fc_event(k, a, b, c, 0);
        return 0;
    }
    FT_CHECK(0);
    return 0;
}
static u32 tt_query(void) {
    fc_event(FTG_BUSY3A13C, 0, 0, 0, 0);
    return tt_busy_value();
}
static void tt_callee_write(int kind) {
    unsigned char *r = fc_ram + FC_REC;
    if (kind == FTG_TURN1D5C) fc_w16(r + 0x56, 0x0F0Fu ^ (fc_case * 0x0101u));
    if (kind == FTG_BUSY3A13C) r[0xC] ^= 0x99;
}
static void tt_setup(void) {
    unsigned g = tt_global_off();
    fc_w16(ps1ram + g, (unsigned)(fc_case * 0x1357u + 0x8001u));
}
static void tt_model(unsigned char *im) {
    unsigned char *r = im + FC_REC;
    s32 v0, a0 = (s16)fc_r16(im + tt_global_off()), a1 = (s16)fc_r16(r + 0x56), a2 = (s16)fc_r16(r + 0x64);
    fc_event(FTG_TURN1D5C, a0, a1, a2, 0);
    v0 = tt_turn_value();
    fc_w16(r + 0x56, (fc_r16(r + 0x56) + (u32)v0) & 0xFFF);
    if (((u32)v0 << 16) != 0) {
        fc_event(FTG_2488, FC_REC, 0, 0, 0);
        return;
    }
    fc_event(FTG_BUSY3A13C, 0, 0, 0, 0);
    if (tt_busy_value() != 0) {
        fc_event(FTG_2488, FC_REC, 0, 0, 0);
        return;
    }
    fc_event(FTG_63BC8, (s32)PS1_A(ps1ram + FC_REC + 0x14), 3,
             (long long)((unsigned long long)(u32)(s32)(s8)r[0xC] << 32), 0);
    fc_event(FTG_22A8, FC_REC, 8, 0, 0);
    r[9] = 1;
    r[8] = (unsigned char)(r[8] + 1);
}
static void tt_step(void) { TT_SYM((StgRec *)(ps1ram + FC_REC)); }

void TT_ENTRY(void) {
    unsigned g = tt_global_off();
    unsigned char keep[2];
    (void)fc_w32; /* the fixture's word writer: these stores are halfwords and bytes */
    memcpy(keep, ps1ram + g, 2);
    fc_setup = tt_setup;
    fc_callee_write = tt_callee_write;
    fc_extra_gen = tt_gen;
    ft_hook_Camera_is_blending = tt_query;
    fc_run(tt_model, tt_step);
    fc_setup = NULL;
    fc_callee_write = NULL;
    fc_extra_gen = NULL;
    ft_hook_Camera_is_blending = NULL;
    memcpy(ps1ram + g, keep, 2);
}
#endif
