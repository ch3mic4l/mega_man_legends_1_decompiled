/* Equivalence test of `St00_wait_flag_607_swap_idx_node` of the st00 overlay (src/ovl/st00/text_80111718.c, MATCHING since m7-swfix14; the C symbol of the PC build is
 * st00__St00_wait_flag_607_swap_idx_node): a stage-object state handler (an entry of the handler table at D_8011CCE8). The expectation comes from the original asm, read instruction by instruction
 * (St00_wait_flag_607_swap_idx_node.s of the matching build's split):
 *
 *   - `Sce_flag_test(0x607)` (the scene flag 0x607: byte 0xC0 of Sce_flag, mask 0x80 >> 7 = 1) is zero: nothing at all happens;
 *   - otherwise: byte +0x0B = 8; byte +0x08 += 1 (wraps at 0x100); `Sound_queue_command_at(0x119, record + 0x38)`, which, unless the write pointer Sound_queue_tail
 *     is the sentinel Effect_sprite_queue, stores byte 1 at the pointer, the halfword 0x119 at +2, the words at record+0x38 and record+0x3C at +4 and +8, and
 *     advances the pointer by 0x14; then the word at record+0x30 is stored in the IDX table at 0x8015C008 + 12 * (the signed word at record+0x44)
 *     (the node word of that IDX record), after the queue write (the order shows when the table slot is the queue slot's +4 word or the record's own
 *     pair word). Both the index at +0x44 and the word at +0x30 are loaded after `Sound_queue_command_at` returns (15BA0 `lw v1,0x44(s0)`, 15BB0 `lw v1,0x30(s0)`), so a
 *     queue slot lying on either word changes what the table receives.
 *
 * (1) Hand-derived rows: each is the initial image with only the listed stores applied (expected values written out), compared with the whole of
 * ps1ram after the real C ran (the callees are the production C: Sce_flag_test, Sound_queue_command_at). (2) `model()`, the asm's steps over a copy of ps1ram,
 * for 6,000 seeded cases (flag clear 1 in 6, the sentinel, slots of the queue, the queue slot over the table slot and the record's own pair, the wrap,
 * negative and large indices), the paths counted; the model-only controls (`g_wrong` 1..13: a store left out, a wrong id, offset, stride, order, test, the index or the source word loaded before the queue write) are each
 * rejected by the rows or the first 300 sweep cases, and a stray store in the expectation is rejected by the comparison. Synthetic data only. */
#include "functest.h"

#include "common.h"
#include "ovl/stgrec.h"
#include "memmap.h"
#include "ps1ptr.h"
#include "runtime.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "scene.h"

void st00__St00_wait_flag_607_swap_idx_node(StgRec *a);

#define FLAG_OFF 0x000BE438u /* Sce_flag + 0xC0: the byte of the scene flag 0x607 */
#define QPTR_OFF 0x00098938u /* Sound_queue_tail: the queue write pointer, a PS1 address */
#define QBASE 0x000BE4F8u    /* Sound_command_queue: the request records */
#define QSENT 0x000BE6D8u    /* Effect_sprite_queue: the sentinel */
#define IDX_NODE 0x0015C008u /* D_8015C008: the node word of IDX record 0 */
#define REC_A 0x001F0000u    /* a record clear of every other area */
#define REC_B 0x001D12D0u    /* IDX_NODE + 12 * 40000 - 0x38: the table slot 40000 is this record's word +0x38 */
#define KSEG0(off) (PS1_KSEG0_BASE + (off))

static u8 base[PS1_RAM_SIZE], live[PS1_RAM_SIZE], expect[PS1_RAM_SIZE], saved[PS1_RAM_SIZE];

static u32 rd32(const u8 *p) {
    u32 v;
    memcpy(&v, p, 4);
    return v;
}
static void wr32(u8 *p, u32 v) {
    memcpy(p, &v, 4);
}
static void wr16(u8 *p, u16 v) {
    memcpy(p, &v, 2);
}

static unsigned g_wrong; /* the model-only control: 0 = the faithful model */

typedef struct {
    u32 rec;     /* record offset */
    int flag;    /* the scene flag 0x607 set */
    u8 f08, f0b; /* record bytes before */
    u32 w30, p38, p3c;
    s32 idx;     /* the word at +0x44 */
    u32 wptr;    /* Sound_queue_tail */
} Case;

