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
#include "stgqueue.h"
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
void func_8010578C(void);
void func_80105794(void);
extern u8 D_80130534[0x14]; /* a 0x14-byte spawn record */
void func_80106F38(s8);
void func_8010579C(StgRec *arg0);
extern u8 D_80130520[];
extern s8 D_80139734;
void func_80105818(StgRec *arg0);
s32 func_801058F8(void);
extern u8 D_801305FC[0x14]; /* a 0x14-byte spawn record */
void func_80105918(StgRec *arg0);
void func_8010599C(StgRec *arg0);
void func_80105BA8(void);
void func_80105BE0(StgRec *arg0);
extern u8 D_800B55F8;
void func_80106FBC(s32 arg0);
void func_80106FF4(s32 arg0);
void func_80105D30(StgRec *arg0);
void func_80105DA0(StgRec *arg0);
void func_80105DD8(StgRec *arg0);
void func_80105E70(StgRec *arg0);
void func_80105F18(StgRec *arg0);
void func_80106010(void);
void func_80106400(StgRec *arg0);
void func_801064D8(StgRec *arg0);
void func_8010658C(StgRec *arg0);
void func_80106620(void);
extern u8 D_8013064C[];
void func_80106628(StgRec *arg0);
void func_80106B50(StgRec *arg0);
extern u16 D_800B55E8;
extern u16 D_800B55EA;
extern u16 D_800B55EC;
extern u16 D_800B55F2;
void func_80106F38(s8 arg0);
extern u8 D_8013972E;
extern u8 D_8013972D;
extern u8 D_8013972C;
extern u32 D_801314EC[];
extern u32 D_80139724;
extern u8 D_80139731;
extern u8 D_80139730;
extern u8 D_8013972F;
extern u32 D_8013154C[];
extern u32 D_80139728;
void func_80107930(u8 *arg0);
extern u32 D_80098844;
void func_80107D68(StgRec *arg0) {
    u8 *s = (u8 *)arg0 + 0x328; /* PS1-layout */
    s32 t;
    s32 d;

    if (arg0->f33C & 0x02000000) {
        arg0->f330 = 0;
    }
    switch (arg0->state) {
    case 0:
        arg0->state = 1;
        arg0->fAC = 2;
        arg0->f64 = 0;
        *(s16 *)(s + 4) = 5; /* PS1-layout */
        *(s16 *)(s + 8) /* PS1-layout */ = PS1_P(u8, PS1_P(u32, D_80098844)[arg0->f02])[*(s16 *)(s + 6) /* PS1-layout */ * 16 + 0xA];
    case 1:
        *(u16 *)(s + 4) -= 1; /* PS1-layout */
        if ((s16)*(u16 *)(s + 4) >= 0) { /* PS1-layout */
            break;
        }
        arg0->state = 2;
        *(s16 *)(s + 4) = 5; /* PS1-layout */
    case 2:
        *(u16 *)(s + 4) -= 1; /* PS1-layout */
        if ((s16)*(u16 *)(s + 4) > 0) { /* PS1-layout */
            break;
        }
        arg0->state = 3;
        func_8001A050(0xB4, &arg0->pos);
        if (*(u16 *)s & 0x20) {
            *(s16 *)(s + 4) = arg0->f0D; /* PS1-layout */
            *(u16 *)s &= 0xFFDF;
        } else {
            *(s16 *)(s + 4) = 0x2D; /* PS1-layout */
        }
        break;
    case 3:
        if (*(s16 *)(s + 4) < 4) { /* PS1-layout */
            arg0->state = 4;
            arg0->f64 = 0x100;
        }
    case 4:
        *(u16 *)(s + 4) -= 1; /* PS1-layout */
        if ((s16)*(u16 *)(s + 4) < 0) { /* PS1-layout */
            arg0->state = 5;
            arg0->fAC += 1;
            *(s16 *)(s + 4) = 0xA; /* PS1-layout */
            *(s16 *)(s + 8) = 0; /* PS1-layout */
            /* the original jumps to case 5 here; the body is repeated so that cc1 cross-jumps it */
            if (arg0->f03 & 0x20) {
                func_80031824((u8 *)arg0);
            }
            *(u16 *)(s + 4) -= 1; /* PS1-layout */
            if ((s16)*(u16 *)(s + 4) < 0) { /* PS1-layout */
                *(s16 *)(s + 0x34) = 0x1E; /* PS1-layout */
                *(u16 *)s |= 1;
            }
        } else {
            if (*(u32 *)(s + 0x14) & 0x02000000) { /* PS1-layout */
                arg0->f09 = 6;
                *(u16 *)((u8 *)arg0 + 0xA) = 0; /* PS1-layout: clears state and f0B */
                break;
            }
            *(s16 *)(s + 0x44) = func_80031BEC((SVECTOR *)((u8 *)arg0 + 0x14), (SVECTOR *)&((PL_WORK *)D_800B51B0)->pos, arg0->f56, arg0->f64); /* PS1-layout */
            arg0->f56 = (arg0->f56 + *(s16 *)(s + 0x44)) & 0xFFF; /* PS1-layout */
            func_8002FEA4((u8 *)arg0, 0x300, 0, 0);
            *(s32 *)(s + 0x48) = func_8004B414((u8 *)arg0); /* PS1-layout */
            t = func_80048E6C((u8 *)arg0);
            arg0->pos.y = t;
            arg0->f20 = (u32)t << 16;
            d = arg0->pos.y - ((StgMove *)arg0)->pos2.y;
            if (d >= 0 ? d >= 0x21 : ((StgMove *)arg0)->pos2.y - arg0->pos.y >= 0x21) {
                arg0->f09 = 8;
                *(u16 *)((u8 *)arg0 + 0xA) = 0; /* PS1-layout: clears state and f0B */
                arg0->f03 |= 0x40;
                arg0->pos = ((StgMove *)arg0)->pos2;
                *(StgPos32 *)((u8 *)arg0 + 0x1C) = *(StgPos32 *)((u8 *)arg0 + 0x34); /* PS1-layout */
                *(s16 *)(s + 4) = -1; /* PS1-layout */
            }
            if (*(s32 *)(s + 0x48) & 0xF00) { /* PS1-layout */
                *(s16 *)(s + 4) = -1; /* PS1-layout */
            }
        }
        break;
    case 5:
        if (arg0->f03 & 0x20) {
            func_80031824((u8 *)arg0);
        }
        *(u16 *)(s + 4) -= 1; /* PS1-layout */
        if ((s16)*(u16 *)(s + 4) < 0) { /* PS1-layout */
            *(s16 *)(s + 0x34) = 0x1E; /* PS1-layout */
            *(u16 *)s |= 1;
        }
        break;
    }
}

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_80107D68", func_8010808C);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_80107D68", func_80108318);

