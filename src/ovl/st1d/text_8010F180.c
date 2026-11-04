#include "nearobj.h"
#include "common.h"
#include "ps1ptr.h"
#include "memmap.h"
#include "ovl/stgrec.h"
#include "stgqueue.h"
#include "scene.h"
#include "objhdr.h"
#include "psyq/libc.h"
#include "plwork.h"
#include "actorhelpers.h"
#include "stgmove.h"
#include "ovl/st1d_decls.h"
/* Per frame. While f03 == 2 it fades the colour in f15E (5-bit channel bytes at +0x64..+0x66). Switch on
 * state: 0/1 move with func_8002FFC4, 2 and 3/4 wait for the animation end (fA7 == -1) and reset the
 * state, 4 also turns f56. Then func_80048E6C == pos.y with mask 0x300000 of +0xC8 == 0x100000 plays
 * animation 9 or 0xB and sets state 2. The same function as st1d's func_8010A570 (f44 0x80, not 0x50). */
void func_8010F180(StgRec *arg0) {
    u8 *ext;
    u8 *ctl;
    u8 *chan;
    s32 color;
    u8 red, green, blue; /* narrow locals: widening them changes 4 to 13 lines (r 12, g 13, b 4) of the load/shift scheduling */
    s32 ground_y;

    ext = (u8 *)arg0 + 0x348; /* PS1-layout */
    ctl = (u8 *)arg0 + 0xC4; /* PS1-layout */
    if (arg0->f03 == 2) {
        chan = (u8 *)arg0 + 0x64; /* PS1-layout: three colour channel bytes */
        red = chan[0] & 0x1F; /* PS1-layout */
        green = chan[1] & 0x1F; /* PS1-layout */
        blue = chan[2] & 0x1F; /* PS1-layout */
        arg0->f15E = red | ((u32)green << 5) | ((u32)blue << 10);
        chan[2]++; /* PS1-layout */
        color = arg0->f15E | ~0x7FFF;
        arg0->f15E = color;
        if ((s8)chan[2] >= 0x10) { /* PS1-layout */
            arg0->f15E = color & 0x7FFF;
            chan[2] = 0x10; /* PS1-layout */
            if ((s8)chan[0] != 0x10) { /* PS1-layout */
                chan[0] += 4; /* PS1-layout */
                chan[1] += 4; /* PS1-layout */
            }
        }
    }
    switch (arg0->state) {
    case 0:
        func_8002FFC4((s16 *)&((StgMove *)arg0)->pos, (s32 *)&((StgMove *)arg0)->fix, (arg0->f56 + 0x800) & 0xFFF, arg0->f44, arg0->f46, 0);
        arg0->f46 += arg0->f4E;
        break;
    case 1:
        func_8002FFC4((s16 *)&((StgMove *)arg0)->pos, (s32 *)&((StgMove *)arg0)->fix, arg0->f56 & 0xFFF, arg0->f44, arg0->f46, 0);
        arg0->f46 += arg0->f4E;
        break;
    case 2:
        if (arg0->fA7 == -1) {
            arg0->fAC = 0xC;
            func_800322A8((u8 *)arg0, 0xC, 0);
            arg0->state = 3;
        }
        break;
    case 3:
    case 4:
        if (arg0->fA7 == -1) {
            if (arg0->f03 == 2 && (ctl[6] & 0x10)) { /* PS1-layout */
                arg0->f09 = 8;
                arg0->state = 0; /* stored in each arm: one store after the if/else is scheduled after li 0x50/sh f44 */
            } else {
                arg0->fAC = 1;
                func_800322A8((u8 *)arg0, 1, 0);
                arg0->f09 = 0;
                arg0->state = 0;
            }
            arg0->f44 = 0x80;
            arg0->f0F = 0;
            ext[0x3D] = 0x78; /* PS1-layout */
            ext[0x3C] = 0; /* PS1-layout */
            ctl[6] = 0; /* PS1-layout */
            arg0->f395 = 0x20;
        }
        if (arg0->state == 4) {
            arg0->f56 = arg0->f56 + func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)D_800B51C4, arg0->f56, 0x80);
            arg0->f56 &= 0xFFF;
        }
        break;
    }
    func_80032488((u8 *)arg0);
    *(s32 *)ctl = func_8004B414((u8 *)arg0); /* PS1-layout: fC4 through the ctl pointer, as the original does */
    ground_y = func_80048E6C((u8 *)arg0);
    if ((*(u32 *)(ctl + 4) & 0x300000) == 0x100000 && ground_y == arg0->pos.y) { /* PS1-layout */
        /* the animation call is written in each arm: a shared one compiles to a different register use */
        if (arg0->state == 0) {
            arg0->fAC = 9;
            func_800322A8((u8 *)arg0, 9, 0);
        } else {
            arg0->fAC = 0xB;
            func_800322A8((u8 *)arg0, 0xB, 0);
        }
        arg0->state = 2;
        ctl[6] |= 0x20; /* PS1-layout */
    }
}

typedef struct {
    u8 b[8];
} Bytes8; /* unaligned-capable 8-byte copy unit */
/* The same function as st0e's func_801048F8 (identical asm: tools/families.py).
 * The same function as st09's func_8010D0C0 (identical asm: tools/families.py). */
