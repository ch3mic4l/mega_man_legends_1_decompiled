#include "common.h"
#include "ps1ptr.h"
#include "psyq/libgte.h"
#include "psyq/libgpu.h"
#include "stgturn.h"
#include "stgmove.h"
#include "ovl/stgrec.h"
#include "stgspawn.h"
#include "actoranim.h"
#include "scene.h"
#include "psyq/libc.h"
#include "memmap.h"
#include "objhdr.h"
#include "stagedata.h"
#include "actorhelpers.h"
#include "playerpos.h"
#include "plwork.h"
extern s16 D_800B51C4[4]; /* Player_work + 0x14: the position halfwords and the pad halfword; the callers copy all eight bytes (PS1-layout) */

extern u8 D_80130610[];

s32 func_8003648C(void *, void *);


s16 func_8010BE58(StgRec *, s32);

void func_80053A30(void);
s32 func_80053A08(s32, s32);
extern s8 D_800C1B10;

void func_80117758(void *arg0);

s32 func_80107110(s32 arg0);

void func_801022DC(s32 arg0, s32 arg1);

void func_80017C30(u32);
void func_8002F9C4(u8 *, u8 *);
void func_800322A8(u8 *, s32, s32);
void func_80032488(void *);


void func_800319F4(u8 *arg0);

void func_80031988(u8 *arg0);

void func_80031A4C(u8 *arg0);

void func_800318D8(u8 *arg0);

void func_8003187C(u8 *arg0);

void func_80031824(u8 *arg0);

extern s8 D_800B5320;
extern u32 D_8012D648[], D_8012D7C0[], D_8012D81C[], D_8012D8FC[], D_8012D984[], D_8012DA0C[];

void func_801006F8(void) {
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x58)) = PS1_A(D_8012D648);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x5C)) = PS1_A(D_8012D7C0);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x60)) = PS1_A(D_8012D81C);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x64)) = PS1_A(D_8012D8FC);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x68)) = PS1_A(D_8012D984);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x6C)) = PS1_A(D_8012DA0C);
    D_800B5320 = 0;
}

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_80100768);

extern u32 D_800989FC;
void func_8010097C(void) {
    D_800989FC = 0;
}

extern s8 D_800C1B62[];
extern s8 D_800C1B61[];
extern u32 D_8012E8DC[];
extern u8 D_800989F8[];
void func_8010098C(void) {
    PS1_FN(StgFn, PS1_P(u32, D_8012E8DC[*(s8 *)&D_800C1B62])[*(s8 *)&D_800C1B61])((StgRec *)D_800989F8);
}

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_801009E0);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_80100A80);

void func_8001DF10();
extern s32 D_8012E944;

void func_80100B70(StgRec *arg0) {
    if (func_8001DA58(0x7B0U) != 0) {
        func_8001DDE4(0);
        return;
    }
    switch (arg0->f04) {
    case 0:
        if (func_8001DA58(0x57U) == 0) {
            func_8001DF10(&D_8012E944);
            arg0->f04 = 1;
        } else {
            arg0->f04 = 0xFF;
        }
        return;
    case 1:
        if (func_8001DA58(0x57U) != 0) {
            func_8001DA8C(0x57U);
            func_8001DDE4(0x44);
            arg0->f04 = 0xFF;
        }
        break;
    }
}

void func_80100C24(StgRec *arg0) {
    if (func_8001DA58(0x7B0) != 0) {
        func_8001DDE4(0);
    }
}

void func_80100C54(StgRec *arg0) {}

void func_80100C5C(StgRec *arg0) {
    if (func_8001DA58(0x7B0) != 0) {
        func_8001DDE4(0);
    }
}

void func_80100C8C(StgRec *arg0) {}

void func_80100C94(StgRec *arg0) {}

void func_80100C9C(StgRec *arg0) {}

void func_80100CA4(StgRec *arg0) {}

void func_80100CAC(StgRec *arg0) {}

void func_80100CB4(StgRec *arg0) {}

void func_80100CBC(StgRec *arg0) {}

void func_80100CC4(StgRec *arg0) {}

void func_80100CCC(StgRec *arg0) {}

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_80100CD4);

void func_80100DB8(StgRec *arg0) {}

extern u32 D_8012E94C[];

void func_80100DC0(StgRec *arg0) {
    PS1_FN(StgFn, D_8012E94C[arg0->f04])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_80100DFC);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_80100FC4);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_801010E8);

void Cd_enqueue_4_id(u32);
s32 Cd_is_busy(void);
s32 func_8001D878(void);
void func_8001F158();

void func_8001F158(void);

void func_80101304(StgRec *arg0) {
    switch (arg0->f06) {
    case 0:
        if (Cd_is_busy() == 0) {
            arg0->f06 = arg0->f06 + 1;
        }
        return;
    case 1:
        if (arg0->f10 >= 0x96) {
            Cd_enqueue_4_id(0x20000017);
            arg0->f06 = arg0->f06 + 1;
        }
        return;
    case 2:
        if (func_8001D878() != 0) {
            arg0->f05 = 1;
            arg0->f06 = 0;
            arg0->state = (u8)(arg0->state & 0x7F);
            func_8001F158();
        }
        break;
    }
}

void func_801013D4(void) {}

s32 func_8003AC9C(s32 slot, s32 key);
extern u8 D_8012E958[];
extern s16 D_801396F4;

void func_801013DC(StgRec *arg0) {
    s8 temp_v0;
    s8 var_s0;

    var_s0 = 1;
    if (arg0->f10 == 0) {
        func_8003AC9C(D_801396F4, 0x70000);
        do {
            func_8001EAE8(D_8012E958 + var_s0 * 0x14);
            temp_v0 = var_s0 + 1;
            var_s0 = temp_v0;
        } while (temp_v0 < 0xB);
    }
}

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_80101464);

void func_80101494(void) {}

void func_8010149C(void) {}

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_801014A4);

void func_8010158C(StgRec *arg0) {
    s8 i;
    s32 mask;

    if (arg0->f10 == 0) {
        i = 4;
        mask = ~2;
        do {
            u8 *p = PS1_P(u8, ((u32 *)arg0)[9 + i]); /* PS1-layout: the object words from 0x24 */

            i++;
            *p &= mask;
        } while (i < 0xA);
    }
}

void func_801015E4(void) {}

void func_801015EC(void) {}

void func_801015F4(void) {}

void func_801015FC(void) {}

void func_80101604(void) {}

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_8010160C);

void func_801017F4(void) {}

void func_801017FC(void) {}

void func_80101804(void) {}

void func_8010180C(void) {}

void func_80101814(void) {}

void func_8010181C(void) {}

void func_80101824(void) {}

void func_8010182C(StgRec *arg0) {
    StgRec *temp_v0;

    if (arg0->f10 == 0) {
        temp_v0 = PS1_P(StgRec, arg0->f24);
        temp_v0->pos.y = -1;
        temp_v0->pos.z = -0x200;
        temp_v0->f20 = 0xFFFF0000;
        temp_v0->f24 = 0xFE000000;
        temp_v0->pos.x = 0;
        temp_v0->f1C = 0;
        temp_v0->f58 = 0;
        temp_v0->f54 = 0;
        temp_v0->f56 = 0x800;
        arg0->f06 = 0;
    }
}

void func_80101884(void) {}

void func_8010188C(void) {}

void func_80101894(void) {}

void func_8010189C(StgRec *arg0) {
    s8 temp_v0_2;
    s8 var_s0;
    StgMove *temp_v0;

    var_s0 = 0xE;
    if (arg0->f10 == 0) {
        temp_v0 = PS1_P(StgMove, *(u32 *)&arg0->f50); /* PS1-layout */
        temp_v0->pos.y = -1;
        temp_v0->pos.z = 0x400;
        temp_v0->fix.y = -0x10000;
        temp_v0->pos.x = 0;
        temp_v0->fix.x = 0;
        temp_v0->fix.z = 0x04000000;
        temp_v0->rot.z = 0;
        temp_v0->rot.x = 0;
        temp_v0->rot.y = 0;
        do {
            func_8001EAE8(D_8012E958 + var_s0 * 0x14);
            temp_v0_2 = var_s0 + 1;
            var_s0 = temp_v0_2;
        } while (temp_v0_2 < 0x12);
    }
}

void func_8010194C(void) {}

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_80101954);

void func_80101A8C(StgRec *arg0) {
    if (arg0->f10 >= 5) {
        func_801022DC((s32)PS1_A(arg0), 0);
    }
}

void func_80101AC0(StgRec *arg0) {
    u8 *temp_a0;
    u8 *temp_v1;
    u8 temp_v0;

    if (arg0->f10 == 0) {
        temp_a0 = func_80031618();
        if (temp_a0 != NULL) {
            temp_v1 = PS1_P(u8, arg0->f24);
            temp_a0[0] = 1;
            temp_a0[2] = 0x1C;
            temp_a0[3] = 2;
            temp_v0 = temp_v1[1];
            temp_a0[0xD] = 0;
            temp_a0[0xC] = temp_v0;
        }
    }
    func_801022DC((s32)PS1_A(arg0), 0);
}

void func_80101B38(s32 arg0) {
    func_801022DC(arg0, 0x1);
}

void func_80101B58(s32 arg0) {
    func_801022DC(arg0, 0x2);
}

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_80101B78);

void func_80101BF0(StgRec *arg0) {
    u16 temp_v0;
    StgMove *temp_v1;

    temp_v1 = PS1_P(StgMove, *(u32 *)&arg0->f50); /* PS1-layout */
    temp_v0 = temp_v1->pos.z + 3;
    temp_v1->pos.z = temp_v0;
    temp_v1->fix.z = (s32)((u32)temp_v0 << 0x10);
}

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_80101C14);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_80101D40);

void func_80101DB8(void) {}

void func_80101DC0(StgRec *arg0) {
    StgMove *temp_a1;

    if (arg0->f10 == 0) {
        temp_a1 = PS1_P(StgMove, arg0->f28);
        temp_a1->pos.x = -0x1EA;
        temp_a1->pos.z = -0x99C;
        temp_a1->fix.x = 0xFE160000;
        temp_a1->fix.z = 0xF6640000;
        temp_a1->pos.y = -1;
        temp_a1->fix.y = 0xFFFF0000;
        temp_a1->rot.z = 0;
        temp_a1->rot.x = 0;
        temp_a1->rot.y = 0x9C8;
        temp_a1 = PS1_P(StgMove, arg0->f2C);
        temp_a1->pos.x = -0x19E;
        temp_a1->pos.z = -0x950;
        temp_a1->fix.x = 0xFE620000;
        temp_a1->pos.y = -1;
        temp_a1->fix.y = 0xFFFF0000;
        temp_a1->fix.z = 0xF6B00000;
        temp_a1->rot.z = 0;
        temp_a1->rot.x = 0;
        temp_a1->rot.y = 0;
    }
}

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_80101E54);

void func_80101FFC(StgRec *arg0) {
    if (arg0->f10 < 0x55) {
        func_801022DC((s32)PS1_A(arg0), 1);
    }
}

void func_80102030(StgRec *arg0) {
    StgMove *temp_a2;

    if (arg0->f10 == 0) {
        temp_a2 = PS1_P(StgMove, arg0->f28);
        temp_a2->pos.x = 0x300;
        temp_a2->pos.y = -1;
        temp_a2->pos.z = -0x100;
        temp_a2->fix.x = 0x3000000;
        temp_a2->fix.y = 0xFFFF0000;
        temp_a2->fix.z = -0x1000000;
        temp_a2->rot.z = 0;
        temp_a2->rot.x = 0;
        temp_a2->rot.y = 0x300;
        temp_a2 = PS1_P(StgMove, arg0->f2C);
        temp_a2->pos.x = 0x200;
        temp_a2->pos.y = -1;
        temp_a2->pos.z = -0x2C0;
        temp_a2->fix.x = 0x2000000;
        temp_a2->fix.y = 0xFFFF0000;
        temp_a2->fix.z = 0xFD400000;
        temp_a2->rot.z = 0;
        temp_a2->rot.x = 0;
        temp_a2->rot.y = 0x500;
    }
}

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_801020C4);

void func_80102198(void) {}

void func_801021A0(void) {}

void func_801021A8(StgRec *arg0) {
    StgRec *temp_v0;

    if (arg0->f10 == 0) {
        temp_v0 = PS1_P(StgRec, arg0->f24);
        temp_v0->pos.y = -1;
        temp_v0->pos.z = 0x200;
        temp_v0->f20 = 0xFFFF0000;
        temp_v0->f24 = 0x02000000;
        temp_v0->pos.x = 0;
        temp_v0->f1C = 0;
        temp_v0->f58 = 0;
        temp_v0->f54 = 0;
        temp_v0->f56 = 0x800;
    }
}

void func_801021FC(StgRec *arg0) {
    StgMove *temp_t0;

    if (arg0->f10 == 0) {
        temp_t0 = PS1_P(StgMove, arg0->f28);
        temp_t0->pos.x = -0x1F;
        temp_t0->pos.y = -1;
        temp_t0->pos.z = -0x200;
        temp_t0->fix.x = 0xFFE10000;
        temp_t0->fix.y = 0xFFFF0000;
        temp_t0->fix.z = 0xFE000000;
        temp_t0->rot.z = 0;
        temp_t0->rot.x = 0;
        temp_t0->rot.y = 0x800;
        temp_t0 = PS1_P(StgMove, arg0->f2C);
        temp_t0->pos.x = 0x1F;
        temp_t0->pos.y = -1;
        temp_t0->pos.z = -0x200;
        temp_t0->fix.x = 0x1F0000;
        temp_t0->fix.y = 0xFFFF0000;
        temp_t0->fix.z = 0xFE000000;
        temp_t0->rot.z = 0;
        temp_t0->rot.x = 0;
        temp_t0->rot.y = 0x800;
    }
}

void func_80102288(void) {}

void func_80102290(StgRec *arg0) {
    if (arg0->f10 == 0xDC) {
        func_80017C30(0xA);
        arg0->state = (u8) (arg0->state | 0x80);
    }
}

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_801022DC);

extern u8 D_80139702;
extern u8 D_80139701;
extern u8 D_80139700;
extern u32 D_8012F74C[];
extern u32 D_80139708;
void func_80102438(s32 arg0) {
    u32 *p = &D_8012F74C[arg0];

    D_80139702 = 0;
    D_80139701 = 0;
    D_80139700 = 0;
    D_80139708 = *p;
}

extern u8 D_80139705;
extern u8 D_80139704;
extern u8 D_80139703;
extern u32 D_8012F794[];
extern u32 D_8013970C;
void func_80102470(s32 arg0) {
    u32 *p = &D_8012F794[arg0];

    D_80139705 = 0;
    D_80139704 = 0;
    D_80139703 = 0;
    D_8013970C = *p;
}

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_801024A8);

extern s16 D_800C3560;
extern s16 D_800C3562;
extern s16 D_800C3564;
extern s16 D_800C356A;
extern s8 D_800C356C;
extern s8 D_800C356D;
extern s8 D_800C356E;
extern s8 D_800C356F;
extern u8 D_800C3570;
extern u8 D_800C3571;

void func_80102590(s32 arg0) {
    D_800C356C = -1;
    D_800C356E = 0x1A;
    D_800C356F = (s8) arg0;
    D_800C3560 = 0;
    D_800C3562 = 0;
    D_800C3564 = 0;
    D_800C356A = 0;
    D_800C356D = 0;
    D_800C3571 = 0xFF;
    D_800C3570 = 0xFF;
}

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_801025F4);

u8 *func_80031618(void);
void func_8010282C(StgRec *arg0, s32 arg1) {
    u8 *temp_v0;

    temp_v0 = func_80031618();
    if (temp_v0 != NULL) {
        temp_v0[0] = 1;
        temp_v0[2] = 0x20;
        temp_v0[3] = (s8)arg1;
        temp_v0[6] = temp_v0[6] | 0x20;
        arg0->fA0 = PS1_A(temp_v0);
    }
}

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_8010288C);

void func_801029E8(StgRec *arg0) {
    switch (arg0->f10) {
    case 0x0:
        PS1_P(StgRec, arg0->f24)->f09 = 0;
        return;
    case 0x1E:
    case 0x28:
        PS1_P(StgRec, arg0->f24)->f09++;
        return;
    }
}

void func_80102A50(StgRec *arg0) {
    switch (arg0->f10) {
    case 0x0:
        PS1_P(StgRec, arg0->f24)->f09 = 0;
        return;
    case 0x78:
        PS1_P(StgRec, arg0->f24)->f09++;
        return;
    }
}

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_80102A9C);

void func_801024A8();

