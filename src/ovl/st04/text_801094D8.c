#include "common.h"
#include "nearobj.h"
#include "ps1ptr.h"
#include "psyq/libgte.h"
#include "stgturn.h"
#include "stgmove.h"
#include "ovl/stgrec.h"
#include "scene.h"
#include "psyq/libc.h"
#include "memmap.h"
#include "objhdr.h"
#include "playerpos.h"
#include "plwork.h"
void Stg_spawn_list_by_index(s32);
s32 func_8001A050(s32 id, StgPos *pos);
void Camera_step_scene_script(void);
void Scene_step_script_record(void);
s16 Stg_near_move_speed(StgRec *, s32);
void Moji_work_stop_all(void);
s32 func_80053A08(s32, s32);
extern s8 D_800C1B10;
void func_800318D8(u8 *arg0);
void func_80031824(u8 *arg0);
extern u8 St04_pool_20_handler_rows[];
extern u8 St04_pool_40_handler_rows[];
extern u8 St04_pool_60_handlers[];
extern u8 St04_effect_kind_handlers[];
extern u8 St04_pool_C0_handlers[];
extern u8 St04_pool_E0_handlers[];
void Stg_install_kind_handlers(void);
s32 Sce_flag_test(u32 arg0);
void Scene_apply_area_lock_rows(u8 *arg0, u8 *arg1);
extern u32 St04_area_lock_ids;
extern StgEnt8 St04_area_lock_flag_rows[];
extern s8 D_800C1B62[];
extern s32 D_800989FC;
void St04_setup_area_locks(void);
extern s8 D_800C1B61[];
extern u32 St04_area_handler_rows[];
extern u32 St04_flag_1FF_clear_entry_handlers[];
extern u8 D_800989F8[];
typedef s32 StgFnR(StgRec *);
void Stg_area_handler_run(void);
void Stg_spawn_queue_run_slot(s8);
void Stg_setup_junk_shop_area(StgRec *arg0);
void Stg_area_spawn_list_18_once(StgRec *arg0);
void St04_spawn_actor_list_0B_ADB4_3(StgRec *arg0);
void St04_spawn_actor_list_0C_ADB4_4(StgRec *arg0);
void St04_spawn_area_list_2F(StgRec *arg0);
void St04_spawn_area_list_08(StgRec *arg0);
void St04_spawn_area_list_0D(StgRec *arg0);
void Stg_area_step_mark_done(StgRec *arg0);
void Stg_area_spawn_list_20_once(StgRec *arg0);
void St04_spawn_actor_list_0C_ADCC_4(StgRec *arg0);
void St04_spawn_area_list_09(StgRec *arg0);
void St04_spawn_actor_list_0E_ADE4_1(StgRec *arg0);
void St04_spawn_actor_list_19_ADE4_2(StgRec *arg0);
void St04_spawn_actor_list_10_ADE4_3(StgRec *arg0);
void St04_spawn_actor_list_13_ADE4_4(StgRec *arg0);
void St04_spawn_actor_list_30_ADE4_5(StgRec *arg0);
void St04_spawn_area_list_09_to_step_1(StgRec *arg0);
void St04_spawn_actor_list_0E_ADFC_1(StgRec *arg0);
void St04_spawn_actor_list_19_ADFC_2(StgRec *arg0);
void St04_spawn_actor_list_10_ADFC_3(StgRec *arg0);
void St04_spawn_actor_list_13_ADFC_4(StgRec *arg0);
void St04_spawn_actor_list_30_ADFC_5(StgRec *arg0);
void St04_spawn_actor_list_0A_AE14_0(StgRec *arg0);
void St04_spawn_actor_list_1A_AE14_2(StgRec *arg0);
void St04_spawn_actor_list_11_AE14_3(StgRec *arg0);
void St04_spawn_actor_list_14_AE14_4(StgRec *arg0);
void St04_spawn_actor_list_31_AE14_5(StgRec *arg0);
void St04_spawn_actor_list_0A_AE2C_0(StgRec *arg0);
void St04_spawn_actor_list_1A_AE2C_2(StgRec *arg0);
void St04_spawn_actor_list_11_AE2C_3(StgRec *arg0);
void St04_spawn_actor_list_14_AE2C_4(StgRec *arg0);
void St04_spawn_actor_list_31_AE2C_5(StgRec *arg0);
void St04_spawn_actor_list_15_AE44_0(StgRec *arg0);
void St04_spawn_actor_list_17_AE44_1(StgRec *arg0);
void St04_spawn_actor_list_1B_AE44_2(StgRec *arg0);
void St04_spawn_actor_list_12_AE44_3(StgRec *arg0);
void St04_spawn_actor_list_16_AE44_4(StgRec *arg0);
void St04_spawn_actor_list_32_AE44_5(StgRec *arg0);
void St04_spawn_actor_list_15_AE5C_0(StgRec *arg0);
void St04_spawn_actor_list_17_AE5C_1(StgRec *arg0);
void St04_spawn_actor_list_1B_AE5C_2(StgRec *arg0);
void St04_spawn_actor_list_12_AE5C_3(StgRec *arg0);
void St04_spawn_actor_list_16_AE5C_4(StgRec *arg0);
void St04_spawn_actor_list_32_AE5C_5(StgRec *arg0);
void func_8001DA8C(u32 n);
void St04_spawn_area_list_1D_and_run_slot_3(StgRec *arg0);
void St04_spawn_actor_list_23_AE74_1(StgRec *arg0);
void St04_spawn_area_list_26(StgRec *arg0);
void St04_spawn_area_list_29(StgRec *arg0);
void St04_spawn_area_list_2C(StgRec *arg0);
void St04_spawn_area_list_33(StgRec *arg0);
void St04_spawn_area_list_1E_and_run_slot_3(StgRec *arg0);
void St04_spawn_actor_list_24_AE8C_1(StgRec *arg0);
void St04_spawn_area_list_27(StgRec *arg0);
void St04_spawn_area_list_2A(StgRec *arg0);
void St04_spawn_area_list_2D(StgRec *arg0);
void St04_spawn_area_list_34(StgRec *arg0);
void St04_spawn_area_list_1F_and_run_slot_3(StgRec *arg0);
void St04_spawn_area_list_25(StgRec *arg0);
void St04_spawn_area_list_28(StgRec *arg0);
void St04_spawn_area_list_2B(StgRec *arg0);
void St04_spawn_area_list_2E(StgRec *arg0);
void St04_spawn_area_list_35(StgRec *arg0);
void St04_spawn_area_list_38(StgRec *arg0);
void St04_spawn_area_list_39(StgRec *arg0);
s32 St04_flag_1FF_set_with_flags_7E2_7E7(StgRec *h);
s32 Stg_flag_1FF_set(StgRec *h);
extern u32 St04_player_message_scene_phases[];
void Stg_dispatch_f04(StgRec *arg0);
void Stg_step_camera_and_scene_scripts(void);
s32 Pool_class_of_id(u32 arg0);
extern s32 St04_spawned_slot_mask;
extern u32 St04_spawned_slot_actors[];
extern u32 St04_near_actor_handlers[];
void Stg_near_actor_run(ObjHdr *h);
void Stg_near_actor_release(StgRec *arg0);
extern u32 St04_idle_state_handlers[];
void Stg_idle_run(StgRec *arg0);
extern u8 St04_idle_wait_delays[][16];
s32 Stg_near_stand_anim(s32);
void Stg_idle_wait_start(StgRec *arg0);
s32 Stg_near_action_anim(s32);
void Stg_idle_wait(StgRec *arg0);
void Stg_idle_action_end(StgRec *arg0);
void Stg_idle_anim_wait(StgRec *arg0);
extern u32 St04_near_mode1_state_handlers[];
void Stg_near_mode1_run(StgRec *arg0);
void Stg_near_mode1_begin(StgRec *arg0);
extern u8 St04_near_mode1_delays[][16];
extern u8 St04_near_mode1_action_choices[];
s32 Stg_near_walk_anim(u8);
extern u8 St04_near_mode1_turn_delays[];
void Stg_near_mode1_pick(StgRec *arg0);
u8 Stg_player_in_front_box(StgRec *, s32, s32);
void Stg_near_mode1_walk(StgRec *arg0);
void Stg_near_mode1_wait(StgRec *arg0);
s32 func_80031D5C(s32, s32, s32);
void Stg_near_mode1_turn_around(StgRec *arg0);
void Stg_near_mode1_leg_end_turn(StgRec *arg0);
void Stg_near_mode1_action_start(StgRec *arg0);
void Stg_near_mode1_action_wait(StgRec *arg0);
void Stg_near_mode1_turn_home(StgRec *arg0);
void Stg_near_mode1_blocked_wait(StgRec *arg0);
void Stg_near_mode1_anim_wait(StgRec *arg0);
extern u32 St04_near_mode2_state_handlers[];
void Stg_near_mode2_run(StgRec *arg0);
void Stg_near_mode2_begin(StgRec *arg0);
extern u8 St04_near_mode2_delays[][16];
extern u8 St04_near_mode2_action_choices[];
void Stg_near_mode2_pick(StgRec *arg0);
void Stg_near_mode2_wait(StgRec *arg0);
void Stg_near_mode2_turn_around(StgRec *arg0);
void Stg_near_mode2_blocked_wait(StgRec *arg0);
extern u32 St04_wander_state_handlers[];
void Stg_wander_run(StgRec *arg0);
void Stg_wander_init(StgRec *arg0);
void Stg_wander_wait(StgRec *arg0);
void Stg_wander_circle(StgRec *arg0);
void Stg_wander_turn(StgRec *arg0);
void Stg_wander_turn_away(StgRec *arg0);
extern u32 St04_near_mode4_step_handlers[];
void Stg_near_mode4_run(StgRec *arg0);
void func_80063BC8(s32, s32, s32, s32);
void Stg_near_mode4_face_begin(StgRec *arg0);
extern u32 D_80098A58;
extern s8 D_800987B0[];
void Stg_near_mode4_face_track(StgRec *arg0);
void Stg_near_mode4_face_anim_wait(StgRec *arg0);
u8 Stg_near_face_skip_turn_back(StgRec *);
void Stg_near_mode4_face_end(StgRec *arg0);
extern u32 St04_near_mode5_step_handlers[];
void Stg_near_mode5_run(StgRec *arg0);
void Stg_near_mode5_face_begin(StgRec *arg0);
void Stg_near_mode5_face_track(StgRec *arg0);
void Stg_near_mode5_face_end(StgRec *arg0);
extern u32 St04_near_mode6_step_handlers[];
void Stg_near_mode6_run(StgRec *arg0);
void Stg_near_mode6_begin(StgRec *arg0);
void Stg_near_mode6_behind_wait(StgRec *arg0);
void Stg_near_mode6_behind_end(StgRec *arg0);
extern u32 St04_near_mode7_step_handlers[];
void Stg_near_mode7_run(StgRec *arg0);
u32 func_8003A13C(void);
void Stg_near_mode7_request_post(StgRec *arg0);
s32 Camera_move_end_scene_restore(void);
void Stg_near_mode7_face_track(StgRec *arg0);
void Stg_near_mode7_play_wait(StgRec *arg0);
extern u8 D_800B51B9;
extern u8 D_800B51BA;
void Stg_near_mode7_face_end(StgRec *arg0);
extern u32 St04_near_mode8_step_handlers[];
void Stg_near_mode8_run(StgRec *arg0);
void Stg_near_mode8_face_begin(StgRec *arg0);
void Stg_near_mode8_face_track(StgRec *arg0);
void Stg_near_mode8_face_end(StgRec *arg0);
extern u32 D_800B5334;
void Stg_near_selected_mode_set(StgRec *arg0);
extern u8 St04_near_walk_speeds[];
extern u32 St04_scene_mark_walker_handlers[];
void St04_dispatch_scene_mark_walker(ObjHdr *h);
void func_8002C8CC(u8 *actor, s32 flags8, s32 div64, s32 top2);
void func_800322A8(u8 *arg0, s32 arg1, s32 arg2);
void func_80032488(void *rec);
void func_80051B68(u8 *, s32, s32, u32);
extern u32 St04_scene_mark_walker_mode_handlers[];
void St04_step_scene_mark_walker(StgRec *arg0);
void St04_defer_record_3C0_free_4E08(StgRec *arg0);
extern u32 St04_watcher_handlers[];
void St04_dispatch_watcher(ObjHdr *h);
void St04_defer_record_3C0_free_5794(StgRec *arg0);
extern u32 St04_actor_action_substate_handlers[];
s32 St04_start_face_player_message_when_bound(StgRec *arg0);
void St04_step_actor_action_dispatch_reset(StgRec *arg0);
void St04_defer_record_3C0_free_6BCC(StgRec *arg0);
void St04_step_countdown_flag(StgRec *arg0);
void St04_step_anim_chain_10_11_17(StgRec *arg0);
extern u32 St04_waypoint_actor_handlers[];
void Stg_waypoint_actor_run(ObjHdr *obj);
typedef struct {
    u8 b[8];
} Bytes8; /* unaligned-capable 8-byte copy unit */
extern u32 St04_route_phase_mode_handlers[];
void Stg_run_route_phase(StgRec *arg0);
void St04_defer_record_10C_free_7F60(StgRec *arg0);
extern u32 St04_tile_cube_handlers[];
void Stg_dispatch_tile_cube_state(ObjHdr *arg0);
void Stg_idle_tile_cube_5(StgRec *arg0);
void Stg_idle_tile_cube_6(StgRec *arg0);
extern u32 St04_award_a_handlers[];
void Stg_award_a_run(ObjHdr *arg0);
extern u32 St04_award_a_subtype_handlers[];
void Stg_award_a_update(StgRec *arg0);
void Pool_defer_classE0_free(u8 *);
void Stg_award_a_end(StgRec *arg0);
extern u32 St04_award_a_mode_handlers[];
void Stg_award_a_state_run(StgRec *arg0);
extern s16 St04_award_a_roll_angles[8];

