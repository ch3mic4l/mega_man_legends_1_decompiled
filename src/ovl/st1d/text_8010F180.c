#include "nearobj.h"
#include "common.h"
#include "ps1ptr.h"
#include "memmap.h"
#include "ovl/stgrec.h"
#include "stgqueue.h"
#include "scene.h"
#include "objhdr.h"
#include "psyq/libc.h"
#include "plwork.h"
#include "actorhelpers.h"
void func_800322A8(u8 *, s32, s32);
void func_8010E068(u8 *);
void func_8010944C(u8 *);
void func_80031988(u8 *arg0);
void func_800319F4(u8 *arg0);
void func_80031A4C(u8 *arg0);
void func_800318D8(u8 *arg0);
void func_80031824(u8 *arg0);
void func_8003187C(u8 *arg0);
extern s8 D_800B5320;
extern s32 D_801140A4;
extern s32 D_80114244;
extern s32 D_801142A4;
extern s32 D_801142CC;
extern s32 D_8011430C;
extern s32 D_80114394;
void func_80100288(void);
extern s32 D_800989FC;
void func_80100460(void);
extern s8 D_800C1B62[];
extern s8 D_800C1B61[];
extern u32 D_80114A28[];
extern u8 D_800989F8[];
void func_80100470(void);
void func_8001E460(s32 arg0, s32 arg1, s32 arg2);
void func_801004C4(StgRec *h);
void func_80100554(StgRec *h);
void func_801005E4(StgRec *h);
void func_80100674(StgRec *arg0);
void func_8010067C(StgRec *arg0);
void func_80100684(StgRec *arg0);
extern u32 D_80114A68[];
void func_8010068C(ObjHdr *h);
void func_80100E38(StgRec *h);
extern u32 D_80114A80[];
void func_80100FE0(StgRec *arg0);
void func_8010253C(u8 *arg0);
void func_801027AC(StgRec *h);
extern u32 D_80114AA8[];
/* PS1-layout: the halfword at +0x430 counts frames up to 0x5A, then the byte at +0xAC is set to 4; before that the handler at
 * D_80114AA8[byte +9] runs on the record. */
void func_801029F4(StgRec *h);
void func_80102A84(StgRec *h);
void func_80102B08(StgRec *arg0);
extern u8 D_80114AB0[];
extern u8 D_80114AB2[];
extern u8 D_80114AB4[];
extern u8 D_80114AB6[];
/* PS1-layout: a table of 10-byte rows indexed by the byte at +0x438; the halfwords at +0x14, +0x18, +0x420 and +0x424 are set from
 * the rows, and the words at +0x1C and +0x20 from the halfwords at +0x14 and +0x16 (shifted up by 16). */
void func_80102D5C(u8 *arg0);
s32 rsin(s32);
s32 rcos(s32);
/* PS1-layout: the halfword at +0x56 advances by +0x426 (masked to 12 bits); the halfwords at +0x14 and +0x18 are +0x420 and +0x424
 * moved by the sine and cosine of the angle at +0x428 scaled by +0x42A, and the words at +0x1C, +0x20 and +0x24 are the halfwords
 * at +0x14, +0x16 and +0x18 shifted up by 16. */
void func_80102E10(u8 *arg0);
void func_80102EC0(u8 *arg0);
void func_80105B78(u8 *arg0);
extern u32 D_80114C88[];
void func_80051B68(u8 *rec, s32 kind, s32 arg, u32 val);
void func_80107EB8(StgRec *arg0);
void func_8010911C(u8 *arg0);
void func_80109590(StgRec *arg0);
void func_80109BF4(StgRec *arg0);
extern u32 D_80114D14[];
void func_80109D7C(StgRec *arg0);
void func_80109E60(StgRec *arg0);
void func_80109E7C(StgRec *arg0);
void func_80109EA4(StgRec *arg0);
void func_8010A41C(StgRec *arg0);
void func_8010AA80(StgRec *);
void func_8010B5B4(u8 *arg0);
extern u32 D_80114D68[];
void func_8010B6BC(StgRec *arg0);
void func_80032304(u8 *, s32, s32);
void func_8010B6F8(StgRec *arg0);
void func_8010B75C(StgRec *arg0);
extern u32 D_80114DC0[];
typedef struct {
    u8 b[8];
} Bytes8U; /* unaligned-capable 8-byte copy unit */
/* PS1-layout: the 8 bytes at +0x14 go to +0x2C and the 8 at +0x54 to +0x5C (unaligned), the words at +0x1C..+0x28 to +0x34..+0x40,
 * the halfword at +0x15E is 0x4210, the one at +0x3B2 a random value, the handler at D_80114DC0[byte +8] runs on the record, and
 * the word at +0x350 is cleared. */
