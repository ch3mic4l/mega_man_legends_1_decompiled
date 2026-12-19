/* DATA-OK: test fixtures, not game data. The hex literals are record offsets, camera and point coordinates, GTE register numbers and expected words derived by hand from the asm. */
/* Equivalence test of the MATCHING `Stg_tile_trigger_update` of the st00 overlay (st00:0x8011216C, src/ovl/st00/text_80111718.c; the C symbol of the PC build is st00__Stg_tile_trigger_update): the per-frame step of a
 * stage-object record that runs its state handler and then colours the record by where it lies against the player. The asm is Stg_tile_trigger_update.s of the matching build's split:
 *
 *   - the handler is the code address St00_tile_trigger_handlers[byte +8] (a table of u32 at 0x8011C928), called with the record; it may change any field, and everything below reads the
 *     record after it;
 *   - the signed byte +0xD == 0xA: byte +0 &= 0xFD, and the word at 0x8015C008 + 12 * (word +0x44) (the node of an IDX entry) = the word +0x30; then, with the event
 *     0x606 set (bit 0x02 of the byte 0xC0 of the flag array Sce_flag) and the signed byte +0xD == 0x17: byte +0 &= 0xFD;
 *   - with the event 0x7B0 set (bit 0x80 of the byte 0xF6): the word +0x40 = 0x808080 and nothing else (the GTE is untouched);
 *   - else a rotated offset: m = identity, RotMatrixY((signed byte +0xC << 10) + (byte +3 << 11) + 0x800, m), sv = (0x100, 0, 0), ApplyMatrix(m, sv, out), out += the
 *     halfwords +0x38, +0x3A, +0x3C, and sv = the low halves of out (the second point; the record's own halfwords at +0x38 are the third). The camera is loaded from the scratchpad: the
 *     control registers 0..7 = the words at 0x1F800008 + 4 * n. Three points go through MVMVA (1, 0, 0, 0, 0: the rotation and the translation, sf = 1) then RTPS: the player's
 *     (the halfwords at Player_work_pos, 0x800B51C4 + 4 for the second word), sv and the record's +0x38: MAC1..3 of each are stored as three words (m1, m2, m3) and SXY2 as a word (sx1, sx2,
 *     sx3: the halfword at its low end);
 *   - the colour: when m3.x != m2.x and (m3.z - m2.z) * (m1.x - m2.x) / (m3.x - m2.x) + m2.z < m1.z (signed words, the division truncates toward zero, the mult and the
 *     sums wrap) and the player's sx1 lies strictly between sx2 and sx3 (sx1 < sx2 and sx3 < sx1, or sx2 < sx1 and sx1 < sx3), the colour is 0x2404040, else 0x808080;
 *     stored at +0x40.
 *
 * Expectations. (1) The literal rows `lits`: the complete image (the record's 0x80 bytes, the IDX words, the flag array, the scratchpad's first 0x40 bytes, the player's 16 bytes and the
 * handler table) = the initial image with only the changes listed by hand, and for the rows with a camera the hand-derived GTE registers: SZ1..SZ3 (17..19) and MAC1..3 (25..27) of
 * the third point and, where the projection divisions are exact (the depths are powers of two times H: n = H * 0x20000 / z then (n + 1) / 2, an exact 0x10000 / k), SXY0..2 (12..14).
 * The points of the rows were derived on paper and checked with a throw-away script of exact integer arithmetic (not the model's code): MAC = floor((RT * v) / 4096), the offset by the quarter turns of the
 * library's RotMatrixY (cos 4096 / 0 / -4096, sin 0 / 4096 / 0: out = (0x100, 0, 0), (0, 0, -0x100), (-0x100, 0, 0), (0, 0, 0x100) for the angles 0, 0x400, 0x800, 0xC00).
 * (2) `model()`, the asm's code over the same bytes with the real callees (RotMatrixY, ApplyMatrix of the libgte HLE, the GTE itself) and the handlers called by index, run on the initial
 * image, then everything restored and the C run: model == literal == C on the whole image and on all 64 GTE registers. The collateral-store control (`fi_control`) and the model-only
 * controls (`model_wrong` 1..9, each rejected by the real row runner). (3) Seeded random cases with the paths counted. The handler table holds four distinct native handlers (the entry
 * n is handler n & 3, installed in a private R4 table), each logs its call and the record it got, and writes the case's `post` fields over the record (the asm reads them after
 * the call). The quarter-wave table D_80092348 is zero in the test's RAM: the test writes 4096 * sin(2 pi i / 4096) there and restores it. */
#include "functest.h"

#include "gtefix.h"
#include "fullimg.h"

#include "common.h"
#include "memmap.h"
#include "ps1ptr.h"
#include "runtime.h"
#include "r4.h"
#include "psyq/libgte.h"

#include <limits.h>
#include <stdlib.h>
#include <math.h>
#include <stdio.h>
#include <string.h>
#include <fcntl.h>
#include <unistd.h>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

void st00__Stg_tile_trigger_update(void *rec);
extern s16 D_80092348[1025]; /* libgte's quarter-wave table: zero in the test's RAM until filled */

#define REC_OFF 0x001F0000u   /* the record */
#define REC_LEN 0x80u
#define IDX_OFF 0x0015C000u   /* the IDX chunk: 12-byte entries, the node word at +8 */
#define IDX_LEN 0xC40u        /* entries 0..0xFF and a margin */
#define FLG_OFF 0x000BE378u   /* Sce_flag: the event flags */
#define FLG_LEN 0x100u
#define PL_OFF 0x000B51C4u    /* Player_work_pos: the player's position halfwords */
#define PL_LEN 0x10u
#define TBL_OFF 0x0011C928u   /* St00_tile_trigger_handlers: the handler table */
#define TBL_LEN 0x40u
#define SP_LEN 0x40u          /* the scratchpad bytes compared */
#define NH 4