/* Step handler (a state machine on the byte `state`, cases 0 to 3 fall through to the next) of a turning object: state 0 starts
 * the sound 0x13C at its position unless f0D is 1, and sets the target heading f0F to f0B + 0x10 (one eighth of a turn, 6 bits);
 * state 1 does nothing but step on; state 2 turns f0B a step at a time (rebuilding the matrix at 0x18 as Stg_award_a_part_pose does)
 * until it reaches f0F, then steps on after one more pass; state 3 posts f0E through func_80063BC8 when f0D is 1 and f0E is
 * not -1; state 4 waits for bit 27 of D_80098A58 to clear, then resets f09, the state and the word at 0x48. */
void Stg_award_a_turn(StgRec *obj) {
    MATRIX *rot;
    s32 idx;

    switch (obj->state) {
    case 0:
        if (obj->f0D != 1) {
            func_8001A050(0x13C, &obj->f38);
        }
        obj->f0F = (obj->f0B + 0x10) & 0x3F;
        obj->state++;
    case 1:
        obj->state = obj->state + 1;
    case 2:
        if ((s8)obj->f0F != obj->f0B) {
            STG_SET_HALF_PAIR(obj->pos.z, obj->pos.w, 0x1000, 0);
            *(u32 *)((u8 *)obj + 0x1C) = 0; /* PS1-layout */
            *(u32 *)((u8 *)obj + 0x20) = 0x1000; /* PS1-layout */
            *(u32 *)((u8 *)obj + 0x24) = 0; /* PS1-layout */
            *(u32 *)((u8 *)obj + 0x28) = 0x1000; /* PS1-layout */
            *(u32 *)((u8 *)obj + 0x2C) = 0; /* PS1-layout */
            *(u32 *)((u8 *)obj + 0x30) = 0; /* PS1-layout */
            *(u32 *)((u8 *)obj + 0x34) = 0; /* PS1-layout */
            idx = obj->f0B & 7;
            rot = (MATRIX *)((u8 *)obj + 0x18); /* PS1-layout */
            RotMatrixZ(St04_award_a_roll_angles[idx] >> 2, rot);
            RotMatrixY((u32)obj->f0B << 6, rot);
            obj->f0B = (obj->f0B + 1) & 0x3F;
        } else if (obj->state == 2) {
            obj->state = obj->state + 1;
        }
        break;
    case 3:
        if (obj->f0D == 1 && (s8)obj->f0E != -1) {
            func_80063BC8((s32)PS1_A(&obj->f38), 2, 0, (s8)obj->f0E);
        }
        obj->state = obj->state + 1;
        break;
    case 4:
        if (!(D_80098A58 & 0x08000000)) {
            obj->f09 = 0;
            obj->state = 0;
            STG_SET_HALF_PAIR(obj->vel_z, obj->f4A, 0, 0);
        }
        break;
    }
}

