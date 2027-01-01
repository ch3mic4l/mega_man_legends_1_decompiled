/* The sharp button pictures without a card (src/pc/features/glyph_art.c), as raw bytes: glyph_pictures SCALE. Each picture's width in the
 * game's pixels, one byte, then w x 12 cells of SCALE x SCALE pixels. tests/test_pc_glyph_pictures.py names them in this order. */
#include "features/glyph_art.h"

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void out(const Glyph *g, const char *text, u32 w, u32 scale) {
    static u32 px[116 * 12 * 64];
    u8 head = (u8)w;

    memset(px, 0xA5, sizeof(px));
    pc_glyph_sharp(g, text, w, scale, px);
    assert(fwrite(&head, 1, 1, stdout) == 1 && fwrite(px, 4, w * 12 * scale * scale, stdout) == w * 12 * scale * scale);
}

int main(int argc, char **argv) {
    static const char *const faces[] = {"A", "B", "X", "Y"};
    static const char *const caps[] = {"LB", "LT", "RB", "RT", "L", "ZL", "R", "ZR", "Mn", "Vw", "St", "Se", "L3", "R3", "^", ">", "v", "<",
                                       "+", "-", "Sp", "W", "M1", "10"};
    static const struct { const char *name; u32 w; } names[] = {{"Space", 36}, {"Left Shift", 66}, {"E", 9}, {"Right click", 70}, {"F12", 20}};
    u32 scale = argc == 2 ? (u32)atoi(argv[1]) : 0, i;

    assert(scale >= 1 && scale <= 8);
    for (i = 0; i < 4; i++) {
        Glyph g = {.style = GLYPH_FACE};

        strcpy(g.label, faces[i]);
        out(&g, NULL, 12, scale);
    }
    for (i = 0; i < 8; i++) out(&(Glyph){.style = GLYPH_ORIGINAL, .original = (int)i}, NULL, 12, scale);
    for (i = 0; i < sizeof(caps) / sizeof(caps[0]); i++) {
        Glyph g = {.style = GLYPH_CAP};

        strcpy(g.label, caps[i]);
        out(&g, NULL, 12, scale);
    }
    for (i = 0; i < sizeof(names) / sizeof(names[0]); i++) out(&(Glyph){.style = GLYPH_CAP}, names[i].name, names[i].w, scale);
    return 0;
}
