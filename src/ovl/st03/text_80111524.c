#include "common.h"
#include "mojislot.h"
#include "nearobj.h"
#include "movecheck.h"
#include "ps1ptr.h"
#include "psyq/libgte.h"
#include "stgturn.h"
#include "stgmove.h"
#include "ovl/stgrec.h"
#include "ovl/titlectl.h"
#include "objhdr.h"
#include "psyq/libc.h"
#include "scene.h"
#include "memmap.h"
#include "playerpos.h"
#include "plwork.h"
#include "ovl/stganim.h"
#include "psyq/libgpu.h"
#include "actorhelpers.h"
#include "gamehelpers.h"
void func_80103AB0(s32);
s32 func_8003648C(void *, u8 *);
void func_8010FB38(StgRec *);
void func_8010FB74(StgRec *);
void func_8010FA58(StgRec *);
void func_8001EC0C(void);
void func_8001F070(void);
void func_8010E820(StgRec *);
s16 func_8010A49C(StgRec *, s32);
void Moji_work_stop_all(void);
s32 func_80053A08(s32, s32);
extern s8 D_800C1B10;
void func_800318D8(u8 *arg0);
void func_80031988(u8 *arg0);
void func_80031824(u8 *arg0);
extern u8 D_80114350[];
extern u8 D_801144E4[];
extern u8 D_801144E8[];
extern u8 D_80114568[];
extern u8 D_8011458C[];
extern u8 D_801145E0[];
void func_801004BC(void);
s32 Sce_flag_test(u32);
extern TitleCtl D_800989F8;
extern s8 D_800C1B61[];
extern s8 D_800C1B62[];
extern u32 D_801150E4[];
extern u32 D_80115124[];
typedef s32 TitleFnR(TitleCtl *);
void func_8010089C(void);
void func_8010093C(TitleCtl *h);
void func_80100ECC(TitleCtl *h);
void func_80100F10(TitleCtl *h);
u8 *func_80031418(void);
void func_80101064(TitleCtl *h);
void func_80101114(TitleCtl *h);
void func_80101158(TitleCtl *arg0);
void func_801011AC(TitleCtl *h);
void func_801011F0(TitleCtl *h);
void func_80101234(TitleCtl *h);
void func_80101278(TitleCtl *h);
void func_801012BC(TitleCtl *arg0);
void func_801012C4(TitleCtl *h);
void func_80101308(TitleCtl *h);
void func_8010134C(TitleCtl *h);
void func_80101390(TitleCtl *h);
void func_801013D4(TitleCtl *h);
void func_80101418(TitleCtl *h);
void func_8010145C(TitleCtl *h);
void func_801014A0(TitleCtl *h);
void func_801014E4(TitleCtl *h);
void func_80101528(TitleCtl *h);
void func_8010156C(TitleCtl *h);
void func_801015B0(TitleCtl *h);
void func_801015F4(TitleCtl *h);
void func_80101638(TitleCtl *h);
void func_8010167C(TitleCtl *h);
void func_801016C0(TitleCtl *h);
s32 func_801018F8(TitleCtl *h);
extern u32 D_8011CA70[];
void func_80101B2C(void);
extern u32 D_80115370[];
void func_80101D18(StgRec *arg0);
void func_80103A88(StgHdlRec *arg0);
extern u32 D_801166A8[];
void func_80104328(StgRec *arg0);
extern u32 D_801166B4[];
void func_8010489C(StgRec *arg0);
void func_801048D8(StgHdlRec *arg0);
extern u32 D_80116790[];
void func_80104A74(StgRec *arg0);
void func_8001E6C0(s32 arg0, s32 arg1, s32 arg2);
extern s8 D_800B51B8;
extern u8 D_800B51B9;
extern s32 D_800B51BC;
extern u32 D_800BC7F0;
extern u8 D_801166C0[];
extern u8 D_80116768[];
void func_80104AD4(StgHdlRec *arg0);
void func_80104B40(StgHdlRec *arg0);
void func_80104CFC(StgHdlRec *arg0);
extern u32 D_80116860[];
void func_80104EBC(StgRec *arg0);
u8 *func_8001EAE8(u8 *arg0);
extern u8 D_80116794[];
extern u8 D_801167E8[];
extern u8 D_80116810[];
void func_80104F1C(StgHdlRec *arg0);
void func_80104FB4(StgHdlRec *arg0);
void func_800322A8(u8 *, s32, s32);
void func_80032488(void *);
void func_8002C8CC(u8 *, s32, s32, s32);
void func_8010D400(StgRec *);
extern u32 D_80116864[];
extern u16 Game_stage;
void func_80105178(StgRec *arg0);
void func_801071E0(StgRec *arg0);
extern u32 D_80116E28[];
void func_80107B84(ObjHdr *h);
void func_80107F3C(StgRec *arg0);
extern u32 D_80116E58[];
void func_80107F5C(StgRec *arg0);
extern u8 D_80116E68[][16];
s32 func_8010A44C(s32);
void func_80107F98(StgRec *arg0);
s32 func_8010A3AC(s32);
void func_80108008(StgRec *arg0);
void func_8010807C(StgRec *arg0);
void func_801080E4(StgRec *arg0);
extern u32 D_80116EA8[];
void func_80108100(StgRec *arg0);
void func_8010813C(StgRec *arg0);
extern u8 D_80116F14[][16];
extern u8 D_80116ED4[];
s32 func_8010A45C(u8);
extern u8 D_80116F34[];
void func_80108194(StgRec *arg0);
u8 func_8010A4EC(StgRec *, s32, s32);
void func_801082F8(StgRec *arg0);
void func_801083DC(StgRec *arg0);
s32 func_80031D5C(s32, s32, s32);
void func_80108404(StgRec *arg0);
void func_80108480(StgRec *arg0);
void func_801084FC(StgRec *arg0);
void func_80108560(StgRec *arg0);
void func_80108648(StgRec *arg0);
void func_80108704(StgRec *arg0);
void func_801087A8(StgRec *arg0);
extern u32 D_80116F44[];
void func_801087EC(StgRec *arg0);
void func_80108828(StgRec *arg0);
extern u8 D_80116F70[][16];
extern u8 D_80116F60[];
void func_8010885C(StgRec *arg0);
void func_80108CCC(StgRec *arg0);
void func_80108CF4(StgRec *arg0);
void func_80108D9C(StgRec *arg0);
extern u32 D_80116FA0[];
void func_80108E28(StgRec *arg0);
void func_80108E64(StgRec *arg0);
void func_80109288(StgRec *arg0);
void func_801092B0(StgRec *arg0);
void func_80109358(StgRec *arg0);
void func_801093BC(StgRec *arg0);
extern u32 D_8011700C[];
void func_8010940C(StgRec *arg0);
void func_80063BC8(s32, s32, s32, s32);
void func_80109448(StgRec *arg0);
extern u32 D_80098A58;
extern s8 D_800987B0[];
void func_80109534(StgRec *arg0);
void func_80109608(StgRec *arg0);
u8 func_801096AC(StgRec *);
void func_80109730(StgRec *arg0);
extern u32 D_8011701C[];
void func_801097F4(StgRec *arg0);
void func_80109830(StgRec *arg0);
void func_8010991C(StgRec *arg0);
void func_801099F0(StgRec *arg0);
extern u32 D_80117028[];
void func_80109AB4(StgRec *arg0);
void func_80109AF0(StgRec *arg0);
void func_80109C44(StgRec *arg0);
void func_80109C94(StgRec *arg0);
extern u32 D_80117040[];
void func_80109CF8(StgRec *arg0);
u32 func_8003A13C(void);
void func_80109E94(StgRec *arg0);
s32 Camera_move_end_scene_restore(void);
void func_80109F1C(StgRec *arg0);
void func_80109FD4(StgRec *arg0);
extern u8 D_800B51BA;
void func_8010A02C(StgRec *arg0);
extern u32 D_80117054[];
void func_8010A100(StgRec *arg0);
void func_8010A13C(StgRec *arg0);
void func_8010A224(StgRec *arg0);
void func_8010A2A4(StgRec *arg0);
extern u32 D_800B5334;
void func_8010A344(StgRec *arg0);
s32 func_8010A3AC(s32 arg0);
s32 func_8010A44C(s32 arg0);
s32 func_8010A45C(u8 arg0);
extern u8 D_80116DAC[];
s16 func_8010A49C(StgRec *arg0, s32 arg1);
extern u32 D_80117060[];
void func_8010A594(ObjHdr *h);
extern u32 D_8011706C[];
void func_80051B68(u8 *, s32, s32, u32);
void func_8010A788(StgRec *arg0);
void func_8010A8D4(StgRec *arg0);
void func_8010A8F4(StgRec *arg0);
void func_8001A008(u16 arg0, s32 arg1, s32 arg2);
void func_8001DCD0(u32 arg0);
s32 func_8004B414(u8 *rec);
extern SVECTOR D_801170A4;
extern s16 D_801170A8;
void func_8010AB8C(StgRec *arg0);
extern s32 D_801170AC;
void func_8002F9C4(u8 *arg0, u8 *arg1);
void func_800322A8(u8 *arg0, s32 arg1, s32 arg2);
s32 func_80048E6C(u8 *rec);
void func_8010B2CC(StgRec *arg0);
void func_8002C8CC(u8 *arg0, s32 arg1, s32 arg2, s32 arg3);
void func_80032488(void *rec);
void func_8010B7DC(StgRec *arg0);
s32 func_8001A050(s32, StgPos *);
void func_8010B858(StgRec *arg0);
extern u32 D_801170B8[];
void func_8010B930(ObjHdr *h);
typedef struct {
    u8 b[8];
} Bytes8; /* unaligned-capable 8-byte copy unit */
typedef void StgFnV1(StgRec *, s32);
extern u32 D_801170C4[];
void func_8010B96C(ObjHdr *h);
void func_8010C204(u8 *arg0, u8 arg1);
void func_8010C224(u8 *arg0, u8 arg1);
extern u32 D_801170CC[];
void func_8010C4C4(StgRec *arg0);
extern u32 D_801170E0[];
void func_8010C66C(ObjHdr *h);
extern u32 D_801170EC[];
void func_8010C7E8(StgRec *arg0);
void func_8010C934(StgRec *arg0);
void func_8010C954(StgRec *arg0);
s32 func_8001A050(s32 id, StgPos *pos);
void func_8010CB4C(ObjHdr *arg0);
void func_8010D020(StgRec *arg0);
void func_8010D0B4(StgRec *arg0);
extern u32 D_80117104[];
void func_8010D0F4(ObjHdr *h);
void func_8010D3C4(StgRec *arg0);
extern u32 D_80117140[];
void func_8010D968(ObjHdr *h);
extern u32 D_8011714C[];
void func_8010DAE8(StgRec *arg0);
void func_8010DC34(StgRec *arg0);
void func_8010DC54(StgRec *arg0);
void func_8010DC74(StgRec *arg0);
void func_8010E6C8(StgRec *arg0);
void func_8010E800(StgRec *arg0);
void func_8010E8FC(StgRec *arg0);
void func_8010EC34(StgRec *arg0);
void func_8010F238(StgRec *arg0);
void func_8010FAE4(StgRec *arg0);
void func_8010FB18(StgRec *arg0);
extern u32 D_801171D8[];
void func_8010FB38(StgRec *arg0);
void func_8010FCBC(ObjHdr *h);
void func_80110128(StgRec *arg0);
void func_8011027C(StgRec *arg0);
extern u32 D_80117260[];
void func_801106B8(StgRec *arg0);
void func_80110768(StgRec *arg0);
extern u32 D_8011734C[];
void func_80110BEC(ObjHdr *h);
void func_80111050(u8 *arg0);
void func_8001D648(u32);
void func_801111A4(StgRec *);
extern u8 D_80117380[];
s32 func_800302E4(u8 *, u8 *);

