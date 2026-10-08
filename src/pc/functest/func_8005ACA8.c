/* DATA-OK: test file, not game data (offsets and synthetic values only). */
/* Equivalence test of the FUNCTIONAL `func_8005ACA8` (src/main/game_800485E4.c; asm: asm/us/main/nonmatchings/game_800485E4/func_8005ACA8.s of the matching build's
 * split): the MojiDrawFn that draws a message window's background (m7-card-t8g): the right corners of the window's corner array are rebuilt from the margin and
 * the width in cells, func_8005BCE4 (production C, run for real) builds the six primitives for the colour entry of the end index, 48 vertex halfwords are
 * stored (slot x/y + the corner array +/- one pixel), the six primitives are linked into the layer's ordering-table entry of the display buffer, and two DR_MODE
 * packets (the draw mode, texture page 0x3C0/0x100) are taken from the primitive buffer, filled by SetDrawMode (the PC build's HLE) and linked. The expectation
 * is the asm in the asm's load/store order, read instruction by instruction:
 *   - the corner array: halfword +0x8C := hB4 + 12 * wcells, +0x94 := the same (the halfword and the cell byte are loaded for each store);
 *   - func_8005BCE4(slot, D_8008AF18[byte +0x7C]) (mojiprim.h's `mp_bce4`, the asm of that function, is the model of what it leaves behind);
 *   - the vertices as `kVerts` below, TAKEN FROM THE ASM by a script that listed every `sh` with its two `lhu` and its `addiu` (the 32 gradient-quad halfwords at
 *     slot +0xA0..+0xAC, then 8 for the flat quad at +0x98, then 8 for the one at +0x9C), each value the x or y halfword (+8/+0xA) plus a corner halfword plus
 *     -1/0/+1, stored to the primitive the slot's pointer names (read again before each store);
 *   - the links, with the display buffer's address (D_80098934) and the layer byte (+0x3D, signed) loaded as the asm loads them: for each of the four gradient
 *     quads (+0xA0, +0xA4, +0xA8, +0xAC), then the flat quad +0x98: the quad's tag word := (its top byte) | (the entry's low 24 bits), then the entry := (its top
 *     byte) | (the quad's low 24 bits); the entry is the word at the buffer's +0x70 + 4 * layer; then a DR_MODE from the write pointer (scratchpad 0x70, advanced
 *     0xC), SetDrawMode(p, 0, 0, GetTPage(0, 0, 0x3C0, 0x100), NULL) = tag length 2, word 1 = 0xE1000000 | 0x1F, word 2 = 0, linked the same way; then the flat quad
 *     +0x9C, then a second DR_MODE;
 *   - the write pointer ends 0xD8 above where it began (0xC0 for the six quads, 0x18 for the two DR_MODEs).
 * Two independent expectations: (1) the literal rows (hand-derived complete images, no model, with the vertices worked out by hand including 16-bit wrap-around, a
 * negative layer, KSEG1 pointers); (2) `model()`, the asm's sequence on a shadow image with the sweep's random fill. Neither calls the C. The model is checked against
 * every literal row. ALL of ps1ram and ALL of the scratchpad are compared after every call (sf_diff, whose stray-byte controls go through the same detection
 * function and must return the exact offset); the rows add collateral-store controls inside the slot, the primitives, the ordering-table window and the scratchpad,
 * the sweep one in the scratchpad every 64th case. Flawed models must be rejected by the rows and by the sweep.
 * Fixture bounds (what is NOT varied): the slot is one of the five at D_800BB6B8; the display buffer is at one of three places (KSEG0 or KSEG1 form of its
 * address) and the entry it links into lies in a 0x500-byte window around it (layer -128..127); the primitive buffer is one 0x300-byte window, its write pointer
 * starts at a 4-aligned offset 0..0x40 of it (KSEG0 or KSEG1); the primitives, the slot, the tables and the buffer windows do not overlap; everything else in RAM and
 * the scratchpad is random data it must not touch. */
#include "mojiprim.h"

#define PRW 0x00160000u /* the primitive buffer window */
#define PRW_LEN 0x300u
#define DBW 0x500u
#define DBLO 0x200u /* the window starts this far below the buffer */
#define PTRW 0x00098930u
#define O_X 0x08u
#define O_Y 0x0Au
#define O_ENDIDX 0x7Cu
#define O_WC 0x7Eu
#define O_LAYER 0x3Du
#define O_QUAD 0x88u
#define O_B4 0xB4u
#define FLAW_N 12

static const u32 kDb[3] = {0x00140000u, 0x00141000u, 0x00150000u};

