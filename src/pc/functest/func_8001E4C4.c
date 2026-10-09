/* DATA-OK: test fixtures, not game data. The hex literals are flag numbers, record offsets and byte masks derived by hand from the asm. */
/* Equivalence test of the FUNCTIONAL `func_8001E4C4` (src/main/game_80017618.c): applies a row of up to eight (id, state) byte pairs to the scenario flags. The
 * callee func_8001E460 (MATCHING, C) and, below it, func_8001DA8C and func_8001DCD0 (FUNCTIONAL, their own tests) are the real compiled game functions.
 * The expectation comes from the original asm, read instruction by instruction (func_8001E4C4.s and func_8001E460.s of the matching build's split):
 *
 *   - the arguments are two byte tables A (a0) and B (a1); a counter i starts at 0; each round reads the byte a = A[i] (unsigned): zero ENDS the whole function (the epilogue,
 *     not a skip) before B[i] is read; else b = B[i] (unsigned); b == 0xFF skips the call; else func_8001E460(a, b & 1, (b >> 1) & 1) is called; then A, B and i advance and the
 *     loop runs while i < 8 (a ninth pair is never read);
 *   - func_8001E460(a, p, q), p = bit 0 of b, q = bit 1: p != 0: set the flag 0x7E0 + a, then q != 0: set the flag 0x7C0 + a, q == 0: clear 0x7C0 + a;
 *     p == 0: clear 0x7E0 + a and clear 0x7C0 + a (q is not looked at). Setting a flag is the bit 0x80 >> (n & 7) of byte n >> 3 of D_800BE378 ORed in, clearing it
 *     ANDs the complement; for these flag numbers (0x7C0..0x8BF) func_8001DA8C and func_8001DCD0 do nothing else (their lists and the sum are for the flags 0x500..0x57F
 *     and 0x2A / 0x51). The rows are applied in order: the flags of one row can overlap (a + 0x20 of one pair is the 0x7C0 + a of the next one's neighbour).
 *
 * Two independent expectations per case: (1) by construction: the flag image is the snapshot with the pairs applied one by one by arithmetic on the flag number, in a plain
 * loop that stops at the first zero id; (2) `asm_model()`, the asm's steps with its registers (s0, s2, s1 counter, s3 = 0xFF, the three argument registers of the callee,
 * the callee's two branches in its own order). Neither calls the C. Rows: hand-derived literal images (`lits`), and seeded random rows. The areas compared are the two
 * tables, the flag bytes around 0x7C0..0x8BF and the area of the scenario lists and sums (D_800B5300..), so a store at a wrong place, of a wrong width or an extra call
 * shows. Reachability: not audited (the callers pass table pointers of the stage overlays); every byte value of both tables is tested. */
#include "functest.h"

#include "common.h"
#include "memmap.h"
#include "ps1ptr.h"
#include "runtime.h"

#include <stdio.h>
#include <string.h>

void func_8001E4C4(u8 *arg0, u8 *arg1);

#define TAB_A 0x001F4000u /* the two tables (any RAM place: the function takes pointers) */
#define TAB_B 0x001F4100u
#define TAB_LEN 0x20u
#define FLAG_BASE 0x000BE378u /* D_800BE378 */
#define FLAG_LO (FLAG_BASE + 0xE0u)
#define FLAG_LEN 0x60u /* flag bytes 0xE0..0x13F: flags 0x700..0x9FF, covers 0x7C0..0x8BF */
#define LST_LO 0x000B5300u
#define LST_LEN 0x340u /* D_800B5300..D_800B563F: the sum byte D_800B531C, the lists D_800B5600 / D_800B5604 */

static u8 shadow[PS1_RAM_SIZE];
static u8 want[PS1_RAM_SIZE];

static u32 rng_state = 0x1E4C4u;
static u32 rng(void) {
    rng_state ^= rng_state << 13;
    rng_state ^= rng_state >> 17;
    rng_state ^= rng_state << 5;
    return rng_state;
}

static void set_flag(u8 *img, u32 n) {
    img[FLAG_BASE + (n >> 3)] |= (u8)(0x80u >> (n & 7));
}
static void clr_flag(u8 *img, u32 n) {
    img[FLAG_BASE + (n >> 3)] &= (u8)~(0x80u >> (n & 7));
}

