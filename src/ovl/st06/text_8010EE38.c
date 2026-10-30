#include "common.h"
#include "ps1ptr.h"
#include "psyq/libgte.h"
#include "stgturn.h"
#include "stgmove.h"
#include "ovl/stgrec.h"
#include "stgqueue.h"
#include "movecheck.h"
#include "psyq/libc.h"
#include "actoranim.h"
#include "scene.h"
#include "memmap.h"
#include "objhdr.h"
#include "ovl/titlectl.h"
#include "playerpos.h"
#include "plwork.h"
#include "ovl/st06_decls.h"
s32 func_8010F024(StgRec *);

/* State handler (f08) of a scripted actor, the sibling of func_8010CAD8: 0 sets the record up (func_8010EF94), 1 waits for func_8010F024, 2 turns the actor
 * toward the player and, when the turn is done and the window is idle, asks for window 0x14 and sets fAC to 8, 3 waits for the window to close and restores the
 * camera, 4 gives the player back (bit 0x80 of fBD cleared, flag 2 set) and returns to state 1. Every state ends with func_80051B68(actor, 1, -1, 0). */
void func_8010EE38(StgRec *actor) {
    PL_WORK *pl = (PL_WORK *)D_800B51B0;
    s32 turn;

    switch (actor->f08) {
    case 0:
        func_8010EF94(actor);
        actor->f08 = actor->f08 + 1;
        break;
    case 1:
        if (func_8010F024(actor) != 0) {
            actor->f08 = actor->f08 + 1;
        }
        break;
    case 2:
        turn = func_80031BEC((SVECTOR *)&actor->pos, (SVECTOR *)&pl->pos, actor->f56, actor->f64);
        actor->f56 = (actor->f56 + turn) & 0xFFF;
        if (((u32)turn << 0x10) == 0) {
            if (func_8003A13C() == 0) {
                func_80053A08(0, 0x14);
                actor->fAC = 8;
                actor->f08 = actor->f08 + 1;
            }
        }
        break;
    case 3:
        if (!(D_80098A58 & 0x08000000)) {
            Camera_move_end_scene_restore();
            actor->f08 = actor->f08 + 1;
        }
        break;
    case 4:
        if (func_8003A13C() == 0) {
            pl->fBD = pl->fBD & 0x7F;
            pl->f00 |= 2;
            actor->f08 = 1;
        }
        break;
    }
    func_80051B68((u8 *)actor, 1, -1, 0U);
}

/* Initialises the record: ORs 2 into f00, func_8002F9C4(record, 0), f158 = 0x02000200, the word at +0x15C = 0x200,
 * f15E = 0x4210, f78 = 0, pos.y = func_80048E6C(record) with f20 (+0x20) = pos.y << 16, f10 (+0x10) = &D_801251F8, f6E, fB0,
 * fB2 and fAC = 0, fAD = 0xFF. */
void func_8010EF94(StgRec *arg0) {
    s16 temp_v0;

    arg0->f00 |= 2;
    func_8002F9C4((u8 *)arg0, NULL);
    arg0->f158 = 0x02000200;
    *(u32 *)((u8 *)arg0 + 0x15C) = 0x200; /* PS1-layout: a word store into the halfword pair at 0x15C */
    arg0->f15E = 0x4210;
    arg0->f78 = 0;
    temp_v0 = func_80048E6C((u8 *)arg0);
    arg0->pos.y = temp_v0;
    arg0->f20 = (s32)((u32)temp_v0 << 0x10);
    arg0->f10 = (s32)PS1_A(D_801251F8);
    arg0->f6E = 0;
    arg0->fB0 = 0;
    arg0->fB2 = 0;
    arg0->fAC = 0;
    arg0->fAD = 0xFF;
}

extern s32 D_8012BA40[4];
/* Returns 1 when D_800B5334 equals the record's address, else 0. On 1: f64 (+0x64) = |func_80031BEC(pos, Player_work pos,
 * f56, 0x800)| / 8, the player's f184 = 0, mask 0x02 of its f00 cleared and 0x80 ORed into its byte +0xBD,
 * D_8012BA40 = (f180[0].vx, f180[0].vy - 0x20, f180[0].vz) and
 * Camera_move_start_scene_hold(D_8012BA40, 0x100, func_80031198(Player_work pos, pos) + 0x800, D_800A396C). */
