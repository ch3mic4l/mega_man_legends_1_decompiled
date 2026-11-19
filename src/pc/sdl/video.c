/* The SDL3 window (video.h). */
#include "video.h"

#include "pad_sdl.h"

#include <SDL3/SDL.h>

#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#if defined(__unix__) || defined(__APPLE__)
#include <sys/wait.h>
#include <unistd.h>
#endif

#define FRAME_NS (1000000000ull / 60u)
#define MIN_PRESENT_NS 15000000ull
#define MAX_LAG_NS (2 * FRAME_NS)
#define PRESENT_HISTORY 8
#define WINDOW_W 320
#define WINDOW_H 240

struct PcVideo {
    SDL_Window *window;
    SDL_Renderer *renderer;
    SDL_Texture *texture;
    u32 tex_w, tex_h;
    u8 *last;               /* the picture of the last present */
    u32 last_w, last_h;
    int pace, quit, pad;
    Uint64 next_ns, last_ns;   /* absolute deadline and last completion */
    Uint64 present_cost_ns[PRESENT_HISTORY];
    u32 reanchors;
    Uint64 late_ns;            /* pc_video_set_late: delays one present, then re-anchors (counted), without paying back the delay */
    u32 presented;
    int measure;
    PcVideoTiming timing;
};

static void set_err(char *err, size_t n, const char *fmt, ...) __attribute__((format(printf, 3, 4)));

static void set_err(char *err, size_t n, const char *fmt, ...) {
    va_list ap;

    if (err != NULL && n != 0) {
        va_start(ap, fmt);
        vsnprintf(err, n, fmt, ap);
        va_end(ap);
    }
}

/* Xlib can exit inside GLX setup, before SDL can return a failure. Probe before
 * the parent starts SDL (and its threads), so that exit cannot kill the player. */
static int probe_video(void) {
#if defined(__unix__) || defined(__APPLE__)
    /* Card state is still clean here; inherited atexit handlers must have no work. */
    fflush(NULL);
    pid_t child = fork();
    int status;
    if (child == 0) {
        SDL_Window *window = NULL;
        SDL_Renderer *renderer = NULL;
        int ok = SDL_Init(SDL_INIT_VIDEO) && SDL_CreateWindowAndRenderer(
            "Video probe", WINDOW_W, WINDOW_H, SDL_WINDOW_HIDDEN, &window, &renderer);
        _exit(ok ? 0 : 1);
    }
    if (child < 0) return 0;
    while (waitpid(child, &status, 0) < 0) {
        if (errno != EINTR) return 0;
    }
    return WIFEXITED(status) && WEXITSTATUS(status) == 0;
#else
    return 1; /* Windows has no GLX fatal-exit path. */
#endif
}

