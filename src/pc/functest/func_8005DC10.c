/* Equivalence test of `func_8005DC10` (src/main/game_800485E4.c, MATCHING since m7-swfix18): looks the current stage (Game_stage, two signed bytes) up in the
 * stage table D_8008D19C (64 rows of 12 bytes) and, on a hit with a nonzero argument, records it. Title rung of `build/pc/fncov/default.json`.
 * The expectation comes from the original asm, read instruction by instruction (func_8005DC10.s of the matching build's split):
 *
 *   - D_80098004 is stored 0 first, before anything is looked at; a zero argument then returns at once (the other three words are not written);
 *   - the loop runs rows i = 0..63 (the counter compared signed with 0x40 after the increment), the row cursor advancing 0xC, entered at row 0;
 *   - in row i the byte at +0 is loaded UNSIGNED and compared with 0xFF first: equal ends the search with no hit (the byte at +1 is not looked at;
 *     a row whose +0 is 0xFF ends the table whatever else it holds, and rows after it are never seen);
 *   - then it is compared with Game_stage[0], which is loaded SIGNED (sign-extended), so a Game_stage byte of 0x80..0xFE never equals any table
 *     byte (the table byte is 0..0xFF, the stage byte negative); and byte +1 (unsigned) with Game_stage[1] (signed) the same way; a row whose +0
 *     matches and +1 does not goes on to the next row;
 *   - a hit loads the word at row + 4, then stores D_80098004 = 3, D_8009878C = the argument, D_80098794 = the row index i, D_8009882C = the word;
 *     the first matching row wins (later rows are never read);
 *   - a search that ends without a hit (terminator or 64 rows) leaves D_80098004 = 0 and the other three words alone; row 64 is never read.
 *
 * Two independent expectations: (1) by construction: the expected result is computed by a plain search over the 64 rows (terminator test, then
 * the stage compare with the stage bytes widened as signed) written separately from the asm's shape, outputs compared as words; (2) `asm_model()`
 * runs the asm's loop. Neither calls the C. Synthetic data in `ps1ram` at the symbols' offsets: the table (and the rows after it), Game_stage
 * and the four result words, which hold sentinels before the call. The table and its margins must be unchanged after the call. */
#include "functest.h"

#include "common.h"
#include "memmap.h"
#include "ps1ptr.h"
#include "runtime.h"

#include <stdio.h>
#include <string.h>

#define SIGN_BIT (1u << 31) /* a 32-bit value, not an address */

void func_8005DC10(s32 arg0);

#define TAB_OFF 0x0008D19Cu /* D_8008D19C: 64 rows of 12 bytes (+0 stage, +1 sub-stage, +4 a word) */
#define NROW 64
#define ROW 12u
#define TAB_LEN (NROW * ROW)
#define MARGIN 0x40u        /* the row after the table, and the bytes before it, are data the function must not read or change */
#define STAGE_OFF 0x000C1B60u /* Game_stage: two signed bytes */
#define O_FLAG 0x00098004u    /* D_80098004 */
#define O_ARG 0x0009878Cu     /* D_8009878C */
#define O_IDX 0x00098794u     /* D_80098794 */
#define O_WORD 0x0009882Cu    /* D_8009882C */

#define SENT_FLAG 0x5AFE0001u
#define SENT_ARG 0x5AFE0002u
#define SENT_IDX 0x5AFE0003u
#define SENT_WORD 0x5AFE0004u

static u8 tab[MARGIN + TAB_LEN + MARGIN]; /* the image as written (margins included) */

static u32 rng_state = 0x5DC10u;
static u32 rng(void) {
    rng_state ^= rng_state << 13;
    rng_state ^= rng_state >> 17;
    rng_state ^= rng_state << 5;
    return rng_state;
}

static void put32(u32 off, u32 v) {
    memcpy(ps1ram + off, &v, 4);
}

static u32 get32(u32 off) {
    u32 v;
    memcpy(&v, ps1ram + off, 4);
    return v;
}

typedef struct {
    u32 flag, arg, idx, word;
} Out;

/* the asm's loop, registers as in the listing */
static Out asm_model(s32 arg0, s8 st0, s8 st1) {
    Out o = {0, SENT_ARG, SENT_IDX, SENT_WORD};
    s32 i;
    u32 off;

    if (arg0 == 0)
        return o;
    for (i = 0, off = 0; i < 0x40; i++, off += 0xC) {
        s32 v3 = tab[MARGIN + off];                        /* lbu */
        if (v3 == 0xFF)
            return o;
        if (v3 != (s32)st0)                                 /* signed byte load, sign-extended */
            continue;
        if ((s32)tab[MARGIN + off + 1] != (s32)st1)         /* lbu against lb */
            continue;
        memcpy(&o.word, tab + MARGIN + off + 4, 4);
        o.flag = 3;
        o.arg = (u32)arg0;
        o.idx = (u32)i;
        return o;
    }
    return o;
}

