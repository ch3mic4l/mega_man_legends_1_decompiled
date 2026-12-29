#ifndef PC_INTERP_BETWEEN_H
#define PC_INTERP_BETWEEN_H

#include "history.h"
#include "keys.h"
#include "motion.h"
#include <stdio.h>

/* Developers (--between-draw). Enable once before boot. Call at frame top before key_frame
 * rotates the object keys. The replay is drawn at the next flip and never shown. */
bool pc_between_enable(double t);
/* The same answers without the private picture: nothing is copied or drawn again at a flip (the velocity picture's switch,
 * motion.h). True also when pc_between_enable was called before. */
bool pc_between_answers(void);
/* Gives them back, at a frame top. Nothing while the private picture is on. */
void pc_between_answers_off(void);

/* The window's in-between pictures (frame_rate.h), on and off at any frame top. With them on,
 * pc_between_verdict after pc_between_pass says whether the pass about to be walked and the one
 * before it can be blended, the time between them apart (the walk knows it), and after the walk
 * pc_between_replay draws the picture at time t (0 to 1) between them into the next copy the
 * renderer kept at the flip. Off leaves nothing recorded and no memory held. */
bool pc_between_play(bool on);
PcInterpReason pc_between_verdict(void);
bool pc_between_replay(double t);
void pc_between_frame(PcInterpPass pass);
/* `measured_later`: the time since the last pass is not judged here (pc_between_verdict). */
void pc_between_pass(unsigned ticks, bool measured_later);
/* Every answer of the pass that is walked next, told to one listener (steps.c) before the walk: first `pass` with the verdict on the
 * pair, then, when the pair can be blended, `point` for each projection (PcVertex.projection is index + 1). While somebody listens
 * the software GPU, which keeps no frame lists, gives answers too. NULL: nobody. */
typedef struct {
    PcMotionClass why;
    bool shown;             /* the in-between picture moves it, if only with the camera */
    bool moved;             /* ... to another pixel */
    double own;             /* how many pixels its own movement is, the camera's apart; below 0: its element was not in the pass before */
    bool unlimited;         /* its kind has no row in the table of limits: it is refused however little it moves */
    bool first;             /* the first corner of a model part that was in the pass before; then, in world units: */
    unsigned group, kind;
    double root, offset;    /* the largest component of the object's own step, and of the part's step against its object */
} PcBetweenPoint;
/* One part of a model that was drawn in this pass and in the one before, in world units: what a limit is made from (steps.c,
 * --steps-parts). Told in every pass, also where the pair is not blended (a cut, a scene's placing): `blended` says which. */
typedef struct {
    const PcInterpKey *key;
    unsigned group;
    bool blended;
    int root[3];            /* the object's own step */
    double offset[3];       /* the part's step against its object */
    double turn;            /* how far the part turned or changed its size, 0 to 2: `turned` in between.c; below 0: not known */
    double reach;           /* the farthest one corner of the part moved, its turning included; below 0: not known */
    int box[4];             /* its corners on the screen now: left, top, right, bottom, before the drawing offset */
} PcBetweenStep;
typedef struct {
    void (*pass)(PcInterpReason verdict, const PcInterpPass *pass);
    void (*point)(unsigned index, const PcBetweenPoint *point);
    void (*step)(const PcBetweenStep *step);        /* NULL: not wanted */
} PcBetweenListener;
void pc_between_listen(const PcBetweenListener *listener);
bool pc_between_camera_reset(void);     /* the pass that ends placed the camera; ask before pc_between_pass */
void pc_between_report(void);
bool pc_between_trace(unsigned pass);
bool pc_between_capture(FILE *out, unsigned pass);

#endif
