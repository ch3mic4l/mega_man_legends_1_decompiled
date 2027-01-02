#include "common.h"
#include "psyq/libc.h"
#include "ps1ptr.h"
#include "ps1ops.h"
#include "psyq/libgpu.h"
#include "psyq/libgte.h"
#include "memmap.h"
#include "gamehelpers.h"
#include "playerpos.h"
#include "stagedata.h"
#include "movecheck.h"
#include "actorhelpers.h"
#include "plwork.h"
#include "scene.h"
#include "ovl/stgrec.h"
#include "stage_id.h"
#include "camerawork.h"

/* One of the player's 16 eight-byte weapon slots at +0x4F4.
 * charge_level selects an eight-byte row of Weapon_slot_stat_tables[slot].
 * charge holds the current amount, initialized from halfword 1 of that row. */
typedef struct {
    s8 f0;
    s8 charge_level;
    s8 f2;
    s8 f3;
    s8 f4;
    u8 pad5;
    s16 charge;
} PlayerSlot;
PS1_LAYOUT(PlayerSlot, 8);

extern u32 Weapon_slot_stat_tables[]; /* table of addresses of s16 arrays (C1); extent unknown; incomplete array preserves absolute addressing */

/* Initialize the 16 weapon slots for Actor_stage_reset. Clear the five
 * leading bytes and fill each slot to its level-zero charge limit. */
void Player_reset_weapon_slots(u8 *player) {
    PlayerSlot *slot;
    s32 slot_index;

    slot = (PlayerSlot *)(player + 0x4F4); /* PS1-layout */
    for (slot_index = 0; slot_index < 0x10; slot_index++, slot++) {
        slot->f0 = 0;
        slot->charge_level = 0;
        slot->f2 = 0;
        slot->f3 = 0;
        slot->f4 = 0;
        slot->charge = PS1_P(s16, Weapon_slot_stat_tables[slot_index])[slot->charge_level * 4 + 1];
    }
}

extern s8 D_800B5322[]; /* Player_work byte (outside the gp window: []) */

/* Refill the player's selected weapon after equip, enhancement or restore.
 * Reload the slot's charge from its current level, using the same table as
 * Player_reset_weapon_slots. */
void Player_refill_selected_weapon(void) {
    u8 *slot_record;
    s32 slot_index;

    slot_index = D_800B5322[0];
    slot_record = Player_work + (s32)((u32)slot_index << 3); /* PS1-layout: 8-byte weapon slot stride from Player_work */
    *(s16 *)(slot_record + 0x4FA) = PS1_P(s16, Weapon_slot_stat_tables[slot_index])[*(s8 *)(slot_record + 0x4F5) * 4 + 1]; /* PS1-layout: slot charge and charge level */
}

/* Read halfword 0 of the slot's weapon table, indexed by its byte 0.
 * The kick phase and shell overlays use it to set the hit value. */
s32 Weapon_get_slot_hit_value(u8 *player, s32 slot_index) {
    return PS1_P(s16, Weapon_slot_stat_tables[slot_index])[*((s8 *)player + (s32)((u32)slot_index << 3) + 0x4F4) * 4];
}

/* Read the maximum charge from halfword 1, indexed by the slot's charge level.
 * The equip menu compares it against the current charge at slot +6. */
s32 Weapon_get_slot_max_charge(u8 *player, s32 slot_index) {
    return PS1_P(s16, Weapon_slot_stat_tables[slot_index])[*((s8 *)player + (s32)((u32)slot_index << 3) + 0x4F5) * 4 + 1];
}

/* Read halfword 2, indexed by the slot's byte 2.
 * Shell handlers use it for lifetime, velocity or radius, depending on the weapon. */
s32 Weapon_get_slot_range(u8 *player, s32 slot_index) {
    return PS1_P(s16, Weapon_slot_stat_tables[slot_index])[*((s8 *)player + (s32)((u32)slot_index << 3) + 0x4F6) * 4 + 2];
}

/* Reads the signed frame offset from halfword 3 of the selected weapon row.
 * The signed byte at player +0x4F7, plus eight bytes per slot, selects the row.
 * Both weapon attack handlers add this value to their phase-2 frame. */
s32 Weapon_get_attack_frame_offset(u8 *player, s32 slot_index) {
    return PS1_P(s16, Weapon_slot_stat_tables[slot_index])[*((s8 *)player + (s32)((u32)slot_index << 3) + 0x4F7) * 4 + 3];
}

void Stage_idx_damage(u16 rec_no, s32 damage);

/* Return the hit mask for an actor or effect record. The flag byte at
 * +0xC7 bypasses the probe with 0x7FFF. Damage an eligible stage IDX
 * hit, then apply the collision response on any nonzero probe result. */
s32 Contact_probe_and_damage(u8 *record, s32 damage) {
    s32 hit_mask;

    if (*(u32 *)(record + 0xC4) & 0xFF000000) { /* PS1-layout: the byte at +0xC7 */
        return 0x7FFF;
    }
    hit_mask = Contact_probe_actor(record);
    if (hit_mask != 0) {
        if (hit_mask > 0 && (hit_mask & 0xFFFF) <= 0x7FFF && (hit_mask & 0xF0000)) {
            Stage_idx_damage(hit_mask, damage);
        }
        Contact_move_actor(record);
    } else {
        return 0;
    }
    return hit_mask;
}

/* The hit-mask step of Contact_probe_and_damage on its own: a positive mask whose 16-bit part is at most 0x7FFF and that has bits in 0xF0000 goes to Stage_idx_damage with damage. */
void Stage_idx_damage_hit_mask(s32 mask, s32 damage) {
    if (mask > 0 && (mask & 0xFFFF) <= 0x7FFF && (mask & 0xF0000)) {
        Stage_idx_damage(mask, damage);
    }
}

extern u8 D_8015C006[], D_8015C008[]; /* 0x800 records of 12 bytes: +2 a halfword (set below), +4 a stored address; outside the gp window: [] */
void Stage_idx_break_record(s32 record_index);
void Stage_idx_push_break_cell(u16 rec);

/* Damages the IDX record `rec_no` (the halfword at +6: the low 12 bits a count that reads as hit points, the top 4 bits a shift that scales the damage):
 * the damage `damage >> shift` is taken off, and a record left with none (0 or less) is passed on by the sign of the first word its node points to: negative to Stage_idx_break_record, else
 * to Stage_idx_push_break_cell; a record left with some keeps its shift bits and the new hit points.
 * MATCHING (m7-swfix16; was FUNCTIONAL at 1 differing line after a 15-minute, 100,000-iteration permuter run): the node word is read through
 * IdxRecord at the literal address STAGE_IDX, which assembles to the asm's `addu at,a3,at`; the symbol form `D_8015C008 + rec_no * 12` gives
 * `addu at,at,a3` (the 1 line). The same fix as Stage_idx_swap_node. `.venv/bin/python tools/diff.py Stage_idx_damage`: MATCH. */