s32 func_8010F024(StgRec *arg0) {
    PL_WORK *pl = (PL_WORK *)D_800B51B0;
    s32 turn;

    if (D_800B5334 == PS1_A(arg0)) {
        SVECTOR *pos = (SVECTOR *)&arg0->pos;
        SVECTOR *plpos = (SVECTOR *)&pl->pos;

        /* Matching form: the bearing call is repeated in each arm, as in the original; the sign test is not cached. */
        if ((s16)func_80031BEC(pos, plpos, arg0->f56, 0x800) < 0) {
            turn = (u32)-(s16)func_80031BEC(pos, plpos, arg0->f56, 0x800) >> 3;
        } else {
            turn = (s16)func_80031BEC(pos, plpos, arg0->f56, 0x800) >> 3; /* matching: the (s16) casts of the turn (without them 6 differing lines, 304 -> 300 B) */
        }
        arg0->f64 = turn;
        pl->f184 = 0;
        pl->f00 &= 0xFD;
        pl->fBD |= 0x80;
        D_8012BA40[0] = arg0->f180[0].vx;
        D_8012BA40[1] = arg0->f180[0].vy - 0x20;
        D_8012BA40[2] = arg0->f180[0].vz;
        Camera_move_start_scene_hold(D_8012BA40, 0x100, func_80031198((SVECTOR *)&pl->pos, (SVECTOR *)&arg0->pos) + 0x800, D_800A396C);
        return 1;
    }
    return 0;
}

void func_8003346C(u8 *);
s32 func_80110A54(StgRec *);
extern u32 D_80125204[];

/* Copies fAC to fAD, 8 bytes from pos to +0x2C, 16 bytes from +0x1C to +0x34 and 8 bytes from +0x54 to +0x5C; f15E = 0x4210,
 * f32E = rand(); calls the handler D_80125204[f08] (f08 at +0x08). When mask 0x10 of f32C is set: calls
 * func_80032304(record, fAC, 0) if fAC differs from fAD, else func_80032538(record); unless f08 == 4 it moves f38 and f3A of
 * the group at +0x328 (+/- the signed byte at +0x365 * 0x28 when mask 0x100 of the group's f04 is set, else both by f44 / 2, mask
 * 0xFFF) and stores them to scratchpad 0x150 and 0x158; then func_8003346C(record). Otherwise func_800322A8(record, fAC, fA4).
 * When mask 8 of the group's f04 is set calls func_80110A54(record). Ends with func_8002CA10(&f180[0], 0xC0, 0x200, 0). */
