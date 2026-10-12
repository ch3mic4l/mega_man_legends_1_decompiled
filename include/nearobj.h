#ifndef NEAROBJ_H
#define NEAROBJ_H

#include "common.h"
#include "ps1ptr.h"

/* A record of the near-object table (PS1-layout, 12 bytes): the position, the flags (class in bits 13..15; bits 10..9 join it with the next
 * record) and the link word (object id in the top byte, the object's address, KUSEG-masked, in the low 23 bits). */
typedef struct {
    s16 x, y, z;
    u16 flags;
    u32 link;
} NearRec;
PS1_LAYOUT(NearRec, 12);
extern NearRec D_800A2F48[]; /* the table func_8003450C pairs up (D_800A2F4E is its first flags halfword) */
extern u32 D_800A32E0[];     /* per record: the word the caller passes as its seventh argument */
extern u32 D_800BE478[];     /* 24 stored addresses of objects (C1) */
extern s32 D_80098560, D_80098564, D_80098568; /* three words that func_80033EBC clears with the near-object state */
extern u8 D_8009A306[], D_8009A31A[], D_8009A32E[], D_8009A342[]; /* the first bytes of four 0x14-byte entries */

/* An unaligned-capable 8-byte copy unit (the source and the object records are copied 8 bytes at a time with lwl/lwr and swl/swr). */
typedef struct {
    u8 b[8];
} NearSrc8;

#endif