u8 *Pool_take_classE0_object(void);
void func_8002F9C4(u8 *arg0, u8 *arg1);
/* Spawns a child record from Pool_take_classE0_object(): it copies rec's f00/f02 and f38 (raised by 0x50),
 * links back to rec through the word at +0x44 and starts at state 2. rec then moves to state 1,
 * resets its matrix at +0x18 to the identity and turns it about Y by (s8)f0F * 64.
 * Nothing happens when no record is free. */
void Stg_award_a_part_spawn(StgRec *parent) {
    StgRec *child;

    child = (StgRec *)Pool_take_classE0_object();
    if (child != NULL) {
        /* Carry Q1: allocator-returned child may alias parent; asm reads f00 before
         * its independent child f03 store, so this direct assignment goes first. */
        child->f00 = parent->f00;
        child->f03 = 2;
        child->f02 = parent->f02;
        child->f38 = parent->f38;
        child->f38.y = parent->f38.y - 0x50;
        child->f09 = 0;
        child->f0B = 0;
        STG_SET_HALF_PAIR_WORD(child->vel_x, child->vel_y, PS1_A(parent));
        func_8002F9C4((u8 *)child, &child->f03);
        parent->f03 = 1;
        func_8002F9C4((u8 *)parent, &parent->f03);
        STG_SET_HALF_PAIR(parent->pos.z, parent->pos.w, 0x1000, 0);
        parent->f1C = 0;
        parent->f20 = 0x1000;
        parent->f24 = 0;
        parent->f28 = 0x1000;
        parent->f2C = 0;
        parent->f30 = 0;
        parent->f34 = 0;
        /* NEEDED (formlint): removing (s8) changes 1 line, 216 -> 216 B. */
        RotMatrixY((s8)parent->f0F * 64, (MATRIX *)((u8 *)parent + 0x18)); /* PS1-layout: matrix view at +0x18 (8 words), libgte call */
        parent->f09 = 0;
    }
}


