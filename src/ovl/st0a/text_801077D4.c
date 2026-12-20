#include "common.h"
#include "ps1ptr.h"
#include "psyq/libgte.h"
#include "stgturn.h"
#include "stgmove.h"
#include "ovl/stgrec.h"
#include "objhdr.h"
#include "psyq/libc.h"
#include "memmap.h"
#include "scene.h"
#include "playerpos.h"
#include "plwork.h"
#include "actoranim.h"
#include "nearobj.h"
#include "actorhelpers.h"
#include "stgqueue.h"
void Stg_dispatch_fading_particle_state(StgRec *);
void Stg_particle_emitter_step(StgRec *);
void Stg_particle_fade_step(StgRec *);
void Stg_leash_obj_hover(StgRec *);
s16 Stg_near_move_speed(StgRec *, s32);
void Moji_work_stop_all(void);
s32 Moji_start_stage_message(s32, s32);
extern s8 Game_work;
void St0a_woods_boss_release(StgRec *arg0);
void Pool_release_small_effect(u8 *arg0);
void Pool_defer_class60_free(u8 *arg0);
void Pool_defer_class20_free(u8 *arg0);
extern u8 St0a_pool_20_handler_rows[];
extern u8 St0a_pool_40_handler_rows[];
extern u8 St0a_pool_60_handlers[];
extern u8 St0a_effect_kind_handlers[];
extern u8 St0a_pool_C0_handlers[];
extern u8 St0a_pool_E0_handlers[];
void Stg_install_kind_handlers(void);
void Scene_clear_spawned_actor_tracking(void);
void Scene_apply_area_lock_rows(u8 *arg0, u8 *arg1);
extern s32 D_800989FC;
extern s32 St0a_area_lock_ids;
extern s32 St0a_area_lock_flag_rows;
extern s8 D_800C1B62[];
void St0a_setup_area_locks(void);
extern s8 D_800C1B61[];
extern u32 St0a_area_handler_rows[];
extern u8 D_800989F8[];
void Stg_area_row_handler_run(void);
void St0a_idle_area_row_0(StgRec *arg0);
void Scene_spawn_list(void *);
s32 Sce_flag_test(u32 arg0);
void Scene_update_paired_slot_flags(s32 arg0, s32 arg1, s32 arg2);
u8 *Pool_take_classC0_object(void);
extern u8 St0a_area_1_entry_0_spawn_list[];
void St0a_step_woods_entry_flags(StgRec *arg0);
void St0a_idle_area_row_2(StgRec *arg0);
void St0a_idle_area_row_3(StgRec *arg0);
void St0a_idle_area_row_4(StgRec *arg0);
void St0a_idle_area_row_5(StgRec *arg0);
extern u8 St0a_areas_6_to_7_entry_0_spawn_list[];
void St0a_spawn_list_set_FF_4AF4_0(StgRec *arg0);
extern u8 St0a_area_8_entry_0_spawn_list[];
void St0a_spawn_list_set_FF_4AF8_0(StgRec *arg0);
extern u8 St0a_area_9_entry_0_spawn_list[];
void St0a_spawn_list_set_FF_4AFC_0(StgRec *arg0);
extern u8 St0a_area_10_entry_0_spawn_list[];
void St0a_spawn_list_set_FF_4B00_0(StgRec *arg0);
extern u32 St0a_cd_0A_scene_phases[];
void Stg_dispatch_f04(StgRec *arg0);
s32 Cd_is_reading(void);
s32 Scene_check_skip_request(void);
void Camera_step_scene_script(void);
void Scene_step_script_record(void);
void Scene_reset_script_counters(void);
extern u32 D_800BC7F0;
extern u8 St0a_cd_0A_scene_after_load_camera_commands[];
extern u8 St0a_cd_0A_scene_after_load_cues[];
void St0a_step_skippable_scene_after_cd_0A(StgRec *arg0);
void Cd_enqueue_2(s32, s32, s32);
void Sound_queue_command(u16, s32, s32);
void Fog_first_setup(void);
void Camera_reset_to_player(void);
void Camera_reset_behind_player(void);
void Actor_work_clear(u8 *);
s32 Stg_spawn_woods_boss(void);
void Pool_defer_class40_free(u8 *);
extern u8 D_80098788;
extern s8 D_800A395C;
extern s16 D_800AD146;
extern s8 Player_work_kind;
extern u8 D_800B526D;
extern s32 Player_work_saved_fix;
extern s32 D_800B55DC;
extern s32 D_800B55E0;
extern s16 Player_work_saved_pos;
extern s16 D_800B55EA;
extern s16 D_800B55EC;
extern s16 Player_work_saved_rot;
extern s16 D_800B55F2;
extern s16 D_800B55F4;
extern u8 D_800B51B9;
extern s8 D_800B55F8;
extern u32 D_80098A58;
void Stg_finish_woods_entry_scene(StgRec *arg0);
void St0a_idle_placement_cue_0(StgRec *arg0);
void St0a_idle_placement_cue_1(StgRec *arg0);
void St0a_idle_placement_cue_2(StgRec *arg0);
void St0a_cue_place_actor_xz_heading_500(StgRec *arg0);
void St0a_cue_place_actor_xz_1A00_heading_500(StgRec *arg0);
void St0a_cue_place_actor_heading_900(StgRec *arg0);
void St0a_idle_placement_cue_6(StgRec *arg0);
void St0a_idle_placement_cue_7(StgRec *arg0);
extern u32 St0a_cd_09_scene_phases[];
void Stg_dispatch_f04_b(StgRec *arg0);
void Hud_rows_clear(void);
extern u8 St0a_cd_09_scene_after_load_camera_commands[];
extern u8 St0a_cd_09_scene_after_load_cues[];
void St0a_step_skippable_scene_after_cd_09(StgRec *arg0);
void Pool_apply_flags(s32 a, s32 b);
void Screen_fx_stop(s32 arg0);
void Moji_stop_slot(s32);
void St0a_step_woods_scene_player_restore(StgRec *arg0);
extern s16 Fade_timer;
void St0a_clear_woods_scene_skip_hold(StgRec *arg0);
u8 *Scene_spawn_record(u8 *arg0);
void Pool_defer_classE0_free(u8 *rec);
extern u8 St0a_cd_09_scene_replacement_spawn_records[];
typedef struct {
    u8 pad0[0x6];
    u8 cue_step;         /* 0x06 */
} StgRecF06;
STATIC_ASSERT(sizeof(StgRecF06) == 0x7, stgrecf06_size);
typedef struct {
    u8 pad0[0x38];
    u32 f38;        /* 0x38, address of an object (PS1_P) */
    u32 f3C;        /* 0x3C, address of an object (PS1_P) */
} StgRecF38;
STATIC_ASSERT(sizeof(StgRecF38) == 0x40, stgrecf38_size);
typedef struct {
    u8 pad0[0x3A];
    u16 f3A;        /* 0x3A */
} StgRecF3A;
STATIC_ASSERT(sizeof(StgRecF3A) == 0x3C, stgrecf3a_size);
void St0a_cue_free_scene_actors_spawn_three(StgRec *arg0);
void St0a_step_scene_player_mode_30_cue(StgRec *arg0);
void St0a_cue_message_28_then_player_mode_81(StgRec *arg0);
typedef void StgU8Fn(u8 *);
extern u32 St0a_hopper_handlers[];
void Stg_run_state_clear_f35C(ObjHdr *arg0);
void Stg_actor_shadow_release(u8 *arg0);
void Table_lookup_entry_stage(u8 *arg0, u8 *arg1);
void Shadow_queue_actor(u8 *actor, s32 flags8, s32 div64, s32 top2);
void St0a_set_woods_actor_anim_9_move_on_scene_5(StgRec *arg0, u8 *arg1, s16 *arg2);
extern u32 St0a_woods_scene_actor_mode_handlers[];
/* The state handlers of St0a_woods_scene_actor_mode_handlers and St0a_woods_partner_mode_handlers take the record, a byte block (the handlers' owner_bytes[7]) and a halfword counter
 * array (the handlers' *counters and counters[1]), which their dispatchers pass on. */