void func_8010B8D0(ObjHdr *h);
void func_8010BE74(StgRec *h);
void func_80047148(void *, void *);
extern u8 D_80114DF0[];
extern u8 D_80114DF1[];
void func_8010C84C(StgRec *r);
void func_8010D084(u8 *arg0);
void func_8010DD38(u8 *arg0);
void func_8010E0F0(StgRec *arg0);
void func_8010E1AC(StgRec *arg0);
/* PS1-layout: the halfword at +0x56 steps 0x80 toward the one at +0x380 (then it is masked to 12 bits); when they meet, the
 * halfword at +0x44 is set to 0x80 and the byte at +0xAC to 1. */
void func_8010E1DC(u8 *arg0);
void func_8010E804(StgRec *arg0);
extern u32 D_80114EA8[];
void func_8010E98C(StgRec *arg0);
void func_8010EA70(StgRec *arg0);
void func_8010EA8C(StgRec *arg0);
void func_8010EAB4(StgRec *arg0);
void func_8010F02C(StgRec *arg0);
void func_8010F110(StgRec *arg0);
INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text_8010F180", func_8010F180);

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text_8010F180", func_8010F454);

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text_8010F180", func_8010F4DC);

void func_8010F5DC(StgRec *arg0) {
    u8 *temp_s1;
    u8 *temp_s2;

    temp_s2 = (u8 *)arg0 + 0x348; /* PS1-layout */
    temp_s1 = (u8 *)arg0 + 0x64; /* PS1-layout */
    if (*(u16 *)&arg0->f1DA & 1) {
        arg0->fAC = 0xD;
        func_800322A8((u8 *)arg0, 0xD, 0);
        arg0->f0E = 0;
        *(u16 *)&arg0->f380 = *(u16 *)&arg0->f56;
    } else {
        arg0->fAC = 0xE;
        func_800322A8((u8 *)arg0, 0xE, 0);
        arg0->f0E = 1;
        *(u16 *)&arg0->f380 = *(u16 *)&arg0->f56;
    }
    arg0->state = 1;
    temp_s2[0x3F] = 1;
    temp_s1[0] = 0x10;
    temp_s1[1] = 0x10;
    temp_s1[2] = 0x10;
}

void func_8010F690(u8 *arg0) {
    func_8010E068(arg0);
    /* PS1-layout: bytes at +0x387 and +0x64..0x66 of an unidentified record */
    arg0[0x387] = 1;
    arg0[0x64] = 0x10;
    arg0[0x65] = 0x10;
    arg0[0x66] = 0x10;
}

void func_8010F6D0(u8 *arg0) {
    /* PS1-layout: bytes at +0x0A, +0xAC, +0x382, +0x387 and +0x64..0x66, a halfword at +0x44, of an unidentified record */
    arg0[0xAC] = 2;
    func_800322A8(arg0, 2, 0);
    arg0[0x0A] = 3;
    *(s16 *)&arg0[0x44] = 0x2D0;
    *(s16 *)&arg0[0x382] = 0x10;
    arg0[0x387] = 0xF;
    arg0[0x64] = 0x10;
    arg0[0x65] = 0x10;
    arg0[0x66] = 0x10;
}

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text_8010F180", func_8010F738);

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text_8010F180", func_8010F7F0);

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text_8010F180", func_8010F890);

