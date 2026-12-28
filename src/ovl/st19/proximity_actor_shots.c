#include "common.h"
#include "nearobj.h"
#include "ps1ptr.h"
#include "memmap.h"
#include "psyq/libgte.h"
#include "stgturn.h"
#include "stgmove.h"
#include "ovl/stgrec.h"
#include "ovl/stgring.h"
#include "objhdr.h"
#include "stgqueue.h"
#include "scene.h"
#include "psyq/libc.h"
#include "playerpos.h"
#include "actoranim.h"
#include "plwork.h"
#include "actorhelpers.h"
#include "psyq/libgpu.h"
#include "movecheck.h"
#include "stgreq_ids.h"
extern u16 Game_stage;
void Actor_pose_build_yaw(u8 *rec);
void Actor_anim_unpack_pose(u8 *actor);
void Actor_anim_select_yaw_pose(u8 *rec, s32 anim_id, s32 entry_idx);
void Actor_anim_tick_b(void *rec);
void Stg_script_cursors_advance(void);
extern s32 D_800C4C58;
void Scene_clear_spawned_actor_tracking(void);
extern s32 D_800989FC;
extern s8 D_800C1B62[];
extern s32 St19_scene_lock_slot_ids;
extern StgEnt8 St19_area_lock_flag_rows[];
void Stg_dispatch_fading_particle_state(StgRec *);
void Stg_particle_emitter_step(StgRec *);
void Stg_particle_fade_step(StgRec *);
s16 Stg_near_move_speed(StgRec *, s32);
void Moji_work_stop_all(void);
s32 Moji_start_stage_message(s32, s32);
extern s8 Game_work;
void Stg_fx_spawn_kind5_at_pos(void *self);
void Pool_release_small_effect(u8 *rec);
void Pool_defer_class60_free(u8 *rec);
void Pool_defer_class20_free(u8 *rec);
extern s8 D_800B5320[];
extern u8 St19_pool_20_handler_rows[];
extern u8 St19_pool_40_handler_rows[];
extern u8 St19_pool_60_handlers[];
extern u8 St19_effect_kind_handlers[];
extern u8 St19_pool_C0_handlers[];
extern u8 St19_pool_E0_handlers[];
void Stg_install_object_tables(void);
void Stg_entry_finish_tracking_and_flags(void);
extern s8 D_800C1B61[];
extern u32 St19_area_handler_rows[];
extern u8 D_800989F8[];
void Stg_area_row_handler_run(void);
void Fade_start_task(u32 a);
void Sound_request_mix_fade(u8 a);
s32 Sce_flag_test(u32 a);
extern s16 Fade_timer;
extern u8 D_800B526D;
void St19_step_flag_52_transition_42(StgRec *scene);
void St19_step_flag_34_transition_41(StgRec *r);
void St19_step_area_02_idle(StgRec *unused);
void Scene_spawn_list(void *);
extern u8 St19_spawn_list_6BC0_2[];
void St19_spawn_list_set_FF_6BC0_2(StgRec *obj);
extern u8 St19_spawn_list_6BC0_3[];
void St19_spawn_list_set_FF_6BC0_3(StgRec *obj);
extern u8 St19_spawn_list_6BD0_2[];
void St19_spawn_list_set_FF_6BD0_2(StgRec *obj);
extern u8 St19_spawn_list_6BD0_3[];
void St19_spawn_list_set_FF_6BD0_3(StgRec *obj);
extern u8 St19_spawn_list_flag_52_clear[];
void St19_spawn_list_set_FF_6BE0_2(StgRec *obj);
void Scene_release_spawned_actor(s32 slot_index);
extern u8 St19_actor_release_spawn_list[];
void St19_spawn_scene_actors_release_0A_0B(StgRec *r);
void Sce_flag_set(u32 n);
void St19_set_flag_34_transition_41(StgRec *r);
extern u8 St19_spawn_list_flag_52_set[];
void St19_spawn_scene_actors_by_flag_52(StgRec *r);
void St19_release_scene_actors_by_flag_52(StgRec *scene);
extern u8 St19_spawn_list_6C00_2[];
void St19_spawn_list_set_FF_6C00_2(StgRec *obj);
extern u8 St19_spawn_list_6C00_3[];
void St19_spawn_list_set_FF_6C00_3(StgRec *obj);
extern u32 St19_near_actor_handlers[];
void Stg_near_actor_run(ObjHdr *hdr);
void Stg_near_actor_release(StgRec *rec);
extern u32 St19_idle_state_handlers[];
void Stg_idle_run(StgRec *obj);
extern u8 St19_idle_wait_delays[][16];
s32 Stg_near_stand_anim(s32);
void Stg_idle_wait_start(StgRec *r);
s32 Stg_near_action_anim(s32);
void Stg_idle_wait(StgRec *r);
void Stg_idle_action_end(StgRec *r);
void Stg_idle_anim_wait(StgRec *r);
extern u32 St19_near_mode1_state_handlers[];
void Stg_near_mode1_run(StgRec *obj);
void Stg_near_mode1_begin(StgRec *r);
extern u8 St19_near_mode1_countdowns[][16];
extern u8 St19_near_mode1_actions[];
s32 Stg_near_walk_anim(u8);
extern u8 St19_near_mode1_turn_countdowns[];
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
extern u32 St19_near_mode2_state_handlers[];
void Stg_near_mode2_run(StgRec *obj);
void Stg_near_mode2_begin(StgRec *r);
extern u8 D_801178DC[][16];
extern u8 D_801178CC[];
void Stg_near_mode2_pick(StgRec *rec);
void Stg_near_mode2_wait(StgRec *hdr);
void Stg_near_mode2_turn_around(StgRec *r);
void Stg_near_mode2_blocked_wait(StgRec *r);
extern u32 St19_wander_state_handlers[];
void Stg_wander_run(StgRec *obj);
void Stg_wander_init(StgRec *r);
void Stg_wander_wait(StgRec *hdr);
void Stg_wander_circle(StgRec *r);
void Stg_wander_turn(StgRec *r);
void Stg_wander_turn_away(StgRec *r);
extern u32 St19_near_mode4_step_handlers[];
void Stg_near_mode4_run(StgRec *obj);
void Player_post_request(s32, s32, s32, s32);
void Stg_near_mode4_face_begin(StgRec *obj);
extern u32 D_80098A58;
extern s8 D_800987B0[];
void Stg_near_mode4_face_track(StgRec *obj);
void Stg_near_mode4_face_anim_wait(StgRec *r);
u8 Stg_near_face_skip_turn_back(StgRec *);
void Stg_near_mode4_face_end(StgRec *obj);
extern u32 St19_near_mode5_step_handlers[];
void Stg_near_mode5_run(StgRec *obj);
void Stg_near_mode5_face_begin(StgRec *obj);
void Stg_near_mode5_face_track(StgRec *obj);
void Stg_near_mode5_face_end(StgRec *obj);
extern u32 St19_near_mode6_step_handlers[];
void Stg_near_mode6_run(StgRec *obj);
void Stg_near_mode6_begin(StgRec *rec);
void Stg_near_mode6_behind_wait(StgRec *r);
void Stg_near_mode6_behind_end(StgRec *r);
extern u32 St19_near_mode7_step_handlers[];
void Stg_near_mode7_run(StgRec *obj);
u32 Camera_is_blending(void);
void Stg_near_mode7_request_post(StgRec *r);
s32 Camera_move_end_scene_restore(void);
void Stg_near_mode7_face_track(StgRec *r);
void Stg_near_mode7_play_wait(StgRec *r);
extern u8 D_800B51B9;
extern u8 D_800B51BA;
void Stg_near_mode7_face_end(StgRec *r);
extern u32 St19_near_mode8_step_handlers[];
void Stg_near_mode8_run(StgRec *obj);
void Stg_near_mode8_face_begin(StgRec *r);
void Stg_near_mode8_face_track(StgRec *r);
void Stg_near_mode8_face_end(StgRec *r);
extern u32 D_800B5334;
void Stg_near_selected_mode_set(StgRec *r);
extern u8 St19_near_walk_speeds[];
void St19_defer_record_3C0_free_4104(u8 *rec);
void St19_unwind_two_angles_then_mode_2(u8 *p);
typedef struct {
    u8 pad0[0x16];
    s16 pos_y;
    u8 pad18[0x32C];
    u16 volley_timer;
    u8 pad346[0x5];
    u8 volley_step;
    u8 pad34C[0x1];
    u8 flags;
    u8 pad34E[0x1];
    u8 volleys;
} St19Rec344;
PS1_LAYOUT(St19Rec344, 0x350);
void St19_countdown_then_wait_player_not_below(St19Rec344 *r);
void St19_start_clip_01_with_sound_1B4(StgRec *actor);
void St19_reset_speed_y_on_fA6_mask_01(StgRec *r);
void Camera_set_shake_from_distance(s32 power, u32 near, u32 far, s16 *pos);
s32 Contact_move_actor(u8 *);
void St19_step_actor_fall_and_impact(StgRec *actor);
void St19_step_paired_part_actor_state_04_idle(StgRec *);
typedef struct { s16 a, b, c, d; } P8; /* two words copied as one unit (lwl/lwr pairs in the asm), halfword aligned */
PS1_LAYOUT(P8, 8);
extern u32 St19_kind_40_scene_actor_phases[];
void Stg_actor_phase_update(ObjHdr *h);
void Actor_pose_build_yxz(u8 *);
void St19_pose_kind_40_actor_at_y_minus_82(StgRec *r);
void St19_place_kind_40_actor_and_clear_f0D_at_count_2D(StgRec *r);
void St19_defer_record_3C0_free_5E10(u8 *rec);
s32 Math_distance_3s16_rec(u8 *, u8 *);
extern u8 St19_waypoint_x[];
extern u8 St19_waypoint_z[];
void St19_walk_and_snap_to_waypoint(StgRec *r);
void Actor_anim_select_no_yaw_pose(u8 *, s32, s32);
void St19_start_clip_05_or_04_on_fA6_bits(StgRec *r);
void St19_wrap_state_6_to_1_when_fA7_minus_1(StgRec *r);
void St19_back_to_choose_direction_when_fA7_minus_1(StgRec *r);
s32 Sound_queue_command_at(s32, StgPos *);
void St19_start_clip_06_with_sound_1B4(StgRec *r);
void St19_eight_point_state_01_wait_fA6_bit_0(StgRec *r);
void Hud_row_remove_object(void *);
void St19_step_move_reverse_heading(StgRec *r);
void St19_step_eight_point_actor_state_04_idle(StgRec *unused);
extern u32 St19_kind_41_scene_actor_phases[];
void Stg_actor_phase_update_b(ObjHdr *h);
void St19_pose_kind_41_actor_at_y_minus_50(StgRec *r);
void St19_pose_kind_41_actor_at_y_0(StgRec *r);
void St19_place_actor_clear_f0D_on_scene_word_2D(StgRec *r);
extern u32 St19_proximity_actor_states[];
void St19_dispatch_proximity_actor(ObjHdr *h);
void St19_update_proximity_actor(StgRec *actor);
s32 St19_pos_in_xz_box(StgPos, StgPos, s32, s32);
extern u32 St19_actor_sound_script[];

/* The script state at the record's tail from +0x348 (PS1-layout, the bytes after StgSub): the table pointer at +0xC, the script cursor (a PS1 address) at +0x10,
 * a flag byte at +0x14, the timer at +0x16, the target halfwords at +0x1C..+0x20, a table entry address at +0x2C and its enable halfword at +0x30, a word at +0x34. */
typedef struct {
    u16 home_x;
    u8 pad02[2];
    u16 home_z;
    u8 pad06[6];
    u32 table;      /* 0x0C, address of a table of script addresses */
    u32 cur;        /* 0x10, script cursor (PS1 address) */
    u8 flags;       /* 0x14 */
    u8 hasFx;       /* 0x15 (StgTail107DD4 hasFx; Stg_select_proximity_actor_cues) */
    s16 timer;      /* 0x16 */
    u8 pad18[4];
    s16 tx;         /* 0x1C */
    s16 ty;         /* 0x1E */
    s16 tz;         /* 0x20 */
    u8 pad22[0xA];
    u32 ent;        /* 0x2C */
    s16 on;         /* 0x30 */
    u8 pad32[2];
    u32 word34;     /* 0x34 */
} StgScr348;
PS1_LAYOUT(StgScr348, 0x38);

/* The tail group at +0x348 as St19_update_proximity_actor sees it (PS1-layout: the bytes after StgSub): the flag bytes at +0x14 and +0x15, the status word at +0x18, a
 * word at +0x34, the eight-byte vector copied from +0x180 at +0x38 and the word cleared at +0x40. */
typedef struct {
    u8 pad0[0x14];
    u8 flags;       /* 0x14 */
    u8 hasFx;       /* 0x15 */
    u8 pad16[2];
    u32 status;     /* 0x18 */
    u8 pad1C[2];
    s16 target_z;   /* 0x1E */
    u8 pad20[0x14];
    u32 word34;     /* 0x34 */
    SVECTOR vec38;  /* 0x38 */
    u32 word40[2];  /* 0x40, 0x44: Nearobj_append_single reads and writes both words through the address of the first */
} StgTail107DD4;
PS1_LAYOUT(StgTail107DD4, 0x48);

/* The proximity actor's record (the kind St19_dispatch_proximity_actor runs) with its tail from +0x348 (the bytes before 0x348
 * are the common StgRec fields). The tail is one area that three views describe, so it is a union of them, each at the same offsets:
 * home (+0x348), the StgPos of the home box: St19_chase_offset_player_position and Stg_select_proximity_actor_cues hand it to
 *   St19_pos_in_xz_box (StgScr348's f00 and f04 are its x and z: St19_read_actor_script_commands' opcode 3 targets);
 * scr, the script state: St19_read_actor_script_commands; table (+0x354) and cur (+0x358) are also set by St19_chase_offset_player_position
 *   and Stg_select_proximity_actor_cues, flags (+0x35C) tested and set by Stg_select_proximity_actor_cues, ent (+0x374) stepped by
 *   St19_step_sound_script, whose frame counter is on (+0x378, StgRec f378);
 * tail, the update view: St19_update_proximity_actor, St19_steer_actor_toward_waypoint and St19_step_actor_ground_countdown (status, +0x360);
 *   hasFx (+0x35D, StgScr348 hasFx too) also counted down by St19_step_actor_retreat_jump and tested by Stg_select_proximity_actor_cues;
 *   word40[0] (+0x388), the
 *   hit word Nearobj_append_single fills, tested by Stg_select_proximity_actor_cues. */
