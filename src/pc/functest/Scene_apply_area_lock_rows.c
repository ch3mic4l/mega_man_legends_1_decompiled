/* DATA-OK: test fixtures, not game data. The hex literals are flag numbers, record offsets and byte masks derived by hand from the asm. */
/* Equivalence test of the FUNCTIONAL `Scene_apply_area_lock_rows` (src/main/game_8001DDE4.c): applies a row of up to eight (id, state) byte pairs to the scenario flags. The
 * callee Scene_update_paired_slot_flags (MATCHING, C) and, below it, func_8001DA8C and Sce_flag_clear (FUNCTIONAL, their own tests) are the real compiled game functions.
 * The expectation comes from the original asm, read instruction by instruction (Scene_apply_area_lock_rows.s and Scene_update_paired_slot_flags.s of the matching build's split):
 *
 *   - the arguments are two byte tables A (a0) and B (a1); a counter i starts at 0; each round reads the byte a = A[i] (unsigned): zero ENDS the whole function (the epilogue,
 *     not a skip) before B[i] is read; else b = B[i] (unsigned); b == 0xFF skips the call; else Scene_update_paired_slot_flags(a, b & 1, (b >> 1) & 1) is called; then A, B and i advance and the
 *     loop runs while i < 8 (a ninth pair is never read);
 *   - Scene_update_paired_slot_flags(a, p, q), p = bit 0 of b, q = bit 1: p != 0: set the flag 0x7E0 + a, then q != 0: set the flag 0x7C0 + a, q == 0: clear 0x7C0 + a;
 *     p == 0: clear 0x7E0 + a and clear 0x7C0 + a (q is not looked at). Setting a flag is the bit 0x80 >> (n & 7) of byte n >> 3 of Sce_flag ORed in, clearing it
 *     ANDs the complement; for these flag numbers (0x7C0..0x8BF) func_8001DA8C and Sce_flag_clear do nothing else (their lists and the sum are for the flags 0x500..0x57F
 *     and 0x2A / 0x51). The rows are applied in order: the flags of one row can overlap (a + 0x20 of one pair is the 0x7C0 + a of the next one's neighbour).
 *
 * Two independent expectations per case: (1) by construction: the flag image is the snapshot with the pairs applied one by one by arithmetic on the flag number, in a plain
 * loop that stops at the first zero id; (2) `asm_model()`, the asm's steps with its registers (s0, s2, s1 counter, s3 = 0xFF, the three argument registers of the callee,
 * the callee's two branches in its own order). Neither calls the C. Rows: hand-derived literal images (`lits`), and seeded random rows. The areas compared are the two
 * tables, the flag bytes around 0x7C0..0x8BF and the area of the scenario lists and sums (D_800B5300..), so a store at a wrong place, of a wrong width or an extra call
 * shows. The two table addresses are parameters of a case (TAB_A, TAB_B): the default is two separate places, and the literal rows and sweeps below also put A and/or B on the
 * flag bytes the calls change (and on each other), where a pair's flag changes alter a later id or state: the model and the construction load every id and state from the
 * evolving image in its round, and the flawed models that read the tables first (`flawed_preload`, `flawed_preload_b`) must end in another image (literal rows, and a
 * count over the sweeps). Reachability: not audited (the callers pass table pointers of the stage overlays); every byte value of both tables is tested. */
#include "functest.h"

#include "common.h"
#include "memmap.h"
#include "ps1ptr.h"
#include "runtime.h"

#include <stdio.h>
#include <string.h>
#include "scene.h"


#define TAB_A_SEP 0x001F4000u /* the default places of the two tables (any RAM place: the function takes pointers) */
#define TAB_B_SEP 0x001F4100u
#define TAB_LEN 0x20u
#define FLAG_BASE 0x000BE378u /* Sce_flag */
#define FLAG_LO (FLAG_BASE + 0xE0u)
#define FLAG_LEN 0x60u /* flag bytes 0xE0..0x13F: flags 0x700..0x9FF, covers 0x7C0..0x8BF */
#define LST_LO 0x000B5300u
#define LST_LEN 0x340u /* D_800B5300..D_800B563F: the sum byte D_800B531C, the lists Moji_scenario_short_list / Moji_scenario_list */

/* the places of the two tables of the case under test; a case may put them inside the flag bytes the calls change (and on each other) */
static u32 TAB_A = TAB_A_SEP, TAB_B = TAB_B_SEP;

