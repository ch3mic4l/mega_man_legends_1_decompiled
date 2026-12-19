#include "common.h"
#include "movecheck.h"
#include "ps1ptr.h"
#include "psyq/libgte.h"
#include "stgturn.h"
#include "stgmove.h"
#include "objhdr.h"
#include "ovl/stgrec.h"
#include "psyq/libc.h"
#include "memmap.h"
#include "playerpos.h"
#include "plwork.h"
#include "scene.h"
#include "actorhelpers.h"
#include "stage_id.h"
#include "ovl/st12_route.h"
void Stg_leash_obj_hover(StgRec *);
extern u8 St12_transition_33_spawn_list[];
void Scene_spawn_list(void *);
extern u8 St12_scene_spawn_list_a[];
s16 Stg_near_move_speed(StgRec *, s32);
void Moji_work_stop_all(void);
s32 Moji_start_stage_message(s32, s32);
extern s8 D_800C1B10;
void Pool_defer_class60_free(u8 *arg0);
void Pool_defer_class20_free(u8 *arg0);
void Pool_release_small_effect(u8 *arg0);
extern u8 St12_pool_20_handler_rows[];
extern u8 St12_pool_40_handler_rows[];
extern u8 St12_pool_60_handlers[];
extern u8 St12_stage_effect_kind_handlers[];
extern u8 St12_pool_C0_handlers[];
extern u8 St12_pool_E0_handlers[];
void Stg_install_kind_handlers(void);
extern u32 D_800989FC;
void Stg_clear_entry_word(void);
void St12_spawn_list_8798_once(StgRec *arg0);
void St12_spawn_list_87A0_once(StgRec *arg0);
void St12_idle_linked_group_cue_0(StgHdlRec *arg0);
void St12_idle_linked_group_cue_3(StgHdlRec *arg0);
void St12_idle_linked_group_cue_4(StgHdlRec *arg0);
void Stg_run_row_handler(StgHdlRec *arg0);
void St12_defer_record_48_free_1298(u8 *arg0);
extern u32 St12_tile_cube_handlers[];
void Stg_dispatch_tile_cube_state(ObjHdr *arg0);
void Stg_idle_tile_cube_5(StgRec *arg0);
void Stg_idle_tile_cube_6(StgRec *arg0);
void St12_idle_model_axes_0(StgRec *arg0);
void St12_idle_model_axes_2(StgRec *arg0);
extern u32 St12_near_actor_handlers[];
void Stg_near_actor_run(ObjHdr *arg0);
void Stg_near_actor_release(StgRec *arg0);
extern u32 St12_idle_state_handlers[];
void Stg_idle_run(StgRec *arg0);
extern u8 St12_idle_wait_delays[][16];
s32 Stg_near_stand_anim(s32);
void Stg_idle_wait_start(StgRec *arg0);
s32 Stg_near_action_anim(s32);
void Stg_idle_wait(StgRec *arg0);
void Stg_idle_action_end(StgRec *arg0);
void Stg_idle_anim_wait(StgRec *arg0);
extern u32 St12_near_mode1_state_handlers[];
void Stg_near_mode1_run(StgRec *arg0);
void Stg_near_mode1_begin(StgRec *arg0);
extern u8 St12_near_mode1_delays[][16];
extern u8 St12_near_mode1_action_choices[];
s32 Stg_near_walk_anim(u8);
extern u8 St12_near_mode1_turn_delays[];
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
extern u32 St12_near_mode2_state_handlers[];
void Stg_near_mode2_run(StgRec *arg0);
void Stg_near_mode2_begin(StgRec *arg0);
extern u8 St12_near_mode2_delays[][16];
extern u8 St12_near_mode2_action_choices[];
void Stg_near_mode2_pick(StgRec *arg0);
void Stg_near_mode2_wait(StgRec *arg0);
void Stg_near_mode2_turn_around(StgRec *arg0);
void Stg_near_mode2_blocked_wait(StgRec *arg0);
extern u32 St12_wander_state_handlers[];
void Stg_wander_run(StgRec *arg0);
void Stg_wander_init(StgRec *arg0);
void Stg_wander_wait(StgRec *arg0);
void Stg_wander_circle(StgRec *arg0);
void Stg_wander_turn(StgRec *arg0);
void Stg_wander_turn_away(StgRec *arg0);
extern u32 St12_near_mode4_step_handlers[];
void Stg_near_mode4_run(StgRec *arg0);
void Player_post_request(s32, s32, s32, s32);
void Stg_near_mode4_face_begin(StgRec *arg0);
extern u32 D_80098A58;
extern s8 D_800987B0[];
void Stg_near_mode4_face_track(StgRec *arg0);
void Stg_near_mode4_face_anim_wait(StgRec *arg0);
u8 Stg_near_face_skip_turn_back(StgRec *);
void Stg_near_mode4_face_end(StgRec *arg0);
extern u32 St12_near_mode5_step_handlers[];
void Stg_near_mode5_run(StgRec *arg0);
void Stg_near_mode5_face_begin(StgRec *arg0);
void Stg_near_mode5_face_track(StgRec *arg0);
void Stg_near_mode5_face_end(StgRec *arg0);
extern u32 St12_near_mode6_step_handlers[];
void Stg_near_mode6_run(StgRec *arg0);
void Stg_near_mode6_begin(StgRec *arg0);
void Stg_near_mode6_behind_wait(StgRec *arg0);
void Stg_near_mode6_behind_end(StgRec *arg0);
extern u32 St12_near_mode7_step_handlers[];
void Stg_near_mode7_run(StgRec *arg0);
u32 Camera_is_blending(void);
void Stg_near_mode7_request_post(StgRec *arg0);
s32 Camera_move_end_scene_restore(void);
void Stg_near_mode7_face_track(StgRec *arg0);
void Stg_near_mode7_play_wait(StgRec *arg0);
extern u8 D_800B51B9;
extern u8 D_800B51BA;
void Stg_near_mode7_face_end(StgRec *arg0);
extern u32 St12_near_mode8_step_handlers[];
void Stg_near_mode8_run(StgRec *arg0);
void Stg_near_mode8_face_begin(StgRec *arg0);
void Stg_near_mode8_face_track(StgRec *arg0);
void Stg_near_mode8_face_end(StgRec *arg0);
extern u32 D_800B5334;
void Stg_near_selected_mode_set(StgRec *arg0);
extern u8 St12_near_walk_speeds[];
void Stg_set_slot2_flag(u8 *arg0, u8 arg1);
void Stg_set_slot01_flags(u8 *arg0, u8 arg1);
extern u32 St12_npc_rise_away_handlers[];
void Stg_npc_rise_away_run(StgRec *arg0);
void Stg_leash_obj_wander(StgRec *arg0);
void Stg_leash_obj_release(StgRec *arg0);
void Stg_leash_obj_pick_wander(StgRec *arg0);
void St12_defer_record_3C0_free_5974(StgRec *arg0);
void Stg_walker_enter_step(StgRec *arg0);
extern u32 St12_actor_subtype_handlers[];
void Stg_dispatch_subtype(ObjHdr *arg0);
void St12_defer_record_10C_free_6BFC(StgRec *arg0);
void Cd_enqueue_7_id(u32);
s32 Sound_queue_command_at(s32 id, StgPos *pos);
void Stg_route_aim_point(StgRec *);
extern u8 St12_route_segment_origins[];
s32 Math_distance_3s16_rec(u8 *, u8 *);
/* The same function as st03's Stg_route_point_event (identical asm: tools/families.py).
 * Slot 3 of the route actor's mode table St12_route_actor_mode_handlers (indexed by f09; slot 2 Stg_route_turn_advance). */