void func_8010F154(ObjHdr *h) {
    StgGrp328 *grp;
    u8 anim; /* matching: narrow local; s32/u32 changes 2 lines (fAD != anim compares the byte as the original does) */

    ((StgRec *)h)->fAD = ((StgRec *)h)->fAC;
    *(Bytes8 *)((u8 *)h + 0x2C) = *(Bytes8 *)&((StgRec *)h)->pos; /* PS1-layout */
    *(Quad4 *)((u8 *)h + 0x34) = *(Quad4 *)((u8 *)h + 0x1C); /* PS1-layout */
    *(Bytes8 *)((u8 *)h + 0x5C) = *(Bytes8 *)((u8 *)h + 0x54); /* PS1-layout */
    ((StgRec *)h)->f15E = 0x4210;
    ((StgRec *)h)->f32E = rand();
    PS1_FN(StgFn, D_80125204[((StgRec *)h)->f08])((StgRec *)h);
    grp = (StgGrp328 *)((u8 *)h + 0x328); /* PS1-layout */
    if ((((StgRec *)h)->f32C & 0x10) != 0) {
        anim = ((StgRec *)h)->fAC;
        if (((StgRec *)h)->fAD != anim) {
            func_80032304((u8 *)h, anim, 0);
        } else {
            func_80032538(h);
        }
        if (((StgRec *)h)->f08 != 4) {
            if ((grp->f04 & 0x100) != 0) {
                grp->f38 = (grp->f38 + *(s8 *)((u8 *)grp + 0x3D) * 0x28) & 0xFFF; /* PS1-layout: the direction byte */
                grp->f3A = (grp->f3A - *(s8 *)((u8 *)grp + 0x3D) * 0x28) & 0xFFF; /* PS1-layout */
            } else {
                /* matching: f44 is reread for each sum; caching it in a local changes 26 lines and grows the function from 520 to 524 bytes */
                grp->f38 = (grp->f38 + ((s16)*(u16 *)&((StgRec *)h)->f44 >> 1)) & 0xFFF;
                grp->f3A = (grp->f3A + ((s16)*(u16 *)&((StgRec *)h)->f44 >> 1)) & 0xFFF;
            }
            *(u16 *)MEMMAP_PTR(SCRATCHPAD(0x150)) = grp->f38;
            *(u16 *)MEMMAP_PTR(SCRATCHPAD(0x158)) = *(u16 *)((u8 *)grp + 0x3A); /* PS1-layout; matching: read through a raw cast, not grp->f3A (the field read is hoisted above the scratchpad store above it) */
        }
        func_8003346C((u8 *)h);
    } else {
        func_800322A8((u8 *)h, (u8)((StgRec *)h)->fAC, ((StgRec *)h)->fA4);
    }
    if ((grp->f04 & 8) != 0) {
        func_80110A54((StgRec *)h);
    }
    func_8002CA10(&((StgRec *)h)->f180[0], 0xC0, 0x200, 0);
}

extern u8 D_80125240[];

/* Initialises the record: f54, f58, the word at +0x64, +0x330, +0x334, f340, f344, the word at f354, f362 and f360 = 0, ORs 2 into f00,
 * func_8002F9C4(record, &f03), f158 = 0x02000200, the word at +0x15C = 0x200, f32C = 0x5E. f6E = byte 8 of the
 * entry D_80098844[f02] shifted left by 4 when f03 is 0, else by 3; fB0 and fB2 = f6E; f78 = &D_80125240. The mode f08 is
 * 4 when mask 0x02 of f0C is set, else 3 when mask 0x10 is set, else 1; f09 = 0 and the halfword over state and f0B = 0.
 * Then func_800322A8(record, 0, 0) and last f15E = 0x4210. */
void func_8010F35C(StgRec *arg0) {
    u16 type_size; /* halfword copy of f6E: s32/u32 here changes 1 line (formlint) */
    u8 flags; /* byte copy of f0C: s32/u32 here changes 1 line (formlint) */

    arg0->f54 = 0;
    arg0->f58 = 0;
    *(u32 *)((u8 *)arg0 + 0x64) /* PS1-layout: a word store over two halfwords */ = 0;
    arg0->f00 |= 2;
    func_8002F9C4((u8 *)arg0, (u8 *)arg0 + 3); /* PS1-layout: the address of f03 */
    arg0->f158 = 0x02000200;
    *(u32 *)((u8 *)arg0 + 0x15C) /* PS1-layout: a word store over two halfwords */ = 0x200;
    arg0->f32C = 0x5E;
    *(u32 *)((u8 *)arg0 + 0x330) /* PS1-layout: a word store over two halfwords */ = 0;
    *(u32 *)((u8 *)arg0 + 0x334) /* PS1-layout: a word store over two halfwords */ = 0;
    arg0->f340 = 0;
    arg0->f344 = 0;
    *(u32 *)&arg0->f354 = 0;
    arg0->f362 = 0;
    arg0->f360 = 0;
    /* f02 is read in both arms: caching it in a local changes 9 lines and shrinks the function from 308 to 304 bytes (formlint) */
    if (arg0->f03 == 0) {
        arg0->f6E = PS1_P(u8, PS1_P(u32, D_80098844)[arg0->f02])[8] << 4;
    } else {
        arg0->f6E = PS1_P(u8, PS1_P(u32, D_80098844)[arg0->f02])[8] << 3;
    }
    type_size = arg0->f6E;
    flags = arg0->f0C;
    arg0->f78 = PS1_A(D_80125240);
    arg0->fB0 = type_size;
    arg0->fB2 = type_size;
    /* f09 = 0 is stored in each arm: one store after the if leaves the sb after the call arguments (4 lines differ) */
    if (flags & 2) {
        arg0->f08 = 4;
        arg0->f09 = 0;
    } else if (flags & 0x10) {
        arg0->f08 = 3;
        arg0->f09 = 0;
    } else {
        arg0->f08 = 1;
        arg0->f09 = 0;
    }
    ((StgStateHw *)arg0)->state_f0B = 0; /* PS1-layout: a halfword over state and f0B */
    func_800322A8((u8 *)arg0, 0, 0);
    arg0->f15E = 0x4210;
}

