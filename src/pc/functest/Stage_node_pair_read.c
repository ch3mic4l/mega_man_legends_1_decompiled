/* DATA-OK: test fixtures, not game data. The hex literals are RAM offsets of the fixture, packed words and masks derived by hand from the asm. */
/* Equivalence test of `Stage_node_pair_read` (MATCHING since m7-swfix26) (src/main/game_8002D004.c): reads the pair a3 of the sublist a2 of a stage node (a1) and writes four words to a0.
 * The asm (Stage_node_pair_read.s of the matching build's split), step by step, with a0 = out, a1 = node, a2 = sublist index, a3 = pair index:
 *   - a2 = (a2 << 2) + a1; t0 = lw 0x18(a2) [the sublist address: the word at node + 0x18 + 4 * a2]; a2 = lw 0(t0) [the head word];
 *   - v1 = ((a2 & 0xFF) << 2) + t0 [the header words that follow the head word]; a3 = (a3 << 3) + 4; t0 = v1 + a3 [the pair: 8 * a3 bytes further, one word on];
 *   - sp[0] = a2; v1 = lw 0(t0); sp[2] = (v1 & 0xFFFFFF) | 0x80000000; a2 = lw 4(t0); sp[1] = a2 >> 24; sp[3] = (a2 & 0xFFFFFF) | 0x80000000;
 *   - the four words of the 16-byte stack record go to a0[0..3]; a0 is returned in v0 (`move v0,a0` at the entry); nothing else is written (the frame is the stack's).
 * Expectations. (1) `lits`: literal rows written by hand from the description above (node, sublist index, pair index, head word, the pair's two words -> the four words). (2) `model()`:
 * the asm above on a register copy over the same image (memory read through the PS1 addresses the asm forms); the C's four words must equal the model's, and the whole of
 * ps1ram (outside the four words) and the scratchpad must be as they were. Model-only controls (each must differ from the asm model on at least three cases): the pair stride
 * 4 and 16 bytes, the head word's count read as 16 bits, the first address without 0x80000000, the tag shifted by 16, the sublist index scaled by 8, the count in bytes (not words).
 * Random cases follow the rows: head words with random high bits, sublist 0..5, pair 0..4, pairs with random words. Data is synthetic. */
#include "functest.h"

#include "common.h"
#include "memmap.h"
#include "psyq/libgpu.h"
#include "ps1ptr.h"
#include "runtime.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

s32 *Stage_node_pair_read(s32 *arg0, s32 arg1, s32 arg2, s32 arg3);

#define O_NODE 0x00100000u
#define O_SUB 0x00101000u
#define O_OUT 0x001F0000u
#define SPAN 0x2000u /* the image window compared */

static u32 dc_rd32(u32 off) { u32 v; memcpy(&v, ps1ram + off, 4); return v; }
static void dc_wr32(u32 off, u32 v) { memcpy(ps1ram + off, &v, 4); }

#define KMASK ((u32)PSX_TAG_ADDR_MASK) /* the low 24 bits of a packed pointer */
#define KBASE ((u32)PS1_KSEG0_BASE)

typedef struct {
    u32 head;
    u32 w0, w1;   /* the pair */
    unsigned sub; /* the sublist index (a2) */
    unsigned pair; /* the pair index (a3) */
    u32 want[4];  /* the literal rows' expected words */
} Row;

static const Row lits[] = {
    {0x00000203u, 0x12345678u, 0xAB9ABCDEu, 1, 0, {0x00000203u, 0x000000ABu, (PS1_KSEG0_BASE | 0x345678u), (PS1_KSEG0_BASE | 0x9ABCDEu)}},
    {0x00000203u, 0x00FFFFFEu, 0x01000000u, 1, 2, {0x00000203u, 0x00000001u, (PS1_KSEG0_BASE | 0xFFFFFEu), (PS1_KSEG0_BASE | 0x000000u)}},
    {0xFFFFFF05u, 0xFF000001u, 0xFE000002u, 0, 1, {0xFFFFFF05u, 0x000000FEu, (PS1_KSEG0_BASE | 0x000001u), (PS1_KSEG0_BASE | 0x000002u)}},
    {0x00000000u, (PS1_KSEG0_BASE | 0x000000u), 0x00000000u, 5, 0, {0x00000000u, 0x00000000u, (PS1_KSEG0_BASE | 0x000000u), (PS1_KSEG0_BASE | 0x000000u)}},
    {0x00001F01u, 0xC0DEF00Du, 0x7F8001FFu, 3, 4, {0x00001F01u, 0x0000007Fu, (PS1_KSEG0_BASE | 0xDEF00Du), (PS1_KSEG0_BASE | 0x8001FFu)}},
};