typedef void StgFn3(StgRec *, u8 *, s16 *);
void St0a_step_woods_scene_actor_mode(StgRec *arg0, u8 *arg1, s16 *arg2);
void St0a_set_woods_actor_anim_10_wait_scene_4(StgRec *arg0, u8 *arg1, s16 *arg2);
void Stg_step_woods_actor_approach_and_turn(StgRec *arg0, u8 *arg1, s16 *arg2);
typedef struct {
    u8 pad0[0x110];
    u8 f110;
} StgRecF110;
STATIC_ASSERT(sizeof(StgRecF110) == 0x111, stgrecf110_size);
void St0a_step_woods_actor_timed_pause(StgRec *arg0, u8 *arg1, s16 *arg2);
void St0a_step_woods_actor_backstep_handoff(StgRec *arg0, u8 *arg1, s16 *arg2);
extern u32 St0a_woods_partner_mode_handlers[];
void St0a_step_woods_partner_mode(StgRec *arg0, u8 *arg1, s16 *arg2);
extern u32 St0a_servbot_handlers[];
void St0a_servbot_obj_call(ObjHdr *arg0);
void St0a_defer_record_3C0_free_43B8(u8 *arg0);
void Stg_advance_from_state_0_clear_fAC(StgRec *arg0);
extern u32 St0a_near_actor_handlers[];
void Stg_near_actor_run(ObjHdr *arg0);
void Stg_near_actor_release(StgRec *arg0);
extern u32 St0a_idle_state_handlers[];
void Stg_idle_run(StgRec *arg0);
extern u8 St0a_idle_wait_delays[][16];
s32 Stg_near_stand_anim(s32);
void Stg_idle_wait_start(StgRec *arg0);
s32 Stg_near_action_anim(s32);
void Stg_idle_wait(StgRec *arg0);
void Stg_idle_action_end(StgRec *arg0);
void Stg_idle_anim_wait(StgRec *arg0);
extern u32 St0a_near_mode1_state_handlers[];
void Stg_near_mode1_run(StgRec *arg0);
void Stg_near_mode1_begin(StgRec *arg0);
extern u8 St0a_near_mode1_delays[][16];
extern u8 St0a_near_mode1_action_choices[];
s32 Stg_near_walk_anim(u8);
extern u8 St0a_near_mode1_turn_delays[];
void Stg_near_mode1_pick(StgRec *arg0);
u8 Stg_player_in_front_box(StgRec *, s32, s32);
void Stg_near_mode1_walk(StgRec *arg0);
void Stg_near_mode1_wait(StgRec *arg0);
s32 Bearing_step_toward_angle(s32, s32, s32);
void Stg_near_mode1_turn_around(StgRec *arg0);
void Stg_near_mode1_leg_end_turn(StgRec *arg0);
void Stg_near_mode1_action_start(StgRec *arg0);
void Stg_near_mode1_action_wait(StgRec *arg0);
void Stg_near_mode1_turn_home(StgRec *arg0);
void Stg_near_mode1_blocked_wait(StgRec *arg0);
void Stg_near_mode1_anim_wait(StgRec *arg0);
extern u32 St0a_near_mode2_state_handlers[];
void Stg_near_mode2_run(StgRec *arg0);
void Stg_near_mode2_begin(StgRec *arg0);
extern u8 St0a_near_mode2_delays[][16];
extern u8 St0a_near_mode2_action_choices[];
void Stg_near_mode2_pick(StgRec *arg0);
void Stg_near_mode2_wait(StgRec *arg0);
void Stg_near_mode2_turn_around(StgRec *arg0);
void Stg_near_mode2_blocked_wait(StgRec *arg0);
extern u32 St0a_wander_state_handlers[];
void Stg_wander_run(StgRec *arg0);
void Stg_wander_init(StgRec *arg0);
void Stg_wander_wait(StgRec *arg0);
void Stg_wander_circle(StgRec *arg0);
void Stg_wander_turn(StgRec *arg0);
void Stg_wander_turn_away(StgRec *arg0);
extern u32 St0a_near_mode4_step_handlers[];
void Stg_near_mode4_run(StgRec *arg0);
void Player_post_request(s32, s32, s32, s32);
void Stg_near_mode4_face_begin(StgRec *arg0);
extern s8 D_800987B0[];
void Stg_near_mode4_face_track(StgRec *arg0);
void Stg_near_mode4_face_anim_wait(StgRec *arg0);
u8 Stg_near_face_skip_turn_back(StgRec *);
void Stg_near_mode4_face_end(StgRec *arg0);
extern u32 St0a_near_mode5_step_handlers[];
void Stg_near_mode5_run(StgRec *arg0);
void Stg_near_mode5_face_begin(StgRec *arg0);
void Stg_near_mode5_face_track(StgRec *arg0);
void Stg_near_mode5_face_end(StgRec *arg0);
extern u32 St0a_near_mode6_step_handlers[];
void Stg_near_mode6_run(StgRec *arg0);
void Stg_near_mode6_begin(StgRec *arg0);
void Stg_near_mode6_behind_wait(StgRec *arg0);
void Stg_near_mode6_behind_end(StgRec *arg0);
extern u32 St0a_near_mode7_step_handlers[];
void Stg_near_mode7_run(StgRec *arg0);
u32 Camera_is_blending(void);
void Stg_near_mode7_request_post(StgRec *arg0);
s32 Camera_move_end_scene_restore(void);
void Stg_near_mode7_face_track(StgRec *arg0);
void Stg_near_mode7_play_wait(StgRec *arg0);
extern u8 D_800B51BA;
void Stg_near_mode7_face_end(StgRec *arg0);
extern u32 St0a_near_mode8_step_handlers[];
void Stg_near_mode8_run(StgRec *arg0);
void Stg_near_mode8_face_begin(StgRec *arg0);
void Stg_near_mode8_face_track(StgRec *arg0);
void Stg_near_mode8_face_end(StgRec *arg0);
extern u32 D_800B5334;
void Stg_near_selected_mode_set(StgRec *arg0);
extern u8 St0a_near_walk_speeds[];
void Table_lookup_entry_alt(u8 *rec, u8 *key);
void Actor_anim_select_yaw_pose(u8 *, s32, s32);
void Actor_anim_tick_b(void *);
void Actor_move_by_heading(u8 *, s32, s32, s32);
extern u8 D_800C4C51;
extern s32 D_800C4C58;
void Stg_step_woods_rising_actor(ObjHdr *h);
void Stg_talk_npc_setup(StgRec *);
void Stg_set_slot01_flags(u8 *arg0, u8 arg1);
void Stg_set_slot2_flag(u8 *arg0, u8 arg1);
s32 Stg_npc_move_or_free(StgRec *arg0, u32 *arg1);
void Stg_npc_set_turn_rate(StgRec *arg0, s32 arg1);
void Stg_npc_pick_mode_by_distance(StgRec *arg0);
void Stg_npc_turn_back_after_hits(StgRec *arg0, s32 arg1);