/* Allocates an effect of kind 0x80 at the first stored actor point
 * and calls func_80047148 when allocation succeeds. Then sets f08 = 2 and
 * clears mask 0x02; the actor and effect identities are unknown. */
void func_8010F454(StgRec *rec) {
    StgFx *effect;

    effect = (StgFx *)func_80031618();
    if (effect != NULL) {
        ((ObjHdr *)effect)->flag = 5;
        ((ObjHdr *)effect)->kind = 0x80;
        effect->f3 = 0x40;
        *(Bytes8 *)&effect->f38 = *(Bytes8 *)&rec->f180[0];
        func_80047148(rec, &rec->f180[0]);
    }
    rec->f08 = 2;
    rec->f00 &= 0xFD;
}

extern u32 D_80114ED0[];

/* Colour-fade step of a stage object (as func_801091F8): runs D_80114ED0[state]; while the byte f387 is non-zero it only
 * counts f387 down and sets the colour halfword f15E to 0x4210, otherwise it runs the same fade of the three 5-bit colour
 * channels at +0x64..+0x66 into f15E. The object's kind is not shown by the code. */
void func_8010F4DC(StgRec *obj) {
    u8 *rec;
    s8 hold; /* an s8 local: as an s32, 10 differing lines, size 256 -> 252 B (formlint) */
    s32 red;
    s32 green;
    s32 blue;

    PS1_FN(StgFn, D_80114ED0[obj->state])(obj);
    rec = (u8 *)obj; /* PS1-layout: bytes at +0x64..0x66 */
    hold = *(s8 *)&obj->f387;
    if (hold == 0) {
        red = rec[0x64] & 0x1F; /* PS1-layout */
        green = rec[0x65] & 0x1F; /* PS1-layout */
        blue = rec[0x66] & 0x1F; /* PS1-layout */
        obj->f15E = red | ((u32)green << 5) | ((u32)blue << 10);
        rec[0x64] = rec[0x64] - 4; /* PS1-layout */
        rec[0x65] = rec[0x65] - 4; /* PS1-layout */
        if ((s8)rec[0x64] < 0) { /* PS1-layout */
            rec[0x64] = 0; /* PS1-layout */
            rec[0x65] = 0; /* PS1-layout */
            obj->f15E |= 0x8000;
        }
        if ((s16)obj->f15E & 0x8000) {
            rec[0x66] = rec[0x66] - 1; /* PS1-layout */
            if ((s8)rec[0x66] < 0) { /* PS1-layout */
                rec[0x66] = 0; /* PS1-layout */
            }
        }
    } else {
        obj->f387 = hold - 1;
        obj->f15E = 0x4210;
    }
}

/* Starts reaction animation D/E from the hit flag and saves the actor heading.
 * Enters state 1 with a one-frame tint hold and all three channels at 0x10. */
#ifdef NON_MATCHING
/* FUNCTIONAL: this C was MATCHING with an address held in a pointer local across a call only to land in a saved register (D7) (devicelint); kept as the PC body, the PS1 build is INCLUDE_ASM. Its byte identity at commit 359cd9866 is the equivalence proof (no functest). */
void Stg_actor_reaction_begin_alt(StgRec *actor) {
    u8 *tint;
    u8 *reaction;

    reaction = (u8 *)actor + 0x348; /* PS1-layout */
    tint = (u8 *)actor + 0x64; /* PS1-layout */
    if (*(u16 *)&actor->f1DA & 1) {
        actor->fAC = 0xD;
        func_800322A8((u8 *)actor, 0xD, 0);
        actor->f0E = 0;
        *(u16 *)&actor->f380 = *(u16 *)&actor->f56;
    } else {
        actor->fAC = 0xE;
        func_800322A8((u8 *)actor, 0xE, 0);
        actor->f0E = 1;
        *(u16 *)&actor->f380 = *(u16 *)&actor->f56;
    }
    actor->state = 1;
    reaction[0x3F] = 1; /* PS1-layout: record +0x387: the byte at the start of f387; the typed field access changes the code */
    tint[0] = 0x10; /* PS1-layout: record +0x64: the byte at the start of f64 */
    tint[1] = 0x10; /* PS1-layout: record +0x65: a byte inside f64 */
    tint[2] = 0x10; /* PS1-layout: record +0x66: the byte at the start of f66 */
}
#else
INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text_8010F180", Stg_actor_reaction_begin_alt);
#endif

/* Calls func_8010E068(rec), then stores bytes: 1 at +0x387 and 0x10 at +0x64, +0x65 and +0x66. */
void func_8010F690(StgRec *h) {
    u8 *arg0 = (u8 *)h;
    func_8010E068(h);
    /* PS1-layout: bytes at +0x387 and +0x64..0x66 of an unidentified record */
    arg0[0x387] = 1;
    arg0[0x64] = 0x10;
    arg0[0x65] = 0x10;
    arg0[0x66] = 0x10;
}

