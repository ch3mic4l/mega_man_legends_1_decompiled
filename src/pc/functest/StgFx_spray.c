/* DATA-OK: test fixtures, not game data. The hex literals are record offsets, pool geometry, table contents made up for the test and expected values derived by hand from the asm. */
/* Equivalence test of the FAKEMATCH(param-copy) `StgFx_spray` (src/main/game_80043F34.c): the spray of spark records around a position. The asm is StgFx_spray.s of the matching
 * build's split. With pos (a0, 8 bytes read unaligned), count (a1), odds (a2) and row (a3): a count above 0x10 is 0x10 (sltiu 0x11), a row above 5 is 5 (sltiu 6). In words:
 *
 *   - step = the halfword StgFx_spray_angle_steps[count] (zero-extended), angle = rand() & 0xFFF (called even when count is 0), types = StgFx_spray_type_rows + row * 16.
 *   - count times: rec = Pool_take_small_effect() (the 0x48-byte pool allocator, run for real); none: the step is skipped but the angle still grows by step. Else: byte 0 = 5, byte 3 = 0,
 *     byte 2 = 0x86; r = rand() & 0xFF compared unsigned (sltu) with the running sums of the odds bytes from the top (odds >> 24, + byte 2, + byte 1, + byte 0): the first sum above r
 *     picks bucket 0..3, none bucket 4 (which also sets byte 3 = 1); the word +0x44 = the address StgFx_spray_variant_entry_0 / 5D0 / 600 / 630 / 660 of the bucket, byte 9 = the bucket.
 *     The 8 bytes of pos to +0x38, r = rand(), type = types[r & 0xF]: byte +0xA = type, +0xC = r & 0xFFF, +0xE = r >> 4, +0x3E = the halfword StgFx_spray_scales[type],
 *     +0x2C = (rcos(angle) * (StgFx_spray_horizontal_speeds[type] (signed) + (r & 3))) >> 12, +0x2E = StgFx_spray_vertical_speeds[type] + (r & 3), +0x32 = +0x36 = 0, +0x34 = 5, +0x30 = (rsin(angle) * (the same
 *     factor)) >> 12; then rand() & 3 picks the word +0x40: 0x606060, 0x8080, 0x20, 0x200000. angle += step after each.
 *
 * The memory the test works on is one image of six windows (the type rows, the made-up tables, the in-use words, the pending words, the pool with a margin, the position) plus the whole
 * scratchpad; it, the model and the C run on the same start snapshot. rand() is a scripted queue (the generic hook, FTG_RAND); the real Pool_take_small_effect / rsin / rcos run in both.
 * Expectations: (1) literal rows (complete expected images derived by hand, the angle at the quarter turns where the sine table is exact); (2) `model()`, the asm transcribed over
 * `ps1ram` with the buckets as a loop over the odds bytes' shifts and the entries and colours from tables (a different shape than the C's if chain and switch); on seeded random
 * cases (random counts, odds, rows, tables, free records, scripted rand values, position alignment) model and C must agree on the image, the rand calls made and the scratchpad. Path
 * counters assert the cases reach every path. The collateral-store control applies a stray store (every window and the scratchpad) to both results of every row; eight flawed models
 * must each make the literal rows fail. */
#include "functest.h"

#include "common.h"
#include "memmap.h"
#include "ps1ptr.h"
#include "runtime.h"
#include "wraps.h"
#include "psyq/libgte.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void StgFx_spray(void *pos, u32 count, u32 odds, u32 row);
u8 *Pool_take_small_effect(void);
extern s16 D_80092348[1025]; /* libgte's quarter-wave table: rsin / rcos read it, and it is zero in the test's RAM until filled */

#define SGN (1u << 31) /* KSEG0 base: the address is set by the sign bit, no literal 0x80... in this file */
#define K(x) (SGN + (x))

#define TAB 0x0008A2B0u    /* StgFx_spray_type_rows: rows of 16 type bytes */
#define TAB_64 0x00097E64u /* StgFx_spray_scales */
#define TAB_7A 0x00097E7Au /* StgFx_spray_angle_steps */
#define TAB_9C 0x00097E9Cu /* StgFx_spray_horizontal_speeds */
#define TAB_A8 0x00097EA8u /* StgFx_spray_vertical_speeds */
#define ENT0 0x0009A5A0u   /* StgFx_spray_variant_entry_0 */
#define ENT1 0x0009A5D0u   /* StgFx_spray_variant_entry_1 */
#define ENT2 0x0009A600u   /* StgFx_spray_variant_entry_2 */
#define ENT3 0x0009A630u   /* StgFx_spray_variant_entry_3 */
#define ENT4 0x0009A660u   /* StgFx_spray_variant_entry_4 */
#define USE0 0x00098838u   /* in-use words of the two banks */
#define PEND0 0x000988C8u  /* pending words of the two banks */
#define POOL 0x000A3B40u
#define STRIDE 0x48u
#define POS 0x00150010u

