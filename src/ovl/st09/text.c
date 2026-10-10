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

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_8010116C);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_801012B4);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_80101580);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_80101740);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_80101780);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_801017F0);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_80101C3C);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_80101E84);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_80101EA8);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_80101FC8);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_80102050);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_80102288);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_801024C0);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_8010265C);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_80102844);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_801029F0);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_80102B4C);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_80102F30);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_80103170);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_801031E8);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_80103450);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_801035F4);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_801037E4);

void func_80103A48(u8 *arg0) {
    func_80031824(arg0);
}

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_80103A68);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_80103B98);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_80103CC4);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_80103E80);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_801041A4);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_80104430);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_80104738);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_80104838);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_80104A70);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_80104D3C);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_80104FE0);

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

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_8010525C);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_80105394);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_80105658);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_80105870);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_801059D4);

void func_80105D20(u8 *arg0) {
    func_80031824(arg0);
}

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_80105D40);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_80105F58);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_80106238);

void func_801063A4(StgRec *arg0) {
    StgSub *temp_a1;
    u16 temp_v0;

    temp_a1 = &arg0->sub;
    switch (arg0->state) {
    case 0:
        arg0->state = 1;
        arg0->fAC = 2;
        temp_a1->f4 = 4;
        arg0->f350 = 0;
        temp_a1->flags &= 0xFFF7;
        /* fallthrough */
    case 1:
        temp_v0 = temp_a1->f4 - 1;
        temp_a1->f4 = temp_v0;
        if ((s16) temp_v0 < 0) {
            temp_a1->flags |= 9;
        }
        return;
    }
}

u8 *func_80031618(void);
s32 func_8004B414(u8 *rec);
void func_8002FEA4(u8 *rec, s32 a, s32 b, s32 c);

void func_80106424(StgRec *arg0) {
    StgSub *temp_s1;
    s32 temp_a2;
    s32 temp_v0;
    u8 *temp_v0_2;

    temp_s1 = (StgSub *)((u8 *)arg0 + 0x348);
    switch (arg0->state) {
    case 0:
        arg0->state = 1;
        arg0->fAC = 3;
        *(s16 *)((u8 *)arg0 + 0x44) = 0x100; /* PS1-layout */
        *(s16 *)((u8 *)arg0 + 0x34C) = 0xC; /* PS1-layout */
        *(s16 *)((u8 *)arg0 + 0x350) = 0; /* PS1-layout */
        temp_s1->flags = (temp_s1->flags & 0xFF3D) | 0x200;
        arg0->f56 = (s16)((u16)arg0->f56 & 0xFFF);
        /* fallthrough */
    case 1:
        temp_v0 = (u16)temp_s1->f4 - 1;
        temp_a2 = 5 - temp_v0;
        temp_s1->f4 = temp_v0;
        *(s16 *)((u8 *)arg0 + 0x46) = (s16)((u32)temp_a2 << 6); /* PS1-layout */
        func_8002FEA4((u8 *)arg0, *(s16 *)((u8 *)arg0 + 0x44), (s16)((u32)temp_a2 << 6), 0);
        if (func_8004B414((u8 *)arg0) != 0) {
            temp_v0_2 = func_80031618();
            if (temp_v0_2 != NULL) {
                temp_v0_2[0] = 5;
                temp_v0_2[2] = 0x80;
                temp_v0_2[3] = 2;
                *(Bytes8 *)(temp_v0_2 + 0x38) = *(Bytes8 *)((u8 *)arg0 + 0x180);
            }
            temp_s1->flags |= 9;
        }
        return;
    }
}

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_80106550);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_801067E4);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_80106904);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_80106AFC);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_80106B78);

extern u8 D_8011DF08[];

s32 func_80106C44(StgRec *arg0) {
    s32 limit = *(u16 *)&arg0->sub.f2 & 0xF;
    s16 acc = 0;
    s16 n = 0;

    do {
        acc += D_8011DF08[n];
        if (limit >= acc) {
            n++;
        } else {
            break;
        }
    } while (n < 4);

    arg0->f09 = 2;
    switch (n) {
    case 0:
        arg0->f09 = 0;
        break;
    case 1:
        arg0->f66 = 0;
        /* fallthrough */
    case 2:
        arg0->f66 = 0x10;
        break;
    case 3:
        arg0->f66 = -0x10;
        break;
    }
    return 1;
}

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_80106D1C);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_80106FCC);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_80107334);

