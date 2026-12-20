/* DATA-OK: test fixtures, not game data. The hex literals are hand-derived record offsets, flag numbers, in-use words and expected bytes of the truth table
 * (written from the asm's description, no bytes read from the disc or the EXE). */
/* Equivalence test of the MATCHING `Pool_apply_flags` (src/main/game_8002E3D0.c): applies arg1 to the actor pools picked by the mask arg0. Title, stage and
 * boot rungs (called as Pool_apply_flags(0x56, 5), (0x56, 0x80), (0x200, 0x80), (2, 0x80), (0x3FE, 0x80)). Its callees run for real: Contact_clear_carry_links (the holders'
 * reference clear, tested by Contact_clear_carry_links.c), Pool_defer_class20_free / Pool_defer_class40_free / Pool_defer_class60_free / Pool_defer_child_effect_free / Pool_release_small_effect / Pool_defer_classC0_free / Pool_defer_classE0_free
 * (the pool frees, each with its own test), Pool_apply_hold_flags (plain C). The expectation comes from the original asm of Pool_apply_flags (Pool_apply_flags.s of the
 * matching build's split), read instruction by instruction:
 *
 *   - the prologue keeps s7 = mask (arg0) and s3 = flags (arg1); each pool block is entered when its bit of the mask is set; the blocks run in the order
 *     bit 0, 1, 2, 3, 4, 5, 6, 7, 8, 9; mask bits above 9 are not looked at;
 *   - a block of an occupancy-word pool (bits 0..3, 7, 8): s0 = the first record, s4 = the pool's in-use word loaded once before the loop, s1 = flags & 0x80;
 *     for s2 = 0..n-1 (n and the stride below) a record is live when the signed value (s4 << s2) is negative (bit 31 - s2: a variable shift, s2 < 32); a live
 *     record with s1 set is killed, with s1 clear it is passed to Pool_apply_hold_flags(rec, flags). The next record is s0 + stride at the bottom of the loop;
 *
 *       bit  pool (first record)     n   stride  in-use word    kill
 *       0    Player_work (players)    2   0x5F4   Pool_player_in_use     the word is loaded again, bit 0x80000000 >> s2 cleared and stored, record byte 0 = 0
 *       1    D_8009F108              16  0x3C0   Pool_class20_in_use     Contact_clear_carry_links(rec), Pool_defer_class20_free(rec)
 *       2    Pool_class40_records              4   0x5A4   Pool_class40_in_use     Contact_clear_carry_links(rec), Pool_defer_class40_free(rec)
 *       3    Pool_child_effect_records              16  0x10C   Pool_child_effect_in_use     Contact_clear_carry_links(rec), Pool_defer_child_effect_free(rec)
 *       7    Pool_classC0_records              16  0x24    Pool_classC0_in_use     Pool_defer_classC0_free(rec)
 *       8    Pool_classE0_records              32  0x50    Pool_classE0_in_use     Contact_clear_carry_links(rec), Pool_defer_classE0_free(rec)
 *
 *   - bit 4: Pool_class60_records, 32 records of 0x10C, word Pool_class60_in_use: a record is live when the word's bit is set (signed test of s4 << s2) or, when it is not, when
 *     byte 0 & 3 is nonzero (lbu, andi 3); kill: Contact_clear_carry_links(rec), Pool_defer_class60_free(rec); else Pool_apply_hold_flags(rec, flags);
 *   - bits 5 and 6: the 64 records of 0x48 at Pool_class80_records as two groups of 32 (s5 walks Pool_class80_in_use, one word per group, loaded at the start of each group; s1 runs
 *     on over the 64 records), live by the group's word bit; bit 5 takes the live records whose byte +2 is 0x80 or more (sltiu v0, v0, 0x80; skip when set),
 *     bit 6 those below 0x80 (skip when clear); kill: Pool_release_small_effect(rec); else Pool_apply_hold_flags(rec, flags);
 *   - bit 9: the 11 title records of 0x38 at D_800BBA90 (no word): a record is live when byte 0 & 3 is nonzero; with flags & 0x80 byte 0 = 0; else, in this
 *     order, flags & 1: byte 0 ^= 1 (xori of the loaded byte, stored), flags & 4: byte 0 ^= 2, flags & 2: byte 0 |= 1, flags & 8: byte 0 |= 2 (each reloaded);
 *   - Pool_apply_hold_flags(rec, flags): the same four steps on byte +6;
 *   - the callees' effects, for the model and the literal rows: free(rec) (31824 / 3187C / 318D8 / 31930 / 319F4 / 31A4C): pending word = (pending | 0x80000000 >> k)
 *     & in-use word, k the record's index, and byte 0 = 0; Pool_release_small_effect(rec): the same with the pending word Pool_class80_pending[g] and in-use word Pool_class80_in_use[g] of the
 *     record's group g = index / 32, bit by index & 31; Contact_clear_carry_links(a): for the in-use records of the four pools players, D_8009F108, Pool_class40_records, Pool_class60_records (in
 *     this order, each word loaded just before its loop): when byte +0x76 is nonzero and the word +0xC0 equals a (the freed record's PS1 address), both are
 *     cleared. The in-use words are only changed by the player kill.
 *
 * Three readings of every fixture row: the literal row (the scene `pre`, the changes `post`, every number written by hand from the table above: slot k is bit
 * 31 - k; the expected image is the initial image plus exactly those changes, so every other byte of the six windows below, GTE-free, must stay as it was),
 * `model()` (the asm's control flow on a shadow copy of the windows, with its own implementation of the callees' effects) and the C. model == literal == C is
 * required of each row (windows: the in-use and pending words' page, the contiguous region Pool_class60_records .. Main_ordering_tables (pools 4, 1, 7 and the 64 records), the
 * players, the title records, Pool_classE0_records with Pool_child_effect_records, and Pool_class40_records, each with 0x40 margin bytes). The seeded random sweeps compare model and C over
 * all windows and assert that every path of the asm was taken (counters in the model). Controls: a stray store applied to both results must be rejected by
 * the literal image (collateral); each of six flawed models must fail at least one literal row; the title-record rows put a record beyond the 11th
 * and a dead record in. Fills: every byte of a window has its bit 7 set and its low two bits clear unless a row sets it (so byte 0 & 3 is 0, byte +2 is 0x80 or
 * more, byte +0x76 is nonzero and the word +0xC0 is above any RAM address by default); every in-use word is 0 and every pending word 0 unless a row sets it. */
#include "functest.h"
#include "fullimg.h"

#include "common.h"
#include "memmap.h"
#include "ps1ptr.h"
#include "runtime.h"

#include <stdint.h>
#include <stdio.h>
#include <string.h>

void Pool_apply_flags(s32 pool_mask, s32 flags);

/* ---- the windows ---- */
#define S31 (1u << 31) /* slot 0 of an occupancy word (not an address) */
#define MG 0x40u
#define NW 6
typedef struct {
    u32 lo, len;
} Win;

