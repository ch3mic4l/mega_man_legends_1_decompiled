/* DATA-OK: test fixtures, not game data. The hex literals are RAM offsets and values read by hand from the asm. */
/* Equivalence test of the FUNCTIONAL `func_80101A40(rec)` of the st18 overlay (src/ovl/st18/text.c; the C symbol of the PC build is st18__func_80101A40). The asm:
 *   s = byte +0xA; s == 1: word +0x20 += 0xFFFF0000; s == 2: word +0x20 += 0xFFFE0000; s == 0: x = (s16)+0x1E, byte +0xA = s + 1, triple {x, 0, (s16)+0x26} on the stack,
 *   StgFx_spawn_type_0E(triple, 0x1F4, 0); any other s: nothing.
 * StgFx_spawn_type_0E is MATCHING C of the same unit (no --wrap reaches it), so its allocator func_80031618 is the boundary: wraps.c sends it to
 * ft_hook_debris (FTG_31618), a recording double that logs the byte +0xA seen at the call and returns a ps1ram record or NULL. The spawn on that record: byte +0 = 1,
 * +2 = 0xE, halfwords +0x1C = x, +0x1E = 0, byte +0xC = 0, +3 = 0, byte +6 |= 0x20, halfword +0x28 = 0x1F4, halfword +0x20 = z.
 * Expectations: `model()` replays the asm on a copy of ps1ram; the whole image and the call log must equal the C's. Model-only controls (each must differ from the asm on at
 * least three cases): the state not stepped, the state stepped after the call, x from +0x1C, the middle entry from +0x20, z from +0x24, the radius 0x1F3, case 1 by
 * 0xFFFE0000, case 2 by 0xFFFF0000, case 3 taken as case 2, bit 0x20 not set. */
#include "functest.h"
#include "wraps.h"

#include "common.h"
#include "memmap.h"
#include "ps1ptr.h"
#include "runtime.h"

#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#include "ovl/stgrec.h"
void st18__func_80101A40(StgRec *rec);

#define REC 0x001F0000u
#define FX 0x001F0200u
#define NFLAW 11
#define NCASE 3000

typedef struct {
    int n;
    long long b;
} Log;

static Log got;
static int fx_null;

static u32 rd16(const u8 *p) {
    return (u32)p[0] | (u32)p[1] << 8;
}

static u32 rd32(const u8 *p) {
    return (u32)p[0] | (u32)p[1] << 8 | (u32)p[2] << 16 | (u32)p[3] << 24;
}

static void wr16(u8 *p, u32 v) {
    p[0] = (u8)v;
    p[1] = (u8)(v >> 8);
}

static void wr32(u8 *p, u32 v) {
    p[0] = (u8)v;
    p[1] = (u8)(v >> 8);
    p[2] = (u8)(v >> 16);
    p[3] = (u8)(v >> 24);
}

static long long debris(int kind, long long a, long long b, long long c) {
    (void)a;
    (void)b;
    (void)c;
    if (kind != FTG_31618) {
        got.n += 100; /* no other callee */
        return 0;
    }
    got.n++;
    got.b = ps1ram[REC + 0xA];
    return fx_null ? 0 : (long long)(intptr_t)(ps1ram + FX);
}