#define RTPS_CMD 0x180001u    /* cop2 0x180001: RTPS, sf = 1 */
#define MVMVA_CMD 0x480012u   /* cop2 0x480012: MVMVA sf = 1, MX = RT, V = V0, CV = TR, lm = 0 */

typedef struct {
    u8 rec[REC_LEN];
    u8 idx[IDX_LEN];
    u8 flg[FLG_LEN];
    u8 sp[SP_LEN];
    u8 pl[PL_LEN];
    u8 tbl[TBL_LEN];
} Img;

/* what a handler writes over the record when it runs */
typedef struct {
    u8 f00, f03;
    s8 f0C, f0D;
    u32 w30;
    s32 w44;
    s16 x, y, z;
} Post;

typedef struct {
    u8 f08;
    u8 pre[REC_LEN]; /* the record before the handler */
    Post post;
    int fl606, fl7B0;
    u32 sp[8]; /* the scratchpad words at 0x08..0x24: the camera's RT (5) and TR (3) */
    s16 pl[4]; /* the player's x, y, z and the halfword after it */
    u32 tag;   /* gte_seed's tag */
    int set_g; /* override OFX, OFY, H */
    u32 ofx, ofy, h;
} Case;

/* ---- the handlers ---- */
static u32 h_calls[NH];
static void *h_arg[NH];
static u32 h_f08[NH];
static Post g_post;

static void apply_post(u8 *r) {
    memcpy(r + 0x00, &g_post.f00, 1);
    memcpy(r + 0x03, &g_post.f03, 1); /* PS1-layout */
    memcpy(r + 0x0C, &g_post.f0C, 1); /* PS1-layout */
    memcpy(r + 0x0D, &g_post.f0D, 1); /* PS1-layout */
    memcpy(r + 0x30, &g_post.w30, 4); /* PS1-layout */
    memcpy(r + 0x44, &g_post.w44, 4); /* PS1-layout */
    memcpy(r + 0x38, &g_post.x, 2); /* PS1-layout */
    memcpy(r + 0x3A, &g_post.y, 2); /* PS1-layout */
    memcpy(r + 0x3C, &g_post.z, 2); /* PS1-layout */
}
static void handler(int k, void *rec) {
    h_calls[k]++;
    h_arg[k] = rec;
    h_f08[k] = ((u8 *)rec)[8]; /* PS1-layout */
    apply_post((u8 *)rec);
}
static void h0(void *r) { handler(0, r); }
static void h1(void *r) { handler(1, r); }
static void h2(void *r) { handler(2, r); }
static void h3(void *r) { handler(3, r); }
static void (*const hfn[NH])(void *) = {h0, h1, h2, h3};

static const Ps1FnEntry r4_e[] = {
    {PS1_KSEG0_BASE + 0x11000u, (void (*)(void))h0},
    {PS1_KSEG0_BASE + 0x11100u, (void (*)(void))h1},
    {PS1_KSEG0_BASE + 0x11200u, (void (*)(void))h2},
    {PS1_KSEG0_BASE + 0x11300u, (void (*)(void))h3},
};
static const char *const r4_n[] = {"h0", "h1", "h2", "h3"};
static const Ps1FnTable r4_t = {r4_e, r4_n, 4, NULL, 0};

/* ---- helpers ---- */
static u32 rd32(const u8 *p) { u32 v; memcpy(&v, p, 4); return v; }
static void wr32(u8 *p, u32 v) { memcpy(p, &v, 4); }
static u8 sentinel(u32 k) { return (u8)(0xA5u ^ (k * 0x2Fu) ^ (k >> 8)); }

static u32 rng_state = 0x11216Cu;
static u32 rng(void) {
    rng_state ^= rng_state << 13;
    rng_state ^= rng_state >> 17;
    rng_state ^= rng_state << 5;
    return rng_state;
}
static s32 rnd(s32 lo, s32 hi) { return lo + (s32)(rng() % (u32)(hi - lo + 1)); }

static u32 g_gte_pre[64];