/* Sets the byte at +0xAC = 2; func_800322A8(rec, 2, 0); the byte at +0x0A = 3; the halfword at +0x44 = 0x2D0; the halfword at +0x382 = 0x10; the byte at +0x387 = 0xF; the bytes at +0x64, +0x65, +0x66 = 0x10. */
void func_8010F6D0(StgRec *h) {
    u8 *arg0 = (u8 *)h;
    /* PS1-layout: bytes at +0x0A, +0xAC, +0x382, +0x387 and +0x64..0x66, a halfword at +0x44, of an unidentified record */
    arg0[0xAC] = 2;
    func_800322A8(arg0, 2, 0);
    arg0[0x0A] = 3;
    *(s16 *)&arg0[0x44] = 0x2D0;
    *(s16 *)&arg0[0x382] = 0x10;
    arg0[0x387] = 0xF;
    arg0[0x64] = 0x10;
    arg0[0x65] = 0x10;
    arg0[0x66] = 0x10;
}

/* The same function as st0e's func_80104BDC (identical asm: tools/families.py), with this overlay's limit constant 0x480000. */
/* Moves through func_8002FEA4 until collision flags or f80 select a turn.
 * Then records the opposite heading, selects animation 0xD or 0xE and
 * sets state 4. The actor identity is unknown. */
void func_8010F738(StgRec *rec) {
    StgTail348 *tail = (StgTail348 *)((u8 *)rec + 0x348); /* PS1-layout */

    if ((rec->fC4 & 0xF00) || (u32)rec->f80 > 0x480000U) {
        rec->f380 = (rec->f56 + 0x800) & 0xFFF;
        if (rec->f380 < rec->f56) {
            rec->fAC = 0xE;
        } else {
            rec->fAC = 0xD;
        }
        func_800322A8((u8 *)rec, (u8)rec->fAC, 0);
        rec->state = 4;
        tail->u38.h.f380 = (rec->f56 + 0x800) & 0xFFF;
        return;
    }
    func_8002FEA4((u8 *)rec, rec->f44, 0, 0);
}

/* Turns the object toward a target heading (table caller not visible in C): compares
 * f56 (current angle) with f380 (goal); when equal resets f44, f09, state, f0F and the
 * byte at +0x384, sets animation 1 (fAC) and clears bit 0 of fCA, otherwise steps f56 by
 * 0x80 toward the goal. f56 is masked to 0xFFF (12-bit angle) on exit. */
void func_8010F7F0(StgRec *rec) {
    s16 heading;
    s32 target;

    heading = rec->f56;
    target = rec->f380;

    if (heading == target) {
        rec->f44 = 0x80;
        rec->f09 = 0;
        rec->state = 0;
        rec->f0F = 0;
        *((u8 *)rec + 0x384) = 0; /* PS1-layout */
        rec->fAC = 1;
        rec->fCA &= 0xFE;
        func_800322A8((u8 *)rec, 1, 0);
    } else {
        if (target < heading) {
            rec->f56 = heading - 0x80;
        } else {
            rec->f56 = heading + 0x80;
        }
    }
    rec->f56 &= 0xFFF;
}

/* func_80032488(rec); fC4 = func_8004B414(rec); y = func_80048E6C(rec). If y - pos2.y >= 0x10: f09 = 5, state = 0, fAC = 6, func_800322A8(rec, 6, 0). Otherwise pos.y = y and f20 = y << 16. */
void func_8010F890(StgRec *arg0) {
    s32 y;

    func_80032488(arg0);
    arg0->fC4 = func_8004B414((u8 *)arg0);
    y = func_80048E6C((u8 *)arg0);
    if (y - ((StgMove *)arg0)->pos2.y >= 0x10) {
        arg0->f09 = 5;
        arg0->state = 0;
        arg0->fAC = 6;
        func_800322A8((u8 *)arg0, 6, 0);
        return;
    }
    arg0->pos.y = y;
    arg0->f20 = (u32)y << 16;
}

/* pos2 = pos; fix2 = fix; rot2 = rot; then calls D_80114EFC[f08](rec). */
void func_8010F918(ObjHdr *h) {
    StgRec *arg0 = (StgRec *)h;
    ((StgMove *)arg0)->pos2 = ((StgMove *)arg0)->pos;
    ((StgMove *)arg0)->fix2 = ((StgMove *)arg0)->fix;
    ((StgMove *)arg0)->rot2 = ((StgMove *)arg0)->rot;
    PS1_FN(StgFn, D_80114EFC[arg0->f08])(arg0);
}

/* Sets up the effect record that st05's func_801204C4 steps from its table st05's D_80131CDC (state 0): bits 0x22 of f00, a sprite packet (+0x88 header, +0x8C colour, +0x90..+0x94 the position, +0x96 / +0x97 the
 * texture bytes: 0x40 / 0x80, or the first pair of D_80114EE4 (flag 8 clear) / D_80114EF0 with flag 1 of f0F set; +0x98 the size, +0x9A cleared), the kind byte f0E and the lifetime f0B from the flag bits
 * of f0F (1, 2, 0x10, 0x20), starts the effect func_800341BC on +0xBC and sets the state f08 to 2 when func_80049C24 returns nonzero, else to the next one.
 * The same function as st05's func_80120560 (identical asm: tools/families.py). */