/* the tables window reaches type 255 of every table (StgFx_spray_vertical_speeds + 0x1FE = 0x980A6) and ends before the in-use words */
enum { S_TAB, S_TABS, S_USE, S_PEND, S_POOL, S_POS, NSEG };
static const struct {
    u32 base, len;
} seg[NSEG] = {
    {0x0008A2B0u, 0x70u}, {0x00097E60u, 0x460u}, {0x00098830u, 0x20u}, {0x000988C0u, 0x20u}, {0x000A3B20u, 0x1240u}, {0x00150000u, 0x40u},
};
#define SEG_TOTAL (0x70u + 0x460u + 0x20u + 0x20u + 0x1240u + 0x40u)
#define SCR_LEN PS1_SCRATCH_SIZE

typedef struct {
    u8 b[SEG_TOTAL];
    u8 s[SCR_LEN];
} Img;

static u8 *ip(Img *m, u32 phys, u32 len) {
    u32 s, off = 0;

    for (s = 0; s < NSEG; s++) {
        if (phys >= seg[s].base && phys + len <= seg[s].base + seg[s].len)
            return m->b + off + (phys - seg[s].base);
        off += seg[s].len;
    }
    fprintf(stderr, "StgFx_spray test: 0x%X..+%u is outside the windows\n", phys, len);
    functest_check(0, "address inside the windows", __FILE__, __LINE__);
    return m->b;
}
static void take(Img *m) {
    u32 s, off = 0;

    for (s = 0; s < NSEG; s++) {
        memcpy(m->b + off, ps1ram + seg[s].base, seg[s].len);
        off += seg[s].len;
    }
    memcpy(m->s, g_scratch, SCR_LEN);
}
static void put(const Img *m) {
    u32 s, off = 0;

    for (s = 0; s < NSEG; s++) {
        memcpy(ps1ram + seg[s].base, m->b + off, seg[s].len);
        off += seg[s].len;
    }
    memcpy(g_scratch, m->s, SCR_LEN);
}
/* the first differing byte of two images, or NULL */
static const char *same(const Img *a, const Img *b) {
    static char buf[96];
    u32 s, k, off = 0;

    for (s = 0; s < NSEG; s++) {
        for (k = 0; k < seg[s].len; k++)
            if (a->b[off + k] != b->b[off + k]) {
                snprintf(buf, sizeof(buf), "byte 0x%X (0x%02X vs 0x%02X)", seg[s].base + k, a->b[off + k], b->b[off + k]);
                return buf;
            }
        off += seg[s].len;
    }
    for (k = 0; k < SCR_LEN; k++)
        if (a->s[k] != b->s[k]) {
            snprintf(buf, sizeof(buf), "scratchpad byte 0x%X (0x%02X vs 0x%02X)", k, a->s[k], b->s[k]);
            return buf;
        }
    return NULL;
}

static u8 *at(u32 a) {
    return ps1ram + (a & 0x1FFFFFu);
}
static u32 ld16u(u32 a) {
    u16 h;

    memcpy(&h, at(a), 2);
    return h;
}
static void st8(u32 a, u32 v) {
    *at(a) = (u8)v;
}
static void st16(u32 a, u32 v) {
    u16 h = (u16)v;

    memcpy(at(a), &h, 2);
}
static void st32(u32 a, u32 v) {
    memcpy(at(a), &v, 4);
}
/* the same stores on a want image */
static void w8(Img *m, u32 phys, u32 v) {
    *ip(m, phys, 1) = (u8)v;
}
static void w16(Img *m, u32 phys, u32 v) {
    u16 h = (u16)v;

    memcpy(ip(m, phys, 2), &h, 2);
}
static void w32(Img *m, u32 phys, u32 v) {
    memcpy(ip(m, phys, 4), &v, 4);
}
static u32 r32(const Img *m, u32 phys) {
    u32 v;

    memcpy(&v, ip((Img *)m, phys, 4), 4);
    return v;
}

