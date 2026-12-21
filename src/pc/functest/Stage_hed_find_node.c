/* DATA-OK: test fixtures, not game data. The hex literals are table offsets, record indices, key and node words and expected values derived by hand from the asm. */
/* Equivalence test of the MATCHING `Stage_hed_find_node` (src/main/game_80037534.c): the lookup of a key in the stage's HED table (0x8013A000, records of a key word
 * and a node word, `include/stagedata.h`). The asm is Stage_hed_find_node.s of the matching build's split. In words:
 *
 *   - the node word of record 0 (D_8013A004) is loaded first: 0 returns 0 (the key is not looked at);
 *   - else i = 0 (a byte offset, step 8) and the walk: i >= 0x4000 (unsigned) returns 0; the key word at 0x8013A000 + i equal to arg0 (32 bits) returns the word at
 *     0x8013A004 + i; else i += 8, the node word of the new record is loaded: 0 returns 0 (the terminator: its key is never looked at), else the walk goes on.
 *     So at most 0x800 records are examined; after the last the node word of record 0x800 (0x8013E004) is read and has no effect on the result.
 *   - nothing is written.
 *
 * What the memory is: the window below in `ps1ram` (the table with 0x100 bytes before it, records 0..0x800 and the node word of record 0x800, and 0x200 bytes after);
 * the function must change nothing (the whole window is compared after every run and against an independent copy). Expectations: (1) literal rows: for each the table
 * is built from a formula (every byte a nonzero sentinel; the keys 0x71000000-ish and the nodes 0x80100000-ish of the base are distinct and nonzero, then the row's listed records), the return value is
 * written in the row by hand and the image must be unchanged: no node at record 0, the match at record 0, a match later, the first of two equal keys, a terminator
 * before a key that would match (the record whose node is 0 holds the key), the key of record 0 equal to 0 and a nonzero node, a negative key, a node with the sign bit, the last
 * record 0x7FF matching, a full walk with no match whose record 0x800 holds the key (not examined), the node word of record 0x800 zero, a node 0 at record 0x7FF holding
 * the key; (2) `asm_model()`, the asm with its registers, on the same image: model == literal row == C; (3) seeded random tables checked against a construction that
 * does not follow the asm's loop (the limit L = the first record, below 0x800, whose node is 0; then the first key equal in 0..L-1): counters assert every path is reached
 * more than 150 times. The collateral-store control flips one byte the function never writes in copies of both results, and five flawed models (the terminator not
 * tested, the bound one record too many, the first node not tested, a 16-bit key compare, the key returned instead of the node) and a stray-store model must each make the
 * rows fail. Not covered: a table with a node address outside the window (it is data, the function never follows it). */
#include "functest.h"

#include "common.h"
#include "memmap.h"
#include "ps1ptr.h"
#include "runtime.h"

#include <stdio.h>
#include <string.h>

s32 Stage_hed_find_node(s32 key);

#define SGN (1u << 31) /* the sign bit: a key or node word with it set (no literal 0x80... address in this file) */
#define TAB_OFF 0x0013A000u /* STAGE_HED */
#define WIN_LO (TAB_OFF - 0x100u)
#define NREC 0x800u
#define WIN_LEN (0x100u + NREC * 8u + 8u + 0x200u) /* records 0..0x800 (the last one's key and node), margins */
#define KEYOFF(i) (0x100u + (i) * 8u)              /* the key word of record i, in the window */
#define NODEOFF(i) (KEYOFF(i) + 4u)

static u8 img[WIN_LEN]; /* the pre-image (the function writes nothing, so it is the expected result too) */
static u8 shadow[WIN_LEN];
static u8 hold[WIN_LEN];  /* the model's result with a byte flipped */
static u8 chold[WIN_LEN]; /* the C's result with the same byte flipped */

static u32 rng_state = 0x3AC24u;
static u32 rng(void) {
    rng_state ^= rng_state << 13;
    rng_state ^= rng_state >> 17;
    rng_state ^= rng_state << 5;
    return rng_state;
}

static void put32(u8 *p, u32 off, u32 v) {
    memcpy(p + off, &v, 4);
}
static u32 get32(const u8 *p, u32 off) {
    u32 v;
    memcpy(&v, p + off, 4);
    return v;
}

static int flaw;
static unsigned flaw_hits;

/* the asm on the shadow image, returns the register v0 */
static u32 asm_model(u8 *m, u32 a0) {
    u32 v0, v1, a1;

    if (flaw == 6)
        m[0x80] ^= 1; /* PS1-layout */ /* a stray store in the margin before the table */
    v0 = get32(m, NODEOFF(0));
    if (flaw != 3 && v0 == 0)
        return 0;
    v1 = 0;
    a1 = 0;
    for (;;) {
        if (!(v1 < (flaw == 2 ? 0x4008u : 0x4000u)))
            return 0;
        v0 = get32(m, KEYOFF(0) + a1);
        if (flaw == 4 ? (u16)v0 == (u16)a0 : v0 == a0)
            return flaw == 5 ? get32(m, KEYOFF(0) + v1) : get32(m, NODEOFF(0) + v1);
        v1 += 8;
        v0 = get32(m, NODEOFF(0) + v1);
        if (flaw != 1 && v0 == 0)
            return 0;
        a1 += 8;
    }
}

