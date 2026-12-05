#include "common.h"
#include "ps1ptr.h"
#include "ovl/stgrec.h"
#include "objhdr.h"
#include "memmap.h"
#include "psyq/libgpu.h"
#include "stgmove.h"
#include "actoranim.h"
#include "psyq/libc.h"
#include "scene.h"
#include "plwork.h"
#include "psyq/libgte.h"
#include "ovl/stganim.h"
#include "actorhelpers.h"
#include "stage_id.h"
void StgFx_idle_growing_fade_source(StgRec *);
void StgFx_child_step_growing_fade(StgRec *);
void StgFx_step_growing_fade(StgRec *);
void StgFx_step_radial_fall(StgRec *);
void St02_dispatch_particle(StgRec *);
void Stg_particle_emitter_step(StgRec *emitter);
void Stg_particle_fade_step(StgRec *);
void func_800322A8(u8 *arg0, s32 arg1, s32 arg2);
void func_80031988(u8 *arg0);
void func_80031824(u8 *arg0);
extern u8 St02_pool_20_handler_rows[];
extern u8 St02_pool_40_handler_rows[];
extern u8 St02_pool_60_handlers[];
extern u8 St02_effect_kind_handlers[];
extern u8 St02_pool_C0_handlers[];
extern u8 St02_pool_E0_handlers[];
void Stg_install_kind_handlers(void);
void func_8001DA8C(u32 arg0);
extern u8 D_800989FC;
void St02_set_scene_flag_600(void);
s32 Sce_flag_test(u32 arg0);
void Scene_start_transition(s32 arg0);
extern u8 St02_scene_flag_transition_rows[];
void St02_start_transition_by_scene_flag(void);
extern s16 D_800C3560;
extern s16 D_800C3562;
extern s16 D_800C3564;
extern s16 D_800C356A;
extern s8 D_800C356C;
extern s8 D_800C356D;
extern u8 D_800C3570;
extern u8 D_800C3571;
void St02_request_stage_2_entry(s8 arg0);
extern u32 St02_start_scene_effect;
extern s8 D_800BBB00;
extern s8 D_800BBAC8;
extern s8 D_800BBA90;
extern s8 St02_color_overlay_on;
extern s8 St02_color_overlay_r;
extern s8 St02_color_overlay_g;
extern s8 St02_color_overlay_b;
extern s8 St02_color_overlay_blend_mode;
void Stg_step_opening_actor_cues(StgHdlRec *h);
void func_8010068C(void);
void St02_idle_flight_cue_4(StgHdlRec *arg0);
void St02_cue_place_link24_actor_mode_0(StgHdlRec *h);
void St02_idle_flight_cue_6(StgHdlRec *arg0);
void St02_place_flight_actor_and_step_modes(StgHdlRec *h);
void St02_cue_link24_mode_3_and_link28_mode_0(StgHdlRec *h);
void St02_cue_link28_actor_modes_3_and_4(StgHdlRec *h);
void St02_cue_link24_actor_mode_4(StgRec *arg0);
extern s16 D_800BBAB0;
void St02_step_flight_actor_modes_5_and_3(StgHdlRec *h);
void St02_flight_scene_3_9_set_backdrop_x_step(StgHdlRec *h);
void St02_cue_link28_actor_mode_5(StgHdlRec *h);
void St02_flight_scene_8_face_link24_actor_mode_6(StgHdlRec *h);
extern s8 D_800BBB38;
extern s8 D_800BBC18;
void St02_flight_scene_9_set_layer_flags(StgHdlRec *h);
StgFx *Stg_fx7_spawn(u32, s32, s32, s32, u8);
void St02_flight_scene_A_set_actor_and_layer_flags(StgHdlRec *h);
void St02_idle_flight_cue_20(StgHdlRec *arg0);
extern s16 D_800BBC02;
void St02_step_flight_actor_effect_cue(StgHdlRec *h);
extern u16 D_800BBC00;
void St02_step_flight_accelerated_effect_ramp(StgHdlRec *h);
void St02_flight_scene_C_2_spawn_fx7(StgHdlRec *h);
void func_8002EE90(s32 a, s32 b);
u8 * Stg_particle_emitter_spawn_warmed(u16 *pos, u8 initial_size, u8 size_step, s16 warmup_ticks, u32 vertical_step, u8 draw_flag);
void Stg_scene_enable_actor_with_fill(StgHdlRec *h);
void St02_flight_scene_E_1_place_actor_mode_7(StgHdlRec *h);
extern s8 D_800BBC50;
extern s8 D_800BBC88;
void func_80101588(StgHdlRec *h);
extern s8 St02_start_scene_camera_offset_mode;
void St02_cue_entry_1_linked_actors(StgHdlRec *h);
void St02_flight_scene_13_1_two_actors_mode_9(StgHdlRec *h);
void Stg_scene_start_actor_with_fill(StgHdlRec *h);
void Stg_run_row_handler(StgHdlRec *arg0);
void func_8002F9C4(u8 *arg0, u8 *arg1);
typedef void RegisterFn3(u8 *, u8 *, s32); /* func_8002F9C4 as St02_init_flight_motion_object calls it, with a third argument */
void St02_init_scaled_object_anim_0(StgRec *arg0);
void func_80030150(s32 *, s16 *);
void Actor_pose_build_yxz(u8 *record); /* include/poseangles.h */
void St02_update_actor_pos_and_pose(StgRec *arg0);
void St02_init_drift_actor_angles(StgRec *r);
void St02_idle_drift_actor_2(StgRec *arg0);
extern u32 St02_drifting_actor_state_handlers[];
void St02_scene_step_drifting_actor(StgRec *arg0);
void St02_scene_advance_actor_state(StgRec *arg0);
void St02_idle_sliding_actor_2(StgRec *arg0);
extern u32 St02_scene_actor_round_pos_state_handlers[];
void Stg_scene_actor_run_states_round_pos(StgRec *arg0);
void St02_init_turning_actor(StgRec *arg0);
void St02_scene_step_actor_turn(StgRec *arg0);
void St02_idle_turning_actor_2(StgRec *arg0);
extern u32 St02_turning_actor_state_handlers[];
void St02_scene_step_turning_actor(StgRec *arg0);
void St02_init_spin_actor_angles(StgRec *arg0);
void St02_scene_arm_spin_countdown(StgRec *arg0);
void St02_scene_step_actor_spin(StgRec *arg0);
void St02_idle_spin_actor_3(StgRec *);
void St02_init_actor_half_turn_y(StgRec *arg0);
void St02_spawn_kind_0D_at_offset(StgRec *rec, s32 offset_x, s32 offset_y, s32 offset_z);
void St02_scene_step_actor_pre_departure(StgRec *arg0);
void Stg_scene_step_actor_departure(StgRec *arg0);
void St02_idle_departing_actor_3(StgRec *arg0);
extern u32 St02_ascending_actor_state_handlers[];
void Stg_scene_step_ascending_actor(StgRec *arg0);
s32 rsin(s32);
void St02_scene_step_actor_bob(StgRec *arg0);
extern u32 St02_mode_and_pose_actor_mode_handlers[];
void St02_scene_step_actor_by_mode_and_pose(StgRec *arg0);
void St02_scene_reload_entry_on_key_change(StgRec *arg0);
void St02_defer_record_3C0_free_2970(StgRec *h);
extern u32 St02_animated_actor_frame_handlers[];
void Stg_animated_actor_frame_update(ObjHdr *h);
void St02_scene_start_animation_10_clear_count(StgRec *arg0);
void St02_scene_move_y_count_frame_1B(StgRec *arg0);
void St02_scene_wait_animation_frame_07(StgRec *arg0);
void St02_scene_move_y_until_frame_11(StgRec *r);
void St02_idle_animation_10_4(StgRec *arg0);
extern u32 St02_scene_anim_10_11_state_handlers[];
void Stg_dispatch_state(StgRec *arg0);
void Stg_start_animation_12(StgRec *arg0);
void Stg_start_animation_13(StgRec *arg0);
void Stg_start_animation_14(StgRec *arg0);
void Stg_scene_start_animation_15(StgRec *arg0);
void Stg_scene_start_animation_16(StgRec *arg0);
void Stg_start_animation_17(StgRec *arg0);
void Stg_start_animation_18(StgRec *arg0);
void Stg_start_animation_19(StgRec *arg0);
void St02_scene_start_animation_1A_clear_timer(StgRec *arg0);
void St02_scene_wait_animation_frame_10(StgRec *arg0);
void St02_scene_move_z_until_frame_18(StgRec *arg0);
void St02_idle_animation_1A_3(StgRec *arg0);
extern u32 St02_scene_anim_1A_state_handlers[];
void Stg_dispatch_state_b(StgRec *arg0);
extern u32 St02_sequence_ab_actor_mode_handlers[];
void Stg_actor_run_step_and_animate(StgRec *arg0);
void Stg_step_sequence_triggers_ab(StgRec *a);
void St02_scene_update_actor_b(ObjHdr *h);
void St02_step_sequence_actor_ab(ObjHdr *h);
void Stg_start_animation_1(StgRec *arg0);
void St02_scene_start_animation_07_set_timer_5A(StgRec *arg0);
void St02_scene_wait_animation_frame_1C(StgRec *arg0);
void St02_advance_linked_phase_on_timer(StgRec *arg0);
void func_8010388C(StgRec *);
void Stg_start_animation_7(StgRec *arg0);
void St02_scene_start_animation_02_at_frame_00(StgRec *arg0);
void St02_scene_start_animation_04_at_frame_22(StgRec *arg0);
void St02_idle_animation_02_04_2(StgRec *arg0);
extern u32 St02_scene_anim_02_04_state_handlers[];
void Stg_dispatch_state_c(StgRec *arg0);
void St02_scene_start_animation_03_at_frame_00(StgRec *arg0);
void St02_idle_animation_03_01_2(StgRec *arg0);
extern u32 St02_scene_anim_03_01_state_handlers[];
void Stg_dispatch_state_d(StgRec *arg0);
void Stg_start_animation_5(StgRec *arg0);
void Stg_start_animation_6(StgRec *arg0);
void Stg_start_animation_7_b(StgRec *arg0);
void Stg_start_animation_8(StgRec *arg0);
void St02_scene_start_animation_09(StgRec *h);
void St02_scene_wait_animation_frame_12(StgRec *arg0);
void St02_scene_move_z_until_frame_17(StgRec *arg0);
void St02_idle_animation_09_3(StgRec *arg0);
extern u32 St02_scene_anim_09_state_handlers[];
void Stg_dispatch_state_e(StgRec *arg0);
extern u32 St02_animation_phase_mode_handlers[];
void St02_dispatch_animation_phase(StgRec *arg0);
void func_80032488(void *rec);
void Stg_step_sequence_triggers_cd(StgRec *a);
void Stg_init_sequence_actor_cd(StgRec *h);
void Stg_sync_linked_roll_to_anim(StgRec *);
void St02_step_sequence_actor_cd(ObjHdr *h);
extern u32 D_800C4C7C; /* the address of a stage-object record (PS1_P) */
extern s16 St02_linked_roll_anim_1_3_angles[];
extern s16 St02_linked_roll_anim_4_angles[];
extern s16 St02_linked_roll_anim_7_angles[];

/* Drives the linked actor roll from the source animation and frame.
 * The closing frames in two sequences also clear its enable byte. */