void Stg_route_point_event(StgRec *obj) {
    St12Route *sub = (St12Route *)((u8 *)obj + 0xCC); /* PS1-layout */
    u8 st; /* matching form: u8 like the original's byte state; an s32 local changes 35 listing lines and shrinks the function from 1036 to 1032 bytes */

    switch (sub->point) {
    case 2:
        st = obj->state;
        if (st == 0) {
            if (!(D_80098A58 & 0x08000000)) {
                Moji_start_stage_message(0, 0x17);
                obj->vel_x = 0;
                obj->state = obj->state + 1;
            }
        } else if (st == 1) {
            if (!(sub->link_bits & 1) && !(D_80098A58 & 0x08000000)) {
                obj->state = st + 1;
                Cd_enqueue_7_id(0x140006);
            }
        } else if (st == 2) {
            Moji_start_stage_message(0, 0x16);
            obj->state = obj->state + 1;
        } else if (st == 3) {
            if (!(D_80098A58 & 0x08000000)) {
                obj->f09 = 0;
                Sound_queue_command_at(0x17C, &obj->pos);
                obj->vel_x = 0;
                Stg_route_aim_point(obj);
                obj->state = 0;
            }
        }
        break;
    case 5: /* matching form: cases 5 and 7 keep separate bodies; sharing one body with a mode-selected mask changes 45 listing lines and shrinks the function from 1036 to 1020 bytes */
        if (!(sub->link_bits & 2)) {
            obj->state = obj->state + 1;
        } else {
            if (((u8 *)sub)[0x23] == 0) { /* PS1-layout */
                Sound_queue_command_at(0x17D, &obj->pos);
                ((u8 *)sub)[0x23] = 1; /* PS1-layout */
            }
            obj->vel_x = 0;
        }
        if (obj->state != 0) {
            obj->f09 = 0;
            if (obj->vel_x == 0) {
                Sound_queue_command_at(0x17C, &obj->pos);
            }
            ((u8 *)sub)[0x23] = 0; /* PS1-layout */
            Stg_route_aim_point(obj);
            obj->state = 0;
        }
        break;
    case 7:
        if (!(sub->link_bits & 4)) {
            obj->state = obj->state + 1;
        } else {
            if (((u8 *)sub)[0x23] == 0) { /* PS1-layout */
                Sound_queue_command_at(0x17D, &obj->pos);
                ((u8 *)sub)[0x23] = 1; /* PS1-layout */
            }
            obj->vel_x = 0;
        }
        if (obj->state != 0) {
            obj->f09 = 0;
            if (obj->vel_x == 0) {
                Sound_queue_command_at(0x17C, &obj->pos);
            }
            ((u8 *)sub)[0x23] = 0; /* PS1-layout */
            Stg_route_aim_point(obj);
            obj->state = 0;
        }
        break;
    case 10:
        if (!(sub->link_bits & 8)) {
            obj->state = obj->state + 1;
        } else {
            if (((u8 *)sub)[0x23] == 0) { /* PS1-layout */
                Sound_queue_command_at(0x17D, &obj->pos);
                ((u8 *)sub)[0x23] = 1; /* PS1-layout */
            }
            obj->vel_x = 0;
        }
        if (obj->state != 0) {
            obj->f09 = 0;
            if (obj->vel_x == 0) {
                Sound_queue_command_at(0x17C, &obj->pos);
            }
            ((u8 *)sub)[0x23] = 0; /* PS1-layout */
            Stg_route_aim_point(obj);
            obj->state = 0;
            Cd_enqueue_7_id(0x140009);
        }
        break;
    case 12:
        if (obj->state == 0) {
            if (((u8 *)sub)[0x23] == 0) { /* PS1-layout */
                Sound_queue_command_at(0x17D, &obj->pos);
                ((u8 *)sub)[0x23] = 1; /* PS1-layout */
            }
            if (!(D_80098A58 & 0x08000000)) {
                s32 dist;
                obj->state = obj->state + 1;
                Moji_start_stage_message(0, 0x18);
                dist = Math_distance_3s16_rec(St12_route_segment_origins + sub->point * 8, St12_route_segment_origins + 0x10 + sub->point * 8);
                *(s32 *)((u8 *)sub + 0x10) = dist; /* PS1-layout */
                *(s32 *)((u8 *)sub + 0x14) = dist; /* PS1-layout */
                obj->vel_x = 0;
            }
        } else if (obj->state == 1) {
            if (!(D_80098A58 & 0x08000000)) {
                obj->f09 = 4;
                Sound_queue_command_at(0x17B, &obj->pos);
                obj->state = obj->state + 1;
            }
        } else {
            if (*(s8 *)((u8 *)sub + 0x21) != 0) { /* PS1-layout */
                *(s8 *)((u8 *)sub + 0x21) = *(s8 *)((u8 *)sub + 0x21) - 1; /* PS1-layout */
            } else {
                obj->f09 = 1;
                obj->accel_x = 0xF;
                Sound_queue_command_at(0x17E, &obj->pos);
                obj->state = 0;
            }
        }
        break;
    case 13:
        if (obj->vel_x > 0) {
            Actor_move_by_heading((u8 *)obj, obj->vel_x, 0, 0);
            obj->vel_x = (u16)obj->vel_x - (u16)obj->accel_x;
        } else {
            obj->f03 = 1;
            obj->vel_x = 0;
            obj->f08 = 0;
            obj->f09 = 0;
            obj->state = 0;
            D_800C1B89[0] = 0xC;
            D_800C1B8A[0] = 0;
        }
        break;
    default:
        obj->f09 = 0;
        Stg_route_aim_point(obj);
        break;
    }
}