/* Switch on the byte at +0xEC (sub[0x20] of the sub-record at +0xCC); the other sub bytes are +0xED (sub[0x21]), +0xEE (sub[0x22], flag masks) and +0xEF (sub[0x23]).
 * Case 2: state 0, once D_80098A58 has no 0x08000000: func_80053A08(0, 0x17), f44 = 0, state++. State 1, when mask 0x01 of the +0xEE byte is clear and mask 0x08000000 of D_80098A58 is clear:
 * state = 2, func_8001D648(0x140006). State 2: func_80053A08(0, 0x16), state++. State 3, once mask 0x08000000 of D_80098A58 is clear: f09 = 0, func_8001A050(0x17C, pos), f44 = 0,
 * func_801111A4(rec), state = 0.
 * Cases 5, 7 and 10 test masks 0x02, 0x04 and 0x08 of the +0xEE byte: clear -> state++; set -> func_8001A050(0x17D, pos) once (the +0xEF byte becomes 1) and f44 = 0.
 * When state is then non-zero: f09 = 0, func_8001A050(0x17C, pos) if f44 is 0, the +0xEF byte = 0, func_801111A4(rec), state = 0; case 10 also calls func_8001D648(0x140009).
 * Case 12: state 0: func_8001A050(0x17D, pos) once, then once mask 0x08000000 of D_80098A58 is clear state++, func_80053A08(0, 0x18), the words at +0xDC and +0xE0 = func_800302E4 of two
 * entries of D_80117380 (index byte +0xEC, 8 bytes each, the second 0x10 further), f44 = 0. State 1: once that mask is clear f09 = 4, func_8001A050(0x17B, pos), state++.
 * In other states the +0xED byte counts down; at 0: f09 = 1, f4C = 0xF, func_8001A050(0x17E, pos), state = 0.
 * Case 13: while f44 is positive func_8002FEA4(rec, f44, 0, 0) and f44 -= f4C; else f03 = 1, f44 = 0, f08 = 0, f09 = 0, state = 0, D_800C1B89 = 0xC, D_800C1B8A = 0.
 * Other values: f09 = 0, func_801111A4(rec). */
void func_80111524(StgRec *obj) {
    u8 *sub = (u8 *)obj + 0xCC; /* PS1-layout */
    u8 st; /* matching form: u8 like the original's byte state; an s32 local changes 35 listing lines and shrinks the function from 1036 to 1032 bytes */

    switch (*((u8 *)obj + 0xEC) /* PS1-layout */) {
    case 2:
        st = obj->state;
        if (st == 0) {
            if (!(D_80098A58 & 0x08000000)) {
                func_80053A08(0, 0x17);
                obj->f44 = 0;
                obj->state = obj->state + 1;
            }
        } else if (st == 1) {
            if (!(sub[0x22] & 1) && !(D_80098A58 & 0x08000000)) { /* PS1-layout */
                obj->state = st + 1;
                func_8001D648(0x140006);
            }
        } else if (st == 2) {
            func_80053A08(0, 0x16);
            obj->state = obj->state + 1;
        } else if (st == 3) {
            if (!(D_80098A58 & 0x08000000)) {
                obj->f09 = 0;
                func_8001A050(0x17C, &obj->pos);
                obj->f44 = 0;
                func_801111A4(obj);
                obj->state = 0;
            }
        }
        break;
    case 5: /* matching form: cases 5 and 7 keep separate bodies; sharing one body with a mode-selected mask changes 45 listing lines and shrinks the function from 1036 to 1020 bytes */
        if (!(sub[0x22] & 2)) { /* PS1-layout */
            obj->state = obj->state + 1;
        } else {
            if (sub[0x23] == 0) { /* PS1-layout */
                func_8001A050(0x17D, &obj->pos);
                sub[0x23] = 1; /* PS1-layout */
            }
            obj->f44 = 0;
        }
        if (obj->state != 0) {
            obj->f09 = 0;
            if (obj->f44 == 0) {
                func_8001A050(0x17C, &obj->pos);
            }
            sub[0x23] = 0; /* PS1-layout */
            func_801111A4(obj);
            obj->state = 0;
        }
        break;
    case 7:
        if (!(sub[0x22] & 4)) { /* PS1-layout */
            obj->state = obj->state + 1;
        } else {
            if (sub[0x23] == 0) { /* PS1-layout */
                func_8001A050(0x17D, &obj->pos);
                sub[0x23] = 1; /* PS1-layout */
            }
            obj->f44 = 0;
        }
        if (obj->state != 0) {
            obj->f09 = 0;
            if (obj->f44 == 0) {
                func_8001A050(0x17C, &obj->pos);
            }
            sub[0x23] = 0; /* PS1-layout */
            func_801111A4(obj);
            obj->state = 0;
        }
        break;
    case 10:
        if (!(sub[0x22] & 8)) { /* PS1-layout */
            obj->state = obj->state + 1;
        } else {
            if (sub[0x23] == 0) { /* PS1-layout */
                func_8001A050(0x17D, &obj->pos);
                sub[0x23] = 1; /* PS1-layout */
            }
            obj->f44 = 0;
        }
        if (obj->state != 0) {
            obj->f09 = 0;
            if (obj->f44 == 0) {
                func_8001A050(0x17C, &obj->pos);
            }
            sub[0x23] = 0; /* PS1-layout */
            func_801111A4(obj);
            obj->state = 0;
            func_8001D648(0x140009);
        }
        break;
    case 12:
        if (obj->state == 0) {
            if (sub[0x23] == 0) { /* PS1-layout */
                func_8001A050(0x17D, &obj->pos);
                sub[0x23] = 1; /* PS1-layout */
            }
            if (!(D_80098A58 & 0x08000000)) {
                s32 dist;
                obj->state = obj->state + 1;
                func_80053A08(0, 0x18);
                dist = func_800302E4(D_80117380 + sub[0x20] /* PS1-layout */ * 8, D_80117380 + 0x10 + sub[0x20] * 8); /* PS1-layout */
                *(s32 *)(sub + 0x10) = dist; /* PS1-layout */
                *(s32 *)(sub + 0x14) = dist; /* PS1-layout */
                obj->f44 = 0;
            }
        } else if (obj->state == 1) {
            if (!(D_80098A58 & 0x08000000)) {
                obj->f09 = 4;
                func_8001A050(0x17B, &obj->pos);
                obj->state = obj->state + 1;
            }
        } else {
            if (*(s8 *)(sub + 0x21) != 0) { /* PS1-layout */
                *(s8 *)(sub + 0x21) = *(s8 *)(sub + 0x21) - 1; /* PS1-layout */
            } else {
                obj->f09 = 1;
                obj->f4C = 0xF;
                func_8001A050(0x17E, &obj->pos);
                obj->state = 0;
            }
        }
        break;
    case 13:
        if (obj->f44 > 0) {
            func_8002FEA4((u8 *)obj, obj->f44, 0, 0);
            obj->f44 = (u16)obj->f44 - (u16)obj->f4C;
        } else {
            obj->f03 = 1;
            obj->f44 = 0;
            obj->f08 = 0;
            obj->f09 = 0;
            obj->state = 0;
            D_800C1B89[0] = 0xC;
            D_800C1B8A[0] = 0;
        }
        break;
    default:
        obj->f09 = 0;
        func_801111A4(obj);
        break;
    }
}

void func_80111A50(StgMove *arg0);
extern u8 D_80117390[];
/* When f44 differs from 0x140 it grows by f4C; f56 shrinks by 10 down to 0x800. func_8002FFC4(pos, the fixed-point words at +0x1C, f56 + 0x800, f44, 0, 0), func_80111A50(rec).
 * The word at +0xDC = func_800302E4(pos, D_80117390 + byte(+0xEC) * 8); when it is below 0x25D: the distance from pos to the previous 8-byte entry is stored at +0xDC and +0xE0,
 * f09 = 3, the byte at +0xED = 0x3C, the halfword at +0xEA = 0x400, f44 = 0. */
void func_80111930(StgRec *r) {
    u8 *sub;
    s32 v;

    sub = (u8 *)r + 0xCC /* PS1-layout */;
    if (r->f44 != 0x140) {
        r->f44 = r->f44 + (u16)r->f4C;
    }
    if (r->f56 != 0x800) {
        r->f56 = r->f56 - 10;
        if (r->f56 < 0x800) {
            r->f56 = 0x800;
        }
    }
    func_8002FFC4((s16 *)&r->pos, (s32 *)((u8 *)r + 0x1C) /* PS1-layout: three fixed-point words */, r->f56 + 0x800, r->f44, 0, 0);
    func_80111A50((StgMove *)r);
    v = func_800302E4((u8 *)&r->pos, D_80117390 + sub[0x20] * 8);
    *(s32 *)(sub + 0x10) /* PS1-layout */ = v;
    if (v < 0x25D) {
        v = func_800302E4((u8 *)&r->pos, D_80117390 + sub[0x20] * 8 - 8);
        *(s32 *)(sub + 0x10) /* PS1-layout */ = v;
        *(s32 *)(sub + 0x14) /* PS1-layout */ = v;
        r->f09 = 3;
        sub[0x21] = 0x3C;
        *(s16 *)(sub + 0x1E) /* PS1-layout */ = 0x400;
        r->f44 = 0;
    }
}

void func_80037738(s32 a, s32 b);
/* When func_80049C24(rec) returns non-zero: func_80037BB4(rec), func_80037738(that value, 0x8000), func_8001DA8C(0x30), func_8001DA8C(0x31C), func_8001A050(0x17F, pos). */
void func_80111A50(StgMove *arg0) {
    s32 temp_v0;

    s32 func_8001A050(s32 id, StgPos *pos);

    temp_v0 = func_80049C24((u8 *)arg0);
    if (temp_v0 != 0) {
        func_80037BB4(PS1_A(arg0)); /* the original passes the record where the definition takes a hit word (its result is dropped) */
        func_80037738(temp_v0, 0x8000);
        func_8001DA8C(0x30U);
        func_8001DA8C(0x31CU);
        func_8001A050(0x17F, &arg0->pos);
    }
}

/* For each of the four words at +0xCC, +0xD0, +0xD4, +0xD8 (each followed to a byte record on the PS1): when byte 2 of that record is not 0x33, the matching mask
 * (0x1, 0x2, 0x4, 0x8) of the byte at +0xEE is cleared. */