/* Rebuilds the object's matrix at 0x18: identity, rolled by the table angle of f0B & 7 (quarter units), then turned by f0B * 64 around Y. */
void Stg_award_a_part_pose(StgRec *obj) {
    /* raw word stores for the identity matrix, as in the original (sw of 0x1000 / 0): typed halfword stores would emit sh stores */
    STG_SET_HALF_PAIR(obj->pos.z, obj->pos.w, 0x1000, 0);
    *(u32 *)((u8 *)obj + 0x1C) = 0; /* PS1-layout */
    *(u32 *)((u8 *)obj + 0x20) = 0x1000; /* PS1-layout */
    *(u32 *)((u8 *)obj + 0x24) = 0; /* PS1-layout */
    *(u32 *)((u8 *)obj + 0x28) = 0x1000; /* PS1-layout */
    *(u32 *)((u8 *)obj + 0x2C) = 0; /* PS1-layout */
    *(u32 *)((u8 *)obj + 0x30) = 0; /* PS1-layout */
    *(u32 *)((u8 *)obj + 0x34) = 0; /* PS1-layout */
    RotMatrixZ(St04_award_a_roll_angles[obj->f0B & 7] >> 2, (MATRIX *)((u8 *)obj + 0x18)); /* PS1-layout */
    RotMatrixY((u32)obj->f0B << 6, (MATRIX *)((u8 *)obj + 0x18)); /* PS1-layout */
}

