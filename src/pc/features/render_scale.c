/* The Vulkan renderer's scale in play (render_scale.h). */
#include "render_scale.h"

#include "ps1ptr.h"
#include "runtime.h"
#include "renderer_opt.h"
#include "smooth_edges.h"
#include "../gpu/gpu_select.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_PLAN 32

typedef struct {
    u32 vblank;
    int scale;
} Change;
NATIVE_ONLY(Change);

static int chosen = 1;
static int asked;               /* pc_render_scale_set: the scale waiting for the frame edge; 0: none */
static Change plan[MAX_PLAN];
static int nplan;
static int dump_shown;
static int unpaced;             /* --unpaced */
static int trace_passes;
static int told_small;
static int told_scale = 1;      /* the scale the last line named as the one in force */

int pc_render_scale_option(void) {
    /* The command line's scale. The option table's row `graphics.resolution` is not live yet (option_table.c, PC_OPTION_LATER: always
     * `original`, scale 1) and its other value, `display`, has no scale of its own so far. When it is live its scale is the answer
     * here if the command line gave none; tests/test_sink_wiring.py fails on that day. */
    return chosen;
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
    int now, was = pc_render_scale_now();

    if (gpu_select_mode() == GPU_SELECT_SHADOW) {
        if (scale > 1) {
            fprintf(stderr, "pc_game: --renderer shadow compares at the original size: scale %d sets only the window's size\n", scale);
        }
        return;
    }
    if (gpu_select_set_picture((u32)scale, pc_smooth_edges_factor(scale), why, sizeof(why)) != 0 || gpu_select_mode() != GPU_SELECT_VULKAN) {
        return;     /* a failed renderer has said so itself (gpu_select.h); the original renderer has no scale */
    }
    now = pc_render_scale_now();
    told_small = 0;
    told_scale = now;
    if (now != scale) {
        fprintf(stderr, "pc_game: scale %d does not fit this graphics device; using scale %d%s\n", scale, now, when);
    } else if (now != was || (scale > 1 && when[0] == '\0')) {
        fprintf(stderr, "pc_game: scale %d%s\n", scale, when);
    }
    pc_smooth_edges_tell(now, gpu_select_shrink(), when);
}

void pc_render_scale_start(void) {
    apply(pc_render_scale_option(), "");
}

void pc_render_scale_frame(u32 vblank) {
    char when[48];
    int i, scale = asked, smooth = pc_smooth_edges_frame(vblank);

    asked = 0;
    for (i = 0; i < nplan; i++) {
        if (plan[i].vblank == vblank) {
            scale = plan[i].scale;
        }
    }
    if (scale == 0 && smooth) {     /* the other half of the same picture: made again at the scale in force */
        scale = pc_render_scale_now();
    }
    if (scale != 0 && (scale != pc_render_scale_now() || smooth) && gpu_select_mode() != GPU_SELECT_SOFT) {
        snprintf(when, sizeof(when), " from vblank %u", (unsigned)vblank);
        apply(scale, when);
    }
}

void pc_render_scale_shown(u32 direct) {
    int now = pc_render_scale_now();

    if (gpu_select_mode() == GPU_SELECT_VULKAN && now < told_scale) {
        /* the window's graphics device had less room than the one the renderer started on */
        fprintf(stderr, "pc_game: scale %d does not fit this graphics device; using scale %d\n", told_scale, now);
        told_scale = now;
    }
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
