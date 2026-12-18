/* DATA-OK: test fixtures, not game data. The hex literals are RAM offsets of the fixture, record offsets and packet words derived by hand from the asm. */
/* Equivalence test of the FUNCTIONAL twins st0d `Stg_draw_slot_single` and st0b `Stg_draw_slot_single` (identical asm, 0x108 bytes, frame 0x28, a StgPos p at sp+0x10).
 * From the asm, with s = (s8)steps and a = (s16)angle: p.x = rec+0x1C + ((rsin(a) * 30 * s) >> 12), p.z = rec+0x20 + ((rcos(a) * 30 * s) >> 12),
 * p.y = rec+0x1E + s * 4 (halfword stores); packet = Effect_take_sprite_primitive() (the real allocator: queues the PS1 address at Effect_sprite_queue + 4 * count, counts, moves the
 * scratchpad cursor by 0x28); words [1] = 0x2EF0A0A0, [3] = 0x3D484080, [5] = 0xE409F, [7] = 0x5F80, [9] = 0x5F9F, [6] = 0x40 - s * 4, [8] = 0,
 * [2] = p.x | p.y << 16, [4] = p.z | p.w << 16, where p.w is never written (stack residue on the PS1, 0 on the PC by PS1_RESIDUE); word [0] is not written.
 * The record is only read. With the queue full (count >= 0x100, unsigned) the allocator returns address 0: the packet goes to low RAM and the queue, count
 * and cursor stay as they were (one full-queue case per angle and steps pair, counts 0x100, 0x101, 0x1FF, 0x80000000, 0xFFFFFFFF in turn).
 * The whole of ps1ram and the scratchpad must equal the model's afterwards. rsin / rcos are the real library over a table filled here. */
#include "functest.h"

#include "common.h"
#include "memmap.h"
#include "ps1ptr.h"
#include "runtime.h"
#include "ovl/stgrec.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void st0d__Stg_draw_slot_single(StgRec *rec, s32 angle, s8 steps);
void st0b__Stg_draw_slot_single(StgRec *rec, s32 angle, s8 steps);
s32 rsin(s32 a);
s32 rcos(s32 a);
extern s16 D_80092348[1025]; /* libgte's quarter-wave table: zero in the test's RAM until filled */

#define COUNT_OFF 0x000988FCu /* Effect_sprite_queue_count: the allocator's count */
#define LIST_OFF 0x000BE6D8u  /* Effect_sprite_queue: the allocator's list of queued primitives */
#define PRIM_OFF 0x001F1000u  /* the packet: a synthetic offset in ps1ram */
#define REC_OFF 0x001F4000u   /* the record: a synthetic offset in ps1ram */
#define PKT 0x28u
#define CUR_OFF (SCRATCHPAD(0x70) - PS1_SCRATCH_BASE)

static u8 keep_ram[PS1_RAM_SIZE], exp_ram[PS1_RAM_SIZE];
static u8 keep_scr[PS1_SCRATCH_SIZE], exp_scr[PS1_SCRATCH_SIZE];

static u32 rd32(const u8 *p) { u32 v; memcpy(&v, p, 4); return v; }
static void wr32(u8 *p, u32 v) { memcpy(p, &v, 4); }
static u16 rd16(const u8 *p) { u16 v; memcpy(&v, p, 2); return v; }

/* the asm on a shadow of the image */
static void model(u8 *img, u8 *scr, s32 angle, s8 steps) {
    u32 count = rd32(img + COUNT_OFF), cur = rd32(scr + CUR_OFF);
    int full = count >= 0x100u; /* the allocator returns address 0: the packet goes to low RAM, nothing is queued */
    u8 *rec = img + REC_OFF, *p = full ? img : img + (cur - PS1_KSEG0_BASE);
    s32 s = steps, a = (s16)angle;
    u16 x = (u16)(rd16(rec + 0x1C) + ((rsin(a) * 30 * s) >> 12)); /* PS1-layout */
    u16 z = (u16)(rd16(rec + 0x20) + ((rcos(a) * 30 * s) >> 12)); /* PS1-layout */
    u16 y = (u16)(rd16(rec + 0x1E) + s * 4); /* PS1-layout */

    if (!full) {
        wr32(img + LIST_OFF + 4 * count, cur);
        wr32(img + COUNT_OFF, count + 1);
        wr32(scr + CUR_OFF, cur + PKT);
    }
    wr32(p + 0x04, 0x2EF0A0A0u); /* PS1-layout */
    wr32(p + 0x08, x | ((u32)y << 16)); /* PS1-layout */
    wr32(p + 0x0C, 0x3D484080u); /* PS1-layout */
    wr32(p + 0x10, z); /* PS1-layout: p.w, the residue half, is 0 on the PC */
    wr32(p + 0x14, 0xE409Fu); /* PS1-layout */
    wr32(p + 0x18, (u32)(0x40 - s * 4)); /* PS1-layout */
    wr32(p + 0x1C, 0x5F80u); /* PS1-layout */
    wr32(p + 0x20, 0); /* PS1-layout */
    wr32(p + 0x24, 0x5F9Fu); /* PS1-layout */
}

