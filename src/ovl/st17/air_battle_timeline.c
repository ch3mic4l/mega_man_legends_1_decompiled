#include "common.h"
#include "psyq/libgte.h"
#include "psyq/libgpu.h"
#include "ps1ptr.h"
#include "ovl/stgrec.h"
#include "objhdr.h"
#include "stgqueue.h"
#include "stgspawn.h"
#include "actoranim.h"
#include "plwork.h"
#include "cdqueue.h"
#include "memmap.h"
#include "ovl/stganim.h"
#include "stgreq_ids.h"
extern u8 St17_scene_06_cue_3_spawn_record[];
extern u8 St17_scene_06_cue_2_spawn_record[];
extern u8 St17_scene_03_cue_3_spawn_record[];
void Actor_pose_build_yxz(u8 *rec);
void St17_step_cursor_effect_group(u8 *record_bytes);
void St17_dispatch_particle(StgRec *);
void Stg_particle_emitter_step(StgRec *);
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
void Stg_particle_start(StgRec *obj);
void St17_defer_record_48_free_532C(StgRec *rec);
extern u32 St17_particle_states[];
void Stg_particle_emitter_run(ObjHdr *h);
extern u32 St17_effect_row_kinds[];
void St17_effect_rows_run(ObjHdr *h);
extern u32 St17_first_script_cursor_scripts[];
void Stg_start_first_script_cursor(void *unused_owner, StgInitA *cursor, s32 script_index);
extern u32 St17_second_script_cursor_scripts[];
void Stg_start_second_script_cursor(void *unused_owner, StgInitB *cursor, s32 script_index);
extern u32 St17_first_script_cursor_scripts_b[];
void Stg_start_first_script_cursor_b(void *unused_owner, StgInitA *cursor, s32 script_index);
extern u32 St17_second_script_cursor_scripts_b[];
void Stg_start_second_script_cursor_b(void *unused_owner, StgInitB *cursor, s32 script_index);
extern u32 St17_first_script_cursor_scripts_c[];
void Stg_start_first_script_cursor_c(void *unused_owner, StgInitA *cursor, s32 script_index);
extern u32 St17_second_script_cursor_scripts_c[];
void Stg_start_second_script_cursor_c(void *unused_owner, StgInitB *cursor, s32 script_index);
extern u32 St17_first_script_cursor_scripts_d[];
void Stg_start_first_script_cursor_d(void *unused_owner, StgInitA *cursor, s32 script_index);
extern u32 St17_second_script_cursor_scripts_d[];
void Stg_start_second_script_cursor_d(void *unused_owner, StgInitB *cursor, s32 script_index);
extern u32 St17_first_script_cursor_scripts_e[];
void Stg_start_first_script_cursor_e(void *unused_owner, StgInitA *cursor, s32 script_index);
extern u32 St17_second_script_cursor_scripts_e[];
void Stg_start_second_script_cursor_e(void *unused_owner, StgInitB *cursor, s32 script_index);
extern u32 St17_first_script_cursor_scripts_f[];
void Stg_start_first_script_cursor_f(void *unused_0, StgInitA *cursor, s32 script_index);
extern u32 St17_second_script_cursor_scripts_f[];
void Stg_start_second_script_cursor_f(void *unused_0, StgInitB *cursor, s32 script_index);
extern u32 St17_group_orbit_actor_states[];
void St17_dispatch_group_orbit_actor(ObjHdr *hdr);
extern u32 St17_orbit_approach_states[];
void Stg_dispatch_state(StgRec *obj);
extern u32 St17_orbit_vertical_states[];
void Stg_dispatch_state_b(StgRec *obj);
void St17_step_cursor_effect_group_and_anim(StgRec *h);
void St17_descender_tick_anim_pose_yxz(StgRec *h, s32 *unused_1);
extern u32 St17_homing_shot_states[];
void Stg_dispatch_homing_shot_state(ObjHdr *hdr);
void Stg_idle_homing_shot_2(StgRec *unused_0);
void Stg_play_sound_144_at_pos(StgRec *obj);
void Stg_homing_shot_launch_sound_141(StgRec *obj);
void Stg_idle_homing_shot_sound_0(StgRec *unused_0);
void Stg_homing_shot_delayed_sound_142(StgRec *obj);
void St17_spawn_kind5_effect_at_pos_03F4(StgRec *obj);
void St17_spawn_kind5_effect_at_pos_0414(StgRec *obj);
extern u32 St17_sprite_drop_states[];
void Stg_sprite_drop_run(ObjHdr *h);
void Stg_sprite_drop_set_end_fx_kind7(StgRec *obj, StgFx *fx);
void Stg_sprite_drop_set_end_fx_kind3(StgRec *obj, StgFx *fx);
extern u32 St17_homing_orb_handlers[];
void St17_dispatch_homing_orb(ObjHdr *hdr);
extern u32 St17_spark_emission_kinds[];
void Stg_dispatch_subtype(ObjHdr *h);
extern u32 St17_flash_and_sphere_kinds[];
void Stg_dispatch_subtype_b(ObjHdr *h);
extern u32 St17_screen_flash_states[];
void St17_dispatch_screen_flash(StgFx *hdr);
void St17_wait_for_screen_flash(StgRec *effect);
extern u32 St17_timed_sphere_states[];
void St17_dispatch_timed_sphere_effect(StgFx *hdr);
extern u32 St17_anim_handlers[];
void Stg_anim_run(ObjHdr *hdr);
s32 Stg_anim_advance(StgAnim *a);
void Stg_anim_palette_step(StgAnim *);
void Stg_anim_update(StgRec *obj);
void func_80114D30(void);
extern u32 St17_entry_variant_states[];
void St17_dispatch_entry_variant(ObjHdr *hdr);
extern u32 St17_air_battle_subtypes[];
void Stg_dispatch_subtype_c(StgRec *h);
void St17_defer_record_24_free_5014(StgRec *rec);
void Cd_enqueue_2(s32, s32, s32);
void Sound_queue_command(u16 id, s32 word_a, s32 word_b);
void Sce_flag_set(u32);
void Moji_stop_slot(s32);
void Hud_row_remove_object(void *);
void Hud_row5_clear(void);
s32 Actor_end_check(u8 *);
void Fade_start_task(u32);
void St17_step_air_battle_hp_messages(StgRec *r);
s32 Stg_health_bar_lock_if_alive(void);
s32 Moji_start_stage_message(s32, s32);
extern u32 D_80098A58;
extern s16 Fade_timer;
extern u8 D_80098788;
extern u32 St17_air_battle_pod_record_ptr;
void Sound_request_mix_fade(u8 directions);
void St17_spawn_air_battle_formation(StgRec *battle);
void St17_step_air_battle_lead_in(StgRec *);
s32 St17_update_air_battle_remaining_targets(StgRec *battle);

/* Starts the air battle and runs its lead-in and active phases.
 * On the exit path, restores the player's kind and clears the controller
 * state after setting scene event 0x605. */
void St17_step_air_battle_605(StgFx *header) {
    StgRec *battle = (StgRec *)header;
    PL_WORK *player = (PL_WORK *)Player_work;

    switch (battle->f09) {
    case 0:
        Fade_start_task(1);
        Sound_queue_command(0x181, 0, 0);
        St17_spawn_air_battle_formation(battle);
        battle->f0D = 0;
        battle->f0C = 0;
        battle->f09 += 1;
        break;
    case 1:
        if (Fade_timer == 0) {
            battle->f0E = 0;
            battle->f0F = 5;
            battle->f1C = 0;
            battle->state = 0;
            battle->f0B = 0;
            battle->f09 += 1;
        }
        break;
    case 2:
        St17_step_air_battle_lead_in(battle);
        break;
    case 3:
        St17_step_air_battle_hp_messages(battle);
        if (battle->f0C != battle->f0D) {
            if (St17_update_air_battle_remaining_targets(battle) != 0) {
                if (Stg_health_bar_lock_if_alive() != 0) {
                    battle->f09 += 1;
                } else {
                    battle->f08 = 2;
                    battle->f09 = 0;
                    battle->state = 0;
                }
            }
        }
        battle->f0D = battle->f0C;
        break;
    case 4:
        battle->f1C += 1;
        if (battle->f1C == 0x78) {
            player->fBD |= 0x40;
            battle->f09 += 1;
        }
        break;
    case 5:
        Sound_request_mix_fade(0x10);
        Fade_start_task(9);
        Sound_queue_command(0x182, 0, 0);
        Sound_queue_command(0x184, 0, 0);
        battle->f09 += 1;
        break;
    case 6:
        if ((Fade_timer == 0) && (D_80098788 == 0) && (Actor_end_check((u8 *)player) != 0)) {
            player->kind = 3;
            player->f09 = 0;
            battle->f09 += 1;
        }
        break;
    case 7:
        if (D_80098A58 & 0x800000) {
            Moji_stop_slot(4);
            Cd_enqueue_2(0, 1, 0);
        }
        Hud_row5_clear();
        player->carry = 0;
        player->f00 &= 0xFE;
        Sce_flag_set(0x605);
        battle->f08 = 3;
        battle->f09 = 0;
        battle->state = 0;
        battle->f0B = 0;
        break;
    }
}

void Screen_fx_stop(s32 slot);

/* Runs air-battle variant 1, waits for the linked record and restores the player.
 * Completes by cleaning up the linked record and setting scene event 0x606. */
void St17_step_air_battle_606(StgFx *header) {
    StgRec *battle = (StgRec *)header;
    PL_WORK *player = (PL_WORK *)Player_work;

    switch (battle->f09) {
    case 0:
        Sound_queue_command(0x13, 0, 0);
        Sound_queue_command(0x181, 0, 0);
        Sound_queue_command(0x183, 0, 0);
        Fade_start_task(1);
        battle->f1C = 0;
        battle->f09 += 1;
        return;
    case 1:
        if (Fade_timer == 0) {
            player->fBD = player->fBD & 0xBF;
            Moji_start_stage_message(4, 5);
            battle->f0B = 0;
            battle->f09 += 1;
        }
        return;
    case 2:
        St17_step_air_battle_hp_messages(battle);
        if (PS1_P(StgRec, St17_air_battle_pod_record_ptr)->f0C == 1) {
            if (Stg_health_bar_lock_if_alive() != 0) {
                battle->f09 += 1;
                return;
            }
            battle->f08 = 2;
            battle->f09 = 0;
            battle->state = 0;
        }
        return;
    case 3:
        if (battle->f1C == 0) {
            Moji_start_stage_message(0, 3);
            Sound_request_mix_fade(0x10);
        } else if (battle->f1C == 0x78) {
            player->fBD = player->fBD | 0x40;
            battle->f09 += 1;
        }
        battle->f1C += 1;
        return;
    case 4:
        Fade_start_task(9);
        Sound_queue_command(0x182, 0, 0);
        Sound_queue_command(0x184, 0, 0);
        battle->f09 += 1;
        return;
    case 5:
        if ((Fade_timer == 0) && (D_80098788 == 0) && (Actor_end_check((u8 *)player) != 0)) {
            if (D_80098A58 & 0x08000000) {
                Moji_stop_slot(0);
                Screen_fx_stop(-1);
            }
            player->kind = 3;
            player->f09 = 0;
            battle->f09 += 1;
        }
        return;
    case 6:
        if (D_80098A58 & 0x800000) {
            Moji_stop_slot(4);
            Cd_enqueue_2(0, 1, 0);
        }
        Hud_row5_clear();
        Hud_row_remove_object(PS1_P(void, St17_air_battle_pod_record_ptr));
        player->carry = 0;
        player->f00 &= 0xFE;
        Sce_flag_set(0x606);
        battle->f08 = 3;
        battle->f09 = 0;
        battle->state = 0;
        battle->f0B = 0;
        return;
    }
}


/* Runs air-battle variant 2 and waits for the linked record and battle completion.
 * Restores the player, cleans up the linked record and sets scene event 0x607. */
void St17_step_air_battle_607(StgFx *header) {
    StgRec *battle = (StgRec *)header;
    PL_WORK *player = (PL_WORK *)Player_work;

    switch (battle->f09) {
    case 0:
        Sound_queue_command(0x14, 0, 0);
        Sound_queue_command(0x181, 0, 0);
        Fade_start_task(1);
        battle->f09 += 1;
        return;
    case 1:
        if (Fade_timer == 0) {
            player->fBD = player->fBD & 0xBF;
            Moji_start_stage_message(4, 0xC);
            battle->f0B = 0;
            battle->f09 += 1;
        }
        return;
    case 2:
        St17_step_air_battle_hp_messages(battle);
        if (PS1_P(StgRec, St17_air_battle_pod_record_ptr)->f0C == 1) {
            if (Stg_health_bar_lock_if_alive() != 0) {
                player->fBD = player->fBD | 0x40;
                battle->f09 += 1;
                return;
            }
            battle->f08 = 2;
            battle->f09 = 0;
            battle->state = 0;
        }
        return;
    case 3:
        Fade_start_task(9);
        Sound_queue_command(0x182, 0, 0);
        battle->f09 += 1;
        return;
    case 4:
        if ((Fade_timer == 0) && (D_80098788 == 0) && (Actor_end_check((u8 *)player) != 0)) {
            player->kind = 3;
            player->f09 = 0;
            battle->f09 += 1;
        }
        return;
    case 5:
        if (D_80098A58 & 0x800000) {
            Moji_stop_slot(4);
            Cd_enqueue_2(0, 1, 0);
        }
        Hud_row5_clear();
        Hud_row_remove_object(PS1_P(void, St17_air_battle_pod_record_ptr));
        player->carry = 0;
        player->f00 &= 0xFE;
        Sce_flag_set(0x607);
        battle->f08 = 3;
        battle->f09 = 0;
        battle->state = 0;
        battle->f0B = 0;
        return;
    }
}

