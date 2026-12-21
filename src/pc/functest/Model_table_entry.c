/* Equivalence test of `Model_table_entry` (src/main/game_8002D004.c, MATCHING since m7-swfix16): it finds a 12-byte entry of a model's packed table.
 * The expectation comes from the original asm, read instruction by instruction (Model_table_entry.s of the matching build's split):
 *
 *     a2 = (a1 >> 24) << 2 + a0                 v0 = (a1 >> 8) & 0xFF            a0 = (a1 >> 14) & 0x3FC
 *     v3 = v0 * 5 << 2                          v0 = lw 0x70(a2)                 a1 &= 0xFF
 *     v3 = v3 + v0 + a0                         v3 = lw 0x18(v3)                 return v3 + a1 * 12
 *
 * so byte 3 of the packed index picks a word of the model's table at +0x70 (a block of rows), byte 1 a row of 0x14 bytes, byte 2 a word of that
 * row at +0x18 (the mask 0x3FC keeps bits 16..23, times 4), whose value is the base of the entries, byte 0 an entry of 12 bytes.
 * Two independent expectations per call: (1) by construction, the test wires every (byte 3, byte 2, byte 1) triple to an entries base of its own
 * at the address the asm's arithmetic names and the result must be that base + 12 * byte 0; (2) `asm_model()`, the asm's instructions on 32-bit
 * registers over the same memory. Neither calls the C. The data is synthetic (no game data) and lives in `ps1ram` at fixed offsets. */
#include "functest.h"

#include "common.h"
#include "memmap.h"
#include "ps1ptr.h"
#include "runtime.h"

#include <stdio.h>
#include <string.h>

u8 *Model_table_entry(u32 model, u32 index);

#define MODEL_A 0x00010000u    /* RAM offsets: the model reached through KSEG0 */
#define MODEL_B 0x00012000u    /* the second model, reached through its KSEG1 alias */
#define MODEL_BYTES 0x500u     /* the word table at +0x70 holds 256 words */
#define BLOCK_BASE 0x00020000u /* a block: rows of 0x14 bytes, the words at +0x18; byte 1 and byte 2 reach up to 0x18 + 255 * 0x14 + 255 * 4 */
#define BLOCK_STRIDE 0x2000u
#define MAX_BLOCKS 64u
#define ENT_BASE 0x00100000u   /* an entries array: 256 entries of 12 bytes */
#define ENT_STRIDE 0xC00u
#define MAX_ENTS 320u

static struct {
    u32 model, b3, block_off;
} blocks[MAX_BLOCKS];
static unsigned n_blocks;

static struct {
    u32 model, b3, word_off, ent_off;
    u32 b2, b1;
} words[MAX_ENTS];
static unsigned n_words;

static u32 *ram_word(u32 off) {
    return (u32 *)(ps1ram + off);
}

/* the block of (model, b3): wire the model's word at +0x70 + 4 * b3 on first use */
static u32 block_of(u32 model, u32 b3) {
    unsigned i;
    for (i = 0; i < n_blocks; i++)
        if (blocks[i].model == model && blocks[i].b3 == b3)
            return blocks[i].block_off;
    FT_CHECK(n_blocks < MAX_BLOCKS);
    blocks[n_blocks].model = model;
    blocks[n_blocks].b3 = b3;
    blocks[n_blocks].block_off = BLOCK_BASE + n_blocks * BLOCK_STRIDE;
    *ram_word(model + 0x70 + 4 * b3) = PS1_KSEG0_BASE + blocks[n_blocks].block_off;
    return blocks[n_blocks++].block_off;
}

/* Wire the triple and return the entries base's RAM offset, or 0 when another triple already owns the same word (the row stride of 0x14
 * bytes is 5 words, so (row r, column c) and (row r + 1, column c - 5) are one word: such a pair is the aliasing check, not a new entry). */
static u32 wire(u32 model, u32 b3, u32 b2, u32 b1) {
    u32 block = block_of(model, b3);
    u32 word_off = block + 0x18 + 0x14 * b1 + 4 * b2;
    unsigned i;
    for (i = 0; i < n_words; i++)
        if (words[i].model == model && words[i].b3 == b3 && words[i].word_off == word_off)
            return words[i].b2 == b2 && words[i].b1 == b1 ? words[i].ent_off : 0;
    if (n_words == MAX_ENTS)
        return 0;
    words[n_words].model = model;
    words[n_words].b3 = b3;
    words[n_words].b2 = b2;
    words[n_words].b1 = b1;
    words[n_words].word_off = word_off;
    words[n_words].ent_off = ENT_BASE + n_words * ENT_STRIDE;
    *ram_word(word_off) = PS1_KSEG0_BASE + words[n_words].ent_off;
    return words[n_words++].ent_off;
}

/* the asm, instruction by instruction, 32-bit registers, lw through the PS1 address */
static u32 lw(u32 addr) {
    return *PS1_P(u32, addr);
}

static u32 asm_model(u32 a0, u32 a1) {
    u32 a2, v0, v1;
    a2 = a1 >> 24;
    a2 <<= 2;
    a2 += a0;
    v0 = (a1 >> 8) & 0xFF;
    a0 = a1 >> 14;
    v1 = v0 << 2;
    v1 += v0;
    v1 <<= 2;
    a0 &= 0x3FC;
    v0 = lw(a2 + 0x70);
    a1 &= 0xFF;
    v1 += v0;
    v1 += a0;
    v0 = a1 << 1;
    v0 += a1;
    v1 = lw(v1 + 0x18);
    v0 <<= 2;
    return v1 + v0;
}

static u32 index_of(u32 b3, u32 b2, u32 b1, u32 b0) {
    return (b3 << 24) | (b2 << 16) | (b1 << 8) | b0;
}

