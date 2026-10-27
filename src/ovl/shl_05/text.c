#include "common.h"
#include "nearobj.h"
#include "actorhelpers.h"
#include "ps1ptr.h"
#include "ovl/stgrec.h"
#include "stgqueue.h"
#include "playerpos.h"
#include "scene.h"
#include "mojislot.h"
#include "psyq/libgte.h"

extern u32 D_800D9600;
u32 func_800D9508(StgPos *arg0, StgPos *arg1);

void func_8002C8CC(u8 *, s32, s32, s32);
void func_80051BAC(u8 *);
extern u8 D_80089C6C[];
extern u32 D_800D95EC[];
extern s8 D_800B56CC;

/* Calls D_800D95EC[f08](arg0), copies the halfwords x, y, z of the position at +0x90 into a
 * local, then calls func_800341BC(local, 8, 0, 0x6000 if f0C != 0 else 0x4000, f01, arg0 +
 * 0xC4, the halfword at D_80089C6C + D_800B56CC * 8 | 0x08000000, 0, 0x80); finally
 * func_8002C8CC(arg0, 0x18, 0x200, 0) and func_80051BAC(arg0), whichever branch ran. */
void func_800D8804(StgRec *arg0) {
    u16 sp[4];
    StgPos *p90 = (StgPos *)((u8 *)arg0 + 0x90); /* PS1-layout */
    PS1_FN(StgFn, D_800D95EC[arg0->f08])(arg0);
    sp[0] = p90->x;
    sp[1] = p90->y;
    sp[2] = p90->z;
    if (arg0->f0C != 0) {
        func_800341BC((u8 *)sp, 8, 0, 0x6000, arg0->f01, (u8 *)arg0 + 0xC4, /* PS1-layout */
                      *(s16 *)(D_80089C6C + (D_800B56CC * 8)) | 0x08000000, 0, 0x80);
    } else {
        func_800341BC((u8 *)sp, 8, 0, 0x4000, arg0->f01, (u8 *)arg0 + 0xC4, /* PS1-layout */
                      *(s16 *)(D_80089C6C + (D_800B56CC * 8)) | 0x08000000, 0, 0x80);
    }
    func_8002C8CC((u8 *)arg0, 0x18, 0x200, 0);
    func_80051BAC((u8 *)arg0);
}

/* A row of the 8-byte table at D_80089C70 (the velocity scale, picked by the signed byte D_800B56CE; only the first halfword is read here). */
typedef struct { s16 f0, f2, f4, f6; } Tbl8;
PS1_LAYOUT(Tbl8, 8);
extern Tbl8 D_80089C70[];
/* matching: declared as an array and read as [0] (a plain scalar lets cc1 keep the byte in a register across the three products, the original reloads it: as a scalar
 * the function differs in 21 lines (tools/diff.py) and shrinks from 616 to 596 bytes; the frame stays 0x60) */
extern s8 D_800B56CE[];
extern u32 D_800D95B0[];
extern s32 D_800D95BC[12]; /* six (w, h) pairs of size bytes, picked by f09 */
extern s32 D_800D95C0[11]; /* the same table from its second word (PS1-layout: D_800D95BC + 4; func_800D8DF4 reads the h column through it) */
void func_800D94C0(StgRec *arg0);
s32 func_800D90B0(StgRec *arg0);
void func_80030150(s32 *, s16 *);

/* The display words of the record (PS1-layout: the position at 0x90 and the size pair at 0x96/0x97, the 0x18 at 0x98). */
typedef struct {
    u8 pad00[0x90];
    u16 f90;
    u16 f92;
    u16 f94;
    u8 f96;
    u8 f97;
    u16 f98;
} StgDisp;
PS1_LAYOUT(StgDisp, 0x9A);