u8 *Pool_take_class20_actor(void);
u8 *Pool_take_class40_actor(void);
void Hud_row_take(u8 *, s32, s32, s32, s32);
void Hud_row5_setup(s16, s16, u8);
extern u16 D_800C1B6E;
extern s16 D_800C1B6C;
extern u32 D_80098844;
extern u32 St17_air_battle_pool_record_ptr;
extern u32 St17_air_battle_camera_record_ptr;

/* On player entry to the air battle, link a pool record to the controller and
 * reset or replenish D_800C1B6C up to the limit from the D_80098844 tables.
 * Even if the pool is full, set up HUD row 5 and request a camera record for
 * owner->f03 == 0 or a pod with its own HUD row otherwise. */
/* FAKEMATCH(F1, parked-const, edited body): one-statement loop around the initial Y assignment (2026-11-18), header, Y and Z constants held in locals (refused 2026-11-01). */
void Stg_spawn_linked_records(StgRec *owner) {
    StgRec *pool_rec;
    u16 *level;
    StgRec *cam;
    StgRec *pod;
    s32 header_flag_or_z;
    s32 initial_y;

    D_800C1B6E = PS1_P(u8, PS1_P(u32, D_80098844)[0x28 / 4])[8] << 5;
    pool_rec = (StgRec *)Pool_take_class20_actor();
    if (pool_rec != NULL) {
        header_flag_or_z = 1;
        pool_rec->f00 = header_flag_or_z;
        pool_rec->f02 = 0xA;
        pool_rec->f04 = header_flag_or_z;
        pool_rec->f03 = owner->f03;
        pool_rec->pos.x = 0;
        do { initial_y = -0x400; } while (0);
        pool_rec->pos.y = initial_y;
        header_flag_or_z = 0;
        pool_rec->pos.z = header_flag_or_z;
        pool_rec->rot_z = 0;
        pool_rec->f56 = 0;
        pool_rec->rot_x = 0;
        pool_rec->vel_z = 0;
        pool_rec->vel_y = 0;
        pool_rec->vel_x = 0;
        pool_rec->f1C = (u32)(s32)pool_rec->pos.x << 16;
        pool_rec->f20 = (u32)(s32)pool_rec->pos.y << 16;
        pool_rec->f24 = (u32)(s32)pool_rec->pos.z << 16;
        ((StgMove *)pool_rec)->pos2 = ((StgMove *)pool_rec)->pos;
        ((StgMove *)pool_rec)->fix2 = ((StgMove *)pool_rec)->fix;
        ((StgMove *)pool_rec)->rot2 = ((StgMove *)pool_rec)->rot;
        STG_SET_HALF_PAIR_WORD(pool_rec->f328, pool_rec->f32A, PS1_A(owner));
        if (pool_rec->f03 == 0) {
            D_800C1B6C = D_800C1B6E;
            pool_rec->anim_id = 0;
            pool_rec->prev_anim_id = 0xFF;
            pool_rec->f0C = 0;
        } else {
            level = (u16 *)&D_800C1B6C;
            *level = *level + (PS1_P(u8, PS1_P(u32, D_80098844)[0x28 / 4])[0xB] << 5);
            if ((s16)*level > (s16)D_800C1B6E) {
                *level = D_800C1B6E;
            }
            pool_rec->anim_id = 1;
            pool_rec->prev_anim_id = 0xFF;
            pool_rec->f0C = 0x2E;
        }
        St17_air_battle_pool_record_ptr = PS1_A(pool_rec);
    }
    Hud_row5_setup(0, 0, PS1_P(u8, PS1_P(u32, D_80098844)[0x28 / 4])[0xA]);
    if (owner->f03 == 0) {
        cam = (StgRec *)Pool_take_class20_actor();
        if (cam != NULL) {
            cam->pos.x = 0;
            cam->f00 = 1;
            cam->f02 = 0x66;
            cam->pos.y = -0xC00;
            cam->pos.z = 0x3070;
            cam->f03 = 0;
            cam->rot_z = 0;
            cam->f56 = 0;
            cam->rot_x = 0;
            cam->vel_z = 0;
            cam->vel_y = 0;
            cam->vel_x = 0;
            cam->f1C = (u32)(s32)cam->pos.x << 16;
            cam->f20 = (u32)(s32)cam->pos.y << 16;
            cam->f24 = (u32)(s32)cam->pos.z << 16;
            ((StgMove *)cam)->pos2 = ((StgMove *)cam)->pos;
            ((StgMove *)cam)->fix2 = ((StgMove *)cam)->fix;
            ((StgMove *)cam)->rot2 = ((StgMove *)cam)->rot;
            cam->f0C = 5;
            St17_air_battle_camera_record_ptr = PS1_A(cam);
        }
    } else {
        pod = (StgRec *)Pool_take_class40_actor();
        if (pod != NULL) {
            pod->f00 = 1;
            if (owner->f03 == 1) {
                pod->f02 = 0x12;
                pod->pos.y = -0x1A00;
                pod->f03 = 1;
                pod->pos.x = 0;
                pod->pos.z = 0x600;
                pod->f56 = 0;
                pod->fB0 = 0;
                pod->f6E = 0;
                Hud_row_take((u8 *)pod, 0, 0, 0x60, 0x2C004000);
            } else {
                pod->f02 = 0xF;
                pod->pos.y = -0x800;
                pod->pos.z = 0x800;
                pod->f03 = 0;
                pod->pos.x = 0;
                pod->f56 = 0x400;
                pod->fB0 = 0;
                pod->f6E = 0;
                Hud_row_take((u8 *)pod, 0, 0, 0x50, 0x2C004080);
            }
            pod->f04 = 0;
            pod->rot_z = 0;
            pod->rot_x = 0;
            pod->vel_z = 0;
            pod->vel_y = 0;
            pod->vel_x = 0;
            pod->f1C = (u32)(s32)pod->pos.x << 16;
            pod->f20 = (u32)(s32)pod->pos.y << 16;
            pod->f24 = (u32)(s32)pod->pos.z << 16;
            ((StgMove *)pod)->pos2 = ((StgMove *)pod)->pos;
            ((StgMove *)pod)->fix2 = ((StgMove *)pod)->fix;
            ((StgMove *)pod)->rot2 = ((StgMove *)pod)->rot;
            if (pod->f02 == 0x12) {
                /* St17_group_12_dispatch_f03_variant passes this owner slot to the pod handler. */
                *(u32 *)((u8 *)pod + 0x3C0) = PS1_A(owner); /* PS1-layout */
            }
            St17_air_battle_pod_record_ptr = PS1_A(pod);
        }
    }
}

extern u32 St17_air_battle_formation_actors[];

/* Controller link in the class 0x20 target slot (0x3C0 bytes). */
typedef struct {
    u8 prefix[0x308];
    u32 battle;
} St17AirBattleTargetLink;
PS1_LAYOUT(St17AirBattleTargetLink, 0x30C);
STATIC_ASSERT(STG_OFF(St17AirBattleTargetLink, battle) == 0x308, st17_battle_target_link);

/* Allocates the five air-battle targets, links them to the controller
 * and places the available slots in the opening formation. */
void St17_spawn_air_battle_formation(StgRec *battle) {
    StgRec *target;
    s8 slot; /* The original sign-extends slot with sll/sra by 24. Widening it changes 43 linked lines (348 to 328 B). */

    slot = 0;
    do {
        target = (StgRec *)Pool_take_class20_actor();
        if (target != NULL) {
            target->f00 = 1;
            target->f02 = 0x32;
            target->f04 = 3;
            target->f0E = 5;
            target->f03 = 0;
            target->f0C = slot;
            target->f0D = slot;
            target->f0F = 0;
            switch (slot) {
            case 3:
                target->pos.x = -0x400;
                target->pos.z = 0x2600;
                break;
            case 1:
                target->pos.x = -0x200;
                target->pos.z = 0x2300;
                break;
            case 0:
                target->pos.x = 0;
                target->pos.z = 0x2000;
                break;
            case 2:
                target->pos.x = 0x200;
                target->pos.z = 0x2300;
                break;
            case 4:
                target->pos.x = 0x400;
                target->pos.z = 0x2600;
                break;
            }
            target->pos.y = -0x880;
            target->rot_z = 0;
            target->f56 = 0;
            target->rot_x = 0;
            ((St17AirBattleTargetLink *)target)->battle = PS1_A(battle);
            target->f1C = (u32)(s32)target->pos.x << 16;
            target->f20 = (u32)(s32)target->pos.y << 16;
            target->f24 = (u32)(s32)target->pos.z << 16;
            St17_air_battle_formation_actors[slot] = PS1_A(target);
        }
        slot += 1;
    } while (slot < 5);
}

void Sound_key_off_voice(s16 voice);
extern u16 D_800C0F96[];
s32 Scene_check_skip_request(void);
void Actor_work_clear(u8 *);

/* Entry check: when state < 3 and Scene_check_skip_request() is nonzero, it runs Sound_key_off_voice(0x11), edits
 * the St17_air_battle_pool_record_ptr record and sets state = 3, f0E = 1. Then a switch on state. Cases 0, 1, 2 and 4
 * count f1C up and act at fixed counts: case 0 steps state at 40, case 1 (it sets D_800C0F96[0] to
 * the OR of three PL_WORK halfwords) at 0x6C, case 2 sets state = 6 at 0x140, case 4 steps state
 * at 0xF. Cases 3 and 5 wait for Fade_timer == 0, case 7 for mask 0x08000000 of D_80098A58 to
 * clear; case 8 calls Actor_work_clear(Player_work), clears f1C and state and does f09++. */
/* Step the air-battle lead-in before the active controller phase.
 * Run the timed cues, wait for the CD conditions and advance the scene. */
void St17_step_air_battle_lead_in(StgRec *scene) {
    PL_WORK *player = (PL_WORK *)Player_work;
    /* one counter local per case: a shared one takes other registers (the compare constant is loaded before the add) */
    s32 intro_frame;
    s32 input_frame;
    s32 cue_frame;
    s32 settle_frame;

    if ((scene->state < 3U) && (Scene_check_skip_request() != 0)) {
        if (D_80098A58 & 0x08000000) {
            Moji_stop_slot(0);
            Cd_enqueue_2(0, 1, 0);
        }
        Sound_key_off_voice(0x11);
        PS1_P(StgRec, St17_air_battle_pool_record_ptr)->anim_id = 1;
        PS1_P(StgRec, St17_air_battle_pool_record_ptr)->prev_anim_id = 0xFF;
        PS1_P(StgRec, St17_air_battle_pool_record_ptr)->f0C = 0x2E;
        Fade_start_task(9);
        scene->f0E = 1;
        scene->state = 3;
    }
    switch (scene->state) {
    case 0:
        D_800C0F96[0] = 0;
        intro_frame = scene->f1C + 1;
        scene->f1C = intro_frame;
        if (intro_frame == 6) {
            Moji_start_stage_message(0, 1);
            return;
        }
        if (intro_frame == 10) {
            Sound_queue_command(0x19E, 0, 0);
            return;
        }
        if (intro_frame == 40) {
            scene->state += 1;
        }
        return;
    case 1:
        D_800C0F96[0] = player->btn_aim | (player->btn_back | player->btn_snap_turn);
        input_frame = scene->f1C + 1;
        scene->f1C = input_frame;
        if (input_frame == 0x6C) {
            scene->state += 1;
        }
        return;
    case 2:
        D_800C0F96[0] = 0;
        cue_frame = scene->f1C + 1;
        scene->f1C = cue_frame;
        if (cue_frame == 0xA0) {
            Sound_queue_command(0x19F, 0, 0);
            return;
        }
        if (cue_frame == 0xB4) {
            PS1_P(StgRec, St17_air_battle_pool_record_ptr)->anim_id = 1;
            PS1_P(StgRec, St17_air_battle_pool_record_ptr)->prev_anim_id = 0xFF;
            PS1_P(StgRec, St17_air_battle_pool_record_ptr)->f0C = 0;
            return;
        }
        if (cue_frame == 0x140) {
            scene->state = 6;
        }
        return;
    case 3:
        if (Fade_timer == 0) {
            D_800C0F96[0] = 0;
            scene->f1C = 0;
            scene->f0E = 2;
            scene->state += 1;
        }
        return;
    case 4:
        settle_frame = scene->f1C + 1;
        scene->f1C = settle_frame;
        if (settle_frame == 0xF) {
            Fade_start_task(1);
            scene->f1C = 0;
            scene->state += 1;
        }
        return;
    case 5:
        if (Fade_timer == 0) {
            scene->state += 1;
        }
        return;
    case 6:
        if (D_80098A58 & 0x08000000) {
            Moji_stop_slot(0);
            Cd_enqueue_2(0, 1, 0);
        }
        Moji_start_stage_message(0, 0);
        Sound_queue_command(0x182, 0, 0);
        scene->state += 1;
        return;
    case 7:
        if ((D_80098A58 & 0x08000000) == 0) {
            scene->state += 1;
        }
        return;
    case 8:
        Actor_work_clear((u8 *)player);
        Sound_queue_command(0x12, 0, 0);
        Sound_queue_command(0x19F, 0, 0);
        Sound_queue_command(0x181, 0, 0);
        scene->f1C = 0;
        scene->state = 0;
        scene->f09 += 1;
        break;
    }
}


