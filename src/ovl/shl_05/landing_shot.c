#include "common.h"
#include "nearobj.h"
#include "actorhelpers.h"
#include "ps1ptr.h"
#include "ovl/stgrec.h"
#include "stgqueue.h"
#include "playerpos.h"
#include "plwork.h"
#include "scene.h"
#include "mojislot.h"
#include "psyq/libgte.h"
#include "psyq/libc.h"
#include "stage_id.h"

extern u32 Shl05_player_distance;
u32 Shl05_distance_3s16(StgPos *pos_a, StgPos *pos_b);

void Shadow_queue_actor(u8 *actor, s32 flags8, s32 div64, s32 top2);
void Hit_queue_target(u8 *);
/* Eight-byte tuning rows: signed rendering value at +0 and velocity scale at +4. */
typedef struct { s16 contact_value, f2, scale, f6; } Shl05Tuning;
PS1_LAYOUT(Shl05Tuning, 8);
extern Shl05Tuning D_80089C6C[];
extern u32 Shl05_state_handlers[];
extern s8 D_800B56CC;

/* Calls Shl05_state_handlers[f08](rec), copies the halfwords x, y, z of the position at +0x90 into a
 * local, then calls Nearobj_append_single(local, 8, 0, 0x6000 if f0C != 0 else 0x4000, f01, rec +
 * 0xC4, the halfword at D_80089C6C + D_800B56CC * 8 | 0x08000000, 0, 0x80); finally
 * Shadow_queue_actor(rec, 0x18, 0x200, 0) and Hit_queue_target(rec), whichever branch ran. */
/* Runs the shot state, then registers its display position for contact.
 * Uses D_80089C6C's selected contact value, updates its display and queues the contact target.
 * Called by the shell overlay entry table. */
void Shl05_dispatch_and_register_shot(StgRec *rec) {
    u16 contact_pos[4];
    StgPos *display_pos = (StgPos *)((u8 *)rec + 0x90); /* PS1-layout */
    PS1_FN(StgFn, Shl05_state_handlers[rec->f08])(rec);
    contact_pos[0] = display_pos->x;
    contact_pos[1] = display_pos->y;
    contact_pos[2] = display_pos->z;
    if (rec->f0C != 0) {
        Nearobj_append_single((u8 *)contact_pos, 8, 0, 0x6000, rec->f01, (u8 *)rec + 0xC4, /* PS1-layout */
                      D_80089C6C[D_800B56CC].contact_value | 0x08000000, 0, 0x80);
    } else {
        Nearobj_append_single((u8 *)contact_pos, 8, 0, 0x4000, rec->f01, (u8 *)rec + 0xC4, /* PS1-layout */
                      D_80089C6C[D_800B56CC].contact_value | 0x08000000, 0, 0x80);
    }
    Shadow_queue_actor((u8 *)rec, 0x18, 0x200, 0);
    Hit_queue_target((u8 *)rec);
}

extern u32 Shl05_collision_bounds[];
extern s32 Shl05_display_size_pairs[12]; /* six (w, h) pairs of size bytes, picked by f09 */
extern s32 Shl05_display_heights[11]; /* the same table from its second word (PS1-layout: Shl05_display_size_pairs + 4; Shl05_update_landed_shot reads the h column through it) */
void Shl05_update_distance_value(StgRec *rec);
s32 Shl05_resolve_shot_contact(StgRec *rec);
void Math_round_fixed_to_s16(s32 *, s16 *);

/* The display words of the record (PS1-layout: the position at 0x90 and the size pair at 0x96/0x97, the 0x18 at 0x98). */
typedef struct {
    u8 pad00[0x90];
    u16 display_x;
    u16 display_y;
    u16 display_z;
    u8 display_size;
    u8 display_height;
    u16 f98;
} StgDisp;
PS1_LAYOUT(StgDisp, 0x9A);

/* State 0 of a shot: velocity from the current aim times the player-selected scale,
 * previous motion, display fields and distance; queues sound 0x127 and goes to state 3
 * on an immediate contact. The flags byte at +0 is stored back unchanged
 * (STG_REWRITE_FLAGS, user ruling 2026-11-10, question 25). */
