#include "common.h"
#include "ps1ptr.h"
#include "ovl/shlrec.h"
#include "ovl/stgrec.h"
#include "psyq/libgte.h"
#include "actorhelpers.h"
#include "nearobj.h"
#include "plwork.h"

extern u32 Shl09_mode_handlers[];
u8 *Pool_take_child_effect_slot(void);

/* The effect dispatcher: clears bit 7 of the record's byte +3 and calls the handler the table Shl09_mode_handlers gives for the rest. */
/* Clears mask 0x80 from the effect selector and runs the selected Shl09_mode_handlers handler.
 * Called by the shell overlay entry table. */
void Shl09_dispatch_effect(StgFx *effect) {
    u32 mode;

    mode = effect->f3 & 0x7F;
    effect->f3 = mode;
    PS1_FN(StgFxFn, Shl09_mode_handlers[mode])(effect);
}

extern u32 Shl09_attached_states[];

/* Runs the state handler of a stage record: calls the function that the table Shl09_attached_states holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
/* Runs the shell state selected by f08 through its local handler table.
 * Called by the shell overlay entry table; the shell operation is in its state handlers.
 * One of three dispatchers in this overlay, so it has its own name, not the family name Stg_dispatch_state. */
void Shl09_dispatch_attached_state(StgFx *header) {
    StgRec *effect = (StgRec *)header;
    PS1_FN(StgFn, Shl09_attached_states[effect->f08])(effect);
}

void Shl09_copy_attachment_position(StgRec *rec);
s32 Sound_queue_command_at(s32 arg0, StgPos *arg1);
void Table_lookup_entry_stage(u8 *arg0, u8 *arg1);
void Shl09_update_attachment_matrix(StgRec *);
void Shl09_register_flying_collision(StgRec *rec);
void Shl09_calculate_forward_step(s16 *out, s32 length);
extern u8 Shl09_collision_bounds[];
extern u8 Player_work_weapon_pos[];

/* Sets the word f78 to the address of Shl09_collision_bounds, clears the words at +0xBC, fC0, fC4 and +0xC8, ORs 6 into f00 and 0x20 into f06,
 * calls Nearobj_mask_clear(f0D) and Shl09_copy_attachment_position, copies fix to fix2 and pos to pos2, sets fB4 = 0x02808080, calls Table_lookup_entry_stage
 * (record, record + 3), Shl09_update_attachment_matrix and Sound_queue_command_at(0x12E, &pos), then sets f0F = 0xD, f0E = 0 and f08 = 1. */
/* Initializes an effect at the player attachment position and copies its motion history.
 * Builds its player-relative matrix and collision entry, queues the sound and starts a 13-frame timer.
 * Runs as state 0 of the first effect mode.
 * The fBC/fBE pair is cleared through the named pair macro (one word store on the PS1). */
void Shl09_initialize_attached_effect(StgRec *rec) {
    rec->f78 = (s32)PS1_A(Shl09_collision_bounds);
    PS1_SET_HALF_PAIR(rec->fBC, rec->fBE, 0, 0);
    rec->fC0 = 0;
    rec->fC4 = 0;
    ((StgHitC4 *)((u8 *)rec + 0xC4))->hit_mask.w = 0; /* PS1-layout: the hit mask word (StgRec 0xC8) */
    rec->f00 |= 6;
    rec->f06 |= 0x20;
    Nearobj_mask_clear(rec->f0D);
    Shl09_copy_attachment_position(rec);
    ((StgMove *)rec)->fix2 = ((StgMove *)rec)->fix;
    ((StgMove *)rec)->pos2 = ((StgMove *)rec)->pos;
    rec->fB4 = 0x02808080;
    Table_lookup_entry_stage((u8 *)rec, (u8 *)rec + 0x3); /* PS1-layout */
    Shl09_update_attachment_matrix(rec);
    Sound_queue_command_at(0x12E, &((StgMove *)rec)->pos);
    rec->f0F = 0xD;
    rec->f0E = 0;
    rec->f08 = 1;
}

void Shl09_register_forward_span(ShlSrc *);
void Shl09_spawn_flying_child(ShlSrc *src);
void Shl09_spawn_forward_effect(ShlSrc *rec);
extern s8 D_800B56EE;

/* Per frame: subtracts 1 from the byte f0F. At 0 it calls Pool_defer_child_effect_free(record) and returns. At 9 it calls Shl09_spawn_flying_child when the
 * byte D_800B56EE is nonzero, then Shl09_spawn_forward_effect. Otherwise (and after the 9 case) it copies fix to fix2 and pos to pos2, calls
 * Shl09_copy_attachment_position and Shl09_update_attachment_matrix, and calls Shl09_register_forward_span when f0F is 8, 9 or 10. */
/* Follows the player attachment position and refreshes matrix and collision until the timer expires.
 * At timer 9 spawns the forward effect and optionally a flying child; timer 8..10 adds a second contact span.
 * Runs as state 1 of the first effect mode. */