void func_80051B68(u8 *, s32, s32, u32);
void func_80107C28();
extern u32 D_8011DF18[];

void func_801076FC(StgRec *arg0) {
    u16 *temp_a1;
    s16 *temp_v0_ptr;
    s16 temp_v0;

    temp_a1 = (u16 *)((u8 *)arg0 + 0x328); /* PS1-layout */
    temp_v0_ptr = (s16 *)((u8 *)arg0 + 0x332); /* PS1-layout */
    if (*temp_a1 & 2) {
        func_80107C28();
    }
    PS1_FN(StgFn, D_8011DF18[arg0->f09])(arg0);
    temp_v0 = *temp_v0_ptr;
    if (temp_v0 != 0) {
        *temp_v0_ptr = (s16) (temp_v0 - 1);
    }
    if (!(*temp_a1 & 8)) {
        func_80051B68((u8 *)arg0, 3, -1, 0);
    }
}

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_8010779C);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_80107828);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_80107870);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_80107A14);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_80107C28);

extern u32 D_8011DF34[];

void func_80107CDC(ObjHdr *h) {
    StgRec *arg0 = (StgRec *)h;
    PS1_FN(StgFn, D_8011DF34[arg0->f08])(arg0);
    *(s32 *)&arg0->f35C = 0;
}

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_80107D28);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_80107E54);

void func_80108098(StgRec *h) {
    u8 *arg0 = (u8 *)h;
    func_80031824(arg0);
}

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_801080B8);

void func_80063BC8(s32 a, s32 b, s32 c, s32 d);
extern s32 D_80098A58;

void func_80108384(StgRec *arg0) {
    u8 temp_a1;
    u8 temp_a0;

    temp_a1 = arg0->state;
    switch (temp_a1) {
    case 0:
        temp_a0 = *((u8 *)arg0 + 0xA4); /* PS1-layout */
        if ((temp_a0 == 0xF) || (temp_a0 == 0x23)) {
            arg0->state = (u8) (temp_a1 + 1);
            arg0->fAC = 0x15;
            func_80063BC8(PS1_A(&arg0->pos), 2, 0, arg0->f0C + 6);
        }
        return;
    case 1:
        if (D_80098A58 >= 0) {
            arg0->sub.flags |= 1;
        }
        break;
    }
}

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_80108430);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_8010870C);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_801088B0);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_80108A8C);

void func_80108C70(u8 *arg0) {
    func_80031824(arg0);
}

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_80108C90);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_80108D0C);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_80108F90);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_80109260);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_801095E8);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_8010981C);

extern u8 D_8011DFB8[];

s32 func_80109BB8(StgRec *arg0) {
    s32 limit = *(u16 *)&arg0->sub.f2 & 0xF;
    s16 acc = 0;
    s16 n = 0;

    do {
        acc += D_8011DFB8[n];
        if (limit >= acc) {
            n++;
        } else {
            break;
        }
    } while (n < 4);

    arg0->f09 = 1;
    switch (n) {
    case 0:
        arg0->f09 = 3;
        break;
    case 1:
        arg0->f66 = 0;
        /* fallthrough */
    case 2:
        arg0->f66 = 0x10;
        break;
    case 3:
        arg0->f66 = -0x10;
        break;
    }
    return 1;
}

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_80109C94);

extern u32 D_8011DFBC[];
typedef void StgFnV1(StgRec *, s32);

