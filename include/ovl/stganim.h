#ifndef OVL_STGANIM_H
#define OVL_STGANIM_H

#include "ps1ptr.h"

/* The animation script a stage object steps through (PS1-layout, 4 bytes per entry): the frame index into the image
 * table at D_800AD168 (u16 words, so an index counts twice), the number of ticks it is shown, and the control byte
 * (>= 0: advance to the next entry, -1: stop after the last tick, other negative: jump back to the entry
 * (ctl & 0x7F) of the script). */
typedef struct {
    u8 lo, hi;   /* 0x00: frame index, little endian */
    u8 dur;      /* 0x02 */
    s8 ctl;      /* 0x03 */
} StgAnimCmd;
PS1_LAYOUT(StgAnimCmd, 4);

/* The part of the stage-object record (the StgRec of stgrec.h, laid over a different set of fields) the animation
 * stepping uses (PS1-layout). */
typedef struct {
    u8 f00;        /* 0x00 */
    u8 pad1[2];
    u8 script_id; /* 0x03, the script number: the index into the overlay's table of script addresses */
    u8 pad4[4];
    u8 mode;       /* 0x08, the index into the pool's handler table (St00_anim_handlers, St00_anim_script_switch_handlers); the spawners set 1 */
    u8 pad9[3];
    s8 entry_ticks; /* 0x0C, ticks of the current entry */
    s8 ticks_shown; /* 0x0D, ticks shown so far */
    u8 padE[6];
    u32 prev_image;  /* 0x14, address of the previous frame's image words */
    u32 cur_image;   /* 0x18, address of the current frame's image words */
    u32 script;      /* 0x1C, address of the script (its first entry) */
    u32 entry;       /* 0x20, address of the current entry */
} StgAnim;
PS1_LAYOUT(StgAnim, 0x24);

/* An animation handler: the per-state tables the animation pool's dispatcher selects from call it on the slot. */
typedef void StgAnimFn(StgAnim *);

#endif /* OVL_STGANIM_H */
