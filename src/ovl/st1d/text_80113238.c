#include "common.h"
#include "nearobj.h"
#include "ps1ptr.h"
#include "memmap.h"
#include "ovl/stgrec.h"
#include "stgqueue.h"
#include "scene.h"
#include "objhdr.h"
#include "psyq/libc.h"
#include "plwork.h"
#include "ovl/stganim.h"
#include "stgmove.h"
#include "actorhelpers.h"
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
void func_8001D854(u8 arg0);
extern u8 D_80098788;
extern u32 D_801155B8[];
void func_80112ED0(StgFx *h);
INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text_80113238", func_80113238);

void func_80032488(void *rec);
s32 func_8003648C(void *arg0, u8 *arg1);
void func_80051B68(u8 *rec, s32 kind, s32 arg, u32 val);
extern u32 D_801155CC[];

/* PS1-layout: the sub-record at +0x308 supplies the halfword at +0x16 and the word at +0x4 to a call and takes a zero word at
 * +0x18; the handler D_801155CC[byte +0x8] runs on the record, and the halfword at +0x308 is set or cleared by bit 0. */
void func_80113670(u8 *arg0) {
    u8 *temp_s1;

    arg0[0xAD] = arg0[0xAC];
    temp_s1 = arg0 + 0x308;
    *(u16 *)&arg0[0x15E] = 0x4210;
    if (arg0[0x8] != 0) {
        if (func_8003648C(&arg0[0x328], arg0) != 0) {
            *(u16 *)&arg0[0x308] = (u16)(*(u16 *)&arg0[0x308] | 1);
        } else {
            *(u16 *)&arg0[0x308] = (u16)(*(u16 *)&arg0[0x308] & 0xFFFE);
        }
    }
    PS1_FN(StgFn, D_801155CC[arg0[0x8]])((StgRec *)arg0);
    if (arg0[0x8] == 0) {
        func_80051B68(arg0, 1, -1, 0x01000000);
    } else {
        func_800341BC(&temp_s1[8], *(s16 *)&temp_s1[0x16], 0, 0x8000, arg0[0x1], &temp_s1[0x18], *(s32 *)&temp_s1[0x4], 0, 0);
    }
    if (arg0[0xAD] == arg0[0xAC]) {
        func_80032488(arg0);
    }
    *(u32 *)&temp_s1[0x18] = 0;
}

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text_80113238", func_80113788);

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text_80113238", func_801138E8);

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text_80113238", func_80113958);

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text_80113238", func_80113A34);

void func_80113AAC(StgRec *arg0) {
    func_80031824((u8 *)arg0);
}

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text_80113238", func_80113ACC);

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text_80113238", func_80113B18);

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text_80113238", func_80113BB0);

void *func_80113C18(void *arg0, s32 arg1, s16 arg2, s16 arg3, s32 arg4) {
    StgPos in;
    StgPos out;
    s32 mtx[8];
    s16 var_s2;
    s16 var_s1;
    s32 var_a0;

    var_a0 = arg1;
    var_s2 = arg2;
    var_s1 = arg4;
    if (arg2 < 0) {
        var_s2 = -arg2;
        var_s1 = -arg4;
        var_a0 += 0x800;
    }
    mtx[0] = 0x1000;
    mtx[1] = 0;
    mtx[2] = 0x1000;
    mtx[3] = 0;
    mtx[4] = 0x1000;
    mtx[5] = 0;
    mtx[6] = 0;
    mtx[7] = 0;
    RotMatrixY(var_a0, (MATRIX *)mtx);
    in.x = var_s1;
    in.y = arg3;
    in.z = -var_s2;
    ApplyMatrixSV((MATRIX *)mtx, (SVECTOR *)&in, (SVECTOR *)&out);
    *(StgPos *)arg0 = out;
    return arg0;
}

s32 func_80113CF8(StgRec *arg0) {
    u8 *temp_v0;
    StgMove *r;
    StgMove *m;
    u16 f56;

    temp_v0 = func_80031518();
    if (temp_v0 != NULL) {
        m = (StgMove *)temp_v0;
        r = (StgMove *)arg0;
        temp_v0[0] = 3;
        temp_v0[2] = 6;
        temp_v0[3] = 0;
        func_8002FEA4((u8 *)arg0, 0x6E, 0, 0);
        r->pos.y -= 0x3C;
        m->pos = r->pos;
        m->fix.x = (s32)((u32)m->pos.x << 0x10);
        m->fix.y = (s32)((u32)m->pos.y << 0x10);
        m->fix.z = (s32)((u32)m->pos.z << 0x10);
        f56 = (u16)arg0->f56;
        *(u32 *)(temp_v0 + 0x9C) = 0x20; /* PS1-layout */
        *(u32 *)(temp_v0 + 0xA0) = 0x10; /* PS1-layout */
        *(u16 *)(temp_v0 + 0x64) = f56; /* PS1-layout */
        r->pos = r->pos2;
        r->fix = r->fix2;
        func_8001A050(0xB2, &r->pos);
    }
    return temp_v0 != NULL;
}
