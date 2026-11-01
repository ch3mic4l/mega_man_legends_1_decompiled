/* DATA-OK: code, not data. The hex literals are record field offsets, masks and flag values; the unit passed the hygiene check's 1024-literal limit as more of its
 * functions became C. */
#include "common.h"
#include "nearobj.h"
#include "ps1ptr.h"
#include "ovl/stgrec.h"
#include "objhdr.h"
#include "stgqueue.h"
#include "stgspawn.h"
#include "actoranim.h"
#include "plwork.h"
#include "memmap.h"
#include "psyq/libc.h"
#include "scene.h"
#include "actorhelpers.h"
#include "ovl/stganim.h"
#include "psyq/libgpu.h"
#include "stgturn.h"
#include "sndseq.h"
#include "mojislot.h"
#include "movecheck.h"
extern u8 D_80122060[];
extern u8 D_80122074[];
extern u8 D_80121AA8[];
void func_800334C4(u8 *arg0);
void func_8010B7A4(u8 *arg0);
void func_8010534C(StgRec *);
void func_80105388(StgRec *);
void func_8010526C(StgRec *);
void func_8011058C(void *arg0);
void func_800319F4(u8 *arg0);
void func_80031988(u8 *arg0);
void func_80100704(void);
extern s8 D_800C1B62[];
extern s8 D_800C1B61[];
extern u32 D_8011AEA4[];
extern u8 D_800989F8[];
void func_8010070C(void);
void func_80100760(StgRec *arg0);
void func_80100768(StgRec *arg0);
void func_80100770(StgRec *arg0);
extern u32 D_8011AEE4[];
void func_8010093C(ObjHdr *arg0);
void func_80101D04(StgRec89 *arg0, s32 arg1);
extern u32 D_8011AF14[];
void func_80101D10(ObjHdr *arg0);
extern u32 D_8011B028[];
void func_80102FD8(ObjHdr *arg0);
void func_801052F8(StgRec *arg0);
void func_8010532C(StgRec *arg0);
extern u32 D_8011B0AC[];
void func_8010534C(StgRec *arg0);
void func_801054D0(ObjHdr *h);
extern u32 D_8011B4FC[];
void func_80105D04(ObjHdr *arg0);
extern u32 D_8011B5A4[];
void func_80106E94(void *arg0, StgInitA *arg1, s32 arg2);
extern u32 D_8011B5B4[];
void func_80106EBC(void *arg0, StgInitB *arg1, s32 arg2);
extern u32 D_8011B5F8[];
void func_801072E0(void *arg0, StgInitA *arg1, s32 arg2);
extern u32 D_8011B600[];
void func_80107308(void *arg0, StgInitB *arg1, s32 arg2);
extern u32 D_8011B774[];
void func_80107EA8(void *arg0, StgInitA *arg1, s32 arg2);
extern u32 D_8011B780[];
void func_80107ED0(void *arg0, StgInitB *arg1, s32 arg2);
extern u32 D_8011B7F4[];
void func_8010832C(void *arg0, StgInitA *arg1, s32 arg2);
extern u32 D_8011B804[];
void func_80108354(void *arg0, StgInitB *arg1, s32 arg2);
extern u32 D_8011B954[];
void func_8010919C(void *arg0, StgInitA *arg1, s32 arg2);
extern u32 D_8011B978[];
void func_801091C4(void *arg0, StgInitB *arg1, s32 arg2);
extern u32 D_8011BA68[];
void func_8010971C(void *arg0, StgInitA *arg1, s32 arg2);
extern u32 D_8011BA90[];
void func_80109744(void *arg0, StgInitB *arg1, s32 arg2);
extern u32 D_8011BCD4[];
void func_8010A4F4(ObjHdr *arg0);
extern u32 D_8011BD08[];
void func_8010AB3C(StgRec *arg0);
extern u32 D_8011BD1C[];
void func_8010B0F4(StgRec *arg0);
void func_8010BEF0(StgRec *arg0);
void func_8002F9C4(u8 *arg0, u8 *arg1);
void func_800322A8(u8 *, s32, s32);
s32 func_80105A0C(StgRec *, s32, void *);
extern u8 D_800C4C48[];
extern SVECTOR D_8011BDC8[7];
extern StgPos D_80122B08[7];

/* Copies pos, fix and rot to pos2, fix2 and rot2, then switches on f08. Case 0 initialises (f00 |=
 * 2, func_8002F9C4(arg0, 0), f158 = 0x02000200, the word at +0x15C = 0x200 then f15E = 0x4210, f78,
 * f44, f46, f48, f0C and f0D = 0, func_800322A8(arg0, 9, 0), f08++), stores func_80105A0C(arg0, 3,
 * D_80122B08) in the scene word at +0xA0 and sets mask 0x20 in f06 of the record at that address.
 * Case 1 calls func_80032488. Case 3 sets f58 = 0x28, calls func_80032538 and func_800334C4, f08++.
 * Case 4 adds 0xA to f58 when the scene word at +0x10 has mask 0x08 set, else subtracts 0xA; when
 * that word equals 0x5A it sets f44 = -0x14, f46 = 0x40, f4E = 4, f48 = -0x140, f50 = -4 and f08++;
 * then calls func_80032538 and func_800334C4. Case 5 integrates f48, f58, pos.x, f46 and pos.y (f48
 * += f50, f58 += f48 >> 4, pos.x += f44, f46 += f4E, pos.y += f46 >> 4), adds 0xF to pos.z,
 * rebuilds fix from pos << 16 and calls func_80032538 and func_800334C4. After the switch, for each
 * of the 7 entries of D_8011BDC8 it rotates the vector by the matrix of the rot at +0x54 and stores
 * pos plus the result in D_80122B08[i]. */
void func_8010C36C(ObjHdr *h) {
    StgRec *arg0 = (StgRec *)h;
    MATRIX m;
    SVECTOR v;
    SVECTOR *src;
    s32 i;
    StgRec *obj;
    u8 *scene = D_800C4C48;

    ((StgMove *)arg0)->pos2 = ((StgMove *)arg0)->pos;
    ((StgMove *)arg0)->fix2 = ((StgMove *)arg0)->fix;
    ((StgMove *)arg0)->rot2 = ((StgMove *)arg0)->rot;
    switch (arg0->f08) {
    case 0:
        arg0->f00 |= 2;
        func_8002F9C4((u8 *)arg0, 0);
        arg0->f158 = 0x02000200;
        *(u32 *)((u8 *)arg0 + 0x15C) = 0x200; /* PS1-layout: the word over f15C and f15E, then f15E is stored on top; both stores stay for the match, one final word store changes the code */
        arg0->f15E = 0x4210;
        arg0->f78 = 0;
        arg0->f44 = 0;
        arg0->f46 = 0;
        arg0->f48 = 0;
        arg0->f0C = 0;
        arg0->f0D = 0;
        func_800322A8((u8 *)arg0, 9, 0);
        arg0->f08 = arg0->f08 + 1;
        *(s32 *)(scene + 0xA0) /* PS1-layout */ = func_80105A0C(arg0, 3, D_80122B08);
        obj = PS1_P(StgRec, *(u32 *)(scene + 0xA0)); /* PS1-layout */
        obj->f06 |= 0x20;
        break;
    case 1:
        func_80032488(arg0);
        break;
    case 3:
        arg0->f58 = 0x28;
        func_80032538(arg0);
        func_800334C4((u8 *)arg0);
        arg0->f08 = arg0->f08 + 1;
        break;
    case 4:
        if (*(s32 *)(scene + 0x10) /* PS1-layout */ & 8) {
            arg0->f58 = arg0->f58 + 0xA;
        } else {
            arg0->f58 = arg0->f58 - 0xA;
        }
        if (*(s32 *)(scene + 0x10) /* PS1-layout */ == 0x5A) {
            arg0->f44 = -0x14;
            arg0->f46 = 0x40;
            arg0->f4E = 4;
            arg0->f48 = -0x140;
            arg0->f50 = -4;
            arg0->f08 = arg0->f08 + 1;
        }
        func_80032538(arg0);
        func_800334C4((u8 *)arg0);
        break;
    case 5:
        arg0->f48 = arg0->f48 + arg0->f50;
        arg0->f58 = arg0->f58 + (arg0->f48 >> 4);
        arg0->pos.x = arg0->pos.x + arg0->f44;
        arg0->f46 = arg0->f46 + arg0->f4E;
        arg0->pos.y = arg0->pos.y + (arg0->f46 >> 4);
        arg0->pos.z = arg0->pos.z + 0xF;
        ((StgMove *)arg0)->fix.x = (s32)((u32)(s32)arg0->pos.x << 0x10);
        ((StgMove *)arg0)->fix.y = (s32)((u32)(s32)arg0->pos.y << 0x10);
        ((StgMove *)arg0)->fix.z = (s32)((u32)(s32)arg0->pos.z << 0x10);
        func_80032538(arg0);
        func_800334C4((u8 *)arg0);
        break;
    }
    src = D_8011BDC8;
    for (i = 0; i < 7; i++) {
        RotMatrixYXZ((SVECTOR *)((u8 *)arg0 + 0x54) /* PS1-layout */, &m);
        ApplyMatrixSV(&m, src, &v);
        D_80122B08[i].x = arg0->pos.x + v.vx;
        D_80122B08[i].y = arg0->pos.y + v.vy;
        D_80122B08[i].z = arg0->pos.z + v.vz;
        src++;
    }
}

extern u32 D_8011BE00[];

/* Calls D_8011BE00[f03] with arg0 and the address arg0 + 0x3C0. */
void func_8010C6A0(ObjHdr *h) {
    StgRec *arg0 = (StgRec *)h;

    PS1_FN(StgFn2, D_8011BE00[arg0->f03])(arg0, (s32 *)((u8 *)arg0 + 0x3C0) /* PS1-layout */);
}

void func_8002F9EC(u8 *, u8 *);

/* Object handler: copies the motion block to its previous values, initialises on the first call, eases the vertical offset f48 towards 0 (or sets it to a lead depending on the height) and adds it to pos.z. */
void func_8010C6DC(StgRec *arg0, s32 *arg1) {
    s32 k;

    ((StgMove *)arg0)->pos2 = ((StgMove *)arg0)->pos;
    ((StgMove *)arg0)->fix2 = ((StgMove *)arg0)->fix;
    ((StgMove *)arg0)->rot2 = ((StgMove *)arg0)->rot;
    arg0->fAD = *(u8 *)&arg0->fAC;
    if (arg0->f08 == 0) {
        arg0->f00 |= 0x42;
        func_8002F9EC((u8 *)arg0, (u8 *)0);
        arg0->f158 = 0x0C000C00;
        *(u32 *)((u8 *)arg0 + 0x15C) = 0xC00; /* PS1-layout: the word over f15C and f15E, then f15E is stored on top */
        arg0->f15E = 0x4210;
        arg0->f78 = 0;
        arg0->fAC = 0;
        arg0->fAD = 0xFF;
        arg0->f48 = 0;
        arg0->f09 = 0;
        arg0->f08 = arg0->f08 + 1;
    }
    k = arg0->f0C;
    if (k < 5) {
        if (((StgMove *)arg0)->pos.z > k * 0x540 + 0x1E00) {
            arg0->f48 = -((5 - k) * 4);
        } else if (arg0->f48 < 0) {
            arg0->f48 = arg0->f48 + 8;
            if (arg0->f48 > 0) {
                arg0->f48 = 0;
            }
        }
    }
    ((StgMove *)arg0)->pos.z = (u16)((StgMove *)arg0)->pos.z + (u16)arg0->f48;
    ((StgMove *)arg0)->fix.z = (s32)((u32)(s32)((StgMove *)arg0)->pos.z << 0x10);
    if (*(u8 *)&arg0->fAC != arg0->fAD) {
        func_800322A8((u8 *)arg0, *(u8 *)&arg0->fAC, 0);
    } else {
        func_80032488(arg0);
    }
}

/* PS1-layout: twelve brightness-bearing vectors at record offset 0x180. */
typedef struct {
    u8 pad0[0x180];
    SVECTOR vectors[12];
} StgBrightness12;
PS1_LAYOUT(StgBrightness12, 0x1E0);

void func_8010EBC0(StgRec *, u8 *, s32, s32);
extern u32 D_8011BE08[];

/* Copies pos, fix and rot to pos2, fix2 and rot2 and fAD = fAC, stores rand() in the halfword at
 * arg1 + 0x16, calls func_8010EBC0(arg0, arg1, 0xC, 0x4210) and D_8011BE08[f08](arg0, arg1). Then
 * calls func_800322A8(arg0, fAC, 0) when fAC differs from fAD, else func_80032488(arg0), and
 * finally increments the halfword at arg1 + 0x142. */
void func_8010C880(StgRec *arg0, s32 *arg1) {
    ((StgMove *)arg0)->pos2 = ((StgMove *)arg0)->pos;
    ((StgMove *)arg0)->fix2 = ((StgMove *)arg0)->fix;
    ((StgMove *)arg0)->rot2 = ((StgMove *)arg0)->rot;
    arg0->fAD = *(u8 *)&arg0->fAC;
    *(s16 *)((u8 *)arg1 + 0x16) = rand(); /* PS1-layout */
    func_8010EBC0(arg0, (u8 *)arg1, 0xC, 0x4210);
    PS1_FN(StgFn2, D_8011BE08[arg0->f08])(arg0, (s32 *)arg1);
    if (*(u8 *)&arg0->fAC != arg0->fAD) {
        func_800322A8((u8 *)arg0, *(u8 *)&arg0->fAC, 0);
    } else {
        func_80032488(arg0);
    }
    *(u16 *)((u8 *)arg1 + 0x142) = (u16)(*(u16 *)((u8 *)arg1 + 0x142) + 1); /* PS1-layout */
}

/* The buffer the function fills (PS1-layout): a flag halfword at 0x14, a counter byte at 0x1F, 16 points (a StgPos each) from 0x20 and twelve
 * 8-byte link entries from 0xD0. */
typedef struct {
    u8 pad0[0x14];
    u16 f14;
    u8 pad16[9];
    u8 f1F;
    StgPos pts[16];
    u8 padA0[0x30];
    StgEnt8 links[12];
    u8 f130[10]; /* per-point flags at +0x130..0x139 */
    u8 pad13A[5];
    u8 f13F;
    u8 f140;
    u8 f141;
    u16 f142;
} StgPoints;
PS1_LAYOUT(StgPoints, 0x144);
/* StgPoints and what follows it in the same object (PS1-layout): a word at 0x144 and a 0x10-byte sub-buffer at 0x148. */
typedef struct {
    StgPoints pts;
    u32 f144;
    u8 sub[0x10];
} StgPointsExt;
PS1_LAYOUT(StgPointsExt, 0x158);

void func_80036478(u8 *, u8, u32);
u8 *func_80101B58(StgRec *, s8, u8 *);
extern u32 D_8009884C;
/* A table of 16 offsets (x, y, z and a fourth halfword, 8 bytes each) from the record's position. */
typedef struct {
    u16 x, y, z;
    s16 w;
} StgOfs;
PS1_LAYOUT(StgOfs, 8);
extern StgOfs D_8011BE40[];

/* Initialiser. Sets f00 |= 0x42, calls func_8002F9EC(arg0, 0), f158 = 0x0C000C00 and the word at
 * +0x15C = 0xC00. Takes the entry whose address is the word at D_8009884C + f02 * 4. For i = 0..11
 * stores a halfword (a byte of the entry << 4: ent[8] for i = 9, ent[0xA] for i = 0 and 10,
 * ent[0xB] for i = 1 and 11, ent[0xC] for i = 2, else ent[0xD]) at +0xA0 + i * 2, copies it to
 * +0xB8 + i * 2, clears the two words of links[i] and sets the byte f130[i] to 0xFF. fB0, fB2 and
 * f6E get the sum of the halfwords at +0xB8, +0xBA, +0xBC and +0xCA. Then calls func_8010EBC0(arg0,
 * arg1, 0xC, 0x4210), fills 16 points at +0x20 with D_8011BE40[i] + pos, stores ent[9] at +0x1E,
 * func_80105A0C(arg0, 0, arg1 + 0x20) at +0xC and the address of func_80101B58(arg0, 1, arg1 +
 * 0x38) at +0x10, sets the halfword at +0x14 to 2, clears the counters and flags of the buffer (+4,
 * +8, +0x18, +0x1A, +0x1F, +0x13C..+0x142, +0x144), calls func_80036478 on arg1 + 0x148, and sets
 * fAD = 0xFF, f08 = 1 and zeroes f0C, f44, f46, f48, f4C, f4E, f50, f78, fAC, f09, state and f0B. */
void func_8010C994(StgRec *arg0, s32 *h) {
    StgPointsExt *arg1 = (StgPointsExt *)h;
    s16 i; /* a signed halfword: the asm sign-extends it with an sll/sra pair by 0x10 on each use (an s32 index changes the code and the size) */
    u8 *ent;
    s32 sum;

    arg0->f00 |= 0x42;
    func_8002F9EC((u8 *)arg0, (u8 *)0);
    arg0->f158 = 0x0C000C00;
    *(u32 *)((u8 *)arg0 + 0x15C) = 0xC00; /* PS1-layout: the word over f15C and f15E; it stays a word store for the match (the two halfwords stored with their final values change the code) */
    ent = PS1_P(u8, *PS1_P(u32, D_8009884C + arg0->f02 * 4)); /* PS1-layout: entry of the table */
    i = 0;
    do {
        /* the store is written in every arm: the address is formed per arm and the tail is merged */
        switch (i) {
        case 9:
            *(u16 *)((u8 *)arg1 + 0xA0 + i * 2) /* PS1-layout */ = (u32)ent[8] << 4; /* PS1-layout */
            break;
        case 0:
        case 10:
            *(u16 *)((u8 *)arg1 + 0xA0 + i * 2) /* PS1-layout */ = (u32)ent[0xA] << 4; /* PS1-layout */
            break;
        case 1:
        case 11:
            *(u16 *)((u8 *)arg1 + 0xA0 + i * 2) /* PS1-layout */ = (u32)ent[0xB] << 4; /* PS1-layout */
            break;
        case 2:
            *(u16 *)((u8 *)arg1 + 0xA0 + i * 2) /* PS1-layout */ = (u32)ent[0xC] << 4; /* PS1-layout */
            break;
        default:
            *(u16 *)((u8 *)arg1 + 0xA0 + i * 2) /* PS1-layout */ = (u32)ent[0xD] << 4; /* PS1-layout */
            break;
        }
        *(u16 *)((u8 *)arg1 + 0xB8 + i * 2) /* PS1-layout */ = *(u16 *)((u8 *)arg1 + 0xA0 + i * 2); /* PS1-layout */
        arg1->pts.links[i].f4 = 0;
        arg1->pts.links[i].f0 = 0;
        arg1->pts.f130[i] = 0xFF;
        i++;
    } while (i < 0xC);
    sum = *(u16 *)((u8 *)arg1 + 0xBC) + (*(u16 *)((u8 *)arg1 + 0xBA) + (*(u16 *)((u8 *)arg1 + 0xCA) + *(u16 *)((u8 *)arg1 + 0xB8))); /* PS1-layout */
    arg0->fB0 = sum;
    arg0->fB2 = sum;
    arg0->f6E = sum;
    func_8010EBC0(arg0, (u8 *)arg1, 0xC, 0x4210);
    for (i = 0; i < 0x10; i++) {
        StgPos *pt = (StgPos *)((u8 *)arg1 + (i * 8 + 0x20)); /* PS1-layout */

        pt->x = D_8011BE40[i].x + arg0->pos.x;
        pt->y = D_8011BE40[i].y + arg0->pos.y;
        pt->z = D_8011BE40[i].z + arg0->pos.z;
    }
    *(u8 *)((u8 *)arg1 + 0x1E) /* PS1-layout */ = ent[9]; /* PS1-layout */
    *(s32 *)((u8 *)arg1 + 0xC) /* PS1-layout */ = func_80105A0C(arg0, 0, (u8 *)arg1 + 0x20); /* PS1-layout */
    *(s32 *)((u8 *)arg1 + 0x10) /* PS1-layout */ = PS1_A(func_80101B58(arg0, 1, (u8 *)arg1 + 0x38)); /* PS1-layout */
    arg1->pts.f14 = 2;
    *(s16 *)((u8 *)arg1 + 0x18) /* PS1-layout */ = 0;
    *(s16 *)((u8 *)arg1 + 0x1A) /* PS1-layout */ = 0;
    *(s32 *)((u8 *)arg1 + 0x4) /* PS1-layout */ = 0;
    *(s32 *)((u8 *)arg1 + 0x8) /* PS1-layout */ = 0;
    arg1->pts.f1F = 0;
    *(u8 *)((u8 *)arg1 + 0x13C) /* PS1-layout */ = 0;
    *(u8 *)((u8 *)arg1 + 0x13D) /* PS1-layout */ = 0;
    *(u8 *)((u8 *)arg1 + 0x13E) /* PS1-layout */ = 0;
    arg1->pts.f13F = 0;
    arg1->pts.f141 = 0;
    arg1->pts.f140 = 0;
    arg1->pts.f142 = 0;
    arg1->f144 = 0;
    func_80036478(arg1->sub, 0, 0);
    arg0->fAD = 0xFF;
    arg0->f0C = 0;
    arg0->f48 = 0;
    arg0->f46 = 0;
    arg0->f44 = 0;
    arg0->f50 = 0;
    arg0->f4E = 0;
    arg0->f4C = 0;
    arg0->f78 = 0;
    arg0->fAC = 0;
    arg0->f08 = 1;
    arg0->f09 = 0;
    arg0->state = 0;
    arg0->f0B = 0;
}


void func_8010DD10(ObjHdr *, s32 *);
void func_8010E164(StgRec *, StgPoints *);
void func_8010E514(StgRec *, StgPoints *);
void func_8010E660(StgRec *, StgPoints *);
typedef void StgFnTail(StgRec *, StgSubTail *);
extern u32 D_8011BE14[11];

/* Per frame: calls func_8010DD10 when the halfword f14 at +0x14 of the buffer has mask 0x02 set,
 * then func_8010E164(arg0, arg1) and D_8011BE14[f09](arg0, h). When mask 0x01 of f14 is set, f09 is
 * replaced by a transition (f09 0 gives 9; 3 and 5 give 7, or 2 with mask 0x40; 1 and 6 give 8, or
 * 4 with mask 0x40; 2 and 4 give 9, or 10 with mask 0x40; 7 gives 1 on mask 0x10 or 2 on mask 0x20
 * unless mask 0x40, which gives 2; 8 gives 3 on mask 0x08 or 4 on mask 0x20 unless mask 0x40, which
 * gives 4; 9 gives 10 on mask 0x40, else 5 on mask 0x08, else 6 on mask 0x10; 10 sets f08 = 2 and
 * f09 = 0), then state = 0 and f14 &= 0xFFC6. After that, whether or not mask 0x01 was set, it
 * calls func_8010E514 when mask 0x02 is set, always calls func_8010E660, and sets the byte f1F to
 * (f1F + 2) & 0x1F. */
void func_8010CC54(StgRec *arg0, s32 *h) {
    StgPoints *arg1 = (StgPoints *)h;
    u32 v; /* the shared store of the default or the 0x40 variant: if/else arms per case move the cases around */

    if (arg1->f14 & 2) {
        func_8010DD10((ObjHdr *)arg0, h);
    }
    func_8010E164(arg0, arg1);
    PS1_FN(StgFnTail, D_8011BE14[arg0->f09])(arg0, (StgSubTail *)h);
    if (arg1->f14 & 1) {
        /* arg0->f09 is read again here (after the call): caching it in a local changes 44 lines (564 -> 568 bytes) */
        switch (arg0->f09) {
        case 0:
            arg0->f09 = 9;
            break;
        case 3:
        case 5:
            v = 7;
            if (arg1->f14 & 0x40) {
                v = 2;
            }
            arg0->f09 = v;
            break;
        case 1:
        case 6:
            v = 8;
            if (arg1->f14 & 0x40) {
                v = 4;
            }
            arg0->f09 = v;
            break;
        case 2:
        case 4:
            v = 9;
            if (arg1->f14 & 0x40) {
                v = 10;
            }
            arg0->f09 = v;
            break;
        case 7:
            if (!(arg1->f14 & 0x40)) {
                if (arg1->f14 & 0x10) {
                    arg0->f09 = 1;
                } else if (arg1->f14 & 0x20) {
                    arg0->f09 = 2;
                }
            } else {
                arg0->f09 = 2;
            }
            break;
        case 8:
            if (!(arg1->f14 & 0x40)) {
                if (arg1->f14 & 8) {
                    arg0->f09 = 3;
                } else if (arg1->f14 & 0x20) {
                    arg0->f09 = 4;
                }
            } else {
                arg0->f09 = 4;
            }
            break;
        case 9:
            if (arg1->f14 & 0x40) {
                arg0->f09 = 10;
            } else if (arg1->f14 & 8) {
                arg0->f09 = 5;
            } else if (arg1->f14 & 0x10) {
                arg0->f09 = 6;
            }
            break;
        case 10:
            arg0->f08 = 2;
            arg0->f09 = 0;
            break;
        }
        arg0->state = 0;
        arg1->f14 = arg1->f14 & 0xFFC6;
    }
    if (arg1->f14 & 2) {
        func_8010E514(arg0, arg1);
    }
    func_8010E660(arg0, arg1);
    arg1->f1F = (arg1->f1F + 2) & 0x1F;
}

/* Switch on f09. Case 0 zeroes the sub f18, f4C, f4E and f50, f09++ and falls into case 1, which
 * counts the halfword sub f18 up while it is below 0x1FC and sets steps on it (0 gives f4C = f4E =
 * -1; 0x10 gives f4C = f4E = 0 and f0C = 1; 0x30 gives f4E = 1; 0x40 gives f4E = 0; 0x88 gives f50
 * = -1); at 0x1FC it zeroes sub f18, f4C, f4E and f50 and does f09++. Always then adds f4C, f4E and
 * f50 to f44, f46 and f48, those to pos.x, pos.y and pos.z; when the sub f14 has mask 0x04 set it
 * sets pos to (-0x1000, -0x400, 0x400) and clears that mask. Last, f1C, f20 and f24 get pos.x,
 * pos.y and pos.z << 16. */
void func_8010CE88(StgRec *arg0, s32 *h) {
    StgSubTail *arg1 = (StgSubTail *)h;
    s16 temp_v1_2;
    u8 temp_v1;

    temp_v1 = arg0->f09;
    switch (temp_v1) {
    case 0:
        arg1->f18 = 0;
        arg0->f4C = 0;
        arg0->f4E = 0;
        arg0->f50 = 0;
        arg0->f09 += 1;
        /* fallthrough */
    case 1:
        temp_v1_2 = arg1->f18;
        if (temp_v1_2 < 0x1FC) {
            switch (temp_v1_2) {
            case 0x0:
                arg0->f4C = -1;
                arg0->f4E = -1;
                break;
            case 0x10:
                arg0->f4C = 0;
                arg0->f4E = 0;
                arg0->f0C = 1;
                break;
            case 0x30:
                arg0->f4E = 1;
                break;
            case 0x40:
                arg0->f4E = 0;
                break;
            case 0x88:
                arg0->f50 = -1;
                break;
            }
            arg1->f18 = (u16) arg1->f18 + 1;
        } else {
            arg1->f18 = 0;
            arg0->f4C = 0;
            arg0->f4E = 0;
            arg0->f50 = 0;
            arg0->f09 += 1;
        }
        break;
    }
    arg0->f44 = (u16) arg0->f44 + (u16) arg0->f4C;
    arg0->f46 = (u16) arg0->f46 + (u16) arg0->f4E;
    arg0->f48 = (u16) arg0->f48 + (u16) arg0->f50;
    arg0->pos.x = (u16) arg0->pos.x + (u16) arg0->f44;
    arg0->pos.y = (u16) arg0->pos.y + (u16) arg0->f46;
    arg0->pos.z = (u16) arg0->pos.z + (u16) arg0->f48;
    if ((u16) arg1->f14 & 4) {
        arg0->pos.x = -0x1000;
        arg0->pos.y = -0x400;
        arg0->pos.z = 0x400;
        arg1->f14 = (u16) arg1->f14 & 0xFFFB;
    }
    arg0->f1C = (u32)arg0->pos.x << 0x10;
    arg0->f20 = (u32)arg0->pos.y << 0x10;
    arg0->f24 = (u32)arg0->pos.z << 0x10;
}

void func_8010E7F8(StgRec *arg0, s32 *arg1);
void func_8010E924(StgRec *arg0, StgSubTail *arg1);