/* Spawns the object: clears the child words and state, takes the facing of func_80039B80 and the record's heading f64, turns the unit vector (0, 0, -0x1000) by it into the velocity f44..f48 (scaled by the table row D_800B56CE picks, >> 4), saves the fix/pos pair at 0x34/0x2C, sets the handler table D_800D95B0 and the first size pair, steps to the next state and queues the effect 0x127; a landing (func_800D90B0) switches to handler 3. */
#ifdef NON_MATCHING
/* FUNCTIONAL: this C was MATCHING with a field stored back to itself, the loads and stores the original has (devicelint D2; the plain form is 8-24 B short and the farm permuter's best is not a match); kept as the PC body. Its byte identity at commit 1808e9c6c is the equivalence proof (no functest). */
void func_800D8928(StgRec *rec) {
    SVECTOR dir;
    SVECTOR ang;
    VECTOR out;
    MATRIX m;
    s32 vx;
    StgMove *mv = (StgMove *)rec; /* PS1-layout */
    StgDisp *d = (StgDisp *)rec; /* PS1-layout */

    PS1_RESIDUE(ang.pad);
    PS1_RESIDUE(dir.pad);
    Nearobj_mask_clear(rec->f0C);
    rec->f09 = 0;
    rec->f0B = 0;
    rec->state = 0;
    rec->f0E = 0;
    rec->fC4 = 0;
    *(u32 *)((u8 *)rec + 0xC8) = 0; /* PS1-layout */
    rec->f00 = rec->f00; /* matching: the original loads the flags byte here and stores it back unchanged after the call */
    rec->f06 |= 0x20;
    ang.vx = func_80039B80();
    ang.vy = rec->f64 & 0xFFF;
    ang.vz = 0;
    RotMatrixYXZ(&ang, &m);
    dir.vx = 0;
    dir.vy = 0;
    dir.vz = -0x1000;
    ApplyMatrix(&m, &dir, &out);
    vx = out.vx;
    dir.vx = vx;
    dir.vy = out.vy;
    dir.vz = out.vz;
    rec->f44 = ((s16)vx * D_80089C70[D_800B56CE[0]].f0) >> 4;
    rec->f46 = (dir.vy * D_80089C70[D_800B56CE[0]].f0) >> 4;
    rec->f48 = (dir.vz * D_80089C70[D_800B56CE[0]].f0) >> 4;
    rec->f4C = 0;
    rec->f50 = 0;
    rec->f7C = 0;
    rec->f88 = 0x3D48000E;
    rec->f8C = 0x2C808080;
    rec->f4E = 0x200;
    func_80030150((s32 *)&mv->fix, (s16 *)&mv->pos);
    mv->fix2.x = mv->fix.x - (s32)((u32)(s32)rec->f44 << 10);
    mv->fix2.y = mv->fix.y;
    mv->fix2.z = mv->fix.z - (s32)((u32)(s32)rec->f48 << 10);
    func_80030150((s32 *)&mv->fix2, (s16 *)&mv->pos2);
    rec->f78 = (s32)PS1_A(D_800D95B0);
    d->f96 = D_800D95BC[0];
    d->f97 = D_800D95C0[0];
    d->f98 = 0x18;
    rec->f00 |= 2;
    rec->f74 = 1;
    func_800D94C0(rec);
    d->f90 = rec->pos.x;
    d->f92 = rec->pos.y - 8;
    d->f94 = rec->pos.z;
    rec->f0E &= 0xFB;
    rec->f08++;
    func_8001A050(0x127, &rec->pos);
    /* the result is tested as a halfword (sll 16): without the cast 3 lines change and the function shrinks from 616 to 612 bytes */
    if ((s16)func_800D90B0(rec) != 0) {
        rec->f08 = 3;
        rec->f0D = 0;
    }
}
#else
INCLUDE_ASM("asm/us/ovl/shl_05/nonmatchings/text", func_800D8928);
#endif

extern s8 Game_stage[];
void func_800D935C(StgRec *arg0);
void func_800D9450(StgRec *, StgRec *);

/* Per-frame step of the object: a hit (func_80037694) or a set f7C ends it (an effect record from the pool, if one is free, is set up by
 * func_800D9450; then the record is cleared and released); otherwise the previous fix/pos are saved at 0x34/0x2C, the display word reset,
 * the motion stepped (func_800D935C) and both positions refreshed. In stages 0x10/0x11 at or above y -1 the object is released too.
 * A landing (func_800D90B0) or the 150th frame of the state counter switches to handler 3; otherwise the counter and the 6-frame size
 * cycle f09 advance. The display position at 0x90 follows pos (y raised by 8) with the size pair of the cycle at 0x96/0x97. */