/* the asm on the image `ram`, flaw 0 = the asm */
static void model(u8 *ram, int flaw, Log *lg) {
    u32 s = ram[REC + 0xA];

    lg->n = 0;
    lg->b = 0;
    if (s == 1) {
        wr32(ram + REC + 0x20, rd32(ram + REC + 0x20) + (flaw == 7 ? 0xFFFE0000u : 0xFFFF0000u));
    } else if (s == 2 || (flaw == 9 && s == 3)) {
        wr32(ram + REC + 0x20, rd32(ram + REC + 0x20) + (flaw == 8 ? 0xFFFF0000u : 0xFFFE0000u));
    } else if (s == 0) {
        u32 x = rd16(ram + REC + (flaw == 3 ? 0x1C : 0x1E));
        u32 mid = flaw == 4 ? rd16(ram + REC + 0x20) : 0;
        u32 z;

        if (flaw != 1 && flaw != 2)
            ram[REC + 0xA] = (u8)(s + 1);
        z = rd16(ram + REC + (flaw == 5 ? 0x24 : 0x26));
        lg->n = 1;
        lg->b = ram[REC + 0xA];
        if (flaw == 2)
            ram[REC + 0xA] = (u8)(s + 1);
        if (!fx_null) {
            ram[FX + 0] = 1;
            ram[FX + 2] = 0xE;
            wr16(ram + FX + 0x1C, x);
            wr16(ram + FX + 0x1E, mid);
            ram[FX + 0xC] = 0;
            ram[FX + 3] = 0;
            if (flaw != 10)
                ram[FX + 6] |= 0x20;
            wr16(ram + FX + 0x28, flaw == 6 ? 0x1F3 : 0x1F4);
            wr16(ram + FX + 0x20, z);
        }
    }
}

static int same(const Log *x, const Log *y) {
    return x->n == y->n && x->b == y->b;
}

void functest_st18_func_80101A40(void) {
    u8 *saved = malloc(PS1_RAM_SIZE), *exp = malloc(PS1_RAM_SIZE), *fl = malloc(PS1_RAM_SIZE);
    u32 s = 0x101A40u;
    int diff[NFLAW] = {0};
    int c, f, k, paths[5] = {0};

    FT_CHECK(saved != NULL && exp != NULL && fl != NULL);
    if (saved == NULL || exp == NULL || fl == NULL) {
        free(saved);
        free(exp);
        free(fl);
        return;
    }
    memcpy(saved, ps1ram, PS1_RAM_SIZE);
    for (c = 0; c < NCASE; c++) {
        static const u8 states[] = {0, 0, 0, 0, 1, 1, 2, 2, 3, 3, 4, 0x80, 0xFF};
        Log ml, fml;
        u32 st;

        for (k = 0; k < 0x30; k++) {
            s = s * 1664525u + 1013904223u;
            ps1ram[REC + (u32)k] = (u8)(s >> 16);
            s = s * 1664525u + 1013904223u;
            ps1ram[FX + (u32)k] = (u8)(s >> 16) & 0xDF; /* bit 0x20 of +6 clear, so a skipped set shows */
        }
        s = s * 1664525u + 1013904223u;
        st = states[(s >> 8) % sizeof states];
        ps1ram[REC + 0xA] = (u8)st;
        fx_null = ((s >> 20) & 3) == 0;

        memcpy(exp, ps1ram, PS1_RAM_SIZE);
        model(exp, 0, &ml);
        for (f = 1; f < NFLAW; f++) {
            memcpy(fl, ps1ram, PS1_RAM_SIZE);
            model(fl, f, &fml);
            if (!same(&ml, &fml) || memcmp(fl, exp, PS1_RAM_SIZE) != 0)
                diff[f]++;
        }
        paths[st == 0 ? (fx_null ? 1 : 0) : st == 1 ? 2 : st == 2 ? 3 : 4]++;

        memset(&got, 0, sizeof got);
        ft_hook_debris = debris;
        st18__func_80101A40((StgRec *)(ps1ram + REC));
        ft_hook_debris = NULL;
        FT_CHECK(same(&got, &ml));
        FT_CHECK(memcmp(ps1ram, exp, PS1_RAM_SIZE) == 0);
        memcpy(ps1ram, saved, PS1_RAM_SIZE);
    }
    for (f = 1; f < NFLAW; f++)
        FT_CHECK(diff[f] >= 3);
    for (k = 0; k < 5; k++)
        FT_CHECK(paths[k] >= 100);
    memcpy(ps1ram, saved, PS1_RAM_SIZE);
    free(saved);
    free(exp);
    free(fl);
}