typedef union { StgPos point; s16 values[4]; } Shl05Pos;
typedef union { StgPos32 point; s32 values[4]; } Shl05Fix;
typedef struct { u8 prefix[0x14]; Shl05Pos pos; Shl05Fix fix; Shl05Pos previous_pos; Shl05Fix previous_fix; } Shl05Motion;
PS1_LAYOUT(Shl05Motion, 0x44);
#ifdef NON_MATCHING
/* FUNCTIONAL arm of a PS1-exact function ([P21] two-arm form; ZERODIFF-Q1 (a), user 2026-12-16): the text of the arm below is MATCH as
 * written (linked, m7-fabletest1 r1) with the ps1-split macros PS1_RESIDUE and PS1_GET_S8_SCALAR (docs/hard/hard-m7-fabletest1.md), but
 * the signed player byte +0x51E (PlTail.f51E) indexes the eight-row D_80089C6C, and no write path proves it 0..7 ([P5] bound-overrun,
 * user ruling 2026-11-29; as shl_09 Shl09_update_attachment_matrix). So that indexed form builds for the PS1 only, and this PC body
 * reads the scale halfword the original reads, at the table's address + 8 * level + 4 in the RAM image (inside main RAM for every
 * signed byte: defined C; not a clamp). Functest shl_05_Shl05_initialize_shot (levels -128, -1, 8 and 127 beside 0..7). */