void func_80111ABC(StgRec *arg0) {
    if (PS1_P(u8, *(u32 *)((u8 *)arg0 + 0xCC))[2] != 0x33) { /* PS1-layout */
        *((u8 *)arg0 + 0xEE) &= 0xFE; /* PS1-layout */
    }
    if (PS1_P(u8, *(u32 *)((u8 *)arg0 + 0xD0))[2] != 0x33) { /* PS1-layout */
        *((u8 *)arg0 + 0xEE) &= 0xFD; /* PS1-layout */
    }
    if (PS1_P(u8, *(u32 *)((u8 *)arg0 + 0xD4))[2] != 0x33) { /* PS1-layout */
        *((u8 *)arg0 + 0xEE) &= 0xFB; /* PS1-layout */
    }
    if (PS1_P(u8, *(u32 *)((u8 *)arg0 + 0xD8))[2] != 0x33) { /* PS1-layout */
        *((u8 *)arg0 + 0xEE) &= 0xF7; /* PS1-layout */
    }
}

extern u32 D_80117378[];

/* Per-frame update: copies the 8 bytes at +0x14 to +0x2C, fix to fix2, f28 to f40 and the 8 bytes at +0x54 to +0x5C, calls the handler D_80117378[f08] with the record,
 * then RotMatrixYXZ of the rotation at +0x54 into the matrix at +0x8C scaled by 0x200 on each axis, copies the 8 bytes at +0x14 to +0xAC; when mask 0x01 of f00 is set calls
 * func_80051B68(rec, 1, -1, 0x20000008), when mask 0x02 is set func_8002C8CC(rec, 0x104, 0x200, 1). */
void func_80111B64(StgFx *arg0) {
    VECTOR scale;
    MATRIX *temp_s0;
    s32 temp_a1;
    s32 fx;
    s32 fy;
    s32 fz;

    *(Bytes8 *)((u8 *)arg0 + 0x2C) = *(Bytes8 *)((u8 *)arg0 + 0x14); /* PS1-layout */
    fx = ((StgMove *)arg0)->fix.x;
    fy = ((StgMove *)arg0)->fix.y;
    fz = ((StgMove *)arg0)->fix.z;
    temp_a1 = ((StgRec *)arg0)->f28;
    ((StgMove *)arg0)->fix2.x = fx;
    ((StgMove *)arg0)->fix2.y = fy;
    ((StgMove *)arg0)->fix2.z = fz;
    ((StgRec *)arg0)->f40 = temp_a1;
    *(Bytes8 *)((u8 *)arg0 + 0x5C) = *(Bytes8 *)((u8 *)arg0 + 0x54); /* PS1-layout */
    PS1_FN(StgFn, D_80117378[((StgRec *)arg0)->f08])((StgRec *)arg0);
    temp_s0 = (MATRIX *)((u8 *)arg0 + 0x8C); /* PS1-layout */
    RotMatrixYXZ((SVECTOR *)((u8 *)arg0 + 0x54), temp_s0); /* PS1-layout */
    scale.vx = 0x200;
    scale.vy = 0x200;
    scale.vz = 0x200;
    ScaleMatrix(temp_s0, &scale);
    *(Bytes8 *)((u8 *)arg0 + 0xAC) = *(Bytes8 *)((u8 *)arg0 + 0x14); /* PS1-layout */
    if (((StgRec *)arg0)->f00 & 1) {
        func_80051B68((u8 *)arg0, 1, -1, 0x20000008U);
    }
    if (((StgRec *)arg0)->f00 & 2) {
        func_8002C8CC((u8 *)arg0, 0x104, 0x200, 1);
    }
}

extern u8 D_801173FC[];
extern u8 D_80117408[];

/* Set-up: copies pos to +0xAC, clears f54, f58, the words at +0x44, +0x48, +0x64, +0x74 and f70, f00 |= 6, func_8002F9C4(rec, NULL), f78 = PS1_A(D_801173FC),
 * f10 = PS1_A(D_80117408), f08 = 3 when f0D is non-zero, else 1, state = 0, fB4 = 0x808080. */
void func_80111CAC(StgRec *r) {
    *(StgPos *)((u8 *)r + 0xAC) = r->pos; /* PS1-layout */
    r->f54 = 0;
    r->f58 = 0;
    /* Required for matching: the two speed word stores (four assignments to f44/f46/f48/f4A change eight listing lines and grow the function from 184 to 192 bytes). */
    *(u32 *)((u8 *)r + 0x44) = 0; /* PS1-layout */
    *(u32 *)((u8 *)r + 0x48) = 0; /* PS1-layout */
    *(u32 *)((u8 *)r + 0x64) = 0; /* PS1-layout */
    r->f70 = 0;
    *(u32 *)((u8 *)r + 0x74) = 0; /* PS1-layout */
    r->f00 |= 6;
    func_8002F9C4((u8 *)r, NULL);
    r->f78 = (s32)PS1_A(D_801173FC);
    r->f10 = (s32)PS1_A(D_80117408);
    if (r->f0D != 0) {
        r->f08 = 3;
    } else {
        r->f08 = 1;
    }
    r->state = 0;
    r->fB4 = 0x808080;
}

extern s16 D_800B5206[];
extern s8 D_800C1B91;
/* Stg_facing_check: handler of a stage record (obj) that is the player's current selection (D_800B5334 holds its address), reached through the overlay's handler
 * table. In stage 0x1B (Game_stage[0]): while the state byte is 0 and obj is the selection, the selection is cleared and, if the player's heading D_800B5206 is
 * within 0x180 of obj's heading f56 (the difference plus 0x180 below 0x300, modulo 0x1000) and D_80098A58 does not have mask 0x08000000 set, func_80063BC8 is called for
 * the player record (0, 0, 0xD2) and the state becomes 1. When the state is nonzero (whether or not obj is still the selection) and mask 0x08000000 of D_80098A58 is clear, the low byte of D_80098A58: 0 sets D_800C1B91 = 1 and state 0;
 * 1 just sets state 0 (no other value changes anything). In every other stage: if obj is the selection, the selection is cleared and the same heading test sets D_800C1B91 = 1. What
 * D_800B5334, D_80098A58 mask 0x08000000 and D_800C1B91 stand for is not known. */
void Stg_facing_check(StgRec *obj) {
    /* codegen: the heading is read through a plain halfword view (not the struct member), so it is loaded after the store to D_800B5334 as in the original */
    s32 flags_lo;

    if (*(s8 *)&Game_stage == 0x1B) {
        if (obj->state == 0) {
            if (D_800B5334 == PS1_A(obj)) {
                D_800B5334 = 0;
                if (((((((u16)D_800B5206[0] & 0xFFF) - (*(u16 *)((u8 *)obj + 0x56) & 0xFFF)) + 0x180) & 0xFFF) < 0x300) && !(D_80098A58 & 0x08000000)) { /* PS1-layout */
                    func_80063BC8((s32)PS1_A(D_800B51B0), 0, 0, 0xD2);
                    obj->state = 1;
                }
            }
        } else {
            if (!(D_80098A58 & 0x08000000)) {
                /* the mask is needed: without `& 0xFF` the function differs (1 differing line) */
                flags_lo = D_80098A58 & 0xFF;
                if (flags_lo == 0) {
                    D_800C1B91 = 1;
                    obj->state = 0;
                    return;
                }
                if (flags_lo == 1) {
                    obj->state = 0;
                    return;
                }
            }
        }
    } else if (D_800B5334 == PS1_A(obj)) {
        D_800B5334 = 0;
        if ((((((u16)D_800B5206[0] & 0xFFF) - (*(u16 *)((u8 *)obj + 0x56) & 0xFFF)) + 0x180) & 0xFFF) < 0x300) { /* PS1-layout */
            D_800C1B91 = 1;
        }
    }
}

/* With pl = the player record. State 0: state++, the words at +0x44 and +0x48 = 0, falls into state 1. State 1: when pl->f184 is this record's PS1 address,
 * func_80063BC8(pos address, 0, 0, f0C) and state++; returns. State 2: when D_800987B0[0] is 0, state = 1. */
void func_80111EBC(StgRec *arg0) {
    PL_WORK *pl = (PL_WORK *)D_800B51B0;
    u8 temp_a0 = arg0->state;
    s32 temp_v1 = temp_a0 & 0xFF;

    switch (temp_v1) {
    case 0:
        arg0->state = (u8)(temp_a0 + 1);
        *(u32 *)((u8 *)arg0 + 0x44) = 0; /* PS1-layout */
        *(u32 *)((u8 *)arg0 + 0x48) = 0; /* PS1-layout */
        /* fallthrough */
    case 1:
        if (pl->f184 == PS1_A(arg0)) {
            func_80063BC8((s32)PS1_A(&arg0->pos), 0, 0, arg0->f0C);
            arg0->state = arg0->state + 1;
        }
        return;
    case 2:
        if (D_800987B0[0] == 0) {
            arg0->state = 1;
        }
        break;
    }
}

/* Hands the record `rec` back to the 32-slot actor pool at D_8009CF88 (0x10C bytes a slot): one call of func_800318D8, which marks its slot for deferred release (a pending bit, masked by the in-use word) and clears its first byte; func_80031AA4 frees the slot later. */
void func_80111F78(StgRec *rec) {
    func_800318D8((u8 *)rec);
}

typedef struct {
    s32 a, b, c, d;
} Quad4;
extern u32 D_80117414[];

/* Sets up a stage object as it is spawned: copies its position (+0x14) to +0x2C, the 16 bytes at +0x1C to +0x34 and the angles at +0x54 to +0x5C, draws a random halfword
 * into +0xBE, runs the object's first handler (D_80117414 indexed by the step byte f08), builds the matrix at +0x8C from the angles with a scale of 0x200 and, with mask 0x01 of
 * f00 set, queues a collision test of kind 1 against the object with the offset index -1 (func_80051B68; the PC build gives it the value 0, PC_HOOK(hit_queue)). */
void func_80111F98(ObjHdr *obj) {
    u8 *r = (u8 *)obj;
    s32 scale[3];

    *(Bytes8 *)(r + 0x2C) = *(Bytes8 *)(r + 0x14); /* PS1-layout */
    *(Quad4 *)(r + 0x34) = *(Quad4 *)(r + 0x1C); /* PS1-layout */
    *(Bytes8 *)(r + 0x5C) = *(Bytes8 *)(r + 0x54); /* PS1-layout */
    *(s16 *)(r + 0xBE) = rand(); /* PS1-layout */
    PS1_FN(StgFn, D_80117414[((StgRec *)obj)->f08])((StgRec *)obj);
    RotMatrixYXZ((SVECTOR *)(r + 0x54) /* PS1-layout */, (MATRIX *)(r + 0x8C)); /* PS1-layout */
    scale[0] = 0x200;
    scale[1] = 0x200;
    scale[2] = 0x200;
    ScaleMatrix((MATRIX *)(r + 0x8C), (VECTOR *)scale); /* PS1-layout */
    if (((StgRec *)obj)->f00 & 1) {
#ifdef VERSION_PC
        PC_HOOK(hit_queue, r, 1, -1);
#else
        ((void (*)())func_80051B68)(r, 1, -1); /* the original sets no fourth argument: a3 is stale (the handler's or rand's leftover), and kind 1 reads it as the hit's value (+0x188 of the target) */
#endif
    }
}

extern u8 D_80117424[];
extern u8 D_80117430[];
void func_80112190(StgRec *arg0);

