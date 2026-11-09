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
void func_8010D400(StgRec *rec);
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
extern u32 D_800B5334;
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
void func_8010C204(u8 *rec, u8 on);
void func_8010C224(u8 *rec, u8 on);
extern u32 D_801170CC[];
void func_8010C4C4(StgRec *rec);
extern u32 D_801170E0[];
void func_8010C66C(ObjHdr *h);
extern u32 D_801170EC[];
void func_8010C7E8(StgRec *rec);
void func_8010C934(StgRec *rec);
void func_8010C954(StgRec *rec);
s32 func_8001A050(s32 id, StgPos *pos);
void func_8010CB4C(ObjHdr *rec);
void func_8001F158(void);
void func_8010D020(StgRec *rec);
void func_8010D0B4(StgRec *rec);
extern u8 D_800C4C51;

/* State machine on f08; func_80051B68(rec, 1, -1, 0) every pass. 0: func_8010D020(rec), func_800322A8(rec, 1, 0), f09 = 0, state = 0x46, f08++.
 * 1: func_8002FEA4(rec, 0x50, 0, 0), func_8010D0B4(rec), state--; at 0: func_800322A8(rec, 8, 0), func_80053A08(0, 0xB1), f09 = 0, f08++.
 * 2: when mask 0x08000000 of D_80098A58 is clear: func_800322A8(rec, 8, 0), func_80053A08(0, 0xB2), f09 = 0, f08++.
 * 3 and 5: when that mask is clear: func_8001F158(), f08++. 4: when D_800C4C51 == 2: func_800322A8(rec, 8, 0), func_80053A08(0, 0xB4), f09 = 0, f08++.
 * 6: the same with D_800C4C51 == 4 and sound 0xB6. 7: when that mask is clear: func_800322A8(rec, 1, 0), f09 = 0, state = 0x3C, f08++.
 * 8: turns f56 toward 0x834 (func_80031D5C with f56 and f64; f56 is advanced by the result, & 0xFFF), f08++ when that result is 0, and falls into 9.
 * 9: func_8002FEA4(rec, 0x50, 0, 0), func_8010D0B4(rec), state--; at 0: func_8001F158(), f08 = 0xA. 10: func_80031824(rec). */
void func_8010CD68(u8 *rec) {
    /* unused frame slot shared with the sibling functions func_8010B444 (in this unit): the same 40 B frame, registers saved at sp+32/36, unused local area sp+16..31 */
    s32 pad[4]; /* unused: the original frame is 16 bytes larger (matching form) */
    s16 step;

    switch (((StgRec *)rec)->f08) {
    case 0:
        func_8010D020((StgRec *)rec);
        func_800322A8(rec, 1, 0);
        ((StgRec *)rec)->f09 = 0;
        ((StgRec *)rec)->state = 0x46;
        ((StgRec *)rec)->f08++;
        break;
    case 1:
        func_8002FEA4(rec, 0x50, 0, 0);
        func_8010D0B4((StgRec *)rec);
        ((StgRec *)rec)->state--;
        if (((StgRec *)rec)->state == 0) {
            func_800322A8(rec, 8, 0);
            func_80053A08(0, 0xB1);
            ((StgRec *)rec)->f09 = 0;
            ((StgRec *)rec)->f08++;
        }
        break;
    case 2:
        if (!(D_80098A58 & 0x08000000)) {
            func_800322A8(rec, 8, 0);
            func_80053A08(0, 0xB2);
            ((StgRec *)rec)->f09 = 0;
            ((StgRec *)rec)->f08++;
        }
        break;
    case 3: /* cases 3 and 5 stay separate copies: one shared body (grouped labels) shrinks the function from 696 to 608 bytes */
        if (!(D_80098A58 & 0x08000000)) {
            func_8001F158();
            ((StgRec *)rec)->f08++;
        }
        break;
    case 4:
        if (D_800C4C51 == 2) {
            func_800322A8(rec, 8, 0);
            func_80053A08(0, 0xB4);
            ((StgRec *)rec)->f09 = 0;
            ((StgRec *)rec)->f08++;
        }
        break;
    case 5: /* a copy of case 3, kept separate for the match */
        if (!(D_80098A58 & 0x08000000)) {
            func_8001F158();
            ((StgRec *)rec)->f08++;
        }
        break;
    case 6:
        if (D_800C4C51 == 4) {
            func_800322A8(rec, 8, 0);
            func_80053A08(0, 0xB6);
            ((StgRec *)rec)->f09 = 0;
            ((StgRec *)rec)->f08++;
        }
        break;
    case 7:
        if (!(D_80098A58 & 0x08000000)) {
            func_800322A8(rec, 1, 0);
            ((StgRec *)rec)->f09 = 0;
            ((StgRec *)rec)->state = 0x3C;
            ((StgRec *)rec)->f08++;
        }
        break;
    case 8:
        step = func_80031D5C(0x834, ((StgRec *)rec)->f56, ((StgRec *)rec)->f64);
        ((StgRec *)rec)->f56 = ((u16)((StgRec *)rec)->f56 + step) & 0xFFF;
        if (step == 0) {
            ((StgRec *)rec)->f08++;
        }
        /* fallthrough */
    case 9:
        func_8002FEA4(rec, 0x50, 0, 0);
        func_8010D0B4((StgRec *)rec);
        ((StgRec *)rec)->state--;
        if (((StgRec *)rec)->state == 0) {
            func_8001F158();
            ((StgRec *)rec)->f08 = 0xA;
        }
        break;
    case 10:
        func_80031824(rec);
        break;
    default:
        break;
    }
    func_80051B68(rec, 1, -1, 0U);
}