void func_80102C14(StgRec *arg0) {
    s32 temp_v1;
    StgRec *temp_v1_2;

    temp_v1 = arg0->f10;
    switch (temp_v1) {
    case 0x0:
        PS1_P(StgRec, arg0->f24)->f09 = 0;
        func_80102470(1);
        func_80102438(1);
        break;
    case 0x3C:
        temp_v1_2 = PS1_P(StgRec, arg0->f24);
        temp_v1_2->f09 = (u8) (temp_v1_2->f09 + 1);
        break;
    case 0x64:
        func_80102438(4);
        break;
    }
    func_801024A8();
}

void func_80102CA4(StgRec *arg0) {
    if (arg0->f10 == 0) {
        PS1_P(StgRec, arg0->f24)->f09 = 0;
    }
}

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_80102CC8);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_80102DD8);

void func_8010282C(StgRec *, s32);
extern u8 D_8012F7CC[0x14]; /* a 0x14-byte spawn record */

void func_80102E8C(StgRec *arg0) {
    StgRec *temp_v0;
    StgRec *temp_v1;
    u8 temp_v1_u8;

    if (arg0->f10 == 0) {
        func_80031988(PS1_P(u8, arg0->fA0));
        func_8010282C(arg0, 2);
        PS1_P(StgMove, arg0->f28)->rot.y = 0x800;
        temp_v0 = (StgRec *)func_8001EAE8(D_8012F7CC);
        temp_v1_u8 = PS1_P(StgRec, arg0->f28)->f01;
        *(u32 *)&temp_v0->f48 = 0; /* PS1-layout */
        temp_v0->f0C = temp_v1_u8;
    } else {
        temp_v1 = PS1_P(StgRec, arg0->f2C);
        *(s32 *)&temp_v1->f48 += 0x10; /* PS1-layout */
    }
}

extern s32 D_800BBACC;
extern s32 D_800BBAD0;
extern s16 D_800BBAD4;
extern s16 D_800BBAD6;
extern u8 D_8012F7E0[0x14]; /* a 0x14-byte spawn record */
extern s8 D_800BBAC8;

void func_80102F20(StgRec *arg0) {
    StgRec *temp_v1;
    StgRec *temp_v0;

    if (arg0->f10 == 0) {
        func_80031824(PS1_P(u8, arg0->f28));
        func_80031A4C(PS1_P(u8, arg0->f2C));
        func_80031988(PS1_P(u8, arg0->fA0));
        func_8010282C(arg0, 3);
        temp_v0 = (StgRec *)func_8001EAE8(D_8012F7E0);
        temp_v0->f09 = 1;
        *(u32 *)&temp_v0->f48 = 0; /* PS1-layout */
        D_800BBAC8 = 3;
        D_800BBAD4 = 0;
        D_800BBAD6 = 0;
        D_800BBACC = 0;
        D_800BBAD0 = 0;
        return;
    }
    temp_v1 = PS1_P(StgRec, arg0->f28);
    *(u32 *)&temp_v1->f48 = *(u32 *)&temp_v1->f48 + 0x30; /* PS1-layout */
}

extern s8 D_800BBAC8;
extern s32 D_800BBB04;
extern s32 D_800BBB08;
extern s16 D_800BBB0C;
extern s16 D_800BBB0E;
extern u8 D_8012F7F4[0x14]; /* a 0x14-byte spawn record */
extern s8 D_800BBB00;

void func_80102FEC(StgRec *arg0) {
    StgRec *temp_v0;
    StgRec *temp_v1;

    if (arg0->f10 == 0) {
        func_80031A4C(PS1_P(u8, arg0->f28));
        func_80031988(PS1_P(u8, arg0->fA0));
        temp_v0 = (StgRec *)func_8001EAE8(D_8012F7F4);
        temp_v0->f09 = 2;
        *(u32 *)&temp_v0->f48 = 0; /* PS1-layout */
        D_800BBAC8 = 0;
        D_800BBB00 = 3;
        D_800BBB0C = 0;
        D_800BBB0E = 0;
        D_800BBB04 = 0;
        D_800BBB08 = 0;
        return;
    }
    temp_v1 = PS1_P(StgRec, arg0->f28);
    *(u32 *)&temp_v1->f48 = *(u32 *)&temp_v1->f48 + 8; /* PS1-layout */
}

void func_80102590(s32 arg0);
extern s8 D_800BBB00;

void func_801030A8(StgRec *arg0) {
    if (arg0->f10 == 0) {
        func_80031A4C(PS1_P(u8, arg0->f28));
        D_800BBB00 = 0;
        func_80102590(0xA);
    }
}

extern s8 D_800BBB38;
extern u8 D_8012F808[];

void func_801030EC(StgRec *arg0) {
    if (arg0->f10 == 0) {
        func_80102590(0xD);
        D_800BBB38 = 3;
        func_8001EAE8(&D_8012F808[0x00]);
        func_8001EAE8(&D_8012F808[0x14]);
        func_8001EAE8(&D_8012F808[0x28]);
        func_8001EAE8(&D_8012F808[0x3C]);
        func_8001EAE8(&D_8012F808[0x50]);
        func_8001EAE8(&D_8012F808[0x64]);
        func_8001EAE8(&D_8012F808[0x78])[9] = 3;
    }
}

void func_8010317C(StgRec *arg0) {
    if (arg0->f10 == 0) {
        func_80031A4C(PS1_P(u8, arg0->f40));
    } else if (arg0->f10 == 0x78) {
        func_80017C30(8);
    }
}

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_801031C8);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_80103330);

void func_801033FC(StgRec *arg0) {
    switch (arg0->f10) {
    case 0x0:
        PS1_P(StgRec, arg0->f24)->f09 = 0;
        return;
    case 0x1E:
        PS1_P(StgRec, arg0->f24)->f09++;
        return;
    }
}

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_80103448);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_8010358C);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_801036F4);

extern u32 D_8012FED8[];

void func_801039A0(StgRec *arg0) {
    PS1_FN(StgFn, D_8012FED8[arg0->f04])(arg0);
}

extern u8 D_80139716;
extern u8 D_80139715;
extern u8 D_80139714;
extern u32 D_8012FF0C[];
extern u32 D_8013971C;
void func_801039DC(s32 arg0) {
    u32 *p = &D_8012FF0C[arg0];

    D_80139716 = 0;
    D_80139715 = 0;
    D_80139714 = 0;
    D_8013971C = *p;
}

extern u8 D_80139719;
extern u8 D_80139718;
extern u8 D_80139717;
extern u32 D_8012FF50[];
extern u32 D_80139720;
void func_80103A14(s32 arg0) {
    u32 *p = &D_8012FF50[arg0];

    D_80139719 = 0;
    D_80139718 = 0;
    D_80139717 = 0;
    D_80139720 = *p;
}

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_80103A4C);

void func_80103B34(s8 arg0, s16 arg1, s16 arg2, s16 arg3, u16 arg4) {
    D_800C356C = -1;
    D_800C356E = 0x1A;
    D_800C356F = arg0;
    D_800C3560 = arg1;
    D_800C3562 = arg2;
    D_800C3564 = arg3;
    D_800C356D = 0;
    D_800C3571 = 0xFF;
    D_800C3570 = 0xFF;
    D_800C356A = (s16) arg4;
}

/* The display buffer D_80098934 points at (PS1-layout, partial): its ordering table head at 0x74. */
typedef struct {
    u8 pad0[0x74];
    u32 ot;
} StgDB;
PS1_LAYOUT(StgDB, 0x78);
extern u32 D_80098934[];

/* A tile (TILE, 0x10 bytes) and the draw-mode word (DR_MODE, 0xC bytes) after it, both linked into the display buffer's
 * ordering-table head (0x74) with addPrim. */
void func_80103B9C(s8 arg0) {
    u32 *prim_ptr = (u32 *)MEMMAP_PTR(SCRATCHPAD(0x70));
    TILE *tile;
    DR_MODE *dm;
    StgDB *db;

    tile = PS1_P(TILE, *prim_ptr);
    setlen(tile, 3);
    tile->code = 0x60;
    tile->w = 0x140;
    tile->y0 = 0;
    tile->x0 = 0;
    tile->h = 0xF0;
    tile->r0 = arg0;
    tile->g0 = arg0;
    tile->b0 = arg0;
    tile->code |= 2;
    dm = PS1_P(DR_MODE, *prim_ptr + 0x10);
    *prim_ptr = PS1_A(dm);
    SetDrawMode(dm, 0, 0, 0x4F, 0);
    *prim_ptr += 0xC;
    db = PS1_P(StgDB, D_80098934[0]);
    addPrim(&db->ot, tile);
    addPrim(&db->ot, dm);
}

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_80103CB8);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_80103ECC);

void func_80103A4C(void);

void func_80104238(StgRec *arg0) {
    switch (arg0->f10) {
    case 0:
        arg0->f06 = 0;
        D_800B51B0[0] |= 1;
        func_80103A14(4);
        func_801039DC(1);
        break;
    case 15:
        func_80103A14(1);
        break;
    }
    func_80103A4C();
}

extern u8 D_8012FF78[0x14]; /* a 0x14-byte spawn record */

void func_80031988(u8 *arg0);

void func_801042B0(StgRec *arg0) {
    StgFx *temp_v1_2;

    if (arg0->f10 == 0) {
        func_80103B34(2, 0, 0, 0, 0U);
        func_8001EAE8(D_8012FF78);
        return;
    }
    if (arg0->f10 < 0x40) {
        temp_v1_2 = PS1_P(StgFx, arg0->f9C);
        temp_v1_2->f0D = temp_v1_2->f0D + 1;
        temp_v1_2 = PS1_P(StgFx, arg0->f98);
        temp_v1_2->f0D = temp_v1_2->f0D + 1;
    } else if (arg0->f10 == 0x40) {
        func_80031988(PS1_P(u8, arg0->f9C));
        func_80031988(PS1_P(u8, arg0->f98));
    }
}

void func_80104370(void) {}

extern u8 D_8012FF8C[];

void func_80104378(StgRec *arg0) {
    StgMove *temp_s0;

    temp_s0 = PS1_P(StgMove, arg0->f24);
    if (arg0->f10 == 0) {
        func_80103B34(0xB, 0, 0, 0, 0U);
        D_800B51B0[0] &= 0xFD;
        func_8001EAE8(D_8012FF8C);
        temp_s0->pos.y = -0x64;
        temp_s0->pos.x = 0;
        temp_s0->pos.z = -0xC8;
        ((StgRec *)temp_s0)->f46 = -0x18;
        temp_s0->fix.x = (s32)((u32)temp_s0->pos.x << 16);
        temp_s0->fix.y = (s32)((u32)temp_s0->pos.y << 16);
        temp_s0->fix.z = (s32)((u32)temp_s0->pos.z << 16);
    }
}

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_8010441C);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_80104630);

void func_80104740(StgRec *arg0) {
    StgRec *c;
    StgMove *m;

    c = PS1_P(StgRec, arg0->f24);
    m = (StgMove *)c;
    switch (arg0->f10) {
    case 0:
        m->pos.y = -0x190;
        m->pos.z = -0x50;
        ((s8 *)c)[0xFB] = -1; /* PS1-layout */
        ((s8 *)c)[0x103] = -1; /* PS1-layout */
        ((s8 *)c)[0x107] = -1; /* PS1-layout */
        c->f46 = 4;
        m->pos.x = 0;
        c->f44 = 0;
        c->f00 |= 2;
        m->fix.x = (s32)((u32)m->pos.x << 16);
        m->fix.y = (s32)((u32)m->pos.y << 16);
        m->fix.z = (s32)((u32)m->pos.z << 16);
        break;
    case 30:
        c->f46 = 0;
        break;
    }
}

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_801047D0);

void func_801048F8(StgRec *arg0) {
    s32 sel = arg0->f10;
    StgRec *obj = PS1_P(StgRec, arg0->f24);

    switch (sel) {
    case 0x0:
        arg0->f06 = 0;
        return;
    case 0x96:
        obj->f44 = 0x50;
        obj->f0C = 1;
        obj->f0D = 0x15;
        return;
    }
}

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_8010493C);

void func_80104A80(StgRec *arg0) {
    s16 sp18[3];
    StgMove *temp_s0;
    s32 temp_v1;
    s32 temp_v1_2;

    temp_s0 = PS1_P(StgMove, arg0->f24);
    if (arg0->f10 == 0) {
        func_80103B34(0xB, 0, 0, 0, 0U);
        temp_s0->pos.y = -1;
        temp_s0->pos.z = -0x15E;
        ((StgRec *)temp_s0)->f0C = 1;
        ((StgRec *)temp_s0)->f0D = 0x14;
        temp_s0->pos.x = 0;
        ((StgRec *)temp_s0)->f44 = 0;
        ((StgRec *)temp_s0)->f00 |= 2;
        temp_s0->fix.x = (s32)((u32)temp_s0->pos.x << 16);
        temp_s0->fix.y = (s32)((u32)temp_s0->pos.y << 16);
        temp_s0->fix.z = (s32)((u32)temp_s0->pos.z << 16);
    }
    sp18[0] = -0xF9;
    sp18[1] = -1;
    sp18[2] = -0x12;
    temp_v1 = func_80048C60(sp18);
    ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[temp_v1].a += 3;
    sp18[0] = 0xF9;
    sp18[1] = -1;
    sp18[2] = -0x12;
    temp_v1_2 = func_80048C60(sp18);
    ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[temp_v1_2].a -= 3;
}

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_80104BAC);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_80104CE8);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_80104EC8);

extern u32 D_80130508[];

void func_80105200(StgRec *arg0) {
    PS1_FN(StgFn, D_80130508[arg0->f04])(arg0);
}

extern u32 D_80130514[];

void func_8010523C(StgRec *arg0) {
    PS1_FN(StgFn, D_80130514[arg0->f04])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_80105278);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_80105488);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_80105598);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_801056D4);

void func_8010578C(void) {}

void func_80105794(void) {}

extern u8 D_80130534[0x14]; /* a 0x14-byte spawn record */

void func_80106F38(s8);

void func_8010579C(StgRec *arg0) {
    s32 mask;
    u8 *temp_v1;

    mask = ~2;
    if (arg0->f10 == 0) {
        D_800B51B0[0] &= mask;
        temp_v1 = PS1_P(u8, arg0->f24);
        *temp_v1 &= mask;
        func_8001EAE8(D_80130534);
        D_800BBB38 = 3;
        func_80106F38(0xD);
    }
    func_80107110(3);
}

extern u8 D_80130520[];
extern s8 D_80139734;

void func_80105818(StgRec *arg0) {
    s8 temp_v0;
    s8 var_s0;

    if (arg0->f10 == 0) {
        *PS1_P(u8, arg0->f28) &= 0xFD;
        var_s0 = 2;
        do {
            func_8001EAE8(D_80130520 + (var_s0 * 0x14));
            temp_v0 = var_s0 + 1;
            var_s0 = temp_v0;
        } while (temp_v0 < 0xB);
        D_80139734 = 0;
        arg0->f06 = 0;
    }
    if (arg0->f06 == 0) {
        if (func_80107110(0) != 0) {
            arg0->f06 = (u8)(arg0->f06 + 1);
        }
    } else {
        func_80107110(1);
    }
}

s32 func_801058F8(void) {
    return func_80107110(0x1);
}

extern u8 D_801305FC[0x14]; /* a 0x14-byte spawn record */

void func_80106F38(s8);

void func_80105918(StgRec *arg0) {
    s8 i;
    u8 *base;
    s32 mask;

    base = (u8 *)arg0;
    if (arg0->f10 == 0) {
        i = 2;
        mask = -3;
        do {
            *PS1_P(u8, *(u32 *)(base + 0x24 + 4 * i)) &= mask; /* PS1-layout */
            i++;
        } while (i < 0xB);
        D_800BBB38 = 0;
        func_8001EAE8(D_801305FC);
        func_80106F38(0xC);
    }
}


void func_8010599C(StgRec *arg0) {
    if (arg0->f10 == 0) {
        *PS1_P(u8, *(u32 *)&arg0->f50) &= 0xFD;
        D_800B51B0[0] |= 2;
        *PS1_P(u8, arg0->f24) |= 2;
        func_80106F38(0xF);
    }
}

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_80105A10);

void func_80105BA8(void) {}

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_80105BB0);


void func_80105BE0(StgRec *arg0) {
    if (arg0->f10 == 0) {
        D_800B51B0[0] |= 2;
    }
}

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_80105C10);

extern u8 D_800B55F8;

void func_80106FBC(s32 arg0);
void func_80106FF4(s32 arg0);

void func_80105D30(StgRec *arg0) {
    switch (arg0->f10) {                            /* irregular */
    case 0x32:
        D_800B55F8 = 0x85;
        func_80106FBC(0x16);
        func_80106FF4(0xE);
        return;
    case 0x78:
        D_800B55F8 = 0x86;
        func_80106FBC(0x17);
        func_80106FF4(0x14);
        return;
    }
}

