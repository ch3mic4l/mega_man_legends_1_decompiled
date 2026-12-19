/* DATA-OK: synthetic record images, synthetic count rows, limit words and globals, scripted callee effects, derived by hand from the asm; no game data. */
/* Equivalence test of st05's St05_step_timed_trial (text_8012BD2C.c, FUNCTIONAL): the timed step of the st05 record. Modelled from the asm, in
 * its order: lbu +0xD as a signed byte; zero: lw/+1/sw +0x48; else when it is a multiple of 7 (signed), jal Sound_queue_command_at(0x169,
 * &Player_work_pos), then lbu +0xD again, -1, sb. jal St05_test_gate_crossed(rec), andi 0xFF. 1: lbu +9, sb 0 at +0xA, sb f09 + 1. 2: jal
 * Sound_queue_command_at(0x16A, &Player_work_pos), jal St05_insert_trial_time(rec), sb v0 to St05_trial_time_rank, lbu/+1/sb +9, lbu St05_trial_time_rank; lb +0xF, lw
 * D_800C1BA0[f0F].count (rows of 0x30); only when it is 3, jal Sce_flag_test(f0F + 0x201); state (+0xA) 3/5 when that returns 0, else
 * 2/4 (St05_trial_time_rank nonzero/zero). 3: jal Sound_queue_command_at(0x167, ...), then case 0. 0: lb +0xF, the count, lw D_801379EC[f0F].limit[count]
 * (entries of 0x34), lw +0x48; when not below (unsigned), sb 1 at +0xA and f09 + 1. Others: nothing. Then lbu +9; when 2, jal
 * Moji_stop_slot(2), Moji_stop_slot(3), Sound_request_mix_fade(0x40). All callees are recording doubles (order, arguments, the record, the count
 * rows and St05_trial_time_rank at each call); each rewrites +9, +0xD, +0xF, +0x48, a count and St05_trial_time_rank, so a read hoisted above a call or
 * a store sunk below one shows. Cases: every f0D sign and residue, every St05_test_gate_crossed result, byte-truncated St05_insert_trial_time results,
 * Sce_flag_test results, the entry indexes 0..2, counts 0..3, +0x48 below, at and above the limit; branch coverage is checked. */
#include "ftcov.h"
#include "common.h"
#include "memmap.h"
#include "ovl/stgrec.h"

void st05__St05_step_timed_trial(StgRec *);
#define REC 0x1a0000u
#define POS 0x0B51C4u     /* Player_work_pos: the player's position (main data, in ps1ram) */
#define CNT 0x000C1BA0u   /* D_800C1BA0: rows of 0x30 bytes, the count word first */
#define CLO (CNT - 0x1800u) /* row -128 */
#define CLEN 0x3000u      /* rows -128..127 */
#define LIM 0x001379ECu   /* limit[0] of row 0 of St05_timed_trial_courses (rows of 0x34 bytes, limit[4] at +8) */
#define D18 0x00138018u   /* St05_trial_time_rank */

enum { K_SND = FTG_N, K_FLAG };

static const u8 ixs[] = {0, 1, 2}; /* the game's entry indexes (St05_timed_trial_courses has three rows; the counts are Score_records[f0F * 3], Rec16[15]) */
static u32 lim0;          /* the case's base limit */
static unsigned seed;     /* varies the effects per case */
static u32 r788, rba14, rflag;

/* the effect of call n on a record image, a count-row image and St05_trial_time_rank (used live and to build the expectation) */
static void apply(unsigned n, u8 *r, u8 *c, u8 *d18) {
    u8 ix = ixs[(seed + n) % 3];
    r[9] = (u8)((seed / 4 + n) & 3); /* PS1-layout */
    r[0xD] = (u8)(0x31 + 0x1D * n + seed); /* PS1-layout */
    r[0xF] = ix; /* PS1-layout */
    ftc_put32(r, 0x48, lim0 + (seed / 16 + n) % 3 - 1);
    ftc_put32(c, 0x1800 + (s8)ix * 0x30, (seed / 2 + n) & 3);
    *d18 = (u8)(0xE0 ^ n);
}

