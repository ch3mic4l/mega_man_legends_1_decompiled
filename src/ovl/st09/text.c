#include "common.h"
#include "nearobj.h"
#include "ps1ptr.h"
#include "ovl/stgrec.h"
#include "stgqueue.h"
#include "scene.h"
#include "memmap.h"
#include "objhdr.h"
#include "psyq/libc.h"
#include "psyq/libgte.h"
#include "stgturn.h"
#include "playerpos.h"
#include "psyq/libgpu.h"
#include "gte.h"
#include "actorhelpers.h"
#include "plwork.h"

typedef struct {
    u8 b[8];
} Bytes8; /* unaligned-capable 8-byte copy unit */

void func_800322A8(u8 *arg0, s32 arg1, s32 arg2);
void func_80032488(void *rec);
void func_8002C8CC(u8 *arg0, s32 arg1, s32 arg2, s32 arg3);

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
void func_80100330(void) {
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x58)) = PS1_A(D_8011CCBC);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x5C)) = PS1_A(D_8011CDCC);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x60)) = PS1_A(D_8011CDD8);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x64)) = PS1_A(D_8011CE28);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x68)) = PS1_A(D_8011CE68);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x6C)) = PS1_A(D_8011CEF0);
}

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_80100398);

extern s32 D_800989FC;

void func_801005F4(void) {
    func_8001DA8C(0x16U);
    D_800989FC = 0;
}

extern s8 D_800C1B62[];
extern s8 D_800C1B61[];
extern u32 D_8011DD20[];
extern u8 D_800989F8[];
void func_8010061C(void) {
    PS1_FN(StgFn, PS1_P(u32, D_8011DD20[*(s8 *)&D_800C1B62])[*(s8 *)&D_800C1B61])((StgRec *)D_800989F8);
}

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_80100670);

void func_8010071C(StgRec *arg0) {
    if (func_8001DA58(0x7B0) != 0) {
        func_8001DDE4(0);
    }
}

extern u32 D_8011DD64[];

void func_8010074C(StgRec *arg0) {
    PS1_FN(StgFn, D_8011DD64[arg0->f04])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_80100788);

void func_80100AF8(void) {
    func_8001EC0C();
    func_8001F070();
}

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_80100B20);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_80100BF0);

s32 func_8002FE74(u32 arg0);
extern s32 D_8011DD60;
extern u32 D_8011EA60[];

void func_80100D14(s8 arg0) {
    s32 temp_v0;
    StgRec *temp_s0;
    u32 *disp;
    u32 *tab;

    if (D_8011DD60 & ((1U << 31) >> arg0)) {
        temp_s0 = PS1_P(StgRec, D_8011EA60[arg0]);
        temp_v0 = func_8002FE74(temp_s0->f01);
        if ((temp_v0 == 0x20) || (temp_v0 == 0x60)) {
            temp_s0->f08 = 2;
            disp = PS1_P(u32, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x58)));
            tab = PS1_P(u32, disp[temp_s0->f02]);
            PS1_FN(ObjCall, tab[temp_s0->f04])((ObjHdr *)temp_s0);
        }
        D_8011DD60 &= ~((1U << 31) >> arg0);
    }
}

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_80100DF4);

void func_8002F9C4(u8 *, u8 *);
void func_80036478(u8 *, u8, u32);
extern u32 D_80098844;
u8 *func_80036294(s8);
extern u32 D_8011DE20;

