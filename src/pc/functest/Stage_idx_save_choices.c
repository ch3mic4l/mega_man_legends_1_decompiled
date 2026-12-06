/* DATA-OK: test fixtures, not game data. The hex literals are table addresses, record offsets, flag words, choice words and expected values derived by hand from the asm and an independent script. */
/* Equivalence test of `Stage_idx_save_choices` (src/main/game_80037534.c, MATCHING since m7-swfix18): the walk over the 0x800 twelve-byte records at D_8015C006/D_8015C008 that sets or clears the
 * 2-bit choices of the stage's group. The asm is Stage_idx_save_choices.s of the matching build's split. In words:
 *
 *   - Stage_prepare_downtown_city_hall() first (C since m7-userpath3; it does something only in stage 5 and 6, where it calls asm functions, so the test keeps the stage out of {5, 6}).
 *   - grp = the signed byte Stage_choice_group_by_stage[Game_stage]; negative: nothing more happens (D_8015C008's first word is not written).
 *   - the first record's address word D_8015C008[0] = 1 (so the walk's null test passes for record 0); then for each block g = 0, 16, ..., 0x7F0: bits = the word
 *     Stage_choice_words[grp * 0x80 + g / 16]; for the 16 records n = g + s of the block, with o = n * 12: obj = the word at D_8015C008 + o; obj == 0 ends the whole function
 *     at once (return: the block's bits are NOT stored, the first word stays 1); the record 0 changes nothing (its 2 bits keep their value); else w = the word at the address
 *     (the word at obj + 0x18) & 0xFFFFFF (the PC adds the KSEG0 bit: the high byte of the stored word does not matter): w & 0xF0000000 == 0 sets the choice (bits 2s, 2s + 1)
 *     to 3; else the record's halfword at D_8015C006 + o with (& 0xFFF) == 0 clears the choice; else nothing. After the block the bits word is stored.
 *   - after the last block the first record's word is 0.
 *
 * What the memory is: the windows below in `ps1ram` (Game_stage, the 0x40-byte table, the four groups, the 0x6000 bytes of records, eight objects of 0x40 bytes, sixteen
 * flag words); the function must change nothing else (the whole image is compared after every run). Expectations: (1) literal rows (complete images: the pre-image,
 * the row's changes to it, the wanted changes: a negative group, the full walk with every kind of record, each early stop (at record 0, inside a block, at a block's first
 * record, at the last record), a block boundary, the 0xFFF and 0xF0000000 masks at their edges, the high byte of the stored address); (2) `model()`, the asm with its
 * registers, on the same image; the C and the model must agree on seeded random scenes (an early stop in 1 of 3, every kind of flag word, h6 and stored address; the
 * counters assert that every path is reached at least 150 times). The collateral-store control applies a stray store to every window. Five flawed models (the first record
 * not skipped, the 0xFFF mask 0xFFFF, the top-nibble test on the wrong nibble, the bits stored on an early stop, the first word not set to 1) must each make the literal
 * rows fail. What no scene can show: stage 5 and 6 (Stage_prepare_downtown_city_hall calls asm functions there) and a stored address outside the RAM (the asm would read elsewhere). */
#include "functest.h"

#include "common.h"
#include "memmap.h"
#include "ps1ptr.h"
#include "runtime.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void Stage_idx_save_choices(void);

#define SGN (1u << 31) /* KSEG0 base: the address is set by the sign bit, no literal 0x80... in this file */
#define K(x) (SGN + (x))

#define STAGE 0x000C1B60u /* Game_stage */
#define TABLE 0x00089F04u /* Stage_choice_group_by_stage */
#define NTAB 0x40u
#define GROUPS 0x000BD3B8u /* Stage_choice_words: 4 groups of 0x80 words */
#define NGRP 4u
#define RECS 0x0015C000u /* D_8015C008 - 8 */
#define NREC 0x800u
#define OBJS 0x00170000u
#define OBJSZ 0x40u
#define NOBJ 8u
#define FLAGS 0x00180000u
#define NFLAG 16u

