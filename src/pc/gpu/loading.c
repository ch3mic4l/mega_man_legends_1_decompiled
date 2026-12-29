/* The start-up "Loading..." text (loading.h). */
#include "loading.h"

#include <string.h>

#define CELL 12             /* the message font's cells, 21 to a row (Moji_run_windows) */
#define LETTERS 7
#define DOTS 3
#define MARGIN 12           /* pixels kept free at the right and the bottom */
#define DOT_VBLANKS 20      /* one more dot every third of a second */

/* the font's cells of "Loading" and "." */
static const u8 cells[LETTERS + 1] = {32, 63, 48, 51, 56, 61, 54, 94};

static struct {
    u8 color[16][3];
    u8 texel[LETTERS + 1][CELL][CELL];
    u8 advance[LETTERS + 1];
    int showing;
} text;

static u32 le32(const u8 *p) {
    /* PS1-layout: one little-endian word of the KAIFONT.BIN chunk header */
    return (u32)p[0] | (u32)p[1] << 8 | (u32)p[2] << 16 | (u32)p[3] << 24;
}

/* The halfword at (x, y) of the 64x256 image: one sector per 32x32 block, two blocks to a row. */
static u32 halfword(const u8 *file, u32 x, u32 y) {
    /* PS1-layout: KAIFONT.BIN's image blocks start at 0x800, one 32x32 block of halfwords per sector */
    const u8 *p = file + 0x800 + (y / 32 * 2 + x / 32) * 0x800 + (y % 32 * 32 + x % 32) * 2;

    /* PS1-layout: the halfword's two bytes, little-endian */
    return (u32)p[0] | (u32)p[1] << 8;
}

int pc_loading_start(const u8 *file, size_t size) {
    u32 i, x, y;

    memset(&text, 0, sizeof(text));
    /* PS1-layout: KAIFONT.BIN chunk header words at 0, 4 and 12..24 */
    if (size < PC_LOADING_FONT_SIZE || le32(file) != 3 || le32(file + 4) != 0x8000 || le32(file + 12) != 0x3C0 ||
        le32(file + 16) != 0x100 || le32(file + 20) != 2 || le32(file + 24) != 8) {
        return -1;
    }
    for (i = 0; i < 16; i++) {      /* the game's first text colour: a CLUT in the image's row 252 */
        u32 c = halfword(file, i, 252);

        for (x = 0; x < 3; x++) {
            u32 v = c >> (5 * x) & 31;

            text.color[i][x] = (u8)(v << 3 | v >> 2);
        }
    }
    for (i = 0; i <= LETTERS; i++) {
        for (y = 0; y < CELL; y++) {
            for (x = 0; x < CELL; x++) {
                u32 u = cells[i] % 21u * CELL + x, v = cells[i] / 21u * CELL + y;
                u8 t = (u8)(halfword(file, u / 4, v) >> (u % 4 * 4) & 15);

                text.texel[i][y][x] = t;
                if (t != 0 && x + 1 > text.advance[i]) {
                    text.advance[i] = (u8)(x + 1);
                }
            }
        }
    }
    text.showing = 1;
    return 0;
}

int pc_loading_showing(void) {
    return text.showing;
}

int pc_loading_draw(u8 *rgb, u32 *w, u32 *h, u32 vblank) {
    size_t n, bytes = (size_t)*w * *h * 3;
    u32 i, x, y, left, width = 0, dots = vblank / DOT_VBLANKS % DOTS + 1;

    if (!text.showing) {
        return 0;
    }
    for (n = 0; n < bytes; n++) {
        if (rgb[n] != 0) {          /* the game's own picture: the start-up load is over */
            text.showing = 0;
            return 0;
        }
    }
    for (i = 0; i < LETTERS + DOTS; i++) {      /* room for every dot, so the word stands still */
        width += text.advance[i < LETTERS ? i : LETTERS];
    }
    *w = PC_LOADING_W;
    *h = PC_LOADING_H;
    memset(rgb, 0, PC_LOADING_W * PC_LOADING_H * 3);
    left = PC_LOADING_W - MARGIN - width;
    for (i = 0; i < LETTERS + dots; i++) {
        u32 g = i < LETTERS ? i : LETTERS;

        for (y = 0; y < CELL; y++) {
            for (x = 0; x < text.advance[g]; x++) {
                u8 t = text.texel[g][y][x];

                if (t != 0) {
                    memcpy(rgb + ((size_t)(PC_LOADING_H - MARGIN - CELL + y) * PC_LOADING_W + left + x) * 3, text.color[t], 3);
                }
            }
        }
        left += text.advance[g];
    }
    return 1;
}
