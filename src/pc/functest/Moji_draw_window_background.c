/* DATA-OK: test file, not game data (offsets and synthetic values only). */
/* Equivalence test of the FUNCTIONAL `Moji_draw_window_background` (src/main/collide_moji_hud.c; asm: asm/us/main/nonmatchings/collide_moji_hud/Moji_draw_window_background.s of the matching build's
 * split): the MojiDrawFn that draws a message window's background (m7-card-t8g): the right corners of the window's corner array are rebuilt from the margin and
 * the width in cells, Moji_build_window_prims (production C, run for real) builds the six primitives for the colour entry of the end index, 48 vertex halfwords are
 * stored (slot x/y + the corner array +/- one pixel), the six primitives are linked into the layer's ordering-table entry of the display buffer, and two DR_MODE
 * packets (the draw mode, texture page 0x3C0/0x100) are taken from the primitive buffer, filled by SetDrawMode (the PC build's HLE) and linked. The expectation
 * is the asm in the asm's load/store order, read instruction by instruction:
 *   - the corner array: halfword +0x8C := hB4 + 12 * wcells, +0x94 := the same (the halfword and the cell byte are loaded for each store);
 *   - Moji_build_window_prims(slot, Moji_window_colour_by_end[byte +0x7C]) (mojiprim.h's `mp_bce4`, the asm of that function, is the model of what it leaves behind);
 *   - the vertices as `kVerts` below, TAKEN FROM THE ASM by a script that listed every `sh` with its two `lhu` and its `addiu` (the 32 gradient-quad halfwords at
 *     slot +0xA0..+0xAC, then 8 for the flat quad at +0x98, then 8 for the one at +0x9C), each value the x or y halfword (+8/+0xA) plus a corner halfword plus
 *     -1/0/+1, stored to the primitive the slot's pointer names (read again before each store);
 *   - the links, with the display buffer's address (D_80098934) and the layer byte (+0x3D, signed) loaded as the asm loads them: for each of the four gradient
 *     quads (+0xA0, +0xA4, +0xA8, +0xAC), then the flat quad +0x98: the quad's tag word := (its top byte) | (the entry's low 24 bits), then the entry := (its top
 *     byte) | (the quad's low 24 bits); the entry is the word at the buffer's +0x70 + 4 * layer; then a DR_MODE from the write pointer (scratchpad 0x70, advanced
 *     0xC), SetDrawMode(p, 0, 0, GetTPage(0, 0, 0x3C0, 0x100), NULL) = tag length 2, word 1 = 0xE1000000 | 0x1F, word 2 = 0, linked the same way; then the flat quad
 *     +0x9C, then a second DR_MODE with the semi-transparency mode 2: SetDrawMode(p, 0, 0, GetTPage(0, 2, 0x3C0, 0x100), NULL), word 1 = 0xE1000000 | 0x5F (the
 *     asm sets a1 = 2 at 0x8005B2A4, after the first SetDrawMode, and nothing changes it before the second GetTPage; m7-lane6big1 found the C and this test passing
 *     0 there, flawed model 24);
 *   - the write pointer ends 0xD8 above where it began (0xC0 for the six quads, 0x18 for the two DR_MODEs).
 * Two independent expectations: (1) the literal rows (hand-derived complete images, no model, with the vertices worked out by hand including 16-bit wrap-around, a
 * negative layer, KSEG1 pointers); (2) `model()`, the asm's sequence on a shadow image with the sweep's random fill. Neither calls the C. The model is checked against
 * every literal row. ALL of ps1ram and ALL of the scratchpad are compared after every call (sf_diff, whose stray-byte controls go through the same detection
 * function and must return the exact offset); the rows add collateral-store controls inside the slot, the primitives, the ordering-table window and the scratchpad,
 * the sweep one in the scratchpad every 64th case. Flawed models must be rejected by the rows and by the sweep.
 * Fixture bounds (what is NOT varied): the slot is one of the five at Moji_work; the display buffer is at one of three places (KSEG0 or KSEG1 form of its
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
    fprintf(stderr, "Moji_draw_window_background: %s: %s differs at 0x%X\n", what, d > PS1_RAM_SIZE ? "the scratchpad" : "ps1ram", d > PS1_RAM_SIZE ? d - 1 - PS1_RAM_SIZE : d - 1);
}

/* The asm's accesses, in order (Moji_draw_window_background.s of the matching build's split). Notes of what it keeps and reloads:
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
    l2 = (fl == 14 || fl == 19) ? l1 : sf_ld8(m, r + O_LAYER);
    p2 = (fl == 18 || (fl == 23 && soff == 0xACu)) ? p1 : sf_ld32(m, r + soff);
    ea2 = ot_ea(dbp, l2, fl);
    ent2 = sf_ld32(m, ea2);
    sf_st32(m, ea2, (ent2 & TOPB) | (p2 & (u32)PSX_TAG_ADDR_MASK));
}

/* the link of a DR_MODE (the pointer `s1`): loads the buffer pointer again after the SetDrawMode call (unless the flawed 15 keeps `*dbp`, or the flawed 16 does
 * so after the SECOND SetDrawMode only: the reload the t8g r2 review showed to be observable) */
static void link_dr(SfImg *m, u32 r, u32 s1, u32 *dbp, int fl, int skip, int second) {
    u32 tag, l1, ent, l2, ent2, ea1, ea2;

    if (skip) {
        return;
    }
    tag = sf_ld32(m, MP_OFF(s1));
    l1 = sf_ld8(m, r + O_LAYER);
    if (fl != 15 && !((fl == 16 || fl == 21) && second)) {
        *dbp = sf_ld32(m, 0x00098934u);
    }
    ea1 = ot_ea(*dbp, l1, fl);
    ent = sf_ld32(m, ea1);
    sf_st32(m, MP_OFF(s1), (tag & TOPB) | (ent & (u32)PSX_TAG_ADDR_MASK));
    l2 = (fl == 14 || fl == 20) ? l1 : sf_ld8(m, r + O_LAYER);
    ea2 = ot_ea(*dbp, l2, fl);
    ent2 = sf_ld32(m, ea2);
    sf_st32(m, ea2, (ent2 & TOPB) | (s1 & (u32)PSX_TAG_ADDR_MASK));
}

