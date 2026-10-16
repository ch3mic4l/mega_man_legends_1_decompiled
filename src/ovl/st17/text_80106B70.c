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
void func_80101D04(StgRec89 *arg0, s32 arg1);
extern u32 D_8011AF14[];
void func_80101D10(StgRec *arg0);
extern u32 D_8011B028[];
void func_80102FD8(StgRec *arg0);
void func_801052F8(StgRec *arg0);
void func_8010532C(u8 *arg0);
extern u32 D_8011B0AC[];
void func_8010534C(StgRec *arg0);
void func_801054D0(ObjHdr *h);
extern u32 D_8011B4FC[];
void func_80105D04(StgRec *arg0);
void func_8002F9C4(u8 *arg0, u8 *arg1);
void func_800322A8(u8 *rec, s32 anim_id, s32 entry_idx);
void func_80032488(void *rec);
void func_80106E94(void *arg0, StgInitA *arg1, s32 arg2);
void func_80106EBC(void *arg0, StgInitB *arg1, s32 arg2);
void func_80106EE4(u8 *rec, StgTabRec *t);
extern u8 D_800C4C48[];

void func_80106B70(ObjHdr *h) {
    StgRec *arg0 = (StgRec *)h;
    StgTabRec *t;
    u8 *sc;
    u8 a;
    s32 v;

    ((StgMove *)arg0)->pos2 = ((StgMove *)arg0)->pos;
    ((StgMove *)arg0)->fix2 = ((StgMove *)arg0)->fix;
    ((StgMove *)arg0)->rot2 = ((StgMove *)arg0)->rot;
    sc = D_800C4C48;
    arg0->fAD = arg0->fAC;
    t = (StgTabRec *)((u8 *)arg0 + 0x4E0) /* PS1-layout */;
    switch (arg0->f08) {
    case 0:
        arg0->f00 |= 2;
        func_8002F9C4((u8 *)arg0, 0);
        arg0->f158 = 0x02000200;
        *(u32 *)((u8 *)arg0 + 0x15C) = 0x200; /* PS1-layout: the word over f15C and f15E, then f15E is stored on top; both stores stay for the match, one final word store changes the code */
        arg0->f15E = 0x4210;
        arg0->fAC = 4;
        arg0->f78 = 0;
        arg0->fAD = 0xFF;
        t->f02 = 0;
        func_80106E94(arg0, (StgInitA *)t, 0);
        func_80106EBC(arg0, (StgInitB *)t, 0);
        arg0->f08 += 1;
        break;
    case 1:
        arg0->fAD = 0xFF;
        if (sc[9] == 3 && *(s32 *)(sc + 0x10) == 0xA) { /* PS1-layout */
            func_80106EBC(arg0, (StgInitB *)t, 2);
            arg0->f08 += 1;
        }
        break;
    case 2:
        if (sc[9] == 3 && *(s32 *)(sc + 0x10) == 0x2D) { /* PS1-layout */
            func_80106E94(arg0, (StgInitA *)t, 2);
            func_80106EBC(arg0, (StgInitB *)t, 0);
        } else if (sc[9] == 4 && *(s32 *)(sc + 0x10) == 1) { /* PS1-layout */
            func_80106E94(arg0, (StgInitA *)t, 1);
            func_80106EBC(arg0, (StgInitB *)t, 1);
            arg0->fAC = 5;
            arg0->f08 += 1;
        }
        break;
    case 3:
        arg0->fAD = 0xFF;
        if (sc[9] == 4 && *(s32 *)(sc + 0x10) == 0xA) { /* PS1-layout */
            arg0->f08 += 1;
        }
        break;
    case 4:
        if (sc[9] == 5) { /* PS1-layout: scene byte +9 */
            v = *(s32 *)(sc + 0x10); /* PS1-layout */
            if (v == 1) {
                func_80106EBC(arg0, (StgInitB *)t, 3);
            } else if (v == 0x1E) {
                func_80106E94(arg0, (StgInitA *)t, 3);
            }
        }
        switch (arg0->fA4) {
        case 3:
            sc[7] = 1; /* PS1-layout: scene byte +7 */
            break;
        case 0x11:
            sc[7] = 2; /* PS1-layout: scene byte +7 */
            break;
        case 0x19:
            sc[7] = 3; /* PS1-layout: scene byte +7 */
            break;
        case 0x20:
            sc[7] = 4; /* PS1-layout: scene byte +7 */
            break;
        }
        break;
    }
    func_80106EE4((u8 *)arg0, t);
    a = arg0->fAC;
    if (a != arg0->fAD) {
        func_800322A8((u8 *)arg0, a, t->f02);
        return;
    }
    func_80032488(arg0);
}

extern u32 D_8011B5A4[];
void func_80106E94(void *arg0, StgInitA *arg1, s32 arg2) {
    arg1->fE = 0;
    arg1->fC = 0;
    arg1->fD = -1;
    arg1->f04 = D_8011B5A4[arg2];
}

extern u32 D_8011B5B4[];
void func_80106EBC(void *arg0, StgInitB *arg1, s32 arg2) {
    arg1->f11 = 0;
    arg1->fF = 0;
    arg1->f10 = -1;
    arg1->f08 = D_8011B5B4[arg2];
}

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text_80106B70", func_80106EE4);
