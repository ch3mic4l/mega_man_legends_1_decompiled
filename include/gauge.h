#ifndef GAUGE_H
#define GAUGE_H

#include "common.h"

/* The gauge maximum (Player_work + 0xB0), the gauge value (Player_work + 0x6E) and the count shown on the START screen, as scalars under names of their own that the assembler labels D_800B5260, D_800B521E
 * and D_800C1B8C: every other unit declares those three symbols as arrays (game_800485E4.c, game_80064060.c: outside the gp window, `[]` keeps absolute addressing), but an element subscript or a cast of
 * the array has its address CSE'd into a register, where the original (this file is -G0) reloads it with a `lui` at every use, which only a scalar access gives. One symbol, one declaration per name. */
extern u8 Start_count asm("D_800C1B8C");
extern s16 Gauge_max asm("D_800B5260");
extern s16 Gauge_value asm("D_800B521E");

#endif
