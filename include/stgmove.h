#ifndef STGMOVE_H
#define STGMOVE_H

#include "common.h"

/* Main's actor movement (src/main/game_8002E3D0.c). Actor_move_by_heading moves the record by the offset (a, b, c) turned by the angle at +0x56 and refreshes the
 * 16-bit position at +0x14; the offset arguments are words (the original callers pass them unnarrowed) that the definition narrows to s16 itself.
 * Math_round_fixed_to_s16 rounds the fixed-point position (words at fix) to the 16-bit one (halfwords at pos). Position_add_rotated_offset is Actor_move_by_heading on a bare
 * position pair (the angle is a parameter; the offsets are words, as Actor_move_by_heading's: the callers pass them unnarrowed and the definition narrows them to s16 itself). */
void Actor_move_by_heading(u8 *rec, s32 a, s32 b, s32 c);
void Position_add_rotated_offset(s16 *pos, s32 *fix, s32 ang, s32 a, s32 b, s32 c);
void Math_round_fixed_to_s16(s32 *fix, s16 *pos);

/* Turns the offset (a2, a3, d) by the angle ang (the arguments are narrowed to halfwords by the definition) into the four-word vector out (a VECTOR: all four words are
 * written) and returns out (src/main/game_8002E3D0.c; Actor_move_by_heading and the overlays' movement steps call it). */
s32 *Offset_rotate_y(s32 *out, s32 yaw, s16 forward, s16 up, s16 side);

#endif