/* Queues an air-battle message when HP crosses the next quarter threshold.
 * Waits for the text flag to clear before choosing the next threshold.
 * At zero HP, resets the substate and advances the battle mode. */
void St17_step_air_battle_hp_messages(StgRec *battle) {
    u16 current_hp = D_800C1B6C;
    s16 max_hp = D_800C1B6E; /* NEEDED: widening changes 55 disassembly lines (440 to 400 bytes). */

    switch (battle->f0B) {
    case 0:
        if ((s16)current_hp > max_hp / 4 * 3) {
            battle->f0B = 1;
        } else if ((s16)current_hp > max_hp / 2) {
            battle->f0B = 2;
        } else if ((s16)current_hp > max_hp / 4) {
            battle->f0B = 3;
        } else {
            battle->f0B = 5;
        }
        break;
    case 1:
        if ((s16)current_hp <= max_hp / 4 * 3) {
            Moji_start_stage_message(4, 0xD);
            battle->f0B = 4;
        }
        break;
    case 2:
        if ((s16)current_hp <= max_hp / 2) {
            Moji_start_stage_message(4, 0xE);
            battle->f0B = 4;
        }
        break;
    case 3:
        if ((s16)current_hp <= max_hp / 4) {
            Moji_start_stage_message(4, 0xF);
            battle->f0B = 4;
        }
        break;
    case 4:
        if (!(D_80098A58 & 0x800000)) {
            battle->f0B = 0;
        }
        break;
    case 5:
        break;
    }
    if (current_hp == 0) {
        battle->f08 = 2;
        battle->f09 = 0;
        battle->state = 0;
    }
}


/* Counts clear bits in the five-target mask. Reassigns the surviving
 * records' formation slots and updates the linked record's count.
 * Signals completion with sound 0x183 when the count reaches zero. */
s32 St17_update_air_battle_remaining_targets(StgRec *battle) {
    s8 slot; /* The loop bound uses sll/sra by 24 to sign-extend the slot. Widening changes 94 lines (568 to 500 B). */
    s8 remaining; /* The switch uses sll/sra by 24 to sign-extend the count. Widening changes 20 lines (568 to 560 B). */
    s32 formation_index;
    s32 defeated_mask;

    slot = 0;
    remaining = 0;
    defeated_mask = battle->f0C;
    do {
        if (!((defeated_mask >> slot) & 1)) {
            remaining += 1;
        }
        slot += 1;
    } while (slot < 5);
    switch (remaining) {
    case 0:
        Sound_queue_command(0x183, 0, 0);
        PS1_P(StgRec, St17_air_battle_camera_record_ptr)->f0C = 0;
        return 1;
    case 1:
        slot = 0;
        do {
            if (!((battle->f0C >> slot) & 1)) {
                u32 *target_slot = &St17_air_battle_formation_actors[slot];
                StgRec *target = PS1_P(StgRec, *target_slot); /* the table entry is reloaded for each store; one pointer compiles differently */
                if (*(s8 *)&target->f0F == 0) {
                    target->f0D = 0;
                    PS1_P(StgRec, *target_slot)->f0E = 1;
                    PS1_P(StgRec, *target_slot)->f0F = 1;
                }
            }
            slot += 1;
        } while (slot < 5);
        battle->f0F = 0;
        break;
    case 2:
        slot = 0;
        formation_index = 0;
        do {
            if (!((battle->f0C >> slot) & 1)) {
                u32 *target_slot = &St17_air_battle_formation_actors[slot];
                StgRec *formation_target = PS1_P(StgRec, *target_slot); /* the table entry is reloaded for each store; one pointer compiles differently */
                if (*(s8 *)&formation_target->f0F == 0) {
                    formation_target->f0D = formation_index;
                    PS1_P(StgRec, *target_slot)->f0E = 2;
                    formation_index += 1;
                    PS1_P(StgRec, *target_slot)->f0F = 1;
                }
            }
            slot += 1;
        } while (slot < 5);
        battle->f0F = 2;
        break;
    default:
        slot = 0;
        formation_index = 0;
        do {
            if (!((battle->f0C >> slot) & 1)) {
                u32 *target_slot = &St17_air_battle_formation_actors[slot];
                PS1_P(StgRec, *target_slot)->f0D = formation_index;
                formation_index += 1;
                PS1_P(StgRec, *target_slot)->f0E = remaining;
            }
            slot += 1;
        } while (slot < 5);
        break;
    }
    PS1_P(StgRec, St17_air_battle_camera_record_ptr)->f0C = remaining;
    return 0;
}

extern u32 D_800C1C84[];
/* When the s16 D_800C1B6C is > 0: the halfword at D_800C1C84 = 0xFFFF and return 1; otherwise
 * return 0. */
s32 Stg_health_bar_lock_if_alive(void) {
    if (D_800C1B6C > 0) {
        *(u16 *)D_800C1C84 = 0xFFFF; /* PS1-layout */
        return 1;
    }
    return 0;
}

extern u32 St17_record_scroll_subtypes[];

/* Calls the handler that the table St17_record_scroll_subtypes holds at index f3, with the record. */
void Stg_dispatch_subtype_d(ObjHdr *h) {
    StgFx *fx = (StgFx *)h;
    PS1_FN(StgFxFn, St17_record_scroll_subtypes[fx->f3])(fx);
}

extern s16 D_800C1C86[];

/* Scroll animation of the 12-byte records at STAGE_IDX + 0x10: the first call sets the counter
 * D_800C1C86[0] to -0x200 and shifts each record back by 0x200; later calls add 0x40 to the counter
 * and to each record, and at 0x200 the records jump back by 0x3C0 and the counter restarts at -0x200. */
void St17_step_record_scroll(StgFx *st) {
    u32 rec;

    if (st->f08 == 0) {
        if (D_800C1C86[0] == 0) {
            D_800C1C86[0] = -0x200;
            rec = STAGE_IDX + 0x10;
            for (;;) {
                u32 node = *PS1_P(u32, rec + 4);
                if (node == 0) { break; }
                *PS1_P(u16, rec) -= 0x200;
                rec += 0xC;
            }
        }
        st->f08++;
        return;
    }
    D_800C1C86[0] += 0x40;
    rec = 0x10; /* offset of the first record from STAGE_IDX (the loop above walks full addresses; the same form here is 5 lines off) */
    for (;;) {
        u32 node = *PS1_P(u32, STAGE_IDX + rec + 4);
        if (node == 0) { break; }
        if (D_800C1C86[0] == 0x200) {
            *PS1_P(u16, STAGE_IDX + rec) -= 0x3C0;
        } else {
            *PS1_P(u16, STAGE_IDX + rec) += 0x40;
        }
        rec += 0xC;
    }
    if (D_800C1C86[0] == 0x200) {
        D_800C1C86[0] = -0x200;
    }
}

/* Walks the 12-byte records from STAGE_IDX + 0x10 while the word at +4 is nonzero: the halfword at
 * +0 of each -= D_800C1C86[0]. After the walk: D_800C1C86[0] = 0 and Pool_defer_classC0_free(rec). */
void St17_undo_record_scroll_and_free(StgFx *fx) {
    u16 *dec = D_800C1C86; /* matching form: the pointer keeps the address of D_800C1C86 in a register across the loop */
    u32 rec; /* PS1 address of a 12-byte record: a halfword at +0, an address word at +4 (0 ends the walk) */

    rec = STAGE_IDX + 0x10;
    for (;;) {
        u32 node = *PS1_P(u32, rec + 4); /* matching form: testing the load directly rotates the loop (test at the bottom) */

        if (node == 0) {
            break;
        }
        *PS1_P(u16, rec) -= *dec;
        rec += 0xC;
    }
    D_800C1C86[0] = 0;
    Pool_defer_classC0_free((u8 *)fx);
}

extern u32 St17_cd_scene_phases[];

/* Runs the handler of a stage record: calls the function that the table St17_cd_scene_phases holds at the record's byte f04 (offset 0x04), with the record as its argument. */
/* Calls this record's f04-indexed table entry with the record. */
void Stg_dispatch_f04(StgRec *obj) {
    PS1_FN(StgFn, St17_cd_scene_phases[obj->f04])(obj);
}

extern u8 D_800BBA90;
extern s8 D_800BBAC8[];
extern u16 Player_work_saved_pos;
extern u16 D_800B55EA;
extern u16 D_800B55EC;
extern u16 D_800B55F2;
void St17_copy_title_record_entry(s32 selection_index, s32 entry_index);
u8 *Scene_spawn_record(u8 *spawn_record);
extern u8 St17_cd_load_scene_spawn_records[];
s32 Cd_is_reading(void);
void Scene_reset_script_counters(void);
void Pool_apply_flags(s32 a, s32 b);
void Camera_step_scene_script(void);
void Scene_step_script_record(void);
extern u32 D_800BC7F0;
void Cd_enqueue_4_id(u32);
void Camera_init_scene_motion(s32, s32, s32);

extern u8 Player_work_kind;
extern u8 D_800B51B9;
extern u8 D_800B5224;
extern u8 Player_work_carry;
extern u8 D_800B526D;
extern s32 Player_work_saved_fix;
extern s32 D_800B55DC;
extern s32 D_800B55E0;
extern s16 Player_work_saved_rot;
extern s16 D_800B55F4;
extern u8 D_800B55F8;
extern s16 D_800BBAB0;
extern s16 D_800BBAE8;
extern u8 St17_cd_load_scene_camera_commands[];
extern u8 St17_cd_load_scene_after_load_camera_commands[];
extern u8 St17_cd_load_scene_cues[];
extern u8 St17_cd_load_scene_after_load_cues[];

/* The step of the stage sequence in its phase before Stg_run_scene_script (the phase is f04, the sub-step f05): 0 sets up the screen (sound 0x5E, two
 * St17_cd_load_scene_spawn_records calls, the tables St17_cd_load_scene_camera_commands/St17_cd_load_scene_cues), 1 waits for Actor_end_check on the player, then resets the player and camera words and
 * clears bit 1 of the player flags, 2 queues the CD id 0x20010002 once Fade_timer is 0, 3 waits for Cd_is_reading, switches to the tables
 * St17_cd_load_scene_after_load_camera_commands/St17_cd_load_scene_after_load_cues, clears the sub-steps and goes to the next phase. Scene_check_skip_request sets bit 0 of the state byte. */