void Stg_award_a_burst_spawn(StgRec *arg0);

/* Step of a pickup rising out of its holder (st0d's Stg_award_a_part_move): the holder record is at 0x44. Step 0 starts the 16.16
 * height at 0x48 from f38.y with an upward speed 0x200000 at 0x4C; step 1 lets the holder know (Stg_award_a_burst_spawn) when its
 * f0C word says 0x1001xx; step 2 moves the pickup up under gravity (0x40000 per frame) while spinning it (matrix at 0x18: Z
 * tilt from St04_award_a_roll_angles by the holder's heading, Y by f0F) until it falls below the holder's top (f38.y - 0x50), when the
 * holder is reset to state 1 with a fresh matrix of its own heading and this record is freed (Pool_defer_classE0_free). */
void Stg_award_a_part_move(StgRec *obj) {
    StgRec *holder = PS1_P(StgRec, *(u32 *)((u8 *)obj + 0x44)); /* PS1-layout: the holder record's address at 0x44 */
    s32 top;
    /* NEEDED (formlint): local `y`: u16 -> u32: 15 differing lines, size 504 -> 496 B. */
    /* NEEDED (formlint): local `y`: u16 -> s32: 15 differing lines, size 504 -> 496 B. */
    u16 y; /* the new height's halfword, kept narrow: a u32 or s32 local changes 15 lines (8 bytes shorter) */

    switch (obj->f09) {
    case 0:
        STG_SET_HALF_PAIR(obj->accel_x, obj->accel_y, 0, 0x20);
        obj->f09 = 1;
        *(s32 *)((u8 *)obj + 0x48) = (s32)((u32)obj->f38.y << 0x10); /* PS1-layout: the 16.16 height at 0x48 */
        /* fallthrough */
    case 1:
        if ((*(u32 *)((u8 *)holder + 0xC) & 0xFFFF00) == 0x100100) { /* PS1-layout: the word over f0C..f0F */
            Stg_award_a_burst_spawn(holder);
        }
        obj->f09 = obj->f09 + 1;
        /* fallthrough */
    case 2:
        /* NEEDED (formlint): cast `(s16)` removed: 17 differing lines, size 504 -> 496 B. */
        top = (s16)(holder->f38.y - 0x50); /* the halfword wrap of the subtraction is kept: without the cast 17 lines change */
        *(s32 *)((u8 *)obj + 0x48) = *(s32 *)((u8 *)obj + 0x48) - *(s32 *)((u8 *)obj + 0x4C); /* PS1-layout: height and speed words */
        y = obj->f4A;
        obj->f38.y = y;
        *(s32 *)((u8 *)obj + 0x4C) = *(s32 *)((u8 *)obj + 0x4C) + 0xFFFC0000; /* PS1-layout: the speed word */
        /* NEEDED (formlint): cast `(s16)` removed (expression): 15 differing lines, size 504 -> 496 B. */
        if (top < (s16)y) {
            holder->f03 = 0;
            holder->f08 = 1;
            holder->f09 = 0;
            STG_SET_HALF_PAIR(holder->vel_z, holder->f4A, 0, 0);
            STG_SET_HALF_PAIR(holder->accel_x, holder->accel_y, 0, 0);
            func_8002F9C4((u8 *)holder, (u8 *)holder + 3); /* PS1-layout: the record and its byte at 3 */
            /* identity matrix written word by word, as the original does */
            STG_SET_HALF_PAIR(holder->pos.z, holder->pos.w, 0x1000, 0);
            *(u32 *)((u8 *)holder + 0x1C) = 0; /* PS1-layout */
            *(u32 *)((u8 *)holder + 0x20) = 0x1000; /* PS1-layout */
            *(u32 *)((u8 *)holder + 0x24) = 0; /* PS1-layout */
            *(u32 *)((u8 *)holder + 0x28) = 0x1000; /* PS1-layout */
            *(u32 *)((u8 *)holder + 0x2C) = 0; /* PS1-layout */
            *(u32 *)((u8 *)holder + 0x30) = 0; /* PS1-layout */
            *(u32 *)((u8 *)holder + 0x34) = 0; /* PS1-layout */
            RotMatrixX(0, (MATRIX *)((u8 *)holder + 0x18)); /* PS1-layout */
            RotMatrixY((u32)holder->f0B << 6, (MATRIX *)((u8 *)holder + 0x18)); /* PS1-layout */
            RotMatrixZ(0, (MATRIX *)((u8 *)holder + 0x18)); /* PS1-layout */
            Pool_defer_classE0_free((u8 *)obj);
            return;
        }
        STG_SET_HALF_PAIR(obj->pos.z, obj->pos.w, 0x1000, 0);
        *(u32 *)((u8 *)obj + 0x1C) = 0; /* PS1-layout */
        *(u32 *)((u8 *)obj + 0x20) = 0x1000; /* PS1-layout */
        *(u32 *)((u8 *)obj + 0x24) = 0; /* PS1-layout */
        *(u32 *)((u8 *)obj + 0x28) = 0x1000; /* PS1-layout */
        *(u32 *)((u8 *)obj + 0x2C) = 0; /* PS1-layout */
        *(u32 *)((u8 *)obj + 0x30) = 0; /* PS1-layout */
        *(u32 *)((u8 *)obj + 0x34) = 0; /* PS1-layout */
        RotMatrixZ(St04_award_a_roll_angles[holder->f0B & 7], (MATRIX *)((u8 *)obj + 0x18)); /* PS1-layout */
        RotMatrixY((s32)((u32)(s8)obj->f0F << 6), (MATRIX *)((u8 *)obj + 0x18)); /* PS1-layout */
        holder->f0B = holder->f0B + 1;
        return;
    }
}