/* the scripted rand queue: `qv[0..qn)`; the C consumes it through the generic hook (qi), the model through its own index (mi) */
static u32 qv[96];
static int qn, qi, mi, rand_bad;
static long long gen(int kind, long long a, long long b, long long c) {
    (void)a;
    (void)b;
    (void)c;
    if (kind != FTG_RAND || qi >= qn) {
        rand_bad++;
        return 0;
    }
    return (long long)(s32)qv[qi++];
}
static u32 mrand(void) {
    if (mi >= qn) {
        rand_bad++;
        return 0;
    }
    return qv[mi++];
}

enum {
    C_MADE, C_NULL, C_B0, C_B1, C_B2, C_B3, C_B4, C_COL0, C_COL1, C_COL2, C_COL3, C_CLAMPC, C_CLAMPR, C_ZERO, C_ODDPOS, C_BANK1, C_NEGVEL, C_BIGTYPE, NCOV
};
static const char *const cov_name[NCOV] = {
    "made", "null", "bucket0", "bucket1", "bucket2", "bucket3", "bucket4", "colour0", "colour1", "colour2", "colour3", "clampCount", "clampRow", "zero", "oddPos", "bank1", "negVel", "bigType",
};
static unsigned cov[NCOV];
/* the model-only controls: 1 the count clamp at 0x11 instead of 0x10, 2 the row clamp at 6 for 5, 3 rcos / rsin swapped, 4 bucket 4 without byte 3 = 1, 5 the colour of the next rand value,
 * 6 the odds thresholds not summed, 7 the factor without + (r & 3), 8 byte 2 = 0x87 */
static int flaw;

static const u32 ent[5] = {ENT0, ENT1, ENT2, ENT3, ENT4};
static const u32 colour[4] = {0x00606060u, 0x00008080u, 0x00000020u, 0x00200000u};

/* the asm over `ps1ram`; the position is read from `pos_phys` */
static void model(u32 pos_phys, u32 count, u32 odds, u32 row) {
    static const u8 shift[4] = {24, 16, 8, 0};
    u32 angle, i, step, rowb, lim = flaw == 1 ? 0x11 : 0x10, rlim = flaw == 2 ? 6 : 5;

    if (count > 0x10)
        cov[C_CLAMPC]++;
    if (count == 0)
        cov[C_ZERO]++;
    if (row > 5)
        cov[C_CLAMPR]++;
    if (count > lim)
        count = lim;
    if (row > rlim)
        row = rlim;
    step = ld16u(TAB_7A + count * 2);
    angle = mrand() & 0xFFF;
    rowb = TAB + row * 16;
    for (i = 0; i < count; i++, angle += step) {
        u8 *rec = Pool_take_small_effect();
        u32 ro, r, type, fac, b, sum, k;
        s32 c, s;

        if (rec == NULL) {
            cov[C_NULL]++;
            continue;
        }
        cov[C_MADE]++;
        ro = (u32)(rec - ps1ram);
        if (ro >= POOL + 32 * STRIDE)
            cov[C_BANK1]++;
        st8(ro, 5);
        st8(ro + 3, 0);
        st8(ro + 2, flaw == 8 ? 0x87 : 0x86);
        r = mrand() & 0xFF;
        sum = 0;
        for (b = 0; b < 4; b++) {
            u32 o = (odds >> shift[b]) & 0xFF;

            sum = flaw == 6 ? o : sum + o;
            if (r < sum)
                break;
        }
        cov[C_B0 + b]++;
        if (b == 4 && flaw != 4)
            st8(ro + 3, 1);
        st32(ro + 0x44, K(ent[b]));
        st8(ro + 9, b);
        memcpy(at(ro + 0x38), at(pos_phys), 8);
        r = mrand();
        type = *at(rowb + (r & 0xF));
        if (type > 5)
            cov[C_BIGTYPE]++;
        st8(ro + 0xA, type);
        st16(ro + 0xC, r & 0xFFF);
        st16(ro + 0xE, r >> 4);
        st16(ro + 0x3E, ld16u(TAB_64 + type * 2));
        fac = (u32)(s32)(s16)ld16u(TAB_9C + type * 2) + (flaw == 7 ? 0 : (r & 3));
        c = flaw == 3 ? rsin((s32)angle) : rcos((s32)angle);
        s = flaw == 3 ? rcos((s32)angle) : rsin((s32)angle);
        st16(ro + 0x2C, (u32)(c * (s32)fac) >> 12);
        if (c * (s32)fac < 0)
            cov[C_NEGVEL]++;
        st16(ro + 0x2E, ld16u(TAB_A8 + type * 2) + (r & 3));
        st16(ro + 0x32, 0);
        st16(ro + 0x36, 0);
        st16(ro + 0x34, 5);
        st16(ro + 0x30, (u32)(s * (s32)fac) >> 12);
        k = mrand() & 3;
        if (flaw == 5)
            k = (k + 1) & 3;
        cov[C_COL0 + k]++;
        st32(ro + 0x40, colour[k]);
    }
}

