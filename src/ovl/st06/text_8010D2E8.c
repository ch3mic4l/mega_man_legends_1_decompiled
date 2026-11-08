#include "common.h"
#include "ps1ptr.h"
#include "psyq/libgte.h"
#include "stgturn.h"
#include "stgmove.h"
#include "ovl/stgrec.h"
#include "stgqueue.h"
#include "psyq/libc.h"
#include "actoranim.h"
#include "scene.h"
#include "memmap.h"
#include "objhdr.h"
#include "ovl/titlectl.h"
#include "playerpos.h"
#include "plwork.h"
#include "ovl/st06_decls.h"

/* A step machine on f08 (set to 0x1B first when byte 0 of D_800C4C48 is 0). A step advances f08 by 1 (case 11 does it
 * inline). Case 0: func_8010D7E8(rec), advance. 1: when scene byte 9 == 2, clears mask 0x02 of the player's f00 and
 * advances. 2/8/12/15: adds func_80031BEC(pos, player pos, f56, f64) to f56 (& 0xFFF); when that result is 0 as an s16
 * and func_8003A13C() == 0: func_80053A08(0, 0x2A / 0x2D / 0x2F / 0x32), then the settle below (12 and 15 clear mask
 * 0x02 of the player's f00 as well). 4/6/10/19/21/23/25: func_80053A08(0, 0x2B / 0x2C / 0x2E / 0x33 / 0x34 / 0x35 / 0x36),
 * then settle: func_800322A8(rec, 8, 0), f09 = 0, advance. 17: func_80053A08(0, 0x59), advance. 3/5/9/16/18/20/22/24:
 * advance once mask 0x08000000 of D_80098A58 is clear. 7/13/26: once it is clear, func_8001F158(), sets mask 0x02 of
 * the player's f00, advance. 11: once it is clear, with t = the scene word +0x1C: t >= 0x103 advances, calls
 * func_8001F158 and sets mask 0x02 of the player's f00; t < 0x100 stores 0x100 there. 14: advance when scene byte 9 == 6.
 * 27: f02 = 0x14, f04 = 2, f03 = 0x80 and zeroes the words at +0x8 and +0xC. */