extern u32 D_80114EFC[];
void func_8010F918(StgRec *arg0) {
    ((StgMove *)arg0)->pos2 = ((StgMove *)arg0)->pos;
    ((StgMove *)arg0)->fix2 = ((StgMove *)arg0)->fix;
    ((StgMove *)arg0)->rot2 = ((StgMove *)arg0)->rot;
    PS1_FN(StgFn, D_80114EFC[arg0->f08])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text_8010F180", func_8010F9B4);

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text_8010F180", func_8010FB78);

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text_8010F180", func_8010FDE0);

void func_8010FE4C(StgRec *arg0, StgFx *arg1) {
    arg1->kind = 7;
    arg1->f2 = 0x80;
    arg1->f3 = 0x42;
    arg1->f38 = arg0->pos;
}

void func_8010FE8C(StgRec *arg0, StgFx *arg1) {
    arg1->kind = 3;
    arg1->f2 = 0x83;
    arg1->f3 = 0;
    arg1->f1C = arg0->pos.x;
    arg1->f1E = -1;
    arg1->f20 = arg0->pos.z;
}

extern u32 D_80114F08[];

void func_8010FEBC(StgRec *arg0) {
    PS1_FN(StgFn, D_80114F08[arg0->f08])(arg0);
}

s32 func_80030254(u8 *, StgRec *);
s32 func_80049C24(u8 *);
void func_8010FEF8(StgRec *arg0) {
    u16 x, y, z;
    s32 mode;
    PL_WORK *pl = (PL_WORK *)D_800B51B0; /* held in a register across the calls (matching form) */

    arg0->f88 = 0x3D08000E;
    arg0->f8C = 0x2C808080;
    arg0->f10 = 0;
    arg0->f78 = 0;
    arg0->f00 |= 0x22;
    /* the upper halves of the fix words 0x1C/0x20/0x24, read after the flag store (matching order) */
    x = *(u16 *)((u8 *)arg0 + 0x1E); /* PS1-layout */
    y = *(u16 *)((u8 *)arg0 + 0x22); /* PS1-layout */
    z = *(u16 *)((u8 *)arg0 + 0x26); /* PS1-layout */
    arg0->pos.x = x;
    *(u16 *)((u8 *)arg0 + 0x90) = x; /* PS1-layout */
    arg0->pos.y = y;
    *(u16 *)((u8 *)arg0 + 0x92) = y; /* PS1-layout */
    arg0->pos.z = z;
    *(u16 *)((u8 *)arg0 + 0x94) = z; /* PS1-layout */
    ((StgMove *)arg0)->fix2 = ((StgMove *)arg0)->fix;
    ((StgMove *)arg0)->pos2 = ((StgMove *)arg0)->pos;
    mode = arg0->f03;
    *((u8 *)arg0 + 0x96) = 0xE0; /* PS1-layout */
    *((u8 *)arg0 + 0x97) = 0x20; /* PS1-layout */
    *(u16 *)((u8 *)arg0 + 0x98) = 0x20; /* PS1-layout */
    arg0->f0D = 0x14;
    *(u16 *)((u8 *)arg0 + 0x9A) = 0; /* PS1-layout */
    switch (mode) {
    case 3:
        *(u16 *)((u8 *)arg0 + 0x98) = 0x30; /* PS1-layout */
        arg0->f8C = 0x2C8080FF;
        arg0->f0D = 0x28;
        /* fallthrough */
    case 0:
        arg0->f08 = 1;
        arg0->f09 = 0;
        arg0->state = 0;
        arg0->f0B = 0x78;
        arg0->f0E = 0;
        arg0->f44 = (u32)(-rsin(arg0->f64) * 9) >> 10;
        arg0->f46 = (pl->f3EA - arg0->pos.y) / ((func_80030254((u8 *)arg0, (StgRec *)pl) + 0x24) / 36);
        arg0->f48 = (u32)(-rcos(arg0->f64) * 9) >> 10;
        arg0->f4C = 0;
        arg0->f4E = 0;
        arg0->f50 = 0;
        break;
    case 1:
        arg0->f08 = 2;
        arg0->f0B = 0x3C;
        arg0->f09 = 0;
        arg0->state = 0;
        arg0->f0E = 0;
        arg0->f44 = 0x200;
        arg0->f46 = 0;
        arg0->f48 = 0;
        arg0->f4C = 0;
        arg0->f4E = 0;
        arg0->f50 = 0;
        arg0->f54 = 0;
        arg0->f58 = 0;
        arg0->f56 = (u16)arg0->f64;
        break;
    case 2:
        arg0->f08 = 3;
        arg0->f0B = 0x3C;
        arg0->f09 = 0;
        arg0->state = 0;
        arg0->f0E = 0;
        arg0->f46 = 0;
        arg0->f48 = 0;
        arg0->f4C = 0;
        arg0->f4E = 0;
        arg0->f50 = 0;
        arg0->f54 = 0;
        arg0->f58 = 0;
        arg0->f44 = (s32)((u32)(u8)arg0->f0C << 24) >> 20;
        arg0->f56 = (u16)arg0->f64;
        break;
    }
    if (func_80049C24((u8 *)arg0) != 0) {
        func_800318D8((u8 *)arg0);
    }
    arg0->f9C = 0;
    func_8001A050(0x1AF, &arg0->pos);
}

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text_8010F180", func_801101C4);

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text_8010F180", func_80110420);

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text_8010F180", func_80110638);

void func_80110850(u8 *arg0) {
    func_800318D8(arg0);
}

extern u32 D_80114F24[];

void func_80110870(StgRec *arg0) {
    PS1_FN(StgFn, D_80114F24[arg0->f08])(arg0);
}
