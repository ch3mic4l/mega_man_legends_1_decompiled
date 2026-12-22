/* One message window of the overlay layer over a given picture, on the real SDL presenter: writes the window's pixels. The caller names the
 * renderer and the video driver (SDL_RENDER_DRIVER, SDL_VIDEO_DRIVER) and gives the window's colours, so no game data is in here.
 * Usage: pc_overlay_window IN.ppm OUT.ppm SCALE X Y W H COLOURS EDGES (X Y W H in the picture's pixels, the frame included, W 0: no window;
 * COLOURS 12 hex digits, EDGES 32). Prints the read-backs and flat fills of the last present. */
#include "video.h"

#include <SDL3/SDL.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static const char *shot;
static int reads, fills;

#define REQUIRE(c) do { if (!(c)) { fprintf(stderr, "pc_overlay_window.c:%d: %s (%s)\n", __LINE__, #c, SDL_GetError()); exit(1); } } while (0)

SDL_Surface *__real_SDL_RenderReadPixels(SDL_Renderer *r, const SDL_Rect *rect);
SDL_Surface *__wrap_SDL_RenderReadPixels(SDL_Renderer *r, const SDL_Rect *rect) {
    reads++;
    return __real_SDL_RenderReadPixels(r, rect);
}
bool __real_SDL_RenderFillRect(SDL_Renderer *r, const SDL_FRect *rect);
bool __wrap_SDL_RenderFillRect(SDL_Renderer *r, const SDL_FRect *rect) {
    fills++;
    return __real_SDL_RenderFillRect(r, rect);
}
bool __real_SDL_RenderPresent(SDL_Renderer *r);
bool __wrap_SDL_RenderPresent(SDL_Renderer *r) {
    if (shot != NULL) {
        SDL_RendererLogicalPresentation m;
        SDL_Surface *raw, *rgb;
        int w, h, y;
        FILE *f;

        REQUIRE(SDL_GetRenderLogicalPresentation(r, &w, &h, &m) && SDL_SetRenderLogicalPresentation(r, 0, 0, SDL_LOGICAL_PRESENTATION_DISABLED));
        REQUIRE((raw = __real_SDL_RenderReadPixels(r, NULL)) != NULL && SDL_SetRenderLogicalPresentation(r, w, h, m));
        REQUIRE((rgb = SDL_ConvertSurface(raw, SDL_PIXELFORMAT_RGB24)) != NULL && (f = fopen(shot, "wb")) != NULL);
        fprintf(f, "P6\n%d %d\n255\n", rgb->w, rgb->h);
        for (y = 0; y < rgb->h; y++) {
            REQUIRE(fwrite((u8 *)rgb->pixels + y * rgb->pitch, 3, (size_t)rgb->w, f) == (size_t)rgb->w);
        }
        REQUIRE(fclose(f) == 0);
        SDL_DestroySurface(rgb);
        SDL_DestroySurface(raw);
        shot = NULL;
    }
    return __real_SDL_RenderPresent(r);
}

static void hex(const char *s, u8 *out, size_t n) {
    size_t i;
    unsigned v;

    REQUIRE(strlen(s) == n * 2);
    for (i = 0; i < n; i++) {
        REQUIRE(sscanf(s + i * 2, "%2x", &v) == 1);
        out[i] = (u8)v;
    }
}

int main(int argc, char **argv) {
    static u16 vram[1024 * 512];
    static u8 advances[0x84], window[6], edges[16], picture[640 * 480 * 3];
    static const u16 cluts[1] = {(u16)(508 << 6 | 960 >> 4)};
    const PcOverlayGameFont game = {vram, advances, cluts, window, edges};
    static PcOverlayFont font;
    static PcOverlay list;
    unsigned pw, ph;
    char err[256];
    PcVideo *v;
    FILE *f;
    int i;

    REQUIRE(argc == 10);
    REQUIRE((f = fopen(argv[1], "rb")) != NULL && fscanf(f, "P6 %u %u 255", &pw, &ph) == 2 && fgetc(f) == '\n' && pw <= 640 && ph <= 480);
    REQUIRE(fread(picture, 3, pw * ph, f) == pw * ph && fclose(f) == 0);
    hex(argv[8], window, sizeof(window));
    hex(argv[9], edges, sizeof(edges));
    pc_overlay_font_read(&font, &game);
    pc_overlay_clear(&list, &font);
    if (atoi(argv[6]) != 0) {
        const float unit = 1.0f / (float)ph;
        const PcOverlayPlace place = {PC_OVERLAY_TOP_LEFT, (float)atoi(argv[4]) * unit, (float)atoi(argv[5]) * unit};

        REQUIRE(pc_overlay_window(&list, place, (float)atoi(argv[6]) * unit, (float)atoi(argv[7]) * unit) == 0);
    }
    v = pc_video_open(atoi(argv[3]), 0, err, sizeof(err));
    if (v == NULL) {
        fprintf(stderr, "%s\n", err);
        return 1;
    }
    pc_video_set_overlay(v, &list);
    for (i = 0; i < 2; i++) { /* the second picture shows that the first left the renderer's state as it was */
        reads = fills = 0;
        shot = i == 1 ? argv[2] : NULL;
        if (pc_video_present(v, picture, pw, ph, err, sizeof(err)) != 0) {
            fprintf(stderr, "%s\n", err);
            return 1;
        }
    }
    printf("pc-overlay-window: PASS reads=%d fills=%d\n", reads, fills);
    pc_video_close(v);
    return 0;
}
