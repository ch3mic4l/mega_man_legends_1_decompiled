#ifndef PC_INTERP_STEPS_H
#define PC_INTERP_STEPS_H

#include "common.h"
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

/* What still moves at 30 while the game shows 60 pictures a second (developers: --steps-log FILE; tools/pc/stage_steps.py reads the
 * file; docs/design-2.0/interpolation.md, "N11"). Every primitive of every ordering table the game walks is looked up in the answers
 * the in-between picture is made from (between.c, backdrop.c) and counted under what drew it: the stage, the kind of element, the
 * owner's handler, the place that queued it. Nothing here writes the game's memory, a GP0 word or a pixel, and nothing is read from
 * the renderer: the numbers are the same with the software GPU, where no in-between picture is drawn.
 *
 * One primitive is one of these, by its worst corner: */
typedef enum {
    PC_STEPS_SMOOTH,    /* every corner has its place in the pass before */
    PC_STEPS_CAMERA,    /* shown in its newest pose with the camera's motion: right, for it did not move by itself */
    PC_STEPS_STILL,     /* no place, and the same primitive stood at the same place of the picture in the pass before */
    PC_STEPS_FRESH,     /* its element was not drawn in the pass before: there is nothing to come from */
    PC_STEPS_JUMP,      /* STEPS: moved by itself, refused: further than its kind's limit */
    PC_STEPS_NO_LIMIT,  /* STEPS: moved by itself, refused: a model of a kind that has no limit yet */
    PC_STEPS_PART,      /* STEPS: its element was drawn, but not this part, picture or mesh of it */
    PC_STEPS_REFUSED,   /* STEPS: a record the resolver cannot use (a wrapped corner, another lens) */
    PC_STEPS_NO_KEY,    /* STEPS: a projected corner whose element has no key */
    PC_STEPS_NO_RECORD, /* STEPS: a corner nobody projected (2D, or built by hand) */
    PC_STEPS_RESULTS
} PcStepsResult;

/* Before boot, with the software or the Vulkan GPU installed as the game's. False: no memory. Closing writes the table and its last line
 * `end`; when something was left out (a full table, a lost command) it ends the program with status 1 instead. */
bool pc_steps_begin(FILE *out);
/* Behind pc_steps_begin (developers: --steps-parts FILE): one record in FILE for every part of a model that was drawn in two passes one
 * after the other, also across a cut: how far it moved, from which `stage_steps.py limits` makes the table of limits in between.c. */
void pc_steps_parts(FILE *out);
/* The file is PC_STEPS_PARTS_MAGIC, the records, and one last record whose `pass` is 0xFFFFFFFF and whose `handler` is their number. */
#define PC_STEPS_PARTS_MAGIC "MMLPART3"
typedef struct {
    uint32_t pass, generation, handler, part;       /* part: a number for the part, its picture and its mesh */
    uint8_t stage, area, verdict, group;            /* verdict: PcInterpReason, 0 where the pair is blended */
    uint8_t kind, site, zero[2];
    int32_t root[3];
    float offset[3], reach, turn;
    int16_t box[4];     /* on the screen: left, top, right, bottom */
} PcStepsPart;
/* Top of each pass, before pc_frame_rate_pass. */
void pc_steps_pass(unsigned pass, unsigned vblanks);
void pc_steps_close(void);

#endif
