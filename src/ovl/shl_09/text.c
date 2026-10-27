#include "common.h"
#include "ps1ptr.h"
#include "ovl/shlrec.h"
#include "ovl/stgrec.h"
#include "psyq/libgte.h"
#include "actorhelpers.h"
#include "nearobj.h"
#include "plwork.h"

extern u32 D_800D9730[];
u8 *func_80031598(void);

/* The effect dispatcher: clears bit 7 of the record's byte +3 and calls the handler the table D_800D9730 gives for the rest. */
void func_800D8804(StgFx *arg0) {
    u8 temp_v0;

    temp_v0 = arg0->f3 & 0x7F;
    arg0->f3 = temp_v0;
    PS1_FN(StgFxFn, D_800D9730[temp_v0])(arg0);
}

extern u32 D_800D973C[];

/* Runs the state handler of a stage record: calls the function that the table D_800D973C holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void func_800D8848(StgFx *hdr) {
    StgRec *obj = (StgRec *)hdr;
    PS1_FN(StgFn, D_800D973C[obj->f08])(obj);
}

void func_800D9570(StgRec *arg0);
s32 func_8001A050(s32 arg0, StgPos *arg1);
void func_8002F9C4(u8 *arg0, u8 *arg1);
void func_800D8F50(StgRec *);
void func_800D9398(StgRec *arg0);
void func_800D9608(s16 *arg0, s32 arg1);
extern u8 D_800D96F8[];
extern u8 D_800B5578[];

/* Sets the word f78 to the address of D_800D96F8, clears the words at +0xBC, fC0, fC4 and +0xC8, ORs 6 into f00 and 0x20 into f06,
 * calls Nearobj_mask_clear(f0D) and func_800D9570, copies fix to fix2 and pos to pos2, sets fB4 = 0x02808080, calls func_8002F9C4
 * (record, record + 3), func_800D8F50 and func_8001A050(0x12E, &pos), then sets f0F = 0xD, f0E = 0 and f08 = 1. */
void func_800D8884(StgRec *arg0) {
    arg0->f78 = (s32)PS1_A(D_800D96F8);
    *(u32 *)&arg0->fBC = 0;
    arg0->fC0 = 0;
    arg0->fC4 = 0;
    *(u32 *)((u8 *)arg0 + 0xC8) = 0; /* PS1-layout */
    arg0->f00 |= 6;
    arg0->f06 |= 0x20;
    Nearobj_mask_clear(arg0->f0D);
    func_800D9570(arg0);
    ((StgMove *)arg0)->fix2 = ((StgMove *)arg0)->fix;
    ((StgMove *)arg0)->pos2 = ((StgMove *)arg0)->pos;
    arg0->fB4 = 0x02808080;
    func_8002F9C4((u8 *)arg0, (u8 *)arg0 + 0x3);
    func_800D8F50(arg0);
    func_8001A050(0x12E, &((StgMove *)arg0)->pos);
    arg0->f0F = 0xD;
    arg0->f0E = 0;
    arg0->f08 = 1;
}

void func_800D922C(ShlSrc *);
void func_800D942C(ShlSrc *arg0);
void func_800D947C(ShlSrc *arg0);
extern s8 D_800B56EE;

/* Per frame: subtracts 1 from the byte f0F. At 0 it calls func_80031930(record) and returns. At 9 it calls func_800D942C when the
 * byte D_800B56EE is nonzero, then func_800D947C. Otherwise (and after the 9 case) it copies fix to fix2 and pos to pos2, calls
 * func_800D9570 and func_800D8F50, and calls func_800D922C when f0F is 8, 9 or 10. */
