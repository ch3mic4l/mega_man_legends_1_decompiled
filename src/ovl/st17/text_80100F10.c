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
void func_8010093C(StgRec *arg0);
void func_8002F9EC(u8 *, u8 *);
void func_8002FEA4(u8 *, s32, s32, s32);
void func_800322A8(u8 *, s32, s32);
void func_80051B68(u8 *rec, s32 kind, s32 arg, u32 val);

void func_80100F10(ObjHdr *h) {
    StgRec *arg0 = (StgRec *)h;
    StgMove *r = (StgMove *)arg0;

    r->pos2 = r->pos;
    r->fix2 = r->fix;
    r->rot2 = r->rot;
    switch (arg0->f08) {
    case 1:
    case 3:
        break;
    case 0:
        arg0->f00 |= 2;
        func_8002F9EC((u8 *)arg0, NULL);
        arg0->f158 = 0x02000200;
        *(u32 *)((u8 *)arg0 + 0x15C) = 0x200; /* PS1-layout: the word over f15C and f15E, then f15E is stored on top; both stores stay for the match */
        arg0->f15E = 0x4210;
        arg0->f44 = -0x10E;
        arg0->f48 = -0x10E;
        arg0->fAC = 1;
        arg0->f78 = 0;
        arg0->f0C = 0;
        arg0->f0D = 0;
        arg0->fAD = 0xFF;
        arg0->f08++;
        break;
    case 2:
        arg0->pos.x += 0xC;
        arg0->f1C = (u32)arg0->pos.x << 0x10;
        break;
    case 4:
        if (arg0->f0C < 0x40) {
            arg0->f58 -= 3;
            arg0->f0C++;
        }
        if (arg0->f0D < 0x3C) {
            arg0->f44 -= 9;
            arg0->f48 -= 9;
            arg0->f0D++;
        }
        func_8002FEA4((u8 *)arg0, arg0->f44, 0, arg0->f48);
        break;
    }
    if ((u8)arg0->fAC != arg0->fAD) { /* the asm reads fAC as a byte (lbu), the field is s8 */
        func_800322A8((u8 *)arg0, 1, 0x2E);
        arg0->fAD = arg0->fAC;
    } else if (arg0->f08 == 4) {
        func_80032538(arg0);
        func_800334C4((u8 *)arg0);
    } else {
        func_80032488(arg0);
    }
    func_80051B68((u8 *)arg0, 1, -1, 0);
}