/* every byte nonzero and not any key a row queries; each record's key and node distinct */
static void fill_base(u32 tag) {
    u32 i;

    for (i = 0; i < WIN_LEN; i++)
        img[i] = (u8)(((i * 0x2D + tag * 0x47) & 0x3F) | 0x40);
    for (i = 0; i <= NREC; i++) { /* keys 0x12000000 + i-ish, nodes with the high byte 0x80: all nonzero, no key equal to a row's arg */
        put32(img, KEYOFF(i), 0x71000000u + i * 3u + 1u);
        put32(img, NODEOFF(i), SGN + 0x100000u + i * 0x10u);
    }
}

static unsigned c_none0, c_first, c_later, c_last, c_term, c_termkey, c_full, c_full800key, c_hit_none;

typedef struct {
    u32 idx, key, node;
} RecSet;

static void check_case(u32 arg, u32 want, const char *what) {
    s32 ret;

    memcpy(ps1ram + WIN_LO, img, WIN_LEN);
    memcpy(shadow, img, WIN_LEN);
    {
        u32 m = asm_model(shadow, arg);
        int agree = m == want && memcmp(shadow, img, WIN_LEN) == 0;

        if (flaw != 0) {
            flaw_hits += !agree;
            return;
        }
        if (!agree)
            fprintf(stderr, "Stage_hed_find_node test: %s: the asm model gives 0x%08X, wanted 0x%08X\n", what, m, want);
        FT_CHECK(agree);
    }
    ret = Stage_hed_find_node((s32)arg);
    if ((u32)ret != want)
        fprintf(stderr, "Stage_hed_find_node test: %s: arg 0x%08X returned 0x%08X, wanted 0x%08X\n", what, arg, (u32)ret, want);
    FT_CHECK((u32)ret == want);
    FT_CHECK(memcmp(ps1ram + WIN_LO, img, WIN_LEN) == 0);

    /* the collateral-store control: one byte the function never writes flipped in copies of the model's and the C's results: they still agree with each other and
     * each differs from the (unchanged) pre-image, in the margin before, inside a record and in the margin after */
    {
        static const u32 at[3] = {0x80u, KEYOFF(0x123) + 2u, WIN_LEN - 0x40u};
        unsigned w;

        for (w = 0; w < 3; w++) {
            memcpy(hold, shadow, WIN_LEN);
            hold[at[w]] ^= 0x5A;
            memcpy(chold, ps1ram + WIN_LO, WIN_LEN);
            chold[at[w]] ^= 0x5A;
            FT_CHECK(memcmp(hold, chold, WIN_LEN) == 0);
            FT_CHECK(memcmp(hold, img, WIN_LEN) != 0);
            FT_CHECK(memcmp(chold, img, WIN_LEN) != 0);
        }
    }
}

typedef struct {
    const char *what;
    u32 arg, want;
    unsigned nset;
    RecSet set[4];
} Row;

static void run_row(const Row *r) {
    unsigned k;
    static u32 tag = 1;

    fill_base(tag++);
    for (k = 0; k < r->nset; k++) {
        put32(img, KEYOFF(r->set[k].idx), r->set[k].key);
        put32(img, NODEOFF(r->set[k].idx), r->set[k].node);
    }
    check_case(r->arg, r->want, r->what);
}

/* literal rows: arg, the return value, the records changed from the base (index, key, node) */
static const Row rows[] = {
    {"node 0 zero, key 0 equal: 0", 0x11111111u, 0u, 1, {{0, 0x11111111u, 0u}}},
    {"node 0 zero, a later key equal: 0", 0x1A1A1A1Au, 0u, 2, {{0, 0x12345678u, 0u}, {1, 0x1A1A1A1Au, 0xA0000100u}}},
    {"match at record 0", 0x22222222u, 0xA0000100u, 1, {{0, 0x22222222u, 0xA0000100u}}},
    {"match at record 5, earlier keys differ", 0x33333333u, 0xA0000500u, 1, {{5, 0x33333333u, 0xA0000500u}}},
    {"the first of two equal keys wins", 0x44444444u, 0xA0000300u, 2, {{3, 0x44444444u, 0xA0000300u}, {7, 0x44444444u, 0xA0000700u}}},
    {"terminator before a matching key (the terminator record holds the key)", 0x55555555u, 0u, 2, {{4, 0x55555555u, 0u}, {9, 0x55555555u, 0xA0000900u}}},
    {"terminator at record 1, a key equal at record 2 is not reached", 0x56565656u, 0u, 2, {{1, 0x12121212u, 0u}, {2, 0x56565656u, 0xA0000200u}}},
    {"key 0 with a nonzero node is a match (only the node ends the walk)", 0u, 0xA0000600u, 1, {{6, 0u, 0xA0000600u}}},
    {"negative key", SGN, 0xA0000700u, 1, {{7, SGN, 0xA0000700u}}},
    {"the node word is returned whole (sign bit)", 0x66666666u, 0xFFFFFFFFu, 1, {{2, 0x66666666u, 0xFFFFFFFFu}}},
    {"match at the last record 0x7FF", 0x77777777u, 0xA0007FF0u, 1, {{0x7FF, 0x77777777u, 0xA0007FF0u}}},
    {"no match: full walk, record 0x800 holds the key (not examined)", 0x78787878u, 0u, 1, {{0x800, 0x78787878u, 0xA0008000u}}},
    {"no match: full walk, the node of record 0x800 is zero", 0x79797979u, 0u, 1, {{0x800, 0x79797979u, 0u}}},
    {"node zero at record 0x7FF holding the key", 0x7A7A7A7Au, 0u, 1, {{0x7FF, 0x7A7A7A7Au, 0u}}},
    {"a key differing in the high half only", 0x7B7B0000u, 0u, 1, {{3, 0x7B7A0000u, 0xA0000300u}}},
    {"a key differing in the sign bit only", 0x10000005u, 0u, 1, {{3, 0x90000005u, 0xA0000300u}}},
    {"a key differing in the lowest bit only", 0x10000005u, 0u, 1, {{3, 0x10000004u, 0xA0000300u}}},
    {"a key equal in the low half only", 0x7C7C1234u, 0u, 1, {{3, 0x00001234u, 0xA0000300u}}},
};