void Stg_route_actor_hit_on_contact(StgMove *arg0);
extern u8 St12_route_segment_targets[];
/* When f44 is not 0x140: f44 += f4C (unsigned halfword). When f56 is not 0x800: f56 -= 10, clamped to at least 0x800. Then Position_add_rotated_offset(&pos, rec + 0x1C, f56 + 0x800, f44, 0, 0) and Stg_route_actor_hit_on_contact(rec); the word at 0xDC = Math_distance_3s16_rec(&pos, St12_route_segment_targets + byte 0xEC * 8). When that is below 0x25D: the words at 0xDC and 0xE0 = Math_distance_3s16_rec(&pos, St12_route_segment_targets + byte 0xEC * 8 - 8); f09 = 3; byte 0xED = 0x3C; the halfword at 0xEA = 0x400; f44 = 0.
 * Slot 4 of the route actor's mode table St12_route_actor_mode_handlers (indexed by f09; slot 2 Stg_route_turn_advance). */
void Stg_route_curve_to_point(StgRec *r) {
    St12Route *sub;
    s32 v;

    sub = (St12Route *)((u8 *)r + 0xCC) /* PS1-layout */;
    if (r->vel_x != 0x140) {
        r->vel_x = r->vel_x + (u16)r->accel_x;
    }
    if (r->f56 != 0x800) {
        r->f56 = r->f56 - 10;
        if (r->f56 < 0x800) {
            r->f56 = 0x800;
        }
    }
    Position_add_rotated_offset((s16 *)&r->pos, (s32 *)((u8 *)r + 0x1C) /* PS1-layout: three fixed-point words */, r->f56 + 0x800, r->vel_x, 0, 0);
    Stg_route_actor_hit_on_contact((StgMove *)r);
    v = Math_distance_3s16_rec((u8 *)&r->pos, St12_route_segment_targets + sub->point * 8);
    *(s32 *)((u8 *)sub + 0x10) /* PS1-layout */ = v;
    if (v < 0x25D) {
        v = Math_distance_3s16_rec((u8 *)&r->pos, St12_route_segment_targets + sub->point * 8 - 8);
        *(s32 *)((u8 *)sub + 0x10) /* PS1-layout */ = v;
        *(s32 *)((u8 *)sub + 0x14) /* PS1-layout */ = v;
        r->f09 = 3;
        ((u8 *)sub)[0x21] = 0x3C; /* PS1-layout */
        *(s16 *)((u8 *)sub + 0x1E) /* PS1-layout */ = 0x400;
        r->vel_x = 0;
    }
}