void func_80105DA0(StgRec *arg0) {
    if (arg0->f10 == 0) {
        func_8001EAE8(D_80130610);
    }
}

void func_80105DD8(StgRec *arg0) {
    u8 *temp_v1;
    s32 mask;

    if (arg0->f10 == 0) {
        temp_v1 = D_800B51B0;
        D_800B55F8 = 0x30;
        mask = -3;
        *temp_v1 &= mask;
        *PS1_P(u8, *(u32 *)&arg0->f54) &= mask; /* PS1-layout */
        *PS1_P(u8, arg0->f28) |= 2;
        D_800BBB38 = 3;
        func_80106F38(0xD);
    }
    func_80107110(3);
}

extern s8 D_80139734;

void func_80105E70(StgRec *arg0) {
    s8 temp_v0;
    s8 var_a1;
    u8 *temp_a0;

    if (arg0->f10 == 0) {
        var_a1 = 2;
        do {
            temp_a0 = PS1_P(u8, *(u32 *)((u8 *)arg0 + 0x24 + 4 * var_a1)); /* PS1-layout */
            temp_v0 = var_a1 + 1;
            var_a1 = temp_v0;
            *temp_a0 |= 2;
        } while (temp_v0 < 0xB);
        D_80139734 = 0;
        arg0->f06 = 0;
    }
    if ((arg0->f06 == 0) && (func_80107110(2) != 0)) {
        arg0->f06 = arg0->f06 + 1;
    }
}

extern s8 D_80139734;

void func_80105F18(StgRec *arg0) {
    if (arg0->f10 == 0) {
        D_80139734 = 0;
        arg0->f06 = 0U;
    }
    if ((arg0->f06 == 0) && (func_80107110(2) != 0)) {
        arg0->f06 = (u8) (arg0->f06 + 1);
    }
}

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_80105F88);

void func_80106010(void) {}

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_80106018);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_80106278);

void func_80106400(StgRec *arg0) {
    s32 var_a0;

    switch (arg0->f10) {                            /* irregular */
    case 0x0:
        func_80106FBC(4);
        var_a0 = 4;
        break;
    case 0x1E:
        func_80106FBC(0x10);
        return;
    case 0x2D:
        var_a0 = 0xF;
        break;
    case 0x46:
        D_800B55F8 = 0x88;
        return;
    case 0x5F:
        var_a0 = 4;
        break;
    default:
        return;
    }
    func_80106FF4(var_a0);
}

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_801064A8);

void func_801064D8(StgRec *arg0) {
    s32 var_a0;
    u8 *temp_a1;

    temp_a1 = D_800B51B0;
    switch (arg0->f10) {
    case 0x0:
        temp_a1[0] |= 2;
        func_80106FBC(4);
        var_a0 = 4;
        break;
    case 0x136:
    case 0x1EA:
    case 0x78:
        func_80106FBC(0x10);
        return;
    case 0x262:
        D_800B55F8 = 0x89;
        func_80106FBC(0x11);
        var_a0 = 0x10;
        break;
    default:
        return;
    }
    func_80106FF4(var_a0);
}

void func_8010658C(StgRec *arg0) {
    switch (arg0->f10) {
    case 0:
        func_80106FBC(5);
        func_80106FF4(5);
        return;
    case 15:
        D_800B55F8 = 0x8A;
        func_80106FBC(0x12);
        return;
    case 20:
        func_80106FBC(0xC);
        func_80106FF4(6);
        return;
    }
}

void func_80106620(void) {}

extern u8 D_8013064C[];

void func_80106628(StgRec *arg0) {
    u8 *temp_v1;
    s32 mask;

    mask = ~2;
    if (arg0->f10 == 0) {
        D_800B51B0[0] &= mask;
        temp_v1 = PS1_P(u8, arg0->f24);
        *temp_v1 &= mask;
        func_8001EAE8(&D_8013064C[0]);
        func_8001EAE8(&D_8013064C[0x14]);
        func_80106F38(0x10);
    }
}

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_801066A0);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_8010693C);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_801069CC);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_80106AFC);

void func_80106B50(StgRec *arg0) {
    StgMove *c;

    if (arg0->f10 == 0) {
        D_800B51B0[0] &= ~2;
        c = PS1_P(StgMove, arg0->f24);
        c->pos.y = -0xC1;
        c->pos.z = 0x620;
        c->fix.y = (s32)0xFF3F0000;
        c->fix.z = 0x06200000;
        c->pos.x = 0;
        c->fix.x = 0;
        c->rot.z = 0;
        c->rot.x = 0;
        c->rot.y = 0x800;
        c->pad0[0] |= 2;
    }
}

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_80106BC8);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_80106E1C);

extern u16 D_800B55E8;
extern u16 D_800B55EA;
extern u16 D_800B55EC;
extern u16 D_800B55F2;

void func_80106F38(s8 arg0) {
    D_800C356F = arg0;
    D_800C356C = -1;
    D_800C356E = 0x17;
    D_800C356D = 0;
    D_800C3571 = 0xFF;
    D_800C3570 = 0xFF;
    D_800C3560 = (s16) D_800B55E8;
    D_800C3562 = (s16) D_800B55EA;
    D_800C3564 = (s16) D_800B55EC;
    D_800C356A = (s16) D_800B55F2;
}

extern u8 D_8013972E;
extern u8 D_8013972D;
extern u8 D_8013972C;
extern u32 D_801314EC[];
extern u32 D_80139724;
void func_80106FBC(s32 arg0) {
    u32 *p = &D_801314EC[arg0];

    D_8013972E = 0;
    D_8013972D = 0;
    D_8013972C = 0;
    D_80139724 = *p;
}

extern u8 D_80139731;
extern u8 D_80139730;
extern u8 D_8013972F;
extern u32 D_8013154C[];
extern u32 D_80139728;
void func_80106FF4(s32 arg0) {
    u32 *p = &D_8013154C[arg0];

    D_80139731 = 0;
    D_80139730 = 0;
    D_8013972F = 0;
    D_80139728 = *p;
}

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_8010702C);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_80107110);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_80107338);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_801074DC);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_801076CC);

void func_80107930(u8 *arg0) {
    func_80031824(arg0);
}

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_80107950);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_80107A80);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_80107BAC);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_80107D68);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_8010808C);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_80108318);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_80108620);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_80108720);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_80108958);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_80108C24);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_80108EC8);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_80109078);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_80109144);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_8010927C);

extern u32 D_80131B90[];

void func_80109540(StgRec *arg0) {
    PS1_FN(StgFn, D_80131B90[arg0->f08])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_8010957C);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_8010973C);

void func_801098F8(u8 *arg0) {
    func_80031824(arg0);
}

extern u32 D_80131BC0[];

void func_80109918(StgRec *arg0) {
    PS1_FN(StgFn, D_80131BC0[arg0->state])(arg0);
}

extern u8 D_80131BD0[][16];
s32 func_8010BE08(s32);
void func_80109954(StgRec *arg0) {
    u8 *row = D_80131BD0[arg0->f0E & 3];

    arg0->fAC = func_8010BE08(arg0->f02);
    arg0->f350 = row[rand() & 0xF];
    arg0->state++;
}

s32 func_8010BD68(s32);

void func_801099C4(StgRec *arg0) {
    arg0->f350--;
    if (arg0->f350 == 0) {
        if (arg0->f02 == 0x49) {
            arg0->f350 = 0x78;
        } else {
            arg0->f350 = 1;
        }
        arg0->fAC = func_8010BD68(arg0->f02);
        arg0->state++;
    }
}

void func_80109A38(StgRec *arg0) {
    if (arg0->f350 == 0 || --arg0->f350 == 0) {
        if (arg0->fA7 < 0) {
            if (arg0->f02 == 0x49) {
                arg0->fAC = 9;
                arg0->state++;
            } else {
                arg0->state = 0;
            }
        }
    }
}

void func_80109AA0(StgRec *arg0) {
    if (arg0->fA7 < 0) {
        arg0->state = 0;
    }
}

extern u32 D_80131C10[];

void func_80109ABC(StgRec *arg0) {
    PS1_FN(StgFn, D_80131C10[arg0->state])(arg0);
}

s16 func_8010BE58(StgRec *, s32);

void func_80109AF8(StgRec *arg0) {
    arg0->f35C = 0;
    arg0->f35E = arg0->f366 = arg0->f0E * 8;
    arg0->f44 = func_8010BE58(arg0, 1);
    arg0->f46 = 0;
    arg0->f48 = 0;
    arg0->state++;
}

extern u8 D_80131C7C[][16];
extern u8 D_80131C3C[];
s32 func_8010BE18(u8);
extern u8 D_80131C9C[];
void func_80109B50(StgRec *arg0) {
    StgSubTail *t;
    u8 *row = D_80131C7C[0];
    u8 *idx = D_80131C3C + ((u8)arg0->f0D & 0x30);
    u8 s;

    s = idx[rand() & 0xF];
    t = (StgSubTail *)&arg0->sub;
    switch (s) {
    case 0:
        arg0->fAC = func_8010BE18(arg0->f02);
        arg0->f44 = func_8010BE58(arg0, 1);
        break;
    case 1:
        arg0->fAC = func_8010BE08(arg0->f02);
        row = D_80131C7C[1];
        break;
    default:
        if (t->f16 == (s16)t->f1E) {
            s = 0xFF;
            break;
        }
        arg0->fAC = func_8010BE18(arg0->f02);
        arg0->f64 = (t->f14 != 0) ? t->fA : (t->fA + 0x800) & 0xFFF;
        row = D_80131C9C;
        break;
    }
    t->f8 = row[rand() & 0xF];
    if (s != 0xFF) {
        s32 st = arg0->state + 1;

        arg0->state = s + st;
    }
}

u8 func_8010BEA8(StgRec *, s32, s32);
void func_80109CB4(StgRec *arg0) {
    func_8002FEA4((u8 *)arg0, arg0->f44, 0, 0);
    if (--arg0->f35E == 0) {
        arg0->f64 = ((arg0->f35C != 0) ? ((u8)arg0->f0F & 0xF) : ((u8)arg0->f0F >> 4)) << 8;
        arg0->state = 5;
    } else if (--arg0->f350 == 0) {
        arg0->state = 1;
    } else if (func_8010BEA8(arg0, 0x40, 0x64) != 0) {
        arg0->fAC = func_8010BE08(arg0->f02);
        arg0->f350 = 0x3C;
        arg0->state = 9;
    }
}

void func_80109D98(u8 *arg0) {
    /* PS1-layout: halfword countdown at +0x350, flag byte at +0xA of an unidentified record */
    if (--*(s16 *)(arg0 + 0x350) == 0) {
        arg0[0xA] = 1;
    }
}

s16 func_80031D5C(s32, s32, s32);

void func_80109DC0(StgRec *arg0) {
    s16 delta;

    delta = func_80031D5C(arg0->f64, arg0->f56, 0x40);
    if (delta == 0) {
        arg0->state = 1;
        arg0->f35C = 1 - arg0->f35C;
        arg0->f35E = arg0->f366 - arg0->f35E;
    }
    arg0->f56 = (arg0->f56 + delta) & 0xFFF;
}

void func_80109E3C(StgRec *arg0) {
    s16 delta = func_80031D5C(arg0->f64, arg0->f56, 0x40);

    if (delta == 0) {
        arg0->f350 = 0x14;
        arg0->fAC = func_8010BE08(arg0->f02);
        arg0->state++;
    }
    arg0->f56 = (arg0->f56 + delta) & 0xFFF;
}

s32 func_8010BD68(s32);

void func_80109EB8(StgRec *arg0) {
    arg0->f350--;
    if (arg0->f350 == 0) {
        arg0->fAC = func_8010BD68(arg0->f02);
        arg0->f350 = 0x46;
        arg0->state++;
    }
}

s32 func_8010BE18(u8);
void func_80109F1C(StgRec *arg0) {
    StgSubTail *t = (StgSubTail *)&arg0->sub;

    if (arg0->fA7 < 0 && arg0->f02 != 0x49) {
        arg0->fAC = func_8010BE08(arg0->f02);
    }
    if (--t->f8 == 0) {
        if (arg0->f02 == 0x49) {
            arg0->fAC = 9;
            arg0->state = 10;
        } else {
            arg0->fAC = func_8010BE18(arg0->f02);
            arg0->state++;
        }
        arg0->f64 = (t->f14 != 0) ? t->fA : (t->fA + 0x800) & 0xFFF;
        t->f16 = t->f1E;
    }
}

void func_8010A004(StgRec *arg0) {
    StgMove *m = (StgMove *)arg0;
    s16 delta = func_80031D5C(arg0->f64, arg0->f56, 0x40);

    arg0->f56 = (arg0->f56 + delta) & 0xFFF;
    if (delta == 0) {
        arg0->state = 1;
        if (arg0->f35C != 0) {
            arg0->pos = arg0->f354;
            m->fix.x = (s32)((u32)m->pos.x << 16);
            m->fix.y = (s32)((u32)m->pos.y << 16);
            m->fix.z = (s32)((u32)m->pos.z << 16);
            arg0->f56 = arg0->f352;
        }
        arg0->f35C = 1 - arg0->f35C;
    }
}

u8 func_8010BEA8(StgRec *, s32, s32);
s32 func_8010BE18(u8);
void func_8010A0C0(StgRec *arg0) {
    if (--arg0->f350 == 0) {
        if (func_8010BEA8(arg0, 0x40, 0x64)) {
            if (arg0->f35E >= arg0->f366 - 5) {
                arg0->f350 = 0x3C;
            } else {
                arg0->fAC = func_8010BE18(arg0->f02);
                arg0->state = 4;
                arg0->f64 = (arg0->f56 + 0x800) & 0xFFF;
            }
        } else {
            arg0->state = 1;
        }
    }
}

s32 func_8010BE18(u8);

void func_8010A164(StgRec *arg0) {
    if (arg0->fA7 < 0) {
        arg0->state = 8;
        arg0->fAC = func_8010BE18(arg0->f02);
    }
}

extern u32 D_80131CAC[];

void func_8010A1A8(StgRec *arg0) {
    PS1_FN(StgFn, D_80131CAC[arg0->state])(arg0);
}

void func_8010A1E4(StgRec *arg0) {
    u8 state = arg0->state;
    u8 e = arg0->f0E;
    s16 v;
    arg0->f35C = 0;
    arg0->f35E = 0;
    arg0->f362 = 0;
    arg0->f46 = 0;
    arg0->f48 = 0;
    state++;
    v = e << 3;
    arg0->f366 = v;
    arg0->f360 = v;
    arg0->state = state;
}

extern u8 D_80131CD8[][16];
extern u8 D_80131CC8[];
void func_8010A218(StgRec *arg0) {
    StgSubTail *t;
    u8 *row = D_80131CD8[0];
    u8 sel = D_80131CC8[rand() & 0xF];

    t = (StgSubTail *)&arg0->sub;
    switch (sel) {
    case 0:
        if (arg0->f35E == 0) {
            arg0->state++;
        } else {
            arg0->state += 2;
        }
        if ((u8)arg0->f0D & 8) {
            arg0->f44 = func_8010BE58(arg0, 2);
            arg0->fAC = 2;
        } else {
            arg0->f44 = func_8010BE58(arg0, 1);
            arg0->fAC = func_8010BE18(arg0->f02);
        }
        row = D_80131CD8[0];
        break;
    case 1:
        arg0->fAC = func_8010BE08(arg0->f02);
        row = D_80131CD8[1];
        arg0->state += 3;
        break;
    case 2:
        arg0->fAC = func_8010BE18(arg0->f02);
        row = D_80131CD8[2];
        arg0->f364 = (arg0->f56 + 0x800) & 0xFFF;
        arg0->state += 4;
        break;
    }
    t->f8 = row[rand() & 0xF];
}

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_8010A384);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_8010A558);

void func_8010A688(u8 *arg0) {
    /* PS1-layout: halfword countdown at +0x350, flag byte at +0xA of an unidentified record */
    if (--*(s16 *)(arg0 + 0x350) == 0) {
        arg0[0xA] = 1;
    }
}

void func_8010A6B0(StgRec *arg0) {
    s16 delta = func_80031D5C(arg0->f364, arg0->f56, arg0->f350);

    if (delta == 0) {
        if (arg0->f35E != 0) {
            arg0->f35C = 1 - arg0->f35C;
        }
        arg0->state = 1;
        arg0->f362 = 1 - arg0->f362;
        arg0->f360 = arg0->f366 - arg0->f360 + 1;
    }
    arg0->f56 = (arg0->f56 + delta) & 0xFFF;
}

u8 func_8010BEA8(StgRec *, s32, s32);
void func_8010A758(StgRec *arg0) {
    if (--arg0->f350 == 0) {
        if (func_8010BEA8(arg0, 0x40, 0x64)) {
            arg0->fAC = func_8010BE18(arg0->f02);
            arg0->f350 = 0x64;
            arg0->state = 5;
            arg0->f364 = (arg0->f56 + 0x800) & 0xFFF;
        } else {
            arg0->state = 1;
        }
    }
}

