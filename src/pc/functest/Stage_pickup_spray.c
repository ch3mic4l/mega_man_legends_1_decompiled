/* DATA-OK: test fixtures, not game data. The hex literals are record offsets, pool geometry, table contents made up for the test and expected values derived by hand from the asm. */
/* Equivalence test of the FUNCTIONAL `Stage_pickup_spray` (src/main/game_80043F34.c): the double spray of effect records around a position. The asm is Stage_pickup_spray.s of
 * the matching build's split. With pos (a0, 8 bytes read unaligned) and arg1 (a1): count1 = arg1 & 0xFF, row1 = (arg1 >> 8) & 0xFF, count2 = (arg1 >> 16) & 0xFF, row2 = arg1 >> 24; a count
 * above 0x10 is 0x10 (sltiu 0x11). In words:
 *
 *   - step1 = the halfword Stage_pickup_spray_angle_steps[count1] (zero-extended), angle = rand() & 0xFFF (called even when count1 is 0).
 *   - spray 1, count1 times: rec = Pool_take_small_effect() (the 0x48-byte pool allocator, run for real); none: the step is skipped but the angle still grows by step1. Else: byte 0 = 0x15, byte 3 = 0,
 *     byte 2 = 0x87, a rand() thrown away, byte 9 = 0, the 8 bytes of pos to +0x38, the halfword +0x3A lowered by 0x14, r = rand(), type = Stage_pickup_spray_type_rows[row1 * 16 + (r & 0xF)]; type >= 5:
 *     Pool_release_small_effect(rec) frees the record again (its pending bit, byte 0 cleared); else byte +0xA = type, the word +0x44 = the address Stage_pickup_spray_entries + 0x14 * type, +0x3E = the halfword Stage_pickup_base_scales[type],
 *     +0xC = r & 0xFFF, +0xE = r >> 4, +0x2C = (rcos(angle) * (Stage_pickup_spray_horizontal_speeds[type] (signed) + (r & 3))) >> 12, +0x2E = Stage_pickup_spray_vertical_speeds[type] + (r & 3), +0x34 = 5, +0x32 = +0x36 = 0, the word +0x40 = 0x02808080,
 *     the halfwords +0x1A, +0x1C, +0x1E, +0x22, +0x24, +0x26 = 0, +0x18, +0x20, +0x28 = the halfword at +0x3E, +0x30 = (rsin(angle) * (the same factor)) >> 12. angle += step1 after each.
 *   - then step2 = Stage_pickup_spray_angle_steps[count2], angle = (angle + 0x800) & 0xFFF, and spray 2, count2 times, the same shape: byte 0 = 0x19, byte 3 = 1, byte 2 = 0x87, a thrown rand(), the word +0x44 = the address
 *     Stage_pickup_spray_second_entry, byte 9 = 0, pos to +0x38 (NOT lowered), r = rand(), type from the row row2, >= 5 freed; else +0xA, +0x3E, +0xC, +0xE, +0x2C, +0x2E as above, +0x32 = +0x36 = 0, the word +0x40 = 0x02202020,
 *     +0x34 = 5, +0x30 as above (the halfwords +0x18..+0x28 are not written).
 *
 * The memory the test works on is one image of seven windows (the table rows, the made-up tables, the in-use words, the pending words, the pool with a margin, the position) plus the whole scratchpad; `take`/`put` copy
 * it, the model and the C run on the same start snapshot. rand() is a scripted queue (the generic hook, FTG_RAND); the real Pool_take_small_effect / Pool_release_small_effect / rsin / rcos run in both. Expectations: (1) the literal
 * rows (complete expected images derived by hand, the angle at the quarter turns where the sine table is exact); (2) `model()`, the asm transcribed over `ps1ram` as a walk of a table of the two
 * sprays' parameters (a different shape than the C's two loops); on seeded random cases (random counts, rows, tables, free records, scripted rand values, position alignment) model and C must agree on
 * the image, the rand calls made and the scratchpad. Path counters assert the cases reach every path. The collateral-store control applies a stray store (every window and the scratchpad) to both results of
 * every row; eight flawed models must each make the literal rows fail. */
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

