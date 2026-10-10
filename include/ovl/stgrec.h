#ifndef OVL_STGREC_H
#define OVL_STGREC_H

/* Partial overlay of the stage-object record the overlays' state handlers work on (PS1-layout: offsets in the
 * comments; the total size is unknown, sizeof here is the end of the last field seen, rounded up to the 4-byte alignment). The same layout is used by
 * the duplicate handler families of every stage overlay; fields keep their offset as name until their use is
 * understood. Byte-offset access to this record belongs here, not in the handlers (CLAUDE.md C7). */
#include "stgpos.h"

/* An 8-byte entry of the per-stage tables at the start of an overlay's data (indexed by D_800C1B62, handed to
 * func_8001E4C4); the words are not understood yet, stored addresses would be u32 (PS1-layout, 8 bytes). */
typedef struct { u32 f0, f4; } StgEnt8;
STATIC_ASSERT(sizeof(StgEnt8) == 8, stgent8_size);

/* The flag/counter group at 0x348 of the record (8 bytes). */
typedef struct {
    u16 flags;   /* 0 */
    u8 f2;       /* 2 */
    u8 cnt;      /* 3 */
    s16 f4;      /* 4 */
    s16 f6;      /* 6 */
} StgSub;
STATIC_ASSERT(sizeof(StgSub) == 8, stgsub_size);

typedef struct {
    u8 f00;         /* 0x00 */
    u8 pad1[0x1];
    u8 f02;         /* 0x02 */
    u8 f03;         /* 0x03 */
    u8 f04;         /* 0x04 */
    u8 pad5[0x3];
    u8 f08;         /* 0x08 */
    u8 f09;         /* 0x09 */
    u8 state;       /* 0x0A */
    u8 f0B;         /* 0x0B */
    s8 f0C;         /* 0x0C */
    s8 f0D;         /* 0x0D */
    u8 f0E;         /* 0x0E */
    u8 f0F;         /* 0x0F */
    s32 f10;        /* 0x10 */
    StgPos pos;     /* 0x14 */
    u8 pad1C[0x4];
    u32 f20;        /* 0x20 */
    u32 f24;        /* 0x24, address of an object (a StgRec) */
    u32 f28;        /* 0x28, address of an object (a StgRec) */
    u32 f2C;        /* 0x2C, address of an object (a StgRec) */
    u32 f30;        /* 0x30, address of an object (a StgRec) */
    u32 f34;        /* 0x34, address of an object (a StgRec) */
    StgPos f38;     /* 0x38 */
    u32 f40;        /* 0x40 */
    s16 f44;        /* 0x44 */
    s16 f46;        /* 0x46 */
    s16 f48;        /* 0x48 */
    u8 pad4A[0x2];
    s16 f4C;        /* 0x4C */
    s16 f4E;        /* 0x4E */
    s16 f50;        /* 0x50 */
    u8 pad52[0x4];
    s16 f56;        /* 0x56 */
    u8 pad58[0xC];
    s16 f64;        /* 0x64 */
    s16 f66;        /* 0x66 */
    u8 pad68[0xC];
    u8 f74;         /* 0x74 */
    u8 pad75[0x3];
    s32 f78;        /* 0x78 */
    u8 pad7C[0xC];
    s32 f88;        /* 0x88 */
    u8 pad8C[0xC];
    u32 f98;        /* 0x98, address of another object record (PS1_P) */
    u8 pad9C[0xA];
    s8 fA6;         /* 0xA6 */
    s8 fA7;         /* 0xA7 */
    u8 padA8[0x4];
    s8 fAC;         /* 0xAC */
    u8 padAD[0x1D];
    u8 fCA;         /* 0xCA */
    u8 padCB[0x3D];
    u8 f108;        /* 0x108 */
    u8 pad109[0xB];
    u8 f114;        /* 0x114 */
    u8 pad115[0x43];
    u32 f158;       /* 0x158 */
    u16 f15C;       /* 0x15C */
    u16 f15E;       /* 0x15E */
    u8 pad160[0x1E8];
    StgSub sub;     /* 0x348 */
    s16 f350;       /* 0x350 */
    u16 f352;       /* 0x352 */
    StgPos f354;    /* 0x354 */
    s16 f35C;       /* 0x35C */
    s16 f35E;       /* 0x35E */
    s16 f360;       /* 0x360 */
    s16 f362;       /* 0x362 */
    s16 f364;       /* 0x364 */
    s16 f366;       /* 0x366 */
    u8 pad368[0x1D];
    s8 f385;        /* 0x385 */
    u8 pad386[0x1];
    u8 f387;        /* 0x387 */
    u8 pad388[0xD];
    u8 f395;        /* 0x395 */
    u8 pad396[0x1D2];
    s16 f568;       /* 0x568 */
    s16 f56A;       /* 0x56A */
    u8 pad56C[0x4];
    s16 f570;       /* 0x570 */
} StgRec;
STATIC_ASSERT(sizeof(StgRec) == 0x574, stgrec_partial_end);

/* The tail of the record as the handlers that address it from +0x348 see it (PS1-layout: offsets from 0x348 in the comments; the same bytes as
 * StgRec's f350, f352, f35C, f35E and f366, which the compiler reaches through the sub pointer already in a register). */
