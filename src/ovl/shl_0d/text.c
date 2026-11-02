#include "common.h"
#include "ps1ptr.h"
#include "ovl/stgrec.h"
#include "psyq/libgte.h"
#include "psyq/libgpu.h"
#include "actorhelpers.h"
#include "memmap.h"
#include "plwork.h"

extern u16 D_800B52CC;
extern u16 D_800B52EC;
s32 func_8004324C(s8 *arg0);

extern u32 D_800D92B4[];

/* Runs the state handler of a stage record: calls the function that the table D_800D92B4 holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void func_800D8804(StgRec *obj) {
    PS1_FN(StgFn, D_800D92B4[obj->f08])(obj);
}

s32 func_8001A050(s32 arg0, StgPos *arg1);
s32 func_800D8A6C(StgRec *arg0);
void func_800D8AB8(StgRec *arg0);
void func_800D8D08(StgRec *arg0);
s32 func_800D9010(StgRec *arg0);
s32 func_800D91FC(StgRec *arg0);
void func_8002F9C4(u8 *rec, u8 *arg1);
extern u8 D_800D9258[8];
extern u8 D_800D9260[8];
extern s32 D_800D9268[8];
extern s32 D_800D9288[8];
extern u8 D_800D92A8[12];

/* Init: Nearobj_mask_clear(f0D), then f08 = 1 and f09, state, f0B, f0C, f0D, f0E, f0F = 0, f00 |= 6, f06 |= 0x20. With
 * idx = byte 2 of the player's row 0xD: byte +0xBD = 8, +0xBE = D_800D9260[idx], +0xBF = D_800D9258[idx],
 * fC0 = D_800D9268[idx], fC4 = func_800375D4(D_800B51B0, 0xD), word +0xC8 = D_800D9288[idx]. Then func_800D8AB8(rec),
 * fB4 = 0x02808080, func_8002F9C4(rec, 0), clears the 16 words from +0xCC, f78 = D_800D92A8, func_800D8D08(rec) and
 * func_8001A050(0x136, &pos). */
void func_800D8840(StgRec *arg0) {
    u8 idx; /* narrow, as the original (lbu then andi 0xFF): a u32/s32 index changes 12 lines and shrinks the function from 328 to 324 bytes */
    u8 i; /* narrow loop count, as the original (andi 0xFF, sltiu 0x10): a u32 changes 13 lines and shrinks the function from 328 to 316 bytes */

    Nearobj_mask_clear(arg0->f0D);
    arg0->f08 = 1;
    arg0->f09 = 0;
    arg0->state = 0;
    arg0->f0B = 0;
    arg0->f0C = 0;
    arg0->f0D = 0;
    arg0->f0E = 0;
    arg0->f0F = 0;
    arg0->f00 |= 6;
    arg0->f06 |= 0x20;
    /* Byte 2 of the player's slot-0xD row: the per-slot rows of Player_work, 32 of 8 bytes from +0x4F4 to the record's end (actorhelpers.h, Player_row_offset).
     * The two-level view on the symbol itself is kept for the match: the original forms this byte's address in a register and derives the record's
     * address for func_800375D4 from it (addiu -0x55E); a `(u8 *)pl + 0x55E` read or a call with `(u8 *)pl` folds both into direct symbol references (8 lines off). */
    idx = (*(u8 (*)[32][8])((u8 *)(PL_WORK *)D_800B51B0 + 0x4F4))[0xD][2]; /* PS1-layout */
    *((u8 *)arg0 + 0xBD) = 8; /* PS1-layout */
    *((u8 *)arg0 + 0xBE) = D_800D9260[idx]; /* PS1-layout */
    *((u8 *)arg0 + 0xBF) = D_800D9258[idx]; /* PS1-layout */
    arg0->fC0 = D_800D9268[idx];
    arg0->fC4 = func_800375D4(D_800B51B0, 0xD);
    *(s32 *)((u8 *)arg0 + 0xC8) = D_800D9288[idx]; /* PS1-layout */
    func_800D8AB8(arg0);
    arg0->fB4 = 0x02808080;
    func_8002F9C4((u8 *)arg0, 0);
    for (i = 0; i < 16; i++) {
        *(s32 *)((u8 *)arg0 + 0xCC + i * 4) = 0; /* PS1-layout */
    }
    arg0->f78 = PS1_A(D_800D92A8);
    func_800D8D08(arg0);
    func_8001A050(0x136, &arg0->pos);
}