/* PS1-layout: the velocity scale (+4) of row i of D_80089C6C through the RAM image, for any signed byte i (the extent past the eight rows is unproven). */
#define SHOT_SCALE(i) (*PS1_P(s16, PS1_A(D_80089C6C) + (u32)((s32)(i) * 8 + 4)))
void Shl05_initialize_shot(StgRec *shot) {
    SVECTOR direction;
    SVECTOR rotation;
    VECTOR velocity;
    MATRIX matrix;

    PS1_RESIDUE(rotation.pad);
    PS1_RESIDUE(direction.pad);
    Nearobj_mask_clear(shot->f0C);
    STG_REWRITE_FLAGS(shot->f00);
    shot->f09 = 0;
    shot->f0B = 0;
    shot->state = 0;
    shot->f0E = 0;
    shot->fC4 = 0;
    PS1_SET_HALF_BYTE_BYTE(shot->fC8, shot->fCA, shot->fCB, 0, 0, 0);
    shot->f06 |= 0x20;
    rotation.vx = Camera_get_shot_pitch();
    rotation.vy = shot->f64 & 0xFFF;
    rotation.vz = 0;
    RotMatrixYXZ(&rotation, &matrix);
    direction.vx = 0;
    direction.vy = 0;
    direction.vz = -0x1000;
    ApplyMatrix(&matrix, &direction, &velocity);
    direction.vx = velocity.vx;
    direction.vy = velocity.vy;
    direction.vz = velocity.vz;
    /* the signed player byte is read for each axis, as the original loads it */
    shot->vel_x = (direction.vx * SHOT_SCALE(((PL_WORK *)Player_work)->f4F4.f51E)) >> 4;
    shot->vel_y = (direction.vy * SHOT_SCALE(((PL_WORK *)Player_work)->f4F4.f51E)) >> 4;
    shot->vel_z = (direction.vz * SHOT_SCALE(((PL_WORK *)Player_work)->f4F4.f51E)) >> 4;
    shot->accel_x = 0;
    shot->f50 = 0;
    shot->f7C = 0;
    shot->f88 = 0x3D48000E;
    shot->f8C = 0x2C808080;
    shot->accel_y = 0x200;
    Math_round_fixed_to_s16(((Shl05Motion *)shot)->fix.values, ((Shl05Motion *)shot)->pos.values);
    ((Shl05Motion *)shot)->previous_fix.point.x = (s32)((u32)((Shl05Motion *)shot)->fix.point.x - ((u32)(s32)shot->vel_x << 10));
    ((Shl05Motion *)shot)->previous_fix.point.y = ((Shl05Motion *)shot)->fix.point.y;
    ((Shl05Motion *)shot)->previous_fix.point.z = (s32)((u32)((Shl05Motion *)shot)->fix.point.z - ((u32)(s32)shot->vel_z << 10));
    Math_round_fixed_to_s16(((Shl05Motion *)shot)->previous_fix.values, ((Shl05Motion *)shot)->previous_pos.values);
    shot->f78 = (s32)PS1_A(Shl05_collision_bounds);
    ((StgDisp *)shot)->display_size = Shl05_display_size_pairs[0]; /* PS1-layout */
    ((StgDisp *)shot)->display_height = Shl05_display_heights[0]; /* PS1-layout */
    ((StgDisp *)shot)->f98 = 0x18;
    shot->f00 |= 2;
    shot->f74 = 1;
    Shl05_update_distance_value(shot);
    ((StgDisp *)shot)->display_x = shot->pos.x;
    ((StgDisp *)shot)->display_y = shot->pos.y - 8;
    ((StgDisp *)shot)->display_z = shot->pos.z;
    shot->f0E &= 0xFB;
    shot->f08++;
    Sound_queue_command_at(0x127, &shot->pos);
    /* NEEDED: the asm tests only the low halfword of the result (sll 16); without the (s16): 3 differing lines, 616 -> 612 B (formlint) */
    if ((s16)Shl05_resolve_shot_contact(shot) != 0) {
        shot->f08 = 3;
        shot->f0D = 0;
    }
}
#undef SHOT_SCALE
#else
/* PS1EXACT(P5 bound-overrun): indexes the eight-row D_80089C6C by the unchecked signed player byte +0x51E, as the original */
void Shl05_initialize_shot(StgRec *shot) {
    SVECTOR direction;
    SVECTOR rotation;
    VECTOR velocity;
    MATRIX matrix;

    PS1_RESIDUE(rotation.pad);
    PS1_RESIDUE(direction.pad);
    Nearobj_mask_clear(shot->f0C);
    STG_REWRITE_FLAGS(shot->f00);
    shot->f09 = 0;
    shot->f0B = 0;
    shot->state = 0;
    shot->f0E = 0;
    shot->fC4 = 0;
    PS1_SET_HALF_BYTE_BYTE(shot->fC8, shot->fCA, shot->fCB, 0, 0, 0);
    shot->f06 |= 0x20;
    rotation.vx = Camera_get_shot_pitch();
    rotation.vy = shot->f64 & 0xFFF;
    rotation.vz = 0;
    RotMatrixYXZ(&rotation, &matrix);
    direction.vx = 0;
    direction.vy = 0;
    direction.vz = -0x1000;
    ApplyMatrix(&matrix, &direction, &velocity);
    direction.vx = velocity.vx;
    direction.vy = velocity.vy;
    direction.vz = velocity.vz;
    /* a scalar-view read of the signed player byte, as the original: it forms the byte's address once and loads the byte for each axis */
    shot->vel_x = (direction.vx * D_80089C6C[PS1_GET_S8_SCALAR(((PL_WORK *)Player_work)->f4F4.f51E)].scale) >> 4;
    shot->vel_y = (direction.vy * D_80089C6C[PS1_GET_S8_SCALAR(((PL_WORK *)Player_work)->f4F4.f51E)].scale) >> 4;
    shot->vel_z = (direction.vz * D_80089C6C[PS1_GET_S8_SCALAR(((PL_WORK *)Player_work)->f4F4.f51E)].scale) >> 4;
    shot->accel_x = 0;
    shot->f50 = 0;
    shot->f7C = 0;
    shot->f88 = 0x3D48000E;
    shot->f8C = 0x2C808080;
    shot->accel_y = 0x200;
    Math_round_fixed_to_s16(((Shl05Motion *)shot)->fix.values, ((Shl05Motion *)shot)->pos.values);
    ((Shl05Motion *)shot)->previous_fix.point.x = (s32)((u32)((Shl05Motion *)shot)->fix.point.x - ((u32)(s32)shot->vel_x << 10));
    ((Shl05Motion *)shot)->previous_fix.point.y = ((Shl05Motion *)shot)->fix.point.y;
    ((Shl05Motion *)shot)->previous_fix.point.z = (s32)((u32)((Shl05Motion *)shot)->fix.point.z - ((u32)(s32)shot->vel_z << 10));
    Math_round_fixed_to_s16(((Shl05Motion *)shot)->previous_fix.values, ((Shl05Motion *)shot)->previous_pos.values);
    shot->f78 = (s32)PS1_A(Shl05_collision_bounds);
    ((StgDisp *)shot)->display_size = Shl05_display_size_pairs[0]; /* PS1-layout */
    ((StgDisp *)shot)->display_height = Shl05_display_heights[0]; /* PS1-layout */
    ((StgDisp *)shot)->f98 = 0x18;
    shot->f00 |= 2;
    shot->f74 = 1;
    Shl05_update_distance_value(shot);
    ((StgDisp *)shot)->display_x = shot->pos.x;
    ((StgDisp *)shot)->display_y = shot->pos.y - 8;
    ((StgDisp *)shot)->display_z = shot->pos.z;
    shot->f0E &= 0xFB;
    shot->f08++;
    Sound_queue_command_at(0x127, &shot->pos);
    /* NEEDED: the asm tests only the low halfword of the result (sll 16); without the (s16): 3 differing lines, 616 -> 612 B (formlint) */
    if ((s16)Shl05_resolve_shot_contact(shot) != 0) {
        shot->f08 = 3;
        shot->f0D = 0;
    }
}
#endif

