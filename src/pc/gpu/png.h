#ifndef PC_GPU_PNG_H
#define PC_GPU_PNG_H

#include "common.h"

#include <stdio.h>

/* A PNG writer of our own (no third-party code): 8-bit RGB, filter 0, the zlib stream made of stored (uncompressed) deflate blocks, so
 * nothing but CRC-32 (PNG chunks) and Adler-32 (zlib) is computed. Big files, by design: a 320x240 frame is 230 KB. */

/* The RGB image rgb[w * h * 3] as a PNG on `f`. 1 <= w, h <= 16384. 0, or -1 when the arguments are out of range, memory is short or
 * a write failed (the stream's error state says which of the last two). */
int pc_png_write_rgb(FILE *f, const u8 *rgb, u32 w, u32 h);

/* the checksums, exposed for the tests: CRC-32 (IEEE, as PNG chunks use) of buf[0..n) continued from `crc` (0 to start), Adler-32
 * continued from `adler` (1 to start) */
u32 pc_png_crc32(u32 crc, const u8 *buf, size_t n);
u32 pc_png_adler32(u32 adler, const u8 *buf, size_t n);

#endif /* PC_GPU_PNG_H */