void Shl09_update_attached_effect(StgRec *rec) {
    s8 frames_left;

    frames_left = rec->f0F - 1;
    rec->f0F = frames_left;
    if (frames_left == 0) {
        Pool_defer_child_effect_free((u8 *)rec);
        return;
    }
    if (frames_left == 9) {
        if (D_800B56EE != 0) {
            Shl09_spawn_flying_child((ShlSrc *)rec);
        }
        Shl09_spawn_forward_effect((ShlSrc *)rec);
    }
    ((StgMove *)rec)->fix2 = ((StgMove *)rec)->fix;
    ((StgMove *)rec)->pos2 = ((StgMove *)rec)->pos;
    Shl09_copy_attachment_position(rec);
    Shl09_update_attachment_matrix(rec);
    if ((u32)(rec->f0F - 8) < 3U) {
        Shl09_register_forward_span((ShlSrc *)rec);
    }
}

extern u32 Shl09_flying_states[];

/* Runs the state handler of a stage record: calls the function that the table Shl09_flying_states holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
/* Runs the shell state selected by f08 through its local handler table.
 * Called by the shell overlay entry table; the shell operation is in its state handlers.
 * One of three dispatchers in this overlay, so it has its own name, not the family name Stg_dispatch_state. */
void Shl09_dispatch_flying_state(StgFx *header) {
    StgRec *effect = (StgRec *)header;
    PS1_FN(StgFn, Shl09_flying_states[effect->f08])(effect);
}

/* The attached and flying effects' record (PS1-layout): the generic StgRec fields with the effect MATRIX at 0x8C in place of f8C..fA8
 * (RotMatrixYXZ / ScaleMatrix build it there; the transient kind uses 0x8C..0x9B otherwise). A kind type (docs/record-kinds.md, form 2). */
typedef struct {
    STG_REC_HEAD_PREFIX
    u8 frames_left;
    STG_REC_010_A
    STG_REC_048_GENERIC
    s16 f4C;
    STG_REC_04E_TO_064
    s16 f64;
    s16 f66;
    STG_REC_068_TO_08C
    MATRIX matrix;  /* 0x8C */
    STG_REC_0AC_GENERIC
} Shl09MatrixRec;
PS1_LAYOUT(Shl09MatrixRec, 0xC4);
STATIC_ASSERT(STG_OFF(Shl09MatrixRec, matrix) == 0x8C, shl09_matrix_off_8c);
STATIC_ASSERT(STG_OFF(Shl09MatrixRec, anim_id) == 0xAC, shl09_matrix_off_ac);
STATIC_ASSERT(STG_OFF(Shl09MatrixRec, fBC) == 0xBC, shl09_matrix_off_bc);

/* Spawning the record stores the address of Shl09_collision_bounds at +0x78, clears the child words +0xC4/+0xC8 and sets flags 6 and 0x20.
 * Its rotation (+0x54) is the facing of
 * Camera_get_shot_pitch, the player's rot.y and 0x680, turned into the matrix +0x8C (scale 0x200); the heading step (+0x44) is Shl09_calculate_forward_step with length 0x32;
 * the position +0x14 comes from Player_work_weapon_pos and is copied to +0xAC, +0x1C (as 16.16), +0x34 and +0x2C; the mode word +0xB4; then the model
 * (Table_lookup_entry_stage), the near-object entry (Shl09_register_flying_collision), counter +0xE = 4, state 1 and the timer +0xF = the player's table value (slot 9) / 50. */
/* Initializes a flying effect at the player attachment position using current aim and yaw.
 * Builds its matrix, forward velocity and collision entry; the player's slot-9 value sets lifetime.
 * Runs as state 0 of the flying mode. */
/* Original-note local names: `facing` is now `pitch`. */
void Shl09_initialize_flying_effect(StgRec *rec) {
    SVECTOR rotation;
    VECTOR scale;
    s32 pitch;
    u32 yaw;
    s32 lifetime_value;

    PS1_RESIDUE(rotation.pad);
    PS1_RESIDUE(scale.pad);
    rec->f78 = (s32)PS1_A(Shl09_collision_bounds);
    rec->fC4 = 0;
    ((StgHitC4 *)((u8 *)rec + 0xC4))->hit_mask.w = 0; /* PS1-layout: the hit mask word (StgRec 0xC8) */
    rec->f00 |= 6;
    rec->f06 |= 0x20;
    pitch = Camera_get_shot_pitch();
    rec->rot_x = pitch;
    /* matching: the halfword through an address formed from the symbol; a plain `pl->rot.y` reads it from the constant address and the call
     * to Weapon_get_slot_range below then loads the record address again instead of deriving it from the one kept in a register */
    yaw = *(u16 *)&((PL_WORK *)Player_work)->rot.y;
    rotation.vx = pitch;
    rec->f56 = yaw;
    rotation.vy = yaw;
    rec->rot_z = 0x680;
    rotation.vz = 0x680;
    RotMatrixYXZ(&rotation, &((Shl09MatrixRec *)rec)->matrix);
    scale.vz = 0x200; /* stored z, y, x: the original's store order */
    scale.vy = 0x200;
    scale.vx = 0x200;
    ScaleMatrix(&((Shl09MatrixRec *)rec)->matrix, &scale);
    Shl09_calculate_forward_step((s16 *)((u8 *)rec + 0x44) /* PS1-layout */, 0x32);
    /* the copy through the field's address and cast, as the original: the direct `->f3C8` copy changes four lines and grows the function from 460 to 464 bytes */
    ((StgMove *)rec)->pos = *(StgPos *)&((PL_WORK *)Player_work)->weapon_pos;
    *(StgPos *)((u8 *)rec + 0xAC) = ((StgMove *)rec)->pos; /* PS1-layout */
    ((StgMove *)rec)->fix.x = (s32)((u32)((StgMove *)rec)->pos.x << 16);
    ((StgMove *)rec)->fix.y = (s32)((u32)((StgMove *)rec)->pos.y << 16);
    ((StgMove *)rec)->fix.z = (s32)((u32)((StgMove *)rec)->pos.z << 16);
    ((StgMove *)rec)->fix2 = ((StgMove *)rec)->fix;
    ((StgMove *)rec)->pos2 = ((StgMove *)rec)->pos;
    rec->fB4 = 0x02808080;
    Table_lookup_entry_stage((u8 *)rec, (u8 *)rec + 0x3); /* PS1-layout */
    Shl09_register_flying_collision(rec);
    rec->f0E = 4;
    lifetime_value = Weapon_get_slot_range(Player_work, 9);
    rec->f08 = 1;
    rec->f0F = lifetime_value / 50;
}