/* The +0x308 sub-record of the stage record as this handler sees it (PS1-layout: offsets from 0x308 in the comments; the 0x140 byte is StgRec's 0x448). */
typedef struct {
    u8 pad0[0x14];
    s16 f14;        /* 0x14 (StgRec f31C) */
    u8 pad16[0x2];
    s16 f18;        /* 0x18 (StgRec f320) */
    u8 pad1A[0x126];
    u8 f140;        /* 0x140 (StgRec 0x448) */
    u8 pad141[0x3];
} StgSub308;
PS1_LAYOUT(StgSub308, 0x144);

/* Switch on state. Case 0 zeroes sub f18, f4C, f4E and f50 and does state++. Case 1 counts sub f18
 * up to 0xD0 (f50 = -1 at 0, 0 at 0x10, 1 at 0xC0), then zeroes it, sets mask 0x04 in sub f14 and
 * zeroes f4C, f4E and f50. Case 2 counts it up to 0x1F0 (f50 = 1 at 0, 0 at 0x10; f4E = 1 at 0x100,
 * 0 at 0x110; f4E = f50 = -1 at 0x1E0), then zeroes it, ORs sub f14 with 5, zeroes f4C, f4E and f50
 * and sets mask 0x01 in the byte at sub + 0x140. Always then adds f4C, f4E, f50 to f44, f46, f48
 * and those to pos. When sub f14 has mask 0x04 set, pos is set to (0, -0x1A00, -0x600) with state++
 * if state is 1, else to (0, -0xC00, 0x1800), and the mask is cleared. Last f1C, f20 and f24 get
 * pos.x, pos.y and pos.z << 16. */
void func_8010D04C(StgRec *arg0, StgSubTail *h) {
    StgSub308 *arg1 = (StgSub308 *)h;
    s16 temp_v1;

    switch (arg0->state) {
    case 0:
        arg1->f18 = 0;
        arg0->f4C = 0;
        arg0->f4E = 0;
        arg0->f50 = 0;
        arg0->state += 1;
        break;
    case 1:
        temp_v1 = arg1->f18;
        if (temp_v1 < 0xD0) {
            switch (temp_v1) {
            case 0x0:
                arg0->f50 = -1;
                break;
            case 0x10:
                arg0->f50 = 0;
                break;
            case 0xC0:
                arg0->f50 = 1;
                break;
            }
            arg1->f18 = (u16) arg1->f18 + 1;
        } else {
            arg1->f18 = 0;
            arg1->f14 = (u16) arg1->f14 | 4;
            arg0->f4C = 0;
            arg0->f4E = 0;
            arg0->f50 = 0;
        }
        break;
    case 2:
        temp_v1 = arg1->f18;
        if (temp_v1 < 0x1F0) {
            switch (temp_v1) {
            case 0x0:
                arg0->f50 = 1;
                break;
            case 0x10:
                arg0->f50 = 0;
                break;
            case 0x100:
                arg0->f4E = 1;
                break;
            case 0x110:
                arg0->f4E = 0;
                break;
            case 0x1E0:
                arg0->f4E = -1;
                arg0->f50 = -1;
                break;
            }
            arg1->f18 = (u16) arg1->f18 + 1;
        } else {
            arg1->f18 = 0;
            arg1->f14 = (u16) arg1->f14 | 5;
            arg0->f4C = 0;
            arg0->f4E = 0;
            arg0->f50 = 0;
            arg1->f140 |= 1;
        }
        break;
    }
    arg0->f44 = (u16) arg0->f44 + (u16) arg0->f4C;
    arg0->f46 = (u16) arg0->f46 + (u16) arg0->f4E;
    arg0->f48 = (u16) arg0->f48 + (u16) arg0->f50;
    arg0->pos.x = (u16) arg0->pos.x + (u16) arg0->f44;
    arg0->pos.y = (u16) arg0->pos.y + (u16) arg0->f46;
    arg0->pos.z = (u16) arg0->pos.z + (u16) arg0->f48;
    if ((u16) arg1->f14 & 4) {
        if (arg0->state == 1) {
            arg0->pos.y = -0x1A00;
            arg0->pos.x = 0;
            arg0->pos.z = -0x600;
            arg0->state += 1;
        } else {
            arg0->pos.y = -0xC00;
            arg0->pos.x = 0;
            arg0->pos.z = 0x1800;
        }
        arg1->f14 = (u16) arg1->f14 & 0xFFFB;
    }
    arg0->f1C = (u32)arg0->pos.x << 0x10;
    arg0->f20 = (u32)arg0->pos.y << 0x10;
    arg0->f24 = (u32)arg0->pos.z << 0x10;
}

/* When state is 0, zeroes sub f18, f4C, f4E and f50 and does state++. Counts sub f18 up while it is
 * below 0x2F8 and sets steps on it (0 gives f4C = 0 and f4E = -1; 0x74 gives f4C = 1 if f09 is 1,
 * else -1; 0x16C gives f4E = 1; 0x17C sets mask 0x04 in sub f14; 0x10 and 0x18C give f4E = 0; 0x274
 * gives f4C = -1 if f09 is 1, else 1; 0x84 and 0x284 give f4C = 0; 0x2E8 gives f4E = -1); at 0x2F8
 * it zeroes sub f18, ORs sub f14 with 5 and zeroes f4C and f4E. Always then adds f4C, f4E, f50 to
 * f44, f46, f48 and those to pos. When sub f14 has mask 0x04 set, pos.x and pos.y become 0 and
 * -0x1A00 with state++ if state is 1, else pos.x = 0x1000 if f09 is 1 (else -0x1000) and pos.y =
 * -0x340, and the mask is cleared. Last f1C, f20 and f24 get pos.x, pos.y and pos.z << 16. */
void func_8010D2CC(StgRec *arg0, StgSubTail *arg1) {
    s16 temp_v1;
    s16 var_a0; /* the narrow -1/1 value: widening it to s32 changes four lines */

    if (arg0->state == 0) {
        arg1->f18 = 0;
        arg0->f4C = 0;
        arg0->f4E = 0;
        arg0->f50 = 0;
        arg0->state += 1;
    }
    temp_v1 = arg1->f18;
    if (temp_v1 < 0x2F8) {
        switch (temp_v1) {
        case 0x0:
            arg0->f4C = 0;
            arg0->f4E = -1;
            break;
        case 0x74:
            var_a0 = -1;
            if (arg0->f09 == 1) {
                var_a0 = 1;
            }
            arg0->f4C = var_a0;
            break;
        case 0x16C:
            arg0->f4E = 1;
            break;
        case 0x17C:
            arg1->f14 = arg1->f14 | 4;
            break;
        case 0x10:
        case 0x18C:
            arg0->f4E = 0;
            break;
        case 0x274:
            var_a0 = 1;
            if (arg0->f09 == 1) {
                var_a0 = -1;
            }
            arg0->f4C = var_a0;
            break;
        case 0x84:
        case 0x284:
            arg0->f4C = 0;
            break;
        case 0x2E8:
            arg0->f4E = -1;
            break;
        }
        arg1->f18 = arg1->f18 + 1;
    } else {
        arg1->f18 = 0;
        arg1->f14 = arg1->f14 | 5;
        arg0->f4C = 0;
        arg0->f4E = 0;
    }
    arg0->f44 = arg0->f44 + arg0->f4C;
    arg0->f46 = arg0->f46 + arg0->f4E;
    arg0->f48 = arg0->f48 + arg0->f50;
    arg0->pos.x = arg0->pos.x + arg0->f44;
    arg0->pos.y = arg0->pos.y + arg0->f46;
    arg0->pos.z = arg0->pos.z + arg0->f48;
    if (arg1->f14 & 4) {
        if (arg0->state == 1) {
            arg0->pos.x = 0;
            arg0->pos.y = -0x1A00;
            arg0->state += 1;
        } else {
            s16 var_v1 = -0x1000;
            if (arg0->f09 == 1) {
                var_v1 = 0x1000;
            }
            arg0->pos.x = var_v1;
            arg0->pos.y = -0x340;
        }
        arg1->f14 = arg1->f14 & 0xFFFB;
    }
    arg0->f1C = (u32)arg0->pos.x << 0x10;
    arg0->f20 = (u32)arg0->pos.y << 0x10;
    arg0->f24 = (u32)arg0->pos.z << 0x10;
}

/* When state is 0, zeroes sub f18, f4C, f4E and f50 and does state++. Calls func_8010E7F8(arg0,
 * arg1) when f09 is 2 or 4, else func_8010E924(arg0, arg1). Then adds f4C, f4E, f50 to f44, f46,
 * f48 and those to pos. When sub f14 has mask 0x04 set, switches on f09 (5 gives pos (-0x1000,
 * -0x340, 0x600); 6 gives (0x1000, -0x340, 0x600); 2 and 4 give (0, -0xC00, 0x1800)) and clears
 * that mask. Last f1C, f20 and f24 get pos.x, pos.y and pos.z << 16. */
void func_8010D534(StgRec *arg0, StgSubTail *arg1) {
    u8 temp_v1;
    u8 temp_v1_2;

    if (arg0->state == 0) {
        arg1->f18 = 0;
        arg0->f4C = 0;
        arg0->f4E = 0;
        arg0->f50 = 0;
        arg0->state += 1;
    }
    temp_v1 = arg0->f09;
    if ((temp_v1 == 2) || (temp_v1 == 4)) {
        func_8010E7F8(arg0, (s32 *) arg1);
    } else {
        func_8010E924(arg0, arg1);
    }
    arg0->f44 = (u16) arg0->f44 + (u16) arg0->f4C;
    arg0->f46 = (u16) arg0->f46 + (u16) arg0->f4E;
    arg0->f48 = (u16) arg0->f48 + (u16) arg0->f50;
    arg0->pos.x = (u16) arg0->pos.x + (u16) arg0->f44;
    arg0->pos.y = (u16) arg0->pos.y + (u16) arg0->f46;
    arg0->pos.z = (u16) arg0->pos.z + (u16) arg0->f48;
    if ((u16) arg1->f14 & 4) {
        temp_v1_2 = arg0->f09;
        switch (temp_v1_2) {
        case 5:
            arg0->pos.x = -0x1000;
            arg0->pos.y = -0x340;
            arg0->pos.z = 0x600;
            break;
        case 6:
            arg0->pos.x = 0x1000;
            arg0->pos.y = -0x340;
            arg0->pos.z = 0x600;
            break;
        case 4:
        case 2:
            arg0->pos.y = -0xC00;
            arg0->pos.x = 0;
            arg0->pos.z = 0x1800;
            break;
        }
        arg1->f14 = (u16) arg1->f14 & 0xFFFB;
    }
    arg0->f1C = (u32)arg0->pos.x << 0x10;
    arg0->f20 = (u32)arg0->pos.y << 0x10;
    arg0->f24 = (u32)arg0->pos.z << 0x10;
}

/* The part of the second record the function reads (PS1-layout): a flag halfword at 0x14, a halfword with a 3-bit field at 0x16, a timer
 * halfword at 0x18, a base halfword at 0x1C, three byte counters at 0x13C..0x13E, a flag byte at 0x140 and a word at 0x144. */
typedef struct {
    u8 pad0[0x14];
    u16 f14;        /* 0x14 */
    u16 f16;        /* 0x16 */
    s16 f18;        /* 0x18 */
    u16 pad1A;
    u16 f1C;        /* 0x1C */
    u8 pad1E[0x11E];
    u8 f13C;        /* 0x13C */
    u8 f13D;        /* 0x13D */
    u8 f13E;        /* 0x13E */
    u8 pad13F;
    u8 f140;        /* 0x140 */
    u8 pad141[3];
    s32 f144;       /* 0x144 */
} StgCounters;
PS1_LAYOUT(StgCounters, 0x148);
void func_8010ECD4(StgRec *arg0, StgCounters *arg1);
void func_8010EE0C(StgRec *arg0, StgRec *arg1, s32 arg2);
void func_8010EFC8(StgRec *arg0, StgRec *arg1, s32 arg2);

extern s16 D_800BBCF8[];

/* Works on the counter buffer at arg1. When state is 0, clears the word at +0x144, increments the
 * byte at +0x13C if f09 is 7, else the byte at +0x13D, saves pos.y in +0x1C and clears +0x18; with
 * mask 0x40 set in the halfword at +0x14 it ORs that with 1 and returns, else state++. While the
 * halfword at +0x18 is below 0xC0 it picks sel from it (0x14 and 0x74 give 0, 0x28 and 0x88 give 1,
 * 0x3C and 0x9C give 2) and increments it; otherwise it zeroes it and calls func_8010ECD4(arg0,
 * arg1). Calls func_8010EE0C(arg0, arg1, sel) when sel was set. When +0x18 equals 0xC0, sets mask
 * 0x04 in the byte at +0x140 if it is clear and the word at +0x144 is nonzero. With mask 0x40 set
 * in +0x14 and (+0x18 & 0x3F) zero, zeroes +0x18 and sets mask 0x01 in +0x14. Last pos.y = (+0x1C)
 * + (D_800BBCF8[+0x18 & 0x3F] * 0x400 >> 16) and f20 = pos.y << 16. */
void func_8010D6EC(StgRec *arg0, StgSubTail *arg1) {
    StgCounters *ctr = (StgCounters *)arg1; /* PS1-layout: the table passes the record as StgSubTail; this function views it as the counter record */
    s32 sel = -1;
    s32 y;
    s32 flags;
    u16 base; /* narrow: the base is read into a halfword local first so the stores to +0x18 and +0x1C come after both loads (widening it to s32 changes 1 line) */

    if (arg0->state == 0) {
        ctr->f144 = 0;
        if (arg0->f09 == 7) {
            ctr->f13C += 1;
        } else {
            ctr->f13D += 1;
        }
        base = arg0->pos.y;
        flags = ctr->f14;
        ctr->f18 = 0;
        ctr->f1C = base;
        if (flags & 0x40) {
            ctr->f14 = flags | 1;
            return;
        }
        arg0->state += 1;
    }
    if (ctr->f18 < 0xC0) {
        switch (ctr->f18) {
        case 0x74:
        case 0x14:
            sel = 0;
            break;
        case 0x88:
        case 0x28:
            sel = 1;
            break;
        case 0x3C:
        case 0x9C:
            sel = 2;
            break;
        }
        ctr->f18 = ctr->f18 + 1;
    } else {
        ctr->f18 = 0;
        func_8010ECD4(arg0, ctr);
    }
    if (sel != -1) {
        func_8010EE0C(arg0, (StgRec *)ctr, sel);
    }
    if (ctr->f18 == 0xC0) {
        if (!(ctr->f140 & 4) && (ctr->f144 != 0)) {
            ctr->f140 |= 4;
        }
    }
    if ((ctr->f14 & 0x40) && !(ctr->f18 & 0x3F)) {
        ctr->f18 = 0;
        ctr->f14 |= 1;
    }
    y = ctr->f1C + (D_800BBCF8[ctr->f18 & 0x3F] * 0x400 >> 16); /* matching form: a plain >> 6 of the table entry compiles to lhu, sll 16, sra 22; the original loads it with lh, sra 6 */
    arg0->pos.y = y;
    arg0->f20 = (u32)y << 0x10;
}

/* Sibling of func_8010D6EC on the same counter record, a 0xC0-step ramp: at state 0 saves pos.y in +0x1C, clears +0x18 and bumps
 * the byte +0x13E (mask 0x40 of +0x14 set: ORs 1 into it and returns). Then +0x18 counts up; below 0xC0 each multiple of 24
 * calls func_8010EFC8 with its index, at 0x100 it restarts and calls func_8010ECD4. pos.y = +0x1C + a table wave. */
void func_8010D908(StgRec *arg0, StgSubTail *arg1) {
    StgCounters *ctr = (StgCounters *)arg1; /* PS1-layout: the table passes the record as StgSubTail; this function views it as the counter record */
    s32 sel = -1;
    s32 y;
    s32 flags;
    u16 base; /* narrow: the stores to +0x18 and +0x1C come after the loads of +0x16 and +0x14; widening it to u32 or s32 changes 1 line */

    if (arg0->state == 0) {
        base = arg0->pos.y;
        ctr->f13E += 1;
        flags = ctr->f14;
        ctr->f18 = 0;
        ctr->f1C = base;
        if (flags & 0x40) {
            ctr->f14 = flags | 1;
            return;
        }
        arg0->state += 1;
    }
    if (ctr->f18 < 0x100) {
        if (ctr->f18 < 0xC0 && ctr->f18 % 24 == 0) {
            sel = ctr->f18 / 24;
        }
        ctr->f18 = ctr->f18 + 1;
    } else {
        ctr->f18 = 0;
        func_8010ECD4(arg0, ctr);
    }
    if (sel != -1) {
        func_8010EFC8(arg0, (StgRec *)ctr, sel);
    }
    if ((ctr->f14 & 0x40) && !(ctr->f18 & 0x3F)) {
        ctr->f18 = 0;
        ctr->f14 |= 1;
    }
    y = ctr->f1C + (D_800BBCF8[ctr->f18 & 0x3F] * 0x400 >> 16); /* matching form: as in func_8010D6EC (lh, sra 6) */
    arg0->pos.y = y;
    arg0->f20 = (u32)y << 0x10;
}

/* The effect-owner record: the two effect records it spawned (by address, at +4 and +8) and the sway counters (PS1-layout, 0x144 bytes viewed). */
typedef struct {
    u8 pad0[0x4];
    u32 f04;        /* 0x04, address of a StgRec */
    u32 f08;        /* 0x08, address of a StgRec */
    u8 padC[0x8];
    u16 f14;        /* 0x14 */
    u8 pad16[0x2];
    s16 f18;        /* 0x18 */
    u16 f1A;        /* 0x1A */
    u16 f1C;        /* 0x1C */
    u8 pad1E[0x122];
    u8 f140;        /* 0x140 */
    u8 pad141[0x3];
} StgFxHold;
void func_8010EA58(StgRec *arg0, s32 *arg1);

extern u16 D_8011BEC8[3]; /* the three offsets 0x8011BEC8/CA/CC as one table: three scalar externs let cc1 hoist the loads above the pos stores (12 lines differ, 8 bytes shorter) */

/* The two effect records a caller keeps by address at +4 and +8 (PS1-layout, 0xC bytes viewed). */
typedef struct {
    u8 pad0[0x4];
    u32 f04;
    u32 f08;
} StgFxPair;
void func_8010F0D8(StgRec *arg0, StgFxPair *arg1);

void func_800318D8(u8 *);

/* Switch on state. Case 0 zeroes the halfwords f18 and f1A and f4E and f50 of the record, state++
 * and falls into case 1, which calls func_8010EA58. Case 2 ORs the byte f140 with 0x40, calls
 * func_8010F0D8 and does state++. Case 3 waits until the record held at the word f04 or the one at
 * f08 is non-NULL with f0C nonzero, then sets f18 = 0 and state++. Case 4 counts f18 up to 0x5A (at
 * f18 == 0 it ORs 0x80 into f0C of each non-NULL held record and zeroes the words f04 and f08),
 * then sets state = 2. When state >= 2 afterwards, pos.y = f1C + (D_800BBCF8[f1A & 0x3F] * 0x400 >>
 * 16) and f20 = pos.y << 16; each non-NULL held record gets pos.y = pos.y + D_8011BEC8[1]; f1A++
 * and, when (f14 & 0x100) is set and (f1A & 0x3F) == 0, func_800318D8 is called on each non-NULL
 * held record and f14 is ORed with 1. */
void func_8010DA94(StgRec *arg0, StgSubTail *arg1) {
    StgFxHold *fx = (StgFxHold *)arg1; /* PS1-layout: the table passes the record as StgSubTail; this function views it as the effect owner */
    StgRec *e;
    StgRec *e1;
    StgRec *e2;
    StgRec *e3;
    StgRec *e4;
    s32 y;

    switch (arg0->state) {
    case 0:
        fx->f18 = 0;
        fx->f1A = 0;
        arg0->f4E = 0;
        arg0->f50 = 0;
        arg0->state += 1;
        /* fallthrough */
    case 1:
        func_8010EA58(arg0, (s32 *)fx);
        break;
    case 2:
        fx->f140 |= 0x40;
        func_8010F0D8(arg0, (StgFxPair *)fx);
        arg0->state = arg0->state + 1;
        break;
    case 3:
        e1 = PS1_P(StgRec, fx->f04);
        if ((e1 != NULL && e1->f0C != 0) || ((e2 = PS1_P(StgRec, fx->f08)) != NULL && e2->f0C != 0)) {
            fx->f18 = 0;
            arg0->state = arg0->state + 1;
        }
        break;
    case 4:
        if (fx->f18 < 0x5A) {
            if (fx->f18 == 0) {
                e3 = PS1_P(StgRec, fx->f04);
                if (e3 != NULL) {
                    e3->f0C = e3->f0C | 0x80;
                    fx->f04 = 0;
                }
                e4 = PS1_P(StgRec, fx->f08);
                if (e4 != NULL) {
                    e4->f0C = e4->f0C | 0x80;
                    fx->f08 = 0;
                }
            }
            fx->f18 = fx->f18 + 1;
        } else {
            arg0->state = 2;
        }
        break;
    }
    if (arg0->state >= 2) {
        y = fx->f1C + (D_800BBCF8[fx->f1A & 0x3F] * 0x400 >> 16); /* matching form: a plain >> 6 of the table entry compiles to lhu, sll 16, sra 22; the original loads it with lh, sra 6 */
        arg0->pos.y = y;
        arg0->f20 = (u32)y << 16;
        e = PS1_P(StgRec, fx->f04);
        if (e != NULL) {
            e->pos.y = arg0->pos.y + D_8011BEC8[1]; /* pos.y is reread, not cached in a local: caching it changes 11 lines and shrinks the function from 636 to 628 bytes */
        }
        e = PS1_P(StgRec, fx->f08);
        if (e != NULL) {
            e->pos.y = arg0->pos.y + D_8011BEC8[1]; /* pos.y is reread, as above */
        }
        fx->f1A = fx->f1A + 1;
        if ((fx->f14 & 0x100) && (fx->f1A & 0x3F) == 0) {
            e = PS1_P(StgRec, fx->f04);
            if (e != NULL) {
                func_800318D8((u8 *)e);
            }
            e = PS1_P(StgRec, fx->f08);
            if (e != NULL) {
                func_800318D8((u8 *)e);
            }
            fx->f14 = fx->f14 | 1;
        }
    }
}

/* The per-frame countdown of the twelve slots of the point buffer: the slot's link word (low 24 bits: the amount, bits 0x18000000: armed) takes its
 * timer down, and a timer that runs out clears the slot, sets a flag bit in the record at +0xC/+0x10 and starts the effect for the point. */
/* The per-frame countdown of the twelve slots of the point buffer: the slot's link word (low 24 bits: the amount, bits 0x18000000: armed) takes its
 * timer down, and a timer that runs out clears the slot, sets a flag bit in the record at +0xC/+0x10 and starts the effect for the point. */
void func_8010DD10(ObjHdr *h, s32 *buf) {
    /* the record and the buffer as locals cast from the parameters (the handler form): with typed parameters the allocator swaps arg0 and pt (16 lines) */
    StgRec *arg0 = (StgRec *)h;
    StgPoints *arg1 = (StgPoints *)buf;
    StgPos *pt;
    s16 i; /* stays s16: the asm sign-extends the index after the increment (sll/sra 16 before the loop comparison at 0x8010DF18/0x8010DF1C); an s32 index also changes 116 lines and shrinks the function from 1108 to 1080 bytes */
    s32 sum0; /* the amount of slots 0 and 10, 1 and 11, 9: three pending decrements, applied after the loop */
    s32 sum1;
    s32 sum9;
    u32 link;
    u32 amt;
    u8 *rec;
    u8 flags; /* stays u8: an s32 or u32 copy changes 10 lines and shrinks the function from 1108 to 1100 bytes */

    pt = arg1->pts;
    i = 0;
    sum9 = 0;
    sum0 = 0;
    sum1 = 0;
    do {
        link = arg1->links[i].f0;
        amt = link & 0x00FFFFFF; /* the 24-bit amount, not an OT address: written 0x00FFFFFF for the pc-check otmask lint */
        if (amt != 0) {
            pt = &arg1->pts[i];
            if (arg1->f130[i] == 0xFF && (link & 0x18000000)) {
                switch (i) {
                case 9:
                    sum9 = amt;
                    break;
                case 0:
                case 10:
                    sum0 = amt;
                    break;
                case 1:
                case 11:
                    sum1 = amt;
                    break;
                default:
                    *(u16 *)((u8 *)arg1 + 0xA0 + i * 2) -= amt; /* PS1-layout */
                    if ((s16)*(u16 *)((u8 *)arg1 + 0xA0 + i * 2) <= 0) { /* PS1-layout */
                        *(u16 *)((u8 *)arg1 + 0xA0 + i * 2) = 0; /* PS1-layout */
                        arg1->f130[i] = 0;
                        switch (i) {
                        case 2:
                            rec = PS1_P(u8, *(u32 *)((u8 *)arg1 + 0xC)); /* PS1-layout */
                            rec[0xC] |= 1; /* PS1-layout */
                            break;
                        case 3:
                            rec = PS1_P(u8, *(u32 *)((u8 *)arg1 + 0x10)); /* PS1-layout */
                            rec[0xC] |= 1; /* PS1-layout */
                            break;
                        case 4:
                            rec = PS1_P(u8, *(u32 *)((u8 *)arg1 + 0x10)); /* PS1-layout */
                            rec[0xC] |= 2; /* PS1-layout */
                            break;
                        case 5:
                            rec = PS1_P(u8, *(u32 *)((u8 *)arg1 + 0x10)); /* PS1-layout */
                            rec[0xC] |= 4; /* PS1-layout */
                            break;
                        case 6:
                            rec = PS1_P(u8, *(u32 *)((u8 *)arg1 + 0x10)); /* PS1-layout */
                            rec[0xD] |= 1; /* PS1-layout */
                            break;
                        case 7:
                            rec = PS1_P(u8, *(u32 *)((u8 *)arg1 + 0x10)); /* PS1-layout */
                            rec[0xD] |= 2; /* PS1-layout */
                            break;
                        case 8:
                            rec = PS1_P(u8, *(u32 *)((u8 *)arg1 + 0x10)); /* PS1-layout */
                            rec[0xD] |= 4; /* PS1-layout */
                            break;
                        }
                    }
                    func_8001A050(0xA0, pt);
                    func_8010EBC0(arg0, (u8 *)arg1, i, 0x7FFF);
                    break;
                }
            } else {
                func_8001A050(0x9B, pt);
            }
        }
        i++;
    } while (i < 0xC);
    if (sum0 != 0) {
        *(u16 *)((u8 *)arg1 + 0xA0) -= sum0; /* PS1-layout */
        if ((s16)*(u16 *)((u8 *)arg1 + 0xA0) <= 0) { /* PS1-layout */
            rec = PS1_P(u8, *(u32 *)((u8 *)arg1 + 0xC)); /* PS1-layout */
            *(u16 *)((u8 *)arg1 + 0xA0) = 0; /* PS1-layout */
            *((u8 *)arg1 + 0x13A) = 0; /* PS1-layout */
            arg1->f130[0] = 0;
            rec[0xC] |= 2; /* PS1-layout */
        }
        *(u16 *)((u8 *)arg1 + 0xB4) = *(u16 *)((u8 *)arg1 + 0xA0); /* PS1-layout */
        func_8001A050(0xA0, (StgPos *)((u8 *)arg1 + 0x70)); /* PS1-layout */
        func_8010EBC0(arg0, (u8 *)arg1, 0, 0x7FFF);
    }
    if (sum1 != 0) {
        *(u16 *)((u8 *)arg1 + 0xA2) -= sum1; /* PS1-layout */
        if ((s16)*(u16 *)((u8 *)arg1 + 0xA2) <= 0) { /* PS1-layout */
            rec = PS1_P(u8, *(u32 *)((u8 *)arg1 + 0xC)); /* PS1-layout */
            *(u16 *)((u8 *)arg1 + 0xA2) = 0; /* PS1-layout */
            *((u8 *)arg1 + 0x13B) = 0; /* PS1-layout */
            arg1->f130[1] = 0;
            rec[0xC] |= 4; /* PS1-layout */
        }
        *(u16 *)((u8 *)arg1 + 0xB6) = *(u16 *)((u8 *)arg1 + 0xA2); /* PS1-layout */
        func_8001A050(0xA0, (StgPos *)((u8 *)arg1 + 0x78)); /* PS1-layout */
        func_8010EBC0(arg0, (u8 *)arg1, 1, 0x7FFF);
    }
    if (sum9 != 0) {
        if (arg1->f14 & 0x80) {
            *(u16 *)((u8 *)arg1 + 0xB2) -= sum9; /* PS1-layout */
            if ((s16)*(u16 *)((u8 *)arg1 + 0xB2) <= 0) { /* PS1-layout */
                *(u16 *)((u8 *)arg1 + 0xB2) = 0; /* PS1-layout */
                *((u8 *)arg1 + 0x139) = 0; /* PS1-layout */
                arg1->f141 |= 0x70;
                arg1->f14 |= 0x100;
            }
            func_8010EBC0(arg0, (u8 *)arg1, 9, 0x7FFF);
            func_8001A050(0xA0, (StgPos *)((u8 *)arg1 + 0x68)); /* PS1-layout */
        } else {
            func_8001A050(0x9B, pt);
        }
    }
    arg0->fB2 = arg0->f6E;
    arg0->f6E = *(u16 *)((u8 *)arg1 + 0xA4) + (*(u16 *)((u8 *)arg1 + 0xA2) + (*(u16 *)((u8 *)arg1 + 0xB2) + *(u16 *)((u8 *)arg1 + 0xA0))); /* PS1-layout */
    flags = arg1->f141;
    if ((flags & 1) && !(flags & 2) && arg0->fB2 != arg0->f6E) {
        arg1->f140 |= 2;
        arg1->f141 |= 4;
    }
    if (!(arg1->f14 & 0x40) && (*(u32 *)((u8 *)arg1 + 0x130) & 0x00FFFFFF) == 0x10101) { /* PS1-layout: the flags 0x130..0x132 as one word; 0x00FFFFFF for the otmask lint */
        arg1->f141 |= 0xF;
        arg1->f14 |= 0x40;
    }
}

