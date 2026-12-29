#include "common.h"
#include "ps1ptr.h"
#include "psyq/libgte.h"
#include "stgturn.h"
#include "stgmove.h"
#include "ovl/stgrec.h"
#include "psyq/libc.h"
#include "memmap.h"
#include "scene.h"
#include "playerpos.h"
#include "plwork.h"
#include "objhdr.h"
#include "actoranim.h"
#include "nearobj.h"
#include "actorhelpers.h"
#include "psyq/libgpu.h"
#include "stgqueue.h"
#include "gamehelpers.h"
#include "movecheck.h"
void Scene_clear_spawned_actor_tracking(void);
extern s32 D_800989FC;
extern s8 D_800C1B62[];
extern s32 St11_scene_lock_slot_ids;
extern StgEnt8 St11_area_lock_flag_rows[];
extern u8 St11_scene_spawn_list_e[];
extern u8 St11_scene_spawn_list_d[];
extern u8 St11_scene_spawn_list_c[];
extern u8 St11_clozer_pair_release_spawn_list[];
void Scene_spawn_list(void *);
extern u8 St11_scene_spawn_list_a[];
void Pool_release_small_effect(u8 *rec);
s16 Stg_near_move_speed(StgRec *, s32);
void Moji_work_stop_all(void);
s32 Moji_start_stage_message(s32, s32);
extern s8 Game_work;
void Pool_defer_class20_free(u8 *rec);
extern u8 St11_pool_20_handler_rows[];
extern u8 St11_pool_40_handler_rows[];
extern u8 St11_pool_60_handlers[];
extern u8 St11_effect_kind_handlers[];
extern u8 St11_pool_C0_handlers[];
extern u8 St11_pool_E0_handlers[];
void Stg_install_kind_handlers(void);
void Stg_entry_finish_tracking_and_flags(void);
void St11_spawn_list_9B8C_once(StgRec *obj);
void St11_spawn_list_9B94_once(StgRec *obj);
void St11_spawn_list_9B9C_once(StgRec *obj);
void St11_spawn_list_9BA4_once(StgRec *obj);
void St11_spawn_list_9BAC_once(StgRec *obj);
void St11_defer_record_3C0_free_0A50(u8 *rec);
extern u32 St11_near_actor_handlers[];
void Stg_near_actor_run(ObjHdr *hdr);
void Stg_near_actor_release(StgRec *rec);
extern u32 St11_idle_state_handlers[];
void Stg_idle_run(StgRec *obj);
extern u8 St11_idle_wait_delays[][16];
s32 Stg_near_stand_anim(s32);
void Stg_idle_wait_start(StgRec *obj);
s32 Stg_near_action_anim(s32);
void Stg_idle_wait(StgRec *obj);
void Stg_idle_action_end(StgRec *obj);
void Stg_idle_anim_wait(StgRec *obj);
extern u32 St11_near_mode1_state_handlers[];
void Stg_near_mode1_run(StgRec *obj);
void Stg_near_mode1_begin(StgRec *obj);
extern u8 St11_near_mode1_delays[][16];
extern u8 St11_near_mode1_action_choices[];
s32 Stg_near_walk_anim(u8);
extern u8 St11_near_mode1_turn_delays[];
void Stg_near_mode1_pick(StgRec *rec);
u8 Stg_player_in_front_box(StgRec *, s32, s32);
void Stg_near_mode1_walk(StgRec *obj);
void Stg_near_mode1_wait(StgRec *hdr);
s32 Bearing_step_toward_angle(s32, s32, s32);
void Stg_near_mode1_turn_around(StgRec *obj);
void Stg_near_mode1_leg_end_turn(StgRec *obj);
void Stg_near_mode1_action_start(StgRec *obj);
void Stg_near_mode1_action_wait(StgRec *rec);
void Stg_near_mode1_turn_home(StgRec *obj);
void Stg_near_mode1_blocked_wait(StgRec *obj);
void Stg_near_mode1_anim_wait(StgRec *obj);
extern u32 St11_near_mode2_state_handlers[];
void Stg_near_mode2_run(StgRec *obj);
void Stg_near_mode2_begin(StgRec *obj);
extern u8 St11_near_mode2_delays[][16];
extern u8 St11_near_mode2_action_choices[];
void Stg_near_mode2_pick(StgRec *rec);
void Stg_near_mode2_wait(StgRec *hdr);
void Stg_near_mode2_turn_around(StgRec *obj);
void Stg_near_mode2_blocked_wait(StgRec *obj);
extern u32 St11_wander_state_handlers[];
void Stg_wander_run(StgRec *obj);
void Stg_wander_init(StgRec *obj);
void Stg_wander_wait(StgRec *hdr);
void Stg_wander_circle(StgRec *obj);
void Stg_wander_turn(StgRec *obj);
void Stg_wander_turn_away(StgRec *obj);
extern u32 St11_near_mode4_step_handlers[];
void Stg_near_mode4_run(StgRec *obj);
void Player_post_request(s32, s32, s32, s32);
void Stg_near_mode4_face_begin(StgRec *obj);
extern u32 D_80098A58;
extern s8 D_800987B0[];
void Stg_near_mode4_face_track(StgRec *obj);
void Stg_near_mode4_face_anim_wait(StgRec *obj);
u8 Stg_near_face_skip_turn_back(StgRec *);
void Stg_near_mode4_face_end(StgRec *obj);
extern u32 St11_near_mode5_step_handlers[];
void Stg_near_mode5_run(StgRec *obj);
void Stg_near_mode5_face_begin(StgRec *obj);
void Stg_near_mode5_face_track(StgRec *obj);
void Stg_near_mode5_face_end(StgRec *obj);
extern u32 St11_near_mode6_step_handlers[];
void Stg_near_mode6_run(StgRec *obj);
void Stg_near_mode6_begin(StgRec *rec);
void Stg_near_mode6_behind_wait(StgRec *obj);
void Stg_near_mode6_behind_end(StgRec *obj);
extern u32 St11_near_mode7_step_handlers[];
void Stg_near_mode7_run(StgRec *obj);
u32 Camera_is_blending(void);
void Stg_near_mode7_request_post(StgRec *rec);
s32 Camera_move_end_scene_restore(void);
void Stg_near_mode7_face_track(StgRec *obj);
void Stg_near_mode7_play_wait(StgRec *obj);
extern u8 D_800B51B9;
extern u8 D_800B51BA;
void Stg_near_mode7_face_end(StgRec *obj);
extern u32 St11_near_mode8_step_handlers[];
void Stg_near_mode8_run(StgRec *obj);
void Stg_near_mode8_face_begin(StgRec *obj);
void Stg_near_mode8_face_track(StgRec *obj);
void Stg_near_mode8_face_end(StgRec *obj);
extern u32 D_800B5334;
void Stg_near_selected_mode_set(StgRec *record);
extern u8 St11_near_walk_speeds[];
void Stg_talk_npc_setup(StgRec *r);
void Actor_anim_select_yaw_pose(u8 *, s32, s32);
void Stg_set_slot01_flags(u8 *obj_bytes, u8 enabled);
void Stg_set_slot2_flag(u8 *obj_bytes, u8 enabled);
s32 Stg_npc_move_or_free(StgRec *obj, u32 *out);
void Stg_npc_set_turn_rate(StgRec *, s32);
void Stg_npc_pick_mode_by_distance(StgRec *obj);
void Stg_npc_turn_back_after_hits(StgRec *, s32);
/* The roaming NPC's group at +0x348 of its record as Stg_roaming_npc_step and Stg_npc_set_turn_rate reach it from one base held in a
 * register (PS1-layout: offsets from 0x348 in the comments): the StgSub group, which Stg_roaming_npc_step clears as one word at the end
 * of each frame (as Stg_talk_npc_setup in area_spawns_and_near_actors.c clears it at set-up), and the three per-frame turn steps (StgRec f360, f362, f364),
 * which Stg_npc_set_turn_rate sets (0, the turn rate, 0) and Stg_roaming_npc_step adds to rot_x, f56 and rot_z (modes 1 and 6). */
typedef struct {
    StgSub sub;     /* 0x00 (StgRec sub) */
    u8 pad8[0x10];
    u16 turn_x;     /* 0x18 (StgRec f360), the step added to rot_x */
    u16 turn_y;     /* 0x1A (StgRec f362), the step added to f56: the turn rate */
    u16 turn_z;     /* 0x1C (StgRec f364), the step added to rot_z */
} St11NpcTurn348;
PS1_LAYOUT(St11NpcTurn348, 0x1E);

/* The same function as st05's Stg_roaming_npc_step (identical asm: tools/families.py). */
void Stg_roaming_npc_step(StgRec *obj, s32 unused) {
    u32 record;
    St11NpcTurn348 *turn;
    PL_WORK *pl;
    s32 y;
    s32 fa4;
    s32 py;

    turn = (St11NpcTurn348 *)((u8 *)obj + 0x348); /* PS1-layout */
    pl = (PL_WORK *)Player_work;
    switch (obj->f08) {
    case 0:
        Stg_talk_npc_setup(obj);
        Actor_anim_select_yaw_pose((u8 *)obj, 1, 0);
        Stg_set_slot01_flags((u8 *)obj, 0);
        Stg_set_slot2_flag((u8 *)obj, 1);
        obj->f08 = 1;
        break;
    case 1:
        obj->rot_x = ((u16)obj->rot_x + turn->turn_x) & 0xFFF;
        obj->f56 = ((u16)obj->f56 + turn->turn_y) & 0xFFF;
        obj->rot_z = ((u16)obj->rot_z + turn->turn_z) & 0xFFF;
        /* the & 0xFF on Stg_npc_move_or_free's result is kept in all five tests of this function: without it 44 lines change (1088 -> 1068 bytes) */
        if (Stg_npc_move_or_free(obj, &record) & 0xFF) {
            return;
        }
        y = Record_height_probe((u8 *)obj);
        obj->pos.y = y;
        obj->f20 = (u32)y << 16;
        if (record != 0) {
            Stg_npc_set_turn_rate(obj, record);
        }
        Stg_npc_pick_mode_by_distance(obj);
        Actor_anim_tick_b(obj);
        if (obj->f09 == 0) {
            obj->f08 = 2;
        } else {
            obj->f09--;
        }
        break;
    case 2:
        if (obj->f09 == 0xA) {
            Stg_npc_set_turn_rate(obj, 0);
            obj->f08 = 1;
            obj->f09 = rand() & 0x3F;
        }
        Stg_npc_pick_mode_by_distance(obj);
        obj->f09++;
        break;
    case 3:
        /* the (s16) is kept: without it 40 lines change (1088 -> 1080 bytes) */
        record = (s16)Bearing_step_yaw((SVECTOR *)&pl->pos, (SVECTOR *)&obj->pos, obj->f56, obj->f64);
        obj->f56 = ((u16)obj->f56 + record) & 0xFFF;
        if (Stg_npc_move_or_free(obj, &record) & 0xFF) { /* 38 lines change without the & 0xFF (1088 -> 1084 bytes) */
            return;
        }
        y = Record_height_probe((u8 *)obj);
        obj->pos.y = y;
        obj->f20 = (u32)y << 16;
        if (record != 0) {
            Stg_npc_set_turn_rate(obj, record);
        }
        Stg_npc_pick_mode_by_distance(obj);
        goto animate; /* the shared animation step: separate calls compile to a different delay-slot layout */
    case 4:
        fa4 = obj->fA4;
        if (fa4 == 0 || fa4 == 8) {
            Sound_queue_command_at(0x109, &obj->pos);
            Actor_anim_select_yaw_pose((u8 *)obj, 4, 0);
            Stg_set_slot01_flags((u8 *)obj, 1);
            Stg_set_slot2_flag((u8 *)obj, 1);
            obj->vel_y = -0x100;
            obj->f74 = 1;
            obj->f08++;
        } else {
            Actor_anim_tick_b(obj);
        }
        if (Stg_npc_move_or_free(obj, &record) & 0xFF) { /* 36 lines change without the & 0xFF (1088 -> 1084 bytes) */
            return;
        }
        y = Record_height_probe((u8 *)obj);
        obj->pos.y = y;
        obj->f20 = (u32)y << 16;
        if (record != 0) {
            Stg_npc_set_turn_rate(obj, record);
        }
        break;
    case 5:
        if (obj->fA7 < 0) {
            Actor_anim_select_yaw_pose((u8 *)obj, 3, 0);
            Stg_set_slot01_flags((u8 *)obj, 1);
            Stg_set_slot2_flag((u8 *)obj, 0);
            obj->f08++;
        } else {
            Actor_anim_tick_b(obj);
        }
        if (Stg_npc_move_or_free(obj, &record) & 0xFF) { /* 34 lines change without the & 0xFF (1088 -> 1084 bytes) */
            return;
        }
        if (record != 0) {
            Stg_npc_set_turn_rate(obj, record);
        }
        break;
    case 6:
        obj->f56 = ((u16)obj->f56 + turn->turn_y) & 0xFFF;
        /* the (s16) is kept: without it 33 lines change (1088 -> 1080 bytes) */
        record = (s16)Record_height_probe((u8 *)obj) - 0x258;
        py = obj->pos.y;
        if (record < (u32)py) {
            obj->vel_y = -0x100;
        } else if ((u32)py < record) {
            obj->vel_y = 0x40;
        } else {
            obj->vel_y = 0;
        }
        if (Stg_npc_move_or_free(obj, &record) & 0xFF) { /* 30 lines change without the & 0xFF (1088 -> 1084 bytes) */
            return;
        }
        if (record != 0 || !(obj->f09 & 0x3F)) {
            Stg_npc_set_turn_rate(obj, record);
        }
        Stg_npc_turn_back_after_hits(obj, record);
        obj->f09++;
        goto animate; /* the shared animation step: separate calls compile to a different delay-slot layout */
    case 8:
        record = Bearing_step_toward_angle(obj->f66, obj->f56, obj->f64);
        obj->f56 = ((u16)obj->f56 + record) & 0xFFF;
        if (record == 0) {
            obj->f08 = 6;
        }
animate:
        Actor_anim_tick_b(obj);
        break;
    }
    STG_SET_HALF_BYTE_BYTE(turn->sub.flags, turn->sub.f2, turn->sub.cnt, 0, 0, 0); /* one word store over flags, f2 and cnt */
}

void Hit_queue_test(u8 *rec, s32 kind, s32 arg, u32 val);
s32 Stg_talk_npc_wait_select(StgRec *r);

/* Switch on f08. 0: Stg_talk_npc_setup(r); f08++. 1: when Stg_talk_npc_wait_select(r) is non-zero: f08++. 2: ret = Bearing_step_yaw(&r->pos, &pl->pos, f56, f64); f56 = (f56 + ret) & 0xFFF; when the low 16 bits of ret are 0 and Camera_is_blending() is 0: Moji_start_stage_message(0, 0x2A); Actor_anim_select_yaw_pose(r, 8, 0); f09 = 0; f08++. 3: when D_80098A58 mask 0x08000000 is clear: Camera_move_end_scene_restore(); f08++. 4: when Camera_is_blending() is 0: pl->fBD &= 0xBF; pl->f00 |= 2; f08 = 1. Then Hit_queue_test(r, 1, -1, 0).
 * Slot 1 of the two-entry actor handler table St11_actor_slot_handlers. */