void func_800D896C(StgRec *arg0) {
    s8 temp_v0;

    temp_v0 = arg0->f0F - 1;
    arg0->f0F = temp_v0;
    if (temp_v0 == 0) {
        func_80031930((u8 *)arg0);
        return;
    }
    if (temp_v0 == 9) {
        if (D_800B56EE != 0) {
            func_800D942C((ShlSrc *)arg0);
        }
        func_800D947C((ShlSrc *)arg0);
    }
    ((StgMove *)arg0)->fix2 = ((StgMove *)arg0)->fix;
    ((StgMove *)arg0)->pos2 = ((StgMove *)arg0)->pos;
    func_800D9570(arg0);
    func_800D8F50(arg0);
    if ((u32)(arg0->f0F - 8) < 3U) {
        func_800D922C((ShlSrc *)arg0);
    }
}

extern u32 D_800D9744[];

/* Runs the state handler of a stage record: calls the function that the table D_800D9744 holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void func_800D8A5C(StgFx *hdr) {
    StgRec *obj = (StgRec *)hdr;
    PS1_FN(StgFn, D_800D9744[obj->f08])(obj);
}

/* Spawns the record: the handler table D_800D96F8, the child words +0xC4/+0xC8 cleared, flags 6 and 0x20; its rotation (+0x54) is the facing of
 * func_80039B80, the player's rot.y and 0x680, turned into the matrix +0x8C (scale 0x200); the heading step (+0x44) is func_800D9608 with length 0x32;
 * the position +0x14 comes from D_800B5578 and is copied to +0xAC, +0x1C (as 16.16), +0x34 and +0x2C; the mode word +0xB4; then the model
 * (func_8002F9C4), the near-object entry (func_800D9398), counter +0xE = 4, state 1 and the timer +0xF = the player's table value (slot 9) / 50. */
void func_800D8A98(StgRec *arg0) {
    SVECTOR sv;
    VECTOR v;
    s32 facing;
    u32 player_rot_y;
    s32 t;

    PS1_RESIDUE(sv.pad);
    PS1_RESIDUE(v.pad);
    arg0->f78 = (s32)PS1_A(D_800D96F8);
    arg0->fC4 = 0;
    *(u32 *)((u8 *)arg0 + 0xC8) = 0; /* PS1-layout */
    arg0->f00 |= 6;
    arg0->f06 |= 0x20;
    facing = func_80039B80();
    arg0->f54 = facing;
    /* matching: the halfword through an address formed from the symbol; a plain `pl->rot.y` reads it from the constant address and the call
     * to func_80037634 below then loads the record address again instead of deriving it from the one kept in a register */
    player_rot_y = *(u16 *)&((PL_WORK *)D_800B51B0)->rot.y;
    sv.vx = facing;
    arg0->f56 = player_rot_y;
    sv.vy = player_rot_y;
    arg0->f58 = 0x680;
    sv.vz = 0x680;
    RotMatrixYXZ(&sv, (MATRIX *)((u8 *)arg0 + 0x8C)); /* PS1-layout */
    v.vz = 0x200; /* stored z, y, x: the original's store order */
    v.vy = 0x200;
    v.vx = 0x200;
    ScaleMatrix((MATRIX *)((u8 *)arg0 + 0x8C) /* PS1-layout */, &v);
    func_800D9608((s16 *)((u8 *)arg0 + 0x44) /* PS1-layout */, 0x32);
    /* the copy through the field's address and cast, as the original: the direct `->f3C8` copy changes four lines and grows the function from 460 to 464 bytes */
    ((StgMove *)arg0)->pos = *(StgPos *)&((PL_WORK *)D_800B51B0)->f3C8;
    *(StgPos *)((u8 *)arg0 + 0xAC) = ((StgMove *)arg0)->pos; /* PS1-layout */
    ((StgMove *)arg0)->fix.x = (s32)((u32)((StgMove *)arg0)->pos.x << 16);
    ((StgMove *)arg0)->fix.y = (s32)((u32)((StgMove *)arg0)->pos.y << 16);
    ((StgMove *)arg0)->fix.z = (s32)((u32)((StgMove *)arg0)->pos.z << 16);
    ((StgMove *)arg0)->fix2 = ((StgMove *)arg0)->fix;
    ((StgMove *)arg0)->pos2 = ((StgMove *)arg0)->pos;
    arg0->fB4 = 0x02808080;
    func_8002F9C4((u8 *)arg0, (u8 *)arg0 + 0x3); /* PS1-layout */
    func_800D9398(arg0);
    arg0->f0E = 4;
    t = func_80037634(D_800B51B0, 9);
    arg0->f08 = 1;
    arg0->f0F = t / 50;
}