void Stage_idx_damage_hit_mask(s32 a, s32 b);
void Sce_flag_set(u32 n);
/* temp = Contact_probe_actor(obj); when non-zero: Stage_idx_hit_mask_hp(obj), Stage_idx_damage_hit_mask(temp, 0x8000), Sce_flag_set(0x30), Sce_flag_set(0x31C), Sound_queue_command_at(0x17F, &obj->pos). */
void Stg_route_actor_hit_on_contact(StgMove *obj) {
    s32 object_rec;

    s32 Sound_queue_command_at(s32 id, StgPos *pos);

    object_rec = Contact_probe_actor((u8 *)obj);
    if (object_rec != 0) {
        Stage_idx_hit_mask_hp(PS1_A(obj)); /* the original passes the record where the definition takes a hit word (its result is dropped) */
        Stage_idx_damage_hit_mask(object_rec, 0x8000);
        Sce_flag_set(0x30U);
        Sce_flag_set(0x31CU);
        Sound_queue_command_at(0x17F, &obj->pos);
    }
}

/* For each of the pointers at 0xCC, 0xD0, 0xD4, 0xD8 (in that order): when byte 2 of what it points to is not 0x33, clear the mask 0x01, 0x02, 0x04, 0x08 respectively in the byte at 0xEE.
 * Called by Stg_route_actor_step on each frame where f0C == 0, before its f09 mode handler. */
