/* DATA-OK: synthetic stage records and an assembly-derived call trace. */
#include "functest.h"
#include "wraps.h"
#include "common.h"
#include "ovl/stgrec.h"
#include "runtime.h"
#include <string.h>

void shl_0d__Shl_append_beam_segments(StgRec *rec);
#define REC 0x140000u
#define SIZE 0x400u
#define MAXCALL 32

typedef struct {
    s16 a[3], b[3];
    s32 radius, radius2, c, d, e, g, h, i;
    u32 offset;
} Call;
static Call got[MAXCALL], want[MAXCALL];
static u32 ngot;
static u8 model[SIZE];

static u32 word(const u8 *p) { u32 v; memcpy(&v, p, 4); return v; }
static s16 half(const u8 *p) { s16 v; memcpy(&v, p, 2); return v; }
static void putword(u8 *p, u32 v) { memcpy(p, &v, 4); }
static void puthalf(u8 *p, s16 v) { memcpy(p, &v, 2); }

/* Writes the second word, as the real callee can, so the comparison also checks
 * whether the caller's subsequent two zero stores use the right addresses. */
static s32 capture(u8 *a, s32 b, u8 *a2, s32 b2, s32 c, s32 d, s32 e, u8 *f, s32 g, s32 h, s32 i) {
    Call *r;
    unsigned k;
    if (ngot >= MAXCALL) { FT_CHECK(0); return 0; }
    r = &got[ngot++];
    for (k = 0; k < 3; k++) { r->a[k] = half(a + 2*k); r->b[k] = half(a2 + 2*k); } /* PS1-layout */
    r->radius = b; r->radius2 = b2; r->c = c; r->d = d; r->e = e;
    r->g = g; r->h = h; r->i = i; r->offset = (u32)(f - (ps1ram + REC));
    putword(f + 4, 0xCDEF1234u); /* PS1-layout */
    return 0;
}

/* The assembly uses wrapping mult/addu and arithmetic shift; extracting the
 * upper half of the 32-bit sum gives the stored 16 bits on all hosts. */
static s16 coord(const u8 *r, unsigned axis, unsigned factor) {
    s32 step = (s32)half(r + 0x44 + axis * 2) * 256; /* PS1-layout */
    u32 sum = word(r + 0x1C + axis * 4) + (u32)step * factor; /* PS1-layout */
    return (s16)(sum >> 16);
}
static void model_call(unsigned index, unsigned hi, unsigned lo, unsigned *n) {
    Call *r = &want[(*n)++];
    unsigned k;
    for (k = 0; k < 3; k++) { r->a[k] = coord(model, k, hi); r->b[k] = coord(model, k, lo); }
    r->radius = r->radius2 = (s32)word(model + 0xC0);
    r->c = 0x200; r->d = 0x4000; r->e = model[1]; r->g = (s32)(word(model + 0xC4) | 0x08000000u);
    r->h = 0; r->i = 0x80; r->offset = 0xCC + index * 4;
    putword(model + r->offset + 4, 0xCDEF1234u);
    putword(model + 0xCC + index * 8, 0);
    putword(model + 0xD0 + index * 8, 0);
}
void functest_shl_0d_Shl_append_beam_segments(void) {
    u8 saved[SIZE];
    unsigned level, n, j, k;
    memcpy(saved, ps1ram + REC, SIZE);
    ft_hook_Nearobj_append_pair = capture;
    for (level = 0; level < 256; level++) {
        for (k = 0; k < SIZE; k++) model[k] = (u8)(k * 37u + level * 13u);
        model[0xBD] = (u8)level;
        puthalf(model + 0x44, (s16)(level * 263u));
        puthalf(model + 0x46, (s16)(0x8000u + level * 19u));
        puthalf(model + 0x48, (s16)(0x7FFFu - level * 71u));
        memcpy(ps1ram + REC, model, SIZE);
        memset(want, 0, sizeof(want)); memset(got, 0, sizeof(got));
        n = 0; ngot = 0;
        for (j = 0; j < (level >> 3); j++) model_call(j, (j * 8u | 6u) & 255u, (j * 8u | 1u) & 255u, &n);
        if ((level & 7u) && j < 8u) model_call(j, (j * 8u | (level & 7u)) & 255u, (j * 8u) & 0xF8u, &n);
        shl_0d__Shl_append_beam_segments((StgRec *)(ps1ram + REC));
        FT_CHECK(n == ngot);
        FT_CHECK(memcmp(want, got, n * sizeof(Call)) == 0);
        FT_CHECK(memcmp(model, ps1ram + REC, SIZE) == 0);
    }
    ft_hook_Nearobj_append_pair = NULL;
    memcpy(ps1ram + REC, saved, SIZE);
}