void Stage_pickup_spray(void *pos, u32 spec);
u8 *Pool_take_small_effect(void);
void Pool_release_small_effect(u8 *rec);
extern s16 D_80092348[1025]; /* libgte's quarter-wave table: rsin / rcos read it, and it is zero in the test's RAM until filled */

#define SGN (1u << 31) /* KSEG0 base: the address is set by the sign bit, no literal 0x80... in this file */
#define K(x) (SGN + (x))

#define TAB1 0x0008A5A8u   /* Stage_pickup_spray_type_rows: fixture maps 256 synthetic rows of 16 type bytes */
#define TAB_E0 0x00097EE0u /* Stage_pickup_base_scales */
#define TAB_FA 0x00097EFAu /* Stage_pickup_spray_angle_steps */
#define TAB_1C 0x00097F1Cu /* Stage_pickup_spray_horizontal_speeds */
#define TAB_24 0x00097F24u /* Stage_pickup_spray_vertical_speeds */
#define ENT1 0x0009A6C0u   /* Stage_pickup_spray_entries */
#define ENT2 0x0009A710u   /* Stage_pickup_spray_second_entry */
#define USE0 0x00098838u   /* in-use words of the two banks */
#define PEND0 0x000988C8u  /* pending words of the two banks */
#define POOL 0x000A3B40u
#define STRIDE 0x48u
#define POS 0x00150010u

enum { S_TAB1, S_TABS, S_USE, S_PEND, S_POOL, S_POS, NSEG };
static const struct {
    u32 base, len;
} seg[NSEG] = {
    {0x0008A5A8u, 0x1000u}, {0x00097EE0u, 0x50u}, {0x00098830u, 0x20u}, {0x000988C0u, 0x20u}, {0x000A3B20u, 0x1240u}, {0x00150000u, 0x40u},
};
#define SEG_TOTAL (0x1000u + 0x50u + 0x20u + 0x20u + 0x1240u + 0x40u)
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
    fprintf(stderr, "Stage_pickup_spray test: 0x%X..+%u is outside the windows\n", phys, len);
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
    C_S1_MADE, C_S1_FREED, C_S1_NULL, C_S2_MADE, C_S2_FREED, C_S2_NULL, C_CLAMP1, C_CLAMP2, C_ZERO1, C_ZERO2, C_ODDPOS, C_BANK1, C_NEGVEL, C_BIGTYPE, NCOV
};
static const char *const cov_name[NCOV] = {
    "spray1Made", "spray1Freed", "spray1Null", "spray2Made", "spray2Freed", "spray2Null", "clamp1", "clamp2", "zero1", "zero2", "oddPos", "bank1", "negVel", "bigType",
};
static unsigned cov[NCOV];
/* the model-only controls: 1 the clamp at 0x11 instead of 0x10, 2 the second spray without the +0x800, 3 spray 1 not lowering +0x3A, 4 rcos / rsin swapped, 5 the type limit 6 for 5,
 * 6 the thrown rand() left out, 7 the entry stride 0x10 for 0x14, 8 spray 2 with spray 1's colour */
static int flaw;

typedef struct {
    u8 kind, flags;
    u32 ent, mul;
    u32 color;
    int lower; /* +0x3A lowered by 0x14 */
    int wide;  /* the halfwords +0x18..+0x28 written */
} Phase;
static const Phase ph[2] = {{0x15, 0, ENT1, 0x14, 0x02808080u, 1, 1}, {0x19, 1, ENT2, 0, 0x02202020u, 0, 0}};


