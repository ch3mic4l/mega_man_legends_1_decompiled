#include "common.h"
#include "nearobj.h"
#include "ps1ptr.h"
#include "ovl/stgrec.h"
#include "actorhelpers.h"
#include "psyq/libc.h"
#include "memmap.h"
#include "plwork.h"
#include "psyq/libgte.h"


extern u32 D_800D8F88[];
extern u8 D_800D8F98[];

typedef void ShlFn(u8 *);

typedef struct { u8 b[8]; } B8;   /* an 8-byte block copied as bytes (lwl/lwr pairs in the asm), byte-aligned */

void func_80051BAC(u8 *rec);

/* PS1-layout: the parts of the record of the SHL effect handlers that these functions read and write (offsets in the
 * comments; the rest is not understood yet). */
typedef struct {
    u8 pad0;
    u8 f01;         /* 0x01 */
    u8 pad2[0x6];
    u8 f08;         /* 0x08 */
    u8 pad9[0xB];
    u16 f14;        /* 0x14 */
    u16 f16;        /* 0x16 */
    u16 f18;        /* 0x18 */
    u8 pad1A[0x2];
    s32 f1C;        /* 0x1C */
    s32 f20;        /* 0x20 */
    s32 f24;        /* 0x24 */
    s32 f28;        /* 0x28 */
    u8 f2C[0x8];    /* 0x2C, copied from 0x14 */
    s32 f34;        /* 0x34 */
    s32 f38;        /* 0x38 */
    s32 f3C;        /* 0x3C */
    s32 f40;        /* 0x40 */
    s16 f44;        /* 0x44 */
    u16 f46;        /* 0x46 */
    s16 f48;        /* 0x48 */
    u8 pad4A[0x4];
    u16 f4E;        /* 0x4E */
    u8 pad50[0x24];
    u8 f74;         /* 0x74 */
    u8 pad75[0x7];
    s16 f7C;        /* 0x7C */
    u8 pad7E[0x2E];
    u16 fAC;        /* 0xAC */
    u16 fAE;        /* 0xAE */
    u16 fB0;        /* 0xB0 */
    u8 padB2[0xA];
    u32 fBC;        /* 0xBC */
    u32 fC0;        /* 0xC0 */
    u32 fC4;        /* 0xC4 */
    u32 fC8;        /* 0xC8 */
    s32 fCC;        /* 0xCC */
    s32 fD0;        /* 0xD0 */
    s32 fD4;        /* 0xD4 */
} ShlFxRec;
STATIC_ASSERT(sizeof(ShlFxRec) == 0xD8, shlfxrec_size);

/* Calls the handler D_800D8F88[f08] with the record, then func_80051BAC(rec). */
void func_800D8804(u8 *rec) {
    PS1_FN(ShlFn, D_800D8F88[((ShlFxRec *)rec)->f08])(rec);
    func_80051BAC(rec);
}

void func_8002F9C4(u8 *arg0, u8 *arg1);
void func_800D8E64(ShlFxRec *arg0, s32 arg1);
s32 func_8001A050(s32 id, StgPos *pos);
extern u8 D_800D8F7C[0xC];

/* Init of the SHL effect record (its handler 0): clears its near-object mask, sets its piece table D_800D8F7C,
 * a 240-frame life (+0xCC), the player's byte +0x54C as the colour choice (+0xD0) and the player's value 0xB
 * (+0xD4); builds the matrix +0x8C from the record's yaw +0x64, derives the velocity +0x44..+0x48 (5/2 of the
 * rotated -0x1000 z unit), copies the 16.16 position into the halfword positions (+0x14, +0xAC), sets the saved
 * position fix2 one step back and pos2 from it, scales the matrix to (0x200, 0x300, 0x200), picks the colour
 * +0xB4, registers the record, sets its 0x4000 contact box, plays sound 0x132 and goes to action 1. */