/* {the slot's primitive pointer, the halfword offset in the primitive, the slot halfword (8 = x, 0xA = y), the corner halfword, the added constant} */
typedef struct {
    u16 p, off, axis, q;
    s16 k;
} Vert;
static const Vert kVerts[48] = {
    {0xA0, 0x8, 0x8, 0x88, -1},
    {0xA0, 0xA, 0xA, 0x8A, -1},
    {0xA0, 0x10, 0x8, 0x8C, 1},
    {0xA0, 0x12, 0xA, 0x8E, -1},
    {0xA0, 0x18, 0x8, 0x88, 0},
    {0xA0, 0x1A, 0xA, 0x8A, 0},
    {0xA0, 0x20, 0x8, 0x8C, 0},
    {0xA0, 0x22, 0xA, 0x8E, 0},
    {0xA4, 0x8, 0x8, 0x90, 0},
    {0xA4, 0xA, 0xA, 0x92, 0},
    {0xA4, 0x10, 0x8, 0x94, 0},
    {0xA4, 0x12, 0xA, 0x96, 0},
    {0xA4, 0x18, 0x8, 0x90, -1},
    {0xA4, 0x1A, 0xA, 0x92, 1},
    {0xA4, 0x20, 0x8, 0x94, 1},
    {0xA4, 0x22, 0xA, 0x96, 1},
    {0xA8, 0x8, 0x8, 0x88, -1},
    {0xA8, 0xA, 0xA, 0x8A, -1},
    {0xA8, 0x10, 0x8, 0x88, 0},
    {0xA8, 0x12, 0xA, 0x8A, 0},
    {0xA8, 0x18, 0x8, 0x90, -1},
    {0xA8, 0x1A, 0xA, 0x92, 1},
    {0xA8, 0x20, 0x8, 0x90, 0},
    {0xA8, 0x22, 0xA, 0x92, 0},
    {0xAC, 0x8, 0x8, 0x8C, 0},
    {0xAC, 0xA, 0xA, 0x8E, 0},
    {0xAC, 0x10, 0x8, 0x8C, 1},
    {0xAC, 0x12, 0xA, 0x8E, -1},
    {0xAC, 0x18, 0x8, 0x94, 0},
    {0xAC, 0x1A, 0xA, 0x96, 0},
    {0xAC, 0x20, 0x8, 0x94, 1},
    {0xAC, 0x22, 0xA, 0x96, 1},
    {0x98, 0x8, 0x8, 0x88, 0},
    {0x98, 0xA, 0xA, 0x8A, 0},
    {0x98, 0xC, 0x8, 0x8C, 0},
    {0x98, 0xE, 0xA, 0x8E, 0},
    {0x98, 0x10, 0x8, 0x90, 0},
    {0x98, 0x12, 0xA, 0x92, 0},
    {0x98, 0x14, 0x8, 0x94, 0},
    {0x98, 0x16, 0xA, 0x96, 0},
    {0x9C, 0x8, 0x8, 0x88, 0},
    {0x9C, 0xA, 0xA, 0x8A, 0},
    {0x9C, 0xC, 0x8, 0x8C, 0},
    {0x9C, 0xE, 0xA, 0x8E, 0},
    {0x9C, 0x10, 0x8, 0x90, 0},
    {0x9C, 0x12, 0xA, 0x92, 0},
    {0x9C, 0x14, 0x8, 0x94, 0},
    {0x9C, 0x16, 0xA, 0x96, 0}
};

static u32 ncalls, c_sp_ctl, c_neg, c_small, c_k1, c_dbk1, c_wide, c_edge;
static u32 lit_detect[FLAW_N + 12 + 1];

static void add_windows(SfImg *m) {
    u32 i;

    sf_add(m, SF_REC - 0x20u, 5u * SF_RECLEN + 0x40u);
    sf_add(m, MP_ENDTBL, 0x100u);
    sf_add(m, MP_TBL, MP_TBLLEN);
    sf_add(m, PRW, PRW_LEN);
    sf_add(m, PTRW, 0x10u);
    for (i = 0; i < 3; i++) {
        sf_add(m, kDb[i] - DBLO, DBW);
    }
}

static void report(const char *what, u32 d) {
    fprintf(stderr, "func_8005ACA8: %s: %s differs at 0x%X\n", what, d > PS1_RAM_SIZE ? "the scratchpad" : "ps1ram", d > PS1_RAM_SIZE ? d - 1 - PS1_RAM_SIZE : d - 1);
}

