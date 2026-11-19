#ifndef CORNERREC_H
#define CORNERREC_H

#include "common.h"
#include "ps1ptr.h"

/* The part of an actor record (PS1-layout) holding 16 halfwords copied from a 32-byte row, and 16 derived ones. */
typedef struct {
    u8 pad0[0x124];
    u16 src[16];
    u16 out[16];
} CornerRec;
PS1_LAYOUT(CornerRec, 0x164);
void Actor_pad_masks_load(CornerRec *rec, s32 row);

#endif
