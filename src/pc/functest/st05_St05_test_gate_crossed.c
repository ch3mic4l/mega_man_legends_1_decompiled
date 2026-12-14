/* DATA-OK: test fixtures, not game data. The hex literals are RAM offsets of the fixture, derived by hand from the asm. */
/* Equivalence test of `St05_test_gate_crossed` of the st05 overlay (src/ovl/st05/text_8012B314.c; the C symbol of the PC build is st05__St05_test_gate_crossed): the asm (372 bytes), step by step:
 *   - i = 0; e = the pointer in the word at 0x801379E4 + (s8)(byte 0xF of the record) * 0x34; the entries are 6 bytes {s16 x; s16 z; u8 sub; u8 flat}; an entry with x == 0 ends the list (the result is 0).
 *   - n = sub + 1. flat == 0: mid = (player.pos.z + player.pos2.z) >> 1 (arithmetic, the player at 0x800B51B0, pos at +0x14, pos2 at +0x2C, the halfwords x, y, z); the band is z - n * 64 <= mid <= z + n * 64;
 *     the two differences are a = x - (u16)pos2.x and b = x - (u16)rec.pos.x (the record's pos at +0x14). flat != 0: the same with the axes swapped (mid from x, band on x, a = z - (u16)pos2.z, b = z - (u16)rec.pos.z).
 *   - Outside the band the loop goes on with i + 1, e + 6. Inside, hit if (s16)a * (s16)b < 0 or (s16)a == 0. A hit with i == (s8)the record's byte 0xC stores i + 1 there and returns 3 if the next entry's x is not 0, else 2;
 *     a hit with any other i returns 1 and stores nothing. The only store of the function is that byte.
 *
 * Expectations. (1) `lits`: lists written by hand. (2) `model()`: the asm on ps1ram; the return value and the whole ram (but for the byte at 0xC of the record) and the scratchpad must stay as the model says.
 * Model-only controls (each must differ from the asm model on at least three cases): the axes of flat swapped, n = sub, the midpoint not halved, the lower band edge dropped, the upper band edge dropped,
 * a == 0 not a hit, a * b <= 0 a hit, the differences not truncated to 16 bits, 2 and 3 swapped, i <= f0C a hit that stores, the store i, the index byte unsigned, the 3/2 test on this entry's x. */
#include "functest.h"

#include "common.h"
#include "memmap.h"
#include "ovl/stgrec.h"
#include "ps1ptr.h"
#include "runtime.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

u8 st05__St05_test_gate_crossed(StgRec *r);

#define O_REC 0x001F0000u /* the record passed in */
#define O_PL 0x000B51B0u  /* the player */
#define O_TBL 0x001379E4u /* the table of list pointers, 0x34-byte steps */
#define O_LIST 0x001E0000u /* where the fixture puts the entry list */

static u8 keep_ram[PS1_RAM_SIZE], exp_ram[PS1_RAM_SIZE], pat_ram[PS1_RAM_SIZE];
static u8 keep_scr[PS1_SCRATCH_SIZE];

static u32 r32(const u8 *ram, u32 o) {
    return (u32)ram[o] | (u32)ram[o + 1] << 8 | (u32)ram[o + 2] << 16 | (u32)ram[o + 3] << 24;
}

static s32 rs16(const u8 *ram, u32 o) {
    return (s16)((u32)ram[o] | (u32)ram[o + 1] << 8);
}

static void w16(u8 *ram, u32 o, u32 v) {
    ram[o] = (u8)v;
    ram[o + 1] = (u8)(v >> 8);
}

static void w32(u8 *ram, u32 o, u32 v) {
    w16(ram, o, v);
    w16(ram, o + 2, v >> 16);
}

