/* DATA-OK: test fixtures, not game data. The hex literals are RAM offsets of the fixture, record offsets and field values derived by hand from the asm. */
/* Retained assembly-derived equivalence test of FUNCTIONAL `Stg_linked_slot_create` of the st06 overlay (src/ovl/st06/flyers_and_routes.c; the C symbol of the PC build is st06__Stg_linked_slot_create): it takes a record from the pool
 * allocator Pool_take_class20_actor (pool D_8009F108, 16 slots of 0x3C0 bytes, in-use word Pool_class20_in_use) and links it to the record `arg0` of a stage object. The expectation comes from the original asm, read
 * instruction by instruction (func_80119B78.s of the matching build's split, 276 bytes). With o = the allocator's result (a full pool gives 0, and the asm then does nothing else), idx = (s16)arg1:
 *   - St06_city_hall_linked_slot_actors[idx] = o (the PS1 address); St06_linked_slot_mask (a u16) |= 1 << idx; the word at o + 0x328 = arg0;
 *   - o[0] = 1, o[2] = 0x20, o[4] = 0, o[3] = (u8)arg2, o[0xC] = 2, o[0xD] = (u8)(arg1 - 3) (taken from the unnarrowed argument), o[0xE] = 0, o[0xF] = 1;
 *   - the word at arg0 + 0x328 = o; o + 0x14/0x16/0x18 (halfwords) and o + 0x1C/0x20/0x24 (words) are copies of arg0's; the halfword at o + 0x56 is copied from arg0 + 0x56; o + 0x58 and o + 0x54 (halfwords) = 0.
 * The allocator is the real one (the test sets up the in-use word); its own writes (the slot's head cleared, o[6] = 3, the in-use bit) are part of the model.
 *
 * Expectations. (1) By construction (neither the C nor the model): with a free slot, the table entry for idx is the first free slot's PS1 address, its in-use bit is set, o and arg0 point at each other
 * through +0x328, and o[0] == 1, o[3] == (u8)arg2, o[0xC] == 2; with a full pool the whole image is unchanged. (2) `sp_model()`: the asm on a shadow of the image; after the call the whole of ps1ram must
 * equal the model's. Model-only controls (each must differ from the asm model on at least three cases): the mask bit not set, the mask bit of idx + 1, the link o -> arg0 missing, o[0xD] = arg1 - 2, o[3] masked
 * to 7 bits, o[0xE] and o[0xF] swapped, +0x54 not cleared, +0x58 not cleared, +0x56 not copied, o + 0x20 taken from arg0 + 0x24, the link arg0 -> o missing, the table entry of idx + 1, o[2] = 0x21, o[0xC] = 3,
 * the in-use bit not set. */
#include "functest.h"

#include "common.h"
#include "memmap.h"
#include "ovl/stgrec.h"
#include "ps1ptr.h"
#include "runtime.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void st06__Stg_linked_slot_create(StgRec *owner, s32 slot_index, s32 slot_kind);

#define POOL_OFF 0x0009F108u  /* D_8009F108: the allocator's pool */
#define SLOT 0x3C0u
#define INUSE_OFF 0x000987E8u /* Pool_class20_in_use: the allocator's in-use word */
#define MASK_OFF 0x0012BAA0u  /* St06_linked_slot_mask: the u16 mask */
#define TAB_OFF 0x0012BAACu   /* St06_city_hall_linked_slot_actors: the table of 7 words */
#define NFLAW 15

static u8 keep_ram[PS1_RAM_SIZE], exp_ram[PS1_RAM_SIZE];

static u32 rd32(const u8 *p) { u32 v; memcpy(&v, p, 4); return v; }
static u16 rd16(const u8 *p) { u16 v; memcpy(&v, p, 2); return v; }
static void wr32(u8 *p, u32 v) { memcpy(p, &v, 4); }
static void wr16(u8 *p, u16 v) { memcpy(p, &v, 2); }