/* The same body as st1b Stg_roaming_npc_step (an actor state handler: 0 setup, 1 turn and settle on the ground, 2 wait, 3 add Bearing_step_yaw(player pos, own pos, f56, f64) to f56, 4 and 5 play
 * animations 4 and 3, 6 hold 0x258 above the ground, 8 turn by Bearing_step_toward_angle). `probe` is the value the probe helper fills in and its consumer reads; its meaning
 * is not read. The actor is unidentified; the name says what the handler does (slot 0 of the NPC handler table, the roaming NPC). */
void Stg_roaming_npc_step(StgRec *actor) {
    u32 probe;
    s32 turn;
    s32 ground_y;
    s32 ground_y2;
    s32 ground_y3;
    s32 turn_8;
    u32 fa4;
    s32 pos_y;
    u8 *sub = (u8 *)actor + 0x348; /* PS1-layout */
    PL_WORK *pl = (PL_WORK *)Player_work;

    switch (actor->f08) {
    case 0:
        Stg_talk_npc_setup(actor);
        Actor_anim_select_yaw_pose((u8 *)actor, 1, 0);
        Stg_set_slot01_flags((u8 *)actor, 0U);
        Stg_set_slot2_flag((u8 *)actor, 1U);
        actor->f08 = 1;
        break;
    case 1:
        actor->rot_x = (actor->rot_x + *(u16 *)(sub + 0x18)) & 0xFFF; /* PS1-layout */
        actor->f56 = (actor->f56 + *(u16 *)(sub + 0x1A)) & 0xFFF; /* PS1-layout */
        actor->rot_z = (actor->rot_z + *(u16 *)(sub + 0x1C)) & 0xFFF; /* PS1-layout */
        if (Stg_npc_move_or_free(actor, &probe) & 0xFF) { /* & 0xFF kept: without it 40 differing lines, 1088 -> 1084 B */
            return;
        }
        ground_y = Record_height_probe((u8 *)actor);
        actor->pos.y = ground_y;
        actor->f20 = (u32)ground_y << 0x10;
        if (probe != 0) {
            Stg_npc_set_turn_rate(actor, probe);
        }
        Stg_npc_pick_mode_by_distance(actor);
        Actor_anim_tick_b(actor);
        if (actor->f09 == 0) {
            actor->f08 = 2;
        } else {
            actor->f09 = actor->f09 - 1;
        }
        break;
    case 2:
        if (actor->f09 == 0xA) {
            Stg_npc_set_turn_rate(actor, 0);
            actor->f08 = 1;
            actor->f09 = rand() & 0x3F;
        }
        Stg_npc_pick_mode_by_distance(actor);
        actor->f09 = actor->f09 + 1;
        break;
    case 3:
        turn = (s16)Bearing_step_yaw((SVECTOR *)&pl->pos, (SVECTOR *)&actor->pos, actor->f56, actor->f64); /* (s16) kept: without it 40 differing lines, 1088 -> 1080 B */
        probe = turn;
        actor->f56 = (actor->f56 + turn) & 0xFFF;
        if (Stg_npc_move_or_free(actor, &probe) & 0xFF) { /* & 0xFF kept: without it 38 differing lines, 1088 -> 1084 B */
            return;
        }
        ground_y2 = Record_height_probe((u8 *)actor);
        actor->pos.y = ground_y2;
        actor->f20 = (u32)ground_y2 << 0x10;
        if (probe != 0) {
            Stg_npc_set_turn_rate(actor, probe);
        }
        Stg_npc_pick_mode_by_distance(actor);
        goto animate;
    case 4:
        fa4 = actor->fA4;
        if (fa4 == 0 || fa4 == 8) {
            Sound_queue_command_at(0x109, &actor->pos);
            Actor_anim_select_yaw_pose((u8 *)actor, 4, 0);
            Stg_set_slot01_flags((u8 *)actor, 1U);
            Stg_set_slot2_flag((u8 *)actor, 1U);
            actor->vel_y = -0x100;
            actor->f74 = 1;
            actor->f08 = actor->f08 + 1;
        } else {
            Actor_anim_tick_b(actor);
        }
        if (Stg_npc_move_or_free(actor, &probe) & 0xFF) { /* & 0xFF kept: without it 36 differing lines, 1088 -> 1084 B */
            return;
        }
        ground_y3 = Record_height_probe((u8 *)actor);
        actor->pos.y = ground_y3;
        actor->f20 = (u32)ground_y3 << 0x10;
        if (probe != 0) {
            Stg_npc_set_turn_rate(actor, probe);
        }
        break;
    case 5:
        if (actor->fA7 < 0) {
            Actor_anim_select_yaw_pose((u8 *)actor, 3, 0);
            Stg_set_slot01_flags((u8 *)actor, 1U);
            Stg_set_slot2_flag((u8 *)actor, 0U);
            actor->f08 = actor->f08 + 1;
        } else {
            Actor_anim_tick_b(actor);
        }
        if (Stg_npc_move_or_free(actor, &probe) & 0xFF) { /* & 0xFF kept: without it 34 differing lines, 1088 -> 1084 B */
            return;
        }
        if (probe != 0) {
            Stg_npc_set_turn_rate(actor, probe);
        }
        break;
    case 6:
        actor->f56 = (actor->f56 + *(u16 *)(sub + 0x1A)) & 0xFFF; /* PS1-layout */
        probe = (s16)Record_height_probe((u8 *)actor) - 0x258; /* (s16) kept: without it 33 differing lines, 1088 -> 1080 B */
        pos_y = actor->pos.y;
        if (probe < (u32)pos_y) {
            actor->vel_y = -0x100;
        } else if ((u32)pos_y < probe) {
            actor->vel_y = 0x40;
        } else {
            actor->vel_y = 0;
        }
        if (Stg_npc_move_or_free(actor, &probe) & 0xFF) { /* & 0xFF kept: without it 30 differing lines, 1088 -> 1084 B */
            return;
        }
        if (probe != 0 || (actor->f09 & 0x3F) == 0) {
            Stg_npc_set_turn_rate(actor, probe);
        }
        Stg_npc_turn_back_after_hits(actor, probe);
        actor->f09 = actor->f09 + 1;
        goto animate;
    case 8:
        turn_8 = Bearing_step_toward_angle(actor->f66, actor->f56, actor->f64);
        probe = turn_8;
        actor->f56 = (actor->f56 + turn_8) & 0xFFF;
        if (turn_8 == 0) {
            actor->f08 = 6;
        }
    animate:
        Actor_anim_tick_b(actor);
        break;
    }
    *(u32 *)sub = 0;
}