static void setup(u8 *ram, const Case *c) {
    if (c->flag)
        ram[FLAG_OFF] |= 1;
    else
        ram[FLAG_OFF] &= (u8)~1u;
    ram[c->rec + 8] = c->f08;
    ram[c->rec + 0xB] = c->f0b;
    wr32(ram + c->rec + 0x30, c->w30);
    wr32(ram + c->rec + 0x38, c->p38);
    wr32(ram + c->rec + 0x3C, c->p3c);
    wr32(ram + c->rec + 0x44, (u32)c->idx);
    wr32(ram + QPTR_OFF, c->wptr);
}

/* the table store of `val` at the node word of IDX record `idx`; a wrong model may compute an address outside ps1ram, which it then does not store */
static void table_store(u8 *img, u32 stride, s32 idx, u32 val) {
    u32 off = IDX_NODE + stride * (u32)idx;

    if (off <= PS1_RAM_SIZE - 4)
        wr32(img + off, val);
}

/* the asm on a copy of ps1ram (img), in its order: the index (+0x44) and the node word (+0x30) are loaded after the queue write; the controls 7 (the table
 * store before the queue write), 12 (the index) and 13 (the node word) read them before it */
static void model(u8 *img, const Case *c) {
    u32 rec = c->rec;
    u32 p;
    u32 id = g_wrong == 3 ? 0x118u : 0x119u;
    u32 pos = g_wrong == 4 ? rec + 0x34 : rec + 0x38;
    u32 src = g_wrong == 6 ? rec + 0x34 : rec + 0x30;
    u32 idxoff = g_wrong == 11 ? rec + 0x40 : rec + 0x44;
    s32 early_idx;
    u32 early_val;
    u32 stride = g_wrong == 5 ? 8u : 12u;
    u8 mask = g_wrong == 8 ? 2 : 1;

    if (!(img[FLAG_OFF] & mask))
        return;
    early_idx = (s32)rd32(img + idxoff);
    early_val = rd32(img + src);
    if (g_wrong != 1)
        img[rec + 0xB] = 8;
    if (g_wrong != 2)
        img[rec + 8] = (u8)(img[rec + 8] + 1);
    if (g_wrong == 7)
        table_store(img, stride, early_idx, early_val);
    p = rd32(img + QPTR_OFF);
    if (g_wrong == 9 || p != KSEG0(QSENT)) {
        u32 q = p & PS1_RAM_MASK;

        img[q] = 1;
        p = rd32(img + QPTR_OFF); /* the asm loads the pointer again after the byte store */
        q = p & PS1_RAM_MASK;
        wr16(img + q + 2, (u16)id);
        wr32(img + q + 4, rd32(img + pos));
        wr32(img + q + 8, rd32(img + pos + 4));
        if (g_wrong != 10)
            wr32(img + QPTR_OFF, p + 0x14);
    }
    if (g_wrong != 7) {
        s32 idx = g_wrong == 12 ? early_idx : (s32)rd32(img + idxoff);
        u32 val = g_wrong == 13 ? early_val : rd32(img + src);

        table_store(img, stride, idx, val);
    }
}

/* the C on the live image (everything else of ps1ram is `base`); returns 1 when it equals the expectation */
static void prepare(const Case *c) {
    memcpy(live, base, sizeof(live));
    setup(live, c);
    memcpy(ps1ram, live, sizeof(live));
}

static struct {
    unsigned clear, set, sentinel, q_slot, q_over_table, rec_over_table, wrap, negidx, bigidx, other_ptr, q_over_idx, q_over_src;
} cnt;

/* the faithful model against the C, on the whole of ps1ram */
static int run_model_case(const Case *c) {
    prepare(c);
    memcpy(expect, live, sizeof(expect));
    st00__St00_wait_flag_607_swap_idx_node((StgRec *)(ps1ram + c->rec));
    model(expect, c);
    return memcmp(ps1ram, expect, sizeof(expect)) == 0;
}

static void fail_case(const char *what, const Case *c) {
    fprintf(stderr, "st00 St00_wait_flag_607_swap_idx_node: %s differs (rec 0x%X flag %d f08 0x%02X idx %d wptr 0x%08X)\n", what, c->rec, c->flag, c->f08, c->idx, c->wptr);
}

/* ---- hand-derived rows: the initial image plus the listed stores, by hand ------------------------------------------------------------------------------ */