/* The flight step: counts the life byte +0xF down; at 0, or when the hit test (func_80037694) hits, the state byte +8 goes to 2. Otherwise it keeps the
 * previous fix and position (fix2, pos2), moves fix by the 16.16 velocity +0x44..+0x48 (each halfword << 8), copies the upper halves of fix into pos and
 * into the halfwords +0xAC..+0xB0, and registers the record in the near-object table (func_800D9398). */
void func_800D8C64(StgRec *arg0) {
    s8 left; /* matching: the counter copy tested as a signed byte (sll 24 before the branch); an s32 changes 5 lines and shrinks the function from 260 to 256 bytes */
    u32 x;
    u32 y;
    u32 z;

    left = arg0->f0F - 1;
    arg0->f0F = left;
    if (left == 0) { /* matching: the two early exits are written apart (cc1 merges the tails; one `||` reuses a0 for the hit test's argument and changes 7 lines) */
        arg0->f08 = 2;
        return;
    }
    if (func_80037694((u8 *)arg0, 0) != 0) {
        arg0->f08 = 2;
        return;
    }
    ((StgMove *)arg0)->fix2 = ((StgMove *)arg0)->fix;
    ((StgMove *)arg0)->pos2 = ((StgMove *)arg0)->pos;
    ((StgMove *)arg0)->fix.x += (u32)(s32)arg0->f44 << 8;
    ((StgMove *)arg0)->fix.y += (u32)(s32)arg0->f46 << 8;
    ((StgMove *)arg0)->fix.z += (u32)(s32)arg0->f48 << 8;
    x = *(u16 *)((u8 *)arg0 + 0x1E); /* PS1-layout: the upper halves of the 16.16 words */
    y = *(u16 *)((u8 *)arg0 + 0x22); /* PS1-layout */
    z = *(u16 *)((u8 *)arg0 + 0x26); /* PS1-layout */
    ((StgMove *)arg0)->pos.x = x;
    *(u16 *)((u8 *)arg0 + 0xAC) = x; /* PS1-layout */
    ((StgMove *)arg0)->pos.y = y;
    *(u16 *)((u8 *)arg0 + 0xAE) = y; /* PS1-layout */
    ((StgMove *)arg0)->pos.z = z;
    *(u16 *)((u8 *)arg0 + 0xB0) = z; /* PS1-layout */
    func_800D9398(arg0);
}

/* Builds the record's matrix (+0x8C) from its rotation (+0x54) scaled by 0x200, 0x200 and 0x100 + 16 * the signed counter +0xE, stores the counter
 * as a gray level (32 * it in each of the three colour bytes, code byte 0x02) in the word +0xB4, then counts it down and frees the record
 * (func_80031930) when it reaches 0. */
void func_800D8D68(StgRec *arg0) {
    SVECTOR sv;
    VECTOR scale;
    MATRIX *mtx;
    s32 gray;
    s8 left; /* matching: the counter copy tested as a signed byte (sll 24 before the branch); an s32 changes 3 lines and shrinks the function from 196 to 188 bytes */

    gray = (u32)(s8)arg0->f0E << 5;
    mtx = (MATRIX *)((u8 *)arg0 + 0x8C); /* PS1-layout */
    arg0->fB4 = 0x02000000 | ((u32)gray << 16) | ((u32)gray << 8) | gray;
    sv.vx = ((StgMove *)arg0)->rot.x;
    sv.vy = ((StgMove *)arg0)->rot.y;
    sv.vz = ((StgMove *)arg0)->rot.z;
    RotMatrixYXZ(&sv, mtx);
    scale.vy = 0x200;
    scale.vx = 0x200;
    scale.vz = ((s8)arg0->f0E * 0x10) + 0x100;
    ScaleMatrix(mtx, &scale);
    left = arg0->f0E - 1;
    arg0->f0E = left;
    if (left == 0) {
        func_80031930((u8 *)arg0);
    }
}

