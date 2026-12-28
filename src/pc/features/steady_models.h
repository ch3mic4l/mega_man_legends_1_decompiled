#ifndef PC_FEATURES_STEADY_MODELS_H
#define PC_FEATURES_STEADY_MODELS_H

#include "common.h"
#include "precise/record.h"
#include "../gpu/vk/vk_backend.h"

#include <stdio.h>

/* "Steady models" (docs/design-2.0/steady-models.md; renderer-plan.md, row P3; the option row `graphics.steady_models`): 3D
 * shapes without the PlayStation's wobble. The game rounds every projected corner to a whole pixel, so at a scale above 1 edges
 * and textures shake while the camera turns. With the option on, the Vulkan renderer draws a polygon whose corners all have a
 * projection on record (src/pc/features/precise/lookup.h) with those corners at their exact place, in the picture at scale only.
 *
 * What stays as it was, on or off: the game's RAM and every GP0 word; the native picture (1x), which textures, palettes and reads
 * use; everything without a projection: text, HUD, menus, sprites, full-screen pictures; the clip area and the drawing offset.
 *
 * Off (the default), with the original renderer, in shadow mode and at scale 1: nothing here runs past one test per pass. The
 * exact corners' lookup is not switched on, no record is kept, and the renderer is never given an exact corner.
 *
 * ALL CORNERS OR NONE. A polygon is drawn exactly only when every corner has a record that still answers and no corner is
 * saturated (below); else every corner keeps its whole pixel. Never a mix within a polygon.
 *
 * A CORNER'S EXACT PLACE (pc_steady_corner). The record holds the GTE's own result before rounding (PcVertex.x, y: its limited
 * reciprocal times the view coordinates it had already cut to whole numbers), and the view coordinates with their fraction. The
 * place used is the ideal perspective division of those, H * view x / view depth, in place of the GTE's product: the record's x
 * plus the difference of the two. It falls back to the record's x and y (counted) when H is not on record, at or behind the
 * GTE's near limit (its division overflowed), or when the GTE had to clip a view coordinate to 16 bits. Either way half a pixel is taken off: the game cuts a place down to its
 * whole pixel, so on average its corners lie half a pixel up and left of the exact ones; with the half taken off the exact
 * corner lies around the whole-pixel one, and a neighbour that kept whole pixels is at most half a pixel off (see the note).
 * SATURATED: the record's place is not within -1..2 pixels of the packet's word (the GTE clipped the word to -1024..1023, or the
 * word is not that projection's): the whole polygon keeps its whole pixels. */

typedef enum {
    PC_STEADY_IDEAL = 0,    /* the ideal division of the view coordinates */
    PC_STEADY_GTE,          /* the GTE's own unrounded result (the fallback) */
    PC_STEADY_SATURATED     /* no exact place: the polygon stays whole-pixel */
} PcSteadyHow;

/* One corner: `word` is the packet's position word (y << 16 | x, as the record matched it). Fills `out` (x and y in the word's
 * space, the half pixel taken off; depth = the view depth) unless the answer is PC_STEADY_SATURATED. Pure: no state. */
PcSteadyHow pc_steady_corner(const PcVertex *v, u32 word, GpuVkCorner *out);
/* The same without a word to hold it against: for a place that was computed and never sent (interp/between.c). */
PcSteadyHow pc_steady_place(const PcVertex *v, GpuVkCorner *out);

/* The option's value in force: the one place the option state is read (pc_option on the row `graphics.steady_models`; it reads
 * off while the row is greyed: the original renderer draws, or the scale is 1). */
int pc_steady_models_option(void);

/* Installs the row's test (why it is greyed). Once, before pc_option_start. */
void pc_steady_models_install(void);

/* Takes the developer switches out of the argument list (a bad value: one line, exit status 2):
 *     --steady-count          at exit, the counts on stderr (lines `steady: ...`)
 *     --steady-measure        the lookup and the exact places as with the option on, but nothing is drawn differently: for the
 *                             trace of a run that draws whole pixels (tools/pc/steady_check.py)
 *     --steady-trace FILE[@FIRST-LAST]
 *                             one line per polygon asked about (`P ...`), in the passes FIRST..LAST (default: all), into FILE.
 *                             The file accounts for its window: a line `B pass stage active` at the top of each of its passes
 *                             (also one without a polygon) and, at the first pass behind it, the closing line `E passes
 *                             polygons`. At exit one line on stderr, counted while writing and not read from the file:
 *                             `steady: trace window A..B: closed; N passes (F..L), P polygons asked about, Q by the lookup's own
 *                             count` (Q: lookup.h's `calls` over the window), or `... NOT CLOSED (...)` when no pass behind the
 *                             window came; `steady: the trace could not be written whole` when a write failed */
void pc_steady_models_args(int *argc, char **argv);

/* The top of every pass of the game's frame loop, on the game's thread: switches the work on or off as the option, the renderer
 * and the scale stand, and names the stage the counts of this pass go to. */
void pc_steady_models_pass(u32 pass, int stage);

/* 1 while the lookup runs for this feature (the option on and in force, or --steady-measure, on the Vulkan renderer above 1x). */
int pc_steady_models_active(void);

#define PC_STEADY_STAGES 64     /* stages 0..63 are counted apart; anything else under PC_STEADY_STAGES */

typedef enum {
    PC_STEADY_EXACT = 0,    /* every corner exact: drawn exactly (or, with --steady-measure, would have been) */
    PC_STEADY_NO_RECORD,    /* no corner has a record (2D: text, HUD, menus, sprites, pictures; or no packet address) */
    PC_STEADY_SOME,         /* only some corners have one */
    PC_STEADY_EXPIRED,      /* a record no longer answers */
    PC_STEADY_CLIPPED,      /* a corner is saturated */
    PC_STEADY_RESULTS
} PcSteadyResult;

typedef struct {
    uint64_t polygons[PC_STEADY_STAGES + 1][32][PC_STEADY_RESULTS];     /* per stage, GP0 code - 20h, result */
    uint64_t ideal, gte;        /* corners of exact polygons, by PcSteadyHow */
    uint64_t passes_on;         /* passes the work was on for */
    u32 switched;               /* times it went on or off */
} PcSteadyStats;

const PcSteadyStats *pc_steady_models_stats(void);
void pc_steady_models_report(FILE *out);

/* Tests: the feature on or off whatever the option table says (-1: the option decides again). */
void pc_steady_models_force(int on);

#endif /* PC_FEATURES_STEADY_MODELS_H */