void Stg_sync_linked_roll_to_anim(StgRec *source) {
    StgRec *target = PS1_P(StgRec, D_800C4C7C);
    u32 frame;
    s16 *samples; /* shared by case 3 and case 7: taking case 3's address through it keeps case 7's index and table in the original registers (plain form differs by 6 listing lines) */
    s32 sample; /* a signed local: the load is lh, and a direct -table[i] store compiles to lhu */

    target->f0C = 1;
    /* NEEDED: caching the f98 address changes 58 lines (380 -> 340 B); each arm reads the source frame. */
    switch ((u8)source->anim_id) { /* NEEDED: cast (u8) removed (expression); 1 differing line (formlint). */
    case 0:
        return;
    case 1:
        sample = St02_linked_roll_anim_1_3_angles[*PS1_P(u8, source->f98)]; /* NEEDED: reread source->f98 x6 cached in a new local of the field's own type; 58 differing lines, size 380 -> 340 B (formlint). */
        target->rot_z = -sample;
        return;
    case 2: /* the same body as case 1, kept as its own arm: merging the labels changes 56 listing lines */
        sample = St02_linked_roll_anim_1_3_angles[*PS1_P(u8, source->f98)];
        target->rot_z = -sample;
        return;
    case 3: /* as case 1 and 2, through the shared samples pointer */
        samples = &St02_linked_roll_anim_1_3_angles[*PS1_P(u8, source->f98)];
        sample = *samples;
        target->rot_z = -sample;
        return;
    case 4:
        sample = St02_linked_roll_anim_4_angles[*PS1_P(u8, source->f98)];
        target->rot_z = -sample;
        return;
    case 5:
        target->rot_z = 0x13E;
        return;
    case 6:
        target->rot_z = -0x3F;
        return;
    case 7:
        frame = *PS1_P(u8, source->f98);
        samples = St02_linked_roll_anim_7_angles;
        if (frame < 0x1F) {
            sample = samples[frame];
            target->rot_z = -sample;
            return;
        }
        target->f0C = 0;
        target->rot_z -= 0x11C;
        return;
    case 8:
        target->rot_z = -0x13E;
        return;
    case 9:
        target->rot_z = -0x13E;
        if (*PS1_P(u8, source->f98) >= 0x12) {
            target->f0C = 0;
        }
        return;
    default:
        return;
    }
}

/* The first step of the flight-motion object (while f08 is 0, before the phases of St02_flight_motion_mode_handlers run): sets it up for drawing.
 * Registers the record (func_8002F9C4), sets f158 = 0x02000200 and the word at +0x15C = 0x42100200 and advances f08. */
void St02_init_flight_motion_object(StgRec *rec) {
    /* The original passes a third argument (a2 = 0) that func_8002F9C4 ignores. The PS1 build keeps that call for the match (through a three-parameter type);
     * the PC build makes the compatible two-argument call through the hook. */
#ifdef VERSION_PC
    PC_HOOK(stage_entry_register, rec);
#else
    PS1_FN(RegisterFn3, PS1_FN_ADDR(func_8002F9C4))((u8 *)rec, NULL, 0);
#endif
    rec->scale_xy = 0x02000200;
    STG_SET_SCALEZ_COLOUR(rec, 0x200, 0x4210);
    rec->f08 += 1;
}

void func_800322A8(u8 *arg0, s32 arg1, s32 arg2);
void func_80030150(s32 *fix, s16 *pos);

/* St02_flight_motion_mode_handlers[0]. Start motion sequence 1 and switch to phase 1 after 30 ticks.
 * Update the halfword position from the fixed-point coordinates. */
void Stg_step_flight_motion_sequence_1(StgRec *rec) {
    if (rec->state == 0) {
        func_800322A8((u8 *)rec, 1, 0);
        rec->f0C = 0;
        rec->state++;
    } else {
        rec->f0C++;
        if (rec->f0C == 0x1E) {
            rec->f09 = 1;
            rec->state = 0;
        }
        func_80032488(rec);
    }
    func_80030150(((StgMotionArr *)rec)->fix.values, ((StgMotionArr *)rec)->pos.values); /* PS1-layout: three words from 0x1C */
}

/* St02_flight_motion_mode_handlers[1]. Start motion sequence 2 and return to phase 0 at frame 0x47.
 * Update the halfword position from the fixed-point coordinates. */
void Stg_step_flight_motion_sequence_2(StgRec *rec) {
    if (rec->state == 0) {
        func_800322A8((u8 *)rec, 2, 0);
        rec->state++;
    } else {
        func_80032488(rec);
        if (*PS1_P(u8, rec->f98) == 0x47) {
            rec->f09 = 0;
            rec->state = 0;
        }
    }
    func_80030150(((StgMotionArr *)rec)->fix.values, ((StgMotionArr *)rec)->pos.values); /* PS1-layout: three words from 0x1C */
}

/* St02_flight_motion_mode_handlers[2]. Convert the fixed-point position and start motion sequence 3
 * on entry. Advance the sequence on subsequent ticks. */
void Stg_step_flight_motion_sequence_3(StgRec *rec) {
    func_80030150(((StgMotionArr *)rec)->fix.values, ((StgMotionArr *)rec)->pos.values); /* PS1-layout: three words from +0x1C, three halfwords at +0x14 */
    if (rec->state == 0) {
        func_800322A8((u8 *)rec, 3, 0);
        rec->f0C = 0;
        rec->state += 1;
        return;
    }
    func_80032488(rec);
}

extern u32 St02_flight_motion_mode_handlers[];

/* Dispatches the motion phase in f09 through St02_flight_motion_mode_handlers for St02_scene_update_actor_c.
 * The table owner is not identified, so the function keeps its address name. */
void Stg_dispatch_flight_motion_phase(StgRec *obj) {
    PS1_FN(StgFn, St02_flight_motion_mode_handlers[obj->f09])(obj);
}

void St02_init_flight_motion_object(StgRec *arg0);
/* The flight-motion object's update (called by St02_step_flight_motion_object_subtype_0): the first frame (f08 0)
 * runs the init St02_init_flight_motion_object, later frames the f09 phase through Stg_dispatch_flight_motion_phase. Same family as
 * St02_scene_update_actor_a and _b. */
void St02_scene_update_actor_c(ObjHdr *h) {
    if (((StgRec *)h)->f08 == 0) {
        St02_init_flight_motion_object((StgRec *)h);
        return;
    }
    Stg_dispatch_flight_motion_phase((StgRec *)h);
}

void St02_scene_update_actor_c(ObjHdr *h);

/* The flight-motion object's f03 gate: runs its update St02_scene_update_actor_c only for subtype f03 == 0. */
void St02_step_flight_motion_object_subtype_0(ObjHdr *h) {
    StgRec *rec = (StgRec *)h;
    if (rec->f03 == 0) {
        St02_scene_update_actor_c(h);
    }
}

/* Steps a child from Stg_particle_emitter_step: fades its grey intensity, changes size and y,
 * and ends it when the countdown expires or the parent enters state 2. The effect identity is unknown. */
void Stg_particle_fade_step(StgRec *rec) {
    StgRec *parent = PS1_P(StgRec, rec->f2C);
    s32 intensity;

    rec->f0D--;
    if (rec->f0D == 0 || parent->f08 == 2) {
        rec->f0D = 0;
        rec->f08++;
    }
    intensity = rec->f0D;
    *(s32 *)((u8 *)rec + 0x18) = intensity + ((u32)intensity << 8) + ((u32)intensity << 16) + 0x2E000000; /* PS1-layout */
    /* (s8) kept: without it 5 differing lines (140 -> 132 B) (formlint) */
    *(u16 *)((u8 *)rec + 0x24) += (s8)rec->f0F; /* PS1-layout: child size halfword */ /* NEEDED: cast (s8) removed; 5 differing lines, size 140 -> 132 B (formlint). */
    *(u16 *)((u8 *)rec + 0x1E) += rec->f28; /* PS1-layout: child y halfword */
}

/* Begins a child from Stg_particle_emitter_step by setting mask 0x02 and advancing f08,
 * then runs its fade step. The effect identity is unknown. */
void Stg_particle_start(StgRec *rec) {
    rec->f00 |= 2;
    rec->f08++;
    Stg_particle_fade_step(rec);
}

/* Hands the record `rec` back to the 0x48-byte record pool at Pool_class80_records: one call of func_80031988, which marks its slot for deferred release (a pending bit, masked by the in-use word) and clears its first byte; Pool_flush_pending_frees frees the slot later. */
void St02_defer_record_48_free_4244(StgRec *rec) {
    func_80031988((u8 *)rec);
}

extern u32 St02_particle_handlers[];

/* Runs the state handler of a stage record: calls the function that the table St02_particle_handlers holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void St02_dispatch_particle(StgRec *obj) {
    PS1_FN(StgFn, St02_particle_handlers[obj->f08])(obj);
}

/* Attempts child allocation when the incremented f0B counter equals 8; success resets it
 * to 0–3 (another attempt after 5–8 calls), while failure does not reset it. Copies emitter
 * parameters and randomized x/z offsets, then advances the child by the saved step count.
 * Called by Stg_particle_emitter_run and Stg_particle_emitter_spawn_warmed; the effect identity is unknown. */
void Stg_particle_emitter_step(StgRec *emitter) {
    u8 *child;
    s32 step;
    s32 spread_z;

    if (++emitter->f0B == 8) {
        child = func_80031618();
        if (child != NULL) {
            child[0] = 1; /* PS1-layout: effect record field */
            child[3] = 1; /* PS1-layout: effect record field */
            child[6] = emitter->f06; /* PS1-layout: effect record field */
            child[0xC] = 0; /* PS1-layout: effect record field */
            child[0xD] = (rand() & 7) * 2 + 0x40; /* PS1-layout: effect record field */
            *(u16 *)(child + 0x1C) = *(u16 *)((u8 *)emitter + 0x1C) + (rand() & 0xF); /* PS1-layout: effect record field */
            *(u16 *)(child + 0x1E) = *(u16 *)((u8 *)emitter + 0x1E); /* PS1-layout: effect record field */
            spread_z = rand() & 0xF;
            *(u16 *)(child + 0x20) = *(u16 *)((u8 *)emitter + 0x20) + spread_z; /* PS1-layout: effect record field */
            *(u32 *)(child + 0x14) = 0x3D48004E; /* PS1-layout: effect record field */
            child[0x22] = (rand() & 3) * 0x20 + 0x20; /* PS1-layout: effect record field */
            child[0x23] = 0; /* PS1-layout: effect record field */
            /* (s8) kept: without it 2 differing lines (328 -> 320 B) (formlint) */
            *(u16 *)(child + 0x24) = (s8)emitter->f0E; /* PS1-layout: effect record field */ /* NEEDED: cast (s8) removed; 2 differing lines, size 328 -> 320 B (formlint). */
            child[0xF] = emitter->f0F; /* PS1-layout: effect record field */
            *(u32 *)(child + 0x28) = emitter->f28; /* PS1-layout: effect record field */
            *(u32 *)(child + 0x2C) = PS1_A(emitter); /* PS1-layout: effect record field */
            for (step = 0; step < *(u16 *)((u8 *)emitter + 0x26); step++) { /* PS1-layout: effect record field */
                St02_dispatch_particle((StgRec *)child);
            }
            *(u16 *)((u8 *)emitter + 0x26) = 0; /* PS1-layout: effect record field */
            emitter->f0B = rand() & 3;
        }
    }
}

