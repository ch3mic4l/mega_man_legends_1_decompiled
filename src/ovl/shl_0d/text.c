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

extern u32 Shl0d_state_handlers[];

/* Runs the state handler of a stage record: calls the function that the table Shl0d_state_handlers holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void Stg_dispatch_state(StgRec *obj) {
    PS1_FN(StgFn, Shl0d_state_handlers[obj->f08])(obj);
}

s32 func_8001A050(s32 arg0, StgPos *arg1);
s32 Shl_test_player_effect_end(StgRec *rec);
void Shl_update_beam_transform(StgRec *rec);
void func_800D8D08(StgRec *rec);
s32 Shl_probe_beam_path(StgRec *rec);
s32 Shl_test_beam_contact(StgRec *rec);
void func_8002F9C4(u8 *rec, u8 *arg1);
extern u8 D_800D9258[8];
extern u8 D_800D9260[8];
extern s32 D_800D9268[8];
extern s32 D_800D9288[8];
extern u8 D_800D92A8[12];

/* Init: Nearobj_mask_clear(f0D), then f08 = 1 and f09, state, f0B, f0C, f0D, f0E, f0F = 0, f00 |= 6, f06 |= 0x20. With
 * variant = byte 2 of the player's row 0xD: byte +0xBD = 8, +0xBE = D_800D9260[variant], +0xBF = D_800D9258[variant],
 * fC0 = D_800D9268[variant], fC4 = func_800375D4(D_800B51B0, 0xD), word +0xC8 = D_800D9288[variant]. Then Shl_update_beam_transform(rec),
 * fB4 = 0x02808080, func_8002F9C4(rec, 0), clears the 16 words from +0xCC, f78 = D_800D92A8, func_800D8D08(rec) and
 * func_8001A050(0x136, &pos). */
/* State 0: seeds the beam from the variant in the player's slot-0xD row (widths,
 * lengths, contact value), builds its transform and contact segments, registers the
 * record and plays sound 0x136. */
void Shl_initialize_segmented_beam(StgRec *rec) {
    u8 variant; /* narrow, as the original (lbu then andi 0xFF): a u32/s32 index changes 12 lines and shrinks the function from 328 to 324 bytes */
    u8 i; /* narrow loop count, as the original (andi 0xFF, sltiu 0x10): a u32 changes 13 lines and shrinks the function from 328 to 316 bytes */
    u8 *row_byte;

    Nearobj_mask_clear(rec->f0D);
    /* Byte 2 of the player's slot-0xD row (+0x55E; the per-slot rows of Player_work, actorhelpers.h), its declared field. The original forms
     * this address right after Nearobj_mask_clear (lui/addiu 0x800B570E at +0x70, in a0) and holds it across the record stores to the load at
     * +0xA4, then derives func_800375D4's argument from it (addiu -0x55E): the one-use pointer of D7 R1 (11-02/11-11), set once after the call
     * with no call before its use. Set at the read instead it also matches, but not early; a direct field read is 8 lines off (score 675). */
    row_byte = &((PL_WORK *)D_800B51B0)->f4F4.pad53D[0x21];
    rec->f08 = 1;
    rec->f09 = 0;
    rec->state = 0;
    rec->f0B = 0;
    rec->f0C = 0;
    rec->f0D = 0;
    rec->f0E = 0;
    rec->f0F = 0;
    rec->f00 |= 6;
    rec->f06 |= 0x20;
    variant = *row_byte;
    *((u8 *)rec + 0xBD) = 8; /* PS1-layout */
    *((u8 *)rec + 0xBE) = D_800D9260[variant]; /* PS1-layout */
    *((u8 *)rec + 0xBF) = D_800D9258[variant]; /* PS1-layout */
    rec->fC0 = D_800D9268[variant];
    rec->fC4 = func_800375D4(D_800B51B0, 0xD);
    *(s32 *)((u8 *)rec + 0xC8) = D_800D9288[variant]; /* PS1-layout */
    Shl_update_beam_transform(rec);
    rec->fB4 = 0x02808080;
    func_8002F9C4((u8 *)rec, 0);
    for (i = 0; i < 16; i++) {
        *(s32 *)((u8 *)rec + 0xCC + i * 4) = 0; /* PS1-layout */
    }
    rec->f78 = PS1_A(D_800D92A8);
    func_800D8D08(rec);
    func_8001A050(0x136, &rec->pos);
}


