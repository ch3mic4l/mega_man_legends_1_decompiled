#include "common.h"
#include "ps1ptr.h"
#include "ovl/stgrec.h"
#include "stgqueue.h"
#include "scene.h"
#include "memmap.h"
#include "objhdr.h"
#include "psyq/libc.h"
#include "psyq/libgte.h"
#include "plwork.h"
#include "actorhelpers.h"
typedef struct {
    u8 b[8];
} Bytes8; /* unaligned-capable 8-byte copy unit */
void func_800322A8(u8 *arg0, s32 arg1, s32 arg2);
void func_80032488(void *rec);
void func_8002C8CC(u8 *arg0, s32 arg1, s32 arg2, s32 arg3);
s32 func_800341BC(u8 *a, s32 b, s32 c, s32 d, s32 e, u8 *f, s32 g, s32 h, s32 i);
void func_8010BCC8(u8 *);
void func_8001EC0C(void);
void func_8001F070(void);
void func_80031988(u8 *arg0);
void func_80031A4C(u8 *arg0);
void func_800318D8(u8 *arg0);
void func_80031824(u8 *arg0);
extern u8 D_8011CCBC[];
extern u8 D_8011CDCC[];
extern u8 D_8011CDD8[];
extern u8 D_8011CE28[];
extern u8 D_8011CE68[];
extern u8 D_8011CEF0[];
void func_80100330(void);
extern s32 D_800989FC;
void func_801005F4(void);
extern s8 D_800C1B62[];
extern s8 D_800C1B61[];
extern u32 D_8011DD20[];
extern u8 D_800989F8[];
void func_8010061C(void);
void func_8010071C(StgRec *arg0);
extern u32 D_8011DD64[];
void func_8010074C(StgRec *arg0);
void func_80100AF8(void);
s32 func_8002FE74(u32 arg0);
extern s32 D_8011DD60;
extern u32 D_8011EA60[];
void func_80100D14(s8 arg0);
void func_80103A48(u8 *arg0);
extern u8 D_8011DEA4[];
s32 func_80105190(StgRec *arg0);
void func_80105D20(u8 *arg0);
void func_801063A4(StgRec *arg0);
u8 *func_80031618(void);
s32 func_8004B414(u8 *rec);
void func_8002FEA4(u8 *rec, s32 a, s32 b, s32 c);
void func_80106424(StgRec *arg0);
extern u8 D_8011DF08[];
s32 func_80106C44(StgRec *arg0);
void func_80051B68(u8 *, s32, s32, u32);
void func_80107C28();
extern u32 D_8011DF18[];
void func_801076FC(StgRec *arg0);
extern u32 D_8011DF34[];
void func_80107CDC(ObjHdr *h);
void func_80108098(StgRec *h);
void func_80063BC8(s32 a, s32 b, s32 c, s32 d);
extern s32 D_80098A58;
void func_80108384(StgRec *arg0);
void func_80108C70(u8 *arg0);
extern u8 D_8011DFB8[];
s32 func_80109BB8(StgRec *arg0);
extern u32 D_8011DFBC[];
typedef void StgFnV1(StgRec *, s32);
void func_80109ED4(ObjHdr *h);
s32 func_8003648C(void *arg0, u8 *arg1);
extern u32 D_8011DFC4[];
typedef void StgU8Fn(u8 *);
void func_8010A574(StgRec *arg0, s32 arg1);
void func_8010A9B0(u8 *arg0);
void func_8010B998(u8 *arg0);
void func_8010BE0C(StgRec *arg0);
void func_8010C470(StgRec *arg0);
extern u32 D_8011E060[];
void func_8010C5F8(StgRec *arg0);
void func_8010C6DC(StgRec *arg0);
void func_8010C6F8(StgRec *arg0);
void func_8010C720(StgRec *arg0);
s32 func_80048E6C(u8 *rec);
extern u32 D_8011E07C[];
void func_8010CAB4(StgRec *arg0);
void func_8010CC98(StgRec *arg0);
void func_8010D2FC(u8 *arg0);
extern u32 D_8011E09C[];
void func_8010D584(ObjHdr *h);
extern u32 D_8011E0D8[];
void func_8010DED8(StgRec *arg0);
void func_8010E248(StgRec *);
void func_8010E2C8(StgRec *);
void func_8010E208(StgRec *arg0);
void func_8010E3B0(void);
void func_8010E460(u8 *arg0);
s32 func_8010F8E8();
extern u32 D_8011E110[];
void func_8010EA34(StgRec *arg0);
s8 func_8010FA68();
extern u32 D_8011E128[];
void func_8010EDD4(StgRec *arg0);
extern u32 D_8011E134[];
void func_8010F020(StgRec *arg0);
void func_8003346C(u8 *arg0);
void func_80033A28(u8 *arg0);
extern u32 D_8011E154[];
void func_8010FBB8(ObjHdr *h);
void func_8005D6E8(u8 *);
void func_80112918(u8 *);
void func_8001DA8C(u32 n);
extern u32 D_8011E168[];
extern s8 Game_stage;
void func_80110018(StgRec *arg0);
INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text_80111650", func_80111650);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text_80111650", func_80111B08);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text_80111650", func_80111DC0);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text_80111650", func_801120A8);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text_80111650", func_8011243C);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text_80111650", func_801127A4);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text_80111650", func_80112918);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text_80111650", func_80112B5C);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text_80111650", func_80112C84);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text_80111650", func_80112E7C);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text_80111650", func_801130F0);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text_80111650", func_801131FC);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text_80111650", func_80113490);

