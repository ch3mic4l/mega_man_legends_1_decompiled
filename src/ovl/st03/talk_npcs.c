#include "common.h"
#include "nearobj.h"
#include "ps1ptr.h"
#include "psyq/libgte.h"
#include "stgturn.h"
#include "stgmove.h"
#include "ovl/stgrec.h"
#include "ovl/titlectl.h"
#include "objhdr.h"
#include "psyq/libc.h"
#include "scene.h"
#include "memmap.h"
#include "playerpos.h"
#include "plwork.h"
#include "actoranim.h"
void Stg_spawn_list_by_index(s32);
s32 Chase_step_toward_player(void *, u8 *);
void St03_dispatch_particle(StgRec *);
void Stg_particle_emitter_step(StgRec *);
void Stg_particle_fade_step(StgRec *);
void Camera_step_scene_script(void);
void Scene_step_script_record(void);
void Stg_leash_obj_hover(StgRec *);
s16 Stg_near_move_speed(StgRec *, s32);
void Moji_work_stop_all(void);
s32 Moji_start_stage_message(s32, s32);
extern s8 Game_work;
void Pool_defer_class60_free(u8 *rec);
void Pool_release_small_effect(u8 *rec);
void Pool_defer_class20_free(u8 *rec);
extern u8 St03_pool_20_handler_rows[];
extern u8 St03_pool_40_handler_rows[];
extern u8 St03_pool_60_handlers[];
extern u8 St03_effect_kind_handlers[];
extern u8 St03_pool_C0_handlers[];
extern u8 St03_pool_E0_handlers[];
void Stg_install_kind_handlers(void);
s32 Sce_flag_test(u32);
extern TitleCtl D_800989F8;
extern s8 D_800C1B61[];
extern s8 D_800C1B62[];
extern u32 St03_area_handler_rows[];
extern u32 St03_entry_scene_handlers[];
typedef s32 TitleFnR(TitleCtl *);
void Stg_area_handler_run(void);
void St03_spawn_area_list_11_unless_flag_2(TitleCtl *h);
void St03_spawn_actor_list_16_4F58_0(TitleCtl *h);
void St03_spawn_actor_list_12_4F58_1(TitleCtl *h);
u8 *Pool_take_class20_actor(void);
void St03_spawn_kind_09_actor_4F7C_0(TitleCtl *h);
void St03_spawn_actor_list_15_4F7C_2(TitleCtl *h);
void St03_idle_area_entry_4FA0_0(TitleCtl *ctl);
void St03_spawn_actor_list_15_4FA0_2(TitleCtl *h);
void St03_spawn_actor_list_17_4FC4_0(TitleCtl *h);
void Stg_area_spawn_list_18_once(TitleCtl *h);
void St03_spawn_actor_list_19_4FC4_2(TitleCtl *h);
void St03_idle_area_entry_4FE8_0(TitleCtl *ctl);
void St03_spawn_actor_list_13_4FE8_1(TitleCtl *h);
void St03_spawn_actor_list_15_4FE8_2(TitleCtl *h);
void St03_spawn_actor_list_1A_500C_0(TitleCtl *h);
void St03_spawn_actor_list_1B_500C_1(TitleCtl *h);
void St03_spawn_actor_list_1C_500C_2(TitleCtl *h);
void St03_spawn_area_list_1D(TitleCtl *h);
void St03_spawn_area_list_1E(TitleCtl *h);
void St03_spawn_area_list_1F(TitleCtl *h);
void Stg_area_spawn_list_20_once(TitleCtl *h);
void St03_spawn_area_list_21(TitleCtl *h);
void St03_spawn_area_list_22_a(TitleCtl *h);
void St03_spawn_actor_list_23_5078_1(TitleCtl *h);
void St03_spawn_actor_list_24_5078_2(TitleCtl *h);
void St03_spawn_area_list_22_b(TitleCtl *h);
void St03_spawn_actor_list_23_509C_1(TitleCtl *h);
void St03_spawn_actor_list_24_509C_2(TitleCtl *h);
s32 Stg_flag_1FF_set(TitleCtl *h);
extern u32 St03_landing_effect_handles[];
void St03_set_forest_landing_effects_state_2(void);
extern u32 St03_dispatch_f04_handlers[];
void Stg_dispatch_f04(StgRec *obj);
void Stg_step_camera_and_scene_scripts(StgHdlRec *scene);
extern u32 St03_dispatch_f04_b_handlers[];
void Stg_dispatch_f04_b(StgRec *obj);
extern u32 St03_dispatch_f04_c_handlers[];
void Stg_dispatch_f04_c(StgRec *obj);
void St03_idle_flag_45_scene_cue(StgHdlRec *scene);
extern u32 St03_cue_player_handlers[];
void Stg_cue_player_run(StgRec *rec);
void Camera_init_scene_motion(s32 offset_x, s32 offset_y, s32 offset_z);
extern s8 Player_work_kind;
extern u8 D_800B51B9;
extern s32 D_800B51BC;
extern u32 D_800BC7F0;
extern u8 St03_flag_45_camera_commands[];
extern u8 St03_flag_45_scene_cues[];
void St03_init_scene_camera_and_player_mode(StgHdlRec *scene);
void Stg_run_row_handler(StgHdlRec *scene);
void St03_idle_flag_52A_scene_cue(StgHdlRec *scene);
extern u32 St03_scene_player_handlers[];
void Stg_cue_player_run_b(StgRec *rec);
u8 *Scene_spawn_record(u8 *spawn_record);
extern u8 St03_skip_52A_camera_commands[];
extern u8 St03_skip_52A_spawn_records[];
extern u8 St03_skip_52A_scene_cues[];
void St03_init_skip_52A_scene_scripts_and_actors(StgHdlRec *scene);
void Stg_run_row_handler_b(StgHdlRec *scene);
void Actor_anim_select_yaw_pose(u8 *, s32, s32);
void Actor_anim_tick_b(void *);
void Shadow_queue_actor(u8 *actor, s32 flags8, s32 div64, s32 top2);
void Stg_face_near_obj_step(StgRec *);
extern u32 St03_roamer_frame_handlers[];
extern u16 Game_stage;
void Stg_roamer_frame(StgRec *rec);
void Stg_roamer_clear_flag_02(StgRec *rec);
extern u32 St03_near_actor_handlers[];
void Stg_near_actor_run(ObjHdr *h);
void Stg_near_actor_release(StgRec *rec);
extern u32 St03_idle_state_handlers[];
void Stg_idle_run(StgRec *obj);
extern u8 St03_idle_wait_delays[][16];
s32 Stg_near_stand_anim(s32);
void Stg_idle_wait_start(StgRec *rec);
s32 Stg_near_action_anim(s32);
void Stg_idle_wait(StgRec *rec);
void Stg_idle_action_end(StgRec *rec);
void Stg_idle_anim_wait(StgRec *rec);
extern u32 St03_near_mode1_state_handlers[];
void Stg_near_mode1_run(StgRec *obj);
void Stg_near_mode1_begin(StgRec *rec);
extern u8 St03_near_mode1_delays[][16];
extern u8 St03_near_mode1_action_choices[];
s32 Stg_near_walk_anim(u8);
extern u8 St03_near_mode1_turn_delays[];
void Stg_near_mode1_pick(StgRec *rec);
u8 Stg_player_in_front_box(StgRec *, s32, s32);
void Stg_near_mode1_walk(StgRec *rec);
void Stg_near_mode1_wait(StgRec *hdr);
s32 Bearing_step_toward_angle(s32, s32, s32);
void Stg_near_mode1_turn_around(StgRec *rec);
void Stg_near_mode1_leg_end_turn(StgRec *rec);
void Stg_near_mode1_action_start(StgRec *rec);
void Stg_near_mode1_action_wait(StgRec *rec);
void Stg_near_mode1_turn_home(StgRec *rec);
void Stg_near_mode1_blocked_wait(StgRec *rec);
void Stg_near_mode1_anim_wait(StgRec *rec);
extern u32 St03_near_mode2_state_handlers[];
void Stg_near_mode2_run(StgRec *obj);
void Stg_near_mode2_begin(StgRec *rec);
extern u8 St03_near_mode2_delays[][16];
extern u8 St03_near_mode2_action_choices[];
void Stg_near_mode2_pick(StgRec *rec);
void Stg_near_mode2_wait(StgRec *hdr);
void Stg_near_mode2_turn_around(StgRec *rec);
void Stg_near_mode2_blocked_wait(StgRec *rec);
extern u32 St03_wander_state_handlers[];
void Stg_wander_run(StgRec *obj);
void Stg_wander_init(StgRec *rec);
void Stg_wander_wait(StgRec *hdr);
void Stg_wander_circle(StgRec *rec);
void Stg_wander_turn(StgRec *rec);
void Stg_wander_turn_away(StgRec *rec);
extern u32 St03_near_mode4_step_handlers[];
void Stg_near_mode4_run(StgRec *obj);
void Player_post_request(s32, s32, s32, s32);
void Stg_near_mode4_face_begin(StgRec *obj);
extern u32 D_80098A58;
extern s8 D_800987B0[];
void Stg_near_mode4_face_track(StgRec *obj);
void Stg_near_mode4_face_anim_wait(StgRec *rec);
u8 Stg_near_face_skip_turn_back(StgRec *);
void Stg_near_mode4_face_end(StgRec *obj);
extern u32 St03_near_mode5_step_handlers[];
void Stg_near_mode5_run(StgRec *obj);
void Stg_near_mode5_face_begin(StgRec *obj);
void Stg_near_mode5_face_track(StgRec *obj);
void Stg_near_mode5_face_end(StgRec *obj);
extern u32 St03_near_mode6_step_handlers[];
void Stg_near_mode6_run(StgRec *obj);
void Stg_near_mode6_begin(StgRec *rec);
void Stg_near_mode6_behind_wait(StgRec *rec);
void Stg_near_mode6_behind_end(StgRec *rec);
extern u32 St03_near_mode7_step_handlers[];
void Stg_near_mode7_run(StgRec *obj);
u32 Camera_is_blending(void);
void Stg_near_mode7_request_post(StgRec *rec);
s32 Camera_move_end_scene_restore(void);
void Stg_near_mode7_face_track(StgRec *rec);
void Stg_near_mode7_play_wait(StgRec *rec);
extern u8 D_800B51BA;
void Stg_near_mode7_face_end(StgRec *rec);
extern u32 St03_near_mode8_step_handlers[];
void Stg_near_mode8_run(StgRec *obj);
void Stg_near_mode8_face_begin(StgRec *rec);
void Stg_near_mode8_face_track(StgRec *rec);
void Stg_near_mode8_face_end(StgRec *rec);
void Stg_near_selected_mode_set(StgRec *rec);
extern u8 St03_near_walk_speeds[];
extern u32 St03_forest_script_actor_handlers[];
void St03_dispatch_forest_script_actor(ObjHdr *h);
extern u32 St03_forest_script_actor_mode_handlers[];
void Hit_queue_test(u8 *, s32, s32, u32);
void St03_forest_script_actor_run(StgRec *rec);
void St03_defer_record_3C0_free_A8D4(StgRec *rec);
void Stg_advance_from_state_0_clear_fAC(StgRec *rec);
void Sound_queue_command(u16 id, s32 word_a, s32 word_b);
void Sce_flag_clear(u32 id);
s32 Contact_move_actor(u8 *rec);
extern SVECTOR St03_forest_script_walk_target;
extern s16 D_801170A8;
void Stg_forest_script_walk_on_cue(StgRec *rec);
extern s32 St03_dialog_actor_reach_box;
void Table_lookup_entry_stage(u8 *rec, u8 *key);
void Actor_anim_select_yaw_pose(u8 *rec, s32 anim_id, s32 entry_idx);
s32 Record_height_probe(u8 *rec);
void St03_init_dialog_actor_on_floor(StgRec *rec);
void Shadow_queue_actor(u8 *actor, s32 flags8, s32 div64, s32 top2);
void Actor_anim_tick_b(void *rec);
void St03_trigger_north_forest_scene(StgRec *actor);
s32 Sound_queue_command_at(s32, StgPos *);
void Stg_step_forest_actor_footsteps(StgRec *actor);
extern u32 St03_north_forest_scene_actor_handlers[];
void St03_dispatch_north_forest_scene_actor(ObjHdr *h);
typedef struct {
    u8 b[8];
} Bytes8; /* unaligned-capable 8-byte copy unit */
typedef void StgFnV1(StgRec *, s32);
extern u32 St03_actor_slot_handlers[];
void Stg_actor_slot_run(ObjHdr *h);
void Stg_talk_npc_setup(u8 *);
void Stg_set_slot01_flags(u8 *rec, u8 on);
void Stg_set_slot2_flag(u8 *rec, u8 on);
s32 Stg_npc_move_or_free(StgRec *rec, u32 *hit);
void Stg_npc_set_turn_rate(StgRec *rec, s32 turn_flags);
void Stg_npc_pick_mode_by_distance(StgRec *rec);
void Stg_npc_turn_back_after_hits(StgRec *rec, s32 advance);

