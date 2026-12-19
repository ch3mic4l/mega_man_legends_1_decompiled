/* DATA-OK: synthetic record images, synthetic count rows and globals, scripted callee effects, derived by hand from the asm; no game data. */
/* Equivalence tests of st05's St05_step_message_37 and St05_step_message_35 (text_8012BD2C.c, the latter PS1-exact): the two sequence steps, which differ
 * only in case 0's message (0x37, 0x35) and in St05_step_message_35's case 1 test of St05_trial_time_rank (3 or more: sb 3 at +0xB, no calls). Modelled
 * from the asm, switch on lbu +0xB: case 0: jal Actor_end_check(&Player_work); if nonzero, jal St05_set_message_value_by_count(rec), Scene_add_fade_step(7),
 * Moji_start_stage_message(0, msg); then lb +0xF, lw D_800C1BA0[f0F].count (rows of 0x30), sw count + 1 when below 3 (unsigned), and the common
 * tail lbu +0xB / +1 / sb (all read after the last call). Case 1: when bit 0x08000000 of D_80098A58 is clear, jal Moji_set_text_param(
 * (s8)f0F * 3 + St05_trial_time_rank), Moji_start_stage_message(0, 2), then the tail. Case 2: same test, jal Moji_start_stage_message(0, (s8)f0F + 3), the tail. Case 3:
 * same test, jal Sound_seq_slot_is_playing(0); when it returns 0, jal St05_end_message_step(rec). Other states do nothing. All callees are recording doubles
 * (order, arguments, the record and the count rows at each call); each rewrites +0xB and +0xF, and case 0's first three write a decoy
 * count on the far side of 3, so a read hoisted above a call or a store sunk below one shows. Cases: every state, the window bit with
 * and without other bits, signed indexes at both ends, St05_trial_time_rank below, at and above 3, counts 0..3 and 0xFFFFFFFF, callee results. */
#include "ftcov.h"
#include "common.h"
#include "memmap.h"
#include "ovl/stgrec.h"

void st05__St05_step_message_37(StgRec *);
void st05__St05_step_message_35(StgRec *);
#define REC 0x1a0000u
#define CNT 0x000C1BA0u   /* D_800C1BA0: rows of 0x30 bytes, the count word first (main data, in ps1ram) */
#define CLO (CNT - 0x1800u) /* row -128 */
#define CLEN 0x3000u      /* rows -128..127 */
#define WIN 0x00098A58u   /* D_80098A58 */
#define D18 0x00138018u   /* St05_trial_time_rank */

static int cur_state;
static u8 fin0b, ix;     /* the final +0xB and +0xF case 0's Moji_start_stage_message leaves */
static u32 cnt;          /* the count it leaves in row ix */
static s32 ret;          /* Actor_end_check's and Sound_seq_slot_is_playing's result */
static u8 cs[FTC_MAX][CLEN];

static u8 *row(u8 *c, u8 f0f) { return c + 0x1800 + (s8)f0f * 0x30; } /* PS1-layout */

/* the effect of call n of this kind on a record image and a count-row image (used live and to build the expectation) */
static void apply(unsigned n, int kind, u8 *r, u8 *c) {
    if (cur_state == 0) {
        if (n < 3) {
            /* PS1-layout: decoys for +0xB, +0xF and the final row's count */
            r[0xB] = (u8)(0xA0 + n);
            r[0xF] = (u8)(ix ^ (0x11 * (n + 1)));
            ftc_put32(row(c, ix), 0, cnt < 3 ? 3 : 0);
        } else if (n == 3 && kind == FTG_53A08) {
            r[0xB] = fin0b; /* PS1-layout */
            r[0xF] = ix; /* PS1-layout */
            ftc_put32(row(c, ix), 0, cnt);
        }
    } else if (kind == FTG_C24C || kind == FTG_53A08 || kind == FTG_A0A8) {
        r[0xB] = (u8)(fin0b + n); /* PS1-layout */
        r[0xF] ^= (u8)(0x22 << n); /* PS1-layout */
    }
}

static long long effect(unsigned n, int kind, long long a, long long b, long long c) {
    (void)a; (void)b; (void)c;
    if (n < FTC_MAX) memcpy(cs[n], ps1ram + CLO, CLEN);
    apply(n, kind, ps1ram + REC, ps1ram + CLO);
    return kind == FTG_42238 || kind == FTG_A0A8 ? ret : 0;
}

typedef struct { int kind; long long a, b; } Call;

