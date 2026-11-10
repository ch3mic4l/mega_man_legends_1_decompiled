#include "common.h"
#include "nearobj.h"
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
#include "actoranim.h"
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
void func_80101D18(StgRec *obj);
void func_80103A88(StgHdlRec *scene);
extern u32 D_801166A8[];
void func_80104328(StgRec *obj);
extern u32 D_801166B4[];
void func_8010489C(StgRec *obj);
void func_801048D8(StgHdlRec *arg0);
extern u32 D_80116790[];
void func_80104A74(StgRec *rec);
void func_8001E6C0(s32 arg0, s32 arg1, s32 arg2);
extern s8 D_800B51B8;
extern u8 D_800B51B9;
extern s32 D_800B51BC;
extern u32 D_800BC7F0;
extern u8 D_801166C0[];
extern u8 D_80116768[];
void func_80104AD4(StgHdlRec *scene);
void func_80104B40(StgHdlRec *scene);
void func_80104CFC(StgHdlRec *arg0);
extern u32 D_80116860[];
void func_80104EBC(StgRec *rec);
u8 *func_8001EAE8(u8 *arg0);
extern u8 D_80116794[];
extern u8 D_801167E8[];
extern u8 D_80116810[];
void func_80104F1C(StgHdlRec *scene);
void func_80104FB4(StgHdlRec *scene);
void func_800322A8(u8 *, s32, s32);
void func_80032488(void *);
void func_8002C8CC(u8 *actor, s32 flags8, s32 div64, s32 top2);
void func_8010D400(StgRec *);
extern u32 D_80116864[];
extern u16 Game_stage;
void func_80105178(StgRec *rec);
void func_801071E0(StgRec *rec);
extern u32 D_80116E28[];
void func_80107B84(ObjHdr *h);
void func_80107F3C(StgRec *rec);
extern u32 D_80116E58[];
void func_80107F5C(StgRec *obj);
extern u8 D_80116E68[][16];
s32 func_8010A44C(s32);
void func_80107F98(StgRec *rec);
s32 func_8010A3AC(s32);
void func_80108008(StgRec *rec);
void func_8010807C(StgRec *rec);
void func_801080E4(StgRec *rec);
extern u32 D_80116EA8[];
void func_80108100(StgRec *obj);
void func_8010813C(StgRec *rec);
extern u8 D_80116F14[][16];
extern u8 D_80116ED4[];
s32 func_8010A45C(u8);
extern u8 D_80116F34[];
void func_80108194(StgRec *rec);
u8 func_8010A4EC(StgRec *, s32, s32);
void func_801082F8(StgRec *rec);
void func_801083DC(StgRec *hdr);
s32 func_80031D5C(s32, s32, s32);
void func_80108404(StgRec *rec);
void func_80108480(StgRec *rec);
void func_801084FC(StgRec *rec);
void func_80108560(StgRec *rec);
void func_80108648(StgRec *rec);
void func_80108704(StgRec *rec);
void func_801087A8(StgRec *rec);
extern u32 D_80116F44[];
void func_801087EC(StgRec *obj);
void func_80108828(StgRec *rec);
extern u8 D_80116F70[][16];
extern u8 D_80116F60[];
void func_8010885C(StgRec *rec);
void func_80108CCC(StgRec *hdr);
void func_80108CF4(StgRec *rec);
void func_80108D9C(StgRec *rec);
extern u32 D_80116FA0[];
void func_80108E28(StgRec *obj);
void func_80108E64(StgRec *rec);
void func_80109288(StgRec *hdr);
void func_801092B0(StgRec *rec);
void func_80109358(StgRec *rec);
void func_801093BC(StgRec *rec);
extern u32 D_8011700C[];
void func_8010940C(StgRec *obj);
void func_80063BC8(s32, s32, s32, s32);
void func_80109448(StgRec *obj);
extern u32 D_80098A58;
extern s8 D_800987B0[];
void func_80109534(StgRec *obj);
void func_80109608(StgRec *rec);
u8 func_801096AC(StgRec *);
void func_80109730(StgRec *obj);
extern u32 D_8011701C[];
void func_801097F4(StgRec *obj);
void func_80109830(StgRec *obj);
void func_8010991C(StgRec *obj);
void func_801099F0(StgRec *obj);
extern u32 D_80117028[];
void func_80109AB4(StgRec *obj);
void func_80109AF0(StgRec *rec);
void func_80109C44(StgRec *rec);
void func_80109C94(StgRec *rec);
extern u32 D_80117040[];
void func_80109CF8(StgRec *obj);
u32 func_8003A13C(void);
void func_80109E94(StgRec *rec);
s32 Camera_move_end_scene_restore(void);
void func_80109F1C(StgRec *rec);
void func_80109FD4(StgRec *rec);
extern u8 D_800B51BA;
void func_8010A02C(StgRec *rec);
extern u32 D_80117054[];
void func_8010A100(StgRec *obj);
void func_8010A13C(StgRec *rec);
void func_8010A224(StgRec *rec);
void func_8010A2A4(StgRec *rec);
void func_8010A344(StgRec *rec);
s32 func_8010A3AC(s32 kind);
s32 func_8010A44C(s32 kind);
s32 func_8010A45C(u8 kind);
extern u8 D_80116DAC[];
s16 func_8010A49C(StgRec *rec, s32 sel);
extern u32 D_80117060[];
void func_8010A594(ObjHdr *h);
extern u32 D_8011706C[];
void func_80051B68(u8 *, s32, s32, u32);
void func_8010A788(StgRec *rec);
void func_8010A8D4(StgRec *rec);
void func_8010A8F4(StgRec *rec);
void func_8001A008(u16 arg0, s32 arg1, s32 arg2);
void func_8001DCD0(u32 arg0);
s32 func_8004B414(u8 *rec);
extern SVECTOR D_801170A4;
extern s16 D_801170A8;
void func_8010AB8C(StgRec *rec);
extern s32 D_801170AC;
void func_8002F9C4(u8 *arg0, u8 *arg1);
void func_800322A8(u8 *arg0, s32 arg1, s32 arg2);
s32 func_80048E6C(u8 *rec);
void func_8010B2CC(StgRec *rec);
void func_8002C8CC(u8 *actor, s32 flags8, s32 div64, s32 top2);
void func_80032488(void *rec);
void func_8010B7DC(StgRec *rec);
s32 func_8001A050(s32, StgPos *);
void func_8010B858(StgRec *rec);
extern u32 D_801170B8[];
void func_8010B930(ObjHdr *h);
typedef struct {
    u8 b[8];
} Bytes8; /* unaligned-capable 8-byte copy unit */
typedef void StgFnV1(StgRec *, s32);
extern u32 D_801170C4[];
void func_8010B96C(ObjHdr *h);
void func_8010BA38(u8 *);
void func_8010C224(u8 *rec, u8 on);
void func_8010C204(u8 *rec, u8 on);
s32 func_8010C3F0(StgRec *rec, u32 *hit);
void func_8010C0B4(StgRec *rec, s32 turn_flags);
void func_8010C13C(StgRec *rec);
void func_8010C37C(StgRec *rec, s32 advance);

