/* DATA-OK: test fixtures, not game data. The hex literals are record offsets and values derived by hand from the asm. */
/* Equivalence tests (MATCHING) of two st09 handlers of the actor with children (src/ovl/st09/text_801059D4.c; the C symbols of the PC
 * build are st09__Stg_actor_with_children_turn_in_place and st09__Stg_actor_with_children_launch_pair), written for the [M36] compound
 * store `STG_SET_BYTE_PAIR_HALF(f36E, f36F, (STG_GET_BYTE_PAIR_HALF(f36E, f36F) + 0x40) & 0xFFF)` (m7-subrec10fix1).
 * The asm, on the record r (r+N = the byte offset N):
 *   turn_in_place: the halfword r+0x330 := 0; the halfword r+0x36E := (lhu r+0x36E + 0x40) & 0xFFF (the carry from the low byte
 *     into the high byte kept, the 12-bit wrap); y := Record_height_probe(r); the halfword r+0x16 := y; the word r+0x20 := (u32)y << 16.
 *   launch_pair, state (byte r+0xA) 0: the same r+0x330 clear and r+0x36E add; then when ((s16 r+0x56) + the new halfword) & 0x3FF
 *     is 0: r+0xA := 1, the halfword r+0x32C := 0xF, and (case 1, falling through) r+0x32C := 0xE (not negative, so nothing spawns);
 *     a state above 1: only the r+0x330 clear; both: the ground height as above.
 * Expectations. `model()` replays that on a copy of the record image; the C runs with a recording double for Record_height_probe (wraps.h,
 * pc_functest only: it answers a case value). The whole RAM image and the call log (one call, the record's RAM offset) must be equal.
 * The record is filled with a per-case pattern, so the bytes next to the pair (r+0x36D, r+0x370) and every other byte are checked.
 * Model-only controls: each flawed model (low byte only with no carry, high byte untouched, no 12-bit mask, a 16-bit store spilling
 * into r+0x370, the quarter-turn test on the old value) must differ from the asm model on at least three cases. */
#include "functest.h"
#include "wraps.h"

#include "common.h"
#include "ovl/stgrec.h"
#include "runtime.h"

#include <stdlib.h>
#include <string.h>

void st09__Stg_actor_with_children_turn_in_place(StgRec *r);
void st09__Stg_actor_with_children_launch_pair(StgRec *r);

#define PT_REC 0x001F0000u
#define PT_SZ 0x400u
#define PT_NFLAW 5

static s32 pt_height;
static u32 pt_calls;
static u32 pt_arg;

static u32 pt_rd16(const u8 *p, u32 o) { return (u32)p[o] | (u32)p[o + 1] << 8; }
static void pt_wr16(u8 *p, u32 o, u32 v) { p[o] = (u8)v; p[o + 1] = (u8)(v >> 8); }
static void pt_wr32(u8 *p, u32 o, u32 v) { pt_wr16(p, o, v); pt_wr16(p, o + 2, v >> 16); }

static s32 pt_h_height(u8 *rec) {
    pt_calls++;
    pt_arg = (u32)(rec - ps1ram);
    return pt_height;
}

/* the pair add (flaw 0 = the asm) */
static u32 pt_pair(u8 *r, int flaw) {
    u32 old = pt_rd16(r, 0x36E), nw;

    switch (flaw) {
    case 1: /* low byte only, no carry into the high byte */
        r[0x36E] = (u8)(r[0x36E] + 0x40); /* PS1-layout */
        return pt_rd16(r, 0x36E);
    case 2: /* high byte untouched */
        nw = (old + 0x40) & 0xFFF;
        r[0x36E] = (u8)nw; /* PS1-layout */
        return pt_rd16(r, 0x36E);
    case 3: /* no 12-bit wrap */
        nw = (old + 0x40) & 0xFFFF;
        break;
    case 4: /* spills a zero into the byte after the pair */
        nw = (old + 0x40) & 0xFFF;
        r[0x370] = 0; /* PS1-layout */
        break;
    default:
        nw = (old + 0x40) & 0xFFF;
        break;
    }
    pt_wr16(r, 0x36E, nw);
    return flaw == 5 ? old : nw;
}