static const Win WIN[NW] = {
    {0x00098700u, 0x500u},                                  /* the in-use and pending words */
    {0x0009CF88u - MG, 0x000A4D40u - 0x0009CF88u + 2 * MG}, /* pool 4 (32 x 0x10C), pool 1 (16 x 0x3C0), pool 7 (16 x 0x24), the 64 records (0x48) */
    {0x000B51B0u - MG, 2u * 0x5F4u + 2 * MG},               /* the players */
    {0x000BBA90u - MG, 0xBu * 0x38u + 2 * MG},              /* the title records */
    {0x000BF118u - MG, 0x000C0BC0u - 0x000BF118u + 2 * MG}, /* pool 8 (32 x 0x50), pool 3 (16 x 0x10C) */
    {0x000C3580u - MG, 4u * 0x5A4u + 2 * MG},               /* pool 2 (4 x 0x5A4) */
};
#define WMAX (0x000A4D40u - 0x0009CF88u + 2 * MG)

typedef struct {
    u8 b[NW][WMAX];
} Img;

static Img im_init, im_lit, im_mod, im_c, im_t1, im_t2;
static u8 scratch8[8];
static int oob;

static u8 *ip(Img *im, u32 off) {
    int w;

    for (w = 0; w < NW; w++)
        if (off >= WIN[w].lo && off < WIN[w].lo + WIN[w].len)
            return &im->b[w][off - WIN[w].lo];
    oob++;
    return scratch8;
}

static u32 rd(Img *im, u32 off) {
    u32 v;

    memcpy(&v, ip(im, off), 4);
    return v;
}

static void wr(Img *im, u32 off, u32 v) {
    memcpy(ip(im, off), &v, 4);
}

static void img_save(Img *im) {
    int w;

    for (w = 0; w < NW; w++)
        memcpy(im->b[w], ps1ram + WIN[w].lo, WIN[w].len);
}

static void img_load(const Img *im) {
    int w;

    for (w = 0; w < NW; w++)
        memcpy(ps1ram + WIN[w].lo, im->b[w], WIN[w].len);
}

/* 0 when the two images are equal over all windows; else 1, and the first difference is reported */
static int img_cmp(const char *what, const char *which, const Img *want, const Img *got) {
    int w;

    for (w = 0; w < NW; w++)
        if (fi_cmp(what, which, want->b[w], got->b[w], WIN[w].lo, WIN[w].len))
            return 1;
    return 0;
}

static int img_differs(const Img *a, const Img *b) {
    int w;

    for (w = 0; w < NW; w++)
        if (fi_differs(a->b[w], b->b[w], WIN[w].len))
            return 1;
    return 0;
}

/* the collateral-store control over all six windows: one stray byte store in the middle of each window, applied to copies of both results (which equal
 * each other); the literal image must reject each. Returns 1 when it rejected all six */
static int img_control(const Img *want, const Img *got_c, const Img *got_m) {
    int w, ok = 1;

    if (img_differs(got_c, got_m))
        return 0;
    if (!fi_control(want->b[0], got_c->b[0], got_m->b[0], WIN[0].len)) /* the words' page also through the shared helper */
        return 0;
    for (w = 0; w < NW; w++) {
        im_t1 = *got_c;
        im_t2 = *got_m;
        im_t1.b[w][WIN[w].len / 2] ^= 0x5A;
        im_t2.b[w][WIN[w].len / 2] ^= 0x5A;
        if (img_differs(&im_t1, &im_t2) || !img_differs(want, &im_t1) || !img_differs(want, &im_t2))
            ok = 0;
    }
    return ok;
}

/* ---- the layout (every value from the asm) ---- */
#define P0(i) (0x000B51B0u + (i) * 0x5F4u)
#define P1(i) (0x0009F108u + (i) * 0x3C0u)
#define P2(i) (0x000C3580u + (i) * 0x5A4u)
#define P3(i) (0x000BFB20u + (i) * 0x10Cu)
#define P4(i) (0x0009CF88u + (i) * 0x10Cu)
#define P5(i) (0x000A3B40u + (i) * 0x48u) /* the 64 records of bits 5 and 6 */
#define P7(i) (0x000A2D08u + (i) * 0x24u)
#define P8(i) (0x000BF118u + (i) * 0x50u)
#define P9(i) (0x000BBA90u + (i) * 0x38u)
#define A(o) (PS1_KSEG0_BASE | (o))

#define W0 0x0009888Cu
#define W1 0x000987E8u
#define W2 0x00098B20u
#define W3 0x000989F0u
#define W4 0x000987CCu
#define W5A 0x00098838u
#define W5B 0x0009883Cu
#define W7 0x000987ECu
#define W8 0x000989CCu
#define PE1 0x0009880Cu
#define PE2 0x00098B64u
#define PE3 0x00098A60u
#define PE4 0x00098808u
#define PE5A 0x000988C8u
#define PE5B 0x000988CCu
#define PE7 0x00098818u
#define PE8 0x00098A4Cu

static const u32 ALLWORDS[] = {W0, W1, W2, W3, W4, W5A, W5B, W7, W8, PE1, PE2, PE3, PE4, PE5A, PE5B, PE7, PE8};
#define NALLWORDS (sizeof(ALLWORDS) / sizeof(ALLWORDS[0]))

/* the holders of Contact_clear_carry_links: the four pools it scans (first record, count, stride, in-use word), in its order */
static const struct {
    u32 off, n, stride, word;
} HOLD[4] = {
    {0x000B51B0u, 2, 0x5F4u, W0},
    {0x0009F108u, 16, 0x3C0u, W1},
    {0x000C3580u, 4, 0x5A4u, W2},
    {0x0009CF88u, 32, 0x10Cu, W4},
};

/* ---- the model: the asm's control flow on a shadow image ---- */
typedef struct {
    int p0_kill, p0_hand, p1_kill, p1_hand, p2_kill, p2_hand, p3_kill, p3_hand, p4_kill_word, p4_kill_byte, p4_hand_word, p4_hand_byte, p4_dead;
    int p5_kill, p5_kill_g1, p5_hand, p6_kill, p6_kill_g1, p6_hand, p56_skip_by_byte2, p56_dead;
    int p7_kill, p7_hand, p8_kill, p8_hand, p9_dead, p9_kill, p9_x1, p9_x2, p9_o1, p9_o2, p9_hand;
    int clear_hit, clear_skip_flag0, clear_skip_dead, clear_skip_dead_killed_p0, clear_skip_nomatch;
    int f3a8_b0, f3a8_b1, f3a8_b2, f3a8_b3, mask_hi, mask_none;
} Cov;
static Cov cov;
static int cov_on;
#define COV(f) \
    do {       \
        if (cov_on) \
            cov.f++; \
    } while (0)

static int flaw; /* 0: the asm; 1..8: a flawed model (see run_flaws) */

static void m_f3a8_at(Img *im, u32 byte_off, s32 flags) {
    u8 *p = ip(im, byte_off);

    if (flags & 1) {
        *p ^= 1;
        COV(f3a8_b0);
    }
    if (flags & 4) {
        *p ^= 2;
        COV(f3a8_b1);
    }
    if (flags & 2) {
        *p |= 1;
        COV(f3a8_b2);
    }
    if (flags & 8) {
        *p |= 2;
        COV(f3a8_b3);
    }
}

/* Pool_apply_hold_flags: the four steps on byte +6 */
static void m_f3a8(Img *im, u32 rec, s32 flags) {
    m_f3a8_at(im, rec + 6, flags);
}

/* Contact_clear_carry_links(a): the holders; killed_p0 is set by the player kill that cleared a bit of W0 earlier in the call (for the coverage only) */
static u32 killed_p0_bits;