typedef struct {
    const char *name;
    Case c;
    int n; /* number of listed stores */
    struct {
        u32 off;
        u32 val;
        int len; /* 1, 2 or 4 */
    } st[8];
} Row;

static const Row ROWS[] = {
    /* the flag clear: nothing changes, not the queue pointer, not the table */
    {"flag clear", {REC_A, 0, 0x10, 0x55, 0xAABBCCDD, 0x11223344, 0x55667788, 5, KSEG0(QBASE)}, 0, {{0}}},
    /* the flag set: +0x0B = 8, +8 = 0x11, the queue slot at QBASE (1, 0x119, pos words), the pointer + 0x14, the table word 5 (0x15C008 + 60) = the +0x30 word */
    {"flag set",
     {REC_A, 1, 0x10, 0x55, 0xAABBCCDD, 0x11223344, 0x55667788, 5, KSEG0(QBASE)},
     8,
     {{REC_A + 0xB, 8, 1}, {REC_A + 8, 0x11, 1}, {QBASE, 1, 1}, {QBASE + 2, 0x119, 2}, {QBASE + 4, 0x11223344, 4}, {QBASE + 8, 0x55667788, 4},
      {QPTR_OFF, KSEG0(QBASE + 0x14), 4}, {IDX_NODE + 60, 0xAABBCCDD, 4}}},
    /* the counter wraps */
    {"wrap",
     {REC_A, 1, 0xFF, 0, 1, 2, 3, 0, KSEG0(QBASE + 0x28)},
     8,
     {{REC_A + 0xB, 8, 1}, {REC_A + 8, 0, 1}, {QBASE + 0x28, 1, 1}, {QBASE + 0x2A, 0x119, 2}, {QBASE + 0x2C, 2, 4}, {QBASE + 0x30, 3, 4},
      {QPTR_OFF, KSEG0(QBASE + 0x3C), 4}, {IDX_NODE, 1, 4}}},
    /* the pointer at the sentinel: no queue write, the pointer stays; the rest is done */
    {"sentinel",
     {REC_A, 1, 7, 9, 0x01020304, 0x0A0B0C0D, 0x0E0F1011, 3, KSEG0(QSENT)},
     3,
     {{REC_A + 0xB, 8, 1}, {REC_A + 8, 8, 1}, {IDX_NODE + 36, 0x01020304, 4}}},
    /* a negative index: the table word at 0x15C008 - 36 */
    {"negative index",
     {REC_A, 1, 0, 0, 0xCAFEF00D, 0x12345678, 0x9ABCDEF0, -3, KSEG0(QBASE + 0x14)},
     8,
     {{REC_A + 0xB, 8, 1}, {REC_A + 8, 1, 1}, {QBASE + 0x14, 1, 1}, {QBASE + 0x16, 0x119, 2}, {QBASE + 0x18, 0x12345678, 4}, {QBASE + 0x1C, 0x9ABCDEF0, 4},
      {QPTR_OFF, KSEG0(QBASE + 0x28), 4}, {IDX_NODE - 36, 0xCAFEF00D, 4}}},
    /* the table slot is the queue slot's +4 word (index -50000 gives 0xC9848): the table store comes last, the word ends as the +0x30 word */
    {"table over queue",
     {REC_A, 1, 0x20, 0, 0xDEADBEEF, 0x11111111, 0x22222222, -50000, KSEG0(0xC9844)},
     8,
     {{REC_A + 0xB, 8, 1}, {REC_A + 8, 0x21, 1}, {0xC9844, 1, 1}, {0xC9846, 0x119, 2}, {0xC9848, 0xDEADBEEF, 4}, {0xC984C, 0x22222222, 4},
      {QPTR_OFF, KSEG0(0xC9858), 4}, {0xC9848, 0xDEADBEEF, 4}}},
    /* the table slot (index 40000) is the record's own +0x38 word: read for the queue first, overwritten after */
    {"table over record",
     {REC_B, 1, 0x30, 0, 0x0BADF00D, 0x31313131, 0x42424242, 40000, KSEG0(QBASE + 0x3C)},
     8,
     {{REC_B + 0xB, 8, 1}, {REC_B + 8, 0x31, 1}, {QBASE + 0x3C, 1, 1}, {QBASE + 0x3E, 0x119, 2}, {QBASE + 0x40, 0x31313131, 4}, {QBASE + 0x44, 0x42424242, 4},
      {QPTR_OFF, KSEG0(QBASE + 0x50), 4}, {REC_B + 0x38, 0x0BADF00D, 4}}},
    /* the queue slot lies on the record's index word: the slot's +4 word (0x44) receives the position's first word (7) before the asm loads the index, so the
     * table store goes to node 7 (IDX_NODE + 84), not to the initial index 5 */
    {"queue on index",
     {REC_A, 1, 0x10, 0x55, 0xAABBCCDD, 7, 0x55667788, 5, KSEG0(REC_A + 0x40)},
     8,
     {{REC_A + 0xB, 8, 1}, {REC_A + 8, 0x11, 1}, {REC_A + 0x40, 1, 1}, {REC_A + 0x42, 0x119, 2}, {REC_A + 0x44, 7, 4}, {REC_A + 0x48, 0x55667788, 4},
      {QPTR_OFF, KSEG0(REC_A + 0x54), 4}, {IDX_NODE + 84, 0xAABBCCDD, 4}}},
    /* the queue slot lies on the record's node word (+0x30): it receives the position's first word, which the table then takes */
    {"queue on node word",
     {REC_A, 1, 0x10, 0x55, 0xAABBCCDD, 0x11223344, 0x55667788, 5, KSEG0(REC_A + 0x2C)},
     8,
     {{REC_A + 0xB, 8, 1}, {REC_A + 8, 0x11, 1}, {REC_A + 0x2C, 1, 1}, {REC_A + 0x2E, 0x119, 2}, {REC_A + 0x30, 0x11223344, 4}, {REC_A + 0x34, 0x55667788, 4},
      {QPTR_OFF, KSEG0(REC_A + 0x40), 4}, {IDX_NODE + 60, 0x11223344, 4}}},
    /* byte +0x0B and the high bits of a larger counter are overwritten / wrapped independently */
    {"preset bytes",
     {REC_A, 1, 0x7F, 0xFF, 0, 0, 0, 0, KSEG0(QBASE + 0x14 * 5)},
     8,
     {{REC_A + 0xB, 8, 1}, {REC_A + 8, 0x80, 1}, {QBASE + 0x14 * 5, 1, 1}, {QBASE + 0x14 * 5 + 2, 0x119, 2}, {QBASE + 0x14 * 5 + 4, 0, 4}, {QBASE + 0x14 * 5 + 8, 0, 4},
      {QPTR_OFF, KSEG0(QBASE + 0x14 * 6), 4}, {IDX_NODE, 0, 4}}},
};