void func_80108620(StgRec *arg0) {
    u8 *s = (u8 *)arg0 + 0x328; /* PS1-layout */
    u16 temp;

    switch (arg0->state) {
    case 0:
        arg0->state = 1;
        arg0->fAC = 6;
        arg0->f32C = 0xA;
        arg0->f330 = 0;
        /* fallthrough */
    case 1:
        temp = *(u16 *)(s + 4) - 1; /* PS1-layout */
        *(u16 *)(s + 4) = temp; /* PS1-layout */
        if ((s16)temp < 0) {
            arg0->state = 2;
        } else {
            arg0->f46 = 0xA - temp;
        }
        /* fallthrough */
    case 2:
        func_8002FEA4((u8 *)arg0, 0, (u32)arg0->f46 << 7, 0);
        if ((func_8004B414((u8 *)arg0) & 0x1000) && (s16)*(u16 *)(s + 4) < 0) { /* PS1-layout */
            *(u16 *)s |= 1; /* PS1-layout */
        }
        return;
    }
}

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_80107D68", func_80108720);

extern u8 D_8013161C[];
extern u8 D_80131610[];
s32 func_8004B414(u8 *);
void func_80108958(StgRec *arg0) {
    u8 *s = (u8 *)arg0 + 0x328;
    s32 v;
    s32 r;
    s32 t;
    u8 *tab;
    u8 b;

    switch (arg0->state) {
    case 0:
        arg0->state = 1;
        arg0->fAC = 0xC;
        *(s16 *)(s + 8) = 0;
        *(u16 *)s &= 0xFFF7;
        if (arg0->f03 & 0x40) {
            arg0->f44 = 8;
            tab = D_8013161C;
            *(u32 *)(s + 0x3C) = PS1_A(tab);
            b = *tab;
            *(s16 *)(s + 2) = 7;
            *(u16 *)(s + 4) = b;
            *(s16 *)(s + 8) = PS1_P(u8, PS1_P(u32, D_80098844)[arg0->f02])[*(s16 *)(s + 6) * 16 + 0xB];
        } else {
            arg0->f44 = 0x10;
            *(u32 *)(s + 0x3C) = PS1_A(D_80131610);
            *(u16 *)(s + 4) = D_80131610[0];
        }
        if (*(s16 *)((u8 *)arg0 + 0x6E) <= 0) {
            *(u16 *)s &= 0xFFFB;
        }
    case 1:
        if (*(s16 *)(s + 4) < 0) {
            arg0->state = 2;
        }
    case 2:
        t = *(u16 *)(s + 4) - 1;
        *(s16 *)(s + 4) = t;
        v = PS1_P(u8, *(u32 *)(s + 0x3C))[arg0->f0B + 1] - t;
        arg0->f46 = v * 8;
        func_8002FEA4((u8 *)arg0, arg0->f44 * 16, arg0->f46 * 16, 0);
        r = func_8004B414((u8 *)arg0);
        *(s32 *)(s + 0x48) = r;
        if (r == 0) {
            return;
        }
        if (r & 0xF00) {
            arg0->f44 = 0;
        }
        if (*(s32 *)(s + 0x48) & 0x1000) {
            func_8001A050(0xDE, &arg0->pos);
            arg0->f0B += 2;
            if (arg0->f0B < 0xA) {
                arg0->state = 1;
                arg0->fAC += 1;
                if (arg0->f03 & 0x40) {
                    arg0->f44 = 8;
                } else {
                    arg0->f44 = 0x10;
                }
                *(s16 *)(s + 4) = PS1_P(u8, *(u32 *)(s + 0x3C))[arg0->f0B];
                *(u16 *)s |= 8;
            } else if (*(s16 *)((u8 *)arg0 + 0x6E) <= 0) {
                *(u16 *)s |= 1;
            } else {
                arg0->state = 3;
                arg0->fAC = 0x11;
                *(s16 *)(s + 4) = 0x12;
            }
        }
        break;
    case 3:
        *(u16 *)(s + 4) -= 1;
        if ((s16)*(u16 *)(s + 4) < 0) {
            *(u16 *)s |= 9;
            return;
        }
        *(s16 *)(s + 0x44) = func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)D_800B51C4, arg0->f56, 0x80);
        arg0->f56 = (arg0->f56 + *(s16 *)(s + 0x44)) & 0xFFF;
        break;
    }
}