extern u32 D_800D9750[];

/* Runs the state handler of a stage record: calls the function that the table D_800D9750 holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void func_800D8E2C(StgFx *hdr) {
    StgRec *obj = (StgRec *)hdr;
    PS1_FN(StgFn, D_800D9750[obj->f08])(obj);
}

extern u8 D_800D9724[];
extern u8 D_800D9725[];

/* Starts the object: byte 8 = 1, counter 0xD = 0, two color/shape words, the shape bytes +0x96/+0x97 from the pair table at D_800D9724. */
void func_800D8E68(StgRec *arg0) {
    arg0->f08 = 1;
    arg0->f0D = 0;
    arg0->f88 = 0x3D48002C;
    arg0->f8C = 0x2E808080;
    arg0->f00 = arg0->f00 | 0x22;
    *((u8 *)arg0 + 0x96) = D_800D9724[arg0->f0D * 2]; /* PS1-layout */
    *((u8 *)arg0 + 0x97) = D_800D9725[arg0->f0D * 2]; /* PS1-layout */
    *(u16 *)((u8 *)arg0 + 0x98) = 0x60; /* PS1-layout */
    *(u16 *)((u8 *)arg0 + 0x9A) = 0xB; /* PS1-layout */
}

/* Steps the counter 0xD and loads the shape bytes +0x96/+0x97 from the pair table at D_800D9724; from the 6th step on it calls func_80031930. */
void func_800D8EDC(StgRec *arg0) {
    u8 n; /* matching: a narrow unsigned copy, indexed through (s8) below; an s32 n changes a listing line */

    n = arg0->f0D + 1;
    arg0->f0D = n;
    *((u8 *)arg0 + 0x96) = D_800D9724[(s8)n * 2]; /* PS1-layout */
    *((u8 *)arg0 + 0x97) = D_800D9725[arg0->f0D * 2]; /* PS1-layout */
    if (arg0->f0D >= 6) {
        func_80031930((u8 *)arg0);
    }
}

extern s32 D_800D9758[8];
extern s32 D_800D9778[8];

/* A row of the scale table D_800D9798: the matrix scale (minus 0x1000) of the y column and of the x and z columns, by the player's byte +0x53C. */
typedef struct {
    s32 y;
    s32 xz;
} ShlScaleRow;
PS1_LAYOUT(ShlScaleRow, 8);
extern ShlScaleRow D_800D9798[8];

/* Builds the record's matrix +0x8C: the identity scaled by 0x1000, times the player's matrix (Player_work +0x248); the vector (0, 0x1000, 0) turned by it,
 * times 0x50 / 16, then (as 8.8) times D_800D9758[sel] and added to the base position D_800B5578 as 16.16, gives the near-object position (its upper
 * halves); the matrix is then scaled by the row D_800D9798[sel] + 0x1000, and the record is registered in the near-object table (func_8003430C) with
 * that position and its own (+0x14), the radius D_800D9778[sel], the flag 0x4000 and the player's table value (slot 9) | 0x28000000; the words
 * +0xBC/+0xC0 are cleared. sel is the player's signed byte +0x53C. */
