#ifndef STGPOS_H
#define STGPOS_H

/* Four halfwords: position (x, y, z) and a fourth, as the stage-object record keeps them at 0x14 (PS1-layout, 8 bytes). */
typedef struct { s16 x, y, z, w; } StgPos;
STATIC_ASSERT(sizeof(StgPos) == 8, stgpos_size);

#endif