static int row_result(const Row *r, unsigned wrong) {
    int i;

    g_wrong = wrong;
    prepare(&r->c);
    memcpy(expect, live, sizeof(expect));
    st00__St00_wait_flag_607_swap_idx_node((StgRec *)(ps1ram + r->c.rec));
    if (wrong == 0) {
        for (i = 0; i < r->n; i++) {
            if (r->st[i].len == 1)
                expect[r->st[i].off] = (u8)r->st[i].val;
            else if (r->st[i].len == 2)
                wr16(expect + r->st[i].off, (u16)r->st[i].val);
            else
                wr32(expect + r->st[i].off, r->st[i].val);
        }
    } else {
        model(expect, &r->c);
    }
    g_wrong = 0;
    return memcmp(ps1ram, expect, sizeof(expect)) == 0;
}

/* ---- the seeded cases ---------------------------------------------------------------------------------------------------------------------------- */

static u32 rng_state = 0x115B64u;
static u32 rnd(void) {
    rng_state ^= rng_state << 13;
    rng_state ^= rng_state >> 17;
    rng_state ^= rng_state << 5;
    return rng_state;
}

static void gen_case(Case *c) {
    u32 k = rnd();
    u32 w = rnd() % 14;

    memset(c, 0, sizeof(*c));
    c->rec = (k & 8) ? REC_A : 0x00180000u + (rnd() % 0x1000u) * 8;
    c->flag = (rnd() % 6) != 0;
    c->f08 = (rnd() % 5 == 0) ? 0xFF : (u8)rnd();
    c->f0b = (u8)rnd();
    c->w30 = rnd();
    c->p38 = rnd();
    c->p3c = rnd();
    switch (rnd() % 8) {
    case 0: c->idx = 0; break;
    case 1: c->idx = -(s32)(rnd() % 3000u) - 1; break;
    case 2: c->idx = (s32)(rnd() % 0x3000u); break;
    case 3: c->idx = -(s32)(rnd() % 12000u) - 3000; break;
    case 4: c->idx = (s32)(rnd() % 0x6000u) + 0x3000; break;
    default: c->idx = (s32)(rnd() % 100u) - 20; break;
    }
    switch (w) {
    case 0: c->wptr = KSEG0(QSENT); break;
    case 1:
    case 2:
    case 3:
    case 4:
    case 5: c->wptr = KSEG0(QBASE + 0x14 * (rnd() % 24u)); break;
    case 6: {
        /* the queue slot over the table slot: wptr + 4 = IDX_NODE + 12 * idx; idx chosen from the slot, if the arithmetic gives an integer */
        s32 i = (s32)(rnd() % 60000u) - 29000;
        u32 q = IDX_NODE + 12u * (u32)i - 4;

        if (q >= 0x1000 && q + 0x14 < REC_A) {
            c->idx = i;
            c->wptr = KSEG0(q);
        } else {
            c->wptr = KSEG0(QBASE);
        }
        break;
    }
    case 7: {
        /* the table slot over the record's own pair word: record offset such that IDX_NODE + 12 * idx = rec + 0x38 (or 0x3C / 0x30) */
        s32 i = (s32)(rnd() % 0x3000u);
        u32 slot = IDX_NODE + 12u * (u32)i;
        u32 delta = (rnd() % 3 == 0) ? 0x30u : (rnd() % 2 ? 0x38u : 0x3Cu);

        c->idx = i;
        c->rec = slot - delta;
        c->wptr = KSEG0(QBASE + 0x14 * (rnd() % 24u));
        break;
    }
    case 8:
        /* the queue slot's +4 word is the record's index word: the table takes the position's first word as the index (a valid one) */
        c->wptr = KSEG0(c->rec + 0x40);
        c->p38 = (u32)((s32)(rnd() % 0x3000u) - 20);
        break;
    case 9:
        /* the queue slot's +4 word is the record's node word */
        c->wptr = KSEG0(c->rec + 0x2C);
        break;
    default: c->wptr = KSEG0(0x00060000u + (rnd() % 0x4000u) * 4); break;
    }
    if ((c->wptr & PS1_RAM_MASK) <= QPTR_OFF && (c->wptr & PS1_RAM_MASK) + 0x0C > QPTR_OFF)
        c->wptr = KSEG0(QBASE); /* a byte store on the pointer word itself would leave an odd address for the halfword store */
    if (c->rec + 0x48 > PS1_RAM_SIZE || c->rec < 0x1000)
        c->rec = REC_A;
    /* the table store must stay in ps1ram */
    {
        s32 slot = (s32)IDX_NODE + 12 * c->idx;

        if (slot < 0x1000 || slot + 4 > (s32)PS1_RAM_SIZE)
            c->idx = 7;
    }
}