extern s8 Game_stage[];
void Stg_integrate_clamped_velocity(StgRec *rec);
void Shl05_fill_impact_effect(StgRec *, StgRec *);

/* Per-frame step of the object: a hit (Contact_probe_and_damage) or a set f7C ends it (an effect record from the pool, if one is free, is set up by
 * Shl05_fill_impact_effect; then the record is cleared and released); otherwise the previous fix/pos are saved at 0x34/0x2C, the display word reset,
 * the motion stepped (Stg_integrate_clamped_velocity) and both positions refreshed. In stages 0x10/0x11 at or above y -1 the object is released too.
 * A landing (Shl05_resolve_shot_contact) or the 150th frame of the state counter switches to handler 3; otherwise the counter and the 6-frame size
 * cycle f09 advance. The display position at 0x90 follows pos (y raised by 8) with the size pair of the cycle at 0x96/0x97. */
/* Advances the flying shot, motion history and six-frame display cycle.
 * Contact or the stage height rule releases it; landing or the age limit selects state 3.
 * Updates the distance value used by the shot's display. */
void Shl05_update_flying_shot(StgRec *shot) {
    StgMove *motion = (StgMove *)shot;
    u8 *fx;

    Shl05_update_distance_value(shot);
    if (Contact_probe_and_damage((u8 *)shot, 0) != 0 || shot->f7C != 0) {
        shot->f9C = 0;
        fx = Pool_take_small_effect();
        if (fx != NULL) {
            Shl05_fill_impact_effect(shot, (StgRec *)fx);
        }
        shot->f00 = 0;
        Pool_defer_child_effect_free((u8 *)shot);
        return;
    }
    motion->fix2 = motion->fix;
    motion->pos2 = motion->pos;
    shot->f8C = 0x2C808080;
    Stg_integrate_clamped_velocity(shot);
    Math_round_fixed_to_s16(((StgMoveArr *)motion)->fix2.values, ((StgMoveArr *)motion)->pos2.values); /* PS1-layout: three words from 0x34, three halfwords from 0x2C */
    Math_round_fixed_to_s16(((StgMotionArr *)motion)->fix.values, ((StgMotionArr *)motion)->pos.values); /* PS1-layout: three words from 0x1C, three halfwords from 0x14 */
    if ((u32)((u8)Game_stage[0] - 0x10) < 2 && shot->pos.y >= -1) {
        shot->f00 = 0;
        Pool_defer_child_effect_free((u8 *)shot);
        return;
    }
    /* the result is tested as a halfword (sll 16): without the cast 11 lines change and the function shrinks from 464 to 460 bytes */
    if ((s16)Shl05_resolve_shot_contact(shot) != 0) {
        shot->f08 = 3;
        shot->f0D = 0;
    }
    if (shot->state >= 0x96) {
        shot->f08 = 3;
        shot->f0D = 0;
    } else {
        shot->state++;
        shot->f09++;
        if (shot->f09 >= 6) {
            shot->f09 = 0;
        }
    }
    *(u16 *)((u8 *)shot + 0x90) = shot->pos.x; /* PS1-layout */
    *(u16 *)((u8 *)shot + 0x92) = shot->pos.y - 8; /* PS1-layout */
    *(u16 *)((u8 *)shot + 0x94) = shot->pos.z; /* PS1-layout */
    *((u8 *)shot + 0x96) = Shl05_display_size_pairs[shot->f09 * 2]; /* PS1-layout */
    *((u8 *)shot + 0x97) = Shl05_display_size_pairs[shot->f09 * 2 + 1]; /* PS1-layout */
}