void func_8010116C(StgRec *arg0) {
    s16 temp_v1;
    u8 *temp_v0;

    arg0->f54 = 0;
    arg0->f58 = 0;
    *(u32 *)((u8 *)arg0 + 0x64) = 0; /* PS1-layout */
    *(u32 *)((u8 *)arg0 + 0x44) = 0; /* PS1-layout */
    *(u32 *)((u8 *)arg0 + 0x48) = 0; /* PS1-layout */
    arg0->f00 |= 2;
    func_8002F9C4((u8 *)arg0, 0);
    arg0->f158 = 0x02000200;
    *(u32 *)((u8 *)arg0 + 0x15C) = 0x200; /* PS1-layout */
    arg0->f328 = 0x26;
    *(u32 *)((u8 *)arg0 + 0x32C) = 0; /* PS1-layout */
    *(u32 *)((u8 *)arg0 + 0x330) = 0; /* PS1-layout */
    arg0->f33C = 0;
    arg0->f340 = 0;
    func_80036478((u8 *)arg0 + 0x34C, PS1_P(u8, PS1_P(u32, D_80098844)[arg0->f02])[0xF], -0x60);
    arg0->f35C = 0;
    arg0->f35E = 0;
    arg0->f364 = 0;
    arg0->f360 = 4;
    temp_v0 = func_80036294((s8)arg0->f0D);
    *(u32 *)((u8 *)arg0 + 0x368) = PS1_A(temp_v0); /* PS1-layout */
    *(u32 *)((u8 *)arg0 + 0x36C) = PS1_A(func_80036294((s8)temp_v0[0xD])); /* PS1-layout */
    *(u32 *)((u8 *)arg0 + 0x370) = PS1_A(func_80036294((s8)PS1_P(u8, *(u32 *)((u8 *)arg0 + 0x368))[0xE])); /* PS1-layout */
    temp_v1 = PS1_P(u8, PS1_P(u32, D_80098844)[arg0->f02])[8] * 0x10;
    arg0->f78 = PS1_A(&D_8011DE20);
    arg0->f10 = 0;
    arg0->f08 = 1;
    arg0->f09 = 0;
    *(u16 *)((u8 *)arg0 + 0xA) = 0; /* PS1-layout */
    arg0->f6E = temp_v1;
    arg0->fB0 = temp_v1;
    arg0->fB2 = temp_v1;
    func_800322A8((u8 *)arg0, 0, 0);
    arg0->f15E = 0x4210;
}

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_801012B4);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_80101580);

void func_80101740(u8 *arg0) {
    func_80031824(arg0);
    func_80031988(PS1_P(u8, *(u32 *)(arg0 + 0x36C) /* PS1-layout */));
    func_80031988(PS1_P(u8, *(u32 *)(arg0 + 0x370) /* PS1-layout */));
}

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_80101780);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_801017F0);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_80101C3C);

void func_80101E84(StgRec *arg0) {
    if (arg0->state == 0) {
        arg0->state = 1U;
        arg0->fAC = 0;
        arg0->f330 = 0;
    }
}

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_80101EA8);

void func_80101FC8(StgRec *arg0) {
    u16 t;
    u8 *a1 = (u8 *)arg0 + 0x328; /* PS1-layout */

    switch (arg0->state) {
    case 0:
        arg0->state = 1;
        arg0->fAC = 5;
        arg0->f32C = 0x10;
        arg0->f330 = 0;
        /* fallthrough */
    case 1:
        arg0->f56 = (u16)((u16)arg0->f56 + 0x80) & 0xFFF;
        t = *(u16 *)(a1 + 4) - 1;
        *(u16 *)(a1 + 4) = t;
        if ((s16)t <= 0) {
            *(u16 *)a1 = *(u16 *)a1 | 1;
        }
        break;
    }
}

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_80102050);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_80102288);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_801024C0);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_8010265C);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_80102844);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_801029F0);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_80102B4C);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_80102F30);

extern u8 D_8011DE30[];

s32 func_80103170(StgRec *arg0) {
    StgGrp328 *s = (StgGrp328 *)((u8 *)arg0 + 0x328); /* PS1-layout */

    arg0->f64 = 0;
    for (s->f4C = 0; s->f4C < 2; s->f4C++) {
        arg0->f64 += D_8011DE30[s->f4C];
        if ((s16) arg0->f64 > (s->f02 & 0xF)) {
            break;
        }
    }
    return s->f4C;
}

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_801031E8);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_80103450);