void Hit_queue_test(u8 *rec, s32 kind, s32 arg, u32 val);
s32 Stg_talk_npc_wait_select(StgRec *);

/* Per-frame update, state in f08. 0: Stg_talk_npc_setup (record), advance. 1: when Stg_talk_npc_wait_select (record) is nonzero, advance. 2: the signed delta from Bearing_step_yaw (pos, player pos, f56, f64) is added to f56 (& 0xFFF); when the delta's low 16 bits are 0 and Camera_is_blending () is 0: Moji_start_stage_message (0, 0x2A), Actor_anim_select_yaw_pose (record, 8, 0), f09 = 0, advance. 3: when mask 0x08000000 of D_80098A58 is clear: Camera_move_end_scene_restore (), advance. 4: when Camera_is_blending () is 0: mask 0x40 cleared in the player's fBD, mask 2 set in the player's f00, f08 = 1. Every frame ends with Hit_queue_test (record, 1, -1, 0).
 * Slot 1 of the two-entry actor handler table St0a_actor_slot_handlers. */
void Stg_talk_npc_step(StgRec *r) {
    PL_WORK *pl;
    s32 delta;

    pl = (PL_WORK *)Player_work;
    switch (r->f08) {
    case 0:
        Stg_talk_npc_setup(r);
        r->f08 = r->f08 + 1;
        break;
    case 1:
        if (Stg_talk_npc_wait_select(r) != 0) {
            r->f08 = r->f08 + 1;
        }
        break;
    case 2:
        delta = Bearing_step_yaw((SVECTOR *)&((StgMove *)r)->pos, (SVECTOR *)&pl->pos, r->f56, r->f64);
        r->f56 = ((u16)r->f56 + delta) & 0xFFF;
        if (((u32)delta << 0x10) == 0) {
            if (Camera_is_blending() == 0) {
                Moji_start_stage_message(0, 0x2A);
                Actor_anim_select_yaw_pose((u8 *)r, 8, 0);
                r->f09 = 0;
                r->f08 = r->f08 + 1;
            }
        }
        break;
    case 3:
        if (!(D_80098A58 & 0x08000000)) {
            Camera_move_end_scene_restore();
            r->f08 = r->f08 + 1;
        }
        break;
    case 4:
        if (Camera_is_blending() == 0) {
            pl->fBD = pl->fBD & 0xBF;
            pl->f00 |= 2;
            r->f08 = 1;
        }
        break;
    }
    Hit_queue_test((u8 *)r, 1, -1, 0);
}