/* the asm over `ps1ram`, as a walk of the two phases; the position is read from `pos_phys` */
static void model(u32 pos_phys, u32 arg1) {
    u32 cnt[2], rowb[2], angle, p, i, step, lim = flaw == 1 ? 0x11 : 0x10;

    cnt[0] = arg1 & 0xFF;
    cnt[1] = (arg1 >> 16) & 0xFF;
    rowb[0] = TAB1 + ((arg1 >> 8) & 0xFF) * 16;
    rowb[1] = TAB1 + (arg1 >> 24) * 16;
    angle = mrand() & 0xFFF;
    for (p = 0; p < 2; p++) {
        const Phase *f = &ph[p];

        if (cnt[p] > 0x10)
            cov[p ? C_CLAMP2 : C_CLAMP1]++;
        if (cnt[p] == 0)
            cov[p ? C_ZERO2 : C_ZERO1]++;
        if (cnt[p] > lim)
            cnt[p] = lim;
        step = ld16u(TAB_FA + cnt[p] * 2);
        if (p == 1 && flaw != 2)
            angle = (angle + 0x800) & 0xFFF;
        else if (p == 1)
            angle &= 0xFFF;
        for (i = 0; i < cnt[p]; i++, angle += step) {
            u8 *rec = Pool_take_small_effect();
            u32 ro, r, type, fac;
            s32 c, s;

            if (rec == NULL) {
                cov[p ? C_S2_NULL : C_S1_NULL]++;
                continue;
            }
            ro = (u32)(rec - ps1ram);
            if (ro >= POOL + 32 * STRIDE)
                cov[C_BANK1]++;
            st8(ro, f->kind);
            st8(ro + 3, f->flags);
            st8(ro + 2, 0x87);
            if (flaw != 6)
                (void)mrand();
            if (p == 1)
                st32(ro + 0x44, K(f->ent)); /* spray 2 stores its entry before the type is known */
            st8(ro + 9, 0);
            memcpy(at(ro + 0x38), at(pos_phys), 8);
            if (f->lower && flaw != 3)
                st16(ro + 0x3A, ld16u(ro + 0x3A) - 0x14);
            r = mrand();
            type = *at(rowb[p] + (r & 0xF));
            if (type >= (flaw == 5 ? 6u : 5u)) {
                cov[p ? C_S2_FREED : C_S1_FREED]++;
                if (type >= 5)
                    cov[C_BIGTYPE]++;
                Pool_release_small_effect(rec);
                continue;
            }
            cov[p ? C_S2_MADE : C_S1_MADE]++;
            st8(ro + 0xA, type);
            if (p == 0)
                st32(ro + 0x44, K(f->ent + type * (flaw == 7 ? 0x10u : f->mul)));
            st16(ro + 0x3E, ld16u(TAB_E0 + type * 2));
            st16(ro + 0xC, r & 0xFFF);
            st16(ro + 0xE, r >> 4);
            fac = (u32)(s32)(s16)ld16u(TAB_1C + type * 2) + (r & 3);
            c = flaw == 4 ? rsin((s32)angle) : rcos((s32)angle);
            s = flaw == 4 ? rcos((s32)angle) : rsin((s32)angle);
            st16(ro + 0x2C, (u32)(c * (s32)fac) >> 12);
            if (c * (s32)fac < 0)
                cov[C_NEGVEL]++;
            st16(ro + 0x2E, ld16u(TAB_24 + type * 2) + (r & 3));
            st16(ro + 0x34, 5);
            st16(ro + 0x32, 0);
            st16(ro + 0x36, 0);
            st32(ro + 0x40, flaw == 8 && p == 1 ? ph[0].color : f->color);
            if (f->wide) {
                static const u8 z[6] = {0x1A, 0x1C, 0x1E, 0x22, 0x24, 0x26}, e[3] = {0x18, 0x20, 0x28};
                u32 k;

                for (k = 0; k < 6; k++)
                    st16(ro + z[k], 0);
                for (k = 0; k < 3; k++)
                    st16(ro + e[k], ld16u(ro + 0x3E));
            }
            st16(ro + 0x30, (u32)(s * (s32)fac) >> 12);
        }
    }
}

/* a scene: the start image, the arguments and the scripted rand values */
typedef struct {
    u32 arg1;
    u32 posoff; /* the position's address is POS + posoff */
    u32 w0, w1; /* in-use words */
    u32 p0, p1; /* pending words */
} Scene;

static Img init_img, img_m, img_c, want_img;

static void run_both(const Scene *sc, int *calls_m, int *calls_c, int *bad) {
    u32 pos = POS + sc->posoff;

    rand_bad = 0;
    mi = 0;
    model(pos, sc->arg1);
    *calls_m = mi;
    take(&img_m);
    put(&init_img);
    qi = 0;
    ft_gen_hook = gen;
    Stage_pickup_spray(at(pos), sc->arg1);
    ft_gen_hook = NULL;
    *calls_c = qi;
    take(&img_c);
    *bad = rand_bad;
}