s32 func_80031198(SVECTOR *, SVECTOR *);
extern s16 D_800B5206[];
s32 func_8004B414(u8 *);
s32 func_80048E6C(u8 *);
void func_80108C24(StgRec *arg0) {
    u8 *s = (u8 *)arg0 + 0x328;
    s16 step;
    s32 h;
    u16 f;

    *(s16 *)((u8 *)arg0 + 0x36E) = func_80031198((SVECTOR *)D_800B51C4, (SVECTOR *)&arg0->pos) - *(u16 *)D_800B5206;
    switch (arg0->state) {
    case 0:
        arg0->state = 1;
        arg0->fAC = 1;
        *(s16 *)((u8 *)arg0 + 0x32C) = 0x5A;
        *(s16 *)((u8 *)arg0 + 0x330) = 0;
    case 1:
        if (*(u32 *)((u8 *)arg0 + 0x80) > 0x480000 && (*(u16 *)s & 0x10)) {
            arg0->f09 = 3;
            *(u16 *)&arg0->state = 0;
            return;
        }
        step = func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)D_800B51C4, arg0->f56, 0x20);
        *(s16 *)(s + 0x44) = step;
        arg0->f56 = (arg0->f56 + step) & 0xFFF;
        func_8002FEA4((u8 *)arg0, 0x34, 0, 0);
        *(s32 *)(s + 0x48) = func_8004B414((u8 *)arg0);
        if (arg0->fA6 == 1) {
            func_8001A050(0xB0, &arg0->pos);
        }
        h = func_80048E6C((u8 *)arg0);
        arg0->pos.y = h;
        ((StgMove *)arg0)->fix.y = (u32)h << 16;
        if (arg0->pos.y - ((StgMove *)arg0)->pos2.y >= 0 ? arg0->pos.y - ((StgMove *)arg0)->pos2.y >= 0x21 : ((StgMove *)arg0)->pos2.y - arg0->pos.y >= 0x21) {
            ((StgMove *)arg0)->pos = ((StgMove *)arg0)->pos2;
            ((StgMove *)arg0)->fix = ((StgMove *)arg0)->fix2;
            goto restart;
        }
        if (*(s32 *)(s + 0x48) & 0xF00) {
restart:
            arg0->f09 = 1;
            *(u16 *)&arg0->state = 0;
            arg0->f0E = 4;
            return;
        }
        if (*(s16 *)(s + 0x36) == 0 && *(u32 *)((u8 *)arg0 + 0x80) <= 0x11FFF) {
            arg0->f09 = 0xA;
            *(u16 *)&arg0->state = 0;
            *(u16 *)s = *(u16 *)s & 0xFFFE;
            return;
        }
        if (*(s16 *)(s + 0x34) == 0 && *(u32 *)((u8 *)arg0 + 0x80) <= 0x11FFFF) {
            s16 t = *(s16 *)(s + 0x44);

            if (t >= 0 ? t < 0x10 : -t < 0x10) {
                if (((*(s16 *)(s + 0x46) + 0x400) & 0xFFF) < 0x800) {
                    arg0->f09 = 4;
                    *(u16 *)&arg0->state = 0;
                    return;
                }
            }
        }
        f = *(u16 *)s;
        if (!(f & 0x10)) {
            *(u16 *)s = f | 1;
        }
        break;
    }
}