void func_8010D2E8(StgRec *r, s32 arg1) {
    PL_WORK *pl = (PL_WORK *)D_800B51B0;
    s32 n;
    u8 nx; /* the advanced step, stored once at the shared tail (a plain r->f08++ in each arm is not cross-jumped like the original) */
    u8 *scene = D_800C4C48;

    if (scene[0] == 0) {
        r->f08 = 0x1B;
    }
    switch (r->f08) {
    case 0:
        func_8010D7E8(r);
        nx = r->f08 + 1;
        goto store;
    case 1:
        if (scene[9] /* PS1-layout: byte 9 of the scene record */ == 2) {
            pl->f00 &= 0xFD;
            nx = r->f08 + 1;
            goto store;
        }
        break;
    case 2:
        n = func_80031BEC((SVECTOR *)&r->pos, (SVECTOR *)&pl->pos, r->f56, r->f64);
        r->f56 = (r->f56 + n) & 0xFFF;
        if ((s16)n == 0 && func_8003A13C() == 0) {
            func_80053A08(0, 0x2A);
            goto settle;
        }
        break;
    case 3:
    case 5:
    case 9:
    case 16:
    case 18:
    case 20:
    case 22:
    case 24:
        if (!(D_80098A58 & 0x08000000)) {
            nx = r->f08 + 1;
            goto store;
        }
        break;
    case 4:
        func_80053A08(0, 0x2B);
        goto settle;
    case 6:
        func_80053A08(0, 0x2C);
        goto settle;
    case 7:
    case 13:
    case 26:
        if (!(D_80098A58 & 0x08000000)) {
            func_8001F158();
            pl->f00 |= 2;
            nx = r->f08 + 1;
            goto store;
        }
        break;
    case 8:
        n = func_80031BEC((SVECTOR *)&r->pos, (SVECTOR *)&pl->pos, r->f56, r->f64);
        r->f56 = (r->f56 + n) & 0xFFF;
        if ((s16)n == 0 && func_8003A13C() == 0) {
            func_80053A08(0, 0x2D);
            goto settle;
        }
        break;
    case 10:
        func_80053A08(0, 0x2E);
        goto settle;
    case 11:
        if (!(D_80098A58 & 0x08000000)) {
            s32 t = *(s32 *)(scene + 0x1C); /* PS1-layout: word at +0x1C of the scene record */
            if (t >= 0x103) {
                r->f08++;
                func_8001F158();
                pl->f00 |= 2;
            } else if (t < 0x100) {
                *(s32 *)(scene + 0x1C) = 0x100; /* PS1-layout */
            }
        }
        break;
    case 12:
        n = func_80031BEC((SVECTOR *)&r->pos, (SVECTOR *)&pl->pos, r->f56, r->f64);
        r->f56 = (r->f56 + n) & 0xFFF;
        if ((s16)n == 0 && func_8003A13C() == 0) {
            pl->f00 &= 0xFD;
            func_80053A08(0, 0x2F);
            goto settle;
        }
        break;
    case 14:
        if (scene[9] /* PS1-layout: byte 9 of the scene record */ == 6) {
            nx = r->f08 + 1;
            goto store;
        }
        break;
    case 15:
        n = func_80031BEC((SVECTOR *)&r->pos, (SVECTOR *)&pl->pos, r->f56, r->f64);
        r->f56 = (r->f56 + n) & 0xFFF;
        if ((s16)n == 0 && func_8003A13C() == 0) {
            func_80053A08(0, 0x32);
            pl->f00 &= 0xFD;
            func_800322A8((u8 *)r, 8, 0); /* a second copy of the call: the shared one below sits behind its own argument setup */
            goto tail;
        }
        break;
    case 17:
        func_80053A08(0, 0x59);
        nx = r->f08 + 1;
        goto store;
    case 19:
        func_80053A08(0, 0x33);
        goto settle;
    case 21:
        func_80053A08(0, 0x34);
        goto settle;
    case 23:
        func_80053A08(0, 0x35);
        goto settle;
    case 25:
        func_80053A08(0, 0x36);
settle:
        func_800322A8((u8 *)r, 8, 0);
tail:
        r->f09 = 0;
        nx = r->f08 + 1;
store:
        r->f08 = nx;
        break;
    case 27:
        r->f02 = 0x14;
        r->f04 = 2;
        r->f03 = 0x80;
        *(u32 *)((u8 *)r + 0xC) = 0; /* PS1-layout: word store; named byte stores for these four bytes change 8 listing lines and grow the function by 12 bytes */
        *(u32 *)((u8 *)r + 0x8) = 0; /* PS1-layout: word store; the same holds for these four bytes (each group was tried separately) */
        break;
    }
}

s32 func_8010D8A4(StgRec *);

/* Same mode switch as func_8010CAD8 (f08 at +0x08): 0: func_8010D7E8 and next mode. 1: next mode once func_8010D8A4 is
 * non-zero. 2: turns f56 (+0x56) towards Player_work's pos with func_80031BEC(..., f56, f64) and, when the turn is 0 and
 * func_8003A13C() is 0, plays func_80053A08(0, 0x48), func_800322A8(record, 8, 0), clears f09 and goes to the next mode. 3:
 * once mask 0x08000000 of D_80098A58 is clear, Camera_move_end_scene_restore() and next mode. 4: when func_8003A13C() is 0
 * clears mask 0x40 of the player's byte +0xBD, ORs 2 into its f00 and returns to mode 1. Ends with
 * func_80051B68(record, 1, -1, 0). */