/* by construction: the first row, before a terminator, whose two bytes equal the stage's two bytes read as unsigned values 0..255 when the
 * stage byte is 0..127 (a negative stage byte is a value no table byte has) */
static Out by_construction(s32 arg0, s8 st0, s8 st1) {
    Out o = {0, SENT_ARG, SENT_IDX, SENT_WORD};
    int row;

    if (arg0 == 0)
        return o;
    for (row = 0; row < NROW; row++) {
        const u8 *r = tab + MARGIN + (u32)row * ROW;

        if (r[0] == 0xFF)
            break; /* the end of the table */
        if (st0 >= 0 && st1 >= 0 && r[0] == (u8)st0 && r[1] == (u8)st1) {
            memcpy(&o.word, r + 4, 4);
            o.flag = 3;
            o.arg = (u32)arg0;
            o.idx = (u32)row;
            break;
        }
    }
    return o;
}

static int same(Out a, Out b) {
    return a.flag == b.flag && a.arg == b.arg && a.idx == b.idx && a.word == b.word;
}

static void load_table(void) {
    memcpy(ps1ram + TAB_OFF - MARGIN, tab, sizeof(tab));
}

static void run_case(s32 arg0, s8 st0, s8 st1) {
    Out want = by_construction(arg0, st0, st1);
    Out am = asm_model(arg0, st0, st1);
    Out got;
    int ok;

    FT_CHECK(same(want, am));
    load_table();
    ps1ram[STAGE_OFF] = (u8)st0;
    ps1ram[STAGE_OFF + 1] = (u8)st1;
    put32(O_FLAG, SENT_FLAG);
    put32(O_ARG, SENT_ARG);
    put32(O_IDX, SENT_IDX);
    put32(O_WORD, SENT_WORD);

    func_8005DC10(arg0);

    got.flag = get32(O_FLAG);
    got.arg = get32(O_ARG);
    got.idx = get32(O_IDX);
    got.word = get32(O_WORD);
    ok = same(want, got);
    if (!ok)
        fprintf(stderr, "func_8005DC10(%d, stage %d/%d): got flag %u arg 0x%X idx %u word 0x%X, want flag %u arg 0x%X idx %u word 0x%X\n", arg0, st0,
                st1, got.flag, got.arg, got.idx, got.word, want.flag, want.arg, want.idx, want.word);
    FT_CHECK(ok);
    FT_CHECK(memcmp(ps1ram + TAB_OFF - MARGIN, tab, sizeof(tab)) == 0); /* the table is only read */
    FT_CHECK(ps1ram[STAGE_OFF] == (u8)st0 && ps1ram[STAGE_OFF + 1] == (u8)st1);
}

/* row r of the image: stage bytes a, b and word w */
static void set_row(int r, u8 a, u8 b, u32 w) {
    u8 *p = tab + MARGIN + (u32)r * ROW;

    p[0] = a;
    p[1] = b;
    memcpy(p + 4, &w, 4);
}

/* a table of rows that match nothing: stage (0x40 + r, 0x20), words and the spare bytes (+2, +3, +8..+11) all nonzero sentinels */
static void plain_table(void) {
    int r;
    u32 j;

    for (j = 0; j < sizeof(tab); j++)
        tab[j] = (u8)(0x90 | (j & 0xF));
    for (r = 0; r < NROW; r++)
        set_row(r, (u8)(0x40 + r), 0x20, 0xC0DE0000u + (u32)r);
}