/* The asm's accesses, in order (func_8005ACA8.s of the matching build's split). Notes of what it keeps and reloads:
 *   - the display buffer pointer D_80098934 (t0) is loaded at the LAST gradient vertex, between its second halfword load and its slot-pointer load; it is kept
 *     through the four gradient links and the first flat quad's link and RELOADED after each SetDrawMode (into t0, then a0): a store that changes the variable
 *     in between is not seen by the links that keep it;
 *   - a slot-pointer link (the gradient quads and the flat quads): lb layer, lw slot pointer, [entry address from the kept buffer pointer], lw the tag word
 *     through the pointer, lw the entry, [tag := (tag & 0xFF000000) | (entry & 0xFFFFFF)], sw the tag; then lb layer AGAIN, lw the slot pointer AGAIN, lw the entry
 *     AGAIN (from the new layer), sw the entry := (entry & 0xFF000000) | (pointer & 0xFFFFFF);
 *   - a DR_MODE link (the pointer s1 is kept in a register): lw the tag word, lb layer, lw D_80098934 (the reload), lw the entry, sw the tag, lb layer AGAIN, lw the
 *     entry AGAIN, sw the entry := (entry & 0xFF000000) | (s1 & 0xFFFFFF);
 *   - the end-index byte (+0x7C) is loaded ONCE, after the first corner store and before the second one, and used for the table lookup; the cell-count byte (+0x7E)
 *     is loaded twice, both before the first corner store (the first for the first store, the second for the second store). */

/* the entry's offset from a (kept or reloaded) display buffer pointer and a signed layer: pointer + 0x70 + 4 * layer, the low 29 bits index the image */
static u32 ot_ea(u32 db, u32 layer, int fl) {
    s32 sl = fl == 8 ? (s32)layer : (s32)(s8)layer;

    return MP_OFF(db + (u32)(sl * 4) + 0x70u);
}

/* the link of the primitive the slot word `soff` names (`dbp` is the kept buffer pointer); `fl` 14 keeps the first layer load for the entry store (flawed) */
static void link_slot(SfImg *m, u32 r, u32 soff, u32 dbp, int fl, int skip) {
    u32 l1, p1, tag, ent, l2, p2, ent2, ea1, ea2;

    if (skip) {
        return;
    }
    l1 = sf_ld8(m, r + O_LAYER);
    p1 = sf_ld32(m, r + soff);
    ea1 = ot_ea(dbp, l1, fl);
    tag = sf_ld32(m, MP_OFF(p1));
    ent = sf_ld32(m, ea1);
    sf_st32(m, MP_OFF(p1), (tag & TOPB) | (ent & (u32)PSX_TAG_ADDR_MASK));
    l2 = fl == 14 ? l1 : sf_ld8(m, r + O_LAYER);
    p2 = sf_ld32(m, r + soff);
    ea2 = ot_ea(dbp, l2, fl);
    ent2 = sf_ld32(m, ea2);
    sf_st32(m, ea2, (ent2 & TOPB) | (p2 & (u32)PSX_TAG_ADDR_MASK));
}

/* the link of a DR_MODE (the pointer `s1`): loads the buffer pointer again after the SetDrawMode call (unless the flawed 15 keeps `*dbp`) */
static void link_dr(SfImg *m, u32 r, u32 s1, u32 *dbp, int fl, int skip) {
    u32 tag, l1, ent, l2, ent2, ea1, ea2;

    if (skip) {
        return;
    }
    tag = sf_ld32(m, MP_OFF(s1));
    l1 = sf_ld8(m, r + O_LAYER);
    if (fl != 15) {
        *dbp = sf_ld32(m, 0x00098934u);
    }
    ea1 = ot_ea(*dbp, l1, fl);
    ent = sf_ld32(m, ea1);
    sf_st32(m, MP_OFF(s1), (tag & TOPB) | (ent & (u32)PSX_TAG_ADDR_MASK));
    l2 = fl == 14 ? l1 : sf_ld8(m, r + O_LAYER);
    ea2 = ot_ea(*dbp, l2, fl);
    ent2 = sf_ld32(m, ea2);
    sf_st32(m, ea2, (ent2 & TOPB) | (s1 & (u32)PSX_TAG_ADDR_MASK));
}

/* one vertex halfword: the x or y halfword, the corner halfword, then the primitive pointer from the slot, then the store */
static void vert(SfImg *m, u32 r, const Vert *v) {
    u32 base, qv, p;

    base = sf_ld16(m, r + v->axis);
    qv = sf_ld16(m, r + v->q);
    p = sf_ld32(m, r + v->p);
    sf_st16(m, MP_OFF(p) + v->off, (u16)(base + qv + (u32)(s32)v->k));
}

static void verts(SfImg *m, u32 r, int from, int to, int fl, u32 *dbp) {
    int i;

    for (i = from; i < to; i++) {
        Vert v = kVerts[i];
        u32 base, qv, p;

        if (fl == 3 && i == 2) {
            v.k = -1; /* flaw: x1 of the first gradient quad one less */
        }
        if (fl == 4 && i == 38) {
            v.k = 1; /* flaw: the last flat-quad coordinate of the first flat quad one more */
        }
        if (i == 31) {
            /* the last gradient vertex: both halfwords, THEN the buffer pointer, then the slot pointer and the store */
            base = sf_ld16(m, r + v.axis);
            qv = sf_ld16(m, r + v.q);
            *dbp = sf_ld32(m, 0x00098934u);
            p = sf_ld32(m, r + v.p);
            sf_st16(m, MP_OFF(p) + v.off, (u16)(base + qv + (u32)(s32)v.k));
            continue;
        }
        vert(m, r, &v);
    }
}