/* The same body as st1b Stg_roaming_npc_step (an actor state handler: 0 setup, 1 turn and settle on the ground, 2 wait, 3 add Bearing_step_yaw(player pos, own pos, f56, f64) to f56, 4 and 5 play
 * animations 4 and 3, 6 hold 0x258 above the ground, 8 turn by Bearing_step_toward_angle). `probe` is the value the probe helper fills in and its consumer reads; its meaning
 * is not read. The actor is unidentified; the name says what the handler does (slot 0 of the NPC handler table, the roaming NPC). */
void Stg_roaming_npc_step(StgRec *actor, s32 unused) {
    u32 probe;
    s32 turn;
    s32 ground_y;
    s32 ground_y2;
    s32 ground_y3;
    s32 turn_8;
    u32 a4;
    s32 pos_y;
    u8 *sub = (u8 *)actor + 0x348; /* PS1-layout */
    PL_WORK *pl = (PL_WORK *)Player_work;

    switch (actor->f08) {
    case 0:
        Stg_talk_npc_setup((u8 *)actor);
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
        if (Stg_npc_move_or_free(actor, &probe) & 0xFF) { /* & 0xFF kept: 38 differing lines, 1088 -> 1084 B */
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
        a4 = actor->fA4;
        if (a4 == 0 || a4 == 8) {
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
        if (Stg_npc_move_or_free(actor, &probe) & 0xFF) { /* & 0xFF kept: 36 differing lines, 1088 -> 1084 B */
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
        if (Stg_npc_move_or_free(actor, &probe) & 0xFF) { /* & 0xFF kept: 34 differing lines, 1088 -> 1084 B */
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
        if (Stg_npc_move_or_free(actor, &probe) & 0xFF) { /* & 0xFF kept: 30 differing lines, 1088 -> 1084 B */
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

s32 Stg_talk_npc_wait_select(u8 *);

/* State machine on f08, then Hit_queue_test(rec, 1, -1, 0) every pass. 0: Stg_talk_npc_setup(rec), f08++. 1: f08++ once Stg_talk_npc_wait_select(rec) returns non-zero.
 * 2: turns f56 toward the player's position (Bearing_step_yaw on the vectors at +0x14 of the record and of the player, with f56 and f64; f56 is advanced
 * by the result, & 0xFFF); when the low halfword of that result is 0 and Camera_is_blending() == 0: Moji_start_stage_message(0, 0x2A), Actor_anim_select_yaw_pose(rec, 8, 0), f09 = 0, f08++.
 * 3: when mask 0x08000000 of D_80098A58 is clear: Camera_move_end_scene_restore(), f08++. 4: when Camera_is_blending() == 0: clears mask 0x40 of the player's fBD,
 * sets mask 0x02 of the player's f00 and goes back to f08 = 1.
 * Slot 1 of the two-entry actor handler table St03_actor_slot_handlers. */
void Stg_talk_npc_step(StgRec *rec, s32 unused) {
    PL_WORK *pl = (PL_WORK *)Player_work;
    s32 turn;

    switch (rec->f08) {
    case 0:
        Stg_talk_npc_setup((u8 *)rec);
        rec->f08 = rec->f08 + 1;
        break;
    case 1:
        if (Stg_talk_npc_wait_select((u8 *)rec) != 0) {
            rec->f08 = rec->f08 + 1;
        }
        break;
    case 2:
        turn = Bearing_step_yaw((SVECTOR *)((u8 *)rec + 0x14) /* PS1-layout */, (SVECTOR *)((u8 *)pl + 0x14) /* PS1-layout */, rec->f56, rec->f64);
        rec->f56 = ((u16)rec->f56 + turn) & 0xFFF;
        if (((u32)turn << 0x10) == 0) {
            if (Camera_is_blending() == 0) {
                Moji_start_stage_message(0, 0x2A);
                Actor_anim_select_yaw_pose((u8 *)rec, 8, 0);
                rec->f09 = 0;
                rec->f08 = rec->f08 + 1;
            }
        }
        break;
    case 3:
        if (!(D_80098A58 & 0x08000000)) {
            Camera_move_end_scene_restore();
            rec->f08 = rec->f08 + 1;
        }
        break;
    case 4:
        if (Camera_is_blending() == 0) {
            pl->fBD = pl->fBD & 0xBF;
            pl->f00 |= 2;
            rec->f08 = 1;
        }
        break;
    }
    Hit_queue_test((u8 *)rec, 1, -1, 0U);
}

/* Sets three halfwords of the StgSub view at +0x348 (+0x18 = 0, +0x1A = v, +0x1C = 0). v starts as f362. With turn_flags == 0 it becomes
 * (((rand() * scratchpad halfword at +0x2) & 0xF) - 8) * 4; otherwise, with t = turn_flags >> 12: mask 0x01 of t sets v = 0x10, then mask 0x02 of t negates v.
 * Called by the roaming NPC with Stg_npc_move_or_free's collision bits: 0 picks a random wander turn, bit 0x1000 sets the turn to 0x10 and bit 0x2000 negates the selected turn (the stored +0x362 rate when 0x1000 is clear). */
void Stg_npc_set_turn_rate(StgRec *rec, s32 turn_flags) {
    s32 t;
    s32 sv;
    u32 v;
    u8 *sub;

    v = (u16)rec->f362; /* NEEDED: the plain read is 1 differing line */
    sub = (u8 *)rec + 0x348; /* PS1-layout */
    if (turn_flags == 0) {
        v = (((rand() * *(u16 *)MEMMAP_PTR(SCRATCHPAD(0x2))) & 0xF) - 8) * 4;
    } else {
        t = turn_flags >> 0xC;
        if (t & 1) {
            v = 0x10;
        }
        if (t & 2) {
            sv = (s16)v; /* NEEDED: without the cast 4 differing lines, 136 -> 132 B */
            v = -sv;
        }
    }
    *(s16 *)(sub + 0x18) = 0; /* PS1-layout */
    *(s16 *)(sub + 0x1A) = v; /* PS1-layout */
    *(s16 *)(sub + 0x1C) = 0; /* PS1-layout */
}

/* Picks f08 by the distance dist = Actor_position_distance(player, rec). Below 0x190: f08 = 4. 0x190 to 0x257: f08 = 3, and on entering it Actor_anim_select_yaw_pose(rec, 2, 0),
 * Stg_set_slot01_flags(rec, 0), Stg_set_slot2_flag(rec, 1). From 0x258 on, unless f08 is already 1 or 2: f08 = 1 with Actor_anim_select_yaw_pose(rec, 1, 0), Stg_set_slot01_flags(rec, 0),
 * Stg_set_slot2_flag(rec, 1).
 * Called by the NPC state machine at slot 0 of the talking NPC's table: picks f08 (1, 3 or 4) by the player's distance, starting the matching animation. */
void Stg_npc_pick_mode_by_distance(StgRec *rec) {
    u32 dist;

    dist = Actor_position_distance((Pos14 *)Player_work, (Pos14 *)rec);
    if (dist < 0x258) {
        if (dist < 0x190) {
            if (rec->f08 != 4) {
                rec->f08 = 4;
            }
        } else if (rec->f08 != 3) {
            rec->f08 = 3;
            /* the three calls are repeated in both arms: a shared tail changes the branch layout */
            Actor_anim_select_yaw_pose((u8 *)rec, 2, 0);
            Stg_set_slot01_flags((u8 *)rec, 0);
            Stg_set_slot2_flag((u8 *)rec, 1);
        }
    } else if ((u32)(rec->f08 - 1) >= 2) {
        rec->f08 = 1;
        Actor_anim_select_yaw_pose((u8 *)rec, 1, 0);
        Stg_set_slot01_flags((u8 *)rec, 0);
        Stg_set_slot2_flag((u8 *)rec, 1);
    }
}

/* Sets the byte at +0x107 of rec to 0 when on is non-zero, else to -1. */
void Stg_set_slot2_flag(u8 *rec, u8 on) {
    if (on) {
        ((StgRec *)rec)->f107 = 0;
    } else {
        ((StgRec *)rec)->f107 = -1;
    }
}

/* Sets the flag bytes at +0xFF and +0x103 of the record to 0 when on is non-zero, to -1 when it is 0. */
void Stg_set_slot01_flags(u8 *rec, u8 on) {
    if (on) {
        ((StgRec *)rec)->fFF = 0;
        ((StgRec *)rec)->f103 = 0;
    } else {
        ((StgRec *)rec)->fFF = -1;
        ((StgRec *)rec)->f103 = -1;
    }
}

s32 Bearing_between_svec(SVECTOR *a, SVECTOR *b);
void Camera_move_start_scene_hold(s32 *, s32, s32, s32);
extern s32 D_800A396C;
extern s32 St03_talk_camera_target[4];

/* The selection step of Stg_talk_npc_step (state 1): waits until D_800B5334 holds the record's own address, then sets the turn step +0x64 to an eighth of the (positive) angle
 * Bearing_step_yaw measures from the record to the player at the limit 0x800, unbinds the player (+0x184 = 0, bit 2 of +0x00 cleared, bit 0x40 of +0xBD set), copies the record's
 * point +0x180 (y lowered by 0x20) to the camera target St03_talk_camera_target and asks Camera_move_start_scene_hold for a 0x100-step camera move facing the record from the player (+0x800), and returns 1;
 * 0 while waiting.
 * State 1 of Stg_talk_npc_step: waits for the player to pick this record. */
s32 Stg_talk_npc_wait_select(u8 *rec) {
    StgRec *obj = (StgRec *)rec;
    PL_WORK *pl = (PL_WORK *)Player_work;
    s32 turn;

    if (pl->f184 == PS1_A(obj)) {
        /* codegen: the angle is a halfword the original sign-extends after each call (sll/sra 16, stgturn.h); without the (s16) casts the sign test, the negation and the
         * arithmetic shift change (5, 9 and 6 lines, 304 -> 300/296/300 bytes). The call is repeated in each arm as the original does (one call per arm). */
        if ((s16)Bearing_step_yaw((SVECTOR *)&obj->pos, (SVECTOR *)&pl->pos, obj->f56, 0x800) < 0) {
            turn = (u32)-(s16)Bearing_step_yaw((SVECTOR *)&obj->pos, (SVECTOR *)&pl->pos, obj->f56, 0x800) >> 3;
        } else {
            /* codegen: (s16) kept, the original shifts the sign-extended halfword (sll 16, sra 19); without it 6 lines change, 304 -> 300 bytes */
            turn = (s16)Bearing_step_yaw((SVECTOR *)&obj->pos, (SVECTOR *)&pl->pos, obj->f56, 0x800) >> 3;
        }
        obj->f64 = turn;
        pl->f184 = 0;
        pl->f00 &= 0xFD;
        pl->fBD |= 0x40;
        St03_talk_camera_target[0] = obj->f180[0].vx;
        St03_talk_camera_target[1] = obj->f180[0].vy - 0x20;
        St03_talk_camera_target[2] = obj->f180[0].vz;
        Camera_move_start_scene_hold(St03_talk_camera_target, 0x100, Bearing_between_svec((SVECTOR *)&pl->pos, (SVECTOR *)&obj->pos) + 0x800, D_800A396C);
        return 1;
    }
    return 0;
}

/* When advance != 0: f0C++; once (s8)f0C reaches 0x3D it is reset to 0, f08 = 8 and f66 = (f56 + (rand() & 0x3F) + 0x7D0) & 0xFFF.
 * Called by the roaming NPC's hover mode 6 with Stg_npc_move_or_free's collision bits: after 0x3D frames with a hit ((s8)f0C >= 0x3D) it sends the NPC to mode 8 with the new heading f66 about half a turn away. */
void Stg_npc_turn_back_after_hits(StgRec *rec, s32 advance) {
    s32 turn_offset;

    if (advance != 0) {
        rec->f0C++;
        if ((s8)rec->f0C >= 0x3D) {
            rec->f0C = 0;
            turn_offset = (rand() & 0x3F) + 0x7D0;
            rec->f08 = 8;
            rec->f66 = (rec->f56 + turn_offset) & 0xFFF;
        }
    }
}

s32 Map_test_point_outside(StgPos *);
/* Actor_move_by_heading(rec, f44, f46, 0). When Map_test_point_outside(&pos) is non-zero the record is freed with Pool_defer_class20_free and 1 is returned. Otherwise
 * *hit = Contact_move_actor(rec) and 0 is returned.
 * The mover of the roaming NPC and the rise-away actor: moves by (f44, f46), frees the record and returns 1 once it is outside the map, else returns 0 with the move's collision bits in *hit. */
s32 Stg_npc_move_or_free(StgRec *rec, u32 *hit) {
    Actor_move_by_heading((u8 *) rec, (s32) rec->vel_x, (s32) rec->vel_y, 0);
    if (Map_test_point_outside(&rec->pos) != 0) {
        Pool_defer_class20_free((u8 *) rec);
        return 1;
    }
    *hit = Contact_move_actor((u8 *) rec);
    return 0;
}

void Actor_pose_build_yxz(u8 *);
/* f46 += 4 and f54 += 0x20 (f54 is capped at 0x400), then Actor_anim_step_pose(rec) and Actor_pose_build_yxz(rec). */
void Stg_step_tilt_and_vertical_speed(StgRec *rec) {
    /* both sums are read into locals first: the plain `f54 += 0x20` form reloads f54 and moves the f46 load after it */
    s16 step = rec->vel_y + 4;
    s16 ang = rec->rot_x + 0x20;

    rec->rot_x = ang;
    rec->vel_y = step;
    if (ang > 0x400) {
        rec->rot_x = 0x400;
    }
    Actor_anim_step_pose(rec);
    Actor_pose_build_yxz((u8 *)rec);
}

extern u32 St03_npc_rise_away_handlers[];
/* Per-frame entry of the rise-away NPC: copies pos, fix and rot to pos2, fix2 and rot2, then runs state f08 of its
 * table St03_npc_rise_away_handlers (slot 0 Stg_npc_rise_away_init, slot 1 Stg_npc_rise_away_step). */
void Stg_npc_rise_away_run(StgRec *rec) {
    ((StgMove *)rec)->pos2 = ((StgMove *)rec)->pos;
    ((StgMove *)rec)->fix2 = ((StgMove *)rec)->fix;
    ((StgMove *)rec)->rot2 = ((StgMove *)rec)->rot;
    PS1_FN(StgFn, St03_npc_rise_away_handlers[rec->f08])(rec);
}

/* Set-up: Stg_talk_npc_setup(rec); Actor_anim_select_yaw_pose(rec, 3, rand() & 3); Stg_set_slot01_flags(rec, 1); Stg_set_slot2_flag(rec, 0); f08++; f46 = -0x10; f74 = 1;
 * pos.y -= 0x50 with f20 = pos.y << 16; Sound_queue_command_at(0x109, &pos).
 * Slot 0 of the rise-away actor's two-entry state table St03_npc_rise_away_handlers (slot 1 Stg_npc_rise_away_step): starts it 0x50 up and rising, with the take-off sound 0x109. */
void Stg_npc_rise_away_init(StgRec *rec) {
    u16 new_y;
    u8 next_step; /* codegen: a byte copy of f08 + 1 (addiu, then sb); an s32 or u32 local changes 8 lines */

    Stg_talk_npc_setup((u8 *)rec);
    Actor_anim_select_yaw_pose((u8 *) rec, 3, rand() & 3);
    Stg_set_slot01_flags((u8 *) rec, 1U);
    Stg_set_slot2_flag((u8 *) rec, 0U);
    next_step = rec->f08 + 1;
    rec->vel_y = -0x10;
    rec->f74 = 1;
    new_y = rec->pos.y - 0x50;
    rec->pos.y = new_y;
    rec->f20 = (u32) new_y << 0x10;
    rec->f08 = next_step;
    Sound_queue_command_at(0x109, &rec->pos);
}

/* Frees the record (Pool_defer_class20_free) when pos.y is below Record_height_probe(rec) - 0x7D0. f46 -= 0x10; then Stg_npc_move_or_free(rec, &sp10), and when that returns 0
 * Actor_anim_tick_b(rec).
 * Slot 1 of the rise-away actor's two-entry state table St03_npc_rise_away_handlers (slot 0 Stg_npc_rise_away_init): speeds the rise up by 0x10 a frame and frees the record 0x7D0 above the ground. */
void Stg_npc_rise_away_step(StgRec *rec) {
    u32 lim_word;
    u32 lim;

    lim = (s16) Record_height_probe((u8 *)rec) - 0x7D0; /* NEEDED: the return halfword; without the cast 2 differing lines, 120 -> 112 B */
    lim_word = lim;
    if ((u32) rec->pos.y < lim) {
        Pool_defer_class20_free((u8 *)rec);
    }
    rec->vel_y = rec->vel_y - 0x10;
    if (!(Stg_npc_move_or_free(rec, &lim_word) & 0xFF)) { /* NEEDED: the return byte; without the mask 1 differing line, 120 -> 116 B */
        Actor_anim_tick_b(rec);
    }
}

extern u32 St03_slow_walk_actor_handlers[];

/* Runs the state handler of a stage record: calls the function that the table St03_slow_walk_actor_handlers holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void St03_dispatch_slow_walk_actor(ObjHdr *hdr) {
    StgRec *obj = (StgRec *)hdr;
    PS1_FN(StgFn, St03_slow_walk_actor_handlers[obj->f08])(obj);
}

typedef struct {
    s32 a, b, c, d;
} Quad4;
PS1_LAYOUT(Quad4, 0x10);
extern u8 St03_slow_walk_actor_collision_bounds[];
extern Quad4 St03_slow_walk_start_fix[];
void Position_add_rotated_offset(s16 *pos, s32 *fix, s32 ang, s32 a, s32 b, s32 c);
void St03_slow_walk_actor_frame_update(StgRec *rec);

/* Init step of the stage object: flag bit 1, its stage-bank entry (keyed by f03 when that is set), the words +0x158/+0x15C, the sub-record at +0x348
 * cleared, the fixed-point position (+0x1C) copied to St03_slow_walk_start_fix and the position (+0x14) to +0x354, both handed to Position_add_rotated_offset with the turn f56 and
 * 0x100; f6E, fB0, fB2 = 0x80, f78 = St03_slow_walk_actor_collision_bounds, the words +0x10, +0x44, +0x48 and f54/f58 cleared, state 1; then Actor_anim_select_yaw_pose and the per-frame
 * step St03_slow_walk_actor_frame_update. */
void St03_init_slow_walk_actor(StgRec *rec) {
    StgTail348 *sub;

    rec->f00 |= 2;
    sub = (StgTail348 *)((u8 *)rec + 0x348); /* PS1-layout */
    if (rec->f03 != 0) {
        Table_lookup_entry_stage((u8 *)rec, &rec->f03);
    } else {
        Table_lookup_entry_stage((u8 *)rec, 0);
    }
    rec->scale_xy = 0x021A021A;
    STG_SET_SCALEZ_COLOUR(rec, 0x21A, 0);
    rec->f15E = 0x4210;
    sub->flags = 0;
    STG_SET_HALF_PAIR(sub->timer, sub->f6, 0, 0);
    St03_slow_walk_start_fix[0] = *(Quad4 *)((u8 *)rec + 0x1C); /* PS1-layout */
    *(Bytes8 *)((u8 *)sub + 0xC) = *(Bytes8 *)((u8 *)rec + 0x14); /* PS1-layout */
    Position_add_rotated_offset((s16 *)((u8 *)sub + 0xC), &St03_slow_walk_start_fix[0].a, rec->f56, 0x100, 0, 0); /* PS1-layout */
    rec->f6E = 0x80;
    rec->fB0 = 0x80;
    rec->fB2 = 0x80;
    rec->f78 = PS1_A(St03_slow_walk_actor_collision_bounds);
    rec->rot_x = 0;
    rec->rot_z = 0;
    STG_SET_HALF_PAIR(rec->vel_x, rec->vel_y, 0, 0);
    STG_SET_HALF_PAIR(rec->vel_z, rec->f4A, 0, 0);
    rec->f10 = 0;
    rec->f08 = 1;
    rec->f09 = 0;
    STG_SET_BYTE_PAIR(rec->state, rec->f0B, 0, 0);
    Actor_anim_select_yaw_pose((u8 *)rec, 0, 0);
    St03_slow_walk_actor_frame_update(rec);
}

extern u32 St03_slow_walk_actor_mode_handlers[];
void Hit_queue_test(u8 *, s32, s32, u32);

/* Slot 1 of the slow-walk actor's kind table St03_slow_walk_actor_handlers (after its init St03_init_slow_walk_actor), every frame: snapshots pos/fix/rot, sets
 * colour 0x4210 and a rand() seed over sub.f2/sub.cnt, runs the f09 handler of St03_slow_walk_actor_mode_handlers (1 St03_step_slow_walk_to_near_object);
 * sub mask 0x01 resets f09, state and f0B. Then the animation restart or step, Shadow_queue_actor on f00 mask 0x02 and
 * Hit_queue_test(rec, 3, -1, 0). Same family as St03_fixed_point_walk_actor_frame_update (relocation-masked match). */
void St03_slow_walk_actor_frame_update(StgRec *rec) {
    u8 anim; /* NEEDED: u8 (fAC is a byte); a u32 or s32 local is 2 differing lines (formlint) */

    rec->prev_anim_id = rec->anim_id;
    ((StgMove *)rec)->pos2 = ((StgMove *)rec)->pos;
    ((StgMove *)rec)->fix2 = ((StgMove *)rec)->fix;
    ((StgMove *)rec)->rot2 = ((StgMove *)rec)->rot;
    rec->f15E = 0x4210;
    STG_SET_BYTE_PAIR_HALF(rec->sub.f2, rec->sub.cnt, rand());
    PS1_FN(StgFn, St03_slow_walk_actor_mode_handlers[rec->f09])(rec);
    if (rec->sub.flags & 1) {
        rec->f09 = 0;
        STG_SET_BYTE_PAIR(rec->state, rec->f0B, 0, 0);
        rec->sub.flags = rec->sub.flags & 0xFFFE;
    }
    anim = rec->anim_id;
    if (rec->prev_anim_id != anim) {
        Actor_anim_select_yaw_pose((u8 *)rec, (s32) anim, 0);
    } else {
        Actor_anim_tick_b(rec);
    }
    if (rec->f00 & 2) {
        Shadow_queue_actor((u8 *)rec, 0x30, 0x200, 0);
    }
    Hit_queue_test((u8 *)rec, 3, -1, 0);
}

/* Hands the record `rec` back to the 0x3C0-byte actor pool at D_8009F108: one call of Pool_defer_class20_free, which marks its slot for deferred release (a pending bit, masked by the in-use word) and clears its first byte; Pool_flush_pending_frees frees the slot later. */
void St03_defer_record_3C0_free_C934(StgRec *rec) {
    Pool_defer_class20_free((u8 *)rec);
}

/* When state is 0: state = 1 and fAC = 0; unlike the start-animation steps it starts no clip. The
 * Stg_advance_from_state_0_clear_fAC family (its b copy in st03 by the suffix rule): ten copies in st03, st05, st06, st0a and st0b (tools/families.py --extent). */
void Stg_advance_from_state_0_clear_fAC_b(StgRec *rec) {
    if (rec->state == 0) {
        rec->state++;
        rec->anim_id = 0;
    }
}

u8 *Nearobj_lookup_id(s32 arg);
void Actor_move_by_heading(u8 *arg0, s32 arg1, s32 arg2, s32 arg3);

/* Walks to the registered near object at speed 0x2C and plays the
 * step cue during the walk. Stops and sets 0x606 on arrival. */
void St03_step_slow_walk_to_near_object(StgRec *rec) {
    u8 entry_state; /* codegen: a byte copy of the state (lbu, then andi for the widened compares); an s32 or u32 local changes 9 lines and shrinks the function from 324 to 316 bytes */
    s32 state;
    s32 turn;
    s32 dx;
    s32 dz;
    u8 *target;

    entry_state = rec->state;
    state = entry_state; /* codegen: the compares use a widened signed copy of the byte (andi, then slti); comparing the u8 itself gives sltiu */
    if (state != 1) { /* codegen: the two-case switch is written as the compare chain the original dispatch produces (mode 1 first, then the range, then mode 0) */
        if (state >= 2) {
            return;
        }
        if (state != 0) {
            return;
        }
        rec->state = entry_state + 1;
        rec->anim_id = 1;
        rec->vel_x = 0x2C;
        rec->f64 = 0x20;
        target = Nearobj_lookup_id(rec->f0C);
        *(Bytes8 *)&rec->f354 = *(Bytes8 *)(target + 0x14); /* PS1-layout */
    }
    turn = Bearing_step_yaw((SVECTOR *)&rec->pos, (SVECTOR *)&rec->f354, rec->f56, rec->f64);
    rec->f56 = (rec->f56 + turn) & 0xFFF;
    Actor_move_by_heading((u8 *)rec, rec->vel_x, 0, 0);
    if (rec->fA6 == 1) {
        Sound_queue_command(0x10A, 0, 0);
    }
    dx = rec->pos.x - rec->f354.x;
    dz = rec->pos.z - rec->f354.z;
    if (dx * dx + dz * dz < 0x800) {
        rec->anim_id = 0;
        rec->vel_x = 0;
        rec->f64 = 0;
        rec->state++;
        Sce_flag_set(0x606);
    }
}

/* State machine on state, the same as Stg_anim_8_on_window_flag_a. 0: state++, fAC = 0, falls into 1. 1: when D_80098A58 has mask 0x200000 set, fAC = 8 and state++
 * (it returns either way). 2: when fA7 is negative, state goes back to 1 and fAC = 0. */
void Stg_anim_8_on_window_flag_b(StgRec *r) {
    u8 st;

    st = r->state;
    switch (st) {
    case 0:
        r->state = st + 1;
        r->anim_id = 0;
        /* fallthrough */
    case 1:
        if (D_80098A58 & 0x200000) {
            r->anim_id = 8;
            r->state = r->state + 1;
        }
        return;
    case 2:
        if (r->fA7 < 0) {
            r->state = st - 1;
            r->anim_id = 0;
        }
        break;
    }
}

s32 Sound_queue_command_at(s32 id, StgPos *pos);

/* Load the forest actor and start its scripted animation. Move and
 * update its animation each frame, restarting it on the cue in f0D. */
void Stg_step_forest_cued_actor(ObjHdr *rec) {
    switch (((StgRec *)rec)->f08) {
    case 0:
        ((StgRec *)rec)->f00 |= 2;
        Table_lookup_entry_stage((u8 *)rec, NULL);
        ((StgRec *)rec)->scale_xy = 0x021A021A;
        STG_SET_SCALEZ_COLOUR((StgRec *)rec, 0x21A, 0);
        ((StgRec *)rec)->f78 = 0;
        ((StgRec *)rec)->f10 = 0;
        ((StgRec *)rec)->f15E = 0x4210;
        ((StgRec *)rec)->vel_x = 0;
        ((StgRec *)rec)->vel_y = 0;
        ((StgRec *)rec)->vel_z = 0;
        ((StgRec *)rec)->accel_x = 0;
        ((StgRec *)rec)->accel_y = 0;
        ((StgRec *)rec)->f50 = 0;
        Actor_anim_select_yaw_pose((u8 *)rec, (s32)(s8)((StgRec *)rec)->f0E, 0);
        ((StgRec *)rec)->f0D = 0;
        ((StgRec *)rec)->f08++;
        break;
    case 1:
        if (((StgRec *)rec)->vel_x != 0) {
            if (!(*(u16 *)MEMMAP_PTR(SCRATCHPAD(0x2)) & 7)) {
                Sound_queue_command_at(0x10B, &((StgRec *)rec)->pos);
            }
            Actor_move_by_heading((u8 *)rec, (s32)((StgRec *)rec)->vel_x, 0, 0);
        }
        if (((StgRec *)rec)->f0D == 0) {
            Actor_anim_tick_b(rec);
        } else {
            Actor_anim_select_yaw_pose((u8 *)rec, (s32)(s8)((StgRec *)rec)->f0E, 0);
            ((StgRec *)rec)->f0D = 0;
        }
        Shadow_queue_actor((u8 *)rec, 0x30, 0x200, 0);
        break;
    }
}

void Stg_step_forest_dialog_lead(u8 *);
/* Per-frame update of the object whose step is Stg_step_forest_dialog_lead: saves the previous position, fixed-point
 * position and rotation (angle) blocks (+0x14 -> +0x2C, +0x1C -> +0x34, +0x54 -> +0x5C), runs the step, queues the
 * shadow (Shadow_queue_actor) when mask 0x02 of f00 is set, then updates the model (Actor_anim_tick_b) from the second frame
 * on (f09 counts the first). Same family (212 B) as St03_player_dialog_frame_update and
 * St03_forest_dialog_partner_frame_update. */
void St03_forest_dialog_lead_frame_update(ObjHdr *obj) {
    u8 *r = (u8 *)obj;

    *(Bytes8 *)(r + 0x2C) = *(Bytes8 *)(r + 0x14); /* PS1-layout */
    *(Quad4 *)(r + 0x34) = *(Quad4 *)(r + 0x1C); /* PS1-layout */
    *(Bytes8 *)(r + 0x5C) = *(Bytes8 *)(r + 0x54); /* PS1-layout */
    Stg_step_forest_dialog_lead(r);
    if (((StgRec *)obj)->f00 & 2) {
        Shadow_queue_actor(r, 0x30, 0x200, 0);
    }
    if (((StgRec *)obj)->f09 != 0) {
        Actor_anim_tick_b(r);
    } else {
        ((StgRec *)obj)->f09++;
    }
}
