/* DATA-OK: test fixtures, not game data. The hex literals are RAM offsets of the fixture, record offsets and packet words derived by hand from the asm. */
/* Equivalence test of the FUNCTIONAL `Stg_draw_slot_single` of the st0b overlay (src/ovl/st0b/effects_and_shots.c; PC symbol st0b__Stg_draw_slot_single): one 9-word packet from the
 * real primitive allocator Effect_take_sprite_primitive, filled from a record (halfwords x, y, z at +0x1C, +0x1E, +0x20), an angle and a signed step. The model follows the asm
 * (Stg_draw_slot_single.s, 264 bytes): s = (s16)angle, step = the sign-extended low byte of the third argument; stack halfwords x at sp+0x10 = (u16)f1C +
 * (rsin(s) * 30 * step >> 12), z at sp+0x14 = (u16)f20 + (rcos(s) * 30 * step >> 12), y at sp+0x12 = (u16)f1E + 4 * step (sp+0x16 is never written); then
 * packet [5] = 0x000E409F, [7] = 0x5F80, [9] = 0x5F9F, [1] = 0x2EF0A0A0, [3] = 0x3D484080, [6] = 0x40 - 4 * step, [8] = 0, [2] = the word at sp+0x10, [4] = the word
 * at sp+0x14. Word [4]'s high half is the unwritten stack halfword (residue on the PS1): the PC must produce 0 there (PS1_RESIDUE), checked before the
 * model's residue is set to 0. The allocator queues the packet at Effect_sprite_queue + 4 * count, counts and moves the scratchpad cursor by 0x28; with the queue full
 * (count >= 0x100, unsigned) it returns address 0 and the packet goes to low RAM with the queue, count and cursor unchanged (cases with counts 0x100, 0x101,
 * 0x1FF, 0x80000000, 0xFFFFFFFF). After the call the whole of ps1ram and the scratchpad must equal the model's. Hand mutant killed and reverted: the z
 * term from rsin instead of rcos. */
#include "functest.h"

#include "common.h"
#include "memmap.h"
#include "psyq/libgte.h"
#include "ps1ptr.h"
#include "runtime.h"
#include "ovl/stgrec.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void st0b__Stg_draw_slot_single(StgRec *rec, s32 angle, s8 dist);

#define COUNT_OFF 0x000988FCu /* Effect_sprite_queue_count: the allocator's count */
#define LIST_OFF 0x000BE6D8u  /* Effect_sprite_queue: the allocator's list of queued primitives */
#define PRIM_OFF 0x001F1000u  /* the packet: a synthetic offset in ps1ram */
#define CUR_OFF (SCRATCHPAD(0x70) - PS1_SCRATCH_BASE) /* the allocator's cursor word in the scratchpad */

static u8 exp_ram[PS1_RAM_SIZE], exp_scr[PS1_SCRATCH_SIZE];

static u32 rd32(const u8 *p) { u32 v; memcpy(&v, p, 4); return v; }
static void wr32(u8 *p, u32 v) { memcpy(p, &v, 4); }
static u32 rd16(const u8 *p) { u16 v; memcpy(&v, p, 2); return v; }
static void wr16(u8 *p, u32 v) { u16 h = (u16)v; memcpy(p, &h, 2); }

static void model(u8 *img, u8 *scr, u32 off, s32 ang, s32 step_arg) {
    u8 sp[0x28];
    s32 s = (s16)ang, step = (s8)step_arg;
    u32 count = rd32(img + COUNT_OFF), cur = rd32(scr + CUR_OFF);
    int full = count >= 0x100u; /* the allocator returns address 0: the packet goes to low RAM, nothing is queued */
    u8 *p = full ? img : img + (cur - PS1_KSEG0_BASE);

    memset(sp, 0xA5, sizeof sp); /* sp+0x16 is never written */
    wr16(sp + 0x10, rd16(img + off + 0x1C) + ((rsin(s) * 30 * step) >> 12));
    wr16(sp + 0x14, rd16(img + off + 0x20) + ((rcos(s) * 30 * step) >> 12));
    wr16(sp + 0x12, rd16(img + off + 0x1E) + 4 * step);
    if (!full)
        wr32(img + LIST_OFF + 4 * count, cur);
    wr32(p + 0x14, 0x000E409Fu); /* PS1-layout */
    wr32(p + 0x1C, 0x5F80u); /* PS1-layout */
    wr32(p + 0x24, 0x5F9Fu); /* PS1-layout */
    wr32(p + 4, 0x2EF0A0A0u); /* PS1-layout */
    wr32(p + 0xC, 0x3D484080u); /* PS1-layout */
    wr32(p + 0x18, 0x40u - 4u * step); /* PS1-layout */
    wr32(p + 0x20, 0); /* PS1-layout */
    wr32(p + 8, rd32(sp + 0x10)); /* PS1-layout */
    wr32(p + 0x10, rd32(sp + 0x14)); /* PS1-layout */
    if (!full) {
        wr32(img + COUNT_OFF, count + 1);
        wr32(scr + CUR_OFF, cur + 0x28);
    }
}

