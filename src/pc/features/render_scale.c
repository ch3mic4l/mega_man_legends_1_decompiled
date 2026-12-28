/* The Vulkan renderer's scale in play (render_scale.h). */
#include "render_scale.h"

#include "ps1ptr.h"
#include "runtime.h"
#include "renderer_opt.h"
#include "smooth_edges.h"
#include "../gpu/gpu_select.h"
#include "options/option_table.h"
#include "upscale/live.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_PLAN 32
#define PICTURE_W 320
#define PICTURE_H 240

typedef struct {
    u32 vblank;
    int scale;
} Change;
NATIVE_ONLY(Change);

static int chosen;              /* --scale, or 0 */
static int window_scale = 1;    /* what `display` stands for */
static int wanted = 1;          /* the scale the renderer was last asked for */
static int asked;               /* pc_render_scale_set: the scale waiting for the frame edge; 0: none */
static Change plan[MAX_PLAN];
static int nplan;
static int dump_shown;
static int unpaced;             /* --unpaced */
static int trace_passes;
static int drawing = 1;         /* ... and what that came to with "Upscaler quality" (pc_upscale_scale) */
static int told_small;
static int small;               /* the picture last shown came from memory, at the original size */
static int shown;
static u32 larger = 1;          /* how many times larger "Smooth edges" last asked the renderer to draw */
static int told_scale = 1;      /* the scale the last line named as the one in force */

static const char *value_name(void) {
    return pc_option_row(PC_OPT_RESOLUTION)->values[pc_option(PC_OPT_RESOLUTION)].name;
}

static int follows_window(void) {
    return chosen == 0 && strcmp(value_name(), "display") == 0;
}

int pc_render_scale_option(void) {
    const char *name = value_name();
    int scale;

    if (chosen != 0) return chosen;
    if (follows_window()) return window_scale;
    scale = atoi(name);     /* "4x"; "original" has no number */
    return scale >= 1 && scale <= PC_RENDER_SCALE_MAX ? scale : 1;
}

static void row_changed(int before, int now) {
    (void)before;
    (void)now;
    pc_render_scale_set(pc_render_scale_option());
}

/* The row's line: what is in force where that is not simply the value shown. */
static const char *row_help(void) {
    static char text[96];
    int now = pc_render_scale_now() < drawing ? pc_render_scale_now() : wanted;     /* less than "Upscaler quality" asks for is no lack */

    if (chosen != 0) {
        snprintf(text, sizeof(text), "This run was started with a fixed scale: %dx.", now);
    } else if (small && now > 1) {
        return "This window can only show the original size.";
    } else if (asked == 0 && now < wanted) {
        snprintf(text, sizeof(text), "Not enough graphics memory for %dx. Now %dx.", wanted, now);
    } else if (follows_window()) {
        snprintf(text, sizeof(text), "Follows the window. Now %dx.", asked != 0 ? asked : now);
    } else {
        return NULL;
    }
    return text;
}

/* The line of the two rows that change the larger picture only: a window that does not get that picture shows nothing of them. */
static const char *larger_help(void) {
    return small && (u32)pc_render_scale_now() * gpu_select_shrink() > 1 ? "This window can only show the original size." : NULL;
}

static const char *smooth_help(void) {
    if (pc_smooth_edges_option() && gpu_select_shrink() < larger) {
        return "Not enough graphics memory for this at the present resolution.";
    }
    return larger_help();
}

void pc_render_scale_install(void) {
    pc_option_on_change(PC_OPT_RESOLUTION, row_changed);
    pc_option_set_help(PC_OPT_RESOLUTION, row_help);
    pc_option_set_help(PC_OPT_SMOOTH_EDGES, smooth_help);
    pc_option_set_help(PC_OPT_STEADY_MODELS, larger_help);
}

void pc_render_scale_window(u32 w, u32 h) {
    int across = (int)((w + PICTURE_W - 1) / PICTURE_W), down = (int)((h + PICTURE_H - 1) / PICTURE_H), scale = across > down ? across : down;

    if (w == 0 || h == 0) return;
    if (scale > PC_RENDER_SCALE_MAX) scale = PC_RENDER_SCALE_MAX;
    if (scale == window_scale) return;
    window_scale = scale;
    if (follows_window()) pc_render_scale_set(scale);
}

int pc_render_scale_now(void) {
    return (int)gpu_select_scale();
}

int pc_render_scale_direct(void) {
    return gpu_select_mode() == GPU_SELECT_VULKAN;
}

int pc_render_scale_headless(void) {
    return pc_renderer_option() == PC_RENDERER_VULKAN;
}

int pc_render_scale_unpaced(void) {
    return unpaced;
}

int pc_render_scale_dump_shown(void) {
    return dump_shown;
}

void pc_render_scale_set(int scale) {
    if (scale >= 1 && scale <= PC_RENDER_SCALE_MAX) {
        asked = scale;
    }
}

void pc_render_scale_step(int delta) {
    pc_render_scale_set((asked != 0 ? asked : pc_render_scale_now()) + delta);
}

/* 1..8, or 0 */
static int scale_of(const char *text) {
    return text[0] >= '1' && text[0] <= '0' + PC_RENDER_SCALE_MAX && text[1] == '\0' ? text[0] - '0' : 0;
}

static void bad(const char *what, const char *value) {
    fprintf(stderr, "pc_game: %s, not \"%s\"\n", what, value);
    exit(2);
}

