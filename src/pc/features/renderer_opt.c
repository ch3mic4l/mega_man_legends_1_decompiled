/* The "Renderer" option (renderer_opt.h). The choice applies at the start: gpu_select_set_mode could also change it between two
 * frames (tests/pc_gpuselect.c proves both directions), but the window belongs to one renderer from its opening on. */
#include "renderer_opt.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "common.h"
#include "gpu_select.h"
#include "precise/lookup.h"
#include "smooth_edges.h"
#include "vk/vk_backend.h"
#include "options/option_table.h"

#define NOT_BUILT "Not included in this build"
#define SETTLED 60 /* passes of the frame loop after which a start counts as good */

static int chosen = -1;                 /* a PcRenderer: the command line's; -1: none given */
static u32 shadow_every;                /* developers: not 0 = shadow mode, compare every N-th frame */
static const char *trouble;             /* why High resolution does not run though it was asked for, as its row says it */
static int vulkan_ran;
static char marker[4096 + 32];          /* the file that says "a start with Vulkan is under way"; "" for none */
static u32 settling;                    /* passes left until it goes */
static int list_on;                     /* developers: --frame-list, the kept frame lists (gpu_select_framelist) */
static u32 list_every;
static int precise_on;                  /* developers: --precise, the lookup of the exact corners (precise/lookup.h) */
static int precise_count;
static u32 precise_trace;               /* developers: --precise-trace N */

PcRenderer pc_renderer_option(void) {
    return (PcRenderer)(chosen >= 0 ? chosen : pc_option_stored(PC_OPT_RENDERER));
}

PcRenderer pc_renderer_active(void) {
    return gpu_select_mode() == GPU_SELECT_VULKAN ? PC_RENDERER_VULKAN : PC_RENDERER_ORIGINAL;
}

const char *pc_renderer_disabled(void) {
    return vkback_built() ? trouble : NOT_BUILT;
}

/* Without the renderer in this build the whole row is greyed; else only the value that did not work, so Original can still be chosen. */
static const char *check(int value) {
    return !vkback_built() ? NOT_BUILT : value == PC_RENDERER_VULKAN ? trouble : NULL;
}

/* ---- a start that never came to its end ------------------------------------------------------------------------------------- */

/* A graphics driver can take the whole program down with it. So before a start that the player's settings ask for, a file is put beside them,
 * and taken away when the game runs or ends by itself (atexit: not after a crash). Found at a start, it means that the last one did not get
 * that far; Vulkan is then left alone until the player chooses the row again. */
static void settled(void) {
    if (settling != 0) {
        settling = 0;
        (void)remove(marker);
    }
}

static int crashed_before(void) {
    static int registered;
    FILE *f;

    if (marker[0] == '\0') {
        return 0;
    }
    if ((f = fopen(marker, "rb")) != NULL) {
        fclose(f);
        return 1;
    }
    if ((f = fopen(marker, "wb")) == NULL) {
        return 0;       /* a folder that takes no files: a start without the guard */
    }
    fclose(f);
    settling = SETTLED;
    if (!registered) {
        registered = 1;
        atexit(settled);
    }
    return 0;
}

void pc_renderer_opt_chosen(void) {
    if (marker[0] != '\0' && settling == 0) {
        (void)remove(marker);
    }
    if (!vulkan_ran) {
        trouble = NULL;
    }
}

/* ---- the start -------------------------------------------------------------------------------------------------------------- */

static void precise_report(void) {
    pc_precise_lookup_report(stderr);
}

/* The developer switches that do not choose the renderer: they work with either one, so also where start() is not reached. */
static void switches(void) {
    gpu_select_framelist(list_on, list_every);
    if (precise_on && pc_precise_lookup_use(PC_PRECISE_DEVELOPER, 1) != 0) {
        fprintf(stderr, "pc_game: --precise: no memory for the table of exact corners; every corner stays whole-pixel\n");
    }
    if (precise_trace != 0) {
        pc_precise_trace(precise_trace);
    }
    if (precise_count || precise_trace != 0) {
        atexit(precise_report);
    }
}

static void start(void) {
    char why[256];
    GpuSelectMode mode = shadow_every != 0 ? GPU_SELECT_SHADOW : GPU_SELECT_VULKAN;

    if (gpu_select_set_mode(mode, shadow_every, why, sizeof(why)) != 0) {
        fprintf(stderr, "pc_game: Vulkan cannot start: %s; using the original renderer\n", why);
        trouble = "This system has no supported graphics device";
        settled();
        return;
    }
    vulkan_ran = mode == GPU_SELECT_VULKAN;
    fprintf(stderr, "pc_game: renderer=%s (%s)\n", mode == GPU_SELECT_SHADOW ? "original, shadowed by vulkan" : "vulkan", vkback_device());
}

void pc_renderer_opt_start(const char *settings) {
    int wanted = pc_renderer_option() == PC_RENDERER_VULKAN;

    if (settings == NULL || snprintf(marker, sizeof(marker), "%s.renderer-start", settings) >= (int)sizeof(marker)) {
        marker[0] = '\0';
    }
    switches();
    if (chosen < 0 && !wanted) {
        pc_renderer_opt_chosen();       /* Original again, written into the file by hand perhaps: that settles an earlier crash too */
        pc_smooth_edges_unused();
    }
    if (chosen < 0 && wanted && vkback_built() && crashed_before()) {
        fprintf(stderr, "pc_game: the last start with the High resolution renderer did not finish; using the original renderer\n");
        trouble = "It stopped the game at its last start. Choose it again to retry.";
    } else if (wanted || shadow_every != 0) {
        start();
    }
    pc_render_scale_install();
}

void pc_renderer_opt_pass(void) {
    if (settling != 0 && --settling == 0) {
        (void)remove(marker);
    }
    if (vulkan_ran && trouble == NULL && pc_renderer_active() != PC_RENDERER_VULKAN) {
        trouble = "The graphics device stopped. Original is used until a restart.";
    }
}

void pc_renderer_opt_args(int *argc, char **argv) {
    int in, out = 1, seen = 0;

    pc_option_set_check(PC_OPT_RENDERER, check);        /* here, before --list-options is read */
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
        return;
    }
    argv[out] = NULL;
    *argc = out;
}

int pc_renderer_vulkan_built(void) {
    return vkback_built();
}