enum { S_STAGE, S_TABLE, S_GROUPS, S_RECS, S_OBJS, S_FLAGS, NSEG };
static const struct {
    u32 base, len;
} seg[NSEG] = {
    {STAGE, 0x10u}, {TABLE, NTAB}, {GROUPS, NGRP * 0x200u}, {RECS, NREC * 12u}, {OBJS, NOBJ * OBJSZ}, {FLAGS, NFLAG * 4u},
};
#define IMG_LEN (0x10u + NTAB + NGRP * 0x200u + NREC * 12u + NOBJ * OBJSZ + NFLAG * 4u)

typedef struct {
    u8 b[IMG_LEN];
} Img;

static u8 *ip(Img *m, u32 phys, u32 len) {
    u32 s, off = 0;

    for (s = 0; s < NSEG; s++) {
        if (phys >= seg[s].base && phys + len <= seg[s].base + seg[s].len)
            return m->b + off + (phys - seg[s].base);
        off += seg[s].len;
    }
    fprintf(stderr, "Stage_idx_save_choices test: 0x%X..+%u is outside the windows\n", phys, len);
    functest_check(0, "address inside the windows", __FILE__, __LINE__);
    return m->b;
}
static void take(Img *m) {
    u32 s, off = 0;

    for (s = 0; s < NSEG; s++) {
        memcpy(m->b + off, ps1ram + seg[s].base, seg[s].len);
        off += seg[s].len;
    }
}
static void put(const Img *m) {
    u32 s, off = 0;

    for (s = 0; s < NSEG; s++) {
        memcpy(ps1ram + seg[s].base, m->b + off, seg[s].len);
        off += seg[s].len;
    }
}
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
    return NULL;
}

/* a read that does not complain outside the windows: the flawed models read where the asm does not (0 there) */
static u32 rd32s(Img *m, u32 phys) {
    u32 s, off = 0, v = 0;

    for (s = 0; s < NSEG; s++) {
        if (phys >= seg[s].base && phys + 4 <= seg[s].base + seg[s].len) {
            memcpy(&v, m->b + off + (phys - seg[s].base), 4);
            return v;
        }
        off += seg[s].len;
    }
    return 0;
}
static u32 rd32(Img *m, u32 phys) {
    u32 v;

    memcpy(&v, ip(m, phys, 4), 4);
    return v;
}
static void wr32(Img *m, u32 phys, u32 v) {
    memcpy(ip(m, phys, 4), &v, 4);
}
static u32 rd16(Img *m, u32 phys) {
    u16 v;

    memcpy(&v, ip(m, phys, 2), 2);
    return v;
}
static void wr16(Img *m, u32 phys, u32 v) {
    u16 h = (u16)v;

    memcpy(ip(m, phys, 2), &h, 2);
}

enum { C_NEG, C_FULL, C_STOPMID, C_STOPFIRST, C_STOPLAST, C_SET, C_CLEAR, C_KEEP, C_HIA0, C_HI00, C_GRP1, C_GRP3, C_H1000, C_NULL0, NCOV };
static const char *const cov_name[NCOV] = {"negGroup", "fullWalk", "stopMidBlock", "stopBlockFirst", "stopLast", "set", "clear", "keep", "storedHighA0", "storedHigh00", "group1", "group3", "clearByHighH6",
                                           "record0Null"};
static unsigned cov[NCOV];
/* the model-only controls: 1 the first record is not skipped, 2 the halfword mask is 0xFFFF, 3 the top-nibble test looks at 0x0F000000, 4 the bits are stored on an early stop,
 * 5 the first record's word is not set to 1 */
static int flaw;