/* SetDrawMode(s1, 0, 0, GetTPage(0, 0, 0x3C0, 0x100), NULL) as the PC build's HLE leaves it */
static void set_draw_mode(SfImg *m, u32 s1, int fl) {
    sf_st8(m, MP_OFF(s1) + 3u, 2u);
    sf_st32(m, MP_OFF(s1) + 4u, 0xE1000000u | (fl == 6 ? 0x1Eu : 0x1Fu));
    sf_st32(m, MP_OFF(s1) + 8u, fl == 7 ? 0x1234u : 0u);
}

static void model(SfImg *m, u32 r, u32 *sp, int fl) {
    u32 b1, b2, h, eb, tb, s1, dbp;
    int bf = fl >= 101 ? fl - 100 : 0;
    u32 slotoff[6] = {0xA0, 0xA4, 0xA8, 0xAC, 0x98, 0x9C};
    int i, ord[4] = {0, 1, 2, 3};

    b1 = sf_ld8(m, r + O_WC);
    b2 = sf_ld8(m, r + O_WC);
    h = sf_ld16(m, r + O_B4);
    sf_st16(m, r + 0x8C, (u16)(h + (fl == 1 ? 11u : 12u) * b1));
    h = sf_ld16(m, r + O_B4);
    eb = sf_ld8(m, r + (fl == 12 ? 0x7Du : O_ENDIDX));
    if (fl != 2) {
        sf_st16(m, r + 0x94, (u16)(h + 12u * b2));
    }
    tb = sf_ld8(m, MP_ENDTBL + eb);
    mp_bce4(m, r, tb, sp, bf);
    verts(m, r, 0, 32, fl, &dbp);
    if (fl == 5) {
        ord[1] = 2;
        ord[2] = 1;
    }
    for (i = 0; i < 4; i++) {
        if (fl == 13) {
            dbp = sf_ld32(m, 0x00098934u); /* flawed: the buffer pointer loaded again for each link */
        }
        link_slot(m, r, slotoff[ord[i]], dbp, fl, 0);
    }
    verts(m, r, 32, 40, fl, &dbp);
    if (fl == 13) {
        dbp = sf_ld32(m, 0x00098934u);
    }
    link_slot(m, r, 0x98u, dbp, fl, 0);
    s1 = *sp;
    *sp = s1 + (fl == 10 ? 0x10u : 0xCu);
    set_draw_mode(m, s1, fl);
    link_dr(m, r, s1, &dbp, fl, 0);
    verts(m, r, 40, 48, fl, &dbp);
    if (fl == 13) {
        dbp = sf_ld32(m, 0x00098934u);
    }
    link_slot(m, r, 0x9Cu, dbp, fl, fl == 11);
    s1 = *sp;
    *sp = s1 + (fl == 10 ? 0x10u : 0xCu);
    set_draw_mode(m, s1, fl);
    link_dr(m, r, s1, &dbp, fl, fl == 9);
}

static void scratch_random(u32 sp70) {
    u32 i;

    for (i = 0; i < PS1_SCRATCH_SIZE; i += 4) {
        u32 v = sf_rng();

        memcpy(g_scratch + i, &v, 4);
    }
    memcpy(g_scratch + MP_SP70, &sp70, 4);
    sf_snapshot_scratch();
}

static void expect_sp(u32 sp) {
    memcpy(sf_shadow_sp + MP_SP70, &sp, 4);
}

static void call(u32 r) {
    func_8005ACA8((MojiSlot *)(ps1ram + r));
}

static int run_case(SfImg *pre, u32 slot, u32 sp70, int fl) {
    SfImg want;
    u32 r = SF_REC + slot * SF_RECLEN, sp = sp70, d, at;

    want = *pre;
    model(&want, r, &sp, fl);
    sf_to_ram(pre);
    scratch_random(sp70);
    call(r);
    expect_sp(sp);
    if (fl == 0) {
        ncalls++;
        d = sf_diff(&want);
        if (d != 0) {
            char what[48];

            snprintf(what, sizeof(what), "slot %u", slot);
            report(what, d);
        }
        if ((ncalls & 63u) == 0) {
            sf_to_ram(pre);
            scratch_random(sp70);
            call(r);
            expect_sp(sp);
            at = sf_rng() % PS1_SCRATCH_SIZE;
            g_scratch[at] ^= 0x10u;
            FT_CHECK(sf_diff(&want) == PS1_RAM_SIZE + at + 1u);
            c_sp_ctl++;
        }
        return d != 0;
    }
    return sf_diff(&want) != 0;
}

