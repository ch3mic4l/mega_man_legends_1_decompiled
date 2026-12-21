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
#include "psyq/libgpu.h"
#include "actorhelpers.h"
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
extern u32 D_800B5334;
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
void Scene_advance_script_record(void);
extern u8 D_800C4C48[];
extern u8 D_800C4C51;
extern u32 Scene_slot_actors[]; /* main's table of actor addresses */
void St03_init_forest_dialog_partner(StgRec *rec);

/* Run the second forest actor's side of the dialogue. Face the
 * lead actor and the player at their cues, reply, then reset the
 * actor after the scene clears. */
void Stg_step_forest_dialog_partner(u8 *rec) {
    StgRec *obj = (StgRec *)rec;
    PL_WORK *player = (PL_WORK *)Player_work;
    /* unused frame slot shared with the sibling functions Stg_step_forest_dialog_lead (forest_dialog_lead.c): the same 40 B frame, registers saved at sp+32/36, unused local area sp+16..31 */
    s32 pad[4]; /* unused: the original's frame is 16 bytes larger than the locals need */

    switch (obj->f08) {
    case 0:
        St03_init_forest_dialog_partner(obj);
        obj->f08 += 1;
        obj->f56 = (u16)obj->f56 + Bearing_step_yaw((SVECTOR *)&obj->pos, (SVECTOR *)&PS1_P(StgRec, Scene_slot_actors[0])->pos, obj->f56, 0x800);
        break;
    case 1:
        if (D_800C4C51 != 3) {
            break;
        }
        Actor_anim_select_yaw_pose((u8 *)obj, 8, 0);
        Moji_start_stage_message(0, 0xB5);
        obj->f09 = 0;
        obj->f08 += 1;
        break;
    case 3:
        if (D_800C4C51 != 5) {
            break;
        }
        obj->f56 = (u16)obj->f56 + Bearing_step_yaw((SVECTOR *)&obj->pos, (SVECTOR *)&player->pos, obj->f56, 0x800);
        obj->f08++; /* `++`, not `+= 1`: the latter loads f08 after f56 (3 lines) */
        break;
    case 4:
        Actor_anim_select_yaw_pose((u8 *)obj, 8, 0);
        Moji_start_stage_message(0, 0xB7);
        obj->f09 = 0;
        obj->f08 += 1;
        break;
    case 6:
        if (D_800C4C51 != 7) {
            break;
        }
        Actor_anim_select_yaw_pose((u8 *)obj, 8, 0);
        Moji_start_stage_message(0, 0xB9);
        obj->f09 = 0;
        obj->f08 += 1;
        break;
    case 2:
    case 5:
    case 7:
        if (D_80098A58 & 0x08000000) {
            break;
        }
        Scene_advance_script_record();
        obj->f08 += 1;
        break;
    case 8:
        if (D_800C4C48[0] != 0) {
            break;
        }
        obj->f0B = 0;
        obj->state = 0;
        obj->f09 = 0;
        obj->f08 = 0;
        obj->f0C = 0x5C;
        obj->f0F = 0;
        obj->f0E = 0;
        obj->f0D = 0;
        obj->f04 = 0;
        break;
    }
    Hit_queue_test((u8 *)obj, 1, -1, 0);
}

/* Case 0 of Stg_step_forest_dialog_partner: sets up the actor: turn step f64 = 0x80, mask 0x02 of f00, the model (Table_lookup_entry_stage with
 * &f03), scale and colour 0x4210, stands it on the floor (Record_height_probe into pos.y and the fixed-point f20), then animation 0
 * and f09 = 0. Same family as st04 St04_init_north_gate_camera_actor and St04_init_north_gate_tutorial_actor (relocation-masked match); St04_init_talk_npc is this set-up plus an f10 table. */
void St03_init_forest_dialog_partner(StgRec *rec) {
    s32 py;

    rec->f64 = 0x80;
    rec->f00 |= 2;
    Table_lookup_entry_stage((u8 *)rec, &rec->f03);
    rec->scale_xy = 0x02000200;
    STG_SET_SCALEZ_COLOUR(rec, 0x200, 0);
    rec->f15E = 0x4210;
    rec->f78 = 0;
    py = Record_height_probe((u8 *)rec);
    rec->pos.y = py;
    rec->f20 = (u32)py << 0x10;
    rec->f6E = 0;
    rec->fB0 = 0;
    rec->fB2 = 0;
    Actor_anim_select_yaw_pose((u8 *)rec, 0, 0);
    rec->f09 = 0;
}