void func_8002F9C4(u8 *arg0, u8 *arg1);
void func_800322A8(u8 *arg0, s32 arg1, s32 arg2);
s32 func_80048E6C(u8 *rec);

/* Set-up: f64 = 0x40, f00 |= 2, func_8002F9C4(rec, rec + 3), f158 = 0x021A021A, the word at f15C = 0x21A, f15E = 0x4210, f78 = 0;
 * pos.y = func_80048E6C(rec) with f20 = pos.y << 16; f6E, fB0, fB2 = 0; func_800322A8(rec, 0, 0); f09 = 0. */
void func_8010D020(StgRec *rec) {
    s32 new_y;

    rec->f64 = 0x40;
    rec->f00 = rec->f00 | 2;
    func_8002F9C4((u8 *)rec, &rec->f03);
    rec->f158 = 0x021A021A;
    STG_SET_SCALEZ_COLOUR(rec, 0x21A, 0);
    rec->f15E = 0x4210;
    rec->f78 = 0;
    new_y = func_80048E6C((u8 *)rec);
    rec->pos.y = new_y;
    rec->f20 = (u32)new_y << 16;
    rec->f6E = 0;
    rec->fB0 = 0;
    rec->fB2 = 0;
    func_800322A8((u8 *)rec, 0, 0);
    rec->f09 = 0;
}

s32 func_8001A050(s32, StgPos *);

/* When fA4 is 7 or 0x17: func_8001A050(0x10C, &pos). */
void func_8010D0B4(StgRec *rec) {
    u32 fa4 = rec->fA4;
    if (fa4 == 7 || fa4 == 0x17) {
        func_8001A050(0x10C, &rec->pos);
    }
}

extern u32 D_80117104[];

/* Runs the state handler of a stage record: calls the function that the table D_80117104 holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void func_8010D0F4(ObjHdr *hdr) {
    StgRec *obj = (StgRec *)hdr;
    PS1_FN(StgFn, D_80117104[obj->f08])(obj);
}

typedef struct {
    s32 a, b, c, d;
} Quad4;
PS1_LAYOUT(Quad4, 0x10);
extern Quad4 D_8011CAC8[];
extern u8 D_80117128[];
extern u8 D_80117134[];
void func_8010D268(StgRec *rec);

/* The initialiser of this stage's object record: sets the colour words, saves the position and the 16 bytes at +0x1C (to D_8011CAC8) and moves the saved
 * position by the angle (func_8002FFC4), sets the state byte +9 to 0 (kind +3 is 0) or 5, starts animation 0 and runs the update func_8010D268. */