/* Writes the halfwords at +0x360, +0x362 and +0x364 (blk = +0x348, offsets 0x18, 0x1A and 0x1C) as 0, v and 0. v starts as f362; with sel = 0 it is ((rand () * the halfword at scratchpad +2) & 0xF) - 8) * 4; otherwise t = sel >> 12: mask 0x01 sets v = 0x10, then mask 0x02 negates (s16)v.
 * Called by the roaming NPC with Stg_npc_move_or_free's collision bits: 0 picks a random wander turn, bit 0x1000 sets the turn to 0x10 and bit 0x2000 negates the selected turn (the stored +0x362 rate when 0x1000 is clear); the rate goes to the sub-record's +0x1A, which mode 1 adds to f56 each frame. */
void Stg_npc_set_turn_rate(StgRec *r, s32 sel) {
    s32 t;
    s32 sv;
    u32 v;
    u8 *blk;

    v = (u16)r->f362; /* NEEDED: removing the unsigned narrowing changes 1 line (formlint, MJS 261209-045026-0c57cd). */
    blk = (u8 *)r + 0x348; /* PS1-layout */
    if (sel == 0) {
        v = (((rand() * *(u16 *)MEMMAP_PTR(SCRATCHPAD(0x2))) & 0xF) - 8) * 4;
    } else {
        t = sel >> 0xC;
        if (t & 1) {
            v = 0x10;
        }
        if (t & 2) {
            sv = (s16)v; /* NEEDED: removing the signed narrowing changes 4 lines, 136 -> 132 B (formlint, MJS 261209-045026-0c57cd). */
            v = -sv;
        }
    }
    ((StgSubTail *)blk)->f18 = 0;
    ((StgSubTail *)blk)->f1A = v;
    *(s16 *)(blk + 0x1C) = 0; /* PS1-layout */
}

/* Picks a state from Actor_position_distance (player, record), the distance. Below 0x190: f08 = 4. From 0x190 to 0x257: when f08 is not 3, f08 = 3, Actor_anim_select_yaw_pose (record, 2, 0), Stg_set_slot01_flags (record, 0), Stg_set_slot2_flag (record, 1). From 0x258: when f08 is not 1 or 2, f08 = 1, Actor_anim_select_yaw_pose (record, 1, 0), Stg_set_slot01_flags (record, 0), Stg_set_slot2_flag (record, 1).
 * Called by the NPC state machine at slot 0 of the talking NPC's table: picks f08 (1, 3 or 4) by the player's distance, starting the matching animation. */
void Stg_npc_pick_mode_by_distance(StgRec *r) {
    u32 dist;

    dist = Actor_position_distance((Pos14 *)Player_work, (Pos14 *)r);
    if (dist < 0x258) {
        if (dist < 0x190) {
            if (r->f08 != 4) {
                r->f08 = 4;
            }
        } else if (r->f08 != 3) {
            r->f08 = 3;
            /* the three calls are repeated in both arms: a shared tail changes the branch layout */
            Actor_anim_select_yaw_pose((u8 *)r, 2, 0);
            Stg_set_slot01_flags((u8 *)r, 0);
            Stg_set_slot2_flag((u8 *)r, 1);
        }
    } else if ((u32)(r->f08 - 1) >= 2) {
        r->f08 = 1;
        Actor_anim_select_yaw_pose((u8 *)r, 1, 0);
        Stg_set_slot01_flags((u8 *)r, 0);
        Stg_set_slot2_flag((u8 *)r, 1);
    }
}

/* Sets the byte at +0x107 to 0 when enable is nonzero, else to -1. */
void Stg_set_slot2_flag(u8 *rec, u8 enable) {
    if (enable) {
        ((StgRec *)rec)->f107 = 0;
    } else {
        ((StgRec *)rec)->f107 = -1;
    }
}

/* Sets the bytes at +0xFF and +0x103 to 0 when enable is nonzero, else to -1. */
void Stg_set_slot01_flags(u8 *rec, u8 enable) {
    if (enable) {
        ((StgRec *)rec)->fFF = 0;
        ((StgRec *)rec)->f103 = 0;
    } else {
        ((StgRec *)rec)->fFF = -1;
        ((StgRec *)rec)->f103 = -1;
    }
}