/* Ends the record's flight: sets up its display (words 0x88/0x8C, size pair 0xD8/0xD8 at 0x96/0x97, 0x20 at 0x98) with the position and the display
 * position at 0x90 both taken from the high halves of the fixed-point position at 0x1C, hands an effect record from the pool (Pool_take_small_effect), if one is
 * free, to Shl05_fill_impact_effect, then clears the record and releases it (Pool_defer_child_effect_free). */
/* Refreshes the shot's display and position from its fixed-point coordinates.
 * Allocates its impact effect when possible, then clears and releases the shot.
 * Runs as the flight-ending state. */
void Shl05_release_shot(StgRec *rec) {
    s32 x;
    s32 y;
    s32 z;
    u8 *fx;
    StgPosUV *display_pos = (StgPosUV *)((u8 *)rec + 0x90); /* PS1-layout */

    rec->f88 = 0x3D48000E;
    x = ((u16 *)((u8 *)rec + 0x1C))[1]; /* PS1-layout: high halves of fix x, y, z */
    y = ((u16 *)((u8 *)rec + 0x1C))[3]; /* PS1-layout */
    z = ((u16 *)((u8 *)rec + 0x1C))[5]; /* PS1-layout */
    rec->f8C = 0x2C808080;
    display_pos->u = 0xD8;
    display_pos->v = 0xD8;
    ((StgDisp *)rec)->f98 = 0x20;
    rec->pos.x = x;
    display_pos->x = x;
    rec->pos.y = y;
    display_pos->y = y;
    rec->pos.z = z;
    display_pos->z = z;
    fx = Pool_take_small_effect();
    if (fx != NULL) {
        Shl05_fill_impact_effect(rec, (StgRec *)fx);
    }
    rec->f00 = 0;
    Pool_defer_child_effect_free((u8 *)rec);
}

/* Per-frame step of the object once it has landed: a hit (Contact_probe_and_damage) or a set f7C releases it (an effect record from the pool, if one is
 * free, is set up by Shl05_fill_impact_effect, then the record is cleared and released); otherwise the previous fix/pos are saved at 0x34/0x2C, the
 * motion stepped (Stg_integrate_clamped_velocity) and both positions refreshed. In stages 0x10/0x11 at or above y -1 the record is cleared and released at
 * once. Then the landing test (Shl05_resolve_shot_contact), the display position at 0x90 (y raised by 8) with the size pair of the cycle f09 at
 * 0x96/0x97 (the cycle advances while the x speed f44 is not zero), Shl05_update_distance_value, and for 30 frames of f0D the display word 0x8C blinks
 * (every frame for the first 15, every other frame after) between 0x2C808080 and 0x2CFFFFFF; after them the record is released. */
/* Advances the landed shot and display cycle, updating the distance value.
 * Blinks it for its final frames, then emits an impact and releases it.
 * Contact or the stage height rule can release it earlier. */