void func_8010D130(StgRec *rec) {
    rec->f00 |= 2;
    func_8002F9C4((u8 *)rec, 0);
    rec->f158 = 0x02000200;
    STG_SET_SCALEZ_COLOUR(rec, 0x200, 0);
    rec->f15E = 0x4210;
    rec->sub.flags = 0;
    STG_SET_HALF_PAIR(rec->sub.f4, rec->sub.f6, 0, 0);
    D_8011CAC8[0] = *(Quad4 *)((u8 *)rec + 0x1C); /* PS1-layout */
    *(Bytes8 *)((u8 *)rec + 0x354) = *(Bytes8 *)((u8 *)rec + 0x14); /* PS1-layout */
    func_8002FFC4((s16 *)((u8 *)rec + 0x354), &D_8011CAC8[0].a, rec->f56, 0x100, 0, 0); /* PS1-layout */
    rec->f6E = 0x80;
    rec->fB0 = 0x80;
    rec->fB2 = 0x80;
    rec->f78 = PS1_A(D_80117128);
    rec->f54 = 0;
    rec->f58 = 0;
    STG_SET_HALF_PAIR(rec->f44, rec->f46, 0, 0);
    STG_SET_HALF_PAIR(rec->f48, rec->f4A, 0, 0);
    rec->f10 = PS1_A(D_80117134);
    if (rec->f03 == 0) {
        rec->f08 = 1;
        rec->f09 = 0;
    } else {
        rec->f08 = 1;
        rec->f09 = 5;
    }
    STG_SET_BYTE_PAIR(rec->state, rec->f0B, 0, 0);
    func_800322A8((u8 *)rec, 0, 0);
    func_8010D268(rec);
}

extern u32 D_80117110[];

/* The per-frame update of this stage's object record: keeps the animation (+0xAC) in +0xAD and the position, fix and rotation blocks in their
 * previous-frame copies, runs the handler of the state byte +9 (D_80117110), clears the sub-record's request bit 0 with a reset of the state,
 * then starts the animation when it changed (else func_80032488), and, when bit 1 of the flags is set, func_8002C8CC.
 * FUNCTIONAL: this C was MATCHING with a hand-written cast halfword store of rand() at +0x34A over the byte fields sub.f2 and sub.cnt (no halfword field exists); the real field, `rec->sub.f2 = rand();`, gives 1 differing line (sb vs sh).
 * Kept as the PC body, the PS1 build is INCLUDE_ASM. Its byte identity at commit 6011cbf0b is the equivalence proof. */
#ifdef NON_MATCHING
void func_8010D268(StgRec *rec) {
    /* device: cast halfword store over the byte fields sub.f2 / sub.cnt, refused */
    rec->fAD = rec->fAC;
    ((StgMove *)rec)->pos2 = ((StgMove *)rec)->pos;
    ((StgMove *)rec)->fix2 = ((StgMove *)rec)->fix;
    ((StgMove *)rec)->rot2 = ((StgMove *)rec)->rot;
    rec->f15E = 0x4210;
    *(s16 *)((u8 *)rec + 0x34A) = rand(); /* PS1-layout */
    /* NEEDED: f09 is read again after the handler call, which can change it; one local for both reads is 15 differing lines. */
    PS1_FN(StgFn, D_80117110[rec->f09])(rec);
    if (rec->sub.flags & 1) {
        if (rec->f09 == 0) {
            rec->f09 = 0;
        }
        *(u16 *)((u8 *)rec + 0xA) = 0; /* PS1-layout */
        rec->sub.flags = rec->sub.flags & 0xFFFE;
    }
    if (rec->fAD != (u8)rec->fAC) {
        func_800322A8((u8 *)rec, (u8)rec->fAC, 0);
    } else {
        func_80032488(rec);
    }
    if (rec->f00 & 2) {
        func_8002C8CC((u8 *)rec, 0x30, 0x200, 0);
    }
    func_80051B68((u8 *)rec, 3, -1, 0);
}
#else
INCLUDE_ASM("asm/us/ovl/st03/nonmatchings/text_8010CD68", func_8010D268);
#endif

/* Hands the record `rec` back to the 0x3C0-byte actor pool at D_8009F108: one call of func_80031824, which marks its slot for deferred release (a pending bit, masked by the in-use word) and clears its first byte; func_80031AA4 frees the slot later. */
void func_8010D3C4(StgRec *rec) {
    func_80031824((u8 *)rec);
}

