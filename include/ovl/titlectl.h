#ifndef OVL_TITLECTL_H
#define OVL_TITLECTL_H

#include "ps1ptr.h"

/* The title controller record at D_800989F8 (PS1-layout, partial): the state byte, the counters, a pointer to the sprite
 * object (a StgRec) and the pointer to the two-entry callback record. */
typedef struct {
    u8 f00;          /* 0x00 */
    u8 pad1[3];
    u8 state;        /* 0x04 */
    u8 pad5;
    u8 f06;          /* 0x06 */
    u8 pad7;
    u8 f08;          /* 0x08, 0xFF = no callback */
    u8 pad9[3];
    s32 f0C;         /* 0x0C */
    s32 f10;         /* 0x10 */
    u8 pad14[0x10];
    u32 obj;         /* 0x24, address of the sprite object (StgRec) */
    u8 pad28[0x8];
    u32 obj2;        /* 0x30, address of a second object (a StgRec) */
    u8 pad34[0x70];
    u32 cb;          /* 0xA4, address of D_80100F7C: {u8 first; pad; u32 per-frame code; ...} */
} TitleCtl;
PS1_LAYOUT(TitleCtl, 0xA8);

typedef void TitleFn(TitleCtl *);

#endif /* OVL_TITLECTL_H */