/* StgRec seen as 4-byte slots from +0xF8 (PS1-layout): byte 3 of slot i + 1 is the flag of point i. */
typedef struct {
    u8 pad0[0xF8];
    s8 slot[11][4];
} StgRecF8;
PS1_LAYOUT(StgRecF8, 0x124);

/* Loops i over 0 to 9. When f130[i] is 0 it allocates an entry with func_80031618 and, if that is
 * non-NULL, sets its kind to 1 and byte +4 to 0, then switches on i (2, 0, 1 and 9 set f2 = 0x14,
 * f3 = 1, 2, 3 and 4 respectively, f0E = 0 and the word at +0x44 to the address of pts[i]; any
 * other i sets kind = 5, f2 = 0x80, f3 = 0x41, copies pts[i] to f38, sets f0D = 1, sets slot[i +
 * 1][3] of the record to -1 and calls func_8001A050(0xA1, &pts[i])); f130[i] = 1 is set whether or
 * not the allocation succeeded. Else when f130[i] is 1 and i is 0, 1 or 2 it counts n. After the
 * loop, when n == 3 and mask 0x10 of f141 is clear it ORs f140 with 0x10, else when n == 1 and mask
 * 0x08 of f141 is clear it ORs f140 with 8. Then, when f142 has mask 0x01, each f130[i] for i = 3
 * to 8 that is not 0xFF is incremented; when it reaches 0xFF it sets slot[i + 1][3] of the record
 * to 0, copies the halfword at +0xB8 + i * 2 to +0xA0 + i * 2 and clears one mask in byte 0xC (i =
 * 3, 4, 5: ~1, ~2, ~4) or byte 0xD (i = 6, 7, 8: ~1, ~2, ~4) of the record whose address is the
 * word at +0x10. */
void func_8010E164(StgRec *arg0, StgPoints *arg1) {
    StgFx *fx;
    s16 i; /* stays s16: the asm sign-extends it after each increment (sll/sra 16 at 0x8010E30C/0x8010E310 and 0x8010E4D0/0x8010E4D4); an s32 index also changes 114 lines and shrinks the function from 944 to 860 bytes */
    s16 n; /* stays s16: the asm sign-extends the count after its increment (sll/sra 16 at 0x8010E320/0x8010E324); an s32 count also changes 22 lines (944 -> 928 bytes) */

    n = 0;
    for (i = 0; i < 10; i++) {
        if (arg1->f130[i] == 0) {
            fx = (StgFx *)func_80031618();
            if (fx != NULL) {
                fx->kind = 1;
                *((u8 *)fx + 4) = 0; /* PS1-layout: StgFx pad4 */
                /* the cases in the asm's order (2, 0, 1, 9) and their f2/f3 stores in its order */
                switch (i) {
                case 2:
                    fx->f2 = 0x14;
                    fx->f3 = 1;
                    fx->f0E = 0;
                    *(u32 *)((u8 *)fx + 0x44) = PS1_A(&arg1->pts[2]); /* PS1-layout: StgFx pad44 */
                    break;
                case 0:
                    fx->f2 = 0x14;
                    fx->f3 = 2;
                    fx->f0E = 0;
                    *(u32 *)((u8 *)fx + 0x44) = PS1_A(&arg1->pts[0]); /* PS1-layout: StgFx pad44 */
                    break;
                case 1:
                    fx->f3 = 3;
                    fx->f2 = 0x14;
                    fx->f0E = 0;
                    *(u32 *)((u8 *)fx + 0x44) = PS1_A(&arg1->pts[1]); /* PS1-layout: StgFx pad44 */
                    break;
                case 9:
                    fx->f3 = 4;
                    fx->f2 = 0x14;
                    fx->f0E = 0;
                    *(u32 *)((u8 *)fx + 0x44) = PS1_A(&arg1->pts[9]); /* PS1-layout: StgFx pad44 */
                    break;
                default:
                    fx->kind = 5;
                    fx->f2 = 0x80;
                    fx->f3 = 0x41;
                    fx->f38 = arg1->pts[i];
                    fx->f0D = 1;
                    ((StgRecF8 *)arg0)->slot[i + 1][3] = -1; /* PS1-layout */
                    func_8001A050(0xA1, &arg1->pts[i]);
                    break;
                }
            }
            arg1->f130[i] = 1;
        } else if (arg1->f130[i] == 1) {
            if (i == 2 || i == 0 || i == 1) {
                n++;
            }
        }
    }
    /* f141 is read in each test: one cached read changes 20 lines (944 -> 928 bytes) */
    if (n == 3 && !(arg1->f141 & 0x10)) {
        arg1->f140 |= 0x10;
    } else if (n == 1 && !(arg1->f141 & 8)) {
        arg1->f140 |= 8;
    }
    if (arg1->f142 & 1) {
        /* a while loop with the increment at the end of the body (the form the original has) */
        i = 3;
        while (i < 9) {
            if (arg1->f130[i] != 0xFF) {
                arg1->f130[i]++;
                if (arg1->f130[i] == 0xFF) {
                    ((StgRecF8 *)arg0)->slot[i + 1][3] = 0; /* PS1-layout */
                    *(u16 *)((u8 *)arg1 + 0xA0 + i * 2) = *(u16 *)((u8 *)arg1 + 0xB8 + i * 2); /* PS1-layout */
                    /* the flag bytes are s8: through u8 the masks narrow to andi 0xFE/0xFD/0xFB instead of the hoisted -2/-3/-5 */
                    switch (i) {
                    case 3:
                        PS1_P(s8, *(u32 *)((u8 *)arg1 + 0x10))[0xC] &= ~1; /* PS1-layout */
                        break;
                    case 4:
                        PS1_P(s8, *(u32 *)((u8 *)arg1 + 0x10))[0xC] &= ~2; /* PS1-layout */
                        break;
                    case 5:
                        PS1_P(s8, *(u32 *)((u8 *)arg1 + 0x10))[0xC] &= ~4; /* PS1-layout */
                        break;
                    case 6:
                        PS1_P(s8, *(u32 *)((u8 *)arg1 + 0x10))[0xD] &= ~1; /* PS1-layout */
                        break;
                    case 7:
                        PS1_P(s8, *(u32 *)((u8 *)arg1 + 0x10))[0xD] &= ~2; /* PS1-layout */
                        break;
                    case 8:
                        PS1_P(s8, *(u32 *)((u8 *)arg1 + 0x10))[0xD] &= ~4; /* PS1-layout */
                        break;
                    }
                }
            }
            i++;
        }
    }
}

void func_80051B68(u8 *rec, s32 kind, s32 arg, u32 val);


/* For each of 16 points, pts[i] = D_8011BE40[i] xyz plus the record's pos xyz, and for the first 12
 * sets links[i].f0 = 0. Then for the first 12 calls func_800341BC on pts[i] with D_8011BE40[i].w,
 * the record's f01 and links[i] (constants 0, 0x8000, 0x04880000, 0, 0x80), and finally
 * func_80051B68(rec, 1, -1, 0). */
void func_8010E514(StgRec *arg0, StgPoints *arg1) {
    s16 i; /* narrow: the asm re-extends the counter with an sll/sra pair by 0x10 on each use */

    for (i = 0; i < 0x10; i++) {
        StgPos *pt = (StgPos *)((u8 *)arg1 + (i * 8 + 0x20)); /* PS1-layout */

        pt->x = D_8011BE40[i].x + arg0->pos.x;
        pt->y = D_8011BE40[i].y + arg0->pos.y;
        pt->z = D_8011BE40[i].z + arg0->pos.z;
        if (i < 0xC) {
            arg1->links[i].f0 = 0;
        }
    }
    for (i = 0; i < 0xC; i++) {
        func_800341BC((u8 *)&arg1->pts[i], D_8011BE40[i].w, 0, 0x8000, arg0->f01, (u8 *)&arg1->links[i], 0x04880000, 0, 0x80);
    }
    func_80051B68((u8 *)arg0, 1, -1, 0);
}

void Cd_enqueue_2(s32, s32, s32);
void func_80053AA4(s32);
extern u32 D_80098A58;
extern s8 D_8011BED0[];

/* Switch on f0B. Case 0 sets f0B = 3 and returns when f141 is 0x7F; otherwise it scans f13F from 0
 * to 6 and sets f0B = 1 at the first index with its mask set in f140 and clear in f141. Case 1,
 * when the mask 0x800000 of D_80098A58 is clear, calls func_80053A08(4, D_8011BED0[f13F]), sets the
 * mask 1 << f13F in f141 and f0B = 2; otherwise, when that mask is already set in f141, it calls
 * func_80053AA4(4) and Cd_enqueue_2(0, 1, 0) and sets f0B = 0. Case 2 sets f0B = 0 when the mask
 * 0x800000 of D_80098A58 is clear. */
void func_8010E660(StgRec *arg0, StgPoints *arg1) {
    switch (arg0->f0B) {
    case 0:
        if (arg1->f141 == 0x7F) {
            arg0->f0B = 3;
            return;
        }
        for (arg1->f13F = 0; arg1->f13F < 7; arg1->f13F++) {
            if (((arg1->f140 >> arg1->f13F) & 1) && !((arg1->f141 >> arg1->f13F) & 1)) {
                arg0->f0B = 1;
                return;
            }
        }
        break;
    case 1:
        if (!(D_80098A58 & 0x800000)) {
            func_80053A08(4, D_8011BED0[arg1->f13F]);
            arg1->f141 |= 1U << arg1->f13F;
            arg0->f0B = 2;
        } else if ((arg1->f141 >> arg1->f13F) & 1) {
            func_80053AA4(4);
            Cd_enqueue_2(0, 1, 0);
            arg0->f0B = 0;
        }
        break;
    case 2:
        if (!(D_80098A58 & 0x800000)) {
            arg0->f0B = 0;
        }
        break;
    }
}

/* Steps the halfword counter at +0x18 of arg1. While it is below 0x1BC (signed), a switch on it sets
 * f50, f4C, f4E (0 gives f50 = 1; 0xAC gives f4C = 1 when f09 is 2, else -1; 0xBC gives f4C = 0;
 * 0x120 gives f4E = f50 = -1; 0x130 gives f4E = 0 and then, like 0x10, f50 = 0; 0x1AC gives f4C = -1
 * when f09 is 2, else 1, and f4E = 1) and the counter is incremented. From 0x1BC on it is set to 0,
 * the halfword at +0x14 is ORed with 5 and f4C, f4E, f50 are zeroed. */
void func_8010E7F8(StgRec *arg0, s32 *arg1) {
    s16 t = *(s16 *)((u8 *)arg1 + 0x18); /* PS1-layout */
    s16 v;

    if (t < 0x1BC) {
        switch (t) {
        case 0x0:
            arg0->f50 = 1;
            break;
        case 0xAC:
            v = -1;
            if (arg0->f09 == 2) {
                v = 1;
            }
            arg0->f4C = v;
            break;
        case 0xBC:
            arg0->f4C = 0;
            break;
        case 0x120:
            arg0->f4E = -1;
            arg0->f50 = -1;
            break;
        case 0x130:
            arg0->f4E = 0;
            /* fallthrough */
        case 0x10:
            arg0->f50 = 0;
            break;
        case 0x1AC:
            v = 1;
            if (arg0->f09 == 2) {
                v = -1;
            }
            arg0->f4C = v;
            arg0->f4E = 1;
            break;
        }
        *(u16 *)((u8 *)arg1 + 0x18) = *(u16 *)((u8 *)arg1 + 0x18) + 1; /* PS1-layout */
        return;
    }
    *(s16 *)((u8 *)arg1 + 0x18) = 0; /* PS1-layout */
    *(u16 *)((u8 *)arg1 + 0x14) = *(u16 *)((u8 *)arg1 + 0x14) | 5; /* PS1-layout */
    arg0->f4C = 0;
    arg0->f4E = 0;
    arg0->f50 = 0;
}

/* Steps the halfword f18 of arg1. While it is below 0x1BC (signed), a switch on it sets f4C, f4E,
 * f50 (0 gives f4C = 1 when f09 is 6, else -1, and f4E = 1; 0x10 zeroes f4C and f4E; 0x8C sets f4E
 * = f50 = -1; 0x9C zeroes f4E and f50; 0x100 gives f4C = -1 when f09 is 6, else 1; 0x110 zeroes
 * f4C; 0x1AC sets f50 = 1) and f18 is incremented. From 0x1BC on f18 is set to 0, f14 is ORed with
 * 5 and f4C, f4E, f50 are zeroed. */
void func_8010E924(StgRec *arg0, StgSubTail *arg1) {
    s16 step = arg1->f18;

    if (step < 0x1BC) {
        switch (step) {
        case 0:
            arg0->f4C = arg0->f09 == 6 ? 1 : -1;
            arg0->f4E = 1;
            break;
        case 0x10:
            arg0->f4C = 0;
            arg0->f4E = 0;
            break;
        case 0x8C:
            arg0->f4E = -1;
            arg0->f50 = -1;
            break;
        case 0x9C:
            arg0->f4E = 0;
            arg0->f50 = 0;
            break;
        case 0x100:
            arg0->f4C = arg0->f09 == 6 ? -1 : 1;
            break;
        case 0x110:
            arg0->f4C = 0;
            break;
        case 0x1AC:
            arg0->f50 = 1;
            break;
        }
        arg1->f18 = (u16)arg1->f18 + 1;
        return;
    }
    arg1->f18 = 0;
    arg1->f14 = (u16)arg1->f14 | 5;
    arg0->f4C = 0;
    arg0->f4E = 0;
    arg0->f50 = 0;
}

/* Steps the halfword at +0x18 of arg1. While it is below 0xB0 (signed), a switch on it sets f4E and
 * f50 (0 ORs the byte at +0x140 with 0x20 and sets both to 1; 0x10 zeroes both; 0x30 zeroes f50;
 * 0x20 sets f50 = -1; 0xA0 sets f4E = -1) and the counter is incremented; otherwise it is set to 0,
 * the halfword at +0x14 is ORed with 0x84, f4E and f50 are zeroed and state++. In both cases f46 +=
 * f4E, f48 += f50, pos.y += f46, pos.z += f48; when the halfword at +0x14 has mask 4 it sets pos.x
 * = 0, the halfword at +0x1C = -0x200, pos.y = -0x200, pos.z = 0x1A00 and clears that mask. Finally
 * f20 = pos.y << 16 and f24 = pos.z << 16. */
void func_8010EA58(StgRec *arg0, s32 *arg1) {
    s16 t = *(s16 *)((u8 *)arg1 + 0x18); /* PS1-layout */

    if (t < 0xB0) {
        switch (t) {
        case 0x0:
            *(u8 *)((u8 *)arg1 + 0x140) = *(u8 *)((u8 *)arg1 + 0x140) | 0x20; /* PS1-layout */
            arg0->f4E = 1;
            arg0->f50 = 1;
            break;
        case 0x10:
            arg0->f4E = 0;
            arg0->f50 = 0;
            break;
        case 0x30:
            arg0->f50 = 0;
            break;
        case 0x20:
            arg0->f50 = -1;
            break;
        case 0xA0:
            arg0->f4E = -1;
            break;
        }
        *(s16 *)((u8 *)arg1 + 0x18) = (u16)*(s16 *)((u8 *)arg1 + 0x18) + 1; /* PS1-layout */
    } else {
        *(s16 *)((u8 *)arg1 + 0x18) = 0; /* PS1-layout */
        *(u16 *)((u8 *)arg1 + 0x14) = *(u16 *)((u8 *)arg1 + 0x14) | 0x84; /* PS1-layout */
        arg0->f4E = 0;
        arg0->f50 = 0;
        arg0->state = arg0->state + 1;
    }
    arg0->f46 = (u16)arg0->f46 + (u16)arg0->f4E;
    arg0->f48 = (u16)arg0->f48 + (u16)arg0->f50;
    arg0->pos.y = (u16)arg0->pos.y + (u16)arg0->f46;
    arg0->pos.z = (u16)arg0->pos.z + (u16)arg0->f48;
    if (*(u16 *)((u8 *)arg1 + 0x14) & 4) { /* PS1-layout */
        arg0->pos.x = 0;
        *(s16 *)((u8 *)arg1 + 0x1C) = -0x200; /* PS1-layout */
        arg0->pos.y = -0x200;
        arg0->pos.z = 0x1A00;
        *(u16 *)((u8 *)arg1 + 0x14) = *(u16 *)((u8 *)arg1 + 0x14) & 0xFFFB; /* PS1-layout */
    }
    arg0->f20 = (u32)(s32)arg0->pos.y << 0x10;
    arg0->f24 = (u32)(s32)arg0->pos.z << 0x10;
}

/* With kind = (s16)arg2, sets the pad halfword of the 12 vectors at record offset 0x180. Kind 0xC
 * loops i over 0 to 11: when f6E > 0 and 0 < i < 4 and the halfword at arg1 + 0x9E + i * 2 is <= 0,
 * the pad is b + 0x4210 for b = arg1[0x1F] below 0x10, else 0x422F - b; every other pad is set to
 * arg3. Kind 9 sets all twelve pads to arg3. Any other kind sets only the pad of vectors[kind + 1]
 * to arg3. */
void func_8010EBC0(StgRec *arg0, u8 *arg1, s32 arg2, s32 arg3) {
    s16 kind = arg2; /* narrow: the asm sign-extends the parameter once (widening it changes 6 lines and shrinks the function from 276 to 268 bytes) */
    s16 i; /* narrow: the asm re-extends the loop counter each pass (widening it changes 51 lines and shrinks the function from 276 to 216 bytes) */
    s32 b;

    if (kind == 0xC) {
        for (i = 0; i < 0xC; i++) {
            if ((arg0->f6E > 0) && (i < 4)) {
                if (i > 0) {
                    /* the original forms this address as (arg1 + 0x9E) - (-(i * 2)): the plain sum puts the operands of the addu the other way round */
                    if (*(s16 *)((arg1 + 0x9E) - (-(i * 2))) <= 0) { /* PS1-layout */
                        b = arg1[0x1F]; /* PS1-layout */
                        if (b < 0x10U) {
                            ((StgBrightness12 *)arg0)->vectors[i].pad = b + 0x4210;
                        } else {
                            ((StgBrightness12 *)arg0)->vectors[i].pad = 0x422F - b;
                        }
                        continue;
                    }
                    /* the same store sits in both arms: one shared store compiles differently (index kept in a register) */
                    ((StgBrightness12 *)arg0)->vectors[i].pad = arg3;
                    continue;
                }
            }
            ((StgBrightness12 *)arg0)->vectors[i].pad = arg3;
        }
    } else if (kind == 9) {
        for (i = 0; i < 0xC; i++) {
            ((StgBrightness12 *)arg0)->vectors[i].pad = arg3;
        }
    } else {
        ((StgBrightness12 *)arg0)->vectors[kind + 1].pad = arg3;
    }
}

/* With bits = (f16 >> 5) & 7, switches on the byte f09 and ORs the halfword f14 with 0x21, 0x11 or
 * 9. Mode 7 compares f13D <= f13E (0x21 when bits is 0, else 0x11; in the other arm 0x21 when bits
 * is nonzero, else 0x11). Mode 8 compares f13C <= f13E (0x21 when bits is 0, else 9; in the other
 * arm 9 when bits is 0, else 0x21). Mode 9 compares f13C <= f13D (9 when bits is nonzero, else
 * 0x11; in the other arm 9 when bits is 0, else 0x11). */
void func_8010ECD4(StgRec *arg0, StgCounters *arg1) {
    /* the counter comparisons are written as "a <= b" (the not-less arm first): that is the load and branch order of the original */
    u8 mode = arg0->f09;
    s32 bits = (arg1->f16 >> 5) & 7;

    switch (mode) {
    case 7:
        if (arg1->f13D <= arg1->f13E) {
            if (bits == 0) {
                arg1->f14 |= 0x21;
            } else {
                arg1->f14 |= 0x11;
            }
        } else {
            if (bits != 0) {
                arg1->f14 |= 0x21;
            } else {
                arg1->f14 |= 0x11;
            }
        }
        break;
    case 8:
        if (arg1->f13C <= arg1->f13E) {
            if (bits == 0) {
                arg1->f14 |= 0x21;
            } else {
                arg1->f14 |= 9;
            }
        } else {
            if (bits == 0) {
                arg1->f14 |= 9;
            } else {
                arg1->f14 |= 0x21;
            }
        }
        break;
    case 9:
        if (arg1->f13C <= arg1->f13D) {
            if (bits != 0) {
                arg1->f14 |= 9;
            } else {
                arg1->f14 |= 0x11;
            }
        } else {
            if (bits == 0) {
                arg1->f14 |= 9;
            } else {
                arg1->f14 |= 0x11;
            }
        }
        break;
    }
}

/* With idx = arg2 + 3 when f09 is 8, else arg2 + 6, does nothing unless the byte at arg1 + 0x130 +
 * idx is 0xFF. Then allocates o with func_80031518 and, if non-NULL, sets o f00 = 1, f02 = 7, f04 =
 * 0, f03 = arg1 pos.y & 1, f0C = 0 when f09 is 8 else 1, f0E = 1, f0D = ((s16)pos.y >> 4) % 3, f0F
 * = the byte at arg1 + 0x1E, pos = the StgPos at arg1 + 0x20 + idx * 8, and f1C, f20, f24 = pos x,
 * y, z << 16. It allocates an entry with func_80031618 and, if non-NULL, sets kind = 1, f2 = 0x14,
 * byte +4 = 0, f3 = 0 and f1C, f1E, f20 = o pos x, y, z; then it calls func_8001A050(0x1A2,
 * &o->pos) and adds 1 to the word at arg1 + 0x144 (these two run whenever o was allocated). */
void func_8010EE0C(StgRec *arg0, StgRec *arg1, s32 arg2) {
    s32 idx;
    s16 t;
    StgRec *o;
    StgFx *fx;

    if (arg0->f09 == 8) {
        idx = arg2 + 3;
    } else {
        idx = arg2 + 6;
    }
    if (((u8 *)arg1 + idx)[0x130] == 0xFF) { /* PS1-layout */
        o = (StgRec *)func_80031518();
        if (o != NULL) {
            o->f00 = 1;
            o->f02 = 7;
            o->f04 = 0;
            o->f03 = arg1->pos.y & 1;
            if (arg0->f09 == 8) {
                o->f0C = 0;
            } else {
                o->f0C = 1;
            }
            t = (s16)arg1->pos.y >> 4;
            o->f0E = 1;
            o->f0D = t % 3;
            o->f0F = *((u8 *)arg1 + 0x1E); /* PS1-layout */
            o->pos = *(StgPos *)((u8 *)arg1 + 0x20 + idx * 8); /* PS1-layout */
            o->f1C = (u32)o->pos.x << 0x10;
            o->f20 = (u32)o->pos.y << 0x10;
            o->f24 = (u32)o->pos.z << 0x10;
            fx = (StgFx *)func_80031618();
            if (fx != NULL) {
                fx->kind = 1;
                fx->f2 = 0x14;
                *((u8 *)fx + 4) = 0; /* PS1-layout: StgFx pad4 */
                fx->f3 = 0;
                fx->f1C = o->pos.x;
                fx->f1E = o->pos.y;
                fx->f20 = o->pos.z;
            }
            func_8001A050(0x1A2, &o->pos);
            *(s32 *)((u8 *)arg1 + 0x144) += 1; /* PS1-layout */
        }
    }
}

extern u8 D_800B5558[];
extern u16 D_8011BEC0;
extern u16 D_8011BEC2;
extern u16 D_8011BEC4;

/* Allocates o with func_80031518 and, if non-NULL, sets f00 = 1, f02 = 7, f03 = 2, f0C = arg2, f0D
 * = ((u16)arg1 pos.y >> 2) & 1, f0E = 1, f0F = the byte at arg1 + 0x1E, fCC = the address of
 * D_800B5558, pos.x = arg0 pos.x + D_8011BEC0 + (s16)(arg2 % 4) * 0xC8, pos.y = arg0 pos.y +
 * D_8011BEC2, pos.z = arg0 pos.z + D_8011BEC4, and calls func_8001A050(0x1A1, &o->pos). */
void func_8010EFC8(StgRec *arg0, StgRec *arg1, s32 arg2) {
    StgRec *o = (StgRec *)func_80031518();

    if (o != NULL) {
        o->f00 = 1;
        o->f02 = 7;
        o->f03 = 2;
        o->f0C = arg2;
        o->f0D = (s8)(((u16)arg1->pos.y >> 2) & 1);
        o->f0E = 1;
        o->f0F = *(u8 *)((u8 *)arg1 + 0x1E); /* PS1-layout */
        o->fCC = (s32)PS1_A(D_800B5558);
        o->pos.x = arg0->pos.x + D_8011BEC0 + ((s16)(arg2 - ((arg2 / 4) * 4)) * 0xC8);
        o->pos.y = arg0->pos.y + D_8011BEC2;
        o->pos.z = arg0->pos.z + D_8011BEC4;
        func_8001A050(0x1A1, &o->pos);
    }
}
PS1_LAYOUT(StgFxPair, 0xC);

/* Zeroes the words f04 and f08 of arg1, then allocates two records with func_80031518, the first
 * stored in f04 and the second in f08 (each only when non-NULL). Each gets f00 = 1, f02 = 2, f04 =
 * 0, f03 = 0, f0D = 0, pos = arg0 pos plus D_8011BEC8[0..2] (the first with x minus D_8011BEC8[0],
 * the second with x plus it) and f1C, f20, f24 = pos x, y, z << 16. */
void func_8010F0D8(StgRec *arg0, StgFxPair *arg1) {
    StgRec *o;

    arg1->f04 = 0;
    arg1->f08 = 0;
    o = (StgRec *)func_80031518();
    if (o != NULL) {
        arg1->f04 = PS1_A(o);
        o->f00 = 1;
        o->f02 = 2;
        o->f04 = 0;
        o->f03 = 0;
        o->f0D = 0;
        o->pos.x = arg0->pos.x - D_8011BEC8[0];
        o->pos.y = arg0->pos.y + D_8011BEC8[1];
        o->pos.z = arg0->pos.z + D_8011BEC8[2];
        o->f1C = (u32)(s32)o->pos.x << 16;
        o->f20 = (u32)(s32)o->pos.y << 16;
        o->f24 = (u32)(s32)o->pos.z << 16;
    }
    o = (StgRec *)func_80031518();
    if (o != NULL) {
        arg1->f08 = PS1_A(o);
        o->f00 = 1;
        o->f02 = 2;
        o->f04 = 0;
        o->f03 = 0;
        o->f0D = 0;
        o->pos.x = arg0->pos.x + D_8011BEC8[0];
        o->pos.y = arg0->pos.y + D_8011BEC8[1];
        o->pos.z = arg0->pos.z + D_8011BEC8[2];
        o->f1C = (u32)(s32)o->pos.x << 16;
        o->f20 = (u32)(s32)o->pos.y << 16;
        o->f24 = (u32)(s32)o->pos.z << 16;
    }
}

/* Saves pos, fix, rot into pos2, fix2, rot2. When f08 is 0 it ORs f00 with 2, calls
 * func_8002F9EC(rec, 0), sets f158 = 0x0C000C00, the word at +0x15C = 0xC00 and then f15E = 0x4210,
 * f78 = 0, calls func_800322A8(rec, 0, 0), does f08++ and returns. Otherwise it does, when f09 is
 * 1, pos.z -= 0x18 and fix.x = pos.x << 16, and in either case then calls func_80032488(rec). */
