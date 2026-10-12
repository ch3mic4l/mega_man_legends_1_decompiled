#include "common.h"
#include "ps1ptr.h"
#include "ovl/stgrec.h"
#include "objhdr.h"
#include "stgqueue.h"
#include "stgspawn.h"
#include "actoranim.h"
#include "plwork.h"
#include "memmap.h"
#include "nearobj.h"
#include "stgturn.h"
#include "scene.h"
#include "actorhelpers.h"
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
void func_8010093C(StgRec *arg0);
INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text_80101130", func_80101130);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text_80101130", func_8010130C);

extern u32 D_8011AEF0[];

void func_8010147C(ObjHdr *h) {
    StgRec *arg0 = (StgRec *)h;
    StgMove *r = (StgMove *)arg0;

    PS1_FN(StgFn, D_8011AEF0[arg0->f09])(arg0);
    r->pos2 = r->pos;
    r->fix2 = r->fix;
    r->rot2 = r->rot;
    func_80032538(arg0);
    func_800334C4((u8 *)arg0);
}

void func_80101990(StgRec *arg0);
void func_8002F9EC(u8 *, u8 *);
void func_800322A8(u8 *, s32, s32);
extern u8 D_800C4C50;

void func_80101534(StgRec *arg0) {
    s32 mode = 0;

    arg0->f00 |= 2;
    switch (D_800C4C50) {
    case 0:
        arg0->f58 = 0x20;
        break;
    case 5:
        mode = 1;
        func_80101990(arg0);
        break;
    case 7:
        mode = 2;
        func_80101990(arg0);
        break;
    case 0xA:
        mode = 3;
        arg0->f58 = 0x40;
        break;
    }
    arg0->pos.y = -0x1F40;
    arg0->pos.x = 0;
    arg0->pos.z = 0;
    arg0->f09 = mode + 1;
    func_8002F9EC((u8 *)arg0, (u8 *)arg0 + 0x3 /* PS1-layout */);
    arg0->f158 = 0x02000200;
    *(u32 *)&arg0->f15C = 0x200;
    arg0->f15E = 0x4210;
    func_800322A8((u8 *)arg0, 0, 0);
}

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text_80101130", func_80101630);

extern s32 D_800C4C58;
extern s16 D_800BBCF8[];
extern u16 D_8011AF0C[];

void func_801016B4(StgRec *arg0) {
    u16 temp_a2;

    switch (D_800C4C58) {
    case 0x28:
    case 0x46:
    case 0xA:
        arg0->f0C = arg0->f0C + 1;
        break;
    case 0x5A:
    case 0x3C:
    case 0x19:
        arg0->f0C = 0;
        break;
    }
    temp_a2 = *(u16 *)MEMMAP_PTR(SCRATCHPAD(0x2));
    arg0->pos.y += D_800BBCF8[temp_a2 & 0x3F] >> 10;
    if (arg0->f0C != 0) {
        arg0->f58 += D_8011AF0C[temp_a2 & 3];
    }
}

void func_801017A0(StgRec *arg0) {
    if (D_800C4C58 < 0x18) {
        arg0->f58 -= 4;
        return;
    }
    if (D_800C4C58 < 0x38) {
        arg0->f58 += 6;
        arg0->pos.x += 0xA;
        return;
    }
    arg0->pos.x += 0x14;
}

void func_80101808(StgRec *arg0) {
    if (D_800C4C58 < 0x64) {
        arg0->pos.x += 0x10;
        return;
    }
    if (D_800C4C58 < 0x7C) {
        arg0->f58 -= 4;
        arg0->pos.x += 8;
        return;
    }
    arg0->pos.z -= 0x30;
}

void func_80101870(StgRec *arg0) {
    if (arg0->state == 0) {
        arg0->pos.y = -0x7D0;
        arg0->pos.x = 0;
        arg0->pos.z = -0x4B0;
        arg0->f54 = 0;
        arg0->f56 = 0;
        arg0->f58 = 0;
        arg0->state++;
    }
    arg0->pos.z -= 0x20;
}

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text_80101130", func_801018BC);

void func_80101990(StgRec *arg0) {
    StgFx *fx;
    u32 i;

    i = 0;
    do {
        fx = (StgFx *)func_80031618();
        if (fx != NULL) {
            fx->kind = 1;
            fx->f2 = 0x1A;
            fx->f3 = 1;
            fx->f0C = arg0->f01;
            fx->f0D = i;
        }
        i++;
    } while (i < 0x18);
}

u8 *func_80031418(void);
void func_80031824(u8 *arg0);
/* Takes a free object record (func_80031418; freed again with func_80031824 when the row count is 0 or above 6) and sets it up as a table owner: state 1, the type bytes
 * 0x12 and 2, the row count (arg1) at +0x8B, the owner's byte +1 at +0x8A and the constant 0x2E808080 at +0x98; each of the arg1 rows (0x80 bytes from +0x88) gets the tag 7 and
 * eight 0x10-byte entries from its +0x14 whose first word counts up from arg2 in steps of 8 per row (the same value across a row). Returns the record, or NULL. */
u8 *func_80101A14(StgRec *arg0, s8 arg1, s32 arg2) {
    u8 *p;
    u8 *a3;
    u8 *row;
    u8 *e;
    u32 n;
    u8 lvl;
    s32 i;
    u32 j;

    p = func_80031418();
    n = (u8)arg1;
    if (p == NULL) {
        return NULL;
    }
    if (n == 0 || n >= 7) {
        func_80031824(p);
        return NULL;
    }
    p[0] = 1; /* PS1-layout: this record is not a StgRec; the block at +0x88 holds n rows of 0x80 bytes, 8 entries of 0x10 bytes from +0x14 of the row */
    p[2] = 0x12;
    p[3] = 2;
    p[0x88] = 3; /* PS1-layout */
    p[4] = 0;
    *(u32 *)(p + 0xC) = 0; /* PS1-layout */
    *(u32 *)(p + 0x10) = 0; /* PS1-layout */
    p[0x89] = 0x3F; /* PS1-layout */
    p[6] |= 0x20;
    lvl = arg0->f01;
    a3 = p + 0x88; /* PS1-layout */
    p[0x8B] = arg1; /* PS1-layout */
    p[0x93] = 0; /* PS1-layout */
    *(u32 *)(p + 0x98) = 0x2E808080; /* PS1-layout */
    *(u32 *)(p + 0x94) = 0; /* PS1-layout */
    p[0x8A] = lvl; /* PS1-layout */
    i = 0;
    if (n != 0) {
        do {
            *(&a3[i & 0xFF] + 4) = 7; /* PS1-layout; codegen: the index added to the base first gives the target's addu operand order */
            j = 0;
            row = a3 + (((i & 0xFF) << 7) + 0x14); /* PS1-layout */
            do {
                e = row + ((j & 0xFF) << 4); /* PS1-layout */
                j += 1;
                *(s32 *)e = arg2; /* PS1-layout */
                e[4] = 0;
                e[5] = 0;
                *(s16 *)(e + 6) = 0;
            } while ((j & 0xFF) < 8);
            i += 1;
            arg2 += 8;
        } while ((i & 0xFF) < n);
    }
    return p;
}

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text_80101130", func_80101B58);

void func_80101D04(StgRec89 *arg0, s32 arg1) {
    arg0->f89 = arg1 & 0x3F;
}

extern u32 D_8011AF14[];
void func_80101D10(StgRec *arg0) {
    PS1_FN(StgFn2, D_8011AF14[arg0->f03])(arg0, &arg0->f88);
}

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text_80101130", func_80101D4C);