/* the asm on the image; flaw 0 is the asm, 1.. the model-only controls */
static void sp_model(u8 *img, u32 off, u32 arg1, u32 arg2, unsigned flaw) {
    u32 w = rd32(img + INUSE_OFF), i, so;
    s32 idx = (s16)arg1;
    u8 *o, *a = img + off;
    u16 m;

    for (i = 0; i < 16; i++)
        if ((s32)(w << i) >= 0)
            break;
    if (i == 16) /* a full pool: nothing else */
        return;
    so = POOL_OFF + i * SLOT;
    o = img + so;
    /* the allocator */
    wr32(o + 0x10, 0); /* PS1-layout */
    wr32(o + 0x78, 0); /* PS1-layout */
    if (flaw != 15)
        wr32(img + INUSE_OFF, w | ((u32)PS1_KSEG0_BASE >> i));
    wr16(o + 2, 0); /* PS1-layout */
    wr32(o + 4, 0); /* PS1-layout */
    wr32(o + 0xC, 0); /* PS1-layout */
    wr32(o + 8, 0); /* PS1-layout */
    o[6] = 3; /* PS1-layout */
    wr32(o + 0x74, 0); /* PS1-layout */
    /* the function */
    wr32(img + (TAB_OFF + 4 * (flaw == 12 ? idx + 1 : idx)), PS1_KSEG0_BASE + so);
    if (flaw != 1) {
        m = rd16(img + MASK_OFF);
        m = (u16)(m | (1u << ((flaw == 2 ? idx + 1 : idx) & 31)));
        wr16(img + MASK_OFF, m);
    }
    if (flaw != 3)
        wr32(o + 0x328, PS1_KSEG0_BASE + off); /* PS1-layout */
    o[0] = 1; /* PS1-layout */
    o[2] = flaw == 13 ? 0x21 : 0x20; /* PS1-layout */
    o[4] = 0; /* PS1-layout */
    o[3] = flaw == 5 ? (u8)(arg2 & 0x7Fu) : (u8)arg2; /* PS1-layout */
    o[0xC] = flaw == 14 ? 3 : 2; /* PS1-layout */
    o[0xD] = flaw == 4 ? (u8)(arg1 - 2) : (u8)(arg1 - 3); /* PS1-layout */
    o[0xE] = flaw == 6 ? 1 : 0; /* PS1-layout */
    o[0xF] = flaw == 6 ? 0 : 1; /* PS1-layout */
    if (flaw != 11)
        wr32(a + 0x328, PS1_KSEG0_BASE + so); /* PS1-layout */
    wr16(o + 0x14 /* PS1-layout */, rd16(a + 0x14)); /* PS1-layout */
    wr16(o + 0x16 /* PS1-layout */, rd16(a + 0x16)); /* PS1-layout */
    wr16(o + 0x18 /* PS1-layout */, rd16(a + 0x18)); /* PS1-layout */
    wr32(o + 0x1C /* PS1-layout */, rd32(a + 0x1C)); /* PS1-layout */
    wr32(o + 0x20 /* PS1-layout */, rd32(a + (flaw == 10 ? 0x24 : 0x20))); /* PS1-layout */
    wr32(o + 0x24 /* PS1-layout */, rd32(a + 0x24)); /* PS1-layout */
    if (flaw != 9)
        wr16(o + 0x56 /* PS1-layout */, rd16(a + 0x56)); /* PS1-layout */
    if (flaw != 8)
        wr16(o + 0x58, 0); /* PS1-layout */
    if (flaw != 7)
        wr16(o + 0x54, 0); /* PS1-layout */
}

