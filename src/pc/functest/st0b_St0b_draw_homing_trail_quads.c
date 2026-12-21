/* DATA-OK: test fixtures, not game data. The hex literals are RAM offsets of the fixture, record offsets and packet words derived by hand from the asm. */
/* Equivalence test of the FUNCTIONAL `St0b_draw_homing_trail_quads` of the st0b overlay (src/ovl/st0b/effects_and_shots.c; the C symbol of the PC build is st0b__St0b_draw_homing_trail_quads): five textured-quad packets
 * taken from the primitive allocator Effect_take_sprite_primitive and filled from a record and a table of (u, v) byte pairs (St0b_homing_trail_uvs / D_8011BC4D, read from entry 1 on). The expectation comes from the
 * original asm, read instruction by instruction (St0b_draw_homing_trail_quads.s of the matching build's split, 236 bytes). For i = 0..4 (u = byte at St0b_homing_trail_uvs + 2 * (i + 1), v = byte at D_8011BC4D + 2 * (i + 1)):
 *   - packet = Effect_take_sprite_primitive() (no argument; the result is used without a NULL test);
 *   - words (packet is read as a u32 array): [1] = 0x2E808080, [2] = word at record + 0xCC + 8i, [3] = 0x3DC80000 | u | (v << 8), [4] = word at record + 0xD0 + 8i,
 *     [5] = (v << 8) | (u + 0x1F) | 0x2A0000, [6] = 0x64, [7] = ((v + 0x1F) << 8) | u, [9] = ((v + 0x1F) << 8) | (u + 0x1F); word [8] and word [0] are not written.
 * The allocator is the real one (in the test the cursor at the scratchpad and the count Effect_sprite_queue_count are set up): it queues the packet's address at Effect_sprite_queue + 4 * count, counts and moves the cursor
 * by 0x28.
 *
 * Expectations. (1) By construction (neither the C nor the model): after the call the count is up by five, the cursor up by 0xC8, the five list entries are the packets' PS1 addresses; word [1] is
 * 0x2E808080 and word [6] 0x64 in each packet. (2) `sp_model()`: the asm on a shadow of the image; after the call the whole of ps1ram and the scratchpad must equal the model's. Model-only controls
 * (each must differ from the asm model on at least three cases): u and v swapped in word [3], 0x1E for 0x1F, word [8] also written, v shifted by 16 in word [3], the 0x2A0000 of word [5] dropped, the
 * record stride 4, word [6] = 0x65, words [2] and [4] swapped, the +0x1F of word [7] on u, the count not advanced, u + 0x1F masked to a byte, word [1] = 0x2E808000, the packet not queued, the table
 * read from entry 0, four entries instead of five, 0x3D48 for 0x3DC8 in word [3]. */
#include "functest.h"

#include "common.h"
#include "memmap.h"
#include "ps1ptr.h"
#include "runtime.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void st0b__St0b_draw_homing_trail_quads(u8 *obj);

#define TAB_OFF 0x0011BC4Cu /* St0b_homing_trail_uvs / D_8011BC4D: (u, v) byte pairs, entries 1..5 are read */
#define COUNT_OFF 0x000988FCu /* Effect_sprite_queue_count: the allocator's count */
#define LIST_OFF 0x000BE6D8u  /* Effect_sprite_queue: the allocator's list of queued primitives */
#define PRIM_OFF 0x001F1000u  /* the first packet: a synthetic offset in ps1ram */
#define PKT 0x28u
#define CUR_OFF (SCRATCHPAD(0x70) - PS1_SCRATCH_BASE) /* the allocator's cursor word in the scratchpad */
#define NFLAW 16

static u8 keep_ram[PS1_RAM_SIZE], exp_ram[PS1_RAM_SIZE];
static u8 keep_scr[PS1_SCRATCH_SIZE], exp_scr[PS1_SCRATCH_SIZE];

static u32 rd32(const u8 *p) { u32 v; memcpy(&v, p, 4); return v; }
static void wr32(u8 *p, u32 v) { memcpy(p, &v, 4); }

