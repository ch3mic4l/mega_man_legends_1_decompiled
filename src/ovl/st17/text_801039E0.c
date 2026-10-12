#include "common.h"
#include "ps1ptr.h"
#include "ovl/stgrec.h"
#include "objhdr.h"
#include "stgqueue.h"
#include "stgspawn.h"
#include "actoranim.h"
#include "plwork.h"
#include "psyq/libc.h"
#include "scene.h"
extern u8 D_80122060[];
extern u8 D_80122074[];
extern u8 D_80121AA8[];
void func_800334C4(u8 *arg0);
void func_8010B7A4(u8 *arg0);
void func_8010534C(StgRec *);
void func_80105388(StgRec *arg0);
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
INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text_801039E0", func_801039E0);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text_801039E0", func_80103E6C);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text_801039E0", func_8010421C);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text_801039E0", func_80104498);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text_801039E0", func_8010483C);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text_801039E0", func_80104900);

u8 *func_8002D464(void);

void func_80104B34(s16 *arg0) {
    u32 *temp_v0;

    temp_v0 = (u32 *)func_8002D464();
    temp_v0[1] = 0x2C808080;
    temp_v0[2] = (u32)(u16)arg0[0] | ((u32)arg0[1] << 0x10);
    temp_v0[4] = (s32)arg0[2];
    temp_v0[7] = 0x5FC0;
    temp_v0[9] = 0x5FDF;
    temp_v0[6] = 0x40;
    temp_v0[3] = 0x3D0840C0;
    temp_v0[5] = 0xE40DF;
    temp_v0[8] = 8;
}

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text_801039E0", func_80104BBC);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text_801039E0", func_80104D78);

extern u32 D_8011B0A8[];

void func_80104F38(ObjHdr *arg0) {
    PS1_FN(StgFn, D_8011B0A8[((StgRec *)arg0)->f09])((StgRec *)arg0);
    if (((StgRec *)arg0)->f0C != 0) {
        func_80032488(arg0);
    }
}

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text_801039E0", func_80104F98);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text_801039E0", func_801050C8);

void func_8010526C(StgRec *arg0) {
    StgRec *parent = PS1_P(StgRec, arg0->f2C);
    s32 c;

    arg0->f0D--;
    if (arg0->f0D == 0 || parent->f08 == 2) {
        arg0->f0D = 0;
        arg0->f08++;
    }
    c = arg0->f0D;
    *(s32 *)((u8 *)arg0 + 0x18) = c + ((u32)c << 8) + ((u32)c << 16) + 0x2E000000; /* PS1-layout */
    *(u16 *)((u8 *)arg0 + 0x24) += (s8)arg0->f0F;
    *(u16 *)((u8 *)arg0 + 0x1E) += arg0->f28;
}

void func_801052F8(StgRec *arg0) {
    arg0->f00 |= 2;
    arg0->f08++;
    func_8010526C(arg0);
}

void func_8010532C(u8 *arg0) {
    func_80031988(arg0);
}

extern u32 D_8011B0AC[];

void func_8010534C(StgRec *arg0) {
    PS1_FN(StgFn, D_8011B0AC[arg0->f08])(arg0);
}

u8 *func_80031618(void);
void func_80105388(StgRec *arg0) {
    u8 *p;
    s32 i;
    s32 r;

    if (++arg0->f0B == 8) {
        p = func_80031618();
        if (p != NULL) {
            p[0] = 1;
            p[3] = 1;
            p[6] = arg0->f06;
            p[0xC] = 0;
            p[0xD] = (rand() & 7) * 2 + 0x40;
            *(u16 *)(p + 0x1C) = *(u16 *)((u8 *)arg0 + 0x1C) + (rand() & 0xF);
            *(u16 *)(p + 0x1E) = *(u16 *)((u8 *)arg0 + 0x1E);
            r = rand() & 0xF;
            *(u16 *)(p + 0x20) = *(u16 *)((u8 *)arg0 + 0x20) + r;
            *(u32 *)(p + 0x14) = 0x3D48004E;
            p[0x22] = (rand() & 3) * 0x20 + 0x20;
            p[0x23] = 0;
            *(u16 *)(p + 0x24) = (s8)arg0->f0E;
            p[0xF] = arg0->f0F;
            *(u32 *)(p + 0x28) = arg0->f28;
            *(u32 *)(p + 0x2C) = PS1_A(arg0);
            for (i = 0; i < *(u16 *)((u8 *)arg0 + 0x26); i++) {
                func_8010534C((StgRec *)p);
            }
            *(u16 *)((u8 *)arg0 + 0x26) = 0;
            arg0->f0B = rand() & 3;
        }
    }
}

/* An object-loop handler (D_8011AAD8[0], slot 0x64): main calls it through ObjCall; the slot is viewed as a StgRec. */
void func_801054D0(ObjHdr *h) {
    if (((StgRec *)h)->f03 == 1) {
        func_8010534C((StgRec *)h);
        return;
    }
    if (((StgRec *)h)->f08 != 2) {
        func_80105388((StgRec *)h);
        return;
    }
    func_80031988((u8 *)h);
}

u8 *func_80105530(u16 *pos, u8 a, u8 b, s16 n, u32 w, u8 flag) {
    u8 *p = func_80031618();
    s32 i;

    if (p != NULL) {
        p[0] = 1;
        p[2] = 0;
        p[3] = 0;
        p[0xC] = 0;
        p[0xE] = a;
        p[0xF] = b;
        *(u16 *)(p + 0x1C) = pos[0]; /* PS1-layout */
        *(u16 *)(p + 0x1E) = pos[1];
        *(u16 *)(p + 0x20) = pos[2];
        *(u16 *)(p + 0x26) = n;
        if (flag != 0) {
            p[6] |= 0x20;
        } else {
            p[6] &= 0xDF;
        }
        *(u32 *)(p + 0x28) = w;
        for (i = 0; i < n; i++) {
            func_80105388((StgRec *)p);
        }
    }
    return p;
}

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text_801039E0", func_80105638);

INCLUDE_ASM("asm/us/ovl/st17/nonmatchings/text_801039E0", func_80105830);
