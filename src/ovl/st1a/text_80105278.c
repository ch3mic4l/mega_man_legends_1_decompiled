#include "common.h"
#include "ps1ptr.h"
#include "psyq/libgte.h"
#include "psyq/libgpu.h"
#include "stgturn.h"
#include "stgmove.h"
#include "ovl/stgrec.h"
#include "ovl/titlectl.h"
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
#include "gte.h"
extern s16 D_800B51C4[4]; /* Player_work + 0x14: the position halfwords and the pad halfword; the callers copy all eight bytes (PS1-layout) */
extern u8 D_80130610[];
s32 func_8003648C(void *, u8 *);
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
void func_801006F8(void);
extern u32 D_800989FC;
void func_8010097C(void);
extern s8 D_800C1B62[];
extern s8 D_800C1B61[];
extern u32 D_8012E8DC[];
extern u8 D_800989F8[];
void func_8010098C(void);
void func_8001DF10();
extern s32 D_8012E944;
void func_80100B70(StgRec *arg0);
void func_80100C24(StgRec *arg0);
void func_80100C54(StgRec *arg0);
void func_80100C5C(StgRec *arg0);
void func_80100C8C(StgRec *arg0);
void func_80100C94(StgRec *arg0);
void func_80100C9C(StgRec *arg0);
void func_80100CA4(StgRec *arg0);
void func_80100CAC(StgRec *arg0);
void func_80100CB4(StgRec *arg0);
void func_80100CBC(StgRec *arg0);
void func_80100CC4(StgRec *arg0);
void func_80100CCC(StgRec *arg0);
void func_80100DB8(StgRec *arg0);
extern u32 D_8012E94C[];
void func_80100DC0(StgRec *arg0);
void Cd_enqueue_4_id(u32);
s32 Cd_is_busy(void);
s32 func_8001D878(void);
void func_8001F158(void);
void func_80101304(StgRec *arg0);
void func_801013D4(void);
s32 func_8003AC9C(s32 slot, s32 key);
extern u8 D_8012E958[];
extern s16 D_801396F4;
void func_801013DC(StgRec *arg0);
void func_80101494(void);
void func_8010149C(void);
void func_8010158C(StgRec *arg0);
void func_801015E4(void);
void func_801015EC(void);
void func_801015F4(void);
void func_801015FC(void);
void func_80101604(void);
void func_801017F4(void);
void func_801017FC(void);
void func_80101804(void);
void func_8010180C(void);
void func_80101814(void);
void func_8010181C(void);
void func_80101824(void);
void func_8010182C(StgRec *arg0);
void func_80101884(void);
void func_8010188C(void);
void func_80101894(void);
void func_8010189C(StgRec *arg0);
void func_8010194C(void);
void func_80101A8C(StgRec *arg0);
void func_80101AC0(StgRec *arg0);
void func_80101B38(s32 arg0);
void func_80101B58(s32 arg0);
void func_80101BF0(StgRec *arg0);
void func_80101DB8(void);
void func_80101DC0(StgRec *arg0);
void func_80101FFC(StgRec *arg0);
void func_80102030(StgRec *arg0);
void func_80102198(void);
void func_801021A0(void);
void func_801021A8(StgRec *arg0);
void func_801021FC(StgRec *arg0);
void func_80102288(void);
void func_80102290(StgRec *arg0);
extern u8 D_80139702;
extern u8 D_80139701;
extern u8 D_80139700;
extern u32 D_8012F74C[];
extern u32 D_80139708;
void func_80102438(s32 arg0);
extern u8 D_80139705;
extern u8 D_80139704;
extern u8 D_80139703;
extern u32 D_8012F794[];
extern u32 D_8013970C;
void func_80102470(s32 arg0);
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
void func_80102590(s32 arg0);
u8 *func_80031618(void);
void func_8010282C(StgRec *arg0, s32 arg1);
void func_801029E8(StgRec *arg0);
void func_80102A50(StgRec *arg0);
void func_801024A8();
void func_80102C14(StgRec *arg0);
void func_80102CA4(StgRec *arg0);
void func_8010282C(StgRec *, s32);
extern u8 D_8012F7CC[0x14]; /* a 0x14-byte spawn record */
void func_80102E8C(StgRec *arg0);
extern s32 D_800BBACC;
extern s32 D_800BBAD0;
extern s16 D_800BBAD4;
extern s16 D_800BBAD6;
extern u8 D_8012F7E0[0x14]; /* a 0x14-byte spawn record */
extern s8 D_800BBAC8;
void func_80102F20(StgRec *arg0);
extern s32 D_800BBB04;
extern s32 D_800BBB08;
extern s16 D_800BBB0C;
extern s16 D_800BBB0E;
extern u8 D_8012F7F4[0x14]; /* a 0x14-byte spawn record */
extern s8 D_800BBB00;
void func_80102FEC(StgRec *arg0);
void func_801030A8(StgRec *arg0);
extern s8 D_800BBB38;
extern u8 D_8012F808[];
void func_801030EC(StgRec *arg0);
void func_8010317C(StgRec *arg0);
void func_801033FC(StgRec *arg0);
extern u32 D_8012FED8[];
void func_801039A0(StgRec *arg0);
extern u8 D_80139716;
extern u8 D_80139715;
extern u8 D_80139714;
extern u32 D_8012FF0C[];
extern u32 D_8013971C;
void func_801039DC(s32 arg0);
extern u8 D_80139719;
extern u8 D_80139718;
extern u8 D_80139717;
extern u32 D_8012FF50[];
extern u32 D_80139720;
void func_80103A14(s32 arg0);
void func_80103B34(s8 arg0, s16 arg1, s16 arg2, s16 arg3, u16 arg4);
typedef struct {
    u8 pad0[0x74];
    u32 ot;
} StgDB;
PS1_LAYOUT(StgDB, 0x78);
extern u32 D_80098934[];
/* A tile (TILE, 0x10 bytes) and the draw-mode word (DR_MODE, 0xC bytes) after it, both linked into the display buffer's
 * ordering-table head (0x74) with addPrim. */