/* the asm on pre-call ram: returns the value and sets *store (-1: no store, else the byte stored at 0xC of the record); flaw 0 is the asm, 1.. the model-only controls */
static u32 model(const u8 *ram, unsigned flaw, int *store) {
    s32 idx = flaw == 12 ? (s32)ram[O_REC + 0xF] : (s32)(s8)ram[O_REC + 0xF];
    u32 e = (r32(ram, O_TBL + (u32)idx * 0x34u) & 0x1FFFF0u) & ~1u; /* the mask only keeps a wrong-index control in range */
    s32 f0c = (s8)ram[O_REC + 0xC];
    s32 plx = rs16(ram, O_PL + 0x14), plz = rs16(ram, O_PL + 0x18);
    s32 p2xs = rs16(ram, O_PL + 0x2C), p2zs = rs16(ram, O_PL + 0x30);
    s32 p2x = (u16)p2xs, p2z = (u16)p2zs;
    s32 rx = (u16)rs16(ram, O_REC + 0x14), rz = (u16)rs16(ram, O_REC + 0x18);
    s32 i;

    *store = -1;
    for (i = 0; e < PS1_RAM_SIZE - 16; i++, e += 6) {
        s32 x = rs16(ram, e), z = rs16(ram, e + 2), n = ram[e + 4] + 1, mid, a, b, nx, ret;
        int flat = ram[e + 5] != 0, hit;

        if (x == 0)
            return 0;
        if (flaw == 2)
            n--;
        if (flaw == 1)
            flat = !flat;
        if (!flat) {
            mid = plz + p2zs;
            if (flaw != 3)
                mid >>= 1;
            if (flaw != 4 && z + n * 64 < mid)
                continue;
            if (flaw != 5 && mid < z - n * 64)
                continue;
            a = x - p2x;
            b = x - rx;
        } else {
            mid = plx + p2xs;
            if (flaw != 3)
                mid >>= 1;
            if (flaw != 4 && x + n * 64 < mid)
                continue;
            if (flaw != 5 && mid < x - n * 64)
                continue;
            a = z - p2z;
            b = z - rz;
        }
        if (flaw != 9) {
            a = (s16)a;
            b = (s16)b;
        }
        hit = flaw == 8 ? a * b <= 0 : (a * b < 0 || (flaw != 6 && a == 0));
        if (!hit)
            continue;
        if (!(flaw == 10 ? i <= f0c : i == f0c))
            return 1;
        *store = (u8)(flaw == 11 ? i : i + 1);
        nx = flaw == 13 ? 1 : rs16(ram, e + 6) != 0;
        ret = nx ? 3 : 2;
        if (flaw == 7)
            ret = nx ? 2 : 3;
        return (u32)ret;
    }
    return 0;
}

#define NFLAW 13

static int sf_run(const char *what, unsigned seen[NFLAW + 1]) {
    int ok = 1, st, fs;
    unsigned f;
    u32 want, v;

    memset(g_scratch, 0x6B, PS1_SCRATCH_SIZE);
    memcpy(keep_ram, ps1ram, PS1_RAM_SIZE);
    memcpy(keep_scr, g_scratch, PS1_SCRATCH_SIZE);
    want = model(keep_ram, 0, &st);
    memcpy(exp_ram, keep_ram, PS1_RAM_SIZE);
    if (st >= 0)
        exp_ram[O_REC + 0xC] = (u8)st;
    {
        u8 got = st05__St05_test_gate_crossed((StgRec *)(ps1ram + O_REC));

        if (got != (u8)want) {
            fprintf(stderr, "st05 St05_test_gate_crossed(%s): value %u, model %u\n", what, (unsigned)got, (unsigned)(u8)want);
            ok = 0;
        }
    }
    if (memcmp(exp_ram, ps1ram, PS1_RAM_SIZE) != 0 || memcmp(keep_scr, g_scratch, PS1_SCRATCH_SIZE) != 0) {
        fprintf(stderr, "st05 St05_test_gate_crossed(%s): the store differs from the model\n", what);
        ok = 0;
    }
    if (seen)
        for (f = 1; f <= NFLAW; f++) {
            v = model(keep_ram, f, &fs);
            if (v != want || fs != st)
                seen[f]++;
        }
    return ok;
}

/* one case: the list (x z sub flat quadruples, ended by x == 0 here), the player's and the record's halfwords, the record's byte 0xC, the index byte */
static void set_case(u8 *ram, int idx, int f0c, const s16 *ent, int n_ent, const s16 pl[4], const s16 rp[2]) {
    int k;
    u32 row;

    ram[O_REC + 0xF] = (u8)idx;
    ram[O_REC + 0xC] = (u8)f0c;
    row = O_TBL + (u32)(s8)idx * 0x34u;
    w32(ram, row, (1u << 31) | O_LIST);
    for (k = 0; k < n_ent; k++) {
        w16(ram, O_LIST + (u32)k * 6, (u32)ent[k * 4]);
        w16(ram, O_LIST + (u32)k * 6 + 2, (u32)ent[k * 4 + 1]);
        ram[O_LIST + (u32)k * 6 + 4] = (u8)ent[k * 4 + 2];
        ram[O_LIST + (u32)k * 6 + 5] = (u8)ent[k * 4 + 3];
    }
    w16(ram, O_LIST + (u32)n_ent * 6, 0); /* the terminator */
    w16(ram, O_PL + 0x14, (u32)pl[0]);
    w16(ram, O_PL + 0x18, (u32)pl[1]);
    w16(ram, O_PL + 0x2C, (u32)pl[2]);
    w16(ram, O_PL + 0x30, (u32)pl[3]);
    w16(ram, O_REC + 0x14, (u32)rp[0]);
    w16(ram, O_REC + 0x18, (u32)rp[1]);
}