/* Original-note local names: `mask` is now `blink_mask`. */
void Shl05_update_landed_shot(StgRec *shot) {
    StgMove *motion = (StgMove *)shot;
    u8 *fx;
    s32 fade_age;
    s16 blink_mask; /* a halfword mask (sll/sra 16 before the and): an s32 one changes 11 lines and shrinks the function from 504 to 496 bytes */

    if (Contact_probe_and_damage((u8 *)shot, 0) != 0 || shot->f7C != 0) {
        shot->f9C = 0;
    } else {
        motion->fix2 = motion->fix;
        motion->pos2 = motion->pos;
        Stg_integrate_clamped_velocity(shot);
        Math_round_fixed_to_s16(((StgMoveArr *)motion)->fix2.values, ((StgMoveArr *)motion)->pos2.values); /* PS1-layout: three words from 0x34, three halfwords from 0x2C */
        Math_round_fixed_to_s16(((StgMotionArr *)motion)->fix.values, ((StgMotionArr *)motion)->pos.values); /* PS1-layout: three words from 0x1C, three halfwords from 0x14 */
        if ((u32)((u8)Game_stage[0] - 0x10) < 2 && shot->pos.y >= -1) {
            shot->f00 = 0;
            Pool_defer_child_effect_free((u8 *)shot);
            return;
        }
        Shl05_resolve_shot_contact(shot);
        *(u16 *)((u8 *)shot + 0x90) = shot->pos.x; /* PS1-layout */
        *(u16 *)((u8 *)shot + 0x92) = shot->pos.y - 8; /* PS1-layout */
        *(u16 *)((u8 *)shot + 0x94) = shot->pos.z; /* PS1-layout */
        *((u8 *)shot + 0x96) = Shl05_display_size_pairs[shot->f09 * 2]; /* PS1-layout */
        /* the h column read from its own symbol Shl05_display_heights (= &Shl05_display_size_pairs[1]): indexing it as Shl05_display_size_pairs[f09 * 2 + 1] gives the function
         * an 8-byte stack slot it never uses (frame 0x20 instead of 0x18); the wrap above (and Shl05_update_flying_shot's) keeps f09 below 6, so every
         * index lies inside the 11 words from Shl05_display_heights to the end of the pair table */
        *((u8 *)shot + 0x97) = Shl05_display_heights[shot->f09 * 2]; /* PS1-layout */
        if (shot->vel_x != 0) {
            shot->f09++;
            if (shot->f09 >= 6) {
                shot->f09 = 0;
            }
        }
        Shl05_update_distance_value(shot);
        fade_age = *(s8 *)&shot->f0D;
        if (fade_age < 0x1E) {
            blink_mask = fade_age < 0xF ? 1 : -1;
            if (fade_age & blink_mask) {
                if (*((u8 *)shot + 0x8C) == 0xFF) { /* PS1-layout: the low byte of f8C */
                    shot->f8C = 0x2C808080;
                } else {
                    shot->f8C = 0x2CFFFFFF;
                }
            }
            shot->f0D++;
            return;
        }
    }
    fx = Pool_take_small_effect();
    if (fx != NULL) {
        Shl05_fill_impact_effect(shot, (StgRec *)fx);
    }
    shot->f00 = 0;
    Pool_defer_child_effect_free((u8 *)shot);
}

/* Sets the record up for its next placement: the two display words at 0x88/0x8C, the halfword position refreshed from the fixed-point one
 * (Math_round_fixed_to_s16), the display position at 0x90 (y raised by 16), the fix/pos copies at 0x34/0x2C, the two size bytes at 0x96/0x97, 0x20
 * at 0x98 and bit 1 of the flags. */
/* Refreshes the shot's display position and motion history from fixed-point coordinates.
 * Sets its display size and enables mask 0x02 for the next placement. */
void Shl05_refresh_shot_display(StgRec *rec) {
    StgMove *motion = (StgMove *)rec;
    StgPosUV *display_pos = (StgPosUV *)((u8 *)rec + 0x90); /* PS1-layout */

    rec->f88 = 0x3D48000E;
    rec->f8C = 0x2C808080;
    /* fix and pos are read again below after the call (the callee reads the fixed-point words and writes pos: caching them in locals changes 22 lines and grows the
     * function from 196 to 228 bytes) */
    Math_round_fixed_to_s16(((StgMotionArr *)motion)->fix.values, ((StgMotionArr *)motion)->pos.values); /* PS1-layout: three words from 0x1C, three halfwords from 0x14 */
    display_pos->x = rec->pos.x;
    display_pos->y = rec->pos.y - 0x10;
    display_pos->z = rec->pos.z;
    motion->fix2 = motion->fix;
    motion->pos2 = motion->pos;
    display_pos->u = 0xD8;
    display_pos->v = 0xD8;
    ((StgDisp *)rec)->f98 = 0x20;
    rec->f00 |= 2;
}

void Stg_fill_position_effect_19(StgRec *rec, StgFx *fx);

/* The 0x34 bytes from 0x88 of the record, copied whole into an effect record from 0x14 (PS1-layout). */
typedef struct {
    u32 w[13];
} StgCopy34;
PS1_LAYOUT(StgCopy34, 0x34);