typedef struct {
    u8 pad00[0x348];        /* the common StgRec fields */
    union {
        StgPos home;        /* 0x348 */
        StgScr348 scr;      /* 0x348 */
        StgTail107DD4 tail; /* 0x348 */
    } t;
} St19ProxRec;
PS1_LAYOUT(St19ProxRec, 0x390);

/* Fetch the next script byte: read the cursor, step it, read the byte. Inlined, so every fetch has its own pointer register (one shared pointer
 * variable takes a0 instead of the v0/v1 of the original). */
static inline u32 Scr_next(StgScr348 *sc) {
    u8 *q = PS1_P(u8, sc->cur);
    sc->cur = PS1_A(q + 1); /* PS1-layout: script byte stream */
    return *q;
}
#define SCR_NEXT(sc) Scr_next(sc)

/* Script interpreter over the group at +0x348. Each pass takes the opcode byte at the cursor and steps the cursor; an opcode with mask 0x80 clear
 * is also stored in f09. A switch then reads that opcode's operand bytes into fAC, f44, the timer, the target and entry words, plays sounds
 * 0x1AD and 0x1AE at the position (opcode 5), jumps by a signed byte (0x90) or through the table by rand() & 3 (0x91), sets or clears the
 * status word and flags mask 2 (0x92 to 0x94) or turns f56 by 0x800 (0x95). Opcode 3 skips 5 bytes and calls itself again when the player is
 * inside St19_pos_in_xz_box's 0x64 box of the record. The loop ends when the next byte has mask 0x40: the cursor steps over it, f08 goes up by 1
 * and St19_update_proximity_actor is called. */
/* Read actor script commands for movement, sound and control flow.
 * Advance to the timed handler when the cursor reaches the end-of-block flag. */
void St19_read_actor_script_commands(StgRec *actor) {
    StgScr348 *script = &((St19ProxRec *)actor)->t.scr;
    PL_WORK *player = (PL_WORK *)Player_work;
    u8 *operand;
    u32 opcode;
    u32 v;

    for (;;) {
        {
            u8 *opcode_byte = PS1_P(u8, script->cur);
            script->cur = PS1_A(opcode_byte + 1); /* PS1-layout: script byte stream */
            opcode = *opcode_byte; /* not Scr_next: a u8 result is masked again and a u32 one is copied */
        }
        if (!(opcode & 0x80)) {
            actor->f09 = opcode;
        }
        switch (opcode) {
        case 1:
            actor->anim_id = SCR_NEXT(script);
            script->timer = (u32)SCR_NEXT(script) << 4;
            actor->f09 = 1;
            break;
        case 2: {
            u8 a = *PS1_P(u8, script->cur); /* matching form: a byte; a u32 local changes 169 listing lines and shrinks the function from 1340 to 1336 bytes */
            if (a != 3 || (u8)actor->anim_id == 0) {
                actor->anim_id = a;
            }
            operand = PS1_P(u8, script->cur);
            script->cur = PS1_A(operand + 2); /* PS1-layout: script byte stream */
            script->ent = PS1_A(&St19_actor_sound_script[operand[1]]); /* PS1-layout: script byte stream */
            script->on = 1;
            actor->f09 = 2;
            script->timer = 0;
            break;
        }
        case 3:
            /* The mask keeps the original branch sequence (165 differing lines without it, 1340 -> 1336 B). */
        if (St19_pos_in_xz_box(player->pos, actor->pos, 0x64, 0x64) & 0xFF) {
                script->cur += 5;
                St19_read_actor_script_commands(actor);
                return;
            }
            actor->anim_id = SCR_NEXT(script);
            actor->vel_x = (s32)((u32)SCR_NEXT(script) << 0x18) >> 0x14;
            script->tx = script->home_x + ((s32)((u32)SCR_NEXT(script) << 0x18) >> 0x14);
            script->ty = script->home_z + ((s32)((u32)SCR_NEXT(script) << 0x18) >> 0x14);
            actor->f09 = 3;
            break;
        case 9:
            actor->anim_id = SCR_NEXT(script);
            actor->vel_x = (s32)((u32)SCR_NEXT(script) << 0x18) >> 0x14;
            script->tx = player->pos.x + ((s32)((u32)SCR_NEXT(script) << 0x18) >> 0x14);
            script->ty = player->pos.z + ((s32)((u32)SCR_NEXT(script) << 0x18) >> 0x14);
            actor->f09 = 3;
            break;
        case 4:
            actor->anim_id = SCR_NEXT(script);
            actor->vel_x = (s32)((u32)SCR_NEXT(script) << 0x18) >> 0x14;
            script->timer = (u32)SCR_NEXT(script) << 3;
            actor->f09 = 4;
            break;
        case 5:
            Sound_queue_command_at(0x1AD, &actor->pos);
            Sound_queue_command_at(0x1AE, &actor->pos);
            actor->f09 = 5;
            actor->state = 0;
            break;
        case 6:
            actor->f09 = 6;
            actor->state = 0;
            break;
        case 7:
            actor->anim_id = SCR_NEXT(script);
            v = SCR_NEXT(script); /* read before the f09 store, as the original orders them */
            actor->f09 = 7;
            actor->f64 = v;
            break;
        case 8:
            actor->anim_id = SCR_NEXT(script);
            actor->vel_x = (s32)((u32)SCR_NEXT(script) << 0x18) >> 0x14;
            script->tx = (u32)SCR_NEXT(script) << 3;
            script->ty = rand() & 0x3F;
            script->tz = rand() & 0x3F;
            script->ent = PS1_A(&St19_actor_sound_script[SCR_NEXT(script)]);
            script->on = 1;
            actor->f09 = 8;
            actor->state = 0;
            break;
        case 0x90: {
            u8 *rel = PS1_P(u8, script->cur); /* a block-local pointer: the shared q takes the other register pair */
            script->cur = PS1_A(rel + *(s8 *)rel);
            break;
        }
        case 0x92:
            script->word34 = 0x04800001;
            script->flags |= 2;
            break;
        case 0x93:
            script->word34 = 0x05800001;
            script->flags |= 2;
            break;
        case 0x94:
            script->word34 = 0x04800000;
            script->flags &= 0xFD;
            break;
        case 0x95:
            actor->f56 = (actor->f56 + 0x800) & 0xFFF;
            break;
        case 0x91:
            script->cur = ((u32 *)PS1_P(u8, script->table))[rand() & 3];
            break;
        default:
            break;
        }
        operand = PS1_P(u8, script->cur);
        if (*operand & 0x40) {
            script->cur = PS1_A(operand + 1); /* PS1-layout: script byte stream */
            actor->f08++;
            St19_update_proximity_actor(actor);
            return;
        }
    }
}

extern u32 St19_proximity_actor_phases[];
extern u8 D_8011F494;
void Hit_queue_test(u8 *rec, s32 kind, s32 arg, u32 val);
void Shadow_queue_actor(u8 *actor, s32 flags8, s32 div64, s32 top2);
u8 St19_restore_blocked_actor_axes(StgRec *);
void Stg_select_proximity_actor_cues(StgRec *r);

/* Per-frame update of a stage record, run only while it is within 0x1F40 of the player: snapshot its position, run the state handler picked by
 * f09, advance the animation (restart it when the wanted clip fAC changed), then update the effect and store the status word at +0x360 (Contact_move_actor's result, OR'd with St19_restore_blocked_actor_axes's when D_8011F494 is set). */
void St19_update_proximity_actor(StgRec *actor) {
    PL_WORK *pl = (PL_WORK *)Player_work;
    StgTail107DD4 *tail = &((St19ProxRec *)actor)->t.tail;

    /* the asm tests only the low byte of the result (andi 0xFF) */
    if (St19_pos_in_xz_box(pl->pos, actor->pos, 0x1F40, 0x1F40) & 0xFF) {
        ((StgMove *)actor)->pos2 = ((StgMove *)actor)->pos;
        ((StgMove *)actor)->fix2 = ((StgMove *)actor)->fix;
        ((StgMove *)actor)->rot2 = ((StgMove *)actor)->rot;
        actor->f15E = 0x4210;
        PS1_FN(StgFn, St19_proximity_actor_phases[actor->f09])(actor);
        Stg_select_proximity_actor_cues(actor);
        if (actor->prev_anim_id != (u8)actor->anim_id) {
            Actor_anim_select_yaw_pose((u8 *)actor, (u8)actor->anim_id, 0);
        } else {
            Actor_anim_tick_b(actor);
        }
        actor->prev_anim_id = actor->anim_id;
        tail->vec38 = actor->f180[0];
        if (tail->hasFx) {
            Nearobj_append_single((u8 *)&tail->vec38, 0x3C, 0, 0x8000, actor->f01, (u8 *)tail->word40, tail->word34, 0, 0);
        }
        if (!(tail->flags & 2)) {
            Hit_queue_test((u8 *)actor, 3, -1, 0);
        }
        tail->word40[0] = 0;
        tail->status = Contact_move_actor((u8 *)actor);
        if (D_8011F494 != 0) {
            tail->status |= St19_restore_blocked_actor_axes(actor);
        }
        if (actor->f00 & 2) {
            Shadow_queue_actor((u8 *)actor, 0x30, 0x200, 0);
        }
    }
}

/* Releases the proximity actor in state 3. The pool marks the slot
 * for deferred release and Pool_flush_pending_frees reclaims it later. */
void St19_release_proximity_actor(StgRec *rec) {
    Pool_defer_class20_free((u8 *)rec);
}

/* Sets f08 to 1. */
/* Sets the mode byte f08 to 1. */
void Stg_set_mode_1(StgRec *rec) {
    rec->f08 = 1;
}

/* Counts f35E down by 1 (16-bit); when it reaches 0 sets f08 to 1. */
void St19_count_down_f35E_then_step_1(StgRec *r) {
    u16 count;

    count = r->f35E - 1;
    r->f35E = count;
    if (!(count & 0xFFFF)) {
        r->f08 = 1;
    }
}

void St19_step_sound_script(StgRec *r);

/* Adds 1 to f35E; when its old value was not 0, steps the sound script (St19_step_sound_script) and sets f08 to 1 if fA7 is negative. */
void St19_step_sound_script_after_first_tick(StgRec *r) {
    u16 old; /* a u32/s32 local differs in 1 line */

    old = r->f35E;
    r->f35E = old + 1;
    if (old != 0) {
        St19_step_sound_script(r);
        if (r->fA7 < 0) {
            r->f08 = 1;
        }
    }
}

/* Steers toward the waypoint and follows ground height. Advances when
 * it reaches the waypoint, nears the player or receives a movement status. */
void St19_steer_actor_toward_waypoint(StgRec *actor) {
    SVECTOR target;
    StgTail107DD4 *tail = &((St19ProxRec *)actor)->t.tail;
    PL_WORK *player = (PL_WORK *)Player_work;
    s16 turn_rate = 0x20; /* matching form: widening to s32 changes 2 listing lines (the narrowing of the limit argument) */
    s32 dx;
    s32 dz;
    s16 position_axis; /* matching form: the halfword position copies; widening position_axis changes 8 listing lines */
    s16 target_axis; /* matching form: the halfword target copies; widening target_axis changes 14 listing lines */

    if ((u8)actor->anim_id == 2) { /* the original loads fAC unsigned (lbu) */
        turn_rate = 0xC8;
    }
    target.vx = actor->f364;
    target.vz = actor->f366;
    actor->f56 = (actor->f56 + Bearing_step_yaw((SVECTOR *)&actor->pos, &target, actor->f56, turn_rate)) & 0xFFF;
    actor->pos.y = Record_height_probe((u8 *)actor);
    actor->f1C = (u32)(s32)actor->pos.x << 0x10;
    actor->f20 = (u32)(s32)actor->pos.y << 0x10;
    actor->f24 = (u32)(s32)actor->pos.z << 0x10;
    Actor_move_by_heading((u8 *)actor, actor->vel_x, 0, 0);
    position_axis = actor->pos.x;
    target_axis = actor->f364;
    dx = position_axis - target_axis;
    if ((dx >= 0) ? (dx < 0x29) : ((target_axis - position_axis) < 0x29)) {
        position_axis = actor->pos.z;
        target_axis = tail->target_z;
        dz = position_axis - target_axis;
        if ((dz >= 0) ? (dz < 0x29) : ((target_axis - position_axis) < 0x29)) {
            actor->f08 = 1;
        }
    }
    /* matching form: the test consumes the low byte of the result (& 0xFF); without the mask the function shrinks 432 to 428 B */
    if (tail->status != 0 || (St19_pos_in_xz_box(player->pos, actor->pos, 0x64, 0x64) & 0xFF)) {
        actor->f08 = 1;
    }
}

/* Follows the ground while counting down. Advances on expiry,
 * movement status or player proximity. */
void St19_step_actor_ground_countdown(StgRec *actor) {
    PL_WORK *player = (PL_WORK *)Player_work;
    u16 countdown; /* matching form: widening changes eight instructions and shrinks the function by four bytes */

    actor->pos.y = Record_height_probe((u8 *)actor);
    actor->f1C = (u32)(s32)actor->pos.x << 0x10;
    actor->f20 = (u32)(s32)actor->pos.y << 0x10;
    actor->f24 = (u32)(s32)actor->pos.z << 0x10;
    Actor_move_by_heading((u8 *)actor, actor->vel_x, 0, 0);
    countdown = actor->f35E - 1;
    actor->f35E = countdown;
    if (countdown == 0) {
        actor->f08 = 1;
    }
    /* matching form: the test consumes the low byte of the result (& 0xFF); without the mask the function shrinks 260 to 256 B */
    if (((St19ProxRec *)actor)->t.tail.status != 0 || (St19_pos_in_xz_box(player->pos, actor->pos, 0x64, 0x64) & 0xFF)) {
        actor->f08 = 1;
    }
}

/* Faces the player, jumps backward and lands at ground height.
 * Keeps retreating along the ground until the animation ends. */