static void random_case(SfImg *pre, u32 slot, u32 *sp70, u32 sel, int count) {
    u32 r = SF_REC + slot * SF_RECLEN, db, layer, wc, hb, idx;

    sf_random(pre);
    db = kDb[sel % 3u];
    if ((sel & 0x10u) != 0) {
        db |= PS1_KSEG1_BASE;
        c_dbk1 += (u32)count;
    } else {
        db |= PS1_KSEG0_BASE;
    }
    sf_st32(pre, 0x00098934u, db);
    layer = (sel & 0x20u) ? (sf_rng() & 7u) : (sel & 0x40u) ? 0xFFu : (sf_rng() & 0xFFu);
    if ((sel & 0x20u) == 0 && (sel & 0x40u) == 0 && (layer & 0x80u)) {
        c_neg += (u32)count;
    }
    if (layer == 0xFFu) {
        c_edge += (u32)count;
    }
    if (layer < 8) {
        c_small += (u32)count;
    }
    sf_st8(pre, r + O_LAYER, (u8)layer);
    wc = (sel & 0x80u) ? (sf_rng() & 0xFFu) : (sf_rng() & 7u);
    sf_st8(pre, r + O_WC, (u8)wc);
    if (wc > 100) {
        c_wide += (u32)count;
    }
    hb = (sel & 0x100u) ? 0xFFFFu : (sel & 0x200u) ? 0u : (sf_rng() & 0xFFFFu);
    sf_st16(pre, r + O_B4, (u16)hb);
    idx = (sel & 0x400u) ? (sf_rng() & 0xFFu) : (sf_rng() & 7u);
    sf_st8(pre, r + O_ENDIDX, (u8)idx);
    {
        u32 k;

        for (k = 0; k < 8; k++) {
            if ((sf_rng() & 3u) == 0) {
                sf_st16(pre, r + O_QUAD + 2u * k, (u16)((sf_rng() & 1u) ? 0xFFFFu : 0u));
            }
        }
    }
    *sp70 = PRW + 4u * ((sel >> 12) % 17u);
    if ((sel & 0x800u) != 0) {
        *sp70 |= PS1_KSEG1_BASE;
        c_k1 += (u32)count;
    } else {
        *sp70 |= PS1_KSEG0_BASE;
    }
}

static u32 sweep(u32 n, int fl) {
    u32 i, bad = 0;

    for (i = 0; i < n; i++) {
        u32 sel = sf_rng(), slot = (sf_rng() >> 8) % 5u, sp70;
        SfImg pre;

        sf_reset(&pre);
        add_windows(&pre);
        random_case(&pre, slot, &sp70, sel, fl == 0);
        bad += (u32)run_case(&pre, slot, sp70, fl);
    }
    return bad;
}

/* ---- the alias sweeps (m7-card-t8g r2, finding 1): the cases where the asm's order of loads and stores is visible ----
 * The disjoint fixtures above cannot tell the asm's lifetimes from other orders: nothing the function stores is read again. Two overlaps within RAM that the
 * function itself can make (every address is data it is given) are, and both are kept valid (no wild pointer: a 4-aligned primitive over a slot POINTER word writes the
 * word's top byte with a length or a code, 5..0x38, which leaves RAM; those overlaps have no valid run and are not tried):
 *   B) the display buffer pointer D_80098934 sits where a link's ordering-table entry is (the buffer is placed so that buffer + 0x70 + 4 * layer is the variable):
 *      the first link's entry store replaces the variable by the primitive's address. The asm keeps the pointer it loaded at the last gradient vertex through five links
 *      and loads it again after each SetDrawMode, so the later links of the first stretch use the OLD entry address and the later ones the NEW pointer; a model (or C) that
 *      loads it for every link (flaw 13), or never again after a SetDrawMode (flaw 15), has other entry stores;
 *   D) a DR_MODE sits on the slot's own layer word (the write pointer is put so that the first or the second DR_MODE starts at slot + 0x3C): its link's tag store
 *      changes the layer byte (+0x3D) between the two layer loads of the same link, so the entry the asm stores to is the one of the NEW layer; a model that keeps the
 *      first layer load (flaw 14) stores elsewhere. The sixteen primitives' bytes then lie over the slot's own x, y and neighbours, which later vertex stores read: the model
 *      and the C read the same bytes at the same time or the images differ. */
#define AL_DB_LO 0x00098700u /* the alias window of B: the variable with the entries around it */
#define AL_DB_LEN 0x500u
#define FLAW_ALIAS_LO 13
#define FLAW_ALIAS_HI 15
static u32 c_alias_b, c_alias_d, c_alias_d2;

