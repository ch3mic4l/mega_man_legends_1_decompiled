/* DATA-OK: test fixtures, not game data. The hex literals are RAM offsets of the fixture, record offsets and packet words derived by hand from the asm. */
/* Equivalence test of `Stg_draw_slot_pair_spiral` of the st0d overlay (src/ovl/st0d/near_actors_and_awards.c, FAKEMATCH(ps1-split, parked-const) since m7-fablepass6, the test kept; the C symbol of the PC build is st0d__Stg_draw_slot_pair_spiral): two
 * 9-word packets taken from the primitive allocator Effect_take_sprite_primitive and filled from a record (halfwords x, y, z at +0x1C, +0x1E, +0x20, signed byte f0D at +0x0D), an angle and a
 * signed step. The expectation comes from the original asm, read instruction by instruction (Stg_draw_slot_pair_spiral.s of the matching build's split, 620 bytes). With step the signed
 * byte of the third argument, k = 16 * step - step, a = (angle + 16 * step + 0x400) & 0xFFF, the stack vector (halfwords x at sp+0x10, y at +0x12, z at +0x14; sp+0x16 is
 * never written):
 *   - x = (u16)f1C + (rsin(a) * k >> 12), z = (u16)f20 + (rcos(a) * k >> 12); y = (u16)f1E - (rsin((step << 7) & 0xFFF) * 40 >> 12) if step < 0x11, else (u16)f1E;
 *   - packet 1 = Effect_take_sprite_primitive(): [1] = 0x2EF0A0A0, [3] = 0x3D484080, [5] = 0x000E409F, [7] = 0x5F80, [9] = 0x5F9F, [2] = the word at sp+0x10, [4] = the word at sp+0x14,
 *     [6] = St0d_spiral_emitter_packet_word_6_bases[f0D] - 2 * step (the table is read as words, f0D signed), [8] = 0;
 *   - b = (a - 0x800 - 32 * step) & 0xFFF, k = (s16)k, x and z again with b in place of a (y as it was); packet 2 = Effect_take_sprite_primitive() with the same words.
 * The high half of word [4] is the never-written halfword sp+0x16: the model sets it from a poisoned stack and both sides are masked there, so only defined outputs are
 * compared. The allocator is the real one (the cursor at the scratchpad and the count Effect_sprite_queue_count are set up): it queues the packet's address at Effect_sprite_queue + 4 * count, counts
 * and moves the cursor by 0x28.
 *
 * Expectations. (1) By construction (neither the C nor the model): the count is up by two, the cursor up by 0x50, the two list entries are the packets' PS1 addresses, and
 * words [1] and [9] are 0x2EF0A0A0 and 0x5F9F in both packets. (2) `sp_model()`: the asm on a shadow of the image (stack vector as bytes); after the call the whole of ps1ram
 * and the scratchpad must equal the model's apart from the masked halfwords. Model-only controls (each must differ from the asm model on at least three cases): y always
 * lowered, the threshold 0x10 for 0x11, the second angle a - 0x400, the second angle without 32 * step, y from rcos, word [6] without 2 * step, f0D
 * as unsigned in the table index, word [3] = 0x3D484000, x and y swapped in word [2], word [8] left alone, the first angle without 0x400, z from rsin, one
 * packet only, the step angle step << 6, k from the unsigned step. */
#include "functest.h"

#include "common.h"
#include "memmap.h"
#include "psyq/libgte.h"
#include "ps1ptr.h"
#include "runtime.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void st0d__Stg_draw_slot_pair_spiral(void *rec, s32 ang, s8 step);

#define TAB_OFF 0x001124B0u   /* St0d_spiral_emitter_packet_word_6_bases: word table indexed by the signed byte f0D */
#define COUNT_OFF 0x000988FCu /* Effect_sprite_queue_count: the allocator's count */
#define LIST_OFF 0x000BE6D8u  /* Effect_sprite_queue: the allocator's list of queued primitives */
#define PRIM_OFF 0x001F1000u  /* the first packet: a synthetic offset in ps1ram */
#define PKT 0x28u
#define CUR_OFF (SCRATCHPAD(0x70) - PS1_SCRATCH_BASE) /* the allocator's cursor word in the scratchpad */
#define NFLAW 15

static u8 keep_ram[PS1_RAM_SIZE], exp_ram[PS1_RAM_SIZE];
static u8 keep_scr[PS1_SCRATCH_SIZE], exp_scr[PS1_SCRATCH_SIZE];

static u32 rd32(const u8 *p) { u32 v; memcpy(&v, p, 4); return v; }
static void wr32(u8 *p, u32 v) { memcpy(p, &v, 4); }
static u32 rd16(const u8 *p) { u16 v; memcpy(&v, p, 2); return v; }
static void wr16(u8 *p, u32 v) { u16 h = (u16)v; memcpy(p, &h, 2); }