void St19_step_actor_retreat_jump(StgRec *actor) {
    PL_WORK *player = (PL_WORK *)Player_work;
    s32 turn;

    switch (actor->state) {
    case 0:
        turn = Bearing_step_yaw((SVECTOR *)&actor->pos, (SVECTOR *)&player->pos, actor->f56, 0x800);
        actor->vel_y = -0x21C;
        actor->vel_z = 0x5A;
        actor->anim_id = 5;
        actor->f56 = actor->f56 + turn;
        if (((St19ProxRec *)actor)->t.tail.hasFx != 0) {
            ((St19ProxRec *)actor)->t.tail.hasFx -= 1;
        }
        actor->state++;
        return;
    case 1:
        actor->state++;
        actor->pos.y = actor->pos.y - 1;
        actor->f1C = (u32)(s32)actor->pos.x << 0x10;
        actor->f24 = (u32)(s32)actor->pos.z << 0x10;
        actor->f20 = (u32)(s32)actor->pos.y << 0x10;
        return;
    case 2:
        /* Keep the signed halfword comparison with the floor height (81 diff lines without cast). */
        if (actor->pos.y >= (s16)Record_height_probe((u8 *)actor)) {
            actor->anim_id = 6;
            actor->vel_z = 0;
            actor->vel_y = 0;
            actor->pos.y = Record_height_probe((u8 *)actor);
            actor->f35E = 0x14;
            actor->f1C = (u32)(s32)actor->pos.x << 0x10;
            actor->f20 = (u32)(s32)actor->pos.y << 0x10;
            actor->f24 = (u32)(s32)actor->pos.z << 0x10;
            actor->state++;
        }
        Actor_move_by_heading((u8 *)actor, -0xA0, actor->vel_y, 0);
        if (actor->pos.y >= 0) {
            actor->pos.y = -1;
        }
        actor->f1C = (u32)(s32)actor->pos.x << 0x10;
        actor->f20 = (u32)(s32)actor->pos.y << 0x10;
        actor->f24 = (u32)(s32)actor->pos.z << 0x10;
        actor->vel_y = actor->vel_y + actor->vel_z;
        return;
    case 3:
        actor->pos.y = Record_height_probe((u8 *)actor);
        actor->f1C = (u32)(s32)actor->pos.x << 0x10;
        actor->f20 = (u32)(s32)actor->pos.y << 0x10;
        actor->f24 = (u32)(s32)actor->pos.z << 0x10;
        Actor_move_by_heading((u8 *)actor, -0x20, 0, 0);
        if (actor->fA7 < 0) {
            actor->f08 = 1;
        }
        return;
    }
}

/* Changes animation and speed on the leap's timed cues.
 * Snaps to ground at ticks 0 and 26, then returns to state 1. */
void St19_step_timed_actor_leap(StgRec *actor) {
    switch (actor->state) {
    case 0:
        actor->anim_id = 9;
        actor->vel_x = 0x1E0;
        actor->vel_y = 0;
        actor->pos.y = Record_height_probe((u8 *)actor);
        actor->f1C = (u32)(s32)actor->pos.x << 0x10;
        actor->f20 = (u32)(s32)actor->pos.y << 0x10;
        actor->f24 = (u32)(s32)actor->pos.z << 0x10;
        break;
    case 7:
        actor->anim_id = 0xA;
        actor->vel_x = 0x1E0;
        actor->vel_y = -0x120;
        break;
    case 8:
        actor->vel_y = -0x40;
        break;
    case 12:
        actor->vel_y = -0xC0;
        break;
    case 13:
        actor->vel_y = 0x170;
        break;
    case 15:
        actor->vel_x = 0xB0;
        actor->pos.y = -1;
        actor->vel_y = 0;
        actor->anim_id = 0xB;
        actor->f1C = (u32)(s32)actor->pos.x << 0x10;
        actor->f20 = (u32)(s32)actor->pos.y << 0x10;
        actor->f24 = (u32)(s32)actor->pos.z << 0x10;
        break;
    case 26:
        actor->f08 = 1;
        /* the ground snap repeats case 0's: written out in each arm, the original jumps to the shared tail */
        actor->pos.y = Record_height_probe((u8 *)actor);
        actor->f1C = (u32)(s32)actor->pos.x << 0x10;
        actor->f20 = (u32)(s32)actor->pos.y << 0x10;
        actor->f24 = (u32)(s32)actor->pos.z << 0x10;
        break;
    }
    actor->state++;
    Actor_move_by_heading((u8 *)actor, actor->vel_x, actor->vel_y, 0);
}

/* Turns f56 towards the player position (Bearing_step_yaw, rate f64) and sets f08 to 1 when the turn it returned is 0 in its low 16 bits. */
void St19_turn_to_player_then_state_1(StgRec *r) {
    s32 turn;

    turn = Bearing_step_yaw((SVECTOR *)&r->pos, (SVECTOR *)Player_work_pos, r->f56, r->f64);
    r->f56 = ((u16)r->f56 + turn) & 0xFFF;
    if (((u32)turn << 0x10) == 0) {
        r->f08 = 1;
    }
}

extern u8 St19_proximity_return_script[];
extern u8 St19_proximity_script_rows[];
extern u8 St19_proximity_home_half_widths_x[];
extern u8 St19_proximity_home_half_widths_z[];

/* Chases the player position shifted by f366 (x) and f368 (z): turns f56 (rate 0x20, or 0xC8 when fAC is 2), puts pos.y on the ground, copies
 * pos into f1C/f20/f24, moves by f44 and steps the sound script. Sets f08 to 1 when the squared distance to the target is below f364 squared.
 * Otherwise, when pos is outside the St19_pos_in_xz_box box around the StgPos at +0x348 (half-widths from the St19_proximity_home_half_widths_x and St19_proximity_home_half_widths_z rows at
 * f03 * 0x38), the words at +0x358 and +0x354 are pointed at tables St19_proximity_return_script and St19_proximity_script_rows and f08 is set to 1. */
void St19_chase_offset_player_position(StgRec *r) {
    PL_WORK *pl = (PL_WORK *)Player_work;
    StgPos target = pl->pos;
    s32 turn_rate = 0x20;
    s32 dx;
    s32 dz;
    s32 radius;

    target.x += r->f366;
    target.z += r->f368;
    if (*(u8 *)&r->anim_id == 2) { /* the original loads fAC unsigned (lbu) */
        turn_rate = 0xC8;
    }
    r->f56 = (r->f56 + Bearing_step_yaw((SVECTOR *)&r->pos, (SVECTOR *)&target, r->f56, turn_rate)) & 0xFFF;
    r->pos.y = Record_height_probe((u8 *)r);
    r->f1C = (u32)(s32)r->pos.x << 0x10;
    r->f20 = (u32)(s32)r->pos.y << 0x10;
    r->f24 = (u32)(s32)r->pos.z << 0x10;
    Actor_move_by_heading((u8 *)r, r->vel_x, 0, 0);
    St19_step_sound_script(r);
    dx = r->pos.x - target.x;
    dz = r->pos.z - target.z;
    radius = r->f364;
    if (dx * dx + dz * dz < radius * radius) {
        r->f08 = 1;
        return;
    }
    /* f03 is reread for each use: caching it in a local changes 38 listing lines (540 -> 512 B); the & 0xFF mask is kept: without it 6 lines differ (540 -> 536 B) */
    if (!(St19_pos_in_xz_box(r->pos, ((St19ProxRec *)r)->t.home, *(s16 *)(St19_proximity_home_half_widths_x + r->f03 * 0x38), *(s16 *)(St19_proximity_home_half_widths_z + r->f03 * 0x38)) & 0xFF)) {
        ((St19ProxRec *)r)->t.scr.cur = PS1_A(St19_proximity_return_script);
        r->f08 = 1;
        ((St19ProxRec *)r)->t.scr.table = PS1_A(St19_proximity_script_rows + r->f03 * 0x38);
    }
}

extern u8 St19_proximity_enter_script[];
extern u8 St19_proximity_hit_script[];
extern u8 St19_proximity_enter_branches[];
extern u8 St19_proximity_hit_branches[];
extern u8 St19_proximity_actor_half_widths_x[];
extern u8 St19_proximity_actor_half_widths_z[];

/* With mask 0x08000000 set in the word at +0x388, points the words +0x358 at St19_proximity_hit_script and (when the byte +0x35D is below 2) +0x354 at
 * the St19_proximity_hit_branches row f03 * 0x38, sets f08 to 1 and returns. Otherwise it returns when f09 is 5 or 6. With mask 1 of the byte +0x35C clear, it
 * sets that mask, points +0x358 and +0x354 at St19_proximity_enter_script and the St19_proximity_enter_branches row, and sets f08 to 1 (the last three only when the byte +0x35D
 * is not 0), if the player is inside the St19_pos_in_xz_box box around the StgPos at +0x348 and around pos and (fAC is not 0, or the player's f09 is
 * at least 7 or is 2 or 3). With the mask set, it clears it and repoints +0x354 at the St19_proximity_script_rows row when the player has left the +0x348 box. */
void Stg_select_proximity_actor_cues(StgRec *r) {
    PL_WORK *pl = (PL_WORK *)Player_work;
    StgScr348 *sub = &((St19ProxRec *)r)->t.scr;
    u32 kind;

    if (((St19ProxRec *)r)->t.tail.word40[0] & 0x08000000) {
        ((St19ProxRec *)r)->t.scr.cur = PS1_A(St19_proximity_hit_script);
        if (((St19ProxRec *)r)->t.scr.hasFx < 2) {
            ((St19ProxRec *)r)->t.scr.table = PS1_A(St19_proximity_hit_branches + r->f03 * 0x38);
        }
        r->f08 = 1;
        return;
    }
    kind = r->f09;
    /* two separate returns: `kind != 5 && kind != 6` folds into one (kind - 5) < 2 compare */
    if (kind == 5) {
        return;
    }
    if (kind == 6) {
        return;
    }
    if (!(((St19ProxRec *)r)->t.scr.flags & 1)) {
        /* kept as written (formlint: the `& 0xFF` mask removed gives 24 differing lines, size 832 -> 828 B) */
        if ((St19_pos_in_xz_box(pl->pos, ((St19ProxRec *)r)->t.home, *(s16 *)(St19_proximity_home_half_widths_x + r->f03 * 0x38), *(s16 *)(St19_proximity_home_half_widths_z + r->f03 * 0x38)) & 0xFF)
            && (St19_pos_in_xz_box(pl->pos, r->pos, *(s16 *)(St19_proximity_actor_half_widths_x + r->f03 * 0x38), *(s16 *)(St19_proximity_actor_half_widths_z + r->f03 * 0x38)) & 0xFF) /* kept as written (formlint: mask removed gives 16 differing lines, size 832 -> 828 B) */
            && (((u8)r->anim_id != 0) || (pl->f09 >= 7) || ((u32)(pl->f09 - 2) < 2))) { /* kept as written (formlint: pl->f09 cached in a local gives 40 differing lines, size 832 -> 836 B) */
            sub->flags |= 1;
            if (sub->hasFx != 0) {
                u32 tab = PS1_A(St19_proximity_enter_branches + r->f03 * 0x38); /* computed before the 0x10 store, as the original orders the f03 load */
                sub->cur = PS1_A(St19_proximity_enter_script);
                sub->table = tab;
                r->f08 = 1;
            }
        }
    /* kept as written (formlint: the `& 0xFF` mask removed gives 6 differing lines, size 832 -> 828 B) */
    } else if (!(St19_pos_in_xz_box(pl->pos, ((St19ProxRec *)r)->t.home, *(s16 *)(St19_proximity_home_half_widths_x + r->f03 * 0x38), *(s16 *)(St19_proximity_home_half_widths_z + r->f03 * 0x38)) & 0xFF)) {
        ((St19ProxRec *)r)->t.scr.flags &= 0xFE;
        ((St19ProxRec *)r)->t.scr.table = PS1_A(St19_proximity_script_rows + r->f03 * 0x38);
    }
}

/* Box test on the ground plane: 1 when a lies within half-widths wx and wz of b on x and z (-w <= a - b < w, folded into one unsigned compare per axis), else 0. */
s32 St19_pos_in_xz_box(StgPos a, StgPos b, s32 wx, s32 wz) {
    if ((u16)(wx + (a.x - b.x)) < (s16)wx * 2 && (u16)(wz + (a.z - b.z)) < (s16)wz * 2) {
        return 1;
    }
    return 0;
}

/* Steps a script of u16 pairs (sound id, frames): when the frame counter f378 runs out, starts the sound of the pair at the cursor (word f374/f376; id 0 is silent) at the record's position, loads the pair's frame count and steps the cursor on; a following 0xFFFF pair sends the cursor back by its next halfword times two words. */
void St19_step_sound_script(StgRec *r) {
    u32 *cursor_word = &((St19ProxRec *)r)->t.scr.ent; /* the cursor is the word over f374/f376 */
    u16 *script;
    u16 *cursor;
    u16 *next;
    u32 frames;

    r->f378--;
    if (r->f378 == 0) {
        script = PS1_P(u16, *cursor_word);
        if (script[0] != 0) {
            Sound_queue_command_at(script[0], &r->pos);
            script = PS1_P(u16, *cursor_word);
        }
        frames = script[1];
        cursor = PS1_P(u16, *cursor_word);
        next = cursor + 2;
        *cursor_word = PS1_A(next);
        r->f378 = frames;
        if (cursor[2] == 0xFFFF) {
            *cursor_word = PS1_A(next - cursor[3] * 2);
        }
    }
}

extern StgPos St19_blocked_box_center;

/* Tests the box St19_blocked_box_center (St19_pos_in_xz_box, half-widths 0xAA and 0xFA) against pos.x with pos2.z, and against pos2.x with pos.z. On a hit
 * in the first, pos.x and fix.x are restored from pos2 and fix2 and the result is 1; a hit in the second restores z the same
 * way and ORs 2 into the result. Returns the result (0 when neither hits). */
u8 St19_restore_blocked_actor_axes(StgRec *r) {
    StgPos p;
    s32 hit;

    hit = 0;
    p.x = ((StgMove *)r)->pos.x;
    p.z = ((StgMove *)r)->pos2.z;
    PS1_RESIDUE(p.y); /* the call copies all of p; y and w are stack residue on the PS1 */
    PS1_RESIDUE(p.w);
    /* the mask is needed: St19_pos_in_xz_box is declared s32, the original tests only its low byte (without the mask 7 lines differ) */
    if (St19_pos_in_xz_box(St19_blocked_box_center, p, 0xAA, 0xFA) & 0xFF) {
        hit = 1;
        ((StgMove *)r)->pos.x = ((StgMove *)r)->pos2.x;
        ((StgMove *)r)->fix.x = ((StgMove *)r)->fix2.x;
    }
    p.x = ((StgMove *)r)->pos2.x;
    p.z = ((StgMove *)r)->pos.z;
    /* the mask is needed: without it 1 line differs and the function shrinks from 364 to 360 bytes */
    if (St19_pos_in_xz_box(St19_blocked_box_center, p, 0xAA, 0xFA) & 0xFF) {
        ((StgMove *)r)->pos.z = ((StgMove *)r)->pos2.z;
        ((StgMove *)r)->fix.z = ((StgMove *)r)->fix2.z;
        hit |= 2;
    }
    return hit; /* u8 return, as the caller's prototype: the low byte of hit */
}

extern u32 St19_homing_shot_states[];

/* Dispatches the homing shot by its state byte f08.
 * Table St19_homing_shot_states starts with Stg_homing_shot_init.
 * Each handler receives the same record. */