void func_8010D680(StgRec *r, s32 spare) {
    PL_WORK *pl = (PL_WORK *)D_800B51B0;
    s32 n;

    switch (r->f08) {
    case 0:
        func_8010D7E8(r);
        r->f08 = r->f08 + 1;
        break;
    case 1:
        if (func_8010D8A4(r) != 0) {
            r->f08 = r->f08 + 1;
        }
        break;
    case 2:
        n = func_80031BEC((SVECTOR *)&r->pos, (SVECTOR *)&pl->pos, r->f56, r->f64);
        r->f56 = (r->f56 + n) & 0xFFF;
        if ((s16)n == 0 && func_8003A13C() == 0) {
            func_80053A08(0, 0x48);
            func_800322A8((u8 *)r, 8, 0);
            r->f09 = 0;
            r->f08 = r->f08 + 1;
        }
        break;
    case 3:
        if (!(D_80098A58 & 0x08000000)) {
            Camera_move_end_scene_restore();
            r->f08 = r->f08 + 1;
        }
        break;
    case 4:
        if (func_8003A13C() == 0) {
            pl->fBD &= 0xBF;
            pl->f00 |= 2;
            r->f08 = 1;
        }
        break;
    }
    func_80051B68((u8 *)r, 1, -1, 0);
}

/* Initialises the record: f56 (+0x56) = -0xC8, f54, f58, f48, f46, f44, f78, f6E, fB0, fB2 = 0, f64 = 0x80, ORs 2 into f00,
 * func_8002F9C4(record, 0), f158 = 0x02000200, the word at +0x15C = 0x200, f15E = 0x4210, pos.y = func_80048E6C(record)
 * with f20 (+0x20) = pos.y << 16, f10 (+0x10) = &D_8012518C, func_800322A8(record, 0, 0) and f09 = 0. */
#ifdef NON_MATCHING
void func_8010D7E8(StgRec *r) {
    s32 t;

    r->f56 = -0xC8;
    r->f54 = 0;
    r->f58 = 0;
    r->f64 = 0x80;
    r->f48 = 0;
    r->f46 = 0;
    r->f44 = 0;
    r->f00 |= 2;
    func_8002F9C4((u8 *)r, 0);
    r->f158 = 0x02000200;
    /* device: cast word store at +0x15C, refused 2026-11-04 */
    *(u32 *)((u8 *)r + 0x15C) = 0x200; /* PS1-layout: a word over f15C and f15E */
    r->f15E = 0x4210;
    r->f78 = 0;
    t = func_80048E6C((u8 *)r);
    r->pos.y = t;
    r->f20 = (s32)((u32)t << 16);
    r->f6E = 0;
    r->fB0 = 0;
    r->fB2 = 0;
    r->f10 = PS1_A(&D_8012518C);
    func_800322A8((u8 *)r, 0, 0);
    r->f09 = 0;
}
#else
INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text_8010D2E8", func_8010D7E8);
#endif

/* The same function as st04's func_8010528C (identical asm: tools/families.py). */
/* When this record is the player's target (D_800B5334), sets f64 from its turn toward the player, clears the player's f184 and
 * f00 mask 0x02, sets its fBD mask 0x40 and starts a scene-hold camera move (Camera_move_start_scene_hold) aimed just above
 * f180[0]. Returns 1, else 0. */
s32 func_8010D8A4(StgRec *r) {
    PL_WORK *pl = (PL_WORK *)D_800B51B0;
    SVECTOR *pos;
    SVECTOR *ppos;

    if (D_800B5334 == PS1_A(r)) {
        pos = (SVECTOR *)&r->pos;
        ppos = (SVECTOR *)&pl->pos;
        /* |angle| >> 3: the call is repeated in the condition and in each arm (no shared temporary) */
        r->f64 = ((s16)func_80031BEC(pos, ppos, r->f56, 0x800) < 0) ? ((u32)-(s16)func_80031BEC(pos, ppos, r->f56, 0x800) >> 3)
                                                                     : ((s16)func_80031BEC(pos, ppos, r->f56, 0x800) >> 3);
        pl->f184 = 0;
        pl->f00 &= 0xFD;
        pl->fBD |= 0x40;
        D_8012BA20[0] = r->f180[0].vx;
        D_8012BA20[1] = r->f180[0].vy - 0x20;
        D_8012BA20[2] = r->f180[0].vz;
        Camera_move_start_scene_hold(D_8012BA20, 0x100, func_80031198((SVECTOR *)&pl->pos, (SVECTOR *)&r->pos) + 0x800, D_800A396C);
        return 1;
    }
    return 0;
}