/* When the state byte (+0x0A) is 0 it becomes 1 and the byte at +0xAC is cleared. */
#ifdef NON_MATCHING
/* FUNCTIONAL: the C compiles to the asm's seven instructions (`lbu`, `nop`, `bnez` with `addiu v0,v0,1` in its delay slot, the two `sb`, `jr`) plus the `nop` of the `jr` delay
 * slot, which the original shares with func_8010D400: the asm's first word (D400) is that `nop`, so the original function is 28 bytes and the next symbol starts on the delay
 * slot; the compiler's own function is 32 bytes and the file would grow by 4 (docs/hard-ptrorder.md). Equivalence: src/pc/functest/st03_func_8010D3E4.c.
 * A handler's first-call set-up (the state byte at +0x0A is 0): the byte becomes 1 (the incremented value) and the byte at +0xAC is cleared. */
void func_8010D3E4(StgRec *rec) {
    if (rec->state == 0) {
        rec->state++;
        rec->fAC = 0;
    }
}
#else
INCLUDE_ASM("asm/us/ovl/st03/nonmatchings/text_8010CD68", func_8010D3E4);
#endif

/* Proposed name Stg_face_near_obj_step (docs/naming.md; the symbol stays func_8010D400 until it matches). A two-state approach handler (the same turn as func_8010D5EC):
 * state 0 clears +0xAC, sets the turn limit +0x64 = 0x20 and steps to state 1; states 0 and 1 copy the position of the near-object +0x0C names (func_80036294) to +0x354 and turn
 * +0x56 toward it by func_80031BEC's angle; any other state does nothing. */
#ifdef NON_MATCHING
/* FUNCTIONAL: the C is the asm from 0x8010D404 on, in order (tools/diff.py --nonmatching: 22 differing lines, 168 B against 192 B). The original keeps the address of the record's
 * tail +0x348 in `s1` across the calls, which no form of a pointer local reproduced (the compiler folds it into `s0 + 0x354`). The asm's first word (0x8010D400) is the `nop` that is the
 * delay slot of func_8010D3E4's `jr`, and the table entry D_80117110[2] is the address after it (the PC build's table has that address as a second entry of this function: tools/pc/closure.py,
 * R4_ENTRY_ALIASES), so the PS1 build keeps the asm (docs/hard-ptrorder.md, func_8010D3E4). Equivalence: src/pc/functest/st03_func_8010D400.c. */
void func_8010D400(StgRec *rec) {
    StgRec *target; /* the near-object rec->f0C names */
    s32 turn;
    u8 state;

    state = rec->state;
    switch (state) {
    case 0:
        rec->state++;
        rec->fAC = 0;
        rec->f64 = 0x20;
        /* fall through */
    case 1:
        break;
    default:
        return;
    }
    target = (StgRec *)func_80036294(rec->f0C);
    rec->f354 = target->pos;
    turn = func_80031BEC((SVECTOR *)&rec->pos, (SVECTOR *)&rec->f354, rec->f56, rec->f64); /* +0x56 is read again after the call, as the asm does */
    rec->f56 = ((u16)rec->f56 + turn) & 0xFFF;
}
#else
INCLUDE_ASM("asm/us/ovl/st03/nonmatchings/text_8010CD68", func_8010D400);
#endif

/* A four-state handler of an actor slot whose group sits at +0x348 (PS1-layout: the position copy at +0x354): state 0 sets the turn limit +0x64 = 0x20 and falls into
 * state 1, which copies the player's position (D_800B51B0 +0x14) to +0x354, turns +0x56 by func_80031BEC's angle toward it and, when the turn is 0, clears +0xAC and
 * steps on to state 2; that waits for bit 0x200000 of D_80098A58 and sets +0xAC = 8; state 3 steps back to 2 (clearing +0xAC) when the byte +0xA7 is negative. */
void func_8010D4C0(StgRec *rec) {
    PL_WORK *pl = (PL_WORK *)D_800B51B0;
    s32 st;
    u8 *sub;
    s32 turn;

    st = rec->state;
    sub = (u8 *)rec + 0x348; /* PS1-layout: the StgSub and the position at +0xC, from the record base */
    switch (st & 0xFF) {
    case 0:
        rec->state = st + 1;
        rec->fAC = 0;
        rec->f64 = 0x20;
    case 1:
        *(StgPos *)(sub + 0xC) = pl->pos; /* PS1-layout */
        turn = func_80031BEC((SVECTOR *)&rec->pos, (SVECTOR *)(sub + 0xC), rec->f56, rec->f64); /* PS1-layout */
        rec->f56 = ((u16)rec->f56 + turn) & 0xFFF;
        if (((u32)turn << 0x10) != 0) {
            return;
        }
        rec->fAC = 0;
        rec->state = rec->state + 1;
    case 2:
        if (D_80098A58 & 0x200000) {
            rec->fAC = 8;
            rec->state = rec->state + 1;
        }
        break;
    case 3:
        if (rec->fA7 < 0) {
            rec->state = st - 1;
            rec->fAC = 0;
        }
        break;
    }
}