void func_800D8B90(StgRec *arg0) {
    StgMove *m = (StgMove *)arg0; /* PS1-layout */
    u8 *fx;

    func_800D94C0(arg0);
    if (func_80037694((u8 *)arg0, 0) != 0 || arg0->f7C != 0) {
        arg0->f9C = 0;
        fx = func_80031618();
        if (fx != NULL) {
            func_800D9450(arg0, (StgRec *)fx);
        }
        arg0->f00 = 0;
        func_80031930((u8 *)arg0);
        return;
    }
    m->fix2 = m->fix;
    m->pos2 = m->pos;
    arg0->f8C = 0x2C808080;
    func_800D935C(arg0);
    func_80030150((s32 *)&m->fix2, (s16 *)&m->pos2); /* PS1-layout: three words from 0x34, three halfwords from 0x2C */
    func_80030150((s32 *)&m->fix, (s16 *)&m->pos); /* PS1-layout: three words from 0x1C, three halfwords from 0x14 */
    if ((u32)((u8)Game_stage[0] - 0x10) < 2 && arg0->pos.y >= -1) {
        arg0->f00 = 0;
        func_80031930((u8 *)arg0);
        return;
    }
    /* the result is tested as a halfword (sll 16): without the cast 11 lines change and the function shrinks from 464 to 460 bytes */
    if ((s16)func_800D90B0(arg0) != 0) {
        arg0->f08 = 3;
        arg0->f0D = 0;
    }
    if (arg0->state >= 0x96) {
        arg0->f08 = 3;
        arg0->f0D = 0;
    } else {
        arg0->state++;
        arg0->f09++;
        if (arg0->f09 >= 6) {
            arg0->f09 = 0;
        }
    }
    *(u16 *)((u8 *)arg0 + 0x90) = arg0->pos.x; /* PS1-layout */
    *(u16 *)((u8 *)arg0 + 0x92) = arg0->pos.y - 8; /* PS1-layout */
    *(u16 *)((u8 *)arg0 + 0x94) = arg0->pos.z; /* PS1-layout */
    *((u8 *)arg0 + 0x96) = D_800D95BC[arg0->f09 * 2]; /* PS1-layout */
    *((u8 *)arg0 + 0x97) = D_800D95BC[arg0->f09 * 2 + 1]; /* PS1-layout */
}

/* Ends the record's flight: sets up its display (words 0x88/0x8C, size pair 0xD8/0xD8 at 0x96/0x97, 0x20 at 0x98) with the position and the display
 * position at 0x90 both taken from the high halves of the fixed-point position at 0x1C, hands an effect record from the pool (func_80031618), if one is
 * free, to func_800D9450, then clears the record and releases it (func_80031930). */
void func_800D8D60(StgRec *rec) {
    s32 x;
    s32 y;
    s32 z;
    u8 *fx;
    StgPosUV *p90 = (StgPosUV *)((u8 *)rec + 0x90); /* PS1-layout */

    rec->f88 = 0x3D48000E;
    x = ((u16 *)((u8 *)rec + 0x1C))[1]; /* PS1-layout: high halves of fix x, y, z */
    y = ((u16 *)((u8 *)rec + 0x1C))[3]; /* PS1-layout */
    z = ((u16 *)((u8 *)rec + 0x1C))[5]; /* PS1-layout */
    rec->f8C = 0x2C808080;
    p90->u = 0xD8;
    p90->v = 0xD8;
    *(u16 *)&rec->f98 = 0x20; /* PS1-layout */
    rec->pos.x = x;
    p90->x = x;
    rec->pos.y = y;
    p90->y = y;
    rec->pos.z = z;
    p90->z = z;
    fx = func_80031618();
    if (fx != NULL) {
        func_800D9450(rec, (StgRec *)fx);
    }
    rec->f00 = 0;
    func_80031930((u8 *)rec);
}