static int run_case(const char *what, u32 seed, u32 free_at, u32 idx, u32 junk, u32 arg2, u32 k, unsigned seen[NFLAW + 1]) {
    static u8 alt_ram[PS1_RAM_SIZE];
    u32 j, s = seed * 2654435761u + 12345u, off = 0x001F4000u + k * 0x400u, arg1 = idx | (junk << 16), in_use, full;
    int ok = 1;
    unsigned f;

    for (j = 0; j < PS1_RAM_SIZE; j++) /* whole image: a pattern */
        ps1ram[j] = (u8)((j * 131u + 7u + seed) >> 3);
    for (j = 0; j < 0x60; j++) { /* arg0's fields: random bytes */
        s = s * 1664525u + 1013904223u;
        ps1ram[off + j] = (u8)(s >> 16);
    }
    s = s * 1664525u + 1013904223u;
    in_use = s;
    full = free_at >= 16;
    if (full)
        in_use |= 0xFFFF0000u;
    else {
        in_use |= 0xFFFF0000u << (16 - free_at); /* slots below free_at used */
        in_use &= ~((u32)PS1_KSEG0_BASE >> free_at);     /* slot free_at free */
    }
    wr32(ps1ram + INUSE_OFF, in_use);
    memcpy(keep_ram, ps1ram, PS1_RAM_SIZE);
    memcpy(exp_ram, keep_ram, PS1_RAM_SIZE);
    sp_model(exp_ram, off, arg1, arg2, 0);

    st06__Stg_linked_slot_create((StgRec *)(ps1ram + off), (s32)arg1, (s32)arg2);

    if (memcmp(ps1ram, exp_ram, PS1_RAM_SIZE) != 0) {
        for (j = 0; j < PS1_RAM_SIZE; j++)
            if (ps1ram[j] != exp_ram[j]) {
                fprintf(stderr, "st06 func_80119B78 (%s, seed %u, free_at %u, idx %u, rec %u): first difference at ram 0x%X: got 0x%02X, want 0x%02X\n", what, seed, free_at, idx, k, j, ps1ram[j], exp_ram[j]);
                break;
            }
        ok = 0;
    }

    /* (1) by construction, on the C's result */
    if (full) {
        if (memcmp(ps1ram, keep_ram, PS1_RAM_SIZE) != 0) {
            fprintf(stderr, "st06 func_80119B78 (%s): by construction: a full pool changed the image\n", what);
            ok = 0;
        }
    } else {
        u8 *o = ps1ram + POOL_OFF + free_at * SLOT, *a = ps1ram + off;

        if (rd32(ps1ram + (TAB_OFF + 4 * (s16)idx)) != PS1_KSEG0_BASE + POOL_OFF + free_at * SLOT || (rd32(ps1ram + INUSE_OFF) & ((u32)PS1_KSEG0_BASE >> free_at)) == 0 ||
            rd32(o + 0x328) != PS1_KSEG0_BASE + off || rd32(a + 0x328) != PS1_KSEG0_BASE + POOL_OFF + free_at * SLOT || o[0] != 1 || o[3] != (u8)arg2 || o[0xC] != 2) { /* PS1-layout */
            fprintf(stderr, "st06 func_80119B78 (%s): by construction: slot %u\n", what, free_at);
            ok = 0;
        }
    }

    if (seen)
        for (f = 1; f <= NFLAW; f++) {
            memcpy(alt_ram, keep_ram, PS1_RAM_SIZE);
            sp_model(alt_ram, off, arg1, arg2, f);
            if (memcmp(alt_ram, exp_ram, PS1_RAM_SIZE) != 0)
                seen[f]++;
        }
    return ok;
}

void functest_st06_Stg_linked_slot_create(void) {
    u8 *old_ram = malloc(PS1_RAM_SIZE);
    unsigned i, f, seen[NFLAW + 1] = {0};
    u32 s = 0x3C91A5D7u;

    FT_CHECK(old_ram != NULL);
    memcpy(old_ram, ps1ram, PS1_RAM_SIZE);
    /* The real caller uses slots 3..6 and kind 0 or 1. Also exercise both ends
     * of the sign-extended index and byte kind against the translated RAM address. */
    FT_CHECK(run_case("first caller slot", 1, 2, 3, 0, 0, 0, NULL));
    FT_CHECK(run_case("last caller slot", 2, 2, 6, 0, 1, 0, NULL));
    FT_CHECK(run_case("negative index extreme", 3, 2, 0x8000, 0, 0, 0, NULL));
    FT_CHECK(run_case("positive index extreme", 4, 2, 0x7FFF, 0, 0xFF, 0, NULL));
    for (i = 0; i < 600; i++) {
        u32 seed, free_at, idx, junk, arg2, k;
        char name[32];

#define NEXT() (s = s * 1664525u + 1013904223u, s >> 8)
        seed = NEXT();
        free_at = NEXT() % 18u; /* 16 and 17: a full pool */
        idx = NEXT() % 7u;      /* the table has 7 entries */
        junk = (NEXT() % 3u == 0) ? (NEXT() & 0x7FFFu) : 0u; /* bits above the s16 argument */
        arg2 = NEXT() & ((1u << 24) - 1u);
        k = NEXT() % 8u;
#undef NEXT
        snprintf(name, sizeof name, "random %u", i);
        FT_CHECK(run_case(name, seed, free_at, idx, junk, arg2, k, seen));
    }
    for (f = 1; f <= NFLAW; f++) {
        if (seen[f] < 3)
            fprintf(stderr, "st06 func_80119B78: the model-only control %u differs from the asm on %u cases\n", f, seen[f]);
        FT_CHECK(seen[f] >= 3);
    }
    memcpy(ps1ram, old_ram, PS1_RAM_SIZE);
    free(old_ram);
}