/* the asm on the image; flaw 0 is the asm, 1.. the model-only controls */
static void sp_model(u8 *img, u8 *scr, u32 off, unsigned flaw) {
    u32 i, n = flaw == 15 ? 4u : 5u, count = rd32(img + COUNT_OFF), cur = rd32(scr + CUR_OFF);

    for (i = 0; i < n; i++) {
        u32 e = flaw == 14 ? 2 * i : 2 * (i + 1);
        u32 u = img[TAB_OFF + e], v = img[TAB_OFF + e + 1], pkt = cur - PS1_KSEG0_BASE; /* PS1-layout */
        u8 *p = img + pkt;
        u32 stride = flaw == 6 ? 4u : 8u;
        u32 w2 = rd32(img + off + 0xCC + stride * i), w4 = rd32(img + off + 0xD0 + stride * i); /* PS1-layout */
        u32 ue = flaw == 2 ? u + 0x1E : u + 0x1F, ve = v + 0x1F;

        if (flaw != 13) /* the list entry: queued at the allocator's index */
            wr32(img + LIST_OFF + 4 * (count + i), cur);
        if (flaw == 11)
            ue &= 0xFFu;
        if (flaw == 8) {
            u32 t = w2;
            w2 = w4;
            w4 = t;
        }
        wr32(p + 4, flaw == 12 ? 0x2E808000u : 0x2E808080u); /* PS1-layout */
        wr32(p + 8, w2); /* PS1-layout */
        wr32(p + 0xC, flaw == 1 ? (0x3DC80000u | v | (u << 8)) : ((flaw == 16 ? 0x3D480000u : 0x3DC80000u) | u | (v << (flaw == 4 ? 16 : 8)))); /* PS1-layout */
        wr32(p + 0x10, w4); /* PS1-layout */
        wr32(p + 0x14, (v << 8) | ue | (flaw == 5 ? 0u : 0x2A0000u)); /* PS1-layout */
        wr32(p + 0x18, flaw == 7 ? 0x65u : 0x64u); /* PS1-layout */
        wr32(p + 0x1C, flaw == 9 ? ((v << 8) | (u + 0x1F)) : ((ve << 8) | u)); /* PS1-layout */
        wr32(p + 0x24, (ve << 8) | (u + 0x1F)); /* PS1-layout */
        if (flaw == 3)
            wr32(p + 0x20, 0); /* PS1-layout */
        cur += PKT;
    }
    wr32(img + COUNT_OFF, flaw == 10 ? count : count + n);
    wr32(scr + CUR_OFF, cur);
}