void St17_start_cd_scene(StgRec *rec) {
    PL_WORK *pl = (PL_WORK *)Player_work;

    switch (rec->f05) {
    case 0:
        Pool_apply_flags(0x5E, 0x80);
        Camera_init_scene_motion(0, 0, 0);
        rec->state = 0x80;
        STG_SET_BYTE_QUAD(rec->f0C, rec->f0D, rec->f0E, rec->f0F, 0, 0, 0, 0);
        D_800BC7F0 = PS1_A(St17_cd_load_scene_camera_commands);
        ((StgHdlRec *)rec)->script_record = PS1_A(St17_cd_load_scene_cues);
        Scene_spawn_record(St17_cd_load_scene_spawn_records);
        Scene_spawn_record(St17_cd_load_scene_spawn_records + 0x14);
        St17_copy_title_record_entry(0, 0);
        D_800BBAB0 = 0;
        D_800BBA90 = 3;
        St17_copy_title_record_entry(1, 1);
        D_800BBAE8 = 0;
        D_800BBAC8[0] = 3;
        rec->f05 = rec->f05 + 1;
        break;
    case 1:
        if (Actor_end_check((u8 *)pl) != 0) {
            Player_work_kind = 3;
            D_800B51B9 = 1;
            D_800B55F8 = 0x30;
            Player_work_carry = 0;
            D_800B5224 = 0;
            Player_work_saved_pos = 0;
            D_800B55EA = 0;
            D_800B55EC = 0;
            Player_work_saved_fix = 0;
            D_800B55DC = 0;
            D_800B55E0 = 0;
            Player_work_saved_rot = 0;
            D_800B55F2 = 0;
            D_800B55F4 = 0;
            D_800B526D |= 0x10;
            pl->f00 &= 0xFD;
            rec->f05 = rec->f05 + 1;
        }
        break;
    case 2:
        if (Fade_timer == 0) {
            Cd_enqueue_4_id(0x20010002);
            rec->f05 = rec->f05 + 1;
        }
        break;
    case 3:
        if (Cd_is_reading() != 0) {
            Scene_reset_script_counters();
            D_800BC7F0 = PS1_A(St17_cd_load_scene_after_load_camera_commands);
            ((StgHdlRec *)rec)->script_record = PS1_A(St17_cd_load_scene_after_load_cues);
            D_800BBAB0 = 0x8C;
            D_800BBAE8 = -0x3C;
            /* Codegen: next and flags are read into locals before f05-f07 are cleared; this gives the original's load order
             * (f04 and state loaded, then the three zero stores, then the two stores back). Keep the order. */
            {
                u8 next = rec->f04 + 1;
                u32 flags = rec->state & 1;
                rec->f05 = 0;
                rec->f06 = 0;
                rec->f07 = 0;
                rec->state = flags;
                rec->f04 = next;
            }
        }
        break;
    }
    if (Scene_check_skip_request() != 0) {
        rec->state = rec->state | 1;
    }
    Camera_step_scene_script();
    Scene_step_script_record();
}

/* When f08 == 0xFF, Fade_start_task(0x14), f05 = 0 and f04 += 1. Otherwise it first calls the
 * handler (word 1 of the table at fA4) with the record, and only if Scene_check_skip_request() is nonzero or
 * state == 1 does it then do Fade_start_task(8), f05 = 0, f04 += 1. In both cases Camera_step_scene_script and
 * Scene_step_script_record follow. */
void Stg_run_scene_script(StgRec *r) {
    u32 transition_value;

    if (r->f08 == 0xFF) {
        transition_value = 0x14;
    } else {
        PS1_FN(StgFn, PS1_P(u32, ((StgHdlRec *)r)->script_record)[1])(r);
        if (Scene_check_skip_request() == 0 && r->state != 1) {
            goto skip_reset;
        }
        transition_value = 8;
    }
    Fade_start_task(transition_value);
    r->f05 = 0;
    r->f04 = r->f04 + 1;
skip_reset:
    Camera_step_scene_script();
    Scene_step_script_record();
}

extern s8 D_800C356C[];
extern s8 D_800C356D[];
extern u8 D_800C3571[];
extern u8 D_800C3570[];
extern s16 D_800C3560[];
extern s16 D_800C3562[];
extern s16 D_800C3564[];
extern s16 D_800C356A[];
void Fog_first_setup(void);
void Camera_reset_to_player(void);
extern s8 D_800A395C;

/* Sets the player's initial pose and starts the screen effect before entering the playable battle.
 * Sub-step 2 requests stage 0x17 area 3 at y = -0x5C1. */
void St17_start_playable_scene(StgRec *scene) {
    PL_WORK *player = (PL_WORK *)Player_work;

    switch (scene->f05) {
    case 0:
        if (Fade_timer == 0) {
            D_800BBA90 = 0;
            D_800BBAC8[0] = 0;
            Pool_apply_flags(0x5E, 0x80);
            player->kind = 3;
            player->f09 = 1; /* stored here, ahead of the 55xx words, so the constant 1 is loaded first as in the original */
            player->savedPos.y = -0x5C1;
            player->savedFix.y = 0xFA3F0000;
            player->savedPos.x = 0;
            player->savedPos.z = 0;
            player->savedFix.x = 0;
            player->savedFix.z = 0;
            player->savedRot.z = 0;
            player->savedRot.x = 0;
            player->savedRot.y = 0x800;
            player->f448 = 0;
            player->f168 = 0;
            player->f169 = 0;
            player->fBD |= 0x10;
            Cd_enqueue_2(0, 1, 0);
            Fog_first_setup();
            D_800A395C = 1;
            Camera_reset_to_player();
            scene->f05 += 1;
        }
        break;
    case 1:
        Actor_work_clear((u8 *)player);
        player->carry = 0;
        player->fBD |= 0x40;
        player->f00 &= 0xFC;
        scene->f05 += 1;
        break;
    case 2:
        D_800C356C[0] = -1;
        Stage_request_stage = 0x17;
        Stage_request_entry = 3;
        D_800C3562[0] = -0x5C1;
        D_800C356A[0] = 0x800;
        D_800C3560[0] = 0;
        D_800C3564[0] = 0;
        D_800C356D[0] = 0;
        D_800C3571[0] = 0xFF;
        D_800C3570[0] = 0xFF;
        scene->f00 = 0;
        break;
    }
    if (scene->state != 0) {
        Camera_step_scene_script();
        Scene_step_script_record();
    }
}

extern s8 D_800BBABF;

/* Switch on f10. Case 0x186 sets f0C = 1 on the record at f28 and D_800BBABF = 2; case 0x1E0 sets
 * f0C = 1 on the record at f24; case 0x212 sets f0C = 2 on the record at f28. */
void St17_cue_00_set_link_f0C_modes_on_ticks(StgRec *obj) {
    switch (obj->f10) {
    case 0x186:
        /* NEEDED (formlint plain variants): reread obj->f28 x2 cached in a new local of the field's
         * own type: 11 differing lines, size 124 -> 120 B.
         */
        PS1_P(StgRec, obj->f28)->f0C = 1;
        D_800BBABF = 2;
        break;
    case 0x1E0:
        PS1_P(StgRec, obj->f24)->f0C = 1;
        break;
    case 0x212:
        PS1_P(StgRec, obj->f28)->f0C = 2;
        break;
    }
}

void Stg_select_script_pair(s32 table_index);
void Stg_script_pair_advance_player(u8 *);
void St17_request_entry_2arg(s32 unused, s32 mode);
void Pool_defer_class40_free(u8 *rec);
void Pool_defer_class20_free(u8 *rec);

/* Switch on f10. Case 0 calls St17_request_entry_2arg(0, 1). Case 1 sets D_800BBAC8[0] = 0, calls
 * St17_copy_title_record_entry(5, 0), sets D_800BBA90 = 3 and D_800BBABF = 6, calls Pool_defer_class20_free on the object
 * at f24 and Pool_defer_class40_free on the one at f28, then sets the player (f448 = 0x80, saved position,
 * fix and rotation words, f00 |= 2) and calls Stg_select_script_pair(0). Cases 0xF and 0x1E call
 * Stg_select_script_pair(1), case 0x32 Stg_select_script_pair(2), case 0x46 Stg_select_script_pair(0). After the switch,
 * always Stg_script_pair_advance_player(player). */
void St17_cue_01_place_player_and_select_scripts(StgRec *obj) {
    PL_WORK *pl = (PL_WORK *)Player_work;

    switch (obj->f10) {
    case 0:
        St17_request_entry_2arg(0, 1);
        break;
    case 1:
        D_800BBAC8[0] = 0;
        St17_copy_title_record_entry(5, 0);
        D_800BBA90 = 3;
        D_800BBABF = 6;
        /* the raw word read keeps the load after the stores (obj->f24 hoists it above them), as in St17_cue_06_request_entry_1_with_jitter */
        Pool_defer_class20_free(PS1_P(u8, *(u32 *)((u8 *)obj + 0x24) /* PS1-layout */));
        Pool_defer_class40_free(PS1_P(u8, obj->f28));
        pl->f448 = 0x80;
        pl->savedPos.x = -0x1A4;
        pl->savedPos.y = 0x14;
        pl->savedPos.z = -0x12C;
        pl->savedFix.x = -0x01A40000;
        pl->savedFix.y = 0x140000;
        pl->savedFix.z = -0x012C0000;
        pl->savedRot.x = 0;
        pl->savedRot.y = 0x400;
        pl->savedRot.z = 0;
        pl->f00 |= 2;
        Stg_select_script_pair(0);
        break;
    case 0xF:
    case 0x1E:
        Stg_select_script_pair(1);
        break;
    case 0x32:
        Stg_select_script_pair(2);
        break;
    case 0x46:
        Stg_select_script_pair(0);
        break;
    }
    Stg_script_pair_advance_player((u8 *)pl);
}



extern u8 St17_entry_2_spawn_records[];

/* Clears the player's bit 0x02 and spawns an actor on the first
 * tick before requesting entry 2. */
void St17_cue_02_00_request_entry_2(StgRec *controller) {
    if (controller->f10 == 0) {
        D_800BBA90 = 0;
        ((PL_WORK *)Player_work)->f00 &= 0xFD;
        Scene_spawn_record(St17_entry_2_spawn_records);
        St17_request_entry_2arg(0, 2);
    }
}

/* Selects phase 2, resets state and advances the cue byte of the
 * actor linked at f28 on the first tick. */
void St17_cue_02_01_reset_linked_actor(StgRec *controller) {
    StgRec *linked_obj;

    if (controller->f10 == 0) {
        linked_obj = PS1_P(StgRec, controller->f28);
        linked_obj->f09 = 2;
        linked_obj->state = 0;
        linked_obj->f0D += 1;
    }
}

extern s8 D_800BBAF7;
extern u8 St17_cue_03_spawn_record[];

/* When f10 == 0: St17_copy_title_record_entry(1, 1), D_800BBAC8[0] = 3, D_800BBAF7 = 6, Pool_defer_class40_free on the
 * object at f24, Scene_spawn_record(St17_cue_03_spawn_record), St17_request_entry_2arg(0, 3). */
void St17_cue_03_copy_title_release_link_request_entry_3(StgRec *obj) {
    if (obj->f10 == 0) {
        St17_copy_title_record_entry(1, 1);
        D_800BBAC8[0] = 3;
        D_800BBAF7 = 6;
        Pool_defer_class40_free(PS1_P(u8, *(u32 *)((u8 *)obj + 0x24) /* PS1-layout */));
        Scene_spawn_record(St17_cue_03_spawn_record);
        St17_request_entry_2arg(0, 3);
    }
}

/* Clears bit 0x02 on the linked actor, spawns an actor and
 * requests entry 2 on the first tick. */
void St17_cue_04_request_entry_2(StgRec *controller) {
    u8 *linked_flags;

    if (controller->f10 == 0) {
        linked_flags = PS1_P(u8, controller->f28);
        *linked_flags &= 0xFD;
        Scene_spawn_record(St17_entry_2_spawn_records);
        St17_request_entry_2arg(0, 2);
    }
}

/* Returns the actor linked at f24 to its pool and sets bit 0x02 on f28
 * before requesting entry 3 on the first tick. */
void St17_cue_05_00_release_link_and_request_entry_3(StgRec *controller) {
    if (controller->f10 == 0) {
        Pool_defer_class40_free(PS1_P(u8, controller->f24));
        *PS1_P(u8, controller->f28) |= 2;
        St17_request_entry_2arg(0, 3);
    }
}

/* Copies title record 2 row 1 and marks status 3 on the first tick.
 * Returns the linked actor to its pool before spawning an actor. */
void St17_cue_05_01_copy_title_and_release_link(StgRec *controller) {
    if (controller->f10 == 0) {
        D_800BBA90 = 0;
        St17_copy_title_record_entry(2, 1);
        D_800BBAC8[0] = 3;
        Pool_defer_class20_free(PS1_P(u8, controller->f28));
        Scene_spawn_record(St17_cd_load_scene_spawn_records);
    }
}

extern s32 D_800BC7D4;
extern u8 St17_cue_06_spawn_records[];
extern s16 St17_cue_06_eye_y_offsets[4];

/* Switch on f10. Case 0 sets D_800BBAC8[0] = 0, calls St17_copy_title_record_entry(3, 0), sets D_800BBA90 = 3 and
 * D_800BBABF = 6, calls Pool_defer_class20_free on the object at f24, Scene_spawn_record on St17_cue_06_spawn_records and
 * St17_cue_06_spawn_records + 0x14, and St17_request_entry_2arg(0, 1). Case 0x1E does f06 += 1; case 0x50 sets f06 = 0 and
 * D_800BC7D4 = 0. After the switch, whenever f06 != 0, D_800BC7D4 = the s16 St17_cue_06_eye_y_offsets[(scratchpad
 * halfword at +0x2) & 3] shifted left 16. */