typedef struct {
    u8 pad0[0x8];
    s16 f8;         /* 0x08 (StgRec f350) */
    u16 fA;         /* 0x0A (StgRec f352) */
    u8 padC[0x8];
    s16 f14;        /* 0x14 (StgRec f35C) */
    s16 f16;        /* 0x16 (StgRec f35E) */
    u8 pad18[0x6];
    u16 f1E;        /* 0x1E (StgRec f366) */
} StgSubTail;
STATIC_ASSERT(sizeof(StgSubTail) == 0x20, stgsubtail_size);

/* A stage object record seen by the handlers that call through the table whose address is stored at 0xA4 (PS1-layout: offsets in the
 * comments; overlaps StgRec's fA4/fA6/fA7 bytes, so it is its own type). The table is an array of u32 handler addresses (PS1_FN). */
typedef struct {
    u8 pad0[0x8];
    u8 f08;         /* 0x08 */
    u8 pad9[0x9B];
    u32 fA4;        /* 0xA4, address of a table of handler addresses (PS1_P) */
} StgHdlRec;
STATIC_ASSERT(sizeof(StgHdlRec) == 0xA8, stghdlrec_size);

/* A handler called through StgHdlRec's table, with the record it was found in. */
typedef void StgHdlFn(StgHdlRec *);

/* The record whose byte at 0x89 a setter writes (PS1-layout; overlaps StgRec's f88, so it is its own type). */
typedef struct {
    u8 pad0[0x89];
    u8 f89;         /* 0x89 */
} StgRec89;
STATIC_ASSERT(sizeof(StgRec89) == 0x8A, stgrec89_size);

/* A record initialised from a table entry (PS1-layout): the entry's word goes to +4, the three bytes from 0x0C are cleared / set to -1. */
typedef struct {
    u8 pad0[0x4];
    u32 f04;        /* 0x04 */
    u8 pad8[0x4];
    u8 fC;          /* 0x0C */
    s8 fD;          /* 0x0D */
    u8 fE;          /* 0x0E */
} StgInitA;
STATIC_ASSERT(sizeof(StgInitA) == 0x10, stginita_size);

/* The same initialisation on a record whose word is at +8 and the bytes from 0x0F (PS1-layout). */
typedef struct {
    u8 pad0[0x8];
    u32 f08;        /* 0x08 */
    u8 padC[0x3];
    u8 fF;          /* 0x0F */
    s8 f10;         /* 0x10 */
    u8 f11;         /* 0x11 */
} StgInitB;
STATIC_ASSERT(sizeof(StgInitB) == 0x14, stginitb_size);

/* The motion block of the same record, for the handlers that copy it as a whole (PS1-layout: offsets in the comments; StgRec's f38 and
 * f40 overlap fix2: f38 covers its y and z, f40 is its w). Seen copied as pos2 = pos, fix2 = fix and rot2 = rot. */
typedef struct {
    u8 pad0[0x14];
    StgPos pos;     /* 0x14 */
    StgPos32 fix;   /* 0x1C */
    StgPos pos2;    /* 0x2C */
    StgPos32 fix2;  /* 0x34 */
    u8 pad44[0x10];
    StgPos rot;     /* 0x54 */
    StgPos rot2;    /* 0x5C */
} StgMove;
STATIC_ASSERT(sizeof(StgMove) == 0x64, stgmove_size);

/* Partial overlay of the short-lived effect/spawn record the handlers fill in or age (PS1-layout: offsets in the
 * comments, total size unknown). */
typedef struct {
    u8 kind;       /* 0x00 */
    u8 pad1;
    u8 f2;         /* 0x02 */
    u8 f3;         /* 0x03 */
    u8 pad4[0x2];
    u8 f06;        /* 0x06 */
    u8 pad7;
    u8 f08;        /* 0x08 */
    u8 f09;        /* 0x09 */
    u8 f0A;        /* 0x0A */
    u8 f0B;        /* 0x0B */
    u8 f0C;        /* 0x0C */
    u8 f0D;        /* 0x0D */
    u8 f0E;        /* 0x0E */
    s8 f0F;        /* 0x0F */
    u8 pad10[0x4];
    u32 f14;       /* 0x14 */
    s32 f18;       /* 0x18 */
    s16 f1C;       /* 0x1C */
    s16 f1E;       /* 0x1E */
    s16 f20;       /* 0x20 */
    u8 f22;        /* 0x22 */
    u8 f23;        /* 0x23 */
    s16 f24;       /* 0x24 */
    u16 f26;       /* 0x26 */
    s32 f28;       /* 0x28 */
    u32 f2C;       /* 0x2C */
    u8 pad30[0x8];
    StgPos f38;    /* 0x38 */
} StgFx;
STATIC_ASSERT(sizeof(StgFx) == 0x40, stgfx_partial_end);

/* A stage-object handler: the per-state/per-kind tables of an overlay's object dispatchers (selected by a record byte) call it on the record. */
typedef void StgFn(StgRec *);

/* An effect handler: the per-kind tables an overlay's effect dispatcher selects from (by byte +3) call it on the effect record. */
typedef void StgFxFn(StgFx *);

/* A stage-object handler that is also handed the address of the record's word at 0x88 (the second argument). */
typedef void StgFn2(StgRec *, s32 *);

/* Main's allocator of effect records (src/main/game_8001F23C.c defines it as returning u8 *): cast the result to StgFx *. */
u8 *func_80031618(void);

#endif /* OVL_STGREC_H */