/* the image of a case: node at O_NODE with the sublist word [sub] -> O_SUB; at O_SUB the head word, then (head & 0xFF) header words (patterned), then the pairs (patterned, the case's
 * pair at its place) */
static void dc_setup(u32 head, u32 w0, u32 w1, unsigned sub, unsigned pair, u32 salt) {
    u32 k, hdr = (head & 0xFFu) * 4u, at;

    for (k = 0; k < SPAN; k += 4)
        dc_wr32(O_NODE + k, 0x5A000000u + k * 7u + salt);
    for (k = 0; k < 8; k++)
        dc_wr32(O_NODE + 0x18u + 4u * k, PS1_KSEG0_BASE + O_SUB + 0x400u * k); /* the other sublists point elsewhere: a mis-scaled index reads another one */
    dc_wr32(O_NODE + 0x18u + 4u * sub, PS1_KSEG0_BASE + O_SUB);
    dc_wr32(O_SUB, head);
    for (k = 0; k < 8; k++) { /* every pair of this sublist patterned, then the case's */
        dc_wr32(O_SUB + 4u + hdr + 8u * k, 0x11000000u + 0x01010101u * k + salt);
        dc_wr32(O_SUB + 8u + hdr + 8u * k, 0x22000000u + 0x02020202u * k + salt);
    }
    at = O_SUB + 4u + hdr + 8u * pair;
    dc_wr32(at, w0);
    dc_wr32(at + 4, w1);
}

typedef struct {
    u32 w[4];
} Out4;

/* the asm on a register copy */
static Out4 dc_model(u32 a1, u32 a2, u32 a3) {
    u32 t0, v1, sp0, sp2, sp1, sp3, a2h;
    Out4 o;

    a2 = (a2 << 2) + a1;
    t0 = dc_rd32((a2 + 0x18u) & 0x1FFFFFu);
    a2h = dc_rd32(t0 & 0x1FFFFFu);
    v1 = ((a2h & 0xFFu) << 2) + t0;
    a3 = (a3 << 3) + 4;
    t0 = v1 + a3;
    sp0 = a2h;
    v1 = dc_rd32(t0 & 0x1FFFFFu);
    sp2 = (v1 & KMASK) | KBASE;
    a2h = dc_rd32((t0 + 4) & 0x1FFFFFu);
    sp1 = a2h >> 24;
    sp3 = (a2h & KMASK) | KBASE;
    o.w[0] = sp0; o.w[1] = sp1; o.w[2] = sp2; o.w[3] = sp3;
    return o;
}

/* the controls: the model with one thing changed */
static Out4 control(int kind, u32 a1, u32 a2, u32 a3) {
    u32 t0, h, v1, w0, w1, stride = 8, scale = 4, cnt;
    Out4 o;

    if (kind == 0) stride = 4;
    if (kind == 1) stride = 16;
    if (kind == 5) scale = 8;
    t0 = dc_rd32((((a2 * scale) + a1) + 0x18u) & 0x1FFFFFu);
    h = dc_rd32(t0 & 0x1FFFFFu);
    cnt = (kind == 2) ? (h & 0xFFFFu) : (h & 0xFFu);
    v1 = (kind == 6) ? cnt + t0 : cnt * 4 + t0;
    t0 = v1 + a3 * stride + 4;
    w0 = dc_rd32(t0 & 0x1FFFFFu);
    w1 = dc_rd32((t0 + 4) & 0x1FFFFFu);
    o.w[0] = h;
    o.w[1] = (kind == 4) ? w1 >> 16 : w1 >> 24;
    o.w[2] = (kind == 3) ? (w0 & KMASK) : ((w0 & KMASK) | KBASE);
    o.w[3] = (w1 & KMASK) | KBASE;
    return o;
}

static int dc_same(Out4 a, Out4 b) { return memcmp(&a, &b, sizeof a) == 0; }

static u8 keep_ram[SPAN + 0x10000], keep_scr[PS1_SCRATCH_SIZE];