void func_80103B9C(s8 arg0);
void func_80103A4C(void);
void func_80104238(StgRec *arg0);
extern u8 D_8012FF78[0x14]; /* a 0x14-byte spawn record */
void func_801042B0(StgRec *arg0);
void func_80104370(void);
extern u8 D_8012FF8C[];
void func_80104378(StgRec *arg0);
void func_80104740(StgRec *arg0);
void func_801048F8(StgRec *arg0);
void func_80104A80(StgRec *arg0);
extern u32 D_80130508[];
void func_80105200(StgRec *arg0);
extern u32 D_80130514[];
void func_8010523C(StgRec *arg0);
s32 func_8001DE84(void);
void func_8001E6C0(s32, s32, s32);
void func_8001EC0C(void);
void func_8001F070(void);
void func_8001F580(s32, s32, s32);
s32 func_80042238(u8 *);
void func_8005D7C0(void);
void func_8010702C(void);
void func_80106FBC(s32 arg0);
void func_80106FF4(s32 arg0);
extern u8 D_80098788;
extern s16 D_80098A72;
extern u32 D_800BC7F0;
extern u8 D_80130674[];
extern u8 D_80131270[];

void func_80105278(StgRec *h) {
    TitleCtl *arg0 = (TitleCtl *)h; /* PS1-layout: the title controller record */
    PL_WORK *pl = (PL_WORK *)D_800B51B0;

    switch (arg0->sub) {
    case 0:
        if (func_80042238((u8 *)pl) != 0) {
            pl->kind = 3;
            pl->f09 = 0;
            arg0->sub++;
        }
        break;
    case 1:
        if ((D_80098A72 == 0) && (D_80098788 == 0)) {
            func_8001F580(0xC0, 1, 1);
            func_8005D7C0();
            arg0->f0A = 0x80;
            arg0->sub++;
        }
        break;
    case 2:
        if (Cd_is_busy() == 0) {
            Cd_enqueue_4_id(0x2000001F);
            arg0->sub++;
        }
        break;
    case 3:
        if (func_8001D878() != 0) {
            func_8001E6C0(0, 0, 0);
            D_800BC7F0 = PS1_A(D_80130674);
            arg0->cb = PS1_A(D_80131270);
            arg0->f0C = 0;
            pl->kind = 3;
            pl->f09 = 1;
            pl->savedPos.x = 0x80;
            pl->savedPos.y = -1;
            pl->savedPos.z = 0x580;
            pl->savedFix.x = 0x800000;
            pl->savedFix.y = 0xFFFF0000;
            pl->savedFix.z = 0x05800000;
            pl->savedRot.y = 0x800;
            pl->savedRot.x = 0;
            pl->savedRot.z = 0;
            pl->f448 = 0x30;
            pl->f170 = 0;
            pl->fBD |= 0x10;
            func_80106FBC(0);
            func_80106FF4(0);
            func_8001EC0C();
            func_8001F070();
            arg0->sub++;
        }
        break;
    case 4:
        func_80017C30(6);
        func_8010702C();
        func_8001EC0C();
        func_8001F070();
        arg0->state = 1;
        arg0->sub = 0;
        arg0->f06 = 0;
        arg0->pad7 = 0;
        break;
    }
    if (func_8001DE84() != 0) {
        arg0->f0A |= 1;
    }
}

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_80105278", func_80105488);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_80105278", func_80105598);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_80105278", func_801056D4);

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

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_80105278", func_80105A10);