/* Per-frame step: sets the byte at +0xBD to n + 8 when n < 0x40, else to 0x40. When func_800D8A6C returns nonzero (low byte) it plays sound
 * 0x137 at pos and releases the record (func_80031930). Otherwise it replaces the byte +0xBD with a nonzero func_800D9010 result, stores
 * 0x02808080 in fB4 when func_800D91FC is nonzero, and tests the halfword at PL_WORK+0x562: when it is 0 it plays sound 0x137 and releases
 * the record; else it decrements it (unless it is 0x7FFF) and calls func_800D8AB8 and func_800D8D08. */
#ifdef NON_MATCHING
/* Per-frame step of a lit effect: the level byte +0xBD grows by 8 up to 0x40, and func_800D8A6C (nonzero low byte) ends the effect at once with
 * sound 0x137. Otherwise func_800D9010 may replace the level, func_800D91FC lights the colour +0xB4 (0x02808080), and the player's timer +0x562
 * decides: at 0 the record is freed with sound 0x137, else it is counted down (unless 0x7FFF) and the record is redrawn (func_800D8AB8) and stepped
 * (func_800D8D08). */
/* FUNCTIONAL: the former matching form held a record pointer across a call only
 * for register allocation (D7); direct accesses differ by 19 lines and 16 bytes.
 * The PC body now has an assembly-derived test; the PS1 build retains assembly. */
void func_800D8988(StgRec *rec) {
    s16 *timer;
    u32 level;
    s32 new_level;

    level = *((u8 *)rec + 0xBD); /* PS1-layout */
    *((u8 *)rec + 0xBD) = (level < 0x40) ? level + 8 : 0x40; /* PS1-layout */
    if ((func_800D8A6C(rec) & 0xFF) != 0) {
        func_8001A050(0x137, &rec->pos);
        func_80031930((u8 *)rec);
    } else {
        new_level = func_800D9010(rec);
        if (new_level != 0) {
            *((u8 *)rec + 0xBD) = new_level; /* PS1-layout */
        }
        if (func_800D91FC(rec) != 0) {
            rec->fB4 = 0x02808080;
        }
        timer = (s16 *)((u8 *)(PL_WORK *)D_800B51B0 + 0x562); /* PS1-layout */
        if (*timer == 0) {
            func_8001A050(0x137, &rec->pos);
            func_80031930((u8 *)rec);
        } else {
            if (*timer != 0x7FFF) {
                *timer -= 1;
            }
            func_800D8AB8(rec);
            func_800D8D08(rec);
        }
    }
}
#else
INCLUDE_ASM("asm/us/ovl/shl_0d/nonmatchings/text", func_800D8988);
#endif

/* The copy of shl_0c's func_800D8D28 (identical code): 0 when the flags share a bit and func_8004324C returns nonzero, else 1.
 * The record parameter is unused: func_800D8988 passes it (the a0 move in the call's delay slot), which shl_0c's copy does not. */
s32 func_800D8A6C(StgRec *arg0) {
    if (D_800B52CC & D_800B52EC) {
        if (func_8004324C((s8 *)D_800B51B0) != 0) {
            return 0;
        }
    }
    return 1;
}

extern s16 D_800B5206[];
extern u8 D_800B5578[];