/* one vertex halfword: the x or y halfword, the corner halfword, then the primitive pointer from the slot, then the store */
static u32 vk_p; /* the flawed model 17 keeps a primitive's pointer for its eight stores */

static void vert(SfImg *m, u32 r, const Vert *v, int fl, int first) {
    u32 base, qv, p;

    base = sf_ld16(m, r + v->axis);
    qv = sf_ld16(m, r + v->q);
    p = (fl == 17 && !first) ? vk_p : sf_ld32(m, r + v->p);
    vk_p = p;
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
            if (fl != 22) {
                *dbp = sf_ld32(m, 0x00098934u);
            }
            p = (fl == 17 && (i % 8) != 0) ? vk_p : sf_ld32(m, r + v.p);
            vk_p = p;
            sf_st16(m, MP_OFF(p) + v.off, (u16)(base + qv + (u32)(s32)v.k));
            if (fl == 22) {
                *dbp = sf_ld32(m, 0x00098934u); /* flawed: the buffer pointer after the last vertex store (what the C did before t8g r4) */
            }
            continue;
        }
        vert(m, r, &v, fl, (i % 8) == 0);
    }
}

/* SetDrawMode(s1, 0, 0, GetTPage(0, abr, 0x3C0, 0x100), NULL) as the PC build's HLE leaves it: abr 0 for the first DR_MODE, 2 for the `second` (flawed 24 keeps 0) */
static void dr_mode_fill(SfImg *m, u32 s1, int fl, int second) {
    u32 abr = (second && fl != 24) ? 2u : 0u;

    sf_st8(m, MP_OFF(s1) + 3u, 2u);
    sf_st32(m, MP_OFF(s1) + 4u, 0xE1000000u | (abr << 5) | (fl == 6 ? 0x1Eu : 0x1Fu));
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
    dr_mode_fill(m, s1, fl, 0);
    link_dr(m, r, s1, &dbp, fl, 0, 0);
    verts(m, r, 40, 48, fl, &dbp);
    if (fl == 13) {
        dbp = sf_ld32(m, 0x00098934u);
    }
    link_slot(m, r, 0x9Cu, dbp, fl, fl == 11);
    s1 = *sp;
    *sp = s1 + (fl == 10 ? 0x10u : 0xCu);
    if (fl == 21) {
        dbp = sf_ld32(m, 0x00098934u); /* flawed: the reload before the second SetDrawMode instead of after it */
    }
    dr_mode_fill(m, s1, fl, 1);
    link_dr(m, r, s1, &dbp, fl, fl == 9, 1);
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
    Moji_draw_window_background((MojiSlot *)(ps1ram + r));
}

/* the pin audit (m7-card-t8g r4): while audit_fl is set, run_case does not call the C; it runs the asm's model and the flawed model audit_fl on the case and counts the
 * valid runs (sf_oob: windows, KSEG0/KSEG1 pointers, width-specific alignment) and those on which the two leave another image or scratchpad word */
static int audit_fl;
static u32 audit_valid, audit_sep;