/* Per-frame step of the object once it has landed: a hit (func_80037694) or a set f7C releases it (an effect record from the pool, if one is
 * free, is set up by func_800D9450, then the record is cleared and released); otherwise the previous fix/pos are saved at 0x34/0x2C, the
 * motion stepped (func_800D935C) and both positions refreshed. In stages 0x10/0x11 at or above y -1 the record is cleared and released at
 * once. Then the landing test (func_800D90B0), the display position at 0x90 (y raised by 8) with the size pair of the cycle f09 at
 * 0x96/0x97 (the cycle advances while the x speed f44 is not zero), func_800D94C0, and for 30 frames of f0D the display word 0x8C blinks
 * (every frame for the first 15, every other frame after) between 0x2C808080 and 0x2CFFFFFF; after them the record is released. */
void func_800D8DF4(StgRec *arg0) {
    StgMove *m = (StgMove *)arg0; /* PS1-layout */
    u8 *fx;
    s32 c;
    s16 mask; /* a halfword mask (sll/sra 16 before the and): an s32 one changes 11 lines and shrinks the function from 504 to 496 bytes */

    if (func_80037694((u8 *)arg0, 0) != 0 || arg0->f7C != 0) {
        arg0->f9C = 0;
    } else {
        m->fix2 = m->fix;
        m->pos2 = m->pos;
        func_800D935C(arg0);
        func_80030150((s32 *)&m->fix2, (s16 *)&m->pos2); /* PS1-layout: three words from 0x34, three halfwords from 0x2C */
        func_80030150((s32 *)&m->fix, (s16 *)&m->pos); /* PS1-layout: three words from 0x1C, three halfwords from 0x14 */
        if ((u32)((u8)Game_stage[0] - 0x10) < 2 && arg0->pos.y >= -1) {
            arg0->f00 = 0;
            func_80031930((u8 *)arg0);
            return;
        }
        func_800D90B0(arg0);
        *(u16 *)((u8 *)arg0 + 0x90) = arg0->pos.x; /* PS1-layout */
        *(u16 *)((u8 *)arg0 + 0x92) = arg0->pos.y - 8; /* PS1-layout */
        *(u16 *)((u8 *)arg0 + 0x94) = arg0->pos.z; /* PS1-layout */
        *((u8 *)arg0 + 0x96) = D_800D95BC[arg0->f09 * 2]; /* PS1-layout */
        /* the h column read from its own symbol D_800D95C0 (= &D_800D95BC[1]): indexing it as D_800D95BC[f09 * 2 + 1] gives the function
         * an 8-byte stack slot it never uses (frame 0x20 instead of 0x18); the wrap above (and func_800D8B90's) keeps f09 below 6, so every
         * index lies inside the 11 words from D_800D95C0 to the end of the pair table */
        *((u8 *)arg0 + 0x97) = D_800D95C0[arg0->f09 * 2]; /* PS1-layout */
        if (arg0->f44 != 0) {
            arg0->f09++;
            if (arg0->f09 >= 6) {
                arg0->f09 = 0;
            }
        }
        func_800D94C0(arg0);
        c = *(s8 *)&arg0->f0D;
        if (c < 0x1E) {
            mask = c < 0xF ? 1 : -1;
            if (c & mask) {
                if (*((u8 *)arg0 + 0x8C) == 0xFF) { /* PS1-layout: the low byte of f8C */
                    arg0->f8C = 0x2C808080;
                } else {
                    arg0->f8C = 0x2CFFFFFF;
                }
            }
            arg0->f0D++;
            return;
        }
    }
    fx = func_80031618();
    if (fx != NULL) {
        func_800D9450(arg0, (StgRec *)fx);
    }
    arg0->f00 = 0;
    func_80031930((u8 *)arg0);
}

/* Sets the record up for its next placement: the two display words at 0x88/0x8C, the halfword position refreshed from the fixed-point one
 * (func_80030150), the display position at 0x90 (y raised by 16), the fix/pos copies at 0x34/0x2C, the two size bytes at 0x96/0x97, 0x20
 * at 0x98 and bit 1 of the flags. */