void Stg_talk_npc_step(StgRec *r, s32 unused) {
    PL_WORK *pl = (PL_WORK *)Player_work;
    s32 turn;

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
        turn = Bearing_step_yaw((SVECTOR *)&r->pos, (SVECTOR *)&pl->pos, r->f56, r->f64);
        r->f56 = ((u16)r->f56 + turn) & 0xFFF;
        if (((u32)turn << 0x10) == 0) {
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

/* Writes the halfwords at 0x360, 0x362, 0x364 of the record (0x348 + 0x18, 0x1A, 0x1C): 0, v, 0. hit_flags = 0: v = (((rand() * scratchpad halfword at 0x2) & 0xF) - 8) * 4. Otherwise v = f362, replaced by 0x10 when (hit_flags >> 12) mask 1 is set, then negated when (hit_flags >> 12) mask 2 is set.
 * Called by the roaming NPC with Stg_npc_move_or_free's collision bits: 0 picks a random wander turn, bit 0x1000 sets the turn to 0x10 and bit 0x2000 negates the selected turn (the stored +0x362 rate when 0x1000 is clear); the rate goes to the sub-record's +0x1A, which mode 1 adds to f56 each frame. */
void Stg_npc_set_turn_rate(StgRec *obj, s32 hit_flags) {
    s32 direction_flags;
    s32 signed_velocity;
    u32 velocity;
    St11NpcTurn348 *turn;

    velocity = (u16)obj->f362; /* NEEDED: the (u16) zero-extends f362 into the u32 local (formlint: 1 differing line without it) */
    turn = (St11NpcTurn348 *)((u8 *)obj + 0x348); /* PS1-layout */
    if (hit_flags == 0) {
        velocity = (((rand() * *(u16 *)MEMMAP_PTR(SCRATCHPAD(0x2))) & 0xF) - 8) * 4;
    } else {
        direction_flags = hit_flags >> 0xC;
        if (direction_flags & 1) {
            velocity = 0x10;
        }
        if (direction_flags & 2) {
            /* NEEDED (formlint plain variants): cast (s16) removed: 3 differing lines, size 136 ->
             * 132 B.
             */
            signed_velocity = (s16)velocity;
            velocity = -signed_velocity;
        }
    }
    turn->turn_x = 0;
    turn->turn_y = velocity;
    turn->turn_z = 0;
}

/* dist = Actor_position_distance(Player_work, obj). dist < 0x258: when dist < 0x190, f08 = 4; otherwise, when f08 is not 3: f08 = 3, Actor_anim_select_yaw_pose(obj, 2, 0), Stg_set_slot01_flags(obj, 0), Stg_set_slot2_flag(obj, 1). dist >= 0x258: when f08 is not 1 or 2: f08 = 1, Actor_anim_select_yaw_pose(obj, 1, 0), Stg_set_slot01_flags(obj, 0), Stg_set_slot2_flag(obj, 1).
 * Called by the NPC state machine at slot 0 of the talking NPC's table: picks f08 (1, 3 or 4) by the player's distance, starting the matching animation. */
void Stg_npc_pick_mode_by_distance(StgRec *obj) {
    u32 dist;

    dist = Actor_position_distance((Pos14 *)Player_work, (Pos14 *)obj);
    if (dist < 0x258) {
        if (dist < 0x190) {
            if (obj->f08 != 4) {
                obj->f08 = 4;
            }
        } else if (obj->f08 != 3) {
            obj->f08 = 3;
            /* the three calls are repeated in both arms: a shared tail changes the branch layout */
            Actor_anim_select_yaw_pose((u8 *)obj, 2, 0);
            Stg_set_slot01_flags((u8 *)obj, 0);
            Stg_set_slot2_flag((u8 *)obj, 1);
        }
    } else if ((u32)(obj->f08 - 1) >= 2) {
        obj->f08 = 1;
        Actor_anim_select_yaw_pose((u8 *)obj, 1, 0);
        Stg_set_slot01_flags((u8 *)obj, 0);
        Stg_set_slot2_flag((u8 *)obj, 1);
    }
}

/* The slot flag byte f107 (0x107) = 0 when enabled is non-zero, else -1. */
void Stg_set_slot2_flag(u8 *obj_bytes, u8 enabled) {
    StgRec *rec = (StgRec *)obj_bytes; /* the callers (Stg_roaming_npc_step, Stg_npc_pick_mode_by_distance, Stg_npc_rise_away_init) pass their StgRec as bytes */

    if (enabled) {
        rec->f107 = 0;
    } else {
        rec->f107 = -1;
    }
}

/* The slot flag bytes fFF and f103 (0xFF, 0x103) = 0 when enabled is non-zero, else -1. */
void Stg_set_slot01_flags(u8 *obj_bytes, u8 enabled) {
    StgRec *rec = (StgRec *)obj_bytes; /* the callers (Stg_roaming_npc_step, Stg_npc_pick_mode_by_distance, Stg_npc_rise_away_init) pass their StgRec as bytes */

    if (enabled) {
        rec->fFF = 0;
        rec->f103 = 0;
    } else {
        rec->fFF = -1;
        rec->f103 = -1;
    }
}

extern s32 St11_talk_camera_target[4];
s32 Bearing_between_svec(SVECTOR *a, SVECTOR *b);
extern s32 D_800A396C;
void Camera_move_start_scene_hold(s32 *, s32, s32, s32);
/* The same function as st04's Stg_talk_npc_wait_select (identical asm: tools/families.py).
 * State 1 of Stg_talk_npc_step: waits for the player to pick this record. */
s32 Stg_talk_npc_wait_select(StgRec *obj) {
    PL_WORK *pl = (PL_WORK *)Player_work;
    SVECTOR *pos;
    SVECTOR *ppos;

    if (PS1_RAM_REF(u32, D_800B5334) == PS1_A(obj)) {
        pos = (SVECTOR *)&obj->pos;
        ppos = (SVECTOR *)&pl->pos;
        /* |angle| >> 3: the call is repeated in the condition and in each arm (no shared temporary) */
        obj->f64 = ((s16)Bearing_step_yaw(pos, ppos, obj->f56, 0x800) < 0) ? ((u32)-(s16)Bearing_step_yaw(pos, ppos, obj->f56, 0x800) >> 3)
                                                                     : ((s16)Bearing_step_yaw(pos, ppos, obj->f56, 0x800) >> 3);
        pl->f184 = 0;
        pl->f00 &= 0xFD;
        pl->fBD |= 0x40;
        St11_talk_camera_target[0] = obj->f180[0].vx;
        St11_talk_camera_target[1] = obj->f180[0].vy - 0x20;
        St11_talk_camera_target[2] = obj->f180[0].vz;
        Camera_move_start_scene_hold(St11_talk_camera_target, 0x100, Bearing_between_svec((SVECTOR *)&pl->pos, (SVECTOR *)&obj->pos) + 0x800, D_800A396C);
        return 1;
    }
    return 0;
}

/* When advance is non-zero: f0C++; when (s8)f0C >= 0x3D: f0C = 0; f08 = 8; f66 = (f56 + (rand() & 0x3F) + 0x7D0) & 0xFFF.
 * Called by the roaming NPC's hover mode 6 with Stg_npc_move_or_free's collision bits: after 0x3D frames with a hit it sends the NPC to mode 8, which turns it to the new heading f66 (about half a turn away) and returns to mode 6. */
void Stg_npc_turn_back_after_hits(StgRec *obj, s32 advance) {
    s32 r;

    if (advance != 0) {
        obj->f0C++;
        if ((s8)obj->f0C >= 0x3D) {
            obj->f0C = 0;
            r = (rand() & 0x3F) + 0x7D0;
            obj->f08 = 8;
            obj->f66 = (obj->f56 + r) & 0xFFF;
        }
    }
}

s32 Map_test_point_outside(StgPos *);
s32 Contact_move_actor(u8 *);
/* Actor_move_by_heading(obj, f44, f46, 0) (the whole record as bytes). When Map_test_point_outside(&pos) is non-zero: Pool_defer_class20_free(obj) and return 1. Otherwise *out = Contact_move_actor(obj) and return 0.
 * The mover of the roaming NPC and the rise-away actor: moves by (f44, f46), frees the record and returns 1 once it is outside the map, else returns 0 with the move's collision bits in *out. */
s32 Stg_npc_move_or_free(StgRec *obj, u32 *out) {
    Actor_move_by_heading((u8 *)obj, (s32) obj->vel_x, (s32) obj->vel_y, 0);
    if (Map_test_point_outside(&obj->pos) != 0) {
        Pool_defer_class20_free((u8 *)obj);
        return 1;
    }
    *out = Contact_move_actor((u8 *) obj);
    return 0;
}

void Actor_pose_build_yxz(u8 *);
/* f46 += 4; f54 += 0x20, capped to 0x400; Actor_anim_step_pose(obj); Actor_pose_build_yxz(obj). */
void Stg_step_tilt_and_vertical_speed(StgRec *obj) {
    /* both sums are read into locals first: the plain `f54 += 0x20` form reloads f54 and moves the f46 load after it */
    s16 step = obj->vel_y + 4;
    s16 ang = obj->rot_x + 0x20;

    obj->rot_x = ang;
    obj->vel_y = step;
    if (ang > 0x400) {
        obj->rot_x = 0x400;
    }
    Actor_anim_step_pose(obj);
    Actor_pose_build_yxz((u8 *)obj);
}

extern u32 St11_npc_rise_away_handlers[];
/* Per-frame entry of the rise-away NPC: copies pos, fix and rot to pos2, fix2 and rot2, then runs state f08 of its
 * table St11_npc_rise_away_handlers (slot 0 Stg_npc_rise_away_init, slot 1 Stg_npc_rise_away_step). */
void Stg_npc_rise_away_run(StgRec *obj) {
    ((StgMove *)obj)->pos2 = ((StgMove *)obj)->pos;
    ((StgMove *)obj)->fix2 = ((StgMove *)obj)->fix;
    ((StgMove *)obj)->rot2 = ((StgMove *)obj)->rot;
    PS1_FN(StgFn, St11_npc_rise_away_handlers[obj->f08])(obj);
}

s32 Sound_queue_command_at(s32 id, StgPos *at);
/* Stg_talk_npc_setup(obj); Actor_anim_select_yaw_pose(&f00, 3, rand() & 3); Stg_set_slot01_flags(&f00, 1); Stg_set_slot2_flag(&f00, 0); f46 = -0x10; f74 = 1; new_y = pos.y - 0x50 (u16) is stored in pos.y and f20 = (u32)new_y << 16; f08++; Sound_queue_command_at(0x109, &pos).
 * Slot 0 of the rise-away actor's two-entry state table St11_npc_rise_away_handlers (slot 1 Stg_npc_rise_away_step): starts it 0x50 up and rising, with the take-off sound 0x109 of the roaming NPC's mode 4. */
void Stg_npc_rise_away_init(StgRec *obj) {
    u16 new_y;
    u8 next_state; /* u8: a u32 or s32 local changes 8 lines (tools/formlint.py) */

    Stg_talk_npc_setup((StgRec *)obj);
    Actor_anim_select_yaw_pose((u8 *)obj, 3, rand() & 3);
    Stg_set_slot01_flags((u8 *)obj, 1U);
    Stg_set_slot2_flag((u8 *)obj, 0U);
    next_state = obj->f08 + 1;
    obj->vel_y = -0x10;
    obj->f74 = 1;
    new_y = obj->pos.y - 0x50;
    obj->pos.y = new_y;
    obj->f20 = (u32) new_y << 0x10;
    obj->f08 = next_state;
    Sound_queue_command_at(0x109, &obj->pos);
}

s32 Record_height_probe(u8 *rec);
void Actor_anim_tick_b(void *);
/* lim = (s16)Record_height_probe(r) - 0x7D0; when pos.y < lim (unsigned): Pool_defer_class20_free(r). f46 -= 0x10. When Stg_npc_move_or_free(r, &result) returns 0: Actor_anim_tick_b(r).
 * Slot 1 of the rise-away actor's two-entry state table St11_npc_rise_away_handlers (slot 0 Stg_npc_rise_away_init): speeds the rise up by 0x10 a frame and frees the record 0x7D0 above the ground. */
void Stg_npc_rise_away_step(StgRec *r) {
    u32 result;
    u32 height_limit;

    /* NEEDED (formlint plain variants): cast (s16) removed: 2 differing lines, size 120 -> 112 B.
     */
    height_limit = (s16) Record_height_probe((u8 *)r) - 0x7D0;
    result = height_limit;
    if ((u32) r->pos.y < height_limit) {
        Pool_defer_class20_free((u8 *)r);
    }
    r->vel_y = (s16) (r->vel_y - 0x10);
    /* NEEDED (formlint plain variants): mask & 0xFF removed: 1 differing lines, size 120 -> 116 B.
     */
    if (!(Stg_npc_move_or_free(r, &result) & 0xFF)) {
        Actor_anim_tick_b(r);
    }
}

extern u32 St11_turning_actor_handlers[];

/* The sub-record at 0x2E8 of the record (PS1-layout, 0x55 bytes seen, padded to 0x58): the position copied for the near-object entry, the countdown, the state flags
 * and, from 0x334, the attack bytes: the mode and state to resume after a burst (Stg_turning_actor_check_attack saves them, Stg_turning_actor_fire_burst
 * restores them through StgBurstTail), the flag byte (bit 2 armed for throws, 4 bursting, 8 throwing), the throw counters and the burst timer and
 * cooldown. */
typedef struct {
    u16 hit_x;      /* 0x2E8 */
    s16 hit_y;      /* 0x2EA */
    u16 hit_z;      /* 0x2EC */
    u8 pad6[2];
    u32 hit_word;   /* 0x2F0, the low 24 bits are subtracted from the record's f6E each tick */
    u8 padC[0x34];
    u16 flinch_damage; /* 0x328 */
    u16 attr;       /* 0x32A */
    u16 part_angle; /* 0x32C */
    u16 countdown;  /* 0x32E */
    s8 sound_timer; /* 0x330 */
    s8 side_sound_timer; /* 0x331 */
    u8 flags;       /* 0x332 */
    u8 recoil_frames; /* 0x333 */
    u8 resume_mode; /* 0x334, the f09 mode to resume after the burst (Stg_turning_actor_update, _check_attack; StgBurstTail resume_mode) */
    u8 resume_state; /* 0x335, the state byte to resume (Stg_turning_actor_check_attack; StgBurstTail resume_state in Stg_turning_actor_fire_burst) */
    u8 attack_flags; /* 0x336 (Stg_turning_actor_check_attack, Stg_turning_actor_throw_fragments; StgBurstTail flags) */
    u8 throws_left; /* 0x337, fragment throws left (Stg_turning_actor_check_attack sets 3, Stg_turning_actor_throw_fragments counts down) */
    u8 throw_delay; /* 0x338, frames before the first throw (_check_attack sets 0x14, _throw_fragments counts down) */
    u8 throw_interval; /* 0x339, frames between throws (_check_attack clears it, _throw_fragments sets 5 and counts down) */
    u8 timer;       /* 0x33A (Stg_turning_actor_check_attack sets 3; StgBurstTail timer in Stg_turning_actor_fire_burst) */
    u8 cooldown;    /* 0x33B, frames before the next burst (Stg_turning_actor_check_attack, Stg_turning_actor_recoil; StgBurstTail cooldown) */
    u8 throw_high;  /* 0x33C, 1 when f80 <= 0x1FFFFF: the fragments start 0x78 above the hand, not 0x22 (Stg_turning_actor_throw_fragments;
                     * Stg_turning_actor_init clears it as StgTalkSub f54) */
} StgSub2E8;
PS1_LAYOUT(StgSub2E8, 0x58);
STATIC_ASSERT(STG_OFF(StgSub2E8, countdown) == 0x46, stgsub2e8_countdown);
STATIC_ASSERT(STG_OFF(StgSub2E8, sound_timer) == 0x48, stgsub2e8_sound_timer);
STATIC_ASSERT(STG_OFF(StgSub2E8, side_sound_timer) == 0x49, stgsub2e8_side_sound_timer);

/* The turning actor's record seen from its base, for the handlers that reach the +0x2E8 sub-record without a pointer to it (PS1-layout: the
 * StgRec head, then StgSub2E8). Readers: Stg_turning_actor_run (clears s.f8 each frame), Stg_turning_actor_wait (tests s.f4A). */
typedef struct {
    u8 head[0x2E8];
    StgSub2E8 s;    /* 0x2E8 */
} St11TurnRec;
PS1_LAYOUT(St11TurnRec, 0x340);

/* Per-frame wrapper of an st11 stage object (installed through the object table; caller not visible in C): saves the previous-frame position, fixed-point position and
 * rotation (pos2, fix2, rot2), sets f15E to 0x4210, runs the phase handler St11_turning_actor_handlers[f08] and clears the word at +0x2F0 (a per-frame input word, meaning unknown).
 * Argument: the object record. No return value. */
void Stg_turning_actor_run(ObjHdr *obj) {
    StgRec *rec = (StgRec *)obj;

    ((StgMove *)rec)->pos2 = ((StgMove *)rec)->pos;
    ((StgMove *)rec)->fix2 = ((StgMove *)rec)->fix;
    ((StgMove *)rec)->rot2 = ((StgMove *)rec)->rot;
    rec->f15E = 0x4210;
    PS1_FN(StgFn, St11_turning_actor_handlers[rec->f08])(rec);
    ((St11TurnRec *)rec)->s.hit_word = 0;
}

typedef struct {
    u8 pad00[8];
    u32 hit_word; /* 0x08 */
    u32 near_slots; /* 0x0C */
    u8 pad10[0x18];
    s16 probe_x_scale; /* 0x28 */
    s16 probe_y_scale; /* 0x2A */
    s16 probe_z_scale; /* 0x2C */
    u8 pad2E[0x12];
    s16 flinch_damage; /* 0x40 */
    s16 attr;     /* 0x42 */
    s16 part_angle; /* 0x44 */
    u8 pad46[2];
    u8 sound_timer; /* 0x48 */
    u8 side_sound_timer; /* 0x49 */
    u8 flags;     /* 0x4A */
    u8 pad4B[3];
    u8 attack_flags; /* 0x4E */
    u8 pad4F;
    u8 throw_delay; /* 0x50 */
    u8 pad51[2];
    u8 cooldown;  /* 0x53 */
    u8 throw_high; /* 0x54 */
    u8 pad55[3];
} StgTalkSub;
PS1_LAYOUT(StgTalkSub, 0x58);
extern s8 Game_stage[];
void Table_lookup_entry_alt(u8 *, u8 *);
void Table_lookup_entry_stage(u8 *, u8 *);
void Chase_init(u8 *, u8, u32);
extern u32 D_80098844;
extern u8 St11_turning_actor_f78_data[];
void Actor_anim_select_no_yaw_pose(u8 *, s32, s32);
void Actor_pose_build_yaw(u8 *);
/* The same function as st0c's Stg_turning_actor_init (identical asm: tools/families.py).
 * Slot 0 of the turning actor's three-entry state table St11_turning_actor_handlers (slot 1 Stg_turning_actor_update, which runs its seven-entry action table). */
void Stg_turning_actor_init(StgRec *hdr) {
    u8 *h = (u8 *)hdr;
    u32 kind; /* the kind byte f03, read once */
    StgRec *obj = (StgRec *)h;
    StgTalkSub *sub;
    s32 height;

    obj->rot_x = 0;
    obj->rot_z = 0;
    obj->f00 |= 2;
    sub = (StgTalkSub *)((u8 *)obj + 0x2E8); /* PS1-layout */
    if (PS1_GET_BYTE_PAIR_HALF(Game_stage[0], D_800C1B61[0]) == 0xA) {
        Table_lookup_entry_alt((u8 *)obj, NULL);
    } else {
        Table_lookup_entry_stage((u8 *)obj, NULL);
    }
    obj->scale_xy = 0x03000300;
    STG_SET_SCALEZ_COLOUR(obj, 0x300, 0);
    sub->flags = 8;
    sub->probe_x_scale = 2;
    sub->probe_y_scale = 9;
    sub->part_angle = 0;
    sub->hit_word = 0;
    sub->near_slots = 0;
    sub->probe_z_scale = 4;
    sub->throw_delay = 0;
    sub->cooldown = 0;
    sub->throw_high = 0;
    sub->attack_flags = 0;
    sub->sound_timer = 0;
    sub->side_sound_timer = 0;
    sub->flinch_damage = 0;
    kind = obj->f03;
    if (kind != 0) { /* the redundant test is kept: the plain f03 == 1 compiles to different branches */
        if (kind == 1) {
            obj->vel_x = 0xA0;
        }
    }
    sub->attr = 0;
    Chase_init((u8 *)sub + 0x18, 0xB, -0x60); /* PS1-layout */
    height = PS1_P(u8, *PS1_P(u32, D_80098844 + obj->f02 * 4))[8]; /* PS1-layout */
    obj->anim_id = 0;
    obj->f08 = 1;
    obj->f15E = 0x4210;
    obj->prev_anim_id = 0;
    obj->f09 = 0;
    obj->f74 = 0;
    obj->f78 = (s32)PS1_A(St11_turning_actor_f78_data);
    height = height * 0x10;
    obj->f6E = height;
    obj->fB0 = height;
    obj->fB2 = height;
    Actor_anim_select_no_yaw_pose((u8 *)obj, (u8)obj->anim_id, 0);
    Actor_pose_build_yaw((u8 *)obj);
}

s32 Chase_step_toward_player(void *, u8 *);
s32 Bearing_turn_quadrant(StgPos *pos, u8 *sub, s16 angle, s32 flag);
void Shadow_queue_actor(u8 *actor, s32 flags8, s32 div64, s32 top2);
extern u32 D_80098844; /* the stored address of a table */
extern u8 D_800C4C48[]; /* main's scene record */
extern u32 St11_turning_actor_mode_handlers[];

/* Chase_step_toward_player(rec + 0x300, rec) is 0: byte f332 &= 0xEF; else byte f332 |= 0x10. When s->f40 (s = rec + 0x2E8) is non-zero: s->f40--. dmg = s->f8 & 0xFFFFFF; when it is non-zero: fB2 = f6E; f6E -= dmg.
 * f6E <= 0 (signed): s->f4A &= 0xF7; f09 = 6.
 * Otherwise: hit = pl->carry != 0 && pl->carry_addr == rec; when hit is 0: s->f40 += dmg, and when s->f4A mask 4 is clear and s->f40 >= byte 9 of the record at *(D_80098844 + f02 * 4): s->f4A |= 4; s->f40 = 0; s->f4C = f09; f09 = 5; r = Bearing_turn_quadrant(&pos, s + 0x10, f56, 1) >> 16; r 0/1: state = r, s->f4B = 8, f44 = 0x8C; r 2: state = 2, fAC = 3; r 3: state = 2, fAC = 2; then Sound_queue_command_at(0xA2, &pos). In every other case Sound_queue_command_at(0xA0, &pos). Then f15E = 0x7FFF.
 * When the byte D_800C4C48[0] is 0: calls St11_turning_actor_mode_handlers[f09](rec). Then Actor_anim_step_pose(rec); the scratchpad halfword at 0x132 = s->f44; Actor_pose_build_yaw(rec). When s->f4A mask 8: Hit_queue_test(rec, 1, -1, 0x01000008). When f00 mask 2: Shadow_queue_actor(rec, 0xA0, 0x200, 0). When s->f4A mask 8: s->f0, f2, f4 = f180[0].vx, vy - 0x8C, vz; Nearobj_append_single(s, 0x118, 0, 0x8000, f01, s + 8, s->f42 | 0x04080000, 0x800000, 0).
 * Slot 1 of the turning actor's three-entry state table St11_turning_actor_handlers (slot 0 Stg_turning_actor_init): contact and damage, then its seven-entry action table (0 Stg_turning_actor_wait, 2 _approach, 3 _fire_burst, 5 _recoil; 6 when the life runs out) while Scene_work byte 0 (D_800C4C48[0]) is 0. */
void Stg_turning_actor_update(StgRec *hdr) {
    u8 *h = (u8 *)hdr;
    StgRec *obj = (StgRec *)h;
    StgSub2E8 *s = (StgSub2E8 *)((u8 *)obj + 0x2E8); /* PS1-layout */
    PL_WORK *pl = (PL_WORK *)Player_work;
    u32 dmg;
    s32 left;
    /* NEEDED: u16 (a plain u32/s32 `at` changes 3 lines of the object). */
    u16 at;
    s32 flags;
    s32 b;
    s32 hit;
    s32 id;
    u32 r;

    if (Chase_step_toward_player((u8 *)obj + 0x300, (u8 *)obj) == 0) { /* PS1-layout */
        /* NEEDED: obj->f332 is read twice; caching it in a local instead changes 29 lines and the size, 756 -> 764 B. */
        b = *(u8 *)&obj->f332 & 0xEF;
    } else {
        b = *(u8 *)&obj->f332 | 0x10;
    }
    *(u8 *)&obj->f332 = b;
    if (s->flinch_damage != 0) {
        s->flinch_damage = s->flinch_damage - 1;
    }
    dmg = s->hit_word & ((1u << 24) - 1); /* the low 24 bits (the otmask lint forbids the literal) */
    if (dmg != 0) {
        obj->fB2 = obj->f6E; /* matching form: the old value is stored first, from its own load */
        left = (u16)obj->f6E - dmg;
        obj->f6E = left;
        if ((s16)left <= 0) {
            s->flags = s->flags & 0xF7;
            obj->f09 = 6;
        } else {
            if (pl->carry == 0) { /* matching form: the zero in this arm keeps hit and the loaded byte in v0 */
                hit = 0;
            } else {
                hit = pl->carry_addr == (s32)PS1_A(obj);
            }
            if ((hit == 0) && (flags = s->flags, at = s->flinch_damage + dmg, s->flinch_damage = at, ((flags & 4) == 0))) {
                if (at >= PS1_P(u8, *PS1_P(u32, D_80098844 + obj->f02 * 4))[9] /* PS1-layout: byte 9 of the descriptor */) {
                    s->flags = flags | 4;
                    s->flinch_damage = 0;
                    s->resume_mode = obj->f09;
                    obj->f09 = 5;
                    r = (u32)Bearing_turn_quadrant(&obj->pos, (u8 *)s + 0x10, obj->f56, 1) >> 0x10; /* PS1-layout */
                    switch (r) {
                    case 0:
                    case 1:
                        obj->state = r;
                        s->recoil_frames = 8;
                        obj->vel_x = 0x8C;
                        break;
                    case 2:
                        obj->state = 2;
                        obj->anim_id = 3;
                        break;
                    case 3:
                        obj->state = 2;
                        obj->anim_id = 2;
                        break;
                    }
                    id = 0xA2;
                } else {
                    id = 0xA0;
                }
            } else {
                id = 0xA0;
            }
            Sound_queue_command_at(id, &obj->pos);
            obj->f15E = 0x7FFF;
        }
    }
    if (D_800C4C48[0] /* PS1-layout: byte 0 of the scene record */ == 0) {
        PS1_FN(StgFn, St11_turning_actor_mode_handlers[obj->f09])(obj);
    }
    Actor_anim_step_pose(obj);
    *(u16 *)MEMMAP_PTR(SCRATCHPAD(0x132)) = s->part_angle;
    Actor_pose_build_yaw((u8 *)obj);
    if (s->flags & 8) {
        Hit_queue_test((u8 *)obj, 1, -1, 0x01000008);
    }
    if (obj->f00 & 2) {
        Shadow_queue_actor((u8 *)obj, 0xA0, 0x200, 0);
    }
    if (s->flags & 8) {
        s->hit_x = obj->f180[0].vx;
        s->hit_y = obj->f180[0].vy - 0x8C;
        s->hit_z = obj->f180[0].vz;
        Nearobj_append_single((u8 *)s, 0x118, 0, 0x8000, obj->f01, (u8 *)s + 8 /* PS1-layout */, s->attr | 0x04080000, 0x800000, 0);
    }
}

/* Hands the record `rec` back to the 0x3C0-byte actor pool at D_8009F108: one call of Pool_defer_class20_free, which marks its slot for deferred release (a pending bit, masked by the in-use word) and clears its first byte; Pool_flush_pending_frees frees the slot later. */
void St11_defer_record_3C0_free_5214(StgRec *rec) {
    Pool_defer_class20_free((u8 *)rec);
}

/* When f03 has no mask 0xF0 bits: when the byte at 0x332 has mask 0x10, f09 = 1. Otherwise (f03 has mask 0xF0 bits), when that mask is set: f09 = 2; f32E = f0D * 0x3C.
 * Slot 0 of the turning actor's f09 table St11_turning_actor_mode_handlers: waits for the trigger bit (byte +0x332 mask 0x10), then slot 1 or 2. */
void Stg_turning_actor_wait(StgRec *obj) {
    if (!(obj->f03 & 0xF0)) {
        if (((St11TurnRec *)obj)->s.flags & 0x10) {
            obj->f09 = 1;
        }
    } else if (((St11TurnRec *)obj)->s.flags & 0x10) {
        obj->f09 = 2;
        obj->f32E = obj->f0D * 0x3C;
    }
}

void Stg_turning_actor_check_attack(StgRec *);
/* Mode handler of an actor with a turning part (mode = f03 & 0xF): turns the heading f56 toward the player
 * (mode 2: by the signed byte f0E) and the part angle sub->f44 after it, with sounds 0xDB / 0xDC while each
 * turns; modes 1 and 2 also move at speed 0xA0 (mode 1 follows the ground; hit mask 0xF00 sets f09 = 4), then
 * call the per-frame step Stg_turning_actor_check_attack. Runs once Stg_turning_actor_approach's byte 0x332 mask 0x10 is set; the actor is unknown.
 * Slot 1 of the turning actor's two-entry handler table St11_turning_actor_mode_handlers. */
void Stg_turning_actor_step(StgRec *actor) {
    StgSub2E8 *sub = (StgSub2E8 *)((u8 *)actor + 0x2E8); /* PS1-layout */
    s32 mode = actor->f03 & 0xF;
    s16 turn; /* s16: the asm sign-extends each turn result */
    s16 side; /* s16: as turn */
    s32 ground_y;
    s32 ang;
    s32 hit;

    if (mode == 0) {
        if ((sub->flags) & 0x10) {
            turn = Bearing_step_yaw((SVECTOR *)&actor->pos, (SVECTOR *)&((PL_WORK *)Player_work)->pos, actor->f56 & 0xFFF, 6);
            ang = (actor->f56 + (s16)sub->part_angle) & 0xFFF;
            side = Bearing_step_yaw((SVECTOR *)&actor->pos, (SVECTOR *)&((PL_WORK *)Player_work)->pos, ang, 0xC);
            actor->f56 = (actor->f56 + turn) & 0xFFF;
            if (turn != 0) {
                if (sub->sound_timer == 0) {
                    Sound_queue_command_at(0xDB, &actor->pos);
                    sub->sound_timer = 0x18;
                } else {
                    sub->sound_timer--;
                }
            } else {
                sub->sound_timer = 0;
            }
            if (side != 0) {
                if (sub->side_sound_timer == 0) {
                    Sound_queue_command_at(0xDC, &actor->pos);
                    sub->side_sound_timer = 8;
                } else {
                    sub->side_sound_timer--;
                }
            } else {
                sub->side_sound_timer = 0;
            }
            if (side * turn > 0) {
                ang = (actor->f56 + (s16)sub->part_angle) & 0xFFF;
                side = Bearing_step_yaw((SVECTOR *)&actor->pos, (SVECTOR *)&((PL_WORK *)Player_work)->pos, ang, 6);
            } else {
                ang = (actor->f56 + (s16)sub->part_angle) & 0xFFF;
                side = Bearing_step_yaw((SVECTOR *)&actor->pos, (SVECTOR *)&((PL_WORK *)Player_work)->pos, ang, 0x18);
            }
            sub->part_angle = (sub->part_angle + side) & 0xFFF;
            Stg_turning_actor_check_attack(actor);
        }
    } else if (mode == 1) {
        if ((sub->flags) & 0x10) {
            if ((*(u8 *)&actor->f336) & 8) {
                turn = 0;
            } else {
                turn = Bearing_step_yaw((SVECTOR *)&actor->pos, (SVECTOR *)&((PL_WORK *)Player_work)->pos, actor->f56 & 0xFFF, 0xC);
                actor->f56 = (actor->f56 + turn) & 0xFFF;
            }
            ang = (actor->f56 + (s16)sub->part_angle) & 0xFFF;
            side = Bearing_step_yaw((SVECTOR *)&actor->pos, (SVECTOR *)&((PL_WORK *)Player_work)->pos, ang, 0xC);
            if (turn != 0) {
                if (sub->sound_timer == 0) {
                    Sound_queue_command_at(0xDB, &actor->pos);
                    sub->sound_timer = 0x18;
                } else {
                    sub->sound_timer--;
                }
            } else {
                sub->sound_timer = 0;
            }
            if (side != 0) {
                if (sub->side_sound_timer == 0) {
                    Sound_queue_command_at(0xDC, &actor->pos);
                    sub->side_sound_timer = 8;
                } else {
                    sub->side_sound_timer--;
                }
            } else {
                sub->side_sound_timer = 0;
            }
            if (turn != 0) {
                if (turn * side > 0) {
                    ang = (actor->f56 + (s16)sub->part_angle) & 0xFFF;
                    side = Bearing_step_yaw((SVECTOR *)&actor->pos, (SVECTOR *)&((PL_WORK *)Player_work)->pos, ang, 6);
                } else {
                    ang = (actor->f56 + (s16)sub->part_angle) & 0xFFF;
                    side = Bearing_step_yaw((SVECTOR *)&actor->pos, (SVECTOR *)&((PL_WORK *)Player_work)->pos, ang, 0x18);
                }
            }
            sub->part_angle = (sub->part_angle + side) & 0xFFF;
            actor->vel_x = 0xA0;
            if (sub->sound_timer == 0) {
                Sound_queue_command_at(0xDB, &actor->pos);
                sub->sound_timer = 0x10;
            } else {
                sub->sound_timer--;
            }
            Actor_move_by_heading((u8 *)actor, actor->vel_x, 0, 0);
            hit = Contact_move_actor((u8 *)actor);
            if (!(hit & 0x3000)) {
                ground_y = Record_height_probe((u8 *)actor);
                actor->pos.y = ground_y;
                actor->f20 = (u32)ground_y << 16;
            }
            if (hit & 0xF00) {
                actor->f09 = 4;
                sub->countdown = 0x3C;
                return;
            }
            Stg_turning_actor_check_attack(actor);
        }
    } else if (mode == 2) {
        actor->f56 = (actor->f56 + (s8)actor->f0E) & 0xFFF;
        ang = (actor->f56 + (s16)sub->part_angle) & 0xFFF;
        side = Bearing_step_yaw((SVECTOR *)&actor->pos, (SVECTOR *)&((PL_WORK *)Player_work)->pos, ang, 0xC);
        if (side != 0) {
            if (sub->side_sound_timer == 0) {
                Sound_queue_command_at(0xDC, &actor->pos);
                sub->side_sound_timer = 8;
            } else {
                sub->side_sound_timer--;
            }
        } else {
            sub->side_sound_timer = 0;
        }
        if (side * (s8)actor->f0E > 0) {
            ang = (actor->f56 + (s16)sub->part_angle) & 0xFFF;
            side = Bearing_step_yaw((SVECTOR *)&actor->pos, (SVECTOR *)&((PL_WORK *)Player_work)->pos, ang, 6);
        } else {
            ang = (actor->f56 + (s16)sub->part_angle) & 0xFFF;
            side = Bearing_step_yaw((SVECTOR *)&actor->pos, (SVECTOR *)&((PL_WORK *)Player_work)->pos, ang, 0x18);
        }
        sub->part_angle = (sub->part_angle + side) & 0xFFF;
        actor->vel_x = 0xA0;
        if (sub->sound_timer == 0) {
            Sound_queue_command_at(0xDB, &actor->pos);
            sub->sound_timer = 0x18;
        } else {
            sub->sound_timer--;
        }
        Actor_move_by_heading((u8 *)actor, actor->vel_x, 0, 0);
        Stg_turning_actor_check_attack(actor);
    }
}

void Stg_turning_actor_step(StgRec *);
void Stg_turning_actor_wait(StgRec *obj);
/* The same function as st0c's Stg_turning_actor_approach (identical asm: tools/families.py).
 * Slot 2 of the turning actor's f09 table St11_turning_actor_mode_handlers: turns toward the player and walks at 0xA0 while f32E counts down. */
void Stg_turning_actor_approach(StgRec *obj) {
    StgSub2E8 *s = (StgSub2E8 *)((u8 *)obj + 0x2E8); /* PS1-layout */
    SVECTOR *pos;
    s32 turn;
    u16 ang; /* matching: ang stays u16 (widening it turns the heading load at 0x56 from lhu into lh) */
    s32 cur;

    if (*(s16 *)&obj->f32E != 0) { /* lh: the timer is tested signed */
        if ((s->recoil_frames & 0x18) == 0x18) {
            Sound_queue_command_at(0xDB, &obj->pos);
        }
        pos = (SVECTOR *)&obj->pos;
        turn = Bearing_step_yaw(pos, (SVECTOR *)&((PL_WORK *)Player_work)->pos, obj->f56 & 0xFFF, 0xC);
        ang = (obj->f56 + turn) & 0xFFF;
        obj->f56 = ang;
        cur = *(s16 *)&obj->f32C; /* signed read (lh) kept in its own local: the masked sum would otherwise narrow it to lhu */
        turn = Bearing_step_yaw(pos, (SVECTOR *)&((PL_WORK *)Player_work)->pos, (ang + cur) & 0xFFF, 0xC);
        obj->vel_x = 0xA0;
        obj->f32C = (obj->f32C + turn) & 0xFFF;
        Actor_move_by_heading((u8 *)obj, 0xA0, 0, 0);
        obj->f32E = obj->f32E - 1;
        if (s->flags & 0x10) {
            obj->f09 = 1;
            Stg_turning_actor_step(obj);
        }
    } else {
        obj->f09 = 0;
        s->sound_timer = 0;
        Stg_turning_actor_wait(obj);
    }
}

void Effect_set_velocity_toward_point(u8 *, StgPos *, s32);
/* Burst state in the actor's +0x2E8 tail. */
typedef struct {
    u8 pad0[0x44];
    s16 turn;
    s16 countdown;
    u8 mode, pad49;
    u16 flags_and_recoil;
    u8 resume_mode, resume_state, flags, pad4F;
    u16 throw_delays;
    u8 timer, cooldown;
} StgBurstTail;
PS1_LAYOUT(StgBurstTail, 0x54);
/* Burst attack step (the caller's state 3). When fAD lags fAC and the +0x53 cooldown is 0, it passes fAC to Actor_anim_select_no_yaw_pose and
 * fires: a pool object (kind 3) from the part at f180[1] with sound 0xDD, sent along heading f56 + turn, the player work's fC4 set
 * 0x2000 further on, and an effect (kind 3) on the shot. Otherwise, while the cooldown runs or once fA7 is -1, losing bit 2 of
 * Actor_probe_player_direction restores the saved mode and state (cooldown 0x1E); keeping it with timer 0 re-arms the shot (fAC 1, fAD 0).
 * Slot 3 of the turning actor's f09 table St11_turning_actor_mode_handlers: fires a shot burst from its part along f56, then restores its saved state. */
void Stg_turning_actor_fire_burst(StgRec *actor) {
    StgBurstTail *sub = (StgBurstTail *)((u8 *)actor + 0x2E8); /* PS1-layout */
    PL_WORK *pl = (PL_WORK *)Player_work;
    StgRec *shot;
    StgFx *fx;

    sub->mode = 0;
    if (actor->prev_anim_id != (u8)actor->anim_id) {
        if (sub->cooldown == 0) {
            Actor_anim_select_no_yaw_pose((u8 *)actor, (u8)actor->anim_id, 0);
            actor->prev_anim_id = actor->anim_id;
            shot = (StgRec *)Pool_take_class60_actor();
            if (shot != NULL) {
                Sound_queue_command_at(0xDD, &actor->pos);
                shot->f00 = 3;
                shot->f02 = 1;
                shot->f04 = 0;
                shot->f0F = 3;
                shot->pos.x = actor->f180[1].vx;
                shot->pos.y = actor->f180[1].vy - 0x41;
                shot->pos.z = actor->f180[1].vz;
                shot->f1C = (u32)(s32)shot->pos.x << 16;
                shot->f20 = (u32)(s32)shot->pos.y << 16;
                shot->f24 = (u32)(s32)shot->pos.z << 16;
                Position_add_rotated_offset(((StgMotionArr *)shot)->pos.values, ((StgMotionArr *)shot)->fix.values, (actor->f56 + sub->turn) & 0xFFF, 0xC00, 0, 0); /* NEEDED: shot->pos is reread below; cached in a local it is 39 differing lines (formlint) */
                pl->fC4 = shot->pos;
                /* three fixed-point words at 0x318: f318, then the words over f31C/f31E and f320.vx/vy */
                actor->f318 = (u32)(s32)pl->fC4.x << 16;
                STG_SET_HALF_PAIR_WORD(actor->f31C, actor->f31E, (u32)(s32)pl->fC4.y << 16);
                STG_SET_HALF_PAIR_WORD(actor->f320.vx, actor->f320.vy, (u32)(s32)pl->fC4.z << 16);
                Position_add_rotated_offset(((PlWorkPosArr *)pl)->target_pos.values, (s32 *)((u8 *)actor + 0x318) /* PS1-layout */, (actor->f56 + sub->turn) & 0xFFF, 0x2000, 0, 0);
                pl->fC4.y += 0x50;
                Effect_set_velocity_toward_point((u8 *)shot, &pl->fC4, 0x30);
                fx = (StgFx *)Pool_take_small_effect();
                if (fx != NULL) {
                    fx->flag = 3;
                    fx->kind = 0xF;
                    fx->f3 = 3;
                    fx->f0C = 1;
                    fx->f1C = shot->pos.x;
                    fx->f1E = shot->pos.y;
                    fx->f20 = shot->pos.z;
                }
            }
        } else {
            sub->cooldown--;
            if (!(Actor_probe_player_direction((u8 *)actor, (u8 *)pl, (SVECTOR *)((u8 *)actor + 0x310) /* PS1-layout */, (VECTOR *)((u8 *)actor + 0x318) /* PS1-layout */, actor->f56 + sub->turn) & 2)) {
                actor->anim_id = 0;
                Actor_anim_select_no_yaw_pose((u8 *)actor, 0, 0);
                sub->cooldown = 0x1E;
                actor->prev_anim_id = actor->anim_id;
                actor->f09 = sub->resume_mode;
                actor->state = sub->resume_state;
            }
        }
    } else if (actor->fA7 == -1) {
        if ((Actor_probe_player_direction((u8 *)actor, (u8 *)pl, (SVECTOR *)((u8 *)actor + 0x310) /* PS1-layout */, (VECTOR *)((u8 *)actor + 0x318) /* PS1-layout */, actor->f56 + sub->turn) & 2) && sub->timer == 0) {
            actor->anim_id = 1;
            actor->prev_anim_id = 0;
            sub->flags |= 4;
            sub->timer--;
        } else {
            actor->anim_id = 0;
            Actor_anim_select_no_yaw_pose((u8 *)actor, 0, 0);
            actor->prev_anim_id = actor->anim_id;
            actor->f09 = sub->resume_mode;
            actor->state = sub->resume_state;
            sub->cooldown = 0x1E;
        }
    }
}


/* During the retreat countdown, moves opposite the heading and follows the ground.
 * The subrecord holds the remaining frames and the repeating sound timer.
 * At expiry, requests the next state and clears the two movement flags. */
void Stg_timed_retreat_step(StgRec *rec) {
    StgSub2E8 *sub = (StgSub2E8 *)((u8 *)rec + 0x2E8); /* PS1-layout */
    s32 height;

    if ((s16)sub->countdown != 0) { /* NEEDED: unsigned test changes 1 listing line; 212 B. Countdown wraps 16 bits. */
        s8 timer = sub->sound_timer; /* NEEDED: widening changes 13 listing lines, 212 -> 204 B. */
        if (timer == 0) {
            Sound_queue_command_at(0xDB, &rec->pos);
            sub->sound_timer = 0x30;
        } else {
            sub->sound_timer = timer - 1;
        }
        Position_add_rotated_offset((s16 *)&rec->pos, (s32 *)&((StgMove *)rec)->fix, rec->f56 + 0x800, rec->vel_x, 0, 0);
        if (!(Contact_move_actor((u8 *)rec) & 0x3000)) {
            height = Record_height_probe((u8 *)rec);
            rec->pos.y = height;
            rec->f20 = (u32)(s32)height << 0x10;
        }
        sub->countdown--;
        return;
    }
    rec->f09 = 1;
    *(u8 *)&rec->f336 = 0;
    sub->cooldown = 0;
}


/* Clears the byte at +0x330, then switch on state. Cases 0 and 1, while the sub-record byte f4B
 * (sub-record at +0x2E8) is nonzero decrement it, call Position_add_rotated_offset(&pos, &fix, f56 + 0x800 for
 * case 0 or f56 for case 1, f44, 0, 0) and lower f44 by 0xA; once it is 0 set f09 = 1, clear the
 * bytes at +0x336 and +0x33B and clear mask 0x04 of f4A. Case 2, if fAD differs from fAC, calls
 * Actor_anim_select_no_yaw_pose(rec, fAC, 0) and copies fAC to fAD; else when fA7 == -1 it sets f09 = 1, clears
 * the bytes at +0x336 and +0x33B and fAC, clears mask 0x04 of f4A, calls Actor_anim_select_no_yaw_pose(rec, 0,
 * 0) and copies fAC to fAD. Afterwards, when Contact_move_actor(rec) & 0x3000 is clear, pos.y =
 * Record_height_probe(rec) and f20 = that << 16.
 * Slot 5 of the turning actor's f09 table St11_turning_actor_mode_handlers: slides back (or forward) while its countdown runs, or waits out an animation, then slot 1. */
void Stg_turning_actor_recoil(StgRec *obj) {
    StgMove *m = (StgMove *)obj;
    s32 yy;
    StgSub2E8 *s = (StgSub2E8 *)((u8 *)obj + 0x2E8); /* PS1-layout */

    *(u8 *)&obj->f330 = 0;
    switch (obj->state) {
    case 0:
        if (s->recoil_frames != 0) {
            s->recoil_frames--;
            Position_add_rotated_offset((s16 *)&obj->pos, (s32 *)&m->fix, obj->f56 + 0x800, obj->vel_x, 0, 0);
            obj->vel_x = obj->vel_x - 0xA;
        } else {
            obj->f09 = 1;
            *(u8 *)&obj->f336 = 0;
            s->cooldown = 0;
            s->flags = s->flags & 0xFB;
        }
        break;
    case 1:
        if (s->recoil_frames != 0) {
            s->recoil_frames--;
            Position_add_rotated_offset((s16 *)&obj->pos, (s32 *)&m->fix, obj->f56, obj->vel_x, 0, 0);
            obj->vel_x = obj->vel_x - 0xA;
        } else {
            obj->f09 = 1;
            *(u8 *)&obj->f336 = 0;
            s->cooldown = 0;
            s->flags = s->flags & 0xFB;
        }
        break;
    case 2:
        if (obj->prev_anim_id != (u8)obj->anim_id) {
            Actor_anim_select_no_yaw_pose((u8 *)obj, (u8)obj->anim_id, 0);
            obj->prev_anim_id = obj->anim_id;
        } else if (obj->fA7 == -1) {
            obj->f09 = 1;
            *(u8 *)&obj->f336 = 0;
            s->cooldown = 0;
            obj->anim_id = 0;
            s->flags = s->flags & 0xFB;
            Actor_anim_select_no_yaw_pose((u8 *)obj, 0, 0);
            obj->prev_anim_id = obj->anim_id;
        }
        break;
    }
    if (!(Contact_move_actor((u8 *)obj) & 0x3000)) {
        yy = Record_height_probe((u8 *)obj);
        obj->pos.y = yy;
        obj->f20 = (u32)(s32)yy << 16;
    }
}

void Stage_pickup_drop_first(void *, void *);
void Contact_clear_carry_links(s32 object_addr);
/* fx = Pool_take_small_effect(); when it is non-null: fx->kind = 5, f2 = 0x80, f3 = 0x40, f38 = f180[1]; Stage_pickup_drop_first(obj, &f180). Then Contact_clear_carry_links(obj); f00 = 1; f02 = 0; f03 = 1; f04 = 1; the words at 0x8 and 0xC = 0; pos = f180[2]; f1C, f20, f24 = f180[1].vx, vy, vz shifted left 16; Actor_move_by_heading(obj, -0x300, -0x400, 0). */
void Stg_launch_from_second_point(StgRec *obj) {
    StgFx *fx;

    fx = (StgFx *)Pool_take_small_effect();
    if (fx != NULL) {
        fx->flag = 5;
        fx->kind = 0x80;
        fx->f3 = 0x40;
        fx->pos = *(StgPos *)&obj->f180[1]; /* PS1-layout */
        Stage_pickup_drop_first(obj, &obj->f180);
    }
    Contact_clear_carry_links(PS1_A(obj));
    obj->f00 = 1;
    obj->f02 = 0;
    obj->f03 = 1;
    obj->f04 = 1;
    STG_SET_BYTE_QUAD(obj->f08, obj->f09, obj->state, obj->f0B, 0, 0, 0, 0);
    STG_SET_BYTE_QUAD(obj->f0C, obj->f0D, obj->f0E, obj->f0F, 0, 0, 0, 0);
    obj->pos = *(StgPos *)&obj->f180[2]; /* PS1-layout */
    obj->f1C = (u32)(s32)obj->f180[1].vx << 0x10;
    obj->f20 = (u32)(s32)obj->f180[1].vy << 0x10; /* stores in this order (f1C, f20, f24) to match */
    obj->f24 = (u32)(s32)obj->f180[1].vz << 0x10;
    Actor_move_by_heading((u8 *)obj, -0x300, -0x400, 0);
    ((StgMove *)obj)->rot = ((StgMove *)obj)->rot; /* the original copies the rotation onto itself */
}

s32 Actor_probe_target_direction(u8 *, u8 *, s16 *, s32 *);
void Stg_turning_actor_fire_burst(StgRec *);
void Stg_turning_actor_throw_fragments(StgRec *);

/* The same body as st0c Stg_turning_actor_check_attack (a per-frame step of an actor with a probe, a cooldown and an attack state; see there).
 * The turning actor's per-frame step (called by Stg_turning_actor_step): probes the player and enters the attack state 3, else runs Stg_turning_actor_throw_fragments. */
void Stg_turning_actor_check_attack(StgRec *actor) {
    StgSub2E8 *s = (StgSub2E8 *)((u8 *)actor + 0x2E8); /* PS1-layout */
    PL_WORK *pl = (PL_WORK *)Player_work;

    pl->fC4 = pl->pos;
    ((StgProbeRec *)actor)->probe = actor->f180[1];
    if ((u32)actor->f80 <= 0x7FFFFF && (actor->f06 & 0x80)) {
        if ((Actor_probe_player_direction((u8 *)actor, (u8 *)pl, (SVECTOR *)((u8 *)actor + 0x310 /* PS1-layout */), (VECTOR *)((u8 *)actor + 0x318 /* PS1-layout */), actor->f56 + (s16)actor->f32C) & 2) /* PS1-layout */
            && s->cooldown == 0) {
            s->resume_mode = actor->f09;
            s->resume_state = actor->state;
            actor->f09 = 3;
            s->attack_flags |= 4;
        } else if (s->cooldown != 0) {
            s->cooldown = s->cooldown - 1;
        }
    }
    if (actor->f09 != 3) {
        ((StgProbeRec *)actor)->probe = actor->f180[0];
        if ((Actor_probe_target_direction((u8 *)actor, (u8 *)pl, (s16 *)((u8 *)s + 0x28) /* PS1-layout */, (s32 *)((u8 *)s + 0x30) /* PS1-layout */) & 2) && !(s->attack_flags & 0xA)) {
            s->attack_flags |= 2;
            s->throw_delay = 0x14;
            s->throws_left = 3;
            s->throw_interval = 0;
        }
    }
    if (actor->f09 == 3) {
        actor->anim_id = 1;
        s->timer = 3;
        s->cooldown = 0;
        s->attack_flags &= 0xF5;
        Stg_turning_actor_fire_burst(actor);
    } else {
        Stg_turning_actor_throw_fragments(actor);
    }
}

/* A per-frame step of an actor that throws two fragments (pool objects of kind 0x2E, sub-kind 0x42): `s[0x54]` is set when the actor's f80 is below
 * 0x200000, `s[0x4E]` bits 2 and 8 (0xA) enable the step, `s[0x50]` and `s[0x51]` count down two delays, and `s[0x4F]` counts the throws left.
 * Each fragment starts at the actor's second saved position, 0x22 above it (0x78 when s[0x54] is set), and is moved by Position_add_rotated_offset along the
 * actor's heading, to one side or the other (the loop's two passes).
 * The same function as st0a's Stg_turning_actor_throw_fragments (identical asm: tools/families.py).
 * Called by Stg_turning_actor_check_attack: throws two fragments (pool objects kind 0x2E, sub-kind 0x42) to either side while its counters allow. */
void Stg_turning_actor_throw_fragments(StgRec *obj) {
    StgSub2E8 *s = (StgSub2E8 *)((u8 *)obj + 0x2E8); /* PS1-layout */
    StgRec *o;
    s16 y; /* NEEDED: a halfword (5 listing lines differ as an s32) */
    s8 i; /* NEEDED: a byte counter, the loop tests `sll 24` (as an s32 528 B against 544, 23 lines differ) */

    if ((u32)obj->f80 <= 0x1FFFFF) {
        s->throw_high = 1;
    } else {
        s->throw_high = 0;
    }
    if (s->attack_flags & 0xA) {
        if (s->throw_delay == 0) {
            s->attack_flags |= 8;
            if (s->throw_interval == 0) {
                s->throw_interval = 5;
                if (s->throws_left != 0) {
                    i = 1;
                    do {
                        o = (StgRec *)Pool_take_class60_actor();
                        if (o != NULL) {
                            Sound_queue_command_at(0xEB, &obj->pos);
                            o->f00 = 1;
                            o->f02 = 0x2E;
                            o->f03 = 0x42;
                            o->f64 = obj->f56;
                            o->pos.x = obj->f180[1].vx;
                            o->pos.z = obj->f180[1].vz;
                            o->f1C = (u32)(s32)o->pos.x << 16;
                            o->f24 = (u32)(s32)o->pos.z << 16;
                            if (s->throw_high == 0) {
                                y = obj->f180[1].vy + 0x22;
                                o->f66 = 0x80;
                                o->pos.y = y;
                                o->f20 = (u32)(s32)y << 16;
                                if (i != 0) {
                                    Position_add_rotated_offset((s16 *)&o->pos, (s32 *)&((StgMove *)o)->fix, obj->f56 & 0xFFF, 0x800, 0, 0x8F0);
                                } else {
                                    Position_add_rotated_offset((s16 *)&o->pos, (s32 *)&((StgMove *)o)->fix, obj->f56 & 0xFFF, 0x800, 0, 0xFF710);
                                }
                            } else {
                                y = obj->f180[1].vy + 0x78;
                                o->f66 = 0;
                                o->pos.y = y;
                                o->f20 = (u32)(s32)y << 16;
                                if (i != 0) {
                                    Position_add_rotated_offset((s16 *)&o->pos, (s32 *)&((StgMove *)o)->fix, obj->f56 & 0xFFF, 0x800, 0, 0x280);
                                } else {
                                    Position_add_rotated_offset((s16 *)&o->pos, (s32 *)&((StgMove *)o)->fix, obj->f56 & 0xFFF, 0x800, 0, 0xFFD80);
                                }
                            }
                        }
                    } while (--i >= 0);
                    s->throws_left--;
                } else {
                    s->attack_flags &= 0xF5;
                }
            } else {
                s->throw_interval--;
            }
        } else {
            s->throw_delay--;
        }
    }
}

void Memory_copy_words(s32 *src, s32 *dst, s32 count);
typedef void StgByteFn(u8 *); /* the handlers of St11_shooter_handlers take the record as a byte pointer (St11_defer_record_3C0_free_67A0) */
extern u32 St11_shooter_handlers[];

/* pos2 = pos, fix2 = fix, rot2 = the halfword triple at 0x320; f15E = 0x4210; calls St11_shooter_handlers[f08](obj); Memory_copy_words(rec + 0x310, scratchpad + 0x120, 8); Actor_pose_build_yaw(obj). When f00 mask 2: Shadow_queue_actor(obj, 0x50, 0x200, 0).
 * When the byte f36A has mask 8: when the word at 0x5C differs from the word at f320: when byte f370 is 0, Sound_queue_command_at(0x147, &pos) and f370 = 0xA, else f370--; when they are equal, f370 = 0. Then the triple at 0x308 = the triple at 0x190; Nearobj_append_single(rec + 0x308, 0xA0, 0, 0x8000, f01, rec + 0x330, halfword at 0x364 | 0x4080000, 0, 0).
 * Last: the word at 0x330 = 0.
 * The shooter's per-frame wrapper (the same code as st0c Stg_shooter_run; no table or call in st11 refers to it): runs the three-entry state table St11_shooter_handlers (slot 0 Stg_shooter_init, slot 1 Stg_shooter_step). */
void Stg_shooter_run(StgRec *obj) {
    StgShooter308 *s = &((StgShooterRec *)obj)->shooter;

    ((StgMove *)obj)->pos2 = ((StgMove *)obj)->pos;
    ((StgMove *)obj)->fix2 = ((StgMove *)obj)->fix;
    ((StgMove *)obj)->rot2 = *(StgPos *)((u8 *)obj + 0x320); /* PS1-layout */
    obj->f15E = 0x4210;
    PS1_FN(StgByteFn, St11_shooter_handlers[obj->f08])((u8 *)obj);
    Memory_copy_words((s32 *)((u8 *)obj + 0x310), (s32 *)MEMMAP_PTR(SCRATCHPAD(0x120)), 8); /* PS1-layout */
    Actor_pose_build_yaw((u8 *)obj);
    if (obj->f00 & 2) {
        Shadow_queue_actor((u8 *)obj, 0x50, 0x200, 0);
    }
    if (obj->f36A & 8) {
        if (*(s32 *)((u8 *)obj + 0x5C) != *(s32 *)&obj->f320) { /* PS1-layout */
            if (*(s8 *)&obj->f370 == 0) {
                Sound_queue_command_at(0x147, &obj->pos);
                *(s8 *)&obj->f370 = 0xA;
            } else {
                *(s8 *)&obj->f370 = *(s8 *)&obj->f370 - 1;
            }
        } else {
            *(s8 *)&obj->f370 = 0;
        }
        *(StgPos *)s = *(StgPos *)((u8 *)obj + 0x190); /* PS1-layout */
        Nearobj_append_single((u8 *)s, 0xA0, 0, 0x8000, obj->f01, (u8 *)s + 0x28 /* PS1-layout */,
                     (u16)s->f364 | 0x4080000, 0, 0);
    }
    STG_SET_HALF_PAIR(s->f330, s->f332, 0, 0); /* one word store over f330 and f332 */
}

/* Actor setup: registers the record (Table_lookup_entry_stage), sets scale and colour, flag byte f36A = 8, clears the block at
 * +0x310..+0x337 (the f320 SVECTOR with it) and the counters f36B, f36C and f370, f364 from descriptor byte 10 and the
 * height fields f6E/fB0/fB2 from byte 8 * 16. The object's kind is not known.
 * Slot 0 of the shooter's three-entry state table St11_shooter_handlers (slot 1 Stg_shooter_step, run by Stg_shooter_run). */
void Stg_shooter_init(u8 *record) {
    StgRec *r = (StgRec *)record; /* the actor's whole record (the table passes it as u8 *) */
    s32 height;
    r->rot_x = 0;
    r->rot_z = 0;
    r->f00 |= 2;
    Table_lookup_entry_stage((u8 *)r, NULL);
    STG_SET_HALF_PAIR(r->f328, r->f32A, 0, 0);
    r->scale_xy = 0x02000200;
    STG_SET_SCALEZ_COLOUR(r, 0x200, 0);
    r->f36A = 8;
    r->f366 = 0x28;
    r->sub.f4 = 2;
    r->sub.f6 = 9;
    r->f350 = 4;
    STG_SET_HALF_PAIR(r->f310, r->f312, 0, 0);
    r->f314 = 0;
    r->f318 = 0;
    STG_SET_HALF_PAIR(r->f31C, r->f31E, 0, 0);
    STG_SET_HALF_PAIR(r->f320.vx, r->f320.vy, 0, 0);
    STG_SET_HALF_PAIR(r->f320.vz, r->f320.pad, 0, 0);
    STG_SET_HALF_PAIR(r->f32C, r->f32E, 0, 0);
    STG_SET_HALF_PAIR(r->f330, r->f332, 0, 0);
    STG_SET_HALF_PAIR(r->f334, r->f336, 0, 0);
    *(u8 *)&r->f36C = 0;
    r->f36B = 0;
    *(u8 *)&r->f370 = 0;
    r->f368 = r->f328;
    STG_SET_HALF_BYTE_BYTE_WORD(r->sub.flags, r->sub.f2, r->sub.cnt, r->f80);
    r->f364 = PS1_P(u8, PS1_P(u32, D_80098844)[r->f02])[10];
    Chase_init((u8 *)r + 0x338, 12, (u32)-0x60); /* PS1-layout */
    height = PS1_P(u8, PS1_P(u32, D_80098844)[r->f02])[8] * 16;
    r->f08 = 1;
    r->f09 = 0;
    r->state = 0;
    r->f15E = 0x4210;
    r->f78 = 0;
    r->f6E = height;
    r->fB0 = height;
    r->fB2 = height;
}

extern u32 St11_shooter_mode_handlers[];
/* The same function as st0a's Stg_shooter_step (identical asm: tools/families.py).
 * Slot 1 of the shooter's three-entry state table St11_shooter_handlers (slot 0 Stg_shooter_init): the hit check and damage, then its four-entry action table (0 Stg_shooter_watch, 1 Stg_shooter_fire, 2 Stg_shooter_wait_next_shot, 3 Stg_launch_from_third_point when the life runs out). */
void Stg_shooter_step(u8 *h) {
    StgRec *obj = (StgRec *)h; /* the table passes the record as u8 * */
    StgShooter308 *sub = &((StgShooterRec *)obj)->shooter;
    u32 dmg;

    if (Chase_step_toward_player_with_yaw((u8 *)obj + 0x338, (u8 *)obj, obj->f56 + obj->f320.vy) == 0) { /* PS1-layout */
        obj->f36A = obj->f36A & 0xEF;
    } else {
        obj->f36A = (obj->f36A | 0x10) & 0xFB;
    }
    dmg = PS1_GET_HALF_PAIR_WORD(sub->f330, sub->f332) & 16777215; /* the word over f330 and f332 */
    if (dmg != 0) {
        obj->f15E = 0x7FFF;
        obj->fB2 = obj->f6E;
        obj->f6E = obj->f6E - dmg;
        sub->f36A |= 4; /* f36A through the +0x308 base */
        if (obj->f6E <= 0) {
            obj->f09 = 3;
            obj->state = 0;
            sub->f36A &= 0xF7;
        } else {
            Sound_queue_command_at(0xA0, &obj->pos);
        }
    }
    PS1_FN(StgFn, St11_shooter_mode_handlers[obj->f09])(obj);
}

/* Hands the record `rec` back to the 0x3C0-byte actor pool at D_8009F108: one call of Pool_defer_class20_free, which marks its slot for deferred release (a pending bit, masked by the in-use word) and clears its first byte; Pool_flush_pending_frees frees the slot later. */
void St11_defer_record_3C0_free_67A0(u8 *rec) {
    Pool_defer_class20_free(rec);
}

void Stg_track_player_pitch(StgRec *);

/* The same body as st0c Stg_shooter_watch (a per-frame step of an actor with a timer, a flag byte and a probe; see there).
 * Action 0 of the shooter's four-entry action table St11_shooter_mode_handlers (run by Stg_shooter_step): watches for the player and, when its probe toward the player (Actor_probe_player_direction) reports bit 2 with the cooldown at 0, starts a burst of 3 shots (action 1, Stg_shooter_fire). */
void Stg_shooter_watch(StgRec *actor) {
    StgShooter308 *sub = &((StgShooterRec *)actor)->shooter;
    PL_WORK *pl = (PL_WORK *)Player_work;

    if (*(s8 *)&actor->f36C != 0) {
        *(s8 *)&actor->f36C = *(s8 *)&actor->f36C - 1;
    }
    if (!(actor->f36A & 0x10)) {
        if (actor->f36B == 0) {
            actor->f36A = actor->f36A & 0xEF;
        } else {
            actor->f36B = actor->f36B - 1;
            actor->f36A = actor->f36A | 0x10;
        }
    } else {
        actor->f36B = 0xB4;
        if ((u32)(actor->f80 + 0xFFFF7FFF) <= 0xA17FFE) {
            pl->fC4 = pl->pos;
            ((StgShooterRec *)actor)->probe = actor->f180[2];
            if ((Actor_probe_player_direction((u8 *)actor, Player_work, &((StgShooterRec *)actor)->shooter.probe_shift, &((StgShooterRec *)actor)->shooter.probe_offset, actor->f56 + actor->f320.vy) & 2)
                && *(s8 *)&actor->f36C == 0) {
                actor->f09 = 1;
                actor->f36E = 0;
                ((StgShooterRec *)actor)->shooter.burst = 3;
            }
        }
    }
    if (sub->f36A & 0x14) {
        s32 base = actor->f56 + sub->f320.vy;

        sub->f320.vy = (sub->f320.vy + Bearing_step_yaw((SVECTOR *)&actor->pos, (SVECTOR *)&pl->pos, base & 0xFFF, 0x10)) & 0xFFF;
        Stg_track_player_pitch(actor);
    }
}

void Math_aim_at_target_with_lead(u8 *, PL_WORK *, s32, s32, s32);
/* Turn toward the player, launch a shot and effect, and advance the burst.
 * Action 1 of the shooter's four-entry action table St11_shooter_mode_handlers: fires one shot of the burst from its fourth point (sound 0x148), then action 2 (Stg_shooter_wait_next_shot) with 0x46 frames to the next shot. */
void Stg_shooter_fire(StgRec *r) {
    StgShooter308 *sh = &((StgShooterRec *)r)->shooter;
    PL_WORK *pl = (PL_WORK *)Player_work;
    StgRec *shot;
    StgFx *fx;
    s32 cosine, sine;
    s32 heading;

    if (sh->burst == 0) {
        return;
    }
    heading = r->f56 + r->f320.vy;
    r->f320.vy = (r->f320.vy + Bearing_step_yaw((SVECTOR *)&r->pos, (SVECTOR *)&pl->pos, heading & 0xFFF, 0x10)) & 0xFFF;
    shot = (StgRec *)Pool_take_class60_actor();
    if (shot != NULL) {
        Sound_queue_command_at(0x148, &r->pos);
        shot->f00 = 3;
        shot->f02 = 1;
        shot->f04 = 0;
        shot->f0F = 3;
        shot->pos.x = r->f180[3].vx;
        shot->pos.y = r->f180[3].vy;
        shot->pos.z = r->f180[3].vz;
        shot->f1C = (u32)(s32)shot->pos.x << 16;
        shot->f20 = (u32)(s32)shot->pos.y << 16;
        shot->f24 = (u32)(s32)shot->pos.z << 16;
        pl->fC4 = pl->pos;
        ((StgShooterRec *)r)->probe = r->f180[2];
        if (Actor_probe_player_direction((u8 *)r, Player_work, &((StgShooterRec *)r)->shooter.probe_shift, &((StgShooterRec *)r)->shooter.probe_offset, r->f56 + r->f320.vy) & 2) {
            pl->fC4.x = pl->pos.x;
            pl->fC4.y = pl->pos.y - 0x50;
            pl->fC4.z = pl->pos.z;
        } else {
            r->f80 = SquareRoot0(r->f80);
            cosine = rcos(r->f56 + 0x800 + r->f320.vy);
            sine = rsin(r->f56 + 0x800 + r->f320.vy);
            pl->fC4.x = r->pos.x + ((u32)(sine * r->f80) >> 12);
            pl->fC4.y = pl->pos.y - 0x50;
            pl->fC4.z = r->pos.z + ((u32)(cosine * r->f80) >> 12);
        }
        Math_aim_at_target_with_lead((u8 *)shot, pl, sh->f366, 0, 0xAC);
        Stg_track_player_pitch(r);
        fx = (StgFx *)Pool_take_small_effect();
        if (fx != NULL) {
            fx->flag = 3;
            fx->kind = 0x83;
            fx->f3 = 0;
            fx->f1C = r->f180[3].vx;
            fx->f1E = r->f180[3].vy;
            fx->f20 = r->f180[3].vz;
        }
    }
    sh->countdown = 0x46;
    sh->burst--;
    r->f09 = 2;
}


/* When byte f36A has mask 0x14 and f36E is below 0x3C: turn = Bearing_step_yaw(&pos, &pl->pos, (f56 + f320.vy) & 0xFFF, 0x10); f320.vy = (f320.vy + turn) & 0xFFF; Stg_track_player_pitch(obj). Then, when f36E is 0: when the byte at 0x36D is non-zero, f09 = 1; otherwise the byte at 0x36D = 3, the byte at 0x36C = 0x3C and f09 = 0. When it is non-zero: it is decremented.
 * Action 2 of the shooter's four-entry action table St11_shooter_mode_handlers: counts the shot countdown down (turning toward the player), then fires again (action 1) or, with the burst spent, reloads 3 shots with a 0x3C cooldown and watches (action 0). */
void Stg_shooter_wait_next_shot(StgRec *obj) {
    StgShooter308 *sub = &((StgShooterRec *)obj)->shooter;
    PL_WORK *pl = (PL_WORK *)Player_work;

    if ((obj->f36A & 0x14) && (obj->f36E < 0x3C)) {
        s32 base = obj->f56 + obj->f320.vy; /* a local: the inline sum masked loads the halfwords unsigned (lhu) */
        s32 turn = Bearing_step_yaw((SVECTOR *)&obj->pos, (SVECTOR *)&pl->pos, base & 0xFFF, 0x10);
        obj->f320.vy = (obj->f320.vy + turn) & 0xFFF;
        Stg_track_player_pitch(obj);
    }
    if (sub->countdown == 0) { /* f36E through the +0x308 base; obj->f36E here and at the decrement costs 2 lines / 20 (lbu/sb 0x36e(s0) for 0x66(s1); m7-rul28a r2) */
        if (sub->burst != 0) {
            obj->f09 = 1;
            return;
        }
        sub->burst = 3;
        sub->cooldown = 0x3C;
        obj->f09 = 0;
        return;
    }
    sub->countdown = sub->countdown - 1; /* f36E through the +0x308 base, see the test above */
}

/* When Pool_take_small_effect() returns a record, copies the third stored position (f180[2]) into it and calls
 * Stage_pickup_drop_first(rec, &f180). Then initializes the stage record on its first pass (f03 == 0: state bytes,
 * position and fixed-point coordinates from f180[2], Actor_move_by_heading) or sets f08 = 2. */
/* 260 B. The rotation copied onto itself after the last call is a self-assignment ([M32], devicelint D2) admitted for this family alone
 * (RULES-Q1 (a), user 2026-12-13; docs/hard/hard-m7-opusform4.md). Without it the tail addresses the record through a0 instead of s0 (6 lines). Covered by functest st11_Stg_launch_from_third_point. */
/* FAKEMATCH(self-assign): the rotation copied onto itself after the last call keeps the record in s0 (RULES-Q1 (a), user 2026-12-13) */
void Stg_launch_from_third_point(StgRec *rec) {
    StgFx *fx;

    fx = (StgFx *)Pool_take_small_effect();
    if (fx != NULL) {
        fx->flag = 5;
        fx->kind = 0x80;
        fx->f3 = 0x40;
        fx->pos = *(StgPos *)&rec->f180[2]; /* PS1-layout */
        Stage_pickup_drop_first((u8 *)rec, &rec->f180);
    }
    if (rec->f03 == 0) {
        rec->f00 = 1;
        rec->f02 = 0;
        rec->f03 = 1;
        rec->f04 = 1;
        STG_SET_BYTE_QUAD(rec->f08, rec->f09, rec->state, rec->f0B, 0, 0, 0, 0);
        STG_SET_BYTE_QUAD(rec->f0C, rec->f0D, rec->f0E, rec->f0F, 0, 0, 0, 0);
        rec->pos = *(StgPos *)&rec->f180[2]; /* PS1-layout */
        rec->f1C = (u32)(s32)rec->f180[2].vx << 0x10;
        rec->f20 = (u32)(s32)rec->f180[2].vy << 0x10;
        rec->f24 = (u32)(s32)rec->f180[2].vz << 0x10;
        Actor_move_by_heading((u8 *)rec, -0x300, -0x400, 0);
        ((StgMove *)rec)->rot = ((StgMove *)rec)->rot; /* no code on PS1 (the same copy in Stg_launch_from_second_point does emit code) */
    } else {
        rec->f08 = 2;
    }
}

s16 Math_compute_launch_pitch(s16 *, s16 *, s16, s16, s16);
void Stg_step_angle_away(StgRec *, s16, s16);
void Stg_step_angle_toward(StgRec *, s16, s16);
void Stg_retarget_angle_away(StgRec *, s16, s16);
void Stg_retarget_angle_toward(StgRec *, s16, s16);
/* Turn the stored pitch toward its target in steps of 0x20. When the watched
 * word changes, recalculate the target from the player position and speed;
 * retain the watched word for the next update. */
/* The narrow-latch device (P-Q1, user 2026-11-29): `first = old` copies the masked u32 `old` (range 0..0xFFF, so it fits) into the
 * register-only u16 local `first`, both live for the two retarget tests; the asm never loads or stores `first` at halfword width,
 * and widening it breaks the match (formlint: u32 or s32 changes 29 to 54 lines). Functest st0a_Stg_track_player_pitch (it runs
 * this copy too) feeds the source 0, 0xfff and 0xffff before the mask. */
/* FAKEMATCH(D7, narrow-latch, edited body): the +0x308 sub-record address is set at the top and used once, for the last store, after the step calls (D7, refused 2026-10-26); `first` is a register-only u16 copy of the masked u32 `old`, range 0..0xFFF (narrow-latch, P-Q1 2026-11-29). */
void Stg_track_player_pitch(StgRec *r) {
    u8 *sub = (u8 *)r + 0x308; /* PS1-layout */
    /* The two angle arguments of the step calls, in call order, shared by both branches: `first` is the target pitch (f368) in the
     * unchanged branch and the old pitch in the changed one; `second` is the current pitch (f328) in the unchanged branch and the
     * new target in the changed one. NEEDED: as u32 or s32 either one changes 29 to 54 lines. */
    u16 first, second;
    u32 old; /* the pitch before the new target is stored. NEEDED: u16 changes 13 lines, s32 1 line; 456 B. */
    PL_WORK *pl = (PL_WORK *)Player_work;

    if (*(s32 *)((u8 *)r + 0x348) == r->f80) { /* PS1-layout */
        u16 target = r->f368; /* the field's own type. NEEDED: u32 or s32 changes 5 lines. */

        if ((s16)target != (s16)r->f328) {
            second = r->f328 & 0xfff;
            /* NEEDED: the assignment inside the test; as its own statement before the test it changes 5 lines. */
            if ((first = target & 0xfff) < 0x800) {
                if (second >= 0x800 && second < 0xfff) {
                    Stg_step_angle_away(r, first, second);
                } else {
                    Stg_step_angle_toward(r, first, second);
                }
            }
            if (first >= 0x800 && first < 0xfff) {
                if (second < 0x800) {
                    Stg_step_angle_away(r, first, second);
                } else {
                    Stg_step_angle_toward(r, first, second);
                }
            }
        }
    } else {
        old = r->f328 & 0xfff;
        first = old;
        pl->fC4 = pl->pos;
        /* NEEDED: one chained assignment; `second` assigned first and stored twice changes 28 lines (452 B). */
        second = r->f368 = Math_compute_launch_pitch(((StgRecVec3Arr *)r)->launch_pos.values, ((PlWorkPosArr *)pl)->target_pos.values, r->f366, 0, 0xac) & 0xfff;
        r->f328 = second;
        if (old < 0x800) {
            if (second >= 0x800 && second < 0xfff) {
                Stg_retarget_angle_away(r, old, second);
            } else {
                Stg_retarget_angle_toward(r, old, second);
            }
        }
        if (first >= 0x800 && first < 0xfff) {
            if (second < 0x800) {
                Stg_retarget_angle_away(r, first, second);
            } else {
                Stg_retarget_angle_toward(r, first, second);
            }
        }
    }
    *(s32 *)(sub + 0x40) = r->f80; /* PS1-layout */
}

/* Move the stored angle away from the target by 0x20 when their distance exceeds 0x20. */
void Stg_step_angle_away(StgRec *rec, s16 target, s16 current) {
    s32 signed_distance = target - current;
    u32 distance;

    distance = signed_distance < 0 ? -signed_distance : signed_distance;
    if ((s32)distance >= 0x21) /* NEEDED: removing the cast changes 1 line; 88 B. */ {
        if (current < target) {
            rec->f328 = current - 0x20;
        } else {
            rec->f328 = current + 0x20;
        }
    } else {
        rec->f328 = target;
    }
}

/* Step the stored angle toward the target by at most 0x20. */
void Stg_step_angle_toward(StgRec *rec, s16 target, s16 current) {
    s32 signed_distance = target - current;
    u32 distance;

    distance = signed_distance < 0 ? -signed_distance : signed_distance;
    if ((s32)distance >= 0x21) /* NEEDED: removing the cast changes 1 line; 88 B. */ {
        if (current < target) {
            rec->f328 = current + 0x20;
        } else {
            rec->f328 = current - 0x20;
        }
    } else {
        rec->f328 = target;
    }
}

/* d = |value - reference|; when d >= 0x21: f328 = value + 0x20 when reference < value, else value - 0x20. */
void Stg_retarget_angle_away(StgRec *obj, s16 value, s16 reference) {
    s32 d = value - reference;

    if (d < 0) {
        d = -d;
    }
    if (d >= 0x21) {
        if (reference < value) {
            obj->f328 = value + 0x20;
        } else {
            obj->f328 = value - 0x20;
        }
    }
}

/* d = |value - reference|; when d >= 0x21: f328 = value - 0x20 when value > reference, else value + 0x20. */
void Stg_retarget_angle_toward(StgRec *obj, s16 value, s16 reference) {
    s32 d;

    d = value - reference;
    if (d < 0) {
        d = -d;
    }
    if (d >= 0x21) {
        if (value > reference) {
            obj->f328 = value - 0x20;
        } else {
            obj->f328 = value + 0x20;
        }
    }
}

extern u32 St11_sprite_drop_states[];
/* Per-frame entry of the dropping sprite object (entry 1 of the kind table St11_pool_60_handlers): copies pos, fix and rot to pos2, fix2 and
 * rot2, then runs state f08 of St11_sprite_drop_states (Stg_sprite_drop_init, Stg_sprite_drop_step, Stg_sprite_drop_end). */
void Stg_sprite_drop_run(ObjHdr *h) {
    StgRec *obj = (StgRec *)h;
    ((StgMove *)obj)->pos2 = ((StgMove *)obj)->pos;
    ((StgMove *)obj)->fix2 = ((StgMove *)obj)->fix;
    ((StgMove *)obj)->rot2 = ((StgMove *)obj)->rot;
    PS1_FN(StgFn, St11_sprite_drop_states[obj->f08])(obj);
}

/* A sprite-drawing record past StgRec's words f88/f8C (the sprite packet's header and colour): the packet's position and texture bytes, its size and
 * scroll halfwords, and the sprite drop's hit word Nearobj_append_single fills (the layout st05 types as St05SpriteRec). Readers: Stg_sprite_drop_init and
 * Stg_sprite_drop_step (each field). */
typedef struct {
    u8 head[0x90];
    StgPosUV draw;  /* 0x90: x, y, z copied from pos; u, v the texture bytes (0x40/0x80 or the frame tables) */
    u16 size;       /* 0x98: 0x20 or 0x10, also Nearobj_append_single's second argument */
    u16 scroll;     /* 0x9A: cleared at set-up, then (+8) & 0x3F each step when f0F bit 0 is clear */
    u8 pad9C[0x20];
    u32 hit;        /* 0xBC: the area word Nearobj_append_single fills; mask 0x02000000 ends the drop */
} St11SpriteRec;
PS1_LAYOUT(St11SpriteRec, 0xC0);
extern u8 St11_drop_sprite_u[12];
extern u8 St11_drop_sprite_v[11];
extern u8 St11_drop_sprite_flag8_u[12];
extern u8 St11_drop_sprite_flag8_v[11];
/* Sets up the effect record that st05's Stg_sprite_drop_run steps from its table st05's D_80131CDC (state 0): bits 0x22 of f00, a sprite packet (+0x88 header, +0x8C colour, +0x90..+0x94 the position, +0x96 / +0x97 the
 * texture bytes: 0x40 / 0x80, or the first pair of St11_drop_sprite_u (flag 8 clear) / St11_drop_sprite_flag8_u with flag 1 of f0F set; +0x98 the size, +0x9A cleared), the kind byte f0E and the lifetime f0B from the flag bits
 * of f0F (1, 2, 0x10, 0x20), starts the effect Nearobj_append_single on +0xBC and sets the state f08 to 2 when Contact_probe_actor returns nonzero, else to the next one.
 * The same function as st05's Stg_sprite_drop_init (identical asm: tools/families.py).
 * Slot 0 of the sprite drop's state table (by f08) St11_sprite_drop_states. */
void Stg_sprite_drop_init(StgRec *obj) {
    u32 flags;

    obj->f00 |= 0x22;
    ((St11SpriteRec *)obj)->scroll = 0;
    /* `obj->f0F` is read 5 times: cached in a local it gives 33 differing lines (452 -> 436 B) (formlint) */
    flags = obj->f0F;
    if (!(flags & 1)) {
        ((St11SpriteRec *)obj)->draw.u = 0x40;
        ((St11SpriteRec *)obj)->draw.v = 0x80;
        if (!(obj->f0F & 0x10)) {
            obj->f8C = 0x2C808080;
        } else {
            obj->f8C = 0x2C6060C0;
        }
        obj->f88 = 0x3D08000E;
    } else {
        if (!(flags & 8)) {
            ((St11SpriteRec *)obj)->draw.u = St11_drop_sprite_u[0];
            ((St11SpriteRec *)obj)->draw.v = St11_drop_sprite_v[0];
        } else {
            ((St11SpriteRec *)obj)->draw.u = St11_drop_sprite_flag8_u[0];
            ((St11SpriteRec *)obj)->draw.v = St11_drop_sprite_flag8_v[0];
        }
        obj->f8C = 0x2C808080;
        obj->f88 = 0x3D48000E;
    }
    ((St11SpriteRec *)obj)->draw.x = obj->pos.x;
    ((St11SpriteRec *)obj)->draw.y = obj->pos.y;
    ((St11SpriteRec *)obj)->draw.z = obj->pos.z;
    if (!(obj->f0F & 2)) {
        ((St11SpriteRec *)obj)->size = 0x20;
        if (!(obj->f0F & 0x10)) {
            obj->f0E = 4;
        } else {
            obj->f0E = 0x20;
        }
    } else {
        ((St11SpriteRec *)obj)->size = 0x10;
        obj->f0E = 8;
    }
    if (!(obj->f0F & 0x20)) {
        obj->f0B = 0xF0;
    } else {
        obj->f0B = 0x4B;
    }
    obj->f10 = 0;
    obj->f78 = 0;
    STG_SET_HALF_PAIR(obj->fBC, obj->fBE, 0, 0);
    Nearobj_append_single((u8 *)&obj->pos, ((St11SpriteRec *)obj)->size, 0, 0xA000, obj->f01, (u8 *)obj + 0xBC /* PS1-layout */,
                  *(s8 *)&obj->f0E | 0x08000000, 0, 0x80);
    if (Contact_probe_actor((u8 *)obj) != 0) {
        obj->f08 = 2;
    } else {
        obj->f08 = obj->f08 + 1;
    }
}

void Shadow_queue_at_ground(void *, s32, s32, s32);
void Stage_idx_damage_hit_mask(s32 a, s32 b);
s32 Contact_probe_actor(u8 *);
void Pool_defer_class60_free(u8 *rec);
extern u8 St11_drop_sprite_v[11]; /* PS1-layout: elements 1, 3, .. 11 of the 12-byte pair table St11_drop_sprite_u */
extern u8 St11_drop_sprite_flag8_v[11]; /* PS1-layout: the same for the table St11_drop_sprite_flag8_u */

/* Counts f0B down and updates the look that f0F selects (the halfword +0x9A, or the bytes +0x96/+0x97 from
 * St11_drop_sprite_u/St11_drop_sprite_flag8_u with Shadow_queue_at_ground). While f0B runs and pos.y < 0 it moves the record; otherwise it
 * clears f00 (Pool_defer_class60_free). Unless word +0xBC mask 0x02000000 ends the pass early, it submits the position
 * (Nearobj_append_single) and processes the record Contact_probe_actor returns (Stage_idx_damage_hit_mask); f08 advances.
 * Slot 1 of the sprite drop's state table (by f08) St11_sprite_drop_states. */
void Stg_sprite_drop_step(StgRec *obj) {
    s32 r;
    s32 idx;
    s32 cnt;
    u32 flags;

    cnt = obj->f0B - 1;
    obj->f0B = cnt;
    flags = obj->f0F;
    if (!(flags & 1)) {
        ((St11SpriteRec *)obj)->scroll = (((St11SpriteRec *)obj)->scroll + 8) & 0x3F;
    } else {
        idx = (0xF0 - (cnt & 0xFF)) % 6;
        if (!(flags & 8)) {
            ((St11SpriteRec *)obj)->draw.u = St11_drop_sprite_u[idx * 2];
            ((St11SpriteRec *)obj)->draw.v = St11_drop_sprite_v[idx * 2];
        } else {
            ((St11SpriteRec *)obj)->draw.u = St11_drop_sprite_flag8_u[idx * 2];
            ((St11SpriteRec *)obj)->draw.v = St11_drop_sprite_flag8_v[idx * 2];
        }
        obj->f8C = 0x2C808080;
        PC_HOOK(key_part, 0);
        Shadow_queue_at_ground(&obj->pos, 0x30, 0x200, 0);
    }
    if ((obj->f0B != 0) && (obj->pos.y < 0)) {
        /* Caching obj->vel_x: formlint 17 differing lines. */
        obj->vel_x = obj->vel_x + obj->accel_x;
        /* Caching obj->vel_y: formlint 16 differing lines. */
        obj->vel_y = obj->vel_y + obj->accel_y;
        /* Caching obj->vel_z: formlint 21 differing lines. */
        obj->vel_z = obj->vel_z + obj->f50;
        obj->f1C = obj->f1C + (s32)((u32)obj->vel_x << 8);
        obj->f20 = obj->f20 + (s32)((u32)obj->vel_y << 8);
        obj->f24 = obj->f24 + (s32)((u32)obj->vel_z << 8);
        Math_round_fixed_to_s16(((StgMotionArr *)obj)->fix.values, ((StgMotionArr *)obj)->pos.values);
        ((St11SpriteRec *)obj)->draw.x = obj->pos.x;
        ((St11SpriteRec *)obj)->draw.y = obj->pos.y;
        ((St11SpriteRec *)obj)->draw.z = obj->pos.z;
    } else {
        obj->f00 = 0;
        Pool_defer_class60_free((u8 *)obj);
    }
    if (((St11SpriteRec *)obj)->hit & 0x02000000) {
        STG_SET_HALF_PAIR(obj->fBC, obj->fBE, 0, 0);
        obj->f08 = obj->f08 + 1;
        return;
    }
    Nearobj_append_single((u8 *)&obj->pos, (u16)obj->f98, 0, 0xA000, obj->f01, (u8 *)obj + 0xBC /* PS1-layout */, (s8)obj->f0E | 0x08000000, 0, 0x80);
    STG_SET_HALF_PAIR(obj->fBC, obj->fBE, 0, 0);
    r = Contact_probe_actor((u8 *)obj);
    if (r != 0) {
        obj->f08 = obj->f08 + 1;
    }
    if (!(obj->f0F & 4)) {
        Stage_idx_damage_hit_mask(r, 0x28);
    }
}

void Stg_sprite_drop_set_end_fx_kind7(StgRec *obj, StgFx *fx);
void Stg_sprite_drop_set_end_fx_kind3(StgRec *obj, StgFx *fx);
/* fx = Pool_take_small_effect(); when it is non-null: calls Stg_sprite_drop_set_end_fx_kind7(obj, fx) when f0F mask 1 is set, else Stg_sprite_drop_set_end_fx_kind3(obj, fx). f00 = 0 in every case; then Pool_defer_class60_free(obj).
 * Slot 2 of the sprite drop's state table (by f08) St11_sprite_drop_states. */
void Stg_sprite_drop_end(StgRec *obj) {
    StgFx *fx;

    fx = (StgFx *)Pool_take_small_effect();
    if (fx != NULL) {
        /* f00 = 0 is stored in each arm (a shared store after the if compiles differently) */
        if (obj->f0F & 1) {
            Stg_sprite_drop_set_end_fx_kind7(obj, fx);
            obj->f00 = 0;
        } else {
            Stg_sprite_drop_set_end_fx_kind3(obj, fx);
            obj->f00 = 0;
        }
    } else {
        obj->f00 = 0;
    }
    Pool_defer_class60_free((u8 *)obj);
}

/* fx->kind = 7, f2 = 0x80, f3 = 0x42, f38 = obj->pos. */
void Stg_sprite_drop_set_end_fx_kind7(StgRec *obj, StgFx *fx) {
    fx->flag = 7;
    fx->kind = 0x80;
    fx->f3 = 0x42;
    fx->pos = obj->pos;
}

/* fx->kind = 3, f2 = 0x83, f3 = 0, f1C = obj->pos.x, f1E = -1, f20 = obj->pos.z. */
void Stg_sprite_drop_set_end_fx_kind3(StgRec *obj, StgFx *fx) {
    fx->flag = 3;
    fx->kind = 0x83;
    fx->f3 = 0;
    fx->f1C = obj->pos.x;
    fx->f1E = -1;
    fx->f20 = obj->pos.z;
}

void Hit_queue_target(u8 *rec);
extern u32 St11_aimed_shot_handlers[];

/* Per-frame step of a stage record: runs its state handler by f08, then Hit_queue_target queues it (flag byte mask 3) and clears +0x7C.
 * Calls St11_aimed_shot_handlers[f08](rec), then Hit_queue_target(rec). */
void Stg_dispatch_and_queue_contact(ObjHdr *obj) {
    StgRec *r = (StgRec *)obj;

    PS1_FN(StgFn, St11_aimed_shot_handlers[r->f08])(r);
    Hit_queue_target((u8 *)r);
}

void Stg_shot_fx_spawn(StgRec *rec, s32 mode);
void Stg_near_obj_register(StgRec *obj);
extern s8 D_800B56B7;
extern s8 D_800B56B8;
extern u8 St11_aimed_shot_collision_bounds[];

/* Sets fC4 and +0xC8 to 0, ORs 6 into f00 and 0x20 into f06 and stores St11_aimed_shot_collision_bounds in f78. The rotation vx is f66 when bit 6 of f03 is set, else
 * Camera_get_shot_pitch() after Nearobj_mask_clear(f0D); vy is f64 & 0xFFF. Random jitter is added to vx and vy: (rand() & 7) - 4 doubled when bit 6 of
 * f03 is set, otherwise by D_800B56B8 (0: rand() & 3 less 2, 1: rand() & 7 less 4, else rand() & 0xF less 8, each doubled). RotMatrixYXZ and
 * ScaleMatrix(0x1000) build the matrix at +0x8C, and ApplyMatrix turns (0, 0, -0x1000) into f44/f46/f48 (times 15 / 2, or times 25 / 4 when bit 6
 * is set or D_800B56B7 < 3). When bit 6 is set, f1C/f20/f24 also advance by those words times 0x1C0. The position words >> 16 go to pos, fAC..fB0;
 * fix2/pos2 copy fix/pos; fB4 = 0x02808080. It then calls Table_lookup_entry_stage, sets f0B from Weapon_get_slot_range, adds 1 to f08, calls Stg_shot_fx_spawn,
 * Stg_near_obj_register, and plays sound 0x120 at the position. */
void Stg_shot_init(StgRec *rec) {
    SVECTOR rot;
    VECTOR scale;
    MATRIX *m;
    u32 a;
    u32 b;
    u32 c;

    rec->fC4 = 0;
    STG_SET_HALF_BYTE_BYTE(rec->fC8, rec->fCA, rec->fCB, 0, 0, 0); /* one word store over fC8, fCA and fCB */
    rec->f00 |= 6;
    rec->f06 |= 0x20;
    rec->f78 = (s32)PS1_A(St11_aimed_shot_collision_bounds);
    if (rec->f03 & 0x40) {
        rot.vx = rec->f66;
    } else {
        Nearobj_mask_clear(rec->f0D);
        rot.vx = Camera_get_shot_pitch();
    }
    rot.vy = rec->f64 & 0xFFF;
    rot.vz = 0;
    if (rec->f03 & 0x40) {
        rot.vx += ((rand() & 7) - 4) * 2;
        rot.vy += ((rand() & 7) - 4) * 2;
    } else {
        switch (D_800B56B8) {
        case 0:
            rot.vx += ((rand() & 3) - 2) * 2;
            rot.vy += ((rand() & 3) - 2) * 2;
            break;
        case 1:
            rot.vx += ((rand() & 7) - 4) * 2;
            rot.vy += ((rand() & 7) - 4) * 2;
            break;
        case 2:
        default:
            rot.vx += ((rand() & 0xF) - 8) * 2;
            rot.vy += ((rand() & 0xF) - 8) * 2;
            break;
        }
    }
    m = (MATRIX *)((u8 *)rec + 0x8C); /* PS1-layout */
    RotMatrixYXZ(&rot, m);
    scale.vy = 0x1000;
    scale.vz = 0x1000;
    scale.vx = 0x1000;
    ScaleMatrix(m, &scale);
    rot.vx = 0;
    rot.vy = 0;
    rot.vz = -0x1000;
    ApplyMatrix(m, &rot, &scale);
    if (!(rec->f03 & 0x40) && (D_800B56B7 >= 3)) {
        rec->vel_x = ((u32)scale.vx * 0xF) >> 1; /* each scale word read in both arms: a local changes 14 lines, 1032 -> 1012 B (formlint) */
        rec->vel_y = ((u32)scale.vy * 0xF) >> 1; /* a local: 24 lines, 1004 B */
        rec->vel_z = ((u32)scale.vz * 0xF) >> 1; /* a local: 24 lines, 1008 B */
    } else {
        rec->vel_x = ((u32)scale.vx * 0x19) >> 2;
        rec->vel_y = ((u32)scale.vy * 0x19) >> 2;
        rec->vel_z = ((u32)scale.vz * 0x19) >> 2;
    }
    rec->accel_x = 0;
    rec->accel_y = 0;
    rec->f50 = 0;
    rec->f7C = 0;
    if (rec->f03 & 0x40) {
        rec->f1C = (u32)rec->f1C + rec->vel_x * 0x1C0; /* each position word read twice: a local changes 9 lines (formlint) */
        rec->f20 = (u32)rec->f20 + rec->vel_y * 0x1C0; /* a local: 18 lines */
        rec->f24 = (u32)rec->f24 + rec->vel_z * 0x1C0; /* a local: 14 lines */
    }
    a = (u32)rec->f1C >> 16;
    b = (u32)rec->f20 >> 16;
    c = (u32)rec->f24 >> 16;
    rec->pos.x = a;
    STG_SET_BYTE_PAIR_HALF(rec->anim_id, rec->prev_anim_id, a); /* fAC and fAD as one halfword */
    rec->pos.y = b;
    rec->fAE = b;
    rec->pos.z = c;
    rec->fB0 = c;
    ((StgMove *)rec)->fix2 = ((StgMove *)rec)->fix;
    ((StgMove *)rec)->pos2 = ((StgMove *)rec)->pos;
    rec->fB4 = 0x02808080;
    rec->f02 = 0x82;
    Table_lookup_entry_stage((u8 *)rec, 0);
    rec->f02 = 0x2E;
    rec->f0B = Weapon_get_slot_range((u8 *)Player_work, 2);
    rec->f08 += 1;
    Stg_shot_fx_spawn(rec, 0);
    Stg_near_obj_register(rec);
    Sound_queue_command_at(0x120, &rec->pos);
}

/* Per-frame step of an aimed shot (shl_02's Shl_update_aimed_shot is the same code).
 * If Contact_probe_and_damage(rec, 0) is nonzero or f7C is nonzero, frees the record (Pool_defer_class60_free when
 * f03 has mask 0x40, else Pool_defer_child_effect_free), calls Stg_shot_fx_spawn(rec, 1) and returns. Otherwise it
 * saves f1C to f34, f20 and f24 to the words at +0x38 and +0x3C, f28 to f40 and pos to +0x2C. If
 * f0B (post-decrement, so it drops even from 0) was nonzero, f1C, f20, f24 += (f44, f46, f48) <<
 * 8, and pos x, y, z and the halfwords at +0xAC, fAE, fB0 take the high halfwords of f1C, f20,
 * f24; then Stg_near_obj_register(rec). If f0B was 0 it frees the record as above and returns. */
void Stg_update_aimed_shot(StgRec *r) {
    u32 x;
    u32 y;
    u32 z;

    if ((Contact_probe_and_damage((u8 *)r, 0) != 0) || (r->f7C != 0)) {
        if (r->f03 & 0x40) {
            Pool_defer_class60_free((u8 *)r);
        } else {
            Pool_defer_child_effect_free((u8 *)r);
        }
        Stg_shot_fx_spawn(r, 1);
        return;
    }
    r->f34 = r->f1C;
    STG_SET_HALF_PAIR_WORD(r->f38.x, r->f38.y, r->f20); /* the words at +0x38 and +0x3C */
    STG_SET_HALF_PAIR_WORD(r->f38.z, r->f38.w, r->f24);
    r->f40 = r->f28;
    ((StgMove *)r)->pos2 = r->pos; /* the copy of the position at +0x2C */
    if (r->f0B-- != 0) {
        r->f1C += (u32)(s32)r->vel_x << 8;
        r->f20 += (u32)(s32)r->vel_y << 8;
        r->f24 += (u32)(s32)r->vel_z << 8;
        x = ((StgRecPosHalves *)r)->f1C_hi; /* PS1-layout: the high halfwords of the fixed-point words */
        y = ((StgRecPosHalves *)r)->f20_hi; /* PS1-layout */
        z = ((StgRecPosHalves *)r)->f24_hi; /* PS1-layout */
        r->pos.x = x;
        STG_SET_BYTE_PAIR_HALF(r->anim_id, r->prev_anim_id, x); /* fAC/fAD as one halfword */
        r->pos.y = y;
        r->fAE = y;
        r->pos.z = z;
        r->fB0 = z;
    } else {
        if (r->f03 & 0x40) {
            Pool_defer_class60_free((u8 *)r);
            return;
        }
        Pool_defer_child_effect_free((u8 *)r);
        return;
    }
    Stg_near_obj_register(r);
}

extern s8 D_800B5321;
/* Stg_near_obj_register: registers the stage record (obj) in the near-object table with Nearobj_append_pair. The first position is the record's own (+0x14) doubled
 * minus its copy at +0x2C (a vector on the stack, the second is the position +0x14), both with extent 0x20; the flag is 0xA000 with the constant tag
 * 0x08000005 when bit 6 of the byte +3 is set, otherwise 0x6000 when the signed byte +0xC is not 0 and 0x4000 when it is, and the tag is the player's table
 * value (Weapon_get_slot_hit_value(Player_work, 2), 0x1000 when D_800B5321 is 0) | 0x08000000. The other arguments are 0x200, the record's byte +1, its area +0xC4, 0 and
 * 0x80. Called directly by other functions of the overlay. */
void Stg_near_obj_register(StgRec *obj) {
    s16 rel_pos[4]; /* Nearobj_append_pair copies 8 bytes from its first argument: the fourth halfword is never written (stack residue on the PS1) */
    s32 player_val;

    PS1_RESIDUE(rel_pos[3]);
    player_val = Weapon_get_slot_hit_value(Player_work, 2);
    rel_pos[0] = obj->pos.x * 2 - (u16)((StgMove *)obj)->pos2.x; /* pos2: the copy of the position at +0x2C (lhu) */
    rel_pos[1] = obj->pos.y * 2 - (u16)((StgMove *)obj)->pos2.y;
    rel_pos[2] = obj->pos.z * 2 - (u16)((StgMove *)obj)->pos2.z;
    if (D_800B5321 == 0) {
        player_val = 0x1000;
    }
    if (obj->f03 & 0x40) {
        Nearobj_append_pair((u8 *)rel_pos, 0x20, (u8 *)obj + 0x14 /* PS1-layout */, 0x20, 0x200, 0xA000, obj->f01, (u8 *)obj + 0xC4 /* PS1-layout */, 0x08000005, 0, 0x80);
    } else if (obj->f0C != 0) {
        Nearobj_append_pair((u8 *)rel_pos, 0x20, (u8 *)obj + 0x14 /* PS1-layout */, 0x20, 0x200, 0x6000, obj->f01, (u8 *)obj + 0xC4 /* PS1-layout */, player_val | 0x08000000, 0, 0x80);
    } else {
        Nearobj_append_pair((u8 *)rel_pos, 0x20, (u8 *)obj + 0x14 /* PS1-layout */, 0x20, 0x200, 0x4000, obj->f01, (u8 *)obj + 0xC4 /* PS1-layout */, player_val | 0x08000000, 0, 0x80);
    }
}

/* Spawns the effect record kind 1 / 0x85 for a shot (called by the shot's set-up st05's Stg_shot_init with mode 0 and by its step with 1): the position (+0x14) goes to +0x1C of the new record and the
 * velocity (+0x44, +0x46, +0x48) to +0x30. The shot kinds 0x40..0x42 (byte +3) give the new record's byte +3 as mode + 0x10, the others mode; its word +0x40 is the shot's
 * yaw (+0x64) turned a quarter turn (+0x400 for 0x40 and the others, -0x400 for 0x41; & 0xFFF), or 0xFFFF for the kind 0x42.
 * The same function as st05's Stg_shot_fx_spawn (identical asm: tools/families.py). */
void Stg_shot_fx_spawn(StgRec *rec, s32 mode) {
    u32 kind; /* the kind byte f03, read once */
    StgFx *fx;

    fx = (StgFx *)Pool_take_small_effect();
    if (fx != NULL) {
        fx->flag = 1;
        fx->kind = 0x85;
        fx->f1C = *(u16 *)&rec->pos.x;
        fx->f1E = *(u16 *)&rec->pos.y;
        fx->f20 = *(u16 *)&rec->pos.z;
        *(u16 *)((u8 *)fx + 0x30) = rec->vel_x; /* PS1-layout: halfwords at +0x30, +0x32, +0x34 */
        *(u16 *)((u8 *)fx + 0x32) = rec->vel_y; /* PS1-layout */
        *(u16 *)((u8 *)fx + 0x34) = rec->vel_z; /* PS1-layout */
        /* matching form: the yaw and the byte +3 are stored in every arm of the chain. Tried and not matching: the default stores first and the kinds 0x41/0x42 overwriting
         * the yaw, then one `f03 >= 0x40 && f03 <= 0x42` test for the +0x10 (248 B against 256); a switch on f03 (280 B). */
        kind = rec->f03;
        if (kind == 0x40) {
            /* `rec->f64` is read 3 times: cached in a local it gives 36 differing lines (256 -> 264 B) (formlint) */
            fx->f40 = (rec->f64 + 0x400) & 0xFFF;
            fx->f3 = mode + 0x10;
        } else if (kind == 0x41) {
            fx->f40 = (rec->f64 - 0x400) & 0xFFF;
            fx->f3 = mode + 0x10;
        } else if (kind == 0x42) {
            fx->f40 = 0xFFFF;
            fx->f3 = mode + 0x10;
        } else {
            fx->f40 = (rec->f64 + 0x400) & 0xFFF;
            fx->f3 = mode;
        }
    }
}

extern u32 St11_sprite_fx_handlers[];

/* Runs the state handler of a stage record: calls the function that the table St11_sprite_fx_handlers holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void St11_dispatch_sprite_fx(ObjHdr *hdr) {
    StgRec *obj = (StgRec *)hdr;
    PS1_FN(StgFn, St11_sprite_fx_handlers[obj->f08])(obj);
}

INCLUDE_RODATA("asm/us/ovl/st11/nonmatchings/npcs_and_shooters", St11_sprite_fx_kind3_f24_values);

INCLUDE_RODATA("asm/us/ovl/st11/nonmatchings/npcs_and_shooters", St11_sprite_fx_kind3_f0c_values);