/* Object-loop slot 0x64: steps subtype-1 children, emits children for other live records,
 * or releases a state-2 emitter through func_80031988. The visible effect identity is unknown. */
void Stg_particle_emitter_run(ObjHdr *h) {
    if (((StgRec *)h)->f03 == 1) {
        St02_dispatch_particle((StgRec *)h);
        return;
    }
    if (((StgRec *)h)->f08 != 2) {
        Stg_particle_emitter_step((StgRec *)h);
        return;
    }
    func_80031988((u8 *)h);
}

u8 *func_80031618(void);
/* Allocates an emitter at pos, stores child initial size, growth and vertical step and mask 0x20,
 * then warms it up through Stg_particle_emitter_step. Returns NULL when full; scene-pair setup uses it, but effect identity is unknown. */
u8 *Stg_particle_emitter_spawn_warmed(u16 *pos, u8 initial_size, u8 size_step, s16 warmup_ticks, u32 vertical_step, u8 draw_flag) {
    u8 *emitter = func_80031618();
    s32 tick;

    if (emitter != NULL) {
        emitter[0] = 1; /* PS1-layout: effect record field */
        emitter[2] = 0; /* PS1-layout: effect record field */
        emitter[3] = 0; /* PS1-layout: effect record field */
        emitter[0xC] = 0; /* PS1-layout: effect record field */
        emitter[0xE] = initial_size; /* PS1-layout: effect record field */
        emitter[0xF] = size_step; /* PS1-layout: effect record field */
        *(u16 *)(emitter + 0x1C) = pos[0]; /* PS1-layout */
        *(u16 *)(emitter + 0x1E) = pos[1]; /* PS1-layout: effect record field */
        *(u16 *)(emitter + 0x20) = pos[2]; /* PS1-layout: effect record field */
        *(u16 *)(emitter + 0x26) = warmup_ticks; /* PS1-layout: effect record field */
        if (draw_flag != 0) {
            emitter[6] |= 0x20; /* PS1-layout: effect record field */
        } else {
            emitter[6] &= 0xDF; /* PS1-layout: effect record field */
        }
        *(u32 *)(emitter + 0x28) = vertical_step; /* PS1-layout: effect record field */
        for (tick = 0; tick < warmup_ticks; tick++) {
            Stg_particle_emitter_step((StgRec *)emitter);
        }
    }
    return emitter;
}

/* A table of ten 8-byte entries (PS1-layout); the word stores below name the words by their own symbols, as the original references them. */
extern u8 St02_glow_entries[0x50];
extern u32 St02_glow_entry_0_size_rgb;
extern u32 St02_glow_entry_1_on_tile_scale;
extern u32 St02_glow_entry_1_size_rgb;
extern u32 St02_glow_entry_2_on_tile_scale;
extern u32 St02_glow_entry_2_size_rgb;
extern u32 St02_glow_entry_3_on_tile_scale;
extern u32 St02_glow_entry_3_size_rgb;
extern u32 St02_glow_entry_4_on_tile_scale;
extern u32 St02_glow_entry_4_size_rgb;
extern u32 St02_glow_entry_5_on_tile_scale;
extern u32 St02_glow_entry_5_size_rgb;
extern u32 St02_glow_entry_6_on_tile_scale;
extern u32 St02_glow_entry_6_size_rgb;
extern u32 St02_glow_entry_7_on_tile_scale;
extern u32 St02_glow_entry_7_size_rgb;

/* Initializes the ten glow entries at St02_glow_entries and advances the record state.
 * Called once by Stg_glow_update before the glow drawing phase. */
void Stg_glow_init(StgRec *rec) {
    s32 offset;

    for (offset = 0x48; offset >= 0; offset -= 8) {
        St02_glow_entries[offset] = 0;
    }
    *(u32 *)St02_glow_entries = 0x500201; /* PS1-layout */
    PS1_RAM_REF(u32, St02_glow_entry_0_size_rgb) = 0x20204028;
    PS1_RAM_REF(u32, St02_glow_entry_1_on_tile_scale) = 0x1E0101;
    PS1_RAM_REF(u32, St02_glow_entry_1_size_rgb) = 0x28283808;
    PS1_RAM_REF(u32, St02_glow_entry_2_on_tile_scale) = 0xFFEC0101;
    PS1_RAM_REF(u32, St02_glow_entry_2_size_rgb) = 0x10101004;
    PS1_RAM_REF(u32, St02_glow_entry_3_on_tile_scale) = 0xFFE20201;
    PS1_RAM_REF(u32, St02_glow_entry_3_size_rgb) = 0x38383808;
    PS1_RAM_REF(u32, St02_glow_entry_4_on_tile_scale) = 0xFFCE0101;
    PS1_RAM_REF(u32, St02_glow_entry_4_size_rgb) = 0x4040400A;
    PS1_RAM_REF(u32, St02_glow_entry_5_on_tile_scale) = 0xFF9C0201;
    PS1_RAM_REF(u32, St02_glow_entry_5_size_rgb) = 0x20203012;
    PS1_RAM_REF(u32, St02_glow_entry_6_on_tile_scale) = 0xFF7E0101;
    PS1_RAM_REF(u32, St02_glow_entry_6_size_rgb) = 0x1010101A;
    PS1_RAM_REF(u32, St02_glow_entry_7_on_tile_scale) = 0xFF6A0201;
    PS1_RAM_REF(u32, St02_glow_entry_7_size_rgb) = 0x28282824;
    rec->f08 += 1;
}

/* One of the ten 8-byte glow entries at St02_glow_entries (PS1-layout). */
typedef struct {
    u8 on;
    u8 tile;
    s16 scale;
    u8 size;
    u8 r, g, b;
} StgGlowEnt;
void Stg_glow_draw(StgRec *);

extern u32 D_80098934[];

/* The display buffer D_80098934 points at (PS1-layout, partial): its ordering table entry at 0x78. */
typedef struct {
    u8 pad0[0x78];
    u32 ot;
} StgBurstDB;

/* Draws active St02_glow_entries glow entries while f0D is set, using scaled record x/y,
 * entry colour/size/tile, SCRATCHPAD(0x70) primitives and the display-buffer ordering table.
 * Covered by the st02_Stg_glow_draw equivalence fixture. */
/* FAKEMATCH(carry-temp, edited body): the display buffer's OT address is read into ot before the unrelated clut and tpage stores and linked after them (refused 2026-11-02, hard-m7-stageasm19) */
void Stg_glow_draw(StgRec *object) {
    StgFx *fx = (StgFx *)object;
    s32 i;
    StgGlowEnt *entry;
    u32 *prim_ptr;
    POLY_FT4 *quad;
    s32 x;
    s32 y;
    s32 scale;
    s32 center_x;
    s32 center_y;
    s32 u;
    u32 *ot;

    if (object->f0D != 0) {
        i = 0;
        entry = (StgGlowEnt *)St02_glow_entries; /* PS1-layout */
        do {
            if (entry->on != 0) {
                scale = entry->scale;
                center_x = ((fx->f1C - 0xA0) * scale) / 100 + 0xA0;
                center_y = (fx->f1E - 0x78) * scale / 100 + 0x78;
                prim_ptr = (u32 *)MEMMAP_PTR(SCRATCHPAD(0x70));
                quad = PS1_P(POLY_FT4, *prim_ptr);
                *prim_ptr = PS1_A(quad + 1);
                setlen(quad, 9);
                quad->code = 0x2E;
                quad->r0 = entry->r;
                quad->g0 = entry->g;
                quad->b0 = entry->b;
                /* NEEDED: entry->size is read four times; caching it in a local changes 86 lines and the size, 468 -> 464 B (formlint). */
                x = center_x - entry->size;
                quad->x0 = quad->x2 = x;
                quad->x1 = quad->x3 = x + entry->size * 2;
                y = center_y - entry->size;
                quad->y0 = quad->y1 = y;
                quad->y2 = quad->y3 = y + entry->size * 2;
                u = (u32)entry->tile << 6;
                quad->u0 = quad->u2 = u + 0x40;
                quad->u1 = quad->u3 = u + 0x7F;
                quad->v0 = quad->v1 = 0xC0;
                quad->v2 = quad->v3 = 0xFF;
                ot = &PS1_P(StgBurstDB, D_80098934[0])->ot;
                quad->clut = 0x7F48;
                quad->tpage = 0x3B;
                addPrim(ot, quad);
            }
            entry++;
            i++;
        } while (i < 10);
    }
}

void Stg_glow_init(StgRec *);

/* Object-loop handler for the glow: while f0D is set, initializes the table once,
 * then draws it through Stg_glow_draw. Main calls this slot outside the object pool. */
void Stg_glow_update(ObjHdr *header) {
    if (((StgRec *)header)->f0D != 0) {
        if (((StgRec *)header)->f08 == 0) {
            Stg_glow_init((StgRec *)header);
        } else {
            Stg_glow_draw((StgRec *)header);
        }
    }
}

/* Per frame: f34 += 0x8000; fix2.y -= 0x147A; pos2.y += fix2.y >> 16; pos2.x = (pos2.x + (fix2.x
 * >> 16)) & 0xFFF. When pos2.y < 0 calls func_80031988(rec) and returns. Otherwise builds local_offset =
 * (rcos(pos2.x) * pos2.y >> 12, rsin(pos2.x) * pos2.y >> 12, 0), rotates it by RotMatrixY(pos2.z)
 * / ApplyMatrixSV, and sets the halfwords f1C, f1E, f20 to the same fields of the record whose
 * address is in f28 plus the rotated x, y, z. */
/* The stage copy of st16 StgFx_step_radial_fall: radial motion under acceleration. */
void StgFx_step_radial_fall(StgRec *rec) {
    StgMove *motion = (StgMove *)rec;
    StgFx *fx = (StgFx *)rec;
    s32 yaw_matrix[8]; /* the MATRIX, built by word stores like StgFx_spawn_sprite_pair's */
    SVECTOR local_offset;
    SVECTOR world_offset;
    s32 radial_velocity;
    s32 sine_product;
    s32 yaw;
    s32 angular_step;

    radial_velocity = motion->fix2.y - 0x147A;
    rec->f34 += 0x8000;
    motion->fix2.y = radial_velocity;
    motion->pos2.y += radial_velocity >> 16;
    angular_step = motion->fix2.x >> 16;
    motion->pos2.x = (motion->pos2.x + angular_step) & 0xFFF;
    if (motion->pos2.y < 0) {
        func_80031988((u8 *)rec);
        return;
    }
    local_offset.vx = (rcos(motion->pos2.x) * motion->pos2.y) >> 12;
    sine_product = rsin(motion->pos2.x) * motion->pos2.y;
    local_offset.vz = 0;
    yaw_matrix[1] = 0;
    yaw_matrix[3] = 0;
    yaw_matrix[5] = 0;
    yaw_matrix[6] = 0;
    yaw_matrix[7] = 0;
    yaw_matrix[2] = 0x1000;
    yaw_matrix[4] = 0x1000;
    local_offset.vy = sine_product >> 12;
    yaw = motion->pos2.z;
    yaw_matrix[0] = 0x1000;
    RotMatrixY(yaw, (MATRIX *)yaw_matrix);
    ApplyMatrixSV((MATRIX *)yaw_matrix, &local_offset, &world_offset);
    /* the parent address is read again for each halfword: caching it in a local changes 4 listing lines */
    fx->f1C = PS1_P(StgFx, rec->f28)->f1C + world_offset.vx; /* NEEDED: reread rec->f28 x3 cached in a new local of the field's own type; 4 differing lines (formlint). */
    fx->f1E = PS1_P(StgFx, rec->f28)->f1E + world_offset.vy;
    fx->f20 = PS1_P(StgFx, rec->f28)->f20 + world_offset.vz;
}