/* Places the record at its start: f03 = 1, f00 |= 2, motion block cleared, colour words set, facing 0x800 (rot2 = rot),
 * position (-0x9C0, -1, -0x5277) with fix = fix2 = pos << 16, then frame setup, animation 0 and the next f08 step.
 * `motion` is the StgMove view of the same record. */
void Stg_init_fixed_position_object(StgRec *object) {
    StgMove *motion = (StgMove *)object;

    object->f03 = 1;
    STG_SET_SCALEZ_COLOUR(object, 0x200, 0);
    object->scale_xy = 0x02000200;
    STG_SET_HALF_PAIR(object->f64, object->f66, 0, 0); /* NEEDED: the original stores this word twice. */
    STG_SET_HALF_PAIR(object->rot_x, object->f56, 0, 0);
    STG_SET_HALF_PAIR(object->rot_z, object->f5A, 0, 0);
    motion->ang.x = 0;
    motion->ang.y = 0;
    STG_SET_HALF_PAIR(object->f64, object->f66, 0, 0);
    STG_SET_BYTE_QUAD(object->f70, object->f71, object->f72, object->f73, 0, 0, 0, 0);
    STG_SET_BYTE_QUAD(object->f74, object->f75, object->f76, object->f77, 0, 0, 0, 0);
    motion->rot.y = 0x800;
    object->f00 |= 2;
    motion->rot2 = motion->rot;
    motion->pos.x = -0x9C0;
    motion->pos.y = -1;
    motion->pos.z = -0x5277;
    object->f15E = 0x4210;
    motion->fix.x = motion->fix2.x = (u32)motion->pos.x << 0x10;
    motion->fix.z = motion->fix2.z = (u32)motion->pos.z << 0x10; /* z before y (Q3); in x, y, z order 6 lines differ (score 30) */
    motion->fix.y = motion->fix2.y = (u32)motion->pos.y << 0x10;
    Table_lookup_entry_stage((u8 *)object, &object->f03);
    Actor_anim_select_yaw_pose((u8 *)object, 0, 0);
    object->f08 = object->f08 + 1;
}

void Shadow_queue_actor(u8 *actor, s32 flags8, s32 div64, s32 top2);
void Actor_anim_tick_b(void *rec);
void Hit_queue_test(u8 *, s32, s32, u32);

/* Waits for the player to pass z=-0x5153, then requests the north Forest
 * scene (0x1F) and advances the actor state. Steps animation and queues
 * drawing and interaction work each frame. */
void St03_trigger_north_forest_scene(StgRec *actor) {
    if (D_800B51C8[0] < -0x5153) {
        Scene_start_transition(0x1F);
        actor->f08 = actor->f08 + 1;
    }
    Actor_anim_tick_b(actor);
    Shadow_queue_actor((u8 *)actor, 0x30, 0x200, 0);
    Hit_queue_test((u8 *)actor, 1, -1, 0);
}

s32 Sound_queue_command_at(s32, StgPos *);

/* After scene 0x1F starts, moves the actor along its heading and samples
 * ground height. While moving, plays cue 0x10D every eight ticks.
 * Applies any pending animation before drawing the actor. */
void Stg_step_forest_actor_footsteps(StgRec *actor) {
    s32 ground_y;

    if (actor->vel_x != 0) {
        if (!(*(u16 *)MEMMAP_PTR(SCRATCHPAD(0x2)) & 7)) {
            Sound_queue_command_at(0x10D, &actor->pos);
        }
        Actor_move_by_heading((u8 *)actor, actor->vel_x, 0, 0);
        ground_y = Record_height_probe((u8 *)actor);
        actor->pos.y = ground_y;
        actor->f20 = (u32)ground_y << 16;
    } else {
        Hit_queue_test((u8 *)actor, 1, -1, 0);
    }
    if (actor->f0D == 0) {
        Actor_anim_tick_b(actor);
    } else {
        Actor_anim_select_yaw_pose((u8 *)actor, (s8)actor->f0E, 0);
        actor->f0D = 0;
    }
    Shadow_queue_actor((u8 *)actor, 0x30, 0x200, 0);
}

