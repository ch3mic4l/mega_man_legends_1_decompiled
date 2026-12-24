/* The "Renderer" option (renderer_opt.h). The choice applies at the start: gpu_select_set_mode can also change it between two
 * frames at scale 1 (tests/pc_gpuselect.c proves both directions), which the menu task (plan row V12) may use. */
#include "renderer_opt.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "common.h"
#include "gpu_select.h"
#include "precise/lookup.h"
#include "smooth_edges.h"
#include "vk/vk_backend.h"

static PcRenderer chosen = PC_RENDERER_ORIGINAL;
static u32 shadow_every;                /* developers: not 0 = shadow mode, compare every N-th frame */
static int list_on;                     /* developers: --frame-list, the kept frame lists (gpu_select_framelist) */
static u32 list_every;
static int precise_on;                  /* developers: --precise, the lookup of the exact corners (precise/lookup.h) */
static int precise_count;
static u32 precise_trace;               /* developers: --precise-trace N */
static int probed;
static const char *probe_reason;

static const char *const row_values[] = {"Original", "High resolution"};

static const PcRendererRow row = {"graphics.renderer", "Renderer", row_values, 2, PC_RENDERER_ORIGINAL, "restart", pc_renderer_disabled};

const PcRendererRow *pc_renderer_row(void) {
    return &row;
}

PcRenderer pc_renderer_option(void) {
    return chosen;      /* with the option table: return (PcRenderer)pc_option(...) on the row graphics.renderer */
}

PcRenderer pc_renderer_active(void) {
    return gpu_select_mode() == GPU_SELECT_VULKAN ? PC_RENDERER_VULKAN : PC_RENDERER_ORIGINAL;
}

static void probe_failed(void) {
    probed = 1;
    probe_reason = vkback_built() ? "This system has no supported graphics device" : "Not included in this build";
}

const char *pc_renderer_disabled(void) {
    char why[256];

    if (!probed) {
        if (gpu_select_mode() != GPU_SELECT_SOFT) {
            probed = 1;
        } else if (vkback_start(1, why, sizeof(why)) == 0) {
            vkback_stop();
            probed = 1;
        } else {
            probe_failed();
        }
    }
    return probe_reason;
}

static void precise_report(void) {
    pc_precise_lookup_report(stderr);
}

static void start(void) {
    char why[256];
    GpuSelectMode mode = shadow_every != 0 ? GPU_SELECT_SHADOW : GPU_SELECT_VULKAN;

    gpu_select_framelist(list_on, list_every);
    if (precise_on && pc_precise_lookup_enable(1) != 0) {
        fprintf(stderr, "pc_game: --precise: no memory for the table of exact corners; every corner stays whole-pixel\n");
    }
    if (precise_trace != 0) {
        pc_precise_trace(precise_trace);
    }
    if (precise_count || precise_trace != 0) {
        atexit(precise_report);
    }
    if (shadow_every == 0 && pc_renderer_option() != PC_RENDERER_VULKAN) {
        return;
    }
    if (gpu_select_set_mode(mode, shadow_every, why, sizeof(why)) != 0) {
        fprintf(stderr, "pc_game: Vulkan cannot start: %s; using the original renderer\n", why);
        probe_failed();
        return;
    }
    probed = 1;
    fprintf(stderr, "pc_game: renderer=%s (%s)\n", mode == GPU_SELECT_SHADOW ? "original, shadowed by vulkan" : "vulkan", vkback_device());
}

void pc_renderer_opt_args(int *argc, char **argv) {
    int in, out = 1, seen = 0;

    pc_render_scale_args(argc, argv);
    for (in = 1; in < *argc; in++) {
        const char *value = "";         /* a string always: the argv string after an option, or "" when there is none */
        unsigned long number;

        if (strcmp(argv[in], "--frame-list") == 0) {
            value = in + 1 < *argc ? argv[++in] : "";
            seen = 1;
            list_on = 1;
            list_every = 0;
            if (strcmp(value, "off") == 0) {
                list_on = 0;
            } else if (strcmp(value, "check") == 0) {
                list_every = 1;
            } else if (strncmp(value, "check:", 6) == 0 && (number = strtoul(strchr(value, ':') + 1, NULL, 10)) >= 1 && number <= 100000) {
                list_every = (u32)number;       /* the number: the text after the colon of an argv string */
            } else if (strcmp(value, "on") != 0) {
                fprintf(stderr, "pc_game: --frame-list takes off, on or check[:N] (N from 1 to 100000), not \"%s\"\n", value);
                exit(2);
            }
            continue;
        }
        if (strcmp(argv[in], "--precise") == 0) {
            value = in + 1 < *argc ? argv[++in] : "";
            seen = 1;
            precise_count = strcmp(value, "count") == 0;
            precise_on = precise_count || strcmp(value, "on") == 0;
            if (!precise_on && strcmp(value, "off") != 0) {
                fprintf(stderr, "pc_game: --precise takes off, on or count, not \"%s\"\n", value);
                exit(2);
            }
            continue;
        }
        if (strcmp(argv[in], "--precise-trace") == 0) {
            value = in + 1 < *argc ? argv[++in] : "";
            seen = 1;
            number = strtoul(value, NULL, 10);
            if (value[0] < '0' || value[0] > '9' || number > 100000) {
                fprintf(stderr, "pc_game: --precise-trace takes a count of passes from 0 to 100000 (0: off), not \"%s\"\n", value);
                exit(2);
            }
            precise_trace = (u32)number;        /* a count from an argv string */
            continue;
        }
        if (strcmp(argv[in], "--renderer") != 0) {
            argv[out++] = argv[in];
            continue;
        }
        value = in + 1 < *argc ? argv[++in] : "";
        seen = 1;
        shadow_every = 0;
        if (strcmp(value, "original") == 0) {
            chosen = PC_RENDERER_ORIGINAL;
        } else if (strcmp(value, "vulkan") == 0) {
            chosen = PC_RENDERER_VULKAN;
        } else if (strcmp(value, "shadow") == 0) {
            chosen = PC_RENDERER_ORIGINAL;
            shadow_every = 30;
        } else if (strncmp(value, "shadow:", 7) == 0 && (number = strtoul(strchr(value, ':') + 1, NULL, 10)) >= 1 && number <= 100000) {
            chosen = PC_RENDERER_ORIGINAL;      /* the number: the text after the colon of an argv string (no record is offset) */
            shadow_every = (u32)number;
        } else {
            fprintf(stderr, "pc_game: --renderer takes original, vulkan or shadow[:N] (N from 1 to 100000), not \"%s\"\n", value);
            exit(2);
        }
    }
    if (!seen) {
        pc_smooth_edges_unused();
        return;
    }
    argv[out] = NULL;
    *argc = out;
    start();
    pc_render_scale_start();
}
