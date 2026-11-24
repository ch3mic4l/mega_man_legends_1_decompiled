#ifndef OVL_STGACTTAIL_H
#define OVL_STGACTTAIL_H

#include "ovl/stgrec.h"

/* The group at 0x348 of the record through its flags at +0x6C (PS1-layout, 0x70 bytes from the record offset 0x348), as the gunner actor
 * of st1a and st1d lays it out (Stg_init_actor_record and its steps). */
typedef struct {
    u16 f00;
    s16 f02;
    s16 f04;
    u8 pad06[0x2];
    u32 f08;
    u8 pad0C[0xC];
    u8 chase[0x10]; /* 0x18 (record +0x360): the chase record func_80036478 sets up (kind +6, state +7, height +0xF) */
    u8 pad28[0x38];
    s32 f60;
    s16 f64;
    u16 f66;
    u8 pad68[0x4];
    u8 f6C;
    u8 pad6D[0x3];
} StgActTail;
PS1_LAYOUT(StgActTail, 0x70);
STATIC_ASSERT(STG_OFF(StgActTail, chase) == 0x18, stgacttail_off_chase);
STATIC_ASSERT(STG_OFF(StgActTail, f60) == 0x60, stgacttail_off_f60);

#endif /* OVL_STGACTTAIL_H */