/* the initial state of a case: memory and GTE */
static void setup(const Case *c) {
    u32 k;
    u8 *r = ps1ram + REC_OFF;

    memcpy(r, c->pre, REC_LEN);
    r[8] = c->f08; /* PS1-layout */
    for (k = 0; k < IDX_LEN; k++)
        ps1ram[IDX_OFF + k] = sentinel(0x1000 + k);
    for (k = 0; k < FLG_LEN; k++)
        ps1ram[FLG_OFF + k] = sentinel(0x2000 + k);
    ps1ram[FLG_OFF + 0xC0] = (u8)((ps1ram[FLG_OFF + 0xC0] & ~0x02u) | (c->fl606 ? 0x02u : 0));
    ps1ram[FLG_OFF + 0xF6] = (u8)((ps1ram[FLG_OFF + 0xF6] & ~0x80u) | (c->fl7B0 ? 0x80u : 0));
    for (k = 0; k < PL_LEN; k++)
        ps1ram[PL_OFF + k] = sentinel(0x3000 + k);
    memcpy(ps1ram + PL_OFF, c->pl, 8);
    for (k = 0; k < TBL_LEN; k++)
        ps1ram[TBL_OFF + k] = sentinel(0x4000 + k);
    for (k = 0; k < 8; k++)
        wr32(ps1ram + TBL_OFF + 4 * k, PS1_FN_ADDR(hfn[k & 3]));
    for (k = 0; k < SP_LEN; k++)
        g_scratch[k] = sentinel(0x5000 + k);
    for (k = 0; k < 8; k++)
        wr32(g_scratch + 8 + 4 * k, c->sp[k]);
    g_post = c->post;
    memset(h_calls, 0, sizeof(h_calls));
    memset(h_arg, 0, sizeof(h_arg));
    memset(h_f08, 0, sizeof(h_f08));
    gte_seed(c->tag);
    if (c->set_g) {
        pc_gte_ctc2(24, c->ofx);
        pc_gte_ctc2(25, c->ofy);
        pc_gte_ctc2(26, c->h);
    }
    pc_gte_get_regs(g_gte_pre);
}
static void restore_gte(void) {
    pc_gte_set_regs(g_gte_pre);
}
static void snap(Img *im) {
    memcpy(im->rec, ps1ram + REC_OFF, REC_LEN);
    memcpy(im->idx, ps1ram + IDX_OFF, IDX_LEN);
    memcpy(im->flg, ps1ram + FLG_OFF, FLG_LEN);
    memcpy(im->sp, g_scratch, SP_LEN);
    memcpy(im->pl, ps1ram + PL_OFF, PL_LEN);
    memcpy(im->tbl, ps1ram + TBL_OFF, TBL_LEN);
}

/* ---- the path counters (the model's) ---- */
typedef struct {
    u32 n, skipped;
    u32 hidx[8];
    u32 kind_a, k17_flag, k17_noflag, fl7b0, gte;
    u32 guard_zero, cond_false, cond_true, dark1, dark2, light_out, light_eq, wild;
} Cnt;
static Cnt cnt;

static int g_wrong; /* the model-only control: 0 = the faithful model */

/* ---- the asm, transcribed ---- */
/* returns 0 when the case would trap (the asm's `break 6`) and must not be run */
static int model(const Case *c) {
    u8 *r = ps1ram + REC_OFF;
    s32 idx44, a;
    u32 color, m1[3], m2[3], m3[3], sx1, sx2, sx3, k;
    MATRIX m;
    SVECTOR sv;
    VECTOR out;
    u8 *fl = ps1ram + FLG_OFF;

    /* the handler: by the byte +8 at entry */
    {
        u32 e = r[8]; /* PS1-layout */
        cnt.hidx[e]++;
        hfn[(g_wrong == 1 ? (e + 1) : e) & 3](r);
    }
    if ((s8)r[0xD] == 0xA) { /* PS1-layout */
        cnt.kind_a++;
        r[0] &= (u8)(g_wrong == 2 ? 0xFB : 0xFD); /* PS1-layout */
        idx44 = (s32)rd32(r + 0x44); /* PS1-layout */
        wr32(ps1ram + IDX_OFF + 12u * (u32)idx44 + (g_wrong == 3 ? 4u : 8u), rd32(r + 0x30)); /* PS1-layout */
    }
    if (((fl[0xC0] & 0x02) != 0) && (s8)r[0xD] == 0x17) { /* PS1-layout */
        cnt.k17_flag++;
        r[0] &= 0xFD; /* PS1-layout */
    } else if ((s8)r[0xD] == 0x17) { /* PS1-layout */
        cnt.k17_noflag++;
    }
    if ((fl[0xF6] & 0x80) != 0) { /* PS1-layout */
        cnt.fl7b0++;
        if (g_wrong != 9)
            wr32(r + 0x40, 0x808080u); /* PS1-layout */
        (void)c;
        return 1;
    }
    cnt.gte++;
    memset(&m, 0, sizeof(m));
    m.m[0][0] = 0x1000;
    m.m[1][1] = 0x1000;
    m.m[2][2] = 0x1000;
    sv.vx = 0x100;
    sv.vy = 0;
    sv.vz = 0;
    sv.pad = 0;
    a = (s32)(s8)r[0xC] * 0x400 + (s32)(r[3] << 11) + 0x800; /* PS1-layout */
    RotMatrixY(a, &m);
    ApplyMatrix(&m, &sv, &out);
    {
        s16 px, py, pz;

        memcpy(&px, r + 0x38, 2); /* PS1-layout */
        memcpy(&py, r + 0x3A, 2); /* PS1-layout */
        memcpy(&pz, r + 0x3C, 2); /* PS1-layout */
        out.vx += px;
        sv.vx = (s16)out.vx;
        out.vy += py;
        sv.vy = (s16)out.vy;
        out.vz += pz;
        sv.vz = (s16)out.vz;
    }
    for (k = 0; k < 5; k++)
        pc_gte_ctc2(k, rd32(g_scratch + 8 + 4 * k));
    for (k = 5; k < 8; k++)
        pc_gte_ctc2(k, rd32(g_scratch + 8 + 4 * k));
    pc_gte_lwc2(0, ps1ram + PL_OFF);
    pc_gte_lwc2(1, ps1ram + PL_OFF + 4);
    pc_gte_cmd(MVMVA_CMD);
    pc_gte_swc2(25, &m1[0]);
    pc_gte_swc2(26, &m1[1]);
    pc_gte_swc2(27, &m1[2]);
    pc_gte_cmd(RTPS_CMD);
    pc_gte_swc2(14, &sx1);
    pc_gte_lwc2(0, &sv);
    pc_gte_lwc2(1, (u8 *)&sv + 4);
    pc_gte_cmd(MVMVA_CMD);
    pc_gte_swc2(25, &m2[0]);
    pc_gte_swc2(26, &m2[1]);
    pc_gte_swc2(27, &m2[2]);
    pc_gte_cmd(RTPS_CMD);
    pc_gte_swc2(14, &sx2);
    pc_gte_lwc2(0, r + 0x38); /* PS1-layout */
    pc_gte_lwc2(1, r + 0x3C); /* PS1-layout */
    pc_gte_cmd(MVMVA_CMD);
    pc_gte_swc2(25, &m3[0]);
    pc_gte_swc2(26, &m3[1]);
    pc_gte_swc2(27, &m3[2]);
    pc_gte_cmd(RTPS_CMD);
    pc_gte_swc2(14, &sx3);
    color = 0x808080u;
    if (m3[0] == m2[0]) {
        cnt.guard_zero++;
    } else {
        u32 num = (m3[2] - m2[2]) * (m1[0] - m2[0]);
        u32 den = m3[0] - m2[0];
        s32 q;

        if (den == ~0u && num == (1u << 31)) {
            cnt.skipped++;
            return 0;
        }
        q = (s32)num / (s32)den;
        if ((s32)((u32)q + m2[2]) < (s32)m1[2]) {
            s32 s1 = (s16)sx1, s2 = (s16)sx2, s3 = (s16)sx3;

            cnt.cond_true++;
            if (g_wrong == 4) {
                if (s1 < s2 && s3 <= s1) color = 0x2404040u;
                else if (s2 < s1 && s1 < s3) color = 0x2404040u;
            } else if (g_wrong == 5) {
                if (s1 < s2 && s3 < s1) color = 0x2404040u;
                else if (s2 <= s1 && s1 < s3) color = 0x2404040u;
            } else if (s1 < s2) {
                if (s3 < s1) {
                    color = 0x2404040u;
                    cnt.dark1++;
                } else {
                    cnt.light_out++;
                }
            } else if (s2 < s1) {
                if (s1 < s3) {
                    color = 0x2404040u;
                    cnt.dark2++;
                } else {
                    cnt.light_out++;
                }
            } else {
                cnt.light_eq++;
            }
        } else {
            cnt.cond_false++;
            if (g_wrong == 6) {
                /* the compare with <= instead of < */
                if ((s32)((u32)q + m2[2]) == (s32)m1[2]) {
                    s32 s1 = (s16)sx1, s2 = (s16)sx2, s3 = (s16)sx3;
                    if ((s1 < s2 && s3 < s1) || (s2 < s1 && s1 < s3)) color = 0x2404040u;
                }
            }
        }
    }
    if (g_wrong == 7)
        color = (color == 0x808080u) ? 0x2404040u : 0x808080u;
    if (g_wrong == 8)
        color = (color & 0x7FFFFFu);
    wr32(r + 0x40, color); /* PS1-layout */
    return 1;
}