void func_80109ED4(ObjHdr *h) {
    StgRec *arg0 = (StgRec *)h;
    StgMove *m = (StgMove *)arg0;
    s32 temp_a1;

    *(Bytes8 *)&m->pos2 = *(Bytes8 *)&m->pos;
    m->fix2.x = m->fix.x;
    m->fix2.y = m->fix.y;
    m->fix2.z = m->fix.z;
    temp_a1 = m->fix.w;
    m->fix2.w = temp_a1;
    *(Bytes8 *)&m->rot2 = *(Bytes8 *)&m->rot;
    PS1_FN(StgFnV1, D_8011DFBC[arg0->f03])(arg0, temp_a1);
    if (arg0->f00 & 2) {
        func_8002C8CC((u8 *)arg0, 0xC, 0x200, 0);
    }
}

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_80109FA0);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_8010A13C);

s32 func_8003648C(void *arg0, u8 *arg1);
extern u32 D_8011DFC4[];

typedef void StgU8Fn(u8 *);

void func_8010A574(StgRec *arg0, s32 arg1) {
    u8 *temp_s1;
    u16 var_v0;

    arg0->fAD = arg0->fAC;
    temp_s1 = (u8 *)arg0 + 0x308;
    arg0->f15E = 0x4210;
    if (arg0->f08 != 0) {
        if (func_8003648C((u8 *)arg0 + 0x328, (u8 *)arg0) != 0) {
            var_v0 = arg0->f308 | 1;
        } else {
            var_v0 = arg0->f308 & 0xFFFE;
        }
        arg0->f308 = var_v0;
    }
    PS1_FN(StgU8Fn, D_8011DFC4[arg0->f08])((u8 *)arg0);
    if (arg0->f08 == 0) {
        func_80051B68((u8 *)arg0, 1, -1, 0x01000000);
    } else {
        func_800341BC(temp_s1 + 8, *(s16 *)(temp_s1 + 0x16), 0, 0x8000, arg0->f01, temp_s1 + 0x18, *(s32 *)(temp_s1 + 4), 0, 0);
    }
    if (arg0->fAD == (u8)arg0->fAC) {
        func_80032488(arg0);
    }
    *(u32 *)(temp_s1 + 0x18) = 0;
}

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_8010A68C);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_8010A7EC);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_8010A85C);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_8010A938);

void func_8010A9B0(u8 *arg0) {
    func_80031824(arg0);
}

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_8010A9D0);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_8010AA1C);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_8010AAB4);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_8010AB1C);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_8010ABFC);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_8010AD14);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_8010AEEC);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_8010B084);

void func_8010B998(u8 *arg0) {
    func_80031824(arg0);
}

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_8010B9B8);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_8010BA74);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_8010BB60);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_8010BCC8);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_8010BD50);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_8010BDB4);

void func_8010BE0C(StgRec *arg0) {
    if (arg0->f385 == 0) {
        arg0->state = 1;
        return;
    }
    arg0->f385--;
}

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_8010BE3C);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_8010BED8);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_8010BFE4);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_8010C0F4);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_8010C144);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_8010C20C);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_8010C37C);

void func_8010C470(StgRec *arg0) {
    if (arg0->f385 != 0) {
        arg0->f385--;
        return;
    }
    arg0->f09 = 0;
    arg0->f44 = 0x50;
}

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_8010C4A4);

extern u32 D_8011E060[];

void func_8010C5F8(StgRec *arg0) {
    PS1_FN(StgFn, D_8011E060[arg0->state])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_8010C634);

void func_8010C6DC(StgRec *arg0) {
    if (arg0->fA6 == 2) {
        arg0->state = 2;
    }
}

void func_8010C6F8(StgRec *arg0) {
    arg0->f395 += 8;
    if (arg0->fA6 == 1) {
        arg0->state = 3;
    }
}

void func_8010C720(StgRec *arg0) {
    arg0->f395 -= 8;
    if (arg0->f395 < 0x21) {
        arg0->state = 4;
        arg0->fCA &= 0xFD;
    }
}

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_8010C758);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_8010C7F4);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_8010C8BC);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_8010C9A8);

s32 func_80048E6C(u8 *rec);
s32 func_8004B414(u8 *rec);
extern u32 D_8011E07C[];

