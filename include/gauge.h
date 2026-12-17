#ifndef GAUGE_H
#define GAUGE_H

#include "common.h"

/* The player's gauge and the START screen's count, declared once for every unit that reads them as objects of their own: unsized arrays (outside the gp window, `[]` keeps absolute addressing at
 * -G32), under the symbols the asm uses. Two of them are fields of the player's record (PL_WORK in plwork.h: life at +0x6E, fB0 the maximum at +0xB0) and the count is a byte of Game_work (+0x7C).
 * The -G0 unit game_8005ECE0.c (and game_80017618.c) read them through the record in place instead (a struct member of a global gets a `lui` at every use, an array element does not). A signed
 * read of the maximum takes an (s16) cast. */
extern u16 Player_life_max[]; /* the gauge maximum, a signed halfword (PL_WORK fB0) */
extern s16 Player_life[]; /* the gauge value, the player's life (PL_WORK life) */
extern u8 Game_start_count[];  /* the count shown on the START screen and by modes 5 and 6 of the screen effects */
extern u8 Game_start_count_limit[];  /* the count shown by modes 7 and 8 */

#endif
