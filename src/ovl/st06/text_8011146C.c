#include "common.h"
#include "nearobj.h"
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
#include "actorhelpers.h"
#include "ovl/st06_decls.h"
/* The part of the group at 0x328 that func_8011146C reads (PS1-layout): a word at +0 (zero: the object runs its own cycle), the flag
 * halfword at +4, the byte at +6 (a random-like value, low 3 bits pick a stop), the PS1 address at +0x3C of a table whose 8-byte stops start
 * at +0x10, the direction byte at +0x42 and the current and previous stop indices at +0x43 and +0x44. */
typedef struct {
    u32 f00;
    u16 f04;
    u8 f06;
    u8 pad07[0x35];
    u32 f3C;
    u8 pad40[2];
    u8 f42;
    u8 f43;
    u8 f44;
    u8 pad45[3];
} St06Lift328;
PS1_LAYOUT(St06Lift328, 0x48);

/* Step of a stage object that moves between the two ends of a path (the PS1 address at +0x364 points to two StgPos; byte f36A picks
 * which is the far end `to`): by state f0B it turns toward the end and plays sound 0xE6 (0), runs along x past a stop of the group's
 * table (1, or waits with animation 1 when the group word is zero), waits for the animation (fA7 == -1) to play sound 0xE5 and pick a
 * new stop different from the last one (2-5), runs along x to the end (6), rises in y to it, flips the direction byte and plays 0xE7
 * (7), turns again (8), or sinks to y -0x640 and restarts at state 1 (9). Ends by moving the record with the speeds f44/f46.
 * FUNCTIONAL: this C was MATCHING with a local that is written and never read (D6, refused);
 * kept as the PC body, the PS1 build is INCLUDE_ASM. Its byte identity at commit c0523594d is the equivalence proof. */
#ifdef NON_MATCHING
void func_8011146C(StgRec *r) {
    /* device: write-only local (D6), refused */
    StgPos from; /* copied from the path like `to`, never read */
    StgPos to;
    StgPos stop;
    St06Lift328 *g;
    s16 top; /* stays s16: an s32 local changes 11 lines */

    g = (St06Lift328 *)((u8 *)r + 0x328); /* PS1-layout */
    r->f44 = 0;
    r->f46 = 0;
    if (*(u8 *)&r->f36A == 0) {
        from = PS1_P(StgPos, *(u32 *)((u8 *)r + 0x364))[0]; /* PS1-layout: a pointer word over f364 and f366 */
        to = PS1_P(StgPos, *(u32 *)((u8 *)r + 0x364))[1]; /* PS1-layout */
    } else {
        from = PS1_P(StgPos, *(u32 *)((u8 *)r + 0x364))[1]; /* PS1-layout */
        to = PS1_P(StgPos, *(u32 *)((u8 *)r + 0x364))[0]; /* PS1-layout */
    }
    switch (r->f0B) {
    case 0:
        r->f56 = func_80031198((SVECTOR *)&r->pos, (SVECTOR *)&to);
        r->f44 = 0x180;
        if (g->f00 == 0) {
            s8 anim = r->fAC; /* stays s8: an s32 local changes 1 line */

            if (anim != 3 && anim != 4) {
                r->fAC = 0xC;
            }
            r->f0B = 6;
            g->f43 = g->f06 & 7;
        } else {
            r->fAC = 0;
            r->f0B = 1;
            g->f43 = (g->f42 == 0) ? 7 : 0;
            g->f04 |= 0x200;
        }
        g->f04 |= 0x400;
        func_8001A050(0xE6, &r->pos);
        break;
    case 1:
        r->f44 = 0x180;
        if (g->f00 == 0) {
            r->fAC = 1;
            r->f0B = 5;
        } else {
            s16 before; /* stays s16: an s32 local changes 3 lines (the compare is made in s16 straight into it) */

            stop = PS1_P(StgPos, g->f3C)[g->f43 + 2]; /* PS1-layout: the stops start at +0x10 of the table */
            /* stop.x read in each arm: one cached local changes 8 lines */
            if (g->f42 == 0) {
                before = r->pos.x < stop.x;
            } else {
                before = r->pos.x > stop.x;
            }
            if (before == 0) {
                /* stored first: in the order of the stores below it changes 20 lines */
                r->pos.x = to.x;
                r->f44 = 0;
                r->fAC = 1;
                r->f0B++;
            }
        }
        break;
    case 2:
        r->fAC = 1;
        if (r->fA7 == -1) {
            r->f0C = 8;
            r->fAC = 2;
            r->f0B++;
            func_8001A050(0xE5, &r->pos);
        }
        break;
    case 3:
        g->f04 &= 0xFBFF;
        r->fAC = 2;
        if (r->fA7 == -1) {
            g->f43 = g->f06 & 7;
            if (g->f43 == g->f44) {
                g->f43 = 7 - g->f43;
            }
            g->f44 = g->f43;
            r->fAC = 3;
            r->f0B++;
        }
        break;
    case 4:
        r->fAC = 3;
        if (r->fA7 == -1) {
            g->f04 = (g->f04 & 0xFDFF) | 1;
            r->f0B += 2;
        }
        break;
    case 5:
        r->fAC = 1;
        if (r->fA7 == -1) {
            r->fAC = 2;
            r->f0B = 3;
            func_8001A050(0xE5, &r->pos);
        }
        break;
    case 6:
        g->f04 |= 0x400;
        r->f44 = 0x300;
        if (g->f42 == 0) {
            if (r->pos.x >= to.x) {
                r->pos.x = to.x;
                r->f44 = 0;
                r->f0B++;
            }
        } else if (to.x >= r->pos.x) {
            r->pos.x = to.x;
            r->f44 = 0;
            r->f0B++;
        }
        break;
    case 7:
        g->f04 |= 0x200;
        r->f46 = 0x100;
        top = to.y;
        if (r->pos.y >= top) {
            r->pos.y = top;
            g->f42 ^= 1;
            if (g->f00 == 0) {
                r->fAC = 0;
                r->f0C |= 2;
                func_8001A050(0xE7, &r->pos);
            }
            r->f0B++;
        }
        break;
    case 8:
        r->f56 = func_80031198((SVECTOR *)&r->pos, (SVECTOR *)&to);
        r->f0B++;
        break;
    case 9:
        r->f46 = -0x100;
        if (r->pos.y < -0x63F) {
            r->pos.y = -0x640;
            r->f0B = 1;
        }
        break;
    }
    func_8002FEA4((u8 *)r, r->f44, r->f46, 0);
}
#else
INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text_8011146C", func_8011146C);
#endif