/* When mask 2 of f32C is set calls func_80110AF0(); calls the handler D_80125218[f09] (f09 at +0x09); when mask 1 of f32C is
 * set calls func_801107A0(record), clears the halfword over state and f0B and clears mask 1 of f32C; then
 * func_80051B68(record, 1, 0, 0x01000008) and f340 = 0. */
void func_8010F490(StgRec *arg0) {
    u32 flags;

    if ((arg0->f32C & 2) != 0) {
        func_80110AF0(arg0);
    }
    PS1_FN(StgFn, D_80125218[arg0->f09])(arg0);
    if ((arg0->f32C & 1) != 0) {
        func_801107A0(arg0);
        flags = arg0->f32C;
        ((StgStateHw *)arg0)->state_f0B = 0;
        arg0->f32C = flags & 0xFFFE;
    }
    func_80051B68((u8 *)arg0, 1, 0, 0x01000008);
    arg0->f340 = 0;
}

void func_80047148(void *, void *);
void func_80052528(s32 arg0);

/* Switch on the state byte (+0x0A). 0: f330 = 0xF, fAC = 0xB when f09 is non-zero, next state. 1: decrements f330; every
 * fourth value calls func_80110734(&f180[f330 >> 2]); at 0: func_80052528(record), func_80047148(record, &f180), ORs 1 into
 * f0C and goes to the next state. */
void func_8010F53C(StgRec *arg0) {
    s32 st = arg0->state; /* signed: slti, not sltiu, in the original */

    if (st != 1) {
        if (st >= 2) {
            return;
        }
        if (st != 0) {
            return;
        }
        arg0->f330 = 0xF;
        if (arg0->f09 != 0) {
            arg0->fAC = 0xB;
        }
        arg0->state++;
        return;
    }
    arg0->f330--;
    if (!(arg0->f330 & 3)) {
        func_80110734((StgPos *)&arg0->f180[arg0->f330 >> 2]);
    }
    if (arg0->f330 == 0) {
        func_80052528(PS1_A(arg0));
        func_80047148(arg0, &arg0->f180);
        arg0->f0C |= 1;
        arg0->state++;
    }
}

void func_80110498(StgRec *);

/* Switch on f0D (+0x0D). 0: fAC = 1. 1: fAC = 1, then on the state byte (+0x0A): 0: f44 = 0x80, func_8002FEA4(record, 0x80, 0, 0)
 * and, once pos.x is negative, f330 = 0x80 and next state; 1: f56 (+0x56) += 0x10 (mask 0xFFF), byte +0x365 = 1, decrements
 * f330 and goes to the next state at 0; 2: f44 = 0x80, func_8002FEA4(record, 0x80, 0, 0); afterwards clears mask 2 of f00 when
 * f332 == 0x3E8. 2: func_80110498(record); clears mask 2 of f00 when f332 is 0 or 0x578 and ORs it in when f332 == 0x3E8.
 * 3: clears mask 2 of f00. Always increments f332 (+0x332). */