void func_8010F23C(ObjHdr *h) {
    StgRec *arg0 = (StgRec *)h;
    StgMove *m = (StgMove *)arg0;

    m->pos2 = m->pos;
    m->fix2 = m->fix;
    m->rot2 = m->rot;
    if (arg0->f08 == 0) {
        arg0->f00 |= 2;
        func_8002F9EC((u8 *)arg0, (u8 *)0);
        arg0->f158 = 0x0C000C00;
        *(u32 *)((u8 *)arg0 + 0x15C) = 0xC00; /* PS1-layout: the word over f15C and f15E, then f15E is stored on top */
        arg0->f15E = 0x4210;
        arg0->f78 = 0;
        func_800322A8((u8 *)arg0, 0, 0);
        arg0->f08 = arg0->f08 + 1;
        return;
    }
    if (arg0->f09 == 1) {
        m->pos.z = m->pos.z - 0x18;
        m->fix.x = (s32)((u32)(s32)m->pos.x << 0x10);
    }
    func_80032488(h);
}

extern u32 D_8011BED8[];
void func_8010F600(StgRec *arg0, u8 *arg1);

/* Per-frame step of a stage object (an outer ObjCall handler; the kind of object is not shown by the code): saves the previous
 * position, fixed-point position and rotation (pos2, fix2, rot2), runs the state handler D_8011BED8[f08] (with the block at
 * +0x400), then calls func_8010F600 for the object and that block. */
void func_8010F35C(ObjHdr *h) {
    StgRec *obj = (StgRec *)h;
    u8 *blk;

    ((StgMove *)obj)->pos2 = ((StgMove *)obj)->pos;
    ((StgMove *)obj)->fix2 = ((StgMove *)obj)->fix;
    ((StgMove *)obj)->rot2 = ((StgMove *)obj)->rot;
    blk = (u8 *)obj + 0x400; /* PS1-layout */
    PS1_FN(StgFn2, D_8011BED8[obj->f08])(obj, (s32 *)blk);
    func_8010F600(obj, blk);
}

/* ORs f00 with 2, calls func_8002F9EC(rec, 0), sets f158 = 0x0C000C00, the word at +0x15C = 0xC00
 * and then f15E = 0x4210, f78 = 0, f0C = 0, f44 = 0, f48 = 0, stores func_80105A0C(rec, 1, arg1 +
 * 8) in the word at arg1 + 0 and func_80105A0C(rec, 1, arg1 + 0x50) in the word at arg1 + 4, calls
 * func_800322A8(rec, 0, 0) and does f08++. */
void func_8010F41C(StgRec *arg0, s32 *h) {
    u8 *arg1 = (u8 *)h;
    arg0->f00 |= 2;
    func_8002F9EC((u8 *)arg0, (u8 *)0);
    arg0->f158 = 0x0C000C00;
    *(u32 *)((u8 *)arg0 + 0x15C) = 0xC00; /* PS1-layout */
    arg0->f15E = 0x4210;
    arg0->f78 = 0;
    arg0->f0C = 0;
    arg0->f44 = 0;
    arg0->f48 = 0;
    *(s32 *)arg1 = func_80105A0C(arg0, 1, /* PS1-layout */ arg1 + 8);
    *(s32 *)(arg1 + 4) = func_80105A0C(arg0, 1, /* PS1-layout */ arg1 + 0x50);
    func_800322A8((u8 *)arg0, 0, 0);
    arg0->f08++;
}

extern u8 D_800C4C51;

/* Calls func_80032488 on the record, then f08++ when D_800C4C51 is 1. */
void func_8010F4D4(StgRec *arg0, s32 *arg1) {
    func_80032488(arg0);
    if (D_800C4C51 == 1) {
        arg0->f08 = (u8) (arg0->f08 + 1);
    }
}

/* When D_800C4C51 is 1 or 3, it increments f54 and f0C if f0C < 0x78 (s8), then adds 8 to pos.y and
 * sets f20 = pos.y << 16. Otherwise, when D_800C4C51 is 4, it sets f0C = 0 and does f08++. Either
 * way it then calls func_80032538 and func_800334C4 on the record. */
void func_8010F520(StgRec *arg0, s32 *arg1) {
    s16 temp_v0;

    if (D_800C4C51 == 1 || D_800C4C51 == 3) {
        if (arg0->f0C < 0x78) {
            arg0->f54 = (s16) (arg0->f54 + 1);
            arg0->f0C = (s8) (arg0->f0C + 1);
        }
        temp_v0 = arg0->pos.y + 8;
        arg0->pos.y = temp_v0;
        arg0->f20 = (u32) temp_v0 << 0x10;
    } else if (D_800C4C51 == 4) {
        arg0->f0C = 0;
        arg0->f08 = (u8) (arg0->f08 + 1);
    }
    func_80032538(arg0);
    func_800334C4((u8 *) arg0);
}

/* Calls func_80032538 and func_800334C4 on the record. */
void func_8010F5D0(StgRec *h, s32 *arg1) {
    u8 *arg0 = (u8 *)h;
    func_80032538(arg0);
    func_800334C4(arg0);
}

extern StgPos32 D_801003B0;
extern u8 D_8011BEE8[];

/* Builds an identity matrix with zero translation, rotates it with RotMatrixYXZ by the SVECTOR at
 * record +0x54 and scales it by D_801003B0 with ScaleMatrix. Then for i = 0 to 0x11 it applies the
 * matrix (ApplyMatrixSV) to the SVECTOR at D_8011BEE8 + i * 8, stores the result at arg1 + i * 8 +
 * 8 and adds the record halfwords at +0x14, +0x16, +0x18 to its three halfwords. */
void func_8010F600(StgRec *arg0, u8 *arg1) {
    MATRIX m;
    StgPos32 scale;
    s8 i;
    s32 off;
    u8 *p;

    scale = D_801003B0;
    *(u32 *)&m.m[0][0] = 0x1000;
    *(u32 *)&m.m[0][2] = 0;
    *(u32 *)&m.m[1][1] = 0x1000;
    *(u32 *)&m.m[2][0] = 0;
    *(u32 *)&m.m[2][2] = 0x1000;
    m.t[0] = 0;
    m.t[1] = 0;
    m.t[2] = 0;
    RotMatrixYXZ((SVECTOR *)((u8 *)arg0 + 0x54) /* PS1-layout */, &m);
    ScaleMatrix(&m, (VECTOR *)&scale);
    i = 0;
    do {
        off = (s32)((u32)i << 0x18) >> 0x15;
        ApplyMatrixSV(&m, (SVECTOR *)(D_8011BEE8 + off), (SVECTOR *)(arg1 + (off + 8))); /* PS1-layout */
        p = arg1 + off; /* PS1-layout */
        *(u16 *)(p + 8) = (u16)(*(u16 *)(p + 8) + *(u16 *)((u8 *)arg0 + 0x14)); /* PS1-layout */
        *(u16 *)(p + 0xA) = (u16)(*(u16 *)(p + 0xA) + *(u16 *)((u8 *)arg0 + 0x16)); /* PS1-layout */
        i = (s8)(i + 1);
        *(u16 *)(p + 0xC) = (u16)(*(u16 *)(p + 0xC) + *(u16 *)((u8 *)arg0 + 0x18)); /* PS1-layout */
    } while (i < 0x12);
}

extern u32 D_8011BF78[];

/* Calls the handler D_8011BF78[f09] with the record, then saves pos, fix, rot into pos2, fix2, rot2
 * and calls func_80032538 and func_800334C4 on it. */
void func_8010F724(ObjHdr *h) {
    StgRec *arg0 = (StgRec *)h;
    PS1_FN(StgFn, D_8011BF78[arg0->f09])(arg0);
    ((StgMove *)arg0)->pos2 = ((StgMove *)arg0)->pos;
    ((StgMove *)arg0)->fix2 = ((StgMove *)arg0)->fix;
    ((StgMove *)arg0)->rot2 = ((StgMove *)arg0)->rot;
    func_80032538(arg0);
    func_800334C4((u8 *)arg0);
}

typedef struct {
    StgPos p[3];
} StgPos3;
PS1_LAYOUT(StgPos3, 0x18);
extern StgPos3 D_801003C0;
extern u8 D_800C4C50;

/* ORs f00 with 2 and switches on D_800C4C50 to pick mode 0, 1 or 2 (0 also sets f56 = -0x30, f58 =
 * 0x40, f0C = 0; 9 gives mode 1; 0xA gives mode 2 and f58 = 0x30). Sets pos from the mode's entry
 * of the three StgPos copied from D_801003C0 and f09 = mode + 1, calls func_8002F9EC(rec, rec + 3),
 * sets f158 = 0x0C000C00, the word at +0x15C = 0xC00 and then f15E = 0x4210, and calls
 * func_800322A8(rec, 0, 0). */
void func_8010F7DC(StgRec *arg0) {
    StgPos3 tbl;
    s32 mode;

    tbl = D_801003C0;
    arg0->f00 |= 2;
    mode = 0;
    switch (D_800C4C50) {
    case 0:
        arg0->f56 = -0x30;
        arg0->f58 = 0x40;
        arg0->f0C = 0;
        break;
    case 9:
        mode = 1;
        break;
    case 0xA:
        mode = 2;
        arg0->f58 = 0x30;
        break;
    }
    arg0->pos.x = tbl.p[mode].x;
    arg0->pos.y = tbl.p[mode].y;
    arg0->pos.z = tbl.p[mode].z;
    arg0->f09 = mode + 1;
    func_8002F9EC((u8 *)arg0, (u8 *)arg0 + 3); /* PS1-layout */
    arg0->f158 = 0x0C000C00;
    *(u32 *)((u8 *)arg0 + 0x15C) = 0xC00; /* PS1-layout: the word over f15C and f15E, then f15E is stored on top; both stores stay for the match, one final 0x42100C00 word store changes ten lines */
    arg0->f15E = 0x4210;
    func_800322A8((u8 *)arg0, 0, 0);
}

extern s32 D_800C4C58;

/* When the signed byte f0C is 1, sets the halfword at +0x14 to itself plus 0x6E minus ((D_800C4C58
 * - 0x186) / 20) * 0xF and returns; when it is 2, adds 8 to the halfword at +0x14 and subtracts 1
 * from the halfword at +0x58. */
void func_8010F944(StgRec *h) {
    s8 temp_v1;
    s32 pos;

    temp_v1 = (s8) ((u8 *)h)[0xC]; /* PS1-layout */
    if (temp_v1 == 1) {
        pos = *(u16 *)((u8 *)h + 0x14) + 0x6E; /* PS1-layout */
        pos = pos - (((D_800C4C58 - 0x186) / 20) * 0xF);
        *(u16 *)((u8 *)h + 0x14) = (u16) pos; /* PS1-layout */
        return;
    }
    if (temp_v1 == 2) {
        *(u16 *)((u8 *)h + 0x14) = (u16) (*(u16 *)((u8 *)h + 0x14) + 8); /* PS1-layout */
        *(u16 *)((u8 *)h + 0x58) = (u16) (*(u16 *)((u8 *)h + 0x58) - 1); /* PS1-layout */
    }
}

/* When D_800C4C58 < 0x30 (signed), adds 2 to f58 and 5 to pos.x; otherwise adds 0x18 to pos.x. */
void func_8010F9C8(StgRec *arg0) {
    if (D_800C4C58 < 0x30) {
        *(u16 *)&arg0->f58 = (u16) (*(u16 *)&arg0->f58 + 2);
        *(u16 *)&((StgMove *)arg0)->pos.x = (u16) (*(u16 *)&((StgMove *)arg0)->pos.x + 5);
        return;
    }
    *(u16 *)&((StgMove *)arg0)->pos.x = (u16) (*(u16 *)&((StgMove *)arg0)->pos.x + 0x18);
}

/* By D_800C4C58 (signed). Below 0x64 adds 0x28 to pos.x. Below 0x8C subtracts 2 from f58 and adds
 * 0xC to pos.x. Otherwise adds ((s16)D_800BBCF8[(halfword at scratchpad 0x2) & 0x3F]) >> 11 to
 * pos.y. */
void func_8010FA14(StgRec *arg0) {
    if (D_800C4C58 < 0x64) {
        *(u16 *)&((StgMove *)arg0)->pos.x = (u16) (*(u16 *)&((StgMove *)arg0)->pos.x + 0x28);
        return;
    }
    if (D_800C4C58 < 0x8C) {
        *(u16 *)&arg0->f58 = (u16) (*(u16 *)&arg0->f58 - 2);
        *(u16 *)&((StgMove *)arg0)->pos.x = (u16) (*(u16 *)&((StgMove *)arg0)->pos.x + 0xC);
        return;
    }
    *(u16 *)&((StgMove *)arg0)->pos.y = (u16) (*(u16 *)&((StgMove *)arg0)->pos.y + (((s32) ((u32) (u16) D_800BBCF8[*(u16 *)MEMMAP_PTR(SCRATCHPAD(0x2)) & 0x3F] << 0x10)) >> 0x1B));
}

/* When state is 0, sets f58 = 0, pos.x = 0, pos.y = -0xBB8, pos.z = 0 and state++. Then always
 * subtracts 0x30 from pos.z. */
void func_8010FAA0(StgRec *arg0) {
    if (arg0->state == 0) {
        arg0->f58 = 0;
        ((StgMove *)arg0)->pos.x = 0;
        ((StgMove *)arg0)->pos.y = -0xBB8;
        ((StgMove *)arg0)->pos.z = 0;
        arg0->state = (u8) (arg0->state + 1);
    }
    *(u16 *)&((StgMove *)arg0)->pos.z = (u16) (*(u16 *)&((StgMove *)arg0)->pos.z - 0x30);
}

extern u32 D_8011C0E0[];

/* Runs the state handler of a stage record: calls the function that the table D_8011C0E0 holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void func_8010FAE0(ObjHdr *hdr) {
    StgRec *obj = (StgRec *)hdr;
    PS1_FN(StgFn, D_8011C0E0[obj->f08])(obj);
}

extern u8 D_8011BF9C[];
extern u8 D_8011BF8E[];
extern u8 D_8011BF90[];
extern u8 D_8011BF8C[];
extern u8 D_8011BFAC[];
void func_80110434(StgRec *);
extern u8 D_8011BFA8[];
extern u32 D_8011C0C0[];
/* The same function as st06's func_8011B5F0 (identical asm: tools/families.py). */
void func_8010FB1C(StgRec *arg0) {
    SVECTOR sv;
    VECTOR dir;
    VECTOR out;
    s32 tv;
    s32 m; /* the sign-extended copy of tv, a separate s32 local: an s16 local gets another register */
    /* unused frame slot shared with the sibling functions st0b:func_8010E8DC, st10:func_80109AA8, st17:func_8010FB1C (in other stage overlays): the same 104 B frame, registers saved at sp+88/92/96/100, unused local area sp+36..39 */
    s32 pad[8]; /* unused: the original frame is 0x20 bytes larger */

    *(u32 *)((u8 *)arg0 + 0xBC) = 0; /* PS1-layout */
    arg0->fC0 = 0;
    arg0->fC4 = 0;
    *(u32 *)((u8 *)arg0 + 0xC8) = 0; /* PS1-layout */
    arg0->f00 |= 6;
    arg0->f78 = PS1_A(D_8011BF9C) + arg0->f03 * 0x2C;
    sv.vx = 0;
    sv.vy = 0;
    sv.vz = -0x1000;
    ApplyMatrix((MATRIX *)((u8 *)arg0 + 0x8C) /* PS1-layout */, &sv, &out);
    VectorNormal(&out, &dir);
    sv.vx = dir.vx;
    sv.vy = dir.vy;
    sv.vz = dir.vz;
    PS1_RESIDUE(sv.pad); /* the copy below takes all eight bytes: the original leaves the fourth halfword as stack residue */
    *(SVECTOR *)((u8 *)arg0 + 0xCC) = sv; /* PS1-layout */
    tv = *(u16 *)(D_8011BF8E + arg0->f03 * 0x2C);
    arg0->f6E = tv;
    m = (s16)tv; /* kept as written: cast `(s16)` removed changes 13 lines (936 -> 932 B) */
    arg0->f44 = (sv.vx * m) >> 4; /* kept as written: reread `sv.vx` x2 cached in a local changes 21 lines (936 -> 932 B) */
    arg0->f46 = (sv.vy * m) >> 4; /* kept as written: reread `sv.vy` x2 cached in a local: 26 differing lines */
    arg0->f48 = (sv.vz * m) >> 4; /* kept as written: reread `sv.vz` x2 cached in a local: 29 differing lines */
    m = *(s16 *)(D_8011BF90 + arg0->f03 * 0x2C);
    arg0->f4C = (sv.vx * m) >> 4;
    arg0->f4E = (sv.vy * m) >> 4;
    arg0->f50 = (sv.vz * m) >> 4;
    arg0->f02 = D_8011BF8C[arg0->f03 * 0x2C];
    func_8002F9C4((u8 *)arg0, PS1_P(u8, PS1_A(D_8011BF9C) - 0xF + arg0->f03 * 0x2C)); /* PS1-layout: D_8011BF9C - 0xF is D_8011BF8C + 1, byte +1 of the 0x2C-byte descriptor rows that start at D_8011BF8C */
    *(u16 *)((u8 *)arg0 + 0xAC) = arg0->pos.x; /* PS1-layout */
    arg0->fAE = arg0->pos.y;
    arg0->fB0 = arg0->pos.z;
    arg0->f1C = (u32)(s32)arg0->pos.x << 0x10; /* store order kept for the match (the halfword copies first) */
    arg0->f02 = 0;
    arg0->f20 = (u32)(s32)arg0->pos.y << 0x10;
    arg0->f24 = (u32)(s32)arg0->pos.z << 0x10;
    ((StgMove *)arg0)->fix2 = ((StgMove *)arg0)->fix;
    ((StgMove *)arg0)->pos2 = ((StgMove *)arg0)->pos;
    /* each slot is copied from the one before it, not all from arg0->pos: that changes 12 lines */
    *(StgPos *)((u8 *)arg0 + 0xD4) = arg0->pos; /* PS1-layout */
    *(StgPos *)((u8 *)arg0 + 0xDC) = *(StgPos *)((u8 *)arg0 + 0xD4); /* PS1-layout */
    *(StgPos *)((u8 *)arg0 + 0xE4) = *(StgPos *)((u8 *)arg0 + 0xDC); /* PS1-layout */
    *(StgPos *)((u8 *)arg0 + 0xEC) = *(StgPos *)((u8 *)arg0 + 0xE4); /* PS1-layout */
    arg0->fB4 = 0x808080;
    arg0->f08 = arg0->f08 + 1;
    arg0->f0B = D_8011BFAC[arg0->f03 * 0x2C];
    func_80110434(arg0);
    PS1_FN(StgFn, D_8011C0C0[D_8011BFA8[arg0->f03 * 0x2C]])(arg0);
}
void func_801105F8(u8 *);
void func_801104DC(StgRec *);
extern u8 D_8011BF92[];
extern u8 D_8011BF94[];
extern u8 D_8011BF98[];
extern u8 D_8011BFAE[];
extern u8 D_8011BFB0[];
extern u32 D_8011C0C8[];
extern u32 D_8011C0D0[];

/* The same body as st19 func_80109304 (a homing projectile's per-frame step; see there). */
void func_8010FEC4(StgRec *proj) {
    SVECTOR heading;
    SVECTOR dir;
    s32 to_target[3];
    s32 hit;
    s32 speed;
    s32 speed_max;
    s32 turn_a;
    s32 turn_b;
    u16 hx;
    u16 hy;
    u16 hz;

    hit = func_80037694((u8 *)proj, D_8011BFAE[proj->f03 * 0x2C]);
    if (hit != 0) {
        if (hit != 0x7FFF) {
            goto done;
        }
        if (proj->fC4 & *(u32 *)(D_8011BFB0 + proj->f03 * 0x2C)) {
            PS1_FN(StgFn, D_8011C0D0[D_8011BFA8[proj->f03 * 0x2C]])(proj);
            func_800318D8((u8 *)proj);
        }
    }
    ((StgMove *)proj)->fix2 = ((StgMove *)proj)->fix;
    ((StgMove *)proj)->pos2 = ((StgMove *)proj)->pos;
    *(StgPos *)((u8 *)proj + 0xEC) = *(StgPos *)((u8 *)proj + 0xE4); /* PS1-layout */
    *(StgPos *)((u8 *)proj + 0xE4) = *(StgPos *)((u8 *)proj + 0xDC); /* PS1-layout */
    *(StgPos *)((u8 *)proj + 0xDC) = *(StgPos *)((u8 *)proj + 0xD4); /* PS1-layout */
    *(StgPos *)((u8 *)proj + 0xD4) = proj->pos; /* PS1-layout */
    if (proj->f0B-- != 0) {
        to_target[0] = PS1_P(StgPos, proj->fB8)->x - proj->pos.x;
        to_target[1] = PS1_P(StgPos, proj->fB8)->y - proj->pos.y;
        to_target[2] = PS1_P(StgPos, proj->fB8)->z - proj->pos.z;
        if ((u32)(to_target[0] + 0x687E) > 0xD0FC || (u32)(to_target[1] + 0x687E) > 0xD0FC || (u32)(to_target[2] + 0x687E) > 0xD0FC) {
            to_target[0] >>= 2;
            to_target[1] >>= 2;
            to_target[2] >>= 2;
        }
        PS1_RESIDUE(dir.pad); /* VectorNormalS writes vx/vy/vz only; func_80033F04 may copy the whole vector */
        VectorNormalS((VECTOR *)to_target, &dir);
        turn_a = *(s32 *)(D_8011BF94 + proj->f03 * 0x2C);
        turn_b = *(s32 *)(D_8011BF98 + proj->f03 * 0x2C);
        func_80033F04(&heading, &dir, (SVECTOR *)((u8 *)proj + 0xCC), turn_a, turn_b); /* PS1-layout */
        *(SVECTOR *)((u8 *)proj + 0xCC) = heading; /* PS1-layout */
        speed = proj->f6E;
        proj->f44 = (heading.vx * speed) >> 4;
        proj->f46 = (heading.vy * speed) >> 4;
        proj->f48 = (heading.vz * speed) >> 4;
        speed = proj->f6E + *(s16 *)(D_8011BF90 + proj->f03 * 0x2C);
        speed_max = *(u16 *)(D_8011BF92 + proj->f03 * 0x2C);
        if (speed >= speed_max) {
            proj->f6E = speed_max;
        } else {
            proj->f6E = speed;
        }
        func_801104DC(proj);
        proj->f1C += (u32)(s32)proj->f44 << 8;
        proj->f20 += (u32)(s32)proj->f46 << 8;
        proj->f24 += (u32)(s32)proj->f48 << 8;
        hx = *(u16 *)((u8 *)proj + 0x1E); /* PS1-layout: the high halfword of the word at +0x1C */
        hy = *(u16 *)((u8 *)proj + 0x22); /* PS1-layout */
        hz = *(u16 *)((u8 *)proj + 0x26); /* PS1-layout */
        proj->pos.x = hx;
        *(u16 *)((u8 *)proj + 0xAC) = hx; /* PS1-layout */
        proj->pos.y = hy;
        proj->fAE = hy;
        proj->pos.z = hz;
        proj->fB0 = hz;
    } else {
done:
        PS1_FN(StgFn, D_8011C0D0[D_8011BFA8[proj->f03 * 0x2C]])(proj);
        func_800318D8((u8 *)proj);
        return;
    }
    func_80110434(proj);
    func_801105F8((u8 *)proj);
    PS1_FN(StgFn, D_8011C0C8[D_8011BFA8[proj->f03 * 0x2C]])(proj);
}

void func_8011033C(StgRec *arg0) {}

/* Calls func_8001A050(0x144, &pos). */
void func_80110344(StgRec *arg0) {
    func_8001A050(0x144, &arg0->pos);
}

/* Sets f0C = 0xA and calls func_8001A050(0x141, &pos). */
void func_80110368(StgRec *arg0) {
    arg0->f0C = 0xA;
    func_8001A050(0x141, &arg0->pos);
}

void func_80110398(StgRec *arg0) {}

/* When f0C is nonzero: calls func_8001A050(0x142, &pos) if f0C is 1, then decrements f0C. */
void func_801103A0(StgRec *arg0) {
    if (arg0->f0C != 0) {
        if (arg0->f0C == 1) {
            func_8001A050(0x142, &arg0->pos);
        }
        arg0->f0C--;
    }
}

/* Calls func_8011058C on the record. */
void func_801103F4(StgRec *arg0) {
    func_8011058C(arg0);
}

/* Calls func_8011058C on the record. */
void func_80110414(StgRec *arg0) {
    func_8011058C(arg0);
}

extern u8 D_8011BFAB[];
extern u8 D_8011BFAD[];

/* Calls func_800341BC on +0x14 with D_8011BFAB[f03 * 0x2C], 0, 0x8000, f01, +0xC4 and
 * D_8011BFAD[f03 * 0x2C] | 0x040A0000, 0, 0x80, then sets fC4 = 0. */
void func_80110434(StgRec *r) {
    func_800341BC((u8 *)r + 0x14 /* PS1-layout */, D_8011BFAB[r->f03 * 0x2C], 0, 0x8000, r->f01, (u8 *)r + 0xC4 /* PS1-layout */, D_8011BFAD[r->f03 * 0x2C] | 0x040A0000, 0, 0x80);
    r->fC4 = 0;
}

/* Builds an SVECTOR from the halfwords f44, f46, f48: vx = ratan2(f46, SquareRoot0(f44 * f44 + f48
 * * f48)), vy = ratan2(f44, f48) + 0x800, vz = 0. Calls RotMatrixYXZ with it into the matrix at
 * +0x8C, then ScaleMatrix by (0x200, 0x200, 0x200). */
void func_801104DC(StgRec *arg0) {
    SVECTOR sp10;
    VECTOR sp18;
    MATRIX *temp_s1;
    s16 temp_s0;
    s16 temp_s2;

    temp_s2 = arg0->f44;
    temp_s0 = arg0->f48;
    sp10.vx = ratan2(arg0->f46, SquareRoot0((temp_s2 * temp_s2) + (temp_s0 * temp_s0)));
    temp_s1 = (MATRIX *)((u8 *)arg0 + 0x8C); /* PS1-layout */
    sp10.vy = ratan2(temp_s2, temp_s0) + 0x800;
    sp10.vz = 0;
    sp18.vz = 0x200;
    sp18.vy = 0x200;
    sp18.vx = 0x200;
    RotMatrixYXZ(&sp10, temp_s1);
    ScaleMatrix(temp_s1, &sp18);
}

u8 *func_80031618(void);
/* Allocates a record with func_80031618; when non-NULL sets its kind = 5, f2 = 0x80, f3 = 0x42 and
 * f38 x, y, z to arg0's pos x, y, z. */
void func_8011058C(void *arg0) {
    StgFx *fx;

    fx = (StgFx *)func_80031618();
    if (fx != NULL) {
        fx->kind = 5;
        fx->f2 = 0x80;
        fx->f3 = 0x42;
        fx->f38.x = ((StgMove *)arg0)->pos.x;
        fx->f38.y = ((StgMove *)arg0)->pos.y;
        fx->f38.z = ((StgMove *)arg0)->pos.z;
    }
}

u32 *func_8002D464(void);
/* Four packets from the overlay texture table; offsets address PS1 RAM. */
#ifdef NON_MATCHING
extern u8 D_8011C0D8[1];
void func_801105F8(u8 *obj) {
    u32 *packet;
    s32 count;
    u32 idx;
    u32 u;
    u32 v;
    u32 entry;

    idx = 0;
    for (count = 0; count < 4; count++) {
        u = *PS1_P(u8, PS1_A(D_8011C0D8) + idx);
        v = *PS1_P(u8, PS1_A(D_8011C0D8) + idx + 1);
        idx += 2;
        packet = (u32 *)func_8002D464();
        packet[1] = 0x2E808080;
        entry = PS1_A(obj) + count * 8; /* PS1-layout: four two-word entries from record offset 0xD4, stride 8 */
        packet[2] = *PS1_P(u32, entry + 0xD4);
        packet[4] = *PS1_P(u32, entry + 0xD8);
        packet[3] = 0x3D480000 | u | (v << 8);
        packet[5] = (v << 8) | (u + 0x1F) | 0x2E0000;
        packet[6] = 0x14;
        packet[7] = ((v + 0x1F) << 8) | u;
        packet[9] = ((v + 0x1F) << 8) | (u + 0x1F);
    }
}
#else
INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text_8010C36C", func_801105F8);
#endif

extern u32 D_8011C104[];
/* Saves pos, fix, rot into pos2, fix2, rot2, then calls the handler D_8011C104[f08] with the
 * record. */
void func_801106D8(ObjHdr *h) {
    StgRec *arg0 = (StgRec *)h;
    ((StgMove *)arg0)->pos2 = ((StgMove *)arg0)->pos;
    ((StgMove *)arg0)->fix2 = ((StgMove *)arg0)->fix;
    ((StgMove *)arg0)->rot2 = ((StgMove *)arg0)->rot;
    PS1_FN(StgFn, D_8011C104[arg0->f08])(arg0);
}

