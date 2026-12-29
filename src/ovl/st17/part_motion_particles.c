#include "common.h"
#include "ps1ptr.h"
#include "ovl/stgrec.h"
#include "objhdr.h"
#include "stgqueue.h"
#include "stgspawn.h"
#include "actoranim.h"
#include "plwork.h"
#include "psyq/libc.h"
#include "psyq/libgte.h"
#include "stgmove.h"
#include "actorhelpers.h"
#include "scene.h"
extern u8 St17_scene_06_cue_3_spawn_record[];
extern u8 St17_scene_06_cue_2_spawn_record[];
extern u8 St17_scene_03_cue_3_spawn_record[];
void Actor_pose_build_yxz(u8 *rec);
void St17_step_cursor_effect_group(u8 *record_bytes);
void St17_dispatch_particle(StgRec *);
void Stg_particle_emitter_step(StgRec *obj);
void Stg_particle_fade_step(StgRec *);
void Stg_fx_spawn_kind5_at_pos(void *motion_bytes);
void Pool_defer_classC0_free(u8 *rec);
void Pool_release_small_effect(u8 *rec);
void St17_finish_entry_setup_idle(void);
extern s8 D_800C1B62[];
extern s8 D_800C1B61[];
extern u32 St17_area_handler_rows[];
extern u8 D_800989F8[];
void Stg_area_row_handler_run(void);
void St17_step_air_battle_area_00_idle(StgRec *unused_0);
void St17_step_air_battle_area_01_idle(StgRec *unused_0);
void St17_step_air_battle_area_02_idle(StgRec *unused_0);
extern u32 St17_axis_motion_phases[];
void St17_dispatch_axis_motion_phase(ObjHdr *hdr);
void Stg_set_f89_low6(StgRec89 *obj, s32 value);
extern u32 St17_spark_group_kinds[];
void Stg_spark_class_run(ObjHdr *h);
extern u32 St17_timed_model_animation_phases[];
void St17_dispatch_timed_model_animation_phase(ObjHdr *hdr);
/* The object a swaying part watches (PS1-layout: the byte at 0x09 is its phase, the signed byte at 0x0E a request; only the fields seen). */
typedef struct {
    u8 pad0[0x9];
    u8 source_phase;          /* 0x09 */
    u8 padA[0x4];
    s8 fE;          /* 0x0E */
    u8 padF;
} StgSwaySrc;
PS1_LAYOUT(StgSwaySrc, 0x10);

/* The record handed to St17_step_part_entry as the second argument (PS1-layout: offsets in the comments; only the fields seen). */
typedef struct {
    u32 src;        /* 0x00, address of a StgSwaySrc (PS1_P) */
    u16 flags;         /* 0x04, flag bits */
    u16 random_bits;         /* 0x06 */
    u8 pad8[0x6];
    s16 step_ticks;         /* 0x0E, step counter */
    s16 delay;        /* 0x10 */
    s16 f12;        /* 0x12 */
    s16 f14;        /* 0x14 */
    s16 f16;        /* 0x16 */
    u8 pad18[0x4];
    s16 f1C;        /* 0x1C */
    u8 pad1E[0x2];
} StgSwayRec;
PS1_LAYOUT(StgSwayRec, 0x20);

/* Per-frame step of a part driven by the record sub_words (st) and an object whose address is held in
 * its first word (src). Before the switch: when f0B is nonzero and below 6 and the signed byte at
 * src + 0x0E is above 0, f0B = 6. Switch on f0B. Case 0 sets f44, st fE and st f10 to 0, increments
 * f0B and falls into case 1. Case 1 increments f0B when the byte at src + 9 is 2. Case 2 subtracts
 * 0x80 from pos.z and increments st fE; when st fE reaches 0x60 it sets pos.y to 0, pos.z to 0x800
 * (f0C 0), 0xA00 (f0C 1 or 2) or 0xC00 (f0C 3 or 4), sets (st fE, st f10) to (0, 0x10) when f0C is
 * 0, (8, 8) when f0C is 1 or 2, else (0x10, 0), and increments f0B. Case 3 decrements st fE while
 * it is nonzero, else increments f0B. Case 4 subtracts 0x10 from pos.y; when pos.y is below -0x7FF
 * it sets pos.y to -0x800 and increments f0B, else decrements f46 when f46 is 3 or more. Case 5
 * sets f0B to 8 when st f10 is 0, else decrements st f10. Case 6 increments f0B when the signed
 * byte at src + 0x0E is 2. Case 7 sets pos.z by f0C as in case 2, then pos.y to -0x800 and
 * increments f0B. Case 8, when the byte at src + 9 is 3: st fE = 0x80, f46 = 4, (f44, f48) = (0,
 * 0), (4, 0), (-4, 4), (8, 4) or (-8, 8) for f0C 0 to 4, f0B++. Case 9 either (st fE is 0) zeroes
 * f44, f48 and f46 and increments f0B, or adds f44, f46 and f48 to pos.x, y and z and decrements st
 * fE. Case 10 sets the mask 0x0002 in st f4, zeroes f48, f46, f44, st f16, f14, f12 and fE, sets st
 * f10 to f0C * 64 and increments f0B. Case 11, when st f10 is 0: Sound_queue_command_at(0x1A0, &pos), f48 =
 * 0, st f1C = st f6 & 0xF00, f0B = 0, state++; else f48 = -8 and st f10--; either way pos.z += f48.
 * After the switch, f1C, f20 and f24 get pos.x, y and z shifted left 16. */
/* Place each linked part by index when the source enters its starting phase.
 * Advance the timed approach and publish the part's fixed-point position. */