void Stage_idx_damage(u16 rec_no, s32 damage) {
    u16 *p;
    u32 hp_word;
    s32 left; /* hit points left */

    p = &((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[rec_no].d;
    hp_word = *p;
    left = (hp_word & 0xFFF) - ((u32)damage >> (hp_word >> 12));
    if (left <= 0) {
        if (*PS1_P(s32, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[rec_no].node) < 0) {
            Stage_idx_break_record(rec_no);
        } else {
            Stage_idx_push_break_cell(rec_no);
        }
    } else {
        *p = (hp_word & 0xF000) | left;
    }
}

void Stage_idx_debris(s32 bits1, s32 bits2, s32 rec);

/* Clear the hit points and damage shift from the IDX record's halfword.
 * The old shift selects zero or four for the first debris burst. The
 * second always uses four. */
void Stage_idx_break_record(s32 record_index) {
    u16 *hp_word;
    u32 old_hp_word; /* s32 is 1 differing line */
    u32 index = record_index & 0xFFFF; /* NEEDED: the halfword record index; without the mask 12 differing lines, 84 -> 104 B */

    hp_word = &((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[index].d;
    old_hp_word = *hp_word;
    *hp_word = 0;
    if ((old_hp_word >> 12) == 0) {
        Stage_idx_debris(0, 4, index);
    } else {
        Stage_idx_debris(4, 4, index);
    }
}

/* Clears the hit points halfword (+6) of IDX record `rec`: its low 12 bits are the hit points and its top 4 bits the damage shift
 * (Stage_idx_damage), so the record is left with no hit points, as Stage_idx_break_record leaves it. Called from st0c and st19.
 * The record is indexed from the literal address (IdxRecord at STAGE_IDX), the form Stage_idx_swap_node matched with: it assembles to the asm's `addu at,v0,at`. */
void Stage_idx_clear_hp(u16 rec) {
    ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[rec].d = 0;
}

/* Scatters debris from the IDX record `rec`: the centre is the record's position plus the offsets at +0xC..+0x11 of its node (the y offset halved; Camera_set_shake_from_distance is told the point, 0x1E, 0x3E8 and
 * 0x1388). Two bursts of short-lived StgFx records (Pool_take_small_effect; none free: that piece is skipped): the first as type 5 (its position at +0x38), the second as type 1 (at +0x1C). A burst
 * has 1 << (bits - 1) pieces (nothing for bits 0) spread round a circle (angle steps of 0x1000 / count, less a random 0..31) at the radius `node word at +0x14 >> 17` (0 for a burst of one piece, and
 * the value stays 0 for the next burst), with a random height scatter of up to the node word's low half, halved. Stage_idx_break_record calls it with bits 0 or 4 and 4.
 * Each angle is the piece's index times the burst's step (the original's loop keeps the step product in a register it adds to: `i * step`, not a separate angle variable);
 * the shift counts go through PS1_SHIFT_COUNT (bits 0 gives a count of -1: the PS1 uses its low five bits, the host masks it, nothing changes in the PS1 build).
 * The functest (src/pc/functest/Stage_idx_debris.c) still checks it against the model of the asm. */
typedef struct {
    u16 x, y, z, w;
} Pos16; /* four halfwords read unsigned like the original (PS1-layout, 8 bytes) */
PS1_LAYOUT(Pos16, 8);

#include "distbyte.h"
u8 *Pool_take_small_effect(void);

void Stage_idx_debris(s32 bits1, s32 bits2, s32 rec) {
    Pos16 pos, shift;
    u8 *hed;
    u32 scatter, radius, i, count2, rnd, count1;
    s32 step_a, step_b;
    StgFx *piece;
    s32 theta;

    hed = PS1_P(u8, *(u32 *)((u8 *)MEMMAP_PTR(STAGE_IDX + 8) + (u16)rec * 12));
    shift = *(Pos16 *)(hed + 0xC); /* PS1-layout */
    radius = ((StgNode *)hed)->d2;
    pos = *(Pos16 *)((u8 *)MEMMAP_PTR(STAGE_IDX) + (u16)rec * 12);
    scatter = radius & 0xFFFF; /* NEEDED: the low halfword; without the mask 1 differing line */
    radius >>= 17;
    pos.x += shift.x;
    pos.y += (s16)shift.y >> 1;
    pos.z += shift.z;
    Camera_set_shake_from_distance(0x1E, 0x3E8, 0x1388, (s16 *)&pos);
    step_a = 0x1000 >> PS1_SHIFT_COUNT(bits1 - 1);
    count1 = 1 << PS1_SHIFT_COUNT(bits1 - 1);
    step_b = 0x1000 >> PS1_SHIFT_COUNT(bits2 - 1);
    count2 = 1 << PS1_SHIFT_COUNT(bits2 - 1);
    if (bits1 != 0) {
        for (i = 0; i < count1; i++) {
            piece = (StgFx *)Pool_take_small_effect();
            if (piece != 0) {
                piece->flag = 5;
                piece->kind = 0x80;
                piece->f3 = 2;
                rnd = rand();
                theta = i * step_a - (rnd & 0x1F);
                if (count1 == 1) {
                    radius = 0;
                }
                piece->pos.x = pos.x + ((u32)(rcos(theta) * radius) >> 12);
                piece->pos.y = pos.y - ((u32)((((rnd & 0xFF) + ((rnd >> 7) & 0xFF)) - 0x100) * (scatter >> 1)) >> 8);
                piece->pos.z = pos.z + ((u32)(rsin(theta) * radius) >> 12);
            }
        }
    }
    if (bits2 != 0) {
        for (i = 0; i < count2; i++) {
            piece = (StgFx *)Pool_take_small_effect();
            if (piece != 0) {
                piece->kind = 0x83;
                piece->flag = 1;
                piece->f3 = 2;
                rnd = rand();
                theta = i * step_b - (rnd & 0x1F);
                if (count2 == 1) {
                    radius = 0;
                }
                piece->f1C = pos.x + ((u32)(rcos(theta) * radius) >> 12);
                piece->f1E = pos.y - ((u32)((((rnd & 0xFF) + ((rnd >> 7) & 0xFF)) - 0x100) * (scatter >> 1)) >> 8);
                piece->f20 = pos.z + ((u32)(rsin(theta) * radius) >> 12);
            }
        }
    }
}

/* The hit points of the IDX record a hit word names, tested as Stage_idx_damage_hit_mask tests it: the low 16 bits of a positive `hit` are the
 * record number (0x7FFF at most). Returns 0 when the record has no hit points left (the low 12 bits of its halfword at +6, as Stage_idx_damage
 * counts them), the hit points when bits 16..19 of `hit` are set (a hit that counts), else -1. Contact-probe users pass it the probe result. */
s32 Stage_idx_hit_mask_hp(s32 hit) {
    u16 rec;
    s32 hp;

    if (hit > 0) {
        rec = hit;
        if (rec <= 0x7FFF) {
            hp = ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[rec].d & 0xFFF;
            if (hp == 0) {
                return 0;
            }
            if (hit & 0xF0000) {
                return hp;
            }
        }
    }
    return -1;
}

/* The hit points (the low 12 bits of the halfword at +6) of IDX record `rec`, or -1 when `rec` is past the 0x8000 records the table has room for.
 * The record is indexed from the literal address (IdxRecord at STAGE_IDX), the form Stage_idx_swap_node matched with. */
s32 Stage_idx_record_hp(s32 rec) {
    u32 idx = rec & 0xFFFF; /* codegen: the mask is needed (without it 56 B against 60, 1 line differs: the parameter is not narrowed) */

    if (idx <= 0x7FFF) {
        return ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[idx].d & 0xFFF;
    }
    return -1;
}

extern u16 Stage_break_cell_count; /* number of pending entries in Stage_break_cell_stack_bias */
extern u16 Stage_break_cell_stack[]; /* the pending entries, one per halfword from index 0 (the stack top is Stage_break_cell_stack_bias[Stage_break_cell_count]); [] outside the gp window */

/* Push the damaged record's packed x/z cell onto the break stack.
 * Stage_idx_damage uses this path when the node needs a cell walk. */
void Stage_idx_push_break_cell(u16 rec) {
    s16 *position;
    u32 top;

    if (rec < 0x800) {
        position = (s16 *)((u8 *)MEMMAP_PTR(STAGE_IDX) + rec * 12); /* PS1-layout */
        top = Stage_break_cell_count;
        Stage_break_cell_stack[top] = (((position[0] + 0x8000) >> 9) - *(u8 *)MEMMAP_PTR(SCRATCHPAD(0x40))) + ((u32)(((position[2] + 0x8000) >> 9) - *(u8 *)MEMMAP_PTR(SCRATCHPAD(0x41))) << 8);
        Stage_break_cell_count++;
    }
}

extern s8 Stage_break_eight_neighbor_x[], Stage_break_eight_neighbor_z[], Stage_break_four_neighbor_x[], Stage_break_four_neighbor_z[]; /* neighbour cell offsets: eight (x, z) pairs, then four; unsized: outside the gp window */

#define TILE_W (*(u16 *)MEMMAP_PTR(SCRATCHPAD(0x44)))
#define TILE_H (*(u16 *)MEMMAP_PTR(SCRATCHPAD(0x46)))
#define TILE_MAP PS1_P(s16, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x48)))

/* One step of the flood fill of Stage_idx_drain_break_cells over the tile map (scratchpad: the window's width and height at 0x44 and 0x46, the address of the s16 map of IDX record numbers at 0x48):
 * `cell` (x in the low byte, z in the high byte) is a cell of the entry stack. The record in it is hit with count left (the halfword at +6 of the record, low 12 bits): the equal
 * record in the eight cells around (offsets Stage_break_eight_neighbor_x / Stage_break_eight_neighbor_z) go on the stack, then Stage_idx_break_record clears the record. No count left: the entry is popped and the
 * cells around it (four, Stage_break_four_neighbor_x / Stage_break_four_neighbor_z) with another record, a node of the same key (halfword +2 of the node word at +8) and a count left go on the stack.
 */
/* FAKEMATCH(frame-pad, edited body): the unused eight-byte pad restores four frame operands (no same-file sibling, refused 2026-11-07). */
void Stage_idx_break_cell_step(u16 cell) {
    u32 x, z, i, nx, nz;
    s32 c;
    u16 rec; /* The tile map stores halfwords. Widening rec gives 636 bytes and changes 39 lines. */
    u8 pad[8];

    z = cell >> 8;
    x = cell & 0xFF; /* x occupies the low byte. Dropping the mask includes z and changes nine lines. */
    rec = *(TILE_MAP + x + z * TILE_W);
    if ((PS1_P(IdxRecord, STAGE_IDX)[rec].d & 0xFFF) != 0) {
        for (i = 0; i < 8; i++) {
            nx = x + Stage_break_eight_neighbor_x[i];
            nz = z + Stage_break_eight_neighbor_z[i];
            if (nx < TILE_W && nz < TILE_H) {
                c = *(TILE_MAP + nx + nz * TILE_W);
                if ((u32)(c - 1) < 0x7FF && c == rec) {
                    Stage_break_cell_stack[Stage_break_cell_count] = nx + (nz << 8);
                    Stage_break_cell_count++;
                }
            }
        }
        Stage_idx_break_record(rec);
    } else {
        Stage_break_cell_count--;
        for (i = 0; i < 4; i++) {
            nx = x + Stage_break_four_neighbor_x[i];
            nz = z + Stage_break_four_neighbor_z[i];
            if (nx < TILE_W && nz < TILE_H) {
                c = *(TILE_MAP + nx + nz * TILE_W);
                if ((u32)(c - 1) < 0x7FF && c != rec
                    && (PS1_P(StgNode, PS1_P(IdxRecord, STAGE_IDX)[c].node)->key >> 16) == (PS1_P(StgNode, PS1_P(IdxRecord, STAGE_IDX)[rec].node)->key >> 16)
                    && (PS1_P(IdxRecord, STAGE_IDX)[c].d & 0xFFF) != 0) {
                    Stage_break_cell_stack[Stage_break_cell_count] = nx + (nz << 8);
                    Stage_break_cell_count++;
                }
            }
        }
    }
}

extern u16 Stage_break_cell_stack_bias[]; /* the entry stack; [] for the NON_MATCHING link (outside the gp window) */
void Stage_idx_break_cell_step(u16 cell);

/* Process the top break cell until the stack empties. The worker enqueues
 * neighboring cells and clears each linked IDX record as it breaks. */
void Stage_idx_drain_break_cells(void) {
    while (Stage_break_cell_count != 0) {
        Stage_idx_break_cell_step(Stage_break_cell_stack_bias[Stage_break_cell_count]);
    }
}

extern SVECTOR Camera_view_angles[]; /* the camera angles, passed to RotMatrixYXZ */
extern s32 Camera_position_block[], Camera_position_snapshot[]; /* two 16-byte blocks; the first receives the negated offset after the copy to the second */

extern s32 Camera_orbit_vector[4]; /* the vector (16 bytes, .sbss) the last Camera_build_orbit_matrix call was given */
extern s32 Camera_orbit_distance, Camera_orbit_yaw, Camera_orbit_pitch;
void RotMatrixYXZ(SVECTOR *r, MATRIX *m);
MATRIX *TransposeMatrix(MATRIX *m0, MATRIX *m1);
s32 rsin(s32 a);
s32 rcos(s32 a);

#define MUL12(a, b) ((s32)((u32)(a) * (u32)(b)) >> 12)

/* Builds the view matrix for the camera at the vector vec (x, y, z, pad) looking along the angles `yaw` and `pitch` from the distance
 * `cam_dist`: stores the angles, the rotation (scratchpad 0xC0, its transpose at 0xE0, copied to 0x08), the camera's offset rotated into view
 * (0xF4 and 0x30..0x38) and the negated offsets (0x28..0x2C, Camera_position_block..F8). */
#ifdef NON_MATCHING
void Camera_build_orbit_matrix(s32 *vec, s32 cam_dist, s32 yaw, s32 pitch) {
    s32 dist;
    VECTOR p;
    MATRIX *rot = MEMMAP_PTR(SCRATCHPAD(0xC0));
    MATRIX *inv = MEMMAP_PTR(SCRATCHPAD(0xE0));
    s32 *sp = MEMMAP_PTR(SCRATCHPAD(0x30));
    s16 *neg = MEMMAP_PTR(SCRATCHPAD(0x28));

    *(VECTOR *)Camera_orbit_vector = *(VECTOR *)vec;
    Camera_view_angles[0].vx = (0u - (u32)pitch) & 0xFFF;
    Camera_orbit_distance = cam_dist;
    Camera_orbit_yaw = yaw;
    Camera_orbit_pitch = pitch;
    Camera_view_angles[0].vy = yaw & 0xFFF;
    Camera_view_angles[0].vz = 0;
    RotMatrixYXZ(&Camera_view_angles[0], rot);
    TransposeMatrix(rot, inv);
    dist = PS1_SLLV((u32)cam_dist, *(u8 *)MEMMAP_PTR(SCRATCHPAD(0x74)));
    p.vx = PS1_SLLV(-(u32)vec[0], *(u8 *)MEMMAP_PTR(SCRATCHPAD(0x74))) + MUL12(MUL12(dist, rsin(yaw)), rcos(pitch));
    p.vy = PS1_SLLV(-(u32)vec[1], *(u8 *)MEMMAP_PTR(SCRATCHPAD(0x74))) + MUL12(dist, rsin(pitch));
    p.vz = PS1_SLLV(-(u32)vec[2], *(u8 *)MEMMAP_PTR(SCRATCHPAD(0x74))) + MUL12(MUL12(dist, rcos(yaw)), rcos(pitch));
    ApplyMatrixLV(inv, &p, (VECTOR *)MEMMAP_PTR(SCRATCHPAD(0xF4)));
    *(MATRIX *)MEMMAP_PTR(SCRATCHPAD(0x08)) = *inv;
    p.vx = MUL12(MUL12(cam_dist, rsin(yaw)), rcos(pitch)) - (u32)vec[0];
    p.vy = MUL12(cam_dist, rsin(pitch)) - (u32)vec[1];
    p.vz = MUL12(MUL12(cam_dist, rcos(yaw)), rcos(pitch)) - (u32)vec[2];
    *(VECTOR *)Camera_position_snapshot = *(VECTOR *)Camera_position_block;
    neg[0] = (0u - (u32)p.vx);
    neg[1] = (0u - (u32)p.vy);
    Camera_position_block[0] = (s16)(0u - (u32)p.vx);
    Camera_position_block[1] = (s16)(0u - (u32)p.vy);
    neg[2] = (0u - (u32)p.vz);
    Camera_position_block[2] = (s16)(0u - (u32)p.vz);
    ApplyMatrixLV(inv, &p, &p);
    sp[0] = p.vx;
    sp[1] = p.vy;
    sp[2] = p.vz;
}
#else
extern s32 Camera_position_x[] __asm__("Camera_position_block");
/* PS1EXACT(FM8-R R1): the x store uses a second name for the block and precedes the scratchpad y store. */
void Camera_build_orbit_matrix(s32 *vec, s32 cam_dist, s32 yaw, s32 pitch) {
    s32 dist;
    VECTOR p;
    MATRIX *rot = MEMMAP_PTR(SCRATCHPAD(0xC0));
    MATRIX *inv = MEMMAP_PTR(SCRATCHPAD(0xE0));
    s32 *sp = MEMMAP_PTR(SCRATCHPAD(0x30));
    s16 *neg = MEMMAP_PTR(SCRATCHPAD(0x28));

    *(VECTOR *)Camera_orbit_vector = *(VECTOR *)vec;
    Camera_view_angles[0].vx = (0u - (u32)pitch) & 0xFFF;
    Camera_orbit_distance = cam_dist;
    Camera_orbit_yaw = yaw;
    Camera_orbit_pitch = pitch;
    Camera_view_angles[0].vy = yaw & 0xFFF;
    Camera_view_angles[0].vz = 0;
    RotMatrixYXZ(&Camera_view_angles[0], rot);
    TransposeMatrix(rot, inv);
    dist = PS1_SLLV((u32)cam_dist, *(u8 *)MEMMAP_PTR(SCRATCHPAD(0x74)));
    p.vx = PS1_SLLV(-(u32)vec[0], *(u8 *)MEMMAP_PTR(SCRATCHPAD(0x74))) + MUL12(MUL12(dist, rsin(yaw)), rcos(pitch));
    p.vy = PS1_SLLV(-(u32)vec[1], *(u8 *)MEMMAP_PTR(SCRATCHPAD(0x74))) + MUL12(dist, rsin(pitch));
    p.vz = PS1_SLLV(-(u32)vec[2], *(u8 *)MEMMAP_PTR(SCRATCHPAD(0x74))) + MUL12(MUL12(dist, rcos(yaw)), rcos(pitch));
    ApplyMatrixLV(inv, &p, (VECTOR *)MEMMAP_PTR(SCRATCHPAD(0xF4)));
    *(MATRIX *)MEMMAP_PTR(SCRATCHPAD(0x08)) = *inv;
    p.vx = MUL12(MUL12(cam_dist, rsin(yaw)), rcos(pitch)) - (u32)vec[0];
    p.vy = MUL12(cam_dist, rsin(pitch)) - (u32)vec[1];
    p.vz = MUL12(MUL12(cam_dist, rcos(yaw)), rcos(pitch)) - (u32)vec[2];
    *(VECTOR *)Camera_position_snapshot = *(VECTOR *)Camera_position_block;
    neg[0] = (0u - (u32)p.vx);
    Camera_position_x[0] = (s16)(0u - (u32)p.vx);
    neg[1] = (0u - (u32)p.vy);
    Camera_position_block[1] = (s16)(0u - (u32)p.vy);
    neg[2] = (0u - (u32)p.vz);
    Camera_position_block[2] = (s16)(0u - (u32)p.vz);
    ApplyMatrixLV(inv, &p, &p);
    sp[0] = p.vx;
    sp[1] = p.vy;
    sp[2] = p.vz;
}
#endif
#undef MUL12

extern s32 Camera_follow_position[]; /* extent unknown; incomplete array preserves absolute addressing */

/* Save the four-word orbit origin, then rebuild the view at the supplied
 * distance, yaw and pitch. The scene camera uses this path when its script
 * supplies angles instead of a target point. */
void Camera_set_orbit_view(s32 *origin, s32 distance, s32 yaw, s32 pitch) {
    memcpy(Camera_follow_position, origin, 16);
    Camera_build_orbit_matrix(origin, distance, yaw, pitch);
}

s32 SquareRoot0(s32 x);
s32 ratan2(s32 y, s32 x);

/* Aims the scene camera: copies the 16-byte vector eye to Camera_follow_position, then hands Camera_build_orbit_matrix the horizontal distance to the target
 * (the integer square root, refined once by a division), the yaw towards it (plus half a turn) and the negated pitch; the vectors are
 * (x, y, z, pad) word groups. */
/* FAKEMATCH(frame-pad): the unused 0x60-byte array reserves the original's frame gap at sp+0x10..0x6F, with no same-file sibling (refused 2026-11-01 / 11-07) */
void Camera_aim_at_target(s32 *eye, s32 *target) {
    s32 dx, dz, sq, dist, yaw;
    u8 unused[0x60]; /* the original reserves 0x60 bytes of frame here */

    memcpy(Camera_follow_position, eye, 16);
    dx = eye[0] - target[0];
    dz = eye[2] - target[2];
    sq = dx * dx + dz * dz;
    dist = SquareRoot0(sq);
    if (dist != 0) {
        dist = (sq / dist + dist) >> 1;
    }
    yaw = ratan2(target[0] - eye[0], target[2] - eye[2]) + 0x800;
    Camera_build_orbit_matrix(eye, dist, yaw, -ratan2(target[1] - eye[1], dist));
}

/* Save the scripted eye vector and aim the scene camera at its target.
 * The eye and target each occupy four words. Two parameters (CAMHAND1-Q1 (a),
 * user 2026-12-15): the body never reads a2/a3, and the one caller's a2/a3 at
 * the jal are leftovers of its target sum (docs/hard/hard-m7-camhand1.md). */
void Camera_aim_scene_at_point(s32 *eye, s32 *target) {
    memcpy(Camera_follow_position, eye, 16);
    Camera_aim_at_target(eye, target);
}

typedef struct {
    u32 w[8];
} Words32;

/* Builds a camera rotation and its transpose from pitch and negated yaw in Camera_view_angles.
 * Applies the transpose to the negated eye vector, storing the result at scratchpad +0xF4.
 * The original eye coordinates are narrowed into scratchpad +0x28 and Camera_position_block.
 * Copies the scratchpad matrix at +0xE0 to +0x08 after writing the translation. Camera_build_orbit_matrix's
 * form with the eye given directly (no distance); nothing in main or the overlays calls it. */
void Camera_build_eye_matrix(s32 *eye, s32 pitch, s32 yaw) {
    VECTOR pos;
    s32 x, y, z;

    Camera_view_angles[0].vx = -yaw & 0xFFF;
    Camera_view_angles[0].vy = pitch & 0xFFF;
    Camera_view_angles[0].vz = 0;
    RotMatrixYXZ(&Camera_view_angles[0], (MATRIX *)MEMMAP_PTR(SCRATCHPAD(0xC0)));
    TransposeMatrix((MATRIX *)MEMMAP_PTR(SCRATCHPAD(0xC0)), (MATRIX *)MEMMAP_PTR(SCRATCHPAD(0xE0)));
    pos.vx = -eye[0];
    pos.vy = -eye[1];
    pos.vz = -eye[2];
    ApplyMatrixLV((MATRIX *)MEMMAP_PTR(SCRATCHPAD(0xE0)), &pos, (VECTOR *)MEMMAP_PTR(SCRATCHPAD(0xF4)));
    x = -pos.vx;
    y = -pos.vy;
    z = -pos.vz;
    *(s16 *)MEMMAP_PTR(SCRATCHPAD(0x28)) = x;
    *(s16 *)MEMMAP_PTR(SCRATCHPAD(0x2A)) = y;
    *(s16 *)MEMMAP_PTR(SCRATCHPAD(0x2C)) = z;
    *(Words32 *)MEMMAP_PTR(SCRATCHPAD(8)) = *(Words32 *)MEMMAP_PTR(SCRATCHPAD(0xE0));
    Camera_position_block[0] = (s16)x; /* codegen: the cast is needed: without it 15 differing lines, 344 -> 336 B */
    Camera_position_block[1] = (s16)y; /* codegen: the cast is needed: without it 11 differing lines, 344 -> 336 B */
    Camera_position_block[2] = (s16)z; /* codegen: the cast is needed: without it 4 differing lines, 344 -> 336 B */
}

extern s32 Camera_follow_frames, Camera_held_lock, Camera_player_speed;
extern s32 Camera_turn_rate, Camera_follow_distance, Camera_distance_hold;
void Camera_replace_queued_command(s32 command_address);
extern s32 Camera_held_scene_byte, Camera_held_scene_mode, D_8009867C, D_80098680, D_80098698;
extern s32 D_80097D30, D_80097D34, D_80097D38, D_80097D3C, D_80097D40, D_80097D44;
extern s32 Camera_distance_blend_active, Camera_distance_blend_frames, Camera_distance_blend_target;
extern s32 D_8009A55C[16]; /* the 16 words after the saved copy Camera_saved_work: cleared below, no reader known */
extern u8 Camera_initial_command[];
void Camera_distances_reset(void);

/* Resets the scene camera block to its start state: clears it, sets mode byte 1, the three rates (0x200, 0x30 and the 0x96 at +0x5C),
 * puts the player's position (Player_work_pos/C6/C8) in the four vector slots (+0x48, +0x68, +0x88, +0x98), zeroes the camera's globals,
 * clears the 16-word table D_8009A55C, sets the tuning words and starts the aim (Camera_build_orbit_matrix on the +0x48 vector), the
 * record queue (Camera_replace_queued_command) and the mode (Camera_distances_reset).
 * Independent assembly model and mutant checks: src/pc/functest/Camera_scene_reset.c. */
/* FAKEMATCH(ps1-split, edited body): the byte fields at +4..+7 and +8..+0xB are each cleared with one word store through PS1_SET_BYTE_QUAD_WORD before the byte stores (R1, user 2026-11-19); the table clear stands ahead of the tuning words, which are written in address order ([M7]); functest Camera_scene_reset */
void Camera_scene_reset(void) {
    CameraWork *cam = &Camera_work;
    s32 x, y, z;
    s32 i;

    PC_HOOK(interp_event, 0);
    PC_HOOK(key_cut);
    Memory_range_zero(cam, &cam->followObj);
    cam->f00 = 1;
    x = Player_work_pos[0];
    y = D_800B51C6[0];
    z = D_800B51C8[0];
    cam->distance = 0x200;
    cam->moveStartDistance = 0x200;
    cam->followDistance = 0x200;
    cam->destinationPitch = 0x30;
    cam->moveStartPitch = 0x30;
    cam->pitch = 0x30;
    cam->height = 0x96;
    cam->mode = 0;
    cam->blendWeight = 0;
    cam->f03 = 0;
    PS1_SET_BYTE_QUAD_WORD(cam->f04, cam->follow_state, cam->lock, cam->homeLift, 0);
    PS1_SET_BYTE_QUAD_WORD(cam->state, cam->transition, cam->ticks, cam->f0B, 0);
    cam->f18 = 0;
    cam->pitchOffset = 0;
    cam->headingOffset = 0;
    cam->goal = 0;
    cam->yaw = 0;
    cam->heading = 0;
    cam->followObj = 0;
    cam->target.w[0] = x;
    cam->position.w[0] = x;
    cam->home.w[0] = x;
    cam->probeX = x;
    cam->target.w[1] = y;
    cam->position.w[1] = y;
    cam->home.w[1] = y;
    cam->probeY = y;
    cam->target.w[2] = z;
    cam->position.w[2] = z;
    cam->home.w[2] = z;
    cam->probeZ = z;
    cam->follow_state = 0;
    cam->lock = 0;
    cam->homeLift = 0;
    cam->f04 = 1;
    cam->ticks = -1;
    Camera_follow_frames = 0;
    Camera_held_lock = 0;
    Camera_held_scene_byte = 0;
    Camera_held_scene_mode = 0;
    D_80098680 = 0;
    D_8009867C = 0;
    Camera_orbit_vector[0] = 0;
    Camera_orbit_pitch = 0;
    Camera_orbit_yaw = 0;
    Camera_orbit_distance = 0;
    Camera_player_speed = 0;
    Camera_turn_rate = 0;
    for (i = 0; i < 16; i++) {
        D_8009A55C[i] = 0;
    }
    D_80098698 = 0;
    Camera_follow_distance = 0x200;
    D_80097D30 = 0x30;
    D_80097D34 = 0x200;
    D_80097D38 = 0x300;
    D_80097D3C = 0xA;
    D_80097D40 = 0x14;
    D_80097D44 = 3;
    Camera_distance_hold = 0x3C;
    Camera_distance_blend_active = 1;
    Camera_distance_blend_frames = 1;
    Camera_distance_blend_target = 0x4B0;
    Camera_build_orbit_matrix(cam->home.w, cam->followDistance, cam->heading, cam->pitch);
    Camera_replace_queued_command(PS1_A(Camera_initial_command));
    Camera_distances_reset();
}

/* Native equivalence fixture retained: src/pc/functest/Camera_scene_step.c. */
extern s16 D_800B5264[], D_800B5206[];
extern u16 Pad_state_port2_edge[];
extern s8 Player_camera_probe_mode[];
extern u8 Camera_turn_end_command[];
extern s32 Camera_probe_vector[]; /* three words: the vector Map_probe_move_blocked takes the cell list for */
#ifdef VERSION_PC
extern SVECTOR Camera_probe_origin[]; /* one complete eight-byte probe input; no native pointer fields */
#else
extern s16 Camera_probe_origin, D_80098662, D_80098664;
#endif
void Camera_build_eye(void);
void Camera_run_queued_command(void);
void Camera_step_behind_player(void);
s32 Camera_yaw_limit(s32 yaw, s32 margin, s32 step);
s32 Camera_yaw_distance(s32 yaw, s32 cam_yaw);

#define CAM_FOLLOW_PLAYER()                                  \
    cam->home.w[0] = Player_work_pos[0];                          \
    cam->home.w[1] = D_800B51C6[0] - cam->height;            \
    cam->home.w[2] = D_800B51C8[0]
/* the followed object's motion block (pos +0x14, rot +0x54), its address read again at each use (the asm's) */
#define CAM_TARGET() PS1_P(StgMove, cam->followObj)
#define CAM_FOLLOW_TARGET()                                  \
    cam->home.w[0] = CAM_TARGET()->pos.x;                    \
    cam->home.w[1] = CAM_TARGET()->pos.y - cam->height;      \
    cam->home.w[2] = CAM_TARGET()->pos.z

/* The scene camera's step (the block Camera_work, PS1-layout; +4 mode, +5 state, +6 a hold flag): after Camera_run_queued_command it does nothing but
 * Camera_build_eye unless the mode byte is 1, and Camera_step_behind_player while the hold flag is set. Else the state byte picks a follow behaviour: 0 blends
 * the position / angle words (+0xC, +0x10, +0x14 and +0x48..+0x50 from the two goal sets at +0x24.. / +0x3C.. and +0x68.. / +0x88..) by the
 * blend byte +0xA toward the player (stepped by +9; -1 = settled) or, settled and not locked (+1), follows the player with a speed-dependent
 * turn (Camera_turn_rate, from D_800B5264 and Camera_yaw_limit / Camera_yaw_distance) and a distance word Camera_follow_distance (0x200..0x300, grown by 10 while the
 * collision probe Map_probe_move_blocked on the +0x98 vector says clear, held 0x3C frames, shrunk otherwise); 1, 2, 3 and 5 wait for the button bit
 * 0x400 of Pad_state_port2_edge to go to the next state (2 and 3 follow the object whose address is at +0xE0, 3 and 5 the player); 4 turns the angle
 * toward the player's by at most 0x60 a frame and then calls Camera_replace_queued_command; 6 does nothing. Then the camera is aimed with Camera_build_orbit_matrix:
 * blended by the fade bytes +2 / +3 (0x100 - +3 steps, +2 of them) with the second goal set (+0x30, +0x34, +0x38, +0x78..+0x80), the angle
 * taking the short way round, or plain with the shake word +7 taken off the height and counted down by 10. */
/* FAKEMATCH(ps1-split, frame-pad, carry-temp, edited body): registered probe object and vector residue (user 2026-11-30 FM8-R R2); 16-byte unused local retains the PS1 frame. */
void Camera_scene_step(void) {
    /* reused across the states (the asm's registers): the blend weights `fade` / `other` (case 0, and the aim's fade with the far
     * yaw), the speed `speed`, case 4's goal yaw `goal`, distance `gap` and step `step`; the aim's weights `total` / `fade` / `rest`, the
     * yaw `gap` and the far yaw `wrap` */
    s32 ang, goal, other, step, gap, wrap, total, fade, rest, speed;
    s32 vec[4]; /* a VECTOR: Camera_build_orbit_matrix copies four words; the original leaves the fourth unwritten (stack garbage reaches Camera_orbit_vector[3]) */
    s32 frame_gap[4]; /* never used: the asm's frame is 0x40, 16 B of locals above the vector that no instruction touches (a frame-pad device) */
    CameraWork *cam = &Camera_work;

    /* PC canonical value for the merged register temp; each goto turn overwrites it. PS1 emits no store (H-Q1). */
    PS1_RESIDUE(step);
    Camera_run_queued_command();
    PC_HOOK(interp_sample, Player_work_pos[0], D_800B51C6[0], D_800B51C8[0]);
    PC_HOOK(lock_run_camera);
    if (Camera_work.f04 != 1) {
        Camera_build_eye();
        Camera_follow_frames = 0;
        return;
    }
    Camera_follow_frames++;
    if (Camera_work.lock != 0) {
        Camera_step_behind_player();
        Camera_held_lock = Camera_work.lock;
        return;
    }
    switch (Camera_work.follow_state) {
    case 0:
        if (cam->ticks >= 0) {
            if (Scene_work.active == 0) {
                if (PS1_GET_HALF_PAIR_WORD(Player_work_pos[0], D_800B51C6[0]) != PS1_GET_HALF_PAIR_WORD(Player_work_pos2[0], Player_work_pos2[1]) || D_800B51C8[0] != D_800B51E0[0]) {
                    cam->target.w[0] = Player_work_pos[0];
                    cam->target.w[1] = D_800B51C6[0] - cam->height;
                    cam->target.w[2] = D_800B51C8[0];
                }
            }
            if (cam->ticks != 0) {
                cam->ticks += cam->transition;
                if (cam->ticks < 0) {
                    cam->ticks = 0;
                }
                fade = cam->ticks;
                other = 0x40 - fade;
                /* Reread distance/f44: caching misses by 80/68 lines (formlint); preserves the asm loads and allocation. */
                cam->followDistance = (cam->moveStartDistance * fade + cam->distance * other) >> 6;
                cam->pitch = (cam->moveStartPitch * fade + cam->destinationPitch * other) >> 6;
                cam->home.w[1] = (cam->position.w[1] * fade + cam->target.w[1] * other) >> 6;
                /* Reread state: caching misses by 9 lines (formlint). */
                if (cam->state == 3) {
                    cam->heading = D_800B5206[0] + 0x800;
                    PC_HOOK(interp_event, 37);
                } else {
                    /* Reread goal: caching misses by 13 lines (formlint). */
                    cam->heading = (cam->yaw * fade + cam->goal * other) >> 6;
                }
                cam->home.w[0] = (cam->position.w[0] * fade + cam->target.w[0] * (0x40 - fade)) >> 6;
                cam->home.w[2] = (cam->position.w[2] * fade + cam->target.w[2] * (0x40 - fade)) >> 6;
            } else {
                cam->ticks = -1;
                cam->followDistance = cam->distance;
                cam->pitch = cam->destinationPitch;
                cam->home.w[1] = cam->target.w[1];
                if (cam->state == 3) {
                    cam->heading = D_800B5206[0] + 0x800;
                    PC_HOOK(interp_event, 37);
                } else {
                    cam->heading = cam->goal;
                }
                cam->home.w[0] = cam->target.w[0];
                cam->home.w[2] = cam->target.w[2];
                if ((u8)cam->mode == 2) {
                    cam->mode = 0;
                }
            }
        } else if ((u8)cam->mode == 0) {
            if (cam->state == 3) {
                cam->heading = D_800B5206[0] + 0x800;
                PC_HOOK(interp_event, 37);
            } else {
                CAM_FOLLOW_PLAYER();
                if (Camera_follow_frames == 1) {
                    cam->heading = D_800B5206[0] + 0x800;
                    PC_HOOK(interp_event, 36);
                } else {
                    speed = D_800B5264[0] >= 0 ? D_800B5264[0] : -D_800B5264[0];
                    Camera_player_speed = speed;
                    if (speed != 0) {
                        if (speed >= 0x48) {
                            Camera_turn_rate += 6;
                            if (Camera_turn_rate >= 0x48) {
                                Camera_turn_rate = 0x48;
                            }
                        } else {
                            Camera_turn_rate = speed * 7 / 8;
                        }
                    } else {
                        speed = Camera_yaw_distance(D_800B5206[0] + 0x800, cam->heading);
                        if (speed >= 0x200) {
                            Camera_turn_rate = 0x80;
                        } else {
                            Camera_turn_rate = speed / 4;
                            if (Camera_turn_rate < 0x18) {
                                Camera_turn_rate = 0x18;
                            }
                        }
                    }
                    cam->heading = Camera_yaw_limit(D_800B5206[0] + 0x800, Camera_turn_rate, 0x200);
                    PC_HOOK(interp_event, 105);
                }
                if (Player_camera_probe_mode[0] == 1) {
                    PS1_SET_CAMERA_PROBE(Camera_probe_origin, D_80098662, D_80098664, cam->probeX, cam->probeY, cam->probeZ);
                    if (Map_probe_move_blocked(PS1_P(u8, PS1_A(&Camera_probe_origin)), PS1_P(u8, PS1_A(&Camera_probe_origin)), Camera_probe_vector, 0xFFFF) == 0) {
                        Camera_distance_hold = 0x3C;
                        Camera_follow_distance += 0xA;
                    } else if (Camera_distance_hold == 0) {
                        Camera_follow_distance -= 0xA;
                    } else {
                        Camera_distance_hold--;
                    }
                } else if (Camera_distance_hold == 0) {
                    Camera_follow_distance -= 0xA;
                } else {
                    Camera_distance_hold--;
                }
                if (Camera_follow_distance >= 0x301) {
                    Camera_follow_distance = 0x300;
                }
                if (Camera_follow_distance < 0x200) {
                    Camera_follow_distance = 0x200;
                }
                cam->followDistance = Camera_follow_distance;
            }
        }
        break;
    case 1:
        if (Pad_state_port2_edge[0] & 0x400) {
            cam->follow_state = 2;
        }
        break;
    case 2:
        if (Pad_state_port2_edge[0] & 0x400) {
            cam->follow_state = 3;
        }
        /* Reread fE0: caching misses by 84 lines, 2616 -> 2624 B (formlint); keep the asm target loads. */
        if (cam->followObj != 0) {
            CAM_FOLLOW_TARGET();
            cam->heading = CAM_TARGET()->rot.y + 0x800;
            PC_HOOK(interp_event, 39);
        }
        break;
    case 3:
        if (Pad_state_port2_edge[0] & 0x400) {
            cam->follow_state = 5;
            goto follow;
        }
        if (cam->followObj != 0) {
            CAM_FOLLOW_TARGET();
            PC_HOOK(interp_event, 106);
        }
        break;
    case 4:
        other = cam->heading & 0xFFF;
        goal = (D_800B5206[0] + 0x800) & 0xFFF;
        if (other < goal) {
            gap = goal - other;
            if (gap > 0x60) {
                s32 back = goal - 0x1000;
                step = gap < other - back ? 0x60 : -0x60;
                goto turn;
            }
        } else if (other != goal) {
            gap = other - goal;
            if (gap > 0x60) {
                s32 back = other - 0x1000;
                step = gap < goal - back ? -0x60 : 0x60;
                goto turn;
            }
        }
        cam->heading = goal;
        Camera_replace_queued_command(PS1_A(Camera_turn_end_command));
        goto turned;
    turn:
        cam->heading += step;
    turned:
        CAM_FOLLOW_PLAYER();
        PC_HOOK(interp_event, 107);
        break;
    case 6:
        break;
    default:
        if (Pad_state_port2_edge[0] & 0x400) {
            cam->follow_state = 0;
        }
    follow:
        CAM_FOLLOW_PLAYER();
        cam->heading = D_800B5206[0] + 0x800;
        PC_HOOK(interp_event, 40);
        break;
    }
    total = 0x100 - cam->f03;
    fade = cam->blendWeight;
    rest = total - fade;
    if (fade != 0) {
        s32 near, far;
        gap = cam->heading;
        /* Reread f34: caching misses by 39 lines (formlint); the short-way allocation follows the asm. */
        other = cam->blendYaw;
        near = other - gap;
        if (gap < other) {
            far = other - 0x1000;
            far = gap - far;
            if (far < near) {
                gap += 0x1000;
            }
        } else {
            near = gap - other;
            wrap = gap - 0x1000;
            far = other - wrap;
            if (far < near) {
                gap = wrap;
            }
        }
        {
        s32 px, py, pz, dist, yaw, tilt;
        px = (cam->blendPosition.w[0] * rest + cam->home.w[0] * fade) / total;
        py = (cam->blendPosition.w[1] * rest + cam->home.w[1] * fade) / total;
        dist = (cam->blendDistance * rest + cam->followDistance * fade) / total;
        yaw = (cam->blendYaw * rest + gap * fade) / total;
        tilt = (cam->blendPitch * rest + cam->pitch * fade) / total;
        pz = (cam->blendPosition.w[2] * rest + cam->home.w[2] * fade) / total;
        vec[0] = px;
        vec[1] = py;
        vec[2] = pz;
        PS1_RESIDUE(vec[3]); /* PS1 leaves it unwritten; PC supplies zero. */
        Camera_build_orbit_matrix(vec, dist, yaw, tilt);
        }
        return;
    }
    cam->home.w[1] = cam->home.w[1] - cam->homeLift;
    Camera_build_orbit_matrix(cam->home.w, cam->followDistance, cam->heading + cam->headingOffset, cam->pitch + cam->pitchOffset);
    if (cam->homeLift != 0) {
        if (cam->homeLift < 0xA) {
            cam->homeLift = 0;
        } else {
            cam->homeLift = cam->homeLift - 0xA;
        }
    }
}

#undef CAM_FOLLOW_PLAYER
#undef CAM_TARGET
#undef CAM_FOLLOW_TARGET


extern s32 Camera_yaw[], Camera_follow_position_y[], Camera_follow_position_z[];
extern u8 Camera_shot_pitch_enabled[];
extern u16 Pad_state_port1_edge[];
extern s16 D_800B5206[];
extern s32 Camera_distance_blend_active, Camera_distance_blend_frames, Camera_distance_blend_target;

/* PS1-layout: fields of the camera block at Camera_work by byte offset. These two read-modify-written fields must be
 * addressed from the block symbol (one lui per access, as the original); through `cam` the address is CSE'd into a register. */
#define CAMW4(o) (*(s32 *)((u8 *)&PS1_RAM_REF(CameraWork, Camera_work) + (o))) /* PS1-layout: a word of the 0xE4-byte camera block */
#define CAMB4(o) (*((u8 *)&PS1_RAM_REF(CameraWork, Camera_work) + (o))) /* PS1-layout: a byte of the camera block */
/* Follow behind the player while the scene camera is held. Blend between two
 * distances on a pad press, then aim with the current shake offset. */
void Camera_step_behind_player(void) {
    CameraWork *camera = &PS1_RAM_REF(CameraWork, Camera_work);

    PS1_RAM_REF(s32, Camera_follow_position[0]) = Player_work_pos[0];
    PS1_RAM_REF(s32, Camera_follow_position_y[0]) = D_800B51C6[0] - 0xD2;
    PS1_RAM_REF(s32, Camera_follow_position_z[0]) = D_800B51C8[0];
    PS1_RAM_REF(s32, Camera_yaw[0]) = D_800B5206[0] + 0x800;
    PC_HOOK(interp_event, 38);
    if (Camera_distance_blend_active != 0) {
        s32 remaining = --Camera_distance_blend_frames;
        if (remaining == 0) {
            Camera_distance_blend_active = 0;
        }
        CAMW4(0xC) = (CAMW4(0xC) * remaining + Camera_distance_blend_target * (16 - remaining)) >> 4;
    } else if (Pad_state_port1_edge[0] & 1) {
        if (++CAMB4(6) >= 3) {
            CAMB4(6) = 1;
        }
        switch (CAMB4(6) - 1) {
        case 0:
            Camera_distance_blend_target = 0x4B0;
            Camera_distance_blend_frames = 0x10;
            Camera_distance_blend_active = 1;
            break;
        case 1:
            Camera_distance_blend_target = 0x190;
            Camera_distance_blend_frames = 0x10;
            Camera_distance_blend_active = 1;
            break;
        }
    }
    camera->home.w[1] -= camera->homeLift; /* subtract shake from the aim height */
    PS1_RAM_REF(u8, Camera_shot_pitch_enabled[0]) = 1;
    Camera_build_orbit_matrix((s32 *)((u8 *)camera + 0x48) /* PS1-layout: target */,
                  camera->followDistance /* distance */,
                  camera->heading /* heading */,
                  camera->pitch /* pitch */);
    if (camera->homeLift != 0) {
        if (camera->homeLift < 10) {
            camera->homeLift = 0;
        } else {
            camera->homeLift -= 10;
        }
    }
}
#undef CAMW4
#undef CAMB4

/* Empty: returns at once (no caller found in the main EXE or the overlays). */
void func_8003949C(void) {
}

/* Empty: returns at once (no caller found in the main EXE or the overlays). */
void func_800394A4(void) {
}

extern s32 D_800A396C[], D_800A3964[], D_800A39B4[];
extern s8 Camera_blend_ticks[], D_800A3959[];
extern s32 Camera_follow_distance;
extern u8 D_800A395E[];
extern s8 D_800A3961[];
extern s32 Camera_yaw[], Camera_move_start_distance[], Camera_move_start_yaw[], Camera_move_start_pitch[], Camera_move_destination_distance[], Camera_move_destination_yaw[], Camera_move_destination_pitch[];
extern s32 Camera_follow_position_y[], Camera_follow_position_z[];
/* A view of the camera's two position triples: the camera position at Camera_eye_target and the target at D_800A39E0 (0x20 further), in one block. The asm reaches them by lui/lw per
 * access, which an incomplete-array extern of this view gives; the view covers the 0x30 bytes the code uses (the 16-byte vector copies reach the target's fourth word tw), and the backing
 * object's extent is unknown. */
typedef struct {
    s32 x, y, z;
    u8 pad0C[0x14];
    s32 tx, ty, tz, tw;
} CamPos;
PS1_LAYOUT(CamPos, 0x30);
extern CamPos Camera_eye_target[];


/* Restore the default view after an actor action. Reverse an active transition,
 * keep the heading and bring the target back to the player's normal height. */
/* MATCHING: coherent CameraWork fields remove carried input loads. The complete
 * target-height store precedes the independent state-byte clear (11-01/11-02
 * independent-store/read rulings); the target copy still precedes its Y edit.
 * MATCHING, so it has no functest (removed in m7-cgen1b r3). */
void Camera_reset_aim_view(void) {
    CameraWork *camera = &Camera_work;

    if (camera->state != 0) {
        s32 heading;

        camera->ticks = 0x40 - camera->ticks;
        camera->moveStartDistance = camera->followDistance;
        camera->moveStartPitch = camera->pitch;
        /* NEEDED: caching the two home copies gives 48 differing lines, 316 -> 360 B. */
        camera->position = camera->home;
        PC_HOOK(interp_event, 6);
        camera->distance = 0x200;
        camera->destinationPitch = 0x30;
        camera->target = camera->home;
        camera->height = 0x96;
        camera->target.w[1] = D_800B51C6[0] - 0x96; /* through D_800A39E0 (as in Camera_set_aim_pitch): the copy above must stay ahead of it */
        camera->state = 0;
        camera->transition = -8;
        heading = camera->heading;
        camera->goal = heading;
        camera->yaw = heading;
        return;
    }
    camera->pitch = 0x30;
    PC_HOOK(interp_event, 42);
    camera->followDistance = 0x200;
    camera->ticks = 0;
}


/* Restore the camera's default follow distance, pitch and height at actor
 * action setup, clearing the move state and mode for ordinary follow. */
void Camera_reset_follow_state(void) {
    PC_HOOK(interp_event, 7);
    D_800A396C[0] = 0x30;
    D_800A3964[0] = 0x200;
    Camera_blend_ticks[0] = -1;
    Camera_shot_pitch_enabled[0] = 0;
    D_800A39B4[0] = 0x96;
    D_800A3959[0] = 0;
}

/* Set the pitch supplied by the actor aiming step. In ordinary follow mode,
 * start the aiming transition or update the aim view and its player anchor. */
void Camera_set_aim_pitch(s32 pitch, s32 unused) {
    CameraWork *camera = &Camera_work;
    s32 heading;
    if (camera->lock != 0) {
        camera->pitch = pitch;
    } else if ((u8)camera->mode == 0) {
        if (camera->state == 0) {
            camera->ticks = 0x40;
            Camera_follow_distance = 0x200;
            camera->moveStartDistance = camera->followDistance;
            camera->moveStartPitch = camera->pitch;
            /* NEEDED: caching camera->home differs by 61 lines, 440 -> 484 B. */
            camera->position = camera->home;
            camera->distance = 0x190;
            camera->destinationPitch = pitch;
            camera->target = camera->home;
            camera->height = 0xD2;
            camera->target.w[1] = D_800B51C6[0] - 0xD2; /* through D_800A39E0: the copy above must stay ahead of it */
            camera->state = 3;
            camera->transition = -8;
            heading = camera->heading;
            camera->goal = heading;
            camera->yaw = heading;
        } else if (camera->state == 3) {
            camera->pitch = pitch;
            camera->destinationPitch = pitch;
            if (camera->ticks <= 0) {
                camera->home.w[0] = Player_work_pos[0];
                PC_HOOK(interp_event, 46);
                camera->home.w[1] = D_800B51C6[0] - camera->height;
                camera->home.w[2] = D_800B51C8[0];
            }
        }
    }
}

extern s32 D_800A396C[], D_800A3964[]; /* single words of the camera block; [] keeps lui addressing (outside the gp window) */
extern s8 Camera_blend_ticks[], Player_camera_probe_mode[];

/* Puts the camera's distances back to their defaults: D_800A396C 0x30, the follow distance Camera_follow_distance and D_800A3964 0x200, the byte
 * Camera_blend_ticks -1, and clears the player's byte Player_camera_probe_mode (the one Camera_scene_step tests for 1 while it follows the player).
 * MATCHING (m7-swfix17; was FUNCTIONAL): the C was already byte for byte the asm with the []-declared externs, the form docs/compiler.md
 * ("Extern redeclaration") prescribes for objects reached by absolute address; it was kept FUNCTIONAL only for that declaration. */
void Camera_distances_reset(void) {
    D_800A396C[0] = 0x30;
    Camera_follow_distance = 0x200;
    D_800A3964[0] = 0x200;
    Camera_blend_ticks[0] = -1;
    Player_camera_probe_mode[0] = 0;
}

extern s8 D_800A3959[];

/* Puts the camera back behind the player: the defaults of Camera_distances_reset (D_800A396C 0x30, Camera_follow_distance and D_800A3964 0x200, Camera_blend_ticks -1,
 * the player's byte Player_camera_probe_mode 0) plus D_800A3959 0 and the height offset D_800A39B4 0x96; the player's position (Player_work_pos/C6/C8) goes into
 * the camera's position, its target and the vector Camera_follow_position, and the camera yaw Camera_yaw is the player's yaw D_800B5206 plus 0x800 (behind).
 * MATCHING (m7-swfix17; was FUNCTIONAL): the C was already byte for byte the asm with the []-declared externs, the form docs/compiler.md
 * ("Extern redeclaration") prescribes for objects reached by absolute address; it was kept FUNCTIONAL only for that declaration. Its native
 * test src/pc/functest/Camera_reset_to_player.c is kept. */
void Camera_reset_to_player(void) {
    PC_HOOK(interp_event, 1);
    PC_HOOK(key_cut);
    D_800A396C[0] = 0x30;
    Camera_follow_distance = 0x200;
    D_800A3964[0] = 0x200;
    Camera_blend_ticks[0] = -1;
    D_800A3959[0] = 0;
    Player_camera_probe_mode[0] = 0;
    D_800A39B4[0] = 0x96;
    Camera_eye_target[0].tx = Player_work_pos[0];
    Camera_eye_target[0].x = Player_work_pos[0];
    Camera_follow_position[0] = Player_work_pos[0];
    Camera_eye_target[0].ty = D_800B51C6[0];
    Camera_eye_target[0].y = D_800B51C6[0];
    Camera_follow_position_y[0] = D_800B51C6[0];
    Camera_eye_target[0].tz = D_800B51C8[0];
    Camera_eye_target[0].z = D_800B51C8[0];
    Camera_follow_position_z[0] = D_800B51C8[0];
    Camera_yaw[0] = D_800B5206[0] + 0x800;
}

extern s8 D_800A395F[]; /* extent unknown; incomplete array preserves absolute addressing */

/* Set the camera's vertical shake offset from positive power.
 * The camera step subtracts this byte from aim height, then decays it. */
void Camera_set_shake_offset(s32 power) {
    if (power > 0) {
        D_800A395F[0] = power;
    }
}

/* For positive power and a point within far, set the vertical shake offset
 * from the distance to the camera eye at scratchpad +0x28. The asm stores each
 * difference to the stack and squares the register copy (dx, dy, dz). The
 * below-near branch writes a stack slot and leaves the measured distance in
 * the quotient. The division traps if near equals far. */
void Camera_set_shake_from_distance(s32 power, u32 near, u32 far, s16 *pos) {
    VECTOR d; /* dead stores, as in the original: the asm writes the three differences (and N below near) to sp+0x10..0x18 and never reads them */
    u32 dist;
    s32 dx, dy, dz;

    if (power > 0) {
        d.vx = dx = *(s16 *)MEMMAP_PTR(SCRATCHPAD(0x28)) - pos[0];
        d.vy = dy = *(s16 *)MEMMAP_PTR(SCRATCHPAD(0x2A)) - pos[1];
        d.vz = dz = *(s16 *)MEMMAP_PTR(SCRATCHPAD(0x2C)) - pos[2];
        dist = SquareRoot0(dx * dx + dy * dy + dz * dz);
        if (dist <= far) {
            if (dist < near) {
                d.vz = near;
            }
            D_800A395F[0] = ((far - dist) * power) / (far - near);
        }
    }
}

extern s32 Camera_command_head;
extern u32 Camera_command_count;
/* Eight PS1 command addresses. A 32-byte declaration would use gp-relative addressing. */
extern s32 Camera_command_addresses[];

/* Queues the address of a camera command at the slot after the pending
 * entries. Returns 1 on success or 0 when all eight slots are occupied. */
s32 Camera_queue_command(s32 command_address) {
    u32 count = Camera_command_count;

    if (count >= 8) {
        return 0;
    }
    Camera_command_count = count + 1;
    Camera_command_addresses[(Camera_command_head + count) & 7] = command_address;
    return 1;
}

/* Camera setup and actor action changes use this to discard pending
 * commands and queue a single command record. */
void Camera_replace_queued_command(s32 command_address) {
    Camera_command_head = 0;
    Camera_command_count = 0;
    Camera_queue_command(command_address);
}

/* Run the pending command at the head at the start of the scene camera
 * step. Decrement the count and keep the head index. Commands set the
 * follow state or save and restore the camera block. Empty cases keep
 * the original jump-table bounds. */
void Camera_run_queued_command(void) {
    if (Camera_command_count == 0) {
        return;
    }
    Camera_command_count--;
    switch (*(u32 *)PS1_P(u8, Camera_command_addresses[Camera_command_head])) {
    case 0:
        break;
    case 1:
        Camera_work.follow_state = 0;
        break;
    case 3:
        Camera_saved_work = Camera_work;
        Camera_work.follow_state = 6;
        break;
    case 4:
        PC_HOOK(key_cut);
        Camera_work = Camera_saved_work;
        PC_HOOK(interp_event, 4);
        Camera_work.follow_state = 4;
        break;
    case 2:
        Camera_work.follow_state = 4;
        break;
    case 6:
        break;
    }
}

extern s8 D_800A395A[], D_800A395B[];

/* Return the camera word used as shot pitch by the shell spawn routines.
 * When the camera flag at +8 is clear, the shot pitch is zero. */
/* FAKEMATCH(parked-const): the local one supplies the always-true guard on the enabled return path (refused 2026-11-04). */
s32 Camera_get_shot_pitch(void) {
    s32 v;
    s32 one;

#ifdef VERSION_PC
    if (PC_HOOK(shot_pitch, &v)) { /* 2.0 aim: the shot takes the 2.0 pitch, the aim camera up or not (include/pc_hooks.h) */
        return v;
    }
#endif
    one = 1;
    if (Camera_shot_pitch_enabled[0] != 0) {
        v = D_800A396C[0];
        if (one) {
            return v;
        }
    }
    return 0;
}

/* Set the current follow pose weight and the reduction from the
 * default total weight of 0x100. */
void Camera_set_follow_blend_weights(s8 follow_weight, s8 total_reduction) {
    D_800A395A[0] = follow_weight;
    D_800A395B[0] = total_reduction;
}

extern s32 Camera_follow_position[]; /* extent unknown; incomplete array preserves absolute addressing */
extern s32 D_800A3964[]; /* extent unknown; incomplete array preserves absolute addressing */
extern s32 Camera_yaw[]; /* extent unknown; incomplete array preserves absolute addressing */
extern s32 D_800A396C[]; /* extent unknown; incomplete array preserves absolute addressing */

/* Copy the current follow position and store the distance, yaw and pitch
 * used to aim the camera each frame. */
void Camera_set_follow_pose(s32 *position, s32 distance, s32 yaw, s32 pitch) {
    PC_HOOK(interp_event, 8);
    memcpy(Camera_follow_position, position, 16);
    D_800A3964[0] = distance;
    Camera_yaw[0] = yaw;
    D_800A396C[0] = pitch;
}

extern s32 Camera_follow_blend_position[]; /* extent unknown; incomplete array preserves absolute addressing */
extern s32 D_800A3988[]; /* extent unknown; incomplete array preserves absolute addressing */
extern s32 Camera_follow_blend_yaw[]; /* extent unknown; incomplete array preserves absolute addressing */
extern s32 Camera_follow_blend_pitch[]; /* extent unknown; incomplete array preserves absolute addressing */

/* Copy the origin position and store its distance, yaw and pitch. The scene
 * step blends this pose with the current follow pose when its weight is set. */
void Camera_set_follow_blend_origin(s32 *position, s32 distance, s32 yaw, s32 pitch) {
    memcpy(Camera_follow_blend_position, position, 16);
    D_800A3988[0] = distance;
    Camera_follow_blend_yaw[0] = yaw;
    Camera_follow_blend_pitch[0] = pitch;
}

extern s32 Camera_move_start_distance[]; /* extent unknown; incomplete array preserves absolute addressing */
extern s32 Camera_move_start_yaw[]; /* extent unknown; incomplete array preserves absolute addressing */
extern s32 Camera_move_start_pitch[]; /* extent unknown; incomplete array preserves absolute addressing */

/* Copy the starting position and set the distance, yaw and pitch for
 * the camera move. The st05 title setup calls this at player handoff. */
void Camera_set_move_start(VECTOR *position, s32 distance, s32 yaw, s32 pitch) {
    PC_HOOK(interp_event, 5);
    memcpy(Camera_eye_target, position, 16);
    Camera_move_start_distance[0] = distance;
    Camera_move_start_yaw[0] = yaw;
    Camera_move_start_pitch[0] = pitch;
}

extern s32 D_800A39B0[]; /* extent unknown; incomplete array preserves absolute addressing */
extern s32 D_800A3970[]; /* extent unknown; incomplete array preserves absolute addressing */
extern s32 Camera_yaw_offset[]; /* extent unknown; incomplete array preserves absolute addressing */
extern s32 Camera_pitch_offset[]; /* extent unknown; incomplete array preserves absolute addressing */

/* Stage a vector at CameraWork +0x58 and a word at +0x18.
 * Camera_scene_step adds the last two inputs to yaw and pitch in the
 * unblended aim path. The roles of the first two inputs are unresolved. */
void func_80039CA0(s32 *vector, s32 word, s32 yaw_offset, s32 pitch_offset) {
    memcpy(D_800A39B0, vector, 16);
    D_800A3970[0] = word;
    Camera_yaw_offset[0] = yaw_offset;
    Camera_pitch_offset[0] = pitch_offset;
}

extern s32 Camera_move_destination_distance[]; /* extent unknown; incomplete array preserves absolute addressing */
extern s32 Camera_move_destination_yaw[]; /* extent unknown; incomplete array preserves absolute addressing */
extern s32 Camera_move_destination_pitch[]; /* extent unknown; incomplete array preserves absolute addressing */

/* Copy the destination vector and set the distance, yaw and pitch used
 * by Camera_scene_step's move interpolation. The vector copy starts at
 * CamPos.tx and spans the whole 16-byte destination. */
void Camera_set_move_destination(s32 *target, s32 distance, s32 yaw, s32 pitch) {
    memcpy(&Camera_eye_target[0].tx, target, 16);
    Camera_move_destination_distance[0] = distance;
    Camera_move_destination_yaw[0] = yaw;
    Camera_move_destination_pitch[0] = pitch;
}

/* Adds the displacement at `disp` (three halfwords) to both camera triples: the position Camera_eye_target and the target D_800A39E0 (CamPos). */
void Camera_translate(s16 *disp) {
    Camera_eye_target[0].x += disp[0];
    Camera_eye_target[0].y += disp[1];
    Camera_eye_target[0].z += disp[2];
    Camera_eye_target[0].tx += disp[0];
    Camera_eye_target[0].ty += disp[1];
    Camera_eye_target[0].tz += disp[2];
}

/* One unsigned byte at Scene_work + 1. The unsized declaration preserves
 * absolute addressing at -G32; scalar u8 gives R_MIPS_GPREL16 overflow in
 * Camera_restore_scene_state and Camera_move_end_scene_restore. */
extern u8 Scene_mode[];
extern s32 Camera_held_scene_byte, Camera_held_scene_mode;
extern u8 D_800C4C48[];

/* Reset the follow distance to 0x200, clear the player camera flag and
 * restore the state and transition mode saved by Camera_move_start_scene_hold.
 * No caller has been identified in the main executable or overlays. */
void Camera_restore_scene_state(void) {
    Camera_follow_distance = 0x200;
    Player_camera_probe_mode[0] = 0;
    Scene_mode[0] = Camera_held_scene_mode;
    D_800C4C48[0] = Camera_held_scene_byte;
}

void Camera_start_player(void);

/* Restores the scene bytes Scene_mode and D_800C4C48 that Camera_move_start_scene_hold saved in Camera_held_scene_mode and Camera_held_scene_byte, then starts the camera on the player (Camera_start_player).
 * Declared with a result like its callers' declarations (the result is not used and the function sets none: v0 is whatever Camera_start_player left). */
s32 Camera_move_end_scene_restore(void) {
    Scene_mode[0] = Camera_held_scene_mode;
    D_800C4C48[0] = Camera_held_scene_byte;
    Camera_start_player();
}

#ifndef CAMB
#define CAMB(off) (*((u8 *)&Camera_work + (off))) /* PS1-layout */
#endif

/* Starts the camera on the player using its home position. Lowers the target by 0x96
 * and points opposite the player's heading, taking the shorter turn. */
void Camera_start_player(void) {
    CameraWork *camera = &Camera_work;
    s32 cur, yaw;

    PC_HOOK(interp_event, 2);
    PC_HOOK(key_cut);
    camera->mode = 2;
    camera->ticks = 0x40;
    camera->position = camera->home;
    /* Set the camera defaults before copying its tuning values. */
    Camera_follow_distance = 0x200;
    camera->height = 0x96;
    camera->distance = 0x200;
    camera->destinationPitch = 0x30;
    camera->transition = -4;
    camera->moveStartDistance = camera->followDistance;
    cur = camera->heading & 0xFFF;
    camera->target.w[0] = Player_work_pos[0];
    Player_camera_probe_mode[0] = 0;
    camera->yaw = cur;
    camera->moveStartPitch = camera->pitch;
    camera->target.w[1] = D_800B51C6[0] - 0x96;
    camera->target.w[2] = D_800B51C8[0];
    yaw = (D_800B5206[0] + 0x800) & 0xFFF;
    camera->goal = yaw;
    if (yaw < cur) {
        s32 d = cur - yaw;
        s32 lo = cur - 0x1000;
        if (yaw - lo < d) {
            camera->goal = yaw + 0x1000;
        }
    } else {
        s32 d = yaw - cur;
        s32 hi = yaw - 0x1000;
        if (cur - hi < d) {
            camera->yaw = cur + 0x1000;
        }
    }
}

void Camera_move_start(s32 *target, s32 dist, s32 yaw, s32 pitch);

/* Saves the scene record's transition mode (byte 1, Scene_mode) and state (byte 0) in Camera_held_scene_mode / Camera_held_scene_byte, sets the mode to 0xFF and the state to 1,
 * then starts the camera move (Camera_move_start, same arguments). Camera_move_end_scene_restore puts the two bytes back. Byte 1's address stays in a
 * register for its load and store, byte 0 is addressed by name, as in the asm. */
void Camera_move_start_scene_hold(s32 *target, s32 dist, s32 yaw, s32 pitch) {
    s32 saved_mode;
    s32 saved_state;

    saved_mode = D_800C4C48[1];
    D_800C4C48[1] = 0xFF;
    saved_state = D_800C4C48[0];
    D_800C4C48[0] = 1;
    Camera_held_scene_mode = saved_mode;
    Camera_held_scene_byte = saved_state;
    Camera_move_start(target, dist, yaw, pitch);
}


/* Starts a camera move to a new aim (PS1-layout offsets of the camera block): target is the 16-byte target vector (+0x88), dist the distance (+0x3C), yaw the goal yaw
 * (masked to 0xFFF, +0x40) and pitch the pitch word (+0x44); the current position vector (+0x48) is copied to +0x68, the old defaults are loaded (+1 = 1, +0xA = 0x40,
 * Camera_follow_distance = 0x200, Player_camera_probe_mode = 0, +0x24 = +0xC, +0x28 = +0x10 masked, +0x2C = +0x14, +9 = -4), and the yaw takes the short way round: the goal (+0x40) or the
 * current yaw (+0x28) is moved by a full turn (0x1000) when they are more than half a turn apart. The target is copied as a whole 16-byte vector (three coordinates and a pad word):
 * a caller passes a four-word buffer. Callers: Moji_cmd_A5_aim_camera, the title controller's func_8010263C (st03) and st08's func_80102498. */
void Camera_move_start(s32 *target, s32 dist, s32 yaw, s32 pitch) {
    s32 cur;

    yaw &= 0xFFF;
    CAMB(1) = 1;
    CAMB(0xA) = 0x40;
    Camera_work.position = Camera_work.home;
    Camera_follow_distance = 0x200;
    Player_camera_probe_mode[0] = 0;
    Camera_work.moveStartDistance = Camera_work.followDistance;
    Camera_work.yaw = Camera_work.heading & 0xFFF;
    Camera_work.moveStartPitch = Camera_work.pitch;
    Camera_work.target = *(Vec16 *)target;
    cur = Camera_work.yaw;
    Camera_work.distance = dist;
    Camera_work.goal = yaw;
    Camera_work.destinationPitch = pitch;
    Camera_work.transition = -4;
    if (yaw < cur) {
        s32 d = cur - yaw;
        s32 lo = cur - 0x1000;
        if (yaw - lo < d) {
            Camera_work.goal = yaw + 0x1000;
        }
    } else {
        s32 d = yaw - cur;
        s32 hi = yaw - 0x1000;
        if (cur - hi < d) {
            Camera_work.yaw = cur + 0x1000;
        }
    }
}

extern s8 Camera_blend_ticks[]; /* extent unknown; incomplete array preserves absolute addressing */

/* Returns 1 while the camera's blend counter (`ticks`, CameraWork +0xA, Camera_blend_ticks) is 0 or more, else 0. The camera starts set it to
 * 0x40; in its follow state 0, Camera_scene_step adds the step `transition` each frame (clamped at 0) and stores -1 on the frame after it
 * is 0; Camera_reset_follow_state and Camera_distances_reset store -1.
 * Stage and scene handlers wait for 0 before their next step. Proposed name `Camera_is_blending`, not applied: callers in other lanes'
 * live functions and their devicelint findings (docs/naming-log.md, m7-mainname25 r1). */
u32 Camera_is_blending(void) {
    return (u32) ~Camera_blend_ticks[0] >> 31;
}

/* Limits the yaw `yaw` (12-bit angle, on a circle of 0x1000) to the camera's own yaw Camera_yaw: the way round that is shorter picks the side;
 * `step` is the largest step allowed from the current yaw, `margin` the margin kept beyond it when the target is on the far side. Returns the
 * angle to use. Called by the scene camera's step Camera_scene_step with the player's yaw turned round (+0x800).
 * MATCHING (m7-swfix17; was FUNCTIONAL): the camera yaw word is read through the []-declared extern, which the old comment called not a
 * MATCHING form; it is the form docs/compiler.md ("Extern redeclaration") prescribes for an object reached by absolute address. The FUNCTIONAL
 * C (a flag and a shared tail) was 45 lines off; this one returns from each case (gcc merges the three `return want; ... return out;` tails into the asm's
 * one), computes the first far arc in two statements through `out` (one expression, `want - (cam - 0x1000)`, is folded to
 * `(want + 0x1000) - cam`; `out` puts the temporary in v0), and sets `out = want` before the last limit. Its native test src/pc/functest/Camera_yaw_limit.c is kept. */
s32 Camera_yaw_limit(s32 yaw, s32 margin, s32 step) {
    s32 want = yaw & 0xFFF;
    s32 cam = Camera_yaw[0] & 0xFFF;
    s32 down, up, out, want_low, limit;

    if (want < cam) {
        down = cam - want;
        out = cam - 0x1000;
        up = want - out;
        if (up < down) {
            if (step < up) {
                return want - step;
            }
            out = cam + margin;
            if (want + 0x1000 < out) {
                return want;
            }
            return out;
        }
        if (step < down) {
            return want + step;
        }
        out = cam - margin;
        if (out < want) {
            return want;
        }
        return out;
    } else {
        down = want - cam;
        want_low = want - 0x1000;
        up = cam - want_low;
        if (up < down) {
            if (step < up) {
                return want + step;
            }
            out = cam - margin;
            if (out < want_low) {
                return want;
            }
            return out;
        }
        if (step < down) {
            return want - step;
        }
        out = want;
        limit = cam + margin;
        if (out < limit) {
            return out;
        }
        return limit;
    }
}

/* The shorter angular distance (on a circle of 0x1000) between the yaw `yaw` and the camera's own yaw Camera_yaw. Called by the scene camera's
 * step Camera_scene_step with the player's yaw turned round (+0x800).
 * MATCHING (m7-swfix17; was FUNCTIONAL): the camera yaw word is read through the []-declared extern, which the old comment called not a
 * MATCHING form; it is the form docs/compiler.md ("Extern redeclaration") prescribes for an object reached by absolute address. The far way
 * round is two statements (as one expression, `want - (cam - 0x1000)`, gcc folds it to `(want + 0x1000) - cam`) and the smaller distance is returned
 * from either branch. Its native test src/pc/functest/Camera_yaw_distance.c (all 4096 x 4096 masked pairs) is kept.
 * `cam_yaw`: its one caller passes the camera's yaw word (+0x10) in a1 as well (prototypes follow the callers' asm); the body never reads a1
 * and takes the same word from the block itself. */
s32 Camera_yaw_distance(s32 yaw, s32 cam_yaw) {
    s32 want = yaw & 0xFFF;
    s32 cam = Camera_yaw[0] & 0xFFF;
    s32 near, far;

    near = cam - want;
    if (want < cam) {
        far = cam - 0x1000;
        far = want - far;
    } else {
        near = want - cam;
        far = want - 0x1000;
        far = cam - far;
    }
    if (far < near) {
        return far;
    }
    return near;
}

/* Copies the current camera setup and resets its target to the player's position
 * lowered by 0x96. Aims opposite the player's heading along the shorter arc,
 * keeping the yaw values on exact half-turn ties. */
void Camera_reset_behind_player(void) {
    CameraWork *camera = &Camera_work;
    s32 current, goal;
    PC_HOOK(interp_event, 3);
    PC_HOOK(key_cut);
    camera->mode = 2;
    camera->ticks = 0x40;
    memcpy(&camera->position, Camera_orbit_vector, sizeof(camera->position));
    /* Set the camera defaults before copying its tuning values. */
    Camera_follow_distance = 0x200;
    camera->height = 0x96;
    camera->distance = 0x200;
    camera->destinationPitch = 0x30;
    camera->transition = -4;
    camera->moveStartDistance = Camera_orbit_distance;
    current = Camera_orbit_yaw & 0xFFF;
    camera->target.w[0] = Player_work_pos[0];
    Player_camera_probe_mode[0] = 0;
    camera->yaw = current;
    camera->moveStartPitch = Camera_orbit_pitch;
    camera->target.w[1] = D_800B51C6[0] - 0x96;
    camera->target.w[2] = D_800B51C8[0];
    goal = (D_800B5206[0] + 0x800) & 0xFFF;
    camera->goal = goal;
    if (goal < current) {
        if (current - goal > goal + 0x1000 - current)
            camera->goal = goal + 0x1000;
    } else {
        if (goal - current > current + 0x1000 - goal)
            camera->yaw = current + 0x1000;
    }
}

extern u8 D_8015C006[], D_8015C008[]; /* 0x800 records of 12 bytes: +2 a halfword (set below), +4 a stored address; outside the gp window: [] */
extern u8 D_8013A004[];               /* 0x200 entries of 8 bytes: +4 a word naming an object (0 ends the search) */
void Light_stage_models(void);
void Light_reset_defaults(void);

/* MATCHING (m7-swfix18; was FUNCTIONAL): the records indexed by number at their literal addresses (IdxRecord from STAGE_IDX, HedRecord
 * from STAGE_HED, include/stagedata.h). cc1 then forms the byte offsets i * 12 and j * 8 as induction variables (the asm's a3 and a1) and
 * each access as `lui at; addu at,offset,at` (the offset first), as the original does. The byte-offset loops over the []-declared symbols
 * (D_8015C008 + o) were 24 differing lines, 196 vs 204 B (the symbol puts the base first, and cc1 strength-reduces the first read to a pointer);
 * the same byte-offset loops over the literal addresses 26 lines, 176 B (in place, temporary edits, `tools/diff.py Stage_idx_hed_init`). */
/* For each of the 0x800 IDX records whose node word is set, looks that address (low 24 bits) up in the stage's HED records (up to 0x200, a
 * zero node word ends them); on a hit the IDX record's halfword d (+6) is set to the halfword at +2 of the node's first sublist (sub[0]).
 * Then runs Light_reset_defaults and Light_stage_models. */
void Stage_idx_hed_init(void) {
    s32 i, j;

    for (i = 0; i < 0x800; i++) {
        PC_HOOK(cpu_idx_record);
        if (((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i].node == 0) {
            continue;
        }
        for (j = 0; j < 0x200; j++) {
            u32 node = ((HedRecord *)MEMMAP_PTR(STAGE_HED))[j].node;

            PC_HOOK(cpu_idx_hed_step);
            if (node == 0) {
                break;
            }
            if ((node & PSX_TAG_ADDR_MASK) == (((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i].node & PSX_TAG_ADDR_MASK)) {
                ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i].d = PS1_P(u16, PS1_P(StgNode, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i].node)->sub[0])[1];
                break;
            }
        }
    }
    Light_reset_defaults();
    Light_stage_models();
}

extern u8 Light0_colour_r, Light0_colour_g[], Light0_colour_b[], Light1_colour_r[], Light1_colour_g[], Light1_colour_b[], Light2_colour_r[], Light2_colour_g[], Light2_colour_b[];
extern s16 Light0_dir_x, Light0_dir_y[], Light0_dir_z[], Light1_dir_x[], Light1_dir_y[], Light1_dir_z[], Light2_dir_x[], Light2_dir_y[], Light2_dir_z[];
extern s32 Light_back_colour_r, Light_back_colour_g[], Light_back_colour_b[];

/* Loads the default scene lighting that Light_stage_models hands to the GTE: the light matrix (nine halfwords from Light0_dir_x: light 0 along
 * (0x93C, 0x93C, 0x93C), light 1 along (0x93C, 0x93C, -0x93C), light 2 zero), the colour matrix bytes from Light0_colour_r (light 0 grey 0xA0,
 * light 1 grey 0x60, light 2 black; Light_stage_models scales them by 16) and the back colour words from Light_back_colour_r (0xA0 each). The [] externs
 * are objects outside the -G32 gp window that the original reaches through lui.
 * MATCHING (m7-swfix17; was FUNCTIONAL): the one differing line was the bytes' type (s8 loads 0xA0 as -0x60); the colour bytes are u8,
 * as Light_stage_models reads them, and the [] externs are the form docs/compiler.md ("Extern redeclaration") prescribes. */
void Light_reset_defaults(void) {
    Light0_dir_x = 0x93C;
    Light0_dir_y[0] = 0x93C;
    Light0_dir_z[0] = 0x93C;
    Light1_dir_x[0] = 0x93C;
    Light1_dir_y[0] = 0x93C;
    Light1_dir_z[0] = -0x93C;
    Light0_colour_r = 0xA0;
    Light0_colour_g[0] = 0xA0;
    Light0_colour_b[0] = 0xA0;
    Light1_colour_r[0] = 0x60;
    Light1_colour_g[0] = 0x60;
    Light1_colour_b[0] = 0x60;
    Light2_dir_x[0] = 0;
    Light2_dir_y[0] = 0;
    Light2_dir_z[0] = 0;
    Light2_colour_r[0] = 0;
    Light2_colour_g[0] = 0;
    Light2_colour_b[0] = 0;
    Light_back_colour_r = 0xA0;
    Light_back_colour_g[0] = 0xA0;
    Light_back_colour_b[0] = 0xA0;
}

/* Loads the scene's GTE lighting and walks linked model blocks in STAGE_HED.
 * Stage_idx_hed_init calls it after resetting the lighting. In each block,
 * six tagged headers supply the primitive lists lit by Light_bake_item_faces. */
void Light_stage_models(void) {
    MATRIX matrix;
    HedRecord *entry;
    u32 slot_index;

    SetBackColor(Light_back_colour_r, Light_back_colour_g[0], Light_back_colour_b[0]);
    matrix.m[0][0] = Light0_dir_x;
    matrix.m[0][1] = Light0_dir_y[0];
    matrix.m[0][2] = Light0_dir_z[0];
    matrix.m[1][0] = Light1_dir_x[0];
    matrix.m[1][1] = Light1_dir_y[0];
    matrix.m[1][2] = Light1_dir_z[0];
    matrix.m[2][0] = Light2_dir_x[0];
    matrix.m[2][1] = Light2_dir_y[0];
    matrix.m[2][2] = Light2_dir_z[0];
    SetLightMatrix(&matrix);
    matrix.m[0][0] = Light0_colour_r << 4;
    matrix.m[1][0] = Light0_colour_g[0] << 4;
    matrix.m[2][0] = Light0_colour_b[0] << 4;
    matrix.m[0][1] = Light1_colour_r[0] << 4;
    matrix.m[1][1] = Light1_colour_g[0] << 4;
    matrix.m[2][1] = Light1_colour_b[0] << 4;
    matrix.m[0][2] = Light2_colour_r[0] << 4;
    matrix.m[1][2] = Light2_colour_g[0] << 4;
    matrix.m[2][2] = Light2_colour_b[0] << 4;
    SetColorMatrix(&matrix);
    /* NEEDED: caching entry->node changes 35 lines, 524 -> 504 B (formlint). */
    for (entry = MEMMAP_PTR(STAGE_HED); entry->node != 0; entry++) {
        u32 *block_words = PS1_KUSEG_P(u32, (entry->node & PSX_TAG_ADDR_MASK));

        for (slot_index = 6; slot_index < 12; slot_index++) {
            u32 *words = PS1_KUSEG_P(u32, (block_words[slot_index] & PSX_TAG_ADDR_MASK));
            u32 header_word = words[0];
            u32 twice_count = (header_word & 0x3F00) >> 7;
            u32 item_word;

            /* The header value is consumed before words becomes the item cursor. */
            words += 1 + (header_word & 0xFF);

            for (item_word = 0; item_word < twice_count; item_word += 2) {
                Light_bake_item_faces(&words[item_word]);
            }
        }
    }
}

/* Loads the scene's GTE lighting and walks six fixed model lists.
 * Support_screen_state calls it for the lists at DRAW_LIST_FIRST. Each
 * tagged header supplies primitive lists lit by Light_bake_item_faces. */
void Light_fixed_models(void) {
    MATRIX matrix;
    u32 slot_index = 6;
    u32 address_mask = PSX_TAG_ADDR_MASK; /* Header address bits; const: 6 differing lines, 468 -> 468 B. */
    u32 *header_slot = MEMMAP_PTR(DRAW_LIST_FIRST);

    SetBackColor(Light_back_colour_r, Light_back_colour_g[0], Light_back_colour_b[0]);
    matrix.m[0][0] = Light0_dir_x;
    matrix.m[0][1] = Light0_dir_y[0];
    matrix.m[0][2] = Light0_dir_z[0];
    matrix.m[1][0] = Light1_dir_x[0];
    matrix.m[1][1] = Light1_dir_y[0];
    matrix.m[1][2] = Light1_dir_z[0];
    matrix.m[2][0] = Light2_dir_x[0];
    matrix.m[2][1] = Light2_dir_y[0];
    matrix.m[2][2] = Light2_dir_z[0];
    SetLightMatrix(&matrix);
    matrix.m[0][0] = Light0_colour_r << 4;
    matrix.m[1][0] = Light0_colour_g[0] << 4;
    matrix.m[2][0] = Light0_colour_b[0] << 4;
    matrix.m[0][1] = Light1_colour_r[0] << 4;
    matrix.m[1][1] = Light1_colour_g[0] << 4;
    matrix.m[2][1] = Light1_colour_b[0] << 4;
    matrix.m[0][2] = Light2_colour_r[0] << 4;
    matrix.m[1][2] = Light2_colour_g[0] << 4;
    matrix.m[2][2] = Light2_colour_b[0] << 4;
    SetColorMatrix(&matrix);
    for (; slot_index < 12; slot_index++, header_slot++) {
        u32 *words = PS1_KUSEG_P(u32, *header_slot & address_mask);
        u32 header_word = words[0];
        u32 twice_count = (header_word & 0x3F00) >> 7;
        u32 item_word;

        /* The header value is consumed before words becomes the item cursor. */
        words += 1 + (header_word & 0xFF);
        for (item_word = 0; item_word < twice_count; item_word += 2) {
            Light_bake_item_faces(&words[item_word]);
        }
    }
}

/* An item (two list words; item[1]: a primitive count in the top byte, the address of the primitive array below it): lights each 16-byte primitive: a flags
 * word (skipped when bit 26 is set and bit 24 is clear), then three packed corners (signed bytes, the y bytes negated); the face normal (the cross
 * product of two edges, scaled down to keep its largest component under 0x6883, then VectorNormal) goes through NormalColorCol with a
 * mid-grey colour and the result replaces the low 24 bits of the flags word. */
/* FAKEMATCH(ps1-split, edited body): the lit colour is read whole through PS1_GET_BYTE_QUAD_WORD (R1) and in.cd keeps the original's unset slot through PS1_RESIDUE (R2) (user 2026-11-19). Fixture src/pc/functest/Light_bake_item_faces.c (docs/hard-m7-mainretry4.md). */
void Light_bake_item_faces(u32 *item) {
    SVECTOR v[3];
    CVECTOR in, out;
    VECTOR e1, e2, n, ns;
    typedef struct { u32 flags; s32 a, b, c; } Prim;
    PS1_LAYOUT(Prim, 16);
    u32 w = item[1]; /* the callers pass &words[i] of a u32 list; item[0] is not read here */
    s32 cnt = w >> 24;
    Prim *prim = PS1_KUSEG_P(Prim, w & PSX_TAG_ADDR_MASK);

    in.r = 0x80;
    in.g = 0x80;
    in.b = 0x80;
    PS1_RESIDUE(in.cd);
    PC_HOOK(cpu_light_item);
    while (cnt-- != 0) {
        s32 m, s;

        if ((s32)(prim->flags << 5) >= 0 || (s32)(prim->flags << 7) < 0) {
            s32 wv;

            PC_HOOK(cpu_light_prim);
            wv = prim->a;
            v[0].vx = (s8)wv;
            v[0].vy = -(s32)(u8)(wv >> 8); /* the (s8) casts sign-extend the packed corner bytes; each is needed (without one: 22 to 42 lines, 768 to 776 B) */
            v[0].vz = (s8)(wv >> 16);
            v[1].vx = (s8)(wv >> 24);
            wv = prim->b;
            v[1].vy = -(s32)(u8)wv;
            v[1].vz = (s8)(wv >> 8); /* signed bytes as above (without one: 22 or 42 lines, 776 or 768 B) */
            v[2].vx = (s8)(wv >> 16);
            v[2].vy = -(s32)(u8)(wv >> 24);
            wv = prim->c;
            v[2].vz = (s8)wv; /* signed byte (without the cast: 13 lines, 772 B) */
            e1.vx = v[1].vx - v[0].vx;
            e1.vy = v[1].vy - v[0].vy;
            e1.vz = v[1].vz - v[0].vz;
            e2.vx = v[2].vx - v[0].vx;
            e2.vy = v[2].vy - v[0].vy;
            e2.vz = v[2].vz - v[0].vz;
            OuterProduct0(&e1, &e2, &n);
            m = (((n.vx < 0 ? -n.vx : n.vx) > (n.vy < 0 ? -n.vy : n.vy) ? /* every arm reads n again (a cached local per component: 43 or 44 lines, 784 to 788 B) */
                  (n.vx < 0 ? -n.vx : n.vx) : (n.vy < 0 ? -n.vy : n.vy)) > (n.vz < 0 ? -n.vz : n.vz) ?
                 ((n.vx < 0 ? -n.vx : n.vx) > (n.vy < 0 ? -n.vy : n.vy) ?
                  (n.vx < 0 ? -n.vx : n.vx) : (n.vy < 0 ? -n.vy : n.vy)) :
                 (n.vz < 0 ? -n.vz : n.vz));
            s = 0;
            if (m >= 0x6883) {
                do {
                    m >>= 1;
                    s++;
                } while (m >= 0x6883);
            }
            ns.vx = n.vx >> s;
            ns.vy = n.vy >> s;
            ns.vz = n.vz >> s;
            VectorNormal(&ns, &e1);
            v[0].vx = e1.vx;
            v[0].vy = e1.vy;
            v[0].vz = e1.vz;
            NormalColorCol(&v[0], &in, &out);
            prim->flags = (PS1_GET_BYTE_QUAD_WORD(out.r, out.g, out.b, out.cd) & PSX_TAG_ADDR_MASK) | (prim->flags & ~PSX_TAG_ADDR_MASK);
        } else {
            PC_HOOK(cpu_light_skip);
        }
        prim++;
    }
}

/* The node address the stage's HED table (include/stagedata.h, STAGE_HED) pairs with the key key: the first record whose key word equals it, going on
 * while the node word of the next record is not 0 (the {0, 0} terminator) and not past 0x800 records; 0 when there is none.
 * MATCHING (m7-farmperm3, a farm permuter best of score 10; the functest src/pc/functest/Stage_hed_find_node.c stays): the table is addressed from the literal at each of the three uses,
 * not through a pointer local (15 differing lines). */
s32 Stage_hed_find_node(s32 key) {
    u32 i;

    for (i = 0; ((HedRecord *)MEMMAP_PTR(STAGE_HED))[i].node != 0; i++) {
        if (i >= 0x800) {
            return 0;
        }
        if ((s32)((HedRecord *)MEMMAP_PTR(STAGE_HED))[i].key == key) {
            return (s32)((HedRecord *)MEMMAP_PTR(STAGE_HED))[i].node;
        }
    }
    return 0;
}

/* Replaces the address word of record `slot` of the IDX records (12 bytes each from STAGE_IDX, the node word at +8: D_8015C008) with the node
 * address Stage_hed_find_node finds for `key` (0 when the key is not in the HED table) and returns the word it replaced.
 * MATCHING (m7-swfix16; was FUNCTIONAL at 2 differing lines): the record is indexed from the literal address (IdxRecord at STAGE_IDX, the form
 * st00's St00_wait_flag_607_swap_idx_node matched with in m7-swfix14), which assembles to the asm's `addu at,s0,at`; the symbol forms `D_8015C008 + slot * 12`
 * give gas's `addu at,at,s0` (2 differing lines, docs/hard-ptrorder.md). `.venv/bin/python tools/diff.py Stage_idx_swap_node`: MATCH. */
s32 Stage_idx_swap_node(s32 slot, s32 key) {
    s32 old = ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[slot].node;

    ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[slot].node = Stage_hed_find_node(key);
    return old;
}

/* Sets the node word (+8) of IDX record `rec` to `node`.
 * The record is indexed from the literal address (IdxRecord at STAGE_IDX), the form Stage_idx_swap_node matched with: it assembles to the asm's `addu at,v0,at`. */
void Stage_idx_set_node(s32 rec, u32 node) {
    ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[rec].node = node;
}

extern u32 Stage_downtown_level_tag[], Stage_downtown_choice_tag[], Stage_city_hall_level_tag_0[], Stage_city_hall_level_tag_1[], Stage_city_hall_level_tag_2[], Stage_city_hall_choice_tag[]; /* outside the gp window: [] */
void Stage_apply_record_level(u32 *rec, u32 limit, u32 tag, s32 stage, s32 flag);
void Stage_apply_city_hall_level(u32 *rec, u32 limit, u32 tag, s32 stage);
s32 Stage_choice_get(s32 rec);
s32 Stage_choice_set(s32 stage, s32 rec, s32 state);
extern s8 Game_stage[], Stage_choice_group_by_stage[];
extern u8 Stage_city_hall_level_choices[][7]; /* Choice states indexed by level and IDX slot. */
extern s32 Stage_choice_words[]; /* per group, 0x80 words of 2-bit choices for the 16 records of a block (0x200 bytes a group) */

extern u32 Stage_choice_node_keys[2][2][4]; /* the 16 keys of Stage_idx_apply_choices's table: [untagged][choice - 1][group] */
extern s16 D_8015D554[], D_8015D7A0[]; /* two vectors of three halfwords in the stage window */
s32 Stage_hed_find_node(s32 key);
s32 Stage_choice_get_for_stage(s32 stage, s32 rec);
void Stage_choice_setup(void);
extern u8 Stage_downtown_setup_request[], Stage_city_hall_setup_request[]; /* Game_work +0x64 / +0x65, the timer set-up request bytes (scene.h): unsized, absolute at -G32 */

/* Picks, for each of the 0x800 records of D_8015C008 (see Stage_idx_hed_init; it stops at the first record whose address word is 0), one of four
 * table entries: a 2-bit choice from the stage's choice words (0: the record's halfword +6 to 0; 3: nothing; 1 and 2: the halfword to 0x64 / 0xC8 and the word
 * to an entry of the 16-entry table built from Stage_choice_node_keys by Stage_hed_find_node, the group from bits 15..14 of the word the object's pointer +0x18
 * names, the choice by the choice and by whether the object is a 0x8100xxxx-tagged one in stage 5 or 6). Before that, in stage 6, two
 * vectors in the stage window are set from Stage_choice_get_for_stage's answers for 0x1C7 and 0x1F8. The first record's word is 1 during the walk and
 * 0 after it. Nothing runs when the stage's group byte Stage_choice_group_by_stage is negative. */
#ifdef NON_MATCHING
void Stage_idx_apply_choices(void) {
    s32 tbl[2][2][4];
    s32 stage, grp, i, j, k;
    u32 bits;
    s32 *base;

    if (Stage_downtown_setup_request[0] != 0 || Stage_city_hall_setup_request[0] != 0) {
        Stage_choice_setup();
    }
    stage = Game_stage[0];
    grp = Stage_choice_group_by_stage[stage];
    if (grp < 0) {
        return;
    }
    ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[0].node = 1;
    for (i = 0; i < 2; i++) {
        for (j = 0; j < 2; j++) {
            for (k = 0; k < 4; k++) {
                tbl[i][j][k] = Stage_hed_find_node(Stage_choice_node_keys[i][j][k]);
            }
        }
    }
    if (Game_stage[0] == STAGE_CITY_HALL) {
        if ((u32)(Stage_choice_get_for_stage(6, 0x1C7) - 1) < 2) {
            D_8015D554[0] = -0x1200;
            D_8015D554[1] = -0x300;
            D_8015D554[2] = 0xA00;
        } else {
            D_8015D554[0] = -0x11F0;
            D_8015D554[1] = -0x300;
            D_8015D554[2] = 0xA10;
        }
        if ((u32)(Stage_choice_get_for_stage(6, 0x1F8) - 1) < 2) {
            D_8015D7A0[0] = 0x2000;
            D_8015D7A0[1] = -0x300;
            D_8015D7A0[2] = 0xE00;
        } else {
            D_8015D7A0[0] = 0x2010;
            D_8015D7A0[1] = -0x300;
            D_8015D7A0[2] = 0xE10;
        }
    }
    base = &Stage_choice_words[grp * 0x80];
    /* PS1-layout: the halfword +6 of record i + j reached as STAGE_IDX + 6 + (i + j) * 12 (IdxRecord is 12 bytes) */
    for (i = 0; i < 0x800; i += 16) { /* NEEDED: i and j reused from the table loops */
        bits = base[i >> 4];
        for (j = 0; j < 16; j++) {
            if (((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node == 0) {
                return;
            }
            if (i + j != 0) {
                switch ((bits >> (j * 2)) & 3) {
                case 0:
                    *(u16 *)((u8 *)MEMMAP_PTR(STAGE_IDX + 6) + (i + j) * 12) = 0;
                    break;
                case 1:
                    *(u16 *)((u8 *)MEMMAP_PTR(STAGE_IDX + 6) + (i + j) * 12) = 100;
                    if ((u32)(stage - 5) < 2 && (*PS1_P(u32, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node) & 0xFFFF0000) == 0x81000000) {
                        ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node =
                            tbl[0][0][(*PS1_KUSEG_P(u32, PS1_P(StgNode, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node)->sub[0] & PSX_TAG_ADDR_MASK) >> 14) & 3];
                    } else {
                        ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node =
                            tbl[1][0][(*PS1_KUSEG_P(u32, PS1_P(StgNode, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node)->sub[0] & PSX_TAG_ADDR_MASK) >> 14) & 3];
                    }
                    break;
                case 2:
                    *(u16 *)((u8 *)MEMMAP_PTR(STAGE_IDX + 6) + (i + j) * 12) = 200;
                    if ((u32)(stage - 5) < 2 && (*PS1_P(u32, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node) & 0xFFFF0000) == 0x81000000) {
                        ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node =
                            tbl[0][1][(*PS1_KUSEG_P(u32, PS1_P(StgNode, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node)->sub[0] & PSX_TAG_ADDR_MASK) >> 14) & 3];
                    } else {
                        ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node =
                            tbl[1][1][(*PS1_KUSEG_P(u32, PS1_P(StgNode, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i + j].node)->sub[0] & PSX_TAG_ADDR_MASK) >> 14) & 3];
                    }
                    break;
                }
            }
        }
    }
    ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[0].node = 0;
}
#else
/* PS1EXACT(M1 F060-Q1 / P5): two loop wrappers raise k's register priority. The d stores stride across records. */
void Stage_idx_apply_choices(void) {
    s32 tbl[2][2][4];
    s32 grp, stage, i, j, k;
    u32 bits;
    s32 *base;

    if (PS1_GET_BYTE_PAIR_HALF(Stage_downtown_setup_request[0], Stage_city_hall_setup_request[0]) != 0) {
        Stage_choice_setup();
    }
    stage = Game_stage[0];
    grp = Stage_choice_group_by_stage[stage];
    if (grp < 0) {
        return;
    }
    ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[0].node = 1;
    for (i = 0; i < 2; i++) {
        for (j = 0; j < 2; j++) {
            for (k = 0; k < 4; k++) {
                tbl[i][j][k] = Stage_hed_find_node(Stage_choice_node_keys[i][j][k]);
            }
        }
    }
    if (Game_stage[0] == STAGE_CITY_HALL) {
        if ((u32)(Stage_choice_get_for_stage(6, 0x1C7) - 1) < 2) {
            D_8015D554[0] = -0x1200;
            D_8015D554[1] = -0x300;
            D_8015D554[2] = 0xA00;
        } else {
            D_8015D554[0] = -0x11F0;
            D_8015D554[1] = -0x300;
            D_8015D554[2] = 0xA10;
        }
        if ((u32)(Stage_choice_get_for_stage(6, 0x1F8) - 1) < 2) {
            D_8015D7A0[0] = 0x2000;
            D_8015D7A0[1] = -0x300;
            D_8015D7A0[2] = 0xE00;
        } else {
            D_8015D7A0[0] = 0x2010;
            D_8015D7A0[1] = -0x300;
            D_8015D7A0[2] = 0xE10;
        }
    }
    base = &Stage_choice_words[grp * 0x80];
    /* PS1-layout: step six halfwords from the first d field for each 12-byte record. */
    for (k = 0; k < 0x800;) {
        bits = base[k >> 4];
        for (j = 0; j < 16; j++) {
            if (((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[k + j].node == 0) {
                return;
            }
            if (k + j != 0) {
                switch ((bits >> (j * 2)) & 3) {
                case 0:
                    (&((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[0].d)[(k + j) * 6] = 0;
                    break;
                case 1:
                    (&((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[0].d)[(k + j) * 6] = 100;
                    if ((u32)(stage - 5) < 2 && (*PS1_P(u32, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[k + j].node) & 0xFFFF0000) == 0x81000000) {
                        ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[k + j].node =
                            tbl[0][0][(*PS1_KUSEG_P(u32, PS1_P(StgNode, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[k + j].node)->sub[0] & PSX_TAG_ADDR_MASK) >> 14) & 3];
                    } else {
                        ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[k + j].node =
                            tbl[1][0][(*PS1_KUSEG_P(u32, PS1_P(StgNode, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[k + j].node)->sub[0] & PSX_TAG_ADDR_MASK) >> 14) & 3];
                    }
                    break;
                case 2:
                    (&((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[0].d)[(k + j) * 6] = 200;
                    if ((u32)(stage - 5) < 2 && (*PS1_P(u32, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[k + j].node) & 0xFFFF0000) == 0x81000000) {
                        ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[k + j].node =
                            tbl[0][1][(*PS1_KUSEG_P(u32, PS1_P(StgNode, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[k + j].node)->sub[0] & PSX_TAG_ADDR_MASK) >> 14) & 3];
                    } else {
                        ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[k + j].node =
                            tbl[1][1][(*PS1_KUSEG_P(u32, PS1_P(StgNode, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[k + j].node)->sub[0] & PSX_TAG_ADDR_MASK) >> 14) & 3];
                    }
                    break;
                }
            }
        }
        do {
            do {
                k += 16;
            } while (0);
        } while (0);
    }
    ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[0].node = 0;
}
#endif

void Stage_prepare_downtown_city_hall(void);

/* MATCHING (m7-swfix18; was FUNCTIONAL): the flag word is read through PS1_KUSEG_P (include/memmap.h), which is the plain 24-bit address on the PS1 and
 * the KSEG0 alias on the PC, so the PS1 code has no extra `or`; the IDX records are indexed by number at their literal address (IdxRecord from STAGE_IDX),
 * which gives the asm's `addu at,offset,at`. The old C (PS1_KSEG0_BASE ored in, byte offsets over the [] symbols D_8015C008/6) was 31 differing lines,
 * 320 vs 312 B (in place, a temporary edit, `tools/diff.py Stage_idx_save_choices`). Native test src/pc/functest/Stage_idx_save_choices.c.
 * The twin of Stage_idx_apply_choices's walk over the 0x800 records of D_8015C008 (it stops at the first record whose address word is 0), for the stage's
 * group of 2-bit words Stage_choice_words: for each record but the first, the object's flag word (the word at the address stored at the object's +0x18) with a bit in its
 * top nibble leaves the record's 2-bit choice alone unless the record's halfword d (+6) has no bit in 0xFFF, which clears it; a flag word with an empty top nibble sets
 * the choice to 3. The first record's word is 1 during the walk and 0 after a complete one (an early stop leaves the 1). Runs Stage_prepare_downtown_city_hall first; nothing
 * else runs when the stage's group byte Stage_choice_group_by_stage is negative.
 * Saves the current stage group's two-bit object choices after city hall setup.
 * Commits 16 choices at a time. A zero node ends the scan before the current
 * word is saved and leaves the first node marked. */
void Stage_idx_save_choices(void) {
    s32 group_index, record_base, slot, record_index;
    u32 choices;
    u32 *group_choices;

    Stage_prepare_downtown_city_hall();
    group_index = Stage_choice_group_by_stage[Game_stage[0]];
    if (group_index < 0) {
        return;
    }
    ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[0].node = 1;
    group_choices = (u32 *)&Stage_choice_words[group_index * 0x80];
    for (record_base = 0; record_base < 0x800; record_base += 16) {
        choices = group_choices[record_base >> 4];
        for (slot = 0; slot < 16; slot++) {
            record_index = record_base + slot;
            if (((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[record_index].node == 0) {
                return;
            }
            if (record_index != 0) {
                if ((*PS1_KUSEG_P(u32, PS1_P(StgNode, ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[record_index].node)->sub[0] & PSX_TAG_ADDR_MASK) & 0xF0000000) == 0) {
                    choices |= 3 << (slot * 2);
                } else if ((((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[record_index].d & 0xFFF) == 0) {
                    choices &= ~(3 << (slot * 2));
                }
            }
        }
        group_choices[record_base >> 4] = choices;
    }
    ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[0].node = 0;
}

extern s32 D_800BE1B4[], D_800B6230[], Stage_choice_words[]; /* a 0x380-word buffer ends at D_800BE1B8; extents unknown */

/* Initializes the seven groups of packed stage record choices. A new game fills
 * them with -1. A load copies 0xE00 bytes from save image +0x480.
 * PS1-layout: the fill walks back from the last word of the bitmap region. */
void Stage_choice_init(s32 restore) {
    s32 *choice_word;
    s32 words_left;

    if (restore == 0) {
        s32 fill = -1;

        words_left = 0x37F;
        choice_word = &PS1_RAM_REF(s32, D_800BE1B4[0]);
        do {
            *choice_word-- = fill;
        } while (--words_left >= 0);
    } else {
        Memory_copy_blocks32(D_800B6230, Stage_choice_words, 0x70);
    }
}

/* Stage_choice_get for the stage `stage` and without its object check: the 2-bit choice of the stage window record `rec` in the group's bitmap Stage_choice_words; -1 for a negative record or a
 * stage without a group. */
s32 Stage_choice_get_for_stage(s32 stage, s32 rec) {
    s32 grp;
    u8 *row;
    u32 word;

    if (rec < 0) {
        return -1;
    }
    grp = Stage_choice_group_by_stage[stage];
    if (grp < 0) {
        return -1;
    }
    row = (u8 *)Stage_choice_words + ((u32)grp << 9); /* PS1-layout: a group is 0x200 bytes */
    word = *((u32 *)row + (rec >> 4));
    switch ((word >> ((rec & 0xF) * 2)) & 3) {
    case 1:
        return 1;
    case 0:
        return 0;
    case 2:
        return 2;
    case 3:
        return 3;
    default:
        return -1;
    }
}

/* Read the two-bit choice that Stage_choice_set packs for this IDX record.
 * Return -1 for a negative index or group and 0 if the record's object ID
 * is zero. The group comes from the currently loaded stage. */
s32 Stage_choice_get(s32 record_index) {
    s32 group;
    u8 *group_choices;
    u32 choice_word;

    if (record_index < 0) {
        return -1;
    }
    group = Stage_choice_group_by_stage[Game_stage[0]];
    if (group < 0) {
        return -1;
    }
    if ((((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[record_index].d & 0xFFF) != 0) {
        group_choices = (u8 *)Stage_choice_words + ((u32)group << 9);
        choice_word = *((u32 *)group_choices + (record_index >> 4));
        switch ((choice_word >> ((record_index & 0xF) * 2)) & 3) {
        case 1:
            return 1;
        case 0:
            return 0;
        case 2:
            return 2;
        case 3:
            return 3;
        default:
            return -1;
        }
    }
    return 0;
}


extern s8 Game_stage[], Stage_choice_group_by_stage[];
extern s32 Stage_choice_words[]; /* per group, 0x80 words of 2-bit choices for the 16 records of a block (0x200 bytes a group) */

/* Read the packed choice directly from the current stage's group.
 * Returns a two-bit state or -1 for a negative record number or group. */
s32 Stage_choice_get_packed(s32 record_index) {
    s32 group;
    u32 choice;
    u32 *group_words;
    u32 choice_word;

    if (record_index < 0) {
        return -1;
    }
    group = Stage_choice_group_by_stage[Game_stage[0]];
    if (group < 0) {
        return -1;
    }
    group_words = (u32 *)((u8 *)Stage_choice_words + ((u32)group << 9)); /* PS1-layout: a group is 0x200 bytes */
    choice_word = group_words[record_index >> 4];
    choice = (choice_word >> ((record_index & 0xF) * 2)) & 3;
    switch (choice) {
    case 0:
        return 0;
    case 1:
        return 1;
    case 2:
        return 2;
    case 3:
        return 3;
    default:
        return -1;
    }
}

/* Increments one packed two-bit choice in the stage's group of Stage_choice_words (the word written as Stage_choice_get_for_stage reads it).
 * Stage_choice_group_by_stage selects the group; negative records/groups return -1, a full choice (3) returns 0, else 1.
 * Called from no C; the tables' wider role is unknown. */
s32 Stage_choice_increment(s32 stage, s32 record) {
    s32 group;
    u8 *row;
    u32 choice;

    if (record < 0) return -1;
    group = Stage_choice_group_by_stage[stage];
    if (group < 0) return -1;
    row = (u8 *)Stage_choice_words + ((u32)group << 9); /* PS1-layout: a group is 0x200 bytes */
    choice = (*((u32 *)row + (record >> 4)) >> ((record & 15) * 2)) & 3;
    if (choice == 3) return 0;
    choice++;
    *((u32 *)row + (record >> 4)) = (*((u32 *)row + (record >> 4)) & ~(3u << ((record & 15) * 2))) | (choice << ((record & 15) * 2));
    return 1;
}

/* Sets a packed choice in Stage_choice_words, using the signed group from Stage_choice_group_by_stage (held in the parameter `stage`, whose
 * stage number is used up first). Negative records/groups return -1, else 1; state is shifted without masking, so
 * values above 3 also affect later pairs. Called by Stage_choice_setup and Stage_apply_record_level / Stage_apply_city_hall_level. */
s32 Stage_choice_set(s32 stage, s32 record, s32 state) {
    u8 *row;

    if (record < 0) {
        return -1;
    }
    stage = Stage_choice_group_by_stage[stage];
    if (stage < 0) {
        return -1;
    }
    row = (u8 *)Stage_choice_words + ((u32)stage << 9); /* PS1-layout: a group is 0x200 bytes */
    *((u32 *)row + (record >> 4)) = (*((u32 *)row + (record >> 4)) & ~(3u << ((record & 0xF) * 2))) | ((u32)state << ((record & 0xF) * 2));
    return 1;
}
