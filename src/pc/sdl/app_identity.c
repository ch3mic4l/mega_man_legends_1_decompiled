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

/* The desktop icon's MML1 in a bold sans of straight-edged polygons, in font units: 10 units tall (y down), strokes
 * 2.5 wide, letters 0.9 apart; each letter is a union of convex or simple polygons. */
#define DESK_TEXT_W 32.2
#define DESK_TEXT_H 10.0
#define DESK_SAMPLES 4 /* per pixel and axis: the edges are 16-sample coverage */
#define DESK_MAX_POINTS 8
typedef struct {
    int count;
    double x[DESK_MAX_POINTS], y[DESK_MAX_POINTS];
} DeskPolygon;
static const DeskPolygon k_desk_text[] = {
    /* M at 0: two stems and the V between them, its point 7.5 down */
    {4, {0.0, 2.5, 2.5, 0.0}, {0.0, 0.0, 10.0, 10.0}},
    {4, {6.5, 9.0, 9.0, 6.5}, {0.0, 0.0, 10.0, 10.0}},
    {7, {0.0, 2.5, 4.5, 6.5, 9.0, 5.8, 3.2}, {0.0, 0.0, 5.1, 0.0, 0.0, 7.5, 7.5}},
    /* M at 9.9 */
    {4, {9.9, 12.4, 12.4, 9.9}, {0.0, 0.0, 10.0, 10.0}},
    {4, {16.4, 18.9, 18.9, 16.4}, {0.0, 0.0, 10.0, 10.0}},
    {7, {9.9, 12.4, 14.4, 16.4, 18.9, 15.7, 13.1}, {0.0, 0.0, 5.1, 0.0, 0.0, 7.5, 7.5}},
    /* L at 19.8: stem and foot */
    {4, {19.8, 22.3, 22.3, 19.8}, {0.0, 0.0, 10.0, 10.0}},
    {4, {19.8, 26.3, 26.3, 19.8}, {7.5, 7.5, 10.0, 10.0}},
    /* 1 at 27.2: stem at the right and the flag */
    {4, {29.7, 32.2, 32.2, 29.7}, {0.0, 0.0, 10.0, 10.0}},
    {4, {27.2, 30.2, 30.2, 28.0}, {2.0, 0.0, 2.6, 4.0}},
};
#define DESK_POLYGONS ((int)(sizeof(k_desk_text) / sizeof(k_desk_text[0])))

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

/* Whether the font-unit point (fx, fy) is inside a polygon of the text (crossing number per polygon). */
static int desk_in_text(double fx, double fy) {
    int i, j, k;

    if (fx < 0 || fy < 0 || fx >= DESK_TEXT_W || fy >= DESK_TEXT_H) return 0;
    for (i = 0; i < DESK_POLYGONS; i++) {
        const DeskPolygon *polygon = &k_desk_text[i];
        int inside = 0;

        for (j = 0, k = polygon->count - 1; j < polygon->count; k = j++) {
            if ((polygon->y[j] > fy) != (polygon->y[k] > fy) &&
                fx < (polygon->x[k] - polygon->x[j]) * (fy - polygon->y[j]) / (polygon->y[k] - polygon->y[j]) + polygon->x[j])
                inside = !inside;
        }
        if (inside) return 1;
    }
    return 0;
}

int pc_desktop_icon_pixels(int size, unsigned char *rgba) {
    /* The text is 78% of the side wide, centred. */
    static const unsigned char cyan[3] = {0x00, 0xE5, 0xFF};
    double unit, left, top, radius;
    int x, y, sx, sy;

    if (size < 1) return -1;
    unit = 0.78 * size / DESK_TEXT_W;
    radius = size / 10.0;
    left = (size - DESK_TEXT_W * unit) / 2;
    top = (size - DESK_TEXT_H * unit) / 2;
    for (y = 0; y < size; y++) {
        for (x = 0; x < size; x++) {
            unsigned char *p = rgba + ((size_t)y * (size_t)size + (size_t)x) * 4;
            int inside = 0, lit = 0, k;

            for (sy = 0; sy < DESK_SAMPLES; sy++) {
                for (sx = 0; sx < DESK_SAMPLES; sx++) {
                    double px = x + (sx + 0.5) / DESK_SAMPLES, py = y + (sy + 0.5) / DESK_SAMPLES;

                    if (!desk_in_square(px, py, size, radius)) continue;
                    inside++;
                    lit += desk_in_text((px - left) / unit, (py - top) / unit);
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
#if defined(SDL_PLATFORM_LINUX) && __has_include(<X11/Xlib.h>)
#include <X11/Xlib.h>

/* SDL 3.4.16 translates real ConfigureNotify events via the parent from
 * XQueryTree. A WM can retire that frame before XTranslateCoordinates.
 * Give SDL the absolute form instead, using the client we still own.
 * Leave synthetic events and events for other windows alone. */
static bool SDLCALL absolute_configure(void *unused, XEvent *event) {
    static SDL_SharedObject *xlib;
    static Bool (*translate)(Display *, Window, Window, int, int, int *, int *, Window *);
    XConfigureEvent *c = &event->xconfigure;
    SDL_Window **windows;
    (void)unused;
    if (event->type != ConfigureNotify || c->send_event || c->event != c->window) return true;

    windows = SDL_GetWindows(NULL);
    for (int i = 0; windows && windows[i]; i++) {
        SDL_PropertiesID props = SDL_GetWindowProperties(windows[i]);
        Window child;
        int x, y;
        if (SDL_GetPointerProperty(props, SDL_PROP_WINDOW_X11_DISPLAY_POINTER, NULL) != c->display ||
            (Window)SDL_GetNumberProperty(props, SDL_PROP_WINDOW_X11_WINDOW_NUMBER, 0) != c->window) continue;

        /* Like SDL, load Xlib only on X11. Keep the handle across video restarts. */
        if (!xlib) {
            xlib = SDL_LoadObject("libX11.so.6");
            if (xlib) translate = (Bool (*)(Display *, Window, Window, int, int, int *, int *, Window *))
                SDL_LoadFunction(xlib, "XTranslateCoordinates");
        }
        if (translate && translate(c->display, c->window, DefaultRootWindow(c->display), 0, 0, &x, &y, &child)) {
            c->x = x;
            c->y = y;
            c->send_event = True;
        }
        break;
    }
    SDL_free(windows);
    return true;
}
#endif

void pc_app_identity_init(void) {
#if defined(SDL_PLATFORM_LINUX) && __has_include(<X11/Xlib.h>)
    SDL_SetX11EventHook(absolute_configure, NULL);
#endif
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