static u8 shadow[PS1_RAM_SIZE];
static u8 tmp[PS1_RAM_SIZE];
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

/* the asm: Scene_apply_area_lock_rows's loop, Scene_update_paired_slot_flags inlined at its call with its a0 (id), a1 (p), a2 (q) and its two exits */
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

/* Flawed models, kept to show the checks reject them. Both read the tables before the flags of the earlier pairs are applied, where the asm loads A[i] and B[i] from the
 * evolving image in each round: `flawed_preload` takes all sixteen bytes first, `flawed_preload_b` only the states (the ids are read in their round). */
static void flawed_preload(u8 *img) {
    u8 a[8], b[8];
    u32 i;

    for (i = 0; i < 8; i++) {
        a[i] = img[TAB_A + i];
        b[i] = img[TAB_B + i];
    }
    for (i = 0; i < 8 && a[i] != 0; i++) {
        if (b[i] == 0xFF)
            continue;
        if (b[i] & 1) {
            set_flag(img, 0x7E0u + a[i]);
            if (b[i] & 2)
                set_flag(img, 0x7C0u + a[i]);
            else
                clr_flag(img, 0x7C0u + a[i]);
        } else {
            clr_flag(img, 0x7E0u + a[i]);
            clr_flag(img, 0x7C0u + a[i]);
        }
    }
}

