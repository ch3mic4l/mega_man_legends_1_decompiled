/* The overlay layer on the real SDL presenter (dummy video, software renderer): writes the window's pixels without the layer, with an
 * empty list, with the test card and after the card is cleared, and counts the SDL work each present does. No game data.
 * Usage: pc_overlay DIR FIT WIDTH HEIGHT (FIT: a PcUserFit number). */
#include "video.h"

#include <SDL3/SDL.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int creates, destroys, textures, fits, items, allocs;
static const char *dir, *shot;

#define REQUIRE(c) do { if (!(c)) { fprintf(stderr, "pc_overlay.c:%d: %s (%s)\n", __LINE__, #c, SDL_GetError()); exit(1); } } while (0)

SDL_Texture *__real_SDL_CreateTexture(SDL_Renderer *r, SDL_PixelFormat f, SDL_TextureAccess a, int w, int h);
SDL_Texture *__wrap_SDL_CreateTexture(SDL_Renderer *r, SDL_PixelFormat f, SDL_TextureAccess a, int w, int h) {
    creates++;
    return __real_SDL_CreateTexture(r, f, a, w, h);
}
void __real_SDL_DestroyTexture(SDL_Texture *t);
void __wrap_SDL_DestroyTexture(SDL_Texture *t) {
    destroys++;
    __real_SDL_DestroyTexture(t);
}
bool __real_SDL_RenderTexture(SDL_Renderer *r, SDL_Texture *t, const SDL_FRect *a, const SDL_FRect *b);
bool __wrap_SDL_RenderTexture(SDL_Renderer *r, SDL_Texture *t, const SDL_FRect *a, const SDL_FRect *b) {
    textures++;
    return __real_SDL_RenderTexture(r, t, a, b);
}
bool __real_SDL_SetRenderLogicalPresentation(SDL_Renderer *r, int w, int h, SDL_RendererLogicalPresentation m);
bool __wrap_SDL_SetRenderLogicalPresentation(SDL_Renderer *r, int w, int h, SDL_RendererLogicalPresentation m) {
    fits++;
    return __real_SDL_SetRenderLogicalPresentation(r, w, h, m);
}
void __real_pc_overlay_item_draw(const PcOverlayLook *look, int shown_h, int w, int h, u8 *rgba);
void __wrap_pc_overlay_item_draw(const PcOverlayLook *look, int shown_h, int w, int h, u8 *rgba) {
    items++;
    __real_pc_overlay_item_draw(look, shown_h, w, h, rgba);
}