/* Builds the matrix at +0x8C from angles (func_80039B80(), D_800B5206[0] & 0xFFF, (scratchpad halfword +2 & 0xF) << 8),
 * scales it by 0x1000 and rotates (0, 0, -0x1000) with it; f44/f46/f48 = that vector * 0xF >> 3. fix = the position
 * at D_800B5578 << 16 plus (f44/f46/f48 << 8); the upper halves of fix go to pos and to fAC/fAE/fB0, fix2 = fix,
 * pos2 = pos. Then f44/f46/f48 = vector * (s8 at +0xBF) >> 4, and the matrix is scaled by (word at +0xC8,
 * word at +0xC8, (s8 at +0xBE) * (u8 at +0xBD)). */
void func_800D8AB8(StgRec *arg0) {
    MATRIX *temp_s2;
    VECTOR scl;
    SVECTOR ang;
    StgPos tmp;
    s32 temp_v1_3;
    u32 temp_v0;
    u32 temp_v1_2;
    u32 temp_a0;

    temp_s2 = (MATRIX *)((u8 *)arg0 + 0x8C); /* PS1-layout */
    ang.vx = func_80039B80();
    ang.vy = (u16)D_800B5206[0] & 0xFFF;
    ang.vz = (*(u16 *)MEMMAP_PTR(SCRATCHPAD(0x2)) & 0xF) << 8;
    RotMatrixYXZ(&ang, temp_s2);
    scl.vz = 0x1000;
    scl.vy = 0x1000;
    scl.vx = 0x1000;
    ScaleMatrix(temp_s2, &scl);
    ang.vx = 0;
    ang.vy = 0;
    ang.vz = -0x1000;
    ApplyMatrix(temp_s2, &ang, &scl);
    arg0->f44 = (u32)(scl.vx * 0xF) >> 3;
    arg0->f46 = (u32)(scl.vy * 0xF) >> 3; /* scl.vx/vy/vz are read twice each (here and with the byte +0xBF below): a local for them changes the code */
    arg0->f48 = (u32)(scl.vz * 0xF) >> 3;
    tmp = *(StgPos *)D_800B5578;
    ((StgMove *)arg0)->fix.x = (s32)((u32)tmp.x << 16) + (s32)((u32)arg0->f44 << 8);
    ((StgMove *)arg0)->fix.y = (s32)((u32)tmp.y << 16) + (s32)((u32)arg0->f46 << 8);
    ((StgMove *)arg0)->fix.z = (s32)((u32)tmp.z << 16) + (s32)((u32)arg0->f48 << 8);
    temp_v0 = *(u16 *)((u8 *)arg0 + 0x1E); /* PS1-layout */
    temp_v1_2 = *(u16 *)((u8 *)arg0 + 0x22); /* PS1-layout */
    temp_a0 = *(u16 *)((u8 *)arg0 + 0x26); /* PS1-layout */
    ((StgMove *)arg0)->pos.x = temp_v0;
    *(u16 *)((u8 *)arg0 + 0xAC) = temp_v0; /* PS1-layout */
    ((StgMove *)arg0)->pos.y = temp_v1_2;
    arg0->fAE = temp_v1_2;
    ((StgMove *)arg0)->pos.z = temp_a0;
    arg0->fB0 = temp_a0;
    ((StgMove *)arg0)->fix2 = ((StgMove *)arg0)->fix;
    ((StgMove *)arg0)->pos2 = ((StgMove *)arg0)->pos;
    arg0->f44 = (s32)(scl.vx * *(s8 *)((u8 *)arg0 + 0xBF)) >> 4; /* PS1-layout */
    arg0->f46 = (s32)(scl.vy * *(s8 *)((u8 *)arg0 + 0xBF)) >> 4; /* PS1-layout */
    temp_v1_3 = *(s32 *)((u8 *)arg0 + 0xC8); /* PS1-layout */
    arg0->f48 = (s32)(scl.vz * *(s8 *)((u8 *)arg0 + 0xBF)) >> 4; /* PS1-layout */
    scl.vy = temp_v1_3;
    scl.vx = temp_v1_3;
    scl.vz = *(s8 *)((u8 *)arg0 + 0xBE) * *((u8 *)arg0 + 0xBD); /* PS1-layout */
    ScaleMatrix(temp_s2, &scl);
}

#ifdef NON_MATCHING
#include "nearobj.h"

