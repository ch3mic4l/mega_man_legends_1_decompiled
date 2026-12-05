/* The desktop name and window icon of pc_game and its launcher (app_identity.h). */
#include "app_identity.h"

#define ICON_SIZE 128
#define GLYPH_W 5
#define GLYPH_H 7
#define ICON_TEXT_LEN 3

/* MML in a hand-drawn 5x7 block font: one row per byte, bit 4 the leftmost column. */
static const unsigned char k_glyph_m[GLYPH_H] = {0x11, 0x1B, 0x15, 0x15, 0x11, 0x11, 0x11};
static const unsigned char k_glyph_l[GLYPH_H] = {0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x1F};
static const unsigned char *const k_text[ICON_TEXT_LEN] = {k_glyph_m, k_glyph_m, k_glyph_l};

int pc_app_icon_pixels(int size, unsigned char *rgba) {
    /* Letters sit one font column apart; the lit columns are centred at the largest whole scale that
     * leaves a one-column margin each side. */
    static const unsigned char blue[4] = {0x1E, 0x5A, 0xC8, 0xFF};
    int first = ICON_TEXT_LEN * (GLYPH_W + 1), last = -1, scale, left, top;
    int c, row, column, x, y, i;

    for (c = 0; c < ICON_TEXT_LEN; c++) {
        for (row = 0; row < GLYPH_H; row++) {
            for (column = 0; column < GLYPH_W; column++) {
                if (!(k_text[c][row] & (0x10 >> column))) continue;
                if (c * (GLYPH_W + 1) + column < first) first = c * (GLYPH_W + 1) + column;
                if (c * (GLYPH_W + 1) + column > last) last = c * (GLYPH_W + 1) + column;
            }
        }
    }
    scale = size / (last - first + 3);
    if (scale < 1) return -1;
    left = (size - (last - first + 1) * scale) / 2 - first * scale;
    top = (size - GLYPH_H * scale) / 2;
    for (i = 0; i < size * size; i++) {
        rgba[i * 4 + 0] = blue[0];
        rgba[i * 4 + 1] = blue[1];
        rgba[i * 4 + 2] = blue[2];
        rgba[i * 4 + 3] = blue[3];
    }
    for (c = 0; c < ICON_TEXT_LEN; c++) {
        for (row = 0; row < GLYPH_H; row++) {
            for (column = 0; column < GLYPH_W; column++) {
                if (!(k_text[c][row] & (0x10 >> column))) continue;
                for (y = top + row * scale; y < top + (row + 1) * scale; y++) {
                    for (x = left + (c * (GLYPH_W + 1) + column) * scale;
                         x < left + (c * (GLYPH_W + 1) + column + 1) * scale; x++) {
                        rgba[(y * size + x) * 4 + 0] = 0xFF;
                        rgba[(y * size + x) * 4 + 1] = 0xFF;
                        rgba[(y * size + x) * 4 + 2] = 0xFF;
                        rgba[(y * size + x) * 4 + 3] = 0xFF;
                    }
                }
            }
        }
    }
    return 0;
}

#ifndef PC_APP_ICON_PIXELS_ONLY
void pc_app_identity_init(void) {
    SDL_SetAppMetadata(PC_APP_NAME, NULL, PC_APP_ID);
}

SDL_Surface *pc_app_icon_create_size(int size) {
    /* SDL_PIXELFORMAT_RGBA32 is R, G, B, A in memory: pc_app_icon_pixels' order, copied row by row (the
     * surface's pitch may pad a row). */
    SDL_Surface *icon;
    unsigned char *pixels;
    int row;

    if (size < 1) return NULL;
    pixels = SDL_malloc((size_t)size * (size_t)size * 4);
    if (pixels == NULL) return NULL;
    if (pc_app_icon_pixels(size, pixels) != 0) {
        SDL_free(pixels);
        return NULL;
    }
    icon = SDL_CreateSurface(size, size, SDL_PIXELFORMAT_RGBA32);
    if (icon != NULL) {
        size_t width = (size_t)size * 4;

        for (row = 0; row < size; row++) {
            unsigned char *line = (unsigned char *)icon->pixels + (size_t)row * (size_t)icon->pitch;

            SDL_memcpy(line, pixels + (size_t)row * width, width);
        }
    }
    SDL_free(pixels);
    return icon;
}

SDL_Surface *pc_app_icon_create(void) {
    return pc_app_icon_create_size(ICON_SIZE);
}

void pc_app_icon_set(SDL_Window *window) {
    SDL_Surface *icon = pc_app_icon_create();

    if (icon == NULL) return;
    SDL_SetWindowIcon(window, icon);
    SDL_DestroySurface(icon);
}
#endif