extern u32 D_80098844;
void func_80108EC8(StgRec *arg0) {
    u8 *s = (u8 *)arg0 + 0x328;
    s16 step;
    s32 h;

    switch (arg0->state) {
    case 0:
        arg0->state = 1;
        arg0->fAC = 4;
        *(s16 *)((u8 *)arg0 + 0x32C) = 0x2D;
        *(s16 *)((u8 *)arg0 + 0x330) = PS1_P(u8, PS1_P(u32, D_80098844)[arg0->f02])[*(s16 *)((u8 *)arg0 + 0x32E) * 16 + 0xA];
    case 1:
        if (arg0->fA6 == 1) {
            func_8001A050(0xB5, &arg0->pos);
        }
        *(u16 *)(s + 4) -= 1;
        if ((s16)*(u16 *)(s + 4) <= 0) {
            *(s16 *)(s + 0x36) = 0x2D;
            *(u16 *)s |= 1;
        }
        step = func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)D_800B51C4, arg0->f56, 0x20);
        *(s16 *)(s + 0x44) = step;
        arg0->f56 = (arg0->f56 + step) & 0xFFF;
        func_8002FEA4((u8 *)arg0, 0x34, 0, 0);
        *(s32 *)(s + 0x48) = func_8004B414((u8 *)arg0);
        h = func_80048E6C((u8 *)arg0);
        arg0->pos.y = h;
        ((StgMove *)arg0)->fix.y = (u32)h << 16;
        if (arg0->pos.y - ((StgMove *)arg0)->pos2.y >= 0 ? arg0->pos.y - ((StgMove *)arg0)->pos2.y >= 0x21 : ((StgMove *)arg0)->pos2.y - arg0->pos.y >= 0x21) {
            ((StgMove *)arg0)->pos = ((StgMove *)arg0)->pos2;
            ((StgMove *)arg0)->fix = ((StgMove *)arg0)->fix2;
        }
        break;
    }
}

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_80107D68", func_80109078);

u8 *func_80031518(void);
void func_80109144(StgRec *arg0) {
    u8 *s = (u8 *)arg0 + 0x328;
    u8 *o = func_80031518();

    *(u32 *)((u8 *)arg0 + 0x374) = PS1_A(o);
    if (o != 0) {
        PS1_P(u8, *(u32 *)((u8 *)arg0 + 0x374))[0] = 1;
        if (*(s16 *)((u8 *)arg0 + 0x32E) == 0) {
            PS1_P(u8, *(u32 *)((u8 *)arg0 + 0x374))[2] = 6;
            PS1_P(u8, *(u32 *)((u8 *)arg0 + 0x374))[3] = 0;
            *(s32 *)(PS1_P(u8, *(u32 *)((u8 *)arg0 + 0x374)) + 0x20) = *(s32 *)((u8 *)arg0 + 0x20) + 0xFFC40000;
            *(s32 *)(PS1_P(u8, *(u32 *)((u8 *)arg0 + 0x374)) + 0x9C) = 0x20;
            *(s32 *)(PS1_P(u8, *(u32 *)((u8 *)arg0 + 0x374)) + 0xA0) = 0x10;
            func_8001A050(0xB2, &arg0->pos);
        } else {
            PS1_P(u8, *(u32 *)((u8 *)arg0 + 0x374))[2] = 9;
            PS1_P(u8, *(u32 *)((u8 *)arg0 + 0x374))[3] = 3;
            *(s32 *)(PS1_P(u8, *(u32 *)((u8 *)arg0 + 0x374)) + 0x20) = *(s32 *)((u8 *)arg0 + 0x20) + 0xFFB00000;
        }
        *(s32 *)(PS1_P(u8, *(u32 *)(s + 0x4C)) + 0x1C) = *(s32 *)((u8 *)arg0 + 0x1C);
        *(s32 *)(PS1_P(u8, *(u32 *)(s + 0x4C)) + 0x24) = *(s32 *)((u8 *)arg0 + 0x24);
        *(u16 *)(PS1_P(u8, *(u32 *)(s + 0x4C)) + 0x64) = arg0->f56;
        func_80030150((s32 *)(PS1_P(u8, *(u32 *)(s + 0x4C)) + 0x1C), (s16 *)(PS1_P(u8, *(u32 *)(s + 0x4C)) + 0x14)); /* PS1-layout */
        func_8002FFC4((s16 *)(PS1_P(u8, *(u32 *)(s + 0x4C)) + 0x14), (s32 *)(PS1_P(u8, *(u32 *)(s + 0x4C)) + 0x1C), /* PS1-layout */
                      *(s16 *)(PS1_P(u8, *(u32 *)(s + 0x4C)) + 0x64), 0x6E0, 0, 0);
    }
}

