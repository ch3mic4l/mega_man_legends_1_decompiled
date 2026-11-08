/* DATA-OK: test fixtures, not game data. The hex literals are RAM offsets of the fixture, record offsets and effect words derived by hand from the asm. */
/* Equivalence test of the FUNCTIONAL `Stg_emit_fading_effect` of the st07 overlay (src/ovl/st07/text.c; PC symbol st07__Stg_emit_fading_effect). The model follows
 * the asm (Stg_emit_fading_effect.s, 236 bytes): when the low 3 bits of byte +9 are 0, the real allocator func_80031618 takes the first free 0x48-byte record of
 * D_800A3B40 (two banks of 32; in-use words D_80098838 and D_8009883C; the record's bit is set, the +2 halfword and the +4, +0xC, +8 and +0x10 words zeroed,
 * byte +6 := 3; a full pool returns 0 and writes nothing). With a record e: bytes +0 := 3, +2 := 8, +3 := 1, +0xC := 0, +0xD := 1, +0xE := 0x20; then rand(), e+0x20 :=
 * a+0x20 + (rand & 3) (a+0x20 read after the byte stores); rand(), e+0x1C := a+0x1C + (rand & 3) (read after the e+0x20 store); a+0x1E read, then the words
 * e+0x14 := 0x3D4E002E, e+0x18 := 0x2E404040, bytes e+0x22 := 0x20, e+0x23 := 0 and e+0x1E := the a+0x1E read; rand(), e+0x24 := (rand & 3) + 0x12. In every case
 * byte a+9 is read again at the end and incremented (wrapping at 0xFF). rand is seeded the same on both sides, and the next rand value after the call must agree
 * (three calls, or none). Sources at 4-aligned offsets inside and around the record that will be taken prove the read order. After the call the whole of ps1ram
 * and the scratchpad must equal the model's. Hand mutant killed and reverted: a+0x1E read after the e+0x14 to e+0x23 stores. */
#include "functest.h"

#include "common.h"
#include "kernel.h"
#include "memmap.h"
#include "ovl/stgrec.h"
#include "ps1ptr.h"
#include "runtime.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void st07__Stg_emit_fading_effect(StgFx *a);

#define POOL 0x000A3B40u  /* D_800A3B40: the effect pool, 64 records of 0x48 bytes */
#define INUSE 0x00098838u /* D_80098838, D_8009883C: the in-use words of the two banks */
#define OUTSIDE 0x001F4000u /* a source record outside the pool */

static u8 exp_ram[PS1_RAM_SIZE], exp_scr[PS1_SCRATCH_SIZE];

static u32 rd32(const u8 *p) { u32 v; memcpy(&v, p, 4); return v; }
static void wr32(u8 *p, u32 v) { memcpy(p, &v, 4); }
static u32 rd16(const u8 *p) { u16 v; memcpy(&v, p, 2); return v; }
static void wr16(u8 *p, u32 v) { u16 h = (u16)v; memcpy(p, &h, 2); }

/* The offset of the record func_80031618 would take, or 0 when the pool is full. */
static u32 first_free(const u8 *img) {
    unsigned bank, i;

    for (bank = 0; bank < 2; bank++) {
        u32 w = rd32(img + INUSE + 4 * bank);

        for (i = 0; i < 32; i++)
            if ((w & (0x80000000u >> i)) == 0)
                return POOL + (i + 32 * bank) * 0x48;
    }
    return 0;
}

static void model(u8 *img, u32 a) {
    if ((img[a + 9] & 7) == 0) {
        u32 s = first_free(img);

        if (s != 0) {
            u32 bank = (s - POOL) / 0x48 / 32, i = (s - POOL) / 0x48 % 32;
            u32 r, y;
            u8 *e = img + s;

            wr32(img + INUSE + 4 * bank, rd32(img + INUSE + 4 * bank) | (0x80000000u >> i));
            wr16(e + 2, 0); /* PS1-layout */
            wr32(e + 4, 0); /* PS1-layout */
            wr32(e + 0xC, 0); /* PS1-layout */
            wr32(e + 8, 0); /* PS1-layout */
            e[6] = 3; /* PS1-layout */
            wr32(e + 0x10, 0); /* PS1-layout */
            e[0] = 3; e[2] = 8; e[3] = 1; e[0xC] = 0; e[0xD] = 1; e[0xE] = 0x20; /* PS1-layout */
            r = (u32)psyq_rand();
            wr16(e + 0x20, rd16(img + a + 0x20) + (r & 3)); /* PS1-layout */
            r = (u32)psyq_rand();
            wr16(e + 0x1C, rd16(img + a + 0x1C) + (r & 3)); /* PS1-layout */
            y = rd16(img + a + 0x1E);
            wr32(e + 0x14, 0x3D4E002Eu); /* PS1-layout */
            wr32(e + 0x18, 0x2E404040u); /* PS1-layout */
            e[0x22] = 0x20; e[0x23] = 0; /* PS1-layout */
            wr16(e + 0x1E, y); /* PS1-layout */
            r = (u32)psyq_rand();
            wr16(e + 0x24, (r & 3) + 0x12); /* PS1-layout */
        }
    }
    img[a + 9]++;
}

