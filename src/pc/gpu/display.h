#ifndef PC_GPU_DISPLAY_H
#define PC_GPU_DISPLAY_H

#include "common.h"

#include <stddef.h>

/* The display area of the software GPU's VRAM as a picture (docs/pc-port/video.md, "Video"): what GP1(05h) and GP1(08h) say is shown,
 * as 8-bit RGB. No SDL3: the window (src/pc/sdl/video.c) and the PNG dump (png.c, framedump.c) both take this. */

#define PC_DISPLAY_MAX_W 640
#define PC_DISPLAY_MAX_H 480
#define PC_DISPLAY_RGB_MAX ((size_t)PC_DISPLAY_MAX_W * PC_DISPLAY_MAX_H * 3)

typedef struct {
    u16 x, y;           /* top-left of the area in VRAM (GP1(05h)) */
    u16 w, h;           /* pixels: 256/320/368/512/640 by GP1(08h) bits 0-1 and 6, 240, or 480 when bit 2 (480 lines) and bit 5 (interlace) are both set */
    u8 depth24;         /* GP1(08h) bit 4: the area holds packed 24-bit pixels (w * 3 / 2 halfwords per row) */
    u8 blank;           /* GP1(03h): the display is off, the picture is black */
} PcDisplayArea;

/* The area the GPU shows now, from gpu_soft_display(). The size comes from the mode bits only (not from the ranges GP1(06h)/(07h): a
 * range narrower than the mode, as a game's overscan choice, is a [A] left out; the game's own PutDispEnv sets both from one screen
 * rectangle, so the two agree there). */
void pc_display_area(PcDisplayArea *out);

/* The area `a` of the 1024x512 halfword array `vram` as rgb[w * h * 3] (R, G, B per pixel, row-major), `size` bytes available. The area wraps
 * at the VRAM edges (x modulo 1024, y modulo 512, as the hardware's counters do). 15-bit: each 5-bit channel c becomes (c << 3) | (c >> 2)
 * (31 -> 255, 0 -> 0), the mask bit ignored; 24-bit: bytes R, G, B in memory order from the row's first halfword (little-endian), so
 * halfword 0 is G0:R0, halfword 1 R1:B0, halfword 2 B1:G1; a blank display is all zero. Returns the byte count w * h * 3, or 0 if `size` is too small. */
size_t pc_display_rgb(const u16 *vram, const PcDisplayArea *a, u8 *rgb, size_t size);

#endif /* PC_GPU_DISPLAY_H */
