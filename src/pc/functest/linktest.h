/* DATA-OK: test fixtures, not game data. The hex literals are hand-derived layout offsets, scratchpad offsets, GTE register values and masks of the asm.
 * Shared by the link-path tests of the six renderers of src/main/game_8001F23C.c that link a primitive with the asm's whole-word stores (pattern T of the
 * ptrorder audit): Model_draw_entry_mode2, Model_draw_jointed_block, Model_draw_billboard, Mesh_draw_textured, Shadow_draw_queued_quad, Effect_draw_queued_sprites. The asm of all six builds the new tag as
 * `length << 24 | the slot's old word` and then stores the slot as the primitive's address alone (the slot's top byte cleared); this header holds the scene
 * (an ordering table whose slots carry a non-zero top byte, a primitive buffer), the expected image of the link words built from the asm's two stores, the
 * image the old `setlen` / `addPrim` form would leave, and the comparison. The expectation never calls the C. */
#ifndef LINKTEST_H
#define LINKTEST_H

#include "functest.h"

#include "common.h"
#include "gte.h"
#include "gte_state.h"
#include "memmap.h"
#include "ps1ptr.h"
#include "runtime.h"

#include <stdint.h>
#include <stdio.h>
#include <string.h>

#define LT_WIN 0x00150000u /* ps1ram offset of the window: the ordering table, then the primitive buffer */
#ifndef LT_OTW
#define LT_OTW 0x200u      /* ordering-table words (slots 0..0x1FF) */
#endif
#define LT_OT_LEN (LT_OTW * 4u)
#define LT_PRIM (LT_WIN + LT_OT_LEN) /* the primitive buffer (the scratchpad word 0x70 starts here) */
#define LT_PRIM_LEN 0x800u
#define LT_WIN_LEN (LT_OT_LEN + LT_PRIM_LEN)
#define LT_FILL 0xA5u /* the primitive buffer's fill: a byte the function must not touch beyond what it draws */

#define LT_SPAD_LEN 0x400u

/* One link the asm makes, in program order: the word `word` (a ps1ram offset: an ordering-table slot, or a primitive's tag for a chained face) gets the
 * primitive at `prim` (a ps1ram offset, also the link value on both platforms for a buffer in ps1ram) in its low 24 bits and `newtop` in its top byte
 * (0 for a slot, the length for the head primitive of a chain); the tag of the primitive at `tag` (0: `prim` itself; for two primitives linked together the slot gets
 * the first, `prim`, and the tag word goes to the second, `tag`) becomes `len << 24 | the word's old content` first. */
typedef struct {
    u32 word, prim, len, newtop, tag;
} LtLink;
#define LT_LINK(w, p, len) ((LtLink){(w), (p), (len), 0, 0})
#define LT_LINK_PAIR(w, p, len, tag) ((LtLink){(w), (p), (len), 0, (tag)})

static inline u32 lt_rd(const u8 *w, u32 off) {
    u32 v;

    memcpy(&v, w + off, 4);
    return v;
}
static inline void lt_wr(u8 *w, u32 off, u32 v) {
    memcpy(w + off, &v, 4);
}
static inline u32 lt_slotoff(u32 slot) {
    return LT_WIN + slot * 4u;
}

/* The window as the game builds it: every slot links to a distinct next-tag value; `dirty` gives every slot a non-zero top byte (the state the game's
 * ClearOTag never leaves, which is the state in which the whole-word and the bit-field forms differ), else all zero. The primitive buffer is filled with
 * LT_FILL; the scratchpad is zeroed apart from the two pointers every renderer reads (0x3C: the table, 0x70: the primitive write pointer); the GTE is reset. */
static inline void lt_scene(int dirty) {
    u32 i;

    memset(g_scratch, 0, LT_SPAD_LEN);
    for (i = 0; i < LT_OTW; i++)
        lt_wr(ps1ram, LT_WIN + i * 4u, (dirty ? ((0x41u + (i % 0x3Eu)) << 24) : 0u) | (0x00200000u + i * 4u));
    memset(ps1ram + LT_PRIM, LT_FILL, LT_PRIM_LEN);
    lt_wr(g_scratch, 0x3C, PS1_KSEG0_BASE + LT_WIN);
    lt_wr(g_scratch, 0x70, PS1_KSEG0_BASE + LT_PRIM);
    pc_gte_reset();
}

/* The GTE as the game leaves it for these renderers (identity rotation, translation (0, 0, trz), screen offset ofx / ofy in whole pixels, projection
 * distance h, ZSF3 = ZSF4 = 0x400 so that the average depth OTZ is the sum of the depths / 4). With the rotation the identity a depth is `trz + vz`. */
