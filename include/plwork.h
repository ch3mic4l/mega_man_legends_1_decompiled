#ifndef PLWORK_H
#define PLWORK_H

#include "common.h"
#include "ps1ptr.h"
#include "stgpos.h"

/* The player's actor record at D_800B51B0 (Player_work, 0x5F4 bytes; CLAUDE.md "Key facts"; PL_WORK is Capcom's name for the type, docs/naming.md).
 * main's code treats D_800B51B0 as two records 0x5F4 apart (a second player slot).
 *
 * One declaration for main and every overlay: a byte array, as before (an aggregate here would change how main's -G0 and small-extern
 * addressing sees it), and the typed record is a view of it: `PL_WORK *pl = (PL_WORK *)D_800B51B0;`. Never spell a field of it as
 * `D_800B51B0 + n` when a name below covers it, and never as a symbol of its own (D_800B51C4 etc. are other symbols, playerpos.h).
 *
 * PS1-layout: offsets in the comments. The first 0x64 bytes are the same "mover" part as StgRec's (stgrec.h StgMove). Only the fields
 * the code reads or writes are named; the gaps are padding. */
typedef struct {
    u8 f00;         /* 0x00, flag bits (bit 1 is set and cleared by the stage code) */
    u8 pad01[0x5];
    u8 f06;         /* 0x06, flag bits (|= 3 when the player is placed) */
    u8 pad07[0x1];
    u8 kind;        /* 0x08 */
    u8 f09;         /* 0x09 */
    u8 pad0A[0xA];
    StgPos pos;     /* 0x14 */
    StgPos32 fix;   /* 0x1C */
    StgPos pos2;    /* 0x2C */
    StgPos32 fix2;  /* 0x34 */
    StgPos32 ang;   /* 0x44, the angles as 16.16 (rot is their upper halves) */
    StgPos rot;     /* 0x54 */
    StgPos rot2;    /* 0x5C */
    u8 pad64[0xD];
    s8 f71;         /* 0x71, signed: tested for sign */
    u8 pad72[0x2];
    u8 f74;         /* 0x74 */
    u8 f75;         /* 0x75 */
    s8 f76;         /* 0x76 */
    u8 pad77[0x30];
    s8 fA7;         /* 0xA7 */
    u8 padA8[0x8];
    s16 fB0;        /* 0xB0 */
    u8 padB2[0xB];
    u8 fBD;         /* 0xBD, flag bits (0x40 is set by the stage code) */
    u8 padBE[0x2];
    s32 fC0;        /* 0xC0 */
    StgPos fC4;     /* 0xC4, a position copied whole (lwl/lwr) and stored as halfwords */
    u8 padCC[0x44];
    u8 f110;        /* 0x110 */
    u8 f111;        /* 0x111 */
    u8 pad112[0x5];
    u8 f117;        /* 0x117 */
    u8 pad118[0xC];
    u16 f124;       /* 0x124 */
    u16 f126;       /* 0x126 */
    u16 f128;       /* 0x128 */
    u16 f12A;       /* 0x12A */
    u16 f12C;       /* 0x12C */
    u16 f12E;       /* 0x12E */
    u8 pad130[0x4];
    u16 f134;       /* 0x134 */
    u8 pad136[0x2];
    u16 f138;       /* 0x138 */
    u16 f13A;       /* 0x13A */
    u16 f13C;       /* 0x13C */
    u16 f13E;       /* 0x13E */
    u16 f140;       /* 0x140 */
    u8 pad142[0x26];
    u8 f168;        /* 0x168 */
    u8 f169;        /* 0x169 */
    u8 pad16A[0x1];
    u8 f16B;        /* 0x16B */
    u8 pad16C[0x4];
    s8 f170;        /* 0x170 */
    s8 f171;        /* 0x171 */
    u8 pad172[0x12];
    u32 f184;       /* 0x184, the address of the object the player is bound to (compared with a record's address; PS1_P / PS1_A) */
    u8 pad188[0x222];
    u16 f3AA;       /* 0x3AA */
    u8 pad3AC[0x3E];
    s16 f3EA;       /* 0x3EA */
    u8 pad3EC[0x3C];
    StgPos32 savedFix; /* 0x428 */
    StgPos savedPos;   /* 0x438 */
    StgPos savedRot;   /* 0x440 */
    u8 f448;        /* 0x448 */
    u8 f449;        /* 0x449 */
    u8 pad44A[0x4];
    u8 f44E;        /* 0x44E */
    u8 pad44F[0x1A5];
} PL_WORK;
PS1_LAYOUT(PL_WORK, 0x5F4);

extern u8 D_800B51B0[];

#endif /* PLWORK_H */
