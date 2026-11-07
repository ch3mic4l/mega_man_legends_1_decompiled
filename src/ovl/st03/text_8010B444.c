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
#include "psyq/libgpu.h"
#include "actorhelpers.h"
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
void func_8002C8CC(u8 *actor, s32 flags8, s32 div64, s32 top2);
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
void func_8001F158(void);
extern u8 D_800C4C48[];
extern u8 D_800C4C51;
extern u32 D_800C4C6C[]; /* main's table of actor addresses */
void func_8010B63C(StgRec *arg0);

/* The step of the scene actor's cutscene script, by f08: 0 sets the record up (func_8010B63C) and turns it toward the first actor of D_800C4C6C;
 * 1, 4 and 6 (1 and 6 once the scene byte D_800C4C51 reaches 3 / 7) start animation 8 and print message 0xB5 / 0xB7 / 0xB9; 3 (at D_800C4C51 == 5) turns
 * it toward the player; 2, 5 and 7 wait for the message window flag 0x08000000 of D_80098A58 to clear and advance the script (func_8001F158); 8 resets
 * the record (f0C = 0x5C) once the scene byte D_800C4C48 is 0. func_80051B68 runs in every step. */
void func_8010B444(u8 *rec) {
    StgRec *obj = (StgRec *)rec;
    PL_WORK *pl = (PL_WORK *)D_800B51B0;
    /* unused frame slot shared with the sibling functions func_8010CD68 (in this unit): the same 40 B frame, registers saved at sp+32/36, unused local area sp+16..31 */
    s32 pad[4]; /* unused: the original's frame is 16 bytes larger than the locals need */

    switch (obj->f08) {
    case 0:
        func_8010B63C(obj);
        obj->f08 += 1;
        obj->f56 = (u16)obj->f56 + func_80031BEC((SVECTOR *)&obj->pos, (SVECTOR *)&PS1_P(StgRec, D_800C4C6C[0])->pos, obj->f56, 0x800);
        break;
    case 1:
        if (D_800C4C51 != 3) {
            break;
        }
        func_800322A8((u8 *)obj, 8, 0);
        func_80053A08(0, 0xB5);
        obj->f09 = 0;
        obj->f08 += 1;
        break;
    case 3:
        if (D_800C4C51 != 5) {
            break;
        }
        obj->f56 = (u16)obj->f56 + func_80031BEC((SVECTOR *)&obj->pos, (SVECTOR *)&pl->pos, obj->f56, 0x800);
        obj->f08++; /* `++`, not `+= 1`: the latter loads f08 after f56 (3 lines) */
        break;
    case 4:
        func_800322A8((u8 *)obj, 8, 0);
        func_80053A08(0, 0xB7);
        obj->f09 = 0;
        obj->f08 += 1;
        break;
    case 6:
        if (D_800C4C51 != 7) {
            break;
        }
        func_800322A8((u8 *)obj, 8, 0);
        func_80053A08(0, 0xB9);
        obj->f09 = 0;
        obj->f08 += 1;
        break;
    case 2:
    case 5:
    case 7:
        if (D_80098A58 & 0x08000000) {
            break;
        }
        func_8001F158();
        obj->f08 += 1;
        break;
    case 8:
        if (D_800C4C48[0] != 0) {
            break;
        }
        obj->f0B = 0;
        obj->state = 0;
        obj->f09 = 0;
        obj->f08 = 0;
        obj->f0C = 0x5C;
        obj->f0F = 0;
        obj->f0E = 0;
        obj->f0D = 0;
        obj->f04 = 0;
        break;
    }
    func_80051B68((u8 *)obj, 1, -1, 0);
}

/* Set-up: f64 = 0x80, f00 |= 2, func_8002F9C4(rec, rec + 3), f158 = 0x02000200, the word at f15C = 0x200, f15E = 0x4210, f78 = 0. pos.y = func_80048E6C(rec)
 * and f20 = that value << 16; f6E, fB0, fB2 = 0; func_800322A8(rec, 0, 0); f09 = 0. */
#ifdef NON_MATCHING
void func_8010B63C(StgRec *rec) {
    s32 py;

    rec->f64 = 0x80;
    rec->f00 |= 2;
    func_8002F9C4((u8 *)rec, (u8 *)rec + 3); /* PS1-layout */
    rec->f158 = 0x02000200;
    /* device: cast word store at +0x15C, refused 2026-11-04 */
    *(u32 *)((u8 *)rec + 0x15C) = 0x200; /* PS1-layout */
    rec->f15E = 0x4210;
    rec->f78 = 0;
    py = func_80048E6C((u8 *)rec);
    rec->pos.y = py;
    rec->f20 = (u32)py << 0x10;
    rec->f6E = 0;
    rec->fB0 = 0;
    rec->fB2 = 0;
    func_800322A8((u8 *)rec, 0, 0);
    rec->f09 = 0;
}
#else
INCLUDE_ASM("asm/us/ovl/st03/nonmatchings/text_8010B444", func_8010B63C);
#endif