static int run_case(u32 seed, u32 count, u32 k, s32 ang, s32 step) {
    u32 j, s = seed * 2654435761u + 12345u, off = 0x001F4000u + k * 0x100u, prim0 = PS1_A(ps1ram + PRIM_OFF);
    u32 pkt = count >= 0x100u ? 0 : PRIM_OFF; /* where the packet lands (low RAM when the queue is full) */
    int ok = 1;

    for (j = 0; j < PS1_RAM_SIZE; j++) /* whole image: a pattern (the sine table included: both sides read the same one) */
        ps1ram[j] = (u8)((j * 131u + 7u + seed) >> 3);
    for (j = 0; j < 0x100; j++) { /* the record: random bytes */
        s = s * 1664525u + 1013904223u;
        ps1ram[off + j] = (u8)(s >> 16);
    }
    wr32(ps1ram + COUNT_OFF, count);
    memset(g_scratch, 0x6B, PS1_SCRATCH_SIZE);
    wr32(g_scratch + CUR_OFF, prim0);
    memcpy(exp_ram, ps1ram, PS1_RAM_SIZE);
    memcpy(exp_scr, g_scratch, PS1_SCRATCH_SIZE);
    model(exp_ram, exp_scr, off, ang, step);

    st0b__Stg_draw_slot_single((StgRec *)(ps1ram + off), ang, (s8)step);

    if (rd16(ps1ram + pkt + 0x12) != 0) { /* the unwritten stack halfword in word [4]: 0 on the PC (PS1_RESIDUE), checked as produced */
        fprintf(stderr, "st0b Stg_draw_slot_single (seed %u, count 0x%X): residue half 0x%04X, want 0\n", seed, count, rd16(ps1ram + pkt + 0x12));
        ok = 0;
    }
    wr16(exp_ram + pkt + 0x12, 0); /* the model's stack residue (0xA5A5) is the PS1's; the PC value was checked above */
    if (memcmp(ps1ram, exp_ram, PS1_RAM_SIZE) != 0) {
        for (j = 0; j < PS1_RAM_SIZE; j++)
            if (ps1ram[j] != exp_ram[j]) {
                fprintf(stderr, "st0b Stg_draw_slot_single (seed %u, step %d, ang %d): ram 0x%X: got 0x%02X, want 0x%02X\n", seed, (s8)step, ang, j, ps1ram[j], exp_ram[j]);
                break;
            }
        ok = 0;
    }
    if (memcmp(exp_scr, g_scratch, PS1_SCRATCH_SIZE) != 0) {
        fprintf(stderr, "st0b Stg_draw_slot_single (seed %u): a scratchpad difference\n", seed);
        ok = 0;
    }
    return ok;
}

void functest_st0b_Stg_draw_slot_single(void) {
    static const s32 special[] = {0, 1, -1, 2, 8, 9, 127, -128, 0x10, 0x40};
    static const s32 angles[] = {0, 0x400, 0x800, 0xC00, 0xFFF, 0x7FFF, 0x8000, 0xFFFF, 0x12345, -1};
    u8 *old_ram = malloc(PS1_RAM_SIZE);
    u8 old_scr[PS1_SCRATCH_SIZE];
    unsigned i, n = 0;
    u32 s = 0x7A1C33E5u;

    FT_CHECK(old_ram != NULL);
    if (old_ram == NULL) return;
    memcpy(old_ram, ps1ram, PS1_RAM_SIZE);
    memcpy(old_scr, g_scratch, PS1_SCRATCH_SIZE);
    for (i = 0; i < 600; i++) {
        u32 seed, count, k;
        s32 ang, step;
#define NEXT() (s = s * 1664525u + 1013904223u, s >> 8)
        seed = NEXT();
        count = NEXT() % 0xF0u;
        if (i % 20 == 19) { /* the full queue: the allocator's low-RAM return */
            static const u32 full[] = {0x100u, 0x101u, 0x1FFu, 1u << 31, 0xFFFFFFFFu};
            count = full[(i / 20) % 5];
        }
        k = NEXT() % 8u;
        ang = i < 100 ? angles[i % 10] : (s32)(NEXT() & 0x1FFFF) - 0x10000; /* callers pass 0..0xFFF; wider values check the (s16) */
        step = i < 100 ? special[i / 10] : (s32)(s8)NEXT();
#undef NEXT
        FT_CHECK(run_case(seed, count, k, ang, step));
        n++;
    }
    FT_CHECK(n == 600);
    memcpy(ps1ram, old_ram, PS1_RAM_SIZE);
    memcpy(g_scratch, old_scr, PS1_SCRATCH_SIZE);
    free(old_ram);
}