/* ---- one case: model, literal (when the row gives one), C ---- */
typedef struct {
    int has;       /* the row has a literal expectation */
    Img want;
    int gte_mode;  /* 0 none, 1 untouched, 2 values below */
    s32 sz[3];
    s32 mac[3];
    s32 sx[3];     /* INT_MIN: not checked */
} Lit;

static unsigned fx_fail;
#define RK(c) do { if (!(c)) { fx_fail++; fprintf(stderr, "st00 Stg_tile_trigger_update (%s): check failed: %s (line %d)\n", what, #c, __LINE__); } } while (0)

static int run_case(const Case *c, const char *what, const Lit *lit) {
    Img img_m, img_c;
    u32 gte_m[64], gte_c[64], k;
    u32 calls_m[NH], calls_c[NH];
    int ok = 1;
    u8 *rec = ps1ram + REC_OFF;

    memset(&cnt.skipped, 0, 0);
    setup(c);
    {
        u32 skip_before = cnt.skipped;
        int ran = model(c);

        if (!ran) {
            (void)skip_before;
            return 0;
        }
    }
    snap(&img_m);
    pc_gte_get_regs(gte_m);
    memcpy(calls_m, h_calls, sizeof(calls_m));
    cnt.n++;

    setup(c);
    restore_gte();
    st00__Stg_tile_trigger_update(rec);
    snap(&img_c);
    pc_gte_get_regs(gte_c);
    memcpy(calls_c, h_calls, sizeof(calls_c));

    /* model == C, the whole image and the GTE */
    if (memcmp(&img_m, &img_c, sizeof(Img)) != 0) {
        for (k = 0; k < sizeof(Img); k++)
            if (((u8 *)&img_m)[k] != ((u8 *)&img_c)[k]) {
                fprintf(stderr, "st00 Stg_tile_trigger_update (%s): the image differs from the model at offset 0x%X (%s +0x%X): C 0x%02X, model 0x%02X\n", what, k,
                        k < REC_LEN ? "record" : k < REC_LEN + IDX_LEN ? "idx" : "other", k < REC_LEN ? k : k - REC_LEN, ((u8 *)&img_c)[k], ((u8 *)&img_m)[k]);
                break;
            }
        ok = 0;
    }
    for (k = 0; k < 64; k++)
        if (gte_m[k] != gte_c[k]) {
            fprintf(stderr, "st00 Stg_tile_trigger_update (%s): GTE register %u differs from the model: C 0x%08X, model 0x%08X\n", what, k, gte_c[k], gte_m[k]);
            ok = 0;
            break;
        }
    /* exactly one handler call, the one the table names for the byte +8, with the record */
    for (k = 0; k < NH; k++) {
        u32 want = (k == (c->f08 & 3u)) ? 1u : 0u;

        if (calls_c[k] != want || calls_m[k] != want)
            ok = 0;
    }
    if (h_arg[c->f08 & 3] != (void *)rec || h_f08[c->f08 & 3] != c->f08)
        ok = 0;

    if (lit != NULL && lit->has) {
        u32 j;

        if (fi_cmp(what, "the C", (const u8 *)&lit->want, (const u8 *)&img_c, 0, sizeof(Img)))
            ok = 0;
        if (fi_cmp(what, "the model", (const u8 *)&lit->want, (const u8 *)&img_m, 0, sizeof(Img)))
            ok = 0;
        if (lit->gte_mode == 1) {
            if (memcmp(gte_c, g_gte_pre, sizeof(gte_c)) != 0) {
                fprintf(stderr, "st00 Stg_tile_trigger_update (%s): the GTE changed, the row expects it untouched\n", what);
                ok = 0;
            }
        } else if (lit->gte_mode == 2) {
            for (j = 0; j < 3; j++) {
                if ((s32)gte_c[17 + j] != lit->sz[j]) {
                    fprintf(stderr, "st00 Stg_tile_trigger_update (%s): SZ%u = 0x%X, want 0x%X\n", what, 1 + j, gte_c[17 + j], (u32)lit->sz[j]);
                    ok = 0;
                }
                if ((s32)gte_c[25 + j] != lit->mac[j]) {
                    fprintf(stderr, "st00 Stg_tile_trigger_update (%s): MAC%u = 0x%X, want 0x%X\n", what, 1 + j, gte_c[25 + j], (u32)lit->mac[j]);
                    ok = 0;
                }
                if (lit->sx[j] != INT_MIN && (s16)(gte_c[12 + j] & 0xFFFFu) != (s16)lit->sx[j]) {
                    fprintf(stderr, "st00 Stg_tile_trigger_update (%s): SX%u = %d, want %d\n", what, j, (s16)(gte_c[12 + j] & 0xFFFFu), lit->sx[j]);
                    ok = 0;
                }
            }
        }
        /* the collateral-store control */
        RK(fi_control((const u8 *)&lit->want, (const u8 *)&img_c, (const u8 *)&img_m, sizeof(Img)));
    }
    if (!ok)
        fx_fail++;
    return ok;
}

