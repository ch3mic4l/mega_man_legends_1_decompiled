#include "common.h"
#include "ps1ptr.h"
#include "ovl/stgrec.h"
#include "stgqueue.h"
#include "scene.h"
#include "memmap.h"
#include "objhdr.h"
#include "psyq/libc.h"
#include "psyq/libgte.h"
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
void func_8011396C(StgRec *arg0, StgFx *arg1);
void func_801139C4(StgRec *arg0, StgFx *arg1);
extern u32 D_8011E2BC[];
void func_80113A00(StgRec *arg0);
void func_80114394(u8 *arg0);
extern u32 D_8011E2D8[];
void func_801143B4(ObjHdr *h);
void func_801149F0(StgRec *h);
void func_80114A10(void);
extern u32 D_8011E304[];
void func_80115898(ObjHdr *h);
extern u32 D_8011E310[];
extern s32 D_8011E9B8[3]; /* the scale vector: x here, y = D_8011E9BC, z = D_8011E9C0 (each also stored through its own symbol) */
extern s32 D_8011E9BC;
extern s32 D_8011E9C0;
void func_80115A0C(StgRec *arg0);
void func_80115BD0(StgRec *h);
extern u32 D_8011E314[];
void func_80115D78(StgRec *arg0);
void func_80115E60(void *);
extern u16 D_8011E388[];
void func_8011600C(StgRec *arg0);
void func_801163B4(StgRec *);
void func_801163F0(StgRec *);
void func_80116374(StgRec *arg0);
void func_8011678C(StgRec *);
void func_80116800(StgRec *);
void func_8011674C(StgRec *arg0);
void func_80116968(StgRec *);
void func_80116A30(StgRec *);
void func_80116928(StgRec *arg0);
void func_80116BB8(u8 *arg0);
extern u32 D_8011E398[];
void func_80116BD8(StgRec *arg0);
void func_80116FEC(StgFx *arg0);
extern u32 D_8011E3AC[];
void func_801170B0(StgRec *arg0);
void func_801171FC(void);
void func_80117204(void);
extern u32 D_8011E3BC[];
void func_8011720C(StgRec *arg0);
extern u32 D_8011E41C[];
void func_80117488(StgRec *arg0);
void func_801174C4(StgRec *arg0);
extern u32 D_8011E424[];
void func_80117878(StgRec *arg0);
INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text_801178B4", func_801178B4);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text_801178B4", func_801179AC);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text_801178B4", func_80117E6C);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text_801178B4", func_80118308);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text_801178B4", func_8011864C);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text_801178B4", func_80118704);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text_801178B4", func_80118878);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text_801178B4", func_8011893C);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text_801178B4", func_80118A68);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text_801178B4", func_80118B04);

extern u32 D_8011E4D8[];

void func_80118B30(ObjHdr *h) {
    StgRec *arg0 = (StgRec *)h;
    PS1_FN(StgFn, D_8011E4D8[arg0->f08])(arg0);
    arg0->f30 = 0;
}

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text_801178B4", func_80118B7C);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text_801178B4", func_80118C3C);

void func_80118D98(StgRec *h) {
    u8 *arg0 = (u8 *)h;
    func_80031A4C(arg0);
}

void func_80118DB8(void) {}

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text_801178B4", func_80118DC0);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text_801178B4", func_80118FC0);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text_801178B4", func_80119074);

void func_80119374(StgRec *arg0) {
    arg0->f00 |= 2;
    arg0->f08++;
}

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text_801178B4", func_80119390);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text_801178B4", func_80119404);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text_801178B4", func_801194C8);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text_801178B4", func_801195F4);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text_801178B4", func_80119694);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text_801178B4", func_801196C0);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text_801178B4", func_80119A5C);

void func_80119D50(StgRec *arg0) {
    arg0->f00 |= 2;
    arg0->f08++;
}

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text_801178B4", func_80119D6C);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text_801178B4", func_80119DE0);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text_801178B4", func_80119EA4);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text_801178B4", func_80119FD0);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text_801178B4", func_8011A070);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text_801178B4", func_8011A09C);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text_801178B4", func_8011A440);