extern u8 D_8011C0EC[12];
extern u8 D_8011C0ED[11];
extern u8 D_8011C0F8[12];
extern u8 D_8011C0F9[11];
/* Sets up the effect record that st05's func_801204C4 steps from its table st05's D_80131CDC (state 0): bits 0x22 of f00, a sprite packet (+0x88 header, +0x8C colour, +0x90..+0x94 the position, +0x96 / +0x97 the
 * texture bytes: 0x40 / 0x80, or the first pair of D_8011C0EC (flag 8 clear) / D_8011C0F8 with flag 1 of f0F set; +0x98 the size, +0x9A cleared), the kind byte f0E and the lifetime f0B from the flag bits
 * of f0F (1, 2, 0x10, 0x20), starts the effect func_800341BC on +0xBC and sets the state f08 to 2 when func_80049C24 returns nonzero, else to the next one.
 * The same function as st05's func_80120560 (identical asm: tools/families.py). */
void func_80110774(StgRec *arg0) {
    u32 flags;

    arg0->f00 |= 0x22;
    *(u16 *)((u8 *)arg0 + 0x9A) = 0; /* PS1-layout */
    /* `arg0->f0F` is read 5 times: cached in a local it gives 33 differing lines (452 -> 436 B) (formlint) */
    flags = arg0->f0F;
    if (!(flags & 1)) {
        *((u8 *)arg0 + 0x96) = 0x40; /* PS1-layout */
        *((u8 *)arg0 + 0x97) = 0x80; /* PS1-layout */
        if (!(arg0->f0F & 0x10)) {
            arg0->f8C = 0x2C808080;
        } else {
            arg0->f8C = 0x2C6060C0;
        }
        arg0->f88 = 0x3D08000E;
    } else {
        if (!(flags & 8)) {
            *((u8 *)arg0 + 0x96) = D_8011C0EC[0]; /* PS1-layout */
            *((u8 *)arg0 + 0x97) = D_8011C0ED[0]; /* PS1-layout */
        } else {
            *((u8 *)arg0 + 0x96) = D_8011C0F8[0]; /* PS1-layout */
            *((u8 *)arg0 + 0x97) = D_8011C0F9[0]; /* PS1-layout */
        }
        arg0->f8C = 0x2C808080;
        arg0->f88 = 0x3D48000E;
    }
    *(u16 *)((u8 *)arg0 + 0x90) = arg0->pos.x; /* PS1-layout */
    *(u16 *)((u8 *)arg0 + 0x92) = arg0->pos.y; /* PS1-layout */
    *(u16 *)((u8 *)arg0 + 0x94) = arg0->pos.z; /* PS1-layout */
    if (!(arg0->f0F & 2)) {
        *(u16 *)((u8 *)arg0 + 0x98) = 0x20; /* PS1-layout */
        if (!(arg0->f0F & 0x10)) {
            arg0->f0E = 4;
        } else {
            arg0->f0E = 0x20;
        }
    } else {
        *(u16 *)((u8 *)arg0 + 0x98) = 0x10; /* PS1-layout */
        arg0->f0E = 8;
    }
    if (!(arg0->f0F & 0x20)) {
        arg0->f0B = 0xF0;
    } else {
        arg0->f0B = 0x4B;
    }
    arg0->f10 = 0;
    arg0->f78 = 0;
    *(u32 *)((u8 *)arg0 + 0xBC) /* PS1-layout */ = 0;
    func_800341BC((u8 *)&arg0->pos, *(u16 *)((u8 *)arg0 + 0x98) /* PS1-layout */, 0, 0xA000, arg0->f01, (u8 *)arg0 + 0xBC /* PS1-layout */,
                  *(s8 *)&arg0->f0E | 0x08000000, 0, 0x80);
    if (func_80049C24((u8 *)arg0) != 0) {
        arg0->f08 = 2;
    } else {
        arg0->f08 = arg0->f08 + 1;
    }
}

void func_8002CA10(void *, s32, s32, s32);
void func_80030150(s32 *fix, s16 *pos);
void func_80037738(s32 a, s32 b);
extern u8 D_8011C0ED[]; /* element 1 of D_8011C0EC (the pairs are read at idx and idx + 1) */
extern u8 D_8011C0F9[]; /* element 1 of D_8011C0F8 */

void func_80110938(StgRec *r) {
    s32 idx;
    s32 hit;
    u8 left;
    u8 flags;

    flags = r->f0F;
    left = r->f0B - 1;
    r->f0B = left;
    if (!(flags & 1)) {
        *(u16 *)((u8 *)r + 0x9A) = (*(u16 *)((u8 *)r + 0x9A) + 8) & 0x3F; /* PS1-layout */
    } else {
        idx = (0xF0 - left) % 6;
        if (!(flags & 8)) {
            *(u8 *)((u8 *)r + 0x96) = D_8011C0EC[idx * 2]; /* PS1-layout */
            *(u8 *)((u8 *)r + 0x97) = D_8011C0ED[idx * 2]; /* PS1-layout */
        } else {
            *(u8 *)((u8 *)r + 0x96) = D_8011C0F8[idx * 2]; /* PS1-layout */
            *(u8 *)((u8 *)r + 0x97) = D_8011C0F9[idx * 2]; /* PS1-layout */
        }
        r->f8C = 0x2C808080;
        func_8002CA10(&r->pos, 0x30, 0x200, 0);
    }
    if (r->f0B != 0 && r->pos.y < 0) {
        r->f44 += r->f4C;
        r->f46 += r->f4E;
        r->f48 += r->f50;
        r->f1C += (u32)(s32)r->f44 << 8;
        r->f20 += (u32)(s32)r->f46 << 8;
        r->f24 += (u32)(s32)r->f48 << 8;
        func_80030150((s32 *)((u8 *)r + 0x1C), (s16 *)&r->pos); /* PS1-layout */
        *(u16 *)&r->f90 = r->pos.x;
        *((u16 *)&r->f90 + 1) = r->pos.y;
        *(u16 *)&r->f94 = r->pos.z;
    } else {
        r->f00 = 0;
        func_800318D8((u8 *)r);
    }
    if (*(u32 *)((u8 *)r + 0xBC) & 0x02000000) { /* PS1-layout */
        *(u32 *)((u8 *)r + 0xBC) = 0; /* PS1-layout */
        r->f08 += 1;
        return;
    }
    func_800341BC((u8 *)&r->pos, *(u16 *)&r->f98, 0, 0xA000, r->f01, (u8 *)r + 0xBC, *(s8 *)&r->f0E | 0x08000000, 0, 0x80); /* PS1-layout */
    *(u32 *)((u8 *)r + 0xBC) = 0; /* PS1-layout */
    hit = func_80049C24((u8 *)r);
    if (hit != 0) {
        r->f08 += 1;
    }
    if (!(r->f0F & 4)) {
        func_80037738(hit, 0x28);
    }
}

void func_80110C0C(StgRec *arg0, StgFx *arg1);
void func_80110C4C(StgRec *arg0, StgFx *arg1);

/* Allocates a record with func_80031618; when it is non-NULL calls func_80110C0C(rec, fx) if the
 * mask 0x01 of f0F is set, else func_80110C4C(rec, fx). Sets f00 = 0 in every case, then calls
 * func_800318D8 on the record. */
void func_80110BA0(StgRec *arg0) {
    StgFx *fx;

    fx = (StgFx *)func_80031618();
    if (fx != NULL) {
        /* f00 = 0 is stored in each arm (a shared store after the if compiles differently) */
        if (arg0->f0F & 1) {
            func_80110C0C(arg0, fx);
            arg0->f00 = 0;
        } else {
            func_80110C4C(arg0, fx);
            arg0->f00 = 0;
        }
    } else {
        arg0->f00 = 0;
    }
    func_800318D8((u8 *)arg0);
}

/* Sets arg1's kind = 7, f2 = 0x80, f3 = 0x42 and f38 = arg0's pos. */
void func_80110C0C(StgRec *arg0, StgFx *arg1) {
    arg1->kind = 7;
    arg1->f2 = 0x80;
    arg1->f3 = 0x42;
    arg1->f38 = arg0->pos;
}

/* Sets arg1's kind = 3, f2 = 0x83, f3 = 0, f1C = arg0's pos.x, f1E = -1 and f20 = arg0's pos.z. */
void func_80110C4C(StgRec *arg0, StgFx *arg1) {
    arg1->kind = 3;
    arg1->f2 = 0x83;
    arg1->f3 = 0;
    arg1->f1C = arg0->pos.x;
    arg1->f1E = -1;
    arg1->f20 = arg0->pos.z;
}

extern u32 D_8011C128[];

/* Runs the state handler of a stage record: calls the function that the table D_8011C128 holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void func_80110C7C(ObjHdr *hdr) {
    StgRec *obj = (StgRec *)hdr;
    PS1_FN(StgFn, D_8011C128[obj->f08])(obj);
}

/* Sets f08 = 1, f0B = 0x18, the bytes at +0x96 and +0x97 to 0x60 and 0x20, the halfword at +0x98 to
 * 8, ORs f00 with 2, f88 = 0x3D48002E and f8C = 0x2E40E040. Clears f09, state, f0C, f0E, f0F, fCC
 * and f9C; sets pos to the halfwords at +0x1E, +0x22, +0x26 and copies it to the halfwords at
 * +0x90, +0x92, +0x94; sets fix2 = fix and pos2 = pos; calls func_8001A050(0xF0, &pos). */
void func_80110CB8(StgRec *arg0) {
    s32 x;
    s32 y;
    s32 z;

    arg0->f08 = 1;
    arg0->f0B = 0x18;
    *(u8 *)((u8 *)arg0 + 0x96) = 0x60; /* PS1-layout */
    *(u8 *)((u8 *)arg0 + 0x97) = 0x20; /* PS1-layout */
    *(u16 *)((u8 *)arg0 + 0x98) = 8; /* PS1-layout */
    arg0->f00 |= 2;
    arg0->f88 = 0x3D48002E;
    arg0->f8C = 0x2E40E040;
    x = *(u16 *)((u8 *)arg0 + 0x1E); /* PS1-layout */
    y = *(u16 *)((u8 *)arg0 + 0x22); /* PS1-layout */
    z = *(u16 *)((u8 *)arg0 + 0x26); /* PS1-layout */
    arg0->f09 = 0;
    arg0->state = 0;
    arg0->f0C = 0;
    arg0->f0E = 0;
    arg0->f0F = 0;
    arg0->fCC = 0;
    arg0->pos.x = x;
    *(u16 *)((u8 *)arg0 + 0x90) = x; /* PS1-layout */
    arg0->pos.y = y;
    *(u16 *)((u8 *)arg0 + 0x92) = y; /* PS1-layout */
    arg0->pos.z = z;
    *(u16 *)((u8 *)arg0 + 0x94) = z; /* PS1-layout */
    ((StgMove *)arg0)->fix2 = ((StgMove *)arg0)->fix;
    ((StgMove *)arg0)->pos2 = ((StgMove *)arg0)->pos;
    arg0->f9C = 0;
    func_8001A050(0xF0, &arg0->pos);
}

StgPos *func_8011134C(StgPos *arg0, StgRec *arg1);
void func_801114E4(StgRec *, u16, u8);
/* Increments fCC and copies pos x, y, z to the halfwords at +0x90, +0x92, +0x94. When f0B is 0:
 * sets f0C = 1, does f08++, stores the StgPos from func_8011134C(rec) at +0xA4, calls
 * func_8001A050(0xF1, &pos) and returns; otherwise calls func_801114E4(rec, pos.z, f0B). */
void func_80110DAC(StgRec *arg0) {
    StgPos out;
    u16 temp_a1;

    arg0->fCC = arg0->fCC + 1;
    ((StgPos *)((u8 *)arg0 + 0x90))->x = arg0->pos.x; /* PS1-layout */
    ((StgPos *)((u8 *)arg0 + 0x90))->y = arg0->pos.y; /* PS1-layout */
    temp_a1 = arg0->pos.z;
    ((StgPos *)((u8 *)arg0 + 0x90))->z = temp_a1; /* PS1-layout */
    if (arg0->f0B == 0) {
        arg0->f0C = 1;
        arg0->f08 = (u8)(arg0->f08 + 1);
        func_8011134C(&out, arg0);
        *(StgPos *)((u8 *)arg0 + 0xA4) = out; /* PS1-layout */
        func_8001A050(0xF1, &arg0->pos);
        return;
    }
    func_801114E4(arg0, temp_a1, arg0->f0B);
}

extern s32 D_8011C110[];
extern s32 D_8011C11C[];
void Stg_row_prims_emit(u8 *obj);

/* The record up to the end of the trail of the last six positions at 0xD4 (PS1-layout view over a StgRec; the newest entry is hist[0]). */
typedef struct {
    u8 pad0[0xD4];
    StgPos hist[6]; /* 0xD4 */
} StgTrail;
PS1_LAYOUT(StgTrail, 0x104);

/* Calls func_80049C24 on the record; a nonzero hit also calls func_80037738(hit, D_8011C11C[f0D]).
 * When hit is nonzero or the mask 0x02000000 of f9C is set: f0B = 0x18, fCC = 0, f08++,
 * func_8001A050(0xF2, &pos) and return. Otherwise saves fix and pos to fix2 and pos2. When the
 * signed byte f0C is >= 0, copies pos to the halfwords at +0x90..+0x94 and fills all six trail
 * entries at 0xD4 with pos, then returns. Else decrements f0B: at 0 calls func_800318D8; else calls
 * func_80033F04(&dir, func_8011134C's result, the vector at +0xA4, 0x32, 0x0FFFB10B), stores dir at
 * +0xA4, sets f44, f46, f48 to (dir.vx * 0x19) >> 2, (dir.vy * 0x19) >> 2, (dir.vz * 0x19) >> 2,
 * adds those << 8 to f1C, f20, f24, calls func_80030150(&f1C, &pos) and Stg_row_prims_emit, shifts
 * the trail down one entry with pos in the first and copies pos to +0x90..+0x94. After that (also
 * when f0B reached 0), when the mask 0x01 of f00 is set it calls func_800341BC on &pos (0xC0, 0,
 * 0xA000, f01, +0x9C, D_8011C110[f0D] | 0x49000000, 0, 0x80); finally f9C = 0. */
void func_80110E58(StgRec *r) {
    SVECTOR dir;
    StgPos from;
    StgTrail *tr;
    s32 hit;
    u8 left; /* matching form: a byte countdown copy; an s32 local changes 12 listing lines and shrinks the function from 1088 to 1084 bytes */

    hit = func_80049C24((u8 *)r);
    if (hit != 0) {
        func_80037738(hit, D_8011C11C[r->f0D]);
    }
    if (hit != 0 || (r->f9C & 0x02000000)) {
        r->f0B = 0x18;
        r->fCC = 0;
        r->f08 = r->f08 + 1;
        func_8001A050(0xF2, &r->pos);
        return;
    }
    ((StgMove *)r)->fix2 = ((StgMove *)r)->fix;
    ((StgMove *)r)->pos2 = ((StgMove *)r)->pos;
    tr = (StgTrail *)r; /* PS1-layout */
    if (r->f0C >= 0) {
        *(u16 *)&r->f90 = r->pos.x;
        *((u16 *)&r->f90 + 1) = r->pos.y;
        *(u16 *)&r->f94 = r->pos.z;
        tr->hist[0] = r->pos;
        tr->hist[1] = tr->hist[0];
        tr->hist[2] = tr->hist[1];
        tr->hist[3] = tr->hist[2];
        tr->hist[4] = tr->hist[3];
        tr->hist[5] = tr->hist[4];
        return;
    }
    left = r->f0B - 1;
    r->f0B = left;
    if (left == 0) {
        func_800318D8((u8 *)r);
    } else {
        func_8011134C(&from, r);
        func_80033F04(&dir, (SVECTOR *)&from, (SVECTOR *)((u8 *)r + 0xA4) /* PS1-layout */, 0x32, 0x0FFFB10B);
        *(SVECTOR *)((u8 *)r + 0xA4) = dir; /* PS1-layout */
        r->f44 = (dir.vx * 0x19) >> 2;
        r->f46 = (dir.vy * 0x19) >> 2;
        r->f48 = (dir.vz * 0x19) >> 2;
        r->f1C += (u32)(s32)r->f44 << 8;
        r->f20 += (u32)(s32)r->f46 << 8;
        r->f24 += (u32)(s32)r->f48 << 8;
        func_80030150((s32 *)((u8 *)r + 0x1C), (s16 *)&r->pos); /* PS1-layout */
        Stg_row_prims_emit((u8 *)r);
        tr->hist[5] = tr->hist[4];
        tr->hist[4] = tr->hist[3];
        tr->hist[3] = tr->hist[2];
        tr->hist[2] = tr->hist[1];
        tr->hist[1] = tr->hist[0];
        tr->hist[0] = r->pos;
        *(u16 *)&r->f90 = r->pos.x;
        *((u16 *)&r->f90 + 1) = r->pos.y;
        *(u16 *)&r->f94 = r->pos.z;
    }
    if (r->f00 & 1) {
        func_800341BC((u8 *)&r->pos, 0xC0, 0, 0xA000, r->f01, (u8 *)r + 0x9C /* PS1-layout */, D_8011C110[r->f0D] | 0x49000000, 0, 0x80);
    }
    r->f9C = 0;
}


void func_80111780(u8 *);
/* A fade-out step of an actor's colour word (the 0x2E polygon code over three bytes): while the counter fCC is below 4 the colour fades by 0x10
 * (red and blue) and 0x38 (green) per step; then the colour is reset and bit 1 of the flags cleared. The byte at 0x0B then picks func_800318D8
 * (0) or the next handler.
 * The same function as st0a's func_80110878 (identical asm: tools/families.py). */
void func_80111298(StgRec *arg0) {
    u8 c; /* NEEDED: a byte (as a word 176 B against 180, 4 lines differ) */
    s32 g;

    if ((u32)arg0->fCC < 4) {
        c = 0x40 - arg0->fCC * 0x10;
        g = 0xE0 - arg0->fCC * 0x38;
        arg0->f8C = 0x2E000000 | ((u32)c << 16) | ((g & 0xFF) << 8) | c;
    } else {
        arg0->f8C = 0x2E000000;
        arg0->f00 &= 0xFD;
    }
    arg0->fCC = arg0->fCC + 1;
    if (arg0->f0B == 0) {
        func_800318D8((u8 *)arg0);
    } else {
        func_80111780((u8 *)arg0);
    }
}

/* Takes the player position minus arg1's pos per axis as a VECTOR; when any axis is below -0x687E
 * or above 0x687E, shifts all three right by 2. Then VectorNormalS into a local SVECTOR, copies its
 * first four halfwords to *arg0 and returns arg0. */
StgPos *func_8011134C(StgPos *arg0, StgRec *arg1) {
    SVECTOR dir;
    VECTOR d;
    PL_WORK *pl = (PL_WORK *)D_800B51B0;

    d.vx = pl->pos.x - arg1->pos.x;
    d.vy = pl->pos.y - arg1->pos.y;
    d.vz = pl->pos.z - arg1->pos.z;
    if ((u32)(d.vx + 0x687E) > 0xD0FC || (u32)(d.vy + 0x687E) > 0xD0FC || (u32)(d.vz + 0x687E) > 0xD0FC) {
        d.vx >>= 2;
        d.vy >>= 2;
        d.vz >>= 2;
    }
    /* VectorNormalS writes vx, vy, vz only: the fourth halfword copied below is original stack residue */
    PS1_RESIDUE(dir.pad);
    VectorNormalS(&d, &dir);
    *arg0 = *(StgPos *)&dir;
    return arg0;
}

/* Stg_row_prims_emit: fills six packets taken from func_8002D464 (the game's packet allocator), one per index k = 0..5, with fixed words (+0x04 0x2E80C080,
 * +0x0C 0x3D482080, +0x14 0x2E209F, +0x1C 0x3F80, +0x24 0x3F9F, +0x20 0), the two words at obj + 0xD4 + 8*k and +0xD8 + 8*k copied to +0x08 and +0x10, and
 * the word 0xC0 - 0x18*k at +0x18, so the six packets sit 0x18 apart. What the packet kind and its fields are is not known (the layout looks like a textured quad). */
void Stg_row_prims_emit(u8 *obj) {
    u32 *packet;
    s32 count;
    u32 index;
    u32 entry;

    count = 0;
    do {
        packet = func_8002D464();
        index = count & 0xFF;
        packet[1] = 0x2E80C080;
        /* codegen: the entry address is formed as a PS1 address (scaled index first), a pointer add puts the base first */
        entry = index * 8 + PS1_A(obj); /* PS1-layout: six two-word entries from record offset 0xD4, stride 8 */
        packet[2] = *PS1_P(u32, entry + 0xD4);
        packet[4] = *PS1_P(u32, entry + 0xD8);
        packet[3] = 0x3D482080;
        packet[5] = 0x2E209F;
        packet[7] = 0x3F80;
        packet[9] = 0x3F9F;
        packet[6] = 0xC0 - index * 0x18;
        packet[8] = 0;
        count += 1;
    } while ((u32)(count & 0xFF) < 6U);
}

#ifdef NON_MATCHING
extern s16 D_8011C138[];
/* Emit packets for the active rows of the expanding ring. */
void func_801114E4(StgRec *r, u16 unused_z, u8 unused_count) {
    s32 i;
    (void)unused_z;
    (void)unused_count;
    for (i = 0; i < 24; i++) {
        s16 t = (s16)r->fCC;
        s16 base = D_8011C138[i * 4];
        if (base < t && t < base + 16) {
            u32 *packet = func_8002D464();
            s32 delta = (u32)r->fCC - (u16)D_8011C138[i * 4];
            s16 d = (s16)delta;
            s32 angle = ((u16)D_8011C138[i * 4 + 2] + d * 24) & 0xfff;
            s32 h = D_8011C138[i * 4 + 3];
            s32 radius = D_8011C138[i * 4 + 1];
            s32 rise = (u32)h - (u32)delta * (u32)(h / 16);
            s16 radial = (u32)radius - (u32)delta * (u32)(radius / 16);
            s32 red = d < 8 ? (d + 1) * 12 : 0x60;
            s32 green = d < 8 ? (d + 1) * 28 : 0xe0;
            s16 x = (u16)r->pos.x + ((rsin(angle) * (s32)radial) >> 12);
            s16 z = (u16)r->pos.z + ((rcos(angle) * (s32)radial) >> 12);
            s16 y = (u16)r->pos.y + (u32)rise;
            packet[1] = 0x2e000000 | ((red & 0xff) << 16) | ((green & 0xff) << 8) | (red & 0xff);
            packet[2] = ((u32)(u16)y << 16) + (u32)(s32)x;
            packet[3] = 0x3d482040;
            packet[4] = (s32)z;
            packet[5] = 0x2e205f;
            packet[6] = 0x40;
            packet[7] = 0x3f40;
            packet[8] = 0;
            packet[9] = 0x3f5f;
            t = d;
        }
        if (t == (s32)D_8011C138[i * 4] + 16) {
            u16 width;
            r->f0B--;
            memcpy(&width, (u8 *)r + 0x98 /* PS1-layout */, sizeof(width));
            width += 8;
            memcpy((u8 *)r + 0x98 /* PS1-layout */, &width, sizeof(width));
        }
    }
}
#else
INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text_8010C36C", func_801114E4);
#endif


#ifdef NON_MATCHING
/* Emit and fade the active rows of the packet ring. */
void func_80111780(u8 *obj) {
    StgRec *r = (StgRec *)obj;
    s32 i;
    for (i = 0; i < 24; i++) {
        s32 base = D_8011C138[i * 4];
        if ((u32)r->fCC < (u32)(base + 16)) {
            u32 *packet = func_8002D464();
            u32 elapsed = r->fCC;
            s32 h = D_8011C138[i * 4 + 3];
            s32 radius = D_8011C138[i * 4 + 1];
            s32 angle = (s16)D_8011C138[i * 4 + 2];
            s32 red, green;
            u32 height, radial;
            s16 x, y, z;
            base = D_8011C138[i * 4];
            if (elapsed < (u32)base) {
                red = 0x60;
                green = 0xe0;
                height = elapsed * (u32)(h / 16);
                radial = elapsed * (u32)(radius / 16);
            } else {
                u32 delta = elapsed - (u32)base;
                s16 d = (s16)delta;
                red = 0x60 - d * 6;
                green = -0x20 - d * 14;
                height = (u32)base * (u32)(h / 16) + delta * (u32)(h / 32);
                radial = (u32)base * (u32)(radius / 16) + delta * (u32)(radius / 32);
            }
            x = (u16)r->pos.x + ((rsin(angle) * (s32)(s16)radial) >> 12);
            z = (u16)r->pos.z + ((rcos(angle) * (s32)(s16)radial) >> 12);
            y = (u16)r->pos.y + height;
            packet[1] = 0x2e000000 | ((red & 0xff) << 16) | ((green & 0xff) << 8) | (red & 0xff);
            packet[2] = ((u32)(u16)y << 16) + (u32)(s32)x;
            packet[3] = 0x3d482040;
            packet[4] = (s32)z;
            packet[5] = 0x2e205f;
            packet[6] = 0x30;
            packet[7] = 0x3f40;
            packet[8] = 0;
            packet[9] = 0x3f5f;
        }
        if ((u32)r->fCC == (u32)(D_8011C138[i * 4] + 16))
            r->f0B--;
    }
}
#else
INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text_8010C36C", func_80111780);
#endif


extern u32 D_8011C1F8[];

/* Calls the handler D_8011C1F8[f08] with the record and the address of the record plus 0xD0. */
void func_80111A7C(ObjHdr *h) {
    StgRec *arg0 = (StgRec *)h;

    PS1_FN(StgFn2, D_8011C1F8[arg0->f08])(arg0, (s32 *)((u8 *)arg0 + 0xD0) /* PS1-layout */);
}

INCLUDE_RODATA("asm/us/ovl/st17/nonmatchings/text_8010C36C", D_801003B0);

INCLUDE_RODATA("asm/us/ovl/st17/nonmatchings/text_8010C36C", D_801003C0);

extern u8 D_8011C210[];
extern u8 D_8011C211[];
extern u8 D_8011C21C[];
extern u8 D_8011C21D[];

/* The effect slot func_80111AB8 clears and fills (PS1-layout): bytes 0 and 1, halfwords at 4 and 6, a halfword at 0xA, one at 0xC and a byte at 0xE. */
typedef struct {
    u8 f0;
    u8 f1;
    u8 pad2[2];
    s16 f4;
    s16 f6;
    u8 pad8[2];
    s16 fA;
    s16 fC;
    s8 fE;
} StgSlotAB;
PS1_LAYOUT(StgSlotAB, 0x10);
#ifndef VERSION_PC /* checked on the PS1 build, as in ovl/stgrec.h: the PC build cannot take this form of offsetof as a constant */
STATIC_ASSERT(STG_OFF(StgSlotAB, fA) == 0xA, offset_StgSlotAB_fA);
STATIC_ASSERT(STG_OFF(StgSlotAB, fC) == 0xC, offset_StgSlotAB_fC);
STATIC_ASSERT(STG_OFF(StgSlotAB, fE) == 0xE, offset_StgSlotAB_fE);
#endif

#ifdef NON_MATCHING
/* Starts one effect: marks the record, copies its position block, clears the slot and seeds it and the record's velocity from one rand()
 * draw (burst for f03 0/1, walk for f03 2), then resets the motion fields. */