/* The flight step: counts the life byte +0xF down; at 0, or when the hit test (Contact_probe_and_damage) hits, the state byte +8 goes to 2. Otherwise it keeps the
 * previous fix and position (fix2, pos2), moves fix by the 16.16 velocity +0x44..+0x48 (each halfword << 8), copies the upper halves of fix into pos and
 * into the halfwords +0xAC..+0xB0, and registers the record in the near-object table (Shl09_register_flying_collision). */
/* Advances the flying effect and its saved positions, then refreshes collision.
 * Contact or an expired lifetime selects the fading state. */
void Shl09_update_flying_effect(StgRec *rec) {
    s8 frames_left; /* matching: the counter copy tested as a signed byte (sll 24 before the branch); an s32 changes 5 lines and shrinks the function from 260 to 256 bytes */
    u32 x;
    u32 y;
    u32 z;

    frames_left = rec->f0F - 1;
    rec->f0F = frames_left;
    if (frames_left == 0) { /* matching: the two early exits are written apart (cc1 merges the tails; one `||` reuses a0 for the hit test's argument and changes 7 lines) */
        rec->f08 = 2;
        return;
    }
    if (Contact_probe_and_damage((u8 *)rec, 0) != 0) {
        rec->f08 = 2;
        return;
    }
    ((StgMove *)rec)->fix2 = ((StgMove *)rec)->fix;
    ((StgMove *)rec)->pos2 = ((StgMove *)rec)->pos;
    ((StgMove *)rec)->fix.x += (u32)(s32)rec->vel_x << 8;
    ((StgMove *)rec)->fix.y += (u32)(s32)rec->vel_y << 8;
    ((StgMove *)rec)->fix.z += (u32)(s32)rec->vel_z << 8;
    x = ((StgRecPosHalves *)rec)->f1C_hi; /* PS1-layout: the upper halves of the 16.16 words */
    y = ((StgRecPosHalves *)rec)->f20_hi; /* PS1-layout */
    z = ((StgRecPosHalves *)rec)->f24_hi; /* PS1-layout */
    ((StgMove *)rec)->pos.x = x;
    *(u16 *)((u8 *)rec + 0xAC) = x; /* PS1-layout */
    ((StgMove *)rec)->pos.y = y;
    *(u16 *)((u8 *)rec + 0xAE) = y; /* PS1-layout */
    ((StgMove *)rec)->pos.z = z;
    *(u16 *)((u8 *)rec + 0xB0) = z; /* PS1-layout */
    Shl09_register_flying_collision(rec);
}

/* Builds the record's matrix (+0x8C) from its rotation (+0x54) scaled by 0x200, 0x200 and 0x100 + 16 * the signed counter +0xE, stores the counter
 * as a gray level (32 * it in each of the three colour bytes, code byte 0x02) in the word +0xB4, then counts it down and frees the record
 * (Pool_defer_child_effect_free) when it reaches 0. */
/* Shrinks the flying effect matrix and fades its colour using the remaining-frame counter.
 * Releases the slot when the counter reaches zero; runs after flight ends. */
/* Original-note local names: `gray` is now `shade`. */
void Shl09_fade_flying_effect(StgRec *rec) {
    SVECTOR rotation;
    VECTOR scale;
    MATRIX *matrix;
    s32 shade;
    s8 frames_left; /* matching: the counter copy tested as a signed byte (sll 24 before the branch); an s32 changes 3 lines and shrinks the function from 196 to 188 bytes */

    shade = (u32)(s8)rec->f0E << 5;
    matrix = &((Shl09MatrixRec *)rec)->matrix;
    rec->fB4 = 0x02000000 | ((u32)shade << 16) | ((u32)shade << 8) | shade;
    rotation.vx = ((StgMove *)rec)->rot.x;
    rotation.vy = ((StgMove *)rec)->rot.y;
    rotation.vz = ((StgMove *)rec)->rot.z;
    RotMatrixYXZ(&rotation, matrix);
    scale.vy = 0x200;
    scale.vx = 0x200;
    scale.vz = ((s8)rec->f0E * 0x10) + 0x100;
    ScaleMatrix(matrix, &scale);
    frames_left = rec->f0E - 1;
    rec->f0E = frames_left;
    if (frames_left == 0) {
        Pool_defer_child_effect_free((u8 *)rec);
    }
}