/* Returns 1 when the word at +0xC & 0xFFFF00 is not 0x100100, the word at +0x44 is 0 or its Sce_flag_test is non-zero, Sce_flag_test(f0C + 0x400) is zero and f0E is not -1; else 0. */
s32 Stg_award_a_ready(StgRec *obj) {
    u32 event_flag;

    event_flag = *(u32 *)((u8 *)obj + 0x44) /* PS1-layout */;
    if ((*(u32 *)((u8 *)obj + 0xC) /* PS1-layout */ & 0xFFFF00) != 0x100100) {
        if (event_flag == 0 || Sce_flag_test(event_flag) != 0) {
            if (Sce_flag_test((s8)obj->f0C + 0x400) == 0) {
                /* NEEDED (formlint): cast `(s8)` removed (expression): 3 differing lines, size 136 -> 128 B. */
                if ((s8)obj->f0E != -1) {
                    return 1;
                }
            }
        }
    }
    return 0;
}

u8 *Pool_take_class20_actor(void);
/* Three times (i = 0..2): a record from Pool_take_class20_actor; if non-null: f00 = 1, f02 = 0x10, f04 = 1, pos = obj's f38, f56 = i * 0x600, f1C/f20/f24 = pos.x/y/z << 16. */
void Stg_award_a_burst_spawn(StgRec *obj) {
    s32 spawn_index;
    StgRec *child;

    spawn_index = 0;
    do {
        child = (StgRec *)Pool_take_class20_actor();
        if (child != NULL) {
            child->f00 = 1;
            child->f02 = 0x10;
            child->f04 = 1;
            child->pos = obj->f38;
            /* NEEDED (formlint): mask `& 0xFF` removed (expression): 36 differing lines, size 200 -> 196 B. */
            child->f56 = (spawn_index & 0xFF) * 0x600;
            child->f1C = (s32)((u32)child->pos.x << 16);
            child->f20 = (s32)((u32)child->pos.y << 16);
            child->f24 = (s32)((u32)child->pos.z << 16);
        }
        spawn_index += 1;
    /* NEEDED (formlint): mask `& 0xFF` removed (expression): 2 differing lines, size 200 -> 196 B. */
    } while ((u32) (spawn_index & 0xFF) < 3U);
}

extern u32 St04_award_b_handlers[];