void Stg_dispatch_homing_shot_state(ObjHdr *h) {
    StgRec *r = (StgRec *)h;
    PS1_FN(StgFn, St19_homing_shot_states[r->f08])(r);
}

extern u8 St19_homing_shot_kinds[];
extern u8 St19_homing_shot_speeds[];
extern u8 St19_homing_shot_accelerations[];
extern u8 St19_homing_shot_collision_bounds[];
extern u8 St19_homing_shot_cue_indices[];
extern u8 St19_homing_shot_homing_frames[];
extern u32 St19_homing_shot_launch_cues[];
void Table_lookup_entry_stage(u8 *, u8 *);
void Stg_homing_shot_add_near_entry(StgRec *r);

/* Sets up a record from per-type tables of 0x2C-byte rows indexed by f03 (St19_homing_shot_kinds and the
 * arrays after it). Clears the words at +0xBC and +0xC8 and fC0 and fC4, ORs 6 into f00 and sets
 * f78 to the address of the St19_homing_shot_collision_bounds row. Rotates (0, 0, -0x1000) by the matrix at +0x8C
 * (ApplyMatrix, VectorNormal) and keeps the result at +0xCC. Two row values (the first is also
 * stored in f6E) scale that vector >> 4 into f44/f46/f48 and f4C/f4E/f50. Then calls
 * Table_lookup_entry_stage, copies pos to +0xAC and to the fixed-point words, copies fix and pos to fix2
 * and pos2, fills the trail slots at +0xD4..+0xEC (each from the one before), sets fB4 to
 * 0x808080, adds 1 to f08, loads f0B from a row byte, calls Stg_homing_shot_add_near_entry and then the handler
 * St19_homing_shot_launch_cues[St19_homing_shot_cue_indices row byte](rec).
 * Slot 0 of the homing projectile's state table (by f08) St19_homing_shot_states. */
/* FAKEMATCH(frame-pad): the unused pad[8] gives the original's 104 B frame (sp+56..87 unused); its frame siblings are in other overlays (refused 2026-11-04, 2026-11-07: same-file sibling only) */
void Stg_homing_shot_init(StgRec *r) {
    SVECTOR sv;
    VECTOR dir;
    VECTOR out;
    s32 tv;
    s32 m; /* the sign-extended copy of tv, a separate s32 local: an s16 local gets another register */
    /* unused frame slot shared with the sibling functions st06:Stg_homing_shot_init, st0b:Stg_homing_shot_init, st10:Stg_homing_shot_init (in other stage overlays): the same 104 B frame, registers saved at sp+88/92/96/100, unused local area sp+36..39 */
    s32 pad[8]; /* unused: the original frame is 0x20 bytes larger */

    STG_SET_HALF_PAIR(r->fBC, r->fBE, 0, 0);
    r->fC0 = 0;
    r->fC4 = 0;
    *(u32 *)((u8 *)r + 0xC8) = 0; /* PS1-layout */
    r->f00 |= 6;
    r->f78 = PS1_A(St19_homing_shot_collision_bounds) + r->f03 * 0x2C;
    sv.vx = 0;
    sv.vy = 0;
    sv.vz = -0x1000;
    ApplyMatrix((MATRIX *)((u8 *)r + 0x8C) /* PS1-layout */, &sv, &out);
    VectorNormal(&out, &dir);
    sv.vx = dir.vx;
    sv.vy = dir.vy;
    sv.vz = dir.vz;
    PS1_RESIDUE(sv.pad); /* on PS1 the full copy includes the unwritten fourth halfword */
    *(SVECTOR *)((u8 *)r + 0xCC) = sv; /* PS1-layout */
    tv = *(u16 *)(St19_homing_shot_speeds + r->f03 * 0x2C);
    r->f6E = tv;
    m = (s16)tv; /* kept as written: cast `(s16)` removed changes 13 lines (936 -> 932 B) */
    r->vel_x = (sv.vx * m) >> 4; /* kept as written: reread `sv.vx` x2 cached in a local changes 21 lines (936 -> 932 B) */
    r->vel_y = (sv.vy * m) >> 4; /* kept as written: reread `sv.vy` x2 cached in a local: 26 differing lines */
    r->vel_z = (sv.vz * m) >> 4; /* kept as written: reread `sv.vz` x2 cached in a local: 29 differing lines */
    m = *(s16 *)(St19_homing_shot_accelerations + r->f03 * 0x2C);
    r->accel_x = (sv.vx * m) >> 4;
    r->accel_y = (sv.vy * m) >> 4;
    r->f50 = (sv.vz * m) >> 4;
    r->f02 = St19_homing_shot_kinds[r->f03 * 0x2C];
    Table_lookup_entry_stage((u8 *)r, PS1_P(u8, PS1_A(St19_homing_shot_collision_bounds) - 0xF + r->f03 * 0x2C));
    *(u16 *)((u8 *)r + 0xAC) = r->pos.x; /* PS1-layout */
    r->fAE = r->pos.y;
    r->fB0 = r->pos.z;
    r->f1C = (u32)(s32)r->pos.x << 0x10; /* store order kept for the match (the halfword copies first) */
    r->f02 = 0;
    r->f20 = (u32)(s32)r->pos.y << 0x10;
    r->f24 = (u32)(s32)r->pos.z << 0x10;
    ((StgMove *)r)->fix2 = ((StgMove *)r)->fix;
    ((StgMove *)r)->pos2 = ((StgMove *)r)->pos;
    /* each slot is copied from the one before it, not all from r->pos: that changes 12 lines */
    *(StgPos *)((u8 *)r + 0xD4) = r->pos; /* PS1-layout */
    *(StgPos *)((u8 *)r + 0xDC) = *(StgPos *)((u8 *)r + 0xD4); /* PS1-layout */
    *(StgPos *)((u8 *)r + 0xE4) = *(StgPos *)((u8 *)r + 0xDC); /* PS1-layout */
    *(StgPos *)((u8 *)r + 0xEC) = *(StgPos *)((u8 *)r + 0xE4); /* PS1-layout */
    r->fB4 = 0x808080;
    r->f08 = r->f08 + 1;
    r->f0B = St19_homing_shot_homing_frames[r->f03 * 0x2C];
    Stg_homing_shot_add_near_entry(r);
    PS1_FN(StgFn, St19_homing_shot_launch_cues[St19_homing_shot_cue_indices[r->f03 * 0x2C]])(r);
}

/* The homing projectile's record (the kind of St19_homing_shot_states) as its handlers see it (the bytes before 0x8C are the
 * common StgRec fields):
 * mat (0x8C), the rotation Stg_homing_shot_init applies to (0, 0, -0x1000) and Stg_homing_shot_face_velocity builds (RotMatrixYXZ, ScaleMatrix);
 * pos_draw (0xAC), the copy of pos Stg_homing_shot_init and Stg_homing_shot_step write (x here, both through a tagged u16 store:
 *   the field is s16; y and z are StgRec fAE and fB0);
 * heading (0xCC), the unit heading Stg_homing_shot_init sets and Stg_homing_shot_step turns (Math_steer_direction);
 * trail (0xD4), the four-entry position trail Stg_homing_shot_init fills and Stg_homing_shot_step shifts. */
typedef struct {
    u8 pad00[0x8C];   /* the common StgRec fields */
    MATRIX mat;       /* 0x8C */
    StgPos pos_draw;  /* 0xAC */
    u8 padB4[0x18];   /* 0xB4 (StgRec fB4 ... fC8) */
    SVECTOR heading;  /* 0xCC */
    StgPos trail[4];  /* 0xD4 */
} St19ShotRec;
PS1_LAYOUT(St19ShotRec, 0xF4);

void Stg_homing_shot_draw_quads(u8 *);
void Stg_homing_shot_face_velocity(StgRec *);
extern u8 St19_homing_shot_max_speeds[];
extern u8 St19_homing_shot_turn_side_components[];
extern u8 St19_homing_shot_turn_dot_limits[];
extern u8 St19_homing_shot_damage[];
extern u8 St19_homing_shot_end_masks[];
extern u32 St19_homing_shot_flight_cues[];
extern u32 St19_homing_effect_spawners[];

/* Per-frame step of a homing projectile (the 0x2C-byte table row is picked by f03): a hit test (Contact_probe_and_damage) with the row's argument; a hit other than 0x7FFF, or one
 * of 0x7FFF whose mask (row +0xC) overlaps fC4, ends it with the row's end handler (St19_homing_effect_spawners) and Pool_defer_class60_free. Otherwise it shifts the four-entry position trail at
 * +0xD4, counts f0B down and, while that lasts, steers: the vector to the target (the position whose address is at fB8; shifted down by 2 when a component is large) is
 * normalised (VectorNormalS) and the heading at +0xCC is turned toward it by Math_steer_direction with the row's two limits; the velocity f44..f48 is that heading times the speed f6E
 * (>> 4), the speed grows by the row's step up to its limit, the fixed position moves by the velocity (<< 8) and the halfword position is copied from it. Then the rotation and
 * the collision primitive are updated and the row's per-frame handler (St19_homing_shot_flight_cues) runs. When f0B runs out it runs the end handler and frees the object. The projectile is
 * unidentified; the name says what the step does.
 * Slot 1 of the homing projectile's state table (by f08) St19_homing_shot_states, after Stg_homing_shot_init. */
void Stg_homing_shot_step(StgRec *proj) {
    SVECTOR heading;
    SVECTOR dir;
    s32 to_target[3];
    s32 hit;
    s32 speed;
    s32 speed_max;
    s32 turn_a;
    s32 turn_b;
    u32 hx;
    u32 hy;
    u32 hz;

    hit = Contact_probe_and_damage((u8 *)proj, St19_homing_shot_damage[proj->f03 * 0x2C]);
    if (hit != 0) {
        if (hit != 0x7FFF) {
            goto done;
        }
        if (proj->fC4 & *(u32 *)(St19_homing_shot_end_masks + proj->f03 * 0x2C)) {
            PS1_FN(StgFn, St19_homing_effect_spawners[St19_homing_shot_cue_indices[proj->f03 * 0x2C]])(proj);
            Pool_defer_class60_free((u8 *)proj);
        }
    }
    ((StgMove *)proj)->fix2 = ((StgMove *)proj)->fix;
    ((StgMove *)proj)->pos2 = ((StgMove *)proj)->pos;
    ((St19ShotRec *)proj)->trail[3] = ((St19ShotRec *)proj)->trail[2];
    ((St19ShotRec *)proj)->trail[2] = ((St19ShotRec *)proj)->trail[1];
    ((St19ShotRec *)proj)->trail[1] = ((St19ShotRec *)proj)->trail[0];
    ((St19ShotRec *)proj)->trail[0] = proj->pos;
    if (proj->f0B-- != 0) {
        to_target[0] = PS1_P(StgPos, proj->fB8)->x - proj->pos.x; /* fB8 read 3 times: one cached local gives 31 differing lines, 1144 -> 1128 B (formlint) */
        to_target[1] = PS1_P(StgPos, proj->fB8)->y - proj->pos.y;
        to_target[2] = PS1_P(StgPos, proj->fB8)->z - proj->pos.z;
        if ((u32)(to_target[0] + 0x687E) > 0xD0FC || (u32)(to_target[1] + 0x687E) > 0xD0FC || (u32)(to_target[2] + 0x687E) > 0xD0FC) {
            to_target[0] >>= 2;
            to_target[1] >>= 2;
            to_target[2] >>= 2;
        }
        PS1_RESIDUE(dir.pad); /* VectorNormalS writes vx/vy/vz only; Math_steer_direction may copy the whole vector */
        VectorNormalS((VECTOR *)to_target, &dir);
        turn_a = *(s32 *)(St19_homing_shot_turn_side_components + proj->f03 * 0x2C);
        turn_b = *(s32 *)(St19_homing_shot_turn_dot_limits + proj->f03 * 0x2C);
        Math_steer_direction(&heading, &dir, &((St19ShotRec *)proj)->heading, turn_a, turn_b);
        ((St19ShotRec *)proj)->heading = heading;
        speed = proj->f6E; /* f6E read again below: one cached local gives 18 differing lines, 1144 -> 1140 B (formlint) */
        proj->vel_x = (heading.vx * speed) >> 4;
        proj->vel_y = (heading.vy * speed) >> 4;
        proj->vel_z = (heading.vz * speed) >> 4;
        speed = proj->f6E + *(s16 *)(St19_homing_shot_accelerations + proj->f03 * 0x2C);
        speed_max = *(u16 *)(St19_homing_shot_max_speeds + proj->f03 * 0x2C);
        if (speed >= speed_max) {
            proj->f6E = speed_max;
        } else {
            proj->f6E = speed;
        }
        Stg_homing_shot_face_velocity(proj);
        proj->f1C += (u32)(s32)proj->vel_x << 8;
        proj->f20 += (u32)(s32)proj->vel_y << 8;
        proj->f24 += (u32)(s32)proj->vel_z << 8;
        hx = ((StgRecPosHalves *)proj)->f1C_hi; /* PS1-layout: the high halfword of the word at +0x1C */
        hy = ((StgRecPosHalves *)proj)->f20_hi; /* PS1-layout */
        hz = ((StgRecPosHalves *)proj)->f24_hi; /* PS1-layout */
        proj->pos.x = hx;
        *(u16 *)((u8 *)proj + 0xAC) = hx; /* PS1-layout */
        proj->pos.y = hy;
        proj->fAE = hy;
        proj->pos.z = hz;
        proj->fB0 = hz;
    } else {
done:
        PS1_FN(StgFn, St19_homing_effect_spawners[St19_homing_shot_cue_indices[proj->f03 * 0x2C]])(proj);
        Pool_defer_class60_free((u8 *)proj);
        return;
    }
    Stg_homing_shot_add_near_entry(proj);
    Stg_homing_shot_draw_quads((u8 *)proj);
    PS1_FN(StgFn, St19_homing_shot_flight_cues[St19_homing_shot_cue_indices[proj->f03 * 0x2C]])(proj);
}

/* The homing shot state table selects this empty callback.
 * St19_homing_shot_states word 2. */
void Stg_idle_homing_shot_2(StgRec *unused) {}

/* Plays sound 0x144 at the record's position (Sound_queue_command_at). */
void Stg_play_sound_144_at_pos(StgRec *r) {
    Sound_queue_command_at(0x144, &r->pos);
}

/* Sets f0C to 0xA and plays sound 0x141 at the record's position. */
void Stg_homing_shot_launch_sound_141(StgRec *r) {
    r->f0C = 0xA;
    Sound_queue_command_at(0x141, &r->pos);
}

