/* FSR 1's test program (tests/test_fsr1.py), without game data:
 *     pc_fsr1 filter IN.ppm W H OUT.ppm           the filter alone, on one thread, in uneven shares of rows
 *     pc_fsr1 time IN.ppm W H                     its cost on one thread, and in the window's present
 *     pc_fsr1 window SCALE FIT FILTER STEP...     the window on SDL's dummy video driver; the steps are below
 * Pictures are binary PPM files. */
#include "../src/pc/features/fsr1/fsr1.h"
#include "../src/pc/features/options/option_table.h"
#include "pad.h"
#include "video.h"

#include <SDL3/SDL.h>
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static const char *save; /* where the next present's window goes */
static int fail;         /* textures wider than 320 cannot be made */

/* the game's controller (src/pc/runtime/pad.c) is not here */
PcPadSource pc_pad_set_source(PcPadSource source) {
    (void)source;
    return NULL;
}

static u8 *read_ppm(const char *name, int *w, int *h) {
    FILE *f = fopen(name, "rb");
    u8 *rgb;

    assert(f != NULL && fscanf(f, "P6 %d %d 255", w, h) == 2 && fgetc(f) == '\n');
    rgb = malloc((size_t)*w * (size_t)*h * 3);
    assert(fread(rgb, 3, (size_t)*w * (size_t)*h, f) == (size_t)*w * (size_t)*h);
    fclose(f);
    return rgb;
}

/* words of 0xFFRRGGBB */
static void write_ppm(const char *name, const void *pixels, size_t pitch, int w, int h) {
    FILE *f = fopen(name, "wb");
    int x, y;

    assert(f != NULL);
    fprintf(f, "P6 %d %d 255\n", w, h);
    for (y = 0; y < h; y++) {
        const u32 *row = (const u32 *)((const u8 *)pixels + pitch * (size_t)y);

        for (x = 0; x < w; x++) {
            u8 rgb[3] = {(u8)(row[x] >> 16), (u8)(row[x] >> 8), (u8)row[x]};

            assert(row[x] >> 24 == 0xFF);
            fwrite(rgb, 3, 1, f);
        }
    }
    assert(fclose(f) == 0);
}

SDL_Texture *__real_SDL_CreateTexture(SDL_Renderer *, SDL_PixelFormat, SDL_TextureAccess, int, int);
SDL_Texture *__wrap_SDL_CreateTexture(SDL_Renderer *r, SDL_PixelFormat format, SDL_TextureAccess access, int w, int h) {
    if (fail && w > 320) {
        SDL_SetError("injected: too large");
        return NULL;
    }
    return __real_SDL_CreateTexture(r, format, access, w, h);
}

bool __real_SDL_RenderPresent(SDL_Renderer *);
bool __wrap_SDL_RenderPresent(SDL_Renderer *r) {
    if (save != NULL) {
        SDL_RendererLogicalPresentation fit;
        SDL_Surface *raw, *s;
        int w, h;

        assert(SDL_GetRenderLogicalPresentation(r, &w, &h, &fit));
        assert(SDL_SetRenderLogicalPresentation(r, 0, 0, SDL_LOGICAL_PRESENTATION_DISABLED));
        raw = SDL_RenderReadPixels(r, NULL);
        assert(raw != NULL && SDL_SetRenderLogicalPresentation(r, w, h, fit));
        s = SDL_ConvertSurface(raw, SDL_PIXELFORMAT_XRGB8888);
        assert(s != NULL);
        for (int i = 0; i < s->h; i++) {
            for (int j = 0; j < s->w; j++) ((u32 *)((u8 *)s->pixels + s->pitch * i))[j] |= 0xFF000000u;
        }
        write_ppm(save, s->pixels, (size_t)s->pitch, s->w, s->h);
        SDL_DestroySurface(s);
        SDL_DestroySurface(raw);
        save = NULL;
    }
    return __real_SDL_RenderPresent(r);
}

static void set_upscaler(const char *value) {
    pc_option_set(PC_OPT_UPSCALER, pc_option_parse(PC_OPT_UPSCALER, value));
}

static PcVideo *open_window(int scale, const char *fit, const char *filter) {
    static PcUserConfig config;
    char err[256];
    PcVideo *v;

    strcpy(config.renderer, "software");
    config.fit = strcmp(fit, "integer") == 0 ? PC_USER_FIT_INTEGER : strcmp(fit, "stretch") == 0 ? PC_USER_FIT_STRETCH : config.fit;
    if (strcmp(filter, "linear") == 0) config.filter = PC_USER_FILTER_LINEAR;
    SDL_setenv_unsafe("SDL_VIDEO_DRIVER", "dummy", 1);
    v = pc_video_open_player(scale, 0, &config, 0, err, sizeof(err));
    if (v == NULL) fprintf(stderr, "%s\n", err);
    assert(v != NULL);
    return v;
}

