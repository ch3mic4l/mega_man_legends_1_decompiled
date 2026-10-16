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
void func_8001F158();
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
INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_80103CB8", func_80103CB8);

void func_80103A4C(void);
extern s16 D_80098A72;
extern u32 D_80139710;
extern s8 D_800B51B8;
extern u8 D_800B51B9;
extern s8 D_800B5224;
extern s8 D_800B5226;
extern s32 D_800B55D8;
extern s32 D_800B55DC;
extern s32 D_800B55E0;
extern u16 D_800B55E8;
extern u16 D_800B55EA;
extern u16 D_800B55EC;
extern u16 D_800B55F0;
extern u16 D_800B55F2;
extern u16 D_800B55F4;
extern u8 D_800B55F8;
StgFx *func_8012B320(u16 *arg0, s8 arg1, s8 arg2, s16 arg3, s32 arg4, u8 arg5, u8 arg6);
StgFx *func_8012B440(s16 arg0, s16 arg1, s8 arg2, s16 arg3, s32 arg4, s32 arg5);

/* Stage 1a start-up object, state f06 0..2: sets the player and the D_800B55xx globals, spawns three effects (func_8012B320),
 * waits for D_80098A72; the frame counter f10 then spawns the func_8012B440 rings at fixed frames and animates the first effect. */
void func_80103ECC(StgRec *obj) {
    PL_WORK *pl = (PL_WORK *)D_800B51B0;
    s16 pos[3];
    s16 y;
    s16 z;

    switch (obj->f06) {
    case 0:
        y = -0xC1;
        z = 0x5DC;
        D_800B51B8 = 3;
        D_800B51B9 = 1;
        do { /* codegen: the block makes the compiler load y/z (li s1/s0) before the stores, as the original does */
            D_800B55DC = 0xFF3F0000;
            D_800B55E0 = 0x05DC0000;
            D_800B55E8 = 0;
            D_800B55EA = y;
            D_800B55EC = z;
            D_800B55F4 = (D_800B55F0 = (D_800B55D8 = 0));
            D_800B55F2 = 0x800;
            D_800B55F8 = 0x80;
            D_800B5226 = 0;
        } while (0);
        D_800B5224 = 0;
        pl->f00 |= 3;
        ((PL_WORK *)D_800B51B0)->fBD |= 0x10;
        func_80103A14(0);
        func_801039DC(0);
        pos[0] = 0x96;
        pos[1] = y;
        pos[2] = z;
        obj->fA0 = PS1_A(func_8012B320((u16 *)pos, 0xA, 1, 0x14, -3, 1, 1));
        pos[0] = 0;
        pos[1] = y;
        pos[2] = 0x898;
        obj->f9C = PS1_A(func_8012B320((u16 *)pos, 4, 2, 0x14, -3, 1, 0));
        pos[0] = -0x96;
        pos[1] = y;
        pos[2] = 0x960;
        obj->f98 = PS1_A(func_8012B320((u16 *)pos, 0xA, 1, 0x14, -3, 1, 0));
        obj->f06 = obj->f06 + 1;
        break;
    case 1:
        pl->f00 &= 0xFE;
        obj->f06 = obj->f06 + 1;
        break;
    case 2:
        if (D_80098A72 == 0) {
            func_801039DC(4);
            obj->f05 = obj->f05 + 1;
            D_80139710 &= ~0x80;
            obj->f06 = obj->f06 + 1;
        }
        break;
    }
    func_80103A4C();
    switch (obj->f10) {
    case 0x1E:
        func_8012B440(0, 0x50, 0, 0xF, 0x80, 3);
        break;
    case 0x28:
        func_8012B440(0, 0x28, 3, 0x14, 0x60, 4);
        break;
    case 0x2D:
        func_8012B440(0, 0x50, 2, 0x14, 0x80, 4);
        /* fallthrough */
    case 0x41:
        func_8012B440(0, 0x32, 1, 0x14, 0x80, 6);
        break;
    }
    if ((u32)(obj->f10 - 0x1F) < 0x3BU) {
        PS1_P(StgFx, obj->fA0)->f0D = PS1_P(StgFx, obj->fA0)->f0D + 1;
        return;
    }
    if (obj->f10 == 0x5A) {
        func_80031988(PS1_P(u8, obj->fA0));
    }
}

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

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_80103CB8", func_8010441C);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_80103CB8", func_80104630);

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

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_80103CB8", func_801047D0);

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

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_80103CB8", func_8010493C);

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

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_80103CB8", func_80104BAC);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_80103CB8", func_80104CE8);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_80103CB8", func_80104EC8);

extern u32 D_80130508[];

void func_80105200(StgRec *arg0) {
    PS1_FN(StgFn, D_80130508[arg0->f04])(arg0);
}

extern u32 D_80130514[];

void func_8010523C(StgRec *arg0) {
    PS1_FN(StgFn, D_80130514[arg0->f04])(arg0);
}