void func_800D8F50(StgRec *arg0) {
    MATRIX m;
    SVECTOR sv;
    StgPos pos;
    VECTOR v;
    MATRIX *mtx;
    s32 sel;
    s32 t;

    PS1_RESIDUE(sv.pad);
    PS1_RESIDUE(v.pad);
    /* matching: the byte through an address formed from the symbol (a plain `pl->` field read would use the constant address and make the call
     * below load the record address again instead of deriving it from the one in a register) */
    sel = *(s8 *)((u8 *)(PL_WORK *)D_800B51B0 + 0x53C); /* PS1-layout: the player's signed byte +0x53C */
    t = func_800375D4(D_800B51B0, 9);
    m = *(MATRIX *)((u8 *)(PL_WORK *)D_800B51B0 + 0x248); /* PS1-layout: the player's matrix +0x248 */
    pos = ((PL_WORK *)D_800B51B0)->f3C8;
    mtx = (MATRIX *)((u8 *)arg0 + 0x8C); /* PS1-layout */
    /* matching: the identity matrix stored word-wise over the halfword pairs, as the original does; nine ordinary `mtx->m[i][j]` halfword assignments plus the zero padding halfword at +0x12 change 41 lines and grow the function from 732 to 752 bytes */
    *(u32 *)&mtx->m[0][0] = 0x1000;
    *(u32 *)&mtx->m[0][2] = 0;
    *(u32 *)&mtx->m[1][1] = 0x1000;
    *(u32 *)&mtx->m[2][0] = 0;
    *(u32 *)&mtx->m[2][2] = 0x1000;
    mtx->t[0] = 0;
    mtx->t[1] = 0;
    mtx->t[2] = 0;
    v.vz = 0x1000; /* stored z, y, x: the original's store order (x, y, z swaps two stack stores) */
    v.vy = 0x1000;
    v.vx = 0x1000;
    ScaleMatrix(mtx, &v);
    MulMatrix2(&m, mtx);
    sv.vx = 0;
    sv.vy = 0x1000;
    sv.vz = 0;
    ApplyMatrix(mtx, &sv, &v);
    sv.vx = (v.vx * 0x50) >> 4;
    sv.vy = (v.vy * 0x50) >> 4;
    sv.vz = (v.vz * 0x50) >> 4;
    v.vx = (s32)((u32)pos.x << 16) + (s32)((u32)sv.vx << 8) * D_800D9758[sel];
    v.vy = (s32)((u32)pos.y << 16) + (s32)((u32)sv.vy << 8) * D_800D9758[sel];
    v.vz = (s32)((u32)pos.z << 16) + (s32)((u32)sv.vz << 8) * D_800D9758[sel];
    sv.vx = v.vx >> 16;
    sv.vy = v.vy >> 16;
    sv.vz = v.vz >> 16;
    v.vx = D_800D9798[sel].xz + 0x1000;
    v.vz = D_800D9798[sel].xz + 0x1000;
    v.vy = D_800D9798[sel].y + 0x1000;
    ScaleMatrix(mtx, &v);
    func_8003430C((u8 *)&sv, D_800D9778[sel], (u8 *)arg0 + 0x14 /* PS1-layout */, D_800D9778[sel], 0x200, 0x4000, arg0->f01, (u8 *)arg0 + 0xBC /* PS1-layout */, t | 0x28000000, 0, 0x80);
    *(u32 *)((u8 *)arg0 + 0xBC) = 0; /* PS1-layout */
    arg0->fC0 = 0;
}

extern s32 D_800D9704[];
extern s32 D_800D97D8[];

/* Registers the record in the near-object table (func_8003430C) around the player: the player's 16.16 position (PL_WORK fix) lowered by 0x50, plus the
 * facing step of func_800D9608 (length 0x3C) scaled by 2 for the position and by 1 for the copy, both as halfwords; the radius for both comes from
 * D_800D97D8 picked by the signed byte D_800B56EC, the flag is 0x4000 and the range the player's table value (func_800375D4, slot 9) | 0x28000000.
 * Then clears the words +0xC4 and +0xC8. */
