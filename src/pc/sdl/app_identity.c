/* The desktop name and window icon of pc_game and its launcher (app_identity.h). */
#include "app_identity.h"

#define ICON_SIZE 128
#define GLYPH_W 5
#define GLYPH_H 7
#define ICON_TEXT_LEN 4

/* MML1 in a hand-drawn 5x7 block font: one row per byte, bit 4 the leftmost column. */
static const unsigned char k_glyph_m[GLYPH_H] = {0x11, 0x1B, 0x15, 0x15, 0x11, 0x11, 0x11};
static const unsigned char k_glyph_l[GLYPH_H] = {0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x1F};
static const unsigned char k_glyph_1[GLYPH_H] = {0x04, 0x0C, 0x04, 0x04, 0x04, 0x04, 0x0E};
static const unsigned char *const k_text[ICON_TEXT_LEN] = {k_glyph_m, k_glyph_m, k_glyph_l, k_glyph_1};

void pc_app_identity_init(void) {
    SDL_SetAppMetadata(PC_APP_NAME, NULL, PC_APP_ID);
}

SDL_Surface *pc_app_icon_create_size(int size) {
    /* Letters sit one font column apart; the lit columns are centred at the largest whole scale that
     * leaves a one-column margin each side. */
    int first = ICON_TEXT_LEN * (GLYPH_W + 1), last = -1, scale, left, top;
    SDL_Surface *icon;
    const SDL_PixelFormatDetails *format;
    Uint32 white;
    int c, row, column;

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
    if (scale < 1) return NULL;
    left = (size - (last - first + 1) * scale) / 2 - first * scale;
    top = (size - GLYPH_H * scale) / 2;
    icon = SDL_CreateSurface(size, size, SDL_PIXELFORMAT_RGBA32);
    if (icon == NULL) return NULL;
    format = SDL_GetPixelFormatDetails(icon->format);
    white = SDL_MapRGBA(format, NULL, 0xFF, 0xFF, 0xFF, 0xFF);
    if (!SDL_FillSurfaceRect(icon, NULL, SDL_MapRGBA(format, NULL, 0x1E, 0x5A, 0xC8, 0xFF))) {
        SDL_DestroySurface(icon);
        return NULL;
    }
    for (c = 0; c < ICON_TEXT_LEN; c++) {
        for (row = 0; row < GLYPH_H; row++) {
            for (column = 0; column < GLYPH_W; column++) {
                SDL_Rect cell;

                if (!(k_text[c][row] & (0x10 >> column))) continue;
                cell.x = left + (c * (GLYPH_W + 1) + column) * scale;
                cell.y = top + row * scale;
                cell.w = scale;
                cell.h = scale;
                SDL_FillSurfaceRect(icon, &cell, white);
            }
        }
    }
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