void func_80111AB8(StgRec *rec, s32 *slot_raw) {
    StgSlotAB *slot = (StgSlotAB *)slot_raw;
    u32 r; /* Convert bounded masks to s32 when subtracting a signed velocity. */

    rec->f00 |= 2;
    ((StgMove *)rec)->pos2 = ((StgMove *)rec)->pos;
    ((StgMove *)rec)->fix2 = ((StgMove *)rec)->fix;
    slot->f0 = 0;
    slot->f1 = 0;
    slot->f4 = 0;
    slot->f6 = 0;
    r = rand();
    switch (rec->f03) {
    case 0:
    case 1:
        if (rec->f0C == 0) {
            slot->fA = rec->pos.x - ((r & 0xF) + 0x1900);
            rec->f44 = -0x50 - (s32)((r >> 2) & 3);
        } else {
            slot->fA = rec->pos.x + ((r & 0xF) + 0x1900);
            rec->f44 = ((r >> 2) & 3) + 0x50;
        }
        rec->f46 = 0;
        rec->f48 = 0;
        rec->f88 = 0x3D08000E;
        rec->f8C = 0x2C808080;
        *((u8 *)rec + 0x96) /* PS1-layout */ = D_8011C210[0];
        *((u8 *)rec + 0x97) /* PS1-layout */ = D_8011C211[0];
        break;
    case 2:
        switch (rec->f0C) {
        case 0:
        case 7:
            rec->f4C = -0x20 - (s32)(r & 0xF);
            break;
        case 1:
        case 6:
            rec->f4C = -0x10 - (s32)(r & 7);
            break;
        case 2:
        case 5:
            rec->f4C = (r & 7) + 0x10;
            break;
        case 3:
        case 4:
            rec->f4C = (r & 0xF) + 0x20;
            break;
        }
        if (!(rec->f0C & 1)) {
            rec->f4E = -0x20 - (s32)((r >> 3) & 0xF);
            rec->f50 = -0x10;
        } else {
            rec->f4E = ((r >> 3) & 0xF) + 0x20;
            rec->f50 = -0x10;
        }
        slot->fE = (r >> 6) & 0xF;
        rec->f88 = 0x3C48000E;
        rec->f8C = 0x2C808080;
        *((u8 *)rec + 0x96) /* PS1-layout */ = D_8011C21C[0];
        *((u8 *)rec + 0x97) /* PS1-layout */ = D_8011C21D[0];
        break;
    }
    slot->fC = (s8)rec->f0F + rec->f0D * 2;
    *(u16 *)&rec->f98 = 0x40;
    ((s32 *)rec)[0xC8 / 4] = 0; /* PS1-layout */
    rec->fC4 = 0;
    rec->fC0 = 0;
    *(s32 *)((u8 *)rec + 0xBC) = 0; /* PS1-layout: a word over fBC and fBE */
    rec->f08 = 1;
    rec->f09 = 0;
    rec->state = 0;
    rec->f0B = 0;
    *(u16 *)&rec->f90 = rec->pos.x;
    *(u16 *)((u8 *)rec + 0x92) = rec->pos.y; /* PS1-layout */
    *(u16 *)&rec->f94 = rec->pos.z;
}
#else
INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text_8010C36C", func_80111AB8);
#endif

extern u32 D_8011C204[];
void func_80112748(StgRec *, u8 *);

/* The drift record func_801121CC gets as its second argument (PS1-layout: the 0x16-byte head of a pool record, through dz). */
typedef struct {
    u8 f0;          /* 0x00, bit 0: finished */
    u8 f1;          /* 0x01, a frame counter */
    u16 f2;         /* 0x02 */
    s16 f4;         /* 0x04, the step counter */
    u8 pad6[0x8];
    u8 fE;          /* 0x0E */
    u8 padF;
    u16 dx;         /* 0x10, the offset to the target (from the record fCC) */
    u16 dy;         /* 0x12 */
    u16 dz;         /* 0x14 */
} StgDrift;
PS1_LAYOUT(StgDrift, 0x16);

typedef void StgFnFx(StgRec *, StgDrift *);

/* Copies pos, fix and rot into pos2, fix2 and rot2, stores rand() as a halfword at arg1 + 2, calls
 * the handler D_8011C204[f03] with (arg0, arg1), sets f1C, f20 and f24 to pos.x, pos.y and pos.z
 * shifted left by 0x10, copies pos.x, pos.y and pos.z to the halfwords f90, +0x92 and f94, and
 * calls func_80112748(arg0, arg1). When the byte at arg1 has the mask 0x01 set afterwards, it
 * clears that mask and sets f08 = 2 and f09 = 0. */
void func_80111D54(StgRec *arg0, s32 *arg1) {
    s32 flags;

    ((StgMove *)arg0)->pos2 = ((StgMove *)arg0)->pos;
    ((StgMove *)arg0)->fix2 = ((StgMove *)arg0)->fix;
    ((StgMove *)arg0)->rot2 = ((StgMove *)arg0)->rot;
    *(s16 *)((u8 *)arg1 + 2) = rand(); /* PS1-layout */
    PS1_FN(StgFnFx, D_8011C204[arg0->f03])(arg0, (StgDrift *)arg1);
    arg0->f1C = (u32)(s32)arg0->pos.x << 0x10; /* pos.x is re-read for the halfword copy below; a local changes 20 lines, 300 -> 296 B */
    arg0->f20 = (u32)(s32)arg0->pos.y << 0x10; /* pos.y is re-read for the halfword copy below; a local changes 20 lines, 300 -> 296 B */
    arg0->f24 = (u32)arg0->pos.z << 0x10; /* pos.z is re-read for the halfword copy below; a local changes 21 lines, 300 -> 296 B */
    *(u16 *)&arg0->f90 = arg0->pos.x;
    *(u16 *)((u8 *)arg0 + 0x92) = arg0->pos.y; /* PS1-layout */
    *(u16 *)&arg0->f94 = arg0->pos.z;
    func_80112748(arg0, (u8 *)arg1);
    flags = *(u8 *)arg1; /* PS1-layout */
    if (flags & 1) {
        *(u8 *)arg1 = flags & 0xFE; /* PS1-layout */
        arg0->f08 = 2;
        arg0->f09 = 0;
    }
}


/* Switch on f09 (the second argument is unused). Case 0: calls func_80031618(); when it returns
 * non-NULL, sets bytes 0, 2, 3 and 0xD of that record to 5, 0x80, 0x41 and 0, and copies pos to its
 * StgPos at +0x38; f09++ in either case and returns. Case 1: calls func_800318D8(arg0). */
void func_80111E80(StgRec *r, s32 *unused) {
    u8 *c;

    switch (r->f09) {
    case 0:
        c = func_80031618();
        if (c != NULL) {
            c[0] = 5;
            c[2] = 0x80;
            c[3] = 0x41;
            *(StgPos *)(c + 0x38) /* PS1-layout */ = ((StgMove *)r)->pos;
            c[0xD] = 0;
        }
        r->f09 = r->f09 + 1;
        return;
    case 1:
        func_800318D8((u8 *)r);
        return;
    }
}


/* Adds the halfwords at +0x44, +0x46 and +0x48 to those at +0x14, +0x16 and +0x18, then sets the
 * bytes at +0x96 and +0x97 to D_8011C210[i] and D_8011C211[i] with i = ((t % 6) & 0xFF) * 2 and t =
 * byte 1 of arg1 >> 1, and increments byte 1 of arg1. */
void func_80111F2C(StgRec *arg0, StgDrift *arg1_slot) {
    StgFx *arg1 = (StgFx *)arg1_slot; /* the table's record viewed as an effect slot */
    u16 *pos = (u16 *)((u8 *)arg0 + 0x14); /* PS1-layout */
    u16 *ang = (u16 *)((u8 *)arg0 + 0x44); /* PS1-layout */
    u32 t;
    s32 temp_v1;

    pos[0] = (pos[0] + ang[0]);
    pos[1] = (pos[1] + ang[1]);
    pos[2] = (pos[2] + ang[2]);
    t = (u8)arg1->pad1 >> 1;
    temp_v1 = ((t - (t / 6) * 6) & 0xFF) * 2;
    *((u8 *)arg0 + 0x96) /* PS1-layout */ = D_8011C210[temp_v1];
    *((u8 *)arg0 + 0x97) /* PS1-layout */ = D_8011C211[temp_v1];
    arg1->pad1 = (arg1->pad1 + 1);
}

/* Switch on f09, read first. Case 0: stores (rand() & 7) * 0x84 + 0x3A0 (negated when f0C is 1) as
 * a halfword at arg1 + 8 and does f09++. Case 1: when f0C is 0, f09++ if pos.x is below that
 * halfword; otherwise f09++ if pos.x is above it. Case 2: while the halfword at arg1 + 4 is below
 * 0x10, adds 1 to f44 (subtracts 1 when f0C is nonzero), adds 1 to f46 and increments that counter;
 * once it is 0x10 or more, f09++. After the switch, always adds f44, f46 and f48 to pos.x, pos.y
 * and pos.z, sets the bytes +0x96 and +0x97 from D_8011C210 and D_8011C211 at ((t % 6) & 0xFF) * 2
 * with t = byte 1 of arg1 >> 1, and increments byte 1 of arg1. */
void func_80111FCC(StgRec *arg0, StgDrift *arg1_slot) {
    StgFx *arg1 = (StgFx *)arg1_slot; /* the table's record viewed as an effect slot */
    s32 temp_v1_2;
    s32 temp_v1;
    u32 t;
    /* NEEDED: widening `state` from u8 to u32 gives 26 differing lines, size 512 -> 500 B, to s32 gives 20 differing lines, size 512 -> 524 B (formlint). */
    u8 state = arg0->f09;

    switch (state) {
    case 0:
        temp_v1_2 = ((rand() & 7) * 0x84) + 0x3A0;
        *(s16 *)((u8 *)arg1 + 0x8) /* PS1-layout */ = temp_v1_2;
        if (arg0->f0C == 1) {
            *(s16 *)((u8 *)arg1 + 0x8) /* PS1-layout */ = -temp_v1_2;
        }
        arg0->f09 = arg0->f09 + 1;
        break;
    case 1:
        /* the store of state + 1 is written in both arms (a shared compare result compiles differently); state is the f09 read before the switch */
        if (arg0->f0C == 0) {
            if (((StgMove *)arg0)->pos.x < *(s16 *)((u8 *)arg1 + 0x8) /* PS1-layout */) {
                arg0->f09 = state + 1;
            }
        } else if (((StgMove *)arg0)->pos.x > *(s16 *)((u8 *)arg1 + 0x8) /* PS1-layout */) {
            arg0->f09 = state + 1;
        }
        break;
    case 2:
        if (*(s16 *)((u8 *)arg1 + 0x4) /* PS1-layout */ < 0x10) {
            if (arg0->f0C == 0) {
                arg0->f44 = arg0->f44 + 1;
            } else {
                arg0->f44 = arg0->f44 - 1;
            }
            /* NEEDED: caching `arg0->f46` in a local gives 22 differing lines (formlint). */
            arg0->f46 = arg0->f46 + 1;
            *(s16 *)((u8 *)arg1 + 0x4) /* PS1-layout */ = *(s16 *)((u8 *)arg1 + 0x4) /* PS1-layout */ + 1;
        } else {
            arg0->f09 = state + 1;
        }
        break;
    }
    ((StgMove *)arg0)->pos.x = ((StgMove *)arg0)->pos.x + arg0->f44;
    ((StgMove *)arg0)->pos.y = ((StgMove *)arg0)->pos.y + arg0->f46;
    ((StgMove *)arg0)->pos.z = ((StgMove *)arg0)->pos.z + arg0->f48;
    t = (u8)arg1->pad1 >> 1;
    /* the remainder is written out and byte-masked: (t % 6) * 2 changes one line and the function size */
    temp_v1 = ((t - (t / 6) * 6) & 0xFF) * 2;
    *((u8 *)arg0 + 0x96) /* PS1-layout */ = D_8011C210[temp_v1];
    *((u8 *)arg0 + 0x97) /* PS1-layout */ = D_8011C211[temp_v1];
    arg1->pad1 = (arg1->pad1 + 1);
}


#define ABS(x) ((x) < 0 ? -(x) : (x)) /* evaluates its operand twice, as the original does: the abs() builtin changes 8 lines in case 2 and 22 in case 3 */
/* The drift toward the target point at fCC: case 0 eases the speed f4C..f50 out over 16 steps, case 1 bobs the y speed for 64 steps,
 * case 2 heads for the target at 1/64 of the offset until one axis is within 0x400, case 3 closes in (1/16 or 1/32) until all three are
 * within 0x28 or 0x100 steps pass, then sets the finished bit. The jitter bits of f2 are added to x and y, and the colour pair comes from
 * the table at D_8011C21C (the first entry while in case 0). */
void func_801121CC(StgRec *arg0, StgDrift *arg1) {
    s32 d;
    s32 t; /* the shifted offset, taken before the sign test: (d >> 6) + 4 written in each arm changes 46 lines */
    s32 i;

    /* fCC is read again for each axis: one pointer local changes 53 lines (1404 -> 1396 B) */
    arg1->dx = *(u16 *)PS1_P(u8, arg0->fCC) /* PS1-layout */ - ((StgMove *)arg0)->pos.x;
    arg1->dy = *(u16 *)(PS1_P(u8, arg0->fCC) + 2) /* PS1-layout */ - ((StgMove *)arg0)->pos.y;
    arg1->dz = *(u16 *)(PS1_P(u8, arg0->fCC) + 4) /* PS1-layout */ - ((StgMove *)arg0)->pos.z;
    switch (arg0->f09) {
    case 0:
        if (arg1->f4 < 0x10) {
            arg0->f44 = (arg0->f4C / 16) * (0x10 - arg1->f4);
            arg0->f46 = (arg0->f4E / 16) * (0x10 - arg1->f4);
            arg0->f48 = (arg0->f50 / 16) * (0x10 - arg1->f4);
            arg1->f4 = arg1->f4 + 1;
        } else {
            arg1->f4 = 0;
            arg0->f44 = 0;
            arg0->f46 = 0;
            arg0->f48 = 0;
            arg0->f4C = 0;
            arg0->f4E = 0;
            arg0->f50 = 0;
            arg0->f09 = arg0->f09 + 1;
        }
        break;
    case 1:
        if (arg1->f4 < 0x40) {
            switch (arg1->f4 >> 2) {
            case 6:
                arg0->f4E = -1;
                break;
            case 2:
            case 10:
                arg0->f4E = 0;
                break;
            case 0:
            case 14:
                arg0->f4E = 1;
                break;
            }
            arg1->f4 = arg1->f4 + 1;
            arg0->f46 = arg0->f46 + arg0->f4E;
        } else {
            arg1->f4 = 0;
            arg0->f44 = 0;
            arg0->f46 = 0;
            arg0->f48 = 0;
            arg0->f4C = 0;
            arg0->f4E = 0;
            arg0->f50 = 0;
            arg0->f09 = arg0->f09 + 1;
        }
        break;
    case 2:
        d = (s16)arg1->dx; /* the u16 field read as s16 (lhu, sll, sra): an s16 field or no cast changes 20-30 lines; a local for the offset 37-42 */
        t = d >> 6;
        arg0->f44 = (d > 0) ? t + 4 : t - 4;
        d = (s16)arg1->dy; /* the u16 field read as s16 (lhu, sll, sra): an s16 field or no cast changes 20-30 lines; a local for the offset 37-42 */
        t = d >> 6;
        arg0->f46 = (d > 0) ? t + 4 : t - 4;
        d = (s16)arg1->dz; /* the u16 field read as s16 (lhu, sll, sra): an s16 field or no cast changes 20-30 lines; a local for the offset 37-42 */
        t = d >> 6;
        arg0->f48 = (d > 0) ? t + 4 : t - 4;
        if (ABS((s16)arg1->dx) < 0x400 || ABS((s16)arg1->dy) < 0x400 || ABS((s16)arg1->dz) < 0x400) {
            arg1->f4 = 0;
            arg0->f09 = arg0->f09 + 1;
        }
        break;
    case 3:
        if (arg1->fE == 0) {
            d = (s16)arg1->dx; /* as above: without the cast 20-24 lines */
            t = d >> 4;
            arg0->f44 = (d > 0) ? t + 0xC : t - 0xC;
            d = (s16)arg1->dy; /* as above: without the cast 20-24 lines */
            t = d >> 4;
            arg0->f46 = (d > 0) ? t + 0xC : t - 0xC;
            d = (s16)arg1->dz; /* as above: without the cast 20-24 lines */
            t = d >> 4;
            arg0->f48 = (d > 0) ? t + 0xC : t - 0xC;
        } else {
            d = (s16)arg1->dx; /* as above: without the cast 20-24 lines */
            t = d >> 5;
            arg0->f44 = (d > 0) ? t + 8 : t - 8;
            d = (s16)arg1->dy; /* as above: without the cast 20-24 lines */
            t = d >> 5;
            arg0->f46 = (d > 0) ? t + 8 : t - 8;
            d = (s16)arg1->dz; /* as above: without the cast 20-24 lines */
            t = d >> 5;
            arg0->f48 = (d > 0) ? t + 8 : t - 8;
        }
        if (arg1->f4 < 0x100) {
            arg1->f4 = arg1->f4 + 1;
        } else {
            arg1->f4 = 0;
            arg1->f0 = arg1->f0 | 1;
        }
        if (ABS((s16)arg1->dx) < 0x28 && ABS((s16)arg1->dy) < 0x28 && ABS((s16)arg1->dz) < 0x28) {
            arg1->f4 = 0;
            arg1->f0 = arg1->f0 | 1;
        }
        break;
    }
    /* x, y, z in this order: the order x, z, y keeps a1 busy in the tail and moves arg1 to a3 (77 lines) */
    ((StgMove *)arg0)->pos.x += (arg0->f44 + ((arg1->f2 >> 2) & 3));
    ((StgMove *)arg0)->pos.y += (arg0->f46 + ((arg1->f2 >> 4) & 3));
    ((StgMove *)arg0)->pos.z += arg0->f48;
    if (arg0->f09 == 0) {
        *((u8 *)arg0 + 0x96) /* PS1-layout */ = D_8011C21C[0];
        *((u8 *)arg0 + 0x97) /* PS1-layout */ = D_8011C21D[0];
        return;
    }
    i = arg1->f1 & 0x1E;
    *((u8 *)arg0 + 0x96) /* PS1-layout */ = D_8011C21C[i];
    *((u8 *)arg0 + 0x97) /* PS1-layout */ = D_8011C21D[i];
    arg1->f1 = arg1->f1 + 1;
}

/* When the word at +0xBC has any of the mask 0x0A000000 set, sets the mask 0x01 of byte 0 of arg1. Otherwise: when f03 is 0 or 1
 * and either f0C is 0 with pos.x below the halfword at arg1 + 0xA or f0C is 1 with pos.x above it, sets that mask too; then, whether
 * or not it did, calls func_800341BC(&pos, 0x40, 0, 0x8000, f01, rec + 0xBC, (halfword at arg1 + 0xC) | 0x04000000, 0, (f0E != 0) << 7).
 * In both cases it then clears the word at +0xBC, and sets the mask 0x01 of byte 0 of arg1 when func_80049C24(arg0) is nonzero. */
void func_80112748(StgRec *arg0, u8 *arg1) {
    u8 *var_v0;
    s32 shape_flag; /* computed up front, as the original does, as a local so cc1 keeps the sltu/sll pair */
    s8 temp_a0;
    s32 temp_v1;

    if (*(u32 *)((u8 *)arg0 + 0xBC) & 0x0A000000) { /* PS1-layout: a word over fBC and fBE */
        arg1[0] = arg1[0] | 1; /* PS1-layout */
    } else {
        shape_flag = (u32)(*(s8 *)&arg0->f0E != 0) << 7;
        temp_v1 = arg0->f03;
        if (temp_v1 >= 0) { /* nested, not `>= 0 && < 2`: cc1 would fold the range test into one unsigned compare */
            if (temp_v1 < 2) {
                temp_a0 = arg0->f0C;
                if ((temp_a0 == 0 && arg0->pos.x < *(s16 *)(arg1 + 0xA)) /* PS1-layout */
                    || (temp_a0 == 1 && arg0->pos.x > *(s16 *)(arg1 + 0xA))) { /* PS1-layout */
                    arg1[0] = arg1[0] | 1; /* PS1-layout */
                }
            }
        }
        var_v0 = (u8 *)arg0 + 0xBC; /* PS1-layout */
        func_800341BC((u8 *)&arg0->pos, 0x40, 0, 0x8000, arg0->f01, var_v0, *(s16 *)(arg1 + 0xC) | 0x04000000, 0, shape_flag); /* PS1-layout */
    }
    *(u32 *)((u8 *)arg0 + 0xBC) = 0; /* PS1-layout */
    if (func_80049C24((u8 *)arg0) != 0) {
        arg1[0] = arg1[0] | 1; /* PS1-layout */
    }
}

void func_80051BAC(u8 *rec);
extern u32 D_8011C248[];

/* Calls the handler D_8011C248[f08] with the record, then func_80051BAC on it. */
void func_80112874(ObjHdr *h) {
    PS1_FN(StgFn, D_8011C248[((StgRec *)h)->f08])((StgRec *)h);
    func_80051BAC((u8 *)h);
}

extern s8 D_800B56B7[], D_800B56B8[];
extern u8 D_8011C23C[];
void func_80112F88(StgRec *rec, s32 mode);
void Stg_near_obj_register(StgRec *obj);

typedef struct { s32 a, b, c, d; } St17P16; /* four words copied as one unit */
PS1_LAYOUT(St17P16, 16);

/* Set-up step of a record: builds a rotation (vx from f66 when bit 6 of f03 is set, else from func_80039B80; vy from f64) plus random
 * jitter whose range depends on f03 bit 6 and D_800B56B8[0], builds the matrix at +0x8C (RotMatrixYXZ, ScaleMatrix), turns the vector (0,
 * 0, -0x1000) with it (ApplyMatrix) into the velocity words f44/f46/f48 (scaled by 0xF/2 when bit 6 of f03 is clear and D_800B56B7[0] >= 3,
 * else by 0x19/4), copies the high halfwords of the fixed-point words into pos, sets fB4 = 0x02808080, calls func_8002F9C4, sets f0B with
 * func_80037634, advances f08, calls Stg_near_obj_register and func_8001A050(0x120, &pos). */
#ifdef NON_MATCHING
/* FUNCTIONAL: this C was MATCHING with a comment that justifies the code by the compiler's output (D10) (devicelint); kept as the PC body, the PS1 build is INCLUDE_ASM. Its byte identity at commit 359cd9866 is the equivalence proof (no functest). */
void func_801128C4(StgRec *r) {
    SVECTOR rot;
    VECTOR vec;
    MATRIX *mtx;
    s32 x;
    s32 y;
    s32 z;

    /* matching form: this store order (the table address last) fixes the register allocation of the first lines */
    r->f00 |= 6;
    r->f06 |= 0x20;
    r->fC4 = 0;
    *(s32 *)((u8 *)r + 0xC8) = 0; /* PS1-layout */
    r->f78 = PS1_A(D_8011C23C);
    if (r->f03 & 0x40) {
        rot.vx = r->f66;
    } else {
        Nearobj_mask_clear(r->f0D);
        rot.vx = func_80039B80();
    }
    rot.vy = r->f64 & 0xFFF;
    rot.vz = 0; /* stored after vy: the zero store sits behind the f64 load */
    /* matching form: the jitter pair is repeated here and in case 1 below; sharing it behind (r->f03 & 0x40) || D_800B56B8[0] == 1 changes 38 listing lines and shrinks the function from 1032 to 972 bytes */
    if (r->f03 & 0x40) {
        rot.vx += ((rand() & 7) - 4) * 2;
        rot.vy += ((rand() & 7) - 4) * 2;
    } else {
        switch (D_800B56B8[0]) {
        case 0:
            rot.vx += ((rand() & 3) - 2) * 2;
            rot.vy += ((rand() & 3) - 2) * 2;
            break;
        case 1:
            rot.vx += ((rand() & 7) - 4) * 2;
            rot.vy += ((rand() & 7) - 4) * 2;
            break;
        case 2: /* kept apart from default: without it the compare chain changes (5 differing lines) */
        default:
            rot.vx += ((rand() & 0xF) - 8) * 2;
            rot.vy += ((rand() & 0xF) - 8) * 2;
            break;
        }
    }
    mtx = (MATRIX *)((u8 *)r + 0x8C); /* PS1-layout */
    RotMatrixYXZ(&rot, mtx);
    /* matching form: the scale vector is stored y, z, x; the natural x, y, z order changes three lines */
    vec.vy = 0x1000;
    vec.vz = 0x1000;
    vec.vx = 0x1000;
    ScaleMatrix(mtx, &vec);
    rot.vx = 0;
    rot.vy = 0;
    rot.vz = -0x1000;
    ApplyMatrix(mtx, &rot, &vec);
    if (!(r->f03 & 0x40) && D_800B56B7[0] >= 3) {
        r->f44 = (u32)(vec.vx * 0xF) >> 1;
        r->f46 = (u32)(vec.vy * 0xF) >> 1;
        r->f48 = (u32)(vec.vz * 0xF) >> 1;
    } else {
        r->f44 = (u32)(vec.vx * 0x19) >> 2;
        r->f46 = (u32)(vec.vy * 0x19) >> 2;
        r->f48 = (u32)(vec.vz * 0x19) >> 2;
    }
    r->f4C = 0;
    r->f4E = 0;
    r->f50 = 0;
    r->f7C = 0;
    if (r->f03 & 0x40) {
        r->f1C += r->f44 * 0x1C0;
        r->f20 += r->f46 * 0x1C0;
        r->f24 += r->f48 * 0x1C0;
    }
    x = *(u16 *)((u8 *)r + 0x1E); /* PS1-layout: the high halfwords of the fixed-point words */
    y = *(u16 *)((u8 *)r + 0x22); /* PS1-layout */
    z = *(u16 *)((u8 *)r + 0x26); /* PS1-layout */
    r->pos.x = x;
    *(u16 *)((u8 *)r + 0xAC) = x; /* PS1-layout: fAC/fAD as one halfword */
    r->pos.y = y;
    r->fAE = y;
    r->pos.z = z;
    r->fB0 = z;
    *(St17P16 *)((u8 *)r + 0x34) = *(St17P16 *)((u8 *)r + 0x1C); /* PS1-layout: the four words 0x1C..0x28 saved at 0x34..0x40 */
    *(StgPos *)((u8 *)r + 0x2C) = r->pos; /* PS1-layout: the copy of the position at +0x2C */
    r->fB4 = 0x02808080;
    r->f02 = 0x82;
    func_8002F9C4((u8 *)r, NULL);
    r->f02 = 0x2E;
    r->f0B = func_80037634(D_800B51B0, 2);
    r->f08++;
    func_80112F88(r, 0);
    Stg_near_obj_register(r);
    func_8001A050(0x120, &r->pos);
}
#else
INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text_8010C36C", func_801128C4);
#endif

/* When func_80037694(r, 0) is nonzero or f7C is nonzero: calls func_800318D8(r) if f03 has the mask
 * 0x40, else func_80031930(r), then func_80112F88(r, 1), and returns. Otherwise copies f1C to f34,
 * f20 and f24 to the words at +0x38 and +0x3C, f28 to f40 and pos to the StgPos at +0x2C, then
 * post-decrements f0B. When its old value was nonzero, adds f44, f46 and f48 (sign-extended,
 * shifted left by 8) to f1C, f20 and f24, copies their high halfwords to pos.x, pos.y and pos.z and
 * to fAC, fAE and fB0, and calls Stg_near_obj_register(r). When it was 0, calls func_800318D8(r) if
 * f03 has the mask 0x40, else func_80031930(r), and returns. */
void func_80112CCC(StgRec *r) {
    u16 x;
    u16 y;
    u16 z;

    if ((func_80037694((u8 *)r, 0) != 0) || (r->f7C != 0)) {
        if (r->f03 & 0x40) {
            func_800318D8((u8 *)r);
        } else {
            func_80031930((u8 *)r);
        }
        func_80112F88(r, 1);
        return;
    }
    r->f34 = r->f1C;
    *(u32 *)((u8 *)r + 0x38) = r->f20; /* PS1-layout: the words at +0x38 and +0x3C */
    *(u32 *)((u8 *)r + 0x3C) = r->f24; /* PS1-layout */
    r->f40 = r->f28;
    *(StgPos *)((u8 *)r + 0x2C) = r->pos; /* PS1-layout: the copy of the position at +0x2C */
    if (r->f0B-- != 0) {
        r->f1C += (u32)(s32)r->f44 << 8;
        r->f20 += (u32)(s32)r->f46 << 8;
        r->f24 += (u32)(s32)r->f48 << 8;
        x = *(u16 *)((u8 *)r + 0x1E); /* PS1-layout: the high halfwords of the fixed-point words */
        y = *(u16 *)((u8 *)r + 0x22); /* PS1-layout */
        z = *(u16 *)((u8 *)r + 0x26); /* PS1-layout */
        r->pos.x = x;
        *(u16 *)((u8 *)r + 0xAC) = x; /* PS1-layout: fAC/fAD as one halfword */
        r->pos.y = y;
        r->fAE = y;
        r->pos.z = z;
        r->fB0 = z;
    } else {
        if (r->f03 & 0x40) {
            func_800318D8((u8 *)r);
            return;
        }
        func_80031930((u8 *)r);
        return;
    }
    Stg_near_obj_register(r);
}

extern s8 D_800B5321;
/* Stg_near_obj_register: registers the stage record (obj) in the near-object table with func_8003430C. The first position is the record's own (+0x14) doubled
 * minus its copy at +0x2C (a vector on the stack, the second is the position +0x14), both with extent 0x20; the flag is 0xA000 with the constant tag
 * 0x08000005 when bit 6 of the byte +3 is set, otherwise 0x6000 when the signed byte +0xC is not 0 and 0x4000 when it is, and the tag is the player's table
 * value (func_800375D4(Player_work, 2), 0x1000 when D_800B5321 is 0) | 0x08000000. The other arguments are 0x200, the record's byte +1, its area +0xC4, 0 and
 * 0x80. Called directly by other functions of the overlay. */
