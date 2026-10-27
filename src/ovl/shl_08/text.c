#include "common.h"
#include "ps1ptr.h"
#include "ovl/shlrec.h"
#include "ovl/stgrec.h"
#include "psyq/libgte.h"
#include "psyq/libc.h"
#include "actorhelpers.h"
#include "stgqueue.h"
#include "plwork.h"
#include "nearobj.h"

extern s8 D_800B56E4;
extern u8 D_800D90F0[];
extern u32 D_800D90E8[];

void func_80051BAC(u8 *rec);

/* The record's byte +8 picks a handler from the table D_800D90E8; the record then goes to func_80051BAC. */
void func_800D8804(StgRec *arg0) {
    PS1_FN(StgFn, D_800D90E8[arg0->f08])(arg0);
    func_80051BAC((u8 *)arg0);
}

void func_8002F9C4(u8 *arg0, u8 *arg1);
void func_800D8E38(StgRec *arg0);
extern u8 D_800D90CC[0x1C];

/* Initialises f78 = the address of D_800D90CC; fC4 and the word at +0xC8 = 0; f00 |= 6; f06 |= 0x20.
 * Builds a rotation matrix at +0x8C with RotMatrixYXZ from angles (func_80039B80() plus a random
 * -8..6, then (f64 & 0xFFF) plus a random -8..6, and 0), sets f44, f46, f48 = ApplyMatrix of (0,
 * 0, -0x1000) through it, then ScaleMatrix(mtx, 0x200 each). Clears f4C, f4E, f50, f7C. pos.x,
 * pos.y, pos.z = the halfwords at +0x1E, +0x22, +0x26 (the upper halves of the 16.16 coordinates),
 * copied also to the halfword at +0xAC, fAE and fB0; fix2/pos2 = fix/pos; the
 * 8-byte slots at +0xD4, +0xDC, +0xE4, +0xEC are all set to pos; fB4 = 0x808080;
 * func_8002F9C4(rec, 0). When f03 >= 0x80 and the words at +0xBC and fC0 are both 0:
 * Nearobj_mask_clear(f0D) and f03 = 0. Then f0B = func_80037634(D_800B51B0, 8); f08 += 1;
 * func_800D8E38(rec); func_8001A050(0x12D, &pos). */
void func_800D8854(StgRec *arg0) {
    SVECTOR sv;
    VECTOR dir;
    MATRIX *mtx;
    s32 base;

    arg0->f78 = PS1_A(D_800D90CC);
    arg0->fC4 = 0;
    *(u32 *)((u8 *)arg0 + 0xC8) = 0; /* PS1-layout */
    arg0->f00 |= 6;
    arg0->f06 |= 0x20;
    base = func_80039B80();
    sv.vx = base + ((rand() & 7) - 4) * 2;
    mtx = (MATRIX *)((u8 *)arg0 + 0x8C); /* PS1-layout */
    sv.vy = ((u16)arg0->f64 & 0xFFF) + ((rand() & 7) - 4) * 2;
    sv.vz = 0;
    RotMatrixYXZ(&sv, mtx);
    sv.vx = 0;
    sv.vy = 0;
    sv.vz = -0x1000;
    ApplyMatrix(mtx, &sv, &dir);
    arg0->f44 = dir.vx;
    arg0->f46 = dir.vy;
    arg0->f48 = dir.vz;
    dir.vy = 0x200;
    dir.vz = 0x200;
    dir.vx = 0x200;
    ScaleMatrix(mtx, &dir);
    arg0->f4C = 0;
    arg0->f4E = 0;
    arg0->f50 = 0;
    arg0->f7C = 0;
    arg0->pos.x = *(u16 *)((u8 *)arg0 + 0x1E); /* PS1-layout: the upper half of the 16.16 x */
    *(u16 *)((u8 *)arg0 + 0xAC) = arg0->pos.x; /* PS1-layout: fAC is a signed byte, the copy is a halfword */
    arg0->pos.y = *(u16 *)((u8 *)arg0 + 0x22); /* PS1-layout */
    arg0->fAE = arg0->pos.y;
    arg0->pos.z = *(u16 *)((u8 *)arg0 + 0x26); /* PS1-layout */
    arg0->fB0 = arg0->pos.z;
    ((StgMove *)arg0)->fix2 = ((StgMove *)arg0)->fix;
    ((StgMove *)arg0)->pos2 = ((StgMove *)arg0)->pos;
    *(StgPos *)((u8 *)arg0 + 0xD4) = arg0->pos; /* PS1-layout */
    *(StgPos *)((u8 *)arg0 + 0xDC) = *(StgPos *)((u8 *)arg0 + 0xD4); /* PS1-layout */
    *(StgPos *)((u8 *)arg0 + 0xE4) = *(StgPos *)((u8 *)arg0 + 0xDC); /* PS1-layout */
    *(StgPos *)((u8 *)arg0 + 0xEC) = *(StgPos *)((u8 *)arg0 + 0xE4); /* PS1-layout */
    arg0->fB4 = 0x808080;
    func_8002F9C4((u8 *)arg0, 0);
    if (arg0->f03 >= 0x80 && (*(u32 *)((u8 *)arg0 + 0xBC) /* PS1-layout */ | (u32)arg0->fC0) == 0) {
        Nearobj_mask_clear(arg0->f0D);
        arg0->f03 = 0;
    }
    arg0->f0B = func_80037634(D_800B51B0, 8);
    arg0->f08 = arg0->f08 + 1;
    func_800D8E38(arg0);
    func_8001A050(0x12D, &arg0->pos);
}