void func_800D8FEC(StgRec *rec) {
    StgMove *m = (StgMove *)rec; /* PS1-layout */
    StgPosUV *p90 = (StgPosUV *)((u8 *)rec + 0x90); /* PS1-layout */

    rec->f88 = 0x3D48000E;
    rec->f8C = 0x2C808080;
    /* fix and pos are read again below after the call (the callee reads the fixed-point words and writes pos: caching them in locals changes 22 lines and grows the
     * function from 196 to 228 bytes) */
    func_80030150((s32 *)&m->fix, (s16 *)&m->pos); /* PS1-layout: three words from 0x1C, three halfwords from 0x14 */
    p90->x = rec->pos.x;
    p90->y = rec->pos.y - 0x10;
    p90->z = rec->pos.z;
    m->fix2 = m->fix;
    m->pos2 = m->pos;
    p90->u = 0xD8;
    p90->v = 0xD8;
    *(u16 *)&rec->f98 = 0x20; /* PS1-layout */
    rec->f00 |= 2;
}

void func_800D9574(StgRec *arg0, StgFx *arg1);

/* The 0x34 bytes from 0x88 of the record, copied whole into an effect record from 0x14 (PS1-layout). */
typedef struct {
    u32 w[13];
} StgCopy34;
PS1_LAYOUT(StgCopy34, 0x34);

/* Returns ret (0 unless set below). Sets f74 = 1, calls func_800D94C0(arg0), mask =
 * func_8004B414(arg0); nothing more happens when mask == 0. When mask & 0x1000 is set: if
 * |f46| < 0x1001, ret = 1 and f44, f46, f48, f4C, f4E, f50 are cleared; else f46 = |f46 *
 * 0xA0| >> 8 and f44, f48 are halved (arithmetic shift). Then if Game_stage[0] == 0xB and
 * pos.y == -1: func_80031930(arg0), func_8001A050(0x102, &pos), fx = func_80031618(), copy the
 * 0x34 bytes at +0x88 into fx + 0x14 when fx is non-NULL, then func_800D9574(arg0, fx) (even
 * when fx is NULL); otherwise func_8001A050(0x129, &pos), fx = func_80031618() and, when non-
 * NULL, kind = 1, f2 = 0x83, f3 = 0 and the same copy. When mask & 0x1000 is clear:
 * func_8001A050(0x129, &pos) unless (Game_stage[0] == 0xB and pos.y == -1), then the same fx
 * fill as above. When mask != 0, func_8004AC8C(arg0 + 0x44, mask) runs last. */
s32 func_800D90B0(StgRec *arg0) {
    s32 ret;
    s32 mask;
    s32 v;
    s32 t;
    u32 k;
    StgFx *fx;

    ret = 0;
    arg0->f74 = 1;
    func_800D94C0(arg0);
    mask = func_8004B414((u8 *)arg0);
    if (mask != 0) {
        if (mask & 0x1000) {
            v = arg0->f46;
            if (v >= 0 ? v < 0x1001 : -v < 0x1001) {
                ret = 1;
                arg0->f44 = 0;
                arg0->f46 = 0;
                arg0->f48 = 0;
                arg0->f4C = 0;
                arg0->f4E = 0;
                arg0->f50 = 0;
            } else {
                t = arg0->f46 * 0xA0;
                k = (u32)t >> 8;
                if (t < 0) {
                    k = (u32)-t >> 8;
                }
                arg0->f46 = k;
                arg0->f44 = (s32)((u32)(u16)arg0->f44 << 16) >> 17;
                arg0->f48 = (s32)((u32)(u16)arg0->f48 << 16) >> 17;
            }
            if (Game_stage[0] == 0xB && arg0->pos.y == -1) {
                func_80031930((u8 *)arg0);
                func_8001A050(0x102, &arg0->pos);
                fx = (StgFx *)func_80031618();
                if (fx != NULL) {
                    *(StgCopy34 *)((u8 *)fx + 0x14) = *(StgCopy34 *)((u8 *)arg0 + 0x88); /* PS1-layout */
                }
                func_800D9574(arg0, fx);
            } else {
                func_8001A050(0x129, &arg0->pos);
                fx = (StgFx *)func_80031618();
                if (fx != NULL) {
                    fx->kind = 1;
                    fx->f2 = 0x83;
                    fx->f3 = 0;
                    *(StgCopy34 *)((u8 *)fx + 0x14) = *(StgCopy34 *)((u8 *)arg0 + 0x88); /* PS1-layout */
                }
            }
        } else {
            if (Game_stage[0] != 0xB || arg0->pos.y != -1) {
                func_8001A050(0x129, &arg0->pos);
            }
            fx = (StgFx *)func_80031618();
            if (fx != NULL) {
                fx->kind = 1;
                fx->f2 = 0x83;
                fx->f3 = 0;
                *(StgCopy34 *)((u8 *)fx + 0x14) = *(StgCopy34 *)((u8 *)arg0 + 0x88); /* PS1-layout */
            }
        }
        func_8004AC8C((SVECTOR *)((u8 *)arg0 + 0x44), mask); /* PS1-layout: the callee reads the whole 8-byte vector */
    }
    return ret;
}