void func_8010F9B4(StgRec *arg0) {
    u32 flags;

    arg0->f00 |= 0x22;
    *(u16 *)((u8 *)arg0 + 0x9A) = 0; /* PS1-layout */
    /* `arg0->f0F` is read 5 times: cached in a local it gives 33 differing lines (452 -> 436 B) (formlint) */
    flags = arg0->f0F;
    if (!(flags & 1)) {
        *((u8 *)arg0 + 0x96) = 0x40; /* PS1-layout */
        *((u8 *)arg0 + 0x97) = 0x80; /* PS1-layout */
        if (!(arg0->f0F & 0x10)) {
            arg0->f8C = 0x2C808080;
        } else {
            arg0->f8C = 0x2C6060C0;
        }
        arg0->f88 = 0x3D08000E;
    } else {
        if (!(flags & 8)) {
            *((u8 *)arg0 + 0x96) = D_80114EE4[0]; /* PS1-layout */
            *((u8 *)arg0 + 0x97) = D_80114EE5[0]; /* PS1-layout */
        } else {
            *((u8 *)arg0 + 0x96) = D_80114EF0[0]; /* PS1-layout */
            *((u8 *)arg0 + 0x97) = D_80114EF1[0]; /* PS1-layout */
        }
        arg0->f8C = 0x2C808080;
        arg0->f88 = 0x3D48000E;
    }
    *(u16 *)((u8 *)arg0 + 0x90) = arg0->pos.x; /* PS1-layout */
    *(u16 *)((u8 *)arg0 + 0x92) = arg0->pos.y; /* PS1-layout */
    *(u16 *)((u8 *)arg0 + 0x94) = arg0->pos.z; /* PS1-layout */
    if (!(arg0->f0F & 2)) {
        *(u16 *)((u8 *)arg0 + 0x98) = 0x20; /* PS1-layout */
        if (!(arg0->f0F & 0x10)) {
            arg0->f0E = 4;
        } else {
            arg0->f0E = 0x20;
        }
    } else {
        *(u16 *)((u8 *)arg0 + 0x98) = 0x10; /* PS1-layout */
        arg0->f0E = 8;
    }
    if (!(arg0->f0F & 0x20)) {
        arg0->f0B = 0xF0;
    } else {
        arg0->f0B = 0x4B;
    }
    arg0->f10 = 0;
    arg0->f78 = 0;
    *(u32 *)((u8 *)arg0 + 0xBC) /* PS1-layout */ = 0;
    func_800341BC((u8 *)&arg0->pos, *(u16 *)((u8 *)arg0 + 0x98) /* PS1-layout */, 0, 0xA000, arg0->f01, (u8 *)arg0 + 0xBC /* PS1-layout */,
                  *(s8 *)&arg0->f0E | 0x08000000, 0, 0x80);
    if (func_80049C24((u8 *)arg0) != 0) {
        arg0->f08 = 2;
    } else {
        arg0->f08 = arg0->f08 + 1;
    }
}

/* f0B -= 1. If f0F has the mask 1 clear: f9A = (f9A + 8) & 0x3F. Otherwise idx = (0xF0 - (f0B & 0xFF)) % 6; f96, f97 = D_80114EE4[idx * 2], D_80114EE5[idx * 2] (or D_80114EF0, D_80114EF1 if f0F has the mask 8); f8C = 0x2C808080; func_8002CA10(&pos, 0x30, 0x200, 0). Then if f0B != 0 and pos.y < 0: f44 += f4C, f46 += f4E, f48 += f50; f1C += f44 << 8, f20 += f46 << 8, f24 += f48 << 8; func_80030150(fix, pos); f90, f92, f94 = pos.x, y, z. Otherwise f00 = 0 and func_800318D8(rec). If the word at +0xBC has the mask 0x02000000: it is cleared, f08++, and the function returns. Otherwise func_800341BC(&pos, the halfword at f98, 0, 0xA000, f01, the address rec + 0xBC, f0E | 0x08000000, 0, 0x80); the word at +0xBC = 0; hit = func_80049C24(rec); if hit != 0: f08++. Then, whether or not hit was nonzero, if f0F has the mask 4 clear: func_80037738(hit, 0x28). */
void func_8010FB78(StgRec *arg0) {
    u32 flags;
    s32 idx;
    s32 cnt;
    s32 hit;

    flags = arg0->f0F;
    cnt = arg0->f0B - 1; /* the decremented count is kept in a register for the table index below (matching form) */
    arg0->f0B = cnt;
    if (!(flags & 1)) {
        ((StgTail90 *)arg0)->f9A = (((StgTail90 *)arg0)->f9A + 8) & 0x3F;
    } else {
        idx = (0xF0 - (cnt & 0xFF)) % 6;
        if (!(flags & 8)) {
            ((StgTail90 *)arg0)->f96 = D_80114EE4[idx * 2];
            ((StgTail90 *)arg0)->f97 = D_80114EE5[idx * 2];
        } else {
            ((StgTail90 *)arg0)->f96 = D_80114EF0[idx * 2];
            ((StgTail90 *)arg0)->f97 = D_80114EF1[idx * 2];
        }
        arg0->f8C = 0x2C808080;
        func_8002CA10(&arg0->pos, 0x30, 0x200, 0);
    }
    if (arg0->f0B != 0 && arg0->pos.y < 0) {
        /* Caching arg0->f44: formlint 17 differing lines. */
        arg0->f44 = arg0->f44 + arg0->f4C;
        /* Caching arg0->f46: formlint 16 differing lines. */
        arg0->f46 = arg0->f46 + arg0->f4E;
        /* Caching arg0->f48: formlint 21 differing lines. */
        arg0->f48 = arg0->f48 + arg0->f50;
        arg0->f1C += (u32)(s32)arg0->f44 << 8;
        arg0->f20 += (u32)(s32)arg0->f46 << 8;
        arg0->f24 += (u32)(s32)arg0->f48 << 8;
        func_80030150(((StgMotionArr *)arg0)->fix.values, ((StgMotionArr *)arg0)->pos.values);
        ((StgTail90 *)arg0)->f90 = arg0->pos.x;
        ((StgTail90 *)arg0)->f92 = arg0->pos.y;
        ((StgTail90 *)arg0)->f94 = arg0->pos.z;
    } else {
        arg0->f00 = 0;
        func_800318D8((u8 *)arg0);
    }
    if (*(u32 *)((u8 *)arg0 + 0xBC) /* PS1-layout */ & 0x02000000) {
        *(u32 *)((u8 *)arg0 + 0xBC) /* PS1-layout */ = 0;
        arg0->f08++;
        return;
    }
    func_800341BC((u8 *)&arg0->pos, *(u16 *)&arg0->f98, 0, 0xA000, arg0->f01, (u8 *)arg0 + 0xBC /* PS1-layout */, (s8)arg0->f0E | 0x08000000, 0, 0x80);
    *(u32 *)((u8 *)arg0 + 0xBC) /* PS1-layout */ = 0;
    hit = func_80049C24((u8 *)arg0);
    if (hit != 0) {
        arg0->f08++;
    }
    if (!(arg0->f0F & 4)) {
        func_80037738(hit, 0x28);
    }
}