void func_8010F618(StgRec *arg0) {
    StgGrp328 *grp = (StgGrp328 *)((u8 *)arg0 + 0x328); /* PS1-layout: the group at 0x328 */
    s32 hit;

    switch (arg0->f0D) {
    case 0:
        arg0->fAC = 1;
        break;
    case 1:
        arg0->fAC = 1;
        switch (arg0->state) {
        case 0:
            arg0->f44 = 0x80;
            func_8002FEA4((u8 *)arg0, 0x80, 0, 0);
            if (arg0->pos.x < 0) {
                arg0->f330 = 0x80;
                arg0->state = arg0->state + 1;
            }
            break;
        case 1:
            arg0->f56 = (arg0->f56 + 0x10) & 0xFFF;
            *(u8 *)((u8 *)arg0 + 0x365) = 1; /* PS1-layout */
            /* matching: f330 is reread for the shift test (sll); caching it in a local changes 13 lines and shrinks the function from 464 to 460 bytes */
            arg0->f330 = arg0->f330 - 1;
            if (((u32)arg0->f330 << 16) == 0) {
                arg0->state = arg0->state + 1;
            }
            break;
        case 2:
            arg0->f44 = 0x80;
            func_8002FEA4((u8 *)arg0, 0x80, 0, 0);
            break;
        }
        if ((s16)grp->f0A == 0x3E8) {
            arg0->f00 &= 0xFD;
        }
        break;
    case 2:
        func_80110498(arg0);
        hit = arg0->f332;
        if (hit == 0 || hit == 0x578) {
            arg0->f00 &= 0xFD;
        }
        if ((s16)grp->f0A == 0x3E8) {
            arg0->f00 |= 2;
        }
        break;
    case 3:
        arg0->f00 &= 0xFD;
        break;
    }
    grp->f0A = grp->f0A + 1;
}

/* When mask 2 of f32C is set calls func_80110AF0(); calls the handler D_80125234[f09] (f09 at +0x09); f340 = 0. */
void func_8010F7E8(StgRec *arg0) {
    if (arg0->f32C & 2) {
        func_80110AF0(arg0);
    }
    PS1_FN(StgFn, D_80125234[arg0->f09])(arg0);
    arg0->f340 = 0;
}

/* fAC = 0. While f330 is non-zero decrements it and returns; once it is zero: pos.y = func_80048E6C(record), f20 (+0x20) = pos.y << 16
 * and ORs 0x81 into f32C. */
void func_8010F850(StgRec *arg0) {
    s32 temp_v0;

    arg0->fAC = 0;
    if (arg0->f330 != 0) {
        arg0->f330 = arg0->f330 - 1;
        return;
    }
    temp_v0 = func_80048E6C((u8 *)arg0);
    arg0->pos.y = temp_v0;
    arg0->f20 = (s32)((u32)temp_v0 << 0x10);
    arg0->f32C = arg0->f32C | 0x81;
}

/* Step of a stage object with the flag group at +0x328 (flags f04, timer f08, direction byte f3D): counts the animation timer at f332 down (sound 0xEA
 * when it runs out), turns the object by the direction byte and moves it by 0x100 (0x200 when f03 is set); the move ends (finished) on a tile hit, when the
 * position leaves the allowed box, or when the floor heights probed 0x6C to either side differ from the one saved at pos2.y (flag 0x80). Finishing restores pos/fix
 * from pos2/fix2 and clears the state. */
