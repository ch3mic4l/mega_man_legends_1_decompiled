#ifndef CARDWORK_H
#define CARDWORK_H

#include "common.h"
#include "ps1ptr.h"

/* The card screens' work block at Card_screen_work (PS1-layout, 0x14 bytes): active byte, the mode word (the argument of Card_screen_step), the state
 * (index into Card_screen_state_handlers) and the sub-state (index into Card_screen_substate_handlers) and step bytes, copies of the pad edge/state words taken at each call. */
typedef struct {
    u16 active;     /* 0x00 */
    u16 mode;       /* 0x02 */
    s8 state;       /* 0x04 */
    s8 sub;         /* 0x05 */
    s8 step;        /* 0x06 */
    s8 flag7;       /* 0x07 */
    u16 edge;       /* 0x08 */
    u16 pad;        /* 0x0A */
    s32 timer;      /* 0x0C */
    s32 wait;       /* 0x10 */
} ScreenWork;
PS1_LAYOUT(ScreenWork, 0x14);

#endif