void St17_step_part_entry(StgRec *part, s32 *motion_words) {
    StgSwayRec *motion = (StgSwayRec *)motion_words;

    if (part->f0B != 0 && part->f0B < 6 && PS1_P(StgSwaySrc, motion->src)->fE > 0) {
        part->f0B = 6;
    }
    switch (part->f0B) {
    case 0:
        part->vel_x = 0;
        motion->step_ticks = 0;
        motion->delay = 0;
        part->f0B++;
        /* fallthrough */
    case 1:
        if (PS1_P(StgSwaySrc, motion->src)->source_phase == 2) {
            part->f0B++;
        }
        break;
    case 2:
        part->pos.z -= 0x80;
        motion->step_ticks++;
        if (motion->step_ticks == 0x60) {
            part->pos.y = 0;
            switch (part->f0C) { /* case 1 and case 2 keep identical bodies apart: the jump table has a separate arm for each */
            case 1:
                part->pos.z = 0xA00;
                break;
            case 0:
                part->pos.z = 0x800;
                break;
            case 2:
                part->pos.z = 0xA00;
                break;
            case 3:
            case 4:
                part->pos.z = 0xC00;
                break;
            }
            if (part->f0C == 0) {
                motion->step_ticks = 0;
                motion->delay = 0x10;
            } else if (part->f0C >= 1 && part->f0C < 3) {
                motion->step_ticks = 8;
                motion->delay = 8;
            } else {
                motion->step_ticks = 0x10;
                motion->delay = 0;
            }
            part->f0B++;
        }
        break;
    case 3:
        if (motion->step_ticks != 0) {
            motion->step_ticks--;
        } else {
            part->f0B++;
        }
        break;
    case 4:
        part->pos.y -= 0x10;
        if (part->pos.y < -0x7FF) {
            part->pos.y = -0x800;
            part->f0B++;
        } else if (part->vel_y >= 3) {
            part->vel_y--;
        }
        break;
    case 5:
        if (motion->delay == 0) {
            part->f0B = 8;
        } else {
            motion->delay--;
        }
        break;
    case 6:
        if (PS1_P(StgSwaySrc, motion->src)->fE == 2) {
            part->f0B++;
        }
        break;
    case 7:
        part->pos.y = 0; /* stored, then stored again below: the original does both */
        switch (part->f0C) { /* case 1 and case 2 keep identical bodies apart: the jump table has a separate arm for each */
        case 1:
            part->pos.z = 0xA00;
            break;
        case 0:
            part->pos.z = 0x800;
            break;
        case 2:
            part->pos.z = 0xA00;
            break;
        case 3:
        case 4:
            part->pos.z = 0xC00;
            break;
        }
        part->pos.y = -0x800;
        part->f0B++;
        break;
    case 8:
        if (PS1_P(StgSwaySrc, motion->src)->source_phase == 3) {
            motion->step_ticks = 0x80;
            part->vel_y = 4;
            switch (part->f0C) {
            case 0:
                part->vel_x = 0;
                part->vel_z = 0;
                break;
            case 1:
                part->vel_x = 4;
                part->vel_z = 0;
                break;
            case 2:
                part->vel_x = -4;
                part->vel_z = 4;
                break;
            case 3:
                part->vel_x = 8;
                part->vel_z = 4;
                break;
            case 4:
                part->vel_x = -8;
                part->vel_z = 8;
                break;
            }
            part->f0B++;
        }
        break;
    case 9:
        if (motion->step_ticks == 0) {
            part->vel_x = 0;
            part->vel_z = 0;
            part->vel_y = 0;
            part->f0B++;
        } else {
            part->pos.x += part->vel_x;
            part->pos.y += part->vel_y;
            part->pos.z += part->vel_z;
            motion->step_ticks--;
        }
        break;
    case 10:
        motion->flags |= 2;
        part->vel_z = 0;
        part->vel_y = 0;
        part->vel_x = 0;
        motion->f16 = 0;
        motion->f14 = 0;
        motion->f12 = 0;
        motion->step_ticks = 0;
        motion->delay = part->f0C * 64; /* a multiply: << 6 re-extends the signed byte (sll 24, sra 18) */
        part->f0B++;
        break;
    case 11:
        if (motion->delay == 0) {
            Sound_queue_command_at(0x1A0, &part->pos);
            part->vel_z = 0;
            motion->f1C = motion->random_bits & 0xF00;
            part->f0B = 0;
            part->state++;
        } else {
            part->vel_z = -8;
            motion->delay--;
        }
        part->pos.z += part->vel_z;
        break;
    }
    part->f1C = (u32)(s32)part->pos.x << 16;
    part->f20 = (u32)(s32)part->pos.y << 16;
    part->f24 = (u32)(s32)part->pos.z << 16;
}

/* The record handed to St17_step_part_spiral as the second argument (PS1-layout: offsets in the comments; only the fields seen). */
typedef struct {
    u8 pad0[0x4];
    u16 flags;         /* 0x04, flag bits */
    u16 random_bits;         /* 0x06 */
    u8 pad8[0x6];
    s16 step_ticks;         /* 0x0E, step counter */
    s16 f10;        /* 0x10 */
    u8 pad12[0x4];
    s16 accel_z;        /* 0x16 */
    s16 radius_step;        /* 0x18 */
    s16 radius;        /* 0x1A, radius */
    s16 angle;        /* 0x1C, angle */
    s16 angle_step;        /* 0x1E, angle step */
} StgSwingRec;
PS1_LAYOUT(StgSwingRec, 0x20);

/* Tick a part in St17_air_battle_part_states row 1: advance its radius, angle and axial Z.
 * Derive X/Y with sine and cosine, apply timed resets and update visibility.
 * Play sound 0x150 at the distance threshold; negative Y is up. */
void St17_step_part_spiral(StgRec *obj, s32 *sub_words) {
    StgSwingRec *part_state = (StgSwingRec *)sub_words;
    s32 z;

    switch (obj->f0B) {
    case 0:
        part_state->step_ticks = 0;
        part_state->f10 = 0;
        part_state->radius = 0;
        part_state->accel_z = 0;
        part_state->radius_step = 0;
        if (part_state->random_bits & 1) {
            part_state->angle_step = (part_state->random_bits >> 2) & 7;
        } else {
            part_state->angle_step = -((part_state->random_bits >> 4) & 7);
        }
        obj->f0B++;
        /* fallthrough */
    case 1:
        if (part_state->step_ticks < 0x140) {
            switch (part_state->step_ticks) {
            case 0x0:
                part_state->accel_z = -1;
                part_state->radius_step = 0x14; /* same store as case 0x100, kept apart so the case bodies keep their layout */
                break;
            case 0x60:
                part_state->radius_step = -0x14;
                break;
            case 0x80:
                part_state->accel_z = 1;
                break;
            case 0xA0:
                part_state->flags |= 0x40;
                break;
            case 0xC0:
            case 0x20:
                part_state->accel_z = 0;
                break;
            case 0xE0:
            case 0x40:
                part_state->radius_step = 0;
                break;
            case 0x100:
                part_state->radius_step = 0x14;
                break;
            case 0x120:
                part_state->accel_z = -1;
                break;
            }
            part_state->angle += part_state->angle_step;
            part_state->step_ticks++;
        } else {
            part_state->accel_z = 0;
            part_state->radius_step = 0;
            part_state->flags |= 0x40;
            if ((s8)obj->f0E < 3 && (s8)obj->f0F != 0) {
                obj->state++;
            }
            obj->f0B = 0;
        }
        break;
    }
    obj->vel_z += part_state->accel_z;
    obj->pos.z += obj->vel_z;
    part_state->radius += part_state->radius_step;
    obj->pos.x = (part_state->radius * rsin(part_state->angle)) >> 0xC;
    obj->pos.y = ((part_state->radius * rcos(part_state->angle)) >> 0xC) - 0x600;
    obj->vel_x = ((StgMove *)obj)->pos2.x < obj->pos.x ? 1 : -1;
    if (part_state->flags & 0x40) {
        if (part_state->step_ticks == 0xA1) {
            obj->pos.y = -0x600;
            z = -0x800;
        } else {
            obj->pos.y = -0x600;
            z = 0x800;
        }
        obj->pos.x = 0;
        obj->pos.z = z; /* z chosen in the arms and stored after x: the original's store order */
        part_state->flags &= 0xFFBF;
    }
    obj->f1C = (u32)(s32)obj->pos.x << 0x10;
    /* NEEDED (formlint plain variants): reread obj->pos.y x2 cached in a new local of the field's
     * own type: 14 differing lines, size 944 -> 932 B.
     */
    obj->f20 = (u32)(s32)obj->pos.y << 0x10;
    /* NEEDED (formlint plain variants): reread obj->pos.z x2 cached in a new local of the field's
     * own type: 7 differing lines.
     */
    obj->f24 = (u32)(s32)obj->pos.z << 0x10;
    if (obj->pos.z < 0x300) {
        part_state->flags &= 0xFFF7;
    } else if ((part_state->random_bits & 1) && obj->pos.y < -0x600) {
        part_state->flags |= 8;
    }
    if ((u32)obj->f80 <= 0x8FFFFU) {
        if (!(part_state->flags & 0x80)) {
            part_state->flags |= 0x80;
            Sound_queue_command_at(0x150, &obj->pos);
        }
    }
    if ((u32)obj->f80 > 0x240000U) {
        part_state->flags &= 0xFF7F;
    }
}