static void m_clear(Img *im, u32 a) {
    u32 p, i;

    for (p = 0; p < 4; p++) {
        u32 w = rd(im, HOLD[p].word);

        for (i = 0; i < HOLD[p].n; i++) {
            u32 rec = HOLD[p].off + i * HOLD[p].stride;
            int live = (int)(((w << i) & S31) != 0);

            if (!live) {
                COV(clear_skip_dead);
                if (p == 0 && ((killed_p0_bits << i) & S31) && *ip(im, rec + 0x76) != 0 && rd(im, rec + 0xC0) == a)
                    COV(clear_skip_dead_killed_p0);
                continue;
            }
            if (*ip(im, rec + 0x76) == 0) {
                if (rd(im, rec + 0xC0) == a)
                    COV(clear_skip_flag0);
                continue;
            }
            if (rd(im, rec + 0xC0) != a) {
                COV(clear_skip_nomatch);
                continue;
            }
            *ip(im, rec + 0x76) = 0;
            wr(im, rec + 0xC0, 0);
            COV(clear_hit);
        }
    }
}

/* the six free functions: pending = (pending | 0x80000000 >> k) & in_use, byte 0 = 0 */
static void m_free(Img *im, u32 rec, u32 base, u32 stride, u32 pend, u32 inuse) {
    u32 k = (rec - base) / stride;
    u32 bit = S31 >> (k & 31);

    wr(im, pend, (rd(im, pend) | bit) & rd(im, inuse));
    *ip(im, rec) = 0;
}

/* Pool_release_small_effect: the group g = index / 32 picks both words */
static void m_free_bank(Img *im, u32 rec) {
    u32 k = (rec - 0x000A3B40u) / 0x48u;
    u32 g = k / 32;
    u32 bit = S31 >> (k & 31);
    u32 pend = PE5A + 4 * g, inuse = W5A + 4 * g;

    if (flaw == 6)
        g = 0, pend = PE5A, inuse = W5A;
    wr(im, pend, (rd(im, pend) | bit) & rd(im, inuse));
    *ip(im, rec) = 0;
}

/* a generic occupancy-word pool block of the asm */
typedef void (*Kill)(Img *, u32 rec);
static void k1(Img *im, u32 rec) { m_clear(im, A(rec)); m_free(im, rec, 0x0009F108u, 0x3C0u, PE1, W1); }
static void k2(Img *im, u32 rec) { m_clear(im, A(rec)); m_free(im, rec, 0x000C3580u, 0x5A4u, PE2, W2); }
static void k3(Img *im, u32 rec) { m_clear(im, A(rec)); m_free(im, rec, 0x000BFB20u, 0x10Cu, PE3, W3); }
static void k7(Img *im, u32 rec) {
    if (flaw == 7)
        m_clear(im, A(rec));
    m_free(im, rec, 0x000A2D08u, 0x24u, PE7, W7);
}
static void k8(Img *im, u32 rec) { m_clear(im, A(rec)); m_free(im, rec, 0x000BF118u, 0x50u, PE8, W8); }

static void m_block(Img *im, u32 s0, u32 n, u32 stride, u32 word, s32 flags, Kill kill, int *ck, int *ch) {
    u32 s4 = rd(im, word);
    u32 s1 = (u32)flags & 0x80;
    u32 s2;

    for (s2 = 0; s2 < n; s2++, s0 += stride) {
        if ((s32)(s4 << s2) >= 0)
            continue;
        if (s1) {
            kill(im, s0);
            (*ck)++;
        } else {
            m_f3a8(im, s0, flags);
            (*ch)++;
        }
    }
}

static void model(Img *im, s32 mask, s32 flags) {
    u32 s7 = (u32)mask;
    u32 s2;
    int dummy_k = 0, dummy_h = 0;

    killed_p0_bits = 0;
    if (s7 & 1) {
        u32 s0 = 0x000B51B0u;
        u32 s4 = rd(im, W0);
        u32 s1 = (u32)flags & 0x80;

        for (s2 = 0; s2 < 2; s2++, s0 += 0x5F4u) {
            if ((s32)(s4 << s2) >= 0)
                continue;
            if (s1) {
                u32 v1 = rd(im, W0);
                u32 v0 = S31 >> s2;

                if (flaw != 3)
                    wr(im, W0, v1 & ~v0); /* nor, and, sw */
                killed_p0_bits |= v0;
                *ip(im, s0) = 0;
                COV(p0_kill);
            } else {
                m_f3a8(im, s0, flags);
                COV(p0_hand);
            }
        }
    }
    if (s7 & 2) {
        int k = 0, h = 0;
        m_block(im, 0x0009F108u, 16, 0x3C0u, W1, flags, k1, &k, &h);
        if (cov_on)
            cov.p1_kill += k, cov.p1_hand += h;
    }
    if (s7 & 4) {
        int k = 0, h = 0;
        m_block(im, 0x000C3580u, 4, 0x5A4u, W2, flags, k2, &k, &h);
        if (cov_on)
            cov.p2_kill += k, cov.p2_hand += h;
    }
    if (s7 & 8) {
        int k = 0, h = 0;
        m_block(im, 0x000BFB20u, 16, 0x10Cu, W3, flags, k3, &k, &h);
        if (cov_on)
            cov.p3_kill += k, cov.p3_hand += h;
    }
    if (s7 & 0x10) {
        u32 s0 = 0x0009CF88u;
        u32 s4 = rd(im, W4);
        u32 s1 = (u32)flags & 0x80;

        for (s2 = 0; s2 < 32; s2++, s0 += 0x10Cu) {
            int by_word = (s32)(s4 << s2) < 0;
            int by_byte = (*ip(im, s0) & 3) != 0;

            if (flaw == 1)
                by_byte = 0;
            if (!by_word && !by_byte) {
                COV(p4_dead);
                continue;
            }
            if (s1) {
                m_clear(im, A(s0));
                m_free(im, s0, 0x0009CF88u, 0x10Cu, PE4, W4);
                if (by_word)
                    COV(p4_kill_word);
                else
                    COV(p4_kill_byte);
            } else {
                m_f3a8(im, s0, flags);
                if (by_word)
                    COV(p4_hand_word);
                else
                    COV(p4_hand_byte);
            }
        }
    }
    if (s7 & 0x20) {
        u32 s1 = 0x000A3B40u;
        u32 s5, s0;

        for (s2 = 0, s5 = W5A; s2 < 2; s2++, s5 += 4) {
            u32 s4 = rd(im, s5);

            for (s0 = 0; s0 < 32; s0++, s1 += 0x48u) {
                u8 b2 = *ip(im, s1 + 2);

                if ((s32)(s4 << s0) >= 0) {
                    COV(p56_dead);
                    continue;
                }
                if (flaw == 2 ? (b2 >= 0x80) : (b2 < 0x80)) {
                    COV(p56_skip_by_byte2);
                    continue;
                }
                if ((u32)flags & 0x80) {
                    m_free_bank(im, s1);
                    COV(p5_kill);
                    if (s2)
                        COV(p5_kill_g1);
                } else {
                    m_f3a8(im, s1, flags);
                    COV(p5_hand);
                }
            }
        }
    }
    if (s7 & 0x40) {
        u32 s1 = 0x000A3B40u;
        u32 s5, s0;

        for (s2 = 0, s5 = W5A; s2 < 2; s2++, s5 += 4) {
            u32 s4 = rd(im, s5);

            for (s0 = 0; s0 < 32; s0++, s1 += 0x48u) {
                u8 b2 = *ip(im, s1 + 2);

                if ((s32)(s4 << s0) >= 0) {
                    COV(p56_dead);
                    continue;
                }
                if (flaw == 2 ? (b2 < 0x80) : (b2 >= 0x80)) {
                    COV(p56_skip_by_byte2);
                    continue;
                }
                if ((u32)flags & 0x80) {
                    m_free_bank(im, s1);
                    COV(p6_kill);
                    if (s2)
                        COV(p6_kill_g1);
                } else {
                    m_f3a8(im, s1, flags);
                    COV(p6_hand);
                }
            }
        }
    }
    if (s7 & 0x80) {
        int k = 0, h = 0;
        m_block(im, 0x000A2D08u, 16, 0x24u, W7, flags, k7, &k, &h);
        if (cov_on)
            cov.p7_kill += k, cov.p7_hand += h;
    }
    if (s7 & 0x100) {
        int k = 0, h = 0;
        m_block(im, 0x000BF118u, 32, 0x50u, W8, flags, k8, &k, &h);
        if (cov_on)
            cov.p8_kill += k, cov.p8_hand += h;
    }
    if (s7 & 0x200) {
        u32 v3 = 0x000BBA90u;
        u32 t1 = (u32)flags & 0x80, t0 = (u32)flags & 1, a3 = (u32)flags & 4, a2 = (u32)flags & 2, a1 = (u32)flags & 8;

        for (s2 = 0; s2 < 0xB; s2++, v3 += 0x38u) {
            u8 a0 = *ip(im, v3);

            if ((a0 & 3) == 0) {
                COV(p9_dead);
                continue;
            }
            if (t1) {
                *ip(im, v3) = 0;
                COV(p9_kill);
                continue;
            }
            COV(p9_hand);
            if (flaw == 5) { /* the sets before the toggles */
                if (a2)
                    *ip(im, v3) |= 1;
                if (a1)
                    *ip(im, v3) |= 2;
            }
            if (t0) {
                *ip(im, v3) = (u8)(a0 ^ 1); /* xori of the byte loaded before the tests */
                COV(p9_x1);
            }
            if (a3) {
                *ip(im, v3) = (u8)(*ip(im, v3) ^ 2);
                COV(p9_x2);
            }
            if (flaw != 5) {
                if (a2) {
                    *ip(im, v3) = (u8)(*ip(im, v3) | 1);
                    COV(p9_o1);
                }
                if (a1) {
                    *ip(im, v3) = (u8)(*ip(im, v3) | 2);
                    COV(p9_o2);
                }
            }
        }
    }
    if (mask & ~0x3FF)
        COV(mask_hi);
    if (!(mask & 0x3FF))
        COV(mask_none);
    (void)dummy_k;
    (void)dummy_h;
}

