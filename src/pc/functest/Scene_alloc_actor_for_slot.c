/* Equivalence test of the FUNCTIONAL `Scene_alloc_actor_for_slot` (src/main/game_8001DDE4.c): allocates an actor of class c from its pool and fills it from the spawn extra block d.
 * Classes 0x20 (its allocator Pool_take_class20_actor is the real C function: pool D_8009F108, in-use word Pool_class20_in_use = 0, so slot 0 at 0x9F108 comes back) and 0xE0
 * (run_e0), the full pools and the classes without one (run_none; m7-swfix25, for the per-class form).
 * The expectation comes from the original asm (Scene_alloc_actor_for_slot.s of the matching build's split), by construction, act the slot, d the block:
 *
 *   - the allocator clears +0x10, +0x78, +4, +0xC, +8, +0x74 (words), +2 (halfword) and sets byte +6 to 3; then act[0] = 1, act[2] = b, act[6] |= 0x20 (so 0x23);
 *   - the word at d+0 goes to act+0x14; **the halfword d+4 is loaded next, before the stores of zero to act+0x54 and act+0x58** (the pre-fix C read it after them: with d =
 *     act+0x50 or act+0x54, d+4 is one of those two halfwords), then act+0x18 = it; the halfword d+6 is read after those stores and goes to act+0x56;
 *   - the position words: +0x1C = (s16 d+0) << 16, +0x20 = (s16 d+2) << 16, +0x24 = (s16 d+4) << 16, each read after the earlier stores (d+0 .. d+4 inside act+0x14..0x18 when d
 *     is act+0x14 minus something: not exercised, only the two aliases above and a block outside the slot);
 *   - Scene_slot_actors[a] = the actor's address (KSEG0 form).
 * The block outside the slot is the ordinary case; the two aliases put d at act+0x50 and act+0x54. Every other byte of the slot keeps its sentinel. Data is synthetic, in `ps1ram`. */
#include "functest.h"

#include "common.h"
#include "memmap.h"
#include "ps1ptr.h"
#include "runtime.h"

#include <stdio.h>
#include <string.h>

u8 *Scene_alloc_actor_for_slot(s32 a, s32 b, s32 c, u8 *d);

#define POOL 0x0009F108u /* slot 0 of the class 0x20 pool */
#define SLOT 0x3C0u
#define INUSE 0x000987E8u
#define TAB 0x000C4C6Cu /* Scene_slot_actors */
#define BLK 0x000C8000u /* the spawn block outside the slot */

static void put32(u8 *p, u32 v) {
    memcpy(p, &v, 4);
}
static u32 get32(const u8 *p) {
    u32 v;
    memcpy(&v, p, 4);
    return v;
}
static void put16(u8 *p, u32 v) {
    u16 h = (u16)v;
    memcpy(p, &h, 2);
}