extern StgPos D_8013162C;
s32 func_8010927C(StgRec *arg0) {
    u8 *s = (u8 *)arg0 + 0x328;
    u32 w = *(u32 *)(s + 0x14);
    s32 a = w & PSX_TAG_ADDR_MASK;
    u16 sum;
    s16 id;

    if (a != 0) {
        if (w & 0x38000000) {
            *(u16 *)((u8 *)arg0 + 0xB2) = *(u16 *)((u8 *)arg0 + 0x6E);
            *(u16 *)((u8 *)arg0 + 0x6E) -= a;
            if ((s16)*(u16 *)((u8 *)arg0 + 0x6E) <= 0) {
                *(u16 *)s = (*(u16 *)s & 0xFFFD) | 0x48;
                a = PS1_P(u8, PS1_P(u32, D_80098844)[arg0->f02])[*(s16 *)(s + 6) * 16 + 9];
            }
            if (*(u16 *)s & 8) {
                sum = *(u16 *)(s + 0xA) + a;
                *(u16 *)(s + 0xA) = sum;
                if (!(*(u32 *)(s + 0x14) & 0x20000000)
                    && (s16)sum < PS1_P(u8, PS1_P(u32, D_80098844)[arg0->f02])[*(s16 *)(s + 6) * 16 + 9]) {
                    if (*(s16 *)(s + 6) == 0) {
                        if (arg0->f09 != 6) {
                            *(u16 *)&arg0->state = 0;
                        }
                        arg0->f09 = 6;
                    }
                    goto call_a0;
                }
                if (arg0->f09 == 5) {
                    goto call_a0;
                }
                func_8001A050(0xA2, &arg0->pos);
                if (*(u16 *)(s + 0x22) & 1) {
                    *(s16 *)(s + 0x44) = func_80031198((SVECTOR *)&arg0->pos, (SVECTOR *)(s + 0x1C));
                    if ((((arg0->f56 - *(s16 *)(s + 0x44)) + 0x400) & 0xFFF) < 0x800) {
                        arg0->f09 = 7;
                        arg0->f56 = *(u16 *)(s + 0x44);
                    } else {
                        arg0->f09 = 8;
                        arg0->f56 = (*(u16 *)(s + 0x44) + 0x800) & 0xFFF;
                    }
                } else {
                    *(s16 *)(s + 0x44) = func_80031198((SVECTOR *)&D_8013162C, (SVECTOR *)(s + 0x1C));
                    if ((((*(s16 *)(s + 0x44) - arg0->f56) + 0x400) & 0xFFF) < 0x800) {
                        arg0->f09 = 8;
                        arg0->f56 = *(u16 *)(s + 0x44);
                    } else {
                        arg0->f09 = 7;
                        arg0->f56 = (*(u16 *)(s + 0x44) + 0x800) & 0xFFF;
                    }
                }
                *(u16 *)&arg0->state = 0;
                *(u16 *)(s + 0xA) = 0;
            } else {
                if ((*(u32 *)(s + 0x14) & 0x20000000)
                    || (id = 0xA0, !(*(s16 *)(s + 0xA) < PS1_P(u8, PS1_P(u32, D_80098844)[arg0->f02])[*(s16 *)(s + 6) * 16 + 9]))) {
                    id = 0xA2;
                    if (arg0->f09 == 5) {
call_a0:
                        id = 0xA0;
                    }
                }
                func_8001A050(id, &arg0->pos);
            }
            arg0->f15E = 0x7FFF;
            arg0->f03 &= 0xBF;
        } else {
            func_8001A050(0xA3, &arg0->pos);
        }
    }
    return 1;
}

extern u32 D_80131B90[];

void func_80109540(StgRec *arg0) {
    PS1_FN(StgFn, D_80131B90[arg0->f08])(arg0);
}