extern u32 D_80131D08[];

void func_8010A7E4(StgRec *arg0) {
    PS1_FN(StgFn, D_80131D08[arg0->state])(arg0);
}

void func_8010A820(StgRec *arg0) {
    arg0->f44 = func_8010BE58(arg0, 1);
    arg0->f46 = 0;
    arg0->f48 = 0;
    arg0->f35C = arg0->f0E * 0x10;
    arg0->f35E = arg0->f0F * 0x10;
    arg0->state++;
}

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_8010A87C);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_8010AAA4);

void func_8010AC44(u8 *arg0) {
    /* PS1-layout: halfword countdown at +0x350, flag byte at +0xA of an unidentified record */
    if (--*(s16 *)(arg0 + 0x350) == 0) {
        arg0[0xA] = 1;
    }
}

void func_8010AC6C(StgRec *arg0) {
    if (func_8010BEA8(arg0, 0x40, 0x64)) {
        arg0->f360 = arg0->state;
        arg0->f362 = (u8)arg0->fAC;
        arg0->state = 6;
        arg0->fAC = func_8010BE08(arg0->f02);
    } else {
        if (--arg0->f350 == 0) {
            arg0->state = 1;
        }
        func_8002FEA4((u8 *)arg0, arg0->f44, 0, 0);
        arg0->f56 = (arg0->f56 + 0x80) & 0xFFF;
    }
}

s16 func_80031D5C(s32, s32, s32);

void func_8010AD14(StgRec *arg0) {
    s16 delta;

    delta = func_80031D5C(arg0->f64, arg0->f56, 0x40);
    if (delta == 0) {
        arg0->state = arg0->f366;
    }
    arg0->f56 = (arg0->f56 + delta) & 0xFFF;
}

void func_8010AD78(StgRec *arg0) {
    arg0->f64 = (arg0->f56 + 0x800) & 0xFFF;
    arg0->fAC = func_8010BE18(arg0->f02);
    arg0->f366 = 1;
    arg0->state = 5;
}

extern u32 D_80131D74[];

void func_8010ADC8(StgRec *arg0) {
    PS1_FN(StgFn, D_80131D74[arg0->sub.cnt])(arg0);
}

void func_80063BC8(s32, s32, s32, s32);
void func_8010AE04(StgRec *arg0) {
    StgSub *sub;

    arg0->sub.cnt++;
    arg0->sub.f4 = arg0->f56;
    arg0->sub.f2 = arg0->fAC;
    arg0->fAC = func_8010BE08(arg0->f02);
    sub = &arg0->sub;
    sub->f6 = ((s16)func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)D_800B51C4, arg0->f56, 0x800) < 0) ? ((u32)-(s16)func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)D_800B51C4, arg0->f56, 0x800) >> 3)
                                                              : ((s16)func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)D_800B51C4, arg0->f56, 0x800) >> 3);
    func_80063BC8((s32)PS1_A(&arg0->pos), 0, 0, (u8)arg0->f0C);
}

extern u32 D_80098A58;
extern s8 D_800987B0;
void func_8010AEF0(StgRec *arg0) {
    StgSub *sub = &arg0->sub;
    u8 *pl = D_800B51B0; /* Player_work (PS1-layout) */

    if (!((u8)arg0->f0D & 0x40)) {
        arg0->f56 = (arg0->f56 + (s16)func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)&pl[0x14], arg0->f56, sub->f6)) & 0xFFF;
        if (D_80098A58 & 0x200000) {
            arg0->fAC = func_8010BD68(arg0->f02);
            sub->cnt++;
        }
    }
    if (D_800987B0 == 0) {
        sub->cnt = 3;
        sub->flags &= 0xFFFB;
        arg0->fAC = func_8010BE08(arg0->f02);
    }
}

extern s8 D_800987B0;
void func_8010AFC4(StgRec *arg0) {
    arg0->f56 = (arg0->f56 + (s16)func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)D_800B51C4, arg0->f56, arg0->sub.f6)) & 0xFFF;
    if (arg0->fA7 < 0) {
        arg0->fAC = func_8010BE08(arg0->f02);
        arg0->sub.cnt--;
    }
    if (D_800987B0 == 0) {
        arg0->sub.cnt = 3;
        arg0->sub.flags &= 0xFFFB;
        arg0->fAC = func_8010BE08(arg0->f02);
    }
}

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_8010B068);

u8 func_8010B068(StgRec *);
void func_8010B0EC(StgRec *arg0) {
    StgSub *sub = &arg0->sub;
    s16 delta = func_80031D5C(sub->f4, arg0->f56, sub->f6);

    if (delta == 0 || ((u8)arg0->f0D & 0x80) || func_8010B068(arg0)) {
        arg0->fAC = sub->f2;
        sub->flags |= 2;
        arg0->f09 = (u8)arg0->f0D & 7;
    } else {
        arg0->f56 = (arg0->f56 + delta) & 0xFFF;
    }
}

extern u32 D_80131D84[];

void func_8010B1B0(StgRec *arg0) {
    PS1_FN(StgFn, D_80131D84[arg0->sub.cnt])(arg0);
}

void func_8010B1EC(StgRec *arg0) {
    StgSub *sub;

    arg0->sub.cnt++;
    arg0->sub.f4 = arg0->f56;
    arg0->sub.f2 = arg0->fAC;
    arg0->fAC = func_8010BE08(arg0->f02);
    sub = &arg0->sub;
    sub->f6 = ((s16)func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)D_800B51C4, arg0->f56, 0x800) < 0) ? ((u32)-(s16)func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)D_800B51C4, arg0->f56, 0x800) >> 3)
                                                              : ((s16)func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)D_800B51C4, arg0->f56, 0x800) >> 3);
    func_80063BC8((s32)PS1_A(&arg0->pos), 0, 0, (u8)arg0->f0C);
}

void func_8010B2D8(StgRec *arg0) {
    StgSub *sub = &arg0->sub;
    u8 *pl = D_800B51B0; /* Player_work (PS1-layout) */

    if (!((u8)arg0->f0D & 0x40)) {
        arg0->f56 = (arg0->f56 + (s16)func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)&pl[0x14], arg0->f56, sub->f6)) & 0xFFF;
        if (D_80098A58 & 0x200000) {
            arg0->fAC = func_8010BD68(arg0->f02);
            sub->cnt++;
        }
    }
    if (D_800987B0 == 0) {
        sub->cnt = 3;
        sub->flags &= 0xFFFB;
        arg0->fAC = func_8010BE08(arg0->f02);
    }
}

void func_8010B3AC(StgRec *arg0) {
    StgSub *sub = &arg0->sub;
    s16 delta = func_80031D5C(sub->f4, arg0->f56, sub->f6);

    if (delta == 0 || ((u8)arg0->f0D & 0x80) || func_8010B068(arg0)) {
        arg0->fAC = sub->f2;
        sub->flags |= 2;
        arg0->f09 = (u8)arg0->f0D & 7;
    } else {
        arg0->f56 = (arg0->f56 + delta) & 0xFFF;
    }
}

extern u32 D_80131D90[];

void func_8010B470(StgRec *arg0) {
    PS1_FN(StgFn, D_80131D90[arg0->sub.cnt])(arg0);
}

void func_8010B4AC(StgRec *arg0) {
    StgSub *sub;
    u8 r;
    u8 *pl = D_800B51B0; /* Player_work (PS1-layout) */
    s32 k;

    arg0->sub.f4 = arg0->f56;
    arg0->sub.f2 = arg0->fAC;
    r = func_8010BEA8(arg0, 0xFA, 0xC8);
    sub = &arg0->sub;
    if (r) {
        arg0->fAC = func_8010BE08(arg0->f02);
        sub->f6 = ((s16)func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)&pl[0x14], arg0->f56, 0x800) < 0) ? ((u32)-(s16)func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)&pl[0x14], arg0->f56, 0x800) >> 3)
                                                                      : ((s16)func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)&pl[0x14], arg0->f56, 0x800) >> 3);
        sub->cnt++;
        k = (u8)arg0->f0C;
    } else {
        s32 g = (s16)func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)&pl[0x14], arg0->f56, 0x20) > 0;

        sub->f6 = g;
        arg0->fAC = g ? 3 : 4;
        sub->cnt = 4;
        k = (u8)arg0->f0C + 1;
    }
    func_80063BC8((s32)PS1_A(&arg0->pos), 0, 0, (u8)k);
}

extern s8 D_800987B0;

void func_8010B600(StgRec *arg0) {
    StgSub *s = &arg0->sub;

    if (D_800987B0 == 0) {
        s->flags &= 0xFFFB;
        if (s->f6 != 0) {
            arg0->fAC = 5;
        } else {
            arg0->fAC = 6;
        }
        s->cnt++;
    }
}

s32 func_8010BE08(s32);

void func_8010B650(StgRec *arg0) {
    if (arg0->fA7 < 0) {
        arg0->fAC = func_8010BE08(arg0->f02);
        arg0->fAC = arg0->sub.f2;
        arg0->sub.flags |= 2;
        arg0->f09 = arg0->f0D & 7;
    }
}

extern u32 D_80131DA8[];

void func_8010B6B4(StgRec *arg0) {
    PS1_FN(StgFn, D_80131DA8[arg0->sub.cnt])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_8010B6F0);

u32 func_8003A13C(void);
void func_80063BC8(s32, s32, s32, s32);
void func_8010B850(StgRec *arg0) {
    u8 *pl = D_800B51B0; /* Player_work (PS1-layout) */

    if (func_8003A13C() == 0) {
        func_80063BC8((s32)PS1_A(&arg0->pos), 0xD, 0, (u8)arg0->f0C);
        arg0->sub.cnt++;
    }
    arg0->f56 = (arg0->f56 + (s16)func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)&pl[0x14], arg0->f56, arg0->sub.f6)) & 0xFFF;
}

s32 func_80039E18(void);
void func_8010B8D8(StgRec *arg0) {
    do {
        arg0->f56 = (arg0->f56 + (s16)func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)D_800B51C4, arg0->f56, arg0->sub.f6)) & 0xFFF;
    } while (0);
    if (D_800987B0 == 0) {
        arg0->sub.flags &= 0xFFFB;
        arg0->sub.cnt += 2;
        arg0->fAC = func_8010BE08(arg0->f02);
        func_80039E18();
    } else if (D_800C1B10 == 6) {
        arg0->sub.cnt++;
    }
}

void func_8010B990(StgRec *arg0) {
    if (D_800C1B10 == 3) {
        func_80053A30();
        func_80053A08(0, 0xDC);
        arg0->sub.cnt--;
    }
}

extern u8 D_800B51B9;
extern u8 D_800B51BA;
void func_8010B9E8(StgRec *arg0) {
    StgSub *sub = &arg0->sub;
    u8 *pl = D_800B51B0; /* Player_work (PS1-layout) */
    s16 delta = func_80031D5C(sub->f4, arg0->f56, sub->f6);

    if (delta == 0 || ((u8)arg0->f0D & 0x80)) {
        if (func_8003A13C() == 0) {
            D_800B51B9 = 0;
            D_800B51BA = 0;
            pl[0] |= 2;
            arg0->fAC = sub->f2;
            sub->flags |= 2;
            arg0->f09 = (u8)arg0->f0D & 7;
        }
    }
    arg0->f56 = (arg0->f56 + delta) & 0xFFF;
}

extern u32 D_80131DBC[];

void func_8010BABC(StgRec *arg0) {
    PS1_FN(StgFn, D_80131DBC[arg0->sub.cnt])(arg0);
}

void func_8010BAF8(StgRec *arg0) {
    StgSub *sub;
    u8 old = arg0->fAC;

    arg0->fAC = 8;
    arg0->sub.cnt++;
    arg0->sub.f4 = arg0->f56;
    arg0->sub.f2 = old;
    sub = &arg0->sub;
    sub->f6 = ((s16)func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)D_800B51C4, arg0->f56, 0x800) < 0) ? ((u32)-(s16)func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)D_800B51C4, arg0->f56, 0x800) >> 3)
                                                              : ((s16)func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)D_800B51C4, arg0->f56, 0x800) >> 3);
    func_80063BC8((s32)PS1_A(&arg0->pos), 0, 0, (u8)arg0->f0C);
}

void func_8010BBE0(StgRec *arg0) {
    arg0->f56 = (arg0->f56 + (s16)func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)D_800B51C4, arg0->f56, arg0->sub.f6)) & 0xFFF;
    do {
        if (D_800987B0 == 0) {
            arg0->fAC = 9;
            arg0->sub.flags &= 0xFFFB;
            arg0->sub.cnt++;
        }
    } while (0);
}

void func_8010BC60(StgRec *arg0) {
    s16 delta = func_80031D5C(arg0->sub.f4, arg0->f56, arg0->sub.f6);

    if (arg0->fA7 < 0 && delta == 0) {
        arg0->fAC = func_8010BE08(arg0->f02);
        arg0->fAC = arg0->sub.f2;
        arg0->sub.flags |= 2;
        arg0->f09 = arg0->f0D & 7;
    }
    arg0->f56 = (arg0->f56 + delta) & 0xFFF;
}

extern u32 D_800B5334;

void func_8010BD00(StgRec *arg0) {
    StgRec *obj;
    StgSub *sub;

    obj = PS1_P(StgRec, D_800B5334);
    sub = &arg0->sub;
    if (obj == arg0) {
        if (obj->f02 == 0x34) {
            obj->f09 = 6;
        } else if (obj->f02 == 0x11) {
            obj->f09 = 7;
        } else if (obj->f02 == 0x49) {
            obj->f09 = 8;
        } else {
            obj->f09 = 4;
        }
        sub->cnt = 0;
        sub->flags = (sub->flags | 4) & 0xFFFD;
    }
}

s32 func_8010BD68(s32 arg0) {
    switch (arg0 & 0xFF) {
    case 0:
    case 0x39:
    case 0x50:
        return 0;
    case 0x11:
        return 1;
    case 0x2A:
        return 9;
    case 0x53:
        return (rand() & 1) | 8;
    default:
        return 8;
    }
}

s32 func_8010BE08(s32 arg0) {
    return (arg0 & 0xFF) == 0x11;
}

s32 func_8010BE18(u8 arg0) {
    switch (arg0) {
    case 0x39:
    case 0x4C:
    case 0x4D:
        return 0;
    }
    return 1;
}

extern u8 D_80131B14[];

s16 func_8010BE58(StgRec *arg0, s32 arg1) {
    if ((u8)arg1 != 1) {
        if (arg0->f02 == 0x2A) {
            return 0x40;
        }
        if (arg0->f02 == 5) {
            return 0x140;
        }
        return 0x180;
    }
    return D_80131B14[arg0->f02];
}

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_8010BEA8);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_8010BF50);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_8010C1C8);

void func_8010C254(StgRec *arg0, s16 *arg1) {
    u8 var_a1;

    if (arg1[1] == 0) {
        arg0->f114 = 7U;
        return;
    }
    if (!(arg0->f0E & 3)) {
        var_a1 = 7;
        if (arg0->f114 == 7) {
            var_a1 = 8;
        }
        arg0->f114 = var_a1;
    }
    arg0->f0E = (u8) (arg0->f0E + 1);
}

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_8010C2B0);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_8010C3CC);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_8010C484);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_8010C530);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_8010C688);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_8010C784);

void func_8010C8A0(StgRec *arg0) {
    s8 temp_v0;
    s8 temp_v0_2;
    u8 var_a0;

    temp_v0 = arg0->f0D;
    if (temp_v0 > 0) {
        temp_v0_2 = temp_v0 - 1;
        arg0->f0D = temp_v0_2;
        if (temp_v0_2 == 0) {
            arg0->f0E = (u8)((rand() & 0x1F) + 0x1E);
        }
    } else {
        if ((s8)arg0->f0E > 0) {
            if (!(arg0->f0F & 3)) {
                var_a0 = 0xB;
                if (arg0->fFC == 0xB) {
                    var_a0 = 1;
                }
                arg0->fFC = var_a0;
            }
            arg0->f0E = (u8)(arg0->f0E - 1);
            arg0->f0F = (u8)(arg0->f0F + 1);
            return;
        }
        arg0->f0D = (s8)((rand() & 0xF) + 0xF);
    }
}

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_8010C96C);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_8010CA38);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_8010CBD4);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_8010D00C);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_8010D124);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_8010D284);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_8010D2F4);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_8010D3D0);

void func_8010D448(u8 *arg0) {
    func_80031824(arg0);
}

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_8010D468);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_8010D4B4);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_8010D54C);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_8010D5B4);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_8010D694);

extern u32 D_80131E44[];

