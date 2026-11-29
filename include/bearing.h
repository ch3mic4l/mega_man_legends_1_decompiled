#ifndef BEARING_H
#define BEARING_H

#include "psyq/libgte.h"

/* The bearing from the position halfwords (x, y, z, pad) of a to those of b, 0..0xFFF (reads the x and z halfwords of both, writes nothing). */
s32 Bearing_between_svec(SVECTOR *a, SVECTOR *b);

/* The same bearing for positions held as 16.16 words: x at +0 and z at +8 of each VECTOR (the z difference is shifted right by 12 before the division, the x difference is not;
 * 0..0xFFF; reads a and b, writes nothing). Bearing_in_opposed_windows_vec is Bearing_in_opposed_windows_svec's twin on it. */
s32 Bearing_between_vec(VECTOR *a, VECTOR *b);

/* Is the bearing t of Bearing_between_svec inside two windows? Result 1 when both inequalities hold, else 0 (all sums in 32 bits, the mask 0xFFF applied to the sum):
 *   ((w1 + t - base1) & 0xFFF) <= 2 * (s16)w1  and  ((w2 + t - (base2 - 0x800)) & 0xFFF) <= 2 * (s16)w2.
 * A negative halfword limit contains nothing. For a small positive halfword w the window is the interval of half-width w centred on base1 (resp. base2 - 0x800)
 * modulo 0x1000 (its modular origin is base1 - w, not base1). base1, w1, base2 and w2 are full words: the upper bits of w enter the sum but the mask drops them, and the
 * limit takes only the halfword. Reads a and b like Bearing_between_svec, writes nothing. */
s32 Bearing_in_opposed_windows_svec(SVECTOR *a, s32 base1, s32 w1, SVECTOR *b, s32 base2, s32 w2);

/* Is the bearing from a to b (Bearing_between_vec, positions of 16.16 words) inside two windows? Bearing_in_opposed_windows_svec's twin on word positions, with the same arguments and result
 * (base2 is again taken as base2 - 0x800). a and b are host pointers to records whose words at +0 and +8 are read (only those; a caller may pass a 12-byte s32[3], a
 * stage object's position record at +0x1C, or the player's at Player_work + 0x1C). An emulated address (PS1_A) is not a pointer here: a value read from data goes through
 * PS1_P(VECTOR, v) first (C1). Reads only; writes nothing. */
s32 Bearing_in_opposed_windows_vec(VECTOR *a, s32 base1, s32 w1, VECTOR *b, s32 base2, s32 w2);

#endif