typedef struct { s32 w[13]; } StgBlk52; /* 0x34 bytes copied word by word */
PS1_LAYOUT(StgBlk52, 0x34);
void func_80031930(u8 *);
void func_801139C4(StgRec *, StgFx *);
s32 func_801135DC(StgRec *arg0) {
    s32 ret = 0;
    s32 hit = func_8004B414((u8 *)arg0);
    StgFx *fx;

    if (hit != 0) {
        if (hit & 0x1000) {
            if (arg0->f46 >= 0 ? arg0->f46 <= 0xA00 : -arg0->f46 <= 0xA00) {
                ret = 1;
                arg0->f44 = 0;
                arg0->f46 = 0;
                arg0->f48 = 0;
                arg0->f4C = 0;
                arg0->f4E = 0;
                arg0->f50 = 0;
            } else {
                s32 t = arg0->f46 * 0xA0;
                u32 r;

                r = (u32)t >> 8;
                if (t < 0) {
                    r = (u32)-t >> 8;
                }
                arg0->f46 = r;
                arg0->f44 = arg0->f44 >> 1;
                arg0->f48 = arg0->f48 >> 1;
            }
            if (Game_stage == 0xB && arg0->pos.y == -1) {
                func_80031930((u8 *)arg0);
                func_8001A050(0x102, &arg0->pos);
                fx = (StgFx *)func_80031618();
                if (fx != 0) {
                    *(StgBlk52 *)((u8 *)fx + 0x14) = *(StgBlk52 *)((u8 *)arg0 + 0x88); /* PS1-layout */
                }
                func_801139C4(arg0, fx);
            } else {
                func_8001A050(0xB3, &arg0->pos);
                fx = (StgFx *)func_80031618();
                if (fx != 0) {
                    fx->kind = 1;
                    fx->f2 = 0x83;
                    fx->f3 = 0;
                    *(StgBlk52 *)((u8 *)fx + 0x14) = *(StgBlk52 *)((u8 *)arg0 + 0x88); /* PS1-layout */
                }
            }
        } else {
            if (!(Game_stage == 0xB && arg0->pos.y == -1)) {
                func_8001A050(0xB3, &arg0->pos);
            }
            fx = (StgFx *)func_80031618();
            if (fx != 0) {
                fx->kind = 1;
                fx->f2 = 0x83;
                fx->f3 = 0;
                *(StgBlk52 *)((u8 *)fx + 0x14) = *(StgBlk52 *)((u8 *)arg0 + 0x88); /* PS1-layout */
            }
        }
        func_8004AC8C((SVECTOR *)((u8 *)arg0 + 0x44), hit); /* PS1-layout */
    }
    return ret;
}

void func_80113878(StgRec *arg0) {
    arg0->f44 += arg0->f4C;
    arg0->f46 += arg0->f4E;
    arg0->f48 += arg0->f50;
    if (arg0->f44 < -0x6000) {
        arg0->f44 = -0x6000;
    } else if (arg0->f44 > 0x6000) {
        arg0->f44 = 0x6000;
    }
    if (arg0->f46 < -0x6000) {
        arg0->f46 = -0x6000;
    } else if (arg0->f46 > 0x6000) {
        arg0->f46 = 0x6000;
    }
    if (arg0->f48 < -0x6000) {
        arg0->f48 = -0x6000;
    } else if (arg0->f48 > 0x6000) {
        arg0->f48 = 0x6000;
    }
    arg0->f1C += (u32)arg0->f44 << 8;
    arg0->f20 += (u32)arg0->f46 << 8;
    arg0->f24 += (u32)arg0->f48 << 8;
    arg0->pos.x = arg0->pos.x;
    arg0->pos.y = arg0->pos.y;
    arg0->pos.z = arg0->pos.z;
}

void func_8011396C(StgRec *arg0, StgFx *arg1) {
    arg1->kind = 5;
    arg1->f2 = 0x80;
    if (arg0->state == 0) {
        arg1->f3 = 0x42;
    } else {
        arg1->f3 = 2;
    }
    arg1->f38 = arg0->pos;
}

void func_801139C4(StgRec *arg0, StgFx *arg1) {
    arg1->kind = 1;
    arg1->f2 = 0x19;
    arg1->f3 = 0;
    arg1->f38 = arg0->pos;
}

extern u32 D_8011E2BC[];

void func_80113A00(StgRec *arg0) {
    PS1_FN(StgFn, D_8011E2BC[arg0->f08])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text_80111650", func_80113A3C);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text_80111650", func_80113D08);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text_80111650", func_80113F64);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text_80111650", func_8011417C);

void func_80114394(u8 *arg0) {
    func_800318D8(arg0);
}

extern u32 D_8011E2D8[];

/* ObjCallR handler (objhdr.h): no result. */
void func_801143B4(ObjHdr *h) {
    PS1_FN(StgFn, D_8011E2D8[((StgRec *)h)->f08])((StgRec *)h);
    *(u32 *)((u8 *)(StgRec *)h + 0xD0) = 0; /* PS1-layout */
}

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text_80111650", func_80114400);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text_80111650", func_801144E8);

void func_801149F0(StgRec *h) {
    u8 *arg0 = (u8 *)h;
    func_800318D8(arg0);
}

void func_80114A10(void) {}

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text_80111650", func_80114A18);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text_80111650", func_80114D5C);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text_80111650", func_80114EE0);