/* the asm on the image; flaw 0 is the asm, 1.. the model-only controls */
static void sp_model(u8 *img, u8 *scr, u32 off, s32 ang, s32 step_arg, unsigned flaw) {
    u8 sp[0x28];
    s32 step = (s8)step_arg, kstep = flaw == 15 ? (s32)(u8)step_arg : step;
    s32 k = 16 * kstep - kstep, a = (ang + 16 * step + (flaw == 11 ? 0 : 0x400)) & 0xFFF;
    u32 count = rd32(img + COUNT_OFF), cur = rd32(scr + CUR_OFF), i, n = flaw == 13 ? 1u : 2u;
    s32 idx = flaw == 7 ? (s32)(u8)img[off + 0x0D] : (s32)(s8)img[off + 0x0D];

    memset(sp, 0xA5, sizeof sp); /* sp+0x16 is never written */
    wr16(sp + 0x10, rd16(img + off + 0x1C) + ((rsin(a) * k) >> 12));
    wr16(sp + 0x14, rd16(img + off + 0x20) + (((flaw == 12 ? rsin(a) : rcos(a))) * k >> 12));
    if (step < (flaw == 2 ? 0x10 : 0x11) || flaw == 1) {
        s32 ang_y = ((u32)step << (flaw == 14 ? 6 : 7)) & 0xFFF, t = rsin(ang_y) * 40;
        s32 d = flaw == 5 ? (rcos(ang_y) * 40 >> 12) : (t >> 12);

        wr16(sp + 0x12, rd16(img + off + 0x1E) - d);
    } else {
        wr16(sp + 0x12, rd16(img + off + 0x1E));
    }
    for (i = 0; i < n; i++) {
        u32 pkt = cur - PS1_KSEG0_BASE;
        u8 *p = img + pkt;
        u32 w2 = rd32(sp + 0x10), w4 = rd32(sp + 0x14);

        wr32(img + LIST_OFF + 4 * (count + i), cur);
        if (flaw == 8)
            w2 = (w2 << 16) | (w2 >> 16);
        wr32(p + 4, 0x2EF0A0A0u); /* PS1-layout */
        wr32(p + 8, w2); /* PS1-layout */
        wr32(p + 0xC, flaw == 9 ? 0x3D484000u : 0x3D484080u); /* PS1-layout */
        wr32(p + 0x10, w4); /* PS1-layout */
        wr32(p + 0x14, 0x000E409Fu); /* PS1-layout */
        wr32(p + 0x18, rd32(img + TAB_OFF + 4 * idx) - (flaw == 6 ? 0 : 2 * step)); /* PS1-layout */
        wr32(p + 0x1C, 0x5F80u); /* PS1-layout */
        if (flaw != 10)
            wr32(p + 0x20, 0); /* PS1-layout */
        wr32(p + 0x24, 0x5F9Fu); /* PS1-layout */
        cur += PKT;
        if (i == 0) { /* the second half: b, the halfword k, y unchanged */
            s32 b = (a - (flaw == 3 ? 0x400 : 0x800) - (flaw == 4 ? 0 : 32 * step)) & 0xFFF, k2 = (s16)k;

            wr16(sp + 0x10, rd16(img + off + 0x1C) + ((rsin(b) * k2) >> 12));
            wr16(sp + 0x14, rd16(img + off + 0x20) + ((rcos(b) * k2) >> 12));
        }
    }
    wr32(img + COUNT_OFF, count + n);
    wr32(scr + CUR_OFF, cur);
}

/* the unset halfword: word [4]'s high half in each of the two packets */
static void mask_pad(u8 *img, u32 prim0) {
    u32 i;

    for (i = 0; i < 2; i++)
        wr16(img + (prim0 - PS1_KSEG0_BASE) + i * PKT + 0x12, 0);
}