/* the made-up tables, written over the pattern: rows (i * 3 + 5 * j) % 8 (types 0..7), E0 5 types, 1C 4 (type 4 reads the first entry of 24: the tables are adjacent), 24 6 types, the steps 0x1000 / n (index 0: 0x77) */
static void fill_tables(void) {
    u32 j, i;
    static const u16 e0[5] = {0x0060, 0x0080, 0x00C0, 0x0100, 0x0140}, f1c[4] = {0x0010, 0x0008, 0xFFF8, 0x0006}, f24[6] = {0xFFBA, 0xFFCE, 0xFFCE, 0xFFD8, 0x0000, 0x0000};

    for (j = 0; j < 256; j++)
        for (i = 0; i < 16; i++)
            *at(TAB1 + j * 16 + i) = (u8)((i * 3 + j * 5) % 8);
    for (i = 0; i < 5; i++) {
        st16(TAB_E0 + i * 2, e0[i]);
    }
    for (i = 0; i < 4; i++)
        st16(TAB_1C + i * 2, f1c[i]);
    for (i = 0; i < 6; i++)
        st16(TAB_24 + i * 2, f24[i]);
    st16(TAB_FA, 0x77);
    for (i = 1; i <= 16; i++)
        st16(TAB_FA + i * 2, 0x1000 / i);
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
    int nr;       /* scripted rand values */
    u32 r[40];
    int s1_each;  /* literal: every one of the first n records of spray 1 was allocated and freed */
    int s2_each;  /* likewise spray 2 */
    int row;      /* the literal case number */
} Row;

#define RECO(k) (POOL + (u32)(k) * STRIDE)
/* the writes every allocated record gets from Pool_take_small_effect, then the common start of both sprays */
static void alloc_hdr(Img *m, u32 ro) {
    w16(m, ro + 2, 0);
    w32(m, ro + 4, 0);
    w32(m, ro + 8, 0);
    w32(m, ro + 0xC, 0);
    w8(m, ro + 6, 3);
    w32(m, ro + 0x10, 0);
}
static void common_start(Img *m, u32 ro, u32 kind, u32 flags, int lower, u32 posoff) {
    u8 pb[8];

    memcpy(pb, ip(m, POS + posoff, 8), 8);
    w8(m, ro, kind);
    w8(m, ro + 3, flags);
    w8(m, ro + 2, 0x87);
    w8(m, ro + 9, 0);
    memcpy(ip(m, ro + 0x38, 8), pb, 8);
    if (lower)
        w16(m, ro + 0x3A, 0x0304 - 0x14);
}
/* a record freed again: byte 0 cleared, the pending bit (the in-use word already holds it) */
static void freed(Img *m, u32 ro, u32 bank, u32 bit) {
    w8(m, ro, 0);
    w32(m, PEND0 + bank * 4, (r32(m, PEND0 + bank * 4) | (SGN >> bit)) & r32(m, USE0 + bank * 4));
}
static void mark_used(Img *m, u32 bank, u32 bit) {
    w32(m, USE0 + bank * 4, r32(m, USE0 + bank * 4) | (SGN >> bit));
}

