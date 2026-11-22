#ifndef SNDSEQ_H
#define SNDSEQ_H

#include "common.h"

/* Main's sound-sequence stop (src/main/game_80017618.c): starts the sound of each of the four slots in use; takes no argument (the original callers leave
 * the VAB area or whatever is in a0, which the routine never reads). Shared by the definition and every caller. */
void Sound_stop_used_slots(void);

/* Main's sequence-slot poll (nonzero while slot `idx`'s sequence has not reached its end) and the music-change request (stores `arg0` in D_80098788 when it is 0), both in
 * src/main/game_80017618.c. The poll returns the library's halfword converted explicitly to an int: declared `s16`, func_80016798's call would be followed by the sign extension
 * (sll/sra 16) that the original's caller does not have (`diff.py`: 536 vs 532 bytes), so the contract is an int holding a halfword value. */
s32 func_8001A0A8(s32 idx);
void func_8001D854(u8 arg0);

#endif