void Stg_near_obj_register(StgRec *obj) {
    s16 rel_pos[4]; /* func_8003430C copies 8 bytes from its first argument: the fourth halfword is never written (stack residue on the PS1) */
    s32 player_val;

    PS1_RESIDUE(rel_pos[3]);
    player_val = func_800375D4(D_800B51B0, 2);
    rel_pos[0] = obj->pos.x * 2 - *(u16 *)((u8 *)obj + 0x2C); /* PS1-layout: the copy of the position at +0x2C */
    rel_pos[1] = obj->pos.y * 2 - *(u16 *)((u8 *)obj + 0x2E); /* PS1-layout */
    rel_pos[2] = obj->pos.z * 2 - *(u16 *)((u8 *)obj + 0x30); /* PS1-layout */
    if (D_800B5321 == 0) {
        player_val = 0x1000;
    }
    if (obj->f03 & 0x40) {
        func_8003430C((u8 *)rel_pos, 0x20, (u8 *)obj + 0x14, 0x20, 0x200, 0xA000, obj->f01, (u8 *)obj + 0xC4, 0x08000005, 0, 0x80);
    } else if (obj->f0C != 0) {
        func_8003430C((u8 *)rel_pos, 0x20, (u8 *)obj + 0x14, 0x20, 0x200, 0x6000, obj->f01, (u8 *)obj + 0xC4, player_val | 0x08000000, 0, 0x80);
    } else {
        func_8003430C((u8 *)rel_pos, 0x20, (u8 *)obj + 0x14, 0x20, 0x200, 0x4000, obj->f01, (u8 *)obj + 0xC4, player_val | 0x08000000, 0, 0x80);
    }
}

/* Spawns the effect record kind 1 / 0x85 for a shot (called by the shot's set-up st05's Stg_shot_init with mode 0 and by its step with 1): the position (+0x14) goes to +0x1C of the new record and the
 * velocity (+0x44, +0x46, +0x48) to +0x30. The shot kinds 0x40..0x42 (byte +3) give the new record's byte +3 as mode + 0x10, the others mode; its word +0x40 is the shot's
 * yaw (+0x64) turned a quarter turn (+0x400 for 0x40 and the others, -0x400 for 0x41; & 0xFFF), or 0xFFFF for the kind 0x42.
 * The same function as st05's Stg_shot_fx_spawn (identical asm: tools/families.py). */
void func_80112F88(StgRec *rec, s32 mode) {
    u32 kind; /* the kind byte f03, read once */
    StgFx *fx;

    fx = (StgFx *)func_80031618();
    if (fx != NULL) {
        fx->kind = 1;
        fx->f2 = 0x85;
        fx->f1C = *(u16 *)&rec->pos.x;
        fx->f1E = *(u16 *)&rec->pos.y;
        fx->f20 = *(u16 *)&rec->pos.z;
        *(u16 *)((u8 *)fx + 0x30) = rec->f44; /* PS1-layout: halfwords at +0x30, +0x32, +0x34 */
        *(u16 *)((u8 *)fx + 0x32) = rec->f46; /* PS1-layout */
        *(u16 *)((u8 *)fx + 0x34) = rec->f48; /* PS1-layout */
        /* matching form: the yaw and the byte +3 are stored in every arm of the chain. Tried and not matching: the default stores first and the kinds 0x41/0x42 overwriting
         * the yaw, then one `f03 >= 0x40 && f03 <= 0x42` test for the +0x10 (248 B against 256); a switch on f03 (280 B). */
        kind = rec->f03;
        if (kind == 0x40) {
            /* `rec->f64` is read 3 times: cached in a local it gives 36 differing lines (256 -> 264 B) (formlint) */
            fx->f40 = (rec->f64 + 0x400) & 0xFFF;
            fx->f3 = mode + 0x10;
        } else if (kind == 0x41) {
            fx->f40 = (rec->f64 - 0x400) & 0xFFF;
            fx->f3 = mode + 0x10;
        } else if (kind == 0x42) {
            fx->f40 = 0xFFFF;
            fx->f3 = mode + 0x10;
        } else {
            fx->f40 = (rec->f64 + 0x400) & 0xFFF;
            fx->f3 = mode;
        }
    }
}

extern u32 D_8011C250[];

/* Calls the handler D_8011C250[f3] with the record. */
void func_80113088(ObjHdr *h) {
    StgFx *arg0 = (StgFx *)h;
    PS1_FN(StgFxFn, D_8011C250[arg0->f3])(arg0);
}

extern u8 D_8011C264[12]; /* 6 pairs of bytes; D_8011C265 is the second byte of the first pair */
extern u8 D_8011C265[11];

/* Effect handler: initialises the record on its first call, then for 12 frames steps f22/f23 through a 6-pair table and moves/fades it; afterwards calls func_80031988. */
void func_801130C4(StgFx *arg0) {
    s32 v;
    s8 m; /* narrow like the original's table index: an s32 m changes nine listing lines */

    if (arg0->f08 == 0) {
        arg0->f14 = 0x3D48000E;
        arg0->f18 = 0x2E808080;
        arg0->kind |= 2;
        /* these two table reads are overwritten by the first step below but stay for the match: deleting them changes 26 lines */
        arg0->f22 = D_8011C264[0];
        arg0->f23 = D_8011C265[0];
        arg0->f24 = 0x60;
        arg0->f0C = 0;
        arg0->f0D = 0;
        arg0->f08++;
    }
    if ((s8)arg0->f0C < 0xC) {
        v = (s8)arg0->f0C >> 1;
        m = v % 6;
        arg0->f0D = m;
        arg0->f22 = D_8011C264[m * 2];
        arg0->f23 = D_8011C265[(s8)arg0->f0D * 2];
        /* the u16 views of f1E and f20 are matching forms (unsigned halfword operand) */
        arg0->f1E = ((u16)arg0->f1E - 6) - (rand() & 7);
        arg0->f20 = (u16)arg0->f20 + 0xC + (rand() & 7);
        arg0->f0C++;
        arg0->f24 += 2;
        arg0->f18 += 0xFFF7F7F8;
        return;
    }
    func_80031988((u8 *)arg0);
}

#ifdef NON_MATCHING
/* Effect handler like func_8011338C: every fifth frame spawns a record at the position stored at +0x44, jittered by one
 * rand() word (x and z get a signed 9-bit offset, y is raised by 0x400 less a byte); after 41 frames calls func_80031988. */
void func_80113234(StgFx *arg0) {
    StgFx *fx;
    StgPos *p;
    u32 r;
    s16 r2;
    s32 dx;
    s32 dz;

    if ((s8)arg0->f0E % 5 == 0) {
        fx = (StgFx *)func_80031618();
        if (fx != NULL) {
            fx->kind = 5;
            fx->f2 = 0x80;
            fx->f3 = 0x41;
            fx->f0D = 2;
            fx->f38 = *PS1_P(StgPos, *(u32 *)((u8 *)arg0 + 0x44) /* PS1-layout */);
            p = &fx->f38;
            r = rand();
            r2 = r;
            dx = (r2 >> 2) & 0x1FF;
            if (!(r & 1)) {
                dx = -dx;
            }
            dz = (r2 >> 6) & 0x1FF;
            if (!((r2 >> 4) & 1)) {
                dz = -dz;
            }
            p->x += dx;
            p->y += 0x400 - ((r2 >> 8) & 0xFF);
            p->z += dz;
        }
    }
    arg0->f0E++;
    if ((s8)arg0->f0E == 0x29) {
        func_80031988((u8 *)arg0);
    }
}
#else
INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text_8010C36C", func_80113234);
#endif

/* Effect handler: when the byte f0E (as s8) is a multiple of 5, calls func_80031618(); when it
 * returns non-NULL, sets that record's kind = 5, f2 = 0x80, f3 = 0x41, f0D = 2, copies to its f38
 * the StgPos at the address held in the word at +0x44, and adds to f38.x, .y and .z three offsets
 * built from one rand() word (mask 0x01 selects the form of x, 0x10 that of y, 0x100 that of z).
 * Always then does f0E++ and, when (s8)f0E is 0x29, calls func_80031988(arg0). */
void func_8011338C(StgFx *arg0) {
    StgFx *fx;
    StgPos *p;
    u32 r;
    s16 r2; /* narrow copy of the random word for the bit tests: a second register in the original; with r itself they share one */
    s32 dx;
    s32 dy;
    s32 dz;

    if ((s8)arg0->f0E % 5 == 0) {
        fx = (StgFx *)func_80031618();
        if (fx != NULL) {
            fx->kind = 5;
            fx->f2 = 0x80;
            fx->f3 = 0x41;
            fx->f0D = 2;
            fx->f38 = *PS1_P(StgPos, *(u32 *)((u8 *)arg0 + 0x44) /* PS1-layout */);
            p = &fx->f38; /* set before rand(): the original keeps it in a register across the call */
            r = rand();
            r2 = r;
            if (r & 1) {
                dx = ((r >> 2) & 0xFF) | 0xFD00;
            } else {
                dx = -0x300 - (r << 0x15 >> 0x17);
            }
            if ((r2 >> 4) & 1) {
                dy = 0x180 - ((r2 >> 6) & 0xFF);
            } else {
                dy = ((r2 >> 6) & 0xFF) - 0x180;
            }
            if ((r2 >> 8) & 1) {
                dz = 0x100 - ((r2 >> 10) & 0xFF);
            } else {
                dz = (r2 >> 10) | 0xFF00;
            }
            p->x += dx;
            p->y += dy; /* y before z */
            p->z += dz;
        }
    }
    arg0->f0E++;
    if ((s8)arg0->f0E == 0x29) {
        func_80031988((u8 *)arg0);
    }
}

/* Effect handler: every fifth frame spawns a spark at the position stored at +0x44, jittered by random amounts; after 41 frames calls func_80031988. */
void func_80113528(StgFx *arg0) {
    StgFx *fx;
    StgPos *p;
    u32 r;
    s16 r2; /* narrow copy of the random word for the three bit tests: a second register in the original; with r itself they share one */
    s32 dx;
    s32 dy;
    s32 dz;

    if ((s8)arg0->f0E % 5 == 0) {
        fx = (StgFx *)func_80031618();
        if (fx != NULL) {
            fx->kind = 5;
            fx->f2 = 0x80;
            fx->f3 = 0x41;
            fx->f0D = 2;
            fx->f38 = *PS1_P(StgPos, *(u32 *)((u8 *)arg0 + 0x44) /* PS1-layout */);
            p = &fx->f38; /* set before rand(): the original keeps it in a register across the call */
            r = rand();
            r2 = r;
            if (r & 1) {
                dx = 0x300 - ((r >> 2) & 0xFF);
            } else {
                dx = (r << 0x15 >> 0x17) + 0x300;
            }
            if ((r2 >> 4) & 1) {
                dy = 0x180 - ((r2 >> 6) & 0xFF);
            } else {
                dy = ((r2 >> 6) & 0xFF) - 0x180;
            }
            if ((r2 >> 8) & 1) {
                dz = 0x100 - ((r2 >> 10) & 0xFF);
            } else {
                dz = (r2 >> 10) | 0xFF00;
            }
            p->x += dx;
            p->y += dy; /* y before z */
            p->z += dz;
        }
    }
    arg0->f0E++;
    if ((s8)arg0->f0E == 0x29) {
        func_80031988((u8 *)arg0);
    }
}

#ifdef NON_MATCHING
/* Twin of func_80113234: every fifth frame spawns a record at the position stored at +0x44, jittered by one rand() word
 * (x and y get a signed 9-bit offset, z is lowered by 0x280 less a byte); after 51 frames calls func_80031988. */
void func_801136C4(StgFx *arg0) {
    StgFx *fx;
    StgPos *p;
    u32 r;
    s16 r2;
    s32 dx;
    s32 dy;

    if ((s8)arg0->f0E % 5 == 0) {
        fx = (StgFx *)func_80031618();
        if (fx != NULL) {
            fx->kind = 5;
            fx->f2 = 0x80;
            fx->f3 = 0x41;
            fx->f0D = 2;
            fx->f38 = *PS1_P(StgPos, *(u32 *)((u8 *)arg0 + 0x44) /* PS1-layout */);
            p = &fx->f38;
            r = rand();
            r2 = r;
            dx = (r2 >> 2) & 0x1FF;
            if (!(r & 1)) {
                dx = -dx;
            }
            dy = (r2 >> 6) & 0x1FF;
            if (!((r2 >> 4) & 1)) {
                dy = -dy;
            }
            p->x += dx;
            p->y += dy;
            p->z += ((r2 >> 8) & 0xFF) - 0x280;
        }
    }
    arg0->f0E++;
    if ((s8)arg0->f0E == 0x33) {
        func_80031988((u8 *)arg0);
    }
}
#else
INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text_8010C36C", func_801136C4);
#endif

extern u32 D_8011C288[];

/* Calls the handler D_8011C288[f3] with the record. */
void func_8011381C(ObjHdr *h) {
    StgFx *arg0 = (StgFx *)h;
    PS1_FN(StgFxFn, D_8011C288[arg0->f3])(arg0);
}

extern u32 D_8011C290[];

/* Runs the state handler of a stage record: calls the function that the table D_8011C290 holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void func_80113858(StgFx *hdr) {
    StgRec *obj = (StgRec *)hdr;
    PS1_FN(StgFn, D_8011C290[obj->f08])(obj);
}

extern u8 D_8011C270[];
extern u8 D_8011C271[];
extern u16 D_8011C2A4[];
extern u16 D_8011C2A6[];

/* Effect initialisation: sets f08 = 1, f0E = 2, clears f09/f0A/f0B/f0F, sets f18 = 0x2E404040, f14 = 0x3D080029, f24 = 0x30, takes f22 and
 * f23 from D_8011C270/D_8011C271 by f0F, then gets the entry func_80036294(f0C), transforms a table offset (D_8011C2A4/D_8011C2A6 by f0D)
 * by that entry's matrix (ApplyMatrix), adds the entry's position and stores it in f1C/f1E/f20, and sets f28 = f0D * 10 + 0xA0. */
#ifdef NON_MATCHING
/* FUNCTIONAL: this C was MATCHING with the constant 2 parked in a local (D4) (devicelint); kept as the PC body, the PS1 build is INCLUDE_ASM. Its byte identity at commit 359cd9866 is the equivalence proof (no functest). */
void func_80113894(StgRec *rec)
{
    StgFx *fx = (StgFx *)rec;
    u8 *obj;
    SVECTOR in;
    StgPos pos;
    VECTOR out;
    MATRIX mtx;
    s32 *pz;
    s32 stride;

    fx->f08 = 1;
    fx->f0E = 2;
    fx->f0F = 0;
    stride = 2; /* a variable, not the literal: the literal folds the -1 into the table address */
    fx->f09 = 0;
    fx->f0A = 0;
    fx->f0B = 0;
    fx->f18 = 0x2E404040;
    fx->f14 = 0x3D080029;
    fx->f06 |= 0x20;
    fx->f22 = D_8011C270[fx->f0F * stride]; /* f0F is reread for the second table read; caching it in a local changes 12 lines and shrinks 476 to 472 B */
    fx->f23 = D_8011C271[fx->f0F * 2];
    fx->f24 = 0x30;
    obj = func_80036294((s8)fx->f0C);
    mtx = *(MATRIX *)(obj + (s8)fx->f0D * 0x20 + 0x1E8); /* PS1-layout */
    in.vx = D_8011C2A4[((s8)fx->f0D - 1) * stride];
    in.vy = 0;
    in.vz = D_8011C2A6[((s8)fx->f0D - 1) * stride];
    ApplyMatrix(&mtx, &in, &out);
    pos = *(StgPos *)(obj + (s8)fx->f0D * 8 + 0x180); /* PS1-layout */
    out.vx += pos.x;
    out.vy += pos.y;
    out.vz += pos.z;
    fx->f1C = out.vx;
    fx->f1E = out.vy;
    pz = &out.vz; /* reading vz through a pointer keeps its reload after the f28 store; out.vz directly loads it earlier */
    fx->f28 = (s8)fx->f0D * 10 + 0xA0;
    fx->f20 = *pz;
}
#else
INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text_8010C36C", func_80113894);
#endif

/* Decrements f28; when it reaches 0, sets f08 = 2 and f28 = 4. */
void func_80113A70(StgRec *arg0) {
    u32 temp_v0;

    temp_v0 = arg0->f28 - 1;
    arg0->f28 = temp_v0;
    if (temp_v0 == 0) {
        arg0->f08 = 2;
        arg0->f28 = 4;
    }
}

void func_80114250(u8);

/* Calls func_80114250 with the byte f28, decrements f28, and when it reaches 0 sets f08 = 3 and ORs
 * f00 with 2. */
void func_80113A9C(StgRec *arg0) {
    s32 temp_v0;

    func_80114250((u8)arg0->f28);
    temp_v0 = (s32)arg0->f28 - 1;
    arg0->f28 = temp_v0;
    if (temp_v0 == 0) {
        arg0->f08 = 3;
        arg0->f00 = (u8)(arg0->f00 | 2);
    }
}

/* Decrements f0E. When it reaches 0: f0E = 2, f0F++, sets the bytes +0x22 and +0x23 to
 * D_8011C270[(s8)f0F * 2] and D_8011C271[(s8)f0F * 2], sets the word at +0x18 to 0x2E808080 only
 * when (s8)f0F is 2, and sets the word at +0x14 to 0x3D480009. Always adds 1 to the halfword f24,
 * and sets f08 = 4 when (s8)f0F is 0xB. */
void func_80113AF4(StgRec *arg0) {
    u8 temp_v0;
    u8 temp_v0_2;

    temp_v0 = arg0->f0E - 1;
    arg0->f0E = temp_v0;
    if (((u32)temp_v0 << 0x18) == 0) {
        arg0->f0E = 2;
        temp_v0_2 = arg0->f0F + 1;
        arg0->f0F = temp_v0_2;
        *((u8 *)arg0 + 0x22) = D_8011C270[((s32)((u32)temp_v0_2 << 0x18)) >> 0x17]; /* PS1-layout */
        *((u8 *)arg0 + 0x23) = D_8011C271[(s8)arg0->f0F * 2]; /* PS1-layout */
        if ((s8)arg0->f0F == 2) {
            *(u32 *)&arg0->pos.z = 0x2E808080;
        }
        *(u32 *)&arg0->pos = 0x3D480009;
    }
    *(u16 *)&arg0->f24 = (u16)(*(u16 *)&arg0->f24 + 1);
    if ((s8)arg0->f0F == 0xB) {
        arg0->f08 = 4;
    }
}

/* Decrements f0E; when it reaches 0, calls func_80031988(arg0). */
void func_80113BA4(StgRec *arg0) {
    u8 temp_v0;

    temp_v0 = arg0->f0E - 1;
    arg0->f0E = temp_v0;
    if (((u32)temp_v0 << 0x18) == 0) {
        func_80031988((u8 *)arg0);
    }
}

extern u32 D_8011C2B0[];

/* Runs the state handler of a stage record: calls the function that the table D_8011C2B0 holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void func_80113BE0(StgFx *hdr) {
    StgRec *obj = (StgRec *)hdr;
    PS1_FN(StgFn, D_8011C2B0[obj->f08])(obj);
}

/* Sets f08 = 1, f18 = 0x2EC0C0C0, f14 = 0x3D08002E, f0E = 0x10, f22 = 0xE0, f09, f0A and f0F = 0,
 * f23 = 0x60, f0B = f0D, then f0D = (s8)f0D * 6 + 8. */
void func_80113C1C(StgRec *rec) {
    StgFx *fx = (StgFx *)rec;

    fx->f08 = 1;
    fx->f18 = 0x2EC0C0C0;
    fx->f14 = 0x3D08002E;
    fx->f0E = 0x10;
    fx->f22 = 0xE0;
    fx->f09 = 0;
    fx->f0A = 0;
    fx->f0F = 0;
    fx->f23 = 0x60;
    fx->f0B = fx->f0D;
    fx->f0D = (s8)fx->f0D * 6 + 8;
}

/* A 2-byte entry of the table at 0x28 of the record (PS1-layout, 12 entries). */
typedef struct {
    u8 a;           /* 0x00 */
    u8 b;           /* 0x01 */
} Stg113C84Slot;
PS1_LAYOUT(Stg113C84Slot, 2);

/* Decrements f0D; only when it reaches 0: sets f08 = 2 and ORs kind with 2. When D_800C4C50 is not
 * 7 it takes ang = ((rand() & 0xF) + 0x10) << 6, h = ((rand() & 7) + 0xD) << 7, dy = rsin(h) * 0x4B
 * >> 8, a radius of rcos(h) * 0x4B >> 8 and f24 = 0x32; otherwise ang = (rand() & 0x1F) << 6, h =
 * ((rand() & 7) + 0xC) << 7, scale 0x19 with >> 6 and f24 = 0x64. Then with t = func_80036294(f0C):
 * f1C = t.pos.x + (rcos(ang) * radius >> 0xC), f20 = t.pos.z + (rsin(ang) * radius >> 0xC), f1E =
 * t.pos.y + dy; fills the 12 two-byte entries at +0x28 with (rand() & 0x1F, (rand() & 7) + 0xC);
 * then, when f0B has the mask 0x01, calls func_8001A008(0xA4, 0, 0) if rand() & 1 is nonzero, else
 * (0xA5, 0, 0); when it lacks that mask, calls func_8001A008(0xA4, 0, 0) if (rand() & 0xF) is 0. */
void func_80113C84(StgRec *rec) {
    StgFx *arg0 = (StgFx *)rec;
    StgMove *t;
    Stg113C84Slot *slot;
    u32 i;
    s32 ang;
    u32 dy;
    u8 cnt;
    u32 h; /* one variable for the angle and then the horizontal radius, built in steps: a single expression takes the value through v0 first */

    slot = (Stg113C84Slot *)((u8 *)arg0 + 0x28); /* PS1-layout */
    cnt = arg0->f0D - 1;
    arg0->f0D = cnt;
    if (((u32)cnt << 0x18) == 0) { /* the original tests the shifted byte (sll 24), not a masked compare */
        arg0->f08 = 2;
        arg0->kind |= 2;
        /* the redundant scene condition is kept: its plain equivalent D_800C4C50 != 7 changes eight lines */
        if ((D_800C4C50 == 5) || (D_800C4C50 != 7)) {
            ang = (u32)((rand() & 0xF) + 0x10) << 6;
            h = rand() & 7;
            h += 0xD;
            h <<= 7;
            dy = (u32)(rsin(h) * 0x4B) >> 8;
            h = (u32)(rcos(h) * 0x4B) >> 8;
            arg0->f24 = 0x32;
        } else {
            ang = (u32)(rand() & 0x1F) << 6;
            h = rand() & 7;
            h += 0xC;
            h <<= 7;
            dy = (u32)(rsin(h) * 0x19) >> 6;
            h = (u32)(rcos(h) * 0x19) >> 6;
            arg0->f24 = 0x64;
        }
        t = (StgMove *)func_80036294(*(s8 *)&arg0->f0C);
        arg0->f1C = *(u16 *)&t->pos.x + (rcos(ang) * (s16)h >> 0xC);
        arg0->f20 = *(u16 *)&t->pos.z + (rsin(ang) * (s16)h >> 0xC);
        arg0->f1E = *(u16 *)&t->pos.y + dy;
        for (i = 0; i < 0xC; i++) {
            slot[i].a = rand() & 0x1F;
            slot[i].b = (rand() & 7) + 0xC;
        }
        if (arg0->f0B & 1) {
            if (rand() & 1) {
                func_8001A008(0xA4, 0, 0);
            } else {
                func_8001A008(0xA5, 0, 0);
            }
        } else if (!(rand() & 0xF)) {
            func_8001A008(0xA4, 0, 0);
        }
    }
}

void func_80114060(StgFx *, s32, s32);

/* Adds rcos(0) * 0xA >> 0xC to the halfword f1C and rsin(0) * 0xA >> 0xC to f20, increments f0D and
 * f0F, adds 8 to f24, decrements f0E, and with n = (s8)f0E sets f18 = 0x2E000000 + n * 0xC0000 + n
 * * 0xC00 + n * 0xC and calls func_80114060(arg0, f18, n * 0xC). When (s8)f0E is then 0, sets f08 =
 * 3 and clears the mask 0x02 of kind. */
void func_80113EC8(StgRec *rec) {
    StgFx *arg0 = (StgFx *)rec;
    s32 dy;
    s32 step;
    s32 life;
    s32 n;
    s32 m;
    s32 color;

    arg0->f1C = (u16)arg0->f1C + (rcos(0) * 0xA >> 0xC);
    dy = rsin(0) * 0xA >> 0xC;
    step = arg0->f0D;
    step = step + 1;
    life = (u8)arg0->f0F; /* the original loads f0F zero-extended (lbu), as func_80113FBC */
    life = life + 1;
    arg0->f20 = (u16)arg0->f20 + dy;
    arg0->f0E = arg0->f0E - 1;
    n = (s8)arg0->f0E; /* the original sign-extends the counter (sll/sra 24) before scaling; without the cast it differs by 3 lines and the function shrinks from 244 to 240 bytes */
    m = n * 0xC;
    /* term order kept: other orders of the same sum put the constant on a different term or swap the shifts (2 to 17 differing lines) */
    color = 0x2E000000 + (n * 0xC0000) + (n * 0xC00) + m;
    arg0->f18 = color;
    arg0->f0D = step;
    arg0->f0F = life;
    arg0->f24 = (u16)arg0->f24 + 8;
    func_80114060(arg0, color, m);
    if ((s8)arg0->f0E == 0) {
        arg0->f08 = 3;
        arg0->kind &= 0xFD;
    }
}

/* Adds rcos(0) * 0xA >> 0xC to the halfword f1C and rsin(0) * 0xA >> 0xC to f20, increments f0D and
 * decrements f0F (read as u8), calls func_80114060(fx, f0D, f0F) with the new values, and calls
 * func_80031988(fx) when f0F is then 0. */
void func_80113FBC(StgRec *rec) {
    StgFx *fx = (StgFx *)rec;
    s32 dy;
    s32 step;
    s32 life;

    fx->f1C = (u16)fx->f1C + (rcos(0) * 0xA >> 0xC);
    /* dy is evaluated here: inlining it moves the rsin call after the counter loads, changes 31 listing lines and grows the function from 164 to 188 bytes */
    dy = rsin(0) * 0xA >> 0xC;
    /* load and add kept as separate statements: folding either into one expression changes 4 lines of the schedule */
    step = fx->f0D;
    step = step + 1;
    life = (u8)fx->f0F; /* the original loads f0F zero-extended (lbu); without the cast it differs by 1 line */
    life = life - 1;
    fx->f20 = (u16)fx->f20 + dy;
    fx->f0D = step;
    fx->f0F = life;
    func_80114060(fx, step, life);
    if (fx->f0F == 0) {
        func_80031988((u8 *)fx);
    }
}


/* Emits 12 flat quads (one primitive each) around the effect's centre: the angle pairs of the table at +0x28 pick a point on a sphere of
 * radius 0x64 + 2 * f0D, the colour is f0F * 6 in all three bytes, and the texture word depends on the scene byte D_800C4C50 (7: +0x82, else +0x50).
 * FUNCTIONAL: 472 B against the 496 B of the original; the original holds a zero in a spare register and spills the table pointer. */
#ifdef NON_MATCHING
void func_80114060(StgFx *fx, s32 a1, s32 a2) {
    u8 *ang;
    u32 *packet;
    StgPos pos;
    u32 i;
    u32 c;
    s32 radius;
    s32 sy;
    s16 h;
    u32 a;
    u32 b;

    PS1_RESIDUE(pos.w); /* never written: the primitive copies the whole word */
    ang = (u8 *)fx + 0x28; /* PS1-layout: the 12 angle pairs of the record */
    c = (u8)(fx->f0F * 6);
    radius = (s8)fx->f0D * 2 + 0x64;
    i = 0;
    do {
        a = ang[(i & 0xFF) * 2 + 1] << 7;
        sy = rsin(a) * radius >> 12;
        h = rcos(a) * radius >> 12;
        b = ang[(i & 0xFF) * 2] << 7;
        pos.x = fx->f1C + (rcos(b) * h >> 12);
        pos.z = fx->f20 + (rsin(b) * h >> 12);
        pos.y = fx->f1E + sy;
        packet = func_8002D464();
        packet[1] = (c << 16) | (c << 8 | 0x2E000000) | c;
        packet[3] = 0x3D480040;
        packet[5] = 0x4E005F;
        packet[7] = 0x1F40;
        packet[9] = 0x1F5F;
        packet[2] = *(u32 *)&pos.x;     /* PS1-layout: x, y */
        packet[4] = *(u32 *)&pos.z;     /* PS1-layout: z, w */
        if (D_800C4C50 != 7) {
            packet[6] = (s8)fx->f0D + 0x50;
        } else {
            packet[6] = (s8)fx->f0D + 0x82;
        }
        i++;
        packet[8] = 0;
    } while ((i & 0xFF) < 0xC);
}
#else
INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text_8010C36C", func_80114060);
#endif