/* by construction */
static void construct(u8 *img) {
    u32 i;

    for (i = 0; i < 8; i++) {
        u32 a = img[TAB_A + i], b = img[TAB_B + i];

        if (a == 0)
            break;
        if (b == 0xFF)
            continue;
        if (b & 1) {
            set_flag(img, 0x7E0u + a);
            if (b & 2)
                set_flag(img, 0x7C0u + a);
            else
                clr_flag(img, 0x7C0u + a);
        } else {
            clr_flag(img, 0x7E0u + a);
            clr_flag(img, 0x7C0u + a);
        }
    }
}

/* the asm: func_8001E4C4's loop, func_8001E460 inlined at its call with its a0 (id), a1 (p), a2 (q) and its two exits */
static void asm_model(u8 *img) {
    u32 s0 = TAB_A, s2 = TAB_B, s1 = 0, s3 = 0xFF;

    for (;;) {
        u32 a0 = img[s0], a1, a2;

        if (a0 == 0)
            return;
        a1 = img[s2];
        a2 = a1 & 0xFF;
        if (a2 != s3) {
            u32 sv = a0, q;

            a1 = a1 & 1;
            a2 = a2 >> 1;
            a2 = a2 & 1;
            q = a2;
            if (a1 == 0)
                goto clear_both;
            set_flag(img, sv + 0x7E0u);
            if (q == 0)
                goto clear_second;
            set_flag(img, sv + 0x7C0u);
            goto next;
        clear_both:
            clr_flag(img, sv + 0x7E0u);
        clear_second:
            clr_flag(img, sv + 0x7C0u);
        }
    next:
        s1 = s1 + 1;
        s2 = s2 + 1;
        if (!((s32)s1 < 8))
            return;
        s0 = s0 + 1;
    }
}

static int ncases;

static void copy_windows(u8 *to, const u8 *from) {
    memcpy(to + TAB_A, from + TAB_A, TAB_LEN);
    memcpy(to + TAB_B, from + TAB_B, TAB_LEN);
    memcpy(to + FLAG_LO, from + FLAG_LO, FLAG_LEN);
    memcpy(to + LST_LO, from + LST_LO, LST_LEN);
}

static int windows_equal(const u8 *x, const u8 *y) {
    return memcmp(x + TAB_A, y + TAB_A, TAB_LEN) == 0 && memcmp(x + TAB_B, y + TAB_B, TAB_LEN) == 0 && memcmp(x + FLAG_LO, y + FLAG_LO, FLAG_LEN) == 0 &&
           memcmp(x + LST_LO, y + LST_LO, LST_LEN) == 0;
}

static void report(const char *what, const u8 *got, const u8 *exp) {
    u32 i;

    for (i = 0; i < FLAG_LEN; i++)
        if (got[FLAG_LO + i] != exp[FLAG_LO + i]) {
            fprintf(stderr, "func_8001E4C4: %s: flag byte +0x%X: got 0x%02X want 0x%02X (A %02X %02X %02X %02X %02X %02X %02X %02X B %02X %02X %02X %02X %02X %02X %02X %02X)\n",
                    what, 0xE0u + i, got[FLAG_LO + i], exp[FLAG_LO + i], ps1ram[TAB_A], ps1ram[TAB_A + 1], ps1ram[TAB_A + 2], ps1ram[TAB_A + 3], ps1ram[TAB_A + 4],
                    ps1ram[TAB_A + 5], ps1ram[TAB_A + 6], ps1ram[TAB_A + 7], ps1ram[TAB_B], ps1ram[TAB_B + 1], ps1ram[TAB_B + 2], ps1ram[TAB_B + 3], ps1ram[TAB_B + 4],
                    ps1ram[TAB_B + 5], ps1ram[TAB_B + 6], ps1ram[TAB_B + 7]);
            return;
        }
    fprintf(stderr, "func_8001E4C4: %s: a table or list byte differs\n", what);
}

/* the image the case starts from: random everywhere in the windows (the flag bytes mixed ones and zeros), then the tables as given */
static void prepare(const u8 *a, const u8 *b, int a8, int b8) {
    u32 i;

    for (i = 0; i < TAB_LEN; i++) {
        ps1ram[TAB_A + i] = (u8)rng();
        ps1ram[TAB_B + i] = (u8)rng();
    }
    for (i = 0; i < FLAG_LEN; i++)
        ps1ram[FLAG_LO + i] = (u8)rng();
    for (i = 0; i < LST_LEN; i++)
        ps1ram[LST_LO + i] = (u8)rng();
    for (i = 0; i < (u32)a8; i++)
        ps1ram[TAB_A + i] = a[i];
    for (i = 0; i < (u32)b8; i++)
        ps1ram[TAB_B + i] = b[i];
}