static int run_case(void (*fn)(StgRec *, s32, s8), const char *name, u32 seed, s32 angle, s8 steps, u32 full_count) {
    u32 j, s = seed * 2654435761u + 12345u, count, prim0 = PS1_A(ps1ram + PRIM_OFF), pkt;
    int ok = 1;

    for (j = PRIM_OFF - 0x40; j < PRIM_OFF + 0x80; j++) /* the packet and its surroundings: a pattern (word [0] and [8] must show) */
        ps1ram[j] = (u8)((j * 131u + 7u + seed) >> 3) | 1;
    for (j = 0; j < 0x60; j++) { /* the record: random bytes */
        s = s * 1664525u + 1013904223u;
        ps1ram[REC_OFF + j] = (u8)(s >> 16);
    }
    count = full_count ? full_count : (s >> 8) % 0x100u;
    pkt = count >= 0x100u ? 0 : PRIM_OFF; /* where the packet lands */
    wr32(ps1ram + COUNT_OFF, count);
    wr32(g_scratch + CUR_OFF, prim0);
    memcpy(keep_ram, ps1ram, PS1_RAM_SIZE);
    memcpy(keep_scr, g_scratch, PS1_SCRATCH_SIZE);
    memcpy(exp_ram, keep_ram, PS1_RAM_SIZE);
    memcpy(exp_scr, keep_scr, PS1_SCRATCH_SIZE);
    model(exp_ram, exp_scr, angle, steps);

    fn((StgRec *)(ps1ram + REC_OFF), angle, steps);

    if (memcmp(ps1ram, exp_ram, PS1_RAM_SIZE) != 0) {
        for (j = 0; j < PS1_RAM_SIZE; j++)
            if (ps1ram[j] != exp_ram[j]) {
                fprintf(stderr, "%s (seed %u, angle 0x%X, steps %d): first difference at ram 0x%X: got 0x%02X, want 0x%02X\n", name, seed, (unsigned)angle, steps, j, ps1ram[j], exp_ram[j]);
                break;
            }
        ok = 0;
    }
    if (memcmp(g_scratch, exp_scr, PS1_SCRATCH_SIZE) != 0) {
        fprintf(stderr, "%s: a scratchpad difference\n", name);
        ok = 0;
    }
    /* by construction, on the C's result: queued, counted, cursor moved (or, with the queue full, none of them and the packet in low RAM), word [0]
     * untouched, the residue half 0 */
    if ((pkt ? rd32(ps1ram + LIST_OFF + 4 * count) != prim0 || rd32(ps1ram + COUNT_OFF) != count + 1 || rd32(g_scratch + CUR_OFF) != prim0 + PKT
             : memcmp(ps1ram + LIST_OFF, keep_ram + LIST_OFF, 0x400) != 0 || rd32(ps1ram + COUNT_OFF) != count || rd32(g_scratch + CUR_OFF) != prim0 ||
                   memcmp(ps1ram + PRIM_OFF, keep_ram + PRIM_OFF, PKT) != 0 || rd32(ps1ram + 4) != 0x2EF0A0A0u) || /* PS1-layout */
        rd32(ps1ram + pkt) != rd32(keep_ram + pkt) || rd16(ps1ram + pkt + 0x12) != 0 || memcmp(ps1ram + REC_OFF, keep_ram + REC_OFF, 0x60) != 0) { /* PS1-layout */
        fprintf(stderr, "%s (seed %u, count 0x%X): by construction\n", name, seed, count);
        ok = 0;
    }
    return ok;
}

void functest_st0d_Stg_draw_slot_single(void) {
    static const s32 angles[] = {0, 1, 0x200, 0x400, 0x555, 0x800, 0xABC, 0xC00, 0xFFF, 0x1234, 0x8400, -0x300, 0x7FFF0ABC};
    static const s8 steps[] = {0, 1, 2, 3, 4, 5, 6, 7, 8, -1, -8, 0x7F, -0x80};
    u8 *old_ram = malloc(PS1_RAM_SIZE);
    u8 old_scr[PS1_SCRATCH_SIZE];
    s16 old_tab[1025];
    unsigned i, j, n = 0;

    FT_CHECK(old_ram != NULL);
    memcpy(old_ram, ps1ram, PS1_RAM_SIZE);
    memcpy(old_scr, g_scratch, PS1_SCRATCH_SIZE);
    memcpy(old_tab, D_80092348, sizeof(old_tab));
    for (i = 0; i <= 1024; i++)
        D_80092348[i] = (s16)lround(4096.0 * sin((double)i * 2.0 * M_PI / 4096.0));
    for (i = 0; i < sizeof(angles) / sizeof(angles[0]); i++)
        for (j = 0; j < sizeof(steps); j++, n++) {
            static const u32 full[] = {0x100u, 0x101u, 0x1FFu, 1u << 31, 0xFFFFFFFFu};
            FT_CHECK(run_case(st0d__Stg_draw_slot_single, "st0d Stg_draw_slot_single", n, angles[i], steps[j], 0));
            FT_CHECK(run_case(st0b__Stg_draw_slot_single, "st0b Stg_draw_slot_single", n, angles[i], steps[j], 0));
            FT_CHECK(run_case(st0d__Stg_draw_slot_single, "st0d Stg_draw_slot_single", n, angles[i], steps[j], full[n % 5]));
            FT_CHECK(run_case(st0b__Stg_draw_slot_single, "st0b Stg_draw_slot_single", n, angles[i], steps[j], full[n % 5]));
        }
    memcpy(D_80092348, old_tab, sizeof(old_tab));
    memcpy(ps1ram, old_ram, PS1_RAM_SIZE);
    memcpy(g_scratch, old_scr, PS1_SCRATCH_SIZE);
    free(old_ram);
}
