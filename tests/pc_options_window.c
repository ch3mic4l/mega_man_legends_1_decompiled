/* The Display, Scaling and Filter rows' setters on the real SDL presenter (dummy video, software renderer; tests/test_options_screen.py). Prints
 * four pixels of a 1000x600 window for each setting: a red and blue picture's left edge at the window's own edge, at the edge of a picture twice
 * the size and well inside it, and the place where the two colours meet. No game data. */
#include "video.h"

#include <SDL3/SDL.h>
#include <stdio.h>
#include <stdlib.h>

#define REQUIRE(c) do { if (!(c)) { fprintf(stderr, "pc_options_window.c:%d: %s (%s)\n", __LINE__, #c, SDL_GetError()); exit(1); } } while (0)

static const char *label;

bool __real_SDL_RenderPresent(SDL_Renderer *r);
bool __wrap_SDL_RenderPresent(SDL_Renderer *r) {
    static const int at[4][2] = {{5, 300}, {105, 300}, {200, 300}, {500, 300}};

    if (label != NULL) {
        SDL_RendererLogicalPresentation m;
        SDL_Surface *s;
        int w, h;

        REQUIRE(SDL_GetRenderLogicalPresentation(r, &w, &h, &m));
        REQUIRE(SDL_SetRenderLogicalPresentation(r, 0, 0, SDL_LOGICAL_PRESENTATION_DISABLED));
        REQUIRE((s = SDL_RenderReadPixels(r, NULL)) != NULL);
        REQUIRE(SDL_SetRenderLogicalPresentation(r, w, h, m));
        printf("%s", label);
        for (int i = 0; i < 4; i++) {
            u8 red, green, blue, alpha;

            REQUIRE(SDL_ReadSurfacePixel(s, at[i][0], at[i][1], &red, &green, &blue, &alpha));
            printf(" %d,%d", red, blue);
        }
        printf("\n");
        SDL_DestroySurface(s);
        label = NULL;
    }
    return __real_SDL_RenderPresent(r);
}

int main(void) {
    static u8 picture[320 * 240 * 3];
    static const struct { const char *name; PcUserFit fit; PcUserFilter filter; } steps[] = {
        {"4:3", PC_USER_FIT_4_3, PC_USER_FILTER_NEAREST}, {"integer", PC_USER_FIT_INTEGER, PC_USER_FILTER_NEAREST},
        {"stretch", PC_USER_FIT_STRETCH, PC_USER_FILTER_NEAREST}, {"linear", PC_USER_FIT_4_3, PC_USER_FILTER_LINEAR},
        {"back", PC_USER_FIT_4_3, PC_USER_FILTER_NEAREST}};
    PcUserConfig config;
    SDL_Window **windows;
    char err[256];
    PcVideo *v;

    for (int i = 0; i < 320 * 240; i++) picture[i * 3 + (i % 320 < 160 ? 0 : 2)] = 200;
    pc_user_config_init(&config);
    REQUIRE((v = pc_video_open_player(2, 0, &config, 0, err, sizeof(err))) != NULL);
    REQUIRE((windows = SDL_GetWindows(NULL)) != NULL);
    REQUIRE(SDL_SetWindowSize(windows[0], 1000, 600) && SDL_SyncWindow(windows[0]));
    pc_video_set_picture(v, PC_USER_FIT_STRETCH, PC_USER_FILTER_LINEAR); /* before there is a picture */
    pc_video_set_picture(v, PC_USER_FIT_4_3, PC_USER_FILTER_NEAREST);
    for (size_t i = 0; i < sizeof(steps) / sizeof(*steps); i++) {
        pc_video_pump(v);
        pc_video_set_picture(v, steps[i].fit, steps[i].filter);
        REQUIRE(pc_video_present(v, picture, 320, 240, err, sizeof(err)) == 0);
        label = steps[i].name;
        REQUIRE(pc_video_present(v, picture, 320, 240, err, sizeof(err)) == 0);
    }
    printf("fullscreen %d", pc_video_fullscreen(v));
    REQUIRE(pc_video_set_fullscreen(v, 1, err, sizeof(err)) == 0 && SDL_SyncWindow(windows[0]));
    printf(" %d", pc_video_fullscreen(v));
    REQUIRE(pc_video_set_fullscreen(v, 0, err, sizeof(err)) == 0 && SDL_SyncWindow(windows[0]));
    printf(" %d\n", pc_video_fullscreen(v));
    SDL_free(windows);
    pc_video_close(v);
    return 0;
}