/* Places the record at its start: f03 = 1, f00 |= 2, motion block cleared, colour words set, facing 0x800 (rot2 = rot),
 * position (-0x9C0, -1, -0x5277) with fix = fix2 = pos << 16, then frame setup, animation 0 and the next f08 step.
 * `m` is the StgMove view of the same record. */
#ifdef NON_MATCHING
void func_8010B6D0(StgRec *rec) {
    StgMove *m = (StgMove *)rec;

    rec->f03 = 1;
    /* device: cast word store at +0x15C, refused 2026-11-04 */
    *(u32 *)((u8 *)rec + 0x15C) = 0x200; /* PS1-layout */
    rec->f158 = 0x02000200;
    *(u32 *)((u8 *)rec + 0x64) = 0; /* PS1-layout */
    *(u32 *)&m->rot.x = 0; /* PS1-layout */
    *(u32 *)&m->rot.z = 0; /* PS1-layout */
    m->ang.x = 0;
    m->ang.y = 0;
    *(u32 *)((u8 *)rec + 0x64) = 0; /* PS1-layout: the original stores this word twice */
    rec->f70 = 0;
    *(u32 *)((u8 *)rec + 0x74) = 0; /* PS1-layout */
    m->rot.y = 0x800;
    rec->f00 |= 2;
    m->rot2 = m->rot;
    m->pos.x = -0x9C0;
    m->pos.y = -1;
    m->pos.z = -0x5277;
    rec->f15E = 0x4210;
    m->fix.x = m->fix2.x = (u32)m->pos.x << 0x10;
    m->fix.z = m->fix2.z = (u32)m->pos.z << 0x10; /* z before y (Q3); in x, y, z order 6 lines differ (score 30) */
    m->fix.y = m->fix2.y = (u32)m->pos.y << 0x10;
    func_8002F9C4((u8 *)rec, (u8 *)rec + 3); /* PS1-layout */
    func_800322A8((u8 *)rec, 0, 0);
    rec->f08 = rec->f08 + 1;
}
#else
INCLUDE_ASM("asm/us/ovl/st03/nonmatchings/text_8010B444", func_8010B6D0);
#endif

void func_8002C8CC(u8 *actor, s32 flags8, s32 div64, s32 top2);
void func_80032488(void *rec);
void func_80051B68(u8 *, s32, s32, u32);

/* When D_800B51C8[0] is below -0x5153: func_8001DDE4(0x1F) and f08++. Every pass then calls func_80032488(rec), func_8002C8CC(rec, 0x30, 0x200, 0) and
 * func_80051B68(rec, 1, -1, 0). */
void func_8010B7DC(StgRec *rec) {
    if (D_800B51C8[0] < -0x5153) {
        func_8001DDE4(0x1F);
        rec->f08 = rec->f08 + 1;
    }
    func_80032488(rec);
    func_8002C8CC((u8 *)rec, 0x30, 0x200, 0);
    func_80051B68((u8 *)rec, 1, -1, 0);
}

s32 func_8001A050(s32, StgPos *);

/* When f44 != 0: every 8th frame (scratchpad halfword at +0x2, low three bits clear) func_8001A050(0x10D, &pos); then func_8002FEA4(rec, f44, 0, 0), and
 * pos.y = func_80048E6C(rec) with f20 = pos.y << 16. When f44 == 0: func_80051B68(rec, 1, -1, 0). Then, with f0D == 0, func_80032488(rec); otherwise
 * func_800322A8(rec, (s8)f0E, 0) and f0D = 0. Always ends with func_8002C8CC(rec, 0x30, 0x200, 0). */
void func_8010B858(StgRec *rec) {
    s32 temp;

    if (rec->f44 != 0) {
        if (!(*(u16 *)MEMMAP_PTR(SCRATCHPAD(0x2)) & 7)) {
            func_8001A050(0x10D, &rec->pos);
        }
        func_8002FEA4((u8 *)rec, rec->f44, 0, 0);
        temp = func_80048E6C((u8 *)rec);
        rec->pos.y = temp;
        rec->f20 = (u32)temp << 16;
    } else {
        func_80051B68((u8 *)rec, 1, -1, 0);
    }
    if (rec->f0D == 0) {
        func_80032488(rec);
    } else {
        func_800322A8((u8 *)rec, (s8)rec->f0E, 0);
        rec->f0D = 0;
    }
    func_8002C8CC((u8 *)rec, 0x30, 0x200, 0);
}

