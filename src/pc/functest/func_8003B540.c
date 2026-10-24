/* DATA-OK: test fixtures, not game data. The hex literals are table addresses, record numbers and bit patterns derived by hand from the asm of the original. */
/* Equivalence test of `func_8003B540` (MATCHING since m7-farmperm3) (src/main/game_80037534.c): sets the 2-bit choice of the stage window record `rec` in the stage's group of choices. The asm is
 * func_8003B540.s of the matching build's split. In words:
 *
 *   - rec < 0: return -1 at once (nothing read, nothing written);
 *   - g = the signed byte D_80089F04[stage]; g < 0: return -1;
 *   - the word at D_800BD3B8 + g * 0x200 + (rec >> 4) * 4 becomes (word & ~(3 << sh)) | (state << sh) with sh = (rec & 15) * 2 (the state is NOT masked: a state above 3 reaches the
 *     neighbouring pairs, and a negative one sets every bit from sh up; 32-bit shifts), and the function returns 1.
 *
 * What the memory is: the windows below in `ps1ram` (the 0x40-byte table and the four groups of 0x200 bytes), with a guard band of 0x100 bytes either side; the function must change
 * nothing but the one word (the whole image is compared after every call). Expectations: (1) literal rows (complete expected words: the first and last pair of a word, the first and
 * last word of a group, the last group, a state of 0..3 over every old value, a state above 3, a negative state, a negative group byte, the rec = -1 edge); (2) `model()`, the asm with its
 * registers, on seeded random scenes (the counters assert that every path is reached at least 100 times). Three flawed models (the shift not doubled, the state masked to 2 bits, the group
 * byte taken unsigned) must each make the literal rows fail. What no scene can show: a record number above 0x7FF (the word leaves its group; the game never passes one) or a stage above 0x3F. */
#include "functest.h"

#include "common.h"
#include "memmap.h"
#include "ps1ptr.h"
#include "runtime.h"

#include <string.h>

s32 func_8003B540(s32 stage, s32 rec, s32 state);

#define TABLE 0x00089F04u /* D_80089F04 */
#define NTAB 0x40u
#define GROUPS 0x000BD3B8u /* D_800BD3B8: 4 groups of 0x80 words */
#define GRPSZ 0x200u
#define NGRP 4u
#define GUARD 0x100u

typedef struct {
    u8 tab[NTAB + 2 * GUARD];
    u8 grp[NGRP * GRPSZ + 2 * GUARD];
} Img;

static void take(Img *m) {
    memcpy(m->tab, ps1ram + TABLE - GUARD, sizeof m->tab);
    memcpy(m->grp, ps1ram + GROUPS - GUARD, sizeof m->grp);
}
static void put(const Img *m) {
    memcpy(ps1ram + TABLE - GUARD, m->tab, sizeof m->tab);
    memcpy(ps1ram + GROUPS - GUARD, m->grp, sizeof m->grp);
}

enum { FLAW_NONE, FLAW_SHIFT, FLAW_MASK, FLAW_UNSIGNED };

/* the asm with its registers; returns the result, edits the image */
static s32 model(Img *m, s32 stage, s32 rec, s32 state, int flaw) {
    s32 a0 = stage, a1 = rec, a2 = state;
    s32 g;
    u32 word, sh, mask;
    u8 *p;

    if (a1 < 0)
        return -1;
    g = (flaw == FLAW_UNSIGNED) ? (s32)m->tab[GUARD + a0] : (s32)(s8)m->tab[GUARD + a0];
    if (g < 0)
        return -1;
    if (g >= (s32)NGRP)
        return 99; /* only the unsigned flaw gets here: outside the window */
    p = m->grp + GUARD + (u32)g * GRPSZ + (u32)(a1 >> 4) * 4;
    memcpy(&word, p, 4);
    sh = (u32)(a1 & 0xF) * (flaw == FLAW_SHIFT ? 1 : 2);
    mask = ~(3u << sh);
    if (flaw == FLAW_MASK)
        a2 &= 3;
    word = (word & mask) | ((u32)a2 << sh);
    memcpy(p, &word, 4);
    return 1;
}

static u32 rng_state = 0x3B540u;
static u32 rng(void) {
    rng_state = rng_state * 1664525u + 1013904223u;
    return rng_state >> 8;
}