static void pt_model(u8 *img, int which, int flaw, s32 height) {
    u8 *r = img + PT_REC;

    pt_wr16(r, 0x330, 0);
    if (which == 0) {
        pt_pair(r, flaw);
    } else if (r[0xA] == 0) { /* PS1-layout */
        u32 nw = pt_pair(r, flaw);

        if ((((u32)(s32)(s16)pt_rd16(r, 0x56) + nw) & 0x3FF) == 0) {
            r[0xA] = 1; /* PS1-layout */
            pt_wr16(r, 0x32C, 0xE);
        }
    }
    pt_wr16(r, 0x16, (u32)height);
    pt_wr32(r, 0x20, (u32)height << 16);
}

static void pt_load(u8 *img, u32 seed, u32 half, u32 h56, u8 state) {
    u8 *r = img + PT_REC;
    u32 i;

    for (i = 0; i < PT_SZ; i++) {
        r[i] = (u8)(i * 37u + seed * 11u + 5u);
    }
    pt_wr16(r, 0x36E, half);
    pt_wr16(r, 0x56, h56);
    pt_wr16(r, 0x32C, 0x1234);
    r[0xA] = state; /* PS1-layout */
}


static void pt_run(int which) {
    static const u16 halves[] = {0x0000, 0x00BF, 0x00C0, 0x00E7, 0x00FF, 0x01C0, 0x0FBF, 0x0FC0, 0x0FFF, 0x10C0, 0xF0C0, 0xFFC0, 0xFFFF, 0x0A7F, 0x0380};
    static const u16 h56s[] = {0x0000, 0x0040, 0x0100, 0x0FC0, 0xFC00, 0x7FFF, 0x8000, 0x0123, 0x03C0};
    static const u8 states[] = {0, 0, 0, 2, 3, 0xFF};
    static const s32 heights[] = {0, 1, -1, 0x7FFF, -0x8000, 0x12345, -0x12345};
    u8 *saved = malloc(PS1_RAM_SIZE), *exp = malloc(PS1_RAM_SIZE), *tmp = malloc(PS1_RAM_SIZE);
    int diff[PT_NFLAW + 1] = {0};
    u32 a, b, c, seed = 0;
    int f;

    FT_CHECK(saved != NULL && exp != NULL && tmp != NULL);
    if (saved == NULL || exp == NULL || tmp == NULL) {
        free(saved);
        free(exp);
        free(tmp);
        return;
    }
    memcpy(saved, ps1ram, PS1_RAM_SIZE);
    for (a = 0; a < sizeof halves / sizeof halves[0]; a++)
    for (b = 0; b < sizeof h56s / sizeof h56s[0]; b++)
    for (c = 0; c < sizeof states / sizeof states[0]; c++) {
        u8 st = which == 0 ? (u8)c : states[c];

        seed++;
        pt_height = heights[seed % (sizeof heights / sizeof heights[0])];
        memcpy(exp, saved, PS1_RAM_SIZE);
        pt_load(exp, seed, halves[a], h56s[b], st);
        pt_model(exp, which, 0, pt_height);
        for (f = 1; f <= PT_NFLAW; f++) {
            memcpy(tmp + PT_REC, saved + PT_REC, PT_SZ);
            pt_load(tmp, seed, halves[a], h56s[b], st);
            pt_model(tmp, which, f, pt_height);
            if (memcmp(tmp + PT_REC, exp + PT_REC, PT_SZ) != 0) {
                diff[f]++;
            }
        }

        pt_load(ps1ram, seed, halves[a], h56s[b], st);
        pt_calls = 0;
        pt_arg = 0;
        ft_hook_Record_height_probe = pt_h_height;
        if (which == 0) {
            st09__Stg_actor_with_children_turn_in_place((StgRec *)(ps1ram + PT_REC));
        } else {
            st09__Stg_actor_with_children_launch_pair((StgRec *)(ps1ram + PT_REC));
        }
        ft_hook_Record_height_probe = NULL;
        FT_CHECK(pt_calls == 1 && pt_arg == PT_REC);
        FT_CHECK(memcmp(ps1ram, exp, PS1_RAM_SIZE) == 0);
        memcpy(ps1ram, saved, PS1_RAM_SIZE);
    }
    for (f = 1; f <= PT_NFLAW; f++) {
        /* flaw 5 (the quarter-turn test on the old value) only shows in launch_pair */
        if (which == 0 && f == 5) {
            FT_CHECK(diff[f] == 0);
        } else {
            FT_CHECK(diff[f] >= 3);
        }
    }
    free(saved);
    free(exp);
    free(tmp);
}

void functest_st09_Stg_actor_with_children_turn_in_place(void) {
    pt_run(0);
}

void functest_st09_Stg_actor_with_children_launch_pair(void) {
    pt_run(1);
}
