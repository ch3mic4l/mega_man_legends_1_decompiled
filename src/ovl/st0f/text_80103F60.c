#include "common.h"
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
void Scene_clear_spawned_actor_tracking(void);
extern s32 D_800989FC;
extern s8 D_800C1B62[];
extern s32 St0f_scene_lock_slot_ids;
extern StgEnt8 St0f_area_lock_flag_rows[];
s16 Stg_near_move_speed(StgRec *, s32);
void Moji_work_stop_all(void);
s32 Moji_start_stage_message(s32, s32);
extern s8 D_800C1B10;
void Pool_defer_class20_free(u8 *rec);
extern s8 D_800B5320;
extern s32 St0f_pool_20_handler_rows;
extern s32 St0f_pool_40_handler_rows;
extern s32 St0f_pool_60_handlers;
extern s32 St0f_stage_effect_kind_handlers;
extern s32 St0f_pool_C0_handlers;
extern s32 St0f_pool_E0_handlers;
void St0f_install_scratchpad_tables(void);
void Stg_entry_finish_tracking_and_flags(void);
s32 Sce_flag_test(u32 flag);
typedef void StgArgFn(s32 *);
typedef s32 StgArgFnR(s32 *);
extern s32 D_800989F8;
extern u32 St0f_area_handler_rows[];
extern u32 St0f_flag_1FF_clear_entry_handlers[];
void Stg_area_handler_run(void);
void St0f_idle_area_entry_4D24_1(s32 *h);
void Scene_spawn_list(void *);
extern u8 St0f_area_0_entry_2_spawn_list[];
void St0f_spawn_list_set_FF_4D24_2(s32 *h);
void St0f_idle_area_entry_4D34_1(s32 *h);
extern u8 St0f_area_1_entry_2_spawn_list[];
void St0f_spawn_list_set_FF_4D34_2(s32 *h);
void St0f_step_finish_scene_phase(s32 *h);
void St0f_idle_area_entry_4D44_1(s32 *h);
extern u8 St0f_areas_2_to_3_entry_2_spawn_list[];
void St0f_spawn_list_set_FF_4D44_2(s32 *h);
void St0f_idle_area_entry_4D54_1(s32 *h);
void St0f_spawn_list_set_FF_4D54_2(s32 *h);
void St0f_idle_area_entry_4D64_1(s32 *h);
extern u8 St0f_areas_4_to_5_entry_2_spawn_list[];
void St0f_spawn_list_set_FF_4D64_2(s32 *h);
void St0f_idle_area_entry_4D74_1(s32 *h);
void St0f_spawn_list_set_FF_4D74_2(s32 *h);
extern u8 St0f_areas_6_to_7_entry_2_spawn_list[];
void St0f_spawn_list_set_FF_4D84_2(s32 *h);
void St0f_spawn_list_set_FF_4D94_2(s32 *h);
extern u8 St0f_area_8_entry_2_spawn_list[];
void St0f_spawn_list_set_FF_4DA4_2(s32 *h);
extern u8 St0f_area_9_entry_2_spawn_list[];
void St0f_spawn_list_set_FF_4DB4_2(s32 *h);
extern u8 St0f_area_10_entry_2_spawn_list[];
void St0f_spawn_list_set_FF_4DC4_2(s32 *h);
s32 Stg_flag_1FF_set(s32 *h);
extern u32 St0f_near_actor_handlers[];
void Stg_near_actor_run(ObjHdr *hdr);
void Stg_near_actor_release(StgRec *rec);
extern u32 St0f_idle_state_handlers[];
void Stg_idle_run(StgRec *obj);
extern u8 St0f_idle_wait_delays[][16];
s32 Stg_near_stand_anim(s32);
void Stg_idle_wait_start(StgRec *r);
s32 Stg_near_action_anim(s32);
void Stg_idle_wait(StgRec *r);
void Stg_idle_action_end(StgRec *r);
void Stg_idle_anim_wait(StgRec *r);
extern u32 St0f_near_mode1_state_handlers[];
void Stg_near_mode1_run(StgRec *obj);
void Stg_near_mode1_begin(StgRec *r);
extern u8 St0f_near_mode1_delays[][16];
extern u8 St0f_near_mode1_action_choices[];
s32 Stg_near_walk_anim(u8);
extern u8 St0f_near_mode1_turn_delays[];
void Stg_near_mode1_pick(StgRec *r);
u8 Stg_player_in_front_box(StgRec *, s32, s32);
void Stg_near_mode1_walk(StgRec *r);
void Stg_near_mode1_wait(StgRec *hdr);
s32 Bearing_step_toward_angle(s32, s32, s32);
void Stg_near_mode1_turn_around(StgRec *r);
void Stg_near_mode1_leg_end_turn(StgRec *r);
void Stg_near_mode1_action_start(StgRec *r);
void Stg_near_mode1_action_wait(StgRec *r);
void Stg_near_mode1_turn_home(StgRec *r);
void Stg_near_mode1_blocked_wait(StgRec *r);
void Stg_near_mode1_anim_wait(StgRec *r);
extern u32 St0f_near_mode2_state_handlers[];
void Stg_near_mode2_run(StgRec *obj);
void Stg_near_mode2_begin(StgRec *r);
extern u8 St0f_near_mode2_delays[][16];
extern u8 St0f_near_mode2_action_choices[];
void Stg_near_mode2_pick(StgRec *rec);
void Stg_near_mode2_wait(StgRec *hdr);
void Stg_near_mode2_turn_around(StgRec *r);
void Stg_near_mode2_blocked_wait(StgRec *r);
extern u32 St0f_wander_state_handlers[];
void Stg_wander_run(StgRec *obj);
void Stg_wander_init(StgRec *r);
void Stg_wander_wait(StgRec *hdr);
void Stg_wander_circle(StgRec *r);
void Stg_wander_turn(StgRec *r);
void Stg_wander_turn_away(StgRec *r);
extern u32 St0f_near_mode4_step_handlers[];
void Stg_near_mode4_run(StgRec *obj);
void Player_post_request(s32, s32, s32, s32);
void Stg_near_mode4_face_begin(StgRec *obj);
extern u32 D_80098A58;
extern s8 D_800987B0[];
void Stg_near_mode4_face_track(StgRec *obj);
void Stg_near_mode4_face_anim_wait(StgRec *r);
u8 Stg_near_face_skip_turn_back(StgRec *);
void Stg_near_mode4_face_end(StgRec *obj);
extern u32 St0f_near_mode5_step_handlers[];
void Stg_near_mode5_run(StgRec *obj);
void Stg_near_mode5_face_begin(StgRec *obj);
void Stg_near_mode5_face_track(StgRec *obj);
void Stg_near_mode5_face_end(StgRec *obj);
extern u32 St0f_near_mode6_step_handlers[];
void Stg_near_mode6_run(StgRec *obj);
void Stg_near_mode6_begin(StgRec *rec);
void Stg_near_mode6_behind_wait(StgRec *r);
void Stg_near_mode6_behind_end(StgRec *r);
extern u32 St0f_near_mode7_step_handlers[];
void Stg_near_mode7_run(StgRec *obj);
u32 Camera_is_blending(void);
void Stg_near_mode7_request_post(StgRec *r);
s32 Camera_move_end_scene_restore(void);
void Stg_near_mode7_face_track(StgRec *r);
void Stg_near_mode7_play_wait(StgRec *r);
extern u8 D_800B51B9;
extern u8 D_800B51BA;
void Stg_near_mode7_face_end(StgRec *r);
extern u32 St0f_near_mode8_step_handlers[];
void Stg_near_mode8_run(StgRec *obj);
void Stg_near_mode8_face_begin(StgRec *r);
void Stg_near_mode8_face_track(StgRec *r);
void Stg_near_mode8_face_end(StgRec *r);
extern u32 D_800B5334;
void Stg_near_selected_mode_set(StgRec *r);
extern u8 St0f_near_walk_speeds[];
void Shadow_queue_actor(u8 *actor, s32 flags8, s32 div64, s32 top2);
void Actor_anim_tick_b(void *rec);
extern u32 St0f_player_turn_sequence_states[];
void Stg_state_dispatch_frame_update(ObjHdr *h);
void Table_lookup_entry_stage(u8 *arg0, u8 *arg1);
void Actor_anim_select_yaw_pose(u8 *rec, s32 anim_id, s32 entry_idx);
s32 Record_height_probe(u8 *rec);
extern s32 St0f_turn_sequence_actor_reach_box;
void St0f_init_turn_sequence_actor(StgRec *r);
extern u32 St0f_talk_npc_kind_handlers[];
void Stg_kind_dispatch_frame_update(ObjHdr *h);
void St0f_init_talk_npc(StgRec *r);
void Hit_queue_test(u8 *rec, s32 kind, s32 arg, u32 val);
s32 Stg_talk_npc_wait_select_b(StgRec *);
s32 Stg_select_city_hall_dialogue(void);