/* a random case: the tables as given, the rest of each window random; the C against the asm model and the construction */
static void run_case(const u8 *a, const u8 *b) {
    int ok;

    prepare(a, b, 8, 8);
    copy_windows(shadow, ps1ram);
    copy_windows(want, ps1ram);
    asm_model(shadow);
    construct(want);
    FT_CHECK(windows_equal(shadow, want));

    func_8001E4C4(ps1ram + TAB_A, ps1ram + TAB_B);
    ncases++;

    ok = windows_equal(ps1ram, shadow);
    if (!ok)
        report("C vs asm model", ps1ram, shadow);
    FT_CHECK(ok);
}

/* a hand-derived row: the pairs, and the changes to the flag bytes as (byte index from D_800BE378, mask, 1 = OR / 0 = AND NOT) applied to the same initial image */
typedef struct {
    u8 a[8], b[8];
    int n;
    struct {
        u32 byte;
        u8 mask;
        int set;
    } ch[16];
    int nch;
} Lit;

static void run_lit(const Lit *l) {
    u32 i;
    int ok;

    prepare(l->a, l->b, 8, 8);
    copy_windows(want, ps1ram);
    /* the literal image: the snapshot plus only the listed changes */
    for (i = 0; i < (u32)l->nch; i++) {
        u8 *p = &want[FLAG_BASE + l->ch[i].byte];

        if (l->ch[i].set)
            *p |= l->ch[i].mask;
        else
            *p &= (u8)~l->ch[i].mask;
    }
    copy_windows(shadow, ps1ram);
    asm_model(shadow);
    FT_CHECK(windows_equal(shadow, want));

    func_8001E4C4(ps1ram + TAB_A, ps1ram + TAB_B);
    ncases++;
    ok = windows_equal(ps1ram, want);
    if (!ok)
        report("C vs literal image", ps1ram, want);
    FT_CHECK(ok);
    /* the collateral-store control: the same stray store in the C result and in the model's result is still rejected by the literal image */
    {
        u8 c[FLAG_LEN], m[FLAG_LEN];

        memcpy(c, ps1ram + FLAG_LO, FLAG_LEN);
        memcpy(m, shadow + FLAG_LO, FLAG_LEN);
        c[FLAG_LEN / 2] ^= 0x5A;
        m[FLAG_LEN / 2] ^= 0x5A;
        FT_CHECK(memcmp(c, m, FLAG_LEN) == 0 && memcmp(c, want + FLAG_LO, FLAG_LEN) != 0);
    }
}

