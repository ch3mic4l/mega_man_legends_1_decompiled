/* DATA-OK: test fixtures, not game data. The hex literals are RAM offsets, constants and pool geometry read from the asm and from func_80036294. */
/* Equivalence test of the FUNCTIONAL `func_80129BD8(rec)` of the st1a overlay (src/ovl/st1a/text_80127AE4.c; the C symbol of the PC build is st1a__func_80129BD8): it places an effect
 * record at the near object whose id is the signed byte f0C (func_80036294, run for real; ids 0x80..0xBF reach the 0x48-byte pool D_800A3B40) and aims it at the camera words
 * D_800A39F0, D_800A39F4, D_800A39F8 (halfwords kept): f1C f1E f20 = the object's position f38, ang = ratan2(cam x - f1C, cam z - f20) & 0xFFF (the real rsin/rcos/ratan2),
 * f1C += rsin(ang) * 0x3C >> 12, f1E -= 0xE6, f20 += rcos(ang) * 0x3C >> 12, f22 f23 = D_80138D5C / D_80138D5D at f0F * 2 (f0F signed), f18 = 0x2E000000 | b << 19 | b << 11 |
 * b << 3 with b = f0B. The model is the asm written out; the whole of ps1ram and the scratchpad must equal the C's afterwards. Model-only controls (each must differ on at least
 * three cases): scale 0x3B, drop 0xE5, sin and cos swapped, ratan2 arguments swapped, f0F read unsigned, mask 0x7FF, the camera z for y, f18 with b << 18, constant 0x2E000001, b * 4 for the
 * last term, f22 and f23 swapped, the table index f0F instead of f0F * 2, f23 left alone, the object's slot taken from f0B. */
#include "functest.h"

#include "common.h"
#include "memmap.h"
#include "ps1ptr.h"
#include "runtime.h"
#include "psyq/libgte.h"

#include <stdint.h>
#include <stdlib.h>
#include <string.h>

void st1a__func_80129BD8(void *rec);

#define REC 0x001F0000u  /* the effect record */
#define POOL 0x000A3B40u /* D_800A3B40: 0x48-byte slots, id & 0x3F */
#define CAM 0x000A39F0u  /* the camera words D_800A39F0, F4, F8 */
#define TAB 0x00138D5Cu  /* D_80138D5C (D_80138D5D is the next byte) */
#define SINTAB 0x00092348u /* D_80092348: the quarter-wave table that the PC's rsin / rcos read from ps1ram (empty in the test image) */
#define NFLAW 14
#define NCASE 300

static u16 g16(const u8 *p, u32 off) {
    u16 v;

    memcpy(&v, p + off, 2);
    return v;
}
static void p16(u8 *p, u32 off, u32 v) {
    u16 h = (u16)v;

    memcpy(p + off, &h, 2);
}
static u32 g32(const u8 *p, u32 off) {
    u32 v;

    memcpy(&v, p + off, 4);
    return v;
}
static void p32(u8 *p, u32 off, u32 v) { memcpy(p + off, &v, 4); }

/* the asm written out; flaw 0 = the asm */
static void model(u8 *ram, int flaw) {
    u32 id = (u32)(s32)(s8)ram[REC + 0x0C] & 0xFFu;
    u32 obj = POOL + (id & 0x3Fu) * 0x48u;
    s32 x = (s16)g16(ram, obj + 0x38), y = (s16)g16(ram, obj + 0x3A), z = (s16)g16(ram, obj + 0x3C);
    s32 ex = (s16)g32(ram, CAM), ey = (s16)g32(ram, CAM + 4), ez = (s16)g32(ram, CAM + 8);
    s32 ang, dx, dz, idx, b;

    if (flaw == 14) {
        obj = POOL + (ram[REC + 0x0B] & 0x3Fu) * 0x48u;
        x = (s16)g16(ram, obj + 0x38);
        y = (s16)g16(ram, obj + 0x3A);
        z = (s16)g16(ram, obj + 0x3C);
    }
    if (flaw == 7) {
        ez = ey;
    }
    dx = ex - x;
    dz = ez - z;
    ang = flaw == 4 ? ratan2(dz, dx) : ratan2(dx, dz);
    ang &= flaw == 6 ? 0x7FF : 0xFFF;
    {
        s32 sn = rsin(ang), cs = rcos(ang), sc = flaw == 1 ? 0x3B : 0x3C;

        if (flaw == 3) {
            s32 t = sn;

            sn = cs;
            cs = t;
        }
        p16(ram, REC + 0x1C, (u32)(x + ((sn * sc) >> 12)));
        p16(ram, REC + 0x1E, (u32)(y - (flaw == 2 ? 0xE5 : 0xE6)));
        p16(ram, REC + 0x20, (u32)(z + ((cs * sc) >> 12)));
    }
    idx = (flaw == 5 ? (s32)ram[REC + 0x0F] : (s32)(s8)ram[REC + 0x0F]) * (flaw == 12 ? 1 : 2);
    b = ram[REC + 0x0B];
    {
        u32 w = (flaw == 8 ? 0x2E000001u : 0x2E000000u) | ((u32)b << (flaw == 9 ? 18 : 19)) | ((u32)b << 11) | ((u32)b * (flaw == 10 ? 4u : 8u));

        p32(ram, REC + 0x18, w);
    }
    ram[REC + 0x22] = ram[TAB + (u32)idx + (flaw == 11 ? 1u : 0u)];
    if (flaw != 13) {
        ram[REC + 0x23] = ram[TAB + (u32)idx + (flaw == 11 ? 0u : 1u)];
    }
}