static const Row rows[] = {
    /* 0: one record of spray 1: angle 0x400 (cos 0, sin 0x1000); r = 0x2131: type row0[1] = 3, r & 3 = 1 */
    {.name = "spray 1, one record, type 3, angle 0x400", .sc = {0x00000001, 0, 0x7FFFFFFF, 0xFFFFFFFF, 0, 0}, .nr = 3, .r = {0x0400, 0xAAAA, 0x2131}, .row = 0},
    /* 1: two records: angle 0 then step 0x800; the second is freed (r & 0xF = 2: row0[2] = 6) */
    {.name = "spray 1, two records, the second freed", .sc = {0x00000002, 0, 0x3FFFFFFF, 0xFFFFFFFF, 0, 0}, .nr = 5, .r = {0x0000, 0x0001, 0x0100, 0x0002, 0x0102}, .row = 1},
    /* 2: spray 2 only: angle 0x400 + 0x800 = 0xC00 (cos 0, sin -0x1000); row 1: (i * 3 + 5) % 8, i = 1: 0 */
    {.name = "spray 2 only, type 0, angle 0xC00", .sc = {0x01010000, 0, 0x7FFFFFFF, 0xFFFFFFFF, 0, 0}, .nr = 3, .r = {0x0400, 0x0005, 0x0A01}, .row = 2},
    /* 3: both sprays, the angle chain 0x400 -> +0x1000 -> +0x800 -> 0xC00 */
    {.name = "both sprays, one record each", .sc = {0x01010001, 0, 0x3FFFFFFF, 0xFFFFFFFF, 0, 0}, .nr = 5, .r = {0x0400, 0x0003, 0x0001, 0x0004, 0x0F01}, .row = 3},
    /* 4: the count clamp: 0x11 asks for 17 records; 17 are free but only 16 are taken (every type is 6: freed) */
    {.name = "count1 = 0x11 is 0x10", .sc = {0x00000011, 0, 0x00007FFF, 0xFFFFFFFF, 0, 0}, .nr = 33, .r = {2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2}, .s1_each = 16, .row = 4},
    {.name = "count1 = 0xFF is 0x10", .sc = {0x000000FF, 0, 0x00007FFF, 0xFFFFFFFF, 0, 0}, .nr = 33, .r = {2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2}, .s1_each = 16, .row = 4},
    {.name = "count2 = 0x40 is 0x10", .sc = {0x00400000, 0, 0x00007FFF, 0xFFFFFFFF, 0, 0}, .nr = 33, .r = {2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2}, .s2_each = 16, .row = 5},
    /* 7: nothing free: the angle is drawn, no record */
    {.name = "pool full", .sc = {0x01020304, 0, 0xFFFFFFFF, 0xFFFFFFFF, 0, 0}, .nr = 1, .r = {0x0123}, .row = 6},
    /* 8: one free record (bank 0, the last): taken by the first pass and freed; the second pass finds none and calls no rand() */
    {.name = "one free record, count 2", .sc = {0x00000002, 0, 0xFFFFFFFE, 0xFFFFFFFF, 0, 0}, .nr = 3, .r = {2, 2, 2}, .row = 7},
    /* 9: the first free record is in bank 1 (record 32) */
    {.name = "free record in bank 1", .sc = {0x00000001, 0, 0xFFFFFFFF, 0x7FFFFFFF, 0, 0}, .nr = 3, .r = {2, 2, 2}, .row = 8},
    /* 10: the position at an odd address */
    {.name = "position at an odd address", .sc = {0x00000001, 1, 0x7FFFFFFF, 0xFFFFFFFF, 0, 0}, .nr = 3, .r = {0x0400, 0xAAAA, 0x2131}, .row = 0},
    /* type 5 is the first freed (row0[7] = 5), type 4 the last made (row0[4]): its factor is read past the 4-entry table Stage_pickup_spray_horizontal_speeds, from the first entry of Stage_pickup_spray_vertical_speeds */
    {.name = "type 5 is freed", .sc = {0x00000001, 0, 0x7FFFFFFF, 0xFFFFFFFF, 0, 0}, .nr = 3, .r = {0x0000, 0x0001, 0x0007}, .row = 9},
    {.name = "type 4 is made", .sc = {0x00000001, 0, 0x7FFFFFFF, 0xFFFFFFFF, 0, 0}, .nr = 3, .r = {0x0000, 0x0001, 0x0004}, .row = 10},
    /* 11: pending words already set are kept (ORed) */
    {.name = "pending bits kept", .sc = {0x00000002, 0, 0x3FFFFFFF, 0xFFFFFFFF, 0x00000007, 0}, .nr = 5, .r = {0x0000, 0x0001, 0x0100, 0x0002, 0x0102}, .row = 1},
};
#define NROWS ((int)(sizeof(rows) / sizeof(rows[0])))

/* the table column of the hand-derived values: the sine / cosine of an angle as the test's table gives them */
static s32 tsin(u32 a) {
    return (s32)lround(4096.0 * sin((double)(a & 0xFFF) * 2.0 * M_PI / 4096.0));
}
static s32 tcos(u32 a) {
    return (s32)lround(4096.0 * cos((double)(a & 0xFFF) * 2.0 * M_PI / 4096.0));
}