/* The same body as st1b func_801054DC (an actor state handler: 0 setup, 1 turn and settle on the ground, 2 wait, 3 add func_80031BEC(player pos, own pos, f56, f64) to f56, 4 and 5 play
 * animations 4 and 3, 6 hold 0x258 above the ground, 8 turn by func_80031D5C). `probe` is the value the probe helper fills in and its consumer reads; its meaning
 * is not read. The actor is unidentified, so it keeps its address name. */
void func_8010BB0C(StgRec *actor, s32 unused) {
    u32 probe;
    s32 turn;
    s32 ground_y;
    s32 ground_y2;
    s32 ground_y3;
    s32 turn_8;
    u32 a4;
    s32 pos_y;
    u8 *sub = (u8 *)actor + 0x348; /* PS1-layout */
    PL_WORK *pl = (PL_WORK *)D_800B51B0;

    switch (actor->f08) {
    case 0:
        func_8010BA38((u8 *)actor);
        func_800322A8((u8 *)actor, 1, 0);
        func_8010C224((u8 *)actor, 0U);
        func_8010C204((u8 *)actor, 1U);
        actor->f08 = 1;
        break;
    case 1:
        actor->f54 = (actor->f54 + *(u16 *)(sub + 0x18)) & 0xFFF; /* PS1-layout */
        actor->f56 = (actor->f56 + *(u16 *)(sub + 0x1A)) & 0xFFF; /* PS1-layout */
        actor->f58 = (actor->f58 + *(u16 *)(sub + 0x1C)) & 0xFFF; /* PS1-layout */
        if (func_8010C3F0(actor, &probe) & 0xFF) { /* & 0xFF kept: without it 40 differing lines, 1088 -> 1084 B */
            return;
        }
        ground_y = func_80048E6C((u8 *)actor);
        actor->pos.y = ground_y;
        actor->f20 = (u32)ground_y << 0x10;
        if (probe != 0) {
            func_8010C0B4(actor, probe);
        }
        func_8010C13C(actor);
        func_80032488(actor);
        if (actor->f09 == 0) {
            actor->f08 = 2;
        } else {
            actor->f09 = actor->f09 - 1;
        }
        break;
    case 2:
        if (actor->f09 == 0xA) {
            func_8010C0B4(actor, 0);
            actor->f08 = 1;
            actor->f09 = rand() & 0x3F;
        }
        func_8010C13C(actor);
        actor->f09 = actor->f09 + 1;
        break;
    case 3:
        turn = (s16)func_80031BEC((SVECTOR *)&pl->pos, (SVECTOR *)&actor->pos, actor->f56, actor->f64); /* (s16) kept: without it 40 differing lines, 1088 -> 1080 B */
        probe = turn;
        actor->f56 = (actor->f56 + turn) & 0xFFF;
        if (func_8010C3F0(actor, &probe) & 0xFF) { /* & 0xFF kept: 38 differing lines, 1088 -> 1084 B */
            return;
        }
        ground_y2 = func_80048E6C((u8 *)actor);
        actor->pos.y = ground_y2;
        actor->f20 = (u32)ground_y2 << 0x10;
        if (probe != 0) {
            func_8010C0B4(actor, probe);
        }
        func_8010C13C(actor);
        goto animate;
    case 4:
        a4 = actor->fA4;
        if (a4 == 0 || a4 == 8) {
            func_8001A050(0x109, &actor->pos);
            func_800322A8((u8 *)actor, 4, 0);
            func_8010C224((u8 *)actor, 1U);
            func_8010C204((u8 *)actor, 1U);
            actor->f46 = -0x100;
            actor->f74 = 1;
            actor->f08 = actor->f08 + 1;
        } else {
            func_80032488(actor);
        }
        if (func_8010C3F0(actor, &probe) & 0xFF) { /* & 0xFF kept: 36 differing lines, 1088 -> 1084 B */
            return;
        }
        ground_y3 = func_80048E6C((u8 *)actor);
        actor->pos.y = ground_y3;
        actor->f20 = (u32)ground_y3 << 0x10;
        if (probe != 0) {
            func_8010C0B4(actor, probe);
        }
        break;
    case 5:
        if (actor->fA7 < 0) {
            func_800322A8((u8 *)actor, 3, 0);
            func_8010C224((u8 *)actor, 1U);
            func_8010C204((u8 *)actor, 0U);
            actor->f08 = actor->f08 + 1;
        } else {
            func_80032488(actor);
        }
        if (func_8010C3F0(actor, &probe) & 0xFF) { /* & 0xFF kept: 34 differing lines, 1088 -> 1084 B */
            return;
        }
        if (probe != 0) {
            func_8010C0B4(actor, probe);
        }
        break;
    case 6:
        actor->f56 = (actor->f56 + *(u16 *)(sub + 0x1A)) & 0xFFF; /* PS1-layout */
        probe = (s16)func_80048E6C((u8 *)actor) - 0x258; /* (s16) kept: without it 33 differing lines, 1088 -> 1080 B */
        pos_y = actor->pos.y;
        if (probe < (u32)pos_y) {
            actor->f46 = -0x100;
        } else if ((u32)pos_y < probe) {
            actor->f46 = 0x40;
        } else {
            actor->f46 = 0;
        }
        if (func_8010C3F0(actor, &probe) & 0xFF) { /* & 0xFF kept: 30 differing lines, 1088 -> 1084 B */
            return;
        }
        if (probe != 0 || (actor->f09 & 0x3F) == 0) {
            func_8010C0B4(actor, probe);
        }
        func_8010C37C(actor, probe);
        actor->f09 = actor->f09 + 1;
        goto animate;
    case 8:
        turn_8 = func_80031D5C(actor->f66, actor->f56, actor->f64);
        probe = turn_8;
        actor->f56 = (actor->f56 + turn_8) & 0xFFF;
        if (turn_8 == 0) {
            actor->f08 = 6;
        }
    animate:
        func_80032488(actor);
        break;
    }
    *(u32 *)sub = 0;
}

