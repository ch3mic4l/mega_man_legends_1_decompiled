/* The desktop name, window icon and desktop icon of pc_game and its launcher (app_identity.h). */
#include "app_identity.h"

#include <stddef.h>

#define ICON_SIZE 128
#define GLYPH_W 5
#define GLYPH_H 7
#define ICON_TEXT_LEN 3

/* MML in a hand-drawn 5x7 block font: one row per byte, bit 4 the leftmost column. */
static const unsigned char k_glyph_m[GLYPH_H] = {0x11, 0x1B, 0x15, 0x15, 0x11, 0x11, 0x11};
static const unsigned char k_glyph_l[GLYPH_H] = {0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x1F};
static const unsigned char *const k_text[ICON_TEXT_LEN] = {k_glyph_m, k_glyph_m, k_glyph_l};

/* The desktop icon's MML1 in a bold block font, 9 rows, strokes two cells wide: one row per byte, bit 7 the leftmost
 * column; one empty column between letters. */
#define DESK_GLYPH_H 9
#define DESK_TEXT_LEN 4
#define DESK_TEXT_W (8 + 1 + 8 + 1 + 6 + 1 + 4)
#define DESK_SAMPLES 4 /* per pixel and axis: the edges and the round corners are 16-sample coverage */
static const unsigned char k_bold_m[DESK_GLYPH_H] = {0xC3, 0xE7, 0xFF, 0xDB, 0xC3, 0xC3, 0xC3, 0xC3, 0xC3};
static const unsigned char k_bold_l[DESK_GLYPH_H] = {0xC0, 0xC0, 0xC0, 0xC0, 0xC0, 0xC0, 0xC0, 0xFC, 0xFC};
static const unsigned char k_bold_1[DESK_GLYPH_H] = {0x30, 0x70, 0xF0, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30};
static const unsigned char *const k_desk_text[DESK_TEXT_LEN] = {k_bold_m, k_bold_m, k_bold_l, k_bold_1};
static const int k_desk_width[DESK_TEXT_LEN] = {8, 8, 6, 4};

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

/* Whether the point (x, y) is inside the size x size square with corners rounded to radius. */
static int desk_in_square(double x, double y, int size, double radius) {
    double cx = x < radius ? radius : x > size - radius ? size - radius : x;
    double cy = y < radius ? radius : y > size - radius ? size - radius : y;

    return (x - cx) * (x - cx) + (y - cy) * (y - cy) <= radius * radius;
}

/* Whether the point is on a lit cell of the text whose top left corner is (left, top), unit pixels a cell. */
static int desk_in_text(double x, double y, double left, double top, double unit) {
    double fx = (x - left) / unit, fy = (y - top) / unit;
    int column, row, c;

    if (fx < 0 || fy < 0 || fy >= DESK_GLYPH_H || fx >= DESK_TEXT_W) return 0;
    column = (int)fx;
    row = (int)fy;
    for (c = 0; c < DESK_TEXT_LEN; c++) {
        if (column < k_desk_width[c]) return (k_desk_text[c][row] >> (7 - column)) & 1;
        column -= k_desk_width[c] + 1;
        if (column < 0) return 0;
    }
    return 0;
}

int pc_desktop_icon_pixels(int size, unsigned char *rgba) {
    /* The text is 78% of the side wide, centred; a cell smaller than 3 pixels is rounded down to whole pixels on a
     * whole-pixel origin, so the strokes stay sharp at 48 and below. */
    static const unsigned char cyan[3] = {0x00, 0xE5, 0xFF};
    double unit, left, top, radius;
    int x, y, sx, sy;

    if (size < 1) return -1;
    unit = 0.78 * size / DESK_TEXT_W;
    radius = size / 10.0;
    if (unit >= 1.0 && unit < 3.0) {
        unit = (double)(int)unit;
        left = (double)(int)((size - DESK_TEXT_W * unit) / 2);
        top = (double)(int)((size - DESK_GLYPH_H * unit) / 2);
    } else {
        left = (size - DESK_TEXT_W * unit) / 2;
        top = (size - DESK_GLYPH_H * unit) / 2;
    }
    for (y = 0; y < size; y++) {
        for (x = 0; x < size; x++) {
            unsigned char *p = rgba + ((size_t)y * (size_t)size + (size_t)x) * 4;
            int inside = 0, lit = 0, k;

            for (sy = 0; sy < DESK_SAMPLES; sy++) {
                for (sx = 0; sx < DESK_SAMPLES; sx++) {
                    double px = x + (sx + 0.5) / DESK_SAMPLES, py = y + (sy + 0.5) / DESK_SAMPLES;

                    if (!desk_in_square(px, py, size, radius)) continue;
                    inside++;
                    lit += desk_in_text(px, py, left, top, unit);
                }
            }
            /* straight alpha; outside the corners the colour stays cyan, so a scaler's blend has no dark fringe */
            for (k = 0; k < 3; k++) {
                p[k] = (unsigned char)(inside ? cyan[k] + ((0xFF - cyan[k]) * lit + inside / 2) / inside : cyan[k]);
            }
            p[3] = (unsigned char)((0xFF * inside + DESK_SAMPLES * DESK_SAMPLES / 2) / (DESK_SAMPLES * DESK_SAMPLES));
        }
    }
    return 0;
}

#ifndef PC_APP_ICON_PIXELS_ONLY
void pc_app_identity_init(void) {
    SDL_SetAppMetadata(PC_APP_NAME, NULL, PC_APP_ID);
}

/* A drawing as a surface: SDL_PIXELFORMAT_RGBA32 is R, G, B, A in memory, the drawings' order, copied row by row
 * (the surface's pitch may pad a row). */
static SDL_Surface *icon_surface(int size, int (*draw)(int, unsigned char *)) {
    SDL_Surface *icon;
    unsigned char *pixels;
    int row;

    if (size < 1) return NULL;
    pixels = SDL_malloc((size_t)size * (size_t)size * 4);
    if (pixels == NULL) return NULL;
    if (draw(size, pixels) != 0) {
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

SDL_Surface *pc_app_icon_create_size(int size) {
    return icon_surface(size, pc_app_icon_pixels);
}

SDL_Surface *pc_desktop_icon_create_size(int size) {
    return icon_surface(size, pc_desktop_icon_pixels);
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
