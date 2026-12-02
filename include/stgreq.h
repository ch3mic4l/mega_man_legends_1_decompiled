#ifndef STGREQ_H
#define STGREQ_H

#include "common.h"
#include "ps1ptr.h"

/* The stage request record at Stage_request (0x800C3558, 0x1A bytes): where the next stage starts and how it is entered.
 * Written by the stage trigger code (game_800485E4.c) and the start path (game_80064060.c), read by the game state handlers
 * that place the player and run the fades (game_800155A4.c). PS1-layout. */
typedef struct {
    s16 pos[4]; /* 0x00 Stage_request: the trigger position */
    s16 dst[4]; /* 0x08 D_800C3560: the spawn position x, y, z (dst[3] unused here) */
    u16 h10;    /* 0x10 D_800C3568: a heading */
    u16 ang;    /* 0x12 D_800C356A: the spawn heading (rot y) */
    s8 mode;    /* 0x14 D_800C356C: -1 = place at dst, 0 = none, counted up to 3 by the spawn state */
    s8 b15;     /* 0x15 D_800C356D: zero = take the request's stage and entry */
    u8 b16;     /* 0x16 Stage_request_stage */
    u8 b17;     /* 0x17 Stage_request_entry */
    u8 b18;     /* 0x18 D_800C3570: a fade/sound id (0xFF = none) */
    u8 b19;     /* 0x19 D_800C3571: a fade/sound id (0xFF = none, 0x10.. also arm the player) */
} Stg_req;
PS1_LAYOUT(Stg_req, 0x1A);

/* Unsized: a 0x1A-byte object would go gp-relative under the main -G32 units and the record lies out of the gp window. */
extern Stg_req Stage_request[];

#endif