static int run_case(SfImg *pre, u32 slot, u32 sp70, int fl) {
    SfImg want;
    u32 r = SF_REC + slot * SF_RECLEN, sp = sp70, d, at;

    if (audit_fl != 0) {
        SfImg a = *pre, b = *pre;
        u32 s1 = sp70, s2 = sp70;
        int q0 = sf_quiet;

        sf_quiet = 1;
        sf_oob = 0;
        model(&a, r, &s1, 0);
        if (sf_oob == 0) {
            audit_valid++;
            model(&b, r, &s2, audit_fl);
            if (s1 != s2 || sf_diff_img(&a, &b) != 0) {
                audit_sep++;
            }
        }
        sf_quiet = q0;
        return 0;
    }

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
 * function itself can make (every address is data it is given) are, and both are kept valid (no wild pointer; the overlaps of a primitive with the slot's own
 * pointer words and layer word are the overlay sweeps, further down, which keep only the valid runs):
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
#define FLAW_ALIAS_HI 16
#define FLAW_LIFE_LO 17 /* the lifetimes of the slot-pointer loads and the layer loads of the slot links (m7-card-t8g r3) */
#define FLAW_LIFE_HI 20
static u32 c_alias_b, c_alias_d, c_alias_d2, c_alias_e;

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

/* E) (t8g r3, the review of r2): the ordering-table entry IS the pointer variable and the primitives lie below it, so every link's entry store replaces the
 * variable and the reload after the SECOND SetDrawMode picks the entry of the second flat quad's primitive, not the one the five links before it used. The write
 * pointer P and the buffer pointer are the same address with P + 0x70 + 4 * layer = 0x98934 (D_80098934 itself), layer 27..113 (the eight packets P..P+0xD7 then
 * end below the variable; a smaller layer puts them over it: a wild pointer, no valid run). In the asm's order the variable is: the old buffer pointer (P) through
 * the first five links, the last of which stores P (flat quad 0) into it; the first DR_MODE reloads P and stores P+0xC0; the second flat quad (kept pointer P) stores
 * P+0x18; the second DR_MODE reloads P+0x18, so its entry is at P+0x18+0x70+4*layer = 0x9894C, and the variable ends P+0x18; a link that kept the older pointer (flaw 16,
 * and the production mutant without that reload) stores P+0xCC into the variable. All four KSEG0/KSEG1 forms of the two pointers, slots 0..4. */
static void alias_e_case(SfImg *pre, u32 layer, u32 form, u32 slot, u32 *sp70) {
    u32 sel = sf_rng(), r = SF_REC + slot * SF_RECLEN, P = 0x00098934u - 0x70u - 4u * layer;

    alias_windows(pre, 0);
    random_case(pre, slot, sp70, sel, 0);
    sf_st8(pre, r + O_LAYER, (u8)layer);
    *sp70 = ((form & 1u) ? PS1_KSEG1_BASE : PS1_KSEG0_BASE) | P;
    sf_st32(pre, 0x00098934u, ((form & 2u) ? PS1_KSEG1_BASE : PS1_KSEG0_BASE) | P);
}

static u32 alias_e_sweep(int fl, u32 *count) {
    u32 layer, form, bad = 0;

    for (layer = 27; layer <= 113; layer++) {
        for (form = 0; form < 4; form++) {
            u32 slot = (layer + form) % 5u, sp70;
            SfImg pre;

            sf_reset(&pre);
            alias_e_case(&pre, layer, form, slot, &sp70);
            bad += (u32)run_case(&pre, slot, sp70, fl);
            if (fl == 0) {
                (*count)++;
            }
        }
    }
    return bad;
}

/* The reload after the second SetDrawMode against a reload before it (flawed model 21; the C mutant `o3`): they differ only if the DR_MODE packet lies over the
 * variable D_80098934, and SetDrawMode then writes the packet's tag byte (+3, the length 2), the code word (0xE100005F) or the zero word over it, so the reload after it
 * reads a pointer that is not KSEG0/KSEG1 and the asm's run is not valid (the PC build aborts). The three placements are run on the model of the asm: each must leave
 * the window rule (sf_oob), while flawed 21 stays inside it: that is the whole difference, and it is not a valid run. */
static void alias_e2(void) {
    u32 off;

    for (off = 0; off < 12u; off += 4u) {
        SfImg pre, w;
        u32 slot = 1, sp70, r = SF_REC + slot * SF_RECLEN, sp;
        int fl;

        for (fl = 0; fl <= 21; fl += 21) {
            sf_reset(&pre);
            alias_windows(&pre, 0);
            random_case(&pre, slot, &sp70, 0x10u, 0);
            sf_st8(&pre, r + O_LAYER, 0);
            sf_st32(&pre, 0x00098934u, PS1_KSEG0_BASE | 0x00098A00u);
            sp70 = PS1_KSEG0_BASE | (0x00098934u - 0xCCu - off); /* the second DR_MODE (write pointer + 0xCC) lies on the variable (+0, +4, +8) */
            w = pre;
            sp = sp70;
            sf_quiet = 1;
            sf_oob = 0;
            model(&w, r, &sp, fl);
            sf_quiet = 0;
            FT_CHECK((sf_oob != 0) == (fl == 0));
        }
    }
}

/* the reviewer's case spelled out, with an expectation that does not use the model: slot 0, layer 31, write pointer and buffer 0x80098848; the variable ends 0x80098860 */
static void alias_e_literal(void) {
    SfImg pre;
    u32 sp70, r = SF_REC;

    sf_reset(&pre);
    alias_e_case(&pre, 31, 0, 0, &sp70);
    sf_st8(&pre, r + O_ENDIDX, 0);
    sf_st8(&pre, MP_ENDTBL, 0);
    sf_st8(&pre, r + O_WC, 1);
    FT_CHECK(sp70 == (PS1_KSEG0_BASE | 0x00098848u));
    FT_CHECK(run_case(&pre, 0, sp70, 0) == 0);
    FT_CHECK(*(u32 *)(ps1ram + 0x98934u) == (PS1_KSEG0_BASE | 0x00098860u)); /* the second flat quad's primitive (P + 0x18) */
    FT_CHECK((*(u32 *)(ps1ram + 0x9894Cu) & (u32)PSX_TAG_ADDR_MASK) == 0x098914u); /* the entry of the second reload holds the second DR_MODE (P + 0xCC) */
}

/* ---- the overlay sweeps (m7-card-t8g r3, the review of r2) ----
 * r2 argued that the slot-pointer reloads (the primitive pointer loaded again for each vertex halfword, the second load of the pointer in a link, the layer loaded again
 * in a slot link) cannot change a result "because a primitive over a slot's own pointer word makes a wild pointer". That is not so: a vertex halfword stores an
 * arbitrary 16-bit value, so a vertex that lies on the low half of a slot pointer word leaves a valid pointer to another place (the top byte stays), and a link's tag
 * store at the slot's layer word changes the layer between the two loads of a slot link, as the DR_MODE does in sweep D. These sweeps put the write pointer over the slot
 * (the packets over the slot's own fields), keep the VALID runs (the model of the asm stays inside the windows and dereferences KSEG0/KSEG1 pointers only: sf_oob) and
 * check the C against the model on them:
 *   R) any write pointer r + 0x40 .. r + 0xFC;
 *   V) a vertex word of primitive t lies on its own pointer word (the write pointer is put there), and the slot's corner halfword that feeds the store on the pointer's low
 *      half is set so that the new pointer is 4..0x180 bytes away: the asm loads the pointer for the next vertex and stores to the NEW place, a function that keeps the
 *      pointer (flawed model 17) to the old one;
 *   D2) the primitive t lies on the slot's layer word (its tag word on r + 0x3C): the link's tag store changes the layer byte between the two layer loads; a slot link that
 *      keeps the first layer (flawed model 19) stores to the entry of the old layer.
 * The second load of the pointer in a slot link (flawed model 18) is NOT pinned (the r3 text said it was, wrongly; the review of r3 showed a valid run): a vertex store
 * can make the pointer point at its own word, the link's tag store then replaces it, and the second load sees the new value. `self_ptr_directed` is the reviewer's case,
 * V has a self-pointer mode for about half of its cases (one selector bit) and S enumerates every self-pointer shape; 18 must differ there. The valid-run filter (sf_oob) also rejects a
 * misaligned halfword or word access (an address error on the R3000); byte accesses are unrestricted. */
#define OV_LO 0x000BB600u
#define OV_LEN 0x600u
static u32 c_ov_try[3], c_ov_ok[3], c_self_try, c_self_ok, c_s_try, c_s_ok;

static void ov_windows(SfImg *m) {
    u32 i;

    sf_add(m, OV_LO, OV_LEN);
    sf_add(m, MP_ENDTBL, 0x100u);
    sf_add(m, MP_TBL, MP_TBLLEN);
    sf_add(m, PTRW, 0x10u);
    for (i = 0; i < 3; i++) {
        sf_add(m, kDb[i] - DBLO, DBW);
    }
}

/* the slot offset of the pointer word of primitive t (0, 1 the flat quads, 2..5 the gradient quads) and where the builder puts the primitive from the write pointer */
static const u32 kPtrWord[6] = {0x98, 0x9C, 0xA0, 0xA4, 0xA8, 0xAC};
static const u32 kPrimOff[6] = {0, 0x18, 0x30, 0x54, 0x78, 0x9C};

/* family V / S: the vertex halfword at offset WF/WG[wi] of primitive t lies on the primitive's own pointer word (the write pointer is put there), and the slot's corner
 * halfword that feeds that store is set so that the new pointer is `delta` bytes from the primitive (mode 0), or POINTS AT ITS OWN WORD (mode 1, the review of r3: the
 * link's tag store at the packet then changes the pointer word between the two loads of the slot link). Returns the write pointer. */
static u32 v_setup(SfImg *pre, u32 r, u32 t, u32 wi, u32 sel, u32 delta, int self) {
    static const u32 WF[4] = {8, 0xC, 0x10, 0x14}, WG[4] = {8, 0x10, 0x18, 0x20};
    u32 w = (t < 2u ? WF : WG)[wi & 3u], base = t == 0 ? 32u : t == 1 ? 40u : (t - 2u) * 8u, row, newlow, k, P;

    P = r + kPtrWord[t] - w - kPrimOff[t];
    for (row = base; row < base + 8u && kVerts[row].off != w; row++) {
    }
    FT_CHECK(row < base + 8u);
    newlow = self ? ((P + kPrimOff[t] + w) & 0xFFFFu) : ((P + kPrimOff[t] + ((sel & 0x1000u) ? delta : 0u - delta)) & 0xFFFFu);
    k = (newlow - sf_ld16(pre, r + kVerts[row].axis) - (u32)(s32)kVerts[row].k) & 0xFFFFu;
    sf_st16(pre, r + kVerts[row].q, (u16)k);
    return P;
}

static u32 ov_sweep(u32 n, int fl, u32 fam) {
    u32 i, bad = 0;

    for (i = 0; i < n; i++) {
        u32 sel = sf_rng(), slot = (sf_rng() >> 8) % 5u, sp70, r, P, hi, t, k, ok;
        int self = 0;
        SfImg pre, m;
        int q0 = sf_quiet;

        sf_reset(&pre);
        ov_windows(&pre);
        random_case(&pre, slot, &sp70, sel, 0);
        r = SF_REC + slot * SF_RECLEN;
        hi = (sel & 0x800u) ? PS1_KSEG1_BASE : PS1_KSEG0_BASE;
        t = (sf_rng() >> 6) % 6u;
        if (fam == 0) {
            /* any write pointer r + 0x40 .. r + 0xFC; a quarter at any byte (a misaligned halfword or word access is not a valid run, but byte stores are) */
            P = (sel & 0x6000u) == 0 ? r + 0x40u + (sf_rng() >> 3) % 0xBDu : r + 0x40u + 4u * ((sf_rng() >> 3) % 0x30u);
        } else if (fam == 1) {
            self = (sel & 0x2000u) != 0; /* about half of V (one selector bit) points the moved pointer at its own word */
            P = v_setup(&pre, r, t, (sf_rng() >> 9) & 3u, sel, 4u * (1u + (sf_rng() >> 5) % 0x60u), self);
        } else {
            P = r + 0x3Cu - kPrimOff[t];
        }
        sp70 = hi | P;
        m = pre;
        k = sp70;
        sf_quiet = 1;
        sf_oob = 0;
        model(&m, r, &k, 0);
        sf_quiet = q0;
        ok = sf_oob == 0;
        if (fl == 0) {
            c_ov_try[fam]++;
            c_ov_ok[fam] += ok;
            c_self_try += (u32)self;
            c_self_ok += (u32)(self && ok);
        }
        if (ok) {
            bad += (u32)run_case(&pre, slot, sp70, fl);
        }
    }
    return bad;
}

/* family S (the review of r3): every self-pointer shape, enumerated: five slots x six primitives x four vertex words x both write-pointer forms x both buffer-pointer forms
 * x four random fills of everything else; the VALID runs only. */
static u32 ov_self_sweep(int fl) {
    u32 slot, t, wi, hi, dh, rep, bad = 0;

    for (slot = 0; slot < 5; slot++) {
        for (t = 0; t < 6; t++) {
            for (wi = 0; wi < 4; wi++) {
                for (hi = 0; hi < 2; hi++) {
                    for (dh = 0; dh < 2; dh++) {
                        for (rep = 0; rep < 4; rep++) {
                            u32 sel = sf_rng() & ~0x810u, sp70, r = SF_REC + slot * SF_RECLEN, P, k, ok;
                            SfImg pre, m;

                            sf_reset(&pre);
                            ov_windows(&pre);
                            random_case(&pre, slot, &sp70, sel | (dh ? 0x10u : 0u), 0);
                            P = v_setup(&pre, r, t, wi, sel, 0, 1);
                            sp70 = (hi ? PS1_KSEG1_BASE : PS1_KSEG0_BASE) | P;
                            m = pre;
                            k = sp70;
                            sf_quiet = 1;
                            sf_oob = 0;
                            model(&m, r, &k, 0);
                            sf_quiet = fl != 0;
                            ok = sf_oob == 0;
                            if (fl == 0) {
                                c_s_try++;
                                c_s_ok += ok;
                            }
                            if (ok) {
                                bad += (u32)run_case(&pre, slot, sp70, fl);
                            }
                            sf_quiet = 0;
                        }
                    }
                }
            }
        }
    }
    return bad;
}

/* What S2 shows (valid runs per link t, printed by the test): the sweeps S and S2 only find valid self-pointer runs that separate flawed 18 for t = 0 (the first flat quad).
 * A self-pointer on link t needs a vertex store of a primitive u whose vertex word lies on the pointer word and that is stored BEFORE the link: for the four gradient links
 * that is a gradient quad (u = 2..5) whose vertex and intensity words, which lie over the six pointer words (24 bytes), rewrite or damage the other pointers, and with
 * random fills of everything else the run is almost never valid. S2 has valid runs for the other links too (the counts are printed), but none that separates 18.
 * That is NOT a proof that none exists: the review of r4 found one by a table-aware construction (zeroed memory, the entry and the colour table byte set so that the
 * pointers the later stores need stay valid): the gradient quad G4#5's link (the slot word +0xAC), written by the first gradient quad's x0/y0 vertex word. It is
 * `self_ptr_g4_5_directed`, with absolute expectations; flawed 23 (18 for that link alone) and the production mutant that caches only that link's pointer are rejected by it.
 * The single-link production mutants for G4#2, G4#3, G4#4 and the second flat quad (F4#1) still SURVIVE (the review's 111,142-case table-aware probe found no separator for
 * them either): a coverage limit of the search, not an equivalence proof.
 *
 * family S2 (r4, the o4 mutants survived S): ANY primitive u's vertex pair (x and y halfword of the vertex word wi) on the pointer word of ANY primitive t, both corner
 * halfwords set so that the word becomes its own address (low half from x, high half from y: the top byte can be rebuilt even if a later primitive's bytes damaged it).
 * v_setup only reached u = t with a low-half store, and then only the first flat quad gave a valid run (a later t has the later primitives' tags on the next pointer words).
 * The valid runs per link t are counted: c_s2_ok[t]. */
static u32 c_s2_try, c_s2_ok[6];

static u32 ov_self2_sweep(int fl) {
    u32 slot, t, u, wi, hi, dh, rep, bad = 0;

    for (slot = 0; slot < 5; slot++) {
        for (t = 0; t < 6; t++) {
            for (u = 0; u < 6; u++) {
                for (wi = 0; wi < 4; wi++) {
                    for (hi = 0; hi < 2; hi++) {
                        for (dh = 0; dh < 2; dh++) {
                            for (rep = 0; rep < 3; rep++) {
                                static const u32 WF[4] = {8, 0xC, 0x10, 0x14}, WG[4] = {8, 0x10, 0x18, 0x20};
                                u32 sel = sf_rng() & ~0x810u, sp70, r = SF_REC + slot * SF_RECLEN, P, k, ok, w = (u < 2u ? WF : WG)[wi], base, row, ptr, half;
                                SfImg pre, m;

                                sf_reset(&pre);
                                ov_windows(&pre);
                                random_case(&pre, slot, &sp70, sel | (dh ? 0x10u : 0u), 0);
                                P = r + kPtrWord[t] - w - kPrimOff[u];
                                base = u == 0 ? 32u : u == 1 ? 40u : (u - 2u) * 8u;
                                ptr = (hi ? PS1_KSEG1_BASE : PS1_KSEG0_BASE) | (r + kPtrWord[t]);
                                for (half = 0; half < 2; half++) {
                                    u32 want = half == 0 ? (ptr & 0xFFFFu) : (ptr >> 16);

                                    for (row = base; row < base + 8u && kVerts[row].off != w + 2u * half; row++) {
                                    }
                                    FT_CHECK(row < base + 8u);
                                    k = (want - sf_ld16(&pre, r + kVerts[row].axis) - (u32)(s32)kVerts[row].k) & 0xFFFFu;
                                    sf_st16(&pre, r + kVerts[row].q, (u16)k);
                                }
                                sp70 = (hi ? PS1_KSEG1_BASE : PS1_KSEG0_BASE) | P;
                                m = pre;
                                k = sp70;
                                sf_quiet = 1;
                                sf_oob = 0;
                                model(&m, r, &k, 0);
                                ok = sf_oob == 0;
                                if (fl == 0) {
                                    c_s2_try++;
                                    c_s2_ok[t] += ok;
                                }
                                if (ok) {
                                    bad += (u32)run_case(&pre, slot, sp70, fl);
                                }
                                sf_quiet = 0;
                            }
                        }
                    }
                }
            }
        }
    }
    return bad;
}

/* the reviewer's directed case of r3 (finding 1), complete: zero windows; slot 1; the write pointer r + 0x90 (the first flat quad starts at the slot's +0x90, its x0 store
 * at +8 lands on its own pointer word r + 0x98); D_80098934 = 0x80140000 with the entry 0x80140070 = 0x00123456; the slot's +0x88 corner halfword = 0xB814 (the slot's x is
 * 0, so the new pointer is 0x800BB814, the word's own address). The link of that quad stores its tag word AT the pointer word, replacing the pointer by (tag & 0xFF000000)
 * | (entry & 0xFFFFFF); the entry then holds the last gradient quad (r + 0x12C = 0x800BB8A8), so the pointer word becomes 0x800BB8A8, the asm's SECOND pointer load reads
 * that, and the entry is set to 0x800BB8A8 (flawed 18 uses the first load, 0x800BB814). The first DR_MODE (0x800BB8CC) is then linked to the entry: its tag word ends
 * 0x020BB8A8 here and 0x020BB814 in the flawed model. All four KSEG0/KSEG1 forms of the two pointers; the first is spelled out with absolute expectations. With +0x88 =
 * 0xB815 the pointer is odd, the next halfword store is an address error: not a valid run (the filter must say so). */
static void self_ptr_directed(void) {
    u32 form, slot = 1, r = SF_REC + 1u * SF_RECLEN;

    for (form = 0; form < 4; form++) {
        SfImg pre, m;
        u32 sp70, k, hs = (form & 1u) ? PS1_KSEG1_BASE : PS1_KSEG0_BASE, hd = (form & 2u) ? PS1_KSEG1_BASE : PS1_KSEG0_BASE, hb;

        for (hb = 0; hb < 2; hb++) {
            sf_reset(&pre);
            ov_windows(&pre);
            memset(pre.buf, 0, pre.used);
            sf_st32(&pre, 0x00098934u, hd | kDb[0]);
            sf_st32(&pre, kDb[0] + 0x70u, 0x00123456u);
            sf_st16(&pre, r + O_QUAD, hb ? 0xB815u : 0xB814u);
            sp70 = hs | (r + 0x90u);
            m = pre;
            k = sp70;
            sf_quiet = 1;
            sf_oob = 0;
            model(&m, r, &k, 0);
            sf_quiet = 0;
            if (hb) {
                FT_CHECK(sf_oob != 0); /* the misaligned run is not valid */
                continue;
            }
            FT_CHECK(sf_oob == 0);
            FT_CHECK(r == 0x000BB77Cu);
            FT_CHECK(run_case(&pre, slot, sp70, 0) == 0);
            FT_CHECK(*(u32 *)(ps1ram + 0x000BB814u) == (hs | 0x000BB8A8u));
            FT_CHECK(*(u32 *)(ps1ram + 0x000BB8CCu) == 0x020BB8A8u);
            FT_CHECK(*(u32 *)(ps1ram + kDb[0] + 0x70u) == 0x000BB8D8u); /* the second DR_MODE (0xBB8CC + 0xC) is the last link */
            sf_quiet = 1;
            FT_CHECK(run_case(&pre, slot, sp70, 18) != 0);
            sf_quiet = 0;
        }
    }
}

/* The reviewer's directed case of r4 (finding 1): a valid self-pointer on the LAST gradient quad's link (G4#5, the slot word +0xAC), which the families S and S2 never
 * reach (the production mutant that keeps only that link's primitive pointer survived them). Zero windows; slot 0 (r = 0x800BB6B8); the write pointer 0x800BB72C (the
 * scratchpad word +0x70); D_80098934 = 0x80140000; the entry 0x80140070 = 0x000BB700; the slot's +0x88 halfword = 0xB765 and +0x8A = 0x800C (0xA00C in the KSEG1 form);
 * the colour table's byte +4 (0x80097F70) = 0xBB. The first gradient quad (prim[2] at 0x800BB75C) has its x0/y0 vertex word at 0x800BB764, the slot word +0xAC, the pointer of the LAST gradient
 * quad G4#5: the two vertex stores replace it by its own address 0x800BB764 (low half 0xB764 = x0, high half 0x800B = y0). G4#5's link then stores its tag word at that very
 * word, which becomes 0x800BB7A4 (the entry's low 24 bits), the asm's second pointer load reads it and the entry becomes 0x000BB7A4, so the first flat quad's tag word (the
 * word at 0x800BB72C) ends 0x050BB7A4. A function that keeps the link's first pointer (flawed 23: flawed 18 for this link alone) leaves 0x050BB764 there. The scratchpad pointer
 * ends 0x800BB804 in both. All four KSEG0/KSEG1 forms of the write pointer and the buffer pointer; the model must be a valid run (sf_oob == 0) in every form, for the
 * asm's model and for both flawed ones. */
static void self_ptr_g4_5_directed(void) {
    u32 form, slot = 0, r = SF_REC;

    for (form = 0; form < 4; form++) {
        SfImg pre, m;
        u32 hs = (form & 1u) ? PS1_KSEG1_BASE : PS1_KSEG0_BASE, hd = (form & 2u) ? PS1_KSEG1_BASE : PS1_KSEG0_BASE, sp70, k, fl;

        sf_reset(&pre);
        ov_windows(&pre);
        memset(pre.buf, 0, pre.used);
        sf_st32(&pre, 0x00098934u, hd | kDb[0]);
        sf_st32(&pre, kDb[0] + 0x70u, 0x000BB700u);
        sf_st16(&pre, r + O_QUAD, 0xB765u);
        sf_st16(&pre, r + O_QUAD + 2u, (u16)((hs >> 16) | 0x0Cu));
        sf_st8(&pre, MP_TBL + 4u, 0xBBu);
        sp70 = hs | 0x000BB72Cu;
        for (fl = 0; fl < 3; fl++) {
            static const int kFlaw[3] = {0, 18, 23};

            m = pre;
            k = sp70;
            sf_quiet = 1;
            sf_oob = 0;
            model(&m, r, &k, kFlaw[fl]);
            sf_quiet = 0;
            FT_CHECK(sf_oob == 0); /* a valid run for the asm and for both flawed models */
            FT_CHECK(k == (hs | 0x000BB804u));
            FT_CHECK(sf_ld32(&m, 0x000BB72Cu) == (fl == 0 ? 0x050BB7A4u : 0x050BB764u));
            FT_CHECK(sf_ld32(&m, r + 0xACu) == (hs | 0x000BB7A4u));
        }
        FT_CHECK(run_case(&pre, slot, sp70, 0) == 0);
        FT_CHECK(*(u32 *)(ps1ram + 0x000BB72Cu) == 0x050BB7A4u);
        FT_CHECK(*(u32 *)(ps1ram + 0x000BB764u) == (hs | 0x000BB7A4u));
        sf_quiet = 1;
        FT_CHECK(run_case(&pre, slot, sp70, 18) != 0);
        FT_CHECK(run_case(&pre, slot, sp70, 23) != 0);
        sf_quiet = 0;
    }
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
            sf_st32(&want, A[k] + 4, k == 6 ? 0xE100001Fu : 0xE100005Fu);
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

/* The buffer pointer variable D_80098934 under the LAST gradient vertex (m7-card-t8g r4, found by the pin audit): the gradient quad prim[5] is 0x24 bytes at P + 0x9C and its
 * last word (x3, y3: +0x20/+0x22) is the variable when P + 0x9C + 0x20 = 0x80098934, P = 0x80098878. The asm loads D_80098934 BEFORE the store of y3 (the load sits between
 * y3's two halfword loads and its slot-pointer load), so it keeps the old pointer for the first five links; the C loaded it after that store (a production defect, fixed in this
 * round). Zero windows; slot 1; the slot's corner +0xB4 = 0xFFFF makes x3 = 0 (the variable's low half) and quad[7] = 0x8014 / 0xA014 makes y3 = 0x8015 / 0xA015 (its high
 * half). The variable is 0x80140000 (0xA0140000) before and 0x80150000 (0xA0150000) after; layer 0; the entries 0x140070 / 0x150070. Absolute expectations: the five links
 * before the first DR_MODE go to the OLD entry (0x140070 ends with the first flat quad, 0x00098878), the first DR_MODE (0x98938) is linked to the NEW entry (its tag 0x02000000,
 * the entry's old link zero), the second flat quad and the second DR_MODE (0x98944) to the new entry (0x150070 ends 0x00098944). Flawed 22 (the load after the store) is
 * rejected; the C must agree with the asm's model. Both pointer forms (KSEG0 / KSEG1) of the variable and of the write pointer. */
static void buffer_load_directed(void) {
    u32 form, slot = 1, r = SF_REC + SF_RECLEN, i;

    for (form = 0; form < 4; form++) {
        SfImg pre, m;
        u32 hd = (form & 1u) ? PS1_KSEG1_BASE : PS1_KSEG0_BASE, hs = (form & 2u) ? PS1_KSEG1_BASE : PS1_KSEG0_BASE, sp70, k;

        sf_reset(&pre);
        sf_add(&pre, SF_REC - 0x20u, 5u * SF_RECLEN + 0x40u);
        sf_add(&pre, MP_ENDTBL, 0x100u);
        sf_add(&pre, MP_TBL, MP_TBLLEN);
        sf_add(&pre, AL_DB_LO, AL_DB_LEN);
        for (i = 0; i < 3; i++) {
            sf_add(&pre, kDb[i] - DBLO, DBW);
        }
        memset(pre.buf, 0, pre.used);
        sf_st32(&pre, 0x00098934u, hd | kDb[0]);
        sf_st16(&pre, r + 0x96, (u16)((hd >> 16) | 0x14u)); /* quad[7] */
        sf_st16(&pre, r + O_B4, 0xFFFFu);                   /* quad[6] = 0xFFFF: x3 = 0 */
        sp70 = hs | 0x00098878u;
        m = pre;
        k = sp70;
        sf_quiet = 1;
        sf_oob = 0;
        model(&m, r, &k, 0);
        sf_quiet = 0;
        FT_CHECK(sf_oob == 0);
        FT_CHECK(run_case(&pre, slot, sp70, 0) == 0);
        FT_CHECK(*(u32 *)(ps1ram + 0x00098934u) == (hd | kDb[2])); /* y3 replaced the high half */
        FT_CHECK(*(u32 *)(ps1ram + kDb[0] + 0x70u) == 0x00098878u);
        FT_CHECK(*(u32 *)(ps1ram + kDb[2] + 0x70u) == 0x00098944u);
        FT_CHECK(*(u32 *)(ps1ram + 0x00098938u) == 0x02000000u);
        sf_quiet = 1;
        FT_CHECK(run_case(&pre, slot, sp70, 22) != 0);
        sf_quiet = 0;
    }
}

/* flawed 21 (and the production mutant o3): the reload before the second SetDrawMode instead of after it. The only stores between the two loads are SetDrawMode's three
 * (the length byte +3, the code word +4, the zero word +8) at an ALIGNED packet (a misaligned one is no valid run), so the variable D_80098934 changes only if the packet lies
 * on it, and then it holds 0x02xxxxxx, 0xE100005F or 0, none of which is a KSEG0/KSEG1 pointer: the asm's reload then feeds a bad pointer to the entry address. No valid run
 * separates the two; this audit runs flawed 21 beside the asm's model over every family of this test (alias B, D, E; overlay R, V, D2, S) and the test fails if one does. */
static void pin_audit_21(void) {
    u32 fam, d;

    audit_fl = 21;
    audit_valid = audit_sep = 0;
    alias_sweep(3000, 0, 0);
    alias_sweep(3000, 0, 1);
    alias_e_sweep(0, &d);
    for (fam = 0; fam < 3; fam++) {
        ov_sweep(3000, 0, fam);
    }
    ov_self_sweep(0);
    audit_fl = 0;
    fprintf(stderr, "Moji_draw_window_background: pin audit of flawed 21: %u valid runs, %u separations\n", audit_valid, audit_sep);
    FT_CHECK(audit_valid > 5000);
    FT_CHECK(audit_sep == 0);
}

void functest_Moji_draw_window_background(void) {
    u32 fl, bad;

    memset(lit_detect, 0, sizeof(lit_detect));
    ncalls = c_sp_ctl = c_neg = c_small = c_k1 = c_dbk1 = c_wide = c_edge = c_alias_b = c_alias_d = c_alias_d2 = c_alias_e = 0;
    literal_rows();
    sf_snapshot();
    for (fl = 1; fl <= FLAW_N + 12; fl++) {
        if (lit_detect[fl] == 0) {
            fprintf(stderr, "Moji_draw_window_background: flawed model %u is not rejected by any literal row\n", fl);
            FT_CHECK(0);
        }
    }
    FT_CHECK(sweep(5000, 0) == 0);
    FT_CHECK(ncalls >= 5000);
    FT_CHECK(c_sp_ctl > 70 + 12 && c_neg > 300 && c_small > 1000 && c_k1 > 1500 && c_dbk1 > 1500 && c_wide > 800 && c_edge > 300);
    FT_CHECK(alias_sweep(1500, 0, 0) == 0);
    FT_CHECK(alias_sweep(1500, 0, 1) == 0);
    FT_CHECK(c_alias_b >= 1500 && c_alias_d > 500 && c_alias_d2 > 500);
    alias_e_literal();
    alias_e2();
    FT_CHECK(alias_e_sweep(0, &c_alias_e) == 0);
    FT_CHECK(c_alias_e == 87u * 4u);
    self_ptr_directed();
    self_ptr_g4_5_directed();
    buffer_load_directed();
    memset(c_ov_try, 0, sizeof(c_ov_try));
    memset(c_ov_ok, 0, sizeof(c_ov_ok));
    c_self_try = c_self_ok = c_s_try = c_s_ok = 0;
    for (fl = 0; fl < 3; fl++) {
        FT_CHECK(ov_sweep(3000, 0, fl) == 0);
    }
    FT_CHECK(ov_self_sweep(0) == 0);
    memset(c_s2_ok, 0, sizeof c_s2_ok);
    c_s2_try = 0;
    FT_CHECK(ov_self2_sweep(0) == 0);
    fprintf(stderr, "Moji_draw_window_background: self-pointer family S2 valid runs per link t: %u %u %u %u %u %u of %u\n", c_s2_ok[0], c_s2_ok[1], c_s2_ok[2], c_s2_ok[3], c_s2_ok[4], c_s2_ok[5],
            c_s2_try);
    FT_CHECK(c_s2_ok[0] > 20);
    fprintf(stderr, "Moji_draw_window_background: overlay sweeps R %u/%u V %u/%u (self-pointer %u/%u) D2 %u/%u, S %u/%u valid/tried\n", c_ov_ok[0], c_ov_try[0], c_ov_ok[1], c_ov_try[1],
            c_self_ok, c_self_try, c_ov_ok[2], c_ov_try[2], c_s_ok, c_s_try);
    FT_CHECK(c_ov_ok[0] > 100 && c_ov_ok[1] > 100 && c_ov_ok[2] > 100 && c_self_ok > 20 && c_s_ok > 20);
    for (fl = FLAW_ALIAS_LO; fl <= FLAW_ALIAS_HI; fl++) {
        int mode = fl == 14 ? 1 : 0; /* 13, 15 and 16 change which pointer the links use (B), 14 which layer (D) */

        sf_quiet = 1;
        if (fl == 16) {
            u32 dummy;

            bad = alias_e_sweep(16, &dummy); /* the sweep B reaches the second reload only by chance; E is the directed one */
        } else {
            bad = alias_sweep(400, (int)fl, mode);
        }
        sf_quiet = 0;
        if (bad == 0) {
            fprintf(stderr, "Moji_draw_window_background: flawed order %u not detected by the alias sweep %c\n", fl, mode ? 'D' : 'B');
        }
        FT_CHECK(bad > 0);
    }
    for (fl = FLAW_LIFE_LO; fl <= FLAW_LIFE_HI; fl++) {
        u32 fam;

        bad = 0;
        sf_quiet = 1;
        for (fam = 0; fam < 3; fam++) {
            u32 bf = ov_sweep(1000, (int)fl, fam);

            bad += bf;
            /* 17 and 18 are told by the vertex family V, 19 by the layer family D2 (not by the random one) */
            if (((fl == 17 || fl == 18) && fam == 1 && bf == 0) || (fl == 19 && fam == 2 && bf == 0)) {
                fprintf(stderr, "Moji_draw_window_background: flawed lifetime %u not detected by its directed overlay family %u\n", fl, fam);
                FT_CHECK(0);
            }
        }
        if (fl == 18) {
            u32 bs = ov_self_sweep(18) + ov_self2_sweep(18);

            if (bs == 0) {
                fprintf(stderr, "Moji_draw_window_background: flawed lifetime 18 not detected by the self-pointer family S\n");
                FT_CHECK(0);
            }
            bad += bs;
        }
        if (fl == 20) {
            bad += alias_sweep(400, 20, 1);
        }
        sf_quiet = 0;
        if (bad == 0) {
            fprintf(stderr, "Moji_draw_window_background: flawed lifetime %u not detected by the overlay sweeps\n", fl);
        }
        FT_CHECK(bad > 0);
    }
    pin_audit_21();
    for (fl = 1; fl <= FLAW_N + 12; fl++) {
        int f = fl <= FLAW_N ? (int)fl : (int)(100 + fl - FLAW_N);

        sf_quiet = 1;
        bad = sweep(300, f);
        sf_quiet = 0;
        if (bad == 0) {
            fprintf(stderr, "Moji_draw_window_background: flaw %d not detected by the sweep\n", f);
        }
        FT_CHECK(bad > 0);
    }
    /* flawed 24: the second DR_MODE's texture page with mode 0 (the FUNCTIONAL C before m7-lane6big1) */
    sf_quiet = 1;
    bad = sweep(300, 24);
    sf_quiet = 0;
    if (bad == 0) {
        fprintf(stderr, "Moji_draw_window_background: flaw 24 not detected by the sweep\n");
    }
    FT_CHECK(bad > 0);
}
