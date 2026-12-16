/* DATA-OK: test fixtures, not game data. The hex literals are RAM placements, masks and expected values derived by hand from the asm. */
/* Equivalence test of the `Nearobj_slot_take` (MATCHING since m7-farmperm4) (src/main/game_8003545C.c, 132 bytes, the play path's stop after Actor_aim_pitch_step on the UP-TRIANGLE variant, m7-userpath35): takes one slot
 * of the near-object table. The asm is Nearobj_slot_take.s of the matching build's split. With fx (a0, kept in a3) and addr (a1):
 *
 *   - a0 = the word Nearobj_slot_mask (read once); when it is >= 0xFFFFFF00 (unsigned) the function returns -1 at once, nothing written;
 *   - v1 = 0, a2 = 0x80000000; while (a0 & a2): v1 = v1 + 1, ending with -1 (nothing written) when v1 reaches 0x18, else a2 >>= 1;
 *   - found (v0 = v1): v1 = the word at addr + 4 (read here, before every store), a0 |= a2, Nearobj_slot_mask = a0, v1 |= a2, the word at addr + 4 = v1, Nearobj_slot_records[v0] = fx (the PS1 address),
 *     return v0 (0..23).
 *
 * The word at addr + 4 is read before the first store and written after the mask store and before the table store: a row word over the chosen table entry ends as the record address, over the
 * mask word as the mask with the bit, over another entry as that entry with the bit. The C receives fx as a host pointer (the PS1 address is 0x80000000 + its RAM offset: PS1_A) and addr as the KUSEG
 * address the callers pass (Player_start_hit_effect: the row's first word & 0x7FFFFF).
 *
 * Expectations: (1) the literal rows `rows` (hand-derived complete images: the entry image plus exactly the listed word stores and the return value), compared byte for byte, the whole RAM and
 * scratchpad, with the C's result and with the model's; the far-store controls (RAM +0x1F0010, scratchpad +0x1F00) must be rejected for each row; (2) `model()`, the asm instruction by instruction on
 * the same bytes, equal to the C on the return value and on the whole image, on 5,000 seeded cases (masks with every first-clear-bit position, the full, nearly full and ignored-low-byte masks,
 * the row word far away, on the mask word, on the chosen entry, on another entry, on the entry after the chosen one, the record anywhere in RAM) with the paths counted; (3) the flawed models F_* (each
 * reads, tests or stores the way a careless reading of the asm would) must each differ from the model on at least three cases. */
#include "fullmem.h"
#include "wraps.h"

#include "actorhelpers.h"
#include "nearobj.h"

#include <stdlib.h>

_Static_assert(FT_SAME_TYPE(FtFxLookup, Nearobj_slot_take), "the lookup hook type of wraps.h is the declaration of Nearobj_slot_take (include/actorhelpers.h)");

#define HI (1u << 31) /* the top bit: slot 0, and the KSEG0 base of a PS1 address */
#define MASK_OFF 0x00098798u /* Nearobj_slot_mask */
#define TAB_OFF 0x000BE478u  /* Nearobj_slot_records, 24 words */
#define FX_OFF 0x00130000u

enum {
    F_NONE,
    F_FULL_FE,    /* returns -1 for masks from 0xFFFFFE00 on (slot 23 unreachable by the first test) */
    F_LIMIT_17,   /* the loop stops at 0x17 */
    F_TAB_FIRST,  /* the table store before the row store */
    F_ROW_SET,    /* the row word stored as the bit alone */
    F_MASK_SET,   /* the mask stored as the bit alone */
    F_FX_OFFSET,  /* the table gets the RAM offset, not the PS1 address */
    F_LOW_FIRST,  /* the scan starts at bit 0 */
    F_ROW_AT_0,   /* the row word at addr + 0 */
    F_TAB_BYTES,  /* the slot index scaled by 1 (bytes) */
    F_RET_PLUS1,  /* returns the slot + 1 */
    F_ROW_LATE,   /* the row word read after the mask and table stores (a row on the chosen entry reads the record address) */
    F_NFLAW
};

static u32 rd(const FmImg *i, u32 off) {
    u32 v;

    memcpy(&v, i->ram + off, 4);
    return v;
}
static void wr(FmImg *i, u32 off, u32 v) {
    memcpy(i->ram + off, &v, 4);
}