void St17_cue_06_request_entry_1_with_jitter(StgRec *obj) {
    switch (obj->f10) {
    case 0x0:
        D_800BBAC8[0] = 0;
        St17_copy_title_record_entry(3, 0);
        D_800BBA90 = 3;
        D_800BBABF = 6;
        /* the raw word read keeps the load after the stores (obj->f24 hoists it above them), as in St17_cue_03_copy_title_release_link_request_entry_3 */
        Pool_defer_class20_free(PS1_P(u8, *(u32 *)((u8 *)obj + 0x24) /* PS1-layout */));
        Scene_spawn_record(St17_cue_06_spawn_records);
        Scene_spawn_record(St17_cue_06_spawn_records + 0x14);
        St17_request_entry_2arg(0, 1);
        break;
    case 0x1E:
        obj->f06 += 1;
        break;
    case 0x50:
        obj->f06 = 0;
        D_800BC7D4 = 0;
        break;
    }
    if (obj->f06 != 0) {
        D_800BC7D4 = (u32)(s32)St17_cue_06_eye_y_offsets[*(u16 *)MEMMAP_PTR(SCRATCHPAD(0x2)) & 3] << 16;
    }
}


/* When f10 == 0: St17_copy_title_record_entry(0xC, 0), St17_copy_title_record_entry(6, 1), D_800BBAC8[0] = 3, D_800BBAF7 = 2,
 * Pool_defer_class40_free on the object at f24, Pool_defer_class20_free on the one at f28, Scene_spawn_record(St17_cd_load_scene_spawn_records),
 * St17_request_entry_2arg(0, 3). */
void St17_cue_07_copy_titles_release_links_request_entry_3(StgRec *obj) {
    if (obj->f10 == 0) {
        St17_copy_title_record_entry(0xC, 0);
        St17_copy_title_record_entry(6, 1);
        D_800BBAC8[0] = 3;
        D_800BBAF7 = 2;
        /* matching form: obj->f24 here hoists the load above the second byte store */
        Pool_defer_class40_free(PS1_P(u8, *(u32 *)((u8 *)obj + 0x24) /* PS1-layout */));
        Pool_defer_class20_free(PS1_P(u8, obj->f28));
        Scene_spawn_record(St17_cd_load_scene_spawn_records);
        St17_request_entry_2arg(0, 3);
    }
}

/* When f10 == 0: D_800BBA90 = 0, D_800BBAC8[0] = 0, Pool_defer_class20_free on the object at f24,
 * Scene_spawn_record(St17_entry_2_spawn_records), St17_request_entry_2arg(0, 2). */
void St17_cue_08_release_link_spawn_and_request_entry_2(StgRec *obj) {
    if (obj->f10 == 0) {
        D_800BBA90 = 0;
        D_800BBAC8[0] = 0;
        /* the raw word read keeps the load after the stores (obj->f24 hoists it above them), as in St17_cue_03_copy_title_release_link_request_entry_3 */
        Pool_defer_class20_free(PS1_P(u8, *(u32 *)((u8 *)obj + 0x24) /* PS1-layout */));
        Scene_spawn_record(St17_entry_2_spawn_records);
        St17_request_entry_2arg(0, 2);
    }
}

extern u8 St17_cd_load_scene_second_spawn_record[];

/* When f10 == 0: St17_copy_title_record_entry(0xD, 0), D_800BBA90 = 3, St17_copy_title_record_entry(7, 1), D_800BBAC8[0] = 3,
 * D_800BBAF7 = 2, Pool_defer_class40_free on the object at f24, Scene_spawn_record(St17_cd_load_scene_second_spawn_record), St17_request_entry_2arg(0,
 * 3). */
void St17_cue_09_copy_titles_release_link_request_entry_3(StgRec *obj) {
    if (obj->f10 == 0) {
        St17_copy_title_record_entry(0xD, 0);
        D_800BBA90 = 3;
        St17_copy_title_record_entry(7, 1);
        D_800BBAC8[0] = 3;
        D_800BBAF7 = 2;
        Pool_defer_class40_free(PS1_P(u8, *(u32 *)((u8 *)obj + 0x24) /* PS1-layout */));
        Scene_spawn_record(St17_cd_load_scene_second_spawn_record);
        St17_request_entry_2arg(0, 3);
    }
}

/* When f10 == 0: St17_copy_title_record_entry(8, 0), D_800BBA90 = 3, D_800BBABF = 2, St17_copy_title_record_entry(9, 1),
 * D_800BBAC8[0] = 3, D_800BBAF7 = 6, Pool_defer_class40_free on the object at f28,
 * Scene_spawn_record(St17_cd_load_scene_spawn_records). Separately, when f10 == 0x7C, D_800BBABF = 6. */
void St17_cue_0A_00_copy_titles_and_spawn_record(StgRec *obj) {
    if (obj->f10 == 0) {
        St17_copy_title_record_entry(8, 0);
        D_800BBA90 = 3;
        D_800BBABF = 2;
        St17_copy_title_record_entry(9, 1);
        D_800BBAC8[0] = 3;
        D_800BBAF7 = 6;
        /* the raw word read keeps the load after the stores (obj->f28 hoists it above them), as in St17_cue_03_copy_title_release_link_request_entry_3 */
        Pool_defer_class40_free(PS1_P(u8, *(u32 *)((u8 *)obj + 0x28) /* PS1-layout */));
        Scene_spawn_record(St17_cd_load_scene_spawn_records);
    }
    if (obj->f10 == 0x7C) {
        D_800BBABF = 6;
    }
}

/* When f10 == 0: D_800BBA90 = 0, D_800BBAC8[0] = 0, and the record at f24 gets f09 = 5 and state =
 * 0. */
void St17_cue_0A_01_clear_titles_set_link_mode_5(StgRec *obj) {
    if (obj->f10 == 0) {
        D_800BBA90 = 0;
        D_800BBAC8[0] = 0;
        /* the raw word read keeps the load after the stores (obj->f24 hoists it above them), as in St17_cue_03_copy_title_release_link_request_entry_3 */
        PS1_P(StgRec, *(u32 *)((u8 *)obj + 0x24) /* PS1-layout */)->f09 = 5;
        PS1_P(StgRec, obj->f24)->state = 0;
    }
}

/* Loads title entries 0xB and 0xA and starts phase 6 of the linked actor.
 * At tick 0x7A sets the first title record byte D_800BBABF to 6. */
void St17_cue_0A_02_start_linked_actor(StgRec *scene) {
    if (scene->f10 == 0) {
        St17_copy_title_record_entry(0xB, 0);
        D_800BBA90 = 3;
        D_800BBABF = 2;
        St17_copy_title_record_entry(0xA, 1);
        D_800BBAC8[0] = 3;
        D_800BBAF7 = 6;
        Scene_spawn_record(St17_cd_load_scene_second_spawn_record);
        /* NEEDED (formlint plain variants): reread scene->f24 x2 cached in a new local of the field's
         * own type: 6 differing lines, size 188 -> 180 B.
         */
        PS1_P(StgRec, scene->f24)->f09 = 6;
        PS1_P(StgRec, scene->f24)->state = 0;
    }
    if (scene->f10 == 0x7A) {
        D_800BBABF = 6;
    }
}

/* When f10 == 0: D_800BBA90 = 0, D_800BBAC8[0] = 0, the record at f28 gets f09 = 4 and state = 0,
 * and Pool_defer_class20_free is called on the object at f24. */
void St17_cue_0A_03_set_link_state_4_and_release(StgRec *obj) {
    if (obj->f10 == 0) {
        D_800BBA90 = 0;
        D_800BBAC8[0] = 0;
        /* the f28 word is read through a plain pointer, not `obj->f28`: as a struct field cc1 hoists the load above the two global stores */
        PS1_P(StgRec, *(u32 *)((u8 *)obj + 0x28) /* PS1-layout */)->f09 = 4;
        PS1_P(StgRec, *(u32 *)((u8 *)obj + 0x28) /* PS1-layout */)->state = 0;
        Pool_defer_class20_free(PS1_P(u8, obj->f24));
    }
}

/* When f10 == 0: Pool_defer_class40_free on the object at f28, Scene_spawn_record on St17_entry_2_spawn_records plus 0, 0x14,
 * 0x28, 0x3C and 0x50, then St17_request_entry_2arg(0, 2). */
void St17_cue_0B_00_spawn_five_and_request_entry_2(StgRec *obj) {
    if (obj->f10 == 0) {
        Pool_defer_class40_free(PS1_P(u8, obj->f28));
        Scene_spawn_record(St17_entry_2_spawn_records);
        Scene_spawn_record(St17_entry_2_spawn_records + 0x14);
        Scene_spawn_record(St17_entry_2_spawn_records + 0x28);
        Scene_spawn_record(St17_entry_2_spawn_records + 0x3C);
        Scene_spawn_record(St17_entry_2_spawn_records + 0x50);
        St17_request_entry_2arg(0, 2);
    }
}

/* When f10 == 0: Pool_defer_class20_free on the objects at f28, f2C, f30 and f34, and the record at f24 gets
 * f09 = 6 and f0D += 1. */
void St17_cue_0B_01_release_links_and_step_linked_actor(StgRec *obj) {
    StgRec *linked_obj;

    if (obj->f10 == 0) {
        Pool_defer_class20_free(PS1_P(u8, obj->f28));
        Pool_defer_class20_free(PS1_P(u8, obj->f2C));
        Pool_defer_class20_free(PS1_P(u8, obj->f30));
        Pool_defer_class20_free(PS1_P(u8, obj->f34));
        linked_obj = PS1_P(StgRec, obj->f24);
        linked_obj->f09 = 6;
        linked_obj->f0D = linked_obj->f0D + 1;
    }
}

/* Sets the request globals D_800C356C[0] = -1, Stage_request_stage = 0x17, Stage_request_entry = mode, D_800C356D[0]
 * = 0, D_800C3571[0] and D_800C3570[0] = 0xFF, and the halfwords D_800C3560, D_800C3562,
 * D_800C3564 and D_800C356A [0] = 0. unused is not used. */
void St17_request_entry_2arg(s32 unused, s32 mode) {
    D_800C356C[0] = -1;
    Stage_request_stage = 0x17;
    Stage_request_entry = mode;
    D_800C356D[0] = 0;
    D_800C3571[0] = 0xFF;
    D_800C3570[0] = 0xFF;
    D_800C3560[0] = 0;
    D_800C3562[0] = 0;
    D_800C3564[0] = 0;
    D_800C356A[0] = 0;
}

extern s32 St17_script_pair_first_scripts[3];
extern s32 St17_script_pair_second_scripts[3];
extern s8 D_80122B68;
extern s8 St17_script_pair_first_previous_value;
extern s8 St17_script_pair_first_position;
extern s8 St17_script_pair_second_value;
extern s8 St17_script_pair_second_previous_value;
extern s8 St17_script_pair_second_position;
extern s32 St17_script_pair_first_script;
extern s32 St17_script_pair_second_script;

/* Restarts the two-channel script cursor at D_80122B68 (clears both channels' index and state bytes, +0..+5) and loads the
 * channels' script addresses from St17_script_pair_first_scripts[table_index] and St17_script_pair_second_scripts[table_index]. Called by the scene steps with 0..2.
 * The same function as st19's Stg_select_script_pair (identical asm: tools/families.py). */
/* FAKEMATCH(D7, carry-temp, edited body): one-use addresses of true three-word tables; first word carried across clears (2026-11-02 D7/D15; allowed 2026-11-18). */
void Stg_select_script_pair(s32 table_index) {
    s32 *script_word;
    u32 t;
    St17_script_pair_first_position = 0;
    St17_script_pair_first_previous_value = 0;
    D_80122B68 = 0;
    script_word = &St17_script_pair_first_scripts[table_index];
    t = *script_word;
    St17_script_pair_second_position = 0;
    St17_script_pair_second_previous_value = 0;
    St17_script_pair_second_value = 0;
    St17_script_pair_first_script = t;
    script_word = &St17_script_pair_second_scripts[table_index];
    St17_script_pair_second_script = *script_word;
}

/* The two-channel script cursor at D_80122B68 (PS1-layout): f2/f8 and f5/fC are index and data address of each channel. */
typedef struct {
    u8 first_value;          /* 0x00 */
    u8 f1;          /* 0x01 */
    s8 first_index;          /* 0x02 */
    u8 second_value;          /* 0x03 */
    u8 f4;          /* 0x04 */
    s8 second_index;          /* 0x05 */
    u8 pad6[0x2];
    u32 first_script;         /* 0x08 */
    u32 second_script;         /* 0x0C */
} StgScriptCur;
PS1_LAYOUT(StgScriptCur, 0x10);

/* The same function as st19's Stg_script_pair_advance_player (identical asm: tools/families.py). The script addresses are 0 until Stg_select_script_pair sets
 * them, and the first call after the overlay loads reads low RAM through them (PS1_P_LOW; Redux, m7-stagefix3). */
