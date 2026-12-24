/* The Vulkan presenter through the game's own window code (video.h), on SDL's offscreen video driver: a real swapchain on a
 * headless surface, no display and no GPU needed. One case per run: tests/test_pc_vkpresent.py, and on the Windows PC with the
 * stand-in loader (vk_fake_loader.c) tools/pc/win/vk_failures.ps1. Our own pictures only. */
#include "video.h"
#include "../src/pc/gpu/vk/present.h"

#include <SDL3/SDL.h>

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define CHECK(c, ...) \
    do { \
        if (!(c)) { \
            printf("FAIL %s:%d: %s: ", __FILE__, __LINE__, #c); \
            printf(__VA_ARGS__); \
            putchar('\n'); \
            exit(1); \
        } \
    } while (0)

static u8 pic[1280 * 960 * 3];
static char err[512];

static void fill(u32 w, u32 h, u32 seed) {
    u32 i;

    for (i = 0; i < w * h * 3; i++) {
        seed = seed * 1103515245u + 12345u;
        pic[i] = (u8)(seed >> 16);
    }
}

static PcVideo *open_window(int fit, int filter) {
    PcUserConfig c;
    PcVideo *v;

    memset(&c, 0, sizeof(c));
    strcpy(c.renderer, "auto");
    c.fit = fit;
    c.filter = filter;
    v = pc_video_open_player(1, 0, &c, 0, err, sizeof(err));
    CHECK(v != NULL, "%s", err);
    return v;
}

static SDL_Window *window(void) {
    int n = 0;
    SDL_Window **list = SDL_GetWindows(&n), *w;

    CHECK(list != NULL && n == 1, "%d windows", n);
    w = list[0];
    SDL_free(list);
    return w;
}

static void present(PcVideo *v, u32 w, u32 h) {
    u32 before = pc_video_presented(v);

    CHECK(pc_video_present(v, pic, w, h, err, sizeof(err)) == 0, "%s", err);
    CHECK(pc_video_presented(v) == before + 1, "not counted");
}

#ifdef WITH_VULKAN
/* What SDL's own renderer makes of the same picture: today's presenter, on a surface instead of a window. */
static SDL_Surface *with_sdl(u32 w, u32 h, int ww, int wh, SDL_RendererLogicalPresentation fit, SDL_FRect *at) {
    SDL_Surface *s = SDL_CreateSurface(ww, wh, SDL_PIXELFORMAT_RGBA32), *out;
    SDL_Renderer *r = SDL_CreateSoftwareRenderer(s);
    SDL_Texture *t = SDL_CreateTexture(r, SDL_PIXELFORMAT_RGB24, SDL_TEXTUREACCESS_STREAMING, (int)w, (int)h);

    CHECK(t != NULL, "%s", SDL_GetError());
    SDL_SetTextureScaleMode(t, SDL_SCALEMODE_NEAREST);
    SDL_SetRenderLogicalPresentation(r, (int)w, (int)h, fit);
    CHECK(SDL_GetRenderLogicalPresentationRect(r, at), "%s", SDL_GetError());
    SDL_UpdateTexture(t, NULL, pic, (int)w * 3);
    SDL_RenderClear(r);
    SDL_RenderTexture(r, t, NULL, NULL);
    SDL_RenderPresent(r);
    out = SDL_ConvertSurface(s, SDL_PIXELFORMAT_RGBA32);
    CHECK(out != NULL, "%s", SDL_GetError());
    SDL_DestroyTexture(t);
    SDL_DestroyRenderer(r);
    SDL_DestroySurface(s);
    return out;
}

static double smooth(u32 w, u32 h, double x, double y, int c) {
    int x0 = (int)floor(x), y0 = (int)floor(y), i, j;
    double sum = 0;

    for (j = 0; j < 2; j++) {
        for (i = 0; i < 2; i++) {
            int xx = SDL_clamp(x0 + i, 0, (int)w - 1), yy = SDL_clamp(y0 + j, 0, (int)h - 1);

            sum += pic[(yy * (int)w + xx) * 3 + c] * (i ? x - x0 : 1 - (x - x0)) * (j ? y - y0 : 1 - (y - y0));
        }
    }
    return sum;
}

/* every pixel of the window as shown against the picture placed by SDL's own rectangle */
static void compare(u32 w, u32 h, int fit, int filter, int ww, int wh) {
    static const SDL_RendererLogicalPresentation sdl_fit[3] = {
        SDL_LOGICAL_PRESENTATION_LETTERBOX, SDL_LOGICAL_PRESENTATION_INTEGER_SCALE, SDL_LOGICAL_PRESENTATION_STRETCH};
    SDL_FRect f;
    SDL_Surface *sdl = with_sdl(w, h, ww, wh, sdl_fit[fit], &f);
    u32 sw = 0, sh = 0;
    const u8 *shown = vkpresent_test_shown(vkpresent_test_current(), &sw, &sh);
    int x0 = (int)floorf(f.x), y0 = (int)floorf(f.y), rw = (int)f.w, rh = (int)f.h, x, y, c;
    int whole = rw % (int)w == 0 && rh % (int)h == 0 && f.x == (float)x0 && f.y == (float)y0;

    CHECK(shown != NULL && sw == (u32)ww && sh == (u32)wh, "shown %ux%u in a %dx%d window", sw, sh, ww, wh);
    for (y = 0; y < wh; y++) {
        for (x = 0; x < ww; x++) {
            const u8 *got = shown + ((size_t)y * (size_t)ww + (size_t)x) * 4;
            int in = x >= x0 && y >= y0 && x < x0 + rw && y < y0 + rh;

            for (c = 0; c < 3; c++) {
                int want = 0, slack = 0;

                if (in && filter == PC_USER_FILTER_LINEAR) {
                    want = (int)lround(smooth(w, h, (x - x0 + 0.5) * w / rw - 0.5, (y - y0 + 0.5) * h / rh - 0.5, c));
                    slack = 3;      /* a GPU weighs texels in 1/256 steps */
                } else if (in) {
                    want = pic[((2 * (y - y0) + 1) * (int)h / (2 * rh) * (int)w + (2 * (x - x0) + 1) * (int)w / (2 * rw)) * 3 + c];
                    if (whole) {    /* a whole factor: SDL's own pixels, no rounding in either */
                        const u8 *s = (const u8 *)sdl->pixels + y * sdl->pitch + x * 4;

                        CHECK(s[c] == got[c], "%ux%u in %dx%d fit %d at %d,%d: %d, SDL draws %d", w, h, ww, wh, fit, x, y, got[c], s[c]);
                    }
                }
                CHECK(abs(got[c] - want) <= slack, "%ux%u in %dx%d fit %d filter %d at %d,%d channel %d: %d, not %d", w, h, ww, wh,
                      fit, filter, x, y, c, got[c], want);
            }
        }
    }
    SDL_DestroySurface(sdl);
}

static void case_picture(void) {
    static const int sizes[][2] = {{320, 240}, {640, 480}, {641, 481}, {1000, 333}, {300, 700}, {200, 100}};
    static const u32 pics[][2] = {{320, 240}, {256, 240}, {512, 240}, {640, 480}};
    int fit, filter;
    u32 i, j, n = 0;

    vkpresent_test_capture(1);
    for (fit = 0; fit < 3; fit++) {
        static const int fits[3] = {PC_USER_FIT_4_3, PC_USER_FIT_INTEGER, PC_USER_FIT_STRETCH};

        for (filter = 0; filter < 2; filter++) {
            int f = filter ? PC_USER_FILTER_LINEAR : PC_USER_FILTER_NEAREST;
            PcVideo *v = open_window(fits[fit], f);

            for (i = 0; i < SDL_arraysize(sizes); i++) {
                CHECK(SDL_SetWindowSize(window(), sizes[i][0], sizes[i][1]), "%s", SDL_GetError());
                SDL_SyncWindow(window());
                for (j = 0; j < SDL_arraysize(pics); j++) {
                    fill(pics[j][0], pics[j][1], i * 16 + j + 1);
                    present(v, pics[j][0], pics[j][1]);
                    compare(pics[j][0], pics[j][1], fit, f, sizes[i][0], sizes[i][1]);
                    n++;
                }
            }
            pc_video_close(v);
        }
    }
    printf("compared %u pictures\n", n);
}

/* a new swapchain for a new size only; a window without area and one without a free image are no errors */
static void case_resize(void) {
    PcVideo *v;
    VkPresent *p;
    SDL_Window *win;
    u32 w, h, chains, i;

    vkpresent_test_capture(1);
    v = open_window(PC_USER_FIT_4_3, PC_USER_FILTER_NEAREST);
    p = vkpresent_test_current();
    win = window();
    CHECK(p != NULL && (SDL_GetWindowFlags(win) & SDL_WINDOW_VULKAN) != 0, "not on Vulkan");
    CHECK(SDL_GetRenderer(win) == NULL, "an SDL renderer beside it");
    fill(320, 240, 1);
    for (i = 0; i < 5; i++) present(v, 320, 240);
    CHECK(vkpresent_test_swapchains(p) == 1, "%u swapchains", vkpresent_test_swapchains(p));
    SDL_SetWindowSize(win, 800, 600);
    SDL_SyncWindow(win);
    for (i = 0; i < 5; i++) present(v, 320, 240);
    CHECK(vkpresent_test_swapchains(p) == 2, "%u swapchains", vkpresent_test_swapchains(p));
    compare(320, 240, 0, PC_USER_FILTER_NEAREST, 800, 600);
    CHECK(pc_video_set_fullscreen(v, 1, err, sizeof(err)) == 0, "%s", err);
    SDL_SyncWindow(win);
    present(v, 320, 240);
    {
        int fw, fh;

        SDL_GetWindowSizeInPixels(win, &fw, &fh);
        compare(320, 240, 0, PC_USER_FILTER_NEAREST, fw, fh);
        printf("full screen %dx%d\n", fw, fh);
    }
    CHECK(pc_video_set_fullscreen(v, 0, err, sizeof(err)) == 0, "%s", err);
    SDL_SyncWindow(win);
    present(v, 320, 240);
    CHECK(vkpresent_draw(p, pic, 320, 240, 0, 0) == 0, "%s", vkpresent_error(p));
    CHECK(vkpresent_show(p) == 0, "shown in a window without area: %s", vkpresent_error(p));
    chains = vkpresent_test_swapchains(p);
    vkpresent_test_faults(VKPRESENT_FAULT_ACQUIRE_OLD);
    present(v, 320, 240);       /* back from no area, and out of date in between */
    CHECK(vkpresent_test_swapchains(p) == chains + 2, "%u swapchains after %u", vkpresent_test_swapchains(p), chains);
    vkpresent_test_faults(VKPRESENT_FAULT_PRESENT_OLD);
    present(v, 320, 240);
    present(v, 320, 240);
    CHECK(vkpresent_test_swapchains(p) == chains + 3, "%u swapchains after %u", vkpresent_test_swapchains(p), chains);
    vkpresent_test_faults(VKPRESENT_FAULT_NO_IMAGE);
    present(v, 320, 240);
    present(v, 320, 240);
    CHECK(vkpresent_test_swapchains(p) == chains + 3 && vkpresent_test_current() == p, "a covered window restarted it");
    SDL_GetWindowSizeInPixels(win, (int *)&w, (int *)&h);
    compare(320, 240, 0, PC_USER_FILTER_NEAREST, (int)w, (int)h);
    pc_video_close(v);
}

/* a lost device and a lost surface are opened again once; lost again at once, or not to be opened, SDL's renderer goes on */
static void case_lost(u32 first, u32 second) {
    PcVideo *v;
    SDL_Window *win;
    u32 i;

    vkpresent_test_capture(1);
    v = open_window(PC_USER_FIT_4_3, PC_USER_FILTER_NEAREST);
    win = window();
    fill(320, 240, 7);
    for (i = 0; i < 3; i++) present(v, 320, 240);
    vkpresent_test_faults(first);
    present(v, 320, 240);
    if (second == 0) {
        CHECK(vkpresent_test_current() != NULL && SDL_GetRenderer(win) == NULL, "not started again");
        for (i = 0; i < 130; i++) present(v, 320, 240);
        compare(320, 240, 0, PC_USER_FILTER_NEAREST, 320, 240);
        vkpresent_test_faults(first);       /* long after the first loss: started again */
        present(v, 320, 240);
        CHECK(vkpresent_test_current() != NULL, "given up too early");
    } else {
        vkpresent_test_faults(second);
        present(v, 320, 240);
        CHECK(vkpresent_test_current() == NULL, "still on Vulkan");
        CHECK(SDL_GetRenderer(win) != NULL && window() == win, "no renderer on the window");
        for (i = 0; i < 3; i++) present(v, 320, 240);
        present(v, 256, 240);
    }
    pc_video_close(v);
}

#define MS 1000000ull

/* what a dump of the window gets for a new picture: 1 that picture, 0 none; an older picture is a failure */
static int dumped(PcVideo *v, u32 seed) {
    const u8 *px;
    u32 w = 0, h = 0, i;

    fill(320, 240, seed);
    present(v, 320, 240);
    px = pc_video_shown(v, &w, &h);
    if (px == NULL) {
        return 0;
    }
    CHECK(w == 320 && h == 240, "a window of %ux%u", w, h);
    for (i = 0; i < 320 * 240; i++) {
        CHECK(memcmp(px + i * 4, pic + i * 3, 3) == 0, "seed %u: pixel %u is of another picture", seed, i);
    }
    return 1;
}

static int player_show(VkPresent *p) {
    CHECK(vkpresent_draw(p, pic, 320, 240, 320, 240) == 0, "%s", vkpresent_error(p));
    return vkpresent_show(p);
}

/* How long the window system and the device are waited for. The delays are the presenter's test hook, never the machine's load. */
static void case_waits(void) {
    PcVideo *v;
    VkPresent *p;

    /* a player's window: 20 ms, none after a picture left out, and 2 s for the device */
    vkpresent_test_capture(0);
    v = open_window(PC_USER_FIT_4_3, PC_USER_FILTER_NEAREST);
    p = vkpresent_test_current();
    CHECK(p != NULL, "not on Vulkan");
    fill(320, 240, 1);
    vkpresent_test_slow(20 * MS, 0);
    CHECK(player_show(p) == 1, "an image after 20 ms was not waited for");
    vkpresent_test_slow(20 * MS + 1, 0);
    CHECK(player_show(p) == 0, "waited longer than 20 ms");
    vkpresent_test_slow(1, 0);
    CHECK(player_show(p) == 0, "waited after a picture left out");
    vkpresent_test_slow(0, 0);
    CHECK(player_show(p) == 1, "a free image was not taken");
    vkpresent_test_slow(20 * MS, 2000 * MS);
    CHECK(player_show(p) == 1, "the wait did not come back");
    vkpresent_test_slow(0, 2000 * MS + 1);
    CHECK(vkpresent_draw(p, pic, 320, 240, 320, 240) == -1, "waited longer than 2 s for the device");
    vkpresent_test_slow(0, 0);
    pc_video_close(v);

    /* a captured window (--dump-shown): 10 s, also after a picture left out, and 30 s for the device */
    vkpresent_test_capture(1);
    v = open_window(PC_USER_FIT_4_3, PC_USER_FILTER_NEAREST);
    CHECK(dumped(v, 2) == 1, "no picture");
    vkpresent_test_slow(10000 * MS, 0);
    CHECK(dumped(v, 3) == 1, "an image after 10 s was not waited for");
    vkpresent_test_slow(10000 * MS + 1, 0);
    CHECK(dumped(v, 4) == 0, "a picture that was left out was dumped");
    vkpresent_test_slow(10000 * MS, 0);
    CHECK(dumped(v, 5) == 1, "no long wait after a picture left out");
    vkpresent_test_slow(0, 30000 * MS);
    CHECK(dumped(v, 6) == 1 && dumped(v, 7) == 1, "the device was not waited for 30 s");
    vkpresent_test_slow(0, 30000 * MS + 1);
    CHECK(dumped(v, 8) == 0, "a device that does not answer gave a picture");
    vkpresent_test_slow(0, 0);
    pc_video_close(v);
}

/* A window that says it has no area while it is minimised (the stand-in loader's "minimised": 5 times): the pictures are left
 * out and no swapchain is asked for; then it has one again and gets its swapchain. */
static void case_minimised(void) {
    PcVideo *v = open_window(PC_USER_FIT_4_3, PC_USER_FILTER_NEAREST);
    VkPresent *p = vkpresent_test_current();
    u32 i;

    CHECK(p != NULL, "not on Vulkan");
    fill(320, 240, 5);
    for (i = 0; i < 5; i++) {
        present(v, 320, 240);
        CHECK(vkpresent_test_swapchains(p) == 0, "a swapchain without area (picture %u)", i);
    }
    for (i = 0; i < 5; i++) {
        present(v, 320, 240);
        CHECK(vkpresent_test_swapchains(p) == 1, "%u swapchains", vkpresent_test_swapchains(p));
    }
    CHECK(vkpresent_test_current() == p && SDL_GetRenderer(window()) == NULL, "restarted or given up");
    pc_video_close(v);
}

/* Vulkan starts, but the first picture cannot be shown: SDL's renderer goes on in the same window */
static void case_stops(void) {
    PcVideo *v = open_window(PC_USER_FIT_4_3, PC_USER_FILTER_NEAREST);
    SDL_Window *win = window();
    u32 i;

    CHECK(vkpresent_test_current() != NULL && SDL_GetRenderer(win) == NULL, "not on Vulkan");
    fill(320, 240, 9);
    for (i = 0; i < 3; i++) present(v, 320, 240);
    CHECK(vkpresent_test_current() == NULL && SDL_GetRenderer(win) != NULL && window() == win, "still on Vulkan");
    pc_video_close(v);
}

#include "../src/pc/features/options/option_table.h"
#ifdef TEST_FSR_SCALED
#include "pc_fsr_scaled.h"
#endif

/* One sequence, one presenter. Read raw RGB inputs and write back every swapchain pixel. */
static void case_fsr(void) {
    PcVideo *v;
    unsigned w, h, ww, wh, on, fail, count = 0;
    FILE *in = fopen("frames.in", "rb"), *out = fopen("frames.out", "wb");

    CHECK(in && out, "frame files");
    pc_option_start();
    vkpresent_test_capture(1);
    v = open_window(PC_USER_FIT_STRETCH, PC_USER_FILTER_NEAREST);
    while (fscanf(in, "%u %u %u %u %u %u", &w, &h, &ww, &wh, &on, &fail) == 6) {
        const u8 *shown;
        u32 sw = 0, sh = 0;
        size_t size = (size_t)w * h * 3;

        CHECK(fgetc(in) == '\n' && size && size <= sizeof(pic) && fread(pic, 1, size, in) == size, "bad input %u", count);
        CHECK(SDL_SetWindowSize(window(), (int)ww, (int)wh) && SDL_SyncWindow(window()), "%s", SDL_GetError());
        CHECK(pc_option_set(PC_OPT_UPSCALER, (int)on) == 0, "upscaler %u", on);
        if (fail) vkpresent_test_faults(VKPRESENT_FAULT_FSR(fail - 1));
        present(v, w, h);
        CHECK(vkpresent_test_current() != NULL, "Vulkan stopped at %u", count);
        shown = vkpresent_test_shown(vkpresent_test_current(), &sw, &sh);
        CHECK(shown && sw == ww && sh == wh, "frame %u: %ux%u wanted %ux%u", count, sw, sh, ww, wh);
        CHECK(fwrite(shown, 4, sw * sh, out) == sw * sh, "frame write %u", count);
        ++count;
    }
    CHECK(count && feof(in) && !ferror(in) && !fclose(out), "incomplete sequence");
    fclose(in);
    pc_video_close(v);
    printf("FSR frames %u\n", count);
}

#endif /* WITH_VULKAN */

/* the SDL renderer shows the picture: the switch is off, or Vulkan did not start */
static void case_sdl(void) {
    PcVideo *v = open_window(PC_USER_FIT_INTEGER, PC_USER_FILTER_LINEAR);
    SDL_Window *win = window();
    SDL_RendererLogicalPresentation fit = SDL_LOGICAL_PRESENTATION_DISABLED;

    fill(320, 240, 3);
    present(v, 320, 240);
    present(v, 256, 240);
    CHECK(SDL_GetRenderer(win) != NULL && (SDL_GetWindowFlags(win) & SDL_WINDOW_VULKAN) == 0, "not SDL's renderer");
    CHECK(SDL_GetRenderLogicalPresentation(SDL_GetRenderer(win), NULL, NULL, &fit) && fit == SDL_LOGICAL_PRESENTATION_INTEGER_SCALE,
          "fit %d", (int)fit);
    pc_video_close(v);
}

int main(int argc, char **argv) {
    const char *name = argc == 2 ? argv[1] : "";

    if (strcmp(name, "sdl") == 0) case_sdl();
#ifdef WITH_VULKAN     /* the presenter's test hooks exist in a build with Vulkan only */
    else if (strcmp(name, "fsr") == 0) case_fsr();
#ifdef TEST_FSR_SCALED
    else if (strcmp(name, "scaled") == 0) case_scaled();
    else if (strcmp(name, "cost") == 0) case_cost();
#endif
    else if (strcmp(name, "picture") == 0) case_picture();
    else if (strcmp(name, "resize") == 0) case_resize();
    else if (strcmp(name, "waits") == 0) case_waits();
    else if (strcmp(name, "minimised") == 0) case_minimised();
    else if (strcmp(name, "stops") == 0) case_stops();
    else if (strcmp(name, "device-lost") == 0) case_lost(VKPRESENT_FAULT_DEVICE_LOST, 0);
    else if (strcmp(name, "surface-lost") == 0) case_lost(VKPRESENT_FAULT_SURFACE_LOST, 0);
    else if (strcmp(name, "lost-twice") == 0) case_lost(VKPRESENT_FAULT_DEVICE_LOST, VKPRESENT_FAULT_DEVICE_LOST);
    else if (strcmp(name, "lost-for-good") == 0) case_lost(VKPRESENT_FAULT_NO_IMAGE, VKPRESENT_FAULT_DEVICE_LOST | VKPRESENT_FAULT_OPEN);
#endif
    else CHECK(0, "no case \"%s\"", name);
    puts("vkpresent: PASS");
    return 0;
}