/* the asm, instruction by instruction, on an image; returns the value of v0 */
static s32 model(FmImg *im, u32 fxoff, u32 addr, int flaw) {
    u32 a0 = rd(im, MASK_OFF), a2, v1 = 0, row, rowoff = addr + 4, fxv = (HI | 0x000000u) + fxoff;

    if (flaw == F_ROW_AT_0)
        rowoff = addr;
    if (flaw == F_FX_OFFSET)
        fxv = fxoff;
    if (a0 >= (flaw == F_FULL_FE ? 0xFFFFFE00u : 0xFFFFFF00u))
        return -1;
    a2 = flaw == F_LOW_FIRST ? 1u : (HI | 0x000000u);
    while (a0 & a2) {
        v1++;
        if (v1 >= (flaw == F_LIMIT_17 ? 0x17u : 0x18u))
            return -1;
        a2 = flaw == F_LOW_FIRST ? a2 << 1 : a2 >> 1;
    }
    row = rd(im, rowoff);
    a0 |= a2;
    if (flaw == F_MASK_SET)
        a0 = a2;
    if (flaw == F_TAB_FIRST) {
        wr(im, TAB_OFF + v1 * 4, fxv);
        wr(im, MASK_OFF, a0);
        wr(im, rowoff, row | a2);
        return (s32)v1;
    }
    wr(im, MASK_OFF, a0);
    if (flaw == F_ROW_LATE) {
        wr(im, TAB_OFF + v1 * 4, fxv);
        wr(im, rowoff, rd(im, rowoff) | a2);
        return (s32)v1;
    }
    row |= a2;
    if (flaw == F_ROW_SET)
        row = a2;
    wr(im, rowoff, row);
    wr(im, TAB_OFF + (flaw == F_TAB_BYTES ? v1 : v1 * 4), fxv);
    return flaw == F_RET_PLUS1 ? (s32)v1 + 1 : (s32)v1;
}

/* a literal row: the entry (the mask word, the row word and where it sits) and what the asm leaves: the return value and the word stores, written out by hand */
typedef struct {
    u32 mask;    /* Nearobj_slot_mask at entry */
    u32 rowoff;  /* RAM offset of the word at addr + 4 */
    u32 rowval;  /* its value at entry */
    u32 fxoff;   /* the record's RAM offset */
    s32 ret;
    int nw;
    struct {
        u32 off, val;
    } w[3]; /* the stores, last one wins when two share an address */
} Row;

#define ROWFAR 0x00140000u
static const Row rows[] = {
    /* an empty mask: slot 0, bit 31; the row word 0x00000000 gets the bit; the table entry 0 the record's address */
    {0x00000000u, ROWFAR, 0x00000000u, FX_OFF, 0, 3, {{MASK_OFF, (HI | 0x000000u)}, {ROWFAR, (HI | 0x000000u)}, {TAB_OFF + 0, (HI | 0x130000u)}}},
    /* bit 31 taken: slot 1 (bit 30) */
    {(HI | 0x000000u), ROWFAR, 0x00000F00u, FX_OFF, 1, 3, {{MASK_OFF, 0xC0000000u}, {ROWFAR, 0x40000F00u}, {TAB_OFF + 4, (HI | 0x130000u)}}},
    /* the low byte of the mask is ignored: still slot 0 */
    {0x000000FFu, ROWFAR, 0x12345678u, FX_OFF, 0, 3, {{MASK_OFF, (HI | 0x0000FFu)}, {ROWFAR, 0x92345678u}, {TAB_OFF + 0, (HI | 0x130000u)}}},
    /* a hole in the middle: 0xFFF7FFFF has bit 19 clear: slot 12 */
    {0xFFF7FFFFu, ROWFAR, 0x00000000u, 0x00131230u, 12, 3, {{MASK_OFF, 0xFFFFFFFFu}, {ROWFAR, 0x00080000u}, {TAB_OFF + 48, (HI | 0x131230u)}}},
    /* the last slot: 0xFFFFFE00 has bit 8 clear: slot 23 */
    {0xFFFFFE00u, ROWFAR, 0xF0F0F0F0u, 0x001FFFF0u, 23, 3, {{MASK_OFF, 0xFFFFFF00u}, {ROWFAR, 0xF0F0F1F0u}, {TAB_OFF + 92, (HI | 0x1FFFF0u)}}},
    /* full: the top 24 bits all set: -1 and nothing written, also with bits in the low byte */
    {0xFFFFFF00u, ROWFAR, 0x00000000u, FX_OFF, -1, 0, {{0, 0}}},
    {0xFFFFFFFFu, ROWFAR, 0x00000000u, FX_OFF, -1, 0, {{0, 0}}},
    /* the row word is the mask word: read before the stores, the result is the mask with the bit (slot 1 of 0x80000000) */
    {(HI | 0x000000u), MASK_OFF, (HI | 0x000000u), FX_OFF, 1, 2, {{MASK_OFF, 0xC0000000u}, {TAB_OFF + 4, (HI | 0x130000u)}}},
    /* the row word is the chosen table entry (slot 1): its bit store comes before the record address, which wins */
    {(HI | 0x000000u), TAB_OFF + 4, 0x11111111u, FX_OFF, 1, 3, {{MASK_OFF, 0xC0000000u}, {TAB_OFF + 4, 0x51111111u}, {TAB_OFF + 4, (HI | 0x130000u)}}},
    /* the row word is another entry (slot 3, the chosen one is 1): that entry gets the bit */
    {(HI | 0x000000u), TAB_OFF + 12, 0x00000001u, FX_OFF, 1, 3, {{MASK_OFF, 0xC0000000u}, {TAB_OFF + 12, 0x40000001u}, {TAB_OFF + 4, (HI | 0x130000u)}}},
    /* the row word is the entry after the chosen one (slot 0 chosen, row at entry 1) */
    {0x00000000u, TAB_OFF + 4, 0x00000002u, 0x00140010u, 0, 3, {{MASK_OFF, (HI | 0x000000u)}, {TAB_OFF + 4, (HI | 0x000002u)}, {TAB_OFF + 0, (HI | 0x140010u)}}},
    /* the row word right after the mask word */
    {0x40000000u, MASK_OFF + 4, 0x00000000u, FX_OFF, 0, 3, {{MASK_OFF, 0xC0000000u}, {MASK_OFF + 4, (HI | 0x000000u)}, {TAB_OFF + 0, (HI | 0x130000u)}}},
};