/* a scene: the start image and the arguments */
typedef struct {
    u32 count, odds, row;
    u32 posoff; /* the position's address is POS + posoff */
    u32 w0, w1; /* in-use words */
    u32 p0, p1; /* pending words */
} Scene;

static Img init_img, img_m, img_c, want_img;

static void run_both(const Scene *sc, int *calls_m, int *calls_c, int *bad) {
    u32 pos = POS + sc->posoff;

    rand_bad = 0;
    mi = 0;
    model(pos, sc->count, sc->odds, sc->row);
    *calls_m = mi;
    take(&img_m);
    put(&init_img);
    qi = 0;
    ft_gen_hook = gen;
    StgFx_spray(at(pos), sc->count, sc->odds, sc->row);
    ft_gen_hook = NULL;
    *calls_c = qi;
    take(&img_c);
    *bad = rand_bad;
}

/* the made-up tables, written over the pattern: rows (i + 5 * j) % 6 (rows 0..6; row 6 lies past the clamp), 64 / 9C / A8 six types, the steps 0x1000 / n (index 0: 0x77; index 16: 0x400, so
 * that the clamped literal rows stay on the quarter turns) */
static const u16 t64[6] = {0x0060, 0x0080, 0x00C0, 0x0100, 0x0140, 0x0180}, t9c[6] = {0x0010, 0x0008, 0xFFF8, 0x0006, 0x0020, 0xFFE0},
                 ta8[6] = {0xFFBA, 0xFFCE, 0xFFD0, 0xFFD8, 0x0004, 0x0010};
static void fill_tables(void) {
    u32 j, i;

    for (j = 0; j < 7; j++)
        for (i = 0; i < 16; i++)
            *at(TAB + j * 16 + i) = (u8)((i + j * 5) % 6);
    for (i = 0; i < 6; i++) {
        st16(TAB_64 + i * 2, t64[i]);
        st16(TAB_9C + i * 2, t9c[i]);
        st16(TAB_A8 + i * 2, ta8[i]);
    }
    st16(TAB_7A, 0x77);
    for (i = 1; i < 16; i++)
        st16(TAB_7A + i * 2, 0x1000 / i);
    st16(TAB_7A + 16 * 2, 0x400);
}

/* every window the pattern, then the tables, the position, the words */
static void fill_scene(const Scene *sc) {
    u32 s, k;

    for (s = 0; s < NSEG; s++)
        for (k = 0; k < seg[s].len; k++)
            ps1ram[seg[s].base + k] = (u8)(0x31 + k * 7 + s * 13);
    for (k = 0; k < SCR_LEN; k++)
        g_scratch[k] = (u8)(0x55 + k * 11);
    fill_tables();
    st32(USE0, sc->w0);
    st32(USE0 + 4, sc->w1);
    st32(PEND0, sc->p0);
    st32(PEND0 + 4, sc->p1);
    {
        static const u8 posb[8] = {0x02, 0x01, 0x04, 0x03, 0x06, 0x05, 0x08, 0x07}; /* (0x0102, 0x0304, 0x0506, 0x0708) */

        memcpy(at(POS + sc->posoff), posb, 8);
    }
}

typedef struct {
    const char *name;
    Scene sc;
    int nr; /* scripted rand values */
    u32 r[64];
    int row; /* the literal case number */
} Row;