/* func_80051B68(rec, 7, 0, 0); calls St04_award_b_handlers[f08]; copies 8 bytes from +0x38 with y -= 0x2D; func_800341BC(tmp, 0x32, 0, 0x8000, f01, rec + 0x48, 0x04000000, 0, 0x80); clears the word at +0x48. */
void Stg_award_b_update(ObjHdr *h) {
    StgRec *obj = (StgRec *)h;
    union {
        StgPos p;
        Bytes8 b;
    } tmp;

    func_80051B68((u8 *)obj, 7, 0, 0);
    PS1_FN(StgFn, St04_award_b_handlers[obj->f08])(obj);
    tmp.b = *(Bytes8 *)((u8 *)obj + 0x38); /* PS1-layout: the position at 0x38 and the 2 bytes after it */
    tmp.p.y -= 0x2D;
    /* PS1-layout: record views use the explicit byte offsets below. */
    func_800341BC((u8 *)&tmp, 0x32, 0, 0x8000, *(u8 *)((u8 *)obj + 1), (u8 *)obj + 0x48, 0x04000000, 0, 0x80);
    /* PS1-layout: record views use the explicit byte offsets below. */
    STG_SET_HALF_PAIR(obj->vel_z, obj->f4A, 0, 0);
}

extern u8 St04_award_b_reach_box[];

/* Starts the object: moves the halfword at 0x3E into the word at 0x44, marks f00 with 6, registers it, sets its matrix at 0x18 to an identity turned by f0F * 0x400 around Y, grey colour, the data at St04_award_b_reach_box and advances f08. */
void Stg_award_b_init(StgRec *obj) {
    s32 saved;
    /* unused frame slot shared with the sibling functions Stg_award_a_init (in this unit): the same 40 B frame, registers saved at sp+32/36, unused local area sp+16..31 */
    s32 pad[4]; /* unused: the original's frame is 16 bytes larger (0x28, not 0x18) */

    obj->f00 |= 6; /* written first: its byte is read before the 0x3E halfword in the original */
    saved = *(s16 *)((u8 *)obj + 0x3E); /* PS1-layout */
    *(s16 *)((u8 *)obj + 0x3E) = 0; /* PS1-layout */
    *(s32 *)((u8 *)obj + 0x44) = saved; /* PS1-layout */
    func_8002F9C4((u8 *)obj, (u8 *)obj + 3); /* PS1-layout */
    /* raw word stores for the identity matrix, as in the original (sw of 0x1000 / 0): typed halfword stores would emit sh stores */
    STG_SET_HALF_PAIR(obj->pos.z, obj->pos.w, 0x1000, 0);
    *(u32 *)((u8 *)obj + 0x1C) = 0; /* PS1-layout */
    *(u32 *)((u8 *)obj + 0x20) = 0x1000; /* PS1-layout */
    *(u32 *)((u8 *)obj + 0x24) = 0; /* PS1-layout */
    *(u32 *)((u8 *)obj + 0x28) = 0x1000; /* PS1-layout */
    *(u32 *)((u8 *)obj + 0x2C) = 0; /* PS1-layout */
    *(u32 *)((u8 *)obj + 0x30) = 0; /* PS1-layout */
    *(u32 *)((u8 *)obj + 0x34) = 0; /* PS1-layout */
    RotMatrixY((u32)(s32)(s8)obj->f0F << 0xA, (MATRIX *)((u8 *)obj + 0x18) /* PS1-layout */);
    obj->f40 = 0x808080;
    obj->f10 = (s32)PS1_A(St04_award_b_reach_box);
    STG_SET_HALF_PAIR(obj->vel_z, obj->f4A, 0, 0);
    STG_SET_HALF_PAIR(obj->accel_x, obj->accel_y, 0, 0);
    obj->f08++;
}

/* PS1-layout: the word at +0x48 spans f48 and f4A */
#define W48(r) (*(s32 *)((u8 *)(r) + 0x48))
/* Adds 1 to f08 when the word D_800B5334 equals the record's own address. Then, in either case,
 * sets f08 = 3 when the signed word at +0x48 is negative. */
void Stg_award_b_wait(StgRec *obj) {
    if (D_800B5334 == PS1_A(obj)) {
        obj->f08 = obj->f08 + 1;
    }
    if (W48(obj) < 0) {
        obj->f08 = 3;
    }
}

s32 func_80042238(u8 *rec);
void func_80042314(u8 *rec);
void Moji_start_row_message(s32 kind, u32 mode, u32 arg, s32 slot);
s32 Stg_award_b_ready(StgRec *arg0);

/* Pickup collection step (st05's Stg_award_b_give): step 0 waits for func_80042238 on the player, then puts the player in kind 3 (f448
 * 0x30, the word at 0xC cleared); step 1 opens the item message (Moji_start_row_message: a money amount when f0D has bit 7, else the item
 * byte f0E, else mode 2) and sets flag 0x400 + f0C, or posts f0E through func_80063BC8 when f0D is 0; step 2 waits for bit 27 of
 * D_80098A58 to clear, releases the player (func_80042314, f184 cleared, flag 2) and restarts the record at state 1. */