/* ---- the literal rows ---- */
static void rec_pattern(u8 *pre) {
    u32 k;

    for (k = 0; k < REC_LEN; k++)
        pre[k] = sentinel(0x6000 + k);
}
static void cam_identity(u32 sp[8]) {
    static const u32 w[8] = {0x1000u, 0, 0x1000u, 0, 0x1000u, 0, 0, 0};
    memcpy(sp, w, sizeof(w));
}
static void cam_45(u32 sp[8]) {
    /* RT = [[0xB50, 0, 0xB50], [0, 0x1000, 0], [-0xB50, 0, 0xB50]] */
    static const u32 w[8] = {0x0B50u, 0x0B50u, 0x1000u, 0xF4B0u, 0x0B50u, 0, 0, 0};
    memcpy(sp, w, sizeof(w));
}

typedef struct {
    const char *what;
    int cam;          /* 0 identity, 1 the 45 degree one */
    u8 f08;
    Post post;
    int fl606, fl7B0;
    s16 pl[3];
    u32 h;
    u32 want_f00;
    int want_idx;     /* the IDX word written: 1 */
    u32 want_f40;
    int gte_mode;
    s32 sz[3], mac[3], sx[3];
} Row;

#define NOS INT_MIN
/* post: f00, f03, f0C, f0D, w30, w44, x, y, z */
static const Row rows[] = {
    {"A: dark by the first order: the player between, identity camera, no turn", 0, 0, {0xFF, 1, 0, 0, 0, 0, 0x400, 0, 0x800}, 0, 0, {0x900, 0, 0x1000}, 0x100, 0xFF, 0, 0x2404040u, 2,
     {0x1000, 0x800, 0x800}, {0x400, 0, 0x800}, {0x90, 0xA0, 0x80}},
    {"B: dark by the second order: a half turn", 0, 1, {0xFF, 0, 0, 0, 0, 0, 0x400, 0, 0x800}, 0, 0, {0x700, 0, 0x1000}, 0x100, 0xFF, 0, 0x2404040u, 2,
     {0x1000, 0x800, 0x800}, {0x400, 0, 0x800}, {0x70, 0x60, 0x80}},
    {"C: light: the player left of both", 0, 2, {0xFF, 1, 0, 0, 0, 0, 0x400, 0, 0x800}, 0, 0, {0x400, 0, 0x1000}, 0x100, 0xFF, 0, 0x808080u, 2,
     {0x1000, 0x800, 0x800}, {0x400, 0, 0x800}, {0x40, 0xA0, 0x80}},
    {"C2: light: the player right of both", 0, 3, {0xFF, 1, 0, 0, 0, 0, 0x400, 0, 0x800}, 0, 0, {0x1000, 0, 0x1000}, 0x100, 0xFF, 0, 0x808080u, 2,
     {0x1000, 0x800, 0x800}, {0x400, 0, 0x800}, {0x100, 0xA0, 0x80}},
    {"D: light: the player's sx equals sx2", 0, 4, {0xFF, 1, 0, 0, 0, 0, 0x400, 0, 0x800}, 0, 0, {0xA00, 0, 0x1000}, 0x100, 0xFF, 0, 0x808080u, 2,
     {0x1000, 0x800, 0x800}, {0x400, 0, 0x800}, {0xA0, 0xA0, 0x80}},
    {"D2: light: the player's sx equals sx3 (the first order)", 0, 6, {0xFF, 1, 0, 0, 0, 0, 0x400, 0, 0x800}, 0, 0, {0x800, 0, 0x1000}, 0x100, 0xFF, 0, 0x808080u, 2,
     {0x1000, 0x800, 0x800}, {0x400, 0, 0x800}, {0x80, 0xA0, 0x80}},
    {"D3: light: the player's sx equals sx2 (the second order, a half turn)", 0, 7, {0xFF, 0, 0, 0, 0, 0, 0x400, 0, 0x800}, 0, 0, {0x600, 0, 0x1000}, 0x100, 0xFF, 0, 0x808080u, 2,
     {0x1000, 0x800, 0x800}, {0x400, 0, 0x800}, {0x60, 0x60, 0x80}},
    {"E: light: between, but the player's depth equals the line's (not less)", 0, 5, {0xFF, 1, 0, 0, 0, 0, 0x400, 0, 0x800}, 0, 0, {0x480, 0, 0x800}, 0x100, 0xFF, 0, 0x808080u, 2,
     {0x800, 0x800, 0x800}, {0x400, 0, 0x800}, {NOS, NOS, NOS}},
    {"E2: dark: between and one deeper (0x801)", 0, 6, {0xFF, 1, 0, 0, 0, 0, 0x400, 0, 0x800}, 0, 0, {0x480, 0, 0x801}, 0x100, 0xFF, 0, 0x2404040u, 2,
     {0x801, 0x800, 0x800}, {0x400, 0, 0x800}, {NOS, NOS, NOS}},
    {"F: light: a quarter turn, the two points' x equal (no division)", 0, 7, {0xFF, 0, -1, 0, 0, 0, 0x400, 0, 0x800}, 0, 0, {0x480, 0, 0x1000}, 0x100, 0xFF, 0, 0x808080u, 2,
     {0x1000, 0x700, 0x800}, {0x400, 0, 0x800}, {0x48, NOS, 0x80}},
    {"G: the event 0x7B0 set: 0x808080 and the GTE untouched", 0, 0, {0xFF, 1, 0, 0, 0, 0, 0x400, 0, 0x800}, 0, 1, {0x900, 0, 0x1000}, 0x100, 0xFF, 0, 0x808080u, 1,
     {0, 0, 0}, {0, 0, 0}, {NOS, NOS, NOS}},
    {"H: kind 0xA: bit 1 cleared, the IDX node set (the event 0x7B0 set)", 0, 1, {0xFF, 1, 0, 0xA, 0xCAFE1234u, 5, 0x400, 0, 0x800}, 0, 1, {0x900, 0, 0x1000}, 0x100, 0xFD, 1, 0x808080u, 1,
     {0, 0, 0}, {0, 0, 0}, {NOS, NOS, NOS}},
    {"H2: kind 0x17 with the event 0x606: bit 1 cleared", 0, 2, {0xFF, 1, 0, 0x17, 0, 0, 0x400, 0, 0x800}, 1, 1, {0x900, 0, 0x1000}, 0x100, 0xFD, 0, 0x808080u, 1,
     {0, 0, 0}, {0, 0, 0}, {NOS, NOS, NOS}},
    {"H3: kind 0x17 without the event 0x606: byte 0 kept", 0, 3, {0xFF, 1, 0, 0x17, 0, 0, 0x400, 0, 0x800}, 0, 1, {0x900, 0, 0x1000}, 0x100, 0xFF, 0, 0x808080u, 1,
     {0, 0, 0}, {0, 0, 0}, {NOS, NOS, NOS}},
    {"H4: the event 0x606 with another kind: byte 0 kept", 0, 4, {0xFF, 1, 0, 0x16, 0, 0, 0x400, 0, 0x800}, 1, 1, {0x900, 0, 0x1000}, 0x100, 0xFF, 0, 0x808080u, 1,
     {0, 0, 0}, {0, 0, 0}, {NOS, NOS, NOS}},
    {"H5: kind 0xA at IDX entry 0x80", 0, 5, {0x03, 1, 0, 0xA, 0xFFFFFFF1u, 0x80, 0x400, 0, 0x800}, 0, 1, {0x900, 0, 0x1000}, 0x100, 0x01, 1, 0x808080u, 1,
     {0, 0, 0}, {0, 0, 0}, {NOS, NOS, NOS}},
    /* the 45 degree camera: MAC = floor((RT * v) / 4096) of whole multiples of 0x100: (x + z) * 181 and (z - x) * 181 */
    {"I1: dark, the 45 degree camera: the interpolated depth -181 is in front of the player's 1991", 1, 0, {0xFF, 1, 0, 0, 0, 0, 0x400, 0, 0xC00}, 0, 0, {0x700, 0, 0x1200}, 0x100, 0xFF, 0, 0x2404040u, 2,
     {1991, 1267, 1448}, {2896, 0, 1448}, {NOS, NOS, NOS}},
    {"I2: dark, the 45 degree camera, a half turn (-1629 < 1991)", 1, 1, {0xFF, 0, 0, 0, 0, 0, 0x400, 0, 0x800}, 0, 0, {0x700, 0, 0x1200}, 0x100, 0xFF, 0, 0x2404040u, 2,
     {1991, 905, 724}, {2172, 0, 724}, {NOS, NOS, NOS}},
    {"I3: light: between, but the interpolated depth 3077 is behind the player's 2353", 1, 2, {0xFF, 1, 0, 0, 0, 0, -0x400, 0, 0xC00}, 0, 0, {-0x300, 0, 0xA00}, 0x100, 0xFF, 0, 0x808080u, 2,
     {2353, 2715, 2896}, {1448, 0, 2896}, {NOS, NOS, NOS}},
    {"I4: light: between, but 1991 is behind the player's 1267 (a half turn)", 1, 3, {0xFF, 0, 0, 0, 0, 0, 0x400, 0, 0xC00}, 0, 0, {0x300, 0, 0xA00}, 0x100, 0xFF, 0, 0x808080u, 2,
     {1267, 1629, 1448}, {2896, 0, 1448}, {NOS, NOS, NOS}},
};