static int run_ok(const Img *pre, s32 stage, s32 rec, s32 state, s32 want_ret, const Img *want, const char *what) {
    Img got;
    s32 r;

    put(pre);
    r = func_8003B540(stage, rec, state);
    take(&got);
    if (r != want_ret || memcmp(&got, want, sizeof got) != 0) {
        functest_check(0, what, __FILE__, __LINE__);
        return 0;
    }
    return 1;
}

static u32 rd(const Img *m, u32 g, u32 w) {
    u32 v;

    memcpy(&v, m->grp + GUARD + g * GRPSZ + w * 4, 4);
    return v;
}
static void wr(Img *m, u32 g, u32 w, u32 v) {
    memcpy(m->grp + GUARD + g * GRPSZ + w * 4, &v, 4);
}

static void base_image(Img *m) {
    u32 i;

    memset(m, 0xA5, sizeof *m);
    for (i = 0; i < NTAB; i++)
        m->tab[GUARD + i] = (u8)(i & 3); /* stage s: group s & 3 */
    m->tab[GUARD + 0x10] = 0xFF; /* a negative group byte */
    m->tab[GUARD + 0x11] = 0x80;
    for (i = 0; i < NGRP * GRPSZ / 4; i++)
        wr(m, i / 0x80, i % 0x80, 0x12345678u * (i + 1));
}

/* the literal rows: complete expected results derived by hand */
static int rows(void) {
    Img pre, want;
    int ok = 1;
    u32 old, s;

    base_image(&pre);
    /* stage 1 = group 1, rec 0, state 3 on the word 0x12345678 * 0x81: pair 0 */
    old = rd(&pre, 1, 0);
    want = pre;
    wr(&want, 1, 0, (old & ~3u) | 3u);
    ok &= run_ok(&pre, 1, 0, 3, 1, &want, "rec 0 state 3: pair 0 of word 0 of the group");
    /* the last pair of the first word: rec 15 */
    want = pre;
    wr(&want, 1, 0, (old & 0x3FFFFFFFu) | (2u << 30));
    ok &= run_ok(&pre, 1, 15, 2, 1, &want, "rec 15 state 2: pair 15 of word 0");
    /* rec 16: word 1 pair 0; rec 0x7FF: word 0x7F pair 15 of the group */
    old = rd(&pre, 1, 1);
    want = pre;
    wr(&want, 1, 1, old & ~3u);
    ok &= run_ok(&pre, 1, 16, 0, 1, &want, "rec 16 state 0 clears pair 0 of word 1");
    old = rd(&pre, 1, 0x7F);
    want = pre;
    wr(&want, 1, 0x7F, (old & 0x3FFFFFFFu) | (1u << 30));
    ok &= run_ok(&pre, 1, 0x7FF, 1, 1, &want, "rec 0x7FF state 1: the last pair of the group");
    /* the last group (stage 3), pair 5 of word 2: rec 0x25 */
    old = rd(&pre, 3, 2);
    want = pre;
    wr(&want, 3, 2, (old & ~(3u << 10)) | (1u << 10));
    ok &= run_ok(&pre, 3, 0x25, 1, 1, &want, "group 3: rec 0x25 state 1 -> bits 10, 11");
    /* the first group (stage 0 and stage 4 share it) */
    old = rd(&pre, 0, 0);
    want = pre;
    wr(&want, 0, 0, (old & ~(3u << 2)) | (3u << 2));
    ok &= run_ok(&pre, 4, 1, 3, 1, &want, "stage 4 -> group 0: rec 1 state 3");
    /* a state above 3 and a negative state are not masked */
    old = rd(&pre, 2, 0);
    want = pre;
    wr(&want, 2, 0, (old & ~3u) | 4u);
    ok &= run_ok(&pre, 2, 0, 4, 1, &want, "state 4 sets bit 2 of the word");
    old = rd(&pre, 2, 0);
    want = pre;
    wr(&want, 2, 0, (old & ~(3u << 4)) | (7u << 4));
    ok &= run_ok(&pre, 2, 2, 7, 1, &want, "state 7 reaches the pair above");
    want = pre;
    wr(&want, 2, 0, (old & ~(3u << 6)) | (0xFFFFFFFFu << 6));
    ok &= run_ok(&pre, 2, 3, -1, 1, &want, "state -1 sets every bit from the pair up");
    /* every old value of a pair over every state 0..3 (pair 7 of word 3, group 2) */
    for (s = 0; s < 16; s++) {
        Img p2 = pre, w2 = pre;
        u32 ow = (rd(&pre, 2, 3) & ~(3u << 14)) | ((s & 3) << 14);

        wr(&p2, 2, 3, ow);
        wr(&w2, 2, 3, (ow & ~(3u << 14)) | ((s >> 2) << 14));
        ok &= run_ok(&p2, 2, 0x37, (s32)(s >> 2), 1, &w2, "every old pair value over every state");
    }
    /* negative group byte, negative rec: -1 and nothing written */
    ok &= run_ok(&pre, 0x10, 5, 1, -1, &pre, "group byte 0xFF: -1, nothing written");
    ok &= run_ok(&pre, 0x11, 5, 1, -1, &pre, "group byte 0x80: -1, nothing written");
    ok &= run_ok(&pre, 1, -1, 1, -1, &pre, "rec -1: -1, nothing written");
    ok &= run_ok(&pre, 1, (s32)(1u << 31), 1, -1, &pre, "rec INT_MIN: -1, nothing written");

    return ok;
}