s32 func_8010C24C(u8 *);

/* State machine on f08, then func_80051B68(rec, 1, -1, 0) every pass. 0: func_8010BA38(rec), f08++. 1: f08++ once func_8010C24C(rec) returns non-zero.
 * 2: turns f56 toward the player's position (func_80031BEC on the vectors at +0x14 of the record and of the player, with f56 and f64; f56 is advanced
 * by the result, & 0xFFF); when the low halfword of that result is 0 and func_8003A13C() == 0: func_80053A08(0, 0x2A), func_800322A8(rec, 8, 0), f09 = 0, f08++.
 * 3: when mask 0x08000000 of D_80098A58 is clear: Camera_move_end_scene_restore(), f08++. 4: when func_8003A13C() == 0: clears mask 0x40 of the player's fBD,
 * sets mask 0x02 of the player's f00 and goes back to f08 = 1. */
void func_8010BF4C(StgRec *rec, s32 unused) {
    PL_WORK *pl = (PL_WORK *)D_800B51B0;
    s32 turn;

    switch (rec->f08) {
    case 0:
        func_8010BA38((u8 *)rec);
        rec->f08 = rec->f08 + 1;
        break;
    case 1:
        if (func_8010C24C((u8 *)rec) != 0) {
            rec->f08 = rec->f08 + 1;
        }
        break;
    case 2:
        turn = func_80031BEC((SVECTOR *)((u8 *)rec + 0x14) /* PS1-layout */, (SVECTOR *)((u8 *)pl + 0x14) /* PS1-layout */, rec->f56, rec->f64);
        rec->f56 = ((u16)rec->f56 + turn) & 0xFFF;
        if (((u32)turn << 0x10) == 0) {
            if (func_8003A13C() == 0) {
                func_80053A08(0, 0x2A);
                func_800322A8((u8 *)rec, 8, 0);
                rec->f09 = 0;
                rec->f08 = rec->f08 + 1;
            }
        }
        break;
    case 3:
        if (!(D_80098A58 & 0x08000000)) {
            Camera_move_end_scene_restore();
            rec->f08 = rec->f08 + 1;
        }
        break;
    case 4:
        if (func_8003A13C() == 0) {
            pl->fBD = pl->fBD & 0xBF;
            pl->f00 |= 2;
            rec->f08 = 1;
        }
        break;
    }
    func_80051B68((u8 *)rec, 1, -1, 0U);
}