/* fx = func_80031618(). If it is not NULL: func_8010FE4C(rec, fx) when f0F has the mask 1, else func_8010FE8C(rec, fx). f00 = 0 in every case; then func_800318D8(rec). */
void func_8010FDE0(StgRec *arg0) {
    StgFx *fx;

    fx = (StgFx *)func_80031618();
    if (fx != NULL) {
        /* f00 = 0 is stored in each arm (a shared store after the if compiles differently) */
        if (arg0->f0F & 1) {
            func_8010FE4C(arg0, fx);
            arg0->f00 = 0;
        } else {
            func_8010FE8C(arg0, fx);
            arg0->f00 = 0;
        }
    } else {
        arg0->f00 = 0;
    }
    func_800318D8((u8 *)arg0);
}

/* fx kind = 7, f2 = 0x80, f3 = 0x42, f38 = the rec pos. */
void func_8010FE4C(StgRec *arg0, StgFx *arg1) {
    arg1->kind = 7;
    arg1->f2 = 0x80;
    arg1->f3 = 0x42;
    arg1->f38 = arg0->pos;
}

/* fx kind = 3, f2 = 0x83, f3 = 0, f1C = pos.x, f1E = -1, f20 = pos.z. */
void func_8010FE8C(StgRec *arg0, StgFx *arg1) {
    arg1->kind = 3;
    arg1->f2 = 0x83;
    arg1->f3 = 0;
    arg1->f1C = arg0->pos.x;
    arg1->f1E = -1;
    arg1->f20 = arg0->pos.z;
}