static void resize(PcVideo *v, int w, int h) {
    SDL_Window **all = SDL_GetWindows(NULL);

    assert(all != NULL && SDL_SetWindowSize(all[0], w, h));
    SDL_SyncWindow(all[0]);
    SDL_free(all);
    assert(pc_video_pump(v) == 0);
}

static void present(PcVideo *v, const u8 *rgb, int w, int h) {
    char err[256];

    if (pc_video_present(v, rgb, (u32)w, (u32)h, err, sizeof(err)) != 0) {
        fprintf(stderr, "present: %s\n", err);
        abort();
    }
}

static double average_ms(PcVideo *v, u8 *rgb, int w, int h, int frames, int changing) {
    Uint64 start;
    int i;

    present(v, rgb, w, h);
    start = SDL_GetTicksNS();
    for (i = 0; i < frames; i++) {
        if (changing) rgb[(i * 7) % (w * h * 3)] ^= 0x55;
        present(v, rgb, w, h);
    }
    return (double)(SDL_GetTicksNS() - start) / 1e6 / frames;
}

static int time_it(char **argv) {
    int w, h, out_w = atoi(argv[3]), out_h = atoi(argv[4]), i;
    u8 *rgb = read_ppm(argv[2], &w, &h);
    u32 *out = malloc((size_t)out_w * (size_t)out_h * 4);
    PcFsr1 *f = pc_fsr1_new(w, h, out_w, out_h, 1);
    PcVideo *v;
    Uint64 start = SDL_GetTicksNS();
    double off;

    for (i = 0; i < 10; i++) {
        pc_fsr1_picture(f, rgb);
        pc_fsr1_rows(f, 0, 0, out_h, out, (size_t)out_w * 4);
    }
    printf("%dx%d to %dx%d, %d CPUs: one thread %.2f ms", w, h, out_w, out_h, SDL_GetNumLogicalCPUCores(), (double)(SDL_GetTicksNS() - start) / 1e6 / 10);
    pc_fsr1_free(f);
    v = open_window(1, "4:3", "nearest");
    resize(v, out_w, out_h);
    off = average_ms(v, rgb, w, h, 60, 1);
    set_upscaler("fsr1");
    printf("; present, software renderer: off %.2f ms, on %.2f ms, on with an unchanged picture %.2f ms\n", off,
           average_ms(v, rgb, w, h, 60, 1), average_ms(v, rgb, w, h, 60, 0));
    pc_video_close(v);
    free(out);
    free(rgb);
    return 0;
}

int main(int argc, char **argv) {
    int w = 0, h = 0, i;
    u8 *rgb = NULL;
    PcVideo *v;

    pc_fsr1_install();
    pc_option_start();
    if (argc == 5 && strcmp(argv[1], "time") == 0) return time_it(argv);
    if (argc == 6 && strcmp(argv[1], "filter") == 0) {
        int out_w = atoi(argv[3]), out_h = atoi(argv[4]), first, share = 1;
        u32 *out = malloc((size_t)out_w * (size_t)out_h * 4);
        PcFsr1 *f;

        rgb = read_ppm(argv[2], &w, &h);
        f = pc_fsr1_new(w, h, out_w, out_h, 2);
        pc_fsr1_picture(f, rgb);
        for (first = 0; first < out_h; first += share, share = share % 7 + 1) {
            pc_fsr1_rows(f, first & 1, first, first + share < out_h ? first + share : out_h, out, (size_t)out_w * 4);
        }
        write_ppm(argv[5], out, (size_t)out_w * 4, out_w, out_h);
        pc_fsr1_free(f);
        free(out);
        free(rgb);
        return 0;
    }
    assert(argc > 5 && strcmp(argv[1], "window") == 0);
    v = open_window(atoi(argv[2]), argv[3], argv[4]);
    for (i = 5; i < argc; i++) {
        char err[256];

        if (strcmp(argv[i], "picture") == 0) {
            free(rgb);
            rgb = read_ppm(argv[++i], &w, &h);
        } else if (strcmp(argv[i], "upscaler") == 0) {
            set_upscaler(argv[++i]);
        } else if (strcmp(argv[i], "size") == 0) {
            resize(v, atoi(argv[i + 1]), atoi(argv[i + 2]));
            i += 2;
        } else if (strcmp(argv[i], "fullscreen") == 0) {
            assert(pc_video_set_fullscreen(v, atoi(argv[++i]), err, sizeof(err)) == 0);
            assert(pc_video_pump(v) == 0);
        } else if (strcmp(argv[i], "fail") == 0) {
            fail = atoi(argv[++i]);
        } else if (strcmp(argv[i], "reason") == 0) {
            const char *why = pc_option_value_reason(PC_OPT_UPSCALER, 1);

            printf("%d %s\n", pc_option(PC_OPT_UPSCALER), why != NULL ? why : "-");
        } else {
            assert(strcmp(argv[i], "show") == 0);
            save = argv[++i];
            present(v, rgb, w, h);
        }
    }
    pc_video_close(v);
    free(rgb);
    return 0;
}