#define RECO(k) (POOL + (u32)(k) * STRIDE)
#define ODDS 0x40404040u /* the sums 0x40, 0x80, 0xC0, 0x100 */
#define ODDS_TOP (0xFFu << 24) /* odds 0xFF, 0, 0, 0 (not an OT mask) */
static const Row rows[] = {
    /* 0: one record: angle 0x400 (cos 0, sin 0x1000); 0x10 < 0x40: bucket 0; r = 0x2131: row0[1] = 1, r & 3 = 1; colour 2 */
    {.name = "one record, bucket 0, type 1, angle 0x400", .sc = {1, ODDS, 0, 0, 0x7FFFFFFF, 0xFFFFFFFF, 0, 0}, .nr = 4, .r = {0x0400, 0x0010, 0x2131, 0x0002}, .row = 0},
    /* 1: four records, step 0x400 from angle 0; the sums 0x40, 0x80, 0xC0, 0xF0; each odds value on a sum (the bucket above it), the mask & 0xFF on the first and last */
    {.name = "four records, the odds edges",
     .sc = {4, 0x40404030u, 0, 0, 0x0FFFFFFF, 0xFFFFFFFF, 0, 0},
     .nr = 13,
     .r = {0x0000, 0x0140, 0x0002, 0x0000, 0x0080, 0x0013, 0x0001, 0x00C0, 0x0104, 0x0003, 0x03F0, 0x0005, 0x0002},
     .row = 1},
    /* 2: row 6 is 5: row5[0] = 1 (row 6 would give 0); 0xFE < 0xFF: bucket 0; angle 0x800 */
    {.name = "row 6 is 5", .sc = {1, ODDS_TOP, 6, 0, 0x7FFFFFFF, 0xFFFFFFFF, 0, 0}, .nr = 4, .r = {0x0800, 0x00FE, 0x0000, 0x0003}, .row = 2},
    {.name = "row 0xFFFFFFFF is 5", .sc = {1, ODDS_TOP, 0xFFFFFFFFu, 0, 0x7FFFFFFF, 0xFFFFFFFF, 0, 0}, .nr = 4, .r = {0x0800, 0x00FE, 0x0000, 0x0003}, .row = 2},
    /* 4: nothing free: the angle is drawn, no record */
    {.name = "pool full", .sc = {3, ODDS, 0, 0, 0xFFFFFFFF, 0xFFFFFFFF, 0, 0}, .nr = 1, .r = {0x0123}, .row = 3},
    /* 5: one free record (bank 0, the last), count 2: the second pass finds none and calls no rand() */
    {.name = "one free record, count 2", .sc = {2, ODDS, 0, 0, 0xFFFFFFFE, 0xFFFFFFFF, 0, 0}, .nr = 4, .r = {0x0000, 0x0010, 0x0001, 0x0001}, .row = 4},
    /* 6: the first free record is in bank 1 (record 32); angle 0xC00; 0x50: bucket 1; r = 6: row0[6] = 0, r & 3 = 2 */
    {.name = "free record in bank 1", .sc = {1, ODDS, 0, 0, 0xFFFFFFFF, 0x7FFFFFFF, 0, 0}, .nr = 4, .r = {0x0C00, 0x0050, 0x0006, 0x0000}, .row = 5},
    /* 7: the count clamp: 17 records free, 16 taken, angles 0x400 apart (StgFx_spray_angle_steps[16] = 0x400 in the test) */
    {.name = "count 0x11 is 0x10", .sc = {0x11, ODDS, 0, 0, 0x00007FFF, 0xFFFFFFFF, 0, 0}, .nr = 49, .r = {0}, .row = 6},
    {.name = "count 0xFF is 0x10", .sc = {0xFF, ODDS, 0, 0, 0x00007FFF, 0xFFFFFFFF, 0, 0}, .nr = 49, .r = {0}, .row = 6},
    {.name = "count 0xFFFFFFFF is 0x10", .sc = {0xFFFFFFFFu, ODDS, 0, 0, 0x00007FFF, 0xFFFFFFFF, 0, 0}, .nr = 49, .r = {0}, .row = 6},
    /* 10: count 0: one rand(), nothing written */
    {.name = "count 0", .sc = {0, ODDS, 0, 0, 0x7FFFFFFF, 0xFFFFFFFF, 0, 0}, .nr = 1, .r = {0x0055}, .row = 3},
    /* 11: odds 0: every sum is 0, so r = 0 is bucket 4 */
    {.name = "odds 0: bucket 4", .sc = {1, 0, 0, 0, 0x7FFFFFFF, 0xFFFFFFFF, 0, 0}, .nr = 4, .r = {0x0400, 0x0000, 0x0001, 0x0001}, .row = 7},
    /* 12: the position at odd addresses */
    {.name = "position at POS + 1", .sc = {1, ODDS, 0, 1, 0x7FFFFFFF, 0xFFFFFFFF, 0, 0}, .nr = 4, .r = {0x0400, 0x0010, 0x2131, 0x0002}, .row = 0},
    {.name = "position at POS + 3", .sc = {1, ODDS, 0, 3, 0x7FFFFFFF, 0xFFFFFFFF, 0, 0}, .nr = 4, .r = {0x0400, 0x0010, 0x2131, 0x0002}, .row = 0},
};
#define NROWS ((int)(sizeof(rows) / sizeof(rows[0])))