/* ---- the fixtures ---- */
typedef struct {
    u32 off;
    u32 val;
    u8 len; /* 1, 4; 0 ends a list */
} Chg;
#define B(o, v) {(o), (v), 1}
#define L(o, v) {(o), (v), 4}
#define END {0, 0, 0}
#define NCH 48

typedef struct {
    const char *name;
    s32 mask, flags;
    Chg pre[NCH];
    Chg post[NCH];
} Row;

static void apply(Img *im, const Chg *c) {
    for (; c->len; c++) {
        if (c->len == 1)
            *ip(im, c->off) = (u8)c->val;
        else
            wr(im, c->off, c->val);
    }
}

/* the fill pattern: bit 7 set, low two bits clear */
static void fill_ram(u32 tag) {
    int w;
    u32 i;

    for (w = 0; w < NW; w++)
        for (i = 0; i < WIN[w].len; i++) {
            u32 off = WIN[w].lo + i;

            ps1ram[off] = (u8)(((off * 0x2Fu + tag * 0x51u) & 0x7Cu) | 0x80u);
        }
}

static void zero_words(void) {
    u32 k;

    for (k = 0; k < NALLWORDS; k++)
        memset(ps1ram + ALLWORDS[k], 0, 4);
}

static const Row rows[] = {
    /* ---- bit 0, the players ---- */
    {"p0 kill both", 1, 0x80,
     {L(W0, 0xC0000000u), L(W1, S31), L(W4, S31), B(P1(0), 0xFF), B(P4(0), 0xFF), B(P0(0), 0xFF), B(P0(1), 0xFF), END},
     {B(P0(0), 0), B(P0(1), 0), L(W0, 0), END}},
    {"p0 kill slot 1 only", 1, 0x80,
     {L(W0, 0x40000000u), B(P0(0), 0xFF), B(P0(1), 0xFF), END},
     {B(P0(1), 0), L(W0, 0), END}},
    {"p0 kill, bits above 2 never looked at", 1, 0x80,
     {L(W0, 0x3FFFFFFFu), B(P0(0), 0xFF), B(P0(1), 0xFF), END},
     {END}},
    {"p0 handoff 0x0D", 1, 0x0D,
     {L(W0, 0xC0000000u), B(P0(0) + 6, 0x03), B(P0(1) + 6, 0x30), END},
     {B(P0(0) + 6, 0x02), B(P0(1) + 6, 0x33), END}},
    {"p0 handoff 0x0A, slot 1 dead", 1, 0x0A,
     {L(W0, S31), B(P0(0) + 6, 0x00), B(P0(1) + 6, 0x10), END},
     {B(P0(0) + 6, 0x03), END}},
    {"p0 handoff 0x07: toggles, then the set", 1, 0x07,
     {L(W0, S31), B(P0(0) + 6, 0x01), END},
     {B(P0(0) + 6, 0x03), END}},
    {"p0 flags 0x8F: kill, byte +6 kept", 1, 0x8F,
     {L(W0, S31), B(P0(0), 0xFF), B(P0(0) + 6, 0x03), END},
     {B(P0(0), 0), L(W0, 0), END}},
    {"p0 no flags: nothing", 1, 0x00,
     {L(W0, 0xC0000000u), B(P0(0) + 6, 0x03), END},
     {END}},
    /* ---- bit 1, D_8009F108 ---- */
    {"p1 kill slots 0 and 15, holders cleared", 2, 0x80,
     {L(W1, (S31 | 0x10000u)), L(PE1, 0x0000FF00u), L(W4, 0x10000000u), L(W2, 0x40000000u),
      B(P1(0), 0xFF), B(P1(15), 0xFF), B(P1(1), 0xFF),
      B(P4(3) + 0x76, 1), L(P4(3) + 0xC0, A(P1(0))), B(P4(2) + 0x76, 1), L(P4(2) + 0xC0, A(P1(0))),
      B(P2(1) + 0x76, 0), L(P2(1) + 0xC0, A(P1(15))), END},
     {B(P1(0), 0), B(P1(15), 0), L(PE1, (S31 | 0x10000u)), B(P4(3) + 0x76, 0), L(P4(3) + 0xC0, 0), END}},
    {"p1 bits of slots 16..31 never looked at", 2, 0x80,
     {L(W1, 0x0000FFFFu), L(PE1, 0x12345678u), B(P1(0), 0xFF), B(P1(15), 0xFF), END},
     {END}},
    {"p1 handoff 0x01", 2, 0x01,
     {L(W1, 0x00030000u), B(P1(14) + 6, 0x00), B(P1(15) + 6, 0x02), B(P1(13) + 6, 0x02), END},
     {B(P1(14) + 6, 0x01), B(P1(15) + 6, 0x03), END}},
    {"p1 kill after the player kill (mask 3): P0 holder not scanned", 3, 0x80,
     {L(W0, S31), L(W1, S31), L(PE1, 0x00000000u), B(P0(0), 0xFF), B(P1(0), 0xFF),
      B(P0(0) + 0x76, 1), L(P0(0) + 0xC0, A(P1(0))), END},
     {B(P0(0), 0), L(W0, 0), B(P1(0), 0), L(PE1, S31), END}},
    {"p1 kill, P0 holder scanned (mask 2)", 2, 0x80,
     {L(W0, S31), L(W1, S31), B(P0(0), 0xFF), B(P1(0), 0xFF), B(P0(0) + 0x76, 1), L(P0(0) + 0xC0, A(P1(0))), END},
     {B(P1(0), 0), L(PE1, S31), B(P0(0) + 0x76, 0), L(P0(0) + 0xC0, 0), END}},
    /* ---- bit 2, Pool_class40_records ---- */
    {"p2 kill slots 0 and 2, the pending word masked", 4, 0x80,
     {L(W2, 0xA000FFFFu), L(PE2, 0x0F0F0F0Fu), L(W1, 0x01000000u), L(W4, S31),
      B(P2(0), 0xFF), B(P2(2), 0xFF), B(P2(1), 0xFF),
      B(P1(7) + 0x76, 2), L(P1(7) + 0xC0, A(P2(2))), B(P4(0) + 0x76, 0xFF), L(P4(0) + 0xC0, A(P2(0))), END},
     {B(P2(0), 0), B(P2(2), 0), L(PE2, 0xA0000F0Fu), B(P1(7) + 0x76, 0), L(P1(7) + 0xC0, 0), B(P4(0) + 0x76, 0), L(P4(0) + 0xC0, 0), END}},
    {"p2 bits 0x0FFFFFFF: no slot live", 4, 0x80,
     {L(W2, 0x0FFFFFFFu), B(P2(0), 0xFF), B(P2(3), 0xFF), END},
     {END}},
    /* ---- bit 3, Pool_child_effect_records ---- */
    {"p3 kill slot 15, holder in pool 4", 8, 0x80,
     {L(W3, 0x00018001u), L(PE3, 0x00000101u), L(W4, 0x00000001u), B(P3(15), 0xFF), B(P3(0), 0xFF),
      B(P4(31) + 0x76, 1), L(P4(31) + 0xC0, A(P3(15))), END},
     {B(P3(15), 0), L(PE3, 0x00010001u), B(P4(31) + 0x76, 0), L(P4(31) + 0xC0, 0), END}},
    {"p3 handoff 0x04", 8, 0x04,
     {L(W3, S31), B(P3(0) + 6, 0x00), END},
     {B(P3(0) + 6, 0x02), END}},
    /* ---- bit 4, Pool_class60_records ---- */
    {"p4 kill by the word: slots 0 and 31", 0x10, 0x80,
     {L(W4, (S31 | 1u)), L(PE4, 0), B(P4(0), 0xFF), B(P4(31), 0xFF), B(P4(1), 0xFC), END},
     {B(P4(0), 0), B(P4(31), 0), L(PE4, (S31 | 1u)), END}},
    {"p4 live by byte 0 & 3 only", 0x10, 0x80,
     {L(W4, 0), L(PE4, 0x000F0F0Fu), B(P4(3), 0x01), B(P4(4), 0x02), B(P4(5), 0x03), B(P4(6), 0x80), B(P4(7), 0x04), B(P4(8), 0xFC), END},
     {B(P4(3), 0), B(P4(4), 0), B(P4(5), 0), L(PE4, 0), END}},
    {"p4 loop ends at 32: the record after the pool (D_8009F108 slot 0) is not looked at", 0x10, 0x80,
     {L(W4, 0), L(PE4, 0x000F0F0Fu), B(P1(0), 0x03), B(P4(31), 0xFC), END},
     {END}},
    {"p4 handoff 0x03: word and byte lives", 0x10, 0x03,
     {L(W4, 0x40000000u), B(P4(1) + 6, 0x00), B(P4(2), 0x02), B(P4(2) + 6, 0x02), B(P4(3) + 6, 0x02), END},
     {B(P4(1) + 6, 0x01), B(P4(2) + 6, 0x03), END}},
    /* ---- bits 5 and 6, the 64 records ---- */
    {"p5 kill: byte +2 >= 0x80, both groups", 0x20, 0x80,
     {L(W5A, 0xC0000001u), L(W5B, 0xC0000000u), L(PE5A, 0x00000100u), L(PE5B, 0x0000AAAAu),
      B(P5(0) + 2, 0x80), B(P5(1) + 2, 0x7F), B(P5(31) + 2, 0xFF), B(P5(32) + 2, 0x00), B(P5(33) + 2, 0x90),
      B(P5(0), 0xFF), B(P5(1), 0xFF), B(P5(31), 0xFF), B(P5(32), 0xFF), B(P5(33), 0xFF), END},
     {B(P5(0), 0), B(P5(31), 0), B(P5(33), 0), L(PE5A, (S31 | 1u)), L(PE5B, 0x40000000u), END}},
    {"p6 kill: byte +2 < 0x80, both groups", 0x40, 0x80,
     {L(W5A, 0xC0000001u), L(W5B, 0xC0000000u), L(PE5A, 0x00000100u), L(PE5B, 0x0000AAAAu),
      B(P5(0) + 2, 0x80), B(P5(1) + 2, 0x7F), B(P5(31) + 2, 0xFF), B(P5(32) + 2, 0x00), B(P5(33) + 2, 0x90),
      B(P5(0), 0xFF), B(P5(1), 0xFF), B(P5(31), 0xFF), B(P5(32), 0xFF), B(P5(33), 0xFF), END},
     {B(P5(1), 0), B(P5(32), 0), L(PE5A, 0x40000000u), L(PE5B, S31), END}},
    {"p5+p6 kill (mask 0x60)", 0x60, 0x80,
     {L(W5A, 0xC0000001u), L(W5B, 0xC0000000u), L(PE5A, 0x00000100u), L(PE5B, 0x0000AAAAu),
      B(P5(0) + 2, 0x80), B(P5(1) + 2, 0x7F), B(P5(31) + 2, 0xFF), B(P5(32) + 2, 0x00), B(P5(33) + 2, 0x90), B(P5(34) + 2, 0x00),
      B(P5(0), 0xFF), B(P5(1), 0xFF), B(P5(31), 0xFF), B(P5(32), 0xFF), B(P5(33), 0xFF), B(P5(34), 0xFF), END},
     {B(P5(0), 0), B(P5(1), 0), B(P5(31), 0), B(P5(32), 0), B(P5(33), 0), L(PE5A, 0xC0000001u), L(PE5B, 0xC0000000u), END}},
    {"p5 handoff 0x05", 0x20, 0x05,
     {L(W5A, 0xC0000001u), L(W5B, 0xC0000000u),
      B(P5(0) + 2, 0x80), B(P5(1) + 2, 0x7F), B(P5(31) + 2, 0xFF), B(P5(32) + 2, 0x00), B(P5(33) + 2, 0x90),
      B(P5(0) + 6, 0x00), B(P5(1) + 6, 0x01), B(P5(31) + 6, 0x01), B(P5(32) + 6, 0x01), B(P5(33) + 6, 0x30), END},
     {B(P5(0) + 6, 0x03), B(P5(31) + 6, 0x02), B(P5(33) + 6, 0x33), END}},
    /* ---- bit 7, Pool_classC0_records ---- */
    {"p7 kill slots 0 and 15 (bit 15 is slot 16: not looked at), no holder scan", 0x80, 0x80,
     {L(W7, (S31 | 0x18000u)), L(PE7, 0x0000FFFFu), L(W4, S31), B(P4(0) + 0x76, 1), L(P4(0) + 0xC0, A(P7(0))),
      B(P7(0), 0xFF), B(P7(15), 0xFF), B(P7(1), 0xFF), END},
     {B(P7(0), 0), B(P7(15), 0), L(PE7, (S31 | 0x18000u)), END}},
    {"p7 handoff 0x09", 0x80, 0x09,
     {L(W7, S31), B(P7(0) + 6, 0x00), END},
     {B(P7(0) + 6, 0x03), END}},
    /* ---- bit 8, Pool_classE0_records ---- */
    {"p8 kill slots 0 and 31, holder in pool 2", 0x100, 0x80,
     {L(W8, (S31 | 1u)), L(PE8, 0), L(W2, 0x10000000u), B(P8(0), 0xFF), B(P8(31), 0xFF), B(P8(1), 0xFF),
      B(P2(3) + 0x76, 1), L(P2(3) + 0xC0, A(P8(31))), END},
     {B(P8(0), 0), B(P8(31), 0), L(PE8, (S31 | 1u)), B(P2(3) + 0x76, 0), L(P2(3) + 0xC0, 0), END}},
    {"p8 handoff 0x06", 0x100, 0x06,
     {L(W8, 0x40000000u), B(P8(1) + 6, 0x00), B(P8(0) + 6, 0x01), END},
     {B(P8(1) + 6, 0x03), END}},
    /* ---- bit 9, the title records ---- */
    {"p9 kill (0x80)", 0x200, 0x80,
     {B(P9(0), 0x01), B(P9(1), 0x02), B(P9(2), 0x03), B(P9(3), 0x80), B(P9(4), 0x84), B(P9(5), 0x81), B(P9(6), 0xFF), B(P9(7), 0x00),
      B(P9(8), 0x03), B(P9(9), 0x02), B(P9(10), 0x01), B(P9(11), 0x03), L(W4, S31), END},
     {B(P9(0), 0), B(P9(1), 0), B(P9(2), 0), B(P9(5), 0), B(P9(6), 0), B(P9(8), 0), B(P9(9), 0), B(P9(10), 0), END}},
#define P9SCENE B(P9(0), 0x01), B(P9(1), 0x02), B(P9(2), 0x03), B(P9(3), 0x81), B(P9(4), 0xFF), B(P9(5), 0x80), B(P9(6), 0x04), B(P9(7), 0x00), B(P9(8), 0x01), B(P9(9), 0x02), B(P9(10), 0x03), B(P9(11), 0x03)
    {"p9 flags 0x01 (xor 1)", 0x200, 0x01,
     {P9SCENE, END},
     {B(P9(0), 0x00), B(P9(1), 0x03), B(P9(2), 0x02), B(P9(3), 0x80), B(P9(4), 0xFE), B(P9(8), 0x00), B(P9(9), 0x03), B(P9(10), 0x02), END}},
    {"p9 flags 0x04 (xor 2)", 0x200, 0x04,
     {P9SCENE, END},
     {B(P9(0), 0x03), B(P9(1), 0x00), B(P9(2), 0x01), B(P9(3), 0x83), B(P9(4), 0xFD), B(P9(8), 0x03), B(P9(9), 0x00), B(P9(10), 0x01), END}},
    {"p9 flags 0x02 (or 1)", 0x200, 0x02,
     {P9SCENE, END},
     {B(P9(1), 0x03), B(P9(2), 0x03), B(P9(9), 0x03), B(P9(10), 0x03), END}},
    {"p9 flags 0x08 (or 2)", 0x200, 0x08,
     {P9SCENE, END},
     {B(P9(0), 0x03), B(P9(3), 0x83), B(P9(8), 0x03), B(P9(10), 0x03), END}},
    {"p9 flags 0x0F (all four steps)", 0x200, 0x0F,
     {P9SCENE, END},
     {B(P9(0), 0x03), B(P9(1), 0x03), B(P9(2), 0x03), B(P9(3), 0x83), B(P9(4), 0xFF), B(P9(8), 0x03), B(P9(9), 0x03), B(P9(10), 0x03), END}},
    {"p9 flags 0x8F (kill wins)", 0x200, 0x8F,
     {P9SCENE, END},
     {B(P9(0), 0), B(P9(1), 0), B(P9(2), 0), B(P9(3), 0), B(P9(4), 0), B(P9(8), 0), B(P9(9), 0), B(P9(10), 0), END}},
    {"p9 flags 0x00: nothing", 0x200, 0x00,
     {P9SCENE, END},
     {END}},
    /* ---- the game's calls ---- */
    {"call (0x3FE, 0x80): every pool but 0, holder chain", 0x3FE, 0x80,
     {L(W0, S31), L(W1, S31), L(W2, S31), L(W3, S31), L(W4, S31),
      L(W5A, S31), L(W5B, 0x00800000u), L(W7, S31), L(W8, S31),
      B(P0(0), 0xFF), B(P1(0), 0xFF), B(P2(0), 0xFF), B(P3(0), 0xFF), B(P4(0), 0xFF),
      B(P5(0), 0xFF), B(P5(0) + 2, 0x80), B(P5(40), 0xFF), B(P5(40) + 2, 0x10),
      B(P7(0), 0xFF), B(P8(0), 0xFF), B(P9(0), 0x03),
      B(P0(0) + 0x76, 1), L(P0(0) + 0xC0, A(P1(0))), B(P1(0) + 0x76, 2), L(P1(0) + 0xC0, A(P2(0))),
      B(P2(0) + 0x76, 3), L(P2(0) + 0xC0, A(P4(0))), B(P4(0) + 0x76, 4), L(P4(0) + 0xC0, A(P3(0))), END},
     {B(P1(0), 0), B(P2(0), 0), B(P3(0), 0), B(P4(0), 0), B(P5(0), 0), B(P5(40), 0), B(P7(0), 0), B(P8(0), 0), B(P9(0), 0),
      L(PE1, S31), L(PE2, S31), L(PE3, S31), L(PE4, S31), L(PE5A, S31), L(PE5B, 0x00800000u),
      L(PE7, S31), L(PE8, S31),
      B(P0(0) + 0x76, 0), L(P0(0) + 0xC0, 0), B(P1(0) + 0x76, 0), L(P1(0) + 0xC0, 0), B(P2(0) + 0x76, 0), L(P2(0) + 0xC0, 0),
      B(P4(0) + 0x76, 0), L(P4(0) + 0xC0, 0), END}},
    {"call (0x56, 5): handoff of pools 1, 2, 4 and the low half of the 64", 0x56, 0x05,
     {L(W1, S31), L(W2, 0x40000000u), L(W4, 0x20000000u), L(W5B, 0x40000000u), L(W3, S31), L(W7, S31),
      B(P1(0) + 6, 0x00), B(P2(1) + 6, 0x01), B(P4(2) + 6, 0x03), B(P4(5), 0x01), B(P4(5) + 6, 0x03),
      B(P5(33) + 2, 0x20), B(P5(33) + 6, 0x20), B(P5(32) + 2, 0xA0), B(P5(32) + 6, 0x20),
      B(P3(0) + 6, 0x00), B(P7(0) + 6, 0x00), END},
     {B(P1(0) + 6, 0x03), B(P2(1) + 6, 0x02), B(P4(2) + 6, 0x00), B(P4(5) + 6, 0x00), B(P5(33) + 6, 0x23), END}},
    {"call (0x56, 0x80)", 0x56, 0x80,
     {L(W1, 0x10000000u), L(PE1, 0xFFFF0000u), L(W2, 0x20000000u), L(W4, 0x04000000u), L(PE4, 0x0000F000u), L(W5B, 0x60000000u), L(PE5B, 0x00000F00u),
      B(P1(3), 0xFF), B(P2(2), 0xFF), B(P4(5), 0xFF), B(P4(6), 0x02), B(P5(33), 0xFF), B(P5(33) + 2, 0x7F), B(P5(34), 0xFF), B(P5(34) + 2, 0x80),
      L(W3, S31), B(P3(0), 0xFF), END},
     {B(P1(3), 0), L(PE1, 0x10000000u), B(P2(2), 0), L(PE2, 0x20000000u), B(P4(5), 0), B(P4(6), 0), L(PE4, 0x04000000u), B(P5(33), 0),
      L(PE5B, 0x40000000u), END}},
    {"call (2, 0x80)", 2, 0x80,
     {L(W1, 0x00010000u), L(PE1, 0x00000001u), B(P1(15), 0xFF), END},
     {B(P1(15), 0), L(PE1, 0x00010000u), END}},
    {"call (0x200, 0x80): only the title records", 0x200, 0x80,
     {L(W0, 0xC0000000u), L(W1, 0xFFFF0000u), L(W4, 0xFFFFFFFFu), B(P0(0), 0xFF), B(P1(0), 0xFF), B(P4(0), 0xFF),
      B(P9(0), 0x03), B(P9(10), 0x02), END},
     {B(P9(0), 0), B(P9(10), 0), END}},
    /* ---- the mask ---- */
    {"mask 0: nothing with everything live", 0, 0x80,
     {L(W0, 0xC0000000u), L(W1, 0xFFFF0000u), L(W2, 0xF0000000u), L(W3, 0xFFFF0000u), L(W4, 0xFFFFFFFFu), L(W5A, 0xFFFFFFFFu), L(W5B, 0xFFFFFFFFu),
      L(W7, 0xFFFF0000u), L(W8, 0xFFFFFFFFu), B(P9(0), 0x03), B(P0(0), 0xFF), END},
     {END}},
    {"mask 0xFFFFFC00 and 0x400: bits above 9 ignored", (s32)0xFFFFFC00u, 0x80,
     {L(W0, 0xC0000000u), L(W1, 0xFFFF0000u), L(W4, 0xFFFFFFFFu), L(W7, 0xFFFF0000u), B(P9(0), 0x03), END},
     {END}},
    {"mask 0x3FF flags 0x80, everything live", 0x3FF, 0x80,
     {L(W0, S31), L(W1, S31), L(W2, S31), L(W3, S31), L(W4, S31), L(W5A, S31), L(W5B, S31),
      L(W7, S31), L(W8, S31), L(PE1, 0x00000001u), L(PE2, 0x00000001u), L(PE3, 0x00000001u), L(PE4, 0x00000001u), L(PE5A, 0x00000001u),
      L(PE5B, 0x00000001u), L(PE7, 0x00000001u), L(PE8, 0x00000001u),
      B(P0(0), 0xFF), B(P1(0), 0xFF), B(P2(0), 0xFF), B(P3(0), 0xFF), B(P4(0), 0xFF), B(P5(0), 0xFF), B(P5(0) + 2, 0xC0), B(P5(32), 0xFF),
      B(P5(32) + 2, 0x40), B(P7(0), 0xFF), B(P8(0), 0xFF), B(P9(0), 0x03), END},
     {B(P0(0), 0), L(W0, 0), B(P1(0), 0), B(P2(0), 0), B(P3(0), 0), B(P4(0), 0), B(P5(0), 0), B(P5(32), 0), B(P7(0), 0), B(P8(0), 0), B(P9(0), 0),
      L(PE1, S31), L(PE2, S31), L(PE3, S31), L(PE4, S31), L(PE5A, S31), L(PE5B, S31),
      L(PE7, S31), L(PE8, S31), END}},
};
#define NROWS (sizeof(rows) / sizeof(rows[0]))

