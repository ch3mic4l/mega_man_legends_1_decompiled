#ifndef PC_INTERP_BETWEEN_H
#define PC_INTERP_BETWEEN_H

#include "history.h"
#include <stdio.h>

/* Enable once before boot. Call at frame top before key_frame rotates the
 * object keys. No renderer output is presented by this feature. */
bool pc_between_enable(double t);
void pc_between_frame(PcInterpPass pass);
void pc_between_pass(unsigned ticks);
void pc_between_report(void);
bool pc_between_trace(unsigned pass);
bool pc_between_capture(FILE *out, unsigned pass);

#endif