extern u32 Shl09_transient_states[];

/* Runs the state handler of a stage record: calls the function that the table Shl09_transient_states holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
/* Runs the shell state selected by f08 through its local handler table.
 * Called by the shell overlay entry table; the shell operation is in its state handlers.
 * One of three dispatchers in this overlay, so it has its own name, not the family name Stg_dispatch_state. */
void Shl09_dispatch_transient_state(StgFx *header) {
    StgRec *effect = (StgRec *)header;
    PS1_FN(StgFn, Shl09_transient_states[effect->f08])(effect);
}

extern u8 Shl09_display_size_pairs[];
extern u8 Shl09_display_heights[];

/* Starts the object: byte 8 = 1, counter 0xD = 0, two color/shape words, the shape bytes +0x96/+0x97 from the pair table at Shl09_display_size_pairs. */
/* Initializes the transient effect display, first table-driven size pair and frame counter.
 * Runs as state 0 of the third effect mode. */
void Shl09_initialize_transient_effect(StgRec *rec) {
    rec->f08 = 1;
    rec->f0D = 0;
    rec->f88 = 0x3D48002C;
    rec->f8C = 0x2E808080;
    rec->f00 = rec->f00 | 0x22;
    /* NEEDED f0D reread: caching changes 8 lines, 116 -> 112 B (formlint). */
    *((u8 *)rec + 0x96) = Shl09_display_size_pairs[rec->f0D * 2]; /* PS1-layout */
    ((StgEffectMotionRec *)rec)->shape_v = Shl09_display_heights[rec->f0D * 2];
    *(u16 *)((u8 *)rec + 0x98) = 0x60; /* PS1-layout */
    *(u16 *)((u8 *)rec + 0x9A) = 0xB; /* PS1-layout */
}

/* Steps the counter 0xD and loads the shape bytes +0x96/+0x97 from the pair table at Shl09_display_size_pairs; from the 6th step on it calls Pool_defer_child_effect_free. */
/* Advances the transient effect frame and loads its display size pair from Shl09_display_size_pairs/Shl09_display_heights.
 * Releases the effect from frame 6 onward; runs after transient effect initialization. */
void Shl09_update_transient_effect(StgRec *rec) {
    u8 frame; /* matching: a narrow unsigned copy, indexed through (s8) below; an s32 frame changes a listing line */

    frame = rec->f0D + 1;
    rec->f0D = frame;
    ((StgEffectMotionRec *)rec)->shape_u = Shl09_display_size_pairs[(s8)frame * 2];
    ((StgEffectMotionRec *)rec)->shape_v = Shl09_display_heights[rec->f0D * 2];
    if (rec->f0D >= 6) {
        Pool_defer_child_effect_free((u8 *)rec);
    }
}

extern s32 Shl09_attachment_offsets[8];
extern s32 Shl09_attachment_radii[8];

/* A row of the scale table Shl09_attachment_scales: the matrix scale (minus 0x1000) of the y column and of the x and z columns, by the player's byte +0x53C. */
typedef struct {
    s32 y;
    s32 xz;
} ShlScaleRow;
PS1_LAYOUT(ShlScaleRow, 8);
extern ShlScaleRow Shl09_attachment_scales[8];

/* Builds the record's matrix +0x8C: the identity scaled by 0x1000, times the player's matrix (Player_work +0x248); the vector (0, 0x1000, 0) turned by it,
 * times 0x50 / 16, then (as 8.8) times Shl09_attachment_offsets[level] and added to the base position Player_work_weapon_pos as 16.16, gives the near-object position (its upper
 * halves); the matrix is then scaled by the row Shl09_attachment_scales[level] + 0x1000, and the record is registered in the near-object table (Nearobj_append_pair) with
 * that position and its own (+0x14), the radius Shl09_attachment_radii[level], the flag 0x4000 and the player's table value (slot 9) | 0x28000000; the words
 * +0xBC/+0xC0 are cleared. sel is the player's signed byte +0x53C. */
/* Builds the effect matrix from the player matrix and registers its offset collision span.
 * Player byte +0x53C selects offset, radius and scale tables; clears the contact-result words.
 * Called at initialization and each attached-effect frame. */

#ifdef NON_MATCHING
/* FUNCTIONAL arm of a PS1-exact function ([P21] two-arm form; ZERODIFF-Q1 (a), user 2026-12-16): the text of the arm below is MATCH as written (linked,
 * m7-promo5 r1) with the ps1-split macros PS1_RESIDUE, PS1_GET_S8_SCALAR and PS1_SET_MATRIX_PAD_WORD and the matrix as the Shl09MatrixRec kind type's declared
 * field at 0x8C (form 2, no longer a view over f8C..fA8), but the signed player byte +0x53C indexes the three 8-row tables, and no write path proves it 0..7
 * ([P5] bound-overrun, user ruling 2026-11-29; as shl_05 Shl05_initialize_shot). So that indexed form builds for the PS1 only, and this PC body reads the
 * words the original reads, at each table's address + its row size * level in the RAM image (inside RAM for every signed byte: defined C; not a
 * clamp). Functest shl_09_Shl09_update_attachment_matrix (levels -128, -1, 8 and 127 beside 0..7). */