static unsigned nfar_run, nfar_ok, nrow_fail;
static unsigned rej[F_NFLAW], flawruns[F_NFLAW];

static void entry_image(FmImg *im, const FmImg *base, u32 mask, u32 rowoff, u32 rowval) {
    fm_copy(im, base);
    wr(im, MASK_OFF, mask);
    wr(im, rowoff, rowval);
}

static void row_run(const Row *r) {
    static FmImg base, entry, want, got_c, got_m;
    int k;
    s32 rc, rm;

    fm_save(&base);
    entry_image(&entry, &base, r->mask, r->rowoff, r->rowval);
    fm_copy(&want, &entry);
    for (k = 0; k < r->nw; k++)
        wr(&want, r->w[k].off, r->w[k].val);

    fm_load(&entry);
    rc = (s8)Nearobj_slot_take(ps1ram + r->fxoff, (s32)(r->rowoff - 4));
    fm_save(&got_c);
    fm_copy(&got_m, &entry);
    rm = model(&got_m, r->fxoff, r->rowoff - 4, F_NONE);
    if (rc != r->ret || rm != r->ret || fm_cmp("Nearobj_slot_take", "the C", &want, &got_c) || fm_cmp("Nearobj_slot_take", "the model", &want, &got_m)) {
        fprintf(stderr, "Nearobj_slot_take row mask 0x%08X: ret C %d model %d want %d\n", r->mask, (int)rc, (int)rm, (int)r->ret);
        nrow_fail++;
    }
    nfar_ok += (unsigned)fm_far_controls(&want, &got_c, &got_m, &nfar_run);
    fm_load(&base);
}

static u32 seed = 0x3545Cu;
static u32 rnd(void) {
    seed = seed * 1664525u + 1013904223u;
    return seed >> 8;
}
static u32 rnd32(void) {
    return (rnd() << 8) ^ rnd();
}

static struct {
    unsigned cases, full, slot[24], on_mask, on_chosen, on_other, on_next, far, low_ignored;
} ct;

