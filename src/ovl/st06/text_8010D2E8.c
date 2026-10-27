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

void func_8010D680(StgRec *r, s32 arg1) {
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

/* The same function as st04's func_8010528C (identical asm: tools/families.py). */
s32 func_8010D8A4(StgRec *arg0) {
    PL_WORK *pl = (PL_WORK *)D_800B51B0;
    SVECTOR *pos;
    SVECTOR *ppos;

    if (D_800B5334 == PS1_A(arg0)) {
        pos = (SVECTOR *)&arg0->pos;
        ppos = (SVECTOR *)&pl->pos;
        /* |angle| >> 3: the call is repeated in the condition and in each arm (no shared temporary) */
        arg0->f64 = ((s16)func_80031BEC(pos, ppos, arg0->f56, 0x800) < 0) ? ((u32)-(s16)func_80031BEC(pos, ppos, arg0->f56, 0x800) >> 3)
                                                                     : ((s16)func_80031BEC(pos, ppos, arg0->f56, 0x800) >> 3);
        pl->f184 = 0;
        pl->f00 &= 0xFD;
        pl->fBD |= 0x40;
        D_8012BA20[0] = arg0->f180[0].vx;
        D_8012BA20[1] = arg0->f180[0].vy - 0x20;
        D_8012BA20[2] = arg0->f180[0].vz;
        Camera_move_start_scene_hold(D_8012BA20, 0x100, func_80031198((SVECTOR *)&pl->pos, (SVECTOR *)&arg0->pos) + 0x800, D_800A396C);
        return 1;
    }
    return 0;
}

extern u32 D_801251B8[];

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

void func_8010DAE0(StgRec *arg0) {
    StgMove *m = (StgMove *)arg0;

    arg0->f00 |= 2;
    func_8002F9C4((u8 *)arg0, NULL);
    arg0->f158 = 0x02000200;
    *(u32 *)((u8 *)arg0 + 0x15C) = 0x200; /* PS1-layout: a word over f15C and f15E */
    m->rot.x = 0;
    m->rot.z = 0;
    m->fix.x = (s32)((u32)m->pos.x << 16);
    m->fix.y = (s32)((u32)m->pos.y << 16);
    arg0->f78 = 0;
    arg0->f10 = 0;
    arg0->f44 = 0;
    arg0->f46 = 0;
    arg0->f15E = 0x4210;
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
    arg0->f48 = 0;
    arg0->f4C = 0;
    arg0->f4E = 0;
    arg0->f50 = 0;
    arg0->f09 = 0;
    arg0->f64 = 0x80;
    func_800322A8((u8 *)arg0, (s8)arg0->f0E, 0);
    arg0->f0D = 0;
    arg0->f08 = (u8)(arg0->f08 + 1);
}

void func_8010DBF4(StgRec *arg0) {
    PL_WORK *pl = (PL_WORK *)D_800B51B0;
    s32 v[4];
    SVECTOR *rec_pos;

    PS1_RESIDUE(v[3]); /* Camera_move_start_scene_hold's helper copies four words; the fourth is stack residue on the PS1 */
    if (D_800B5334 == PS1_A(arg0)) {
        rec_pos = (SVECTOR *)&arg0->pos;
        D_800B5334 = 0;
        pl->f00 &= 0xFD;
        pl->fBD |= 0x80;
        /* codegen: the coordinates are read through s16 views of the members (plain member reads are scheduled above the flag stores) */
        v[0] = *(s16 *)&arg0->f180[0].vx;
        v[1] = *(s16 *)&arg0->f180[0].vy - 0x20;
        v[2] = *(s16 *)&arg0->f180[0].vz;
        Camera_move_start_scene_hold(v, 0x100, func_80031198((SVECTOR *)&pl->pos, rec_pos) + 0x800, D_800A396C);
        func_800322A8((u8 *)arg0, 1, 0);
        D_8012BA30 = func_80031198(rec_pos, (SVECTOR *)&pl->pos);
        arg0->f08 = 2;
        return;
    }
    if (arg0->f0D == 0) {
        func_80032488(arg0);
        return;
    }
    func_800322A8((u8 *)arg0, (s8)arg0->f0E, 0);
    arg0->f0D = 0;
}

void func_8010DD0C(StgRec *arg0) {
    func_8002FEA4((u8 *)arg0, arg0->f44, 0, 0);
    if (arg0->f0D == 0) {
        func_80032488(arg0);
        return;
    }
    func_800322A8((u8 *)arg0, (s8)arg0->f0E, 0);
    arg0->f0D = 0;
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

void func_8010DF30(StgRec *arg0) {
    if (D_800987B0[0] == 0) {
        Camera_move_end_scene_restore();
        func_800322A8((u8 *)arg0, 1, 0);
        arg0->f08 = arg0->f08 + 1;
        return;
    }
    func_80032488(arg0);
}

void func_8010DF94(StgRec *arg0) {
    s16 temp_v0;
    PL_WORK *pl;

    temp_v0 = func_80031D5C(arg0->f5E, arg0->f56, arg0->f64);
    arg0->f56 = (s16)(((u16)arg0->f56 + temp_v0) & 0xFFF);
    pl = (PL_WORK *)D_800B51B0;
    if ((((u32)temp_v0 << 0x10) == 0) && (func_8003A13C() == 0)) {
        func_800322A8((u8 *)arg0, 0, 0);
        arg0->f09 = 0;
        D_800B526D &= 0x7F;
        pl->f00 |= 2;
        arg0->f08 = 1;
        return;
    }
    func_80032488(arg0);
}

extern u32 D_801251E0[];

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

void func_8010E11C(StgRec *arg0) {
    PL_WORK *pl = (PL_WORK *)D_800B51B0;
    s32 v[4];
    SVECTOR *rec_pos;

    PS1_RESIDUE(v[3]); /* Camera_move_start_scene_hold's helper copies four words; the fourth is stack residue on the PS1 */
    if (D_800B5334 == PS1_A(arg0)) {
        rec_pos = (SVECTOR *)&arg0->pos;
        D_800B5334 = 0;
        pl->f00 &= 0xFD;
        pl->fBD |= 0x80;
        /* codegen: the coordinates are read through s16 views of the members (plain member reads are scheduled above the flag stores) */
        v[0] = *(s16 *)&arg0->f180[0].vx;
        v[1] = *(s16 *)&arg0->f180[0].vy - 0x20;
        v[2] = *(s16 *)&arg0->f180[0].vz;
        Camera_move_start_scene_hold(v, 0x100, func_80031198((SVECTOR *)&pl->pos, rec_pos) + 0x800, D_800A396C);
        func_800322A8((u8 *)arg0, 1, 0);
        D_8012BA38 = func_80031198(rec_pos, (SVECTOR *)&pl->pos);
        arg0->f08 = 2;
        return;
    }
    if (arg0->f0D == 0) {
        func_80032488(arg0);
        return;
    }
    func_800322A8((u8 *)arg0, (s8)arg0->f0E, 0);
    arg0->f0D = 0;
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