void func_8010CAB4(StgRec *arg0) {
    s32 temp_s1;
    u8 *blk;
    s8 temp_v0;
    u8 temp_v0_2;

    blk = (u8 *)arg0 + 0xC4; /* PS1-layout: the block at 0xC4 (word, then flags at +6) */
    PS1_FN(StgFn, D_8011E07C[arg0->state])(arg0);
    if (arg0->f03 == 2) {
        temp_v0 = *(s8 *)((u8 *)arg0 + 0x66); /* PS1-layout: byte 0x66 (the low byte of f66) */
        if (temp_v0 == 0) {
            *(s16 *)((u8 *)arg0 + 0x15E) = -0x8000; /* PS1-layout */
            *((u8 *)arg0 + 0x66) = 0;
            *((u8 *)arg0 + 0x65) = 0;
            *((u8 *)arg0 + 0x64) = 0;
        } else {
            arg0->f15E = (u16)((*((u8 *)arg0 + 0x64) & 0x1F) | ((*((u8 *)arg0 + 0x65) & 0x1F) << 5) | ((temp_v0 & 0x1F) << 0xA));
            *((u8 *)arg0 + 0x64) = (u8)(*((u8 *)arg0 + 0x64) - 4);
            *((u8 *)arg0 + 0x65) = (u8)(*((u8 *)arg0 + 0x65) - 4);
            if (*(s8 *)((u8 *)arg0 + 0x64) < 0) {
                *((u8 *)arg0 + 0x64) = 0;
                *((u8 *)arg0 + 0x65) = 0;
                arg0->f15E = (u16)(arg0->f15E | 0x8000);
            }
            if ((s16)arg0->f15E & 0x8000) {
                temp_v0_2 = (u8)*((u8 *)arg0 + 0x66) - 1;
                *((u8 *)arg0 + 0x66) = temp_v0_2;
                if ((s8)temp_v0_2 < 0) {
                    *((u8 *)arg0 + 0x66) = 0;
                }
            }
        }
    }
    func_80032488(arg0);
    *(s32 *)blk = func_8004B414((u8 *)arg0);
    temp_s1 = func_80048E6C((u8 *)arg0);
    if (!(blk[6] & 0x40)) {
        if ((temp_s1 - *(s16 *)((u8 *)arg0 + 0x2E)) >= 0x10) { /* PS1-layout: halfword at 0x2E */
            if (arg0->f09 != 5) {
                arg0->f09 = 5;
                arg0->state = 0;
                arg0->fAC = 6;
                func_800322A8((u8 *)arg0, 6, 0);
            }
        } else {
            if (arg0->f09 == 5) {
                if (arg0->state != 2) {
                    arg0->state = 2;
                    arg0->fAC = 7;
                    func_800322A8((u8 *)arg0, 7, 0);
                    arg0->f74 = 0;
                }
            }
            arg0->pos.y = temp_s1;
            arg0->f20 = (s32)((u32)temp_s1 << 0x10);
        }
    }
}

void func_8010CC98(StgRec *arg0) {
    if (arg0->fA6 == 1) {
        arg0->f46 = -0x200;
        arg0->state = 1;
        arg0->f74 = 1;
        func_8001A050(0x15F, &arg0->pos);
    }
}

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_8010CCE0);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_8010CD7C);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_8010CDEC);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_8010D0C0);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_8010D148);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_8010D248);

void func_8010D2FC(u8 *arg0) {
    func_8010BCC8(arg0);
    /* PS1-layout: bytes at +0x387 and +0x64..0x66 of an unidentified record */
    arg0[0x387] = 1;
    arg0[0x64] = 0x10;
    arg0[0x65] = 0x10;
    arg0[0x66] = 0x10;
}

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_8010D33C);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_8010D3A4);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_8010D45C);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_8010D4FC);

extern u32 D_8011E09C[];

void func_8010D584(ObjHdr *h) {
    StgRec *arg0 = (StgRec *)h;
    PS1_FN(StgFn, D_8011E09C[arg0->f08])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_8010D5C0);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_8010D6EC);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_8010D838);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_8010DA68);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_8010DAFC);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_8010DB84);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_8010DC7C);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_8010DCB4);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_8010DD00);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_8010DD90);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_8010DDF4);

extern u32 D_8011E0D8[];