/* The homing shot sound mode table selects this empty callback.
 * St19_homing_shot_flight_cues word 0. */
void Stg_idle_homing_shot_sound_0(StgRec *unused) {}

/* When f0C is not 0, plays sound 0x142 at the position if f0C is 1, then decrements f0C. */
void Stg_homing_shot_delayed_sound_142(StgRec *r) {
    s32 delay = r->f0C;

    if (delay != 0) {
        if (delay == 1) {
            Sound_queue_command_at(0x142, &r->pos);
        }
        r->f0C--;
    }
}

/* One-line wrapper for Stg_fx_spawn_kind5_at_pos(rec). */
void St19_spawn_kind5_effect_at_pos_9834(StgRec *r) {
    Stg_fx_spawn_kind5_at_pos(r);
}

/* One-line wrapper for Stg_fx_spawn_kind5_at_pos(rec). */
void St19_spawn_kind5_effect_at_pos_9854(StgRec *r) {
    Stg_fx_spawn_kind5_at_pos(r);
}

extern u8 D_80117F17[];
extern u8 D_80117F19[];

/* Registers the record through Nearobj_append_single(pos, D_80117F17 row byte, 0, 0x8000, f01, the word
 * at +0xC4, D_80117F19 row byte ORed with 0x040A0000, 0, 0x80), then clears fC4. */
void Stg_homing_shot_add_near_entry(StgRec *r) {
    Nearobj_append_single((u8 *)&r->pos, D_80117F17[r->f03 * 0x2C], 0, 0x8000, r->f01, (u8 *)r + 0xC4, /* PS1-layout */ D_80117F19[r->f03 * 0x2C] | 0x040A0000, 0, 0x80);
    r->fC4 = 0;
}

/* Builds the rotation of the matrix at +0x8C from the velocity (f44, f46, f48 as s16). The x
 * angle is ratan2(f46, SquareRoot0(f44^2 + f48^2)), the y angle ratan2(f44, f48) + 0x800 and
 * z is 0. RotMatrixYXZ fills the matrix, then ScaleMatrix with 0x200 on all three axes. */
void Stg_homing_shot_face_velocity(StgRec *r) {
    SVECTOR ang;
    VECTOR scl;
    MATRIX *m;
    s32 dz;
    s32 dx;

    dx = r->vel_x;
    dz = r->vel_z;
    ang.vx = ratan2(r->vel_y, SquareRoot0((dx * dx) + (dz * dz)));
    m = &((St19ShotRec *)r)->mat;
    ang.vy = ratan2(dx, dz) + 0x800;
    ang.vz = 0;
    scl.vz = 0x200;
    scl.vy = 0x200;
    scl.vx = 0x200;
    RotMatrixYXZ(&ang, m);
    ScaleMatrix(m, &scl);
}

u8 *Pool_take_small_effect(void);
/* Takes a record from Pool_take_small_effect. When one comes back, sets its kind to 5, f2 to 0x80, f3 to
 * 0x42 and copies the position of this record into its f38. */
void Stg_fx_spawn_kind5_at_pos(void *self) {
    StgFx *fx;

    fx = (StgFx *)Pool_take_small_effect();
    if (fx != NULL) {
        fx->flag = 5;
        fx->kind = 0x80;
        fx->f3 = 0x42;
        fx->pos.x = ((StgMove *)self)->pos.x;
        fx->pos.y = ((StgMove *)self)->pos.y;
        fx->pos.z = ((StgMove *)self)->pos.z;
    }
}

u32 *Effect_take_sprite_primitive(void);
typedef struct { u8 u, v; } St19TexUV;
PS1_LAYOUT(St19TexUV, 2);
extern St19TexUV St19_homing_shot_quad_uvs[];
typedef struct { u8 pad[0xD4]; struct { u32 xy0, xy1; } quad[4]; } St19QuadRec; /* PS1-layout, partial */
PS1_LAYOUT(St19QuadRec, 0xF4);

/* Fills four textured-quad packets: the screen words come from the record's four quads at 0xD4,
 * the texture corners from the overlay's u/v table (a 0x1F-texel square per quad). Same as st17 Stg_homing_shot_draw_quads. */
void Stg_homing_shot_draw_quads(u8 *rec) {
    u32 *packet;
    St19QuadRec *obj = (St19QuadRec *)rec;
    s32 count;
    u32 u;
    u32 v;

    for (count = 0; count < 4; count++) {
        u = St19_homing_shot_quad_uvs[count].u;
        v = St19_homing_shot_quad_uvs[count].v;
        PC_HOOK(key_part, count);
        packet = Effect_take_sprite_primitive();
        packet[1] = 0x2E808080;
        packet[2] = obj->quad[count].xy0;
        packet[4] = obj->quad[count].xy1;
        packet[3] = 0x3D480000 | (v << 8) | u;
        packet[5] = 0x2E0000 | (v << 8) | (u + 0x1F);
        packet[7] = ((v + 0x1F) << 8) | u;
        packet[9] = ((v + 0x1F) << 8) | (u + 0x1F);
        packet[6] = 0x14;
    }
}

/* The sprite block at 0x90 of the sprite drop's and the homing orb's records (offsets as in the record; the same block as st13's
 * St13Tail90 and st1d's StgTail90): f90, f92, f94, the copy of pos Stg_sprite_drop_init, Stg_sprite_drop_step, Stg_homing_orb_init
 * and Stg_homing_orb_fly write as u16 (Stg_homing_orb_grow writes the same three as a signed StgPos, so it keeps its tagged access); the texture bytes f96 and f97 (Stg_sprite_drop_init and Stg_sprite_drop_step from their
 * frame tables, Stg_homing_orb_init 0x60/0x20); the size f98 (Stg_sprite_drop_init sets it and hands it to Nearobj_append_single, Stg_homing_orb_init
 * sets it to 8); the frame cycle f9A (Stg_sprite_drop_init clears it, Stg_sprite_drop_step steps it by 8). */
typedef struct {
    u16 sample_x;        /* 0x90 */
    u16 sample_y;        /* 0x92 */
    u16 sample_z;        /* 0x94 */
    u8 f96;         /* 0x96 */
    u8 f97;         /* 0x97 */
    u16 base_radius;        /* 0x98 */
    u16 frame_phase;        /* 0x9A */
} St19Spr90;
PS1_LAYOUT(St19Spr90, 0xC);

/* The sprite drop's record (the kind of St19_sprite_drop_states): the common StgRec fields, then the sprite block at 0x90. */
typedef struct {
    u8 pad00[0x90]; /* the common StgRec fields */
    St19Spr90 spr;  /* 0x90 */
} St19DropRec;
PS1_LAYOUT(St19DropRec, 0x9C);

/* The homing orb's record (the kind of St19_homing_orb_handlers): the common StgRec fields, the sprite block at 0x90,
 * dir (0xA4), the flight direction Stg_homing_orb_grow sets from Stg_unit_dir_to_player and Stg_homing_orb_fly turns (Math_steer_direction),
 * and trail (0xD4), the six-entry position trail Stg_homing_orb_fly fills and shifts and Stg_row_prims_emit reads (two words per entry). */
typedef struct {
    u8 pad00[0x90]; /* the common StgRec fields */
    St19Spr90 spr;  /* 0x90 */
    u8 pad9C[0x8];  /* 0x9C (StgRec f9C, the hit word Nearobj_append_single fills; fA0) */
    StgPos dir;     /* 0xA4 */
    u8 padAC[0x28]; /* 0xAC */
    StgPos trail[6]; /* 0xD4 */
} St19OrbRec;
PS1_LAYOUT(St19OrbRec, 0x104);

extern u32 St19_sprite_drop_states[];
/* Copies pos, fix and rot into pos2, fix2 and rot2, then calls the handler St19_sprite_drop_states[f08]
 * with the record.
 * The same function as st0c's Stg_sprite_drop_run (identical asm: tools/families.py): copies pos, fix and rot to pos2, fix2 and rot2, then runs state f08 of its table. */
void Stg_sprite_drop_run(ObjHdr *h) {
    StgRec *rec = (StgRec *)h;
    ((StgMove *)rec)->pos2 = ((StgMove *)rec)->pos;
    ((StgMove *)rec)->fix2 = ((StgMove *)rec)->fix;
    ((StgMove *)rec)->rot2 = ((StgMove *)rec)->rot;
    PS1_FN(StgFn, St19_sprite_drop_states[rec->f08])(rec);
}

extern u8 St19_sprite_drop_flag8_clear_frame_bytes_96[12];
extern u8 St19_sprite_drop_flag8_clear_frame_bytes_97[11];
extern u8 St19_sprite_drop_flag8_set_frame_bytes_96[12];
extern u8 St19_sprite_drop_flag8_set_frame_bytes_97[11];
/* Sets up the effect record that st05's Stg_sprite_drop_run steps from its table st05's D_80131CDC (state 0): bits 0x22 of f00, a sprite packet (+0x88 header, +0x8C colour, +0x90..+0x94 the position, +0x96 / +0x97 the
 * texture bytes: 0x40 / 0x80, or the first pair of St19_sprite_drop_flag8_clear_frame_bytes_96 (flag 8 clear) / St19_sprite_drop_flag8_set_frame_bytes_96 with flag 1 of f0F set; +0x98 the size, +0x9A cleared), the kind byte f0E and the lifetime f0B from the flag bits
 * of f0F (1, 2, 0x10, 0x20), starts the effect Nearobj_append_single on +0xBC and sets the state f08 to 2 when Contact_probe_actor returns nonzero, else to the next one.
 * The same function as st05's Stg_sprite_drop_init (identical asm: tools/families.py).
 * Slot 0 of the sprite drop's state table (by f08) St19_sprite_drop_states. */
void Stg_sprite_drop_init(StgRec *r) {
    u32 flags;

    r->f00 |= 0x22;
    ((St19DropRec *)r)->spr.frame_phase = 0;
    /* `r->f0F` is read 5 times: cached in a local it gives 33 differing lines (452 -> 436 B) (formlint) */
    flags = r->f0F;
    if (!(flags & 1)) {
        ((St19DropRec *)r)->spr.f96 = 0x40;
        ((St19DropRec *)r)->spr.f97 = 0x80;
        if (!(r->f0F & 0x10)) {
            r->f8C = 0x2C808080;
        } else {
            r->f8C = 0x2C6060C0;
        }
        r->f88 = 0x3D08000E;
    } else {
        if (!(flags & 8)) {
            ((St19DropRec *)r)->spr.f96 = St19_sprite_drop_flag8_clear_frame_bytes_96[0];
            ((St19DropRec *)r)->spr.f97 = St19_sprite_drop_flag8_clear_frame_bytes_97[0];
        } else {
            ((St19DropRec *)r)->spr.f96 = St19_sprite_drop_flag8_set_frame_bytes_96[0];
            ((St19DropRec *)r)->spr.f97 = St19_sprite_drop_flag8_set_frame_bytes_97[0];
        }
        r->f8C = 0x2C808080;
        r->f88 = 0x3D48000E;
    }
    ((St19DropRec *)r)->spr.sample_x = r->pos.x;
    ((St19DropRec *)r)->spr.sample_y = r->pos.y;
    ((St19DropRec *)r)->spr.sample_z = r->pos.z;
    if (!(r->f0F & 2)) {
        ((St19DropRec *)r)->spr.base_radius = 0x20;
        if (!(r->f0F & 0x10)) {
            r->f0E = 4;
        } else {
            r->f0E = 0x20;
        }
    } else {
        ((St19DropRec *)r)->spr.base_radius = 0x10;
        r->f0E = 8;
    }
    if (!(r->f0F & 0x20)) {
        r->f0B = 0xF0;
    } else {
        r->f0B = 0x4B;
    }
    r->f10 = 0;
    r->f78 = 0;
    STG_SET_HALF_PAIR(r->fBC, r->fBE, 0, 0);
    Nearobj_append_single((u8 *)&r->pos, ((St19DropRec *)r)->spr.base_radius, 0, 0xA000, r->f01, (u8 *)r + 0xBC /* PS1-layout */,
                  *(s8 *)&r->f0E | 0x08000000, 0, 0x80);
    if (Contact_probe_actor((u8 *)r) != 0) {
        r->f08 = 2;
    } else {
        r->f08 = r->f08 + 1;
    }
}

void Shadow_queue_at_ground(void *, s32, s32, s32);
void Stage_idx_damage_hit_mask(s32 a, s32 b);
s32 Contact_probe_actor(u8 *);
extern u8 St19_sprite_drop_flag8_clear_frame_bytes_97[11]; /* the odd bytes of St19_sprite_drop_flag8_clear_frame_bytes_96 */
extern u8 St19_sprite_drop_flag8_set_frame_bytes_97[11]; /* the odd bytes of St19_sprite_drop_flag8_set_frame_bytes_96 */

/* A short-lived moving piece: animates (the +0x9A cycle, or texture bytes from St19_sprite_drop_flag8_clear_frame_bytes_96/St19_sprite_drop_flag8_set_frame_bytes_96 and
 * Shadow_queue_at_ground), moves until it times out or lands (Pool_defer_class60_free), enters the near-object table
 * (Nearobj_append_single) and probes for hits (Contact_probe_actor); a hit advances its state.
 * Slot 1 of the sprite drop's state table (by f08) St19_sprite_drop_states. */
