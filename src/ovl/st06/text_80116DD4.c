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
 * phase advancing when the scene timer (scene +0x10) reaches its value in the scene phase (scene +0x09); counters is the counter block at +0x440. */
void func_80116DD4(StgRec *r, u8 *scene_p, u8 *counters) {
    StgRec *scene = (StgRec *)scene_p;
    StgTabRec *t = (StgTabRec *)counters;
    s32 bob;

    switch (r->f09) {
    case 0:
        r->fAD = 0xFF;
        if (scene->f09 == 0 && scene->f10 == 0x5B) {
            r->f09++;
        }
        break;
    case 1:
        /* the sine entry goes through a word local, narrowed again at the shift: the plain s16 expression gives lhu + sll/sra (20 differing lines, 828 B
         * instead of 824), an s16 or u16 local or a plain `bob >> 8` 19 lines */
        bob = D_800BBCF8[t->f00 & 0x3F];
        r->pos.y = t->f02 + ((s16)bob >> 8);
        r->f20 = (u32)(s32)r->pos.y << 16;
        t->f00++;
        if (scene->f09 == 1 && scene->f10 == 0x3C) {
            r->f46 = 4;
            t->f00 = 0;
            r->f09++;
        }
        break;
    case 2:
        r->pos.y -= r->f46;
        r->f20 = (u32)(s32)r->pos.y << 16;
        if (t->f00 < 6) {
            r->f46 += 2;
        } else if (t->f00 >= 0x55) {
            r->f46 -= 2;
        }
        t->f00++;
        if (scene->f10 == 0x78) {
            t->f00 = 0;
            r->f09++;
        }
        break;
    case 3:
        if (scene->f10 == 0x96) {
            t->f00 = 0;
            r->f44 = 8;
            r->f09++;
        }
        break;
    case 4:
        if (scene->f09 == 1 && scene->f10 > 0) {
            func_8002FEA4((u8 *)r, (s16)((u32)r->f44 << 4), 0, 0);
            if (t->f00 < 10) {
                r->f44 += 2;
            }
            t->f00++;
        } else if (scene->f09 == 2 && scene->f10 == 1) {
            t->f00 = 0;
            r->f09++;
        }
        break;
    case 5:
        if (scene->f09 == 2) {
            if (scene->f10 > 0 && scene->f10 <= 20) {
                func_8002FEA4((u8 *)r, 0x280, 0, 0);
                r->pos.y -= 0x20;
            } else {
                func_8002FEA4((u8 *)r, 0x380, 0, 0);
                r->pos.y = -0x8C0;
            }
            r->f20 = (u32)(s32)r->pos.y << 16;
        } else if (scene->f09 == 3 && scene->f10 == 1) {
            r->f46 = 0x10;
            r->f09++;
        }
        break;
    case 6:
        r->pos.y += r->f46;
        r->f20 = (u32)(s32)r->pos.y << 16;
        if (r->f46 >= 9) {
            r->f46 -= 4;
        }
        if (r->pos.y >= -0x4B0) {
            r->pos.y = -0x4B0;
            r->f09++;
        }
        break;
    }
}

extern u32 D_80125884[];

typedef void StgU8Fn(u8 *); /* the D_80125884 handlers take the record as a byte pointer */

/* Calls the D_80125884 handler picked by f08 (+0x08) with the record, then zeroes the words at +0x458, +0x4A0 and +0x4B0. */
void func_8011710C(ObjHdr *h) {
    StgRec *r = (StgRec *)h;
    PS1_FN(StgU8Fn, D_80125884[r->f08])((u8 *)h);
    *(u32 *)((u8 *)r + 0x458) = 0; /* PS1-layout */
    *(u32 *)((u8 *)r + 0x4A0) = 0; /* PS1-layout */
    *(u32 *)((u8 *)r + 0x4B0) = 0; /* PS1-layout */
}

extern u8 D_801258AC[];

