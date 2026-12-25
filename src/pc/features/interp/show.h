#ifndef PC_INTERP_SHOW_H
#define PC_INTERP_SHOW_H

#include "pace.h"

/* 60 FPS, N5 of docs/design-2.0/interpolation.md: which picture each present shows. No game, no renderer and no clock in here:
 * the caller (frame_rate.c) reports what the frame loop does, in its order, and this answers.
 *
 *     top      the pass P is built; the frame loop is about to wait, flip and walk
 *     present  a vblank showed the window a picture (any number of times, anywhere)
 *     flip     the display turned to another buffer; the answer is how many in-between pictures the walk will want
 *     walk     P's ordering table was drawn (or left out)
 *
 * The buffers are known by where they start in VRAM. A picture is the game's own display (as at 30 FPS), an in-between picture,
 * or a finished pass in its buffer, one vblank before the game's own flip shows it.
 *
 * WHAT HOLDS, whatever the order and the times (tests/test_interp_show.py, random):
 *   - no present shows an older pass than the one before it did, unless the game's own display does so with nothing newer left;
 *   - an in-between picture is only ever shown between its two passes, at growing times, each once;
 *   - no pass is shown that the game's next flip would not show: a loading screen turns the display elsewhere, and the picture
 *     would be taken back;
 *   - where anything is not as an in-between picture needs it, the game's own display is shown (also for pace.h's HOLD);
 *   - with `on` never given, every present shows the game's own display. */

typedef struct {
    bool (*replay)(void *user, double t);       /* draw the in-between picture at t into the next kept copy */
    bool (*ready)(void *user, unsigned step);   /* can the one drawn as number `step` (from 1) be shown now */
    void *user;
} PcShowDraw;

typedef struct {
    unsigned x, y;
    bool plain;         /* 320 x 240, 15 bits, not blank: a picture of the play loop */
} PcShowArea;

typedef struct {
    unsigned x, y, pass;
    bool known;         /* `pass` is what it holds */
} PcShowBuffer;

typedef struct {
    PcInterpPace pace;
    PcShowBuffer buffer[2];
    unsigned pass, x, y;        /* the pass built last, and the buffer it draws in */
    PcInterpReason verdict;
    bool on, plain;
    bool waiting;               /* between top and walk */
    bool flipped;
    unsigned seeds;             /* copies asked for at the flip */
    bool gap;                   /* a vblank since the last walk showed nothing */
    bool lead;                  /* the last present was ahead of the game's own display */
    unsigned whole;             /* the pass the last present showed finished; 0: it showed another picture */
    unsigned refused;           /* walks pace.c did not take: 0 */
} PcShow;

typedef struct {
    PcPaceFrame frame;          /* its `picture` and step are what is shown, also where a wish could not be met */
    unsigned x, y;              /* where the picture starts, in VRAM or in the copy */
    unsigned step;              /* not 0: the in-between picture of this number */
    bool known;                 /* `from` and `to` are known: the two passes it lies between, equal for a finished one */
    unsigned from, to;
    const char *instead;        /* why the wish of pace.c was not met, or NULL */
} PcShowPicture;

void pc_show_top(PcShow *s, unsigned pass, PcShowArea draws, PcInterpReason verdict, bool on);
unsigned pc_show_flip(PcShow *s, unsigned x, unsigned y);
PcInterpReason pc_show_walk(PcShow *s, bool walked, const PcShowDraw *draw);
/* a vblank that showed nothing (fast loading does not wait for the window) */
void pc_show_missed(PcShow *s);
/* `next`: where the next flip will point the display, as the game has it now (not `plain`: it will not flip) */
void pc_show_present(PcShow *s, PcShowArea display, PcShowArea next, const PcShowDraw *draw, PcShowPicture *out);

#endif