/* Runs the state handler of a stage record: calls the function that the table D_80114F08 holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void func_8010FEBC(ObjHdr *hdr) {
    StgRec *obj = (StgRec *)hdr;
    PS1_FN(StgFn, D_80114F08[obj->f08])(obj);
}

/* Init: f88 = 0x3D08000E; f8C = 0x2C808080; f10 = 0; f78 = 0; f00 |= 0x22; pos.x, y, z = the upper halves of the words at f1C, f20, f24 (also copied to f90, f92, f94); fix2 = fix; pos2 = pos; f96 = 0xE0; f97 = 0x20; f98 = 0x20; f0D = 0x14; f9A = 0. Switch on f03. 3: f98 = 0x30, f8C = 0x2C8080FF, f0D = 0x28, then falls into 0. 0: f08 = 1; f09, state = 0; f0B = 0x78; f0E = 0; f44 = (-rsin(f64) * 9) >> 10 (unsigned shift); f46 = (pl f3EA - pos.y) / ((func_80030254(rec, pl) + 0x24) / 36); f48 = (-rcos(f64) * 9) >> 10 (unsigned shift); f4C, f4E, f50 = 0. 1: f08 = 2; f0B = 0x3C; f09, state, f0E = 0; f44 = 0x200; f46, f48, f4C, f4E, f50, f54, f58 = 0; f56 = f64. 2: f08 = 3; f0B = 0x3C; f09, state, f0E = 0; f46, f48, f4C, f4E, f50, f54, f58 = 0; f44 = (s8)f0C * 16; f56 = f64. After the switch: if func_80049C24(rec) != 0: func_800318D8(rec). f9C = 0; func_8001A050(0x1AF, &pos). */
void func_8010FEF8(StgRec *arg0) {
    u16 x, y, z;
    s32 mode;
    PL_WORK *pl = (PL_WORK *)D_800B51B0; /* held in a register across the calls (matching form) */

    arg0->f88 = 0x3D08000E;
    arg0->f8C = 0x2C808080;
    arg0->f10 = 0;
    arg0->f78 = 0;
    arg0->f00 |= 0x22;
    /* the upper halves of the fix words 0x1C/0x20/0x24, read after the flag store (matching order) */
    x = *(u16 *)((u8 *)arg0 + 0x1E); /* PS1-layout */
    y = *(u16 *)((u8 *)arg0 + 0x22); /* PS1-layout */
    z = *(u16 *)((u8 *)arg0 + 0x26); /* PS1-layout */
    arg0->pos.x = x;
    *(u16 *)((u8 *)arg0 + 0x90) = x; /* PS1-layout */
    arg0->pos.y = y;
    *(u16 *)((u8 *)arg0 + 0x92) = y; /* PS1-layout */
    arg0->pos.z = z;
    *(u16 *)((u8 *)arg0 + 0x94) = z; /* PS1-layout */
    ((StgMove *)arg0)->fix2 = ((StgMove *)arg0)->fix;
    ((StgMove *)arg0)->pos2 = ((StgMove *)arg0)->pos;
    mode = arg0->f03;
    *((u8 *)arg0 + 0x96) = 0xE0; /* PS1-layout */
    *((u8 *)arg0 + 0x97) = 0x20; /* PS1-layout */
    *(u16 *)((u8 *)arg0 + 0x98) = 0x20; /* PS1-layout */
    arg0->f0D = 0x14;
    *(u16 *)((u8 *)arg0 + 0x9A) = 0; /* PS1-layout */
    switch (mode) {
    case 3:
        *(u16 *)((u8 *)arg0 + 0x98) = 0x30; /* PS1-layout */
        arg0->f8C = 0x2C8080FF;
        arg0->f0D = 0x28;
        /* fallthrough */
    case 0:
        arg0->f08 = 1;
        arg0->f09 = 0;
        arg0->state = 0;
        arg0->f0B = 0x78;
        arg0->f0E = 0;
        arg0->f44 = (u32)(-rsin(arg0->f64) * 9) >> 10;
        arg0->f46 = (pl->f3EA - arg0->pos.y) / ((func_80030254((u8 *)arg0, (StgRec *)pl) + 0x24) / 36);
        arg0->f48 = (u32)(-rcos(arg0->f64) * 9) >> 10;
        arg0->f4C = 0;
        arg0->f4E = 0;
        arg0->f50 = 0;
        break;
    case 1:
        arg0->f08 = 2;
        arg0->f0B = 0x3C;
        arg0->f09 = 0;
        arg0->state = 0;
        arg0->f0E = 0;
        arg0->f44 = 0x200;
        arg0->f46 = 0;
        arg0->f48 = 0;
        arg0->f4C = 0;
        arg0->f4E = 0;
        arg0->f50 = 0;
        arg0->f54 = 0;
        arg0->f58 = 0;
        arg0->f56 = (u16)arg0->f64;
        break;
    case 2:
        arg0->f08 = 3;
        arg0->f0B = 0x3C;
        arg0->f09 = 0;
        arg0->state = 0;
        arg0->f0E = 0;
        arg0->f46 = 0;
        arg0->f48 = 0;
        arg0->f4C = 0;
        arg0->f4E = 0;
        arg0->f50 = 0;
        arg0->f54 = 0;
        arg0->f58 = 0;
        arg0->f44 = (s32)((u32)(u8)arg0->f0C << 24) >> 20;
        arg0->f56 = (u16)arg0->f64;
        break;
    }
    if (func_80049C24((u8 *)arg0) != 0) {
        func_800318D8((u8 *)arg0);
    }
    arg0->f9C = 0;
    func_8001A050(0x1AF, &arg0->pos);
}

