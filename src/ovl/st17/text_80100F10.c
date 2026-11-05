#include "common.h"
#include "ps1ptr.h"
#include "ovl/stgrec.h"
#include "objhdr.h"
#include "stgqueue.h"
#include "stgspawn.h"
#include "actoranim.h"
#include "plwork.h"
extern u8 D_80122060[];
extern u8 D_80122074[];
extern u8 D_80121AA8[];
void func_800334C4(u8 *arg0);
void func_8010B7A4(u8 *arg0);
void func_8010534C(StgRec *);
void func_80105388(StgRec *);
void func_8010526C(StgRec *);
void func_8011058C(void *arg0);
void func_800319F4(u8 *arg0);
void func_80031988(u8 *arg0);
void func_80100704(void);
extern s8 D_800C1B62[];
extern s8 D_800C1B61[];
extern u32 D_8011AEA4[];
extern u8 D_800989F8[];
void func_8010070C(void);
void func_80100760(StgRec *arg0);
void func_80100768(StgRec *arg0);
void func_80100770(StgRec *arg0);
extern u32 D_8011AEE4[];
void func_8010093C(ObjHdr *arg0);
void func_8002F9EC(u8 *, u8 *);
void func_8002FEA4(u8 *, s32, s32, s32);
void func_800322A8(u8 *, s32, s32);
void func_80051B68(u8 *rec, s32 kind, s32 arg, u32 val);

/* Copies pos, fix and rot to pos2, fix2 and rot2, then switches on f08. States 1 and 3 do
 * nothing. State 0: sets mask 0x02 of f00, calls func_8002F9EC(rec, NULL), f158 = 0x02000200,
 * the word at +0x15C = 0x200 and f15E = 0x4210, f44 = f48 = -0x10E, fAC = 1, f78 = f0C = f0D =
 * 0, fAD = 0xFF, f08 += 1. State 2: pos.x += 0xC and f1C = pos.x << 16. State 4: while f0C is
 * below 0x40 (signed), f58 -= 3 and f0C += 1; while f0D is below 0x3C, f44 -= 9, f48 -= 9 and
 * f0D += 1; then func_8002FEA4(rec, f44, 0, f48). After the switch: when the byte fAC differs
 * from fAD, calls func_800322A8(rec, 1, 0x2E) and fAD = fAC; otherwise calls func_80032538(rec)
 * and func_800334C4(rec) when f08 is 4, else func_80032488(rec). Ends with func_80051B68(rec, 1,
 * -1, 0). */
#ifdef NON_MATCHING
void func_80100F10(ObjHdr *h) {
    StgRec *obj = (StgRec *)h;
    StgMove *r = (StgMove *)obj;

    r->pos2 = r->pos;
    r->fix2 = r->fix;
    r->rot2 = r->rot;
    switch (obj->f08) {
    case 1:
    case 3:
        break;
    case 0:
        obj->f00 |= 2;
        func_8002F9EC((u8 *)obj, NULL);
        obj->f158 = 0x02000200;
        /* device: cast word store at +0x15C, refused 2026-11-04 */
        *(u32 *)((u8 *)obj + 0x15C) = 0x200; /* PS1-layout: the word over f15C and f15E, then f15E is stored on top; both stores stay for the match */
        obj->f15E = 0x4210;
        obj->f44 = -0x10E;
        obj->f48 = -0x10E;
        obj->fAC = 1;
        obj->f78 = 0;
        obj->f0C = 0;
        obj->f0D = 0;
        obj->fAD = 0xFF;
        obj->f08++;
        break;
    case 2:
        obj->pos.x += 0xC;
        obj->f1C = (u32)obj->pos.x << 0x10;
        break;
    case 4:
        if (obj->f0C < 0x40) {
            obj->f58 -= 3;
            obj->f0C++;
        }
        if (obj->f0D < 0x3C) {
            obj->f44 -= 9;
            obj->f48 -= 9;
            obj->f0D++;
        }
        func_8002FEA4((u8 *)obj, obj->f44, 0, obj->f48);
        break;
    }
    if ((u8)obj->fAC != obj->fAD) { /* the asm reads fAC as a byte (lbu), the field is s8 */
        func_800322A8((u8 *)obj, 1, 0x2E);
        obj->fAD = obj->fAC;
    } else if (obj->f08 == 4) {
        func_80032538(obj);
        func_800334C4((u8 *)obj);
    } else {
        func_80032488(obj);
    }
    func_80051B68((u8 *)obj, 1, -1, 0);
}
#else
INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text_80100F10", func_80100F10);
#endif