/* Sets up a stage object as it is spawned (the twin of func_80110D70): the position (+0x14) is copied to +0xAC, the angles, speeds and offsets are cleared, f00 gets
 * mask 0x06, the matrix at +0x8C is built from the angles with a scale of 0x200, and the tables D_80117424 (+0x78) and D_80117430 (+0x10) are set, with step 1,
 * the colour 0x808080, before the object runs func_80112190 once. */
void func_80112098(StgRec *obj) {
    s32 scale[3];

    *(Bytes8 *)((u8 *)obj + 0xAC) = *(Bytes8 *)((u8 *)obj + 0x14); /* PS1-layout */
    obj->f54 = 0;
    obj->f58 = 0;
    *(u32 *)((u8 *)obj + 0x44) = 0; /* PS1-layout */
    *(u32 *)((u8 *)obj + 0x48) = 0; /* PS1-layout */
    *(u32 *)((u8 *)obj + 0x64) = 0; /* PS1-layout */
    *(u32 *)((u8 *)obj + 0x70) = 0; /* PS1-layout */
    *(u32 *)((u8 *)obj + 0x74) = 0; /* PS1-layout */
    obj->f00 |= 6;
    func_8002F9C4((u8 *)obj, 0);
    *(u16 *)&obj->fBC = 0;
    *(u32 *)((u8 *)obj + 0xC0) = 0; /* PS1-layout */
    RotMatrixYXZ((SVECTOR *)((u8 *)obj + 0x54) /* PS1-layout */, (MATRIX *)((u8 *)obj + 0x8C)); /* PS1-layout */
    scale[0] = 0x200;
    scale[1] = 0x200;
    scale[2] = 0x200;
    ScaleMatrix((MATRIX *)((u8 *)obj + 0x8C), (VECTOR *)scale); /* PS1-layout */
    obj->f6E = 0x400;
    obj->f78 = (s32)PS1_A(D_80117424);
    obj->f10 = (s32)PS1_A(D_80117430);
    obj->f08 = 1;
    obj->f09 = 0;
    *(u16 *)((u8 *)obj + 0xA) = 0; /* PS1-layout */
    obj->fB4 = 0x808080;
    func_80112190(obj);
}

extern u32 D_80117420[];

/* Calls the handler D_80117420[f09] with the record, copies the 8 bytes at +0x14 to +0xAC; when mask 0x01 of the halfword at fBC is set, f09 = 0, the state halfword = 0 and that bit is cleared. */
void func_80112190(StgRec *arg0) {
    PS1_FN(StgFn, D_80117420[arg0->f09])(arg0);
    *(Bytes8 *)((u8 *)arg0 + 0xAC) = *(Bytes8 *)((u8 *)arg0 + 0x14);
    if (*(u16 *)&arg0->fBC & 1) {
        arg0->f09 = 0;
        *(u16 *)&arg0->state = 0;
        *(u16 *)&arg0->fBC = *(u16 *)&arg0->fBC & 0xFFFE;
    }
}

/* Hands the record `rec` back to the 32-slot actor pool at D_8009CF88 (0x10C bytes a slot): one call of func_800318D8, which marks its slot for deferred release (a pending bit, masked by the in-use word) and clears its first byte; func_80031AA4 frees the slot later. */
void func_80112220(StgRec *rec) {
    func_800318D8((u8 *)rec);
}

/* The three-state handler of an object that binds the player (the twin of func_80111EBC, which starts the same way): state 0 clears the halfword at +0xC0 and the words +0x44 and
 * +0x48 and falls into 1; 1 waits until the player is bound to this object (Player_work +0x184), then calls func_80063BC8 on its position with its f0C and moves to 2;
 * 2 goes back to 1 once D_800987B0 is zero. */
void func_80112240(StgRec *obj) {
    PL_WORK *pl = (PL_WORK *)D_800B51B0;
    u8 state = obj->state; /* u8: a u32 or s32 loses the sign-less compare tree (192 B -> 180 B or 196 B) */

    switch (state) {
    case 0:
        obj->state = state + 1;
        *(u16 *)((u8 *)obj + 0xC0) = 0; /* PS1-layout */
        *(u32 *)((u8 *)obj + 0x44) = 0; /* PS1-layout */
        *(u32 *)((u8 *)obj + 0x48) = 0; /* PS1-layout */
        /* fallthrough */
    case 1:
        if (pl->f184 == PS1_A(obj)) {
            func_80063BC8((s32)PS1_A(&obj->pos), 0, 0, obj->f0C);
            obj->state = obj->state + 1;
        }
        return;
    case 2:
        if (D_800987B0[0] == 0) {
            obj->state = state - 1;
        }
        break;
    }
}

/* Returns whether func_8003648C(arg0 + 0xCC, arg0) is non-zero. */
s32 func_80112300(u8 *arg0) {
    /* PS1-layout: a sub-record at +0xCC of an unidentified record */
    return func_8003648C(arg0 + 0xCC, arg0) != 0;
}

/* Returns whether func_8003648C(arg0 + 0xCC, arg0) is zero. */
s32 func_80112324(u8 *arg0) {
    /* PS1-layout: a sub-record at +0xCC of an unidentified record */
    return func_8003648C(arg0 + 0xCC, arg0) == 0;
}

extern u8 D_8011743C[];
void func_80036478(u8 *, u8, u32);
/* Set-up: f00 |= 6, func_8002F9C4(rec, 0), f78 = PS1_A(D_8011743C), f74 = 1, f0C = f44 = 0, f56 = rand() & 0xFFF, fB4 = 0x808080, fE4 = 0x02000000,
 * func_80036478(rec + 0xCC, 1, -0x60), fEC = fE8 = 0, fDC = rand() & 0xFFF. h = func_80048E6C(rec) is stored in fDE; when pos.y is more than h - 0x82 (below it on
 * screen), pos.y = h - 0x82 and fE0 = 0x82, else fE0 = pos.y - h. The halfword at +0xE2 = -0x82, f08++. */
void func_80112348(StgRec *r) {
    s32 h;
    s32 y;
    s32 t;
    s32 d;
    s32 lim;
    u8 *sub;
    /* unused frame slot shared with the sibling functions func_801065F8, func_80111524 (in this unit): the same 40 B frame, registers saved at sp+24/28/32, unused local area sp+16..23, sp+36..39 */
    s32 pad[2];

    r->f00 |= 6;
    func_8002F9C4((u8 *)r, 0);
    r->f78 = PS1_A(D_8011743C);
    r->f74 = 1;
    r->f0C = 0;
    r->f44 = 0;
    r->f56 = rand() & 0xFFF;
    sub = (u8 *)r + 0xCC; /* PS1-layout: the sub-record starts at +0xCC */
    r->fB4 = 0x808080;
    r->fE4 = 0x02000000;
    func_80036478(sub, 1, -0x60);
    r->fEC = 0;
    r->fE8 = 0;
    r->fDC = rand() & 0xFFF;
    h = func_80048E6C((u8 *)r);
    lim = (s16)h - 0x82;
    y = r->pos.y;
    t = y;
    r->fDE = h;
    if (lim < y) {
        /* The two arms are identical on purpose: the split makes the compiler copy the y value into its own register. */
        if (t) {
            r->pos.y = h - 0x82;
            d = 0x82;
        } else {
            r->pos.y = h - 0x82;
            d = 0x82;
        }
    } else {
        d = t - h;
    }
    r->fE0 = d;
    /* PS1-layout: halfword 0x16 of the sub-record at +0xCC */
    ((s16 *)(sub + 0x16))[0] = -0x82;
    r->f08++;
}

s32 func_80112300(u8 *arg0);
/*
 * A stage object's per-frame step (st0e; the same code as the copies in the other stages): the phase fDC advances by 0x22 and, with the sine of it, sets f20 (the y
 * word, from fDE + fE0); f44 counts down by 5 to 0; func_8002FFC4 moves the object and, while func_8004B414 reports no hit, the height func_80048E6C returns pulls
 * the sub-record's halfword +0x12 toward it by at most 0xA per frame, and func_80030150 rounds the position.
 * The same function as st0e's func_80106F9C (identical asm: tools/families.py).
 * The same function as st05's func_801245DC (identical asm: tools/families.py). */
void func_80112448(StgRec *r) {
    u8 *sub = (u8 *)r + 0xCC; /* PS1-layout: the sub-record starts at +0xCC */
    u16 h; /* u16 needed: s32 / u32 differ by 6 lines */
    s16 d; /* s16 needed: s32 differs by 12 lines, 432 -> 420 B */

    if (func_80112300((u8 *)r) != 0) {
        r->f09 = 1;
        r->f46 = 0;
        r->f66 = r->f56;
    }
    r->fDC += 0x22;
    r->f20 = ((u32)(r->fDE + r->fE0) << 16) + (u32)(rsin(r->fDC) * 0x190);
    r->f56 = (r->f56 + 0x14) & 0xFFF;
    r->f44 -= 5;
    if (r->f44 < 0) {
        r->f44 = 0;
    }
    func_8002FFC4((s16 *)&((StgMove *)r)->pos, (s32 *)&((StgMove *)r)->fix, r->f66, r->f44, 0, 0);
    if (func_8004B414((u8 *)r) == 0) {
        h = func_80048E6C((u8 *)r);
        d = h - r->fDE;
        if (d >= 0 ? d >= 0xB : -d >= 0xB) {
            if ((s32)((u32)(s32)d << 16) >= 0) {
                ((s16 *)sub)[9] += 0xA;
            } else {
                ((s16 *)sub)[9] -= 0xA;
            }
        } else {
            ((s16 *)sub)[9] = h;
        }
        r->f20 = ((u32)(((s16 *)sub)[9] + ((s16 *)sub)[10]) << 16) + (u32)(rsin(((s16 *)sub)[8]) * 0x190);
        func_80030150((s32 *)&((StgMove *)r)->fix, (s16 *)&((StgMove *)r)->pos);
    }
}

s32 func_8004AE88(u16 *angle, s32 flags);
extern s32 D_800B51D0;
#ifdef NON_MATCHING
void func_801125F8(StgRec *r) {
    u8 *sub = (u8 *)r + 0xCC; /* PS1-layout: the sub-record starts at +0xCC */
    u16 h;
    s16 d;
    s32 hit;
    s32 step;

    if (func_80112324((u8 *)r) != 0) {
        r->f09 = 0;
    }
    r->fDC += 0x22;
    r->f20 = (u32)(r->fDE + r->fE0) << 16;
    step = ((s32)((u32)D_800B51D0 - r->f20) >= 0) ? 5 : -5;
    r->f46 = (u16)r->f46 + step;
    if (r->f46 >= 0 ? r->f46 > 0xA0 : -r->f46 > 0xA0) {
        r->f46 = (r->f46 > 0) ? 0xA0 : -0xA0;
    }
    ((s16 *)sub)[10] += r->f46 >> 4;
    if (((s16 *)sub)[11] < ((s16 *)sub)[10]) {
        ((s16 *)sub)[10] = ((s16 *)sub)[11];
        r->f46 = 0;
    }
    r->f20 = ((u32)(((s16 *)sub)[9] + ((s16 *)sub)[10]) << 16);
    r->f20 += (u32)(rsin(((s16 *)sub)[8]) * 0x190);
    r->f56 = (r->f56 + 0x14) & 0xFFF;
    r->f66 = (r->f66 + func_80031BEC((SVECTOR *)&r->pos, (SVECTOR *)&((PL_WORK *)D_800B51B0)->pos, r->f66, 0x20)) & 0xFFF;
    r->f44 += 5;
    if (r->f44 > 0xA0) {
        r->f44 = 0xA0;
    }
    func_8002FFC4((s16 *)&((StgMove *)r)->pos, (s32 *)&((StgMove *)r)->fix, r->f66, r->f44, 0, 0);
    hit = func_8004B414((u8 *)r);
    if (hit == 0) {
        h = func_80048E6C((u8 *)r);
        d = h - ((s16 *)sub)[9];
        if ((s16)h != ((s16 *)sub)[9]) {
            if (d >= 0 ? d >= 0xB : -d >= 0xB) {
                if (d >= 0) {
                    ((s16 *)sub)[9] += 0xA;
                } else {
                    ((s16 *)sub)[9] -= 0xA;
                }
            } else {
                ((s16 *)sub)[9] = h;
            }
            r->f20 = ((u32)(((s16 *)sub)[9] + ((s16 *)sub)[10]) << 16);
            r->f20 += (u32)(rsin(((s16 *)sub)[8]) * 0x190);
            func_80030150((s32 *)&((StgMove *)r)->fix, (s16 *)&((StgMove *)r)->pos);
        }
    } else {
        func_8004AE88((u16 *)&r->f66, hit);
    }
}
#else
INCLUDE_ASM("asm/us/ovl/st03/nonmatchings/text_80111524", func_801125F8);
#endif