/* pos2 = pos; fix2 = fix; f0B--. If f0B == 0: func_800318D8(rec). Otherwise: state = 0 if it was 6, else state + 2; f96 = D_80114F1C[state], f97 = D_80114F1D[state]; f9A = (f9A + 8) & 0x3F; f1C += (f44 + f4C) << 16; f20 += f46 << 16; f24 += (f48 + f50) << 16; func_80030150(fix, pos); then if f0E is 0, or becomes 0 after being decremented: fx = func_80031618(); if not NULL: fx kind = 1, f2 = 0xF, f3 = 4, f0C = 0, f1C, f1E, f20 = f90, f92, f94; f0E = 2. Then f90, f92, f94 = pos.x, y, z. After that, whether or not f0B was 0: if func_80049C24(rec) != 0 or f9C has the mask 0x02000000: f08 = 4, f96 = 0, f97 = 0x40; else if f00 has the mask 1: func_800341BC(&pos, the halfword at f98 + 0x10, 0, 0xA000, f01, the address rec + 0x9C, f0D | 0x08000000, 0, 0x80). f9C = 0 at the end. */
void func_801101C4(StgRec *arg0) {
    StgFx *fx;
    s32 nx;

    ((StgMove *)arg0)->fix2 = ((StgMove *)arg0)->fix;
    ((StgMove *)arg0)->pos2 = ((StgMove *)arg0)->pos;
    arg0->f0B--;
    if (arg0->f0B == 0) {
        func_800318D8((u8 *)arg0);
    } else {
        /* the if/else form keeps the new state in one register (matching form) */
        if (arg0->state == 6) {
            nx = 0;
        } else {
            nx = arg0->state + 2;
        }
        arg0->state = nx;
        ((StgTail90 *)arg0)->f96 = D_80114F1C[nx & 0xFF];
        ((StgTail90 *)arg0)->f97 = D_80114F1D[arg0->state];
        ((StgTail90 *)arg0)->f9A = (((StgTail90 *)arg0)->f9A + 8) & 0x3F; /* store order kept for the match */
        arg0->f1C += (u32)(s32)(arg0->f44 + arg0->f4C) << 16;
        arg0->f20 += (u32)(s32)arg0->f46 << 16;
        arg0->f24 += (u32)(s32)(arg0->f48 + arg0->f50) << 16;
        func_80030150(((StgMotionArr *)arg0)->fix.values, ((StgMotionArr *)arg0)->pos.values);
        if ((s8)arg0->f0E == 0 || (arg0->f0E = arg0->f0E - 1, ((u32)(s32)(s8)arg0->f0E << 24) == 0)) {
            fx = (StgFx *)func_80031618();
            if (fx != NULL) {
                fx->kind = 1;
                fx->f2 = 0xF;
                fx->f3 = 4;
                fx->f0C = 0;
                fx->f1C = ((StgTail90 *)arg0)->f90;
                fx->f1E = ((StgTail90 *)arg0)->f92;
                fx->f20 = ((StgTail90 *)arg0)->f94;
                arg0->f0E = 2;
            }
        }
        ((StgTail90 *)arg0)->f90 = arg0->pos.x;
        ((StgTail90 *)arg0)->f92 = arg0->pos.y;
        ((StgTail90 *)arg0)->f94 = arg0->pos.z;
    }
    if (func_80049C24((u8 *)arg0) != 0 || (arg0->f9C & 0x02000000)) {
        arg0->f08 = 4;
        ((StgTail90 *)arg0)->f96 = 0;
        ((StgTail90 *)arg0)->f97 = 0x40;
    } else if (arg0->f00 & 1) {
        func_800341BC((u8 *)&arg0->pos, *(u16 *)&arg0->f98 + 0x10, 0, 0xA000, arg0->f01, (u8 *)arg0 + 0x9C /* PS1-layout */, arg0->f0D | 0x08000000, 0, 0x80);
    }
    arg0->f9C = 0;
}

/* pos2 = pos; fix2 = fix; f0B--. If f0B == 0: func_800318D8(rec). Otherwise: state = 0 if it was 6, else state + 2; f96 = D_80114F1C[state], f97 = D_80114F1D[state]; f9A = (f9A + 8) & 0x3F; func_8002FEA4(rec, f44, f46, f48); then if f0E is 0, or becomes 0 after being decremented: fx = func_80031618(); if not NULL: fx kind = 1, f2 = 0xF, f3 = 4, f0C = 0, f1C, f1E, f20 = f90, f92, f94; f0E = 2. Then f90, f92, f94 = pos.x, y, z. After that, whether or not f0B was 0: if func_80049C24(rec) != 0 or f9C has the mask 0x02000000: f08 = 4, f96 = 0, f97 = 0x40; else if f00 has the mask 1: func_800341BC(&pos, the halfword at f98 + 0x10, 0, 0xA000, f01, the address rec + 0x9C, f0D | 0x08000000, 0, 0x80). f9C = 0 at the end. */
void func_80110420(StgRec *arg0) {
    StgFx *fx;
    s32 nx;

    ((StgMove *)arg0)->fix2 = ((StgMove *)arg0)->fix;
    ((StgMove *)arg0)->pos2 = ((StgMove *)arg0)->pos;
    arg0->f0B--;
    if (arg0->f0B == 0) {
        func_800318D8((u8 *)arg0);
    } else {
        if (arg0->state == 6) {
            nx = 0;
        } else {
            nx = arg0->state + 2;
        }
        arg0->state = nx;
        ((StgTail90 *)arg0)->f96 = D_80114F1C[nx & 0xFF];
        ((StgTail90 *)arg0)->f97 = D_80114F1D[arg0->state];
        ((StgTail90 *)arg0)->f9A = (((StgTail90 *)arg0)->f9A + 8) & 0x3F; /* store order kept for the match */
        func_8002FEA4((u8 *)arg0, arg0->f44, arg0->f46, arg0->f48);
        if ((s8)arg0->f0E == 0 || (arg0->f0E = (s8)arg0->f0E - 1, (s8)arg0->f0E == 0)) {
            fx = (StgFx *)func_80031618();
            if (fx != NULL) {
                fx->kind = 1;
                fx->f2 = 0xF;
                fx->f3 = 4;
                fx->f0C = 0;
                fx->f1C = ((StgTail90 *)arg0)->f90;
                fx->f1E = ((StgTail90 *)arg0)->f92;
                fx->f20 = ((StgTail90 *)arg0)->f94;
                arg0->f0E = 2;
            }
        }
        ((StgTail90 *)arg0)->f90 = arg0->pos.x;
        ((StgTail90 *)arg0)->f92 = arg0->pos.y;
        ((StgTail90 *)arg0)->f94 = arg0->pos.z;
    }
    if (func_80049C24((u8 *)arg0) != 0 || (arg0->f9C & 0x02000000)) {
        arg0->f08 = 4;
        ((StgTail90 *)arg0)->f96 = 0;
        ((StgTail90 *)arg0)->f97 = 0x40;
    } else if (arg0->f00 & 1) {
        func_800341BC((u8 *)&arg0->pos, *(u16 *)&arg0->f98 + 0x10, 0, 0xA000, arg0->f01, (u8 *)arg0 + 0x9C /* PS1-layout */, arg0->f0D | 0x08000000, 0, 0x80);
    }
    arg0->f9C = 0;
}

