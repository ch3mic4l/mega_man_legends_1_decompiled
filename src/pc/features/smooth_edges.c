/* The option "Smooth edges" (smooth_edges.h): its state, where it can work, and what the player is told. */
#include "smooth_edges.h"

#include "ps1ptr.h"
#include "render_scale.h"
#include "options/option_table.h"

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_PLAN 32

typedef struct {
    u32 vblank;
    int on;
} Change;
NATIVE_ONLY(Change);

typedef enum { TOLD_OFF, TOLD_ON, TOLD_LIMIT, TOLD_NO_ROOM } Told;

static int developer = -1;      /* the switches' choice; -1: none given, the table's row decides */
static int applied;             /* the option as the renderer was last asked for it */
static Change plan[MAX_PLAN];
static int nplan;
static Told told = TOLD_OFF;
static int row_scale;           /* the scale the row's check answers for: the one asked for last, 0 before the first */

int pc_smooth_edges_option(void) {
    return developer >= 0 ? developer : pc_option(PC_OPT_SMOOTH_EDGES);
}

const char *pc_smooth_edges_reason(int scale) {
    if (pc_option(PC_OPT_UPSCALER) >= 2 || pc_option_upscaler_awaited()) return "FSR 2.3 and 3.1 smooth the edges themselves";
    return scale * PC_SMOOTH_EDGES_K > PC_RENDER_SCALE_MAX ? "Only up to 4 times the original resolution" : NULL;
}

u32 pc_smooth_edges_factor(int scale) {
    row_scale = scale;
    applied = pc_smooth_edges_option();
    return applied && pc_smooth_edges_reason(scale) == NULL ? PC_SMOOTH_EDGES_K : 1u;
}

/* the row's own answer in the menu */
static const char *check(int value) {
    return value != 0 ? pc_smooth_edges_reason(row_scale != 0 ? row_scale : pc_render_scale_option()) : NULL;
}

static void bad(const char *what, const char *value) {
    fprintf(stderr, "pc_game: %s, not \"%s\"\n", what, value);
    exit(2);
}

void pc_smooth_edges_args(int *argc, char **argv) {
    int in, out = 1;

    pc_option_set_check(PC_OPT_SMOOTH_EDGES, check);
    for (in = 1; in < *argc; in++) {
        if (strcmp(argv[in], "--smooth-edges") == 0) {
            developer = 1;
        } else if (strcmp(argv[in], "--smooth-edges-at") == 0) {
            const char *value = in + 1 < *argc ? argv[++in] : "";
            char *end = NULL;
            unsigned long vblank = strtoul(value, &end, 10);

            if (!isdigit((unsigned char)*value) || vblank < 1 || vblank > 100000000ul || (strcmp(end, ":0") != 0 && strcmp(end, ":1") != 0)) {
                bad("--smooth-edges-at takes VBLANK:0 or VBLANK:1 (a vblank from 1 on)", value);
            }
            if (nplan == MAX_PLAN) {
                bad("--smooth-edges-at can be given 32 times", value);
            }
            plan[nplan].vblank = (u32)vblank;
            plan[nplan].on = strcmp(end, ":1") == 0;
            nplan++;
        } else {
            argv[out++] = argv[in];
        }
    }
    argv[out] = NULL;
    *argc = out;
}

int pc_smooth_edges_frame(u32 vblank) {
    int i, was = applied;

    for (i = 0; i < nplan; i++) {
        if (plan[i].vblank == vblank) {
            developer = plan[i].on;
        }
    }
    /* compared with what was asked for, not heard from the table: what the row reads as also goes with the scale (check), which tells no one */
    applied = pc_smooth_edges_option();
    return applied != was;
}

void pc_smooth_edges_tell(int scale, u32 factor, const char *when) {
    const Told now = !pc_smooth_edges_option() ? TOLD_OFF : factor > 1 ? TOLD_ON : pc_smooth_edges_reason(scale) != NULL ? TOLD_LIMIT : TOLD_NO_ROOM;

    if (now == told) {
        return;
    }
    told = now;
    switch (now) {
    case TOLD_OFF: fprintf(stderr, "pc_game: Smooth edges off%s\n", when); break;
    case TOLD_ON: fprintf(stderr, "pc_game: Smooth edges on%s\n", when); break;
    case TOLD_LIMIT: fprintf(stderr, "pc_game: no Smooth edges at scale %d%s: %s\n", scale, when, pc_smooth_edges_reason(scale)); break;
    case TOLD_NO_ROOM: fprintf(stderr, "pc_game: no Smooth edges%s: this graphics device has no memory for the larger picture\n", when); break;
    }
}

void pc_smooth_edges_unused(void) {
    if (pc_smooth_edges_option()) {
        fprintf(stderr, "pc_game: no Smooth edges: %s\n", "Needs the High resolution renderer");
    }
}