PcVideo *pc_video_open(int scale, int pace, char *err, size_t err_size) {
    PcVideo *v;
    int probe_failed;

    if (scale < 1 || scale > 8) {
        set_err(err, err_size, "the window scale %d is not in 1..8", scale);
        return NULL;
    }
    v = calloc(1, sizeof(*v));
    if (v == NULL) {
        set_err(err, err_size, "out of memory");
        return NULL;
    }
    v->pace = pace;
    probe_failed = !probe_video();
    if (probe_failed) SDL_SetHintWithPriority(SDL_HINT_VIDEO_FORCE_EGL, "1", SDL_HINT_OVERRIDE);
    if (!SDL_Init(SDL_INIT_VIDEO | SDL_INIT_GAMEPAD)) {
        set_err(err, err_size, "SDL_Init: %s", SDL_GetError());
        free(v);
        return NULL;
    }
    /* Reinitialise video after a failed backend: X11 may otherwise retain its GLX selection. */
    for (int attempt = 0; attempt < 3; attempt++) {
        if (attempt) {
            SDL_DestroyRenderer(v->renderer);
            SDL_DestroyWindow(v->window);
            v->renderer = NULL;
            v->window = NULL;
            SDL_QuitSubSystem(SDL_INIT_VIDEO);
            SDL_SetHintWithPriority(SDL_HINT_VIDEO_FORCE_EGL, "1", SDL_HINT_OVERRIDE);
            if (attempt == 2) SDL_SetHintWithPriority(SDL_HINT_RENDER_DRIVER, "software", SDL_HINT_OVERRIDE);
            if (!SDL_InitSubSystem(SDL_INIT_VIDEO)) continue;
        }
        if (SDL_CreateWindowAndRenderer("Mega Man Legends (PC port)", WINDOW_W * scale, WINDOW_H * scale,
                                       SDL_WINDOW_RESIZABLE, &v->window, &v->renderer)) {
            fprintf(stderr, "pc_game: video=%s renderer=%s startup=%s\n", SDL_GetCurrentVideoDriver(),
                    SDL_GetRendererName(v->renderer), attempt == 0 && !probe_failed ? "default" : attempt < 2 ? "EGL" : "software/EGL");
            break;
        }
    }
    if (!v->renderer) {
        set_err(err, err_size, "cannot create the window: %s", SDL_GetError());
        SDL_DestroyWindow(v->window);
        SDL_Quit();
        free(v);
        return NULL;
    }
    SDL_SetRenderVSync(v->renderer, 0);     /* paced by pc_video_present, not by the display */
    if (pc_pad_sdl_init() != 0) {
        set_err(err, err_size, "the pad input could not start: %s", SDL_GetError());
        SDL_DestroyRenderer(v->renderer);
        SDL_DestroyWindow(v->window);
        SDL_Quit();
        free(v);
        return NULL;
    }
    v->pad = 1;
    v->next_ns = SDL_GetTicksNS();
    return v;
}

int pc_video_set_fullscreen(PcVideo *v, int fullscreen, char *err, size_t err_size) {
    if (!SDL_SetWindowFullscreen(v->window, fullscreen != 0)) {
        set_err(err, err_size, "cannot change fullscreen: %s", SDL_GetError());
        return -1;
    }
    return 0;
}

int pc_video_bind(int gamepad, u16 bit, const char *name) {
    return pc_pad_sdl_bind(gamepad, bit, name);
}

int pc_video_pump(PcVideo *v) {
    SDL_Event ev;

    SDL_UpdateGamepads();
    while (SDL_PollEvent(&ev)) {
        if (ev.type == SDL_EVENT_QUIT || ev.type == SDL_EVENT_WINDOW_CLOSE_REQUESTED ||
            (ev.type == SDL_EVENT_KEY_DOWN && ev.key.key == SDLK_ESCAPE)) {
            v->quit = 1;
        } else if ((ev.type == SDL_EVENT_KEY_DOWN || ev.type == SDL_EVENT_KEY_UP) && ev.key.scancode == SDL_SCANCODE_F11) {
            if (ev.type == SDL_EVENT_KEY_DOWN && !ev.key.repeat) {
                char err[256];
                if (pc_video_set_fullscreen(v, !(SDL_GetWindowFlags(v->window) & SDL_WINDOW_FULLSCREEN), err, sizeof(err)) != 0) {
                    fprintf(stderr, "pc_game: %s\n", err);
                }
            }
        } else {
            pc_pad_sdl_handle_event(&ev);
        }
    }
    return v->quit;
}