void func_8010F8B0(StgRec *arg0) {
    u8 finished = 0; /* matching form: a byte flag; an s32 local changes 17 listing lines and shrinks the function from 1028 to 1020 bytes */
    StgSub328 *grp = (StgSub328 *)((u8 *)arg0 + 0x328); /* PS1-layout */
    s32 hit_word;
    s32 tile_row;
    StgPos probe;
    s16 row_a; /* narrow (s16) floor heights: the original extends them at each use; s32 changes the registers */
    s16 row_b;
    s16 low;

    arg0->fAC = 1;
    if (arg0->f332 == 0) {
        func_8001A050(0xEA, &arg0->pos);
        arg0->f332 = 9;
    } else {
        arg0->f332 = arg0->f332 - 1;
    }
    if (grp->f08 != 0) {
        grp->f08 = grp->f08 - 1;
        arg0->f56 = (arg0->f56 + grp->f3D * 4) & 0xFFF;
        if (arg0->f03 == 0) {
            arg0->f44 = 0x100;
        } else {
            arg0->f44 = 0x200;
        }
        func_8002FEA4((u8 *)arg0, arg0->f44, 0, 0);
        hit_word = func_80049C24((u8 *)arg0);
        if (hit_word != 0 && (tile_row = func_80037BB4(hit_word)) > 0) {
            finished = 1;
            grp->f04 |= 0x200;
        } else if (hit_word != 0 && tile_row == -1) {
            finished = 1;
            grp->f04 |= 0x1000;
        } else if ((u16)(arg0->pos.x + 0x275F) >= 0x52C0) {
            finished = 1;
            grp->f04 |= 0x1000;
        } else if ((u16)(arg0->pos.x + 0x1BFF) < 0x1000 && arg0->pos.z >= 0xF61) {
            finished = 1;
            grp->f04 |= 0x1000;
        } else if ((u16)(arg0->pos.x + 0x275F) < 0xB60 && arg0->pos.z >= 0x401 && arg0->pos.z - arg0->pos.x >= 0x2B61) {
            finished = 1;
            grp->f04 |= 0x1000;
        } else if (grp->f04 & 0x80) {
            probe = arg0->pos;
            if ((u16)(arg0->f56 - 0x400) >= 0x800) {
                probe.z = probe.z - 0x6C;
            } else {
                probe.z = probe.z + 0x6C;
            }
            row_a = func_80048EA4((u8 *)&probe, NULL, arg0->f46, arg0->f01);
            /* matching form: the absolute value of the height difference is spelled out as a ?: so the two sign branches stay */
            if ((row_a - ((StgMove *)arg0)->pos2.y < 0 ? -(row_a - ((StgMove *)arg0)->pos2.y) : row_a - ((StgMove *)arg0)->pos2.y) > 0) {
                finished = 1;
                grp->f04 |= 0x1000;
            } else {
                probe = arg0->pos;
                if ((u16)arg0->f56 < 0x800) {
                    probe.x = probe.x - 0x6C;
                } else {
                    probe.x = probe.x + 0x6C;
                }
                row_b = func_80048EA4((u8 *)&probe, NULL, arg0->f46, arg0->f01);
                /* matching form: absolute value spelled out as a ?: (see above) */
                if ((row_b - ((StgMove *)arg0)->pos2.y < 0 ? -(row_b - ((StgMove *)arg0)->pos2.y) : row_b - ((StgMove *)arg0)->pos2.y) > 0) {
                    finished = 1;
                    grp->f04 |= 0x1000;
                } else if (finished == 0) { /* matching form: always true here, the original tests the flag again */
                    low = row_a;
                    if (low > row_b) {
                        low = row_b;
                    }
                    arg0->pos.y = low;
                    arg0->f20 = (u32)low << 16;
                }
            }
        }
    } else {
        arg0->f44 = 0;
        grp->f04 |= 1;
    }
    if (finished != 0) {
        *(u16 *)((u8 *)grp + 0xA) = 0; /* PS1-layout: StgRec f332 */
        ((StgMove *)arg0)->pos = ((StgMove *)arg0)->pos2;
        ((StgMove *)arg0)->fix = ((StgMove *)arg0)->fix2;
        arg0->f44 = 0;
        arg0->fAC = 0;
        grp->f04 = (grp->f04 & 0xFFBF) | 1;
    }
}

/* fAC = 0. While f330 is non-zero: decrements it, f44 = 0 and f56 (+0x56) += the signed byte at +0x365 * 0x10 (mask 0xFFF),
 * then returns; once it is zero ORs 0x41 into f32C. */
void func_8010FCB4(StgRec *arg0) {

    arg0->fAC = 0;
    if (arg0->f330 != 0) {
        arg0->f330 = arg0->f330 - 1;
        arg0->f44 = 0;
        arg0->f56 = (arg0->f56 + (*(s8 *)((u8 *)arg0 + 0x365) /* PS1-layout */ * 0x10)) & 0xFFF;
        return;
    }
    arg0->f32C |= 0x41;
}