/* Switch on f08, then Hit_queue_test(r, 1, -1, 0). Case 0: St0f_init_talk_npc(r), f08 += 1. Case 1: when Stg_talk_npc_wait_select_b(r) is non-zero, f08 += 1.
 * Case 2: turn = Bearing_step_yaw(&pos, &Player_work.pos, f56, f64), f56 = (f56 + turn) & 0xFFF; when (s16)turn is 0 and Camera_is_blending() is 0: Player_post_request(&pos, 3, 0, Stg_select_city_hall_dialogue()), Actor_anim_select_yaw_pose(r, 8, 0), f09 = 0, f08 += 1.
 * Case 3: when D_800987B0[0] is 0: Camera_move_end_scene_restore(), f08 += 1. Case 4: when Camera_is_blending() is 0: Player_work.fBD &= 0xBF, Player_work.f00 |= 2, f08 = 1. */
void Stg_talk_npc_step_via_request(StgRec *r) {
    PL_WORK *pl = (PL_WORK *)Player_work;
    s32 turn;

    switch (r->f08) {
    case 0:
        St0f_init_talk_npc(r);
        r->f08 += 1;
        break;
    case 1:
        if (Stg_talk_npc_wait_select_b(r) != 0) {
            r->f08 += 1;
        }
        break;
    case 2:
        turn = Bearing_step_yaw((SVECTOR *)&r->pos, (SVECTOR *)&pl->pos, r->f56, r->f64);
        r->f56 = (r->f56 + turn) & 0xFFF;
        if ((s16)turn == 0) {
            if (Camera_is_blending() == 0) {
                Player_post_request((s32)PS1_A(&r->pos), 3, 0, Stg_select_city_hall_dialogue());
                Actor_anim_select_yaw_pose((u8 *)r, 8, 0);
                r->f09 = 0;
                r->f08 += 1;
            }
        }
        break;
    case 3:
        if (D_800987B0[0] == 0) {
            Camera_move_end_scene_restore();
            r->f08 += 1;
        }
        break;
    case 4:
        if (Camera_is_blending() == 0) {
            pl->fBD &= 0xBF;
            pl->f00 |= 2;
            r->f08 = 1;
        }
        break;
    }
    Hit_queue_test((u8 *)r, 1, -1, 0);
}

