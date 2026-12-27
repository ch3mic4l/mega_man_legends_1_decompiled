/* The overlay's pictures and lines of text (src/pc/features/overlay/overlay.c, draw_picture) against the plain average of every pixel, which
 * `average` below works out for each pixel by itself, as the layer did before one texel was taken as it is. No game data.
 * Prints what tests/test_overlay_picture.py reads; the first pixel that differs ends the program with status 1. */
#include "features/overlay/overlay.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static unsigned long clear_texels, whole_texels, mixed;
static u32 seed = 1;

static u32 dice(u32 n) {
    seed ^= seed << 13;
    seed ^= seed >> 17;
    seed ^= seed << 5;
    return seed % n;
}

static void average(const PcOverlayPicture *pic, PcOverlayColor color, int w, int h, int x, int y, u8 *out) {
    float sx = (float)pic->w / (float)w, sy = (float)pic->h / (float)h;
    float x0 = (float)x * sx, x1 = x0 + sx, y0 = (float)y * sy, y1 = y0 + sy, sum[4] = {0}, area = 0.0f;
    const u8 tint[4] = {color.r, color.g, color.b, color.a};
    u32 tx, ty;
    int i;

    for (ty = (u32)y0; ty < pic->h && (float)ty < y1; ty++) {
        float part_h = fminf(y1, (float)ty + 1.0f) - fmaxf(y0, (float)ty);

        for (tx = (u32)x0; tx < pic->w && (float)tx < x1; tx++) {
            float part = part_h * (fminf(x1, (float)tx + 1.0f) - fmaxf(x0, (float)tx));
            const u8 *p = pic->rgba + ((size_t)ty * pic->w + tx) * 4;

            area += part;
            for (i = 0; i < 4; i++) {
                sum[i] += part * (i < 3 ? (float)p[i] * (float)p[3] / 255.0f : (float)p[3]);
            }
        }
    }
    for (i = 0; i < 4; i++) {
        float v = area > 0.0f ? sum[i] / area * (float)tint[3] / 255.0f : 0.0f;

        out[i] = (u8)((i < 3 ? v * (float)tint[i] / 255.0f : v) + 0.5f);
    }
}

static void compare(const char *what, const PcOverlayPicture *pic, PcOverlayColor color, int w, int h) {
    PcOverlayLook look;
    u8 *got = malloc((size_t)w * (size_t)h * 4), want[4];
    int x, y;

    if (got == NULL) exit(2);
    memset(&look, 0, sizeof(look));
    look.kind = PC_OVERLAY_PICTURE;
    look.color = color;
    look.picture = *pic;
    memset(got, 0xA5, (size_t)w * (size_t)h * 4);
    pc_overlay_item_draw(&look, h, w, h, got);
    for (y = 0; y < h; y++) {
        for (x = 0; x < w; x++) {
            const u8 *g = got + ((size_t)y * (size_t)w + (size_t)x) * 4;

            average(pic, color, w, h, x, y, want);
            if (memcmp(g, want, 4) != 0) {
                printf("%s: %ux%u at %dx%d, colour %d,%d,%d,%d: pixel %d,%d is %d,%d,%d,%d, the average %d,%d,%d,%d\n", what, pic->w, pic->h,
                       w, h, color.r, color.g, color.b, color.a, x, y, g[0], g[1], g[2], g[3], want[0], want[1], want[2], want[3]);
                exit(1);
            }
            clear_texels += want[3] == 0;
            whole_texels += want[3] == 255;
            mixed += want[3] != 0 && want[3] != 255;
        }
    }
    free(got);
}

int main(void) {
    static u8 texels[256 * 32 * 4];
    static const int heights[] = {1, 5, 12, 13, 24, 27, 36, 48, 54, 72, 108, 216};
    static const PcOverlayColor white = {255, 255, 255, 255};
    PcOverlayPicture pic = {texels, 256, 1, 0};
    int c, i, n;

    /* every opaque value times every opaque colour, on one texel, across two, four and more */
    for (i = 0; i < 256; i++) {
        texels[4 * i] = (u8)i;
        texels[4 * i + 1] = (u8)(255 - i);
        texels[4 * i + 2] = (u8)(i * 7);
        texels[4 * i + 3] = 255;
    }
    for (c = 0; c < 256; c++) {
        const PcOverlayColor color = {(u8)c, (u8)(255 - c), (u8)(c * 3), 255};

        compare("every value", &pic, color, 256, 1);
        compare("every value", &pic, color, 256 * 3 + 1, 2);
        compare("every value", &pic, color, 100, 1);
    }
    /* flat pictures: the average of up to many equal texels */
    for (n = 0; n < 2000; n++) {
        const u8 flat[4] = {(u8)dice(256), (u8)dice(256), (u8)dice(256), (u8)(dice(3) == 0 ? dice(256) : 255)};

        pic.w = 1 + dice(40);
        pic.h = 1 + dice(12);
        for (i = 0; i < (int)(pic.w * pic.h); i++) memcpy(texels + 4 * i, flat, 4);
        compare("flat", &pic, (PcOverlayColor){(u8)dice(256), (u8)dice(256), (u8)dice(256), (u8)(dice(2) ? 255 : dice(256))},
                1 + (int)dice(90), 1 + (int)dice(40));
    }
    /* letters: runs of a few colours, clear, opaque and in between; white, coloured and faded; smaller, as large and larger, the sizes a
     * line of text has in a picture of 240 to 4320 lines among them */
    for (n = 0; n < 6000; n++) {
        u8 palette[4][4];
        PcOverlayColor color = white;
        int h = heights[dice(12)], ink = 0;

        for (i = 0; i < 16; i++) palette[i / 4][i % 4] = (u8)dice(256);
        palette[0][3] = 0;
        palette[1][3] = palette[2][3] = 255;
        pic.w = 1 + dice(60);
        pic.h = n % 3 ? 12 : 1 + dice(24);
        for (i = 0; i < (int)(pic.w * pic.h); i++) {
            if (dice(3) == 0) ink = (int)dice(n % 2 ? 4 : 3);
            memcpy(texels + 4 * i, palette[ink], 4);
        }
        if (n % 4 == 1) color = (PcOverlayColor){(u8)dice(256), (u8)dice(256), (u8)dice(256), 255};
        if (n % 4 == 2) color.a = (u8)dice(256);
        compare("letters", &pic, color, n % 5 ? (int)pic.w * h / 12 + 1 : 1 + (int)dice(500), h);
    }
    printf("clear %lu whole %lu between %lu\n", clear_texels, whole_texels, mixed);
    puts("pc-overlay-picture: PASS");
    return 0;
}