void Stg_sprite_drop_step(StgRec *rec) {
    s32 res;
    s32 idx;
    u32 bits;
    /* Widening `count`: u8 -> u32: formlint 19 differing lines, size 616 -> 608 B. */
    /* Widening `count`: u8 -> s32: formlint 18 differing lines, size 616 -> 612 B. */
    u8 count;

    bits = rec->f0F;
    count = rec->f0B - 1;
    rec->f0B = count;
    if (!(bits & 1)) {
        ((St19DropRec *)rec)->spr.frame_phase = (((St19DropRec *)rec)->spr.frame_phase + 8) & 0x3F;
    } else {
        idx = (0xF0 - count) % 6;
        if (!(bits & 8)) {
            ((St19DropRec *)rec)->spr.f96 = St19_sprite_drop_flag8_clear_frame_bytes_96[idx * 2];
            ((St19DropRec *)rec)->spr.f97 = St19_sprite_drop_flag8_clear_frame_bytes_97[idx * 2];
        } else {
            ((St19DropRec *)rec)->spr.f96 = St19_sprite_drop_flag8_set_frame_bytes_96[idx * 2];
            ((St19DropRec *)rec)->spr.f97 = St19_sprite_drop_flag8_set_frame_bytes_97[idx * 2];
        }
        rec->f8C = 0x2C808080;
        PC_HOOK(key_part, 0);
        Shadow_queue_at_ground(&rec->pos, 0x30, 0x200, 0);
    }
    if ((rec->f0B != 0) && (rec->pos.y < 0)) {
        /* Caching rec->vel_x: formlint 17 differing lines. */
        rec->vel_x = rec->vel_x + rec->accel_x;
        /* Caching rec->vel_y: formlint 16 differing lines. */
        rec->vel_y = rec->vel_y + rec->accel_y;
        /* Caching rec->vel_z: formlint 21 differing lines. */
        rec->vel_z = rec->vel_z + rec->f50;
        ((StgMove *)rec)->fix.x += (u32)(s32)rec->vel_x << 8;
        ((StgMove *)rec)->fix.y += (u32)(s32)rec->vel_y << 8;
        ((StgMove *)rec)->fix.z += (u32)(s32)rec->vel_z << 8;
        Math_round_fixed_to_s16(((StgMotionArr *)rec)->fix.values, ((StgMotionArr *)rec)->pos.values);
        ((St19DropRec *)rec)->spr.sample_x = rec->pos.x;
        ((St19DropRec *)rec)->spr.sample_y = rec->pos.y;
        ((St19DropRec *)rec)->spr.sample_z = rec->pos.z;
    } else {
        rec->f00 = 0;
        Pool_defer_class60_free((u8 *)rec);
    }
    if (((StgRecWords *)rec)->wBC & 0x02000000) { /* PS1-layout */
        STG_SET_HALF_PAIR(rec->fBC, rec->fBE, 0, 0);
        rec->f08++;
        return;
    }
    Nearobj_append_single((u8 *)&rec->pos, *(u16 *)&rec->f98, 0, 0xA000, rec->f01, (u8 *)rec + 0xBC, /* PS1-layout */
                  *(s8 *)&rec->f0E | 0x08000000, 0, 0x80);
    STG_SET_HALF_PAIR(rec->fBC, rec->fBE, 0, 0);
    res = Contact_probe_actor((u8 *)rec);
    if (res != 0) {
        rec->f08++;
    }
    if (!(rec->f0F & 4)) {
        Stage_idx_damage_hit_mask(res, 0x28);
    }
}

void Stg_sprite_drop_set_end_fx_kind7(StgRec *r, StgFx *fx);
void Stg_sprite_drop_set_end_fx_kind3(StgRec *r, StgFx *fx);
/* Takes a record from Pool_take_small_effect. When one comes back, calls Stg_sprite_drop_set_end_fx_kind7 if f0F has mask 1
 * and Stg_sprite_drop_set_end_fx_kind3 otherwise, and clears f00 either way. When none comes back only f00 is
 * cleared. Ends with Pool_defer_class60_free on this record in every case.
 * Slot 2 of the sprite drop's state table (by f08) St19_sprite_drop_states. */
void Stg_sprite_drop_end(StgRec *r) {
    StgFx *fx;

    fx = (StgFx *)Pool_take_small_effect();
    if (fx != NULL) {
        /* f00 = 0 is stored in each arm (a shared store after the if compiles differently) */
        if (r->f0F & 1) {
            Stg_sprite_drop_set_end_fx_kind7(r, fx);
            r->f00 = 0;
        } else {
            Stg_sprite_drop_set_end_fx_kind3(r, fx);
            r->f00 = 0;
        }
    } else {
        r->f00 = 0;
    }
    Pool_defer_class60_free((u8 *)r);
}

/* Fills the effect record fx with kind 7, f2 = 0x80, f3 = 0x42 and the position of this record
 * in its f38. */
void Stg_sprite_drop_set_end_fx_kind7(StgRec *r, StgFx *fx) {
    fx->flag = 7;
    fx->kind = 0x80;
    fx->f3 = 0x42;
    fx->pos = r->pos;
}

/* Fills the effect record fx with kind 3, f2 = 0x83, f3 = 0, f1C = pos.x, f1E = -1 and
 * f20 = pos.z. */
void Stg_sprite_drop_set_end_fx_kind3(StgRec *r, StgFx *fx) {
    fx->flag = 3;
    fx->kind = 0x83;
    fx->f3 = 0;
    fx->f1C = r->pos.x;
    fx->f1E = -1;
    fx->f20 = r->pos.z;
}

extern u32 St19_homing_orb_handlers[];

/* Runs the state handler of a stage record: calls the function that the table St19_homing_orb_handlers holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void St19_dispatch_homing_orb(ObjHdr *hdr) {
    StgRec *obj = (StgRec *)hdr;
    PS1_FN(StgFn, St19_homing_orb_handlers[obj->f08])(obj);
}

/* Initializes a record. Sets f08 = 1, f0B = 0x18, the bytes at +0x96/+0x97 to 0x60/0x20, the
 * halfword at +0x98 to 8, ORs 2 into f00 and sets f88/f8C to constants. The high halfwords of
 * the words at +0x1E/+0x22/+0x26 become pos and the copy at +0x90..+0x94. Clears f09, state,
 * f0C, f0E, f0F, fCC and f9C, copies fix and pos to fix2 and pos2 and plays sound 0xF0.
 * Slot 0 of the homing orb's four-entry f08 table St19_homing_orb_handlers (slots 1-3 grow, fly, fade). */
void Stg_homing_orb_init(StgRec *r) {
    s32 x;
    s32 y;
    s32 z;

    r->f08 = 1;
    r->f0B = 0x18;
    ((St19OrbRec *)r)->spr.f96 = 0x60;
    ((St19OrbRec *)r)->spr.f97 = 0x20;
    ((St19OrbRec *)r)->spr.base_radius = 8;
    r->f00 |= 2;
    r->f88 = 0x3D48002E;
    r->f8C = 0x2E40E040;
    x = ((StgRecPosHalves *)r)->f1C_hi; /* PS1-layout */
    y = ((StgRecPosHalves *)r)->f20_hi; /* PS1-layout */
    z = ((StgRecPosHalves *)r)->f24_hi; /* PS1-layout */
    r->f09 = 0;
    r->state = 0;
    r->f0C = 0;
    r->f0E = 0;
    r->f0F = 0;
    r->fCC = 0;
    r->pos.x = x;
    ((St19OrbRec *)r)->spr.sample_x = x;
    r->pos.y = y;
    ((St19OrbRec *)r)->spr.sample_y = y;
    r->pos.z = z;
    ((St19OrbRec *)r)->spr.sample_z = z;
    ((StgMove *)r)->fix2 = ((StgMove *)r)->fix;
    ((StgMove *)r)->pos2 = ((StgMove *)r)->pos;
    r->f9C = 0;
    Sound_queue_command_at(0xF0, &r->pos);
}

StgPos *Stg_unit_dir_to_player(StgPos *out, StgRec *r);
void Stg_ring_rows_emit_expand(StgRec *, u16, u8);
/* Adds 1 to fCC and copies pos to the halfwords at +0x90..+0x94. When f0B is 0, sets f0C = 1,
 * adds 1 to f08, stores the direction Stg_unit_dir_to_player returns at +0xA4 and plays sound 0xF1.
 * Otherwise calls Stg_ring_rows_emit_expand(rec, pos.z, f0B).
 * Slot 1 of the homing orb's f08 table St19_homing_orb_handlers: expands its rings while f0B counts, then aims (func_8011092C) and moves to the flight slot. */
void Stg_homing_orb_grow(StgRec *r) {
    StgPos out;
    /* NEEDED (formlint plain variants): local posz: u16 -> u32: 7 differing lines, size 172 -> 176
     * B. local posz: u16 -> s32: 7 differing lines, size 172 -> 176 B.
     */
    u16 posz;

    r->fCC = r->fCC + 1;
    ((StgPos *)((u8 *)r + 0x90))->x = r->pos.x; /* PS1-layout */
    ((StgPos *)((u8 *)r + 0x90))->y = r->pos.y; /* PS1-layout */
    posz = r->pos.z;
    ((StgPos *)((u8 *)r + 0x90))->z = posz; /* PS1-layout */
    if (r->f0B == 0) {
        r->f0C = 1;
        r->f08 = r->f08 + 1;
        Stg_unit_dir_to_player(&out, r);
        ((St19OrbRec *)r)->dir = out;
        Sound_queue_command_at(0xF1, &r->pos);
        return;
    }
    Stg_ring_rows_emit_expand(r, posz, r->f0B);
}

extern u32 St19_homing_orb_damage[3];
void Stg_row_prims_emit(u8 *obj);
extern u32 St19_homing_orb_near_entry_bits[3];
/* A homing piece that probes for hits (Contact_probe_actor, Stage_idx_damage_hit_mask; sound 0xF2 on a hit). It is either a
 * stationary seed of its trail or a timed homing flight that steers (Stg_unit_dir_to_player, Math_steer_direction), draws
 * its trail and enters the near-object table (Nearobj_append_single).
 * The same function as st0a's Stg_homing_orb_fly (identical asm: tools/families.py).
 * Slot 2 of the homing orb's f08 table St19_homing_orb_handlers: steers toward its target with a six-slot trail until it hits (damage) or runs out. */
void Stg_homing_orb_fly(StgRec *rec) {
    SVECTOR vec;
    StgPos pt;
    s32 ret;

    ret = Contact_probe_actor((u8 *)rec);
    if (ret != 0) {
        Stage_idx_damage_hit_mask(ret, St19_homing_orb_damage[rec->f0D]);
    }
    if (ret != 0 || (rec->f9C & 0x02000000)) {
        rec->f0B = 0x18;
        rec->fCC = 0;
        rec->f08 = rec->f08 + 1;
        Sound_queue_command_at(0xF2, &rec->pos);
        return;
    }
    ((StgMove *)rec)->fix2 = ((StgMove *)rec)->fix;
    ((StgMove *)rec)->pos2 = ((StgMove *)rec)->pos;
    if (rec->f0C >= 0) {
        ((St19OrbRec *)rec)->spr.sample_x = rec->pos.x;
        ((St19OrbRec *)rec)->spr.sample_y = rec->pos.y;
        ((St19OrbRec *)rec)->spr.sample_z = rec->pos.z;
        ((St19OrbRec *)rec)->trail[0] = rec->pos;
        ((St19OrbRec *)rec)->trail[1] = ((St19OrbRec *)rec)->trail[0];
        ((St19OrbRec *)rec)->trail[2] = ((St19OrbRec *)rec)->trail[1];
        ((St19OrbRec *)rec)->trail[3] = ((St19OrbRec *)rec)->trail[2];
        ((St19OrbRec *)rec)->trail[4] = ((St19OrbRec *)rec)->trail[3];
        ((St19OrbRec *)rec)->trail[5] = ((St19OrbRec *)rec)->trail[4];
        return;
    }
    rec->f0B = rec->f0B - 1; /* reread, not cached in a local: a local is 14 differing lines, 1088 -> 1084 B (formlint) */
    if (rec->f0B == 0) {
        Pool_defer_class60_free((u8 *)rec);
    } else {
        Stg_unit_dir_to_player(&pt, rec);
        Math_steer_direction(&vec, (SVECTOR *)&pt, (SVECTOR *)&((St19OrbRec *)rec)->dir, 0x32, 0x0FFFB10B);
        ((St19OrbRec *)rec)->dir = *(StgPos *)&vec;
        rec->vel_x = (vec.vx * 0x19) >> 2;
        rec->vel_y = (vec.vy * 0x19) >> 2;
        rec->vel_z = (vec.vz * 0x19) >> 2; /* stored before the position update */
        rec->f1C = rec->f1C + ((u32)(s32)rec->vel_x << 8);
        rec->f20 = rec->f20 + ((u32)(s32)rec->vel_y << 8);
        rec->f24 = rec->f24 + ((u32)(s32)rec->vel_z << 8);
        Math_round_fixed_to_s16(((StgMotionArr *)rec)->fix.values, ((StgMotionArr *)rec)->pos.values);
        Stg_row_prims_emit((u8 *)rec);
        ((St19OrbRec *)rec)->trail[5] = ((St19OrbRec *)rec)->trail[4];
        ((St19OrbRec *)rec)->trail[4] = ((St19OrbRec *)rec)->trail[3];
        ((St19OrbRec *)rec)->trail[3] = ((St19OrbRec *)rec)->trail[2];
        ((St19OrbRec *)rec)->trail[2] = ((St19OrbRec *)rec)->trail[1];
        ((St19OrbRec *)rec)->trail[1] = ((St19OrbRec *)rec)->trail[0];
        ((St19OrbRec *)rec)->trail[0] = rec->pos;
        ((St19OrbRec *)rec)->spr.sample_x = rec->pos.x;
        ((St19OrbRec *)rec)->spr.sample_y = rec->pos.y;
        ((St19OrbRec *)rec)->spr.sample_z = rec->pos.z;
    }
    if (rec->f00 & 1) {
        Nearobj_append_single((u8 *)&rec->pos, 0xC0, 0, 0xA000, rec->f01, (u8 *)rec + 0x9C /* PS1-layout */, St19_homing_orb_near_entry_bits[rec->f0D] | 0x49000000, 0, 0x80);
    }
    rec->f9C = 0;
}

void Stg_ring_rows_emit_fade(u8 *);
/* A fade-out step of an actor's colour word (the 0x2E polygon code over three bytes): while the counter fCC is below 4 the colour fades by 0x10
 * (red and blue) and 0x38 (green) per step; then the colour is reset and bit 1 of the flags cleared. The byte at 0x0B then picks Pool_defer_class60_free
 * (0) or the next handler.
 * The same function as st0a's Stg_homing_orb_fade (identical asm: tools/families.py).
 * Slot 3 of the homing orb's f08 table St19_homing_orb_handlers: fades its colour word over four steps, then frees the record or steps on by f0B. */
void Stg_homing_orb_fade(StgRec *r) {
    u8 c; /* NEEDED: a byte (as a word 176 B against 180, 4 lines differ) */
    s32 g;

    if ((u32)r->fCC < 4) {
        c = 0x40 - r->fCC * 0x10;
        g = 0xE0 - r->fCC * 0x38;
        r->f8C = 0x2E000000 | ((u32)c << 16) | ((g & 0xFF) << 8) | c;
    } else {
        r->f8C = 0x2E000000;
        r->f00 &= 0xFD;
    }
    r->fCC = r->fCC + 1;
    if (r->f0B == 0) {
        Pool_defer_class60_free((u8 *)r);
    } else {
        Stg_ring_rows_emit_fade((u8 *)r);
    }
}

/* Sets d to the player's position minus the record's. When any component of d plus 0x687E is
 * above 0xD0FC as an unsigned value, all three are shifted right by 2. VectorNormalS then
 * gives the direction, which is stored in *out and returned. */