/* The block at 0x348 of the record as this initialiser keeps its address in a register (PS1-layout: offsets from 0x348 in the comments; StgRec's sub, f350, f352,
 * f354 and f368). */
typedef struct {
    u16 flags;      /* 0x00 */
    u8 pad2[0x6];
    s16 f8;         /* 0x08 (StgRec f350) */
    u16 fA;         /* 0x0A (StgRec f352) */
    StgPos pos;     /* 0x0C (StgRec f354) */
    u8 pad14[0xC];
    u16 f20;        /* 0x20 (StgRec f368) */
} StgSub348;
STATIC_ASSERT(sizeof(StgSub348) == 0x22, stgsub348_size);
extern u8 D_80131B84[];
void func_8010973C(StgRec *);
void func_8010957C(StgRec *arg0) {
    StgSub348 *sub = (StgSub348 *)((u8 *)arg0 + 0x348); /* PS1-layout */
    u32 w;

    arg0->f00 |= 2;
    if (arg0->f03 != 0) {
        func_8002F9C4((u8 *)arg0, &arg0->f03);
    } else {
        func_8002F9C4((u8 *)arg0, 0);
    }
    if (arg0->f02 == 0x26) {
        arg0->f158 = 0x1D701D7;
        w = 0x1D7;
    } else if (arg0->f02 == 0x24 || arg0->f02 == 0x30 || arg0->f02 == 0x42 || arg0->f02 == 0x53 || arg0->f02 == 0x5C || arg0->f02 == 0x44) {
        arg0->f158 = 0x21A021A;
        w = 0x21A;
    } else if (arg0->f02 == 0x5E) {
        arg0->f158 = 0x20001C0;
        w = 0x180;
    } else {
        arg0->f158 = 0x2000200;
        w = 0x200;
    }
    *(u32 *)((u8 *)arg0 + 0x15C) = w; /* PS1-layout */
    arg0->f15E = 0x4210;
    sub->flags = 2;
    sub->f8 = 0;
    if (arg0->f0D & 0x10) {
        sub->f20 = 0x2710;
    } else {
        sub->f20 = 0x1388;
    }
    sub->pos = arg0->pos;
    sub->fA = arg0->f56;
    arg0->f10 = PS1_A(D_80131B84);
    arg0->f54 = 0;
    arg0->f58 = 0;
    arg0->f44 = 0;
    arg0->f48 = 0;
    arg0->f6E = 0;
    arg0->fB0 = 0;
    arg0->fB2 = 0;
    arg0->f78 = 0;
    arg0->f08 = 1;
    arg0->state = 0;
    arg0->f0B = 0;
    arg0->f09 = arg0->f0D & 7;
    func_800322A8((u8 *)arg0, 0, 0);
    func_8010973C(arg0);
}

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_80107D68", func_8010973C);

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

void func_8010A384(StgRec *arg0) {
    StgSubTail *tail;

    tail = (StgSubTail *)((u8 *)arg0 + 0x348); /* PS1-layout: the tail of the record from +0x348 */
    if (arg0->f362 == 0) {
        if ((arg0->f35C == 0) && (arg0->f360 == arg0->f366)) {
            arg0->f56 = arg0->f352;
            arg0->pos = arg0->f354;
            goto snap;
        }
        /* codegen: the original reloads f362 through the tail pointer (+0x1A, same halfword as arg0->f362, so this is always true here); arg0->f362 compiles
         * differently, and StgSubTail has no f1A field */
        if (*(s16 *)((u8 *)tail + 0x1A) == 0) { /* PS1-layout */
            goto step;
        }
    }
    if (tail->f14 == 0) {
        if (tail->f18 == 1) {
            arg0->f56 = (tail->fA + 0x800) & 0xFFF;
            arg0->pos = *(StgPos *)((u8 *)tail + 0xC); /* PS1-layout */
snap:
            arg0->f1C = (s32)((u32)(s32)arg0->pos.x << 16);
            arg0->f20 = (u32)(s32)arg0->pos.y << 16; /* codegen: the y store is written before z; the scheduler then emits z first as the original does */
            arg0->f24 = (u32)(s32)arg0->pos.z << 16;
        }
    }
step:
    func_8002FEA4((u8 *)arg0, arg0->f44, 0, 0);
    tail->f18--;
    if (tail->f18 == 0) {
        arg0->f64 = (arg0->f56 + 0x800) & 0xFFF;
        tail->f16 = 1 - tail->f16;
        arg0->state = 1;
    } else {
        tail->f8--;
        if (tail->f8 == 0) {
            arg0->state = 1;
        } else if (func_8010BEA8(arg0, 0x40, 0x64) & 0xFF) {
            arg0->fAC = func_8010BE08(arg0->f02);
            tail->f8 = 0x3C;
            arg0->state = 6;
        }
    }
}