/* The step of a detached kind-6 child (f0D != 0, run by StgFx_particle_source_or_radial_child_update): on its first
 * frame (f08 == 0) sets mask 0x02 of f00 and f08 += 1, then always moves it with StgFx_step_radial_fall. Family 264
 * with StgFx_child_step_growing_fade: the same body in st00, st02 and st16. */
void StgFx_child_step_radial(StgRec *rec) {
    if (rec->f08 == 0) {
        rec->f00 |= 2;
        rec->f08++;
    }
    StgFx_step_radial_fall(rec);
}

extern s8 Game_stage;

/* The stage copy of st16 StgFx_init_particle_emitter: sets up the emitter sprite.
 * Initializes the kind-6 trail source: stage-selected texture, grey colour, frame and
 * motion accumulators. Called by StgFx_particle_source_or_radial_child_update. */
void StgFx_init_particle_emitter(StgFx *fx) {
    fx->f0E = 0;
    fx->kind |= 2;
    if (Game_stage == STAGE_FLUTTER_FLIGHT) {
        fx->f14 = 0x3CC80027;
    } else {
        fx->f14 = 0x3C880026;
    }
    fx->f18 = 0x2E808080;
    *(u32 *)&fx->f38 = 0xA0000; /* PS1-layout: the word at 0x38 of the StgPos */
    fx->f26 = 0;
    fx->f34 = 0;
    STG_SET_HALF_PAIR(fx->f38.z, fx->f38.w, 0, 0xffff);
    fx->f08++;
}

extern u8 St02_particle_emitter_frames[];
extern u8 St02_particle_emitter_frames_second[];

/* Follows the parent with a yaw-rotated offset, advances the four-frame texture and
 * emits a detached child every fourth call: the emitter's per-frame step after StgFx_init_particle_emitter.
 * Family 532: the same code in st00 and st16. */
void StgFx_step_particle_emitter(StgFx *fx) {
    s32 yaw_mtx[8];
    SVECTOR local_offset;
    SVECTOR world_offset;
    StgRec *parent;
    u16 yaw; /* narrow: widening it to u32/s32 changes 7 lines and shrinks the function from 532 to 528 bytes (the yaw is read, passed as s16 and stored as a halfword) */ /* NEEDED: local yaw; u16 -> u32: 7 differing lines, size 532 -> 528 B (formlint). NEEDED: local yaw; u16 -> s32: 7 differing lines, size 532 -> 528 B (formlint). */
    s32 child_angle;
    s16 child_radius; /* narrow: an s32 local changes 4 lines (the second rand's mask and add are scheduled later) */ /* NEEDED: local child_radius; s16 -> s32: 4 differing lines (formlint). */

    parent = PS1_P(StgRec, fx->f28);
    yaw = parent->f56;
    local_offset.vx = *(u16 *)((u8 *)fx + 0x2C); /* PS1-layout */
    local_offset.vy = *(u16 *)((u8 *)fx + 0x2E); /* PS1-layout */
    yaw_mtx[0] = 0x1000;
    local_offset.vz = *(u16 *)((u8 *)fx + 0x30); /* PS1-layout */
    yaw_mtx[1] = 0;
    yaw_mtx[2] = 0x1000;
    yaw_mtx[3] = 0;
    yaw_mtx[4] = 0x1000;
    yaw_mtx[5] = 0;
    yaw_mtx[6] = 0;
    yaw_mtx[7] = 0;
    RotMatrixY((s16)yaw, (MATRIX *)yaw_mtx); /* NEEDED: cast (s16) removed (expression); 6 differing lines, size 532 -> 528 B (formlint). */
    ApplyMatrixSV((MATRIX *)yaw_mtx, &local_offset, &world_offset);
    fx->f1C = ((s32)parent->f1C >> 16) + (u16)world_offset.vx;
    fx->f1E = ((s32)parent->f20 >> 16) + (u16)world_offset.vy;
    fx->f20 = ((s32)parent->f24 >> 16) + (u16)world_offset.vz;
    if ((s32)fx->f34 <= 0x8FFFFF) {
        fx->f34 = fx->f34 + 0x170A3;
        STG_SET_HALF_PAIR_WORD(fx->f38.x, fx->f38.y, *(s32 *)((u8 *)fx + 0x38) + 0x8000); /* PS1-layout: the word read of f38.x/y */
        STG_SET_HALF_PAIR_WORD(fx->f38.z, fx->f38.w, *(s32 *)((u8 *)fx + 0x3C) - 0x147A); /* PS1-layout: the word read of f38.z/w */
    }
    fx->f26 = (fx->f26 + 1) & 3; /* f26 is reread below (not cached in a local): caching it changes 10 lines and shrinks the function from 532 to 524 bytes */ /* NEEDED: reread fx->f26 x3 cached in a new local of the field's own type; 12 differing lines, size 532 -> 524 B (formlint). */
    fx->f24 = (s32)fx->f34 >> 16;
    fx->f22 = St02_particle_emitter_frames[fx->f26 * 4];
    fx->f23 = St02_particle_emitter_frames_second[fx->f26 * 4];
    fx->f0E++;
    if ((s8)fx->f0E == 4) { /* NEEDED: cast (s8) removed (expression); 18 differing lines (formlint). */
        StgFx *child = (StgFx *)func_80031618();
        if (child != NULL) {
            child->kind = 1;
            child->f2 = 6;
            child->f3 = 0;
            child->f0C = 6;
            child->f0D = 1;
            child_angle = rand() & 0xFFF;
            child_radius = (rand() & 0x1F) + 0x64;
            child->f14 = 0x3C48002E;
            child->f24 = 0x12;
            child->f22 = 0x80;
            child->f18 = 0x2E202020;
            child->f23 = 0xA0;
            child->f28 = (s32)PS1_A(fx);
            *(u16 *)((u8 *)child + 0x2C) = child_angle; /* PS1-layout */
            *(u16 *)((u8 *)child + 0x2E) = child_radius; /* PS1-layout */
            *(u16 *)((u8 *)child + 0x30) = yaw; /* PS1-layout */
            *(s32 *)((u8 *)child + 0x34) = *(s32 *)((u8 *)fx + 0x38); /* PS1-layout */
            STG_SET_HALF_PAIR_WORD(child->f38.x, child->f38.y, *(s32 *)((u8 *)fx + 0x3C)); /* PS1-layout: the word read of f38.z/w */
        }
        fx->f0E = 0;
    }
}

/* A kind-6 effect handler. For the trail source (f0D == 0): on its first frame StgFx_init_particle_emitter, then always
 * its step StgFx_step_particle_emitter. For a detached child (f0D != 0): StgFx_child_step_radial. Family 257 with
 * StgFx_sprite_pair_source_or_fading_child_update: the same body in st00, st02 and st16 (identical asm). */
void StgFx_particle_source_or_radial_child_update(StgRec *rec) {
    if (rec->f0D == 0) {
        if (rec->f08 == 0) {
            StgFx_init_particle_emitter((StgFx *)rec);
        }
        StgFx_step_particle_emitter((StgFx *)rec);
        return;
    }
    StgFx_child_step_radial(rec);
}

/* The stage copy of st16 StgFx_init_attached_sprite: sets up the attached sprite.
 * Initializes stage-selected texture, grey colour and frame zero for Stg_fx_parent_sprite_update. */
void StgFx_init_attached_sprite(StgFx *fx) {
    fx->kind |= 2;
    if (Game_stage == STAGE_FLUTTER_FLIGHT) {
        fx->f14 = 0x3CC80027;
    } else {
        fx->f14 = 0x3C880026;
    }
    fx->f18 = 0x2E808080;
    fx->f26 = 0;
    fx->f08++;
}

/* One frame of the 4-entry sprite table at St02_fx_parent_sprite_frames (4 bytes each, PS1-layout), as StgFx_step_attached_sprite copies it into the effect: two bytes and a halfword. */
typedef struct {
    u8 f0;
    u8 f1;
    u16 f2;
} StgFxFrame;
PS1_LAYOUT(StgFxFrame, 4);
extern StgFxFrame St02_fx_parent_sprite_frames[4];

/* The stage copy of st16 StgFx_step_attached_sprite: follows the parent, four-frame cycle.
 * Places a kind-6 sprite at its parent plus a yaw-rotated offset, then advances the
 * four-frame St02_fx_parent_sprite_frames texture cycle. */
void StgFx_step_attached_sprite(StgRec *rec) {
    s32 yaw_matrix[8]; /* the MATRIX, built by word stores: matching (see StgFx_spawn_sprite_pair) */
    SVECTOR local_offset;
    SVECTOR world_offset;
    StgMove *parent;
    s32 yaw;

    parent = PS1_P(StgMove, ((StgFx *)rec)->f28);
    yaw = *(u16 *)&parent->rot.y; /* read as a halfword (lhu) and narrowed again at the call */
    local_offset.vx = ((StgMove *)rec)->pos2.x;
    local_offset.vy = ((StgMove *)rec)->pos2.y;
    yaw_matrix[0] = 0x1000;
    local_offset.vz = ((StgMove *)rec)->pos2.z;
    yaw_matrix[1] = 0;
    yaw_matrix[2] = 0x1000;
    yaw_matrix[3] = 0;
    yaw_matrix[4] = 0x1000;
    yaw_matrix[5] = 0;
    yaw_matrix[6] = 0;
    yaw_matrix[7] = 0;
    RotMatrixY((s16)yaw, (MATRIX *)yaw_matrix); /* NEEDED: cast (s16) removed (expression); 6 differing lines, size 320 -> 312 B (formlint). */
    ApplyMatrixSV((MATRIX *)yaw_matrix, &local_offset, &world_offset);
    ((StgFx *)rec)->f1C = world_offset.vx + (parent->fix.x >> 16);
    ((StgFx *)rec)->f1E = world_offset.vy + (parent->fix.y >> 16);
    ((StgFx *)rec)->f20 = world_offset.vz + (parent->fix.z >> 16);
    ((StgFx *)rec)->f26++;
    if (((StgFx *)rec)->f26 == 4) {
        ((StgFx *)rec)->f26 = 0;
    }
    ((StgFx *)rec)->f22 = St02_fx_parent_sprite_frames[((StgFx *)rec)->f26].f0;
    ((StgFx *)rec)->f23 = St02_fx_parent_sprite_frames[((StgFx *)rec)->f26].f1;
    ((StgFx *)rec)->f24 = St02_fx_parent_sprite_frames[((StgFx *)rec)->f26].f2;
}


/* Initializes and steps the parent-relative kind-6 sprite only while f0D is zero. */
void Stg_fx_parent_sprite_update(StgRec *rec) {
    if (rec->f0D == 0) {
        if (rec->f08 == 0) {
            StgFx_init_attached_sprite((StgFx *)rec);
        }
        StgFx_step_attached_sprite(rec);
    }
}

extern s32 St02_growing_fade_frame_values[];