void func_80036478(u8 *arg0, u8 arg1, u32 arg2);
void func_80117290(u8 *);

/* Init of a StgRec: f00 |= 2, func_8002F9C4(r, NULL), f158 = 0x02000200, the word at +0x15C = 0x200, f15E = 0x4210, f54 = f58 = 0, the words at +0x44, +0x48 and +0x64 = 0. Fills the fields at +0x440..+0x4CC (f440 = 0x26, most of the rest zero, func_80036478(r + 0x468, 0, -0x60), the word at +0x4CC = Map_cell_tile(&D_801258B8)). h = byte +8 of the descriptor D_8009884C[f02] << 5; f78 = D_801258AC, f08 = 1, f10 = 0, f09 = 6, the halfword at +0xA = 0, f6E = fB0 = fB2 = h. Ends with func_800322A8(r, 0, f0C) and func_80117290(r). */
#ifdef NON_MATCHING
void func_80117160(u8 *rec) {
    StgRec *r = (StgRec *)rec;
    s32 h;

    r->f00 |= 2;
    func_8002F9C4(rec, NULL);
    r->f158 = 0x02000200;
    /* device: cast word store at +0x15C, refused 2026-11-04 */
    *(u32 *)((u8 *)r + 0x15C) = 0x200; /* PS1-layout */
    r->f15E = 0x4210;
    r->f54 = 0;
    r->f58 = 0;
    *(u32 *)((u8 *)r + 0x64) = 0; /* PS1-layout */
    *(s32 *)((u8 *)r + 0x44) = 0; /* PS1-layout */
    *(s32 *)((u8 *)r + 0x48) = 0; /* PS1-layout */
    r->f440 = 0x26;
    *(u32 *)((u8 *)r + 0x444) = 0; /* PS1-layout */
    *(u32 *)((u8 *)r + 0x448) = 0; /* PS1-layout */
    *(u32 *)((u8 *)r + 0x458) = 0; /* PS1-layout */
    *(u32 *)((u8 *)r + 0x45C) = 0; /* PS1-layout */
    func_80036478((u8 *)r + 0x468, 0, -0x60); /* PS1-layout */
    *(u32 *)((u8 *)r + 0x4A0) = 0; /* PS1-layout */
    *(u32 *)((u8 *)r + 0x4A4) = 0; /* PS1-layout */
    *(u32 *)((u8 *)r + 0x4B0) = 0; /* PS1-layout */
    *(u32 *)((u8 *)r + 0x4B4) = 0; /* PS1-layout */
    *(u32 *)((u8 *)r + 0x4B8) = 0; /* PS1-layout */
    *(u16 *)((u8 *)r + 0x44C) = 0; /* PS1-layout */
    *(u16 *)((u8 *)r + 0x44E) = 0; /* PS1-layout */
    *(u16 *)((u8 *)r + 0x4C0) = 0; /* PS1-layout */
    *(u16 *)((u8 *)r + 0x4C2) = 0; /* PS1-layout */
    *(u16 *)((u8 *)r + 0x4C8) = 0; /* PS1-layout */
    *(s32 *)((u8 *)r + 0x4CC) = Map_cell_tile((s16 *)&D_801258B8); /* PS1-layout: the whole position, the callee reads point[0] and point[2] */
    h = PS1_P(u8, *PS1_P(u32, D_8009884C + r->f02 * 4))[8] << 5; /* PS1-layout: descriptor byte +8 */
    r->f78 = PS1_A(D_801258AC);
    r->f08 = 1;
    r->f10 = 0;
    r->f09 = 6;
    *(u16 *)((u8 *)r + 0xA) = 0; /* PS1-layout */
    r->f6E = h;
    r->fB0 = h;
    r->fB2 = h;
    func_800322A8((u8 *)r, 0, r->f0C);
    func_80117290((u8 *)r);
}
#else
INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text_80116DD4", func_80117160);
#endif