void Stg_script_pair_advance_player(u8 *player_bytes) {
    s8 code;
    /* the asm forms the cursor address once in a1; direct field accesses re-form it each time (276 vs 228 bytes) */
    StgScriptCur *cur = PS1_P(StgScriptCur, PS1_A(&D_80122B68)); /* PS1-layout: D_80122B68 is the first byte of the 0x10-byte cursor */

    code = PS1_P_LOW(s8, St17_script_pair_first_script)[St17_script_pair_first_position + 1];
    if (code != 0x7E) {
        if (code == 0x7F) {
            St17_script_pair_first_position = 0;
        } else {
            St17_script_pair_first_position = St17_script_pair_first_position + 1;
        }
    }
    cur->f1 = cur->first_value = PS1_P_LOW(u8, cur->first_script)[cur->first_index];
    /* cur->fC is read twice (not cached in a local): caching it changes 7 lines; code is s8 because the asm does lb (a s32 local changes 23 lines) */
    code = PS1_P_LOW(s8, cur->second_script)[cur->second_index + 1];
    if (code != 0x7E) {
        if (code == 0x7F) {
            cur->second_index = 0;
        } else {
            cur->second_index = cur->second_index + 1;
        }
    }
    cur->f4 = cur->second_value = PS1_P_LOW(u8, cur->second_script)[cur->second_index];
    ((PL_WORK *)player_bytes)->f168 = cur->first_value;
    ((PL_WORK *)player_bytes)->f169 = cur->second_value;
}

typedef struct {
    u16 h[2];
} Half2; /* a halfword-aligned 4-byte copy unit (lwl/lwr) */
PS1_LAYOUT(Half2, 4);
typedef struct {
    s32 w[2];
} Word2; /* a word-aligned 8-byte copy unit (lw/sw pairs) */
PS1_LAYOUT(Word2, 8);
extern u8 D_800BBA94[0x38 * 5]; /* the title records at D_800BBA90 + 4 (0x38-byte stride, PS1-layout): fields at +0, +8, +0xC, +0x14, +0x1C, +0x1E */
extern u8 St17_title_record_rows[];

/* Copies entry (s8)selection_index of the 8-byte-stride table St17_title_record_rows into title record (s8)entry_index
 * (0x38-byte stride) of D_800BBA94. The entry's first halfword is stored at +8 and, shifted left
 * 16, as a word at +0; then the record's halfword pair at +8 is copied to +0x14 and its 8 bytes at
 * +0 to +0xC, and the entry's halfwords at +2 and +4 go to +0x1C and +0x1E. */
void St17_copy_title_record_entry(s32 selection_index, s32 entry_index) {
    /* record_offset is computed before selection_offset: the original narrows entry_index first */
    s32 record_offset = (s8)entry_index * 0x38;
    s32 selection_offset = (s8)selection_index * 8;
    s32 first_halfword = *(u16 *)(St17_title_record_rows + selection_offset);

    *(u16 *)(D_800BBA94 + 8 + record_offset) = first_halfword; /* PS1-layout */
    *(u32 *)(D_800BBA94 + record_offset) = (u32)first_halfword << 0x10; /* PS1-layout */
    *(Half2 *)(D_800BBA94 + 0x14 + record_offset) = *(Half2 *)(D_800BBA94 + 8 + record_offset); /* PS1-layout */
    *(Word2 *)(D_800BBA94 + 0xC + record_offset) = *(Word2 *)(D_800BBA94 + record_offset); /* PS1-layout */
    *(u16 *)(D_800BBA94 + 0x1C + record_offset) = *(u16 *)(St17_title_record_rows + selection_offset + 2); /* PS1-layout */
    *(u16 *)(D_800BBA94 + 0x1E + record_offset) = *(u16 *)(St17_title_record_rows + selection_offset + 4); /* PS1-layout */
}

extern u32 St17_scene_data_03_phases[];

/* Calls the handler at index f04 of the table St17_scene_data_03_phases with the record. */
/* Calls this record's f04-indexed table entry with the record. */
void Stg_dispatch_f04_b(StgRec *obj) {
    PS1_FN(StgFn, St17_scene_data_03_phases[obj->f04])(obj);
}

extern u8 St17_scene_03_spawn_records[];
extern u8 St17_scene_03_camera_commands[];
extern u8 St17_scene_03_cues[];

/* Starts the pre-battle scene, waiting for the CD drive and player setup.
 * Queues data ID 0x20010003 and advances the phase after the drive clears. */
void St17_queue_scene_data_03(StgRec *scene) {
    PL_WORK *player = (PL_WORK *)Player_work;

    switch (scene->f05) {
    case 0:
        Pool_apply_flags(0x5E, 0x80);
        Camera_init_scene_motion(0, 0, 0);
        D_800BC7F0 = PS1_A(St17_scene_03_camera_commands);
        ((StgHdlRec *)scene)->script_record = PS1_A(St17_scene_03_cues);
        STG_SET_BYTE_QUAD(scene->f0C, scene->f0D, scene->f0E, scene->f0F, 0, 0, 0, 0);
        Scene_spawn_record(St17_scene_03_spawn_records);
        Scene_spawn_record(St17_scene_03_spawn_records + 0x14);
        scene->state = 0x80;
        scene->f05 = scene->f05 + 1;
        break;
    case 1:
        if (Actor_end_check((u8 *)player) != 0) {
            player->kind = 3;
            player->f09 = 1;
            player->carry = 1;
            player->f74 = 0;
            player->fBD |= 0x10;
            player->f00 |= 3;
            player->carry_addr = scene->f28;
            player->savedPos.y = -0x5C1;
            player->savedPos.z = -0x100;
            player->savedFix.y = -0x05C10000;
            player->savedFix.z = -0x01000000;
            player->savedRot.y = 0x400;
            player->savedPos.x = 0;
            player->savedFix.x = 0;
            player->savedRot.x = 0;
            player->savedRot.z = 0;
            player->f448 = 0x30;
            scene->f05 = scene->f05 + 1;
        }
        break;
    case 2:
        if (Fade_timer == 0) {
            Cd_enqueue_4_id(0x20010003);
            scene->f05 = 0;
            scene->f06 = 0;
            scene->f07 = 0;
            scene->f04 = scene->f04 + 1;
        }
        break;
    }
    if (Scene_check_skip_request() != 0) {
        scene->state = scene->state | 1;
    }
    Camera_step_scene_script();
    Scene_step_script_record();
}

extern u8 St17_scene_03_after_load_camera_commands[];
extern u8 St17_scene_03_after_load_cues[];

/* Dispatch the scene-data 03 timeline after the CD request is ready.
 * Start the timeline, wait for its readiness byte and service handler 1
 * until the scene advances or the script reaches its end marker. */
void St17_step_scene_data_03_timeline(StgRec *controller) {
    u8 state;

    switch (controller->f05) {
    case 0:
        Camera_step_scene_script();
        if (Cd_is_reading() != 0) {
            Scene_reset_script_counters();
            D_800BC7F0 = PS1_A(St17_scene_03_after_load_camera_commands);
            ((StgHdlRec *)controller)->script_record = PS1_A(St17_scene_03_after_load_cues);
            Fade_start_task(1);
            controller->f05 = 1;
        }
        break;
    case 1:
        if (Fade_timer == 0) {
            controller->state = controller->state & 0x7F;
            controller->f05++;
        }
        /* fall through */
    case 2:
        PS1_FN(StgFn, PS1_P(u32, ((StgHdlRec *)controller)->script_record)[1])(controller);
        state = controller->state;
        if (!(state & 0x80) && (state & 1)) {
            controller->state = state | 2;
            Fade_start_task(8);
            controller->f05 = 0;
            controller->f04 = controller->f04 + 1;
        }
        Camera_step_scene_script();
        break;
    case 3:
        PS1_FN(StgFn, PS1_P(u32, ((StgHdlRec *)controller)->script_record)[1])(controller);
        Camera_step_scene_script();
        break;
    case 4:
        if (controller->f08 != 0xFF) {
            PS1_FN(StgFn, PS1_P(u32, ((StgHdlRec *)controller)->script_record)[1])(controller);
            state = controller->state;
            if (!(state & 0x80) && (state & 1)) {
                Fade_start_task(8);
                controller->f05 = 0;
                controller->f04 = controller->f04 + 1;
            }
        } else {
            controller->f05 = 0;
            controller->f04 = controller->f04 + 1;
        }
        Camera_step_scene_script();
        break;
    }
    if (Scene_check_skip_request() != 0) {
        controller->state = controller->state | 1;
    }
    Scene_step_script_record();
}

/* Prepares the player and screen effect for stage 0x17 area 3.
 * When state mask 0x02 is set, waits for the CD cue 0xB0 before requesting the scene. */
void St17_start_playable_scene_with_cue_B0(StgRec *scene) {
    PL_WORK *player = (PL_WORK *)Player_work;

    switch (scene->f05) {
    case 0:
        if (Fade_timer == 0) {
            player->kind = 3;
            player->f09 = 1; /* stored here, ahead of the saved-position words, so the constant 1 is loaded first as in the original */
            player->savedPos.y = -0x5C1;
            player->savedFix.y = 0xFA3F0000;
            player->savedPos.x = 0;
            player->savedPos.z = 0;
            player->savedFix.x = 0;
            player->savedFix.z = 0;
            player->savedRot.z = 0;
            player->savedRot.x = 0;
            player->savedRot.y = 0x800;
            player->f448 = 0;
            player->f168 = 0;
            player->f169 = 0;
            player->fBD |= 0x10;
            Fog_first_setup();
            D_800A395C = 1;
            Camera_reset_to_player();
            Cd_enqueue_2(0, 1, 0);
            if (scene->state & 2) {
                Cd_enqueue_6(0xB0);
            }
            scene->f05 += 1;
        }
        break;
    case 1:
        Actor_work_clear((u8 *)player);
        player->carry = 0;
        player->f00 &= 0xFC;
        Pool_apply_flags(0x5E, 0x80);
        if (scene->state & 2) {
            scene->f05 = 2;
        } else {
            scene->f05 = 3;
        }
        break;
    case 2:
        if (Cd_is_busy() == 0) {
            scene->f05 += 1;
        }
        break;
    case 3:
        D_800C356C[0] = -1;
        Stage_request_stage = 0x17;
        Stage_request_entry = 3;
        D_800C3562[0] = -0x5C1;
        D_800C356A[0] = 0x800;
        D_800C3560[0] = 0;
        D_800C3564[0] = 0;
        D_800C356D[0] = 0;
        D_800C3571[0] = 0xFF;
        D_800C3570[0] = 0xFF;
        player->fBD |= 0x40;
        scene->f00 = 0;
        break;
    }
}

/* Signals the two linked actors on cue 00 tick 1.
 * The first link switches to substate 1 and the second to mode 2. */
void St17_step_timeline_cue_00_signal_links(StgRec *scene) {
    if (scene->f10 == 1) {
        PS1_P(StgRec, scene->f24)->f09 = 1;
        PS1_P(StgRec, scene->f28)->f08 = 2;
    }
}

void St17_draw_subtractive_fade_tile(StgRec *);
void St17_step_player_byte_script_pair(PL_WORK *);
void Stg_sequence_pair_select_first_2B78(s32 script_index);
void Stg_sequence_pair_select_second_2B78(s32 script_index);

/* On entry, places the player and the two linked actors at fixed positions.
 * Starts both player script cursors, switches their clips at tick 0x1E and steps both scripts each call. */
void St17_place_player_and_links_for_timeline(StgRec *scene) {
    PL_WORK *player = (PL_WORK *)Player_work;
    StgRec *first_link;
    StgRec *second_link;
    s32 tick;

    tick = scene->f10;
    if (tick == 0) {
        first_link = PS1_P(StgRec, scene->f28);
        first_link->pos.y = -0x400;
        first_link->f20 = 0xFC000000;
        first_link->pos.x = 0;
        first_link->pos.z = 0;
        first_link->f1C = 0;
        first_link->f24 = 0;
        first_link->rot_x = 0;
        first_link->f56 = 0;
        first_link->rot_z = 0;
        first_link->f08 = 3;
        player->f09 = 1;
        player->savedPos.y = -0x5C1;
        player->savedPos.z = -0x100;
        player->savedFix.y = 0xFA3F0000;
        player->savedFix.z = -0x1000000;
        player->savedRot.y = 0x400;
        player->kind = 3;
        player->savedPos.x = 0;
        player->savedFix.x = 0;
        player->savedRot.z = 0;
        player->savedRot.x = 0;
        player->f448 = 0x81;
        player->fBD |= 0x10;
        Stg_sequence_pair_select_first_2B78(0);
        Stg_sequence_pair_select_second_2B78(0);
        second_link = PS1_P(StgRec, scene->f24);
        second_link->pos.x = -0x1000;
        second_link->pos.y = -0x1400;
        second_link->pos.z = 0x1000;
        second_link->f1C = 0xF0000000;
        second_link->f20 = 0xEC000000;
        second_link->f24 = 0x10000000;
        second_link->rot_x = 0;
        second_link->f56 = 0;
        second_link->rot_z = 0;
        second_link->f09 = 0;
        scene->f0B = 0;
        scene->f06 = 0;
    } else if (tick == 0x1E) {
        Stg_sequence_pair_select_first_2B78(2);
        Stg_sequence_pair_select_second_2B78(2);
    }
    St17_draw_subtractive_fade_tile(scene);
    St17_step_player_byte_script_pair((PL_WORK *)Player_work);
}


