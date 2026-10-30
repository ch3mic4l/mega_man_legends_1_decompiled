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
/* State step of the record (D_8012587C handler 1): bobs the height on the sine table, then moves it by the speed at +0x46 and settles at -0x4B0, each
 * phase advancing when the scene timer (scene +0x10) reaches its value in the scene phase (scene +0x09); arg2 is the counter block at +0x440. */
void func_80116DD4(StgRec *arg0, u8 *arg1, u8 *arg2) {
    StgRec *scene = (StgRec *)arg1;
    StgTabRec *t = (StgTabRec *)arg2;
    s32 bob;

    switch (arg0->f09) {
    case 0:
        arg0->fAD = 0xFF;
        if (scene->f09 == 0 && scene->f10 == 0x5B) {
            arg0->f09++;
        }
        break;
    case 1:
        /* the sine entry goes through a word local, narrowed again at the shift: the plain s16 expression gives lhu + sll/sra (20 differing lines, 828 B
         * instead of 824), an s16 or u16 local or a plain `bob >> 8` 19 lines */
        bob = D_800BBCF8[t->f00 & 0x3F];
        arg0->pos.y = t->f02 + ((s16)bob >> 8);
        arg0->f20 = (u32)(s32)arg0->pos.y << 16;
        t->f00++;
        if (scene->f09 == 1 && scene->f10 == 0x3C) {
            arg0->f46 = 4;
            t->f00 = 0;
            arg0->f09++;
        }
        break;
    case 2:
        arg0->pos.y -= arg0->f46;
        arg0->f20 = (u32)(s32)arg0->pos.y << 16;
        if (t->f00 < 6) {
            arg0->f46 += 2;
        } else if (t->f00 >= 0x55) {
            arg0->f46 -= 2;
        }
        t->f00++;
        if (scene->f10 == 0x78) {
            t->f00 = 0;
            arg0->f09++;
        }
        break;
    case 3:
        if (scene->f10 == 0x96) {
            t->f00 = 0;
            arg0->f44 = 8;
            arg0->f09++;
        }
        break;
    case 4:
        if (scene->f09 == 1 && scene->f10 > 0) {
            func_8002FEA4((u8 *)arg0, (s16)((u32)arg0->f44 << 4), 0, 0);
            if (t->f00 < 10) {
                arg0->f44 += 2;
            }
            t->f00++;
        } else if (scene->f09 == 2 && scene->f10 == 1) {
            t->f00 = 0;
            arg0->f09++;
        }
        break;
    case 5:
        if (scene->f09 == 2) {
            if (scene->f10 > 0 && scene->f10 <= 20) {
                func_8002FEA4((u8 *)arg0, 0x280, 0, 0);
                arg0->pos.y -= 0x20;
            } else {
                func_8002FEA4((u8 *)arg0, 0x380, 0, 0);
                arg0->pos.y = -0x8C0;
            }
            arg0->f20 = (u32)(s32)arg0->pos.y << 16;
        } else if (scene->f09 == 3 && scene->f10 == 1) {
            arg0->f46 = 0x10;
            arg0->f09++;
        }
        break;
    case 6:
        arg0->pos.y += arg0->f46;
        arg0->f20 = (u32)(s32)arg0->pos.y << 16;
        if (arg0->f46 >= 9) {
            arg0->f46 -= 4;
        }
        if (arg0->pos.y >= -0x4B0) {
            arg0->pos.y = -0x4B0;
            arg0->f09++;
        }
        break;
    }
}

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

/* Init of a StgRec: f00 |= 2, func_8002F9C4(r, NULL), f158 = 0x02000200, the word at +0x15C = 0x200, f15E = 0x4210, f54 = f58 = 0, the words at +0x44, +0x48 and +0x64 = 0. Fills the fields at +0x440..+0x4CC (f440 = 0x26, most of the rest zero, func_80036478(r + 0x468, 0, -0x60), the word at +0x4CC = Map_cell_tile(&D_801258B8)). h = byte +8 of the descriptor D_8009884C[f02] << 5; f78 = D_801258AC, f08 = 1, f10 = 0, f09 = 6, the halfword at +0xA = 0, f6E = fB0 = fB2 = h. Ends with func_800322A8(r, 0, f0C) and func_80117290(r). */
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
    *(s32 *)((u8 *)arg0 + 0x4CC) = Map_cell_tile((s16 *)&D_801258B8); /* PS1-layout: the whole position, the callee reads point[0] and point[2] */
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
