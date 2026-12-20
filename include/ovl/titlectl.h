#ifndef OVL_TITLECTL_H
#define OVL_TITLECTL_H

#include "ps1ptr.h"
#include "scenerec.h"

/* The title controller record at D_800989F8 (st01, st03, st05, st07) and the scene record seen by the title and stage scene code:
 * SceneRec (include/scenerec.h), one type since m7-frenb1 (plan 2 row P1). */
typedef SceneRec TitleCtl;

typedef void TitleFn(TitleCtl *);

/* The same record seen by a scene handler that counts a byte at 7 (st03 func_80102224): the state byte at 6, the counter, and the callback record's address at 0xA4. */
typedef struct {
    u8 f00;          /* 0x00 */
    u8 pad1[5];
    u8 scene_state;          /* 0x06, the state */
    u8 frame_counter;          /* 0x07, a frame counter */
    u8 pad8[0x9C];
    u32 cb;          /* 0xA4, as TitleCtl's */
} TitleScn;
PS1_LAYOUT(TitleScn, 0xA8);

#endif /* OVL_TITLECTL_H */
