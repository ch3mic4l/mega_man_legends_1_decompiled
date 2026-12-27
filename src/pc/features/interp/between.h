#ifndef PC_INTERP_BETWEEN_H
#define PC_INTERP_BETWEEN_H

#include "history.h"
#include "motion.h"
#include <stdio.h>

/* Enable once before boot. Call at frame top before key_frame rotates the
 * object keys. No renderer output is presented by this feature. */
bool pc_between_enable(double t);
/* The same answers without the private picture: nothing is copied or drawn again at a flip (the velocity picture's switch,
 * motion.h). True also when pc_between_enable was called before. */
bool pc_between_answers(void);
void pc_between_frame(PcInterpPass pass);
void pc_between_pass(unsigned ticks);
bool pc_between_camera_reset(void);
void pc_between_report(void);
bool pc_between_trace(unsigned pass);
bool pc_between_capture(FILE *out, unsigned pass);

#endif