/* When f0B is 0: f0B = 1, fAC = 9, and when func_80031618() returns a record: kind = 5, f2 = 0x80, f3 = 0x42, f38 = f180[0].
 * Otherwise: f46 += 0x18, func_8002FEA4(record, f44, f46, 0); when func_80048E6C(record) is below pos.y - 0x140: f46 = f44 = 0,
 * f08 = 2, f09 = 0, state and f0B = 0, func_800398F8(0x10, 0x400, 0x2000, record + 0x14). */
void func_8011193C(StgRec *stg) {
    StgFx *new_fx;
    s16 f46_new; /* s16: s32 differs in 6 lines, 244 -> 236 B */

    if (stg->f0B == 0) {
        stg->f0B = 1;
        stg->fAC = 9;
        new_fx = (StgFx *)func_80031618();
        if (new_fx != NULL) {
            new_fx->kind = 5;
            new_fx->f2 = 0x80;
            new_fx->f3 = 0x42;
            new_fx->f38.x = stg->f180[0].vx;
            new_fx->f38.y = stg->f180[0].vy;
            new_fx->f38.z = stg->f180[0].vz;
        }
    } else {
        f46_new = stg->f46 + 0x18;
        stg->f46 = f46_new;
        func_8002FEA4((u8 *)stg, stg->f44, f46_new, 0);
        if (func_80048E6C((u8 *)stg) < (stg->pos.y - 0x140)) {
            stg->f46 = 0;
            stg->f44 = 0;
            stg->f08 = 2;
            stg->f09 = 0;
            ((StgStateHw *)stg)->state_f0B = 0; /* PS1-layout: a halfword over state and f0B */
            func_800398F8(0x10, 0x400, 0x2000, (s16 *)((u8 *)stg + 0x14)); /* PS1-layout: position at +0x14 */
        }
    }
}

/* d = func_80048E6C(record) - pos.y. When d < -0x10: pos = pos2, fix = fix2, f44 = 0, pos.y -= 0x10. Else when d >= 0x11 and
 * pos.y is below Player_work pos.y: pos.y += 0x10. Always f20 (+0x20) = pos.y << 16. */
void func_80111A30(StgRec *r) {
    PL_WORK *pl = (PL_WORK *)D_800B51B0;
    s16 y; /* narrow: widening it to s32 changes 10 differing lines */
    s16 h; /* narrow: widening it to s32 changes 9 lines and shrinks the function from 204 to 200 bytes */
    s32 d;

    /* the original sign-extends the result to 16 bits before the subtract; a bare s32 would not */
    h = func_80048E6C((u8 *)r);
    y = r->pos.y;
    d = h - y;
    if (d < -0x10) {
        ((StgMove *)r)->pos = ((StgMove *)r)->pos2;
        ((StgMove *)r)->fix = ((StgMove *)r)->fix2;
        r->f44 = 0;
        r->pos.y = r->pos.y - 0x10;
    } else if (d >= 0x11) {
        if (y < pl->pos.y) {
            r->pos.y = y + 0x10;
        }
    }
    r->f20 = (u32)r->pos.y << 0x10;
}

/* h = func_80048E6C(record), y = pos.y; step = -0x10 when y >= -0x62F, +0x10 when y < -0x650, else 0. When h < y: pos = pos2,
 * fix = fix2, f44 = 0, pos.y -= 0x10; else pos.y += step. Always f20 (+0x20) = pos.y << 16. */
void func_80111AFC(StgRec *r) {
    s16 h; /* narrow: widening it to s32 changes 17 lines and shrinks the function from 228 to 220 bytes */
    s16 y; /* narrow: widening it to s32 changes 24 lines and shrinks the function from 228 to 216 bytes */
    s32 step;

    h = func_80048E6C((u8 *)r);
    step = 0;
    y = r->pos.y;
    if (y >= -0x62F) {
        step = -0x10;
    } else if (y < -0x650) {
        step = 0x10;
    }
    if (h < y) {
        ((StgMove *)r)->pos = ((StgMove *)r)->pos2;
        ((StgMove *)r)->fix = ((StgMove *)r)->fix2;
        r->f44 = 0;
        r->pos.y = r->pos.y - 0x10;
    } else {
        r->pos.y = r->pos.y + step;
    }
    r->f20 = (u32)r->pos.y << 0x10;
}

/* Takes an (x, y, z) vector. When func_80031618() returns a record: kind = 5, f2 = 0x80, f3 = 0x42, f38 = the vector. */
void func_80111BE0(StgPos *arg0) {
    StgFx *fx;

    fx = (StgFx *)func_80031618();
    if (fx != NULL) {
        fx->kind = 5;
        fx->f2 = 0x80;
        fx->f3 = 0x42;
        fx->f38.x = (u16)arg0->x;
        fx->f38.y = (u16)arg0->y;
        fx->f38.z = (u16)arg0->z;
    }
}