void func_80047148(void *rec, void *pos);
u8 *func_80031618(void);

/* Per-frame step of a thrown/flying stage record (r): while f0C is 1 it spins (f54, f56 += 0x190) and advances its fixed-point position along heading
 * f66 at speed 0x200 (func_8002FFC4). The word fE4 counts up by 0x330000; once it passes 0x2FFFFFF an effect record of kind 5 (f2 0x80, f3 0x42) is
 * spawned at r's position, r's mode f08 becomes 2 and func_80047148 is told of r and its position. func_8004B414 runs on r every frame. */
void func_801128FC(StgRec *r) {
    StgFx *fx;
    s32 timer;

    if (r->f0C == 1) {
        r->f56 = r->f56 + 0x190;
        r->f54 = r->f54 + 0x190;
        func_8002FFC4((s16 *)&r->pos, (s32 *)((u8 *)r + 0x1C) /* PS1-layout: three fixed-point words */, r->f66, 0x200, 0, 0);
    }
    timer = r->fE4 + 0x330000;
    r->fE4 = timer;
    if (timer > 0x2FFFFFF) {
        fx = (StgFx *)func_80031618();
        if (fx != NULL) {
            fx->kind = 5;
            fx->f2 = 0x80;
            fx->f3 = 0x42;
            fx->f38 = r->pos;
        }
        r->f08 = 2;
        func_80047148(r, &r->pos);
    }
    func_8004B414((u8 *)r);
}

s32 func_8001E83C(s32, s32, s32, s32);
extern u32 D_80117448[];

/* When fE8 is non-zero: with mask 0x20000000, f0C = 1, f09 = 2, f66 = func_8001E83C(0, 0, fF0, fF4); with mask 0x02000000, f09 = 2; with mask 0x08000000 and any of the
 * low 24 bits, f09 = 2. Then calls the handler D_80117448[f09], func_800341BC(pos, 0x20, 0, 0x8000, f01, rec + 0xE8, 0x04080000, 0x800000, 0) and clears the word at +0xE8. */
void func_801129E8(StgRec *arg0) {
    u8 *sub;
    u32 flags;

    flags = arg0->fE8;
    sub = (u8 *)arg0 + 0xCC; /* PS1-layout */
    if (flags != 0) {
        if (flags & 0x20000000) {
            arg0->f0C = 1;
            arg0->f09 = 2;
            arg0->f66 = func_8001E83C(0, 0, (s16)arg0->fF0, (s16)arg0->fF4);
        }
        if (arg0->fE8 & 0x02000000) {
            arg0->f09 = 2;
        }
        flags = arg0->fE8;
        if ((flags & 0x08000000) && (flags & 0x00FFFFFF)) { /* the low 24 bits: a step count, not an OT link */
            arg0->f09 = 2;
        }
    }
    PS1_FN(StgFn, D_80117448[arg0->f09])(arg0);
    func_800341BC((u8 *)&arg0->pos, 0x20, 0, 0x8000, arg0->f01, sub + 0x1C, 0x04080000, 0x800000, 0); /* PS1-layout */
    *(u32 *)(sub + 0x1C) = 0; /* PS1-layout */
}

/* Hands the record `rec` back to the 32-slot actor pool at D_8009CF88 (0x10C bytes a slot): one call of func_800318D8, which marks its slot for deferred release (a pending bit, masked by the in-use word) and clears its first byte; func_80031AA4 frees the slot later. */
void func_80112AF8(StgRec *rec) {
    func_800318D8((u8 *)rec);
}

extern u32 D_80117454[];

/* Per-frame update: pos, fix and rot are copied to pos2, fix2, rot2, the handler D_80117454[f08] is called, pos is copied to +0xAC. With scale = the halfword at +0xE6,
 * the matrix at +0x8C is set to the words 0x1000, 0, 0x1000, 0, 0x1000, 0, 0, 0 and the VECTOR at +0xF8 to (scale, scale, scale); ScaleMatrix(+0x8C, +0xF8). A second
 * matrix of the same words is rotated with RotMatrix(rot) and multiplied into the first with MulMatrix. When mask 0x02 of f00 is set: func_8002CA10(rec + 0xAC, 0x30, 0x200, f56). */
void func_80112B18(ObjHdr *obj) {
    StgRec *arg0 = (StgRec *)obj;
    /* PS1-layout: the words at 0x8C..0xA8 of the record hold a MATRIX (rotation words), the VECTOR scale at 0xF8 */
    s32 *w = (s32 *)arg0;
    s32 rw[8]; /* word stores for the rotation matrix, as the original does */
    s32 scale;

    ((StgMove *)arg0)->pos2 = ((StgMove *)arg0)->pos;
    ((StgMove *)arg0)->fix2 = ((StgMove *)arg0)->fix;
    ((StgMove *)arg0)->rot2 = ((StgMove *)arg0)->rot;
    PS1_FN(StgFn, D_80117454[arg0->f08])(arg0);
    *(StgPos *)((u8 *)arg0 + 0xAC) = ((StgMove *)arg0)->pos; /* PS1-layout */
    scale = *(s16 *)((u8 *)arg0 + 0xE6); /* PS1-layout */
    w[0x8C / 4] = 0x1000;
    w[0x90 / 4] = 0;
    w[0x94 / 4] = 0x1000;
    w[0x98 / 4] = 0;
    w[0x9C / 4] = 0x1000;
    w[0xA0 / 4] = 0;
    w[0xA4 / 4] = 0;
    w[0xA8 / 4] = 0;
    w[0x100 / 4] = scale;
    w[0xFC / 4] = scale;
    w[0xF8 / 4] = scale;
    ScaleMatrix((MATRIX *)((u8 *)arg0 + 0x8C) /* PS1-layout */, (VECTOR *)((u8 *)arg0 + 0xF8) /* PS1-layout */);
    rw[0] = 0x1000;
    rw[1] = 0;
    rw[2] = 0x1000;
    rw[3] = 0;
    rw[4] = 0x1000;
    rw[5] = 0;
    rw[6] = 0;
    rw[7] = 0;
    RotMatrix((SVECTOR *)&((StgMove *)arg0)->rot, (MATRIX *)rw);
    MulMatrix((MATRIX *)((u8 *)arg0 + 0x8C), (MATRIX *)rw); /* PS1-layout */
    if (arg0->f00 & 2) {
        func_8002CA10((u8 *)arg0 + 0xAC, 0x30, 0x200, arg0->f56); /* PS1-layout */
    }
}

extern u32 D_80117460[];

/* Runs the state handler of a stage record: calls the function that the table D_80117460 holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void func_80112C94(ObjHdr *hdr) {
    StgRec *obj = (StgRec *)hdr;
    PS1_FN(StgFn, D_80117460[obj->f08])(obj);
}

/* The record func_801272EC sets up (PS1-layout, offsets in the comments): +0x18 is a MATRIX whose rotation part is five words, +0x44 the PS1 address of a
 * 12-byte table entry (Model_table_entry on the model at +0x14) that receives eight colour words picked by the byte at +3. */
typedef struct {
    u8 f00;
    u8 pad01[2];
    u8 f03;
    u8 pad04[4];
    u8 f08;
    u8 pad09[3];
    s8 f0C;
    u8 pad0D[7];
    u32 f14;
    u32 m[5];
    u8 pad2C[0x40 - 0x2C];
    u32 f40;
    u32 f44;
} St05Cube;
PS1_LAYOUT(St05Cube, 0x48);
#define CUBE_W(o, n, v) (*PS1_P(u32, (o)->f44 + (n)) = (v))
u8 *Model_table_entry(u32, u32);
/* Set-up: f00 |= 6, func_8002F9C4(rec, rec + 3), the matrix words are 0x1000, 0, 0x1000, 0, 0x1000, RotMatrixY(f0C << 10) on it, f40 = 0x808080, f08++,
 * f44 = PS1_A(Model_table_entry(f14, 0x10000)). Then a switch on f03 (0..3) stores eight constant words at offsets 0x0, 0x4, 0xC, 0x10, 0x18, 0x1C, 0x24, 0x28 of the
 * 12-byte table entry that f44 points to (not of the cube record itself): four constant sets, one per f03 value. */
void func_80112CD0(StgRec *arg0) {
    St05Cube *o = (St05Cube *)arg0;

    o->f00 |= 6;
    func_8002F9C4((u8 *)o, (u8 *)o + 3);
    o->m[0] = 0x1000;
    o->m[1] = 0;
    o->m[2] = 0x1000;
    o->m[3] = 0;
    o->m[4] = 0x1000;
    RotMatrixY((s32)((u32)(s32)o->f0C << 10), (MATRIX *)o->m);
    o->f40 = 0x808080;
    o->f08 = o->f08 + 1;
    o->f44 = PS1_A(Model_table_entry(o->f14, 0x10000));
    switch (o->f03) {
    case 0:
        CUBE_W(o, 0x0, 0xB7D0B7E7);
        CUBE_W(o, 0x4, 0xA0D0A0E7);
        CUBE_W(o, 0xC, 0xA0FFA0E8);
        CUBE_W(o, 0x10, 0xB7FFB7E8);
        CUBE_W(o, 0x18, 0xCFD0CFE7);
        CUBE_W(o, 0x1C, 0xB8D0B8E7);
        CUBE_W(o, 0x24, 0xB8FFB8E8);
        CUBE_W(o, 0x28, 0xCFFFCFE8);
        break;
    case 1:
        CUBE_W(o, 0x0, 0xE7D0E7E7);
        CUBE_W(o, 0x4, 0xD0D0D0E7);
        CUBE_W(o, 0xC, 0xD0FFD0E8);
        CUBE_W(o, 0x10, 0xE7FFE7E8);
        CUBE_W(o, 0x18, 0xFFD0FFE7);
        CUBE_W(o, 0x1C, 0xE8D0E8E7);
        CUBE_W(o, 0x24, 0xE8FFE8E8);
        CUBE_W(o, 0x28, -0x18);
        break;
    case 2:
        CUBE_W(o, 0x0, 0xA7A0A7B7);
        CUBE_W(o, 0x4, 0x90A090B7);
        CUBE_W(o, 0xC, 0x90CF90B8);
        CUBE_W(o, 0x10, 0xA7CFA7B8);
        CUBE_W(o, 0x18, 0xBFA0BFB7);
        CUBE_W(o, 0x1C, 0xA8A0A8B7);
        CUBE_W(o, 0x24, 0xA8CFA8B8);
        CUBE_W(o, 0x28, 0xBFCFBFB8);
        break;
    case 3:
        CUBE_W(o, 0x0, 0x87D087E7);
        CUBE_W(o, 0x4, 0x70D070E7);
        CUBE_W(o, 0xC, 0x70FF70E8);
        CUBE_W(o, 0x10, 0x87FF87E8);
        CUBE_W(o, 0x18, 0x9FD09FE7);
        CUBE_W(o, 0x1C, 0x88D088E7);
        CUBE_W(o, 0x24, 0x88FF88E8);
        CUBE_W(o, 0x28, 0x9FFF9FE8);
        break;
    }
}