void Stg_award_b_give(StgRec *obj) {
    PL_WORK *pl = (PL_WORK *)D_800B51B0;
    /* NEEDED (formlint): local `v`: s8 -> s32: 25 differing lines, size 492 -> 488 B. */
    s8 v; /* signed byte as the original loads it; an s32 changes 25 lines (4 bytes shorter) */
    s32 n;
    s32 scaled;

    switch (obj->f09) {
    case 0:
        if (func_80042238((u8 *)pl) != 0) {
            pl->kind = 3;
            pl->f09 = 0;
            pl->f448 = 0x30;
            STG_SET_BYTE_QUAD(pl->f0C, pl->f0D, pl->f0E, pl->f0F, 0, 0, 0, 0);
            obj->f09 = obj->f09 + 1;
        }
        break;
    case 1:
        /* the & 0xFF on the returned byte is kept: without it 11 lines change (4 bytes shorter) */
        /* NEEDED (formlint): mask `& 0xFF` removed: 11 differing lines, size 492 -> 488 B. */
        if (Stg_award_b_ready(obj) & 0xFF) {
            v = obj->f0D;
            if (v == 0) {
                /* NEEDED (formlint): cast `(s8)` removed (expression): 1 differing line. */
                func_80063BC8((s32)PS1_A(&obj->f38), 2, 0, (s8)obj->f0E);
            } else if (v != 1) {
                if (v & 0x80) {
                    n = ((u32)(v & 0x7F) << 8) | obj->f0E;
                    scaled = n * 10; /* a separate statement: (n * 10) / 10 in one expression folds to n */
                    Moji_start_row_message(1, 1, scaled / 10, 0);
                    func_8001DA8C(obj->f0C + 0x400);
                /* NEEDED (formlint): cast `(s8)` removed (expression): 51 differing lines, size 492 -> 472 B. */
                } else if ((s8)obj->f0E != -1) {
                    Moji_start_row_message(1, 0, obj->f0E, 0);
                    func_8001DA8C(obj->f0C + 0x400);
                } else {
                    Moji_start_row_message(1, 2, 0, 0);
                }
            }
        } else {
            Moji_start_row_message(1, 2, 0, 0);
        }
        obj->f09 = obj->f09 + 1;
        break;
    case 2:
        if (!(D_80098A58 & 0x08000000)) {
            func_80042314((u8 *)pl);
            pl->f184 = 0;
            pl->f00 |= 2;
            obj->f08 = 1;
            obj->f09 = 0;
        }
        break;
    }
}

/* Allocates a record with func_80031618; if non-null: f00 = 5, f02 = 0x80, f03 = 0x41, f38 = this f38 with y - 0x28, and then releases this record with Pool_defer_classE0_free. When the allocation fails (null), nothing happens and this record stays in place. */
void Stg_award_b_end(StgRec *obj) {
    StgRec *p = (StgRec *)func_80031618();

    if (p != 0) {
        p->f00 = 5;
        p->f02 = 0x80;
        p->f03 = 0x41;
        p->f38 = obj->f38;
        p->f38.y = obj->f38.y - 0x28;
        Pool_defer_classE0_free((u8 *)obj);
    }
}

/* Can obj act: its flag word f44 (if set) tests true, its scene flag 0x400 + f0C is clear and f0E is not -1. */
s32 Stg_award_b_ready(StgRec *obj) {
    u32 flag;

    flag = *(u32 *)((u8 *)obj + 0x44) /* PS1-layout */;
    if (flag == 0 || Sce_flag_test(flag) != 0) {
        if (Sce_flag_test(obj->f0C + 0x400) == 0) {
            /* NEEDED (formlint): cast `(s8)` removed (expression): 5 differing lines, size 108 -> 92 B. */
            if ((s8)obj->f0E != -1) {
                return 1;
            }
        }
    }
    return 0;
}

extern u32 St04_held_player_message_music_handlers[];

/* Runs the state handler of a stage record: calls the function that the table St04_held_player_message_music_handlers holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void St04_dispatch_held_player_message_music(ObjHdr *hdr) {
    StgRec *obj = (StgRec *)hdr;
    PS1_FN(StgFn, St04_held_player_message_music_handlers[obj->f08])(obj);
}

/* f08 = 1. */
/* Sets the mode byte f08 to 1. */
void Stg_set_mode_1(StgRec *obj) {
    obj->f08 = 1;
}

extern u8 D_800987B5;
extern u8 St04_request_selections[];

/* When D_800987B0[0] != 0 and D_800987B5 < 0x10: f0C = St04_request_selections[D_800987B5]; if that is non-zero: f08 = 2, f09 = 0, f0F = 0. */
void St04_read_request_selection(StgRec *obj) {
    u32 selection;

    if ((D_800987B0[0] != 0) && (D_800987B5 < 0x10U)) {
        selection = St04_request_selections[D_800987B5];
        obj->f0C = selection;
        if (selection != 0) {
            obj->f08 = 2;
            obj->f09 = 0;
            obj->f0F = 0;
        }
    }
}