typedef struct {
    u8 f00;
    u8 count;     /* +0xBD: full segments in bits 3..7, tail length in bits 0..2 */
    u8 f02;
    s8 f03;
    s32 width;    /* +0xC0 */
    s32 color;    /* +0xC4 */
} Shl0dBeam;
PS1_LAYOUT(Shl0dBeam, 0x0C);

/* Rebuild the beam segments from the level, direction and position. Each full
 * segment and any short tail is sent to func_8003430C, then its two words are cleared. */
/* FUNCTIONAL: 45 lines off, 768 / 776 B. The rest is the rotation of the three saved
 * registers (record, count, segment offset), two hi/lo-hazard nops and the final
 * clear's base register. The PS1 build retains the assembly. */
void func_800D8D08(StgRec *rec) {
    VECTOR d;
    SVECTOR pa;
    SVECTOR pb;
    Shl0dBeam *beam;
    u8 n;
    s32 k;
    u8 hi;
    u8 lo;
    s32 tail;

    PS1_RESIDUE(pa.pad);
    PS1_RESIDUE(pb.pad);
    d.vx = rec->f44 * 256;
    d.vy = rec->f46 * 256;
    d.vz = rec->f48 * 256;
    beam = (Shl0dBeam *)((u8 *)rec + 0xBC); /* PS1-layout */
    for (n = 0; n < (beam->count >> 3); n++) {
        k = n * 8;
        hi = k | 6;
        lo = k | 1;
        pa.vx = (s32)((u32)((StgMove *)rec)->fix.x + (u32)d.vx * hi) >> 16;
        pa.vy = (s32)((u32)((StgMove *)rec)->fix.y + (u32)d.vy * hi) >> 16;
        pa.vz = (s32)((u32)((StgMove *)rec)->fix.z + (u32)d.vz * hi) >> 16;
        pb.vx = (s32)((u32)((StgMove *)rec)->fix.x + (u32)d.vx * lo) >> 16;
        pb.vy = (s32)((u32)((StgMove *)rec)->fix.y + (u32)d.vy * lo) >> 16;
        pb.vz = (s32)((u32)((StgMove *)rec)->fix.z + (u32)d.vz * lo) >> 16;
        func_8003430C((u8 *)&pa, beam->width, (u8 *)&pb, beam->width, 0x200, 0x4000, rec->f01, (u8 *)rec + 0xCC + n * 4, beam->color | 0x08000000, 0, 0x80); /* PS1-layout */
        *(u32 *)((u8 *)rec + k + 0xCC) = 0; /* PS1-layout */
        *(u32 *)((u8 *)rec + k + 0xD0) = 0; /* PS1-layout */
    }
    tail = beam->count & 7;
    if (tail != 0 && n < 8) {
        k = n * 8;
        hi = k | tail;
        lo = k;
        pa.vx = (s32)((u32)((StgMove *)rec)->fix.x + (u32)d.vx * hi) >> 16;
        pa.vy = (s32)((u32)((StgMove *)rec)->fix.y + (u32)d.vy * hi) >> 16;
        pa.vz = (s32)((u32)((StgMove *)rec)->fix.z + (u32)d.vz * hi) >> 16;
        pb.vx = (s32)((u32)((StgMove *)rec)->fix.x + (u32)d.vx * lo) >> 16;
        pb.vy = (s32)((u32)((StgMove *)rec)->fix.y + (u32)d.vy * lo) >> 16;
        pb.vz = (s32)((u32)((StgMove *)rec)->fix.z + (u32)d.vz * lo) >> 16;
        func_8003430C((u8 *)&pa, beam->width, (u8 *)&pb, beam->width, 0x200, 0x4000, rec->f01, (u8 *)rec + 0xCC + n * 4, beam->color | 0x08000000, 0, 0x80); /* PS1-layout */
        *(u32 *)((u8 *)rec + k + 0xCC) = 0; /* PS1-layout */
        *(u32 *)((u8 *)rec + k + 0xD0) = 0; /* PS1-layout */
    }
}