extern u32 St03_north_forest_scene_actor_handlers[];

/* Runs the state handler of a stage record: calls the function that the table St03_north_forest_scene_actor_handlers holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void St03_dispatch_north_forest_scene_actor(ObjHdr *hdr) {
    StgRec *obj = (StgRec *)hdr;
    PS1_FN(StgFn, St03_north_forest_scene_actor_handlers[obj->f08])(obj);
}

typedef struct {
    u8 b[8];
} Bytes8; /* unaligned-capable 8-byte copy unit */

typedef void StgFnV1(StgRec *, s32);

extern u32 St03_actor_slot_handlers[];

/* Per-frame update: copies 8 bytes from +0x14 to +0x2C, fix to fix2 (all four words) and 8 bytes from +0x54 to +0x5C, calls the handler that the table
 * St03_actor_slot_handlers holds at f03 (second argument fix.w), and with f00 mask 0x02 set Shadow_queue_actor(rec, 0xC, 0x200, 0).
 * Entry of the kind table St03_pool_20_kind_10_subhandlers: keeps last frame's position, runs the handler row entry at the byte +3, draws the shadow with flag 2. */
void Stg_actor_slot_run(ObjHdr *h) {
    StgRec *rec = (StgRec *)h;
    StgMove *m = (StgMove *)rec;
    s32 fix_w;

    m->pos2 = m->pos;
    m->fix2.x = m->fix.x;
    m->fix2.y = m->fix.y;
    m->fix2.z = m->fix.z;
    fix_w = m->fix.w;
    m->fix2.w = fix_w;
    m->rot2 = m->rot;
    PS1_FN(StgFnV1, St03_actor_slot_handlers[rec->f03])(rec, fix_w);
    if (rec->f00 & 2) {
        Shadow_queue_actor((u8 *)rec, 0xC, 0x200, 0);
    }
}

extern u8 St03_talk_npc_collision_bounds[];
/* Init of a stage object (not known): f54/f58 = 0, f64 = 0x40, mask 0x02 of f00, Table_lookup_entry_stage, the scale words and colour 0x4210,
 * f78 = St03_talk_npc_collision_bounds; pos.y and the 16.16 f20 take the height Record_height_probe gives; f360 = 0xA, f44 = 0x80, f354.x = 0x80; the work fields (sub,
 * f350/f352, f362/f364, f6E, fB0, fB2, f10, f74, f46, f48, f09, f0C) are cleared. Same asm in st03, st0a, st0c and st10 (family F92).
 * Called by Stg_talk_npc_step (f08 0) and the overlay's other NPC states: the talking NPC's shared set-up (ground height, scale, colour, f78 row). */
void Stg_talk_npc_setup(u8 *rec) {
    StgRec *obj = (StgRec *)rec;
    s32 height;

    obj->rot_x = 0;
    obj->rot_z = 0;
    obj->f64 = 0x40;
    obj->f00 |= 2;
    Table_lookup_entry_stage((u8 *)obj, NULL);
    obj->scale_xy = 0x02000200;
    STG_SET_SCALEZ_COLOUR(obj, 0x200, 0);
    obj->f15E = 0x4210;
    obj->f78 = PS1_A(St03_talk_npc_collision_bounds);
    height = Record_height_probe((u8 *)obj);
    obj->pos.y = height;
    obj->f20 = (u32)(s32)(s16)height << 0x10;
    obj->f360 = 0xA;
    obj->vel_x = 0x80;
    obj->f6E = 0;
    obj->fB0 = 0;
    obj->fB2 = 0;
    obj->f10 = 0;
    obj->f362 = 0;
    obj->f364 = 0;
    obj->f74 = 0;
    STG_SET_HALF_BYTE_BYTE(obj->sub.flags, obj->sub.f2, obj->sub.cnt, 0, 0, 0);
    STG_SET_HALF_PAIR(obj->sub.f4, obj->sub.f6, 0, 0);
    obj->vel_y = 0;
    obj->vel_z = 0;
    STG_SET_HALF_PAIR(obj->f350, obj->f352, 0, 0);
    STG_SET_HALF_PAIR(obj->f354.x, obj->f354.y, 0x80, 0);
    obj->f09 = 0;
    obj->f0C = 0;
}
