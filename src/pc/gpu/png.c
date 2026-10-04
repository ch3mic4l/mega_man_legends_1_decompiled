/* The PNG writer (png.h). */
#include "png.h"

#include <stdlib.h>
#include <string.h>

#define MAX_DIM 16384u
#define STORED_MAX 65535u

u32 pc_png_crc32(u32 crc, const u8 *buf, size_t n) {
    size_t i;
    int k;

    crc = ~crc;
    for (i = 0; i < n; i++) {
        crc ^= buf[i];
        for (k = 0; k < 8; k++) {
            crc = (crc >> 1) ^ (0xEDB88320u & (0u - (crc & 1u)));
        }
    }
    return ~crc;
}

u32 pc_png_adler32(u32 adler, const u8 *buf, size_t n) {
    u32 a = adler & 0xFFFFu, b = adler >> 16;
    size_t i;

    for (i = 0; i < n; i++) {
        a = (a + buf[i]) % 65521u;
        b = (b + a) % 65521u;
    }
    return (b << 16) | a;
}

static void put32(u8 *p, u32 v) {
    p[0] = (u8)(v >> 24);
    p[1] = (u8)(v >> 16);
    p[2] = (u8)(v >> 8);
    p[3] = (u8)v;
}

/* one chunk: length, type, data, CRC over type and data */
static int chunk(FILE *f, const char type[4], const u8 *data, u32 len) {
    u8 head[8], tail[4];
    u32 crc;

    put32(head, len);
    memcpy(head + 4, type, 4);
    crc = pc_png_crc32(0, head + 4, 4);
    crc = pc_png_crc32(crc, data, len);
    put32(tail, crc);
    return fwrite(head, 1, 8, f) == 8 && (len == 0 || fwrite(data, 1, len, f) == len) && fwrite(tail, 1, 4, f) == 4 ? 0 : -1;
}

int pc_png_write_rgb(FILE *f, const u8 *rgb, u32 w, u32 h) {
    static const u8 sig[8] = {0x89, 'P', 'N', 'G', 0x0D, 0x0A, 0x1A, 0x0A};
    size_t stride, raw_size, blocks, z_size, pos, off, r;
    u8 ihdr[13], *raw, *z;
    u32 adler;
    int rc;

    if (w < 1 || h < 1 || w > MAX_DIM || h > MAX_DIM) {
        return -1;
    }
    stride = (size_t)w * 3 + 1;
    raw_size = stride * h;
    blocks = (raw_size + STORED_MAX - 1) / STORED_MAX;
    z_size = 2 + raw_size + blocks * 5 + 4;      /* zlib header, the data, a 5-byte header per block, Adler-32 */
    raw = malloc(raw_size);
    z = malloc(z_size);
    if (raw == NULL || z == NULL) {
        free(raw);
        free(z);
        return -1;
    }
    for (r = 0; r < h; r++) {
        raw[r * stride] = 0;                      /* filter type 0: None */
        memcpy(raw + r * stride + 1, rgb + r * (size_t)w * 3, (size_t)w * 3);
    }
    z[0] = 0x78;                                  /* CM 8, 32 KiB window; FLG makes the 16-bit header a multiple of 31 (0x7801) */
    z[1] = 0x01;
    pos = 2;
    for (off = 0; off < raw_size;) {
        size_t n = raw_size - off < STORED_MAX ? raw_size - off : STORED_MAX;

        z[pos++] = off + n == raw_size ? 1 : 0;   /* BFINAL, BTYPE 00 (stored) */
        z[pos++] = (u8)n;
        z[pos++] = (u8)(n >> 8);
        z[pos++] = (u8)~n;
        z[pos++] = (u8)(~n >> 8);
        memcpy(z + pos, raw + off, n);
        pos += n;
        off += n;
    }
    adler = pc_png_adler32(1, raw, raw_size);
    put32(z + pos, adler);
    pos += 4;
    put32(ihdr, w);
    put32(ihdr + 4, h);
    ihdr[8] = 8;        /* bit depth */
    ihdr[9] = 2;        /* colour type: truecolour */
    ihdr[10] = 0;       /* deflate */
    ihdr[11] = 0;       /* filter method 0 */
    ihdr[12] = 0;       /* no interlace */
    rc = fwrite(sig, 1, 8, f) == 8 && chunk(f, "IHDR", ihdr, 13) == 0 && pos <= 0xFFFFFFFFu && chunk(f, "IDAT", z, (u32)pos) == 0 &&
                 chunk(f, "IEND", NULL, 0) == 0 ? 0 : -1;
    free(raw);
    free(z);
    return rc;
}