/* spray 1's made record: by hand from the values of the row (type t, factor, angle, r) */
static void made1(Img *m, u32 ro, u32 posoff, u32 t, u32 r, u32 angle) {
    static const u16 e0[5] = {0x0060, 0x0080, 0x00C0, 0x0100, 0x0140}, f1c[5] = {0x0010, 0x0008, 0xFFF8, 0x0006, 0xFFBA}, f24[5] = {0xFFBA, 0xFFCE, 0xFFCE, 0xFFD8, 0x0000};
    s32 fac = (s32)(s16)f1c[t] + (s32)(r & 3);

    alloc_hdr(m, ro);
    common_start(m, ro, 0x15, 0, 1, posoff);
    w8(m, ro + 0xA, t);
    w32(m, ro + 0x44, K(ENT1 + t * 0x14));
    w16(m, ro + 0x3E, e0[t]);
    w16(m, ro + 0xC, r & 0xFFF);
    w16(m, ro + 0xE, r >> 4);
    w16(m, ro + 0x2C, (u32)(tcos(angle) * fac) >> 12);
    w16(m, ro + 0x2E, f24[t] + (r & 3));
    w16(m, ro + 0x30, (u32)(tsin(angle) * fac) >> 12);
    w16(m, ro + 0x32, 0);
    w16(m, ro + 0x34, 5);
    w16(m, ro + 0x36, 0);
    w32(m, ro + 0x40, 0x02808080u);
    w16(m, ro + 0x1A, 0);
    w16(m, ro + 0x1C, 0);
    w16(m, ro + 0x1E, 0);
    w16(m, ro + 0x22, 0);
    w16(m, ro + 0x24, 0);
    w16(m, ro + 0x26, 0);
    w16(m, ro + 0x18, e0[t]);
    w16(m, ro + 0x20, e0[t]);
    w16(m, ro + 0x28, e0[t]);
}
static void made2(Img *m, u32 ro, u32 posoff, u32 t, u32 r, u32 angle) {
    static const u16 e0[5] = {0x0060, 0x0080, 0x00C0, 0x0100, 0x0140}, f1c[5] = {0x0010, 0x0008, 0xFFF8, 0x0006, 0xFFBA}, f24[5] = {0xFFBA, 0xFFCE, 0xFFCE, 0xFFD8, 0x0000};
    s32 fac = (s32)(s16)f1c[t] + (s32)(r & 3);

    alloc_hdr(m, ro);
    common_start(m, ro, 0x19, 1, 0, posoff);
    w8(m, ro + 0xA, t);
    w32(m, ro + 0x44, K(ENT2));
    w16(m, ro + 0x3E, e0[t]);
    w16(m, ro + 0xC, r & 0xFFF);
    w16(m, ro + 0xE, r >> 4);
    w16(m, ro + 0x2C, (u32)(tcos(angle) * fac) >> 12);
    w16(m, ro + 0x2E, f24[t] + (r & 3));
    w16(m, ro + 0x30, (u32)(tsin(angle) * fac) >> 12);
    w16(m, ro + 0x32, 0);
    w16(m, ro + 0x36, 0);
    w16(m, ro + 0x34, 5);
    w32(m, ro + 0x40, 0x02202020u);
}