/* the writes every allocated record gets from Pool_take_small_effect */
static void alloc_hdr(Img *m, u32 ro) {
    w16(m, ro + 2, 0);
    w32(m, ro + 4, 0);
    w32(m, ro + 8, 0);
    w32(m, ro + 0xC, 0);
    w8(m, ro + 6, 3);
    w32(m, ro + 0x10, 0);
}
static void mark_used(Img *m, u32 bank, u32 bit) {
    w32(m, USE0 + bank * 4, r32(m, USE0 + bank * 4) | (SGN >> bit));
}

/* the table column of the hand-derived values: the sine / cosine of an angle as the test's table gives them */
static s32 tsin(u32 a) {
    return (s32)lround(4096.0 * sin((double)(a & 0xFFF) * 2.0 * M_PI / 4096.0));
}
static s32 tcos(u32 a) {
    return (s32)lround(4096.0 * cos((double)(a & 0xFFF) * 2.0 * M_PI / 4096.0));
}

/* a made record: by hand from the values of the row (bucket b, type t, r, angle, colour col) */
static void made(Img *m, u32 ro, u32 posoff, u32 b, u32 t, u32 r, u32 angle, u32 col) {
    static const u32 entry[5] = {ENT0, ENT1, ENT2, ENT3, ENT4};
    static const u32 cols[4] = {0x00606060u, 0x00008080u, 0x00000020u, 0x00200000u};
    s32 fac = (s32)(s16)t9c[t] + (s32)(r & 3);
    u8 pb[8];

    memcpy(pb, ip(m, POS + posoff, 8), 8);
    alloc_hdr(m, ro);
    w8(m, ro, 5);
    w8(m, ro + 2, 0x86);
    w8(m, ro + 3, b == 4);
    w32(m, ro + 0x44, K(entry[b]));
    w8(m, ro + 9, b);
    memcpy(ip(m, ro + 0x38, 8), pb, 8);
    w8(m, ro + 0xA, t);
    w16(m, ro + 0xC, r & 0xFFF);
    w16(m, ro + 0xE, r >> 4);
    w16(m, ro + 0x3E, t64[t]);
    w16(m, ro + 0x2C, (u32)(tcos(angle) * fac) >> 12);
    w16(m, ro + 0x2E, ta8[t] + (r & 3));
    w16(m, ro + 0x30, (u32)(tsin(angle) * fac) >> 12);
    w16(m, ro + 0x32, 0);
    w16(m, ro + 0x34, 5);
    w16(m, ro + 0x36, 0);
    w32(m, ro + 0x40, cols[col]);
}

/* the complete expected image of literal row x: the start image plus the listed changes */
static void literal(const Row *x, Img *m) {
    u32 po = x->sc.posoff, k;

    switch (x->row) {
    case 0: /* record 0: bucket 0, type 1, angle 0x400, colour 2 */
        made(m, RECO(0), po, 0, 1, 0x2131, 0x400, 2);
        mark_used(m, 0, 0);
        break;
    case 1: /* records 0..3 at angles 0, 0x400, 0x800, 0xC00: buckets 1..4, types row0[2..5] = 2..5 */
        made(m, RECO(0), po, 1, 2, 0x0002, 0x000, 0);
        made(m, RECO(1), po, 2, 3, 0x0013, 0x400, 1);
        made(m, RECO(2), po, 3, 4, 0x0104, 0x800, 3);
        made(m, RECO(3), po, 4, 5, 0x0005, 0xC00, 2);
        for (k = 0; k < 4; k++)
            mark_used(m, 0, k);
        break;
    case 2: /* record 0: bucket 0, type row5[0] = 1, angle 0x800, colour 3 */
        made(m, RECO(0), po, 0, 1, 0x0000, 0x800, 3);
        mark_used(m, 0, 0);
        break;
    case 3: /* nothing */
        break;
    case 4: /* record 31: bucket 0, type row0[1] = 1, angle 0, colour 1 */
        made(m, RECO(31), po, 0, 1, 0x0001, 0, 1);
        mark_used(m, 0, 31);
        break;
    case 5: /* record 32 (bank 1, bit 0): bucket 1, type 0, angle 0xC00, colour 0 */
        made(m, RECO(32), po, 1, 0, 0x0006, 0xC00, 0);
        mark_used(m, 1, 0);
        break;
    case 6: /* records 0..15: bucket 0, type 0, colour 0, angle k * 0x400 */
        for (k = 0; k < 16; k++) {
            made(m, RECO(k), po, 0, 0, 0, k * 0x400, 0);
            mark_used(m, 0, k);
        }
        break;
    case 7: /* record 0: bucket 4, type 1, angle 0x400, colour 1 */
        made(m, RECO(0), po, 4, 1, 0x0001, 0x400, 1);
        mark_used(m, 0, 0);
        break;
    }
}