int pc_video_present(PcVideo *v, const u8 *rgb, u32 w, u32 h, char *err, size_t err_size) {
    size_t bytes = (size_t)w * h * 3;
    Uint64 begin = v->measure ? SDL_GetTicksNS() : 0, waited = 0;
    Uint64 present_start = 0;

    if (w < 1 || h < 1) {
        set_err(err, err_size, "an empty picture");
        return -1;
    }
    if (v->texture == NULL || v->tex_w != w || v->tex_h != h) {
        if (v->texture != NULL) {
            SDL_DestroyTexture(v->texture);
        }
        v->texture = SDL_CreateTexture(v->renderer, SDL_PIXELFORMAT_RGB24, SDL_TEXTUREACCESS_STREAMING, (int)w, (int)h);
        if (v->texture == NULL) {
            set_err(err, err_size, "cannot create the %ux%u texture: %s", w, h, SDL_GetError());
            return -1;
        }
        SDL_SetTextureScaleMode(v->texture, SDL_SCALEMODE_NEAREST);
        SDL_SetRenderLogicalPresentation(v->renderer, (int)w, (int)h, SDL_LOGICAL_PRESENTATION_LETTERBOX);
        v->tex_w = w;
        v->tex_h = h;
    }
    {
        u8 *copy = realloc(v->last, bytes);

        if (copy == NULL) {
            set_err(err, err_size, "out of memory");
            return -1;
        }
        v->last = copy;
        memcpy(v->last, rgb, bytes);
        v->last_w = w;
        v->last_h = h;
    }
    if (!SDL_UpdateTexture(v->texture, NULL, rgb, (int)(w * 3)) || !SDL_RenderClear(v->renderer) ||
        !SDL_RenderTexture(v->renderer, v->texture, NULL, NULL)) {
        set_err(err, err_size, "drawing the picture: %s", SDL_GetError());
        return -1;
    }
    if (v->pace) {
        Uint64 now = SDL_GetTicksNS();
        Uint64 due = v->next_ns;

        if (v->presented != 0) {
            /* Use the shortest recent present so a one-off stall cannot pull the next start forward. */
            Uint64 typical = MIN_PRESENT_NS;
            for (unsigned i = 0; i < PRESENT_HISTORY && i < v->presented; i++) {
                typical = SDL_min(typical, v->present_cost_ns[i]);
            }
            due = SDL_max(due, v->last_ns + (MIN_PRESENT_NS - typical));
        }
        if (due > now) {
            SDL_DelayNS(due - now);
        }
        if (v->late_ns != 0) {
            /* The measured-run hook re-anchors once; its synthetic delay is never paid back. */
            SDL_DelayNS(v->late_ns);
        }
        present_start = SDL_GetTicksNS();
        if (v->measure) waited = present_start - now;
    }
    if (!SDL_RenderPresent(v->renderer)) {
        set_err(err, err_size, "presenting the picture: %s", SDL_GetError());
        return -1;
    }
    v->last_ns = SDL_GetTicksNS();
    if (v->pace) {
        v->present_cost_ns[v->presented % PRESENT_HISTORY] = v->last_ns - present_start;
    }
    v->presented++;
    /* Keep the absolute schedule through ordinary present cost and sleep jitter. */
    if (v->presented == 1 || v->late_ns || v->last_ns > v->next_ns + MAX_LAG_NS) {
        if (v->presented > 1) v->reanchors++;
        v->next_ns = v->last_ns + FRAME_NS;
    } else {
        v->next_ns += FRAME_NS;
    }
    v->late_ns = 0;
    if (v->measure) {
        v->timing.present_ns = v->last_ns;
        v->timing.draw_ns = v->timing.present_ns - begin - waited;
        v->timing.wait_ns = waited;
        v->timing.reanchors = v->reanchors;
    }
    return 0;
}

void pc_video_measure(PcVideo *v) {
    v->measure = 1;
    fprintf(stderr, "pc_game: perf video=%s renderer=%s vsync=0 target=60Hz\n",
            SDL_GetCurrentVideoDriver(), SDL_GetRendererName(v->renderer));
}

PcVideoTiming pc_video_timing(const PcVideo *v) {
    return v->timing;
}

void pc_video_set_late(PcVideo *v, uint64_t ns) {
    v->late_ns = ns;
}

const u8 *pc_video_last(const PcVideo *v, u32 *w, u32 *h) {
    if (v->last == NULL) {
        return NULL;
    }
    *w = v->last_w;
    *h = v->last_h;
    return v->last;
}

u32 pc_video_presented(const PcVideo *v) {
    return v->presented;
}

void pc_video_close(PcVideo *v) {
    if (v == NULL) {
        return;
    }
    if (v->pad) {
        pc_pad_sdl_quit();
    }
    if (v->texture != NULL) {
        SDL_DestroyTexture(v->texture);
    }
    SDL_DestroyRenderer(v->renderer);
    SDL_DestroyWindow(v->window);
    SDL_Quit();
    free(v->last);
    free(v);
}