/* A two-state approach handler: state 0 sets +0xAC = 1, the speed +0x44 = 0x30 and the turn limit +0x64 = 0x20, and copies the position of the near-object +0x0C
 * names (func_80036294) to +0x354; state 1 (also entered from 0) turns +0x56 toward that position by func_80031BEC's angle, moves by func_8002FEA4 at +0x44,
 * plays sound 0x10D when the byte +0xA6 is 1 and, once within sqrt(0x800) of the target in x/z, stops (+0xAC, +0x44, +0x64 cleared), steps to state 2 and
 * calls func_8001DA8C(0x606). */
void func_8010D5EC(StgRec *rec) {
    StgRec *obj;
    s32 state;
    s32 dx;
    s32 dz;

    state = rec->state;
    if (state != 1) { /* codegen: the two-case switch is written as the compare chain the original dispatch produces (mode 1 first, then the range, then mode 0) */
        if (state >= 2) {
            return;
        }
        if (state != 0) {
            return;
        }
        rec->state++;
        rec->fAC = 1;
        rec->f44 = 0x30;
        rec->f64 = 0x20;
        obj = (StgRec *)func_80036294(rec->f0C);
        rec->f354 = obj->pos;
    }
    rec->f56 = ((u16)rec->f56 + func_80031BEC((SVECTOR *)&rec->pos, (SVECTOR *)&rec->f354, rec->f56, rec->f64)) & 0xFFF;
    func_8002FEA4((u8 *)rec, rec->f44, 0, 0);
    if (rec->fA6 == 1) {
        func_8001A008(0x10D, 0, 0);
    }
    dx = rec->pos.x - rec->f354.x;
    dz = rec->pos.z - rec->f354.z;
    if (dx * dx + dz * dz < 0x800) {
        rec->fAC = 0;
        rec->f44 = 0;
        rec->f64 = 0;
        rec->state++;
        func_8001DA8C(0x606);
    }
}

/* State machine on state, the same as func_8010A914. 0: state++, fAC = 0, falls into 1. 1: when D_80098A58 has mask 0x200000 set, fAC = 8 and state++
 * (it returns either way). 2: when fA7 is negative, state goes back to 1 and fAC = 0. */