void func_8010D7AC(StgRec *arg0) {
    PS1_FN(StgFn, D_80131E44[arg0->f08])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_8010D7E8);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_8010D914);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_8010DA60);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_8010DC90);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_8010DD24);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_8010DDAC);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_8010DEA4);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_8010DEDC);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_8010DF28);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_8010DFB8);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_8010E01C);

extern u32 D_80131E80[];

void func_8010E100(StgRec *arg0) {
    PS1_FN(StgFn, D_80131E80[arg0->state])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_8010E13C);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_8010E21C);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_8010E354);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_8010E390);

void func_8010E470(StgRec *);
void func_8010E4F0(StgRec *);

void func_8010E430(StgRec *arg0) {
    if (arg0->state == 0) {
        func_8010E470(arg0);
    } else {
        func_8010E4F0(arg0);
    }
}

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_8010E470);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_8010E4F0);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_8010E564);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_8010E588);

void func_8010E5D8(void) {}

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_8010E5E0);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_8010E5F8);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_8010E624);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_8010E658);

void func_8010E688(u8 *arg0) {
    func_80031824(arg0);
}

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_8010E6A8);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_8010E9E4);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_8010EB74);

s32 func_8010FB10();
extern u32 D_80131EB8[];

void func_8010EC5C(StgRec *arg0) {
    if ((s8)func_8010FB10() < 0) {
        arg0->f08 = 5;
        arg0->f09 = 0;
        return;
    }
    PS1_FN(StgFn, D_80131EB8[arg0->f09])(arg0);
    if (arg0->sub.f4 != 0) {
        arg0->sub.f4 -= 1;
    }
    if (arg0->f350 != 0) {
        arg0->f350 -= 1;
    }
}

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_8010ECF0);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_8010ED2C);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_8010EDBC);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_8010EE8C);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_8010EF90);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_8010EFB8);

s8 func_8010FC90();
extern u32 D_80131ED0[];

void func_8010EFFC(StgRec *arg0) {
    s8 temp_v0;

    temp_v0 = func_8010FC90();
    if (temp_v0 != 0) {
        if (temp_v0 < 0) {
            arg0->f08 = 4;
            arg0->f09 = 0;
            arg0->fAC = 9;
            arg0->sub.f4 = 0;
            arg0->sub.flags = arg0->sub.flags & 0xFFFD;
            return;
        }
    } else if ((s8)func_8010FB10(arg0) < 0) {
        arg0->f08 = 5;
        arg0->f09 = 0;
        return;
    }
    PS1_FN(StgFn, D_80131ED0[arg0->f09])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_8010F0A4);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_8010F0D8);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_8010F11C);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_8010F148);

extern u32 D_80131EDC[];

void func_8010F248(StgRec *arg0) {
    PS1_FN(StgFn, D_80131EDC[arg0->f09])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_8010F284);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_8010F2CC);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_8010F3E0);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_8010F4FC);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_8010F5C8);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_8010F6CC);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_8010F744);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_8010F9A8);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_8010FAB0);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_8010FADC);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_8010FB10);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_8010FC90);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_8010FDE0);

extern u32 D_80131F14[];

typedef void StgFnU8(u8 *);

void func_8010FFD8(ObjHdr *arg0) {
    StgRec *r = (StgRec *)arg0;

    ((StgMove *)r)->pos2 = ((StgMove *)r)->pos;
    ((StgMove *)r)->fix2 = ((StgMove *)r)->fix;
    ((StgMove *)r)->rot2 = ((StgMove *)r)->rot;
    r->f15E = 0x4210;
    *(u16 *)((u8 *)r + 0x3B2) = rand(); /* PS1-layout */
    PS1_FN(StgFnU8, D_80131F14[r->f08])((u8 *)r);
    *(u32 *)&r->f350 = 0;
}

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_80110090);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_801101F4);

void func_8011057C(u8 *arg0) {
    func_80031824(arg0);
}

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_8011059C);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_8011072C);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_80110778);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_80110C64);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_80110CF4);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_80110D8C);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_80110E20);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_80110EB8);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_80110F54);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_801110B4);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_8011146C);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_801115A0);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_80111658);

extern u32 D_801320F0[];
void func_80111BF0(void *arg0, StgInitA *arg1, s32 arg2) {
    arg1->fE = 0;
    arg1->fC = 0;
    arg1->fD = -1;
    arg1->f04 = D_801320F0[arg2];
}

extern u32 D_80132100[];
void func_80111C18(void *arg0, StgInitB *arg1, s32 arg2) {
    arg1->f11 = 0;
    arg1->fF = 0;
    arg1->f10 = -1;
    arg1->f08 = D_80132100[arg2];
}

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_80111C40);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_80111D88);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_80111E44);

extern u32 D_80132164[];
void func_80111F40(StgRec *arg0, s32 arg1) {
    u32 v;

    arg0->f08 = 0;
    v = D_80132164[arg1];
    arg0->f09 = 0;
    *(u32 *)&arg0->f00 = v; /* PS1-layout: a word over f00 and the bytes after it */
}

extern u32 D_801321B8[];
void func_80111F60(StgRec *arg0, s32 arg1) {
    u32 v;

    arg0->state = 0;
    v = D_801321B8[arg1];
    arg0->f0B = 0;
    *(u32 *)&arg0->f04 = v; /* PS1-layout: a word over f04 and pad5 */
}

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_80111F80);

void func_801120E4(StgRec *arg0) {
    s32 temp_v1;

    temp_v1 = 0xFED50000 - (s32)((u32)rsin((*(u16 *)MEMMAP_PTR(SCRATCHPAD(2)) & 0x7C) << 6) << 6);
    arg0->f20 = temp_v1;
    arg0->pos.y = (s16) (temp_v1 >> 0x10);
}

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_80112134);

extern s32 D_800C4C58;

void func_801121AC(StgRec *arg0, StgRec *arg1) {
    func_801120E4(arg0);
    if (D_800C4C58 == 1) {
        func_800322A8(&arg0->f00, 0, 0);
    } else {
        func_80032488(arg0);
    }
    switch (D_800C4C58) {
    case 0x1:
        func_80111F60(arg1, 0);
        func_80111F40(arg1, 0);
        return;
    case 0x3C:
        func_80111F60(arg1, 4);
        return;
    case 0xAA:
        func_80111F60(arg1, 0);
        return;
    }
}

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_80112284);

extern s32 D_800C4C58;

void func_801123AC(StgRec *arg0, StgRec *arg1) {
    if (D_800C4C58 == 1) {
        func_80111F60(arg1, 5);
        func_80111F40(arg1, 1);
    }
    func_8002FEA4((u8 *) arg0, 0, arg0->f46, 0);
    func_80032488(arg0);
}

void func_80112420(StgRec *arg0, StgRec *arg1) {
    if (D_800C4C58 == 1) {
        func_80111F60(arg1, 1);
        func_80111F40(arg1, 1);
    }
    func_8002FEA4((u8 *) arg0, arg0->f44, arg0->f46, 0);
    func_80032488(arg0);
}

void func_80112494(StgRec *arg0) {
    func_8002FEA4((u8 *)arg0, arg0->f44, arg0->f46, 0);
    func_80032488(arg0);
}

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_801124D0);

void func_80111F80(void *, void *);
extern u32 D_801321F8[];

typedef void StgFnRecArg(StgRec *, void *);

void func_8011259C(ObjHdr *h) {
    StgRec *arg0 = (StgRec *)h;
    void *temp_s1;

    temp_s1 = (u8 *)arg0 + 0x348;
    PS1_FN(StgFnRecArg, D_801321F8[arg0->f08])(arg0, temp_s1);
    func_80111F80(arg0, temp_s1);
}

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_801125F8);

void func_801130A8(void *, StgRec *, s32);

void func_8011277C(StgRec *arg0, s32 arg1, StgRec *arg2) {
    u32 temp_v1;

    arg0->f00 |= 2;
    func_8002F9C4((u8 *)arg0, NULL);
    temp_v1 = 0x2000200;
    *(u32 *)&arg0->f15C = 0x42100200; /* PS1-layout */
    arg0->f158 = temp_v1;
    arg0->f78 = 0;
    arg0->fAC = 1;
    arg0->fAD = 0xFF;
    *(u16 *)&arg2->f02 = 0; /* PS1-layout */
    *(u16 *)&arg2->f00 = 0; /* PS1-layout */
    arg2->f0B = 1;
    func_801130A8(arg0, arg2, 1);
    arg0->f08 = 1;
    arg0->f09 = 0;
    arg0->state = 0;
    arg0->f0B = 0;
}

extern u32 D_80132208[];

void func_80112818(StgRec *arg0) {
    PS1_FN(StgFn, D_80132208[arg0->f09])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_80112854);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_80112954);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_80112AA0);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_80112C98);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_80112D7C);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_80112DF0);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_80112F48);

void func_801130A0(void) {}

extern u32 D_8013231C[];

void func_801130A8(void *arg0, StgRec *arg1, s32 arg2) {
    arg1->state = 0;
    arg1->f08 = 0;
    *(s8 *)&arg1->f09 = -1;
    *(u32 *)&arg1->f04 = D_8013231C[arg2];
}

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_801130D0);

extern u32 D_80132370[];
extern u8 D_800C4C48;

typedef void StgFnArgs(StgRec *, void *, void *);

void func_8011318C(ObjHdr *h) {
    StgRec *arg0 = (StgRec *)h;
    PS1_FN(StgFnArgs, PS1_P(u32, D_80132370[arg0->f03])[arg0->f08])(arg0, &D_800C4C48, (u8 *)arg0 + 0x4E0);
}

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_801131DC);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_80113460);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_80113E04);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_80113EE8);

extern u32 D_8013258C[];
void func_80114478(void *arg0, StgInitA *arg1, s32 arg2) {
    arg1->fE = 0;
    arg1->fC = 0;
    arg1->fD = -1;
    arg1->f04 = D_8013258C[arg2];
}

extern u32 D_801325DC[];
void func_801144A0(void *arg0, StgInitB *arg1, s32 arg2) {
    arg1->f11 = 0;
    arg1->fF = 0;
    arg1->f10 = -1;
    arg1->f08 = D_801325DC[arg2];
}

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_801144C8);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_80114610);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_801146D8);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_80114A7C);

extern u32 D_801326B4[];
void func_80114B20(void *arg0, StgInitA *arg1, s32 arg2) {
    arg1->fE = 0;
    arg1->fC = 0;
    arg1->fD = -1;
    arg1->f04 = D_801326B4[arg2];
}

extern u32 D_801326C8[];
void func_80114B48(void *arg0, StgInitB *arg1, s32 arg2) {
    arg1->f11 = 0;
    arg1->fF = 0;
    arg1->f10 = -1;
    arg1->f08 = D_801326C8[arg2];
}

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_80114B70);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_80114CB8);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_80114DD8);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_80114E90);

extern u32 D_801327F8[];
void func_801157D8(void *arg0, StgInitA *arg1, s32 arg2) {
    arg1->fE = 0;
    arg1->fC = 0;
    arg1->fD = -1;
    arg1->f04 = D_801327F8[arg2];
}

extern u32 D_8013282C[];
void func_80115800(void *arg0, StgInitB *arg1, s32 arg2) {
    arg1->f11 = 0;
    arg1->fF = 0;
    arg1->f10 = -1;
    arg1->f08 = D_8013282C[arg2];
}

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_80115828);

void func_801165FC(StgRec *, void *);
extern u32 D_80132870[];
void func_8002C8CC(u8 *, s32, s32, s32);

void func_80115970(ObjHdr *h) {
    StgRec *arg0 = (StgRec *)h;

    u8 temp_a1;
    u8 *temp_s1;

    ((StgMove *)arg0)->pos2 = ((StgMove *)arg0)->pos;
    ((StgMove *)arg0)->fix2 = ((StgMove *)arg0)->fix;
    ((StgMove *)arg0)->rot2 = ((StgMove *)arg0)->rot;
    arg0->fAD = arg0->fAC;
    temp_s1 = (u8 *)arg0 + 0x4E0;
    PS1_FN(StgFnArgs, D_80132870[arg0->f08])(arg0, &D_800C4C48, temp_s1);
    func_801165FC(arg0, temp_s1);
    temp_a1 = arg0->fAC;
    if (temp_a1 != arg0->fAD) {
        func_800322A8((u8 *)arg0, (s32)temp_a1, (s32)((StgTabRec *)arg0->f4E0)->f02);
    } else {
        func_80032488(arg0);
    }
    if (temp_s1[0x12] != 0) {
        func_8002C8CC((u8 *)arg0, 0x40, 0x200, 0);
    }
}

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_80115A90);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_80115B48);

extern u32 D_80132A58[];
void func_801165AC(void *arg0, StgInitA *arg1, s32 arg2) {
    arg1->fE = 0;
    arg1->fC = 0;
    arg1->fD = -1;
    arg1->f04 = D_80132A58[arg2];
}

extern u32 D_80132A98[];
void func_801165D4(void *arg0, StgInitB *arg1, s32 arg2) {
    arg1->f11 = 0;
    arg1->fF = 0;
    arg1->f10 = -1;
    arg1->f08 = D_80132A98[arg2];
}

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_801165FC);

extern u32 D_80132AD4[];

void func_80116744(StgRec *arg0) {
    PS1_FN(StgFn, D_80132AD4[arg0->f08])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_80116780);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_80116874);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_801169B0);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_80116B78);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_80116C10);

void func_80116D48(StgRec *);
void func_80116DD0(StgRec *);

void func_80116D08(StgRec *arg0) {
    if (arg0->state == 0) {
        func_80116D48(arg0);
    } else {
        func_80116DD0(arg0);
    }
}

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_80116D48);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_80116DD0);

void func_80116E50(StgRec *);
void func_80116EBC(StgRec *);

void func_80116E10(StgRec *arg0) {
    if (arg0->state == 0) {
        func_80116E50(arg0);
    } else {
        func_80116EBC(arg0);
    }
}

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_80116E50);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_80116EBC);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_801170E0);

void func_801171E0(void) {}

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_801171E8);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_801172D8);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_801173B0);

void func_80117430(StgRec *);
void func_801174B8(StgRec *);

void func_801173F0(StgRec *arg0) {
    if (arg0->state == 0) {
        func_80117430(arg0);
    } else {
        func_801174B8(arg0);
    }
}

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_80117430);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_801174B8);

extern u32 D_80132B08[];

void func_8011750C(StgRec *arg0) {
    PS1_FN(StgFn, D_80132B08[arg0->state])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_80117548);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_80117658);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_801176B0);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_801176FC);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_80117758);

void func_801177AC(u8 *arg0) {
    /* PS1-layout: halfword at +0x516 of an unidentified record */
    *(s16 *)(arg0 + 0x516) = 0;
    func_80117758(arg0);
}

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_801177CC);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_80117820);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_80117868);

void func_801178F0(u8 *arg0) {
    func_8003187C(arg0);
}

extern u32 D_80132B2C[];
void func_80117910(StgRec *arg0, s32 arg1) {
    u32 v;

    arg0->f08 = 0;
    v = D_80132B2C[arg1];
    arg0->f09 = 0;
    *(u32 *)&arg0->f00 = v; /* PS1-layout: a word over f00 and the bytes after it */
}

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_80117930);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_80117950);

void func_80117AB4(StgRec *arg0) {
    arg0->f00 = (u8) (arg0->f00 | 2);
    func_8002F9C4((u8 *)arg0, 0);
    arg0->f158 = 0x02000200;
    *(u32 *)&arg0->f15C = 0x200; /* PS1-layout: a word over f15C and f15E, f15E is set right after */
    arg0->f15E = 0x4210;
    arg0->f78 = 0;
}

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_80117B0C);

void func_80117930();

void func_80117B58(StgRec *arg0, StgRec *arg1) {
    if (arg0->f09 == 0) {
        func_80117910(arg1, 0);
        func_80117930(arg1, 0);
        func_800322A8((u8 *)arg0, 0x11, 0);
        arg0->f09++;
    }
}

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_80117BCC);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_80117C8C);

void func_80117D98(StgRec *arg0, StgRec *arg1) {
    switch (arg0->f09) {
    case 0:
        func_800322A8((u8 *) arg0, 0x14, 0);
        arg0->f09 = (u8) (arg0->f09 + 1);
        break;
    case 1:
    case 3:
        func_80032488((u8 *) arg0);
        break;
    case 2:
        func_800322A8((u8 *) arg0, 0, 0);
        arg0->f09 = (u8) (arg0->f09 + 1);
        break;
    }
    switch (D_800C4C58) {
    case 0x0:
        func_80117910(arg1, 2);
        func_80117930(arg1, 5);
        break;
    case 0x96:
        func_80117930(arg1, 2);
        break;
    }
}

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_80117E8C);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_80117F2C);

void func_8011801C(void *arg0) {
    func_80032488(arg0);
}

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_8011803C);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_80118138);