/* Per-frame step: sets the byte at +0xBD to n + 8 when n < 0x40, else to 0x40. When Shl_test_player_effect_end returns nonzero (low byte) it plays sound
 * 0x137 at pos and releases the record (func_80031930). Otherwise it replaces the byte +0xBD with a nonzero Shl_probe_beam_path result, stores
 * 0x02808080 in fB4 when Shl_test_beam_contact is nonzero, and tests the halfword at PL_WORK+0x562: when it is 0 it plays sound 0x137 and releases
 * the record; else it decrements it (unless it is 0x7FFF) and calls Shl_update_beam_transform and func_800D8D08. */
/* Proposed Shl_update_segmented_beam: grow the beam level and probe its path.
 * The player gate or timer ends it with sound 0x137; otherwise refresh the
 * transform and contact segments. FUNCTIONAL with an assembly-derived test. */
/* Per-frame step of a lit effect: the level byte +0xBD grows by 8 up to 0x40, and Shl_test_player_effect_end (nonzero low byte) ends the effect at once with
 * sound 0x137. Otherwise Shl_probe_beam_path may replace the level, Shl_test_beam_contact lights the colour +0xB4 (0x02808080), and the player's timer +0x562
 * decides: at 0 the record is freed with sound 0x137, else it is counted down (unless 0x7FFF) and the record is redrawn (Shl_update_beam_transform) and stepped
 * (func_800D8D08). */
/* FAKEMATCH(D7): the byte pair +0xBC is reached through a pointer taken at entry and used again after Shl_test_player_effect_end (one distinct field, refused 2026-10-26 / 11-02) */
void func_800D8988(StgRec *rec) {
    u8 *pair;
    s16 *timer;
    u32 level;
    s32 new_level;

    pair = (u8 *)rec + 0xBC; /* PS1-layout */
    level = pair[1]; /* PS1-layout */
    pair[1] = (level < 0x40) ? level + 8 : 0x40; /* PS1-layout */
    if ((Shl_test_player_effect_end(rec) & 0xFF) != 0) { /* the result is tested as a byte: without the mask 8 lines differ and the function shrinks from 228 to 224 bytes */
        func_8001A050(0x137, &rec->pos);
        func_80031930((u8 *)rec);
    } else {
        new_level = Shl_probe_beam_path(rec);
        if (new_level != 0) {
            pair[1] = new_level; /* PS1-layout */
        }
        if (Shl_test_beam_contact(rec) != 0) {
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
            Shl_update_beam_transform(rec);
            func_800D8D08(rec);
        }
    }
}

/* The copy of shl_0c's Shl_test_player_effect_end (identical code): 0 when the flags share a bit and func_8004324C returns nonzero, else 1.
 * The record parameter is unused: func_800D8988 passes it (the a0 move in the call's delay slot), which shl_0c's copy does not. */