static void count_case(const Case *c) {
    u32 slot = IDX_NODE + 12u * (u32)c->idx;

    if (!c->flag) {
        cnt.clear++;
        return;
    }
    cnt.set++;
    if (c->wptr == KSEG0(QSENT))
        cnt.sentinel++;
    else if (c->wptr >= KSEG0(QBASE) && c->wptr < KSEG0(QSENT) && ((c->wptr - KSEG0(QBASE)) % 0x14) == 0)
        cnt.q_slot++;
    else if ((c->wptr & PS1_RAM_MASK) + 4 == slot)
        cnt.q_over_table++;
    else
        cnt.other_ptr++;
    if (slot >= c->rec + 0x30 && slot < c->rec + 0x40 && (slot & 3) == ((c->rec + 0x30) & 3))
        cnt.rec_over_table++;
    if (c->f08 == 0xFF)
        cnt.wrap++;
    /* the queue slot's +4 word on the index word (a new index differing from the old one), or on the node word (a new value differing from the old one) */
    if (c->wptr != KSEG0(QSENT) && (c->wptr & PS1_RAM_MASK) + 4 == c->rec + 0x44 && c->p38 != (u32)c->idx)
        cnt.q_over_idx++;
    if (c->wptr != KSEG0(QSENT) && (c->wptr & PS1_RAM_MASK) + 4 == c->rec + 0x30 && c->p38 != c->w30)
        cnt.q_over_src++;
    if (c->idx < 0)
        cnt.negidx++;
    if (c->idx >= 0x3000)
        cnt.bigidx++;
}