/* Changes the two player script clips at the cue 02 ticks.
 * Draws the fade and advances the player script cursors every call. */
void St17_step_timeline_cue_02_player_scripts(StgRec *scene) {
    switch (scene->f10) {
    case 0x19:
        ((PL_WORK *)Player_work)->f448 = 0x82;
        Stg_sequence_pair_select_second_2B78(3);
        break;
    case 0x23:
        Stg_sequence_pair_select_first_2B78(2);
        Stg_sequence_pair_select_second_2B78(1);
        break;
    case 0x2D:
        Stg_sequence_pair_select_second_2B78(3);
        break;
    case 0x41:
        Stg_sequence_pair_select_second_2B78(1);
        break;
    }
    St17_draw_subtractive_fade_tile(scene);
    St17_step_player_byte_script_pair((PL_WORK *)Player_work);
}

extern u8 St17_scene_03_unlock_spawn_records[];
void St17_set_stage17_entry_request_saved_pose_a(u8 *unused_0, s32 entry);
extern u8 Stage_request[];

/* Two-step handler, step in f10. Step 0 clears the player's f448 byte, clears bit 1 of the flag byte of the player and
 * of the f28 and f24 objects, and issues two Scene_spawn_record calls and a St17_set_stage17_entry_request_saved_pose_a(Stage_request, 1) request. Step 1
 * takes a pool slot and initialises its bytes +0, +2 and +0xF. */
void St17_step_timeline_unlock_and_spawn_records(StgRec *stg) {
    StgFxNode *obj;
    s32 lock_clear; /* ~2, held in its own register for the three flag clears (user 2026-11-03) */

    if (stg->f10 == 0) {
        lock_clear = ~2;
        ((PL_WORK *)Player_work)->f448 = 0;
        ((PL_WORK *)Player_work)->f00 &= lock_clear;
        PS1_P(StgRec, stg->f28)->f00 &= lock_clear;
        PS1_P(StgRec, stg->f24)->f00 &= lock_clear;
        Scene_spawn_record(St17_scene_03_unlock_spawn_records);
        Scene_spawn_record(St17_scene_03_unlock_spawn_records + 0x14);
        St17_set_stage17_entry_request_saved_pose_a(Stage_request, 1);
    } else if (stg->f10 == 1) {
        obj = (StgFxNode *)Pool_take_classC0_object();
        if (obj != NULL) {
            obj->flag = 1;
            obj->kind = 6;
            obj->f0F = 0;
        }
    }
}

/* The scene 03 timeline cue table selects this empty callback.
 * St17_scene_03_after_load_cues word 9. */
void St17_step_scene_03_timeline_cue_04_idle(StgRec *unused_0) {}

/* The scene 03 timeline cue table selects this empty callback.
 * St17_scene_03_after_load_cues word 11. */
void St17_step_scene_03_timeline_cue_05_idle(StgRec *unused_0) {}

void Scene_advance_script_record(void);

/* Releases two linked records, then queues CD cue 0xB0 on tick 0x14.
 * Later queues CD data 0x20010004 and waits for completion. */
void St17_step_timeline_release_and_cue_B0(StgRec *scene) {
    PL_WORK *player;
    u8 *linked;

    if (scene->f10 == 0) {
        scene->f06 = 0;
    }
    switch (scene->f06) {
    case 0:
        player = (PL_WORK *)Player_work;
        player->f00 |= 2;
        /* NEEDED: caching both f28 reads changes 19 lines and shrinks 444 B to 436 B. */
        linked = PS1_P(u8, scene->f28);
        *linked |= 2;
        PS1_P(u8, scene->f28)[8] = 4; /* PS1-layout */
        linked = PS1_P(u8, scene->f24);
        *linked |= 2;
        Pool_defer_class40_free(PS1_P(u8, scene->f2C));
        Pool_defer_class20_free(PS1_P(u8, scene->f30));
        scene->f2C = 0;
        scene->f30 = 0;
        St17_set_stage17_entry_request_saved_pose_a(Stage_request, 3);
        scene->state = scene->state | 0x80;
        Sound_queue_command(0x181, 0, 0);
        Sound_queue_command(0x183, 0, 0);
        scene->f06 = scene->f06 + 1;
        break;
    case 1:
        if (scene->f10 == 0x14) {
            Cd_enqueue_6(0xB0);
            scene->f05 = 3;
            scene->f06 = scene->f06 + 1;
        }
        break;
    case 2:
        if (scene->f10 == 0x5A) {
            scene->f06 = scene->f06 + 1;
        }
        break;
    case 3:
        if (Cd_is_busy() == 0) {
            Cd_enqueue_4_id(0x20010004);
            scene->f06 = scene->f06 + 1;
        }
        break;
    case 4:
        if (Cd_is_reading() != 0) {
            Sound_queue_command(0x182, 0, 0);
            Sound_queue_command(0x184, 0, 0);
            scene->f06 = 0;
            Scene_advance_script_record();
        }
        break;
    }
}

extern u8 St17_scene_03_mode_2_spawn_record[];

/* When f10 == 1: f05 = 4, state &= 0x7F, the player's f00 and byte 0 of the f28 object each &= ~2,
 * Pool_defer_class40_free on the f24 object, Scene_spawn_record(St17_scene_03_mode_2_spawn_record), St17_set_stage17_entry_request_saved_pose_a(Stage_request, 2). */
void St17_cue_timeline_03_spawn_record_and_set_mode_2(StgRec *obj) {
    PL_WORK *pl;
    u8 *linked_bytes;
    s32 mask = ~2; /* matching form: keeps -3 in one register for both ANDs (plain &= ~2 compiles to andi 0xFD) */

    if (obj->f10 == 1) {
        obj->f05 = 4;
        obj->state = obj->state & 0x7F;
        pl = (PL_WORK *)Player_work;
        pl->f00 &= mask;
        linked_bytes = PS1_P(u8, obj->f28);
        *linked_bytes &= mask;
        Pool_defer_class40_free(PS1_P(u8, obj->f24));
        Scene_spawn_record(St17_scene_03_mode_2_spawn_record);
        St17_set_stage17_entry_request_saved_pose_a(Stage_request, 2);
    }
}

/* The scene 03 timeline cue table selects this empty callback.
 * St17_scene_03_after_load_cues word 17. */
void St17_step_scene_03_timeline_cue_01_group_01_idle(StgRec *unused_0) {}

/* The scene 03 timeline cue table selects this empty callback.
 * St17_scene_03_after_load_cues word 19. */
void St17_step_scene_03_timeline_cue_02_group_01_idle(StgRec *unused_0) {}

/* Timeline 03 (St17_scene_03_after_load_cues) group 1, cue 3: when f10 == 0, spawns the record St17_scene_03_cue_3_spawn_record through Scene_spawn_record. */
void St17_cue_timeline_03_spawn_record_1AA8(StgRec *obj) {
    if (obj->f10 == 0) {
        Scene_spawn_record(St17_scene_03_cue_3_spawn_record);
    }
}

/* When f10 == 0: Pool_defer_class40_free on the object whose address is the word at f38. */
void St17_cue_timeline_03_release_link_f38(StgRec *obj) {
    if (obj->f10 == 0) {
        Pool_defer_class40_free(PS1_P(u8, *(u32 *)&obj->f38));
    }
}


/* When f10 == 0x154: state |= 0x80 and Fade_start_task(0xA). */
void St17_cue_timeline_03_mask_80_and_request_0A(StgRec *obj) {
    if (obj->f10 == 0x154) {
        obj->state |= 0x80;
        Fade_start_task(0xA);
    }
}

/* Requests stage 0x17 at entry `entry`, placed at the player's saved pose: Stage_request_entry = entry,
 * D_800C356C[0] = -1, Stage_request_stage = 0x17, D_800C356D[0] = 0, D_800C3571[0] and D_800C3570[0] = 0xFF,
 * and D_800C3560, D_800C3562, D_800C3564, D_800C356A from PL_WORK savedPos x, y, z and savedRot y
 * (Player_work_saved_pos..EC, D_800B55F2). unused_0 is not used. _b in timeline_and_tint_scenes.c is the same code. */
void St17_set_stage17_entry_request_saved_pose_a(u8 *unused_0, s32 entry) {
    Stage_request_entry = entry;
    D_800C356C[0] = -1;
    Stage_request_stage = 0x17;
    D_800C356D[0] = 0;
    D_800C3571[0] = 0xFF;
    D_800C3570[0] = 0xFF;
    D_800C3560[0] = Player_work_saved_pos;
    D_800C3562[0] = D_800B55EA;
    D_800C3564[0] = D_800B55EC;
    D_800C356A[0] = D_800B55F2;
}

/* The display buffer D_80098934 points at (PS1-layout, partial): its ordering table head at 0x74. */
typedef struct {
    u8 pad0[0x74];
    u32 ot;
} StgDB;
PS1_LAYOUT(StgDB, 0x78);
extern u32 D_80098934[];

/* A full-screen tile (TILE, 0x10 bytes) whose grey level is the fade counter f0B (counts up to 0x1E), and the draw-mode word
 * (DR_MODE) at +0x28, both linked into the display buffer's ordering-table head (0x74) with addPrim. */
void St17_draw_subtractive_fade_tile(StgRec *obj) {
    TILE *tile;
    DR_MODE *dm;
    StgDB *db;
    /* NEEDED (formlint plain variants): local lvl: u8 -> s32: 1 differing lines.
     */
    u32 lvl;
    u8 *base;

    tile = PS1_P(TILE, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x70)));
    setlen(tile, 3);
    tile->code = 0x60;
    /* Matching form: the width, y, x, height stores keep the original order (swapping x/y, or grouping width/height before x/y, changes the listing). */
    tile->w = 0x140;
    tile->y0 = 0;
    tile->x0 = 0;
    tile->h = 0xF0;
    tile->code |= 2;
    lvl = obj->f0B;
    /* Matching form: the B/G/R stores are written in both arms (R/G/B order, or one set of stores after the branch, changes the listing). */
    if (lvl < 0x1E) {
        tile->b0 = lvl;
        tile->g0 = lvl;
        tile->r0 = lvl;
        obj->f0B += 1;
    } else {
        tile->b0 = 0x1E;
        tile->g0 = 0x1E;
        tile->r0 = 0x1E;
    }
    base = PS1_P(u8, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x70)));
    dm = (DR_MODE *)(base + 0x28); /* PS1-layout */
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x70)) = PS1_A(dm);
    SetDrawMode(dm, 0, 0, 0x4F, 0);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x70)) += 0x28;
    db = PS1_P(StgDB, D_80098934[0]);
    addPrim(&db->ot, tile);
    addPrim(&db->ot, dm);
}

extern u32 St17_sequence_pair_first_scripts_2B78[];
extern u32 St17_sequence_pair_second_scripts_2B78[];

/* Two byte scripts stepped together (the setters below load them): per script its address, the entry read now and the one
 * before, and the position in it. */
typedef struct {
    u32 script1;
    u32 script2;
    u8 cur1;
    u8 prev1;
    s8 idx1;
    u8 cur2;
    u8 prev2;
    s8 idx2;
} StgVoicePair;

extern StgVoicePair St17_sequence_pair_cursor_2B78[]; /* one record (unsized: St17_step_player_byte_script_pair steps it through a pointer) */

/* Clears the first script's position and entries (St17_sequence_pair_cursor_2B78 idx1, prev1, cur1) and sets its address =
 * St17_sequence_pair_first_scripts_2B78[script_index]. */
void Stg_sequence_pair_select_first_2B78(s32 script_index) {
    u32 *p = &St17_sequence_pair_first_scripts_2B78[script_index];

    St17_sequence_pair_cursor_2B78[0].idx1 = 0;
    St17_sequence_pair_cursor_2B78[0].prev1 = 0;
    St17_sequence_pair_cursor_2B78[0].cur1 = 0;
    St17_sequence_pair_cursor_2B78[0].script1 = *p;
}

/* Clears the second script's position and entries (St17_sequence_pair_cursor_2B78 idx2, prev2, cur2) and sets its address =
 * St17_sequence_pair_second_scripts_2B78[script_index]. */
void Stg_sequence_pair_select_second_2B78(s32 script_index) {
    u32 *p = &St17_sequence_pair_second_scripts_2B78[script_index];

    St17_sequence_pair_cursor_2B78[0].idx2 = 0;
    St17_sequence_pair_cursor_2B78[0].prev2 = 0;
    St17_sequence_pair_cursor_2B78[0].cur2 = 0;
    St17_sequence_pair_cursor_2B78[0].script2 = *p;
}