static void run_case(u32 dsrc, const char *what) {
    u8 want[SLOT], blk[8];
    u8 *act = ps1ram + POOL;
    u8 *d;
    u32 k, slot_a = 3, n_ok;
    u16 w0, w2, w4, w6;
    u8 *r;
    int ok;

    for (k = 0; k < SLOT; k++)
        act[k] = (u8)(((k * 3u + 0x21u) | 1u));
    put32(ps1ram + INUSE, 0);
    put32(ps1ram + TAB + 4 * slot_a, 0xDEADBEEFu);
    /* the block: halfwords 0x1234, 0x8765, 0x4321, 0xFEDC; at its place (outside the slot or inside it) */
    put16(blk + 0, 0x1234);
    put16(blk + 2, 0x8765);
    put16(blk + 4, 0x4321);
    put16(blk + 6, 0xFEDC);
    d = ps1ram + dsrc;
    memcpy(d, blk, 8);
    /* the values the asm reads: d+0 word, d+4 BEFORE the zero stores, d+6 after them (the alias puts d+4 on act+0x54 or 0x58, d+6 on 0x56 or 0x5A, not on a zero) */
    w0 = 0x1234;
    w2 = 0x8765;
    w4 = 0x4321;
    w6 = 0xFEDC;
    memcpy(want, act, SLOT);
    r = want;
    put32(r + 0x10, 0);
    put32(r + 0x78, 0);
    put32(r + 4, 0);
    put32(r + 0xC, 0);
    put32(r + 8, 0);
    put32(r + 0x74, 0);
    put16(r + 2, 0);
    r[6] = 3;
    r[0] = 1;
    r[2] = 9;
    r[6] |= 0x20;
    put32(r + 0x14, (u32)w0 | ((u32)w2 << 16));
    put16(r + 0x54, 0);
    put16(r + 0x58, 0);
    put16(r + 0x18, w4);
    put16(r + 0x56, w6);
    put32(r + 0x1C, (u32)(s16)w0 << 16);
    put32(r + 0x20, (u32)(s16)w2 << 16);
    put32(r + 0x24, (u32)(s16)w4 << 16);
    if (dsrc >= POOL && dsrc < POOL + SLOT) {
        /* inside the slot the later reads see what the stores before them left: d+6 is read after the zeros and the +0x18 store, d+0..d+4 after the word store at +0x14;
         * the asm's reads are modelled on a shadow image instead (below) */
        n_ok = 0;
    } else {
        n_ok = 1;
    }
    if (!n_ok) {
        /* shadow of the asm on a copy of the slot, in its own order */
        u8 sh[SLOT];
        u32 off = dsrc - POOL, v;
        u16 h;
        memcpy(sh, act, SLOT);
        put32(sh + 0x10, 0); put32(sh + 0x78, 0); put32(sh + 4, 0); put32(sh + 0xC, 0); put32(sh + 8, 0); put32(sh + 0x74, 0); put16(sh + 2, 0);
        sh[6] = 3; sh[0] = 1; sh[2] = 9; sh[6] |= 0x20;
        v = get32(sh + off);
        put32(sh + 0x14, v);
        memcpy(&h, sh + off + 4, 2); /* d+4: before the zero stores */
        put16(sh + 0x54, 0);
        put16(sh + 0x58, 0);
        put16(sh + 0x18, h);
        memcpy(&h, sh + off + 6, 2);
        put16(sh + 0x56, h);
        memcpy(&h, sh + off, 2);
        put32(sh + 0x1C, (u32)(s16)h << 16);
        memcpy(&h, sh + off + 2, 2);
        put32(sh + 0x20, (u32)(s16)h << 16);
        memcpy(&h, sh + off + 4, 2);
        put32(sh + 0x24, (u32)(s16)h << 16);
        memcpy(want, sh, SLOT);
    }

    r = Scene_alloc_actor_for_slot((s32)slot_a, 9, 0x20, d);
    ok = r == act && memcmp(act, want, SLOT) == 0 && get32(ps1ram + TAB + 4 * slot_a) == PS1_KSEG0_BASE + POOL
         && get32(ps1ram + INUSE) == (1u << 31);
    if (!ok) {
        fprintf(stderr, "Scene_alloc_actor_for_slot(%s): ret %p want %p, table 0x%X\n", what, (void *)r, (void *)act, (unsigned)get32(ps1ram + TAB + 4 * slot_a));
        for (k = 0; k < SLOT; k++)
            if (act[k] != want[k]) {
                fprintf(stderr, "  slot byte 0x%X: got 0x%02X want 0x%02X\n", (unsigned)k, act[k], want[k]);
                break;
            }
    }
    FT_CHECK(ok);
}

#define POOL_E0 0x000BF118u  /* slot 0 of the class 0xE0 pool (Pool_take_classE0_object: 32 records of 0x50 bytes) */
#define SLOT_E0 0x50u
#define INUSE_E0 0x000989CCu /* Pool_classE0_in_use */

/* Class 0xE0 (its allocator Pool_take_classE0_object is the real C function, in-use word 0, so slot 0 comes back): the allocator clears +0x10, +4, +0xC, +8 (words), +2
 * (halfword) and sets byte +6 to 3; then act[0] = 1, act[2] = b, act[6] |= 0x20; the words d+0 and d+4 go to +0x38 and +0x3C, nothing else of the slot changes;
 * Scene_slot_actors[a] = the actor's address. */