s32 Map_cell_tile(s16 *);
/* When Map_cell_tile(f38) equals Map_cell_tile(D_800B51C4) and Sce_flag_test(0x7B1) is non-zero: f0B = 0x18, f08++. */
void func_80112F88(StgRec *arg0) {
    s32 a = Map_cell_tile((s16 *)&arg0->f38);
    s32 b = Map_cell_tile(D_800B51C4);

    if (a == b && Sce_flag_test(0x7B1) != 0) {
        arg0->f0B = 0x18;
        arg0->f08 = arg0->f08 + 1;
    }
}

extern u8 D_8011747C[16];

/* While f0B is non-zero: f0B--, the matrix at +0x18 is set to the identity words, the halfword at +0x20 = (f0B << 12) / 24, then RotMatrixY(f0C << 10) on it; for four
 * 12-byte entries of the table the word at +0x44 points to, bytes 1, 3, 5, 7 each get the next byte of D_8011747C (4 per entry) added. When f0B is 0: f08++. */
void func_80112FF4(StgRec *arg0) {
    s32 i;
    u8 *p;
    /* unused frame slot shared with the sibling functions func_80113188 (in this unit): the same 48 B frame, registers saved at sp+40/44, unused local area sp+16..39 */
    s32 pad[4]; /* unused frame words: the original frame is 0x30 bytes */

    if (arg0->f0B != 0) {
        arg0->f0B--;
        /* identity first (the original's store order), then the f20 halfword, then RotMatrixY overwrites the matrix */
        *(u32 *)((u8 *)arg0 + 0x1C) = 0; /* PS1-layout */
        *(u32 *)((u8 *)arg0 + 0x24) = 0; /* PS1-layout */
        *(u32 *)((u8 *)arg0 + 0x18) = 0x1000; /* PS1-layout */
        *(u32 *)((u8 *)arg0 + 0x20) = 0x1000; /* PS1-layout */
        *(u32 *)((u8 *)arg0 + 0x28) = 0x1000; /* PS1-layout */
        *(s16 *)((u8 *)arg0 + 0x20) = (s32)((u32)arg0->f0B << 12) / 24; /* PS1-layout */
        RotMatrixY((s32)((u32)(s32)arg0->f0C << 10), (MATRIX *)((u8 *)arg0 + 0x18)); /* PS1-layout */
        for (i = 0; i < 4; i++) {
            s32 k;
            p = PS1_P(u8, *(u32 *)((u8 *)arg0 + 0x44)) + i * 12; /* PS1-layout */
            k = i * 4; /* assigned after p: this order gives the original's register init order (a1 before a2) */
            p[1] = p[1] + D_8011747C[k]; /* PS1-layout */
            p[3] = p[3] + D_8011747C[k + 1]; /* PS1-layout */
            p[5] = p[5] + D_8011747C[k + 2]; /* PS1-layout */
            p[7] = p[7] + D_8011747C[k + 3]; /* PS1-layout */
        }
        return;
    }
    arg0->f08 = arg0->f08 + 1;
}

/* When Map_cell_tile(f38) equals Map_cell_tile(D_800B51C4) and Sce_flag_test(0x7B1) is zero: f0B = 0, f08++. */
void func_8011311C(StgRec *arg0) {
    s32 temp_s0;

    temp_s0 = Map_cell_tile((s16 *)&arg0->f38); /* PS1-layout */
    if ((temp_s0 == Map_cell_tile(D_800B51C4)) && (Sce_flag_test(0x7B1U) == 0)) {
        arg0->f0B = 0;
        arg0->f08 =  (arg0->f08 + 1);
    }
}

/* While f0B is below 0x18: f0B++, the matrix at +0x18 is set to the identity words, the halfword at +0x20 = (f0B << 12) / 24, RotMatrixY(f0C << 10) on it; for four
 * 12-byte entries of the table the word at +0x44 points to, bytes 1, 3, 5, 7 each get the next byte of D_8011747C (4 per entry) subtracted (the reverse of
 * func_80112FF4). Otherwise f08 = 1. */
void func_80113188(StgRec *arg0) {
    /* unused frame slot shared with the sibling functions func_80112FF4 (in this unit): the same 48 B frame, registers saved at sp+40/44, unused local area sp+16..39 */
    s32 pad[4]; /* unused: the original's frame is 0x10 larger */
    s32 i;
    s32 j;
    s32 k;
    u8 *entry;

    if (arg0->f0B < 0x18) {
        arg0->f0B++;
        *(u32 *)((u8 *)arg0 + 0x1C) = 0; /* PS1-layout */
        *(u32 *)((u8 *)arg0 + 0x24) = 0; /* PS1-layout */
        *(u32 *)((u8 *)arg0 + 0x18) = 0x1000; /* PS1-layout */
        *(u32 *)((u8 *)arg0 + 0x20) = 0x1000; /* PS1-layout */
        *(u32 *)((u8 *)arg0 + 0x28) = 0x1000; /* PS1-layout */
        *(s16 *)((u8 *)arg0 + 0x20) = (arg0->f0B << 0xC) / 24; /* the original stores the halfword */ /* PS1-layout */
        RotMatrixY((s32)((u32)(s32)arg0->f0C << 10), (MATRIX *)((u8 *)arg0 + 0x18)); /* PS1-layout */
        i = 0;
        j = 0;
        k = 0;
        do {
            entry = PS1_P(u8, *(u32 *)((u8 *)arg0 + 0x44)) + k; /* PS1-layout */
            entry[1] -= D_8011747C[j]; /* PS1-layout */
            i++;
            entry[3] -= D_8011747C[j + 1]; /* PS1-layout */
            k += 0xC;
            entry[5] -= D_8011747C[j + 2]; /* PS1-layout */
            entry[7] -= D_8011747C[j + 3]; /* PS1-layout */
            j += 4;
        } while (i < 4);
    } else {
        arg0->f08 = 1;
    }
}

void func_801132AC(StgRec *arg0) {}

void func_801132B4(StgRec *arg0) {}

extern u32 D_8011748C[];

/* Runs the state handler of a stage record: calls the function that the table D_8011748C holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void func_801132BC(ObjHdr *hdr) {
    StgRec *obj = (StgRec *)hdr;
    PS1_FN(StgFn, D_8011748C[obj->f08])(obj);
}

/* The first-state handler of the D_8011748C pool: mark the slot (f00 |= 6), register it with func_8002F9C4, set its matrix at 0x18 to the
 * identity word-wise (the original stores the eight words), scale it by 0x200 (half size) and turn it by f0C * 32 about Y, then the
 * colour word 0x808080 and cleared 0x48..0x4F; then state 1. */
void func_801132F8(StgRec *arg0) {
    MATRIX *m = (MATRIX *)((u8 *)arg0 + 0x18); /* PS1-layout */
    VECTOR v;

    arg0->f00 |= 6;
    func_8002F9C4((u8 *)arg0, (u8 *)arg0 + 3); /* PS1-layout */
    /* the matrix's eight words at 0x18..0x34, stored word-wise as the original does */
    *(u32 *)((u8 *)arg0 + 0x18) = 0x1000; /* PS1-layout */
    *(u32 *)((u8 *)arg0 + 0x20) = 0x1000; /* PS1-layout */
    *(u32 *)((u8 *)arg0 + 0x28) = 0x1000; /* PS1-layout */
    *(u32 *)((u8 *)arg0 + 0x1C) = 0; /* PS1-layout */
    *(u32 *)((u8 *)arg0 + 0x24) = 0; /* PS1-layout */
    *(u32 *)((u8 *)arg0 + 0x2C) = 0; /* PS1-layout */
    *(u32 *)((u8 *)arg0 + 0x30) = 0; /* PS1-layout */
    *(u32 *)((u8 *)arg0 + 0x34) = 0; /* PS1-layout */
    /* Required for matching: the scale is stored z, y, x (changing it to x/y/z changes two listing lines at the same 180-byte size). */
    v.vz = 0x200;
    v.vy = 0x200;
    v.vx = 0x200;
    ScaleMatrix(m, &v);
    RotMatrixY(arg0->f0C * 32, m);
    arg0->f40 = 0x808080;
    *(u32 *)((u8 *)arg0 + 0x48) = 0; /* PS1-layout: f48 and f4A */
    *(u32 *)((u8 *)arg0 + 0x4C) = 0; /* PS1-layout: f4C and f4E */
    arg0->f08++;
}

void func_801133AC(StgRec *arg0) {}

extern u32 D_8011C7FC[];

/* Runs the state handler of a stage record: calls the function that the table D_8011C7FC holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void func_801133B4(ObjHdr *hdr) {
    StgRec *obj = (StgRec *)hdr;
    PS1_FN(StgFn, D_8011C7FC[obj->f08])(obj);
}

extern u32 D_8011C6EC[];
extern u8 D_800AD168[]; /* main's image-word table */
s32 func_801136E8(StgAnim *a);
void func_800319F4(u8 *);

/* The first-state handler of the D_8011C7FC pool (the st00 func_801193D4 pattern): point the slot at its script from D_8011C6EC,
 * set up the first frame, step it once with func_801136E8, and func_800319F4 on a nonzero result; then state 1. */
void Stg_anim_start(StgRec *arg0) {
    StgAnim *a = (StgAnim *)arg0;
    StgAnimCmd *c;

    a->script = a->entry = D_8011C6EC[a->script_id];
    a->entry_ticks = PS1_P(StgAnimCmd, a->entry)->dur;
    a->ticks_shown = 0;
    c = PS1_P(StgAnimCmd, a->script);
    a->cur_image = PS1_A(D_800AD168) + (c->lo + ((u32)c->hi << 8)) * 2;
    if (func_801136E8(a) != 0) {
        func_800319F4((u8 *)arg0);
    }
    arg0->f08 = 1;
}