void func_800D8F0C(ShlSrc *arg0);
void func_800D8F98(StgRec *arg0);
extern s8 D_800B56E6;
extern u16 D_800D90D8[];

/* Per frame. When func_80037694(rec, 0x20) is nonzero or f7C is nonzero: func_80031930(rec),
 * Nearobj_mask_clear(f0D) if f03 >= 0x80, then func_800D8F0C(rec) (no return; execution
 * continues). Then fix2/pos2 = fix/pos and the history slots at +0xD4..+0xEC shift by one (each
 * copied from the one before it, +0xD4 = pos). If f0B (post-decrement) was nonzero: when f03 >=
 * 0x80, with the word at +0xBC or fC0 nonzero it takes the vector (fBC, fBE, fC0) - pos (all three
 * shifted right by 2 when any component is outside -0x687E..0x687E), normalises it (VectorNormalS)
 * and blends it into the vector at +0x44 with func_80033F04(&out, &dir, +0x44, 0x424, 0x0F746EA4);
 * with both zero it calls Nearobj_mask_clear(f0D) and sets f03 = 0. Then f1C, f20, f24 += f44,
 * f46, f48 * D_800D90D8[D_800B56E6] * 0x10; pos.x, y, z and the halfwords at +0xAC, +0xAE, +0xB0 =
 * the upper halves of the 16.16 coordinates at +0x1E, +0x22, +0x26. Otherwise (f0B was 0):
 * func_80031930(rec), Nearobj_mask_clear(f0D) if f03 >= 0x80, and returns. When not returned:
 * func_800D8E38(rec); func_800D8F98(rec). */