/* The stage copy of st16 StgFx_step_growing_fade: grows and fades the sprite.
 * Advances a kind-6 child through St02_growing_fade_frame_values colours, expands its size up to 0x120,
 * and releases it on frame 8. */
void StgFx_step_growing_fade(StgRec *rec) {
    s32 frame;

    ((StgFx *)rec)->f0F = ((StgFx *)rec)->f0F + 1;
    frame = ((StgFx *)rec)->f0F;
    if (frame == 8) {
        func_80031988((u8 *)rec);
    } else {
        ((StgFx *)rec)->f18 = St02_growing_fade_frame_values[frame];
        ((StgFx *)rec)->f24 = ((StgFx *)rec)->f24 + 0x10;
        if ((u16)((StgFx *)rec)->f24 >= 0x121) { /* NEEDED: cast (u16) removed (expression); 4 differing lines, size 128 -> 132 B (formlint). */
            ((StgFx *)rec)->f24 = 0x120;
        }
    }
}

/* The step of a kind-6 fading sprite child (f0D != 0, run by StgFx_sprite_pair_source_or_fading_child_update and
 * StgFx_idle_source_or_child_update): on its first frame (f08 == 0) sets mask 0x02 of f00 and f08 += 1, then always
 * calls StgFx_step_growing_fade. StgFx_child_step_radial with the other step; copies in st00, st02 and st16. */
void StgFx_child_step_growing_fade(StgRec *rec) {
    if (rec->f08 == 0) {
        rec->f00 |= 2;
        rec->f08++;
    }
    StgFx_step_growing_fade(rec);
}

/* f08 += 1: steps the record's state byte at +0x08 on. The Stg_advance_record_state family: eleven
 * copies of this body in st00, st02, st05, st06, st16 and st1a (tools/families.py --extent). */
void Stg_advance_record_state(u8 *record) {
    /* PS1-layout: byte counter at +8 of an unidentified record */
    record[8]++;
}

/* Takes local_offset = pos2 (x, y, z) of this record, rotates it with RotMatrixY(halfword at rot.y of the
 * record whose address is in f28) and ApplyMatrixSV. Then allocates two nodes with
 * func_80031618(); each, when non-NULL, gets kind = 1, f2 = 6, f3 = 2, f0C = 6, f0D = 1, f0F = 0,
 * f14 = 0x3CC80027 (Game_stage 0x16) or 0x3C880026, f22 = 0xA0, f23 = 0x20, f18 = 0x2E808080, and
 * f1C, f1E, f20 = the rotated x, y, z plus the upper halves of that record's fix.x, fix.y, fix.z.
 * The first node has f0E = 0 and f24 = 0x90, the second f0E = 1 and f24 = 0x24. */
/* The stage copy of st16 StgFx_spawn_sprite_pair: spawns two parent-relative sprites. */
void StgFx_spawn_sprite_pair(StgRec *rec) {
    s32 yaw_matrix[8]; /* the MATRIX, built by word stores: matching (a typed MATRIX with equivalent component stores changes 16 listing lines and grows the function by 20 bytes) */
    SVECTOR local_offset;
    SVECTOR world_offset;
    StgMove *parent;
    StgFx *fx;
    s32 yaw;

    parent = PS1_P(StgMove, rec->f28);
    yaw = *(u16 *)&parent->rot.y; /* read as a halfword (lhu) and narrowed again at the call */
    local_offset.vx = ((StgMove *)rec)->pos2.x;
    local_offset.vy = ((StgMove *)rec)->pos2.y;
    yaw_matrix[0] = 0x1000;
    local_offset.vz = ((StgMove *)rec)->pos2.z;
    yaw_matrix[1] = 0;
    yaw_matrix[2] = 0x1000;
    yaw_matrix[3] = 0;
    yaw_matrix[4] = 0x1000;
    yaw_matrix[5] = 0;
    yaw_matrix[6] = 0;
    yaw_matrix[7] = 0;
    RotMatrixY((s16)yaw, (MATRIX *)yaw_matrix); /* NEEDED: cast (s16) removed (expression); 11 differing lines, size 500 -> 496 B (formlint). */
    ApplyMatrixSV((MATRIX *)yaw_matrix, &local_offset, &world_offset);
    fx = (StgFx *)func_80031618();
    if (fx != NULL) {
        fx->kind = 1;
        fx->f2 = 6;
        fx->f3 = 2;
        fx->f0C = 6;
        fx->f0D = 1;
        fx->f0E = 0;
        fx->f0F = 0;
        if (Game_stage == STAGE_FLUTTER_FLIGHT) {
            fx->f14 = 0x3CC80027;
        } else {
            fx->f14 = 0x3C880026;
        }
        fx->f24 = 0x90;
        fx->f22 = 0xA0;
        fx->f23 = 0x20;
        fx->f1C = world_offset.vx + (s16)(parent->fix.x >> 0x10);
        fx->f1E = world_offset.vy + (s16)(parent->fix.y >> 0x10);
        fx->f20 = world_offset.vz + (s16)(parent->fix.z >> 0x10);
        fx->f18 = 0x2E808080;
    }
    fx = (StgFx *)func_80031618();
    if (fx != NULL) {
        fx->kind = 1;
        fx->f2 = 6;
        fx->f3 = 2;
        fx->f0C = 6;
        fx->f0D = 1;
        fx->f0E = 1;
        fx->f0F = 0;
        if (Game_stage == STAGE_FLUTTER_FLIGHT) {
            fx->f14 = 0x3CC80027;
        } else {
            fx->f14 = 0x3C880026;
        }
        fx->f24 = 0x24;
        fx->f22 = 0xA0;
        fx->f23 = 0x20;
        fx->f1C = world_offset.vx + (s16)(parent->fix.x >> 0x10);
        fx->f1E = world_offset.vy + (s16)(parent->fix.y >> 0x10);
        fx->f20 = world_offset.vz + (s16)(parent->fix.z >> 0x10);
        fx->f18 = 0x2E808080;
    }
}

/* A kind-6 effect handler. For the source (f0D == 0): on its first frame Stg_advance_record_state (f08 += 1), then always
 * StgFx_spawn_sprite_pair. For a child (f0D != 0): StgFx_child_step_growing_fade. The family 257 twin of
 * StgFx_particle_source_or_radial_child_update; the same body in st00, st02 and st16. */
void StgFx_sprite_pair_source_or_fading_child_update(StgRec *rec) {
    if (rec->f0D == 0) {
        if (rec->f08 == 0) {
            Stg_advance_record_state((u8 *)rec);
        }
        StgFx_spawn_sprite_pair(rec);
        return;
    }
    StgFx_child_step_growing_fade(rec);
}

/* Source step for the growing-fade effect: StgFx_idle_source_or_child_update calls this empty handler when f0D is zero
 * and runs StgFx_child_step_growing_fade otherwise (the same role as st00's StgFx_idle_growing_fade_source). */
void StgFx_idle_growing_fade_source(StgRec *rec) {}

/* Runs an empty callback for source records and the expanding-child update for children.
 * Slot 3 of St02_fx6_handlers, which Stg_fx6_dispatch indexes by subtype f03. */
void StgFx_idle_source_or_child_update(StgRec *rec) {
    if (rec->f0D == 0) {
        StgFx_idle_growing_fade_source(rec);
        return;
    }
    StgFx_child_step_growing_fade(rec);
}

extern u32 St02_fx6_handlers[];

/* Releases kind-6 records in state 2; otherwise dispatches St02_fx6_handlers by subtype f03. */
void Stg_fx6_dispatch(ObjHdr *h) {
    if (((StgRec *)h)->f08 == 2) {
        func_80031988((u8 *)(StgRec *)h);
        return;
    }
    PS1_FN(StgFn, St02_fx6_handlers[((StgRec *)h)->f03])((StgRec *)h);
}

/* Allocates a kind-6 source with parent address, local offset and subtype; returns NULL
 * when full. Family 140: StgFx_spawn_attached in st00, st02 and st16. */
StgFx *StgFx_spawn_attached(s32 parent_address, s16 offset_x, s16 offset_y, s16 offset_z, u8 subtype) {
    StgFx *fx;

    fx = (StgFx *)func_80031618();
    if (fx != NULL) {
        fx->kind = 1;
        fx->f2 = 6;
        fx->f3 = subtype;
        fx->f0D = 0;
        fx->f28 = parent_address;
        *(s16 *)((u8 *)fx + 0x2C) = offset_x; /* PS1-layout */
        *(s16 *)((u8 *)fx + 0x2E) = offset_y; /* PS1-layout */
        *(s16 *)((u8 *)fx + 0x30) = offset_z; /* PS1-layout */
        return fx;
    }
    return NULL;
}

/* Kind-7 subtype 0 from St02_fx7_handlers: initializes a sprite, fades its grey, moves y by -1
 * and expands size by 6 each tick; releases it when its countdown expires. */
void Stg_fx_fade_expand(StgFx *fx) {
    s16 timer; /* narrow on purpose: widening it changes 6 lines and shrinks the function from 228 to 220 bytes */ /* NEEDED: local timer; s16 -> s32: 6 differing lines, size 228 -> 220 B (formlint). */

    if (fx->f08 == 0) {
        fx->f14 = 0x3D08002E;
        fx->f22 = 0x40;
        fx->f23 = 0;
        fx->f24 = 0x40;
        fx->kind |= 2;
        fx->f26 = (u32)((rand() & 0xF) + 0x30) << 8;
        fx->f1E = 0;
        fx->f08++;
    }
    timer = fx->f26;
    timer -= 0x80;
    if (timer == 0) {
        func_80031988((u8 *)fx);
        return;
    }
    fx->f18 = ((timer >> 8) * 0x10101) | 0x2E000000;
    fx->f26 = timer;
    fx->f1E--;
    fx->f24 += 6;
}

/* Kind-7 subtype 1 from St02_fx7_handlers: initializes a sprite, fades its grey, moves y by -8
 * and expands size by 8 each tick; releases it when its countdown expires. */
void Stg_fx_fade_expand_fast(StgFx *fx) {
    s16 timer; /* narrow on purpose: widening it changes 14 lines and shrinks the function from 232 to 224 bytes */ /* NEEDED: local timer; s16 -> s32: 14 differing lines, size 232 -> 224 B (formlint). */

    if (fx->f08 == 0) {
        fx->f14 = 0x3D48004E;
        fx->kind |= 2;
        fx->f22 = ((rand() & 3) << 5) + 0x20;
        fx->f23 = 0;
        fx->f24 = 0x10;
        fx->f26 = (u32)((rand() & 0xF) + 0x20) << 8;
        fx->f08++;
    }
    timer = fx->f26;
    timer -= 0x80;
    fx->f24 += 8;
    fx->f1E -= 8;
    if (timer == 0) {
        func_80031988((u8 *)fx);
        return;
    }
    fx->f26 = timer;
    fx->f18 = ((timer >> 8) * 0x10101) | 0x2E000000;
}

/* Kind-7 subtype 2 from St02_fx7_handlers: initializes its sprite and follows the parent
 * fixed-point position plus stored offsets, releasing the effect in state 2. */