void func_800D922C(ShlSrc *arg0) {
    StgRec *r = (StgRec *)arg0;
    s16 step[4];
    StgPos pos;
    StgPos pos2;
    StgPos32 fix;
    s32 range;
    s32 t;
    s32 x, y, z;

    PS1_RESIDUE(pos.w);  /* func_8003430C copies 8 bytes from each position: the fourth halfword is never written (stack residue on the PS1) */
    PS1_RESIDUE(pos2.w);
    /* matching: the copy through the field's address, straight from the symbol; a plain `pl->fix` (or a `PL_WORK *pl` local) makes cc1
     * copy the words 3+1 and reload the record address for the call below instead of deriving it from the field's */
    fix = *(StgPos32 *)&((PL_WORK *)D_800B51B0)->fix;
    fix.y += -0x500000;
    range = D_800D97D8[*(s8 *)((u8 *)(PL_WORK *)D_800B51B0 + 0x53C)]; /* PS1-layout: the player's signed byte +0x53C */
    t = func_800375D4(D_800B51B0, 9);
    func_800D9608(step, 0x3C);
    x = fix.x;
    y = fix.y;
    z = fix.z;
    pos.x = (x + (s32)((u32)step[0] << 9)) >> 16;
    pos.y = (y + (s32)((u32)step[1] << 9)) >> 16;
    pos.z = (z + (s32)((u32)step[2] << 9)) >> 16;
    pos2.x = (x + (s32)((u32)step[0] << 8)) >> 16;
    pos2.y = (y + (s32)((u32)step[1] << 8)) >> 16;
    pos2.z = (z + (s32)((u32)step[2] << 8)) >> 16;
    func_8003430C((u8 *)&pos, range, (u8 *)&pos2, range, 0x200, 0x4000, r->f01, (u8 *)r + 0xC4 /* PS1-layout */, t | 0x28000000, 0, 0x80);
    r->fC4 = 0;
    *(s32 *)((u8 *)r + 0xC8) = 0; /* PS1-layout */
}


/* Registers the record in the near-object table (func_8003430C): its position +0x14 with radius 8, its copy +0x2C with radius 0x5C, the flag 0x4000,
 * and the range from D_800D9704 picked by the signed byte D_800B56EC; then clears the words +0xC4 and +0xC8. */
void func_800D9398(StgRec *arg0) {
    s32 sel = *((u8 *)(PL_WORK *)D_800B51B0 + 0x53C); /* PS1-layout; the table index: the signed byte read unsigned and sign-extended at the index (lbu, sll 24, sra 22) */

    func_8003430C((u8 *)arg0 + 0x14 /* PS1-layout */, 8, (u8 *)arg0 + 0x2C /* PS1-layout */, 0x5C, 0x200, 0x4000, arg0->f01, (u8 *)arg0 + 0xC4 /* PS1-layout */, D_800D9704[(s8)sel] | 0x08000000, 0, 0x80);
    arg0->fC4 = 0;
    *(s32 *)((u8 *)arg0 + 0xC8) = 0; /* PS1-layout */
}

/* Spawns an effect record (kind 1, f3 1) when the allocator has a free one: f2 from the caller's byte 2, f0C from its byte 1. */
void func_800D942C(ShlSrc *arg0) {
    StgFx *temp_v0;
    u8 temp_v1;

    temp_v0 = (StgFx *)func_80031598();
    if (temp_v0 != NULL) {
        temp_v0->kind = 1;
        temp_v1 = arg0->b2;
        temp_v0->f3 = 1;
        temp_v0->f2 = temp_v1;
        temp_v0->f0C = arg0->b1;
    }
}

typedef struct {
    u8 b[8];
} ShlVecRaw;

extern ShlVecRaw D_800B5558;