/* one fixture row: builds the three images, runs the C and the model, compares; returns the number of failed readings */
static int run_row(const Row *r, u32 tag, int controls) {
    int bad = 0;

    fill_ram(tag);
    zero_words();
    img_save(&im_init);
    apply(&im_init, r->pre);
    im_lit = im_init;
    apply(&im_lit, r->post);

    im_mod = im_init;
    oob = 0;
    model(&im_mod, r->mask, r->flags);
    if (oob) {
        fprintf(stderr, "Pool_apply_flags row '%s': the model left the windows\n", r->name);
        bad++;
    }

    img_load(&im_init);
    Pool_apply_flags(r->mask, r->flags);
    img_save(&im_c);

    if (img_cmp(r->name, "the model", &im_lit, &im_mod))
        bad++;
    if (img_cmp(r->name, "the C", &im_lit, &im_c))
        bad++;
    if (img_differs(&im_mod, &im_c))
        bad++;
    if (controls && !img_control(&im_lit, &im_c, &im_mod)) {
        fprintf(stderr, "Pool_apply_flags row '%s': the collateral-store control was not rejected\n", r->name);
        bad++;
    }
    img_load(&im_init); /* leave the RAM at the initial image */
    return bad;
}

/* ---- the random sweeps ---- */
static u32 rng_state = (S31 | 0x2EE90u);
static u32 rng(void) {
    rng_state ^= rng_state << 13;
    rng_state ^= rng_state >> 17;
    rng_state ^= rng_state << 5;
    return rng_state;
}