/* Two-state step of a stage object with the flag group at +0x328, run through the table that holds it (f0B is 0 on the first frame of a state and 1 after; state is 0 or 1). First frame of state 0: animation 4, the countdown f330 = 0x8D, f332 = 0; of state 1: animation 5 or 6 by bit 0 of f332. State 0 then counts f330 down,
 * and while fA6 == 1 counts f332 up, steps the object by 0x100 (0x200 when f03 is set) and probes the hit word func_80049C24 returns: with the scene byte D_800C4C48 clear
 * it notes the hit (func_80037738) and, by main's func_80037BB4 result (tile_row, 0 = none), spawns the effect at the position at +0x190 or +0x1A0 (bit 0 of the flag
 * halfword at +0x328+0xA picks) and sets bit 0x400 of f32C for kind 9 or finishes; the position is then restored from pos2/fix2. When it finishes (a miss, a hit
 * of tile_row below 6, or the countdown out) the state advances. State 1 waits for fA7 == -1 and resets to state 0 with flags 0x801 set in f32C. */
void func_8010FD0C(StgRec *obj) {
    u8 finished = 0;
    St06Hit328 *grp = (St06Hit328 *)((u8 *)obj + 0x328); /* PS1-layout */
    s32 hit_word;
    s32 tile_row;
    StgPos *spark_pos;
    u16 countdown;

    if (obj->f0B == 0) {
        obj->f0B = 1;
        switch (obj->state) {
        case 0:
            obj->fAC = 4;
            obj->f330 = 0x8D;
            obj->f332 = 0;
            return;
        case 1:
            if (obj->f332 & 1) {
                obj->fAC = 5;
                return;
            }
            obj->fAC = 6;
            return;
        }
    } else {
        switch (obj->state) {
        case 0:
            countdown = obj->f330 - 1;
            obj->f330 = countdown;
            if ((s32)((u32)countdown << 16) != 0) { /* matching form: the countdown halfword is tested by the shift, as the original does */
                if (obj->fA6 == 1) {
                    obj->f332 = obj->f332 + 1;
                    if (obj->f03 == 0) {
                        obj->f44 = 0x100;
                    } else {
                        obj->f44 = 0x200;
                    }
                    func_8002FEA4((u8 *)obj, obj->f44, 0, 0);
                    hit_word = func_80049C24((u8 *)obj);
                    if (hit_word != 0) {
                        tile_row = func_80037BB4(hit_word);
                        if (D_800C4C48[0] == 0) {
                            func_80037738(hit_word, 5);
                            if (tile_row != 0) {
                                spark_pos = (StgPos *)&obj->f180[2];
                                if (!(grp->f0A & 1)) {
                                    spark_pos = (StgPos *)&obj->f180[4];
                                }
                                func_80110734(spark_pos);
                                if (tile_row >= 6) {
                                    if ((s16)grp->f0A == 9) {
                                        grp->f04 |= 0x400;
                                    }
                                } else {
                                    finished = 1;
                                }
                                func_8001A050(0xEC, &((StgMove *)obj)->pos);
                            } else {
                                finished = 1;
                            }
                        }
                    } else {
                        finished = 1;
                    }
                    ((StgMove *)obj)->pos = ((StgMove *)obj)->pos2;
                    ((StgMove *)obj)->fix = ((StgMove *)obj)->fix2;
                    obj->f44 = 0;
                }
            } else {
                finished = 1;
            }
            if (finished != 0) {
                obj->f0B = 0;
                obj->state = obj->state + 1;
            }
            return;
        case 1:
            if (obj->fA7 == -1) {
                ((StgStateHw *)obj)->state_f0B = 0; /* PS1-layout: state and f0B cleared together */
                obj->f332 = 0;
                obj->f330 = 0;
                obj->f32C |= 0x801;
            }
            break;
        }
    }
}