void func_8010DED8(StgRec *arg0) {
    PS1_FN(StgFn, D_8011E0D8[arg0->state])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_8010DF14);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_8010DFF4);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_8010E12C);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_8010E168);

void func_8010E248(StgRec *);
void func_8010E2C8(StgRec *);

void func_8010E208(StgRec *arg0) {
    if (arg0->state == 0) {
        func_8010E248(arg0);
    } else {
        func_8010E2C8(arg0);
    }
}

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_8010E248);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_8010E2C8);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_8010E33C);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_8010E360);

void func_8010E3B0(void) {}

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_8010E3B8);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_8010E3D0);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_8010E3FC);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_8010E430);

void func_8010E460(u8 *arg0) {
    func_80031824(arg0);
}

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_8010E480);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_8010E7BC);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_8010E94C);

s32 func_8010F8E8();
extern u32 D_8011E110[];

void func_8010EA34(StgRec *arg0) {
    s16 temp_v0;
    s16 temp_v0_2;

    if ((s8) func_8010F8E8() < 0) {
        arg0->f08 = 5;
        arg0->f09 = 0;
        return;
    }
    PS1_FN(StgFn, D_8011E110[arg0->f09])(arg0);
    temp_v0 = arg0->sub.f4;
    if (temp_v0 != 0) {
        arg0->sub.f4 = (s16) (temp_v0 - 1);
    }
    temp_v0_2 = arg0->f350;
    if (temp_v0_2 != 0) {
        arg0->f350 = (s16) (temp_v0_2 - 1);
    }
}

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_8010EAC8);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_8010EB04);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_8010EB94);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_8010EC64);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_8010ED68);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_8010ED90);

s8 func_8010FA68();
extern u32 D_8011E128[];

void func_8010EDD4(StgRec *arg0) {
    s8 temp_v0;

    temp_v0 = func_8010FA68();
    if (temp_v0 != 0) {
        if (temp_v0 < 0) {
            arg0->f08 = 4;
            arg0->f09 = 0;
            arg0->fAC = 9;
            arg0->sub.f4 = 0;
            arg0->sub.flags &= 0xFFFD;
            return;
        }
    } else if ((s8) func_8010F8E8(arg0) < 0) {
        arg0->f08 = 5;
        arg0->f09 = 0;
        return;
    }
    PS1_FN(StgFn, D_8011E128[arg0->f09])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_8010EE7C);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_8010EEB0);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_8010EEF4);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_8010EF20);

extern u32 D_8011E134[];

void func_8010F020(StgRec *arg0) {
    PS1_FN(StgFn, D_8011E134[arg0->f09])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_8010F05C);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_8010F0A4);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_8010F1B8);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_8010F2D4);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_8010F3A0);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_8010F4A4);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_8010F51C);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_8010F780);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_8010F888);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_8010F8B4);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_8010F8E8);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_8010FA68);

void func_8003346C(u8 *arg0);
void func_80033A28(u8 *arg0);
extern u32 D_8011E154[];

void func_8010FBB8(ObjHdr *h) {
    StgRec *arg0 = (StgRec *)h;
    StgMove *m = (StgMove *)arg0;
    StgTabRec *t;
    u8 temp_a1;

    arg0->fAD = arg0->fAC;
    *(Bytes8 *)&m->pos2 = *(Bytes8 *)&m->pos;
    m->fix2 = m->fix;
    *(Bytes8 *)&m->rot2 = *(Bytes8 *)&m->rot;
    *(u16 *)((u8 *)arg0 + 0x15E) = 0x4210; /* PS1-layout: halfword over the upper half of f15C */
    t = (StgTabRec *)((u8 *)arg0 + 0x4E0); /* PS1-layout: the sub-record and the words after it (0x4EC position, 0x4F4 flags/link) */
    t->f02 = (s16)rand();
    PS1_FN(StgFn, D_8011E154[arg0->f08])(arg0);
    if (t->f00 & 0x10) {
        temp_a1 = arg0->fAC;
        if (arg0->fAD != temp_a1) {
            func_800322A8((u8 *)arg0, temp_a1, 0);
        } else {
            func_80032488(arg0);
        }
    } else {
        func_80033A28((u8 *)arg0);
        func_8003346C((u8 *)arg0);
    }
    if (arg0->f00 & 2) {
        func_8002C8CC((u8 *)arg0, 0x100, 0x200, 0);
    }
    if ((arg0->f00 & 1) && (t->f00 & 8)) {
        *(Bytes8 *)((u8 *)t + 0xC) = *(Bytes8 *)((u8 *)arg0 + 0x180); /* PS1-layout: the 8 bytes at 0x180 to 0x4EC */
        func_800341BC((u8 *)t + 0xC, 0xD0, 0, 0x8000, arg0->f01, (u8 *)t + 0x14, (u16)t->f08 | 0x04880008, 0x800000, 0);
    }
    *(u32 *)((u8 *)t + 0x14) = 0; /* PS1-layout: word at 0x4F4 */
}

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_8010FD88);

