/* DATA-OK: test fixtures, not game data. The hex literals are RAM offsets of the fixture, record offsets and packet words derived by hand from the asm. */
/* Equivalence test of the FUNCTIONAL `func_80109364` of the st0a overlay (src/ovl/st0a/text_80108794.c; PC symbol st0a__func_80109364): one 10-word packet for
 * a spark record. The model follows the asm (func_80109364.s, 228 bytes): when the phase byte +4 is below 2 (unsigned), t := the byte D_80116174[(s16)life >> 2]
 * (life at +6, read before the call), then the real primitive allocator func_8002D464 (list[count] := cur, count + 1, the scratchpad cursor += 0x28; count stays
 * below 0x100 here, the full list returns NULL); then step (+5) is read and [1] := base - step * 0x10101; fC (signed) and fA are read, [2] := fA | fC << 16; fE is
 * read (signed) after the [2] store; [3] := t | 0x3D480000, [5] := (t + 0x1F) | 0x2E0000, [7] := t | 0x1F00, [9] := (t + 0x1F) | 0x1F00, [4] := fE; f8 is read
 * (unsigned) after the [4] store, then [8] := 8, [6] := f8. Sparks outside the packet, overlapping it at 4-aligned offsets, on the list entry the allocator writes
 * (step := byte 1 of the packet address) and on the count word prove the read order. After the call the whole of ps1ram and the scratchpad must equal the
 * model's. Hand mutant killed and reverted (25 of 691 checks fail): fE read after the [3] store. */
#include "functest.h"

#include "common.h"
#include "memmap.h"
#include "ovl/stgrec.h"
#include "ps1ptr.h"
#include "runtime.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void st0a__func_80109364(StgSpark *s, s32 base);

#define COUNT_OFF 0x000988FCu /* D_800988FC: the allocator's count */
#define LIST_OFF 0x000BE6D8u  /* D_800BE6D8: the allocator's list of queued primitives */
#define TBL_OFF 0x00116174u   /* D_80116174: the texture base bytes (the overlay's data in ps1ram) */
#define PRIM_OFF 0x001F1000u  /* the packet: a synthetic offset in ps1ram */
#define OUTSIDE 0x001F4000u   /* a spark away from the packet */
#define CUR_OFF (SCRATCHPAD(0x70) - PS1_SCRATCH_BASE) /* the allocator's cursor word in the scratchpad */

#define POS_OUTSIDE 1000 /* spark positions beyond the packet-relative offsets */
#define POS_LIST 1001    /* spark + 4 = the list entry the allocator writes */
#define POS_COUNT 1002   /* spark + 4 = the count word (phase = the count's low byte) */

static u8 exp_ram[PS1_RAM_SIZE], exp_scr[PS1_SCRATCH_SIZE];
static unsigned n_path, n_skip;

static u32 rd32(const u8 *p) { u32 v; memcpy(&v, p, 4); return v; }
static void wr32(u8 *p, u32 v) { memcpy(p, &v, 4); }
static u32 rd16(const u8 *p) { u16 v; memcpy(&v, p, 2); return v; }
static s32 rds16(const u8 *p) { s16 v; memcpy(&v, p, 2); return v; }
static void wr16(u8 *p, u32 v) { u16 h = (u16)v; memcpy(p, &h, 2); }

static void model(u8 *img, u8 *scr, u32 off, s32 base) {
    u8 *s = img + off;
    s32 idx;
    u32 t, count, cur, step, w2, fe, f8;
    u8 *p;

    if (s[4] >= 2) { /* PS1-layout */
        n_skip++;
        return;
    }
    n_path++;
    idx = rds16(s + 6) >> 2; /* PS1-layout */
    t = img[(u32)((s32)TBL_OFF + idx)];
    count = rd32(img + COUNT_OFF);
    cur = rd32(scr + CUR_OFF);
    p = img + (cur - PS1_KSEG0_BASE);
    wr32(img + COUNT_OFF, count + 1);
    wr32(img + LIST_OFF + 4 * count, cur);
    wr32(scr + CUR_OFF, cur + 0x28);
    step = s[5]; /* PS1-layout */
    wr32(p + 4, (u32)base - step * 0x10101u); /* PS1-layout */
    w2 = rd16(s + 0xA) | ((u32)rds16(s + 0xC) << 16); /* PS1-layout */
    wr32(p + 8, w2); /* PS1-layout */
    fe = (u32)rds16(s + 0xE); /* PS1-layout */
    wr32(p + 0xC, t | 0x3D480000u); /* PS1-layout */
    wr32(p + 0x14, (t + 0x1F) | 0x2E0000u); /* PS1-layout */
    wr32(p + 0x1C, t | 0x1F00u); /* PS1-layout */
    wr32(p + 0x24, (t + 0x1F) | 0x1F00u); /* PS1-layout */
    wr32(p + 0x10, fe); /* PS1-layout */
    f8 = rd16(s + 8); /* PS1-layout */
    wr32(p + 0x20, 8); /* PS1-layout */
    wr32(p + 0x18, f8); /* PS1-layout */
}