/* One call: `arg0` the model's address as the game holds it, `ent_off` the entries base the triple was wired to (0: no construction expectation) */
static void run_case(u32 arg0, u32 arg1, u32 ent_off) {
    u32 expect_asm = asm_model(arg0, arg1);
    u32 got = PS1_A(Model_table_entry(arg0, arg1));
    if (got != expect_asm) {
        fprintf(stderr, "Model_table_entry(0x%08X, 0x%08X): got 0x%08X, the asm's arithmetic says 0x%08X\n", arg0, arg1, got, expect_asm);
    }
    FT_CHECK(got == expect_asm);
    if (ent_off) {
        u32 expect = PS1_KSEG0_BASE + ent_off + 12 * (arg1 & 0xFF);
        if (got != expect)
            fprintf(stderr, "Model_table_entry(0x%08X, 0x%08X): got 0x%08X, entry %u of the entries wired for it is 0x%08X\n", arg0, arg1, got,
                    arg1 & 0xFF, expect);
        FT_CHECK(got == expect);
    }
}

static const u32 EDGE[] = {0x00, 0x01, 0x7F, 0x80, 0xFF};
#define NEDGE ((unsigned)(sizeof(EDGE) / sizeof(EDGE[0])))

static u32 rng_state = 0x1D8002Du;
static u32 rng(void) { /* xorshift32, a fixed seed: the same cases every run */
    rng_state ^= rng_state << 13;
    rng_state ^= rng_state >> 17;
    rng_state ^= rng_state << 5;
    return rng_state;
}

void functest_Model_table_entry(void) {
    unsigned a, b, c, d, k;
    u32 model_a = PS1_KSEG0_BASE + MODEL_A;
    u32 model_b_kseg0 = PS1_KSEG0_BASE + MODEL_B;
    u32 model_b = PS1_KSEG1_BASE + MODEL_B;     /* the game may hold a KSEG1 address */
    u32 ent, pool[12];

    memset(ps1ram + MODEL_A, 0xAA, MODEL_BYTES);    /* an unwired word must never be read: it points outside RAM's entries */
    memset(ps1ram + MODEL_B, 0xAA, MODEL_BYTES);
    n_blocks = n_words = 0;

    /* every edge value of every index byte: bytes 3, 2, 1 pick the tables (125 triples), byte 0 the entry */
    for (a = 0; a < NEDGE; a++)
        for (b = 0; b < NEDGE; b++)
            for (c = 0; c < NEDGE; c++) {
                ent = wire(MODEL_A, EDGE[a], EDGE[b], EDGE[c]);
                FT_CHECK(ent != 0);   /* the edge triples are chosen so that no two share a word */
                for (d = 0; d < NEDGE; d++)
                    run_case(model_a, index_of(EDGE[a], EDGE[b], EDGE[c], EDGE[d]), ent);
            }

    /* the same through the KSEG1 alias of a second model (its table words are KSEG0 addresses; the result is a KSEG0 address) */
    for (a = 0; a < NEDGE; a++) {
        ent = wire(MODEL_B, EDGE[a], EDGE[a], EDGE[NEDGE - 1 - a]);
        FT_CHECK(ent != 0);
        run_case(model_b, index_of(EDGE[a], EDGE[a], EDGE[NEDGE - 1 - a], 0xFF), ent);
        run_case(model_b_kseg0, index_of(EDGE[a], EDGE[a], EDGE[NEDGE - 1 - a], 0x00), ent);
    }

    /* the masks: bits 14 and 15 of the index belong to byte 1 and must not reach byte 2's column (mask 0x3FC), bits 24..31 pick the table only */
    ent = wire(MODEL_A, 0x01, 0x00, 0xC0);
    FT_CHECK(ent != 0);
    run_case(model_a, index_of(0x01, 0x00, 0xC0, 0x03), ent);
    ent = wire(MODEL_A, 0xFF, 0x03, 0x00);
    FT_CHECK(ent != 0);
    run_case(model_a, index_of(0xFF, 0x03, 0x00, 0x02), ent);
    /* and what the mask drops is dropped: the entry index is byte 0 only, so a run of ones in the other bytes changes only where it should */
    for (k = 0; k < 8; k++) {
        ent = wire(MODEL_A, 0x80u + k, 0xFF - k, 0x55u + k);
        FT_CHECK(ent != 0);
        run_case(model_a, index_of(0x80u + k, 0xFF - k, 0x55u + k, 0xFF - k), ent);
    }

    /* the row stride: a row is 0x14 bytes = 5 words, so (row 1, column 0) is the word of (row 0, column 5) */
    ent = wire(MODEL_A, 0x02, 0x05, 0x00);
    FT_CHECK(ent != 0);
    run_case(model_a, index_of(0x02, 0x05, 0x00, 0x07), ent);
    FT_CHECK(wire(MODEL_A, 0x02, 0x00, 0x01) == 0);     /* the same word */
    run_case(model_a, index_of(0x02, 0x00, 0x01, 0x07), ent);

    /* random indices (a fixed seed, byte 3 from a pool of 12 values: each needs a block): the table of each is wired first, a collision of
     * two words is skipped */
    for (k = 0; k < 12; k++)
        pool[k] = rng() & 0xFF;
    for (k = 0; k < 150; k++) {
        u32 b3 = pool[rng() % 12], b2 = rng() & 0xFF, b1 = rng() & 0xFF, b0 = rng() & 0xFF;
        ent = wire(MODEL_A, b3, b2, b1);
        if (ent)
            run_case(model_a, index_of(b3, b2, b1, b0), ent);
    }
    FT_CHECK(n_words > 130);   /* the sweep ran */
}