typedef struct {
    u32 link;       /* 0x00, address of the linked object (a StgRec) */
    u16 flags;      /* 0x04 */
    u8 pad6[0x8];
    s16 step_ticks;         /* 0x0E, step counter */
    s16 f10;        /* 0x10 */
    s16 accel_x;        /* 0x12, velocity x */
    s16 accel_y;        /* 0x14, velocity y */
    s16 accel_z;        /* 0x16, velocity z */
} StgMotion;
PS1_LAYOUT(StgMotion, 0x18);

/* Per-frame step of a part moved by velocity steps, driven by the record object_rec (a StgMotion, with a
 * link to another StgRec). Case 0 of f0B zeroes object_rec f10 and fE, clears the mask 0x0008 of object_rec
 * flags, zeroes f48, f46 and f44, increments f0B and falls into case 1. Case 1, while object_rec fE is
 * below 0x40, selects on fE: f14 = -1, f12 = -1 when f0D is 0 else 1, f16 = 2 (0); f16 = 0 (0xC);
 * f12 = 0 and f14 = 0 (0x10); f14 = 1 (0x20); f12 = 1 when f0D is 0 else -1, and f14 = 0 (0x30);
 * f16 = -2 (0x34); then fE++. Case 1 once fE is 0x40 or more: zeroes f12, f14 and f16, decrements
 * the byte f0F of the linked record and increments f0B. Case 2: when the signed byte f0F of the
 * linked record is 0 or less, fE = 0 and f0B++. Case 3, while fE is below 0x28: f14 = 1 when f0D is
 * 0 else -1 (fE 0), f14 = 0 (8), f14 = -1 when f0D is 0 else 1 (0x20), then fE++; once fE is 0x28
 * or more, f14 = 0 and f0B++. Case 4 sets f0B = 0 and increments state. After the switch: f44 +=
 * f12, f46 += f14, f48 += f16, pos.x, y and z += f44, f46 and f48, and f1C, f20 and the word at
 * +0x24 get pos.x, y and z shifted left 16. */
/* Advance the part's timed movement, then decrement the linked object's count.
 * Wait for that count before running the final motion and advancing state. */
void St17_step_part_sync(StgRec *part, s32 *motion_words) {
    StgMotion *motion = (StgMotion *)motion_words; /* the table passes the motion record as s32 * */
    s32 direction;

    switch (part->f0B) {
    case 0:
        motion->f10 = 0;
        motion->step_ticks = 0;
        motion->flags &= 0xFFF7;
        part->vel_z = 0;
        part->vel_y = 0;
        part->vel_x = 0;
        part->f0B++;
        /* fallthrough */
    case 1:
        if (motion->step_ticks < 0x40) {
            switch (motion->step_ticks) {
            case 0:
                /* f0D is read in each arm: caching it in a local changes 82 lines and shrinks the function from 636 to 604 bytes */
                if (part->f0D == 0) {
                    direction = -1;
                } else {
                    direction = 1;
                }
                motion->accel_y = -1;
                motion->accel_x = direction;
                motion->accel_z = 2;
                break;
            case 0xC:
                motion->accel_z = 0;
                break;
            case 0x10:
                motion->accel_x = 0;
clear_vy: /* shared with the case 8 of the step-3 switch below */
                motion->accel_y = 0;
                break;
            case 0x20:
                motion->accel_y = 1;
                break;
            case 0x30:
                if (part->f0D == 0) {
                    direction = 1;
                } else {
                    direction = -1;
                }
                motion->accel_x = direction;
                goto clear_vy; /* shared tail: the original jumps into the step-1 switch, one copy of the code */
            case 0x34:
                motion->accel_z = -2;
                break;
            }
            motion->step_ticks++;
        } else {
            motion->accel_x = 0;
            motion->accel_y = 0;
            motion->accel_z = 0;
            PS1_P(StgRec, motion->link)->f0F--;
            part->f0B++;
        }
        break;
    case 2:
        if ((s8)PS1_P(StgRec, motion->link)->f0F <= 0) {
            motion->step_ticks = 0;
            part->f0B++;
        }
        break;
    case 3:
        if (motion->step_ticks < 0x28) {
            switch (motion->step_ticks) {
            case 0:
                if (part->f0D == 0) {
                    direction = 1;
                } else {
                    direction = -1;
                }
                motion->accel_y = direction;
                break;
            case 8:
                goto clear_vy; /* shared tail with the 0x30 and 0x10 arms of the step-1 switch */
            case 0x20:
                if (part->f0D == 0) {
                    direction = -1;
                } else {
                    direction = 1;
                }
                motion->accel_y = direction;
                break;
            }
            motion->step_ticks++;
        } else {
            motion->accel_y = 0;
            part->f0B++;
        }
        break;
    case 4:
        part->f0B = 0;
        part->state++;
        break;
    }
    part->vel_x += motion->accel_x;
    part->vel_y += motion->accel_y;
    part->vel_z += motion->accel_z;
    part->pos.x += part->vel_x;
    part->pos.y += part->vel_y;
    part->pos.z += part->vel_z;
    part->f1C = (u32)part->pos.x << 0x10;
    part->f20 = (u32)part->pos.y << 0x10;
    part->f24 = (u32)part->pos.z << 0x10;
}

/* The record handed to St17_step_part_velocity_moves, St17_run_part_velocity_script_0 and St17_run_part_velocity_script_1 as the second argument (PS1-layout: offsets in the comments; only the fields seen). */
typedef struct {
    u8 pad0[0x4];
    u16 flags;         /* 0x04, flag bits */
    u16 random_bits;         /* 0x06 */
    u8 pad8[0x6];
    s16 step_ticks;         /* 0x0E, step counter */
    u8 pad10[0x2];
    s16 accel_x;        /* 0x12 */
    s16 accel_y;        /* 0x14 */
    s16 accel_z;        /* 0x16 */
    u8 pad18[0x2];
    s16 script_index;        /* 0x1A */
    u8 pad1C[0x4];
    s16 restore_x;        /* 0x20 */
    s16 restore_y;        /* 0x22 */
    s16 restore_z;        /* 0x24 */
} StgStepRec;
PS1_LAYOUT(StgStepRec, 0x26);

void St17_run_part_velocity_script_0(StgRec *obj, s32 *sub_words);
void St17_run_part_velocity_script_1(StgRec *obj, s32 *sub_words);

/* Per-frame step of a part moved by velocity steps, driven by the record sub_words (st). Case 0 of f0B
 * zeroes st fE, f12, f14 and f16; when pos.x is below 0, st f20 = 0x300 and st f22 = pos.y - 0x200,
 * else st f20 = -0x300 and st f22 = pos.y + 0x200; st f24 = pos.z, st f1A = st f6 & 1, f0B++, falls
 * into case 1. Case 1 calls St17_run_part_velocity_script_0(obj, st) when st f1A is 0, else St17_run_part_velocity_script_1(obj, st).
 * Case 2, while st fE is below 0x50, selects on fE: (f12, f14) = (1, 0), f20 = 0x300, f22 = pos.y -
 * 0x200 when pos.x is below 0, else (-1, 0), f20 = -0x300, f22 = pos.y + 0x200, then in both f24 =
 * pos.z (0); the mask 0x0008 set in st f4 (8); f12 = 0 and f14 = -1 when pos.x is below 0 else 1
 * (0x20); f12 = -1 when pos.x is 0 or more else 1, and f14 = 0 (0x30); f14 = -1 when pos.x is below
 * 0 else 1 (0x40); the mask 0x0008 cleared in st f4 (0x48); then st fE++. Case 2 once st fE is 0x50
 * or more: zeroes f12, f14, f16 and fE, sets the mask 0x0040 in st f4 and f0B = 0. After the
 * switch, f44 += f12, f46 += f14, f48 += f16, pos += (f44, f46, f48); when the mask 0x0040 of st f4
 * is set, pos = (st f20, f22, f24) and the mask is cleared. Then f1C, f20 and f24 get pos shifted
 * left 16, and the f80 and mask 0x0080 test (Sound_queue_command_at(0x150, &pos), cleared again when
 * (u32)f80 is above 0x240000) runs as in St17_step_part_spiral. */
