#ifndef REQREC_H
#define REQREC_H

#include "common.h"
#include "ps1ptr.h"

/* The request record D_800987B0 (PS1-layout, 12 bytes) that Player_post_request posts and Player_step_request steps (src/main/request_screen_fx.c):
 * the active byte (+0), the request flags (+1; Moji_cmd_A5_aim_camera stores them too), the phase byte (+2; Player_step_request reads and
 * steps it), +3 (written only with +2, as one halfword, by the post), the two arguments of Moji_start_stage_message (+4, +5), a halfword cleared
 * with the post (+6) and the posted value (+8). */
typedef struct {
    u8 active; /* 0x00 */
    u8 flags;  /* 0x01 */
    u8 phase;  /* 0x02 */
    u8 f03;    /* 0x03 */
    u8 arg_a;  /* 0x04 */
    u8 arg_b;  /* 0x05 */
    s16 f06;   /* 0x06 */
    s32 value; /* 0x08 */
} ReqRec;
PS1_LAYOUT(ReqRec, 12);

#endif