/* the asm with its registers, on the image */
static void model(Img *m) {
    s32 v1, t1, t0, a3;
    u32 a2;
    u32 v0;
    s32 stage = (s8)*ip(m, STAGE, 1);

    /* Stage_prepare_downtown_city_hall: nothing in the stages the test uses */
    v1 = (s8)*ip(m, TABLE + (u32)stage, 1);
    if (v1 < 0) {
        cov[C_NEG]++;
        return;
    }
    if (flaw != 5)
        wr32(m, RECS + 8, 1);
    for (t1 = 0; t1 < 0x800; t1 += 16) {
        u32 woff = GROUPS + ((u32)v1 << 9) + (u32)(t1 >> 4) * 4;

        a2 = rd32(m, woff);
        a3 = 0;
        for (t0 = 0; t0 < 16; t0++, a3 += 2) {
            s32 a0 = t1 + t0;
            u32 o = (u32)a0 * 12u;

            v0 = rd32(m, RECS + o + 8);
            if (v0 == 0) {
                if (flaw == 4)
                    wr32(m, woff, a2);
                cov[t0 == 0 ? C_STOPFIRST : (a0 == 0x7FF ? C_STOPLAST : C_STOPMID)]++;
                return;
            }
            if (a0 != 0 || flaw == 1) {
                u32 p = rd32s(m, (v0 & 0x1FFFFFu) + 0x18);
                u32 w = rd32s(m, p & 0x1FFFFFu);
                u32 top = flaw == 3 ? (w & 0x0F000000u) : (w & 0xF0000000u);

                if (top == 0) {
                    a2 |= 3u << a3;
                    cov[C_SET]++;
                } else if (((flaw == 2 ? 0xFFFFu : 0xFFFu) & rd16(m, RECS + o + 6)) == 0) {
                    a2 &= ~(3u << a3);
                    cov[C_CLEAR]++;
                    if (rd16(m, RECS + o + 6) != 0)
                        cov[C_H1000]++;
                } else {
                    cov[C_KEEP]++;
                }
            }
        }
        wr32(m, woff, a2);
    }
    wr32(m, RECS + 8, 0);
    cov[C_FULL]++;
}

/* ---- the scenes ---- */
/* the eight objects: o_i = OBJS + i * OBJSZ with the stored address at +0x18, f_i = FLAGS + i * 4 the flag word it names (low 24 bits) */
static const u32 flagdef[8] = {0xE123456Fu, 0x00ABCDEFu, SGN, 0xF0000000u, 0x0FFFFFFFu, 0x10000000u, 0xE123456Fu, 0xE123456Fu};
static const u32 storedhi[8] = {SGN, SGN, SGN, SGN, SGN, SGN, 0xA0000000u, 0u}; /* the high byte of the stored address: KSEG0, KSEG0.., KSEG1 alias for 6, none for 7 */
#define BASEW 0xE4E4E4E4u /* a block word of the default image: the choices 0, 1, 2, 3, 0, 1, ... */

static void put_object(Img *m, u32 i, u32 flagword, u32 hi) {
    u32 o = OBJS + i * OBJSZ, f = FLAGS + i * 4;

    wr32(m, f, flagword);
    wr32(m, o + 0x18, hi | f);
}
static u32 objaddr(u32 i) {
    return K(OBJS + i * OBJSZ);
}
static void default_img(Img *m, s32 stage, s32 grp) {
    u32 i, g;

    memset(m->b, 0, sizeof(m->b));
    *ip(m, STAGE, 1) = (u8)stage;
    for (i = 0; i < NTAB; i++)
        *ip(m, TABLE + i, 1) = (u8)(i == (u32)stage ? grp : 2);
    for (g = 0; g < NGRP * 0x80; g++)
        wr32(m, GROUPS + g * 4, BASEW ^ (g * 0x01010101u));
    for (i = 0; i < 8; i++)
        put_object(m, i, flagdef[i], storedhi[i]);
    for (i = 0; i < NREC; i++) {
        wr32(m, RECS + i * 12 + 8, objaddr(0));
        wr16(m, RECS + i * 12 + 6, 0x0123);
        wr16(m, RECS + i * 12 + 2, 0x5000u + i); /* a halfword the function must leave alone */
        wr16(m, RECS + i * 12 + 4, 0xA000u + i);
    }
}

typedef struct {
    u32 rec;     /* the record */
    s32 obj;     /* its object 0..7, -1 = a null address word */
    u32 h6;      /* its halfword at +6 */
} Rec;
typedef struct {
    u32 addr, val; /* a wanted word of the image */
} Chg;
enum { F_UNCHANGED = -1, F_ZERO = 0, F_ONE = 1 }; /* the first record's address word after the run */
typedef struct {
    const char *name;
    s32 stage, grp;
    Rec r[3];
    int nr;
    Chg w[2];
    int nw;
    s32 first;
} Row;