void Stg_route_actor_check_links(StgRec *obj) {
    if (PS1_P(u8, *(u32 *)((u8 *)obj + 0xCC))[2] != 0x33) { /* PS1-layout */
        ((St12Route *)((u8 *)obj + 0xCC))->link_bits &= 0xFE; /* PS1-layout */
    }
    if (PS1_P(u8, *(u32 *)((u8 *)obj + 0xD0))[2] != 0x33) { /* PS1-layout */
        ((St12Route *)((u8 *)obj + 0xCC))->link_bits &= 0xFD; /* PS1-layout */
    }
    if (PS1_P(u8, *(u32 *)((u8 *)obj + 0xD4))[2] != 0x33) { /* PS1-layout */
        ((St12Route *)((u8 *)obj + 0xCC))->link_bits &= 0xFB; /* PS1-layout */
    }
    if (PS1_P(u8, *(u32 *)((u8 *)obj + 0xD8))[2] != 0x33) { /* PS1-layout */
        ((St12Route *)((u8 *)obj + 0xCC))->link_bits &= 0xF7; /* PS1-layout */
    }
}

typedef struct {
    u8 b[8];
} Bytes8; /* unaligned-capable 8-byte copy unit */
extern u32 St12_facing_actor_handlers[];
void Hit_queue_test(u8 *, s32, s32, u32);
void Shadow_queue_actor(u8 *actor, s32 flags8, s32 div64, s32 top2);
/* The same function as st03's Stg_facing_actor_run (identical asm: tools/families.py).
 * Kind 1 of the two-entry kind table St12_actor_subtype_handlers (by f3): the per-frame wrapper of the standing actor whose state table holds Stg_facing_check. */