static void alias_windows(SfImg *m, int mode) {
    u32 i;

    sf_add(m, SF_REC - 0x20u, 5u * SF_RECLEN + 0x40u);
    sf_add(m, MP_ENDTBL, 0x100u);
    sf_add(m, MP_TBL, MP_TBLLEN);
    sf_add(m, PRW, PRW_LEN);
    if (mode == 0) {
        sf_add(m, AL_DB_LO, AL_DB_LEN); /* holds PTRW (0x98930) */
    } else {
        sf_add(m, PTRW, 0x10u);
        for (i = 0; i < 3; i++) {
            sf_add(m, kDb[i] - DBLO, DBW);
        }
    }
}

static u32 alias_sweep(u32 n, int fl, int mode) {
    u32 i, bad = 0;

    for (i = 0; i < n; i++) {
        u32 sel = sf_rng(), slot, sp70, r, hi;
        SfImg pre;

        sf_reset(&pre);
        alias_windows(&pre, mode);
        if (mode == 0) {
            u32 layer = (sf_rng() >> 4) % 32u, dbv;

            slot = (sf_rng() >> 8) % 5u;
            random_case(&pre, slot, &sp70, sel, 0);
            r = SF_REC + slot * SF_RECLEN;
            sf_st8(&pre, r + O_LAYER, (u8)layer);
            hi = (sel & 0x10u) ? PS1_KSEG1_BASE : PS1_KSEG0_BASE;
            dbv = hi | (0x00098934u - 0x70u - 4u * layer);
            sf_st32(&pre, 0x00098934u, dbv);
            /* the end index and the colour entry stay as random_case made them */
            if (fl == 0) {
                c_alias_b++;
            }
        } else {
            /* the DR_MODE on the layer word: the first one when the write pointer starts 0xC0 below it, the second when it starts 0xCC below it; slot 1..4 so that
             * the primitives (0xC0 bytes below the DR_MODE) stay inside the slots' window */
            u32 which = sel & 1u;

            slot = 1u + (sf_rng() >> 8) % 4u;
            random_case(&pre, slot, &sp70, sel, 0);
            r = SF_REC + slot * SF_RECLEN;
            hi = (sp70 & PS1_KSEG1_BASE) == PS1_KSEG1_BASE ? PS1_KSEG1_BASE : PS1_KSEG0_BASE;
            sp70 = hi | (r + 0x3Cu - 0xC0u - 0xCu * which);
            if (fl == 0) {
                if (which) {
                    c_alias_d2++;
                } else {
                    c_alias_d++;
                }
            }
        }
        bad += (u32)run_case(&pre, slot, sp70, fl);
    }
    return bad;
}

/* ---- the literal rows: hand-derived images ---- */
typedef struct {
    u32 slot, x, y, hb4, wc, endidx, entry, layer, db_hi, db_sel, sp_off, sp_hi, ot_in;
    u16 q[8];
    u16 g4[4][8]; /* the four gradient quads' halfwords in memory order x0 y0 x1 y1 x2 y2 x3 y3 */
    u16 f4[8];    /* the flat quads' (both the same): x0 y0 x1 y1 x2 y2 x3 y3 */
    u16 q2;       /* the rebuilt corner halfword */
} Row;

static const Row kRows[] = {
    /* X = 16, Y = 32, margin 5, 3 cells (36), corners (-5,-5) (_,-5) (-5,29) (_,29); the rebuilt q2 = q6 = 41; layer 2 at buffer 0 (KSEG0), end index 1 -> entry 1 */
    {1, 16, 32, 5, 3, 1, 1, 2, PS1_KSEG0_BASE, 0, 8, PS1_KSEG0_BASE, 0x07112233u,
     {0xFFFB, 0xFFFB, 0x1234, 0xFFFB, 0xFFFB, 29, 0x4321, 29},
     {{10, 26, 58, 26, 11, 27, 57, 27}, {11, 61, 57, 61, 10, 62, 58, 62}, {10, 26, 11, 27, 10, 62, 11, 61}, {57, 27, 58, 26, 57, 61, 58, 62}},
     {11, 27, 57, 27, 11, 61, 57, 61}, 41},
    /* wrap-around, layer -1 (the entry 4 bytes below the buffer's +0x70), the buffer in KSEG1 form, the write pointer in KSEG1 form, the end index 0 -> entry 0 */
    {3, 0xFFF0, 16, 0xFFFF, 255, 0, 0, 0xFF, PS1_KSEG1_BASE, 1, 0x20, PS1_KSEG1_BASE, TOPB,
     {0, 0, 0x5555, 0x8000, 0xFFFF, 0x7FFF, 0x6666, 0x7FFF},
     {{65519, 15, 3044, 32783, 65520, 16, 3043, 32784}, {65519, 32783, 3043, 32783, 65518, 32784, 3044, 32784}, {65519, 15, 65520, 16, 65518, 32784, 65519, 32783},
      {3043, 32784, 3044, 32783, 3043, 32783, 3044, 32784}},
     {65520, 16, 3043, 32784, 65519, 32783, 3043, 32783}, 3059},
};