/* PS1-layout: the word at table + 4 * i through the RAM image, for any index i (the extent past the eight rows is unproven); the scale rows are two words, y then xz. */
#define ATTACH_WORD(table, i) (*PS1_P(s32, PS1_A(table) + (u32)((s32)(i) * 4)))
#define ATTACH_OFFSET(level) ATTACH_WORD(Shl09_attachment_offsets, level)
#define ATTACH_RADIUS(level) ATTACH_WORD(Shl09_attachment_radii, level)
#define ATTACH_SCALE_Y(level) ATTACH_WORD(Shl09_attachment_scales, (level) * 2)
#define ATTACH_SCALE_XZ(level) ATTACH_WORD(Shl09_attachment_scales, (level) * 2 + 1)
void Shl09_update_attachment_matrix(StgRec *rec) {
    MATRIX player_matrix;
    SVECTOR offset;
    StgPos attachment_pos;
    VECTOR vector;
    MATRIX *effect_matrix;
    s32 level;
    s32 contact_value;

    PS1_RESIDUE(offset.pad);
    PS1_RESIDUE(vector.pad);
    /* matching: the byte through an address formed from the symbol (a plain `pl->` field read would use the constant address and make the call
     * below load the record address again instead of deriving it from the one in a register) */
    level = PS1_GET_S8_SCALAR(((PL_WORK *)Player_work)->f4F4.attachment_level); /* a scalar-view read, as the original: the field read reloads the record address for the call below */
    contact_value = Weapon_get_slot_hit_value(Player_work, 9);
    player_matrix = ((PL_WORK *)Player_work)->matrix;
    attachment_pos = ((PL_WORK *)Player_work)->weapon_pos;
    effect_matrix = &((Shl09MatrixRec *)rec)->matrix;
    /* matching: the identity matrix stored word-wise over the halfword pairs, as the original does; nine ordinary `effect_matrix->m[i][j]` halfword assignments plus the zero padding halfword at +0x12 change 41 lines and grow the function from 732 to 752 bytes */
    STG_SET_HALF_PAIR(effect_matrix->m[0][0], effect_matrix->m[0][1], 0x1000, 0);
    STG_SET_HALF_PAIR(effect_matrix->m[0][2], effect_matrix->m[1][0], 0, 0);
    STG_SET_HALF_PAIR(effect_matrix->m[1][1], effect_matrix->m[1][2], 0x1000, 0);
    STG_SET_HALF_PAIR(effect_matrix->m[2][0], effect_matrix->m[2][1], 0, 0);
    /* device: word store over m[2][2] and the MATRIX padding (+0x12), refused 2026-11-10 */
    PS1_SET_MATRIX_PAD_WORD(*effect_matrix, 0x1000);
    effect_matrix->t[0] = 0;
    effect_matrix->t[1] = 0;
    effect_matrix->t[2] = 0;
    vector.vz = 0x1000; /* stored z, y, x: the original's store order (x, y, z swaps two stack stores) */
    vector.vy = 0x1000;
    vector.vx = 0x1000;
    ScaleMatrix(effect_matrix, &vector);
    MulMatrix2(&player_matrix, effect_matrix);
    offset.vx = 0;
    offset.vy = 0x1000;
    offset.vz = 0;
    ApplyMatrix(effect_matrix, &offset, &vector);
    offset.vx = (vector.vx * 0x50) >> 4;
    offset.vy = (vector.vy * 0x50) >> 4;
    offset.vz = (vector.vz * 0x50) >> 4;
    vector.vx = (s32)((u32)attachment_pos.x << 16) + (s32)((u32)offset.vx << 8) * ATTACH_OFFSET(level);
    vector.vy = (s32)((u32)attachment_pos.y << 16) + (s32)((u32)offset.vy << 8) * ATTACH_OFFSET(level);
    vector.vz = (s32)((u32)attachment_pos.z << 16) + (s32)((u32)offset.vz << 8) * ATTACH_OFFSET(level);
    offset.vx = vector.vx >> 16;
    offset.vy = vector.vy >> 16;
    offset.vz = vector.vz >> 16;
    vector.vx = ATTACH_SCALE_XZ(level) + 0x1000;
    vector.vz = ATTACH_SCALE_XZ(level) + 0x1000;
    vector.vy = ATTACH_SCALE_Y(level) + 0x1000;
    ScaleMatrix(effect_matrix, &vector);
    Nearobj_append_pair((u8 *)&offset, ATTACH_RADIUS(level), (u8 *)&rec->pos, ATTACH_RADIUS(level), 0x200, 0x4000, rec->f01, (u8 *)&rec->fBC /* the callee writes its results from here (fBC..fC3) */, contact_value | 0x28000000, 0, 0x80);
    STG_SET_HALF_PAIR(rec->fBC, rec->fBE, 0, 0);
    rec->fC0 = 0;
}
#undef ATTACH_SCALE_XZ
#undef ATTACH_SCALE_Y
#undef ATTACH_RADIUS
#undef ATTACH_OFFSET
#undef ATTACH_WORD
#else
/* PS1EXACT(P5 bound-overrun): indexes the 8-row Shl09_attachment_offsets, _scales and _radii by the unchecked signed player byte +0x53C, as the original */
void Shl09_update_attachment_matrix(StgRec *rec) {
    MATRIX player_matrix;
    SVECTOR offset;
    StgPos attachment_pos;
    VECTOR vector;
    MATRIX *effect_matrix;
    s32 level;
    s32 contact_value;

    PS1_RESIDUE(offset.pad);
    PS1_RESIDUE(vector.pad);
    /* matching: the byte through an address formed from the symbol (a plain `pl->` field read would use the constant address and make the call
     * below load the record address again instead of deriving it from the one in a register) */
    level = PS1_GET_S8_SCALAR(((PL_WORK *)Player_work)->f4F4.attachment_level); /* a scalar-view read, as the original: the field read reloads the record address for the call below */
    contact_value = Weapon_get_slot_hit_value(Player_work, 9);
    player_matrix = ((PL_WORK *)Player_work)->matrix;
    attachment_pos = ((PL_WORK *)Player_work)->weapon_pos;
    effect_matrix = &((Shl09MatrixRec *)rec)->matrix;
    /* matching: the identity matrix stored word-wise over the halfword pairs, as the original does; nine ordinary `effect_matrix->m[i][j]` halfword assignments plus the zero padding halfword at +0x12 change 41 lines and grow the function from 732 to 752 bytes */
    STG_SET_HALF_PAIR(effect_matrix->m[0][0], effect_matrix->m[0][1], 0x1000, 0);
    STG_SET_HALF_PAIR(effect_matrix->m[0][2], effect_matrix->m[1][0], 0, 0);
    STG_SET_HALF_PAIR(effect_matrix->m[1][1], effect_matrix->m[1][2], 0x1000, 0);
    STG_SET_HALF_PAIR(effect_matrix->m[2][0], effect_matrix->m[2][1], 0, 0);
    /* device: word store over m[2][2] and the MATRIX padding (+0x12), refused 2026-11-10 */
    PS1_SET_MATRIX_PAD_WORD(*effect_matrix, 0x1000);
    effect_matrix->t[0] = 0;
    effect_matrix->t[1] = 0;
    effect_matrix->t[2] = 0;
    vector.vz = 0x1000; /* stored z, y, x: the original's store order (x, y, z swaps two stack stores) */
    vector.vy = 0x1000;
    vector.vx = 0x1000;
    ScaleMatrix(effect_matrix, &vector);
    MulMatrix2(&player_matrix, effect_matrix);
    offset.vx = 0;
    offset.vy = 0x1000;
    offset.vz = 0;
    ApplyMatrix(effect_matrix, &offset, &vector);
    offset.vx = (vector.vx * 0x50) >> 4;
    offset.vy = (vector.vy * 0x50) >> 4;
    offset.vz = (vector.vz * 0x50) >> 4;
    vector.vx = (s32)((u32)attachment_pos.x << 16) + (s32)((u32)offset.vx << 8) * Shl09_attachment_offsets[level];
    vector.vy = (s32)((u32)attachment_pos.y << 16) + (s32)((u32)offset.vy << 8) * Shl09_attachment_offsets[level];
    vector.vz = (s32)((u32)attachment_pos.z << 16) + (s32)((u32)offset.vz << 8) * Shl09_attachment_offsets[level];
    offset.vx = vector.vx >> 16;
    offset.vy = vector.vy >> 16;
    offset.vz = vector.vz >> 16;
    vector.vx = Shl09_attachment_scales[level].xz + 0x1000;
    vector.vz = Shl09_attachment_scales[level].xz + 0x1000;
    vector.vy = Shl09_attachment_scales[level].y + 0x1000;
    ScaleMatrix(effect_matrix, &vector);
    Nearobj_append_pair((u8 *)&offset, Shl09_attachment_radii[level], (u8 *)&rec->pos, Shl09_attachment_radii[level], 0x200, 0x4000, rec->f01, (u8 *)&rec->fBC /* the callee writes its results from here (fBC..fC3) */, contact_value | 0x28000000, 0, 0x80);
    STG_SET_HALF_PAIR(rec->fBC, rec->fBE, 0, 0);
    rec->fC0 = 0;
}
#endif