/* Sets three halfwords of the StgSub view at +0x348 (+0x18 = 0, +0x1A = v, +0x1C = 0). v starts as f362. With turn_flags == 0 it becomes
 * (((rand() * scratchpad halfword at +0x2) & 0xF) - 8) * 4; otherwise, with t = turn_flags >> 12: mask 0x01 of t sets v = 0x10, then mask 0x02 of t negates v. */
void func_8010C0B4(StgRec *rec, s32 turn_flags) {
    s32 t;
    s32 sv;
    u32 v;
    u8 *sub;

    v = (u16)rec->f362; /* NEEDED: the plain read is 1 differing line */
    sub = (u8 *)rec + 0x348; /* PS1-layout */
    if (turn_flags == 0) {
        v = (((rand() * *(u16 *)MEMMAP_PTR(SCRATCHPAD(0x2))) & 0xF) - 8) * 4;
    } else {
        t = turn_flags >> 0xC;
        if (t & 1) {
            v = 0x10;
        }
        if (t & 2) {
            sv = (s16)v; /* NEEDED: without the cast 4 differing lines, 136 -> 132 B */
            v = -sv;
        }
    }
    *(s16 *)(sub + 0x18) = 0; /* PS1-layout */
    *(s16 *)(sub + 0x1A) = v; /* PS1-layout */
    *(s16 *)(sub + 0x1C) = 0; /* PS1-layout */
}

s32 func_80030254(u8 *, StgRec *);
/* Picks f08 by the distance dist = func_80030254(player, rec). Below 0x190: f08 = 4. 0x190 to 0x257: f08 = 3, and on entering it func_800322A8(rec, 2, 0),
 * func_8010C224(rec, 0), func_8010C204(rec, 1). From 0x258 on, unless f08 is already 1 or 2: f08 = 1 with func_800322A8(rec, 1, 0), func_8010C224(rec, 0),
 * func_8010C204(rec, 1). */
void func_8010C13C(StgRec *rec) {
    u32 dist;

    dist = func_80030254(D_800B51B0, rec);
    if (dist < 0x258) {
        if (dist < 0x190) {
            if (rec->f08 != 4) {
                rec->f08 = 4;
            }
        } else if (rec->f08 != 3) {
            rec->f08 = 3;
            /* the three calls are repeated in both arms: a shared tail changes the branch layout */
            func_800322A8((u8 *)rec, 2, 0);
            func_8010C224((u8 *)rec, 0);
            func_8010C204((u8 *)rec, 1);
        }
    } else if ((u32)(rec->f08 - 1) >= 2) {
        rec->f08 = 1;
        func_800322A8((u8 *)rec, 1, 0);
        func_8010C224((u8 *)rec, 0);
        func_8010C204((u8 *)rec, 1);
    }
}

/* Sets the byte at +0x107 of rec to 0 when on is non-zero, else to -1. */
void func_8010C204(u8 *rec, u8 on) {
    /* PS1-layout: flag byte at +0x107 of an unidentified record, 0 or -1 */
    if (on) {
        *(s8 *)(rec + 0x107) = 0; /* PS1-layout */
    } else {
        *(s8 *)(rec + 0x107) = -1; /* PS1-layout */
    }
}

/* Sets the flag bytes at +0xFF and +0x103 of the record to 0 when on is non-zero, to -1 when it is 0. */
void func_8010C224(u8 *rec, u8 on) {
    /* PS1-layout: flag bytes at +0xFF and +0x103 of an unidentified record, 0 or -1 */
    if (on) {
        *(s8 *)(rec + 0xFF) = 0; /* PS1-layout */
        *(s8 *)(rec + 0x103) = 0; /* PS1-layout */
    } else {
        *(s8 *)(rec + 0xFF) = -1; /* PS1-layout */
        *(s8 *)(rec + 0x103) = -1; /* PS1-layout */
    }
}

s32 func_80031198(SVECTOR *a, SVECTOR *b);
void Camera_move_start_scene_hold(s32 *, s32, s32, s32);
extern s32 D_800A396C;
extern s32 D_8011CAA8[4];

/* The selection step of func_8010BF4C (state 1): waits until D_800B5334 holds the record's own address, then sets the turn step +0x64 to an eighth of the (positive) angle
 * func_80031BEC measures from the record to the player at the limit 0x800, unbinds the player (+0x184 = 0, bit 2 of +0x00 cleared, bit 0x40 of +0xBD set), copies the record's
 * point +0x180 (y lowered by 0x20) to the camera target D_8011CAA8 and asks Camera_move_start_scene_hold for a 0x100-step camera move facing the record from the player (+0x800), and returns 1;
 * 0 while waiting. */
