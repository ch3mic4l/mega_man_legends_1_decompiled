#include "common.h"
#include "ps1ptr.h"
#include "memmap.h"
#include "ovl/stgrec.h"
#include "stgqueue.h"
#include "scene.h"
#include "objhdr.h"
#include "psyq/libc.h"
#include "plwork.h"
#include "ovl/stganim.h"
#include "gte.h"
void func_800322A8(u8 *, s32, s32);
u8 *func_80036294(u8 id);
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
void func_801083E4(void);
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
void func_8010AA80(u8 *arg0);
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
void func_8010F110(u8 *arg0);
void func_8010F690(u8 *arg0);
void func_8010F6D0(u8 *arg0);
extern u32 D_80114EFC[];
void func_8010F918(StgRec *arg0);
void func_8010FE4C(StgRec *arg0, StgFx *arg1);
void func_8010FE8C(StgRec *arg0, StgFx *arg1);
extern u32 D_80114F08[];
void func_8010FEBC(StgRec *arg0);
void func_80110850(u8 *arg0);
extern u32 D_80114F24[];
void func_80110870(StgRec *arg0);
void func_80111BA8(StgRec *arg0);
void func_80042314(u8 *arg0);
extern s16 D_800C3560[];
extern s16 D_800C3562[];
extern s16 D_800C3564[];
extern s16 D_800C356A[];
extern s8 D_800C356C; /* scalar as main's game_800155A4.c: [0] twice in one block shares the address and breaks the match */
extern s8 D_800C356D[];
extern s8 D_800C356E[];
extern s8 D_800C356F[];
extern u8 D_800C3570[];
extern u8 D_800C3571[];
extern u8 D_80115258[];
extern u8 D_8011525A[];
extern u8 D_8011525C[];
extern u8 D_8011525E[];
extern u8 D_80115260[];
void func_80111C1C(StgRec *arg0);
void func_80111D4C(u8 *arg0);
void func_80111D6C(StgRec *arg0);
extern u32 D_801152A0[];
void func_80112258(StgRec *arg0);
void func_8011266C(StgFx *arg0);
extern u32 D_8011557C[];
void func_80112730(StgRec *arg0);
s32 func_80112A64(StgAnim *a);
void func_80112870(StgRec *);
void func_80112808(StgRec *arg0);
extern u32 D_80115584[];
void func_80112B18(StgRec *arg0);
extern u32 D_8011558C[];
void func_80112B54(StgFx *arg0);
void func_80112B90(u8 *arg0);
s32 func_80053A08(s32, s32);
s32 func_8001DA58(u32);
void func_8001DA8C(u32);
extern u32 D_80098A58;
extern s16 D_800B51C8[];
extern s16 D_80115598[];
extern u32 D_801155A0[];

void func_80112BB0(StgFx *h) {
    switch (((StgRec *)h)->f09) {
    case 0:
        if (func_8001DA58(0x64U) == 0) {
            ((StgRec *)h)->f09 = 1U;
            return;
        }
        if (func_8001DA58(D_801155A0[D_800C1B61[0]]) == 0) {
            ((StgRec *)h)->f09 = 3U;
            return;
        }
        ((StgRec *)h)->f08 = 1;
        return;
    case 1:
        if (D_800B51C8[0] < D_80115598[D_800C1B61[0]]) {
            func_80053A08(4, 1);
            func_8001DA8C(0x64U);
            ((StgRec *)h)->f09 = (u8)(((StgRec *)h)->f09 + 1);
            return;
        }
        break;
    case 2:
        if (D_80098A58 & 0x800000) {
            return;
        }
        ((StgRec *)h)->f09 = (u8)(((StgRec *)h)->f09 + 1);
        return;
    case 3:
        if (func_8001DA58(D_801155A0[D_800C1B61[0]]) != 0) {
            ((StgRec *)h)->f09 = (u8)(((StgRec *)h)->f09 + 1);
            return;
        }
        break;
    case 4:
        if (!(D_80098A58 & 0x800000)) {
            func_80053A08(4, 3);
            ((StgRec *)h)->f09 = (u8)(((StgRec *)h)->f09 + 1);
            return;
        }
        break;
    case 5:
        if (!(D_80098A58 & 0x800000)) {
            ((StgRec *)h)->f08 = 1;
            return;
        }
        break;
    }
}

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text_80112BB0", func_80112D3C);