/* the complete expected image of literal row x: the start image plus the listed changes */
static void literal(const Row *x, Img *m) {
    u32 po = x->sc.posoff;

    switch (x->row) {
    case 0:
        made1(m, RECO(0), po, 3, 0x2131, 0x400);
        mark_used(m, 0, 0);
        break;
    case 1: /* record 0: type 0, angle 0; record 1: freed (angle 0x800) */
        made1(m, RECO(0), po, 0, 0x0100, 0);
        mark_used(m, 0, 0);
        alloc_hdr(m, RECO(1));
        common_start(m, RECO(1), 0x15, 0, 1, po);
        mark_used(m, 0, 1);
        freed(m, RECO(1), 0, 1);
        break;
    case 2: /* angle 0xC00 */
        made2(m, RECO(0), po, 0, 0x0A01, 0xC00);
        mark_used(m, 0, 0);
        break;
    case 3: /* spray 1 record 0: type 3 (r = 1: row0[1]), angle 0x400; spray 2 record 1: type 0 (row1[1]), angle 0xC00 */
        made1(m, RECO(0), po, 3, 0x0001, 0x400);
        mark_used(m, 0, 0);
        made2(m, RECO(1), po, 0, 0x0F01, 0xC00);
        mark_used(m, 0, 1);
        break;
    case 4: /* 16 records taken from 0 and freed again: records 0..15 */
    case 5: {
        u32 k;

        for (k = 0; k < 16; k++) {
            alloc_hdr(m, RECO(k));
            common_start(m, RECO(k), x->row == 4 ? 0x15 : 0x19, x->row == 4 ? 0 : 1, x->row == 4, po);
            if (x->row == 5)
                w32(m, RECO(k) + 0x44, K(ENT2));
            mark_used(m, 0, k);
            freed(m, RECO(k), 0, k);
        }
        break;
    }
    case 9: /* record 0, type 5: freed */
        alloc_hdr(m, RECO(0));
        common_start(m, RECO(0), 0x15, 0, 1, po);
        mark_used(m, 0, 0);
        freed(m, RECO(0), 0, 0);
        break;
    case 10: /* record 0, type 4, angle 0 */
        made1(m, RECO(0), po, 4, 0x0004, 0);
        mark_used(m, 0, 0);
        break;
    case 6: /* nothing */
        break;
    case 7: /* record 31, freed */
        alloc_hdr(m, RECO(31));
        common_start(m, RECO(31), 0x15, 0, 1, po);
        mark_used(m, 0, 31);
        freed(m, RECO(31), 0, 31);
        break;
    case 8: /* record 32 (bank 1, bit 0), freed */
        alloc_hdr(m, RECO(32));
        common_start(m, RECO(32), 0x15, 0, 1, po);
        mark_used(m, 1, 0);
        freed(m, RECO(32), 1, 0);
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

static u32 st = 0x46B34u;
static u32 rng(void) {
    st ^= st << 13;
    st ^= st >> 17;
    st ^= st << 5;
    return st;
}
static s32 rnd(s32 lo, s32 hi) {
    return lo + (s32)(rng() % (u32)(hi - lo + 1));
}

/* a random scene: random counts, rows, free records, tables and rand values; returns the case */
static void random_scene(Scene *sc) {
    u32 k, n, c1, c2;

    c1 = rng() % 4 == 0 ? (u32)rnd(0, 0x14) : (u32)rnd(0, 6);
    if (rng() % 16 == 0)
        c1 = rng() & 0xFF;
    c2 = rng() % 4 == 0 ? (u32)rnd(0, 0x14) : (u32)rnd(0, 6);
    if (rng() % 16 == 0)
        c2 = rng() & 0xFF;
    sc->arg1 = c1 | ((rng() & 0xFF) << 8) | (c2 << 16) | ((rng() & 0xFF) << 24);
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

    for (j = 0; j < 256; j++)
        for (i = 0; i < 16; i++)
            *at(TAB1 + j * 16 + i) = rng() % 3 ? (u8)(rng() % 5) : (u8)rng();
    for (i = 0; i < 6; i++) {
        st16(TAB_E0 + i * 2, rng());
        st16(TAB_1C + i * 2, rng() % 2 ? (u32)rnd(-0x40, 0x40) : (u32)rng());
        st16(TAB_24 + i * 2, rng());
    }
    for (i = 0; i <= 16; i++)
        st16(TAB_FA + i * 2, rng() % 2 ? (u32)(0x1000 / (i ? i : 1)) : (u32)(rng() & 0xFFFF));
}

void functest_Stage_pickup_spray(void) {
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
            fprintf(stderr, "Stage_pickup_spray test: the flawed model %d was rejected by no row\n", w);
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
            fprintf(stderr, "80046B34 cov %s: %u\n", cov_name[i], cov[i]);
        if (cov[i] > 150)
            seen++;
        else
            fprintf(stderr, "Stage_pickup_spray test: path %s reached only %u times\n", cov_name[i], cov[i]);
    }
    FT_CHECK(seen == NCOV);
    FT_CHECK(ft_gen_hook == NULL);
    memcpy(D_80092348, saved_tab, sizeof(saved_tab));
    put(&saved);
}