static u32 construct(u32 arg) { /* the expectation by construction, not by the asm's loop */
    u32 L = 0, i;

    while (L < NREC && get32(img, NODEOFF(L)) != 0)
        L++;
    for (i = 0; i < L; i++)
        if (get32(img, KEYOFF(i)) == arg)
            return get32(img, NODEOFF(i));
    return 0;
}

void functest_Stage_hed_find_node(void) {
    unsigned n, k;

    for (flaw = 0; flaw <= 6; flaw++) {
        flaw_hits = 0;
        for (n = 0; n < sizeof(rows) / sizeof(rows[0]); n++)
            run_row(&rows[n]);
        if (flaw != 0)
            { if (flaw_hits == 0) fprintf(stderr, "flawed model %d: no row fails\n", flaw); FT_CHECK(flaw_hits > 0); }
    }
    flaw = 0;

    /* seeded random tables: keys from a pool of three (so matches and repeats happen), nodes nonzero, then one of: node 0 zero, a terminator among the first records, a
     * terminator at 0x7FD..0x7FF, the node of record 0x800 zero, no terminator at all; the queried key from the pool or one that is in no record */
    for (k = 0; k < 6000; k++) {
        u32 i, kind = rng() % 12, arg, want, L, m, j;
        int has_term = 1;
        u32 term = 0;

        fill_base(1000u + k);
        for (i = 0; i <= NREC; i++) {
            put32(img, KEYOFF(i), 0x10000001u + rng() % 3u);
            put32(img, NODEOFF(i), 0xA0000000u + i * 8u + ((rng() & 1u) ? SGN : 0u));
        }
        if (kind == 0)
            term = 0;
        else if (kind < 6)
            term = 1 + rng() % 12;
        else if (kind < 8)
            term = NREC - 1 - rng() % 3;
        else if (kind == 8)
            term = NREC;
        else
            has_term = 0;
        if (has_term)
            put32(img, NODEOFF(term), 0);
        if (kind == 10) { /* the only key equal to the pool's first is at 0x7FF */
            for (i = 0; i < NREC - 1; i++)
                put32(img, KEYOFF(i), 0x30000000u + i);
            put32(img, KEYOFF(NREC - 1), 0x10000001u);
        }
        if (kind == 11) { /* no key in 0..0x7FF equals the queried one, record 0x800 does */
            for (i = 0; i < NREC; i++)
                put32(img, KEYOFF(i), 0x30000000u + i);
            put32(img, KEYOFF(NREC), 0x10000001u);
        }
        arg = (kind >= 10 || rng() % 5 != 0) ? 0x10000001u + ((kind >= 10) ? 0u : rng() % 3u) : (rng() & 1u ? 0x20000000u : 0x90000001u + rng() % 3u);
        want = construct(arg);

        L = 0;
        while (L < NREC && get32(img, NODEOFF(L)) != 0)
            L++;
        for (m = 0; m < L && get32(img, KEYOFF(m)) != arg; m++)
            ;
        if (L == 0)
            c_none0++;
        else if (m == 0)
            c_first++;
        else if (m < L)
            c_later++;
        if (m == NREC - 1 && L == NREC)
            c_last++;
        if (m == L) { /* no match among the examined records */
            int key_beyond = 0;

            c_hit_none++;
            for (j = L; j <= NREC; j++)
                key_beyond |= get32(img, KEYOFF(j)) == arg;
            if (L < NREC) {
                c_term++;
                c_termkey += key_beyond;
            } else {
                c_full++;
                c_full800key += get32(img, KEYOFF(NREC)) == arg;
            }
        }
        check_case(arg, want, "random table");
    }
    FT_CHECK(c_none0 > 150 && c_first > 150 && c_later > 150 && c_last > 150 && c_term > 150 && c_termkey > 150 && c_full > 150 && c_full800key > 150 && c_hit_none > 150);
}