s32 func_8010C24C(u8 *rec) {
    StgRec *obj = (StgRec *)rec;
    PL_WORK *pl = (PL_WORK *)D_800B51B0;
    s32 turn;

    if (pl->f184 == PS1_A(obj)) {
        /* codegen: the angle is a halfword the original sign-extends after each call (sll/sra 16, stgturn.h); without the (s16) casts the sign test, the negation and the
         * arithmetic shift change (5, 9 and 6 lines, 304 -> 300/296/300 bytes). The call is repeated in each arm as the original does (one call per arm). */
        if ((s16)func_80031BEC((SVECTOR *)&obj->pos, (SVECTOR *)&pl->pos, obj->f56, 0x800) < 0) {
            turn = (u32)-(s16)func_80031BEC((SVECTOR *)&obj->pos, (SVECTOR *)&pl->pos, obj->f56, 0x800) >> 3;
        } else {
            /* codegen: (s16) kept, the original shifts the sign-extended halfword (sll 16, sra 19); without it 6 lines change, 304 -> 300 bytes */
            turn = (s16)func_80031BEC((SVECTOR *)&obj->pos, (SVECTOR *)&pl->pos, obj->f56, 0x800) >> 3;
        }
        obj->f64 = turn;
        pl->f184 = 0;
        pl->f00 &= 0xFD;
        pl->fBD |= 0x40;
        D_8011CAA8[0] = obj->f180[0].vx;
        D_8011CAA8[1] = obj->f180[0].vy - 0x20;
        D_8011CAA8[2] = obj->f180[0].vz;
        Camera_move_start_scene_hold(D_8011CAA8, 0x100, func_80031198((SVECTOR *)&pl->pos, (SVECTOR *)&obj->pos) + 0x800, D_800A396C);
        return 1;
    }
    return 0;
}

/* When advance != 0: f0C++; once (s8)f0C reaches 0x3D it is reset to 0, f08 = 8 and f66 = (f56 + (rand() & 0x3F) + 0x7D0) & 0xFFF. */
void func_8010C37C(StgRec *rec, s32 advance) {
    s32 r;

    if (advance != 0) {
        rec->f0C++;
        if ((s8)rec->f0C >= 0x3D) {
            rec->f0C = 0;
            r = (rand() & 0x3F) + 0x7D0;
            rec->f08 = 8;
            rec->f66 = (rec->f56 + r) & 0xFFF;
        }
    }
}

s32 func_80048DAC(StgPos *);
/* func_8002FEA4(rec, f44, f46, 0). When func_80048DAC(&pos) is non-zero the record is freed with func_80031824 and 1 is returned. Otherwise
 * *hit = func_8004B414(rec) and 0 is returned. */
s32 func_8010C3F0(StgRec *rec, u32 *hit) {
    func_8002FEA4((u8 *) rec, (s32) rec->f44, (s32) rec->f46, 0);
    if (func_80048DAC(&rec->pos) != 0) {
        func_80031824((u8 *) rec);
        return 1;
    }
    *hit = func_8004B414((u8 *) rec);
    return 0;
}

void func_800334C4(u8 *);
/* f46 += 4 and f54 += 0x20 (f54 is capped at 0x400), then func_80032538(rec) and func_800334C4(rec). */
void func_8010C460(StgRec *rec) {
    /* both sums are read into locals first: the plain `f54 += 0x20` form reloads f54 and moves the f46 load after it */
    s16 step = rec->f46 + 4;
    s16 ang = rec->f54 + 0x20;

    rec->f54 = ang;
    rec->f46 = step;
    if (ang > 0x400) {
        rec->f54 = 0x400;
    }
    func_80032538(rec);
    func_800334C4((u8 *)rec);
}

extern u32 D_801170CC[];
/* Copies pos, fix and rot to pos2, fix2 and rot2, then calls D_801170CC[f08](rec). */
void func_8010C4C4(StgRec *rec) {
    ((StgMove *)rec)->pos2 = ((StgMove *)rec)->pos;
    ((StgMove *)rec)->fix2 = ((StgMove *)rec)->fix;
    ((StgMove *)rec)->rot2 = ((StgMove *)rec)->rot;
    PS1_FN(StgFn, D_801170CC[rec->f08])(rec);
}

/* Set-up: func_8010BA38(rec); func_800322A8(rec, 3, rand() & 3); func_8010C224(rec, 1); func_8010C204(rec, 0); f08++; f46 = -0x10; f74 = 1;
 * pos.y -= 0x50 with f20 = pos.y << 16; func_8001A050(0x109, &pos). */
