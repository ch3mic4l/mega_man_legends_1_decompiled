/* DATA-OK: test fixtures, not game data. The hex literals are record offsets and bit masks read off the asm; the rand words and positions are made up. */
/* Equivalence test of the FUNCTIONAL `St17_emit_sparks_negative_z` of the st17 overlay (src/ovl/st17/point_actors_shots.c; the C symbol of the PC build is st17__St17_emit_sparks_negative_z). The expectation comes from the original
 * asm, read instruction by instruction: when the byte +0xE, taken as signed, is a multiple of 5, Pool_take_small_effect() is asked for a record; a non-NULL one gets byte +0 = 5, +2 = 0x80, +3 = 0x41, +0xD = 2,
 * the 8 bytes at the address held in the word at +0x44 copied to its +0x38, then one rand() word r: s = r << 16 (the high half is dropped); x (+0x38) gets (s >> 18) & 0x1FF, negated unless bit 0 of r;
 * y (+0x3A) gets (s >> 22) & 0x1FF, negated unless bit 4 of r; z (+0x3C) gets the byte (s >> 24) less 0x280, all three as halfword adds. Always then the byte +0xE is incremented and, when it reads 0x33
 * as signed, Pool_release_small_effect(record) is called (recorded through ft_hook_pool). rand() is a scripted queue (FTG_RAND), the pool allocator is steered to a fake record (ft_hook_debris). */
#include "functest.h"
#include "wraps.h"

#include "common.h"
#include "memmap.h"
#include "ovl/stgrec.h"
#include "ps1ptr.h"
#include "runtime.h"

#include <stdint.h>
#include <string.h>

void st17__St17_emit_sparks_negative_z(StgFx *r);

#define REC 0x00140000u /* the handler's own record */
#define NEW 0x00150000u /* the fake pool record */
#define SRC 0x00160000u /* the StgPos the word at +0x44 points to */
#define WIN 0x100u

static u32 n_rand, n_pool, n_free;
static u32 rnd;
static intptr_t free_arg;
static int pool_ok;

static long long gen(int kind, long long a, long long b, long long c) {
    (void)a;
    (void)b;
    (void)c;
    if (kind == FTG_RAND) {
        n_rand++;
        return (long long)(s32)rnd;
    }
    return 0;
}

static long long pool(int kind, long long a, long long b, long long c) {
    (void)a;
    (void)b;
    (void)c;
    if (kind == FTG_31618) {
        n_pool++;
        return pool_ok ? (long long)(intptr_t)(ps1ram + NEW) : 0;
    }
    return 0;
}

static void hook_pool(int kind, long long a) {
    if (kind == FTP_1988) {
        n_free++;
        free_arg = (intptr_t)a;
    }
}

static u16 rd16(u32 off) {
    u16 v;

    memcpy(&v, ps1ram + off, 2);
    return v;
}
static void wr16(u32 off, u16 v) {
    memcpy(ps1ram + off, &v, 2);
}
static void wr32(u32 off, u32 v) {
    memcpy(ps1ram + off, &v, 4);
}