void Stg_fx_follow_parent(StgFx *fx) {
    StgRec *parent;

    if (fx->f08 == 0) {
        fx->f24 = 0x64;
        fx->f14 = 0x3C80000F; /* codegen: stored second, which gives the original order of the two constants' lui (found by the farm permuter; stored after f18: 3 differing lines) */
        fx->f23 = 0xA0;
        fx->f22 = 0;
        fx->f18 = 0x2E808080;
        fx->kind |= 2;
        fx->f08++;
    }
    if (fx->f08 == 2) {
        func_80031988((u8 *)fx);
        return;
    }
    parent = PS1_P(StgRec, fx->f28);
    fx->f1C = (parent->f1C >> 16) + fx->f2C;
    fx->f1E = ((s32)parent->f20 >> 16) + fx->f30;
    fx->f20 = ((s32)parent->f24 >> 16) + fx->f34;
}

/* One spark of the burst table at St02_burst_entries (4 entries of 12 bytes, PS1-layout), as Stg_burst_draw takes it: the shape byte, then the offset and the size. */
typedef struct {
    u8 tag;
    u8 pad1[3];
    u16 x;
    u16 y;
    u16 w; /* Proposed name: height; Stg_burst_draw uses w for the vertical extent. */
    u16 h; /* Proposed name: width; Stg_burst_draw uses h for the horizontal extent. */
} StgBurst;
PS1_LAYOUT(StgBurst, 0xC);

void Stg_burst_draw(StgBurst *);
extern StgBurst St02_burst_entries[4];

/* Kind-7 subtype 3 from St02_fx7_handlers: decrements y and releases the record when y <= 0;
 * otherwise draws four translated entries from St02_burst_entries through Stg_burst_draw. */
void Stg_burst_step(StgFx *fx) {
    StgBurst burst;
    StgBurst *entry;
    s32 i;

    fx->f1E = fx->f1E - 1;
    if (fx->f1E <= 0) {
        func_80031988((u8 *)fx);
        return;
    }
    entry = St02_burst_entries;
    i = 0;
    do {
        burst.tag = entry->tag;
        burst.x = fx->f1C + entry->x;
        burst.y = fx->f1E + entry->y;
        burst.w = entry->w;
        burst.h = entry->h;
        Stg_burst_draw(&burst);
        entry++;
        i++;
    } while (i < 4);
}

extern u32 St02_fx7_handlers[];

/* Dispatches kind-7 effects through St02_fx7_handlers by subtype f3.
 * Stg_dispatch_subtype: the complete 36-copy family was named by m7-stgapply77. */
void Stg_dispatch_subtype(ObjHdr *h) {
    StgFx *fx = (StgFx *)h;
    PS1_FN(StgFxFn, St02_fx7_handlers[fx->f3])(fx);
}

/* Allocates a kind-7 effect by subtype: a parent gives yaw-rotated random x/z spread,
 * otherwise the coordinates are absolute. Returns NULL when the effect pool is full. */
StgFx *Stg_fx7_spawn(u32 parent_address, s32 offset_x, s32 offset_y, s32 offset_z, u8 subtype) {
    s32 yaw_matrix[8]; /* the MATRIX, built by word stores: matching (see StgFx_spawn_sprite_pair) */
    SVECTOR local_offset;
    SVECTOR world_offset;
    StgMove *parent;
    StgFx *fx;
    s32 yaw;
    /* matching form: the original's x, y, z parameters are halfwords (each one is copied into a second register at entry, as cc1 2.7.2 does for an s16
     * parameter), but the overlay declares them s32: these narrow copies, declared in this order, make the same registers; the plain form (the parameters
     * stored directly) puts the copies in v1/a0 and changes 22 lines */
    s16 x = offset_x; /* narrow: an s32 copy changes 20 lines and shrinks the function from 352 to 340 bytes */ /* NEEDED: local x; s16 -> s32: 20 differing lines, size 352 -> 340 B (formlint). */
    s16 z = offset_z; /* narrow: an s32 copy changes 21 lines and shrinks the function from 352 to 340 bytes */ /* NEEDED: local z; s16 -> s32: 21 differing lines, size 352 -> 340 B (formlint). */
    s16 y = offset_y; /* narrow: an s32 copy swaps the s5/s6 registers of y and z (9 lines) */ /* NEEDED: local y; s16 -> s32: 9 differing lines (formlint). */

    fx = (StgFx *)func_80031618();
    if (fx != NULL) {
        fx->kind = 1;
        fx->f2 = 7;
        fx->f3 = subtype;
        fx->f0C = 7;
        fx->f0D = 0;
        if (parent_address != 0) {
            parent = PS1_P(StgMove, parent_address);
            local_offset.vx = offset_x + (rand() & 0x7F);
            local_offset.vy = offset_y;
            local_offset.vz = offset_z + (rand() & 0x7F);
            yaw_matrix[1] = 0;
            yaw_matrix[2] = 0x1000;
            yaw_matrix[3] = 0;
            yaw_matrix[4] = 0x1000;
            yaw_matrix[5] = 0;
            yaw_matrix[6] = 0;
            yaw_matrix[7] = 0;
            yaw = parent->rot.y; /* read into a local before the last matrix store: keeps the original order of the load and the store */
            yaw_matrix[0] = 0x1000;
            RotMatrixY(yaw, (MATRIX *)yaw_matrix);
            ApplyMatrixSV((MATRIX *)yaw_matrix, &local_offset, &world_offset);
            fx->f1C = world_offset.vx + (parent->fix.x >> 16);
            fx->f1E = world_offset.vy + (parent->fix.y >> 16);
            fx->f20 = world_offset.vz + (parent->fix.z >> 16);
        } else {
            fx->f1C = x;
            fx->f1E = y;
            fx->f20 = z;
        }
        return fx;
    }
    return NULL;
}

/* Allocates a kind-7 subtype-2 parent-following sprite, stores its offset and sets
 * mask 0x20. Stg_fx_follow_parent consumes the parent and offsets.
 * Return NULL when the pool is full. */
StgFx *Stg_fx_follow_spawn(s32 parent_address, s16 offset_x, s16 offset_y, s16 offset_z) {
    StgFx *fx;

    fx = (StgFx *)func_80031618();
    if (fx != NULL) {
        fx->kind = 1;
        fx->f2 = 7;
        fx->f3 = 2;
        fx->f06 |= 0x20;
        fx->f0C = 7;
        fx->f28 = parent_address;
        fx->f2C = offset_x;
        fx->f30 = offset_y;
        fx->f34 = offset_z;
    }
    return fx;
}
PS1_LAYOUT(StgBurstDB, 0x7C);

/* Draws a StgBurst textured quad centred at x/y with its width and height, using tag
 * for the texture column. Allocates at SCRATCHPAD(0x70) and links the display-buffer ordering table. */
void Stg_burst_draw(StgBurst *burst) {
    u32 *prim_cursor = (u32 *)MEMMAP_PTR(SCRATCHPAD(0x70));
    POLY_FT4 *prim = PS1_P(POLY_FT4, *prim_cursor);
    s32 left;
    s32 top;
    s32 u_base;
    u32 *ot;
    *prim_cursor = PS1_A(prim + 1);
    setlen(prim, 9);
    prim->code = 0x2E;
    /* The paired corners are chained stores (one computed value, no reload of burst between the two stores). */
    prim->r0 = prim->g0 = prim->b0 = 0x20;
    left = burst->x - ((s16)burst->h >> 1); /* NEEDED: cast (s16) removed (expression); 3 differing lines, size 284 -> 280 B (formlint). NEEDED: reread burst->h x2 cached in a new local of the field's own type; 59 differing lines, size 284 -> 276 B (formlint). */
    prim->x0 = prim->x2 = left;
    prim->x1 = prim->x3 = burst->h + left;
    /* Caching the u16 field burst->w in a u16 local changes 61 lines (284 -> 276 B); the field is read twice as the asm does. */
    top = burst->y - ((s16)burst->w >> 1); /* NEEDED: cast (s16) removed (expression); 3 differing lines, size 284 -> 280 B (formlint). NEEDED: reread burst->w x2 cached in a new local of the field's own type; 61 differing lines, size 284 -> 276 B (formlint). */
    prim->y0 = prim->y1 = top;
    prim->y2 = prim->y3 = burst->w + top;
    u_base = (u32)burst->tag << 5;
    prim->u0 = prim->u2 = u_base + 0x20;
    prim->u1 = prim->u3 = u_base + 0x3F;
    prim->v0 = prim->v1 = 0;
    prim->v2 = prim->v3 = 0x1F;
    prim->clut = 0x3C48;
    prim->tpage = 0x2E;
    ot = &PS1_P(StgBurstDB, D_80098934[0])->ot;
    addPrim(ot, prim);
}

u8 *func_80031618(void);

/* Allocates a kind-7 subtype-3 burst at x/y, stores aux_value in f26 and returns
 * without a result when the pool is full. Its subtype is stepped by Stg_burst_step. */
void Stg_burst_spawn(s16 x, s16 y, s16 aux_value) {
    StgFx *fx;

    fx = (StgFx *)func_80031618();
    if (fx != NULL) {
        fx->kind = 1;
        fx->f2 = 7;
        fx->f3 = 3;
        fx->f0C = 7;
        fx->f1C = x;
        fx->f1E = y;
        fx->f26 = aux_value;
    }
}

void Shadow_queue_at_ground(void *, s32, s32, s32);

/* The record St02_step_tumbling_arc_fx steps (a class-E0 pool object with the StgFx head; PS1-layout): its yaw and roll
 * halfwords, the scaled rotation matrix it builds each frame, the position the ground follow moves and a 16.16 vertical
 * speed. A kind type (docs/record-kinds.md, form 2): the function casts at each access. */
typedef struct {
    u8 kind;       /* 0x00: mask 6 set at the start */
    u8 pad01[7];
    u8 f08;        /* 0x08: the step counter */
    u8 pad09[5];
    s16 yaw;       /* 0x0E */
    s16 roll;      /* 0x10 */
    u8 pad12[6];
    MATRIX matrix; /* 0x18 */
    StgPos pos;    /* 0x38 */
    u32 f40;       /* 0x40 */
    s32 fall;      /* 0x44: the 16.16 vertical speed */
} St02TumbleFx;
PS1_LAYOUT(St02TumbleFx, 0x48);
STATIC_ASSERT(STG_OFF(St02TumbleFx, yaw) == 0x0E, st02_tumble_fx_off_0e);
STATIC_ASSERT(STG_OFF(St02TumbleFx, matrix) == 0x18, st02_tumble_fx_off_18);
STATIC_ASSERT(STG_OFF(St02TumbleFx, pos) == 0x38, st02_tumble_fx_off_38);
STATIC_ASSERT(STG_OFF(St02TumbleFx, fall) == 0x44, st02_tumble_fx_off_44);

/* Effect update: initializes yaw and downward velocity, builds a rotated half-scale
 * matrix, integrates its signed motion and angles, then follows the ground.
 * The effect kind and the meaning of its auxiliary initialization byte are unknown. */