/* Per-frame step of a part moved by velocity steps, driven by the record sub_words (st). Case 0 of f0B
 * zeroes st fE, f12, f14 and f16; when pos.x is below 0, st f20 = 0x300 and st f22 = pos.y - 0x200,
 * else st f20 = -0x300 and st f22 = pos.y + 0x200; st f24 = pos.z, st f1A = st f6 & 1, f0B++, falls
 * into case 1. Case 1 calls St17_run_part_velocity_script_0(obj, st) when st f1A is 0, else St17_run_part_velocity_script_1(obj, st).
 * Case 2, while st fE is below 0x50, selects on fE: (f12, f14) = (1, 0), f20 = 0x300, f22 = pos.y -
 * 0x200 when pos.x is below 0, else (-1, 0), f20 = -0x300, f22 = pos.y + 0x200, then in both f24 =
 * pos.z (0); the mask 0x0008 set in st f4 (8); f12 = 0 and f14 = -1 when pos.x is below 0 else 1
 * (0x20); f12 = -1 when pos.x is 0 or more else 1, and f14 = 0 (0x30); f14 = -1 when pos.x is below
 * 0 else 1 (0x40); the mask 0x0008 cleared in st f4 (0x48); then st fE++. Case 2 once st fE is 0x50
 * or more: zeroes f12, f14, f16 and fE, sets the mask 0x0040 in st f4 and f0B = 0. After the
 * switch, f44 += f12, f46 += f14, f48 += f16, pos += (f44, f46, f48); when the mask 0x0040 of st f4
 * is set, pos = (st f20, f22, f24) and the mask is cleared. Then f1C, f20 and f24 get pos shifted
 * left 16, and the f80 and mask 0x0080 test (Sound_queue_command_at(0x150, &pos), cleared again when
 * (u32)f80 is above 0x240000) runs as in St17_step_part_spiral. */
void St17_step_part_velocity_moves(StgRec *obj, s32 *sub_words) {
    StgStepRec *st = (StgStepRec *)sub_words;
    s32 step;

    switch (obj->f0B) {
    case 0:
        st->step_ticks = 0;
        st->accel_x = 0;
        st->accel_y = 0;
        st->accel_z = 0;
        if (obj->pos.x < 0) {
            st->restore_x = 0x300;
            st->restore_y = obj->pos.y - 0x200;
        } else {
            st->restore_x = -0x300;
            st->restore_y = obj->pos.y + 0x200;
        }
        st->restore_z = obj->pos.z;
        st->script_index = st->random_bits & 1;
        obj->f0B++;
        /* fallthrough */
    case 1:
        /* The record goes through st, not sub_words: with sub_words cc1 reuses the incoming a1 and drops the move into a1. */
        if (st->script_index == 0) {
            St17_run_part_velocity_script_0(obj, (s32 *)st);
        } else {
            St17_run_part_velocity_script_1(obj, (s32 *)st);
        }
        break;
    case 2:
        step = st->step_ticks;
        if (step < 0x50) {
            switch (step) {
            case 0x0:
                if (obj->pos.x < 0) {
                    st->accel_x = 1;
                    st->accel_y = 0;
                    st->restore_x = 0x300;
                    st->restore_y = obj->pos.y - 0x200;
                } else {
                    st->accel_x = -1;
                    st->accel_y = 0;
                    st->restore_x = -0x300;
                    st->restore_y = obj->pos.y + 0x200;
                }
                st->restore_z = obj->pos.z;
                break;
            case 0x8:
                st->flags |= 8;
                break;
            case 0x20:
                st->accel_x = 0;
                if (obj->pos.x < 0) {
                    st->accel_y = -1;
                } else {
                    st->accel_y = 1;
                }
                break;
            case 0x30:
                if (obj->pos.x >= 0) {
                    st->accel_x = -1;
                } else {
                    st->accel_x = 1;
                }
                st->accel_y = 0;
                break;
            case 0x40:
                if (obj->pos.x < 0) {
                    st->accel_y = -1;
                } else {
                    st->accel_y = 1;
                }
                break;
            case 0x48:
                st->flags &= 0xFFF7;
                break;
            }
            st->step_ticks++;
        } else {
            st->accel_x = 0;
            st->accel_y = 0;
            st->accel_z = 0;
            st->step_ticks = 0;
            st->flags |= 0x40;
            obj->f0B = 0;
        }
        break;
    }
    obj->vel_x += st->accel_x;
    obj->vel_y += st->accel_y;
    obj->vel_z += st->accel_z;
    obj->pos.x += obj->vel_x;
    obj->pos.y += obj->vel_y;
    obj->pos.z += obj->vel_z;
    if (st->flags & 0x40) {
        obj->pos.x = st->restore_x;
        obj->pos.y = st->restore_y;
        obj->pos.z = st->restore_z;
        st->flags &= 0xFFBF;
    }
    obj->f1C = (u32)(s32)obj->pos.x << 0x10;
    obj->f20 = (u32)(s32)obj->pos.y << 0x10;
    obj->f24 = (u32)(s32)obj->pos.z << 0x10;
    if ((u32)obj->f80 <= 0x8FFFFU) {
        if (!(st->flags & 0x80)) {
            st->flags |= 0x80;
            Sound_queue_command_at(0x150, &obj->pos);
        }
    }
    if ((u32)obj->f80 > 0x240000U) {
        st->flags &= 0xFF7F;
    }
}

/* Damage handler of a stage object: the hit word at +0x28 of the block arg1 holds the damage in its low 24 bits and the kind
 * of hit in its top bits (0x18000000: struck by the player's attack). The damage comes off the hit points f6E (the old value
 * goes to fB2); at zero or below the block's flags get the bits 0x11; plays the sound 0xA0 and flashes (f15E = 0x7FFF); other
 * hits play 0xA3. Bit 4 of the block's flag halfword at +4 is set when there was damage and cleared when there was none. */
void St17_apply_hit_damage_and_flash(StgRec *obj, u8 *blk) {
    u32 hit_word;
    u32 damage;
    u16 hp; /* a u16 local: as a u32 or an s32, 1 differing line (formlint) */
    u32 flags;

    hit_word = *(u32 *)(blk + 0x28); /* PS1-layout */
    damage = hit_word & 0x00FFFFFF; /* the low 24 bits: the damage */
    if (damage != 0) {
        if (hit_word & 0x18000000) {
            obj->fB2 = obj->f6E; /* f6E is read twice: cached in a local it gives 5 differing lines (formlint) */
            hp = obj->f6E - damage;
            obj->f6E = hp;
            if ((s16)hp <= 0) {
                *(u16 *)(blk + 4) = (*(u16 *)(blk + 4) & 0xFFF5) | 0x11; /* PS1-layout */
            }
            Sound_queue_command_at(0xA0, &obj->pos);
            obj->f15E = 0x7FFF;
        } else {
            Sound_queue_command_at(0xA3, &obj->pos);
        }
        flags = *(u16 *)(blk + 4) | 4; /* PS1-layout */
    } else {
        flags = *(u16 *)(blk + 4) & 0xFFFB; /* PS1-layout */
    }
    *(u16 *)(blk + 4) = flags; /* PS1-layout */
}