void func_8010C560(StgRec *rec) {
    u16 new_y;
    u8 next_step; /* codegen: a byte copy of f08 + 1 (addiu, then sb); an s32 or u32 local changes 8 lines */

    func_8010BA38((u8 *)rec);
    func_800322A8((u8 *) rec, 3, rand() & 3);
    func_8010C224((u8 *) rec, 1U);
    func_8010C204((u8 *) rec, 0U);
    next_step = rec->f08 + 1;
    rec->f46 = -0x10;
    rec->f74 = 1;
    new_y = rec->pos.y - 0x50;
    rec->pos.y = new_y;
    rec->f20 = (u32) new_y << 0x10;
    rec->f08 = next_step;
    func_8001A050(0x109, &rec->pos);
}

/* Frees the record (func_80031824) when pos.y is below func_80048E6C(rec) - 0x7D0. f46 -= 0x10; then func_8010C3F0(rec, &sp10), and when that returns 0
 * func_80032488(rec). */
void func_8010C5F4(StgRec *r) {
    u32 lim_word;
    u32 lim;

    lim = (s16) func_80048E6C((u8 *)r) - 0x7D0; /* NEEDED: the return halfword; without the cast 2 differing lines, 120 -> 112 B */
    lim_word = lim;
    if ((u32) r->pos.y < lim) {
        func_80031824((u8 *)r);
    }
    r->f46 = r->f46 - 0x10;
    if (!(func_8010C3F0(r, &lim_word) & 0xFF)) { /* NEEDED: the return byte; without the mask 1 differing line, 120 -> 116 B */
        func_80032488(r);
    }
}

extern u32 D_801170E0[];

/* Runs the state handler of a stage record: calls the function that the table D_801170E0 holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void func_8010C66C(ObjHdr *hdr) {
    StgRec *obj = (StgRec *)hdr;
    PS1_FN(StgFn, D_801170E0[obj->f08])(obj);
}

typedef struct {
    s32 a, b, c, d;
} Quad4;
PS1_LAYOUT(Quad4, 0x10);
extern u8 D_801170F8[];
extern Quad4 D_8011CAB8[];
void func_8002FFC4(s16 *pos, s32 *fix, s32 ang, s32 a, s32 b, s32 c);
void func_8010C7E8(StgRec *rec);

/* Init step of the stage object: flag bit 1, its stage-bank entry (keyed by f03 when that is set), the words +0x158/+0x15C, the sub-record at +0x348
 * cleared, the fixed-point position (+0x1C) copied to D_8011CAB8 and the position (+0x14) to +0x354, both handed to func_8002FFC4 with the turn f56 and
 * 0x100; f6E, fB0, fB2 = 0x80, f78 = D_801170F8, the words +0x10, +0x44, +0x48 and f54/f58 cleared, state 1; then func_800322A8 and the per-frame
 * step func_8010C7E8. */
void func_8010C6A8(StgRec *rec) {
    StgTail348 *sub;

    rec->f00 |= 2;
    sub = (StgTail348 *)((u8 *)rec + 0x348); /* PS1-layout */
    if (rec->f03 != 0) {
        func_8002F9C4((u8 *)rec, &rec->f03);
    } else {
        func_8002F9C4((u8 *)rec, 0);
    }
    rec->f158 = 0x021A021A;
    STG_SET_SCALEZ_COLOUR(rec, 0x21A, 0);
    rec->f15E = 0x4210;
    sub->flags = 0;
    STG_SET_HALF_PAIR(sub->f4, sub->f6, 0, 0);
    D_8011CAB8[0] = *(Quad4 *)((u8 *)rec + 0x1C); /* PS1-layout */
    *(Bytes8 *)((u8 *)sub + 0xC) = *(Bytes8 *)((u8 *)rec + 0x14); /* PS1-layout */
    func_8002FFC4((s16 *)((u8 *)sub + 0xC), &D_8011CAB8[0].a, rec->f56, 0x100, 0, 0); /* PS1-layout */
    rec->f6E = 0x80;
    rec->fB0 = 0x80;
    rec->fB2 = 0x80;
    rec->f78 = PS1_A(D_801170F8);
    rec->f54 = 0;
    rec->f58 = 0;
    STG_SET_HALF_PAIR(rec->f44, rec->f46, 0, 0);
    STG_SET_HALF_PAIR(rec->f48, rec->f4A, 0, 0);
    rec->f10 = 0;
    rec->f08 = 1;
    rec->f09 = 0;
    STG_SET_BYTE_PAIR(rec->state, rec->f0B, 0, 0);
    func_800322A8((u8 *)rec, 0, 0);
    func_8010C7E8(rec);
}

extern u32 D_801170EC[];
void func_80051B68(u8 *, s32, s32, u32);