#else
INCLUDE_ASM("asm/us/ovl/shl_0d/nonmatchings/text", func_800D8D08);
#endif

s32 func_80049C54(u8 *pos, u8 *pos2, s32 *vec, u32 arg3);
u8 *func_80031618(void);

/* Steps along the shot's path: for each of the sub[1] segments the point at step j (fix + step * j, the 16.16 upper halves) is probed from the point at
 * step i = j - 1 (func_80049C54, the vector D_800D92A8, every class); on a hit a kind-1 effect record (func_80031618) of type 0x8A is placed at the
 * segment's start unless the scratchpad word's bits 0-1 are set, and the segment number i + 1 is returned; 0 when nothing is hit. */
s32 func_800D9010(StgRec *arg0) {
    u8 *sub;
    StgFx *fx;
    StgPos32 step; /* a struct, as the original: it lives on the stack (sp+0x10, reloaded every iteration), three scalars take registers and the frame changes */
    StgPos at;
    StgPos from;
    s32 sx;
    s32 sy;
    s32 sz;
    u8 i; /* narrow step count, as the original (andi 0xFF before the multiplies, the test and the return): a u32 changes 54 lines and shrinks the function from 492 to 480 bytes */

    PS1_RESIDUE(at.w); /* func_80049C54 copies eight bytes from each of its two points, so the unwritten fourth halfword is read */
    PS1_RESIDUE(from.w);
    sub = (u8 *)arg0 + 0xBC; /* PS1-layout */
    step.x = (s32)((u32)arg0->f44 << 8);
    step.y = (s32)((u32)arg0->f46 << 8);
    step.z = (s32)((u32)arg0->f48 << 8);
    for (i = 0; i < sub[1]; i++) { /* PS1-layout: the segment count byte +0xBD */
        /* The next step's number as a byte, as the original (andi on its own loop register: cc1 strength-reduces the expression); a u8 local for it
         * computes it at the loop's top instead and changes the loop's registers. */
        sx = step.x;
        sy = step.y;
        sz = step.z;
        at.x = (((StgMove *)arg0)->fix.x + sx * (u8)(i + 1)) >> 16;
        at.y = (((StgMove *)arg0)->fix.y + sy * (u8)(i + 1)) >> 16;
        at.z = (((StgMove *)arg0)->fix.z + sz * (u8)(i + 1)) >> 16;
        from.x = (((StgMove *)arg0)->fix.x + sx * i) >> 16;
        from.y = (((StgMove *)arg0)->fix.y + sy * i) >> 16;
        from.z = (((StgMove *)arg0)->fix.z + sz * i) >> 16;
        if (func_80049C54((u8 *)&at, (u8 *)&from, (s32 *)D_800D92A8, 0xFFFF) != 0) {
            if (!(*(u16 *)MEMMAP_PTR(SCRATCHPAD(0x2)) & 3)) {
                fx = (StgFx *)func_80031618();
                if (fx != NULL) {
                    fx->kind = 1;
                    fx->f2 = 0x8A;
                    fx->f3 = 1;
                    fx->f1C = from.x;
                    fx->f1E = from.y;
                    fx->f20 = from.z;
                }
            }
            return i + 1;
        }
    }
    return 0;
}

/* With n = byte +0xBD >> 3: returns 1 if any of the first n words at +0xCC (stride 8) has a bit outside
 * PSX_TAG_ADDR_MASK set, else 0. */
s32 func_800D91FC(StgRec *arg0) {
    u8 n;
    u8 i; /* asm: `andi v0,v1,0xff` narrows the counter (v1) that an addiu steps */

    n = *((u8 *)arg0 + 0xBD) >> 3; /* PS1-layout */
    for (i = 0; i < n; i++) { /* narrow u8 count and index, as the original */
        if (*(u32 *)((u8 *)arg0 + 0xCC + i * 8) & ~PSX_TAG_ADDR_MASK) { /* PS1-layout; the top byte of the word */
            return 1;
        }
    }
    return 0;
}