static void literal_rows(void) {
    static const u8 ent[12] = {10, 11, 12, 13, 14, 15, 20, 21, 22, 23, 24, 25};
    SfImg pre, want;
    u32 i, k, j, c, r, d, fl, P, sp, db, ot, A[8], at_tag[8];

    for (i = 0; i < sizeof(kRows) / sizeof(kRows[0]); i++) {
        const Row *w = &kRows[i];

        sf_reset(&pre);
        add_windows(&pre);
        memset(pre.buf, 0xA5, pre.used);
        for (k = 0; k < 12; k++) {
            sf_st8(&pre, MP_TBL + k, ent[k]);
        }
        for (k = 0; k < 16; k++) {
            sf_st8(&pre, MP_GRAD + k, (u8)(0x81 + k));
        }
        r = SF_REC + w->slot * SF_RECLEN;
        P = PRW + w->sp_off;
        sp = w->sp_hi | P;
        db = kDb[w->db_sel];
        sf_st32(&pre, 0x00098934u, w->db_hi | db);
        sf_st16(&pre, r + O_X, (u16)w->x);
        sf_st16(&pre, r + O_Y, (u16)w->y);
        sf_st16(&pre, r + O_B4, (u16)w->hb4);
        sf_st8(&pre, r + O_WC, (u8)w->wc);
        sf_st8(&pre, r + O_ENDIDX, (u8)w->endidx);
        sf_st8(&pre, r + O_LAYER, (u8)w->layer);
        sf_st8(&pre, MP_ENDTBL + w->endidx, (u8)w->entry);
        for (k = 0; k < 8; k++) {
            sf_st16(&pre, r + O_QUAD + 2 * k, w->q[k]);
        }
        ot = db + 0x70u + 4u * (u32)(s32)(s8)w->layer;
        sf_st32(&pre, ot, w->ot_in);
        want = pre;
        /* the rebuilt corner halfwords */
        sf_st16(&want, r + 0x8C, w->q2);
        sf_st16(&want, r + 0x94, w->q2);
        /* the primitives' addresses: two flat quads, four gradient quads, two DR_MODEs after them */
        A[0] = P;
        A[1] = P + 0x18;
        for (k = 0; k < 4; k++) {
            A[2 + k] = P + 0x30 + 0x24 * k;
        }
        A[6] = P + 0xC0;
        A[7] = P + 0xCC;
        for (k = 0; k < 6; k++) {
            sf_st32(&want, r + 0x98 + 4 * k, w->sp_hi | A[k]);
        }
        /* the flat quads */
        for (k = 0; k < 2; k++) {
            sf_st8(&want, A[k] + 3, 5);
            sf_st8(&want, A[k] + 7, 0x2A);
            for (c = 0; c < 3; c++) {
                sf_st8(&want, A[k] + 4 + c, ent[w->entry * 6 + 3 * k + c]);
            }
            for (j = 0; j < 8; j++) {
                sf_st16(&want, A[k] + 8 + 2 * j, w->f4[j]);
            }
        }
        /* the gradient quads */
        for (k = 0; k < 4; k++) {
            sf_st8(&want, A[2 + k] + 3, 8);
            sf_st8(&want, A[2 + k] + 7, 0x38);
            for (j = 0; j < 4; j++) {
                for (c = 0; c < 3; c++) {
                    sf_st8(&want, A[2 + k] + 4 + 8 * j + c, (u8)(0x81 + 4 * k + j));
                }
                sf_st16(&want, A[2 + k] + 8 + 8 * j, w->g4[k][2 * j]);
                sf_st16(&want, A[2 + k] + 0xA + 8 * j, w->g4[k][2 * j + 1]);
            }
        }
        /* the two DR_MODEs */
        for (k = 6; k < 8; k++) {
            sf_st8(&want, A[k] + 3, 2);
            sf_st32(&want, A[k] + 4, 0xE100001Fu);
            sf_st32(&want, A[k] + 8, 0);
        }
        /* the chain: entry -> DR2 -> flat 1 -> DR1 -> flat 0 -> gradient 3 -> 2 -> 1 -> 0 -> the entry's old link; each tag keeps its top byte (its length) */
        {
            static const u8 len_of[8] = {5, 5, 8, 8, 8, 8, 2, 2};
            static const u8 next_of[8] = {5, 6, 0xFF, 2, 3, 4, 0, 1}; /* the tag k links to the tag next_of[k]; 0xFF = the entry's old link */

            for (k = 0; k < 8; k++) {
                at_tag[k] = A[k];
                sf_st32(&want, at_tag[k], ((u32)len_of[k] << 24) | (next_of[k] == 0xFF ? (w->ot_in & (u32)PSX_TAG_ADDR_MASK) : (A[next_of[k]] & (u32)PSX_TAG_ADDR_MASK)));
            }
            sf_st32(&want, ot, (w->ot_in & TOPB) | (A[7] & (u32)PSX_TAG_ADDR_MASK));
        }
        if (i == 0) {
            sf_snapshot();
        }
        {
            SfImg mi = pre;
            u32 sp2 = sp;

            model(&mi, r, &sp2, 0);
            FT_CHECK(sf_diff_img(&mi, &want) == 0);
            FT_CHECK(sp2 == sp + 0xD8u);
        }
        sf_to_ram(&pre);
        scratch_random(sp);
        call(r);
        expect_sp(sp + 0xD8u);
        d = sf_diff(&want);
        if (d != 0) {
            char what[32];

            snprintf(what, sizeof(what), "literal row %u", i);
            report(what, d);
        }
        FT_CHECK(d == 0);
        /* collateral-store controls: the slot, the primitive window past the last packet, the entry's neighbour and the scratchpad (first, middle, last) */
        {
            u32 ctl[3] = {r + 0x30u, P + 0xD8u + 4u, ot + 4u};

            for (k = 0; k < 3; k++) {
                sf_to_ram(&pre);
                scratch_random(sp);
                call(r);
                expect_sp(sp + 0xD8u);
                ps1ram[ctl[k]] ^= 1u;
                FT_CHECK(sf_diff(&want) == ctl[k] + 1u);
            }
        }
        for (k = 0; k < 3; k++) {
            static const u32 SP_AT[3] = {0, 0x40, 0x1FFF};

            sf_to_ram(&pre);
            scratch_random(sp);
            call(r);
            expect_sp(sp + 0xD8u);
            g_scratch[SP_AT[k]] ^= 1u;
            FT_CHECK(sf_diff(&want) == PS1_RAM_SIZE + SP_AT[k] + 1u);
            c_sp_ctl++;
        }
        for (fl = 1; fl <= FLAW_N + 12; fl++) {
            int f = fl <= FLAW_N ? (int)fl : (int)(100 + fl - FLAW_N);
            SfImg fw = pre;
            u32 spf = sp;

            sf_to_ram(&pre);
            scratch_random(sp);
            call(r);
            sf_quiet = 1;
            model(&fw, r, &spf, f);
            sf_quiet = 0;
            expect_sp(spf);
            if (sf_diff(&fw) != 0) {
                lit_detect[fl]++;
            }
        }
    }
}