extern s32 Shl09_flying_contact_values[];
extern s32 Shl09_forward_radii[];

/* Registers the record in the near-object table (Nearobj_append_pair) around the player: the player's 16.16 position (PL_WORK fix) lowered by 0x50, plus the
 * facing step of Shl09_calculate_forward_step (length 0x3C) scaled by 2 for the position and by 1 for the copy, both as halfwords; the radius for both comes from
 * Shl09_forward_radii picked by the signed byte D_800B56EC, the flag is 0x4000 and the range the player's table value (Weapon_get_slot_hit_value, slot 9) | 0x28000000.
 * Then clears the words +0xC4 and +0xC8. */
/* Registers a forward span below the player using current aim and the player's slot-9 contact value.
 * Player byte +0x53C selects Shl09_forward_radii's radius; clears the contact-result words.
 * Called at timer 8..10 of the attached effect. */
/* Original-note local names: `fix` is now `player_fix`, `step` is now `forward_step`, `range` is now `radius`. */
void Shl09_register_forward_span(ShlSrc *src) {
    StgRec *effect = (StgRec *)src;
    s16 forward_step[4];
    StgPos far_pos;
    StgPos near_pos;
    StgPos32 player_fix;
    s32 radius;
    s32 contact_value;
    s32 x, y, z;

    PS1_RESIDUE(far_pos.w);  /* Nearobj_append_pair copies 8 bytes from each position: the fourth halfword is never written (stack residue on the PS1) */
    PS1_RESIDUE(near_pos.w);
    /* matching: the copy through the field's address, straight from the symbol; a plain `pl->fix` (or a `PL_WORK *pl` local) makes cc1
     * copy the words 3+1 and reload the record address for the call below instead of deriving it from the field's */
    player_fix = *(StgPos32 *)&((PL_WORK *)Player_work)->fix;
    player_fix.y += -0x500000;
    radius = Shl09_forward_radii[*(s8 *)((u8 *)(PL_WORK *)Player_work + 0x53C)]; /* PS1-layout: the player's signed byte +0x53C */
    contact_value = Weapon_get_slot_hit_value(Player_work, 9);
    Shl09_calculate_forward_step(forward_step, 0x3C);
    x = player_fix.x;
    y = player_fix.y;
    z = player_fix.z;
    far_pos.x = (x + (s32)((u32)forward_step[0] << 9)) >> 16;
    far_pos.y = (y + (s32)((u32)forward_step[1] << 9)) >> 16;
    far_pos.z = (z + (s32)((u32)forward_step[2] << 9)) >> 16;
    near_pos.x = (x + (s32)((u32)forward_step[0] << 8)) >> 16;
    near_pos.y = (y + (s32)((u32)forward_step[1] << 8)) >> 16;
    near_pos.z = (z + (s32)((u32)forward_step[2] << 8)) >> 16;
    Nearobj_append_pair((u8 *)&far_pos, radius, (u8 *)&near_pos, radius, 0x200, 0x4000, effect->f01, (u8 *)effect + 0xC4 /* PS1-layout */, contact_value | 0x28000000, 0, 0x80);
    effect->fC4 = 0;
    *(s32 *)((u8 *)effect + 0xC8) = 0; /* PS1-layout */
}