/* Returns settled (0 unless set below). Sets f74 = 1, calls Shl05_update_distance_value(rec), contact_mask =
 * Contact_move_actor(rec); nothing more happens when contact_mask == 0. When contact_mask & 0x1000 is set: if
 * |f46| < 0x1001, settled = 1 and f44, f46, f48, f4C, f4E, f50 are cleared; else f46 = |f46 *
 * 0xA0| >> 8 and f44, f48 are halved (arithmetic shift). Then if Game_stage[0] == STAGE_LAKE_JYUN and
 * pos.y == -1: Pool_defer_child_effect_free(rec), Sound_queue_command_at(0x102, &pos), fx = Pool_take_small_effect(), copy the
 * 0x34 bytes at +0x88 into fx + 0x14 when fx is non-NULL, then Stg_fill_position_effect_19(rec, fx) (even
 * when fx is NULL); otherwise Sound_queue_command_at(0x129, &pos), fx = Pool_take_small_effect() and, when non-
 * NULL, kind = 1, f2 = 0x83, f3 = 0 and the same copy. When contact_mask & 0x1000 is clear:
 * Sound_queue_command_at(0x129, &pos) unless (Game_stage[0] == STAGE_LAKE_JYUN and pos.y == -1), then the same fx
 * fill as above. When contact_mask != 0, Contact_reflect_speed(rec + 0x44, mask) runs last. */
/* Tests terrain contact, reflects or stops the shot and returns whether it settled.
 * Emits the contact sound and effect, with a special release at stage 0x0B's floor.
 * Called during initialization and the flying and landed states. */
/* Original-note local names: `mask` is now `contact_mask`. */
s32 Shl05_resolve_shot_contact(StgRec *rec) {
    s32 settled;
    s32 contact_mask;
    s32 vertical_speed;
    s32 scaled_speed;
    u32 magnitude;
    StgFx *fx;

    settled = 0;
    rec->f74 = 1;
    Shl05_update_distance_value(rec);
    contact_mask = Contact_move_actor((u8 *)rec);
    if (contact_mask != 0) {
        if (contact_mask & 0x1000) {
            vertical_speed = rec->vel_y;
            if (vertical_speed >= 0 ? vertical_speed < 0x1001 : -vertical_speed < 0x1001) {
                settled = 1;
                rec->vel_x = 0;
                rec->vel_y = 0;
                rec->vel_z = 0;
                rec->accel_x = 0;
                rec->accel_y = 0;
                rec->f50 = 0;
            } else {
                scaled_speed = rec->vel_y * 0xA0;
                magnitude = (u32)scaled_speed >> 8;
                if (scaled_speed < 0) {
                    magnitude = (u32)-scaled_speed >> 8;
                }
                rec->vel_y = magnitude;
                rec->vel_x = (s32)((u32)(u16)rec->vel_x << 16) >> 17;
                rec->vel_z = (s32)((u32)(u16)rec->vel_z << 16) >> 17;
            }
            if (Game_stage[0] == STAGE_LAKE_JYUN && rec->pos.y == -1) {
                Pool_defer_child_effect_free((u8 *)rec);
                Sound_queue_command_at(0x102, &rec->pos);
                fx = (StgFx *)Pool_take_small_effect();
                if (fx != NULL) {
                    *(StgCopy34 *)((u8 *)fx + 0x14) = *(StgCopy34 *)((u8 *)rec + 0x88); /* PS1-layout */
                }
                Stg_fill_position_effect_19(rec, fx);
            } else {
                Sound_queue_command_at(0x129, &rec->pos);
                fx = (StgFx *)Pool_take_small_effect();
                if (fx != NULL) {
                    fx->flag = 1;
                    fx->kind = 0x83;
                    fx->f3 = 0;
                    *(StgCopy34 *)((u8 *)fx + 0x14) = *(StgCopy34 *)((u8 *)rec + 0x88); /* PS1-layout */
                }
            }
        } else {
            if (Game_stage[0] != STAGE_LAKE_JYUN || rec->pos.y != -1) {
                Sound_queue_command_at(0x129, &rec->pos);
            }
            fx = (StgFx *)Pool_take_small_effect();
            if (fx != NULL) {
                fx->flag = 1;
                fx->kind = 0x83;
                fx->f3 = 0;
                *(StgCopy34 *)((u8 *)fx + 0x14) = *(StgCopy34 *)((u8 *)rec + 0x88); /* PS1-layout */
            }
        }
        Contact_reflect_speed((SVECTOR *)((u8 *)rec + 0x44), contact_mask); /* PS1-layout: the callee reads the whole 8-byte vector */
    }
    return settled;
}