static int chain_quiet;
static unsigned chain_fails, fx_fail;
#define RK(c)                                                                                                                                                 \
    do {                                                                                                                                                      \
        int rk_ok_ = (c) != 0;                                                                                                                                \
        if (!rk_ok_)                                                                                                                                          \
            chain_fails++;                                                                                                                                    \
        if (!chain_quiet)                                                                                                                                     \
            functest_check(rk_ok_, #c, __FILE__, __LINE__);                                                                                                   \
    } while (0)

static int row_run(const Row *x) {
    const char *d;
    int cm, cc, bad, ok = 1;

    fill_scene(&x->sc);
    memcpy(qv, x->r, sizeof(x->r));
    qn = x->nr;
    take(&init_img);
    run_both(&x->sc, &cm, &cc, &bad);
    want_img = init_img;
    literal(x, &want_img);
    RK(bad == 0);
    RK(cm == x->nr);
    RK(cc == x->nr);
    d = same(&img_m, &img_c);
    if (d != NULL && !chain_quiet)
        fprintf(stderr, "%s: the model and the C differ: %s\n", x->name, d);
    RK(d == NULL);
    d = same(&want_img, &img_c);
    if (d != NULL && !chain_quiet)
        fprintf(stderr, "%s: the C differs from the literal image: %s\n", x->name, d);
    RK(d == NULL);
    if (d != NULL)
        ok = 0;
    d = same(&want_img, &img_m);
    if (d != NULL && !chain_quiet)
        fprintf(stderr, "%s: the model differs from the literal image: %s\n", x->name, d);
    RK(d == NULL);
    if (d != NULL)
        ok = 0;
    if (!ok)
        fx_fail++;
    return ok;
}

/* the collateral-store control: a stray byte store in each window and in the scratchpad of both results: they still equal each other, the literal comparison rejects every one */
static void collateral_control(const Row *x) {
    static Img a, b;
    int s;

    row_run(x);
    for (s = 0; s <= NSEG; s++) {
        u32 off = 0, t;

        if (s < NSEG) {
            for (t = 0; t < (u32)s; t++)
                off += seg[t].len;
            a = img_c;
            b = img_m;
            a.b[off + seg[s].len / 2] ^= 0x5A;
            b.b[off + seg[s].len / 2] ^= 0x5A;
        } else { /* the injected scratchpad write */
            a = img_c;
            b = img_m;
            a.s[0x10C] ^= 0x5A;
            b.s[0x10C] ^= 0x5A;
        }
        RK(same(&a, &b) == NULL);
        RK(same(&want_img, &a) != NULL);
        RK(same(&want_img, &b) != NULL);
    }
}

static u32 st = 0x45CE8u;
static u32 rng(void) {
    st ^= st << 13;
    st ^= st >> 17;
    st ^= st << 5;
    return st;
}
static s32 rnd(s32 lo, s32 hi) {
    return lo + (s32)(rng() % (u32)(hi - lo + 1));
}

/* a random scene: random count, odds, row, free records and rand values */
static void random_scene(Scene *sc) {
    u32 k, n;

    sc->count = rng() % 4 == 0 ? (u32)rnd(0, 0x14) : (u32)rnd(0, 6);
    if (rng() % 16 == 0)
        sc->count = rng() % 2 ? rng() & 0xFF : rng();
    sc->row = rng() % 4 == 0 ? (rng() % 2 ? rng() & 0xFF : rng()) : (u32)rnd(0, 5);
    if (rng() % 2)
        sc->odds = rng();
    else
        sc->odds = ((u32)rnd(0, 0x50) << 24) | ((u32)rnd(0, 0x50) << 16) | ((u32)rnd(0, 0x50) << 8) | (u32)rnd(0, 0x50);
    sc->posoff = rng() % 3 ? 0 : (u32)rnd(1, 3);
    /* free records: 0..8 random free, or many */
    sc->w0 = sc->w1 = 0xFFFFFFFFu;
    n = rng() % 5 == 0 ? (u32)rnd(20, 50) : (u32)rnd(0, 8);
    for (k = 0; k < n; k++) {
        u32 idx = rng() % 64;

        if (idx < 32)
            sc->w0 &= ~(SGN >> idx);
        else
            sc->w1 &= ~(SGN >> (idx - 32));
    }
    sc->p0 = rng() % 3 == 0 ? rng() : 0;
    sc->p1 = rng() % 3 == 0 ? rng() : 0;
    qn = 65;
    for (k = 0; k < 65; k++)
        qv[k] = rng() % 7 ? (rng() & 0x7FFF) : (rng() & 0x7FFFFFFFu);
}

static void random_tables(void) {
    u32 i, j;

    for (j = 0; j < 7; j++)
        for (i = 0; i < 16; i++)
            *at(TAB + j * 16 + i) = rng() % 3 ? (u8)(rng() % 6) : (u8)rng();
    for (i = 0; i < 6; i++) {
        st16(TAB_64 + i * 2, rng());
        st16(TAB_9C + i * 2, rng() % 2 ? (u32)rnd(-0x40, 0x40) : (u32)rng());
        st16(TAB_A8 + i * 2, rng());
    }
    for (i = 0; i <= 16; i++)
        st16(TAB_7A + i * 2, rng() % 2 ? (u32)(0x1000 / (i ? i : 1)) : (u32)(rng() & 0xFFFF));
}

void functest_StgFx_spray(void) {
    static Img saved;
    static s16 saved_tab[1025];
    int i, w;
    unsigned seen;

    take(&saved);
    memcpy(saved_tab, D_80092348, sizeof(saved_tab));
    for (i = 0; i <= 1024; i++)
        D_80092348[i] = (s16)lround(4096.0 * sin((double)i * 2.0 * M_PI / 4096.0));
    FT_CHECK(ft_gen_hook == NULL);
    for (i = 0; i < NROWS; i++)
        row_run(&rows[i]);
    FT_CHECK(fx_fail == 0);
    for (i = 0; i < NROWS; i++)
        collateral_control(&rows[i]);
    /* model-only controls: each flawed model must be rejected by the literal rows */
    for (w = 1; w <= 8; w++) {
        unsigned rejected = 0;

        for (i = 0; i < NROWS; i++) {
            unsigned before = chain_fails, fx_before = fx_fail;

            flaw = w;
            chain_quiet = 1;
            row_run(&rows[i]);
            chain_quiet = 0;
            flaw = 0;
            rejected += chain_fails > before;
            chain_fails = before;
            fx_fail = fx_before;
        }
        if (rejected < 1)
            fprintf(stderr, "StgFx_spray test: the flawed model %d was rejected by no row\n", w);
        FT_CHECK(rejected >= 1);
    }
    memset(cov, 0, sizeof(cov));
    for (i = 0; i < 12000; i++) {
        Scene sc;
        const char *d;
        int cm, cc, bad;

        random_scene(&sc);
        fill_scene(&sc);
        random_tables();
        if (sc.posoff != 0)
            cov[C_ODDPOS]++;
        take(&init_img);
        run_both(&sc, &cm, &cc, &bad);
        FT_CHECK(bad == 0);
        FT_CHECK(cm == cc);
        d = same(&img_m, &img_c);
        if (d != NULL)
            fprintf(stderr, "random case %d: the model and the C differ: %s\n", i, d);
        FT_CHECK(d == NULL);
    }
    seen = 0;
    for (i = 0; i < NCOV; i++) {
        if (getenv("FT_COUNTS") != NULL)
            fprintf(stderr, "80045CE8 cov %s: %u\n", cov_name[i], cov[i]);
        if (cov[i] > 150)
            seen++;
        else
            fprintf(stderr, "StgFx_spray test: path %s reached only %u times\n", cov_name[i], cov[i]);
    }
    FT_CHECK(seen == NCOV);
    FT_CHECK(ft_gen_hook == NULL);
    memcpy(D_80092348, saved_tab, sizeof(saved_tab));
    put(&saved);
}