static long long result(int kind) {
    return kind == FTG_ST05_B788 ? r788 : kind == FTG_ST05_BA14 ? rba14 : kind == K_FLAG ? rflag : 0;
}

/* the counts, the record and St05_trial_time_rank at each call (live) */
static u8 cs[FTC_MAX][CLEN], ds[FTC_MAX];

static long long effect(unsigned n, int kind, long long a, long long b, long long c) {
    (void)a; (void)b; (void)c;
    if (n < FTC_MAX) {
        memcpy(cs[n], ps1ram + CLO, CLEN);
        ds[n] = ps1ram[D18];
    }
    apply(n, ps1ram + REC, ps1ram + CLO, ps1ram + D18);
    return result(kind);
}

static s32 h_flag(u32 n) { return (s32)ftc_hook(K_FLAG, n, 0, 0); }
static void h_snd(s16 id, void *pos) { ftc_hook(K_SND, id, (long long)(intptr_t)pos, 0); }

/* the expectation: the calls and the images at each, built by running the asm's steps on the images */
typedef struct { int kind; long long a; } Call;
static Call xc[FTC_MAX];
static u8 xr[FTC_MAX][FTC_SNAP], xcs[FTC_MAX][CLEN], xd[FTC_MAX];
static unsigned xn;
static u8 *er, *ec, ed;
static unsigned cov[16];

static long long xcall(int kind, long long a) {
    if (xn < FTC_MAX) {
        xc[xn] = (Call){kind, a};
        memcpy(xr[xn], er, FTC_SNAP);
        memcpy(xcs[xn], ec, CLEN);
        xd[xn] = ed;
    }
    apply(xn, er, ec, &ed);
    xn++;
    return result(kind);
}

static u32 count_of(s8 ix) { return ftc_get32(ec, 0x1800 + ix * 0x30); }

static void model(void) {
    s8 n = (s8)er[0xD];
    s8 ix;
    u32 v;
    if (n == 0) {
        ftc_put32(er, 0x48, ftc_get32(er, 0x48) + 1);
        cov[0]++;
    } else {
        if (n % 7 == 0) {
            xcall(K_SND, 0x169);
            cov[1]++;
        } else {
            cov[2]++;
        }
        er[0xD] = (u8)(er[0xD] - 1); /* PS1-layout */
    }
    switch ((u8)xcall(FTG_ST05_B788, ftc_p(REC))) {
    case 1:
        er[0xA] = 0; /* PS1-layout */
        er[9]++;
        cov[3]++;
        break;
    case 2:
        xcall(K_SND, 0x16A);
        ed = (u8)xcall(FTG_ST05_BA14, ftc_p(REC));
        er[9]++; /* PS1-layout */
        ix = (s8)er[0xF];
        v = ed != 0 ? 3 : 5;
        if (count_of(ix) != 3) {
            v--;
            cov[4]++;
        } else if (xcall(K_FLAG, (u32)(ix + 0x201)) != 0) {
            v--;
            cov[5]++;
        } else {
            cov[6]++;
        }
        cov[ed != 0 ? 7 : 8]++;
        er[0xA] = (u8)v; /* PS1-layout */
        break;
    case 3:
        xcall(K_SND, 0x167);
        cov[9]++;
        /* fall through */
    case 0:
        ix = (s8)er[0xF];
        v = ftc_get32(ps1ram, LIM + ix * 0x34 + count_of(ix) * 4);
        if (ftc_get32(er, 0x48) >= v) {
            er[0xA] = 1; /* PS1-layout */
            er[9]++;
            cov[10]++;
        } else {
            cov[11]++;
        }
        break;
    default:
        cov[12]++;
        break;
    }
    if (er[9] == 2) {
        xcall(FTG_53AA4, 2);
        xcall(FTG_53AA4, 3);
        xcall(FTG_1D854, 0x40);
        cov[13]++;
    } else {
        cov[14]++;
    }
}

static u8 saved[FTC_SNAP], csave[CLEN], lsave[4][16], dsave;

/* the limit words of entry ixs[i] (only the three used entries are touched: St05_trial_time_rank lies inside entry 30) */
static u8 *lim(unsigned i) { return ps1ram + LIM + (s8)ixs[i] * 0x34; }

