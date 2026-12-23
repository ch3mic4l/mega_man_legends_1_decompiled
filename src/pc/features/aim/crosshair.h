#ifndef PC_CROSSHAIR_H
#define PC_CROSSHAIR_H

#include "../overlay/overlay.h"

void pc_crosshair_capture(void);
void pc_crosshair_clear(void);
void pc_crosshair_draw(PcOverlay *overlay, unsigned page);

#endif