s32 Shl_test_player_effect_end(StgRec *rec) {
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
/* Builds the player-aimed beam matrix and the current/saved positions from
 * D_800B5578, then derives its path step and scales width and the level-dependent
 * length. Called by the initializer and each live update. */
void Shl_update_beam_transform(StgRec *rec) {
    MATRIX *matrix;
    VECTOR vector;
    SVECTOR angles;
    StgPos origin;
    s32 width_scale;
    u32 pos_x;
    u32 pos_y;
    u32 pos_z;

    matrix = (MATRIX *)((u8 *)rec + 0x8C); /* PS1-layout */
    angles.vx = func_80039B80();
    angles.vy = (u16)D_800B5206[0] & 0xFFF;
    angles.vz = (*(u16 *)MEMMAP_PTR(SCRATCHPAD(0x2)) & 0xF) << 8;
    RotMatrixYXZ(&angles, matrix);
    vector.vz = 0x1000;
    vector.vy = 0x1000;
    vector.vx = 0x1000;
    ScaleMatrix(matrix, &vector);
    angles.vx = 0;
    angles.vy = 0;
    angles.vz = -0x1000;
    ApplyMatrix(matrix, &angles, &vector);
    rec->f44 = (u32)(vector.vx * 0xF) >> 3;
    rec->f46 = (u32)(vector.vy * 0xF) >> 3; /* vector.vx/vy/vz are read twice each (here and with the byte +0xBF below): a local for them changes the code */ /* NEEDED reloads: caching vector.vx/vy/vz changes 14/25/14 lines, 592 -> 588 B. */
    rec->f48 = (u32)(vector.vz * 0xF) >> 3;
    origin = *(StgPos *)D_800B5578;
    ((StgMove *)rec)->fix.x = (s32)((u32)origin.x << 16) + (s32)((u32)rec->f44 << 8);
    ((StgMove *)rec)->fix.y = (s32)((u32)origin.y << 16) + (s32)((u32)rec->f46 << 8);
    ((StgMove *)rec)->fix.z = (s32)((u32)origin.z << 16) + (s32)((u32)rec->f48 << 8);
    pos_x = *(u16 *)((u8 *)rec + 0x1E); /* PS1-layout */
    pos_y = *(u16 *)((u8 *)rec + 0x22); /* PS1-layout */
    pos_z = *(u16 *)((u8 *)rec + 0x26); /* PS1-layout */
    ((StgMove *)rec)->pos.x = pos_x;
    PS1_SET_BYTE_PAIR_HALF(rec->fAC, rec->fAD, pos_x);
    ((StgMove *)rec)->pos.y = pos_y;
    rec->fAE = pos_y;
    ((StgMove *)rec)->pos.z = pos_z;
    rec->fB0 = pos_z;
    ((StgMove *)rec)->fix2 = ((StgMove *)rec)->fix;
    ((StgMove *)rec)->pos2 = ((StgMove *)rec)->pos;
    rec->f44 = (s32)(vector.vx * *(s8 *)((u8 *)rec + 0xBF)) >> 4; /* PS1-layout */
    rec->f46 = (s32)(vector.vy * *(s8 *)((u8 *)rec + 0xBF)) >> 4; /* PS1-layout */
    width_scale = *(s32 *)((u8 *)rec + 0xC8); /* PS1-layout */
    rec->f48 = (s32)(vector.vz * *(s8 *)((u8 *)rec + 0xBF)) >> 4; /* PS1-layout */
    vector.vy = width_scale;
    vector.vx = width_scale;
    vector.vz = *(s8 *)((u8 *)rec + 0xBE) * *((u8 *)rec + 0xBD); /* PS1-layout */
    ScaleMatrix(matrix, &vector);
}

/* Proposed Shl_update_beam_contact: register each full beam segment and short
 * tail with func_8003430C, then clear the segment contact results. Called at
 * initialization and live updates; FUNCTIONAL with an assembly-derived test. */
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
/* FUNCTIONAL: 4 lines off, 768 / 776 B (the tail's own offset local closed the saved-register
 * rotation and the clears take segment * 8 directly, m7-codegen3fix). The rest is two hi/lo-hazard
 * nops (the 8 B) and one v0/v1 choice for start_step. The PS1 build retains the assembly. */
void func_800D8D08(StgRec *rec) {
    VECTOR step;
    SVECTOR end_pos;
    SVECTOR start_pos;
    Shl0dBeam *beam;
    u8 segment;
    s32 segment_offset;
    u8 end_step;
    u8 start_step;
    s32 tail_steps;

    PS1_RESIDUE(end_pos.pad);
    PS1_RESIDUE(start_pos.pad);
    step.vx = rec->f44 * 256;
    step.vy = rec->f46 * 256;
    step.vz = rec->f48 * 256;
    beam = (Shl0dBeam *)((u8 *)rec + 0xBC); /* PS1-layout */
    for (segment = 0; segment < (beam->count >> 3); segment++) {
        segment_offset = segment * 8;
        end_step = segment_offset | 6;
        start_step = segment_offset | 1;
        end_pos.vx = (s32)((u32)((StgMove *)rec)->fix.x + (u32)step.vx * end_step) >> 16;
        end_pos.vy = (s32)((u32)((StgMove *)rec)->fix.y + (u32)step.vy * end_step) >> 16;
        end_pos.vz = (s32)((u32)((StgMove *)rec)->fix.z + (u32)step.vz * end_step) >> 16;
        start_pos.vx = (s32)((u32)((StgMove *)rec)->fix.x + (u32)step.vx * start_step) >> 16;
        start_pos.vy = (s32)((u32)((StgMove *)rec)->fix.y + (u32)step.vy * start_step) >> 16;
        start_pos.vz = (s32)((u32)((StgMove *)rec)->fix.z + (u32)step.vz * start_step) >> 16;
        func_8003430C((u8 *)&end_pos, beam->width, (u8 *)&start_pos, beam->width, 0x200, 0x4000, rec->f01, (u8 *)rec + 0xCC + segment * 4, beam->color | 0x08000000, 0, 0x80); /* PS1-layout */
        *(u32 *)((u8 *)rec + segment * 8 + 0xCC) = 0; /* PS1-layout */
        *(u32 *)((u8 *)rec + segment * 8 + 0xD0) = 0; /* PS1-layout */
    }
    tail_steps = beam->count & 7;
    if (tail_steps != 0 && segment < 8) {
        s32 tail_offset = segment * 8;
        end_step = tail_offset | tail_steps;
        start_step = tail_offset;
        end_pos.vx = (s32)((u32)((StgMove *)rec)->fix.x + (u32)step.vx * end_step) >> 16;
        end_pos.vy = (s32)((u32)((StgMove *)rec)->fix.y + (u32)step.vy * end_step) >> 16;
        end_pos.vz = (s32)((u32)((StgMove *)rec)->fix.z + (u32)step.vz * end_step) >> 16;
        start_pos.vx = (s32)((u32)((StgMove *)rec)->fix.x + (u32)step.vx * start_step) >> 16;
        start_pos.vy = (s32)((u32)((StgMove *)rec)->fix.y + (u32)step.vy * start_step) >> 16;
        start_pos.vz = (s32)((u32)((StgMove *)rec)->fix.z + (u32)step.vz * start_step) >> 16;
        func_8003430C((u8 *)&end_pos, beam->width, (u8 *)&start_pos, beam->width, 0x200, 0x4000, rec->f01, (u8 *)rec + 0xCC + segment * 4, beam->color | 0x08000000, 0, 0x80); /* PS1-layout */
        *(u32 *)((u8 *)rec + segment * 8 + 0xCC) = 0; /* PS1-layout */
        *(u32 *)((u8 *)rec + segment * 8 + 0xD0) = 0; /* PS1-layout */
    }
}

#else
INCLUDE_ASM("asm/us/ovl/shl_0d/nonmatchings/text", func_800D8D08);
#endif

s32 func_80049C54(u8 *pos, u8 *pos2, s32 *vec, u32 arg3);
u8 *func_80031618(void);

/* Steps along the shot's path: for each of the beam_bytes[1] segments the point at step j (fix + step * j, the 16.16 upper halves) is probed from the point at
 * step segment = j - 1 (func_80049C54, the vector D_800D92A8, every class); on a hit a kind-1 effect record (func_80031618) of type 0x8A is placed at the
 * segment's start unless the scratchpad word's bits 0-1 are set, and the segment number segment + 1 is returned; 0 when nothing is hit. */
s32 Shl_probe_beam_path(StgRec *rec) {
    u8 *beam_bytes;
    StgFx *fx;
    StgPos32 step; /* a struct, as the original: it lives on the stack (sp+0x10, reloaded every iteration), three scalars take registers and the frame changes */
    StgPos end_pos;
    StgPos start_pos;
    s32 step_x;
    s32 step_y;
    s32 step_z;
    u8 segment; /* narrow step count, as the original (andi 0xFF before the multiplies, the test and the return): a u32 changes 54 lines and shrinks the function from 492 to 480 bytes */

    PS1_RESIDUE(end_pos.w); /* func_80049C54 copies eight bytes from each of its two points, so the unwritten fourth halfword is read */
    PS1_RESIDUE(start_pos.w);
    beam_bytes = (u8 *)rec + 0xBC; /* PS1-layout */
    step.x = (s32)((u32)rec->f44 << 8);
    step.y = (s32)((u32)rec->f46 << 8);
    step.z = (s32)((u32)rec->f48 << 8);
    for (segment = 0; segment < beam_bytes[1]; segment++) { /* PS1-layout: the segment count byte +0xBD */
        /* The next step's number as a byte, as the original (andi on its own loop register: cc1 strength-reduces the expression); a u8 local for it
         * computes it at the loop's top instead and changes the loop's registers. */
        step_x = step.x;
        step_y = step.y;
        step_z = step.z;
        end_pos.x = (((StgMove *)rec)->fix.x + step_x * (u8)(segment + 1)) >> 16;
        end_pos.y = (((StgMove *)rec)->fix.y + step_y * (u8)(segment + 1)) >> 16;
        end_pos.z = (((StgMove *)rec)->fix.z + step_z * (u8)(segment + 1)) >> 16;
        start_pos.x = (((StgMove *)rec)->fix.x + step_x * segment) >> 16;
        start_pos.y = (((StgMove *)rec)->fix.y + step_y * segment) >> 16;
        start_pos.z = (((StgMove *)rec)->fix.z + step_z * segment) >> 16;
        if (func_80049C54((u8 *)&end_pos, (u8 *)&start_pos, (s32 *)D_800D92A8, 0xFFFF) != 0) {
            if (!(*(u16 *)MEMMAP_PTR(SCRATCHPAD(0x2)) & 3)) {
                fx = (StgFx *)func_80031618();
                if (fx != NULL) {
                    fx->kind = 1;
                    fx->f2 = 0x8A;
                    fx->f3 = 1;
                    fx->f1C = start_pos.x;
                    fx->f1E = start_pos.y;
                    fx->f20 = start_pos.z;
                }
            }
            return segment + 1;
        }
    }
    return 0;
}

/* With segment_count = byte +0xBD >> 3: returns 1 if any of the first segment_count words at +0xCC (stride 8) has a bit outside
 * PSX_TAG_ADDR_MASK set, else 0. */
s32 Shl_test_beam_contact(StgRec *rec) {
    u8 segment_count; /* NEEDED: widening to u32/s32 changes 3/4 lines, 92 -> 88 B. */
    u8 segment; /* asm: `andi v0,v1,0xff` narrows the counter (v1) that an addiu steps */ /* NEEDED: u32/s32 changes 13/14 lines, 92 -> 88 B. */

    segment_count = *((u8 *)rec + 0xBD) >> 3; /* PS1-layout */
    for (segment = 0; segment < segment_count; segment++) { /* narrow u8 count and index, as the original */
        if (*(u32 *)((u8 *)rec + 0xCC + segment * 8) & ~PSX_TAG_ADDR_MASK) { /* PS1-layout; the top byte of the word */
            return 1;
        }
    }
    return 0;
}