/* FAKEMATCH(frame-pad, ps1-split, edited body): padA and padB are unused frame locals for the original's 0x48 bytes of extra frame (D5/D6, refused 2026-11-01 / 11-07: no same-file sibling); the rotation part is stored as the original's five words through PS1_SET_MATRIX_ROT_WORDS (wide-store and matrix-padding, R1, user 2026-11-19); the fields through the St02TumbleFx kind type (form 2). Functest st02_St02_step_tumbling_arc_fx. */
void St02_step_tumbling_arc_fx(ObjHdr *fx) {
    VECTOR scale;
    s32 padA[2]; /* unused frame local, see padB */
    MATRIX matrix;
    s32 padB[16]; /* unused frame locals: the original frame is 0x48 bytes larger than the locals it uses */
    u8 aux_byte;
    s32 angle_fixed; /* the new 16.16 angle, loaded and stored once as the original does */

    if (((St02TumbleFx *)fx)->f08 == 0) {
        ((St02TumbleFx *)fx)->kind |= 6;
        aux_byte = 0;
        func_8002F9C4((u8 *)fx, &aux_byte);
        ((St02TumbleFx *)fx)->yaw = 0x800;
        ((St02TumbleFx *)fx)->roll = 0;
        ((St02TumbleFx *)fx)->fall = -0x100000;
        ((St02TumbleFx *)fx)->f08 = ((St02TumbleFx *)fx)->f08 + 1;
    }
    PS1_SET_MATRIX_ROT_WORDS(matrix, 0x1000, 0, 0x1000, 0, 0x1000);
    matrix.t[0] = 0;
    matrix.t[1] = 0;
    matrix.t[2] = 0;
    RotMatrixZ(((St02TumbleFx *)fx)->roll, &matrix);
    RotMatrixY(((St02TumbleFx *)fx)->yaw, &matrix);
    scale.vz = 0x200;
    scale.vy = 0x200;
    scale.vx = 0x200;
    ScaleMatrix(&matrix, &scale);
    ((St02TumbleFx *)fx)->matrix = matrix;
    angle_fixed = ((St02TumbleFx *)fx)->fall + 0x53A0;
    ((St02TumbleFx *)fx)->fall = angle_fixed;
    ((St02TumbleFx *)fx)->pos.x = ((St02TumbleFx *)fx)->pos.x - 0x17;
    ((St02TumbleFx *)fx)->pos.y = ((St02TumbleFx *)fx)->pos.y + (angle_fixed >> 16);
    ((St02TumbleFx *)fx)->pos.z = ((St02TumbleFx *)fx)->pos.z - 0x34;
    ((St02TumbleFx *)fx)->yaw = ((St02TumbleFx *)fx)->yaw + 0x40;
    ((St02TumbleFx *)fx)->roll = ((St02TumbleFx *)fx)->roll - 0x28;
    Shadow_queue_at_ground(&((St02TumbleFx *)fx)->pos, 0x1F4, 0x200, 0);
}

u8 *Pool_take_classE0_object(void);

/* Allocates a kind-0x0D record, rotates its local offset by the parent yaw and adds
 * the parent fixed-point position. Sets grey 0x808080; the rendered object identity is unknown. */
void St02_spawn_kind_0D_at_offset(StgRec *rec, s32 offset_x, s32 offset_y, s32 offset_z) {
    StgFx *fx;
    s32 yaw_matrix[8]; /* declared before local_offset: the matrix sits below the vector in the frame */
    StgPos local_offset;
    s32 yaw;

    fx = (StgFx *)Pool_take_classE0_object();
    if (fx != NULL) {
        fx->kind = 1;
        fx->f2 = 0xD;
        local_offset.x = offset_x;
        local_offset.y = offset_y;
        local_offset.z = offset_z;
        yaw_matrix[1] = 0; /* yaw_matrix[0] is stored last, as in the original */
        yaw_matrix[2] = 0x1000;
        yaw_matrix[3] = 0;
        yaw_matrix[4] = 0x1000;
        yaw_matrix[5] = 0;
        yaw_matrix[6] = 0;
        yaw_matrix[7] = 0;
        yaw = rec->f56; /* read into a local before the last matrix store: keeps the original order of the load and the store */
        yaw_matrix[0] = 0x1000;
        RotMatrixY(yaw, (MATRIX *)yaw_matrix);
        ApplyMatrixSV((MATRIX *)yaw_matrix, (SVECTOR *)&local_offset, (SVECTOR *)&fx->f38);
        fx->f38.x += ((StgMove *)rec)->fix.x >> 16;
        fx->f38.y += ((StgMove *)rec)->fix.y >> 16;
        fx->f38.z += ((StgMove *)rec)->fix.z >> 16;
        fx->f40 = 0x808080;
    }
}

extern u32 St02_anim_handlers[];

/* The animation record's per-frame step: its state table holds Stg_anim_start (0) and Stg_anim_update (1).
 * Dispatches a palette-animation record through St02_anim_handlers by state f08.
 * The identical generic dispatcher family covers unrelated table owners; the address name is retained. */
void Stg_anim_run(ObjHdr *hdr) {
    StgRec *obj = (StgRec *)hdr;
    PS1_FN(StgFn, St02_anim_handlers[obj->f08])(obj);
}

extern u32 St02_anim_scripts[];
extern u8 D_800AD168[]; /* main's image-word table */
s32 Stg_anim_advance(StgAnim *animation);
void func_800319F4(u8 *);

/* Starts the script selected by script_id from St02_anim_scripts, selects its image words
 * in D_800AD168 and advances the first command. Releases an ended animation and sets state 1. */
void Stg_anim_start(StgRec *rec) {
    StgAnimCmd *command;

    ((StgAnim *)rec)->entry = St02_anim_scripts[((StgAnim *)rec)->script_id];
    ((StgAnim *)rec)->script = ((StgAnim *)rec)->entry;
    ((StgAnim *)rec)->entry_ticks = PS1_P(StgAnimCmd, ((StgAnim *)rec)->entry)->dur;
    ((StgAnim *)rec)->ticks_shown = 0;
    command = PS1_P(StgAnimCmd, ((StgAnim *)rec)->script);
    ((StgAnim *)rec)->cur_image = PS1_A(D_800AD168) + (command->lo + ((u32)command->hi << 8)) * 2;
    if (Stg_anim_advance((StgAnim *)rec) != 0) {
        func_800319F4((u8 *)rec);
    }
    ((StgAnim *)rec)->mode = 1;
}

void Stg_anim_palette_step(StgRec *);
/* State 1 of the animation record (after Stg_anim_start): ticks, Stg_anim_advance at the end of an entry, the palette step.
 * Counts displayed ticks, advances an expired animation command and releases an ended
 * record, then steps its palette. Proposed name: Stg_anim_update (copies outside pool). */
void Stg_anim_update(StgRec *rec) {
    rec->f0D++;
    if (rec->f0C < (s8)rec->f0D) {
        if (Stg_anim_advance((StgAnim *)rec)) {
            func_800319F4((u8 *)rec);
        }
    }
    Stg_anim_palette_step(rec);
}

extern u16 St02_anim_palette_bases[], Stg_anim_palette_counts[], St02_anim_palette_fades[]; /* a table of {u16 palette slot, u16 colour count, u16 fade flag}, 6 bytes per script */

/* Updates the script-selected palette in D_800AD168: interpolates RGB channels for a
 * fade, otherwise copies the previous image on tick zero. Called after animation stepping. */
/* The palette step of the animation record (called by Stg_anim_update).
 * The record is viewed through rec at each use: a StgAnim *a local copy compiles the argument register differently (12 differing lines). */
void Stg_anim_palette_step(StgRec *rec) {
    /* unused frame slot shared with the sibling functions st00:Stg_anim_palette_step, st03:Stg_anim_palette_step, st05:Stg_anim_palette_step (in other stage overlays): the same 48 B frame, registers saved at sp+40, unused local area sp+16..39, sp+44..47 */
    s32 pad[4]; /* unused locals: the original frame is larger */
    s32 palette_base = St02_anim_palette_bases[((StgAnim *)rec)->script_id * 3];
    s32 fade_enabled = St02_anim_palette_fades[((StgAnim *)rec)->script_id * 3];
    s32 colour_count = Stg_anim_palette_counts[((StgAnim *)rec)->script_id * 3];
    if (fade_enabled != 0) {
        s32 i;
        for (i = 0; i < colour_count; i++) {
            s32 ticks = ((StgAnim *)rec)->ticks_shown;
            s32 previous = PS1_P(u16, ((StgAnim *)rec)->prev_image)[i];
            s32 current = PS1_P(u16, ((StgAnim *)rec)->cur_image)[i];
            s32 red = previous & 0x1F;
            s32 green = (previous & 0x3E0) >> 5;
            s32 blue = (previous & 0x7C00) >> 10;
            s32 duration = ((StgAnim *)rec)->entry_ticks;
            s32 green_bits;
            s32 blue_bits;
            red += (((current & 0x1F) - red) * ticks) / duration;
            green += (((((current & 0x3E0) >> 5)) - green) * ticks) / duration;
            blue += (((((current & 0x7C00) >> 10)) - blue) * ticks) / duration;
            /* the shifts go through s32 locals: a cast in the expression folds ~0x7FFF into an ori (7 differing lines), the plain signed shift is UB on the 64-bit build */
            green_bits = (u32)green << 5;
            blue_bits = (u32)blue << 10;
            *(u16 *)(D_800AD168 + (palette_base + i) * 2) = red | (green_bits | ~0x7FFF) | blue_bits;
        }
        return;
    }
    if (((StgAnim *)rec)->ticks_shown == 0) {
        func_800176DC(PS1_P(u8, ((StgAnim *)rec)->prev_image), D_800AD168 + palette_base * 2, colour_count / 16);
    }
}

/* Animation step. prev_image = cur_image; reads the signed ctl byte of the command at entry. When
 * ctl is negative: for -1, returns -1 if entry_ticks == ticks_shown (otherwise falls through to
 * reload the same entry); for any other negative value entry = script + (ctl & 0x7F) * 4. When ctl
 * is not negative entry += 4. Then entry_ticks = dur of the (new) entry, ticks_shown = 0,
 * cur_image = D_800AD168 + (lo + (hi << 8)) * 2, and returns 0. */
/* Moves the animation record to its next command (called by Stg_anim_update); -1 when the list has ended.
 * Proposed name: Stg_anim_advance (copies outside pool). */
s32 Stg_anim_advance(StgAnim *animation) {
    StgAnimCmd *c; /* current script command */
    s8 control; /* s8: an s32 gives 9 differing lines (180 -> 172 B) */ /* NEEDED: local control; s8 -> s32: 9 differing lines, size 180 -> 172 B (formlint). */
    c = PS1_P(StgAnimCmd, animation->entry);
    animation->prev_image = animation->cur_image;
    control = c->ctl;
    if (control < 0) {
        if (control == -1) {
            if (animation->entry_ticks == animation->ticks_shown) {
                return -1;
            }
        } else {
            animation->entry = animation->script + (control & 0x7F) * 4;
        }
    } else {
        animation->entry = animation->entry + 4;
    }
    c = PS1_P(StgAnimCmd, animation->entry);
    animation->entry_ticks = c->dur;
    animation->ticks_shown = 0;
    animation->cur_image = PS1_A(D_800AD168) + (c->lo + ((u32)c->hi << 8)) * 2; /* u8 hi is at most 255: hi << 8 is at most 65280, within signed int. */
    return 0;
}

extern u32 St02_texture_node_keys[];

/* The texture animator's one-time spawn, run by Stg_texture_update while the parent's f0F is 0: takes up to five class-0xC0
 * records (a NULL take is skipped) and sets kind 1, f2 = 6, subtype f3 = 0..4, f0F = 1 and the HED node
 * f1C = func_8003AC24(St02_texture_node_keys[i + base]) (base 0 in STAGE_OPENING_FLIGHT, else 5), copying mask 0x20 of f06; then
 * releases the parent (func_800319F4, the deferred class-0xC0 free). Same family in st02, st17 and st1e. */