/* One step of the two byte scripts: each reads the entry after its position, 0x7E holds the position, 0x7F wraps it to the start,
 * anything else advances it; the entry now at each position is kept (cur, prev) and copied to the player's bytes 0x168 and 0x169
 * (`player` is Player_work, Player_work). */
void St17_step_player_byte_script_pair(PL_WORK *player) {
    StgVoicePair *voice = St17_sequence_pair_cursor_2B78;
    s8 next; /* s8: as s32 it is 22 lines off, 220 B against 224 B */

    /* the first script's position is read through the symbol, not voice, as the original does; script1 is read from voice twice, not cached in a
     * local: the cached form is 220 B against 224 B (6 lines differ) */
    next = *(s8 *)(St17_sequence_pair_cursor_2B78[0].idx1 + 1 + PS1_P(u8, voice->script1));
    if (next != 0x7E) {
        if (next == 0x7F) {
            St17_sequence_pair_cursor_2B78[0].idx1 = 0;
        } else {
            St17_sequence_pair_cursor_2B78[0].idx1 = St17_sequence_pair_cursor_2B78[0].idx1 + 1;
        }
    }
    voice->prev1 = voice->cur1 = *(PS1_P(u8, voice->script1) + voice->idx1);
    /* script2 is read from voice twice, not cached in a local: the cached form is 220 B against 224 B (7 lines differ) */
    next = *(s8 *)(voice->idx2 + 1 + PS1_P(u8, voice->script2));
    if (next != 0x7E) {
        if (next == 0x7F) {
            voice->idx2 = 0;
        } else {
            voice->idx2 = voice->idx2 + 1;
        }
    }
    voice->prev2 = voice->cur2 = *(PS1_P(u8, voice->script2) + voice->idx2);
    player->f168 = voice->cur1;
    player->f169 = voice->cur2;
}

extern u32 St17_scene_data_06_phases[];

/* Runs the handler of a stage record: calls the function that the table St17_scene_data_06_phases holds at the record's byte f04 (offset 0x04), with the record as its argument. */
/* Calls this record's f04-indexed table entry with the record. */
void Stg_dispatch_f04_c(StgRec *obj) {
    PS1_FN(StgFn, St17_scene_data_06_phases[obj->f04])(obj);
}

extern u8 St17_scene_06_first_spawn_record[];
extern u8 St17_scene_06_second_spawn_record[];
extern u8 St17_scene_06_camera_commands[];
extern u8 St17_scene_06_cues[];

/* Starts the pre-battle scene, waiting for the CD drive and player setup.
 * Queues data ID 0x20010006 and advances the phase after the drive clears. */
void St17_queue_scene_data_06(StgRec *scene) {
    PL_WORK *player = (PL_WORK *)Player_work;

    switch (scene->f05) {
    case 0:
        Pool_apply_flags(0x5E, 0x80);
        Camera_init_scene_motion(0, 0, 0);
        D_800BC7F0 = PS1_A(St17_scene_06_camera_commands);
        ((StgHdlRec *)scene)->script_record = PS1_A(St17_scene_06_cues);
        STG_SET_BYTE_QUAD(scene->f0C, scene->f0D, scene->f0E, scene->f0F, 0, 0, 0, 0);
        Scene_spawn_record(St17_scene_06_first_spawn_record);
        scene->state = 0x80;
        scene->f05 = scene->f05 + 1;
        break;
    case 1:
        Scene_spawn_record(St17_scene_06_second_spawn_record);
        scene->f05 = scene->f05 + 1;
        /* fall through */
    case 2:
        if (Actor_end_check((u8 *)player) != 0) {
            player->kind = 3;
            player->f09 = 1;
            player->carry = 1;
            player->f74 = 0;
            player->fBD = player->fBD | 0x10;
            player->f00 = player->f00 | 3;
            player->carry_addr = scene->f24;
            /* matching form: the saved vectors are stored interleaved, nonzero components before the zero ones (grouping them by vector changes 12 lines) */
            player->savedPos.y = -0x29C1;
            player->savedPos.z = -0x100;
            player->savedFix.y = 0xD63F0000;
            player->savedFix.z = (u32)0xFF << 0x18;
            player->savedRot.y = 0x400;
            player->savedPos.x = 0;
            player->savedFix.x = 0;
            player->savedRot.x = 0;
            player->savedRot.z = 0;
            player->f448 = 0x30;
            Fade_start_task(1);
            scene->f05 = scene->f05 + 1;
        }
        break;
    case 3:
        if (Fade_timer == 0) {
            Cd_enqueue_4_id(0x20010006);
            scene->f05 = 0;
            scene->f06 = 0;
            scene->f07 = 0;
            scene->f04 = scene->f04 + 1;
        }
        break;
    }
    if (Scene_check_skip_request() != 0) {
        scene->state = scene->state | 1;
    }
    Camera_step_scene_script();
    Scene_step_script_record();
}

extern u8 St17_scene_06_after_load_camera_commands[];
extern u8 St17_scene_06_after_load_cues[];

/* Dispatch the scene-data 06 timeline after the CD request is ready.
 * Install its text and cue tables and step handler 1 until the state
 * requests an advance or the script reaches its end marker. */
void St17_step_scene_data_06_timeline(StgRec *controller) {
    u8 state;

    switch (controller->f05) {
    case 0:
        Camera_step_scene_script();
        if (Cd_is_reading() != 0) {
            Scene_reset_script_counters();
            D_800BC7F0 = PS1_A(St17_scene_06_after_load_camera_commands);
            ((StgHdlRec *)controller)->script_record = PS1_A(St17_scene_06_after_load_cues);
            controller->f05 = 1;
            controller->state = controller->state & 0x7F;
        }
        break;
    case 1:
        PS1_FN(StgFn, PS1_P(u32, ((StgHdlRec *)controller)->script_record)[1])(controller);
        state = controller->state;
        if (!(state & 0x80) && (state & 1)) {
            controller->state = state | 2;
            Fade_start_task(8);
            controller->f05 = 0;
            controller->f04 = controller->f04 + 1;
        }
        Camera_step_scene_script();
        break;
    case 2:
        PS1_FN(StgFn, PS1_P(u32, ((StgHdlRec *)controller)->script_record)[1])(controller);
        Camera_step_scene_script();
        break;
    case 3:
        if (controller->f08 != 0xFF) {
            PS1_FN(StgFn, PS1_P(u32, ((StgHdlRec *)controller)->script_record)[1])(controller);
            state = controller->state;
            if (!(state & 0x80) && (state & 1)) {
                Fade_start_task(8);
                controller->f05 = 0;
                controller->f04 = controller->f04 + 1;
            }
        } else {
            controller->f05 = 0;
            controller->f04 = controller->f04 + 1;
        }
        Camera_step_scene_script();
        break;
    }
    if (Scene_check_skip_request() != 0) {
        controller->state = controller->state | 1;
    }
    Scene_step_script_record();
}

/* Prepares the player and screen effect for stage 0x17 area 3.
 * When state mask 0x02 is set, waits for the CD cue 0xB1 before requesting the scene. */
void St17_start_playable_scene_with_cue_B1(StgRec *scene) {
    PL_WORK *player = (PL_WORK *)Player_work;

    switch (scene->f05) {
    case 0:
        if (Fade_timer == 0) {
            player->kind = 3;
            player->f09 = 1; /* stored here, ahead of the saved-position words, so the constant 1 is loaded first as in the original */
            player->savedPos.y = -0x5C1;
            player->savedFix.y = 0xFA3F0000;
            player->savedPos.x = 0;
            player->savedPos.z = 0;
            player->savedFix.x = 0;
            player->savedFix.z = 0;
            player->savedRot.z = 0;
            player->savedRot.x = 0;
            player->savedRot.y = 0x800;
            player->f448 = 0;
            player->fBD |= 0x10;
            Fog_first_setup();
            D_800A395C = 1;
            Camera_reset_to_player();
            Cd_enqueue_2(0, 1, 0);
            if (scene->state & 2) {
                Cd_enqueue_6(0xB1);
            }
            scene->f05 += 1;
        }
        break;
    case 1:
        Actor_work_clear((u8 *)player);
        player->carry = 0;
        player->f00 &= 0xFC;
        Pool_apply_flags(0x5E, 0x80);
        if (scene->state & 2) {
            scene->f05 = 2;
        } else {
            scene->f05 = 3;
        }
        break;
    case 2:
        if (Cd_is_busy() == 0) {
            scene->f05 += 1;
        }
        break;
    case 3:
        D_800C356C[0] = -1;
        Stage_request_stage = 0x17;
        Stage_request_entry = 3;
        D_800C3562[0] = -0x5C1;
        D_800C356A[0] = 0x800;
        D_800C3560[0] = 0;
        D_800C3564[0] = 0;
        D_800C356D[0] = 0;
        D_800C3571[0] = 0xFF;
        D_800C3570[0] = 0xFF;
        player->fBD |= 0x40;
        scene->f00 = 0;
        break;
    }
}

/* The scene 06 timeline cue table selects this empty callback.
 * St17_scene_06_after_load_cues word 1. */
void St17_step_scene_06_timeline_cue_00_idle(StgRec *unused_0) {}

/* The scene 06 timeline cue table selects this empty callback.
 * St17_scene_06_after_load_cues word 3. */
void St17_step_scene_06_timeline_cue_01_idle(StgRec *unused_0) {}

extern u8 St17_scene_06_mode_1_spawn_records[];
void St17_set_stage17_entry_request_saved_pose_b(u8 *unused_0, s32 entry);

/* When f10 == 0: the player's f448 = 0, mask ~2 cleared from the player's f00 and from byte 0 of
 * the f24 and f28 objects, Scene_spawn_record on St17_scene_06_mode_1_spawn_records and St17_scene_06_mode_1_spawn_records + 0x14,
 * St17_set_stage17_entry_request_saved_pose_b(Stage_request, 1). Otherwise, when f10 == 1: obj = Pool_take_classC0_object() and, if it is
 * nonnull, its byte 0 = 1, byte 2 = 6 and byte 0xF = 0. */
void St17_cue_timeline_06_spawn_records_and_set_mode_1(StgRec *record) {
    StgFxNode *obj;
    StgRec *link;
    s32 mask;
    PL_WORK *pl;

    if (record->f10 == 0) {
        mask = ~2; /* a register mask shared by the three clears; literal ~2 each time compiles differently */
        pl = (PL_WORK *)Player_work;
        pl->f448 = 0;
        pl->f00 &= mask;
        link = PS1_P(StgRec, record->f24);
        link->f00 &= mask;
        link = PS1_P(StgRec, record->f28);
        link->f00 &= mask;
        Scene_spawn_record(St17_scene_06_mode_1_spawn_records);
        Scene_spawn_record(St17_scene_06_mode_1_spawn_records + 0x14);
        St17_set_stage17_entry_request_saved_pose_b(Stage_request, 1);
    } else if (record->f10 == 1) {
        obj = (StgFxNode *)Pool_take_classC0_object();
        if (obj != NULL) {
            obj->flag = 1;
            obj->kind = 6;
            obj->f0F = 0;
        }
    }
}

/* When f10 == 0: the player's f00 |= 2; byte 0 of the f24 object |= 2 and its byte +8 += 1; byte 0
 * of the f28 object |= 2; Pool_defer_class40_free on the f2C object, Pool_defer_class20_free on the f30 object; f2C
 * and f30 = 0; St17_set_stage17_entry_request_saved_pose_b(Stage_request, 3). */
void St17_cue_timeline_06_release_links_and_set_mode_3(StgRec *record) {
    u8 *obj;
    u8 *other;
    /* NEEDED (formlint plain variants): local count: u8 -> u32: 4 differing lines. local count: u8
     * -> s32: 4 differing lines.
     */
    u8 count;
    PL_WORK *pl;

    obj = PS1_P(u8, record->f24);
    if (record->f10 == 0) {
        pl = (PL_WORK *)Player_work;
        pl->f00 |= 2;
        count = obj[8] + 1; /* read first and stored last: kept for the match (plain obj[8] += 1 stores in the other order) */ /* PS1-layout */
        obj[0] |= 2; /* PS1-layout */
        obj[8] = count; /* PS1-layout */
        other = PS1_P(u8, record->f28);
        other[0] |= 2; /* PS1-layout */
        Pool_defer_class40_free(PS1_P(u8, record->f2C));
        Pool_defer_class20_free(PS1_P(u8, record->f30));
        record->f2C = 0;
        record->f30 = 0;
        St17_set_stage17_entry_request_saved_pose_b(Stage_request, 3);
    }
}

/* When f10 == 0: f08 += 1 on the record at f24. */
void St17_cue_timeline_06_advance_link_f08(StgRec *obj) {
    if (obj->f10 == 0) {
        PS1_P(StgRec, obj->f24)->f08 += 1;
    }
}