void func_800D8AE0(StgRec *arg0) {
    VECTOR v;
    SVECTOR dir;
    SVECTOR out;
    u8 *e;
    s32 t;
    u16 x, y, z; /* each loaded halfword is held for both of its stores: re-reading pos.x costs an extra load */

    if (func_80037694((u8 *)arg0, 0x20) != 0 || arg0->f7C != 0) {
        func_80031930((u8 *)arg0);
        if (arg0->f03 >= 0x80) {
            Nearobj_mask_clear(arg0->f0D);
        }
        func_800D8F0C((ShlSrc *)arg0);
    }
    ((StgMove *)arg0)->fix2 = ((StgMove *)arg0)->fix;
    ((StgMove *)arg0)->pos2 = ((StgMove *)arg0)->pos;
    /* each slot is copied from the one before it */
    *(StgPos *)((u8 *)arg0 + 0xEC) = *(StgPos *)((u8 *)arg0 + 0xE4); /* PS1-layout */
    *(StgPos *)((u8 *)arg0 + 0xE4) = *(StgPos *)((u8 *)arg0 + 0xDC); /* PS1-layout */
    *(StgPos *)((u8 *)arg0 + 0xDC) = *(StgPos *)((u8 *)arg0 + 0xD4); /* PS1-layout */
    *(StgPos *)((u8 *)arg0 + 0xD4) = arg0->pos; /* PS1-layout */
    e = (u8 *)arg0 + 0x88; /* PS1-layout */
    if (arg0->f0B-- != 0) {
        if (arg0->f03 >= 0x80) {
            if ((*(u32 *)((u8 *)arg0 + 0xBC) /* PS1-layout */ | (u32)arg0->fC0) != 0) {
                v.vx = arg0->fBC - arg0->pos.x;
                v.vy = arg0->fBE - arg0->pos.y;
                v.vz = (s16)arg0->fC0 - arg0->pos.z;
                if ((u32)(v.vx + 0x687E) > 0xD0FC || (u32)(v.vy + 0x687E) > 0xD0FC || (u32)(v.vz + 0x687E) > 0xD0FC) {
                    v.vx = v.vx >> 2;
                    v.vy = v.vy >> 2;
                    v.vz = v.vz >> 2;
                }
                VectorNormalS(&v, &dir);
                PS1_RESIDUE(dir.pad); /* VectorNormalS leaves the halfword after the three coordinates alone: stack residue on the PS1, which func_80033F04 copies on; zero on the host */
                func_80033F04(&out, &dir, (SVECTOR *)((u8 *)arg0 + 0x44) /* PS1-layout */, 0x424, 0x0F746EA4);
                *(SVECTOR *)((u8 *)arg0 + 0x44) = out; /* PS1-layout */
            } else {
                Nearobj_mask_clear(arg0->f0D);
                arg0->f03 = 0;
            }
        }
        t = D_800D90D8[D_800B56E6];
        arg0->f1C = arg0->f1C + arg0->f44 * t * 0x10;
        x = *(u16 *)((u8 *)arg0 + 0x1E); /* PS1-layout: the upper half of the 16.16 x */
        arg0->f20 = arg0->f20 + arg0->f46 * t * 0x10;
        arg0->pos.x = x;
        arg0->f24 = arg0->f24 + arg0->f48 * t * 0x10;
        *(u16 *)(e + 0x24) = x; /* PS1-layout */
        y = *(u16 *)((u8 *)arg0 + 0x22); /* PS1-layout */
        arg0->pos.y = y;
        *(u16 *)(e + 0x26) = y; /* PS1-layout */
        z = *(u16 *)((u8 *)arg0 + 0x26); /* PS1-layout */
        arg0->pos.z = z;
        *(u16 *)(e + 0x28) = z; /* PS1-layout */
    } else {
        func_80031930((u8 *)arg0);
        if (arg0->f03 >= 0x80) {
            Nearobj_mask_clear(arg0->f0D);
        }
        return;
    }
    func_800D8E38(arg0);
    func_800D8F98(arg0);
}

/* Registers the record in the near-object table (func_8003430C): the first position is the record's +0x14, the second a stack copy of the
 * three halfwords at +0x2C, both with extent 0x30; the flag is 0x6000 when the signed byte +0xC is not 0 and 0x4000 when it is; the other
 * arguments are 0x200, the byte +1, the area +0xC4, the player's table value (func_800375D4, slot 8) | 0x88000000, 0 and 0x80. */
void func_800D8E38(StgRec *arg0) {
    s16 pos[4]; /* func_8003430C copies 8 bytes from its third argument: the fourth halfword is never written (stack residue on the PS1) */
    s32 t;

    PS1_RESIDUE(pos[3]);
    t = func_800375D4(D_800B51B0, 8);
    pos[0] = *(u16 *)((u8 *)arg0 + 0x2C); /* PS1-layout: the copy of the position at +0x2C */
    pos[1] = *(u16 *)((u8 *)arg0 + 0x2E); /* PS1-layout */
    pos[2] = *(u16 *)((u8 *)arg0 + 0x30); /* PS1-layout */
    if (arg0->f0C != 0) { /* matching: the large func_8003430C call is written in both arms (one call with a local `s32 flag`, assigned from `arg0->f0C` just before it, changes 21 listing lines and shrinks the function from 212 to 180 bytes) */
        func_8003430C((u8 *)arg0 + 0x14 /* PS1-layout */, 0x30, (u8 *)pos, 0x30, 0x200, 0x6000, arg0->f01, (u8 *)arg0 + 0xC4 /* PS1-layout */, t | 0x88000000, 0, 0x80);
    } else {
        func_8003430C((u8 *)arg0 + 0x14 /* PS1-layout */, 0x30, (u8 *)pos, 0x30, 0x200, 0x4000, arg0->f01, (u8 *)arg0 + 0xC4 /* PS1-layout */, t | 0x88000000, 0, 0x80);
    }
}

