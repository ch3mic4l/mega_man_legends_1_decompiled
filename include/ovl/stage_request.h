#ifndef OVL_STAGE_REQUEST_H
#define OVL_STAGE_REQUEST_H

#include "ps1ptr.h"

/* Stage entry request shared by the Boat Shop and Cardon Ruins controllers. */
typedef struct {
    s16 pos[4];  /* 0x00 */
    s16 dst[4];  /* 0x08, D_800C3560 */
    u16 h10;     /* 0x10 */
    u16 ang;     /* 0x12, D_800C356A */
    s8 mode;     /* 0x14, D_800C356C */
    s8 b15;      /* 0x15, D_800C356D */
    u8 b16;      /* 0x16, Stage_request_stage */
    u8 b17;      /* 0x17, Stage_request_entry */
    u8 b18;      /* 0x18, D_800C3570 */
    u8 b19;      /* 0x19, D_800C3571 */
} St0dReq;
PS1_LAYOUT(St0dReq, 0x1A);
extern St0dReq Stage_request;

#endif