/* a flawed model must disagree with the literal expectations of the rows above somewhere: 1 when it does */
static int flaw_caught(int flaw) {
    Img pre, m, w;
    s32 r;
    int bad = 0;

    base_image(&pre);
    m = pre; /* the shift not doubled: rec 15 state 2 */
    r = model(&m, 1, 15, 2, flaw);
    w = pre;
    wr(&w, 1, 0, (rd(&pre, 1, 0) & 0x3FFFFFFFu) | (2u << 30));
    bad |= (r != 1 || memcmp(&m, &w, sizeof m) != 0);
    m = pre; /* the state unmasked: state 4 reaches bit 2 of a word whose bit 2 is clear */
    r = model(&m, 2, 0, 4, flaw);
    w = pre;
    wr(&w, 2, 0, (rd(&pre, 2, 0) & ~3u) | 4u);
    bad |= (r != 1 || memcmp(&m, &w, sizeof m) != 0);
    m = pre; /* a negative group byte */
    r = model(&m, 0x10, 5, 1, flaw);
    bad |= (r != -1);
    return bad;
}

static void random_scenes(void) {
    u32 n, hit_neg = 0, hit_state_hi = 0, hit_last = 0, hit_ok = 0;

    for (n = 0; n < 3000; n++) {
        Img pre, want, got;
        s32 stage = (s32)(rng() & 0x3F), rec, state, r, wr_ret;
        u32 i;

        for (i = 0; i < sizeof pre; i++)
            ((u8 *)&pre)[i] = (u8)rng();
        if (rng() % 5 == 0)
            pre.tab[GUARD + stage] |= 0x80;
        else
            pre.tab[GUARD + stage] &= 3;
        switch (rng() % 6) {
        case 0:
            rec = -(s32)(rng() & 0xFF) - 1;
            break;
        case 1:
            rec = 0x7FF - (s32)(rng() & 0xF);
            break;
        default:
            rec = (s32)(rng() & 0x7FF);
            break;
        }
        switch (rng() % 4) {
        case 0:
            state = (s32)(rng() & 3);
            break;
        case 1:
            state = (s32)(rng() & 0xFF);
            break;
        case 2:
            state = -(s32)(rng() & 0xFF);
            break;
        default:
            state = (s32)rng();
            break;
        }
        want = pre;
        wr_ret = model(&want, stage, rec, state, FLAW_NONE);
        put(&pre);
        r = func_8003B540(stage, rec, state);
        take(&got);
        FT_CHECK(r == wr_ret);
        FT_CHECK(memcmp(&got, &want, sizeof got) == 0);
        if (rec < 0)
            hit_neg++;
        else if (wr_ret == 1) {
            hit_ok++;
            if (state > 3 || state < 0)
                hit_state_hi++;
            if (rec >= 0x7F0)
                hit_last++;
        }
    }
    FT_CHECK(hit_neg >= 100);
    FT_CHECK(hit_ok >= 1000);
    FT_CHECK(hit_state_hi >= 500);
    FT_CHECK(hit_last >= 100);
}

void functest_func_8003B540(void) {
    Img saved;
    int flaw;

    take(&saved);
    FT_CHECK(rows());
    FT_CHECK(!flaw_caught(FLAW_NONE));
    for (flaw = FLAW_SHIFT; flaw <= FLAW_UNSIGNED; flaw++)
        FT_CHECK(flaw_caught(flaw));
    random_scenes();
    put(&saved);
}