void func_8005D6E8(u8 *);
void func_80112918(u8 *);

void func_8001DA8C(u32 n);
extern u32 D_8011E168[];
extern s8 Game_stage;

void func_80110018(StgRec *arg0) {
    u16 *fl = (u16 *)arg0->f4E0;
    u16 fv;

    if (func_8003648C((u8 *)arg0 + 0x504, (u8 *)arg0) != 0) {
        fl[0] |= 0x20;
    } else {
        fl[0] &= 0xFFDF;
    }
    if (fl[0] & 2) {
        func_80112918((u8 *)arg0);
    }
    PS1_FN(StgFn, D_8011E168[arg0->f09])(arg0);
    if (fl[0] & 1) {
        if (arg0->f6E <= 0) {
            arg0->f09 = 0;
            if (Game_stage == 0) {
                fv = fl[0];
                if (!(fv & 0x40)) {
                    fl[0] = fv | 0x40;
                    func_8001DA8C(0x606);
                    func_8005D6E8((u8 *)arg0);
                }
            }
        } else {
            s32 m = arg0->f09;
            switch (m) {
            case 2:
                arg0->f09 = 1;
                break;
            case 3:
                arg0->f09 = arg0->f0D;
                break;
            case 0:
            case 4:
                arg0->f09 = 3;
                arg0->f0D = 1;
                break;
            default:
                if (fl[0] & 0x20) {
                    arg0->f09 = 1;
                } else {
                    arg0->f09 = 0;
                }
                break;
            }
        }
        *(u16 *)&arg0->state = 0;
        fl[0] &= 0xFFFE;
    }
    if (((StgTabRec *)fl)->f0A != 0) {
        ((StgTabRec *)fl)->f0A = ((StgTabRec *)fl)->f0A - 1;
    }
}

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_801101D4);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_801103D0);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_80110410);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_8011047C);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_801106F0);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_801109A4);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_80110CA0);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_801110E8);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_80111218);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_80111450);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_80111508);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_80111650);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_80111B08);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_80111DC0);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_801120A8);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_8011243C);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_801127A4);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_80112918);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_80112B5C);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_80112C84);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_80112E7C);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_801130F0);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_801131FC);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_80113490);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_801135DC);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_80113878);

void func_8011396C(StgRec *arg0, StgFx *arg1) {
    arg1->kind = 5;
    arg1->f2 = 0x80;
    if (arg0->state == 0) {
        arg1->f3 = 0x42;
    } else {
        arg1->f3 = 2;
    }
    arg1->f38 = arg0->pos;
}

void func_801139C4(StgRec *arg0, StgFx *arg1) {
    arg1->kind = 1;
    arg1->f2 = 0x19;
    arg1->f3 = 0;
    arg1->f38 = arg0->pos;
}

extern u32 D_8011E2BC[];

void func_80113A00(StgRec *arg0) {
    PS1_FN(StgFn, D_8011E2BC[arg0->f08])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_80113A3C);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_80113D08);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_80113F64);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_8011417C);

void func_80114394(u8 *arg0) {
    func_800318D8(arg0);
}

extern u32 D_8011E2D8[];

