#include "common.h"
#include "ovl/stgrec.h"
#include "gamehelpers.h"
#include "memmap.h"
#include "ps1ptr.h"
#include "psyq/libc.h"
#include "psyq/libgpu.h"
#include "psyq/libgte.h"
#include "mojislot.h"
#include "ovl/stgrect.h"
#include "debugtext.h"
#include "playerpos.h"
#include "scene.h"
#include "movecheck.h"
#include "actorhelpers.h"
#include "plwork.h"
#include "stgqueue.h"
#include "actorhit.h"
#include "stgmove.h"
#include "startscr.h"
#include "gauge.h"
#include "rec16.h"
#include "bearing.h"
#include "hud.h"
#include "stage_id.h"
#include "reqrec.h"

extern s8 Game_stage[]; /* the stage number and its sub-number, two bytes */

/* DATA-OK: code, not data. The hex literals here are field offsets, scratchpad addresses and masks; the unit passed the hygiene check's 1024-literal
 * limit as more of its functions became C. */

typedef struct {
    s32 x;
    s32 y;
    s32 z;
} Vec3i;

typedef void TransFn(u8 *rec);
extern u32 D_8008A778[]; /* per transition kind (byte +4 of the record): PS1 code address of its handler */

/* The handler of the scene record's mode that opening a door starts (func_8001D990 reaches it through D_80089024 every frame while a scene transition runs, with
 * the scene record D_800C4C48; seen at the second door of the game, opened with the CIRCLE button): hands the record to the routine that its byte +4 (the phase
 * of the transition) names in D_8008A778. Phase 0 is func_80048620. */
void func_800485E4(u8 *rec) {
    PS1_FN(TransFn, D_8008A778[rec[4]])(rec);  /* PS1-layout: the phase byte +4 */
}

/* The request record at D_800C3558 (0x1A bytes; the spawn record of game_800155A4.c reads the same bytes). */
typedef struct {
    s16 pos[4]; /* 0x00 D_800C3558 */
    s16 dst[4]; /* 0x08 D_800C3560 */
    u16 h10;    /* 0x10 D_800C3568 */
    u16 ang;    /* 0x12 D_800C356A */
    s8 mode;    /* 0x14 D_800C356C */
    s8 b15;     /* 0x15 D_800C356D */
    u8 b16;     /* 0x16 D_800C356E */
    u8 b17;     /* 0x17 D_800C356F */
    u8 b18;     /* 0x18 D_800C3570 */
    u8 b19;     /* 0x19 D_800C3571 */
} Stg_req;
PS1_LAYOUT(Stg_req, 0x1A);

extern Stg_req D_800C3558[]; /* unsized: a 0x1A-byte object would go gp-relative under -G32 and the record lies out of the gp window */
extern u32 D_8008A9D4[]; /* per transfer kind (the top six bits of the request's h10): a word for D_800BC7F0 */
extern u32 D_8008A9F4[]; /* the routine table the record's +0xA4 is set to */
extern u8 D_800BC730[]; /* an object record (game_80017618.c); its word +0xC0 is the camera script pointer D_800BC7F0 (PS1-layout) */
s32 func_80042238(u8 *rec);

/* Phase 0 of the scene transition that a door starts (the scene record D_800C4C48, which func_800485E4 dispatches on its byte +4 = 0; byte +5 is the step): step 0 sets bits 0 and 1 (|= 3) of the player's flag byte +6, runs
 * func_8002EE90(8, 0x80) and steps on; step 1 (also reached by falling through from step 0) waits for func_80042238 on the player to answer nonzero, then copies the
 * word D_8008A9D4[(s16)h10 >> 10] of the request record into D_800BC7F0, points the record's +0xA4 at D_8008A9F4, clears its word +0xC and step byte +5, and
 * moves byte +4 on to the next phase (func_80048704, the next stop). Any other step does nothing. */
void func_80048620(u8 *rec) {
    PL_WORK *pl = (PL_WORK *)D_800B51B0;
    Stg_req *req = D_800C3558;

    switch (rec[5]) {  /* PS1-layout: the step byte +5 */
    case 0:
        pl->f06 |= 3;
        func_8002EE90(8, 0x80);
        rec[5] = rec[5] + 1;  /* PS1-layout */
        /* fallthrough */
    case 1:
        if (func_80042238(D_800B51B0) != 0) {
            *(u32 *)(D_800BC730 + 0xC0) = D_8008A9D4[(s16)req->h10 >> 10]; /* PS1-layout: D_800BC7F0 */
            *(u32 *)(rec + 0xA4) = PS1_A(D_8008A9F4); /* PS1-layout */
            *(u32 *)(rec + 0xC) = 0; /* PS1-layout */
            rec[5] = 0;  /* PS1-layout */
            rec[4] = rec[4] + 1;  /* PS1-layout */
        }
        break;
    }
}

extern s8 D_800C356C[]; /* the request record's bytes mode, b18 and b19, by name: unsized, beyond the gp window */
extern u8 D_800C3571[];
extern u32 D_8008A9E4[]; /* per transfer kind (the top six bits of the request's ang): a word for D_800BC7F0 */
void func_80048A9C(u8 *rec);
void func_8001E6C0(s32 x, s32 y, s32 z);
void func_8001EC0C(void);
void func_8001F070(void);

/* Phase 1 of the scene transition that a door starts (the scene record D_800C4C48 through func_800485E4, byte +4 = 1; byte +5 is the step, 14 steps, most of them
 * advance it by one when their condition holds). Steps 0 and 8 place the player at the saved position that the request record names (0: its pos with the heading
 * h10, 8: its dst with the heading ang, after D_800BC7F0 is set from D_8008A9E4 like func_80048620 does for D_8008A9D4): func_8001E6C0 on the point, player kind 3 and
 * byte +9 = 1, and the saved position (+0x438: x and z moved 64/4096 of a turn's sine and cosine along the heading, y as is or one below), fixed-point copy
 * (+0x428), heading (+0x442) and animation byte (+0x448 = 0x30); steps 1 and 9 raise scene flag 0x7B1; 2 and 10 wait for flag 0x7B2 to clear and advance the
 * player's byte +9 (step 2 also clears the record's byte +0xA); 3 and 11 run func_80048A9C; 4 and 12 clear flag 0x7B1; 5 waits for flag 0x7B2 to clear and sets
 * the request's mode 1, byte +0x19 = 10, byte +0x18 = 2; 6 waits for mode 2, 7 for flag 0x7B2 clear and sets mode 3; 8 also waits for mode 0; 13 waits for
 * flag 0x7B2 clear, clears 0x7B0, sets 0x7B3 and moves the record on to phase 2 (byte +4 + 1, step 0). Every call ends with func_8001EC0C and func_8001F070. */
void func_80048704(u8 *rec) {
    PL_WORK *pl = (PL_WORK *)D_800B51B0;
    Stg_req *req = D_800C3558;
    /* s16 kept: widening `c` to s32 gives 26 differing lines (formlint) */
    s16 c;

    switch (rec[5]) {  /* PS1-layout: the step byte +5 */
    case 0:
        func_8001E6C0(req->pos[0], req->pos[1], req->pos[2]);
        pl->kind = 3;
        pl->f09 = 1;
        pl->savedPos.x = req->pos[0] + (rsin((s16)req->h10) * 64 >> 12);
        pl->savedPos.y = pl->pos.y;
        c = rcos((s16)req->h10) * 64 >> 12;
        pl->savedRot.x = 0;
        pl->savedRot.z = 0;
        pl->f448 = 0x30;
        pl->savedPos.z = req->pos[2] + c;
        pl->savedFix.x = (u32)(s32)pl->savedPos.x << 16;
        pl->savedFix.y = (u32)(s32)pl->savedPos.y << 16;
        pl->savedFix.z = (u32)(s32)pl->savedPos.z << 16;
        pl->savedRot.y = req->h10;
        rec[5] = rec[5] + 1;  /* PS1-layout */
        break;
    case 2:
        if (Sce_flag_test(0x7B2) == 0) {
            pl->f09 = pl->f09 + 1;
            rec[0xA] = 0;  /* PS1-layout */
            rec[5] = rec[5] + 1;  /* PS1-layout */
        }
        break;
    case 5:
        if (Sce_flag_test(0x7B2) == 0) {
            D_800C356C[0] = 1;
            D_800C3571[0] = 0xA;
            *(u8 *)(D_800C356C + 4) = 2; /* PS1-layout: request byte +0x18 */
            rec[5] = rec[5] + 1;  /* PS1-layout */
        }
        break;
    case 6:
        if (D_800C356C[0] == 2) {
            rec[5] = rec[5] + 1;  /* PS1-layout */
        }
        break;
    case 7:
        if (Sce_flag_test(0x7B2) == 0) {
            D_800C356C[0] = 3;
            rec[5] = rec[5] + 1;  /* PS1-layout */
        }
        break;
    case 8:
        if (D_800C356C[0] == 0) {
            *(u32 *)(D_800BC730 + 0xC0) = D_8008A9E4[(s16)req->ang >> 10]; /* PS1-layout: D_800BC7F0 */
            func_8001E6C0(req->dst[0], req->dst[1], req->dst[2]);
            pl->kind = 3;
            pl->f09 = 1;
            pl->savedPos.x = req->dst[0] + (rsin((s16)req->ang) * 64 >> 12);
            pl->savedPos.y = req->dst[1] - 1;
            c = rcos((s16)req->ang) * 64 >> 12;
            pl->savedRot.x = 0;
            pl->savedRot.z = 0;
            pl->f448 = 0x30;
            pl->savedPos.z = req->dst[2] + c;
            pl->savedFix.x = (u32)(s32)pl->savedPos.x << 16;
            pl->savedFix.y = (u32)(s32)pl->savedPos.y << 16;
            pl->savedFix.z = (u32)(s32)pl->savedPos.z << 16;
            pl->savedRot.y = req->ang;
            rec[5] = rec[5] + 1;  /* PS1-layout */
        }
        break;
    case 1:
    case 9:
        rec[5] = rec[5] + 1;  /* PS1-layout */
        func_8001DA8C(0x7B1);
        break;
    case 10:
        if (Sce_flag_test(0x7B2) == 0) {
            pl->f09 = pl->f09 + 1;
            rec[5] = rec[5] + 1;  /* PS1-layout */
        }
        break;
    case 3:
    case 11:
        func_80048A9C(rec);
        break;
    case 4:
    case 12:
        func_8001DCD0(0x7B1);
        rec[5] = rec[5] + 1;  /* PS1-layout */
        break;
    case 13:
        if (Sce_flag_test(0x7B2) == 0) {
            func_8001DCD0(0x7B0);
            func_8001DA8C(0x7B3);
            rec[5] = 0;  /* PS1-layout */
            rec[4] = rec[4] + 1;  /* PS1-layout */
        }
        break;
    }
    func_8001EC0C();
    func_8001F070();
}

extern u8 D_800A395C[]; /* outside the gp window; [] keeps absolute addressing */
void func_80042314(u8 *);
void func_80039820(void);

/* Phase 2 of the door transition (called by func_80048704): hands the player's record to func_80042314, clears its bytes +8..+0xB (kind, f09), sets D_800A395C to 1, calls func_80039820 (the
 * camera is put on the player) and func_8001DCD0 with 0x7B3 (a sound request), and ends the transition record (its first byte is 0).
 * The original clears +8..+0xB with one word store and writes D_800A395C by its absolute address (an [] extern: the scalar is $gp-relative at
 * -G32); four byte stores of PL_WORK give 112 B against 92. */
void func_80048A40(u8 *rec) {
    PL_WORK *pl = (PL_WORK *)D_800B51B0;

    func_80042314(D_800B51B0);
    *(u32 *)((u8 *)pl + 8) = 0; /* PS1-layout: kind, f09 and the two spare bytes as one word */
    D_800A395C[0] = 1;
    func_80039820();
    func_8001DCD0(0x7B3);
    rec[0] = 0; /* PS1-layout */
}

extern u8 D_8008AA04[]; /* per stage number: the frame count that step 3 of the fade waits for */
extern u16 D_800C0F96[]; /* a row of Game_work: set from the player's halfword +0x124 while the fade runs, cleared when it is over */

/* Step 3 / 11 of func_80048704 (the record's byte +0xA is its own step; the word +0x10 is a frame counter that another routine counts up): clears D_800C0F96, then
 * step 0 reads the number of frames to wait from D_8008AA04 by the stage number into byte +0xB, sets 0x20 in the player's byte +0xBD and goes to step 1; step 1 copies
 * the player's halfword +0x124 to D_800C0F96 and finishes once the counter is 0x25 or more; steps 2 and 3 are the same with the wait taken from byte +0xB (step 2 sets
 * the +0xBD bit and goes on to 3, step 3 finishes once byte +0xB is below the counter). Finishing moves the record to the next step of func_80048704 and its step
 * +0xA on, clears D_800C0F96 again, and replaces the +0xBD bit 0x20 by 0x40. */
void func_80048A9C(u8 *rec) {
    PL_WORK *pl = (PL_WORK *)D_800B51B0;
    u16 *p;
    u8 t;

    D_800C0F96[0] = 0;
    switch (rec[0xA]) {  /* PS1-layout: the record's step +0xA */
    case 0:
        rec[0xB] = D_8008AA04[Game_stage[0]];  /* PS1-layout */
        ((PL_WORK *)D_800B51B0)->fBD |= 0x20;
        rec[0xA] = rec[0xA] + 1;  /* PS1-layout */
        /* fallthrough */
    case 1:
        p = D_800C0F96;
        *p = pl->f124;
        if (*(s32 *)(rec + 0x10) < 0x25) {  /* PS1-layout: the frame counter */
            return;
        }
        goto done;
    case 2:
        ((PL_WORK *)D_800B51B0)->fBD |= 0x20;
        rec[0xA] = rec[0xA] + 1;  /* PS1-layout */
        /* fallthrough */
    case 3:
        p = D_800C0F96;
        *p = pl->f124;
        if (rec[0xB] < *(s32 *)(rec + 0x10)) {  /* PS1-layout */
            goto done;
        }
        break;
    }
    return;
done:
    rec[5] = rec[5] + 1;  /* PS1-layout */
    rec[0xA] = rec[0xA] + 1;  /* PS1-layout */
    t = pl->fBD;
    *p = 0;
    pl->fBD = (t & 0xDF) | 0x40;
}

/* Does nothing. */
void func_80048BE4(void) {
}

/* The cell index of the point (halfwords x at 0 and z at 4, in 512-unit cells after an offset of 0x8000): relative to the map's origin
 * cell (bytes 0x40 and 0x41 of the scratchpad) and inside its size (halfwords 0x44 and 0x46), the cell number x + z * width; else 0. */
s32 Map_cell_index(s16 *point) {
    u32 cell_x = ((point[0] + 0x8000) >> 9) - *(u8 *)MEMMAP_PTR(SCRATCHPAD(0x40));
    u32 cell_z;

    if (cell_x < *(u16 *)MEMMAP_PTR(SCRATCHPAD(0x44))) {
        cell_z = ((point[2] + 0x8000) >> 9) - *(u8 *)MEMMAP_PTR(SCRATCHPAD(0x41));
        if (cell_z < *(u16 *)MEMMAP_PTR(SCRATCHPAD(0x46))) {
            goto inside;
        }
    }
    return 0;
inside:
    return cell_x + cell_z * *(u16 *)MEMMAP_PTR(SCRATCHPAD(0x44));
}

/* The tile (halfword) of the map cell of the point (halfwords x at 0 and z at 4, as Map_cell_index takes them) from the table whose address is
 * stored at scratchpad 0x48, indexed by the cell number x + z * width; 0 when the point lies outside the map. */
s32 Map_cell_tile(s16 *point) {
    u32 cell_x = ((point[0] + 0x8000) >> 9) - *(u8 *)MEMMAP_PTR(SCRATCHPAD(0x40));
    u32 cell_z;

    if (cell_x < *(u16 *)MEMMAP_PTR(SCRATCHPAD(0x44))) {
        cell_z = ((point[2] + 0x8000) >> 9) - *(u8 *)MEMMAP_PTR(SCRATCHPAD(0x41));
        if (cell_z < *(u16 *)MEMMAP_PTR(SCRATCHPAD(0x46))) {
            goto inside;
        }
    }
    return 0;
inside:
    return (PS1_P(s16, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x48))) + cell_x)[cell_z * *(u16 *)MEMMAP_PTR(SCRATCHPAD(0x44))];
}

/* The halfword `cell` of the map tile table (the table whose address is stored at scratchpad 0x48), sign-extended by the lh. Returned as s32:
 * all eight callers in the asm use v0 as it comes, with no sll/sra of their own (an s16 return type makes cc1 add one in each C caller). */
s32 Map_tile_by_index(s32 cell) {
    return PS1_P(s16, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x48)))[cell];
}

/* The map value at the position pos (halfwords x at +0 and z at +4, in 512ths after a 0x8000 bias) in the entry n of the table at STAGE_RECT_TABLE (include/ovl/stgrect.h: x origin, z origin, width
 * and height in tiles, and a word, the PS1 address of the map's halfwords): 0 when the tile lies outside the entry's width or height, else the halfword of its row-major cell. */
s32 func_80048D08(s32 n, s16 *pos) {
    s32 o = (u32)n << 3;
    u32 w = STAGE_RECT_W(o);
    u32 dx = ((pos[0] + 0x8000) >> 9) - STAGE_RECT_X(o);
    u32 h;
    u32 dz;

    if (dx >= w) {
        return 0;
    }
    h = STAGE_RECT_H(o);
    dz = ((pos[2] + 0x8000) >> 9) - STAGE_RECT_Y(o);
    if (dz < h) {
        return PS1_P(s16, STAGE_RECT_WORD(o) + dx * 2)[dz * w];
    } else {
        return 0;
    }
}

/* Tests whether the point (halfwords x at 0 and z at 4, as Map_cell_index takes them) lies inside the map: 0 when it does, -1 when it does not. */
s32 func_80048DAC(StgPos *point) {
    u32 cell_x = ((point->x + 0x8000) >> 9) - *(u8 *)MEMMAP_PTR(SCRATCHPAD(0x40));
    u32 cell_z;

    if (cell_x < *(u16 *)MEMMAP_PTR(SCRATCHPAD(0x44))) {
        cell_z = ((point->z + 0x8000) >> 9) - *(u8 *)MEMMAP_PTR(SCRATCHPAD(0x41));
        if (cell_z < *(u16 *)MEMMAP_PTR(SCRATCHPAD(0x46))) {
            goto inside; /* codegen: as in Map_cell_index; a nested return 0 gives 17 differing lines, early return -1s 3 */
        }
    }
    return -1;
inside:
    return 0;
}

/* The low 12 bits of the halfword at +6 of the record of the point's map cell (the table at scratchpad 0x4C, 0xC bytes a tile, indexed by the tile Map_cell_tile reads for the point;
 * the halfword func_8004920C tests for its chain-block choice); 0 when the tile is 0 or below. */
s32 func_80048E18(s16 *point) {
    s32 tile = Map_cell_tile(point);

    if (tile > 0) {
        return *(u16 *)(PS1_P(u8, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x4C))) + tile * 0xC + 6) & 0xFFF; /* PS1-layout: the record's halfword at +6 */
    } else {
        return 0;
    }
}

typedef s32 BoxTestFn(s16 *box, s32 type);
extern u32 D_8008AA24[]; /* the box tests, by (type & 0xF0) >> 4: PS1 code addresses */

/* MATCHING (m7-swfix18; was FUNCTIONAL): the null test on the stored address and PS1_P are for the PC's translation; on the PS1 PS1_P is a
 * plain cast, so `vec != 0 ? vec : 0` is the word itself and cc1 drops the test: the C is byte for byte the asm (`tools/diff.py
 * func_80048E6C` with the #ifdef dropped: MATCH). */
s32 func_80048EA4(u8 *pos, s32 *vec, s32 dy, u32 cls);

/* Calls func_80048EA4 (the height probe) for the record: its position halfwords at +0x14, the vector whose address is stored at +0x78 (0 = none),
 * the difference of the halfwords at +0x16 and +0x2E, and the byte at +1. Passes the probe's result on. */
s32 func_80048E6C(u8 *rec) {
    u32 vec = *(u32 *)(rec + 0x78); /* PS1-layout */

    /* PS1-layout: the record's position halfwords +0x14, the halfwords +0x16 and +0x2E, the byte +1 */
    return func_80048EA4(rec + 0x14, vec != 0 ? PS1_P(s32, vec) : 0, *(s16 *)(rec + 0x16) - *(s16 *)(rec + 0x2E), rec[1]);
}

void func_8004A060(s16 *box, u16 part_type);

/* an 8-byte copy unit of byte alignment: its assignment is gcc's lwl / lwr, swl / swr block move */
typedef struct {
    u8 b[8];
} Bytes8;

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked against the asm by hand and by make nonmatching-check; the title-rung RAM compare (M7) is pending. */
void func_8004B3C0(Vec3i *vec);
s32 Map_cells_around_point(SVECTOR *pos, s32 list_empty);

/* The height probe: finds the highest floor under the point pos (8 bytes, copied to scratchpad 0xC0) that is not above `ceil`: for each cell
 * Map_cells_around_point lists, either the cell's own height (a negative tile: from its bits 8..12, relative to the offset at 0x12E, when the cell is the
 * one Map_cell_index names) or the box lists of the cell's record (table at scratchpad 0x4C, 12-byte records, positions at +0..+4, list at +8):
 * each box is tested (the table D_8008AA24 by its type), and each part of it that survives, not of the kind the class `cls` masks out, is cut by
 * func_8004A060 and lowers the candidate to its top, if it lies below it and above the probe point's bottom (halfword 0xC2; `dy` >= 0 also keeps
 * the candidate under the bottom). Repeats until the candidate stops moving. Returns it plus the offset at 0x12E. */
/* mainretry4: FUNCTIONAL, 66 differing lines, 904 bytes; see docs/hard-m7-mainretry4.md. */
s32 func_80048EA4(u8 *pos, s32 *vec, s32 dy, u32 cls) {
    typedef struct {u16 x, y, z, flags; u32 chain;} Cell;
    typedef struct {u16 y0, y1, type, flags;} Part;
    typedef struct {u16 x0, x1, z0, z1;} Bounds;
    PS1_LAYOUT(Cell, 12);
    PS1_LAYOUT(Part, 8);
    PS1_LAYOUT(Bounds, 8);
    s16 box[6];  /* x0, x1, z0, z1 of the box under test, then the part's two heights (the callee reads all six) */
    u16 org[3];  /* the cell record's position */
    s32 best = 0x7FFF;
    s32 prev, n, k, flip;
    Bytes8 point;

    point = *(Bytes8 *)pos; /* snapshot before either potentially overlapping store */
    PS1_ORDER();
    *(Bytes8 *)MEMMAP_PTR(SCRATCHPAD(0xC0)) = point;
    n = Map_cells_around_point(MEMMAP_PTR(SCRATCHPAD(0xC0)), 0);
    func_8004B3C0((Vec3i *)vec);
    flip = (func_8002FE74(cls) == 0) << 15;
    do {
        prev = best;
        k = n;
        while (k-- != 0) {
            s32 tile = Map_tile_by_index(((s16 *)MEMMAP_PTR(SCRATCHPAD(0x118)))[k]);

            if (tile <= 0) {
                if (((s16 *)MEMMAP_PTR(SCRATCHPAD(0x118)))[k] == Map_cell_index(MEMMAP_PTR(SCRATCHPAD(0xC0)))) {
                    s32 h = ~((tile & 0x1F00) >> 1) - *(s16 *)MEMMAP_PTR(SCRATCHPAD(0x12E));
                    if (h < best) {
                        best = h;
                    }
                }
            } else {
                Cell *rec = PS1_P(Cell, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x4C))) + tile;
                u8 *ent = PS1_KUSEG_P(u8, rec->chain & PSX_TAG_ADDR_MASK);

                if (rec->flags & 0xFFF) {
                    ent = PS1_P(u8, *(u32 *)(ent + 4));
                } else {
                    ent = PS1_P(u8, *(u32 *)(ent + 8));
                }
                org[0] = rec->x;
                org[1] = rec->y;
                org[2] = rec->z;
                if (*(u32 *)(ent + 8) != 0) {
                    do {
                        Part *part;
                        Bounds *bounds = (Bounds *)ent;
                        u32 type;
                        s32 cnt;

                        /* PS1-layout: ent is the 16-byte entry (halfwords +0..+6, part pointer +8, count +0xC), part the 8-byte part (+0..+6) */
                        box[0] = org[0] + bounds->x0;
                        box[1] = org[0] + bounds->x1;
                        box[2] = org[2] + bounds->z0;
                        box[3] = org[2] + bounds->z1;
                        part = PS1_P(Part, *(u32 *)(ent + 8));
                        type = part->type;
                        if (type < 0x100 && PS1_FN(BoxTestFn, D_8008AA24[(type & 0xF0) >> 4])(box, type) != 0) {
                            cnt = *(s32 *)(ent + 0xC); /* PS1-layout */
                            do {
                                if (!(part->flags & (flip ^ 0x8000))) { /* PS1-layout */
                                    box[4] = org[1] + part->y0;
                                    box[5] = org[1] + part->y1; /* PS1-layout */
                                    func_8004A060(box, part->type); /* PS1-layout */
                                    if (dy >= 0) {
                                        if (box[4] < best) {
                                            /* best is representable here: box[4] < best <= 0x7FFF. */
                                            s32 floor = *(s16 *)MEMMAP_PTR(SCRATCHPAD(0xC2));

                                            if (best < floor) {
                                                floor = best;
                                            }
                                            if (floor < box[5]) {
                                                best = box[4];
                                            }
                                        }
                                    } else if (box[4] < best && *(s16 *)MEMMAP_PTR(SCRATCHPAD(0xC2)) < box[5]) {
                                        best = box[4];
                                    }
                                }
                                part++;
                            } while (--cnt != 0);
                        }
                        ent += 0x10;
                    } while (*(u32 *)(ent + 8) != 0);
                }
            }
        }
    } while (best != prev);
    return best + *(s16 *)MEMMAP_PTR(SCRATCHPAD(0x12E));
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_80048EA4);
#endif

#ifdef NON_MATCHING
/* FUNCTIONAL: 58 differing lines, 592 / 572 B; point-copy code, frame and loop registers differ.
 * Equivalence test: src/pc/functest/func_8004920C.c. */
/* The ground height under a point (8 bytes at pos, copied to scratchpad 0xC0): the tile of its map cell (Map_cell_tile); at or below 0 it is a flat floor
 * and the result is ~((tile & 0x1F00) >> 1). A tile above 0 selects a record of the table at scratchpad 0x4C (the origin in its first three halfwords, the
 * box list of the chain block its word at +8 names, at +4 when the halfword at +6 has a bit in 0xFFF, else at +8): the scratchpad words 0x124, 0x128, 0x12C
 * are cleared, and each box (0x10 bytes: x0 x1 z0 z1, the part list at +8, the count at +0xC) whose test (D_8008AA24 by the high nibble of the first
 * part's type, called with the box and the type) accepts has its parts cut by func_8004A060; a part whose top (box[4]) is below the candidate and whose
 * bottom (box[5]) is above the point's height (halfword 0xC2) lowers the candidate to its top. The result is the candidate (0x7FFF at the start). */
s32 func_8004920C(s16 *pos) {
    typedef struct {u16 x, y, z, flags; u32 chain;} Cell;
    typedef struct {u32 tag, normal, alternate;} Chain;
    typedef struct {u16 x0, x1, z0, z1; u32 parts; s32 count;} Box;
    typedef struct {u16 y0, y1, type, flags;} Part;
    PS1_LAYOUT(Cell, 12);
    PS1_LAYOUT(Chain, 12);
    PS1_LAYOUT(Box, 16);
    PS1_LAYOUT(Part, 8);
    s16 box[6]; /* x0, x1, z0, z1 of the box under test, then the part's two heights (the callees read all six) */
    u16 org[3]; /* the cell record's position */
    s32 best = 0x7FFF;
    s32 tile;
    Cell *rec;
    u8 *ent;
    Box *entry;
    StgPos point;

    tile = Map_cell_tile(pos);
    if (tile <= 0) {
        return ~((tile & 0x1F00) >> 1);
    }
    point = *(StgPos *)pos; /* snapshot before the potentially overlapping destination stores */
    PS1_ORDER();
    *(StgPos *)MEMMAP_PTR(SCRATCHPAD(0xC0)) = point;
    rec = PS1_P(Cell, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x4C))) + tile;
    {
        Chain *chain = PS1_KUSEG_P(Chain, rec->chain & PSX_TAG_ADDR_MASK);
        if (rec->flags & 0xFFF) {
            ent = PS1_P(u8, chain->normal);
        } else {
            ent = PS1_P(u8, chain->alternate);
        }
    }
    org[0] = rec->x;
    org[1] = rec->y;
    org[2] = rec->z;
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x124)) = 0;
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x128)) = 0;
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x12C)) = 0;
    entry = (Box *)ent;
    if (entry->parts != 0) {
        do {
            Part *part = PS1_P(Part, entry->parts);
            u16 type = part->type;
            s32 cnt;

            box[0] = org[0] + entry->x0;
            box[1] = org[0] + entry->x1;
            box[2] = org[2] + entry->z0;
            box[3] = org[2] + entry->z1;
            if (PS1_FN(BoxTestFn, D_8008AA24[(type & 0xF0) >> 4])(box, type) != 0) {

                cnt = entry->count;
                do {
                    box[4] = org[1] + part->y0;
                    box[5] = org[1] + part->y1;
                    func_8004A060(box, part->type);
                    if (box[4] < best && *(s16 *)MEMMAP_PTR(SCRATCHPAD(0xC2)) < box[5]) {
                        best = box[4];
                    }
                    cnt--;
                    part++;
                } while (cnt != 0);
            }
            entry++;
        } while (entry->parts != 0);
    }
    return best;
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_8004920C);
#endif

s32 func_80049470(SVECTOR *pos, s32 *vec, u32 arg2);

/* The upward height probe of the record: func_80049470 for its position halfwords at +0x14, the vector whose address is stored at +0x78 (0 = none, which
 * PS1_P keeps) and the byte at +1. Passes the probe's result on. */
s32 func_80049448(u8 *rec) {
    return func_80049470((SVECTOR *)(rec + 0x14) /* PS1-layout */, PS1_P(s32, *(u32 *)(rec + 0x78)) /* PS1-layout */, rec[1] /* PS1-layout */);
}

#ifdef NON_MATCHING
/* FUNCTIONAL: not matched (docs/hard.md, m7-userpath55; docs/hard-m7-retry41m.md); equivalence test: src/pc/functest/func_80049470.c. m7-retry41mfix2: the point
 * goes through a local snapshot, since the caller may pass scratchpad 0xBC and a direct struct copy to 0xC0 would overlap (undefined in C):
 * 106 differing lines (diff.py --nonmatching), 768 / 764 B, score 3,627 (the direct copy measured 74; two Bytes4 word copies 112 / 4,184). */

/* The ceiling probe, the upward sibling of func_80048EA4 (same cell walk and box lists, the point copied to scratchpad 0xC0 the same way). */
/* mainretry4: FUNCTIONAL, 109 differing lines, 768 bytes; see docs/hard-m7-mainretry4.md. */
s32 func_80049470(SVECTOR *pos, s32 *vec, u32 cls) {
    typedef struct {u16 x, y, z, flags; u32 chain;} Cell;
    typedef struct {u16 x0, x1, z0, z1; u32 parts; s32 count;} Box;
    typedef struct {u32 header, primary, secondary;} Chain;
    typedef struct {u16 y0, y1, type, flags;} Part;
    PS1_LAYOUT(Cell, 12);
    PS1_LAYOUT(Box, 16);
    PS1_LAYOUT(Chain, 12);
    PS1_LAYOUT(Part, 8);
    s16 box[6]; /* x0, x1, z0, z1 of the box under test, then the part's two heights */
    u16 org[3]; /* the cell record's position */
    s32 best = -0x7FFF;
    s32 k, mask;
    Bytes8 point;

    point = *(Bytes8 *)pos; /* snapshot first: the caller may pass scratchpad 0xBC, which overlaps 0xC0 by four bytes */
    *(Bytes8 *)MEMMAP_PTR(SCRATCHPAD(0xC0)) = point;
    k = Map_cells_around_point(MEMMAP_PTR(SCRATCHPAD(0xC0)), 0);
    func_8004B3C0((Vec3i *)vec);
    mask = ((func_8002FE74(cls) == 0) << 15) ^ 0x8000;
    if (k-- != 0) do {
        s16 *cp = &((s16 *)MEMMAP_PTR(SCRATCHPAD(0x118)))[k];
        s32 tile = Map_tile_by_index(*cp);

        if (tile <= 0) {
            if (*cp == Map_cell_index(MEMMAP_PTR(SCRATCHPAD(0xC0)))) {
                s32 h;
                s32 depth = tile & 0x6000;

                if (depth != 0) {
                    h = -((tile & 0x1F00) >> 1) - (depth >> 13) * 0x180;

                    h++;
                    h -= *(s16 *)MEMMAP_PTR(SCRATCHPAD(0x12C));

                    if (best < h) {
                        best = h;
                    }
                }
            }
        } else {
            Cell *rec = PS1_P(Cell, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x4C))) + tile;
            Chain *chain = PS1_KUSEG_P(Chain, rec->chain & PSX_TAG_ADDR_MASK);
            Box *ent;
            if (rec->flags & 0xFFF) {
                ent = PS1_P(Box, chain->primary);
            } else {
                ent = PS1_P(Box, chain->secondary);
            }
            org[0] = rec->x;
            org[1] = rec->y; /* PS1-layout */
            org[2] = rec->z; /* PS1-layout */
            if (ent->parts != 0) { /* PS1-layout: next part pointer at +8. */
                do {
                    Part *part = PS1_P(Part, ent->parts); /* PS1-layout */
                    u16 type = part->type; /* PS1-layout */

                    box[0] = org[0] + ent->x0;
                    box[1] = org[0] + ent->x1;
                    box[2] = org[2] + ent->z0;
                    box[3] = org[2] + ent->z1;
                    if (type < 0x100 && PS1_FN(BoxTestFn, D_8008AA24[(type & 0xF0) >> 4])(box, type) != 0) {

                        s32 cnt = ent->count; /* PS1-layout */

                        inner:
                        {
                            if (!(part->flags & mask)) { /* PS1-layout */
                                box[4] = org[1] + part->y0 - *(u16 *)MEMMAP_PTR(SCRATCHPAD(0x12E));
                                box[5] = org[1] + part->y1 - *(u16 *)MEMMAP_PTR(SCRATCHPAD(0x12C));
                                if (box[4] < *(s16 *)MEMMAP_PTR(SCRATCHPAD(0xC2)) && best < box[5]) {
                                    best = box[5];
                                }
                            }
                            part++;
                            cnt--;
                        }
                        if (cnt != 0) goto inner;
                    }
                    ent++;
                } while (ent->parts != 0); /* PS1-layout: next part pointer at +8. */
            }
        }
    } while (k-- != 0);
    return best;
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_80049470);
#endif

s32 func_800497CC(u8 *pos, s32 *vec, s32 dir, u32 arg3);

/* The wall probe of the record: func_800497CC for the position at +0x14, the vector whose address is stored at +0x78 (0 = none, which PS1_P keeps),
 * the direction ((+0x56 - ceiling + 0x200) >> 10) & 3 and the byte at +1, where the ceiling is the halfword +0x116 unless func_8002FE74 of that
 * byte is non-zero (then 0). */
s32 func_8004976C(u8 *rec) {
    s32 ceil;

    if (func_8002FE74(rec[1]) != 0) {
        ceil = 0;
    } else {
        ceil = *(s16 *)(rec + 0x116);
    }
    return func_800497CC(rec + 0x14, PS1_P(s32, *(u32 *)(rec + 0x78)), ((*(s16 *)(rec + 0x56) - ceil + 0x200) >> 10) & 3, rec[1]);
}

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked against the asm by hand and by make nonmatching-check and by the native test src/pc/functest/func_800497CC.c (pc_functest); the title-rung RAM compare (M7) is pending.
 * Not matched (docs/hard-m7-lane6.md): 110 differing lines, 1,076 vs 1,112 bytes, score 3,937 (m7-lane6big2; 172, 1,096 B, 7,771 before): the asm keeps 0x1F8000C0
 * in s8 for two of the result tests, does not sign-extend Map_tile_by_index's result, and keeps each result test's store apart where cc1 shares one. */
/* The wall probe, the sideways sibling of func_80048EA4 (same cell walk, box lists and parts; the point is copied to scratchpad 0xC0 the same way):
 * `dir` 0..3 picks the axis and the side (any other value tests no range, moves nothing, and still cuts every part). The result starts at -0x7FFF (dir 0 and 1) or 0x7FFF (dir 2 and 3). For each cell Map_cells_around_point lists
 * (last to first; a tile <= 0 has no boxes), each box whose range along the other axis holds the probe point (dir 0 and 2: x, halfword 0xC0 between
 * the box's x0 - [0x126] and x1 - [0x124]; dir 1 and 3: z, halfword 0xC4 against z0 - [0x12A] and z1 - [0x128], both strictly) is tested part by part (the parts func_80048EA4's
 * test selects: a part is skipped when its flag halfword has a bit outside `flip ^ 0x8000`, flip being 0x8000 when func_8002FE74(cls) is 0); each
 * surviving part is cut by func_8004A060 and, when the probe point's height (0xC2) lies strictly between the part's heights, moves the result:
 * dir 0 raises it to the box's z1 and dir 1 to its x1 (when above it and the box starts before the point on the other axis), dir 2 lowers it to the
 * box's z0 and dir 3 to its x0. The part list is walked with a do-while: a count of 0 would not stop. Returns the result.
 * The point is copied as one 8-byte unit (the asm's lwl / lwr into registers, then swl / swr): the one caller passes a player record's +0x14 in main RAM, never
 * the scratchpad; the test also passes scratchpad 0xBC, so the copy goes through a local snapshot. */
s32 func_800497CC(u8 *pos, s32 *vec, s32 dir, u32 cls) {
    s16 box[6];  /* x0, x1, z0, z1 of the box under test, then the part's two heights (the callee reads all six) */
    u16 org[3];  /* the cell record's position */
    s32 best = (dir & 2) ? 0x7FFF : -0x7FFF;
    s32 n, flip;
    Bytes8 point;

    point = *(Bytes8 *)pos; /* snapshot first: the test passes scratchpad 0xBC, which overlaps 0xC0 by four bytes */
    *(Bytes8 *)MEMMAP_PTR(SCRATCHPAD(0xC0)) = point;
    n = Map_cells_around_point(MEMMAP_PTR(SCRATCHPAD(0xC0)), 0);
    func_8004B3C0((Vec3i *)vec);
    flip = (func_8002FE74(cls) == 0) << 15;
    while (n-- != 0) {
        s16 cell = ((s16 *)MEMMAP_PTR(SCRATCHPAD(0x118)))[n];
        s32 tile = Map_tile_by_index(cell);

        if (tile > 0) {
            u8 *rec = PS1_P(u8, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x4C))) + tile * 0xC;
            u8 *ent = PS1_KUSEG_P(u8, *(u32 *)(rec + 8) & PSX_TAG_ADDR_MASK); /* PS1-layout; the masked address read through KUSEG, as the asm */

            if (*(u16 *)(rec + 6) & 0xFFF) {
                ent = PS1_P(u8, *(u32 *)(ent + 4));
            } else {
                ent = PS1_P(u8, *(u32 *)(ent + 8));
            }
            org[0] = *(u16 *)(rec + 0);
            org[1] = *(u16 *)(rec + 2);
            org[2] = *(u16 *)(rec + 4);
            for (; *(u32 *)(ent + 8) != 0; ent += 0x10) { /* PS1-layout */
                u8 *part;
                s32 cnt;
                u8 *q;

                box[0] = org[0] + *(u16 *)(ent + 0) - *(u16 *)MEMMAP_PTR(SCRATCHPAD(0x126));
                box[1] = org[0] + *(u16 *)(ent + 2) - *(u16 *)MEMMAP_PTR(SCRATCHPAD(0x124));
                box[2] = org[2] + *(u16 *)(ent + 4) - *(u16 *)MEMMAP_PTR(SCRATCHPAD(0x12A));
                box[3] = org[2] + *(u16 *)(ent + 6) - *(u16 *)MEMMAP_PTR(SCRATCHPAD(0x128));
                part = PS1_P(u8, *(u32 *)(ent + 8)); /* PS1-layout */
                switch (dir) {
                case 0:
                case 2:
                    if (*(s16 *)MEMMAP_PTR(SCRATCHPAD(0xC0)) > box[0] && *(s16 *)MEMMAP_PTR(SCRATCHPAD(0xC0)) < box[1]) {
                        break;
                    }
                    continue;
                case 1:
                case 3:
                    if (!(*(s16 *)MEMMAP_PTR(SCRATCHPAD(0xC4)) > box[2] && *(s16 *)MEMMAP_PTR(SCRATCHPAD(0xC4)) < box[3])) {
                        continue;
                    }
                    break;
                }
                cnt = *(s32 *)(ent + 0xC);
                q = part + 4;
                do {
                    if (!(*(u16 *)(q + 2) & (flip ^ 0x8000))) {
                        box[4] = org[1] + *(u16 *)(part + 0);
                        box[5] = org[1] + *(u16 *)(q - 2);
                        func_8004A060(box, *(u16 *)q);
                        if (box[4] < *(s16 *)MEMMAP_PTR(SCRATCHPAD(0xC2)) && *(s16 *)MEMMAP_PTR(SCRATCHPAD(0xC2)) < box[5]) {
                            switch (dir) {
                            case 0:
                                if (best < box[3] && *(s16 *)MEMMAP_PTR(SCRATCHPAD(0xC4)) > box[2]) {
                                    best = box[3];
                                }
                                break;
                            case 1:
                                if (best < box[1] && *(s16 *)MEMMAP_PTR(SCRATCHPAD(0xC0)) > box[0]) {
                                    best = box[1];
                                }
                                break;
                            case 2:
                                if (box[2] < best && *(s16 *)MEMMAP_PTR(SCRATCHPAD(0xC4)) < box[3]) {
                                    best = box[2];
                                }
                                break;
                            case 3:
                                if (box[0] < best && *(s16 *)MEMMAP_PTR(SCRATCHPAD(0xC0)) < box[1]) {
                                    best = box[0];
                                }
                                break;
                            }
                        }
                    }
                    q += 8;
                    part += 8;
                } while (--cnt != 0);
            }
        }
    }
    return best;
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_800497CC);
#endif

/* The collision probe of an actor record: func_80049C54 on the position at +0x14 and the saved position at +0x2C, with the vector the pointer at +0x78 names (C1) and the
 * byte +1 (the record's class). Returns its result. */
s32 func_80049C24(u8 *rec) {
    return func_80049C54(rec + 0x14, rec + 0x2C, PS1_P(s32, *(u32 *)(rec + 0x78)), rec[1]);
}

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked against the asm by hand and by make nonmatching-check and by the native test src/pc/functest/func_80049C54.c (pc_functest); the title-rung RAM compare (M7) is pending.
 * Not matched (docs/hard-m7-lane6.md): 29 differing lines at the asm's 1,036 B, score 160 (m7-lane6big3; 179 lines, 1,100 B, score 8,225 at 5b03b98c); what is left is register allocation of the box walk (the asm holds the entry in s4, its +8 in s1, the part
 * in s2 and the flag halfword in s5; cc1 swaps each pair). m7-mainsixteenth1: loading `part` before the box stores gives 15 differing lines, 1,028 B, score 320
 * (docs/hard-m7-mainsixteenth1.md); left: the header's masked address in s4 instead of a temp, and the `part` load hoisted.
 * m7-retry41m: `part` read after the four box stores (the asm's order): 1,036 / 1,036 B, 15 differing lines in place, score 90, all register choice
 * (the masked header in s4 instead of a temp, s1/s2 swapped for the list cursor and `part`). Every game caller passes main-RAM records or stack locals, never scratchpad 0xC0..0xCF; the test passes 0xBC, 0xC0 and 0xC4, so both 8-byte copies go through a snapshot. */
#define SP16(o) (*(s16 *)MEMMAP_PTR(SCRATCHPAD(o)))
#define SP32(o) (*(u32 *)MEMMAP_PTR(SCRATCHPAD(o)))
#define SPU16(o) (*(u16 *)MEMMAP_PTR(SCRATCHPAD(o)))

/* The move probe, the sibling of func_800497CC and func_80048EA4 (the same cell walk, box lists and parts): is the step from the point `pos` (8 bytes,
 * copied to scratchpad 0xC0) to the point `pos2` (8 bytes, copied to 0xC8) blocked? The step is refused at once: 0x80000000 when the x halfwords (or the z halfwords, 0xC4
 * and 0xCC) differ in the sign bit and the first one's magnitude is above 0x4000 (a jump across the world's wrap), 0x40000000 when the tile at the start point (Map_cell_tile) is 0.
 * Else the cells Map_cells_around_point lists (mode 1; func_8004B3C0 takes the vector `vec`, func_8002FE74 the class `cls`, whose flip is 0x8000 for class 0) are
 * walked from the last to the first: a tile <= 0 is a floor height (its bits 8..12, as func_80048EA4 reads them): the cell that holds the point blocks, returning the
 * tile's low 16 bits, when the point's height (halfword 0xC2) is above that floor, or (bits 13..14 non-zero) above the floor lowered by 0x180 per step of them;
 * a positive tile selects a 12-byte record (table at scratchpad 0x4C) and its box lists as in func_80048EA4: each box (x0 x1 z0 z1 added to the record's x and z, no
 * scratchpad offsets), taken when the table D_8008AA24 accepts its first part's type (< 0x100), runs its parts (a part is skipped when its flag halfword has a bit
 * outside `flip ^ 0x8000`; box[4], box[5] = the record's height + the part's two heights, cut by func_8004A060); the first part whose heights hold the point's height
 * strictly blocks, returning the tile's low 16 bits with the part's flag bits 0..3 above them. No cell blocks: 0. The part list is walked with a do-while (a count of 0 would not stop). */
s32 func_80049C54(u8 *pos, u8 *pos2, s32 *vec, u32 cls) {
    s16 box[6]; /* x0, x1, z0, z1 of the box under test, then the part's two heights (the callee reads all six) */
    u16 org[3]; /* the cell record's position */
    s32 n, flip;
    Bytes8 point;

    /* Each point through a snapshot, read just before its own store as the asm does: the test passes scratchpad 0xBC (overlapping 0xC0) for pos and
     * 0xC0 or 0xC4 for pos2 (pos2 then reads the first copy; 0xC4 also overlaps 0xC8). */
    point = *(Bytes8 *)pos;
    *(Bytes8 *)MEMMAP_PTR(SCRATCHPAD(0xC0)) = point;
    point = *(Bytes8 *)pos2;
    *(Bytes8 *)MEMMAP_PTR(SCRATCHPAD(0xC8)) = point;
    if ((SPU16(0xC0) ^ SPU16(0xC8)) & 0x8000) {
        if (abs((s16)SPU16(0xC0)) > 0x4000) {
            return (s32)(1u << 31); /* bit 31: the step crosses the world's wrap */
        }
    }
    if ((SPU16(0xC4) ^ SPU16(0xCC)) & 0x8000) {
        s32 m = (s16)SPU16(0xC4);

        if (m >= 0 ? m > 0x4000 : -m > 0x4000) {
            return (s32)(1u << 31); /* bit 31: the step crosses the world's wrap */
        }
    }
    if (Map_cell_tile((s16 *)MEMMAP_PTR(SCRATCHPAD(0xC0))) == 0) {
        return 0x40000000;
    }
    n = Map_cells_around_point(MEMMAP_PTR(SCRATCHPAD(0xC0)), 1);
    func_8004B3C0((Vec3i *)vec);
    flip = (func_8002FE74(cls) == 0) << 15;
    while (n-- != 0) {
        s16 *cell = &((s16 *)MEMMAP_PTR(SCRATCHPAD(0x118)))[n];
        s32 tile = Map_tile_by_index(*cell);

        if (tile <= 0) {
            if (*cell == Map_cell_index(MEMMAP_PTR(SCRATCHPAD(0xC0)))) {
                s32 floor = -((tile & 0x1F00) >> 1);
                s32 top = floor - 1;

                if (top - SP16(0x12E) < SP16(0xC2)) {
                    return tile & 0xFFFF;
                }
                if (tile & 0x6000) {
                    s32 low = floor - ((tile & 0x6000) >> 13) * 0x180 + 1;

                    if (SP16(0xC2) < low - SP16(0x12C)) {
                        return tile & 0xFFFF;
                    }
                }
            }
        } else {
            u8 *rec = PS1_P(u8, SP32(0x4C)) + tile * 0xC;
            /* first the record's list header (its address masked, read through KUSEG as the asm does), then the box list it names */
            u8 *ent = PS1_KUSEG_P(u8, *(u32 *)(rec + 8) & PSX_TAG_ADDR_MASK); /* PS1-layout */

            if (*(u16 *)(rec + 6) & 0xFFF) { /* PS1-layout */
                ent = PS1_P(u8, *(u32 *)(ent + 4)); /* PS1-layout */
            } else {
                ent = PS1_P(u8, *(u32 *)(ent + 8)); /* PS1-layout */
            }
            org[0] = *(u16 *)(rec + 0); /* PS1-layout */
            org[1] = *(u16 *)(rec + 2); /* PS1-layout */
            org[2] = *(u16 *)(rec + 4); /* PS1-layout */
            for (; *(u32 *)(ent + 8) != 0; ent += 0x10) { /* PS1-layout */
                u8 *part;
                u32 type;

                box[0] = org[0] + *(u16 *)(ent + 0); /* PS1-layout */
                box[1] = org[0] + *(u16 *)(ent + 2); /* PS1-layout */
                box[2] = org[2] + *(u16 *)(ent + 4); /* PS1-layout */
                box[3] = org[2] + *(u16 *)(ent + 6); /* PS1-layout */
                part = PS1_P(u8, *(u32 *)(ent + 8)); /* PS1-layout */
                type = *(u16 *)(part + 4); /* PS1-layout */
                if (type < 0x100 && PS1_FN(BoxTestFn, D_8008AA24[(type & 0xF0) >> 4])(box, type) != 0) {
                    s32 cnt = *(s32 *)(ent + 0xC); /* PS1-layout */

                    do { /* a part is 8 bytes: +0 and +2 the two heights, +4 the type, +6 the flag halfword */
                        u16 param = *(u16 *)(part + 6); /* PS1-layout */

                        if (!(param & (flip ^ 0x8000))) {
                            s32 c2;

                            box[4] = org[1] + *(u16 *)(part + 0); /* PS1-layout */
                            box[5] = org[1] + *(u16 *)(part + 2); /* PS1-layout */
                            func_8004A060(box, *(u16 *)(part + 4)); /* PS1-layout */
                            c2 = SP16(0xC2);
                            if (box[4] < c2 && c2 < box[5]) {
                                return (tile & 0xFFFF) | ((param & 0xF) << 16);
                            }
                        }
                        part += 8;
                    } while (--cnt != 0);
                }
            }
        }
    }
    return 0;
}
#undef SP16
#undef SP32
#undef SPU16
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_80049C54);
#endif

#ifdef NON_MATCHING
#define SPH(o) (*(s16 *)MEMMAP_PTR(SCRATCHPAD(o)))

/* One ramp (types 8..0xB, and 0x10..0x13 the same): the start height moved back by the slope over the cell's extent `d`, then the height at the
 * probe's distance `x` along the face, never below the start height; the marker when the far end is reached. Written out at each type, as the asm has it. */
#define RAMP(lo, hi, d, x, mark)              \
    den = (hi) - (lo);                        \
    a2 -= ((a3 - a2) * (d)) / den;            \
    q = a3 - a2;                              \
    t2 = a2 + (q * (x)) / den;                \
    if (t2 < start) {                         \
        t2 = start;                           \
    }                                         \
    if (den < q) {                            \
        t7 = mark;                            \
    }

/* Clips one face's box (halfwords: x0, x1, z0, z1, and the two heights box[4], box[5], the slope's ends along the face) against the probe point
 * (scratchpad 0xC0 x, 0xC4 z) and the cell's extent (scratchpad 0x124..0x12A): the type byte part_type picks the shape: 8..0xB / 0x10..0x13 the four
 * ramps (the height at the probe along one axis, never below the start height; the marker byte 1..4 says which, 0 when the far end is not reached), 0xC / 0xD
 * the two-sided ones (marker 2 or 1 / 3 or 4 by which half the probe lies in), 0xE the four-quadrant one (marker 1..4), 0x18..0x55 the diagonals
 * (marker 5..8, the height at the probe's distance along both axes from one corner, from the start or mirrored from the end). Types 8..0xB leave the
 * result in box[4], 0x10..0x13 in box[5], the diagonals and 0xC..0xE in box[4]; both heights then lose the cell's offsets (scratchpad 0x12E, 0x12C) and the marker goes to
 * scratchpad 0xFE. Any other type only subtracts the offsets and zeroes the marker.
 * FUNCTIONAL: 343 differing lines, 3112 B against 3116 B (score 2170; it was 21135 with 2600 B, the four ramps sharing one body). Residue: the
 * original keeps the type in t9 and the switch index in a1, which shifts every register after it (box t6, marker t7, result t2); measured: the
 * type as u8, u32 and s32, the switch on part_type or on part_type & 0xFF, the tail's range tests as compares, two declaration orders: none moves it. */
void func_8004A060(s16 *box, u16 part_type) {
    s32 type = part_type & 0xFF;
    s32 t0 = box[0];
    s32 t3 = box[1];
    s32 t4 = box[2];
    s32 t5 = box[3];
    s32 a2 = box[4];
    s32 a3 = box[5];
    s32 start = a2; /* the start height as read: a ramp moves a2 back */
    s32 t2 = 0;
    s32 t7 = 0;
    s32 x, den, h, q;
    u16 hw, off; /* the halfword being adjusted, the offset */

    switch (type) {
    case 0x8:
    case 0x10:
        RAMP(t4, t5, SPH(0x12A) - SPH(0x128), t5 - SPH(0xC4), 1);
        goto store_ramp;
    case 0x9:
    case 0x11:
        RAMP(t4, t5, SPH(0x12A) - SPH(0x128), SPH(0xC4) - t4, 2);
        goto store_ramp;
    case 0xA:
    case 0x12:
        RAMP(t0, t3, SPH(0x126) - SPH(0x124), SPH(0xC0) - t0, 3);
        goto store_ramp;
    case 0xB:
    case 0x13:
        RAMP(t0, t3, SPH(0x126) - SPH(0x124), t3 - SPH(0xC0), 4);
    store_ramp:
        box[4 + ((part_type >> 4) & 1)] = t2;
        break;
    case 0xC:
        den = t5 - t4;
        x = SPH(0xC4);
        t2 = (a2 + (a2 - a3)) - ((a3 - a2) * (SPH(0x12A) - SPH(0x128))) / den;
        h = a3 - t2;
        if (t4 + den / 2 < x) {
            box[4] = t2 + (h * (x - t4)) / den;
            if (box[4] < a2) {
                box[4] = a2;
            }
            t7 = 2;
        } else {
            box[4] = t2 + (h * (t5 - x)) / den;
            if (box[4] < a2) {
                box[4] = a2;
            }
            t7 = 1;
        }
        break;
    case 0xD:
        den = t3 - t0;
        x = SPH(0xC0);
        t2 = (a2 + (a2 - a3)) - ((a3 - a2) * (SPH(0x126) - SPH(0x124))) / den;
        h = a3 - t2;
        if (t0 + den / 2 < x) {
            box[4] = t2 + (h * (x - t0)) / den;
            if (box[4] < a2) {
                box[4] = a2;
            }
            t7 = 3;
        } else {
            box[4] = t2 + (h * (t3 - x)) / den;
            if (box[4] < a2) {
                box[4] = a2;
            }
            t7 = 4;
        }
        break;
    case 0xE: {
        s32 xm = SPH(0xC0);
        s32 zm = SPH(0xC4);
        s32 w = t3 - t0;
        s32 zd = t5 - t4;
        s32 zl = zm - t4;
        s32 zh = t5 - zm;
        s32 k;

        t2 = a2 + (a2 - a3);
        k = (xm < t0 + (zl * w) / zd) * 2;
        if (xm < t0 + (zh * w) / zd) {
            k |= 1;
        }
        switch (k) {
        case 0:
            box[4] = t2 + ((a3 - t2) * (xm - t0)) / w;
            if (w < a3 - a2) {
                t7 = 3;
            }
            break;
        case 1:
            box[4] = t2 + ((a3 - t2) * zh) / zd;
            if (zd < a3 - a2) {
                t7 = 1;
            }
            break;
        case 2:
            box[4] = t2 + ((a3 - t2) * zl) / zd;
            if (zd < a3 - a2) {
                t7 = 2;
            }
            break;
        case 3:
            box[4] = t2 + ((a3 - t2) * (t3 - xm)) / w;
            if (w < a3 - a2) {
                t7 = 4;
            }
            break;
        }
        break;
    }
    case 0x18:
    case 0x24:
        t7 = 5;
        box[4] = a2 + ((a3 - a2) * ((SPH(0xC0) - t0) + (t5 - SPH(0xC4)))) / (t3 - t0);
        break;
    case 0x25:
        t7 = 6;
        box[4] = a3 - ((a3 - a2) * ((SPH(0xC0) - t0) + (t5 - SPH(0xC4)))) / (t3 - t0);
        break;
    case 0x19:
    case 0x34:
        t7 = 7;
        box[4] = a2 + ((a3 - a2) * ((t3 - SPH(0xC0)) + (t5 - SPH(0xC4)))) / (t3 - t0);
        break;
    case 0x35:
        t7 = 8;
        box[4] = a3 - ((a3 - a2) * ((t3 - SPH(0xC0)) + (t5 - SPH(0xC4)))) / (t3 - t0);
        break;
    case 0x1A:
    case 0x44:
        t7 = 8;
        box[4] = a2 + ((a3 - a2) * ((SPH(0xC0) - t0) + (SPH(0xC4) - t4))) / (t3 - t0);
        break;
    case 0x45:
        t7 = 7;
        box[4] = a3 - ((a3 - a2) * ((SPH(0xC0) - t0) + (SPH(0xC4) - t4))) / (t3 - t0);
        break;
    case 0x1B:
    case 0x54:
        t7 = 6;
        box[4] = a2 + ((a3 - a2) * ((t3 - SPH(0xC0)) + (SPH(0xC4) - t4))) / (t3 - t0);
        break;
    case 0x55:
        t7 = 5;
        box[4] = a3 - ((a3 - a2) * ((t3 - SPH(0xC0)) + (SPH(0xC4) - t4))) / (t3 - t0);
        break;
    default:
        break;
    }
    hw = (u16)box[4] - (u16)SPH(0x12E);
    box[4] = hw;
    /* box[5] and the offset are read before the marker's store, as the asm (the box can lie on the scratchpad's 0xFC..0xFF) */
    hw = (u16)box[5];
    off = (u16)SPH(0x12C);
    PS1_ORDER();
    *(s8 *)MEMMAP_PTR(SCRATCHPAD(0xFE)) = t7;
    box[5] = hw - off;
}
#undef RAMP
#undef SPH
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_8004A060);
#endif

/* The bounce of a speed vector by a hit mask (the caller's func_8004B414 result): x/y/z are the halfwords at +0/+2/+4. The x group is the mask bits 0x300 (0x100: the
 * sign is turned negative), the z group 0xC00 (0x400), the y group 0x3000 (0x1000); each group sets x/z/y to its absolute value, negated when its bit says so; with the x and z groups
 * together the two speeds are exchanged (x from |z|, z from |x|, both from the copy of the vector). Returns 1 when any group was set. */
#ifdef NON_MATCHING
/* FUNCTIONAL: not matched (docs/hard-m7-retry31a.md): 5 differing lines, 488 / 508 B: the target keeps a `negu` per arm where cc1 shares the
 * negate-and-store tails; the both-groups case is its own branch and the x and z groups follow in its else (the asm's layout). */
s32 func_8004AC8C(SVECTOR *spd, s32 mask) {
    SVECTOR v;
    s32 hit = 0;
    s32 x;

    if ((mask & 0x300) && (mask & 0xC00)) {
        hit = 1;
        v = *spd;
        if (mask & 0x100) {
            if (mask & 0x400) {
                x = v.vz;
                if (x < 0) {
                    x = -x;
                }
                x = -x;
                spd->vx = x;
                x = v.vx;
                if (x < 0) {
                    x = -x;
                }
                x = -x;
                spd->vz = x;
            } else {
                x = v.vz;
                if (x < 0) {
                    x = -x;
                }
                x = -x;
                spd->vx = x;
                x = v.vx;
                if (x < 0) {
                    x = -x;
                }
                spd->vz = x;
            }
        } else if (mask & 0x400) {
            x = v.vz;
            if (x < 0) {
                x = -x;
            }
            spd->vx = x;
            x = v.vx;
            if (x < 0) {
                x = -x;
            }
            x = -x;
            spd->vz = x;
        } else {
            x = v.vz;
            if (x < 0) {
                x = -x;
            }
            spd->vx = x;
            x = v.vx;
            if (x < 0) {
                x = -x;
            }
            spd->vz = x;
        }
    } else {
        if (mask & 0x300) {
            hit = 1;
            if (mask & 0x100) {
                x = spd->vx;
                if (x < 0) {
                    x = -x;
                }
                x = -x;
                spd->vx = x;
            } else {
                x = spd->vx;
                if (x < 0) {
                    x = -x;
                }
                spd->vx = x;
            }
        }
        if (mask & 0xC00) {
            hit = 1;
            if (mask & 0x400) {
                x = spd->vz;
                if (x < 0) {
                    x = -x;
                }
                x = -x;
                spd->vz = x;
            } else {
                x = spd->vz;
                if (x < 0) {
                    x = -x;
                }
                spd->vz = x;
            }
        }
    }
    if (mask & 0x3000) {
        hit = 1;
        if (mask & 0x1000) {
            x = spd->vy;
            if (x < 0) {
                x = -x;
            }
            x = -x;
            spd->vy = x;
        } else {
            x = spd->vy;
            if (x < 0) {
                x = -x;
            }
            spd->vy = x;
        }
    }
    return hit;
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_8004AC8C);
#endif

/* Reflects a 12-bit angle (0x1000 to the turn) in place by the flag bits. With 0x100 or 0x200 set: 0x100 reflects an angle in 0x401..0xBFF, 0x200 one outside 0x400..0xC00, to 0x1000 - angle.
 * With 0x400 or 0x800 set: 0x400 reflects an angle above 0x800 to 0x1800 - angle, 0x800 one below 0x800 to 0x800 - angle. Returns 1 when any of the bits 0xF00 was set, else 0. */
s32 func_8004AE88(u16 *angle, s32 flags) {
    s32 a = *angle & 0xFFF;
    s32 changed = 0;

    if (flags & 0x300) {
        changed = 1;
        if (flags & 0x100) {
            if ((u32)(a - 0x401) < 0x7FF) {
                a = 0x1000 - a;
            }
        } else {
            if ((u32)(a - 0x400) >= 0x801) {
                a = 0x1000 - a;
            }
        }
    }
    if (flags & 0xC00) {
        changed = 1;
        if (flags & 0x400) {
            if (a >= 0x801) {
                a = 0x1800 - a;
            }
        } else if (a < 0x800) {
            a = 0x800 - a;
        }
    }
    *angle = a;
    return changed;
}

extern s8 D_800B5224[]; /* a flag byte (outside the gp window) */

#ifdef NON_MATCHING
/* FUNCTIONAL: not matched (docs/hard-m7-retry31a.md): 54 differing lines (size 728 vs 696) through the snapshot of the point, which the asm makes in
 * registers (both words loaded before either store) and cc1 builds on the stack; the direct block copy came to 12 lines (the box cursor and the part
 * pointer in s2/s1 where the asm has s1/s2) but is UB when the source overlaps 0xC0..0xC7, as the functest's 0xBC source does (m7-retry31afix).
 * The farm permuter's only match wraps the box loop in `do {} while (0)` (refused); equivalence test: src/pc/functest/func_8004AF28.c. */
/* The collision probe of a point (8 bytes at pos, copied to scratchpad 0xC0): clears the scratchpad words 0x124, 0x128, 0x12C, then walks the cells
 * Map_cells_around_point lists (the halfwords from 0x118, last to first). A cell with a tile at or below 0 is a flat floor: when it is the cell of the point
 * and the point's y (0xC2) equals the floor height ~((tile & 0x1F00) >> 1) minus the offset at 0x12E, the result is 0. A tile above 0 selects a record of the
 * table at scratchpad 0x4C (the origin in its first three halfwords, a list of boxes of 0x10 bytes, each with a part list); a box whose test
 * (D_8008AA24 by the high nibble of the first part's type, called with the box and the type) accepts runs func_8004A060 on each of its parts, and a part
 * with the flag 0x4000 in its halfword at +6, while D_800B5224 is 0 and the scratchpad byte 0xFE is not, ends the walk with that byte as the result.
 * Otherwise 0. */
s32 func_8004AF28(SVECTOR *pos) {
    typedef struct {u16 x, y, z, flags; u32 chain;} Cell;
    typedef struct {u16 y0, y1, type, flags;} Part;
    typedef struct {u16 x0, x1, z0, z1; u32 parts; s32 count;} Box;
    typedef struct {u32 header, primary, secondary;} Chain;
    PS1_LAYOUT(Cell, 12);
    PS1_LAYOUT(Part, 8);
    PS1_LAYOUT(Box, 16);
    PS1_LAYOUT(Chain, 12);
    s16 box[6];
    u16 org[3];
    s32 n;
    Bytes8 point;

    point = *(Bytes8 *)pos; /* snapshot: both words read before either store (lwl/lwr x4, then two sw), so a source overlapping 0xC0 is copied whole */
    *(Bytes8 *)MEMMAP_PTR(SCRATCHPAD(0xC0)) = point;
    n = Map_cells_around_point((SVECTOR *)MEMMAP_PTR(SCRATCHPAD(0xC0)), 0);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x124)) = 0;
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x128)) = 0;
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x12C)) = 0;
    while (n-- != 0) {
        s32 tile = Map_tile_by_index(((s16 *)MEMMAP_PTR(SCRATCHPAD(0x118)))[n]);

        if (tile <= 0) {
            s32 cell = ((s16 *)MEMMAP_PTR(SCRATCHPAD(0x118)))[n];

            if (cell == Map_cell_index((s16 *)MEMMAP_PTR(SCRATCHPAD(0xC0))) &&
                *(s16 *)MEMMAP_PTR(SCRATCHPAD(0xC2)) == ~((tile & 0x1F00) >> 1) - *(s16 *)MEMMAP_PTR(SCRATCHPAD(0x12E))) {
                return 0;
            }
        } else {
            Cell *rec = PS1_P(Cell, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x4C))) + tile;
            /* PS1-layout: chain slots +4/+8; boxes have parts +8, count +12, stride 16. */
            Chain *chain = PS1_KUSEG_P(Chain, rec->chain & PSX_TAG_ADDR_MASK);
            Box *ent;
            if (rec->flags & 0xFFF) {
                ent = PS1_P(Box, chain->primary);
            } else {
                ent = PS1_P(Box, chain->secondary);
            }
            org[0] = rec->x;
            org[1] = rec->y;
            org[2] = rec->z;
            if (ent->parts != 0) {
                do {
                    Part *part;
                    u16 type;

                    box[0] = org[0] + ent->x0;
                    box[1] = org[0] + ent->x1;
                    box[2] = org[2] + ent->z0;
                    box[3] = org[2] + ent->z1;
                    part = PS1_P(Part, ent->parts); /* PS1-layout */
                    type = part->type;
                    if (PS1_FN(BoxTestFn, D_8008AA24[(type & 0xF0) >> 4])(box, type) != 0) {
                        s32 cnt = ent->count;

                        do {
                            box[4] = org[1] + part->y0;
                            box[5] = org[1] + part->y1;
                            func_8004A060(box, part->type);
                            if ((part->flags & 0x4000) && D_800B5224[0] == 0 && *(s8 *)MEMMAP_PTR(SCRATCHPAD(0xFE)) != 0) {
                                return *(s8 *)MEMMAP_PTR(SCRATCHPAD(0xFE));
                            }
                            part++;
                        } while (--cnt != 0);
                    }
                    ent++;
                } while (ent->parts != 0);
            }
        }
    }
    return 0;
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_8004AF28);
#endif

/* Lists the collision-grid cells under the four corners of the square around the point (vx, vz) of `pos` into the halfword list at
 * scratchpad 0x118 (cell = x + z * the grid width; grid origin bytes 0x40 / 0x41, size halfwords 0x44 / 0x46). A cell is listed when its
 * tile is nonzero or `list_empty` is set, unless a listed cell has the same positive tile; a corner outside the grid ends the scan.
 * Returns the number of cells listed. */
s32 Map_cells_around_point(SVECTOR *pos, s32 list_empty) {
    u16 off[4][2]; /* x and z offsets of the four corners */
    s16 *list;
    s32 count;
    s32 k;
    off[0][0] = off[2][0] = 0x8000;
    off[0][1] = off[1][1] = 0x8000;
    /* pos->vx read again in the loop: an s16 local costs 39 lines, 480 -> 492 B */
    if ((pos->vx & 0x1FF) >= 0x101) {
        off[1][0] = off[3][0] = 0x8200;
    } else {
        off[1][0] = off[3][0] = 0x7E00;
    }
    /* pos->vz likewise: an s16 local costs 41 lines, 480 -> 492 B */
    if ((pos->vz & 0x1FF) >= 0x101) {
        off[2][1] = off[3][1] = 0x8200;
    } else {
        off[2][1] = off[3][1] = 0x7E00;
    }
    count = 0;
    for (k = 0, list = MEMMAP_PTR(SCRATCHPAD(0x118)); k < 4; k++) {
        u32 cx = ((pos->vx + off[k][0]) >> 9) - *(u8 *)MEMMAP_PTR(SCRATCHPAD(0x40));
        u32 cz;
        s32 cell, tile, dup, j;

        if (cx >= *(u16 *)MEMMAP_PTR(SCRATCHPAD(0x44))) {
            break;
        }
        cz = ((pos->vz + off[k][1]) >> 9) - *(u8 *)MEMMAP_PTR(SCRATCHPAD(0x41));
        if (cz >= *(u16 *)MEMMAP_PTR(SCRATCHPAD(0x46))) {
            break;
        }
        cell = cx + cz * *(u16 *)MEMMAP_PTR(SCRATCHPAD(0x44));
        tile = Map_tile_by_index(cell);
        if (tile != 0 || list_empty != 0) {
            dup = 0;
            for (j = 0; j < count; j++) {
                if (tile > 0 && tile == Map_tile_by_index(list[j])) {
                    dup = 1;
                    break;
                }
            }
            if (dup == 0) {
                list[count] = cell;
                count++;
            }
        }
    }
    return count;
}

/* Copies the vector vec (x, y, z) to the words at scratchpad 0x124, 0x128 and 0x12C, which the box tests of func_80048EA4 and func_800497CC read as halfwords;
 * with NULL they are cleared. */
void func_8004B3C0(Vec3i *vec) {
    if (vec != NULL) {
        s32 component = vec->x;
        *(s32 *)MEMMAP_PTR(SCRATCHPAD(0x124)) = component;
        component = vec->y;
        *(s32 *)MEMMAP_PTR(SCRATCHPAD(0x128)) = component;
        component = vec->z;
        *(s32 *)MEMMAP_PTR(SCRATCHPAD(0x12C)) = component;
        return;
    }
    *(s32 *)MEMMAP_PTR(SCRATCHPAD(0x124)) = 0;
    *(s32 *)MEMMAP_PTR(SCRATCHPAD(0x128)) = 0;
    *(s32 *)MEMMAP_PTR(SCRATCHPAD(0x12C)) = 0;
}

s32 func_8004B6AC(SVECTOR *pos, SVECTOR *dst, s32 mode, u32 flag);

extern s32 D_80098AC4[]; /* the probe's height: the +4 word of the vector D_80098AC0, declared where Contact_probe_floor uses it */
#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked against the asm by hand and by make nonmatching-check and by the native test src/pc/functest/func_8004B414.c (pc_functest: literal truth-table rows, each also run through a model of the asm on the same input, and random records, on the production callee chain func_8004B3C0, func_8002FE74, func_8004B6AC, func_8004BDC8 and the box tests: the result bits 0x300, 0xC00 and 0x3000 alone and combined); a match attempt (the near-match of docs/hard.md: the second read of each scratchpad halfword only reloads through a volatile first read, 18 differing lines at best here, then the permuter in an earlier session: score 200) stays open. */
/* The position update of an actor record after its collision move: func_8004B6AC moves the working position of the record's (x, y, z) at +0x14
 * towards the saved one at +0x2C (the mode byte +0x74; `flag` 0x8000 for the record class zero, byte +1 below 0x10; the vector at the PS1 address in +0x78, or none,
 * gives the offsets func_8004B3C0 puts in the scratchpad). A positive result r says which axes moved (0x300 x, 0xC00 z, 0x3000 y): each one
 * is copied from the working position (scratchpad 0xC0, 0xC4, 0xC2) into the record's halfword and its 16.16 word (+0x1C, +0x24, +0x20), and the
 * mode byte takes the scratchpad's byte 0xF6 unless it is 2. A negative result (the move did not settle) puts the record back at the saved
 * position: with the class zero, also clearing +0x44, +0x48 and, when the mode byte was not 0, the mode byte and +0x46 and taking the height from +0x2E / +0x38;
 * otherwise only the copy (the four words +0x34.. into +0x1C..). Returns r. The record is accessed at raw byte offsets. */
/* PS1-layout */
#define SPAD16(off) (*(u16 *)MEMMAP_PTR(SCRATCHPAD(off)))
#define SPAD16S(off) (*(s16 *)MEMMAP_PTR(SCRATCHPAD(off)))
#define SPAD8(off) (*(u8 *)MEMMAP_PTR(SCRATCHPAD(off)))

s32 func_8004B414(u8 *rec) {
    u32 vec = *(u32 *)(rec + 0x78);
    u32 flag;
    s32 r;

    func_8004B3C0(vec != 0 ? PS1_P(Vec3i, vec) : NULL);
    flag = (func_8002FE74(rec[1]) == 0) << 15;
    r = func_8004B6AC((SVECTOR *)(rec + 0x14), (SVECTOR *)(rec + 0x2C), *(s8 *)(rec + 0x74), flag);
    if (r == 0) {
        return r;
    }
    if (r > 0) {
        if (r & 0x300) {
            *(u16 *)(rec + 0x14) = SPAD16(0xC0);
            *(s32 *)(rec + 0x1C) = SPAD16S(0xC0) << 16;
        }
        if (r & 0xC00) {
            *(u16 *)(rec + 0x18) = SPAD16(0xC4);
            *(s32 *)(rec + 0x24) = SPAD16S(0xC4) << 16;
        }
        if (r & 0x3000) {
            *(u16 *)(rec + 0x16) = SPAD16(0xC2);
            *(s32 *)(rec + 0x20) = SPAD16S(0xC2) << 16;
        }
        if (*(s8 *)(rec + 0x74) != 2) {
            rec[0x74] = SPAD8(0xF6);
        }
        return r;
    }
    if (flag != 0) {
        s32 mode = *(s8 *)(rec + 0x74);
        s32 w34 = *(s32 *)(rec + 0x34), w3C = *(s32 *)(rec + 0x3C);
        u16 h2C = *(u16 *)(rec + 0x2C), h30 = *(u16 *)(rec + 0x30);

        *(u16 *)(rec + 0x48) = 0;
        *(u16 *)(rec + 0x44) = 0;
        *(u16 *)(rec + 0x14) = h2C;
        *(u16 *)(rec + 0x18) = h30;
        *(s32 *)(rec + 0x1C) = w34;
        *(s32 *)(rec + 0x24) = w3C;
        if (mode != 0) {
            rec[0x74] = 0;
            *(u16 *)(rec + 0x46) = 0;
            *(u16 *)(rec + 0x16) = *(u16 *)(rec + 0x2E);
            *(s32 *)(rec + 0x20) = *(s32 *)(rec + 0x38);
        }
    } else {
        *(SVECTOR *)(rec + 0x14) = *(SVECTOR *)(rec + 0x2C);
        *(s32 *)(rec + 0x1C) = *(s32 *)(rec + 0x34);
        *(s32 *)(rec + 0x20) = *(s32 *)(rec + 0x38);
        *(s32 *)(rec + 0x24) = *(s32 *)(rec + 0x3C);
        *(s32 *)(rec + 0x28) = *(s32 *)(rec + 0x40);
    }
    return r;
}

#undef SPAD16
#undef SPAD16S
#undef SPAD8
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_8004B414);
#endif

/* The collision move of a stage effect record's position (224 bytes): sets the box-test vector from `tab` (func_8004B3C0), then func_8004B6AC moves `dst` against the stage from `src`. A positive answer takes the corrected
 * x (0x300 bits), z (0xC00) and y (0x3000) from the working position in the scratchpad (0xC0, 0xC4, 0xC2) into `dst`; a negative answer puts `src` back. The result is the answer. */
s32 func_8004B5CC(StgPos *dst, StgPos *src, s32 mode, void *tab) {
    s32 r;

    func_8004B3C0((Vec3i *)tab);
    r = func_8004B6AC((SVECTOR *)dst, (SVECTOR *)src, mode, 0);
    if (r != 0) {
        if (r > 0) {
            if (r & 0x300) {
                dst->x = *(u16 *)MEMMAP_PTR(SCRATCHPAD(0xC0));
            }
            if (r & 0xC00) {
                dst->z = *(u16 *)MEMMAP_PTR(SCRATCHPAD(0xC4));
            }
            if (r & 0x3000) {
                dst->y = *(u16 *)MEMMAP_PTR(SCRATCHPAD(0xC2));
            }
        } else {
            *dst = *src;
        }
    }
    return r;
}

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked against the asm by hand and by make nonmatching-check and by the native test src/pc/functest/func_8004B6AC.c (pc_functest: 48 truth-table rows and random scenes against a model of the asm walk, on the production callees Map_cells_around_point, Map_tile_by_index, Map_cell_index and func_8004BDC8 (its asm model, bdmodel.h, in the walk's model) behind the real box tests func_8004E304 at the table's indices 0 and 1: BDC8's arguments, its nonzero result, the adjustment's additions of 0x106/0x108/0x10A and the shifts of nonzero corrections are covered; the box tests at indices 2..7 are not reached by the scenes); a match attempt (20 minutes: the plain scratchpad form compiles to 1,740 bytes against 1,820, frame 0x80 against 0x70, cc1 keeps the addresses of 0xD2 and 0xC2 in stack slots; volatile accesses 1,988 bytes) was not close; m7-lane6big5 brought it to 1,840 of 1,820 bytes, docs/hard-m7-lane6.md; m7-lane6big6
 * from 237 differing lines, score 8,243 to 168 lines, 1,824 bytes, score 5,278 (tools/diff.py --nonmatching): the passes and the cells as the asm's gotos (a cell loop
 * written as a for or a do-while 1,844 bytes, 5,965), `flag ^ 0x8000` once per pass, the part's top read at part + 2, the adjustment written out plainly (in one block
 * with its reads first 5,588). The residue: cc1 keeps the addresses of 0xC2, 0xD2 and 0xC4 in registers across the function (the asm builds each access from lui; y read
 * at each test, the deltas as s16 or the cell and tile declared at the top: no change). m7-bigcodegen3b: typed cell, chain, box and part records
 * bring the linked comparison from 138 to 128 differing lines (score 2835 to 2660) and from 1824 to the expected 1820 B. */
/* The collision move of an actor: pushes the working position (the 8 bytes at `pos` copied to scratchpad 0xC0, x y z) out of the floor, ceiling and
 * boxes of the cells around it (Map_cells_around_point lists them; the target position `dst` is copied to 0xC8 and the byte `mode` to 0xF6). A pass visits the cells
 * from the last listed to the first: a cell with a height tile (tile <= 0, only the cell Map_cell_index names for the point) lowers y to the
 * ceiling it encodes (bits 8..12, relative to the offset at 0x12E; resets the byte at 0xF6 when the move was upward, i.e. the delta at 0xD2 is
 * positive) or raises it above the floor its bits 13..14 add (relative to 0x12C), and ends the pass; a cell with a record (tile > 0) walks its boxes
 * (as func_80048EA4 does; `flag` bit 15 set lets every part through, clear skips the parts whose halfword +6 has bit 15): a part of type < 0x100
 * whose box test (D_8008AA24 by the high nibble of the type, called with the box and the type) accepts is handed to func_8004BDC8, which puts its
 * correction in the scratchpad halfwords 0x100..0x10A and 0x10C..0x110 and returns nonzero to end the pass. After a pass that moved something the
 * corrections are applied to x, y, z (0x106, 0x108, 0x10A) and shifted down (0x100.. into 0x106.., 0x10C.. into 0x112..), up to 9 passes (the 9th
 * returns 0x80000000). `moved` keeps its value across passes and cells that do not assign it (a tile > 0 cell without boxes). With nothing moved
 * the result is 0 for an unchanged position, else the axes `pos` differs from the working position (0xC0, 0xC2, 0xC4) in: 0x100/0x200 (`pos` x above/below),
 * 0x400/0x800 (z), 0x1000/0x2000 (y), plus 1..6 for the dominant one (1 2 x, 3 4 z, 5 6 y). */

#define SPAD16(off) (*(u16 *)MEMMAP_PTR(SCRATCHPAD(off)))
#define SPAD16S(off) (*(s16 *)MEMMAP_PTR(SCRATCHPAD(off)))
#define SPAD8(off) (*(u8 *)MEMMAP_PTR(SCRATCHPAD(off)))

#define B6_ABS(x) ((x) < 0 ? -(x) : (x))

s32 func_8004B6AC(SVECTOR *pos, SVECTOR *dst, s32 mode, u32 flag) {
    typedef struct { u16 x, y, z, flags; u32 chain; } Cell;
    typedef struct { u32 tag, normal, alternate; } Chain;
    typedef struct { u16 x0, x1, z0, z1; u32 parts; s32 count; } Box;
    typedef struct { u16 y0, y1, type, flags; } Part;
    PS1_LAYOUT(Cell, 12);
    PS1_LAYOUT(Chain, 12);
    PS1_LAYOUT(Box, 16);
    PS1_LAYOUT(Part, 8);
    u16 org[3];
    s16 box[6];
    s32 pass = 0;
    s32 moved = 0;
    s32 n, k;
    s32 dx, dy, dz, ret;

    SPAD8(0xFF) = 0;
    *(SVECTOR *)MEMMAP_PTR(SCRATCHPAD(0xC8)) = *dst;
    *(SVECTOR *)MEMMAP_PTR(SCRATCHPAD(0xC0)) = *pos;
    SPAD8(0xF6) = mode;
    SPAD16(0x100) = 0;
    SPAD16(0x102) = 0;
    SPAD16(0x104) = 0;
    SPAD16(0x106) = 0;
    SPAD16(0x108) = 0;
    SPAD16(0x10A) = 0;
    SPAD16(0x10C) = 0;
    SPAD16(0x10E) = 0;
    SPAD16(0x110) = 0;
    SPAD16(0x112) = 0;
    SPAD16(0x114) = 0;
    SPAD16(0x116) = 0;
    SPAD16(0xD8) = SPAD16(0xC0) - SPAD16(0xC8);
    SPAD16(0xDA) = SPAD16(0xC2) - SPAD16(0xCA);
    SPAD16(0xDC) = SPAD16(0xC4) - SPAD16(0xCC);
    n = Map_cells_around_point((SVECTOR *)MEMMAP_PTR(SCRATCHPAD(0xC0)), 0);
retry: /* a pass over the cells; after a hit the corrections move on and the next pass starts */
    if (n != 0) {
        u32 skip = flag ^ 0x8000;

        k = n - 1;
    next_cell: /* the cells Map_cells_around_point listed, the last first */
        {
            {
                s16 *cell_slot = &((s16 *)MEMMAP_PTR(SCRATCHPAD(0x118)))[k];
                s32 cell, tile;

                const SVECTOR *current = MEMMAP_PTR(SCRATCHPAD(0xC0));
                const SVECTOR *target = MEMMAP_PTR(SCRATCHPAD(0xC8));
                u16 *correction = MEMMAP_PTR(SCRATCHPAD(0xD0));

                correction[0] = current->vx - target->vx;
                correction[1] = current->vy - target->vy;
                correction[2] = current->vz - target->vz;
                cell = *cell_slot;
                tile = Map_tile_by_index(cell);
                if (tile <= 0) {
                    moved = 0;
                    if (cell == Map_cell_index((s16 *)MEMMAP_PTR(SCRATCHPAD(0xC0)))) {
                        s32 top = -((tile & 0x1F00) >> 1);
                        s32 top1 = top - 1; /* kept apart: cc1 folds (top - 1) - h into top - (h + 1) */
                        s32 lim = top1 - SPAD16S(0x12E);
                        s32 y = SPAD16S(0xC2);

                        if (lim < y) {
                            SPAD16(0x106) = 0;
                            SPAD16(0x108) = 0;
                            SPAD16(0x10A) = 0;
                            SPAD16(0xC2) = lim;
                            moved = 1;
                            if (SPAD16S(0xD2) > 0) {
                                SPAD8(0xF6) = 0;
                            }
                            goto pass_end;
                        }
                        if (tile & 0x6000) {
                            lim = top - ((tile & 0x6000) >> 13) * 0x180 + 1;
                            lim -= SPAD16S(0x12C);
                            if (y < lim) {
                                SPAD16(0x106) = 0;
                                SPAD16(0x108) = 0;
                                SPAD16(0x10A) = 0;
                                SPAD16(0xC2) = lim;
                                moved = 1;
                                goto pass_end;
                            }
                        }
                    }
                } else {
                    Cell *rec = PS1_P(Cell, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x4C))) + tile;
                    Chain *chain = PS1_KUSEG_P(Chain, rec->chain & PSX_TAG_ADDR_MASK);
                    Box *ent;

                    if (rec->flags & 0xFFF) {
                        ent = PS1_P(Box, chain->normal);
                    } else {
                        ent = PS1_P(Box, chain->alternate);
                    }
                    org[0] = rec->x;
                    org[1] = rec->y;
                    org[2] = rec->z;
                    if (ent->parts != 0) {
                        do {
                            Part *part;
                            u32 type;
                            s32 res;

                            box[0] = org[0] + ent->x0;
                            box[1] = org[0] + ent->x1;
                            box[2] = org[2] + ent->z0;
                            box[3] = org[2] + ent->z1;
                            part = PS1_P(Part, ent->parts);
                            type = part->type;
                            if (type >= 0x100) {
                                moved = 0;
                            } else {
                                res = PS1_FN(BoxTestFn, D_8008AA24[(type & 0xF0) >> 4])(box, type);
                                if (res == 0) {
                                    moved = 0;
                                } else {
                                    s32 cnt = ent->count;

                                    do {
                                        if (!((part->flags & skip) & 0x8000)) {
                                            box[4] = org[1] + part->y0;
                                            box[5] = org[1] + part->y1;
                                            moved = func_8004BDC8(box, part->type, res);
                                            if (moved != 0) {
                                                goto adjust;
                                            }
                                        }
                                        part++;
                                    } while (--cnt != 0);
                                }
                            }
                            ent++;
                        } while (ent->parts != 0);
                    }
                }
            }
        }
        if (k-- != 0) {
            goto next_cell;
        }
    }
pass_end:
    if (moved != 0) {
    adjust:
        {
            u16 *current = MEMMAP_PTR(SCRATCHPAD(0xC0));
            const u16 *correction = MEMMAP_PTR(SCRATCHPAD(0x106));

            current[0] += correction[0];
            current[2] += correction[2];
            current[1] += correction[1];
        }
        SPAD16(0x106) = SPAD16(0x100);
        SPAD16(0x108) = SPAD16(0x102);
        SPAD16(0x10A) = SPAD16(0x104);
        SPAD16(0x112) = SPAD16(0x10C);
        SPAD16(0x114) = SPAD16(0x10E);
        SPAD16(0x116) = SPAD16(0x110);
        SPAD16(0x100) = 0;
        SPAD16(0x102) = 0;
        SPAD16(0x104) = 0;
        SPAD16(0x10C) = 0;
        SPAD16(0x10E) = 0;
        SPAD16(0x110) = 0;
        if (pass++ < 8) {
            goto retry;
        }
        return -0x7FFFFFFF - 1; /* 0x80000000 */
    }
    dx = pos->vx - SPAD16S(0xC0);
    dz = pos->vz - SPAD16S(0xC4);
    dy = pos->vy - SPAD16S(0xC2);
    if (dx == 0 && dz == 0 && dy == 0) {
        return 0;
    }
    /* the dominant axis */
    if (B6_ABS(dx) > B6_ABS(dz) && B6_ABS(dx) > B6_ABS(dy)) {
        ret = dx > 0 ? 1 : 2;
    } else if (B6_ABS(dz) > B6_ABS(dy)) {
        ret = dz > 0 ? 3 : 4;
    } else {
        ret = dy > 0 ? 5 : 6;
    }
    if (dx != 0) {
        ret |= dx > 0 ? 0x100 : 0x200;
    }
    if (dz != 0) {
        ret |= dz > 0 ? 0x400 : 0x800;
    }
    if (dy != 0) {
        ret |= dy > 0 ? 0x1000 : 0x2000;
    }
    return ret;
}

#undef SPAD16
#undef SPAD16S
#undef SPAD8
#undef B6_ABS
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_8004B6AC);
#endif

#ifdef NON_MATCHING
/* FUNCTIONAL: the literal rows and independent asm model in func_8004BDC8.c
 * check each box-part shape, scratchpad writes and the real contact callees.
 * The low type byte selects walls, floors, slopes or ramps; the result reports
 * contact. Division traps retain the original's restricted input domain. */
s32 func_8004F44C(s16 *pos, s16 *pos2, s32 flags);
s32 func_8004F8BC(s16 *pos, s16 *dst, s32 edge_sel);
s32 func_8004FBE8(s16 *pos, s16 *dst, s32 edge_sel);
s32 func_8004FF14(s16 *pos, s32 mode);
s32 func_800501E8(s16 *pos, s32 mode);

#define SPAD16(off) (*(u16 *)MEMMAP_PTR(SCRATCHPAD(off)))
#define SPAD16S(off) (*(s16 *)MEMMAP_PTR(SCRATCHPAD(off)))
#define SPAD8(off) (*(u8 *)MEMMAP_PTR(SCRATCHPAD(off)))
#define SPADP(off) ((s16 *)MEMMAP_PTR(SCRATCHPAD(off)))

/* the corrections S+0x106, 0x108, 0x10A cleared (the asm's common tail .L8004E2C8) */
static void Bdc8_clear(void) {
    SPAD16(0x106) = 0;
    SPAD16(0x108) = 0;
    SPAD16(0x10A) = 0;
}

/* after func_8004F44C, func_8004FF14 or func_800501E8 returned `r`: a nonzero result sets S+0xF6 (when the motion S+0xD2 is not downward) and clears the corrections */
static inline void Bdc8_after(s32 r) {
    if (r != 0) {
        if (SPAD16S(0xD2) >= 0) {
            SPAD16(0xF6) = 0x100;
        }
        Bdc8_clear();
    }
}

/* after func_8004F8BC or func_8004FBE8 returned `r` (.L8004C0C8): the result also clears S+0x108 and sets S+0xF6; S+0x106 and S+0x10A are always cleared */
static inline void Bdc8_after_wall(s32 r) {
    if (r != 0) {
        if (SPAD16S(0xD2) >= 0) {
            SPAD16(0xF6) = 0x100;
        }
        SPAD16(0x108) = 0;
    }
    SPAD16(0x106) = 0;
    SPAD16(0x10A) = 0;
}

/* the entry test of the slope types: S+0xF6 clear, one of the contact bits `mask` of S+0xFF set and the working y less than 0x20 above `lo` */
static int Bdc8_near(s32 mask, s32 lo) {
    return SPAD8(0xF6) == 0 && (SPAD8(0xFF) & mask) != 0 && SPAD16S(0xC2) - lo < 0x20;
}

/* .L8004E118: lift the working y to `lo` when y is inside (lo, hi): 0x20 into S+0xFF, S+0x112 and S+0x116 into S+0x106 and S+0x10A, S+0x108 cleared; result 1 */
static s32 Bdc8_step(s32 lo, s32 hi) {
    s32 cy = SPAD16S(0xC2);
    u16 a, b;

    if (!(lo < cy) || !(cy < hi)) {
        return 0;
    }
    a = SPAD16(0x112);
    b = SPAD16(0x116);
    SPAD16(0xC2) = lo;
    SPAD16(0x108) = 0;
    SPAD8(0xFF) = 0x20;
    SPAD16(0x106) = a;
    SPAD16(0x10A) = b;
    return 1;
}

/* .L8004E1B8, the common finish of the slopes: the new y `y` (less S+0x12E) must lie below the working y and the working y below `hi`; then the position is moved
 * (S+0xC2 = y, S+0x108 cleared) when S+0xF6 is clear, y is within 0x20 below and the working y is less than `lim` above `lo`, else the contact range S+0xF2/0xFA is
 * stored and func_8004F44C(S+0xC0, S+0xC8, flag | 0x43) decides (a nonzero result clears the corrections); S+0xF6 is set when the motion S+0xD2 is not downward. Result 1 once past the range tests. */
static s32 Bdc8_finish(s32 y, s32 lim, s32 flag, s32 lo, s32 hi) {
    s32 cy;

    y -= SPAD16S(0x12E);
    cy = SPAD16S(0xC2);
    if (!(y < cy) || !(cy < hi)) {
        return 0;
    }
    if (SPAD8(0xF6) == 0 && cy - y < 0x20 && cy - lo < lim) {
        SPAD16(0xC2) = y;
        SPAD16(0x108) = 0;
        return 1;
    }
    SPAD16(0xF2) = y;
    SPAD16(0xFA) = hi;
    if (func_8004F44C(SPADP(0xC0), SPADP(0xC8), flag | 0x43) != 0) {
        Bdc8_clear();
    }
    if (SPAD16S(0xD2) >= 0) {
        SPAD16(0xF6) = 0x100;
    }
    return 1;
}

/* .L8004E294, the finish of the ramps: the new y (less S+0x12C) must be above `lo` and above the working y; then S+0xC2 = y + 1 and the corrections are cleared */
static s32 Bdc8_ramp_end(s32 y, s32 lo) {
    s32 cy;

    y -= SPAD16S(0x12C);
    cy = SPAD16S(0xC2);
    if (!(lo < cy) || !(cy < y)) {
        return 0;
    }
    SPAD16(0xC2) = y + 1;
    Bdc8_clear();
    return 1;
}

/* types 8 .. 0xB: the slope along z (`z` set: working z S+0xC4, bounds z0 z1, slope S+0x12A - S+0x128, edge S+0xF4 (sg +1) or S+0xFC (sg -1)) or along x (S+0xC0, x0 x1,
 * S+0x126 - S+0x124, edge S+0xF0 (sg +1) or S+0xF8 (sg -1)); c0 c1 are the bounds of the axis. The edge moves by sg * q3, the finish limit is sg * (c - edge). */
static inline s32 Bdc8_slope(s32 lo, s32 hi, s32 ya, s32 yb, s32 c0, s32 c1, s32 mask, int z, int sg) {
    s32 s, c, a2, q, a3, t1, v, q2, q3, e, lim, t0;
    s32 eo;

    if (Bdc8_near(mask, lo)) {
        return Bdc8_step(lo, hi);
    }
    s = z ? SPAD16S(0x12A) - SPAD16S(0x128) : SPAD16S(0x126) - SPAD16S(0x124);
    a2 = c1 - c0;
    q = ((yb - ya) * s) / a2;
    c = z ? SPAD16S(0xC4) : SPAD16S(0xC0);
    a3 = ya - q;
    t1 = yb - a3;
    v = sg > 0 ? c1 - c : c - c0;
    q2 = (t1 * v) / a2;
    eo = z ? (sg > 0 ? 0xF4 : 0xFC) : (sg > 0 ? 0xF0 : 0xF8);
    e = SPAD16S(eo);
    lim = sg > 0 ? c - e : e - c;
    t0 = a3 + q2;
    if (t0 < ya) {
        t0 = ya;
    }
    q3 = (a2 * (yb - SPAD16S(0xC2))) / t1;
    if (q3 > 0) {
        SPAD16(eo) = sg > 0 ? e + q3 : e - q3;
    }
    return Bdc8_finish(t0, lim, z ? 0x20 : 0x10, lo, hi);
}

/* types 0xC (z) and 0xD (x): the slope split at the middle of the box: the half the working point is in decides the edge (z: S+0xF4 below the middle, S+0xFC above; x: S+0xF8
 * below, S+0xF0 above) and the limit */
static inline s32 Bdc8_mid(s32 lo, s32 hi, s32 ya, s32 yb, s32 c0, s32 c1, int z) {
    s32 s, a1, q, a3, a0, c, t0, n, lim;

    s = z ? SPAD16S(0x12A) - SPAD16S(0x128) : SPAD16S(0x126) - SPAD16S(0x124);
    a1 = c1 - c0;
    q = ((yb - ya) * s) / a1;
    c = z ? SPAD16S(0xC4) : SPAD16S(0xC0);
    a3 = ya + (ya - yb - q);
    a0 = yb - a3;
    if (z ? c < c0 + a1 / 2 : c0 + a1 / 2 < c) {
        t0 = a3 + (a0 * (z ? c1 - c : c - c0)) / a1;
        if (t0 < ya) {
            t0 = ya;
        }
        n = (a1 * (yb - SPAD16S(0xC2))) / a0;
        if (z) {
            if (n > 0) {
                SPAD16(0xF4) = SPAD16(0xF4) + n;
            }
            lim = c - SPAD16S(0xF4);
        } else {
            if (n > 0) {
                SPAD16(0xF8) = SPAD16(0xF8) - n;
            }
            lim = SPAD16S(0xF8) - SPAD16S(0xC0);
        }
    } else {
        t0 = a3 + (a0 * (z ? c - c0 : c1 - c)) / a1;
        if (t0 < ya) {
            t0 = ya;
        }
        n = (a1 * (yb - SPAD16S(0xC2))) / a0;
        if (z) {
            if (n > 0) {
                SPAD16(0xFC) = SPAD16(0xFC) - n;
            }
            lim = SPAD16S(0xFC) - c;
        } else {
            if (n > 0) {
                SPAD16(0xF0) = SPAD16(0xF0) + n;
            }
            lim = SPAD16S(0xC0) - SPAD16S(0xF0);
        }
    }
    return Bdc8_finish(t0, lim, z ? 0x20 : 0x10, lo, hi);
}

/* type 0xE: the diagonal slope. The working point's x against the points x0 + (cz - z0) * w / (z1 - z0) and x0 + (z1 - cz) * w / (z1 - z0) (w = x1 - x0) picks one of four
 * moves (edge S+0xF8, S+0xF4, S+0xFC or S+0xF0) */
static inline s32 Bdc8_diag14(s32 lo, s32 hi, s32 ya, s32 yb, s32 x0, s32 x1, s32 z0, s32 z1) {
    s32 cz = SPAD16S(0xC4);
    s32 w = x1 - x0, s1 = cz - z0, a2 = z1 - z0;
    s32 p1 = (s1 * w) / a2;
    s32 p2 = ((z1 - cz) * w) / a2;
    s32 cx = SPAD16S(0xC0);
    s32 a3 = ya + (ya - yb);
    s32 sel = ((cx < x0 + p1) << 1) | (cx < x0 + p2);
    s32 v1 = yb - a3, q, n, t0, a1;

    switch (sel) {
    case 0:
        q = (v1 * (cx - x0)) / w;
        n = (w * (yb - SPAD16S(0xC2))) / v1;
        t0 = a3 + q;
        if (n > 0) {
            SPAD16(0xF8) = SPAD16(0xF8) - n;
        }
        a1 = SPAD16S(0xF8) - SPAD16S(0xC4);
        return Bdc8_finish(t0, a1, 0x10, lo, hi);
    case 1:
        q = (v1 * (z1 - cz)) / a2;
        n = (a2 * (yb - SPAD16S(0xC2))) / v1;
        t0 = a3 + q;
        if (n > 0) {
            SPAD16(0xF4) = SPAD16(0xF4) + n;
        }
        a1 = cz - SPAD16S(0xF4);
        return Bdc8_finish(t0, a1, 0x20, lo, hi);
    case 2:
        q = (v1 * s1) / a2;
        n = (a2 * (yb - SPAD16S(0xC2))) / v1;
        t0 = a3 + q;
        if (n > 0) {
            SPAD16(0xFC) = SPAD16(0xFC) - n;
        }
        a1 = cz + SPAD16S(0xFC);
        return Bdc8_finish(t0, a1, 0x20, lo, hi);
    default:
        q = (v1 * (x1 - cx)) / w;
        n = (w * (yb - SPAD16S(0xC2))) / v1;
        t0 = a3 + q;
        if (n > 0) {
            SPAD16(0xF0) = SPAD16(0xF0) + n;
        }
        a1 = SPAD16S(0xC0) - SPAD16S(0xF0);
        return Bdc8_finish(t0, a1, 0x10, lo, hi);
    }
}

/* types 0x10 .. 0x13: the ramps. y runs from a3 = ya + q along the box by (c1 - c0) (z for 0x10, 0x11: S+0x12A - S+0x128, the point z1 - cz or cz - z0; x for 0x12, 0x13:
 * S+0x126 - S+0x124, cx - x0 or x1 - cx) and is capped at yb */
static inline s32 Bdc8_ramp(s32 lo, s32 ya, s32 yb, s32 c0, s32 c1, int z, int far) {
    s32 s = z ? SPAD16S(0x12A) - SPAD16S(0x128) : SPAD16S(0x126) - SPAD16S(0x124);
    s32 den = c1 - c0;
    s32 a3 = ya + ((yb - ya) * s) / den;
    s32 c = z ? SPAD16S(0xC4) : SPAD16S(0xC0);
    s32 v = far ? c1 - c : c - c0;
    s32 t0 = a3 + ((yb - a3) * v) / den;

    if (yb < t0) {
        t0 = yb;
    }
    return Bdc8_ramp_end(t0, lo);
}

/* types 0x18 .. 0x1B, 0x24, 0x25, 0x34, 0x35, 0x44, 0x45, 0x54, 0x55: the diagonal slopes, eight bodies of one shape. cx cz are the working position; xs 0 takes the x edge S+0xF8
 * (lim = F8 - cx, the numerator's x term cx - x0, the edge moves by -q2) and xs 1 the edge S+0xF0 (cx - F0, x1 - cx, +q2); zs 0 takes S+0xF4 (cz - F4, z1 - cz, +q3), zs 1
 * S+0xFC (FC - cz, cz - z0, -q3); `up` 0: the new y is ya + q and `skip` (types 0x18 .. 0x1B) ends before the edges move (the finish is called at once), `up` 1: yb - q,
 * the edges always move. The edge values the stores start from are the ones read at the top (the asm keeps them in registers). */
static inline s32 Bdc8_diag(int skip, s32 lo, s32 hi, s32 ya, s32 yb, s32 x0, s32 x1, s32 z0, s32 z1, s32 mask, int xs, int zs, int up) {
    s32 xe, ze, cx, cz, lim, a0, a2, w, num, q, t0, a3, q2, q3;
    s32 xo = xs ? 0xF0 : 0xF8, zo = zs ? 0xFC : 0xF4;

    if (Bdc8_near(mask, lo)) {
        return Bdc8_step(lo, hi);
    }
    xe = SPAD16S(xo);
    cx = SPAD16S(0xC0);
    ze = SPAD16S(zo);
    cz = SPAD16S(0xC4);
    lim = xs ? cx - xe : xe - cx;
    a0 = zs ? ze - cz : cz - ze;
    if (a0 < lim) {
        lim = a0;
    }
    a2 = yb - ya;
    num = a2 * ((xs ? x1 - cx : cx - x0) + (zs ? cz - z0 : z1 - cz));
    w = x1 - x0;
    q = num / w;
    t0 = up ? yb - q : ya + q;
    if (skip) {
        return Bdc8_finish(t0, lim, 0x30, lo, hi);
    }
    a3 = yb - SPAD16S(0xC2);
    q2 = (w * a3) / a2;
    if (q2 > 0) {
        SPAD16(xo) = xs ? xe + q2 : xe - q2;
    }
    q3 = ((z1 - z0) * a3) / a2;
    if (q3 > 0) {
        SPAD16(zo) = zs ? ze - q3 : ze + q3;
    }
    return Bdc8_finish(t0, lim, 0x30, lo, hi);
}

/* the walls that hand over to func_8004FF14 (mode (type >> 4) - 2) when no other test sent them elsewhere */
static s32 Bdc8_ff14(u32 t) {
    Bdc8_after(func_8004FF14(SPADP(0xC0), (s32)(t >> 4) - 2));
    return 1;
}

/* the diagonal walls 0x21/0x22, 0x31/0x32, 0x41/0x42, 0x51/0x52: P1 = a * (x1 - x0) against P2 = b * (z1 - z0) (32-bit products) decides the side: P2 < P1 with the contact
 * bit `m1` of S+0xFF set sends it to func_8004F8BC (mode `w1`), P1 < P2 with `m2` to func_8004FBE8 (mode `w2`), everything else to func_8004FF14 */
static inline s32 Bdc8_dwall(u32 t, s32 a, s32 b, s32 x0, s32 x1, s32 z0, s32 z1, s32 m1, s32 w1, s32 m2, s32 w2) {
    s32 p1 = a * (x1 - x0);
    s32 p2 = b * (z1 - z0);

    if (p2 < p1) {
        if ((SPAD8(0xFF) & m1) != 0) {
            Bdc8_after_wall(func_8004F8BC(SPADP(0xC0), SPADP(0xC8), w1));
            return 1;
        }
    } else if (p1 < p2) {
        if ((SPAD8(0xFF) & m2) != 0) {
            Bdc8_after_wall(func_8004FBE8(SPADP(0xC0), SPADP(0xC8), w2));
            return 1;
        }
    }
    return Bdc8_ff14(t);
}

s32 func_8004BDC8(s16 *box, u32 type, s32 res) {
    s32 x0 = box[0], x1 = box[1], z0 = box[2], z1 = box[3], ya = box[4], yb = box[5];
    s32 lo = ya - SPAD16S(0x12E);
    s32 hi = yb - SPAD16S(0x12C);
    u32 t = type & 0xFF;
    s32 cy, d8, dc, d2;

    if (t >= 0x56) {
        return 0;
    }
    cy = SPAD16S(0xC2);
    switch (t) {
    case 0x00:
    case 0x20:
    case 0x30:
    case 0x40:
    case 0x50:
        return lo < cy && cy < hi;
    case 0x01:
        if (!(lo < cy) || !(cy < hi)) {
            return 0;
        }
        SPAD16(0xF2) = lo;
        SPAD16(0xFA) = hi;
        if (SPAD8(0xF6) == 0 && cy - lo < 8 && SPAD8(0xFF) == 0) {
            SPAD16(0xC2) = lo;
            SPAD16(0xF6) = 0x100;
            Bdc8_clear();
            return 1;
        }
        Bdc8_after(func_8004F44C(SPADP(0xC0), SPADP(0xC8), 1));
        return 1;
    case 0x02:
        if (!(lo < cy) || !(cy < hi)) {
            return 0;
        }
        SPAD16(0xF2) = lo;
        SPAD16(0xFA) = hi;
        Bdc8_after(func_8004F44C(SPADP(0xC0), SPADP(0xC8), 0));
        return 1;
    case 0x03:
        if (!(lo < cy) || !(cy < hi)) {
            return 0;
        }
        d2 = SPAD16S(0xD2);
        SPAD16(0xF2) = lo;
        SPAD16(0xFA) = hi;
        if (d2 >= 0 || SPAD8(0xF6) == 0) {
            SPAD16(0xC2) = lo;
            SPAD16(0xF6) = 0x100;
            Bdc8_clear();
            return 1;
        }
        if (func_8004F44C(SPADP(0xC0), SPADP(0xC8), 3) != 0) {
            Bdc8_clear();
        }
        return 1;
    case 0x0F:
        if (!(lo < cy) || !(cy < hi)) {
            return 0;
        }
        SPAD16(0xF2) = lo;
        SPAD16(0xFA) = hi;
        SPAD16(0xC2) = hi;
        Bdc8_clear();
        return 1;
    case 0x04:
    case 0x05:
        if (!(lo < cy) || !(cy < hi)) {
            return 0;
        }
        SPAD16(0xF2) = lo;
        SPAD16(0xFA) = hi;
        Bdc8_after_wall(func_8004F8BC(SPADP(0xC0), SPADP(0xC8), t - 4));
        return 1;
    case 0x06:
    case 0x07:
        if (!(lo < cy) || !(cy < hi)) {
            return 0;
        }
        SPAD16(0xF2) = lo;
        SPAD16(0xFA) = hi;
        Bdc8_after_wall(func_8004FBE8(SPADP(0xC0), SPADP(0xC8), t - 6));
        return 1;
    case 0x1C:
    case 0x1D:
    case 0x1E:
    case 0x1F:
        if (!(lo < cy) || !(cy < hi)) {
            return 0;
        }
        SPAD16(0xF2) = lo;
        SPAD16(0xFA) = hi;
        Bdc8_after(func_800501E8(SPADP(0xC0), t - 0x1C));
        return 1;
    case 0x21:
    case 0x22:
        if (!(lo < cy) || !(cy < hi)) {
            return 0;
        }
        d8 = SPAD16S(0xD8);
        dc = SPAD16S(0xDC);
        SPAD16(0xF2) = lo;
        SPAD16(0xFA) = hi;
        return Bdc8_dwall(t, SPAD16S(0x126) + (d8 < 0 ? -d8 : d8), (dc < 0 ? -dc : dc) - SPAD16S(0x128), x0, x1, z0, z1, 1, 0, 8, 0);
    case 0x31:
    case 0x32:
        if (!(lo < cy) || !(cy < hi)) {
            return 0;
        }
        d8 = SPAD16S(0xD8);
        dc = SPAD16S(0xDC);
        SPAD16(0xF2) = lo;
        SPAD16(0xFA) = hi;
        return Bdc8_dwall(t, (d8 < 0 ? -d8 : d8) - SPAD16S(0x124), (dc < 0 ? -dc : dc) - SPAD16S(0x128), x0, x1, z0, z1, 2, 0, 8, 1);
    case 0x41:
    case 0x42:
        if (!(lo < cy) || !(cy < hi)) {
            return 0;
        }
        d8 = SPAD16S(0xD8);
        dc = SPAD16S(0xDC);
        SPAD16(0xF2) = lo;
        SPAD16(0xFA) = hi;
        return Bdc8_dwall(t, SPAD16S(0x126) + (d8 < 0 ? -d8 : d8), SPAD16S(0x12A) + (dc < 0 ? -dc : dc), x0, x1, z0, z1, 1, 1, 4, 0);
    case 0x51:
    case 0x52:
        if (!(lo < cy) || !(cy < hi)) {
            return 0;
        }
        d8 = SPAD16S(0xD8);
        dc = SPAD16S(0xDC);
        SPAD16(0xF2) = lo;
        SPAD16(0xFA) = hi;
        return Bdc8_dwall(t, SPAD16S(0x126) + (d8 < 0 ? -d8 : d8), (dc < 0 ? -dc : dc) - SPAD16S(0x128), x0, x1, z0, z1, 2, 1, 4, 1);
    case 0x23:
    case 0x33:
    case 0x43:
    case 0x53:
        if (!(lo < cy) || !(cy < hi)) {
            return 0;
        }
        d2 = SPAD16S(0xD2);
        SPAD16(0xF2) = lo;
        SPAD16(0xFA) = hi;
        if (d2 < 0) {
            return Bdc8_ff14(t);
        }
        SPAD16(0xC2) = lo;
        SPAD16(0xF6) = 0x100;
        return 1;
    case 0x08:
        return Bdc8_slope(lo, hi, ya, yb, z0, z1, 8, 1, 1);
    case 0x09:
        return Bdc8_slope(lo, hi, ya, yb, z0, z1, 4, 1, -1);
    case 0x0A:
        return Bdc8_slope(lo, hi, ya, yb, x0, x1, 1, 0, -1);
    case 0x0B:
        return Bdc8_slope(lo, hi, ya, yb, x0, x1, 2, 0, 1);
    case 0x0C:
        return Bdc8_mid(lo, hi, ya, yb, z0, z1, 1);
    case 0x0D:
        return Bdc8_mid(lo, hi, ya, yb, x0, x1, 0);
    case 0x0E:
        return Bdc8_diag14(lo, hi, ya, yb, x0, x1, z0, z1);
    case 0x10:
        return Bdc8_ramp(lo, ya, yb, z0, z1, 1, 1);
    case 0x11:
        return Bdc8_ramp(lo, ya, yb, z0, z1, 1, 0);
    case 0x12:
        return Bdc8_ramp(lo, ya, yb, x0, x1, 0, 0);
    case 0x13:
        return Bdc8_ramp(lo, ya, yb, x0, x1, 0, 1);
    case 0x18:
        return Bdc8_diag(1, lo, hi, ya, yb, x0, x1, z0, z1, 9, 0, 0, 0);
    case 0x24:
        return Bdc8_diag(0, lo, hi, ya, yb, x0, x1, z0, z1, 9, 0, 0, 0);
    case 0x19:
        return Bdc8_diag(1, lo, hi, ya, yb, x0, x1, z0, z1, 0xA, 1, 0, 0);
    case 0x34:
        return Bdc8_diag(0, lo, hi, ya, yb, x0, x1, z0, z1, 0xA, 1, 0, 0);
    case 0x1A:
        return Bdc8_diag(1, lo, hi, ya, yb, x0, x1, z0, z1, 5, 0, 1, 0);
    case 0x44:
        return Bdc8_diag(0, lo, hi, ya, yb, x0, x1, z0, z1, 5, 0, 1, 0);
    case 0x1B:
        return Bdc8_diag(1, lo, hi, ya, yb, x0, x1, z0, z1, 6, 1, 1, 0);
    case 0x54:
        return Bdc8_diag(0, lo, hi, ya, yb, x0, x1, z0, z1, 6, 1, 1, 0);
    case 0x25:
        return Bdc8_diag(0, lo, hi, ya, yb, x0, x1, z0, z1, 6, 0, 0, 1);
    case 0x35:
        return Bdc8_diag(0, lo, hi, ya, yb, x0, x1, z0, z1, 5, 1, 0, 1);
    case 0x45:
        return Bdc8_diag(0, lo, hi, ya, yb, x0, x1, z0, z1, 0xA, 0, 1, 1);
    case 0x55:
        return Bdc8_diag(0, lo, hi, ya, yb, x0, x1, z0, z1, 9, 1, 1, 1);
    default:
        return 0;
    }
}
#undef SPAD16
#undef SPAD16S
#undef SPAD8
#undef SPADP
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_8004BDC8);
#endif

/* Clips the box box[0..1] (x range), box[2..3] (y range) after moving it by the scratchpad offsets (0x126, 0x124, 0x12A, 0x128, subtracted in
 * place) against the point (scratchpad halfwords 0xC0, 0xC4): 0 when the point is outside, else 1 + 2 * (the point is right of the box's left
 * edge's line at its height) + (the same for the right edge), the two edge x positions found by interpolating over the point's height; the
 * four coordinates also go to the scratchpad (0xF0, 0xF8, 0xF4, 0xFC). `type` (the part's type, D_8008AA24's argument) is not read. */
s32 func_8004E304(s16 *box, s32 type) {
    s32 x0, x1, y0, y1;
    s32 px, py;
    s32 sides;
    s16 *sp = MEMMAP_PTR(SCRATCHPAD(0)); /* the head reads through one base, as the asm schedules them */

    x0 = box[0] -= sp[0x126 / 2];
    x1 = box[1] -= sp[0x124 / 2];
    y0 = box[2] -= sp[0x12A / 2];
    y1 = box[3] -= sp[0x128 / 2];
    px = sp[0xC0 / 2];
    if (x0 < px && px < x1) {
        py = sp[0xC4 / 2];
        if (y0 < py && py < y1) {
            sp[0xF0 / 2] = x0;
            sp[0xF8 / 2] = x1;
            sp[0xF4 / 2] = y0;
            sp[0xFC / 2] = y1;
            sides = (px < x0 + ((py - y0) * (x1 - x0)) / (y1 - y0)) * 2;
            if (px < x0 + ((y1 - py) * (x1 - x0)) / (y1 - y0)) {
                sides |= 1;
            }
            return sides + 1;
        }
    }
    return 0;
}

/* Returns 0. */
int func_8004E488(void) {
    return 0;
}

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked against the asm by hand and by make nonmatching-check and by the native test src/pc/functest/func_8004E490.c (pc_functest: the left-leaning wall clip on every box position, both signs, the scratchpad offsets and the 32-bit products); the title-rung RAM compare (M7) is pending. */
/* The same box clip as func_8004E304 for a slanted wall, the left-leaning kind (type == 0x25 flips the sign of the offsets): moves the box
 * box[0..1] (x), box[2..3] (y) by the scratchpad offsets (0x126, 0x124, 0x12A, 0x128), trims its right edge to the line through the point (halfwords
 * 0xC0, 0xC4) and its top edge likewise, stores the trimmed box in 0xF0, 0xF8, 0xF4 and 0xFC, and returns 0 when the point (0xC0, 0xC4) is outside it,
 * 1 when the second point (0xC8, 0xCC) lies beyond the slanted edge in either axis and 2 otherwise. */
s32 func_8004E490(s16 *box, s32 type) {
    s32 x0, x1, y0, y1, px, py, qx, qy;
    s16 *sp = MEMMAP_PTR(SCRATCHPAD(0));
    s32 dx, dy, xr, yt, ta, tb; /* the interpolated edges stay 32-bit until the stores to scratchpad */

    if (type != 0x25) {
        x0 = box[0] += sp[0x126 / 2];
        x1 = box[1] -= sp[0x124 / 2];
        y0 = box[2] -= sp[0x12A / 2];
        y1 = box[3] += sp[0x128 / 2];
    } else {
        x0 = box[0] -= sp[0x126 / 2];
        x1 = box[1] += sp[0x124 / 2];
        y0 = box[2] += sp[0x12A / 2];
        y1 = box[3] -= sp[0x128 / 2];
    }
    py = *(s16 *)MEMMAP_PTR(SCRATCHPAD(0xC4));
    dx = x1 - x0;
    dy = y1 - y0;
    xr = x0 + ((py - y0) * dx) / dy + 4;
    if (x1 < xr) {
        xr = x1;
    }
    px = *(s16 *)MEMMAP_PTR(SCRATCHPAD(0xC0));
    yt = (y0 + ((px - x0) * dy) / dx) - 4;
    if (yt < y0) {
        yt = y0;
    }
    if (x0 < px && px < xr && yt < py && py < y1) {
        qy = *(s16 *)MEMMAP_PTR(SCRATCHPAD(0xCC));
        ta = ((qy - y0) * dx) / dy;
        qx = *(s16 *)MEMMAP_PTR(SCRATCHPAD(0xC8));
        tb = ((qx - x0) * dy) / dx;
        *(s16 *)MEMMAP_PTR(SCRATCHPAD(0xF0)) = x0;
        *(s16 *)MEMMAP_PTR(SCRATCHPAD(0xF8)) = xr;
        *(s16 *)MEMMAP_PTR(SCRATCHPAD(0xF4)) = yt;
        *(s16 *)MEMMAP_PTR(SCRATCHPAD(0xFC)) = y1;
        if (qx < x0 + ta || y0 + tb < qy) {
            return 1;
        }
        return 2;
    }
    return 0;
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_8004E490);
#endif

/* Equivalence test: src/pc/functest/func_8004E750.c (pc_functest: the right-leaning wall clip, mirror of func_8004E490, same sweeps). */
/* The mirror image of func_8004E490 (the right-leaning wall; type == 0x35 flips the sign of the offsets): the left and top edges are trimmed
 * instead, and the result is 0 outside, 1 beyond the slanted edge and 2 otherwise. */
/* FAKEMATCH(D7): the point's x is read through a one-use pointer to scratchpad 0xC0 set before the left-edge clamp (a one-use pointer not at the top, refused 2026-11-02 / 11-11 R1) */
s32 func_8004E750(s16 *box, s32 type) {
    s32 x0, x1, y0, y1, px, py, qx, qy;
    s16 *sp = MEMMAP_PTR(SCRATCHPAD(0));
    s16 *point_x; /* the point's x at scratchpad 0xC0: its address is formed before the clamp below (lui/ori) */
    s32 dx, dy, edge_x, edge_y, ta, tb; /* the interpolated edges stay 32-bit until the stores to scratchpad; edge_x/edge_y are reused for the far edges once stored */

    if (type != 0x35) {
        x0 = box[0] -= sp[0x126 / 2];
        x1 = box[1] += sp[0x124 / 2];
        y0 = box[2] -= sp[0x12A / 2];
        y1 = box[3] += sp[0x128 / 2];
    } else {
        x0 = box[0] += sp[0x126 / 2];
        x1 = box[1] -= sp[0x124 / 2];
        y0 = box[2] += sp[0x12A / 2];
        y1 = box[3] -= sp[0x128 / 2];
    }
    py = *(s16 *)MEMMAP_PTR(SCRATCHPAD(0xC4));
    dx = x1 - x0;
    dy = y1 - y0;
    edge_x = x1 - ((py - y0) * dx) / dy - 4;
    point_x = MEMMAP_PTR(SCRATCHPAD(0xC0));
    if (edge_x < x0) {
        edge_x = x0;
    }
    px = *point_x;
    edge_y = (y1 - ((px - x0) * dy) / dx) - 4;
    if (edge_y < y0) {
        edge_y = y0;
    }
    if (edge_x < px && px < x1 && edge_y < py && py < y1) {
        qy = *(s16 *)MEMMAP_PTR(SCRATCHPAD(0xCC));
        ta = ((qy - y0) * dx) / dy;
        qx = *(s16 *)MEMMAP_PTR(SCRATCHPAD(0xC8));
        tb = ((qx - x0) * dy) / dx;
        *(s16 *)MEMMAP_PTR(SCRATCHPAD(0xF0)) = edge_x;
        *(s16 *)MEMMAP_PTR(SCRATCHPAD(0xF8)) = x1;
        *(s16 *)MEMMAP_PTR(SCRATCHPAD(0xF4)) = edge_y;
        *(s16 *)MEMMAP_PTR(SCRATCHPAD(0xFC)) = y1;
        edge_x = x1 - ta;
        edge_y = y1 - tb;
        if (edge_x < qx || edge_y < qy) {
            return 1;
        }
        return 2;
    }
    return 0;
}

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked against the asm by hand and by make nonmatching-check and by the native test src/pc/functest/func_8004EA10.c (pc_functest: the box test of type nibble 4 on every box position, both signs, the scratchpad offsets and the 32-bit products, the zero extents); the title-rung RAM compare (M7) is pending.
 * The divisions are PS1_DIV (include/ps1ops.h): a zero extent stops the PC build with the asm's break 7, after the box stores. */
/* The box test of the types 0x40..0x4F of func_8004B6AC's table D_8008AA24 (type == 0x45 flips the sign of the offsets): a right-leaning slanted wall like
 * func_8004E750 but with the right edge and the bottom edge trimmed. Moves the box box[0..1] (x), box[2..3] (y) by the scratchpad offsets (0x126, 0x124,
 * 0x12A, 0x128), trims its right edge to the line through the point (halfwords 0xC0, 0xC4) and its bottom edge likewise, stores the trimmed box in 0xF0,
 * 0xF8, 0xF4 and 0xFC, and returns 0 when the point is outside it, 1 when the second point (0xC8, 0xCC) lies beyond the slanted edge in either axis, else 2. */
s32 func_8004EA10(s16 *box, s32 type) {
    s32 x0, x1, y0, y1, px, py, qx, qy;
    s16 *sp = MEMMAP_PTR(SCRATCHPAD(0));
    s32 dx, dy, xr, yb, qa, qb; /* the interpolated edges stay 32-bit until the stores to scratchpad */

    if (type != 0x45) {
        x0 = box[0] += sp[0x126 / 2];
        x1 = box[1] -= sp[0x124 / 2];
        y0 = box[2] += sp[0x12A / 2];
        y1 = box[3] -= sp[0x128 / 2];
    } else {
        x0 = box[0] -= sp[0x126 / 2];
        x1 = box[1] += sp[0x124 / 2];
        y0 = box[2] -= sp[0x12A / 2];
        y1 = box[3] += sp[0x128 / 2];
    }
    py = *(s16 *)MEMMAP_PTR(SCRATCHPAD(0xC4));
    dx = x1 - x0;
    dy = y1 - y0;
    xr = (x1 - PS1_DIV((py - y0) * dx, dy)) + 4;
    if (x1 < xr) {
        xr = x1;
    }
    px = *(s16 *)MEMMAP_PTR(SCRATCHPAD(0xC0));
    yb = (y1 - PS1_DIV((px - x0) * dy, dx)) + 4;
    if (y1 < yb) {
        yb = y1;
    }
    if (x0 < px && px < xr && y0 < py && py < yb) {
        qy = *(s16 *)MEMMAP_PTR(SCRATCHPAD(0xCC));
        qa = PS1_DIV((qy - y0) * dx, dy);
        qx = *(s16 *)MEMMAP_PTR(SCRATCHPAD(0xC8));
        qb = PS1_DIV((qx - x0) * dy, dx);
        *(s16 *)MEMMAP_PTR(SCRATCHPAD(0xF0)) = x0;
        *(s16 *)MEMMAP_PTR(SCRATCHPAD(0xF8)) = xr;
        *(s16 *)MEMMAP_PTR(SCRATCHPAD(0xF4)) = y0;
        *(s16 *)MEMMAP_PTR(SCRATCHPAD(0xFC)) = yb;
        if (qx < x1 - qa || qy < y1 - qb) {
            return 1;
        }
        return 2;
    }
    return 0;
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_8004EA10);
#endif

/* Equivalence test: src/pc/functest/func_8004ECD0.c (pc_functest: the box test of type nibble 5 on every box position, both signs, the scratchpad offsets and the 32-bit products). */
/* The box test of the types 0x50..0x5F (type == 0x55 flips the sign of the offsets): the mirror of func_8004EA10, a left-leaning wall with the left edge and
 * the bottom edge trimmed: moves the box by the scratchpad offsets, trims left edge and bottom edge to the line through the point (0xC0, 0xC4), stores the
 * trimmed box in 0xF0, 0xF8, 0xF4, 0xFC, and returns 0 when the point is outside it, 1 when the second point (0xC8, 0xCC) lies beyond the slanted edge in
 * either axis, else 2. */
/* FAKEMATCH(D7): the point's x is read through a one-use pointer to scratchpad 0xC0 set before the left-edge clamp (a one-use pointer not at the top, refused 2026-11-02 / 11-11 R1) */
s32 func_8004ECD0(s16 *box, s32 type) {
    s32 x0, x1, y0, y1, px, py, qx, qy;
    s16 *sp = MEMMAP_PTR(SCRATCHPAD(0));
    s16 *point_x; /* the point's x at scratchpad 0xC0: its address is formed before the clamp below (lui/ori) */
    s32 dx, dy, edge_x, edge_y, ta, tb; /* the interpolated edges stay 32-bit until the stores to scratchpad; edge_x/edge_y are reused for the far edges once stored */

    if (type != 0x55) {
        x0 = box[0] -= sp[0x126 / 2];
        x1 = box[1] += sp[0x124 / 2];
        y0 = box[2] += sp[0x12A / 2];
        y1 = box[3] -= sp[0x128 / 2];
    } else {
        x0 = box[0] += sp[0x126 / 2];
        x1 = box[1] -= sp[0x124 / 2];
        y0 = box[2] -= sp[0x12A / 2];
        y1 = box[3] += sp[0x128 / 2];
    }
    py = *(s16 *)MEMMAP_PTR(SCRATCHPAD(0xC4));
    dx = x1 - x0;
    dy = y1 - y0;
    edge_x = (x0 + ((py - y0) * dx) / dy) - 4;
    point_x = MEMMAP_PTR(SCRATCHPAD(0xC0));
    if (edge_x < x0) {
        edge_x = x0;
    }
    px = *point_x;
    edge_y = (y0 + ((px - x0) * dy) / dx) + 4;
    if (y1 < edge_y) {
        edge_y = y1;
    }
    if (edge_x < px && px < x1 && y0 < py && py < edge_y) {
        qy = *(s16 *)MEMMAP_PTR(SCRATCHPAD(0xCC));
        ta = ((qy - y0) * dx) / dy;
        qx = *(s16 *)MEMMAP_PTR(SCRATCHPAD(0xC8));
        tb = ((qx - x0) * dy) / dx;
        *(s16 *)MEMMAP_PTR(SCRATCHPAD(0xF0)) = edge_x;
        *(s16 *)MEMMAP_PTR(SCRATCHPAD(0xF8)) = x1;
        *(s16 *)MEMMAP_PTR(SCRATCHPAD(0xF4)) = y0;
        *(s16 *)MEMMAP_PTR(SCRATCHPAD(0xFC)) = edge_y;
        edge_x = x0 + ta;
        edge_y = y0 + tb;
        if (edge_x < qx || qy < edge_y) {
            return 1;
        }
        return 2;
    }
    return 0;
}

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked against the asm by hand and by make nonmatching-check and by the native test src/pc/functest/func_8004EF90.c (pc_functest: the diamond box test of type nibble 6 on every box position, the scratchpad offsets and the 32-bit products); the title-rung RAM compare (M7) is pending. */
/* The box test of the types 0x60..0x6F (no second argument, no sign flip): a diamond. Moves the box by the scratchpad offsets (x0 - 0x126, x1 - 0x124,
 * y0 - 0x12A, y1 - 0x128), cuts its four corners by the distance of the point (halfwords 0xC0, 0xC4) from the middle of the sides, stores the cut box in
 * 0xF0, 0xF8, 0xF4, 0xFC and returns 1 when the point (0xC0, 0xC4) is inside it, else 0. */
/* mainretry4: FUNCTIONAL, 93 differing lines, 412 bytes; see docs/hard-m7-mainretry4.md. */
s32 func_8004EF90(s16 *box) {
    typedef struct {
        s16 px; u16 reserved02; s16 py; u8 reserved06[0x2A];
        s16 xl; u16 reserved32; s16 yt; u16 reserved36;
        s16 xr; u16 reserved3A; s16 yb; u8 reserved3E[0x26];
        u16 x1, x0, y1, y0;
    } DiamondWork;
    PS1_LAYOUT(DiamondWork, 0x6C);
    DiamondWork *work = MEMMAP_PTR(SCRATCHPAD(0xC0));
    typedef struct {s16 x0, x1, y0, y1;} Bounds;
    PS1_LAYOUT(Bounds, 8);
    Bounds *bounds = (Bounds *)box;
    s16 x0, x1, y0, y1, px, py;
    s32 dx, dy, m, d, cx, cy, xl, xr, yt, yb;

    x0 = bounds->x0;
    x1 = bounds->x1;
    y0 = bounds->y0;
    y1 = bounds->y1;
    bounds->x0 = x0 = x0 - work->x0;
    bounds->x1 = x1 = x1 - work->x1;
    bounds->y0 = y0 = y0 - work->y0;
    bounds->y1 = y1 = y1 - work->y1;
    dy = y1 - y0;
    py = work->py;
    m = y0 + dy / 2;
    d = m - py;
    if (d < 0) {
        d = -d;
    }
    cx = (s32)((u32)d * (u32)(x1 - x0)) / dy;
    dx = x1 - x0;
    px = work->px;
    m = x0 + dx / 2;
    d = m - px;
    if (d < 0) {
        d = -d;
    }
    cy = (s32)((u32)d * (u32)(y1 - y0)) / dx;
    px = work->px;
    xl = (s32)((u32)x0 + (u32)cx);
    xr = (s32)((u32)x1 - (u32)cx);
    if (xl < px && px < xr) {
        yt = (s32)((u32)y0 + (u32)cy);
        py = work->py;
        yb = (s32)((u32)y1 - (u32)cy);
        if (yt < py && py < yb) {
            work->xl = xl;
            work->xr = xr;
            work->yt = yt;
            work->yb = yb;
            return 1;
        }
    }
    return 0;
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_8004EF90);
#endif

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked against the asm by hand and by make nonmatching-check and by the native test src/pc/functest/func_8004F150.c (pc_functest: the octagon box test of type nibble 7 on every box position, the scratchpad offsets, the 32-bit products and the 5793 / 53 scalings); the title-rung RAM compare (M7) is pending. */
/* The box test of the types 0x70..0x7F (no second argument): an octagon. Moves the box as func_8004EF90 does, tests the point (halfwords 0xC0, 0xC4) against
 * the box, cuts the corners by the distance of the point from the middle of the sides scaled by 0x16A1 / 0x1000 (1.4143, the diagonal), then clamps the
 * cut box to the moved box with a 53 / 256 (0.207) inset and stores it in 0xF0, 0xF8, 0xF4, 0xFC (x low: replaced by x0 when below x0; x high and y high: replaced by the
 * edge when above it; y low: replaced by y0 when y0 is below it, as the asm compares at 0x8004F3FC). Returns 1 when the point is inside the cut box, else 0. */
/* Scratchpad octagon work block, 0xC0..0x12B. */
typedef struct {
    s16 px; u16 reserved02; s16 py; u8 reserved06[0x2A];
    s16 xl; u16 reserved32; s16 yt; u16 reserved36;
    s16 xr; u16 reserved3A; s16 yb; u8 reserved3E[0x26];
    u16 x1, x0, y1, y0;
} OctagonWork;
PS1_LAYOUT(OctagonWork, 0x6C);
typedef struct { u16 x0, x1, y0, y1; } OctagonBox;
PS1_LAYOUT(OctagonBox, 8);
s32 func_8004F150(s16 *box) {
    OctagonWork *work = MEMMAP_PTR(SCRATCHPAD(0xC0));
    const OctagonBox *bounds = (const OctagonBox *)box;
    s32 x0, x1, y0, y1;
    s16 px, py, f;
    s32 dx, dy, m, d, cx, cy, xl, xr, yt, yb, ix, iy;

    x0 = bounds->x0;
    x1 = bounds->x1;
    y0 = bounds->y0;
    y1 = bounds->y1;
    x0 -= work->x0;
    box[0] = x0;
    x0 = (s16)x0;
    x1 -= work->x1;
    box[1] = x1;
    x1 = (s16)x1;
    y0 -= work->y0;
    box[2] = y0;
    y0 = (s16)y0;
    y1 -= work->y1;
    box[3] = y1;
    y1 = (s16)y1;
    px = work->px;
    if (x0 < px && px < x1) {
        py = work->py;
        if (y0 < py && py < y1) {
            dy = y1 - y0;
            m = y0 + dy / 2;
            d = m - py;
            if (d < 0) {
                d = py - m;
            }
            cx = (((d * (x1 - x0)) / dy) * 0x16A1) >> 12;
            dx = x1 - x0;
            px = work->px;
            m = x0 + dx / 2;
            d = m - px;
            if (d < 0) {
                d = px - m;
            }
            cy = (((d * (y1 - y0)) / dx) * 0x16A1) >> 12;
            px = work->px;
            xl = x0 + cx;
            xr = x1 - cx;
            if (xl < px && px < xr) {
                yt = y0 + cy;
                py = work->py;
                yb = y1 - cy;
                if (yt < py && py < yb) {
                    ix = ((x1 - x0) * 0x35) >> 8;
                    work->xl = f = xl - ix;
                    if (f < x0) {
                        work->xl = x0;
                    }
                    work->xr = f = xr + ix;
                    if (x1 < f) {
                        work->xr = x1;
                    }
                    iy = ((y1 - y0) * 0x35) >> 8;
                    work->yt = f = yt - iy;
                    if (y0 < f) {
                        work->yt = y0;
                    }
                    work->yb = f = yb + iy;
                    if (y1 < f) {
                        work->yb = y1;
                    }
                    return 1;
                }
            }
        }
    }
    return 0;
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_8004F150);
#endif

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked against the asm and by pc_functest (func_8004F44C.c). Listed big stop (1,136 B), user decision 2026-10-06. m7-lane6big6 brought it from
 * 219 differing lines to 92; m7-mainuntried3 to 57 lines, 1,156 of 1,136 bytes, score 933 (tools/diff.py --nonmatching): the cases in the asm's order (z, x, then the y move
 * they share, then both walls), |e| written out at each comparison, and the three e[] differences computed first (z, x, y) as the asm does. The residue: arg0 and the first
 * probe result sit in s2/s1 where the asm has them swapped. m7-mainbig5 shares the repeated x-move tail: still 57 lines, now 1,136/1,136 bytes, score 888.
 * The first z move still has its own tail; sharing that tail worsens the distance to 65 lines (score 1,523). */
s32 func_80050400(s16 *pos, s16 *pos2, s32 flags);
s32 func_80050808(s16 *arg0);
s32 func_800508BC(s16 *arg0);
s32 func_80050970(s16 *arg0);
s32 func_80050A24(s16 *arg0);
s32 func_80050A90(s16 *arg0);
s32 func_80050B68(s16 *arg0);
void func_80050B74(s16 *arg0);
void func_80050BB4(s16 *arg0);
s32 func_80050BF4(s16 *arg0);

#define ABS(x) ((x) < 0 ? -(x) : (x)) /* written out at each comparison, as the asm has it */

/* The contact move of the position pos (halfwords x y z) against the edges S+0xF0..0xFC from the working position S+0xC0..: e[0] = (S+0xD0 >= 0 ? S+0xF0 : S+0xF8) - S+0xC0, e[2] =
 * (S+0xD4 >= 0 ? S+0xF4 : S+0xFC) - S+0xC4, e[1] = (S+0xD2 >= 0 or flags bit 1 ? S+0xF2 : S+0xFA) - S+0xC2 (16 bits). Three probes on e: s2 = flags bit 0x10 ? func_80050A24 :
 * func_80050808 (x), s0 = bit 0x20 ? func_80050A90 : func_800508BC (z), w = bit 0x40 ? func_80050B68 : func_80050970 & flags (y). None set: func_80050400(pos, pos2, flags).
 * s2 clear: with s0 and no w, or with s0, w and |e[2]| < |e[1]|, the z move (pos[2] += e[2], S+0x110 = -e[2], func_80050BB4); else the y move (pos[1] += e[1], S+0x102 = -e[1],
 * result func_80050BF4(e)). s2 set, s0 clear: with w and |e[0]| >= |e[1]| the y move, else the x move (pos[0] += e[0], S+0x10C = -e[0], func_80050B74). Both set: with w and
 * |e[1]| below both |e[0]| and |e[2]| the y move (S+0x102 only when flags bit 1 is clear); else |e[0]| < |e[2]| the x move (also S+0x100 = -e[0]) or the z move (also S+0x104 =
 * -e[2]). Moves return 0 except the y move's func_80050BF4 result. */
s32 func_8004F44C(s16 *pos, s16 *pos2, s32 flags) {
    s16 e[3];
    s32 s2, s0, w;
    if (*(s16 *)MEMMAP_PTR(SCRATCHPAD(0xD0)) >= 0) {
        e[0] = *(u16 *)MEMMAP_PTR(SCRATCHPAD(0xF0)) - *(u16 *)MEMMAP_PTR(SCRATCHPAD(0xC0));
    } else {
        e[0] = *(u16 *)MEMMAP_PTR(SCRATCHPAD(0xF8)) - *(u16 *)MEMMAP_PTR(SCRATCHPAD(0xC0));
    }
    if (*(s16 *)MEMMAP_PTR(SCRATCHPAD(0xD4)) >= 0) {
        e[2] = *(u16 *)MEMMAP_PTR(SCRATCHPAD(0xF4)) - *(u16 *)MEMMAP_PTR(SCRATCHPAD(0xC4));
    } else {
        e[2] = *(u16 *)MEMMAP_PTR(SCRATCHPAD(0xFC)) - *(u16 *)MEMMAP_PTR(SCRATCHPAD(0xC4));
    }
    if (*(s16 *)MEMMAP_PTR(SCRATCHPAD(0xD2)) >= 0 || (flags & 2)) {
        e[1] = *(u16 *)MEMMAP_PTR(SCRATCHPAD(0xF2)) - *(u16 *)MEMMAP_PTR(SCRATCHPAD(0xC2));
    } else {
        e[1] = *(u16 *)MEMMAP_PTR(SCRATCHPAD(0xFA)) - *(u16 *)MEMMAP_PTR(SCRATCHPAD(0xC2));
    }
    if (flags & 0x10) {
        s2 = func_80050A24(e);
    } else {
        s2 = func_80050808(e);
    }
    if (flags & 0x20) {
        s0 = func_80050A90(e);
    } else {
        s0 = func_800508BC(e);
    }
    if (flags & 0x40) {
        w = func_80050B68(e);
    } else {
        w = func_80050970(e) & flags;
    }
    if (s2 == 0 && s0 == 0 && w == 0) {
        return func_80050400(pos, pos2, flags);
    }
    if (s2 == 0) {
        if (s0 != 0 && (w == 0 || ABS(e[1]) > ABS(e[2]))) {
            pos[2] += e[2];
            *(s16 *)MEMMAP_PTR(SCRATCHPAD(0x110)) = -(u16)e[2];
            func_80050BB4(e);
            return 0;
        }
    } else {
        if (s0 != 0) {
            goto both;
        }
        if (w == 0 || ABS(e[1]) > ABS(e[0])) {
            pos[0] += e[0];
            goto move_x_tail;
        }
    }
    pos[1] += e[1];
    *(s16 *)MEMMAP_PTR(SCRATCHPAD(0x102)) = -(u16)e[1];
    return func_80050BF4(e);
both: /* both walls */
    if (w != 0 && ABS(e[1]) < (ABS(e[0]) < ABS(e[2]) ? ABS(e[0]) : ABS(e[2]))) {
        pos[1] += e[1];
        if (!(flags & 2)) {
            *(s16 *)MEMMAP_PTR(SCRATCHPAD(0x102)) = -(u16)e[1];
        }
        return func_80050BF4(e);
    }
    if (ABS(e[0]) < ABS(e[2])) {
        pos[0] += e[0];
        *(s16 *)MEMMAP_PTR(SCRATCHPAD(0x100)) = -(u16)e[0];
move_x_tail:
        *(s16 *)MEMMAP_PTR(SCRATCHPAD(0x10C)) = -(u16)e[0];
        func_80050B74(e);
        return 0;
    }
    pos[2] += e[2];
    *(s16 *)MEMMAP_PTR(SCRATCHPAD(0x104)) = -(u16)e[2];
    *(s16 *)MEMMAP_PTR(SCRATCHPAD(0x110)) = -(u16)e[2];
    func_80050BB4(e);
    return 0;
}

#undef ABS
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_8004F44C);
#endif

/* MATCHING since m7-lane6big16 (pc_functest func_8004F8BC.c still checks it against the asm's model). A callee of func_8004F44C; the z-axis twin of func_8004FBE8. */
s32 func_80050A90(s16 *arg0);
s32 func_80050AFC(s16 *arg0);
void func_80050BB4(s16 *arg0);
s32 func_80050BF4(s16 *arg0);
s32 func_80050A24(s16 *arg0);
void func_80050B74(s16 *arg0);

/* Moves the working point `pos` (S+0xC0, halfwords x y z) out of a wall along z or y; `dst` (S+0xC8, the step's target, same layout) moves alike when no wall is
 * touched. The pushes: push[2] = the edge S+0xF4 (`edge_sel` == 0) or S+0xFC minus the working z S+0xC4, push[1] = S+0xF2 (motion S+0xD2 not negative) or S+0xFA
 * minus the working y S+0xC2 (16 bits); the wall probes func_80050A90 (z) and func_80050AFC (y) get them. When either reports a wall: with the y probe set and
 * |push[1]| < |push[2]|, pos[1] += push[1], S+0x102 = -push[1] and func_80050BF4(push) is the result; else pos[2] += push[2], S+0x104 = -push[2],
 * func_80050BB4(push), 0. With neither, each push is redone from the nearer of its two edges (S+0xF2 against S+0xFA for y, then S+0xF4 against S+0xFC for z) and
 * the same choice of axis moves both `pos` and `dst`. */
s32 func_8004F8BC(s16 *pos, s16 *dst, s32 edge_sel) {
    s16 push[3];
    s32 wall_z, wall_y;

    if (edge_sel == 0) {
        push[2] = *(u16 *)MEMMAP_PTR(SCRATCHPAD(0xF4)) - *(u16 *)MEMMAP_PTR(SCRATCHPAD(0xC4));
    } else {
        push[2] = *(u16 *)MEMMAP_PTR(SCRATCHPAD(0xFC)) - *(u16 *)MEMMAP_PTR(SCRATCHPAD(0xC4));
    }
    if (*(s16 *)MEMMAP_PTR(SCRATCHPAD(0xD2)) >= 0) {
        push[1] = *(u16 *)MEMMAP_PTR(SCRATCHPAD(0xF2)) - *(u16 *)MEMMAP_PTR(SCRATCHPAD(0xC2));
    } else {
        push[1] = *(u16 *)MEMMAP_PTR(SCRATCHPAD(0xFA)) - *(u16 *)MEMMAP_PTR(SCRATCHPAD(0xC2));
    }
    wall_z = func_80050A90(push);
    wall_y = func_80050AFC(push);
    if (wall_z != 0 || wall_y != 0) {
        if (wall_y != 0) {
            if ((push[1] < 0 ? -push[1] : push[1]) < (push[2] < 0 ? -push[2] : push[2])) {
                pos[1] += push[1];
                *(s16 *)MEMMAP_PTR(SCRATCHPAD(0x102)) = -push[1];
                return func_80050BF4(push);
            }
        }
        pos[2] += push[2];
        *(s16 *)MEMMAP_PTR(SCRATCHPAD(0x104)) = -push[2];
        func_80050BB4(push);
        return 0;
    } else {
        /* the nearer edge: |edge - working| compared in 32 bits, the push then taken in 16 */
        if ((*(s16 *)MEMMAP_PTR(SCRATCHPAD(0xF2)) - *(s16 *)MEMMAP_PTR(SCRATCHPAD(0xC2)) < 0
            ? *(s16 *)MEMMAP_PTR(SCRATCHPAD(0xC2)) - *(s16 *)MEMMAP_PTR(SCRATCHPAD(0xF2))
            : *(s16 *)MEMMAP_PTR(SCRATCHPAD(0xF2)) - *(s16 *)MEMMAP_PTR(SCRATCHPAD(0xC2))) <
            (*(s16 *)MEMMAP_PTR(SCRATCHPAD(0xFA)) - *(s16 *)MEMMAP_PTR(SCRATCHPAD(0xC2)) < 0
                ? *(s16 *)MEMMAP_PTR(SCRATCHPAD(0xC2)) - *(s16 *)MEMMAP_PTR(SCRATCHPAD(0xFA))
                : *(s16 *)MEMMAP_PTR(SCRATCHPAD(0xFA)) - *(s16 *)MEMMAP_PTR(SCRATCHPAD(0xC2)))) {
            push[1] = *(u16 *)MEMMAP_PTR(SCRATCHPAD(0xF2)) - *(u16 *)MEMMAP_PTR(SCRATCHPAD(0xC2));
        } else {
            push[1] = *(u16 *)MEMMAP_PTR(SCRATCHPAD(0xFA)) - *(u16 *)MEMMAP_PTR(SCRATCHPAD(0xC2));
        }
        if ((*(s16 *)MEMMAP_PTR(SCRATCHPAD(0xF4)) - *(s16 *)MEMMAP_PTR(SCRATCHPAD(0xC4)) < 0
            ? *(s16 *)MEMMAP_PTR(SCRATCHPAD(0xC4)) - *(s16 *)MEMMAP_PTR(SCRATCHPAD(0xF4))
            : *(s16 *)MEMMAP_PTR(SCRATCHPAD(0xF4)) - *(s16 *)MEMMAP_PTR(SCRATCHPAD(0xC4))) <
            (*(s16 *)MEMMAP_PTR(SCRATCHPAD(0xFC)) - *(s16 *)MEMMAP_PTR(SCRATCHPAD(0xC4)) < 0
                ? *(s16 *)MEMMAP_PTR(SCRATCHPAD(0xC4)) - *(s16 *)MEMMAP_PTR(SCRATCHPAD(0xFC))
                : *(s16 *)MEMMAP_PTR(SCRATCHPAD(0xFC)) - *(s16 *)MEMMAP_PTR(SCRATCHPAD(0xC4)))) {
            push[2] = *(u16 *)MEMMAP_PTR(SCRATCHPAD(0xF4)) - *(u16 *)MEMMAP_PTR(SCRATCHPAD(0xC4));
        } else {
            push[2] = *(u16 *)MEMMAP_PTR(SCRATCHPAD(0xFC)) - *(u16 *)MEMMAP_PTR(SCRATCHPAD(0xC4));
        }
        if ((push[1] < 0 ? -push[1] : push[1]) < (push[2] < 0 ? -push[2] : push[2])) {
            pos[1] += push[1];
            dst[1] += push[1];
            return func_80050BF4(push);
        }
        pos[2] += push[2];
        dst[2] += push[2];
        func_80050BB4(push);
        return 0;
    }
}

/* MATCHING since m7-lane6big16 (pc_functest func_8004FBE8.c still checks it against the asm's model). A callee of func_8004F44C; the x-axis twin of func_8004F8BC.
 * Moves the working point `pos` (S+0xC0, halfwords x y z) out of a wall along x or y; `dst` (S+0xC8, the step's target, same layout) moves alike when no wall is
 * touched. The pushes: push[0] = the edge S+0xF8 (`edge_sel` == 0) or S+0xF0 minus the working x S+0xC0, push[1] = S+0xF2 (motion S+0xD2 not negative) or S+0xFA
 * minus the working y S+0xC2 (16 bits); the wall probes func_80050A24 (x) and func_80050AFC (y) get them. When either reports a wall: with the y probe set and
 * |push[1]| < |push[0]|, pos[1] += push[1], S+0x102 = -push[1] and func_80050BF4(push) is the result; else pos[0] += push[0], S+0x100 = -push[0],
 * func_80050B74(push), 0. With neither, each push is redone from the nearer of its two edges (S+0xF0 against S+0xF8 for x, S+0xF2 against S+0xFA for y) and the
 * same choice of axis moves both `pos` and `dst`. */
s32 func_8004FBE8(s16 *pos, s16 *dst, s32 edge_sel) {
    s16 push[3];
    s32 wall_x, wall_y;

    if (edge_sel != 0) {
        push[0] = *(u16 *)MEMMAP_PTR(SCRATCHPAD(0xF0)) - *(u16 *)MEMMAP_PTR(SCRATCHPAD(0xC0));
    } else {
        push[0] = *(u16 *)MEMMAP_PTR(SCRATCHPAD(0xF8)) - *(u16 *)MEMMAP_PTR(SCRATCHPAD(0xC0));
    }
    if (*(s16 *)MEMMAP_PTR(SCRATCHPAD(0xD2)) >= 0) {
        push[1] = *(u16 *)MEMMAP_PTR(SCRATCHPAD(0xF2)) - *(u16 *)MEMMAP_PTR(SCRATCHPAD(0xC2));
    } else {
        push[1] = *(u16 *)MEMMAP_PTR(SCRATCHPAD(0xFA)) - *(u16 *)MEMMAP_PTR(SCRATCHPAD(0xC2));
    }
    wall_x = func_80050A24(push);
    wall_y = func_80050AFC(push);
    if (wall_x != 0 || wall_y != 0) {
        if (wall_y != 0) {
            if ((push[1] < 0 ? -push[1] : push[1]) < (push[0] < 0 ? -push[0] : push[0])) {
                pos[1] += push[1];
                *(s16 *)MEMMAP_PTR(SCRATCHPAD(0x102)) = -push[1];
                return func_80050BF4(push);
            }
        }
        pos[0] += push[0];
        *(s16 *)MEMMAP_PTR(SCRATCHPAD(0x100)) = -push[0];
        func_80050B74(push);
        return 0;
    } else {
        /* the nearer edge: |edge - working| compared in 32 bits, the push then taken in 16 */
        if ((*(s16 *)MEMMAP_PTR(SCRATCHPAD(0xF0)) - *(s16 *)MEMMAP_PTR(SCRATCHPAD(0xC0)) < 0
            ? *(s16 *)MEMMAP_PTR(SCRATCHPAD(0xC0)) - *(s16 *)MEMMAP_PTR(SCRATCHPAD(0xF0))
            : *(s16 *)MEMMAP_PTR(SCRATCHPAD(0xF0)) - *(s16 *)MEMMAP_PTR(SCRATCHPAD(0xC0))) <
            (*(s16 *)MEMMAP_PTR(SCRATCHPAD(0xF8)) - *(s16 *)MEMMAP_PTR(SCRATCHPAD(0xC0)) < 0
                ? *(s16 *)MEMMAP_PTR(SCRATCHPAD(0xC0)) - *(s16 *)MEMMAP_PTR(SCRATCHPAD(0xF8))
                : *(s16 *)MEMMAP_PTR(SCRATCHPAD(0xF8)) - *(s16 *)MEMMAP_PTR(SCRATCHPAD(0xC0)))) {
            push[0] = *(u16 *)MEMMAP_PTR(SCRATCHPAD(0xF0)) - *(u16 *)MEMMAP_PTR(SCRATCHPAD(0xC0));
        } else {
            push[0] = *(u16 *)MEMMAP_PTR(SCRATCHPAD(0xF8)) - *(u16 *)MEMMAP_PTR(SCRATCHPAD(0xC0));
        }
        if ((*(s16 *)MEMMAP_PTR(SCRATCHPAD(0xF2)) - *(s16 *)MEMMAP_PTR(SCRATCHPAD(0xC2)) < 0
            ? *(s16 *)MEMMAP_PTR(SCRATCHPAD(0xC2)) - *(s16 *)MEMMAP_PTR(SCRATCHPAD(0xF2))
            : *(s16 *)MEMMAP_PTR(SCRATCHPAD(0xF2)) - *(s16 *)MEMMAP_PTR(SCRATCHPAD(0xC2))) <
            (*(s16 *)MEMMAP_PTR(SCRATCHPAD(0xFA)) - *(s16 *)MEMMAP_PTR(SCRATCHPAD(0xC2)) < 0
                ? *(s16 *)MEMMAP_PTR(SCRATCHPAD(0xC2)) - *(s16 *)MEMMAP_PTR(SCRATCHPAD(0xFA))
                : *(s16 *)MEMMAP_PTR(SCRATCHPAD(0xFA)) - *(s16 *)MEMMAP_PTR(SCRATCHPAD(0xC2)))) {
            push[1] = *(u16 *)MEMMAP_PTR(SCRATCHPAD(0xF2)) - *(u16 *)MEMMAP_PTR(SCRATCHPAD(0xC2));
        } else {
            push[1] = *(u16 *)MEMMAP_PTR(SCRATCHPAD(0xFA)) - *(u16 *)MEMMAP_PTR(SCRATCHPAD(0xC2));
        }
        if ((push[1] < 0 ? -push[1] : push[1]) < (push[0] < 0 ? -push[0] : push[0])) {
            pos[1] += push[1];
            dst[1] += push[1];
            return func_80050BF4(push);
        }
        pos[0] += push[0];
        dst[0] += push[0];
        func_80050B74(push);
        return 0;
    }
}

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked against the asm and by pc_functest (func_8004FF14.c); no match attempt (division by a sum of products: a shape of its own). A callee
 * of func_8004F44C.
 * Moves the position pos (halfwords x y z) by the contact distances to the scratchpad's edges, for `mode` (0..3; another mode returns 0): dx = S+0xF8 (modes 0, 2)
 * or S+0xF0 (1, 3) minus (x - 4 for 0 and 2, x + 4 for 1 and 3), dz = S+0xF4 (0, 1) or S+0xFC (2, 3) minus (z + 4 for 0 and 1, z - 4 for 2 and 3) (32-bit); t = dx * dz,
 * den = dx * dx + dz * dz (a zero den is the asm's break 7: PS1_DIV, include/ps1ops.h), e[0] = (t * dz) / den and e[2] = (t * dx) / den (the products wrap in 32 bits, each quotient is kept in 16 bits),
 * e[1] = (S+0xD2 > 0 ? S+0xF2 : S+0xFA) - S+0xC2. With S+0xD2 nonzero, |e[0]| >= |e[1]| and |e[2]| >= |e[1]| (the second test only when the first fails) the y move is
 * made: pos[1] += e[1], S+0xFF = 0x20, S+0x102 = -e[1], result 1; every other case pos[0] += e[0], pos[2] += e[2], S+0x10C = -e[0], S+0x110 = -e[2],
 * func_80050B74(e), func_80050BB4(e), result 0. */
/* m7-cgen1a: FUNCTIONAL, 4 differing lines alone, 724 = 724 bytes: cc1 schedules dx * dx before dx * dz, the asm the other way round
 * (every source order tried); see docs/hard-m7-cgen1a.md. */
s32 func_8004FF14(s16 *pos, s32 mode) {
    typedef struct {s16 x, y, z;} Point;
    PS1_LAYOUT(Point, 6);
    Point *point = (Point *)pos;
    s16 e[3];
    s32 dx, dz, t, den;
    s32 px, pz;

    switch (mode) {
    case 0:
        px = point->x - 4;
        dx = *(s16 *)MEMMAP_PTR(SCRATCHPAD(0xF8)) - px;
        pz = point->z + 4;
        dz = *(s16 *)MEMMAP_PTR(SCRATCHPAD(0xF4)) - pz;
        break;
    case 1:
        px = point->x + 4;
        dx = *(s16 *)MEMMAP_PTR(SCRATCHPAD(0xF0)) - px;
        pz = point->z + 4;
        dz = *(s16 *)MEMMAP_PTR(SCRATCHPAD(0xF4)) - pz;
        break;
    case 2:
        px = point->x - 4;
        dx = *(s16 *)MEMMAP_PTR(SCRATCHPAD(0xF8)) - px;
        pz = point->z - 4;
        dz = *(s16 *)MEMMAP_PTR(SCRATCHPAD(0xFC)) - pz;
        break;
    case 3:
        px = point->x + 4;
        dx = *(s16 *)MEMMAP_PTR(SCRATCHPAD(0xF0)) - px;
        pz = point->z - 4;
        dz = *(s16 *)MEMMAP_PTR(SCRATCHPAD(0xFC)) - pz;
        break;
    default:
        return 0;
    }
    t = (u32)dx * (u32)dz;
    den = (u32)dx * (u32)dx;
    den += (u32)dz * (u32)dz;
    e[0] = PS1_DIV((s32)((u32)t * (u32)dz), den);
    e[2] = PS1_DIV((s32)((u32)t * (u32)dx), den);
    if (*(s16 *)MEMMAP_PTR(SCRATCHPAD(0xD2)) > 0) {
        e[1] = *(u16 *)MEMMAP_PTR(SCRATCHPAD(0xF2)) - *(u16 *)MEMMAP_PTR(SCRATCHPAD(0xC2));
    } else {
        e[1] = *(u16 *)MEMMAP_PTR(SCRATCHPAD(0xFA)) - *(u16 *)MEMMAP_PTR(SCRATCHPAD(0xC2));
    }
    if (*(s16 *)MEMMAP_PTR(SCRATCHPAD(0xD2)) == 0 || (e[0] < 0 ? -e[0] : e[0]) < (e[1] < 0 ? -e[1] : e[1])
        || (e[2] < 0 ? -e[2] : e[2]) < (e[1] < 0 ? -e[1] : e[1])) {
        point->x += e[0];
        point->z += e[2];
        *(s16 *)MEMMAP_PTR(SCRATCHPAD(0x10C)) = -(u16)e[0];
        *(s16 *)MEMMAP_PTR(SCRATCHPAD(0x110)) = -(u16)e[2];
        func_80050B74(e);
        func_80050BB4(e);
        return 0;
    }
    point->y += e[1];
    *(u8 *)MEMMAP_PTR(SCRATCHPAD(0xFF)) = 0x20;
    *(s16 *)MEMMAP_PTR(SCRATCHPAD(0x102)) = -(u16)e[1];
    return 1;
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_8004FF14);
#endif

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked against the asm and by pc_functest (func_800501E8.c); 88 differing lines (the shape of func_8004FF14 without the division). A callee of
 * func_8004F44C.
 * For `mode` (0..3; another mode returns 0) the distances to the scratchpad's edges, 16-bit values subtracted in 32 bits: dx = S+0xF8 (modes 0, 2) or S+0xF0 (1, 3)
 * minus x, dz = S+0xF4 (0, 1) or S+0xFC (2, 3) minus z (x and z the halfwords at pos +0 and +4; the loads are in this order: edge x, x, edge z, z). Of the two the smaller
 * in size keeps its sign pattern: |dz| < |dx| gives e[0] = +|dz| when dx > 0 else -|dz|, e[2] = dz; otherwise e[0] = dx, e[2] = +|dx| when dz > 0 else -|dx|.
 * e[1] = (S+0xD2 > 0 ? S+0xF2 : S+0xFA) - S+0xC2. With S+0xD2 nonzero and |e[0]| >= |e[1]| the y move is made: pos[1] += e[1], S+0xFF = 0x20, S+0x102 = -e[1], result 1;
 * every other case pos[0] += e[0], pos[2] += e[2], func_80050B74(e), func_80050BB4(e), result 0. */
/* mainretry4: FUNCTIONAL, 88 differing lines, 532 bytes; see docs/hard-m7-mainretry4.md. */
s32 func_800501E8(s16 *pos, s32 mode) {
    s16 e[3];
    s32 fx, fz, dx, dz, ax, az;

    switch (mode) {
    case 0:
        fx = *(s16 *)MEMMAP_PTR(SCRATCHPAD(0xF8));
        dx = pos[0];
        fz = *(s16 *)MEMMAP_PTR(SCRATCHPAD(0xF4));
        break;
    case 1:
        fx = *(s16 *)MEMMAP_PTR(SCRATCHPAD(0xF0));
        dx = pos[0];
        fz = *(s16 *)MEMMAP_PTR(SCRATCHPAD(0xF4));
        break;
    case 2:
        fx = *(s16 *)MEMMAP_PTR(SCRATCHPAD(0xF8));
        dx = pos[0];
        fz = *(s16 *)MEMMAP_PTR(SCRATCHPAD(0xFC));
        break;
    case 3:
        fx = *(s16 *)MEMMAP_PTR(SCRATCHPAD(0xF0));
        dx = pos[0];
        fz = *(s16 *)MEMMAP_PTR(SCRATCHPAD(0xFC));
        break;
    default:
        return 0;
    }
    dz = pos[2];
    dx = fx - dx;
    dz = fz - dz;
    ax = dx;
    if (ax < 0) {
        ax = -ax;
    }
    az = dz;
    if (az < 0) {
        az = -az;
    }
    if (az < ax) {
        if (dx > 0) {
            e[0] = az;
        } else {
            e[0] = -az;
        }
        e[2] = dz;
    } else {
        e[0] = dx;
        if (dz > 0) {
            e[2] = ax;
        } else {
            e[2] = -ax;
        }
    }
    if (*(s16 *)MEMMAP_PTR(SCRATCHPAD(0xD2)) > 0) {
        e[1] = *(u16 *)MEMMAP_PTR(SCRATCHPAD(0xF2)) - *(u16 *)MEMMAP_PTR(SCRATCHPAD(0xC2));
    } else {
        e[1] = *(u16 *)MEMMAP_PTR(SCRATCHPAD(0xFA)) - *(u16 *)MEMMAP_PTR(SCRATCHPAD(0xC2));
    }
    if (*(s16 *)MEMMAP_PTR(SCRATCHPAD(0xD2)) != 0) {
        s32 dy = e[1];
        ax = e[0];
        if (ax < 0) {
            ax = -ax;
        }
        if (dy >= 0 ? ax >= dy : ax >= -dy) {
            pos[1] += e[1];
            *(u8 *)MEMMAP_PTR(SCRATCHPAD(0xFF)) = 0x20;
            *(s16 *)MEMMAP_PTR(SCRATCHPAD(0x102)) = -(u16)e[1];
            return 1;
        }
    }
    pos[0] += e[0];
    pos[2] += e[2];
    func_80050B74(e);
    func_80050BB4(e);
    return 0;
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_800501E8);
#endif

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked against the asm and by pc_functest (func_80050400.c). Listed big stop (1,032 B), user decision 2026-10-06; a callee of
 * func_8004F44C. Not matched: 22 differing lines (1,016 B against 1,032): the last of the three x / z tests, whose branches cc1 lays out as one shared test where
 * the asm keeps a test and a jump per sign of e[2] (docs/hard-m7-lane6.md). The asm evaluates every |..| and the minimum anew at each use: ABS and MIN macros.
 * Moves the position arg0 (halfwords x y z; arg1 a second record of the same layout, moved alike) against the nearer of two contact edges per axis: e[0] is S+0xF0 or
 * S+0xF8 (S+0xF0 when its distance from x is less than the distance to S+0xF8), e[2] is S+0xF4 or S+0xFC the same way from z, e[1] is S+0xF2 (always when arg2 bit 1 is set)
 * or S+0xFA from y, each minus the coordinate (16 bits). With arg2 bit 0 set, |e[1]| < the smaller of |e[0]| and |e[2]| and S+0xFF & 0x30 clear: the y move,
 * arg0[1] += e[1], arg1[1] += e[1], S+0x102 = -e[1], the result is func_80050BF4(e). Otherwise the x move (arg0[0], arg1[0] += e[0], func_80050B74(e)) when |e[0]| < |e[2]|
 * or when neither |e[2]| < |e[0]| nor S+0xFF & 3, else the z move (arg0[2], arg1[2] += e[2], func_80050BB4(e)); result 0. (The asm also tests S+0xFF & 0xC on the way to
 * the third test; it cannot change the outcome, and the C keeps it as the asm has it.) */
#define SP16(off) (*(s16 *)MEMMAP_PTR(SCRATCHPAD(off)))
#define ABS(x) ((x) < 0 ? -(x) : (x))
#define MIN(a, b) ((a) < (b) ? (a) : (b))
s32 func_80050400(s16 *pos, s16 *pos2, s32 flags) {
    s16 e[3];

    if (ABS(SP16(0xF0) - pos[0]) < ABS(SP16(0xF8) - pos[0])) {
        e[0] = SP16(0xF0) - pos[0];
    } else {
        e[0] = SP16(0xF8) - pos[0];
    }
    if (ABS(SP16(0xF4) - pos[2]) < ABS(SP16(0xFC) - pos[2])) {
        e[2] = SP16(0xF4) - pos[2];
    } else {
        e[2] = SP16(0xFC) - pos[2];
    }
    if (flags & 2) {
        e[1] = SP16(0xF2) - pos[1];
    } else if (ABS(SP16(0xF2) - pos[1]) < ABS(SP16(0xFA) - pos[1])) {
        e[1] = SP16(0xF2) - pos[1];
    } else {
        e[1] = SP16(0xFA) - pos[1];
    }
    if (flags & 1) {
        if (ABS(e[1]) < MIN(ABS(e[0]), ABS(e[2])) && !(*(u8 *)MEMMAP_PTR(SCRATCHPAD(0xFF)) & 0x30)) {
            pos[1] += e[1];
            pos2[1] += e[1];
            SP16(0x102) = -e[1];
            return func_80050BF4(e);
        }
    }
    if (!(ABS(e[0]) > ABS(e[2]) || (*(u8 *)MEMMAP_PTR(SCRATCHPAD(0xFF)) & 3)) ||
        ((ABS(e[0]) < ABS(e[2]) || (*(u8 *)MEMMAP_PTR(SCRATCHPAD(0xFF)) & 0xC)) && ABS(e[0]) < ABS(e[2]))) {
        pos[0] += e[0];
        pos2[0] += e[0];
        func_80050B74(e);
        return 0;
    }
    pos[2] += e[2];
    pos2[2] += e[2];
    func_80050BB4(e);
    return 0;
}
#undef MIN
#undef ABS
#undef SP16
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_80050400);
#endif

/* Side test, x: nonzero when the halfword S+0xD0 is nonzero with |S+0xD0| >= |move[0]|, and the flag byte S+0xFF has bit 1 clear when move[0] > 0, bit 0 clear otherwise. */
s32 func_80050808(s16 *move) {
    s32 contact = *(s16 *)MEMMAP_PTR(SCRATCHPAD(0xD0));
    s32 bad = 0;
    s32 result;
    s32 step;

    if (contact == 0 || (step = move[0], (contact < 0 ? -contact : contact) < (step < 0 ? -step : step))) {
        bad = 1;
    }
    result = bad ^ 1;
    if (result != 0) {
        if (move[0] > 0) {
            if (!(*(u8 *)MEMMAP_PTR(SCRATCHPAD(0xFF)) & 2)) {
                result &= 1;
            } else {
                result = 0;
            }
        } else {
            if (!(*(u8 *)MEMMAP_PTR(SCRATCHPAD(0xFF)) & 1)) {
                result &= 1;
            } else {
                result = 0;
            }
        }
    }
    return result;
}

/* The same for z: S+0xD4, move[2], bits 3 / 2 of S+0xFF. */
s32 func_800508BC(s16 *move) {
    s32 contact = *(s16 *)MEMMAP_PTR(SCRATCHPAD(0xD4));
    s32 bad = 0;
    s32 result;
    s32 step;

    if (contact == 0 || (step = move[2], (contact < 0 ? -contact : contact) < (step < 0 ? -step : step))) {
        bad = 1;
    }
    result = bad ^ 1;
    if (result != 0) {
        if (move[2] > 0) {
            if (!(*(u8 *)MEMMAP_PTR(SCRATCHPAD(0xFF)) & 8)) {
                result &= 1;
            } else {
                result = 0;
            }
        } else {
            if (!(*(u8 *)MEMMAP_PTR(SCRATCHPAD(0xFF)) & 4)) {
                result &= 1;
            } else {
                result = 0;
            }
        }
    }
    return result;
}

/* The same for y: S+0xD2, move[1], bits 5 / 4 of S+0xFF. */
s32 func_80050970(s16 *move) {
    s32 contact = *(s16 *)MEMMAP_PTR(SCRATCHPAD(0xD2));
    s32 bad = 0;
    s32 result;
    s32 step;

    if (contact == 0 || (step = move[1], (contact < 0 ? -contact : contact) < (step < 0 ? -step : step))) {
        bad = 1;
    }
    result = bad ^ 1;
    if (result != 0) {
        if (move[1] > 0) {
            if (!(*(u8 *)MEMMAP_PTR(SCRATCHPAD(0xFF)) & 0x20)) {
                result &= 1;
            } else {
                result = 0;
            }
        } else {
            if (!(*(u8 *)MEMMAP_PTR(SCRATCHPAD(0xFF)) & 0x10)) {
                result &= 1;
            } else {
                result = 0;
            }
        }
    }
    return result;
}

/* Side test without the length condition, x: S+0xD0 nonzero and S+0xFF bit 1 (move[0] > 0) or bit 0 clear. */
s32 func_80050A24(s16 *move) {
    s32 result = *(s16 *)MEMMAP_PTR(SCRATCHPAD(0xD0)) != 0;

    if (result != 0) {
        if (move[0] > 0) {
            if (!(*(u8 *)MEMMAP_PTR(SCRATCHPAD(0xFF)) & 2)) {
                result &= 1;
            } else {
                result = 0;
            }
        } else {
            if (!(*(u8 *)MEMMAP_PTR(SCRATCHPAD(0xFF)) & 1)) {
                result &= 1;
            } else {
                result = 0;
            }
        }
    }
    return result;
}

/* As func_80050A24 for z: S+0xD4, move[2], bits 3 / 2. */
s32 func_80050A90(s16 *move) {
    s32 result = *(s16 *)MEMMAP_PTR(SCRATCHPAD(0xD4)) != 0;

    if (result != 0) {
        if (move[2] > 0) {
            if (!(*(u8 *)MEMMAP_PTR(SCRATCHPAD(0xFF)) & 8)) {
                result &= 1;
            } else {
                result = 0;
            }
        } else {
            if (!(*(u8 *)MEMMAP_PTR(SCRATCHPAD(0xFF)) & 4)) {
                result &= 1;
            } else {
                result = 0;
            }
        }
    }
    return result;
}

/* As func_80050A24 for y: S+0xD2, move[1], bits 5 / 4. */
s32 func_80050AFC(s16 *move) {
    s32 result = *(s16 *)MEMMAP_PTR(SCRATCHPAD(0xD2)) != 0;

    if (result != 0) {
        if (move[1] > 0) {
            if (!(*(u8 *)MEMMAP_PTR(SCRATCHPAD(0xFF)) & 0x20)) {
                result &= 1;
            } else {
                result = 0;
            }
        } else {
            if (!(*(u8 *)MEMMAP_PTR(SCRATCHPAD(0xFF)) & 0x10)) {
                result &= 1;
            } else {
                result = 0;
            }
        }
    }
    return result;
}

/* Y-move test: nonzero when move[1] is not zero. */
s32 func_80050B68(s16 *move) {
    return move[1] != 0;
}

/* Records an x move: when S+0xFF has bit 0 or 1 set the halfword S+0x106 is cleared; S+0xFF becomes 1 when move[0] > 0, else 2. */
void func_80050B74(s16 *move) {
    u8 *flag_byte = MEMMAP_PTR(SCRATCHPAD(0xFF));

    if (*flag_byte & 0x3) {
        *(s16 *)MEMMAP_PTR(SCRATCHPAD(0x106)) = 0;
    }
    if (*move > 0) {
        *flag_byte = 1;
    } else {
        *flag_byte = 2;
    }
}

/* Records a z move: when S+0xFF has bit 2 or 3 set the halfword S+0x10A is cleared; S+0xFF becomes 4 when move[2] > 0, else 8. */
void func_80050BB4(s16 *move) {
    u8 *flag_byte = MEMMAP_PTR(SCRATCHPAD(0xFF));

    if (*flag_byte & 0xC) {
        *(s16 *)MEMMAP_PTR(SCRATCHPAD(0x10A)) = 0;
    }
    if (move[2] > 0) {
        *flag_byte = 4;
    } else {
        *flag_byte = 8;
    }
}

/* Records a y move: S+0xFF becomes 0x10 and the result 0 when move[1] > 0, else S+0xFF becomes 0x20 and the result 1. */
s32 func_80050BF4(s16 *move) {
    if (move[1] > 0) {
        *(u8 *)MEMMAP_PTR(SCRATCHPAD(0xFF)) = 0x10;
        return 0;
    }
    *(u8 *)MEMMAP_PTR(SCRATCHPAD(0xFF)) = 0x20;
    return 1;
}

/* What func_800514FC finds for an actor record: the position and angle in the stage's coordinates, the entry's type and its parameter. */
typedef struct {
    s16 pos[4]; /* 0x00: x, y, z, angle */
    u16 type;   /* 0x08, the entry's high byte of h4: what the switch below tests */
    u16 param;  /* 0x0A */
} Stg_hit;
PS1_LAYOUT(Stg_hit, 0xC);

/* One 0x18-byte entry of the stage's list at scratchpad 0x50 (the first halfword -1 ends it). */
typedef struct {
    s16 flags;  /* 0x00 */
    s16 kind;   /* 0x02 */
    s16 h4;     /* 0x04 */
    u8 b6;      /* 0x06 */
    u8 b7;      /* 0x07 */
    s16 pos[4]; /* 0x08: x, y, z, angle of the trigger */
    s16 dst[4]; /* 0x10: the same for where it leads */
} Stg_ent;
PS1_LAYOUT(Stg_ent, 0x18);


#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked against the asm by hand and by make nonmatching-check; by the native test src/pc/functest/func_80050C2C.c. Near-match:
 * 231 differing lines, same size (score 1065; it was 524 lines, 2176 vs 2256 bytes, score 28936; most of the lines are the jump table's .rodata
 * offsets in the nonmatching link, which move with other files' tables: 980 earlier the same day). What is left is register allocation only: the type
 * lives in s3 here and in s4 in the original, so its every use differs by a register name, and case 3's loop has a0 and a1 swapped (the entry pointer
 * and the hit's z). Not moved by where the type is read (four forms), q's type (four), case 3's tests (five forms) or the locals' order (41 orders);
 * the farm permuter (20 min, 8 cores, 38329 iterations) got 180 against its base 235 only inside a `do { } while (0)`, which is not kept. */
extern u8 D_8008AA44[], D_8008AA50[], D_8008AA58[], D_8008AA60[], D_8008AA68[], D_8008AA6C[], D_8008AA70[]; /* by type, or by the parameter's low nibble */
extern u32 D_800C1C84[];
extern u16 D_800C1C8A[];
s32 func_800514FC(u8 *rec, u32 vec, Stg_hit *out);
s32 func_80051970(u8 *rec);
s32 func_800519E4(Stg_ent *ent);
s32 func_80051A78(Stg_ent *ent);
void func_8001F6C4(void);
void func_80063BC8(s32 a, s32 b, s32 c, s32 d);

typedef struct {
    s16 v[4];
} Stg_quad; /* the four halfwords of a position (x, y, z, angle), copied as one */

/* The actor record's trigger test: func_800514FC looks the record's position up in the stage's trigger data and fills the hit (type and parameter in
 * its last two halfwords); then by type: 1 and 8 and 2/4/5/6 and 3 search the scratchpad list (0x50) for the entry at the hit's position and fill
 * the request record at D_800C3558 (modes -1 and 2, or the transfer of case 3 with its sound and file request), 0x10 nudges the record, and the
 * rest call func_80063BC8 with a byte from the type's table or set a flag. Records whose high nibble of +1 is clear are checked for +0xBD (zero
 * here) and passed to func_80051970 (the gate), the others are not. Returns the type, or 0 when nothing was found. The raw record offsets (+0x14.. +0xBD)
 * are the actor record's PS1 layout. */
u16 func_80050C2C(u8 *rec) {
    Stg_hit h;
    u8 *gate; /* rec, or 0 when the record's high nibble of +1 is set: the gate is skipped then */
    Stg_ent *ent;
    u32 type;
    u16 par;

    if (func_800514FC(rec, *(u32 *)(rec + 0x78), &h) == 0) {
        return 0;
    }
    gate = NULL;
    if ((rec[1] & 0xF0) == 0) {
        gate = rec;
        if (*(s8 *)(gate + 0xBD) != 0) {
            return 0;
        }
    }
    type = h.type;
    par = h.param;
    switch (type) {
    case 1:
        if (gate == NULL) {
            break;
        }
        for (ent = PS1_P(Stg_ent, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x50))); ent->flags != -1; ent++) {
            if (h.pos[0] == ent->pos[0] && h.pos[1] == ent->pos[1] && h.pos[2] == ent->pos[2]) {
                goto shift;
            }
        }
        break;
    case 2:
    case 4:
    case 5:
    case 6:
        if (func_80051970(gate) == 0) {
            break;
        }
        for (ent = PS1_P(Stg_ent, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x50))); ent->flags != -1; ent++) {
            if (h.pos[0] == ent->pos[0] && h.pos[1] == ent->pos[1] && h.pos[2] == ent->pos[2] &&
                (((h.pos[3] - ent->pos[3]) + 0x200) & 0xFFF) < 0x401) {
                if (func_800519E4(ent) != 0) {
                    break;
                }
                if (func_80051A78(ent) != 0) {
                    break;
                }
                D_800C3558[0].mode = 2;
                *(Stg_quad *)D_800C3558[0].dst = *(Stg_quad *)ent->dst;
                D_800C3558[0].ang = ent->dst[3];
                D_800C3558[0].b16 = ent->b6;
                D_800C3558[0].b17 = ent->b7;
                D_800C3558[0].b15 = 0;
                D_800C3558[0].b19 = 0x15;
                D_800C3558[0].b18 = 2;
                func_8001F6C4();
                break;
            }
        }
        break;
    case 3: {
        s32 hit_x, hit_z;
        if (func_80051970(gate) == 0) {
            break;
        }
        hit_x = h.pos[0];
        hit_z = h.pos[2];
        for (ent = PS1_P(Stg_ent, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x50))); ent->flags != -1; ent++) {
            s32 q;

            if (hit_x != ent->pos[0] || h.pos[1] != ent->pos[1] || hit_z != ent->pos[2]) {
                continue;
            }
            if ((((h.pos[3] - ent->pos[3]) + 0x200) & 0x400) != 0) {
                continue;
            }
            q = (((h.pos[3] + 0x200) / 1024)) & 3;
            if (q == 0 && *(s16 *)(rec + 0x18) < hit_z) { /* PS1-layout */
                continue;
            }
            if (q == 1 && *(s16 *)(rec + 0x14) < hit_x) { /* PS1-layout */
                continue;
            }
            if (q == 2 && hit_z < *(s16 *)(rec + 0x18)) { /* PS1-layout */
                continue;
            }
            if (q == 3 && hit_x < *(s16 *)(rec + 0x14)) { /* PS1-layout */
                continue;
            }
            if (func_800519E4(ent) != 0) {
                break;
            }
            if (ent->flags & 0x8000) {
                goto transfer;
            }
            func_8001DA8C(0x7B1);
            break;
        }
        break;
    }
    case 8:
        if (func_80051970(gate) == 0) {
            break;
        }
        for (ent = PS1_P(Stg_ent, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x50))); ent->flags != -1; ent++) {
            if (h.pos[0] == ent->pos[0] && h.pos[1] == ent->pos[1] && h.pos[2] == ent->pos[2]) {
                if (func_800519E4(ent) != 0) {
                    break;
                }
                D_800C3558[0].mode = 2;
                *(Stg_quad *)D_800C3558[0].dst = *(Stg_quad *)ent->dst;
                D_800C3558[0].ang = ent->dst[3];
                D_800C3558[0].b16 = ent->b6;
                D_800C3558[0].b17 = ent->b7;
                D_800C3558[0].b15 = 0;
                D_800C3558[0].b19 = 0x15;
                D_800C3558[0].b18 = 2;
                func_8001F6C4();
                break;
            }
        }
        break;
    case 0x10:
        if (*(s8 *)(rec + 0x74) == 0 && Sce_flag_test(0x60F) != 0) { /* PS1-layout */
            *(u16 *)(rec + 0x14) += 8;
            *(s32 *)(rec + 0x1C) += 0x80000;
        }
        break;
    case 0x20: case 0x21: case 0x22: case 0x23: case 0x24: case 0x25: case 0x26: case 0x27: case 0x2A: case 0x2B:
    case 0x30: case 0x31: case 0x32: case 0x33: case 0x34: case 0x35: case 0x36: case 0x37: case 0x39: case 0x3A:
    case 0x3C: case 0x3D: case 0x3E: case 0x3F: case 0x40: case 0x41: case 0x42: case 0x43: case 0x45: case 0x46:
    case 0x47: case 0x48: case 0x49: case 0x55:
        if (func_80051970(gate) != 0) {
            func_80063BC8(0, 0, 0, D_8008AA58[type] + (par & 0xF));
        }
        break;
    case 0x61: case 0x62: case 0x63: case 0x64:
        if (func_80051970(gate) != 0) {
            func_80063BC8(0, 0x10, 0, D_8008AA58[type] + (par & 0xF));
        }
        break;
    case 0x2C:
    case 0x2D:
        if (func_80051970(gate) != 0) {
            func_80063BC8(0, 0, 0, D_8008AA6C[par & 0xF]);
        }
        break;
    case 0x2F:
        if (func_80051970(gate) != 0) {
            func_80063BC8(0, 0, 0, D_8008AA44[par & 0xF]);
        }
        break;
    case 0x38:
        if (func_80051970(gate) != 0) {
            func_80063BC8(0, 0, 0, D_8008AA60[par & 0xF]);
        }
        break;
    case 0x3B:
        if (func_80051970(gate) != 0) {
            func_80063BC8(0, 0, 0, D_8008AA68[par & 0xF]);
        }
        break;
    case 0x44:
        if (func_80051970(gate) != 0) {
            func_80063BC8(0, 0, 0, D_8008AA50[par & 0xF]);
        }
        break;
    case 0x50:
        if (func_80051970(gate) != 0) {
            if ((par & 0xFF) == 0) {
                func_80063BC8(0, 0, 0, 6);
            } else if (Game_stage[0] == STAGE_CARDON_RUINS) {
                if (Sce_flag_test(0x1E) == 0) {
                    func_8001DA8C(0x608);
                }
            } else if (Sce_flag_test(0x27) == 0) {
                func_8001DA8C(0x605);
            }
        }
        break;
    case 0x52:
        if (func_80051970(gate) != 0) {
            if ((par & 0xFF) == 0) {
                if (Sce_flag_test(0x44) == 0) {
                    func_80063BC8(0, 0, 0, 0xC);
                }
            } else if (Sce_flag_test(0x49) == 0) {
                func_80063BC8(0, 0, 0, 0x11);
            }
        }
        break;
    case 0x53:
        if (func_80051970(gate) != 0 && (par & 0xFF) == 0) {
            if (Sce_flag_test(0x56) == 0) {
                D_800C1C8A[0] |= 0x40;
            } else {
                func_80063BC8(0, 0, 0, 1);
            }
        }
        break;
    case 0x54:
        if (func_80051970(gate) != 0) {
            D_800C1C84[0] |= 1 << PS1_SHIFT_COUNT(par);
        }
        break;
    case 0x56:
        if (func_80051970(gate) != 0 && (par & 0xFF) == 0) {
            func_80063BC8(0, 0, 0, 0x1C);
        }
        break;
    shift:
        D_800C3558[0].mode = -1;
        /* PS1-layout: the gate record's x +0x14, y +0x16, z +0x18 and angle +0x56 */
        D_800C3558[0].dst[0] = ent->dst[0] + *(u16 *)(gate + 0x14) - ent->pos[0];
        D_800C3558[0].dst[1] = *(u16 *)(gate + 0x16);
        D_800C3558[0].dst[2] = ent->dst[2] + *(u16 *)(gate + 0x18) - ent->pos[2];
        D_800C3558[0].ang = *(u16 *)(gate + 0x56);
        D_800C3558[0].b16 = ent->b6;
        D_800C3558[0].b17 = ent->b7;
        D_800C3558[0].b15 = 0;
        break;
    transfer:
        *(Stg_quad *)D_800C3558[0].pos = *(Stg_quad *)h.pos;
        *(Stg_quad *)D_800C3558[0].dst = *(Stg_quad *)ent->dst;
        D_800C3558[0].h10 = ent->pos[3];
        D_800C3558[0].ang = ent->dst[3];
        D_800C3558[0].b16 = ent->b6;
        D_800C3558[0].b17 = ent->b7;
        D_800C3558[0].b19 = 0xA;
        D_800C3558[0].b15 = 0;
        D_800C3558[0].b18 = 2;
        func_8002EE90(0x56, 5);
        func_8001DA8C(0x7B0);
        func_8001F6C4();
        break;
    case 0x60:
        if (func_80051970(gate) != 0) {
            func_80063BC8(0, 0x10, 0, D_8008AA70[par & 0xF]);
        }
        break;
    }
    return type;
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_80050C2C);
#endif

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked against the asm by hand and by make nonmatching-check; by the native test src/pc/functest/func_800514FC.c. m7-lane6big6 brought it from
 * 243 differing lines, 1,068 of 1,140 bytes, score 14,680 to 47 lines, 1,144 bytes, score 925 (tools/diff.py --nonmatching): `mov` copied from the record and `pos` from it, the
 * identity a word at a time, func_8004B3C0's body written out, the cell's list through its KUSEG address, the probe copy in both arms. The residue is the box test's call: the
 * asm passes a0 alone (a1 keeps the 0x1F8000C0 the copy left), and the typed call loads a1 again after the join (8 bytes). m7-lane6big8: the cell's list as its own
 * pointer (925 -> 895); the one-argument call on the PS1 side only (a VERSION_PC site) measures 335, not a match: the identity's first word is stored before
 * RotMatrixY's arguments where the asm stores it in the call's delay slot, and the record pointers swap s3/s4 and s1/s2, so the site is not kept. */
/* The trigger lookup of an actor record: moves the record's position 0x40 units along its heading (the rotation about Y by the halfword at +0x56 applied
 * to (0, 0, -0x40)), lists the cells Map_cells_around_point finds for the unmoved position, and walks each cell's boxes (the 12-byte records of the table at
 * scratchpad 0x4C, as func_80048EA4 does) for a trigger part: a part whose halfword at +4 is 0x100 or more, whose box test (D_8008AA24 by the high
 * nibble of the low byte, called with the box and the stale register value 0x1F8000C0 the asm leaves in a1) accepts the probe point (the moved position
 * when bit 15 of the part's halfword +6 is set, else the unmoved one) and whose sub-parts, cut by func_8004A060, enclose the probe height (scratchpad
 * 0xC2). A hit fills the 12 bytes at `out` (x, y, z at the box and part centres, the record's angle, the part's type byte and its +6 halfword) and
 * returns 1; none zeroes out[4] and out[5] and returns 0. `vec`, when not 0, is a PS1 address of three words that go to scratchpad 0x124..0x12C (else
 * zeros). The raw offsets are the actor record's and the stage data's PS1 layout. */
s32 func_800514FC(u8 *rec, u32 vec, Stg_hit *out) {
    SVECTOR pos; /* the record's position as it is */
    SVECTOR mov; /* the same moved along the heading */
    u16 org[3];  /* the cell record's position */
    s16 box[6];  /* x0, x1, z0, z1 of the box under test, then the part's two heights */
    SVECTOR fwd;
    SVECTOR rot;
    MATRIX m;
    u32 *mw = (u32 *)&m; /* PS1-layout: the identity is set a word at a time, as the asm does (the pad halfword after m[2][2] cleared with it) */
    s32 n;

    mov = *(SVECTOR *)(rec + 0x14); /* PS1-layout */
    pos = mov;
    n = Map_cells_around_point(&pos, 0);
    mw[1] = 0;
    mw[2] = 0x1000;
    mw[3] = 0;
    mw[4] = 0x1000;
    mw[5] = 0;
    mw[6] = 0;
    mw[7] = 0;
    mw[0] = 0x1000;
    RotMatrixY(*(s16 *)(rec + 0x56), &m); /* PS1-layout */
    fwd.vx = 0;
    fwd.vy = 0;
    fwd.vz = -0x40;
    ApplyMatrixSV(&m, &fwd, &rot);
    mov.vx = mov.vx + rot.vx;
    mov.vz = mov.vz + rot.vz;
    if (vec != 0) { /* func_8004B3C0's body, written out here */
        s32 component = PS1_P(Vec3i, vec)->x;
        *(s32 *)MEMMAP_PTR(SCRATCHPAD(0x124)) = component;
        component = PS1_P(Vec3i, vec)->y;
        *(s32 *)MEMMAP_PTR(SCRATCHPAD(0x128)) = component;
        component = PS1_P(Vec3i, vec)->z;
        *(s32 *)MEMMAP_PTR(SCRATCHPAD(0x12C)) = component;
    } else {
        *(s32 *)MEMMAP_PTR(SCRATCHPAD(0x124)) = 0;
        *(s32 *)MEMMAP_PTR(SCRATCHPAD(0x128)) = 0;
        *(s32 *)MEMMAP_PTR(SCRATCHPAD(0x12C)) = 0;
    }
    while (n-- != 0) {
        s32 tile;
        u8 *cell, *list, *ent;

        tile = Map_tile_by_index(((s16 *)MEMMAP_PTR(SCRATCHPAD(0x118)))[n]);
        if (tile <= 0) {
            continue;
        }
        cell = PS1_P(u8, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x4C))) + tile * 0xC;
        list = PS1_KUSEG_P(u8, *(u32 *)(cell + 8) & PSX_TAG_ADDR_MASK); /* PS1-layout */
        if (*(u16 *)(cell + 6) & 0xFFF) { /* PS1-layout */
            ent = PS1_P(u8, *(u32 *)(list + 4)); /* PS1-layout */
        } else {
            ent = PS1_P(u8, *(u32 *)(list + 8)); /* PS1-layout */
        }
        org[0] = *(u16 *)(cell + 0); /* PS1-layout */
        org[1] = *(u16 *)(cell + 2); /* PS1-layout */
        org[2] = *(u16 *)(cell + 4); /* PS1-layout */
        if (*(u32 *)(ent + 8) == 0) { /* PS1-layout */
            continue;
        }
        do {
            u8 *part;
            u8 *q;
            s32 cnt;

            box[0] = org[0] + *(u16 *)(ent + 0); /* PS1-layout */
            box[1] = org[0] + *(u16 *)(ent + 2); /* PS1-layout */
            box[2] = org[2] + *(u16 *)(ent + 4); /* PS1-layout */
            box[3] = org[2] + *(u16 *)(ent + 6); /* PS1-layout */
            part = PS1_P(u8, *(u32 *)(ent + 8)); /* PS1-layout */
            if (*(u16 *)(part + 4) >= 0x100) { /* PS1-layout */
                if (*(u16 *)(part + 6) & 0x8000) { /* PS1-layout */
                    *(SVECTOR *)MEMMAP_PTR(SCRATCHPAD(0xC0)) = mov;
                } else {
                    *(SVECTOR *)MEMMAP_PTR(SCRATCHPAD(0xC0)) = pos;
                }
                if (PS1_FN(BoxTestFn, D_8008AA24[(*(u16 *)(part + 4) & 0xF0) >> 4])(box, SCRATCHPAD(0xC0)) != 0) { /* PS1-layout */
                    cnt = *(s32 *)(ent + 0xC); /* PS1-layout */
                    q = part + 4; /* PS1-layout */
                    do {
                        s16 floor;

                        box[4] = org[1] + *(u16 *)(part + 0) - *(u16 *)MEMMAP_PTR(SCRATCHPAD(0x12E)); /* PS1-layout */
                        box[5] = org[1] + *(u16 *)(q - 2) - *(u16 *)MEMMAP_PTR(SCRATCHPAD(0x12C)); /* PS1-layout */
                        func_8004A060(box, *(u8 *)q);
                        floor = *(s16 *)MEMMAP_PTR(SCRATCHPAD(0xC2));
                        if (floor > box[4] && floor < box[5]) {
                            out->pos[0] = org[0] + (*(s16 *)(ent + 0) + *(s16 *)(ent + 2)) / 2; /* PS1-layout */
                            out->pos[1] = org[1] + (*(s16 *)(part + 0) + *(s16 *)(part + 2)) / 2; /* PS1-layout */
                            out->pos[2] = org[2] + (*(s16 *)(ent + 4) + *(s16 *)(ent + 6)) / 2; /* PS1-layout */
                            out->pos[3] = *(u16 *)(rec + 0x56); /* PS1-layout */
                            out->type = *(u16 *)(part + 4) >> 8; /* PS1-layout */
                            out->param = *(u16 *)(part + 6); /* PS1-layout */
                            return 1;
                        }
                        q += 8; /* PS1-layout */
                        part += 8; /* PS1-layout */
                    } while (--cnt != 0);
                }
            }
            ent += 0x10; /* PS1-layout */
        } while (*(u32 *)(ent + 8) != 0); /* PS1-layout */
    }
    out->type = 0;
    out->param = 0;
    return 0;
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_800514FC);
#endif

s32 func_8004324C(s8 *arg0);

/* The gate of an actor record's trigger: 1 when the record exists, its word at +0x184 is clear, its state byte at +9 is 0, 1 or 4, its halfword at
 * +0x11E shares a bit with the one at +0x136 and func_8004324C (the busy test) says no; else 0 (PS1-layout offsets). */
s32 func_80051970(u8 *rec) {
    if (rec != NULL) {
        u32 state = rec[9];
        u16 mask = *(u16 *)(rec + 0x11E);

        if (*(s32 *)(rec + 0x184) == 0) {
            if (state < 2 || state == 4) {
                if ((*(u16 *)(rec + 0x136) & mask) != 0) {
                    if (func_8004324C((s8 *)rec) == 0) {
                        return 1;
                    }
                }
            }
        }
    }
    return 0;
}

void func_80063BC8(s32 a0, s32 a1, s32 a2, s32 a3);

/* The check of a trigger entry: 1 unless neither flag 0x7E0 nor the one 0x7E0 plus the entry's low five bits is set (then 0); with neither of
 * 0x7C0 and 0x7C0 plus those bits set, it also posts the entry's halfword at +4 through func_80063BC8. */
s32 func_800519E4(Stg_ent *ent) {
    if (Sce_flag_test(0x7E0) == 0) {
        if (Sce_flag_test((ent->flags & 0x1F) | 0x7E0) == 0) {
            return 0;
        }
    }
    if (Sce_flag_test(0x7C0) != 0) {
        return 1;
    }
    if (Sce_flag_test((ent->flags & 0x1F) | 0x7C0) != 0) {
        return 1;
    }
    func_80063BC8(0, 0, 0, ent->h4);
    return 1;
}

extern s8 D_800C1B62[];

/* The pickup of a trigger entry by its kind (halfword at +2): kind 1 (while the byte D_800C1B62 is 0, and flag 0x2C is set) and kinds 2 and 3
 * (flag 0x28 / 0x29 clear, which sets it) start the scene 0x1B / 0x18 / 0x27 through func_8001DDE4 and return 1; anything else returns 0. */
/* MATCHING (m7-swfix21; was FUNCTIONAL, 17 differing lines): kind 0 shares the default's return (the case tree tests 1 first, then < 2), and each
 * case makes its own func_8001DDE4 call and return 1, which cc1 merges into one tail. Native test src/pc/functest/func_80051A78.c (kept). */
s32 func_80051A78(Stg_ent *ent) {
    switch (ent->kind) {
    case 0:
    default:
        return 0;
    case 1:
        if (D_800C1B62[0] != 0) {
            return 0;
        }
        if (Sce_flag_test(0x2C) == 0) {
            return 0;
        }
        func_8001DDE4(0x1B);
        return 1;
    case 2:
        if (Sce_flag_test(0x28) != 0) {
            return 0;
        }
        func_8001DA8C(0x28);
        func_8001DDE4(0x18);
        return 1;
    case 3:
        if (Sce_flag_test(0x29) != 0) {
            return 0;
        }
        func_8001DA8C(0x29);
        func_8001DDE4(0x27);
        return 1;
    }
}

extern u32 D_80098894[], D_80098898[]; /* pointer variables (C1: u32); [] keeps lui addressing (outside the gp window) */
extern u8 D_800BC058[], D_800BC360[]; /* extents unknown */

/* Points the two queue cursors at the start of their buffers: D_80098894 (the hit-test queue, see the next function) at D_800BC058 and
 * D_80098898 (the queue of targets) at D_800BC360.
 * MATCHING (m7-swfix16; was FUNCTIONAL): the C was already byte for byte the asm with the []-declared pointer variables, the form the
 * matched func_800629F0 uses for its unsized externs; it was kept FUNCTIONAL only for that declaration. */
void Hit_queues_reset(void) {
    D_80098894[0] = PS1_A(D_800BC058);
    D_80098898[0] = PS1_A(D_800BC360);
}

/* A queued test of one object against the targets: the object's address, the kind 0..7, an argument and a value. */
typedef struct {
    u32 obj;
    s16 kind;
    s16 arg;
    u32 val;
} HitRec;
PS1_LAYOUT(HitRec, 12);

/* Queues a test of the object (when its flag byte has bit 0 or 1): appends the 12-byte record {object, kind, arg, val} at *D_80098894, which advances. */
/* (pp is loaded before the test and reassigned, as in func_80051BAC: that makes the final store reload the address, as the asm does.) */
void func_80051B68(u8 *rec, s32 kind, s32 arg, u32 val) {
    u32 *pp;

    pp = D_80098894;
    if ((rec[0] & 3) != 0U) {
        u32 w = pp[0];
        HitRec *q;

        pp = PS1_P(u32, w);
        q = (HitRec *)pp;
        q->obj = PS1_A(rec);
        q->kind = kind;
        q->arg = arg;
        q->val = val;
        D_80098894[0] = w + 12;
    }
}

/* Queues the record (a pointer-sized word at *D_80098898, which then advances) when its flag byte has bit 0 or 1, and clears its halfword +0x7C. */
void func_80051BAC(u8 *rec) {
    u32 new_var;
    int new_var2;
    u32 *new_var3;

    new_var3 = D_80098898;
    if ((rec[0] & 3) != 0U) {
        u32 q = new_var3[0];

        new_var2 = PS1_A(rec);
        new_var3 = PS1_P(u32, q);
        *new_var3 = new_var2;
        new_var = q;
        new_var2 = 4;
        D_80098898[0] = new_var2 + new_var;
    }
    *((u16 *)(rec + 0x7C)) = 0;
}

#ifdef NON_MATCHING
/* FUNCTIONAL: instruction-derived queue fixture in src/pc/functest/func_80051BE4.c. */
extern u8 D_8009A784[]; /* a work block (PS1-layout); the helpers get its address minus 0x14 */
s32 Contact_move_target(u32 obj, u32 target, s32 arg, s32 mode);

/* Runs the queued tests (the 12-byte records from D_800BC058 to D_80098894) against every queued target (the words from D_800BC360 to D_80098898):
 * a record about the target itself is skipped; kinds 0 and 2 call Contact_move_target (mode 0 / 1) and 1 and 3 func_80051F08 (flag 0 / 1) on the record,
 * kinds 4..7 first copy the object's three halfwords (+0x38..+0x3C) and two words (+0x14, +0x44) into the work block D_8009A784 (each halfword
 * twice, and shifted up 16 as a word twice) and call the same pair on the block (kinds 4, 6 Contact_move_target with -1 and mode 1; kinds 5, 7
 * func_80051F08 with -1 and flag 1); anything else tests nothing. The first nonzero result is stored in the target's halfword +0x7C and the
 * same target is tested again, up to nine times, then the next one. Last empties both queues. */
/* Complete contact work block, including the two coordinate copies and vectors. */
typedef struct {
    u16 position[3], reserved06;
    u32 fixed[3], reserved14;
    u16 position2[3], reserved1E;
    u32 fixed2[3], reserved2C;
    s16 zero30[3]; u8 reserved36[0xA];
    s16 zero40[3]; u8 reserved46[0x1E];
    u32 word64; u8 reserved68[0xC]; u32 word74;
} ContactQueueWork;
PS1_LAYOUT(ContactQueueWork, 0x78);
void func_80051BE4(void) {
    u32 *tgt = (u32 *)D_800BC360; /* PS1-layout */
    HitRec *rec;
    ContactQueueWork *w;
    u8 *o;
    s32 n = 0;
    s32 hit;
    u32 a, b, c;

    if (tgt != PS1_P(u32, D_80098898[0])) {
        do {
            hit = 0;
            rec = (HitRec *)D_800BC058;
            if (rec != PS1_P(HitRec, D_80098894[0])) {
                do {
                    hit = 0;
                    if (rec->obj != *tgt) {
                        switch ((u32)rec->kind) {
                        case 0:
                            hit = Contact_move_target(rec->obj, *tgt, rec->arg, 0);
                            break;
                        case 1:
                            hit = func_80051F08(rec->obj, *tgt, rec->obj, rec->arg, rec->val, 0);
                            break;
                        case 2:
                            hit = Contact_move_target(rec->obj, *tgt, rec->arg, 1);
                            break;
                        case 3:
                            hit = func_80051F08(rec->obj, *tgt, rec->obj, rec->arg, rec->val, 1);
                            break;
                        case 4:
                        case 5:
                        case 6:
                        case 7:
                            w = (ContactQueueWork *)D_8009A784;
                            o = PS1_P(u8, rec->obj);
                            a = *(u16 *)(o + 0x38);
                            w->position2[0] = a;
                            w->position[0] = a;
                            b = *(u16 *)(o + 0x3A);
                            w->position2[1] = b;
                            w->position[1] = b;
                            c = *(u16 *)(o + 0x3C);
                            w->fixed2[0] = a << 16;
                            w->fixed[0] = a << 16;
                            w->fixed2[1] = b << 16;
                            w->fixed[1] = b << 16;
                            w->zero40[0] = 0;
                            w->zero40[1] = 0;
                            w->zero40[2] = 0;
                            w->zero30[0] = 0;
                            w->zero30[1] = 0;
                            w->zero30[2] = 0;
                            w->position2[2] = c;
                            w->position[2] = c;
                            w->fixed2[2] = c << 16;
                            w->fixed[2] = c << 16;
                            /* PS1-layout: source words +0x14 and +0x44, after all coordinate stores. */
                            w->word74 = *(u32 *)(o + 0x14);
                            w->word64 = *(u32 *)(o + 0x44);
                            if ((rec->kind & 1) == 0) {
                                hit = Contact_move_target(PS1_A(w) - 0x14, *tgt, -1, 1);
                            } else {
                                hit = func_80051F08(PS1_A(w) - 0x14, *tgt, rec->obj, -1, rec->val, 1);
                            }
                            break;
                        }
                    }
                    if (hit != 0) {
                        break;
                    }
                    rec++;
                } while (rec != PS1_P(HitRec, D_80098894[0]));
            }
            if (hit != 0) {
                *(s16 *)(PS1_P(u8, *tgt) + 0x7C) = hit;
                n++;
                if (n < 9) {
                    continue;
                }
            }
            n = 0;
            tgt++;
        } while (tgt != PS1_P(u32, D_80098898[0]));
    }
    D_80098894[0] = PS1_A(D_800BC058);
    D_80098898[0] = PS1_A(D_800BC360);
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_80051BE4);
#endif

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked against the asm by the native test src/pc/functest/func_80051F08.c (pc_functest: recording doubles for the six callees that are asm or in another
 * unit, a model of the asm in its order, literal rows, boundary and random calls, flawed models and mutants). Not matched: 64 differing lines, 1568 B as the original (score 929; it was
 * 222 lines, 1328 B, score 15349, with the axis test a called helper). Measured in place: the three axis tests written out (HIT_AXIS: the limit computed before |a|, its `?:` on
 * >= 0, the abs on < 0), the two position vectors copied as VECTOR blocks, the locals declared in the original's stack order (m, cur, sav, gaps, v1, v2, rel, move, zero, rot), the
 * record addresses passed as PS1_A of the pointers (one register for both), the release's two height arms sharing one store. Residue: the original's frame is 0xF8 bytes with 16
 * unused bytes at 0xC0..0xCF (ours 0xF0, 8), which moves every saved-register slot, and a0/v1 swapped in the hold block. */
/* The contact test of the target actor record against the object (both PS1 addresses; the records are accessed at raw byte offsets, PS1-layout). The probe Contact_probe_floor first says
 * whether the target (at its 16.16 position +0x1C..) touches the object. Without a contact (0): a target that is held (+0x76 set by this object, +0xC0 = obj2) is released by moving it
 * along the object's displacement (+0x44..+0x48), turned by the relative angles (the target's own +0x114.. when it is class zero) through func_800301A8; the result is 0x4000. With a
 * contact: both position vectors and the working vectors (func_800536B0) are set up, func_800534E0 and func_80052B04 move the position (cur, written back to +0x1C/+0x24); a positive
 * result tests the three axis gaps (the saved-to-current distance against the probe's gap less 0x80000), and when one passes, a class-zero target (+1) with no hold byte (scratchpad
 * +0xF7) adds val into +0x188 and takes the direction of the object from it (+0x71 = 0x80 | (((obj.ang - target.ang + ceiling) & 0xFFF) + 0x200 >> 10 & 3) + 1); a scratchpad mode
 * byte (+0xF6) of 0 with a hold byte (+0xF7) sets the hold (+0x74 = 0, +0xC0 = obj2, +0x76). A negative result returns 0 with nothing else written. Then the probe runs again: with a
 * contact the height +0x20 is set to D_80098AC4 when it is within -0x40000..+0x200000 of it and the mode byte is 0 (the hold is set), else it takes the probe's height; with none it takes
 * the probe's height and a hold is released (mode byte restored, +0x76 and +0xC0 cleared). func_80030150 rounds the position (+0x1C) to the halfwords (+0x14). Returns the move result. */

#define SPAD8(off) (*(u8 *)MEMMAP_PTR(SCRATCHPAD(off)))

/* One axis of the contact test (written out three times, as the asm has it): a is the saved-to-current gap of the target, b the probe's; true when a is zero or the
 * signs differ and a's magnitude is below the magnitude of (b - a) less 0x80000. Wrapping sums (the words are unconstrained). */
#define HIT_AXIS(a, b)                                                                                                       \
    (((a) == 0 || ((b) ^ (a)) < 0) &&                                                                                        \
     (s32)(((s32)((u32)(b) - (u32)(a)) >= 0 ? (u32)(b) - (u32)(a) : (u32)(a) - (u32)(b)) - 0x80000u) >                       \
         ((a) < 0 ? (s32)(0u - (u32)(a)) : (a)))

s32 func_80051F08(u32 obj, u32 target, u32 obj2, s32 arg, u32 val, s32 flag) {
    u8 *o = PS1_P(u8, obj);
    u8 *t = PS1_P(u8, target);
    MATRIX m;
    VECTOR cur, sav; /* copies of the target's two position vectors (+0x1C, +0x34), as blocks */
    s32 gap[3], v1[4], v2[4], rel[3];
    VECTOR move, zero;
    SVECTOR rot;
    s32 y; /* the new height halfword of the release */
    u32 vec;
    s32 mode = *(s8 *)(t + 0x74);
    u32 flip;
    s32 r;

    func_800536B0(PS1_A(o), v1, v2, arg);
    vec = *(u32 *)(t + 0x78);
    func_8004B3C0(vec != 0 ? PS1_P(Vec3i, vec) : NULL);
    flip = (func_8002FE74(t[1]) == 0) << 15;
    if (Contact_probe_floor(PS1_A(t), PS1_A(o), v1, flag, flip) == 0) {
        if (*(s8 *)(t + 0x76) == 0 || obj2 != *(u32 *)(t + 0xC0)) {
            return 0;
        }
        move.vx = *(s16 *)(o + 0x44);
        move.vy = *(s16 *)(o + 0x46);
        move.vz = *(s16 *)(o + 0x48);
        if (flag == 0) {
            rot.vx = *(u16 *)(o + 0x54) - *(u16 *)(t + 0x54);
            rot.vy = *(u16 *)(o + 0x56) - *(u16 *)(t + 0x56);
            rot.vz = *(u16 *)(o + 0x58) - *(u16 *)(t + 0x58);
            if (t[1] == 0) {
                rot.vx = rot.vx + *(u16 *)(t + 0x114);
                rot.vy = rot.vy + *(u16 *)(t + 0x116);
                rot.vz = rot.vz + *(u16 *)(t + 0x118);
            }
            RotMatrixYXZ(&rot, &m);
            zero.vx = 0;
            zero.vy = 0;
            zero.vz = 0;
            func_800301A8(&m, &move, &zero);
        } else if (t[1] == 0) {
            rot.vx = *(u16 *)(t + 0x114);
            rot.vy = *(u16 *)(t + 0x116);
            rot.vz = *(u16 *)(t + 0x118);
            RotMatrixYXZ(&rot, &m);
            zero.vx = 0;
            zero.vy = 0;
            zero.vz = 0;
            func_800301A8(&m, &move, &zero);
        }
        *(u16 *)(t + 0x44) = *(u16 *)(t + 0x44) + move.vx;
        *(u16 *)(t + 0x48) = *(u16 *)(t + 0x48) + move.vz;
        if (*(s8 *)(t + 0x74) != 0) {
            y = move.vy + *(u16 *)(t + 0x46); /* PS1-layout */
        } else {
            y = *(u16 *)(t + 0x46) - 0x200 + move.vy; /* PS1-layout */
        }
        *(u16 *)(t + 0x46) = y; /* PS1-layout */
        *(s8 *)(t + 0x76) = 0;
        *(u32 *)(t + 0xC0) = 0;
        return 0x4000;
    }
    cur = *(VECTOR *)(t + 0x1C); /* PS1-layout */
    sav = *(VECTOR *)(t + 0x34); /* PS1-layout */
    gap[0] = (u32)cur.vx - (u32)sav.vx;
    gap[1] = (u32)cur.vy - (u32)sav.vy;
    gap[2] = (u32)cur.vz - (u32)sav.vz;
    rel[0] = (u32)v1[0] - (u32)v2[0];
    rel[1] = (u32)v1[1] - (u32)v2[1];
    rel[2] = (u32)v1[2] - (u32)v2[2];
    SPAD8(0xF6) = t[0x74];
    SPAD8(0xF7) = t[0x76];
    func_800534E0(PS1_A(o), PS1_A(t), v1, v2, &cur.vx, &sav.vx);
    r = func_80052B04(PS1_A(o), v1, &cur.vx, &sav.vx, flag, flip);
    if (r > 0) {
        if (HIT_AXIS(gap[0], rel[0]) || HIT_AXIS(gap[1], rel[1]) || HIT_AXIS(gap[2], rel[2])) {
            if (t[1] == 0 && *(s8 *)MEMMAP_PTR(SCRATCHPAD(0xF7)) == 0) {
                *(u32 *)(t + 0x188) = (*(u32 *)(t + 0x188) + (val & 0xFF)) | (val & ~0xFFu);
                t[0x71] = (u8)(((((((*(s16 *)(o + 0x56) - *(s16 *)(t + 0x56) + *(s16 *)(t + 0x116)) & 0xFFF) + 0x200) >> 10) & 3) + 1) | 0x80);
            }
        }
        if (*(s8 *)MEMMAP_PTR(SCRATCHPAD(0xF6)) == 0 && *(s8 *)MEMMAP_PTR(SCRATCHPAD(0xF7)) != 0) {
            t[0x74] = SPAD8(0xF6); /* PS1-layout: the saved mode byte, 0 here */
            *(u32 *)(t + 0xC0) = obj2;
            t[0x76] = SPAD8(0xF7);
        }
    } else if (r < 0) {
        return 0;
    }
    *(s32 *)(t + 0x1C) = cur.vx; /* PS1-layout */
    *(s32 *)(t + 0x24) = cur.vz; /* PS1-layout */
    if (Contact_probe_floor(PS1_A(t), PS1_A(o), v1, flag, flip) != 0) {
        s32 h = *(s32 *)(t + 0x20);

        if (D_80098AC4[0] - 0x40000 < h && h < D_80098AC4[0] + 0x200000 && *(s8 *)(t + 0x74) == 0) {
            *(s32 *)(t + 0x20) = D_80098AC4[0];
            *(s8 *)(t + 0x76) = 1;
            *(u32 *)(t + 0xC0) = obj2;
        } else {
            *(s32 *)(t + 0x20) = cur.vy; /* PS1-layout */
        }
    } else {
        *(s32 *)(t + 0x20) = cur.vy; /* PS1-layout */
        if (*(s8 *)(t + 0x76) != 0) {
            *(s8 *)(t + 0x74) = mode;
            *(s8 *)(t + 0x76) = 0;
            *(u32 *)(t + 0xC0) = 0;
        }
    }
    func_80030150(((StgMotionArr *)t)->fix.values, ((StgMotionArr *)t)->pos.values);
    return r;
}

#undef HIT_AXIS
#undef SPAD8
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_80051F08);
#endif

void func_80052644(s32 arg0, s8 *arg1);
extern u8 D_8009F108[], D_800C3580[], D_8009CF88[]; /* the pools (slots of 0x3C0, 0x5A4, and the one at D_8009CF88 below), as bytes */
extern u32 D_8009888C[], D_800987E8[], D_80098B20[], D_800987CC[]; /* each pool's in-use bits (bit 31 - n: slot n); outside the gp window: [] */

/* MATCHING (m7-swfix18; was FUNCTIONAL): the C was already byte for byte the asm with the in-use words declared [] (scalars outside the gp
 * window), a MATCHING form since the m7-swfix17 ruling (docs/compiler.md "Extern redeclaration"). Native test src/pc/functest/func_80052528.c
 * (all four pools, every in-use bit, the callee on records that match and records off by one bit). */
/* Calls func_80052644(arg0, slot) for every slot in use of the four pools: Player_work (2 slots of 0x5F4), D_8009F108 (16 of 0x3C0),
 * D_800C3580 (4 of 0x5A4) and D_8009CF88 (32 of 0x10C). */
void func_80052528(s32 arg0) {
    s32 i;
    u8 *slot;
    u32 bits;

    slot = D_800B51B0;
    bits = D_8009888C[0];
    for (i = 0; i < 2; i++, slot += 0x5F4) { /* PS1-layout */
        if ((bits << i) >> 31) {
            func_80052644(arg0, (s8 *)slot);
        }
    }
    slot = D_8009F108;
    bits = D_800987E8[0];
    for (i = 0; i < 0x10; i++, slot += 0x3C0) {
        if ((bits << i) >> 31) {
            func_80052644(arg0, (s8 *)slot);
        }
    }
    slot = D_800C3580;
    bits = D_80098B20[0];
    for (i = 0; i < 4; i++, slot += 0x5A4) {
        if ((bits << i) >> 31) {
            func_80052644(arg0, (s8 *)slot);
        }
    }
    slot = D_8009CF88;
    bits = D_800987CC[0];
    for (i = 0; i < 0x20; i++, slot += 0x10C) {
        if ((bits << i) >> 31) {
            func_80052644(arg0, (s8 *)slot);
        }
    }
}

/* If the record rec has its flag byte (+0x76) set and the word at +0xC0 equals key, clears both. */
void func_80052644(s32 key, s8 *rec) {
    if (rec[0x76] != 0 && key == *(s32 *)(rec + 0xC0)) { /* PS1-layout */
        rec[0x76] = 0;
        *(s32 *)(rec + 0xC0) = 0; /* PS1-layout */
    }
}

/* The ground probe of the contact test (func_80051F08): for the target's position (flag 0: the position +0x1C..0x24 moved into the object's frame, by the matrix of the
 * negated object angles, and the vector vec; flag 1: the halfword position +0x14..0x1A) the boxes of the object's list (the table whose address is stored at +0x88 of
 * the object) are cut to the part of the box under the probe, as func_80048EA4 does; returns 1 and, for flag 0, the height moved back to the world frame in D_80098AC4,
 * when a floor lies at most 0x20 below the probe height, else 0. The fifth argument (the flip) is not used. */
extern VECTOR D_80098AC0;

/* codegen: the vector is written as fields of D_80098AC0 (the height is its +4 word, D_80098AC4): gcc then forms the tail call's &D_80098AC0
 * from the address it keeps for +4, as the original does. obj is converted at each use (a local copy moves its register copy in the
 * prologue), and a box that fails the test steps to the next one by itself (the original has that second add). */
s32 Contact_probe_floor(u32 target, u32 obj, s32 *vec, s32 flag, u32 flip) {
    u8 *tgt = PS1_P(u8, target);
    s16 box[6];
    MATRIX m;
    SVECTOR rot;
    s32 best;
    u8 *ent;

    best = 0x7FFF;
    if (flag == 0) {
        D_80098AC0.vx = *(s32 *)(tgt + 0x1C); /* PS1-layout */
        D_80098AC0.vy = *(s32 *)(tgt + 0x20); /* PS1-layout */
        D_80098AC0.vz = *(s32 *)(tgt + 0x24); /* PS1-layout */
        rot.vx = -*(u16 *)(PS1_P(u8, obj) + 0x54);
        rot.vy = -*(u16 *)(PS1_P(u8, obj) + 0x56);
        rot.vz = -*(u16 *)(PS1_P(u8, obj) + 0x58);
        RotMatrix(&rot, &m);
        func_800301A8(&m, &D_80098AC0, (VECTOR *)vec);
        func_80030150(((StgPos32Arr *)&D_80098AC0)->values, ((StgPosArr *)MEMMAP_PTR(SCRATCHPAD(0xC0)))->values); /* PS1-layout: the three words of the vector */
    } else {
        *(Bytes8 *)MEMMAP_PTR(SCRATCHPAD(0xC0)) = *(Bytes8 *)(tgt + 0x14); /* PS1-layout */
    }
    func_80030150(vec, ((StgPosArr *)MEMMAP_PTR(SCRATCHPAD(0xE0)))->values);
    ent = PS1_P(u8, *(u32 *)PS1_P(u8, *(u32 *)(PS1_P(u8, obj) + 0x88)));
    if (*(u32 *)(ent + 8) != 0) {
        do {
            u8 *part;
            u8 *q;
            u32 type;
            s32 cnt;

            box[0] = *(u16 *)MEMMAP_PTR(SCRATCHPAD(0xE0)) + *(u16 *)(ent + 0);
            box[1] = *(u16 *)MEMMAP_PTR(SCRATCHPAD(0xE0)) + *(u16 *)(ent + 2);
            box[2] = *(u16 *)MEMMAP_PTR(SCRATCHPAD(0xE4)) + *(u16 *)(ent + 4);
            box[3] = *(u16 *)MEMMAP_PTR(SCRATCHPAD(0xE4)) + *(u16 *)(ent + 6);
            part = PS1_P(u8, *(u32 *)(ent + 8));
            type = *(u16 *)(part + 4);
            if (PS1_FN(BoxTestFn, D_8008AA24[(type & 0xF0) >> 4])(box, type) == 0) {
                ent += 0x10;
                continue;
            }
            cnt = *(s32 *)(ent + 0xC);
            q = part + 4; /* PS1-layout: a part is 8 bytes, q its +4 */
            do {
                box[4] = *(u16 *)MEMMAP_PTR(SCRATCHPAD(0xE2)) + *(u16 *)(part + 0);
                box[5] = *(u16 *)MEMMAP_PTR(SCRATCHPAD(0xE2)) + *(u16 *)(q - 2);
                func_8004A060(box, *(u16 *)q);
                if (box[4] < best && *(s16 *)MEMMAP_PTR(SCRATCHPAD(0xC2)) <= box[5]) {
                    best = box[4];
                }
                q += 8;
                part += 8;
            } while (--cnt != 0);
            ent += 0x10;
        } while (*(u32 *)(ent + 8) != 0);
    }
    if (best == 0x7FFF || *(s16 *)MEMMAP_PTR(SCRATCHPAD(0xC2)) < best - 0x20) {
        return 0;
    }
    D_80098AC0.vy = (u32)best << 16;
    if (flag == 0) {
        rot.vx = -rot.vx;
        rot.vy = -rot.vy;
        rot.vz = -rot.vz;
        RotMatrixYXZ(&rot, &m);
        func_800301A8(&m, &D_80098AC0, (VECTOR *)vec);
    }
    return 1;
}

typedef struct {
    s32 w[4];
} Words4; /* four words, copied as one record */

/* Moves a target actor with an object's selected part, then resolves box collisions.
 * Reads both PS1-addressed records; updates the target position and rounded halfwords.
 * Called by func_80051F08 for each part. Returns collision flags, or zero without ground. */
s32 Contact_move_target(u32 object, u32 target, s32 part_index, s32 probe_mode) {
    u8 *target_rec = PS1_P(u8, target);
    s32 pad0[8]; /* Original sibling: func_8004BDC8 leaves sp+0x10..0xAF unused,
                   * covering all of this function's sp+0x18..0x37 and sp+0x78..0x87. */
    s32 current_pos[4];
    s32 previous_pos[4];
    s32 object_pos[4];
    s32 object_prev[4];
    s32 pad1[4]; /* Original sibling: func_8004BDC8, as above. */
    s32 result;
    u32 flip;

    func_800536B0(object, object_pos, object_prev, part_index);
    result = 0;
    func_8004B3C0(PS1_P(Vec3i, *(u32 *)(target_rec + 0x78))); /* PS1-layout */
    flip = (func_8002FE74(*(u8 *)(target_rec + 1)) == 0) << 0xF; /* PS1-layout */
    if (Contact_probe_floor(target, object, object_pos, probe_mode, flip) != 0) {
        *(Words4 *)current_pos = *(Words4 *)(target_rec + 0x1C); /* PS1-layout */
        *(Words4 *)previous_pos = *(Words4 *)(target_rec + 0x34); /* PS1-layout */
        func_800534E0(object, target, object_pos, object_prev, current_pos, previous_pos);
        result = func_80052B04(object, object_pos, current_pos, previous_pos, probe_mode, flip);
        if (result != 0) {
            s32 *p = ((StgMotionArr *)target_rec)->fix.values; /* PS1-layout */

            if (result & 0x300) {
                p[0] = current_pos[0];
            }
            if (result & 0xC00) {
                p[2] = current_pos[2];
            }
            if (result & 0x3000) {
                p[1] = current_pos[1];
            }
            func_80030150(p, ((StgMotionArr *)target_rec)->pos.values); /* PS1-layout */
        }
    }
    return result;
}

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked against the asm by the native test src/pc/functest/func_80052B04.c (pc_functest: recording doubles for the callees, a model of the asm in its order, literal rows,
 * boundary and random scenes, flawed models and mutants). m7-lane6big6 brought it from 277 differing lines, 1,588 of 1,620 bytes, score 14,073 to 79 lines, 1,620 bytes, score 1,126
 * (tools/diff.py --nonmatching): the retry written as a goto, the motion before the boxes, the part fields read off `part`, |d| written out at each comparison, the adjustment as plain
 * sequential updates. The residue: cc1 keeps the addresses of 0xC4 and 0xC2 in registers in the adjustment too (the asm only 0xC0, 0x100..0x10A and 0x10C..0x110), and hit / mode ^ 0x8000
 * and the entry / part pointers swap registers. Measured and no better: 0xC4/0xC2 read signed, the sums held in locals, mode ^ 0x8000 in a local, hit declared after pass, the part
 * record walked as halfwords (3,021). */
/* The push-out of the contact test (func_80051F08): moves the target's current position `cur` (a 16.16 position vector) out of the object's boxes, the way func_8004B6AC does for the floor
 * and the cell boxes, and says in which direction it moved. `v1` is the vector the probe uses (the object's frame offset), `sav` the target's previous position; flag 0 turns both by the
 * matrix of the negated object angles (+0x54..+0x58) about v1 first, and `cur` back at the end. The three vectors go to the scratchpad as halfwords: v1 to 0xE0.., sav to 0xC8, cur to 0xC0
 * (also kept in a local, the starting point). A pass walks the boxes of the object's list (the table whose address is stored at +0x88, as Contact_probe_floor does) with the working position at 0xC0..:
 * the motion 0xD0..0xD4 is the working position less the previous one; a box that D_8008AA24 accepts hands each of its parts (a part whose halfword +6 has bit 15 set is skipped unless
 * `mode` has it set) to func_8004BDC8, which puts its correction in the scratchpad (0x100.. and 0x10C..); a nonzero result ends the pass. After a pass that hit something the corrections
 * move on (0x106..0x10A are added to the working position, the others shift into 0x106.. and 0x112..) and the next pass starts; the 9th returns 0x80000000. `hit` keeps its value across passes
 * and boxes that do not assign it. With no hit the working position is compared with the starting point: 0 when they are equal, else cur is set to the working position two units back
 * towards it on each axis that differs, and the result is 1..6 for the dominant axis (1 2 x, 3 4 z, 5 6 y: positive 1 3 5, the same rule as func_8004B6AC) plus 0x100/0x200 (x), 0x400/0x800
 * (z), 0x1000/0x2000 (y). */
#define SPAD16(off) (*(u16 *)MEMMAP_PTR(SCRATCHPAD(off)))
#define SPAD16S(off) (*(s16 *)MEMMAP_PTR(SCRATCHPAD(off)))
#define SPAD8(off) (*(u8 *)MEMMAP_PTR(SCRATCHPAD(off)))
#define ABS(x) ((x) < 0 ? -(x) : (x)) /* written out at each comparison, as the asm has it */

s32 func_80052B04(u32 obj, s32 *v1, s32 *cur, s32 *sav, s32 flag, u32 mode) {
    MATRIX m;
    SVECTOR rot;
    s16 org[4];
    s16 box[6];
    s32 hit = 0;
    s32 pass = 0;
    s32 dx, dy, dz, ret;

    SPAD8(0xFF) = 0;
    if (flag == 0) {
        rot.vx = -*(u16 *)(PS1_P(u8, obj) + 0x54);
        rot.vy = -*(u16 *)(PS1_P(u8, obj) + 0x56);
        rot.vz = -*(u16 *)(PS1_P(u8, obj) + 0x58);
        RotMatrix(&rot, &m);
        func_800301A8(&m, (VECTOR *)sav, (VECTOR *)v1);
        func_800301A8(&m, (VECTOR *)cur, (VECTOR *)v1);
    }
    func_80030150(v1, ((StgPosArr *)MEMMAP_PTR(SCRATCHPAD(0xE0)))->values);
    func_80030150(sav, ((StgPosArr *)MEMMAP_PTR(SCRATCHPAD(0xC8)))->values);
    func_80030150(cur, ((StgPosArr *)MEMMAP_PTR(SCRATCHPAD(0xC0)))->values);
    *(Bytes8 *)org = *(Bytes8 *)MEMMAP_PTR(SCRATCHPAD(0xC0));
    SPAD16(0x100) = 0;
    SPAD16(0x102) = 0;
    SPAD16(0x104) = 0;
    SPAD16(0x106) = 0;
    SPAD16(0x108) = 0;
    SPAD16(0x10A) = 0;
    SPAD16(0x10C) = 0;
    SPAD16(0x10E) = 0;
    SPAD16(0x110) = 0;
    SPAD16(0x112) = 0;
    SPAD16(0x114) = 0;
    SPAD16(0x116) = 0;
retry: /* a pass over the boxes; after a hit the corrections move on and the next pass starts */
    {
        u8 *ent; /* PS1-layout: sixteen-byte entries */

        ent = PS1_P(u8, *(u32 *)PS1_P(u8, *(u32 *)(PS1_P(u8, obj) + 0x88)));
        SPAD16(0xD0) = SPAD16(0xC0) - SPAD16(0xC8);
        SPAD16(0xD2) = SPAD16(0xC2) - SPAD16(0xCA);
        SPAD16(0xD4) = SPAD16(0xC4) - SPAD16(0xCC);
        if (*(u32 *)(ent + 8) != 0) {
            do {
                u8 *part; /* PS1-layout: advanced by eight bytes below */
                u16 type;
                s32 res;

                box[0] = SPAD16(0xE0) + *(u16 *)(ent + 0);
                box[1] = SPAD16(0xE0) + *(u16 *)(ent + 2);
                box[2] = SPAD16(0xE4) + *(u16 *)(ent + 4);
                box[3] = SPAD16(0xE4) + *(u16 *)(ent + 6);
                part = PS1_P(u8, *(u32 *)(ent + 8)); /* PS1-layout: the entry's part list at +8 */
                type = *(u16 *)(part + 4); /* PS1-layout: the part's type at +4 */
                res = PS1_FN(BoxTestFn, D_8008AA24[(type & 0xF0) >> 4])(box, type);
                if (res == 0) {
                    hit = 0;
                } else {
                    u8 *q = part + 4; /* PS1-layout: the eight-byte part records are walked by byte stride */
                    s32 cnt = *(s32 *)(ent + 0xC);

                    do {
                        if (!((*(u16 *)(q + 2) & (mode ^ 0x8000)) & 0x8000)) {
                            box[4] = SPAD16(0xE2) + *(u16 *)(part + 0);
                            box[5] = SPAD16(0xE2) + *(u16 *)(part + 2); /* PS1-layout */
                            hit = func_8004BDC8(box, *(u16 *)q, res);
                            if (hit != 0) {
                                goto adjust;
                            }
                        }
                        part += 8; /* PS1-layout */
                        q += 8; /* PS1-layout */
                    } while (--cnt != 0);
                }
                ent += 0x10; /* PS1-layout: the sixteen-byte box entries are walked by byte stride */
            } while (*(u32 *)(ent + 8) != 0);
        }
    }
    if (hit != 0) {
    adjust:
        SPAD16(0xC0) += SPAD16(0x106);
        SPAD16(0xC4) += SPAD16(0x10A);
        SPAD16(0xC2) += SPAD16(0x108);
        SPAD16(0x106) = SPAD16(0x100);
        SPAD16(0x108) = SPAD16(0x102);
        SPAD16(0x10A) = SPAD16(0x104);
        SPAD16(0x112) = SPAD16(0x10C);
        SPAD16(0x114) = SPAD16(0x10E);
        SPAD16(0x116) = SPAD16(0x110);
        SPAD16(0x100) = 0;
        SPAD16(0x102) = 0;
        SPAD16(0x104) = 0;
        SPAD16(0x10C) = 0;
        SPAD16(0x10E) = 0;
        SPAD16(0x110) = 0;
        if (pass++ < 8) {
            goto retry;
        }
        return -0x7FFFFFFF - 1; /* 0x80000000 */
    }
    dx = org[0] - SPAD16S(0xC0);
    dz = org[2] - SPAD16S(0xC4);
    dy = org[1] - SPAD16S(0xC2);
    if (dx == 0 && dz == 0 && dy == 0) {
        ret = 0;
    } else {
        if (ABS(dx) > ABS(dz)) {
            if (ABS(dx) > ABS(dy)) {
                ret = dx > 0 ? 1 : 2;
            } else {
                ret = dy > 0 ? 5 : 6;
            }
        } else if (ABS(dz) > ABS(dy)) {
            ret = dz > 0 ? 3 : 4;
        } else {
            ret = dy > 0 ? 5 : 6;
        }
        if (dx != 0) {
            cur[0] = (u32)(SPAD16S(0xC0) + (dx > 0 ? -2 : 2)) << 16;
            ret |= dx > 0 ? 0x100 : 0x200;
        }
        if (dz != 0) {
            cur[2] = (u32)(SPAD16S(0xC4) + (dz > 0 ? -2 : 2)) << 16;
            ret |= dz > 0 ? 0x400 : 0x800;
        }
        if (dy != 0) {
            cur[1] = (u32)(SPAD16S(0xC2) + (dy > 0 ? -2 : 2)) << 16;
            ret |= dy > 0 ? 0x1000 : 0x2000;
        }
    }
    if (flag == 0) {
        rot.vx = -(u16)rot.vx;
        rot.vz = -(u16)rot.vz;
        rot.vy = -(u16)rot.vy;
        RotMatrixYXZ(&rot, &m);
        func_800301A8(&m, (VECTOR *)cur, (VECTOR *)v1);
    }
    return ret;
}

#undef ABS
#undef SPAD16
#undef SPAD16S
#undef SPAD8
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_80052B04);
#endif

/* Moves the player record `rec` along with the record `o` it is attached to (called with the word +0xC0 by func_8003C4EC in actions 1 and 2 with +0x76 set; o is skipped when its byte +1 is 0x80 or more): rec's fixed-point position
 * (+0x1C) becomes the old one plus o's (+0x1C) minus o's (+0x34), where, when o's word +0x54 has bits in 0x0FFF0FFF, the old position is first turned about o's point +0x34 by the inverse of o's angles
 * (+0x5C, RotMatrix) and then by o's angles (+0x54, RotMatrixYXZ) through func_800301A8; func_80030150 rounds it to the halfwords (+0x14), and rec's angle (+0x56) takes up o's turn (+0x56 minus +0x5E). */
void func_80053158(u8 *rec, u8 *o) {
    /* PS1-layout: rec and o are raw records; rec +0x14 (position), +0x1C (fixed-point position), +0x56 (angle); o +0x1C, +0x34 (vectors), +0x54..+0x60 (angles) */
    MATRIX m;
    VECTOR a;
    VECTOR b;
    VECTOR c;
    SVECTOR r1;
    SVECTOR r2;

    if (o[1] < 0x80) { /* PS1-layout */
        a = *(VECTOR *)(rec + 0x1C); /* PS1-layout */
        b = *(VECTOR *)(o + 0x1C); /* PS1-layout */
        c = *(VECTOR *)(o + 0x34); /* PS1-layout */
        if (*(u32 *)(o + 0x54) & 0x0FFF0FFF) { /* PS1-layout */
            r2.vx = -*(u16 *)(o + 0x5C); /* PS1-layout */
            r2.vy = -*(u16 *)(o + 0x5E); /* PS1-layout */
            r2.vz = -*(u16 *)(o + 0x60); /* PS1-layout */
            RotMatrix(&r2, &m);
            func_800301A8(&m, &a, &c);
            r1.vx = *(u16 *)(o + 0x54); /* PS1-layout */
            r1.vy = *(u16 *)(o + 0x56); /* PS1-layout */
            r1.vz = *(u16 *)(o + 0x58); /* PS1-layout */
            RotMatrixYXZ(&r1, &m);
            func_800301A8(&m, &a, &c);
        }
        *(s32 *)(rec + 0x1C) = a.vx + b.vx - c.vx; /* PS1-layout */
        *(s32 *)(rec + 0x20) = a.vy + b.vy - c.vy; /* PS1-layout */
        *(s32 *)(rec + 0x24) = a.vz + b.vz - c.vz; /* PS1-layout */
        func_80030150(((StgMotionArr *)rec)->fix.values, ((StgMotionArr *)rec)->pos.values);
        *(u16 *)(rec + 0x56) += *(u16 *)(o + 0x56) - *(u16 *)(o + 0x5E); /* PS1-layout */
    }
}

/* The same carry as func_80053158 for the second position of the player record `rec` (called with the word +0xC0 by func_8003C4EC in action 3 with +0x76 set; o is skipped when its byte +1 is
 * 0x80 or more): the fixed-point position at +0x428 becomes the old one plus o's (+0x1C) minus o's (+0x34), turned about o's point first when o's word +0x54 has bits in 0x0FFF0FFF (the inverse of
 * o's angles at +0x5C by RotMatrix, then o's angles at +0x54 by RotMatrixYXZ, through func_800301A8); func_80030150 rounds it to the halfwords at +0x438, and the halfword +0x442 takes up o's turn
 * (+0x56 minus +0x5E). */
void func_8005331C(u8 *rec, u8 *o) {
    /* PS1-layout: rec and o are raw records; rec +0x428 (fixed-point position), +0x438 (position), +0x442 (angle); o +0x1C, +0x34 (vectors), +0x54..+0x60 (angles) */
    MATRIX m;
    VECTOR pos;
    VECTOR o_pos;
    VECTOR o_pivot;
    SVECTOR turn;
    SVECTOR turn_back;

    if (o[1] < 0x80) { /* PS1-layout */
        pos = *(VECTOR *)(rec + 0x428); /* PS1-layout */
        o_pos = *(VECTOR *)(o + 0x1C); /* PS1-layout */
        o_pivot = *(VECTOR *)(o + 0x34); /* PS1-layout */
        if (*(u32 *)(o + 0x54) & 0x0FFF0FFF) { /* PS1-layout */
            turn_back.vx = -*(u16 *)(o + 0x5C); /* PS1-layout */
            turn_back.vy = -*(u16 *)(o + 0x5E); /* PS1-layout */
            turn_back.vz = -*(u16 *)(o + 0x60); /* PS1-layout */
            RotMatrix(&turn_back, &m);
            func_800301A8(&m, &pos, &o_pivot);
            turn.vx = *(u16 *)(o + 0x54); /* PS1-layout */
            turn.vy = *(u16 *)(o + 0x56); /* PS1-layout */
            turn.vz = *(u16 *)(o + 0x58); /* PS1-layout */
            RotMatrixYXZ(&turn, &m);
            func_800301A8(&m, &pos, &o_pivot);
        }
        *(s32 *)(rec + 0x428) = pos.vx + o_pos.vx - o_pivot.vx; /* PS1-layout */
        *(s32 *)(rec + 0x42C) = pos.vy + o_pos.vy - o_pivot.vy; /* PS1-layout */
        *(s32 *)(rec + 0x430) = pos.vz + o_pos.vz - o_pivot.vz; /* PS1-layout */
        func_80030150(((PlSavedMotionArr *)rec)->savedFix.values, ((PlSavedMotionArr *)rec)->savedPos.values);
        *(u16 *)(rec + 0x442) += *(u16 *)(o + 0x56) - *(u16 *)(o + 0x5E); /* PS1-layout */
    }
}

/* Carries previous_pos with the object's translation, then with its change of rotation.
 * Reads the PS1 object record; rotation helpers turn current_pos about object_pos.
 * Used by func_80051F08 and Contact_move_target. The target argument is unused. */
void func_800534E0(u32 object, u32 target, s32 *object_pos, s32 *object_prev, s32 *current_pos, s32 *previous_pos) {
    MATRIX rotation;
    VECTOR turned_pos;
    SVECTOR turn;
    SVECTOR inverse_turn;
    VECTOR *carried = (VECTOR *)previous_pos; /* Both callers supply complete four-word position vectors. */
    u8 *object_rec = PS1_P(u8, object);

    /* Unsigned arithmetic keeps the PS1 low-word displacement at wrap boundaries. */
    carried->vx = (u32)carried->vx + ((u32)object_pos[0] - (u32)object_prev[0]);
    carried->vy = (u32)carried->vy + ((u32)object_pos[1] - (u32)object_prev[1]);
    carried->vz = (u32)carried->vz + ((u32)object_pos[2] - (u32)object_prev[2]);
    /* PS1-layout: the object's current turn at +0x54 and previous turn at +0x5C. */
    if ((*(u32 *)(object_rec + 0x54) & 0x0FFF0FFF) != 0) {
        /* PS1-layout: turn halfwords +0x54..0x58 and +0x5C..0x60. */
        inverse_turn.vx = -*(u16 *)(object_rec + 0x5C) & 0xFFF;
        inverse_turn.vy = -*(u16 *)(object_rec + 0x5E) & 0xFFF;
        inverse_turn.vz = -*(u16 *)(object_rec + 0x60) & 0xFFF;
        turn.vx = *(u16 *)(object_rec + 0x54) & 0xFFF;
        turn.vy = *(u16 *)(object_rec + 0x56) & 0xFFF;
        turn.vz = *(u16 *)(object_rec + 0x58) & 0xFFF;
        if (inverse_turn.vx != -turn.vx || inverse_turn.vy != -turn.vy || inverse_turn.vz != -turn.vz) {
            turned_pos = *(VECTOR *)current_pos;
            RotMatrix(&inverse_turn, &rotation);
            func_800301A8(&rotation, &turned_pos, (VECTOR *)object_pos);
            RotMatrixYXZ(&turn, &rotation);
            func_800301A8(&rotation, &turned_pos, (VECTOR *)object_pos);
            carried->vx = (u32)carried->vx + ((u32)turned_pos.vx - (u32)current_pos[0]);
            carried->vy = (u32)carried->vy + ((u32)turned_pos.vy - (u32)current_pos[1]);
            carried->vz = (u32)carried->vz + ((u32)turned_pos.vz - (u32)current_pos[2]);
        }
    }
}

/* The two position vectors of the contact test (func_80051F08): arg < 0 copies the record's current position (+0x1C..0x28) to a and its previous one (+0x34..0x40)
 * to b (four words each); otherwise a is the position in the record's table of 8-byte entries at +0x180 (three halfwords, shifted up into the high half), and b
 * is the previous position moved by the same offset (b = prev + (a - current)); the fourth words are left alone. */
void func_800536B0(u32 obj, s32 *a, s32 *b, s32 arg) {
    u8 *o = PS1_P(u8, obj);
    u8 *e;

    if (arg < 0) {
        *(Words4 *)a = *(Words4 *)(o + 0x1C);
        *(Words4 *)b = *(Words4 *)(o + 0x34);
        return;
    }
    e = o + arg * 8;
    a[0] = (u32)*(s16 *)(e + 0x180) << 16;
    a[1] = (u32)*(s16 *)(e + 0x182) << 16;
    a[2] = (u32)*(s16 *)(e + 0x184) << 16;
    b[0] = *(s32 *)(o + 0x34) + (a[0] - *(s32 *)(o + 0x1C));
    b[1] = *(s32 *)(o + 0x38) + (a[1] - *(s32 *)(o + 0x20));
    b[2] = *(s32 *)(o + 0x3C) + (a[2] - *(s32 *)(o + 0x24));
}

extern MojiSlot Moji_work[]; /* unsized: absolute addressing */
extern s32 D_80098960, D_80098B2C;
void Cd_enqueue_6(s32 arg0);
void Cd_wait_idle(void);
void Cd_enqueue_2(s32 arg0, s32 arg1, s32 arg2);


/* Resets the five text windows of Moji_work: enqueues the CD command 6 (0x1E) and waits for the queue to drain, then for each window clears its flags and parse position,
 * sets its index (+6) to its number and its word at +0x48 to 0; D_80098B2C, D_80098A58 and D_80098960 are cleared. */
void Moji_work_reset(void) {
    s16 win_no; /* narrow: the asm re-extends it with an sll/sra pair by 0x10 on each use */
    MojiSlot *win;

    Cd_enqueue_6(0x1E);
    Cd_wait_idle();
    win_no = 0;
    do {
        win = &Moji_work[win_no];
        Moji_work[win_no].flags = 0;
        win->w6C = 0;
        Moji_work[win_no].idx = win_no;
        Moji_work[win_no].w48 = 0;
        win_no++;
    } while (win_no < 5);
    D_80098B2C = 0;
    D_80098A58 = 0;
    D_80098960 = 0;
}

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked by the native test src/pc/functest/func_8005382C.c (pc_functest). 11 differing lines (m7-swfix23), all one swap: the
 * asm keeps `slot` in s3 and the hoisted 0x40000 in s2, cc1 the other way round. Slot 4's flags and halfword +0xC2 written as Moji_work[4]'s fields
 * (cc1 then builds their address at each access, as the asm does; as the symbols D_800BB9C8 / D_800BBA8A it keeps the address in a saved
 * register), `(u8)entry` for +0xC2 (with `entry & 0xFF` cc1 shares the mask with entry_byte) and `text +` first in the entry's address: 31 lines
 * (score 1,096) before, 31 (score 703) with the fields, 12 with the cast, 11 with the order. */
extern s32 D_80098824[];

/* Starts the message in text slot `slot` (0..4) with the text at PS1 address `text`: with `entry` below 0xFF the text is a table of u16 offsets
 * and entry's string is the one shown (the table stays at +0x44), else the text itself. The slot's record is reset (flags = 0x80000000, speed 1,
 * colour 0, layer 3, line height and window size 0, shade 0x80), its bit (0x08000000 >> slot) and bit 31 are set in D_80098A58, and a text
 * still running on the CD side (flag 0x40000 of this slot's record, and for slots other than 4 of slot 4's) is stopped first with
 * Cd_enqueue_2(0, 1, 0); for slots other than 4 slot 4's flags word and D_800BBA8A are reset too. Returns 0 and does nothing while
 * D_80098A58 holds bit 22 or D_80098824 is set, else 1. */
s32 func_8005382C(s32 slot, u32 text, s32 entry) {
    MojiSlot *record;
    s32 entry_byte;

    if ((D_80098A58 & 0x400000) || D_80098824[0] != 0) {
        return 0;
    }
    record = &Moji_work[slot];
    if (record->flags & 0x40000) {
        Cd_enqueue_2(0, 1, 0);
    }
    if (slot != 4) {
        if (Moji_work[4].flags & 0x40000) {
            Cd_enqueue_2(0, 1, 0);
        }
        Moji_work[4].flags = 0;
        Moji_work[4].sC2 = 0xFF;
    }
    record->flags = 1u << 31;
    record->speed = 1;
    record->color = 0;
    record->sC2 = (u8)entry;
    record->cnt = 0;
    record->x = 0;
    record->y = 0;
    record->wC = 0;
    record->wE = 0;
    record->colorSet = record->color;
    entry_byte = entry & 0xFF;
    if (entry_byte != 0xFF) {
        u32 text_pos = text + PS1_P(u16, text)[entry_byte];

        record->w44 = text;
        record->w48 = text_pos;
        record->w6C = text_pos;
    } else {
        record->w48 = text;
        record->w6C = text;
        record->w44 = 0;
    }
    record->b3A = 2;
    record->layer = 3;
    record->b71 = 0;
    record->b72 = 0;
    record->b73 = 0;
    record->b7D = 0;
    record->wcells = 0;
    record->hcells = 0;
    record->b3B = 0;
    record->shade = 0x80;
    record->color70 = record->color;
    record->hC0 = 0;
    record->hBE = 0;
    record->lineh = 0;
    record->hBC = 0;
    record->draw = record->w6C;
    D_80098A58 |= (1u << 31) | (0x08000000 >> slot);
    return 1;
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_8005382C);
#endif

/* The text request of the stage overlays: func_8005382C for the slot with the message data at STAGE_MSG_DATA and the entry byte. */
s32 func_80053A08(s32 slot, s32 entry) {
    return func_8005382C(slot, STAGE_MSG_DATA, (u8)entry);
}

/* Stops all five text windows: each window's flags are cleared and its halfword +0xC2 set to 0xFF; if any window had flag 0x40000 (a text still running on the CD side) it is
 * stopped with Cd_enqueue_2(0, 1, 0); D_80098A58 is cleared. */
void Moji_work_stop_all(void) {
    MojiSlot *win;
    u32 acc = 0;

    for (win = Moji_work; win < Moji_work + 5; win++) {
        u32 old_flags = win->flags;
        win->flags = 0;
        win->sC2 = 0xFF;
        acc |= old_flags;
    }
    if (acc & 0x40000) {
        Cd_enqueue_2(0, 1, 0);
    }
    D_80098A58 = 0;
}

/* Stops one text window (the number in the low byte of `slot`): the single-window twin of Moji_work_stop_all. If the window's flags have bit 0x40000 (a text still running on the CD side)
 * the CD side is stopped with Cd_enqueue_2(0, 1, 0); the flags are cleared, the halfword +0xC2 set to 0xFF, and the window's bit 0x08000000 >> slot and the bits 17..22 and 30
 * (the mask 0xBFC1FFFF) of D_80098A58 are cleared. */
void func_80053AA4(s32 slot) {
    MojiSlot *win = &Moji_work[(u8)slot];
    u32 v;

    if (win->flags & 0x40000) {
        Cd_enqueue_2(0, 1, 0);
    }
    win->sC2 = 0xFF;
    v = D_80098A58 & 0xBFC1FFFF;
    win->flags = 0;
    D_80098A58 = v & ~(0x08000000 >> (u8)slot);
}

extern u16 D_800C0C26[]; /* inside Game_work; [] keeps lui addressing (outside the gp window) */
typedef struct {
    u8 pad0[0x70];
    u32 ot[4]; /* 0x70..0x7C: ordering-table entries 0..3 of the display buffer, one per layer */
} MojiDB;
PS1_LAYOUT(MojiDB, 0x80); /* the view's extent (up to the last entry used), not the size of the display buffer */
#ifdef NON_MATCHING
/* FUNCTIONAL; equivalence test: src/pc/functest/func_80053B40.c (m7-lane6big5 brought it to 1,976 of 1,980 bytes, the scheduling around the two clip rectangles apart;
 * docs/hard-m7-lane6.md; m7-bigcodegen2: each link's buffer pointer in a block of its own, 68 -> 44 linked lines, docs/hard-m7-bigcodegen2.md). The message windows, once a frame: for each active record, run the text script (a byte below
 * 0x84 is a glyph, the rest index the handler table) up to the next glyph pause, then draw the glyphs of that stretch as SPRTs inside a
 * clip rectangle. */
/* The three handler tables hold code addresses (C1, PS1_FN); the code indexes the first two by the opcode itself, from a base
 * 0x84 entries before the table's first handler. */
extern u32 D_8008A91C[], D_8008AAC4[], D_8008AAE4[];
extern u8 D_8008AE7C[];   /* glyph advance, per opcode */
extern u16 D_80097F30[];  /* clut per colour */
extern RECT D_80097F50[]; /* the clip rectangle, per buffer */
extern s32 D_80098824[];
s32 func_8001D878(void);

/* link a primitive into layer `layer` of the current DispBuf's ordering table, the buffer's address read once per link into a pointer
 * of the link's own block (cc1 then reads the primitive's tag before the address, as the original does; a plain block, as
 * `do { } while (0)` gives cc1 a loop and 104 differing lines) */
#define MOJI_LINK_OWN(layer, p) { MojiDB *link_db = PS1_P(MojiDB, D_80098934[0]); addPrim(&link_db->ot[layer], p); }

/* the next free primitive (scratchpad 0x70) and the display buffer's number (scratchpad 0) */
#define MOJI_NEXT (*(u32 *)MEMMAP_PTR(SCRATCHPAD(0x70)))
#define MOJI_BUF (*(u8 *)MEMMAP_PTR(SCRATCHPAD(0)))

void func_80053B40(void) {
    MojiSlot *r;
    DR_AREA *area;
    DR_MODE *mode;
    SPRT *spr;
    RECT rect;
    s32 unused[2]; /* Original sibling: func_8006147C (same file) leaves sp+0x10..0x27 unused, covering this function's
                    * sp+0x20..0x27 above rect. */
    RECT *clip; /* the whole-screen clip rectangle of this display buffer */
    u32 *next; /* the scratchpad word of the next free primitive */
    u8 cmd;

    if ((D_80098A58 & 0x400000) != 0 || D_80098824[0] != 0) {
        return;
    }
    D_80098A58 &= 0x3043FFFF;
    D_80098B2C = 0;
    for (r = Moji_work; r < Moji_work + 5; r++) {
        if ((s32)r->flags < 0) {
            D_80098A58 |= 1u << 31;
            D_80098A58 |= 0x8000000 >> (r - Moji_work);
            if ((D_80098A58 & 0x40000) == 0 && (D_80098A58 & (0x10000 >> r->idx)) == 0) {
                r->pad.h.hB8 = D_800C0C26[0];
                r->pad.h.hBA = D_800C0C2A[0];
            } else {
                r->pad.h.hB8 = 0;
                r->pad.h.hBA = 0;
            }
            if (!(r->flags & 0x8000000) && (r->pad.h.hB8 & 0x1000) && (r->flags & 0x40000) && func_8001D878()) {
                r->flags &= ~0x40000;
                Cd_enqueue_2(0, 1, 0);
            }
            for (;;) {
                cmd = *PS1_P(u8, r->w6C);
                if (cmd < 0x84) {
                    if (--r->cnt <= 0) {
                        if (!(r->flags & 0x8000000) && (r->pad.h.hB8 & 0x1000) && !(r->flags & 0x40000)) {
                            r->cnt = r->speed >> 1;
                        } else {
                            r->cnt = r->speed;
                        }
                        r->w6C++;
                        if (!(r->flags & 0x60000000)) {
                            if (!(r->flags & 0x40000)) {
                                func_8001A008(0x84, 0, 0x64);
                            }
                            r->flags |= 0x40000000;
                        }
                    }
                    if (r->cnt == 0) {
                        r->flags |= 0x40000000;
                        continue;
                    }
                } else if (PS1_FN(MojiCmdFn, D_8008A91C[cmd])(r) != 0) {
                    continue;
                }
                if (r->speed != 0 || (r->flags & 0x10000000)) {
                    break;
                }
            }
            /* the clip rectangle of the whole screen, then the glyphs of this stretch */
            next = &MOJI_NEXT;
            area = PS1_P(DR_AREA, *next);
            clip = &D_80097F50[MOJI_BUF];
            *next = PS1_A(area + 1);
            SetDrawArea(area, clip);
            MOJI_LINK_OWN(r->layer, area)
            r->shade = 0x80;
            r->draw = r->w48;
            r->cx = r->x;
            r->b73 = 0;
            r->hBE = 0;
            r->color = r->colorSet;
            r->cy = r->y + r->lineh;
            while (r->draw != r->w6C) {
                cmd = *PS1_P(u8, r->draw);
                if (cmd < 0x84) {
                    if (!(r->flags & 0x100000)) {
                        /* a 12x12 glyph cell of the font page; the text byte is read again for each use */
                        next = &MOJI_NEXT;
                        spr = PS1_P(SPRT, *next);
                        *next = PS1_A(spr + 1);
                        ((u8 *)spr)[3] = 4;
                        spr->code = 0x64;
                        spr->r0 = r->shade;
                        spr->g0 = r->shade;
                        spr->b0 = r->shade;
                        spr->x0 = r->cx;
                        spr->y0 = r->cy;
                        spr->w = 12;
                        spr->h = 12;
                        spr->clut = D_80097F30[r->color];
                        spr->u0 = (*PS1_P(u8, r->draw) % 21) * 12;
                        spr->v0 = (*PS1_P(u8, r->draw) / 21) * 12;
                        MOJI_LINK_OWN(r->layer, spr)
                        r->cx += D_8008AE7C[*PS1_P(u8, r->draw)];
                    }
                    r->draw++;
                } else {
                    PS1_FN(MojiDrawFn, D_8008AAC4[cmd])(r);
                }
            }
            /* the window's own clip rectangle for what the handlers draw after this */
            next = &MOJI_NEXT;
            area = PS1_P(DR_AREA, *next);
            rect.x = r->x;
            rect.y = r->y + (MOJI_BUF << 8);
            rect.w = r->wcells * 12;
            rect.h = r->hcells * 12;
            *next = PS1_A(area + 1);
            SetDrawArea(area, &rect);
            MOJI_LINK_OWN(r->layer, area)
            if (r->flags & 0x4000000) {
                PS1_FN(MojiDrawFn, D_8008AAE4[r->endIdx])(r);
            }
        } else {
            D_80098A58 &= ~(0x10000 >> r->idx);
        }
        if (r != &Moji_work[4]) {
            D_80098B2C |= (u32)(s32)r->b71 << ((r - Moji_work) * 8);
        }
        r->flags &= 0xAF7FFFFF;
    }
    mode = PS1_P(DR_MODE, MOJI_NEXT);
    MOJI_NEXT = PS1_A(mode + 1);
    SetDrawMode(mode, 0, 0, GetTPage(0, 0, 0x3C0, 0x100), NULL);
    MOJI_LINK_OWN(3, mode)
    D_80098960++;
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_80053B40);
#endif

/* A MojiDrawFn: steps the draw position by 1. */
void Moji_draw_skip1(MojiSlot *slot) {
    slot->draw += 1;
}

/* A MojiDrawFn: steps the draw position by 2. */
void Moji_draw_skip2(MojiSlot *slot) {
    slot->draw += 2;
}

/* A MojiDrawFn: steps the draw position by 3. */
void Moji_draw_skip3(MojiSlot *slot) {
    slot->draw += 3;
}

/* A MojiDrawFn: steps the draw position by 4. */
void Moji_draw_skip4(MojiSlot *slot) {
    slot->draw += 4;
}

/* A MojiDrawFn: steps the draw position by 5. */
void Moji_draw_skip5(MojiSlot *slot) {
    slot->draw += 5;
}

/* Steps the draw position by 6: the sibling of the MojiDrawFns above and below (it is not in D_8008AAC4). */
void Moji_draw_skip6(MojiSlot *slot) {
    slot->draw += 6;
}

/* A MojiDrawFn: steps the draw position by 7. */
void Moji_draw_skip7(MojiSlot *slot) {
    slot->draw += 7;
}

/* A MojiDrawFn: steps the draw position by 9. */
void Moji_draw_skip9(MojiSlot *slot) {
    slot->draw += 9;
}

/* A MojiDrawFn: steps the draw position by 11. */
void Moji_draw_skip11(MojiSlot *slot) {
    slot->draw += 11;
}

/* A MojiCmdFn: steps the parse position by 1. */
s32 Moji_cmd_skip1(MojiSlot *slot) {
    slot->w6C += 1;
    return 1;
}

/* A MojiCmdFn: steps the parse position by 2. */
s32 Moji_cmd_skip2(MojiSlot *slot) {
    slot->w6C += 2;
    return 1;
}

/* A MojiCmdFn: steps the parse position by 3. */
s32 Moji_cmd_skip3(MojiSlot *slot) {
    slot->w6C += 3;
    return 1;
}

/* A MojiCmdFn: steps the parse position by 5. */
s32 Moji_cmd_skip5(MojiSlot *slot) {
    slot->w6C += 5;
    return 1;
}

/* Reads the little-endian halfword at `bytes` (bytes[0] low, bytes[1] high). */
s32 Moji_read_u16(u8 *bytes) {
    return bytes[0] | (bytes[1] << 8);
}

/* Reads the little-endian word at `bytes` (bytes[0] lowest). */
u32 Moji_read_u32(u8 *bytes) {
    return (u32)bytes[0] + ((u32)bytes[1] << 8) + ((u32)bytes[2] << 16) + ((u32)bytes[3] << 24);
}

extern u32 D_8008AAC0[]; /* the draw handlers (D_8008AAC4), indexed from 1 by the sub-opcode */

/* A MojiCmdFn, the wait command: on the first entry (flag 0x1000000) the delay counter (+4) is loaded from the byte after the command; flag
 * 0x10000000 is set; the counter runs down by 1 a call and the call returns 0. With the counter spent flag 0x20000 is set and, with flag
 * 0x4000000, flag 0x100000 too and the draw handler D_8008AAC0 holds for the sub-opcode +0x7C is called (returns 0, the window stays on the
 * command); else the flags 0x80000000, 0x1000000 and 0x20000 are cleared, the parse position steps by 3, a text still running on the CD side
 * (flag 0x40000) is stopped with Cd_enqueue_2(0, 1, 0), the halfword +0xC2 becomes 0xFF and flag 0x40000 is cleared. Returns 0. */
s32 Moji_cmd_84_wait_stop(MojiSlot *slot) {
    if (!(slot->flags & 0x1000000)) {
        slot->flags |= 0x1000000;
        slot->cnt = Moji_read_u16(PS1_P(u8, slot->w6C + 1));
    }
    slot->flags |= 0x10000000;
    if (slot->cnt <= 0) {
        slot->flags |= 0x20000;
        if (slot->flags & 0x4000000) {
            slot->flags |= 0x100000;
            PS1_FN(MojiDrawFn, D_8008AAC0[slot->endIdx])(slot);
            return 0;
        }
        slot->flags &= 0xFFFDFFFF;
        slot->flags &= 0x7EFFFFFF;
        slot->w6C += 3;
        if (slot->flags & 0x40000) {
            Cd_enqueue_2(0, 1, 0);
        }
        slot->sC2 = 0xFF;
        slot->flags &= 0xFFFBFFFF;
    } else {
        slot->cnt--;
    }
    return 0;
}

/* A MojiCmdFn: bumps the byte at +0x3B and steps the parse position by 1. */
s32 Moji_cmd_86_newline(MojiSlot *slot) {
    slot->b3B++;
    slot->w6C++;
    return 1;
}

/* A text-script command: restarts the glyph column at the window origin, takes the colour from +0x70, steps the draw position by 1 and the glyph row by 12. */
void Moji_draw_86_newline(MojiSlot *slot) {
    u8 restored_color = slot->color70;
    s32 draw_pos = slot->draw;

    slot->cx = slot->x;
    slot->cy += 0xC;
    slot->color = restored_color;
    slot->draw = draw_pos + 1;
}

/* Message script command 0x87 (MojiCmdFn, command table D_8008A91C): waits the halfword count after the opcode, one step per call (mask
 * 0x10000000 set on the slot meanwhile); then resets the colour set to the colour, clears +0x71..+0x73, moves the script on by 3 and
 * sets mask 0x200000 in D_80098A58. Always returns 0. */
s32 Moji_cmd_87_wait_color(MojiSlot *slot) {
    if ((slot->flags & 0x1000000) == 0) {
        slot->flags |= 0x1000000;
        slot->cnt = Moji_read_u16(PS1_P(u8, slot->w6C + 1));
    }
    slot->flags |= 0x10000000;
    if (slot->cnt <= 0) {
        slot->flags &= 0xFEFFFFFF;
        slot->cnt = 5;
        slot->b71 = 0;
        slot->b72 = 0;
        slot->b73 = 0;
        slot->w6C += 3;
        slot->w48 = slot->w6C;
        slot->colorSet = slot->color;
        D_80098A58 |= 0x200000;
    } else {
        slot->cnt--;
    }
    return 0;
}

/* A MojiDrawFn: the colour (+0x3E) becomes the byte after the command byte at the draw position (+0x14), which steps by 2. */
void Moji_draw_89_color(MojiSlot *slot) {
    slot->color = PS1_P(u8, slot->draw)[1];
    slot->draw += 2;
}

/* A MojiCmdFn: the speed (byte +0x3F) and the delay counter (+4) become the byte after the command byte (read as a halfword, kept in 8 bits
 * for the counter), and the parse position steps by 3. */
s32 Moji_cmd_8A_speed(MojiSlot *slot) {
    s32 speed_value = Moji_read_u16(PS1_P(u8, slot->w6C + 1));

    slot->speed = speed_value;
    slot->cnt = speed_value & 0xFF;
    slot->w6C += 3;
    return 1;
}

/* A MojiCmdFn, the wait command: on the first entry (flag 0x1000000) the delay counter (+4) is loaded from the byte after the command; flag 0x10000000 is set;
 * the counter runs down by 1 a call, and when it is spent the flag 0x1000000 is cleared and the parse position steps by 3. Returns 0 (the window stays on the command until then). */
s32 Moji_cmd_8B_wait(MojiSlot *slot) {
    if (!(slot->flags & 0x1000000)) {
        slot->flags |= 0x1000000;
        slot->cnt = Moji_read_u16(PS1_P(u8, slot->w6C + 1));
    }
    slot->flags |= 0x10000000;
    if (slot->cnt <= 0) {
        slot->flags &= 0xFEFFFFFF;
        slot->w6C += 3;
    } else {
        slot->cnt--;
    }
    return 0;
}

/* A MojiCmdFn: the window origin x and y (+8, +0xA) are the halfwords after the command byte, the window size in cells (+0x7E, +0x7F) the two
 * bytes after them, and the parse position steps by 7. */
s32 Moji_cmd_8C_window_rect(MojiSlot *slot) {
    slot->x = Moji_read_u16(PS1_P(u8, slot->w6C + 1));
    slot->y = Moji_read_u16(PS1_P(u8, slot->w6C + 3));
    slot->wcells = PS1_P(u8, slot->w6C)[5];
    slot->hcells = PS1_P(u8, slot->w6C)[6];
    slot->w6C += 7;
    return 1;
}

/* A MojiCmdFn, wait for another window: sets the flag 0x10000000 of this slot and looks at the flags of the slot the byte after the command names. While that slot's flag bit 31 is
 * set and its bit 0x20000 is clear it returns 0 (the stretch ends, the command runs again); else it steps the parse position by 2 and returns 1. */
s32 Moji_cmd_8D_wait_window(MojiSlot *slot) {
    s32 parse_pos = slot->w6C;
    u32 other_flags;

    slot->flags |= 0x10000000;
    other_flags = Moji_work[PS1_P(u8, parse_pos)[1]].flags;
    if ((s32)other_flags >= 0 || (other_flags & 0x20000) != 0) {
        slot->w6C = parse_pos + 2;
        return 1;
    }
    return 0;
}

/* A MojiCmdFn: requests the sound whose id is the halfword after the command byte (func_8001A008, no further arguments); the parse position steps by 3. Returns 1. */
s32 Moji_cmd_8E_sound_request(MojiSlot *slot) {
#ifdef VERSION_PC
    PC_HOOK(sound_request, Moji_read_u16(PS1_P(u8, slot->w6C + 1)) & 0xFFFF);
#else
    ((void (*)())func_8001A008)(Moji_read_u16(PS1_P(u8, slot->w6C + 1)) & 0xFFFF, 0, 0); /* an unprototyped call: the original masks the id (andi) where the s16 parameter would sign-extend it */
#endif
    slot->w6C += 3;
    return 1;
}

/* A MojiCmdFn (a wait-for-CD command): the first call sets flag 0x01000000 and enqueues the 4-byte id at the parse position + 1; later calls, once func_8001D878
 * reports the drive reading (status bit 0x20: the load has started, not finished), set the delay counter to 5, D_80098A58 |= 0x100000, flags |= 0x40000 and &= ~0x01000000, and step the parse position by 5. Every call
 * sets flag 0x10000000; returns 0. */
void Cd_enqueue_4_id(u32 id);
s32 Moji_cmd_8F_cd_load(MojiSlot *slot) {
    if ((slot->flags & 0x1000000) == 0) {
        slot->flags |= 0x1000000;
        Cd_enqueue_4_id(Moji_read_u32(PS1_P(u8, slot->w6C + 1)));
    } else if (func_8001D878()) {
        slot->cnt = 5;
        D_80098A58 |= 0x100000;
        slot->flags = (slot->flags | 0x40000) & 0xFEFFFFFF;
        slot->w6C += 5;
    }
    slot->flags |= 0x10000000;
    return 0;
}

extern u32 D_8008CACC[];

/* A MojiCmdFn: call of a script chosen by the byte after the command, [cmd, n]: pushes the parse position + 2 on the slot's second stack (index hC0) and jumps the parse position to the n-th script of the
 * slot's text (the halfword offset table at +0x44, when set) or of the table D_8008CACC. Returns 1. */
s32 func_8005497C(MojiSlot *slot) {
    u32 target;
    u32 text;

    slot->stack2[slot->hC0++] = slot->w6C + 2;
    text = slot->w44;
    /* codegen: slot->w6C is read again at each use; a local caching it differs by 15 differing lines (136 -> 116 B) */
    if (text != 0) {
        target = text + *PS1_P(u16, text + PS1_P(u8, slot->w6C)[1] * 2);
    } else {
        target = D_8008CACC[PS1_P(u8, slot->w6C)[1]];
    }
    slot->w6C = target;
    return 1;
}

/* A MojiDrawFn: the draw-side twin of func_8005497C: pushes the draw position + 2 on the slot's stack (index hBE) and jumps the draw position to the n-th script, n being the byte after the command. */
void func_80054A04(MojiSlot *slot) {
    u32 target;
    u32 text;

    slot->stack[slot->hBE++] = slot->draw + 2;
    text = slot->w44;
    /* codegen: slot->draw is read again at each use; a local caching it differs by 15 lines (128 -> 108 B) */
    if (text != 0) {
        target = text + *PS1_P(u16, text + PS1_P(u8, slot->draw)[1] * 2);
    } else {
        target = D_8008CACC[PS1_P(u8, slot->draw)[1]];
    }
    slot->draw = target;
}

/* A MojiCmdFn, the return of Moji_cmd_D0_call: pops the parse position saved on the slot's second stack (index hC0). Returns 1. */
s32 Moji_cmd_91_return(MojiSlot *slot) {
    slot->w6C = slot->stack2[--slot->hC0];
    return 1;
}

/* Pops the slot's saved draw position (the reverse of Moji_draw_C1_call). */
void Moji_draw_91_return(MojiSlot *slot) {
    slot->hBE--;
    slot->draw = slot->stack[slot->hBE];
}

/* A MojiCmdFn: drops the flag bit 0x02000000 (clearing +0x7D with it), keeps the byte after the command byte at +0x7C and calls the draw
 * handler it indexes in D_8008AAC0; never ends the stretch. */
s32 Moji_cmd_93_sub(MojiSlot *slot) {
    if (slot->flags & 0x02000000) {
        slot->flags &= 0xFDFFFFFF;
        slot->b7D = 0;
    }
    slot->endIdx = PS1_P(u8, slot->w6C)[1];
    PS1_FN(MojiDrawFn, D_8008AAC0[slot->endIdx])(slot);
    return 0;
}

extern u32 D_8008AB08[]; /* the step-by-n draw handlers (Moji_draw_skip3 ...), indexed by the sub-opcode kept at +0x7C */

/* A MojiDrawFn: calls the handler D_8008AB08 holds for the sub-opcode Moji_cmd_93_sub kept in +0x7C. */
void Moji_draw_93_sub(MojiSlot *slot) {
    PS1_FN(MojiDrawFn, D_8008AB08[slot->endIdx])(slot);
}

/* A MojiCmdFn: sets flag bits 0x08000000 and steps the parse position by 1. */
s32 Moji_cmd_94_set_bit27(MojiSlot *slot) {
    slot->flags |= 0x08000000;
    slot->w6C++;
    return 1;
}

/* A MojiCmdFn that does nothing. */
int Moji_cmd_nop(MojiSlot *slot) {
    return 0;
}

/* A MojiCmdFn: sets flag bits 0x400800, clears the halfword +0xBC, bumps the byte at +0x72 and steps the parse position by 3. */
s32 Moji_cmd_96_choice(MojiSlot *slot) {
    slot->flags |= 0x400800;
    slot->hBC = 0;
    slot->b72++;
    slot->w6C += 3;
    return 1;
}

/* A MojiDrawFn: the choice cursor of a menu script. The script bytes at the draw position (+0x14) hold the cursor targets for the pad directions (the
 * bytes at +1 and +2, high nibble for one direction and low for the other); the pad edge halfword (+0xBA) moves the cursor byte (+0x71) at once and
 * the held word (+0xB8, with the edge half in its upper 16 bits) repeats it after 13 passes (the counter +0xBC). Writes the draw byte +3 (0xED, then 0x60),
 * sets flag bit 0x800000 and, when the cursor moved, plays sound 0x81. Ends with the draw position stepping by 3. */
void Moji_draw_96_choice_cursor(MojiSlot *slot) {
    s16 old;
    s32 cur;
    u32 held;
    u32 edge;

    PS1_P(u8, slot->draw)[3] = 0xED; /* NEEDED: `slot->draw` is read again at each of its 11 uses, as the original does: a local for it changes 46 differing lines, size 616 -> 544 B */
    cur = slot->b71;
    slot->shade = 0;
    if (cur == (s8)slot->b73 && (slot->flags & 0xC00000) == 0) {
        old = cur;
        edge = slot->pad.h.hBA;
        if (!(edge & 0x4000)) {
            if (edge & 0x10) {
                slot->b71 = PS1_P(u8, slot->draw)[2] >> 4;
                slot->hBC = 0;
            } else {
                held = slot->pad.w;
                if ((held & 0x100010) == 0x10) {
                    if (slot->hBC >= 13) {
                        slot->b71 = PS1_P(u8, slot->draw)[2] >> 4;
                        slot->hBC = 12;
                    } else {
                        slot->hBC++;
                    }
                } else if (edge & 0x40) {
                    slot->b71 = PS1_P(u8, slot->draw)[2] & 0xF;
                    slot->hBC = 0;
                } else if ((held & 0x400040) == 0x40) {
                    if (slot->hBC >= 13) {
                        slot->b71 = PS1_P(u8, slot->draw)[2] & 0xF;
                        slot->hBC = 12;
                    } else {
                        slot->hBC++;
                    }
                } else if (edge & 0x80) {
                    slot->b71 = PS1_P(u8, slot->draw)[1] >> 4;
                    slot->hBC = 0;
                } else if ((held & 0x800080) == 0x80) {
                    if (slot->hBC >= 13) {
                        slot->b71 = PS1_P(u8, slot->draw)[1] >> 4;
                        slot->hBC = 12;
                    } else {
                        slot->hBC++;
                    }
                } else if (edge & 0x20) {
                    slot->b71 = PS1_P(u8, slot->draw)[1] & 0xF;
                    slot->hBC = 0;
                } else if ((held & 0x200020) == 0x20) {
                    if (slot->hBC >= 13) {
                        slot->b71 = PS1_P(u8, slot->draw)[1] & 0xF;
                        slot->hBC = 12;
                    } else {
                        slot->hBC++;
                    }
                }
            }
        }
        PS1_P(u8, slot->draw)[3] = 0x60;
        slot->shade += 0x30;
        slot->w74 = slot->draw + 3;
        slot->flags |= 0x800000;
        if (old != slot->b71) {
            func_8001A008(0x81, 1, 0);
        }
    }
    slot->shade += 0x50;
    slot->b73++;
    slot->draw += 3;
}

extern u8 D_800BE2F8[];
extern u8 D_8009899C; /* a byte next to D_800988F4 */
extern u8 D_800988F4;

/* MojiCmdFn of opcodes 0x97, 0xE8 and 0xEA (entries of D_8008A91C): the cursor of a choice list (the title's Continue, the card screens), the
 * script bytes being [opcode, list flags, one target byte per entry; the entry count is +0x72]. The first call (flag 0x01000000 not yet set) sets
 * the delay counter (+4) to 5 and picks the cursor +0x71 from the remembered cursors +0x79/+0x7A/+0x7B (list flag bits 0x40/0x20/0x10) or the
 * flags' low six bits, list flag 0x80 setting window flag 0x8000. Every call sets D_80098A58 bit 0x40000 and, while the counter is above 0,
 * counts it down and returns 0. With the counter at 0 the pad edge halfword (+0xBA) decides: the cross bit 0x4000 chooses at once, the triangle
 * bit 0x1000 (with window flag 0x8000) or the start bit 0x8 (with the game state byte D_800C1B10 = 4) chooses the last entry (sound 0x83), a
 * choice otherwise plays sound 0x82; no such press returns 0, as does window flag 0x4000 with the cursor off the last entry and no triangle.
 * A choice puts the cursor (for 0xE8, its byte in D_800BE2F8) in D_80098A58's low byte with bit 30; for 0xEA the cursors 1..4 call
 * func_80060F84/80061064/80061144/80061224 and return 0. Otherwise it remembers the cursor (in the slots the list flags name), writes 0xED at
 * +0x74's address, sets the parse position to the entry's target script (an offset through the table at +0x44, else the D_8008CACC entry;
 * past the list when the target byte is 0xFF) and returns 1. Equivalence test (kept from the FUNCTIONAL stage):
 * src/pc/functest/Moji_cmd_97_choice_select.c. */
s32 Moji_cmd_97_choice_select(MojiSlot *slot) {
    u32 flags;
    s32 list_flags;
    s8 cursor;   /* a signed byte (as s32: 29 differing lines, 1,196 B against 1,200) */
    u8 entry;  /* a byte (as s32 or u32: 4 differing lines) */
    u8 *script;
    s32 step;
    u32 table;
    u32 target;

    flags = slot->flags;
    if (!(flags & 0x1000000)) {
        slot->flags = (flags | 0x1000000) & 0xFFFF7FFF;
        slot->cnt = 5;
        list_flags = PS1_P(u8, slot->w6C)[1];
        if (list_flags & 0x40) {
            if (list_flags & 0x80) {
                slot->flags |= 0x8000;
            }
            slot->b71 = slot->b79;
        } else if (list_flags & 0x20) {
            if (list_flags & 0x80) {
                slot->flags |= 0x8000;
            }
            slot->b71 = slot->b7A;
        } else if (list_flags & 0x10) {
            if (list_flags & 0x80) {
                slot->flags |= 0x8000;
            }
            slot->b71 = slot->b7B;
        } else {
            if (list_flags & 0x80) {
                slot->flags |= 0x8000;
            }
            slot->b71 = PS1_P(u8, slot->w6C)[1] & 0x3F;
        }
    }
    slot->flags = (slot->flags | 0x10000000) & 0xFFBFFFFF;
    D_80098A58 |= 0x40000;
    if (slot->cnt > 0) {
        goto dec;
    }
    /* the pad halfword +0xBA is read at each test (cached in a local: 40 differing lines, 1,168 B against 1,200) */
    if ((slot->flags & 0x4000) && slot->b71 != (s8)slot->b72 - 1 && !(slot->pad.h.hBA & 0x1000)) {
        goto done;
    }
    if (!(slot->pad.h.hBA & 0x4000)) {
        if (!(slot->pad.h.hBA & 0x1000) || !(slot->flags & 0x8000)) {
            if (!(slot->pad.h.hBA & 8)) {
                goto done;
            }
            if (D_800C1B10[0] != 4) {
                goto done;
            }
        }
    }
    if (((slot->pad.h.hBA & 0x1000) && (slot->flags & 0x8000)) || ((slot->pad.h.hBA & 8) && D_800C1B10[0] == 4)) {
        slot->b71 = slot->b72 - 1;
        func_8001A008(0x83, 1, 0);
    } else {
        func_8001A008(0x82, 1, 0);
    }
    script = PS1_P(u8, slot->w6C);
    D_80098A58 &= ~0xFF;
    if (script[0] == 0xEA && slot->b71 != 5 && slot->b71 != 0) { /* PS1-layout: the script's opcode byte */
        switch (slot->b71) {
        case 1:
            func_80060F84(script);
            break;
        case 2:
            func_80061064(script);
            break;
        case 3:
            func_80061144(script);
            break;
        case 4:
            func_80061224(script);
            break;
        }
        goto done;
    }
    if (PS1_P(u8, slot->w6C)[0] == 0xE8) {
        D_80098A58 |= D_800BE2F8[slot->b71] | 0x40000000;
    } else {
        D_80098A58 |= (u8)slot->b71 | 0x40000000;
    }
    *PS1_P(u8, slot->w74) = 0xED;
    slot->cnt = 5;
    slot->flags = (slot->flags | 0x400000) & 0xEEFF97FF;
    cursor = slot->b71;
    entry = PS1_P(u8, slot->w6C)[cursor + 2];
    if (PS1_P(u8, slot->w6C)[1] & 0x40) {
        slot->b79 = cursor;
        D_800988F4 = D_8009899C;
    }
    if (PS1_P(u8, slot->w6C)[1] & 0x20) {
        slot->b7A = slot->b71;
    }
    if (PS1_P(u8, slot->w6C)[1] & 0x10) {
        slot->b7B = slot->b71;
    }
    if (entry == 0xFF) {
        step = (s8)slot->b72 + 2;
        slot->w6C += step;
    } else {
        slot->sC2 = entry;
        table = slot->w44;
        if (table != 0) {
            target = table + *PS1_P(u16, table + entry * 2);
        } else {
            target = D_8008CACC[entry];
        }
        slot->w48 = target;
        slot->w6C = target;
        slot->color = 0;
        slot->colorSet = 0;
        slot->b72 = 0;
    }
    slot->shade = 0x80;
    return 1;
dec:
    slot->cnt--;
done:
    slot->shade = 0x80;
    return 0;
}

/* A text-script command: steps the draw position by the signed byte at +0x72 plus 2. */
void Moji_draw_97_skip_choice(MojiSlot *slot) {
    s32 step = (s8)slot->b72 + 2;
    slot->draw += step;
}

/* A MojiCmdFn: clears flag bit 0x08000000 and steps the parse position by 1. */
s32 Moji_cmd_98_clear_bit27(MojiSlot *slot) {
    slot->flags &= 0xF7FFFFFF;
    slot->w6C++;
    return 1;
}

/* A MojiCmdFn: the text request command [cmd, slot_no, entry]. Starts the message in slot_no (a signed byte) with func_8005382C: with the window's text
 * start (+0x44) set, that text and the entry byte; else the entry-th text of the table D_8008CACC and entry 0xFF (the text itself). The parse position
 * steps by 3. */
s32 Moji_cmd_99_text_request(MojiSlot *slot) {
    s32 pos = slot->w6C;
    u8 *script = PS1_P(u8, pos);
    u8 slot_no = script[1];
    u8 entry = script[2];
    u32 text = slot->w44;
    slot->w6C = pos + 3;
    if (text != 0) {
        func_8005382C((s8)slot_no, text, entry);
    } else {
        func_8005382C((s8)slot_no, D_8008CACC[entry], 0xFF);
    }
    return 1;
}

/* A MojiCmdFn: sets the scene flag whose number is the halfword after the command byte; the parse position steps by 3. Returns 1. */
s32 Moji_cmd_9A_sce_flag_set(MojiSlot *slot) {
    func_8001DA8C((u16)Moji_read_u16(PS1_P(u8, slot->w6C + 1)));
    slot->w6C += 3;
    return 1;
}

/* A MojiCmdFn: clears the scene flag whose number is the halfword after the command byte (the counterpart of Moji_cmd_9A_sce_flag_set); the parse position steps by 3. Returns 1. */
s32 Moji_cmd_9B_sce_flag_clear(MojiSlot *slot) {
    func_8001DCD0((u16)Moji_read_u16(PS1_P(u8, slot->w6C + 1)));
    slot->w6C += 3;
    return 1;
}

/* A MojiCmdFn, the branch on a scene flag: [cmd, flag lo, flag hi, entry if set, entry if clear]. The flag is the halfword after the command byte; the entry
 * byte (0xFF = none) of the matching case either steps the parse position by 5, or is stored in the halfword +0xC2 and selects the entry-th offset of the
 * halfword table at the window's text start (+0x44), which becomes the parse position (and +0x48). Returns 1. */
s32 Moji_cmd_9C_sce_flag_branch(MojiSlot *slot) {
    u8 sel;
    u32 text;
    /* (u16) kept: without it 1 differing line (formlint) */
    if (Sce_flag_test((u16)Moji_read_u16(PS1_P(u8, slot->w6C + 1))) != 0) {
        sel = PS1_P(u8, slot->w6C)[3];
    } else {
        sel = PS1_P(u8, slot->w6C)[4];
    }
    if (sel == 0xFF) {
        slot->w6C += 5;
    } else {
        text = slot->w44;
        slot->sC2 = sel;
        slot->w6C = text + *PS1_P(u16, text + sel * 2);
        slot->w48 = slot->w6C;
    }
    return 1;
}

/* A MojiCmdFn, the scrolling-window step: on first entry sets flag 0x01000000, reads the tick count at +1 and steps the line count (b3B); each call sets flag 0x10000000 and counts down; once the count is below 0
 * and the scroll for the lines (12 each) has run out it clears the answer indexes and flags and moves the parse position by 3, else moves the line offset (lineh) back by the step b3A. Returns 0 (stay). */
s32 func_800554E4(MojiSlot *slot) {
    s32 total;
    s32 cnt;

    if (!(slot->flags & 0x01000000)) {
        slot->flags |= 0x01000000;
        slot->cnt = Moji_read_u16(PS1_P(u8, slot->w6C + 1));
        slot->b3B++;
    }
    slot->flags |= 0x10000000;
    total = (s8)slot->b3B * 12;
    slot->cnt--;
    cnt = slot->cnt;
    if (cnt < 0) {
        s8 step = slot->b3A; /* codegen: a signed byte; as s32 it is 1 differing line */

        if (cnt * step < -total) {
            slot->b71 = 0;
            slot->b72 = 0;
            slot->b73 = 0;
            slot->b3B = 0;
            slot->lineh += total;
            slot->flags &= 0xFEFFFFFF;
            slot->w6C += 3;
            slot->w48 = slot->w6C;
            slot->colorSet = slot->color;
        } else {
            slot->lineh -= step;
        }
    }
    return 0;
}

/* A MojiDrawFn: the glyph cursor x (+0x10) advances by the halfword after the command byte at the draw position (+0x14), which steps by 3. */
void Moji_draw_A0_advance_x(MojiSlot *slot) {
    slot->cx += Moji_read_u16(PS1_P(u8, slot->draw + 1));
    slot->draw += 3;
}

/* A MojiCmdFn: sets flag bits 0x20000000 and steps the parse position by 1. */
s32 Moji_cmd_A1_set_bit29(MojiSlot *slot) {
    slot->flags |= 0x20000000;
    slot->w6C++;
    return 1;
}

/* A MojiCmdFn: clears flag bit 0x20000000 and steps the parse position by 1. */
s32 Moji_cmd_A2_clear_bit29(MojiSlot *slot) {
    slot->flags &= 0xDFFFFFFF;
    slot->w6C++;
    return 1;
}

extern s8 D_800987D4[]; /* unsized: absolute addressing */
extern u8 D_80097F60[]; /* unsized: its address is an argument */

/* A MojiCmdFn, the "wait for a button" command: on the first entry (flag 0x1000000) the counter (+4) is 10; flag 0x10000000 is set; the counter runs down by 1 a call;
 * when spent, with flag 0x40000 or a button of the mask 0xF000 in the pad word at +0xB8: D_80098A58 gets 0x80000, the flag 0x1000000 is cleared and the parse position steps by 1;
 * otherwise, if the low nibble of D_80098960 is under 8, D_800987D4 is cleared and func_8001FE38 gets the window's origin (x and y less 4, 12-pixel cells
 * added) packed as x | (y << 9) and D_80097F60. Returns 0. */
s32 Moji_cmd_9F_wait_button(MojiSlot *slot) {
    if (!(slot->flags & 0x1000000)) {
        slot->flags |= 0x1000000;
        slot->cnt = 0xA;
    }
    slot->flags |= 0x10000000;
    if (slot->cnt <= 0) {
        if (!(slot->flags & 0x40000) && !(slot->pad.h.hB8 & 0xF000)) {
            if ((D_80098960 & 0xF) < 8U) {
                D_800987D4[0] = 0;
                func_8001FE38(((s16)slot->x + slot->wcells * 0xC - 4) | (((s16)slot->y + slot->hcells * 0xC - 4) << 9), D_80097F60);
            }
        } else {
            D_80098A58 |= 0x80000;
            slot->flags &= 0xFEFFFFFF;
            slot->w6C += 1;
        }
    } else {
        slot->cnt--;
    }
    return 0;
}

/* A MojiCmdFn (a timed wait): the first call sets flag 0x01000000 and reads the delay counter from the halfword at the parse position + 1; every call sets flag
 * 0x10000000; while the counter is positive and flag 0x40000 is set it counts down and returns 0; else it clears flags 0x11000000, steps the parse position by 3,
 * zeroes the counter and returns 1. Name source: behaviour, and the opcode 0xA4 of the command table D_8008A91C (its entry 0x8008ABAC; m7-swfix19). */
/* MATCHING (m7-swfix19; was FUNCTIONAL, 7 lines off): the count-down is the last block and the ending block stores the zero count before
 * it reads the flags again (the store makes cc1 reload them). The FUNCTIONAL order (the count-down first, the zero count stored last) put
 * the count-down block first and kept the flags in a register: 7 differing lines; the count-down last with the zero count last: 14. */
s32 Moji_cmd_A4_wait_frames(MojiSlot *slot) {
    if ((slot->flags & 0x1000000) == 0) {
        slot->flags |= 0x1000000;
        slot->cnt = Moji_read_u16(PS1_P(u8, slot->w6C + 1));
    }
    slot->flags |= 0x10000000;
    if (slot->cnt <= 0 || (slot->flags & 0x40000) == 0) {
        slot->cnt = 0;
        slot->flags &= 0xEEFFFFFF;
        slot->w6C += 3;
        return 1;
    }
    slot->cnt--;
    return 0;
}

extern s32 D_800987B8[]; /* a pointer to the camera script's target (three halfwords); an array: each access loads the pointer again */
extern ReqRec D_800987B0[1]; /* the 12-byte request record (include/reqrec.h); the script command stores its flags byte +1 */
extern u8 D_800C4C48[];
extern s32 D_800A396C[];
void Camera_move_start_scene_hold(s32 *, s32, s32, s32);
void Camera_move_start(s32 *, s32, s32, s32);
u32 func_8003A13C(void);

/* A MojiCmdFn, opcode 0xA5 of the command table (entry 33 from 0x8008AB2C, between the timed wait and the stage jump): aim the camera at the script's target.
 * Script bytes after the opcode, as halfwords: +1 the request byte (stored at D_800987B0 + 1), +3 the distance, +5 a turn added to the bearing from the target to the player,
 * +7 a tilt added to the pitch base D_800A396C, +9 a height added to the target's y. The target is the position D_800987B8 points to (three halfwords).
 * On the first call (flag 0x1000000 clear) it reads those and starts the camera with Camera_move_start_scene_hold, or with Camera_move_start when the scene flag D_800C4C48 is set; then, every call,
 * it waits for func_8003A13C (the move is under way until the camera's byte +0xA turns negative): returns 0 while waiting, else clears the flags 0x11000000 and steps the script by 0xB.
 * The `& 0xFFFF` masks and the `(s16)` cast are needed: each one changes the compiled code (formlint). `distance = (yaw = ...)` and the pointer
 * local `request` (set first, so it lands in a saved register) steer the register choice to the original's. */
#ifdef NON_MATCHING
/* FUNCTIONAL: this C was MATCHING with a comment that justifies the code by the compiler's output (D10) (devicelint); kept as the PC body, the PS1 build is INCLUDE_ASM. Its byte identity at commit 359cd9866 is the equivalence proof (no functest). */
s32 Moji_cmd_A5_aim_camera(MojiSlot *slot) {
    s32 look[4]; /* Camera_move_start copies four words (Camera_move_start_scene_hold's helper too) */
    SVECTOR from;
    s32 distance, yaw;
    ReqRec *request = D_800987B0;
    PL_WORK *pl = (PL_WORK *)D_800B51B0;

    if (!(slot->flags & 0x1000000)) {
        slot->flags |= 0x1000000;
        from = *PS1_P(SVECTOR, D_800987B8[0]);
        look[0] = PS1_P(s16, D_800987B8[0])[0];
        /* the (s16) cast and the masks below are kept: dropping one changes the code */
        look[1] = PS1_P(s16, D_800987B8[0])[1] + (s16)Moji_read_u16(PS1_P(u8, slot->w6C + 9));
        look[2] = PS1_P(s16, D_800987B8[0])[2];
        PS1_RESIDUE(look[3]); /* the fourth word is stack residue on the PS1; the camera helpers copy it, so it is zero on the host */
        if (D_800C4C48[0] == 0) {
            /* masked halfword reads (zero-extended) */
            distance = (yaw = Moji_read_u16(PS1_P(u8, slot->w6C + 3)) & 0xFFFF);
            yaw = func_80031198(&from, (SVECTOR *)&pl->pos) + (Moji_read_u16(PS1_P(u8, slot->w6C + 5)) & 0xFFFF);
            Camera_move_start_scene_hold(look, distance, yaw, D_800A396C[0] + (Moji_read_u16(PS1_P(u8, slot->w6C + 7)) & 0xFFFF));
        } else {
            /* masked halfword reads (zero-extended) */
            distance = Moji_read_u16(PS1_P(u8, slot->w6C + 3)) & 0xFFFF;
            yaw = func_80031198(&from, (SVECTOR *)&pl->pos) + (Moji_read_u16(PS1_P(u8, slot->w6C + 5)) & 0xFFFF);
            /* same masks as above */
            Camera_move_start(look, distance, yaw, D_800A396C[0] + (Moji_read_u16(PS1_P(u8, slot->w6C + 7)) & 0xFFFF));
        }
        slot->flags |= 0x10000;
        request->flags = Moji_read_u16(PS1_P(u8, slot->w6C + 1));
    }
    slot->flags |= 0x10000000;
    if (func_8003A13C() != 0) {
        return 0;
    }
    slot->flags &= 0xEEFFFFFF;
    slot->w6C += 0xB;
    return 1;
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", Moji_cmd_A5_aim_camera);
#endif

/* A MojiCmdFn, the jump on the stage: [cmd, stage, sub, entry, other]. When the stage and the sub-number are the ones named (bytes +1 and +2) the entry is the byte at +3, else the
 * byte at +4 (0xFF = none: the parse position steps past the 5 bytes). A chosen entry is stored in the halfword +0xC2 and selects the entry-th offset of the halfword table at the
 * window's text start (+0x44); that address becomes the text start (+0x48) and the parse position. Returns 1. */
s32 Moji_cmd_A6_stage_jump(MojiSlot *slot) {
    u8 *script = PS1_P(u8, slot->w6C);
    u8 entry;
    s32 text_pos;

    if (Game_stage[0] == script[1] && D_800C1B61[0] == script[2]) {
        entry = script[3];
    } else {
        entry = PS1_P(u8, slot->w6C)[4];
    }
    if (entry == 0xFF) {
        slot->w6C = slot->w6C + 5;
    } else {
        text_pos = slot->w44;
        slot->sC2 = entry;
        text_pos = text_pos + *PS1_P(u16, text_pos + entry * 2);
        slot->w6C = text_pos;
        slot->w48 = text_pos;
    }
    return 1;
}

/* A MojiCmdFn, the screen effect command (opcode 0xA7; 9 bytes: [cmd, stop (halfword), slot (halfword), mode word]). With a nonzero stop halfword it stops the screen effect slot that the
 * next halfword names, sign-extended (a negative one stops all four: func_80063F28). With a zero one it starts the effect: the slot (unsigned) and the mode word go to Screen_fx_start. The parse
 * position steps by 9. Returns 1. */
s32 Moji_cmd_A7_screen_fx(MojiSlot *slot) {
    s32 slot_no;

    if ((u16)Moji_read_u16(PS1_P(u8, slot->w6C + 1))) {
        func_80063F28((s16)Moji_read_u16(PS1_P(u8, slot->w6C + 3)));
    } else {
        slot_no = (u16)Moji_read_u16(PS1_P(u8, slot->w6C + 3));
        Screen_fx_start(slot_no, Moji_read_u32(PS1_P(u8, slot->w6C + 5)));
    }
    slot->w6C = slot->w6C + 9;
    return 1;
}

/* A MojiCmdFn of opcode 0xA8 (entry 0xA8 of D_8008A91C, between Moji_cmd_A7_screen_fx and Moji_cmd_A9_clear_bit16): without flag 0x4000000 the parse position steps by 1 and it returns 1; with it, flag 0x100000 is
 * set and the draw handler D_8008AAC0 holds for the sub-opcode +0x7C is called (as Moji_cmd_84_wait_stop does when its delay is spent), and it returns 0, the window staying on the command. */
s32 func_80055BB0(MojiSlot *slot) {
    if (slot->flags & 0x4000000) {
        slot->flags |= 0x100000;
        PS1_FN(MojiDrawFn, D_8008AAC0[slot->endIdx])(slot);
    } else {
        slot->w6C = slot->w6C + 1;
        return 1;
    }
    return 0;
}

s32 Camera_move_end_scene_restore(void); /* returns a value that Moji_cmd_A9_clear_bit16 ignores */

/* A MojiCmdFn: if flag 0x10000 is set, calls Camera_move_end_scene_restore and clears it; the parse position steps by 1. */
s32 Moji_cmd_A9_clear_bit16(MojiSlot *slot) {
    if (slot->flags & 0x10000) {
        Camera_move_end_scene_restore();
        slot->flags &= 0xFFFEFFFF;
    }
    slot->w6C = slot->w6C + 1;
    return 1;
}

extern u32 D_8008D0D4[]; /* the game variables the script commands name by index: the address of a byte each */

/* A MojiCmdFn of opcode 0xAC: [cmd, variable, value]: stores the byte at +2 into the game variable whose address is entry (byte at +1) of D_8008D0D4; the parse position steps by 3. Returns 1. */
s32 Moji_cmd_AC_var_set(MojiSlot *slot) {
    u8 *cmd = PS1_P(u8, slot->w6C);
    *PS1_P(u8, D_8008D0D4[cmd[1]]) = cmd[2];
    slot->w6C += 3;
    return 1;
}

/* A MojiCmdFn of opcode 0xAD (entry 0xAD of D_8008A91C; the setup of a menu of on/off entries of 7 bytes, the sibling of Moji_cmd_96_choice, whose draw handler is Moji_draw_AD_choice_toggle_cursor): clears the halfword +0xBC, sets the flag bits 0x404000, counts the byte +0x72 up and steps the parse position by 7. Returns 1. */
s32 Moji_cmd_AD_choice_toggle(MojiSlot *slot) {
    slot->hBC = 0;
    slot->flags |= 0x404000;
    slot->b72++;
    slot->w6C += 7;
    return 1;
}

/* A MojiDrawFn of opcode 0xAD (entry 0xAD of D_8008AAC4): the on/off menu cursor of a message script (the 7-byte sibling of Moji_draw_96_choice_cursor, which it copies in the cursor moves: the pad edge halfword +0xBA and the held word +0xB8 with the repeat
 * counter +0xBC move the cursor byte +0x71 by the targets in the bytes at +2 of the script at the draw position +0x14). The pad edge bits 0x80 and 0x20 (not held, and not on the last entry +0x72 - 1) also set the
 * game variable whose address is entry (byte +3) of D_8008D0D4 to 0 or to 1, with the cue 0x82 when it changes; 0x4000 toggles it (cue 0x82, and clears the edge bit, unless on the last entry).
 * Then it starts the text of the entry through func_8005382C: the byte +4 is the window, the text address the slot's +0x44 (with the entry in the byte at variable + 5 as the index) or, without it, the entry
 * D_8008CACC[that byte]; sets the draw byte +7 (0xED, then 0x60), flag bit 0x800000, the cue 0x81 when the cursor moved, and ends with the draw position stepping by 7. */
void Moji_draw_AD_choice_toggle_cursor(MojiSlot *slot) {
    s16 old;
    s32 cur;
    u32 held;
    u32 edge;
    u8 *var;
    u32 text;
    s32 code;

    PS1_P(u8, slot->draw)[7] = 0xED;
    cur = slot->b71;
    slot->shade = 0;
    if (cur == (s8)slot->b73 && (slot->flags & 0xC00000) == 0) {
        old = cur;
        edge = slot->pad.h.hBA;
        if (edge & 0x10) {
            slot->b71 = PS1_P(u8, slot->draw)[2] >> 4;
            slot->hBC = 0;
        } else {
            held = slot->pad.w;
            if ((held & 0x100010) == 0x10) {
                if (slot->hBC >= 13) {
                    slot->b71 = PS1_P(u8, slot->draw)[2] >> 4;
                    slot->hBC = 12;
                } else {
                    slot->hBC++;
                }
            } else if (edge & 0x40) {
                slot->b71 = PS1_P(u8, slot->draw)[2] & 0xF;
                slot->hBC = 0;
            } else if ((held & 0x400040) == 0x40) {
                if (slot->hBC >= 13) {
                    slot->b71 = PS1_P(u8, slot->draw)[2] & 0xF;
                    slot->hBC = 12;
                } else {
                    slot->hBC++;
                }
            } else if (edge & 0x80) {
                slot->hBC = 0;
                if (slot->b71 != (s8)slot->b72 - 1) {
                    if (*PS1_P(u8, D_8008D0D4[PS1_P(u8, slot->draw)[3]]) == 1) {
                        func_8001A008(0x82, 1, 0);
                    }
                    *PS1_P(u8, D_8008D0D4[PS1_P(u8, slot->draw)[3]]) = 0;
                }
            } else if (edge & 0x20) {
                slot->hBC = 0;
                if (slot->b71 != (s8)slot->b72 - 1) {
                    if (*PS1_P(u8, D_8008D0D4[PS1_P(u8, slot->draw)[3]]) == 0) {
                        func_8001A008(0x82, 1, 0);
                    }
                    *PS1_P(u8, D_8008D0D4[PS1_P(u8, slot->draw)[3]]) = 1;
                }
            } else if (edge & 0x4000) {
                var = PS1_P(u8, D_8008D0D4[PS1_P(u8, slot->draw)[3]]);
                *var ^= 1;
                if (slot->b71 != (s8)slot->b72 - 1) {
                    func_8001A008(0x82, 1, 0);
                    slot->pad.h.hBA &= 0xBFFF;
                }
            }
        }
        text = slot->w44;
        code = 0xFF;
        if (text != 0) {
            u8 *d = PS1_P(u8, slot->draw);

            code = d[*PS1_P(u8, D_8008D0D4[d[3]]) + 5];
            func_8005382C(d[4], text, code);
        } else {
            u8 *d = PS1_P(u8, slot->draw);

            text = D_8008CACC[d[*PS1_P(u8, D_8008D0D4[d[3]]) + 5]];
            func_8005382C(d[4], text, code);
        }
        PS1_P(u8, slot->draw)[7] = 0x60;
        slot->w74 = slot->draw + 7;
        /* codegen: no behaviour change; the original's redundant byte load/store
           of shade must stay (without it the function is 976 B, not 980 B) */
        slot->shade += 0;
        slot->flags |= 0x800000;
        if (old != slot->b71) {
            func_8001A008(0x81, 1, 0);
        }
    }
    slot->shade += 0x80;
    slot->b73++;
    slot->draw += 7;
}

/* A MojiDrawFn of opcode 0xAE (entry 0xAE of D_8008AAC4; its command is Moji_cmd_skip3, the script is [opcode, variable, value]): the shade byte +0x78 becomes 0x80 when the game variable whose address is entry (byte +1)
 * of D_8008D0D4 equals the byte at +2, else 0x40 (the entries of the on/off menu are drawn dim or bright by it); the draw position steps by 3. */
void Moji_draw_AE_var_shade(MojiSlot *slot) {
    u8 *script = PS1_P(u8, slot->draw);
    int same;
    /* codegen: no behaviour change; the do { } while (0) and the int temporary keep the shade in v0 and the store ahead of the reload of draw */
    do {
        same = *PS1_P(u8, D_8008D0D4[script[1]]) == script[2]; /* PS1-layout: the script bytes +1 and +2 of the opcode */
        slot->shade = same ? 0x80 : 0x40;
    } while (0);
    slot->draw += 3;
}

/* A MojiCmdFn: bumps the byte at +0x3B and steps the parse position by 2. */
s32 Moji_cmd_AF_newline_n(MojiSlot *slot) {
    slot->b3B++;
    slot->w6C += 2;
    return 1;
}

/* A text-script command: restarts the glyph column at the window origin, takes the colour from +0x70, adds the byte after the command to the glyph row and steps the draw position by 2. */
void Moji_draw_AF_newline_n(MojiSlot *slot) {
    u32 rows;

    slot->cx = slot->x;
    rows = PS1_P(u8, slot->draw)[1];
    slot->color = slot->color70;
    slot->cy += rows;
    slot->draw += 2;
}

/* A text-script command: takes the shade from the byte after the command and steps the draw position by 2. */
void Moji_draw_B0_shade(MojiSlot *slot) {
    slot->shade = PS1_P(u8, slot->draw)[1];
    slot->draw += 2;
}

s32 Player_life_charge(s32 arg);

/* A MojiCmdFn (opcode 0xB2): the wait for the life charge of Data's "Energy Charge" (seen on screen: the message "Life Gauge fully charged." follows). Each frame it asks Player_life_charge(1) to add to the
 * player's life; while that says "not full yet" it returns 0 (the parse position stays, the command runs again next frame); once it is full it steps the parse position past the opcode byte and returns 1. */
s32 Moji_cmd_B2_wait_life_charge(MojiSlot *slot) {
    if (Player_life_charge(1) != 0) {
        slot->w6C = slot->w6C + 1;
        return 1;
    }
    return 0;
}

s32 func_8005DAEC(s32 arg);

/* A MojiCmdFn like Moji_cmd_B2_wait_life_charge, waiting on func_8005DAEC(1) (the player slot's halfword at +0x4FA charged by 0x10; which command it is was not identified): returns 0 (the parse position
 * stays) until that says done, then steps the parse position by 1 and returns 1. */
s32 func_800561E8(MojiSlot *slot) {
    if (func_8005DAEC(1) != 0) {
        slot->w6C = slot->w6C + 1;
        return 1;
    }
    return 0;
}

s32 func_8005DA1C(s32 arg);

/* The twin of func_800561E8 waiting on func_8005DA1C(1) (the cursor state of func_8005D528) instead: returns 0 (the parse position stays) until that says done, then steps the parse position by 1 and
 * returns 1. */
s32 func_80056234(MojiSlot *slot) {
    if (func_8005DA1C(1) != 0) {
        slot->w6C = slot->w6C + 1;
        return 1;
    }
    return 0;
}

/* A MojiCmdFn (opcode 0xB5), the jump on two conditions: [cmd, entry if neither, entry if the second only, entry if the first only, entry if both] (the entry bytes at +1 .. +4; 0xFF = none: the parse
 * position steps past the 5 bytes). The conditions are the low bytes of func_8005DA1C(0) (the byte D_800BBD87 is clear) and func_8005DAEC(0) (the player slot's halfword at +0x4FA equals the table step
 * func_80037604 gives); what they mean for the player is not settled, so the name says only what it does. It is the first stop of Data's "Energy Charge" (docs/pc-card-t9.md T9t). The delay counter (+4) becomes 5. A chosen entry is stored in the halfword
 * +0xC2 and selects the entry-th offset of the halfword table at the window's text start (+0x44), or, without a text start, the entry-th text of the table D_8008CACC; that address becomes
 * the text start (+0x48) and the parse position, and the colour set (+0x3C), the colour (+0x3E) and the byte +0x72 are cleared. Returns 1. */
s32 Moji_cmd_B5_jump_2cond(MojiSlot *slot) {
    s32 first = func_8005DA1C(0);
    s32 second = func_8005DAEC(0);
    u8 entry;
    s32 text_base, text_pos;

    if ((first & 0xFF) == 0) {
        if ((second & 0xFF) == 0) {
            entry = PS1_P(u8, slot->w6C)[1];
        } else {
            entry = PS1_P(u8, slot->w6C)[2];
        }
    } else if ((second & 0xFF) == 0) {
        entry = PS1_P(u8, slot->w6C)[3];
    } else {
        entry = PS1_P(u8, slot->w6C)[4];
    }
    slot->cnt = 5;
    if (entry == 0xFF) {
        slot->w6C = slot->w6C + 5;
    } else {
        text_base = slot->w44;
        slot->sC2 = entry;
        if (text_base != 0) {
            text_pos = text_base + *PS1_P(u16, text_base + entry * 2);
        } else {
            text_pos = D_8008CACC[entry];
        }
        slot->w48 = text_pos;
        slot->w6C = text_pos;
        slot->color = 0;
        slot->colorSet = 0;
        slot->b72 = 0;
    }
    return 1;
}

extern u8 D_800987F8, D_80098850, D_80098830;

/* A MojiCmdFn: picks the entry D_80098830 = the answer D_800BE2F8[D_8009899C + the signed index b71] (plus 0x20 when D_80098850 is set); with flag 0x2000 it then calls func_8005382C with the byte after the
 * command and a text pointer (the slot's text table entry, or D_8008CACC's) or the entry number, and steps the draw position by 3. No result. */
void func_800563A8(MojiSlot *slot) {
    u32 text;

    if (D_80098850 == 0) {
        D_80098830 = D_800BE2F8[D_8009899C + slot->b71];
    } else {
        D_80098830 = D_800BE2F8[D_8009899C + slot->b71] + 0x20;
    }
    if (slot->flags & 0x2000) {
        text = slot->w44;
        if (text != 0) {
            func_8005382C(PS1_P(u8, slot->draw)[1], text, (PS1_P(u8, slot->draw)[2] + D_800BE2F8[D_8009899C + slot->b71]) & 0xFF);
        } else {
            func_8005382C(PS1_P(u8, slot->draw)[1], D_8008CACC[PS1_P(u8, slot->draw)[2] + D_800BE2F8[D_8009899C + slot->b71]], 0xFF);
        }
    }
    slot->draw += 3;
}

/* A MojiDrawFn of opcode 0xD6 (draw table slot 0x8008AE1C, (slot - 0x8008AAC4) / 4), a text-script command (3 bytes: the command, a slot, an entry): starts the text of the slot named by the byte at +1
 * (func_8005382C): when the slot's message data word (+0x44) is set, that data with the entry (the byte at +2 plus the byte +0x71, as a byte); else the text D_8008CACC[the byte at +2 plus +0x71 as a
 * signed byte] with no entry (0xFF). Steps the draw position by 3. The plain twin of Moji_draw_DE_list_text_request and Moji_draw_E3_scenario_text_request (no list entry added). */
void Moji_draw_D6_text_request(MojiSlot *slot) {
    u8 *cmd;
    u32 text;
    s32 entry;
    s32 num;

    text = slot->w44;
    if (text != 0) {
        cmd = PS1_P(u8, slot->draw);
        num = cmd[1]; /* PS1-layout */
        entry = cmd[2]; /* PS1-layout */
        entry += (u8)slot->b71; /* the byte read unsigned in this branch: without the cast 1 differing line (lb) */
        entry &= 0xFF;
        func_8005382C(num, text, entry);
    } else {
        /* one call per branch (cc1 merges the two), the draw word read again for each byte: a cached pointer takes other registers */
        func_8005382C(PS1_P(u8, slot->draw)[1], D_8008CACC[PS1_P(u8, slot->draw)[2] + slot->b71], 0xFF); /* PS1-layout */
    }
    slot->draw += 3;
}

/* A MojiDrawFn of opcode 0xDE (draw table slot 0x8008AE3C), a text-script command (3 bytes: the command, a slot, an index), the answer-list twin of Moji_draw_D6_text_request (START-CROSS path): starts the text of the slot named by the byte at +1 (func_8005382C) with the
 * index (the byte at +2) plus the answer D_800BE2F8[b71 + D_8009899C]: when the slot's message data word (+0x44) is set, that data with the sum as the entry (a byte); else the text D_8008CACC[the sum, the
 * answer as a signed byte] with no entry (0xFF). Steps the draw position by 3. */
void Moji_draw_DE_list_text_request(MojiSlot *slot) {
    u8 *cmd;
    u32 text;
    s32 entry;
    s32 num;

    text = slot->w44;
    if (text != 0) {
        cmd = PS1_P(u8, slot->draw);
        num = cmd[1];
        entry = cmd[2];
        entry = entry + D_800BE2F8[slot->b71 + D_8009899C];
        entry = entry & 0xFF; /* the entry is a byte: without the mask 3 differing lines, 184 -> 180 B */
        func_8005382C(num, text, entry);
    } else {
        /* one call per branch (cc1 merges the two): with one shared call the 0xFF load is scheduled ahead of the table load */
        cmd = PS1_P(u8, slot->draw);
        num = cmd[1];
        func_8005382C(num, D_8008CACC[cmd[2] + ((s8 *)D_800BE2F8)[slot->b71 + D_8009899C]], 0xFF); /* PS1-layout */
    }
    slot->draw += 3;
}

extern u8 D_800B5604[];
extern u32 D_8008CAC8[];

/* A MojiDrawFn of opcode 0xE3 (draw table slot 0x8008AE50, (slot - 0x8008AAC4) / 4), a text-script command (3 bytes: the command, a slot, an index), the scenario-list twin of Moji_draw_DE_list_text_request and of Moji_draw_E5_short_list_text_request: starts the text of the slot named by the byte at +1 (func_8005382C) with the index
 * (the byte at +2) plus the list entry D_800B5604[b71 + D_8009899C] (b71 signed): when the slot's message data word (+0x44) is set, that data with the sum less 1 as the entry (a byte); else the
 * text D_8008CAC8[the sum] with no entry (0xFF). Steps the draw position by 3. The call is made in each arm (one shared call after the if is the other spelling; the twins use this form). */
void Moji_draw_E3_scenario_text_request(MojiSlot *slot) {
    u8 *cmd;
    u32 text;
    s32 entry;
    s32 num;

    /* matching form: slot->draw and slot->b71 are read again in each branch (a cached local changes the asm) */
    text = slot->w44;
    if (text != 0) {
        cmd = PS1_P(u8, slot->draw);
        num = cmd[1]; /* PS1-layout */
        entry = cmd[2]; /* PS1-layout */
        entry = entry + D_800B5604[slot->b71 + D_8009899C];
        entry = entry - 1;
        entry = entry & 0xFF; /* the entry is a byte: the plain form drops the mask and the asm with it */
        func_8005382C(num, text, entry);
    } else {
        cmd = PS1_P(u8, slot->draw);
        num = cmd[1]; /* PS1-layout */
        func_8005382C(num, D_8008CAC8[cmd[2] + D_800B5604[slot->b71 + D_8009899C]], 0xFF); /* PS1-layout */
    }
    slot->draw += 3;
}

/* A MojiDrawFn of opcode 0xE5 (draw table slot 0x8008AE58, (slot - 0x8008AAC4) / 4), a text-script command (3 bytes: the command, a slot, an entry), the twin of Moji_draw_D6_text_request whose index is the entry of the 3-byte list D_800B5600 picked by the signed byte +0x71:
 * starts the text of the slot named by the byte at +1 (func_8005382C): when the slot's message data word (+0x44) is set, that data with the entry (the byte at +2 plus the list entry, less 1, as a byte);
 * else the text D_8008CAC8[the byte at +2 plus the list entry] with no entry (0xFF). Steps the draw position by 3. */
void Moji_draw_E5_short_list_text_request(MojiSlot *slot) {
    u8 *cmd;
    u32 text;
    s32 entry;
    s32 num;

    text = slot->w44;
    if (text != 0) {
        cmd = PS1_P(u8, slot->draw);
        num = cmd[1]; /* PS1-layout */
        entry = cmd[2]; /* PS1-layout */
        entry = entry + D_800B5600[slot->b71];
        entry = entry - 1;
        entry = entry & 0xFF; /* the entry is a byte: without the mask 3 differing lines, 172 -> 168 B */
        func_8005382C(num, text, entry);
    } else {
        /* one call per branch (cc1 merges the two), the draw word read again for each byte: a cached pointer or a shared call takes other registers */
        func_8005382C(PS1_P(u8, slot->draw)[1], D_8008CAC8[PS1_P(u8, slot->draw)[2] + D_800B5600[slot->b71]], 0xFF); /* PS1-layout */
    }
    slot->draw += 3;
}

/* A MojiCmdFn of the answer list: stores the byte D_800987F8 in the command's byte +5, picks the entry D_80098830 = the answer D_800BE2F8[D_8009899C + the signed index byte +0x72] (plus 0x20 when
 * D_80098850 is not 0), sets the slot's flags 0x402000, clears the halfword +0xBC, steps the index byte +0x72 and the parse position (+0x6C) by 3. Returns 1. */
s32 func_80056778(MojiSlot *slot) {
    u8 *script = PS1_P(u8, slot->w6C);

    script[5] = D_800987F8; /* PS1-layout: the command's parameter bytes (+1..+5) */
    if (D_80098850 == 0) {
        D_80098830 = D_800BE2F8[D_8009899C + (s8)slot->b72]; /* codegen: slot->b72 is read again below; caching it in a local gives 15 differing lines, 168 -> 160 B */
    } else {
        D_80098830 = D_800BE2F8[D_8009899C + (s8)slot->b72] + 0x20;
    }
    slot->flags |= 0x402000;
    slot->hBC = 0;
    slot->b72++;
    slot->w6C += 3;
    return 1;
}

extern s32 D_800989A8;
extern u8 D_80098A64;
extern u8 D_80098A65[]; /* lui addressing */

/* A MojiDrawFn: the choice cursor of a menu script, the sibling of Moji_draw_96_choice_cursor (the pad edge halfword +0xBA and the held word +0xB8 with the repeat counter +0xBC move the
 * cursor byte +0x71 by the targets in the script bytes at the draw position), for lists longer than the window: when D_800989A8 is 6 or more, a move of the up / down bits that leaves the cursor
 * where it was steps the offset D_8009899C down / up (cue 0x81) within D_800989A8 - 5, and the arrows are kept up to date with func_80063F28 and Screen_fx_start (0x20003 / 0x20004). The triangle
 * bit 0x1000 (cue 0x83, clears +0xB8 and +0xBA) chooses at once and then starts the text of the entry with func_8005382C (the window D_80098A64, the text at the slot's +0x44 with the entry
 * D_80098A65, else the D_8008CACC entry and 0xFF). Also sets D_80098830 = D_800BE2F8[D_8009899C + the index +0x73] (plus 0x20 with D_80098850), the script byte +5 and the draw byte +3
 * (0xED, then 0x60), and steps the draw position by 3. Form notes: `old = (s8)cur` (`old = cur` folds the cursor compares onto the unextended register: 20 differing lines); the tail's
 * goto is the shape of the two arrow tests. */
void func_80056820(MojiSlot *slot) {
    s16 old;
    s32 cur;
    u32 held;
    u32 edge;
    s32 chose;
    s32 last;

    PS1_P(u8, slot->draw)[3] = 0xED;
    cur = slot->b71;
    chose = 0;
    slot->shade = 0;
    if (cur == (s8)slot->b73) {
        if ((slot->flags & 0xC00000) == 0) {
            old = (s8)cur; /* the cast: without it 20 differing lines (the cursor compares fold onto the unextended register) */
            edge = slot->pad.h.hBA;
            if (!(edge & 0x4000)) {
                if (edge & 0x1000) {
                    chose = 1;
                    slot->pad.h.hB8 = 0;
                    slot->pad.h.hBA = 0;
                    func_8001A008(0x83, 1, 0);
                } else if (edge & 0x10) {
                    slot->b71 = PS1_P(u8, slot->draw)[2] >> 4;
                    slot->hBC = 0;
                    if ((u32)D_800989A8 >= 6 && old == slot->b71 && D_8009899C != 0) {
                        func_8001A008(0x81, 1, 0);
                        D_8009899C--;
                    }
                } else {
                    held = slot->pad.w;
                    if ((held & 0x100010) == 0x10) {
                        if (slot->hBC >= 13) {
                            slot->b71 = PS1_P(u8, slot->draw)[2] >> 4;
                            slot->hBC = 12;
                            if ((u32)D_800989A8 >= 6 && old == slot->b71 && D_8009899C != 0) {
                                func_8001A008(0x81, 1, 0);
                                D_8009899C--;
                            }
                        } else {
                            slot->hBC++;
                        }
                    } else if (edge & 0x40) {
                        slot->b71 = PS1_P(u8, slot->draw)[2] & 0xF;
                        slot->hBC = 0;
                        if ((u32)D_800989A8 >= 6 && old == slot->b71 && D_8009899C < (u32)(D_800989A8 - 5)) {
                            func_8001A008(0x81, 1, 0);
                            D_8009899C++;
                        }
                    } else if ((held & 0x400040) == 0x40) {
                        if (slot->hBC >= 13) {
                            slot->b71 = PS1_P(u8, slot->draw)[2] & 0xF;
                            slot->hBC = 12;
                            if ((u32)D_800989A8 >= 6 && old == slot->b71 && D_8009899C < (u32)(D_800989A8 - 5)) {
                                func_8001A008(0x81, 1, 0);
                                D_8009899C++;
                            }
                        } else {
                            slot->hBC++;
                        }
                    } else if (edge & 0x80) {
                        slot->b71 = PS1_P(u8, slot->draw)[1] >> 4;
                        slot->hBC = 0;
                    } else if ((held & 0x800080) == 0x80) {
                        if (slot->hBC >= 13) {
                            slot->b71 = PS1_P(u8, slot->draw)[1] >> 4;
                            slot->hBC = 12;
                        } else {
                            slot->hBC++;
                        }
                    } else if (edge & 0x20) {
                        slot->b71 = PS1_P(u8, slot->draw)[1] & 0xF;
                        slot->hBC = 0;
                    } else if ((held & 0x200020) == 0x20) {
                        if (slot->hBC >= 13) {
                            slot->b71 = PS1_P(u8, slot->draw)[1] & 0xF;
                            slot->hBC = 12;
                        } else {
                            slot->hBC++;
                        }
                    }
                }
            }
            slot->w74 = slot->draw + 3;
            slot->flags |= 0x800000;
            if (old != slot->b71) {
                func_8001A008(0x81, 1, 0);
            }
            if ((u32)D_800989A8 >= 6) {
                func_80063F28(0);
                func_80063F28(1);
                if (chose == 0) {
                    if (D_8009899C != 0) {
                        last = D_800989A8 - 5;
                        if (last != D_8009899C) {
                            Screen_fx_start(0, 0x20003);
                            Screen_fx_start(1, 0x20004);
                        } else if (last != 0) {
                            Screen_fx_start(0, 0x20003);
                        } else {
                            goto none_left;
                        }
                    } else {
none_left:
                        if (D_800989A8 - 5 != D_8009899C) {
                            Screen_fx_start(0, 0x20004);
                        }
                    }
                }
            }
        }
        if (slot->b71 == (s8)slot->b73) {
            slot->shade += 0x30;
            PS1_P(u8, slot->draw)[3] = 0x60;
        }
    }
    if (D_80098850 == 0) {
        D_80098830 = D_800BE2F8[D_8009899C + (s8)slot->b73];
    } else {
        D_80098830 = D_800BE2F8[D_8009899C + (s8)slot->b73] + 0x20;
    }
    PS1_P(u8, slot->draw)[5] = D_800987F8;
    slot->shade += 0x50;
    slot->b73++;
    slot->draw += 3;
    if (chose != 0) {
        if (slot->w44 != 0) {
            func_8005382C(D_80098A64, slot->w44, D_80098A65[0]);
        } else {
            func_8005382C(D_80098A64, D_8008CACC[D_80098A65[0]], 0xFF);
        }
    }
}

extern u8 Sce_flag[];
extern u16 D_80097F64[]; /* per list (D_80098850): the scene flag of the list's first "seen" bit; its "known" bits start 0x80 flags below */
extern u8 D_80097F68[];  /* per list: the number of entries */
extern u16 D_8008FD3C[]; /* per index: a price */

/* A MojiCmdFn (opcodes 0xB8, 0xBE): lists the entries of list D_80098850 into D_800BE2F8 (count D_800989A8) by their scene-flag
 * "seen"/"known" bits (both set when flag 0x2EE is set, else seen and not known), plus list 1's extra entries; then steps the parse
 * position by the count as Moji_cmd_B5_jump_2cond does. Returns 1.
 * FUNCTIONAL: test src/pc/functest/Moji_cmd_B8_answer_list_build.c. */
#ifdef NON_MATCHING
s32 Moji_cmd_B8_answer_list_build(MojiSlot *slot) {
    u32 first = D_80097F64[D_80098850];
    u32 seen;  /* PS1 addresses: a first flag below 0x80 puts the "known" bits before Sce_flag */
    u32 known;
    s16 h;
    u8 c;
    s32 i;
    s32 old;
    s32 cnt;
    u8 entry;
    s32 text_base, text_pos;
    s32 pos;

    D_800989A8 = 0;
    D_8009899C = D_800988F4;
    seen = PS1_A(Sce_flag) + (first >> 3);
    known = PS1_A(Sce_flag) + ((s32)(first - 0x80) >> 3);
    h = (s16)D_800B5260[0];
    if (h >= 0xA0) {
        D_8008FD3C[0x23] = D_8008FD3C[0x84];
    } else {
        /* PS1-layout: a gauge maximum far below 0xA0 indexes below the table (h = -32768: entry -1925) */
        D_8008FD3C[0x23] = *PS1_P(u16, PS1_A(D_8008FD3C) + (u32)(0x85 - (0xA0 - h) / 16) * 2);
    }
    c = D_800C1B8D[0];
    if (c >= 0x12) {
        D_8008FD3C[0x25] = D_8008FD3C[0x93];
    } else {
        D_8008FD3C[0x25] = D_8008FD3C[0x82 + c];
    }
    for (i = 0; i < D_80097F68[D_80098850]; i++) {
        if (Sce_flag_test(0x2EE) == 0) {
            if (((*PS1_P(u8, known + (i >> 3)) | ~*PS1_P(u8, seen + (i >> 3))) & (0x80 >> (i & 7))) != 0) { /* PS1-layout */
                if (D_80098850 != 1) {
                    continue;
                }
                if (i == 3) {
                    if ((s16)D_800B5260[0] == 0xA0) {
                        continue;
                    }
                } else if (i != 5 || D_800C1B8D[0] == 0 || D_800C1B8D[0] >= 0x63) {
                    continue;
                }
            }
        } else {
            if ((*PS1_P(u8, known + (i >> 3)) & *PS1_P(u8, seen + (i >> 3)) & (0x80 >> (i & 7))) == 0) { /* PS1-layout */
                continue;
            }
            if (D_80098850 == 1) {
                D_800BE2F8[D_800989A8] = i;
                old = D_800989A8;
                D_800989A8 = old + 1;
                if (i < 0x20 || (u32)(i - 0x24) < 0x14 || (u32)(i - 0x4C) < 5) {
                    D_800989A8 = old;
                }
                continue;
            }
        }
        D_800BE2F8[D_800989A8] = i;
        D_800989A8++;
    }
    cnt = D_800989A8;
    if (cnt != 0) {
        if ((u32)cnt < 5) {
            pos = slot->w6C;
            entry = PS1_P(u8, pos - cnt)[7];
            if (entry == 0xFF) {
                slot->w6C = pos + 7;
            } else {
                text_base = slot->w44;
                slot->sC2 = entry;
                if (text_base != 0) {
                    text_pos = text_base + *PS1_P(u16, text_base + entry * 2);
                } else {
                    text_pos = D_8008CACC[entry];
                }
                slot->w48 = text_pos;
                slot->w6C = text_pos;
                slot->color = 0;
                slot->colorSet = 0;
                slot->b72 = 0;
            }
        } else {
            slot->w6C += 7;
        }
    } else {
        pos = slot->w6C;
        entry = PS1_P(u8, pos)[2];
        if (entry == 0xFF) {
            slot->w6C = pos + 7;
        } else {
            text_base = slot->w44;
            slot->sC2 = entry;
            if (text_base != 0) {
                text_pos = text_base + *PS1_P(u16, text_base + entry * 2);
            } else {
                text_pos = D_8008CACC[entry];
            }
            slot->w48 = text_pos;
            slot->w6C = text_pos;
            slot->color = 0;
            slot->colorSet = 0;
            slot->b72 = 0;
        }
    }
    return 1;
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", Moji_cmd_B8_answer_list_build);
#endif

/* A MojiCmdFn, the conditional text request [cmd, choice, slot_no, entry]: when the choice byte of D_80098A58 (its low byte, the answer of a window) equals the byte after the command, starts the message
 * in slot_no (a signed byte) as Moji_cmd_99_text_request does: the window's text start and the entry byte, or without it the entry-th text of D_8008CACC and entry 0xFF. The parse position steps by 4. Returns 1. */
s32 func_800570B0(MojiSlot *slot) {
    u8 *script = PS1_P(u8, slot->w6C);
    u32 slot_no = script[2]; /* PS1-layout */
    u32 entry = script[3]; /* PS1-layout */
    u32 choice = script[1]; /* PS1-layout */
    u32 text;

    slot->w6C += 4;
    if (*(u8 *)&D_80098A58 == choice) { /* PS1-layout: the low byte of the word */
        text = slot->w44;
        if (text != 0) {
            func_8005382C((s8)slot_no, text, entry);
        } else {
            func_8005382C((s8)slot_no, D_8008CACC[entry], 0xFF);
        }
    }
    return 1;
}

/* MojiCmdFn of opcode 0xBA: copies the Zenny word (Game_work + 0x1C) into the slot's +0x40 and steps the parse position by 1.
 * The draw twin Moji_draw_BA_copy_game_word does the same copy, then writes the digits. */
s32 Moji_cmd_BA_copy_game_word(MojiSlot *slot) {
    slot->w40 = D_800C1B2C[0];
    slot->w6C++;
    return 1;
}

void Moji_write_number(s32 mode, u32 value, s32 dst);

/* A MojiDrawFn of opcode 0xBA, the draw twin of Moji_cmd_BA_copy_game_word: the text carries a six-digit number field after the opcode. It copies the Zenny word
 * (Game_work + 0x1C) into the window's +0x40, steps the draw position by 1 (past the opcode) and has Moji_write_number fill the field there with the digits of that word (mode 0:
 * leading zeros blank). The glyph drawing that follows reads the digits from the text, so the number shows as the amount. */
void Moji_draw_BA_copy_game_word(MojiSlot *slot) {
    slot->w40 = D_800C1B2C[0];
    slot->draw++;
    Moji_write_number(0, slot->w40, slot->draw);
}

/* A MojiCmdFn, the variable-conditional text request [cmd, variable, value, slot_no, entry]: when the game variable entry (byte at +1) of D_8008D0D4 equals the byte at +2, starts the message in slot_no
 * (a signed byte) as Moji_cmd_99_text_request does: the window's text start and the entry byte, or without it the entry-th text of D_8008CACC and entry 0xFF. The parse position steps by 5. Returns 1. */
s32 func_80057184(MojiSlot *slot) {
    u8 *script = PS1_P(u8, slot->w6C);
    u32 variable = script[1]; /* PS1-layout */
    u32 value = script[2]; /* PS1-layout */
    u32 slot_no = script[3]; /* PS1-layout */
    u32 entry = script[4]; /* PS1-layout */
    u32 text;

    slot->w6C += 5;
    if (*PS1_P(u8, D_8008D0D4[variable]) == value) {
        text = slot->w44;
        if (text != 0) {
            func_8005382C((s8)slot_no, text, entry);
        } else {
            func_8005382C((s8)slot_no, D_8008CACC[entry], 0xFF);
        }
    }
    return 1;
}

extern u8 D_80098930, D_80098B6C; /* in the $gp window */

/* A MojiDrawFn (a script op of two bytes): looks up the entry D_800BE2F8[D_8009899C + slot->b71] plus the operand byte as an index D_80098930 into the price table D_8008FD3C, and
 * (when the flag 0x2EE is clear) tries to pay that price with func_8004327C; D_80098B6C is 1 when it paid, else 0. Steps the script two bytes. */
s32 func_8005721C(MojiSlot *slot) {
    D_80098930 = D_800BE2F8[D_8009899C + slot->b71] + PS1_P(u8, slot->w6C)[1];
    if (Sce_flag_test(0x2EE) == 0 && func_8004327C(-D_8008FD3C[D_80098930]) != 0) {
        D_80098B6C = 1;
    } else {
        D_80098B6C = 0;
    }
    slot->w6C += 2;
    return 1;
}

/* A MojiCmdFn, the shop purchase for the item D_80098930: with the flag 0x2EE the price is paid back a quarter (Zenny added) and sound and func_80061320 follow; otherwise the price is taken and the item takes
 * effect: 0x23 raises the life gauge maximum by 0x10 and charges it, 0x24 sets the counts D_800C1B8C/8D to 3, 0x25 raises both by one; then sound 0x500 | item. Steps the parse position. Returns 1. */
s32 func_800572C8(MojiSlot *slot) {
    s32 max;
    s32 count;

    if (Sce_flag_test(0x2EE) != 0) {
        Game_zenny_add(D_8008FD3C[D_80098930] >> 2, 0, 0);
        func_8001DCD0(D_80098930 | 0x500);
        func_80061320();
    } else {
        Game_zenny_add(-D_8008FD3C[D_80098930], 0, 0);
        if (D_80098930 == 0x23) {
            max = D_800B5260[0] + 0x10;
            ((PL_WORK *)D_800B51B0)->fB0 = max; /* codegen: the store through the record is an absolute address as in the original; D_800B5260[0] here keeps the array's address in a register (5 differing lines) */
            D_800B521E[0] = max;
            Player_life_charge(1);
        } else if (D_80098930 == 0x24) {
            D_800C1B8C[0] = 3;
            D_800C1B8D[0] = 3;
        } else if (D_80098930 == 0x25) {
            count = D_800C1B8D[0] + 1;
            D_800C1B8D[0] = count;
            D_800C1B8C[0] = count;
        }
        func_8001DA8C(D_80098930 | 0x500);
    }
    slot->w6C++;
    return 1;
}

/* A MojiCmdFn, the jump: [cmd, ..., entry] (the entry byte is at +2; 0xFF = none). With the command byte 0xD5 the entry is chosen at random: [0xD5, n, entry 0 .. n - 1] (the
 * entry at +2 + rand() % n) and a missing entry steps the parse position (+0x6C) past the n + 2 bytes; else it steps by 3. A chosen entry is stored in the halfword +0xC2 and selects the
 * entry-th offset of the halfword table at the window's text start (+0x44), or, without a text start, the entry-th text of the table D_8008CACC; that address becomes the text start (+0x48)
 * and the parse position, and the colour set (+0x3C), the colour (+0x3E) and the byte +0x72 are cleared. Returns 1. */
s32 Moji_cmd_BF_jump(MojiSlot *slot) {
    u8 *script = PS1_P(u8, slot->w6C);
    u8 entry;
    s32 text_base, text_pos, parse_pos;

    if (script[0] == 0xD5) {
        s32 random_value = rand();

        script = PS1_P(u8, slot->w6C);
        entry = script[random_value % script[1] + 2];
    } else {
        entry = script[2];
    }
    if (entry == 0xFF) {
        parse_pos = slot->w6C;
        script = PS1_P(u8, parse_pos);
        if (script[0] == 0xD5) {
            slot->w6C = PS1_A(script + (script[1] + 2));
        } else {
            slot->w6C = parse_pos + 3;
        }
    } else {
        text_base = slot->w44;
        slot->sC2 = entry;
        if (text_base != 0) {
            text_pos = text_base + *PS1_P(u16, text_base + entry * 2);
        } else {
            text_pos = D_8008CACC[entry];
        }
        slot->w48 = text_pos;
        slot->w6C = text_pos;
        slot->color = 0;
        slot->colorSet = 0;
        slot->b72 = 0;
    }
    return 1;
}

/* Steps the draw position over one element of the message text: a 0xD5 element is its length byte (+1) plus 2 long, any other is 3 bytes. */
void func_8005753C(MojiSlot *slot) {
    u8 *p = PS1_P(u8, slot->draw);
    u8 *next;

    if (p[0] == 0xD5) { /* PS1-layout: the element's tag byte +0 */
        next = p + (p[1] + 2); /* PS1-layout: its length byte +1 */
    } else {
        next = p + 3; /* PS1-layout: the fixed size */
    }
    slot->draw = PS1_A(next);
}

extern u16 D_8008FD7C[]; /* the second price table (D_80098850 set) */

/* A MojiDrawFn: writes the price of the answer D_800BE2F8[D_8009899C + the signed index b73 - 1] into the number field at the draw position + 1, from the table D_8008FD3C (D_8008FD7C when D_80098850 is
 * set); with the flag 0x2EE the price is a quarter. Steps the draw position. The index may reach D_800BE2F7, the byte before the answer list, hence the signed byte. */
void func_80057574(MojiSlot *slot) {
    if (Sce_flag_test(0x2EE) != 0) {
        if (D_80098850 == 0) {
            Moji_write_number(0, D_8008FD3C[D_800BE2F8[D_8009899C + (s8)slot->b73 - 1]] >> 2, slot->draw + 1);
        } else {
            Moji_write_number(0, D_8008FD7C[D_800BE2F8[D_8009899C + (s8)slot->b73 - 1]] >> 2, slot->draw + 1);
        }
    } else if (D_80098850 == 0) {
        Moji_write_number(0, D_8008FD3C[D_800BE2F8[D_8009899C + (s8)slot->b73 - 1]], slot->draw + 1);
    } else {
        Moji_write_number(0, D_8008FD7C[D_800BE2F8[D_8009899C + (s8)slot->b73 - 1]], slot->draw + 1);
    }
    slot->draw++;
}

extern s32 D_8008CBA4[]; /* per D_80098830: the PS1 address of a text */

/* A MojiCmdFn: the parse-side twin of Moji_draw_C1_call: pushes the parse position + 1 on the slot's second stack (index hC0) and jumps the parse position to the entry of D_8008CBA4 that
 * D_80098830 selects. Returns 1. */
s32 func_800576C4(MojiSlot *slot) {
    slot->stack2[slot->hC0++] = slot->w6C + 1;
    slot->w6C = D_8008CBA4[D_80098830];
    return 1;
}

/* Pushes the draw position + 1 on the slot's stack (index hBE) and jumps the draw position to the entry of the table D_8008CBA4 that D_80098830 selects. */
void Moji_draw_C1_call(MojiSlot *slot) {
    slot->stack[slot->hBE++] = slot->draw + 1;
    slot->draw = D_8008CBA4[D_80098830];
}

/* A MojiCmdFn, the script jump by index with a choice, [cmd, a, b]: the script number is the byte a when the counts D_800C1B8C and D_800C1B8D are equal, else b; 0xFF means no jump (the parse
 * position steps by 3). Otherwise the number is kept in the slot's halfword +0xC2 and the parse position and the text start (+0x48) jump to that script of the slot's text (the halfword
 * offset table at +0x44, when set) or of the table D_8008CACC; the colour bytes +0x3C / +0x3E and +0x72 are cleared. Returns 1. */
s32 func_80057744(MojiSlot *slot) {
    u32 target;
    u32 text;
    u8 idx; /* codegen: a u8 (as a u32 the function is 176 B, 16 differing lines) */

    if (D_800C1B8D[0] == D_800C1B8C[0]) {
        idx = PS1_P(u8, slot->w6C)[1]; /* codegen: w6C is read again at each use (cached in a local: 168 B, 11 differing lines) */
    } else {
        idx = PS1_P(u8, slot->w6C)[2]; /* codegen: likewise */
    }
    if (idx == 0xFF) {
        slot->w6C += 3;
    } else {
        text = slot->w44;
        slot->sC2 = idx;
        if (text != 0) {
            target = text + *PS1_P(u16, text + idx * 2);
        } else {
            target = D_8008CACC[idx];
        }
        slot->w48 = target;
        slot->w6C = target;
        slot->color = 0;
        slot->colorSet = 0;
        slot->b72 = 0;
    }
    return 1;
}

extern u16 D_800C1B70[]; /* the fade level, a signed halfword (read as s16), declared u16 as in the other main files; extent unknown, [] keeps absolute addressing */

/* A MojiCmdFn, a three-way jump [cmd, a, b, c] on two tests of func_8004327C (the Zenny check): with the count difference D_800C1B8D - D_800C1B8C (times 10, negated) passing (result 0) the entry is
 * a; else c when the fade level D_800C1B70 is at least 0x80 and func_8004327C(-1) passes, else b. Entry 0xFF skips the command (4 bytes); any other entry is stored in the halfword +0xC2 and the
 * parse position jumps to that message text (the slot's table +0x44 or D_8008CACC), resetting the colours. Returns 1. */
s32 func_800577FC(MojiSlot *slot) {
    u8 entry; /* codegen: as a u32 or s32 local the byte mask goes (20 differing lines, 296 -> 288 B) */
    s32 text_base, text_pos;

    if (func_8004327C(-((D_800C1B8D[0] - D_800C1B8C[0]) * 10)) == 0) {
        entry = PS1_P(u8, slot->w6C)[1]; /* PS1-layout: the command's parameter bytes (+1..+3) */
    } else if ((s16)D_800C1B70[0] >= 0x80 && func_8004327C(-1) == 0) {
        entry = PS1_P(u8, slot->w6C)[3];
    } else {
        entry = PS1_P(u8, slot->w6C)[2];
    }
    if (entry == 0xFF) {
        slot->w6C = slot->w6C + 4;
    } else {
        text_base = slot->w44;
        slot->sC2 = entry;
        if (text_base != 0) {
            text_pos = text_base + *PS1_P(u16, text_base + entry * 2);
        } else {
            text_pos = D_8008CACC[entry];
        }
        slot->w48 = text_pos;
        slot->w6C = text_pos;
        slot->color = 0;
        slot->colorSet = 0;
        slot->b72 = 0;
    }
    return 1;
}

/* A MojiDrawFn (a script op of two bytes): takes Zenny away: with operand byte 0 the difference of the counts D_800C1B8D and D_800C1B8C times 10, else D_800C1B2C; then D_800C1B8C is set to
 * D_800C1B8D. Steps the script two bytes. */
s32 func_80057924(MojiSlot *slot) {
    u32 count;

    if (PS1_P(u8, slot->w6C)[1] == 0) {
        Game_zenny_add(-((D_800C1B8D[0] - D_800C1B8C[0]) * 10), 0, 0);
        count = D_800C1B8D[0];
    } else {
        Game_zenny_add(-D_800C1B2C[0], 0, 0);
        count = D_800C1B8D[0];
    }
    D_800C1B8C[0] = count;
    slot->w6C += 2;
    return 1;
}

/* A MojiDrawFn: steps the draw position past the opcode and fills the number field there, in mode 1 (the glyph of 0 follows the digits: the Zenny count is in tens), with the difference
 * of the counts D_800C1B8D and D_800C1B8C times 10. No result. */
void func_800579D8(MojiSlot *slot) {
    Moji_write_number(1, (D_800C1B8D[0] - D_800C1B8C[0]) * 10, ++slot->draw); /* codegen: the step and the argument in one expression; a statement before the call loads the position first (12 lines, 80 B) */
}

/* Moji_cmd_call_selected (proposed). Pushes the next message selector onto the slot stack and sets its flag.
 * Reloads the selected table entry after the flag helper returns. */
#ifdef NON_MATCHING
/* FUNCTIONAL: saves the parse position and switches to the script selected by
 * D_80098830 after setting its scene flag. Test: src/pc/functest/func_80057A24.c. */
s32 func_80057A24(MojiSlot *slot) {
    u16 depth = slot->hC0++;
    /* PS1-layout: the unchecked depth addresses words from +0x4C, including beyond stack2. */
    *PS1_P(s32, PS1_A(slot) + 0x4C + (u32)depth * 4) = (s32)((u32)slot->w6C + 1);
    func_8001DA8C(D_80098830 | 0x500);
    slot->w6C = D_8008CBA4[D_80098830];
    return 1;
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_80057A24);
#endif

/* Pushes the draw position + 1 on the slot's stack (index hBE) and jumps the draw position to the entry of the table D_8008CBA4 that D_80098830 selects. */
void Moji_draw_C7_call(MojiSlot *slot) {
    slot->stack[slot->hBE++] = slot->draw + 1;
    slot->draw = D_8008CBA4[D_80098830];
}

/* A MojiCmdFn, the call by index: [cmd, n]. Pushes the parse position + 2 on the slot's second stack (index hC0) and jumps the parse position to the entry n of the table D_8008CBA4.
 * Returns 1. */
s32 Moji_cmd_D0_call(MojiSlot *slot) {
    slot->stack2[slot->hC0++] = slot->w6C + 2;
    slot->w6C = D_8008CBA4[PS1_P(u8, slot->w6C)[1]];
    return 1;
}

/* A MojiDrawFn, the draw-side twin of Moji_cmd_D0_call: pushes the draw position + 2 on the slot's stack (index hBE) and jumps the draw position to the entry n of the table
 * D_8008CBA4, n being the byte after the command. */
void Moji_draw_D0_call(MojiSlot *slot) {
    slot->stack[slot->hBE++] = slot->draw + 2;
    slot->draw = D_8008CBA4[PS1_P(u8, slot->draw)[1]];
}

extern s32 D_80098AF4;

/* A MojiCmdFn (the command table D_8008A91C holds it at the opcode 0xC8: (0x8008AC3C - 0x8008A91C) / 4): adds the word D_80098AF4 (the price the SUPPORT screen's weapon steps hand to func_8005C224) to the
 * Zenny through Game_zenny_add (mode and selector 0), steps the parse position by 1 and returns 1. */
s32 Moji_cmd_C8_add_price_zenny(MojiSlot *slot) {
    Game_zenny_add(D_80098AF4, 0, 0);
    slot->w6C++;
    return 1;
}

/* A MojiCmdFn (opcode 0xD2: (0x8008AC64 - 0x8008A91C) / 4), the opposite of Moji_cmd_C8_add_price_zenny: takes the word D_80098AF4 off the Zenny (Game_zenny_add with the negated word), steps the parse position by 1 and returns 1. */
s32 Moji_cmd_D2_pay_price_zenny(MojiSlot *slot) {
    Game_zenny_add(-D_80098AF4, 0, 0);
    slot->w6C++;
    return 1;
}

/* A MojiDrawFn (the draw table D_8008AAC4 holds it at the opcodes 0xC8, 0xD2 and 0xD3: (0x8008ADE4 - 0x8008AAC4) / 4 = 0xC8): the text carries a six-digit number field after the opcode, as for
 * Moji_draw_BA_copy_game_word, and this one fills it with the word D_80098AF4 (the price the SUPPORT screen's weapon steps hand to func_8005C224) in mode 1 (the glyph of 0 follows the six digits: the word 340 shows as 3400, the Zenny count being in tens). The draw position steps by 1
 * (past the opcode) first; no result. */
void Moji_draw_price_number(MojiSlot *slot) {
    slot->draw++;
    Moji_write_number(1, D_80098AF4, slot->draw);
}

extern u8 D_800BE3DB[];

/* A MojiCmdFn (opcode 0xCA, index 0x46 of the command table): the jump by the number of set flags of the byte D_800BE3DB (the scene flags 0x318..0x31F, bit 0x80 first: the SUPPORT screen's Support Car
 * destinations). It writes the numbers of the set flags into the list D_800BE2F8 followed by 8 (the list of the cursor menu, whose answer D_800BE2F8[b71] the menu command reads), then takes the entry byte at
 * the parse position + the count (index 0 is the opcode itself when no flag is set; the command is 9 bytes long): 0xFF steps past the 9 bytes, else the entry-th text (through the text start +0x44 or the
 * table D_8008CACC, as Moji_cmd_B5_jump_2cond does) becomes the new text start and parse position, the colour and its set and the byte at +0x72 are cleared and the entry is kept in +0xC2. Returns 1.
 * Name source: behaviour (docs/naming.md, m7-card-t9u). */
s32 Moji_cmd_CA_flag_count_jump(MojiSlot *slot) {
    u8 *flags = D_800BE3DB;
    u32 count = 0;
    u32 i = 0;
    s32 mask = 0x80;
    u8 *list = D_800BE2F8;
    u8 *pos;
    u8 entry;
    s32 text_base, text_pos;

    for (; i < 8; i++) {
        if (*flags & (mask >> i)) {
            *list++ = i;
            count++;
        }
    }
    D_800BE2F8[count] = 8;
    pos = PS1_P(u8, slot->w6C);
    entry = pos[count];
    if (entry == 0xFF) {
        slot->w6C = slot->w6C + 9;
    } else {
        slot->sC2 = entry;
        text_base = slot->w44;
        if (text_base != 0) {
            text_pos = text_base + *PS1_P(u16, text_base + entry * 2);
        } else {
            text_pos = D_8008CACC[entry];
        }
        slot->w48 = text_pos;
        slot->w6C = text_pos;
        slot->color = 0;
        slot->colorSet = 0;
        slot->b72 = 0;
    }
    return 1;
}

extern u32 D_8008CE10[]; /* per answer: the PS1 address of a text */

/* A MojiCmdFn, the call by the cursor menu's answer: [cmd, n]. Like Moji_cmd_D0_call it pushes the parse position + 2 on the slot's second stack (index hC0), but the entry of the table D_8008CE10 it
 * jumps to is the one the answer D_800BE2F8[n] (a number of the list of the cursor menu) picks. Returns 1. */
s32 Moji_cmd_C9_call_by_answer(MojiSlot *slot) {
    slot->stack2[slot->hC0++] = slot->w6C + 2;
    slot->w6C = D_8008CE10[D_800BE2F8[PS1_P(u8, slot->w6C)[1]]];
    return 1;
}

/* A MojiDrawFn, the draw-side twin of Moji_cmd_C9_call_by_answer: pushes the draw position + 2 on the slot's stack (index hBE) and jumps the draw position to the entry of the table D_8008CE10
 * that the answer D_800BE2F8[n] picks, n being the byte after the command. */
void Moji_draw_C9_call_by_answer(MojiSlot *slot) {
    slot->stack[slot->hBE++] = slot->draw + 2;
    slot->draw = D_8008CE10[D_800BE2F8[PS1_P(u8, slot->draw)[1]]];
}

/* A MojiCmdFn (opcode 0xCB, index 0x47 of the command table, the entry after Moji_cmd_CA_flag_count_jump; a one-byte command): turns the choice number in the low byte of the window flags
 * D_80098A58 (the answer of the cursor menu) into the number the list D_800BE2F8 holds at that index (the list Moji_cmd_CA_flag_count_jump builds from the set flags), keeping the upper bits, and
 * steps the parse position over the opcode. Returns 1. Name source: behaviour + table position (docs/naming.md, m7-decomp62). */
s32 Moji_cmd_CB_answer_via_list(MojiSlot *slot) {
    s32 flags = D_80098A58;
    s32 high = flags & ~0xFF;
    s32 mapped;

    D_80098A58 = high;
    mapped = D_800BE2F8[flags & 0xFF];
    slot->w6C = slot->w6C + 1;
    D_80098A58 = high | mapped;
    return 1;
}

extern u8 D_800989D4;

/* The 16-byte records of D_800C1B94 (Rec16, rec16.h) with their halfwords from +4 as an array: the view func_80057DF4 reads them through. */
typedef struct {
    u32 a;
    u16 h[6];
} Rec16Halves;
PS1_LAYOUT(Rec16Halves, 0x10);

/* A MojiCmdFn: copies three halfwords (the low bytes are kept) of the record D_800C1B94[D_800989D4], from +4, to the three bytes after the command, and steps the parse position by 1. Returns 1. */
s32 func_80057DF4(MojiSlot *slot) {
    Rec16Halves *rows;
    u32 i;

    for (i = 0; i < 3; i++) {
        rows = (Rec16Halves *)D_800C1B94; /* codegen: the base pointer is set inside the loop (found by the permuter); without it the +4 folds into the symbol (3 differing lines) */
        PS1_P(u8, slot->w6C)[i + 1] = rows[D_800989D4].h[i];
    }
    slot->w6C += 1;
    return 1;
}

extern s32 D_800989E0;
extern s32 D_800989EC[]; /* extent unknown; incomplete array preserves absolute addressing */
extern u8 D_80097FF4[], D_80097FF5[], D_80097FF6[], D_80097FF7[], D_80097FF8[], D_80097FF9[], D_80097FFA[], D_80097FFB[]; /* eight bytes, copied to the text by the kind 4 of func_80057E50 ([]: lui addressing) */
void Timer_write_glyphs(u32 value, u8 *out);
void func_8005C0E4(u32 value, u8 *out);

/* A MojiDrawFn: the text command at the draw position (+0x14 of the slot) is a selector byte (+1) and a number-to-glyphs template: case 0 and 1 write a number through Timer_write_glyphs (D_800989E0, or the
 * first word of the record D_800C1B94[byte +2]) to the bytes after the three of the command, cases 2 and 3 write one through func_8005C0E4 (the record's word or D_800989EC) to +8 and fill +3..+7
 * with 0xC6, case 4 copies the eight bytes at D_80097FF4 to +3..+10. It steps the draw position by 3. */
void func_80057E50(MojiSlot *slot) {
    u8 *text = PS1_P(u8, slot->draw);
    /* PS1-layout: the command bytes: +1 the kind, +2 the record index */
    s32 kind = text[1];
    u32 value;

    if (kind == 0) {
        /* PS1-layout: the template starts at +3 */
        Timer_write_glyphs(D_800989E0, text + 3);
    } else if (kind == 1) {
        /* PS1-layout: as kind 0, the record index at +2 */
        Timer_write_glyphs(D_800C1B94[text[2]].a, text + 3);
    } else if (kind == 2) {
        /* PS1-layout: the record index at +2 */
        value = D_800C1B94[text[2]].a;
        goto fill;
    } else if (kind == 3) {
        value = D_800989EC[0];
fill:
        /* PS1-layout: the template at +8, the five filler bytes +3..+7 */
        func_8005C0E4(value, text + 8);
        PS1_P(u8, slot->draw)[3] = 0xC6;
        PS1_P(u8, slot->draw)[4] = 0xC6;
        PS1_P(u8, slot->draw)[5] = 0xC6;
        PS1_P(u8, slot->draw)[6] = 0xC6;
        PS1_P(u8, slot->draw)[7] = 0xC6;
    } else if (kind == 4) {
        /* PS1-layout: the eight copied bytes +3..+10 */
        text[3] = D_80097FF4[0];
        PS1_P(u8, slot->draw)[4] = D_80097FF5[0];
        PS1_P(u8, slot->draw)[5] = D_80097FF6[0];
        PS1_P(u8, slot->draw)[6] = D_80097FF7[0];
        PS1_P(u8, slot->draw)[7] = D_80097FF8[0];
        PS1_P(u8, slot->draw)[8] = D_80097FF9[0];
        PS1_P(u8, slot->draw)[9] = D_80097FFA[0];
        PS1_P(u8, slot->draw)[10] = D_80097FFB[0];
    }
    slot->draw += 3;
}

#ifdef NON_MATCHING
extern u8 D_8008D0AC[]; /* the 37 characters of the name entry ([]: lui addressing) */
extern u8 D_800986E0;   /* the blinking colour of the current character (0x60..0x90) */
extern u8 D_800986E4;   /* its step (+2 or -2) */

/* A MojiCmdFn (opcode 0xCE): the name entry. Byte +1 of the command is the name length; the characters are byte +2 of the 3-byte cells
 * before the parse position, cycled through D_8008D0AC by the pad while the current one blinks (D_800986E0). Returns 0 while editing,
 * 1 once the name is committed to the halfwords from +4 of the record D_800C1B94[D_800989D4].
 * FUNCTIONAL: test src/pc/functest/Moji_cmd_CE_name_entry.c. m7-mainfm2: 41 differing lines, 1,308/1,316 B, score 833 (was 47, 1,473): register choice
 * all through (docs/hard-m7-mainfm2.md). */
s32 Moji_cmd_CE_name_entry(MojiSlot *slot) {
    u32 buttons;
    u16 i;
    s32 ret;
    u8 cur;

#define NAME_CELL(k) PS1_P(u8, slot->w6C - ((s8)slot->b72 - (k)) * 3)
    ret = 0;
    if (!(slot->flags & 0x1000000)) {
        u8 len;

        slot->flags |= 0x1000000;
        slot->hBC = 0;
        slot->h86 = 0;
        len = PS1_P(u8, slot->w6C)[1];
        slot->b73 = 0;
        slot->b71 = 0;
        slot->b72 = len;
        D_800986E0 = 0x60;
        D_800986E4 = 2;
        for (i = 0; i < (s8)slot->b72; i++)
            NAME_CELL(i)[2] = D_8008D0AC[0];
    }
    cur = slot->b71;
    buttons = slot->pad.w; /* the pad word (MojiSlot +0xB8/+0xBA union, user ruling 2026-11-18 (d)) */
    slot->flags |= 0x10000000;
    if (buttons & 0x40200000) {
        slot->b71 = cur + 1;
        if ((s8)slot->b71 >= (s8)slot->b72) {
            u32 rec;

            slot->flags &= 0xFEFFFFFF;
            rec = PS1_A(D_800C1B94) + D_800989D4 * 16 + 4;
            for (i = 0; i < (s8)slot->b72; i++)
                *PS1_P(u16, rec + i * 2) = NAME_CELL(i)[2]; /* PS1-layout: a name of 7+ runs on into the next records */
            ret = 1;
        } else {
            cur = NAME_CELL((s8)slot->b71)[2];
            for (i = 0; i < 0x25 && D_8008D0AC[i] != cur; i++)
                ;
            slot->h86 = i;
        }
        func_8001A008(0x82, 1, 0);
    } else if (buttons & 0x10800000) {
        if (cur != 0)
            slot->b71 = cur - 1;
        func_8001A008(0x83, 1, 0);
        cur = NAME_CELL((s8)slot->b71)[2];
        for (i = 0; i < 0x25 && D_8008D0AC[i] != cur; i++)
            ;
        slot->h86 = i;
    } else if (slot->pad.h.hBA & 0x10) {
        slot->hBC = 0;
        slot->h86++;
        func_8001A008(0x81, 1, 0);
    } else if ((buttons & 0x100010) == 0x10) {
        if (slot->hBC >= 0xD) {
            slot->hBC = 0xC;
            slot->h86++;
            func_8001A008(0x81, 1, 0);
        } else {
            slot->hBC++;
        }
    } else if (slot->pad.h.hBA & 0x40) {
        slot->hBC = 0;
        slot->h86--;
        func_8001A008(0x81, 1, 0);
    } else if ((buttons & 0x400040) == 0x40) {
        if (slot->hBC >= 0xD) {
            slot->hBC = 0xC;
            slot->h86--;
            func_8001A008(0x81, 1, 0);
        } else {
            slot->hBC++;
        }
    }
    if (slot->h86 >= 0x25)
        slot->h86 = 0;
    if (slot->h86 < 0)
        slot->h86 = 0x24;
    if ((u16)ret == 0) {
        u8 step;

        for (i = 0; i < (s8)slot->b72; i++)
            NAME_CELL(i)[1] = 0x50;
        NAME_CELL((s8)slot->b71)[2] = D_8008D0AC[slot->h86];
        NAME_CELL((s8)slot->b71)[1] = D_800986E0;
        step = D_800986E4;
        D_800986E0 += step;
        if (D_800986E0 == 0x90 || D_800986E0 == 0x60)
            D_800986E4 = -step;
    } else {
        for (i = 0; i < (s8)slot->b72; i++)
            NAME_CELL(i)[1] = 0x80;
        slot->w6C += 2;
    }
#undef NAME_CELL
    slot->flags |= 0x800000;
    return ret;
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", Moji_cmd_CE_name_entry);
#endif

extern u16 D_8008D8EC[];
extern u8 D_8008D029[];
extern u8 D_800B56A4[];
extern u8 D_800B56AC[];
extern u8 D_80097FDC[];
extern u8 D_80097FE2[];
extern u8 D_80097FE4[];
extern u8 D_80097FEC[];

/* A MojiCmdFn (opcode 0xD1, entry 8 after Moji_cmd_C9_call_by_answer in the command table): [cmd, entry], then 8 bytes that this command overwrites. It rewrites the 8 bytes that follow the command in the
 * message script with one of three 8-byte templates, then steps the parse position past the two command bytes (so the next command reads the patched bytes). Which template depends on the byte D_800989D4
 * (the bank, 0 or not) and on the entry byte: the rows of D_8008D8EC (4 halfwords per entry, 5 entries per bank) and the byte picked from D_800B56A4 (bank 0) or D_800B56AC + 8 * bank (the SUPPORT screen's
 * weapon rows) say whether the slot holds anything: row[0] == 0 gives the template at D_80097FEC, a zero halfword at row[picked byte] the one at D_80097FE4, otherwise the one at D_80097FDC, whose seventh byte (D_80097FE2) is first
 * set from D_8008D029[picked byte]. Returns 1. What the three templates say as text was not read, so the opcode name stays unknown (`func_` kept; naming rows in docs/naming.md). */
s32 func_8005851C(MojiSlot *slot) {
    u8 bank = D_800989D4;
    u8 entry = PS1_P(u8, slot->w6C)[1];
    u32 row = PS1_A(D_8008D8EC) + bank * 40 + entry * 8; /* PS1-layout: the row of the table, 4 halfwords per entry, 5 entries per bank; an address, since the picked byte below is a signed displacement */
    s8 *pick;
    u8 *src;
    s32 i;

    if (bank != 0) {
        pick = (s8 *)(D_800B56AC + bank * 8 + entry); /* PS1-layout: 8 bytes per bank */
    } else {
        pick = (s8 *)(D_800B56A4 + entry);
    }
    if (*PS1_P(u16, row) == 0) {
        src = D_80097FEC;
    } else if (*PS1_P(u16, row + (u32)(s32)*pick * 2) == 0) {
        src = D_80097FE4;
    } else {
        src = D_80097FDC;
        D_80097FE2[0] = *PS1_P(u8, PS1_A(D_8008D029) + (u32)(s32)*pick);
    }
    for (i = 0; i < 8; i++) {
        PS1_P(u8, slot->w6C)[2 + i] = src[i];
    }
    slot->w6C += 2;
    return 1;
}

/* Message-window command (a MojiCmdFn; the sibling of func_8005851C, next to it in the command table): a three-way call of the
 * SUPPORT screen's weapon rows. The command is five bytes: its code, the entry, and three script labels (bytes 2, 3, 4). It pushes the
 * script position + 5 on the slot's second stack (the return address), looks the entry up in the weapon table D_8008D8EC (row of
 * bank D_800989D4, 40 bytes, entries of 8) and picks the label: 2 if the row's first halfword is zero, else 3 if the halfword
 * the chosen weapon byte (D_800B56AC + bank * 8 + entry, or D_800B56A4 + entry for bank 0) names is zero, else 4. Labels 2 and 3 clear
 * bit 0x20000 of D_80098A58, label 4 sets it. It stores the label in the halfword +0xC2, jumps to it (the table at +0x44) and
 * returns 1. What the rows hold in the game's terms was not read, so no name. Locals: bank, entry, row, pick, next. */
s32 func_8005861C(MojiSlot *slot) {
    u8 bank;
    u8 entry;
    u32 row;
    s8 *pick;
    u8 next;

    slot->stack2[slot->hC0++] = slot->w6C + 5;
    bank = D_800989D4;
    entry = PS1_P(u8, slot->w6C)[1];
    row = PS1_A(D_8008D8EC) + bank * 40 + entry * 8; /* PS1-layout: as func_8005851C */
    if (bank != 0) {
        pick = (s8 *)(D_800B56AC + bank * 8 + entry); /* PS1-layout */
    } else {
        pick = (s8 *)(D_800B56A4 + entry);
    }
    if (*PS1_P(u16, row) == 0) {
        next = PS1_P(u8, slot->w6C)[2];
        D_80098A58 &= 0xFFFDFFFF;
    } else if (*PS1_P(u16, row + (u32)(s32)*pick * 2) == 0) {
        next = PS1_P(u8, slot->w6C)[3];
        D_80098A58 &= 0xFFFDFFFF;
    } else {
        next = PS1_P(u8, slot->w6C)[4];
        D_80098A58 |= 0x20000;
    }
    slot->sC2 = next;
    slot->w6C = slot->w44 + *PS1_P(u16, slot->w44 + next * 2);
    return 1;
}

/* Entry 195 of the message command table D_8008AB08 (the table that holds func_8005861C at entry 89 and Moji_draw_C1_call at 176): pushes the draw position + 5 on the slot's stack (index hBE)
 * and jumps the draw position by the label in the halfword +0xC2 (the table at +0x44), which func_8005861C stores. What the command is called in the game's terms is not known. */
void func_80058740(MojiSlot *slot) {
    slot->stack[slot->hBE++] = slot->draw + 5;
    slot->draw = slot->w44 + *PS1_P(u16, slot->w44 + slot->sC2 * 2);
}

extern u32 D_80098B30; /* the pad word (declared the same in game_8005ECE0.c); bit 17 + the window number is cleared by the message commands func_80058788 and func_80058EA0 */

/* A message command (a MojiCmdFn), func_80058EA0 without the byte store: sets the flags 0x400800, steps b72 and the parse position by 5 and clears the window's bit (0x20000 << window number) of the pad
 * word D_80098B30. Which command this is: not identified. */
/* MATCHING (m7-swfix21; was FUNCTIONAL, 12 differing lines): b72 stepped with `++` (cc1 then loads b72, flags and w6C before the first store, as the original;
 * `+= 1` does not). Native test src/pc/functest/func_80058788.c (kept). */
s32 func_80058788(MojiSlot *slot) {
    slot->flags |= 0x400800;
    slot->hBC = 0;
    slot->b72++;
    slot->w6C += 5;
    D_80098B30 &= ~(0x20000u << (slot - Moji_work));
    return 1;
}

/* A MojiDrawFn of opcode 0xD7 (the slot 0x8008AE20 of the draw table D_8008AAC4: (0x8008AE20 - 0x8008AAC4) / 4): the choice cursor of a menu script with five-byte records, the sibling of Moji_draw_96_choice_cursor. The bytes at +1..+4 of the record at the draw position (+0x14) hold the cursor
 * targets for the pad bits 0x10, 0x40, 0x80 and 0x20 (a byte each, no nibbles); the pad edge halfword (+0xBA) moves the cursor byte (+0x71) at once and the held word (+0xB8, with the edge
 * half in its upper 16 bits) repeats it after 13 passes (the counter +0xBC), unless the first window's flag bit 31 is set. When the cursor belongs to this record the window's bit
 * (0x20000 << its number) of the pad word D_80098B30 is cleared first, then the draw byte +5 is written (0xED, 0x60 when D_80098A58 bit 17 is clear), flag bit 0x800000 is set and,
 * when the cursor moved, the sound 0x81 plays and the window's bit is set again. Ends with the draw position stepping by 5. */
void Moji_draw_D7_choice_cursor(MojiSlot *slot) {
    s16 old;
    u32 held;
    u32 edge;

    /* `slot->draw` is read 12 times: cached in a local it gives 52 differing lines (756 -> 672 B) (formlint) */
    PS1_P(u8, slot->draw)[5] = 0xED;
    slot->shade = 0;
    if (slot->b71 == (s8)slot->b73 && (slot->flags & 0xC00000) == 0) {
        D_80098B30 &= ~(0x20000u << (slot - Moji_work));
        old = slot->b71;
        if ((s32)Moji_work->flags >= 0) {
            edge = slot->pad.h.hBA;
            if (!(edge & 0x4000)) {
                if (edge & 0x10) {
                    slot->b71 = PS1_P(u8, slot->draw)[1];
                    slot->hBC = 0;
                } else {
                    held = slot->pad.w;
                    if ((held & 0x100010) == 0x10) {
                        if (slot->hBC >= 13) {
                            slot->b71 = PS1_P(u8, slot->draw)[1];
                            slot->hBC = 12;
                        } else {
                            slot->hBC++;
                        }
                    } else if (edge & 0x40) {
                        slot->b71 = PS1_P(u8, slot->draw)[2];
                        slot->hBC = 0;
                    } else if ((held & 0x400040) == 0x40) {
                        if (slot->hBC >= 13) {
                            slot->b71 = PS1_P(u8, slot->draw)[2];
                            slot->hBC = 12;
                        } else {
                            slot->hBC++;
                        }
                    } else if (edge & 0x80) {
                        slot->b71 = PS1_P(u8, slot->draw)[3];
                        slot->hBC = 0;
                    } else if ((held & 0x800080) == 0x80) {
                        if (slot->hBC >= 13) {
                            slot->b71 = PS1_P(u8, slot->draw)[3];
                            slot->hBC = 12;
                        } else {
                            slot->hBC++;
                        }
                    } else if (edge & 0x20) {
                        slot->b71 = PS1_P(u8, slot->draw)[4];
                        slot->hBC = 0;
                    } else if ((held & 0x200020) == 0x20) {
                        if (slot->hBC >= 13) {
                            slot->b71 = PS1_P(u8, slot->draw)[4];
                            slot->hBC = 12;
                        } else {
                            slot->hBC++;
                        }
                    }
                }
            }
        }
        if (!(D_80098A58 & 0x20000)) {
            PS1_P(u8, slot->draw)[5] = 0x60;
        } else {
            PS1_P(u8, slot->draw)[5] = 0xED;
        }
        slot->shade += 0x30;
        slot->w74 = slot->draw + 5;
        slot->flags |= 0x800000;
        if (old != slot->b71) {
            func_8001A008(0x81, 1, 0);
            D_80098B30 |= 0x20000u << (slot - Moji_work);
        }
    }
    slot->shade += 0x50;
    slot->b73++;
    slot->draw += 5;
}

/* A MojiCmdFn (the choice with an answer): the first call sets flag 0x01000000 (clearing 0x8000) and loads the delay counter with 5; every call
 * clears flag 0x400000 and copies "a window is waiting for the answer" (D_80098A58 bit 27) to bit 17. Once the counter has run out, the slot's
 * buttons (hBA) decide: 0x4000 stores the byte at +0x71 in the answer field of D_80098A58 (low byte) with bit 30 set, 0x1000 the byte at +0x72 less
 * one with bit 29 set. Marks the slot (+0x78 = 0x80) and returns 0. */
s32 Moji_cmd_D9_choice_answer(MojiSlot *slot) {
    u32 buttons;

    if (!(slot->flags & 0x1000000)) {
        slot->flags = (slot->flags | 0x1000000) & 0xFFFF7FFF;
        slot->cnt = 5;
    }
    slot->flags &= 0xFFBFFFFF;
    if (D_80098A58 & 0x8000000) {
        D_80098A58 |= 0x20000;
    } else {
        D_80098A58 &= 0xFFFDFFFF;
    }
    if (slot->cnt <= 0) {
        buttons = slot->pad.h.hBA;
        if (buttons & 0x4000) {
            D_80098A58 &= ~0xFF;
            D_80098A58 |= 0x40000000 | (u8)slot->b71;
        } else if (buttons & 0x1000) {
            D_80098A58 &= ~0xFF;
            D_80098A58 |= 0x20000000 | (((s8)slot->b72 - 1) & 0xFF);
        }
    } else {
        slot->cnt--;
    }
    slot->shade = 0x80;
    return 0;
}

/* A MojiCmdFn: takes the layer from the byte after the command and steps the parse position by 2. */
s32 Moji_cmd_D8_layer(MojiSlot *slot) {
    slot->layer = PS1_P(u8, slot->w6C)[1];
    slot->w6C += 2;
    return 1;
}

extern u32 D_8008BAA4[]; /* per flag number: the PS1 address of a text */
extern u32 D_8008CE58[]; /* [0]: the text taken when the flag is not set (unsized: the original reaches it with lui/lw, not $gp) */

/* A MojiCmdFn of opcode 0xDA (index 0xDA of the command table D_8008A91C): [cmd, flag low, flag high, ...]. Pushes the parse position + 3 on the slot's second stack (index hC0) and jumps: when the scene flag the two bytes name is set (Sce_flag_test) to the
 * entry of the table D_8008BAA4 that the flag number picks, else to the text D_8008CE58. Returns 1. Runs from the message engine; the draw-side twin is Moji_draw_DA_call_if_flag. The flag number is read from the two bytes twice, as the original does. */
s32 Moji_cmd_DA_call_if_flag(MojiSlot *slot) {
    slot->stack2[slot->hC0++] = slot->w6C + 3;
    /* `& 0xFFFF` kept: without it 1 differing line (formlint) */
    if (Sce_flag_test(Moji_read_u16(PS1_P(u8, slot->w6C + 1)) & 0xFFFF) != 0) {
        /* `& 0xFFFF` kept: without it 4 differing lines (160 -> 156 B) (formlint) */
        slot->w6C = D_8008BAA4[Moji_read_u16(PS1_P(u8, slot->w6C + 1)) & 0xFFFF];
    } else {
        slot->w6C = D_8008CE58[0];
    }
    return 1;
}

/* A MojiDrawFn of opcode 0xDA (the slot 0x8008AE2C of the draw table D_8008AAC4: (0x8008AE2C - 0x8008AAC4) / 4), the draw twin of Moji_cmd_DA_call_if_flag: pushes the draw position + 3 on the slot's stack (index hBE) and jumps: when the scene flag the two
 * bytes name is set (Sce_flag_test) to the entry of the table D_8008BAA4 that the flag number picks, else to the text D_8008CE58. */
void Moji_draw_DA_call_if_flag(MojiSlot *slot) {
    slot->stack[slot->hBE++] = slot->draw + 3;
    /* `& 0xFFFF` kept: without it 1 differing line (formlint) */
    if (Sce_flag_test(Moji_read_u16(PS1_P(u8, slot->draw + 1)) & 0xFFFF) != 0) {
        /* `& 0xFFFF` kept: without it 4 differing lines (156 -> 152 B) (formlint) */
        slot->draw = D_8008BAA4[Moji_read_u16(PS1_P(u8, slot->draw + 1)) & 0xFFFF];
    } else {
        slot->draw = D_8008CE58[0];
    }
}

/* A MojiDrawFn: the glyph cursor (+0x10, +0x12) is the two halfwords after the command byte, and the draw position steps by 5. */
void Moji_draw_DB_glyph_pos(MojiSlot *slot) {
    slot->cx = Moji_read_u16(PS1_P(u8, slot->draw + 1));
    slot->cy = Moji_read_u16(PS1_P(u8, slot->draw + 3));
    slot->draw += 5;
}

/* A MojiCmdFn of opcode 0xDF (one byte): clears D_8009899C and fills the 128-byte answer list D_800BE2F8 with 0xFF (no answer); the parse position steps by 1. Returns 1. */
s32 Moji_cmd_DF_answer_list_clear(MojiSlot *slot) {
    s32 i;
    s32 no_answer; /* artificial local (permuter): 0xFF is loaded once before the loop instead of inside it */
    u8 *entry;     /* artificial local (permuter): the cell address is formed in a register of its own, as in the original */
    no_answer = 0xFF;
    D_8009899C = 0;
    slot->w6C += 1;
    i = 0x7F;
    do {
        entry = &D_800BE2F8[i];
        *entry = no_answer;
        i--;
    } while (i >= 0);
    return 1;
}
extern u8 D_800BE420[];

/* A MojiDrawFn of opcode 0xDF, the draw-side twin of Moji_cmd_DF_answer_list_clear: builds the answer list D_800BE2F8 from the 64 bits of the bit list D_800BE420 (bit 0x80 of byte 0 is number 0): the
 * numbers of the set bits in order, their count in D_800989A8, and 0xFF in the rest of the 128 bytes. The draw position steps by 1. */
void Moji_draw_DF_answer_list_build(MojiSlot *slot) {
    u8 *bits = D_800BE420; /* artificial local (found by trying): the base address is formed in a register before the loop, as in the original */
    s32 i;

    D_800989A8 = 0;
    for (i = 0; i < 0x40; i++) {
        if (bits[i >> 3] & (0x80 >> (i & 7))) {
            D_800BE2F8[D_800989A8] = i;
            D_800989A8++;
        }
    }
    for (i = D_800989A8; i < 0x80; i++) {
        D_800BE2F8[i] = 0xFF;
    }
    slot->draw++;
}

extern u8 D_80098851;

/* A message command (a MojiCmdFn): ends the window's stretch of text with the flags 0x402800 set, steps the position counter b72 and the parse position by 5, stores 0xFF in D_80098851 and clears the
 * window's bit (0x20000 << window number) of the pad word D_80098B30. Which command this is: not identified. */
/* MATCHING (m7-swfix21; was FUNCTIONAL, 12 differing lines): b72 stepped with `++` (as in func_80058788) and the flags stored before it (with `++`, the one
 * order of the five stores of 120 that matches). Native test src/pc/functest/func_80058EA0.c (kept). */
s32 func_80058EA0(MojiSlot *slot) {
    slot->hBC = 0;
    slot->flags |= 0x402800;
    slot->b72++;
    slot->w6C += 5;
    D_80098851 = 0xFF;
    D_80098B30 &= ~(0x20000u << (slot - Moji_work));
    return 1;
}


/* MojiDrawFn of opcode 0xDD (draw table D_8008AAC4), the list-scrolling twin of Moji_draw_D7_choice_cursor: sets the record's draw byte +5 and
 * shade (marked entry D_80098851), and for the slot's own cursor moves byte +0x71 by the pad bits from the record's bytes +1..+4; an up/down move
 * that stays put scrolls the list instead (D_8009899C by 2, sound 0x81). Updates D_80098B30's slot bit; steps the draw position by 5. */
void Moji_draw_DD_list_cursor(MojiSlot *slot) {
    s16 old;
    s32 cur;
    u32 bit;
    u32 held;
    u32 edge;

    /* NEEDED: +0x73 read here and again below, each (s8) (one cached s8 local: 22 differing lines, 1000 B) */
    if (D_80098851 == (s8)slot->b73 + D_8009899C && (D_80098960 & 1)) {
        PS1_P(u8, slot->draw)[5] = 0x60;
        slot->shade = 0x10;
    } else {
        PS1_P(u8, slot->draw)[5] = 0xED;
        slot->shade = 0;
    }
    if (slot->b71 == (s8)slot->b73 && (slot->flags & 0xC00000) == 0) {
        bit = 0x20000u << (slot - Moji_work);
        D_80098B30 &= ~bit;
        cur = (u8)slot->b71; /* NEEDED: the byte zero-extended, then (s8) below: the asm's lbu + sll/sra (without (u8): 12 lines, 992 B; without (s8): 58 lines, 1000 B) */
        edge = slot->pad.h.hBA;
        old = (s8)cur;
        if (!(edge & 0x4000)) {
            if (edge & 0x10) {
                slot->b71 = PS1_P(u8, slot->draw)[1];
                slot->hBC = 0;
                if (old == slot->b71 && D_8009899C != 0) {
                    D_80098B30 |= bit;
                    func_8001A008(0x81, 1, 0);
                    D_8009899C -= 2;
                }
            } else {
                held = slot->pad.w;
                if ((held & 0x100010) == 0x10) {
                    if (slot->hBC >= 13) {
                        slot->b71 = PS1_P(u8, slot->draw)[1];
                        slot->hBC = 12;
                        if (old == slot->b71 && D_8009899C != 0) {
                            D_80098B30 |= bit;
                            func_8001A008(0x81, 1, 0);
                            D_8009899C -= 2;
                        }
                    } else {
                        slot->hBC++;
                    }
                } else if (edge & 0x40) {
                    slot->b71 = PS1_P(u8, slot->draw)[2];
                    slot->hBC = 0;
                    if (old == slot->b71 && D_8009899C < D_800989D4) {
                        D_80098B30 |= bit;
                        func_8001A008(0x81, 1, 0);
                        D_8009899C += 2;
                    }
                } else if ((held & 0x400040) == 0x40) {
                    if (slot->hBC >= 13) {
                        slot->b71 = PS1_P(u8, slot->draw)[2];
                        slot->hBC = 12;
                        if (old == slot->b71 && D_8009899C < D_800989D4) {
                            D_80098B30 |= bit;
                            func_8001A008(0x81, 1, 0);
                            D_8009899C += 2;
                        }
                    } else {
                        slot->hBC++;
                    }
                } else if (edge & 0x80) {
                    slot->b71 = PS1_P(u8, slot->draw)[3];
                    slot->hBC = 0;
                } else if ((held & 0x800080) == 0x80) {
                    if (slot->hBC >= 13) {
                        slot->b71 = PS1_P(u8, slot->draw)[3];
                        slot->hBC = 12;
                    } else {
                        slot->hBC++;
                    }
                } else if (edge & 0x20) {
                    slot->b71 = PS1_P(u8, slot->draw)[4];
                    slot->hBC = 0;
                } else if ((held & 0x200020) == 0x20) {
                    if (slot->hBC >= 13) {
                        slot->b71 = PS1_P(u8, slot->draw)[4];
                        slot->hBC = 12;
                    } else {
                        slot->hBC++;
                    }
                }
            }
        }
        PS1_P(u8, slot->draw)[5] = 0x60;
        slot->shade = 0x30;
        slot->w74 = slot->draw + 5;
        slot->flags |= 0x800000;
        if (old != slot->b71) {
            func_8001A008(0x81, 1, 0);
            D_80098B30 |= 0x20000u << (slot - Moji_work);
        }
    }
    slot->shade += 0x50;
    slot->b73++;
    slot->draw += 5;
}

/* A MojiCmdFn of opcode 0xDC, the sibling of Moji_cmd_D9_choice_answer for a cursor menu with a list offset: the first call sets flag 0x01000000 (clearing 0x8000) and loads the delay counter with 5;
 * every call clears flag 0x400000. Once the counter has run out the screen effects 0 and 1 are stopped and the slot's buttons (hBA) decide: 0x4000 stores the list entry D_800BE2F8[D_8009899C + b71]
 * plus 0x40 (0xFF stays 0xFF) as the answer (low byte of D_80098A58, with bit 30 set); otherwise the effect 0x2001A starts when the offset D_8009899C is not 0 and the effect 0x2001B when it is below
 * D_800989D4 (on slot 1 when the offset is not 0, else on slot 0; the pair looks like the "more above" and "more below" marks of the list). Every call also puts the same entry (+ 0x40) in the pad word
 * D_80098B30 and marks the slot (+0x78 = 0x80). Returns 0. */
s32 Moji_cmd_DC_list_choice_answer(MojiSlot *slot) {
    u32 answer_word;
    u32 status_word; /* artificial local: the constant is ORed into the answer word first */
    u8 entry;

    if (!(slot->flags & 0x1000000)) {
        slot->flags = (slot->flags | 0x1000000) & 0xFFFF7FFF;
        slot->cnt = 5;
    }
    slot->flags &= 0xFFBFFFFF;
    if (slot->cnt <= 0) {
        func_80063F28(0);
        func_80063F28(1);
        if (slot->pad.h.hBA & 0x4000) {
            answer_word = D_80098A58 & ~0xFF;
            D_80098A58 = answer_word;
            entry = D_800BE2F8[D_8009899C + slot->b71];
            if (entry != 0xFF) {
                status_word = answer_word | 0x40000000;
                D_80098A58 = status_word | ((entry + 0x40) & 0xFF);
            } else {
                D_80098A58 = answer_word | 0x400000FF;
            }
        } else {
            if (D_8009899C != 0 && D_8009899C < D_800989D4) {
                Screen_fx_start(0, 0x2001A);
                Screen_fx_start(1, 0x2001B);
            } else if (D_8009899C != 0) {
                Screen_fx_start(0, 0x2001A);
            } else if (D_8009899C < D_800989D4) {
                Screen_fx_start(0, 0x2001B);
            }
        }
    } else {
        slot->cnt--;
    }
    entry = D_800BE2F8[D_8009899C + slot->b71];
    if (entry != 0xFF) {
        /* `& 0xFF` kept: without it 2 differing lines (464 -> 460 B) (formlint) */
        D_80098B30 = (entry + 0x40) & 0xFF;
    } else {
        D_80098B30 = entry;
    }
    slot->shade = 0x80;
    return 0;
}

extern s8 D_800BE2F7[]; /* the answer list D_800BE2F8 - 1: the index below is signed and may reach it */
extern u32 D_8008CCA4[]; /* per answer: the PS1 address of a text */

/* A MojiCmdFn of opcode 0xE0 (command table slot 0x8008AC9C), a call picked by an answer of the list: pushes the parse position + 1 on the slot's second stack (index hC0) and jumps to the text of the table D_8008CCA4 that the list entry
 * D_8009899C + (the signed byte b72) picks (the byte before D_800BE2F8 is addressable through the signed index). Returns 1. */
s32 Moji_cmd_E0_call_by_list_answer(MojiSlot *slot) {
    slot->stack2[slot->hC0++] = slot->w6C + 1;
    slot->w6C = D_8008CCA4[D_800BE2F7[D_8009899C + (s8)slot->b72]];
    return 1;
}

/* A MojiDrawFn of opcode 0xE0 (draw table slot 0x8008AE44), the draw-side twin of Moji_cmd_E0_call_by_list_answer (START-CROSS path): pushes the draw position + 1 on the slot's stack (index hBE) and jumps the draw position to the text of the
 * table D_8008CCA4 that the list entry D_8009899C + (the signed byte b73) picks. */
void Moji_draw_E0_call_by_list_answer(MojiSlot *slot) {
    slot->stack[slot->hBE++] = slot->draw + 1;
    slot->draw = D_8008CCA4[D_800BE2F7[D_8009899C + (s8)slot->b73]];
}

extern u32 D_8008CBA0[]; /* per list entry: the PS1 address of a text */

/* A MojiCmdFn of opcode 0xE1: [cmd, mode, n, ...]. Pushes the parse position + 3 on the slot's second stack (index hC0) and jumps to the text of the table D_8008CBA0 that a list entry picks (a signed
 * byte): with a nonzero mode the entry n + D_8009899C of the 32-slot scenario-flag list D_800B5604, with mode 0 the entry n of the 3-byte list D_800B5600. Mode 0 first clears the byte before the command
 * and, while D_80098A58 has bit 17 set and n equals the slot's byte +0x71 (the cursor's answer), sets that byte to 3. Returns 1. */
s32 Moji_cmd_E1_call_by_scenario_list(MojiSlot *slot) {
    u8 *pos;
    s32 index;

    slot->stack2[slot->hC0++] = slot->w6C + 3;
    pos = PS1_P(u8, slot->w6C);
    if (pos[1] != 0) {
        index = (s8)D_800B5604[pos[2] + D_8009899C];
    } else {
        pos[-1] = 0;
        if (D_80098A58 & 0x20000) {
            if (PS1_P(u8, slot->w6C)[2] == slot->b71) {
                PS1_P(u8, slot->w6C)[-1] = 3;
            }
        }
        index = (s8)D_800B5600[PS1_P(u8, slot->w6C)[2]];
    }
    slot->w6C = D_8008CBA0[index];
    return 1;
}

/* A MojiDrawFn of opcode 0xE1, the draw-side twin of the command Moji_cmd_E1_call_by_scenario_list: pushes the draw position + 3 on the slot's stack (index hBE) and jumps the draw position to the text of the table D_8008CBA0 that
 * a list entry picks (mode byte +1, number n at +2: the same lists D_800B5604 + D_8009899C and D_800B5600 as the command). Mode 0 also clears the byte before the command and, while D_80098A58 has bit 17 set
 * and the byte at +3 (the command compares the byte at +2 here) equals the slot's byte +0x71, sets that byte to 3. */
void Moji_draw_E1_call_by_scenario_list(MojiSlot *slot) {
    u8 *pos;
    s32 index;

    slot->stack[slot->hBE++] = slot->draw + 3;
    pos = PS1_P(u8, slot->draw);
    if (pos[1] != 0) {
        index = (s8)D_800B5604[pos[2] + D_8009899C];
    } else {
        pos[-1] = 0;
        if (D_80098A58 & 0x20000) {
            if (PS1_P(u8, slot->draw)[3] == slot->b71) {
                PS1_P(u8, slot->draw)[-1] = 3;
            }
        }
        index = (s8)D_800B5600[PS1_P(u8, slot->draw)[2]];
    }
    slot->draw = D_8008CBA0[index];
}

extern s8 D_800BB7ED[]; /* unsized: not $gp-relative in the asm */
extern u8 D_800BB8B9[]; /* unsized: not $gp-relative in the asm */

/* A MojiCmdFn of a two-way answer (which command it is: not identified; always returns 0). The first call sets flag 0x1000000, clears 0x8000, sets the delay counter to 5 and keeps the cursor byte +0x79
 * as +0x71. Every call sets the shade 0x80, clears flag 0x400000 and sets the pad word D_80098B30 to D_800B5600[D_800BB7ED[0]] | D_800B5604[D_8009899C + D_800BB8B9[0]] << 8 | 0x10000.
 * While the counter is above 0 it counts down; then pad bits 0x1008 of +0xBA (the word at +0xB8 and 0x10080000): sound 0x83, flag 0x1000000 cleared, +0x79 = +0x71 and the text starter
 * func_8005382C gets the command's bytes +3 and +4 with the slot's data (+0x44); else bit 0x4000 of +0xBA: sound 0x82, flag cleared, the starter gets the bytes +1 and +2, D_80098A58 |= 0x28000 and +0x79 = +0x71. */
s32 func_80059728(MojiSlot *slot) {
    s32 pad_low; /* the low byte of the pad word */

    if (!(slot->flags & 0x1000000)) {
        slot->flags = (slot->flags | 0x1000000) & 0xFFFF7FFF;
        slot->cnt = 5;
        slot->b71 = slot->b79;
    }
    slot->shade = 0x80;
    slot->flags &= 0xFFBFFFFF;
    pad_low = D_800B5600[D_800BB7ED[0]];
    D_80098B30 = pad_low;
    D_80098B30 = pad_low | (D_800B5604[D_8009899C + D_800BB8B9[0]] << 8) | 0x10000;
    if (slot->cnt <= 0) {
        if (slot->pad.w & 0x10080000) {
            func_8001A008(0x83, 1, 0);
            slot->flags &= 0xFEFFFFFF;
            slot->b79 = slot->b71;
            func_8005382C(PS1_P(u8, slot->w6C)[3], slot->w44, PS1_P(u8, slot->w6C)[4]);
            return 0;
        }
        if (slot->pad.h.hBA & 0x4000) {
            func_8001A008(0x82, 1, 0);
            slot->flags &= 0xFEFFFFFF;
            func_8005382C(PS1_P(u8, slot->w6C)[1], slot->w44, PS1_P(u8, slot->w6C)[2]);
            D_80098A58 |= 0x28000;
            slot->b79 = slot->b71;
        }
    } else {
        slot->cnt--;
    }
    return 0;
}

extern s8 D_800BB8B1[]; /* unsized: not $gp-relative in the asm (the +0x71 byte of the third slot, Moji_work + 2 * 0xC4 + 0x71) */

/* A MojiCmdFn of a two-way answer with the swap of two list entries (the sibling of func_80059728, which command it is: not identified; always returns 0). The first call sets flag 0x1000000, clears 0x8000, sets the
 * delay counter to 5 and keeps the cursor byte +0x79 as +0x71. Every call clears flag 0x400000 and sets the pad word D_80098B30 to D_800B5600[D_800BB7ED[0]] | D_800B5604[D_8009899C + D_800BB8B1[0]] << 8. While the
 * counter is above 0 it counts down. Then both screen-effect slots are stopped (func_80063F28), and a pad button decides: bits 0x1008 of +0xBA (the word at +0xB8 and 0x10080000) sound 0x83, bit 0x4000 sound 0x82 and swap the
 * entry D_800B5604[+0x71 + D_8009899C] with the entry D_800B5600[byte 1 of the answer word D_80098B2C] (then func_80061320, which takes no argument); both end by clearing flag 0x1000000, keeping +0x79 = +0x71, clearing 0x28000 in D_80098A58,
 * storing the command's byte +4 in the halfword +0xC2 and starting two texts of the slot's data (+0x44) with func_8005382C (the command's bytes +1 and +2, then +3 and +4). With no button, by the list position x = D_8009899C and the limit y = D_800989D4 (both bytes): x not 0
 * and below y starts the screen effect 0x20018 in slot 0 and 0x20019 in slot 1; x not 0 and not below y only the first; x = 0 and y above 0 starts 0x20019 in slot 0.
 * The byte is read as byte 1 of the word (`lui`/`lbu` per read, as in the original: an address with an offset stays absolute at -G32, where the scalar
 * byte would be $gp-relative and the unsized `[]` keeps its address in a register; the word itself is $gp-relative, func_80053B40).
 * FUNCTIONAL: 24 lines off in the NON_MATCHING build (628 vs 636 B), register numbering: the original loads the data word +0x44 first in the shared tail and keeps it in
 * s3, this C's load sinks below the slot's last use and takes s0 (src/pc/functest/func_800598C8.c). */
#ifdef NON_MATCHING
s32 func_800598C8(MojiSlot *slot) {
    u32 text;
    u8 a;
    u8 b;
    u8 *entry;
    u8 old;
    s32 pad_low;
    s32 fx;

    if (!(slot->flags & 0x1000000)) {
        slot->flags = (slot->flags | 0x1000000) & 0xFFFF7FFF;
        slot->cnt = 5;
        slot->b71 = slot->b79;
    }
    slot->flags &= 0xFFBFFFFF;
    pad_low = D_800B5600[D_800BB7ED[0]];
    D_80098B30 = pad_low;
    D_80098B30 = pad_low | (D_800B5604[D_8009899C + D_800BB8B1[0]] << 8);
    if (slot->cnt <= 0) {
        func_80063F28(0);
        func_80063F28(1);
        if (slot->pad.w & 0x10080000) {
            func_8001A008(0x83, 1, 0);
            goto answered;
        }
        if (slot->pad.h.hBA & 0x4000) {
            func_8001A008(0x82, 1, 0);
            entry = &D_800B5604[slot->b71 + D_8009899C];
            old = *entry;
            *entry = D_800B5600[((u8 *)&D_80098B2C)[1]];
            D_800B5600[((u8 *)&D_80098B2C)[1]] = old;
            func_80061320();
        answered:
            text = slot->w44;
            slot->b79 = slot->b71;
            slot->flags &= 0xFEFFFFFF;
            D_80098A58 &= 0xFFFD7FFF;
            b = PS1_P(u8, slot->w6C)[4];
            a = PS1_P(u8, slot->w6C)[3];
            slot->sC2 = b;
            func_8005382C(PS1_P(u8, slot->w6C)[1], text, PS1_P(u8, slot->w6C)[2]);
            func_8005382C(a, text, b);
            return 0;
        }
        if (D_8009899C != 0 && D_8009899C < D_800989D4) {
            Screen_fx_start(0, 0x20018);
            fx = 1;
            goto start;
        }
        if (D_8009899C != 0) {
            Screen_fx_start(0, 0x20018);
            return 0;
        }
        if (D_8009899C < D_800989D4) {
            fx = 0;
        start:
            Screen_fx_start(fx, 0x20019);
        }
        return 0;
    }
    slot->cnt--;
    return 0;
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_800598C8);
#endif

extern s32 D_800C1B38[], D_800C1B3C[], D_800C1B40[], D_800C1B44[];
extern u8 D_800C1B76[], D_800C1B77[];

/* Builds the byte list D_800BE2F8 of the entries a menu page offers: 0, 1, 2, 3 for the flags 0x23D..0x240 (Sce_flag_test) while the words D_800C1B38 / 3C / 40 / 44 are not
 * 500 / 200 / 250 / 200, then 5 when D_800C1B76 * 150 differs from D_800C1B48 and 4 when D_800C1B77 * 180 differs from D_800C1B4C, and 6 last. Then (PS1-layout, on the menu record `menu`) the
 * record's cursor +0xC2 is the count of the table list +0x6C (its byte 1) plus 6 less the entries found, its +0x3C / +0x3E / +0x72 are cleared and +0x48 / +0x6C become the table +0x44 entry
 * picked by that cursor (a halfword offset from the table). Returns 1. */
s32 func_80059B44(u8 *menu) {
    s32 n = 0;
    s32 left;
    u32 tab;
    u32 ent;

    if (Sce_flag_test(0x23D) != 0 && D_800C1B38[0] != 0x1F4) {
        D_800BE2F8[0] = 0;
        n = 1;
    }
    if (Sce_flag_test(0x23E) != 0 && D_800C1B3C[0] != 0xC8) {
        D_800BE2F8[n] = 1;
        n++;
    }
    if (Sce_flag_test(0x23F) != 0 && D_800C1B40[0] != 0xFA) {
        D_800BE2F8[n] = 2;
        n++;
    }
    if (Sce_flag_test(0x240) != 0 && D_800C1B44[0] != 0xC8) {
        D_800BE2F8[n] = 3;
        n++;
    }
    if (D_800C1B76[0] * 0x96 != D_800C1B48[0]) {
        D_800BE2F8[n] = 5;
        n++;
    }
    if (D_800C1B77[0] * 0xB4 != D_800C1B4C[0]) {
        D_800BE2F8[n] = 4;
        n++;
    }
    D_800BE2F8[n] = 6;
    left = PS1_P(u8, *(u32 *)(menu + 0x6C))[1] + 6; /* PS1-layout */
    left -= n;
    /* codegen: the cast is needed: without it 4 differing lines, 476 -> 468 B */
    *(s16 *)(menu + 0xC2) = (u8)left; /* PS1-layout */
    tab = *(u32 *)(menu + 0x44); /* PS1-layout */
    ent = *(u16 *)(PS1_P(u8, tab) + (u8)left * 2); /* PS1-layout */
    menu[0x3E] = 0; /* PS1-layout */
    menu[0x3C] = 0; /* PS1-layout */
    menu[0x72] = 0; /* PS1-layout */
    *(u32 *)(menu + 0x6C) = *(u32 *)(menu + 0x48) = tab + ent; /* PS1-layout */
    return 1;
}

extern u32 D_8008CE5C[]; /* per answer: the PS1 address of a text (the second list; the first is D_8008CE10) */
extern s32 D_8008AF00[], D_800C1B38[];
extern u8 D_800C1B7B[];

/* A MojiCmdFn: [cmd, answer index]. With n = the answer D_800BE2F8[index], writes at the position +7 a number: n below 4 the difference weight D_8008AF00[n] - D_800C1B38[n]; else
 * D_8008AF00[n] times the byte and minus the word that run downwards from D_800C1B7B. Then pushes the parse position + 2 on the second stack (hC0) and jumps to the entry D_8008CE5C[n]. Returns 1. */
s32 func_80059D20(MojiSlot *slot) {
    s32 pos = slot->w6C;
    s32 answer = PS1_P(u8, pos)[1];
    u32 n = D_800BE2F8[answer];
    s32 weight = D_8008AF00[n];

    if (n < 4) {
        Moji_write_number(0, weight - D_800C1B38[n], pos + 7);
    } else {
        Moji_write_number(0, D_800C1B7B[-(s32)n] * weight - *(s32 *)(D_800C1B7B - 0x1F - (s32)n * 4), pos + 7); /* PS1-layout: the words and bytes run downwards (signed index: n is unsigned, and -n would be a huge offset on the 64-bit host) */
    }
    slot->stack2[slot->hC0++] = slot->w6C + 2;
    slot->w6C = D_8008CE5C[D_800BE2F8[answer]];
    return 1;
}

/* A MojiDrawFn like Moji_draw_C9_call_by_answer, but jumping into the table D_8008CE5C: pushes the draw position + 2 on the slot's stack (index hBE) and jumps the draw position to the entry that the
 * answer D_800BE2F8[n] picks, n being the byte after the command. */
void func_80059E24(MojiSlot *slot) {
    s32 answer = PS1_P(u8, slot->draw)[1];

    slot->stack[slot->hBE++] = slot->draw + 2; /* codegen: slot->draw is reread after the hBE update; caching it in a local (u32 draw = slot->draw before the answer read, used for both) changes the code and shrinks the function from 80 to 76 B */
    slot->draw = D_8008CE5C[D_800BE2F8[answer]];
}

#ifdef NON_MATCHING
extern u8 D_8008D028[]; /* the digit characters '0'..'9' of the number entry ([]: lui addressing) */
extern u8 D_800986E8;   /* the blinking colour of the current digit (0x60..0x90) */
extern u8 D_800986EC;   /* its step (+2 or -2) */
extern s32 D_800987E0;  /* the number entered (the st06 shop reads it) */

/* A MojiCmdFn (opcode 0xE9): the number entry. Byte +1 of the command is the cell count; the digits are byte +2 of the 3-byte cells
 * before the parse position. The pad cycles a digit or moves the cursor; the sum goes to D_800987E0, capped at D_80098AF4 (or the Zenny
 * D_800C1B2C when func_8004327C refuses that price). Returns 1 on confirm (mask 0x4000, value not 0) or cancel (mask 0x1000), else 0.
 * FUNCTIONAL: test src/pc/functest/Moji_cmd_E9_number_entry.c. */
s32 Moji_cmd_E9_number_entry(MojiSlot *slot) {
    u16 i;
    s32 ret;
    s32 lim;
    u8 cur;

#define DIGIT_CELL(k) PS1_P(u8, slot->w6C - ((s8)slot->b72 - (k)) * 3)
    ret = 0;
    if (!(slot->flags & 0x1000000)) {
        slot->flags |= 0x1000000;
        slot->hBC = 0;
        slot->h86 = 0;
        slot->b71 = 4;
        slot->cnt = 5;
        slot->b73 = 0;
        slot->b72 = PS1_P(u8, slot->w6C)[1];
        D_800986E8 = 0x60;
        D_800986EC = 2;
        for (i = 0; i < (s8)slot->b72; i++)
            DIGIT_CELL(i)[2] = D_8008D028[0];
    }
    cur = slot->b71;
    slot->flags |= 0x10000000;
    if (slot->cnt > 0) {
        slot->cnt--;
    } else if (slot->pad.h.hBA & 0x4000) {
        if (D_800987E0 != 0) {
            func_8001A008(0x82, 1, 0);
            ret = 1;
            slot->flags &= 0xFEFFFFFF;
        } else {
            func_8001A008(0x1C6, 1, 0);
        }
    } else if (slot->pad.h.hBA & 0x1000) {
        func_8001A008(0x83, 1, 0);
        ret = 1;
        D_800987E0 = 0;
        slot->flags &= 0xFEFFFFFF;
    } else if (slot->pad.h.hBA & 0x20) {
        slot->b71 = cur + 1;
        if ((s8)slot->b71 < (s8)slot->b72 - 1) {
            for (i = 0; i < 10 && DIGIT_CELL((s8)slot->b71)[2] != D_8008D028[i]; i++)
                ;
            slot->h86 = i;
            func_8001A008(0x83, 1, 0);
        } else {
            slot->b71 = slot->b72 - 2;
        }
    } else if (slot->pad.h.hBA & 0x80) {
        if (cur != 0)
            slot->b71 = cur - 1;
        func_8001A008(0x83, 1, 0);
        for (i = 0; i < 10 && DIGIT_CELL((s8)slot->b71)[2] != D_8008D028[i]; i++)
            ;
        slot->h86 = i;
    } else if (slot->pad.h.hBA & 0x10) {
        slot->hBC = 0;
        slot->h86++;
        func_8001A008(0x81, 1, 0);
    } else if ((slot->pad.h.hB8 & 0x10) && !(slot->pad.h.hBA & 0x10)) {
        if (slot->hBC >= 0xD) {
            slot->hBC = 0xC;
            slot->h86++;
            func_8001A008(0x81, 1, 0);
        } else {
            slot->hBC++;
        }
    } else if (slot->pad.h.hBA & 0x40) {
        slot->hBC = 0;
        slot->h86--;
        func_8001A008(0x81, 1, 0);
    } else if ((slot->pad.h.hB8 & 0x40) && !(slot->pad.h.hBA & 0x40)) {
        if (slot->hBC >= 0xD) {
            slot->hBC = 0xC;
            slot->h86--;
            func_8001A008(0x81, 1, 0);
        } else {
            slot->hBC++;
        }
    }
    if (slot->h86 >= 10)
        slot->h86 = 0;
    if (slot->h86 < 0)
        slot->h86 = 9;
    if ((u16)ret == 0) {
        u8 step;

        for (i = 0; i < (s8)slot->b72; i++)
            DIGIT_CELL(i)[1] = 0x50;
        DIGIT_CELL((s8)slot->b71)[2] = D_8008D028[slot->h86];
        DIGIT_CELL((s8)slot->b71)[1] = D_800986E8;
        step = D_800986EC;
        D_800986E8 += step;
        if (D_800986E8 == 0x90 || D_800986E8 == 0x60)
            D_800986EC = -step;
        D_800987E0 = 0;
        for (i = 0; i < (s8)slot->b72 - 1; i++)
            D_800987E0 = (u32)D_800987E0 * 10 + (DIGIT_CELL(i)[2] - D_8008D028[0]);
        lim = func_8004327C(-D_80098AF4) != 0 ? D_800C1B2C[0] : D_80098AF4;
        if ((u32)lim < (u32)D_800987E0) {
            Moji_write_number(2, lim, PS1_A(D_800BE2F8));
            for (i = 0; i < (s8)slot->b72 - 1; i++)
                DIGIT_CELL(i)[2] = D_800BE2F8[1 + i];
            D_800987E0 = lim;
            slot->h86 = DIGIT_CELL((s8)slot->b71)[2] - D_8008D028[0];
        }
    } else {
        Moji_write_number(2, D_800987E0, PS1_A(D_800BE2F8));
        for (i = 0; i < (s8)slot->b72 - 1; i++)
            DIGIT_CELL(i)[2] = D_800BE2F8[1 + i];
        for (i = 0; i < (s8)slot->b72; i++)
            DIGIT_CELL(i)[1] = 0x80;
        slot->w6C += 2;
    }
#undef DIGIT_CELL
    slot->flags |= 0x800000;
    return ret;
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", Moji_cmd_E9_number_entry);
#endif

/* A MojiCmdFn, the jump on the fade level: [cmd, lo, hi, entry in range, entry out of range]. The entry is the byte at +3 when the fade level D_800C1B70 lies in lo..hi (the bytes at +1 and +2),
 * else the byte at +4; 0xFF steps the parse position (+0x6C) past the 5 bytes. Any other entry is stored in the halfword +0xC2 and selects the entry-th offset of the halfword table at the window's
 * text start (+0x44); that address becomes the text start (+0x48) and the parse position (Moji_cmd_BF_jump's jump). Returns 1. */
s32 func_8005A598(MojiSlot *slot) {
    u8 *script = PS1_P(u8, slot->w6C);
    s32 lvl = (s16)D_800C1B70[0];
    u8 entry; /* codegen: as a u32 or s32 local the byte mask goes (11 differing lines, 156 -> 152 B) */
    s32 text_base, text_pos;

    if (lvl >= script[1] && script[2] >= lvl) { /* PS1-layout: the command's parameter bytes (+1..+4) */
        entry = script[3]; /* PS1-layout */
    } else {
        entry = PS1_P(u8, slot->w6C)[4];
    }
    if (entry == 0xFF) {
        slot->w6C = slot->w6C + 5;
    } else {
        text_base = slot->w44;
        slot->sC2 = entry;
        text_pos = text_base + *PS1_P(u16, text_base + entry * 2);
        slot->w6C = text_pos;
        slot->w48 = text_pos;
    }
    return 1;
}

/* A MojiCmdFn of the answer list with a swap, the sibling of func_800598C8 (which command it is: not identified; always returns 0). The first call sets flag 0x1000000, clears 0x8000, sets the delay
 * counter to 5, keeps the cursor byte +0x79 as +0x71 and stores 0xFF in D_80098851 (the marked entry; 0xFF = none). Every call clears flag 0x400000. While the counter is above 0 it counts down. Then both
 * screen-effect slots are stopped (func_80063F28), and a pad button decides: bits 0x1008 of +0xBA (the word at +0xB8 and 0x10080000) sound 0x83, keep +0x79 = +0x71, clear flag 0x1000000, start the text of the
 * slot's data (+0x44) with the command's bytes +1 and +2 (func_8005382C) and unmark; bit 0x4000 sounds 0x82 and, with no entry marked, marks the entry at +0x71 + D_8009899C (D_80098851), else swaps that
 * entry of D_800B5604 with the marked one, calls func_80061320, keeps +0x79 = +0x71 and unmarks. With no button, by the list position x = D_8009899C and the limit y = D_800989D4 (both bytes): x not 0 and
 * below y starts the screen effect 0x20018 in slot 0 and 0x20019 in slot 1; x not 0 and not below y only the first; x = 0 and y above 0 starts 0x20019 in slot 0.
 * Equivalence test: src/pc/functest/func_8005A634.c (kept). */
/* FAKEMATCH(F1, edited body): the mark store D_80098851 = +0x71 + D_8009899C sits in a one-statement do { } while (0) block (refused 2026-11-03; F1 class 2026-11-18) */
s32 func_8005A634(MojiSlot *slot) {
    u8 *entry;
    u8 *list;
    u32 other;
    u32 old;
    s32 fx;

    if (!(slot->flags & 0x1000000)) {
        slot->flags = (slot->flags | 0x1000000) & 0xFFFF7FFF;
        slot->cnt = 5;
        slot->b71 = slot->b79;
        D_80098851 = 0xFF;
    }
    slot->flags &= 0xFFBFFFFF;
    if (slot->cnt <= 0) {
        func_80063F28(0);
        func_80063F28(1);
        if (slot->pad.w & 0x10080000) {
            s32 script;

            func_8001A008(0x83, 1, 0);
            slot->b79 = slot->b71;
            slot->flags &= 0xFEFFFFFF;
            script = slot->w6C;
            func_8005382C(PS1_P(u8, script)[1], slot->w44, PS1_P(u8, script)[2]);
            goto picked;
        }
        if (slot->pad.h.hBA & 0x4000) {
            func_8001A008(0x82, 1, 0);
            if (D_80098851 != 0xFF) {
                list = D_800B5604;
                entry = list;
                entry += slot->b71 + D_8009899C;
                old = *entry;
                other = D_800B5604[D_80098851];
                *entry = other;
                D_800B5604[D_80098851] = old;
                func_80061320();
                slot->b79 = slot->b71;
            picked:
                D_80098851 = 0xFF;
                return 0;
            }
            do {
                D_80098851 = slot->b71 + D_8009899C;
            } while (0);
            return 0;
        }
        if (D_8009899C != 0 && D_8009899C < D_800989D4) {
            Screen_fx_start(0, 0x20018);
            fx = 1;
            goto start;
        }
        if (D_8009899C != 0) {
            Screen_fx_start(0, 0x20018);
            return 0;
        }
        if (D_8009899C < D_800989D4) {
            fx = 0;
        start:
            Screen_fx_start(fx, 0x20019);
        }
        return 0;
    }
    slot->cnt--;
    return 0;
}

/* A text-script command: steps the glyph column by 12 and the draw position by 1. */
void Moji_draw_ED_advance12(MojiSlot *slot) {
    slot->cx += 0xC;
    slot->draw++;
}

/* The message window's open/close animation step (b7D = the phase 0..2): phase 0 saves bit 27 of the flags at +0x80, sets the step (+0x85) to 8 and the frame
 * (quad) to a strip of height 6 * hcells whose half-width is the margin byte at +2 of the parse position; phase 1 moves the strip's top and bottom edges apart
 * by the step until the top reaches the margin (then D_80098A58 |= 0x200000, the frame is the whole window, the saved bit is restored and the parse position
 * moves on 3); phase 2 closes them again (flags 0x10000000, 0x06000000 cleared when the edges cross). MATCHING once the byte at +0x80 is typed as the saved word
 * (saved80) and +0x85 as the step, with the phase advance last in phase 1's open branch. */
void Moji_sub_00_frame_unfold(MojiSlot *m) {
    switch (m->b7D) {
    case 0:
        m->step85 = 8;
        m->flags |= 0x14000000;
        m->saved80 = m->flags & 0x08000000;
        m->flags |= 0x08000000;
        {
            s32 margin = PS1_P(u8, m->w6C)[2];

            /* NEEDED: hcells is reread; cached in a local: 62 differing lines, 772 -> 688 B. */
            m->b7D++;
            m->quad[1] = m->hcells * 6;
            m->hB4 = margin;
            m->quad[3] = m->hcells * 6;
            m->quad[5] = m->hcells * 6;
            m->quad[7] = m->hcells * 6;
            /* NEEDED: hB4 is reread; cached in a local: 62 differing lines, 772 -> 736 B. */
            m->quad[0] = -m->hB4;
            m->hB6 = margin;
            /* NEEDED: wcells is reread; cached in a local: 51 differing lines, 772 -> 736 B. */
            m->quad[2] = m->hB4 + m->wcells * 12;
            m->quad[4] = -m->hB4;
            m->quad[6] = m->hB4 + m->wcells * 12;
        }
        break;
    case 1: {
        s16 y; /* NEEDED: as s32, 1 differing line */

        /* NEEDED: step85 is reread; cached in a local: 32 differing lines, 772 -> 752 B. */
        m->flags |= 0x10000000;
        m->quad[1] -= m->step85;
        m->quad[3] -= m->step85;
        m->quad[5] += m->step85;
        m->quad[7] += m->step85;
        /* NEEDED: hB6 is reread; cached in a local: 36 differing lines, 772 -> 752 B. */
        y = m->y;
        if (y + m->quad[1] <= y - m->hB6) {
            D_80098A58 |= 0x200000;
            m->quad[0] = -m->hB4;
            m->quad[1] = -m->hB6;
            m->quad[3] = -m->hB6;
            m->quad[4] = -m->hB4;
            m->flags |= 0x12000000;
            m->flags = (m->flags & 0xF7FFFFFF) | m->saved80;
            m->w6C += 3;
            m->quad[2] = m->hB4 + m->wcells * 12;
            m->quad[5] = m->hB6 + m->hcells * 12;
            m->quad[6] = m->hB4 + m->wcells * 12;
            m->quad[7] = m->hB6 + m->hcells * 12;
            m->b7D++;
        }
        break;
    }
    case 2:
        m->flags |= 0x10000000;
        m->quad[1] += m->step85;
        m->quad[3] += m->step85;
        m->quad[5] -= m->step85;
        m->quad[7] -= m->step85;
        if (m->quad[1] > m->quad[5]) {
            m->flags &= 0xF9FFFFFF;
        }
        break;
    }
}

#ifdef NON_MATCHING
/* FUNCTIONAL: not matched (docs/hard-ptrorder.md): the target loads the byte +0x7D twice and the parse position twice, which the compiler
 * folds; equivalence test: src/pc/functest/func_8005AB78.c. */
/* A MojiDrawFn: the frame of a window, in three states of the byte +0x7D. At 0: the byte becomes 2, flags 0x06000000 are set, the margin
 * (the byte two after the command byte, parse position +3) goes to +0xB4 and +0xB6, D_80098A58 gets bit 0x200000 and the corners at +0x88 are
 * set to the margin outside the window (its size in 12-pixel cells) on every side. At 2: bit 0x10000000 is set and the bits 0x06000000
 * are cleared. Otherwise nothing. */
void func_8005AB78(MojiSlot *slot) {
    MojiSlot *r = slot;
    s32 m;

    switch (r->b7D) {
    case 0:
        r->b7D += 2;
        r->flags |= 0x06000000;
        m = PS1_P(u8, r->w6C)[2];
        r->w6C += 3;
        D_80098A58 |= 0x200000;
        r->hB6 = r->hB4 = m;
        r->quad[0] = -r->hB4;
        r->quad[1] = -r->hB6;
        r->quad[2] = r->hB4 + r->wcells * 12;
        r->quad[3] = -r->hB6;
        r->quad[4] = -r->hB4;
        r->quad[5] = r->hB6 + r->hcells * 12;
        r->quad[6] = r->hB4 + r->wcells * 12;
        r->quad[7] = r->hB6 + r->hcells * 12;
        break;
    case 2:
        r->flags = (r->flags | 0x10000000) & 0xF9FFFFFF;
        break;
    }
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_8005AB78);
#endif

#ifdef NON_MATCHING
/* FUNCTIONAL: tested by src/pc/functest/func_8005ACA8.c. The original adds a signed layer offset to the PS1
 * address of the ordering table at +0x70. Layer -1 reaches the word at +0x6C. Resolve the word's address
 * in PS1 RAM before linking so the signed offset does not index outside a C array. */
#define MOJI_LAYER_WORD(base, layer) PS1_P(u32, (base) + (u32)(0x70 + (layer) * 4))

extern u8 D_8008AF18[]; /* the background's colour entry (func_8005BCE4's argument), by the end index */

/* A MojiDrawFn: the background of a message window. The right edges of the corner array are rebuilt from the window width (quad[2] and quad[6] =
 * the margin + the width in 12-pixel cells), func_8005BCE4 builds the six primitives for the colour entry of the end index, and the four gradient
 * quads (the frame's edges, prim[2..5], one pixel around the corners), the two flat quads (prim[0], prim[1]: the window's area at the origin
 * plus the corners) are placed and linked into the layer's ordering table; each of the flat quads is followed by a DR_MODE that sets the draw mode
 * (the texture page at 0x3C0, 0x100; the second one with the semi-transparency mode 2, as the asm passes a1 = 2 to its GetTPage). */
void func_8005ACA8(MojiSlot *r) {
    DR_MODE *mode;
    u32 db_addr;
    u32 *prim_ptr = (u32 *)MEMMAP_PTR(SCRATCHPAD(0x70));
    u32 pp;
    s16 yv;

    r->quad[2] = r->hB4 + r->wcells * 12;
    r->quad[6] = r->hB4 + r->wcells * 12;
    func_8005BCE4(r, D_8008AF18[r->endIdx]);
    PS1_P(POLY_G4, r->prim[2])->x0 = r->x + r->quad[0] - 1;
    PS1_P(POLY_G4, r->prim[2])->y0 = r->y + r->quad[1] - 1;
    PS1_P(POLY_G4, r->prim[2])->x1 = r->x + r->quad[2] + 1;
    PS1_P(POLY_G4, r->prim[2])->y1 = r->y + r->quad[3] - 1;
    PS1_P(POLY_G4, r->prim[2])->x2 = r->x + r->quad[0];
    PS1_P(POLY_G4, r->prim[2])->y2 = r->y + r->quad[1];
    PS1_P(POLY_G4, r->prim[2])->x3 = r->x + r->quad[2];
    PS1_P(POLY_G4, r->prim[2])->y3 = r->y + r->quad[3];
    PS1_P(POLY_G4, r->prim[3])->x0 = r->x + r->quad[4];
    PS1_P(POLY_G4, r->prim[3])->y0 = r->y + r->quad[5];
    PS1_P(POLY_G4, r->prim[3])->x1 = r->x + r->quad[6];
    PS1_P(POLY_G4, r->prim[3])->y1 = r->y + r->quad[7];
    PS1_P(POLY_G4, r->prim[3])->x2 = r->x + r->quad[4] - 1;
    PS1_P(POLY_G4, r->prim[3])->y2 = r->y + r->quad[5] + 1;
    PS1_P(POLY_G4, r->prim[3])->x3 = r->x + r->quad[6] + 1;
    PS1_P(POLY_G4, r->prim[3])->y3 = r->y + r->quad[7] + 1;
    PS1_P(POLY_G4, r->prim[4])->x0 = r->x + r->quad[0] - 1;
    PS1_P(POLY_G4, r->prim[4])->y0 = r->y + r->quad[1] - 1;
    PS1_P(POLY_G4, r->prim[4])->x1 = r->x + r->quad[0];
    PS1_P(POLY_G4, r->prim[4])->y1 = r->y + r->quad[1];
    PS1_P(POLY_G4, r->prim[4])->x2 = r->x + r->quad[4] - 1;
    PS1_P(POLY_G4, r->prim[4])->y2 = r->y + r->quad[5] + 1;
    PS1_P(POLY_G4, r->prim[4])->x3 = r->x + r->quad[4];
    PS1_P(POLY_G4, r->prim[4])->y3 = r->y + r->quad[5];
    PS1_P(POLY_G4, r->prim[5])->x0 = r->x + r->quad[2];
    PS1_P(POLY_G4, r->prim[5])->y0 = r->y + r->quad[3];
    PS1_P(POLY_G4, r->prim[5])->x1 = r->x + r->quad[2] + 1;
    PS1_P(POLY_G4, r->prim[5])->y1 = r->y + r->quad[3] - 1;
    PS1_P(POLY_G4, r->prim[5])->x2 = r->x + r->quad[6];
    PS1_P(POLY_G4, r->prim[5])->y2 = r->y + r->quad[7];
    PS1_P(POLY_G4, r->prim[5])->x3 = r->x + r->quad[6] + 1;
    yv = r->y + r->quad[7] + 1;
    db_addr = D_80098934[0]; /* the asm loads the buffer pointer BEFORE the last vertex store (t8g r4: a primitive over the variable shows it) */
    PS1_P(POLY_G4, r->prim[5])->y3 = yv;
    addPrim(MOJI_LAYER_WORD(db_addr, r->layer), PS1_P(POLY_G4, r->prim[2]));
    addPrim(MOJI_LAYER_WORD(db_addr, r->layer), PS1_P(POLY_G4, r->prim[3]));
    addPrim(MOJI_LAYER_WORD(db_addr, r->layer), PS1_P(POLY_G4, r->prim[4]));
    addPrim(MOJI_LAYER_WORD(db_addr, r->layer), PS1_P(POLY_G4, r->prim[5]));
    PS1_P(POLY_F4, r->prim[0])->x0 = r->x + r->quad[0];
    PS1_P(POLY_F4, r->prim[0])->y0 = r->y + r->quad[1];
    PS1_P(POLY_F4, r->prim[0])->x1 = r->x + r->quad[2];
    PS1_P(POLY_F4, r->prim[0])->y1 = r->y + r->quad[3];
    PS1_P(POLY_F4, r->prim[0])->x2 = r->x + r->quad[4];
    PS1_P(POLY_F4, r->prim[0])->y2 = r->y + r->quad[5];
    PS1_P(POLY_F4, r->prim[0])->x3 = r->x + r->quad[6];
    PS1_P(POLY_F4, r->prim[0])->y3 = r->y + r->quad[7];
    addPrim(MOJI_LAYER_WORD(db_addr, r->layer), PS1_P(POLY_F4, r->prim[0]));
    {
    u32 at = *prim_ptr; /* this packet's own block: local-alloc then gives it s1, as the asm */
    DR_MODE *opaque = PS1_P(DR_MODE, at);
    *prim_ptr = at + 0xC;
    SetDrawMode(opaque, 0, 0, GetTPage(0, 0, 0x3C0, 0x100), NULL);
    db_addr = D_80098934[0];
    addPrim(MOJI_LAYER_WORD(db_addr, r->layer), opaque);
    }
    PS1_P(POLY_F4, r->prim[1])->x0 = r->x + r->quad[0];
    PS1_P(POLY_F4, r->prim[1])->y0 = r->y + r->quad[1];
    PS1_P(POLY_F4, r->prim[1])->x1 = r->x + r->quad[2];
    PS1_P(POLY_F4, r->prim[1])->y1 = r->y + r->quad[3];
    PS1_P(POLY_F4, r->prim[1])->x2 = r->x + r->quad[4];
    PS1_P(POLY_F4, r->prim[1])->y2 = r->y + r->quad[5];
    PS1_P(POLY_F4, r->prim[1])->x3 = r->x + r->quad[6];
    PS1_P(POLY_F4, r->prim[1])->y3 = r->y + r->quad[7];
    addPrim(MOJI_LAYER_WORD(db_addr, r->layer), PS1_P(POLY_F4, r->prim[1]));
    pp = *prim_ptr;
    *prim_ptr = pp + 0xC;
    mode = PS1_P(DR_MODE, pp);
    SetDrawMode(mode, 0, 0, GetTPage(0, 2, 0x3C0, 0x100), NULL);
    db_addr = D_80098934[0];
    addPrim(MOJI_LAYER_WORD(db_addr, r->layer), mode);
}
#undef MOJI_LAYER_WORD
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_8005ACA8);
#endif

/* A MojiDrawFn (the draw handler at 0x8008AAC4: D_8008AAC0[1]), the open/close animation of a window frame (b7D = the phase 0..2): phase 0 sets the frame to the whole 320 x 240 screen with the
 * bytes +0xB0..+0xB2 cleared, sets flags 0x14000000, saves flag bit 27 at +0x80 and sets it; phase 1 grows the three bytes +0xB0..+0xB2 by 8 a call (flag 0x10000000) until the
 * first reaches 0x80 (then flags 0x02000000 is set, bit 27 is restored from the saved word and the parse position moves on 3); phase 2 shrinks them by 8 and clears the flags
 * 0x06000000 when the first is zero. */
void Moji_sub_01_frame_anim(MojiSlot *m) {
    switch (m->b7D) {
    case 0:
        m->quad[2] = 0x140;
        m->quad[5] = 0xF0;
        m->quad[6] = 0x140;
        m->quad[7] = 0xF0;
        ((u8 *)m->prim)[0x18] = 0; /* PS1-layout: the byte at +0xB0 */
        ((u8 *)m->prim)[0x19] = 0;
        ((u8 *)m->prim)[0x1A] = 0;
        m->quad[0] = 0;
        m->quad[1] = 0;
        m->quad[3] = 0;
        m->quad[4] = 0;
        m->flags |= 0x14000000;
        m->saved80 = m->flags & 0x08000000;
        m->b7D++;
        m->flags |= 0x08000000;
        break;
    case 1:
        m->flags |= 0x10000000;
        ((u8 *)m->prim)[0x18] += 8;
        ((u8 *)m->prim)[0x19] += 8;
        ((u8 *)m->prim)[0x1A] += 8;
        if (((u8 *)m->prim)[0x18] == 0x80) {
            m->flags |= 0x12000000;
            m->flags = (m->flags & 0xF7FFFFFF) | m->saved80;
            m->b7D++;
            m->w6C += 3;
        }
        break;
    case 2:
        m->flags |= 0x10000000;
        ((u8 *)m->prim)[0x18] -= 8;
        ((u8 *)m->prim)[0x19] -= 8;
        ((u8 *)m->prim)[0x1A] -= 8;
        if (((u8 *)m->prim)[0x18] == 0) {
            m->flags &= 0xF9FFFFFF;
        }
        break;
    }
}

/* A MojiDrawFn (the draw handler at 0x8008AAE8: D_8008AAC0[10]), the flash of a window frame: one semi-transparent flat quad (prim[0], 0x18 bytes) with the colour bytes +0xB0..+0xB2 and the
 * corners quad[0..7] as they are (no window origin added) is linked into the layer's ordering table between two DR_MODEs (the texture page at 0x3C0, 0x100) that follow it:
 * the first is linked before the quad, the second after, so the quad is drawn between them (the second one has the transparency mode 2: GetTPage(0, 2, ..)).
 * FUNCTIONAL: the best C is 305 permuter points from the asm (the third link's display-buffer load: the asm loads the buffer pointer once for both of its table reads, the C either reloads
 * it or caches the symbol's address in a register); docs/hard-ptrorder.md. Equivalence test: src/pc/functest/func_8005B5D8.c. Proposed name Moji_sub_0A_frame_flash (sub-opcode 10 of the table D_8008AAC0,
 * as Moji_sub_01_frame_anim is sub-opcode 1; FUNCTIONAL: the func_ name stays until it matches). */
#ifdef NON_MATCHING
void func_8005B5D8(MojiSlot *r) {
    u32 *prim_ptr = (u32 *)MEMMAP_PTR(SCRATCHPAD(0x70));
    u32 p;
    u32 q;
    DR_MODE *mode;
    MojiDB *db;

    q = *prim_ptr;
    *prim_ptr = q + 0x18;
    r->prim[0] = q;
    PS1_P(u8, r->prim[0])[3] = 5;
    PS1_P(u8, r->prim[0])[7] = 0x28;
    PS1_P(u8, r->prim[0])[7] |= 2;
    PS1_P(u8, r->prim[0])[4] = ((u8 *)r->prim)[0x18]; /* PS1-layout: the byte at +0xB0 */
    PS1_P(u8, r->prim[0])[5] = ((u8 *)r->prim)[0x19];
    PS1_P(u8, r->prim[0])[6] = ((u8 *)r->prim)[0x1A];
    mode = PS1_P(DR_MODE, *prim_ptr);
    *prim_ptr = PS1_A(mode + 1);
    SetDrawMode(mode, 0, 0, GetTPage(0, 0, 0x3C0, 0x100), NULL);
    db = PS1_P(MojiDB, D_80098934[0]);
    addPrim(&db->ot[r->layer], mode);
    PS1_P(POLY_F4, r->prim[0])->x0 = r->quad[0];
    PS1_P(POLY_F4, r->prim[0])->y0 = r->quad[1];
    PS1_P(POLY_F4, r->prim[0])->x1 = r->quad[2];
    PS1_P(POLY_F4, r->prim[0])->y1 = r->quad[3];
    PS1_P(POLY_F4, r->prim[0])->x2 = r->quad[4];
    PS1_P(POLY_F4, r->prim[0])->y2 = r->quad[5];
    PS1_P(POLY_F4, r->prim[0])->x3 = r->quad[6];
    PS1_P(POLY_F4, r->prim[0])->y3 = r->quad[7];
    addPrim(&db->ot[r->layer], PS1_P(POLY_F4, r->prim[0]));
    p = *prim_ptr;
    *prim_ptr = p + 0xC;
    mode = PS1_P(DR_MODE, p);
    SetDrawMode(mode, 0, 0, GetTPage(0, 2, 0x3C0, 0x100), NULL);
    addPrim(&PS1_P(MojiDB, D_80098934[0])->ot[r->layer], mode);
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_8005B5D8);
#endif

/* The frame command's step (b7D = 0 then 2): at 0 it reads the half-size from the text (the byte after the command), skips the 3 bytes, sets the frame's half-width and half-height (+0xB4,
 * +0xB6), marks D_80098A58 (bit 0x200000) and fills the frame's four corners around the origin, the width and height in 12-pixel cells (+0x7E/+0x7F) past it; at 2 it changes the flags
 * word (sets 0x10000000, clears 0x06000000). Proposed name: Moji_frame_step.
 * FUNCTIONAL: 40 lines off (the original keeps the slot in a1 and reads b7D and w6C twice; src/pc/functest/func_8005B85C.c). The accesses are in the asm's order, every read at the
 * asm's load point (D_80098A58 is read once before the half-size stores and stored after them; the half-widths and heights are read again, with the cell counts, between the corner stores),
 * so that a slot placed over D_80098A58 behaves as in the original. */
#ifdef NON_MATCHING
void func_8005B85C(MojiSlot *slot) {
    switch (slot->b7D) {
    case 0: {
        u32 t, gp;
        s32 hw0, hh0, hw1, hh1, hw2, hh2, hw3, hh3, wc0, hc0, wc1, hc1;

        slot->b7D += 2;
        slot->flags |= 0x06000000;
        PS1_ORDER();
        t = PS1_P(u8, slot->w6C)[2];
        PS1_ORDER();
        slot->w6C += 3;
        PS1_ORDER();
        gp = D_80098A58;
        PS1_ORDER();
        slot->hB6 = t;
        slot->hB4 = t;
        PS1_ORDER();
        hw0 = slot->hB4;
        PS1_ORDER();
        D_80098A58 = gp | 0x200000;
        PS1_ORDER();
        hh0 = slot->hB6;
        wc0 = slot->wcells;
        PS1_ORDER();
        slot->quad[0] = -hw0;
        PS1_ORDER();
        slot->quad[1] = -hh0;
        PS1_ORDER();
        hw1 = slot->hB4;
        hh1 = slot->hB6;
        PS1_ORDER();
        slot->quad[2] = hw1 + wc0 * 0xC;
        PS1_ORDER();
        hw2 = slot->hB4;
        PS1_ORDER();
        slot->quad[3] = -hh1;
        PS1_ORDER();
        hc0 = slot->hcells;
        PS1_ORDER();
        slot->quad[4] = -hw2;
        PS1_ORDER();
        hh2 = slot->hB6;
        wc1 = slot->wcells;
        PS1_ORDER();
        slot->quad[5] = hh2 + hc0 * 0xC;
        PS1_ORDER();
        hw3 = slot->hB4;
        hc1 = slot->hcells;
        PS1_ORDER();
        slot->quad[6] = hw3 + wc1 * 0xC;
        PS1_ORDER();
        hh3 = slot->hB6;
        PS1_ORDER();
        slot->quad[7] = hh3 + hc1 * 0xC;
        return;
    }
    case 2:
        slot->flags = (slot->flags | 0x10000000) & 0xF9FFFFFF;
        return;
    }
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_8005B85C);
#endif

/* A second copy of Moji_sub_00_frame_unfold (the message window's open/close animation step): its asm is the same instruction for instruction (the same 772 bytes, only the labels differ), so it is
 * the same C. It is one more entry of the draw-handler table of the window frames, which the START list's choice 12 reaches (DOWN, DOWN, LEFT, CROSS in START-L2-CROSS, with the scene flag 0x53D set). */
void Moji_sub_08_frame_unfold(MojiSlot *m) {
    switch (m->b7D) {
    case 0:
        m->step85 = 8;
        m->flags |= 0x14000000;
        m->saved80 = m->flags & 0x08000000;
        m->flags |= 0x08000000;
        {
            s32 margin = PS1_P(u8, m->w6C)[2];

            /* NEEDED: hcells is reread; cached in a local: 62 differing lines, 772 -> 688 B. */
            m->b7D++;
            m->quad[1] = m->hcells * 6;
            m->hB4 = margin;
            m->quad[3] = m->hcells * 6;
            m->quad[5] = m->hcells * 6;
            m->quad[7] = m->hcells * 6;
            /* NEEDED: hB4 is reread; cached in a local: 62 differing lines, 772 -> 736 B. */
            m->quad[0] = -m->hB4;
            m->hB6 = margin;
            /* NEEDED: wcells is reread; cached in a local: 51 differing lines, 772 -> 736 B. */
            m->quad[2] = m->hB4 + m->wcells * 12;
            m->quad[4] = -m->hB4;
            m->quad[6] = m->hB4 + m->wcells * 12;
        }
        break;
    case 1: {
        s16 y; /* NEEDED: as s32, 1 differing line */

        /* NEEDED: step85 is reread; cached in a local: 32 differing lines, 772 -> 752 B. */
        m->flags |= 0x10000000;
        m->quad[1] -= m->step85;
        m->quad[3] -= m->step85;
        m->quad[5] += m->step85;
        m->quad[7] += m->step85;
        /* NEEDED: hB6 is reread; cached in a local: 36 differing lines, 772 -> 752 B. */
        y = m->y;
        if (y + m->quad[1] <= y - m->hB6) {
            D_80098A58 |= 0x200000;
            m->quad[0] = -m->hB4;
            m->quad[1] = -m->hB6;
            m->quad[3] = -m->hB6;
            m->quad[4] = -m->hB4;
            m->flags |= 0x12000000;
            m->flags = (m->flags & 0xF7FFFFFF) | m->saved80;
            m->w6C += 3;
            m->quad[2] = m->hB4 + m->wcells * 12;
            m->quad[5] = m->hB6 + m->hcells * 12;
            m->quad[6] = m->hB4 + m->wcells * 12;
            m->quad[7] = m->hB6 + m->hcells * 12;
            m->b7D++;
        }
        break;
    }
    case 2:
        m->flags |= 0x10000000;
        m->quad[1] += m->step85;
        m->quad[3] += m->step85;
        m->quad[5] -= m->step85;
        m->quad[7] -= m->step85;
        if (m->quad[1] > m->quad[5]) {
            m->flags &= 0xF9FFFFFF;
        }
        break;
    }
}

extern u16 D_80098912[]; /* the card screens' mode word (func_800665FC's argument); [] for absolute addressing */

/* Draws the stretch of text of a slot (func_8005ACA8) with the end index (+0x7C) set to 0 when the card screens' mode is 1 and to 4 otherwise, and
 * leaves it at 7. */
void func_8005BC90(MojiSlot *slot) {
    if (D_80098912[0] == 1) {
        slot->endIdx = 0;
    } else {
        slot->endIdx = 4;
    }
    func_8005ACA8(slot);
    slot->endIdx = 7;
}

#ifdef NON_MATCHING
/* FUNCTIONAL: 51 differing lines, 552 / 556 B; initial allocation registers and gradient loop base/constant scheduling differ.
 * Equivalence test: src/pc/functest/func_8005BCE4.c. */
extern u8 D_80097F6C[]; /* 6 bytes per entry: two RGB triples */
extern u8 D_80097F79[], D_80097F7A[], D_80097F7B[]; /* the table at D_80097F78: 4 gradient intensities per quad, one per vertex (only these three addresses are symbols) */

#define MOJI_PRIM_PTR ((u32 *)MEMMAP_PTR(SCRATCHPAD(0x70)))
/* A byte of the primitive whose address is the slot word w, at the offset off (POLY_F4/POLY_G4: +3 the length, +4..6 the colour, +7 the code, +0xC, +0x14,
 * +0x1C the next vertices' colours). The asm stores these as bytes through a pointer it loads from the slot each time, and the pointer need not be aligned
 * (a colour store may land on the slot's own pointer word, and the next store then follows the changed pointer), so no primitive struct is formed
 * here: the byte lvalue is always defined, and a char store forces the reload of the slot word as the asm does. */
#define MOJI_PB(w, off) (PS1_P(u8, (w))[(off)])

/* Builds the primitives of a window background in the primitive buffer (scratchpad +0x70 is its write pointer): two 0x18-byte flat quads (+0x98, +0x9C;
 * code 0x28 with the semi-transparent bit, the colour entry `colour` of the table at D_80097F6C) and four 0x24-byte gradient quads (+0xA0..+0xAC; code
 * 0x38, the intensities 4 per quad from the table at D_80097F78). */
void func_8005BCE4(MojiSlot *slot, s32 colour) {
    u32 p;
    typedef struct { u8 a, b, c, d; } Gradient;
    PS1_LAYOUT(Gradient, 4);
    Gradient *gradient = (Gradient *)(D_80097F6C + 12); /* four gradient records follow the two RGB pairs */

    s32 i;

    p = *MOJI_PRIM_PTR;
    *MOJI_PRIM_PTR = p + 0x18;
    slot->prim[0] = p;
    *MOJI_PRIM_PTR = p + 0x30;
    slot->prim[1] = p + 0x18;
    MOJI_PB(slot->prim[0], 3) = 5;
    MOJI_PB(slot->prim[0], 7) = 0x28;
    MOJI_PB(slot->prim[0], 7) |= 2;
    MOJI_PB(slot->prim[0], 4) = D_80097F6C[colour * 6];
    MOJI_PB(slot->prim[0], 5) = D_80097F6C[colour * 6 + 1];
    MOJI_PB(slot->prim[0], 6) = D_80097F6C[colour * 6 + 2];
    MOJI_PB(slot->prim[1], 3) = 5;
    MOJI_PB(slot->prim[1], 7) = 0x28;
    MOJI_PB(slot->prim[1], 7) |= 2;
    MOJI_PB(slot->prim[1], 4) = D_80097F6C[colour * 6 + 3];
    MOJI_PB(slot->prim[1], 5) = D_80097F6C[colour * 6 + 4];
    MOJI_PB(slot->prim[1], 6) = D_80097F6C[colour * 6 + 5];
    for (i = 0; i < 4; i++) {
        p = *MOJI_PRIM_PTR;
        *MOJI_PRIM_PTR = p + 0x24;
        slot->prim[2 + i] = p;
        MOJI_PB(p, 3) = 8; /* the allocated pointer, kept for this store */
        MOJI_PB(slot->prim[2 + i], 7) = 0x38;
        MOJI_PB(slot->prim[2 + i], 4) = gradient[i].a;
        MOJI_PB(slot->prim[2 + i], 5) = gradient[i].a;
        MOJI_PB(slot->prim[2 + i], 6) = gradient[i].a;
        MOJI_PB(slot->prim[2 + i], 0xC) = gradient[i].b;
        MOJI_PB(slot->prim[2 + i], 0xD) = gradient[i].b;
        MOJI_PB(slot->prim[2 + i], 0xE) = gradient[i].b;
        MOJI_PB(slot->prim[2 + i], 0x14) = gradient[i].c;
        MOJI_PB(slot->prim[2 + i], 0x15) = gradient[i].c;
        MOJI_PB(slot->prim[2 + i], 0x16) = gradient[i].c;
        MOJI_PB(slot->prim[2 + i], 0x1C) = gradient[i].d;
        MOJI_PB(slot->prim[2 + i], 0x1D) = gradient[i].d;
        MOJI_PB(slot->prim[2 + i], 0x1E) = gradient[i].d;
    }
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_8005BCE4);
#endif

extern u32 D_8008AF24[]; /* the six decimal places, 100000 down to 1 */
extern u8 D_8008AF3C[];  /* the blank glyph of a leading zero, by mode */
extern u8 D_8008D028[];  /* glyph per digit */
extern s32 D_800986F0;   /* set once a non-zero digit has been written (the leading-zero state) */

/* Writes `value` as six decimal glyph codes at the text address `dst` (dst..dst+5, the place values 100000 down to 1 of D_8008AF24), then one more glyph, the code of the digit 0, at
 * dst+6. A leading zero (no non-zero digit written yet) is the blank glyph D_8008AF3C[mode] instead of a digit glyph; `mode` is 0 in the one call of the message commands seen so far.
 * D_800986F0 is the "a digit has been written" state: it is set at the first non-zero digit and cleared at the end, so it is 0 on return. Only the message-command number fields call it
 * (Moji_draw_BA_copy_game_word and four other asm commands). Matching form: the constant 1 is a named local, `written`, set once and used for the compare and the store
 * (named const local, user 2026-11-01; `const` moves its load, so it is plain `s32`). */
void Moji_write_number(s32 mode, u32 value, s32 dst) {
    s32 written = 1; /* the "a digit has been written" value; not const: the asm keeps it in its own register ahead of the loop (const moves its load) */
    u8 *p;
    u32 *place;
    u32 digit;

    place = D_8008AF24;
    p = PS1_P(u8, dst);
    do {
        digit = value / *place;
        if (D_800986F0 == written || digit != 0) {
            *p = D_8008D028[digit];
            D_800986F0 = written;
        } else {
            *p = D_8008AF3C[mode];
        }
        value = value % *place;
        place++;
        p++;
    } while (place < D_8008AF24 + 6);
    D_800986F0 = 0;
    PS1_P(u8, dst)[6] = D_8008D028[0];
}

/* Converts a 30 Hz frame count to five timer glyphs, written in this order: out[6] the frame within
 * the tenth ((frames % 3) * 3), out[5] the tenths, out[3] and out[2] the seconds' units and tens, out[0] the minutes' units. The one
 * local idx holds each table index in turn, each fully used before the next (mainrule1 ruling, 2026-11-02). */
void Timer_write_glyphs(u32 frames, u8 *out) {
    u32 idx;

    /* PS1-layout: the glyph positions are +6, +5, +3, +2, +0 of a text buffer. */
    idx = (frames % 3) * 3;
    out[6] = D_8008D028[idx];
    idx = (frames % 30) / 3;
    out[5] = D_8008D028[idx];
    idx = (frames / 30) % 10;
    out[3] = D_8008D028[idx];
    idx = ((frames / 30) % 60) / 10;
    out[2] = D_8008D028[idx];
    idx = ((frames / 30) / 60) % 10;
    out[0] = D_8008D028[idx];
}

/* Writes the two glyph bytes of a number below 100 to out[0] (tens) and out[1] (units) through the digit table D_8008D028; a tens glyph that is the glyph of 0 becomes 0x4F (which glyph that is was not read; it replaces a leading zero). */
void func_8005C0E4(u32 value, u8 *out) {
    out[0] = D_8008D028[value / 10]; /* PS1-layout: the two-byte output */
    out[1] = D_8008D028[value % 10]; /* PS1-layout */
    if (out[0] == D_8008D028[0]) { /* PS1-layout */
        out[0] = 0x4F; /* PS1-layout */
    }
}

extern u16 D_8008AF40[];
/* Starts a message of the stage text starter func_8005382C in a message slot (arguments: the table row kind, the mode, a value, the slot): the halfword D_8008AF40[kind]
 * selects the text in the address table D_8008CACC (mode 0: the entry after it, and the byte D_80098830 gets the value; mode 1: two after, and the word D_80098AF4 gets the value;
 * mode 2: the entry itself); the text is started with the entry 0xFF (the text itself). Any other mode does nothing. The stage door/object handler of st00 calls it with kind 2.
 * mode is a u32 on purpose: as an s32 the switch gets a range test (slti) and the function is 212 bytes instead of 200. */
void func_8005C150(s32 kind, u32 mode, u32 arg, s32 slot) {
    switch (mode) {
    case 0:
        D_80098830 = arg;
        func_8005382C(slot, D_8008CACC[D_8008AF40[kind] + 1], 0xFF);
        break;
    case 1:
        D_80098AF4 = arg;
        func_8005382C(slot, D_8008CACC[D_8008AF40[kind] + 2], 0xFF);
        break;
    case 2:
        func_8005382C(slot, D_8008CACC[D_8008AF40[kind]], 0xFF);
        break;
    }
}

/* Sets the byte D_80098830. */
void func_8005C218(s32 value) {
    D_80098830 = value;
}


/* Sets the word D_80098AF4. */
void func_8005C224(s32 value) {
    D_80098AF4 = value;
}

/* Sets the word D_800989E0. */
void func_8005C230(s32 value) {
    D_800989E0 = value;
}

/* Sets the word D_800989EC. */
void func_8005C23C(s32 value) {
    D_800989EC[0] = value;
}


/* Sets the byte D_800989D4. */
void func_8005C24C(s32 value) {
    D_800989D4 = value;
}

/* The HUD block: six 0x24-byte records (func_8005C2B8); D_800BBD9C is record 1. */
typedef struct {
    u8 flags; /* bit 0 = update, bit 1 = draw */
    u8 pad1[7];
    s8 frame;    /* 0x08: record 0: the blink frame, 0..11 (func_8005C9BC) */
    s8 steps;    /* 0x09: record 0: the steps left of the gauge's open/close animation */
    u8 padA[2];
    u8 blink;    /* 0x0C: record 0: draw the blink sprite (1: once) */
    u8 gauge;    /* 0x0D: record 0: the gauge state: 0 closed, 1 open, 2 opening, 3 closing */
    u8 own_pos; /* set: the draw routines use x, y; clear: their default place */
    u8 close_inhibit; /* 0x0F: func_8005D528 leaves the gauge open when this byte is 1. */
    u8 pad10[4];
    s16 x, y;
    u8 pad3[4];
    s16 count0, count1; /* the first record's two countdowns */
    u8 pad4[4];
} HudRec;
PS1_LAYOUT(HudRec, 0x24);
/* The same 0x24 bytes as the rows that Hud_row_take takes (2..4) and func_8005D844 sets up (5) write them. */
typedef struct {
    s8 mode;      /* 0x00: 0 free, 3 taken */
    u8 pad1[0xB];
    u8 bC;        /* 0x0C */
    u8 bD;        /* 0x0D */
    u8 pad2[2];
    s32 w10;      /* 0x10 */
    u8 pad3[4];
    s16 h18, h1A; /* 0x18, 0x1A */
    u8 pad4[4];
    u32 obj;      /* 0x20: the PS1 address of the row's object */
} HudRow;
PS1_LAYOUT(HudRow, 0x24);
typedef union {
    HudRec rec[6]; /* 0, 1, the three rows 2..4, 5 */
    HudRow row[6]; /* the same records as rows */
} Hud;
PS1_LAYOUT(Hud, 0xD8);
extern Hud D_800BBD78[]; /* one block; an incomplete array keeps the absolute addressing and passes it as an address */
extern u8 D_800BBD9C[]; /* extent unknown; an incomplete array preserves absolute addressing */
extern s32 D_80098AF0, D_8009800C, D_80098008, D_8009801C;

/* Resets a state block: clears the range D_800BBD78 .. +0xD4 (func_800177CC), sets the bytes D_800BBD78[0] and D_800BBD9C[0] to 3 and D_8009800C to 5, and
 * zeroes D_80098AF0, the first byte of Scene_work, D_80098008 and D_8009801C. */
void func_8005C258(void) {
    func_800177CC((u8 *)D_800BBD78, (u8 *)D_800BBD78 + 0xD4); /* PS1-layout: a 0xD8-byte state block */
    D_800BBD78[0].rec[0].flags = 3;
    D_800BBD9C[0] = 3;
    D_80098AF0 = 0;
    D_8009800C = 5;
    D_800C4C48[0] = 0;
    D_80098008 = 0;
    D_8009801C = 0;
}

extern u32 D_80098B18;

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked against the asm by hand and by make nonmatching-check; the title-rung RAM compare (M7) is pending. Has a
 * jump table (the switch on D_8009800C). */
extern s32 D_80098010, D_80098014, D_80098018;
extern s8 D_800B5321[];

/* Record i of the HUD block D_800BBD78 and its fields. */
#define HREC(i) (&D_800BBD78[0].rec[i])
#define H_VIS(i) (HREC(i)->own_pos)
#define H_X(i) (HREC(i)->x)
#define H_Y(i) (HREC(i)->y)

/* Sets the six records' x positions during a slide: record 1 at 0x118 + a, 2..4 at 0x120 + a, record 0 at 8 - a, record 5 at -a (a = the
 * step), D_80098014 follows record 0. */
#define HUD_SLIDE(a)              \
    H_X(1) = (a) + 0x118;         \
    H_X(2) = (a) + 0x120;         \
    H_X(3) = (a) + 0x120;         \
    H_X(4) = (a) + 0x120;         \
    H_X(0) = 8 - (a);             \
    H_X(5) = -(a);                \
    D_80098014 = 8 - (a)

/* The HUD's slide-out / slide-in state machine (D_8009800C). 0 (and 6 and beyond) gives the six records their own positions (+0xE set) at their
 * resting places and starts the slide out; 1 moves them off the screen, 8 pixels a step for 10 steps (records 0 and 5 to the left, 1..4 to the
 * right), then 2; 2 holds them there and returns at once; 3 sets the off-screen positions and starts the slide in; 4 moves them back over 10
 * steps, then 5; 5 clears the +0xE bytes (the draw routines use their default places) and D_8009801C. A change of the scene byte D_800C4C48
 * restarts it: at 3 (slide in) when the old value D_80098008 was nonzero, else at 0 (slide out). Counts the two first-record countdowns down,
 * clears D_80098B18, then (not in state 2) runs the update / draw routines of the records that ask for them (record 1's draw only while
 * D_800B5321 is nonzero). */
void func_8005C2B8(void) {
    s32 a;
    u32 i;

    func_8005C868(D_800BBD9C);
    if (D_800BBD78[0].rec[0].count0 > 0) {
        D_800BBD78[0].rec[0].count0 -= 1;
    }
    if (D_800BBD78[0].rec[0].count1 > 0) {
        D_800BBD78[0].rec[0].count1 -= 1;
    }
    D_80098B18 = 0;
    if (D_80098008 != D_800C4C48[0]) {
        if (D_80098008 != 0) {
            D_8009800C = 3;
        } else {
            D_8009800C = 0;
        }
    }
    D_80098008 = D_800C4C48[0];
    switch (D_8009800C) {
    case 0:
    default:
        D_80098010 = 10;
        H_VIS(0) = 1;
        H_VIS(1) = 1;
        H_VIS(2) = 1;
        H_VIS(3) = 1;
        H_VIS(4) = 1;
        H_VIS(5) = 1;
        H_X(0) = 8;
        H_Y(0) = 0x88;
        H_X(1) = 0x118;
        H_Y(1) = 0xBE;
        H_Y(2) = 0x10;
        H_Y(3) = 0x10;
        H_Y(4) = 0x10;
        H_Y(5) = 0x18;
        D_80098014 = 8;
        D_8009800C = 1;
        H_X(2) = 0x120;
        H_X(3) = 0x120;
        H_X(4) = 0x120;
        H_X(5) = 0;
        D_80098018 = 0x60;
        D_8009801C = 1;
        break;
    case 1:
        if (D_80098010-- != 0) {
            a = (10 - D_80098010) * 8;
            HUD_SLIDE(a);
        } else {
            D_8009800C = 2;
        }
        break;
    case 2:
        return;
    case 3:
        D_80098010 = 10;
        D_8009800C = 4;
        H_VIS(0) = 1;
        H_VIS(1) = 1;
        H_VIS(2) = 1;
        H_VIS(3) = 1;
        H_VIS(4) = 1;
        H_VIS(5) = 1;
        H_Y(0) = 0x88;
        H_X(1) = 0x168;
        H_Y(1) = 0xBE;
        H_Y(2) = 0x10;
        H_Y(3) = 0x10;
        H_Y(4) = 0x10;
        H_X(5) = -0x50;
        H_X(0) = -0x48;
        H_X(2) = 0x170;
        H_X(3) = 0x170;
        H_X(4) = 0x170;
        H_Y(5) = 0x18;
        D_80098014 = -0x48;
        break;
    case 4:
        if (D_80098010-- != 0) {
            a = D_80098010 * 8;
            HUD_SLIDE(a);
        } else {
            D_8009800C = 5;
        }
        break;
    case 5:
        H_VIS(0) = 0;
        H_VIS(1) = 0;
        H_VIS(2) = 0;
        H_VIS(3) = 0;
        H_VIS(4) = 0;
        H_VIS(5) = 0;
        D_8009801C = 0;
        break;
    }
    if (HREC(0)->flags & 1) {
        func_8005C720((u8 *)HREC(0));
    }
    if (HREC(0)->flags & 2) {
        func_8005C9BC((u8 *)HREC(0));
    }
    if (D_800B5321[0] != 0 && (HREC(1)->flags & 2)) {
        func_8005CCF4((u8 *)HREC(1));
    }
    for (i = 0; i < 3; i++) {
        if (D_800BBD78[0].rec[2 + i].flags & 1) {
            func_8005C978((u8 *)&D_800BBD78[0].rec[2 + i]);
        }
        if (D_800BBD78[0].rec[2 + i].flags & 2) {
            func_8005CEFC((u8 *)&D_800BBD78[0].rec[2 + i]);
        }
    }
    if (HREC(5)->flags & 2) {
        func_8005D0FC((u8 *)HREC(5));
    }
}

#undef HREC
#undef H_VIS
#undef H_X
#undef H_Y
#undef HUD_SLIDE
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_8005C2B8);
#endif

extern u32 D_8008D7B4[]; /* handler table, indexed by the record's state byte (+4) (C1 code addresses) */
typedef void RecFn(u8 *);

/* Calls the handler that D_8008D7B4 holds for the record's state byte (+4), with the record. */
void func_8005C720(u8 *rec) {
    PS1_FN(RecFn, D_8008D7B4[rec[4]])(rec);
}

/* Idle timer of the actor record rec (menu cursor): while its flag byte +0xF is clear and its kind (+0xD) is 1 or 2, counts the frames (u16 at
 * +0x18), the frames the control is held (+0xA, reset when the byte +0xC is 0) and the frames Player_work's two position pairs stay equal
 * (+0xB); past 0x96 frames, 0x5A frames still, or 0x3C of both, it runs func_8005D528 (which takes no argument). */
void func_8005C75C(u8 *rec) {
    u8 *player;

    if (rec[0xF] == 0) {
        player = D_800B51B0;
        if ((u32)(rec[0xD] - 1) < 2) {
            *(u16 *)(rec + 0x18) += 1; /* PS1-layout */
            if (rec[0xC] != 0) {
                rec[0xA]++;
            } else {
                rec[0xA] = 0;
            }
            if (*(s32 *)(player + 0x14) == *(s32 *)(player + 0x2C) && *(s16 *)(player + 0x18) == *(s16 *)(player + 0x30)) {
                rec[0xB]++;
            } else {
                rec[0xB] = 0;
            }
        }
        if (*(s16 *)(rec + 0x18) >= 0x96 || (s8)rec[0xB] >= 0x5A || ((s8)rec[0xA] >= 0x3C && (s8)rec[0xB] >= 0x3C)) {
            func_8005D528();
        }
    }
}

/* Does nothing. */
void func_8005C858(u8 *rec) {
}

/* Does nothing. */
void func_8005C860(u8 *rec) {
}

extern u32 D_8008D7C0[]; /* handler table, indexed by the record's state byte (+4) (C1 code addresses) */

/* Calls the handler that D_8008D7C0 holds for the record's state byte (+4), with the record. */
void func_8005C868(u8 *rec) {
    PS1_FN(RecFn, D_8008D7C0[rec[4]])(rec);
}

extern s8 D_800B5321[]; /* Player_work + 0x171, the symbol the original reaches it by (lui-addressed, so []) */
extern s16 D_800B56B2[]; /* a player-work halfword (outside the gp window: [] keeps lui addressing) */

/* MATCHING (m7-swfix20; was FUNCTIONAL, 37 differing lines in place, 236 vs 212 B): Player_work held in one PL_WORK pointer local (the
 * original reaches +0x171 from it at the store, not from a separate address), `step` an s32 (an s16
 * re-narrows it), and the store's index shifted (`<< 3`: `* 8` swaps the operands of its addu, 1 differing line). Equivalence test
 * src/pc/functest/func_8005C8A4.c (kept). */
/* Menu repeat step for the actor record rec (byte +0xF counts frames): when the active player record (index at Player_work +0x171, which
 * must be 1) has a nonzero step from func_80037604, the counter advances and, at its limit (0x11, or 0 when the record's byte +0x4F5 is 7),
 * restarts and stores the step in the record's halfword at +0x4FA. */
void func_8005C8A4(u8 *rec) {
    PL_WORK *pl = (PL_WORK *)D_800B51B0;
    s32 step;
    s32 limit;
    s32 who;

    step = func_80037604((u8 *)pl, 1);
    who = D_800B5321[0];
    limit = -(*((s8 *)pl + who * 8 + 0x4F5) != 7) & 0x11; /* PS1-layout: per-player bytes 8 apart */
    if (who == 1) {
        if (D_800B56B2[0] == 0) {
            if (step < 2) {
                return;
            }
        } else if (step <= 0) {
            return;
        }
        rec[0xF]++; /* PS1-layout */
        if (rec[0xF] >= limit) { /* PS1-layout */
            rec[0xF] = 0; /* PS1-layout */
            *(s16 *)((u8 *)pl + ((u32)(s32)pl->f171 << 3) + 0x4FA) = step; /* PS1-layout: per-player halfwords 8 apart */
        }
    }
}

typedef void HudRowFn(u8 *row);
extern u32 D_8008D7C4[]; /* per kind (byte +4 of a HUD record): PS1 code address of its update routine; the table holds one entry (kind 0: func_8005C9B4), the data after it is another table */

/* The update of a HUD record (called by func_8005C2B8 for the records 2..4 with bit 0 of the first byte set): hands the record to the routine that its byte +4 names in D_8008D7C4 (only kind 0 exists). */
void func_8005C978(u8 *rec) {
    PS1_FN(HudRowFn, D_8008D7C4[rec[4]])(rec); /* PS1-layout: the kind byte +4 */
}

/* Does nothing (the entry of D_8008D7C4, called through HudRowFn with the record, which it ignores). */
void func_8005C9B4(u8 *unused_row) {
    (void)unused_row;
}

void func_8005D298(u8 *rec, s32 x, s32 y, u32 size);

extern u8 D_80098020[], D_8008D7C8[], D_8009802C[]; /* per frame / per step index tables */
typedef struct {
    u8 b00[8];
    u16 size; /* 0x08: the size word handed with the sprite */
    u8 b0A[0x0A];
} HudSprite; /* a sprite record (0x14 bytes) */
typedef struct {
    HudSprite spr[5];
} HudGaugeBlk; /* a gauge block: five sprite records (100 bytes) */
extern HudGaugeBlk D_8008D37C[];
extern u8 D_8008D570[], D_8008D5E8[], D_8008D5FC[]; /* sprite records (PS1-layout, 0x14 bytes each; the gauge blocks are 5 of them, 100 bytes apart) */

/* Draws the HUD life gauge of `obj` (a HudRec) each frame: sets bit 0 of D_80098B18, steps the frame (+8) and draws its sprite while
 * +0xC is set, picks the gauge block from the state +0xD (counting +9 down through D_8008D7C8 / D_8009802C), draws the block's
 * sprites around D_800B5260 >> 4 and then the fill of D_800B521E (one D_8008D5E8 per 16 units, a D_8008D5FC for the rest).
 * Called by func_8005C2B8 when its record's flag bit 1 is set. */
void func_8005C9BC(u8 *obj) {
    HudRec *rec = (HudRec *)obj;
    s32 x, y, block, top, low_y, units, remainder, i;

    D_80098B18 |= 1;
    if (rec->own_pos != 0) {
        x = rec->x;
        y = rec->y;
    } else {
        x = 8;
        y = 0x88;
    }
    rec->frame++;
    if (rec->frame >= 0xC) {
        rec->frame = 0;
    }
    if (rec->blink != 0) {
        func_8005D298(D_8008D570 + D_80098020[rec->frame] * 20, x, y, 0);
    }
    if (rec->blink == 1) {
        rec->blink = 0;
    }
    switch (rec->gauge) {
    case 0:
    default:
        block = 0;
        break;
    case 1:
        block = 4;
        break;
    case 2:
        block = D_8008D7C8[rec->steps];
        if (--rec->steps == 0) {
            rec->gauge = 1;
        }
        break;
    case 3:
        block = D_8009802C[rec->steps];
        if (--rec->steps == 0) {
            rec->gauge = 0;
        }
        break;
    }
    top = ((s16)D_800B5260[0] >> 4) * 5 - 10;
    low_y = (s16)(y - top); /* NEEDED: the asm sign-extends the difference (without the cast: 42 differing lines, 824 -> 816 B) */
    func_8005D298((u8 *)&D_8008D37C[block].spr[0], (s16)x, low_y, 0);
    func_8005D298((u8 *)&D_8008D37C[block].spr[2], (s16)x, (s16)y, 0);
    func_8005D298((u8 *)&D_8008D37C[block].spr[1], (s16)x, low_y, (u16)(D_8008D37C[block].spr[1].size | ((u32)top << 8)));
    func_8005D298((u8 *)&D_8008D37C[block].spr[3], (s16)x, (s16)y, 0);
    if (D_800B521E[0] > 0) {
        units = D_800B521E[0] >> 4;
        remainder = D_800B521E[0] - units * 16;
        for (i = 0; (u32)i < (u32)units; i++) {
            func_8005D298(D_8008D5E8, (s16)x, (s16)(y - i * 5), 0);
        }
        if (remainder != 0) {
            func_8005D298(D_8008D5FC, x, (s16)(y - units * 5), 0);
        }
    }
    func_8005D298((u8 *)&D_8008D37C[block].spr[4], x, (s16)(y - top), (((top + 0x10) << 8) | 0x10) & 0xFF10);
}

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked by the native test src/pc/functest/func_8005CCF4.c (pc_functest, through the production func_8005D298). Matching: 64 differing lines (address-resolved, docs/hard-m7-frc3.md) at 504 vs 520 bytes with the original 0x38 frame (m7-frc3: a 25 minute farm permuter run from 1480 reached 790 only with a narrow `short` copy of x, a refused form; docs/hard-m7-frc3.md); the asm keeps a second copy of x in s3 for every call but the last and the player block's address in s0 across the first call, which no form tried reproduced. */
extern u32 D_80089EAC[]; /* table of addresses of s16 arrays (C1); extent unknown */
extern u8 D_80089A8C[]; /* 12-byte records, the shift at +0 */
extern u8 D_8008D610[], D_8008D624[], D_8008D638[], D_8008D660[], D_8008D674[]; /* sprite records (PS1-layout, 0x14 bytes each) */
extern u16 D_8008D640[], D_8008D668[];

/* The twin of func_8005C9BC for a second gauge of the HUD record `rec` (+0xE set: the position is at +0x14, +0x16, else (0x118, 0xBE); +0xD set: +0x1A is
 * added to y): sets bit 1 of D_80098B18, draws D_8008D610, then, from Player_work (+0x170 selects the record,
 * its byte +0x4F5 the entry of D_80089EAC's table, its halfword +0x4FA the second quantity) the filled part of the bar: D_8008D638 and its successor for the
 * remainder, D_8008D660 for the value, D_8008D674 when the entry is 0x7FFF; and D_8008D624 at the end. */
void func_8005CCF4(u8 *arg0) {
    s32 unused[2]; /* Original sibling: func_80062118 (same file, the same 0x38 frame) leaves exactly sp+0x10..0x17 unused,
                    * this function's slot; the twin func_8005C9BC leaves it unused too. */
    s32 x, y, h, v, x2;
    s32 i, r, t, sh;
    u8 *p;
    PL_WORK *pl = (PL_WORK *)D_800B51B0;
    s32 top;
    extern u32 D_80098B18;

    D_80098B18 |= 2;
    x = 0x118;
    if (arg0[0xE] != 0) {
        x = *(s16 *)(arg0 + 0x14); /* PS1-layout */
        y = *(s16 *)(arg0 + 0x16);
    } else {
        y = 0xBE;
    }
    h = 0;
    if (arg0[0xD] != 0) {
        h = *(s16 *)(arg0 + 0x1A);
    }
    x2 = x;
    func_8005D298(D_8008D610, x2, y, 0);
    i = pl->f170;
    p = (u8 *)pl + i * 8; /* PS1-layout: per-player bytes 8 apart */
    v = PS1_P(s16, D_80089EAC[i])[(s8)p[0x4F5] * 4 + 1];
    sh = D_80089A8C[i * 12];
    t = *(s16 *)(p + 0x4FA) - 1;
    r = (s32)((u32)(t + ((1 << sh) >> 16)) << 16) >> sh;
    if (v == 0x7FFF) {
        func_8005D298(D_8008D674, x2, (s16)(y + h), 0);
    } else {
        v = (s32)((u32)v << 16) >> sh;
        if (r != 0) {
            top = (y + h) - r;
            func_8005D298(D_8008D638, x2, (s16)(top + 1), (u16)(D_8008D640[0] | ((u32)(r - 1) << 8)));
            func_8005D298(D_8008D638 + 0x14, x2, (s16)top, 0);
        }
        func_8005D298(D_8008D660, x2, (s16)((y + h) - v), (u16)(D_8008D668[0] | ((u32)v << 8)));
    }
    func_8005D298(D_8008D624, x, (s16)((y + h) - v), 0);
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_8005CCF4);
#endif

extern u8 D_8008D688[], D_8008D6BA[], D_8008D6CE[], D_8008D6E2[]; /* sprite records (PS1-layout, 0x14 bytes each; 5 per block, 100 bytes a block) and the 16-bit words after them */
void func_8005D39C(u8 *rec, s32 x, s32 y, u32 size, u32 extra);

/* Draws the bar of a HUD record (called by func_8005C2B8 for the records 2..4 with bit 1 set; PS1-layout: +0xC the scale shift in the high nibble and the
 * sprite block 0..n in the low one, +0xD set: +0x18/+0x1A offset the position, +0xE set: the position is at +0x14/+0x16, else (0x120, 0x10), +0x10 a word
 * handed to the sprite calls, +0x20 the PS1 address of the object whose halfwords +0x6E (capacity) and +0xB0 (value) the bar shows). Sets bit 2 of
 * D_80098B18; both are shifted down by the scale, the capacity rounded up. Draws the block D_8008D688 + 100 * block: its first sprite at the position,
 * the second (+0x14) at the end of the filled part, then, when the capacity is not zero, the two sprites +0x3C / +0x50 at the left end of the capacity
 * (given the capacity and the 1 as the size words) and last the sprite +0x28 at the end of the filled part (size word: its table entry and the value). */
void func_8005CEFC(u8 *rec) {
    s32 cap, mask, x, y, sh, type, units, filled, left, ys;
    s32 off;
    u8 *capp;

    /* PS1-layout: the HUD record rec as bytes: +0xC scale and block, +0xD and +0xE flags, +0x10 word, +0x14..+0x1A halfwords, +0x20 object address */
    capp = PS1_P(u8, *(u32 *)(rec + 0x20)) + 0x6E; /* PS1-layout */
    D_80098B18 |= 4;
    cap = *(s16 *)capp;
    sh = rec[0xC] >> 4; /* PS1-layout */
    mask = (1 << sh) - 1;
    if (cap > 0) {
        units = (u32)(cap + mask) >> sh;
    } else {
        units = 0;
    }
    filled = *(s16 *)(PS1_P(u8, *(u32 *)(rec + 0x20)) + 0xB0) >> sh; /* PS1-layout */
    type = rec[0xC] & 0xF; /* PS1-layout */
    if (rec[0xE] != 0) { /* PS1-layout */
        x = *(s16 *)(rec + 0x14); /* PS1-layout */
        y = *(s16 *)(rec + 0x16); /* PS1-layout */
    } else {
        x = 0x120;
        y = 0x10;
    }
    if (rec[0xD] != 0) { /* PS1-layout */
        x += *(s16 *)(rec + 0x18); /* PS1-layout */
        y += *(s16 *)(rec + 0x1A); /* PS1-layout */
    }
    off = type * 100;
    ys = (s16)y;
    func_8005D298(D_8008D688 + off, (s16)x, ys, 0);
    left = (s16)(x - filled);
    func_8005D298(D_8008D688 + 0x14 + off, left, ys, 0);
    if (units > 0) {
        func_8005D39C(D_8008D688 + 0x3C + off, (s16)(x - units + 1), ys, (u16)((*(u16 *)(D_8008D6CE + off) << 8) | units), *(u32 *)(rec + 0x10)); /* PS1-layout */
        func_8005D39C(D_8008D688 + 0x50 + off, (s16)(x - units), ys, ((*(u16 *)(D_8008D6E2 + off) << 8) | 1) & 0xFF01, *(u32 *)(rec + 0x10)); /* PS1-layout */
    }
    func_8005D298(D_8008D688 + 0x28 + off, left, ys, (u16)((*(u16 *)(D_8008D6BA + off) << 8) | filled));
}

extern u8 D_8008D750[];
extern u16 D_8008D782[], D_8008D796[], D_8008D7AA[];
extern s16 D_800C1B6C[], D_800C1B6E[];

/* Draws the bar of the HUD record 5 (the twin of func_8005CEFC for the two values D_800C1B6C (capacity) and D_800C1B6E (value) instead of an object's; PS1-layout: +0xC the scale shift, +0xD set:
 * +0x18/+0x1A offset the position, +0xE set: the position is at +0x14/+0x16, else (0, 0x18)). Sets bit 2 of D_80098B18; both values are shifted down by the scale, the capacity rounded up. Draws the block
 * D_8008D750: its first sprite at the position, the second (+0x14) at the end of the filled part, then, when the capacity is not zero, the two sprites +0x3C / +0x50 at the ends of the capacity (given the
 * capacity and the 1 as the size words) and last the sprite +0x28 at the position (size word: its table entry and the value). */
void func_8005D0FC(u8 *rec) {
    s32 cap, mask, x, y, sh, units, filled, ys;

    D_80098B18 |= 4;
    sh = rec[0xC]; /* PS1-layout */
    mask = (1 << sh) - 1;
    cap = D_800C1B6C[0];
    if (cap > 0) {
        units = (u32)(cap + mask) >> sh;
    } else {
        units = 0;
    }
    filled = D_800C1B6E[0] >> sh;
    if (rec[0xE] != 0) { /* PS1-layout */
        x = *(s16 *)(rec + 0x14); /* PS1-layout */
        y = *(s16 *)(rec + 0x16); /* PS1-layout */
    } else {
        x = 0;
        y = 0x18;
    }
    if (rec[0xD] != 0) { /* PS1-layout */
        x += *(s16 *)(rec + 0x18); /* PS1-layout */
        y += *(s16 *)(rec + 0x1A); /* PS1-layout */
    }
    ys = (s16)y; /* codegen: the cast is needed: without it 10 differing lines, 412 -> 404 B */
    func_8005D298(D_8008D750, (s16)x, ys, 0);
    func_8005D298(D_8008D750 + 0x14, (s16)(x + filled), ys, 0);
    if (units > 0) {
        func_8005D298(D_8008D750 + 0x3C, (s16)(x - 1), ys, (u16)((D_8008D796[0] << 8) | units));
        func_8005D298(D_8008D750 + 0x50, (s16)(x + units - 1), ys, ((D_8008D7AA[0] << 8) | 1) & 0xFF01);
    }
    func_8005D298(D_8008D750 + 0x28, (s16)x, ys, (u16)((D_8008D782[0] << 8) | filled));
}

/* Draws the 2D sprite record `rec` as a textured quad (POLY_FT4) at offset (x, y), linked into layer 2 of the display buffer's table. The
 * record holds the colour/code word (+0), the offset (s16 at +4, +6), the texture size (s16 at +8, +0xA), the (u, v, clut) word (+0xC) and
 * the texture page (u16 at +0x12). `size` (low half: width, high byte of it: height) overrides the on-screen size; 0 keeps the texture size. */
void func_8005D298(u8 *rec, s32 x, s32 y, u32 size) {
    s32 offx = *(s16 *)(rec + 4); /* PS1-layout */
    s32 offy = *(s16 *)(rec + 6);
    s32 tw = *(s16 *)(rec + 8);
    s32 th = *(s16 *)(rec + 0xA);
    s32 w, h;
    POLY_FT4 *p;
    s32 x0, y0, x1, y1;
    u32 *disp;
    u8 u, v;

    if ((size & 0xFFFF) != 0) {
        w = size & 0xFF;
        h = (size & 0xFFFF) >> 8;
    } else {
        w = tw;
        h = th;
    }
    u = rec[0xC];
    v = rec[0xD];
    p = PS1_P(POLY_FT4, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x70)));
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x70)) = PS1_A(p + 1);
    *(u32 *)p = 0x09000000; /* tag: 9 words, no link yet */
    *(u32 *)&p->r0 = *(u32 *)rec;
    *(u32 *)&p->u0 = *(u32 *)(rec + 0xC);
    x0 = x + offx;
    y0 = y + offy;
    x1 = x0 + w;
    y1 = y0 + h;
    p->tpage = *(u16 *)(rec + 0x12);
    p->x0 = x0;
    p->y0 = y0;
    p->x1 = x1;
    p->y1 = y0;
    p->x2 = x0;
    p->y2 = y1;
    p->x3 = x1;
    p->y3 = y1;
    p->u1 = u + tw;
    p->v1 = v;
    p->u2 = u;
    p->v2 = v + th;
    p->u3 = u + tw;
    p->v3 = v + th;
    disp = D_80098934;
    addPrim(&PS1_P(DispBuf, disp[0])->ot, p);
}

/* Draws the 2D sprite record `rec` like func_8005D298 (a POLY_FT4 at the offset (x, y), `size` overriding the on-screen size), but with the colour word `extra` (its low 24 bits: red, green, blue)
 * instead of the record's own. As in the asm, the texture page is read before the sums and the display buffer pointer before the right-edge x and texture page stores.
 * In func_8005D298's plain statement order the PS1 build matches byte for byte (m7-frc3), but that C reads D_80098934 after those stores (another result
 * when it lies inside the primitive), and its two word stores over r0..code and u0/v0/clut have no allowed macro (devicelint D16); docs/hard-m7-frc3.md. */
#ifdef NON_MATCHING
void func_8005D39C(u8 *rec, s32 x, s32 y, u32 size, u32 extra) {
    u16 page;
    s32 offx = *(s16 *)(rec + 4); /* PS1-layout */
    s32 offy = *(s16 *)(rec + 6); /* PS1-layout */
    s32 tw = *(s16 *)(rec + 8); /* PS1-layout */
    s32 th = *(s16 *)(rec + 0xA); /* PS1-layout */
    s32 w, h;
    POLY_FT4 *p;
    DispBuf *db;
    s32 x0, y0, x1, y1;
    u32 *disp;
    u8 u, v;

    if ((size & 0xFFFF) != 0) {
        w = size & 0xFF;
        h = (size & 0xFFFF) >> 8;
    } else {
        w = tw;
        h = th;
    }
    u = rec[0xC]; /* PS1-layout */
    v = rec[0xD]; /* PS1-layout */
    p = PS1_P(POLY_FT4, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x70)));
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x70)) = PS1_A(p + 1);
    *(u32 *)p = 0x09000000; /* tag: 9 words, no link yet */
    *(u32 *)&p->r0 = (extra & 0xFFFFFF) | 0x2C000000;
    *(u32 *)&p->u0 = *(u32 *)(rec + 0xC); /* PS1-layout */
    /* device: carry temp across a store, refused 2026-11-02 */
    page = *(u16 *)(rec + 0x12); /* PS1-layout */
    x0 = x + offx;
    y0 = y + offy;

    x1 = x0 + w;
    y1 = y0 + h;
    p->x0 = x0;
    p->y0 = y0;
    p->y1 = y0;
    p->x2 = x0;
    p->y2 = y1;
    p->y3 = y1;
    p->u1 = u + tw;
    p->v1 = v;
    p->u2 = u;
    p->v2 = v + th;
    disp = D_80098934;
    p->u3 = u + tw;
    p->v3 = v + th;
    db = PS1_P(DispBuf, *disp);
    p->x1 = x1;
    p->x3 = x1;
    p->tpage = page;
    addPrim(&db->ot, p);
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_8005D39C);
#endif

extern u8 D_800BBD84[]; /* extent unknown; incomplete array preserves absolute addressing */

/* Sets the byte D_800BBD84 to 1. */
void func_8005D4C0(void) {
    D_800BBD84[0] = 1;
}

/* Sets the byte D_800BBD84 to 2. */
void func_8005D4D4(void) {
    D_800BBD84[0] = 2;
}

/* Clears the byte D_800BBD84. */
void func_8005D4E8(void) {
    D_800BBD84[0] = 0;
}

extern u8 D_800BBD81[], D_800BBD85[]; /* extents unknown; incomplete arrays preserve absolute addressing */

/* If D_800BBD85 is 0, sets it to 2 and D_800BBD81 to 0x1C. */
void func_8005D4F8(void) {
    if (D_800BBD85[0] == 0) {
        D_800BBD85[0] = 2;
        D_800BBD81[0] = 0x1C;
    }
}

extern u8 D_800BBD87[]; /* extent unknown; incomplete array preserves absolute addressing */

/* On the menu cursor idle timeout, closes an open/opening HUD gauge with six animation steps.
 * The HUD record's close_inhibit byte blocks the request when it is 1; makes no calls. */
void func_8005D528(void) {
    HudRec* hud = &D_800BBD78[0].rec[0];
    if (hud->close_inhibit != 1 && (u32)(hud->gauge - 1) < 2) {
        hud->gauge = 3;
        hud->steps = 6;
    }
}

/* Like Hud_row_take without its fifth argument: takes the first free row (mode 0) of rows 2..4 of the HUD block D_800BBD78 while
 * fewer than three are taken (D_80098AF0), counts it, and sets its h18 / h1A / bC, its object address (+0x20 = obj), mode 3 and
 * byte +0xD = 1. Leaves the row's word +0x10 alone. Nothing happens when three rows are taken or none is free. */
void func_8005D574(u8 *obj, s32 h18, s32 h1A, s32 bC) {
    u32 n;

    if ((u32)D_80098AF0 >= 3) {
        return;
    }
    for (n = 0; n < 3; n++) {
        if (D_800BBD78[0].row[n + 2].mode == 0) {
            goto found;
        }
    }
    return;
found:
    D_800BBD78[0].row[n + 2].h18 = h18;
    D_800BBD78[0].row[n + 2].h1A = h1A;
    D_800BBD78[0].row[n + 2].obj = PS1_A(obj);
    D_80098AF0 += 1;
    D_800BBD78[0].row[n + 2].mode = 3;
    D_800BBD78[0].row[n + 2].bC = bC;
    D_800BBD78[0].row[n + 2].bD = 1;
}

extern s32 D_800BBDC0[]; /* the words of rows 2..4 (func_8005D7C0 clears them) */

/* Takes a free row of rows 2..4 of the HUD block D_800BBD78 (a row is free while its mode byte is 0; nothing happens when D_80098AF0, the count of rows
 * taken, is 3 or more, or when no row is free): counts it (D_80098AF0 + 1), sets the row's mode to 3, its bytes +0xD to 1 and +0xC to bC, its halfwords
 * +0x18 / +0x1A to h18 / h1A, its word +0x10 to w10 and its word +0x20 to the address of obj (an object; the callers are the stage overlays' spawn
 * code). func_8005D7C0 clears the table; what the rows are in the game is not known. The word +0x10 is stored through the rows' word view D_800BBDC0, as
 * func_8005D7C0 writes it: as D_800BBD78[0].row[i + 2].w10, cc1 addresses it from the loop's row offset like the other fields (25 differing lines, 184
 * against 200 B; m7-swfix24). */
void Hud_row_take(u8 *obj, s32 h18, s32 h1A, s32 bC, s32 w10) {
    u32 i;

    if ((u32)D_80098AF0 >= 3) {
        return;
    }
    for (i = 0; i < 3; i++) {
        if (D_800BBD78[0].row[i + 2].mode == 0) {
            goto found;
        }
    }
    return;
found:
    D_800BBD78[0].row[i + 2].h18 = h18;
    D_800BBD78[0].row[i + 2].h1A = h1A;
    D_80098AF0 += 1;
    D_800BBD78[0].row[i + 2].mode = 3;
    D_800BBD78[0].row[i + 2].bD = 1;
    D_800BBD78[0].row[i + 2].bC = bC;
    D_800BBDC0[i * 9 + 4] = w10;
    D_800BBD78[0].row[i + 2].obj = PS1_A(obj);
}

/* Hud_row_remove_object (proposed). Finds the first active HUD row for the supplied object in slots 2..4.
 * Decrements its count and clears its 32-byte payload, keeping the object word. */
#ifdef NON_MATCHING
/* FUNCTIONAL: removes the first occupied HUD row with the requested object.
 * Only rows 2..4 are searched; the saved object word survives the clear. Every caller passes the
 * object's pointer (m7-xdeclall1: a u32 here truncated it on the PC), compared with the row's PS1 address word.
 * Equivalence test: src/pc/functest/func_8005D6E8.c. */
void func_8005D6E8(void *object) {
    s32 i;
    for (i = 2; i < 5; i++) {
        HudRow *row = &D_800BBD78[0].row[i];
        if (row->mode != 0 && row->obj == PS1_A(object)) {
            D_80098AF0 = (s32)((u32)D_80098AF0 - 1);
            memset(row, 0, 0x20);
            return;
        }
    }
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_8005D6E8);
#endif

/* Clears D_80098AF0 and the first eight words of each of the three 0x24-byte rows of the table at D_800BBDC0 (what the rows are was not read; func_8005C2B8 reads the
 * table). Called by st05's func_801038C4 (state 1), which a poke of the object family func_80122C54 belongs to reaches (f09 := 4, T9zk).
 * codegen: the stride is written as the index i * 9 over an s32 array; a struct array leaves the loop unreduced (one lui/addu per store). */
extern s32 D_800BBDC0[];

void func_8005D7C0(void) {
    u32 i;

    D_80098AF0 = 0;
    for (i = 0; i < 3; i++) {
        D_800BBDC0[i * 9 + 0] = 0;
        D_800BBDC0[i * 9 + 1] = 0;
        D_800BBDC0[i * 9 + 2] = 0;
        D_800BBDC0[i * 9 + 3] = 0;
        D_800BBDC0[i * 9 + 4] = 0;
        D_800BBDC0[i * 9 + 5] = 0;
        D_800BBDC0[i * 9 + 6] = 0;
        D_800BBDC0[i * 9 + 7] = 0;
    }
}

/* The sixth 0x24-byte row of the D_800BBD78 table of Hud_row_take (mode 3 at +0, a byte at +0xC, 1 at +0xD, two halfwords at +0x18/+0x1A), set up in place by func_8005D844 and cleared by
 * func_8005D87C, which writes its words +0 ... +0x1C. Separate unsized symbols: a sized one lands in $gp and the original has a lui per store. The word symbols are viewed as bytes/halfwords
 * where func_8005D844 stores them. */
extern s32 D_800BBE2C[], D_800BBE30[], D_800BBE34[], D_800BBE38[], D_800BBE3C[], D_800BBE40[], D_800BBE44[], D_800BBE48[];
extern s8 D_800BBE39[];
extern s16 D_800BBE46[];

/* The third parameter is a u8: both callers (st0b func_80116728, st17 func_80115C24) load it with lbu and pass it without a sign extension. */
void func_8005D844(s16 x, s16 y, u8 arg2) {
    *(s8 *)D_800BBE2C = 3;
    *(s16 *)D_800BBE44 = x;
    D_800BBE46[0] = y;
    *(s8 *)D_800BBE38 = arg2;
    D_800BBE39[0] = 1;
}

/* Clears the words of the row func_8005D844 sets up (the eight words from D_800BBE2C to D_800BBE48). */
void func_8005D87C(void) {
    D_800BBE2C[0] = 0;
    D_800BBE30[0] = 0;
    D_800BBE34[0] = 0;
    D_800BBE38[0] = 0;
    D_800BBE3C[0] = 0;
    D_800BBE40[0] = 0;
    D_800BBE44[0] = 0;
    D_800BBE48[0] = 0;
}

extern s16 D_800BBD94[]; /* extent unknown; incomplete array preserves absolute addressing */
extern u8 D_800BBD82[], D_800BBD83[]; /* extents unknown; incomplete arrays preserve absolute addressing */
extern s16 D_800BBD90[];

/* Tries to (re)start the menu cursor state: 0 while D_800BBD94 is positive; 1 when the state D_800BBD85 is busy (not 0 or 3);
 * idle (0 or 3): with `restart` set it runs func_8005D4F8, clears D_800BBD82, D_800BBD83, D_800BBD90 and returns 1, else 0. */
s32 func_8005D8C4(s32 restart) {
    u32 state;

    if (D_800BBD94[0] > 0) {
        return 0;
    }
    state = D_800BBD85[0];
    if (state == 0 || state == 3) {
        if (restart != 0) {
            func_8005D4F8();
            D_800BBD82[0] = 0;
            D_800BBD83[0] = 0;
            D_800BBD90[0] = 0;
            return 1;
        }
        return 0;
    }
    return 1;
}

/* Returns 0 while the halfword D_800BBD94 is positive, else the byte D_800BBD87. */
s32 func_8005D938(void) {
    if (D_800BBD94[0] > 0) {
        return 0;
    }
    return D_800BBD87[0];
}

/* Returns the byte D_800BBD87 (declared s32: the START screen's third step tests the result without the zero extension a u8 return would add at its call). */
s32 func_8005D95C(void) {
    return D_800BBD87[0];
}

/* Does nothing. */
void func_8005D96C(void) {
}

/* Does nothing. */
void func_8005D974(void) {
}

extern u8 D_800BBDAB[]; /* extent unknown; incomplete array preserves absolute addressing */

/* Clears the byte D_800BBDAB. */
void func_8005D97C(void) {
    D_800BBDAB[0] = 0;
}

/* Unless the halfword D_800BBD94 is positive, sets D_800BBD87 to 1 and runs func_8005D4F8. */
void func_8005D98C(void) {
    if (D_800BBD94[0] <= 0) {
        D_800BBD87[0] = 1;
        func_8005D4F8();
    }
}

/* Clears the byte D_800BBD87 (what func_8005D528 tests), then runs func_8005D528. */
void func_8005D9C4(void) {
    *D_800BBD87 = 0;
    func_8005D528();
}

/* Refills the player's life to the maximum (PL_WORK life = fB0), then runs func_8005D9C4. */
void func_8005D9EC(void) {
    PL_WORK *pl = (PL_WORK *)D_800B51B0;

    pl->life = pl->fB0;
    func_8005D9C4();
}

/* The first condition of Moji_cmd_B5_jump_2cond. With `reset` nonzero and D_800BBD87 set: clears D_800BBD87, sets D_800BBD85 to 3 and D_800BBD81 to 6 (the cursor state of func_8005D528) and returns 0;
 * otherwise returns 1 when D_800BBD87 is clear, else 0. What D_800BBD87 stands for is not settled, so the function keeps its address name. */
s32 func_8005DA1C(s32 reset) {
    if (reset != 0 && D_800BBD87[0] != 0) {
        D_800BBD87[0] = 0;
        D_800BBD85[0] = 3;
        D_800BBD81[0] = 6;
        return 0;
    }
    return D_800BBD87[0] == 0;
}

/* The player's life: the halfword D_800B521E (Player_work + 0x6E; negative in func_80051A78 when the player is out, so it is the life) against its maximum PL_WORK.fB0 (Player_work + 0xB0).
 * With `charge` nonzero it adds 2 to the life (set to the maximum instead when 2 would reach it) and returns 1 once the life is at the maximum, else 0; with `charge` zero it only returns 1 when the life
 * equals the maximum. Called by Moji_cmd_B2_wait_life_charge once per frame during Data's "Energy Charge". */
s32 Player_life_charge(s32 charge) {
    PL_WORK *pl = (PL_WORK *)D_800B51B0;

    if (charge != 0) {
        if (D_800B521E[0] + 2 >= pl->fB0) {
            D_800B521E[0] = pl->fB0;
            return 1;
        }
        D_800B521E[0] += 2;
        return 0;
    }
    return D_800B521E[0] == pl->fB0;
}

extern s8 D_800B5322[]; /* Player_work + 0x172: the player slot (outside the gp window: []) */

/* The second condition of Moji_cmd_B5_jump_2cond: step = func_80037604(Player_work, slot) for the player slot D_800B5322; 1 when step is 0x7FFF (no limit). Otherwise, with `charge` zero: 1 when the slot's
 * halfword at +0x4FA (8 bytes per slot) equals step; with `charge` nonzero, the halfword climbs by 0x10 a call and the result is 1 once it reaches step (it is then set to step), else 0. What the halfword and
 * the step stand for is not settled (it is charged like the life of Player_life_charge, in steps of 0x10), so the function keeps its address name. */
s32 func_8005DAEC(s32 charge) {
    s32 step = func_80037604(D_800B51B0, D_800B5322[0]);
    u8 *row;
    s16 level;
    u32 level_off = 0x4FA; /* the offset of the halfword in the row, kept out of the address constant (the original adds it after the row address) */

    if (step == 0x7FFF) {
        return 1;
    }
    if (charge != 0) {
        row = D_800B51B0 + Player_row_offset(D_800B5322[0]); /* PS1-layout: per-player words 8 bytes apart */
        level = *(s16 *)(row + 0x4FA);
        if (level + 0x10 >= step) {
            *(s16 *)(row + 0x4FA) = step;
            return 1;
        }
        *(s16 *)(row + 0x4FA) = level + 0x10;
        return 0;
    }
    return *(s16 *)(D_800B51B0 + Player_row_offset(D_800B5322[0]) + level_off) == step; /* PS1-layout */
}

extern s32 D_800BD3B4[], D_800B7030[], D_800BC9B8[]; /* a 0x280-word buffer ends at D_800BD3B8; extents unknown */

/* mode 0 fills the 0x280 words that end at D_800BD3B4 with -1; any other mode copies with func_800176DC(D_800B7030, D_800BC9B8, 0x50). */
void func_8005DBB4(s32 mode) {
    s32 *dst;
    s32 count;

    if (mode == 0) {
        s32 fill = -1;

        count = 0x27F;
        dst = D_800BD3B4;
        do {
            *dst-- = fill;
        } while (--count >= 0);
    } else {
        func_800176DC(D_800B7030, D_800BC9B8, 0x50);
    }
}

/* one row of the stage table: 64 rows, ended early by a stage byte of 0xFF */
typedef struct {
    u8 stage;
    u8 sub;    /* the stage's sub-number */
    u8 width;  /* its map's width and height */
    u8 height;
    s32 word;
    s16 origin_x; /* Map_stage_marker_draw reads the origin to locate the player on the map. */
    s16 origin_y;
} StageRow;
PS1_LAYOUT(StageRow, 12);
extern StageRow D_8008D19C[];
extern s32 D_80098004, D_8009878C, D_80098794, D_8009882C;

/* Looks the current stage up in the table: a hit with a nonzero arg0 sets D_80098004 to 3 and records arg0, the row index and its word. */
void func_8005DC10(s32 arg0) {
    s32 row;

    D_80098004 = 0;
    if (arg0 == 0) {
        return;
    }
    for (row = 0; row < 0x40; row++) {
        if (D_8008D19C[row].stage == 0xFF) {
            return;
        }
        if (D_8008D19C[row].stage == Game_stage[0] && D_8008D19C[row].sub == Game_stage[1]) {
            D_80098004 = 3;
            D_8009878C = arg0;
            D_80098794 = row;
            D_8009882C = D_8008D19C[row].word;
            return;
        }
    }
}

/* a rectangle of unsigned halfwords (x, y, w, h): the fields are loaded unsigned */
typedef struct {
    u16 x;
    u16 y;
    u16 w;
    u16 h;
} RectU16;

void Map_clear_near_bits(void);
void Map_stage_marker_draw(void);

/* Runs Map_clear_near_bits and then Map_stage_marker_draw. */
void func_8005DCB4(void) {
    Map_clear_near_bits();
    Map_stage_marker_draw();
}

extern s16 D_8008D1A4[], D_8008D1A6[]; /* the stage table's two halfwords at +8 and +10 of a row (StageRow origin_x, origin_y) */
extern s8 D_80098038[], D_80098044[]; /* two 9-entry signed offset lists (extent known from the copy; [] keeps lui addressing) */

extern u8 D_8008D19E[], D_8008D19F[]; /* the stage table row's width and height (+2, +3 of D_8008D19C's row) */

/* one of the two 9-entry offset lists, copied whole (a 9-byte struct copy: the asm's lwl/lwr pairs and the byte) */
typedef struct {
    s8 v[9];
} Offs9;
PS1_LAYOUT(Offs9, 9);

/* MATCHING (m7-swfix18; was FUNCTIONAL): the two offset lists are struct copies (Offs9), the row's width, height and origin halfwords are read
 * through the [] field externs indexed by the row (a MATCHING form, the m7-swfix17 ruling), each origin into a local before its subtraction.
 * The old C (byte loops, a row pointer) was 66 differing lines, 288 vs 332 B (m7-swfix17); the struct copies with the origins subtracted in
 * place 18 lines, same size (in place, a temporary edit, `tools/diff.py Map_clear_near_bits`). Native test src/pc/functest/Map_clear_near_bits.c. */
/* While D_80098004 bit 0 is set, clears the visited bits of the map bitmap D_8009882C (row width and height from the stage table's row
 * D_80098794 at +2/+3, one bit per cell, rows of `width` bits): for each of the nine offset pairs, the player's cell (position minus the row's
 * origin halfwords, >> 9) plus the pair, if inside the map, gets its bit cleared. */
void Map_clear_near_bits(void) {
    Offs9 dx, dy;
    u32 w, h, x, y;
    s32 cx, cy, row, i, ox, oy;

    dx = *(Offs9 *)D_80098038;
    dy = *(Offs9 *)D_80098044;
    if (D_80098004 & 1) {
        row = D_80098794;
        /* PS1-layout: the stage table rows are 12 bytes, so the halfword fields D_8008D1A4/6 step by 6 */
        w = D_8008D19E[row * 12];
        ox = D_8008D1A4[row * 6];
        cx = (D_800B51C4[0] - ox) >> 9;
        h = D_8008D19F[row * 12];
        oy = D_8008D1A6[row * 6];
        cy = (D_800B51C8[0] - oy) >> 9;
        for (i = 0; i < 9; i++) {
            x = cx + dx.v[i];
            y = cy + dy.v[i];
            if (x < w && y < h) {
                PS1_P(u8, D_8009882C)[(s32)(w * y + x) >> 3] &= ~(0x80 >> (x & 7));
            }
        }
    }
}

extern s32 D_80098014, D_80098018, D_80098034;
extern s8 D_800C1B69[]; /* Game_work byte (outside the gp window: [] keeps lui addressing) */
void func_8005E144(RectU16 *a, RectU16 *b, RectU16 *c, RectU16 *d);
void func_8005E9F8(RectU16 *arg0);

/* Draws the stage marker on the map overlay while D_80098004 has bit 1 set and D_800C1B69 is 0: the cursor position D_80098014/D_80098018
 * (reset to (8, 0x60) while D_8009801C is 0), the player's offset from the current stage's table entry in units of 0x200, and a
 * 0x36-square frame behind it (func_8005E9F8). */
void Map_stage_marker_draw(void) {
    RectU16 pos, size, delta, frame;
    s32 row;
    s32 origin_x, origin_y;

    if (D_800C1B69[0] != 0) {
        return;
    }
    if ((D_80098004 & 2) == 0) {
        return;
    }
    if (D_8009801C == 0) {
        D_80098014 = 8;
        D_80098018 = 0x60;
    }
    row = D_80098794;
    origin_x = D_8008D19C[row].origin_x;
    origin_y = D_8008D19C[row].origin_y;
    D_80098034 = 6;
    delta.x = ((D_800B51C4[0] - origin_x) >> 9) - 5;
    delta.y = ((D_800B51C8[0] - origin_y) >> 9) - 5;
    pos.x = D_80098014;
    pos.y = D_80098018;
    size.x = 0xB;
    size.y = 0xB;
    frame.x = (u32)D_80098014 + 6;
    frame.y = (u32)D_80098018 - 0x3C;
    frame.w = 0x36;
    frame.h = 0x36;
    func_8005E144(&pos, &size, &delta, &frame);
    func_8005E9F8(&frame);
}

extern s16 Map_pan_x; /* the map view's pan, in pixels, kept within +-0x20 (Map_view_update: the D-pad moves it by 2 a frame) */
extern s16 Map_pan_y;
void Map_backdrop_draw(RectU16 *unused);

/* Centres the map view: clears the pan offsets Map_pan_x and Map_pan_y (the SELECT screen's step 0 calls it, then Map_view_update runs every frame). */
void Map_view_reset(void) {
    Map_pan_x = 0;
    Map_pan_y = 0;
}

/* The map view of the SELECT screen, one frame (func_80016528 step 1; the map: the gate is bit 1 of D_80098004, the bit Map_stage_marker_draw draws the stage marker for): the D-pad (D_800C0C26 bits 0x10 up, 0x40 down,
 * 0x80 left, 0x20 right) pans the view offsets Map_pan_x / Map_pan_y by 2 a frame, each clamped to +-0x20; the scale D_80098034 is set to 6, and the map's size in cells (the stage table row D_80098794 at
 * +2 / +3) times the scale, centred in the 320 x 240 screen plus the pan, is the rectangle func_8005E144 draws (clip: the whole screen, Map_backdrop_draw). */
void Map_view_update(void) {
    RectU16 pos, size, delta, frame;
    u32 pad;
    u32 w, h, ox, oy;

    if (D_80098004 & 2) {
        pad = D_800C0C26[0];
        if (pad & 0x10) {
            Map_pan_y -= 2;
        }
        if (pad & 0x40) {
            Map_pan_y += 2;
        }
        if (pad & 0x80) {
            Map_pan_x -= 2;
        }
        if (pad & 0x20) {
            Map_pan_x += 2;
        }
        if (Map_pan_x < -0x20) {
            Map_pan_x = -0x20;
        }
        if (Map_pan_x > 0x20) {
            Map_pan_x = 0x20;
        }
        if (Map_pan_y < -0x20) {
            Map_pan_y = -0x20;
        }
        if (Map_pan_y > 0x20) {
            Map_pan_y = 0x20;
        }
        D_80098034 = 6;
        w = 0x140 / (u32)D_80098034;
        h = 0xF0 / (u32)D_80098034;
        /* PS1-layout: the stage table rows are 12 bytes; D_8008D19E / D_8008D19F are the width and height fields of the row 0 and are indexed by the row's byte offset */
        size.x = D_8008D19E[D_80098794 * 12];
        size.y = D_8008D19F[D_80098794 * 12];
        delta.x = 0;
        delta.y = 0;
        frame.x = 0;
        frame.y = 0;
        frame.w = 0x140;
        frame.h = 0xF0;
        ox = (((w - size.x) * D_80098034) >> 1) + 1;
        oy = (((h - size.y) * D_80098034) >> 1) - 0xF0;
        pos.x = Map_pan_x + ox;
        pos.y = Map_pan_y - oy;
        func_8005E144(&pos, &size, &delta, &frame);
        Map_backdrop_draw(&frame);
    }
}

extern s16 D_800B5206[]; /* extent unknown; incomplete array preserves absolute addressing */
extern RECT D_80098050[]; /* the two draw-area rectangles (8 bytes each), picked by the scratchpad byte 0 */

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked against the asm by hand and by make nonmatching-check; by the native test src/pc/functest/func_8005E144.c (pc_functest: the early return, the cursor quad's corners, every cell test (the row and column bounds, the unsigned compares, the visited bit), all 20 tile cases and the default, the three draw areas and the OT links, the advanced primitive pointer; its KSEG1 form comes back as KSEG0; nine rows with a rect on a primitive or a primitive on D_80098034 / D_80098934 / D_800B51C4, whose words are the original asm's, check the order of the loads).
 * Not matched (docs/hard-m7-lane6.md): 141 differing lines, 2224 vs 2228 bytes, score 1,020 (m7-lane6big2; 270, 2240 B, 6,087 before), all of it register
 * choice: the prologue's temporaries, the cell loop's primitive pointer (the asm loads it into v1 and copies it to t0: the 4 bytes) and the tail's s0.
 * D_800B51C4/C8 and the stage table's halfwords are lui-addressed through [] externs, a MATCHING form (the m7-swfix17 ruling). */
/* Draws the map overlay: `a` is the cursor's screen position, `b` the size in cells of the window of the map (x wide, y high), `c` its first cell
 * (the stage's map is the row D_8008D19C[D_80098794] of the stage table: width at +2, height at +3), `d` the frame's draw area (x, y, w, h;
 * nothing is drawn when x + w is negative). It links these into the display buffer's ordering table (D_80098934's head at +0x78), in this
 * order: a gouraud quad (0x24 bytes, code 0x38) at the player's position in the map, turned by the angle -D_800B5206 about the cursor
 * (corners at the angles -0x40, +0x40, +0x600, -0x600 with radius 6, 6, 4, 4); a draw-area packet from D_80098050[scratchpad byte 0]; one
 * textured quad (0x28 bytes, code 0x2E) of D_80098034 pixels for every cell of the window that lies in the map and whose visited bit in the
 * bitmap D_8009882C is clear (bitmap and tile map D_8009878C: `width` cells per row, the tile 0..19 picks the texture cell, any other is 0);
 * last the draw area `d` with its y moved down by 0x100 times the scratchpad byte 0. */
void func_8005E144(RectU16 *a, RectU16 *b, RectU16 *c, RectU16 *d) {
    u32 mapw, maph;
    POLY_G4 *g;
    DR_AREA *area;
    RECT r;
    s32 scale, ang, ox, oy, i, j, idx, spad0, y3;
    P_TAG *ot;
    u32 *disp = D_80098934; /* the display-buffer index word */

    /* Every load below is made where the asm makes it, relative to the stores to the primitives (func_8005E144.s: 8005E17C d, 8005E1A0..1C8 the table row
     * and the pointer, the first stores, 8005E1E4 the row index again, 8005E204..284 the ten loads after the gouraud quad's five words, 8005E3A8..3B8 the
     * display buffer and the byte 0 before the last corner is stored, 8005E3F8 the pointer, 8005E448 b.y, per cell 8005E46C..4D8, 8005E4F4, 8005E510
     * the scale after the tag, 8005E540 a, 8005E58C..5B8 the cell's coordinates after the four coordinate words, 8005E8C0 the display buffer, 8005E930
     * the pointer, 8005E940..96C d and the byte 0). PS1_ORDER keeps the host compiler from moving a load of a named global across a store through a
     * PS1_P pointer (a pointer-based load, of a, b, c, d, cannot move: the PC build has no strict aliasing); on the PS1 it is nothing. */
    if ((s16)d->x + (s16)d->w < 0) {
        return;
    }
    mapw = D_8008D19E[D_80098794 * 12];
    maph = D_8008D19F[D_80098794 * 12];
    g = PS1_P(POLY_G4, *MOJI_PRIM_PTR);
    *MOJI_PRIM_PTR = PS1_A(g + 1);
    *(u32 *)g = 0x08000000;
    PS1_ORDER();
    idx = D_80098794;
    PS1_ORDER();
    *(u32 *)&g->r0 = 0x3800FFFF;
    *(u32 *)&g->r1 = 0xFFFF;
    *(u32 *)&g->r2 = 0xFF;
    *(u32 *)&g->r3 = 0xFF;
    PS1_ORDER();
    scale = D_80098034;
    ox = (s16)a->x + (((D_800B51C4[0] - D_8008D1A4[idx * 6]) >> 9) - (s16)c->x) * scale + ((u32)scale >> 1);
    oy = (s16)a->y - (((D_800B51C8[0] - D_8008D1A6[idx * 6]) >> 9) - (s16)c->y) * scale - ((u32)scale >> 1);
    ang = -D_800B5206[0];
    idx = rsin(ang - 0x40); /* the map index is dead from here; its variable takes the sine (a local of its own: 159 lines, this: 141) */
    g->x0 = ((idx * 6 + 0x800) >> 12) + ox;
    g->y0 = ((rcos(ang - 0x40) * 6 + 0x800) >> 12) + oy;
    g->x1 = ((rsin(ang + 0x40) * 6 + 0x800) >> 12) + ox;
    g->y1 = ((rcos(ang + 0x40) * 6 + 0x800) >> 12) + oy;
    g->x2 = ((rsin(ang + 0x600) * 4 + 0x800) >> 12) + ox;
    g->y2 = ((rcos(ang + 0x600) * 4 + 0x800) >> 12) + oy;
    g->x3 = ((rsin(ang - 0x600) * 4 + 0x800) >> 12) + ox;
    y3 = ((rcos(ang - 0x600) * 4 + 0x800) >> 12) + oy;
    ot = &PS1_P(DispBuf, *disp)->ot;
    spad0 = *(u8 *)MEMMAP_PTR(SCRATCHPAD(0));
    PS1_ORDER();
    g->y3 = y3;
    PS1_ORDER();
    addPrim(ot, g);

    PS1_ORDER();
    area = PS1_P(DR_AREA, *MOJI_PRIM_PTR);
    *MOJI_PRIM_PTR = PS1_A(area + 1);
    SetDrawArea(area, &D_80098050[spad0]);
    PS1_ORDER();
    ot = &PS1_P(DispBuf, *disp)->ot;
    addPrim(ot, area);

    PS1_ORDER();
    for (j = 0; j < (s16)b->y; j++) {
        if ((u32)((s16)c->y + j) >= maph) {
            continue;
        }
        for (i = 0; i < (s16)b->x; i++) {
            u32 cx;
            s32 cell, tile;
            u32 x0, x1, y0, y1;
            POLY_FT4 *q;

            PS1_ORDER();
            cx = (s16)c->x + i;
            if (cx >= mapw) {
                continue;
            }
            cell = (s32)mapw * ((s16)c->y + j) + (s32)cx;
            if ((s8)(PS1_P(u8, D_8009882C)[cell >> 3] << (cx & 7)) < 0) {
                continue;
            }
            {
                POLY_FT4 *np = PS1_P(POLY_FT4, *MOJI_PRIM_PTR);
                *MOJI_PRIM_PTR = PS1_A(np + 1);
                q = np;
            }
            *(u32 *)q = 0x09000000;
            PS1_ORDER();
            scale = D_80098034;
            *(u32 *)&q->r0 = 0x2EC0C0C0;
            x0 = (u32)(s16)a->x + (u32)i * (u32)scale;
            x1 = x0 + (u32)scale;
            y1 = (u32)(s16)a->y - (u32)j * (u32)scale;
            y0 = y1 - (u32)scale;
            *(u32 *)&q->x0 = (y0 << 16) | (x0 & 0xFFFF);
            *(u32 *)&q->x1 = (y0 << 16) | (x1 & 0xFFFF);
            *(u32 *)&q->x2 = (y1 << 16) | (x0 & 0xFFFF);
            *(u32 *)&q->x3 = (y1 << 16) | (x1 & 0xFFFF);
            PS1_ORDER();
            tile = *(PS1_P(u8, D_8009878C) + ((s16)c->y + j) * (s32)mapw + ((s16)c->x + i));
            switch (tile) {
            case 0:
            default:
                *(u32 *)&q->u0 = 0x3E748109;
                *(u32 *)&q->u1 = 0xD810F;
                *(u32 *)&q->u2 = 0x8709;
                *(u32 *)&q->u3 = 0x870F;
                break;
            case 1:
                *(u32 *)&q->u0 = 0x3E748101;
                *(u32 *)&q->u1 = 0xD8107;
                *(u32 *)&q->u2 = 0x8701;
                *(u32 *)&q->u3 = 0x8707;
                break;
            case 2:
                *(u32 *)&q->u0 = 0x3E748111;
                *(u32 *)&q->u1 = 0xD8117;
                *(u32 *)&q->u2 = 0x8711;
                *(u32 *)&q->u3 = 0x8717;
                break;
            case 3:
                *(u32 *)&q->u0 = 0x3E748119;
                *(u32 *)&q->u1 = 0xD811F;
                *(u32 *)&q->u2 = 0x8719;
                *(u32 *)&q->u3 = 0x871F;
                break;
            case 4:
                *(u32 *)&q->u0 = 0x3E748121;
                *(u32 *)&q->u1 = 0xD8127;
                *(u32 *)&q->u2 = 0x8721;
                *(u32 *)&q->u3 = 0x8727;
                break;
            case 5:
                *(u32 *)&q->u0 = 0x3E748129;
                *(u32 *)&q->u1 = 0xD812F;
                *(u32 *)&q->u2 = 0x8729;
                *(u32 *)&q->u3 = 0x872F;
                break;
            case 6:
                *(u32 *)&q->u0 = 0x3E748131;
                *(u32 *)&q->u1 = 0xD8137;
                *(u32 *)&q->u2 = 0x8731;
                *(u32 *)&q->u3 = 0x8737;
                break;
            case 7:
                *(u32 *)&q->u0 = 0x3E748139;
                *(u32 *)&q->u1 = 0xD813F;
                *(u32 *)&q->u2 = 0x8739;
                *(u32 *)&q->u3 = 0x873F;
                break;
            case 8:
                *(u32 *)&q->u0 = 0x3E748141;
                *(u32 *)&q->u1 = 0xD8147;
                *(u32 *)&q->u2 = 0x8741;
                *(u32 *)&q->u3 = 0x8747;
                break;
            case 9:
                *(u32 *)&q->u0 = 0x3E748149;
                *(u32 *)&q->u1 = 0xD814F;
                *(u32 *)&q->u2 = 0x8749;
                *(u32 *)&q->u3 = 0x874F;
                break;
            case 10:
                *(u32 *)&q->u0 = 0x3E748909;
                *(u32 *)&q->u1 = 0xD890F;
                *(u32 *)&q->u2 = 0x8F09;
                *(u32 *)&q->u3 = 0x8F0F;
                break;
            case 11:
                *(u32 *)&q->u0 = 0x3E748901;
                *(u32 *)&q->u1 = 0xD8907;
                *(u32 *)&q->u2 = 0x8F01;
                *(u32 *)&q->u3 = 0x8F07;
                break;
            case 12:
                *(u32 *)&q->u0 = 0x3E748911;
                *(u32 *)&q->u1 = 0xD8917;
                *(u32 *)&q->u2 = 0x8F11;
                *(u32 *)&q->u3 = 0x8F17;
                break;
            case 13:
                *(u32 *)&q->u0 = 0x3E748919;
                *(u32 *)&q->u1 = 0xD891F;
                *(u32 *)&q->u2 = 0x8F19;
                *(u32 *)&q->u3 = 0x8F1F;
                break;
            case 14:
                *(u32 *)&q->u0 = 0x3E748921;
                *(u32 *)&q->u1 = 0xD8927;
                *(u32 *)&q->u2 = 0x8F21;
                *(u32 *)&q->u3 = 0x8F27;
                break;
            case 15:
                *(u32 *)&q->u0 = 0x3E748929;
                *(u32 *)&q->u1 = 0xD892F;
                *(u32 *)&q->u2 = 0x8F29;
                *(u32 *)&q->u3 = 0x8F2F;
                break;
            case 16:
                *(u32 *)&q->u0 = 0x3E748931;
                *(u32 *)&q->u1 = 0xD8937;
                *(u32 *)&q->u2 = 0x8F31;
                *(u32 *)&q->u3 = 0x8F37;
                break;
            case 17:
                *(u32 *)&q->u0 = 0x3E748939;
                *(u32 *)&q->u1 = 0xD893F;
                *(u32 *)&q->u2 = 0x8F39;
                *(u32 *)&q->u3 = 0x8F3F;
                break;
            case 18:
                *(u32 *)&q->u0 = 0x3E748941;
                *(u32 *)&q->u1 = 0xD8947;
                *(u32 *)&q->u2 = 0x8F41;
                *(u32 *)&q->u3 = 0x8F47;
                break;
            case 19:
                *(u32 *)&q->u0 = 0x3E748949;
                *(u32 *)&q->u1 = 0xD894F;
                *(u32 *)&q->u2 = 0x8F49;
                *(u32 *)&q->u3 = 0x8F4F;
                break;
            }
            PS1_ORDER();
            ot = &PS1_P(DispBuf, *disp)->ot;
            addPrim(ot, q);
        }
    }

    PS1_ORDER();
    area = PS1_P(DR_AREA, *MOJI_PRIM_PTR);
    *MOJI_PRIM_PTR = PS1_A(area + 1);
    PS1_ORDER();
    r.x = d->x;
    r.y = d->y + (*(u8 *)MEMMAP_PTR(SCRATCHPAD(0)) << 8);
    r.w = d->w;
    r.h = d->h;
    SetDrawArea(area, &r);
    PS1_ORDER();
    ot = &PS1_P(DispBuf, *disp)->ot;
    addPrim(ot, area);
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", func_8005E144);
#endif

/* a flat four-point polygon (Psy-Q POLY_F4): 0x18 bytes, tag + colour/code word + four (x, y) */
typedef struct {
    P_TAG tag;
    u8 r0;
    u8 g0;
    u8 b0;
    u8 code;
    s16 x0;
    s16 y0;
    s16 x1;
    s16 y1;
    s16 x2;
    s16 y2;
    s16 x3;
    s16 y3;
} PolyF4;

/* draws a semi-transparent grey rectangle: a POLY_F4 from the scratchpad primitive pointer (+0x70), linked into the
 * ordering table of D_80098934's DispBuf */
void func_8005E9F8(RectU16 *rect) {
    PolyF4 *poly = PS1_P(PolyF4, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x70)));
    DispBuf *buf;
    u32 *disp; /* the extern's address in a local: found with the permuter, it decides where cc1 puts the load */

    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x70)) = PS1_A(poly + 1);
    *(u32 *)poly = 0x05000000;
    PS1_SET_BYTE_QUAD(poly->r0, poly->g0, poly->b0, poly->code, 0x80, 0x80, 0x80, 0x2A);
    poly->x0 = poly->x2 = rect->x; /* rect->x and rect->y are read twice: a cached local of each gives 3 differing lines, 176 -> 172 B (formlint) */
    poly->x1 = poly->x3 = rect->x + rect->w;
    poly->y0 = poly->y1 = rect->y; /* (the same: 3 differing lines with a cached local) */
    poly->y2 = poly->y3 = rect->y + rect->h;
    disp = D_80098934;
    buf = PS1_P(DispBuf, disp[0]);
    addPrim(&buf->ot, poly);
}

/* the corner colours of one band: four words (the symbols D_80098070, D_80098074 and D_80098078 are the fields of the first row) */
typedef struct {
    u32 c0;
    u32 c1;
    u32 c2;
    u32 c3;
} BandColors;
PS1_LAYOUT(BandColors, 16);
extern BandColors Map_backdrop_colors[]; /* two rows, the upper and the lower band */

/* Draws the map's backdrop: two Gouraud quads (POLY_G4, code 0x38) that cover the 320 x 240 screen, the upper band from y 0 to 120 and the lower from 120 to 240, with the corner colours of the band's four words
 * in the row of Map_backdrop_colors (the first corner's word gets the code byte), linked into the ordering table of D_80098934's DispBuf. The argument (Map_view_update passes its screen rectangle)
 * is not used. */
void Map_backdrop_draw(RectU16 *unused) {
    s32 i = 0;
    u32 *spp = (u32 *)MEMMAP_PTR(SCRATCHPAD(0x70));

    for (; i < 2; i++) {
        POLY_G4 *quad = PS1_P(POLY_G4, *spp);
        u32 corner3;
        u32 dbp;

        *spp = PS1_A(quad + 1);
        *(u32 *)quad = 0x08000000;
        *(u32 *)&quad->r0 = Map_backdrop_colors[i].c0;
        *(u32 *)&quad->r0 = *(u32 *)&quad->r0 | 0x38000000;
        *(u32 *)&quad->r1 = Map_backdrop_colors[i].c1;
        *(u32 *)&quad->r2 = Map_backdrop_colors[i].c2;
        corner3 = Map_backdrop_colors[i].c3;
        dbp = D_80098934[0];
        quad->x0 = quad->x2 = 0;
        quad->x1 = quad->x3 = 0x140;
        quad->y0 = quad->y1 = 60 * (2 * i);
        quad->y2 = quad->y3 = (i + 1) * 120;
        *(u32 *)&quad->r3 = corner3;
        PS1_ORDER();
        addPrim(&PS1_P(DispBuf, dbp)->ot, quad);
    }
}

extern s16 D_800BBD96[]; /* extent unknown; incomplete array preserves absolute addressing */

/* Sets the halfword D_800BBD94. */
void func_8005EBA4(s16 value) {
    D_800BBD94[0] = value;
}

/* Sets the halfword D_800BBD96. */
void func_8005EBB4(s16 value) {
    D_800BBD96[0] = value;
}

/* Returns the halfword D_800BBD94, sign-extended by lh. Its caller uses the full result directly. */
s32 func_8005EBC4(void) {
    return D_800BBD94[0];
}

/* Returns the halfword D_800BBD96, sign-extended by the lh. Returned as s32: the callers in the asm use v0 as it comes, and an s16 return makes
 * cc1 sign-extend it again in each C caller. */
s32 func_8005EBD4(void) {
    return D_800BBD96[0];
}

extern u8 D_800A38F8[];
extern u32 D_800A38F0[];

/* Step 1 of main state 4 (func_80015FE8) runs this: it clears the state word D_800A38F0 (func_8005EC34 dispatches on its first byte) and copies four bytes
 * into D_800A38F8..D_800A38FB: the three scenario-flag list bytes D_800B5600..D_800B5602 and the mode byte D_800B5320. What the copy is for is not known (a snapshot of the world
 * the screen reads), so the name stays. */
void func_8005EBE4(void) {
    D_800A38F0[0] = 0;
    D_800A38F8[0] = D_800B5600[0];
    D_800A38F8[1] = D_800B5600[1];
    D_800A38F8[2] = D_800B5600[2];
    D_800A38F8[3] = D_800B5320[0];
}

extern u32 D_8008DBB0[]; /* per step number: PS1 code address of the step routine (no bounds check) */

/* The step of main state 4's step 2 (func_80015FE8 adds its answer to the step number): runs func_80062368 (the frame's display work) and then the routine D_8008DBB0 gives for the signed first
 * byte of the state word D_800A38F0 (the routine gets the word's address), returning its answer. Which routines the table holds is not known (the screen is not identified), so the name stays. */
s32 func_8005EC34(void) {
    func_80062368();
    return PS1_FN(StateStepFn, D_8008DBB0[*(s8 *)D_800A38F0])(D_800A38F0); /* PS1-layout: the first byte of the word */
}

extern u32 D_8008CB94[]; /* PS1 address of the text the START screen shows (read whole) */

/* The first step of the screen main state 4's step 2 selects with the state word's first byte 0 (entry 0 of D_8008DBB0; func_8005EC34 calls it with the word's address): closes the message windows, shows
 * the text D_8008CB94 in slot 0, calls Screen_fx_start(0, 0x20006) and func_80061E0C, sets the state word to 1 and answers 0 (no step is added). The screen is not identified, so the name stays. */
s32 func_8005EC80(u32 *state_word) {
    Moji_work_stop_all();
    func_8005382C(0, D_8008CB94[0], -1);
    Screen_fx_start(0, 0x20006);
    func_80061E0C();
    *state_word = 1;
    return 0;
}