void functest_st1a_func_80129BD8(void) {
    u8 *saved = malloc(PS1_RAM_SIZE), *base = malloc(PS1_RAM_SIZE), *exp = malloc(PS1_RAM_SIZE);
    u8 saved_scr[PS1_SCRATCH_SIZE], base_scr[PS1_SCRATCH_SIZE], exp_scr[PS1_SCRATCH_SIZE];
    u32 s = 0x129BD8u;
    int diff[NFLAW + 1] = {0};
    int c, f, k;

    FT_CHECK(saved != NULL && base != NULL && exp != NULL);
    if (saved == NULL || base == NULL || exp == NULL) {
        free(saved);
        free(base);
        free(exp);
        return;
    }
    memcpy(saved, ps1ram, PS1_RAM_SIZE);
    memcpy(saved_scr, g_scratch, PS1_SCRATCH_SIZE);
    for (k = 0; k < 1025; k++) { /* a synthetic monotonic table: rsin(0x400) = 4096 */
        p16(saved, SINTAB + 2u * (u32)k, (u32)(4 * k));
    }

    for (c = 0; c < NCASE; c++) {
        memcpy(ps1ram, saved, PS1_RAM_SIZE);
        memcpy(g_scratch, saved_scr, PS1_SCRATCH_SIZE);
        for (k = 0; k < 0x1200; k += 4) { /* noise over the pool (positions in particular) */
            s = s * 1664525u + 1013904223u;
            p32(ps1ram, POOL + (u32)k, s);
        }
        for (k = 0; k < 0x200; k += 4) { /* and the two tables around D_80138D5C */
            s = s * 1664525u + 1013904223u;
            p32(ps1ram, TAB - 0x100 + (u32)k, s);
        }
        for (k = 0; k < 0x60; k += 4) { /* and the record */
            s = s * 1664525u + 1013904223u;
            p32(ps1ram, REC + (u32)k, s);
        }
        for (k = 0; k < 12; k += 4) { /* and the camera words */
            s = s * 1664525u + 1013904223u;
            p32(ps1ram, CAM + (u32)k, s);
        }
        s = s * 1664525u + 1013904223u;
        ps1ram[REC + 0x0C] = (u8)(0x80u + ((s >> 8) & 0x3Fu)); /* ids 0x80..0xBF: class 0x80 (0xA0..0xBF also give 0x80) */
        if (c < 3) {
            ps1ram[REC + 0x0B] = (u8)(c * 0x7F); /* 0, 0x7F, 0xFE */
        }
        if (c % 5 == 0) { /* small camera offsets: the angle takes every quadrant */
            p16(ps1ram, POOL + (ps1ram[REC + 0x0C] & 0x3Fu) * 0x48u + 0x38, 100);
            p16(ps1ram, POOL + (ps1ram[REC + 0x0C] & 0x3Fu) * 0x48u + 0x3C, 100);
            p32(ps1ram, CAM, 100u + (s >> 20) % 400u - 200u);
            p32(ps1ram, CAM + 8, 100u + (s >> 12) % 400u - 200u);
        }
        memcpy(base, ps1ram, PS1_RAM_SIZE);
        memcpy(base_scr, g_scratch, PS1_SCRATCH_SIZE);

        st1a__func_80129BD8(ps1ram + REC);
        memcpy(exp, ps1ram, PS1_RAM_SIZE); /* the C's result */
        memcpy(exp_scr, g_scratch, PS1_SCRATCH_SIZE);

        memcpy(ps1ram, base, PS1_RAM_SIZE);
        memcpy(g_scratch, base_scr, PS1_SCRATCH_SIZE);
        model(ps1ram, 0);
        FT_CHECK(memcmp(ps1ram, exp, PS1_RAM_SIZE) == 0);
        FT_CHECK(memcmp(g_scratch, exp_scr, PS1_SCRATCH_SIZE) == 0);

        for (f = 1; f <= NFLAW; f++) {
            memcpy(ps1ram, base, PS1_RAM_SIZE);
            memcpy(g_scratch, base_scr, PS1_SCRATCH_SIZE);
            model(ps1ram, f);
            if (memcmp(ps1ram, exp, PS1_RAM_SIZE) != 0 || memcmp(g_scratch, exp_scr, PS1_SCRATCH_SIZE) != 0) {
                diff[f]++;
            }
        }
    }
    for (f = 1; f <= NFLAW; f++) {
        FT_CHECK(diff[f] >= 3);
    }
    memcpy(ps1ram, saved, PS1_RAM_SIZE);
    memcpy(g_scratch, saved_scr, PS1_SCRATCH_SIZE);
    free(saved);
    free(base);
    free(exp);
}
