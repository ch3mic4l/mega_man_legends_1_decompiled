/* The SDL3 window (video.h). */
#include "video.h"

#include "app_identity.h"
#include "fsr1_sdl.h"
#include "pad_sdl.h"
#include "../features/input/bind.h"
#include "../features/input/input_sdl.h"
#include "../features/options/option_table.h"
#include "video_vk.h"
#include "overlay_sdl.h"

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
#define UNPACED_NS (1000000000ull / 30u)
#define PRESENT_HISTORY 8
#define WINDOW_W 320
#define WINDOW_H 240

/* The single game window supplies the play timer's wall clock. */
static Uint64 background_ms;

uint64_t pc_video_ticks_ms(void) {
    return SDL_GetTicks() - background_ms;
}

/* Exercise the real event pump from a scripted window run. */
int pc_video_test_close(void) {
    SDL_Event event = {0};
    event.type = SDL_EVENT_WINDOW_CLOSE_REQUESTED;
    return SDL_PushEvent(&event);
}

struct PcVideo {
    SDL_Window *window;
    SDL_Renderer *renderer;
    SDL_Texture *texture;
    PcVideoVk *vk;             /* the Vulkan presenter in place of renderer and texture; NULL: the SDL renderer */
    bool vk_window;            /* create_window makes only the window, hidden, for the Vulkan presenter */
    SDL_ScaleMode filter;
    SDL_RendererLogicalPresentation fit;
    u32 tex_w, tex_h;
    u8 *last;               /* the picture of the last present */
    u32 last_w, last_h;
    const PcOverlay *overlay;  /* drawn over the picture; NULL or empty: nothing */
    PcVideoArea area;          /* pc_video_set_area: where the next picture lies in the Vulkan GPU's VRAM */
    bool has_area;
    bool had_focus, minimized, redraw;
    u32 direct;                /* pc_video_direct */
    PcOverlaySdl overlay_sdl;
    int pace, unpaced, quit, pad, escape, escape_down, unfocused;
    int pace_kept;             /* pace, while unpaced has it at 0 */
    Uint64 next_ns, last_ns;   /* absolute deadline and last completion */
    Uint64 present_cost_ns[PRESENT_HISTORY];
    u32 reanchors;
    Uint64 late_ns;            /* pc_video_set_late: delays one present, then re-anchors (counted), without paying back the delay */
    u32 presented;
    int measure;
    PcVideoTiming timing;
    PcFsr1Sdl *fsr1;           /* the upscaler while it is in use */
};

static void (*scale_step)(int delta);   /* pc_video_scale_keys */
static bool window_trace;               /* MML_WINDOW_TRACE=1: a developer's trace of the window and its swapchain on stderr */

static void set_err(char *err, size_t n, const char *fmt, ...) __attribute__((format(printf, 3, 4)));

static void set_err(char *err, size_t n, const char *fmt, ...) {
    va_list ap;

    if (err != NULL && n != 0) {
        va_start(ap, fmt);
        vsnprintf(err, n, fmt, ap);
        va_end(ap);
    }
}

int pc_user_renderer_available(const char *name) {
    if (strcmp(name, "auto") == 0 || strcmp(name, "software") == 0) return 1;
    for (int i = 0; i < SDL_GetNumRenderDrivers(); i++) {
        if (strcmp(name, SDL_GetRenderDriver(i)) == 0) return 1;
    }
    return 0;
}