extern s32 St0a_talk_camera_target[4];
s32 Bearing_between_svec(SVECTOR *a, SVECTOR *b);
extern s32 D_800A396C;
void Camera_move_start_scene_hold(s32 *, s32, s32, s32);
/* The same function as st04's Stg_talk_npc_wait_select (identical asm: tools/families.py).
 * State 1 of Stg_talk_npc_step: waits for the player to pick this record. */
s32 Stg_talk_npc_wait_select(StgRec *r) {
    PL_WORK *pl = (PL_WORK *)Player_work;
    SVECTOR *pos;
    SVECTOR *ppos;

    if (PS1_RAM_REF(u32, D_800B5334) == PS1_A(r)) {
        pos = (SVECTOR *)&r->pos;
        ppos = (SVECTOR *)&pl->pos;
        /* |angle| >> 3: the call is repeated in the condition and in each arm (no shared temporary) */
        r->f64 = ((s16)Bearing_step_yaw(pos, ppos, r->f56, 0x800) < 0) ? ((u32)-(s16)Bearing_step_yaw(pos, ppos, r->f56, 0x800) >> 3)
                                                                     : ((s16)Bearing_step_yaw(pos, ppos, r->f56, 0x800) >> 3);
        pl->f184 = 0;
        pl->f00 &= 0xFD;
        pl->fBD |= 0x40;
        St0a_talk_camera_target[0] = r->f180[0].vx;
        St0a_talk_camera_target[1] = r->f180[0].vy - 0x20;
        St0a_talk_camera_target[2] = r->f180[0].vz;
        Camera_move_start_scene_hold(St0a_talk_camera_target, 0x100, Bearing_between_svec((SVECTOR *)&pl->pos, (SVECTOR *)&r->pos) + 0x800, D_800A396C);
        return 1;
    }
    return 0;
}

/* When advance is nonzero: f0C counts up; once (s8) f0C reaches 0x3D, f0C = 0, f08 = 8 and f66 = (f56 + (rand () & 0x3F) + 0x7D0) & 0xFFF.
 * Called by the roaming NPC's hover mode 6 with Stg_npc_move_or_free's collision bits: after 0x3D frames with a hit it sends the NPC to mode 8, which turns it to the new heading f66 (about half a turn away) and returns to mode 6. */
void Stg_npc_turn_back_after_hits(StgRec *rec, s32 advance) {
    s32 r;

    if (advance != 0) {
        rec->f0C++;
        if ((s8)rec->f0C >= 0x3D) {
            rec->f0C = 0;
            r = (rand() & 0x3F) + 0x7D0;
            rec->f08 = 8;
            rec->f66 = (rec->f56 + r) & 0xFFF;
        }
    }
}

s32 Map_test_point_outside(StgPos *);
s32 Contact_move_actor(u8 *);
/* Actor_move_by_heading (record, f44, f46, 0); when Map_test_point_outside (pos) is nonzero: Pool_defer_class20_free (record), returns 1. Otherwise *out = Contact_move_actor (record), returns 0.
 * The mover of the roaming NPC and the rise-away actor: moves by (f44, f46), frees the record and returns 1 once it is outside the map, else returns 0 with the move's collision bits in *out. */
s32 Stg_npc_move_or_free(StgRec *r, u32 *out) {
    Actor_move_by_heading((u8 *) r, (s32) r->vel_x, (s32) r->vel_y, 0);
    if (Map_test_point_outside(&r->pos) != 0) {
        Pool_defer_class20_free((u8 *) r);
        return 1;
    }
    *out = Contact_move_actor((u8 *) r);
    return 0;
}

void Actor_pose_build_yxz(u8 *);
/* f46 += 4; f54 += 0x20, capped at 0x400; Actor_anim_step_pose (record) and Actor_pose_build_yxz (record). */
void Stg_step_tilt_and_vertical_speed(StgRec *r) {
    /* both sums are read into locals first: the plain `f54 += 0x20` form reloads f54 and moves the f46 load after it */
    s16 step = r->vel_y + 4;
    s16 ang = r->rot_x + 0x20;

    r->rot_x = ang;
    r->vel_y = step;
    if (ang > 0x400) {
        r->rot_x = 0x400;
    }
    Actor_anim_step_pose(r);
    Actor_pose_build_yxz((u8 *)r);
}

extern u32 St0a_npc_rise_away_handlers[];
/* Per-frame entry of the rise-away NPC: copies pos, fix and rot to pos2, fix2 and rot2, then runs state f08 of its
 * table St0a_npc_rise_away_handlers (slot 0 Stg_npc_rise_away_init, slot 1 Stg_npc_rise_away_step). */
void Stg_npc_rise_away_run(StgRec *rec) {
    ((StgMove *)rec)->pos2 = ((StgMove *)rec)->pos;
    ((StgMove *)rec)->fix2 = ((StgMove *)rec)->fix;
    ((StgMove *)rec)->rot2 = ((StgMove *)rec)->rot;
    PS1_FN(StgFn, St0a_npc_rise_away_handlers[rec->f08])(rec);
}

/* Stg_talk_npc_setup (record); Actor_anim_select_yaw_pose (record, 3, rand () & 3); Stg_set_slot01_flags (record, 1); Stg_set_slot2_flag (record, 0); f46 = -0x10, f74 = 1; pos.y -= 0x50 and f20 = pos.y << 16; f08 advances; Sound_queue_command_at (0x109, pos).
 * Slot 0 of the rise-away actor's two-entry state table St0a_npc_rise_away_handlers (slot 1 Stg_npc_rise_away_step): starts it 0x50 up and rising, with the take-off sound 0x109 of the roaming NPC's mode 4. */