extern u32 D_801251B8[];

/* Sets f15E = 0x4210; when mask 0x02 of f00 is set func_8002C8CC(record, 0x30, 0x200, 0); calls the handler
 * D_801251B8[f03] (f03 at +0x03); then func_80051B68(record, 3, -1, 0) when f09 (+0x09) is non-zero, else
 * func_80051B68(record, 1, -1, 0). */
void func_8010D9D4(ObjHdr *h) {
    ((StgRec *)h)->f15E = 0x4210;
    if (((StgRec *)h)->f00 & 2) {
        func_8002C8CC((u8 *)((StgRec *)h), 0x30, 0x200, 0);
    }
    PS1_FN(StgFn, D_801251B8[((StgRec *)h)->f03])((StgRec *)h);
    /* one call per arm: a shared a1 local compiles to the other branch layout */
    if (((StgRec *)h)->f09 != 0) {
        func_80051B68((u8 *)((StgRec *)h), 3, -1, 0);
    } else {
        func_80051B68((u8 *)((StgRec *)h), 1, -1, 0);
    }
}

/* Runs the state handler of a stage record: calls the function that the table D_80125198 holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void func_8010DA68(StgRec *obj) {
    PS1_FN(StgFn, D_80125198[obj->f08])(obj);
}

/* Runs the state handler of a stage record: calls the function that the table D_801251A4 holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void func_8010DAA4(StgRec *obj) {
    PS1_FN(StgFn, D_801251A4[obj->f08])(obj);
}

/* Initialises the record: ORs 2 into f00, func_8002F9C4(record, 0), f158 = 0x02000200, the word at +0x15C = 0x200,
 * f15E = 0x4210, rot.x = rot.z = 0, fix = pos << 16 per axis, f78, f10, f44, f46, f48, f4C, f4E, f50 and f09 = 0, f64 = 0x80,
 * pos2/rot2/fix2 = pos/rot/fix, func_800322A8(record, f0E, 0), f0D = 0 and next mode f08 (+0x08). */
#ifdef NON_MATCHING
void func_8010DAE0(StgRec *r) {
    StgMove *m = (StgMove *)r;

    r->f00 |= 2;
    func_8002F9C4((u8 *)r, NULL);
    r->f158 = 0x02000200;
    /* device: cast word store at +0x15C, refused 2026-11-04 */
    *(u32 *)((u8 *)r + 0x15C) = 0x200; /* PS1-layout: a word over f15C and f15E */
    m->rot.x = 0;
    m->rot.z = 0;
    m->fix.x = (s32)((u32)m->pos.x << 16);
    m->fix.y = (s32)((u32)m->pos.y << 16);
    r->f78 = 0;
    r->f10 = 0;
    r->f44 = 0;
    r->f46 = 0;
    r->f15E = 0x4210;
    m->fix.z = (s32)((u32)m->pos.z << 16);
    m->pos2.y = (u16)m->pos.y;
    m->pos2.z = (u16)m->pos.z;
    m->rot2.x = (u16)m->rot.x;
    m->rot2.y = (u16)m->rot.y;
    m->rot2.z = (u16)m->rot.z;
    m->fix2.x = m->fix.x;
    m->fix2.y = m->fix.y;
    m->fix2.z = m->fix.z;
    m->pos2.x = (u16)m->pos.x;
    r->f48 = 0;
    r->f4C = 0;
    r->f4E = 0;
    r->f50 = 0;
    r->f09 = 0;
    r->f64 = 0x80;
    func_800322A8((u8 *)r, (s8)r->f0E, 0);
    r->f0D = 0;
    r->f08 = (u8)(r->f08 + 1);
}
#else
INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text_8010D2E8", func_8010DAE0);
#endif