StgPos *Stg_unit_dir_to_player(StgPos *out, StgRec *r) {
    SVECTOR dir;
    VECTOR d;
    PL_WORK *pl = (PL_WORK *)Player_work;

    d.vx = pl->pos.x - r->pos.x;
    d.vy = pl->pos.y - r->pos.y;
    d.vz = pl->pos.z - r->pos.z;
    /* d.vx and d.vy re-read at each use: a local copy gives 6 (vx) or 15 (vy) differing lines (224 -> 212 B) (formlint) */
    if ((u32)(d.vx + 0x687E) > 0xD0FC || (u32)(d.vy + 0x687E) > 0xD0FC || (u32)(d.vz + 0x687E) > 0xD0FC) {
        d.vx >>= 2;
        d.vy >>= 2;
        d.vz >>= 2;
    }
    /* VectorNormalS writes vx, vy, vz only: the fourth halfword copied below is original stack residue */
    PS1_RESIDUE(dir.pad);
    VectorNormalS(&d, &dir);
    *out = *(StgPos *)&dir;
    return out;
}

/* Stg_row_prims_emit: fills six packets taken from Effect_take_sprite_primitive (the game's packet allocator), one per index k = 0..5, with fixed words (+0x04 0x2E80C080,
 * +0x0C 0x3D482080, +0x14 0x2E209F, +0x1C 0x3F80, +0x24 0x3F9F, +0x20 0), the two words at obj + 0xD4 + 8*k and +0xD8 + 8*k copied to +0x08 and +0x10, and
 * the word 0xC0 - 0x18*k at +0x18, so the six packets sit 0x18 apart. What the packet kind and its fields are is not known (the layout looks like a textured quad). */
void Stg_row_prims_emit(u8 *obj) {
    u32 *packet;
    s32 count;
    u32 index;
    u32 entry;

    count = 0;
    do {
        PC_HOOK(key_part, count);
        packet = (u32 *)Effect_take_sprite_primitive();
        index = count & 0xFF;
        packet[1] = 0x2E80C080;
        /* codegen: the entry address is formed as a PS1 address (scaled index first), a pointer add puts the base first */
        entry = index * 8 + PS1_A(obj); /* PS1-layout: six two-word entries from record offset 0xD4, stride 8 */
        packet[2] = *PS1_P(u32, entry + 0xD4);
        packet[4] = *PS1_P(u32, entry + 0xD8);
        packet[3] = 0x3D482080;
        packet[5] = 0x2E209F;
        packet[7] = 0x3F80;
        packet[9] = 0x3F9F;
        packet[6] = 0xC0 - index * 0x18;
        packet[8] = 0;
        count += 1;
    } while ((u32)(count & 0xFF) < 6U);
}

/* The ring rows: start time, radius, start angle and rise per entry. */
typedef struct {
    s16 start;  /* 0x0 */
    s16 radius; /* 0x2 */
    u16 angle;  /* 0x4 */
    s16 rise;   /* 0x6 */
} StgRingRow;
PS1_LAYOUT(StgRingRow, 8);
extern StgRingRow St19_ring_emission_rows[];
/* Reads the 24 ring rows, emits packets inside their open time windows,
 * and retires rows at the upper boundary while widening the effect. */
void Stg_ring_rows_emit_expand(StgRec *r, u16 unused_z, u8 unused_count) {
    u8 i; /* The asm masks the row subscript and loop counter with andi 0xff. */ /* NEEDED (formlint): u8 to u32: 64 lines, size 668 to 652 B, u8 to s32: 64 lines, size 668 to 652 B. */

    (void)unused_z;
    (void)unused_count;
    for (i = 0; i < 24; i++) {
        s16 phase = r->fCC; /* The saved phase is a signed halfword before and after allocation. */ /* NEEDED (formlint): s16 to s32: 79 lines, size 668 to 648 B. */

        if (St19_ring_emission_rows[i].start < phase && phase < St19_ring_emission_rows[i].start + 16) {
            u32 *packet;
            s32 red, green, blue;
            s16 height; /* NEEDED (formlint): s16 to s32: 46 lines. */
            s16 radial; /* NEEDED (formlint): s16 to s32: 72 lines, size 668 to 664 B. */
            s16 angle; /* NEEDED (formlint): s16 to s32: 57 lines. */
            SVECTOR point;

            PC_HOOK(key_part, i);
            packet = Effect_take_sprite_primitive();
            phase = (u32)r->fCC - St19_ring_emission_rows[i].start;
            angle = (St19_ring_emission_rows[i].angle + phase * 24) & 0xFFF;
            height = St19_ring_emission_rows[i].rise - phase * (St19_ring_emission_rows[i].rise / 16);
            radial = St19_ring_emission_rows[i].radius - phase * (St19_ring_emission_rows[i].radius / 16);
            if (phase < 8) {
                red = (phase + 1) * 12;
                green = (phase + 1) * 28;
                blue = red;
            } else {
                red = 0x60;
                green = 0xE0;
                blue = 0x60;
            }
            point.vx = r->pos.x + ((rsin(angle) * radial) >> 12);
            point.vz = r->pos.z + ((rcos(angle) * radial) >> 12);
            point.vy = r->pos.y + height;
            packet[1] = ((blue & 0xff) << 16) | 0x2e000000 | ((green & 0xff) << 8) | (red & 0xff);
            packet[2] = ((u32)(s32)point.vy << 16) + point.vx;
            packet[4] = point.vz;
            packet[3] = 0x3d482040;
            packet[7] = 0x3f40;
            packet[9] = 0x3f5f;
            packet[5] = 0x2e205f;
            packet[6] = 0x40;
            packet[8] = 0;
        }
        if (phase == St19_ring_emission_rows[i].start + 16) {
            r->f0B--;
            ((StgRingRec *)r)->f98 += 8;
        }
    }
}

/* Emits ring packets with the row-dependent rise and fade, then decrements
 * the active-row count at each row's terminal time. */
void Stg_ring_rows_emit_fade(u8 *obj) {
    StgRec *r = (StgRec *)obj;
    u8 i; /* The asm masks the row subscript and loop counter with andi 0xff. */ /* NEEDED (formlint): u8 to u32: 85 lines, size 764 to 748 B, u8 to s32: 85 lines, size 764 to 748 B. */

    for (i = 0; i < 24; i++) {
        if ((u32)r->fCC < (u32)(St19_ring_emission_rows[i].start + 16)) {
            u32 *packet;
            s32 red, green, blue;
            s16 height; /* NEEDED (formlint): s16 to s32: 45 lines, size 764 to 768 B. */
            s16 radial; /* NEEDED (formlint): s16 to s32: 49 lines, size 764 to 760 B. */
            s16 angle; /* NEEDED (formlint): s16 to s32: 34 lines, size 764 to 756 B. */
            SVECTOR point;

            PC_HOOK(key_part, i);
            packet = Effect_take_sprite_primitive();
            if ((u32)r->fCC < (u32)St19_ring_emission_rows[i].start) {
                red = 0x60;
                green = 0xE0;
                blue = 0x60;
                angle = St19_ring_emission_rows[i].angle;
                height = (St19_ring_emission_rows[i].rise / 16) * (u32)r->fCC;
                radial = (St19_ring_emission_rows[i].radius / 16) * (u32)r->fCC;
            } else {
                /* The colour ramp uses the signed low half of the elapsed time. */
                s16 phase = (u32)r->fCC - St19_ring_emission_rows[i].start; /* NEEDED (formlint): s16 to s32: 30 lines, size 764 to 760 B. */

                red = 0x60 - phase * 6;
                green = -0x20 - phase * 14;
                blue = red;
                angle = St19_ring_emission_rows[i].angle;
                height = St19_ring_emission_rows[i].start * (St19_ring_emission_rows[i].rise / 16);
                radial = St19_ring_emission_rows[i].start * (St19_ring_emission_rows[i].radius / 16);
                height += phase * (St19_ring_emission_rows[i].rise / 32);
                radial += phase * (St19_ring_emission_rows[i].radius / 32);
            }
            point.vx = r->pos.x + ((rsin(angle) * radial) >> 12);
            point.vz = r->pos.z + ((rcos(angle) * radial) >> 12);
            point.vy = r->pos.y + height;
            packet[1] = ((blue & 0xff) << 16) | 0x2e000000 | ((green & 0xff) << 8) | (red & 0xff);
            packet[2] = ((u32)(s32)point.vy << 16) + point.vx;
            packet[4] = point.vz;
            packet[3] = 0x3d482040;
            packet[7] = 0x3f40;
            packet[9] = 0x3f5f;
            packet[5] = 0x2e205f;
            packet[6] = 0x30;
            packet[8] = 0;
        }
        if (r->fCC == St19_ring_emission_rows[i].start + 16) {
            r->f0B--;
        }
    }
}

extern u32 St19_route_and_facing_actor_subtypes[];

/* Calls the handler St19_route_and_facing_actor_subtypes[f3] with the record (f3 is the byte at +3 of the effect record). */
void Stg_dispatch_subtype(ObjHdr *h) {
    StgFx *fx = (StgFx *)h;
    PS1_FN(StgFxFn, St19_route_and_facing_actor_subtypes[fx->f3])(fx);
}

/* The route block at 0xCC of the walker record (offsets from 0xCC):
 * dist (0x10, +0xDC) and prev_dist (0x14, +0xE0), the distances to the next route point Stg_route_aim_point sets and Stg_route_walk_to_point
 *   steps and compares;
 * heading (0x18, +0xE4), the bearing to the next point Stg_route_walk_to_point and Stg_route_turn_advance set and Stg_route_turn_advance turns to;
 * f1A (0x1A, +0xE6) and f1C (0x1C, +0xE8), the turn left and half of it, set by Stg_route_walk_to_point and compared by Stg_route_turn_advance;
 * speed_max (0x1E, +0xEA), the walking speed Stg_route_actor_init sets and Stg_route_walk_to_point accelerates f44 to;
 * point (0x20, +0xEC), the index into St19_route_points (8 B each): Stg_route_actor_init, Stg_route_aim_point, Stg_route_walk_to_point and
 *   Stg_route_turn_advance;
 * f24 (0x24, +0xF0), the message-once byte Stg_route_actor_init clears and Stg_route_actor_step tests and sets (there as the low byte of StgRec fF0);
 * f25 and f26 (0x25, 0x26: +0xF1, +0xF2), the player-contact message flag and counter (StgSubCC f25, f26) Stg_route_actor_init clears and
 *   Stg_route_actor_step steps. */
typedef struct {
    u8 pad0[0x10];  /* 0x00 (StgRec fCC .. 0xDB) */
    s32 dist;       /* 0x10 (StgRec +0xDC) */
    s32 prev_dist;  /* 0x14 (+0xE0) */
    s16 heading;    /* 0x18 (StgRec +0xE4) */
    s16 turn_angle;        /* 0x1A */
    s16 half_turn_angle;        /* 0x1C */
    s16 speed_max;  /* 0x1E (+0xEA) */
    u8 point;       /* 0x20, index into St19_route_points (8 B each) */
    u8 pad21[0x3];  /* 0x21 (+0xED; +0xEE and +0xEF, only Stg_route_actor_init writes them) */
    u8 f24;         /* 0x24 (+0xF0) */
    u8 message_latched;         /* 0x25 (+0xF1) */
    u8 message_index;         /* 0x26 (+0xF2) */
} St19Route;
PS1_LAYOUT(St19Route, 0x28);

/* The route actor's record (the kind of St19_route_actor_handlers; the bytes before 0x8C are the common StgRec fields):
 * mat (0x8C), the rotation Stg_route_actor_init and Stg_route_actor_run build (RotMatrixYXZ) and scale (ScaleMatrix);
 * pos_draw (0xAC), the copy of pos Stg_route_actor_init and Stg_route_actor_run make; route (0xCC), the route block above. */
typedef struct {
    u8 pad00[0x8C];   /* the common StgRec fields */
    MATRIX mat;       /* 0x8C */
    StgPos pos_draw;  /* 0xAC */
    u8 padB4[0x18];   /* 0xB4 (StgRec fB4 ... fC8) */
    St19Route route;  /* 0xCC */
} St19RouteRec;
PS1_LAYOUT(St19RouteRec, 0xF4);

extern u32 St19_route_actor_handlers[];
/* The state handlers of this table are declared on a bare record pointer (St19_defer_record_10C_free_B320 takes u8 *). */
typedef void StgRawFn(u8 *);

/* Copies pos, fix and rot to pos2, fix2 and rot2 and calls the handler St19_route_actor_handlers[f08]. Then
 * builds the matrix at +0x8C from rot (RotMatrixYXZ, ScaleMatrix with 0x200 on each axis) and
 * copies pos to +0xAC. If f00 has mask 1 calls Hit_queue_test(rec, 1, -1, 0x01000008), and if it
 * has mask 2 calls Shadow_queue_actor(rec, 0x104, 0x200, 1).
 * Kind 0 of the two-entry kind table St19_route_and_facing_actor_subtypes (by f3): the route actor's per-frame wrapper (its f08 table starts with Stg_route_actor_init). */
void Stg_route_actor_run(StgFx *h) {
    s32 scale[3];
    MATRIX *m;

    ((StgMove *)h)->pos2 = ((StgMove *)h)->pos;
    ((StgMove *)h)->fix2 = ((StgMove *)h)->fix;
    ((StgMove *)h)->rot2 = ((StgMove *)h)->rot;
    PS1_FN(StgRawFn, St19_route_actor_handlers[((StgRec *)h)->f08])((u8 *)h);
    m = &((St19RouteRec *)h)->mat;
    RotMatrixYXZ((SVECTOR *)&((StgMove *)h)->rot, m);
    scale[0] = 0x200;
    scale[1] = 0x200;
    scale[2] = 0x200;
    ScaleMatrix(m, (VECTOR *)scale);
    ((St19RouteRec *)h)->pos_draw = ((StgRec *)h)->pos;
    if (((StgRec *)h)->f00 & 1) {
        Hit_queue_test((u8 *)h, 1, -1, 0x01000008);
    }
    if (((StgRec *)h)->f00 & 2) {
        Shadow_queue_actor((u8 *)h, 0x104, 0x200, 1);
    }
}

extern u8 St19_route_and_facing_collision_bounds[];
extern u8 St19_route_and_facing_reach_box[];
void Stg_route_actor_step(u8 *);
/* Setup. Copies pos to +0xAC, zeroes f54, f56, f58, the words at +0x44, +0x48, +0x64 and +0x74
 * and f70, sets f4C = 2, calls Table_lookup_entry_stage(rec, NULL), sets the byte at +0xEC to 1 and the
 * halfword at +0xEA to 0x140. Builds the matrix at +0x8C from the angles at +0x54 (RotMatrixYXZ,
 * ScaleMatrix 0x200 on each axis), sets f6E = 0x400, f78 = St19_route_and_facing_collision_bounds, f10 = St19_route_and_facing_reach_box,
 * f08 = 1, f09 = 0, fB4 = 0x808080, the byte at +0xEE to 0xF and +0xEF..+0xF2 to 0, then
 * calls Stg_route_actor_step.
 * Slot 0 of the route actor's four-entry f08 table St19_route_actor_handlers; its f09 mode table runs Stg_route_aim_point and the other route modes. */