void functest_func_8005DC10(void) {
    int k, r, n;

    /* a zero argument: only D_80098004 changes (to 0), even with a hit in row 0 */
    plain_table();
    set_row(0, 5, 6, 0x11223344u);
    run_case(0, 5, 6);
    run_case(1, 5, 6); /* the same stage with 1: a hit in row 0 */
    run_case(-1, 5, 6);
    run_case(0x7FFFFFFF, 5, 6);
    run_case((s32)SIGN_BIT, 5, 6);

    /* a hit in every row k, the rows before it holding decoys; the word's sign bit, the argument stored raw */
    for (k = 0; k < NROW; k++) {
        plain_table();
        set_row(k, 7, 9, (k & 1) ? SIGN_BIT | (u32)k : 0x7FFFFFFFu - (u32)k);
        for (r = 0; r < k; r++) {
            switch (r % 4) {
            case 0:
                set_row(r, 7, 8, 0xDEC00000u + (u32)r); /* the stage matches, the sub-stage is off by one */
                break;
            case 1:
                set_row(r, 6, 9, 0xDEC10000u + (u32)r); /* the sub-stage matches, the stage is off by one */
                break;
            case 2:
                set_row(r, 9, 7, 0xDEC20000u + (u32)r); /* the two swapped */
                break;
            default:
                break; /* plain */
            }
        }
        run_case((s32)(0x1000 + k), 7, 9);
        run_case(-(k + 1), 7, 9);
    }

    /* the first matching row wins: the same stage in rows 10, 11 and 63 */
    plain_table();
    set_row(10, 3, 4, 0xAAAA0010u);
    set_row(11, 3, 4, 0xAAAA0011u);
    set_row(63, 3, 4, 0xAAAA003Fu);
    run_case(77, 3, 4);

    /* a 0xFF in byte +0 of row k ends the table: the matching row after it is never found, however many rows follow; byte +1 of the terminator row
     * is not looked at (here it equals the stage's sub-stage) */
    for (k = 0; k < NROW; k++) {
        plain_table();
        set_row(k, 0xFF, 9, 0x0F0F0F0Fu);
        if (k + 1 < NROW)
            set_row(k + 1, 7, 9, 0x12121212u);
        run_case(5, 7, 9);
        run_case(5, (s8)0xFF, 9);  /* the stage byte -1 (0xFF), the terminator row first */
    }

    /* the 64th row's neighbour: no hit in rows 0..63, a matching row 64 (the first row after the table) is not read; a hit in row 63 is found */
    plain_table();
    memset(tab + MARGIN + TAB_LEN, 0, ROW);
    tab[MARGIN + TAB_LEN] = 7;
    tab[MARGIN + TAB_LEN + 1] = 9;
    run_case(5, 7, 9);
    set_row(63, 7, 9, 0x63636363u);
    run_case(5, 7, 9);

    /* a stage byte of 0x80..0xFF (negative as a signed byte) never matches, whatever the table holds (the +0 compare is of a zero-extended byte
     * with a sign-extended one), 0xFF aside (it is the terminator, and the signed -1 equals no table byte) */
    plain_table();
    for (r = 0; r < NROW; r++)
        set_row(r, (u8)(0x80 + r), (u8)(0x80 + r), 0xB0B0B000u + (u32)r);
    for (k = 0; k < 64; k++) {
        run_case(9, (s8)(0x80 + k), (s8)(0x80 + k)); /* each row's own bytes, as a negative stage */
        run_case(9, (s8)(0x80 + k), 0x20);
    }
    for (r = 0; r < NROW; r++)
        set_row(r, (u8)(0x40 + r), (u8)(0x80 + r), 0xB1B1B100u + (u32)r);
    for (k = 0; k < 64; k++)
        run_case(9, (s8)(0x40 + k), (s8)(0x80 + k)); /* +0 matches, +1 negative as a stage byte and a large one in the table: no hit */

    /* every stage pair 0..127 x 0..127 on a table that has each (a, b) once: the table holds 64 distinct pairs, found at their own row index */
    plain_table();
    for (r = 0; r < NROW; r++)
        set_row(r, (u8)(3 * r + 1), (u8)(127 - 2 * r), 0xFACE0000u + (u32)r);
    for (n = 0; n < 128; n++)
        for (k = 0; k < 128; k += 5)
            run_case(1, (s8)n, (s8)k);
    for (r = 0; r < NROW; r++)
        run_case(0x31, (s8)(3 * r + 1 > 127 ? 0 : 3 * r + 1), (s8)(127 - 2 * r)); /* the rows that fit a stage byte are found at their index */

    /* random tables over a small alphabet (so hits, decoys and terminators are all common), random stage bytes from the same alphabet, and a few
     * wide ones */
    for (k = 0; k < 4000; k++) {
        u32 j;
        u32 span = k % 3 == 0 ? 4 : (k % 3 == 1 ? 6 : 256);
        s8 s0, s1;

        for (j = 0; j < sizeof(tab); j++)
            tab[j] = (u8)rng();
        for (r = 0; r < NROW; r++) {
            u8 a = (u8)(rng() % span);
            u8 b = (u8)(rng() % span);

            if (span == 256 && a == 0xFF && (rng() & 3))
                a = (u8)(a - 1); /* mostly no early terminator in the wide tables */
            if (span < 256 && rng() % 61 == 0)
                a = 0xFF;
            set_row(r, a, b, rng());
        }
        s0 = (s8)(rng() % span);
        s1 = (s8)(rng() % span);
        if (k % 17 == 0)
            s0 = (s8)(rng() & 0xFF);
        run_case(k % 11 == 0 ? 0 : (s32)rng() | 1, s0, s1);
    }
}