void Stg_facing_actor_run(StgFx *obj) {
    VECTOR scale;
    MATRIX *matrix;
    s32 saved_f28;
    s32 fx;
    s32 fy;
    s32 fz;

    *(Bytes8 *)((u8 *)obj + 0x2C) = *(Bytes8 *)((u8 *)obj + 0x14); /* PS1-layout */
    fx = ((StgMove *)obj)->fix.x;
    fy = ((StgMove *)obj)->fix.y;
    fz = ((StgMove *)obj)->fix.z;
    saved_f28 = ((StgRec *)obj)->f28;
    ((StgMove *)obj)->fix2.x = fx;
    ((StgMove *)obj)->fix2.y = fy;
    ((StgMove *)obj)->fix2.z = fz;
    ((StgRec *)obj)->f40 = saved_f28;
    *(Bytes8 *)((u8 *)obj + 0x5C) = *(Bytes8 *)((u8 *)obj + 0x54); /* PS1-layout */
    PS1_FN(StgFn, St12_facing_actor_handlers[((StgRec *)obj)->f08])((StgRec *)obj);
    matrix = (MATRIX *)((u8 *)obj + 0x8C); /* PS1-layout */
    RotMatrixYXZ((SVECTOR *)((u8 *)obj + 0x54), matrix); /* PS1-layout */
    scale.vx = 0x200;
    scale.vy = 0x200;
    scale.vz = 0x200;
    ScaleMatrix(matrix, &scale);
    *(Bytes8 *)((u8 *)obj + 0xAC) = *(Bytes8 *)((u8 *)obj + 0x14); /* PS1-layout */
    if (((StgRec *)obj)->f00 & 1) {
        Hit_queue_test((u8 *)obj, 1, -1, 0x20000008U);
    }
    if (((StgRec *)obj)->f00 & 2) {
        Shadow_queue_actor((u8 *)obj, 0x104, 0x200, 1);
    }
}

void Table_lookup_entry_stage(u8 *, u8 *);
extern u8 St12_route_and_facing_f78_data[];
extern u8 St12_route_and_facing_f10_data[];
/* The same function as st05's Stg_facing_actor_init (identical asm: tools/families.py).
 * Slot 0 of the facing actor's f08 table St12_facing_actor_handlers (slot 1 Stg_facing_check, slot 3 Stg_facing_actor_select_request; Stg_facing_actor_run dispatches it). */
void Stg_facing_actor_init(StgRec *obj) {
    /* the four clears at +0x44, +0x48, +0x64, +0x74 are word stores over the halfword/byte fields; narrower stores covering the same bytes grow the function 184 -> 200 bytes */
    *(StgPos *)((u8 *)obj + 0xAC) = obj->pos; /* PS1-layout */
    obj->rot_x = 0;
    obj->rot_z = 0;
    STG_SET_HALF_PAIR(obj->vel_x, obj->vel_y, 0, 0);
    STG_SET_HALF_PAIR(obj->vel_z, obj->f4A, 0, 0);
    STG_SET_HALF_PAIR(obj->f64, obj->f66, 0, 0);
    STG_SET_BYTE_QUAD(obj->f70, obj->f71, obj->f72, obj->f73, 0, 0, 0, 0);
    STG_SET_BYTE_QUAD(obj->f74, obj->f75, obj->f76, obj->f77, 0, 0, 0, 0);
    obj->f00 |= 6;
    Table_lookup_entry_stage((u8 *)obj, NULL);
    obj->f78 = (s32)PS1_A(St12_route_and_facing_f78_data);
    obj->f10 = (s32)PS1_A(St12_route_and_facing_f10_data);
    if (obj->f0D != 0) {
        obj->f08 = 3;
    } else {
        obj->f08 = 1;
    }
    obj->state = 0;
    obj->fB4 = 0x808080;
}

extern s8 Game_stage[];
extern s16 D_800B5206[];
extern s8 D_800C1B91;
/* Stg_facing_check: handler of a stage record (obj) that is the player's current selection (D_800B5334 holds its address), reached through the overlay's handler
 * table. In stage 0x1B (Game_stage[0]): while the state byte is 0 and obj is the selection, the selection is cleared and, if the player's heading D_800B5206 is
 * within 0x180 of obj's heading f56 (the difference plus 0x180 below 0x300, modulo 0x1000) and D_80098A58 does not have bit 27 set, Player_post_request is called for
 * the player record (0, 0, 0xD2) and the state becomes 1. When the state is nonzero (whether or not obj is still the selection) and bit 27 of D_80098A58 is clear, the low byte of D_80098A58: 0 sets D_800C1B91 = 1 and state 0;
 * 1 just sets state 0 (no other value changes anything). In every other stage: if obj is the selection, the selection is cleared and the same heading test sets D_800C1B91 = 1. What
 * D_800B5334, D_80098A58 bit 27 and D_800C1B91 stand for is not known. */
