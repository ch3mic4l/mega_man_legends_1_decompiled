/* DATA-OK: synthetic bytes only. PS1-layout record images.
 * m7-d16classe1 r1 (from m7-d16sweep8 r1; the form is the user 2026-11-24 ruling): the halfword adds over two byte-field pairs
 * (the E class: STG_SET_BYTE_PAIR_HALF with the value read by STG_GET_BYTE_PAIR_HALF, the 11-10 computed-pair and read macros).
 * ASM, on the record r (r+N the byte offset N), per pair:
 * lhu the halfword r+K, addiu the constant, sh it back to r+K (the carry from the low byte into the high byte kept, the sum
 * wrapping at 16 bits). A file defines PA_SYM (the function), PA_ENTRY (the test), PA_N (1 or 2 pairs) and PA_K0/PA_V0
 * (and PA_K1/PA_V1 for two pairs): the pair offsets and the constants, then includes this header.
 * Each case compares the record's first PA_WIN bytes with the model. Negative controls (each counted, each must be hit): a
 * model that adds to the low byte only (no carry into the high byte), one that writes only the high byte, and one that
 * spills into the byte after the pair must each differ from the C's image. */
#include "functest.h"
#include "runtime.h"
#include "ovl/stgrec.h"
#include <string.h>

void PA_SYM(StgRec *);

#define PA_REC 0x140000u
#define PA_WIN 0x40u

static u16 pa_rd16(const u8 *p, unsigned o) { return (u16)((u32)p[o] | (u32)p[o + 1] << 8); }
static void pa_wr16(u8 *p, unsigned o, u16 v) { p[o] = (u8)v; p[o + 1] = (u8)(v >> 8); }

void PA_ENTRY(void) {
    static const unsigned koff[2] = {PA_K0,
#if PA_N > 1
        PA_K1
#else
        PA_K0
#endif
    };
    static const u16 kadd[2] = {PA_V0,
#if PA_N > 1
        PA_V1
#else
        PA_V0
#endif
    };
    static const u16 halves[] = {0, 1, 0x00E7, 0x00E8, 0x00FF, 0x0100, 0x7FFF, 0x7FE8, 0x8000, 0xFFE8, 0xFFEF, 0xFFFF, 0x1234, 0xABF0};
    u8 save[PA_WIN], want[PA_WIN], alt[PA_WIN];
    u16 pre[2];
    unsigned a, b, i, p, seed = 0, nocarry = 0, hionly = 0, spill = 0;
    u8 *r = ps1ram + PA_REC;

    memcpy(save, r, PA_WIN);
    for (a = 0; a < sizeof halves / sizeof halves[0]; a++)
    for (b = 0; b < sizeof halves / sizeof halves[0]; b++) {
        seed++;
        for (i = 0; i < PA_WIN; i++) {
            r[i] = (u8)(i * 41 + seed * 7 + 9);
        }
        pa_wr16(r, koff[0], halves[a]);
        if (PA_N > 1) {
            pa_wr16(r, koff[1], halves[b]);
        }
        memcpy(want, r, PA_WIN);
        for (p = 0; p < PA_N; p++) {
            pre[p] = pa_rd16(r, koff[p]);
            pa_wr16(want, koff[p], (u16)(pa_rd16(want, koff[p]) + kadd[p]));
        }
        PA_SYM((StgRec *)r);
        FT_CHECK(memcmp(r, want, PA_WIN) == 0);
        /* negative controls, per pair */
        for (p = 0; p < PA_N; p++) {
            u16 before = pre[p];
            memcpy(alt, want, PA_WIN);
            alt[koff[p]] = (u8)(before + kadd[p]);
            alt[koff[p] + 1] = (u8)(before >> 8); /* the low byte only: no carry */
            if (memcmp(alt, want, PA_WIN) != 0) {
                FT_CHECK(memcmp(r, alt, PA_WIN) != 0);
                nocarry++;
            }
            memcpy(alt, want, PA_WIN);
            alt[koff[p]] = (u8)before; /* the high byte only */
            if (memcmp(alt, want, PA_WIN) != 0) {
                FT_CHECK(memcmp(r, alt, PA_WIN) != 0);
                hionly++;
            }
            memcpy(alt, want, PA_WIN);
            alt[koff[p] + 2] ^= 0xFF; /* a store past the pair */
            FT_CHECK(memcmp(r, alt, PA_WIN) != 0);
            spill++;
        }
    }
    FT_CHECK(nocarry > 0 && hionly > 0 && spill > 0);
    memcpy(r, save, PA_WIN);
}