#define RC(RN, ON, HN) {.rec = (RN), .obj = (ON), .h6 = (HN)}
#define GW(G, B) (GROUPS + ((G) * 0x80u + (B)) * 4u) /* the group word of a block */
/* the wanted block words below were made by an independent script (not the test's model) from the block word BASEW ^ (index * 0x01010101), index = group * 0x80 + block */
static const Row rows[] = {
    {.name = "a negative group: nothing changes, not even the first word", .stage = 3, .grp = -1, .nr = 0, .nw = 0, .first = F_UNCHANGED},
    {.name = "a negative group -128", .stage = 4, .grp = -128, .nr = 0, .nw = 0, .first = F_UNCHANGED},
    {.name = "the full walk, every record a keep record (object 0, h6 0x123): no block word changes, the first word ends 0", .stage = 3, .grp = 0, .nr = 0, .nw = 0, .first = F_ZERO},
    {.name = "group 1 (stage 7), only keep records", .stage = 7, .grp = 1, .nr = 0, .nw = 0, .first = F_ZERO},
    {.name = "record 1 is a set record (flag word with an empty top nibble): choice 1 of block 0 becomes 3", .stage = 3, .grp = 0, .nr = 1, .r = {RC(1, 1, 0x0123)}, .nw = 1,
     .w = {{GW(0, 0), 0xE4E4E4ECu}}, .first = F_ZERO},
    {.name = "record 0 is the first word's record: its object and halfword do not matter (the word is 1 while the walk runs)", .stage = 3, .grp = 0, .nr = 1, .r = {RC(0, 1, 0x0000)},
     .nw = 0, .first = F_ZERO},
    {.name = "record 0's address word is 0 before the call: the function stores 1 first, the walk runs", .stage = 3, .grp = 0, .nr = 1, .r = {RC(0, -1, 0x0123)}, .nw = 0, .first = F_ZERO},
    {.name = "record 2 clears choice 2 (h6 = 0, flag word with a top nibble)", .stage = 3, .grp = 0, .nr = 1, .r = {RC(2, 0, 0x0000)}, .nw = 1, .w = {{GW(0, 0), 0xE4E4E4C4u}},
     .first = F_ZERO},
    {.name = "h6 = 0x1000 clears too (the mask is 0xFFF): record 17, choice 1 of block 1", .stage = 3, .grp = 0, .nr = 1, .r = {RC(17, 0, 0x1000)}, .nw = 1, .w = {{GW(0, 1), 0xE5E5E5E1u}},
     .first = F_ZERO},
    {.name = "h6 = 0x8000 clears (bit 15 is outside the mask)", .stage = 3, .grp = 0, .nr = 1, .r = {RC(2, 0, 0x8000)}, .nw = 1, .w = {{GW(0, 0), 0xE4E4E4C4u}}, .first = F_ZERO},
    {.name = "h6 = 0xF000 clears", .stage = 3, .grp = 0, .nr = 1, .r = {RC(2, 0, 0xF000)}, .nw = 1, .w = {{GW(0, 0), 0xE4E4E4C4u}}, .first = F_ZERO},
    {.name = "h6 = 0x0FFF keeps", .stage = 3, .grp = 0, .nr = 1, .r = {RC(2, 0, 0x0FFF)}, .nw = 0, .first = F_ZERO},
    {.name = "h6 = 0x0001 keeps", .stage = 3, .grp = 0, .nr = 1, .r = {RC(2, 0, 0x0001)}, .nw = 0, .first = F_ZERO},
    {.name = "object 4 (flag word 0x0FFFFFFF: the nibble below the top one is set, the top is empty) sets", .stage = 3, .grp = 0, .nr = 1, .r = {RC(1, 4, 0x0123)}, .nw = 1,
     .w = {{GW(0, 0), 0xE4E4E4ECu}}, .first = F_ZERO},
    {.name = "objects 2, 3, 5 (top nibble 8, F, 1) keep", .stage = 3, .grp = 0, .nr = 3, .r = {RC(1, 2, 0x0123), RC(2, 3, 0x0123), RC(3, 5, 0x0123)}, .nw = 0, .first = F_ZERO},
    {.name = "objects 6 and 7 (stored high byte 0xA0 and none) are read through the low 24 bits: they clear choices 1 and 2", .stage = 3, .grp = 0, .nr = 2,
     .r = {RC(1, 6, 0x0000), RC(2, 7, 0x0000)}, .nw = 1, .w = {{GW(0, 0), 0xE4E4E4C0u}}, .first = F_ZERO},
    {.name = "a null record 5 stops inside block 0: record 1's set is not stored, the first word stays 1", .stage = 3, .grp = 0, .nr = 2, .r = {RC(1, 1, 0x0123), RC(5, -1, 0x0123)},
     .nw = 0, .first = F_ONE},
    {.name = "a null record 16 (the first of block 1): block 0 is stored (record 1 sets), block 1 is not", .stage = 3, .grp = 0, .nr = 2, .r = {RC(1, 1, 0x0123), RC(16, -1, 0x0123)},
     .nw = 1, .w = {{GW(0, 0), 0xE4E4E4ECu}}, .first = F_ONE},
    {.name = "a null record 0x7FF: the last block is not stored (its record 0x7F1 sets)", .stage = 3, .grp = 0, .nr = 2, .r = {RC(0x7F1, 1, 0x0123), RC(0x7FF, -1, 0x0123)}, .nw = 0,
     .first = F_ONE},
    {.name = "record 0x7F1 sets in the last block of group 2 on a full walk", .stage = 3, .grp = 2, .nr = 1, .r = {RC(0x7F1, 1, 0x0123)}, .nw = 1, .w = {{GW(2, 0x7F), 0x6464649Fu}},
     .first = F_ZERO},
    {.name = "group 3: records 15 and 31 set choice 15 of blocks 0 and 1", .stage = 9, .grp = 3, .nr = 2, .r = {RC(15, 1, 0x0123), RC(31, 1, 0x0123)}, .nw = 2,
     .w = {{GW(3, 0), 0xE5656564u}, {GW(3, 1), 0xE6666665u}}, .first = F_ZERO},
};
#define NROWS ((int)(sizeof(rows) / sizeof(rows[0])))