extern u32 D_801170B8[];

/* Runs the state handler of a stage record: calls the function that the table D_801170B8 holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void func_8010B930(ObjHdr *hdr) {
    StgRec *obj = (StgRec *)hdr;
    PS1_FN(StgFn, D_801170B8[obj->f08])(obj);
}

typedef struct {
    u8 b[8];
} Bytes8; /* unaligned-capable 8-byte copy unit */

typedef void StgFnV1(StgRec *, s32);

extern u32 D_801170C4[];

/* Per-frame update: copies 8 bytes from +0x14 to +0x2C, fix to fix2 (all four words) and 8 bytes from +0x54 to +0x5C, calls the handler that the table
 * D_801170C4 holds at f03 (second argument fix.w), and with f00 mask 0x02 set func_8002C8CC(rec, 0xC, 0x200, 0). */
void func_8010B96C(ObjHdr *h) {
    StgRec *rec = (StgRec *)h;
    StgMove *m = (StgMove *)rec;
    s32 fix_w;

    *(Bytes8 *)((u8 *)rec + 0x2C) /* PS1-layout */ = *(Bytes8 *)((u8 *)rec + 0x14) /* PS1-layout */;
    m->fix2.x = m->fix.x;
    m->fix2.y = m->fix.y;
    m->fix2.z = m->fix.z;
    fix_w = m->fix.w;
    m->fix2.w = fix_w;
    *(Bytes8 *)((u8 *)rec + 0x5C) /* PS1-layout */ = *(Bytes8 *)((u8 *)rec + 0x54) /* PS1-layout */;
    PS1_FN(StgFnV1, D_801170C4[rec->f03])(rec, fix_w);
    if (rec->f00 & 2) {
        func_8002C8CC((u8 *)rec, 0xC, 0x200, 0);
    }
}

extern u8 D_801170D4[];
/* Set-up: f54 = f58 = 0, f64 = 0x40, f00 |= 2, func_8002F9C4(rec, NULL), f158 = 0x02000200, the word at f15C = 0x200, f15E = 0x4210, f78 = the address of D_801170D4.
 * pos.y = func_80048E6C(rec) and f20 = that value << 16. f360 = 0xA, f44 = 0x80, the word at f354 = 0x80; f6E, fB0, fB2, f10, f362, f364, f74, the two words of sub,
 * f46, f48 and the word at +0x350 are cleared, f09 = 0, f0C = 0. */
#ifdef NON_MATCHING
void func_8010BA38(u8 *rec) {
    StgRec *obj = (StgRec *)rec;
    s32 h;

    obj->f54 = 0;
    obj->f58 = 0;
    obj->f64 = 0x40;
    obj->f00 |= 2;
    func_8002F9C4((u8 *)obj, NULL);
    obj->f158 = 0x02000200;
    /* device: cast word store at +0x15C, refused 2026-11-04 */
    *(u32 *)((u8 *)obj + 0x15C) = 0x200; /* PS1-layout; word store over the halfword pair, f15E is written next; matching: the word store then the overlapping f15E store; combining them into the final value changes the code */
    obj->f15E = 0x4210;
    obj->f78 = PS1_A(D_801170D4);
    h = func_80048E6C((u8 *)obj);
    obj->pos.y = h;
    obj->f20 = (u32)(s32)(s16)h << 0x10;
    obj->f360 = 0xA;
    obj->f44 = 0x80;
    obj->f6E = 0;
    obj->fB0 = 0;
    obj->fB2 = 0;
    obj->f10 = 0;
    obj->f362 = 0;
    obj->f364 = 0;
    obj->f74 = 0;
    *(u32 *)&obj->sub = 0;
    *(u32 *)&obj->sub.f4 = 0;
    obj->f46 = 0;
    obj->f48 = 0;
    *(u32 *)((u8 *)obj + 0x350) = 0; /* PS1-layout */
    *(u32 *)&obj->f354 = 0x80;
    obj->f09 = 0;
    obj->f0C = 0;
}
#else
INCLUDE_ASM("asm/us/ovl/st03/nonmatchings/text_8010B444", func_8010BA38);
#endif