/* When func_80031518() returns a record: flag = 1, kind = 6, byte 3 = 0x80, the words at +0x08, +0x0C, +0x9C and +0xA0 = 0, the
 * halfword at +0x64 = 0, pos = f180[0] of this record, fix = pos << 16 per axis; func_8001A050(0xE8, &pos of this record). */
void func_80111C4C(StgRec *r) {
    u8 *new_rec;
    StgMove *m;

    new_rec = func_80031518();
    if (new_rec != NULL) {
        m = (StgMove *)new_rec;
        ((ObjHdr *)new_rec)->flag = 1;
        ((ObjHdr *)new_rec)->kind = 6;
        new_rec[3] = 0x80; /* PS1-layout: pad3 of the pool header (ObjHdr) */
        *(u32 *)(new_rec + 0x8) = 0; /* PS1-layout */
        *(u32 *)(new_rec + 0xC) = 0; /* PS1-layout */
        m->pos = *(StgPos *)&r->f180[0];
        *(u16 *)(new_rec + 0x64) = 0; /* PS1-layout */
        *(u32 *)(new_rec + 0x9C) = 0; /* PS1-layout */
        *(u32 *)(new_rec + 0xA0) = 0; /* PS1-layout */
        m->fix.x = (s32)((u32)m->pos.x << 0x10);
        m->fix.y = (s32)((u32)m->pos.y << 0x10);
        m->fix.z = (s32)((u32)m->pos.z << 0x10);
        func_8001A050(0xE8, &((StgMove *)r)->pos);
    }
}

/* Only for f09 in 0..2: when mask 0x80 of f32C is set clears mask 0x200 of it and picks 1, else picks 2 when mask 0x100 is set,
 * else returns. Then f330 = 0, f09 = the pick, state and f0B = 0. */
void func_80111CF8(StgRec *r) {
    s32 t = r->f09;
    u8 v;

    if (t < 3) {
        if (t >= 0) {
            if (r->f32C & 0x80) {
                r->f32C &= 0xFDFF;
                v = 1;
            } else if (r->f32C & 0x100) {
                v = 2;
            } else {
                return;
            }
            r->f330 = 0;
            r->f09 = v;
            ((StgStateHw *)r)->state_f0B = 0; /* PS1-layout: state and f0B as one halfword */
        }
    }
}

/* Returns 1. f334 = byte +0x0A of the entry D_80098844[f02] (read through PS1_P); copies 8 bytes of f180[0] to +0x338;
 * func_800341BC(+0x338, 0x80, 0, 0x8000, f01, +0x340, f334 | 0x4880000, 0x800000, 0). */
s32 func_80111D54(StgRec *r) {
    Bytes8 *d = (Bytes8 *)((u8 *)r + 0x338); /* PS1-layout */

    r->f334 = PS1_P(u8, PS1_P(u32, D_80098844)[r->f02])[0xA];
    *d = *(Bytes8 *)&r->f180[0];
    func_800341BC((u8 *)d, 0x80, 0, 0x8000, r->f01, (u8 *)r + 0x340 /* PS1-layout */, (u16)r->f334 | 0x4880000, 0x800000, 0);
    return 1;
}

/* Returns 1. hit = f340, dmg = hit & 0xFFFFFF; fB2 = f6E. When dmg is non-zero and hit has mask 0x18000000: f15E = 0x7FFF,
 * f6E -= dmg, func_8001A050(0xA0, &pos). When f6E is 0 or below: in f32C clears mask 2 and ORs 4, f09 = 3, state and f0B = 0,
 * ORs 4 into f0C. */
s32 func_80111DF0(StgRec *r) {
    s32 temp_a0;
    s32 temp_a1;
    StgGrp328 *temp_s1;

    temp_s1 = (StgGrp328 *)((u8 *)r + 0x328); /* PS1-layout: the sub-record at 0x328 (temp_s1->f04 is f32C; the record's own f32C is not used: it changes the code) */
    temp_a0 = r->f340;
    temp_a1 = temp_a0 & ((1 << 24) - 1);
    r->fB2 = r->f6E;
    if ((temp_a1 != 0) && (temp_a0 & 0x18000000)) {
        r->f15E = 0x7FFF;
        r->f6E = (s16)(r->f6E - temp_a1);
        func_8001A050(0xA0, &((StgMove *)r)->pos);
    }
    if (r->f6E <= 0) {
        temp_s1->f04 = (u16)(((u16)temp_s1->f04 & 0xFFFD) | 4);
        r->f09 = 3;
        ((StgStateHw *)r)->state_f0B = 0; /* PS1-layout: state and f0B as one halfword */
        r->f0C = (s8)(r->f0C | 4);
    }
    return 1;
}

/* Runs the state handler of a stage record: calls the function that the table D_80125368 holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void func_80111EA8(ObjHdr *hdr) {
    StgRec *obj = (StgRec *)hdr;
    PS1_FN(StgFn, D_80125368[obj->f08])(obj);
}

/* Initialises the record: ORs 2 into f00, func_8002F9C4(record, 0), f158 = 0x021A021A, the word at +0x15C = 0x21A, f15E = 0x4210,
 * sub.flags = 2, sub.f4 = 0; copies 16 bytes from f1C to D_8012BA50 and 8 bytes from +0x14 to +0x354, then
 * func_8002FFC4(+0x354, D_8012BA50, f56, 0x100, 0, 0). f6E, fB0 and fB2 = 0x80, f78 = &D_80125384, f10 = &D_80125390, f352, f54,
 * f58 and the words at +0x44 and +0x48 = 0. f09 = 1 when f03 is non-zero, else 0; f08 = 1; state and f0B = 0.
 * Ends with func_800322A8(record, 0, 0) and func_8011201C(record). */