typedef void StgFnSub(void *, void *);
extern u32 D_80132C18[];
extern u32 D_80132C20[];

void func_80118234(void *arg0, void *arg1) {
    StgRec *r = (StgRec *)arg0;

    PS1_FN(StgFnSub, D_80132C18[r->f08])(arg0, &r->f4E0);
}

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_80118270);

extern u8 D_800C4C4C;
extern u8 D_800C4C4E;
extern s32 D_800C4C58;
void func_80117930();
void func_80032488(void *rec);

void func_801182DC(void *arg0, void *arg1) {
    if (D_800C4C4C == 1) {
        switch (D_800C4C58) {
        case 0x73:
        case 0x46:
            func_80117930(arg1, 8);
            break;
        case 0xAF:
        case 0x64:
            func_80117930(arg1, 7);
            break;
        case 0xE6:
            D_800C4C4E += 1;
            break;
        }
    }
    func_80032488(arg0);
}

void func_80117950(StgRec *, s32);

void func_801183A4(StgRec *arg0, s32 arg1) {
    PS1_FN(StgFnSub, D_80132C20[arg0->f08])(arg0, &arg0->f4E0);
    func_80117950(arg0, arg1);
}

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_80118404);

void func_80119114(StgRec *, void *);
extern u32 D_80132C30[];
void func_8002C8CC(u8 *, s32, s32, s32);

void func_80118440(ObjHdr *h) {
    StgRec *arg0 = (StgRec *)h;

    u8 temp_a1;
    u8 *temp_s1;

    ((StgMove *)arg0)->pos2 = ((StgMove *)arg0)->pos;
    ((StgMove *)arg0)->fix2 = ((StgMove *)arg0)->fix;
    ((StgMove *)arg0)->rot2 = ((StgMove *)arg0)->rot;
    arg0->fAD = arg0->fAC;
    temp_s1 = (u8 *)arg0 + 0x4E0;
    PS1_FN(StgFnArgs, D_80132C30[arg0->f08])(arg0, &D_800C4C48, temp_s1);
    func_80119114(arg0, temp_s1);
    temp_a1 = arg0->fAC;
    if (temp_a1 != arg0->fAD) {
        func_800322A8((u8 *)arg0, (s32)temp_a1, (s32)((StgTabRec *)arg0->f4E0)->f02);
    } else {
        func_80032488(arg0);
    }
    if (temp_s1[0x12] != 0) {
        func_8002C8CC((u8 *)arg0, 0x80, 0x200, 0);
    }
}

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_80118560);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_80118638);

void func_801190BC(StgRec *arg0, void *arg1, void *arg2) {}

extern u32 D_80132D38[];
void func_801190C4(void *arg0, StgInitA *arg1, s32 arg2) {
    arg1->fE = 0;
    arg1->fC = 0;
    arg1->fD = -1;
    arg1->f04 = D_80132D38[arg2];
}

extern u32 D_80132D64[];
void func_801190EC(void *arg0, StgInitB *arg1, s32 arg2) {
    arg1->f11 = 0;
    arg1->fF = 0;
    arg1->f10 = -1;
    arg1->f08 = D_80132D64[arg2];
}

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_80119114);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_8011925C);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_80119320);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_80119714);

void func_80119AF8(u8 *arg0) {
    func_8003187C(arg0);
}

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_80119B18);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_80119CA0);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_8011A080);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_8011A488);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_8011A8A8);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_8011B000);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_8011B4B4);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_8011BA74);

u8 *func_80031498(void);

s32 func_8011BC80(void) {
    StgRec *temp_v0;
    s32 temp_v1;

    temp_v0 = (StgRec *)func_80031498();
    temp_v1 = 1;
    if (temp_v0 != NULL) {
        temp_v0->f02 = 0x13;
        temp_v0->f04 = 2;
        temp_v0->f20 = 0xFF3F0000;
        temp_v0->f00 = temp_v1;
        temp_v0->f03 = 0;
        temp_v0->f0F = temp_v1;
        temp_v0->f1C = 0;
        temp_v0->f24 = 0x08FC0000;
        temp_v0->f56 = 0;
        func_80030150((s32 *)&((StgMove *)temp_v0)->fix, (s16 *)&((StgMove *)temp_v0)->pos);
        temp_v0->f06 |= 0x20;
        return 0;
    }
    return 1;
}

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_8011BD08);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_8011BDD8);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_8011C080);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_8011C260);

void func_8002C8CC(u8 *, s32, s32, s32);
extern u32 D_80132EE4[];

void func_8011C5C4(ObjHdr *h) {
    StgRec *arg0 = (StgRec *)h;
    PS1_FN(StgFn, D_80132EE4[arg0->f08])(arg0);
    func_8002C8CC((u8 *)arg0, 0x100, 0x200, 0);
}

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_8011C620);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_8011C790);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_8011C870);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_8011CAB4);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_8011CB80);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_8011CE4C);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_8011D240);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_8011DA38);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_8011DCD8);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_8011DE9C);

void func_8011E9D0(StgRec *arg0) {
    arg0->f08 = 2;
    arg0->f09 = 0;
    arg0->state = 0;
    arg0->f0B = 0;
}

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_8011E9E8);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_8011EA54);

s32 func_8011EAC0(s16 *arg0) {
    s32 dx = arg0[0];
    s32 dy = arg0[2] - 0x400;

    return (dx * dx + dy * dy) <= 0xC5C0F;
}

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_8011EAFC);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_8011ED6C);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_8011F150);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_8011F1AC);

u8 *func_80031518(void);

void func_8011F208(void) {
    u8 *temp_v0;

    temp_v0 = func_80031518();
    if (temp_v0 != NULL) {
        temp_v0[0] = 1;
        temp_v0[2] = 0x32;
        temp_v0[3] = 1;
        *(StgPos *)&temp_v0[0x14] = *(StgPos *)D_800B51C4;
        *(u16 *)&temp_v0[0x16] = (u16)(*(u16 *)&temp_v0[0x16] - 0x3E8);
    }
}

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_8011F27C);

void func_8011F3E0(ObjHdr *h) {
    StgRec *arg0 = (StgRec *)h;
    s16 temp_a1;

    switch (arg0->f08) {
    case 0:
        arg0->f00 |= 2;
        func_8002F9C4((u8 *) arg0, NULL);
        *(s32 *) &arg0->f44 = 0; /* PS1-layout: a word store over f44 and f46 */
        *(s32 *) &arg0->f48 = 0; /* PS1-layout: a word store over f48 and f4A */
        arg0->f158 = 0x02000200;
        *(u32 *) &arg0->f15C = 0x42100200; /* PS1-layout: a word store over f15C and f15E */
        arg0->f78 = 0;
        func_800322A8((u8 *) arg0, 0x14, 0);
        arg0->f0C = 0;
        arg0->f0D = 0;
        arg0->f0E = 0;
        arg0->f0F = 0;
        arg0->f08 = (u8) (arg0->f08 + 1);
        return;
    case 1:
        temp_a1 = arg0->f44;
        if (temp_a1 != 0) {
            func_8002FEA4((u8 *) arg0, temp_a1, 0, 0);
        }
        if (arg0->f0C == 0) {
            func_80032488((u8 *) arg0);
            return;
        }
        func_800322A8((u8 *) arg0, (s32) arg0->f0D, 0);
        arg0->f0C = 0;
        return;
    }
}

extern u32 D_80133078[];
void func_8011F4DC(StgRec *arg0) {
    ((StgMove *)arg0)->pos2 = ((StgMove *)arg0)->pos;
    ((StgMove *)arg0)->fix2 = ((StgMove *)arg0)->fix;
    ((StgMove *)arg0)->rot2 = ((StgMove *)arg0)->rot;
    PS1_FN(StgFn, D_80133078[arg0->f08])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_8011F578);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_8011F73C);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_8011F9A4);

void func_8011FA10(StgRec *arg0, StgFx *arg1) {
    arg1->kind = 7;
    arg1->f2 = 0x80;
    arg1->f3 = 0x42;
    arg1->f38 = arg0->pos;
}

void func_8011FA50(StgRec *arg0, StgFx *arg1) {
    arg1->kind = 3;
    arg1->f2 = 0x83;
    arg1->f3 = 0;
    arg1->f1C = arg0->pos.x;
    arg1->f1E = -1;
    arg1->f20 = arg0->pos.z;
}

extern u32 D_80133084[];

void func_8011FA80(StgRec *arg0) {
    PS1_FN(StgFn, D_80133084[arg0->f08])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_8011FABC);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_8011FB90);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_8011FC74);

extern u32 D_80133090[];

void func_8011FCA4(StgRec *arg0) {
    PS1_FN(StgFn, D_80133090[arg0->f08])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_8011FCE0);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_8011FFAC);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_80120208);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_80120420);

void func_80120638(u8 *arg0) {
    func_800318D8(arg0);
}

s32 func_80120658(u8 *arg0) {
    /* PS1-layout: a sub-record at +0xCC of an unidentified record */
    return func_8003648C(arg0 + 0xCC, arg0) != 0;
}

s32 func_8012067C(u8 *arg0) {
    /* PS1-layout: a sub-record at +0xCC of an unidentified record */
    return func_8003648C(arg0 + 0xCC, arg0) == 0;
}

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_801206A0);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_801207A0);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_80120950);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_80120C54);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_80120D40);

void func_80120E50(u8 *arg0) {
    func_800318D8(arg0);
}

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_80120E70);

extern u32 D_801330DC[];

void func_80120FEC(StgRec *arg0) {
    PS1_FN(StgFn, D_801330DC[arg0->f08])(arg0);
}

void func_80121164(StgRec *);
void func_80121418(StgRec *);
extern s32 D_801330D0;

void func_80121028(StgRec *arg0) {
    s32 i;

    arg0->f08 = 1;
    arg0->f09 = 0;
    arg0->state = 0;
    arg0->f0B = 0;
    arg0->f0F = 0;
    arg0->f00 |= 0x46;
    func_80121164(arg0);
    arg0->fB4 = 0x02202020;
    func_8002F9C4((u8 *)arg0, NULL);
    for (i = 15; i >= 0; i--) {
        *(u32 *)((u8 *)arg0 + 0xCC + 4 * i) = 0; /* PS1-layout */
    }
    *(u32 *)&arg0->f78 = PS1_A(&D_801330D0);
    func_80121418(arg0);
}

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_801210B8);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_80121164);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_80121418);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_80121710);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_801218D0);

extern u32 D_8013310C[];

void func_8012192C(StgRec *arg0) {
    PS1_FN(StgFn, D_8013310C[arg0->f08])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_80121968);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_80121C14);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_80121ED4);

s32 func_800341BC(u8 *a, s32 b, s32 c, s32 d, s32 e, u8 *f, s32 g, s32 h, s32 i);

void func_80122000(StgRec *arg0) {
    func_800341BC((u8 *)&arg0->pos, 0x40, 0, 0xA000, arg0->f01, (u8 *)&arg0->fC4, 0x04000040, 0, 0x80);
    arg0->fC4 = 0;
}

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_80122064);

s32 func_80048EA4(u8 *pos, s32 *vec, s32 arg2, u32 arg3);

void func_801220D0(StgRec *arg0) {
    StgMove *m = (StgMove *)arg0;
    StgPos *ang;
    StgFx *fx;
    u16 temp_a0;
    u16 temp_v0;
    u16 temp_v1;

    if (func_80048EA4((u8 *)&m->pos, 0, 0, 0xFFFF) < -0x11) {
        func_800318D8((u8 *)arg0);
        return;
    }
    m->fix2 = m->fix;
    m->pos2 = m->pos;
    ang = (StgPos *)((u8 *)arg0 + 0x44); /* PS1-layout */
    m->fix.x = m->fix.x + (s32)((u32)ang->x << 0xC);
    m->fix.y = m->fix.y + (s32)((u32)ang->y << 0xC);
    m->fix.z = m->fix.z + (s32)((u32)ang->z << 0xC);
    temp_v0 = *(u16 *)((u8 *)arg0 + 0x1E); /* PS1-layout */
    temp_v1 = *(u16 *)((u8 *)arg0 + 0x22); /* PS1-layout */
    temp_a0 = *(u16 *)((u8 *)arg0 + 0x26); /* PS1-layout */
    m->pos.x = temp_v0;
    *(s16 *)((u8 *)arg0 + 0xAC) = temp_v0; /* PS1-layout */
    m->pos.y = temp_v1;
    *(s16 *)((u8 *)arg0 + 0xAE) = temp_v1; /* PS1-layout */
    m->pos.z = temp_a0;
    *(s16 *)((u8 *)arg0 + 0xB0) = temp_a0; /* PS1-layout */
    fx = (StgFx *)func_80031618();
    if (fx != NULL) {
        fx->kind = 5;
        fx->f2 = 0x1D;
        fx->f0D = 0;
        if (arg0->f03 == 2) {
            fx->f0E = 0;
        } else {
            fx->f0E = 1;
        }
        fx->f3 = 2;
        fx->f38.x = (u16)m->pos.x;
        fx->f38.y = (u16)m->pos.y;
        fx->f38.z = (u16)m->pos.z;
    }
}

extern u32 D_80133134[];

void func_8012222C(StgRec *arg0) {
    PS1_FN(StgFn, D_80133134[arg0->f08])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_80122268);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_80122448);

void func_801226A8(u8 *arg0) {
    /* PS1-layout: byte counter at +8 of an unidentified record */
    arg0[8]++;
}

void func_801226BC(u8 *arg0) {
    /* PS1-layout: byte counter at +8 of an unidentified record */
    arg0[8]++;
}

void func_801226D0(u8 *arg0) {
    /* PS1-layout: byte counter at +8 of an unidentified record */
    arg0[8]++;
}

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_801226E4);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_80122A24);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_80122BC8);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_80122C5C);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_80122CC8);

void func_80122D44(StgRec *arg0) {
    s32 t;
    u8 v;

    v = arg0->f0B - 0x20;
    t = v & 0xFF;
    arg0->f0B = v;
    if (t <= 0) {
        func_800318D8((u8 *)arg0);
        return;
    }
    arg0->fB4 = 0x02000000 | (t << 16) | (t << 8) | t;
}

void func_80122DA4(StgRec *arg0) {
    arg0->f0B = (u8)(arg0->f0B + 8);
    arg0->state = (u8)(arg0->state + 8);
    if (arg0->f0B >= 0xF0) {
        func_800318D8((u8 *)arg0);
    }
}

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_80122DEC);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_80122FA0);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_80123154);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_801231A0);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_80123260);

void func_8012367C(u8 *arg0) {
    func_800318D8(arg0);
}

void func_8012369C(void) {}

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_801236A4);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_80123A64);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_80123C00);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_80123F24);

extern u32 D_801331A8[];

void func_80124024(StgRec *arg0) {
    PS1_FN(StgFn, D_801331A8[arg0->f08])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_80124060);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_80124158);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_80124618);

void func_80125438(StgRec *, s16 *);
extern u32 D_80133234[];

void func_80124AB4(ObjHdr *h) {
    StgRec *arg0 = (StgRec *)h;
    void *temp_s1;

    temp_s1 = &arg0->f48;
    PS1_FN(StgFnArgs, D_80133234[arg0->f08])(arg0, &D_800C4C48, temp_s1);
    func_80125438(arg0, temp_s1);
}

extern u16 D_80133264[];

void func_80124B18(StgRec *arg0, void *arg1, void *arg2) {
    arg0->f00 |= 6;
    func_8002F9C4((u8 *)arg0, (u8 *)arg0 + 3);
    arg0->f40 = 0x808080;
    ((u16 *)arg2)[0] = 0;
    ((u16 *)arg2)[1] = 0x1000;
    ((u16 *)arg2)[2] = 0;
    ((u16 *)arg2)[3] = D_80133264[arg0->f03];
    arg0->f09 = 0;
    arg0->f08 = arg0->f08 + 1;
}

extern u32 D_8013323C[];

void func_80124BA8(StgRec *h, void *arg1, void *arg2) {
    StgFx *arg0 = (StgFx *)h;
    PS1_FN(StgFxFn, D_8013323C[arg0->f3])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_80124BE4);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_80124CBC);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_80124D94);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_80124E50);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_80124F4C);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_80125048);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_80125144);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_80125240);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_8012533C);