static void run_e0(void) {
    u8 want[SLOT_E0];
    u8 *act = ps1ram + POOL_E0, *d = ps1ram + BLK, *r;
    u32 k, slot_a = 5;
    int ok;

    for (k = 0; k < SLOT_E0; k++)
        act[k] = (u8)((k * 5u + 0x13u) | 1u);
    put32(ps1ram + INUSE_E0, 0);
    put32(ps1ram + TAB + 4 * slot_a, 0xDEADBEEFu);
    put32(d, 0x11223344u);
    put32(d + 4, 0x55667788u); /* PS1-layout: the block's second word */
    memcpy(want, act, SLOT_E0);
    put32(want + 0x10, 0);
    put32(want + 4, 0);
    put32(want + 0xC, 0);
    put32(want + 8, 0);
    put16(want + 2, 0);
    want[6] = 3;
    want[0] = 1;
    want[2] = 7;
    want[6] |= 0x20;
    put32(want + 0x38, 0x11223344u);
    put32(want + 0x3C, 0x55667788u);
    r = Scene_alloc_actor_for_slot((s32)slot_a, 7, 0xE0, d);
    ok = r == act && memcmp(act, want, SLOT_E0) == 0 && get32(ps1ram + TAB + 4 * slot_a) == PS1_KSEG0_BASE + POOL_E0
         && get32(ps1ram + INUSE_E0) == (1u << 31);
    if (!ok)
        fprintf(stderr, "Scene_alloc_actor_for_slot(class 0xE0): ret %p want %p, table 0x%X\n", (void *)r, (void *)act, (unsigned)get32(ps1ram + TAB + 4 * slot_a));
    FT_CHECK(ok);
    memset(act, 0, SLOT_E0);
    put32(ps1ram + INUSE_E0, 0);
    put32(ps1ram + TAB + 4 * slot_a, 0);
}

/* No actor: a full pool (class 0x20: the 16 in-use bits set; class 0xE0: all 32) or a class that has none (0, 0x30, 0x80, 0xE1) returns 0 and leaves the
 * table entry, the pools' first slots, the in-use words and the block alone. */
static void run_none(s32 c, u32 inuse20, u32 inuse_e0, const char *what) {
    static u8 pool20[SLOT], poole0[SLOT_E0];
    u8 blk[8];
    u32 k, slot_a = 2;
    u8 *r;
    int ok;

    for (k = 0; k < SLOT; k++)
        ps1ram[POOL + k] = (u8)(k * 7u + 1u);
    for (k = 0; k < SLOT_E0; k++)
        ps1ram[POOL_E0 + k] = (u8)(k * 11u + 3u);
    memcpy(pool20, ps1ram + POOL, SLOT);
    memcpy(poole0, ps1ram + POOL_E0, SLOT_E0);
    put32(ps1ram + INUSE, inuse20);
    put32(ps1ram + INUSE_E0, inuse_e0);
    put32(ps1ram + TAB + 4 * slot_a, 0xDEADBEEFu);
    for (k = 0; k < 8; k++)
        blk[k] = (u8)(0xA0u + k);
    memcpy(ps1ram + BLK, blk, 8);
    r = Scene_alloc_actor_for_slot((s32)slot_a, 9, c, ps1ram + BLK);
    ok = r == 0 && get32(ps1ram + TAB + 4 * slot_a) == 0xDEADBEEFu && memcmp(ps1ram + POOL, pool20, SLOT) == 0
         && memcmp(ps1ram + POOL_E0, poole0, SLOT_E0) == 0 && get32(ps1ram + INUSE) == inuse20 && get32(ps1ram + INUSE_E0) == inuse_e0
         && memcmp(ps1ram + BLK, blk, 8) == 0;
    if (!ok)
        fprintf(stderr, "Scene_alloc_actor_for_slot(%s): ret %p, table 0x%X\n", what, (void *)r, (unsigned)get32(ps1ram + TAB + 4 * slot_a));
    FT_CHECK(ok);
    memset(ps1ram + POOL, 0, SLOT);
    memset(ps1ram + POOL_E0, 0, SLOT_E0);
    put32(ps1ram + INUSE, 0);
    put32(ps1ram + INUSE_E0, 0);
    put32(ps1ram + TAB + 4 * slot_a, 0);
}

void functest_Scene_alloc_actor_for_slot(void) {
    run_case(BLK, "block outside the slot");
    run_case(POOL + 0x50, "block at act+0x50: d+4 is act+0x54");
    run_case(POOL + 0x54, "block at act+0x54: d+4 is act+0x58");
    run_e0();
    run_none(0x20, 0xFFFF0000u, 0, "class 0x20, pool full");
    run_none(0xE0, 0, 0xFFFFFFFFu, "class 0xE0, pool full");
    run_none(0, 0, 0, "class 0");
    run_none(0x30, 0, 0, "class 0x30");
    run_none(0x80, 0, 0, "class 0x80");
    run_none(0xE1, 0, 0, "class 0xE1");
    memset(ps1ram + POOL, 0, SLOT);
    memset(ps1ram + BLK, 0, 8);
    put32(ps1ram + INUSE, 0);
    put32(ps1ram + TAB + 12, 0);
}