#define NCASE 6000
#define NCTRL 300

static Case cases[NCASE];

void functest_st00_St00_wait_flag_607_swap_idx_node(void) {
    unsigned i, w;
    unsigned bad = 0;

    memcpy(saved, ps1ram, sizeof(saved));
    for (i = 0; i < sizeof(base); i++)
        base[i] = (u8)(rnd() >> 7);
    /* the queue slots and the record areas start from the pseudo-random background too: a store that lands elsewhere is seen */

    for (i = 0; i < sizeof(ROWS) / sizeof(ROWS[0]); i++) {
        if (!row_result(&ROWS[i], 0)) {
            fprintf(stderr, "st00 St00_wait_flag_607_swap_idx_node: the row \"%s\" differs from the hand-derived image\n", ROWS[i].name);
            bad++;
        }
    }
    FT_CHECK(bad == 0);

    /* the collateral-store control: a stray store in the expectation must be rejected by the whole-image comparison */
    prepare(&ROWS[1].c);
    memcpy(expect, live, sizeof(expect));
    st00__St00_wait_flag_607_swap_idx_node((StgRec *)(ps1ram + ROWS[1].c.rec));
    model(expect, &ROWS[1].c);
    FT_CHECK(memcmp(ps1ram, expect, sizeof(expect)) == 0);
    expect[0x123456] ^= 0x10;
    FT_CHECK(memcmp(ps1ram, expect, sizeof(expect)) != 0);

    /* rows against the model (the faithful one) */
    for (i = 0; i < sizeof(ROWS) / sizeof(ROWS[0]); i++)
        FT_CHECK(run_model_case(&ROWS[i].c));

    for (i = 0; i < NCASE; i++)
        gen_case(&cases[i]);

    /* the model-only controls: each wrong model must be rejected by a row or one of the first sweep cases */
    for (w = 1; w <= 13; w++) {
        unsigned rejected = 0;

        for (i = 0; i < sizeof(ROWS) / sizeof(ROWS[0]); i++)
            if (!row_result(&ROWS[i], w))
                rejected++;
        for (i = 0; i < NCTRL; i++) {
            g_wrong = w;
            prepare(&cases[i]);
            memcpy(expect, live, sizeof(expect));
            st00__St00_wait_flag_607_swap_idx_node((StgRec *)(ps1ram + cases[i].rec));
            model(expect, &cases[i]);
            g_wrong = 0;
            if (memcmp(ps1ram, expect, sizeof(expect)) != 0)
                rejected++;
        }
        if (rejected == 0)
            fprintf(stderr, "st00 St00_wait_flag_607_swap_idx_node: the wrong model %u is not rejected by any row or sweep case\n", w);
        FT_CHECK(rejected > 0);
    }

    memset(&cnt, 0, sizeof(cnt));
    for (i = 0; i < NCASE; i++) {
        count_case(&cases[i]);
        if (!run_model_case(&cases[i])) {
            fail_case("the sweep case", &cases[i]);
            bad++;
        }
    }
    FT_CHECK(bad == 0);
    if (getenv("FT_COUNTS") != NULL)
        fprintf(stderr, "st00 St00_wait_flag_607_swap_idx_node: clear %u set %u sentinel %u qslot %u q_over_table %u rec_over_table %u wrap %u neg %u big %u other %u q_over_idx %u q_over_src %u\n",
                cnt.clear, cnt.set, cnt.sentinel, cnt.q_slot, cnt.q_over_table, cnt.rec_over_table, cnt.wrap, cnt.negidx, cnt.bigidx, cnt.other_ptr, cnt.q_over_idx,
                cnt.q_over_src);
    FT_CHECK(cnt.clear > 150 && cnt.set > 150 && cnt.sentinel > 150 && cnt.q_slot > 150 && cnt.q_over_table > 150 && cnt.rec_over_table > 150 && cnt.wrap > 150 &&
             cnt.negidx > 150 && cnt.bigidx > 150 && cnt.other_ptr > 150 && cnt.q_over_idx > 150 && cnt.q_over_src > 150);

    memcpy(ps1ram, saved, sizeof(saved));
}