void func_80105BA8(void) {}

void func_80105BB0(StgRec *arg0) {
    if (arg0->f10 == 0) {
        ((PL_WORK *)D_800B51B0)->f00 &= 0xFD;
    }
}


void func_80105BE0(StgRec *arg0) {
    if (arg0->f10 == 0) {
        D_800B51B0[0] |= 2;
    }
}

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_80105278", func_80105C10);

extern u8 D_800B55F8;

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

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_80105278", func_80105F88);

void func_80106010(void) {}

void Cd_enqueue_2(s32, s32, s32);
void Cd_enqueue_6(s32);
extern u8 D_80130624[0x14]; /* a 0x14-byte spawn record */

void func_80106018(StgRec *arg0) {
    s8 i;

    if (arg0->f10 == 0) {
        func_80031824(PS1_P(u8, arg0->f24));
        func_80031A4C(PS1_P(u8, arg0->f28));
        func_80031824(PS1_P(u8, arg0->f2C));
        func_80031824(PS1_P(u8, arg0->f30));
        i = 4;
        do {
            func_800318D8(PS1_P(u8, *(u32 *)((u8 *)arg0 + 0x24 + 4 * i))); /* PS1-layout */
            i++;
        } while (i < 10);
        i = 0;
        func_80031824(PS1_P(u8, *(u32 *)((u8 *)arg0 + 0x4C))); /* PS1-layout */
        func_80031824(PS1_P(u8, *(u32 *)((u8 *)arg0 + 0x50))); /* PS1-layout */
        func_80031824(PS1_P(u8, *(u32 *)((u8 *)arg0 + 0x54))); /* PS1-layout */
        do {
            *(u32 *)((u8 *)arg0 + 0x24 + 4 * i) = 0; /* PS1-layout */
            i++;
        } while (i < 13);
        func_8001EAE8(D_80130624);
        PS1_P(StgRec, arg0->f24)->f09 = 2;
        *(u32 *)&PS1_P(StgRec, arg0->f24)->f48 = 0x500; /* PS1-layout */
        D_800BBB00 = 3;
        D_800BBB0C = 0;
        D_800BBB0E = 0;
        D_800BBB04 = 0;
        D_800BBB08 = 0;
        Cd_enqueue_2(0, 1, 0);
        arg0->f06 = 0;
        arg0->state |= 0x80;
        func_80106F38(0xE);
    } else {
        *(s32 *)&PS1_P(StgRec, arg0->f24)->f48 -= 8; /* PS1-layout */
    }
    switch (arg0->f06) {
    case 0:
        if (arg0->f10 == 0xA) {
            Cd_enqueue_6(0xC1);
            arg0->f05 = 1;
            arg0->f06++;
        }
        return;
    case 1:
        if (Cd_is_busy() != 0) {
            return;
        }
        arg0->f06++;
        return;
    case 2:
        if (arg0->f10 >= 0xA0) {
            Cd_enqueue_4_id(0x20000021);
            arg0->f06++;
        }
        break;
    case 3:
        if (func_8001D878() != 0) {
            arg0->f05 = 2;
            arg0->f06 = 0;
            func_8001F158();
        }
        break;
    }
}

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_80105278", func_80106278);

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

