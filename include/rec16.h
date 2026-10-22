#ifndef REC16_H
#define REC16_H

#include "common.h"
#include "ps1ptr.h"

/* Fifteen 16-byte records at D_800C1B94 (PS1-layout, 0xF0 bytes): three words and a cleared word each. */
typedef struct {
    u32 a;
    u32 b;
    u32 c;
    u32 zero;
} Rec16;
PS1_LAYOUT(Rec16, 16);
extern Rec16 D_800C1B94[15]; /* beyond the gp window: the aggregate keeps absolute addressing */

#endif