static void flawed_preload_b(u8 *img) {
    u8 b[8];
    u32 i;

    for (i = 0; i < 8; i++)
        b[i] = img[TAB_B + i];
    for (i = 0; i < 8; i++) {
        u32 a = img[TAB_A + i];

        if (a == 0)
            break;
        if (b[i] == 0xFF)
            continue;
        if (b[i] & 1) {
            set_flag(img, 0x7E0u + a);
            if (b[i] & 2)
                set_flag(img, 0x7C0u + a);
            else
                clr_flag(img, 0x7C0u + a);
        } else {
            clr_flag(img, 0x7E0u + a);
            clr_flag(img, 0x7C0u + a);
        }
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
            fprintf(stderr, "Scene_apply_area_lock_rows: %s: flag byte +0x%X: got 0x%02X want 0x%02X (A %02X %02X %02X %02X %02X %02X %02X %02X B %02X %02X %02X %02X %02X %02X %02X %02X)\n",
                    what, 0xE0u + i, got[FLAG_LO + i], exp[FLAG_LO + i], ps1ram[TAB_A], ps1ram[TAB_A + 1], ps1ram[TAB_A + 2], ps1ram[TAB_A + 3], ps1ram[TAB_A + 4],
                    ps1ram[TAB_A + 5], ps1ram[TAB_A + 6], ps1ram[TAB_A + 7], ps1ram[TAB_B], ps1ram[TAB_B + 1], ps1ram[TAB_B + 2], ps1ram[TAB_B + 3], ps1ram[TAB_B + 4],
                    ps1ram[TAB_B + 5], ps1ram[TAB_B + 6], ps1ram[TAB_B + 7]);
            return;
        }
    fprintf(stderr, "Scene_apply_area_lock_rows: %s: a table or list byte differs\n", what);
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

static int preload_differs, preload_b_differs; /* cases (tables on the flag bytes) in which the flawed models end in another image than the asm */

/* a random case: the tables as given, the rest of each window random; the C against the asm model and the construction. The tables are at TAB_A / TAB_B. */
static void run_case(const u8 *a, const u8 *b) {
    int ok;

    prepare(a, b, 8, 8);
    copy_windows(shadow, ps1ram);
    copy_windows(want, ps1ram);
    asm_model(shadow);
    construct(want);
    FT_CHECK(windows_equal(shadow, want));
    copy_windows(tmp, ps1ram);
    flawed_preload(tmp);
    preload_differs += !windows_equal(tmp, want);
    copy_windows(tmp, ps1ram);
    flawed_preload_b(tmp);
    preload_b_differs += !windows_equal(tmp, want);

    Scene_apply_area_lock_rows(ps1ram + TAB_A, ps1ram + TAB_B);
    ncases++;

    ok = windows_equal(ps1ram, shadow);
    if (!ok)
        report("C vs asm model", ps1ram, shadow);
    FT_CHECK(ok);
}

/* a hand-derived row: the pairs, and the changes to the flag bytes as (byte index from Sce_flag, mask, 1 = OR / 0 = AND NOT) applied to the same initial image */
typedef struct {
    u8 a[8], b[8];
    int n;
    struct {
        u32 byte;
        u8 mask;
        int set;
    } ch[16];
    int nch;
    u32 ta, tb;          /* the tables' places as byte offsets from Sce_flag (0 = the default separate places) */
    int rejects_preload; /* the flawed preloading models must end in another image than the literal one */
} Lit;

static void run_lit(const Lit *l) {
    u32 i;
    int ok;

    TAB_A = l->ta ? FLAG_BASE + l->ta : TAB_A_SEP;
    TAB_B = l->tb ? FLAG_BASE + l->tb : TAB_B_SEP;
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
    if (l->rejects_preload) {
        /* the flawed models read the tables before the calls change them: they must not end in the literal image */
        copy_windows(tmp, ps1ram);
        flawed_preload(tmp);
        FT_CHECK(!windows_equal(tmp, want));
        copy_windows(tmp, ps1ram);
        flawed_preload_b(tmp);
        FT_CHECK(!windows_equal(tmp, want) || l->rejects_preload == 2);
    }

    Scene_apply_area_lock_rows(ps1ram + TAB_A, ps1ram + TAB_B);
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
    /* the same for a stray store into each table: the compared windows cover the table wherever it lies (a store in the flag window is caught by the flag bytes) */
    for (i = 0; i < 2; i++) {
        u32 at = (i ? TAB_B : TAB_A) + 3;

        copy_windows(tmp, ps1ram);
        tmp[at] ^= 0x01;
        FT_CHECK(!windows_equal(tmp, want));
    }
    TAB_A = TAB_A_SEP;
    TAB_B = TAB_B_SEP;
}

/* a row of pairs: ids mostly nonzero, in the few places that overlap the flags 0x7C0.. most often, states over all byte values with 0xFF common */
static void gen_row(u8 *a, u8 *b) {
    u32 j;

    for (j = 0; j < 8; j++) {
        u32 k = rng() % 8;

        a[j] = (u8)(k == 0 ? 0x20u * (rng() % 8) + 0x20u : k == 1 ? 0xFFu : k == 2 ? 0x80u : 1u + rng() % 255u);
        if (a[j] == 0)
            a[j] = 0x20;
        k = rng() % 6;
        b[j] = (u8)(k == 0 ? 0xFFu : k == 1 ? (u32)(rng() & 3u) : k == 2 ? 0xFEu : (u32)rng());
    }
}

void functest_Scene_apply_area_lock_rows(void) {
    /* flag n: byte n >> 3 of Sce_flag, mask 0x80 >> (n & 7): 0x7C0 = byte 0xF8, 0x7E0 = byte 0xFC, 0x800 = byte 0x100 */
    static const Lit lits[] = {
        /* (5,3): set 0x7E5 (byte 0xFC bit 0x04) and 0x7C5 (byte 0xF8 bit 0x04); (6,1): set 0x7E6 (byte 0xFC, 0x02), clear 0x7C6 (byte 0xF8, 0x02); then id 0 stops */
        {{5, 6, 0, 9, 9, 9, 9, 9}, {3, 1, 3, 3, 3, 3, 3, 3}, 8, {{0xFC, 0x04, 1}, {0xF8, 0x04, 1}, {0xFC, 0x02, 1}, {0xF8, 0x02, 0}}, 4, 0, 0, 0},
        /* (7,0xFF): skipped; (8,0): clear 0x7E8 (byte 0xFD, 0x80) and 0x7C8 (byte 0xF9, 0x80); (9,2): bit 0 clear, so q is ignored: clear 0x7E9 (byte 0xFD, 0x40) and 0x7C9 (byte 0xF9, 0x40) */
        {{7, 8, 9, 0, 1, 1, 1, 1}, {0xFF, 0, 2, 3, 3, 3, 3, 3}, 8, {{0xFD, 0x80, 0}, {0xF9, 0x80, 0}, {0xFD, 0x40, 0}, {0xF9, 0x40, 0}}, 4, 0, 0, 0},
        /* the first id is zero: nothing, whatever B holds */
        {{0, 1, 2, 3, 4, 5, 6, 7}, {3, 3, 3, 3, 3, 3, 3, 3}, 8, {{0, 0, 0}}, 0, 0, 0, 0},
        /* all eight pairs run, a ninth would not: ids 1..8 with state 3: set 0x7E1..0x7E8 (byte 0xFC bits 0x40 0x20 0x10 0x08 0x04 0x02 0x01, byte 0xFD bit 0x80) and 0x7C1..0x7C8 (byte 0xF8 and 0xF9 the same) */
        {{1, 2, 3, 4, 5, 6, 7, 8}, {3, 3, 3, 3, 3, 3, 3, 3}, 8,
         {{0xFC, 0x40, 1}, {0xFC, 0x20, 1}, {0xFC, 0x10, 1}, {0xFC, 0x08, 1}, {0xFC, 0x04, 1}, {0xFC, 0x02, 1}, {0xFC, 0x01, 1}, {0xFD, 0x80, 1},
          {0xF8, 0x40, 1}, {0xF8, 0x20, 1}, {0xF8, 0x10, 1}, {0xF8, 0x08, 1}, {0xF8, 0x04, 1}, {0xF8, 0x02, 1}, {0xF8, 0x01, 1}, {0xF9, 0x80, 1}},
         16, 0, 0, 0},
        /* overlap in order: (0x10,1) sets 0x7F0 (byte 0xFE, 0x80) and clears 0x7D0 (byte 0xFA, 0x80); (0x20,0) clears 0x800 (byte 0x100, 0x80) and 0x7E0 (byte 0xFC, 0x80);
         * (0x30,3) sets 0x810 (byte 0x102, 0x80) and 0x7F0 (byte 0xFE, 0x80) again */
        {{0x10, 0x20, 0x30, 0, 5, 5, 5, 5}, {1, 0, 3, 3, 3, 3, 3, 3}, 8,
         {{0xFE, 0x80, 1}, {0xFA, 0x80, 0}, {0x100, 0x80, 0}, {0xFC, 0x80, 0}, {0x102, 0x80, 1}, {0xFE, 0x80, 1}},
         6, 0, 0, 0},
        /* the largest id: (0xFF,3): set 0x8DF (byte 0x11B, 0x01) and 0x8BF (byte 0x117, 0x01); (0xFF,0xFE): bit 0 clear: clear 0x8DF and 0x8BF; the byte 0xFE state skips nothing */
        {{0xFF, 0xFF, 0, 0, 0, 0, 0, 0}, {3, 0xFE, 0, 0, 0, 0, 0, 0}, 8, {{0x11B, 0x01, 1}, {0x117, 0x01, 1}, {0x11B, 0x01, 0}, {0x117, 0x01, 0}}, 4, 0, 0, 0},
        /* state 0xFD: bit 0 set, bit 1 clear, not 0xFF: set 0x7E0 + 0x80 = 0x860 (byte 0x10C, 0x80), clear 0x7C0 + 0x80 = 0x840 (byte 0x108, 0x80) */
        {{0x80, 0, 0, 0, 0, 0, 0, 0}, {0xFD, 0, 0, 0, 0, 0, 0, 0}, 8, {{0x10C, 0x80, 1}, {0x108, 0x80, 0}}, 2, 0, 0, 0},
        /* The tables on the flag bytes the calls change (A at byte 0xFC..0x103 = flags 0x7E0..0x81F, B at 0xF8..0xFF = flags 0x7C0..0x7FF); the pairs are read in their round.
         * A on the flags: A = 8, 1, 0..: (8,3) sets 0x7E8 (byte 0xFD, 0x80), which is A[1]: 1 becomes 0x81 (129), and 0x7C8 (byte 0xF9, 0x80); the next pair is (0x81,3):
         * set 0x7E0 + 0x81 = 0x861 (byte 0x10C, 0x40) and 0x7C0 + 0x81 = 0x841 (byte 0x108, 0x40); A[2] = 0 ends. (A preload would run id 1 and change other bytes.) */
        {{8, 1, 0, 0, 0, 0, 0, 0}, {3, 3, 3, 3, 3, 3, 3, 3}, 8, {{0xFD, 0x80, 1}, {0xF9, 0x80, 1}, {0x10C, 0x40, 1}, {0x108, 0x40, 1}}, 4, 0xFC, 0, 2},
        /* B on the flags: (0x39,3) sets 0x819 (byte 0x103, 0x40) and 0x7F9 (byte 0xFF, 0x40), which is B[7]: 0xBF becomes 0xFF, so the last pair (5, B[7]) is skipped; the pairs 1..6
         * have state 0xFF (skipped). (A preload would run (5,0xBF): set 0x7E5, 0x7C5.) */
        {{0x39, 1, 1, 1, 1, 1, 1, 5}, {3, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xBF}, 8, {{0x103, 0x40, 1}, {0xFF, 0x40, 1}}, 2, 0, 0xF8, 1},
        /* A on the flags, the id after a set becomes nonzero: A = 8, 0, 0..: (8,3) sets 0x7E8 (byte 0xFD, 0x80) = A[1] 0x80, and 0x7C8 (byte 0xF9, 0x80); (0x80,3) sets 0x860 (byte 0x10C, 0x80)
         * and 0x840 (byte 0x108, 0x80); A[2] = 0 ends. (A preload ends after the first pair.) */
        {{8, 0, 0, 0, 0, 0, 0, 0}, {3, 3, 3, 3, 3, 3, 3, 3}, 8, {{0xFD, 0x80, 1}, {0xF9, 0x80, 1}, {0x10C, 0x80, 1}, {0x108, 0x80, 1}}, 4, 0xFC, 0, 2},
        /* A on the flags, the id after a clear becomes zero: A = 8, 0x80 x7, B = 0, 3..: (8,0) clears 0x7E8 (byte 0xFD, 0x80): A[1] = 0, and 0x7C8 (byte 0xF9, 0x80); A[1] = 0 ends the row.
         * (A preload runs seven more pairs with id 0x80.) */
        {{8, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80}, {0, 3, 3, 3, 3, 3, 3, 3}, 8, {{0xFD, 0x80, 0}, {0xF9, 0x80, 0}}, 2, 0xFC, 0, 2},
        /* B on the flags, the state after a clear: B at byte 0xFC..0x103 = 0, 0xFF, ..; A = 8, 5, 0: (8,0) clears 0x7E8 (byte 0xFD, 0x80) = B[1]: 0xFF becomes 0x7F, and 0x7C8 (byte 0xF9,
         * 0x80); (5, 0x7F) runs now: set 0x7E5 (byte 0xFC, 0x04) and 0x7C5 (byte 0xF8, 0x04); A[2] = 0 ends. (B preload skips (5,0xFF).) */
        {{8, 5, 0, 0, 0, 0, 0, 0}, {0, 0xFF, 3, 3, 3, 3, 3, 3}, 8, {{0xFD, 0x80, 0}, {0xF9, 0x80, 0}, {0xFC, 0x04, 1}, {0xF8, 0x04, 1}}, 4, 0, 0xFC, 1},
    };
    u8 a[8], b[8];
    u32 i;

    for (i = 0; i < sizeof(lits) / sizeof(lits[0]); i++)
        run_lit(&lits[i]);

    /* random rows: ids mostly nonzero (a zero ends the row), states over all byte values with 0xFF common, ids chosen to overlap */
    for (i = 0; i < 20000; i++) {
        u32 stop = rng() % 12;

        gen_row(a, b);
        if (stop < 8)
            a[stop] = 0;
        run_case(a, b);
    }
    FT_CHECK(ncases > 20000);

    /* directed sweeps: the tables on the flag bytes the calls change, at every place of the grid 0xF0..0x118 step 2 for each (A at 0xF8..0x103 is flags 0x7C0..0x81F, B likewise;
     * the places overlap the flags 0x7C0..0x81F that ids 1..0xFF reach through 0x7C0 + id and 0x7E0 + id), including A on B */
    {
        int n0 = ncases;
        u32 ta, tb;

        for (ta = 0xF0; ta <= 0x118; ta += 2)
            for (tb = 0xF0; tb <= 0x118; tb += 2)
                for (i = 0; i < 40; i++) {
                    u32 stop = rng() % 12;

                    TAB_A = FLAG_BASE + ta;
                    TAB_B = FLAG_BASE + tb;
                    gen_row(a, b);
                    if (stop < 8)
                        a[stop] = 0;
                    run_case(a, b);
                }
        TAB_A = TAB_A_SEP;
        TAB_B = TAB_B_SEP;
        FT_CHECK(ncases - n0 == 21 * 21 * 40);
        /* the flawed models that read the tables before the calls run end in another image in a large share of them: they are rejected here */
        FT_CHECK(preload_differs > 2000);
        FT_CHECK(preload_b_differs > 1000);
    }
    /* A on B at every offset (tables on each other, off the flag bytes) */
    for (i = 0; i < 8; i++) {
        u32 j2;

        for (j2 = 0; j2 < 200; j2++) {
            TAB_A = TAB_A_SEP;
            TAB_B = TAB_A_SEP + i;
            gen_row(a, b);
            run_case(a, b);
        }
    }
    TAB_B = TAB_B_SEP;
}