/* ObjCallR handler (objhdr.h): no result. */
void func_801143B4(ObjHdr *h) {
    PS1_FN(StgFn, D_8011E2D8[((StgRec *)h)->f08])((StgRec *)h);
    *(u32 *)((u8 *)(StgRec *)h + 0xD0) = 0; /* PS1-layout */
}

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_80114400);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_801144E8);

void func_801149F0(StgRec *h) {
    u8 *arg0 = (u8 *)h;
    func_800318D8(arg0);
}

void func_80114A10(void) {}

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_80114A18);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_80114D5C);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_80114EE0);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_80115014);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_801157F0);

extern u32 D_8011E304[];

/* ObjCallR handler (objhdr.h): no result. */
void func_80115898(ObjHdr *h) {
    PS1_FN(StgFn, D_8011E304[((StgRec *)h)->f08])((StgRec *)h);
    *(u32 *)((u8 *)(StgRec *)h + 0xBC) = 0; /* PS1-layout */
}

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_801158E4);

extern u32 D_8011E310[];
extern s32 D_8011E9B8[3]; /* the scale vector: x here, y = D_8011E9BC, z = D_8011E9C0 (each also stored through its own symbol) */
extern s32 D_8011E9BC;
extern s32 D_8011E9C0;
void func_80115A0C(StgRec *arg0) {
    StgMove *m = (StgMove *)arg0;
    StgPos *pos = &m->pos;
    MATRIX *mat;

    *(Bytes8 *)&m->pos2 = *(Bytes8 *)&m->pos;
    m->fix2 = m->fix;
    *(Bytes8 *)&m->rot2 = *(Bytes8 *)&m->rot;
    arg0->fB4 = 0x808080;
    *(s16 *)((u8 *)arg0 + 0xCE) = (s16)rand(); /* PS1-layout: halfword over the upper half of fCC */
    if (*(u32 *)&arg0->fBC & 0x39000000) { /* PS1-layout: word over fBC and fBE */
        func_8001A050(0xA3, pos);
    }
    PS1_FN(StgFn, D_8011E310[arg0->f09])(arg0);
    *(Bytes8 *)((u8 *)arg0 + 0xAC) = *(Bytes8 *)&m->pos; /* PS1-layout: the 8 bytes at 0xAC */
    mat = (MATRIX *)((u8 *)arg0 + 0x8C); /* PS1-layout: the matrix, translation included, from 0x8C */
    RotMatrix((SVECTOR *)&m->rot, mat);
    D_8011E9B8[0] = 0x200;
    D_8011E9BC = 0x200;
    D_8011E9C0 = 0x200;
    ScaleMatrix(mat, (VECTOR *)D_8011E9B8);
    if (arg0->f00 & 2) {
        func_8002C8CC((u8 *)arg0, 0x50, 0x200, 0);
    }
    if (arg0->f00 & 1) {
        func_800341BC((u8 *)pos, 0x50, 0, 0xE000, arg0->f01, (u8 *)arg0 + 0xBC, /* PS1-layout */ ((arg0->f03 & 0x7F) * 2) | 0x29000000, 0, 0x80);
    }
}

void func_80115BD0(StgRec *h) {
    u8 *arg0 = (u8 *)h;
    func_800318D8(arg0);
}

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_80115BF0);

extern u32 D_8011E314[];

void func_80115D78(StgRec *arg0) {
    PS1_FN(StgFn, D_8011E314[arg0->f08])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_80115DB4);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_80115E60);

void func_80115E60(void *);
extern u16 D_8011E388[];

void func_8011600C(StgRec *arg0) {
    u16 temp_v0;
    u16 temp_v1;

    if ((rand() & 0xF) < 0xE) {
        *(u8 *)((u8 *)arg0 + 0xCD) = rand() & 1; /* PS1-layout: the byte at 0xCD inside fCC */
        arg0->f44 = 0x64;
        arg0->f46 = 0;
        arg0->f4E = 0;
        temp_v0 = D_8011E388[rand() & 7];
        arg0->f09 = 0;
        *(u16 *)((u8 *)arg0 + 0xCE) = temp_v0; /* PS1-layout: the halfword at 0xCE inside fCC */
    } else {
        temp_v1 = D_8011E388[rand() & 7];
        arg0->f09 = 2;
        *(u16 *)&arg0->fD0 = temp_v1;
    }
    arg0->state = 0;
    func_80115E60(arg0);
}

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_801160BC);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_80116104);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_801161E0);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_801162EC);