void pc_render_scale_args(int *argc, char **argv) {
    int in, out = 1;

    pc_smooth_edges_args(argc, argv);
    for (in = 1; in < *argc; in++) {
        if (strcmp(argv[in], "--dump-shown") == 0) {
            dump_shown = 1;
        } else if (strcmp(argv[in], "--unpaced") == 0) {
            unpaced = 1;
        } else if (strcmp(argv[in], "--trace-passes") == 0) {
            trace_passes = 1;
        } else if (strcmp(argv[in], "--scale-at") == 0) {
            const char *value = in + 1 < *argc ? argv[++in] : "";
            const char *colon = strchr(value, ':');
            char *end = NULL;
            unsigned long vblank = strtoul(value, &end, 10);

            if (colon == NULL || end != colon || colon == value || vblank < 1 || vblank > 100000000ul || scale_of(colon + 1) == 0) {
                bad("--scale-at takes VBLANK:N (a vblank from 1 on and a scale from 1 to 8)", value);
            }
            if (nplan == MAX_PLAN) {
                bad("--scale-at can be given 32 times", value);
            }
            plan[nplan].vblank = (u32)vblank;
            plan[nplan].scale = scale_of(colon + 1);
            nplan++;
        } else {
            if (strcmp(argv[in], "--scale") == 0 && in + 1 < *argc && scale_of(argv[in + 1]) != 0) {
                chosen = scale_of(argv[in + 1]);    /* a bad value is the window's to refuse (pc_main.c) */
            }
            argv[out++] = argv[in];
        }
    }
    argv[out] = NULL;
    *argc = out;
}

/* asks the renderer for `scale`, with or without "Smooth edges", and says what came of it */
static void apply(int scale, const char *when) {
    char why[256];
    int now, was = pc_render_scale_now(), before = wanted, draw = pc_upscale_scale(scale);

    if (gpu_select_mode() == GPU_SELECT_SHADOW) {
        if (scale > 1) {
            fprintf(stderr, "pc_game: --renderer shadow compares at the original size: scale %d sets only the window's size\n", scale);
        }
        return;
    }
    wanted = scale;
    drawing = draw;
    larger = pc_smooth_edges_factor(scale);
    if (gpu_select_set_picture((u32)draw, larger, why, sizeof(why)) != 0 || gpu_select_mode() != GPU_SELECT_VULKAN) {
        return;     /* a failed renderer has said so itself (gpu_select.h); the original renderer has no scale */
    }
    now = pc_render_scale_now();
    told_small = 0;
    told_scale = now;
    if (now != draw) {
        if (now != was || scale != before || when[0] == '\0') {     /* told once, not again for a change of "Smooth edges" */
            fprintf(stderr, "pc_game: scale %d does not fit this graphics device; using scale %d%s\n", draw, now, when);
        }
    } else if (draw != scale) {
        fprintf(stderr, "pc_game: scale %d, drawn at %d for the upscaler%s\n", scale, draw, when);
    } else if (now != was || (scale > 1 && when[0] == '\0')) {
        fprintf(stderr, "pc_game: scale %d%s\n", scale, when);
    }
    pc_smooth_edges_tell(now, gpu_select_shrink(), when);
}

void pc_render_scale_start(void) {
    shown = 0;
    asked = 0;
    (void)pc_upscale_edge();
    apply(pc_render_scale_option(), "");
}

void pc_render_scale_frame(u32 vblank) {
    char when[48];
    int i, scale = asked, smooth = pc_smooth_edges_frame(vblank) | pc_upscale_edge();

    smooth |= pc_upscale_scale(wanted) != drawing;      /* "Upscaler quality" */

    asked = 0;
    for (i = 0; i < nplan; i++) {
        if (plan[i].vblank == vblank) {
            scale = plan[i].scale;
        }
    }
    if (scale == 0 && smooth) {     /* the other half of the same picture: made again at the scale asked for, which the row still shows */
        scale = wanted;
    }
    /* `wanted` too: after one that did not fit, the player may choose the very scale that is in force instead of it */
    if (scale != 0 && (pc_upscale_scale(scale) != pc_render_scale_now() || scale != wanted || smooth) && gpu_select_mode() != GPU_SELECT_SOFT) {
        snprintf(when, sizeof(when), " from vblank %u", (unsigned)vblank);
        apply(scale, when);
    }
}

int pc_render_scale_has_picture(void) {
    return shown;
}

void pc_render_scale_shown(u32 direct) {
    int now = pc_render_scale_now();

    shown = 1;
    if (gpu_select_mode() == GPU_SELECT_VULKAN && now < told_scale) {
        /* the window's graphics device had less room than the one the renderer started on */
        fprintf(stderr, "pc_game: scale %d does not fit this graphics device; using scale %d\n", told_scale, now);
        told_scale = now;
    }
    small = direct == 0;
    if (gpu_select_mode() == GPU_SELECT_VULKAN) {       /* the same for the larger picture of "Smooth edges" */
        pc_smooth_edges_tell(now, gpu_select_shrink(), "");
    }
    if (direct == 0 && pc_render_scale_now() > 1 && !told_small) {
        told_small = 1;
        fprintf(stderr, "pc_game: the window shows the picture at the original size: it is not shown through Vulkan\n");
    }
}

void pc_render_scale_pass(u32 pass) {
    if (trace_passes) {
        uint64_t h = 0xCBF29CE484222325ull, word;
        size_t i;

        for (i = 0; i + sizeof(word) <= sizeof(ps1ram); i += sizeof(word)) {
            memcpy(&word, ps1ram + i, sizeof(word));
            h = (h ^ word) * 0x100000001B3ull;
            h ^= h >> 29;
        }
        printf("pc_game: pass %u ram=%016llx scale=%d\n", (unsigned)pass, (unsigned long long)h, pc_render_scale_now());
        fflush(stdout);     /* whole lines only: in a log that also takes stderr, a line written there would cut a buffered one in two */
    }
}