void func_800D8854(u8 *arg0) {
    StgRec *r = (StgRec *)arg0;
    MATRIX *mtx;
    SVECTOR ang;
    VECTOR scl;
    s32 x;
    s32 y;
    s32 z;

    mtx = (MATRIX *)((u8 *)r + 0x8C); /* PS1-layout */
    Nearobj_mask_clear(r->f0D);
    r->f78 = PS1_A(D_800D8F7C);
    r->f74 = 1;
    r->fCC = 0xF0;
    *(u32 *)((u8 *)r + 0xBC) = 0; /* PS1-layout: the word at +0xBC (fBC is a halfword in StgRec) */
    r->fC0 = 0;
    r->fC4 = 0;
    *(u32 *)((u8 *)r + 0xC8) = 0; /* PS1-layout */
    r->f00 |= 6;
    r->f06 |= 0x20;
    r->fD0 = *(s8 *)((u8 *)(PL_WORK *)D_800B51B0 + 0x54C); /* PS1-layout: the player's byte +0x54C */
    r->fD4 = func_800375D4(D_800B51B0, 0xB);
    ang.vx = 0;
    ang.vy = (u16)r->f64 & 0xFFF;
    ang.vz = 0;
    RotMatrixYXZ(&ang, mtx);
    scl.vy = 0x1000; /* store order kept for the match (y, z, x; the same below) */
    scl.vz = 0x1000;
    scl.vx = 0x1000;
    ScaleMatrix(mtx, &scl);
    ang.vx = 0;
    ang.vy = 0;
    ang.vz = -0x1000;
    ApplyMatrix(mtx, &ang, &scl);
    r->f44 = (u32)(scl.vx * 5) >> 1;
    r->f46 = (u32)(scl.vy * 5) >> 1;
    r->f48 = (u32)(scl.vz * 5) >> 1;
    r->f4C = 0;
    r->f4E = 0x200;
    r->f50 = 0;
    x = *(u16 *)((u8 *)r + 0x1E); /* PS1-layout: the upper halves of fix */
    y = *(u16 *)((u8 *)r + 0x22); /* PS1-layout */
    z = *(u16 *)((u8 *)r + 0x26); /* PS1-layout */
    ((StgMove *)r)->pos.x = x;
    *(u16 *)((u8 *)r + 0xAC) = x; /* PS1-layout: the halfword at +0xAC (fAC is a byte in StgRec) */
    ((StgMove *)r)->pos.y = y;
    r->fAE = y;
    ((StgMove *)r)->pos.z = z;
    r->fB0 = z;
    ((StgMove *)r)->fix2 = ((StgMove *)r)->fix;
    ((StgMove *)r)->fix2.x -= (u32)(s32)r->f44 << 8;
    ((StgMove *)r)->fix2.y -= (u32)(s32)r->f46 << 8;
    ((StgMove *)r)->fix2.z -= (u32)(s32)r->f48 << 8;
    /* The upper halves of fix2 as signed halfword loads (lh): the shift form gives them, a halfword view gives lhu. */
    ((StgMove *)r)->pos2.x = ((StgMove *)r)->fix2.x >> 16;
    ((StgMove *)r)->pos2.y = ((StgMove *)r)->fix2.y >> 16;
    ((StgMove *)r)->pos2.z = ((StgMove *)r)->fix2.z >> 16;
    r->f7C = 0;
    scl.vz = 0x200; /* store order kept for the match (z, x, y) */
    scl.vx = 0x200;
    scl.vy = 0x300;
    ScaleMatrix(mtx, &scl);
    /* The colour store is written in each arm (a shared local hoists the common lui above the test). */
    if (r->fD0 != 0) {
        r->fB4 = 0x8080C0;
    } else {
        r->fB4 = 0x808080;
    }
    func_8002F9C4((u8 *)r, NULL);
    func_800D8E64((ShlFxRec *)r, 0x4000);
    func_8001A050(0x132, &((StgMove *)r)->pos);
    r->f08 = 1;
}

s32 Map_cell_tile(s16 *arg0);
s32 func_8004B414(u8 *rec);

void func_800D8EF4(u8 *rec);

/* When func_80037694(rec, 0) is 0x7FFF, f7C is nonzero or Map_cell_tile at +0x14 is 0: func_800D8EF4, func_80031930
 * and return. Otherwise: copies f1C/f20/f24/f28 to f34..f40 and the 8 bytes at +0x14 to f2C, adds f4E to the halfword
 * f46, adds f44/f46/f48 << 8 to f1C/f20/f24 and copies their upper halves to f14/f16/f18 and fAC/fAE/fB0. Then
 * func_8004B414(rec): a negative result sets f74 = 0 and f08 = 2; otherwise mask 0x1000 of it does the same, and
 * func_8004AC8C(rec + 0x44, result) is called. Ends with func_800D8E64(rec, 0x4000). */