/* Stg_turn_step: heading step of a stage record, a mode handler the overlay's handler table calls with the record (obj). turn is the shortest signed turn
 * func_80031D5C returns for the record's f64, its heading f56 and the byte f0F; it is made non-negative when f362 is 0 and non-positive otherwise. A zero
 * turn flips two flags of the tail block at +0x348 (f14 and f16 each become 1 - f), copies the tail's f1E to f18 and sets state 1; otherwise a countdown in
 * the tail (f8) ends in state 1, or, when func_8010BEA8(obj, 0x40, 0x64) reports a hit, the countdown is reloaded with 0x3C, fAC gets func_8010BE08(f02),
 * state 6 is set and the function returns. In the other cases the heading f56 advances by turn (mod 0x1000) and func_8002FEA4 is called with the record, f44,
 * 0 and 0. What the tail flags and the countdown stand for is not known. */
void Stg_turn_step(StgRec *obj) {
    StgSubTail *tail;
    s16 turn;

    turn = func_80031D5C(obj->f64, obj->f56, (s8)obj->f0F);
    tail = (StgSubTail *)((u8 *)obj + 0x348); /* PS1-layout: the tail of the record from +0x348 */
    if (obj->f362 == 0 ? turn < 0 : turn > 0) { /* codegen: one combined condition and one negation reproduce the original branch layout; two nested ifs do not */
        turn = -turn;
    }
    if (turn == 0) {
        tail->f14 = 1 - tail->f14;
        tail->f18 = tail->f1E;
        tail->f16 = 1 - tail->f16;
        obj->state = 1;
    } else if (--tail->f8 == 0) {
        obj->state = 1;
    } else if (func_8010BEA8(obj, 0x40, 0x64) & 0xFF) {
        obj->fAC = func_8010BE08(obj->f02);
        tail->f8 = 0x3C;
        obj->state = 6;
        return;
    }
    obj->f56 = (obj->f56 + turn) & 0xFFF;
    func_8002FEA4((u8 *)obj, obj->f44, 0, 0);
}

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

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_80107D68", func_8010A87C);

void func_8010AAA4(StgRec *arg0) {
    StgSubTail *t = (StgSubTail *)((u8 *)arg0 + 0x348); /* PS1-layout */
    /* matching form: separate narrow locals per axis, and the clamp arm written twice (cc1 would otherwise share it and change the registers) */
    s16 lo;
    s16 half;
    s16 cur;
    s16 lo2;
    s16 half2;
    s16 cur2;

    if (func_8010BEA8(arg0, 0x40, 0x64) & 0xFF) {
        if (arg0->f02 == 0x2A) {
            u8 old = arg0->state;

            arg0->state = 6;
            arg0->f360 = old;
            arg0->f362 = (u8)arg0->fAC;
            return;
        }
        arg0->state = 1;
        return;
    }
    func_8002FEA4((u8 *)arg0, arg0->f44, 0, 0);
    lo = arg0->f354.x;
    half = arg0->f35C;
    cur = arg0->pos.x;
    if ((lo + half) < cur) {
        arg0->pos.x = lo + half;
        arg0->state = 5;
        arg0->f366 = 2;
        arg0->f64 = 0x1000 - arg0->f56;
        arg0->f350 = arg0->f350 + 0xA;
    } else if (cur < (lo - half)) {
        arg0->pos.x = lo - half;
        arg0->state = 5;
        arg0->f366 = 2;
        arg0->f64 = 0x1000 - arg0->f56;
        arg0->f350 = arg0->f350 + 0xA;
    }
    lo2 = *(s16 *)((u8 *)t + 0x10); /* PS1-layout: halfword at 0x358 */
    half2 = t->f16;
    cur2 = arg0->pos.z;
    if ((lo2 + half2) < cur2) {
        arg0->pos.z = lo2 + half2;
        arg0->state = 5;
        arg0->f64 = (0x800 - arg0->f56) & 0xFFF;
        t->f1E = 2;
        t->f8 = t->f8 + 0xA;
    } else if (cur2 < (lo2 - half2)) {
        arg0->pos.z = lo2 - half2;
        arg0->state = 5;
        arg0->f64 = (0x800 - arg0->f56) & 0xFFF;
        t->f1E = 2;
        t->f8 = t->f8 + 0xA;
    }
    arg0->f1C = (s32)((u32)(s32)arg0->pos.x << 16);
    arg0->f20 = (u32)(s32)arg0->pos.y << 16;
    arg0->f24 = (u32)(s32)arg0->pos.z << 16;
    if (--t->f8 == 0) {
        arg0->state = 1;
    }
}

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

