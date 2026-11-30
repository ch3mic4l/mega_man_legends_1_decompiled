#ifndef OVL_ST0A_DECLS_H
#define OVL_ST0A_DECLS_H

#include "common.h"
#include "ps1ptr.h"
#include "ovl/stgrec.h"

/* The two record views the st0a state handlers (St0a_timed_scene_actor_subtype_handlers) take beside StgRec. */
typedef struct {
    u8 pad0[7];
    u8 f7;          /* 0x07 */
    u8 f8;          /* 0x08 */
    u8 f9;          /* 0x09 */
    u8 padA[6];
    s32 f10;        /* 0x10 */
} StgOwnerRec;
PS1_LAYOUT(StgOwnerRec, 0x14);

typedef struct {
    s16 f0;         /* 0x00 */
    u8 pad2[2];
    u32 f4;         /* 0x04, from the per-kind table */
    u32 f8;         /* 0x08 */
    u8 fC;          /* 0x0C */
    s8 fD;          /* 0x0D */
    u8 fE;          /* 0x0E */
    u8 fF;          /* 0x0F */
    s8 f10;         /* 0x10 */
    u8 f11;         /* 0x11 */
    u8 pad12[2];
    u32 f14;        /* 0x14, address of an object (PS1_P) */
    StgPos positions[6]; /* 0x18..0x47: St0a_init_scripted_actor_timer_rows hands 0x18 on to func_80108478 and copies six eight-byte positions here (the last at 0x40) */
} StgTimerRec;
PS1_LAYOUT(StgTimerRec, 0x48);

typedef void StgFnArgs(StgRec *, StgOwnerRec *, StgTimerRec *);

#endif