/* src: -1 the outside record, else a byte offset from the record that will be taken (4-aligned) */
static int run_case(u32 seed, u32 w0, u32 w1, u8 cnt, int src) {
    u32 j, a, s = seed * 2654435761u + 7u, want_next, got_next;
    int ok = 1;

    for (j = 0; j < PS1_RAM_SIZE; j += 4) {
        s = s * 1664525u + 1013904223u;
        wr32(ps1ram + j, s);
    }
    wr32(ps1ram + INUSE, w0);
    wr32(ps1ram + INUSE + 4, w1);
    a = (src < 0 || first_free(ps1ram) == 0) ? OUTSIDE : (u32)((s32)first_free(ps1ram) + src);
    ps1ram[a + 9] = cnt;
    memset(g_scratch, 0x5C, PS1_SCRATCH_SIZE);
    memcpy(exp_ram, ps1ram, PS1_RAM_SIZE);
    memcpy(exp_scr, g_scratch, PS1_SCRATCH_SIZE);
    psyq_srand(seed);
    model(exp_ram, a);
    want_next = (u32)psyq_rand();

    psyq_srand(seed);
    st07__Stg_emit_fading_effect((StgFx *)(ps1ram + a));
    got_next = (u32)psyq_rand();

    if (memcmp(ps1ram, exp_ram, PS1_RAM_SIZE) != 0) {
        for (j = 0; j < PS1_RAM_SIZE; j++)
            if (ps1ram[j] != exp_ram[j]) {
                fprintf(stderr, "st07 Stg_emit_fading_effect (seed %u, src %d, cnt 0x%02X): ram 0x%X: got 0x%02X, want 0x%02X\n", seed, src, cnt, j, ps1ram[j],
                        exp_ram[j]);
                break;
            }
        ok = 0;
    }
    if (memcmp(g_scratch, exp_scr, PS1_SCRATCH_SIZE) != 0) {
        fprintf(stderr, "st07 Stg_emit_fading_effect (seed %u): a scratchpad difference\n", seed);
        ok = 0;
    }
    if (got_next != want_next) {
        fprintf(stderr, "st07 Stg_emit_fading_effect (seed %u): the rand stream differs after the call\n", seed);
        ok = 0;
    }
    return ok;
}

void functest_st07_Stg_emit_fading_effect(void) {
    static const u32 words[] = {0, 0xFFFFFFFFu, 0x80000000u, 0x7FFFFFFFu, 0xFFFFFFFEu, 0x55555555u};
    static const u8 cnts[] = {0, 8, 0xF8, 0xFF, 7, 1};
    /* 0: the record itself; +4: a+9 = e+0xD, a+0x1C = e+0x20; -0x14: a+0x20 = e+0xC; -4: a+0x1E = e+0x1A; +8, -8, -0x20, +0x40: other overlaps */
    static const int srcs[] = {-1, 0, 4, -0x14, -4, 8, -8, -0x20, 0x40};
    u8 *old_ram = malloc(PS1_RAM_SIZE);
    u8 old_scr[PS1_SCRATCH_SIZE];
    unsigned i, j, k, n = 0;
    u32 r = 0x3B9F0C21u;

    FT_CHECK(old_ram != NULL);
    if (old_ram == NULL) return;
    memcpy(old_ram, ps1ram, PS1_RAM_SIZE);
    memcpy(old_scr, g_scratch, PS1_SCRATCH_SIZE);
#define NEXT() (r = r * 1664525u + 1013904223u, r >> 4)
    for (i = 0; i < sizeof words / sizeof words[0]; i++)
        for (j = 0; j < sizeof words / sizeof words[0]; j++)
            for (k = 0; k < sizeof srcs / sizeof srcs[0]; k++) {
                FT_CHECK(run_case(NEXT(), words[i], words[j], cnts[(i + j + k) % 6], srcs[k]));
                n++;
            }
    for (i = 0; i < 300; i++) {
        u32 seed = NEXT(), w0 = (NEXT() & 3) == 0 ? 0xFFFFFFFFu : NEXT(), w1 = (NEXT() & 3) == 0 ? 0xFFFFFFFFu : NEXT();
        u8 cnt = (NEXT() & 1) ? (u8)(NEXT() & 0xF8) : (u8)NEXT();

        FT_CHECK(run_case(seed, w0, w1, cnt, srcs[NEXT() % (sizeof srcs / sizeof srcs[0])]));
        n++;
    }
#undef NEXT
    FT_CHECK(n == 6 * 6 * 9 + 300);
    memcpy(ps1ram, old_ram, PS1_RAM_SIZE);
    memcpy(g_scratch, old_scr, PS1_SCRATCH_SIZE);
    free(old_ram);
}