static inline void lt_gte(u32 trz, u32 h, u32 ofx, u32 ofy) {
    pc_gte_ctc2(0, 0x1000);
    pc_gte_ctc2(1, 0);
    pc_gte_ctc2(2, 0x1000);
    pc_gte_ctc2(3, 0);
    pc_gte_ctc2(4, 0x1000);
    pc_gte_ctc2(5, 0);
    pc_gte_ctc2(6, 0);
    pc_gte_ctc2(7, trz);
    pc_gte_ctc2(24, ofx << 16);
    pc_gte_ctc2(25, ofy << 16);
    pc_gte_ctc2(26, h);
    pc_gte_ctc2(27, 0);
    pc_gte_ctc2(28, 0);
    pc_gte_ctc2(29, 0x400);
    pc_gte_ctc2(30, 0x400);
}

/* the expected window after the links: the asm's two stores per link, in order (the tag first, from the word's old content, then the word) */
static inline void lt_apply_asm(u8 *w, const LtLink *l, int n) {
    int k;

    for (k = 0; k < n; k++) {
        u32 old = lt_rd(w, l[k].word - LT_WIN);
        u32 tg = l[k].tag ? l[k].tag : l[k].prim;

        lt_wr(w, tg - LT_WIN, (l[k].len << 24) | old);
        lt_wr(w, l[k].word - LT_WIN, (l[k].prim & 0xFFFFFFu) | (l[k].newtop << 24));
    }
}

/* the window the old form leaves: setlen(p, len) then addPrim(slot, p): the tag takes the slot's 24-bit link and exactly `len`, the slot takes the link and
 * keeps its own top byte (for a chained head: the length kept as it was, not set) */
static inline void lt_apply_old(u8 *w, const LtLink *l, int n) {
    int k;

    for (k = 0; k < n; k++) {
        u32 old = lt_rd(w, l[k].word - LT_WIN);
        u32 tg = l[k].tag ? l[k].tag : l[k].prim;

        lt_wr(w, tg - LT_WIN, (l[k].len << 24) | (old & 0xFFFFFFu));
        lt_wr(w, l[k].word - LT_WIN, (l[k].prim & 0xFFFFFFu) | (old & 0xFF000000u));
    }
}

static int lt_quiet; /* set around the controls, which must differ without a message */

/* the ordering table whole, and the tag word of every primitive the links name (the other words of a primitive are the function's own business and not
 * compared here), against `want`; the first difference printed. Returns 0 when equal. */
static inline int lt_cmp(const char *what, const u8 *want, const u8 *got, const LtLink *l, int n) {
    u32 k;
    int i;

    for (k = 0; k < LT_OT_LEN; k += 4)
        if (lt_rd(want, k) != lt_rd(got, k)) {
            if (!lt_quiet)
                fprintf(stderr, "%s: ordering-table slot 0x%X is 0x%08X, want 0x%08X\n", what, k / 4, lt_rd(got, k), lt_rd(want, k));
            return 1;
        }
    for (i = 0; i < n; i++) {
        u32 off = (l[i].tag ? l[i].tag : l[i].prim) - LT_WIN;

        if (lt_rd(want, off) != lt_rd(got, off)) {
            if (!lt_quiet)
                fprintf(stderr, "%s: primitive 0x%X tag is 0x%08X, want 0x%08X\n", what, off + LT_WIN, lt_rd(got, off), lt_rd(want, off));
            return 1;
        }
    }
    return 0;
}

/* Checks one scene after the call. `before` is the window copied before it. `used` bytes of primitives were drawn (the write pointer must have
 * advanced by that and, with `tail`, the bytes behind the last one still hold LT_FILL; a function that writes the next primitive's corners before it culls
 * passes tail 0). The window against the literal image (the links applied); on a `dirty` scene with at least one link the old form's image must differ from
 * it (the test can tell the two forms apart); and a stray byte put into a copy of the result must be rejected (the collateral-store control: the comparison
 * can fail). */
static inline void lt_check(const char *what, const u8 *before, int dirty, const LtLink *l, int n, u32 used, int tail) {
    u8 want[LT_WIN_LEN], old[LT_WIN_LEN], got[LT_WIN_LEN];
    u32 end = LT_PRIM + used;
    u32 k;
    int tail_ok = 1;

    memcpy(got, ps1ram + LT_WIN, LT_WIN_LEN);
    memcpy(want, before, LT_WIN_LEN);
    lt_apply_asm(want, l, n);
    memcpy(old, before, LT_WIN_LEN);
    lt_apply_old(old, l, n);
    FT_CHECK(lt_cmp(what, want, got, l, n) == 0);
    FT_CHECK(lt_rd(g_scratch, 0x70) == PS1_KSEG0_BASE + end);
    if (tail)
        for (k = end - LT_WIN; k < LT_WIN_LEN; k++)
            if (got[k] != LT_FILL)
                tail_ok = 0;
    FT_CHECK(tail_ok);
    lt_quiet = 1;
    if (dirty && n > 0)
        FT_CHECK(lt_cmp(what, want, old, l, n) != 0); /* the old form leaves another image: this scene tells the two apart */
    got[LT_OT_LEN / 2 + 1] ^= 0x5A;                    /* the collateral-store control */
    FT_CHECK(lt_cmp(what, want, got, l, n) != 0);
    lt_quiet = 0;
}

#endif
