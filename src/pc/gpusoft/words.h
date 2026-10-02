#ifndef PC_GPUSOFT_WORDS_H
#define PC_GPUSOFT_WORDS_H

/* GPU command words, written out: shared by the software-GPU test (gpusoft.c) and the scenes it exports for the
 * comparison with PCSX-Redux (scenes.c). */
#include "gpu_soft.h"

#include <stdlib.h>
#include <string.h>

#define XY(x, y) (((((u32)(y)) & 0x7FFu) << 16) | (((u32)(x)) & 0x7FFu))
#define WH(w, h) (((u32)(h) << 16) | (u32)(w))
#define RGB(r, g, b) (((u32)(b) << 16) | ((u32)(g) << 8) | (u32)(r))
#define CMD(c, rgb) (((u32)(c) << 24) | (rgb))
#define P5(r, g, b) ((u32)(r) | ((u32)(g) << 5) | ((u32)(b) << 10))
#define GRAY5(v) P5(v, v, v)

#define E1(v) (0xE1000000u | (u32)(v))
#define E3(x, y) (0xE3000000u | ((u32)(y) << 10) | (u32)(x))
#define E4(x, y) (0xE4000000u | ((u32)(y) << 10) | (u32)(x))
#define E5(x, y) (0xE5000000u | (((u32)(y) & 0x7FFu) << 11) | ((u32)(x) & 0x7FFu))
#define E6(v) (0xE6000000u | (u32)(v))

#define E1_ABR(n) ((u32)(n) << 5)
#define E1_DITHER 0x200u

/* GP0(80h), VRAM->VRAM; not written as a literal: the lint reads 0x80000000 as a PS1 address */
#define GP0_VV (0x80u << 24)

#define TERM 0x55555555u   /* a polyline terminator word: (w & F000F000h) == 50005000h */

/* the words go through a heap copy of exactly their size: a decoder that reads past `count` is a heap overflow the
 * sanitizer build sees */
static inline u32 gp0n(const u32 *w, u32 n) {
    u32 *copy = malloc((size_t)n * sizeof(u32));
    u32 r;

    memcpy(copy, w, (size_t)n * sizeof(u32));
    r = gpu_soft_gp0(copy, n);
    free(copy);
    return r;
}

#define GP0(...) gp0n((const u32[]){__VA_ARGS__}, (u32)(sizeof((const u32[]){__VA_ARGS__}) / sizeof(u32)))

/* GP0(E1h) for a texture page: x base tbx * 64, y base tby * 256, semi-transparency mode abr, depth tp (0 4-bit, 1 8-bit,
 * 2 15-bit) */
#define E1PAGE(tbx, tby, abr, tp) E1((u32)(tbx) | ((u32)(tby) << 4) | ((u32)(abr) << 5) | ((u32)(tp) << 7))
/* the page bits alone, as a polygon's attribute carries them */
#define PAGE(tbx, tby, abr, tp) ((u32)(tbx) | ((u32)(tby) << 4) | ((u32)(abr) << 5) | ((u32)(tp) << 7))
#define CLUT(x, y) ((u32)(((y) << 6) | ((x) / 16)))
#define UV(u, v, clut) (((u32)(clut) << 16) | ((u32)(v) << 8) | (u32)(u))

#endif /* PC_GPUSOFT_WORDS_H */