void St17_queue_textured_quad_at_point(s16 *pos);

/* Rotates the offset (0x600, 0, 0) by the f56 of src (Offset_rotate_y) and rounds it with
 * Math_round_fixed_to_s16 into pos[]. Then twice, with the final Offset_rotate_y argument 0x440 and then
 * -0x440 (and 0xC80, 0xD00 before it), allocates a record with Pool_take_class60_actor(); when it is
 * non-NULL it gets f00 = 3, f02 = 1, f04 = 0, f0F = 0x34, the rotated offset copied to the four words at
 * +0x1C, src's f1C, f20 and f24 added to its f1C, f20 and f24, Math_round_fixed_to_s16 from those words into
 * its pos, f44 = (u16)pos[0] << 8, f46 = 0, f48 = (u16)pos[2] << 8, f4A, f50, f4E and f4C = 0, and
 * St17_queue_textured_quad_at_point(&pos). When either allocation succeeded, calls Sound_queue_command_at(0xD0, &o->pos) with o
 * the second allocation, which is NULL when that one failed. */
void St17_spawn_air_battle_part_effect_pair(void *src, void *sub) {
    s32 fix[4];
    s16 pos[4]; /* the rounded position (Math_round_fixed_to_s16 writes x, y, z); read back as halfwords */
    VECTOR off;
    s32 made;
    StgRec *o;

    made = 0;
    Offset_rotate_y(fix, ((StgRec *)src)->f56, 0x600, 0, 0);
    Math_round_fixed_to_s16(fix, pos);
    o = (StgRec *)Pool_take_class60_actor();
    if (o != NULL) {
        o->f00 = 3;
        o->f02 = 1;
        o->f04 = 0;
        o->f0F = 0x34;
        Offset_rotate_y((s32 *)&off, ((StgRec *)src)->f56, 0xC80, 0xD00, 0x440);
        *(VECTOR *)((u8 *)o + 0x1C) = off; /* PS1-layout: the four words at 0x1C, copied whole */
        o->f1C += ((StgRec *)src)->f1C;
        o->f20 += ((StgRec *)src)->f20;
        o->f24 += ((StgRec *)src)->f24;
        Math_round_fixed_to_s16(((StgMotionArr *)o)->fix.values, ((StgMotionArr *)o)->pos.values); /* PS1-layout */
        made = 1;
        o->vel_x = (u32)(u16)pos[0] << 8;
        o->vel_y = 0;
        o->vel_z = (u32)(u16)pos[2] << 8;
        o->f4A = 0;
        o->f50 = 0; /* rotation zeroed z, y, x: this store order matches; x/y/z moves four lines */
        o->accel_y = 0;
        o->accel_x = 0;
        St17_queue_textured_quad_at_point((s16 *)&o->pos);
    }
    /* the second spawn repeats the first with the opposite offset (-0x440), written out as the original has it */
    o = (StgRec *)Pool_take_class60_actor();
    if (o != NULL) {
        o->f00 = 3;
        o->f02 = 1;
        o->f04 = 0;
        o->f0F = 0x34;
        Offset_rotate_y((s32 *)&off, ((StgRec *)src)->f56, 0xC80, 0xD00, -0x440);
        *(VECTOR *)((u8 *)o + 0x1C) = off; /* PS1-layout: the four words at 0x1C, copied whole */
        o->f1C += ((StgRec *)src)->f1C;
        o->f20 += ((StgRec *)src)->f20;
        o->f24 += ((StgRec *)src)->f24;
        Math_round_fixed_to_s16(((StgMotionArr *)o)->fix.values, ((StgMotionArr *)o)->pos.values); /* PS1-layout */
        made = 1;
        o->vel_x = (u32)(u16)pos[0] << 8;
        o->vel_y = 0;
        o->vel_z = (u32)(u16)pos[2] << 8;
        o->f4A = 0;
        o->f50 = 0; /* rotation zeroed z, y, x: this store order matches; x/y/z moves four lines */
        o->accel_y = 0;
        o->accel_x = 0;
        St17_queue_textured_quad_at_point((s16 *)&o->pos);
    }
    if (made != 0) {
        /* o is the second spawn (NULL if only the first succeeded): the original passes o + 0x14 unchecked, so a failed second
         * spawn reads the position from RAM 0x14 (PS1_LOW_IF_NULL; m7-sanplay1) */
        Sound_queue_command_at(0xD0, &PS1_LOW_IF_NULL(StgRec, o)->pos);
    }
}

u32 *Effect_take_sprite_primitive(void);

/* Gets a GPU packet from Effect_take_sprite_primitive() and fills it: word [2] = (u16)pos[0] | pos[1] << 16,
 * word [4] = pos[2], and words [1], [3], [5], [6], [7], [8] and [9] with constants. */
void St17_queue_textured_quad_at_point(s16 *pos) {
    u32 *packet;

    packet = Effect_take_sprite_primitive();
    packet[1] = 0x2C808080;
    packet[2] = (u32)(u16)pos[0] | ((u32)pos[1] << 0x10);
    packet[4] = (s32)pos[2];
    packet[7] = 0x5FC0;
    packet[9] = 0x5FDF;
    packet[6] = 0x40;
    packet[3] = 0x3D0840C0;
    packet[5] = 0xE40DF;
    packet[8] = 8;
}

/* One step of a timed motion on the record sub_words (st) for obj. While st fE is below 0x8A, selects
 * on fE: f12 = f14 = 0 and f16 = -4 (0); f16 = 0 (0x15); f16 = 4 and the mask 0x0008 set in st f4
 * (0x30); f12 = 4 when pos.x is below 0 else -4 (0x31); f12 = -4 when pos.x is above 0 else 4
 * (0x49); f12 = 0 (0x41 and 0x59); f16 = 0, the mask 0x0008 cleared in st f4 and f14 = 1 when pos.x
 * is below 0 else -1 (0x5A); f14 = 0 (0x6A); f16 = -4 (0x75); f14 = -1 when pos.x is below 0 else 1
 * (0x7A); then st fE++ and returns. Once st fE is 0x8A or more: zeroes f12, f14, f16 and fE, sets
 * the mask 0x0040 in st f4 and increments obj's f0B. */