static void set_post(u8 *r, const Post *p) {
    r[0x00] = p->f00; /* PS1-layout: byte 0 */
    memcpy(r + 0x03, &p->f03, 1); /* PS1-layout */
    memcpy(r + 0x0C, &p->f0C, 1); /* PS1-layout */
    memcpy(r + 0x0D, &p->f0D, 1); /* PS1-layout */
    memcpy(r + 0x30, &p->w30, 4); /* PS1-layout */
    memcpy(r + 0x44, &p->w44, 4); /* PS1-layout */
    memcpy(r + 0x38, &p->x, 2); /* PS1-layout */
    memcpy(r + 0x3A, &p->y, 2); /* PS1-layout */
    memcpy(r + 0x3C, &p->z, 2); /* PS1-layout */
}

static void row_case(const Row *w, Case *c, Lit *lit) {
    Img init;
    int j;

    memset(c, 0, sizeof(*c));
    rec_pattern(c->pre);
    c->f08 = w->f08;
    c->post = w->post;
    c->fl606 = w->fl606;
    c->fl7B0 = w->fl7B0;
    if (w->cam == 0)
        cam_identity(c->sp);
    else
        cam_45(c->sp);
    c->pl[0] = w->pl[0];
    c->pl[1] = w->pl[1];
    c->pl[2] = w->pl[2];
    c->pl[3] = 0x1234;
    c->tag = 100 + (u32)(w - rows);
    c->set_g = 1;
    c->ofx = 0;
    c->ofy = 0;
    c->h = w->h;
    setup(c);
    snap(&init);
    memset(lit, 0, sizeof(*lit));
    lit->has = 1;
    lit->want = init;
    set_post(lit->want.rec, &w->post);
    lit->want.rec[0] = (u8)w->want_f00;
    wr32(lit->want.rec + 0x40, w->want_f40);
    if (w->want_idx)
        wr32(lit->want.idx + 12u * (u32)w->post.w44 + 8u, w->post.w30);
    lit->gte_mode = w->gte_mode;
    for (j = 0; j < 3; j++) {
        lit->sz[j] = w->sz[j];
        lit->mac[j] = w->mac[j];
        lit->sx[j] = w->sx[j];
    }
}