/* When D_800B5334 equals the record's address: clears D_800B5334, clears mask 0x02 of the player's f00, ORs 0x80 into its byte +0xBD,
 * calls Camera_move_start_scene_hold(v, 0x100, func_80031198(Player_work pos, pos) + 0x800, D_800A396C) with v = (f180[0].vx,
 * f180[0].vy - 0x20, f180[0].vz), func_800322A8(record, 1, 0), stores func_80031198(pos, Player_work pos) in D_8012BA30 and
 * sets the mode f08 (+0x08) = 2. Otherwise calls func_80032488(record) while f0D (+0x0D) is 0, else func_800322A8(record, f0E, 0)
 * and clears f0D. */
void func_8010DBF4(StgRec *r) {
    PL_WORK *pl = (PL_WORK *)D_800B51B0;
    s32 v[4];
    SVECTOR *rec_pos;

    PS1_RESIDUE(v[3]); /* Camera_move_start_scene_hold's helper copies four words; the fourth is stack residue on the PS1 */
    if (D_800B5334 == PS1_A(r)) {
        rec_pos = (SVECTOR *)&r->pos;
        D_800B5334 = 0;
        pl->f00 &= 0xFD;
        pl->fBD |= 0x80;
        /* codegen: the coordinates are read through s16 views of the members (plain member reads are scheduled above the flag stores) */
        v[0] = *(s16 *)&r->f180[0].vx;
        v[1] = *(s16 *)&r->f180[0].vy - 0x20;
        v[2] = *(s16 *)&r->f180[0].vz;
        Camera_move_start_scene_hold(v, 0x100, func_80031198((SVECTOR *)&pl->pos, rec_pos) + 0x800, D_800A396C);
        func_800322A8((u8 *)r, 1, 0);
        D_8012BA30 = func_80031198(rec_pos, (SVECTOR *)&pl->pos);
        r->f08 = 2;
        return;
    }
    if (r->f0D == 0) {
        func_80032488(r);
        return;
    }
    func_800322A8((u8 *)r, (s8)r->f0E, 0);
    r->f0D = 0;
}

/* func_8002FEA4(record, f44, 0, 0); then func_80032488(record) while f0D (+0x0D) is 0, else func_800322A8(record, f0E, 0) and
 * f0D = 0. */
void func_8010DD0C(StgRec *r) {
    func_8002FEA4((u8 *)r, r->f44, 0, 0);
    if (r->f0D == 0) {
        func_80032488(r);
        return;
    }
    func_800322A8((u8 *)r, (s8)r->f0E, 0);
    r->f0D = 0;
}

extern u8 D_801251C0[];
/* Initialisation: sets bit 1 (mask 0x2) of f00, calls func_8002F9C4(rec, 0), sets f10 to the address of D_801251C0, f158 = 0x02000200, the word
 * at +0x15C = 0x200 and f15E = 0x4210, and zeroes rot.x, rot.z, f78, f44, f46, f48, f4C, f4E and f50. fix is pos shifted left 16 and the saved
 * copies pos2, rot2 and fix2 are made from pos, rot and fix. f64 = 0x80. Then it calls func_800322A8(rec, f0E, 0), clears f0D and adds 1 to f08. */
#ifdef NON_MATCHING
/* FUNCTIONAL: this C was MATCHING with a comment that justifies the code by the compiler's output (D10) (devicelint); kept as the PC body, the PS1 build is INCLUDE_ASM. Its byte identity at commit 359cd9866 is the equivalence proof (no functest). */
void func_8010DD70(StgRec *rec) {
    StgMove *m = (StgMove *)rec;

    rec->f00 |= 2;
    func_8002F9C4((u8 *)rec, NULL);
    rec->f10 = PS1_A(D_801251C0); /* stored before f158: the order the original schedules */
    rec->f158 = 0x02000200;
    *(u32 *)((u8 *)rec + 0x15C) = 0x200; /* PS1-layout: a word over f15C and f15E; matching: the word store then the overlapping f15E store; combining them into the final value changes the code */
    m->rot.x = 0;
    m->rot.z = 0;
    rec->f78 = 0;
    rec->f44 = 0;
    rec->f46 = 0;
    m->fix.x = (s32)((u32)m->pos.x << 16);
    m->fix.y = (s32)((u32)m->pos.y << 16);
    m->pos2.y = (u16)m->pos.y;
    rec->f15E = 0x4210;
    m->fix.z = (s32)((u32)m->pos.z << 16);
    m->pos2.z = (u16)m->pos.z;
    m->rot2.x = (u16)m->rot.x;
    m->rot2.y = (u16)m->rot.y;
    m->rot2.z = (u16)m->rot.z;
    m->fix2.x = m->fix.x;
    m->fix2.y = m->fix.y;
    m->fix2.z = m->fix.z;
    m->pos2.x = (u16)m->pos.x;
    rec->f48 = 0;
    rec->f4C = 0;
    rec->f4E = 0;
    rec->f50 = 0;
    rec->f64 = 0x80;
    func_800322A8((u8 *)rec, (s8)rec->f0E, 0);
    rec->f0D = 0;
    rec->f08 = (u8)(rec->f08 + 1);
}
#else
INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text_8010D2E8", func_8010DD70);
#endif