void func_800D8AAC(u8 *arg0) {
    ShlFxRec *r = (ShlFxRec *)arg0;
    s32 temp_v0_2;
    u32 temp_a1;
    u32 temp_v0;
    u32 temp_v1;

    if ((func_80037694((u8 *)r, 0) == 0x7FFF) || (r->f7C != 0) || (Map_cell_tile((s16 *)((u8 *)r + 0x14)) == 0 /* PS1-layout */)) {
        func_800D8EF4((u8 *)r);
        func_80031930((u8 *)r);
        return;
    }
    r->f34 = r->f1C;
    r->f38 = r->f20;
    r->f3C = r->f24;
    r->f40 = r->f28;
    *(B8 *)r->f2C = *(B8 *)((u8 *)r + 0x14); /* PS1-layout */
    /* `r->f46` is read 2 times: cached in a local it gives 35 differing lines (368 -> 364 B) (formlint) */
    r->f46 = (r->f46 + r->f4E);
    r->f1C = r->f1C + (s32)((u32)(s32)r->f44 << 8);
    r->f24 = r->f24 + (s32)((u32)(s32)r->f48 << 8);
    r->f20 = r->f20 + (s32)((u32)(s32)(s16)r->f46 << 8);
    temp_v0 = *(u16 *)((u8 *)r + 0x1E); /* PS1-layout: the upper half of f1C */
    temp_a1 = *(u16 *)((u8 *)r + 0x22); /* PS1-layout: the upper half of f20 */
    temp_v1 = *(u16 *)((u8 *)r + 0x26); /* PS1-layout: the upper half of f24 */
    r->f14 = temp_v0;
    r->fAC = temp_v0;
    r->f18 = temp_v1;
    r->fB0 = temp_v1;
    r->f16 = temp_a1;
    r->fAE = temp_a1;
    temp_v0_2 = func_8004B414((u8 *)r);
    if (temp_v0_2 >= 0) {
        if (temp_v0_2 & 0x1000) {
            r->f74 = 0;
            r->f08 = 2;
        }
        func_8004AC8C((SVECTOR *)((u8 *)r + 0x44), temp_v0_2); /* PS1-layout */
    } else {
        r->f74 = 0;
        r->f08 = 2;
    }
    func_800D8E64(r, 0x4000);
}

u16 func_80050C2C(u8 *rec);
s32 func_80048E6C(u8 *arg0);

/* Per-frame step of a grounded SHL effect: when the probe func_80037694 finds no floor (0x7FFF) it spawns the
 * end effect and frees the record; otherwise it saves the previous motion (fix2 = fix, pos2 = pos), runs the
 * motion/collision helpers, snaps the height to the floor func_80048E6C finds (the halfword +0x16 and its 16.16
 * copy +0x20), copies the position into +0xAC..+0xB0, and after 60 such frames (the counter +0xCC) goes to
 * action 3. Ends with the 0x6000 contact box of func_800D8E64. */
void func_800D8C1C(u8 *arg0) {
    ShlFxRec *r;

    if (func_80037694(arg0, 0) == 0x7FFF) {
        func_800D8EF4(arg0);
        func_80031930(arg0);
        return;
    }
    r = (ShlFxRec *)arg0;
    ((StgMove *)r)->fix2 = ((StgMove *)r)->fix;
    ((StgMove *)r)->pos2 = ((StgMove *)r)->pos;
    func_80050C2C((u8 *)r);
    func_8004B414((u8 *)r);
    /* The height is stored straight from the call and f16 is read back twice: caching the call's result in a local
     * folds the rereads (the lhu of +0x16 goes away), changing 14 lines and shrinking the function from 248 to 244 bytes. */
    r->f16 = func_80048E6C((u8 *)r);
    r->f20 = (u32)r->f16 << 0x10;
    r->fAC = r->f14;
    r->fAE = r->f16;
    r->fB0 = r->f18;
    if (--r->fCC == 0) {
        r->fCC = 0x3C;
        r->f08 = 3;
    }
    func_800D8E64(r, 0x6000);
}

/* Per-frame step of a lit SHL effect: like func_800D8C1C (floor probe, saved motion, height snap, position
 * copy to +0xAC) but the colour +0xB4 follows the pad halfword at scratchpad +2: bit 1 set gives 0xE0E0E0 (and
 * with bit 0 also set plays sound 0x133 at the position), else +0xD0 chooses 0x8080C0 or 0x808080. When the
 * frame counter +0xCC runs out it spawns the end effect and frees the record instead of the contact box. */