void functest_st05_St05_test_gate_crossed(void) {
    u8 *old_ram = malloc(PS1_RAM_SIZE);
    u8 old_scr[PS1_SCRATCH_SIZE];
    unsigned i, f, seen[NFLAW + 1] = {0};
    u32 k, s = 0x1D3C6A95u;

    FT_CHECK(old_ram != NULL);
    memcpy(old_ram, ps1ram, PS1_RAM_SIZE);
    memcpy(old_scr, g_scratch, PS1_SCRATCH_SIZE);
#define NEXT() (s ^= s << 13, s ^= s >> 17, s ^= s << 5, s)
    for (k = 0; k < PS1_RAM_SIZE; k++)
        pat_ram[k] = (u8)NEXT();
    {
        /* by hand: x z sub flat; player pos.x pos.z pos2.x pos2.z; the record's x z */
        static const s16 e0[] = {100, 50, 1, 0, 300, 0, 0, 0};
        static const s16 p0[] = {0, 40, 0, 60}, r0[] = {90, 0};   /* flat 0: mid 50, band 50 +- 128, a = 100 - 0, b = 100 - 90: no sign change */
        static const s16 p1[] = {0, 40, 150, 60}, r1[] = {90, 0}; /* a = 100 - 150 = -50, b = 10: a hit */
        static const s16 p2[] = {0, 40, 100, 60};                 /* a == 0: a hit */
        static const s16 p3[] = {0, 500, 0, 600};                 /* mid 550: outside the band */
        static const s16 e1[] = {20, 30, 0, 1, -40, 70, 2, 1, 5, 5, 0, 0};
        static const s16 p4[] = {-10, 0, 0, 0}, r4[] = {50, 20}; /* flat 1: mid -5, band on x 20 +- 64; a = 30 - 0, b = 30 - 20 */
        static const s16 p5[] = {-10, 0, 0, 40}, r5[] = {50, 20};
        static const s16 p6[] = {-10, 0, 0, 20}, r6[] = {50, 60}; /* a = 10, b = -30: a hit */
        /* Widest band. At its upper edge X wraps from -32768 to 32767, at its lower edge Z does the reverse. */
        static const s16 ex[] = {-32768, 0, 255, 0}, px[] = {0, 16384, 0, 16384}, rx[] = {1, 0};
        static const s16 ez[] = {1, -32768, 255, 1}, pz[] = {-16383, 0, -16383, 1}, rz[] = {0, 0};
        static const s16 pastX[] = {0, 16385, 0, 16385}, pastZ[] = {-16384, 0, -16384, 1};
        static const s16 fromMin[] = {0, 0, -32768, 0}, fromMax[] = {0, 0, 32767, 0};

        memcpy(ps1ram, pat_ram, PS1_RAM_SIZE);
        set_case(ps1ram, 0, 0, e0, 2, p0, r0);
        FT_CHECK(sf_run("lit 0", NULL));
        memcpy(ps1ram, pat_ram, PS1_RAM_SIZE);
        set_case(ps1ram, 0, 0, e0, 2, p1, r1);
        FT_CHECK(sf_run("lit 1", NULL));
        memcpy(ps1ram, pat_ram, PS1_RAM_SIZE);
        set_case(ps1ram, 1, 3, e0, 2, p2, r0);
        FT_CHECK(sf_run("lit 2", NULL));
        memcpy(ps1ram, pat_ram, PS1_RAM_SIZE);
        set_case(ps1ram, 0xFF, 0, e0, 1, p3, r0);
        FT_CHECK(sf_run("lit 3", NULL));
        memcpy(ps1ram, pat_ram, PS1_RAM_SIZE);
        set_case(ps1ram, 2, 0, e1, 3, p4, r4);
        FT_CHECK(sf_run("lit 4", NULL));
        memcpy(ps1ram, pat_ram, PS1_RAM_SIZE);
        set_case(ps1ram, 0x80, 1, e1, 3, p5, r5);
        FT_CHECK(sf_run("lit 5", NULL));
        memcpy(ps1ram, pat_ram, PS1_RAM_SIZE);
        set_case(ps1ram, 0x7F, 1, e1, 3, p6, r6);
        FT_CHECK(sf_run("lit 6", NULL));
        memcpy(ps1ram, pat_ram, PS1_RAM_SIZE);
        set_case(ps1ram, 0, 0, ex, 1, px, rx);
        FT_CHECK(sf_run("X upper edge", NULL));
        memcpy(ps1ram, pat_ram, PS1_RAM_SIZE);
        set_case(ps1ram, 0, 0, ez, 1, pz, rz);
        FT_CHECK(sf_run("Z lower edge", NULL));
        memcpy(ps1ram, pat_ram, PS1_RAM_SIZE);
        set_case(ps1ram, 0, 0, ex, 1, pastX, rx);
        FT_CHECK(sf_run("above upper edge", NULL));
        memcpy(ps1ram, pat_ram, PS1_RAM_SIZE);
        set_case(ps1ram, 0, 0, ez, 1, pastZ, rz);
        FT_CHECK(sf_run("below lower edge", NULL));
        memcpy(ps1ram, pat_ram, PS1_RAM_SIZE);
        set_case(ps1ram, 0, 0, ex, 1, fromMin, rx);
        FT_CHECK(sf_run("previous X minimum", NULL));
        memcpy(ps1ram, pat_ram, PS1_RAM_SIZE);
        set_case(ps1ram, 0, 0, ex, 1, fromMax, rz);
        FT_CHECK(sf_run("previous X maximum", NULL));
    }
    for (i = 0; i < 800; i++) {
        char name[32];
        int idx, f0c, n_ent, j;
        s16 ent[5 * 4], pl[4], rp[2];
        int wide = NEXT() % 8u == 0; /* some cases with coordinates over the whole 16 bits */

        for (k = 0; k < 0x1000; k++)
            pat_ram[O_TBL - 0x800 + k] = (u8)NEXT();
        memcpy(ps1ram, pat_ram, PS1_RAM_SIZE);
        idx = (int)(NEXT() % 256u);
        f0c = (int)(NEXT() % 6u) - 1;
        n_ent = 1 + (int)(NEXT() % 4u);
        for (j = 0; j < n_ent; j++) {
            s32 x = (s32)(NEXT() % 601u) - 300;

            ent[j * 4] = (s16)(x == 0 ? 7 : x);
            ent[j * 4 + 1] = (s16)((s32)(NEXT() % 601u) - 300);
            ent[j * 4 + 2] = (s16)(NEXT() % 4u);
            ent[j * 4 + 3] = (s16)(NEXT() % 2u);
        }
        for (j = 0; j < 4; j++)
            pl[j] = wide ? (s16)NEXT() : (s16)((s32)(NEXT() % 601u) - 300);
        rp[0] = wide ? (s16)NEXT() : (s16)((s32)(NEXT() % 601u) - 300);
        rp[1] = wide ? (s16)NEXT() : (s16)((s32)(NEXT() % 601u) - 300);
        /* now and then the second difference or the first ends at 0 */
        if (NEXT() % 6u == 0)
            pl[2] = ent[0];
        if (NEXT() % 6u == 0)
            rp[0] = ent[0];
        if (NEXT() % 6u == 0)
            rp[1] = ent[0];
        set_case(ps1ram, idx, f0c, ent, n_ent, pl, rp);
        snprintf(name, sizeof name, "random %u", i);
        FT_CHECK(sf_run(name, seen));
    }
#undef NEXT
    for (f = 1; f <= NFLAW; f++) {
        if (seen[f] < 3)
            fprintf(stderr, "st05 St05_test_gate_crossed: the model-only control %u differs from the asm on %u cases\n", f, seen[f]);
        FT_CHECK(seen[f] >= 3);
    }
    memcpy(ps1ram, old_ram, PS1_RAM_SIZE);
    memcpy(g_scratch, old_scr, PS1_SCRATCH_SIZE);
    FT_CHECK(memcmp(ps1ram, old_ram, PS1_RAM_SIZE) == 0);
    FT_CHECK(memcmp(g_scratch, old_scr, PS1_SCRATCH_SIZE) == 0);
    free(old_ram);
}