void func_80125438(StgRec *arg0, s16 *arg1) {
    VECTOR sp10;
    MATRIX *temp_s0;

    *(s32 *)((u8 *)arg0 + 0x18) = 0x1000; /* PS1-layout */
    arg0->f1C = 0;
    arg0->f20 = 0x1000;
    arg0->f24 = 0;
    arg0->f28 = 0x1000;
    arg0->f2C = 0;
    arg0->f30 = 0;
    arg0->f34 = 0;
    if (arg0->f03 == 2) {
        sp10.vz = 0x11A0;
        sp10.vy = 0x11A0;
        sp10.vx = 0x11A0;
    } else {
        sp10.vz = 0x1000;
        sp10.vx = 0x1000;
        sp10.vy = arg1[1];
    }
    sp10.pad = 0;
    temp_s0 = (MATRIX *)((u8 *)arg0 + 0x18) /* PS1-layout */;
    ScaleMatrix(temp_s0, &sp10);
    RotMatrixY(arg1[2], temp_s0);
    RotMatrixZ(arg1[3], temp_s0);
}

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_801254E8);

void func_801255CC(StgRec *arg0) {
    u8 *temp_v0;

    temp_v0 = func_80031618();
    if (temp_v0 != NULL) {
        temp_v0[0] = 1;
        temp_v0[2] = 0x1C;
        temp_v0[3] = 0;
        temp_v0[0xC] = ((u8 *)arg0)[1];
        temp_v0[0xD] = arg0->f03;
    }
}

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_80125628);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_80125840);

void func_80125B34(StgRec *arg0) {
    arg0->f00 |= 2;
    arg0->f08++;
}

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_80125B50);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_80125BC4);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_80125C88);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_80125DB4);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_80125E54);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_80125E80);

void func_8012642C(void *, void *);
extern u32 D_801335C0[];

void func_80126224(ObjHdr *h) {
    StgRec *arg0 = (StgRec *)h;
    void *temp_s1;

    temp_s1 = &arg0->f48;
    PS1_FN(StgFnArgs, D_801335C0[arg0->f08])(arg0, &D_800C4C48, temp_s1);
    func_8012642C(arg0, temp_s1);
}

void func_80126288(StgRec *arg0, void *arg1, void *arg2) {
    arg0->f00 |= 6;
    func_8002F9C4((u8 *)arg0, NULL);
    arg0->f40 = 0x808080;
    if (arg0->f03 == 0) {
        arg0->f38.y = 0x100;
    }
    arg0->f09 = 0;
    arg0->f08 = (u8) (arg0->f08 + 1);
}

extern u32 D_801335C8[];

void func_801262EC(StgRec *h, void *arg1, void *arg2) {
    StgFx *arg0 = (StgFx *)h;
    PS1_FN(StgFxFn, D_801335C8[arg0->f3])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_80126328);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_801263A8);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_8012642C);

void func_801273A0(StgRec *);
void func_8012751C(StgRec *);
extern u32 D_801335D0[];

void func_801264AC(ObjHdr *h) {
    StgRec *arg0 = (StgRec *)h;
    PS1_FN(StgFn, D_801335D0[arg0->f08])(arg0);
    func_801273A0(arg0);
    if ((s8)arg0->f0F != 0) {
        func_8012751C(arg0);
    }
}

extern u32 D_801335DC[];

void func_80126514(StgRec *h) {
    StgFx *arg0 = (StgFx *)h;
    PS1_FN(StgFxFn, D_801335DC[arg0->f3])(arg0);
}

s32 func_80048C60(s16 *arg0);
extern u8 D_8013361C[];
void func_8012742C(StgRec *);
void func_8012748C(StgRec *);

void func_80126550(StgFx *h) {
    *(u32 *)&((StgRec *)h)->f44 = 0; /* PS1-layout: a word over f44 and f46, one store */
    if (func_8001DA58(0x5AU) != 0) {
        func_8003AC9C(func_80048C60((s16 *)D_8013361C), 0x10060200);
        func_8003AC9C(func_80048C60((s16 *)(D_8013361C + 0x28)), 0x10060300);
        ((StgRec *)h)->f08 = 2;
        return;
    }
    func_8012742C((StgRec *)h);
    ((StgRec *)h)->f0C = 0;
    ((StgRec *)h)->f0D = 0;
    ((StgRec *)h)->f0F = 1;
    func_8012748C((StgRec *)h);
}

extern u8 D_80133624[];

void func_801265F4(StgFx *h) {
    *(u32 *)&((StgRec *)h)->f44 = 0; /* PS1-layout: a word over f44 and f46, one store */
    if (func_8001DA58(0x5BU) != 0) {
        func_8003AC9C(func_80048C60((s16 *)D_80133624), 0x10060200);
        func_8003AC9C(func_80048C60((s16 *)(D_80133624 + 0x28)), 0x10060300);
        ((StgRec *)h)->f08 = 2;
        return;
    }
    func_8012742C((StgRec *)h);
    ((StgRec *)h)->f0C = 0;
    ((StgRec *)h)->f0D = 0;
    ((StgRec *)h)->f0F = 1;
    func_8012748C((StgRec *)h);
}

extern u8 D_8013362C[];

void func_80126698(StgFx *h) {
    *(u32 *)&((StgRec *)h)->f44 = 0; /* PS1-layout: a word over f44 and f46, one store */
    if (func_8001DA58(0x5CU) != 0) {
        func_8003AC9C(func_80048C60((s16 *)D_8013362C), 0x10060200);
        func_8003AC9C(func_80048C60((s16 *)(D_8013362C + 0x28)), 0x10060300);
        ((StgRec *)h)->f08 = 2;
        return;
    }
    func_8012742C((StgRec *)h);
    ((StgRec *)h)->f0C = 0;
    ((StgRec *)h)->f0D = 0;
    ((StgRec *)h)->f0F = 1;
    func_8012748C((StgRec *)h);
}

void func_8012742C(StgRec *);
void func_8012748C(StgRec *);

void func_8012673C(StgRec *arg0) {
    *(u32 *)&arg0->f44 = 0; /* PS1-layout: a word over f44 and f46, one store */
    func_8012742C(arg0);
    arg0->f0C = 0;
    arg0->f0D = 0;
    arg0->f0F = 1;
    func_8012748C(arg0);
}

extern u8 D_8013363C[];

void func_80126780(StgFx *arg0) {
    *(u32 *)&((StgRec *)arg0)->f44 = 0; /* PS1-layout */
    if (func_8001DA58(0x56U) != 0) {
        func_8003AC9C(func_80048C60((s16 *)D_8013363C), 0x10060100);
        func_8003AC9C(func_80048C60((s16 *)(D_8013363C + 0x28)), 0x10060102);
        ((StgRec *)arg0)->f08 = 2;
        return;
    }
    ((StgRec *)arg0)->f02 = 0x2F;
    func_8012742C((StgRec *)arg0);
    ((StgRec *)arg0)->f02 = 0x36;
    ((StgRec *)arg0)->f0C = 0;
    ((StgRec *)arg0)->f0D = 0;
    ((StgRec *)arg0)->f0F = 1;
    func_8012748C((StgRec *)arg0);
}

void func_80126830(StgFx *arg0) {
    if (PS1_P(StgRec, *(u32 *)&((StgRec *)arg0)->f44)->f03 == 4) {
        ((StgRec *)arg0)->f02 = 0x2F;
    }
    func_8012742C((StgRec *)arg0);
    ((StgRec *)arg0)->f02 = 0x36;
    ((StgRec *)arg0)->f0C = 1;
    ((StgRec *)arg0)->f0D = 1;
    ((StgRec *)arg0)->f0F = 0;
}

void func_80126890(StgFx *arg0) {
    StgRec *r = (StgRec *)arg0;

    *(u32 *)&r->f44 = 0; /* PS1-layout */
    func_8012742C(r);
    r->f0C = 2;
    r->f0F = 0;
    r->f0D = r->f03 != 6;
}

extern u32 D_801335FC[];

void func_801268D8(StgRec *h) {
    StgFx *arg0 = (StgFx *)h;
    PS1_FN(StgFxFn, D_801335FC[arg0->f3])(arg0);
}

void func_8001A008(s16 arg0, s32 arg1, s32 arg2);
extern u8 D_800B526D[];
extern s32 D_800C1C84[];

void func_80126914(StgFx *arg0) {
    s32 temp_v1;
    s8 temp_v0;
    u8 temp_a0;

    temp_a0 = ((StgRec *)arg0)->f09;
    temp_v1 = temp_a0 & 0xFF;
    switch (temp_v1) {
    case 0:
        if (D_800C1C84[0] & 1) {
            ((StgRec *)arg0)->f09 = (u8)(temp_a0 + 1);
            return;
        }
        return;
    case 1:
        if (!(D_80098A58 & 0x08000000)) {
            func_80053A08(0, 0xB);
            D_800C1C84[0] &= ~1;
            D_800B526D[0] |= 0x40;
            ((StgRec *)arg0)->f09 = (u8)(((StgRec *)arg0)->f09 + 1);
            return;
        }
        break;
    case 2:
        if (!(D_80098A58 & 0x08000000)) {
            if (func_8001DA58(0x5AU) != 0) {
                ((StgRec *)arg0)->f09 = (u8)(((StgRec *)arg0)->f09 + 1);
                return;
            }
            D_800B526D[0] &= 0xBF;
            ((StgRec *)arg0)->f09 = 0U;
            return;
        }
        break;
    case 3:
        if ((s8)((StgRec *)arg0)->f0E == 0x20) {
            func_8001A008(0x105, 0, 0);
        }
        temp_v0 = (u8)((StgRec *)arg0)->f0E - 1;
        ((StgRec *)arg0)->f0E = temp_v0;
        if (((u32)temp_v0 << 0x18) == 0) {
            func_8001A008(0x185, 0, 0);
            func_8003AC9C(func_80048C60((s16 *)D_8013361C), 0x10060200);
            func_8003AC9C(func_80048C60((s16 *)(D_8013361C + 0x28)), 0x10060300);
            D_800B526D[0] &= 0xBF;
            ((StgRec *)arg0)->f08 = 2;
        }
        break;
    }
}

void func_80126AF0(StgFx *arg0) {
    s32 temp_v1;
    s8 temp_v0;
    u8 temp_a0;

    temp_a0 = ((StgRec *)arg0)->f09;
    temp_v1 = temp_a0 & 0xFF;
    switch (temp_v1) {
    case 0:
        if (D_800C1C84[0] & 2) {
            ((StgRec *)arg0)->f09 = (u8)(temp_a0 + 1);
            return;
        }
        return;
    case 1:
        if (!(D_80098A58 & 0x08000000)) {
            func_80053A08(0, 0xF);
            D_800C1C84[0] &= ~2;
            D_800B526D[0] |= 0x40;
            ((StgRec *)arg0)->f09 = (u8)(((StgRec *)arg0)->f09 + 1);
            return;
        }
        break;
    case 2:
        if (!(D_80098A58 & 0x08000000)) {
            if (func_8001DA58(0x5BU) != 0) {
                ((StgRec *)arg0)->f09 = (u8)(((StgRec *)arg0)->f09 + 1);
                return;
            }
            D_800B526D[0] &= 0xBF;
            ((StgRec *)arg0)->f09 = 0U;
            return;
        }
        break;
    case 3:
        if ((s8)((StgRec *)arg0)->f0E == 0x20) {
            func_8001A008(0x105, 0, 0);
        }
        temp_v0 = (u8)((StgRec *)arg0)->f0E - 1;
        ((StgRec *)arg0)->f0E = temp_v0;
        if (((u32)temp_v0 << 0x18) == 0) {
            func_8001A008(0x185, 0, 0);
            func_8003AC9C(func_80048C60((s16 *)D_80133624), 0x10060200);
            func_8003AC9C(func_80048C60((s16 *)(D_80133624 + 0x28)), 0x10060300);
            D_800B526D[0] &= 0xBF;
            ((StgRec *)arg0)->f08 = 2;
        }
        break;
    }
}

void func_80126CCC(StgFx *arg0) {
    s32 temp_v1;
    s8 temp_v0;
    u8 temp_a0;

    temp_a0 = ((StgRec *)arg0)->f09;
    temp_v1 = temp_a0 & 0xFF;
    switch (temp_v1) {
    case 0:
        if (D_800C1C84[0] & 4) {
            ((StgRec *)arg0)->f09 = (u8)(temp_a0 + 1);
            return;
        }
        return;
    case 1:
        if (!(D_80098A58 & 0x08000000)) {
            func_80053A08(0, 0x11);
            D_800C1C84[0] &= ~4;
            D_800B526D[0] |= 0x40;
            ((StgRec *)arg0)->f09 = (u8)(((StgRec *)arg0)->f09 + 1);
            return;
        }
        break;
    case 2:
        if (!(D_80098A58 & 0x08000000)) {
            if (func_8001DA58(0x5CU) != 0) {
                ((StgRec *)arg0)->f09 = (u8)(((StgRec *)arg0)->f09 + 1);
                return;
            }
            D_800B526D[0] &= 0xBF;
            ((StgRec *)arg0)->f09 = 0U;
            return;
        }
        break;
    case 3:
        if ((s8)((StgRec *)arg0)->f0E == 0x20) {
            func_8001A008(0x105, 0, 0);
        }
        temp_v0 = (u8)((StgRec *)arg0)->f0E - 1;
        ((StgRec *)arg0)->f0E = temp_v0;
        if (((u32)temp_v0 << 0x18) == 0) {
            func_8001A008(0x185, 0, 0);
            func_8003AC9C(func_80048C60((s16 *)D_8013362C), 0x10060200);
            func_8003AC9C(func_80048C60((s16 *)(D_8013362C + 0x28)), 0x10060300);
            D_800B526D[0] &= 0xBF;
            ((StgRec *)arg0)->f08 = 2;
        }
        break;
    }
}

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_80126EA8);

void func_8001A008(s16 arg0, s32 arg1, s32 arg2);
extern u8 D_800B526D[];
extern s32 D_800C1C84[];
extern u16 D_800C1C8C[];

void func_801270D4(StgFx *arg0) {
    s8 temp_v0;
    u8 temp_v1;

    temp_v1 = ((StgRec *)arg0)->f09;
    switch (temp_v1) {
    case 0:
        if (D_800C1C8C[0] == 1) {
            D_800C1C8C[0] = 0;
            ((StgRec *)arg0)->f09 = 3U;
            return;
        }
        if (D_800C1C84[0] & 0x10) {
            ((StgRec *)arg0)->f09 = 1U;
            return;
        }
        return;
    case 1:
        if (!(D_80098A58 & 0x08000000)) {
            func_80053A08(0, 0x13);
            D_800C1C84[0] &= ~0x10;
            D_800B526D[0] |= 0x40;
            ((StgRec *)arg0)->f09 = (u8)(((StgRec *)arg0)->f09 + 1);
            return;
        }
        break;
    case 2:
        if (!(D_80098A58 & 0x08000000)) {
            D_800B526D[0] &= 0xBF;
            ((StgRec *)arg0)->f09 = 0U;
            return;
        }
        break;
    case 3:
        if ((s8)((StgRec *)arg0)->f0E == 0x20) {
            func_8001A008(0x105, 0, 0);
        }
        temp_v0 = (u8)((StgRec *)arg0)->f0E - 1;
        ((StgRec *)arg0)->f0E = temp_v0;
        if (((u32)temp_v0 << 0x18) == 0) {
            func_8001A008(0x185, 0, 0);
            func_8003AC9C(func_80048C60((s16 *)D_8013363C), 0x10060100);
            func_8003AC9C(func_80048C60((s16 *)(D_8013363C + 0x28)), 0x10060102);
            ((StgRec *)arg0)->f08 = 2;
        }
        break;
    }
}

void func_801272A4(StgFx *h) {
    StgRec *arg0 = (StgRec *)h;

    u8 var_v0;
    StgRec *temp_v1;

    temp_v1 = PS1_P(StgRec, *(u32 *)&arg0->f44); /* PS1-layout */
    arg0->f08 = temp_v1->f08;
    arg0->f0E = temp_v1->f0E;
    arg0->f40 = temp_v1->f40;
    if ((s8)arg0->f0E == 0) {
        var_v0 = arg0->f00 & 0xFD;
    } else {
        var_v0 = arg0->f00 | 2;
    }
    arg0->f00 = var_v0;
}

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_801272F8);

void func_80127380(StgRec *h) {
    u8 *arg0 = (u8 *)h;
    func_80031A4C(arg0);
}

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_801273A0);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_8012742C);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_8012748C);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_8012751C);

void func_80127F3C(void *);
extern u32 D_8013366C[];

void func_801277C4(ObjHdr *h) {
    StgRec *arg0 = (StgRec *)h;
    PS1_FN(StgFn, D_8013366C[arg0->f08])(arg0);
    func_80127F3C(arg0);
}

extern u32 D_80133678[];

void func_80127814(StgRec *h) {
    StgFx *arg0 = (StgFx *)h;
    PS1_FN(StgFxFn, D_80133678[arg0->f3])(arg0);
}

void func_8012800C(StgRec *);
void func_8012806C(StgRec *);

void func_80127850(StgRec *arg0) {
    *(u32 *)&arg0->f44 = 0; /* PS1-layout: a word over f44 and f46, one store */
    func_8012800C(arg0);
    arg0->f0C = 0;
    arg0->f0D = 0;
    func_8012806C(arg0);
}