/* Copies 8 bytes from D_800B5558, calls func_800D9608(out, 0x64) and adds each of its 3 results << 8 to the matching source
 * halfword << 16. If func_80031598 returns a record: sets its kind = 1, f3 = 2, f2 = b2 and f0C = b1 of the caller's record, and
 * stores the upper halfword of each of the 3 sums at +0x90, +0x92 and +0x94. */
void func_800D947C(ShlSrc *arg0) {
    s16 out[3];
    union {
        ShlVecRaw raw;
        s16 h[4];
    } src;
    union {
        s32 w[3];
        s16 h[6];
    } acc;
    StgFx *temp_v0;
    u8 b2;
    s32 hw;

    src.raw = D_800B5558;
    func_800D9608(out, 0x64);
    acc.w[0] = (s32)(((u32)src.h[0] << 0x10) + ((u32)out[0] << 8));
    acc.w[1] = (s32)(((u32)src.h[1] << 0x10) + ((u32)out[1] << 8));
    acc.w[2] = (s32)(((u32)src.h[2] << 0x10) + ((u32)out[2] << 8));
    temp_v0 = (StgFx *)func_80031598();
    if (temp_v0 != NULL) {
        temp_v0->kind = 1;
        b2 = arg0->b2;
        temp_v0->f3 = 2;
        temp_v0->f2 = b2;
        temp_v0->f0C = arg0->b1;
        hw = acc.h[1];
        *(s16 *)((u8 *)temp_v0 + 0x90) = hw; /* PS1-layout */
        hw = acc.h[3];
        *(s16 *)((u8 *)temp_v0 + 0x92) = hw; /* PS1-layout */
        hw = acc.h[5];
        *(s16 *)((u8 *)temp_v0 + 0x94) = hw; /* PS1-layout */
    }
}


/* Reads the 3-coordinate position at D_800B5578: sets fix to each coordinate << 16, pos to the coordinates, and stores the same
 * three halfwords at +0xAC, +0xAE and +0xB0. */
void func_800D9570(StgRec *arg0) {
    StgPos p;
    u16 h;

    p = *(StgPos *)D_800B5578;
    ((StgMove *)arg0)->fix.x = (s32)((u32)p.x << 0x10);
    ((StgMove *)arg0)->fix.y = (s32)((u32)p.y << 0x10);
    ((StgMove *)arg0)->fix.z = (s32)((u32)p.z << 0x10);
    h = p.x;
    ((StgMove *)arg0)->pos.x = h;
    *(u16 *)((u8 *)arg0 + 0xAC) = h; /* PS1-layout */
    h = p.y;
    ((StgMove *)arg0)->pos.y = h;
    *(u16 *)((u8 *)arg0 + 0xAE) = h; /* PS1-layout */
    h = p.z;
    ((StgMove *)arg0)->pos.z = h;
    *(u16 *)((u8 *)arg0 + 0xB0) = h; /* PS1-layout */
}

extern s16 D_800B5206[];

/* Builds a rotation (x = func_80039B80(), y = D_800B5206[0], z = 0) with RotMatrixYXZ, scales it by 0x1000 on each axis, applies
 * it to the vector (0, 0, -0x1000) and stores (component * arg1) >> 4 for x, y and z in arg0[0..2]. */
void func_800D9608(s16 *arg0, s32 arg1) {
    MATRIX m;
    SVECTOR sv;
    VECTOR v;

    sv.vx = func_80039B80();
    sv.vz = 0;
    sv.vy = D_800B5206[0];
    RotMatrixYXZ(&sv, &m);
    v.vz = 0x1000;
    v.vy = 0x1000;
    v.vx = 0x1000;
    ScaleMatrix(&m, &v);
    sv.vx = 0;
    sv.vy = 0;
    sv.vz = -0x1000;
    ApplyMatrix(&m, &sv, &v);
    arg0[0] = (s32) (v.vx * arg1) >> 4;
    arg0[1] = (s32) (v.vy * arg1) >> 4;
    arg0[2] = (s32) (v.vz * arg1) >> 4;
}