static int run_case(u32 seed, int pos, u32 count, u8 phase, u32 life, s32 base) {
    u32 j, off, s = seed * 2654435761u + 0x9364u;
    int ok = 1;

    for (j = 0; j < PS1_RAM_SIZE; j += 4) {
        s = s * 1664525u + 1013904223u;
        wr32(ps1ram + j, s ^ (s >> 13));
    }
    if (pos == POS_OUTSIDE)
        off = OUTSIDE;
    else if (pos == POS_LIST)
        off = LIST_OFF + 4 * count - 4;
    else if (pos == POS_COUNT)
        off = COUNT_OFF - 4;
    else
        off = (u32)((s32)PRIM_OFF + pos);
    wr16(ps1ram + off + 6, life); /* on the count word: the count's high half, cleared by the count store below (life 0) */
    wr32(ps1ram + COUNT_OFF, count);
    if (pos != POS_COUNT) ps1ram[off + 4] = phase;
    memset(g_scratch, 0x4D, PS1_SCRATCH_SIZE);
    wr32(g_scratch + CUR_OFF, PS1_A(ps1ram + PRIM_OFF));
    memcpy(exp_ram, ps1ram, PS1_RAM_SIZE);
    memcpy(exp_scr, g_scratch, PS1_SCRATCH_SIZE);
    model(exp_ram, exp_scr, off, base);

    st0a__func_80109364((StgSpark *)(ps1ram + off), base);

    if (memcmp(ps1ram, exp_ram, PS1_RAM_SIZE) != 0) {
        for (j = 0; j < PS1_RAM_SIZE; j++)
            if (ps1ram[j] != exp_ram[j]) {
                fprintf(stderr, "st0a func_80109364 (seed %u, pos %d, count %u, phase %u): ram 0x%X: got 0x%02X, want 0x%02X\n", seed, pos, count, phase, j,
                        ps1ram[j], exp_ram[j]);
                break;
            }
        ok = 0;
    }
    if (memcmp(g_scratch, exp_scr, PS1_SCRATCH_SIZE) != 0) {
        fprintf(stderr, "st0a func_80109364 (seed %u, pos %d): a scratchpad difference\n", seed, pos);
        ok = 0;
    }
    return ok;
}

void functest_st0a_func_80109364(void) {
    /* packet-relative: -4 fA on [1]'s high half, fE on [2]'s high half; 0 fE on [3]'s high half, f8 on [2]'s low half; +4 f8 on [3]; +8 f8 on [4]; +0x14 f8 on
     * [7], fE on [8]; +0x18 f8 on [8] (written after the read); +0x1C f8 on [9]; -8, -0xC other overlaps */
    static const int poss[] = {POS_OUTSIDE, POS_LIST, POS_COUNT, -0xC, -8, -4, 0, 4, 8, 0x14, 0x18, 0x1C};
    static const u8 phases[] = {0, 1, 2, 3, 0x80, 0xFF};
    static const u32 counts[] = {0, 1, 0x7F, 0xFF};
    static const u32 lives[] = {0, 3, 4, 0x7FFF, 0x8000, 0xFFFF, 0x1234, 0xFFFC};
    u8 *old_ram = malloc(PS1_RAM_SIZE);
    u8 old_scr[PS1_SCRATCH_SIZE];
    unsigned i, p, h, c, n = 0;
    u32 r = 0x80109364u;

    FT_CHECK(old_ram != NULL);
    if (old_ram == NULL) return;
    memcpy(old_ram, ps1ram, PS1_RAM_SIZE);
    memcpy(old_scr, g_scratch, PS1_SCRATCH_SIZE);
    n_path = n_skip = 0;
#define NEXT() (r = r * 1664525u + 1013904223u, r >> 4)
    for (p = 0; p < sizeof poss / sizeof poss[0]; p++)
        for (h = 0; h < sizeof phases / sizeof phases[0]; h++)
            for (c = 0; c < sizeof counts / sizeof counts[0]; c++) {
                u32 seed = NEXT(), life = lives[(p + h + c) % 8], cnt = counts[c];
                s32 base = (s32)(NEXT() ^ (r << 9));

                if (poss[p] == POS_COUNT) cnt = c & 1; /* the phase is the count's low byte: 0 or 1 takes the path */
                FT_CHECK(run_case(seed, poss[p], cnt, phases[h], life, base));
                n++;
            }
    for (i = 0; i < 400; i++) {
        u32 seed = NEXT(), cnt = NEXT() % 0x100u, life = NEXT() & 0xFFFFu;
        int pos = poss[NEXT() % (sizeof poss / sizeof poss[0])];
        u8 phase = (NEXT() & 1) ? (u8)(NEXT() & 1) : (u8)NEXT();
        s32 base = (s32)(NEXT() ^ (r << 9));

        if (pos == POS_COUNT) cnt &= 1;
        FT_CHECK(run_case(seed, pos, cnt, phase, life, base));
        n++;
    }
#undef NEXT
    FT_CHECK(n == 12 * 6 * 4 + 400);
    FT_CHECK(n_path > 0 && n_skip > 0);
    memcpy(ps1ram, old_ram, PS1_RAM_SIZE);
    memcpy(g_scratch, old_scr, PS1_SCRATCH_SIZE);
    free(old_ram);
}