static void put8(u32 off, u8 v) {
    ps1ram[off] = v;
}
static void put32(u32 off, u32 v) {
    memcpy(ps1ram + off, &v, 4);
}

static u32 rand_word(void) {
    switch (rng() % 5) {
    case 0:
        return 0;
    case 1:
        return 0xFFFFFFFFu;
    case 2:
        return rng();
    case 3:
        return rng() & rng();
    default:
        return rng() | rng();
    }
}

static u8 rand_flag_byte(void) {
    static const u8 v[] = {0x00, 0x01, 0x02, 0x03, 0x04, 0x80, 0x81, 0x7F, 0xFF, 0xFC};
    return (rng() & 1) ? v[rng() % sizeof(v)] : (u8)rng();
}

/* all records of all pools, as PS1 addresses: the freed record's address is what Contact_clear_carry_links compares */
static u32 rand_target(void) {
    switch (rng() % 9) {
    case 0:
        return A(P0(rng() % 2));
    case 1:
        return A(P1(rng() % 16));
    case 2:
        return A(P2(rng() % 4));
    case 3:
        return A(P3(rng() % 16));
    case 4:
        return A(P4(rng() % 32));
    case 5:
        return A(P5(rng() % 64));
    case 6:
        return A(P7(rng() % 16));
    case 7:
        return A(P8(rng() % 32));
    default:
        return A(P9(rng() % 11));
    }
}

