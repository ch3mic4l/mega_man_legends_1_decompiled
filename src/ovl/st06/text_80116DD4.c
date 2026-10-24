#include "common.h"
#include "nearobj.h"
#include "movecheck.h"
#include "ps1ptr.h"
#include "psyq/libgte.h"
#include "stgturn.h"
#include "stgmove.h"
#include "ovl/stgrec.h"
#include "stgqueue.h"
#include "psyq/libc.h"
#include "actoranim.h"
#include "scene.h"
#include "memmap.h"
#include "objhdr.h"
#include "ovl/titlectl.h"
#include "playerpos.h"
#include "plwork.h"
#include "ovl/st06_decls.h"
INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text_80116DD4", func_80116DD4);

extern u32 D_80125884[];

typedef void StgU8Fn(u8 *); /* the D_80125884 handlers take the record as a byte pointer */

void func_8011710C(ObjHdr *h) {
    StgRec *arg0 = (StgRec *)h;
    PS1_FN(StgU8Fn, D_80125884[arg0->f08])((u8 *)h);
    *(u32 *)((u8 *)arg0 + 0x458) = 0; /* PS1-layout */
    *(u32 *)((u8 *)arg0 + 0x4A0) = 0; /* PS1-layout */
    *(u32 *)((u8 *)arg0 + 0x4B0) = 0; /* PS1-layout */
}

extern u8 D_801258AC[];

void func_80036478(u8 *arg0, u8 arg1, u32 arg2);
void func_80117290(u8 *);

void func_80117160(u8 *rec) {
    StgRec *arg0 = (StgRec *)rec;
    s32 h;

    arg0->f00 |= 2;
    func_8002F9C4(rec, NULL);
    arg0->f158 = 0x02000200;
    *(u32 *)((u8 *)arg0 + 0x15C) = 0x200; /* PS1-layout */
    arg0->f15E = 0x4210;
    arg0->f54 = 0;
    arg0->f58 = 0;
    *(u32 *)((u8 *)arg0 + 0x64) = 0; /* PS1-layout */
    *(s32 *)((u8 *)arg0 + 0x44) = 0; /* PS1-layout */
    *(s32 *)((u8 *)arg0 + 0x48) = 0; /* PS1-layout */
    arg0->f440 = 0x26;
    *(u32 *)((u8 *)arg0 + 0x444) = 0; /* PS1-layout */
    *(u32 *)((u8 *)arg0 + 0x448) = 0; /* PS1-layout */
    *(u32 *)((u8 *)arg0 + 0x458) = 0; /* PS1-layout */
    *(u32 *)((u8 *)arg0 + 0x45C) = 0; /* PS1-layout */
    func_80036478((u8 *)arg0 + 0x468, 0, -0x60); /* PS1-layout */
    *(u32 *)((u8 *)arg0 + 0x4A0) = 0; /* PS1-layout */
    *(u32 *)((u8 *)arg0 + 0x4A4) = 0; /* PS1-layout */
    *(u32 *)((u8 *)arg0 + 0x4B0) = 0; /* PS1-layout */
    *(u32 *)((u8 *)arg0 + 0x4B4) = 0; /* PS1-layout */
    *(u32 *)((u8 *)arg0 + 0x4B8) = 0; /* PS1-layout */
    *(u16 *)((u8 *)arg0 + 0x44C) = 0; /* PS1-layout */
    *(u16 *)((u8 *)arg0 + 0x44E) = 0; /* PS1-layout */
    *(u16 *)((u8 *)arg0 + 0x4C0) = 0; /* PS1-layout */
    *(u16 *)((u8 *)arg0 + 0x4C2) = 0; /* PS1-layout */
    *(u16 *)((u8 *)arg0 + 0x4C8) = 0; /* PS1-layout */
    *(s32 *)((u8 *)arg0 + 0x4CC) = func_80048C60((s16 *)&D_801258B8); /* PS1-layout: the whole position, the callee reads point[0] and point[2] */
    h = PS1_P(u8, *PS1_P(u32, D_8009884C + arg0->f02 * 4))[8] << 5; /* PS1-layout: descriptor byte +8 */
    arg0->f78 = PS1_A(D_801258AC);
    arg0->f08 = 1;
    arg0->f10 = 0;
    arg0->f09 = 6;
    *(u16 *)((u8 *)arg0 + 0xA) = 0; /* PS1-layout */
    arg0->f6E = h;
    arg0->fB0 = h;
    arg0->fB2 = h;
    func_800322A8((u8 *)arg0, 0, arg0->f0C);
    func_80117290((u8 *)arg0);
}