/* Adds func_80031D5C(D_8012BA30, f56, f64) to f56 (& 0xFFF). When that result is 0 as an s16 and func_8003A13C() == 0:
 * func_80063BC8(&pos, 3, 0, f0C), func_800322A8(rec, 8, 0), f09 = 1, f08 += 1 and return. Otherwise func_80032488(rec). */
void func_8010DE88(StgRec *r) {
    s16 temp_v0;

    temp_v0 = func_80031D5C((s32)D_8012BA30, (s32)r->f56, (s32)r->f64);
    r->f56 = (s16)(((u16)r->f56 + temp_v0) & 0xFFF);
    if ((((u32)temp_v0 << 0x10) == 0) && (func_8003A13C() == 0)) {
        func_80063BC8((s32)PS1_A(&r->pos), 3, 0, (s32)r->f0C);
        func_800322A8((u8 *)r, 8, 0);
        r->f09 = 1;
        r->f08 = (u8)(r->f08 + 1);
        return;
    }
    func_80032488(r);
}

/* When D_800987B0[0] is 0: Camera_move_end_scene_restore(), func_800322A8(record, 1, 0) and next mode f08 (+0x08);
 * otherwise func_80032488(record). */
void func_8010DF30(StgRec *r) {
    if (D_800987B0[0] == 0) {
        Camera_move_end_scene_restore();
        func_800322A8((u8 *)r, 1, 0);
        r->f08 = r->f08 + 1;
        return;
    }
    func_80032488(r);
}

/* Turns f56 (+0x56) by func_80031D5C(f5E, f56, f64) (mask 0xFFF). When the turn is 0 and func_8003A13C() is 0:
 * func_800322A8(record, 0, 0), f09 = 0, clears mask 0x80 of D_800B526D, ORs 2 into the player's f00 and sets f08 = 1;
 * otherwise func_80032488(record). */
void func_8010DF94(StgRec *r) {
    s16 temp_v0;
    PL_WORK *pl;

    temp_v0 = func_80031D5C(r->f5E, r->f56, r->f64);
    r->f56 = (s16)(((u16)r->f56 + temp_v0) & 0xFFF);
    pl = (PL_WORK *)D_800B51B0;
    if ((((u32)temp_v0 << 0x10) == 0) && (func_8003A13C() == 0)) {
        func_800322A8((u8 *)r, 0, 0);
        r->f09 = 0;
        D_800B526D &= 0x7F;
        pl->f00 |= 2;
        r->f08 = 1;
        return;
    }
    func_80032488(r);
}

extern u32 D_801251E0[];

/* Sets f15E = 0x4210; when mask 0x02 of f00 is set func_8002C8CC(record, 0x30, 0x200, 0); calls the handler
 * D_801251E0[f03 & 0xF] (f03 at +0x03); then func_80051B68(record, 3, -1, 0) when f0B (+0x0B) is non-zero, else
 * func_80051B68(record, 1, -1, 0). */