/* pos2 = pos; fix2 = fix; f0B--. If f0B == 0: func_800318D8(rec). Otherwise: state = 0 if it was 6, else state + 2; f96 = D_80114F1C[state], f97 = D_80114F1D[state]; f9A = (f9A + 8) & 0x3F; func_8002FEA4(rec, f44, f46, f48); then if f0E is 0, or becomes 0 after being decremented: fx = func_80031618(); if not NULL: fx kind = 1, f2 = 0xF, f3 = 4, f0C = 0, f1C, f1E, f20 = f90, f92, f94; f0E = 2. Then f90, f92, f94 = pos.x, y, z. After that, whether or not f0B was 0: if func_80049C24(rec) != 0 or f9C has the mask 0x02000000: f08 = 4, f96 = 0, f97 = 0x40; else if f00 has the mask 1: func_800341BC(&pos, the halfword at f98 + 0x10, 0, 0xA000, f01, the address rec + 0x9C, f0D | 0x08000000, 0, 0x80). f9C = 0 at the end. */
void func_80110638(StgRec *arg0) {
    StgFx *fx;
    s32 nx;

    ((StgMove *)arg0)->fix2 = ((StgMove *)arg0)->fix;
    ((StgMove *)arg0)->pos2 = ((StgMove *)arg0)->pos;
    arg0->f0B--;
    if (arg0->f0B == 0) {
        func_800318D8((u8 *)arg0);
    } else {
        if (arg0->state == 6) { /* matching: nx is computed in the selected arm (computing state + 2 first with a later override changes seven listing lines) */
            nx = 0;
        } else {
            nx = arg0->state + 2;
        }
        arg0->state = nx;
        ((StgTail90 *)arg0)->f96 = D_80114F1C[nx & 0xFF]; /* matching: the low-byte index mask stays (removing it changes eleven listing lines and shrinks the function by 4 bytes) */
        ((StgTail90 *)arg0)->f97 = D_80114F1D[arg0->state];
        ((StgTail90 *)arg0)->f9A = (((StgTail90 *)arg0)->f9A + 8) & 0x3F; /* store order kept for the match */
        func_8002FEA4((u8 *)arg0, arg0->f44, arg0->f46, arg0->f48);
        if ((s8)arg0->f0E == 0 || (arg0->f0E = (s8)arg0->f0E - 1, (s8)arg0->f0E == 0)) {
            fx = (StgFx *)func_80031618();
            if (fx != NULL) {
                fx->kind = 1;
                fx->f2 = 0xF;
                fx->f3 = 4;
                fx->f0C = 0;
                fx->f1C = ((StgTail90 *)arg0)->f90;
                fx->f1E = ((StgTail90 *)arg0)->f92;
                fx->f20 = ((StgTail90 *)arg0)->f94;
                arg0->f0E = 2;
            }
        }
        ((StgTail90 *)arg0)->f90 = arg0->pos.x;
        ((StgTail90 *)arg0)->f92 = arg0->pos.y;
        ((StgTail90 *)arg0)->f94 = arg0->pos.z;
    }
    if (func_80049C24((u8 *)arg0) != 0 || (arg0->f9C & 0x02000000)) {
        arg0->f08 = 4;
        ((StgTail90 *)arg0)->f96 = 0;
        ((StgTail90 *)arg0)->f97 = 0x40;
    } else if (arg0->f00 & 1) {
        func_800341BC((u8 *)&arg0->pos, *(u16 *)&arg0->f98 + 0x10, 0, 0xA000, arg0->f01, (u8 *)arg0 + 0x9C /* PS1-layout */, arg0->f0D | 0x08000000, 0, 0x80);
    }
    arg0->f9C = 0;
}

/* Hands the record `rec` back to the 32-slot actor pool at D_8009CF88 (0x10C bytes a slot): one call of func_800318D8, which marks its slot for deferred release (a pending bit, masked by the in-use word) and clears its first byte; func_80031AA4 frees the slot later. */
void func_80110850(StgRec *rec) {
    func_800318D8((u8 *)rec);
}

/* Runs the state handler of a stage record: calls the function that the table D_80114F24 holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void func_80110870(ObjHdr *hdr) {
    StgRec *obj = (StgRec *)hdr;
    PS1_FN(StgFn, D_80114F24[obj->f08])(obj);
}