/* Same switch as Stg_talk_npc_step_via_request with differences: case 2 passes 1 as the last argument of Player_post_request; case 3 waits for D_80098A58 to have no 0x08000000 mask instead of D_800987B0[0] == 0;
 * case 4 also sets f03 = 0 and calls Sce_flag_set(0x204). */
void St0f_step_npc_face_player_set_flag_204(StgRec *r) {
    PL_WORK *pl = (PL_WORK *)Player_work;
    s32 turn;

    switch (r->f08) {
    case 0:
        St0f_init_talk_npc(r);
        r->f08 += 1;
        break;
    case 1:
        if (Stg_talk_npc_wait_select_b(r) != 0) {
            r->f08 += 1;
        }
        break;
    case 2:
        turn = Bearing_step_yaw((SVECTOR *)&r->pos, (SVECTOR *)&pl->pos, r->f56, r->f64);
        r->f56 = ((u16)r->f56 + turn) & 0xFFF;
        if ((s16)turn == 0) {
            if (Camera_is_blending() == 0) {
                Player_post_request((s32)PS1_A(&r->pos), 3, 0, 1);
                Actor_anim_select_yaw_pose((u8 *)r, 8, 0);
                r->f09 = 0;
                r->f08 += 1;
            }
        }
        break;
    case 3:
        if (!(D_80098A58 & 0x08000000)) {
            Camera_move_end_scene_restore();
            r->f08 += 1;
        }
        break;
    case 4:
        if (Camera_is_blending() == 0) {
            pl->fBD &= 0xBF;
            pl->f00 |= 2;
            r->f08 = 1;
            r->f03 = 0;
            Sce_flag_set(0x204);
        }
        break;
    }
    Hit_queue_test((u8 *)r, 1, -1, 0);
}