/* Per-frame update like func_8010A788, with the handler table D_801170EC and the final call func_80051B68(rec, 3, -1, 0): fAD = fAC; pos2/fix2/rot2 = pos/fix/rot;
 * f15E = 0x4210; the halfword at +0x34A = rand(); calls the handler that D_801170EC holds at f09. When mask 0x01 of the StgSub flags at +0x348 is set, f09 and the halfword at state (state and f0B)
 * are cleared and mask 0x01 is dropped. Then, if fAC changed since the copy: func_800322A8(rec, fAC, 0), else func_80032488(rec). With f00 mask 0x02 set:
 * func_8002C8CC(rec, 0x30, 0x200, 0).
 * FUNCTIONAL: this C was MATCHING with a hand-written cast halfword store of rand() at +0x34A over the byte fields sub.f2 and sub.cnt (no halfword field exists); the real field, `rec->sub.f2 = rand();`, gives 1 differing line (sb vs sh).
 * Kept as the PC body, the PS1 build is INCLUDE_ASM. Its byte identity at commit 6011cbf0b is the equivalence proof. */
#ifdef NON_MATCHING
void func_8010C7E8(StgRec *rec) {
    /* device: cast halfword store over the byte fields sub.f2 / sub.cnt, refused */
    u8 anim;

    rec->fAD = rec->fAC;
    ((StgMove *)rec)->pos2 = ((StgMove *)rec)->pos;
    ((StgMove *)rec)->fix2 = ((StgMove *)rec)->fix;
    ((StgMove *)rec)->rot2 = ((StgMove *)rec)->rot;
    rec->f15E = 0x4210;
    *(s16 *)((u8 *)rec + 0x34A) = rand(); /* PS1-layout */
    PS1_FN(StgFn, D_801170EC[rec->f09])(rec);
    if (((StgSub *)((u8 *)rec + 0x348))->flags & 1) { /* PS1-layout: StgSub view at +0x348 */
        rec->f09 = 0;
        STG_SET_BYTE_PAIR(rec->state, rec->f0B, 0, 0);
        ((StgSub *)((u8 *)rec + 0x348))->flags = ((StgSub *)((u8 *)rec + 0x348))->flags & 0xFFFE; /* PS1-layout: StgSub view at +0x348 */
    }
    anim = rec->fAC;
    if (rec->fAD != anim) {
        func_800322A8((u8 *)rec, (s32) anim, 0);
    } else {
        func_80032488(rec);
    }
    if (rec->f00 & 2) {
        func_8002C8CC((u8 *)rec, 0x30, 0x200, 0);
    }
    func_80051B68((u8 *)rec, 3, -1, 0);
}
#else
INCLUDE_ASM("asm/us/ovl/st03/nonmatchings/text_8010BB0C", func_8010C7E8);
#endif

/* Hands the record `rec` back to the 0x3C0-byte actor pool at D_8009F108: one call of func_80031824, which marks its slot for deferred release (a pending bit, masked by the in-use word) and clears its first byte; func_80031AA4 frees the slot later. */
void func_8010C934(StgRec *rec) {
    func_80031824((u8 *)rec);
}

/* When state is 0: state = 1 and fAC = 0. */
void func_8010C954(StgRec *rec) {
    if (rec->state == 0) {
        rec->state++;
        rec->fAC = 0;
    }
}

u8 *func_80036294(s32 arg);
void func_8002FEA4(u8 *arg0, s32 arg1, s32 arg2, s32 arg3);

/* A two-state approach step: state 0 steps to 1, sets +0xAC = 1, the speed +0x44 = 0x2C and the turn step +0x64 = 0x20 and copies the position of the object func_80036294
 * finds for the id +0x0C into the target +0x354; state 1 (and the fresh state 0) turns the heading +0x56 toward the target by func_80031BEC's angle, moves by the speed
 * (func_8002FEA4), plays sound 0x10A while the animation byte +0xA6 is 1 and, once the squared x/z distance to the target is under 0x800, stops (+0xAC, +0x44, +0x64 = 0),
 * steps to state 2 and sets scene flag 0x606. Other states do nothing. */
void func_8010C974(StgRec *r) {
    u8 st; /* codegen: a byte copy of the state (lbu, then andi for the widened compares); an s32 or u32 local changes 9 lines and shrinks the function from 324 to 316 bytes */
    s32 state;
    s32 turn;
    s32 dx;
    s32 dz;
    u8 *target;

    st = r->state;
    state = st; /* codegen: the compares use a widened signed copy of the byte (andi, then slti); comparing the u8 itself gives sltiu */
    if (state != 1) { /* codegen: the two-case switch is written as the compare chain the original dispatch produces (mode 1 first, then the range, then mode 0) */
        if (state >= 2) {
            return;
        }
        if (state != 0) {
            return;
        }
        r->state = st + 1;
        r->fAC = 1;
        r->f44 = 0x2C;
        r->f64 = 0x20;
        target = func_80036294(r->f0C);
        *(Bytes8 *)&r->f354 = *(Bytes8 *)(target + 0x14); /* PS1-layout */
    }
    turn = func_80031BEC((SVECTOR *)&r->pos, (SVECTOR *)&r->f354, r->f56, r->f64);
    r->f56 = (r->f56 + turn) & 0xFFF;
    func_8002FEA4((u8 *)r, r->f44, 0, 0);
    if (r->fA6 == 1) {
        func_8001A008(0x10A, 0, 0);
    }
    dx = r->pos.x - r->f354.x;
    dz = r->pos.z - r->f354.z;
    if (dx * dx + dz * dz < 0x800) {
        r->fAC = 0;
        r->f44 = 0;
        r->f64 = 0;
        r->state++;
        func_8001DA8C(0x606);
    }
}