static void run_rows(void) {
    unsigned i;

    for (i = 0; i < sizeof(rows) / sizeof(rows[0]); i++) {
        Case c;
        Lit lit;

        row_case(&rows[i], &c, &lit);
        run_case(&c, rows[i].what, &lit);
    }
}

/* ---- the seeded cases ---- */
static s16 grid(s32 lo, s32 hi) {
    return (s16)(rnd(lo, hi) * 0x100);
}
static void gen_case(Case *c, u32 i) {
    u32 k, cam;
    static const s8 kinds[] = {0xA, 0x17, 0x16, 0, -1, 0x7F, -0x80};

    memset(c, 0, sizeof(*c));
    for (k = 0; k < REC_LEN; k++)
        c->pre[k] = (u8)rng();
    c->f08 = (u8)(rng() & 7);
    c->post.f00 = (u8)rng();
    c->post.f03 = (rng() % 8 == 0) ? (u8)rng() : (u8)(rng() & 1);
    c->post.f0C = (rng() % 8 == 0) ? (s8)rng() : (s8)(rnd(-2, 2) * 2 + (rng() % 5 == 0 ? 1 : 0));
    c->post.f0D = (rng() % 4 == 0) ? (s8)rng() : kinds[rng() % 7];
    c->post.w30 = rng();
    c->post.w44 = rnd(0, 0xFF);
    c->post.x = grid(-0x10, 0x10);
    c->post.y = grid(-2, 2);
    c->post.z = grid(2, 0x20);
    c->fl606 = (int)(rng() & 1);
    c->fl7B0 = (rng() % 5 == 0);
    cam = rng() % 8;
    if (cam <= 1) {
        cam_identity(c->sp);
    } else if (cam == 2) {
        cam_45(c->sp);
    } else if (cam == 3) {
        static const u32 w[5] = {0x0000u, 0x1000u, 0x1000u, 0xF000u, 0x0000u}; /* a quarter turn about Y: m02 = 0x1000, m20 = -0x1000 */
        memcpy(c->sp, w, sizeof(w));
    } else if (cam == 4) {
        for (k = 0; k < 5; k++)
            c->sp[k] = (u32)(u16)rnd(-0x1000, 0x1000) | ((u32)(u16)rnd(-0x1000, 0x1000) << 16);
    } else {
        for (k = 0; k < 5; k++)
            c->sp[k] = rng();
    }
    for (k = 5; k < 8; k++)
        c->sp[k] = (cam >= 5 || rng() % 4 == 0) ? rng() : (u32)(s32)(grid(-8, 8));
    c->pl[0] = grid(-0x10, 0x10);
    c->pl[1] = grid(-2, 2);
    c->pl[2] = grid(2, 0x20);
    c->pl[3] = (s16)rng();
    c->tag = i;
    c->set_g = (rng() % 4 != 0);
    if (rng() % 10 < 6) {
        /* tame: points a few hundred units from the axis, in front of a camera at the origin, OFX = OFY = 0, so that the projected x differ and compare both ways */
        static const u32 hh[] = {0x100, 0x200, 0x400};

        if (cam >= 3 && cam != 3)
            cam_identity(c->sp);
        for (k = 5; k < 8; k++)
            c->sp[k] = (rng() % 4 == 0) ? (u32)(s32)grid(-2, 2) : 0;
        c->post.x = grid(-6, 6);
        c->post.z = grid(6, 0x20);
        c->pl[0] = grid(-6, 6);
        c->pl[2] = grid(6, 0x20);
        c->set_g = 1;
        c->ofx = 0;
        c->ofy = 0;
        c->h = hh[rng() % 3];
        return;
    }
    c->ofx = (u32)rnd(-0x200, 0x200) * 0x10000u;
    c->ofy = (u32)rnd(-0x200, 0x200) * 0x10000u;
    {
        static const u32 hs[] = {0x100, 0x200, 0x400, 0x80, 0x1000, 0xFFFF};
        c->h = (rng() % 8 == 0) ? (rng() & 0xFFFF) : hs[rng() % 6];
    }
}