void Stg_texture_spawn_set(StgRec *rec) {
    StgFxNode *fx;
    s32 i;
    s32 stage_base;
    u32 resource_key;

    stage_base = -(Game_stage != STAGE_OPENING_FLIGHT) & 5;
    for (i = 0; i < 5; i++) {
        fx = (StgFxNode *)Pool_take_classC0_object();
        if (fx != NULL) {
            fx->f2 = 6;
            fx->kind = 1;
            fx->f3 = i;
            fx->f0D = 0;
            fx->f0C = 0;
            fx->f0F = 1;
            resource_key = St02_texture_node_keys[i + stage_base];
            fx->f1C = func_8003AC24(resource_key);
            if (rec->f06 & 0x20) {
                fx->f06 |= 0x20;
            }
        }
    }
    func_800319F4((u8 *)rec);
}

s32 *Stage_node_pair_read(s32 *arg0, s32 arg1, s32 arg2, s32 arg3);
u8 *Table_copy_row8(u8 *arg0, u32 arg1, s32 arg2);
void Table_set_row8(s32 (*arg0)[2], s32 arg1, s32 *arg2);

/* The Stg_texture_cycle_pair4 family (pair 4, the U bytes cycled over four cells by mask 0x18 of f0C; the m7-stgapply15 r1 proposal, applied in m7-extfam4 r1): also st17, st1e.
 * Cycles tile 4 texture columns from f0C, reading its UV data with Table_copy_row8
 * and writing it through Table_set_row8. */
void Stg_texture_cycle_pair4(StgRec *rec) {
    u8 uv[8];
    s32 tile_info[4];
    u32 tick;
    s32 u_base;

    Stage_node_pair_read(tile_info, rec->f1C, 0, 4);
    Table_copy_row8(uv, tile_info[2], 0);
    tick = (u8)rec->f0C + 1;
    rec->f0C = tick;
    u_base = (tick & 0x18) * 8;
    uv[0] = u_base + 6;
    uv[2] = u_base + 1;
    uv[4] = u_base + 0x3D;
    uv[6] = u_base + 0x3F;
    Table_set_row8((s32 (*)[2])PS1_P(s32, (u32)tile_info[2]), 0, (s32 *)uv);
}

extern u8 St02_texture_frame_cells[];
extern u8 St02_texture_frame_ticks[];

/* The Stg_texture_sequence_pair4 family (pair 4, a 14-frame U sequence on the copied row; the m7-stgapply15 r1 proposal, applied in m7-extfam4 r1): also st17, st1e.
 * Animates tile 4 with 14 timed frames from St02_texture_frame_cells/St02_texture_frame_ticks; writes the
 * selected UV columns through Table_set_row8. */
void Stg_texture_sequence_pair4(StgRec *rec) {
    u8 uv[8];
    s32 tile_info[4];
    u32 tick;
    s32 u_base;

    Stage_node_pair_read(tile_info, rec->f1C, 0, 4);
    Table_copy_row8(uv, tile_info[2], 0);
    tick = (u8)rec->f0C + 1;
    rec->f0C = tick;
    if ((s8)tick == St02_texture_frame_ticks[rec->f0D * 2]) { /* NEEDED: cast (s8) removed (expression); 10 differing lines, size 224 -> 220 B (formlint). */
        rec->f0D = rec->f0D + 1;
        rec->f0C = 0;
        if (rec->f0D == 0xE) {
            rec->f0D = 0;
        }
    }
    u_base = St02_texture_frame_cells[rec->f0D * 2] * 0x30;
    uv[0] = u_base + 1;
    uv[2] = u_base + 0x2E;
    uv[4] = u_base + 1;
    uv[6] = u_base + 0x2E;
    Table_set_row8((s32 (*)[2])PS1_P(s32, (u32)tile_info[2]), 0, (s32 *)uv);
}

extern u8 St02_texture_pair5_ticks[];

/* The Stg_texture_sequence_pair5 family (pair 5, a 5-frame sequence; the m7-stgapply15 r1 proposal, applied in m7-extfam4 r1): also st17, st1e.
 * Animates tile 5 with five timed frames from St02_texture_frame_cells/St02_texture_pair5_ticks; writes the
 * selected UV columns through Table_set_row8. */
void Stg_texture_sequence_pair5(StgRec *rec) {
    u8 uv[8];
    s32 tile_info[4];
    u32 tick;
    s32 u_base;

    Stage_node_pair_read(tile_info, rec->f1C, 0, 5);
    Table_copy_row8(uv, tile_info[2], 0);
    tick = (u8)rec->f0C + 1;
    rec->f0C = tick;
    if ((s8)tick == St02_texture_pair5_ticks[rec->f0D * 2]) { /* NEEDED: cast (s8) removed (expression); 10 differing lines, size 224 -> 220 B (formlint). */
        rec->f0D = rec->f0D + 1;
        rec->f0C = 0;
        if (rec->f0D == 5) {
            rec->f0D = 0;
        }
    }
    u_base = St02_texture_frame_cells[rec->f0D * 2] * 0x30;
    uv[0] = u_base + 0x2E;
    uv[2] = u_base + 0x2E;
    uv[4] = u_base + 1;
    uv[6] = u_base + 1;
    Table_set_row8((s32 (*)[2])PS1_P(s32, (u32)tile_info[2]), 0, (s32 *)uv);
}

extern u8 St02_texture_pair6_ticks[];

/* The Stg_texture_sequence_pair6 family (pair 6, a 9-frame sequence; the m7-stgapply15 r1 proposal, applied in m7-extfam4 r1): also st17, st1e.
 * Animates tile 6 with nine timed frames from St02_texture_frame_cells/St02_texture_pair6_ticks; writes the
 * selected UV columns through Table_set_row8. */
void Stg_texture_sequence_pair6(StgRec *rec) {
    u8 uv[8];
    s32 tile_info[4];
    u8 tick; /* Widening to s32/u32 changes one listing line, with unchanged size. */ /* NEEDED: local tick; u8 -> u32: 1 differing line (formlint). NEEDED: local tick; u8 -> s32: 1 differing line (formlint). */
    u8 u_base; /* narrow on purpose: widening it to s32/u32 changes 6 lines and shrinks the function from 224 to 220 bytes (the move/addiu pair before the tile stores goes; as st17:Stg_texture_sequence_pair6) */ /* NEEDED: local u_base; u8 -> u32: 6 differing lines, size 224 -> 220 B (formlint). NEEDED: local u_base; u8 -> s32: 6 differing lines, size 224 -> 220 B (formlint). */

    Stage_node_pair_read(tile_info, rec->f1C, 0, 6);
    Table_copy_row8(uv, tile_info[2], 0);
    tick = rec->f0C + 1;
    rec->f0C = tick;
    if ((s8)tick == St02_texture_pair6_ticks[rec->f0D * 2]) { /* NEEDED: cast (s8) removed (expression); 10 differing lines, size 224 -> 220 B (formlint). */
        rec->f0D = rec->f0D + 1;
        rec->f0C = 0;
        if (rec->f0D == 9) {
            rec->f0D = 0;
        }
    }
    u_base = St02_texture_frame_cells[rec->f0D * 2] * 0x30;
    uv[0] = u_base;
    uv[2] = u_base + 0x2F;
    uv[4] = u_base;
    uv[6] = u_base + 0x2F;
    Table_set_row8((s32 (*)[2])PS1_P(s32, (u32)tile_info[2]), 0, (s32 *)uv);
}

extern u8 St02_texture_pair7_cells[];
extern u8 St02_texture_pair7_ticks[];

/* The Stg_texture_sequence_pair7 family (pair 7, a 12-frame sequence that changes rows 0 and 1; the m7-stgapply15 r1 proposal, applied in m7-extfam4 r1): also st17, st1e.
 * f0C += 1; when (s8)f0C equals St02_texture_pair7_ticks[f0D * 2]: f0D += 1, f0C = 0, and f0D wraps to 0 on
 * reaching 0xC. With k = St02_texture_pair7_cells[f0D * 2]: s0 = (k % 6) * 0x28, s1 = (k / 6) * 0x28.
 * Stage_node_pair_read(tile_info, f1C, 0, 7); then for slot 0 and slot 1 in turn: Table_copy_row8(uv, tile_info[2],
 * slot), sets the eight bytes of uv from s0 (even bytes) and s1 (odd bytes) plus constants, and
 * calls Table_set_row8(the address tile_info[2], slot, uv). */
void Stg_texture_sequence_pair7(StgRec *rec) {
    s32 tile_info[4];
    u8 uv[8];
    s32 tick;
    s32 u_base;
    s32 v_base;

    tick = (u8)rec->f0C + 1; /* NEEDED: cast (u8) removed (expression); 1 differing line (formlint). */
    rec->f0C = tick;
    if ((s8)tick == St02_texture_pair7_ticks[rec->f0D * 2]) { /* NEEDED: cast (s8) removed (expression); 10 differing lines, size 432 -> 424 B (formlint). */
        rec->f0D = rec->f0D + 1;
        rec->f0C = 0;
        if (rec->f0D == 0xC) {
            rec->f0D = 0;
        }
    }
    u_base = (St02_texture_pair7_cells[rec->f0D * 2] % 6) * 0x28;
    v_base = (St02_texture_pair7_cells[rec->f0D * 2] / 6) * 0x28;
    Stage_node_pair_read(tile_info, rec->f1C, 0, 7);
    Table_copy_row8(uv, tile_info[2], 0);
    uv[0] = u_base + 0x23;
    uv[2] = u_base + 0x26;
    uv[4] = u_base + 4;
    uv[6] = u_base + 1;
    uv[1] = v_base + 0x54;
    uv[3] = v_base + 0x67;
    uv[5] = v_base + 0x54;
    uv[7] = v_base + 0x67;
    Table_set_row8((s32 (*)[2])PS1_P(s32, (u32)tile_info[2]), 0, (s32 *)uv);
    Table_copy_row8(uv, tile_info[2], 1);
    uv[0] = u_base + 0x20;
    uv[2] = u_base + 0x23;
    uv[4] = u_base + 7;
    uv[6] = u_base + 4;
    uv[1] = v_base + 0x41;
    uv[3] = v_base + 0x54;
    uv[5] = v_base + 0x41;
    uv[7] = v_base + 0x54;
    Table_set_row8((s32 (*)[2])PS1_P(s32, (u32)tile_info[2]), 1, (s32 *)uv);
}

/* Empty callback; no state or visible effect identifies a useful subsystem name. */
void func_801066DC(void) {}

void Stg_texture_spawn_set(StgRec *rec);
extern u32 St02_texture_handlers[];

/* Per-frame step of the stage's texture animator (kind 6). With f0F == 0 (the parent) it runs Stg_texture_spawn_set, which spawns up to
 * five animator records (f0F = 1, subtype f03 = 0..4, f1C = a HED node; a NULL Pool_take_classC0_object() is skipped)
 * and then frees itself; otherwise it calls the
 * subtype's handler St02_texture_handlers[f03], which rewrites the UV bytes of one pair of that node's sublist 0 (texture animation). */
void Stg_texture_update(ObjHdr *h) {
    if (*(s8 *)((u8 *)(StgRec *)h + 0xF) == 0) {
        Stg_texture_spawn_set((StgRec *)h);
        return;
    }
    PS1_FN(StgFn, St02_texture_handlers[((StgRec *)h)->f03])((StgRec *)h);
}