#ifdef NON_MATCHING
void func_80111EE4(StgRec *r) {
    r->f00 |= 2;
    func_8002F9C4((u8 *)r, 0);
    r->f158 = 0x021A021A;
    /* device: cast word store at +0x15C, refused 2026-11-04 */
    *(u32 *)((u8 *)r + 0x15C) = 0x21A; /* PS1-layout: a word over f15C and f15E */
    r->f15E = 0x4210;
    r->sub.flags = 2;
    *(u32 *)&r->sub.f4 = 0; /* PS1-layout */
    *(Quad4 *)D_8012BA50 = *(Quad4 *)&r->f1C;
    *(Bytes8 *)((u8 *)r + 0x354) = *(Bytes8 *)((u8 *)r + 0x14); /* PS1-layout */
    func_8002FFC4((s16 *)((u8 *)r + 0x354), D_8012BA50, r->f56, 0x100, 0, 0); /* PS1-layout */
    r->f6E = 0x80;
    r->fB0 = 0x80;
    r->fB2 = 0x80;
    r->f78 = PS1_A(&D_80125384);
    r->f352 = 0;
    r->f54 = 0;
    r->f58 = 0;
    *(u32 *)((u8 *)r + 0x44) = 0; /* PS1-layout: a word over f44 and f46 */
    *(u32 *)((u8 *)r + 0x48) = 0; /* PS1-layout: a word over f48 and f4A */
    r->f10 = PS1_A(&D_80125390);
    if (r->f03 != 0) {
        r->f09 = 1;
    } else {
        r->f09 = 0;
    }
    r->f08 = 1;
    ((StgStateHw *)r)->state_f0B = 0; /* PS1-layout: a halfword over state and f0B */
    func_800322A8((u8 *)r, 0, 0);
    func_8011201C(r);
}
#else
INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text_8011146C", func_80111EE4);
#endif

void func_8003346C(u8 *);
extern u32 D_80125374[];

/* Per-frame step of a stage object (kind not shown by the code): saves the previous position, fixed-point position and
 * rotation, copies the animation id fAC to fAD, sets the colour halfword f15E to 0x4210 and a random halfword at +0x34A, runs
 * func_80112488 when tail flag 2 is set, then the state handler D_80125374[f09]; tail flag 1 sends the object back to f09 = 0
 * (state and f0B cleared) and is cleared. Restarts the animation when fAC changed (func_80032304) or steps it (func_80032538),
 * copies f352 to scratchpad+0x132, calls func_8003346C, and draws through func_80051B68 (f00 bit 0) and func_8002C8CC with
 * 0x30 (bit 1). */
void func_8011201C(StgRec *obj) {
    StgTail348 *tail;

    obj->fAD = obj->fAC;
    ((StgMove *)obj)->pos2 = ((StgMove *)obj)->pos;
    ((StgMove *)obj)->fix2 = ((StgMove *)obj)->fix;
    ((StgMove *)obj)->rot2 = ((StgMove *)obj)->rot;
    obj->f15E = 0x4210;
    *(u16 *)((u8 *)obj + 0x34A) = rand(); /* PS1-layout */
    tail = (StgTail348 *)((u8 *)obj + 0x348); /* PS1-layout */
    if (tail->flags & 2) {
        func_80112488((s32)PS1_A(obj));
    }
    PS1_FN(StgFn, D_80125374[obj->f09])(obj);
    if (tail->flags & 1) {
        obj->f09 = 0;
        *(u16 *)((u8 *)obj + 0xA) = 0; /* PS1-layout: the halfword over state and f0B */
        tail->flags &= 0xFFFE;
    }
    if (obj->fAD != *(u8 *)&obj->fAC) {
        func_80032304((u8 *)obj, *(u8 *)&obj->fAC, 0);
    } else {
        func_80032538(obj);
    }
    *(u16 *)MEMMAP_PTR(SCRATCHPAD(0x132)) = obj->f352;
    func_8003346C((u8 *)obj);
    if (obj->f00 & 1) {
        func_80051B68((u8 *)obj, 3, -1, 0);
    }
    if (obj->f00 & 2) {
        func_8002C8CC((u8 *)obj, 0x30, 0x200, 0);
    }
}

/* Hands the record `rec` back to the 0x3C0-byte actor pool at D_8009F108: one call of func_80031824, which marks its slot for deferred release (a pending bit, masked by the in-use word) and clears its first byte; func_80031AA4 frees the slot later. */
void func_801121A8(StgRec *rec) {
    func_80031824((u8 *)rec);
}

/* When state is 0: state = 1, fAC = 0. */
void func_801121C8(StgRec *r) {
    if (r->state == 0) {
        r->state++;
        r->fAC = 0;
    }
}

/* Switch on state. 0: state = 1, fAC = 0, then as 1. 1: when D_80098A58 has mask 0x200000: fAC = 8, state = 2. 2: when fA7 is
 * negative: state = 1, fAC = 0. */