void St17_run_part_velocity_script_0(StgRec *obj, s32 *sub_words) {
    if (((StgStepRec *)sub_words)->step_ticks < 0x8A) {
        switch (((StgStepRec *)sub_words)->step_ticks) {
        case 0x0:
            ((StgStepRec *)sub_words)->accel_x = 0;
            ((StgStepRec *)sub_words)->accel_y = 0;
            ((StgStepRec *)sub_words)->accel_z = -4;
            break;
        case 0x15:
            ((StgStepRec *)sub_words)->accel_z = 0;
            break;
        case 0x30:
            ((StgStepRec *)sub_words)->accel_z = 4;
            ((StgStepRec *)sub_words)->flags |= 8;
            break;
        case 0x5A:
            ((StgStepRec *)sub_words)->accel_z = 0;
            ((StgStepRec *)sub_words)->flags &= 0xFFF7;
            /* NEEDED (formlint plain variants): reread obj->pos.x x4 cached in a new local of the
             * field's own type: 25 differing lines.
             */
            ((StgStepRec *)sub_words)->accel_y = obj->pos.x < 0 ? 1 : -1;
            break;
        case 0x75:
            ((StgStepRec *)sub_words)->accel_z = -4;
            break;
        case 0x31:
            ((StgStepRec *)sub_words)->accel_x = obj->pos.x < 0 ? 4 : -4;
            break;
        case 0x49:
            ((StgStepRec *)sub_words)->accel_x = obj->pos.x > 0 ? -4 : 4;
            break;
        case 0x41:
        case 0x59:
            ((StgStepRec *)sub_words)->accel_x = 0;
            break;
        case 0x6A:
            ((StgStepRec *)sub_words)->accel_y = 0;
            break;
        case 0x7A:
            ((StgStepRec *)sub_words)->accel_y = obj->pos.x < 0 ? -1 : 1;
            break;
        }
        ((StgStepRec *)sub_words)->step_ticks++;
        return;
    }
    ((StgStepRec *)sub_words)->accel_x = 0;
    ((StgStepRec *)sub_words)->accel_y = 0;
    ((StgStepRec *)sub_words)->accel_z = 0;
    ((StgStepRec *)sub_words)->step_ticks = 0;
    ((StgStepRec *)sub_words)->flags |= 0x40;
    obj->f0B++;
}

/* One step of a timed motion on the record sub_words (st) for obj, like St17_run_part_velocity_script_0 with other
 * values. While st fE is below 0x8A, selects on fE: f12 = f14 = 0 and f16 = -3 (0); f16 = 0 (0x20);
 * f16 = 3 and the mask 0x0008 set in st f4 (0x25); f12 = 4 when pos.x is below 0 else -4 (0x31);
 * f12 = -4 when pos.x is above 0 else 4 (0x49); f12 = 0 (0x41 and 0x59); f14 = 1 when pos.x is
 * below 0 else -1 (0x5A); f16 = 0 and the mask 0x0008 cleared in st f4 (0x65); f14 = 0 and f16 = -3
 * (0x6A); f14 = -1 when pos.x is below 0 else 1 (0x7A); then st fE++ and returns. Once st fE is
 * 0x8A or more: zeroes f12, f14, f16 and fE, sets the mask 0x0040 in st f4 and increments obj's
 * f0B. */
void St17_run_part_velocity_script_1(StgRec *obj, s32 *sub_words) {
    if (((StgStepRec *)sub_words)->step_ticks < 0x8A) {
        switch (((StgStepRec *)sub_words)->step_ticks) {
        case 0x0:
            ((StgStepRec *)sub_words)->accel_x = 0;
            ((StgStepRec *)sub_words)->accel_y = 0;
            ((StgStepRec *)sub_words)->accel_z = -3;
            break;
        case 0x20:
            ((StgStepRec *)sub_words)->accel_z = 0;
            break;
        case 0x25:
            ((StgStepRec *)sub_words)->accel_z = 3;
            ((StgStepRec *)sub_words)->flags |= 8;
            break;
        case 0x65:
            ((StgStepRec *)sub_words)->accel_z = 0;
            ((StgStepRec *)sub_words)->flags &= 0xFFF7;
            break;
        case 0x6A:
            ((StgStepRec *)sub_words)->accel_y = 0;
            ((StgStepRec *)sub_words)->accel_z = -3;
            break;
        case 0x31:
            /* NEEDED (formlint plain variants): reread obj->pos.x x4 cached in a new local of the
             * field's own type: 37 differing lines, size 448 -> 440 B.
             */
            ((StgStepRec *)sub_words)->accel_x = obj->pos.x < 0 ? 4 : -4;
            break;
        case 0x49:
            ((StgStepRec *)sub_words)->accel_x = obj->pos.x > 0 ? -4 : 4;
            break;
        case 0x59:
        case 0x41:
            ((StgStepRec *)sub_words)->accel_x = 0;
            break;
        case 0x5A:
            ((StgStepRec *)sub_words)->accel_y = obj->pos.x < 0 ? 1 : -1;
            break;
        case 0x7A:
            ((StgStepRec *)sub_words)->accel_y = obj->pos.x < 0 ? -1 : 1;
            break;
        }
        ((StgStepRec *)sub_words)->step_ticks++;
        return;
    }
    ((StgStepRec *)sub_words)->accel_x = 0;
    ((StgStepRec *)sub_words)->accel_y = 0;
    ((StgStepRec *)sub_words)->accel_z = 0;
    ((StgStepRec *)sub_words)->step_ticks = 0;
    ((StgStepRec *)sub_words)->flags |= 0x40;
    obj->f0B++;
}

extern u32 St17_effect_parent_phases[];

/* Runs the parent state handler, then steps the model animation once f0C is set. */
void St17_step_type_1A_effect_parent(ObjHdr *header) {
    PS1_FN(StgFn, St17_effect_parent_phases[((StgRec *)header)->f09])((StgRec *)header);
    if (((StgRec *)header)->f0C != 0) {
        Actor_anim_tick_b(header);
    }
}

extern s32 D_800C4C58;
void Table_lookup_entry_stage(u8 *rec, u8 *key);
void Actor_anim_select_yaw_pose(u8 *rec, s32 anim_id, s32 entry_idx);
u8 *Pool_take_small_effect(void);

/* Sets up the parent model and creates three pairs of type 0x1A effects.
 * Increments f0C when the scene reaches step 0xF to enable the parent's animation. */
void St17_step_type_1A_effect_group_setup(StgRec *actor) {
    u8 pair; /* narrow counters: the original masks them with 0xFF (andi/sltiu); widening them changes 2 lines and shrinks the function from 304 to 300 bytes */
    u8 member;
    StgFx *effect;

    if (actor->state == 0) {
        actor->f0C = 0;
        actor->scale_xy = 0x02000200;
        STG_SET_SCALEZ_COLOUR(actor, 0x200, 0x4210);
        actor->f00 |= 2;
        Table_lookup_entry_stage((u8 *)actor, NULL);
        Actor_anim_select_yaw_pose((u8 *)actor, 0, 0);
        actor->state++;
        for (pair = 0; pair < 3; pair++) {
            for (member = 0; member < 2; member++) {
                effect = (StgFx *)Pool_take_small_effect();
                if (effect != NULL) {
                    effect->flag = 1;
                    effect->kind = 0x1A;
                    effect->f3 = 0;
                    effect->f0C = actor->f01; /* stored before f0D: the original loads f01, stores f0D, then f0C */
                    effect->f0D = pair + 1;
                }
            }
        }
    }
    if (D_800C4C58 == 0xF) {
        actor->f0C++;
    }
}