void functest_st17_St17_emit_sparks_negative_z(void) {
    /* f0E: multiples of 5 as signed (0, 5, 50 = the last before the free, 0xFB = -5), others, and the one before 0x33 / the one after it */
    static const u8 F0E[] = {0, 5, 1, 4, 0x32, 0x31, 0x33, 0xFB, 0xFF, 0x80, 0x7F};
    static const u32 RW[] = {0x00000000u, 0x00000001u, 0x00000010u, 0x00000011u, 0x0000FFFFu, 0x00008000u, 0x00008011u, 0xABCD1234u, 0xFFFF0000u, 0x12347FFEu, 0x00000100u, 0x0000FF01u, 0x000001FCu, 0x00007FC1u};
    static const u16 SX[] = {0, 0x7FF0, 0xFF00, 5};
    static u8 keep_rec[WIN], keep_new[WIN], keep_src[WIN];
    u32 fi, ri, si, pk, k, seed;

    memcpy(keep_rec, ps1ram + REC, sizeof(keep_rec));
    memcpy(keep_new, ps1ram + NEW, sizeof(keep_new));
    memcpy(keep_src, ps1ram + SRC, sizeof(keep_src));
    ft_gen_hook = gen;
    ft_hook_debris = pool;
    ft_hook_pool = hook_pool;
    seed = 0x2545F491u;
    for (fi = 0; fi < sizeof(F0E); fi++) {
        for (ri = 0; ri < sizeof(RW) / sizeof(RW[0]) + 24; ri++) {
            for (si = 0; si < sizeof(SX) / sizeof(SX[0]); si++) {
                for (pk = 0; pk < 2; pk++) {
                    s8 sf = (s8)F0E[fi];
                    int gate = sf % 5 == 0;
                    u32 r;
                    u16 sx, sy, sz, ex, ey, ez;
                    s32 dx, dy;
                    u8 want_f0E = (u8)(F0E[fi] + 1);

                    if (ri < sizeof(RW) / sizeof(RW[0])) {
                        r = RW[ri];
                    } else {
                        seed = seed * 1664525u + 1013904223u;
                        r = seed;
                    }
                    rnd = r;
                    pool_ok = (int)pk;
                    sx = SX[si];
                    sy = (u16)(SX[si] ^ 0x1234);
                    sz = (u16)(SX[(si + 1) & 3] + 7);
                    memset(ps1ram + REC, 0xA5, WIN);
                    memset(ps1ram + NEW, 0xCD, WIN);
                    memset(ps1ram + SRC, 0x5C, WIN);
                    ps1ram[REC + 0xE] = F0E[fi];
                    wr32(REC + 0x44, PS1_KSEG0_BASE + SRC);
                    wr16(SRC, sx);
                    wr16(SRC + 2, sy);
                    wr16(SRC + 4, sz);
                    wr16(SRC + 6, 0x7E7E);
                    n_rand = n_pool = n_free = 0;
                    free_arg = 0;
                    st17__St17_emit_sparks_negative_z((StgFx *)(ps1ram + REC));

                    dx = ((s16)r >> 2) & 0x1FF;
                    if (!(r & 1)) {
                        dx = -dx;
                    }
                    dy = ((s16)r >> 6) & 0x1FF;
                    if (!((r >> 4) & 1)) {
                        dy = -dy;
                    }
                    ex = (u16)(sx + dx);
                    ey = (u16)(sy + dy);
                    ez = (u16)(sz - 0x280 + ((r >> 8) & 0xFF));

                    FT_CHECK(n_pool == (u32)gate);
                    FT_CHECK(n_rand == (u32)(gate && pk));
                    FT_CHECK(ps1ram[REC + 0xE] == want_f0E);
                    FT_CHECK(n_free == (u32)((s8)want_f0E == 0x33));
                    if (n_free) {
                        FT_CHECK(free_arg == (intptr_t)(ps1ram + REC));
                    }
                    if (gate && pk) {
                        FT_CHECK(ps1ram[NEW] == 5 && ps1ram[NEW + 2] == 0x80 && ps1ram[NEW + 3] == 0x41 && ps1ram[NEW + 0xD] == 2);
                        FT_CHECK(rd16(NEW + 0x38) == ex && rd16(NEW + 0x3A) == ey && rd16(NEW + 0x3C) == ez);
                        FT_CHECK(rd16(NEW + 0x3E) == 0x7E7E);
                    } else {
                        FT_CHECK(ps1ram[NEW] == 0xCD && rd16(NEW + 0x38) == 0xCDCD && rd16(NEW + 0x3A) == 0xCDCD && rd16(NEW + 0x3C) == 0xCDCD);
                    }
                    /* everything else of the new record, the source and the handler's record stays as it was */
                    for (k = 0; k < WIN; k++) {
                        int written = gate && pk && (k == 0 || k == 2 || k == 3 || k == 0xD || (k >= 0x38 && k < 0x40));

                        FT_CHECK(written || ps1ram[NEW + k] == 0xCD);
                        FT_CHECK(k < 8 || ps1ram[SRC + k] == 0x5C);
                        FT_CHECK(k == 0xE || (k >= 0x44 && k < 0x48) || ps1ram[REC + k] == 0xA5);
                    }
                    FT_CHECK(rd16(SRC) == sx && rd16(SRC + 2) == sy && rd16(SRC + 4) == sz);
                }
            }
        }
    }
    ft_hook_pool = NULL;
    ft_hook_debris = NULL;
    ft_gen_hook = NULL;
    memcpy(ps1ram + REC, keep_rec, sizeof(keep_rec));
    memcpy(ps1ram + NEW, keep_new, sizeof(keep_new));
    memcpy(ps1ram + SRC, keep_src, sizeof(keep_src));
}