void functest_func_8005ACA8(void) {
    u32 fl, bad;

    memset(lit_detect, 0, sizeof(lit_detect));
    ncalls = c_sp_ctl = c_neg = c_small = c_k1 = c_dbk1 = c_wide = c_edge = c_alias_b = c_alias_d = c_alias_d2 = 0;
    literal_rows();
    sf_snapshot();
    for (fl = 1; fl <= FLAW_N + 12; fl++) {
        if (lit_detect[fl] == 0) {
            fprintf(stderr, "func_8005ACA8: flawed model %u is not rejected by any literal row\n", fl);
            FT_CHECK(0);
        }
    }
    FT_CHECK(sweep(5000, 0) == 0);
    FT_CHECK(ncalls >= 5000);
    FT_CHECK(c_sp_ctl > 70 + 12 && c_neg > 300 && c_small > 1000 && c_k1 > 1500 && c_dbk1 > 1500 && c_wide > 800 && c_edge > 300);
    FT_CHECK(alias_sweep(1500, 0, 0) == 0);
    FT_CHECK(alias_sweep(1500, 0, 1) == 0);
    FT_CHECK(c_alias_b >= 1500 && c_alias_d > 500 && c_alias_d2 > 500);
    for (fl = FLAW_ALIAS_LO; fl <= FLAW_ALIAS_HI; fl++) {
        int mode = fl == 14 ? 1 : 0; /* 13 and 15 change which pointer the links use (B), 14 which layer (D) */

        sf_quiet = 1;
        bad = alias_sweep(400, (int)fl, mode);
        sf_quiet = 0;
        if (bad == 0) {
            fprintf(stderr, "func_8005ACA8: flawed order %u not detected by the alias sweep %c\n", fl, mode ? 'D' : 'B');
        }
        FT_CHECK(bad > 0);
    }
    for (fl = 1; fl <= FLAW_N + 12; fl++) {
        int f = fl <= FLAW_N ? (int)fl : (int)(100 + fl - FLAW_N);

        sf_quiet = 1;
        bad = sweep(300, f);
        sf_quiet = 0;
        if (bad == 0) {
            fprintf(stderr, "func_8005ACA8: flaw %d not detected by the sweep\n", f);
        }
        FT_CHECK(bad > 0);
    }
}