static void setup_random(u32 tag, int dense) {
    u32 k, p, i;
    static const struct {
        u32 off, n, stride;
    } ALLP[] = {
        {0x000B51B0u, 2, 0x5F4u}, {0x0009F108u, 16, 0x3C0u}, {0x000C3580u, 4, 0x5A4u}, {0x000BFB20u, 16, 0x10Cu}, {0x0009CF88u, 32, 0x10Cu},
        {0x000A3B40u, 64, 0x48u}, {0x000A2D08u, 16, 0x24u}, {0x000BF118u, 32, 0x50u}, {0x000BBA90u, 11, 0x38u},
    };

    fill_ram(tag);
    for (k = 0; k < NALLWORDS; k++)
        put32(ALLWORDS[k], dense ? (rng() | rng() | S31) : rand_word());
    for (p = 0; p < 9; p++)
        for (i = 0; i < ALLP[p].n; i++) {
            u32 rec = ALLP[p].off + i * ALLP[p].stride;

            put8(rec, rand_flag_byte());
            if (p == 5 || (rng() & 3) == 0)
                put8(rec + 2, (rng() & 1) ? (u8)(0x7E + rng() % 4) : (u8)rng());
            put8(rec + 6, (u8)rng());
            if (p == 0 || p == 1 || p == 2 || p == 4) {
                put8(rec + 0x76, (rng() & 3) == 0 ? 0 : (u8)(1 + rng() % 255));
                put32(rec + 0xC0, (rng() % 10 < (dense ? 9u : 5u)) ? rand_target() : rng());
            }
        }
    /* the 11th title record's neighbour and the margins: live-looking bytes just beyond the pools */
    put8(P9(11), 0x03);
    put8(P8(32), 0x03);
}

