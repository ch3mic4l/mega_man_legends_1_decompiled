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
INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text_80103E80", func_80103E80);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text_80103E80", func_801041A4);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text_80103E80", func_80104430);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text_80103E80", func_80104738);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text_80103E80", func_80104838);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text_80103E80", func_80104A70);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text_80103E80", func_80104D3C);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text_80103E80", func_80104FE0);

extern u8 D_8011DEA4[];

s32 func_80105190(StgRec *arg0) {
    s16 sum;
    s16 i;

    sum = 0;
    for (i = 0; i < 4; i++) {
        sum += D_8011DEA4[i];
        if ((arg0->f32A & 0xF) < sum) {
            break;
        }
    }
    arg0->f09 = 2;
    *(u16 *)&arg0->state = 0; /* PS1-layout: the halfword at 0x0A (state and f0B) */
    switch (i) {
    case 0:
        arg0->f66 = 0;
        break;
    case 1:
        arg0->f66 = 0x10;
        break;
    case 2:
        arg0->f66 = -0x10;
        break;
    default:
        arg0->f09 = 0;
        break;
    }
    return 1;
}

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text_80103E80", func_8010525C);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text_80103E80", func_80105394);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text_80103E80", func_80105658);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text_80103E80", func_80105870);