/* The display buffer D_80098934 points at (PS1-layout, partial): its ordering table head at 0x74. */
typedef struct {
    u8 pad0[0x74];
    u32 ot;
} StgDB;
PS1_LAYOUT(StgDB, 0x78);
extern u32 D_80098934[];

/* A full-screen tile (TILE, 0x10 bytes) of grey level shade << 5, and the draw-mode word (DR_MODE) at +0x28, both linked
 * into the display buffer's ordering-table head (0x74) with addPrim. Argument: shade, the grey level in steps of 32
 * (grey = shade << 5, stored in all three colour bytes). Scratchpad word 0x70 is the primitive pointer: it is advanced by 0x28
 * for the two primitives. No return value. The caller's purpose is not read here, so the name stays func_. */
void func_80114250(u8 shade) {
    TILE *tile;
    DR_MODE *dm;
    StgDB *db;
    u8 *base;
    s32 grey;

    grey = shade << 5;
    tile = PS1_P(TILE, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x70)));
    setlen(tile, 3);
    tile->code = 0x60;
    tile->w = 0x140;
    tile->y0 = 0;
    tile->x0 = 0;
    tile->h = 0xF0;
    tile->b0 = tile->g0 = tile->r0 = grey; /* chained: setRGB0(tile, grey, grey, grey) is 12 differing lines */
    tile->code |= 2;
    base = PS1_P(u8, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x70)));
    dm = (DR_MODE *)(base + 0x28); /* PS1-layout */
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x70)) = PS1_A(dm);
    SetDrawMode(dm, 0, 0, 0x2F, 0);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x70)) += 0x28;
    db = PS1_P(StgDB, D_80098934[0]);
    addPrim(&db->ot, tile);
    addPrim(&db->ot, dm);
}

extern u32 D_8011C588[];

/* Runs the state handler of a stage record: calls the function that the table D_8011C588 holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void func_80114374(ObjHdr *hdr) {
    StgRec *obj = (StgRec *)hdr;
    PS1_FN(StgFn, D_8011C588[obj->f08])(obj);
}

extern u32 D_8011C478[]; /* the animation script addresses */
extern u8 D_800AD168[]; /* main's image-word table */
s32 func_801146A8(StgAnim *a);

/* Sets script and entry to D_8011C478[script_id] (byte +3), entry_ticks to the byte at +2 of that
 * entry, ticks_shown to 0 and cur_image to the address D_800AD168 + 2 * (byte +0 + (byte +1 << 8))
 * of the script's first entry. Calls func_800319F4(h) when func_801146A8 returns nonzero; always
 * sets f08 = 1. */
void Stg_anim_start(StgRec *h) {
    ((StgAnim *)h)->script = ((StgAnim *)h)->entry = D_8011C478[((StgAnim *)h)->script_id];
    ((StgAnim *)h)->entry_ticks = PS1_P(StgAnimCmd, ((StgAnim *)h)->entry)->dur;
    ((StgAnim *)h)->ticks_shown = 0;
    ((StgAnim *)h)->cur_image = PS1_A(D_800AD168) + (PS1_P(StgAnimCmd, ((StgAnim *)h)->script)->lo + ((u32)PS1_P(StgAnimCmd, ((StgAnim *)h)->script)->hi << 8)) * 2;
    if (func_801146A8((StgAnim *)h) != 0) {
        func_800319F4((u8 *)h);
    }
    ((StgAnim *)h)->f08 = 1;
}

void Stg_anim_palette_step(StgRec *);
/* Increments f0D; when f0C < (s8)f0D, calls func_801146A8 and, when it returns nonzero,
 * func_800319F4. Always then calls Stg_anim_palette_step. */
void func_8011444C(StgRec *arg0) {
    arg0->f0D++;
    if (arg0->f0C < (s8)arg0->f0D) {
        if (func_801146A8((StgAnim *)arg0)) {
            func_800319F4((u8 *)arg0);
        }
    }
    Stg_anim_palette_step(arg0);
}

extern u16 D_8011C4E4[];
extern u16 D_8011C4E6[];
extern u16 D_8011C4E8[];

/* Per-frame step of an animation slot (called by func_8011444C): the script number (byte +3) selects a row of three halfwords in D_8011C4E4: the index of the first
 * halfword of the slot's area in main's image-word table D_800AD168, the number of halfwords, and a blend flag. With the flag set every halfword of the image at the address
 * in +0x14 is blended toward the one at the address in +0x18: each 5-bit channel moves by ticks_shown of entry_ticks, and the result is stored with bit 15 set. With the flag clear
 * the halfwords at the address in +0x14 are copied into the area in blocks of 32 bytes (func_800176DC), only when the tick ticks_shown is 0. */
#ifdef NON_MATCHING
/* FUNCTIONAL: this C was MATCHING with the colour built by two stores to one halfword (red and green with bit 15, then blue ORed in) where the original makes one sh: an intermediate store, a device the shared-frame-slot ruling does not excuse (devsweep2 r2 review P2; the one-store forms tried leave 19-23 lines differing); kept as the PC body, the PS1 build is INCLUDE_ASM. Its byte identity at commit 234147bea is the equivalence proof (no functest). */
void Stg_anim_palette_step(StgRec *rec) {
    /* unused frame slot shared with the sibling functions st00:Stg_anim_palette_step, st08:Stg_anim_palette_step, st0b:Stg_anim_palette_step (in other stage overlays): the same 48 B frame, registers saved at sp+40, unused local area sp+16..39, sp+44..47 */
    s32 pad[4]; /* the original keeps 16 unused bytes of frame */
    s32 i;
    s32 first_word;
    s32 red;
    s32 green;
    s32 blue;
    s32 word_count;
    s32 prev_color;
    s32 next_color;

    first_word = D_8011C4E4[((StgAnim *)rec)->script_id * 3];
    word_count = D_8011C4E6[((StgAnim *)rec)->script_id * 3];
    if (D_8011C4E8[((StgAnim *)rec)->script_id * 3] != 0) {
        for (i = 0; i < word_count; i++) {
            prev_color = PS1_P(u16, ((StgAnim *)rec)->prev_image)[i];
            next_color = PS1_P(u16, ((StgAnim *)rec)->cur_image)[i];
            red = (prev_color & 0x1F) + ((next_color & 0x1F) - (prev_color & 0x1F)) * ((StgAnim *)rec)->ticks_shown / ((StgAnim *)rec)->entry_ticks;
            green = ((prev_color & 0x3E0) >> 5) + (((next_color & 0x3E0) >> 5) - ((prev_color & 0x3E0) >> 5)) * ((StgAnim *)rec)->ticks_shown / ((StgAnim *)rec)->entry_ticks;
            blue = ((prev_color & 0x7C00) >> 10) + (((next_color & 0x7C00) >> 10) - ((prev_color & 0x7C00) >> 10)) * ((StgAnim *)rec)->ticks_shown / ((StgAnim *)rec)->entry_ticks;
            /* matching form: the original makes one final halfword store; the colour is built by two stores to the same halfword (red and green with bit 15, then blue) */
            ((u16 *)D_800AD168)[first_word + i] = red | ((s32)((u32)green << 5) | ~0x7FFF);
            ((u16 *)D_800AD168)[first_word + i] = ((u16 *)D_800AD168)[first_word + i] | (s32)((u32)blue << 10);
        }
    } else if (((StgAnim *)rec)->ticks_shown == 0) {
        func_800176DC(PS1_P(u16, ((StgAnim *)rec)->prev_image), (u16 *)D_800AD168 + first_word, word_count / 16);
    }
}
#else
INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text_8010C36C", Stg_anim_palette_step);
#endif

/* Saves cur_image to prev_image and reads the signed control byte at +3 of the entry. When it is -1
 * and entry_ticks equals ticks_shown, returns -1 at once; when it is below -1, sets entry to script
 * + (ctl & 0x7F) * 4; when it is >= 0, advances entry by 4; when it is -1 with the ticks unequal,
 * entry is left as is. Then reloads from entry: entry_ticks = byte +2, ticks_shown = 0, cur_image =
 * D_800AD168 + 2 * (byte +0 + (byte +1 << 8)); returns 0. */
s32 func_801146A8(StgAnim *a) {
    StgAnimCmd *c;
    s8 ctl; /* s8: an s32 gives 9 differing lines (180 -> 172 B) */
    c = PS1_P(StgAnimCmd, a->entry);
    a->prev_image = a->cur_image;
    ctl = c->ctl;
    if (ctl < 0) {
        if (ctl == -1) {
            if (a->entry_ticks == a->ticks_shown) {
                return -1;
            }
        } else {
            a->entry = a->script + (ctl & 0x7F) * 4;
        }
    } else {
        a->entry = a->entry + 4;
    }
    c = PS1_P(StgAnimCmd, a->entry);
    a->entry_ticks = c->dur;
    a->ticks_shown = 0;
    a->cur_image = PS1_A(D_800AD168) + (c->lo + (c->hi << 8)) * 2;
    return 0;
}

extern s8 Game_stage;
extern u32 D_8011C590[];
/* With base = 5 when Game_stage is not 2, else 0: five times (i = 0..4) calls func_800316BC(); when
 * it returns non-NULL sets f2 = 6, kind = 1, f3 = i, f0D = 0, f0C = 0, f0F = 1 and f1C =
 * func_8003AC24(D_8011C590[i + base]), and copies the mask 0x20 of f06 from arg0 into the new
 * record's f06 only when arg0's f06 has it. After the loop calls func_800319F4(arg0). */
void func_8011475C(StgRec *arg0) {
    StgFxNode *fx;
    s32 i;
    s32 base;
    u32 key;

    base = -(Game_stage != 2) & 5;
    for (i = 0; i < 5; i++) {
        fx = (StgFxNode *)func_800316BC();
        if (fx != NULL) {
            fx->f2 = 6;
            fx->kind = 1;
            fx->f3 = i;
            fx->f0D = 0;
            fx->f0C = 0;
            fx->f0F = 1;
            key = D_8011C590[i + base];
            fx->f1C = func_8003AC24(key);
            if (arg0->f06 & 0x20) {
                fx->f06 |= 0x20;
            }
        }
    }
    func_800319F4((u8 *)arg0);
}

s32 *func_8002DC84(s32 *arg0, s32 arg1, s32 arg2, s32 arg3);
u8 *func_8002DD1C(u8 *arg0, u32 arg1, s32 arg2);
void func_8002DE04(s32 (*arg0)[2], s32 arg1, s32 *arg2);
/* Calls func_8002DC84(sp18, f1C, 0, 4) and func_8002DD1C(sp10, sp18[2], 0), increments the byte f0C
 * and with t = (f0C & 0x18) * 8 stores t + 6, t + 1, t + 0x3D and t + 0x3F into the bytes 0, 2, 4
 * and 6 of sp10, then calls func_8002DE04 on the address sp18[2], 0 and sp10. */
void func_80114854(StgRec *arg0) {
    u8 sp10[8];
    s32 sp18[4];
    u8 temp_v0;
    s32 temp_v0_2;

    func_8002DC84(sp18, arg0->f1C, 0, 4);
    func_8002DD1C(sp10, sp18[2], 0);
    temp_v0 = (u8)arg0->f0C + 1;
    arg0->f0C = temp_v0;
    temp_v0_2 = (temp_v0 & 0x18) * 8;
    sp10[0] = temp_v0_2 + 6;
    sp10[2] = temp_v0_2 + 1;
    sp10[4] = temp_v0_2 + 0x3D;
    sp10[6] = temp_v0_2 + 0x3F;
    func_8002DE04((s32 (*)[2])PS1_P(s32, (u32)sp18[2]), 0, (s32 *)sp10);
}

extern u8 D_8011C5B8[];
extern u8 D_8011C5B9[];

/* Calls func_8002DC84(sp18, f1C, 0, 4) and func_8002DD1C(sp10, sp18[2], 0), increments the byte
 * f0C; when (s8)f0C equals D_8011C5B9[f0D * 2], increments f0D, clears f0C and sets f0D = 0 if it
 * reached 0xE. With t = D_8011C5B8[f0D * 2] * 0x30 stores t + 1, t + 0x2E, t + 1 and t + 0x2E into
 * the bytes 0, 2, 4 and 6 of sp10, then calls func_8002DE04 on the address sp18[2], 0 and sp10. */
void func_801148E0(StgRec *arg0) {
    u8 sp10[8];
    s32 sp18[4];
    u8 temp_v0;
    s32 temp_v0_2;

    func_8002DC84(sp18, arg0->f1C, 0, 4);
    func_8002DD1C(sp10, sp18[2], 0);
    temp_v0 = (u8)arg0->f0C + 1;
    arg0->f0C = temp_v0;
    if ((s8)temp_v0 == D_8011C5B9[arg0->f0D * 2]) {
        arg0->f0D = arg0->f0D + 1;
        arg0->f0C = 0;
        if (arg0->f0D == 0xE) {
            arg0->f0D = 0;
        }
    }
    temp_v0_2 = D_8011C5B8[arg0->f0D * 2] * 0x30;
    sp10[0] = temp_v0_2 + 1;
    sp10[2] = temp_v0_2 + 0x2E;
    sp10[4] = temp_v0_2 + 1;
    sp10[6] = temp_v0_2 + 0x2E;
    func_8002DE04((s32 (*)[2])PS1_P(s32, (u32)sp18[2]), 0, (s32 *)sp10);
}

extern u8 D_8011C5D5[];

/* Like func_801148E0 with the last argument of func_8002DC84 = 5, the compare against
 * D_8011C5D5[f0D * 2] and the f0D wrap at 5. With t = D_8011C5B8[f0D * 2] * 0x30 stores t + 0x2E, t
 * + 0x2E, t + 1 and t + 1 into the bytes 0, 2, 4 and 6 of sp10, then calls func_8002DE04 on the
 * address sp18[2], 0 and sp10. */
void func_801149C0(StgRec *arg0) {
    u8 sp10[8];
    s32 sp18[4];
    u8 temp_v0;
    s32 temp_v0_2;

    func_8002DC84(sp18, arg0->f1C, 0, 5);
    func_8002DD1C(sp10, sp18[2], 0);
    temp_v0 = (u8)arg0->f0C + 1;
    arg0->f0C = temp_v0;
    if ((s8)temp_v0 == D_8011C5D5[arg0->f0D * 2]) {
        arg0->f0D = arg0->f0D + 1;
        arg0->f0C = 0;
        if (arg0->f0D == 5) {
            arg0->f0D = 0;
        }
    }
    temp_v0_2 = D_8011C5B8[arg0->f0D * 2] * 0x30;
    sp10[0] = temp_v0_2 + 0x2E;
    sp10[2] = temp_v0_2 + 0x2E;
    sp10[4] = temp_v0_2 + 1;
    sp10[6] = temp_v0_2 + 1;
    func_8002DE04((s32 (*)[2])PS1_P(s32, (u32)sp18[2]), 0, (s32 *)sp10);
}

extern u8 D_8011C5E1[];

/* Like func_801148E0 with the last argument of func_8002DC84 = 6, the compare against
 * D_8011C5E1[f0D * 2] and the f0D wrap at 9. With t = D_8011C5B8[f0D * 2] * 0x30 (kept in a byte)
 * stores t, t + 0x2F, t and t + 0x2F into the bytes 0, 2, 4 and 6 of sp10, then calls func_8002DE04
 * on the address sp18[2], 0 and sp10. */
void func_80114AA0(StgRec *arg0) {
    u8 sp10[8];
    s32 sp18[4];
    u8 temp_v0;
    u8 temp_v0_2;

    func_8002DC84(sp18, arg0->f1C, 0, 6);
    func_8002DD1C(sp10, sp18[2], 0);
    temp_v0 = (u8)arg0->f0C + 1;
    arg0->f0C = temp_v0;
    if ((s8)temp_v0 == D_8011C5E1[arg0->f0D * 2]) {
        arg0->f0D = arg0->f0D + 1;
        arg0->f0C = 0;
        if (arg0->f0D == 9) {
            arg0->f0D = 0;
        }
    }
    temp_v0_2 = D_8011C5B8[arg0->f0D * 2] * 0x30;
    sp10[0] = temp_v0_2;
    sp10[2] = temp_v0_2 + 0x2F;
    sp10[4] = temp_v0_2;
    sp10[6] = temp_v0_2 + 0x2F;
    func_8002DE04((s32 (*)[2])PS1_P(s32, (u32)sp18[2]), 0, (s32 *)sp10);
}

extern u8 D_8011C5F4[24];  /* 12 pairs of bytes: a cell number 0..35 and a duration in frames */
extern u8 D_8011C5F5[23];  /* PS1-layout: the same table from its first duration (the symbol the original reads them through); the match needs this separate symbol */

/* Object handler: steps through the table of (cell, duration) pairs, then draws two rectangles of the 6-column cell grid (40 pixel pitch) selected by the current cell. */
void func_80114B80(StgRec *arg0) {
    s32 sp10[4];
    u8 sp20[8];
    u8 temp_v0;
    u8 cell;
    s32 x;
    s32 y;

    temp_v0 = (u8)arg0->f0C + 1;
    arg0->f0C = temp_v0;
    if ((s8)temp_v0 == D_8011C5F5[arg0->f0D * 2]) {
        arg0->f0D = arg0->f0D + 1;
        arg0->f0C = 0;
        if (arg0->f0D == 0xC) {
            arg0->f0D = 0;
        }
    }
    cell = D_8011C5F4[arg0->f0D * 2];
    x = cell % 6 * 0x28;
    y = cell / 6 * 0x28;
    func_8002DC84(sp10, arg0->f1C, 0, 7);
    func_8002DD1C(sp20, sp10[2], 0);
    sp20[0] = x + 0x23;
    sp20[2] = x + 0x26;
    sp20[4] = x + 4;
    sp20[6] = x + 1;
    sp20[1] = y + 0x54;
    sp20[3] = y + 0x67;
    sp20[5] = y + 0x54;
    sp20[7] = y + 0x67;
    func_8002DE04((s32 (*)[2])PS1_P(s32, (u32)sp10[2]), 0, (s32 *)sp20);
    func_8002DD1C(sp20, sp10[2], 1);
    sp20[0] = x + 0x20;
    sp20[2] = x + 0x23;
    sp20[4] = x + 7;
    sp20[6] = x + 4;
    sp20[1] = y + 0x41;
    sp20[3] = y + 0x54;
    sp20[5] = y + 0x41;
    sp20[7] = y + 0x54;
    func_8002DE04((s32 (*)[2])PS1_P(s32, (u32)sp10[2]), 1, (s32 *)sp20);
}

void func_80114D30(void) {}

void func_8011475C(StgRec *arg0);
extern u32 D_8011C60C[];

/* When the signed byte at +0x0F is 0, calls func_8011475C(h) and returns; otherwise calls the
 * handler D_8011C60C[f03] with h. */
void func_80114D38(ObjHdr *h) {
    if (*(s8 *)((u8 *)h + 0x0F) /* PS1-layout */ == 0) {
        func_8011475C((StgRec *)h);
        return;
    }
    PS1_FN(StgFn, D_8011C60C[((StgRec *)h)->f03])((StgRec *)h);
}

extern u32 D_8011C620[];

/* Runs the state handler of a stage record: calls the function that the table D_8011C620 holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void func_80114D94(ObjHdr *hdr) {
    StgRec *obj = (StgRec *)hdr;
    PS1_FN(StgFn, D_8011C620[obj->f08])(obj);
}

extern s32 D_800989FC;
extern u32 D_800C1C84[];
extern u32 D_8011C630[];

/* When f09 is 0: returns if D_800C4C48[0] is nonzero; otherwise clears the halfword at D_800C1C84,
 * ORs f06 with 0x20 and switches on the byte D_800989FC: 1, 2, 3 set f03 = 0, 1, 2; any other value
 * sets f08 = 3 and returns. Then sets f1C = 0, state = 0, f0B = 0 and increments f09. Whenever it
 * gets to the end (also when f09 was not 0) calls the handler D_8011C630[f03] with arg0. */
void func_80114DD0(StgRec *arg0) {
    if (arg0->f09 == 0) {
        if (D_800C4C48[0] != 0) {
            return;
        }
        *(s16 *)D_800C1C84 = 0;
        arg0->f06 = (u8) (arg0->f06 | 0x20);
        switch (*(u8 *)&D_800989FC) {
        case 1:
            arg0->f03 = 0;
            break;
        case 2:
            arg0->f03 = 1;
            break;
        case 3:
            arg0->f03 = 2;
            break;
        default:
            arg0->f08 = 3;
            return;
        }
        arg0->f1C = 0;
        arg0->state = 0;
        arg0->f0B = 0;
        arg0->f09 = (u8) (arg0->f09 + 1);
    }
    PS1_FN(StgFn, D_8011C630[arg0->f03])(arg0);
}

extern u32 D_8011C63C[];

/* Calls the handler D_8011C63C[f3] with the record. */
void func_80114EC4(StgRec *h) {
    StgFx *arg0 = (StgFx *)h;
    PS1_FN(StgFxFn, D_8011C63C[arg0->f3])(arg0);
}

void func_8001B2F0(s16 arg0);
void func_800423A0(u8 *);
extern s8 D_800C1B10;
extern s8 D_800C1B11;

/* Switch on f09. Case 0: calls func_800423A0 on the player, sets the player's f449 = 1 and its byte
 * +0x175 = 0, calls func_8001D854(0x10); when D_80098A58 has the mask 0x08000000 also calls
 * func_80053AA4(0) and Cd_enqueue_2(0, 1, 0); then func_80053A08(0, 0x10) and f09++. Case 1: when
 * D_80098A58 lacks the mask 0x08000000: calls func_8001A008(0x182, 0, 0) and func_8001B2F0(0x10),
 * sets the bytes D_800C1B10 = 0xA and D_800C1B11 = 0, f08 = 3, f09 = 0, state = 0, f0B = 0. */
void func_80114F00(StgRec *arg0) {
    PL_WORK *pl = (PL_WORK *)D_800B51B0;

    switch (arg0->f09) {
    case 0:
        func_800423A0((u8 *)pl);
        pl->f449 = 1;
        *((u8 *)pl + 0x175) = 0; /* PS1-layout */
        func_8001D854(0x10);
        if (D_80098A58 & 0x08000000) {
            func_80053AA4(0);
            Cd_enqueue_2(0, 1, 0);
        }
        func_80053A08(0, 0x10);
        arg0->f09 = arg0->f09 + 1;
        return;
    case 1:
        if (!(D_80098A58 & 0x08000000)) {
            func_8001A008(0x182, 0, 0);
            func_8001B2F0(0x10);
            D_800C1B10 = 0xA;
            D_800C1B11 = 0;
            arg0->f08 = 3;
            arg0->f09 = 0;
            arg0->state = 0;
            arg0->f0B = 0;
        }
        return;
    }
}

/* Hands the record `rec` back to the 0x24-byte actor pool at D_800A2D08: one call of func_800319F4, which marks its slot for deferred release (a pending bit, masked by the in-use word) and clears its first byte; func_80031AA4 frees the slot later. */
void func_80115014(StgRec *rec) {
    func_800319F4((u8 *)rec);
}

s32 func_80042238(u8 *);
void func_80115C24(StgRec *);
extern u32 D_80122B48;
extern u16 D_800C0F96[];

/* Switch on state, acting on the player D_800B51B0. Case 0: calls func_80115C24(arg0), sets the
 * player's pos, fix and rot to fixed values (pos.y -0x5C1, pos.z -0x100, rot.y 0x800, the rest 0
 * except fix.y 0xFA3F0000 and fix.z -0x1000000), ORs f00 with 3 and fBD with 0x40, copies pos, fix
 * and rot to pos2, fix2 and rot2, sets f76 = 1, f74 = 0, fC0 = D_80122B48 and state++. Case 1: when
 * func_80042238 on the player is nonzero, sets the player's kind = 3 and f09 = 0 and state++.
 * Case 2: the player's f09++ and state++. Case 3: sets D_800C0F96[0] = 0, the player's fBD to (fBD &
 * 0xBF) | 0x20, f08 = 1, f09 = 0, state = 0, f0B = 0. */
void func_80115034(StgRec *arg0) {
    PL_WORK *pl = (PL_WORK *)D_800B51B0;

    switch (arg0->state) {
    case 0:
        func_80115C24(arg0);
        pl->pos.y = -0x5C1;
        pl->pos.z = -0x100;
        pl->fix.y = 0xFA3F0000;
        pl->fix.z = -0x1000000;
        pl->pos.x = 0;
        pl->fix.x = 0;
        pl->rot.z = 0;
        pl->rot.x = 0;
        pl->rot.y = 0x800;
        pl->f00 |= 3;
        pl->fBD |= 0x40;
        pl->pos2 = pl->pos;
        pl->fix2 = pl->fix;
        pl->rot2 = pl->rot;
        pl->f76 = 1;
        pl->f74 = 0;
        pl->fC0 = D_80122B48;
        arg0->state += 1;
        break;
    case 1:
        if (func_80042238((u8 *)pl) != 0) {
            pl->kind = 3;
            pl->f09 = 0;
            arg0->state += 1;
        }
        break;
    case 2:
        pl->f09 += 1;
        arg0->state += 1;
        break;
    case 3:
        D_800C0F96[0] = 0;
        pl->fBD = (pl->fBD & 0xBF) | 0x20;
        arg0->f08 = 1;
        arg0->f09 = 0;
        arg0->state = 0;
        arg0->f0B = 0;
        break;
    }
}

/* Puts the player at a fixed spot: calls func_80115C24, sets the player's pos, fixed pos and rot (rot.y 0x800) and bits 0-1 of f00, copies
 * them to pos2/fix2/rot2, sets f76 = 1, f74 = 0 and fC0 = D_80122B48. Resets the record to f08 = 1 with f09, state and f0B cleared. */
#ifdef NON_MATCHING
/* FUNCTIONAL: this C was MATCHING with the rotation stored z, x, y only for the scheduler (D10); kept as the PC body, the PS1 build is INCLUDE_ASM. Its byte identity at commit 423a9d9c3 and the PC functest support equivalence. */
void func_80115274(StgRec *rec) {
    PL_WORK *pl = (PL_WORK *)D_800B51B0;

    func_80115C24(rec);
    pl->pos.y = -0x5C1;
    pl->pos.z = -0x100;
    pl->fix.y = 0xFA3F0000;
    pl->pos.x = 0;
    pl->fix.x = 0;
    pl->fix.z = -0x1000000;
    pl->rot.z = 0; /* matching: the rotation is stored z, x, y (coordinate order changes 12 lines, including the flag load scheduling) */
    pl->rot.x = 0;
    pl->rot.y = 0x800;
    pl->f00 |= 3;
    pl->pos2 = pl->pos;
    pl->fix2 = pl->fix;
    pl->rot2 = pl->rot;
    pl->f76 = 1;
    pl->f74 = 0;
    pl->fC0 = D_80122B48;
    rec->f08 = 1;
    rec->f09 = 0;
    rec->state = 0;
    rec->f0B = 0;
}
#else
INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text_8010C36C", func_80115274);
#endif

/* Puts the player at a fixed spot: calls func_80115C24, sets the player's pos, fixed pos and rot (rot.y 0x800) and bits 0-1 of f00, copies
 * them to pos2/fix2/rot2, sets f76 = 1, f74 = 0 and fC0 = D_80122B48. Resets the record to f08 = 1 with f09, state and f0B cleared. */
#ifdef NON_MATCHING
/* FUNCTIONAL: this C was MATCHING with the rotation stored z, x, y only for the scheduler (D10); kept as the PC body, the PS1 build is INCLUDE_ASM. Its byte identity at commit 423a9d9c3 and the PC functest support equivalence. */
void func_801153D0(StgRec *rec) {
    PL_WORK *pl = (PL_WORK *)D_800B51B0;

    func_80115C24(rec);
    pl->pos.y = -0x5C1;
    pl->pos.z = -0x100;
    pl->fix.y = 0xFA3F0000;
    pl->pos.x = 0;
    pl->fix.x = 0;
    pl->fix.z = -0x1000000;
    pl->rot.z = 0; /* matching: the rotation is stored z, x, y (coordinate order changes 12 lines, including the flag load scheduling) */
    pl->rot.x = 0;
    pl->rot.y = 0x800;
    pl->f00 |= 3;
    pl->pos2 = pl->pos;
    pl->fix2 = pl->fix;
    pl->rot2 = pl->rot;
    pl->f76 = 1;
    pl->f74 = 0;
    pl->fC0 = D_80122B48;
    rec->f08 = 1;
    rec->f09 = 0;
    rec->state = 0;
    rec->f0B = 0;
}
#else
INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text_8010C36C", func_801153D0);
#endif