/* State machine on state, the same as func_8010A914. 0: state++, fAC = 0, falls into 1. 1: when D_80098A58 has mask 0x200000 set, fAC = 8 and state++
 * (it returns either way). 2: when fA7 is negative, state goes back to 1 and fAC = 0. */
void func_8010CAB8(StgRec *r) {
    u8 st;

    st = r->state;
    switch (st) {
    case 0:
        r->state = st + 1;
        r->fAC = 0;
        /* fallthrough */
    case 1:
        if (D_80098A58 & 0x200000) {
            r->fAC = 8;
            r->state = r->state + 1;
        }
        return;
    case 2:
        if (r->fA7 < 0) {
            r->state = st - 1;
            r->fAC = 0;
        }
        break;
    }
}

s32 func_8001A050(s32 id, StgPos *pos);

/* Switch on f08. 0: f00 |= 2, func_8002F9C4(rec, NULL), f158 = 0x021A021A, the word at f15C = 0x21A, f15E = 0x4210; f78, f10, f44, f46, f48, f4C, f4E, f50 = 0;
 * func_800322A8(rec, (s8)f0E, 0); f0D = 0; f08++. 1: when f44 != 0: func_8001A050(0x10B, &pos) only when mask 0x7 of the scratchpad halfword at +0x2 is clear, and func_8002FEA4(rec, f44, 0, 0) each time;
 * then with f0D == 0 func_80032488(rec), otherwise func_800322A8(rec, (s8)f0E, 0) and f0D = 0; then always func_8002C8CC(rec, 0x30, 0x200, 0). */
void func_8010CB4C(ObjHdr *rec) {
    switch (((StgRec *)rec)->f08) {
    case 0:
        ((StgRec *)rec)->f00 |= 2;
        func_8002F9C4((u8 *)rec, NULL);
        ((StgRec *)rec)->f158 = 0x021A021A;
        STG_SET_SCALEZ_COLOUR((StgRec *)rec, 0x21A, 0);
        ((StgRec *)rec)->f78 = 0;
        ((StgRec *)rec)->f10 = 0;
        ((StgRec *)rec)->f15E = 0x4210;
        ((StgRec *)rec)->f44 = 0;
        ((StgRec *)rec)->f46 = 0;
        ((StgRec *)rec)->f48 = 0;
        ((StgRec *)rec)->f4C = 0;
        ((StgRec *)rec)->f4E = 0;
        ((StgRec *)rec)->f50 = 0;
        func_800322A8((u8 *)rec, (s32)(s8)((StgRec *)rec)->f0E, 0);
        ((StgRec *)rec)->f0D = 0;
        ((StgRec *)rec)->f08++;
        break;
    case 1:
        if (((StgRec *)rec)->f44 != 0) {
            if (!(*(u16 *)MEMMAP_PTR(SCRATCHPAD(0x2)) & 7)) {
                func_8001A050(0x10B, &((StgRec *)rec)->pos);
            }
            func_8002FEA4((u8 *)rec, (s32)((StgRec *)rec)->f44, 0, 0);
        }
        if (((StgRec *)rec)->f0D == 0) {
            func_80032488(rec);
        } else {
            func_800322A8((u8 *)rec, (s32)(s8)((StgRec *)rec)->f0E, 0);
            ((StgRec *)rec)->f0D = 0;
        }
        func_8002C8CC((u8 *)rec, 0x30, 0x200, 0);
        break;
    }
}

void func_8010CD68(u8 *);
/* Per-frame update like func_8010AEEC with func_8010CD68(rec) as the step: copies 8 bytes from +0x14 to +0x2C, 16 bytes from +0x1C to +0x34 and 8 bytes from +0x54 to +0x5C,
 * calls func_8010CD68(rec), with f00 mask 0x02 set func_8002C8CC(rec, 0x30, 0x200, 0); on the first pass (f09 == 0) it only does f09++, afterwards func_80032488(rec). */
void func_8010CC94(ObjHdr *obj) {
    u8 *r = (u8 *)obj;

    *(Bytes8 *)(r + 0x2C) = *(Bytes8 *)(r + 0x14); /* PS1-layout */
    *(Quad4 *)(r + 0x34) = *(Quad4 *)(r + 0x1C); /* PS1-layout */
    *(Bytes8 *)(r + 0x5C) = *(Bytes8 *)(r + 0x54); /* PS1-layout */
    func_8010CD68(r);
    if (((StgRec *)obj)->f00 & 2) {
        func_8002C8CC(r, 0x30, 0x200, 0);
    }
    if (((StgRec *)obj)->f09 != 0) {
        func_80032488(r);
    } else {
        ((StgRec *)obj)->f09++;
    }
}