void Sce_flag_select_in_group(u32 which);
void Scene_add_fade_step(s32 which);
void Moji_set_price(s32 value);
extern s16 Fade_timer;
extern s8 D_800C1B88;
void Sce_flag_clear(u32 id);
extern s32 St0f_talk_npc_reach_box;

/* Waits for the City Hall scene cue, requests message 0x21, then restores
 * the camera and player control. Sets the scene flags and queues the follow-up. */
void Stg_step_city_hall_message_21(StgRec *actor) {
    PL_WORK *player = (PL_WORK *)Player_work;

    switch (actor->f08) {
    case 0:
        St0f_init_talk_npc(actor);
        actor->f08 += 1;
        break;
    case 1:
        if (Fade_timer == 0) {
            actor->f08 += 1;
        }
        break;
    case 2:
        Moji_set_price(0x7D0);
        Player_post_request((s32)PS1_A(&actor->pos), 2, 0, 0x21);
        Actor_anim_select_yaw_pose((u8 *)actor, 8, 0);
        actor->f09 = 0;
        actor->f08 += 1;
        break;
    case 3:
        if (!(D_80098A58 & 0x08000000)) {
            Camera_move_end_scene_restore();
            actor->f08 += 1;
        }
        break;
    case 4:
        if (Camera_is_blending() == 0) {
            player->fBD &= 0xBF;
            player->f00 |= 2;
            Sce_flag_set(0x223);
            Sce_flag_set(0x214);
            Sce_flag_set(0x24C);
            Sce_flag_select_in_group(0x2E3);
            D_800C1B88 = 1;
            Scene_add_fade_step(0xA);
            actor->f08 = 1;
            actor->f03 = 0;
        }
        break;
    }
    Hit_queue_test((u8 *)actor, 1, -1, 0);
}

/* Init: f56 = 0xC00; f54 = 0; f58 = 0; f64 = 0x80; f48, f46 and f44 = 0; f00 |= 2; Table_lookup_entry_stage(r, 0); f158 = 0x1D701D7; the word at f15C = 0x1D7; f15E = 0x4210; f78 = 0;
 * v = Record_height_probe(r): pos.y = (s16)v and f20 = v << 16; f6E, fB0 and fB2 = 0; f10 = the address of St0f_talk_npc_reach_box; Sce_flag_clear(0x223); Actor_anim_select_yaw_pose(r, 0, 0); f09 = 0. */
void St0f_init_talk_npc(StgRec *r) {
    s32 v;

    r->f56 = 0xC00;
    r->rot_x = 0;
    r->rot_z = 0;
    r->f64 = 0x80;
    r->vel_z = 0;
    r->vel_y = 0;
    r->vel_x = 0;
    r->f00 |= 2;
    Table_lookup_entry_stage((u8 *)r, 0);
    r->scale_xy = 0x1D701D7;
    STG_SET_SCALEZ_COLOUR(r, 0x1D7, 0);
    r->f15E = 0x4210;
    r->f78 = 0;
    v = Record_height_probe((u8 *)r);
    r->pos.y = v;
    r->f20 = (u32)v << 16;
    r->f6E = 0;
    r->fB0 = 0;
    r->fB2 = 0;
    r->f10 = (s32)PS1_A(&St0f_talk_npc_reach_box);
    Sce_flag_clear(0x223);
    Actor_anim_select_yaw_pose((u8 *)r, 0, 0);
    r->f09 = 0;
}

