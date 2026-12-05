/* app_ico OUT.ico: the Windows exe's icon (configure_win.py builds it with the host compiler and runs it; windres
 * embeds the result in pc_game.exe through src/pc/win/pc_game.rc). The drawing is pc_app_icon_pixels
 * (src/pc/sdl/app_identity.c; configure_win.py's host_cc rule passes -DPC_APP_ICON_PIXELS_ONLY to both files):
 * white MML on blue at 32, 48 and 256 pixels, and 16 as the 32 drawing halved (2x2 averages: the letters need 19
 * pixels). Each image is an uncompressed 32-bit BMP (BITMAPINFOHEADER, rows bottom up in B, G, R, A, an all-clear
 * AND mask), so the file holds no date, name or path and is the same bytes on every build. Exit 0 written, 1 a write
 * error, 2 usage. */
#include "../../../src/pc/sdl/app_identity.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define ICON_COUNT 4
#define MAX_SIZE 256

static const int k_sizes[ICON_COUNT] = {16, 32, 48, 256};

static void put16(unsigned char *p, unsigned v) {
    p[0] = (unsigned char)(v & 0xFF);
    p[1] = (unsigned char)((v >> 8) & 0xFF);
}

static void put32(unsigned char *p, unsigned long v) {
    put16(p, (unsigned)(v & 0xFFFF));
    put16(p + 2, (unsigned)((v >> 16) & 0xFFFF));
}

/* The size x size RGBA drawing; 16 is the 32 drawing with each 2x2 block averaged. */
static int draw(int size, unsigned char *rgba) {
    static unsigned char big[32 * 32 * 4];
    int x, y, k;

    if (size != 16) return pc_app_icon_pixels(size, rgba);
    if (pc_app_icon_pixels(32, big) != 0) return -1;
    for (y = 0; y < 16; y++) {
        for (x = 0; x < 16; x++) {
            for (k = 0; k < 4; k++) {
                int sum = big[((2 * y) * 32 + 2 * x) * 4 + k] + big[((2 * y) * 32 + 2 * x + 1) * 4 + k] +
                          big[((2 * y + 1) * 32 + 2 * x) * 4 + k] + big[((2 * y + 1) * 32 + 2 * x + 1) * 4 + k];
                rgba[(y * 16 + x) * 4 + k] = (unsigned char)((sum + 2) / 4);
            }
        }
    }
    return 0;
}

static unsigned long mask_bytes(int size) {
    return (unsigned long)((size + 31) / 32 * 4) * (unsigned long)size;
}

static unsigned long image_bytes(int size) {
    return 40 + (unsigned long)size * (unsigned long)size * 4 + mask_bytes(size);
}

int main(int argc, char **argv) {
    static unsigned char rgba[MAX_SIZE * MAX_SIZE * 4];
    unsigned char header[6 + 16 * ICON_COUNT];
    unsigned long offset = sizeof(header);
    FILE *out;
    int i, ok;

    if (argc != 2) {
        fprintf(stderr, "usage: app_ico OUT.ico\n");
        return 2;
    }
    memset(header, 0, sizeof(header));
    put16(header + 2, 1); /* type 1: icon */
    put16(header + 4, ICON_COUNT);
    for (i = 0; i < ICON_COUNT; i++) {
        unsigned char *entry = header + 6 + 16 * i;

        entry[0] = (unsigned char)(k_sizes[i] & 0xFF); /* 256 is written as 0 */
        entry[1] = (unsigned char)(k_sizes[i] & 0xFF);
        put16(entry + 4, 1);  /* planes */
        put16(entry + 6, 32); /* bits per pixel */
        put32(entry + 8, image_bytes(k_sizes[i]));
        put32(entry + 12, offset);
        offset += image_bytes(k_sizes[i]);
    }
    out = fopen(argv[1], "wb");
    if (out == NULL) {
        perror(argv[1]);
        return 1;
    }
    ok = fwrite(header, 1, sizeof(header), out) == sizeof(header);
    for (i = 0; ok && i < ICON_COUNT; i++) {
        int size = k_sizes[i], x, y;
        unsigned char info[40], pixel[4], zero[MAX_SIZE / 8] = {0};
        unsigned long row_mask = (unsigned long)((size + 31) / 32 * 4);

        if (draw(size, rgba) != 0) {
            fprintf(stderr, "app_ico: no drawing at %d pixels\n", size);
            fclose(out);
            return 1;
        }
        memset(info, 0, sizeof(info));
        put32(info, 40);
        put32(info + 4, (unsigned long)size);
        put32(info + 8, (unsigned long)size * 2); /* the colour rows and the mask rows */
        put16(info + 12, 1);
        put16(info + 14, 32);
        put32(info + 20, image_bytes(size) - 40);
        ok = fwrite(info, 1, sizeof(info), out) == sizeof(info);
        for (y = size - 1; ok && y >= 0; y--) {
            for (x = 0; ok && x < size; x++) {
                const unsigned char *p = rgba + ((size_t)y * (size_t)size + (size_t)x) * 4;

                pixel[0] = p[2];
                pixel[1] = p[1];
                pixel[2] = p[0];
                pixel[3] = p[3];
                ok = fwrite(pixel, 1, 4, out) == 4;
            }
        }
        for (y = 0; ok && y < size; y++) ok = fwrite(zero, 1, row_mask, out) == row_mask;
    }
    if (fclose(out) != 0) ok = 0;
    if (!ok) {
        fprintf(stderr, "app_ico: cannot write %s\n", argv[1]);
        return 1;
    }
    return 0;
}