void functest_func_8001E4C4(void) {
    /* flag n: byte n >> 3 of D_800BE378, mask 0x80 >> (n & 7): 0x7C0 = byte 0xF8, 0x7E0 = byte 0xFC, 0x800 = byte 0x100 */
    static const Lit lits[] = {
        /* (5,3): set 0x7E5 (byte 0xFC bit 0x04) and 0x7C5 (byte 0xF8 bit 0x04); (6,1): set 0x7E6 (byte 0xFC, 0x02), clear 0x7C6 (byte 0xF8, 0x02); then id 0 stops */
        {{5, 6, 0, 9, 9, 9, 9, 9}, {3, 1, 3, 3, 3, 3, 3, 3}, 8, {{0xFC, 0x04, 1}, {0xF8, 0x04, 1}, {0xFC, 0x02, 1}, {0xF8, 0x02, 0}}, 4},
        /* (7,0xFF): skipped; (8,0): clear 0x7E8 (byte 0xFD, 0x80) and 0x7C8 (byte 0xF9, 0x80); (9,2): bit 0 clear, so q is ignored: clear 0x7E9 (byte 0xFD, 0x40) and 0x7C9 (byte 0xF9, 0x40) */
        {{7, 8, 9, 0, 1, 1, 1, 1}, {0xFF, 0, 2, 3, 3, 3, 3, 3}, 8, {{0xFD, 0x80, 0}, {0xF9, 0x80, 0}, {0xFD, 0x40, 0}, {0xF9, 0x40, 0}}, 4},
        /* the first id is zero: nothing, whatever B holds */
        {{0, 1, 2, 3, 4, 5, 6, 7}, {3, 3, 3, 3, 3, 3, 3, 3}, 8, {{0, 0, 0}}, 0},
        /* all eight pairs run, a ninth would not: ids 1..8 with state 3: set 0x7E1..0x7E8 (byte 0xFC bits 0x40 0x20 0x10 0x08 0x04 0x02 0x01, byte 0xFD bit 0x80) and 0x7C1..0x7C8 (byte 0xF8 and 0xF9 the same) */
        {{1, 2, 3, 4, 5, 6, 7, 8}, {3, 3, 3, 3, 3, 3, 3, 3}, 8,
         {{0xFC, 0x40, 1}, {0xFC, 0x20, 1}, {0xFC, 0x10, 1}, {0xFC, 0x08, 1}, {0xFC, 0x04, 1}, {0xFC, 0x02, 1}, {0xFC, 0x01, 1}, {0xFD, 0x80, 1},
          {0xF8, 0x40, 1}, {0xF8, 0x20, 1}, {0xF8, 0x10, 1}, {0xF8, 0x08, 1}, {0xF8, 0x04, 1}, {0xF8, 0x02, 1}, {0xF8, 0x01, 1}, {0xF9, 0x80, 1}},
         16},
        /* overlap in order: (0x10,1) sets 0x7F0 (byte 0xFE, 0x80) and clears 0x7D0 (byte 0xFA, 0x80); (0x20,0) clears 0x800 (byte 0x100, 0x80) and 0x7E0 (byte 0xFC, 0x80);
         * (0x30,3) sets 0x810 (byte 0x102, 0x80) and 0x7F0 (byte 0xFE, 0x80) again */
        {{0x10, 0x20, 0x30, 0, 5, 5, 5, 5}, {1, 0, 3, 3, 3, 3, 3, 3}, 8,
         {{0xFE, 0x80, 1}, {0xFA, 0x80, 0}, {0x100, 0x80, 0}, {0xFC, 0x80, 0}, {0x102, 0x80, 1}, {0xFE, 0x80, 1}},
         6},
        /* the largest id: (0xFF,3): set 0x8DF (byte 0x11B, 0x01) and 0x8BF (byte 0x117, 0x01); (0xFF,0xFE): bit 0 clear: clear 0x8DF and 0x8BF; the byte 0xFE state skips nothing */
        {{0xFF, 0xFF, 0, 0, 0, 0, 0, 0}, {3, 0xFE, 0, 0, 0, 0, 0, 0}, 8, {{0x11B, 0x01, 1}, {0x117, 0x01, 1}, {0x11B, 0x01, 0}, {0x117, 0x01, 0}}, 4},
        /* state 0xFD: bit 0 set, bit 1 clear, not 0xFF: set 0x7E0 + 0x80 = 0x860 (byte 0x10C, 0x80), clear 0x7C0 + 0x80 = 0x840 (byte 0x108, 0x80) */
        {{0x80, 0, 0, 0, 0, 0, 0, 0}, {0xFD, 0, 0, 0, 0, 0, 0, 0}, 8, {{0x10C, 0x80, 1}, {0x108, 0x80, 0}}, 2},
    };
    u8 a[8], b[8];
    u32 i, j;

    for (i = 0; i < sizeof(lits) / sizeof(lits[0]); i++)
        run_lit(&lits[i]);

    /* random rows: ids mostly nonzero (a zero ends the row), states over all byte values with 0xFF common, ids chosen to overlap */
    for (i = 0; i < 20000; i++) {
        u32 stop = rng() % 12;

        for (j = 0; j < 8; j++) {
            u32 k = rng() % 8;

            a[j] = (u8)(k == 0 ? 0x20u * (rng() % 8) + 0x20u : k == 1 ? 0xFFu : k == 2 ? 0x80u : 1u + rng() % 255u);
            if (a[j] == 0)
                a[j] = 0x20;
            k = rng() % 6;
            b[j] = (u8)(k == 0 ? 0xFFu : k == 1 ? (u32)(rng() & 3u) : k == 2 ? 0xFEu : (u32)rng());
        }
        if (stop < 8)
            a[stop] = 0;
        run_case(a, b);
    }
    FT_CHECK(ncases > 20000);
}