void func_8010E048(ObjHdr *h) {
    ((StgRec *)h)->f15E = 0x4210;
    if (((StgRec *)h)->f00 & 2) {
        func_8002C8CC((u8 *)((StgRec *)h), 0x30, 0x200, 0);
    }
    PS1_FN(StgFn, D_801251E0[((StgRec *)h)->f03 & 0xF])((StgRec *)h);
    /* one call per arm: a shared a1 local compiles to the other branch layout */
    if (((StgRec *)h)->f0B != 0) {
        func_80051B68((u8 *)((StgRec *)h), 3, -1, 0);
    } else {
        func_80051B68((u8 *)((StgRec *)h), 1, -1, 0);
    }
}

/* Runs the state handler of a stage record: calls the function that the table D_801251CC holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void func_8010E0E0(StgRec *obj) {
    PS1_FN(StgFn, D_801251CC[obj->f08])(obj);
}

/* When D_800B5334 equals the record's address: clears D_800B5334, clears mask 0x02 of the player's f00, ORs 0x80 into its byte +0xBD,
 * calls Camera_move_start_scene_hold(v, 0x100, func_80031198(Player_work pos, pos) + 0x800, D_800A396C) with v = (f180[0].vx,
 * f180[0].vy - 0x20, f180[0].vz), func_800322A8(record, 1, 0), stores func_80031198(pos, Player_work pos) in D_8012BA38 and
 * sets the mode f08 (+0x08) = 2. Otherwise calls func_80032488(record) while f0D (+0x0D) is 0, else func_800322A8(record, f0E, 0)
 * and clears f0D. */
void func_8010E11C(StgRec *r) {
    PL_WORK *pl = (PL_WORK *)D_800B51B0;
    s32 v[4];
    SVECTOR *rec_pos;

    PS1_RESIDUE(v[3]); /* Camera_move_start_scene_hold's helper copies four words; the fourth is stack residue on the PS1 */
    if (D_800B5334 == PS1_A(r)) {
        rec_pos = (SVECTOR *)&r->pos;
        D_800B5334 = 0;
        pl->f00 &= 0xFD;
        pl->fBD |= 0x80;
        /* codegen: the coordinates are read through s16 views of the members (plain member reads are scheduled above the flag stores) */
        v[0] = *(s16 *)&r->f180[0].vx;
        v[1] = *(s16 *)&r->f180[0].vy - 0x20;
        v[2] = *(s16 *)&r->f180[0].vz;
        Camera_move_start_scene_hold(v, 0x100, func_80031198((SVECTOR *)&pl->pos, rec_pos) + 0x800, D_800A396C);
        func_800322A8((u8 *)r, 1, 0);
        D_8012BA38 = func_80031198(rec_pos, (SVECTOR *)&pl->pos);
        r->f08 = 2;
        return;
    }
    if (r->f0D == 0) {
        func_80032488(r);
        return;
    }
    func_800322A8((u8 *)r, (s8)r->f0E, 0);
    r->f0D = 0;
}

extern u8 D_801251E4[];
/* Initialisation: sets bit 1 (mask 0x2) of f00, calls func_8002F9C4(rec, 0), sets f10 to the address of D_801251E4, f158 = 0x02000200, the word
 * at +0x15C = 0x200 and f15E = 0x4210, and zeroes rot.x, rot.z, f78, f44, f46, f48, f4C, f4E and f50. fix is pos shifted left 16 and the saved
 * copies pos2, rot2 and fix2 are made from pos, rot and fix. f64 = 0x80. Then it calls func_800322A8(rec, f0E, 0), clears f0D and adds 1 to f08. */