void functest_st05_St05_step_timed_trial(void) {
    static const u8 f0ds[] = {0, 7, 14, 1, 0xF9, 0x80};
    static const u32 r788s[] = {0, 1, 2, 3, 4, 0xff};
    static const u32 rba14s[] = {0, 1, 0x100, 0xFFFFFFFFu};
    static const u32 rflags[] = {0, 1, 0x100};
    static const u32 lims[] = {0x10, 0x7FFFFFFFu, 0xFFFFFFF0u};
    static u8 init[FTC_SNAP], cinit[CLEN], ex[FTC_SNAP], cex[CLEN], linit[4][16];
    u8 *r = ps1ram + REC;
    unsigned a, b, d, f, s, l, i, j, k, n = 0;
    memcpy(saved, r, sizeof saved);
    memcpy(csave, ps1ram + CLO, CLEN);
    for (i = 0; i < 3; i++) memcpy(lsave[i], lim(i), 16);
    dsave = ps1ram[D18];
    ft_st05_collision_wrap = 1;
    ft_hook_Sce_flag_test = h_flag;
    ft_hook_Sound_queue_command_at = h_snd;
    memset(cov, 0, sizeof cov);
    for (a = 0; a < 6; a++) for (b = 0; b < 6; b++) for (d = 0; d < 4; d++) for (f = 0; f < 3; f++) for (l = 0; l < 3; l++)
    for (s = 0; s < 48; s++, n++) {
        seed = s;
        lim0 = lims[l];
        r788 = r788s[b];
        rba14 = rba14s[d];
        rflag = rflags[f];
        ftc_fill(init, sizeof init, n);
        init[0xD] = f0ds[a]; /* PS1-layout */
        init[0xF] = ixs[(s + 1) % 3];
        ftc_fill(cinit, sizeof cinit, n + 5);
        /* the limits: words around lim0 at the four indexes; the counts 0..3 there */
        for (i = 0; i < 3; i++) {
            s8 ix = (s8)ixs[i];
            ftc_put32(cinit, 0x1800 + ix * 0x30, (i + s) & 3);
            for (k = 0; k < 4; k++) ftc_put32(linit[i], k * 4, lim0 + (i + k + s / 3) % 3 - 1);
            memcpy(lim(i), linit[i], 16);
        }
        /* the expectation */
        memcpy(ex, init, sizeof ex);
        memcpy(cex, cinit, sizeof cex);
        er = ex;
        ec = cex;
        ed = (u8)(0x5A ^ n);
        xn = 0;
        model();
        /* the run */
        memcpy(r, init, sizeof init);
        memcpy(ps1ram + CLO, cinit, CLEN);
        ps1ram[D18] = (u8)(0x5A ^ n);
        ftc_begin(REC);
        ftc_effect = effect;
        st05__St05_step_timed_trial((StgRec *)r);
        ftc_end();
        FT_CHECK(ftc_n == xn);
        for (j = 0; j < xn && j < ftc_n; j++) {
            long long pb = xc[j].kind == K_SND ? ftc_p(POS) : 0;
            FT_CHECK(ftc_is(j, xc[j].kind, xc[j].a, pb, 0));
            FT_CHECK(memcmp(ftc_log[j].snap, xr[j], FTC_SNAP) == 0);
            FT_CHECK(memcmp(cs[j], xcs[j], CLEN) == 0 && ds[j] == xd[j]);
        }
        FT_CHECK(memcmp(r, ex, sizeof ex) == 0);
        FT_CHECK(memcmp(ps1ram + CLO, cex, CLEN) == 0);
        FT_CHECK(ps1ram[D18] == ed);
        for (i = 0; i < 3; i++) FT_CHECK(memcmp(lim(i), linit[i], 16) == 0);
    }
    for (i = 0; i < 15; i++) FT_CHECK(cov[i] != 0);
    ft_hook_Sound_queue_command_at = NULL;
    ft_hook_Sce_flag_test = NULL;
    ft_st05_collision_wrap = 0;
    memcpy(r, saved, sizeof saved);
    memcpy(ps1ram + CLO, csave, CLEN);
    for (i = 0; i < 3; i++) memcpy(lim(i), lsave[i], 16);
    ps1ram[D18] = dsave;
}