void Stg_facing_check(StgRec *obj) {
    /* codegen: the heading is read through a plain halfword view (not the struct member), so it is loaded after the store to D_800B5334 as in the original */
    s32 flags_lo;

    if (Game_stage[0] == STAGE_CARDON_FOREST_FLUTTER) {
        if (obj->state == 0) {
            if (D_800B5334 == PS1_A(obj)) {
                D_800B5334 = 0;
                if (((((((u16)D_800B5206[0] & 0xFFF) - (*(u16 *)((u8 *)obj + 0x56) & 0xFFF)) + 0x180) & 0xFFF) < 0x300) && !(D_80098A58 & 0x08000000)) { /* PS1-layout */
                    Player_post_request((s32)PS1_A(Player_work), 0, 0, 0xD2);
                    obj->state = 1;
                }
            }
        } else {
            if (!(D_80098A58 & 0x08000000)) {
                /* the mask is needed: without `& 0xFF` the function differs (1 differing line) */
                flags_lo = D_80098A58 & 0xFF;
                if (flags_lo == 0) {
                    D_800C1B91 = 1;
                    obj->state = 0;
                    return;
                }
                if (flags_lo == 1) {
                    obj->state = 0;
                    return;
                }
            }
        }
    } else if (D_800B5334 == PS1_A(obj)) {
        D_800B5334 = 0;
        if ((((((u16)D_800B5206[0] & 0xFFF) - (*(u16 *)((u8 *)obj + 0x56) & 0xFFF)) + 0x180) & 0xFFF) < 0x300) { /* PS1-layout */
            D_800C1B91 = 1;
        }
    }
}

/* Switch on state. 0: state++; the words at 0x44, 0x48 = 0; falls into 1. 1: when Player_work (Player_work) f184 is obj: Player_post_request(&pos, 0, 0, f0C), state++. 2: when D_800987B0[0] is 0: state = 1.
 * Slot 3 of the facing actor's f08 table (the second entry of St12_route_segment_origins; Stg_facing_actor_init picks it when f0D is nonzero): posts the player request without the heading test of Stg_facing_check. */
void Stg_facing_actor_select_request(StgRec *obj) {
    PL_WORK *pl = (PL_WORK *)Player_work;
    u32 record = obj->state;
    /* NEEDED (formlint): the & 0xFF mask; without it 10 differing lines, size 188 -> 184 B. */
    s32 state_index = record & 0xFF;

    switch (state_index) {
    case 0:
        obj->state = record + 1;
        STG_SET_HALF_PAIR(obj->vel_x, obj->vel_y, 0, 0);
        STG_SET_HALF_PAIR(obj->vel_z, obj->f4A, 0, 0);
        /* fallthrough */
    case 1:
        if (pl->f184 == PS1_A(obj)) {
            Player_post_request((s32)PS1_A(&obj->pos), 0, 0, obj->f0C);
            obj->state = obj->state + 1;
        }
        return;
    case 2:
        if (D_800987B0[0] == 0) {
            obj->state = 1;
        }
        break;
    }
}

/* Hands the record `rec` back to the 32-slot actor pool at Pool_class60_records (0x10C bytes a slot): one call of Pool_defer_class60_free, which marks its slot for deferred release (a pending bit, masked by the in-use word) and clears its first byte; Pool_flush_pending_frees frees the slot later. */
void St12_defer_record_10C_free_7B24(StgRec *rec) {
    Pool_defer_class60_free((u8 *)rec);
}

void Table_lookup_entry_alt(u8 *, u8 *);
extern VECTOR St12_circle_scale;

