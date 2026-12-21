#ifndef OVL_STGACTTAIL_H
#define OVL_STGACTTAIL_H

#include "ovl/stgrec.h"

/* The group at 0x348 of the record through its flags at +0x6C (PS1-layout, 0x70 bytes from the record offset 0x348), as the gunner actor
 * of st1a and st1d lays it out (Stg_init_actor_record and its steps). */
typedef struct {
    u16 near_x;     /* 0x00..0x05: the point (vector f180[0], y - 0x2E) given each frame to Nearobj_append_single as the near-object record's 8-byte source */
    s16 near_y;
    s16 near_z;
    u8 pad06[0x2];
    u32 hit_damage; /* 0x08: the word Nearobj_append_single is given to fill; its low 24 bits are the damage step the gunner's step subtracts from f6E */
    u8 pad0C[0xC];
    u8 chase[0x10]; /* 0x18 (record +0x360): the chase record Chase_init sets up (kind +6, state +7, height +0xF) */
    u8 pad28[0x38];
    s32 contact;    /* 0x60: Contact_move_actor's contact result, stored each frame (bits 0xF00 tested) */
    s16 heading;
    u16 damage_total; /* 0x66: the damage summed since the last flinch (compared with the kind's byte +9 * 0x10), counted down by 1 each frame */
    u8 pad68[0x4];
    u8 flags;
    u8 pad6D[0x3];
} StgActTail;
PS1_LAYOUT(StgActTail, 0x70);
STATIC_ASSERT(STG_OFF(StgActTail, chase) == 0x18, stgacttail_off_chase);
STATIC_ASSERT(STG_OFF(StgActTail, contact) == 0x60, stgacttail_off_contact);

#endif /* OVL_STGACTTAIL_H */