static void sweep(u32 n, int dense) {
    u32 i;
    int bad = 0;

    for (i = 0; i < n; i++) {
        s32 mask = (s32)(rng() & 0x3FF), flags = (s32)rng();

        if ((rng() & 7) == 0)
            mask = (s32)rng();
        if ((rng() & 7) == 0)
            mask = 0x3FF;
        if ((rng() & 15) == 0)
            mask = (s32)(rng() & 0xFFFFFC00u);
        if (rng() & 1)
            flags |= 0x80;
        else
            flags &= ~0x80;
        setup_random(0x1000u + i + (dense ? 0x100000u : 0u), dense);
        img_save(&im_init);
        im_mod = im_init;
        oob = 0;
        cov_on = 1;
        model(&im_mod, mask, flags);
        cov_on = 0;
        if (oob)
            bad++;
        img_load(&im_init);
        Pool_apply_flags(mask, flags);
        img_save(&im_c);
        if (img_cmp("sweep", "the C", &im_mod, &im_c)) {
            fprintf(stderr, "Pool_apply_flags sweep case %u: mask 0x%X flags 0x%X\n", i, (u32)mask, (u32)flags);
            bad++;
        }
    }
    img_load(&im_init);
    FT_CHECK(bad == 0);
}

/* ---- the flawed models ---- */
static void run_flaws(void) {
    int f, r;
    static const char *const names[] = {
        "", "p4 live by the word only", "p5/p6 byte +2 sense swapped", "p0 kill does not clear its in-use bit", "",
        "p9 sets before the toggles", "p56 group word 0 always", "p7 kill also scans the holders",
    };

    for (f = 1; f < 8; f++) {
        int failing = 0;

        if (f == 4)
            continue;
        for (r = 0; r < (int)NROWS; r++) {
            fill_ram(0x777u + (u32)r);
            zero_words();
            img_save(&im_init);
            apply(&im_init, rows[r].pre);
            im_lit = im_init;
            apply(&im_lit, rows[r].post);
            im_mod = im_init;
            flaw = f;
            model(&im_mod, rows[r].mask, rows[r].flags);
            flaw = 0;
            if (img_differs(&im_lit, &im_mod))
                failing++;
        }
        if (failing == 0)
            fprintf(stderr, "Pool_apply_flags: the flawed model '%s' passes every literal row\n", names[f]);
        FT_CHECK(failing > 0);
    }
    img_load(&im_init);
}

void functest_Pool_apply_flags(void) {
    u32 r, bad = 0;
    int nrows_ok = 0;
    Cov *c = &cov;

    for (r = 0; r < NROWS; r++) {
        int b = run_row(&rows[r], 0x100u + r, 1);

        nrows_ok += b == 0;
        bad += (u32)b;
    }
    FT_CHECK(bad == 0);
    FT_CHECK(nrows_ok == (int)NROWS);

    run_flaws();

    /* the model-only control: the model on a row's scene and the literal image differ when the model is flawed (run_flaws), and the model's coverage counters
     * see the paths of the rows first */
    memset(&cov, 0, sizeof(cov));
    sweep(4000, 0);
    sweep(2500, 1);

    /* every path of the asm taken by the sweeps */
#define NEED(f) FT_CHECK(c->f >= 40)
    NEED(p0_kill);
    NEED(p0_hand);
    NEED(p1_kill);
    NEED(p1_hand);
    NEED(p2_kill);
    NEED(p2_hand);
    NEED(p3_kill);
    NEED(p3_hand);
    NEED(p4_kill_word);
    NEED(p4_kill_byte);
    NEED(p4_hand_word);
    NEED(p4_hand_byte);
    NEED(p4_dead);
    NEED(p5_kill);
    NEED(p5_kill_g1);
    NEED(p5_hand);
    NEED(p6_kill);
    NEED(p6_kill_g1);
    NEED(p6_hand);
    NEED(p56_skip_by_byte2);
    NEED(p56_dead);
    NEED(p7_kill);
    NEED(p7_hand);
    NEED(p8_kill);
    NEED(p8_hand);
    NEED(p9_dead);
    NEED(p9_kill);
    NEED(p9_x1);
    NEED(p9_x2);
    NEED(p9_o1);
    NEED(p9_o2);
    NEED(p9_hand);
    NEED(clear_hit);
    NEED(clear_skip_flag0);
    NEED(clear_skip_dead);
    NEED(clear_skip_dead_killed_p0);
    NEED(clear_skip_nomatch);
    NEED(f3a8_b0);
    NEED(f3a8_b1);
    NEED(f3a8_b2);
    NEED(f3a8_b3);
    NEED(mask_hi);
    NEED(mask_none);
#undef NEED
    printf("pc-functest: Pool_apply_flags: %zu rows, sweeps: kills p0..p9 %d/%d/%d/%d/%d+%d/%d+%d/%d/%d/%d, holder clears %d (skips: flag 0 %d, dead %d, "
           "after the player kill %d, no match %d)\n",
           NROWS, c->p0_kill, c->p1_kill, c->p2_kill, c->p3_kill, c->p4_kill_word, c->p4_kill_byte, c->p5_kill, c->p6_kill, c->p7_kill, c->p8_kill,
           c->p9_kill, c->clear_hit, c->clear_skip_flag0, c->clear_skip_dead, c->clear_skip_dead_killed_p0, c->clear_skip_nomatch);
}