void func_801134F4(StgRec *);
/* f0D++; once f0C is below f0D (signed bytes), calls func_801136E8(rec) and, when it returns non-zero, func_800319F4(rec). Then func_801134F4(rec). */
void func_8011348C(StgRec *arg0) {
    arg0->f0D++;
    if (arg0->f0C < (s8)arg0->f0D) {
        if (func_801136E8((StgAnim *)arg0)) {
            func_800319F4((u8 *)arg0);
        }
    }
    func_801134F4(arg0);
}

extern u16 D_8011C758[], D_8011C75A[], D_8011C75C[]; /* a table of {u16 first image word, u16 word count, u16 blend flag}, 6 bytes per script */
void func_800176DC(void *, void *, s32);

/* Same as the other stages' Stg_anim_palette_step: the script number (byte +3) selects a row of three halfwords in D_8011C758: the index of the first halfword of the slot's
 * area in main's image-word table D_800AD168, the number of halfwords, and a blend flag. With the flag set every halfword of the image at +0x14 is blended toward the one at
 * +0x18 by ticks_shown of entry_ticks per 5-bit channel, bit 15 set; with the flag clear the halfwords at +0x14 are copied in blocks of 32 bytes, only at tick 0. */
#ifdef NON_MATCHING
/* FUNCTIONAL: this C was MATCHING with the colour built by two stores to one halfword (red and green with bit 15, then blue ORed in) where the original makes one sh: an intermediate store, a device the shared-frame-slot ruling does not excuse (devsweep2 r2 review P2; the one-store forms tried leave 19-23 lines differing); kept as the PC body, the PS1 build is INCLUDE_ASM. Its byte identity at commit 234147bea is the equivalence proof (no functest). */
void func_801134F4(StgRec *rec) {
    /* unused frame slot shared with the sibling functions st00:Stg_anim_palette_step, st02:func_80105E60, st05:func_8012D61C (in other stage overlays): the same 48 B frame, registers saved at sp+40, unused local area sp+16..39, sp+44..47 */
    s32 pad[4]; /* an unused local: the original keeps 16 more bytes of frame (without it the frame is 0x20, not 0x30: 4 differing lines) */
    s32 i;
    s32 first_word;
    s32 red;
    s32 green;
    s32 blue;
    s32 word_count;
    s32 prev_color;
    s32 next_color;

    first_word = D_8011C758[((StgAnim *)rec)->script_id * 3];
    word_count = D_8011C75A[((StgAnim *)rec)->script_id * 3];
    if (D_8011C75C[((StgAnim *)rec)->script_id * 3] != 0) {
        for (i = 0; i < word_count; i++) {
            prev_color = PS1_P(u16, ((StgAnim *)rec)->prev_image)[i];
            next_color = PS1_P(u16, ((StgAnim *)rec)->cur_image)[i];
            red = (prev_color & 0x1F) + ((next_color & 0x1F) - (prev_color & 0x1F)) * ((StgAnim *)rec)->ticks_shown / ((StgAnim *)rec)->entry_ticks;
            green = ((prev_color & 0x3E0) >> 5) + (((next_color & 0x3E0) >> 5) - ((prev_color & 0x3E0) >> 5)) * ((StgAnim *)rec)->ticks_shown / ((StgAnim *)rec)->entry_ticks;
            blue = ((prev_color & 0x7C00) >> 10) + (((next_color & 0x7C00) >> 10) - ((prev_color & 0x7C00) >> 10)) * ((StgAnim *)rec)->ticks_shown / ((StgAnim *)rec)->entry_ticks;
            /* matching form: the original makes one final halfword store; the colour is built by two stores to the same halfword (red and green with bit 15, then blue) */
            ((u16 *)D_800AD168)[first_word + i] = red | ((s32)((u32)green << 5) | ~0x7FFF);
            ((u16 *)D_800AD168)[first_word + i] = ((u16 *)D_800AD168)[first_word + i] | (s32)((u32)blue << 10);
        }
    } else if (((StgAnim *)rec)->ticks_shown == 0) {
        func_800176DC(PS1_P(u16, ((StgAnim *)rec)->prev_image), (u16 *)D_800AD168 + first_word, word_count / 16);
    }
}
#else
INCLUDE_ASM("asm/us/ovl/st03/nonmatchings/text_80111524", func_801134F4);
#endif

/* Steps the animation a: copies cur_image to prev_image, then reads the current entry c. If c->ctl
 * is negative: for -1 it returns -1 when entry_ticks == ticks_shown (otherwise it carries on); for
 * any other negative value entry is set to script + (ctl & 0x7F) * 4. If ctl is not negative,
 * entry advances by 4. Then it reloads c from entry, sets entry_ticks = c->dur, ticks_shown = 0,
 * cur_image = the D_800AD168 address + (lo + (hi << 8)) * 2, and returns 0. */
s32 func_801136E8(StgAnim *a) {
    StgAnimCmd *c;
    c = PS1_P(StgAnimCmd, a->entry);
    a->prev_image = a->cur_image;
    if (c->ctl < 0) {
        if (c->ctl == -1) {
            if (a->entry_ticks == a->ticks_shown) {
                return -1;
            }
        } else {
            a->entry = a->script + (c->ctl & 0x7F) * 4;
        }
    } else {
        a->entry = a->entry + 4;
    }
    c = PS1_P(StgAnimCmd, a->entry);
    a->entry_ticks = c->dur;
    a->ticks_shown = 0;
    a->cur_image = PS1_A(D_800AD168) + (c->lo + (c->hi << 8)) * 2;
    return 0;
}

extern u32 D_8011C8E4[];

/* Calls the handler at index f08 of the word table that D_8011C8E4[f03] points to, with the record. */
void func_8011379C(ObjHdr *h) {
    StgRec *arg0 = (StgRec *)h;
    PS1_FN(StgFn, PS1_P(u32, D_8011C8E4[arg0->f03])[arg0->f08])(arg0);
}

extern u32 D_8011C804[];
extern u32 D_8011C8C0[];
s32 func_8003AC24(s32);

/* The first-state handler of the D_8011C8E4 dispatcher's state tables: look up the HED node D_8011C804[f03] names; none: free the slot;
 * else pick the frame row (0, 3 or 1 by the script number), the first row byte, and advance the state. */
void func_801137E4(StgRec *arg0) {
    arg0->f20 = func_8003AC24(D_8011C804[arg0->f03]);
    if (arg0->f20 == 0) {
        func_800319F4((u8 *)arg0);
        return;
    }
    if (arg0->f03 == 0) {
        arg0->f0C = 0;
    } else if (arg0->f03 == 2) {
        arg0->f0C = 3;
    } else {
        arg0->f0C = 1;
    }
    arg0->f0D = 0;
    arg0->f0E = *PS1_P(u8, D_8011C8C0[arg0->f0C]);
    arg0->f08++;
}

/* When Sce_flag_test(0x60D) is non-zero: f09 = 0, f08++. */
void func_80113894(StgRec *arg0) {
    if (Sce_flag_test(0x60DU) != 0) {
        arg0->f09 = 0;
        arg0->f08 =  (arg0->f08 + 1);
    }
}

s32 func_80042238(u8 *);
void func_80042314(u8 *);
void func_80113A30(StgRec *);
void func_80113C50(void);

/* With pl = the player record, switch on f09. Case 0: when func_80042238(pl) is non-zero: pl->kind = 3, pl->f09 = 0, pl->f448 = 0x30, the word at pl+0xC = 0, f09++.
 * Case 2: func_80113C50(), f09++. Case 3: once D_80098A58 has no 0x08000000: f0C = 2, f0D = 0, f0E = the first byte of the script D_8011C8C0[f0C], f09++.
 * Cases 1 and 4: func_80113A30(rec); when f0D is 4, f09++. Case 5: func_80042314(pl), pl->f00 |= 2, func_8001DCD0(0x60D), f0C = 1, f0D = 0, f0E = the first byte
 * of D_8011C8C0[1]'s script, f08 = 1. */
void func_801138D8(StgRec *arg0) {
    PL_WORK *pl = (PL_WORK *)D_800B51B0;

    switch (arg0->f09) {
    case 0:
        if (func_80042238((u8 *)pl) != 0) {
            pl->kind = 3;
            pl->f09 = 0;
            pl->f448 = 0x30;
            *(u32 *)((u8 *)pl + 0xC) = 0; /* PS1-layout */
            arg0->f09 = arg0->f09 + 1;
        }
        break;
    case 2:
        func_80113C50();
        arg0->f09 = arg0->f09 + 1;
        break;
    case 3:
        if (!(D_80098A58 & 0x08000000)) {
            arg0->f0C = 2;
            arg0->f0D = 0;
            arg0->f0E = *PS1_P(u8, D_8011C8C0[arg0->f0C]);
            arg0->f09 = arg0->f09 + 1;
        }
        break;
    case 1:
    case 4:
        func_80113A30(arg0);
        if (arg0->f0D == 4) {
            arg0->f09 = arg0->f09 + 1;
        }
        break;
    case 5:
        func_80042314((u8 *)pl);
        pl->f00 |= 2;
        func_8001DCD0(0x60DU);
        arg0->f0C = 1;
        arg0->f0D = 0;
        arg0->f0E = *PS1_P(u8, D_8011C8C0[arg0->f0C]);
        arg0->f08 = 1;
        break;
    }
}

void func_8002DC84(s32 *arg0, s32 arg1, s32 arg2, s32 arg3);
void func_8002DD1C(u8 *arg0, s32 arg1, s32 arg2);
void func_8002DE04(s32 (*arg0)[2], s32 arg1, s32 *arg2);
extern u8 D_8011C810[][8];
extern u8 D_8011C910[];

/* Walks a script of byte pairs at D_8011C8C0[f0C] (first byte of the script: the value f0E is reloaded with, pair n at +n*2: time byte, tile byte), at pair f0D. When the pair's
 * first byte is non-zero: func_8002DC84(sp18, f20, 0, D_8011C910[f03]), f0E--; when f0E is then 0 the pair index f0D advances (back to 0 on a 0xFF pair; on a 0 pair the function returns here) and
 * f0E is reloaded from the script's first byte. Then, in the same non-zero case, func_8002DD1C(sp10, sp18[2], 0), the 8 bytes of row [tile byte] of D_8011C810 are copied to sp10 and
 * func_8002DE04(sp18[2] as a PS1 pointer, 0, sp10) is called. */
void func_80113A30(StgRec *arg0) {
    u8 sp10[8];
    s32 sp18[4];
    u8 *var_s1;

    /* PS1-layout: var_s1 walks a script of byte pairs (frame time, tile index): its start, its step by 2 and the pair's index byte var_s1[1] */
    var_s1 = PS1_P(u8, D_8011C8C0[arg0->f0C]) + arg0->f0D * 2;
    if (*var_s1 != 0) {
        func_8002DC84(sp18, arg0->f20, 0, D_8011C910[arg0->f03]);
        arg0->f0E = arg0->f0E - 1;
        if ((s8)arg0->f0E == 0) { /* narrow test: the plain u8 compare masks with andi, the original shifts left 24 */
            var_s1 += 2;
            arg0->f0D = (u8)arg0->f0D + 1;
            if (*var_s1 == 0xFF) {
                arg0->f0D = 0;
                var_s1 = PS1_P(u8, D_8011C8C0[arg0->f0C]);
            } else if (*var_s1 == 0) {
                return;
            }
            arg0->f0E = *PS1_P(u8, D_8011C8C0[arg0->f0C]);
        }
        func_8002DD1C(sp10, sp18[2], 0);
        /* PS1-layout: var_s1[1] is the pair's tile index byte, indexing the 8-byte rows of D_8011C810 */
        sp10[0] = D_8011C810[(s8)var_s1[1]][0];
        sp10[1] = D_8011C810[(s8)var_s1[1]][1];
        sp10[2] = D_8011C810[(s8)var_s1[1]][2];
        sp10[3] = D_8011C810[(s8)var_s1[1]][3];
        sp10[4] = D_8011C810[(s8)var_s1[1]][4];
        sp10[5] = D_8011C810[(s8)var_s1[1]][5];
        sp10[6] = D_8011C810[(s8)var_s1[1]][6];
        sp10[7] = D_8011C810[(s8)var_s1[1]][7];
        func_8002DE04((s32 (*)[2])PS1_P(s32, (u32)sp18[2]), 0, (s32 *)sp10);
    }
}