/* Spawns an effect record (kind 5, f2 0x80, f3 2, f0E 1) when the allocator has a free one: f0D from the table D_800D90F0 at the byte
 * D_800B56E4, the position from the caller's halfwords 0x14, 0x16 and 0x18. */
void func_800D8F0C(ShlSrc *arg0) {
    StgFx *temp_v0;
    u8 temp_v1;

    temp_v0 = (StgFx *)func_80031618();
    if (temp_v0 != NULL) {
        temp_v0->kind = 5;
        temp_v0->f2 = 0x80;
        temp_v0->f3 = 2;
        temp_v1 = D_800D90F0[D_800B56E4];
        temp_v0->f0E = 1;
        temp_v0->f0D = temp_v1;
        temp_v0->f38.x = arg0->h14;
        temp_v0->f38.y = arg0->h16;
        temp_v0->f38.z = arg0->h18;
    }
}

/* A 0x20-byte slot of the line buffer func_8002D4B8 hands out: a shaded 3D line (LINE_G2 code 0x52) from one position to the next, the two z
 * values packed in one word and a texture-page word (PS1-layout, 0x20 bytes). */
typedef struct {
    u32 xy0;        /* 0x00, the x and y halfwords of the first position */
    u32 rgb0;       /* 0x04, colour | code 0x52 */
    u32 xy1;        /* 0x08 */
    u32 rgb1;       /* 0x0C */
    u32 z;          /* 0x10, (z0 << 16) | z1 */
    u32 f14;        /* 0x14 */
    u32 tpage;      /* 0x18, 0xE1000020 */
    u32 f1C;        /* 0x1C */
} ShlTrailLine;
PS1_LAYOUT(ShlTrailLine, 0x20);

u32 *func_8002D4B8(void);
extern u32 D_800D90F8[5]; /* the trail colours, brightest first */

/* Draws the record's trail as four shaded 3D lines: from the position +0x14 to the first saved position (+0xD4), then between the
 * saved positions +0xD4, +0xDC, +0xE4 and +0xEC, each line coloured from the pair of table entries that fades along the trail. */
void func_800D8F98(StgRec *arg0) {
    ShlTrailLine *line;
    u8 *seg;
    s32 i;

    line = (ShlTrailLine *)func_8002D4B8();
    if (line != NULL) {
        line->xy0 = *(u32 *)&arg0->pos;
        line->rgb0 = D_800D90F8[1] | 0x52000000;
        line->xy1 = *(u32 *)((u8 *)arg0 + 0xD4); /* PS1-layout: the x and y of the first saved position */
        line->rgb1 = D_800D90F8[0];
        line->z = ((u32)(s32)arg0->pos.z << 16) | *(u16 *)((u8 *)arg0 + 0xD8); /* PS1-layout */
        line->tpage = 0xE1000020; /* stored after z: written before it, the constant's store moves ahead of z's loads and takes another register (13 lines per block) */
    }
    for (i = 0; i < 3; i++) {
        line = (ShlTrailLine *)func_8002D4B8();
        if (line != NULL) {
            seg = (u8 *)arg0 + i * 8; /* PS1-layout: segment i runs between the saved positions at +0xD4 + i * 8 and the next one */
            line->xy0 = *(u32 *)(seg + 0xD4); /* PS1-layout */
            line->rgb0 = D_800D90F8[i + 2] | 0x52000000;
            line->xy1 = *(u32 *)(seg + 0xDC); /* PS1-layout */
            line->rgb1 = D_800D90F8[i + 1];
            line->z = ((u32)*(s16 *)(seg + 0xD8) << 16) | *(u16 *)(seg + 0xE0); /* PS1-layout */
            line->tpage = 0xE1000020; /* stored after z, as above */
        }
    }
}