static int run_case(const char *what, u32 seed, u32 count, u32 k, unsigned seen[NFLAW + 1]) {
    static u8 alt_ram[PS1_RAM_SIZE], alt_scr[PS1_SCRATCH_SIZE];
    u32 j, s = seed * 2654435761u + 12345u, off = 0x001F4000u + k * 0x100u, prim0 = PS1_A(ps1ram + PRIM_OFF);
    int ok = 1;
    unsigned f;

    for (j = 0; j < PS1_RAM_SIZE; j++) /* whole image: a pattern */
        ps1ram[j] = (u8)((j * 131u + 7u + seed) >> 3);
    for (j = 0; j < 0x40; j++) { /* the record's words: random bytes */
        s = s * 1664525u + 1013904223u;
        ps1ram[off + 0xC0 + j] = (u8)(s >> 16);
    }
    for (j = 0; j < 12; j++) { /* the table */
        s = s * 1664525u + 1013904223u;
        ps1ram[TAB_OFF + j] = (u8)(s >> 16);
    }
    wr32(ps1ram + COUNT_OFF, count);
    memcpy(keep_ram, ps1ram, PS1_RAM_SIZE);
    memset(g_scratch, 0x6B, PS1_SCRATCH_SIZE);
    wr32(g_scratch + CUR_OFF, prim0);
    memcpy(keep_scr, g_scratch, PS1_SCRATCH_SIZE);

    memcpy(exp_ram, keep_ram, PS1_RAM_SIZE);
    memcpy(exp_scr, keep_scr, PS1_SCRATCH_SIZE);
    sp_model(exp_ram, exp_scr, off, 0);

    st0b__St0b_draw_homing_trail_quads(ps1ram + off);

    if (memcmp(ps1ram, exp_ram, PS1_RAM_SIZE) != 0) {
        for (j = 0; j < PS1_RAM_SIZE; j++)
            if (ps1ram[j] != exp_ram[j]) {
                fprintf(stderr, "st0b St0b_draw_homing_trail_quads (%s, seed %u, count %u, rec %u): first difference at ram 0x%X: got 0x%02X, want 0x%02X\n", what, seed, count, k, j, ps1ram[j], exp_ram[j]);
                break;
            }
        ok = 0;
    }
    if (memcmp(exp_scr, g_scratch, PS1_SCRATCH_SIZE) != 0) {
        fprintf(stderr, "st0b St0b_draw_homing_trail_quads (%s): a scratchpad difference\n", what);
        ok = 0;
    }

    /* (1) by construction, on the C's result */
    if (rd32(ps1ram + COUNT_OFF) != count + 5 || rd32(g_scratch + CUR_OFF) != prim0 + 5 * PKT) {
        fprintf(stderr, "st0b St0b_draw_homing_trail_quads (%s): by construction: count %u cursor %08X\n", what, rd32(ps1ram + COUNT_OFF), rd32(g_scratch + CUR_OFF));
        ok = 0;
    }
    for (j = 0; j < 5; j++) {
        u8 *p = ps1ram + PRIM_OFF + j * PKT;

        if (rd32(ps1ram + LIST_OFF + 4 * (count + j)) != prim0 + j * PKT || rd32(p + 4) != 0x2E808080u || rd32(p + 0x18) != 0x64u) { /* PS1-layout */
            fprintf(stderr, "st0b St0b_draw_homing_trail_quads (%s): by construction: packet %u\n", what, j);
            ok = 0;
        }
    }

    if (seen)
        for (f = 1; f <= NFLAW; f++) {
            memcpy(alt_ram, keep_ram, PS1_RAM_SIZE);
            memcpy(alt_scr, keep_scr, PS1_SCRATCH_SIZE);
            sp_model(alt_ram, alt_scr, off, f);
            if (memcmp(alt_ram, exp_ram, PS1_RAM_SIZE) != 0 || memcmp(alt_scr, exp_scr, PS1_SCRATCH_SIZE) != 0)
                seen[f]++;
        }
    return ok;
}

void functest_st0b_St0b_draw_homing_trail_quads(void) {
    u8 *old_ram = malloc(PS1_RAM_SIZE);
    u8 old_scr[PS1_SCRATCH_SIZE];
    unsigned i, f, seen[NFLAW + 1] = {0};
    u32 s = 0x7B2D41C9u;

    FT_CHECK(old_ram != NULL);
    memcpy(old_ram, ps1ram, PS1_RAM_SIZE);
    memcpy(old_scr, g_scratch, PS1_SCRATCH_SIZE);
    for (i = 0; i < 600; i++) {
        u32 seed, count, k;
        char name[32];

#define NEXT() (s = s * 1664525u + 1013904223u, s >> 8)
        seed = NEXT();
        count = NEXT() % 0xFBu; /* five packets fit under the allocator's limit of 0x100 */
        k = NEXT() % 8u;
#undef NEXT
        snprintf(name, sizeof name, "random %u", i);
        FT_CHECK(run_case(name, seed, count, k, seen));
    }
    for (f = 1; f <= NFLAW; f++) {
        if (seen[f] < 3)
            fprintf(stderr, "st0b St0b_draw_homing_trail_quads: the model-only control %u differs from the asm on %u cases\n", f, seen[f]);
        FT_CHECK(seen[f] >= 3);
    }
    memcpy(ps1ram, old_ram, PS1_RAM_SIZE);
    memcpy(g_scratch, old_scr, PS1_SCRATCH_SIZE);
    free(old_ram);
}
