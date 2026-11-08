#ifndef PADSTATE_H
#define PADSTATE_H

#include "common.h"
#include "ps1ptr.h"

/* One pad's state (PS1-layout; the two instances at 0x800C0C00 and 0x800C0D68 are 0x168 apart, taken as the size). The
 * raw read is at +0..+7; Pad_update derives the rest each frame. src/main/game.c keeps its own copy of this typedef until the
 * swfix branch (which edits game.c) merges; then game.c includes this header and drops it (m7-stageperm1). */
typedef struct {
    u8 id;           /* 0x00, 0xFF = no pad */
    u8 info;         /* 0x01, high nibble = pad type */
    u16 raw;         /* 0x02, buttons, active low */
    u32 data;        /* 0x04, the stick/extra bytes */
    u8 pad08[0x1C];
    u8 type;         /* 0x24 */
    u8 flags;        /* 0x25 */
    u16 now;         /* 0x26, pressed buttons (active high) */
    union {
        struct {
            u16 prev;    /* 0x28, `now` of the previous frame */
            u16 pressed; /* 0x2A, went down this frame */
        } e;
        u32 clear;       /* the no-pad path clears both with one word store */
    } edge;
    u16 released;    /* 0x2C, went up this frame */
    u16 held;        /* 0x2E, buttons counted as held (Pad_double_tap_button) */
    u32 data2;       /* 0x30 */
    u8 pad34[2];
    u8 flag36;       /* 0x36 */
    u8 pad37;
    u8 state[6];     /* 0x38, per tracked button: 0 idle, 1 down, 2 released early */
    u8 pad3E[2];
    u8 count[6];     /* 0x40 */
    u8 pad46[0x168 - 0x46];
} PadState;
PS1_LAYOUT(PadState, 0x168);

#endif
