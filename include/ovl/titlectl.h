#ifndef OVL_TITLECTL_H
#define OVL_TITLECTL_H

#include "ps1ptr.h"

/* The title controller record at D_800989F8 (PS1-layout, partial): the state byte, the counters, a pointer to the sprite
 * object (a StgRec) and the pointer to the two-entry callback record.
 * The layout also describes the st15 and st1e scene record at D_800C4C48, whose child slots at +0x24..+0x50 are filled by Scene_alloc_actor_for_slot. */
typedef struct {
    u8 f00;          /* 0x00 */
    u8 pad1[3];
    u8 state;        /* 0x04 */
    u8 sub;          /* 0x05, the sub-state of a state */
    u8 f06;          /* 0x06 */
    u8 pad7;
    u8 f08;          /* 0x08, 0xFF = no callback */
    u8 f09;          /* 0x09 */
    u8 f0A;          /* 0x0A */
    u8 f0B;          /* 0x0B, a frame counter */
    s32 f0C;         /* 0x0C */
    s32 f10;         /* 0x10 */
    u8 pad14[0x10];
    u32 obj;         /* 0x24, address of the sprite object (StgRec) */
    u32 f28;         /* 0x28, address of a third object (a StgRec) */
    u32 f2C;         /* 0x2C, address of a fifth object (a StgRec) */
    u32 obj2;        /* 0x30, address of a second object (a StgRec) */
    u32 f34;         /* 0x34, address of an object (a StgRec) */
    u32 f38;         /* 0x38, address of an object (a StgRec) */
    u32 f3C;         /* 0x3C, address of an object (a StgRec) */
    u32 f40;         /* 0x40, address of an object (a StgRec) */
    u32 f44;         /* 0x44, address of an object (a StgRec) */
    u32 f48;         /* 0x48, address of an object (a StgRec) */
    u32 f4C;         /* 0x4C, address of an object (a StgRec) */
    u32 f50;         /* 0x50, address of an object (a StgRec) */
    u8 pad54[0xC];
    u32 f60;         /* 0x60, address of a fourth object (a StgRec) */
    u32 f64;         /* 0x64, address of an effect record (a StgFx) */
    u8 pad68[0x3C];
    u32 cb;          /* 0xA4, address of St01_title_scene_cues (st01): {u8 first; pad; u32 per-frame code; ...} */
} TitleCtl;
PS1_LAYOUT(TitleCtl, 0xA8);

typedef void TitleFn(TitleCtl *);

/* The same record seen by a scene handler that counts a byte at 7 (st03 func_80102224): the state byte at 6, the counter, and the callback record's address at 0xA4. */
typedef struct {
    u8 f00;          /* 0x00 */
    u8 pad1[5];
    u8 f06;          /* 0x06, the state */
    u8 f07;          /* 0x07, a frame counter */
    u8 pad8[0x9C];
    u32 cb;          /* 0xA4, as TitleCtl's */
} TitleScn;
PS1_LAYOUT(TitleScn, 0xA8);

#endif /* OVL_TITLECTL_H */
