#ifndef OVL_STGSPARKLINE_H
#define OVL_STGSPARKLINE_H

#include "ps1ptr.h"

/* One end of a spark line, passed by value to the st1a Stg_fx_spark_line (st0e and st14 take SVECTOR since m7-ovlpromo2) in two argument words: the x/y pair as one packed
 * word (x in the low half, y in the high half) and the depth z. The callee copies xy into the line slot as a word member: its loads
 * stay below the slot stores written before them, which cc1 does for a struct member but not for a cast word read of two s16 fields
 * (that form schedules them above, 7 differing lines). The callers' asm builds each word from halfword loads of an SVECTOR-shaped
 * local and leaves pad unwritten; nothing reads pad. */
typedef struct {
    u32 xy;  /* 0x00, x | y << 16 */
    s16 z;   /* 0x04 */
    s16 pad; /* 0x06, never read */
} StgSparkPt;
PS1_LAYOUT(StgSparkPt, 8);

/* A 0x20-byte slot of the line buffer Effect_take_line_primitive hands out: a shaded 3D line (LINE_G2 code 0x52), as in shl_08
 * (PS1-layout, 0x20 bytes). */
typedef struct {
    u32 xy0;   /* 0x00 */
    u32 rgb0;  /* 0x04, colour | code 0x52 */
    u32 xy1;   /* 0x08 */
    u32 rgb1;  /* 0x0C */
    u32 z;     /* 0x10, (z0 << 16) + z1 */
    u32 f14;   /* 0x14 */
    u32 tpage; /* 0x18 */
    u32 f1C;   /* 0x1C */
} StgSparkLine;
PS1_LAYOUT(StgSparkLine, 0x20);

u32 *Effect_take_line_primitive(void);

#endif /* OVL_STGSPARKLINE_H */