/* Registers the record in the near-object table (Nearobj_append_pair): its position +0x14 with radius 8, its copy +0x2C with radius 0x5C, the flag 0x4000,
 * and the range from Shl09_flying_contact_values picked by the signed byte D_800B56EC; then clears the words +0xC4 and +0xC8. */
/* Registers the flying effect's current and previous positions with radii 8 and 0x5C.
 * Player byte +0x53C selects Shl09_flying_contact_values's contact value; clears the contact-result words.
 * Called at initialization and each live flight step. */
void Shl09_register_flying_collision(StgRec *rec) {
    s32 level = *((u8 *)(PL_WORK *)Player_work + 0x53C); /* PS1-layout; the table index: the signed byte read unsigned and sign-extended at the index (lbu, sll 24, sra 22) */

    Nearobj_append_pair((u8 *)rec + 0x14 /* PS1-layout */, 8, (u8 *)rec + 0x2C /* PS1-layout */, 0x5C, 0x200, 0x4000, rec->f01, (u8 *)rec + 0xC4 /* PS1-layout */, Shl09_flying_contact_values[(s8)level] | 0x08000000, 0, 0x80);
    rec->fC4 = 0;
    *(s32 *)((u8 *)rec + 0xC8) = 0; /* PS1-layout */
}

/* Spawns an effect record (kind 1, f3 1) when the allocator has a free one: f2 from the caller's byte 2, f0C from its byte 1. */
/* Allocates a flying-mode child carrying the source effect type and owner.
 * Called at timer 9 of the attached effect when D_800B56EE enables it. */
void Shl09_spawn_flying_child(ShlSrc *src) {
    StgFx *fx;

    fx = (StgFx *)Pool_take_child_effect_slot();
    if (fx != NULL) {
        fx->flag = 1;
        fx->kind = src->b2;
        fx->f3 = 1;
        fx->f0C = src->b1;
    }
}

typedef struct {
    u8 b[8];
} ShlVecRaw;

extern ShlVecRaw D_800B5558;

/* The child pool has 0x10C-byte slots (Pool_take_child_effect_slot). This kind stores
 * three signed display coordinates at +0x90..+0x94; the rest is outside this view. */
typedef struct {
    StgFx header;
    u8 pad48[0x48];
    s16 pos[3];
} Shl09ForwardFx;
PS1_LAYOUT(Shl09ForwardFx, 0x98);

/* Copies 8 bytes from D_800B5558, calls Shl09_calculate_forward_step(out, 0x64) and adds each of its 3 results << 8 to the matching source
 * halfword << 16. If Pool_take_child_effect_slot returns a record: sets its kind = 1, f3 = 2, f2 = b2 and f0C = b1 of the caller's record, and
 * stores the upper halfword of each of the 3 sums at +0x90, +0x92 and +0x94. */