/* The circling state at 0xCC of the record: centre, turn speed, current angle and radius (PS1-layout: StgRec's fCC..fD4 are words there). */
typedef struct {
    s16 cx;         /* 0x00 (record 0xCC) */
    s16 cy;         /* 0x02 */
    s16 cz;         /* 0x04 */
    s16 spd;        /* 0x06 */
    s16 ang;        /* 0x08 */
    u8 pad0A[0x2];
    s32 radius;     /* 0x0C (record 0xD8) */
} StgOrbit;
PS1_LAYOUT(StgOrbit, 0x10);

/* Moves the record on a circle: the first call (f08 0) keeps the start position as the centre, the radius f0D * 10 and
 * the turn step f0E (negated when f0F is set) in the area at +0xCC; later calls step the angle and the heading and place
 * it on the circle; each call rebuilds the scaled matrix at +0x8C. Also in st0d, st1b. */
void Stg_circle_around_start_point(ObjHdr *h) {
    StgMove *m = (StgMove *)h;
    StgOrbit *o = (StgOrbit *)((u8 *)(StgRec *)m + 0xCC); /* PS1-layout */
    VECTOR scale;
    MATRIX *matrix;

    scale = St12_circle_scale;
    if (((StgRec *)m)->f08 == 0) {
        o->ang = 0x800;
        m->rot.x = 0;
        m->rot.z = 0;
        ((StgRec *)m)->f00 |= 6;
        o->cx = m->pos.x;
        o->cy = m->pos.y;
        o->cz = m->pos.z;
        o->radius = ((StgRec *)m)->f0D * 10;
        if (*(s8 *)&((StgRec *)m)->f0F == 0) {
            m->rot.y = 0x400;
            /* NEEDED (formlint plain variants): cast (s8) removed: 7 differing lines, size 732 ->
             * 728 B.
             */
            o->spd = (s8)((StgRec *)m)->f0E;
        } else {
            m->rot.y = 0xC00;
            o->spd = -(s8)((StgRec *)m)->f0E;
        }
        m->pos.x = o->cx + ((o->radius * rsin(0x800)) >> 12);
        m->pos.z = o->cz + ((o->radius * rcos(0x800)) >> 12);
        *(StgPos *)((u8 *)(StgRec *)m + 0xAC) = m->pos; /* PS1-layout */
        if (((StgRec *)m)->f0C == 0) {
            Table_lookup_entry_stage((u8 *)(StgRec *)m, 0);
        } else {
            Table_lookup_entry_alt((u8 *)(StgRec *)m, 0);
        }
        ((StgRec *)m)->fB4 = 0x808080;
        ((StgRec *)m)->f08 = ((StgRec *)m)->f08 + 1;
    } else {
        m->pos2 = m->pos;
        m->fix2 = m->fix;
        m->rot2 = m->rot;
        /* NEEDED (formlint plain variants): reread o->spd x2 cached in a new local of the field's
         * own type: 4 differing lines, size 732 -> 728 B.
         */
        o->ang = (o->ang + o->spd) & 0xFFF;
        m->rot.y = (m->rot.y + o->spd) & 0xFFF;
        m->pos.x = o->cx + ((o->radius * rsin(o->ang)) >> 12);
        m->pos.z = o->cz + ((o->radius * rcos(o->ang)) >> 12);
    }
    matrix = (MATRIX *)((u8 *)(StgRec *)m + 0x8C); /* PS1-layout */
    m->fix.x = (u32)m->pos.x << 0x10;
    m->fix.y = (u32)m->pos.y << 0x10;
    m->fix.z = (u32)m->pos.z << 0x10;
    RotMatrixYXZ((SVECTOR *)&m->rot, matrix);
    ScaleMatrix(matrix, &scale);
    *(StgPos *)((u8 *)(StgRec *)m + 0xAC) = m->pos; /* PS1-layout */
}

INCLUDE_RODATA("asm/us/ovl/st12/nonmatchings/text_801070D0", St12_circle_scale);