void func_801064A8(StgRec *arg0) {
    if (arg0->f10 == 0) {
        ((PL_WORK *)D_800B51B0)->f00 &= 0xFD;
    }
}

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

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_80105278", func_801066A0);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_80105278", func_8010693C);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_80105278", func_801069CC);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_80105278", func_80106AFC);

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

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_80105278", func_80106BC8);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_80105278", func_80106E1C);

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

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_80105278", func_8010702C);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_80105278", func_80107110);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_80105278", func_80107338);

void func_80036478(u8 *, u8, u32);
extern u32 D_80098844;
extern u8 D_801315F8[];
s32 func_80048E6C(u8 *);
void func_801074DC(StgRec *arg0) {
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
    arg0->f78 = PS1_A(D_801315F8);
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

void func_8001A050(s16, StgPos *);
void func_80047228(void *, void *, s32);
void func_80109078(StgRec *);
s32 func_8010927C(StgRec *);
extern u32 D_801315CC[];

void func_801076CC(StgRec *arg0) {
    u8 *s = (u8 *)arg0 + 0x328; /* PS1-layout */
    StgFx *fx;

    if (!(arg0->f03 & 0x20) && func_8003648C((u8 *)arg0 + 0x34C, (u8 *)arg0) != 0) { /* PS1-layout */
        *(u16 *)((u8 *)arg0 + 0x328) |= 0x10; /* PS1-layout */
    } else {
        *(u16 *)s &= 0xFFEF; /* PS1-layout */
    }
    if (*(u16 *)s & 2) { /* PS1-layout */
        func_8010927C(arg0);
    }
    PS1_FN(StgFn, D_801315CC[arg0->f09])(arg0);
    if (*(u16 *)s & 1) { /* PS1-layout */
        switch (arg0->f09) {
        case 1:
            arg0->f09 = arg0->f0E;
            break;
        case 6:
            if (*(s16 *)((u8 *)arg0 + 0x6E) < 0x33) { /* PS1-layout */
                arg0->f09 = 5;
            } else if (*(u16 *)s & 0x10) { /* PS1-layout */
                arg0->f09 = 9;
            } else {
                func_80109078(arg0);
            }
            break;
        default:
            if (*(u16 *)s & 0x10) { /* PS1-layout */
                arg0->f09 = 9;
            } else {
                func_80109078(arg0);
            }
            break;
        }
        *(u16 *)((u8 *)arg0 + 0xA) = 0; /* PS1-layout: state and the byte after it */
        arg0->f03 &= 0xBF;
        *(u16 *)s &= 0xFFFE; /* PS1-layout */
    }
    if (*(s16 *)(s + 0x34) != 0) { /* PS1-layout */
        *(s16 *)(s + 0x34) -= 1; /* PS1-layout */
    }
    if (*(s16 *)(s + 0x36) != 0) { /* PS1-layout */
        *(s16 *)(s + 0x36) -= 1; /* PS1-layout */
    }
    if (*(s16 *)(s + 0xA) != 0) { /* PS1-layout */
        *(s16 *)(s + 0xA) -= 1; /* PS1-layout */
    }
    if (*(u16 *)s & 0x40) { /* PS1-layout */
        *(u16 *)(s + 0x38) -= 1; /* PS1-layout */
        if (*(s16 *)(s + 0x38) < 0) { /* PS1-layout */
            fx = (StgFx *)func_80031618();
            *(u32 *)(s + 0x40) = PS1_A(fx); /* PS1-layout */
            if (fx != 0) {
                fx->kind = 5;
                PS1_P(StgFx, *(u32 *)(s + 0x40))->f2 = 0x80; /* PS1-layout */
                PS1_P(StgFx, *(u32 *)(s + 0x40))->f3 = 0x41; /* PS1-layout */
                PS1_P(StgFx, *(u32 *)(s + 0x40))->f38 = arg0->pos; /* PS1-layout */
            }
            func_80031824((u8 *)arg0);
            func_80047228(arg0, (u8 *)arg0 + 0x180 /* PS1-layout */, *(s16 *)(s + 6)); /* PS1-layout */
            func_8001A050(0xA1, (StgPos *)((u8 *)arg0 + 0x180)); /* PS1-layout */
        }
    }
}

void func_80107930(u8 *arg0) {
    func_80031824(arg0);
}

s32 func_8001DA58(u32 n);
void func_80107950(StgRec *arg0) {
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

void func_80107A80(StgRec *arg0) {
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

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_80105278", func_80107BAC);
