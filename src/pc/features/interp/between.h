#ifndef PC_INTERP_BETWEEN_H
#define PC_INTERP_BETWEEN_H

#include "history.h"
#include "motion.h"
#include <stdio.h>

/* Developers (--between-draw). Enable once before boot. Call at frame top before key_frame
 * rotates the object keys. The replay is drawn at the next flip and never shown. */
bool pc_between_enable(double t);
/* The same answers without the private picture: nothing is copied or drawn again at a flip (the velocity picture's switch,
 * motion.h). True also when pc_between_enable was called before. */
bool pc_between_answers(void);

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
 * pair, then, when the pair can be blended, `point` for each projection (PcVertex.projection is index + 1). `shown`: the in-between
 * picture moves it, if only with the camera; `moved`: to another pixel. `own`: how many pixels its own movement is, the camera's
 * apart; below 0 when its element was not in the pass before. While somebody listens the software GPU, which keeps no frame
 * lists, gives answers too. NULL: nobody. */
typedef struct {
    void (*pass)(PcInterpReason verdict, const PcInterpPass *pass);
    void (*point)(unsigned index, PcMotionClass why, bool shown, bool moved, double own);
} PcBetweenListener;
void pc_between_listen(const PcBetweenListener *listener);
void pc_between_report(void);
bool pc_between_trace(unsigned pass);
bool pc_between_capture(FILE *out, unsigned pass);

#endif