/* Allocates a transient effect carrying the source effect type and owner.
 * Places its display 0x64 scaled units forward of D_800B5558 using current aim and player yaw.
 * Called at timer 9 of the attached effect. */
/* FAKEMATCH(ps1-split, edited body): the source byte-pair reads and the accumulator's high-halfword reads use the registered PS1 split macros (user 2026-11-19 R1/R2); PC decodes the values without local word/halfword unions (refused 2026-11-09). Functest: shl_09_Shl09_spawn_forward_effect. */
void Shl09_spawn_forward_effect(ShlSrc *rec) {
    s16 out[3];
    ShlVecRaw src;
    s32 acc[3];
    Shl09ForwardFx *fx;
    s32 hw;

    src = D_800B5558;
    Shl09_calculate_forward_step(out, 0x64);
    acc[0] = (s32)(((u32)PS1_GET_BYTES_S16(src.b + 0) << 0x10) + ((u32)out[0] << 8));
    acc[1] = (s32)(((u32)PS1_GET_BYTES_S16(src.b + 2) << 0x10) + ((u32)out[1] << 8));
    acc[2] = (s32)(((u32)PS1_GET_BYTES_S16(src.b + 4) << 0x10) + ((u32)out[2] << 8));
    fx = (Shl09ForwardFx *)Pool_take_child_effect_slot();
    if (fx != NULL) {
        fx->header.flag = 1;
        fx->header.kind = rec->b2;
        fx->header.f3 = 2;
        fx->header.f0C = rec->b1;
        hw = PS1_GET_WORD_HI_S16(acc[0]);
        fx->pos[0] = hw;
        hw = PS1_GET_WORD_HI_S16(acc[1]);
        fx->pos[1] = hw;
        hw = PS1_GET_WORD_HI_S16(acc[2]);
        fx->pos[2] = hw;
    }
}


/* Reads the 3-coordinate position at Player_work_weapon_pos: sets fix to each coordinate << 16, pos to the coordinates, and stores the same
 * three halfwords at +0xAC, +0xAE and +0xB0. */
/* Copies Player_work_weapon_pos into the effect's position, fixed-point coordinates and display position.
 * Called at initialization and each attached-effect frame. */
void Shl09_copy_attachment_position(StgRec *rec) {
    StgPos attachment_pos;
    u16 coordinate; /* NEEDED: u32 or s32 changes 3 lines (152 B baseline, formlint). */

    attachment_pos = *(StgPos *)Player_work_weapon_pos;
    /* NEEDED attachment_pos.x reread: caching changes 10 lines, 152 -> 140 B. */
    ((StgMove *)rec)->fix.x = (s32)((u32)attachment_pos.x << 0x10);
    /* NEEDED attachment_pos.y reread: caching changes 11 lines, 152 -> 140 B. */
    ((StgMove *)rec)->fix.y = (s32)((u32)attachment_pos.y << 0x10);
    /* NEEDED attachment_pos.z reread: caching changes 11 lines, 152 -> 140 B. */
    ((StgMove *)rec)->fix.z = (s32)((u32)attachment_pos.z << 0x10);
    coordinate = attachment_pos.x;
    ((StgMove *)rec)->pos.x = coordinate;
    *(u16 *)((u8 *)rec + 0xAC) = coordinate; /* PS1-layout */
    coordinate = attachment_pos.y;
    ((StgMove *)rec)->pos.y = coordinate;
    *(u16 *)((u8 *)rec + 0xAE) = coordinate; /* PS1-layout */
    coordinate = attachment_pos.z;
    ((StgMove *)rec)->pos.z = coordinate;
    *(u16 *)((u8 *)rec + 0xB0) = coordinate; /* PS1-layout */
}

extern s16 D_800B5206[];

/* Builds a rotation (x = Camera_get_shot_pitch(), y = D_800B5206[0], z = 0) with RotMatrixYXZ, scales it by 0x1000 on each axis, applies
 * it to the vector (0, 0, -0x1000) and stores (component * length) >> 4 for x, y and z in out[0..2]. */
/* Writes a three-component forward step from current aim, player yaw and the supplied length.
 * Called by flying-effect initialization, forward collision registration and transient effect spawning. */
void Shl09_calculate_forward_step(s16 *out, s32 length) {
    MATRIX matrix;
    SVECTOR transform_input;
    VECTOR vector;

    transform_input.vx = Camera_get_shot_pitch();
    transform_input.vz = 0;
    transform_input.vy = D_800B5206[0];
    RotMatrixYXZ(&transform_input, &matrix);
    vector.vz = 0x1000;
    vector.vy = 0x1000;
    vector.vx = 0x1000;
    ScaleMatrix(&matrix, &vector);
    transform_input.vx = 0;
    transform_input.vy = 0;
    transform_input.vz = -0x1000;
    ApplyMatrix(&matrix, &transform_input, &vector);
    out[0] = (s32) (vector.vx * length) >> 4;
    out[1] = (s32) (vector.vy * length) >> 4;
    out[2] = (s32) (vector.vz * length) >> 4;
}
