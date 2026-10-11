#include "common.h"
#include "ps1ptr.h"
#include "memmap.h"
#include "ovl/stgrec.h"
#include "stgqueue.h"
#include "scene.h"
#include "objhdr.h"
#include "psyq/libc.h"
#include "plwork.h"
#include "stgturn.h"
#include "playerpos.h"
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
INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text_801033E4", func_801033E4);

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text_801033E4", func_801036B0);

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text_801033E4", func_80103870);

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text_801033E4", func_801038B0);

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text_801033E4", func_80103920);

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text_801033E4", func_80103D6C);

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text_801033E4", func_80103FB4);

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text_801033E4", func_80103FD8);

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text_801033E4", func_801040F8);

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text_801033E4", func_80104180);

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text_801033E4", func_801043B8);

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text_801033E4", func_801045F0);

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text_801033E4", func_8010478C);

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text_801033E4", func_80104974);

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text_801033E4", func_80104B20);

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text_801033E4", func_80104C7C);

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text_801033E4", func_80105060);

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text_801033E4", func_801052A0);

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text_801033E4", func_80105318);

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text_801033E4", func_80105580);

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text_801033E4", func_80105724);

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text_801033E4", func_80105914);

void func_80105B78(u8 *arg0) {
    func_80031824(arg0);
}

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text_801033E4", func_80105B98);

void func_80105CC8(StgRec *arg0) {
    u8 *s = (u8 *)arg0 + 0x328;
    s16 step;

    switch (arg0->state) {
    case 0:
        arg0->state = 1;
        arg0->fAC = 1;
        arg0->f66 = (u32)(func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)D_800B51C4, arg0->f56, 0x800) < 0 ? -func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)D_800B51C4, arg0->f56, 0x800)
                                                                                      : func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)D_800B51C4, arg0->f56, 0x800)) >> 3;
        *(s16 *)(s + 4) = 8;
        *(s16 *)(s + 8) = 0;
    case 1:
        *(u16 *)(s + 4) -= 1;
        if ((s16)*(u16 *)(s + 4) < 0) {
            *(u16 *)s |= 1;
        }
        step = func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)D_800B51C4, arg0->f56, arg0->f66);
        *(s16 *)(s + 0x44) = step;
        arg0->f56 = (arg0->f56 + step) & 0xFFF;
        break;
    }
}

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text_801033E4", func_80105DF4);