void func_801163B4(StgRec *);
void func_801163F0(StgRec *);

void func_80116374(StgRec *arg0) {
    if (arg0->state == 0) {
        func_801163B4(arg0);
    } else {
        func_801163F0(arg0);
    }
}

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_801163B4);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_801163F0);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_801164BC);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_8011650C);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_8011656C);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_8011661C);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_801166C4);

void func_8011678C(StgRec *);
void func_80116800(StgRec *);

void func_8011674C(StgRec *arg0) {
    if (arg0->state == 0) {
        func_8011678C(arg0);
    } else {
        func_80116800(arg0);
    }
}

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_8011678C);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_80116800);

void func_80116968(StgRec *);
void func_80116A30(StgRec *);

void func_80116928(StgRec *arg0) {
    if (arg0->state == 0) {
        func_80116968(arg0);
    } else {
        func_80116A30(arg0);
    }
}

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_80116968);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_80116A30);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_80116AB8);

void func_80116BB8(u8 *arg0) {
    func_800318D8(arg0);
}

extern u32 D_8011E398[];

void func_80116BD8(StgRec *arg0) {
    PS1_FN(StgFn, D_8011E398[arg0->f08])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_80116C14);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_80116EA4);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_80116F08);

void func_80116FEC(StgFx *arg0) {
    if (arg0->f24 <= 0) {
        func_80031988((u8 *)arg0);
        return;
    }
    arg0->f24 -= 8;
    arg0->f18 -= arg0->f26;
}

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_80117040);

extern u32 D_8011E3AC[];

void func_801170B0(StgRec *arg0) {
    PS1_FN(StgFn, D_8011E3AC[arg0->f08])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_801170EC);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_80117180);

void func_801171FC(void) {}

void func_80117204(void) {}

extern u32 D_8011E3BC[];

void func_8011720C(StgRec *arg0) {
    PS1_FN(StgFn, D_8011E3BC[arg0->f08])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_80117248);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_80117300);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_80117354);

extern u32 D_8011E41C[];

void func_80117488(StgRec *arg0) {
    PS1_FN(StgFn, D_8011E41C[arg0->f08])(arg0);
}

void func_801174C4(StgRec *arg0) {
    arg0->f09 = 0;
    arg0->state = 0;
    arg0->f0B = 0;
    arg0->f08++;
}

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_801174E0);

extern u32 D_8011E424[];

void func_80117878(StgRec *arg0) {
    PS1_FN(StgFn, D_8011E424[arg0->f08])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_801178B4);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_801179AC);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_80117E6C);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_80118308);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_8011864C);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_80118704);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_80118878);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_8011893C);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_80118A68);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_80118B04);

extern u32 D_8011E4D8[];

void func_80118B30(ObjHdr *h) {
    StgRec *arg0 = (StgRec *)h;
    PS1_FN(StgFn, D_8011E4D8[arg0->f08])(arg0);
    arg0->f30 = 0;
}

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_80118B7C);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_80118C3C);

void func_80118D98(StgRec *h) {
    u8 *arg0 = (u8 *)h;
    func_80031A4C(arg0);
}

void func_80118DB8(void) {}

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_80118DC0);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_80118FC0);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_80119074);

void func_80119374(StgRec *arg0) {
    arg0->f00 |= 2;
    arg0->f08++;
}

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_80119390);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_80119404);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_801194C8);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_801195F4);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_80119694);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_801196C0);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_80119A5C);

void func_80119D50(StgRec *arg0) {
    arg0->f00 |= 2;
    arg0->f08++;
}

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_80119D6C);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_80119DE0);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_80119EA4);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_80119FD0);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_8011A070);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_8011A09C);

INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text", func_8011A440);