void func_801121E8(StgRec *r) {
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

/* State 0: state = 1, fAC = 0, f64 = 0x20, then as state 1; states 2 and up return. State 1: t = func_80031BEC(pos, &D_801253AC,
 * (f56 + f352) & 0xFFF, f64); f352 = (f352 + t) & 0xFFF; once the low halfword of t is 0: fAC = 0, state += 1, func_8001DA8C(0x609). */
void func_8011227C(StgRec *r) {
    s32 temp_v0;
    s32 temp_v1;
    s32 base;
    u8 temp_a0;

    temp_a0 = r->state;
    temp_v1 = temp_a0 & 0xFF;
    if (temp_v1 != 1) {
        if (temp_v1 >= 2) {
            return;
        }
        if (temp_v1 != 0) {
            return;
        }
        r->state = (u8)(temp_a0 + 1);
        r->fAC = 0;
        r->f64 = 0x20;
    }
    base = (s32)r->f56 + (s16)r->f352;
    temp_v0 = func_80031BEC((SVECTOR *)&r->pos, &D_801253AC, base & 0xFFF, r->f64);
    r->f352 = (r->f352 + temp_v0) & 0xFFF;
    if ((s32)((u32)temp_v0 << 16) == 0) {
        r->fAC = 0;
        r->state = (u8)(r->state + 1);
        func_8001DA8C(0x609);
    }
}

extern s16 D_8012539C[];
extern u32 D_801253B4[];

/* Walks to the 8-byte entry D_8012539C[f0D] (x at +0, z at +4, turn rate at +6). State 0: state = 1, fAC = 1, f44 = 0x2C,
 * f64 = the entry's halfword at +6. State 1: func_8001A008(0xD7, 0, 0) when fA6 is non-zero; f56 = (f56 + func_80031BEC(pos, entry,
 * f56, f64)) & 0xFFF; func_8002FEA4(record, f44, f46, f48); once dx*dx + dz*dz (record pos minus entry x and z) is below
 * D_801253B4[f0D]: fAC = 0, f44 = 0, state += 1, func_8001DA8C(0x608). */
void func_8011232C(StgRec *r) {
    u8 raw = r->state; /* narrow u8 copy of the state byte: widening it to u32/s32 changes 14 lines and shrinks 348 -> 340 B (the slti compare on st needs the byte first) */
    s32 st = raw;
    s32 off;
    s32 dx;
    s32 dz;

    if (st != 1) {
        if (st >= 2) {
            return;
        }
        if (st != 0) {
            return;
        }
        r->state = raw + 1;
        r->fAC = 1;
        r->f44 = 0x2C;
        r->f64 = *(u16 *)((u8 *)D_8012539C + r->f0D * 8 + 6); /* PS1-layout: 8-byte entries */
        return;
    }
    if (r->fA6 != 0) {
        func_8001A008(0xD7, 0, 0);
    }
    r->f56 = (r->f56 + func_80031BEC((SVECTOR *)&((StgMove *)r)->pos, (SVECTOR *)((u8 *)D_8012539C + r->f0D * 8), r->f56, r->f64)) & 0xFFF;
    func_8002FEA4((u8 *)r, r->f44, r->f46, r->f48);
    off = r->f0D * 8;
    dx = ((StgMove *)r)->pos.x - *(s16 *)((u8 *)D_8012539C + off);
    dz = ((StgMove *)r)->pos.z - *(s16 *)((u8 *)D_8012539C + off + 4);
    if ((u32)(dx * dx + dz * dz) < D_801253B4[r->f0D]) {
        r->fAC = 0;
        r->f44 = 0;
        r->state = r->state + 1;
        func_8001DA8C(0x608);
    }
}

/* Returns 1. When D_800B5334 equals the argument: func_8001DA8C(0x605) and D_800B5334 = 0. */
s32 func_80112488(s32 value) {
    if (D_800B5334 == value) {
        func_8001DA8C(0x605);
        D_800B5334 = 0;
    }
    return 1;
}

/* Per-frame handler. Copies pos to pos2, fix.x/y/z to fix2, f28 to fix2.w and rot to rot2; calls the handler D_801253BC[f03]
 * (record, f28). When mask 2 of f00 is set calls func_8002C8CC(record, 0x30, 0x200, 0). When f09 is non-zero calls
 * func_80032488(record), else sets f09 = 1. */
void func_801124BC(ObjHdr *h) {
    s32 fix_w;
    u8 f09_val; /* u8: u32 or s32 differ in 1 line */

    ((StgMove *)((StgRec *)h))->pos2 = ((StgMove *)((StgRec *)h))->pos;
    ((StgMove *)((StgRec *)h))->fix2.x = ((StgMove *)((StgRec *)h))->fix.x;
    ((StgMove *)((StgRec *)h))->fix2.y = ((StgMove *)((StgRec *)h))->fix.y;
    ((StgMove *)((StgRec *)h))->fix2.z = ((StgMove *)((StgRec *)h))->fix.z;
    fix_w = ((StgRec *)h)->f28;
    ((StgMove *)((StgRec *)h))->fix2.w = fix_w;
    ((StgMove *)((StgRec *)h))->rot2 = ((StgMove *)((StgRec *)h))->rot;
    PS1_FN(StgFnArg, D_801253BC[((StgRec *)h)->f03])(((StgRec *)h), fix_w);
    if (((StgRec *)h)->f00 & 2) {
        func_8002C8CC((u8 *)((StgRec *)h), 0x30, 0x200, 0);
    }
    f09_val = ((StgRec *)h)->f09;
    if (f09_val != 0) {
        func_80032488((u8 *)((StgRec *)h));
        return;
    }
    ((StgRec *)h)->f09 = f09_val + 1;
}

/* Per-frame handler, a switch on f08. When Scene_work byte 0 is 0, f08 = 0xA first. "turn" below is f56 = (f56 + func_80031BEC(pos,
 * Player_work pos, f56, f64)) & 0xFFF. 0: func_801129A4(record), f08 += 1. 1: when D_800C1B11 is 2: func_80053A08(0, 0x29),
 * func_800322A8(record, 8, 0), f08 += 1. 2: when D_80098A58 has no mask 0x08000000: func_8001F158(), f08 += 1. 3: while Scene_work
 * byte 9 is 1: turn; else f08 += 1. 4: when byte 9 is 3: pos.x = 0xA0, pos.z = -0x12C, f56 = 0x700, f08 += 1. 5: when byte 9 is 5:
 * f08 += 1. 6: turn; once the result is 0 and func_8003A13C() is 0: func_80053A08(0, 0x30), f09 = 0, f08 += 1. 7: when
 * D_80098A58 has no mask 0x08000000: if its low byte is 0 then func_8001F158(), f08 = 0xA; else turn and, once the result is 0 and
 * func_8003A13C() is 0: func_80053A08(0, 0x31), func_800322A8(record, 8, 0), f09 = 0, f08 += 1. 8: when D_80098A58 has no mask
 * 0x08000000: f08 = 6. 9: nothing. 10: f03 = 1, f08 = 1, f09 = 0. */
void func_801125AC(StgRec *r, s32 param) {
    u8 *scene = D_800C4C48;
    PL_WORK *pl = (PL_WORK *)D_800B51B0;
    s32 n;

    if (scene[0] == 0) {
        r->f08 = 0xA;
    }
    switch (r->f08) {
    case 0:
        func_801129A4(r);
        r->f08 = r->f08 + 1;
        break;
    case 1:
        if (D_800C1B11 == 2) {
            func_80053A08(0, 0x29);
            func_800322A8((u8 *)r, 8, 0);
            r->f08 = r->f08 + 1;
        }
        break;
    case 2:
        if (!(D_80098A58 & 0x08000000)) {
            func_8001F158();
            r->f08 = r->f08 + 1;
        }
        break;
    case 3:
        if (scene[9] == 1) { /* PS1-layout: scene byte +9 */
            r->f56 = ((u16)r->f56 + func_80031BEC((SVECTOR *)&r->pos, (SVECTOR *)&pl->pos, r->f56, r->f64)) & 0xFFF;
        } else {
            r->f08 = r->f08 + 1;
        }
        break;
    case 4:
        if (scene[9] == 3) { /* PS1-layout: scene byte +9 */
            r->pos.x = 0xA0;
            r->pos.z = -0x12C;
            r->f56 = 0x700;
            r->f08 = r->f08 + 1;
        }
        break;
    case 5:
        if (scene[9] == 5) { /* PS1-layout: scene byte +9 */
            r->f08 = r->f08 + 1;
        }
        break;
    case 6:
        n = func_80031BEC((SVECTOR *)&r->pos, (SVECTOR *)&pl->pos, r->f56, r->f64);
        r->f56 = ((u16)r->f56 + n) & 0xFFF;
        if ((s16)n == 0 && func_8003A13C() == 0) {
            func_80053A08(0, 0x30);
            r->f09 = 0;
            r->f08 = r->f08 + 1;
        }
        break;
    case 7:
        if (!(D_80098A58 & 0x08000000)) {
            if (!(D_80098A58 & 0xFF)) {
                func_8001F158();
                r->f08 = 0xA;
                break;
            }
            n = func_80031BEC((SVECTOR *)&r->pos, (SVECTOR *)&pl->pos, r->f56, r->f64);
            r->f56 = ((u16)r->f56 + n) & 0xFFF;
            if ((s16)n == 0 && func_8003A13C() == 0) {
                func_80053A08(0, 0x31);
                func_800322A8((u8 *)r, 8, 0);
                r->f09 = 0;
                r->f08 = r->f08 + 1;
            }
        }
        break;
    case 8:
        if (!(D_80098A58 & 0x08000000)) {
            r->f08 = 6;
        }
        break;
    case 9:
        break;
    case 10:
        r->f03 = 1;
        r->f08 = 1;
        r->f09 = 0;
        break;
    }
}

s32 func_80112A60(StgRec *);

/* Per-frame handler, a switch on f08; ends with func_80051B68(record, 1, -1, 0). 0: func_801129A4(record), f08 += 1. 1: when
 * func_80112A60(record) is non-zero: f08 += 1. 2: turns f56 towards Player_work pos (func_80031BEC, & 0xFFF); once the result is 0
 * and func_8003A13C() is 0: func_80053A08(0, 0x49), func_800322A8(record, 8, 0), f09 = 0, f08 += 1. 3: when D_80098A58 has no mask
 * 0x08000000: Camera_move_end_scene_restore(), f08 += 1. 4: when func_8003A13C() is 0: Player_work fBD &= 0xBF, Player_work f00
 * |= 2, f08 = 1. */
void func_8011283C(StgRec *r, s32 param2) {
    PL_WORK *pl = (PL_WORK *)D_800B51B0;
    s32 n;

    switch (r->f08) {
    case 0:
        func_801129A4(r);
        r->f08 = r->f08 + 1;
        break;
    case 1:
        if (func_80112A60(r) != 0) {
            r->f08 = r->f08 + 1;
        }
        break;
    case 2:
        n = func_80031BEC((SVECTOR *)&r->pos, (SVECTOR *)&pl->pos, r->f56, r->f64);
        r->f56 = ((u16)r->f56 + n) & 0xFFF;
        if ((s16)n == 0 && func_8003A13C() == 0) {
            func_80053A08(0, 0x49);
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

/* Initialises the record: f56 = 0x12C, f64 = 0x80, f54, f58, f44, f46, f48, f6E, fB0, fB2, f78 = 0, ORs 2 into f00,
 * func_8002F9C4(record, 0), f158 = 0x02000200, the word at +0x15C = 0x200, f15E = 0x4210, f10 = &D_801253C4, pos.y =
 * func_80048E6C(record) and f20 = pos.y << 16, func_800322A8(record, 0, 0), f09 = 0. */
#ifdef NON_MATCHING
void func_801129A4(StgRec *r) {
    s32 t;

    r->f56 = 0x12C;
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
    r->f10 = PS1_A(&D_801253C4);
    func_800322A8((u8 *)r, 0, 0);
    r->f09 = 0;
}
#else
INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text_8011146C", func_801129A4);
#endif

/* The same function as st04's func_8010528C (identical asm: tools/families.py). */
/* When this record is the player's target (D_800B5334), sets f64 from its turn toward the player, clears the player's f184 and
 * f00 mask 0x02, sets its fBD mask 0x40 and starts a scene-hold camera move (Camera_move_start_scene_hold) aimed just above
 * f180[0]. Returns 1, else 0. */
s32 func_80112A60(StgRec *r) {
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
        D_8012BA60[0] = r->f180[0].vx;
        D_8012BA60[1] = r->f180[0].vy - 0x20;
        D_8012BA60[2] = r->f180[0].vz;
        Camera_move_start_scene_hold(D_8012BA60, 0x100, func_80031198((SVECTOR *)&pl->pos, (SVECTOR *)&r->pos) + 0x800, D_800A396C);
        return 1;
    }
    return 0;
}

extern u32 D_801253F0[];

/* Per-frame handler: f15E = 0x4210; when mask 2 of f00 is set calls func_8002C8CC(record, 0x30, 0x200, 0); calls the handler
 * D_801253F0[f03](record); then func_80051B68(record, 3, -1, 0) when f09 is non-zero, else func_80051B68(record, 1, -1, 0). */
void func_80112B90(ObjHdr *h) {
    ((StgRec *)h)->f15E = 0x4210;
    if (((StgRec *)h)->f00 & 2) {
        func_8002C8CC((u8 *)((StgRec *)h), 0x30, 0x200, 0);
    }
    PS1_FN(StgFn, D_801253F0[((StgRec *)h)->f03])((StgRec *)h);
    /* the call is repeated in both arms: a `? 3 : 1` argument or an a1 local compiles the branch differently */
    if (((StgRec *)h)->f09 != 0) {
        func_80051B68((u8 *)((StgRec *)h), 3, -1, 0U);
    } else {
        func_80051B68((u8 *)((StgRec *)h), 1, -1, 0U);
    }
}

/* Runs the state handler of a stage record: calls the function that the table D_801253D0 holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void func_80112C24(StgRec *obj) {
    PS1_FN(StgFn, D_801253D0[obj->f08])(obj);
}

/* Runs the state handler of a stage record: calls the function that the table D_801253DC holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void func_80112C60(StgRec *obj) {
    PS1_FN(StgFn, D_801253DC[obj->f08])(obj);
}

extern u8 D_801253F8[];

/* Initialisation: sets bit 1 (mask 0x2) of f00, calls func_8002F9C4(rec, 0), sets f10 to the address of D_801253F8, f158 = 0x02000200, the word
 * at +0x15C = 0x200 and f15E = 0x4210, and zeroes rot.x, rot.z, f78, f44, f46, f48, f4C, f4E, f50 and f09. fix is pos shifted left 16 and the saved
 * copies pos2, rot2 and fix2 are made from pos, rot and fix. f64 = 0x80. Then it calls func_800322A8(rec, f0E, 0), clears f0D and adds 1 to f08. */
#ifdef NON_MATCHING
/* FUNCTIONAL: this C was MATCHING with a comment that justifies the code by the compiler's output (D10) (devicelint); kept as the PC body, the PS1 build is INCLUDE_ASM. Its byte identity at commit 359cd9866 is the equivalence proof (no functest). */
void func_80112C9C(StgRec *rec) {
    StgMove *m = (StgMove *)rec;

    rec->f00 |= 2;
    func_8002F9C4((u8 *)rec, NULL);
    rec->f10 = PS1_A(D_801253F8); /* stored before f158: the order the original schedules */
    rec->f158 = 0x02000200;
    *(u32 *)((u8 *)rec + 0x15C) = 0x200; /* PS1-layout: a word over f15C and f15E; the word store then the overlapping f15E store, as in func_80112F34 */
    m->rot.x = 0;
    m->rot.z = 0;
    rec->f78 = 0;
    rec->f44 = 0;
    rec->f46 = 0;
    m->fix.x = (s32)((u32)m->pos.x << 16); /* pos.x/y/z are read again below (pos2, not a cached local): caching each in a local changes 35-60 lines and shrinks 284 -> 280 B */
    m->fix.y = (s32)((u32)m->pos.y << 16);
    m->pos2.y = m->pos.y;
    rec->f15E = 0x4210;
    m->fix.z = (s32)((u32)m->pos.z << 16); /* pos.z read twice, not cached: a local changes 35 lines and shrinks 284 -> 280 B */
    m->pos2.z = m->pos.z;
    m->rot2.x = m->rot.x;
    m->rot2.y = m->rot.y;
    m->rot2.z = m->rot.z;
    m->fix2.x = m->fix.x;
    m->fix2.y = m->fix.y;
    m->fix2.z = m->fix.z;
    m->pos2.x = m->pos.x;
    rec->f48 = 0;
    rec->f4C = 0;
    rec->f4E = 0;
    rec->f50 = 0;
    rec->f09 = 0;
    rec->f64 = 0x80;
    func_800322A8((u8 *)rec, (s8)rec->f0E, 0);
    rec->f0D = 0;
    rec->f08 = rec->f08 + 1;
}
#else
INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text_8011146C", func_80112C9C);
#endif

/* When D_800B5334 equals this record's address: clears D_800B5334, clears mask 0x02 of pl->f00,
 * sets mask 0x80 of pl->fBD, calls Camera_move_start_scene_hold(v, 0x100, func_80031198(player
 * pos, record pos) + 0x800, D_800A396C) with v = (f180[0].vx, f180[0].vy - 0x20, f180[0].vz), then
 * func_800322A8(record, 1, 0), D_8012BA70 = func_80031198(record pos, player pos), f08 = 2.
 * Otherwise func_80032488(record) when f0D is 0, else func_800322A8(record, (s8)f0E, 0) and f0D =
 * 0. */
void func_80112DB8(StgRec *r) {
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
        D_8012BA70 = func_80031198(rec_pos, (SVECTOR *)&pl->pos);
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

/* func_8002FEA4(record, f44, 0, 0). When f0D is 0: func_80032488(record). Else func_800322A8(record, (s8)f0E, 0), f0D = 0. */
void func_80112ED0(StgRec *r) {
    func_8002FEA4((u8 *)r, r->f44, 0, 0);
    if (r->f0D == 0) {
        func_80032488(r);
        return;
    }
    func_800322A8((u8 *)r, (s8)r->f0E, 0);
    r->f0D = 0;
}

/* Initialisation: as func_80112C9C but f09 is not cleared. Sets bit 1 (mask 0x2) of f00, calls func_8002F9C4(rec, 0), sets f10 to the address of
 * D_801253F8, f158 = 0x02000200, the word at +0x15C = 0x200 and f15E = 0x4210, and zeroes rot.x, rot.z, f78, f44, f46, f48, f4C, f4E and f50. fix is
 * pos shifted left 16 and pos2, rot2 and fix2 are made from pos, rot and fix. f64 = 0x80. Then it calls func_800322A8(rec, f0E, 0), clears f0D and
 * adds 1 to f08. */
#ifdef NON_MATCHING
/* FUNCTIONAL: this C was MATCHING with a comment that justifies the code by the compiler's output (D10) (devicelint); kept as the PC body, the PS1 build is INCLUDE_ASM. Its byte identity at commit 359cd9866 is the equivalence proof (no functest). */
void func_80112F34(StgRec *rec) {
    StgMove *m = (StgMove *)rec;

    rec->f00 |= 2;
    func_8002F9C4((u8 *)rec, NULL);
    rec->f10 = PS1_A(D_801253F8); /* stored before f158: the order the original schedules */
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
INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text_8011146C", func_80112F34);
#endif

/* f56 = (f56 + func_80031D5C(D_8012BA70, f56, f64)) & 0xFFF. When that return value is 0 and
 * func_8003A13C() is 0: func_80063BC8(record pos, 3, 0, f0C), func_800322A8(record, 8, 0), f09 =
 * 1, f08 += 1. Otherwise func_80032488(record). */
void func_8011304C(StgRec *r) {
    s16 temp_v0;

    temp_v0 = func_80031D5C((s32)D_8012BA70, (s32)r->f56, (s32)r->f64);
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

/* When D_800987B0[0] is 0: Camera_move_end_scene_restore(), func_800322A8(record, 1, 0), f08 += 1. Else func_80032488(record). */
void func_801130F4(StgRec *r) {
    if (D_800987B0[0] == 0) {
        Camera_move_end_scene_restore();
        func_800322A8((u8 *)r, 1, 0);
        r->f08 = r->f08 + 1;
        return;
    }
    func_80032488(r);
}

/* t = func_80031D5C(f5E, f56, f64); f56 = (f56 + t) & 0xFFF. When t is 0 and func_8003A13C() is 0: func_800322A8(record, 0, 0),
 * f09 = 0, D_800B526D &= 0x7F, Player_work f00 |= 2, f08 = 1. Else func_80032488(record). */
void func_80113158(StgRec *r) {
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

extern u32 D_80125404[];

/* A per-frame handler of the record: saves the position, the fixed-point position and the rotation (pos2, fix2, rot2), runs the step the state byte f03 picks from
 * D_80125404, then starts the animation the byte fAC names when it changed from fAD, else steps it, and, when f00 has bit 2, calls func_8002C8CC with the radius 0x50 (and 0x200). */
void func_8011320C(ObjHdr *h) {
    StgRec *stg = (StgRec *)h;
    u8 anim; /* a u8 local: the field fAC itself is loaded signed */

    ((StgMove *)stg)->pos2 = ((StgMove *)stg)->pos;
    ((StgMove *)stg)->fix2 = ((StgMove *)stg)->fix;
    ((StgMove *)stg)->rot2 = ((StgMove *)stg)->rot;
    PS1_FN(StgFn, D_80125404[stg->f03])(stg);
    anim = stg->fAC;
    if (stg->fAD != anim) {
        func_800322A8((u8 *)stg, anim, 0);
    } else {
        func_80032488(stg);
    }
    if (stg->f00 & 2) {
        func_8002C8CC((u8 *)stg, 0x50, 0x200, 0);
    }
    stg->fAD = stg->fAC;
}

/* When f08 is 0: func_801134B8(record), f08 += 1. */
void func_80113310(StgRec *r) {
    if (r->f08 == 0) {
        func_801134B8(r);
        r->f08 = r->f08 + 1;
    }
}