/* the model-only controls: each wrong model must be rejected by the real row runner */
static void model_controls(void) {
    int w, saved, nul;

    /* the rejected runs print their differences: silence them (stderr to /dev/null for the duration) */
    fflush(stderr);
    saved = dup(2);
    nul = open("/dev/null", O_WRONLY);
    if (saved >= 0 && nul >= 0)
        dup2(nul, 2);

    for (w = 1; w <= 9; w++) {
        unsigned before = fx_fail;

        g_wrong = w;
        run_rows();
        g_wrong = 0;
        if (saved >= 0 && nul >= 0) {
            fflush(stderr);
            dup2(saved, 2);
        }
        if (fx_fail == before)
            fprintf(stderr, "st00 Stg_tile_trigger_update: the wrong model %d is not rejected by any row\n", w);
        FT_CHECK(fx_fail > before);
        fx_fail = before;
        if (saved >= 0 && nul >= 0)
            dup2(nul, 2);
    }
    if (saved >= 0 && nul >= 0) {
        fflush(stderr);
        dup2(saved, 2);
    }
    if (saved >= 0)
        close(saved);
    if (nul >= 0)
        close(nul);
}

void functest_st00_Stg_tile_trigger_update(void) {
    s16 old_table[1025];
    u32 i;
    Img saved;
    u8 old_rec[REC_LEN];
    u8 old_sp[SP_LEN];
    u32 old_gte[64];
    unsigned fails0;

    pc_r4_install(&r4_t);
    memcpy(old_table, D_80092348, sizeof(old_table));
    memcpy(old_rec, ps1ram + REC_OFF, REC_LEN);
    memcpy(old_sp, g_scratch, SP_LEN);
    pc_gte_get_regs(old_gte);
    snap(&saved);
    for (i = 0; i < 1025; i++)
        D_80092348[i] = (s16)lround(4096.0 * sin((double)i * 2.0 * M_PI / 4096.0));
    fx_fail = 0;
    run_rows();
    FT_CHECK(fx_fail == 0);
    model_controls();
    memset(&cnt, 0, sizeof(cnt));
    fails0 = fx_fail;
    for (i = 0; i < 60000; i++) {
        Case c;

        gen_case(&c, i + 1000);
        run_case(&c, "seeded", NULL);
    }
    FT_CHECK(fx_fail == fails0);
    if (getenv("FT_COUNTS") != NULL)
        fprintf(stderr, "st00 Stg_tile_trigger_update: n %u skipped %u h %u %u %u %u %u %u %u %u kind_a %u k17f %u k17n %u 7b0 %u gte %u gz %u cf %u ct %u d1 %u d2 %u lo %u le %u\n", cnt.n, cnt.skipped,
                cnt.hidx[0], cnt.hidx[1], cnt.hidx[2], cnt.hidx[3], cnt.hidx[4], cnt.hidx[5], cnt.hidx[6], cnt.hidx[7], cnt.kind_a, cnt.k17_flag, cnt.k17_noflag, cnt.fl7b0, cnt.gte,
                cnt.guard_zero, cnt.cond_false, cnt.cond_true, cnt.dark1, cnt.dark2, cnt.light_out, cnt.light_eq);
    for (i = 0; i < 8; i++)
        FT_CHECK(cnt.hidx[i] > 150);
    FT_CHECK(cnt.kind_a > 150 && cnt.k17_flag > 150 && cnt.k17_noflag > 150 && cnt.fl7b0 > 150 && cnt.gte > 150);
    FT_CHECK(cnt.guard_zero > 150 && cnt.cond_false > 150 && cnt.cond_true > 150);
    FT_CHECK(cnt.dark1 > 150 && cnt.dark2 > 150 && cnt.light_out > 150 && cnt.light_eq > 150);
    memcpy(D_80092348, old_table, sizeof(old_table));
    memcpy(ps1ram + REC_OFF, old_rec, REC_LEN);
    memcpy(g_scratch, old_sp, SP_LEN);
    pc_gte_set_regs(old_gte);
    pc_r4_install(NULL);
}