void Stg_route_actor_init(u8 *h) {
    StgRec *r = (StgRec *)h;
    s32 scale[3];

    ((St19RouteRec *)r)->pos_draw = r->pos;
    r->rot_x = 0;
    r->f56 = 0;
    r->rot_z = 0;
    STG_SET_HALF_PAIR(r->vel_x, r->vel_y, 0, 0);
    STG_SET_HALF_PAIR(r->vel_z, r->f4A, 0, 0);
    STG_SET_HALF_PAIR(r->f64, r->f66, 0, 0);
    STG_SET_BYTE_QUAD(r->f70, r->f71, r->f72, r->f73, 0, 0, 0, 0);
    STG_SET_BYTE_QUAD(r->f74, r->f75, r->f76, r->f77, 0, 0, 0, 0);
    r->accel_x = 2;
    Table_lookup_entry_stage((u8 *)r, NULL);
    ((St19RouteRec *)r)->route.point = 1;
    ((St19RouteRec *)r)->route.speed_max = 0x140;
    RotMatrixYXZ((SVECTOR *)&((StgMove *)r)->rot, &((St19RouteRec *)r)->mat);
    scale[0] = 0x200;
    scale[1] = 0x200;
    scale[2] = 0x200;
    ScaleMatrix(&((St19RouteRec *)r)->mat, (VECTOR *)scale);
    r->f6E = 0x400;
    r->f78 = (s32)PS1_A(St19_route_and_facing_collision_bounds);
    r->f10 = (s32)PS1_A(St19_route_and_facing_reach_box);
    r->f08 = 1;
    r->f09 = 0;
    r->fB4 = 0x808080;
    *(u8 *)((u8 *)r + 0xEE) = 0xF; /* PS1-layout */
    *(u8 *)((u8 *)r + 0xEF) = 0; /* PS1-layout */
    ((St19RouteRec *)r)->route.f24 = 0;
    ((St19RouteRec *)r)->route.message_latched = 0;
    ((St19RouteRec *)r)->route.message_index = 0;
    Stg_route_actor_step((u8 *)r);
}

s32 Actor_end_check(u8 *);
void Stg_route_actor_check_links(StgRec *);
extern u32 St19_route_actor_mode_handlers[];
extern u8 St19_route_actor_message_ids[];

/* Per-frame step while f0C is 0. Calls Stg_route_actor_check_links and the handler St19_route_actor_mode_handlers[f09]. When fF0
 * is 0, the player's s16 at +0x6E is below half of the player's fB0 and D_80098A58 lacks mask
 * 0x08000000, plays Moji_start_stage_message(0, 0x15) and sets fF0 = 1. Next the sub-record flag f25 is
 * cleared if non-zero and the player's f71 is not negative. While the player's f71 is negative,
 * f25 is 0 and D_80098A58 lacks mask 0x08000000, plays Moji_start_stage_message(0, St19_route_actor_message_ids[f26]), sets
 * f25 = 1 and adds 1 to f26 unless it is 2. When the player's f184 holds this record's address
 * it is cleared and, if D_80098A58 lacks mask 0x08000000, the player's fBD gets mask 0x40,
 * Actor_end_check and Moji_start_stage_message(0, 0x13) run and f08 = 3, f09 = 0.
 * Slot 1 of the route actor's f08 table St19_route_actor_handlers: runs the f09 route mode and requests its messages from the player's state. */
void Stg_route_actor_step(u8 *h) {
    StgRec *r = (StgRec *)h;
    St19Route *sub = &((St19RouteRec *)r)->route;
    PL_WORK *pl = (PL_WORK *)Player_work;
    u8 cnt; /* matching form: a byte local for f26 (u32 or s32: 4 differing lines, 456 -> 452 B) */

    if (r->f0C == 0) {
        Stg_route_actor_check_links(r);
        PS1_FN(StgFn, St19_route_actor_mode_handlers[r->f09])(r);
        if ((u8)r->fF0 == 0 && pl->life < pl->life_max / 2 && !(D_80098A58 & 0x08000000)) {
            Moji_start_stage_message(0, 0x15);
            *(u8 *)&r->fF0 = 1;
        }
        /* matching form: pl->f71 read in both tests below (one cached local: 11 differing lines, 456 -> 444 B) */
        if (sub->message_latched != 0) {
            if (pl->f71 >= 0) {
                sub->message_latched = 0;
            }
        }
        if (pl->f71 < 0) {
            if (sub->message_latched == 0 && !(D_80098A58 & 0x08000000)) {
                /* matching form: sub->f26 read again after the call (one cached local: 57 differing lines, 456 -> 472 B) */
                Moji_start_stage_message(0, St19_route_actor_message_ids[sub->message_index]);
                cnt = sub->message_index;
                sub->message_latched = 1;
                if (cnt != 2) {
                    sub->message_index = cnt + 1;
                }
            }
        }
        if (pl->f184 == PS1_A(r)) {
            pl->f184 = 0;
            if (!(D_80098A58 & 0x08000000)) {
                pl->fBD |= 0x40;
                Actor_end_check((u8 *)pl);
                Moji_start_stage_message(0, 0x13);
                r->f08 = 3;
                r->f09 = 0;
            }
        }
    }
}

/* Hands the record `rec` back to the 32-slot actor pool at Pool_class60_records (0x10C bytes a slot): one call of Pool_defer_class60_free, which marks its slot for deferred release (a pending bit, masked by the in-use word) and clears its first byte; Pool_flush_pending_frees frees the slot later. */
void St19_defer_record_10C_free_B320(u8 *rec) {
    Pool_defer_class60_free(rec);
}

extern s16 D_800C3560[];
extern s16 D_800C3562[];
extern s16 D_800C3564[];
extern s16 D_800C356A[];
extern u8 D_800C3571;
extern s8 D_800C356C;
extern s8 D_800C356D[];
extern u8 D_800C3570;
void Actor_work_clear(u8 *);
/* Drives the sequence state D_800C356C (with Fade_start_task(0xA)) while mask 0x08000000 of D_80098A58 is
 * clear, and releases the player (Actor_work_clear) when the sequence is done.
 * The same function as st05's Stg_route_actor_request_stage_change (identical asm: tools/families.py). */
void Stg_route_actor_request_stage_change(u8 *h) {
    if (!(D_80098A58 & 0x08000000)) {
        if (((StgRec *)h)->f09 == 0) {
            Fade_start_task(0xA);
            ((StgRec *)h)->f09 = ((StgRec *)h)->f09 + 1;
            return;
        }
        if (((StgRec *)h)->f09 == 1) {
            D_800C356C = 1;
            Stage_request_stage = 3;
            Stage_request_entry = 1;
            D_800C356D[0] = 0;
            D_800C3560[0] = -0xCA0;
            D_800C3562[0] = -1;
            D_800C3564[0] = 0x600;
            D_800C356A[0] = 0xC00;
            D_800C3571 = 0xFF;
            D_800C3570 = 2;
            D_800C1B89[0] = 3;
            D_800C1B8A[0] = 1;
            ((StgRec *)h)->f09 = ((StgRec *)h)->f09 + 1;
            return;
        }
        if ((D_800C356C == 2) && (Fade_timer == 0)) {
            D_800C356C += 1;
            Actor_work_clear(Player_work);
        }
    }
}

s32 Bearing_between_svec(SVECTOR *a, SVECTOR *b);
extern u8 St19_route_points[];
/* Sets f56 to Bearing_between_svec of pos and the point St19_route_points[idx] (8 bytes each, idx the byte at
 * +0xEC), masked with 0xFFF, and the byte at +9 to 1. The words at +0xDC and +0xE0 both get
 * Math_distance_3s16_rec of the points idx - 1 and idx.
 * Slot 0 of the route actor's mode table St19_route_actor_mode_handlers (indexed by f09; slot 2 Stg_route_turn_advance). */
void Stg_route_aim_point(StgRec *r) {
    s32 off;
    s32 val;

    r->f56 = Bearing_between_svec((SVECTOR *)&r->pos, (SVECTOR *)(St19_route_points + ((St19RouteRec *)r)->route.point * 8)) & 0xFFF;
    r->f09 = 1;
    off = ((St19RouteRec *)r)->route.point * 8;
    val = Math_distance_3s16_rec(St19_route_points + off - 8, St19_route_points + off);
    ((St19RouteRec *)r)->route.dist = val;
    ((St19RouteRec *)r)->route.prev_dist = val;
}

void Stg_route_actor_hit_on_contact(StgMove *rec);
/* Waypoint follower. When f44 differs from the halfword at +0xEA, adds f4C to f44. Then runs
 * Actor_move_by_heading(rec, f44, 0, 0) and Stg_route_actor_hit_on_contact, copies the word at +0xDC to +0xE0 and sets
 * +0xDC from Math_distance_3s16_rec(pos, St19_route_points[idx]). When the old +0xE0 value is below the new
 * one, adds 1 to the byte at +0xEC. At 0xD it sets the byte at +9 to 3 and f4C to 0x200, plays
 * sound 0x180 and returns. Otherwise it sets the byte at +9 to 2, the halfword at +0xE4 to the
 * Bearing_between_svec angle to the next point (& 0xFFF), the halfword at +0xE6 to the absolute
 * difference from f56 (& 0xFFF, replaced by 0x1000 minus it when 0x800 or more) and the halfword
 * at +0xE8 to half of that.
 * Slot 1 of the route actor's mode table St19_route_actor_mode_handlers (indexed by f09; slot 2 Stg_route_turn_advance). */
void Stg_route_walk_to_point(StgRec *r) {
    s32 ang;
    /* NEEDED (formlint): local `spd`: s16 -> s32: 12 differing lines. */
    s16 spd;
    s32 adiff;
    s32 dist;
    s32 diff;
    u8 *here;
    /* NEEDED (formlint): local `idx`: u8 -> u32: 6 differing lines, size 352 -> 348 B. */
    /* NEEDED (formlint): local `idx`: u8 -> s32: 6 differing lines, size 352 -> 348 B. */
    u8 idx;

    spd = r->vel_x;
    if (spd != ((St19RouteRec *)r)->route.speed_max) {
        r->vel_x = spd + (u16) r->accel_x;
    }
    Actor_move_by_heading((u8 *)r, (s32) r->vel_x, 0, 0);
    Stg_route_actor_hit_on_contact((StgMove *) r);
    here = (u8 *)&r->pos;
    ((St19RouteRec *)r)->route.prev_dist = ((St19RouteRec *)r)->route.dist;
    dist = Math_distance_3s16_rec(here, St19_route_points + ((St19RouteRec *)r)->route.point * 8);
    ((St19RouteRec *)r)->route.dist = dist;
    if (((St19RouteRec *)r)->route.prev_dist < dist) {
        idx = ((St19RouteRec *)r)->route.point + 1;
        ((St19RouteRec *)r)->route.point = idx;
        if (idx == 0xD) {
            r->f09 = 3;
            r->accel_x = 0x200;
            Sound_queue_command_at(0x180, (StgPos *) here);
            return;
        }
        r->f09 = 2;
        ang = Bearing_between_svec((SVECTOR *) here, (SVECTOR *) (St19_route_points + ((St19RouteRec *)r)->route.point * 8)) & 0xFFF;
        ((St19RouteRec *)r)->route.heading = ang;
        diff = r->f56 - ang;
        adiff = (diff < 0 ? -diff : diff) & 0xFFF;
        ((St19RouteRec *)r)->route.turn_angle = adiff;
        if (adiff >= 0x800) {
            ((St19RouteRec *)r)->route.turn_angle = 0x1000 - adiff;
        }
        ((St19RouteRec *)r)->route.half_turn_angle = (s16) (u16) ((St19RouteRec *)r)->route.turn_angle / 2;
    }
}

void Stg_route_point_event(StgRec *obj);

/* Turns f56 by 0x14 per call toward the route heading (the shorter way round: a gap of 0x800 or more flips the direction); once it
 * passes or reaches the heading it snaps to it, sets f09 = 3 and calls Stg_route_point_event. Then f44 -= f4C or += f4C (by f1A vs f1C),
 * Actor_move_by_heading, Stg_route_actor_hit_on_contact and the new heading from Bearing_between_svec against route point St19_route_points[point]. */
void Stg_route_turn_advance(StgRec *rec) {
    St19Route *route = &((St19RouteRec *)rec)->route;
    s32 diff;

    diff = rec->f56 - route->heading;
    if (abs(diff) >= 0x800) {
        if (route->heading < rec->f56) {
            rec->f56 = (rec->f56 + 0x14) & 0xFFF;
            if (abs(rec->f56 - route->heading) < 0x800 && rec->f56 >= route->heading) {
                rec->f56 = route->heading;
                rec->f09 = 3;
                Stg_route_point_event(rec);
            }
        } else {
            rec->f56 = (rec->f56 - 0x14) & 0xFFF;
            if (abs(rec->f56 - route->heading) < 0x800 && rec->f56 <= route->heading) {
                rec->f56 = route->heading;
                rec->f09 = 3;
                Stg_route_point_event(rec);
            }
        }
    } else if (route->heading < rec->f56) {
        rec->f56 = (rec->f56 - 0x14) & 0xFFF;
        if (rec->f56 <= route->heading) {
            rec->f56 = route->heading;
            rec->f09 = 3;
            Stg_route_point_event(rec);
        }
    } else {
        rec->f56 = (rec->f56 + 0x14) & 0xFFF;
        if (rec->f56 >= route->heading) {
            rec->f56 = route->heading;
            rec->f09 = 3;
            Stg_route_point_event(rec);
        }
    }
    /* NEEDED (formlint): caching the f4C speed step across the two branches changes 7 lines, 424 to 420 bytes. */
    if (route->turn_angle > route->half_turn_angle) {
        rec->vel_x = rec->vel_x - rec->accel_x;
    } else {
        rec->vel_x = rec->vel_x + rec->accel_x;
    }
    Actor_move_by_heading((u8 *)rec, rec->vel_x, 0, 0);
    Stg_route_actor_hit_on_contact((StgMove *)rec);
    route->heading = Bearing_between_svec((SVECTOR *)&rec->pos, (SVECTOR *)(St19_route_points + route->point * 8)) & 0xFFF;
}
