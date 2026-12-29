/* Psy-Q LIBAPI's controller calls, natively (docs/pc-port/clock-and-pad.md, "Clock and pad"): the buffers are the caller's, recorded as host
 * pointers (callers pass MEMMAP_PTR / PS1_P values), and the refresh at every vblank is src/pc/runtime/pad.c. The game calls
 * InitPAD(buf1, 8, buf2, 8), StartPAD, ChangeClearPAD(0) once at start-up (LOGO too, which also calls StopPAD and SendPAD: LOGO is not run on PC).
 * LoadExec and _96_init, also in the header, are not implemented here. */
#include "psyq/libapi.h"

#include "pad.h"

void InitPAD(void *buf0, s32 len0, void *buf1, s32 len1) {
    pc_pad_init(buf0, len0, buf1, len1);
}

void StartPAD(void) {
    pc_pad_start();
}

void StopPAD(void) {
    pc_pad_stop();
}

/* [A] a no-op: the HLE sends nothing, the pad bytes arrive by the vblank refresh. Only LOGO calls it. */
void SendPAD(void) {
}

void ChangeClearPAD(s32 mode) {
    pc_pad_set_clear_mode(mode);
}