void func_8001D854(u8 arg0);
extern u8 D_80098788;
extern u32 D_801155B8[];

void func_80112ED0(StgFx *h) {
    if (((StgRec *)h)->f09 == 0) {
        if (func_8001DA58(D_801155B8[*(s8 *)&D_800C1B61]) != 0) {
            func_8001D854(0x10);
            ((StgRec *)h)->f09 = (u8)(((StgRec *)h)->f09 + 1);
        }
    } else if (D_80098788 == 0) {
        ((StgRec *)h)->f08 = 1;
    }
}

u8 *func_800317AC(s32 arg0);
void func_80112F64(ObjHdr *arg0) {
    s32 i = 0x1F;
    u8 *p;

    do {
        p = func_800317AC(i);
        if (p != NULL) {
            p[0] = 1;
            p[2] = 0;
            break;
        }
    } while (--i >= 0);
    func_800319F4((u8 *)arg0);
}

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text_80112BB0", func_80112FD0);

void func_8002F9C4(u8 *, u8 *);
s32 func_80048E6C(u8 *);
extern u8 D_801155EC[];
extern u8 D_801155E0[];
void func_80036478(u8 *, u8, u32);
void *func_80113C18(void *, s32, s16, s16, s32);
extern u32 D_80098844;
void func_8011309C(StgRec *arg0) {
    StgPos sp18;
    s32 h;
    s32 t;

    arg0->f54 = 0;
    arg0->f58 = 0;
    arg0->f64 = 0x40;
    arg0->f00 |= 6;
    func_8002F9C4((u8 *)arg0, 0);
    arg0->f158 = 0x02000200;
    *(u32 *)&arg0->f15C = 0x200; /* PS1-layout */
    arg0->f15E = 0x4210;
    h = func_80048E6C((u8 *)arg0);
    arg0->pos.y = h;
    arg0->f20 = (u32)h << 0x10;
    arg0->f78 = (s32)PS1_A(D_801155EC);
    arg0->f10 = (s32)PS1_A(D_801155E0);
    arg0->f44 = 0xA;
    arg0->f46 = 0;
    arg0->f48 = 0;
    arg0->f74 = 0;
    arg0->f308 = 0;
    *(StgPos *)((u8 *)arg0 + 0x310) = arg0->pos; /* PS1-layout */
    *(s16 *)((u8 *)arg0 + 0x318) = -0x30; /* PS1-layout */
    *(s16 *)((u8 *)arg0 + 0x31A) = -0x48; /* PS1-layout */
    arg0->f31E = 0x48;
    arg0->f31C = 0;
    *(u32 *)&arg0->f30C = 0x08880000; /* PS1-layout */
    arg0->f30A = 0;
    func_80036478((u8 *)arg0 + 0x328, 0, -0x60);
    func_80113C18(&sp18, arg0->f56, *(s16 *)((u8 *)arg0 + 0x318), *(s16 *)((u8 *)arg0 + 0x31A), (s16)arg0->f31C);
    *(StgPos *)((u8 *)arg0 + 0x310) = sp18; /* PS1-layout */
    *(u16 *)((u8 *)arg0 + 0x310) += (u16)arg0->pos.x; /* PS1-layout */
    *(u16 *)((u8 *)arg0 + 0x312) += (u16)arg0->pos.y; /* PS1-layout */
    *(u16 *)((u8 *)arg0 + 0x314) += (u16)arg0->pos.z; /* PS1-layout */
    t = PS1_P(u8, PS1_P(u32, D_80098844)[arg0->f02])[8];
    arg0->f09 = 0;
    arg0->f6E = t;
    arg0->fB0 = t;
    arg0->fB2 = t;
}
