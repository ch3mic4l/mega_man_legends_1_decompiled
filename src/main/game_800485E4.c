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
#include "stgreq.h"
#include "gauge.h"
#include "rec16.h"
#include "bearing.h"
#include "hud.h"
#include "stage_id.h"
#include "reqrec.h"

#define MOJI_PRIM_PTR ((u32 *)MEMMAP_PTR(SCRATCHPAD(0x70)))

extern s8 Game_stage[]; /* the stage number and its sub-number, two bytes */
/* The display-buffer address: a scalar, addressed by lui/%lo (config/compilers.yaml absolute_externs: D1 amendment 2026-11-27, the twenty-eighth, user 2026-11-27
 * mainq1 Q1), as in game.c; the other main files keep the [] form. Moji_sub_0A_frame_flash loads it once for both reads of its last addPrim, which only a scalar
 * gives; the file's other readers read it directly (each still MATCHES). */
extern u32 D_80098934;

/* DATA-OK: code, not data. The hex literals here are field offsets, scratchpad addresses and masks; the unit passed the hygiene check's 1024-literal
 * limit as more of its functions became C. */

typedef struct {
    s32 x;
    s32 y;
    s32 z;
} Vec3i;

typedef void TransFn(u8 *rec);
extern u32 Scene_door_phase_handlers[]; /* per door phase (byte +4 of the record): PS1 code address of its handler (Scene_door_phase0..2) */

/* Dispatches the current phase of the door transition. The scene
 * transition loop passes D_800C4C48, and its phase byte selects the
 * handler in Scene_door_phase_handlers. */
void Scene_door_dispatch(u8 *scene) {
    PS1_FN(TransFn, Scene_door_phase_handlers[scene[4]])(scene);  /* PS1-layout: the phase byte +4 */
}

extern u32 D_8008A9D4[]; /* per transfer kind (the top six bits of the request's h10): a word for D_800BC7F0 */
extern u32 Scene_door_handler_rows[]; /* the routine table the record's +0xA4 is set to */
extern u8 D_800BC730[]; /* an object record (game_80017618.c); its word +0xC0 is the camera script pointer D_800BC7F0 (PS1-layout) */
s32 func_80042238(u8 *rec);

/* Starts the door transition and waits for the player to be ready.
 * Selects the camera script from the transfer kind, installs the phase
 * table and clears the step counter before advancing to phase 1. */
void Scene_door_phase0(u8 *scene) {
    PL_WORK *player = (PL_WORK *)D_800B51B0;
    Stg_req *request = Stage_request;

    switch (scene[5]) {  /* PS1-layout: the step byte +5 */
    case 0:
        player->f06 |= 3;
        func_8002EE90(8, 0x80);
        scene[5] = scene[5] + 1;  /* PS1-layout */
        /* fallthrough */
    case 1:
        if (func_80042238(D_800B51B0) != 0) {
            *(u32 *)(D_800BC730 + 0xC0) = D_8008A9D4[(s16)request->h10 >> 10]; /* PS1-layout: D_800BC7F0 */
            *(u32 *)(scene + 0xA4) = PS1_A(Scene_door_handler_rows); /* PS1-layout */
            *(u32 *)(scene + 0xC) = 0; /* PS1-layout */
            scene[5] = 0;  /* PS1-layout */
            scene[4] = scene[4] + 1;  /* PS1-layout */
        }
        break;
    }
}

extern s8 D_800C356C[]; /* the request record's bytes mode, b18 and b19, by name: unsized, beyond the gp window */
extern u8 D_800C3571[];
extern u32 D_8008A9E4[]; /* per transfer kind (the top six bits of the request's ang): a word for D_800BC7F0 */
void Scene_door_wait_fade(u8 *rec);
void Camera_init_scene_motion(s32 x, s32 y, s32 z);
void Camera_step_scene_script(void);
void Scene_step_script_record(void);

/* Door transition phase 1. Place the player at the request's entry and destination points.
 * Coordinate the fades through the scene flags and load request, then advance to phase 2.
 * Run the camera updates after each step. */
void Scene_door_phase1(u8 *rec) {
    PL_WORK *pl = (PL_WORK *)D_800B51B0;
    Stg_req *req = Stage_request;
    /* s16 kept: widening `z_offset` to s32 gives 26 differing lines (formlint) */
    s16 z_offset;

    switch (rec[5]) {  /* PS1-layout: the step byte +5 */
    case 0:
        Camera_init_scene_motion(req->pos[0], req->pos[1], req->pos[2]);
        pl->kind = 3;
        pl->f09 = 1;
        pl->savedPos.x = req->pos[0] + (rsin((s16)req->h10) * 64 >> 12);
        pl->savedPos.y = pl->pos.y;
        z_offset = rcos((s16)req->h10) * 64 >> 12;
        pl->savedRot.x = 0;
        pl->savedRot.z = 0;
        pl->f448 = 0x30;
        pl->savedPos.z = req->pos[2] + z_offset;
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
            Camera_init_scene_motion(req->dst[0], req->dst[1], req->dst[2]);
            pl->kind = 3;
            pl->f09 = 1;
            pl->savedPos.x = req->dst[0] + (rsin((s16)req->ang) * 64 >> 12);
            pl->savedPos.y = req->dst[1] - 1;
            z_offset = rcos((s16)req->ang) * 64 >> 12;
            pl->savedRot.x = 0;
            pl->savedRot.z = 0;
            pl->f448 = 0x30;
            pl->savedPos.z = req->dst[2] + z_offset;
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
        Scene_door_wait_fade(rec);
        break;
    case 4:
    case 12:
        Sce_flag_clear(0x7B1);
        rec[5] = rec[5] + 1;  /* PS1-layout */
        break;
    case 13:
        if (Sce_flag_test(0x7B2) == 0) {
            Sce_flag_clear(0x7B0);
            func_8001DA8C(0x7B3);
            rec[5] = 0;  /* PS1-layout */
            rec[4] = rec[4] + 1;  /* PS1-layout */
        }
        break;
    }
    Camera_step_scene_script();
    Scene_step_script_record();
}

extern u8 D_800A395C[]; /* outside the gp window; [] keeps absolute addressing */
void func_80042314(u8 *);
void Camera_reset_to_player(void);

/* Finishes the door transition after the destination fade. Resets the
 * player action and camera, clears scene flag 0x7B3 and releases
 * the transition record. The word clear of player +8 matches at 92 B.
 * Four field-byte stores produce 112 B. */
void Scene_door_phase2(u8 *scene) {
    PL_WORK *player = (PL_WORK *)D_800B51B0;

    func_80042314(D_800B51B0);
    PS1_SET_BYTE_QUAD(player->kind, player->f09, player->f0A, player->f0B, 0, 0, 0, 0);
    D_800A395C[0] = 1;
    Camera_reset_to_player();
    Sce_flag_clear(0x7B3);
    scene[0] = 0; /* PS1-layout */
}

extern u8 Scene_door_fade_wait_frames[]; /* per stage number: the frame count that step 3 of the fade waits for */
extern u16 D_800C0F96[]; /* a row of Game_work: set from the player's halfword +0x124 while the fade runs, cleared when it is over */

/* Step 3 / 11 of Scene_door_phase1 (the record's byte +0xA is its own step; the word +0x10 is a frame counter that another routine counts up): clears D_800C0F96, then
 * step 0 reads the number of frames to wait from Scene_door_fade_wait_frames by the stage number into byte +0xB, sets 0x20 in the player's byte +0xBD and goes to step 1; step 1 copies
 * the player's halfword +0x124 to D_800C0F96 and finishes once the counter is 0x25 or more; steps 2 and 3 are the same with the wait taken from byte +0xB (step 2 sets
 * the +0xBD bit and goes on to 3, step 3 finishes once byte +0xB is below the counter). Finishing moves the record to the next step of Scene_door_phase1 and its step
 * +0xA on, clears D_800C0F96 again, and replaces the +0xBD bit 0x20 by 0x40. */
void Scene_door_wait_fade(u8 *rec) {
    PL_WORK *pl = (PL_WORK *)D_800B51B0;
    u16 *p;
    u32 t;

    D_800C0F96[0] = 0;
    switch (rec[0xA]) {  /* PS1-layout: the record's step +0xA */
    case 0:
        rec[0xB] = Scene_door_fade_wait_frames[Game_stage[0]];  /* PS1-layout */
        ((PL_WORK *)D_800B51B0)->fBD |= 0x20;
        rec[0xA] = rec[0xA] + 1;  /* PS1-layout */
        /* fallthrough */
    case 1:
        p = D_800C0F96;
        /* Caching pl->f124 across the switch cases changes 13 linked lines (328 -> 324 B). */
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

/* Scene_door_phase0 installs Scene_door_handler_rows once func_80042238 on the player record returns nonzero.
 * The first cue runs this empty callback and the next row ends the table. */
void Scene_idle_door_cue(void) {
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

/* Convert X and Z to tile coordinates relative to the stage rectangle.
 * Return its row-major tile value or zero outside the rectangle. */
s32 Map_tile_in_stage_rect(s32 rectangle, s16 *position) {
    s32 rect_offset = (u32)rectangle << 3;
    u32 width = STAGE_RECT_W(rect_offset);
    u32 column = ((position[0] + 0x8000) >> 9) - STAGE_RECT_X(rect_offset);
    u32 height;
    u32 row;

    if (column >= width) {
        return 0;
    }
    height = STAGE_RECT_H(rect_offset);
    row = ((position[2] + 0x8000) >> 9) - STAGE_RECT_Y(rect_offset);
    if (row < height) {
        return PS1_P(s16, STAGE_RECT_WORD(rect_offset) + column * 2)[row * width];
    } else {
        return 0;
    }
}

/* Tests whether the point (halfwords x at 0 and z at 4, as Map_cell_index takes them) lies inside the map: 0 when it does, -1 when it does not. */
s32 Map_test_point_outside(StgPos *point) {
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
 * the halfword Map_ground_height tests for its chain-block choice); 0 when the tile is 0 or below. */
s32 Map_cell_tile_attr(s16 *point) {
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

void Map_part_slope_height(s16 *box, u16 part_type);

/* an 8-byte copy unit of byte alignment: its assignment is gcc's lwl / lwr, swl / swr block move */
typedef struct {
    u8 b[8];
} Bytes8;

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked against the asm by hand and by make nonmatching-check; the title-rung RAM compare (M7) is pending. */
void Map_set_probe_vector(Vec3i *vec);
s32 Map_cells_around_point(SVECTOR *pos, s32 list_empty);

/* The height probe: finds the highest floor under the point pos (8 bytes, copied to scratchpad 0xC0) that is not above `ceil`: for each cell
 * Map_cells_around_point lists, either the cell's own height (a negative tile: from its bits 8..12, relative to the offset at 0x12E, when the cell is the
 * one Map_cell_index names) or the box lists of the cell's record (table at scratchpad 0x4C, 12-byte records, positions at +0..+4, list at +8):
 * each box is tested (the table D_8008AA24 by its type), and each part of it that survives, not of the kind the class `cls` masks out, is cut by
 * Map_part_slope_height and lowers the candidate to its top, if it lies below it and above the probe point's bottom (halfword 0xC2; `dy` >= 0 also keeps
 * the candidate under the bottom). Repeats until the candidate stops moving. Returns it plus the offset at 0x12E. */
/* mainretry4: FUNCTIONAL, 66 differing lines, 904 bytes; see docs/hard/hard-m7-mainretry4.md. */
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
    Map_set_probe_vector((Vec3i *)vec);
    flip = (Pool_class_of_id(cls) == 0) << 15;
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
                                    Map_part_slope_height(box, part->type); /* PS1-layout */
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
 * Equivalence test: src/pc/functest/Map_ground_height.c. */
/* The ground height under a point (8 bytes at pos, copied to scratchpad 0xC0): the tile of its map cell (Map_cell_tile); at or below 0 it is a flat floor
 * and the result is ~((tile & 0x1F00) >> 1). A tile above 0 selects a record of the table at scratchpad 0x4C (the origin in its first three halfwords, the
 * box list of the chain block its word at +8 names, at +4 when the halfword at +6 has a bit in 0xFFF, else at +8): the scratchpad words 0x124, 0x128, 0x12C
 * are cleared, and each box (0x10 bytes: x0 x1 z0 z1, the part list at +8, the count at +0xC) whose test (D_8008AA24 by the high nibble of the first
 * part's type, called with the box and the type) accepts has its parts cut by Map_part_slope_height; a part whose top (box[4]) is below the candidate and whose
 * bottom (box[5]) is above the point's height (halfword 0xC2) lowers the candidate to its top. The result is the candidate (0x7FFF at the start). */
s32 Map_ground_height(s16 *pos) {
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
                    Map_part_slope_height(box, part->type);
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
INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", Map_ground_height);
#endif

s32 Map_probe_ceiling(SVECTOR *pos, s32 *vec, u32 arg2);

/* The upward height probe of the record: Map_probe_ceiling for its position halfwords at +0x14, the vector whose address is stored at +0x78 (0 = none, which
 * PS1_P keeps) and the byte at +1. Passes the probe's result on. */
s32 Map_probe_record_ceiling(u8 *rec) {
    return Map_probe_ceiling((SVECTOR *)(rec + 0x14) /* PS1-layout */, PS1_P(s32, *(u32 *)(rec + 0x78)) /* PS1-layout */, rec[1] /* PS1-layout */);
}

#ifdef NON_MATCHING
/* FUNCTIONAL: not matched (docs/hard.md, m7-userpath55; docs/hard/hard-m7-retry41m.md); equivalence test: src/pc/functest/Map_probe_ceiling.c. m7-retry41mfix2: the point
 * goes through a local snapshot, since the caller may pass scratchpad 0xBC and a direct struct copy to 0xC0 would overlap (undefined in C):
 * 106 differing lines (diff.py --nonmatching), 768 / 764 B, score 3,627 (the direct copy measured 74; two Bytes4 word copies 112 / 4,184). */

/* The ceiling probe, the upward sibling of func_80048EA4 (same cell walk and box lists, the point copied to scratchpad 0xC0 the same way). */
/* mainretry4: FUNCTIONAL, 109 differing lines, 768 bytes; see docs/hard/hard-m7-mainretry4.md. */
s32 Map_probe_ceiling(SVECTOR *pos, s32 *vec, u32 cls) {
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
    Map_set_probe_vector((Vec3i *)vec);
    mask = ((Pool_class_of_id(cls) == 0) << 15) ^ 0x8000;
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
INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", Map_probe_ceiling);
#endif

s32 Map_wall_probe(u8 *pos, s32 *vec, s32 dir, u32 arg3);

/* Probe along the actor's heading rounded to a quadrant.
 * For class zero, subtract the heading offset before rounding.
 * The probe uses the actor's position and optional vector. */
s32 Map_wall_probe_actor(u8 *rec) {
    s32 heading_offset;

    if (Pool_class_of_id(rec[1]) != 0) { /* PS1-layout: class byte at +1. */
        heading_offset = 0;
    } else {
        heading_offset = *(s16 *)(rec + 0x116); /* PS1-layout: signed heading offset at +0x116. */
    }
    /* PS1-layout: actor position +0x14, vector address +0x78, heading +0x56 and class byte +1. */
    return Map_wall_probe(rec + 0x14, PS1_P(s32, *(u32 *)(rec + 0x78)), ((*(s16 *)(rec + 0x56) - heading_offset + 0x200) >> 10) & 3, rec[1]);
}

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked against the asm by hand and by make nonmatching-check and by the native test src/pc/functest/Map_wall_probe.c (pc_functest); the title-rung RAM compare (M7) is pending.
 * Not matched (docs/hard/hard-m7-lane6.md): 110 differing lines, 1,076 vs 1,112 bytes, score 3,937 (m7-lane6big2; 172, 1,096 B, 7,771 before): the asm keeps 0x1F8000C0
 * in s8 for two of the result tests, does not sign-extend Map_tile_by_index's result, and keeps each result test's store apart where cc1 shares one. */
/* The wall probe, the sideways sibling of func_80048EA4 (same cell walk, box lists and parts; the point is copied to scratchpad 0xC0 the same way):
 * `dir` 0..3 picks the axis and the side (any other value tests no range, moves nothing, and still cuts every part). The result starts at -0x7FFF (dir 0 and 1) or 0x7FFF (dir 2 and 3). For each cell Map_cells_around_point lists
 * (last to first; a tile <= 0 has no boxes), each box whose range along the other axis holds the probe point (dir 0 and 2: x, halfword 0xC0 between
 * the box's x0 - [0x126] and x1 - [0x124]; dir 1 and 3: z, halfword 0xC4 against z0 - [0x12A] and z1 - [0x128], both strictly) is tested part by part (the parts func_80048EA4's
 * test selects: a part is skipped when its flag halfword has a bit outside `flip ^ 0x8000`, flip being 0x8000 when Pool_class_of_id(cls) is 0); each
 * surviving part is cut by Map_part_slope_height and, when the probe point's height (0xC2) lies strictly between the part's heights, moves the result:
 * dir 0 raises it to the box's z1 and dir 1 to its x1 (when above it and the box starts before the point on the other axis), dir 2 lowers it to the
 * box's z0 and dir 3 to its x0. The part list is walked with a do-while: a count of 0 would not stop. Returns the result.
 * The point is copied as one 8-byte unit (the asm's lwl / lwr into registers, then swl / swr): the one caller passes a player record's +0x14 in main RAM, never
 * the scratchpad; the test also passes scratchpad 0xBC, so the copy goes through a local snapshot. */
s32 Map_wall_probe(u8 *pos, s32 *vec, s32 dir, u32 cls) {
    s16 box[6];  /* x0, x1, z0, z1 of the box under test, then the part's two heights (the callee reads all six) */
    u16 org[3];  /* the cell record's position */
    s32 best = (dir & 2) ? 0x7FFF : -0x7FFF;
    s32 n, flip;
    Bytes8 point;

    point = *(Bytes8 *)pos; /* snapshot first: the test passes scratchpad 0xBC, which overlaps 0xC0 by four bytes */
    *(Bytes8 *)MEMMAP_PTR(SCRATCHPAD(0xC0)) = point;
    n = Map_cells_around_point(MEMMAP_PTR(SCRATCHPAD(0xC0)), 0);
    Map_set_probe_vector((Vec3i *)vec);
    flip = (Pool_class_of_id(cls) == 0) << 15;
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
                        Map_part_slope_height(box, *(u16 *)q);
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
INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", Map_wall_probe);
#endif

/* The collision probe of an actor record: func_80049C54 on the position at +0x14 and the saved position at +0x2C, with the vector the pointer at +0x78 names (C1) and the
 * byte +1 (the record's class). Returns its result. */
s32 Contact_probe_actor(u8 *rec) {
    return func_80049C54(rec + 0x14, rec + 0x2C, PS1_P(s32, *(u32 *)(rec + 0x78)), rec[1]);
}

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked against the asm by hand and by make nonmatching-check and by the native test src/pc/functest/func_80049C54.c (pc_functest); the title-rung RAM compare (M7) is pending.
 * Not matched (docs/hard/hard-m7-lane6.md): 29 differing lines at the asm's 1,036 B, score 160 (m7-lane6big3; 179 lines, 1,100 B, score 8,225 at 5b03b98c); what is left is register allocation of the box walk (the asm holds the entry in s4, its +8 in s1, the part
 * in s2 and the flag halfword in s5; cc1 swaps each pair). m7-mainsixteenth1: loading `part` before the box stores gives 15 differing lines, 1,028 B, score 320
 * (docs/hard/hard-m7-mainsixteenth1.md); left: the header's masked address in s4 instead of a temp, and the `part` load hoisted.
 * m7-retry41m: `part` read after the four box stores (the asm's order): 1,036 / 1,036 B, 15 differing lines in place, score 90, all register choice
 * (the masked header in s4 instead of a temp, s1/s2 swapped for the list cursor and `part`). Every game caller passes main-RAM records or stack locals, never scratchpad 0xC0..0xCF; the test passes 0xBC, 0xC0 and 0xC4.
 * m7-fp8form1 (FP8-Q1, user 2026-12-02): both 8-byte copies go straight from the arguments through PS1_COPY_OVERLAP (include/ps1ops.h: the original's struct assignment on the PS1, memmove on PC, which is
 * right for the test's overlapping addresses): 26 differing lines at 1,036 / 1,036 B, score 145 (80 lines, 1,100 B, score 2,541 with the snapshot copies before it); what is left is register choice
 * (docs/hard/hard-m7-fp8form1.md). */
#define SP16(o) (*(s16 *)MEMMAP_PTR(SCRATCHPAD(o)))
#define SP32(o) (*(u32 *)MEMMAP_PTR(SCRATCHPAD(o)))
#define SPU16(o) (*(u16 *)MEMMAP_PTR(SCRATCHPAD(o)))

/* The move probe, the sibling of Map_wall_probe and func_80048EA4 (the same cell walk, box lists and parts): is the step from the point `pos` (8 bytes,
 * copied to scratchpad 0xC0) to the point `pos2` (8 bytes, copied to 0xC8) blocked? The step is refused at once: 0x80000000 when the x halfwords (or the z halfwords, 0xC4
 * and 0xCC) differ in the sign bit and the first one's magnitude is above 0x4000 (a jump across the world's wrap), 0x40000000 when the tile at the start point (Map_cell_tile) is 0.
 * Else the cells Map_cells_around_point lists (mode 1; Map_set_probe_vector takes the vector `vec`, Pool_class_of_id the class `cls`, whose flip is 0x8000 for class 0) are
 * walked from the last to the first: a tile <= 0 is a floor height (its bits 8..12, as func_80048EA4 reads them): the cell that holds the point blocks, returning the
 * tile's low 16 bits, when the point's height (halfword 0xC2) is above that floor, or (bits 13..14 non-zero) above the floor lowered by 0x180 per step of them;
 * a positive tile selects a 12-byte record (table at scratchpad 0x4C) and its box lists as in func_80048EA4: each box (x0 x1 z0 z1 added to the record's x and z, no
 * scratchpad offsets), taken when the table D_8008AA24 accepts its first part's type (< 0x100), runs its parts (a part is skipped when its flag halfword has a bit
 * outside `flip ^ 0x8000`; box[4], box[5] = the record's height + the part's two heights, cut by Map_part_slope_height); the first part whose heights hold the point's height
 * strictly blocks, returning the tile's low 16 bits with the part's flag bits 0..3 above them. No cell blocks: 0. The part list is walked with a do-while (a count of 0 would not stop). */
s32 func_80049C54(u8 *pos, u8 *pos2, s32 *vec, u32 cls) {
    s16 box[6]; /* x0, x1, z0, z1 of the box under test, then the part's two heights (the callee reads all six) */
    u16 org[3]; /* the cell record's position */
    s32 n, flip;

    /* Each point straight from its argument, as the original copies it, through the overlap-safe copy (FP8-Q1): the test passes scratchpad 0xBC
     * (overlapping 0xC0) for pos and 0xC0 or 0xC4 for pos2 (pos2 then reads the first copy; 0xC4 also overlaps 0xC8). */
    PS1_COPY_OVERLAP((Bytes8 *)MEMMAP_PTR(SCRATCHPAD(0xC0)), (Bytes8 *)pos);
    PS1_COPY_OVERLAP((Bytes8 *)MEMMAP_PTR(SCRATCHPAD(0xC8)), (Bytes8 *)pos2);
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
    Map_set_probe_vector((Vec3i *)vec);
    flip = (Pool_class_of_id(cls) == 0) << 15;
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
                            Map_part_slope_height(box, *(u16 *)(part + 4)); /* PS1-layout */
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

#define SPH(o) (*(s16 *)MEMMAP_PTR(SCRATCHPAD(o)))

/* Scale using the low word of the product, then divide it as a signed height. */
#define SLOPE_SCALE(rise, travel, extent) ((s32)((u32)(rise) * (u32)(travel)) / (extent))

/* Move the ramp's start back by the cell span, then sample at the probe. */
#define SLOPE_RAMP(extent, cell_span, distance, side) {                          \
    from_h -= (u32)SLOPE_SCALE((u32)to_h - from_h, cell_span, extent);           \
    height = (u32)from_h + SLOPE_SCALE((u32)to_h - from_h, distance, extent);    \
    if (height < start) {                                                        \
        height = start;                                                          \
    }                                                                            \
    if ((extent) < (s32)((u32)to_h - from_h)) {                                  \
        marker = (side);                                                         \
    }                                                                            \
}

/* Clip the two heights in box[4..5] against the scratchpad probe and cell extents.
 * The low byte selects an axial ramp, a two-sided or four-sided face, or a diagonal.
 * Every shape subtracts both cell offsets and writes its side marker at scratchpad +0xFE. */
/* FAKEMATCH(narrow-latch, edited body): the masked shape fits 0..255 and stays in a register (P-Q1, 2026-11-29). */
void Map_part_slope_height(s16 *box, u16 part_type) {
    s32 shape_id;
    s32 x_lo, x_hi;
    s32 z_lo, z_hi;
    s32 from_h, to_h;
    s32 start;
    s32 height;
    s32 marker;
    /* The epilogue reads both halfwords unsigned. Widening adjusted_height gives
     * 10 differing lines, widening cell_offset gives 2 (s32 or u32). */
    u16 adjusted_height, cell_offset;

    marker = 0;
    x_lo = box[0];
    from_h = box[4];
    start = from_h;
    height = 0;
    x_hi = box[1];
    z_lo = box[2];
    z_hi = box[3];
    to_h = box[5];
    part_type &= 0xFF;
    {
        const u8 shape = part_type; /* Widening this register copy to s32 or u32 gives 294 differing lines. */
        shape_id = shape;
    }

    switch (part_type) {
    case 0x08:
    case 0x10:
        SLOPE_RAMP(z_hi - z_lo, SPH(0x12A) - SPH(0x128), z_hi - SPH(0xC4), 1);
        break;
    case 0x09:
    case 0x11:
        SLOPE_RAMP(z_hi - z_lo, SPH(0x12A) - SPH(0x128), SPH(0xC4) - z_lo, 2);
        break;
    case 0x0A:
    case 0x12:
        SLOPE_RAMP(x_hi - x_lo, SPH(0x126) - SPH(0x124), SPH(0xC0) - x_lo, 3);
        break;
    case 0x0B:
    case 0x13:
        SLOPE_RAMP(x_hi - x_lo, SPH(0x126) - SPH(0x124), x_hi - SPH(0xC0), 4);
        break;
    case 0x0C:
        height = (u32)(from_h + (from_h - to_h))
               - SLOPE_SCALE(to_h - from_h, SPH(0x12A) - SPH(0x128), z_hi - z_lo);
        if (z_lo + (z_hi - z_lo) / 2 < SPH(0xC4)) {
            box[4] = (u32)height + SLOPE_SCALE((u32)to_h - height, SPH(0xC4) - z_lo, z_hi - z_lo);
            if (box[4] < from_h) {
                box[4] = from_h;
            }
            marker = 2;
        } else {
            box[4] = (u32)height + SLOPE_SCALE((u32)to_h - height, z_hi - SPH(0xC4), z_hi - z_lo);
            if (box[4] < from_h) {
                box[4] = from_h;
            }
            marker = 1;
        }
        break;
    case 0x0D:
        height = (u32)(from_h + (from_h - to_h))
               - SLOPE_SCALE(to_h - from_h, SPH(0x126) - SPH(0x124), x_hi - x_lo);
        if (x_lo + (x_hi - x_lo) / 2 < SPH(0xC0)) {
            box[4] = (u32)height + SLOPE_SCALE((u32)to_h - height, SPH(0xC0) - x_lo, x_hi - x_lo);
            if (box[4] < from_h) {
                box[4] = from_h;
            }
            marker = 3;
        } else {
            box[4] = (u32)height + SLOPE_SCALE((u32)to_h - height, x_hi - SPH(0xC0), x_hi - x_lo);
            if (box[4] < from_h) {
                box[4] = from_h;
            }
            marker = 4;
        }
        break;
    case 0x0E: {
        s32 probe_x = SPH(0xC0);
        s32 probe_z = SPH(0xC4);
        s32 width = x_hi - x_lo;
        s32 depth = z_hi - z_lo;
        s32 from_z_lo = probe_z - z_lo;
        s32 from_z_hi = z_hi - probe_z;
        s32 quadrant;

        height = from_h + (from_h - to_h);
        quadrant = (probe_x < (s32)((u32)x_lo + SLOPE_SCALE(from_z_lo, width, depth))) * 2;
        if (probe_x < (s32)((u32)x_lo + SLOPE_SCALE(from_z_hi, width, depth))) {
            quadrant |= 1;
        }
        switch (quadrant) {
        case 0:
            box[4] = (u32)height + SLOPE_SCALE((u32)to_h - height, probe_x - x_lo, width);
            if (width < to_h - from_h) {
                marker = 3;
            }
            break;
        case 1:
            box[4] = (u32)height + SLOPE_SCALE((u32)to_h - height, from_z_hi, depth);
            if (depth < to_h - from_h) {
                marker = 1;
            }
            break;
        case 2:
            box[4] = (u32)height + SLOPE_SCALE((u32)to_h - height, from_z_lo, depth);
            if (depth < to_h - from_h) {
                marker = 2;
            }
            break;
        case 3:
            box[4] = (u32)height + SLOPE_SCALE((u32)to_h - height, x_hi - probe_x, width);
            if (width < to_h - from_h) {
                marker = 4;
            }
            break;
        }
        break;
    }
    case 0x18:
    case 0x24:
        marker = 5;
        box[4] = (u32)from_h + SLOPE_SCALE(to_h - from_h,
                (SPH(0xC0) - x_lo) + (z_hi - SPH(0xC4)), x_hi - x_lo);
        break;
    case 0x25:
        marker = 6;
        box[4] = (u32)to_h - SLOPE_SCALE(to_h - from_h,
                (SPH(0xC0) - x_lo) + (z_hi - SPH(0xC4)), x_hi - x_lo);
        break;
    case 0x19:
    case 0x34:
        marker = 7;
        box[4] = (u32)from_h + SLOPE_SCALE(to_h - from_h,
                (x_hi - SPH(0xC0)) + (z_hi - SPH(0xC4)), x_hi - x_lo);
        break;
    case 0x35:
        marker = 8;
        box[4] = (u32)to_h - SLOPE_SCALE(to_h - from_h,
                (x_hi - SPH(0xC0)) + (z_hi - SPH(0xC4)), x_hi - x_lo);
        break;
    case 0x1A:
    case 0x44:
        marker = 8;
        box[4] = (u32)from_h + SLOPE_SCALE(to_h - from_h,
                (SPH(0xC0) - x_lo) + (SPH(0xC4) - z_lo), x_hi - x_lo);
        break;
    case 0x45:
        marker = 7;
        box[4] = (u32)to_h - SLOPE_SCALE(to_h - from_h,
                (SPH(0xC0) - x_lo) + (SPH(0xC4) - z_lo), x_hi - x_lo);
        break;
    case 0x1B:
    case 0x54:
        marker = 6;
        box[4] = (u32)from_h + SLOPE_SCALE(to_h - from_h,
                (x_hi - SPH(0xC0)) + (SPH(0xC4) - z_lo), x_hi - x_lo);
        break;
    case 0x55:
        marker = 5;
        box[4] = (u32)to_h - SLOPE_SCALE(to_h - from_h,
                (x_hi - SPH(0xC0)) + (SPH(0xC4) - z_lo), x_hi - x_lo);
        break;
    default:
        break;
    }

    if ((u32)(shape_id - 8) < 4) {
        box[4] = height;
    }
    if ((u32)(shape_id - 16) < 4) {
        box[5] = height;
    }

    adjusted_height = box[4];
    cell_offset = SPH(0x12E);
    adjusted_height -= cell_offset;
    box[4] = adjusted_height;
    adjusted_height = box[5];
    cell_offset = SPH(0x12C);
    /* The marker can overlap box[5]. Read both operands before writing it. */
    PS1_ORDER();
    *(s8 *)MEMMAP_PTR(SCRATCHPAD(0xFE)) = marker;
    adjusted_height -= cell_offset;
    box[5] = adjusted_height;
}
#undef SLOPE_RAMP
#undef SLOPE_SCALE
#undef SPH

/* The bounce of a speed vector by a hit mask (the caller's func_8004B414 result): x/y/z are the halfwords at +0/+2/+4. The x group is the mask bits 0x300 (0x100: the
 * sign is turned negative), the z group 0xC00 (0x400), the y group 0x3000 (0x1000); each group sets x/z/y to its absolute value, negated when its bit says so; with the x and z groups
 * together the two speeds are exchanged (x from |z|, z from |x|, both from the copy of the vector). Returns 1 when any group was set. */
/* MATCHING (m7-mainpromo6): each store takes the absolute value as a conditional expression (negated for a set sign bit), which keeps
 * the original's `negu` per arm; the both-groups case is its own branch and the x and z groups follow in its else (the asm's layout). */
s32 Contact_reflect_speed(SVECTOR *spd, s32 mask) {
    SVECTOR copy;
    s32 hit = 0;

    if ((mask & 0x300) && (mask & 0xC00)) {
        hit = 1;
        copy = *spd;
        if (mask & 0x100) {
            if (mask & 0x400) {
                spd->vx = -(copy.vz < 0 ? -copy.vz : copy.vz); /* each arm reads the copy again (a cached local: 18 lines / 496 B for vz, 45 / 476 B for vx) */
                spd->vz = -(copy.vx < 0 ? -copy.vx : copy.vx);
            } else {
                spd->vx = -(copy.vz < 0 ? -copy.vz : copy.vz);
                spd->vz = (copy.vx < 0 ? -copy.vx : copy.vx);
            }
        } else if (mask & 0x400) {
            spd->vx = (copy.vz < 0 ? -copy.vz : copy.vz);
            spd->vz = -(copy.vx < 0 ? -copy.vx : copy.vx);
        } else {
            spd->vx = (copy.vz < 0 ? -copy.vz : copy.vz);
            spd->vz = (copy.vx < 0 ? -copy.vx : copy.vx);
        }
    } else {
        if (mask & 0x300) {
            hit = 1;
            if (mask & 0x100) {
                spd->vx = -(spd->vx < 0 ? -spd->vx : spd->vx);
            } else {
                spd->vx = (spd->vx < 0 ? -spd->vx : spd->vx);
            }
        }
        if (mask & 0xC00) {
            hit = 1;
            if (mask & 0x400) {
                spd->vz = -(spd->vz < 0 ? -spd->vz : spd->vz);
            } else {
                spd->vz = (spd->vz < 0 ? -spd->vz : spd->vz);
            }
        }
    }
    if (mask & 0x3000) {
        hit = 1;
        if (mask & 0x1000) {
            spd->vy = -(spd->vy < 0 ? -spd->vy : spd->vy);
        } else {
            spd->vy = (spd->vy < 0 ? -spd->vy : spd->vy);
        }
    }
    return hit;
}

/* Use the two flag pairs to reflect a 12-bit heading about its axes.
 * Within each pair, the lower flag selects one side and takes priority.
 * Return 1 if either pair was enabled. */
s32 Map_reflect_collision_heading(u16 *angle, s32 flags) {
    s32 heading = *angle & 0xFFF;
    s32 reflect_enabled = 0;

    if (flags & 0x300) {
        reflect_enabled = 1;
        if (flags & 0x100) {
            if ((u32)(heading - 0x401) < 0x7FF) {
                heading = 0x1000 - heading;
            }
        } else {
            if ((u32)(heading - 0x400) >= 0x801) {
                heading = 0x1000 - heading;
            }
        }
    }
    if (flags & 0xC00) {
        reflect_enabled = 1;
        if (flags & 0x400) {
            if (heading >= 0x801) {
                heading = 0x1800 - heading;
            }
        } else if (heading < 0x800) {
            heading = 0x800 - heading;
        }
    }
    *angle = heading;
    return reflect_enabled;
}

extern s8 D_800B5224[]; /* a flag byte (outside the gp window) */

#ifdef NON_MATCHING
/* FUNCTIONAL: not matched (docs/hard/hard-m7-retry31a.md): 54 differing lines (size 728 vs 696) through the snapshot of the point, which the asm makes in
 * registers (both words loaded before either store) and cc1 builds on the stack; the direct block copy came to 12 lines (the box cursor and the part
 * pointer in s2/s1 where the asm has s1/s2) but is UB when the source overlaps 0xC0..0xC7, as the functest's 0xBC source does (m7-retry31afix).
 * The farm permuter's only match wraps the box loop in `do {} while (0)` (refused); equivalence test: src/pc/functest/Map_probe_trigger_part.c. */
/* The collision probe of a point (8 bytes at pos, copied to scratchpad 0xC0): clears the scratchpad words 0x124, 0x128, 0x12C, then walks the cells
 * Map_cells_around_point lists (the halfwords from 0x118, last to first). A cell with a tile at or below 0 is a flat floor: when it is the cell of the point
 * and the point's y (0xC2) equals the floor height ~((tile & 0x1F00) >> 1) minus the offset at 0x12E, the result is 0. A tile above 0 selects a record of the
 * table at scratchpad 0x4C (the origin in its first three halfwords, a list of boxes of 0x10 bytes, each with a part list); a box whose test
 * (D_8008AA24 by the high nibble of the first part's type, called with the box and the type) accepts runs Map_part_slope_height on each of its parts, and a part
 * with the flag 0x4000 in its halfword at +6, while D_800B5224 is 0 and the scratchpad byte 0xFE is not, ends the walk with that byte as the result.
 * Otherwise 0. */
s32 Map_probe_trigger_part(SVECTOR *pos) {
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
                            Map_part_slope_height(box, part->type);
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
INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", Map_probe_trigger_part);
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

/* Copies the vector vec (x, y, z) to the words at scratchpad 0x124, 0x128 and 0x12C, which the box tests of func_80048EA4 and Map_wall_probe read as halfwords;
 * with NULL they are cleared. */
void Map_set_probe_vector(Vec3i *vec) {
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

s32 Map_collide_move(SVECTOR *pos, SVECTOR *dst, s32 mode, u32 flag);

extern s32 D_80098AC4[]; /* the probe's height: the +4 word of the vector D_80098AC0, declared where Contact_probe_floor uses it */
/* Equivalence test: src/pc/functest/func_8004B414.c; the production collision
 * callees are exercised by literal truth-table rows and randomized records. */
/* The position update of an actor record after its collision move: Map_collide_move moves the working position of the record's (x, y, z) at +0x14
 * towards the saved one at +0x2C (the mode byte +0x74; `flag` 0x8000 for the record class zero, byte +1 below 0x10; the vector at the PS1 address in +0x78, or none,
 * gives the offsets Map_set_probe_vector puts in the scratchpad). A positive result r says which axes moved (0x300 x, 0xC00 z, 0x3000 y): each one
 * is copied from the working position (scratchpad 0xC0, 0xC4, 0xC2) into the record's halfword and its 16.16 word (+0x1C, +0x24, +0x20), and the
 * mode byte takes the scratchpad's byte 0xF6 unless it is 2. A negative result (the move did not settle) puts the record back at the saved
 * position: with the class zero, also clearing +0x44, +0x48 and, when the mode byte was not 0, the mode byte and +0x46 and taking the height from +0x2E / +0x38;
 * otherwise only the copy (the four words +0x34.. into +0x1C..). Returns r. The record is accessed at raw byte offsets. */
/* PS1-layout */
#define SPAD16(off) (*(u16 *)MEMMAP_PTR(SCRATCHPAD(off)))
#define SPAD16S(off) (*(s16 *)MEMMAP_PTR(SCRATCHPAD(off)))
#define SPAD8(off) (*(u8 *)MEMMAP_PTR(SCRATCHPAD(off)))

/* FAKEMATCH(D7, carry-temp, edited body): one-field scratch pointers and restore values held across unrelated clears (M13/M15, 2026-11-02); functest retained. */
s32 func_8004B414(u8 *rec) {
    u32 vec = *(u32 *)(rec + 0x78); /* PS1-layout */
    u32 flag;
    s32 r;

    Map_set_probe_vector(vec != 0 ? PS1_P(Vec3i, vec) : NULL);
    flag = (Pool_class_of_id(rec[1]) == 0) << 15; /* PS1-layout */
    /* PS1-layout: the actor record's position +0x14, target +0x2C and mode byte +0x74 */
    r = Map_collide_move((SVECTOR *)(rec + 0x14), (SVECTOR *)(rec + 0x2C), *(s8 *)(rec + 0x74), flag); /* PS1-layout */
    if (r != 0) {
        if (r > 0) {
            typedef struct { s16 x, y, z; } ProbePoint;
            PS1_LAYOUT(ProbePoint, 6);
            if (r & 0x300) {
                ProbePoint *probe = MEMMAP_PTR(SCRATCHPAD(0xC0));
                *(u16 *)(rec + 0x14) = probe->x; /* PS1-layout */
                *(s32 *)(rec + 0x1C) = (s32)((u32)(s32)probe->x << 16); /* PS1-layout */
            }
            if (r & 0xC00) {
                ProbePoint *probe = MEMMAP_PTR(SCRATCHPAD(0xC0));
                *(u16 *)(rec + 0x18) = probe->z; /* PS1-layout */
                *(s32 *)(rec + 0x24) = (s32)((u32)(s32)probe->z << 16); /* PS1-layout */
            }
            if (r & 0x3000) {
                ProbePoint *probe = MEMMAP_PTR(SCRATCHPAD(0xC0));
                *(u16 *)(rec + 0x16) = probe->y; /* PS1-layout */
                *(s32 *)(rec + 0x20) = (s32)((u32)(s32)probe->y << 16); /* PS1-layout */
            }
            if (*(s8 *)(rec + 0x74) != 2) { /* PS1-layout */
                rec[0x74] = SPAD8(0xF6);
            }
            return r;
        }
        if (flag != 0) {
            /* PS1-layout: saved position +0x2C/+0x30, fixed words +0x34/+0x3C, mode +0x74. */
            u32 h2C = *(u16 *)(rec + 0x2C), h30 = *(u16 *)(rec + 0x30); /* PS1-layout */
            s32 w34 = *(s32 *)(rec + 0x34), w3C = *(s32 *)(rec + 0x3C); /* PS1-layout */
            s32 mode = *(s8 *)(rec + 0x74); /* PS1-layout */

            *(u16 *)(rec + 0x48) = 0; /* PS1-layout */
            *(u16 *)(rec + 0x44) = 0; /* PS1-layout */
            *(u16 *)(rec + 0x14) = h2C; /* PS1-layout */
            *(u16 *)(rec + 0x18) = h30; /* PS1-layout */
            *(s32 *)(rec + 0x1C) = w34; /* PS1-layout */
            *(s32 *)(rec + 0x24) = w3C; /* PS1-layout */
            if (mode != 0) {
                rec[0x74] = 0;
                *(u16 *)(rec + 0x46) = 0; /* PS1-layout */
                *(u16 *)(rec + 0x16) = *(u16 *)(rec + 0x2E); /* PS1-layout */
                *(s32 *)(rec + 0x20) = *(s32 *)(rec + 0x38); /* PS1-layout */
            }
        } else {
            *(SVECTOR *)(rec + 0x14) = *(SVECTOR *)(rec + 0x2C); /* PS1-layout */
            *(s32 *)(rec + 0x1C) = *(s32 *)(rec + 0x34); /* PS1-layout */
            *(s32 *)(rec + 0x20) = *(s32 *)(rec + 0x38); /* PS1-layout */
            *(s32 *)(rec + 0x24) = *(s32 *)(rec + 0x3C); /* PS1-layout */
            *(s32 *)(rec + 0x28) = *(s32 *)(rec + 0x40); /* PS1-layout */
        }
    }
    return r;
}

#undef SPAD16
#undef SPAD16S
#undef SPAD8

/* Load the effect's collision bounds and test its move against the stage.
 * Copy the corrected axes from scratchpad on a hit. A negative result
 * restores the previous position. */
s32 Contact_move_effect(StgPos *position, StgPos *previous_pos, s32 mode, void *bounds) {
    s32 hit;

    Map_set_probe_vector((Vec3i *)bounds);
    hit = Map_collide_move((SVECTOR *)position, (SVECTOR *)previous_pos, mode, 0);
    if (hit != 0) {
        if (hit > 0) {
            if (hit & 0x300) {
                position->x = *(u16 *)MEMMAP_PTR(SCRATCHPAD(0xC0));
            }
            if (hit & 0xC00) {
                position->z = *(u16 *)MEMMAP_PTR(SCRATCHPAD(0xC4));
            }
            if (hit & 0x3000) {
                position->y = *(u16 *)MEMMAP_PTR(SCRATCHPAD(0xC2));
            }
        } else {
            *position = *previous_pos;
        }
    }
    return hit;
}

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked against the asm by hand and by make nonmatching-check and by the native test src/pc/functest/Map_collide_move.c (pc_functest: 48 truth-table rows and random scenes against a model of the asm walk, on the production callees Map_cells_around_point, Map_tile_by_index, Map_cell_index and Map_part_collide (its asm model, bdmodel.h, in the walk's model) behind the real box tests Map_clip_box at the table's indices 0 and 1: BDC8's arguments, its nonzero result, the adjustment's additions of 0x106/0x108/0x10A and the shifts of nonzero corrections are covered; the box tests at indices 2..7 are not reached by the scenes); a match attempt (20 minutes: the plain scratchpad form compiles to 1,740 bytes against 1,820, frame 0x80 against 0x70, cc1 keeps the addresses of 0xD2 and 0xC2 in stack slots; volatile accesses 1,988 bytes) was not close; m7-lane6big5 brought it to 1,840 of 1,820 bytes, docs/hard/hard-m7-lane6.md; m7-lane6big6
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
 * whose box test (D_8008AA24 by the high nibble of the type, called with the box and the type) accepts is handed to Map_part_collide, which puts its
 * correction in the scratchpad halfwords 0x100..0x10A and 0x10C..0x110 and returns nonzero to end the pass. After a pass that moved something the
 * corrections are applied to x, y, z (0x106, 0x108, 0x10A) and shifted down (0x100.. into 0x106.., 0x10C.. into 0x112..), up to 9 passes (the 9th
 * returns 0x80000000). `moved` keeps its value across passes and cells that do not assign it (a tile > 0 cell without boxes). With nothing moved
 * the result is 0 for an unchanged position, else the axes `pos` differs from the working position (0xC0, 0xC2, 0xC4) in: 0x100/0x200 (`pos` x above/below),
 * 0x400/0x800 (z), 0x1000/0x2000 (y), plus 1..6 for the dominant one (1 2 x, 3 4 z, 5 6 y). */

#define SPAD16(off) (*(u16 *)MEMMAP_PTR(SCRATCHPAD(off)))
#define SPAD16S(off) (*(s16 *)MEMMAP_PTR(SCRATCHPAD(off)))
#define SPAD8(off) (*(u8 *)MEMMAP_PTR(SCRATCHPAD(off)))

#define B6_ABS(x) ((x) < 0 ? -(x) : (x))

s32 Map_collide_move(SVECTOR *pos, SVECTOR *dst, s32 mode, u32 flag) {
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
                                            moved = Map_part_collide(box, part->type, res);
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
INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", Map_collide_move);
#endif

#ifdef NON_MATCHING
/* FUNCTIONAL: the literal rows and independent asm model in Map_part_collide.c
 * check each box-part shape, scratchpad writes and the real contact callees.
 * The low type byte selects walls, floors, slopes or ramps; the result reports
 * contact. Division traps retain the original's restricted input domain. */
s32 Map_edge_move(s16 *pos, s16 *pos2, s32 flags);
s32 Map_wall_resolve_yz(s16 *pos, s16 *dst, s32 edge_sel);
s32 Map_wall_resolve_xy(s16 *pos, s16 *dst, s32 edge_sel);
s32 Map_wall_resolve_diagonal(s16 *pos, s32 mode);
s32 Map_wall_resolve_corner(s16 *pos, s32 mode);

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

/* after Map_edge_move, Map_wall_resolve_diagonal or Map_wall_resolve_corner returned `r`: a nonzero result sets S+0xF6 (when the motion S+0xD2 is not downward) and clears the corrections */
static inline void Bdc8_after(s32 r) {
    if (r != 0) {
        if (SPAD16S(0xD2) >= 0) {
            SPAD16(0xF6) = 0x100;
        }
        Bdc8_clear();
    }
}

/* after Map_wall_resolve_yz or Map_wall_resolve_xy returned `r` (.L8004C0C8): the result also clears S+0x108 and sets S+0xF6; S+0x106 and S+0x10A are always cleared */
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
 * stored and Map_edge_move(S+0xC0, S+0xC8, flag | 0x43) decides (a nonzero result clears the corrections); S+0xF6 is set when the motion S+0xD2 is not downward. Result 1 once past the range tests. */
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
    if (Map_edge_move(SPADP(0xC0), SPADP(0xC8), flag | 0x43) != 0) {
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

/* the walls that hand over to Map_wall_resolve_diagonal (mode (type >> 4) - 2) when no other test sent them elsewhere */
static s32 Bdc8_ff14(u32 t) {
    Bdc8_after(Map_wall_resolve_diagonal(SPADP(0xC0), (s32)(t >> 4) - 2));
    return 1;
}

/* the diagonal walls 0x21/0x22, 0x31/0x32, 0x41/0x42, 0x51/0x52: P1 = a * (x1 - x0) against P2 = b * (z1 - z0) (32-bit products) decides the side: P2 < P1 with the contact
 * bit `m1` of S+0xFF set sends it to Map_wall_resolve_yz (mode `w1`), P1 < P2 with `m2` to Map_wall_resolve_xy (mode `w2`), everything else to Map_wall_resolve_diagonal */
static inline s32 Bdc8_dwall(u32 t, s32 a, s32 b, s32 x0, s32 x1, s32 z0, s32 z1, s32 m1, s32 w1, s32 m2, s32 w2) {
    s32 p1 = a * (x1 - x0);
    s32 p2 = b * (z1 - z0);

    if (p2 < p1) {
        if ((SPAD8(0xFF) & m1) != 0) {
            Bdc8_after_wall(Map_wall_resolve_yz(SPADP(0xC0), SPADP(0xC8), w1));
            return 1;
        }
    } else if (p1 < p2) {
        if ((SPAD8(0xFF) & m2) != 0) {
            Bdc8_after_wall(Map_wall_resolve_xy(SPADP(0xC0), SPADP(0xC8), w2));
            return 1;
        }
    }
    return Bdc8_ff14(t);
}

s32 Map_part_collide(s16 *box, u32 type, s32 res) {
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
        Bdc8_after(Map_edge_move(SPADP(0xC0), SPADP(0xC8), 1));
        return 1;
    case 0x02:
        if (!(lo < cy) || !(cy < hi)) {
            return 0;
        }
        SPAD16(0xF2) = lo;
        SPAD16(0xFA) = hi;
        Bdc8_after(Map_edge_move(SPADP(0xC0), SPADP(0xC8), 0));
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
        if (Map_edge_move(SPADP(0xC0), SPADP(0xC8), 3) != 0) {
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
        Bdc8_after_wall(Map_wall_resolve_yz(SPADP(0xC0), SPADP(0xC8), t - 4));
        return 1;
    case 0x06:
    case 0x07:
        if (!(lo < cy) || !(cy < hi)) {
            return 0;
        }
        SPAD16(0xF2) = lo;
        SPAD16(0xFA) = hi;
        Bdc8_after_wall(Map_wall_resolve_xy(SPADP(0xC0), SPADP(0xC8), t - 6));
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
        Bdc8_after(Map_wall_resolve_corner(SPADP(0xC0), t - 0x1C));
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
INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", Map_part_collide);
#endif

/* Wall callbacks 0 and 1 offset the box in place, then test the scratchpad point
 * against its strict X/Z bounds. Returns 0 outside. Inside, saves the bounds
 * in the scratchpad and returns 1 plus the comparison bits for two diagonals. */
s32 Map_clip_box(s16 *box, s32 unused_type) {
    s32 min_x, max_x, min_z, max_z;
    s32 point_x, point_z;
    s32 diagonal_bits;
    s16 *scratch = MEMMAP_PTR(SCRATCHPAD(0)); /* the head reads through one base, as the asm schedules them */

    min_x = box[0] -= scratch[0x126 / 2];
    max_x = box[1] -= scratch[0x124 / 2];
    min_z = box[2] -= scratch[0x12A / 2];
    max_z = box[3] -= scratch[0x128 / 2];
    point_x = scratch[0xC0 / 2];
    if (min_x < point_x && point_x < max_x) {
        point_z = scratch[0xC4 / 2];
        if (min_z < point_z && point_z < max_z) {
            scratch[0xF0 / 2] = min_x;
            scratch[0xF8 / 2] = max_x;
            scratch[0xF4 / 2] = min_z;
            scratch[0xFC / 2] = max_z;
            diagonal_bits = (point_x < min_x + (s32)((u32)(point_z - min_z) * (max_x - min_x)) / (max_z - min_z)) * 2;
            if (point_x < min_x + (s32)((u32)(max_z - point_z) * (max_x - min_x)) / (max_z - min_z)) {
                diagonal_bits |= 1;
            }
            return diagonal_bits + 1;
        }
    }
    return 0;
}

/* Returns 0. */
int func_8004E488(void) {
    return 0;
}

/* Equivalence test: src/pc/functest/Map_clip_wall_right_top.c (pc_functest: the left-leaning wall clip on every box position, both signs, the scratchpad offsets and the 32-bit products). */
/* The same box clip as Map_clip_box for a slanted wall, the left-leaning kind (type == 0x25 flips the sign of the offsets): moves the box
 * box[0..1] (x), box[2..3] (y) by the scratchpad offsets (0x126, 0x124, 0x12A, 0x128), trims its right edge to the line through the point (halfwords
 * 0xC0, 0xC4) and its top edge likewise, stores the trimmed box in 0xF0, 0xF8, 0xF4 and 0xFC, and returns 0 when the point (0xC0, 0xC4) is outside it,
 * 1 when the second point (0xC8, 0xCC) lies beyond the slanted edge in either axis and 2 otherwise. */
/* FAKEMATCH(D7, edited body): the point's x is read through a one-use pointer to scratchpad 0xC0 set before the right-edge clamp (a one-use pointer not at the top, refused 2026-11-02 / 11-11 R1), as in Map_clip_wall_left_top */
s32 Map_clip_wall_right_top(s16 *box, s32 type) {
    s32 x0, x1, y0, y1, clip_x, clip_y, test_x, test_y;
    s16 *sp = MEMMAP_PTR(SCRATCHPAD(0));
    s16 *point_x; /* the point's x at scratchpad 0xC0: its address is formed before the clamp below (lui/ori) */
    s32 dx, dy, edge_x, edge_y, test_x_offset, test_y_offset; /* the interpolated edges stay 32-bit until the stores to scratchpad; edge_x/edge_y are reused for the far edges once stored */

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
    clip_y = *(s16 *)MEMMAP_PTR(SCRATCHPAD(0xC4));
    dx = x1 - x0;
    dy = y1 - y0;
    edge_x = x0 + ((clip_y - y0) * dx) / dy + 4;
    point_x = MEMMAP_PTR(SCRATCHPAD(0xC0));
    if (x1 < edge_x) {
        edge_x = x1;
    }
    clip_x = *point_x;
    edge_y = (y0 + ((clip_x - x0) * dy) / dx) - 4;
    if (edge_y < y0) {
        edge_y = y0;
    }
    if (x0 < clip_x && clip_x < edge_x && edge_y < clip_y && clip_y < y1) {
        test_y = *(s16 *)MEMMAP_PTR(SCRATCHPAD(0xCC));
        test_x_offset = ((test_y - y0) * dx) / dy;
        test_x = *(s16 *)MEMMAP_PTR(SCRATCHPAD(0xC8));
        test_y_offset = ((test_x - x0) * dy) / dx;
        *(s16 *)MEMMAP_PTR(SCRATCHPAD(0xF0)) = x0;
        *(s16 *)MEMMAP_PTR(SCRATCHPAD(0xF8)) = edge_x;
        *(s16 *)MEMMAP_PTR(SCRATCHPAD(0xF4)) = edge_y;
        *(s16 *)MEMMAP_PTR(SCRATCHPAD(0xFC)) = y1;
        edge_x = x0 + test_x_offset;
        edge_y = y0 + test_y_offset;
        if (test_x < edge_x || edge_y < test_y) {
            return 1;
        }
        return 2;
    }
    return 0;
}

/* Equivalence test: src/pc/functest/Map_clip_wall_left_top.c (pc_functest: the right-leaning wall clip, mirror of Map_clip_wall_right_top, same sweeps). */
/* The mirror image of Map_clip_wall_right_top (the right-leaning wall; type == 0x35 flips the sign of the offsets): the left and top edges are trimmed
 * instead, and the result is 0 outside, 1 beyond the slanted edge and 2 otherwise. */
/* FAKEMATCH(D7): the point's x is read through a one-use pointer to scratchpad 0xC0 set before the left-edge clamp (a one-use pointer not at the top, refused 2026-11-02 / 11-11 R1) */
s32 Map_clip_wall_left_top(s16 *box, s32 type) {
    s32 x0, x1, y0, y1, clip_x, clip_y, test_x, test_y;
    s16 *sp = MEMMAP_PTR(SCRATCHPAD(0));
    s16 *point_x; /* the point's x at scratchpad 0xC0: its address is formed before the clamp below (lui/ori) */
    s32 dx, dy, edge_x, edge_y, test_x_offset, test_y_offset; /* the interpolated edges stay 32-bit until the stores to scratchpad; edge_x/edge_y are reused for the far edges once stored */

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
    clip_y = *(s16 *)MEMMAP_PTR(SCRATCHPAD(0xC4));
    dx = x1 - x0;
    dy = y1 - y0;
    edge_x = x1 - ((clip_y - y0) * dx) / dy - 4;
    point_x = MEMMAP_PTR(SCRATCHPAD(0xC0));
    if (edge_x < x0) {
        edge_x = x0;
    }
    clip_x = *point_x;
    edge_y = (y1 - ((clip_x - x0) * dy) / dx) - 4;
    if (edge_y < y0) {
        edge_y = y0;
    }
    if (edge_x < clip_x && clip_x < x1 && edge_y < clip_y && clip_y < y1) {
        test_y = *(s16 *)MEMMAP_PTR(SCRATCHPAD(0xCC));
        test_x_offset = ((test_y - y0) * dx) / dy;
        test_x = *(s16 *)MEMMAP_PTR(SCRATCHPAD(0xC8));
        test_y_offset = ((test_x - x0) * dy) / dx;
        *(s16 *)MEMMAP_PTR(SCRATCHPAD(0xF0)) = edge_x;
        *(s16 *)MEMMAP_PTR(SCRATCHPAD(0xF8)) = x1;
        *(s16 *)MEMMAP_PTR(SCRATCHPAD(0xF4)) = edge_y;
        *(s16 *)MEMMAP_PTR(SCRATCHPAD(0xFC)) = y1;
        edge_x = x1 - test_x_offset;
        edge_y = y1 - test_y_offset;
        if (edge_x < test_x || edge_y < test_y) {
            return 1;
        }
        return 2;
    }
    return 0;
}

/* Equivalence test: src/pc/functest/Map_clip_wall_right_bottom.c (pc_functest: the box test of type nibble 4 on every box position, both signs, the scratchpad
 * offsets, the 32-bit products and the zero extents).
 * The divisions are PS1_DIV (include/ps1ops.h): a zero extent stops the PC build with the asm's break 7, after the box stores. */
/* The box test of the types 0x40..0x4F of Map_collide_move's table D_8008AA24 (type == 0x45 flips the sign of the offsets): a right-leaning slanted wall like
 * Map_clip_wall_left_top but with the right edge and the bottom edge trimmed. Moves the box box[0..1] (x), box[2..3] (y) by the scratchpad offsets (0x126, 0x124,
 * 0x12A, 0x128), trims its right edge to the line through the point (halfwords 0xC0, 0xC4) and its bottom edge likewise, stores the trimmed box in 0xF0,
 * 0xF8, 0xF4 and 0xFC, and returns 0 when the point is outside it, 1 when the second point (0xC8, 0xCC) lies beyond the slanted edge in either axis, else 2. */
/* FAKEMATCH(D7, edited body): the point's x is read through a one-use pointer to scratchpad 0xC0 set before the right-edge clamp (a one-use pointer not at the top, refused 2026-11-02 / 11-11 R1), as in Map_clip_wall_left_bottom */
s32 Map_clip_wall_right_bottom(s16 *box, s32 type) {
    s32 x0, x1, y0, y1, clip_x, clip_y, test_x, test_y;
    s16 *sp = MEMMAP_PTR(SCRATCHPAD(0));
    s16 *point_x; /* the point's x at scratchpad 0xC0: its address is formed before the clamp below (lui/ori) */
    s32 dx, dy, edge_x, edge_y, test_x_offset, test_y_offset; /* the interpolated edges stay 32-bit until the stores to scratchpad; edge_x/edge_y are reused for the far edges once stored */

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
    clip_y = *(s16 *)MEMMAP_PTR(SCRATCHPAD(0xC4));
    dx = x1 - x0;
    dy = y1 - y0;
    edge_x = (x1 - PS1_DIV((clip_y - y0) * dx, dy)) + 4;
    point_x = MEMMAP_PTR(SCRATCHPAD(0xC0));
    if (x1 < edge_x) {
        edge_x = x1;
    }
    clip_x = *point_x;
    edge_y = (y1 - PS1_DIV((clip_x - x0) * dy, dx)) + 4;
    if (y1 < edge_y) {
        edge_y = y1;
    }
    if (x0 < clip_x && clip_x < edge_x && y0 < clip_y && clip_y < edge_y) {
        test_y = *(s16 *)MEMMAP_PTR(SCRATCHPAD(0xCC));
        test_x_offset = PS1_DIV((test_y - y0) * dx, dy);
        test_x = *(s16 *)MEMMAP_PTR(SCRATCHPAD(0xC8));
        test_y_offset = PS1_DIV((test_x - x0) * dy, dx);
        *(s16 *)MEMMAP_PTR(SCRATCHPAD(0xF0)) = x0;
        *(s16 *)MEMMAP_PTR(SCRATCHPAD(0xF8)) = edge_x;
        *(s16 *)MEMMAP_PTR(SCRATCHPAD(0xF4)) = y0;
        *(s16 *)MEMMAP_PTR(SCRATCHPAD(0xFC)) = edge_y;
        edge_x = x1 - test_x_offset;
        edge_y = y1 - test_y_offset;
        if (test_x < edge_x || test_y < edge_y) {
            return 1;
        }
        return 2;
    }
    return 0;
}

/* Equivalence test: src/pc/functest/Map_clip_wall_left_bottom.c (pc_functest: the box test of type nibble 5 on every box position, both signs, the scratchpad offsets and the 32-bit products). */
/* The box test of the types 0x50..0x5F (type == 0x55 flips the sign of the offsets): the mirror of Map_clip_wall_right_bottom, a left-leaning wall with the left edge and
 * the bottom edge trimmed: moves the box by the scratchpad offsets, trims left edge and bottom edge to the line through the point (0xC0, 0xC4), stores the
 * trimmed box in 0xF0, 0xF8, 0xF4, 0xFC, and returns 0 when the point is outside it, 1 when the second point (0xC8, 0xCC) lies beyond the slanted edge in
 * either axis, else 2. */
/* FAKEMATCH(D7): the point's x is read through a one-use pointer to scratchpad 0xC0 set before the left-edge clamp (a one-use pointer not at the top, refused 2026-11-02 / 11-11 R1) */
s32 Map_clip_wall_left_bottom(s16 *box, s32 type) {
    s32 x0, x1, y0, y1, clip_x, clip_y, test_x, test_y;
    s16 *sp = MEMMAP_PTR(SCRATCHPAD(0));
    s16 *point_x; /* the point's x at scratchpad 0xC0: its address is formed before the clamp below (lui/ori) */
    s32 dx, dy, edge_x, edge_y, test_x_offset, test_y_offset; /* the interpolated edges stay 32-bit until the stores to scratchpad; edge_x/edge_y are reused for the far edges once stored */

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
    clip_y = *(s16 *)MEMMAP_PTR(SCRATCHPAD(0xC4));
    dx = x1 - x0;
    dy = y1 - y0;
    edge_x = (x0 + ((clip_y - y0) * dx) / dy) - 4;
    point_x = MEMMAP_PTR(SCRATCHPAD(0xC0));
    if (edge_x < x0) {
        edge_x = x0;
    }
    clip_x = *point_x;
    edge_y = (y0 + ((clip_x - x0) * dy) / dx) + 4;
    if (y1 < edge_y) {
        edge_y = y1;
    }
    if (edge_x < clip_x && clip_x < x1 && y0 < clip_y && clip_y < edge_y) {
        test_y = *(s16 *)MEMMAP_PTR(SCRATCHPAD(0xCC));
        test_x_offset = ((test_y - y0) * dx) / dy;
        test_x = *(s16 *)MEMMAP_PTR(SCRATCHPAD(0xC8));
        test_y_offset = ((test_x - x0) * dy) / dx;
        *(s16 *)MEMMAP_PTR(SCRATCHPAD(0xF0)) = edge_x;
        *(s16 *)MEMMAP_PTR(SCRATCHPAD(0xF8)) = x1;
        *(s16 *)MEMMAP_PTR(SCRATCHPAD(0xF4)) = y0;
        *(s16 *)MEMMAP_PTR(SCRATCHPAD(0xFC)) = edge_y;
        edge_x = x0 + test_x_offset;
        edge_y = y0 + test_y_offset;
        if (edge_x < test_x || test_y < edge_y) {
            return 1;
        }
        return 2;
    }
    return 0;
}

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked against the asm by hand and by make nonmatching-check and by the native test src/pc/functest/Map_clip_diamond.c (pc_functest: the diamond box test of type nibble 6 on every box position, the scratchpad offsets and the 32-bit products); the title-rung RAM compare (M7) is pending. */
/* The box test of the types 0x60..0x6F (no second argument, no sign flip): a diamond. Moves the box by the scratchpad offsets (x0 - 0x126, x1 - 0x124,
 * y0 - 0x12A, y1 - 0x128), cuts its four corners by the distance of the point (halfwords 0xC0, 0xC4) from the middle of the sides, stores the cut box in
 * 0xF0, 0xF8, 0xF4, 0xFC and returns 1 when the point (0xC0, 0xC4) is inside it, else 0. */
/* mainretry4: FUNCTIONAL, 93 differing lines, 412 bytes; see docs/hard/hard-m7-mainretry4.md. */
s32 Map_clip_diamond(s16 *box) {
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
INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", Map_clip_diamond);
#endif

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked against the asm by hand and by make nonmatching-check and by the native test src/pc/functest/Map_clip_octagon.c (pc_functest: the octagon box test of type nibble 7 on every box position, the scratchpad offsets, the 32-bit products and the 5793 / 53 scalings); the title-rung RAM compare (M7) is pending. */
/* The box test of the types 0x70..0x7F (no second argument): an octagon. Moves the box as Map_clip_diamond does, tests the point (halfwords 0xC0, 0xC4) against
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
s32 Map_clip_octagon(s16 *box) {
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
INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", Map_clip_octagon);
#endif

s32 Map_wall_probe_side_x(s16 *arg0);
s32 Map_wall_probe_side_z(s16 *arg0);
void Map_record_move_x(s16 *arg0);
void Map_record_move_z(s16 *arg0);
s32 Map_record_move_y(s16 *arg0);
#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked against the asm and by pc_functest (Map_edge_move.c). Listed big stop (1,136 B), user decision 2026-10-06. m7-lane6big6 brought it from
 * 219 differing lines to 92; m7-mainuntried3 to 57 lines, 1,156 of 1,136 bytes, score 933 (tools/diff.py --nonmatching): the cases in the asm's order (z, x, then the y move
 * they share, then both walls), |e| written out at each comparison, and the three e[] differences computed first (z, x, y) as the asm does. The residue: arg0 and the first
 * probe result sit in s2/s1 where the asm has them swapped. m7-mainbig5 shares the repeated x-move tail: still 57 lines, now 1,136/1,136 bytes, score 888.
 * The first z move still has its own tail; sharing that tail worsens the distance to 65 lines (score 1,523). */
s32 Map_edge_move_nearer(s16 *pos, s16 *pos2, s32 flags);
s32 Map_wall_probe_step_x(s16 *arg0);
s32 Map_wall_probe_step_z(s16 *arg0);
s32 Map_wall_probe_step_y(s16 *arg0);
s32 Map_wall_has_y_move(s16 *move);

#define ABS(x) ((x) < 0 ? -(x) : (x)) /* written out at each comparison, as the asm has it */

/* The contact move of the position pos (halfwords x y z) against the edges S+0xF0..0xFC from the working position S+0xC0..: edge_delta[0] = (S+0xD0 >= 0 ? S+0xF0 : S+0xF8) - S+0xC0, edge_delta[2] =
 * (S+0xD4 >= 0 ? S+0xF4 : S+0xFC) - S+0xC4, edge_delta[1] = (S+0xD2 >= 0 or flags bit 1 ? S+0xF2 : S+0xFA) - S+0xC2 (16 bits). Three probes on edge_delta: probe_x = flags bit 0x10 ? Map_wall_probe_side_x :
 * Map_wall_probe_step_x (x), probe_z = bit 0x20 ? Map_wall_probe_side_z : Map_wall_probe_step_z (z), probe_y = bit 0x40 ? Map_wall_has_y_move : Map_wall_probe_step_y & flags (y). None set: Map_edge_move_nearer(pos, pos2, flags).
 * probe_x clear: with probe_z and no probe_y, or with probe_z, probe_y and |edge_delta[2]| < |edge_delta[1]|, the z move (pos[2] += edge_delta[2], S+0x110 = -edge_delta[2], Map_record_move_z); else the y move (pos[1] += edge_delta[1], S+0x102 = -edge_delta[1],
 * result Map_record_move_y(edge_delta)). probe_x set, probe_z clear: with probe_y and |edge_delta[0]| >= |edge_delta[1]| the y move, else the x move (pos[0] += edge_delta[0], S+0x10C = -edge_delta[0], Map_record_move_x). Both set: with probe_y and
 * |edge_delta[1]| below both |edge_delta[0]| and |edge_delta[2]| the y move (S+0x102 only when flags bit 1 is clear); else |edge_delta[0]| < |edge_delta[2]| the x move (also S+0x100 = -edge_delta[0]) or the z move (also S+0x104 =
 * -edge_delta[2]). Moves return 0 except the y move's Map_record_move_y result. */
s32 Map_edge_move(s16 *pos, s16 *pos2, s32 flags) {
    s16 edge_delta[3];
    s32 probe_x, probe_z, probe_y;
    if (*(s16 *)MEMMAP_PTR(SCRATCHPAD(0xD0)) >= 0) {
        edge_delta[0] = *(u16 *)MEMMAP_PTR(SCRATCHPAD(0xF0)) - *(u16 *)MEMMAP_PTR(SCRATCHPAD(0xC0));
    } else {
        edge_delta[0] = *(u16 *)MEMMAP_PTR(SCRATCHPAD(0xF8)) - *(u16 *)MEMMAP_PTR(SCRATCHPAD(0xC0));
    }
    if (*(s16 *)MEMMAP_PTR(SCRATCHPAD(0xD4)) >= 0) {
        edge_delta[2] = *(u16 *)MEMMAP_PTR(SCRATCHPAD(0xF4)) - *(u16 *)MEMMAP_PTR(SCRATCHPAD(0xC4));
    } else {
        edge_delta[2] = *(u16 *)MEMMAP_PTR(SCRATCHPAD(0xFC)) - *(u16 *)MEMMAP_PTR(SCRATCHPAD(0xC4));
    }
    if (*(s16 *)MEMMAP_PTR(SCRATCHPAD(0xD2)) >= 0 || (flags & 2)) {
        edge_delta[1] = *(u16 *)MEMMAP_PTR(SCRATCHPAD(0xF2)) - *(u16 *)MEMMAP_PTR(SCRATCHPAD(0xC2));
    } else {
        edge_delta[1] = *(u16 *)MEMMAP_PTR(SCRATCHPAD(0xFA)) - *(u16 *)MEMMAP_PTR(SCRATCHPAD(0xC2));
    }
    if (flags & 0x10) {
        probe_x = Map_wall_probe_side_x(edge_delta);
    } else {
        probe_x = Map_wall_probe_step_x(edge_delta);
    }
    if (flags & 0x20) {
        probe_z = Map_wall_probe_side_z(edge_delta);
    } else {
        probe_z = Map_wall_probe_step_z(edge_delta);
    }
    if (flags & 0x40) {
        probe_y = Map_wall_has_y_move(edge_delta);
    } else {
        probe_y = Map_wall_probe_step_y(edge_delta) & flags;
    }
    if (probe_x == 0 && probe_z == 0 && probe_y == 0) {
        return Map_edge_move_nearer(pos, pos2, flags);
    }
    if (probe_x == 0) {
        if (probe_z != 0 && (probe_y == 0 || ABS(edge_delta[1]) > ABS(edge_delta[2]))) {
            pos[2] += edge_delta[2];
            *(s16 *)MEMMAP_PTR(SCRATCHPAD(0x110)) = -(u16)edge_delta[2];
            Map_record_move_z(edge_delta);
            return 0;
        }
    } else {
        if (probe_z != 0) {
            goto both;
        }
        if (probe_y == 0 || ABS(edge_delta[1]) > ABS(edge_delta[0])) {
            pos[0] += edge_delta[0];
            goto move_x_tail;
        }
    }
    pos[1] += edge_delta[1];
    *(s16 *)MEMMAP_PTR(SCRATCHPAD(0x102)) = -(u16)edge_delta[1];
    return Map_record_move_y(edge_delta);
both: /* both walls */
    if (probe_y != 0 && ABS(edge_delta[1]) < (ABS(edge_delta[0]) < ABS(edge_delta[2]) ? ABS(edge_delta[0]) : ABS(edge_delta[2]))) {
        pos[1] += edge_delta[1];
        if (!(flags & 2)) {
            *(s16 *)MEMMAP_PTR(SCRATCHPAD(0x102)) = -(u16)edge_delta[1];
        }
        return Map_record_move_y(edge_delta);
    }
    if (ABS(edge_delta[0]) < ABS(edge_delta[2])) {
        pos[0] += edge_delta[0];
        *(s16 *)MEMMAP_PTR(SCRATCHPAD(0x100)) = -(u16)edge_delta[0];
move_x_tail:
        *(s16 *)MEMMAP_PTR(SCRATCHPAD(0x10C)) = -(u16)edge_delta[0];
        Map_record_move_x(edge_delta);
        return 0;
    }
    pos[2] += edge_delta[2];
    *(s16 *)MEMMAP_PTR(SCRATCHPAD(0x104)) = -(u16)edge_delta[2];
    *(s16 *)MEMMAP_PTR(SCRATCHPAD(0x110)) = -(u16)edge_delta[2];
    Map_record_move_z(edge_delta);
    return 0;
}

#undef ABS
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", Map_edge_move);
#endif

/* MATCHING since m7-lane6big16 (pc_functest Map_wall_resolve_yz.c still checks it against the asm's model). A callee of Map_edge_move; the z-axis twin of Map_wall_resolve_xy. */
s32 Map_wall_probe_side_y(s16 *arg0);

/* Resolves the y or z push selected by the wall probes during Map_edge_move and Bdc8's movement step.
 * The contact edges come from scratchpad and edge_sel chooses the z edge. Moves pos alone on contact,
 * otherwise moves pos and dst together. A y push returns the result of Map_record_move_y. */
s32 Map_wall_resolve_yz(s16 *pos, s16 *dst, s32 edge_sel) {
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
    wall_z = Map_wall_probe_side_z(push);
    wall_y = Map_wall_probe_side_y(push);
    if (wall_z != 0 || wall_y != 0) {
        if (wall_y != 0) {
            if ((push[1] < 0 ? -push[1] : push[1]) < (push[2] < 0 ? -push[2] : push[2])) {
                pos[1] += push[1];
                *(s16 *)MEMMAP_PTR(SCRATCHPAD(0x102)) = -push[1];
                return Map_record_move_y(push);
            }
        }
        pos[2] += push[2];
        *(s16 *)MEMMAP_PTR(SCRATCHPAD(0x104)) = -push[2];
        Map_record_move_z(push);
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
            return Map_record_move_y(push);
        }
        pos[2] += push[2];
        dst[2] += push[2];
        Map_record_move_z(push);
        return 0;
    }
}

/* Resolves the y or x push selected by the wall probes during Map_edge_move and Bdc8's movement step.
 * The contact edges come from scratchpad and edge_sel chooses the x edge. Moves pos alone on contact,
 * otherwise moves pos and dst together. A y push returns the result of Map_record_move_y. */
s32 Map_wall_resolve_xy(s16 *pos, s16 *dst, s32 edge_sel) {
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
    wall_x = Map_wall_probe_side_x(push);
    wall_y = Map_wall_probe_side_y(push);
    if (wall_x != 0 || wall_y != 0) {
        if (wall_y != 0) {
            if ((push[1] < 0 ? -push[1] : push[1]) < (push[0] < 0 ? -push[0] : push[0])) {
                pos[1] += push[1];
                *(s16 *)MEMMAP_PTR(SCRATCHPAD(0x102)) = -push[1];
                return Map_record_move_y(push);
            }
        }
        pos[0] += push[0];
        *(s16 *)MEMMAP_PTR(SCRATCHPAD(0x100)) = -push[0];
        Map_record_move_x(push);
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
            return Map_record_move_y(push);
        }
        pos[0] += push[0];
        dst[0] += push[0];
        Map_record_move_x(push);
        return 0;
    }
}

/* Equivalence checked against the asm by pc_functest (Map_wall_resolve_diagonal.c). A callee
 * of Map_edge_move.
 * Moves the position pos (halfwords x y z) by the contact distances to the scratchpad's edges, for `mode` (0..3; another mode returns 0): dx = S+0xF8 (modes 0, 2)
 * or S+0xF0 (1, 3) minus (x - 4 for 0 and 2, x + 4 for 1 and 3), dz = S+0xF4 (0, 1) or S+0xFC (2, 3) minus (z + 4 for 0 and 1, z - 4 for 2 and 3) (32-bit); t = dx * dz,
 * den = dx * dx + dz * dz (a zero den is the asm's break 7: PS1_DIV, include/ps1ops.h), e[0] = (t * dz) / den and e[2] = (t * dx) / den (the products wrap in 32 bits, each quotient is kept in 16 bits),
 * e[1] = (S+0xD2 > 0 ? S+0xF2 : S+0xFA) - S+0xC2. With S+0xD2 nonzero, |e[0]| >= |e[1]| and |e[2]| >= |e[1]| (the second test only when the first fails) the y move is
 * made: pos[1] += e[1], S+0xFF = 0x20, S+0x102 = -e[1], result 1; every other case pos[0] += e[0], pos[2] += e[2], S+0x10C = -e[0], S+0x110 = -e[2],
 * Map_record_move_x(e), Map_record_move_z(e), result 0. */
/* FAKEMATCH(reload-block, edited body): a `do { } while (0)` after t = dx * dz, the m7-permhits1 permuter hit (refused 2026-11-03). */
s32 Map_wall_resolve_diagonal(s16 *pos, s32 mode) {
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
    do { } while (0); /* the reload-block device the marker names (m7-permhits1 sweep hit) */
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
        Map_record_move_x(e);
        Map_record_move_z(e);
        return 0;
    }
    point->y += e[1];
    *(u8 *)MEMMAP_PTR(SCRATCHPAD(0xFF)) = 0x20;
    *(s16 *)MEMMAP_PTR(SCRATCHPAD(0x102)) = -(u16)e[1];
    return 1;
}

/* Resolves a diagonal/corner wall push for `mode` (0..3; another mode returns 0): computes dx/dz from the scratchpad edges (0xF8/0xF0, 0xF4/0xFC)
 * minus pos[0]/pos[2], clamps the larger axis to the smaller magnitude keeping signs, computes edge_delta[1] from 0xF2/0xFA minus 0xC2 based on 0xD2,
 * and either applies the X/Z push (calling Map_record_move_x/z, returning 0) when 0xD2 == 0 or |edge_delta[0]| < |edge_delta[1]|, or applies the Y push
 * (0xFF = 0x20, 0x102 = -edge_delta[1], returning 1). Equivalence test: src/pc/functest/Map_wall_resolve_corner.c. */
s32 Map_wall_resolve_corner(s16 *pos, s32 mode) {
    s16 edge_delta[3];
    s32 dx, dz, abs_dx, abs_dz;

    switch (mode) {
    case 0:
        dx = *(s16 *)MEMMAP_PTR(SCRATCHPAD(0xF8)) - pos[0];
        dz = *(s16 *)MEMMAP_PTR(SCRATCHPAD(0xF4)) - pos[2];
        break;
    case 1:
        dx = *(s16 *)MEMMAP_PTR(SCRATCHPAD(0xF0)) - pos[0];
        dz = *(s16 *)MEMMAP_PTR(SCRATCHPAD(0xF4)) - pos[2];
        break;
    case 2:
        dx = *(s16 *)MEMMAP_PTR(SCRATCHPAD(0xF8)) - pos[0];
        dz = *(s16 *)MEMMAP_PTR(SCRATCHPAD(0xFC)) - pos[2];
        break;
    case 3:
        dx = *(s16 *)MEMMAP_PTR(SCRATCHPAD(0xF0)) - pos[0];
        dz = *(s16 *)MEMMAP_PTR(SCRATCHPAD(0xFC)) - pos[2];
        break;
    default:
        return 0;
    }
    abs_dx = dx;
    if (abs_dx < 0) {
        abs_dx = -abs_dx;
    }
    abs_dz = dz;
    if (abs_dz < 0) {
        abs_dz = -abs_dz;
    }
    if (abs_dz < abs_dx) {
        if (dx <= 0) {
            edge_delta[0] = -abs_dz;
        } else {
            edge_delta[0] = abs_dz;
        }
        edge_delta[2] = dz;
    } else {
        edge_delta[0] = dx;
        if (dz <= 0) {
            edge_delta[2] = -abs_dx;
        } else {
            edge_delta[2] = abs_dx;
        }
    }
    if (*(s16 *)MEMMAP_PTR(SCRATCHPAD(0xD2)) > 0) {
        edge_delta[1] = *(u16 *)MEMMAP_PTR(SCRATCHPAD(0xF2)) - *(u16 *)MEMMAP_PTR(SCRATCHPAD(0xC2));
    } else {
        edge_delta[1] = *(u16 *)MEMMAP_PTR(SCRATCHPAD(0xFA)) - *(u16 *)MEMMAP_PTR(SCRATCHPAD(0xC2));
    }
    if (*(s16 *)MEMMAP_PTR(SCRATCHPAD(0xD2)) == 0 || (edge_delta[0] < 0 ? -edge_delta[0] : edge_delta[0]) < (edge_delta[1] < 0 ? -edge_delta[1] : edge_delta[1])) {
        pos[0] += edge_delta[0];
        pos[2] += edge_delta[2];
        Map_record_move_x(edge_delta);
        Map_record_move_z(edge_delta);
        return 0;
    }
    pos[1] += edge_delta[1];
    *(u8 *)MEMMAP_PTR(SCRATCHPAD(0xFF)) = 0x20;
    *(s16 *)MEMMAP_PTR(SCRATCHPAD(0x102)) = -edge_delta[1];
    return 1;
}

/* A callee of Map_edge_move (pc_functest Map_edge_move_nearer.c). The original evaluates every |..| and the minimum anew at each use: ABS and MIN macros.
 * Moves the position pos (halfwords x y z; pos2 a second record of the same layout, moved alike) against the nearer of two contact edges per axis: edge_delta[0] is S+0xF0 or
 * S+0xF8 (S+0xF0 when its distance from x is less than the distance to S+0xF8), edge_delta[2] is S+0xF4 or S+0xFC the same way from z, edge_delta[1] is S+0xF2 (always when flags bit 1 is set)
 * or S+0xFA from y, each minus the coordinate (16 bits). With flags bit 0 set, |edge_delta[1]| < the smaller of |edge_delta[0]| and |edge_delta[2]| and S+0xFF & 0x30 clear: the y move,
 * pos[1] += edge_delta[1], pos2[1] += edge_delta[1], S+0x102 = -edge_delta[1], the result is Map_record_move_y(edge_delta). Otherwise the x move (pos[0], pos2[0] += edge_delta[0], Map_record_move_x(edge_delta)) when |edge_delta[0]| < |edge_delta[2]|
 * or when neither |edge_delta[2]| < |edge_delta[0]| nor S+0xFF & 3, else the z move (pos[2], pos2[2] += edge_delta[2], Map_record_move_z(edge_delta)); result 0. (The asm also tests S+0xFF & 0xC on the way to
 * the third test; it cannot change the outcome, and the C keeps it as the asm has it.) */
#define SP16(off) (*(s16 *)MEMMAP_PTR(SCRATCHPAD(off)))
#define ABS(x) ((x) < 0 ? -(x) : (x))
#define MIN(a, b) ((a) < (b) ? (a) : (b))
s32 Map_edge_move_nearer(s16 *pos, s16 *pos2, s32 flags) {
    s16 edge_delta[3];

    if (ABS(SP16(0xF0) - pos[0]) < ABS(SP16(0xF8) - pos[0])) {
        edge_delta[0] = SP16(0xF0) - pos[0];
    } else {
        edge_delta[0] = SP16(0xF8) - pos[0];
    }
    if (ABS(SP16(0xF4) - pos[2]) < ABS(SP16(0xFC) - pos[2])) {
        edge_delta[2] = SP16(0xF4) - pos[2];
    } else {
        edge_delta[2] = SP16(0xFC) - pos[2];
    }
    if (flags & 2) {
        edge_delta[1] = SP16(0xF2) - pos[1];
    } else if (ABS(SP16(0xF2) - pos[1]) < ABS(SP16(0xFA) - pos[1])) {
        edge_delta[1] = SP16(0xF2) - pos[1];
    } else {
        edge_delta[1] = SP16(0xFA) - pos[1];
    }
    if (flags & 1) {
        if (ABS(edge_delta[1]) < MIN(ABS(edge_delta[0]), ABS(edge_delta[2])) && !(*(u8 *)MEMMAP_PTR(SCRATCHPAD(0xFF)) & 0x30)) {
            pos[1] += edge_delta[1];
            pos2[1] += edge_delta[1];
            SP16(0x102) = -edge_delta[1];
            return Map_record_move_y(edge_delta);
        }
    }
    /* Three tests in the original's order and sense, each a jump to one of the two moves (one combined condition makes cc1 share the second test's
     * two sign leaves, which the original keeps apart). The 0xC test cannot change the outcome; it is kept as the original has it. */
    if (!(ABS(edge_delta[0]) > ABS(edge_delta[2]) || (*(u8 *)MEMMAP_PTR(SCRATCHPAD(0xFF)) & 3))) {
        goto move_x;
    }
    if (ABS(edge_delta[0]) >= ABS(edge_delta[2]) && !(*(u8 *)MEMMAP_PTR(SCRATCHPAD(0xFF)) & 0xC)) {
        goto move_z;
    }
    if (ABS(edge_delta[0]) < ABS(edge_delta[2])) {
        goto move_x;
    }
    goto move_z;
move_x:
    pos[0] += edge_delta[0];
    pos2[0] += edge_delta[0];
    Map_record_move_x(edge_delta);
    return 0;
move_z:
    pos[2] += edge_delta[2];
    pos2[2] += edge_delta[2];
    Map_record_move_z(edge_delta);
    return 0;
}
#undef MIN
#undef ABS
#undef SP16

/* Tests the requested x step against the contact distance in scratchpad
 * +0xD0. The step must fit the nonzero distance, and scratchpad +0xFF
 * bits 1/0 must allow the chosen direction (positive/negative). */
s32 Map_wall_probe_step_x(s16 *move) {
    s32 contact_distance = *(s16 *)MEMMAP_PTR(SCRATCHPAD(0xD0));
    s32 outside_distance = 0;
    s32 result;
    s32 step;

    if (contact_distance == 0 || (step = move[0], (contact_distance < 0 ? -contact_distance : contact_distance) < (step < 0 ? -step : step))) {
        outside_distance = 1;
    }
    result = outside_distance ^ 1;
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

/* Tests the requested z step against the contact distance in scratchpad
 * +0xD4. The step must fit the nonzero distance, and scratchpad +0xFF
 * bits 3/2 must allow the chosen direction (positive/negative). */
s32 Map_wall_probe_step_z(s16 *move) {
    s32 contact_distance = *(s16 *)MEMMAP_PTR(SCRATCHPAD(0xD4));
    s32 outside_distance = 0;
    s32 result;
    s32 step;

    if (contact_distance == 0 || (step = move[2], (contact_distance < 0 ? -contact_distance : contact_distance) < (step < 0 ? -step : step))) {
        outside_distance = 1;
    }
    result = outside_distance ^ 1;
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

/* Tests the requested y step against the contact distance in scratchpad
 * +0xD2. The step must fit the nonzero distance, and scratchpad +0xFF
 * bits 5/4 must allow the chosen direction (positive/negative). */
s32 Map_wall_probe_step_y(s16 *move) {
    s32 contact_distance = *(s16 *)MEMMAP_PTR(SCRATCHPAD(0xD2));
    s32 outside_distance = 0;
    s32 result;
    s32 step;

    if (contact_distance == 0 || (step = move[1], (contact_distance < 0 ? -contact_distance : contact_distance) < (step < 0 ? -step : step))) {
        outside_distance = 1;
    }
    result = outside_distance ^ 1;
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

/* Side test without the length condition, x: S+0xD0 nonzero and S+0xFF bit 1 (move[0] > 0) or bit 0 clear. Map_wall_probe_step_x
 * without its step-length test; Map_edge_move and the wall resolvers call it. */
s32 Map_wall_probe_side_x(s16 *move) {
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

/* As Map_wall_probe_side_x for z: S+0xD4, move[2], bits 3 / 2. */
s32 Map_wall_probe_side_z(s16 *move) {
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

/* As Map_wall_probe_side_x for y: S+0xD2, move[1], bits 5 / 4. */
s32 Map_wall_probe_side_y(s16 *move) {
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

/* With mask 0x40, Map_edge_move uses the vertical delta alone to decide
 * whether a Y move is available. */
s32 Map_wall_has_y_move(s16 *move) {
    return move[1] != 0;
}

/* Records an x move: when S+0xFF has bit 0 or 1 set the halfword S+0x106 is cleared; S+0xFF becomes 1 when move[0] > 0, else 2. */
void Map_record_move_x(s16 *move) {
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
void Map_record_move_z(s16 *move) {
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
s32 Map_record_move_y(s16 *move) {
    if (move[1] > 0) {
        *(u8 *)MEMMAP_PTR(SCRATCHPAD(0xFF)) = 0x10;
        return 0;
    }
    *(u8 *)MEMMAP_PTR(SCRATCHPAD(0xFF)) = 0x20;
    return 1;
}

/* What Map_trigger_lookup finds for an actor record: the position and angle in the stage's coordinates, the entry's type and its parameter. */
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
/* FUNCTIONAL: equivalence checked against the asm by hand and by make nonmatching-check; by the native test src/pc/functest/Stage_trigger_test.c. Near-match:
 * 231 differing lines, same size (score 1065; it was 524 lines, 2176 vs 2256 bytes, score 28936; most of the lines are the jump table's .rodata
 * offsets in the nonmatching link, which move with other files' tables: 980 earlier the same day). What is left is register allocation only: the type
 * lives in s3 here and in s4 in the original, so its every use differs by a register name, and case 3's loop has a0 and a1 swapped (the entry pointer
 * and the hit's z). Not moved by where the type is read (four forms), q's type (four), case 3's tests (five forms) or the locals' order (41 orders);
 * the farm permuter (20 min, 8 cores, 38329 iterations) got 180 against its base 235 only inside a `do { } while (0)`, which is not kept. */
extern u8 D_8008AA44[], D_8008AA50[], D_8008AA58[], D_8008AA60[], D_8008AA68[], D_8008AA6C[], D_8008AA70[]; /* by type, or by the parameter's low nibble */
extern u32 D_800C1C84[];
extern u16 D_800C1C8A[];
s32 Map_trigger_lookup(u8 *rec, u32 vec, Stg_hit *out);
s32 Stage_trigger_actor_can_use(u8 *actor);
s32 Stage_trigger_check_locked(Stg_ent *entry);
s32 Stage_trigger_request_scene(Stg_ent *ent);
void Stage_queue_sound_file(void);
void func_80063BC8(s32 a, s32 b, s32 c, s32 d);

typedef struct {
    s16 v[4];
} Stg_quad; /* the four halfwords of a position (x, y, z, angle), copied as one */

/* The actor record's trigger test: Map_trigger_lookup looks the record's position up in the stage's trigger data and fills the hit (type and parameter in
 * its last two halfwords); then by type: 1 and 8 and 2/4/5/6 and 3 search the scratchpad list (0x50) for the entry at the hit's position and fill
 * the request record at Stage_request (modes -1 and 2, or the transfer of case 3 with its sound and file request), 0x10 nudges the record, and the
 * rest call func_80063BC8 with a byte from the type's table or set a flag. Records whose high nibble of +1 is clear are checked for +0xBD (zero
 * here) and passed to Stage_trigger_actor_can_use (the gate), the others are not. Returns the type, or 0 when nothing was found. The raw record offsets (+0x14.. +0xBD)
 * are the actor record's PS1 layout. */
u16 Stage_trigger_test(u8 *rec) {
    Stg_hit h;
    u8 *gate; /* rec, or 0 when the record's high nibble of +1 is set: the gate is skipped then */
    Stg_ent *ent;
    u32 type;
    u16 par;

    /* PS1-layout: the record's probe vector address +0x78 */
    if (Map_trigger_lookup(rec, *(u32 *)(rec + 0x78), &h) == 0) {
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
        if (Stage_trigger_actor_can_use(gate) == 0) {
            break;
        }
        for (ent = PS1_P(Stg_ent, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x50))); ent->flags != -1; ent++) {
            if (h.pos[0] == ent->pos[0] && h.pos[1] == ent->pos[1] && h.pos[2] == ent->pos[2] &&
                (((h.pos[3] - ent->pos[3]) + 0x200) & 0xFFF) < 0x401) {
                if (Stage_trigger_check_locked(ent) != 0) {
                    break;
                }
                if (Stage_trigger_request_scene(ent) != 0) {
                    break;
                }
                Stage_request[0].mode = 2;
                *(Stg_quad *)Stage_request[0].dst = *(Stg_quad *)ent->dst;
                Stage_request[0].ang = ent->dst[3];
                Stage_request[0].b16 = ent->b6;
                Stage_request[0].b17 = ent->b7;
                Stage_request[0].b15 = 0;
                Stage_request[0].b19 = 0x15;
                Stage_request[0].b18 = 2;
                Stage_queue_sound_file();
                break;
            }
        }
        break;
    case 3: {
        s32 hit_x, hit_z;
        if (Stage_trigger_actor_can_use(gate) == 0) {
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
            if (Stage_trigger_check_locked(ent) != 0) {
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
        if (Stage_trigger_actor_can_use(gate) == 0) {
            break;
        }
        for (ent = PS1_P(Stg_ent, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x50))); ent->flags != -1; ent++) {
            if (h.pos[0] == ent->pos[0] && h.pos[1] == ent->pos[1] && h.pos[2] == ent->pos[2]) {
                if (Stage_trigger_check_locked(ent) != 0) {
                    break;
                }
                Stage_request[0].mode = 2;
                *(Stg_quad *)Stage_request[0].dst = *(Stg_quad *)ent->dst;
                Stage_request[0].ang = ent->dst[3];
                Stage_request[0].b16 = ent->b6;
                Stage_request[0].b17 = ent->b7;
                Stage_request[0].b15 = 0;
                Stage_request[0].b19 = 0x15;
                Stage_request[0].b18 = 2;
                Stage_queue_sound_file();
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
        if (Stage_trigger_actor_can_use(gate) != 0) {
            func_80063BC8(0, 0, 0, D_8008AA58[type] + (par & 0xF));
        }
        break;
    case 0x61: case 0x62: case 0x63: case 0x64:
        if (Stage_trigger_actor_can_use(gate) != 0) {
            func_80063BC8(0, 0x10, 0, D_8008AA58[type] + (par & 0xF));
        }
        break;
    case 0x2C:
    case 0x2D:
        if (Stage_trigger_actor_can_use(gate) != 0) {
            func_80063BC8(0, 0, 0, D_8008AA6C[par & 0xF]);
        }
        break;
    case 0x2F:
        if (Stage_trigger_actor_can_use(gate) != 0) {
            func_80063BC8(0, 0, 0, D_8008AA44[par & 0xF]);
        }
        break;
    case 0x38:
        if (Stage_trigger_actor_can_use(gate) != 0) {
            func_80063BC8(0, 0, 0, D_8008AA60[par & 0xF]);
        }
        break;
    case 0x3B:
        if (Stage_trigger_actor_can_use(gate) != 0) {
            func_80063BC8(0, 0, 0, D_8008AA68[par & 0xF]);
        }
        break;
    case 0x44:
        if (Stage_trigger_actor_can_use(gate) != 0) {
            func_80063BC8(0, 0, 0, D_8008AA50[par & 0xF]);
        }
        break;
    case 0x50:
        if (Stage_trigger_actor_can_use(gate) != 0) {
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
        if (Stage_trigger_actor_can_use(gate) != 0) {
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
        if (Stage_trigger_actor_can_use(gate) != 0 && (par & 0xFF) == 0) {
            if (Sce_flag_test(0x56) == 0) {
                D_800C1C8A[0] |= 0x40;
            } else {
                func_80063BC8(0, 0, 0, 1);
            }
        }
        break;
    case 0x54:
        if (Stage_trigger_actor_can_use(gate) != 0) {
            D_800C1C84[0] |= 1 << PS1_SHIFT_COUNT(par);
        }
        break;
    case 0x56:
        if (Stage_trigger_actor_can_use(gate) != 0 && (par & 0xFF) == 0) {
            func_80063BC8(0, 0, 0, 0x1C);
        }
        break;
    shift:
        Stage_request[0].mode = -1;
        /* PS1-layout: the gate record's x +0x14, y +0x16, z +0x18 and angle +0x56 */
        Stage_request[0].dst[0] = ent->dst[0] + *(u16 *)(gate + 0x14) - ent->pos[0];
        Stage_request[0].dst[1] = *(u16 *)(gate + 0x16);
        Stage_request[0].dst[2] = ent->dst[2] + *(u16 *)(gate + 0x18) - ent->pos[2];
        Stage_request[0].ang = *(u16 *)(gate + 0x56);
        Stage_request[0].b16 = ent->b6;
        Stage_request[0].b17 = ent->b7;
        Stage_request[0].b15 = 0;
        break;
    transfer:
        *(Stg_quad *)Stage_request[0].pos = *(Stg_quad *)h.pos;
        *(Stg_quad *)Stage_request[0].dst = *(Stg_quad *)ent->dst;
        Stage_request[0].h10 = ent->pos[3];
        Stage_request[0].ang = ent->dst[3];
        Stage_request[0].b16 = ent->b6;
        Stage_request[0].b17 = ent->b7;
        Stage_request[0].b19 = 0xA;
        Stage_request[0].b15 = 0;
        Stage_request[0].b18 = 2;
        func_8002EE90(0x56, 5);
        func_8001DA8C(0x7B0);
        Stage_queue_sound_file();
        break;
    case 0x60:
        if (Stage_trigger_actor_can_use(gate) != 0) {
            func_80063BC8(0, 0x10, 0, D_8008AA70[par & 0xF]);
        }
        break;
    }
    return type;
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", Stage_trigger_test);
#endif

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked against the asm by hand and by make nonmatching-check; by the native test src/pc/functest/Map_trigger_lookup.c. m7-lane6big6 brought it from
 * 243 differing lines, 1,068 of 1,140 bytes, score 14,680 to 47 lines, 1,144 bytes, score 925 (tools/diff.py --nonmatching): `mov` copied from the record and `pos` from it, the
 * identity a word at a time, Map_set_probe_vector's body written out, the cell's list through its KUSEG address, the probe copy in both arms. The residue is the box test's call: the
 * asm passes a0 alone (a1 keeps the 0x1F8000C0 the copy left), and the typed call loads a1 again after the join (8 bytes). m7-lane6big8: the cell's list as its own
 * pointer (925 -> 895); the one-argument call on the PS1 side only (a VERSION_PC site) measures 335, not a match: the identity's first word is stored before
 * RotMatrixY's arguments where the asm stores it in the call's delay slot, and the record pointers swap s3/s4 and s1/s2, so the site is not kept. */
/* The trigger lookup of an actor record: moves the record's position 0x40 units along its heading (the rotation about Y by the halfword at +0x56 applied
 * to (0, 0, -0x40)), lists the cells Map_cells_around_point finds for the unmoved position, and walks each cell's boxes (the 12-byte records of the table at
 * scratchpad 0x4C, as func_80048EA4 does) for a trigger part: a part whose halfword at +4 is 0x100 or more, whose box test (D_8008AA24 by the high
 * nibble of the low byte, called with the box and the stale register value 0x1F8000C0 the asm leaves in a1) accepts the probe point (the moved position
 * when bit 15 of the part's halfword +6 is set, else the unmoved one) and whose sub-parts, cut by Map_part_slope_height, enclose the probe height (scratchpad
 * 0xC2). A hit fills the 12 bytes at `out` (x, y, z at the box and part centres, the record's angle, the part's type byte and its +6 halfword) and
 * returns 1; none zeroes out[4] and out[5] and returns 0. `vec`, when not 0, is a PS1 address of three words that go to scratchpad 0x124..0x12C (else
 * zeros). The raw offsets are the actor record's and the stage data's PS1 layout. */
s32 Map_trigger_lookup(u8 *rec, u32 vec, Stg_hit *out) {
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
    if (vec != 0) { /* Map_set_probe_vector's body, written out here */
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
                        Map_part_slope_height(box, *(u8 *)q);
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
INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", Map_trigger_lookup);
#endif

s32 Actor_has_weapon_action(s8 *arg0);

/* Allow a trigger when the actor is unbound, in action 0, 1 or 4, and
 * has newly pressed its interaction button while free to act. */
s32 Stage_trigger_actor_can_use(u8 *actor) {
    if (actor != NULL) {
        u32 action = actor[9]; /* PS1-layout */
        /* Widening pressed to u32 or s32 changes one instruction at the same 116 B. */
        u16 pressed = *(u16 *)(actor + 0x11E); /* PS1-layout */

        if (*(s32 *)(actor + 0x184) == 0) { /* PS1-layout */
            if (action < 2 || action == 4) {
                if ((*(u16 *)(actor + 0x136) & pressed) != 0) { /* PS1-layout */
                    if (Actor_has_weapon_action((s8 *)actor) == 0) {
                        return 1;
                    }
                }
            }
        }
    }
    return 0;
}

void func_80063BC8(s32 a0, s32 a1, s32 a2, s32 a3);

/* A global or entry-specific scene flag can block the transfer.
 * On a lock, use the second flag group to decide whether to post the
 * entry's message. Return 1 to tell Stage_trigger_test to stop. */
s32 Stage_trigger_check_locked(Stg_ent *entry) {
    if (Sce_flag_test(0x7E0) == 0) {
        if (Sce_flag_test((entry->flags & 0x1F) | 0x7E0) == 0) {
            return 0;
        }
    }
    if (Sce_flag_test(0x7C0) != 0) {
        return 1;
    }
    if (Sce_flag_test((entry->flags & 0x1F) | 0x7C0) != 0) {
        return 1;
    }
    func_80063BC8(0, 0, 0, entry->h4);
    return 1;
}

extern s8 D_800C1B62[];

/* Uses the matched stage trigger's kind to request a scripted scene.
 * Kind 1 requires flag 0x2C and the stage gate to be clear. Kinds 2 and 3
 * consume their one-shot flags. Return 1 after issuing a request. */
/* MATCHING (m7-swfix21; was FUNCTIONAL, 17 differing lines): kind 0 shares the default's return (the case tree tests 1 first, then < 2), and each
 * case makes its own Scene_start_transition call and return 1, which cc1 merges into one tail. Native test src/pc/functest/Stage_trigger_request_scene.c (kept). */
s32 Stage_trigger_request_scene(Stg_ent *trigger) {
    switch (trigger->kind) {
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
        Scene_start_transition(0x1B);
        return 1;
    case 2:
        if (Sce_flag_test(0x28) != 0) {
            return 0;
        }
        func_8001DA8C(0x28);
        Scene_start_transition(0x18);
        return 1;
    case 3:
        if (Sce_flag_test(0x29) != 0) {
            return 0;
        }
        func_8001DA8C(0x29);
        Scene_start_transition(0x27);
        return 1;
    }
}

extern u32 Hit_test_queue_tail[], Hit_target_queue_tail[]; /* pointer variables (C1: u32); [] keeps lui addressing (outside the gp window) */
extern u8 D_800BC058[], D_800BC360[]; /* extents unknown */

/* Points the two queue cursors at the start of their buffers: Hit_test_queue_tail (the hit-test queue, see the next function) at D_800BC058 and
 * Hit_target_queue_tail (the queue of targets) at D_800BC360.
 * MATCHING (m7-swfix16; was FUNCTIONAL): the C was already byte for byte the asm with the []-declared pointer variables, the form the
 * matched Debug_menu_step uses for its unsized externs; it was kept FUNCTIONAL only for that declaration. */
void Hit_queues_reset(void) {
    Hit_test_queue_tail[0] = PS1_A(D_800BC058);
    Hit_target_queue_tail[0] = PS1_A(D_800BC360);
}

/* A queued test of one object against the targets: the object's address, the kind 0..7, an argument and a value. */
typedef struct {
    u32 obj;
    s16 kind;
    s16 arg;
    u32 val;
} HitRec;
PS1_LAYOUT(HitRec, 12);

/* Queues a test of the object (when its flag byte has bit 0 or 1): appends the 12-byte record {object, kind, arg, val} at *Hit_test_queue_tail, which advances. */
/* (pp is loaded before the test and reassigned, as in Hit_queue_target: that makes the final store reload the address, as the asm does.) */
void func_80051B68(u8 *rec, s32 kind, s32 arg, u32 val) {
    u32 *pp;

    pp = Hit_test_queue_tail;
    if ((rec[0] & 3) != 0U) {
        u32 w = pp[0];
        HitRec *q;

        pp = PS1_P(u32, w);
        q = (HitRec *)pp;
        q->obj = PS1_A(rec);
        q->kind = kind;
        q->arg = arg;
        q->val = val;
        Hit_test_queue_tail[0] = w + 12;
    }
}

/* Registers the object as a hit target for this frame (when its flag byte has bit 0 or 1): appends its address to the target queue at
 * *Hit_target_queue_tail, which advances, and clears its halfword +0x7C, where Contact_run_queue stores the first hit result.
 * (cursor is loaded before the test and reassigned, as pp is in func_80051B68: the final store then reloads the address, as the asm does;
 * the direct form `*PS1_P(u32, Hit_target_queue_tail[0]) = ...` gives 5 differing lines.) */
void Hit_queue_target(u8 *rec) {
    u32 *cursor;

    cursor = Hit_target_queue_tail;
    if ((rec[0] & 3) != 0U) {
        u32 tail = cursor[0];

        cursor = PS1_P(u32, tail);
        *cursor = PS1_A(rec);
        Hit_target_queue_tail[0] = tail + 4;
    }
    *((u16 *)(rec + 0x7C)) = 0; /* PS1-layout: the target's hit result */
}

extern u8 D_8009A784[]; /* a work block (PS1-layout); the helpers get its address minus 0x14 */
s32 Contact_move_target(u32 obj, u32 target, s32 arg, s32 mode);

/* Runs the queued tests (12-byte records D_800BC058..Hit_test_queue_tail) against every queued target (D_800BC360..Hit_target_queue_tail): skips self-hits,
 * dispatches kinds 0..3 directly to Contact_move_target/Contact_test_object and kinds 4..7 via the copied coordinate work block D_8009A784,
 * stores the first nonzero hit in target+0x7C and retests up to 9 times before advancing; clears both queues at the end.
 * Equivalence test: src/pc/functest/Contact_run_queue.c. */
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
void Contact_run_queue(void) {
    s32 retry_count = 0;
    u32 *target_ptr = (u32 *)D_800BC360; /* PS1-layout */
    HitRec *hit_rec;
    ContactQueueWork *work;
    s32 hit;
    u32 pos_x, pos_y, pos_z;

    if (target_ptr != PS1_P(u32, Hit_target_queue_tail[0])) {
        work = (ContactQueueWork *)D_8009A784;
        do {
            hit = 0;
            hit_rec = (HitRec *)D_800BC058;
            if (hit_rec != PS1_P(HitRec, Hit_test_queue_tail[0])) {
                do {
                    hit = 0;
                    if (hit_rec->obj == *target_ptr) {
                        hit_rec++;
                        continue;
                    }
                    {
                        s32 kind = hit_rec->kind;
                        s32 arg = hit_rec->arg;
                        u32 val = hit_rec->val;

                        switch ((u32)kind) {
                        case 0:
                            hit = Contact_move_target(hit_rec->obj, *target_ptr, arg, 0);
                            break;
                        case 1:
                            hit = Contact_test_object(hit_rec->obj, *target_ptr, hit_rec->obj, arg, val, 0);
                            break;
                        case 2:
                            hit = Contact_move_target(hit_rec->obj, *target_ptr, arg, 1);
                            break;
                        case 3:
                            hit = Contact_test_object(hit_rec->obj, *target_ptr, hit_rec->obj, arg, val, 1);
                            break;
                        case 4:
                        case 6:
                            pos_x = *(u16 *)(PS1_P(u8, hit_rec->obj) + 0x38); /* PS1-layout */
                            work->position2[0] = pos_x;
                            work->position[0] = pos_x;
                            pos_y = *(u16 *)(PS1_P(u8, hit_rec->obj) + 0x3A); /* PS1-layout */
                            work->position2[1] = pos_y;
                            work->position[1] = pos_y;
                            pos_z = *(u16 *)(PS1_P(u8, hit_rec->obj) + 0x3C); /* PS1-layout */
                            pos_x <<= 16;
                            pos_y <<= 16;
                            work->fixed2[0] = pos_x;
                            work->fixed[0] = pos_x;
                            work->fixed2[1] = pos_y;
                            work->fixed[1] = pos_y;
                            work->zero40[0] = 0;
                            work->zero40[1] = 0;
                            work->zero40[2] = 0;
                            work->zero30[0] = 0;
                            work->zero30[1] = 0;
                            work->zero30[2] = 0;
                            work->position2[2] = pos_z;
                            work->position[2] = pos_z;
                            pos_z <<= 16;
                            work->fixed2[2] = pos_z;
                            work->fixed[2] = pos_z;
                            /* PS1-layout: source words +0x14 and +0x44, after all coordinate stores. */
                            work->word74 = *(u32 *)(PS1_P(u8, hit_rec->obj) + 0x14);
                            work->word64 = *(u32 *)(PS1_P(u8, hit_rec->obj) + 0x44);
                            hit = Contact_move_target(PS1_A(work) - 0x14, *target_ptr, -1, 1);
                            break;
                        case 5:
                        case 7:
                            pos_x = *(u16 *)(PS1_P(u8, hit_rec->obj) + 0x38); /* PS1-layout */
                            work->position2[0] = pos_x;
                            work->position[0] = pos_x;
                            pos_y = *(u16 *)(PS1_P(u8, hit_rec->obj) + 0x3A); /* PS1-layout */
                            work->position2[1] = pos_y;
                            work->position[1] = pos_y;
                            pos_z = *(u16 *)(PS1_P(u8, hit_rec->obj) + 0x3C); /* PS1-layout */
                            pos_x <<= 16;
                            pos_y <<= 16;
                            work->fixed2[0] = pos_x;
                            work->fixed[0] = pos_x;
                            work->fixed2[1] = pos_y;
                            work->fixed[1] = pos_y;
                            work->zero40[0] = 0;
                            work->zero40[1] = 0;
                            work->zero40[2] = 0;
                            work->zero30[0] = 0;
                            work->zero30[1] = 0;
                            work->zero30[2] = 0;
                            work->position2[2] = pos_z;
                            work->position[2] = pos_z;
                            pos_z <<= 16;
                            work->fixed2[2] = pos_z;
                            work->fixed[2] = pos_z;
                            /* PS1-layout: source words +0x14 and +0x44, after all coordinate stores. */
                            work->word74 = *(u32 *)(PS1_P(u8, hit_rec->obj) + 0x14);
                            work->word64 = *(u32 *)(PS1_P(u8, hit_rec->obj) + 0x44);
                            hit = Contact_test_object(PS1_A(work) - 0x14, *target_ptr, hit_rec->obj, -1, val, 1);
                            break;
                        }
                    }
                    if (hit != 0) {
                        break;
                    }
                    hit_rec++;
                } while (hit_rec != PS1_P(HitRec, Hit_test_queue_tail[0]));
            }
            if (hit != 0) {
                *(s16 *)(PS1_P(u8, *target_ptr) + 0x7C) = hit;
                retry_count++;
                if (retry_count < 9) {
                    continue;
                }
            }
            retry_count = 0;
            target_ptr++;
        } while (target_ptr != PS1_P(u32, Hit_target_queue_tail[0]));
    }
    Hit_test_queue_tail[0] = PS1_A(D_800BC058);
    Hit_target_queue_tail[0] = PS1_A(D_800BC360);
}

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked against the asm by the native test src/pc/functest/Contact_test_object.c (pc_functest: recording doubles for the six callees that are asm or in another
 * unit, a model of the asm in its order, literal rows, boundary and random calls, flawed models and mutants). Not matched: 46 differing lines, 1568 B as the original (score 334,
 * m7-fablepass8; 66 lines, score 939 before it; 222 lines, 1328 B, score 15349, with the axis test a called helper). Measured in place: the three axis tests written out (HIT_AXIS: the limit computed before |a|, its `?:` on
 * >= 0, the abs on < 0), the two position vectors copied as VECTOR blocks, the locals declared in the original's stack order (rot_matrix, cur, sav, gaps, object_pos, object_prev, rel, move, zero, rot), the
 * record addresses passed as PS1_A of the pointers (one register for both), the release's height written in each arm (`+=` in the first, the sum through the word local in the
 * second: 66 -> 58 lines with the next item alone, 46 with both), the hold's two bytes stored before its word (+0x74, +0x76, +0xC0). Residue: the original's frame is 0xF8 bytes
 * with 16 unused bytes at 0xC0..0xCF (ours 0xF0, 8), which moves every saved-register slot, and the order of the three parameter copies in the prologue
 * (docs/hard/hard-m7-fablepass8.md). */
/* The contact test of the target actor record against the object (both PS1 addresses; the records are accessed at raw byte offsets, PS1-layout). The probe Contact_probe_floor first says
 * whether the target (at its 16.16 position +0x1C..) touches the object. Without a contact (0): a target that is held (+0x76 set by this object, +0xC0 = obj2) is released by moving it
 * along the object's displacement (+0x44..+0x48), turned by the relative angles (the target's own +0x114.. when it is class zero) through Math_rotate_point_about_pivot; the result is 0x4000. With a
 * contact: both position vectors and the working vectors (Contact_read_part_positions) are set up, Contact_carry_position and Contact_push_out move the position (cur, written back to +0x1C/+0x24); a positive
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

s32 Contact_test_object(u32 obj, u32 target, u32 obj2, s32 part_index, u32 val, s32 flag) {
    u8 *object_rec = PS1_P(u8, obj);
    u8 *target_rec = PS1_P(u8, target);
    MATRIX rot_matrix;
    VECTOR cur, sav; /* copies of the target's two position vectors (+0x1C, +0x34), as blocks */
    s32 gap[3], object_pos[4], object_prev[4], rel[3];
    VECTOR move, zero;
    SVECTOR rot;
    s32 new_height; /* the new height of the release with no mode byte, as a word */
    u32 vec;
    s32 mode = *(s8 *)(target_rec + 0x74); /* PS1-layout */
    u32 flip;
    s32 result;

    Contact_read_part_positions(PS1_A(object_rec), object_pos, object_prev, part_index);
    vec = *(u32 *)(target_rec + 0x78); /* PS1-layout */
    Map_set_probe_vector(vec != 0 ? PS1_P(Vec3i, vec) : NULL);
    flip = (Pool_class_of_id(target_rec[1]) == 0) << 15; /* PS1-layout */
    if (Contact_probe_floor(PS1_A(target_rec), PS1_A(object_rec), object_pos, flag, flip) == 0) {
        if (*(s8 *)(target_rec + 0x76) == 0 || obj2 != *(u32 *)(target_rec + 0xC0)) { /* PS1-layout */
            return 0;
        }
        move.vx = *(s16 *)(object_rec + 0x44); /* PS1-layout */
        move.vy = *(s16 *)(object_rec + 0x46); /* PS1-layout */
        move.vz = *(s16 *)(object_rec + 0x48); /* PS1-layout */
        if (flag == 0) {
            rot.vx = *(u16 *)(object_rec + 0x54) - *(u16 *)(target_rec + 0x54); /* PS1-layout */
            rot.vy = *(u16 *)(object_rec + 0x56) - *(u16 *)(target_rec + 0x56); /* PS1-layout */
            rot.vz = *(u16 *)(object_rec + 0x58) - *(u16 *)(target_rec + 0x58); /* PS1-layout */
            if (target_rec[1] == 0) { /* PS1-layout */
                rot.vx = rot.vx + *(u16 *)(target_rec + 0x114); /* PS1-layout */
                rot.vy = rot.vy + *(u16 *)(target_rec + 0x116); /* PS1-layout */
                rot.vz = rot.vz + *(u16 *)(target_rec + 0x118); /* PS1-layout */
            }
            RotMatrixYXZ(&rot, &rot_matrix);
            zero.vx = 0;
            zero.vy = 0;
            zero.vz = 0;
            Math_rotate_point_about_pivot(&rot_matrix, &move, &zero);
        } else if (target_rec[1] == 0) { /* PS1-layout */
            rot.vx = *(u16 *)(target_rec + 0x114); /* PS1-layout */
            rot.vy = *(u16 *)(target_rec + 0x116); /* PS1-layout */
            rot.vz = *(u16 *)(target_rec + 0x118); /* PS1-layout */
            RotMatrixYXZ(&rot, &rot_matrix);
            zero.vx = 0;
            zero.vy = 0;
            zero.vz = 0;
            Math_rotate_point_about_pivot(&rot_matrix, &move, &zero);
        }
        *(u16 *)(target_rec + 0x44) = *(u16 *)(target_rec + 0x44) + move.vx; /* PS1-layout */
        *(u16 *)(target_rec + 0x48) = *(u16 *)(target_rec + 0x48) + move.vz; /* PS1-layout */
        if (*(s8 *)(target_rec + 0x74) != 0) { /* PS1-layout */
            *(u16 *)(target_rec + 0x46) += move.vy; /* PS1-layout */
        } else {
            new_height = *(u16 *)(target_rec + 0x46) + (move.vy - 0x200); /* PS1-layout */
            *(u16 *)(target_rec + 0x46) = new_height; /* PS1-layout */
        }
        *(s8 *)(target_rec + 0x76) = 0; /* PS1-layout */
        *(u32 *)(target_rec + 0xC0) = 0; /* PS1-layout */
        return 0x4000;
    }
    cur = *(VECTOR *)(target_rec + 0x1C); /* PS1-layout */
    sav = *(VECTOR *)(target_rec + 0x34); /* PS1-layout */
    gap[0] = (u32)cur.vx - (u32)sav.vx;
    gap[1] = (u32)cur.vy - (u32)sav.vy;
    gap[2] = (u32)cur.vz - (u32)sav.vz;
    rel[0] = (u32)object_pos[0] - (u32)object_prev[0];
    rel[1] = (u32)object_pos[1] - (u32)object_prev[1];
    rel[2] = (u32)object_pos[2] - (u32)object_prev[2];
    SPAD8(0xF6) = target_rec[0x74]; /* PS1-layout */
    SPAD8(0xF7) = target_rec[0x76]; /* PS1-layout */
    Contact_carry_position(PS1_A(object_rec), PS1_A(target_rec), object_pos, object_prev, &cur.vx, &sav.vx);
    result = Contact_push_out(PS1_A(object_rec), object_pos, &cur.vx, &sav.vx, flag, flip);
    if (result > 0) {
        if (HIT_AXIS(gap[0], rel[0]) || HIT_AXIS(gap[1], rel[1]) || HIT_AXIS(gap[2], rel[2])) {
            if (target_rec[1] == 0 && *(s8 *)MEMMAP_PTR(SCRATCHPAD(0xF7)) == 0) { /* PS1-layout */
                *(u32 *)(target_rec + 0x188) = (*(u32 *)(target_rec + 0x188) + (val & 0xFF)) | (val & ~0xFFu); /* PS1-layout */
                target_rec[0x71] = (u8)(((((((*(s16 *)(object_rec + 0x56) - *(s16 *)(target_rec + 0x56) + *(s16 *)(target_rec + 0x116)) & 0xFFF) + 0x200) >> 10) & 3) + 1) | 0x80); /* PS1-layout */
            }
        }
        if (*(s8 *)MEMMAP_PTR(SCRATCHPAD(0xF6)) == 0 && *(s8 *)MEMMAP_PTR(SCRATCHPAD(0xF7)) != 0) {
            target_rec[0x74] = SPAD8(0xF6); /* PS1-layout: the saved mode byte, 0 here */
            target_rec[0x76] = SPAD8(0xF7); /* PS1-layout */
            *(u32 *)(target_rec + 0xC0) = obj2; /* PS1-layout */
        }
    } else if (result < 0) {
        return 0;
    }
    *(s32 *)(target_rec + 0x1C) = cur.vx; /* PS1-layout */
    *(s32 *)(target_rec + 0x24) = cur.vz; /* PS1-layout */
    if (Contact_probe_floor(PS1_A(target_rec), PS1_A(object_rec), object_pos, flag, flip) != 0) {
        s32 height = *(s32 *)(target_rec + 0x20); /* PS1-layout */

        if (D_80098AC4[0] - 0x40000 < height && height < D_80098AC4[0] + 0x200000 && *(s8 *)(target_rec + 0x74) == 0) { /* PS1-layout */
            *(s32 *)(target_rec + 0x20) = D_80098AC4[0]; /* PS1-layout */
            *(s8 *)(target_rec + 0x76) = 1; /* PS1-layout */
            *(u32 *)(target_rec + 0xC0) = obj2; /* PS1-layout */
        } else {
            *(s32 *)(target_rec + 0x20) = cur.vy; /* PS1-layout */
        }
    } else {
        *(s32 *)(target_rec + 0x20) = cur.vy; /* PS1-layout */
        if (*(s8 *)(target_rec + 0x76) != 0) { /* PS1-layout */
            *(s8 *)(target_rec + 0x74) = mode; /* PS1-layout */
            *(s8 *)(target_rec + 0x76) = 0; /* PS1-layout */
            *(u32 *)(target_rec + 0xC0) = 0; /* PS1-layout */
        }
    }
    func_80030150(((StgMotionArr *)target_rec)->fix.values, ((StgMotionArr *)target_rec)->pos.values);
    return result;
}

#undef HIT_AXIS
#undef SPAD8
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", Contact_test_object);
#endif

void Contact_clear_carry_link(s32 object_addr, s8 *actor);
extern u8 D_8009F108[], D_800C3580[], D_8009CF88[]; /* the pools (slots of 0x3C0, 0x5A4, and the one at D_8009CF88 below), as bytes */
extern u32 D_8009888C[], D_800987E8[], D_80098B20[], D_800987CC[]; /* each pool's in-use bits (bit 31 - n: slot n); outside the gp window: [] */

/* MATCHING (m7-swfix18; was FUNCTIONAL): the C was already byte for byte the asm with the in-use words declared [] (scalars outside the gp
 * window), a MATCHING form since the m7-swfix17 ruling (docs/compiler.md "Extern redeclaration"). Native test src/pc/functest/Contact_clear_carry_links.c
 * (all four pools, every in-use bit, the callee on records that match and records off by one bit). */
/* Clears the freed object's carry links in active slots of the four actor pools.
 * Each pool's bit 31 - slot selects the active records to inspect. */
void Contact_clear_carry_links(s32 object_addr) {
    s32 i;
    u8 *slot;
    u32 bits;

    slot = D_800B51B0;
    bits = D_8009888C[0];
    for (i = 0; i < 2; i++, slot += 0x5F4) { /* PS1-layout */
        if ((bits << i) >> 31) {
            Contact_clear_carry_link(object_addr, (s8 *)slot);
        }
    }
    slot = D_8009F108;
    bits = D_800987E8[0];
    for (i = 0; i < 0x10; i++, slot += 0x3C0) {
        if ((bits << i) >> 31) {
            Contact_clear_carry_link(object_addr, (s8 *)slot);
        }
    }
    slot = D_800C3580;
    bits = D_80098B20[0];
    for (i = 0; i < 4; i++, slot += 0x5A4) {
        if ((bits << i) >> 31) {
            Contact_clear_carry_link(object_addr, (s8 *)slot);
        }
    }
    slot = D_8009CF88;
    bits = D_800987CC[0];
    for (i = 0; i < 0x20; i++, slot += 0x10C) {
        if ((bits << i) >> 31) {
            Contact_clear_carry_link(object_addr, (s8 *)slot);
        }
    }
}

/* Clears the actor's carry flag and object address when it is linked to
 * the object being freed. The actor frame step uses both fields to carry pose. */
void Contact_clear_carry_link(s32 object_addr, s8 *actor) {
    if (actor[0x76] != 0 && object_addr == *(s32 *)(actor + 0xC0)) { /* PS1-layout */
        actor[0x76] = 0; /* PS1-layout */
        *(s32 *)(actor + 0xC0) = 0; /* PS1-layout */
    }
}

/* The ground probe of the contact test (Contact_test_object): for the target's position (flag 0: the position +0x1C..0x24 moved into the object's frame, by the matrix of the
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
        Math_rotate_point_about_pivot(&m, &D_80098AC0, (VECTOR *)vec);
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
                Map_part_slope_height(box, *(u16 *)q);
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
        Math_rotate_point_about_pivot(&m, &D_80098AC0, (VECTOR *)vec);
    }
    return 1;
}

typedef struct {
    s32 w[4];
} Words4; /* four words, copied as one record */

/* Moves a target actor with an object's selected part, then resolves box collisions.
 * Reads both PS1-addressed records; updates the target position and rounded halfwords.
 * Called by Contact_test_object for each part. Returns collision flags, or zero without ground. */
s32 Contact_move_target(u32 object, u32 target, s32 part_index, s32 probe_mode) {
    u8 *target_rec = PS1_P(u8, target);
    s32 pad0[8]; /* Original sibling Map_part_collide: frame 0xC8 leaves sp+0x10..0xAF unused,
                   * covering all of this function's sp+0x18..0x37 and sp+0x78..0x87. */
    s32 current_pos[4];
    s32 previous_pos[4];
    s32 object_pos[4];
    s32 object_prev[4];
    s32 pad1[4]; /* Original sibling Map_part_collide: frame 0xC8, as above. */
    s32 result;
    u32 flip;

    Contact_read_part_positions(object, object_pos, object_prev, part_index);
    result = 0;
    Map_set_probe_vector(PS1_P(Vec3i, *(u32 *)(target_rec + 0x78))); /* PS1-layout */
    flip = (Pool_class_of_id(*(u8 *)(target_rec + 1)) == 0) << 0xF; /* PS1-layout */
    if (Contact_probe_floor(target, object, object_pos, probe_mode, flip) != 0) {
        *(Words4 *)current_pos = *(Words4 *)(target_rec + 0x1C); /* PS1-layout */
        *(Words4 *)previous_pos = *(Words4 *)(target_rec + 0x34); /* PS1-layout */
        Contact_carry_position(object, target, object_pos, object_prev, current_pos, previous_pos);
        result = Contact_push_out(object, object_pos, current_pos, previous_pos, probe_mode, flip);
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
/* FUNCTIONAL: equivalence checked against the asm by the native test src/pc/functest/Contact_push_out.c (pc_functest: recording doubles for the callees, a model of the asm in its order, literal rows,
 * boundary and random scenes, flawed models and mutants). m7-lane6big6 brought it from 277 differing lines, 1,588 of 1,620 bytes, score 14,073 to 79 lines, 1,620 bytes, score 1,126
 * (tools/diff.py --nonmatching): the retry written as a goto, the motion before the boxes, the part fields read off `part`, |d| written out at each comparison, the adjustment as plain
 * sequential updates. The residue: cc1 keeps the addresses of 0xC4 and 0xC2 in registers in the adjustment too (the asm only 0xC0, 0x100..0x10A and 0x10C..0x110), and hit / mode ^ 0x8000
 * and the entry / part pointers swap registers. Measured and no better: 0xC4/0xC2 read signed, the sums held in locals, mode ^ 0x8000 in a local, hit declared after pass, the part
 * record walked as halfwords (3,021). */
/* The push-out of the contact test (Contact_test_object): moves the target's current position `cur` (a 16.16 position vector) out of the object's boxes, the way Map_collide_move does for the floor
 * and the cell boxes, and says in which direction it moved. `object_pos` is the vector the probe uses (the object's frame offset), `sav` the target's previous position; flag 0 turns both by the
 * matrix of the negated object angles (+0x54..+0x58) about object_pos first, and `cur` back at the end. The three vectors go to the scratchpad as halfwords: object_pos to 0xE0.., sav to 0xC8, cur to 0xC0
 * (also kept in a local, the starting point). A pass walks the boxes of the object's list (the table whose address is stored at +0x88, as Contact_probe_floor does) with the working position at 0xC0..:
 * the motion 0xD0..0xD4 is the working position less the previous one; a box that D_8008AA24 accepts hands each of its parts (a part whose halfword +6 has bit 15 set is skipped unless
 * `mode` has it set) to Map_part_collide, which puts its correction in the scratchpad (0x100.. and 0x10C..); a nonzero result ends the pass. After a pass that hit something the corrections
 * move on (0x106..0x10A are added to the working position, the others shift into 0x106.. and 0x112..) and the next pass starts; the 9th returns 0x80000000. `hit` keeps its value across passes
 * and boxes that do not assign it. With no hit the working position is compared with the starting point: 0 when they are equal, else cur is set to the working position two units back
 * towards it on each axis that differs, and the result is 1..6 for the dominant axis (1 2 x, 3 4 z, 5 6 y: positive 1 3 5, the same rule as Map_collide_move) plus 0x100/0x200 (x), 0x400/0x800
 * (z), 0x1000/0x2000 (y). */
#define SPAD16(off) (*(u16 *)MEMMAP_PTR(SCRATCHPAD(off)))
#define SPAD16S(off) (*(s16 *)MEMMAP_PTR(SCRATCHPAD(off)))
#define SPAD8(off) (*(u8 *)MEMMAP_PTR(SCRATCHPAD(off)))
#define ABS(x) ((x) < 0 ? -(x) : (x)) /* written out at each comparison, as the asm has it */

s32 Contact_push_out(u32 obj, s32 *object_pos, s32 *cur, s32 *sav, s32 flag, u32 mode) {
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
        Math_rotate_point_about_pivot(&m, (VECTOR *)sav, (VECTOR *)object_pos);
        Math_rotate_point_about_pivot(&m, (VECTOR *)cur, (VECTOR *)object_pos);
    }
    func_80030150(object_pos, ((StgPosArr *)MEMMAP_PTR(SCRATCHPAD(0xE0)))->values);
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
                            hit = Map_part_collide(box, *(u16 *)q, res);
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
        Math_rotate_point_about_pivot(&m, (VECTOR *)cur, (VECTOR *)object_pos);
    }
    return ret;
}

#undef ABS
#undef SPAD16
#undef SPAD16S
#undef SPAD8
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", Contact_push_out);
#endif

/* Actor_frame_update actions 1 and 2 carry the actor's live pose with the contact.
 * When the angle mask is set, undo the previous turn and apply the current one
 * around the previous origin. Apply the translation delta, then refresh the
 * short position and add the carrier's yaw delta. */
void Contact_carry_actor_pose(u8 *actor, u8 *carrier) {
    /* PS1-layout: actor and carrier are raw records; actor +0x14 (position), +0x1C (fixed-point position), +0x56 (angle); carrier +0x1C, +0x34 (vectors), +0x54..+0x60 (angles) */
    MATRIX rotation;
    VECTOR fixed_position;
    VECTOR current_origin;
    VECTOR previous_origin;
    SVECTOR current_turn;
    SVECTOR inverse_previous_turn;

    if (carrier[1] < 0x80) { /* PS1-layout */
        fixed_position = *(VECTOR *)(actor + 0x1C); /* PS1-layout */
        current_origin = *(VECTOR *)(carrier + 0x1C); /* PS1-layout */
        previous_origin = *(VECTOR *)(carrier + 0x34); /* PS1-layout */
        if (*(u32 *)(carrier + 0x54) & 0x0FFF0FFF) { /* PS1-layout */
            inverse_previous_turn.vx = -*(u16 *)(carrier + 0x5C); /* PS1-layout */
            inverse_previous_turn.vy = -*(u16 *)(carrier + 0x5E); /* PS1-layout */
            inverse_previous_turn.vz = -*(u16 *)(carrier + 0x60); /* PS1-layout */
            RotMatrix(&inverse_previous_turn, &rotation);
            Math_rotate_point_about_pivot(&rotation, &fixed_position, &previous_origin);
            current_turn.vx = *(u16 *)(carrier + 0x54); /* PS1-layout */
            current_turn.vy = *(u16 *)(carrier + 0x56); /* PS1-layout */
            current_turn.vz = *(u16 *)(carrier + 0x58); /* PS1-layout */
            RotMatrixYXZ(&current_turn, &rotation);
            Math_rotate_point_about_pivot(&rotation, &fixed_position, &previous_origin);
        }
        *(s32 *)(actor + 0x1C) = (u32)fixed_position.vx + current_origin.vx - previous_origin.vx; /* PS1-layout */
        *(s32 *)(actor + 0x20) = (u32)fixed_position.vy + current_origin.vy - previous_origin.vy; /* PS1-layout */
        *(s32 *)(actor + 0x24) = (u32)fixed_position.vz + current_origin.vz - previous_origin.vz; /* PS1-layout */
        func_80030150(((StgMotionArr *)actor)->fix.values, ((StgMotionArr *)actor)->pos.values);
        *(u16 *)(actor + 0x56) += *(u16 *)(carrier + 0x56) - *(u16 *)(carrier + 0x5E); /* PS1-layout */
    }
}

/* Carries the actor's saved position and yaw with the contacted object.
 * Actor_frame_update uses the saved pose in action 3. */
void Contact_carry_actor_saved_pose(u8 *actor, u8 *carrier) {
    /* PS1-layout: actor and carrier are raw records; actor +0x428 (fixed-point position), +0x438 (position), +0x442 (angle); carrier +0x1C, +0x34 (vectors), +0x54..+0x60 (angles) */
    MATRIX rotation;
    VECTOR saved_pos;
    VECTOR carrier_pos;
    VECTOR carrier_prev;
    SVECTOR turn;
    SVECTOR inverse_turn;

    if (carrier[1] < 0x80) { /* PS1-layout */
        saved_pos = *(VECTOR *)(actor + 0x428); /* PS1-layout */
        carrier_pos = *(VECTOR *)(carrier + 0x1C); /* PS1-layout */
        carrier_prev = *(VECTOR *)(carrier + 0x34); /* PS1-layout */
        if (*(u32 *)(carrier + 0x54) & 0x0FFF0FFF) { /* PS1-layout */
            inverse_turn.vx = -*(u16 *)(carrier + 0x5C); /* PS1-layout */
            inverse_turn.vy = -*(u16 *)(carrier + 0x5E); /* PS1-layout */
            inverse_turn.vz = -*(u16 *)(carrier + 0x60); /* PS1-layout */
            RotMatrix(&inverse_turn, &rotation);
            Math_rotate_point_about_pivot(&rotation, &saved_pos, &carrier_prev);
            turn.vx = *(u16 *)(carrier + 0x54); /* PS1-layout */
            turn.vy = *(u16 *)(carrier + 0x56); /* PS1-layout */
            turn.vz = *(u16 *)(carrier + 0x58); /* PS1-layout */
            RotMatrixYXZ(&turn, &rotation);
            Math_rotate_point_about_pivot(&rotation, &saved_pos, &carrier_prev);
        }
        *(s32 *)(actor + 0x428) = (u32)saved_pos.vx + carrier_pos.vx - carrier_prev.vx; /* PS1-layout */
        *(s32 *)(actor + 0x42C) = (u32)saved_pos.vy + carrier_pos.vy - carrier_prev.vy; /* PS1-layout */
        *(s32 *)(actor + 0x430) = (u32)saved_pos.vz + carrier_pos.vz - carrier_prev.vz; /* PS1-layout */
        func_80030150(((PlSavedMotionArr *)actor)->savedFix.values, ((PlSavedMotionArr *)actor)->savedPos.values);
        *(u16 *)(actor + 0x442) += *(u16 *)(carrier + 0x56) - *(u16 *)(carrier + 0x5E); /* PS1-layout */
    }
}

/* Carries previous_pos with the object's translation, then with its change of rotation.
 * Reads the PS1 object record; rotation helpers turn current_pos about object_pos.
 * Used by Contact_test_object and Contact_move_target. The target argument is unused. */
void Contact_carry_position(u32 object, u32 target, s32 *object_pos, s32 *object_prev, s32 *current_pos, s32 *previous_pos) {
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
            Math_rotate_point_about_pivot(&rotation, &turned_pos, (VECTOR *)object_pos);
            RotMatrixYXZ(&turn, &rotation);
            Math_rotate_point_about_pivot(&rotation, &turned_pos, (VECTOR *)object_pos);
            carried->vx = (u32)carried->vx + ((u32)turned_pos.vx - (u32)current_pos[0]);
            carried->vy = (u32)carried->vy + ((u32)turned_pos.vy - (u32)current_pos[1]);
            carried->vz = (u32)carried->vz + ((u32)turned_pos.vz - (u32)current_pos[2]);
        }
    }
}

/* Read the object's current and previous four-word positions for a negative index.
 * A nonnegative index reads three part coordinates into the upper halfwords.
 * Add the part's offset from the object's current XYZ to its previous XYZ,
 * using word wraparound as in the original subu and addu. */
void Contact_read_part_positions(u32 object_addr, s32 *current_pos, s32 *previous_pos, s32 part_index) {
    u8 *object = PS1_P(u8, object_addr);
    u8 *part_base;

    if (part_index < 0) {
        *(Words4 *)current_pos = *(Words4 *)(object + 0x1C); /* PS1-layout */
        *(Words4 *)previous_pos = *(Words4 *)(object + 0x34); /* PS1-layout */
        return;
    }
    part_base = object + part_index * 8;
    current_pos[0] = (u32)*(s16 *)(part_base + 0x180) << 16; /* PS1-layout */
    current_pos[1] = (u32)*(s16 *)(part_base + 0x182) << 16; /* PS1-layout */
    current_pos[2] = (u32)*(s16 *)(part_base + 0x184) << 16; /* PS1-layout */
    previous_pos[0] = *(u32 *)(object + 0x34) + ((u32)current_pos[0] - *(u32 *)(object + 0x1C)); /* PS1-layout */
    previous_pos[1] = *(u32 *)(object + 0x38) + ((u32)current_pos[1] - *(u32 *)(object + 0x20)); /* PS1-layout */
    previous_pos[2] = *(u32 *)(object + 0x3C) + ((u32)current_pos[2] - *(u32 *)(object + 0x24)); /* PS1-layout */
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

extern s32 D_80098824[];

/* Starts the message in text slot `slot` (0..4) with the text at PS1 address `text`: unless the low byte of `entry` is 0xFF
 * (the test is `(entry & 0xFF) != 0xFF`, so -1 counts too) the text is a table of u16 offsets and entry's string is the one shown (the table
 * stays at +0x44), else the text itself. The slot's record is reset (flags = 0x80000000, speed 1,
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
        /* M15: sharing the reset after the CD test swaps the slot and mask registers (11 lines). */
        if (Moji_work[4].flags & 0x40000) {
            Cd_enqueue_2(0, 1, 0);
            Moji_work[4].flags = 0;
            Moji_work[4].sC2 = 0xFF;
        } else {
            Moji_work[4].flags = 0;
            Moji_work[4].sC2 = 0xFF;
        }
    }
    record->flags = 1u << 31;
    record->speed = 1;
    record->color = 0;
    record->sC2 = (u8)entry; /* Store the low byte. Dropping the cast changes 10 lines, 476 to 472 B. */
    record->cnt = 0;
    record->x = 0;
    record->y = 0;
    record->wC = 0;
    record->wE = 0;
    record->colorSet = record->color; /* Caching color across its reads changes 8 lines, 476 to 472 B. */
    entry_byte = entry & 0xFF; /* The text-entry index is a byte. Removing the mask changes 24 lines, 476 to 472 B. */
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
    D_80098A58 |= (1u << 31) | PS1_SRAV(0x08000000, slot);
    return 1;
}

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

/* Stop the window addressed by the low byte of window_index. Stop its CD
 * operation if active, reset its flags and 0xC2 state, then clear the
 * window's bit and the shared window flags. */
void Moji_stop_slot(s32 window_index) {
    MojiSlot *window = &Moji_work[(u8)window_index];
    u32 shared_flags;

    if (window->flags & 0x40000) {
        Cd_enqueue_2(0, 1, 0);
    }
    window->sC2 = 0xFF;
    shared_flags = D_80098A58 & 0xBFC1FFFF;
    window->flags = 0;
    D_80098A58 = shared_flags & ~(0x08000000 >> (u8)window_index);
}

extern u16 D_800C0C26[]; /* inside Game_work; [] keeps lui addressing (outside the gp window) */
typedef struct {
    u8 pad0[0x70];
    u32 ot[4]; /* 0x70..0x7C: ordering-table entries 0..3 of the display buffer, one per layer */
} MojiDB;
PS1_LAYOUT(MojiDB, 0x80); /* the view's extent (up to the last entry used), not the size of the display buffer */
#ifdef NON_MATCHING
/* FUNCTIONAL; equivalence test: src/pc/functest/Moji_run_windows.c (m7-lane6big5 brought it to 1,976 of 1,980 bytes, the scheduling around the two clip rectangles apart;
 * docs/hard/hard-m7-lane6.md; m7-bigcodegen2: each link's buffer pointer in a block of its own, 68 -> 44 linked lines, docs/hard/hard-m7-bigcodegen2.md; m7-mojicmd1: cy before color and the second clip rectangle's
 * next-primitive store after rect.x, 72 -> 57 differing lines (by name 43 -> 28), docs/hard/hard-m7-mojicmd1.md). The message windows, once a frame: for each active record, run the text script (a byte below
 * 0x84 is a glyph, the rest index the handler table) up to the next glyph pause, then draw the glyphs of that stretch as SPRTs inside a
 * clip rectangle. */
/* The three handler tables hold code addresses (C1, PS1_FN); the code indexes the first two by the opcode itself, from a base
 * 0x84 entries before the table's first handler. */
extern u32 D_8008A91C[], D_8008AAC4[], D_8008AAE4[];
extern u8 D_8008AE7C[];   /* glyph advance, per opcode */
extern u16 D_80097F30[];  /* clut per colour */
extern RECT D_80097F50[]; /* the clip rectangle, per buffer */
extern s32 D_80098824[];
s32 Cd_is_reading(void);

/* link a primitive into layer `layer` of the current DispBuf's ordering table, the buffer's address read once per link into a pointer
 * of the link's own block (cc1 then reads the primitive's tag before the address, as the original does; a plain block, as
 * `do { } while (0)` gives cc1 a loop and 104 differing lines) */
#define MOJI_LINK_OWN(layer, p) { MojiDB *link_db = PS1_P(MojiDB, D_80098934); addPrim(&link_db->ot[layer], p); }

/* the next free primitive (scratchpad 0x70) and the display buffer's number (scratchpad 0) */
#define MOJI_NEXT (*(u32 *)MEMMAP_PTR(SCRATCHPAD(0x70)))
#define MOJI_BUF (*(u8 *)MEMMAP_PTR(SCRATCHPAD(0)))

void Moji_run_windows(void) {
    MojiSlot *r;
    DR_AREA *area;
    DR_MODE *mode;
    SPRT *spr;
    RECT rect;
    s32 unused[2]; /* Original sibling: Start_buster_bars_sum (same file) leaves sp+0x10..0x27 unused, covering this function's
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
            if (!(r->flags & 0x8000000) && (r->pad.h.hB8 & 0x1000) && (r->flags & 0x40000) && Cd_is_reading()) {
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
                                Sound_queue_command(0x84, 0, 0x64);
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
            r->cy = r->y + r->lineh;
            r->color = r->colorSet;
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
            *next = PS1_A(area + 1);
            rect.y = r->y + (MOJI_BUF << 8);
            rect.w = r->wcells * 12;
            rect.h = r->hcells * 12;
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
INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", Moji_run_windows);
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

/* A MojiCmdFn: requests the sound whose id is the halfword after the command byte (Sound_queue_command, no further arguments); the parse position steps by 3. Returns 1. */
s32 Moji_cmd_8E_sound_request(MojiSlot *slot) {
#ifdef VERSION_PC
    PC_HOOK(sound_request, Moji_read_u16(PS1_P(u8, slot->w6C + 1)) & 0xFFFF);
#else
    ((void (*)())Sound_queue_command)(Moji_read_u16(PS1_P(u8, slot->w6C + 1)) & 0xFFFF, 0, 0); /* an unprototyped call: the original masks the id (andi) where the s16 parameter would sign-extend it */
#endif
    slot->w6C += 3;
    return 1;
}

/* A MojiCmdFn (a wait-for-CD command): the first call sets flag 0x01000000 and enqueues the 4-byte id at the parse position + 1; later calls, once Cd_is_reading
 * reports the drive reading (status bit 0x20: the load has started, not finished), set the delay counter to 5, D_80098A58 |= 0x100000, flags |= 0x40000 and &= ~0x01000000, and step the parse position by 5. Every call
 * sets flag 0x10000000; returns 0. */
void Cd_enqueue_4_id(u32 id);
s32 Moji_cmd_8F_cd_load(MojiSlot *slot) {
    if ((slot->flags & 0x1000000) == 0) {
        slot->flags |= 0x1000000;
        Cd_enqueue_4_id(Moji_read_u32(PS1_P(u8, slot->w6C + 1)));
    } else if (Cd_is_reading()) {
        slot->cnt = 5;
        D_80098A58 |= 0x100000;
        slot->flags = (slot->flags | 0x40000) & 0xFEFFFFFF;
        slot->w6C += 5;
    }
    slot->flags |= 0x10000000;
    return 0;
}

extern u32 D_8008CACC[];

/* Saves the parse return address and calls a script by index.
 * The script index selects a slot-relative offset when the slot has a
 * text base, or a global script address otherwise. */
s32 Moji_cmd_90_call(MojiSlot *slot) {
    u32 target;
    u32 text_base;

    slot->stack2[slot->hC0++] = slot->w6C + 2;
    text_base = slot->w44;
    /* codegen: slot->w6C is read again at each use; a local caching it differs by 15 differing lines (136 -> 116 B) */
    if (text_base != 0) {
        target = text_base + *PS1_P(u16, text_base + PS1_P(u8, slot->w6C)[1] * 2); /* PS1-layout */
    } else {
        target = D_8008CACC[PS1_P(u8, slot->w6C)[1]]; /* PS1-layout */
    }
    slot->w6C = target;
    return 1;
}

/* Draw-side counterpart of Moji_cmd_90_call. Saves the draw return
 * address on the draw stack, then jumps to the same indexed script. */
void Moji_draw_90_call(MojiSlot *slot) {
    u32 target;
    u32 text_base;

    slot->stack[slot->hBE++] = slot->draw + 2;
    text_base = slot->w44;
    /* codegen: slot->draw is read again at each use; a local caching it differs by 15 lines (128 -> 108 B) */
    if (text_base != 0) {
        target = text_base + *PS1_P(u16, text_base + PS1_P(u8, slot->draw)[1] * 2); /* PS1-layout */
    } else {
        target = D_8008CACC[PS1_P(u8, slot->draw)[1]]; /* PS1-layout */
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

extern u32 Moji_sub_93_draw_handlers[]; /* the step-by-n draw handlers (Moji_draw_skip3 ...), indexed by the sub-opcode kept at +0x7C */

/* A MojiDrawFn: calls the handler Moji_sub_93_draw_handlers holds for the sub-opcode Moji_cmd_93_sub kept in +0x7C. */
void Moji_draw_93_sub(MojiSlot *slot) {
    PS1_FN(MojiDrawFn, Moji_sub_93_draw_handlers[slot->endIdx])(slot);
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
            Sound_queue_command(0x81, 1, 0);
        }
    }
    slot->shade += 0x50;
    slot->b73++;
    slot->draw += 3;
}

extern u8 Moji_list_items[];
extern u8 D_8009899C; /* a byte next to D_800988F4 */
extern u8 D_800988F4;

/* MojiCmdFn of opcodes 0x97, 0xE8 and 0xEA (entries of D_8008A91C): the cursor of a choice list (the title's Continue, the card screens), the
 * script bytes being [opcode, list flags, one target byte per entry; the entry count is +0x72]. The first call (flag 0x01000000 not yet set) sets
 * the delay counter (+4) to 5 and picks the cursor +0x71 from the remembered cursors +0x79/+0x7A/+0x7B (list flag bits 0x40/0x20/0x10) or the
 * flags' low six bits, list flag 0x80 setting window flag 0x8000. Every call sets D_80098A58 bit 0x40000 and, while the counter is above 0,
 * counts it down and returns 0. With the counter at 0 the pad edge halfword (+0xBA) decides: the cross bit 0x4000 chooses at once, the triangle
 * bit 0x1000 (with window flag 0x8000) or the start bit 0x8 (with the game state byte D_800C1B10 = 4) chooses the last entry (sound 0x83), a
 * choice otherwise plays sound 0x82; no such press returns 0, as does window flag 0x4000 with the cursor off the last entry and no triangle.
 * A choice puts the cursor (for 0xE8, its byte in Moji_list_items) in D_80098A58's low byte with bit 30; for 0xEA the cursors 1..4 call
 * Buster_sort_parts_by_stat1 through Buster_sort_parts_by_stat4 and return 0. Otherwise it remembers the cursor (in the slots the list flags name), writes 0xED at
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
        Sound_queue_command(0x83, 1, 0);
    } else {
        Sound_queue_command(0x82, 1, 0);
    }
    script = PS1_P(u8, slot->w6C);
    D_80098A58 &= ~0xFF;
    if (script[0] == 0xEA && slot->b71 != 5 && slot->b71 != 0) { /* PS1-layout: the script's opcode byte */
        switch (slot->b71) {
        case 1:
            Buster_sort_parts_by_stat1(script);
            break;
        case 2:
            Buster_sort_parts_by_stat2(script);
            break;
        case 3:
            Buster_sort_parts_by_stat3(script);
            break;
        case 4:
            Buster_sort_parts_by_stat4(script);
            break;
        }
        goto done;
    }
    if (PS1_P(u8, slot->w6C)[0] == 0xE8) {
        D_80098A58 |= Moji_list_items[slot->b71] | 0x40000000;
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
    Sce_flag_clear((u16)Moji_read_u16(PS1_P(u8, slot->w6C + 1)));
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

/* Parser opcode 0x9D starts a timed wait and then scrolls the window by
 * one line group. Advances the script and clears the choice counters when
 * the scroll completes. Yields to the window loop on every call. */
s32 Moji_cmd_9D_scroll_after_delay(MojiSlot *slot) {
    s32 scroll_height;
    s32 ticks_left;

    if (!(slot->flags & 0x01000000)) {
        slot->flags |= 0x01000000;
        slot->cnt = Moji_read_u16(PS1_P(u8, slot->w6C + 1));
        slot->b3B++;
    }
    slot->flags |= 0x10000000;
    scroll_height = (s8)slot->b3B * 12;
    slot->cnt--;
    ticks_left = slot->cnt;
    if (ticks_left < 0) {
        s8 step = slot->b3A; /* codegen: a signed byte; as s32 it is 1 differing line */

        if (ticks_left * step < -scroll_height) {
            slot->b71 = 0;
            slot->b72 = 0;
            slot->b73 = 0;
            slot->b3B = 0;
            slot->lineh += scroll_height;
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
extern u8 Moji_wait_button_prompt[]; /* unsized: its address is an argument */

/* A MojiCmdFn, the "wait for a button" command: on the first entry (flag 0x1000000) the counter (+4) is 10; flag 0x10000000 is set; the counter runs down by 1 a call;
 * when spent, with flag 0x40000 or a button of the mask 0xF000 in the pad word at +0xB8: D_80098A58 gets 0x80000, the flag 0x1000000 is cleared and the parse position steps by 1;
 * otherwise, if the low nibble of D_80098960 is under 8, D_800987D4 is cleared and Debug_text_append gets the window's origin (x and y less 4, 12-pixel cells
 * added) packed as x | (y << 9) and Moji_wait_button_prompt. Returns 0. */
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
                Debug_text_append(((s16)slot->x + slot->wcells * 0xC - 4) | (((s16)slot->y + slot->hcells * 0xC - 4) << 9), Moji_wait_button_prompt);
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
 * The `& 0xFFFF` masks and the `(s16)` cast are needed: each one changes the compiled code (formlint). The script target is reloaded from the request's +8 word. */
/* FAKEMATCH(ps1-split, edited body): R1 position and vector views, and R2 fourth look word residue (2026-11-19). Fixture main_Moji_cmd_A5_aim_camera. */
s32 Moji_cmd_A5_aim_camera(MojiSlot *slot) {
    s32 look[4]; /* Camera_move_start copies four words (Camera_move_start_scene_hold's helper too) */
    StgPos from;
    s32 yaw;
    ReqRec *request = D_800987B0;
    PL_WORK *pl = (PL_WORK *)D_800B51B0;

    if (!(slot->flags & 0x1000000)) {
        slot->flags |= 0x1000000;
        PS1_COPY_BYTES8(from, *PS1_P(StgPos, request->value));
        look[0] = PS1_P(StgPos, request->value)->x;
        /* the (s16) cast and the masks below are kept: dropping one changes the code */
        look[1] = PS1_P(StgPos, request->value)->y + (s16)Moji_read_u16(PS1_P(u8, slot->w6C + 9));
        look[2] = PS1_P(StgPos, request->value)->z;
        PS1_RESIDUE(look[3]); /* the fourth word is stack residue on the PS1; the camera helpers copy it, so it is zero on the host */
        if (D_800C4C48[0] == 0) {
            /* Keep each zero extension: removing one changes the distance, turn, or tilt instructions in this branch. */
            s32 hold_distance = Moji_read_u16(PS1_P(u8, slot->w6C + 3)) & 0xFFFF;
            yaw = Bearing_between_svec(PS1_STGPOS_VECTOR_ARG(from), PS1_STGPOS_VECTOR_ARG(pl->pos)) + (Moji_read_u16(PS1_P(u8, slot->w6C + 5)) & 0xFFFF);
            Camera_move_start_scene_hold(look, hold_distance, yaw, D_800A396C[0] + (Moji_read_u16(PS1_P(u8, slot->w6C + 7)) & 0xFFFF));
        } else {
            /* The scene-move branch also needs each mask for the original code generation. */
            s32 move_distance = Moji_read_u16(PS1_P(u8, slot->w6C + 3)) & 0xFFFF;
            yaw = Bearing_between_svec(PS1_STGPOS_VECTOR_ARG(from), PS1_STGPOS_VECTOR_ARG(pl->pos)) + (Moji_read_u16(PS1_P(u8, slot->w6C + 5)) & 0xFFFF);
            /* Keep the tilt mask here. Removing it shortens the function by one instruction. */
            Camera_move_start(look, move_distance, yaw, D_800A396C[0] + (Moji_read_u16(PS1_P(u8, slot->w6C + 7)) & 0xFFFF));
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
 * next halfword names, sign-extended (a negative one stops all four: Screen_fx_stop). With a zero one it starts the effect: the slot (unsigned) and the mode word go to Screen_fx_start. The parse
 * position steps by 9. Returns 1. */
s32 Moji_cmd_A7_screen_fx(MojiSlot *slot) {
    s32 slot_no;

    if ((u16)Moji_read_u16(PS1_P(u8, slot->w6C + 1))) { /* codegen: the (u16) cast is needed: without it 2 differing lines, 156 -> 152 B (formlint) */
        Screen_fx_stop((s16)Moji_read_u16(PS1_P(u8, slot->w6C + 3))); /* codegen: the (s16) cast is needed: without it 3 differing lines, 156 -> 152 B (formlint) */
    } else {
        slot_no = (u16)Moji_read_u16(PS1_P(u8, slot->w6C + 3)); /* codegen: the (u16) cast is needed: without it 1 differing line (formlint) */
        Screen_fx_start(slot_no, Moji_read_u32(PS1_P(u8, slot->w6C + 5)));
    }
    slot->w6C = slot->w6C + 9;
    return 1;
}

/* While flag 0x04000000 is set, runs the indexed draw handler and
 * leaves the parse position here. Otherwise advances past the command. */
s32 Moji_cmd_A8_wait_on_draw_handler(MojiSlot *slot) {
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
                        Sound_queue_command(0x82, 1, 0);
                    }
                    *PS1_P(u8, D_8008D0D4[PS1_P(u8, slot->draw)[3]]) = 0;
                }
            } else if (edge & 0x20) {
                slot->hBC = 0;
                if (slot->b71 != (s8)slot->b72 - 1) {
                    if (*PS1_P(u8, D_8008D0D4[PS1_P(u8, slot->draw)[3]]) == 0) {
                        Sound_queue_command(0x82, 1, 0);
                    }
                    *PS1_P(u8, D_8008D0D4[PS1_P(u8, slot->draw)[3]]) = 1;
                }
            } else if (edge & 0x4000) {
                var = PS1_P(u8, D_8008D0D4[PS1_P(u8, slot->draw)[3]]);
                *var ^= 1;
                if (slot->b71 != (s8)slot->b72 - 1) {
                    Sound_queue_command(0x82, 1, 0);
                    slot->pad.h.hBA &= 0xBFFF;
                }
            }
        }
        text = slot->w44;
        code = 0xFF;
        if (text != 0) {
            u8 *d = PS1_P(u8, slot->draw);

            code = d[*PS1_P(u8, D_8008D0D4[d[3]]) + 5];
            /* PS1-layout: draw (the slot's draw record: +3 the variable, +4 the window, +5 the entries) */
            func_8005382C(d[4], text, code);
        } else {
            u8 *d = PS1_P(u8, slot->draw);

            text = D_8008CACC[d[*PS1_P(u8, D_8008D0D4[d[3]]) + 5]];
            /* PS1-layout: draw (the slot's draw record: +3 the variable, +4 the window, +5 the entries) */
            func_8005382C(d[4], text, code);
        }
        PS1_P(u8, slot->draw)[7] = 0x60;
        slot->w74 = slot->draw + 7;
        /* codegen: no behaviour change; the original's redundant byte load/store
           of shade must stay (without it the function is 976 B, not 980 B) */
        slot->shade += 0;
        slot->flags |= 0x800000;
        if (old != slot->b71) {
            Sound_queue_command(0x81, 1, 0);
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

s32 Weapon_charge_selected_special(s32 arg);

/* Moji parser opcode 0xB3 charges the selected special weapon.
 * Holds the cursor on the opcode while charging, then advances one byte. */
s32 Moji_cmd_B3_wait_weapon_charge(MojiSlot *slot) {
    if (Weapon_charge_selected_special(1) != 0) {
        slot->w6C = slot->w6C + 1;
        return 1;
    }
    return 0;
}

s32 Hud_check_life_gauge_release(s32 release);

/* Moji opcode B4 requests release of the life gauge's close inhibit.
 * The parser stays at B4 while the request clears the inhibit and
 * selects the closing state. Once the inhibit is clear it advances one byte. */
s32 Moji_cmd_B4_release_gauge(MojiSlot *slot) {
    if (Hud_check_life_gauge_release(1) != 0) {
        slot->w6C = slot->w6C + 1;
        return 1;
    }
    return 0;
}

/* Moji opcode 0xB5 selects one of four script bytes using the low bytes
 * of the charge menu and full-charge predicates. A selection of 0xFF skips
 * the opcode, otherwise it jumps to a text entry and resets its colours. */
s32 Moji_cmd_B5_jump_2cond(MojiSlot *slot) {
    s32 first = Hud_check_life_gauge_release(0);
    s32 second = Weapon_charge_selected_special(0);
    u8 entry; /* Keep the byte width (19 differing lines, 296 to 292 B if widened). */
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

extern u8 D_800987F8, D_80098850, Moji_call_index;

/* Records the hovered list entry for the draw opcode 0xB6. A mode flag
 * adds 0x20 to the result. With slot flag 0x2000, opens the corresponding
 * message in the requested slot. Advances the draw cursor by three bytes. */
void Moji_draw_B6_select_list_entry(MojiSlot *slot) {
    u32 text;

    if (D_80098850 == 0) {
        Moji_call_index = Moji_list_items[D_8009899C + slot->b71];
    } else {
        Moji_call_index = Moji_list_items[D_8009899C + slot->b71] + 0x20;
    }
    if (slot->flags & 0x2000) {
        text = slot->w44;
        if (text != 0) {
            func_8005382C(PS1_P(u8, slot->draw)[1], text, (PS1_P(u8, slot->draw)[2] + Moji_list_items[D_8009899C + slot->b71]) & 0xFF);
        } else {
            func_8005382C(PS1_P(u8, slot->draw)[1], D_8008CACC[PS1_P(u8, slot->draw)[2] + Moji_list_items[D_8009899C + slot->b71]], 0xFF);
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
 * index (the byte at +2) plus the answer Moji_list_items[b71 + D_8009899C]: when the slot's message data word (+0x44) is set, that data with the sum as the entry (a byte); else the text D_8008CACC[the sum, the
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
        entry = entry + Moji_list_items[slot->b71 + D_8009899C];
        entry = entry & 0xFF; /* the entry is a byte: without the mask 3 differing lines, 184 -> 180 B */
        func_8005382C(num, text, entry);
    } else {
        /* one call per branch (cc1 merges the two): with one shared call the 0xFF load is scheduled ahead of the table load */
        cmd = PS1_P(u8, slot->draw);
        num = cmd[1];
        func_8005382C(num, D_8008CACC[cmd[2] + ((s8 *)Moji_list_items)[slot->b71 + D_8009899C]], 0xFF); /* PS1-layout */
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

/* Reads the next answer in the scrolling list, using the scroll offset and
 * the current row index. Saves the previous answer in command byte 5,
 * resets the repeat counter and advances the row and parse position. */
s32 Moji_cmd_B7_read_scroll_choice(MojiSlot *slot) {
    u8 *script = PS1_P(u8, slot->w6C);

    script[5] = D_800987F8; /* PS1-layout: the command's parameter bytes (+1..+5) */
    if (D_80098850 == 0) {
        Moji_call_index = Moji_list_items[D_8009899C + (s8)slot->b72]; /* codegen: slot->b72 is read again below; caching it in a local gives 15 differing lines, 168 -> 160 B */
    } else {
        Moji_call_index = Moji_list_items[D_8009899C + (s8)slot->b72] + 0x20;
    }
    slot->flags |= 0x402000;
    slot->hBC = 0;
    slot->b72++;
    slot->w6C += 3;
    return 1;
}

extern s32 Moji_list_count;
extern u8 Moji_scroll_choice_window;
extern u8 Moji_scroll_choice_entry[]; /* lui addressing */

/* Moji draw command 0xB7: the scrolling choice cursor of a menu script, the sibling of Moji_draw_96_choice_cursor (the pad edge halfword +0xBA and the held word +0xB8 with the repeat counter +0xBC move the
 * cursor byte +0x71 by the targets in the script bytes at the draw position), for lists longer than the window: when Moji_list_count is 6 or more, a move of the up / down bits that leaves the cursor
 * where it was steps the offset D_8009899C down / up (cue 0x81) within Moji_list_count - 5, and the arrows are kept up to date with Screen_fx_stop and Screen_fx_start (0x20003 / 0x20004). The triangle
 * bit 0x1000 (cue 0x83, clears +0xB8 and +0xBA) chooses at once and then starts the text of the entry with func_8005382C (the window Moji_scroll_choice_window, the text at the slot's +0x44 with the entry
 * Moji_scroll_choice_entry, else the D_8008CACC entry and 0xFF). Also sets Moji_call_index = Moji_list_items[D_8009899C + the index +0x73] (plus 0x20 with D_80098850), the script byte +5 and the draw byte +3
 * (0xED, then 0x60), and steps the draw position by 3. Form notes: `previous_cursor = (s8)cursor` (`previous_cursor = cursor` folds the cursor compares onto the unextended register: 20 differing lines); the tail's
 * goto is the shape of the two arrow tests. */
void Moji_draw_B7_scroll_choice_cursor(MojiSlot *slot) {
    s16 previous_cursor;
    s32 cursor;
    u32 held_buttons;
    u32 pressed_buttons;
    s32 choice_confirmed;
    s32 max_scroll;

    PS1_P(u8, slot->draw)[3] = 0xED;
    cursor = slot->b71;
    choice_confirmed = 0;
    slot->shade = 0;
    if (cursor == (s8)slot->b73) {
        if ((slot->flags & 0xC00000) == 0) {
            previous_cursor = (s8)cursor; /* the cast: without it 20 differing lines (the cursor compares fold onto the unextended register) */
            pressed_buttons = slot->pad.h.hBA;
            if (!(pressed_buttons & 0x4000)) {
                if (pressed_buttons & 0x1000) {
                    choice_confirmed = 1;
                    slot->pad.h.hB8 = 0;
                    slot->pad.h.hBA = 0;
                    Sound_queue_command(0x83, 1, 0);
                } else if (pressed_buttons & 0x10) {
                    slot->b71 = PS1_P(u8, slot->draw)[2] >> 4;
                    slot->hBC = 0;
                    if ((u32)Moji_list_count >= 6 && previous_cursor == slot->b71 && D_8009899C != 0) {
                        Sound_queue_command(0x81, 1, 0);
                        D_8009899C--;
                    }
                } else {
                    held_buttons = slot->pad.w;
                    if ((held_buttons & 0x100010) == 0x10) {
                        if (slot->hBC >= 13) {
                            slot->b71 = PS1_P(u8, slot->draw)[2] >> 4;
                            slot->hBC = 12;
                            if ((u32)Moji_list_count >= 6 && previous_cursor == slot->b71 && D_8009899C != 0) {
                                Sound_queue_command(0x81, 1, 0);
                                D_8009899C--;
                            }
                        } else {
                            slot->hBC++;
                        }
                    } else if (pressed_buttons & 0x40) {
                        slot->b71 = PS1_P(u8, slot->draw)[2] & 0xF;
                        slot->hBC = 0;
                        if ((u32)Moji_list_count >= 6 && previous_cursor == slot->b71 && D_8009899C < (u32)(Moji_list_count - 5)) {
                            Sound_queue_command(0x81, 1, 0);
                            D_8009899C++;
                        }
                    } else if ((held_buttons & 0x400040) == 0x40) {
                        if (slot->hBC >= 13) {
                            slot->b71 = PS1_P(u8, slot->draw)[2] & 0xF;
                            slot->hBC = 12;
                            if ((u32)Moji_list_count >= 6 && previous_cursor == slot->b71 && D_8009899C < (u32)(Moji_list_count - 5)) {
                                Sound_queue_command(0x81, 1, 0);
                                D_8009899C++;
                            }
                        } else {
                            slot->hBC++;
                        }
                    } else if (pressed_buttons & 0x80) {
                        slot->b71 = PS1_P(u8, slot->draw)[1] >> 4;
                        slot->hBC = 0;
                    } else if ((held_buttons & 0x800080) == 0x80) {
                        if (slot->hBC >= 13) {
                            slot->b71 = PS1_P(u8, slot->draw)[1] >> 4;
                            slot->hBC = 12;
                        } else {
                            slot->hBC++;
                        }
                    } else if (pressed_buttons & 0x20) {
                        slot->b71 = PS1_P(u8, slot->draw)[1] & 0xF;
                        slot->hBC = 0;
                    } else if ((held_buttons & 0x200020) == 0x20) {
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
            if (previous_cursor != slot->b71) {
                Sound_queue_command(0x81, 1, 0);
            }
            if ((u32)Moji_list_count >= 6) {
                Screen_fx_stop(0);
                Screen_fx_stop(1);
                if (choice_confirmed == 0) {
                    if (D_8009899C != 0) {
                        max_scroll = Moji_list_count - 5;
                        if (max_scroll != D_8009899C) {
                            Screen_fx_start(0, 0x20003);
                            Screen_fx_start(1, 0x20004);
                        } else if (max_scroll != 0) {
                            Screen_fx_start(0, 0x20003);
                        } else {
                            goto none_left;
                        }
                    } else {
none_left:
                        if (Moji_list_count - 5 != D_8009899C) {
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
        Moji_call_index = Moji_list_items[D_8009899C + (s8)slot->b73];
    } else {
        Moji_call_index = Moji_list_items[D_8009899C + (s8)slot->b73] + 0x20;
    }
    PS1_P(u8, slot->draw)[5] = D_800987F8;
    slot->shade += 0x50;
    slot->b73++;
    slot->draw += 3;
    if (choice_confirmed != 0) {
        if (slot->w44 != 0) {
            func_8005382C(Moji_scroll_choice_window, slot->w44, Moji_scroll_choice_entry[0]);
        } else {
            func_8005382C(Moji_scroll_choice_window, D_8008CACC[Moji_scroll_choice_entry[0]], 0xFF);
        }
    }
}

extern u8 Sce_flag[];
extern u16 D_80097F64[]; /* per list (D_80098850): the scene flag of the list's first "seen" bit; its "known" bits start 0x80 flags below */
extern u8 D_80097F68[];  /* per list: the number of entries */
extern u16 Moji_price_table[]; /* per index: a price */

/* A MojiCmdFn (opcodes 0xB8, 0xBE): lists the entries of list D_80098850 into Moji_list_items (count Moji_list_count) by their scene-flag
 * "seen"/"known" bits (both set when flag 0x2EE is set, else seen and not known), plus list 1's extra entries; then steps the parse
 * position by the count as Moji_cmd_B5_jump_2cond does. Returns 1.
 * FUNCTIONAL: test src/pc/functest/Moji_cmd_B8_answer_list_build.c (m7-mojicmd1: 71 -> 58 differing lines, by name 64 -> 49, docs/hard/hard-m7-mojicmd1.md). */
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

    Moji_list_count = 0;
    D_8009899C = D_800988F4;
    seen = PS1_A(Sce_flag) + (first >> 3);
    known = PS1_A(Sce_flag) + ((s32)(first - 0x80) >> 3);
    h = (s16)D_800B5260[0];
    if (h >= 0xA0) {
        Moji_price_table[0x23] = Moji_price_table[0x84];
    } else {
        /* PS1-layout: a gauge maximum far below 0xA0 indexes below the table (h = -32768: entry -1925) */
        Moji_price_table[0x23] = *PS1_P(u16, PS1_A(Moji_price_table) + (u32)(0x85 - (0xA0 - h) / 16) * 2);
    }
    c = D_800C1B8D[0];
    if (c >= 0x12) {
        Moji_price_table[0x25] = Moji_price_table[0x93];
    } else {
        Moji_price_table[0x25] = Moji_price_table[0x82 + c];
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
            if (D_80098850 >= 1 && D_80098850 <= 1) { /* == 1, written so that cc1 does not keep the 1 in a register for the loop */
                Moji_list_items[Moji_list_count] = i;
                old = Moji_list_count;
                Moji_list_count = old + 1;
                if (i < 0x20 || (u32)(i - 0x24) < 0x14 || (u32)(i - 0x4C) < 5) {
                    Moji_list_count = old;
                }
                continue;
            }
        }
        Moji_list_items[Moji_list_count] = i;
        Moji_list_count++;
    }
    cnt = Moji_list_count;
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

/* Parser opcode 0xB9 requests text when the window's answer equals the
 * command's choice byte. Takes the destination and message index from the
 * last two bytes. Advances the parser by four bytes. */
s32 Moji_cmd_B9_request_text_if_choice(MojiSlot *slot) {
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

/* Parser opcode 0xBB requests text when a selected game byte equals
 * the command's value byte. Takes the destination and message index from
 * the last two bytes. Advances the parser by five bytes. */
s32 Moji_cmd_BB_request_text_if_var(MojiSlot *slot) {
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

extern u8 Moji_price_item, D_80098B6C; /* in the $gp window */

/* Parser opcode 0xBC selects a shop price from the current list entry
 * and the script operand. If scene flag 0x2EE is clear, tries to pay
 * the price. Records success for the script and consumes two bytes. */
s32 Moji_cmd_BC_try_pay_list_price(MojiSlot *slot) {
    Moji_price_item = Moji_list_items[D_8009899C + slot->b71] + PS1_P(u8, slot->w6C)[1];
    if (Sce_flag_test(0x2EE) == 0 && Game_zenny_cannot_pay(-Moji_price_table[Moji_price_item]) != 0) {
        D_80098B6C = 1;
    } else {
        D_80098B6C = 0;
    }
    slot->w6C += 2;
    return 1;
}

/* Moji command 0xBD applies the shop price for the item Moji_price_item: with the flag 0x2EE the price is paid back a quarter (Zenny added) and sound and Buster_levels_rebuild follow; otherwise the price is taken and the item takes
 * effect: 0x23 raises the life gauge maximum by 0x10 and charges it, 0x24 sets the counts D_800C1B8C/8D to 3, 0x25 raises both by one; then sound 0x500 | item. Steps the parse position. Returns 1. */
s32 Moji_cmd_BD_apply_shop_price(MojiSlot *slot) {
    s32 life_max;
    s32 new_count;

    if (Sce_flag_test(0x2EE) != 0) {
        Game_zenny_add(Moji_price_table[Moji_price_item] >> 2, 0, 0);
        Sce_flag_clear(Moji_price_item | 0x500);
        Buster_levels_rebuild();
    } else {
        Game_zenny_add(-Moji_price_table[Moji_price_item], 0, 0);
        if (Moji_price_item == 0x23) {
            life_max = PS1_RAM_REF(u16, D_800B5260[0]) + 0x10;
            (PS1_P(PL_WORK, PS1_A(D_800B51B0)))->fB0 = life_max; /* codegen: the store through the record is an absolute address as in the original; PS1_RAM_REF(u16, D_800B5260[0]) here keeps the array's address in a register (5 differing lines) */
            PS1_RAM_REF(s16, D_800B521E[0]) = life_max;
            Player_life_charge(1);
        } else if (Moji_price_item == 0x24) {
            D_800C1B8C[0] = 3;
            D_800C1B8D[0] = 3;
        } else if (Moji_price_item == 0x25) {
            new_count = D_800C1B8D[0] + 1;
            D_800C1B8D[0] = new_count;
            D_800C1B8C[0] = new_count;
        }
        func_8001DA8C(Moji_price_item | 0x500);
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

/* Draw opcodes 0xBF and 0xD5 share this handler. The 0xD5 byte
 * supplies a payload length at +1. Advance past that payload and its
 * two-byte header, or past the fixed three-byte 0xBF element. */
void Moji_draw_skip_element(MojiSlot *slot) {
    u8 *element = PS1_P(u8, slot->draw);
    u8 *next;

    if (element[0] == 0xD5) { /* PS1-layout: the element's tag byte +0 */
        next = element + (element[1] + 2); /* PS1-layout: its length byte +1 */
    } else {
        next = element + 3; /* PS1-layout: the fixed size */
    }
    slot->draw = PS1_A(next);
}

extern u16 Moji_price_table_2[]; /* the second price table (D_80098850 set) */

/* Draw opcode 0xC0 writes the price of the answer Moji_list_items[D_8009899C + the signed index b73 - 1] into the number field at the draw position + 1, from the table Moji_price_table (Moji_price_table_2 when D_80098850 is
 * set); with the flag 0x2EE the price is a quarter. Steps the draw position. The index may reach D_800BE2F7, the byte before the answer list, hence the signed byte. */
void Moji_draw_C0_write_price(MojiSlot *slot) {
    if (Sce_flag_test(0x2EE) != 0) {
        if (D_80098850 == 0) {
            Moji_write_number(0, Moji_price_table[Moji_list_items[D_8009899C + (s8)slot->b73 - 1]] >> 2, slot->draw + 1);
        } else {
            Moji_write_number(0, Moji_price_table_2[Moji_list_items[D_8009899C + (s8)slot->b73 - 1]] >> 2, slot->draw + 1);
        }
    } else if (D_80098850 == 0) {
        Moji_write_number(0, Moji_price_table[Moji_list_items[D_8009899C + (s8)slot->b73 - 1]], slot->draw + 1);
    } else {
        Moji_write_number(0, Moji_price_table_2[Moji_list_items[D_8009899C + (s8)slot->b73 - 1]], slot->draw + 1);
    }
    slot->draw++;
}

extern s32 Moji_call_texts[]; /* per Moji_call_index: the PS1 address of a text */

/* Moji command 0xC1 is the parse-side twin of Moji_draw_C1_call: pushes the parse position + 1 on the slot's second stack (index hC0) and jumps the parse position to the entry of Moji_call_texts that
 * Moji_call_index selects. Returns 1. */
s32 Moji_cmd_C1_call(MojiSlot *slot) {
    slot->stack2[slot->hC0++] = slot->w6C + 1;
    slot->w6C = Moji_call_texts[Moji_call_index];
    return 1;
}

/* Pushes the draw position + 1 on the slot's stack (index hBE) and jumps the draw position to the entry of the table Moji_call_texts that Moji_call_index selects. */
void Moji_draw_C1_call(MojiSlot *slot) {
    slot->stack[slot->hBE++] = slot->draw + 1;
    slot->draw = Moji_call_texts[Moji_call_index];
}

/* Parser opcode 0xC2 selects one of two message indices according to
 * whether the two counts match. An index of 0xFF skips the branch. A jump
 * replaces the parser and text start positions and clears text colour. */
s32 Moji_cmd_C2_branch_on_counts(MojiSlot *slot) {
    u32 target;
    u32 text;
    u8 entry; /* codegen: a u8 (as a u32 the function is 176 B, 16 differing lines) */

    if (D_800C1B8D[0] == D_800C1B8C[0]) {
        entry = PS1_P(u8, slot->w6C)[1]; /* codegen: w6C is read again at each use (cached in a local: 168 B, 11 differing lines) */
    } else {
        entry = PS1_P(u8, slot->w6C)[2]; /* codegen: likewise */
    }
    if (entry == 0xFF) {
        slot->w6C += 3;
    } else {
        text = slot->w44;
        slot->sC2 = entry;
        if (text != 0) {
            target = text + *PS1_P(u16, text + entry * 2);
        } else {
            target = D_8008CACC[entry];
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

/* Moji command 0xC3 chooses a text entry [cmd, a, b, c] on two tests of Game_zenny_cannot_pay (the Zenny check): with the count difference D_800C1B8D - D_800C1B8C (times 10, negated) passing (result 0) the entry is
 * a; else c when the fade level D_800C1B70 is at least 0x80 and Game_zenny_cannot_pay(-1) passes, else b. Entry 0xFF skips the command (4 bytes); any other entry is stored in the halfword +0xC2 and the
 * parse position jumps to that message text (the slot's table +0x44 or D_8008CACC), resetting the colours. Returns 1. */
s32 Moji_cmd_C3_branch_on_funds(MojiSlot *slot) {
    u8 entry; /* codegen: as a u32 or s32 local the byte mask goes (20 differing lines, 296 -> 288 B) */
    s32 text_base, text_pos;

    if (Game_zenny_cannot_pay(-((D_800C1B8D[0] - D_800C1B8C[0]) * 10)) == 0) {
        entry = PS1_P(u8, slot->w6C)[1]; /* PS1-layout: the command's parameter bytes (+1..+3) */
    } else if ((s16)D_800C1B70[0] >= 0x80 && Game_zenny_cannot_pay(-1) == 0) {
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

/* Parser opcode 0xC4 charges the Zenny fee and saves the updated count.
 * Operand zero charges ten times the count difference. Other operands use
 * the separately computed fee from D_800C1B2C. Steps by two script bytes. */
s32 Moji_cmd_C4_charge_count_fee(MojiSlot *slot) {
    u32 updated_count;

    if (PS1_P(u8, slot->w6C)[1] == 0) {
        Game_zenny_add(-((D_800C1B8D[0] - D_800C1B8C[0]) * 10), 0, 0);
        updated_count = D_800C1B8D[0];
    } else {
        Game_zenny_add(-D_800C1B2C[0], 0, 0);
        updated_count = D_800C1B8D[0];
    }
    D_800C1B8C[0] = updated_count;
    slot->w6C += 2;
    return 1;
}

/* Draw opcode 0xC5 writes the number of Zenny charged for the count
 * difference. Advances past the opcode to the number field. */
void Moji_draw_C5_write_count_fee(MojiSlot *slot) {
    Moji_write_number(1, (D_800C1B8D[0] - D_800C1B8C[0]) * 10, ++slot->draw); /* codegen: the step and the argument in one expression; a statement before the call loads the position first (12 lines, 80 B) */
}

/* Pushes the next message selector onto the slot stack and sets its flag.
 * Reloads the selected table entry after the flag helper returns. */
#ifdef NON_MATCHING
/* FUNCTIONAL: saves the parse position and switches to the script selected by
 * Moji_call_index after setting its scene flag. Test: src/pc/functest/Moji_cmd_call_selected.c. */
s32 Moji_cmd_call_selected(MojiSlot *slot) {
    u16 depth = slot->hC0++;
    /* PS1-layout: the unchecked depth addresses words from +0x4C, including beyond stack2. */
    *PS1_P(s32, PS1_A(slot) + 0x4C + (u32)depth * 4) = (s32)((u32)slot->w6C + 1);
    func_8001DA8C(Moji_call_index | 0x500);
    slot->w6C = Moji_call_texts[Moji_call_index];
    return 1;
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", Moji_cmd_call_selected);
#endif

/* Pushes the draw position + 1 on the slot's stack (index hBE) and jumps the draw position to the entry of the table Moji_call_texts that Moji_call_index selects. */
void Moji_draw_C7_call(MojiSlot *slot) {
    slot->stack[slot->hBE++] = slot->draw + 1;
    slot->draw = Moji_call_texts[Moji_call_index];
}

/* A MojiCmdFn, the call by index: [cmd, n]. Pushes the parse position + 2 on the slot's second stack (index hC0) and jumps the parse position to the entry n of the table Moji_call_texts.
 * Returns 1. */
s32 Moji_cmd_D0_call(MojiSlot *slot) {
    slot->stack2[slot->hC0++] = slot->w6C + 2;
    slot->w6C = Moji_call_texts[PS1_P(u8, slot->w6C)[1]];
    return 1;
}

/* A MojiDrawFn, the draw-side twin of Moji_cmd_D0_call: pushes the draw position + 2 on the slot's stack (index hBE) and jumps the draw position to the entry n of the table
 * Moji_call_texts, n being the byte after the command. */
void Moji_draw_D0_call(MojiSlot *slot) {
    slot->stack[slot->hBE++] = slot->draw + 2;
    slot->draw = Moji_call_texts[PS1_P(u8, slot->draw)[1]];
}

extern s32 D_80098AF4;

/* A MojiCmdFn (the command table D_8008A91C holds it at the opcode 0xC8: (0x8008AC3C - 0x8008A91C) / 4): adds the word D_80098AF4 (the price the SUPPORT screen's weapon steps hand to Moji_set_price) to the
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
 * Moji_draw_BA_copy_game_word, and this one fills it with the word D_80098AF4 (the price the SUPPORT screen's weapon steps hand to Moji_set_price) in mode 1 (the glyph of 0 follows the six digits: the word 340 shows as 3400, the Zenny count being in tens). The draw position steps by 1
 * (past the opcode) first; no result. */
void Moji_draw_price_number(MojiSlot *slot) {
    slot->draw++;
    Moji_write_number(1, D_80098AF4, slot->draw);
}

extern u8 Moji_flag_count_jump_bits[];

/* A MojiCmdFn (opcode 0xCA, index 0x46 of the command table): the jump by the number of set flags of the byte Moji_flag_count_jump_bits (the scene flags 0x318..0x31F, bit 0x80 first: the SUPPORT screen's Support Car
 * destinations). It writes the numbers of the set flags into the list Moji_list_items followed by 8 (the list of the cursor menu, whose answer Moji_list_items[b71] the menu command reads), then takes the entry byte at
 * the parse position + the count (index 0 is the opcode itself when no flag is set; the command is 9 bytes long): 0xFF steps past the 9 bytes, else the entry-th text (through the text start +0x44 or the
 * table D_8008CACC, as Moji_cmd_B5_jump_2cond does) becomes the new text start and parse position, the colour and its set and the byte at +0x72 are cleared and the entry is kept in +0xC2. Returns 1.
 * Name source: behaviour (docs/naming.md, m7-card-t9u). */
s32 Moji_cmd_CA_flag_count_jump(MojiSlot *slot) {
    u8 *flags = Moji_flag_count_jump_bits;
    u32 count = 0;
    u32 i = 0;
    s32 mask = 0x80;
    u8 *list = Moji_list_items;
    u8 *pos;
    u8 entry;
    s32 text_base, text_pos;

    for (; i < 8; i++) {
        if (*flags & (mask >> i)) {
            *list++ = i;
            count++;
        }
    }
    Moji_list_items[count] = 8;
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

extern u32 Moji_answer_call_texts[]; /* per answer: the PS1 address of a text */

/* A MojiCmdFn, the call by the cursor menu's answer: [cmd, n]. Like Moji_cmd_D0_call it pushes the parse position + 2 on the slot's second stack (index hC0), but the entry of the table Moji_answer_call_texts it
 * jumps to is the one the answer Moji_list_items[n] (a number of the list of the cursor menu) picks. Returns 1. */
s32 Moji_cmd_C9_call_by_answer(MojiSlot *slot) {
    slot->stack2[slot->hC0++] = slot->w6C + 2;
    slot->w6C = Moji_answer_call_texts[Moji_list_items[PS1_P(u8, slot->w6C)[1]]];
    return 1;
}

/* A MojiDrawFn, the draw-side twin of Moji_cmd_C9_call_by_answer: pushes the draw position + 2 on the slot's stack (index hBE) and jumps the draw position to the entry of the table Moji_answer_call_texts
 * that the answer Moji_list_items[n] picks, n being the byte after the command. */
void Moji_draw_C9_call_by_answer(MojiSlot *slot) {
    slot->stack[slot->hBE++] = slot->draw + 2;
    slot->draw = Moji_answer_call_texts[Moji_list_items[PS1_P(u8, slot->draw)[1]]];
}

/* A MojiCmdFn (opcode 0xCB, index 0x47 of the command table, the entry after Moji_cmd_CA_flag_count_jump; a one-byte command): turns the choice number in the low byte of the window flags
 * D_80098A58 (the answer of the cursor menu) into the number the list Moji_list_items holds at that index (the list Moji_cmd_CA_flag_count_jump builds from the set flags), keeping the upper bits, and
 * steps the parse position over the opcode. Returns 1. Name source: behaviour + table position (docs/naming.md, m7-decomp62). */
s32 Moji_cmd_CB_answer_via_list(MojiSlot *slot) {
    s32 flags = D_80098A58;
    s32 high = flags & ~0xFF;
    s32 mapped;

    D_80098A58 = high;
    mapped = Moji_list_items[flags & 0xFF];
    slot->w6C = slot->w6C + 1;
    D_80098A58 = high | mapped;
    return 1;
}

extern u8 D_800989D4;

/* The 16-byte records of D_800C1B94 (Rec16, rec16.h) with their halfwords from +4 as an array: the view Moji_cmd_CC_copy_name_glyphs reads them through. */
typedef struct {
    u32 a;
    u16 h[6];
} Rec16Halves;
PS1_LAYOUT(Rec16Halves, 0x10);

/* Moji opcode CC copies the low bytes of three stored name glyphs into
 * the stream immediately after the opcode. The parse cursor moves one byte
 * so subsequent steps can read the copied glyphs. */
s32 Moji_cmd_CC_copy_name_glyphs(MojiSlot *slot) {
    Rec16Halves *name_rows;
    u32 glyph_index;

    for (glyph_index = 0; glyph_index < 3; glyph_index++) {
        name_rows = (Rec16Halves *)D_800C1B94; /* codegen: the base pointer is set inside the loop (found by the permuter); without it the +4 folds into the symbol (3 differing lines) */
        PS1_P(u8, slot->w6C)[glyph_index + 1] = name_rows[D_800989D4].h[glyph_index];
    }
    slot->w6C += 1;
    return 1;
}

extern s32 Moji_timer_value;
extern s32 Moji_number_value[]; /* extent unknown; incomplete array preserves absolute addressing */
/* Keep each glyph byte separate for the kind 4 copy absolute loads. */
extern u8 Moji_clear_time_hours_tens[], Moji_clear_time_hours_ones[], Moji_clear_time_first_separator[];
extern u8 Moji_clear_time_minutes_tens[], Moji_clear_time_minutes_ones[], Moji_clear_time_second_separator[];
extern u8 Moji_clear_time_seconds_tens[], Moji_clear_time_seconds_ones[];
void Timer_write_glyphs(u32 value, u8 *out);
void Moji_write_two_digits(u32 value, u8 *out);

/* Replaces opcode CD's numeric template with glyphs in the draw stream.
 * Kinds 0 and 1 format a timer, 2 and 3 use the other numeric format with
 * five filler bytes, and 4 copies the cached clock glyphs. */
void Moji_draw_CD_write_number_glyphs(MojiSlot *slot) {
    u8 *command = PS1_P(u8, slot->draw);
    /* PS1-layout: the command bytes: +1 the number_kind, +2 the record index */
    s32 number_kind = command[1];
    u32 value;

    if (number_kind == 0) {
        /* PS1-layout: the template starts at +3 */
        Timer_write_glyphs(Moji_timer_value, command + 3);
    } else if (number_kind == 1) {
        /* PS1-layout: as number_kind 0, the record index at +2 */
        Timer_write_glyphs(D_800C1B94[command[2]].a, command + 3);
    } else if (number_kind == 2) {
        /* PS1-layout: the record index at +2 */
        value = D_800C1B94[command[2]].a;
        goto fill;
    } else if (number_kind == 3) {
        value = Moji_number_value[0];
fill:
        /* PS1-layout: the template at +8, the five filler bytes +3..+7 */
        Moji_write_two_digits(value, command + 8);
        PS1_P(u8, slot->draw)[3] = 0xC6;
        PS1_P(u8, slot->draw)[4] = 0xC6;
        PS1_P(u8, slot->draw)[5] = 0xC6;
        PS1_P(u8, slot->draw)[6] = 0xC6;
        PS1_P(u8, slot->draw)[7] = 0xC6;
    } else if (number_kind == 4) {
        /* PS1-layout: the eight copied bytes +3..+10 */
        command[3] = Moji_clear_time_hours_tens[0];
        PS1_P(u8, slot->draw)[4] = Moji_clear_time_hours_ones[0];
        PS1_P(u8, slot->draw)[5] = Moji_clear_time_first_separator[0];
        PS1_P(u8, slot->draw)[6] = Moji_clear_time_minutes_tens[0];
        PS1_P(u8, slot->draw)[7] = Moji_clear_time_minutes_ones[0];
        PS1_P(u8, slot->draw)[8] = Moji_clear_time_second_separator[0];
        PS1_P(u8, slot->draw)[9] = Moji_clear_time_seconds_tens[0];
        PS1_P(u8, slot->draw)[10] = Moji_clear_time_seconds_ones[0];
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
 * all through (docs/hard/hard-m7-mainfm2.md). m7-mojicmd1: 48 -> 27 differing lines, by name 41 -> 21, 1,312/1,316 B: ret a u16 and cleared again
 * at the end of the set-up, the opuspass4 seed's devices and blink local, the glyph search compares written glyph-first (docs/hard/hard-m7-mojicmd1.md). */
s32 Moji_cmd_CE_name_entry(MojiSlot *slot) {
    u32 buttons;
    u16 i;
    u16 ret;
    u8 cur;

    ret = 0;
    if (!(slot->flags & 0x1000000)) {
        u8 len;

        slot->flags |= 0x1000000;
        slot->hBC = 0;
        slot->h86 = 0;
        len = MOJI_SCRIPT_CMD(slot)->arg[0];
        slot->b73 = 0;
        slot->b71 = 0;
        slot->b72 = len;
        D_800986E0 = 0x60;
        D_800986E4 = 2;
        for (i = 0; i < (s8)slot->b72; i++)
            MOJI_ENTRY_CELL(slot, i)->glyph = D_8008D0AC[0];
        ret = 0; /* again: the clear cc1 schedules here */
    }
    do { cur = slot->b71; } while (0); /* scheduling device (opuspass4 F088 seed): the two loads stay in this order */
    do { buttons = slot->pad.w; } while (0); /* scheduling device, as above; the pad word (MojiSlot +0xB8/+0xBA union, user ruling 2026-11-18 (d)) */
    slot->flags |= 0x10000000;
    if (buttons & 0x40200000) {
        slot->b71 = cur + 1;
        if ((s8)slot->b71 >= (s8)slot->b72) {
            u32 rec;

            slot->flags &= 0xFEFFFFFF;
            rec = PS1_A(D_800C1B94) + D_800989D4 * 16 + 4;
            for (i = 0; i < (s8)slot->b72; i++)
                *PS1_P(u16, rec + i * 2) = MOJI_ENTRY_CELL(slot, i)->glyph; /* PS1-layout: a name of 7+ runs on into the next records */
            ret = 1;
        } else {
            cur = MOJI_ENTRY_CELL(slot, (s8)slot->b71)->glyph;
            for (i = 0; i < 0x25 && cur != D_8008D0AC[i]; i++)
                ;
            slot->h86 = i;
        }
        Sound_queue_command(0x82, 1, 0);
    } else if (buttons & 0x10800000) {
        if (cur != 0)
            slot->b71 = cur - 1;
        Sound_queue_command(0x83, 1, 0);
        cur = MOJI_ENTRY_CELL(slot, (s8)slot->b71)->glyph;
        for (i = 0; i < 0x25 && cur != D_8008D0AC[i]; i++)
            ;
        slot->h86 = i;
    } else if (slot->pad.h.hBA & 0x10) {
        slot->hBC = 0;
        slot->h86++;
        Sound_queue_command(0x81, 1, 0);
    } else if ((buttons & 0x100010) == 0x10) {
        if (slot->hBC >= 0xD) {
            slot->hBC = 0xC;
            slot->h86++;
            Sound_queue_command(0x81, 1, 0);
        } else {
            slot->hBC++;
        }
    } else if (slot->pad.h.hBA & 0x40) {
        slot->hBC = 0;
        slot->h86--;
        Sound_queue_command(0x81, 1, 0);
    } else if ((buttons & 0x400040) == 0x40) {
        if (slot->hBC >= 0xD) {
            slot->hBC = 0xC;
            slot->h86--;
            Sound_queue_command(0x81, 1, 0);
        } else {
            slot->hBC++;
        }
    }
    if (slot->h86 >= 0x25)
        slot->h86 = 0;
    if (slot->h86 < 0)
        slot->h86 = 0x24;
    if ((u16)ret == 0) {
        u8 step, blink;

        for (i = 0; i < (s8)slot->b72; i++)
            MOJI_ENTRY_CELL(slot, i)->colour = 0x50;
        MOJI_ENTRY_CELL(slot, (s8)slot->b71)->glyph = D_8008D0AC[slot->h86];
        MOJI_ENTRY_CELL(slot, (s8)slot->b71)->colour = D_800986E0;
        blink = D_800986E0;
        step = D_800986E4;
        D_800986E0 = blink + step;
        if (D_800986E0 == 0x90 || D_800986E0 == 0x60)
            D_800986E4 = -step;
    } else {
        for (i = 0; i < (s8)slot->b72; i++)
            MOJI_ENTRY_CELL(slot, i)->colour = 0x80;
        slot->w6C += 2;
    }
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

/* Parse opcode 0xD1 in D_8008A91C. Chooses a template using the weapon bank and row, then
 * overwrites the eight bytes after the command. Advances the parse position by two and returns 1. */
s32 Moji_cmd_D1_patch_weapon_text(MojiSlot *slot) {
    u32 bank = D_800989D4;
    u32 entry = PS1_P(u8, slot->w6C)[1];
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

/* Parse opcode 0xD4 in D_8008A91C. Calls one of three script labels based on the weapon row
 * after pushing the return address. Stores the label in sC2 for the draw handler, updates
 * mask 0x20000 in D_80098A58 and returns 1. */
s32 Moji_cmd_D4_call_by_weapon_row(MojiSlot *slot) {
    u32 bank;
    u32 entry;
    u32 row;
    s8 *pick;
    u32 next;
    s32 label_table;

    /* Caching slot->w6C changes 33 linked lines (292 -> 268 B). */
    slot->stack2[slot->hC0++] = slot->w6C + 5;
    bank = D_800989D4;
    entry = PS1_P(u8, slot->w6C)[1];
    row = PS1_A(D_8008D8EC) + bank * 40 + entry * 8; /* PS1-layout: as Moji_cmd_D1_patch_weapon_text */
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
    label_table = slot->w44;
    slot->w6C = label_table + *PS1_P(u16, label_table + next * 2);
    return 1;
}

/* Draw opcode 0xD4 in D_8008AAC4. Pushes the draw position + 5 on the slot's stack
 * and jumps to the label that Moji_cmd_D4_call_by_weapon_row stored in sC2. */
void Moji_draw_D4_call_by_weapon_row(MojiSlot *slot) {
    s32 label_table;

    slot->stack[slot->hBE++] = slot->draw + 5;
    label_table = slot->w44;
    slot->draw = label_table + *PS1_P(u16, label_table + slot->sC2 * 2);
}

extern u32 D_80098B30; /* the pad word (declared the same in game_8005ECE0.c); bit 17 + the window number is cleared by the message commands Moji_cmd_D7_choice and Moji_cmd_DD_list_choice */

/* Parser opcode 0xD7 registers a five-byte choice record and resets the
 * repeat counter and this window's cursor-change bit. Its draw partner
 * Moji_draw_D7_choice_cursor handles cursor movement and repeat. */
/* MATCHING (m7-swfix21; was FUNCTIONAL, 12 differing lines): b72 stepped with `++` (cc1 then loads b72, flags and w6C before the first store, as the original;
 * `+= 1` does not). Native test src/pc/functest/Moji_cmd_D7_choice.c (kept). */
s32 Moji_cmd_D7_choice(MojiSlot *slot) {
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
            Sound_queue_command(0x81, 1, 0);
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

extern u32 Moji_flag_set_call_texts[]; /* per flag number: the PS1 address of a text */
extern u32 Moji_flag_clear_call_text[]; /* [0]: the text taken when the flag is not set (unsized: the original reaches it with lui/lw, not $gp) */

/* A MojiCmdFn of opcode 0xDA (index 0xDA of the command table D_8008A91C): [cmd, flag low, flag high, ...]. Pushes the parse position + 3 on the slot's second stack (index hC0) and jumps: when the scene flag the two bytes name is set (Sce_flag_test) to the
 * entry of the table Moji_flag_set_call_texts that the flag number picks, else to the text Moji_flag_clear_call_text. Returns 1. Runs from the message engine; the draw-side twin is Moji_draw_DA_call_if_flag. The flag number is read from the two bytes twice, as the original does. */
s32 Moji_cmd_DA_call_if_flag(MojiSlot *slot) {
    slot->stack2[slot->hC0++] = slot->w6C + 3;
    /* `& 0xFFFF` kept: without it 1 differing line (formlint) */
    if (Sce_flag_test(Moji_read_u16(PS1_P(u8, slot->w6C + 1)) & 0xFFFF) != 0) {
        /* `& 0xFFFF` kept: without it 4 differing lines (160 -> 156 B) (formlint) */
        slot->w6C = Moji_flag_set_call_texts[Moji_read_u16(PS1_P(u8, slot->w6C + 1)) & 0xFFFF];
    } else {
        slot->w6C = Moji_flag_clear_call_text[0];
    }
    return 1;
}

/* A MojiDrawFn of opcode 0xDA (the slot 0x8008AE2C of the draw table D_8008AAC4: (0x8008AE2C - 0x8008AAC4) / 4), the draw twin of Moji_cmd_DA_call_if_flag: pushes the draw position + 3 on the slot's stack (index hBE) and jumps: when the scene flag the two
 * bytes name is set (Sce_flag_test) to the entry of the table Moji_flag_set_call_texts that the flag number picks, else to the text Moji_flag_clear_call_text. */
void Moji_draw_DA_call_if_flag(MojiSlot *slot) {
    slot->stack[slot->hBE++] = slot->draw + 3;
    /* `& 0xFFFF` kept: without it 1 differing line (formlint) */
    if (Sce_flag_test(Moji_read_u16(PS1_P(u8, slot->draw + 1)) & 0xFFFF) != 0) {
        /* `& 0xFFFF` kept: without it 4 differing lines (156 -> 152 B) (formlint) */
        slot->draw = Moji_flag_set_call_texts[Moji_read_u16(PS1_P(u8, slot->draw + 1)) & 0xFFFF];
    } else {
        slot->draw = Moji_flag_clear_call_text[0];
    }
}

/* A MojiDrawFn: the glyph cursor (+0x10, +0x12) is the two halfwords after the command byte, and the draw position steps by 5. */
void Moji_draw_DB_glyph_pos(MojiSlot *slot) {
    slot->cx = Moji_read_u16(PS1_P(u8, slot->draw + 1));
    slot->cy = Moji_read_u16(PS1_P(u8, slot->draw + 3));
    slot->draw += 5;
}

/* A MojiCmdFn of opcode 0xDF (one byte): clears D_8009899C and fills the 128-byte answer list Moji_list_items with 0xFF (no answer); the parse position steps by 1. Returns 1. */
s32 Moji_cmd_DF_answer_list_clear(MojiSlot *slot) {
    s32 i;
    s32 no_answer; /* artificial local (permuter): 0xFF is loaded once before the loop instead of inside it */
    u8 *entry;     /* artificial local (permuter): the cell address is formed in a register of its own, as in the original */
    no_answer = 0xFF;
    D_8009899C = 0;
    slot->w6C += 1;
    i = 0x7F;
    do {
        entry = &Moji_list_items[i];
        *entry = no_answer;
        i--;
    } while (i >= 0);
    return 1;
}
extern u8 Moji_answer_list_bits[];

/* A MojiDrawFn of opcode 0xDF, the draw-side twin of Moji_cmd_DF_answer_list_clear: builds the answer list Moji_list_items from the 64 bits of the bit list Moji_answer_list_bits (bit 0x80 of byte 0 is number 0): the
 * numbers of the set bits in order, their count in Moji_list_count, and 0xFF in the rest of the 128 bytes. The draw position steps by 1. */
void Moji_draw_DF_answer_list_build(MojiSlot *slot) {
    u8 *bits = Moji_answer_list_bits; /* artificial local (found by trying): the base address is formed in a register before the loop, as in the original */
    s32 i;

    Moji_list_count = 0;
    for (i = 0; i < 0x40; i++) {
        if (bits[i >> 3] & (0x80 >> (i & 7))) {
            Moji_list_items[Moji_list_count] = i;
            Moji_list_count++;
        }
    }
    for (i = Moji_list_count; i < 0x80; i++) {
        Moji_list_items[i] = 0xFF;
    }
    slot->draw++;
}

extern u8 Moji_answer_marked_index;

/* Parser opcode 0xDD registers a five-byte scrolling-list choice.
 * Resets the repeat counter, marked answer and this window's cursor-change
 * bit. Moji_draw_DD_list_cursor handles scrolling and cursor movement. */
/* MATCHING (m7-swfix21; was FUNCTIONAL, 12 differing lines): b72 stepped with `++` (as in Moji_cmd_D7_choice) and the flags stored before it (with `++`, the one
 * order of the five stores of 120 that matches). Native test src/pc/functest/Moji_cmd_DD_list_choice.c (kept). */
s32 Moji_cmd_DD_list_choice(MojiSlot *slot) {
    slot->hBC = 0;
    slot->flags |= 0x402800;
    slot->b72++;
    slot->w6C += 5;
    Moji_answer_marked_index = 0xFF;
    D_80098B30 &= ~(0x20000u << (slot - Moji_work));
    return 1;
}


/* MojiDrawFn of opcode 0xDD (draw table D_8008AAC4), the list-scrolling twin of Moji_draw_D7_choice_cursor: sets the record's draw byte +5 and
 * shade (marked entry Moji_answer_marked_index), and for the slot's own cursor moves byte +0x71 by the pad bits from the record's bytes +1..+4; an up/down move
 * that stays put scrolls the list instead (D_8009899C by 2, sound 0x81). Updates D_80098B30's slot bit; steps the draw position by 5. */
void Moji_draw_DD_list_cursor(MojiSlot *slot) {
    s16 old;
    s32 cur;
    u32 bit;
    u32 held;
    u32 edge;

    /* NEEDED: +0x73 read here and again below, each (s8) (one cached s8 local: 22 differing lines, 1000 B) */
    if (Moji_answer_marked_index == (s8)slot->b73 + D_8009899C && (D_80098960 & 1)) {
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
                    Sound_queue_command(0x81, 1, 0);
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
                            Sound_queue_command(0x81, 1, 0);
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
                        Sound_queue_command(0x81, 1, 0);
                        D_8009899C += 2;
                    }
                } else if ((held & 0x400040) == 0x40) {
                    if (slot->hBC >= 13) {
                        slot->b71 = PS1_P(u8, slot->draw)[2];
                        slot->hBC = 12;
                        if (old == slot->b71 && D_8009899C < D_800989D4) {
                            D_80098B30 |= bit;
                            Sound_queue_command(0x81, 1, 0);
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
            Sound_queue_command(0x81, 1, 0);
            D_80098B30 |= 0x20000u << (slot - Moji_work);
        }
    }
    slot->shade += 0x50;
    slot->b73++;
    slot->draw += 5;
}

/* A MojiCmdFn of opcode 0xDC, the sibling of Moji_cmd_D9_choice_answer for a cursor menu with a list offset: the first call sets flag 0x01000000 (clearing 0x8000) and loads the delay counter with 5;
 * every call clears flag 0x400000. Once the counter has run out the screen effects 0 and 1 are stopped and the slot's buttons (hBA) decide: 0x4000 stores the list entry Moji_list_items[D_8009899C + b71]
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
        Screen_fx_stop(0);
        Screen_fx_stop(1);
        if (slot->pad.h.hBA & 0x4000) {
            answer_word = D_80098A58 & ~0xFF;
            D_80098A58 = answer_word;
            entry = Moji_list_items[D_8009899C + slot->b71];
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
    entry = Moji_list_items[D_8009899C + slot->b71];
    if (entry != 0xFF) {
        /* `& 0xFF` kept: without it 2 differing lines (464 -> 460 B) (formlint) */
        D_80098B30 = (entry + 0x40) & 0xFF;
    } else {
        D_80098B30 = entry;
    }
    slot->shade = 0x80;
    return 0;
}

extern s8 D_800BE2F7[]; /* the answer list Moji_list_items - 1: the index below is signed and may reach it */
extern u32 Moji_list_answer_call_texts[]; /* per answer: the PS1 address of a text */

/* A MojiCmdFn of opcode 0xE0 (command table slot 0x8008AC9C), a call picked by an answer of the list: pushes the parse position + 1 on the slot's second stack (index hC0) and jumps to the text of the table Moji_list_answer_call_texts that the list entry
 * D_8009899C + (the signed byte b72) picks (the byte before Moji_list_items is addressable through the signed index). Returns 1. */
s32 Moji_cmd_E0_call_by_list_answer(MojiSlot *slot) {
    slot->stack2[slot->hC0++] = slot->w6C + 1;
    slot->w6C = Moji_list_answer_call_texts[D_800BE2F7[D_8009899C + (s8)slot->b72]];
    return 1;
}

/* A MojiDrawFn of opcode 0xE0 (draw table slot 0x8008AE44), the draw-side twin of Moji_cmd_E0_call_by_list_answer (START-CROSS path): pushes the draw position + 1 on the slot's stack (index hBE) and jumps the draw position to the text of the
 * table Moji_list_answer_call_texts that the list entry D_8009899C + (the signed byte b73) picks. */
void Moji_draw_E0_call_by_list_answer(MojiSlot *slot) {
    slot->stack[slot->hBE++] = slot->draw + 1;
    slot->draw = Moji_list_answer_call_texts[D_800BE2F7[D_8009899C + (s8)slot->b73]];
}

extern u32 Moji_scenario_list_texts[]; /* per list entry: the PS1 address of a text */

/* A MojiCmdFn of opcode 0xE1: [cmd, mode, n, ...]. Pushes the parse position + 3 on the slot's second stack (index hC0) and jumps to the text of the table Moji_scenario_list_texts that a list entry picks (a signed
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
    slot->w6C = Moji_scenario_list_texts[index];
    return 1;
}

/* A MojiDrawFn of opcode 0xE1, the draw-side twin of the command Moji_cmd_E1_call_by_scenario_list: pushes the draw position + 3 on the slot's stack (index hBE) and jumps the draw position to the text of the table Moji_scenario_list_texts that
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
    slot->draw = Moji_scenario_list_texts[index];
}

extern s8 D_800BB7ED[]; /* unsized: not $gp-relative in the asm */
extern u8 D_800BB8B9[]; /* unsized: not $gp-relative in the asm */

/* Opcode E2 waits five ticks, then starts one of two messages on the pad input.
 * The command holds the slot and entry for each answer, and the prompt keeps
 * the original cursor byte across the choice. */
s32 Moji_cmd_E2_answer_branch(MojiSlot *slot) {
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
            Sound_queue_command(0x83, 1, 0);
            slot->flags &= 0xFEFFFFFF;
            slot->b79 = slot->b71;
            func_8005382C(PS1_P(u8, slot->w6C)[3], slot->w44, PS1_P(u8, slot->w6C)[4]);
            return 0;
        }
        if (slot->pad.h.hBA & 0x4000) {
            Sound_queue_command(0x82, 1, 0);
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

/* A MojiCmdFn of a two-way answer with the swap of two list entries (opcode 0xE4: the command table D_8008A91C holds it at (0x8008ACAC - 0x8008A91C) / 4; the sibling of Moji_cmd_E2_answer_branch; always returns 0). The first call sets flag 0x1000000, clears 0x8000, sets the
 * delay counter to 5 and keeps the cursor byte +0x79 as +0x71. Every call clears flag 0x400000 and sets the pad word D_80098B30 to D_800B5600[D_800BB7ED[0]] | D_800B5604[D_8009899C + D_800BB8B1[0]] << 8. While the
 * counter is above 0 it counts down. Then both screen-effect slots are stopped (Screen_fx_stop), and a pad button decides: bits 0x1008 of +0xBA (the word at +0xB8 and 0x10080000) sound 0x83, bit 0x4000 sound 0x82 and swap the
 * entry D_800B5604[+0x71 + D_8009899C] with the entry D_800B5600[byte 1 of the answer word D_80098B2C] (then Buster_levels_rebuild, which takes no argument); both end by clearing flag 0x1000000, keeping +0x79 = +0x71, clearing 0x28000 in D_80098A58,
 * storing the command's byte +4 in the halfword +0xC2 and starting two texts of the slot's data (+0x44) with func_8005382C (the command's bytes +1 and +2, then +3 and +4). With no button, by the list position x = D_8009899C and the limit y = D_800989D4 (both bytes): x not 0
 * and below y starts the screen effect 0x20018 in slot 0 and 0x20019 in slot 1; x not 0 and not below y only the first; x = 0 and y above 0 starts 0x20019 in slot 0.
 * The byte is read as byte 1 of the word (`lui`/`lbu` per read, as in the original: an address with an offset stays absolute at -G32, where the scalar
 * byte would be $gp-relative and the unsized `[]` keeps its address in a register; the word itself is $gp-relative, Moji_run_windows).
 * The closing steps (clear the flag, start the two texts) are written out in each of the two button arms, as the original's register use shows: the data
 * word +0x44 is loaded first and kept in its own saved register across both text calls. */
s32 Moji_cmd_E4_answer_swap(MojiSlot *slot) {
    u32 text;
    u32 a;
    u32 b;
    u8 *entry;
    u32 old;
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
        Screen_fx_stop(0);
        Screen_fx_stop(1);
        if (slot->pad.w & 0x10080000) {
            Sound_queue_command(0x83, 1, 0);
            text = slot->w44;
            slot->b79 = slot->b71;
            slot->flags &= 0xFEFFFFFF;
            D_80098A58 &= 0xFFFD7FFF;
            b = PS1_P(u8, slot->w6C)[4];
            a = PS1_P(u8, slot->w6C)[3];
            slot->sC2 = b;
            func_8005382C(PS1_P(u8, slot->w6C)[1], text, PS1_P(u8, slot->w6C)[2]);
            func_8005382C(a, text, b);
        } else if (slot->pad.h.hBA & 0x4000) {
            Sound_queue_command(0x82, 1, 0);
            entry = &D_800B5604[slot->b71 + D_8009899C];
            old = *entry;
            *entry = D_800B5600[((u8 *)&D_80098B2C)[1]];
            D_800B5600[((u8 *)&D_80098B2C)[1]] = old;
            Buster_levels_rebuild();
            text = slot->w44;
            slot->b79 = slot->b71;
            slot->flags &= 0xFEFFFFFF;
            D_80098A58 &= 0xFFFD7FFF;
            b = PS1_P(u8, slot->w6C)[4];
            a = PS1_P(u8, slot->w6C)[3];
            slot->sC2 = b;
            func_8005382C(PS1_P(u8, slot->w6C)[1], text, PS1_P(u8, slot->w6C)[2]);
            func_8005382C(a, text, b);
        } else {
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
        }
        return 0;
    }
    slot->cnt--;
    return 0;
}

extern s32 D_800C1B38[], D_800C1B3C[], D_800C1B40[], D_800C1B44[];
extern u8 D_800C1B76[], D_800C1B77[];

/* Moji command E6 builds a menu of stock counters whose stock differs from the refill target.
 * Adds the eligible entries to Moji_list_items followed by the final entry 6, clears
 * the choice state, and selects the script variant for the number of entries. */
s32 Moji_cmd_E6_build_stock_choices(u8 *menu) {
    s32 count = 0;
    s32 script_index;
    u32 script_table;
    u32 script_offset;

    if (Sce_flag_test(0x23D) != 0 && D_800C1B38[0] != 0x1F4) {
        Moji_list_items[0] = 0;
        count = 1;
    }
    if (Sce_flag_test(0x23E) != 0 && D_800C1B3C[0] != 0xC8) {
        Moji_list_items[count] = 1;
        count++;
    }
    if (Sce_flag_test(0x23F) != 0 && D_800C1B40[0] != 0xFA) {
        Moji_list_items[count] = 2;
        count++;
    }
    if (Sce_flag_test(0x240) != 0 && D_800C1B44[0] != 0xC8) {
        Moji_list_items[count] = 3;
        count++;
    }
    if (D_800C1B76[0] * 0x96 != D_800C1B48[0]) {
        Moji_list_items[count] = 5;
        count++;
    }
    if (D_800C1B77[0] * 0xB4 != D_800C1B4C[0]) {
        Moji_list_items[count] = 4;
        count++;
    }
    Moji_list_items[count] = 6;
    script_index = PS1_P(u8, *(u32 *)(menu + 0x6C))[1] + 6; /* PS1-layout */
    script_index -= count;
    /* codegen: the cast is needed: without it 4 differing lines, 476 -> 468 B */
    *(s16 *)(menu + 0xC2) = (u8)script_index; /* PS1-layout */
    script_table = *(u32 *)(menu + 0x44); /* PS1-layout */
    script_offset = *(u16 *)(PS1_P(u8, script_table) + (u8)script_index * 2); /* PS1-layout */
    menu[0x3E] = 0; /* PS1-layout */
    menu[0x3C] = 0; /* PS1-layout */
    menu[0x72] = 0; /* PS1-layout */
    *(u32 *)(menu + 0x6C) = *(u32 *)(menu + 0x48) = script_table + script_offset; /* PS1-layout */
    return 1;
}

extern u32 Moji_stock_choice_texts[]; /* per answer: the PS1 address of a text (the second list; the first is Moji_answer_call_texts) */
extern s32 Moji_stock_targets[], D_800C1B38[];
extern u8 D_800C1B7B[];

/* Parser opcode 0xE7 writes the selected stock deficit into the script.
 * Saves the next parse position and enters the text for that stock entry.
 * Moji_cmd_E6_build_stock_choices populates the available choices. */
s32 Moji_cmd_E7_call_stock_choice(MojiSlot *slot) {
    s32 parse_pos = slot->w6C;
    s32 choice_index = PS1_P(u8, parse_pos)[1];
    u32 stock_index = Moji_list_items[choice_index];
    s32 stock_target = Moji_stock_targets[stock_index];

    if (stock_index < 4) {
        Moji_write_number(0, stock_target - D_800C1B38[stock_index], parse_pos + 7);
    } else {
        Moji_write_number(0, (&PS1_RAM_REF(u8, D_800C1B7B[0]))[-(s32)stock_index] * stock_target - *(s32 *)(&PS1_RAM_REF(u8, D_800C1B7B[0]) - 0x1F - (s32)stock_index * 4), parse_pos + 7); /* PS1-layout: the words and bytes run downwards (signed index: stock_index is unsigned, and -stock_index would be a huge offset on the 64-bit host) */
    }
    slot->stack2[slot->hC0++] = slot->w6C + 2;
    slot->w6C = Moji_stock_choice_texts[Moji_list_items[choice_index]];
    return 1;
}

/* Draw opcode 0xE7 saves the next draw position, then enters the
 * selected stock text. Its parser partner also formats the deficit. */
void Moji_draw_E7_call_stock_choice(MojiSlot *slot) {
    s32 answer = PS1_P(u8, slot->draw)[1];

    slot->stack[slot->hBE++] = slot->draw + 2; /* codegen: slot->draw is reread after the hBE update; caching it in a local (u32 draw = slot->draw before the answer read, used for both) changes the code and shrinks the function from 80 to 76 B */
    slot->draw = Moji_stock_choice_texts[Moji_list_items[answer]];
}

extern u8 Moji_digit_glyphs[]; /* the digit characters '0'..'9' of the number entry ([]: lui addressing) */
extern u8 D_800986E8;   /* the blinking colour of the current digit (0x60..0x90) */
extern u8 D_800986EC;   /* its step (+2 or -2) */
extern s32 D_800987E0;  /* the number entered (the st06 shop reads it) */

/* A MojiCmdFn (opcode 0xE9): the number entry. Byte +1 of the command is the cell count; the digits are byte +2 of the 3-byte cells
 * before the parse position. The pad cycles a digit or moves the cursor; the sum goes to D_800987E0, capped at D_80098AF4 (or the Zenny
 * D_800C1B2C when Game_zenny_cannot_pay refuses that price). Returns 1 on confirm (mask 0x4000, value not 0) or cancel (mask 0x1000), else 0.
 * Test: src/pc/functest/Moji_cmd_E9_number_entry.c. */
s32 Moji_cmd_E9_number_entry(MojiSlot *slot) {
    u16 i; /* the asm masks the counter with andi 0xFFFF at each loop test (as a u32 or s32: 177 to 180 differing lines, 1828 -> 1768 B) */
    s32 ret;
    s32 lim;
    u8 cur; /* codegen: the asm loads the cursor with lbu; as a u32 or s32 one line differs */
    u32 cur_hi;

    if (!(slot->flags & 0x1000000)) {
        slot->flags |= 0x1000000;
        slot->hBC = 0;
        slot->h86 = 0;
        slot->b72 = MOJI_SCRIPT_CMD(slot)->arg[0];
        slot->b73 = 0; /* before b71 and cnt: the target's lw 0x6C follows the flags OR only in this order (m7-mojicmd1fix1 permuter) */
        slot->b71 = 4;
        slot->cnt = 5;
        D_800986E8 = 0x60;
        D_800986EC = 2;
        for (i = 0; i < (s8)slot->b72; i++)
            MOJI_ENTRY_CELL(slot, i)->glyph = Moji_digit_glyphs[0];
    }
    ret = 0;
    cur = slot->b71;
    /* The cursor byte shifted to the top, for the zero test of the cursor-left arm (mask 0x80). The target shows the width:
     * it loads the byte with lbu and tests the result of a sll 24, with no sra ([M44]). */
    cur_hi = (u32)cur << 24;
    slot->flags |= 0x10000000;
    if (slot->cnt <= 0) {
        if (slot->pad.h.hBA & 0x4000) {
            if (D_800987E0 != 0) {
                Sound_queue_command(0x82, 1, 0);
                slot->flags &= 0xFEFFFFFF;
                ret = 1;
            } else {
                Sound_queue_command(0x1C6, 1, 0);
            }
        } else if (slot->pad.h.hBA & 0x1000) {
            Sound_queue_command(0x83, 1, 0);
            D_800987E0 = 0;
            slot->flags &= 0xFEFFFFFF;
            ret = 1;
        } else if (slot->pad.h.hBA & 0x20) {
            slot->b71 = cur + 1;
            if ((s8)slot->b71 < (s8)slot->b72 - 1) {
                for (i = 0; i < 10 && MOJI_ENTRY_CELL(slot, (s8)slot->b71)->glyph != Moji_digit_glyphs[i]; i++)
                    ;
                slot->h86 = i;
                Sound_queue_command(0x83, 1, 0);
            } else {
                slot->b71 = slot->b72 - 2;
            }
        } else if (slot->pad.h.hBA & 0x80) {
            if (cur_hi != 0)
                slot->b71 = cur - 1;
            Sound_queue_command(0x83, 1, 0);
            for (i = 0; i < 10 && MOJI_ENTRY_CELL(slot, (s8)slot->b71)->glyph != Moji_digit_glyphs[i]; i++)
                ;
            slot->h86 = i;
        } else if (slot->pad.h.hBA & 0x10) {
            slot->hBC = 0;
            slot->h86++;
            Sound_queue_command(0x81, 1, 0);
        } else if ((slot->pad.h.hB8 & 0x10) && !(slot->pad.h.hBA & 0x10)) {
            if (slot->hBC >= 0xD) {
                slot->hBC = 0xC;
                slot->h86++;
                Sound_queue_command(0x81, 1, 0);
            } else {
                slot->hBC++;
            }
        } else if (slot->pad.h.hBA & 0x40) {
            slot->hBC = 0;
            slot->h86--;
            Sound_queue_command(0x81, 1, 0);
        } else if ((slot->pad.h.hB8 & 0x40) && !(slot->pad.h.hBA & 0x40)) {
            if (slot->hBC >= 0xD) {
                slot->hBC = 0xC;
                slot->h86--;
                Sound_queue_command(0x81, 1, 0);
            } else {
                slot->hBC++;
            }
        }
    } else {
        slot->cnt--;
    }
    if (slot->h86 >= 10)
        slot->h86 = 0;
    if (slot->h86 < 0)
        slot->h86 = 9;
    if ((u16)ret == 0) {
        for (i = 0; i < (s8)slot->b72; i++)
            MOJI_ENTRY_CELL(slot, i)->colour = 0x50;
        MOJI_ENTRY_CELL(slot, (s8)slot->b71)->glyph = Moji_digit_glyphs[slot->h86];
        MOJI_ENTRY_CELL(slot, (s8)slot->b71)->colour = D_800986E8;
        D_800986E8 += D_800986EC;
        if (D_800986E8 == 0x90 || D_800986E8 == 0x60)
            D_800986EC = -D_800986EC;
        D_800987E0 = 0;
        for (i = 0; i < (s8)slot->b72 - 1; i++) {
            D_800987E0 *= 10;
            D_800987E0 += MOJI_ENTRY_CELL(slot, i)->glyph - Moji_digit_glyphs[0];
        }
        lim = Game_zenny_cannot_pay(-D_80098AF4) != 0 ? D_800C1B2C[0] : D_80098AF4;
        if ((u32)lim < (u32)D_800987E0) {
            Moji_write_number(2, lim, PS1_A(Moji_list_items));
            for (i = 0; i < (s8)slot->b72 - 1; i++)
                MOJI_ENTRY_CELL(slot, i)->glyph = Moji_list_items[1 + i];
            D_800987E0 = lim;
            slot->h86 = MOJI_ENTRY_CELL(slot, (s8)slot->b71)->glyph - Moji_digit_glyphs[0];
        }
    } else {
        Moji_write_number(2, D_800987E0, PS1_A(Moji_list_items));
        for (i = 0; i < (s8)slot->b72 - 1; i++)
            MOJI_ENTRY_CELL(slot, i)->glyph = Moji_list_items[1 + i];
        for (i = 0; i < (s8)slot->b72; i++)
            MOJI_ENTRY_CELL(slot, i)->colour = 0x80;
        slot->w6C += 2;
    }
    slot->flags |= 0x800000;
    return ret;
}

/* Picks a script entry using the command's inclusive fade-level range.
 * 0xFF skips the five bytes. Other values select a text entry and
 * reset the parse and current text positions to its start. */
s32 Moji_cmd_EB_jump_by_fade_level(MojiSlot *slot) {
    u8 *script = PS1_P(u8, slot->w6C);
    s32 fade_level = (s16)D_800C1B70[0];
    u8 entry; /* codegen: as a u32 or s32 local the byte mask goes (11 differing lines, 156 -> 152 B) */
    s32 text_base, text_pos;

    if (fade_level >= script[1] && script[2] >= fade_level) { /* PS1-layout: the command's parameter bytes (+1..+4) */
        entry = script[3]; /* PS1-layout */
    } else {
        entry = PS1_P(u8, slot->w6C)[4]; /* PS1-layout */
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

/* Moji command 0xEC marks the selected answer or swaps it with the marked entry. Always returns 0. The first call sets flag 0x1000000, clears 0x8000, sets the delay
 * counter to 5, keeps the cursor byte +0x79 as +0x71 and stores 0xFF in Moji_answer_marked_index (the marked entry; 0xFF = none). Every call clears flag 0x400000. While the counter is above 0 it counts down. Then both
 * screen-effect slots are stopped (Screen_fx_stop), and a pad button decides: bits 0x1008 of +0xBA (the word at +0xB8 and 0x10080000) sound 0x83, keep +0x79 = +0x71, clear flag 0x1000000, start the text of the
 * slot's data (+0x44) with the command's bytes +1 and +2 (func_8005382C) and unmark; bit 0x4000 sounds 0x82 and, with no entry marked, marks the entry at +0x71 + D_8009899C (Moji_answer_marked_index), else swaps that
 * entry of D_800B5604 with the marked one, calls Buster_levels_rebuild, keeps +0x79 = +0x71 and unmarks. With no button, by the list position x = D_8009899C and the limit y = D_800989D4 (both bytes): x not 0 and
 * below y starts the screen effect 0x20018 in slot 0 and 0x20019 in slot 1; x not 0 and not below y only the first; x = 0 and y above 0 starts 0x20019 in slot 0.
 * Equivalence test: src/pc/functest/Moji_cmd_EC_swap_answers.c (kept). */
/* FAKEMATCH(F1, edited body): the mark store Moji_answer_marked_index = +0x71 + D_8009899C sits in a one-statement do { } while (0) block (refused 2026-11-03; F1 class 2026-11-18) */
s32 Moji_cmd_EC_swap_answers(MojiSlot *slot) {
    u8 *entry;
    u8 *list;
    u32 other;
    u32 old;
    s32 fx;

    if (!(slot->flags & 0x1000000)) {
        slot->flags = (slot->flags | 0x1000000) & 0xFFFF7FFF;
        slot->cnt = 5;
        slot->b71 = slot->b79;
        Moji_answer_marked_index = 0xFF;
    }
    slot->flags &= 0xFFBFFFFF;
    if (slot->cnt <= 0) {
        Screen_fx_stop(0);
        Screen_fx_stop(1);
        if (slot->pad.w & 0x10080000) {
            s32 script;

            Sound_queue_command(0x83, 1, 0);
            slot->b79 = slot->b71;
            slot->flags &= 0xFEFFFFFF;
            script = slot->w6C;
            func_8005382C(PS1_P(u8, script)[1], slot->w44, PS1_P(u8, script)[2]);
            goto picked;
        }
        if (slot->pad.h.hBA & 0x4000) {
            Sound_queue_command(0x82, 1, 0);
            if (Moji_answer_marked_index != 0xFF) {
                list = D_800B5604;
                entry = list;
                entry += slot->b71 + D_8009899C;
                old = *entry;
                other = D_800B5604[Moji_answer_marked_index];
                *entry = other;
                D_800B5604[Moji_answer_marked_index] = old;
                Buster_levels_rebuild();
                slot->b79 = slot->b71;
            picked:
                Moji_answer_marked_index = 0xFF;
                return 0;
            }
            do {
                Moji_answer_marked_index = slot->b71 + D_8009899C;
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

/* A MojiDrawFn of the frame table D_8008AAC0 (entries 3 and 7): the frame of a window set at its full size at once (entry 0, Moji_sub_00_frame_unfold, unfolds it), in three states of the byte +0x7D. At 0: the byte becomes 2, flags 0x06000000 are set, the margin
 * (the byte two after the command byte, parse position +3) goes to +0xB4 and +0xB6, D_80098A58 gets bit 0x200000 and the corners at +0x88 are
 * set to the margin outside the window (its size in 12-pixel cells) on every side. At 2: bit 0x10000000 is set and the bits 0x06000000
 * are cleared. Otherwise nothing. */
void Moji_sub_03_frame_place(MojiSlot *slot) {
    s32 margin;

    switch (slot->b7D) {
    case 0:
        slot->flags |= 0x06000000;
        slot->b7D += 2;
        margin = PS1_P(u8, slot->w6C)[2];
        slot->hB4 = slot->hB6 = margin;
        slot->w6C += 3;
        D_80098A58 |= 0x200000;
        /* NEEDED: the asm rereads hB4, hB6, wcells and hcells from the slot for each corner; a local of the field's type for one of them
         * gives 35 (wcells) to 53 (hB4) differing lines, 304 -> 288 B (formlint). */
        slot->quad[0] = -slot->hB4;
        slot->quad[1] = -slot->hB6;
        slot->quad[2] = slot->hB4 + slot->wcells * 12; /* NEEDED: wcells reread (cached: 35 lines, 304 -> 288 B) */
        slot->quad[3] = -slot->hB6;
        slot->quad[4] = -slot->hB4;
        slot->quad[5] = slot->hB6 + slot->hcells * 12; /* NEEDED: hcells reread (cached: 45 lines, 304 -> 288 B) */
        slot->quad[6] = slot->hB4 + slot->wcells * 12;
        slot->quad[7] = slot->hB6 + slot->hcells * 12;
        break;
    case 2:
        slot->flags = (slot->flags | 0x10000000) & 0xF9FFFFFF;
        break;
    }
}

/* The original adds a signed layer offset to the PS1 address of the ordering table
 * at +0x70. Layer -1 reaches the word at +0x6C. Resolve the word's address in PS1
 * RAM before linking so the signed offset does not index outside a C array. */
#define MOJI_LAYER_WORD(base, layer) PS1_P(u32, (base) + (u32)(0x70 + (layer) * 4))

extern u8 D_8008AF18[]; /* the background's colour entry (Moji_build_window_prims's argument), by the end index */

/* A MojiDrawFn: the background of a message window. The right edges of the corner array are rebuilt from the window width (quad[2] and quad[6] =
 * the margin + the width in 12-pixel cells), Moji_build_window_prims builds the six primitives for the colour entry of the end index, and the four gradient
 * quads (the frame's edges, prim[2..5], one pixel around the corners), the two flat quads (prim[0], prim[1]: the window's area at the origin
 * plus the corners) are placed and linked into the layer's ordering table; each of the flat quads is followed by a DR_MODE that sets the draw mode
 * (the texture page at 0x3C0, 0x100; the second one with the semi-transparency mode 2, as the asm passes a1 = 2 to its GetTPage). */
void Moji_draw_window_background(MojiSlot *r) {
    DR_MODE *mode;
    u32 frame_base;
    u32 opaque_base;
    u32 *prim_ptr = (u32 *)MEMMAP_PTR(SCRATCHPAD(0x70));
    u32 pp;
    s16 yv; /* Widening the signed vertex coordinate changes one line at the same size. */

    /* Caching hB4 changes 19 lines (1964 to 1960 B); caching wcells changes 12 (1964 to 1952 B). */
    r->quad[2] = r->hB4 + r->wcells * 12;
    r->quad[6] = r->hB4 + r->wcells * 12;
    Moji_build_window_prims(r, D_8008AF18[r->endIdx]);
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
    frame_base = D_80098934; /* the asm loads the buffer pointer BEFORE the last vertex store (t8g r4: a primitive over the variable shows it) */
    PS1_P(POLY_G4, r->prim[5])->y3 = yv;
    addPrim(MOJI_LAYER_WORD(frame_base, r->layer), PS1_P(POLY_G4, r->prim[2]));
    addPrim(MOJI_LAYER_WORD(frame_base, r->layer), PS1_P(POLY_G4, r->prim[3]));
    addPrim(MOJI_LAYER_WORD(frame_base, r->layer), PS1_P(POLY_G4, r->prim[4]));
    addPrim(MOJI_LAYER_WORD(frame_base, r->layer), PS1_P(POLY_G4, r->prim[5]));
    PS1_P(POLY_F4, r->prim[0])->x0 = r->x + r->quad[0];
    PS1_P(POLY_F4, r->prim[0])->y0 = r->y + r->quad[1];
    PS1_P(POLY_F4, r->prim[0])->x1 = r->x + r->quad[2];
    PS1_P(POLY_F4, r->prim[0])->y1 = r->y + r->quad[3];
    PS1_P(POLY_F4, r->prim[0])->x2 = r->x + r->quad[4];
    PS1_P(POLY_F4, r->prim[0])->y2 = r->y + r->quad[5];
    PS1_P(POLY_F4, r->prim[0])->x3 = r->x + r->quad[6];
    PS1_P(POLY_F4, r->prim[0])->y3 = r->y + r->quad[7];
    addPrim(MOJI_LAYER_WORD(frame_base, r->layer), PS1_P(POLY_F4, r->prim[0]));
    {
    u32 at = *prim_ptr; /* this packet's own block: local-alloc then gives it s1, as the asm */
    DR_MODE *opaque = PS1_P(DR_MODE, at);
    *prim_ptr = at + 0xC;
    SetDrawMode(opaque, 0, 0, GetTPage(0, 0, 0x3C0, 0x100), NULL);
    opaque_base = D_80098934;
    addPrim(MOJI_LAYER_WORD(opaque_base, r->layer), opaque);
    }
    PS1_P(POLY_F4, r->prim[1])->x0 = r->x + r->quad[0];
    PS1_P(POLY_F4, r->prim[1])->y0 = r->y + r->quad[1];
    PS1_P(POLY_F4, r->prim[1])->x1 = r->x + r->quad[2];
    PS1_P(POLY_F4, r->prim[1])->y1 = r->y + r->quad[3];
    PS1_P(POLY_F4, r->prim[1])->x2 = r->x + r->quad[4];
    PS1_P(POLY_F4, r->prim[1])->y2 = r->y + r->quad[5];
    PS1_P(POLY_F4, r->prim[1])->x3 = r->x + r->quad[6];
    PS1_P(POLY_F4, r->prim[1])->y3 = r->y + r->quad[7];
    addPrim(MOJI_LAYER_WORD(opaque_base, r->layer), PS1_P(POLY_F4, r->prim[1]));
    pp = *prim_ptr;
    *prim_ptr = pp + 0xC;
    mode = PS1_P(DR_MODE, pp);
    SetDrawMode(mode, 0, 0, GetTPage(0, 2, 0x3C0, 0x100), NULL);
    addPrim(MOJI_LAYER_WORD(D_80098934, r->layer), mode);
}
#undef MOJI_LAYER_WORD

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
 * The third link's two table reads share one load of D_80098934: only the scalar declaration does that (cc1 keeps a fixed scalar across the store into the
 * primitive), with lui/%lo addressing from the D1 amendment of 2026-11-27 (the twenty-eighth, user 2026-11-27 mainq1 Q1, m7-mainq2; before it, tools/diff.py --nonmatching: 7 differing lines, score 325). Equivalence test:
 * src/pc/functest/Moji_sub_0A_frame_flash.c. Named as sub-opcode 10 of the table D_8008AAC0, as Moji_sub_01_frame_anim is sub-opcode 1. */
void Moji_sub_0A_frame_flash(MojiSlot *slot) {
    u32 *prim_ptr = (u32 *)MEMMAP_PTR(SCRATCHPAD(0x70));
    u32 second_mode_addr;
    u32 quad_addr;
    DR_MODE *mode;
    MojiDB *db;

    quad_addr = *prim_ptr;
    *prim_ptr = quad_addr + 0x18;
    slot->prim[0] = quad_addr;
    PS1_P(u8, slot->prim[0])[3] = 5;
    PS1_P(u8, slot->prim[0])[7] = 0x28;
    PS1_P(u8, slot->prim[0])[7] |= 2;
    PS1_P(u8, slot->prim[0])[4] = ((u8 *)slot->prim)[0x18]; /* PS1-layout: the byte at +0xB0 */
    PS1_P(u8, slot->prim[0])[5] = ((u8 *)slot->prim)[0x19]; /* PS1-layout */
    PS1_P(u8, slot->prim[0])[6] = ((u8 *)slot->prim)[0x1A]; /* PS1-layout */
    mode = PS1_P(DR_MODE, *prim_ptr);
    *prim_ptr = PS1_A(mode + 1);
    SetDrawMode(mode, 0, 0, GetTPage(0, 0, 0x3C0, 0x100), NULL);
    db = PS1_P(MojiDB, D_80098934);
    addPrim(&db->ot[slot->layer], mode);
    PS1_P(POLY_F4, slot->prim[0])->x0 = slot->quad[0];
    PS1_P(POLY_F4, slot->prim[0])->y0 = slot->quad[1];
    PS1_P(POLY_F4, slot->prim[0])->x1 = slot->quad[2];
    PS1_P(POLY_F4, slot->prim[0])->y1 = slot->quad[3];
    PS1_P(POLY_F4, slot->prim[0])->x2 = slot->quad[4];
    PS1_P(POLY_F4, slot->prim[0])->y2 = slot->quad[5];
    PS1_P(POLY_F4, slot->prim[0])->x3 = slot->quad[6];
    PS1_P(POLY_F4, slot->prim[0])->y3 = slot->quad[7];
    addPrim(&db->ot[slot->layer], PS1_P(POLY_F4, slot->prim[0]));
    second_mode_addr = *prim_ptr;
    *prim_ptr = second_mode_addr + 0xC;
    mode = PS1_P(DR_MODE, second_mode_addr);
    SetDrawMode(mode, 0, 0, GetTPage(0, 2, 0x3C0, 0x100), NULL);
    addPrim(&PS1_P(MojiDB, D_80098934)->ot[slot->layer], mode);
}

/* The frame command's step (b7D = 0 then 2): at 0 it reads the half-size from the text (the byte after the command), skips the 3 bytes, sets the frame's half-width and half-height (+0xB4,
 * +0xB6), marks D_80098A58 (bit 0x200000) and fills the frame's four corners around the origin, the width and height in 12-pixel cells (+0x7E/+0x7F) past it; at 2 it changes the flags
 * word (sets 0x10000000, clears 0x06000000).
 * The statement order is the one that gives the asm's loads: cc1 forgets every field it has read at each store through the slot, so the asm's second loads of b7D (after the flags store)
 * and of w6C (after the half-size stores) and its loads of hB4/hB6 between the corner stores show where the stores stand (any other order of the first five statements: 16 lines off or more). */
void Moji_frame_step(MojiSlot *slot) {
    switch (slot->b7D) {
    case 0: {
        u32 half;

        slot->flags |= 0x06000000;
        slot->b7D += 2;
        half = PS1_P(u8, slot->w6C)[2];
        slot->hB6 = half;
        slot->hB4 = half;
        slot->w6C += 3;
        D_80098A58 |= 0x200000;
        slot->quad[0] = -slot->hB4; /* hB4 is reread at each use, as the asm loads it: cached in a local 53 lines off, 288 B */
        slot->quad[1] = -slot->hB6; /* hB6 reread too: cached 51 lines off, 288 B */
        slot->quad[2] = slot->hB4 + slot->wcells * 0xC; /* wcells reread: cached 35 lines off, 288 B */
        slot->quad[3] = -slot->hB6;
        slot->quad[4] = -slot->hB4;
        slot->quad[5] = slot->hB6 + slot->hcells * 0xC; /* hcells reread: cached 45 lines off, 288 B */
        slot->quad[6] = slot->hB4 + slot->wcells * 0xC;
        slot->quad[7] = slot->hB6 + slot->hcells * 0xC;
        return;
    }
    case 2:
        slot->flags = (slot->flags | 0x10000000) & 0xF9FFFFFF;
        return;
    }
}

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

extern u16 Card_screen_mode[]; /* the card screens' mode word (Card_screen_step's argument); [] for absolute addressing */

/* Draw slot 7 selects the background for the current card screen mode.
 * It calls Moji_draw_window_background with end index 0 for mode 1
 * or 4 otherwise, then restores the slot's end index to 7. */
void Moji_draw_card_mode_background(MojiSlot *slot) {
    if (Card_screen_mode[0] == 1) {
        slot->endIdx = 0;
    } else {
        slot->endIdx = 4;
    }
    Moji_draw_window_background(slot);
    slot->endIdx = 7;
}

#ifdef NON_MATCHING
/* FUNCTIONAL: 51 differing lines, 552 / 556 B; initial allocation registers and gradient loop base/constant scheduling differ.
 * Equivalence test: src/pc/functest/Moji_build_window_prims.c. */
extern u8 D_80097F6C[]; /* 6 bytes per entry: two RGB triples */
extern u8 D_80097F79[], D_80097F7A[], D_80097F7B[]; /* the table at D_80097F78: 4 gradient intensities per quad, one per vertex (only these three addresses are symbols) */

/* A byte of the primitive whose address is the slot word w, at the offset off (POLY_F4/POLY_G4: +3 the length, +4..6 the colour, +7 the code, +0xC, +0x14,
 * +0x1C the next vertices' colours). The asm stores these as bytes through a pointer it loads from the slot each time, and the pointer need not be aligned
 * (a colour store may land on the slot's own pointer word, and the next store then follows the changed pointer), so no primitive struct is formed
 * here: the byte lvalue is always defined, and a char store forces the reload of the slot word as the asm does. */
#define MOJI_PB(w, off) (PS1_P(u8, (w))[(off)])

/* Builds the primitives of a window background in the primitive buffer (scratchpad +0x70 is its write pointer): two 0x18-byte flat quads (+0x98, +0x9C;
 * code 0x28 with the semi-transparent bit, the colour entry `colour` of the table at D_80097F6C) and four 0x24-byte gradient quads (+0xA0..+0xAC; code
 * 0x38, the intensities 4 per quad from the table at D_80097F78). */
void Moji_build_window_prims(MojiSlot *slot, s32 colour) {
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
INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", Moji_build_window_prims);
#endif

extern u32 D_8008AF24[]; /* the six decimal places, 100000 down to 1 */
extern u8 D_8008AF3C[];  /* the blank glyph of a leading zero, by mode */
extern u8 Moji_digit_glyphs[];  /* glyph per digit */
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
            *p = Moji_digit_glyphs[digit];
            D_800986F0 = written;
        } else {
            *p = D_8008AF3C[mode];
        }
        value = value % *place;
        place++;
        p++;
    } while (place < D_8008AF24 + 6);
    D_800986F0 = 0;
    PS1_P(u8, dst)[6] = Moji_digit_glyphs[0];
}

/* Converts a 30 Hz frame count to five timer glyphs, written in this order: out[6] the frame within
 * the tenth ((frames % 3) * 3), out[5] the tenths, out[3] and out[2] the seconds' units and tens, out[0] the minutes' units. The one
 * local idx holds each table index in turn, each fully used before the next (mainrule1 ruling, 2026-11-02). */
void Timer_write_glyphs(u32 frames, u8 *out) {
    u32 idx;

    /* PS1-layout: the glyph positions are +6, +5, +3, +2, +0 of a text buffer. */
    idx = (frames % 3) * 3;
    out[6] = Moji_digit_glyphs[idx];
    idx = (frames % 30) / 3;
    out[5] = Moji_digit_glyphs[idx];
    idx = (frames / 30) % 10;
    out[3] = Moji_digit_glyphs[idx];
    idx = ((frames / 30) % 60) / 10;
    out[2] = Moji_digit_glyphs[idx];
    idx = ((frames / 30) / 60) % 10;
    out[0] = Moji_digit_glyphs[idx];
}

/* Writes tens and units glyphs for a value below 100.
 * Moji_draw_CD_write_number_glyphs supplies the two-byte text field.
 * Glyph 0x4F replaces a leading zero in that field. */
void Moji_write_two_digits(u32 value, u8 *glyphs) {
    glyphs[0] = Moji_digit_glyphs[value / 10]; /* PS1-layout: the two-byte output */
    glyphs[1] = Moji_digit_glyphs[value % 10]; /* PS1-layout */
    if (glyphs[0] == Moji_digit_glyphs[0]) { /* PS1-layout */
        glyphs[0] = 0x4F; /* PS1-layout */
    }
}

extern u16 Moji_message_row_bases[];
/* Start the message selected by the table row and mode. Modes 0 and 1
 * preload the byte or word substitution value and use the next two
 * text entries. Mode 2 uses the base entry.
 * NEEDED: signed mode adds a range test and grows 200 B to 212 B. */
void Moji_start_row_message(s32 text_row, u32 mode, u32 value, s32 window) {
    switch (mode) {
    case 0:
        Moji_call_index = value;
        func_8005382C(window, D_8008CACC[Moji_message_row_bases[text_row] + 1], 0xFF);
        break;
    case 1:
        D_80098AF4 = value;
        func_8005382C(window, D_8008CACC[Moji_message_row_bases[text_row] + 2], 0xFF);
        break;
    case 2:
        func_8005382C(window, D_8008CACC[Moji_message_row_bases[text_row]], 0xFF);
        break;
    }
}

/* Sets the byte Moji_call_index, the index into Moji_call_texts of the text that the call opcodes (Moji_cmd_C1_call, Moji_draw_C1_call,
 * Moji_draw_C7_call, Moji_cmd_call_selected) jump to. Start_down_menu_step and the st05 / st08 stage scripts set it before a message. */
void Moji_set_call_index(s32 value) {
    Moji_call_index = value;
}


/* Sets the price word D_80098AF4 for the message text: opcodes C8 / D2 add it to or take it off the Zenny, and the
 * number draw shows it. The SUPPORT screen's weapon steps and the stage shops (st05, st06) set it. */
void Moji_set_price(s32 value) {
    D_80098AF4 = value;
}

/* Sets the word Moji_timer_value that Moji_draw_CD_write_number_glyphs writes as a timer for number kind 0 (Timer_write_glyphs).
 * The st05 / st08 trials set it. */
void Moji_set_timer_value(s32 value) {
    Moji_timer_value = value;
}

/* Sets the word Moji_number_value that Moji_draw_CD_write_number_glyphs writes as two digits for number kind 3. Set by st08. */
void Moji_set_number_value(s32 value) {
    Moji_number_value[0] = value;
}


/* Stores the message parameter byte D_800989D4 for the next text: Moji_cmd_CC_copy_name_glyphs and Moji_cmd_CE_name_entry read it as
 * the name row, Moji_cmd_D1_patch_weapon_text and Moji_cmd_D4_call_by_weapon_row as the weapon bank, the DC / DD list commands as the
 * entry count. The callers set it just before they request a message (st05, st08, the support shop). */
void Moji_set_text_param(s32 value) {
    D_800989D4 = value;
}

/* The HUD block: six 0x24-byte records (Hud_step); D_800BBD9C is record 1. */
typedef struct {
    u8 flags; /* bit 0 = update, bit 1 = draw */
    u8 pad1[7];
    s8 frame;    /* 0x08: record 0: the blink frame, 0..11 (Hud_draw_life_gauge) */
    s8 steps;    /* 0x09: record 0: the steps left of the gauge's open/close animation */
    u8 padA[2];
    u8 blink;    /* 0x0C: record 0: draw the blink sprite (1: once) */
    u8 gauge;    /* 0x0D: record 0: the gauge state: 0 closed, 1 open, 2 opening, 3 closing */
    u8 own_pos; /* set: the draw routines use x, y; clear: their default place */
    u8 close_inhibit; /* 0x0F: Hud_life_gauge_close leaves the gauge open when this byte is 1. */
    u8 pad10[4];
    s16 x, y;
    u8 pad3[4];
    s16 count0, count1; /* the first record's two countdowns */
    u8 pad4[4];
} HudRec;
PS1_LAYOUT(HudRec, 0x24);
/* The same 0x24 bytes as the rows that Hud_row_take takes (2..4) and Hud_row5_setup sets up (5) write them. */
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
extern Hud Hud_work[]; /* one block; an incomplete array keeps the absolute addressing and passes it as an address */
extern u8 D_800BBD9C[]; /* extent unknown; an incomplete array preserves absolute addressing */
extern s32 D_80098AF0, D_8009800C, D_80098008, D_8009801C;

/* Resets the six HUD records when the title task starts and enables its first
 * two records. Sets the HUD step to 5 and clears the other counters and the
 * first byte of Scene_work. */
void Hud_reset_work(void) {
    Memory_range_zero((u8 *)Hud_work, (u8 *)Hud_work + 0xD4); /* PS1-layout: a 0xD8-byte state block */
    Hud_work[0].rec[0].flags = 3;
    D_800BBD9C[0] = 3;
    D_80098AF0 = 0;
    D_8009800C = 5;
    D_800C4C48[0] = 0;
    D_80098008 = 0;
    D_8009801C = 0;
}

extern u32 D_80098B18;

extern s32 D_80098010, D_80098014, D_80098018;
extern s8 D_800B5321[];

/* Record i of the HUD block Hud_work and its fields. */
#define HREC(i) (&Hud_work[0].rec[i])
#define H_VIS(i) (HREC(i)->own_pos)
#define H_X(i) (HREC(i)->x)
#define H_Y(i) (HREC(i)->y)

/* Sets the six records' x positions during a slide: record 1 at 0x118 + a, 2..4 at 0x120 + a, record 0 at 8 - a, record 5 at -a (a = the
 * step), D_80098014 follows record 0. */
#define HUD_SLIDE(off)            \
    H_X(0) = 8 - (off);           \
    H_X(1) = (off) + 0x118;       \
    H_X(2) = (off) + 0x120;       \
    H_X(3) = (off) + 0x120;       \
    H_X(4) = (off) + 0x120;       \
    H_X(5) = -(off);              \
    D_80098014 = 8 - (off)

/* The HUD's slide-out / slide-in state machine (D_8009800C). 0 (and 6 and beyond) gives the six records their own positions (+0xE set) at their
 * resting places and starts the slide out; 1 moves them off the screen, 8 pixels a step for 10 steps (records 0 and 5 to the left, 1..4 to the
 * right), then 2; 2 holds them there and returns at once; 3 sets the off-screen positions and starts the slide in; 4 moves them back over 10
 * steps, then 5; 5 clears the +0xE bytes (the draw routines use their default places) and D_8009801C. A change of the scene byte D_800C4C48
 * restarts it: at 3 (slide in) when the old value D_80098008 was nonzero, else at 0 (slide out). Counts the two first-record countdowns down,
 * clears D_80098B18, then (not in state 2) runs the update / draw routines of the records that ask for them (record 1's draw only while
 * D_800B5321 is nonzero). */
/* Native fixture: src/pc/functest/Hud_step.c. */
/* FAKEMATCH(parked-const, edited body): case 3 holds record 0's off-screen x (-0x48) in the local `x0` for its two stores, as the original keeps it in one register (devicelint D4; parked constants refused 2026-11-01). */
void Hud_step(void) {
    s32 offset, x0;
    u32 i;

    Hud_weapon_charge_dispatch((u8 *)HREC(1));
    if (Hud_work[0].rec[0].count0 > 0) {
        Hud_work[0].rec[0].count0 -= 1;
    }
    if (Hud_work[0].rec[0].count1 > 0) {
        Hud_work[0].rec[0].count1 -= 1;
    }
    D_80098B18 = 0;
    if (D_80098008 != Scene_work.f00) { /* NEEDED: `Scene_work.f00` is read again below, as the original does: a local for it changes 53 differing lines, size 1128 -> 1120 B */
        if (D_80098008 != 0) {
            D_8009800C = 3;
        } else {
            D_8009800C = 0;
        }
    }
    D_80098008 = Scene_work.f00;
    switch (D_8009800C) {
    case 0:
    default:
        D_80098010 = 10;
        D_8009800C = 1;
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
        H_X(2) = 0x120;
        H_Y(2) = 0x10;
        H_X(3) = 0x120;
        H_Y(3) = 0x10;
        H_X(4) = 0x120;
        H_Y(4) = 0x10;
        H_X(5) = 0;
        H_Y(5) = 0x18;
        D_80098014 = 8;
        D_80098018 = 0x60;
        D_8009801C = 1;
        break;
    case 1:
        if (D_80098010-- != 0) {
            offset = (10 - D_80098010) * 8;
            HUD_SLIDE(offset);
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
        x0 = -0x48; /* record 0's off-screen x (8 - 0x50), also kept in D_80098014 below */
        H_X(0) = x0;
        H_Y(0) = 0x88;
        H_X(1) = 0x168;
        H_Y(1) = 0xBE;
        H_X(2) = 0x170;
        H_Y(2) = 0x10;
        H_X(3) = 0x170;
        H_Y(3) = 0x10;
        H_X(4) = 0x170;
        H_Y(4) = 0x10;
        H_X(5) = -0x50;
        H_Y(5) = 0x18;
        D_80098014 = x0;
        break;
    case 4:
        if (D_80098010-- != 0) {
            offset = D_80098010 * 8;
            HUD_SLIDE(offset);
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
        Hud_life_gauge_dispatch((u8 *)HREC(0));
    }
    if (HREC(0)->flags & 2) {
        Hud_draw_life_gauge((u8 *)HREC(0));
    }
    if (D_800B5321[0] != 0 && (HREC(1)->flags & 2)) {
        Hud_draw_weapon_gauge((u8 *)HREC(1));
    }
    for (i = 0; i < 3; i++) {
        if (Hud_work[0].rec[2 + i].flags & 1) {
            Hud_row_update((u8 *)&Hud_work[0].rec[2 + i]);
        }
        if (Hud_work[0].rec[2 + i].flags & 2) {
            Hud_draw_object_bar((u8 *)&Hud_work[0].rec[2 + i]);
        }
    }
    if (HREC(5)->flags & 2) {
        Hud_draw_stage_health_bar((u8 *)HREC(5));
    }
}

#undef HREC
#undef H_VIS
#undef H_X
#undef H_Y
#undef HUD_SLIDE

extern u32 Hud_life_gauge_handlers[]; /* handler table, indexed by the record's state byte (+4) (C1 code addresses) */
typedef void RecFn(u8 *);

/* Dispatches the life gauge's update by the record's mode byte at +4.
 * The HUD frame update calls this when record 0's update bit is set. */
void Hud_life_gauge_dispatch(u8 *gauge_record) {
    PS1_FN(RecFn, Hud_life_gauge_handlers[gauge_record[4]])(gauge_record); /* PS1-layout: gauge mode at +4 */
}

/* Idle timer of the actor record rec (menu cursor): while its flag byte +0xF is clear and its kind (+0xD) is 1 or 2, counts the frames (u16 at
 * +0x18), the frames the control is held (+0xA, reset when the byte +0xC is 0) and the frames Player_work's two position pairs stay equal
 * (+0xB); past 0x96 frames, 0x5A frames still, or 0x3C of both, it runs Hud_life_gauge_close (which takes no argument). */
void Hud_life_gauge_check_idle(u8 *rec) {
    PL_WORK *player;

    if (rec[0xF] == 0) {
        player = (PL_WORK *)D_800B51B0;
        if ((u32)(rec[0xD] - 1) < 2) {
            *(u16 *)(rec + 0x18) += 1; /* PS1-layout */
            if (rec[0xC] != 0) {
                rec[0xA]++;
            } else {
                rec[0xA] = 0;
            }
            if (player->pos.x == player->pos2.x && player->pos.y == player->pos2.y && player->pos.z == player->pos2.z) {
                rec[0xB]++;
            } else {
                rec[0xB] = 0;
            }
        }
        if (*(s16 *)(rec + 0x18) >= 0x96 || (s8)rec[0xB] >= 0x5A || ((s8)rec[0xA] >= 0x3C && (s8)rec[0xB] >= 0x3C)) {
            Hud_life_gauge_close();
        }
    }
}

/* Mode 1 of the life gauge's handler table Hud_life_gauge_handlers (Hud_life_gauge_dispatch): does nothing. */
void Hud_life_gauge_mode1_nop(u8 *rec) {
}

/* Mode 2 of the life gauge's handler table Hud_life_gauge_handlers (Hud_life_gauge_dispatch): does nothing. */
void Hud_life_gauge_mode2_nop(u8 *rec) {
}

extern u32 Hud_weapon_charge_handlers[]; /* handler table, indexed by the record's state byte (+4) (C1 code addresses) */

/* Updates weapon charge from the HUD frame handler.
 * Byte +4 selects the update for HUD record 1 from Hud_weapon_charge_handlers. */
void Hud_weapon_charge_dispatch(u8 *gauge_record) {
    PS1_FN(RecFn, Hud_weapon_charge_handlers[gauge_record[4]])(gauge_record); /* PS1-layout: HUD mode at +4. */
}

extern s8 D_800B5321[]; /* Player_work + 0x171, the symbol the original reaches it by (lui-addressed, so []) */
extern s16 D_800B56B2[]; /* a player-work halfword (outside the gp window: [] keeps lui addressing) */

/* MATCHING (m7-swfix20; was FUNCTIONAL, 37 differing lines in place, 236 vs 212 B): Player_work held in one PL_WORK pointer local (the
 * original reaches +0x171 from it at the store, not from a separate address), `step` an s32 (an s16
 * re-narrows it), and the store's index shifted (`<< 3`: `* 8` swaps the operands of its addu, 1 differing line). Equivalence test
 * src/pc/functest/Weapon_refill_normal_row_one.c (kept). */
/* Restores charge to its configured limit while normal weapon row 1 is selected.
 * Counts the interval in HUD record byte +0xF and applies the minimum-charge
 * threshold before refilling. Upgrade tier 7 refills without the delay. */
void Weapon_refill_normal_row_one(u8 *gauge_record) {
    PL_WORK *pl = (PL_WORK *)D_800B51B0;
    s32 max_charge;
    s32 interval;
    s32 weapon_row;

    max_charge = Weapon_get_slot_max_charge((u8 *)pl, 1);
    weapon_row = D_800B5321[0];
    interval = -(*((s8 *)pl + weapon_row * 8 + 0x4F5) != 7) & 0x11; /* PS1-layout: per-player bytes 8 apart */
    if (weapon_row == 1) {
        if (D_800B56B2[0] == 0) {
            if (max_charge < 2) {
                return;
            }
        } else if (max_charge <= 0) {
            return;
        }
        gauge_record[0xF]++; /* PS1-layout */
        if (gauge_record[0xF] >= interval) { /* PS1-layout */
            gauge_record[0xF] = 0; /* PS1-layout */
            *(s16 *)((u8 *)pl + ((u32)(s32)pl->f171 << 3) + 0x4FA) = max_charge; /* PS1-layout: per-player halfwords 8 apart */
        }
    }
}

typedef void HudRowFn(u8 *row);
extern u32 Hud_row_handlers[]; /* per kind (byte +4 of a HUD record): PS1 code address of its update routine; the table holds one entry (kind 0: Hud_row_update_nop), the data after it is another table */

/* The update of a HUD record (called by Hud_step for the records 2..4 with bit 0 of the first byte set): hands the record to the routine that its byte +4 names in Hud_row_handlers (only kind 0 exists). */
void Hud_row_update(u8 *rec) {
    PS1_FN(HudRowFn, Hud_row_handlers[rec[4]])(rec); /* PS1-layout: the kind byte +4 */
}

/* Does nothing (the entry of Hud_row_handlers, called through HudRowFn with the record, which it ignores). */
void Hud_row_update_nop(u8 *unused_row) {
    (void)unused_row;
}

void Hud_draw_sprite(u8 *rec, s32 x, s32 y, u32 size);

extern u8 Hud_life_blink_frames[], Hud_life_gauge_mode2_sets[], Hud_life_gauge_mode3_sets[]; /* per frame / per step index tables */
typedef struct {
    u8 r, g, b, code; /* 0x00: the colour and GPU command word, copied whole to the primitive's +4 */
    s16 offx, offy;   /* 0x04: the on-screen offset added to (x, y) */
    u16 size;         /* 0x08: the width (also the size word handed with the sprite) */
    s16 h;            /* 0x0A: the height */
    u8 u, v;          /* 0x0C: the texture position */
    u16 clut;         /* 0x0E */
    u8 b10[2];        /* 0x10: not read by the draw */
    u16 tpage;        /* 0x12 */
} HudSprite; /* a sprite record (0x14 bytes) */
PS1_LAYOUT(HudSprite, 0x14);
typedef struct {
    HudSprite spr[5];
} HudGaugeBlk; /* a gauge block: five sprite records (100 bytes) */
extern HudGaugeBlk Hud_life_gauge_sprite_sets[];
extern u8 Hud_life_blink_sprites[], Hud_life_full_segment_sprite[], Hud_life_partial_segment_sprite[]; /* sprite records (PS1-layout, 0x14 bytes each; the gauge blocks are 5 of them, 100 bytes apart) */

/* Draw the life gauge for the HUD record. Update the blink and gauge animation, then draw
 * the frame at the height implied by maximum life and fill it in 16-unit segments. */
void Hud_draw_life_gauge(u8 *obj) {
    HudRec *rec = (HudRec *)obj;
    s32 x, y, sprite_set, gauge_height, gauge_top_y, full_segments, partial_segment, i;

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
        Hud_draw_sprite(Hud_life_blink_sprites + Hud_life_blink_frames[rec->frame] * 20, x, y, 0);
    }
    if (rec->blink == 1) {
        rec->blink = 0;
    }
    switch (rec->gauge) {
    case 0:
    default:
        sprite_set = 0;
        break;
    case 1:
        sprite_set = 4;
        break;
    case 2:
        sprite_set = Hud_life_gauge_mode2_sets[rec->steps];
        if (--rec->steps == 0) {
            rec->gauge = 1;
        }
        break;
    case 3:
        sprite_set = Hud_life_gauge_mode3_sets[rec->steps];
        if (--rec->steps == 0) {
            rec->gauge = 0;
        }
        break;
    }
    gauge_height = ((s16)D_800B5260[0] >> 4) * 5 - 10;
    gauge_top_y = (s16)(y - gauge_height); /* NEEDED: the asm sign-extends the difference (without the cast: 42 differing lines, 824 -> 816 B) */
    Hud_draw_sprite((u8 *)&Hud_life_gauge_sprite_sets[sprite_set].spr[0], (s16)x, gauge_top_y, 0);
    Hud_draw_sprite((u8 *)&Hud_life_gauge_sprite_sets[sprite_set].spr[2], (s16)x, (s16)y, 0);
    Hud_draw_sprite((u8 *)&Hud_life_gauge_sprite_sets[sprite_set].spr[1], (s16)x, gauge_top_y, (u16)(Hud_life_gauge_sprite_sets[sprite_set].spr[1].size | ((u32)gauge_height << 8)));
    Hud_draw_sprite((u8 *)&Hud_life_gauge_sprite_sets[sprite_set].spr[3], (s16)x, (s16)y, 0);
    if (D_800B521E[0] > 0) {
        full_segments = D_800B521E[0] >> 4;
        partial_segment = D_800B521E[0] - full_segments * 16;
        for (i = 0; (u32)i < (u32)full_segments; i++) {
            Hud_draw_sprite(Hud_life_full_segment_sprite, (s16)x, (s16)(y - i * 5), 0);
        }
        if (partial_segment != 0) {
            Hud_draw_sprite(Hud_life_partial_segment_sprite, x, (s16)(y - full_segments * 5), 0);
        }
    }
    Hud_draw_sprite((u8 *)&Hud_life_gauge_sprite_sets[sprite_set].spr[4], x, (s16)(y - gauge_height), (((gauge_height + 0x10) << 8) | 0x10) & 0xFF10);
}

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked by the native test src/pc/functest/Hud_draw_weapon_gauge.c (pc_functest, through the production Hud_draw_sprite). Matching: 64 differing lines (address-resolved, docs/hard/hard-m7-frc3.md) at 504 vs 520 bytes with the original 0x38 frame (m7-frc3: a 25 minute farm permuter run from 1480 reached 790 only with a narrow `short` copy of x, a refused form; docs/hard/hard-m7-frc3.md); the asm keeps a second copy of x in s3 for every call but the last and the player block's address in s0 across the first call, which no form tried reproduced. */
extern u32 D_80089EAC[]; /* table of addresses of s16 arrays (C1); extent unknown */
extern u8 D_80089A8C[]; /* 12-byte records, the shift at +0 */
extern u8 D_8008D610[], D_8008D624[], D_8008D638[], D_8008D660[], D_8008D674[]; /* sprite records (PS1-layout, 0x14 bytes each) */
extern u16 D_8008D640[], D_8008D668[];

/* The twin of Hud_draw_life_gauge for a second gauge of the HUD record `rec` (+0xE set: the position is at +0x14, +0x16, else (0x118, 0xBE); +0xD set: +0x1A is
 * added to y): sets bit 1 of D_80098B18, draws D_8008D610, then, from Player_work (+0x170 selects the record,
 * its byte +0x4F5 the entry of D_80089EAC's table, its halfword +0x4FA the second quantity) the filled part of the bar: D_8008D638 and its successor for the
 * remainder, D_8008D660 for the value, D_8008D674 when the entry is 0x7FFF; and D_8008D624 at the end. */
void Hud_draw_weapon_gauge(u8 *rec) {
    s32 unused[2]; /* Original sibling: Start_weapon_charge_draw (same file, the same 0x38 frame) leaves exactly sp+0x10..0x17 unused,
                    * this function's slot; the twin Hud_draw_life_gauge leaves it unused too. */
    s32 x, y, h, v, x2;
    s32 i, r, t, sh;
    u8 *p;
    PL_WORK *pl = (PL_WORK *)D_800B51B0;
    s32 top;
    extern u32 D_80098B18;

    D_80098B18 |= 2;
    x = 0x118;
    if (rec[0xE] != 0) { /* PS1-layout */
        x = *(s16 *)(rec + 0x14); /* PS1-layout */
        y = *(s16 *)(rec + 0x16); /* PS1-layout */
    } else {
        y = 0xBE;
    }
    h = 0;
    if (rec[0xD] != 0) { /* PS1-layout */
        h = *(s16 *)(rec + 0x1A); /* PS1-layout */
    }
    x2 = x;
    Hud_draw_sprite(D_8008D610, x2, y, 0);
    i = pl->f170;
    p = (u8 *)pl + i * 8; /* PS1-layout: per-player bytes 8 apart */
    v = PS1_P(s16, D_80089EAC[i])[(s8)p[0x4F5] * 4 + 1];
    sh = D_80089A8C[i * 12];
    t = *(s16 *)(p + 0x4FA) - 1;
    r = (s32)((u32)(t + ((1 << sh) >> 16)) << 16) >> sh;
    if (v == 0x7FFF) {
        Hud_draw_sprite(D_8008D674, x2, (s16)(y + h), 0);
    } else {
        v = (s32)((u32)v << 16) >> sh;
        if (r != 0) {
            top = (y + h) - r;
            Hud_draw_sprite(D_8008D638, x2, (s16)(top + 1), (u16)(D_8008D640[0] | ((u32)(r - 1) << 8)));
            Hud_draw_sprite(D_8008D638 + 0x14, x2, (s16)top, 0);
        }
        Hud_draw_sprite(D_8008D660, x2, (s16)((y + h) - v), (u16)(D_8008D668[0] | ((u32)v << 8)));
    }
    Hud_draw_sprite(D_8008D624, x, (s16)((y + h) - v), 0);
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_800485E4", Hud_draw_weapon_gauge);
#endif

extern u8 Hud_object_bar_sprite_sets[], D_8008D6BA[], D_8008D6CE[], D_8008D6E2[]; /* sprite records (PS1-layout, 0x14 bytes each; 5 per block, 100 bytes a block) and the 16-bit words after them */
void Hud_draw_sprite_coloured(u8 *rec, s32 x, s32 y, u32 size, u32 extra);

/* Draw the HUD bar for the object linked by this record. Read the two
 * halfwords from the linked object, scale to bar units and draw the outline
 * and fill at the default position or the offsets provided by the record. */
void Hud_draw_object_bar(u8 *rec) {
    s32 capacity, mask, x, y, unit_shift, sprite_block, units, filled, left, screen_y;
    s32 sprite_offset;
    u8 *capacity_ptr;

    /* PS1-layout: the HUD record rec as bytes: +0xC scale and block, +0xD and +0xE flags, +0x10 word, +0x14..+0x1A halfwords, +0x20 object address */
    capacity_ptr = PS1_P(u8, *(u32 *)(rec + 0x20)) + 0x6E; /* PS1-layout */
    D_80098B18 |= 4;
    capacity = *(s16 *)capacity_ptr;
    unit_shift = rec[0xC] >> 4; /* PS1-layout */
    mask = (1 << unit_shift) - 1;
    if (capacity > 0) {
        units = (u32)(capacity + mask) >> unit_shift;
    } else {
        units = 0;
    }
    filled = *(s16 *)(PS1_P(u8, *(u32 *)(rec + 0x20)) + 0xB0) >> unit_shift; /* PS1-layout */
    sprite_block = rec[0xC] & 0xF; /* PS1-layout */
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
    sprite_offset = sprite_block * 100;
    screen_y = (s16)y; /* Needed: removing the cast differs by 13 lines and reduces 512 B to 504 B. */
    Hud_draw_sprite(Hud_object_bar_sprite_sets + sprite_offset, (s16)x, screen_y, 0);
    left = (s16)(x - filled); /* Needed: removing the cast differs by 11 lines and reduces 512 B to 504 B. */
    Hud_draw_sprite(Hud_object_bar_sprite_sets + 0x14 + sprite_offset, left, screen_y, 0);
    if (units > 0) {
        Hud_draw_sprite_coloured(Hud_object_bar_sprite_sets + 0x3C + sprite_offset, (s16)(x - units + 1), screen_y, (u16)((*(u16 *)(D_8008D6CE + sprite_offset) << 8) | units), *(u32 *)(rec + 0x10)); /* PS1-layout */
        Hud_draw_sprite_coloured(Hud_object_bar_sprite_sets + 0x50 + sprite_offset, (s16)(x - units), screen_y, ((*(u16 *)(D_8008D6E2 + sprite_offset) << 8) | 1) & 0xFF01, *(u32 *)(rec + 0x10)); /* PS1-layout */
    }
    Hud_draw_sprite(Hud_object_bar_sprite_sets + 0x28 + sprite_offset, left, screen_y, (u16)((*(u16 *)(D_8008D6BA + sprite_offset) << 8) | filled));
}

extern u8 Hud_stage_health_sprites[];
extern u16 Hud_stage_bar_track_height[], Hud_stage_bar_fill_height[], Hud_stage_bar_tip_height[];
extern s16 D_800C1B6C[], D_800C1B6E[];

/* Draws the HUD bar for stage health using record 5. Round up the scaled
 * current health for the two markers and use the maximum for the bar width.
 * The record can override the anchor and apply an offset. */
void Hud_draw_stage_health_bar(u8 *row) {
    s32 health, rounding_mask, x, y, scale_shift, health_width, bar_width, draw_y;

    D_80098B18 |= 4;
    scale_shift = row[0xC]; /* PS1-layout */
    rounding_mask = (1 << scale_shift) - 1;
    health = D_800C1B6C[0];
    if (health > 0) {
        health_width = (u32)(health + rounding_mask) >> scale_shift;
    } else {
        health_width = 0;
    }
    bar_width = D_800C1B6E[0] >> scale_shift;
    if (row[0xE] != 0) { /* PS1-layout */
        x = *(s16 *)(row + 0x14); /* PS1-layout */
        y = *(s16 *)(row + 0x16); /* PS1-layout */
    } else {
        x = 0;
        y = 0x18;
    }
    if (row[0xD] != 0) { /* PS1-layout */
        x += *(s16 *)(row + 0x18); /* PS1-layout */
        y += *(s16 *)(row + 0x1A); /* PS1-layout */
    }
    draw_y = (s16)y; /* codegen: the cast is needed: without it 10 differing lines, 412 -> 404 B */
    Hud_draw_sprite(Hud_stage_health_sprites, (s16)x, draw_y, 0);
    Hud_draw_sprite(Hud_stage_health_sprites + 0x14, (s16)(x + bar_width), draw_y, 0);
    if (health_width > 0) {
        Hud_draw_sprite(Hud_stage_health_sprites + 0x3C, (s16)(x - 1), draw_y, (u16)((Hud_stage_bar_fill_height[0] << 8) | health_width));
        Hud_draw_sprite(Hud_stage_health_sprites + 0x50, (s16)(x + health_width - 1), draw_y, ((Hud_stage_bar_tip_height[0] << 8) | 1) & 0xFF01);
    }
    Hud_draw_sprite(Hud_stage_health_sprites + 0x28, (s16)x, draw_y, (u16)((Hud_stage_bar_track_height[0] << 8) | bar_width));
}

/* Draws the 20-byte sprite record as a textured quad at (x, y) plus the record's offsets.
 * The low byte of size overrides the screen width, and bits 8–15 override the height.
 * If both bytes are zero, use the record's dimensions. Texture coordinates always use
 * the record's dimensions. Links the quad into the display buffer's ordering table. */
/* FAKEMATCH(ps1-split, edited body): the record's colour word and its u/v/clut word are copied whole (one lw and one sw each), through PS1_GET/SET_BYTE_QUAD_WORD and PS1_GET/SET_BYTE_BYTE_HALF_WORD, and the tag word through PS1_SET_TAG_WORD (user 2026-11-19, R1) */
void Hud_draw_sprite(u8 *rec, s32 x, s32 y, u32 size) {
    HudSprite *spr = (HudSprite *)rec;
    s32 offx = spr->offx;
    s32 offy = spr->offy;
    s32 tw = (s16)spr->size; /* the width halfword read signed (without the cast: 1 differing line) */
    s32 th = spr->h;
    s32 width, height;
    POLY_FT4 *p;
    s32 x0, y0, x1, y1;
    u32 *cursor;
    u32 u, v;

    if ((size & 0xFFFF) != 0) {
        width = size & 0xFF; /* the low byte (without the mask: 1 differing line) */
        height = (size & 0xFFFF) >> 8;
    } else {
        width = tw;
        height = th;
    }
    u = spr->u;
    v = spr->v; /* the split macro below names spr->v as a field; its PS1 arm reads the word at &spr->u, so a cached local there changes no PS1 code */
    cursor = MEMMAP_PTR(SCRATCHPAD(0x70)); /* the primitive cursor word */
    p = PS1_P(POLY_FT4, *cursor);
    *cursor = PS1_A(p + 1);
    PS1_SET_TAG_WORD(p->tag, 0x09000000); /* tag: 9 words, no link yet */
    PS1_SET_BYTE_QUAD_WORD(p->r0, p->g0, p->b0, p->code, PS1_GET_BYTE_QUAD_WORD(spr->r, spr->g, spr->b, spr->code));
    PS1_SET_BYTE_BYTE_HALF_WORD(p->u0, p->v0, p->clut, PS1_GET_BYTE_BYTE_HALF_WORD(spr->u, spr->v, spr->clut));
    x0 = x + offx;
    y0 = y + offy;
    x1 = x0 + width;
    y1 = y0 + height;
    p->tpage = spr->tpage;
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
    addPrim(&PS1_P(DispBuf, D_80098934)->ot, p);
}

/* Draws the 2D sprite record `rec` like Hud_draw_sprite (a POLY_FT4 at the offset (x, y), `size` overriding the on-screen size), but with the colour word `extra`
 * (its low 24 bits: red, green, blue) instead of the record's own. Hud_draw_sprite's plain statement order (m7-frc3), with no carry temp (user 2026-11-27, m7-mainq1). */
/* FAKEMATCH(ps1-split, edited body): the colour word and the record's u/v/clut word are stored whole (one sw each, the second from one lw), through PS1_SET_BYTE_QUAD_WORD and PS1_GET/SET_BYTE_BYTE_HALF_WORD, and the tag word through PS1_SET_TAG_WORD (user 2026-11-19, R1). It stays FAKEMATCH, like Hud_draw_sprite, not plain MATCHING: no plain-MATCHING ruling covers those word stores (2026-11-27, user 2026-11-27 mainq1 Q2 "Keep FAKEMATCH") */
void Hud_draw_sprite_coloured(u8 *rec, s32 x, s32 y, u32 size, u32 extra) {
    HudSprite *spr = (HudSprite *)rec;
    s32 offx = spr->offx;
    s32 offy = spr->offy;
    s32 tw = (s16)spr->size; /* the width halfword read signed, as in Hud_draw_sprite (without the cast: 1 differing line) */
    s32 th = spr->h;
    s32 width, height;
    POLY_FT4 *p;
    s32 x0, y0, x1, y1;
    u32 *cursor;
    u32 u, v;

    if ((size & 0xFFFF) != 0) {
        width = size & 0xFF; /* the low byte (without the mask: 1 differing line) */
        height = (size & 0xFFFF) >> 8;
    } else {
        width = tw;
        height = th;
    }
    u = spr->u;
    v = spr->v;
    cursor = MEMMAP_PTR(SCRATCHPAD(0x70)); /* the primitive cursor word */
    p = PS1_P(POLY_FT4, *cursor);
    *cursor = PS1_A(p + 1);
    PS1_SET_TAG_WORD(p->tag, 0x09000000); /* tag: 9 words, no link yet */
    PS1_SET_BYTE_QUAD_WORD(p->r0, p->g0, p->b0, p->code, (extra & 0xFFFFFF) | 0x2C000000);
    PS1_SET_BYTE_BYTE_HALF_WORD(p->u0, p->v0, p->clut, PS1_GET_BYTE_BYTE_HALF_WORD(spr->u, spr->v, spr->clut));
    x0 = x + offx;
    y0 = y + offy;
    x1 = x0 + width;
    y1 = y0 + height;
    p->tpage = spr->tpage;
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
    addPrim(&PS1_P(DispBuf, D_80098934)->ot, p);
}

extern u8 Hud_life_gauge_blink[]; /* byte +0xC of HUD record 0; [] preserves absolute addressing */

/* Requests the life gauge blink sprite for its next draw.
 * Hud_draw_life_gauge clears state 1 after drawing the sprite. */
void Hud_life_gauge_blink_once(void) {
    Hud_life_gauge_blink[0] = 1;
}

/* Enables the life gauge blink sprite across draws.
 * Hud_draw_life_gauge leaves state 2 set. */
void Hud_life_gauge_blink_hold(void) {
    Hud_life_gauge_blink[0] = 2;
}

/* Stops drawing the life gauge blink sprite by clearing the draw gate. */
void Hud_life_gauge_blink_clear(void) {
    Hud_life_gauge_blink[0] = 0;
}

extern u8 D_800BBD81[], D_800BBD85[]; /* extents unknown; incomplete arrays preserve absolute addressing */

/* Starts the opening animation for a closed life gauge.
 * The hit-reaction HUD helpers call this when they need to show the gauge. */
void Hud_life_gauge_open(void) {
    if (D_800BBD85[0] == 0) {
        D_800BBD85[0] = 2;
        D_800BBD81[0] = 0x1C;
    }
}

extern u8 D_800BBD87[]; /* extent unknown; incomplete array preserves absolute addressing */

/* On the menu cursor idle timeout, closes an open/opening HUD gauge with six animation steps.
 * The HUD record's close_inhibit byte blocks the request when it is 1; makes no calls. */
void Hud_life_gauge_close(void) {
    HudRec* hud = &Hud_work[0].rec[0];
    if (hud->close_inhibit != 1 && (u32)(hud->gauge - 1) < 2) {
        hud->gauge = 3;
        hud->steps = 6;
    }
}

/* Takes the first free HUD row in slots 2–4 and binds it to the object.
 * Sets the usual row fields but preserves the existing word at +0x10.
 * Returns without changing the table when all three rows are taken. */
void Hud_row_take_keep_word(u8 *object, s32 h18, s32 h1A, s32 bC) {
    u32 row_index;

    if ((u32)D_80098AF0 >= 3) {
        return;
    }
    for (row_index = 0; row_index < 3; row_index++) {
        if (Hud_work[0].row[row_index + 2].mode == 0) {
            goto found;
        }
    }
    return;
found:
    Hud_work[0].row[row_index + 2].h18 = h18;
    Hud_work[0].row[row_index + 2].h1A = h1A;
    Hud_work[0].row[row_index + 2].obj = PS1_A(object);
    D_80098AF0 += 1;
    Hud_work[0].row[row_index + 2].mode = 3;
    Hud_work[0].row[row_index + 2].bC = bC;
    Hud_work[0].row[row_index + 2].bD = 1;
}

extern s32 D_800BBDC0[]; /* the words of rows 2..4 (Hud_rows_clear clears them) */

/* Takes a free row of rows 2..4 of the HUD block Hud_work (a row is free while its mode byte is 0; nothing happens when D_80098AF0, the count of rows
 * taken, is 3 or more, or when no row is free): counts it (D_80098AF0 + 1), sets the row's mode to 3, its bytes +0xD to 1 and +0xC to bC, its halfwords
 * +0x18 / +0x1A to h18 / h1A, its word +0x10 to w10 and its word +0x20 to the address of obj (an object; the callers are the stage overlays' spawn
 * code). Hud_rows_clear clears the table; what the rows are in the game is not known. The word +0x10 is stored through the rows' word view D_800BBDC0, as
 * Hud_rows_clear writes it: as Hud_work[0].row[i + 2].w10, cc1 addresses it from the loop's row offset like the other fields (25 differing lines, 184
 * against 200 B; m7-swfix24). */
void Hud_row_take(u8 *obj, s32 h18, s32 h1A, s32 bC, s32 w10) {
    u32 i;

    if ((u32)D_80098AF0 >= 3) {
        return;
    }
    for (i = 0; i < 3; i++) {
        if (Hud_work[0].row[i + 2].mode == 0) {
            goto found;
        }
    }
    return;
found:
    Hud_work[0].row[i + 2].h18 = h18;
    Hud_work[0].row[i + 2].h1A = h1A;
    D_80098AF0 += 1;
    Hud_work[0].row[i + 2].mode = 3;
    Hud_work[0].row[i + 2].bD = 1;
    Hud_work[0].row[i + 2].bC = bC;
    D_800BBDC0[i * 9 + 4] = w10;
    Hud_work[0].row[i + 2].obj = PS1_A(obj);
}

/* Finds the first active HUD row for the supplied object in slots 2..4.
 * Decrements its count and clears its 32-byte payload, keeping the object word. */
/* The asm keeps the row offset (initially 0x48) and the count of examined rows
 * in separate registers; stop after three rows. The found label preserves its
 * out-of-loop clear. The seven registered ps1-split word clears (2026-11-19) and one
 * PS1_SET_HALF_PAIR (2026-11-08) preserve PS1 word widths and write declared fields on PC. */
/* FAKEMATCH(ps1-split, edited body): seven registered ps1-split word clears (2026-11-19) and one PS1_SET_HALF_PAIR (2026-11-08); hand-written access-width casts refused 2026-11-19. */
void Hud_row_remove_object(void *object) {
    s32 row_index;
    u32 scanned;
    for (row_index = 2, scanned = 0; scanned < 3; row_index++, scanned++) {
        if (Hud_work[0].row[row_index].mode != 0 && Hud_work[0].row[row_index].obj == PS1_A(object)) goto found;
    }
    return;
found:
    {
        D_80098AF0 = (s32)((u32)D_80098AF0 - 1);
        PS1_SET_BYTE_QUAD_WORD(Hud_work[0].row[row_index].mode, Hud_work[0].row[row_index].pad1[0], Hud_work[0].row[row_index].pad1[1], Hud_work[0].row[row_index].pad1[2], 0);
        PS1_SET_BYTE_QUAD_WORD(Hud_work[0].row[row_index].pad1[3], Hud_work[0].row[row_index].pad1[4], Hud_work[0].row[row_index].pad1[5], Hud_work[0].row[row_index].pad1[6], 0);
        PS1_SET_BYTE_QUAD_WORD(Hud_work[0].row[row_index].pad1[7], Hud_work[0].row[row_index].pad1[8], Hud_work[0].row[row_index].pad1[9], Hud_work[0].row[row_index].pad1[10], 0);
        PS1_SET_BYTE_QUAD_WORD(Hud_work[0].row[row_index].bC, Hud_work[0].row[row_index].bD, Hud_work[0].row[row_index].pad2[0], Hud_work[0].row[row_index].pad2[1], 0);
        PS1_SET_WORD_SCALAR(Hud_work[0].row[row_index].w10, 0);
        PS1_SET_BYTE_QUAD_WORD(Hud_work[0].row[row_index].pad3[0], Hud_work[0].row[row_index].pad3[1], Hud_work[0].row[row_index].pad3[2], Hud_work[0].row[row_index].pad3[3], 0);
        PS1_SET_HALF_PAIR(Hud_work[0].row[row_index].h18, Hud_work[0].row[row_index].h1A, 0, 0);
        PS1_SET_BYTE_QUAD_WORD(Hud_work[0].row[row_index].pad4[0], Hud_work[0].row[row_index].pad4[1], Hud_work[0].row[row_index].pad4[2], Hud_work[0].row[row_index].pad4[3], 0);
    }
}

extern s32 D_800BBDC0[];

/* Reset the count of HUD rows taken and clear the first eight words of rows 2..4,
 * keeping their object words. Stage scene entry uses this before taking rows.
 * Codegen: indexing the word view by row_index * 9 keeps the reduced loop. */
void Hud_rows_clear(void) {
    u32 row_index;

    D_80098AF0 = 0;
    for (row_index = 0; row_index < 3; row_index++) {
        D_800BBDC0[row_index * 9 + 0] = 0;
        D_800BBDC0[row_index * 9 + 1] = 0;
        D_800BBDC0[row_index * 9 + 2] = 0;
        D_800BBDC0[row_index * 9 + 3] = 0;
        D_800BBDC0[row_index * 9 + 4] = 0;
        D_800BBDC0[row_index * 9 + 5] = 0;
        D_800BBDC0[row_index * 9 + 6] = 0;
        D_800BBDC0[row_index * 9 + 7] = 0;
    }
}

/* The sixth 0x24-byte row of the Hud_work table of Hud_row_take (mode 3 at +0, a byte at +0xC, 1 at +0xD, two halfwords at +0x18/+0x1A), set up in place by Hud_row5_setup and cleared by
 * Hud_row5_clear, which writes its words +0 ... +0x1C. Separate unsized symbols: a sized one lands in $gp and the original has a lui per store. The word symbols are viewed as bytes/halfwords
 * where Hud_row5_setup stores them. */
extern s32 D_800BBE2C[], D_800BBE30[], D_800BBE34[], D_800BBE38[], D_800BBE3C[], D_800BBE40[], D_800BBE44[], D_800BBE48[];
extern s8 D_800BBE39[];
extern s16 D_800BBE46[];

/* Set up HUD row 5 in mode 3 with the supplied position halfwords and stage
 * value. Set the byte at +0xD to 1. Both stage callers load the value with
 * lbu (st0b Stg_setup_lake_boat_encounter and st17 Stg_spawn_linked_records). */
void Hud_row5_setup(s16 x, s16 y, u8 row_value) {
    *(s8 *)D_800BBE2C = 3;
    *(s16 *)D_800BBE44 = x;
    D_800BBE46[0] = y;
    *(s8 *)D_800BBE38 = row_value;
    D_800BBE39[0] = 1;
}

/* Clear HUD row 5 when a st0b or st17 scene finishes using it. The stores
 * zero the first eight words, including the mode, and keep the object word
 * at +0x20. Hud_row5_setup sets up the same row. */
void Hud_row5_clear(void) {
    D_800BBE2C[0] = 0;
    D_800BBE30[0] = 0;
    D_800BBE34[0] = 0;
    D_800BBE38[0] = 0;
    D_800BBE3C[0] = 0;
    D_800BBE40[0] = 0;
    D_800BBE44[0] = 0;
    D_800BBE48[0] = 0;
}

extern s16 Player_invulnerability_timer[]; /* one halfword; [] preserves absolute addressing */
extern u8 D_800BBD82[], D_800BBD83[]; /* extents unknown; incomplete arrays preserve absolute addressing */
extern s16 D_800BBD90[];

/* The hit reaction checks the life gauge here. Returns 0 during cooldown
 * and 1 while the gauge is active. A nonzero request with the gauge closed
 * or closing calls the opening helper, clears three hit fields and returns 1. */
s32 Hud_check_or_open_life_gauge(s32 request_open) {
    u32 gauge_state;

    if (Player_invulnerability_timer[0] > 0) {
        return 0;
    }
    gauge_state = D_800BBD85[0];
    if (gauge_state == 0 || gauge_state == 3) {
        if (request_open != 0) {
            Hud_life_gauge_open();
            D_800BBD82[0] = 0;
            D_800BBD83[0] = 0;
            D_800BBD90[0] = 0;
            return 1;
        }
        return 0;
    }
    return 1;
}

/* Returns the life gauge close inhibit once the cooldown has elapsed.
 * Player_hit_react uses it as a second check before applying damage. */
s32 Hud_test_inhibit_after_cooldown(void) {
    if (Player_invulnerability_timer[0] > 0) {
        return 0;
    }
    return D_800BBD87[0];
}

/* Reads the life gauge close inhibit independently of the hit cooldown.
 * The START choice list tests this byte before allowing the action. */
s32 Hud_get_life_gauge_close_inhibit(void) {
    return D_800BBD87[0];
}

/* Does nothing. */
void func_8005D96C(void) {
}

/* Does nothing. */
void func_8005D974(void) {
}

extern u8 D_800BBDAB[]; /* extent unknown; incomplete array preserves absolute addressing */

/* Zeroes HUD record 1's refill interval counter when setting up a homing shot.
 * Weapon_refill_normal_row_one uses the same byte at +0xF. */
void Hud_row1_reset_refill_counter(void) {
    D_800BBDAB[0] = 0;
}

/* Opens the life gauge and sets its close inhibit once cooldown expires.
 * Player_hit_react uses this for a depleted gauge or a forced reaction. */
void Hud_hold_life_gauge_open(void) {
    if (Player_invulnerability_timer[0] <= 0) {
        D_800BBD87[0] = 1;
        Hud_life_gauge_open();
    }
}

/* Releases the life gauge's close hold: clears the close-inhibit byte D_800BBD87, then runs Hud_life_gauge_close,
 * which still closes the gauge only when it is open or opening (gauge state 1 or 2). */
void Hud_life_gauge_release_hold(void) {
    *D_800BBD87 = 0;
    Hud_life_gauge_close();
}

/* Restores the player's life to its maximum and releases the hold on the gauge.
 * The first ruin's opening controller calls this when its scene finishes. */
void Player_refill_life(void) {
    PL_WORK *pl = (PL_WORK *)D_800B51B0;

    pl->life = pl->fB0;
    Hud_life_gauge_release_hold();
}

/* Reports whether the life gauge close inhibit is clear. Moji B5 polls it.
 * Moji B4 requests release, which clears the inhibit and starts closing
 * on the first call. The following call can advance the message script. */
s32 Hud_check_life_gauge_release(s32 release) {
    if (release != 0 && D_800BBD87[0] != 0) {
        D_800BBD87[0] = 0;
        D_800BBD85[0] = 3;
        D_800BBD81[0] = 6;
        return 0;
    }
    return D_800BBD87[0] == 0;
}

/* The player's life: the halfword D_800B521E (Player_work + 0x6E; checked for nonnegative life by Scene_start_transition before starting a scene, so it is the life) against its maximum PL_WORK.fB0 (Player_work + 0xB0).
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

/* Checks if the selected special weapon is fully charged.
 * With charge nonzero, adds 16 units up to the table limit before returning.
 * The unlimited-charge entry is always treated as full. */
s32 Weapon_charge_selected_special(s32 charge) {
    s32 max_charge = Weapon_get_slot_max_charge(D_800B51B0, D_800B5322[0]);
    u8 *row;
    s16 current_charge;
    u32 charge_offset = 0x4FA; /* the offset of the halfword in the row, kept out of the address constant (the original adds it after the row address) */

    if (max_charge == 0x7FFF) {
        return 1;
    }
    if (charge != 0) {
        row = D_800B51B0 + Player_row_offset(D_800B5322[0]); /* PS1-layout: weapon charge halfwords 8 bytes apart */
        current_charge = *(s16 *)(row + 0x4FA); /* PS1-layout: charge within the selected row */
        if (current_charge + 0x10 >= max_charge) {
            *(s16 *)(row + 0x4FA) = max_charge; /* PS1-layout: charge within the selected row */
            return 1;
        }
        *(s16 *)(row + 0x4FA) = current_charge + 0x10; /* PS1-layout: charge within the selected row */
        return 0;
    }
    return *(s16 *)(D_800B51B0 + Player_row_offset(D_800B5322[0]) + charge_offset) == max_charge; /* PS1-layout */
}

extern s32 D_800BD3B4[], D_800B7030[], D_800BC9B8[]; /* a 0x280-word buffer ends at D_800BD3B8; extents unknown */

/* Initializes the ruin map visit bitmaps. A new game fills them with
 * all bits set (unvisited). A load copies 0xA00 bytes from save image
 * +0x1280. PS1-layout: the fill starts at the last word of the bitmap. */
void Map_visit_init(s32 restore) {
    s32 *bitmap_word;
    s32 words_left;

    if (restore == 0) {
        s32 fill = -1;

        words_left = 0x27F;
        bitmap_word = &PS1_RAM_REF(s32, D_800BD3B4[0]);
        do {
            *bitmap_word-- = fill;
        } while (--words_left >= 0);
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
extern s32 Map_overlay_flags, Map_overlay_tile_address, Map_overlay_stage_row, Map_overlay_visited_address;

/* Enable the local map when the stage and substage match a table row
 * and a tile-map address is supplied. Save the tile and visited-map
 * addresses and the selected row for the draw step. */
void Map_overlay_select_stage_row(s32 tile_address) {
    s32 row_index;

    Map_overlay_flags = 0;
    if (tile_address == 0) {
        return;
    }
    for (row_index = 0; row_index < 0x40; row_index++) {
        if (D_8008D19C[row_index].stage == 0xFF) {
            return;
        }
        if (D_8008D19C[row_index].stage == Game_stage[0] && D_8008D19C[row_index].sub == Game_stage[1]) {
            Map_overlay_flags = 3;
            Map_overlay_tile_address = tile_address;
            Map_overlay_stage_row = row_index;
            Map_overlay_visited_address = D_8008D19C[row_index].word;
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

/* Clear the nearby map cells' visited bits before drawing the stage marker. */
void Map_step_stage_marker(void) {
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
/* While Map_overlay_flags bit 0 is set, clears the visited bits of the map bitmap Map_overlay_visited_address (row width and height from the stage table's row
 * Map_overlay_stage_row at +2/+3, one bit per cell, rows of `width` bits): for each of the nine offset pairs, the player's cell (position minus the row's
 * origin halfwords, >> 9) plus the pair, if inside the map, gets its bit cleared. */
void Map_clear_near_bits(void) {
    Offs9 dx, dy;
    u32 w, h, x, y;
    s32 cx, cy, row, i, ox, oy;

    dx = *(Offs9 *)D_80098038;
    dy = *(Offs9 *)D_80098044;
    if (Map_overlay_flags & 1) {
        row = Map_overlay_stage_row;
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
                PS1_P(u8, Map_overlay_visited_address)[(s32)(w * y + x) >> 3] &= ~(0x80 >> (x & 7));
            }
        }
    }
}

extern s32 D_80098014, D_80098018, D_80098034;
extern s8 D_800C1B69[]; /* Game_work byte (outside the gp window: [] keeps lui addressing) */
void Map_view_draw_cells(RectU16 *pos, RectU16 *size, RectU16 *first_cell, RectU16 *frame);
void Map_draw_marker_frame(RectU16 *arg0);

/* Draws the stage marker on the map overlay while Map_overlay_flags has bit 1 set and D_800C1B69 is 0: the cursor position D_80098014/D_80098018
 * (reset to (8, 0x60) while D_8009801C is 0), the player's offset from the current stage's table entry in units of 0x200, and a
 * 0x36-square frame behind it (Map_draw_marker_frame). */
void Map_stage_marker_draw(void) {
    RectU16 pos, size, delta, frame;
    s32 row;
    s32 origin_x, origin_y;

    if (D_800C1B69[0] != 0) {
        return;
    }
    if ((Map_overlay_flags & 2) == 0) {
        return;
    }
    if (D_8009801C == 0) {
        D_80098014 = 8;
        D_80098018 = 0x60;
    }
    row = Map_overlay_stage_row;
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
    Map_view_draw_cells(&pos, &size, &delta, &frame);
    Map_draw_marker_frame(&frame);
}

extern s16 Map_pan_x; /* the map view's pan, in pixels, kept within +-0x20 (Map_view_update: the D-pad moves it by 2 a frame) */
extern s16 Map_pan_y;
void Map_backdrop_draw(RectU16 *unused);

/* Centres the map view: clears the pan offsets Map_pan_x and Map_pan_y (the SELECT screen's step 0 calls it, then Map_view_update runs every frame). */
void Map_view_reset(void) {
    Map_pan_x = 0;
    Map_pan_y = 0;
}

/* The map view of the SELECT screen, one frame (Map_view_state step 1; the map: the gate is bit 1 of Map_overlay_flags, the bit Map_stage_marker_draw draws the stage marker for): the D-pad (D_800C0C26 bits 0x10 up, 0x40 down,
 * 0x80 left, 0x20 right) pans the view offsets Map_pan_x / Map_pan_y by 2 a frame, each clamped to +-0x20; the scale D_80098034 is set to 6, and the map's size in cells (the stage table row Map_overlay_stage_row at
 * +2 / +3) times the scale, centred in the 320 x 240 screen plus the pan, is the rectangle Map_view_draw_cells draws (clip: the whole screen, Map_backdrop_draw). */
void Map_view_update(void) {
    RectU16 pos, size, delta, frame;
    u32 pad;
    u32 w, h, ox, oy;

    if (Map_overlay_flags & 2) {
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
        size.x = D_8008D19E[Map_overlay_stage_row * 12];
        size.y = D_8008D19F[Map_overlay_stage_row * 12];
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
        Map_view_draw_cells(&pos, &size, &delta, &frame);
        Map_backdrop_draw(&frame);
    }
}

extern s16 D_800B5206[]; /* extent unknown; incomplete array preserves absolute addressing */
extern RECT D_80098050[]; /* the two draw-area rectangles (8 bytes each), picked by the scratchpad byte 0 */

/* The split stores preserve the original packet words on PS1 and write the named byte and halfword fields on PC.
 * The retained fixture Map_view_draw_cells checks the original packet bytes, OT links, alias-sensitive load order,
 * and conversion of the cursor from KSEG1 to KSEG0. m7-mainretry6 r1, 2026-11-22. */
/* Draws the map overlay: `pos` is the cursor's screen position, `size` the size in cells of the window of the map (x wide, y high), `first_cell` its first cell
 * (the stage's map is the row D_8008D19C[Map_overlay_stage_row] of the stage table: width at +2, height at +3), `frame` the frame's draw area (x, y, w, h;
 * nothing is drawn when x + w is negative). It links these into the display buffer's ordering table (D_80098934's head at +0x78), in this
 * order: a gouraud quad (0x24 bytes, code 0x38) at the player's position in the map, turned by the angle -D_800B5206 about the cursor
 * (corners at the angles -0x40, +0x40, +0x600, -0x600 with radius 6, 6, 4, 4); a draw-area packet from D_80098050[scratchpad byte 0]; one
 * textured quad (0x28 bytes, code 0x2E) of D_80098034 pixels for every cell of the window that lies in the map and whose visited bit in the
 * bitmap Map_overlay_visited_address is clear (bitmap and tile map Map_overlay_tile_address: `width` cells per row, the tile 0..19 picks the texture cell, any other is 0);
 * last the draw area `frame` with its y moved down by 0x100 times the scratchpad byte 0. */
/* FAKEMATCH(ps1-split, edited body): R1 wide packet stores under ruling 10. Fixture Map_view_draw_cells. */
void Map_view_draw_cells(RectU16 *pos, RectU16 *size, RectU16 *first_cell, RectU16 *frame) {
    u32 mapw, maph;
    POLY_G4 *g;
    DR_AREA *area;
    RECT r;
    s32 scale, ang, i, j, idx, spad0;
    u32 ox, oy, y3;
    P_TAG *ot;

    /* Every load below is made where the asm makes it, relative to the stores to the primitives (Map_view_draw_cells.s: 8005E17C frame, 8005E1A0..1C8 the table row
     * and the pointer, the first stores, 8005E1E4 the row index again, 8005E204..284 the ten loads after the gouraud quad's five words, 8005E3A8..3B8 the
     * display buffer and the byte 0 before the last corner is stored, 8005E3F8 the pointer, 8005E448 size.y, per cell 8005E46C..4D8, 8005E4F4, 8005E510
     * the scale after the tag, 8005E540 pos, 8005E58C..5B8 the cell's coordinates after the four coordinate words, 8005E8C0 the display buffer, 8005E930
     * the pointer, 8005E940..96C frame and the byte 0). PS1_ORDER keeps the host compiler from moving a load of a named global across a store through a
     * PS1_P pointer (a pointer-based load, of pos, size, first_cell, frame, cannot move: the PC build has no strict aliasing); on the PS1 it is nothing. */
    if ((s16)frame->x + (s16)frame->w < 0) {
        return;
    }
    mapw = D_8008D19C[Map_overlay_stage_row].width;
    maph = D_8008D19C[Map_overlay_stage_row].height;
    g = PS1_P(POLY_G4, *MOJI_PRIM_PTR);
    *MOJI_PRIM_PTR = PS1_A(g + 1);
    PS1_SET_TAG_WORD(g->tag, 0x08000000);
    PS1_ORDER();
    idx = Map_overlay_stage_row;
    PS1_ORDER();
    PS1_SET_BYTE_QUAD_WORD(g->r0, g->g0, g->b0, g->code, 0x3800FFFF);
    PS1_SET_BYTE_QUAD_WORD(g->r1, g->g1, g->b1, g->pad0, 0xFFFF);
    PS1_SET_BYTE_QUAD_WORD(g->r2, g->g2, g->b2, g->pad1, 0xFF);
    PS1_SET_BYTE_QUAD_WORD(g->r3, g->g3, g->b3, g->pad2, 0xFF);
    PS1_ORDER();
    scale = D_80098034;
    /* Wrap the cursor math at 32 bits, then truncate each corner to a packet halfword. */
    ox = (s16)pos->x + (((s32)((u32)D_800B51C4[0] - (u32)D_8008D19C[idx].origin_x) >> 9) - (s16)first_cell->x) * (u32)scale + ((u32)scale >> 1);
    oy = (s16)pos->y - (((s32)((u32)D_800B51C8[0] - (u32)D_8008D19C[idx].origin_y) >> 9) - (s16)first_cell->y) * (u32)scale - ((u32)scale >> 1);
    ang = -D_800B5206[0];
    idx = rsin(ang - 0x40);
    g->x0 = ((idx * 6 + 0x800) >> 12) + ox;
    g->y0 = ((rcos(ang - 0x40) * 6 + 0x800) >> 12) + oy;
    g->x1 = ((rsin(ang + 0x40) * 6 + 0x800) >> 12) + ox;
    g->y1 = ((rcos(ang + 0x40) * 6 + 0x800) >> 12) + oy;
    g->x2 = ((rsin(ang + 0x600) * 4 + 0x800) >> 12) + ox;
    g->y2 = ((rcos(ang + 0x600) * 4 + 0x800) >> 12) + oy;
    g->x3 = ((rsin(ang - 0x600) * 4 + 0x800) >> 12) + ox;
    y3 = ((rcos(ang - 0x600) * 4 + 0x800) >> 12) + oy;
    ot = &PS1_P(DispBuf, D_80098934)->ot;
    spad0 = *(u8 *)MEMMAP_PTR(SCRATCHPAD(0));
    PS1_ORDER();
    g->y3 = y3;
    PS1_ORDER();
    addPrim(ot, g);

    PS1_ORDER();
    {
        /* Capture the old address before updating the cursor. Convert the next address to KSEG0. */
        u32 packet_address = *MOJI_PRIM_PTR;
        *MOJI_PRIM_PTR = PS1_A(PS1_P(DR_AREA, packet_address) + 1);
        area = PS1_P(DR_AREA, packet_address);
        SetDrawArea(area, &D_80098050[spad0]);
        PS1_ORDER();
        ot = &PS1_P(DispBuf, D_80098934)->ot;
        addPrim(ot, area);
    }

    PS1_ORDER();
    for (j = 0; j < (s16)size->y; j++) {
        if ((u32)((s16)first_cell->y + j) >= maph) {
            continue;
        }
        for (i = 0; i < (s16)size->x; i++) {
            u32 cx;
            s32 cell, tile, cell_scale;
            u32 x0, x1, y0, y1;
            POLY_FT4 *q;

            PS1_ORDER();
            cx = (s16)first_cell->x + i;
            if (cx >= mapw) {
                continue;
            }
            cell = (s32)mapw * ((s16)first_cell->y + j) + (s32)cx;
            if ((s8)(PS1_P(u8, Map_overlay_visited_address)[cell >> 3] << (cx & 7)) < 0) {
                continue;
            }
            {
                POLY_FT4 *np = PS1_P(POLY_FT4, *MOJI_PRIM_PTR);
                *MOJI_PRIM_PTR = PS1_A(np + 1);
                q = np;
            }
            PS1_SET_TAG_WORD(q->tag, 0x09000000);
            PS1_ORDER();
            /* Keep the per-cell scale lifetime separate from the cursor quad scale. */
            cell_scale = D_80098034;
            PS1_SET_BYTE_QUAD_WORD(q->r0, q->g0, q->b0, q->code, 0x2EC0C0C0);
            x0 = (u32)(s16)pos->x + (u32)i * (u32)cell_scale;
            x1 = x0 + (u32)cell_scale;
            y1 = (u32)(s16)pos->y - (u32)j * (u32)cell_scale;
            y0 = y1 - (u32)cell_scale;
            PS1_SET_HALF_PAIR_WORD(q->x0, q->y0, (y0 << 16) | (x0 & 0xFFFF));
            PS1_SET_HALF_PAIR_WORD(q->x1, q->y1, (y0 << 16) | (x1 & 0xFFFF));
            PS1_SET_HALF_PAIR_WORD(q->x2, q->y2, (y1 << 16) | (x0 & 0xFFFF));
            PS1_SET_HALF_PAIR_WORD(q->x3, q->y3, (y1 << 16) | (x1 & 0xFFFF));
            PS1_ORDER();
            tile = *(PS1_P(u8, Map_overlay_tile_address) + ((s16)first_cell->y + j) * (s32)mapw + ((s16)first_cell->x + i));
            switch (tile) {
            case 0:
            default:
                PS1_SET_BYTE_BYTE_HALF(q->u0, q->v0, q->clut, 0x09, 0x81, 0x3E74);
                PS1_SET_BYTE_BYTE_HALF(q->u1, q->v1, q->tpage, 0x0F, 0x81, 0x000D);
                PS1_SET_BYTE_BYTE_HALF(q->u2, q->v2, q->pad0, 0x09, 0x87, 0x0000);
                PS1_SET_BYTE_BYTE_HALF(q->u3, q->v3, q->pad1, 0x0F, 0x87, 0x0000);
                break;
            case 1:
                PS1_SET_BYTE_BYTE_HALF(q->u0, q->v0, q->clut, 0x01, 0x81, 0x3E74);
                PS1_SET_BYTE_BYTE_HALF(q->u1, q->v1, q->tpage, 0x07, 0x81, 0x000D);
                PS1_SET_BYTE_BYTE_HALF(q->u2, q->v2, q->pad0, 0x01, 0x87, 0x0000);
                PS1_SET_BYTE_BYTE_HALF(q->u3, q->v3, q->pad1, 0x07, 0x87, 0x0000);
                break;
            case 2:
                PS1_SET_BYTE_BYTE_HALF(q->u0, q->v0, q->clut, 0x11, 0x81, 0x3E74);
                PS1_SET_BYTE_BYTE_HALF(q->u1, q->v1, q->tpage, 0x17, 0x81, 0x000D);
                PS1_SET_BYTE_BYTE_HALF(q->u2, q->v2, q->pad0, 0x11, 0x87, 0x0000);
                PS1_SET_BYTE_BYTE_HALF(q->u3, q->v3, q->pad1, 0x17, 0x87, 0x0000);
                break;
            case 3:
                PS1_SET_BYTE_BYTE_HALF(q->u0, q->v0, q->clut, 0x19, 0x81, 0x3E74);
                PS1_SET_BYTE_BYTE_HALF(q->u1, q->v1, q->tpage, 0x1F, 0x81, 0x000D);
                PS1_SET_BYTE_BYTE_HALF(q->u2, q->v2, q->pad0, 0x19, 0x87, 0x0000);
                PS1_SET_BYTE_BYTE_HALF(q->u3, q->v3, q->pad1, 0x1F, 0x87, 0x0000);
                break;
            case 4:
                PS1_SET_BYTE_BYTE_HALF(q->u0, q->v0, q->clut, 0x21, 0x81, 0x3E74);
                PS1_SET_BYTE_BYTE_HALF(q->u1, q->v1, q->tpage, 0x27, 0x81, 0x000D);
                PS1_SET_BYTE_BYTE_HALF(q->u2, q->v2, q->pad0, 0x21, 0x87, 0x0000);
                PS1_SET_BYTE_BYTE_HALF(q->u3, q->v3, q->pad1, 0x27, 0x87, 0x0000);
                break;
            case 5:
                PS1_SET_BYTE_BYTE_HALF(q->u0, q->v0, q->clut, 0x29, 0x81, 0x3E74);
                PS1_SET_BYTE_BYTE_HALF(q->u1, q->v1, q->tpage, 0x2F, 0x81, 0x000D);
                PS1_SET_BYTE_BYTE_HALF(q->u2, q->v2, q->pad0, 0x29, 0x87, 0x0000);
                PS1_SET_BYTE_BYTE_HALF(q->u3, q->v3, q->pad1, 0x2F, 0x87, 0x0000);
                break;
            case 6:
                PS1_SET_BYTE_BYTE_HALF(q->u0, q->v0, q->clut, 0x31, 0x81, 0x3E74);
                PS1_SET_BYTE_BYTE_HALF(q->u1, q->v1, q->tpage, 0x37, 0x81, 0x000D);
                PS1_SET_BYTE_BYTE_HALF(q->u2, q->v2, q->pad0, 0x31, 0x87, 0x0000);
                PS1_SET_BYTE_BYTE_HALF(q->u3, q->v3, q->pad1, 0x37, 0x87, 0x0000);
                break;
            case 7:
                PS1_SET_BYTE_BYTE_HALF(q->u0, q->v0, q->clut, 0x39, 0x81, 0x3E74);
                PS1_SET_BYTE_BYTE_HALF(q->u1, q->v1, q->tpage, 0x3F, 0x81, 0x000D);
                PS1_SET_BYTE_BYTE_HALF(q->u2, q->v2, q->pad0, 0x39, 0x87, 0x0000);
                PS1_SET_BYTE_BYTE_HALF(q->u3, q->v3, q->pad1, 0x3F, 0x87, 0x0000);
                break;
            case 8:
                PS1_SET_BYTE_BYTE_HALF(q->u0, q->v0, q->clut, 0x41, 0x81, 0x3E74);
                PS1_SET_BYTE_BYTE_HALF(q->u1, q->v1, q->tpage, 0x47, 0x81, 0x000D);
                PS1_SET_BYTE_BYTE_HALF(q->u2, q->v2, q->pad0, 0x41, 0x87, 0x0000);
                PS1_SET_BYTE_BYTE_HALF(q->u3, q->v3, q->pad1, 0x47, 0x87, 0x0000);
                break;
            case 9:
                PS1_SET_BYTE_BYTE_HALF(q->u0, q->v0, q->clut, 0x49, 0x81, 0x3E74);
                PS1_SET_BYTE_BYTE_HALF(q->u1, q->v1, q->tpage, 0x4F, 0x81, 0x000D);
                PS1_SET_BYTE_BYTE_HALF(q->u2, q->v2, q->pad0, 0x49, 0x87, 0x0000);
                PS1_SET_BYTE_BYTE_HALF(q->u3, q->v3, q->pad1, 0x4F, 0x87, 0x0000);
                break;
            case 10:
                PS1_SET_BYTE_BYTE_HALF(q->u0, q->v0, q->clut, 0x09, 0x89, 0x3E74);
                PS1_SET_BYTE_BYTE_HALF(q->u1, q->v1, q->tpage, 0x0F, 0x89, 0x000D);
                PS1_SET_BYTE_BYTE_HALF(q->u2, q->v2, q->pad0, 0x09, 0x8F, 0x0000);
                PS1_SET_BYTE_BYTE_HALF(q->u3, q->v3, q->pad1, 0x0F, 0x8F, 0x0000);
                break;
            case 11:
                PS1_SET_BYTE_BYTE_HALF(q->u0, q->v0, q->clut, 0x01, 0x89, 0x3E74);
                PS1_SET_BYTE_BYTE_HALF(q->u1, q->v1, q->tpage, 0x07, 0x89, 0x000D);
                PS1_SET_BYTE_BYTE_HALF(q->u2, q->v2, q->pad0, 0x01, 0x8F, 0x0000);
                PS1_SET_BYTE_BYTE_HALF(q->u3, q->v3, q->pad1, 0x07, 0x8F, 0x0000);
                break;
            case 12:
                PS1_SET_BYTE_BYTE_HALF(q->u0, q->v0, q->clut, 0x11, 0x89, 0x3E74);
                PS1_SET_BYTE_BYTE_HALF(q->u1, q->v1, q->tpage, 0x17, 0x89, 0x000D);
                PS1_SET_BYTE_BYTE_HALF(q->u2, q->v2, q->pad0, 0x11, 0x8F, 0x0000);
                PS1_SET_BYTE_BYTE_HALF(q->u3, q->v3, q->pad1, 0x17, 0x8F, 0x0000);
                break;
            case 13:
                PS1_SET_BYTE_BYTE_HALF(q->u0, q->v0, q->clut, 0x19, 0x89, 0x3E74);
                PS1_SET_BYTE_BYTE_HALF(q->u1, q->v1, q->tpage, 0x1F, 0x89, 0x000D);
                PS1_SET_BYTE_BYTE_HALF(q->u2, q->v2, q->pad0, 0x19, 0x8F, 0x0000);
                PS1_SET_BYTE_BYTE_HALF(q->u3, q->v3, q->pad1, 0x1F, 0x8F, 0x0000);
                break;
            case 14:
                PS1_SET_BYTE_BYTE_HALF(q->u0, q->v0, q->clut, 0x21, 0x89, 0x3E74);
                PS1_SET_BYTE_BYTE_HALF(q->u1, q->v1, q->tpage, 0x27, 0x89, 0x000D);
                PS1_SET_BYTE_BYTE_HALF(q->u2, q->v2, q->pad0, 0x21, 0x8F, 0x0000);
                PS1_SET_BYTE_BYTE_HALF(q->u3, q->v3, q->pad1, 0x27, 0x8F, 0x0000);
                break;
            case 15:
                PS1_SET_BYTE_BYTE_HALF(q->u0, q->v0, q->clut, 0x29, 0x89, 0x3E74);
                PS1_SET_BYTE_BYTE_HALF(q->u1, q->v1, q->tpage, 0x2F, 0x89, 0x000D);
                PS1_SET_BYTE_BYTE_HALF(q->u2, q->v2, q->pad0, 0x29, 0x8F, 0x0000);
                PS1_SET_BYTE_BYTE_HALF(q->u3, q->v3, q->pad1, 0x2F, 0x8F, 0x0000);
                break;
            case 16:
                PS1_SET_BYTE_BYTE_HALF(q->u0, q->v0, q->clut, 0x31, 0x89, 0x3E74);
                PS1_SET_BYTE_BYTE_HALF(q->u1, q->v1, q->tpage, 0x37, 0x89, 0x000D);
                PS1_SET_BYTE_BYTE_HALF(q->u2, q->v2, q->pad0, 0x31, 0x8F, 0x0000);
                PS1_SET_BYTE_BYTE_HALF(q->u3, q->v3, q->pad1, 0x37, 0x8F, 0x0000);
                break;
            case 17:
                PS1_SET_BYTE_BYTE_HALF(q->u0, q->v0, q->clut, 0x39, 0x89, 0x3E74);
                PS1_SET_BYTE_BYTE_HALF(q->u1, q->v1, q->tpage, 0x3F, 0x89, 0x000D);
                PS1_SET_BYTE_BYTE_HALF(q->u2, q->v2, q->pad0, 0x39, 0x8F, 0x0000);
                PS1_SET_BYTE_BYTE_HALF(q->u3, q->v3, q->pad1, 0x3F, 0x8F, 0x0000);
                break;
            case 18:
                PS1_SET_BYTE_BYTE_HALF(q->u0, q->v0, q->clut, 0x41, 0x89, 0x3E74);
                PS1_SET_BYTE_BYTE_HALF(q->u1, q->v1, q->tpage, 0x47, 0x89, 0x000D);
                PS1_SET_BYTE_BYTE_HALF(q->u2, q->v2, q->pad0, 0x41, 0x8F, 0x0000);
                PS1_SET_BYTE_BYTE_HALF(q->u3, q->v3, q->pad1, 0x47, 0x8F, 0x0000);
                break;
            case 19:
                PS1_SET_BYTE_BYTE_HALF(q->u0, q->v0, q->clut, 0x49, 0x89, 0x3E74);
                PS1_SET_BYTE_BYTE_HALF(q->u1, q->v1, q->tpage, 0x4F, 0x89, 0x000D);
                PS1_SET_BYTE_BYTE_HALF(q->u2, q->v2, q->pad0, 0x49, 0x8F, 0x0000);
                PS1_SET_BYTE_BYTE_HALF(q->u3, q->v3, q->pad1, 0x4F, 0x8F, 0x0000);
                break;
            }
            PS1_ORDER();
            ot = &PS1_P(DispBuf, D_80098934)->ot;
            addPrim(ot, q);
        }
    }

    PS1_ORDER();
    {
        /* Capture the old address before updating the cursor. Convert the next address to KSEG0. */
        u32 packet_address = *MOJI_PRIM_PTR;
        *MOJI_PRIM_PTR = PS1_A(PS1_P(DR_AREA, packet_address) + 1);
        area = PS1_P(DR_AREA, packet_address);
        PS1_ORDER();
        r.x = frame->x;
        r.y = frame->y + (*(u8 *)MEMMAP_PTR(SCRATCHPAD(0)) << 8);
        r.w = frame->w;
        r.h = frame->h;
        SetDrawArea(area, &r);
        PS1_ORDER();
        ot = &PS1_P(DispBuf, D_80098934)->ot;
        addPrim(ot, area);
    }
}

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

/* Draws the semitransparent grey rectangle behind a stage marker.
 * Takes one flat quad from the scratchpad primitive cursor and links
 * it to the current display buffer's ordering table. */
void Map_draw_marker_frame(RectU16 *rect) {
    PolyF4 *poly = PS1_P(PolyF4, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x70)));
    DispBuf *buf;

    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x70)) = PS1_A(poly + 1);
    *(u32 *)poly = 0x05000000;
    PS1_SET_BYTE_QUAD(poly->r0, poly->g0, poly->b0, poly->code, 0x80, 0x80, 0x80, 0x2A);
    poly->x0 = poly->x2 = rect->x; /* rect->x and rect->y are read twice: a cached local of each gives 3 differing lines, 176 -> 172 B (formlint) */
    poly->x1 = poly->x3 = rect->x + rect->w;
    poly->y0 = poly->y1 = rect->y; /* (the same: 3 differing lines with a cached local) */
    poly->y2 = poly->y3 = rect->y + rect->h;
    buf = PS1_P(DispBuf, D_80098934);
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
/* FAKEMATCH(ps1-split, edited body): the tag word through PS1_SET_TAG_WORD and the four corner colour words through PS1_GET/SET_BYTE_QUAD_WORD (user 2026-11-19, R1); functest Map_backdrop_draw */
void Map_backdrop_draw(RectU16 *unused) {
    s32 i = 0;
    u32 *cursor = MEMMAP_PTR(SCRATCHPAD(0x70)); /* the primitive cursor word */

    for (; i < 2; i++) {
        POLY_G4 *quad = PS1_P(POLY_G4, *cursor);
        u32 corner3;
        u32 dbp;

        *cursor = PS1_A(quad + 1);
        PS1_SET_TAG_WORD(quad->tag, 0x08000000);
        PS1_SET_BYTE_QUAD_WORD(quad->r0, quad->g0, quad->b0, quad->code, Map_backdrop_colors[i].c0);
        PS1_SET_BYTE_QUAD_WORD(quad->r0, quad->g0, quad->b0, quad->code, PS1_GET_BYTE_QUAD_WORD(quad->r0, quad->g0, quad->b0, quad->code) | 0x38000000);
        PS1_SET_BYTE_QUAD_WORD(quad->r1, quad->g1, quad->b1, quad->pad0, Map_backdrop_colors[i].c1);
        PS1_SET_BYTE_QUAD_WORD(quad->r2, quad->g2, quad->b2, quad->pad1, Map_backdrop_colors[i].c2);
        corner3 = Map_backdrop_colors[i].c3;
        dbp = D_80098934;
        quad->x0 = quad->x2 = 0;
        quad->x1 = quad->x3 = 0x140;
        quad->y0 = quad->y1 = 60 * (2 * i);
        quad->y2 = quad->y3 = (i + 1) * 120;
        PS1_SET_BYTE_QUAD_WORD(quad->r3, quad->g3, quad->b3, quad->pad2, corner3);
        PS1_ORDER();
        addPrim(&PS1_P(DispBuf, dbp)->ot, quad);
    }
}

extern s16 Player_camouflage_timer[]; /* one halfword; [] preserves absolute addressing */

/* START installs this countdown when temporary invulnerability is accepted.
 * Hud_step decrements it while positive. The hit gate uses the remaining time. */
void Player_set_invulnerability_timer(s16 ticks) {
    Player_invulnerability_timer[0] = ticks;
}

/* START installs this countdown when the camouflage barrier is accepted.
 * Hud_step decrements it while positive. Rendering and the chase check read it. */
void Player_set_camouflage_timer(s16 ticks) {
    Player_camouflage_timer[0] = ticks;
}

/* Read the signed invulnerability countdown set by START and decremented by
 * Hud_step. Player_draw_prepare uses it to time the flashing tint. */
s32 Player_get_invulnerability_timer(void) {
    return Player_invulnerability_timer[0];
}

/* Read the signed camouflage countdown set by START and decremented by
 * Hud_step. Drawing uses the remaining time and chase uses its sign. */
s32 Player_get_camouflage_timer(void) {
    return Player_camouflage_timer[0];
}

extern u8 D_800A38F8[];
extern u32 D_800A38F0[];

/* Called as the START menu opens. Reset the menu's step and snapshot
 * the three scenario-list bytes and the mode byte in its work area. */
void Start_init_menu_state(void) {
    D_800A38F0[0] = 0;
    D_800A38F8[0] = D_800B5600[0];
    D_800A38F8[1] = D_800B5600[1];
    D_800A38F8[2] = D_800B5600[2];
    D_800A38F8[3] = D_800B5320[0];
}

extern u32 D_8008DBB0[]; /* per step number: PS1 code address of the step routine (no bounds check) */

/* Run the active START menu step after drawing the backdrop.
 * The signed state byte selects a StateStepFn from D_8008DBB0.
 * Start_menu_state adds the callback's result to its outer substep. */
s32 Start_step_menu_screen(void) {
    Menu_draw_backdrop();
    return PS1_FN(StateStepFn, D_8008DBB0[*(s8 *)D_800A38F0])(D_800A38F0); /* PS1-layout: the first byte of the word */
}

extern u32 Start_menu_text[]; /* PS1 address of the text the START screen shows (read whole) */

/* Open the START menu from entry 0 of D_8008DBB0. Close old
 * message windows, open the menu text in slot 0 and start the opening
 * effect. Draw the status strip and select menu state 1. */
s32 Start_open_menu_screen(u32 *state_word) {
    Moji_work_stop_all();
    func_8005382C(0, Start_menu_text[0], -1);
    Screen_fx_start(0, 0x20006);
    Start_status_strip_draw();
    *state_word = 1;
    return 0;
}