extern s32 St0f_second_talk_camera_target[4];
s32 Bearing_between_svec(SVECTOR *a, SVECTOR *b);
extern s32 D_800A396C;
void Camera_move_start_scene_hold(s32 *, s32, s32, s32);
/* The Stg_talk_npc_wait_select family (same asm, tools/families.py --extent; m7-extfam3 r1): also st03, st04, st05, st06, st08, st0a, st0c, st10, st11, st12, st1b. The second copy in st0f (the suffix rule, docs/naming.md), with its own camera target St0f_second_talk_camera_target. */
/* The same function as st04's Stg_talk_npc_wait_select (identical asm: tools/families.py). */
s32 Stg_talk_npc_wait_select_b(StgRec *r) {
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
        St0f_second_talk_camera_target[0] = r->f180[0].vx;
        St0f_second_talk_camera_target[1] = r->f180[0].vy - 0x20;
        St0f_second_talk_camera_target[2] = r->f180[0].vz;
        Camera_move_start_scene_hold(St0f_second_talk_camera_target, 0x100, Bearing_between_svec((SVECTOR *)&pl->pos, (SVECTOR *)&r->pos) + 0x800, D_800A396C);
        return 1;
    }
    return 0;
}

s32 St0f_test_city_hall_choice_120(void);
s32 St0f_test_downtown_choice_26(void);

/* Selects the City Hall dialogue entry from scene flags and the two
 * remote stage records, updating the flags on branches that advance the scene. */
s32 Stg_select_city_hall_dialogue(void) {
    s32 message;

    message = 0x23;
    if (Sce_flag_test(0x222U) == 0) {
        Sce_flag_set(0x222U);
        return 0x22;
    }
    /* the callee returns a byte: the mask is kept (dropping it changes 10 lines, 472 -> 468 bytes) */
    if ((St0f_test_city_hall_choice_120() & 0xFF) == 0) {
        return 0x23;
    }
    if (Sce_flag_test(0x207U) != 0) {
        if (Sce_flag_test(0x223U) != 0) {
            return 0x24;
        }
    } else {
        if (Sce_flag_test(0x206U) != 0) {
            if (Sce_flag_test(0x205U) == 0) {
                message = 3;
                Sce_flag_set(0x24BU);
            } else {
                message = 4;
            }
            Sce_flag_set(0x207U);
            Sce_flag_set(0x223U);
            return message;
        }
        if (Sce_flag_test(0x204U) != 0) {
            return 2;
        }
        Sce_flag_set(0x204U);
        Sce_flag_set(0x236U);
        D_800C1B88 = 0;
        return 1;
    }
    /* byte result masked as in the original (plain form: 10 differing lines, 472 -> 468 bytes) */
    if ((St0f_test_downtown_choice_26() & 0xFF) == 0) {
        return 0x23;
    }
    if (Sce_flag_test(0x211U) != 0) {
        if (Sce_flag_test(0x223U) != 0) {
            return 0xB;
        }
    } else {
        if (Sce_flag_test(0x545U) != 0) {
            Sce_flag_clear(0x20AU);
            Sce_flag_clear(0x20BU);
            Sce_flag_clear(0x20CU);
            Sce_flag_clear(0x20DU);
            Sce_flag_clear(0x20EU);
            Sce_flag_clear(0x545U);
            Sce_flag_select_in_group(0x2E7);
            Scene_add_fade_step(9);
            Sce_flag_set(0x211U);
            Sce_flag_set(0x223U);
            Sce_flag_set(0x568U);
            return 9;
        }
        Sce_flag_set(0x209U);
        return 6;
    }
    if (Sce_flag_test(0x214U) != 0) {
        if (Sce_flag_test(0x223U) != 0) {
            message = 0xB;
        }
    }
    return message;
}

s32 Stage_choice_get_for_stage(s32 stage, s32 rec);

/* Checks City Hall record 0x120 for choice 3 after flag 0x1E.
 * The result controls the later City Hall dialogue entries. */
s32 St0f_test_city_hall_choice_120(void) {
    if (Sce_flag_test(0x1E) != 0) {
        return Stage_choice_get_for_stage(6, 0x120) == 3;
    }
    return 0;
}

/* Checks Downtown record 0x26 for choice 3 after flag 0x27.
 * The result controls the second branch of the City Hall dialogue. */
s32 St0f_test_downtown_choice_26(void) {
    if (Sce_flag_test(0x27) != 0) {
        return Stage_choice_get_for_stage(5, 0x26) == 3;
    }
    return 0;
}