/* Velocity step: adds f4C/f4E/f50 to f44/f46/f48, clamps each to +-0x6000, adds each shifted left 8 to the fixed-point words
 * f1C/f20/f24 and stores pos back to itself. */
#ifdef NON_MATCHING
/* FUNCTIONAL: this C was MATCHING with a field stored back to itself, the loads and stores the original has (devicelint D2; the plain form is 8-24 B short and the farm permuter's best is not a match); kept as the PC body. Its byte identity at commit 3098d7978 is the equivalence proof (no functest). */
void func_800D935C(StgRec *rec) {
    rec->f44 += rec->f4C;
    rec->f46 += rec->f4E;
    rec->f48 += rec->f50;
    if (rec->f44 < -0x6000) {
        rec->f44 = -0x6000;
    } else if (rec->f44 > 0x6000) {
        rec->f44 = 0x6000;
    }
    if (rec->f46 < -0x6000) {
        rec->f46 = -0x6000;
    } else if (rec->f46 > 0x6000) {
        rec->f46 = 0x6000;
    }
    if (rec->f48 < -0x6000) {
        rec->f48 = -0x6000;
    } else if (rec->f48 > 0x6000) {
        rec->f48 = 0x6000;
    }
    rec->f1C += (u32)rec->f44 << 8;
    rec->f20 += (u32)rec->f46 << 8;
    rec->f24 += (u32)rec->f48 << 8;
    rec->pos.x = rec->pos.x;
    rec->pos.y = rec->pos.y;
    rec->pos.z = rec->pos.z;
}
#else
INCLUDE_ASM("asm/us/ovl/shl_05/nonmatchings/text", func_800D935C);
#endif

extern s8 D_800B56CC;

typedef struct {
    u8 b[8];
} Bytes8; /* unaligned-capable 8-byte copy unit */

void func_800D9450(StgRec *arg0, StgRec *arg1) {
    arg1->f00 = 5;
    arg1->f02 = 0x80;
    arg1->f03 = 2;
    arg1->f0E = 1;
    if (D_800B56CC == 0) {
        arg1->f0D = 1;
    } else {
        arg1->f0D = 2;
    }
    *(Bytes8 *)((u8 *)arg1 + 0x38) = *(Bytes8 *)((u8 *)arg0 + 0x14);
}

/* d = func_800D9508(D_800B51C4, &pos); D_800D9600 = 0x80 if d >= 0x1C00 (unsigned), else d >>
 * 6. */
void func_800D94C0(StgRec *arg0) {
    u32 temp_v0 = func_800D9508((StgPos *)D_800B51C4, &arg0->pos);
    u32 var_v0;

    if (temp_v0 >= 0x1C00U) {
        var_v0 = 0x80;
    } else {
        var_v0 = temp_v0 >> 6;
    }
    D_800D9600 = var_v0;
}

/* Returns SquareRoot0 of the sum of the squared per-axis differences (x, y, z halfwords) of
 * the two positions. */
u32 func_800D9508(StgPos *arg0, StgPos *arg1) {
    s32 dx;
    s32 dy;
    s32 dz;

    dx = arg0->x - arg1->x;
    dy = arg0->y - arg1->y;
    dz = arg0->z - arg1->z;
    return SquareRoot0((dx * dx) + (dy * dy) + (dz * dz));
}

/* Effect record arg1: kind = 1, f2 = 0x19, f3 = 0, f38 = arg0->pos. */
void func_800D9574(StgRec *arg0, StgFx *arg1) {
    arg1->kind = 1;
    arg1->f2 = 0x19;
    arg1->f3 = 0;
    arg1->f38 = arg0->pos;
}