void func_8012788C(StgRec *arg0) {
    func_8012800C(arg0);
    arg0->f0C = 1;
    arg0->f0D = 1;
}

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_801278C0);

void func_801279E8(StgRec *arg0) {
    arg0->f02 = 0x16;
    arg0->f03 = 1;
    arg0->f00 |= 6;
    func_8002F9C4((u8 *)arg0, &arg0->f03);
    arg0->f02 = 0x37;
    arg0->f03 = 3;
    arg0->f40 = 0x2C808080;
    *(u32 *)&arg0->f48 = 0; /* PS1-layout: a word over f48 and the 2 bytes of pad4A after it */
    arg0->f08 = 1;
    arg0->f09 = 0;
    arg0->state = 0;
    arg0->f0B = 0;
}

void func_80127A68(StgRec *arg0) {
    func_8012800C(arg0);
    arg0->f0C = 2;
    arg0->f0D = (s8) (arg0->f03 != 4);
}

extern u32 D_80133690[];

void func_80127AA8(StgRec *h) {
    StgFx *arg0 = (StgFx *)h;
    PS1_FN(StgFxFn, D_80133690[arg0->f3])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_80127AE4);

void func_80127EA4(StgFx *h) {
    StgRec *arg0 = (StgRec *)h;
    u8 temp_v0;
    u8 var_v0;

    arg0->f08 = PS1_P(StgRec, *(u32 *)&arg0->f44)->f08;
    temp_v0 = PS1_P(StgRec, *(u32 *)&arg0->f44)->f0E;
    arg0->f0E = temp_v0;
    if (temp_v0 == 0) {
        var_v0 = arg0->f00 & 0xFD;
    } else {
        var_v0 = arg0->f00 | 2;
    }
    arg0->f00 = var_v0;
}

void func_80127EE8(StgFx *h) {
    StgRec *arg0 = (StgRec *)h;
    *(u32 *)&arg0->f48 = (*(u32 *)&arg0->f48 + 8) & 0xFFF; /* PS1-layout: a word over f48 and pad4A */
}

void func_80127F00(StgFx *h) {
    StgRec *arg0 = (StgRec *)h;
    StgRec *p = PS1_P(StgRec, *(u32 *)&arg0->f44);
    *(u32 *)&arg0->f48 = *(u32 *)&p->f48; /* PS1-layout: a word over f48 and the 2 bytes of pad4A after it */
}

void func_80127F14(void) {}

void func_80127F1C(StgRec *h) {
    u8 *arg0 = (u8 *)h;
    func_80031A4C(arg0);
}

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_80127F3C);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_8012800C);

u8 *func_80031734(void);

void func_8012806C(StgRec *arg0) {
    u8 *temp_v0;
    u16 temp_v1;

    temp_v0 = func_80031734();
    if (temp_v0 != NULL) {
        temp_v0[0] = 1;
        temp_v0[2] = 0x37;
        temp_v0[3] = 1;
        *(s16 *)&temp_v0[0x38] = (s16)((u16)arg0->f38.x + 0x400);
        *(u16 *)&temp_v0[0x3A] = (u16)arg0->f38.y;
        temp_v1 = (u16)arg0->f38.z;
        *(u32 *)&temp_v0[0x44] = PS1_A(arg0);
        *(u16 *)&temp_v0[0x3C] = temp_v1;
        *(u32 *)&arg0->f44 = PS1_A(temp_v0); /* PS1-layout */
    }
}

u8 *func_80031734(void);
void func_801280DC(StgRec *arg0) {
    u8 *temp_v0;
    u16 temp_v1;

    temp_v0 = func_80031734();
    if (temp_v0 != NULL) {
        temp_v0[0] = 1;
        temp_v0[2] = 0x37;
        temp_v0[3] = 3;
        *(u16 *)&temp_v0[0x38] = (u16)arg0->f38.x;
        *(u16 *)&temp_v0[0x3A] = (u16)arg0->f38.y;
        temp_v1 = (u16)arg0->f38.z;
        *(u32 *)&temp_v0[0x44] = PS1_A(arg0);
        *(u16 *)&temp_v0[0x3C] = temp_v1;
        *(u32 *)&arg0->f44 = PS1_A(temp_v0); /* PS1-layout */
    }
}

void func_8012814C(ObjHdr *h) {
    SVECTOR sp10;
    VECTOR sp18;
    MATRIX *temp_s0;
    StgRec *arg0 = (StgRec *)h;

    switch (arg0->f08) {
    case 0:
        arg0->f00 |= 6;
        func_8002F9C4((u8 *)arg0, (u8 *)arg0 + 3);
        arg0->f40 = 0x808080;
        arg0->f08 = arg0->f08 + 1;
        /* fallthrough */
    case 1:
        temp_s0 = (MATRIX *)((u8 *)arg0 + 0x18) /* PS1-layout */;
        sp10.vx = 0;
        sp10.vy = 0;
        sp10.vz = 0;
        RotMatrixYXZ(&sp10, temp_s0);
        sp18.vx = 0x1000;
        sp18.vy = 0x1000;
        sp18.vz = 0x1000;
        ScaleMatrix(temp_s0, &sp18);
        return;
    }
}

extern VECTOR D_8010069C;
extern u32 D_801336B8[];

void func_801281F8(ObjHdr *obj) {
    StgRec *arg0 = (StgRec *)obj;
    VECTOR sp10;

    sp10 = D_8010069C;
    PS1_FN(StgFn, D_801336B8[arg0->f08])(arg0);
    if ((s8)arg0->f0C == -1) {
        if ((arg0->f0E & 3) == 0) {
            arg0->f0D = (u8)(arg0->f0D + (s8)arg0->f0C);
        }
        arg0->f0E = (u8)(arg0->f0E + 1);
    }
    *(u32 *)((u8 *)arg0 + 0x18) = 0x1000; /* PS1-layout */
    arg0->f20 = 0x1000;
    arg0->f28 = 0x1000;
    arg0->f1C = 0;
    arg0->f24 = 0;
    arg0->f2C = 0;
    arg0->f30 = 0;
    arg0->f34 = 0;
    arg0->f38.y = (s16)((u16)arg0->f38.y + (s8)arg0->f0D);
    ScaleMatrix((MATRIX *)((u8 *)arg0 + 0x18) /* PS1-layout */, &sp10);
    RotMatrixY(0x800, (MATRIX *)((u8 *)arg0 + 0x18) /* PS1-layout */);
}

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_80128310);

extern u8 D_800C4C48;
extern u32 D_801336C0[];

void func_8012838C(StgRec *arg0) {
    PS1_FN(StgFn2, D_801336C0[arg0->f09])(arg0, (s32 *)&D_800C4C48);
}

void func_801283CC(StgRec *arg0, s32 *arg1) {
    s8 temp_v1;

    temp_v1 = arg0->f0F;
    if (temp_v1 == 0x66) {
        arg0->f0E = 0;
        arg0->f0C = -1;
    } else if (temp_v1 == 0x76) {
        arg0->f0C = 0;
        arg0->f0D = 0;
        arg0->state = 0;
        arg0->f09 = (u8) (arg0->f09 + 1);
    }
    arg0->f0F = (s8) ((u8) arg0->f0F + 1);
}

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_80128420);

extern u32 D_80138CC8[];

void func_801284A4(StgRec *arg0) {
    PS1_FN(StgFn, D_80138CC8[arg0->f08])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_801284E0);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_80128770);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_801287D4);

void func_801288B8(StgFx *arg0) {
    if (arg0->f24 <= 0) {
        func_80031988((u8 *)arg0);
        return;
    }
    arg0->f24 -= 8;
    arg0->f18 -= arg0->f26;
}

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_8012890C);

extern u32 D_80138CF8[];

void func_8012897C(StgFx *arg0) {
    PS1_FN(StgFxFn, D_80138CF8[arg0->f3])(arg0);
}

extern u32 D_80138CFC[];

void func_801289B8(StgRec *arg0) {
    PS1_FN(StgFn, D_80138CFC[arg0->f08])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_801289F4);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_80128B28);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_80128D9C);

extern u32 D_80138D18[];

void func_80128DE0(StgRec *arg0) {
    PS1_FN(StgFn, D_80138D18[arg0->f08])(arg0);
}

typedef struct {
    u8 b0, b1, b2, b3, b4, b5;
    u16 h6;
} Ent8; /* PS1-layout: an 8-byte entry of the table at record offset 0x28 */

extern u8 D_80138D08[];
extern u8 D_80138D0A[];
extern u8 D_80138D0C[];

void func_80128E1C(StgRec *arg0) {
    u8 i;
    Ent8 *tab;

    tab = (Ent8 *)((u8 *)arg0 + 0x28); /* PS1-layout */
    arg0->f08 = 1;
    arg0->f09 = 0;
    arg0->state = 0;
    arg0->f0B = 0;
    arg0->f0D = 0;
    arg0->f0E = 0;
    arg0->f0F = 0;
    for (i = 0; i < 4; i++) {
        tab[i].b0 = (u8)(rand() & 0x1F);
        tab[i].b1 = (u8)(rand() & 0xF);
        tab[i].b2 = (u8)((rand() & 0x3F) + 1);
        tab[i].b3 = (u8)(D_80138D08[arg0->f03 << 3] + (rand() & 0x1F));
        tab[i].b4 = (u8)*(u16 *)(D_80138D0A + (arg0->f03 << 3));
        tab[i].h6 = (u16)(*(u16 *)(D_80138D0C + (arg0->f03 << 3)) + (rand() & 0x3F));
    }
}

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_80128F2C);

void func_8012928C(u8 *arg0) {
    func_80031988(arg0);
}

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_801292AC);

extern u32 D_80138D74[];

void func_801293A4(StgFx *arg0) {
    PS1_FN(StgFxFn, D_80138D74[arg0->f3])(arg0);
}

extern u32 D_80138D88[];

void func_801293E0(StgRec *arg0) {
    PS1_FN(StgFn, D_80138D88[arg0->f08])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_8012941C);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_80129544);

void func_801295A0(u8 *arg0) {
    func_80031988(arg0);
}

extern u32 D_80138D94[];

void func_801295C0(StgRec *arg0) {
    PS1_FN(StgFn, D_80138D94[arg0->f08])(arg0);
}

void func_801295FC(StgRec *arg0) {
    arg0->f08 = 1;
    *(s16 *)&arg0->f20 = 0x188; /* PS1-layout */
    arg0->f09 = 0;
    arg0->state = 0;
    arg0->f0B = 0;
    arg0->f0E = 0;
    arg0->f0F = 0;
    ((s16 *)&arg0->f1C)[0] = 0; /* PS1-layout */
    ((s16 *)&arg0->f1C)[1] = -0xD4; /* PS1-layout */
    *(s16 *)&arg0->f28 = (s16)(arg0->f0D * 0xC + 0xF); /* PS1-layout */
}

void func_80129648(StgRec *arg0) {
    u16 temp_v0;

    temp_v0 = *(u16 *)&arg0->f28 - 1;
    *(u16 *)&arg0->f28 = temp_v0;
    if (((u32)temp_v0 << 0x10) == 0) {
        arg0->f08 = 2;
    }
}

void func_80129714(void *);

void func_80129670(StgRec *h) {
    StgFx *arg0 = (StgFx *)h;
    s16 temp_v0;

    arg0->f1E = (s16) (-0xC8 - ((s32) (rcos(*(s16 *)&arg0->f28 * 0x10) * 0xC8) >> 0xC));
    func_80129714(arg0);
    temp_v0 = (u16) *(s16 *)&arg0->f28 + 1;
    *(s16 *)&arg0->f28 = temp_v0;
    if (temp_v0 >= 0x81) {
        arg0->f08 = 3;
    }
}

void func_801296F4(u8 *arg0) {
    func_80031988(arg0);
}

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_80129714);

extern u32 D_80138DA4[];

void func_80129810(StgRec *arg0) {
    PS1_FN(StgFn, D_80138DA4[arg0->f08])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_8012984C);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_80129990);

void func_80129A04(u8 *arg0) {
    func_80031988(arg0);
}

extern u32 D_80138DB0[];

void func_80129A24(StgRec *arg0) {
    PS1_FN(StgFn, D_80138DB0[arg0->f08])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_80129A60);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_80129AE0);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_80129B7C);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_80129BD8);

extern u32 D_80138DBC[];

void func_80129D28(StgRec *arg0) {
    PS1_FN(StgFn, D_80138DBC[arg0->f08])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_80129D64);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_80129DCC);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_80129E68);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_80129EC4);

extern u32 D_80138EE8[];

void func_8012A0DC(StgRec *arg0) {
    PS1_FN(StgFn, D_80138EE8[arg0->f08])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_8012A118);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_8012A270);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_8012A374);

void func_8012A6C4(void) {}

void func_8012A6CC(void) {}

void func_8012A6D4(u8 *arg0) {
    func_80031988(arg0);
}

extern u32 D_80138F3C[];

void func_8012A6F4(StgRec *arg0) {
    PS1_FN(StgFn, D_80138F3C[arg0->f08])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_8012A730);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_8012A824);

void func_8012A964(u8 *arg0) {
    func_80031988(arg0);
}

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_8012A984);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_8012ABE0);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_8012AD08);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_8012AE60);

void func_8012ABE0();
void func_8012AD08();
void func_8012AE60();

void func_8012B284(ObjHdr *h) {
    StgRec *arg0 = (StgRec *)h;
    u8 temp_v1;

    temp_v1 = arg0->f03;
    switch (temp_v1) {                              /* irregular */
    case 0:
        if (arg0->f08 != 2) {
            func_8012AD08();
            return;
        }
        func_80031988((u8 *)arg0);
        return;
    case 1:
        func_8012ABE0();
        return;
    case 2:
        func_8012AE60();
        return;
    }
}

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_8012B320);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_8012B440);

extern u32 D_801396BC[];

void func_8012B4FC(StgRec *arg0) {
    PS1_FN(StgFn, D_801396BC[arg0->f08])(arg0);
}

s32 func_8012B830(void);
extern u32 D_801395AC[];
extern u8 D_800AD168[];

void func_8012B538(StgRec *arg0) {
    u32 temp_v0;
    u8 temp_v1;
    u8 temp_a0;
    u8 temp_v0_b;

    temp_v0 = D_801395AC[arg0->f03];
    arg0->f20 = temp_v0;
    arg0->f1C = temp_v0;
    temp_v1 = PS1_P(u8, arg0->f20)[2];
    arg0->f0D = 0;
    arg0->f0C = temp_v1;
    temp_a0 = PS1_P(u8, *(u32 *)&arg0->f1C)[1];
    temp_v0_b = PS1_P(u8, *(u32 *)&arg0->f1C)[0];
    *(u32 *)&arg0->pos.z = PS1_A(D_800AD168) + (((u32)temp_v0_b + ((u32)temp_a0 << 8)) * 2); /* PS1-layout */
    if (func_8012B830() != 0) {
        func_800319F4((u8 *)arg0);
    }
    arg0->f08 = 1;
}

s32 func_8012B830(void);
void func_8012B63C(StgRec *);
void func_8012B5D4(StgRec *arg0) {
    arg0->f0D++;
    if (arg0->f0C < (s8)arg0->f0D) {
        if (func_8012B830()) {
            func_800319F4((u8 *)arg0);
        }
    }
    func_8012B63C(arg0);
}

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_8012B63C);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_8012B830);

extern u32 D_801396C4[];

void func_8012B8E4(StgRec *arg0) {
    PS1_FN(StgFn, D_801396C4[arg0->f08])(arg0);
}

extern u32 D_801396CC[];

void func_8012B920(StgFx *arg0) {
    PS1_FN(StgFxFn, D_801396CC[arg0->f3])(arg0);
}

void func_8012B95C(u8 *arg0) {
    func_800319F4(arg0);
}

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_8012B97C);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_8012BB54);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_8012BBEC);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_8012BD4C);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_8012BEC4);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_8012C03C);

void func_8012C1B4(StgFx *arg0) {
    arg0->f08 = 1;
}

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_8012C1C0);

void func_800398F8();
extern u8 D_800A395F;

s32 func_8012C228(StgRec *arg0) {
    s32 var_s1;
    u8 temp_v1;

    temp_v1 = arg0->state;
    var_s1 = 0;
    switch (temp_v1) {
    case 0:
        func_800398F8(4, 0x200, 0x400, D_800B51C4);
        arg0->state = (u8)(arg0->state + 1);
        break;
    case 1:
        if (D_800A395F == 0) {
            if ((u32)arg0->f1C >= 0x5AU) {
                var_s1 = 1;
            } else {
                arg0->state = 0;
            }
        }
        break;
    }
    arg0->f1C = arg0->f1C + 1;
    return var_s1;
}

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text", func_8012C2EC);
