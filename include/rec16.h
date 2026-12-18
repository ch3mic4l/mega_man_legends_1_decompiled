#ifndef REC16_H
#define REC16_H

#include "common.h"
#include "ps1ptr.h"

/* Fifteen 16-byte records at Score_records (PS1-layout, 0xF0 bytes): three words and a cleared word each. */
typedef struct {
    u32 a;
    u32 b;
    u32 c;
    u32 zero;
} Rec16;
PS1_LAYOUT(Rec16, 16);
extern Rec16 Score_records[15]; /* beyond the gp window: the aggregate keeps absolute addressing */

#endif