static bool create_window(PcVideo *v, int scale, int monitor, SDL_DisplayID *display, bool *warned) {
    const char *title = PC_APP_TITLE;
    int w = WINDOW_W * scale, h = WINDOW_H * scale;
    *display = 0;

    if (monitor != 0) {
        int count = 0;
        SDL_DisplayID *displays = SDL_GetDisplays(&count);
        if (displays != NULL && monitor > 0 && monitor <= count) *display = displays[monitor - 1];
        SDL_free(displays);
        if (!*display && !*warned) {
            fprintf(stderr, "pc_game: display %d is unavailable; using the primary display\n", monitor);
            *warned = true;
        }
    }
    if (!*display && !v->vk_window) {
        return SDL_CreateWindowAndRenderer(title, w, h, SDL_WINDOW_RESIZABLE, &v->window, &v->renderer);
    }

    SDL_PropertiesID props = SDL_CreateProperties();
    int position = *display ? (int)SDL_WINDOWPOS_CENTERED_DISPLAY(*display) : (int)SDL_WINDOWPOS_UNDEFINED;
    if (!props) return false;
    if (SDL_SetStringProperty(props, SDL_PROP_WINDOW_CREATE_TITLE_STRING, title) &&
        SDL_SetNumberProperty(props, SDL_PROP_WINDOW_CREATE_WIDTH_NUMBER, w) &&
        SDL_SetNumberProperty(props, SDL_PROP_WINDOW_CREATE_HEIGHT_NUMBER, h) &&
        SDL_SetNumberProperty(props, SDL_PROP_WINDOW_CREATE_X_NUMBER, position) &&
        SDL_SetNumberProperty(props, SDL_PROP_WINDOW_CREATE_Y_NUMBER, position) &&
        SDL_SetBooleanProperty(props, SDL_PROP_WINDOW_CREATE_RESIZABLE_BOOLEAN, true) &&
        SDL_SetBooleanProperty(props, SDL_PROP_WINDOW_CREATE_HIDDEN_BOOLEAN, true) &&
        (!v->vk_window || SDL_SetBooleanProperty(props, SDL_PROP_WINDOW_CREATE_VULKAN_BOOLEAN, true))) {
        v->window = SDL_CreateWindowWithProperties(props);
    }
    SDL_DestroyProperties(props);
    if (!v->window) return false;
    if (v->vk_window) return true;
    v->renderer = SDL_CreateRenderer(v->window, NULL);
    if (!v->renderer) return false;
    SDL_ShowWindow(v->window);
    SDL_SyncWindow(v->window);
    return true;
}

/* The developer switch's start: the window with the Vulkan presenter, or one line and neither, and the SDL renderer's start follows. */
static void open_vulkan(PcVideo *v, int scale, int monitor, SDL_DisplayID *display, bool *warned) {
    char why[512];

    v->vk_window = true;
    if (create_window(v, scale, monitor, display, warned)) {
        v->vk = pc_video_vk_open(v->window, v->filter, v->fit, why, sizeof(why));
    } else {
        snprintf(why, sizeof(why), "%s", SDL_GetError());
    }
    v->vk_window = false;
    if (v->vk != NULL) {
        SDL_ShowWindow(v->window);
        SDL_SyncWindow(v->window);
        fprintf(stderr, "pc_game: video=%s renderer=vulkan (%s)\n", SDL_GetCurrentVideoDriver(), pc_video_vk_device(v->vk));
        return;
    }
    fprintf(stderr, "pc_game: Vulkan cannot start: %s; using the standard renderer\n", why);
    SDL_DestroyWindow(v->window);
    v->window = NULL;
}