u8 func_8010B068(StgRec *arg0) {
    s32 s;

    switch (arg0->sub.f2) {
    case 1:
        s = arg0->state;
        if (s >= 4) {
            if (s < 6) {
                return 1;
            }
            if (s == 8) {
                return 1;
            }
        }
        return 0;
    case 3:
        s = arg0->state;
        if (s < 6) {
            if (s < 4) {
                return 0;
            }
            return 1;
        }
        return 0;
    default:
        return 0;
    }
    s = 0; /* dead code: the original has 8 more bytes after the switch */
    do {
    } while (s);
}

u8 func_8010B068(StgRec *arg0);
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

extern u8 D_800B51B9;
extern u8 D_800B51BA;
void func_80039FAC(s32 *, s32, s32, s32);
extern s32 D_800A396C;
void func_8010B6F0(StgRec *arg0) {
    s32 v[3];
    SVECTOR from;
    PL_WORK *pl = (PL_WORK *)D_800B51B0;
    StgSub *sub;

    arg0->sub.f4 = arg0->f56;
    arg0->sub.f2 = arg0->fAC;
    D_800B51B9 = 0x10;
    D_800B51BA = 0;
    pl->f00 &= 0xFD;
    from = *(SVECTOR *)&arg0->pos;
    v[0] = arg0->pos.x;
    v[1] = arg0->pos.y - 0x30;
    v[2] = arg0->pos.z;
    func_80039FAC(v, 0x100, func_80031198(&from, (SVECTOR *)&pl->pos), D_800A396C + 0x6C);
    arg0->fAC = func_8010BE08(arg0->f02);
    sub = &arg0->sub;
    /* Matching form: repeat the bearing call in each arm, as in the original; do not cache the sign-test result. */
    sub->f6 = ((s16)func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)&pl->pos, arg0->f56, 0x800) < 0)
                  ? ((u32)-(s16)func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)&pl->pos, arg0->f56, 0x800) >> 3)
                  : ((s16)func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)&pl->pos, arg0->f56, 0x800) >> 3);
    sub->cnt++;
}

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

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_80107D68", func_8010BEA8);

void func_8002C8CC(u8 *, s32, s32, s32);
void func_8010C1C8(StgRec *, s16 *);
void func_8010C254(StgRec *arg0, s16 *arg1);
extern u8 D_800C4C51;
extern s32 D_800C4C58;

void func_8010BF50(ObjHdr *h) {
    s16 *sub;

    ((StgMove *)h)->pos2 = ((StgMove *)h)->pos;
    ((StgMove *)h)->fix2 = ((StgMove *)h)->fix;
    ((StgMove *)h)->rot2 = ((StgMove *)h)->rot;
    sub = (s16 *)&((StgRec *)h)->sub;
    ((StgRec *)h)->fAD = (u8)((StgRec *)h)->fAC;
    switch (((StgRec *)h)->f08) {
    case 0:
        func_8010C1C8((StgRec *)h, sub);
        break;
    case 1:
        if (D_800C4C51 == 14) {
            switch (D_800C4C58) {
            case 0xB9:
            case 0x2B2:
            case 0x334:
            case 0x186:
            case 0x50:
            case 0x7D:
            case 0x3C:
                *(s16 *)((u8 *)h + 0x34A) = 1; /* PS1-layout: the original stores through the record base, not the sub pointer */
                break;
            case 0x382:
            case 0x320:
            case 0x288:
            case 0x163:
            case 0xA8:
            case 0x6E:
            case 0x46:
            case 0x1E:
                sub[1] = 0;
                break;
            }
        } else if (D_800C4C51 == 15) {
            ((StgRec *)h)->f08++;
        }
        break;
    }
    func_8010C254((StgRec *)h, sub);
    if ((u8)((StgRec *)h)->fAC != ((StgRec *)h)->fAD) {
        func_800322A8((u8 *)h, (u8)((StgRec *)h)->fAC, sub[0]);
    } else {
        func_80032488((StgRec *)h);
    }
    if (((StgRec *)h)->f00 & 2) {
        func_8002C8CC((u8 *)h, 0x24, 0x200, 0);
    }
}

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_80107D68", func_8010C1C8);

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

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_80107D68", func_8010C2B0);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_80107D68", func_8010C3CC);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_80107D68", func_8010C484);