static int run_case(const char *what, u32 seed, u32 count, u32 k, s32 ang, s32 step, unsigned seen[NFLAW + 1]) {
    static u8 alt_ram[PS1_RAM_SIZE], alt_scr[PS1_SCRATCH_SIZE];
    u32 j, s = seed * 2654435761u + 12345u, off = 0x001F4000u + k * 0x100u, prim0 = PS1_A(ps1ram + PRIM_OFF);
    int ok = 1;
    unsigned f;

    for (j = 0; j < PS1_RAM_SIZE; j++) /* whole image: a pattern */
        ps1ram[j] = (u8)((j * 131u + 7u + seed) >> 3);
    for (j = 0; j < 0x100; j++) { /* the record: random bytes */
        s = s * 1664525u + 1013904223u;
        ps1ram[off + j] = (u8)(s >> 16);
    }
    for (j = 0; j < 0x400; j++) { /* the table, f0D from -128 to 127 */
        s = s * 1664525u + 1013904223u;
        ps1ram[TAB_OFF - 0x200 + j] = (u8)(s >> 16);
    }
    wr32(ps1ram + COUNT_OFF, count);
    memcpy(keep_ram, ps1ram, PS1_RAM_SIZE);
    memset(g_scratch, 0x6B, PS1_SCRATCH_SIZE);
    wr32(g_scratch + CUR_OFF, prim0);
    memcpy(keep_scr, g_scratch, PS1_SCRATCH_SIZE);

    memcpy(exp_ram, keep_ram, PS1_RAM_SIZE);
    memcpy(exp_scr, keep_scr, PS1_SCRATCH_SIZE);
    sp_model(exp_ram, exp_scr, off, ang, step, 0);

    st0d__Stg_draw_slot_pair_spiral(ps1ram + off, ang, (s8)step);

    mask_pad(ps1ram, prim0);
    mask_pad(exp_ram, prim0);
    if (memcmp(ps1ram, exp_ram, PS1_RAM_SIZE) != 0) {
        for (j = 0; j < PS1_RAM_SIZE; j++)
            if (ps1ram[j] != exp_ram[j]) {
                fprintf(stderr, "st0d Stg_draw_slot_pair_spiral (%s, seed %u, step %d, ang %d): first difference at ram 0x%X: got 0x%02X, want 0x%02X\n", what, seed, (s8)step, ang, j, ps1ram[j], exp_ram[j]);
                break;
            }
        ok = 0;
    }
    if (memcmp(exp_scr, g_scratch, PS1_SCRATCH_SIZE) != 0) {
        fprintf(stderr, "st0d Stg_draw_slot_pair_spiral (%s): a scratchpad difference\n", what);
        ok = 0;
    }

    /* (1) by construction, on the C's result */
    if (rd32(ps1ram + COUNT_OFF) != count + 2 || rd32(g_scratch + CUR_OFF) != prim0 + 2 * PKT) {
        fprintf(stderr, "st0d Stg_draw_slot_pair_spiral (%s): by construction: count %u cursor %08X\n", what, rd32(ps1ram + COUNT_OFF), rd32(g_scratch + CUR_OFF));
        ok = 0;
    }
    for (j = 0; j < 2; j++) {
        u8 *p = ps1ram + PRIM_OFF + j * PKT;

        if (rd32(ps1ram + LIST_OFF + 4 * (count + j)) != prim0 + j * PKT || rd32(p + 4) != 0x2EF0A0A0u || rd32(p + 0x24) != 0x5F9Fu) { /* PS1-layout */
            fprintf(stderr, "st0d Stg_draw_slot_pair_spiral (%s): by construction: packet %u\n", what, j);
            ok = 0;
        }
    }

    if (seen)
        for (f = 1; f <= NFLAW; f++) {
            memcpy(alt_ram, keep_ram, PS1_RAM_SIZE);
            memcpy(alt_scr, keep_scr, PS1_SCRATCH_SIZE);
            sp_model(alt_ram, alt_scr, off, ang, step, f);
            mask_pad(alt_ram, prim0);
            if (memcmp(alt_ram, exp_ram, PS1_RAM_SIZE) != 0 || memcmp(alt_scr, exp_scr, PS1_SCRATCH_SIZE) != 0)
                seen[f]++;
        }
    return ok;
}

void functest_st0d_Stg_draw_slot_pair_spiral(void) {
    static const s32 special[] = {0, 1, -1, 0x0F, 0x10, 0x11, 0x12, 0x18, 0x19, 127, -128, -16, 8, 0x40};
    u8 *old_ram = malloc(PS1_RAM_SIZE);
    u8 old_scr[PS1_SCRATCH_SIZE];
    unsigned i, f, seen[NFLAW + 1] = {0};
    u32 s = 0x5C3E19A7u;

    FT_CHECK(old_ram != NULL);
    memcpy(old_ram, ps1ram, PS1_RAM_SIZE);
    memcpy(old_scr, g_scratch, PS1_SCRATCH_SIZE);
    for (i = 0; i < 700; i++) {
        u32 seed, count, k;
        s32 ang, step;
        char name[32];

#define NEXT() (s = s * 1664525u + 1013904223u, s >> 8)
        seed = NEXT();
        count = NEXT() % 0xF0u; /* two packets fit under the allocator's limit of 0x100 */
        k = NEXT() % 8u;
        ang = (s32)(NEXT() % 0x3000u) - 0x1000; /* the callers pass 0..0xFFF; wider values check the mask */
        step = i < 4 * (sizeof special / sizeof special[0]) ? special[i % (sizeof special / sizeof special[0])] : (s32)(s8)NEXT();
#undef NEXT
        snprintf(name, sizeof name, "random %u", i);
        FT_CHECK(run_case(name, seed, count, k, ang, step, seen));
    }
    for (f = 1; f <= NFLAW; f++) {
        if (seen[f] < 3)
            fprintf(stderr, "st0d Stg_draw_slot_pair_spiral: the model-only control %u differs from the asm on %u cases\n", f, seen[f]);
        FT_CHECK(seen[f] >= 3);
    }
    memcpy(ps1ram, old_ram, PS1_RAM_SIZE);
    memcpy(g_scratch, old_scr, PS1_SCRATCH_SIZE);
    free(old_ram);
}
