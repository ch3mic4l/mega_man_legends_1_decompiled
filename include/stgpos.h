#ifndef STGPOS_H
#define STGPOS_H

/* Four halfwords: position (x, y, z) and a fourth, as the stage-object record keeps them at 0x14 (PS1-layout, 8 bytes). */
typedef struct { s16 x, y, z, w; } StgPos;
STATIC_ASSERT(sizeof(StgPos) == 8, stgpos_size);

/* The display position of a stage-object record (at 0x90): x, y, z and the two size bytes where StgPos keeps its fourth halfword (PS1-layout, 8 bytes). */
typedef struct { s16 x, y, z; u8 u, v; } StgPosUV;
STATIC_ASSERT(sizeof(StgPosUV) == 8, stgposuv_size);

/* The same four values as words (the 16.16 positions at 0x1C and 0x34 of the stage-object record; PS1-layout, 16 bytes). */
typedef struct { s32 x, y, z, w; } StgPos32;
STATIC_ASSERT(sizeof(StgPos32) == 16, stgpos32_size);

#endif