static unsigned chain_fails, fx_fail;
static int chain_quiet;
#define RK(c)                                                                                                                                                 \
    do {                                                                                                                                                      \
        int rk_ok_ = (c) != 0;                                                                                                                                \
        if (!rk_ok_)                                                                                                                                          \
            chain_fails++;                                                                                                                                    \
        if (!chain_quiet)                                                                                                                                     \
            functest_check(rk_ok_, #c, __FILE__, __LINE__);                                                                                                   \
    } while (0)

/* the C on the image: put, run, take */
static void run_c(Img *m) {
    put(m);
    Stage_idx_save_choices();
    take(m);
}

static void row_img(const Row *x, Img *pre, Img *want) {
    int i;

    default_img(pre, x->stage, x->grp);
    for (i = 0; i < x->nr; i++) {
        wr32(pre, RECS + x->r[i].rec * 12 + 8, x->r[i].obj < 0 ? 0u : objaddr((u32)x->r[i].obj));
        wr16(pre, RECS + x->r[i].rec * 12 + 6, x->r[i].h6);
    }
    *want = *pre;
    for (i = 0; i < x->nw; i++)
        wr32(want, x->w[i].addr, x->w[i].val);
    if (x->first != F_UNCHANGED)
        wr32(want, RECS + 8, (u32)x->first);
}

static int row_run(const Row *x) {
    Img pre, want, mi, ci, bad;
    const char *d;
    u32 s, off;
    int ok = 1;

    row_img(x, &pre, &want);
    mi = pre;
    model(&mi);
    ci = pre;
    run_c(&ci);
    d = same(&mi, &want);
    if (d != NULL) {
        if (!chain_quiet)
            fprintf(stderr, "%s: model differs from the literal row: %s\n", x->name, d);
        ok = 0;
    }
    RK(d == NULL);
    d = same(&ci, &want);
    if (d != NULL) {
        if (!chain_quiet)
            fprintf(stderr, "%s: the C differs from the literal row: %s\n", x->name, d);
        ok = 0;
    }
    RK(d == NULL);
    RK(same(&mi, &ci) == NULL);
    /* the collateral-store control: one stray byte in every window must show in the comparison */
    for (s = 0, off = 0; s < NSEG; s++) {
        bad = ci;
        bad.b[off + seg[s].len / 2] ^= 0x5A;
        RK(same(&bad, &want) != NULL);
        off += seg[s].len;
    }
    return ok;
}

static u32 st = 0x3B140ACEu;
static u32 rng(void) {
    st ^= st << 13;
    st ^= st >> 17;
    st ^= st << 5;
    return st;
}
static u32 rnd(u32 n) {
    return rng() % n;
}

static const u32 flagpool[] = {0x00000000u, 0x00ABCDEFu, 0x0FFFFFFFu, 0x10000000u, SGN, 0xF0000000u, 0xE123456Fu, 0x7FFFFFFFu, 0x40000000u, 0x20000001u};
static const u32 h6pool[] = {0x0000u, 0x0001u, 0x0123u, 0x0FFFu, 0x1000u, 0x8000u, 0xF000u, 0xFFFFu, 0x0800u, 0xF001u};
static const u32 hipool[] = {SGN, SGN, 0xA0000000u, 0u, (SGN + 0x01000000u), 0x7F000000u};

static void random_scene(Img *m) {
    s32 stage, grp;
    u32 i, k, nulls;

    do {
        stage = (s32)rnd(NTAB);
    } while (stage == 5 || stage == 6);
    switch (rnd(8)) {
    case 0:
        grp = -1 - (s32)rnd(100);
        break;
    default:
        grp = (s32)rnd(NGRP);
        break;
    }
    default_img(m, stage, grp);
    for (i = 0; i < 8; i++) {
        u32 hi = hipool[rnd(6)];

        put_object(m, i, flagpool[rnd(10)], hi);
        if (hi == 0xA0000000u)
            cov[C_HIA0]++;
        if (hi == 0u)
            cov[C_HI00]++;
    }
    for (i = 0; i < NREC; i++) {
        wr32(m, RECS + i * 12 + 8, objaddr(rnd(8)));
        wr16(m, RECS + i * 12 + 6, h6pool[rnd(10)]);
    }
    for (i = 0; i < NGRP * 0x80; i++)
        wr32(m, GROUPS + i * 4, rng());
    if (rnd(4) == 0) {
        wr32(m, RECS + 8, 0); /* the first word null before the call */
        cov[C_NULL0]++;
    }
    if (rnd(3) == 0) {
        nulls = 1 + rnd(2);
        for (i = 0; i < nulls; i++) {
            switch (rnd(4)) {
            case 0:
                k = (1 + rnd(0x7F)) * 16; /* a block's first record */
                break;
            case 1:
                k = 0x7FF;
                break;
            default:
                k = 1 + rnd(0x7FE);
                break;
            }
            wr32(m, RECS + k * 12 + 8, 0);
        }
    }
    if (grp == 1)
        cov[C_GRP1]++;
    if (grp == 3)
        cov[C_GRP3]++;
}

void functest_Stage_idx_save_choices(void) {
    static Img save;
    int i, w, seen;

    take(&save);
    for (i = 0; i < NROWS; i++)
        if (!row_run(&rows[i]))
            fx_fail++;
    FT_CHECK(fx_fail == 0);
    for (w = 1; w <= 5; w++) {
        unsigned rejected = 0;

        for (i = 0; i < NROWS; i++) {
            Img pre, want, mi;

            row_img(&rows[i], &pre, &want);
            mi = pre;
            flaw = w;
            model(&mi);
            flaw = 0;
            rejected += same(&mi, &want) != NULL;
        }
        FT_CHECK(rejected >= 1);
    }
    memset(cov, 0, sizeof(cov));
    for (i = 0; i < 20000; i++) {
        static Img pre, mi, ci;

        random_scene(&pre);
        mi = pre;
        model(&mi);
        ci = pre;
        run_c(&ci);
        if (same(&mi, &ci) != NULL)
            fprintf(stderr, "random scene %d: the model and the C differ: %s\n", i, same(&mi, &ci));
        FT_CHECK(same(&mi, &ci) == NULL);
    }
    seen = 0;
    for (i = 0; i < NCOV; i++) {
        if (getenv("FT_COUNTS") != NULL)
            fprintf(stderr, "8003B140 cov %s: %u\n", cov_name[i], cov[i]);
        if (cov[i] > 150)
            seen++;
        else
            fprintf(stderr, "Stage_idx_save_choices test: path %s reached only %u times\n", cov_name[i], cov[i]);
    }
    FT_CHECK(seen == NCOV);
    put(&save);
}