static void run_case(void) {
    static FmImg base, entry, got_c, got_m, fl;
    u32 mask, rowoff, rowval, fxoff;
    int slot, kind, f;
    s32 rc, rm;

    /* a mask: every first-clear-bit position (the bits above it set, the ones below random), the full ones, a random one */
    switch (rnd() % 6) {
    case 0:
        mask = rnd32();
        break;
    case 1:
        mask = 0xFFFFFFFFu;
        break;
    case 2:
        mask = 0xFFFFFF00u | (rnd() & 0xFF);
        break;
    default: {
        u32 hi, clear;

        slot = (int)(rnd() % 24);
        hi = slot == 0 ? 0u : (0xFFFFFFFFu << (32 - slot));
        clear = (HI | 0x000000u) >> slot;
        mask = hi | (rnd32() & ~hi & ~clear);
        break;
    }
    }
    if ((mask & 0xFF) != 0)
        ct.low_ignored++;
    /* the first clear bit among the top 24 */
    for (slot = 0; slot < 24 && (mask & ((HI | 0x000000u) >> slot)); slot++)
        ;
    fxoff = (rnd() % 0x7FFF0u) * 4;
    rowval = rnd32();
    kind = (int)(rnd() % 8);
    switch (kind) {
    case 0:
        rowoff = MASK_OFF;
        break;
    case 1:
        rowoff = TAB_OFF + (u32)(slot < 24 ? slot : 0) * 4;
        break;
    case 2:
        rowoff = TAB_OFF + (rnd() % 24) * 4;
        break;
    case 3:
        rowoff = TAB_OFF + (u32)((slot + 1) % 24) * 4;
        break;
    default:
        rowoff = (rnd() % 0x7FFF0u) * 4;
        break;
    }
    ct.cases++;
    if (slot >= 24 || mask >= 0xFFFFFF00u)
        ct.full++;
    else
        ct.slot[slot]++;
    if (rowoff == MASK_OFF)
        ct.on_mask++;
    else if (slot < 24 && rowoff == TAB_OFF + (u32)slot * 4)
        ct.on_chosen++;
    else if (rowoff >= TAB_OFF && rowoff < TAB_OFF + 96)
        ct.on_other++;
    else
        ct.far++;
    if (slot < 23 && rowoff == TAB_OFF + (u32)(slot + 1) * 4)
        ct.on_next++;
    fm_save(&base);
    entry_image(&entry, &base, mask, rowoff, rowval);
    fm_load(&entry);
    rc = (s8)Nearobj_slot_take(ps1ram + fxoff, (s32)(rowoff - 4));
    fm_save(&got_c);
    fm_copy(&got_m, &entry);
    rm = model(&got_m, fxoff, rowoff - 4, F_NONE);
    if (rc != rm || !fm_equal(&got_c, &got_m)) {
        fprintf(stderr, "Nearobj_slot_take case mask 0x%08X row 0x%X fx 0x%X: C %d model %d\n", mask, rowoff, fxoff, (int)rc, (int)rm);
        FT_CHECK(0);
    }
    FT_CHECK(rc == rm);
    for (f = F_NONE + 1; f < F_NFLAW; f++) {
        s32 rf;

        fm_copy(&fl, &entry);
        rf = model(&fl, fxoff, rowoff - 4, f);
        flawruns[f]++;
        if (rf != rm || !fm_equal(&fl, &got_m))
            rej[f]++;
    }
    fm_load(&base);
}

void functest_Nearobj_slot_take(void) {
    static FmImg saved;
    unsigned i;
    int f;
    unsigned nrows = (unsigned)(sizeof(rows) / sizeof(rows[0]));

    fm_save(&saved);
    fm_pattern();
    FT_CHECK((u8 *)&Nearobj_slot_records[0] == ps1ram + TAB_OFF);
    for (i = 0; i < nrows; i++)
        row_run(&rows[i]);
    FT_CHECK(nrow_fail == 0);
    FT_CHECK(nfar_run == 2 * nrows && nfar_ok == nfar_run);
    for (i = 0; i < 5000; i++)
        run_case();
    if (getenv("FT_COUNTS") != NULL) {
        fprintf(stderr, "8003545C counts: cases %u full %u on_mask %u on_chosen %u on_other %u on_next %u far %u low_ignored %u slots", ct.cases, ct.full, ct.on_mask, ct.on_chosen, ct.on_other,
                ct.on_next, ct.far, ct.low_ignored);
        for (i = 0; i < 24; i++)
            fprintf(stderr, " %u", ct.slot[i]);
        fprintf(stderr, "\n");
    }
    FT_CHECK(ct.full > 500 && ct.on_mask > 300 && ct.on_chosen > 300 && ct.on_other > 300 && ct.on_next > 100 && ct.far > 1500 && ct.low_ignored > 1000);
    for (i = 0; i < 24; i++)
        FT_CHECK(ct.slot[i] > 40);
    for (f = F_NONE + 1; f < F_NFLAW; f++) {
        if (rej[f] < 3)
            fprintf(stderr, "Nearobj_slot_take: the flawed model %d was rejected only %u times in %u runs\n", f, rej[f], flawruns[f]);
        FT_CHECK(rej[f] >= 3);
    }
    printf("Nearobj_slot_take: %u rows + %u cases; %u far-store controls (all rejected); flawed models rejected:", nrows, ct.cases, nfar_run);
    for (f = F_NONE + 1; f < F_NFLAW; f++)
        printf(" %u/%u", rej[f], flawruns[f]);
    printf("\n");
    fm_load(&saved);
}