#ifdef NON_MATCHING
/* FUNCTIONAL: this C was MATCHING with a comment that justifies the code by the compiler's output (D10) (devicelint); kept as the PC body, the PS1 build is INCLUDE_ASM. Its byte identity at commit 359cd9866 is the equivalence proof (no functest). */
void func_800D8D14(u8 *fx) {
    ShlFxRec *r;
    /* The counter's address is taken before the floor probe: the original keeps it in a saved register across
     * the calls (a plain `--r->fCC` folds the offset into the load and store). */
    s32 *timer = &((ShlFxRec *)fx)->fCC;
    StgPos *pos;
    u32 pad;

    if (func_80037694(fx, 0) == 0x7FFF) {
        func_800D8EF4(fx);
        func_80031930(fx);
    } else {
        r = (ShlFxRec *)fx;
        pos = &((StgMove *)r)->pos;
        ((StgMove *)r)->fix2 = ((StgMove *)r)->fix;
        ((StgMove *)r)->pos2 = *pos;
        func_80050C2C((u8 *)r);
        func_8004B414((u8 *)r);
        /* The height is stored straight from the call and f16 read back (as in func_800D8C1C): caching it in
         * a local folds the reread. */
        r->f16 = func_80048E6C((u8 *)r);
        r->f20 = (u32)r->f16 << 0x10;
        r->fAC = r->f14;
        r->fAE = r->f16;
        r->fB0 = r->f18;
        pad = *(u16 *)MEMMAP_PTR(SCRATCHPAD(0x2));
        /* The colour store is written in each arm (a shared local hoists the common lui above the +0xD0 test). */
        if (pad & 2) {
            if (pad & 1) {
                func_8001A050(0x133, pos);
            }
            *(u32 *)((u8 *)r + 0xB4) = 0xE0E0E0; /* PS1-layout */
        } else if (r->fD0 != 0) {
            *(u32 *)((u8 *)r + 0xB4) = 0x8080C0; /* PS1-layout */
        } else {
            *(u32 *)((u8 *)r + 0xB4) = 0x808080; /* PS1-layout */
        }
        if (--*timer == 0) {
            func_800D8EF4((u8 *)r);
            func_80031930((u8 *)r);
        } else {
            func_800D8E64(r, 0x6000);
        }
    }
}
#else
INCLUDE_ASM("asm/us/ovl/shl_0b/nonmatchings/text", func_800D8D14);
#endif

/* Builds a position (f14, f16 - 0x28, f18), calls func_800341BC(&pos, 0x30, 0, arg1 & 0xFFFF, f01, rec + 0xC4,
 * fD4 | 0x08000000, 0, 0x80) and zeroes the words fBC, fC0, fC4 and fC8. */
void func_800D8E64(ShlFxRec *arg0, s32 arg1) {
    StgPos pos;

    pos.x = arg0->f14;
    pos.y = arg0->f16 - 0x28;
    pos.z = arg0->f18;
    func_800341BC((u8 *)&pos, 0x30, 0, arg1 & 0xFFFF, arg0->f01, (u8 *)arg0 + 0xC4 /* PS1-layout */, arg0->fD4 | 0x08000000, 0, 0x80);
    arg0->fBC = 0;
    arg0->fC0 = 0;
    arg0->fC4 = 0;
    arg0->fC8 = 0;
}

/* Takes a record from func_80031618; if there is one: kind = 5, f2 = 0x80, f3 = 2, f0C = 1, f0E = 1,
 * f0D = D_800D8F98[fD0 of the SHL record], and the 8 bytes at +0x14 of the SHL record are copied to its f38. */
void func_800D8EF4(u8 *rec) {
    StgFx *fx;
    u8 b;

    fx = (StgFx *)func_80031618();
    if (fx != NULL) {
        fx->kind = 5;
        fx->f2 = 0x80;
        fx->f3 = 2;
        fx->f0C = 1;
        b = D_800D8F98[((ShlFxRec *)rec)->fD0];
        fx->f0E = 1;
        fx->f0D = b;
        memcpy(&fx->f38, rec + 0x14, 8);
    }
}