static void run(void (*fn)(StgRec *), u32 msg0, int is344) {
    static const u8 states[] = {0, 1, 2, 3, 4, 0xff};
    static const u32 wins[] = {0, 0x08000000u, 0xF7FFFFFFu, 0xFFFFFFFFu};
    static const u8 f0fs344[] = {0, 1, 0x7f, 0x80};
    /* St05_step_message_37 reads the count as Score_records[f0F * 3].zero (Rec16[15]): entries inside the table only (the game uses 0..2) */
    static const u8 f0fs6A0[] = {0, 1, 2, 4};
    const u8 *f0fs = is344 ? f0fs344 : f0fs6A0;
    static const u8 d18s[] = {0, 2, 3, 0xff};
    static const u32 cnts[] = {0, 1, 2, 3, 0xFFFFFFFFu};
    static const s32 rets[] = {0, 1, (s32)(1u << 31)};
    static u8 init[FTC_SNAP], at[FTC_MAX][FTC_SNAP], ex[FTC_SNAP], cinit[CLEN], cat[FTC_MAX][CLEN], cex[CLEN];
    u8 *r = ps1ram + REC;
    unsigned s, w, f, d, k, q, i, n = 0;
    for (s = 0; s < 6; s++) for (w = 0; w < 4; w++) for (f = 0; f < 4; f++) for (d = 0; d < 4; d++) for (k = 0; k < 5; k++)
    for (q = 0; q < 3; q++, n++) {
        Call calls[4];
        unsigned nc = 0;
        int clear = !(wins[w] & 0x08000000u);
        u8 d18 = d18s[d];
        cur_state = states[s];
        ix = f0fs[(f + q) & 3];
        cnt = cnts[k];
        ret = rets[q];
        fin0b = (u8)(0x40 + n * 7);
        ftc_fill(init, sizeof init, n);
        init[0xB] = (u8)cur_state; /* PS1-layout */
        init[0xF] = cur_state == 0 ? (u8)(ix ^ 0x55) : ix;
        ftc_fill(cinit, sizeof cinit, n + 5);
        /* the calls the asm makes, in order */
        if (cur_state == 0) {
            calls[nc++] = (Call){FTG_42238, ftc_p(0x0B51B0u), 0};
            if (ret != 0) {
                calls[nc++] = (Call){FTG_ST05_B948, ftc_p(REC), 0};
                calls[nc++] = (Call){FTG_1E3F0, 7, 0};
                calls[nc++] = (Call){FTG_53A08, 0, msg0};
            }
        } else if (cur_state == 1 && !(is344 && d18 >= 3) && clear) {
            calls[nc++] = (Call){FTG_C24C, (s8)ix * 3 + d18, 0};
            calls[nc++] = (Call){FTG_53A08, 0, 2};
        } else if (cur_state == 2 && clear) {
            calls[nc++] = (Call){FTG_53A08, 0, (s8)ix + 3};
        } else if (cur_state == 3 && clear) {
            calls[nc++] = (Call){FTG_A0A8, 0, 0};
            if (ret == 0) calls[nc++] = (Call){FTG_ST05_B8FC, ftc_p(REC), 0};
        }
        /* the record and rows at each call, then the stores after the last one */
        memcpy(ex, init, sizeof ex);
        memcpy(cex, cinit, sizeof cex);
        for (i = 0; i < nc; i++) {
            memcpy(at[i], ex, FTC_SNAP);
            memcpy(cat[i], cex, CLEN);
            apply(i, calls[i].kind, ex, cex);
        }
        if (cur_state == 0 && ret != 0) {
            u8 *c = row(cex, ex[0xF]);
            u32 v = ftc_get32(c, 0);
            if (v < 3) ftc_put32(c, 0, v + 1);
            ex[0xB]++; /* PS1-layout */
        } else if (cur_state == 1 && is344 && d18 >= 3) {
            ex[0xB] = 3; /* PS1-layout */
        } else if ((cur_state == 1 || cur_state == 2) && clear) {
            ex[0xB]++; /* PS1-layout */
        }
        memcpy(r, init, sizeof init);
        memcpy(ps1ram + CLO, cinit, CLEN);
        ftc_put32(ps1ram, WIN, wins[w]);
        ps1ram[D18] = d18;
        ftc_begin(REC);
        ftc_effect = effect;
        ft_st05_callee_dbl = 1;
        fn((StgRec *)r);
        ft_st05_callee_dbl = 0;
        ftc_end();
        FT_CHECK(ftc_n == nc);
        for (i = 0; i < nc && i < ftc_n; i++) {
            FT_CHECK(ftc_is(i, calls[i].kind, calls[i].a, calls[i].b, 0));
            FT_CHECK(memcmp(ftc_log[i].snap, at[i], FTC_SNAP) == 0);
            FT_CHECK(memcmp(cs[i], cat[i], CLEN) == 0);
        }
        FT_CHECK(memcmp(r, ex, sizeof ex) == 0);
        FT_CHECK(memcmp(ps1ram + CLO, cex, CLEN) == 0);
        FT_CHECK(ftc_get32(ps1ram, WIN) == wins[w] && ps1ram[D18] == d18);
    }
}

static u8 saved[FTC_SNAP], csave[CLEN], wsave[4], dsave;

static void save(void) {
    memcpy(saved, ps1ram + REC, sizeof saved);
    memcpy(csave, ps1ram + CLO, CLEN);
    memcpy(wsave, ps1ram + WIN, 4);
    dsave = ps1ram[D18];
    ft_st05_collision_wrap = 1;
}

static void restore(void) {
    ft_st05_collision_wrap = 0;
    memcpy(ps1ram + REC, saved, sizeof saved);
    memcpy(ps1ram + CLO, csave, CLEN);
    memcpy(ps1ram + WIN, wsave, 4);
    ps1ram[D18] = dsave;
}

void functest_st05_St05_step_message_37(void) {
    save();
    run(st05__St05_step_message_37, 0x37, 0);
    restore();
}

void functest_st05_St05_step_message_35(void) {
    save();
    run(st05__St05_step_message_35, 0x35, 1);
    restore();
}