/* Saves the actor pose, applies depth braking against the scene step threshold and updates the animation. */
void St17_step_actor_depth_braking(ObjHdr *header) {
    StgRec *actor = (StgRec *)header;
    s32 step;

    ((StgMove *)actor)->pos2 = ((StgMove *)actor)->pos;
    ((StgMove *)actor)->fix2 = ((StgMove *)actor)->fix;
    ((StgMove *)actor)->rot2 = ((StgMove *)actor)->rot;
    actor->prev_anim_id = actor->anim_id;
    if (actor->f08 == 0) {
        actor->f00 |= 0x42;
        Table_lookup_entry_stage((u8 *)actor, 0);
        actor->scale_xy = 0x0C000C00;
        STG_SET_SCALEZ_COLOUR(actor, 0xC00, 0); /* the word store, then f15E on top: both stay for the match */
        actor->f15E = 0x4210;
        actor->f78 = 0;
        actor->anim_id = 0;
        actor->prev_anim_id = 0xFF;
        actor->vel_z = 0;
        actor->f09 = 0;
        actor->f08++;
    }
    step = actor->f0C;
    if (step < 5) {
        if (actor->pos.z > step * 0x3B0 + 0x1E00) {
            actor->vel_z = -((5 - step) * 4);
        } else if (actor->vel_z < 0) {
            actor->vel_z += 8;
            if (actor->vel_z > 0) {
                actor->vel_z = 0;
            }
        }
    }
    actor->pos.z += actor->vel_z;
    ((StgMove *)actor)->fix.z = (u32)actor->pos.z << 0x10;
    if ((u8)actor->anim_id != actor->prev_anim_id) {
        Actor_anim_select_yaw_pose((u8 *)actor, (u8)actor->anim_id, 0);
        return;
    }
    Actor_anim_tick_b(actor);
}

/* Decrements f0D of obj; when it reaches 0, or when f08 of the record whose address is in f2C is
 * 2, f0D = 0 and f08++. Then the word at +0x18 = f0D + (f0D << 8) + (f0D << 16) + a constant, the
 * halfword at +0x24 += (s8)f0F and the halfword at +0x1E += f28. */
void Stg_particle_fade_step(StgRec *obj) {
    StgRec *parent = PS1_P(StgRec, obj->f2C);
    s32 c;

    obj->f0D--;
    if (obj->f0D == 0 || parent->f08 == 2) {
        obj->f0D = 0;
        obj->f08++;
    }
    c = obj->f0D;
    ((StgFx *)obj)->f18 = c + ((u32)c << 8) + ((u32)c << 16) + 0x2E000000;
    /* NEEDED (formlint plain variants): cast (s8) removed: 5 differing lines, size 140 -> 132 B.
     */
    *(u16 *)((u8 *)obj + 0x24) += (s8)obj->f0F; /* PS1-layout: fields of the enclosing record */
    *(u16 *)((u8 *)obj + 0x1E) += obj->f28; /* PS1-layout: fields of the enclosing record */
}

/* Sets the mask 0x02 in f00, increments f08 and calls Stg_particle_fade_step(obj). */
void Stg_particle_start(StgRec *obj) {
    obj->f00 |= 2;
    obj->f08++;
    Stg_particle_fade_step(obj);
}

/* Hands the record `rec` back to the 0x48-byte record pool at Pool_class80_records: one call of Pool_release_small_effect, which marks its slot for deferred release (a pending bit, masked by the in-use word) and clears its first byte; Pool_flush_pending_frees frees the slot later. */
void St17_defer_record_48_free_532C(StgRec *rec) {
    Pool_release_small_effect((u8 *)rec);
}

extern u32 St17_particle_states[];

/* Calls the handler St17_particle_states[f08] with obj. */
void St17_dispatch_particle(StgRec *obj) {
    PS1_FN(StgFn, St17_particle_states[obj->f08])(obj);
}

/* Increments f0B; when it becomes 8, takes a record p from Pool_take_small_effect() and, when non-NULL: p[0]
 * = 1, p[3] = 1, p[6] = f06, p[0xC] = 0, p[0xD] = (rand() & 7) * 2 + 0x40, halfword +0x1C = obj's
 * halfword +0x1C + (rand() & 0xF), halfword +0x1E copied from obj, halfword +0x20 = obj's
 * halfword +0x20 + (rand() & 0xF), word +0x14 = a constant, p[0x22] = (rand() & 3) * 0x20 + 0x20,
 * p[0x23] = 0, halfword +0x24 = (s8)f0E, p[0xF] = f0F, word +0x28 = f28, word +0x2C = the address
 * of obj. It then calls St17_dispatch_particle(p) as many times as the halfword at obj + 0x26 says (signed
 * compare), zeroes that halfword and sets f0B = rand() & 3. */
void Stg_particle_emitter_step(StgRec *obj) {
    u8 *p;
    s32 i;
    s32 r;

    if (++obj->f0B == 8) {
        p = Pool_take_small_effect();
        if (p != NULL) {
            p[0] = 1;
            p[3] = 1;
            /* PS1-layout: views of the enclosing records at byte offsets 6 and 0xF */
            p[6] = obj->f06;
            p[0xC] = 0;
            p[0xD] = (rand() & 7) * 2 + 0x40;
            *(u16 *)(p + 0x1C) = ((StgRecPosHalves *)obj)->f1C_lo + (rand() & 0xF); /* PS1-layout: fields of the enclosing record */
            *(u16 *)(p + 0x1E) = *(u16 *)((u8 *)obj + 0x1E); /* PS1-layout: fields of the enclosing record */
            r = rand() & 0xF;
            *(u16 *)(p + 0x20) = ((StgRecPosHalves *)obj)->f20_lo + r; /* PS1-layout: fields of the enclosing record */
            *(u32 *)(p + 0x14) = 0x3D48004E;
            p[0x22] = (rand() & 3) * 0x20 + 0x20;
            p[0x23] = 0;
            /* NEEDED (formlint plain variants): cast (s8) removed: 2 differing lines, size 328 ->
             * 320 B.
             */
            *(u16 *)(p + 0x24) = (s8)obj->f0E; /* PS1-layout: fields of the enclosing record */
            /* PS1-layout: views of the enclosing records at 0xF */
            p[0xF] = obj->f0F;
            *(u32 *)(p + 0x28) = obj->f28; /* PS1-layout: fields of the enclosing record */
            ((StgFx *)p)->f2C = PS1_A(obj);
            for (i = 0; i < ((StgFx *)obj)->f26; i++) {
                St17_dispatch_particle((StgRec *)p);
            }
            ((StgFx *)obj)->f26 = 0;
            obj->f0B = rand() & 3;
        }
    }
}

/* An object-loop handler (St17_effect_kind_handlers[0], slot 0x64): main calls it through ObjCall; the slot is viewed as a StgRec. */
void Stg_particle_emitter_run(ObjHdr *h) {
    if (((StgRec *)h)->f03 == 1) {
        St17_dispatch_particle((StgRec *)h);
        return;
    }
    if (((StgRec *)h)->f08 != 2) {
        Stg_particle_emitter_step((StgRec *)h);
        return;
    }
    Pool_release_small_effect((u8 *)h);
}

/* Takes a record p from Pool_take_small_effect(); when non-NULL: p[0] = 1, p[2] = 0, p[3] = 0, p[0xC] = 0,
 * p[0xE] = a, p[0xF] = b, halfwords +0x1C, +0x1E and +0x20 = pos[0], pos[1] and pos[2], halfword
 * +0x26 = n, the mask 0x20 of p[6] set when flag is nonzero, else cleared, word +0x28 = w, then
 * Stg_particle_emitter_step(p) is called n times. Returns p (NULL when no record was available). */