/* the whole window as a PPM, read just before it is presented */
bool __real_SDL_RenderPresent(SDL_Renderer *r);
bool __wrap_SDL_RenderPresent(SDL_Renderer *r) {
    if (shot != NULL) {
        SDL_RendererLogicalPresentation m;
        SDL_Surface *raw, *rgb;
        char path[4096];
        int w, h, y;
        FILE *f;

        REQUIRE(SDL_GetRenderLogicalPresentation(r, &w, &h, &m));
        REQUIRE(__real_SDL_SetRenderLogicalPresentation(r, 0, 0, SDL_LOGICAL_PRESENTATION_DISABLED));
        REQUIRE((raw = SDL_RenderReadPixels(r, NULL)) != NULL);
        REQUIRE(__real_SDL_SetRenderLogicalPresentation(r, w, h, m));
        REQUIRE((rgb = SDL_ConvertSurface(raw, SDL_PIXELFORMAT_RGB24)) != NULL);
        snprintf(path, sizeof(path), "%s/%s.ppm", dir, shot);
        REQUIRE((f = fopen(path, "wb")) != NULL);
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

static SDL_malloc_func sys_malloc;
static SDL_calloc_func sys_calloc;
static SDL_realloc_func sys_realloc;
static SDL_free_func sys_free;
static void *SDLCALL count_malloc(size_t n) { allocs++; return sys_malloc(n); }
static void *SDLCALL count_calloc(size_t n, size_t m) { allocs++; return sys_calloc(n, m); }
static void *SDLCALL count_realloc(void *p, size_t n) { allocs++; return sys_realloc(p, n); }

static u8 picture[320 * 240 * 3];

/* one present; prints the SDL calls it made */
static void present(PcVideo *v, const char *label, const char *file) {
    char err[256];

    creates = destroys = textures = fits = items = allocs = 0;
    shot = file;
    if (pc_video_present(v, picture, 320, 240, err, sizeof(err)) != 0) {
        fprintf(stderr, "%s\n", err);
        exit(1);
    }
    printf("%s creates=%d destroys=%d textures=%d fits=%d items=%d allocs=%d\n", label, creates, destroys, textures, fits, items, allocs);
}

int main(int argc, char **argv) {
    static PcOverlay list;
    PcUserConfig config;
    SDL_Window **windows;
    char err[256];
    PcVideo *v;
    size_t i;
    int w, h;

    REQUIRE(argc == 5);
    dir = argv[1];
    for (i = 0; i < sizeof(picture); i++) {
        picture[i] = (u8)(40 * (i % 3 + 1));
    }
    SDL_setenv_unsafe("SDL_VIDEO_DRIVER", "dummy", 1);
    SDL_setenv_unsafe("SDL_RENDER_DRIVER", "software", 1);
    SDL_GetOriginalMemoryFunctions(&sys_malloc, &sys_calloc, &sys_realloc, &sys_free);
    REQUIRE(SDL_SetMemoryFunctions(count_malloc, count_calloc, count_realloc, sys_free));
    pc_user_config_init(&config);
    config.fit = (PcUserFit)atoi(argv[2]);
    v = pc_video_open_player(2, 0, &config, 0, err, sizeof(err));
    if (v == NULL) {
        fprintf(stderr, "%s\n", err);
        return 1;
    }
    REQUIRE((windows = SDL_GetWindows(NULL)) != NULL);
    REQUIRE(SDL_SetWindowSize(windows[0], atoi(argv[3]), atoi(argv[4])) && SDL_SyncWindow(windows[0]));
    pc_video_pump(v);
    REQUIRE(SDL_GetRenderOutputSize(SDL_GetRenderer(windows[0]), &w, &h) && w == atoi(argv[3]) && h == atoi(argv[4]));
    SDL_free(windows);

    present(v, "first", NULL);
    present(v, "settle", NULL);
    present(v, "none", NULL);
    present(v, "off", "off");
    pc_video_set_overlay(v, &list);
    present(v, "empty", NULL);
    present(v, "empty-shot", "empty");
    pc_overlay_test_card(&list);
    printf("card items=%d\n", list.count);
    present(v, "card", "card");
    present(v, "card-again", "again");
    pc_overlay_clear(&list);
    present(v, "cleared", "cleared");
    present(v, "empty-after", NULL);

    /* the list's limits */
    {
        const PcOverlayPlace at = {PC_OVERLAY_TOP_LEFT, 0.0f, 0.0f};
        const PcOverlayColor white = {255, 255, 255, 255};
        const float nan = SDL_strtod("nan", NULL);
        char longest[PC_OVERLAY_MAX_TEXT + 1];

        memset(longest, 'i', sizeof(longest));
        longest[PC_OVERLAY_MAX_TEXT] = 0;
        REQUIRE(pc_overlay_text(&list, at, 0.01f, white, longest) == -1);
        longest[PC_OVERLAY_MAX_TEXT - 1] = 0;
        REQUIRE(pc_overlay_text(&list, at, 0.01f, white, longest) == 0 && list.count == 1);
        REQUIRE(pc_overlay_text(&list, at, 1.0f, white, longest) == -1); /* too wide */
        REQUIRE(pc_overlay_text(&list, at, 0.1f, white, "") == -1);
        REQUIRE(pc_overlay_box(&list, at, 0.0f, 0.1f, 0.0f, white) == -1 && pc_overlay_box(&list, at, 0.1f, 1.5f, 0.0f, white) == -1);
        REQUIRE(pc_overlay_ring(&list, at, nan, 0.1f, 0.0f, 1.0f, white) == -1 && list.count == 1);
        while (list.count < PC_OVERLAY_MAX_ITEMS) {
            REQUIRE(pc_overlay_box(&list, at, 0.1f, 0.1f, 0.0f, white) == 0);
        }
        REQUIRE(pc_overlay_box(&list, at, 0.1f, 0.1f, 0.0f, white) == -1);
        /* a clock does not move sideways as it counts */
        REQUIRE(pc_overlay_text_width(0.1f, "11:11:11") == pc_overlay_text_width(0.1f, "08:45:27"));
        present(v, "full", NULL);
    }
    pc_video_close(v);
    puts("pc-overlay: PASS");
    return 0;
}