void Stg_npc_rise_away_init(StgRec *r) {
    u16 new_y;
    u8 next; /* codegen: a byte copy of f08 + 1 (addiu, then sb); an s32 or u32 local changes 8 lines */

    Stg_talk_npc_setup((StgRec *)r);
    Actor_anim_select_yaw_pose((u8 *) r, 3, rand() & 3);
    Stg_set_slot01_flags((u8 *) r, 1U);
    Stg_set_slot2_flag((u8 *) r, 0U);
    next = r->f08 + 1;
    r->vel_y = -0x10;
    r->f74 = 1;
    new_y = r->pos.y - 0x50;
    r->pos.y = new_y;
    r->f20 = (u32) new_y << 0x10;
    r->f08 = next;
    Sound_queue_command_at(0x109, &r->pos);
}

s32 Record_height_probe(u8 *arg0);
/* When pos.y (unsigned) is below Record_height_probe (record) - 0x7D0, Pool_defer_class20_free (record). f46 -= 0x10. When Stg_npc_move_or_free (record, &lim_copy) returns 0 (low byte): Actor_anim_tick_b (record).
 * Slot 1 of the rise-away actor's two-entry state table St0a_npc_rise_away_handlers (slot 0 Stg_npc_rise_away_init): speeds the rise up by 0x10 a frame and frees the record 0x7D0 above the ground. */
void Stg_npc_rise_away_step(StgRec *r) {
    u32 lim_copy;
    u32 lim;

    lim = (s16) Record_height_probe((u8 *)r) - 0x7D0;
    lim_copy = lim;
    if ((u32) r->pos.y < lim) {
        Pool_defer_class20_free((u8 *)r);
    }
    r->vel_y = (s16) (r->vel_y - 0x10);
    if (!(Stg_npc_move_or_free(r, &lim_copy) & 0xFF)) {
        Actor_anim_tick_b(r);
    }
}

u8 *Pool_take_class20_actor(void);
/* Stg_rowtab_create: takes a free object record (Pool_take_class20_actor; returns NULL when there is none) and sets it up as a table of rows. owner is the stage record
 * creating it (its byte +1 is copied to +0x8A of the new record); count_arg is the row count (1..6: 0 or more than 6 frees the record again with Pool_defer_class20_free and
 * returns NULL); first_word is the starting value of the first word of the entries. The new record gets state 1, the type bytes 0x12 and 2, the constants
 * 3, 0x3F, 0x2E808080 at +0x88, +0x89, +0x98 and, from table = record + 0x88, two arrays indexed by the row: the tag bytes, contiguous at table + 4 + row (all 7), and the
 * entry groups, 0x80 bytes apart from table + 0x14 + 0x80 * row, each of eight entries 0x10 apart. In every entry the first word is first_word + 8 * row and the bytes +4..+7
 * are cleared; the bytes +8..+15 are not written here. Returns the new record. Its callers and the reader of the table are not
 * identified yet, so the name says only what it builds. */
u8 *Stg_rowtab_create(StgRec *owner, s8 count_arg, s32 first_word) {
    u8 *rec;
    u8 *table;
    u8 *row_entries;
    u8 *entry;
    u32 row_count;
    s32 row_idx;
    u32 entry_idx;

    rec = Pool_take_class20_actor();
    row_count = (u8)count_arg; /* NEEDED (formlint): without the cast, 22 differing lines, size 324 -> 340 B */
    if (rec == NULL) {
        return NULL;
    }
    if (row_count == 0 || row_count >= 7) {
        Pool_defer_class20_free(rec);
        return NULL;
    }
    rec[0] = 1; /* PS1-layout: this record is not a StgRec; from +0x88 the tag bytes (+4, one per row) and the entry groups (+0x14, 0x80 bytes per row) are two separate arrays */
    rec[2] = 0x12;
    rec[3] = 2;
    rec[0x88] = 3; /* PS1-layout */
    rec[4] = 0;
    *(u32 *)(rec + 0xC) = 0; /* PS1-layout */
    *(u32 *)(rec + 0x10) = 0; /* PS1-layout */
    rec[0x89] = 0x3F; /* PS1-layout */
    rec[6] |= 0x20;
    /* Carry Q1 (user 2026-11-11): owner and rec may alias; the asm reads
     * owner->f01 before the independent rec +0x8B..+0x98 stores. */
    rec[0x8A] = owner->f01; /* PS1-layout */
    table = rec + 0x88; /* PS1-layout */
    rec[0x8B] = count_arg; /* PS1-layout */
    rec[0x93] = 0; /* PS1-layout */
    *(u32 *)(rec + 0x98) = 0x2E808080; /* PS1-layout */
    *(u32 *)(rec + 0x94) = 0; /* PS1-layout */
    row_idx = 0;
    if (row_count != 0) {
        do {
            *(&table[row_idx & 0xFF] + 4) = 7; /* PS1-layout; codegen: the index added to the base first gives the target's addu operand order; NEEDED (formlint): without the mask, 13 differing lines */
            entry_idx = 0;
            row_entries = table + (((row_idx & 0xFF) << 7) + 0x14); /* PS1-layout; NEEDED (formlint): without the mask, 21 differing lines */
            do {
                entry = row_entries + ((entry_idx & 0xFF) << 4); /* PS1-layout; NEEDED (formlint): without the mask, 5 differing lines, size 324 -> 320 B */
                entry_idx += 1;
                *(s32 *)entry = first_word; /* PS1-layout */
                entry[4] = 0;
                entry[5] = 0;
                *(s16 *)(entry + 6) = 0;
            } while ((entry_idx & 0xFF) < 8); /* NEEDED (formlint): without the mask, 4 differing lines, size 324 -> 320 B */
            row_idx += 1;
            first_word += 8;
        } while ((row_idx & 0xFF) < row_count); /* NEEDED (formlint): without the mask, 4 differing lines, size 324 -> 320 B */
    }
    return rec;
}