static int dc_run_one(const char *what, u32 head, u32 w0, u32 w1, unsigned sub, unsigned pair, u32 salt, const u32 *lit, int ctl[7]) {
    Out4 got, want;
    int ok = 1, k;

    dc_setup(head, w0, w1, sub, pair, salt);
    memset(ps1ram + O_OUT, 0xCD, 0x40);
    memset(g_scratch, 0x6B, PS1_SCRATCH_SIZE);
    memcpy(keep_ram, ps1ram + O_NODE, SPAN);
    memcpy(keep_ram + SPAN, ps1ram + O_OUT, 0x40);
    memcpy(keep_scr, g_scratch, PS1_SCRATCH_SIZE);
    want = dc_model(PS1_KSEG0_BASE + O_NODE, sub, pair);
    if (lit && memcmp(lit, &want, sizeof want) != 0) {
        fprintf(stderr, "Stage_node_pair_read(%s): the literal row differs from the asm dc_model\n", what);
        ok = 0;
    }
    if (Stage_node_pair_read((s32 *)(ps1ram + O_OUT), (s32)(PS1_KSEG0_BASE + O_NODE), (s32)sub, (s32)pair) != (s32 *)(ps1ram + O_OUT)) {
        fprintf(stderr, "Stage_node_pair_read(%s): v0 is not arg0\n", what);
        ok = 0;
    }
    memcpy(&got, ps1ram + O_OUT, sizeof got);
    if (!dc_same(got, want)) {
        fprintf(stderr, "Stage_node_pair_read(%s): got %08X %08X %08X %08X want %08X %08X %08X %08X\n", what, got.w[0], got.w[1], got.w[2], got.w[3], want.w[0], want.w[1], want.w[2], want.w[3]);
        ok = 0;
    }
    if (memcmp(keep_ram, ps1ram + O_NODE, SPAN) != 0 || memcmp(keep_scr, g_scratch, PS1_SCRATCH_SIZE) != 0) {
        fprintf(stderr, "Stage_node_pair_read(%s): a store outside the four words\n", what);
        ok = 0;
    }
    for (k = 0; k < 0x40 - 16; k++)
        if (ps1ram[O_OUT + 16 + k] != 0xCD) {
            fprintf(stderr, "Stage_node_pair_read(%s): a store past the four words (+0x%X)\n", what, 16 + k);
            ok = 0;
            break;
        }
    for (k = 0; k < 7; k++)
        if (dc_same(control(k, PS1_KSEG0_BASE + O_NODE, sub, pair), want))
            ctl[k]++;
    return ok;
}

void functest_Stage_node_pair_read(void) {
    unsigned i;
    int ctl[7] = {0, 0, 0, 0, 0, 0, 0}; /* per control: the cases where it agrees with the model */
    int cases = 0, k;
    uint32_t rs = 0x2545F491u;
    char name[64];

    for (i = 0; i < sizeof lits / sizeof lits[0]; i++) {
        snprintf(name, sizeof name, "row %u", i);
        FT_CHECK(dc_run_one(name, lits[i].head, lits[i].w0, lits[i].w1, lits[i].sub, lits[i].pair, 0, lits[i].want, ctl));
        cases++;
    }
    for (i = 0; i < 400; i++) {
        u32 head, w0, w1;

        rs = rs * 1664525u + 1013904223u;
        head = (rs & 0x3u) ? (rs >> 8) : (rs & 0xFFu);
        if ((head & 0xFFu) > 0x20u)
            head = (head & ~0xFFu) | ((head & 0xFFu) % 0x20u);
        rs = rs * 1664525u + 1013904223u;
        w0 = rs;
        rs = rs * 1664525u + 1013904223u;
        w1 = rs;
        snprintf(name, sizeof name, "random %u", i);
        FT_CHECK(dc_run_one(name, head, w0, w1, (rs >> 4) % 6u, (rs >> 12) % 5u, i * 3u, NULL, ctl));
        cases++;
    }
    for (k = 0; k < 7; k++) {
        /* a control that agrees with the asm on all but two cases cannot tell the C from a mutant */
        FT_CHECK(cases - ctl[k] >= 3);
    }
    memset(ps1ram + O_NODE, 0, SPAN);
    memset(ps1ram + O_OUT, 0, 0x40);
    memset(g_scratch, 0, PS1_SCRATCH_SIZE);
}
