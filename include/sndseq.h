#ifndef SNDSEQ_H
#define SNDSEQ_H

#include "common.h"

/* Main's sound-sequence stop (src/main/game_80017618.c): starts the sound of each of the four slots in use; takes no argument (the original callers leave
 * the VAB area or whatever is in a0, which the routine never reads). Shared by the definition and every caller. */
void func_8001B33C(void);

#endif