s32 func_80113CF8(void);
void func_8001DA8C(u32 n);
extern s8 D_800C1B88;
/* When func_80113CF8() is non-zero: if Sce_flag_test(0x235) is zero, func_80063BC8(0, 2, 0, 1), func_8001DA8C with 0x7E5, 0x7E6, 0x7E7, 0x235, 0x212, D_800C1B88 = 0
 * and return; otherwise func_80063BC8(0, 2, 0, 2). When it is zero: func_80063BC8(0, 2, 0, 0x22). */
void func_80113C50(void) {
    /* `& 0xFF` kept: without it 4 differing lines (168 -> 164 B) (formlint) */
    if (func_80113CF8() & 0xFF) {
        if (Sce_flag_test(0x235U) == 0) {
            func_80063BC8(0, 2, 0, 1);
            func_8001DA8C(0x7E5U);
            func_8001DA8C(0x7E6U);
            func_8001DA8C(0x7E7U);
            func_8001DA8C(0x235U);
            func_8001DA8C(0x212U);
            D_800C1B88 = 0;
            return;
        }
        func_80063BC8(0, 2, 0, 2);
    } else {
        func_80063BC8(0, 2, 0, 0x22);
    }
}

s32 func_8003B2D4(s32 arg0, s32 arg1);
/* Returns 0 when Game_stage is 0x13, when Sce_flag_test(0x214) is non-zero, when Sce_flag_test(0x52) is zero or when Sce_flag_test(0x522) is zero, or when
 * func_8003B2D4(6, 0xFC) is not 3; otherwise returns whether func_8003B2D4(6, 0x120) equals 3. */
s32 func_80113CF8(void) {
    if (*(s8 *)&Game_stage == 0x13) {
        goto ret_zero;
    }
    if (Sce_flag_test(0x214U) != 0) {
        return 0;
    }
    if (Sce_flag_test(0x52U) == 0) {
        return 0;
    }
    if (Sce_flag_test(0x522U) == 0) {
        goto ret_zero;
    }
    if (func_8003B2D4(6, 0xFC) == 3) {
        goto ret_test;
    }
ret_zero:
    return 0;
ret_test:
    return func_8003B2D4(6, 0x120) == 3;
}

extern u32 D_8011CA5C[];

/* Runs the state handler of a stage record: calls the function that the table D_8011CA5C holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void func_80113D7C(ObjHdr *hdr) {
    StgRec *obj = (StgRec *)hdr;
    PS1_FN(StgFn, D_8011CA5C[obj->f08])(obj);
}

extern u8 D_8011C915;
extern u8 D_8011C94F[];
extern u8 D_8011C989[];
extern u8 D_8011C9C3[];
extern u8 D_8011C9FD[];

/* PS1-layout: a small animation record viewed as bytes, offsets 0x08 (step), 0x0C..0x10 (four counters and a row), 0x11..0x15 (the first byte of each of five
 * tables) and the words at 0x1C and 0x20 (HED nodes). */
#ifdef NON_MATCHING
/* FUNCTIONAL: this C was MATCHING with a comment that justifies the code by the compiler's output (D10) (devicelint); kept as the PC body, the PS1 build is INCLUDE_ASM. Its byte identity at commit 359cd9866 is the equivalence proof (no functest). */
void func_80113DB8(StgRec *rec) {
    u8 *raw = (u8 *)rec; /* PS1-layout: the record seen as bytes */
    s32 key;

    key = func_8003AC24(0x130000);
    *(s32 *)(raw + 0x1C) = key; /* PS1-layout */
    if (key == 0 || (key = func_8003AC24(0x130200), *(s32 *)(raw + 0x20) = key, key == 0)) { /* PS1-layout */
        func_800319F4(raw);
        return;
    }
    raw[0xD] = 0; /* PS1-layout */
    raw[0x10] = 0; /* PS1-layout */
    raw[0xF] = 0; /* PS1-layout */
    raw[0xE] = 0; /* PS1-layout */
    raw[0xC] = 0; /* PS1-layout */
    raw[0x11] = D_8011C915; /* PS1-layout */
    raw[0x12] = D_8011C94F[raw[0xD] * 2]; /* PS1-layout */
    raw[0x13] = D_8011C989[raw[0xE] * 2]; /* PS1-layout */
    raw[0x14] = D_8011C9C3[raw[0xF] * 2]; /* PS1-layout */
    raw[0x15] = D_8011C9FD[raw[0x10] * 2]; /* PS1-layout */
    raw[0x8]++; /* after the 0x15 store: written before it, cc1 schedules the byte load of +8 ahead of the +0x14 store (14 lines differ) */ /* PS1-layout */
}
#else
INCLUDE_ASM("asm/us/ovl/st03/nonmatchings/text_80111524", func_80113DB8);
#endif

typedef struct {
    u8 frame;
    u8 time;
} AnimStep;
PS1_LAYOUT(AnimStep, 2);
extern AnimStep D_8011C914[][29];
extern u8 D_8011CA54[];
extern u8 D_8011CA4C[];
extern u8 D_8011CA38[][4];
/* The same function as st13's func_80114748 (identical asm: tools/families.py). */
void func_80113EA4(StgRec *arg0) {
    u8 sp10[8];
    s32 sp18[4];
    s16 n; /* asm: `sll v0,s3,16; sra s1,v0,16` narrows the counter (s3/s1) that an addiu steps */
    s32 i;
    u8 *b;

    n = 0; /* narrow s16 counter n with a separate widened copy i, as the original keeps both registers */
    do {
        i = n;
        b = (u8 *)arg0 + i; /* PS1-layout */
        /* PS1-layout: b is the byte-strided animation state of sprite i: b[0xC] step index, b[0x11] frame countdown */
        b[0x11] = b[0x11] - 1;
        if (b[0x11] == 0) {
            b[0xC] = b[0xC] + 1; /* PS1-layout */
            if (D_8011C914[i][b[0xC]].frame == 0xFF) { /* PS1-layout */
                b[0xC] = 0; /* PS1-layout */
            }
            b[0x11] = D_8011C914[i][b[0xC]].time; /* PS1-layout */
            func_8002DC84(sp18, *(s32 *)((u8 *)arg0 + D_8011CA54[i] * 4 + 0x1C) /* PS1-layout */, 0, 2);
            func_8002DD1C(sp10, sp18[2], D_8011CA4C[i]);
            sp10[0] = D_8011CA38[i][0] + ((u32)D_8011C914[i][b[0xC]].frame << 6); /* PS1-layout */
            sp10[2] = D_8011CA38[i][1] + ((u32)D_8011C914[i][b[0xC]].frame << 6); /* PS1-layout */
            sp10[4] = D_8011CA38[i][2] + ((u32)D_8011C914[i][b[0xC]].frame << 6); /* PS1-layout */
            sp10[6] = D_8011CA38[i][3] + ((u32)D_8011C914[i][b[0xC]].frame << 6); /* PS1-layout */
            func_8002DE04((s32 (*)[2])PS1_P(s32, (u32)sp18[2]), D_8011CA4C[i], (s32 *)sp10);
        }
        n++;
    } while (n < 5);
}

extern u32 D_8011CA64[];

/* Runs the state handler of a stage record: calls the function that the table D_8011CA64 holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void func_801140BC(ObjHdr *hdr) {
    StgRec *obj = (StgRec *)hdr;
    PS1_FN(StgFn, D_8011CA64[obj->f08])(obj);
}

/* f08 = 1. */
void func_801140F8(StgRec *arg0) {
    arg0->f08 = 1;
}

/* When Sce_flag_test(0x60C) is non-zero: f08 = 2, f09 = 0. */
void func_80114104(StgRec *arg0) {
    if (Sce_flag_test(0x60CU) != 0) {
        arg0->f08 = 2;
        arg0->f09 = 0;
    }
}

extern s32 D_8008CE04;
extern s32 D_8008CE3C;

/* With pl = the player record, switch on f09. Case 0: when func_80042238(pl) is non-zero: pl->kind = 3, pl->f09 = 0, the word at pl+0xC = 0, f09++. Case 1:
 * pl->f448 = 0x30, f09++. Case 2: once D_80098A58 has no 0x08000000: pl->f448 = 0x36, func_8005382C(0, D_8008CE04, -1), func_8001A008(0x13F, 0, 0), f09++.
 * Case 3: when pl->fA7 is negative: func_80043340(pl->fB0, 0), f09++. Case 4: once mask 0x08000000 of D_80098A58 is clear: func_8005382C(0, D_8008CE3C, -1), pl->f448 = 0x35, f09++.
 * Case 5: when that mask is clear and pl->fA7 is negative: f09++. Case 6: when func_8003A13C() is 0: func_80042314(pl), pl->f184 = 0, pl->f00 |= 2, f08 = 1, f09 = 0,
 * func_8001DCD0(0x60C). */
void func_80114140(StgRec *arg0) {
    PL_WORK *pl = (PL_WORK *)D_800B51B0;

    switch (arg0->f09) {
    case 0:
        if (func_80042238((u8 *)pl) != 0) {
            pl->kind = 3;
            pl->f09 = 0;
            *(u32 *)((u8 *)(pl) + 0xC) = 0; /* PS1-layout */
            arg0->f09++;
        }
        break;
    case 1:
        pl->f448 = 0x30;
        arg0->f09++;
        break;
    case 2:
        if (!(D_80098A58 & 0x08000000)) {
            pl->f448 = 0x36;
            func_8005382C(0, D_8008CE04, -1);
            func_8001A008(0x13F, 0, 0);
            arg0->f09++;
        }
        break;
    case 3:
        if (pl->fA7 < 0) {
            func_80043340(pl->fB0, 0);
            arg0->f09++;
        }
        break;
    case 4:
        if (!(D_80098A58 & 0x08000000)) {
            func_8005382C(0, D_8008CE3C, -1);
            pl->f448 = 0x35;
            arg0->f09++;
        }
        break;
    case 5:
        if (!(D_80098A58 & 0x08000000) && (pl->fA7 < 0)) {
            arg0->f09++;
        }
        break;
    case 6:
        if (func_8003A13C() == 0) {
            func_80042314((u8 *)D_800B51B0);
            pl->f184 = 0;
            pl->f00 |= 2;
            arg0->f08 = 1;
            arg0->f09 = 0;
            func_8001DCD0(0x60C);
        }
        break;
    }
}