u8 *Stg_particle_emitter_spawn_warmed(u16 *pos, u8 a, u8 b, s16 n, u32 w, u8 flag) {
    u8 *p = Pool_take_small_effect();
    s32 i;

    if (p != NULL) {
        p[0] = 1;
        p[2] = 0;
        p[3] = 0;
        p[0xC] = 0;
        p[0xE] = a;
        p[0xF] = b;
        *(u16 *)(p + 0x1C) = pos[0]; /* PS1-layout */
        *(u16 *)(p + 0x1E) = pos[1];
        *(u16 *)(p + 0x20) = pos[2];
        *(u16 *)(p + 0x26) = n;
        if (flag != 0) {
            p[6] |= 0x20;
        } else {
            p[6] &= 0xDF;
        }
        *(u32 *)(p + 0x28) = w;
        for (i = 0; i < n; i++) {
            Stg_particle_emitter_step((StgRec *)p);
        }
    }
    return p;
}

/* A 0x18-byte entry of the table at St17_interpolated_spark_keys: start values and per-step deltas of a spark (position, a depth, a fade, a colour offset). */
typedef struct {
    s16 pos0[3];    /* 0x00 */
    s16 dep0;       /* 0x06 */
    s16 posd[3];    /* 0x08 */
    s16 depd;       /* 0x0E */
    u16 fade0;      /* 0x10 */
    s16 faded;      /* 0x12 */
    u8 texture_index;         /* 0x14 */
    u8 pad15[3];    /* 0x15 */
} StgSpark18;
PS1_LAYOUT(StgSpark18, 0x18);

extern StgSpark18 St17_interpolated_spark_keys[32];

/* Draws up to 32 sparks with timed positions and fade from St17_interpolated_spark_keys.
 * Submits a textured quad packet while the fade is below 0x80. */
void St17_draw_interpolated_sparks(ObjHdr *header) {
    StgRec *actor = (StgRec *)header;
    s16 coordinates[4]; /* kept on the stack as an array: separate s16 locals go to registers and miss the match */
    s32 index;
    u32 fade;
    u32 texture_start;
    u32 texture_end;
    u32 *packet;
    StgSpark18 *key;

    switch (actor->f08) {
    case 0:
        actor->f28 = 0;
        actor->f08++;
        /* fallthrough */
    case 1:
        actor->f28++;
        for (index = 0; index < 0x20; index++) {
            key = &St17_interpolated_spark_keys[index];
            /* NEEDED (formlint plain variants): reread obj->f28 x5 cached in a new local of the
             * field's own type: 17 differing lines, size 504 -> 488 B.
             */
            coordinates[0] = (u32)(key->pos0[0] + key->posd[0] * actor->f28) >> 4;
            coordinates[1] = ((u32)(key->pos0[1] + key->posd[1] * actor->f28) >> 4) - 0x1B1C;
            coordinates[2] = (u32)(key->pos0[2] + key->posd[2] * actor->f28) >> 4;
            coordinates[3] = (u32)(key->dep0 + key->depd * actor->f28) >> 4;
            fade = (u32)(key->fade0 + key->faded * actor->f28) >> 4;
            if (fade < 0x80) {
                PC_HOOK(key_part, index);
                packet = Effect_take_sprite_primitive();
                /* PS1-layout: prim is the GPU packet returned by Effect_take_sprite_primitive; the stores below write its words at
                   +0x04, +0x08, +0x0C, +0x10, +0x14, +0x18, +0x1C, +0x20 and +0x24 */
                packet[1] = 0x2E808080 - fade * 0x10101;
                packet[2] = (u16)coordinates[0] | ((u32)coordinates[1] << 0x10);
                packet[4] = coordinates[2];
                texture_start = (((u32)key->texture_index << 5) + 0x20) & 0xFF;
                packet[8] = 0; /* stored after the colour byte is formed: the order of the original */
                texture_end = texture_start + 0x1F;
                packet[3] = texture_start | 0x3D480000;
                packet[5] = texture_end | 0x4E0000;
                packet[7] = texture_start | 0x1F00;
                packet[9] = texture_end | 0x1F00;
                packet[6] = coordinates[3];
            }
        }
        break;
    }
}

/* A 0x24-byte entry of the table at St17_keyed_transforms: start position, scale, angles, per-step deltas (s16) and a byte for the record's f03. */
typedef struct {
    s16 pos0[3];    /* 0x00 */
    s16 scl0;       /* 0x06 */
    s16 posd[3];    /* 0x08 */
    s16 scld;       /* 0x0E */
    u16 rot0[3];    /* 0x10 */
    u16 pad16;      /* 0x16 */
    s16 rotd[3];    /* 0x18 */
    u16 pad1E;      /* 0x1E */
    u8 entry_id;         /* 0x20 */
    u8 pad21[3];    /* 0x21 */
} StgKey24;
PS1_LAYOUT(StgKey24, 0x24);

extern StgKey24 St17_keyed_transforms[];

/* Transform record used by the keyed slot at 0x8011AB30. */
typedef struct {
    u8 flags;
    u8 pad01[2];
    u8 entry_id;
    u8 pad04[4];
    u8 state;
    u8 pad09[3];
    s8 key_index;
    u8 f0D;
    u8 tick_lo;
    u8 tick_hi;
    u8 pad10[8];
    MATRIX matrix;
    StgPos f38;
    u32 f40;
} St17KeyedActor;
PS1_LAYOUT(St17KeyedActor, 0x44);
STATIC_ASSERT(STG_OFF(St17KeyedActor, matrix) == 0x18, st17_keyed_actor_matrix_off);
STATIC_ASSERT(STG_OFF(St17KeyedActor, f40) == 0x40, st17_keyed_actor_f40_off);

/* Registers the keyed model, then updates its position, rotation and
 * uniform scale from the selected table entry and elapsed ticks. */
void St17_step_keyed_transform(ObjHdr *header) {
    St17KeyedActor *actor = (St17KeyedActor *)header;
    SVECTOR rotation;
    VECTOR scale;
    StgKey24 *key;
    u16 tick;
    s16 uniform_scale; /* signed halfword scale: widening it to s32 changes seven lines */

    key = &St17_keyed_transforms[actor->key_index];
    switch (actor->state) {
    case 0:
        actor->flags |= 6;
        actor->entry_id = key->entry_id;
        Table_lookup_entry_stage((u8 *)actor, &actor->entry_id);
        actor->f40 = 0x808080;
        STG_SET_BYTE_PAIR(actor->tick_lo, actor->tick_hi, 0, 0);
        actor->f0D = 0;
        actor->state++;
        /* fallthrough */
    case 1:
        tick = STG_GET_BYTE_PAIR_HALF(actor->tick_lo, actor->tick_hi) + 1;
        STG_SET_BYTE_PAIR_HALF(actor->tick_lo, actor->tick_hi, tick);
        actor->f38.x = (key->pos0[0] + key->posd[0] * tick) >> 4;
        actor->f38.y = ((key->pos0[1] + key->posd[1] * tick) >> 4) - 0x1B1C;
        actor->f38.z = (key->pos0[2] + key->posd[2] * tick) >> 4;
        rotation.vx = key->rot0[0] + ((u32)(key->rotd[0] * tick) << 7);
        rotation.vy = key->rot0[1] + ((u32)(key->rotd[1] * tick) << 7);
        rotation.vz = key->rot0[2] + ((u32)(key->rotd[2] * tick) << 7);
        RotMatrixYXZ(&rotation, &actor->matrix);
        uniform_scale = (key->scl0 + key->scld * tick) >> 4;
        if (uniform_scale < 0) {
            uniform_scale = 0;
        }
        scale.vx = uniform_scale;
        scale.vy = uniform_scale;
        scale.vz = uniform_scale;
        ScaleMatrix(&actor->matrix, &scale);
        return;
    }
}