/* Velocity step: adds the accelerations f4C/f4E/f50 to the speeds f44/f46/f48, clamps each to +-0x6000 and adds each << 8 to the fixed-point position
 * f1C/f20/f24. The original then rewrites pos unchanged (STG_REWRITE_HALF). Called by the flying and landed states. */
void Stg_integrate_clamped_velocity(StgRec *rec) {
    rec->vel_x += rec->accel_x;
    rec->vel_y += rec->accel_y;
    rec->vel_z += rec->f50;
    if (rec->vel_x < -0x6000) {
        rec->vel_x = -0x6000;
    } else if (rec->vel_x > 0x6000) {
        rec->vel_x = 0x6000;
    }
    if (rec->vel_y < -0x6000) {
        rec->vel_y = -0x6000;
    } else if (rec->vel_y > 0x6000) {
        rec->vel_y = 0x6000;
    }
    if (rec->vel_z < -0x6000) {
        rec->vel_z = -0x6000;
    } else if (rec->vel_z > 0x6000) {
        rec->vel_z = 0x6000;
    }
    rec->f1C += (u32)rec->vel_x << 8;
    rec->f20 += (u32)rec->vel_y << 8;
    rec->f24 += (u32)rec->vel_z << 8;
    STG_REWRITE_HALF(rec->pos.x);
    STG_REWRITE_HALF(rec->pos.y);
    STG_REWRITE_HALF(rec->pos.z);
}

extern s8 D_800B56CC;

typedef struct {
    u8 b[8];
} Bytes8; /* Fills the effect record dst: f00 = 5, f02 = 0x80, f03 = 2, f0E = 1, f0D = 1 when D_800B56CC is 0 (else 2),
 * and copies the 8 bytes at src + 0x14 to dst + 0x38. Called by Shl05_update_flying_shot when the shot ends. */
/* unaligned-capable 8-byte copy unit */

/* Initializes an allocated impact effect at the source shot position.
 * D_800B56CC selects variant 1 or 2; called when the shot is released. */
void Shl05_fill_impact_effect(StgRec *src, StgRec *dst) {
    dst->f00 = 5;
    dst->f02 = 0x80;
    dst->f03 = 2;
    dst->f0E = 1;
    if (D_800B56CC == 0) {
        dst->f0D = 1;
    } else {
        dst->f0D = 2;
    }
    *(Bytes8 *)((u8 *)dst + 0x38) = *(Bytes8 *)((u8 *)src + 0x14);
}

/* distance = Shl05_distance_3s16(Player_work_pos, &pos); Shl05_player_distance = 0x80 if distance >= 0x1C00 (unsigned), else distance >>
 * 6. */
/* Stores the scaled distance from the player to the shot in Shl05_player_distance.
 * Distances at least 0x1C00 select 0x80; called by initialization and shot states. */
void Shl05_update_distance_value(StgRec *rec) {
    u32 distance = Shl05_distance_3s16((StgPos *)Player_work_pos, &rec->pos);
    u32 capped;

    if (distance >= 0x1C00U) {
        capped = 0x80;
    } else {
        capped = distance >> 6;
    }
    Shl05_player_distance = capped;
}

/* Returns SquareRoot0 of the sum of the squared per-axis differences (x, y, z halfwords) of
 * the two positions. */
/* Returns the integer distance between two three-coordinate positions using SquareRoot0.
 * Called when refreshing the shot's player-distance value.
 * The copy of main's Math_distance_3s16: an overlay cannot define a main name again, so it takes its own. */
u32 Shl05_distance_3s16(StgPos *pos_a, StgPos *pos_b) {
    s32 dx;
    s32 dy;
    s32 dz;

    dx = pos_a->x - pos_b->x;
    dy = pos_a->y - pos_b->y;
    dz = pos_a->z - pos_b->z;
    return SquareRoot0((dx * dx) + (dy * dy) + (dz * dz));
}

/* Effect record effect: kind = 1, f2 = 0x19, f3 = 0, f38 = rec->pos. */
/* Fills a kind-1, variant-0x19 effect at the source position.
 * Called for the shot's special stage-0x0B floor contact.
 * Family name; the stage copies keep their address names for now (lane6 files). */
void Stg_fill_position_effect_19(StgRec *rec, StgFx *effect) {
    effect->flag = 1;
    effect->kind = 0x19;
    effect->f3 = 0;
    effect->pos = rec->pos;
}