void func_8010D730(StgRec *r) {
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

/* A three-state handler of an actor slot (the sibling of func_8010D4C0, without the position copy): state 0 waits until D_800B5334 holds the record's own address (what sets it is
 * not read), then clears that word, plays sound 0x604, sets +0x0B = 0x10 and +0xAC = 0, steps to state 1 and sets the turn step +0x64 to an eighth of the (positive) angle func_80031BEC measures
 * from the record to the player at the limit 0x800; state 1 turns the heading +0x56 toward the player by that step and, when bit 0x200000 of D_80098A58 is set, sets +0xAC = 8 and goes on;
 * state 2 keeps turning and, when the byte +0xA7 is negative, clears +0xAC and steps back to state 1. */
void func_8010D7C4(StgRec *obj) {
    PL_WORK *pl = (PL_WORK *)D_800B51B0;
    s32 turn;

    switch (obj->state) {
    case 0:
        if (D_800B5334 != PS1_A(obj)) {
            break;
        }
        func_8001DA8C(0x604);
        D_800B5334 = 0;
        obj->f0B = 0x10;
        obj->fAC = 0;
        obj->state++;
        /* matching: the heading of the first call is read through a raw view (PS1-layout, f56): through the named field cc1 hoists its load above the store to D_800B5334 */
        if (func_80031BEC((SVECTOR *)&obj->pos, (SVECTOR *)&pl->pos, *(s16 *)((u8 *)obj + 0x56), 0x800) < 0) {
            turn = -func_80031BEC((SVECTOR *)&obj->pos, (SVECTOR *)&pl->pos, obj->f56, 0x800);
        } else {
            turn = func_80031BEC((SVECTOR *)&obj->pos, (SVECTOR *)&pl->pos, obj->f56, 0x800);
        }
        obj->f64 = (u32)turn >> 3;
        obj->f44 = 0;
        obj->f46 = 0;
        obj->f48 = 0;
        break;
    case 1:
        turn = func_80031BEC((SVECTOR *)&obj->pos, (SVECTOR *)&pl->pos, obj->f56, obj->f64);
        obj->f56 = (obj->f56 + turn) & 0xFFF;
        if (D_80098A58 & 0x200000) {
            obj->fAC = 8;
            obj->state++;
        }
        break;
    case 2:
        turn = func_80031BEC((SVECTOR *)&obj->pos, (SVECTOR *)&pl->pos, obj->f56, obj->f64);
        obj->f56 = (obj->f56 + turn) & 0xFFF;
        if (obj->fA7 < 0) {
            obj->fAC = 0;
            obj->state--;
        }
        break;
    }
}

extern u32 D_80117140[];

/* Runs the state handler of a stage record: calls the function that the table D_80117140 holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void func_8010D968(ObjHdr *hdr) {
    StgRec *obj = (StgRec *)hdr;
    PS1_FN(StgFn, D_80117140[obj->f08])(obj);
}

extern Quad4 D_8011CAD8[];
extern u8 D_8011715C[];
void func_8010DAE8(StgRec *rec);

/* The initialiser of this stage's object record (the sibling of func_8010D130): binds the record (to its kind byte +3 when it is set), sets the colour words,
 * saves the position and the 16 bytes at +0x1C (to D_8011CAD8) and moves the saved position by the angle (func_8002FFC4), sets the state byte +9 to 3,
 * starts animation 0 and runs the update func_8010DAE8. */
void func_8010D9A4(StgRec *rec) {
    StgTail348 *sub = (StgTail348 *)((u8 *)rec + 0x348); /* PS1-layout: the StgSub and the saved position at +0xC from the record base */

    rec->f00 |= 2;
    if (rec->f03 != 0) {
        func_8002F9C4((u8 *)rec, (u8 *)rec + 3); /* PS1-layout: the kind byte +3 */
    } else {
        func_8002F9C4((u8 *)rec, 0);
    }
    rec->f158 = 0x01D701D7;
    STG_SET_SCALEZ_COLOUR(rec, 0x1D7, 0);
    rec->f15E = 0x4210;
    sub->flags = 0;
    STG_SET_HALF_PAIR(sub->f4, sub->f6, 0, 0);
    D_8011CAD8[0] = *(Quad4 *)((u8 *)rec + 0x1C); /* PS1-layout */
    *(Bytes8 *)((u8 *)sub + 0xC) = *(Bytes8 *)((u8 *)rec + 0x14); /* PS1-layout */
    func_8002FFC4((s16 *)((u8 *)sub + 0xC), &D_8011CAD8[0].a, rec->f56, 0x100, 0, 0); /* PS1-layout */
    rec->f6E = 0x80;
    rec->fB0 = 0x80;
    rec->fB2 = 0x80;
    rec->f78 = PS1_A(D_8011715C);
    rec->f08 = 1;
    rec->f54 = 0;
    rec->f58 = 0;
    /* Required for matching: the two speed word stores (four assignments to f44/f46/f48/f4A change five listing lines and grow the function from 324 to 332 bytes). */
    STG_SET_HALF_PAIR(rec->f44, rec->f46, 0, 0);
    STG_SET_HALF_PAIR(rec->f48, rec->f4A, 0, 0);
    rec->f10 = 0;
    rec->f09 = 3;
    STG_SET_BYTE_PAIR(rec->state, rec->f0B, 0, 0);
    func_800322A8((u8 *)rec, 0, 0);
    func_8010DAE8(rec);
}

extern u32 D_8011714C[];
void func_80051B68(u8 *, s32, s32, u32);

/* Per-frame update: fAD = fAC; pos2/fix2/rot2 = pos/fix/rot; f15E = 0x4210; the halfword at +0x34A = rand(); calls the handler that D_8011714C holds at f09.
 * When mask 0x01 of the StgSub flags at +0x348 is set, f09 and the halfword at state (state and f0B) are cleared and mask 0x01 is dropped. Then, if fAC changed since the copy:
 * func_800322A8(rec, fAC, 0), else func_80032488(rec). With f00 mask 0x02 set: func_8002C8CC(rec, 0x30, 0x200, 0). Last: func_80051B68(rec, 3, -1, 0).
 * FUNCTIONAL: this C was MATCHING with a hand-written cast halfword store of rand() at +0x34A over the byte fields sub.f2 and sub.cnt (no halfword field exists); the real field, `rec->sub.f2 = rand();`, gives 1 differing line (sb vs sh).
 * Kept as the PC body, the PS1 build is INCLUDE_ASM. Its byte identity at commit 6011cbf0b is the equivalence proof. */
#ifdef NON_MATCHING
void func_8010DAE8(StgRec *rec) {
    /* device: cast halfword store over the byte fields sub.f2 / sub.cnt, refused */
    u8 anim;

    rec->fAD = rec->fAC;
    ((StgMove *)rec)->pos2 = ((StgMove *)rec)->pos;
    ((StgMove *)rec)->fix2 = ((StgMove *)rec)->fix;
    ((StgMove *)rec)->rot2 = ((StgMove *)rec)->rot;
    rec->f15E = 0x4210;
    *(s16 *)((u8 *)rec + 0x34A) = rand(); /* PS1-layout */
    PS1_FN(StgFn, D_8011714C[rec->f09])(rec);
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
INCLUDE_ASM("asm/us/ovl/st03/nonmatchings/text_8010CD68", func_8010DAE8);
#endif

/* Hands the record `rec` back to the 0x3C0-byte actor pool at D_8009F108: one call of func_80031824, which marks its slot for deferred release (a pending bit, masked by the in-use word) and clears its first byte; func_80031AA4 frees the slot later. */
void func_8010DC34(StgRec *rec) {
    func_80031824((u8 *)rec);
}

/* When state == 0: state++ and fAC = 0. */
void func_8010DC54(StgRec *rec) {
    if (rec->state == 0) {
        rec->state++;
        rec->fAC = 0;
    }
}

/* State machine on state. 0: state++, fAC = 1, f44 = 0x3C, f64 = 0x20, f354 = (-0xBBB, -1, 0x53B), falls into 1.
 * 1: turns f56 toward the point at +0x354 (func_80031BEC with f56 and f64; f56 is advanced by the result, & 0xFFF), func_8002FEA4(rec, f44, 0, 0);
 * func_8001A008(0x10C, 0, 0) when fA6 == 1; when the squared x/z distance from pos to that point is below 0x800: fAC, f44, f64 = 0, state++,
 * func_8001DA8C(0x606). 2: when mask 0x200000 of D_80098A58 is set: state++, fAC = 8. 3: when fA7 is negative: state--, fAC = 0. */
void func_8010DC74(StgRec *rec) {
    s32 dx;
    s32 dz;
    s32 idx;
    u32 st;
    u8 *sub;

    st = rec->state;
    idx = st & 0xFF; /* & 0xFF kept: without it 28 differing lines, 420 -> 412 B */
    sub = (u8 *)rec + 0x348; /* PS1-layout: the StgSub and the position at +0xC, from the record base */
    switch (idx) {
    case 0:
        rec->state = st + 1;
        rec->fAC = 1;
        rec->f44 = 0x3C;
        rec->f64 = 0x20;
        rec->f354.x = -0xBBB;
        rec->f354.y = -1;
        rec->f354.z = 0x53B;
        /* fallthrough */
    case 1:
        rec->f56 = ((u16) rec->f56 + func_80031BEC((SVECTOR *)&rec->pos, (SVECTOR *)(sub + 0xC), rec->f56, rec->f64)) & 0xFFF; /* PS1-layout */
        func_8002FEA4((u8 *)rec, (s32) rec->f44, 0, 0);
        if (rec->fA6 == 1) {
            func_8001A008(0x10C, 0, 0);
        }
        dx = rec->pos.x - *(s16 *)(sub + 0xC); /* PS1-layout */
        dz = rec->pos.z - *(s16 *)(sub + 0x10); /* PS1-layout */
        if (((dx * dx) + (dz * dz)) < 0x800) {
            rec->fAC = 0;
            rec->f44 = 0;
            rec->f64 = 0;
            rec->state = rec->state + 1;
            func_8001DA8C(0x606U);
            return;
        }
        return;
    case 2:
        if (D_80098A58 & 0x200000) {
            rec->state = st + 1;
            rec->fAC = 8;
            return;
        }
        break;
    case 3:
        if (rec->fA7 < 0) {
            rec->state = st - 1;
            rec->fAC = 0;
        }
        break;
    }
}