extern u8 D_8011DE74[];
s32 func_80048E6C(u8 *);
void func_801035F4(StgRec *arg0) {
    u8 *s;
    s32 v;
    s32 y;

    *(u16 *)((u8 *)arg0 + 0x54) = 0;
    *(u16 *)((u8 *)arg0 + 0x58) = 0;
    *(u32 *)((u8 *)arg0 + 0x64) = 0;
    *(u32 *)((u8 *)arg0 + 0x44) = 0;
    *(u32 *)((u8 *)arg0 + 0x48) = 0;
    arg0->f00 |= 2;
    func_8002F9C4((u8 *)arg0, 0);
    arg0->f158 = 0x02000200;
    *(u32 *)&arg0->f15C = 0x200; /* PS1-layout: a word over f15C and f15E, f15E is set below */
    s = (u8 *)arg0 + 0x328;
    if (arg0->f03 & 0x20) {
        *(u16 *)s = 0;
    } else {
        *(u16 *)s = 0xE;
    }
    *(u32 *)(s + 4) = 0;
    if (arg0->f0C & 0x10) {
        *(s16 *)(s + 6) = 1;
    }
    *(u32 *)(s + 8) = 0;
    *(u32 *)(s + 0x14) = 0;
    *(u32 *)(s + 0x18) = 0;
    func_80036478(s + 0x24, PS1_P(u8, PS1_P(u32, D_80098844)[arg0->f02])[*(s16 *)(s + 6) * 16 + 0xF], -0x60);
    *(u16 *)(s + 0x34) = 0;
    *(u16 *)(s + 0x36) = 0;
    *(u16 *)(s + 0x38) = 4;
    *(u16 *)(s + 0x3A) = *(u16 *)((u8 *)arg0 + 0x1A);
    *(u32 *)(s + 0x40) = 0;
    *(u16 *)(s + 0x44) = 0;
    *(u32 *)(s + 0x48) = 0;
    v = (PS1_P(u8, PS1_P(u32, D_80098844)[arg0->f02])[*(s16 *)(s + 6) * 16 + 8] << 4) * ((arg0->f0F & 0x7F) + 1);
    arg0->f10 = 0;
    arg0->f78 = PS1_A(D_8011DE74);
    *(u16 *)((u8 *)arg0 + 0x6E) = v;
    *(u16 *)((u8 *)arg0 + 0xB0) = v;
    *(u16 *)((u8 *)arg0 + 0xB2) = v;
    if (arg0->f03 & 0x40) {
        arg0->f08 = 1;
        arg0->f09 = 8;
        *(u16 *)&arg0->state = 0; /* PS1-layout: the halfword over state and f0B */
        ((StgMove *)arg0)->pos.y += 0x20;
        ((StgMove *)arg0)->fix.y = ((u32)((StgMove *)arg0)->pos.y) << 16;
        func_800322A8((u8 *)arg0, 0xC, 0);
    } else {
        y = func_80048E6C((u8 *)arg0);
        ((StgMove *)arg0)->pos.y = y;
        ((StgMove *)arg0)->fix.y = (u32)y << 16;
        arg0->f08 = 1;
        arg0->f09 = 0;
        *(u16 *)&arg0->state = 0;
        func_800322A8((u8 *)arg0, 0, 0);
    }
    arg0->f15E = 0x4210;
}

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_801037E4);

void func_80103A48(u8 *arg0) {
    func_80031824(arg0);
}

s32 func_8001DA58(u32 n);
void func_80103A68(StgRec *arg0) {
    s32 var_v0;
    u16 temp_v0;
    u16 *temp_a0;

    temp_a0 = (u16 *)((u8 *)arg0 + 0x328); /* PS1-layout */
    switch (arg0->state) {
    case 0:
        arg0->state = 1;
        if (arg0->f03 & 0x80) {
            arg0->state = 2;
        }
        arg0->fAC = 0;
        arg0->f32C = 0x1E;
        arg0->f330 = 0;
        arg0->f03 = (u8)(arg0->f03 & 0x7F);
        /* fallthrough */
    case 1:
        temp_v0 = temp_a0[2] - 1;
        temp_a0[2] = temp_v0;
        if ((s16)temp_v0 < 0) {
            temp_a0[0] |= 1;
            return;
        }
        return;
    case 2:
        arg0->f328 |= 0x20;
        if (arg0->f03 & 0x20) {
            var_v0 = func_8001DA58((u32)(u16)arg0->f362);
            goto block_15;
        }
        if ((u32)arg0->f80 > 0x31FFFFU) {
            var_v0 = arg0->f33C & PSX_TAG_ADDR_MASK;
block_15:
            if (var_v0 != 0) {
                goto block_16;
            }
        } else {
block_16:
            arg0->f09 = 3;
            *(u16 *)((u8 *)arg0 + 0x0A) = 0; /* PS1-layout */
        }
        break;
    }
}

void func_80103B98(StgRec *arg0) {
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

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_80103CC4);