/* Allocates a record (Pool_take_class20_actor) and sets it up for kind 0, 1 or 3; any other kind frees it (Pool_defer_class20_free) and returns NULL.
 * The kind picks the table header (+0x88 style, +0x8B row count 3 or 6, +0x93, +0x98 colour word); the actor's f01 goes to +0x8A.
 * Each table row then gets a marker byte 7 and 8 entries of 16 bytes whose first word is entry_val (+8 per row), the rest cleared.
 * Returns the record, or NULL when the allocation fails. */
u8 *Stg_row_table_alloc(StgRec *actor, s8 kind, s32 entry_val) {
    u8 *rec;
    u8 *table;
    u8 *row;
    u8 *entry;
    u8 row_idx; /* narrow counters: the asm masks both with andi 0xff at each use */
    u8 entry_idx;

    rec = Pool_take_class20_actor();
    if (rec == NULL) {
        return NULL;
    }
    table = rec + 0x88; /* PS1-layout */
    rec[0] = 1; /* PS1-layout */
    rec[2] = 0x12; /* PS1-layout */
    rec[4] = 0; /* PS1-layout */
    rec[3] = kind; /* PS1-layout */
    *(u32 *)(rec + 0xC) = 0; /* PS1-layout */
    switch (kind) {
    case 0:
        rec[0x88] = 0; /* PS1-layout */
        rec[0x8B] = 3; /* PS1-layout */
        rec[0x93] = 1; /* PS1-layout */
        *(u32 *)(rec + 0x98) = 0x2E808080; /* PS1-layout */
        break;
    case 1:
        rec[0x88] = 1; /* PS1-layout */
        rec[0x8B] = 6; /* PS1-layout */
        rec[0x93] = 1; /* PS1-layout */
        *(u32 *)(rec + 0x98) = 0x2E404040; /* PS1-layout */
        break;
    case 3:
        rec[0x88] = 4; /* PS1-layout */
        rec[0x8B] = 6; /* PS1-layout */
        rec[0x93] = 2; /* PS1-layout */
        *(u32 *)(rec + 0x98) = 0x2E404040; /* PS1-layout */
        break;
    default:
        Pool_defer_class20_free(rec);
        return NULL;
    }
    table[1] = 0x3F; /* PS1-layout */
    table[2] = actor->f01; /* PS1-layout */
    row_idx = 0;
    *(u32 *)(table + 0xC) = 0; /* PS1-layout */
    if (table[3] != 0) { /* PS1-layout */
        do {
            *(table + row_idx + 4) = 7; /* PS1-layout; NEEDED form: table[row_idx + 4] swaps the addu operands (1 line off) */
            entry_idx = 0;
            row = table + ((row_idx << 7) + 0x14); /* PS1-layout */
            do {
                entry = row + (entry_idx << 4); /* PS1-layout */
                entry_idx += 1;
                *(s32 *)entry = entry_val;
                entry[4] = 0; /* PS1-layout */
                entry[5] = 0; /* PS1-layout */
                *(s16 *)(entry + 6) = 0; /* PS1-layout */
            } while (entry_idx < 8);
            row_idx += 1;
            entry_val += 8;
        } while (row_idx < table[3]); /* PS1-layout */
    }
    return rec;
}

/* f89 = value & 0x3F. */
/* Stores the low six bits of value in f89. */
void Stg_set_f89_low6(StgRec89 *rec, s32 value) {
    rec->f89 = value & 0x3F;
}

extern u32 St0a_spark_group_kinds[];
/* Calls the handler St0a_spark_group_kinds[f03] with the record and the block at +0x88. */
void Stg_spark_class_run(ObjHdr *h) {
    StgRec *rec = (StgRec *)h;
    PS1_FN(StgFn2, St0a_spark_group_kinds[rec->f03])(rec, (s32 *)((u8 *)rec + 0x88) /* PS1-layout: the row block past f88 */);
}

extern u16 D_800C1B6E;
extern s16 D_800C1B6C;
void Stg_spark_entry_step_and_draw(void *, s32, s32);
/* count = 3 when D_800C1B6E / 4 >= D_800C1B6C, else 2 when D_800C1B6E / 2 >= D_800C1B6C, else 1 when (D_800C1B6E / 4) * 3 >= D_800C1B6C, else 0. For each i below count: n = the byte at table_state + 4 + i >> 3; Stg_spark_entry_step_and_draw (table_state, i, j) for each j below n; then that byte counts up while below 0x40. */
void Stg_spark_groups_step_by_health(StgRec *r, s32 *table_state) {
    s32 m;
    s32 q;
    u8 i; /* matching: byte-sized i, j and n, separately from count (widening i/j changes 45 listing lines and the size, widening n four); asm: `andi v0,s1,0xff` narrows the counter (s1) that an addiu steps */
    u8 j; /* asm: `andi v0,s1,0xff` narrows the counter (s1) that an addiu steps */
    u8 n;
    u8 count; /* narrow like the original's byte counter: a u32 count swaps s3/s4 and the temp register of q * 3 */

    m = (s16)D_800C1B6E;
    q = m / 4;
    if (q >= D_800C1B6C) {
        count = 3;
    } else if (m / 2 >= D_800C1B6C) {
        count = 2;
    } else {
        count = (q * 3) >= D_800C1B6C;
    }
    i = 0;
    if (count != 0) {
        do {
            n = *((u8 *)table_state + i + 4) >> 3; /* PS1-layout */
            for (j = 0; j < n; j++) {
                Stg_spark_entry_step_and_draw(table_state, i, j);
            }
            if (*((u8 *)table_state + i + 4) < 0x40) { /* PS1-layout */
                *((u8 *)table_state + i + 4) += 1; /* PS1-layout */
            }
            i++;
        } while ((u32)i < count); /* unsigned compare of the narrow count (sltu) */
    }
}