/* The Vulkan presenter gave up while the game runs: the same window goes on with the SDL renderer. 0, or -1 with a message. */
static int leave_vulkan(PcVideo *v, const char *why, char *err, size_t err_size) {
    fprintf(stderr, "pc_game: Vulkan stopped: %s; using the standard renderer\n", why);
    pc_video_vk_close(v->vk);
    v->vk = NULL;
    v->renderer = SDL_CreateRenderer(v->window, NULL);
    if (v->renderer == NULL) {
        set_err(err, err_size, "no renderer after Vulkan stopped: %s", SDL_GetError());
        return -1;
    }
    SDL_SetRenderVSync(v->renderer, 0);
    return 0;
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

static void take_picture_settings(PcVideo *v, PcUserFit fit, PcUserFilter filter) {
    v->filter = filter == PC_USER_FILTER_LINEAR ? SDL_SCALEMODE_LINEAR : SDL_SCALEMODE_NEAREST;
    v->fit = fit == PC_USER_FIT_INTEGER ? SDL_LOGICAL_PRESENTATION_INTEGER_SCALE
             : fit == PC_USER_FIT_STRETCH ? SDL_LOGICAL_PRESENTATION_STRETCH : SDL_LOGICAL_PRESENTATION_LETTERBOX;
}

PcVideo *pc_video_open_player(int scale, int pace, const PcUserConfig *config, int fullscreen, char *err, size_t err_size) {
    PcVideo *v;
    int probe_failed;
    bool warned = false;
    SDL_DisplayID display = 0;

    if (scale < 1 || scale > 8) {
        set_err(err, err_size, "the window scale %d is not in 1..8", scale);
        return NULL;
    }
    {
        const char *trace = getenv("MML_WINDOW_TRACE");

        window_trace = trace != NULL && strcmp(trace, "1") == 0;
        vkpresent_trace(window_trace);
    }
    v = calloc(1, sizeof(*v));
    if (v == NULL) {
        set_err(err, err_size, "out of memory");
        return NULL;
    }
    v->pace = pace;
    take_picture_settings(v, PC_USER_FIT_4_3, PC_USER_FILTER_NEAREST);
    if (config != NULL) {
        take_picture_settings(v, config->fit, config->filter);
        if (strcmp(config->renderer, "auto") != 0) {
            SDL_SetHintWithPriority(SDL_HINT_RENDER_DRIVER, config->renderer, SDL_HINT_DEFAULT);
        }
    }
    pc_app_identity_init();    /* before the first window: the desktop's name for it (app_identity.h) */
    probe_failed = !probe_video();
    if (probe_failed) SDL_SetHintWithPriority(SDL_HINT_VIDEO_FORCE_EGL, "1", SDL_HINT_OVERRIDE);
    if (!SDL_Init(SDL_INIT_VIDEO | SDL_INIT_GAMEPAD)) {
        set_err(err, err_size, "SDL_Init: %s", SDL_GetError());
        free(v);
        return NULL;
    }
    if (pc_video_vk_wanted()) open_vulkan(v, scale, config != NULL ? config->monitor : 0, &display, &warned);
    /* Reinitialise video after a failed backend: X11 may otherwise retain its GLX selection. */
    for (int attempt = 0; attempt < 3 && v->vk == NULL; attempt++) {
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
        if (create_window(v, scale, config != NULL ? config->monitor : 0, &display, &warned)) {
            fprintf(stderr, "pc_game: video=%s renderer=%s startup=%s\n", SDL_GetCurrentVideoDriver(),
                    SDL_GetRendererName(v->renderer), attempt == 0 && !probe_failed ? "default" : attempt < 2 ? "EGL" : "software/EGL");
            break;
        }
    }
    if (!v->renderer && !v->vk) {
        set_err(err, err_size, "cannot create the window: %s", SDL_GetError());
        SDL_DestroyWindow(v->window);
        SDL_Quit();
        free(v);
        return NULL;
    }
    pc_app_icon_set(v->window);
    if (v->renderer) SDL_SetRenderVSync(v->renderer, 0);     /* paced by pc_video_present, not by the display */
    if (pc_pad_sdl_init() != 0) {
        set_err(err, err_size, "the pad input could not start: %s", SDL_GetError());
        pc_video_vk_close(v->vk);
        SDL_DestroyRenderer(v->renderer);
        SDL_DestroyWindow(v->window);
        SDL_Quit();
        free(v);
        return NULL;
    }
    v->pad = 1;
    pc_input_attach(v->window);
    background_ms = 0;
    v->had_focus = (SDL_GetWindowFlags(v->window) & SDL_WINDOW_INPUT_FOCUS) != 0;
    v->next_ns = SDL_GetTicksNS();
    if (fullscreen) {
        char why[256];
        if (display) {
            /* SDL remembers the requested display for the subsequent fullscreen call, even when the window manager
             * controls the windowed position (as on Wayland). */
            int position = SDL_WINDOWPOS_CENTERED_DISPLAY(display);
            (void)SDL_SetWindowPosition(v->window, position, position);
        }
        if (pc_video_set_fullscreen(v, 1, why, sizeof(why)) != 0) {
            fprintf(stderr, "pc_game: fullscreen unavailable: %s; staying windowed\n", why);
        }
    }
    return v;
}

PcVideo *pc_video_open(int scale, int pace, char *err, size_t err_size) {
    return pc_video_open_player(scale, pace, NULL, 0, err, err_size);
}

int pc_video_set_fullscreen(PcVideo *v, int fullscreen, char *err, size_t err_size) {
    if (!SDL_SetWindowFullscreen(v->window, fullscreen != 0)) {
        set_err(err, err_size, "cannot change fullscreen: %s", SDL_GetError());
        return -1;
    }
    return 0;
}

int pc_video_fullscreen(const PcVideo *v) {
    return (SDL_GetWindowFlags(v->window) & SDL_WINDOW_FULLSCREEN) != 0;
}

void pc_video_set_picture(PcVideo *v, PcUserFit fit, PcUserFilter filter) {
    char why[512], err[256];

    take_picture_settings(v, fit, filter);
    if (v->texture != NULL) {
        SDL_SetTextureScaleMode(v->texture, v->filter);
        SDL_SetRenderLogicalPresentation(v->renderer, (int)v->tex_w, (int)v->tex_h, v->fit);
    }
    if (v->vk != NULL) { /* it takes both only when it starts */
        pc_video_vk_close(v->vk);
        v->vk = pc_video_vk_open(v->window, v->filter, v->fit, why, sizeof(why));
        if (v->vk == NULL && leave_vulkan(v, why, err, sizeof(err)) != 0) {
            fprintf(stderr, "pc_game: %s\n", err);
        }
    }
}

int pc_video_bind(int gamepad, u32 bit, const char *name) {
    return pc_pad_sdl_bind(gamepad, bit, name);
}

int pc_video_escape(PcVideo *v) {
    int edge = v->escape;
    v->escape = 0;
    return edge;
}

u16 pc_video_buttons(PcVideo *v) {
    return v->unfocused ? 0 : pc_pad_sdl_mask();
}

u16 pc_video_question_buttons(PcVideo *v) {
    u16 held = pc_video_buttons(v);
    /* The game clock is stopped. Let wheel bindings release between
     * notches while the confirmation is the only reader. */
    pc_input_vblank();
    return held;
}

/* MML_WINDOW_TRACE=1, for developers: every event of the window with the window's size and flags after it */
static void trace_event(const PcVideo *v, const SDL_Event *ev) {
    int w = 0, h = 0, pw = 0, ph = 0;

    if (ev->type < SDL_EVENT_WINDOW_FIRST || ev->type > SDL_EVENT_WINDOW_LAST || ev->type == SDL_EVENT_WINDOW_MOUSE_ENTER ||
        ev->type == SDL_EVENT_WINDOW_MOUSE_LEAVE) {
        return;
    }
    SDL_GetWindowSize(v->window, &w, &h);
    SDL_GetWindowSizeInPixels(v->window, &pw, &ph);
    fprintf(stderr, "pc_game: window trace: event 0x%x (%d, %d) at %llu ms: window %dx%d, %dx%d pixels, flags 0x%llx\n", (unsigned)ev->type,
            (int)ev->window.data1, (int)ev->window.data2, (unsigned long long)SDL_GetTicks(), w, h, pw, ph,
            (unsigned long long)SDL_GetWindowFlags(v->window));
}

int pc_video_pump(PcVideo *v) {
    bool pause = pc_option(PC_OPT_PAUSE_BACKGROUND);
    SDL_Event ev;

    SDL_UpdateGamepads();
    while (SDL_PollEvent(&ev)) {
        if (window_trace) trace_event(v, &ev);
        if (ev.type == SDL_EVENT_WINDOW_MINIMIZED) v->minimized = true;
        if (ev.type == SDL_EVENT_WINDOW_RESTORED) v->minimized = false;
        if (ev.type == SDL_EVENT_WINDOW_EXPOSED || ev.type == SDL_EVENT_WINDOW_PIXEL_SIZE_CHANGED ||
            ev.type == SDL_EVENT_WINDOW_RESTORED) v->redraw = true;
        if (ev.type == SDL_EVENT_WINDOW_FOCUS_GAINED) {
            v->had_focus = true;
            if (pause && v->unfocused) pc_bind_let_go();
        }
        if (pause && (v->unfocused || v->minimized) &&
            (ev.type == SDL_EVENT_KEY_DOWN || ev.type == SDL_EVENT_MOUSE_BUTTON_DOWN ||
             ev.type == SDL_EVENT_MOUSE_WHEEL || ev.type == SDL_EVENT_MOUSE_MOTION ||
             ev.type == SDL_EVENT_GAMEPAD_BUTTON_DOWN || ev.type == SDL_EVENT_GAMEPAD_AXIS_MOTION)) continue;
        if (pause && ev.type == SDL_EVENT_KEY_DOWN && ev.key.repeat) continue;
        if (pc_input_owns_key(&ev)) {
            pc_pad_sdl_handle_event(&ev);
            continue;
        }
        if (ev.type == SDL_EVENT_WINDOW_FOCUS_LOST) {
            v->unfocused = 1;
            v->escape = v->escape_down = 0;
        } else if (ev.type == SDL_EVENT_WINDOW_FOCUS_GAINED) {
            v->unfocused = 0;
        }
        if ((ev.type == SDL_EVENT_KEY_DOWN || ev.type == SDL_EVENT_KEY_UP) && ev.key.scancode == SDL_SCANCODE_ESCAPE) {
            if (ev.type == SDL_EVENT_KEY_DOWN && !ev.key.repeat && !v->escape_down && !v->unfocused) v->escape = 1;
            if (!ev.key.repeat) v->escape_down = ev.type == SDL_EVENT_KEY_DOWN;
        } else if (ev.type == SDL_EVENT_QUIT || ev.type == SDL_EVENT_WINDOW_CLOSE_REQUESTED) {
            v->quit = 1;
        } else if ((ev.type == SDL_EVENT_KEY_DOWN || ev.type == SDL_EVENT_KEY_UP) && ev.key.scancode == SDL_SCANCODE_F11) {
            if (ev.type == SDL_EVENT_KEY_DOWN && !ev.key.repeat) {
                char err[256];
                if (window_trace) fprintf(stderr, "pc_game: window trace: F11 at %llu ms\n", (unsigned long long)SDL_GetTicks());
                if (pc_video_set_fullscreen(v, !pc_video_fullscreen(v), err, sizeof(err)) != 0) {
                    fprintf(stderr, "pc_game: %s\n", err);
                }
            }
        } else if (scale_step != NULL && (ev.type == SDL_EVENT_KEY_DOWN || ev.type == SDL_EVENT_KEY_UP) &&
                   (ev.key.scancode == SDL_SCANCODE_F9 || ev.key.scancode == SDL_SCANCODE_F10)) {
            if (ev.type == SDL_EVENT_KEY_DOWN && !ev.key.repeat) scale_step(ev.key.scancode == SDL_SCANCODE_F10 ? 1 : -1);
        } else {
            pc_pad_sdl_handle_event(&ev);
        }
    }
    return v->quit;
}

int pc_video_background(const PcVideo *v) {
    /* A compositor may start us behind another window and never grant focus. */
    return v->had_focus && (v->unfocused || v->minimized);
}

int pc_video_wait_focus(PcVideo *v, char *err, size_t size) {
    Uint64 start = SDL_GetTicks();
    while (pc_video_background(v)) {
        if (v->redraw && !v->minimized && v->last) {
            v->redraw = false;
            if (pc_video_present(v, v->last, v->last_w, v->last_h, err, size)) return -1;
        }
        /* NULL leaves the event queued for the same dispatch as in play. */
        SDL_WaitEventTimeout(NULL, 250);
        if (pc_video_pump(v)) return 1;
    }
    pc_bind_let_go();
    background_ms += SDL_GetTicks() - start;
    v->next_ns = SDL_GetTicksNS();
    return 0;
}

int pc_video_present(PcVideo *v, const u8 *rgb, u32 w, u32 h, char *err, size_t err_size) {
    size_t bytes = (size_t)w * h * 3;
    Uint64 begin = v->measure ? SDL_GetTicksNS() : 0, waited = 0;
    Uint64 present_start = 0;
    char why[512];

    if (w < 1 || h < 1) {
        set_err(err, err_size, "an empty picture");
        return -1;
    }
    if (rgb != v->last && v->unpaced && SDL_GetTicksNS() - v->last_ns < UNPACED_NS) {
        return 0;
    }
retry_picture:
    if (v->texture == NULL || v->tex_w != w || v->tex_h != h) {
        /* Vulkan has no texture, so each of its pictures comes here; when it gives up, this picture gets the SDL renderer's. */
        if (v->vk != NULL) {
            pc_video_vk_overlay(v->vk, v->overlay);
            const PcVideoArea *source = v->has_area ? &v->area : NULL;
            if (pc_video_vk_draw(v->vk, rgb, w, h, source, rgb == v->last, why, sizeof(why)) == 0) goto drawn;
            if (leave_vulkan(v, why, err, err_size) != 0) return -1;
        }
        if (v->texture != NULL) {
            SDL_DestroyTexture(v->texture);
        }
        v->texture = SDL_CreateTexture(v->renderer, SDL_PIXELFORMAT_RGB24, SDL_TEXTUREACCESS_STREAMING, (int)w, (int)h);
        if (v->texture == NULL) {
            set_err(err, err_size, "cannot create the %ux%u texture: %s", w, h, SDL_GetError());
            return -1;
        }
        SDL_SetTextureScaleMode(v->texture, v->filter);
        SDL_SetRenderLogicalPresentation(v->renderer, (int)w, (int)h, v->fit);
        v->tex_w = w;
        v->tex_h = h;
    }
drawn:
    v->direct = v->vk != NULL ? pc_video_vk_direct(v->vk) : 0;

    if (rgb != v->last) {
        v->redraw = false;
        u8 *copy = realloc(v->last, bytes);

        if (copy == NULL) {
            set_err(err, err_size, "out of memory");
            return -1;
        }
        v->has_area = false;
        v->last = copy;
        memcpy(v->last, rgb, bytes);
        v->last_w = w;
        v->last_h = h;
    }
    if (v->vk == NULL)          /* a line of its own: other 2.0 lanes edit the lines below */
    if (!SDL_UpdateTexture(v->texture, NULL, rgb, (int)(w * 3)) || !SDL_RenderClear(v->renderer) ||
        !(pc_fsr1_sdl_draw(&v->fsr1, v->renderer, rgb, (int)w, (int)h) || SDL_RenderTexture(v->renderer, v->texture, NULL, NULL))) {
        set_err(err, err_size, "drawing the picture: %s", SDL_GetError());
        return -1;
    }
    if (v->vk == NULL) pc_overlay_sdl_draw(&v->overlay_sdl, v->renderer, v->overlay);  /* the Vulkan presenter draws its own (video_vk.h) */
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
    if (v->vk != NULL) {
        int result = pc_video_vk_show(v->vk, why, sizeof(why));
        if (result != 0) {
            if (result < 0 && leave_vulkan(v, why, err, err_size) != 0) return -1;
            /* In play another picture is due in 1/60 s. During a pause
             * retry now on the new presenter (or SDL after a second loss). */
            if (rgb == v->last) goto retry_picture;
        }
    } else if (!SDL_RenderPresent(v->renderer)) {
        set_err(err, err_size, "presenting the picture: %s", SDL_GetError());
        return -1;
    }
    v->last_ns = SDL_GetTicksNS();
    if (v->unpaced) {
        return 0;
    }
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

void pc_video_set_overlay(PcVideo *v, const PcOverlay *overlay) {
    v->overlay = overlay;
}

void pc_video_set_unpaced(PcVideo *v, int on) {
    if (!on == !v->unpaced) {
        return;
    }
    v->unpaced = on;
    if (on) {
        v->pace_kept = v->pace;
        v->pace = 0;
    } else {
        v->pace = v->pace_kept;
        v->next_ns = SDL_GetTicksNS();
    }
}

void pc_video_prefer_vulkan(int on) {
    pc_video_vk_prefer(on);
}

void pc_video_set_area(PcVideo *v, const PcVideoArea *area) {
    v->has_area = area != NULL;
    if (area != NULL) {
        v->area = *area;
    }
}

void pc_video_picture_size(const PcVideo *v, u32 *w, u32 *h) {
    VkPresentRect at = {0};
    int ww = 0, wh = 0;

    if (SDL_GetWindowSizeInPixels(v->window, &ww, &wh) && (SDL_GetWindowFlags(v->window) & SDL_WINDOW_MINIMIZED) == 0 && ww > 0 && wh > 0) {
        vkpresent_fit_rect(pc_video_vk_fit(v->fit), WINDOW_W, WINDOW_H, (u32)ww, (u32)wh, &at);
    }
    *w = (u32)at.w;
    *h = (u32)at.h;
}

int pc_video_on_vulkan(const PcVideo *v) {
    return v->vk != NULL;
}

u32 pc_video_between(const PcVideo *v) {
    return v->vk != NULL ? pc_video_vk_between(v->vk) : 0;
}

u32 pc_video_direct(const PcVideo *v) {
    return v->direct;
}

void pc_video_scale_keys(void (*step)(int delta)) {
    scale_step = step;
}

void pc_video_keep_shown(int on) {
    vkpresent_test_capture(on);
}

const u8 *pc_video_shown(PcVideo *v, u32 *w, u32 *h) {
    return v->vk != NULL ? pc_video_vk_shown(v->vk, w, h) : NULL;
}

void pc_video_measure(PcVideo *v) {
    v->measure = 1;
    fprintf(stderr, "pc_game: perf video=%s renderer=%s vsync=0 target=60Hz\n",
            SDL_GetCurrentVideoDriver(), v->vk != NULL ? "vulkan" : SDL_GetRendererName(v->renderer));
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
        pc_input_attach(NULL);
        pc_pad_sdl_quit();
    }
    pc_fsr1_sdl_free(&v->fsr1);
    if (v->texture != NULL) {
        SDL_DestroyTexture(v->texture);
    }
    pc_overlay_sdl_free(&v->overlay_sdl);
    SDL_DestroyRenderer(v->renderer);
    pc_video_vk_close(v->vk);
    SDL_DestroyWindow(v->window);
    SDL_Quit();
    free(v->last);
    free(v);
}