#ifdef NON_MATCHING
/* FUNCTIONAL: this C was MATCHING with a comment that justifies the code by the compiler's output (D10) (devicelint); kept as the PC body, the PS1 build is INCLUDE_ASM. Its byte identity at commit 359cd9866 is the equivalence proof (no functest). */
void func_8010E234(StgRec *rec) {
    StgMove *m = (StgMove *)rec;

    rec->f00 |= 2;
    func_8002F9C4((u8 *)rec, NULL);
    rec->f10 = PS1_A(D_801251E4); /* stored before f158: the order the original schedules */
    rec->f158 = 0x02000200;
    *(u32 *)((u8 *)rec + 0x15C) = 0x200; /* PS1-layout: a word over f15C and f15E; matching: the word store then the overlapping f15E store; combining them into the final value changes the code */
    m->rot.x = 0;
    m->rot.z = 0;
    rec->f78 = 0;
    rec->f44 = 0;
    rec->f46 = 0;
    m->fix.x = (s32)((u32)m->pos.x << 16);
    m->fix.y = (s32)((u32)m->pos.y << 16);
    m->pos2.y = (u16)m->pos.y;
    rec->f15E = 0x4210;
    m->fix.z = (s32)((u32)m->pos.z << 16);
    m->pos2.z = (u16)m->pos.z;
    m->rot2.x = (u16)m->rot.x;
    m->rot2.y = (u16)m->rot.y;
    m->rot2.z = (u16)m->rot.z;
    m->fix2.x = m->fix.x;
    m->fix2.y = m->fix.y;
    m->fix2.z = m->fix.z;
    m->pos2.x = (u16)m->pos.x;
    rec->f48 = 0;
    rec->f4C = 0;
    rec->f4E = 0;
    rec->f50 = 0;
    rec->f64 = 0x80;
    func_800322A8((u8 *)rec, (s8)rec->f0E, 0);
    rec->f0D = 0;
    rec->f08 = (u8)(rec->f08 + 1);
}
#else
INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text_8010D2E8", func_8010E234);
#endif

s32 func_8010EB68(void);

/* Turns f56 (+0x56) by func_80031D5C(D_8012BA38, f56, f64) (mask 0xFFF); while the turn is non-zero or func_8003A13C() is
 * non-zero calls func_80032488(record). Otherwise picks by mask 0x80 of f03 and by func_8010EB68() (narrowed to s16): bit set,
 * non-zero: func_80053A08(0, 0x48), f09 = 0xA; bit set, zero: func_80053A08(0, 0x7C), f09 = 0xFF; bit clear, non-zero:
 * func_80053A08(0, 0x66) when Sce_flag_test(0x232) is set and Sce_flag_test(0x233) is not, else 0x65, f09 = 0; bit clear,
 * zero: the same test with 0x61 / 0x60, f09 = 8. Then func_800322A8(record, 8, 0), f0E = 8, f0D = 1, f0B = 1 and next mode
 * f08 (+0x08). */
void func_8010E34C(StgRec *r) {
    s32 n;

    n = func_80031D5C((s32)D_8012BA38, (s32)r->f56, (s32)r->f64);
    r->f56 = ((u16)r->f56 + n) & 0xFFF;
    if ((((u32)n << 0x10) == 0) && (func_8003A13C() == 0)) {
        if (r->f03 & 0x80) {
            /* the (s16) narrows the result like the original (sll 16); widening it changes 7 lines and shrinks the function from 376 to 372 bytes */
            if ((s16)func_8010EB68() != 0) {
                func_80053A08(0, 0x48);
                r->f09 = 0xA;
            } else {
                func_80053A08(0, 0x7C);
                r->f09 = 0xFF;
            }
        /* same (s16) narrowing as above */
        } else if ((s16)func_8010EB68() != 0) {
            /* one call per arm: a shared a1 local or ?: moves the a0 load out of the branch delay slots */
            if (Sce_flag_test(0x232) != 0 && Sce_flag_test(0x233) == 0) {
                func_80053A08(0, 0x66);
            } else {
                func_80053A08(0, 0x65);
            }
            r->f09 = 0;
        } else {
            /* one call per arm, as above */
            if (Sce_flag_test(0x232) != 0 && Sce_flag_test(0x233) == 0) {
                func_80053A08(0, 0x61);
            } else {
                func_80053A08(0, 0x60);
            }
            r->f09 = 8;
        }
        func_800322A8((u8 *)r, 8, 0);
        r->f0E = 8;
        r->f0D = 1;
        r->f0B = 1;
        r->f08 = r->f08 + 1;
        return;
    }
    func_80032488(r);
}
