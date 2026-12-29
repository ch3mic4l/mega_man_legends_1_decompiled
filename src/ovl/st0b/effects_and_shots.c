/* DATA-OK: decompiled overlay code, not a data dump. The hex literals are record offsets, flag masks, jump-case values and instruction immediates read from the asm; the 1,024-literal limit is passed only because the file is long (3,400+ lines of code). */
#include "common.h"
#include "gamehelpers.h"
#include "nearobj.h"
#include "ps1ptr.h"
#include "psyq/libgte.h"
#include "stgturn.h"
#include "stgmove.h"
#include "ovl/stgrec.h"
#include "ovl/stgring.h"
#include "objhdr.h"
#include "stgqueue.h"
#include "psyq/libc.h"
#include "memmap.h"
#include "scene.h"
#include "playerpos.h"
#include "plwork.h"
#include "actorhelpers.h"
#include "ovl/stganim.h"
#include "bearing.h"
#include "stgreq_ids.h"
#include "stage_id.h"
void Stg_dispatch_fading_particle_state(StgRec *);
void Stg_particle_emitter_step(StgRec *rec);
void Stg_particle_fade_step(StgRec *);
void Actor_anim_select_yaw_pose(u8 *, s32, s32);
void Table_lookup_entry_stage(u8 *, u8 *);
void Stg_init_script_pair_cursor_b(void *, StgTabRec *, s32);
void Stg_init_script_pair_cursor(void *, StgTabRec *, s32);
void Stg_init_script_pair_cursor_c(void *, StgTabRec *, s32);
void Stg_init_script_pair_cursor_d(void *, StgTabRec *, s32);
s16 Stg_near_move_speed(StgRec *, s32);
void Moji_work_stop_all(void);
s32 Moji_start_stage_message(s32, s32);
extern s8 Game_work;
void Stg_fx_spawn_kind5_at_pos(void *rec);
void St0b_free_multi_part_actor_and_child(StgRec *rec);
void Scene_advance_script_record(void);
void Pool_defer_classC0_free(u8 *rec);
void Pool_release_small_effect(u8 *rec);
void Pool_defer_class20_free(u8 *rec);
u8 *Scene_spawn_record(u8 *spawn_record);
extern u8 St0b_boat_arrival_second_spawn_record[];
extern u8 St0b_pool_20_handler_rows[];
extern u8 St0b_pool_40_handler_rows[];
extern u8 St0b_pool_60_handlers[];
extern u8 St0b_effect_kind_handlers[];
extern u8 St0b_pool_C0_handlers[];
extern u8 St0b_pool_E0_handlers[];
void Stg_install_kind_handlers(void);
void Scene_clear_spawned_actor_tracking(void);
extern s32 D_800989FC;
void St0b_reset_spawn_tracking_and_entry_word(void);
extern s8 D_800C1B62[];
extern s8 D_800C1B61[];
extern u32 St0b_area_handler_rows[];
extern u8 D_800989F8[];
void Stg_area_row_handler_run(void);
s32 Sce_flag_test(u32 flag);
void St0b_step_lake_flag_transition(StgRec *scene);
void St0b_step_lake_flag_1D_transition(StgRec *area);
void Scene_spawn_list(void *);
extern u8 St0b_entry_2_spawn_list[];
void St0b_spawn_list_set_FF_97D4_2(StgRec *rec);
extern u32 St0b_lake_entry_scene_phases[];
void Stg_dispatch_f04(StgRec *obj);
void Cd_enqueue_2(s32, s32, s32);
void Cd_enqueue_6(s32 file);
s32 Cd_is_busy(void);
void Pool_apply_flags(s32 a, s32 b);
void Fog_first_setup(void);
void Camera_reset_to_player(void);
void Actor_work_clear(u8 *actor);
extern u8 D_800A395C;
extern u8 Player_work_carry;
extern s16 Fade_timer;
void St0b_load_lake_stage_request_placed(s32, s32);
void Camera_step_scene_script(void);
void Scene_step_script_record(void);
void St0b_step_lake_stage_reload_request(StgRec *rec);
void Stg_draw_color_overlay_a(u8 r, u8 g, u8 b, u16 t);
extern u8 St0b_scene_overlay_level;
void St0b_step_scene_overlay_fade(StgHdlRec *h);
void St0b_cue_mode_2_then_clear_f0D_at_28_32(StgHdlRec *h);
void Pool_defer_class40_free(u8 *rec);
void St0b_cue_release_actors_and_reload_stage(StgHdlRec *h);
extern u8 St0b_lake_entry_scene_cue_spawn_records[];
void St0b_cue_spawn_five_entries(StgHdlRec *h);
extern u8 St0b_lake_entry_scene_spawn_records[];
void St0b_cue_release_five_and_spawn_three_actors(StgHdlRec *h);
void St0b_cue_clear_f0D_at_0A(StgHdlRec *h);
void St0b_cue_set_two_actor_modes(StgHdlRec *h);
void St0b_cue_child_mode_5(StgHdlRec *h);
extern s16 D_800C3560;
extern s16 D_800C3562;
extern s16 D_800C3564;
extern s16 D_800C356A;
extern s8 D_800C356C;
extern s8 D_800C356D;
extern u8 D_800C3570;
extern u8 D_800C3571;
extern u32 St0b_boat_arrival_scene_phases[];
void Stg_dispatch_f04_b(StgRec *obj);
void St0b_cue_set_actor_mode_2(StgHdlRec *h);
void St0b_step_cue_set_child_mode_2(StgHdlRec *h);
void St0b_cue_set_actor_mode_3(StgHdlRec *h);
void St0b_cue_set_actor_mode_4(StgHdlRec *h);
void Fade_start_task(u32);
void Stg_spawn_lake_scene_effects(StgRec *);
void St0b_load_lake_stage_request(s8 entry);
extern u8 St0b_boat_arrival_fourth_spawn_record[];
void St0b_cue_release_actors_request_stage0b_entry5(StgHdlRec *h);
void St0b_cue_actor_and_spawn(StgHdlRec *h);
void St0b_cue_increment_actor_f0D(StgHdlRec *h);
void Pool_defer_class60_free(u8 *rec);
extern u8 St0b_boat_arrival_scene_spawn_records[];
void St0b_cue_release_actors_request_stage0b_entry1(StgHdlRec *h);
void St0b_cue_set_actor_mode_7_clear_second_f0D(StgHdlRec *h);
extern u8 St0b_boat_arrival_third_spawn_record[];
void St0b_cue_swap_actors_spawn_seven_request_entry5(StgHdlRec *h);
extern u32 St0b_boat_shop_scene_phases[];
void Stg_dispatch_f04_c(StgRec *obj);
void Stg_scene_run_until_fade_done(StgRec *h);
void St0b_advance_scene_script_record_26E4(StgHdlRec *handler);
void Actor_anim_tick_b(void *rec);
void Stg_step_model_row_halfword_script_pair_rows_10_12(void *, void *);
extern u32 St0b_variant_script_actor_mode_handlers[];
void St0b_variant_script_actor_update(ObjHdr *h);
void St0b_init_variant_script_actor(StgRec *rec);
extern s32 D_800C4C58;
void St0b_step_animation_8_script_rows_3_0(StgRec *rec);
void St0b_step_animation_9_script_rows_1_2_5(StgRec *rec);
void St0b_step_animation_0a_script_cues(StgRec *actor);
extern u8 D_800C4C51;
void St0b_step_animation_0b_variant_script_cues(StgRec *actor);
extern u32 St0b_first_model_row_sequences[];
extern u32 St0b_second_model_row_sequences[];
void Stg_step_model_row_halfword_script_pair_rows_10_12_b(void *, void *);
extern u32 St0b_script_actor_A570_mode_handlers[];
void St0b_script_actor_A570_update(ObjHdr *h);
void St0b_step_animation_1_script_rows_1_0(StgRec *rec);
void St0b_start_mode_3_anim_2_script_row_B(StgRec *rec);
void St0b_idle_animation_script_4(StgRec *unused);
void St0b_step_animation_3_script_cues(StgRec *rec);
extern u32 St0b_first_model_row_sequences_b[];
extern u32 St0b_second_model_row_sequences_b[];
void Stg_step_model_row_halfword_script_pair_2A_40_a(void *, void *);
extern u32 St0b_lake_cued_actor_mode_handlers[];
void St0b_lake_cued_actor_update(ObjHdr *h);
void St0b_step_animation_8_script_rows_1_0(StgRec *rec);
void St0b_start_animation_A_script_row_3(StgRec *rec);
void St0b_step_animation_B_script_rows_4_5(StgRec *rec);
void Stg_step_lake_actor_timed_cues(StgRec *actor);
void St0b_idle_lake_cued_actor_7(StgRec *unused);
extern s32 St0b_first_model_row_sequences_c[];
extern s32 St0b_second_model_row_sequences_c[];
void Stg_step_model_row_halfword_script_pair_2A_40_b(void *, void *);
extern u8 D_800C4C4F;
extern u32 St0b_payload_script_actor_mode_handlers[];
void St0b_step_mode_and_payload(ObjHdr *h);
void St0b_step_animation_1_script_cues(StgRec *rec);
void St0b_step_animation_2_script_rows_3_2(StgRec *rec);
void Table_lookup_entry_stage(u8 *rec, u8 *key);
void St0b_start_mode_4_anim_3(StgRec *rec);
void St0b_step_animation_3_script_rows_4_5_4(StgRec *rec);
void St0b_step_animation_4_script_cues(StgRec *rec);
void St0b_step_animation_5_script_cues(StgRec *rec);
void St0b_step_animation_6_script_rows_9_A(StgRec *rec);
void St0b_step_animation_7_script_rows_9_B(StgRec *rec);
void Table_lookup_entry_alt(u8 *rec, u8 *key);
void St0b_start_animation_0_script_row_0(StgRec *rec);
extern s32 St0b_first_model_row_sequences_d[];
extern s32 St0b_second_model_row_sequences_d[];
void Stg_advance_from_state_0_clear_fAC(StgRec *rec);
void St0b_spawn_burst_at_sub_point(StgRec *rec);
void St0b_on_part_4_destroyed(StgRec *rec);
void St0b_free_multi_part_actor_and_child_70B0(void *rec);
void St0b_init_actor_anim_0_mode_1(StgRec *rec, s32 *unused);
void St0b_step_drift_x_and_up(StgRec *rec, s32 *unused);
void St0b_idle_drift_actor_3(StgRec *unused, s32 *unused1);
extern u32 St0b_near_actor_handlers[];
void Stg_near_actor_run(ObjHdr *hdr);
void Stg_near_actor_release(StgRec *rec);
extern u32 St0b_idle_state_handlers[];
void Stg_idle_run(StgRec *obj);
extern u8 St0b_idle_wait_delays[][16];
s32 Stg_near_stand_anim(s32);
void Stg_idle_wait_start(StgRec *rec);
s32 Stg_near_action_anim(s32);
void Stg_idle_wait(StgRec *rec);
void Stg_idle_action_end(StgRec *rec);
void Stg_idle_anim_wait(StgRec *rec);
extern u32 St0b_near_mode1_state_handlers[];
void Stg_near_mode1_run(StgRec *obj);
void Stg_near_mode1_begin(StgRec *rec);
extern u8 St0b_near_mode1_delays[][16];
extern u8 St0b_near_mode1_action_choices[];
s32 Stg_near_walk_anim(u8);
extern u8 St0b_near_mode1_turn_delays[];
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
extern u32 St0b_near_mode2_state_handlers[];
void Stg_near_mode2_run(StgRec *obj);
void Stg_near_mode2_begin(StgRec *rec);
extern u8 St0b_near_mode2_delays[][16];
extern u8 St0b_near_mode2_action_choices[];
void Stg_near_mode2_pick(StgRec *rec);
void Stg_near_mode2_wait(StgRec *hdr);
void Stg_near_mode2_turn_around(StgRec *rec);
void Stg_near_mode2_blocked_wait(StgRec *rec);
extern u32 St0b_wander_state_handlers[];
void Stg_wander_run(StgRec *obj);
void Stg_wander_init(StgRec *rec);
void Stg_wander_wait(StgRec *hdr);
void Stg_wander_circle(StgRec *rec);
void Stg_wander_turn(StgRec *rec);
void Stg_wander_turn_away(StgRec *rec);
extern u32 St0b_near_mode4_step_handlers[];
void Stg_near_mode4_run(StgRec *obj);
void Player_post_request(s32, s32, s32, s32);
void Stg_near_mode4_face_begin(StgRec *obj);
extern u32 D_80098A58;
extern s8 D_800987B0[];
void Stg_near_mode4_face_track(StgRec *obj);
void Stg_near_mode4_face_anim_wait(StgRec *rec);
u8 Stg_near_face_skip_turn_back(StgRec *);
void Stg_near_mode4_face_end(StgRec *obj);
extern u32 St0b_near_mode5_step_handlers[];
void Stg_near_mode5_run(StgRec *obj);
void Stg_near_mode5_face_begin(StgRec *obj);
void Stg_near_mode5_face_track(StgRec *obj);
void Stg_near_mode5_face_end(StgRec *obj);
extern u32 St0b_near_mode6_step_handlers[];
void Stg_near_mode6_run(StgRec *obj);
void Stg_near_mode6_begin(StgRec *rec);
void Stg_near_mode6_behind_wait(StgRec *rec);
void Stg_near_mode6_behind_end(StgRec *rec);
extern u32 St0b_near_mode7_step_handlers[];
void Stg_near_mode7_run(StgRec *obj);
u32 Camera_is_blending(void);
void Stg_near_mode7_request_post(StgRec *rec);
s32 Camera_move_end_scene_restore(void);
void Stg_near_mode7_face_track(StgRec *rec);
void Stg_near_mode7_play_wait(StgRec *rec);
extern u8 D_800B51B9;
extern u8 D_800B51BA;
void Stg_near_mode7_face_end(StgRec *rec);
extern u32 St0b_near_mode8_step_handlers[];
void Stg_near_mode8_run(StgRec *obj);
void Stg_near_mode8_face_begin(StgRec *rec);
void Stg_near_mode8_face_track(StgRec *rec);
void Stg_near_mode8_face_end(StgRec *rec);
extern u32 D_800B5334;
void Stg_near_selected_mode_set(StgRec *rec);
extern u8 St0b_near_walk_speeds[];
void Stg_set_f89_low6(StgRec89 *rec, s32 value);
extern u32 St0b_spark_group_kinds[];
void Stg_spark_class_run(ObjHdr *h);
void Stg_spark_entry_step_and_draw(StgRec *rec, s32 row, s32 slot);

/* Loop over i = 0..5. Each pass sets byte +0 of state_data to 1 when i < 3, else 2. The flag is mask
 * 0x01, 0x02 or 0x04 of the byte at +0xC of rec for i = 0..2, and of the byte at +0xD for i =
 * 3..5. Flag set: n = state_data byte [4 + i] >> 3, calls Stg_spark_entry_step_and_draw(state_data, i, j) for j < n, then
 * increments that byte while it is below 0x40. Flag clear: when that byte is >= 8, sets it to 7
 * and clears byte +4, byte +5 and the halfword at +6 of the eight 0x10-byte entries at state_data + i
 * * 0x80 + 0x14. */
void Stg_spark_groups_step_six(StgRec *rec, s32 *state_data) {
    s32 flag;
    u8 i; /* asm: `andi v0,s2,0xff` narrows the counter (s2) that an addiu steps */
    u8 j; /* asm: `andi v0,s2,0xff` narrows the counter (s2) that an addiu steps */
    u8 n;
    u8 *p;
    u8 *e;

    flag = 0;
    i = 0;
    do {
        ((StgRec *)state_data)->f00 = (i < 3) ? 1 : 2;
        switch (i) {
        case 0:
            flag = *((u8 *)rec + 0xC) & 1; /* PS1-layout */
            break;
        case 1:
            flag = (*((u8 *)rec + 0xC) >> 1) & 1; /* PS1-layout */
            break;
        case 2:
            flag = (*((u8 *)rec + 0xC) >> 2) & 1; /* PS1-layout */
            break;
        case 3:
            flag = *((u8 *)rec + 0xD) & 1; /* PS1-layout */
            break;
        case 4:
            flag = (*((u8 *)rec + 0xD) >> 1) & 1; /* PS1-layout */
            break;
        case 5:
            flag = (*((u8 *)rec + 0xD) >> 2) & 1; /* PS1-layout */
            break;
        }
        if (flag & 0xFF) {
            n = *((u8 *)state_data + i + 4) >> 3; /* PS1-layout */
            for (j = 0; j < n; j++) {
                Stg_spark_entry_step_and_draw((StgRec *)state_data, i, j);
            }
            if (*((u8 *)state_data + i + 4) < 0x40) { /* PS1-layout */
                *((u8 *)state_data + i + 4) += 1; /* PS1-layout */
            }
        } else {
            p = (u8 *)state_data + i; /* PS1-layout */
            if (p[4] >= 8) {
                p[4] = 7;
                j = 0;
                do {
                    e = (u8 *)state_data + ((((u32)i) << 7) + 0x14) + j * 0x10; /* PS1-layout */
                    e[4] = 0;
                    e[5] = 0;
                    *(u16 *)(e + 6) = 0;
                    j++;
                } while (j < 8);
            }
        }
        i++;
    } while (i < 6);
}

/* Does nothing when state_data->f03 is 0. Otherwise loops i = 0.. while i < state_data->f03 (rechecked each
 * pass). The flag is mask (1 << i) of the byte at +0xC of rec (i = 0..5). Flag set: n = state_data
 * byte [4 + i] >> 3, calls Stg_spark_entry_step_and_draw(state_data, i, j) for j < n, then increments that byte while
 * it is below 0x40. Flag clear: when that byte is >= 8, sets it to 7 and clears byte +4, byte +5
 * and the halfword at +6 of the eight 0x10-byte entries at state_data + i * 0x80 + 0x14. */
void Stg_spark_groups_step(StgRec *rec, s32 *state_data) {
    s32 flag;
    /* i, j and n stay u8 like the original's byte counters: widening them changes 43, 33 and 7 listing lines */
    u8 i; /* asm: `andi v1,s2,0xff` narrows the counter (s2) that an addiu steps */
    u8 j; /* asm: `andi v1,s2,0xff` narrows the counter (s2) that an addiu steps */
    u8 n;
    u8 *p;
    u8 *e;

    flag = 0;
    i = 0;
    if (((StgRec *)state_data)->f03 != 0) {
        do {
            switch (i) {
            case 0:
                flag = *((u8 *)rec + 0xC) & 1; /* PS1-layout */
                break;
            case 1:
                flag = (*((u8 *)rec + 0xC) >> 1) & 1; /* PS1-layout */
                break;
            case 2:
                flag = (*((u8 *)rec + 0xC) >> 2) & 1; /* PS1-layout */
                break;
            case 3:
                flag = (*((u8 *)rec + 0xC) >> 3) & 1; /* PS1-layout */
                break;
            case 4:
                flag = (*((u8 *)rec + 0xC) >> 4) & 1; /* PS1-layout */
                break;
            case 5:
                flag = (*((u8 *)rec + 0xC) >> 5) & 1; /* PS1-layout */
                break;
            }
            if (flag & 0xFF) { /* the mask stays for the match: testing plain flag changes five lines */
                n = *((u8 *)state_data + i + 4) >> 3; /* PS1-layout */
                for (j = 0; j < n; j++) {
                    Stg_spark_entry_step_and_draw((StgRec *)state_data, i, j);
                }
                if (*((u8 *)state_data + i + 4) < 0x40) { /* PS1-layout */
                    *((u8 *)state_data + i + 4) += 1; /* PS1-layout */
                }
            } else {
                p = (u8 *)state_data + i; /* PS1-layout */
                if (p[4] >= 8) { /* PS1-layout */
                    p[4] = 7; /* PS1-layout */
                    j = 0;
                    do {
                        e = (u8 *)state_data + ((((u32)i) << 7) + 0x14) + j * 0x10; /* PS1-layout */
                        e[4] = 0; /* PS1-layout */
                        e[5] = 0; /* PS1-layout */
                        *(u16 *)(e + 6) = 0; /* PS1-layout */
                        j++;
                    } while (j < 8);
                }
            }
            i++;
        } while (i < ((StgRec *)state_data)->f03);
    }
}

/* For each of six table counters, calls Stg_spark_entry_step_and_draw for its active
 * entries, then advances the counter up to 0x40. Increments table word 3;
 * the record argument is unused and the owning object is unknown. */
void Stg_spark_groups_step_six_always(StgRec *unused, s32 *table) { /* the table's type; the bytes are read through byte views */
    u8 row_index; /* matching: byte-sized row_index, entry_index and entry_count (widening row_index/entry_index changes 39 listing lines and the size, widening entry_count five); asm: `andi v0,s1,0xff` narrows the counter (s1) that an addiu steps */
    u8 entry_index; /* asm: `andi v0,s1,0xff` narrows the counter (s1) that an addiu steps */
    u8 entry_count;

    for (row_index = 0; row_index < 6; row_index++) {
        entry_count = ((u8 *)table + row_index)[4] >> 3; /* PS1-layout */
        for (entry_index = 0; entry_index < entry_count; entry_index++) {
            Stg_spark_entry_step_and_draw((StgRec *)table, row_index, entry_index);
        }
        if (((u8 *)table + row_index)[4] < 0x40) { /* PS1-layout */
            ((u8 *)table + row_index)[4]++;
        }
    }
    table[3]++;
}

typedef void StgSubFn(StgRec *, s32);
typedef void StgSubFn2(s32, s32);
extern u32 St0b_spark_motion_handlers[];
extern u32 St0b_spark_packet_writers[];

/* The entry is at rec + (row & 0xFF) * 0x80 + 0x14 + (slot & 0xFF) * 0x10. Calls
 * St0b_spark_motion_handlers[(s8)f00](rec, entry); when mask (1 << (row & 0xFF)) of f01 is set, also calls
 * St0b_spark_packet_writers[(s8)f0B](entry, f10). */
void Stg_spark_entry_step_and_draw(StgRec *rec, s32 row, s32 slot) {
    s32 slot_off;
    s32 row_idx;
    u8 *entry;
    u8 *row_base;

    /* & 0xFF kept: without it 1 differing line (formlint) */
    row_idx = row & 0xFF;
    row_base = (u8 *)rec + (((u32)row_idx << 7) + 0x14);
    slot_off = (slot & 0xFF) * 0x10;
    entry = row_base + slot_off;
    PS1_FN(StgSubFn, St0b_spark_motion_handlers[(s8)rec->f00])(rec, (s32)PS1_A(entry));
    if ((rec->f01 >> row_idx) & 1) {
        PS1_FN(StgSubFn2, St0b_spark_packet_writers[(s8)rec->f0B])((s32)PS1_A(entry), rec->f10);
    }
}

/* Spark update with r = rand(). Phase 0: phase++, life = 0x40 - (r & 7), f8 = 0x40 - ((r >> 2) &
 * 7), step = 0, and fA, fC, fE = the source position's x - ((r >> 4) & 0x1F), y, z - ((r >> 6) &
 * 0x1F); then returns. Otherwise: step += 2, life--, f8 += 2, fC -= 8 + (r & 7), fE += 0x10 +
 * ((r >> 2) & 7); phase = 0 when life reaches 0. */
void Stg_spark_step_rise_drift_z(StgRec *unused, s32 spark_addr) {
    s32 r;
    s32 t;

    r = rand();
    if (PS1_P(StgSpark, spark_addr)->phase == 0) {
        PS1_P(StgSpark, spark_addr)->phase++;
        t = (s32)((u32)r << 0x10);
        PS1_P(StgSpark, spark_addr)->life = 0x40 - (r & 7);
        PS1_P(StgSpark, spark_addr)->radius = 0x40 - ((t >> 0x12) & 7);
        PS1_P(StgSpark, spark_addr)->step = 0;
        PS1_P(StgSpark, spark_addr)->x = PS1_P(StgPos, PS1_P(StgSpark, spark_addr)->src)->x - ((t >> 0x14) & 0x1F);
        PS1_P(StgSpark, spark_addr)->y = PS1_P(StgPos, PS1_P(StgSpark, spark_addr)->src)->y;
        PS1_P(StgSpark, spark_addr)->z = PS1_P(StgPos, PS1_P(StgSpark, spark_addr)->src)->z - ((t >> 0x16) & 0x1F);
        return;
    }
    PS1_P(StgSpark, spark_addr)->step += 2;
    PS1_P(StgSpark, spark_addr)->life--;
    PS1_P(StgSpark, spark_addr)->radius += 2;
    PS1_P(StgSpark, spark_addr)->y = PS1_P(StgSpark, spark_addr)->y - (8 + (r & 7));
    PS1_P(StgSpark, spark_addr)->z = PS1_P(StgSpark, spark_addr)->z + 0x10 + (((u32)r >> 2) & 7);
    if (PS1_P(StgSpark, spark_addr)->life == 0) {
        PS1_P(StgSpark, spark_addr)->phase = 0;
    }
}

/* The same function as st17's Stg_spark_step_rise_drift_neg_x_z (identical asm: tools/families.py). */
/* Starts or advances the spark addressed by the second argument.
 * Random values initialize its life, size and position, then drive its drift;
 * zero life resets its phase. The owner argument is unused. */
void Stg_spark_step_rise_drift_neg_x_z(StgRec *unused_owner, s32 spark_address) {
    s32 random_value;

    random_value = rand();
    if (PS1_P(StgSpark, spark_address)->phase == 0) {
        PS1_P(StgSpark, spark_address)->phase++;
        PS1_P(StgSpark, spark_address)->life = 0x40 - (random_value & 7);
        PS1_P(StgSpark, spark_address)->radius = 0xC4 - (((s16)random_value >> 1) & 7);
        PS1_P(StgSpark, spark_address)->step = 0;
        PS1_P(StgSpark, spark_address)->x = PS1_P(StgPos, PS1_P(StgSpark, spark_address)->src)->x - (((s16)random_value >> 2) & 0x3F);
        PS1_P(StgSpark, spark_address)->y = PS1_P(StgPos, PS1_P(StgSpark, spark_address)->src)->y;
        PS1_P(StgSpark, spark_address)->z = PS1_P(StgPos, PS1_P(StgSpark, spark_address)->src)->z - (((s16)random_value >> 4) & 0x3F);
        return;
    }
    PS1_P(StgSpark, spark_address)->step += 1;
    PS1_P(StgSpark, spark_address)->life -= 1;
    PS1_P(StgSpark, spark_address)->life = PS1_P(StgSpark, spark_address)->life; /* the original reloads and stores life again here; without this the lhu/lbu of life and step swap order */
    PS1_P(StgSpark, spark_address)->radius += 3;
    PS1_P(StgSpark, spark_address)->x -= 0xC + (random_value & 7);
    PS1_P(StgSpark, spark_address)->y -= 0xC + (((s16)random_value >> 2) & 7);
    PS1_P(StgSpark, spark_address)->z += 0x10 + (((s16)random_value >> 4) & 7);
    if (PS1_P(StgSpark, spark_address)->life == 0) {
        PS1_P(StgSpark, spark_address)->phase = 0;
    }
}

/* The step of a spark of the scatter effect (sibling of st17's Stg_spark_step_rise_drift_z and st17's func_801064E4; the first parameter, the owner, is not used). Phase 0 starts it: life 0x40 - (rand & 7),
 * size 0xC4 minus a random 0..7, and a position near its source (x + 0..0x3F, y, z - 0..0x3F, from the bits of rand); later calls count the step byte up, the life down, grow
 * the size by 3 and drift the position (x + 0xC.., y - 0xC.., z + 0x10..) until the life reaches 0, which sets the phase back to 0.
 * The same function as st17's Stg_spark_step_rise_drift_x_z (identical asm: tools/families.py). */
void Stg_spark_step_rise_drift_x_z(StgRec *h0, s32 h1) {
    s32 r;
    s16 life; /* the decremented life is held across the step increment, as in the original; an s32 local changes 1 line */

    r = rand();
    if (PS1_P(StgSpark, h1)->phase == 0) {
        PS1_P(StgSpark, h1)->phase++;
        PS1_P(StgSpark, h1)->life = 0x40 - (r & 7);
        PS1_P(StgSpark, h1)->radius = 0xC4 - (((s16)r >> 2) & 7);
        PS1_P(StgSpark, h1)->step = 0;
        PS1_P(StgSpark, h1)->x = PS1_P(StgPos, PS1_P(StgSpark, h1)->src)->x + (((s16)r >> 4) & 0x3F);
        PS1_P(StgSpark, h1)->y = PS1_P(StgPos, PS1_P(StgSpark, h1)->src)->y;
        PS1_P(StgSpark, h1)->z = PS1_P(StgPos, PS1_P(StgSpark, h1)->src)->z - (((s16)r >> 6) & 0x3F);
        return;
    }
    PS1_P(StgSpark, h1)->step += 1;
    life = PS1_P(StgSpark, h1)->life;
    life -= 1;
    PS1_P(StgSpark, h1)->life = life;
    PS1_P(StgSpark, h1)->radius += 3;
    PS1_P(StgSpark, h1)->x += 0xC + (r & 7);
    PS1_P(StgSpark, h1)->y -= 0xC + (((s16)r >> 2) & 7);
    PS1_P(StgSpark, h1)->z += 0x10 + (((s16)r >> 4) & 7);
    if (PS1_P(StgSpark, h1)->life == 0) {
        PS1_P(StgSpark, h1)->phase = 0;
    }
}

/* Spark update with r = rand(). Phase 0: phase++, life = 0x40 - (r & 7), f8 = 0x40 - ((r >> 2) &
 * 7), step = 0, and fA, fC, fE = the source position's x - ((r >> 4) & 0x1F), y, z - ((r >> 6) &
 * 0x1F); then returns. Otherwise: step += 2, life--, f8 += 2, fC -= 8 + (r & 7); phase = 0 when
 * life reaches 0. */
void Stg_spark_step_rise(StgRec *unused, s32 spark_addr) {
    /* codegen: the spark pointer is re-formed at each access and the decrement goes through a u16 local, which keeps it in the parameter register */
    u32 r;
    s32 r16;

    r = rand();
    if (PS1_P(StgSpark, (u32)spark_addr)->phase == 0) {
        PS1_P(StgSpark, (u32)spark_addr)->phase = PS1_P(StgSpark, (u32)spark_addr)->phase + 1;
        PS1_P(StgSpark, (u32)spark_addr)->life = 0x40 - (r & 7);
        r16 = r << 16;
        PS1_P(StgSpark, (u32)spark_addr)->radius = 0x40 - ((r16 >> 18) & 7);
        PS1_P(StgSpark, (u32)spark_addr)->step = 0;
        PS1_P(StgSpark, (u32)spark_addr)->x = PS1_P(StgPos, PS1_P(StgSpark, (u32)spark_addr)->src)->x - ((r16 >> 20) & 0x1F);
        PS1_P(StgSpark, (u32)spark_addr)->y = PS1_P(StgPos, PS1_P(StgSpark, (u32)spark_addr)->src)->y;
        PS1_P(StgSpark, (u32)spark_addr)->z = PS1_P(StgPos, PS1_P(StgSpark, (u32)spark_addr)->src)->z - ((r16 >> 22) & 0x1F);
        return;
    }
    PS1_P(StgSpark, (u32)spark_addr)->step = PS1_P(StgSpark, (u32)spark_addr)->step + 2;
    PS1_P(StgSpark, (u32)spark_addr)->life = PS1_P(StgSpark, (u32)spark_addr)->life - 1;
    PS1_P(StgSpark, (u32)spark_addr)->radius = PS1_P(StgSpark, (u32)spark_addr)->radius + 2;
    PS1_P(StgSpark, (u32)spark_addr)->y = (PS1_P(StgSpark, (u32)spark_addr)->y - 8) - (r & 7);
    if (PS1_P(StgSpark, (u32)spark_addr)->life == 0) {
        PS1_P(StgSpark, (u32)spark_addr)->phase = 0;
    }
}

/* Spark update with r = rand(). Phase 0: phase++, life = 0x40 - (r & 3), f8 = 7 - ((r >> 2) &
 * 1), step = 0, and fA, fC, fE = the source position's x - ((r >> 4) & 3), y - ((r >> 6) & 3), z
 * - ((r >> 8) & 3). Phase 1: step++, life--, fC--; when life reaches 0, phase = 2 if the word at
 * +0xC of rec is >= 0x12D, else 0. Other phases do nothing. */
void Stg_spark_step_slow_rise(StgRec *rec, s32 spark_addr) {
    s32 r;
    s32 t;

    r = rand();
    if (PS1_P(StgSpark, spark_addr)->phase == 0) {
        PS1_P(StgSpark, spark_addr)->phase++;
        PS1_P(StgSpark, spark_addr)->life = 0x40 - (r & 3);
        t = (s32)((u32)r << 0x10);
        PS1_P(StgSpark, spark_addr)->radius = 7 - ((t >> 0x12) & 1);
        PS1_P(StgSpark, spark_addr)->step = 0;
        PS1_P(StgSpark, spark_addr)->x = PS1_P(StgPos, PS1_P(StgSpark, spark_addr)->src)->x - ((t >> 0x14) & 3);
        PS1_P(StgSpark, spark_addr)->y = PS1_P(StgPos, PS1_P(StgSpark, spark_addr)->src)->y - ((t >> 0x16) & 3);
        PS1_P(StgSpark, spark_addr)->z = PS1_P(StgPos, PS1_P(StgSpark, spark_addr)->src)->z - ((t >> 0x18) & 3);
    } else if (PS1_P(StgSpark, spark_addr)->phase == 1) {
        PS1_P(StgSpark, spark_addr)->step++;
        PS1_P(StgSpark, spark_addr)->life = PS1_P(StgSpark, spark_addr)->life - 1; /* written out: `life--` keeps the value in a register instead of reloading it for the test */
        PS1_P(StgSpark, spark_addr)->y = PS1_P(StgSpark, spark_addr)->y - 1;
        if (PS1_P(StgSpark, spark_addr)->life == 0) {
            if (*(s32 *)((u8 *)rec + 0xC) /* PS1-layout */ >= 0x12D) {
                PS1_P(StgSpark, spark_addr)->phase = 2;
            } else {
                PS1_P(StgSpark, spark_addr)->phase = 0;
            }
        }
    }
}

u32 *Effect_take_sprite_primitive(void);

/* Allocates a packet with Effect_take_sprite_primitive and fills it from the spark at spark_ref,
 * fading color by the spark's step: slot 0 of the spark packet writer table. */
void Stg_spark_write_sprite_packet(s32 spark_ref, s32 color) {
    StgSpark *spark = PS1_P(StgSpark, (u32)spark_ref);
    u32 *packet;

    packet = (u32 *)Effect_take_sprite_primitive(); /* PS1-layout: the allocated packet's word slots 1..9 */
    packet[1] = (u32)color - spark->step * 0x10101;
    packet[2] = (u16)spark->x | ((u32)(s32)spark->y << 16);
    packet[4] = spark->z;
    /* Independent packet fields may be stored in this order (11-01 ruling). */
    packet[7] = 0x1F40;
    packet[3] = 0x3D480040;
    packet[5] = 0x4E005F;
    packet[9] = 0x1F5F;
    packet[6] = (u16)spark->radius; /* NEEDED: without the cast, 1 differing line, 164 -> 164 B. */
    packet[8] = 8;
}

extern u8 St0b_aged_spark_texture_u[];

/* Allocates a packet with Effect_take_sprite_primitive and fills it from the spark at
 * spark_ref, fading color by its step; the coordinate words come from St0b_aged_spark_texture_u indexed by
 * the spark's life (the aged sprite writer). The packet primitive and effect identity are
 * not identified, so the coordinate table keeps its address name. */
void Stg_spark_write_aged_sprite_packet(s32 spark_ref, s32 color) {
    StgSpark *spark = PS1_P(StgSpark, (u32)spark_ref);
    u32 table_value;
    u32 *packet;
    u32 last_value;

    table_value = St0b_aged_spark_texture_u[(s32)((u32)(u16)spark->life << 16) >> 18];
    packet = (u32 *)Effect_take_sprite_primitive(); /* PS1-layout: the allocated packet's word slots 1..9 */
    packet[1] = (u32)color - spark->step * 0x10101;
    packet[2] = (u16)spark->x | ((u32)(s32)spark->y << 16);
    packet[4] = spark->z;
    last_value = table_value + 0x1F;
    /* Independent packet fields may be stored in this order (11-01 ruling). */
    packet[3] = table_value | 0x3D480000;
    packet[5] = last_value | 0x4E0000;
    packet[7] = table_value | 0x1F00;
    packet[9] = last_value | 0x1F00;
    packet[6] = (u16)spark->radius; /* NEEDED: without the cast, 1 differing line, 208 -> 208 B. */
    packet[8] = 8;
}

/* The aged sprite writer's early form: builds the life-indexed packet only while phase is
 * below 2, with an alternate word-5 marker. The packet primitive and effect identity are
 * not identified, so the coordinate table keeps its address name. */
void Stg_spark_write_aged_sprite_packet_early(s32 spark_ref, s32 color) {
    StgSpark *spark = PS1_P(StgSpark, (u32)spark_ref);
    u32 table_value;
    u32 *packet;
    u32 last_value;

    if (spark->phase < 2) {
        table_value = St0b_aged_spark_texture_u[(s32)((u32)(u16)spark->life << 16) >> 18];
        packet = (u32 *)Effect_take_sprite_primitive(); /* PS1-layout: the allocated packet's word slots 1..9 */
        packet[1] = (u32)color - spark->step * 0x10101;
        packet[2] = (u16)spark->x | ((u32)(s32)spark->y << 16);
        packet[4] = spark->z;
        last_value = table_value + 0x1F;
        /* Independent packet fields may be stored in this order (11-01 ruling). */
        packet[3] = table_value | 0x3D480000;
        packet[5] = last_value | 0x2E0000;
        packet[7] = table_value | 0x1F00;
        packet[9] = last_value | 0x1F00;
        packet[6] = (u16)spark->radius; /* NEEDED: without the cast, 1 differing line, 228 -> 228 B. */
        packet[8] = 8;
    }
}

void St0b_init_oscillating_actor(StgRec *rec, StgOscTab *state_data);
void Stg_step_oscillating_actor(StgRec *r, StgOscTab *h);

/* Copies pos, fix, rot to pos2, fix2, rot2. When f08 is 0: St0b_init_oscillating_actor(rec, the record at
 * +0x348), Actor_anim_select_yaw_pose(rec, 0, 0), f08++. Otherwise: Stg_step_oscillating_actor(rec, the record at +0x348),
 * then Actor_anim_tick_b(rec). */
void Stg_oscillating_actor_frame_update(ObjHdr *header) {
    ((StgMove *)header)->pos2 = ((StgMove *)header)->pos;
    ((StgMove *)header)->fix2 = ((StgMove *)header)->fix;
    ((StgMove *)header)->rot2 = ((StgMove *)header)->rot;
    if (((StgRec *)header)->f08 == 0) {
        St0b_init_oscillating_actor((StgRec *)header, (StgOscTab *)((u8 *)header + 0x348)); /* PS1-layout */
        Actor_anim_select_yaw_pose((u8 *)header, 0, 0);
        ((StgRec *)header)->f08 += 1;
        return;
    }
    Stg_step_oscillating_actor((StgRec *)header, (StgOscTab *)((u8 *)header + 0x348)); /* PS1-layout */
    Actor_anim_tick_b(header);
}

/* Kind 0x1D in St0b_pool_20_handler_rows uses the scratchpad +0x58 dispatcher's 0x3C0-byte slots.
 * The step at +0x0F is signed. The update applies it to yaw every frame. */
typedef struct {
    STG_REC_HEAD_PREFIX
    s8 yaw_step;
} St0bOscillatingRec;
PS1_LAYOUT(St0bOscillatingRec, 0x10);
STATIC_ASSERT(STG_OFF(St0bOscillatingRec, yaw_step) == 0x0F, st0b_oscillating_yaw_step);

/* Initializes the oscillation state, including the signed yaw step selected by f03. */
void St0b_init_oscillating_actor(StgRec *rec, StgOscTab *state_data) {
    rec->f00 |= 2;
    Table_lookup_entry_stage((u8 *)rec, NULL);
    rec->scale_xy = 0x01000100;
    STG_SET_SCALEZ_COLOUR(rec, 0x100, 0);
    rec->f15E = 0x4210;
    rec->f0D = 5;
    rec->f78 = 0;
    rec->f0E = 0x14;
    if (rec->f03 != 0) {
        rec->f0C = 0x1C;
        ((St0bOscillatingRec *)rec)->yaw_step = -0x10;
    } else {
        rec->f0C = 0x20;
        ((St0bOscillatingRec *)rec)->yaw_step = 0x10;
    }
    state_data->f00 = rec->f0C * 10;
    state_data->f02 = rec->f0D * 10;
    state_data->f04 = (s8)rec->f0E * 10; /* NEEDED: unsigned f0E instead changes one linked line. */
    state_data->f06 = ((St0bOscillatingRec *)rec)->yaw_step;
    state_data->f08 = 0;
    state_data->f0A = rec->pos.y;
}

extern s16 D_800BBCF8[];
/* Actor_move_by_heading(r, h->f00, 0, 0); f56 = (f56 + h->f06) & 0xFFF. When h->f04 > 0: pos.y = h->f0A
 * + ((h->f02 * D_800BBCF8[h->f08 * 64 / h->f04]) >> 0xC), f20 = pos.y << 16, and h->f08 =
 * (h->f08 + 1) % h->f04. */
void Stg_step_oscillating_actor(StgRec *r, StgOscTab *h) {
    s16 v;
    s16 next; /* NEEDED: s32 gives 8 differing lines (formlint) */

    Actor_move_by_heading((u8 *)r, h->f00, 0, 0);
    r->f56 = (r->f56 + h->f06) & 0xFFF;
    if (h->f04 > 0) { /* NEEDED: the h->f04 rereads (one cached local: 12 differing lines) */
        v = h->f0A + ((s32)(h->f02 * D_800BBCF8[((s32)h->f08 * 64) / h->f04]) >> 0xC); /* NEEDED: the h->f08 rereads (one cached local: 21 differing lines, 288 -> 284 B) */
        r->pos.y = v;
        r->f20 = (u32)v << 0x10;
        next = (u16)h->f08 + 1;
        h->f08 = next;
        h->f08 = next % h->f04;
    }
}

void Actor_anim_tick_b(void *);
extern u32 St0b_phase_and_animate_a_handlers[];
extern u8 D_800C4C48[];

/* Object-loop handler (ObjCall table St0b_pool_20_kind_2B_subhandlers[0]): runs the phase handler St0b_phase_and_animate_a_handlers[f09] (phase 0 is
 * St0b_init_scene_variant_actor), then steps the animation (Actor_anim_tick_b) while f0D is 0.
 * St0b_step_phase_and_animate_b is the same code for St0b_pool_20_kind_2B_subhandlers[1] with the table St0b_phase_and_animate_b_handlers. */
void St0b_step_phase_and_animate_a(ObjHdr *h) {
    StgRec *rec = (StgRec *)h;
    PS1_FN(StgFn, St0b_phase_and_animate_a_handlers[rec->f09])(rec);
    if (rec->f0D == 0) {
        Actor_anim_tick_b(rec);
    }
}

/* Registers the actor and chooses its initial scale and animation from
 * the scene variant. Variants 2, 4 and 6 place it at a vertical offset
 * from the linked scene object before advancing its state. */
/* FAKEMATCH(ps1-split, D7, edited body): the object address word at scene + 0x24 read through PS1_GET_BYTE_QUAD_WORD (R1, user 2026-11-19); the scene address held in s1 across two calls for that one read (D7, refused 2026-11-02/11-09). Functest st0b_func_8010B118. */
void St0b_init_scene_variant_actor(StgRec *rec) {
    /* device: the scene address is held in s1 across two calls for one read at +0x24 (D7 one-use pointer,
     * refused 2026-11-02/11-09); Scene_slot_actors[0] instead: 15 lines, 356 vs 368 B (m7-retry25d) */
    u8 *scene = D_800C4C48;
    StgMove *o;

    rec->f00 |= 2;
    Table_lookup_entry_stage((u8 *)rec, (u8 *)rec + 3); /* PS1-layout */
    switch (D_800C4C50) {
    case 0:
        rec->scale_xy = 0x02000200;
        STG_SET_SCALEZ_COLOUR(rec, 0x200, 0);
        rec->f15E = 0x4210;
        Actor_anim_select_yaw_pose((u8 *)rec, 2, 0);
        rec->f09 = 1;
        break;
    case 2:
    case 4:
    case 6:
        rec->scale_xy = 0x04000400;
        STG_SET_SCALEZ_COLOUR(rec, 0x400, 0);
        rec->f15E = 0x4210;
        Actor_anim_select_yaw_pose((u8 *)rec, 0, 0);
        o = PS1_P(StgMove, PS1_GET_BYTE_QUAD_WORD(scene[0x24], scene[0x25], scene[0x26], scene[0x27])); /* the word at 0x24 is an object address */
        ((StgMove *)rec)->pos = o->pos;
        ((StgMove *)rec)->pos.y += 0x39A;
        ((StgMove *)rec)->fix = o->fix;
        ((StgMove *)rec)->fix.y += 0x39A;
        Actor_anim_tick_b(rec);
        rec->f09 = 3;
        break;
    }
    rec->state = 0;
    rec->f0D++;
}

/* When state is 0: Actor_anim_select_yaw_pose(rec, 2, 0), state++ (slot 1 of St0b_phase_and_animate_a_handlers: animation 2 once). */
void Stg_start_animation_2(StgRec *rec) {
    if (rec->state == 0) {
        Actor_anim_select_yaw_pose((u8 *)rec, 2, 0);
        rec->state++;
    }
}

/* When state is 0: Actor_anim_select_yaw_pose(rec, 3, 0), f0D = 0, state++. */
void St0b_start_anim_3_once(StgRec *rec) {
    if (rec->state == 0) {
        Actor_anim_select_yaw_pose((u8 *)rec, 3, 0);
        rec->f0D = 0;
        rec->state += 1;
    }
}

extern u32 Scene_slot_actors[];

/* f0D = 0; copies pos and fix from the object whose address is Scene_slot_actors[0], then adds 0x39A to
 * the halfword at +0x16 (pos.y) and to fix.y. */
void St0b_place_below_first_spawned_actor(StgRec *rec) {
    StgMove *src;

    rec->f0D = 0;
    src = PS1_P(StgMove, Scene_slot_actors[0]);
    ((StgMove *)rec)->pos = src->pos;
    *(u16 *)((u8 *)rec + 0x16) += 0x39A;
    ((StgMove *)rec)->fix = src->fix;
    ((StgMove *)rec)->fix.y += 0x39A;
}

extern u32 St0b_phase_and_animate_b_handlers[];

/* Object-loop handler (ObjCall table St0b_pool_20_kind_2B_subhandlers[1]): runs the phase handler St0b_phase_and_animate_b_handlers[f09] (phase 0 is
 * St0b_init_actor_anim_1_mode_1), then steps the animation (Actor_anim_tick_b) while f0D is 0; the same
 * code as St0b_step_phase_and_animate_a. */
void St0b_step_phase_and_animate_b(ObjHdr *h) {
    StgRec *rec = (StgRec *)h;
    PS1_FN(StgFn, St0b_phase_and_animate_b_handlers[rec->f09])(rec);
    if (rec->f0D == 0) {
        Actor_anim_tick_b(rec);
    }
}

/* Init step of a stage object: sets mask 0x02 of f00, calls Table_lookup_entry_stage, sets the scale to 0x200
 * on each axis and the colour to 0x4210, calls Actor_anim_select_yaw_pose(rec, 1, 0), then f09 = 1, state = 0
 * and f0D++. Object kind unknown, so func_ stays. */
void St0b_init_actor_anim_1_mode_1(StgRec *rec) {
    rec->f00 |= 2;
    Table_lookup_entry_stage((u8 *)rec, NULL);
    rec->scale_xy = 0x02000200;
    STG_SET_SCALEZ_COLOUR(rec, 0x200, 0);
    rec->f15E = 0x4210;
    Actor_anim_select_yaw_pose((u8 *)rec, 1, 0);
    rec->f09 = 1;
    rec->state = 0;
    rec->f0D++;
}

/* When state is 0: Actor_anim_select_yaw_pose(rec, 1, 0), state++. */
void Stg_start_animation_1(StgRec *rec) {
    if (rec->state == 0) {
        Actor_anim_select_yaw_pose((u8 *)rec, 1, 0);
        rec->state++;
    }
}

extern u32 St0b_lake_actor_handlers[];
void Actor_anim_select_no_yaw_pose(u8 *rec, s32 anim_id, s32 entry_idx);
void Actor_anim_step_pose(void *rec);
void Actor_pose_build_yaw(u8 *rec);

typedef struct {
    u8 pad00[0x4];
    u32 effect;        /* 0x04 (record +0x30C): address of an effect */
    u8 pad08[0xC];
    u16 flags;        /* 0x14 */
    u8 f16;         /* 0x16 */
    u8 pad17;
    s16 timer;        /* 0x18 */
    s16 aim_yaw;        /* 0x1A, a heading (lh): St0b_step_lake_actor_chase and St0b_step_lake_actor_shoot (m7-subrec18) */
    s16 f1C;        /* 0x1C */
    u8 pad1E[0x2];
    s16 f20;        /* 0x20, a speed (lh): Stg_step_lake_actor_dash (StgDash f20) and St0b_step_vertical_toward_limit (m7-subrec18) */
    s16 f22;        /* 0x22, a speed (lh): Stg_step_lake_actor_dash (StgDash f22) and St0b_step_vertical_toward_limit (m7-subrec18) */
    u16 f24;        /* 0x24 */
    u8 pad26[0x6];
    u32 f2C;        /* 0x2C */
    s32 f30;        /* 0x30 */
    s32 f34;        /* 0x34 */
} StgSub308; /* the sub-record at +0x308 as Stg_step_lake_actor_descent_burst sees it (PS1-layout); the lake actor's
              * state handlers and the ground-probe handlers use the same offsets for f14, f18, f1A, f1C, f20, f22, f24 and f2C..f34 (m7-subrec18) */
PS1_LAYOUT(StgSub308, 0x38);

/* An outer handler (ObjCall): the record is viewed in place from the ObjHdr parameter. */
void St0b_set_actor_or_parts_tint(StgRec *rec, s16 value);

/* Per-frame step of a stage object (an outer ObjCall handler; kind not shown): saves the previous position, fixed-point
 * position and rotation, copies fAC to fAD, sets the random halfword f31E and calls St0b_set_actor_or_parts_tint with 0x4210, then runs the
 * state handler St0b_lake_actor_handlers[f08] with the block at +0x308. When f03 is 0 and f31C has bit 4 it also stores a heading-based
 * halfword in the scratchpad (+0x142) and calls Actor_pose_build_yaw. Then it takes a point 0x400 along the heading f56
 * (Offset_rotate_y, Math_round_fixed_to_s16), moves it by the position and fires Nearobj_append_single (0x100) from it, with the flag 0x80 when
 * f31C has bit 0xC00; the block word +0x34 is cleared every frame. */
void St0b_step_lake_actor_dispatch(ObjHdr *obj) {
    s32 dir[4];
    u8 *blk;
    u16 *scr;
    u8 *spot;
    u8 anim; /* u8 locals: as a u32 or an s32, 2 differing lines (temp_a1) and 1 (temp_a1_2) (formlint) */
    u8 anim2;
    s32 hit;
    s32 ang;

    ((StgMove *)obj)->pos2 = ((StgMove *)obj)->pos;
    ((StgMove *)obj)->fix2 = ((StgMove *)obj)->fix;
    ((StgMove *)obj)->rot2 = ((StgMove *)obj)->rot;
    ((StgRec *)obj)->prev_anim_id = ((StgRec *)obj)->anim_id;
    ((StgRec *)obj)->f31E = rand();
    St0b_set_actor_or_parts_tint((StgRec *)obj, 0x4210);
    blk = (u8 *)obj + 0x308; /* PS1-layout */
    PS1_FN(StgFn2, St0b_lake_actor_handlers[((StgRec *)obj)->f08])((StgRec *)obj, (s32 *)blk);
    if ((((StgRec *)obj)->f03 == 0) && (((StgRec *)obj)->f31C & 4)) {
        scr = (u16 *)MEMMAP_PTR(SCRATCHPAD(0x140));
        anim = ((StgRec *)obj)->anim_id;
        if (((StgRec *)obj)->prev_anim_id != anim) {
            Actor_anim_select_no_yaw_pose((u8 *)obj, anim, 0);
        } else {
            Actor_anim_step_pose((StgRec *)obj);
        }
        ang = (u16)((StgRec *)obj)->f56 - 0x800;
        scr[1] = (*(u16 *)(blk + 0x1A) /* PS1-layout: f322 */ - ang) & 0xFFF;
        Actor_pose_build_yaw((u8 *)obj);
    } else {
        anim2 = ((StgRec *)obj)->anim_id;
        if (anim2 != ((StgRec *)obj)->prev_anim_id) {
            Actor_anim_select_yaw_pose((u8 *)obj, anim2, 0);
        } else {
            Actor_anim_tick_b((StgRec *)obj);
        }
    }
    Offset_rotate_y(dir, ((StgRec *)obj)->f56, 0x400, 0, 0);
    spot = blk + 0x2C; /* PS1-layout */
    Math_round_fixed_to_s16(dir, ((StgPosArr *)spot)->values);
    *(u16 *)(blk + 0x2C) += ((StgRec *)obj)->pos.x; /* PS1-layout: f334 */
    *(u16 *)(blk + 0x30) += ((StgRec *)obj)->pos.z; /* PS1-layout */
    *(s16 *)(blk + 0x2E) = ((StgRec *)obj)->pos.y - 0x80; /* PS1-layout: f336 */
    hit = (((StgSub308 *)blk)->flags /* f31C */ & 0xC00) != 0;
    Nearobj_append_single(spot, 0x100, 0, 0x8000, ((StgRec *)obj)->f01, blk + 0x34 /* PS1-layout */, 0x04880000, 0, (u32)hit << 7);
    *(u32 *)(blk + 0x34) = 0; /* PS1-layout: f33C */
}

void Chase_init(u8 *, u8, u32);
extern u32 D_80098844;

/* Initialises a record and its sub-block h: fills the halfword fields at 0x14-0x28 from f56, f0C, f0D, f0E and f0F, initialises the
 * sub-record at h+0x3C (Chase_init), writes constants to f158, +0x15C and +0x64, calls St0b_set_actor_or_parts_tint with 0x4210, clears f78, f44, f09,
 * the state and f0B, increases pos.y by 0x100 (down) (f20 follows) and sets f6E/fB0/fB2 from byte 8 of D_80098844[f02] times 4. */
/* Group initializer; owning actor identity remains unproven. */
void St0b_init_actor_chase_group(StgRec *rec, s32 *group_words) {
    u8 *group = (u8 *)group_words;
    s32 kind_x4;

    /* PS1-layout: grp is a group of s16/s32 fields (0x14..0x3C) with a record at 0x3C */
    ((StgSub308 *)group)->flags = 0;
    ((StgSub308 *)group)->timer = 0;
    ((StgSub308 *)group)->aim_yaw = (rec->f56 + 0x800) & 0xFFF;
    *(s16 *)(group + 0x1E) = rec->f0C * 0x10; /* PS1-layout */
    ((StgSub308 *)group)->f1C = rec->f0D * 0x64;
    /* NEEDED: f0E is read at each test; one cached read is 9 lines, 496 B (original 508 B) */
    if (rec->f0E & 1) {
        ((StgSub308 *)group)->flags |= 0x80;
    } else if (rec->f0E & 2) {
        ((StgSub308 *)group)->flags |= 0x100;
    }
    if (((StgSub308 *)group)->flags & 0x180) {
        if (rec->f0E & 4) {
            ((StgSub308 *)group)->f20 = 1;
            ((StgSub308 *)group)->f22 = 0x200;
        } else {
            ((StgSub308 *)group)->f20 = 2;
            ((StgSub308 *)group)->f22 = 0x100;
        }
    } else {
        ((StgSub308 *)group)->f20 = 0;
        ((StgSub308 *)group)->f22 = 0;
    }
    *(s16 *)(group + 0x28) = *(s8 *)&rec->f0F * 0x14; /* PS1-layout */
    *(s16 *)(group + 0x24) = 0x2D; /* PS1-layout */
    *(s16 *)(group + 0x26) = 0; /* PS1-layout */
    ((StgSub308 *)group)->f34 = 0;
    *(s32 *)(group + 0x38) = 0; /* PS1-layout */
    ((StgSub308 *)group)->flags |= 8;
    Chase_init(group + 0x3C, 0xA, 0); /* PS1-layout */
    Table_lookup_entry_stage((u8 *)rec, (u8 *)rec + 3); /* PS1-layout */
    rec->scale_xy = 0x02000200;
    STG_SET_SCALEZ_COLOUR(rec, 0x200, 0);
    STG_SET_HALF_PAIR(rec->f64, rec->f66, 0, 0);
    St0b_set_actor_or_parts_tint(rec, 0x4210);
    if (rec->f03 == 1) {
        rec->f107 = -1;
    }
    rec->prev_anim_id = 0xFF;
    rec->anim_id = 0;
    /* Carry Q1 (user 2026-11-11): the per-kind byte may alias rec. The asm
     * loads it before the independent rec stores; a later load cannot move above them.
     * kind_x4 is also used for fB0/fB2. */
    rec->f6E = kind_x4 = PS1_P(u8, PS1_P(u32, D_80098844)[rec->f02])[8] * 4; /* PS1-layout: byte +8 of the translated per-kind record */
    rec->f78 = 0;
    rec->vel_x = 0;
    rec->f09 = 0;
    rec->state = 0;
    rec->f0B = 0;
    ((StgMove *)rec)->pos.y += 0x100;
    rec->f20 = (u32)(s32)((StgMove *)rec)->pos.y << 0x10;
    rec->f08 = 1;
    rec->fB0 = kind_x4;
    rec->fB2 = kind_x4;
}

/* When f03 is 0: f15E = value and return. Otherwise f15E = 0, the halfword at +0x186 of each of
 * the three 8-byte entries starting at +0 (offsets 0x186, 0x18E, 0x196) = value, and the halfword
 * at +0x19E = 0. */
void St0b_set_actor_or_parts_tint(StgRec *rec, s16 value) {
    s32 n;
    u8 *p;

    /* PS1-layout: halfword at +0x186 of each 8-byte entry (three, from +0), halfword at +0x19E */
    n = 0;
    if (rec->f03 == 0) {
        rec->f15E = value;
        return;
    }
    rec->f15E = 0;
    p = (u8 *)rec;
    do {
        *(s16 *)(p + 0x186) = value;
        n += 1;
        p += 8;
    } while (n < 3);
    *(s16 *)((u8 *)rec + 0x19E) = 0;
}

/* The sub-record at +0x308 as Stg_step_lake_actor_dash sees it (PS1-layout, 0x24 bytes seen): event flags at 0x14, a distance counter at 0x1C, a speed limit at 0x1E,
 * a mode at 0x20 (1 selects the slow turn and the faster run), a turn counter at 0x22. */
typedef struct {
    u8 pad00[0x14];
    u16 flags;    /* 0x14 */
    u8 pad16[6];
    s16 distance;    /* 0x1C */
    s16 top_speed;    /* 0x1E */
    s16 turn_mode;    /* 0x20 */
    s16 turn_steps;    /* 0x22 */
} StgDash;
PS1_LAYOUT(StgDash, 0x24);

/* St0b_lake_actor_mode_handlers holds StgFn2 handlers: arg1 is the record's sub-record at 0x308 (the dispatcher St0b_step_lake_actor_dispatch passes it), a halfword of flag bits at +0x14 (the record's f31C). */
/* Mode 1 of the lake actor (St0b_lake_actor_handlers[1], after the set-up St0b_init_actor_chase_group; St0b_step_lake_actor_dispatch runs it), a state machine on f09 (1 to 4): `obj` is the record, `grp` its
 * sub-record at 0x308 (a halfword of event flags at +0x14, the record's f31C). The flags are set elsewhere; this step reads them:
 *   0x02: Stg_step_lake_actor_dash (when 0x40 is also set) and St0b_apply_hit_damage_and_flash (which reads a damage word at +0x34 of the record it gets) run first;
 *   fAC (animation number): 0 goes to 1 on 0x04 when f03 == 1 and to 2 on 0x800; 1 goes back to 0 when fA7 is -1 and to 2 on 0x800;
 *   then the handler of the current f09 (table St0b_lake_actor_mode_handlers) runs, and when it left bit 0x01 set the f09 state advances:
 *   1 to 4 on 0x800, to 3 on 0x200, to 2 on 0x04; 2 to 4 on 0x800, to 3 on 0x200, else back to 1 (and 0x2D into +0x24, flag 0x08);
 *   3 to 4 unless 0x400 is set, in which case (and in 4) f08 = 2 and f09 = 0; the sub-state byte is cleared and bit 0x01 consumed.
 * The goto labels keep the f09 = 3 and f09 = 4 stores shared the way the original compiled (plain nested ifs merge them into one). */
extern u32 St0b_lake_actor_mode_handlers[];
void Stg_step_lake_actor_dash(StgRec *actor, StgDash *dash);
void St0b_apply_hit_damage_and_flash(StgRec *rec, StgRec *other);
/* State step; flags = the halfword at grp+0x14 (the record's f31C). Mask 0x02 set:
 * Stg_step_lake_actor_dash(obj, grp) too when mask 0x40 is set, then St0b_apply_hit_damage_and_flash(obj, grp). fAC == 0: set
 * to 1 when f03 == 1 and mask 0x04, then to 2 when mask 0x800. fAC == 1: set to 0 when fA7 ==
 * -1, then to 2 when mask 0x800. Then calls St0b_lake_actor_mode_handlers[f09](obj, grp). When flags mask 0x01 is
 * set: a switch on f09 picks the next f09 (1 and 2: 4 on mask 0x800, else 3 on mask 0x200, else
 * 1: 2 on mask 0x04, 2: 1 with the halfword at grp+0x24 = 0x2D and flags |= 8; 3: 4 unless mask
 * 0x400 is set, which falls into 4: f08 = 2, f09 = 0), state = 0 in every case, then clears mask
 * 0x01 of flags. */
void St0b_step_lake_actor_states(StgRec *obj, s32 *grp) {
    if (((StgSub308 *)grp)->flags & 2) {
        if (((StgSub308 *)grp)->flags & 0x40) {
            Stg_step_lake_actor_dash(obj, (StgDash *)grp);
        }
        St0b_apply_hit_damage_and_flash(obj, (StgRec *)grp);
    }
    if ((u8)obj->anim_id == 0) {
        if (obj->f03 == 1 && (((StgSub308 *)grp)->flags & 4)) {
            obj->anim_id = 1;
        }
        if (((StgSub308 *)grp)->flags & 0x800) {
            obj->anim_id = 2;
        }
    } else if ((u8)obj->anim_id == 1) {
        if (obj->fA7 == -1) {
            obj->anim_id = 0;
        }
        if (((StgSub308 *)grp)->flags & 0x800) {
            obj->anim_id = 2;
        }
    }
    /* NEEDED: obj->f09 is read again for the table call and the switch below; caching it in a local gives 35 differing lines (formlint) */
    PS1_FN(StgFn2, St0b_lake_actor_mode_handlers[obj->f09])(obj, grp);
    if (((StgSub308 *)grp)->flags & 1) {
        switch (obj->f09) {
        case 1:
            if (((StgSub308 *)grp)->flags & 0x800) {
                goto set4;
            } else if (((StgSub308 *)grp)->flags & 0x200) {
                goto set3;
            } else if (((StgSub308 *)grp)->flags & 4) {
                obj->f09 = 2;
            }
            obj->state = 0;
            break;
        case 2:
            if (((StgSub308 *)grp)->flags & 0x800) {
                goto set4;
            } else {
                if (((StgSub308 *)grp)->flags & 0x200) {
                set3:
                    obj->f09 = 3;
                } else {
                    obj->f09 = 1;
                    ((StgSub308 *)grp)->f24 = 0x2D;
                    ((StgSub308 *)grp)->flags |= 8;
                }
            }
            obj->state = 0;
            break;
        case 3:
            if (!(((StgSub308 *)grp)->flags & 0x400)) {
            set4:
                obj->f09 = 4;
                obj->state = 0;
                break;
            }
            /* fallthrough */
        case 4:
            obj->f08 = 2;
            obj->f09 = 0;
            obj->state = 0;
            break;
        default:
            obj->state = 0;
            break;
        }
        ((StgSub308 *)grp)->flags &= 0xFFFE;
    }
}

/* other is the attacking record, read through the StgMove view of its mover part (PS1-layout): its word at +0x34 holds the damage
 * (low 24 bits) and two flag bits (0x18000000). */
void St0b_apply_hit_damage_and_flash(StgRec *rec, StgRec *other) {
    s32 dmg;

    dmg = ((StgMove *)other)->fix2.x & 0x00FFFFFF;
    if (dmg != 0) {
        if (((StgMove *)other)->fix2.x & 0x18000000) {
            rec->fB2 = rec->f6E;
            rec->f6E -= dmg;
            if (rec->f6E <= 0) {
                *(u16 *)&((StgMove *)other)->pos.x = (*(u16 *)&((StgMove *)other)->pos.x & 0xFFC9) | 0x801;
            }
            Sound_queue_command_at(0xA0, &((StgMove *)other)->pos2);
            St0b_set_actor_or_parts_tint(rec, 0x7FFF);
            return;
        }
        Sound_queue_command_at(0xA3, &((StgMove *)other)->pos2);
    }
}

/* Runs the dash's speed ramp, timed turn and braking stages.
 * Finishes by advancing the parent flags and emits the paired stage effects on the pending flag. */
void Stg_step_lake_actor_dash(StgRec *actor, StgDash *dash) {
    StgFx *effect;

    switch (actor->f0B) {
    case 0:
        /* NEEDED: dash->f1E is read again in states 0 and 1 (x3); caching it in a local gives 17 differing lines (formlint) */
        if (dash->top_speed == 0 || dash->distance == 0) {
            if (dash->flags & 0x180) {
                dash->flags |= 0x1000;
                actor->vel_x = (dash->turn_mode == 1) ? 0xFB : 0x97;
                actor->f0B = 2;
            } else {
                actor->vel_x = 0;
                actor->f0B = 4;
            }
        } else {
            actor->vel_x = 8;
            dash->flags |= 0x1000;
            actor->f0B = 1;
        }
        break;
    case 1:
        if (actor->vel_x < dash->top_speed) {
            actor->vel_x += 8;
        } else {
            actor->vel_x = dash->top_speed;
        }
        Actor_move_by_heading((u8 *)actor, actor->vel_x, 0, 0);
        dash->distance -= actor->vel_x >> 4;
        if (dash->distance <= 0) {
            if (dash->flags & 0x180) {
                actor->vel_x = (dash->turn_mode == 1) ? 0xFB : 0x97;
                actor->f0B = 2;
            } else {
                actor->f0B = 3;
            }
        }
        break;
    case 2:
        actor->vel_x = (dash->turn_mode == 1) ? 0xFB : 0x97;
        if (dash->turn_steps > 0) {
            if (dash->flags & 0x80) {
                actor->f56 = actor->f56 + ((dash->turn_mode == 1) ? 2 : 8);
            } else {
                actor->f56 = actor->f56 - ((dash->turn_mode == 1) ? 2 : 8);
            }
            actor->f56 &= 0xFFF;
            Actor_move_by_heading((u8 *)actor, actor->vel_x, 0, 0);
            dash->turn_steps -= 1;
        } else {
            actor->f0B = 3;
        }
        break;
    case 3:
        if (actor->vel_x <= 0) {
            actor->f0B = 4;
        } else {
            Actor_move_by_heading((u8 *)actor, actor->vel_x, 0, 0);
            actor->vel_x -= 0x10;
        }
        break;
    case 4:
        dash->flags = (dash->flags & 0xFFBF) | 0x201;
        break;
    }
    if (dash->flags & 0x1000) {
        effect = (StgFx *)Pool_take_small_effect();
        if (effect != NULL) {
            effect->flag = 1;
            effect->kind = 0x15;
            effect->f3 = 0;
            effect->f0C = actor->f01;
            effect->f0D = 1;
        }
        effect = (StgFx *)Pool_take_small_effect();
        if (effect != NULL) {
            effect->flag = 1;
            effect->kind = 0x15;
            effect->f3 = 2;
            effect->f0C = actor->f01;
            effect->f0D = 1;
        }
        dash->flags &= 0xEFFF;
    }
}

/* St0b_set_bob_height_from_counter, used by the St0b_lake_actor_mode_handlers state handlers: a sine-table bob of the height (pos.y),
 * one table step a call from the counter at sub+0x26.
 * y = ((D_800BBCF8[halfword at sub+0x26 & 0x3F] * 5) >> 0xC) - 1 (kept as s16); pos.y = y, f20 =
 * y << 16 (sign-extended), and the halfword at sub+0x26 is incremented. */
void St0b_set_bob_height_from_counter(StgRec *obj, s32 *sub) {
    s32 y = ((s32)(D_800BBCF8[*(u16 *)((u8 *)sub + 0x26) & 0x3F] * 5) >> 0xC) - 1; /* PS1-layout */

    obj->pos.y = y;
    obj->f20 = (u32)(s32)y << 16;
    *(u16 *)((u8 *)sub + 0x26) = *(u16 *)((u8 *)sub + 0x26) + 1; /* PS1-layout */
}

/* Handler (second argument: the record's word at 0x88): sets the four 8-byte vectors' brightness halfword from their y, then on state 0 spawns an effect (address kept in blk[1])
 * and on states 0/1 counts pos.y down by 0x10 until it goes negative, which resets the state and marks the record done. */
void St0b_step_lake_actor_rise_through_y0(StgRec *rec, s32 *blk) {
    StgFx *fx;
    s32 i;
    s32 vy;
    s32 g;
    s32 half;

    rec->f15E = 0;
    for (i = 0; i < 4; i++) {
        vy = rec->f180[i].vy;
        rec->f180[i].pad = 0x8210;
        if (vy > 0) {
            g = 0x1F - (vy >> 5);
            half = g >> 1;
            if (g < 0) {
                g = 0;
            }
            rec->f180[i].pad = (s32)((u32)g << 10) | ((s32)((u32)half << 5) | ~0x7FFF) | half;
        }
    }
    switch (rec->state) {
    case 0:
        rec->f00 |= 2;
        fx = (StgFx *)Pool_take_small_effect();
        blk[1] = (s32)PS1_A(fx);
        if (fx != 0) {
            /* the original reloads the effect's address from blk[1] before every store (written out to match) */
            PS1_P(StgFx, blk[1])->flag = 5;
            PS1_P(StgFx, blk[1])->kind = 0x10;
            PS1_P(StgFx, blk[1])->f3 = 5;
            PS1_P(StgFx, blk[1])->pos.x = rec->pos.x;
            PS1_P(StgFx, blk[1])->pos.y = 0;
            PS1_P(StgFx, blk[1])->pos.z = rec->pos.z;
            Sound_queue_command_at(0x149, &rec->pos);
        }
        rec->state = rec->state + 1;
        /* fallthrough */
    case 1:
        rec->pos.y -= 0x10;
        if (rec->pos.y < 0) {
            *(u16 *)((u8 *)blk + 0x14) |= 0x42; /* PS1-layout: the u16 at +0x9C of the record */
            rec->pos.y = -1;
            rec->f09 = 1;
            rec->state = 0;
            rec->f15E = 0x4210;
        }
        rec->f20 = (u32)(s32)rec->pos.y << 16;
        break;
    }
}


s32 Chase_step_toward_player(void *chase, u8 *actor);

/* A state handler of the table St0b_lake_actor_mode_handlers (StgFn2: the record and its group at +0x308, `sub`). After the asm helper St0b_set_bob_height_from_counter: in state 0 it clears the
 * halfword sub+0x18, stores the record's heading f56 plus 0x800 (mod 0x1000) at sub+0x1A and goes to state 1. Then, unless the flag bit 0x800 of
 * the halfword sub+0x14 is set, it works on the chase record at sub+0x3C. With flag bit 8 set it clears the chase record's state byte (sub+0x43) with Chase_reset and counts the halfword
 * sub+0x24 down; at zero or below it clears sub+0x18 and the bit. Otherwise a type-0 record (byte +3) advances the chase record with Chase_step_toward_player_with_yaw
 * (heading sub+0x1A) and, when that returns nonzero, clears sub+0x18 and sets flag bits 0x15 if Bearing_step_yaw (the turn from the record's position
 * to the player's, limit 0x800) is positive, else 0x25; any other type uses Chase_step_toward_player and, when that returns nonzero, sets flag bits 5 if the low
 * nibble of sub+0x18 and the low two bits of sub+0x16 are zero, and counts sub+0x18 up. State 1 of the lake actor (St0b_step_lake_actor_dispatch; state 0 is
 * St0b_step_lake_actor_rise_through_y0). */
void St0b_step_lake_actor_chase(StgRec *obj, s32 *sub) {
    u32 timer;
    u32 flags;
    u8 *chase;
    PL_WORK *pl = (PL_WORK *)Player_work;

    St0b_set_bob_height_from_counter(obj, sub);
    if (obj->state == 0) {
        u32 heading = (u16)obj->f56; /* the (u16) cast is needed: without it 1 differing line (formlint) */
        *(u16 *)((u8 *)sub + 0x18) = 0; /* PS1-layout */
        ((StgSub308 *)sub)->aim_yaw = (heading + 0x800) & 0xFFF;
        obj->state = obj->state + 1;
    }
    flags = ((StgSub308 *)sub)->flags;
    if (!(flags & 0x800)) {
        if (flags & 8) {
            Chase_reset((u8 *)sub + 0x3C); /* PS1-layout */
            timer = ((StgSub308 *)sub)->f24 - 1;
            ((StgSub308 *)sub)->f24 = timer;
            if ((s32)((u32)timer << 16) <= 0) {
                *(u16 *)((u8 *)sub + 0x18) = 0; /* PS1-layout */
                ((StgSub308 *)sub)->flags = ((StgSub308 *)sub)->flags & 0xFFF7;
            }
        } else {
            chase = (u8 *)sub + 0x3C; /* PS1-layout */
            if (obj->f03 == 0) {
                if (Chase_step_toward_player_with_yaw(chase, (u8 *)obj, ((StgSub308 *)sub)->aim_yaw) != 0) {
                    *(u16 *)((u8 *)sub + 0x18) = 0; /* PS1-layout */
                    if ((s32)((u32)Bearing_step_yaw((SVECTOR *)&obj->pos, (SVECTOR *)&pl->pos, ((StgSub308 *)sub)->aim_yaw, 0x800) << 16) > 0) {
                        ((StgSub308 *)sub)->flags = ((StgSub308 *)sub)->flags | 0x15;
                        return;
                    }
                    ((StgSub308 *)sub)->flags = ((StgSub308 *)sub)->flags | 0x25;
                }
            } else if (Chase_step_toward_player(chase, (u8 *)obj) != 0) {
                if (!(*(u16 *)((u8 *)sub + 0x18) & 0xF) && !(*(u16 *)((u8 *)sub + 0x16) & 3)) { /* PS1-layout */
                    ((StgSub308 *)sub)->flags = ((StgSub308 *)sub)->flags | 5;
                }
                *(u16 *)((u8 *)sub + 0x18) = *(u16 *)((u8 *)sub + 0x18) + 1; /* PS1-layout */
            }
        }
    }
}

/* The record St0b_step_lake_actor_shoot hands on as `sub` (the group at +0x308 of the stage record; PS1-layout, 0x1C bytes seen): flags at 0x14, a frame counter
 * at 0x18 and a heading at 0x1A. */
typedef struct {
    u8 pad00[0x14];
    u16 flags;    /* 0x14 */
    u8 pad16[2];
    s16 timer;    /* 0x18 */
    u16 aim_yaw;    /* 0x1A */
} StgChase;
PS1_LAYOUT(StgChase, 0x1C);

s32 Chase_step_toward_player(void *chase, u8 *actor);
void St0b_step_lake_actor_pair_spawn(StgRec *obj, StgChase *sub);
void Stg_step_lake_actor_sweeping_shot(u8 *obj, u8 *chase);

/* State 2 of the lake actor (St0b_lake_actor_mode_handlers[2], run by St0b_step_lake_actor_states; StgFn2: the record and its group at +0x308, `sub`). After the asm helper
 * St0b_set_bob_height_from_counter a type-0 record (byte +3) advances the chase record at sub+0x3C with Chase_step_toward_player_with_yaw (heading sub+0x1A) and fires
 * through Stg_step_lake_actor_sweeping_shot; any other type uses Chase_step_toward_player and fires through St0b_step_lake_actor_pair_spawn (the two-effect paired shot). */
void St0b_step_lake_actor_shoot(StgRec *obj, s32 *sub) {
    St0b_set_bob_height_from_counter(obj, sub);
    if (obj->f03 == 0) {
        Chase_step_toward_player_with_yaw((u8 *)sub + 0x3C /* PS1-layout */, (u8 *)obj, ((StgSub308 *)sub)->aim_yaw);
        Stg_step_lake_actor_sweeping_shot((u8 *)obj, (u8 *)sub);
        return;
    }
    Chase_step_toward_player((u8 *)sub + 0x3C, (u8 *)obj); /* PS1-layout */
    St0b_step_lake_actor_pair_spawn(obj, (StgChase *)sub);
}

/* Three states of a stage object (obj->state): 0 waits for its byte +0xA4 to read 9; 1 spawns two kind-1, subtype-0x20 actors at its position, turned -0x100 and +0x100
 * from its heading (f56), plays sound 0x14A there, and moves on; 2 waits for byte +0xA7 to read -1, then sets flag 1 and clears flag 4 in the group `sub`
 * (the flags at +0x14). The actor role is unknown; the name records the paired allocation. */
void St0b_step_lake_actor_pair_spawn(StgRec *obj, StgChase *sub) {
    s32 i;
    s32 yaw;
    StgRec *spawned;

    switch (obj->state) {
    case 0:
        if (obj->fA4 == 9) {
            obj->state++;
        }
        break;
    case 1:
        for (i = 0; i < 2; i++) {
            yaw = i * 0x200 - 0x100; /* a local: written into the f56 sum it is 332 B against 320 B */
            spawned = (StgRec *)Pool_take_class60_actor();
            if (spawned != NULL) {
                spawned->f00 = 1;
                spawned->f02 = 0x20;
                spawned->pos = obj->pos;
                spawned->f56 = obj->f56 + yaw;
            }
        }
        Sound_queue_command_at(0x14A, &obj->pos);
        obj->state++;
        break;
    case 2:
        if (obj->fA7 == -1) {
            sub->flags = (sub->flags & 0xFFFB) | 1;
        }
        break;
    }
}



/* Sweeps the actor's aim toward the player and fires from model point 3 when aligned. If the
 * sweep times out, skips the shot. Turns back to the home heading and signals completion. */
void Stg_step_lake_actor_sweeping_shot(u8 *obj, u8 *chase) {
    PL_WORK *player = (PL_WORK *)Player_work;
    s32 aim[3];
    VECTOR scale;
    SVECTOR rot;
    StgRec *shot;
    s32 sweep_heading;
    s32 home_heading;
    s32 swept_heading;

    switch (((StgRec *)obj)->state) {
    case 0:
        if (((StgChase *)chase)->timer < 0x30) {
            if (((StgChase *)chase)->flags & 0x10) {
                sweep_heading = ((StgChase *)chase)->aim_yaw + 0x20;
            } else {
                sweep_heading = ((StgChase *)chase)->aim_yaw - 0x20;
            }
            ((StgChase *)chase)->aim_yaw = sweep_heading & 0xFFF;
            aim[0] = (u32)(s32)((StgRec *)obj)->f180[3].vx << 16;
            aim[1] = (u32)(s32)((StgRec *)obj)->f180[3].vy << 16;
            aim[2] = (u32)(s32)((StgRec *)obj)->f180[3].vz << 16;
            /* the heading difference is recomputed with swept_heading fresh call in each arm: the original calls Bearing_between_vec three times */
            if ((s16)((StgChase *)chase)->aim_yaw - Bearing_between_vec((VECTOR *)aim, (VECTOR *)((u8 *)player + 0x1C /* PS1-layout */)) < 0) {
                if (Bearing_between_vec((VECTOR *)aim, (VECTOR *)((u8 *)player + 0x1C /* PS1-layout */)) - (s16)((StgChase *)chase)->aim_yaw >= 0x20) {
                    ((StgChase *)chase)->timer++;
                    return;
                }
            } else if ((s16)((StgChase *)chase)->aim_yaw - Bearing_between_vec((VECTOR *)aim, (VECTOR *)((u8 *)player + 0x1C /* PS1-layout */)) >= 0x20) {
                ((StgChase *)chase)->timer++;
                return;
            }
            ((StgChase *)chase)->timer = 0;
            ((StgRec *)obj)->state = 1;
            return;
        }
        ((StgChase *)chase)->timer = 0;
        ((StgRec *)obj)->state = 2;
        return;
    case 1:
        if (((StgChase *)chase)->timer == 0) {
            shot = (StgRec *)Pool_take_class60_actor();
            if (shot != NULL) {
                shot->f00 = 1;
                shot->f02 = 0;
                shot->f03 = 0;
                shot->fB8 = PS1_A((u8 *)player + 0x3A8 /* PS1-layout */);
                shot->pos.x = ((StgRec *)obj)->f180[3].vx;
                shot->pos.y = ((StgRec *)obj)->f180[3].vy - 0x28;
                shot->pos.z = ((StgRec *)obj)->f180[3].vz;
                rot.vz = 0;
                rot.vx = 0;
                rot.vy = ((StgChase *)chase)->aim_yaw;
                RotMatrixYXZ(&rot, (MATRIX *)((u8 *)shot + 0x8C) /* PS1-layout */);
                scale.vz = 0x200; /* z, y, x order, as in the original: x, y, z changes two instructions */
                scale.vy = 0x200;
                scale.vx = 0x200;
                ScaleMatrix((MATRIX *)((u8 *)shot + 0x8C) /* PS1-layout */, &scale);
                Sound_queue_command_at(0x14C, (StgPos *)&((StgRec *)obj)->f180[3]);
            }
        }
        ((StgChase *)chase)->timer++;
        if (((StgChase *)chase)->timer == 0x3C) {
            ((StgChase *)chase)->timer = 0;
            ((StgRec *)obj)->state = 2;
        }
        return;
    case 2:
        /* the store sits in each arm: with one shared store the compiler reuses the stored value and drops the reload of f1A below */
        if (((StgChase *)chase)->flags & 0x10) {
            ((StgChase *)chase)->aim_yaw = (((StgChase *)chase)->aim_yaw - 0x20) & 0xFFF;
        } else {
            ((StgChase *)chase)->aim_yaw = (((StgChase *)chase)->aim_yaw + 0x20) & 0xFFF;
        }
        /* NEEDED (formlint): removing the s16 cast on this assignment changes 1 line. */
        swept_heading = (s16)((StgChase *)chase)->aim_yaw;
        home_heading = (((StgRec *)obj)->f56 + 0x800) & 0xFFF;
        if (home_heading - swept_heading >= 0) {
            if (home_heading - swept_heading < 0x20) {
                goto set_heading;
            }
        } else if (swept_heading - home_heading < 0x20) {
set_heading:
            ((StgChase *)chase)->aim_yaw = ((u16)((StgRec *)obj)->f56 + 0x800) & 0xFFF;
            ((StgRec *)obj)->state = 3;
        }
        return;
    case 3:
        ((StgChase *)chase)->flags = (((StgChase *)chase)->flags & 0xFFCB) | 1;
        break;
    }
}

extern s16 St0b_lake_actor_rise_shade_heights[4];

/* Holds the actor until the subrecord countdown and player distance permit it to rise. Spawns
 * kind-5 effect 5 at ground height, shades four model vertices, and sets the arrival flag at
 * height 0x259. */
void Stg_step_lake_actor_rise(StgRec *rec, s32 *rise) {
    StgFx *effect;
    s32 i;
    s32 height;
    s32 shade;
    s32 half_shade;
    s32 depth;
    s16 next_y; /* NEEDED (formlint): local `next_y`: s16 -> s32: 1 differing line. */

    switch (rec->state) {
    case 0:
        rec->vel_x = 0;
        rec->vel_y = 0;
        if (*(s16 *)((u8 *)rise + 0x28) > 0) { /* PS1-layout */
            *(s16 *)((u8 *)rise + 0x28) -= 1; /* PS1-layout */
        } else {
            rec->state += 1;
        }
        break;
    case 1:
        if ((u32)rec->f80 > 0x240000) {
            ((StgSub308 *)rise)->flags = (((StgSub308 *)rise)->flags | 0x400) & 0xFFFD;
            rec->vel_y = 0x12;
            rec->state += 1;
        }
        break;
    case 2:
        effect = (StgFx *)Pool_take_small_effect();
        rise[1] = (s32)PS1_A(effect);
        if (effect != 0) {
            /* the original reloads the effect's address from rise[1] before every store (written out to match) */
            PS1_P(StgFx, rise[1])->flag = 5;
            PS1_P(StgFx, rise[1])->kind = 0x10;
            PS1_P(StgFx, rise[1])->f3 = 5;
            PS1_P(StgFx, rise[1])->pos.x = rec->pos.x;
            PS1_P(StgFx, rise[1])->pos.y = 0;
            PS1_P(StgFx, rise[1])->pos.z = rec->pos.z;
        }
        rec->state += 1;
        /* fallthrough */
    case 3:
        if (rec->pos.y >= 0x259) {
            ((StgSub308 *)rise)->flags |= 1;
        }
        break;
    }
    if (rec->state != 0) {
        rec->f15E = 0;
        for (i = 0; i < 4; i++) {
            height = rec->f180[i].vy;
            rec->f180[i].pad = 0x4210;
            if (St0b_lake_actor_rise_shade_heights[i] < height) {
                depth = height - 0x6A;
                if (depth < 0) {
                    depth = height - 0x5B;
                }
                shade = 0x1F - (depth >> 4);
                if (shade < 0) {
                    shade = 0;
                }
                half_shade = shade >> 1;
                rec->f180[i].pad = (s32)((u32)shade << 10) | ((s32)((u32)half_shade << 5) | ~0x7FFF) | half_shade;
            }
        }
        next_y = (u16)rec->pos.y + rec->vel_y;
        rec->pos.y = next_y;
        rec->f20 = (u32)(s32)next_y << 16;
    }
}

/* Spawns three effects, waits for the distance and animation cues, then raises the actor while
 * fading the effects by height. Shades four model vertices and signals completion through the
 * subrecord at +0x308. */
void Stg_step_lake_actor_rise_fade(StgRec *rec, s32 *rise) {
    StgFx *effect; /* a new kind-5 effect (rise[1..3] keep the three) */
    s32 i;
    s32 height;
    s32 shade;
    s32 half_shade;
    s32 steps;
    s16 next_y; /* NEEDED (formlint): local `next_y`: s16 -> s32: 1 differing line. */

    switch (rec->state) {
    case 0:
        rec->vel_x = 0;
        rec->vel_y = 0;
        effect = (StgFx *)Pool_take_small_effect();
        rise[1] = (s32)PS1_A(effect);
        if (effect != 0) {
            effect->flag = 5;
            PS1_P(StgFx, rise[1])->kind = 0x10;
            PS1_P(StgFx, rise[1])->f3 = 2;
            PS1_P(StgFx, rise[1])->pos = rec->pos;
        }
        effect = (StgFx *)Pool_take_small_effect();
        rise[2] = (s32)PS1_A(effect);
        if (effect != 0) {
            effect->flag = 5;
            PS1_P(StgFx, rise[2])->kind = 0x10;
            PS1_P(StgFx, rise[2])->f3 = 3;
            PS1_P(StgFx, rise[2])->pos = rec->pos;
        }
        effect = (StgFx *)Pool_take_small_effect();
        rise[3] = (s32)PS1_A(effect);
        if (effect != 0) {
            effect->flag = 5;
            PS1_P(StgFx, rise[3])->kind = 0x10;
            PS1_P(StgFx, rise[3])->f3 = 4;
            PS1_P(StgFx, rise[3])->pos = rec->pos;
        }
        Sound_queue_command_at(0x14D, &rec->pos);
        rec->state += 1;
        break;
    case 1:
        if (rec->fA7 == -1 && (u32)rec->f80 > 0x240000) {
            Sound_queue_command_at(0x14E, &rec->pos);
            rec->vel_y = 8;
            rec->state += 1;
        }
        break;
    case 2:
        if ((u32)rec->f80 <= 0x240000) {
            rec->vel_y = 0x10;
        }
        /* NEEDED (formlint): reread `rec->pos.y` x4 cached in a local changes 45 lines and grows 888 -> 896 B. */
        if (rec->pos.y >= 0x259) {
            rec->state += 1;
        } else if (rec->pos.y >= 0x12D) {
            for (i = 0; i < 3; i++) {
                if (rise[i + 1] != 0) {
                    PS1_P(StgFx, rise[i + 1])->f08 = 4;
                    PS1_P(StgFx, rise[i + 1])->f0A = ((0x258 - rec->pos.y) << 7) / 300;
                }
            }
        }
        break;
    case 3:
        for (i = 0; i < 3; i++) {
            if (rise[i + 1] != 0) {
                PS1_P(StgFx, rise[i + 1])->f08 = 5;
                PS1_P(StgFx, rise[i + 1])->f09 = 0;
                PS1_P(StgFx, rise[i + 1])->f0A = 0x10;
            }
        }
        ((StgSub308 *)rise)->flags |= 1;
        break;
    }
    rec->f15E = 0;
    for (i = 0; i < 4; i++) {
        height = rec->f180[i].vy;
        rec->f180[i].pad = 0x4210;
        if (height > 0x20) {
            steps = height - 0x6A;
            if (steps < 0) {
                steps = height - 0x5B;
            }
            shade = 0x1F - (steps >> 4);
            if (shade < 0) {
                shade = 0;
            }
            half_shade = shade >> 1;
            rec->f180[i].pad = (s32)((u32)shade << 10) | ((s32)((u32)half_shade << 5) | ~0x7FFF) | half_shade;
        }
    }
    next_y = (u16)rec->pos.y + rec->vel_y;
    rec->pos.y = next_y;
    rec->f20 = (u32)(s32)next_y << 16;
}

/* Calls Pool_defer_class20_free(rec); the second argument is unused. */
void St0b_defer_record_3C0_free_CC38(StgRec *h, s32 *unused) {
    u8 *record_bytes = (u8 *)h;
    Pool_defer_class20_free(record_bytes);
}

extern u32 St0b_lake_multipart_companion_handlers[];

/* Runs the state handler of a stage record: calls the function that the table St0b_lake_multipart_companion_handlers holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void St0b_dispatch_lake_multipart_companion(ObjHdr *hdr) {
    PS1_FN(StgFn, St0b_lake_multipart_companion_handlers[((StgRec *)hdr)->f08])(((StgRec *)hdr));
}

void St0b_step_lake_multipart_companion(StgRec *);
extern StgPos32Arr St0b_lake_multipart_companion_fix_position[];

/* The record's second position at +0x354 (StgRec f354) as an array, for Position_add_rotated_offset (main), which indexes its pos argument [0..2]
 * (PS1-layout view over the record, as StgMotionArr). */
typedef struct {
    u8 pad0[0x354];
    StgPosArr pos354; /* 0x354 */
} St0bPos354Arr;
PS1_LAYOUT(St0bPos354Arr, 0x35C);
#ifndef VERSION_PC
STATIC_ASSERT(STG_OFF(St0bPos354Arr, pos354) == 0x354, st0bpos354arr_pos354);
#endif

/* Entry 0 of St0b_lake_multipart_companion_handlers, the mode table of kind 0x31 (St0b_pool_20_handler_rows[0x31]): the companion record that
 * Stg_init_lake_multipart_actor takes and places at its own pos/fix/rot. Scale 0x200 and colour 0x4210,
 * clears sub; copies fix to St0b_lake_multipart_companion_fix_position and pos to f354, then calls Position_add_rotated_offset(&f354, St0b_lake_multipart_companion_fix_position, f56,
 * 0x100, 0, 0). Clears the angles and the motion fields, sets f08 = 1, f09 = 0, then calls Actor_anim_select_yaw_pose
 * and St0b_step_lake_multipart_companion (its next step). */
void St0b_init_lake_multipart_companion(StgRec *rec) {
    Table_lookup_entry_stage((u8 *)rec, NULL);
    rec->scale_xy = 0x02000200;
    STG_SET_SCALEZ_COLOUR(rec, 0x200, 0);
    rec->f15E = 0x4210;
    rec->sub.flags = 0;
    STG_SET_HALF_PAIR(rec->sub.f4, rec->sub.f6, 0, 0);
    St0b_lake_multipart_companion_fix_position[0].point = ((StgMove *)rec)->fix;
    ((St0bPos354Arr *)rec)->pos354.point = ((StgMove *)rec)->pos;
    Position_add_rotated_offset(((St0bPos354Arr *)rec)->pos354.values, St0b_lake_multipart_companion_fix_position[0].values, rec->f56, 0x100, 0, 0);
    rec->rot_x = 0;
    rec->rot_z = 0;
    ((StgMove *)rec)->ang.x = 0;
    ((StgMove *)rec)->ang.y = 0;
    rec->f6E = 0;
    rec->fB0 = 0;
    rec->fB2 = 0;
    rec->f78 = 0;
    rec->f10 = 0;
    rec->f08 = 1;
    rec->f09 = 0;
    STG_SET_BYTE_PAIR(rec->state, rec->f0B, 0, 0);
    Actor_anim_select_yaw_pose((u8 *)rec, 0, 0);
    St0b_step_lake_multipart_companion(rec);
}

extern u32 St0b_lake_multipart_companion_mode_handlers[];

/* fAD = fAC; pos, fix, rot are copied to pos2, fix2, rot2; the halfword sub.f2 = rand(); calls
 * St0b_lake_multipart_companion_mode_handlers[f09](rec). When sub.flags mask 0x01 is set: f09 = 0, the halfword at state = 0,
 * mask 0x01 cleared. Then Actor_anim_select_yaw_pose(rec, fAC, 0) and return when fAC changed from fAD, else
 * Actor_anim_tick_b(rec). */
void St0b_step_lake_multipart_companion(StgRec *rec) {
    u8 cur;

    rec->prev_anim_id = *(u8 *)&rec->anim_id;
    ((StgMove *)rec)->pos2 = ((StgMove *)rec)->pos;
    ((StgMove *)rec)->fix2 = ((StgMove *)rec)->fix;
    ((StgMove *)rec)->rot2 = ((StgMove *)rec)->rot;
    *(u16 *)&rec->sub.f2 = rand();
    PS1_FN(StgFn, St0b_lake_multipart_companion_mode_handlers[rec->f09])(rec);
    if (rec->sub.flags & 1) {
        rec->f09 = 0;
        STG_SET_BYTE_PAIR(rec->state, rec->f0B, 0, 0);
        rec->sub.flags &= 0xFFFE;
    }
    cur = *(u8 *)&rec->anim_id;
    if (rec->prev_anim_id != cur) {
        Actor_anim_select_yaw_pose((u8 *)rec, cur, 0);
        return;
    }
    Actor_anim_tick_b(rec);
}

/* Hands the record `rec` back to the 0x3C0-byte actor pool at D_8009F108: one call of Pool_defer_class20_free, which marks its slot for deferred release (a pending bit, masked by the in-use word) and clears its first byte; Pool_flush_pending_frees frees the slot later. */
void St0b_defer_record_3C0_free_CEA0(StgRec *rec) {
    Pool_defer_class20_free((u8 *)rec);
}

/* When state is 0: state = 1 and fAC = 0; unlike the start-animation steps it starts no clip. The
 * Stg_advance_from_state_0_clear_fAC family (its b copy in st0b by the suffix rule): ten copies in st03, st05, st06, st0a and st0b (tools/families.py --extent). */
void Stg_advance_from_state_0_clear_fAC_b(StgRec *rec) {
    if (rec->state == 0) {
        rec->state++;
        rec->anim_id = 0;
    }
}

extern u32 St0b_ground_probe_actor_handlers[];
s32 Record_height_probe(u8 *rec);
s32 Contact_move_actor(u8 *rec);

/* fAD = fAC; copies pos, fix, rot to pos2, fix2, rot2; f15E = 0x4210; f31E = rand(); calls
 * St0b_ground_probe_actor_handlers[f08](rec, rec + 0x308). When f31C mask 0x80 is set or fAC == 1: Actor_anim_select_yaw_pose(rec,
 * fAC, 0) if fAC changed from fAD, else Actor_anim_tick_b(rec). Otherwise: Actor_anim_select_no_yaw_pose(rec, fAC,
 * 0) if fAC changed, else Actor_anim_step_pose(rec); scratchpad halfwords at 0x128 = f54 and at 0x12C =
 * f58 (0 when f54 is nonzero); Actor_pose_build_yaw(rec). In both cases then: s = Record_height_probe(rec);
 * the word at group+0x30 = 0; Contact_move_actor(rec) goes to group+0x2C, and when its mask 0x1000 is
 * clear and pos.y == s, group+0x30 = 1; group+0x34 = (s != -1); Nearobj_append_single(rec + 0x180, 0xC0,
 * 0, 0x8000, f01, group + 0x38, group halfword +0x1E | 0x05880000, 0x800000, group halfword
 * +0x14 & 0x80); then the word at group+0x38 = 0. */
void St0b_step_ground_probe_actor_dispatch(ObjHdr *h) {
    StgRec *rec = (StgRec *)h;
    u8 *group;
    s16 probe_y; /* formlint: local `probe_y`: s16 -> s32 would give 23 differing lines, 568 -> 548 B */
    s32 probe;
    u32 v58;
    u8 cur; /* formlint: local `cur` as u32 would give 1 differing line, as s32 1 differing line */
    u8 cur2; /* formlint: local `cur2` as u32 would give 2 differing lines, as s32 2 differing lines */
    u16 *scr;
    s32 f14_mask;

    rec->prev_anim_id = rec->anim_id;
    ((StgMove *)rec)->pos2 = ((StgMove *)rec)->pos;
    ((StgMove *)rec)->fix2 = ((StgMove *)rec)->fix;
    ((StgMove *)rec)->rot2 = ((StgMove *)rec)->rot;
    rec->f15E = 0x4210;
    rec->f31E = rand();
    group = (u8 *)rec + 0x308; /* PS1-layout */
    PS1_FN(StgFn2, St0b_ground_probe_actor_handlers[rec->f08])(rec, (s32 *)group);
    if ((rec->f31C & 0x80) || ((cur = rec->anim_id) == 1)) {
        cur2 = rec->anim_id;
        if (rec->prev_anim_id != cur2) {
            Actor_anim_select_yaw_pose((u8 *)rec, cur2, 0);
        } else {
            Actor_anim_tick_b(rec);
        }
    } else {
        scr = (u16 *)MEMMAP_PTR(SCRATCHPAD(0x128));
        if (rec->prev_anim_id != cur) {
            Actor_anim_select_no_yaw_pose((u8 *)rec, cur, 0);
        } else {
            Actor_anim_step_pose(rec);
        }
        scr[0] = *(u16 *)&rec->rot_x; /* formlint: reread `rec->rot_x` x2 cached in a new local of the field's own type would give 19 differing lines */
        v58 = 0;
        if (rec->rot_x == 0) {
            v58 = *(u16 *)&rec->rot_z;
        }
        scr[2] = v58;
        Actor_pose_build_yaw((u8 *)rec);
    }
    probe_y = Record_height_probe((u8 *)rec);
    *(s32 *)(group + 0x30) = 0;
    probe = Contact_move_actor((u8 *)rec);
    *(s32 *)(group + 0x2C) = probe;
    if (!(probe & 0x1000) && rec->pos.y == probe_y) {
        *(s32 *)(group + 0x30) = 1;
    }
    *(s32 *)(group + 0x34) = (s32) (~probe_y != 0);
    f14_mask = *(u16 *)(group + 0x14) & 0x80;
    Nearobj_append_single((u8 *)rec + 0x180 /* PS1-layout */, 0xC0, 0, 0x8000, rec->f01, group + 0x38 /* PS1-layout */, *(u16 *)(group + 0x1E) | 0x05880000, 0x800000, f14_mask); /* PS1-layout: vector array at +0x180 */
    *(s32 *)(group + 0x38) = 0;
}

extern u8 St0b_ground_probe_actor_collision_bounds[];

/* Mode 0 of the actor St0b_step_ground_probe_actor_dispatch runs (St0b_ground_probe_actor_handlers[0]; mode 1 is St0b_step_flagged_substates): sets up the group
 * at +0x308 (fields +0x14 to +0x3C) and calls Chase_init(group + 0x40, 0xB, 0). Writes f158, the word at +0x15C and f15E, sets f6E, fB0
 * and fB2 from byte 0xB of D_80098844[f02], times 16, points f78 at St0b_ground_probe_actor_collision_bounds and moves to mode 1. */
void St0b_init_ground_probe_actor(StgRec *rec, s32 *group_words) {
    u8 *group = (u8 *)group_words;
    s32 kind_x16;

    /* PS1-layout: grp is a group of s16/s32 fields (0x14..0x3C) with a record at 0x40 */
    *(s16 *)(group + 0x14) = 2; /* PS1-layout */
    ((StgSub308 *)group)->timer = 0;
    ((StgSub308 *)group)->aim_yaw = 0;
    *(s16 *)(group + 0x1E) = PS1_P(u8, PS1_P(u32, D_80098844)[rec->f02])[0xA]; /* PS1-layout: the +0x1E store, and the model record's byte +0xA */
    if (rec->f0C == 1) {
        *(s16 *)(group + 0x26) = rec->f0D * 0x200; /* PS1-layout */
    } else {
        *(s16 *)(group + 0x26) = 0; /* PS1-layout */
    }
    ((StgSub308 *)group)->f22 = 8; /* the speed, f22 then f20 */
    ((StgSub308 *)group)->f20 = 8;
    *(s16 *)(group + 0x28) = *(s8 *)&rec->f0E * 0xC8 - 0x6A4; /* PS1-layout */
    *(s32 *)(group + 0x2C) = 0; /* PS1-layout */
    ((StgSub308 *)group)->f30 = 0;
    ((StgSub308 *)group)->f34 = 0;
    *(s16 *)(group + 0x2A) = -1; /* PS1-layout */
    *(s32 *)(group + 0x38) = 0; /* PS1-layout */
    *(s32 *)(group + 0x3C) = 0; /* PS1-layout */
    Chase_init(group + 0x40, 0xB, 0); /* PS1-layout */
    rec->f00 |= 2;
    Table_lookup_entry_stage((u8 *)rec, NULL);
    rec->scale_xy = 0x02000200;
    STG_SET_SCALEZ_COLOUR(rec, 0x200, 0);
    rec->f15E = 0x4210;
    rec->prev_anim_id = 0xFF;
    STG_SET_HALF_PAIR(rec->f64, rec->f66, 0, 0);
    rec->anim_id = 0;
    /* Carry Q1 (user 2026-11-11): the per-kind byte may alias rec. The asm
     * loads it before the independent rec stores; a later load cannot move above them.
     * kind_x16 is also used for fB0/fB2. */
    rec->f6E = kind_x16 = (u32)PS1_P(u8, PS1_P(u32, D_80098844)[rec->f02])[0xB] << 4; /* PS1-layout: the model record's byte +0xB */
    rec->f78 = PS1_A(St0b_ground_probe_actor_collision_bounds);
    rec->f08 = 1;
    rec->f09 = 0;
    rec->state = 0;
    rec->fB0 = kind_x16;
    rec->fB2 = kind_x16;
}

void St0b_apply_pending_damage(StgRec *, StgRec *);
void St0b_step_turn_lean_sway(StgRec *, u8 *);
void St0b_step_vertical_toward_limit(StgRec *, u8 *);
void St0b_ramp_f54_and_spawn_effect_pairs(StgRec *, StgRec *);
typedef void StgFnSub(StgRec *, u8 *); /* the handlers of St0b_ground_probe_actor_mode_handlers take the sub-record at +0x308 as bytes */
extern u32 St0b_ground_probe_actor_mode_handlers[];

/* A state handler of the table St0b_ground_probe_actor_handlers (StgFn2): h is the record's sub-record at +0x308, whose halfword of flag bits at +0x14 steers it.
 * It runs the helpers for the flags, advances the mode byte fAC (0 -> 1 -> 2 -> 3), calls the handler of the sub-state f09 and, when flag bit 1 is set,
 * moves f09 on (0 -> 1 or 2, 1 -> 0 or 2, 2 -> 0 with f08 = 2) and clears that bit. */
void St0b_step_flagged_substates(StgRec *rec, s32 *h) {
    u32 flags;

    if (((StgSub308 *)h)->flags & 2) {
        St0b_apply_pending_damage(rec, (StgRec *)h);
    }
    if (!(((StgSub308 *)h)->flags & 0x80)) {
        St0b_ramp_f54_and_spawn_effect_pairs(rec, (StgRec *)h);
        St0b_step_turn_lean_sway(rec, (u8 *)h);
        St0b_step_vertical_toward_limit(rec, (u8 *)h);
    }
    switch ((u8)rec->anim_id) {
    case 0:
        if (((StgSub308 *)h)->flags & 4) {
            rec->anim_id = 1;
        }
        if (((StgSub308 *)h)->flags & 0x100) {
            rec->anim_id = 2;
        }
        break;
    case 1:
        if (rec->fA7 == -1) { /* fA7 is read again in case 2: one cached local changes 25 lines, 524 -> 532 B */
            if (((StgSub308 *)h)->flags & 4) {
                rec->anim_id = 1;
                rec->prev_anim_id = 0xFF;
            } else {
                rec->anim_id = 0;
            }
        }
        if (((StgSub308 *)h)->flags & 0x100) {
            rec->anim_id = 2;
        }
        break;
    case 2:
        if (rec->fA7 == -1) {
            rec->anim_id = 3;
        }
        break;
    }
    PS1_FN(StgFnSub, St0b_ground_probe_actor_mode_handlers[rec->f09])(rec, (u8 *)h); /* f09 is read again for the switch: one cached local changes 43 lines */
    flags = ((StgSub308 *)h)->flags;
    if (flags & 1) {
        switch (rec->f09) {
        case 0:
            if (flags & 0x80) {
                goto set_mode_2;
            }
            rec->f09 = 1;
            STG_SET_BYTE_PAIR(rec->state, rec->f0B, 0, 0);
            break;
        case 1:
            if (!(flags & 0x80)) {
                goto clear_mode;
            }
set_mode_2:
            rec->f09 = 2;
            STG_SET_BYTE_PAIR(rec->state, rec->f0B, 0, 0);
            break;
        case 2:
            rec->f08 = 2;
clear_mode:
            rec->f09 = 0;
            STG_SET_BYTE_PAIR(rec->state, rec->f0B, 0, 0);
            break;
        default:
            STG_SET_BYTE_PAIR(rec->state, rec->f0B, 0, 0);
            break;
        }
        ((StgSub308 *)h)->flags = ((StgSub308 *)h)->flags & 0xFFFE;
    }
}

/* w = the word at grp+0x38; dmg = w & 0xFFFFFF. dmg != 0: when w mask 0x18000000 is set (any),
 * fB2 = f6E, f6E -= dmg, and when f6E <= 0 the halfword at grp+0x14 = (it & 0xFFC5) | 0x81;
 * Sound_queue_command_at(0xA0, rec pos); f15E = 0x7FFF; with the mask clear, Sound_queue_command_at(0xA3, rec
 * pos) instead. Either way the halfword at grp+0x14 then gets mask 0x04 set; with dmg == 0 it
 * has mask 0x04 cleared. */
void St0b_apply_pending_damage(StgRec *rec, StgRec *grp) {
    u32 w;
    s32 dmg;
    u32 flags;

    w = *(u32 *)&grp->f38;
    dmg = w & 0x00FFFFFF;
    if (dmg != 0) {
        if (w & 0x18000000) {
            rec->fB2 = rec->f6E;
            rec->f6E -= dmg;
            if (rec->f6E <= 0) {
                *(u16 *)&grp->pos.x = (*(u16 *)&grp->pos.x & 0xFFC5) | 0x81;
            }
            Sound_queue_command_at(0xA0, &rec->pos);
            rec->f15E = 0x7FFF;
        } else {
            Sound_queue_command_at(0xA3, &rec->pos);
        }
        flags = *(u16 *)&grp->pos.x | 4;
    } else {
        flags = *(u16 *)&grp->pos.x & 0xFFFB;
    }
    *(u16 *)&grp->pos.x = flags;
}

void Stg_spawn_effect_pair_below(StgRec *, StgRec *);

/* Flags are the halfword at other +0x14, the counter is the halfword at +0x1A. When fAC (as u8)
 * == 1, clears mask 0x20. Mask 0x20 set: with mask 0x40 set, calls Stg_spawn_effect_pair_below(rec, other)
 * when counter & 3 is 0, then counter++; without it, f54 >= 0x200 sets f54 = 0x200 and mask
 * 0x40, else f54 += 0x20. Mask 0x20 clear: counter = 0, clears mask 0x40, f54 -= 0x20 while f54
 * > 0. Then, when (u32)f80 <= 0x8FFFF and mask 0x200 is clear, sets mask 0x200 and calls
 * Sound_queue_command_at(0x150, &pos); when (u32)f80 > 0x240000, clears mask 0x200. */
void St0b_ramp_f54_and_spawn_effect_pairs(StgRec *rec, StgRec *other) {

    if ((u8)rec->anim_id == 1) {
        *(u16 *)&((StgMove *)other)->pos.x = *(u16 *)&((StgMove *)other)->pos.x & 0xFFDF;
    }
    if (*(u16 *)&((StgMove *)other)->pos.x & 0x20) {
        if (*(u16 *)&((StgMove *)other)->pos.x & 0x40) {
            if (!(*(u16 *)&((StgMove *)other)->pos.w & 3)) {
                Stg_spawn_effect_pair_below(rec, other);
            }
            *(u16 *)&((StgMove *)other)->pos.w = *(u16 *)&((StgMove *)other)->pos.w + 1;
        } else if (rec->rot_x >= 0x200) {
            rec->rot_x = 0x200;
            *(u16 *)&((StgMove *)other)->pos.x = *(u16 *)&((StgMove *)other)->pos.x | 0x40;
        } else {
            rec->rot_x = rec->rot_x + 0x20;
        }
    } else {
        ((StgMove *)other)->pos.w = 0;
        *(u16 *)&((StgMove *)other)->pos.x = *(u16 *)&((StgMove *)other)->pos.x & 0xFFBF;
        if (rec->rot_x > 0) {
            rec->rot_x = rec->rot_x - 0x20;
        }
    }
    if ((u32)rec->f80 <= 0x8FFFFU) {
        if (!(*(u16 *)&((StgMove *)other)->pos.x & 0x200)) {
            *(u16 *)&((StgMove *)other)->pos.x = *(u16 *)&((StgMove *)other)->pos.x | 0x200;
            Sound_queue_command_at(0x150, &rec->pos);
        }
    }
    if ((u32)rec->f80 > 0x240000U) {
        *(u16 *)&((StgMove *)other)->pos.x = *(u16 *)&((StgMove *)other)->pos.x & 0xFDFF;
    }
}

/* Spawns two kind-0x24 records (pool Pool_take_class60_actor) 0xC80 ahead of the record, 0x1900 below it (Offset_rotate_y's
 * vertical argument: positive Y is down) and 0x480 to either side, turned by the heading f56; f44/f48 come from a 0x600
 * forward vector (Math_round_fixed_to_s16) and f46 = 0x6000. Sound 0xD0 when either came out. Called every fourth tick by St0b_ramp_f54_and_spawn_effect_pairs. */
void Stg_spawn_effect_pair_below(StgRec *rec, StgRec *unused) {
    s32 forward[4];
    StgPosArr angles;
    StgPos32 offset;
    StgRec *first;
    StgRec *second;
    s32 spawned = 0;

    Offset_rotate_y(forward, rec->f56, 0x600, 0, 0);
    Math_round_fixed_to_s16(forward, angles.values);
    first = (StgRec *)Pool_take_class60_actor();
    if (first != NULL) {
        first->f00 = 3;
        first->f02 = 1;
        first->f04 = 0;
        first->f0F = 0x24;
        Offset_rotate_y((s32 *)&offset, rec->f56, 0xC80, 0x1900, 0x480);
        ((StgMove *)first)->fix = offset;
        ((StgMove *)first)->fix.x += rec->f1C;
        ((StgMove *)first)->fix.y += rec->f20;
        ((StgMove *)first)->fix.z += rec->f24;
        Math_round_fixed_to_s16(((StgMotionArr *)first)->fix.values, ((StgMotionArr *)first)->pos.values);
        first->vel_x = (u32)(s32)angles.point.x << 8;
        first->vel_y = 0x6000;
        first->vel_z = (u32)(s32)angles.point.z << 8;
        spawned = 1;
        first->f4A = 0;
        first->f50 = 0;
        first->accel_y = 0;
        first->accel_x = 0;
    }
    second = (StgRec *)Pool_take_class60_actor();
    if (second != NULL) {
        second->f00 = 3;
        second->f02 = 1;
        second->f04 = 0;
        second->f0F = 0x24;
        Offset_rotate_y((s32 *)&offset, rec->f56, 0xC80, 0x1900, -0x480);
        ((StgMove *)second)->fix = offset;
        ((StgMove *)second)->fix.x += rec->f1C;
        ((StgMove *)second)->fix.y += rec->f20;
        ((StgMove *)second)->fix.z += rec->f24;
        Math_round_fixed_to_s16(((StgMotionArr *)second)->fix.values, ((StgMotionArr *)second)->pos.values);
        second->vel_x = (u32)(s32)angles.point.x << 8;
        second->vel_y = 0x6000;
        second->vel_z = (u32)(s32)angles.point.z << 8;
        spawned = 1;
        second->f4A = 0;
        second->f50 = 0;
        second->accel_y = 0;
        second->accel_x = 0;
    }
    if (spawned != 0) {
        /* second is NULL when only the first spawn succeeded: the original passes second + 0x14 unchecked (RAM 0x14; m7-sanplay1) */
        Sound_queue_command_at(0xD0, &PS1_LOW_IF_NULL(StgMove, (StgMove *)second)->pos);
    }
}

extern s16 St0b_lean_sway_angles[36];

/* A stage object's sway (PS1-layout: blk is the sub-block: +0x14 its flag halfword, +0x16 a halfword whose bits 4..5 are the rest frame, +0x2A a signed frame counter, -1 = settling;
 * rec f56 the yaw, f58 the lean): bit 0x10 / 0x8 turns the yaw by +0x20 / -0x20 (mod 0x1000) and leans it down to -0x80 / up to 0x80 in steps of 8, counter = -1; otherwise, counter -1:
 * the lean settles to 0 by 8, then the counter is the rest frame; else the lean follows the table St0b_lean_sway_angles[counter % 36] and the counter runs up (mod 0x8000). */
void St0b_step_turn_lean_sway(StgRec *rec, u8 *blk) {
    u32 f = ((StgSub308 *)blk)->flags;

    if (f & 0x10) {
        rec->f56 = ((u16)rec->f56 + 0x20) & 0xFFF;
        if (rec->rot_z >= -0x7F) {
            rec->rot_z -= 8;
        }
        *(s16 *)(blk + 0x2A) = -1; /* PS1-layout */
    } else if (f & 8) {
        rec->f56 = ((u16)rec->f56 - 0x20) & 0xFFF;
        if (rec->rot_z < 0x80) {
            rec->rot_z += 8;
        }
        *(s16 *)(blk + 0x2A) = -1; /* PS1-layout */
    } else if (*(s16 *)(blk + 0x2A) == -1) { /* PS1-layout */
        if (rec->rot_z != 0) {
            if (rec->rot_z > 0) {
                rec->rot_z -= 8;
            } else {
                rec->rot_z += 8;
            }
            if (rec->rot_z != 0) {
                return;
            }
        }
        *(u16 *)(blk + 0x2A) = (*(u16 *)(blk + 0x16) >> 4) & 3; /* PS1-layout */
    } else {
        rec->rot_z = St0b_lean_sway_angles[*(s16 *)(blk + 0x2A) % 36]; /* PS1-layout */
        *(u16 *)(blk + 0x2A) = (*(u16 *)(blk + 0x2A) + 1) & 0x7FFF; /* PS1-layout */
    }
}

/* Moves pos.y toward a limit: the halfword at blk +0x28 when pos.x is within 0x2C00 of 0x1200
 * and pos.z within 0x2A00 of -0x600, else -0x7D0. Above the limit: the halfword at +0x20 grows
 * by 8 while below 0x20, +0x22 is set to 8, and pos.y drops by the +0x20 value, not below the
 * limit. Below the limit: the same mirrored with +0x22 and +0x20, pos.y rising, not above the
 * limit. At the limit both are set to 8. Ends with f20 = pos.y << 16. */
void St0b_step_vertical_toward_limit(StgRec *rec, u8 *blk) {
    /* PS1-layout: blk is a sub-block (+0x20 and +0x22 two speeds, +0x28 the limit used inside the window) */
    s32 dx;
    s32 dz;
    s16 t; /* formlint: local `t`: s16 -> s32 would give 29 differing lines, 348 -> 304 B */
    s32 x;
    s16 limit; /* formlint: local `limit`: s16 -> s32 would give 10 differing lines, 348 -> 344 B */

    x = rec->pos.x;
    dx = x - 0x1200;
    if (dx >= 0 ? dx < 0x2C00 : (0x1200 - x) < 0x2C00) {
        dz = rec->pos.z + 0x600;
        if (dz >= 0 ? dz < 0x2A00 : -dz < 0x2A00) {
            limit = *(u16 *)(blk + 0x28); /* PS1-layout */
        } else {
            limit = -0x7D0; /* matching form: the default is set in each failing arm (a duplicated arm) */
        }
    } else {
        limit = -0x7D0; /* matching form: see above */
    }
    if (rec->pos.y > limit) { /* matching form: y on the left (operand order decides the load order) */
        t = ((StgSub308 *)blk)->f20;
        if (t < 0x20) {
            ((StgSub308 *)blk)->f20 = t + 8;
        }
        ((StgSub308 *)blk)->f22 = 8;
        t = (u16)rec->pos.y - *(u16 *)(blk + 0x20); /* PS1-layout */
        rec->pos.y = t;
        if (t < limit) {
            rec->pos.y = limit;
        }
    } else if (rec->pos.y < limit) {
        t = ((StgSub308 *)blk)->f22;
        if (t < 0x20) {
            ((StgSub308 *)blk)->f22 = t + 8;
        }
        ((StgSub308 *)blk)->f20 = 8;
        t = (u16)rec->pos.y + *(u16 *)(blk + 0x22); /* PS1-layout */
        rec->pos.y = t;
        if (limit < t) {
            rec->pos.y = limit;
        }
    } else {
        ((StgSub308 *)blk)->f22 = 8;
        ((StgSub308 *)blk)->f20 = 8;
    }
    rec->f20 = (u32)(s32)rec->pos.y << 16;
}

/* Returns 1 when f56 is within 0x50 of Bearing_between_vec(rec + 0x1C, player fix) (difference tested
 * in either direction, no wrap), else 0. The call is made again in each arm (the st05 copy's form). */
s32 Stg_actor_faces_player(StgRec *rec) {
    PL_WORK *pl = (PL_WORK *)Player_work;
    VECTOR *pos = (VECTOR *)((u8 *)rec + 0x1C); /* PS1-layout */

    if ((rec->f56 - Bearing_between_vec(pos, (VECTOR *)&pl->fix) < 0
             ? Bearing_between_vec(pos, (VECTOR *)&pl->fix) - rec->f56
             : rec->f56 - Bearing_between_vec(pos, (VECTOR *)&pl->fix)) < 0x50) {
        return 1;
    }
    return 0;
}

/* When state is 0: the halfword at blk +0x18 = (halfword at +0x16) % 40 + 0x5A, state++. Then r
 * = Chase_step_toward_player(blk + 0x40, rec), Actor_move_by_heading(rec, 0x300, 0, 0), and the halfword at
 * +0x26 drops by 0x30 when it was >= 0. Flags are the halfword at +0x14: r nonzero sets mask
 * 0x20. r zero clears it, and when f0C == 2, the +0x18 value is negative and (s8)f0F == 0, sets
 * mask 0x11 if Bearing_step_yaw(&pos, Player_work + 0x14, f56, 0x800) as a signed halfword is > 0,
 * else mask 0x09. Then, when f0C == 1 and the +0x26 value is now negative, clears mask 0x20 and
 * sets mask 0x09. Ends by decrementing the +0x18 halfword. */
void St0b_step_lake_advance_and_turn_flags(StgRec *rec, u8 *blk) {
    s16 v26;
    s32 r;
    PL_WORK *pl = (PL_WORK *)Player_work;

    if (rec->state == 0) {
        ((StgSub308 *)blk)->timer = (*(s16 *)(blk + 0x16) % 40) + 0x5A; /* PS1-layout */
        rec->state = rec->state + 1;
    }
    r = Chase_step_toward_player(blk + 0x40, (u8 *)rec); /* PS1-layout */
    Actor_move_by_heading((u8 *)rec, 0x300, 0, 0);
    v26 = *(s16 *)(blk + 0x26);
    if (v26 >= 0) {
        *(s16 *)(blk + 0x26) = v26 - 0x30; /* PS1-layout */
    }
    if (r != 0) {
        ((StgSub308 *)blk)->flags = ((StgSub308 *)blk)->flags | 0x20;
    } else {
        ((StgSub308 *)blk)->flags = ((StgSub308 *)blk)->flags & 0xFFDF;
        if ((rec->f0C == 2) && (((StgSub308 *)blk)->timer < 0) && ((s8)rec->f0F == 0)) {
            if ((s32)((u32)Bearing_step_yaw((SVECTOR *)&rec->pos, (SVECTOR *)&pl->pos, rec->f56, 0x800) << 16) > 0) {
                ((StgSub308 *)blk)->flags = ((StgSub308 *)blk)->flags | 0x11;
            } else {
                ((StgSub308 *)blk)->flags = ((StgSub308 *)blk)->flags | 9;
            }
        }
    }
    if ((rec->f0C == 1) && (*(s16 *)(blk + 0x26) < 0)) {
        ((StgSub308 *)blk)->flags = (((StgSub308 *)blk)->flags & 0xFFDF) | 9;
    }
    ((StgSub308 *)blk)->timer = (u16)((StgSub308 *)blk)->timer - 1;
}

s32 Stg_actor_faces_player(StgRec *);

/* Advances while the contact timer runs. The selected contact mode
 * determines whether contact can finish the step early. */
void St0b_step_timed_contact_advance(StgRec *rec, u8 *contact_state) {
    if (rec->state == 0) {
        /* the store is written in each arm: a shared local or a ?: puts the 0x40 in a0 (3 lines differ) or grows the function */
        if (rec->f0C == 1) {
            ((StgSub308 *)contact_state)->timer = 0x40;
        } else {
            ((StgSub308 *)contact_state)->timer = (*(u16 *)((u8 *)contact_state + 0x16) & 0x1F) + 0x40; /* PS1-layout */
        }
        rec->state = rec->state + 1;
    }
    Actor_move_by_heading((u8 *)rec, 0x120, 0, 0);
    if ((rec->f0C == 1) || (*(s8 *)&rec->f0F == 1)) {
        Chase_reset((u8 *)contact_state + 0x40); /* PS1-layout */
        if (((StgSub308 *)contact_state)->timer == 0) {
            rec->f0C = 0;
            goto set_flag;
        }
    } else if (rec->f0C == 2) {
        Chase_step_toward_player((u8 *)contact_state + 0x40, (u8 *)rec); /* PS1-layout */
        if (Stg_actor_faces_player(rec) != 0) {
            goto set_flag;
        }
        if (((StgSub308 *)contact_state)->timer == 0) {
set_flag:
            ((StgSub308 *)contact_state)->flags = (((StgSub308 *)contact_state)->flags & 0xFFE7) | 1;
        }
    }
    ((StgSub308 *)contact_state)->timer = (u16)((StgSub308 *)contact_state)->timer - 1;
}

/* Advances the actor's descent and spawns effects before the burst. The burst clears f00 bit 1,
 * then sets the completion bit in the actor sub-record. */
void Stg_step_lake_actor_descent_burst(StgRec *rec, u8 *state_data) {
    s32 offset[4];
    StgPosArr position;
    StgFx *fx;
    StgSub308 *sub = (StgSub308 *)state_data;

    switch (rec->state) {
    case 0:
        fx = (StgFx *)Pool_take_small_effect();
        if (fx != NULL) {
            fx->flag = 5;
            fx->kind = 0x80;
            fx->f3 = 0x41;
            fx->pos = rec->pos;
        }
        Sound_queue_command_at(0xA1, &rec->pos);
        sub->timer = 0x78;
        sub->f24 = 8;
        sub->f1C = 0;
        sub->flags |= 0x100;
        Offset_rotate_y(offset, rec->f56, 0x3C00, 0, 0);
        offset[0] += ((StgMove *)rec)->fix.x;
        offset[2] += ((StgMove *)rec)->fix.z;
        Math_round_fixed_to_s16(offset, position.values);
        rec->state = rec->state + 1;
        break;
    case 1:
        if (sub->f1C == 0xA) {
            sub->f24 = 8;
        }
        if (sub->f1C == 0x1E) {
            sub->f24 = 0xC;
        } else if (sub->f1C == 0x32) {
            sub->f24 = 0x10;
        }
        if (sub->f1C < 0x3C) {
            Actor_move_by_heading((u8 *)rec, 0x100, 0, 0);
        }
        rec->pos.y = rec->pos.y + sub->f24;
        rec->f20 = (u32)(s32)rec->pos.y << 16;
        if ((sub->f2C & 0x1000) || sub->f30 == 1) {
            sub->timer = 0;
            rec->state = rec->state + 1;
        }
        break;
    case 2:
        /* the effect spawn is written in both arms (one shared spawn compiles to a different layout) */
        if (sub->f34 == 1) {
            if ((sub->timer & 3) == 0) {
                fx = (StgFx *)Pool_take_small_effect();
                if (fx != NULL) {
                    fx->flag = 5;
                    fx->kind = 0x80;
                    fx->f3 = 0x42;
                    fx->pos.x = rec->pos.x + (rand() & 0x3F);
                    fx->pos.y = rec->pos.y + (rand() & 0x3F);
                    fx->pos.z = rec->pos.z + (rand() & 0x3F);
                }
                /* the original calls this unconditionally: with no effect allocated fx is 0 and the position read is low RAM at +0x38, which the PC maps explicitly */
                Sound_queue_command_at(0xA1, &PS1_P_LOW(StgFx, PS1_A(fx))->pos);
            }
        } else if (sub->timer == 0) {
            fx = (StgFx *)Pool_take_small_effect();
            if (fx != NULL) {
                fx->flag = 5;
                fx->kind = 0x80;
                fx->f3 = 0x42;
                fx->pos.x = rec->pos.x + (rand() & 0x3F);
                fx->pos.y = rec->pos.y + (rand() & 0x3F);
                fx->pos.z = rec->pos.z + (rand() & 0x3F);
            }
            sub->effect = PS1_A(Pool_take_small_effect());
            if (sub->effect != 0) {
                /* the original reloads the effect's address from sub->f04 before every store (written out to match) */
                PS1_P(StgFx, sub->effect)->flag = 5;
                PS1_P(StgFx, sub->effect)->kind = 0x10;
                PS1_P(StgFx, sub->effect)->f3 = 5;
                PS1_P(StgFx, sub->effect)->pos.x = rec->pos.x;
                PS1_P(StgFx, sub->effect)->pos.y = 0;
                PS1_P(StgFx, sub->effect)->pos.z = rec->pos.z;
            }
            /* the original calls this unconditionally: with no effect allocated fx is 0 and the position read is low RAM at +0x38, which the PC maps explicitly */
            Sound_queue_command_at(0x14D, &PS1_P_LOW(StgFx, PS1_A(fx))->pos);
        }
        if (sub->timer == 2) {
            rec->f00 &= 0xFD;
        } else if (sub->timer == 7) {
            rec->state = rec->state + 1;
        }
        sub->timer = sub->timer + 1;
        break;
    case 3:
        sub->flags |= 1;
        break;
    }
    if (rec->state < 2) {
        fx = (StgFx *)Pool_take_small_effect();
        if (fx != NULL) {
            fx->flag = 1;
            fx->kind = 0xB;
            fx->f3 = 3;
            fx->f0E = 0x14;
            fx->f0C = 0;
            fx->f0D = 0;
            fx->f0F = 8;
            fx->f1C = rec->pos.x;
            fx->f1E = rec->pos.y;
            fx->f20 = rec->pos.z;
            fx->f09 = sub->f16 & 0xF;
        }
    }
    sub->f1C = sub->f1C + 1;
}

/* Calls Pool_defer_class20_free(rec); unused is unused. */
void St0b_defer_record_3C0_free_E34C(StgRec *rec, s32 *unused) {
    Pool_defer_class20_free((u8 *)rec);
}

extern u32 St0b_lake_sway_phase_handlers[];
typedef struct {
    u16 v[5];
} StgBaseY5; /* the five base heights of the table St0b_lake_sway_base_heights (10 bytes, PS1-layout) */
extern StgBaseY5 St0b_lake_sway_base_heights;
void Stg_init_lake_scene_sway(StgRec *actor);

/* Runs the phase callback and applies its Y/Z offsets. For the active
 * sway arms, sets the height from the phase's base plus the periodic offset. */
void Stg_step_lake_scene_sway(ObjHdr *header) {
    StgRec *actor = (StgRec *)header;
    StgBaseY5 base_heights;
    s32 height;
    s32 sway;

    base_heights = St0b_lake_sway_base_heights;
    if (actor->f09 == 0) {
        Stg_init_lake_scene_sway(actor);
    }
    PS1_FN(StgFn, St0b_lake_sway_phase_handlers[actor->f0C])(actor);
    if (actor->f0C != 0) {
        if (actor->f0D != 0) { /* the fields are read in place: caching f0D, f0E or f0F in a local changes 11-28 lines and shrinks the function from 520 to 504 bytes */
            actor->pos.y = actor->pos.y - (s8)actor->f0E;
            actor->pos.z = actor->pos.z - (s8)actor->f0F;
        }
        height = base_heights.v[actor->f0C];
        sway = D_800BBCF8[(actor->f0B + actor->f0C * 7) & 0x3F] * 0x100 >> 16; /* matching form: a plain >> 8 of the table entry compiles to lhu, sll 16, sra 24; the original loads it with lh, sra 8 */
        goto set_y;
    }
    if (actor->f0D != 0) {
        actor->pos.y = actor->pos.y - (s8)actor->f0E;
        actor->pos.z = actor->pos.z - (s8)actor->f0F;
    } else {
        height = base_heights.v[0];
        sway = D_800BBCF8[actor->f0B & 0x3F] * 0x100 >> 16; /* matching form: a plain >> 8 of the table entry compiles to lhu, sll 16, sra 24; the original loads it with lh, sra 8 */
set_y: /* the shared tail of the two sway arms: the height is the table height plus the sway */
        height += sway; /* accumulated into height: `pos.y = height + sway` puts the sum in v0 instead of v1 (2 lines) */
        actor->pos.y = height;
    }
    ((StgMove *)actor)->pos2 = ((StgMove *)actor)->pos;
    ((StgMove *)actor)->fix2 = ((StgMove *)actor)->fix;
    ((StgMove *)actor)->rot2 = ((StgMove *)actor)->rot;
    actor->f0B = actor->f0B + 1;
    Actor_anim_tick_b(actor);
}

/* Sets the scene actor's scale, color and first animation.
 * Clears the sway timer and the phase callback's local state. */
void Stg_init_lake_scene_sway(StgRec *actor) {
    actor->scale_xy = 0x02000200;
    STG_SET_SCALEZ_COLOUR(actor, 0x200, 0);
    actor->f15E = 0x4210;
    actor->f00 |= 2;
    Table_lookup_entry_stage((u8 *)actor, &actor->f03);
    Actor_anim_select_yaw_pose((u8 *)actor, 0, 0);
    actor->f0D = 0;
    actor->state = 0;
    actor->f0B = 0;
    actor->f09++;
}

/* When state is 0: Actor_anim_select_yaw_pose(rec, 0, 0), f0D++ if D_800C4C50 == 2 else f0D = 0, state++.
 * Every call: f0D = 0 when the byte at +8 of D_800C4C48 is 2 and the word at +0x10 is 0xDE. */
void St0b_step_lake_sway_phase_0(StgRec *rec) {
    u8 *scene = D_800C4C48;

    if (rec->state == 0) {
        Actor_anim_select_yaw_pose((u8 *)rec, 0, 0);
        if (D_800C4C50 == 2) {
            rec->f0D = rec->f0D + 1;
        } else {
            rec->f0D = 0;
        }
        rec->state = rec->state + 1;
    }
    if (scene[8] == 2 && *(s32 *)&scene[0x10] == 0xDE) {
        rec->f0D = 0;
    }
}

extern s32 D_800C4C58;

/* Lake sway dispatch phase 1. Starts animation 0 on entry.
 * While scene mode 2 is active, enables the stored offsets at tick 0x64
 * and returns to the base sway at tick 0x17C. */
void St0b_step_lake_sway_phase_1(StgRec *actor) {
    if (actor->state == 0) {
        Actor_anim_select_yaw_pose((u8 *)actor, 0, 0);
        actor->state++;
    }
    if (D_800C4C50 == 2) {
        if (D_800C4C58 == 0x64) {
            *(u8 *)&actor->f0D = *(u8 *)&actor->f0D + 1;
        } else if (D_800C4C58 == 0x17C) {
            actor->f0D = 0;
        }
    }
}

/* Lake sway dispatch phase 2. Starts animation 0 on entry.
 * While scene mode 2 is active, enables the stored offsets at tick 0x64
 * and returns to the base sway at tick 0x118. */
void St0b_step_lake_sway_phase_2(StgRec *actor) {
    if (actor->state == 0) {
        Actor_anim_select_yaw_pose((u8 *)actor, 0, 0);
        actor->state++;
    }
    if (D_800C4C50 == 2) {
        if (D_800C4C58 == 0x64) {
            actor->f0D++;
        } else if (D_800C4C58 == 0x118) {
            actor->f0D = 0;
        }
    }
}

/* Lake sway dispatch phase 3. Starts animation 0 on entry.
 * While scene mode 2 is active, enables the stored offsets at tick 0x1E
 * and returns to the base sway at tick 0x8C. */
void St0b_step_lake_sway_phase_3(StgRec *actor) {
    if (actor->state == 0) {
        Actor_anim_select_yaw_pose((u8 *)actor, 0, 0);
        actor->state++;
    }
    if (D_800C4C50 == 2) {
        if (D_800C4C58 == 0x1E) {
            actor->f0D++;
        } else if (D_800C4C58 == 0x8C) {
            actor->f0D = 0;
        }
    }
}

/* When state is 0: Actor_anim_select_yaw_pose(rec, 0, 0), state++. */
void Stg_start_animation_0(StgRec *rec) {
    if (rec->state == 0) {
        Actor_anim_select_yaw_pose((u8 *)rec, 0, 0);
        rec->state++;
    }
}

extern u32 St0b_homing_shot_states[];

/* Dispatch by f08 through St0b_homing_shot_states.
 * The table starts and steps the homing shot. */
void Stg_dispatch_homing_shot_state(ObjHdr *hdr) {
    PS1_FN(StgFn, St0b_homing_shot_states[((StgRec *)hdr)->f08])(((StgRec *)hdr));
}

/* The 0x2C-byte rows of the spawn table that starts at St0b_homing_shot_kinds, indexed by the object's f03 (PS1-layout): +0 the byte for f02, +1 the
 * address Table_lookup_entry_stage gets, +2 the speed stored at f6E, +4 a second speed, +0x10 (St0b_homing_shot_collision_bounds) the 12 bytes f78 points at, +0x1C the
 * index of the handler in St0b_homing_shot_launch_cues, +0x20 the byte for f0B. Each view below starts at its own symbol, as the original's references do. */
extern u8 St0b_homing_shot_kinds[];
extern u16 St0b_homing_shot_speeds[];
extern s16 St0b_homing_shot_accelerations[];
extern u8 St0b_homing_shot_collision_bounds[];
extern u8 St0b_homing_shot_cue_indices[];
extern u8 St0b_homing_shot_homing_frames[];
extern u32 St0b_homing_shot_launch_cues[];
void Stg_homing_shot_add_near_entry(StgRec *rec);

/* The trail of past positions at +0xD4 of the homing shot and the homing orb (PS1-layout, partial view; m7-subrec18): 8-byte
 * positions, newest first, each frame shifted one slot down. Readers: Stg_homing_shot_step (hist[0..3]) and Stg_homing_orb_fly
 * (hist[0..5]); the homing shot keeps four, the homing orb six. Stg_homing_shot_init seeds them with its tagged raw stores (kept:
 * its frame-pad comment is a devicelint D5 finding once the function is in a range; m7-subrec18). */
typedef struct {
    u8 pad00[0xD4];
    StgPos hist[6]; /* 0xD4 */
} St0bPosTrailRec;
PS1_LAYOUT(St0bPosTrailRec, 0x104);

/* Init from row f03 of the 0x2C-byte table at St0b_homing_shot_kinds: zeroes +0xBC, fC0, fC4, +0xC8, f00 |=
 * 6, f78 = St0b_homing_shot_collision_bounds + f03 * 0x2C. Rotates (0, 0, -0x1000) by the matrix at +0x8C, normalises
 * it and stores it at +0xCC; f6E = the St0b_homing_shot_speeds entry, f44, f46, f48 = vector * that >> 4,
 * f4C, f4E, f50 = vector * the St0b_homing_shot_accelerations entry >> 4. Calls Table_lookup_entry_stage, copies pos into the
 * halfwords at +0xAC..+0xB0, f1C, f20, f24 = pos << 16, copies pos to the StgPos at +0x2C,
 * +0xD4, +0xDC, +0xE4, +0xEC and fix to fix2, sets fB4 = 0x808080, f08++, f0B = the St0b_homing_shot_homing_frames
 * entry, then calls Stg_homing_shot_add_near_entry(rec) and St0b_homing_shot_launch_cues[St0b_homing_shot_cue_indices entry](rec).
 * Slot 0 of the homing projectile's state table (by f08) St0b_homing_shot_states. */
void Stg_homing_shot_init(StgRec *rec) {
    SVECTOR direction;
    VECTOR normalized_direction;
    VECTOR transformed_direction;
    /* unused frame slot shared with the sibling functions st06:Stg_homing_shot_init, st10:Stg_homing_shot_init, st17:Stg_homing_shot_init (in other stage overlays): the same 104 B frame, registers saved at sp+88/92/96/100, unused local area sp+36..39 */
    s32 pad[8]; /* unused: the original's frame is 0x20 bytes larger than the locals */
    s32 table_speed;
    s32 speed; /* one variable for both speeds, widened from the halfword: two variables take different registers */

    *(s32 *)((u8 *)rec + 0xBC) = 0; /* PS1-layout */
    rec->fC0 = 0;
    rec->fC4 = 0;
    *(s32 *)((u8 *)rec + 0xC8) = 0; /* PS1-layout */
    rec->f00 |= 6;
    rec->f78 = rec->f03 * 0x2C + PS1_A(St0b_homing_shot_collision_bounds); /* PS1-layout: row of the 0x2C-byte spawn table */
    direction.vx = 0;
    direction.vy = 0;
    direction.vz = -0x1000;
    PS1_RESIDUE(direction.pad); /* the copy to +0xCC takes all 8 bytes */
    ApplyMatrix((MATRIX *)((u8 *)rec + 0x8C), &direction, &transformed_direction); /* PS1-layout */
    VectorNormal(&transformed_direction, &normalized_direction);
    direction.vx = normalized_direction.vx;
    direction.vy = normalized_direction.vy;
    direction.vz = normalized_direction.vz;
    *(SVECTOR *)((u8 *)rec + 0xCC) = direction; /* PS1-layout */
    table_speed = St0b_homing_shot_speeds[rec->f03 * 0x16]; /* PS1-layout: row of the 0x2C-byte spawn table */
    rec->f6E = table_speed;
    speed = (s16)table_speed; /* kept as written: cast `(s16)` removed changes 13 lines (936 -> 932 B) */
    rec->vel_x = (direction.vx * speed) >> 4; /* kept as written: reread `direction.vx` x2 cached in a local changes 21 lines (936 -> 932 B) */
    rec->vel_y = (direction.vy * speed) >> 4; /* kept as written: reread `direction.vy` x2 cached in a local: 26 differing lines */
    rec->vel_z = (direction.vz * speed) >> 4; /* kept as written: reread `direction.vz` x2 cached in a local: 29 differing lines */
    speed = St0b_homing_shot_accelerations[rec->f03 * 0x16]; /* PS1-layout: row of the 0x2C-byte spawn table */
    rec->accel_x = (direction.vx * speed) >> 4;
    rec->accel_y = (direction.vy * speed) >> 4;
    rec->f50 = (direction.vz * speed) >> 4;
    rec->f02 = St0b_homing_shot_kinds[rec->f03 * 0x2C]; /* PS1-layout: row of the 0x2C-byte spawn table */
    Table_lookup_entry_stage((u8 *)rec, PS1_P(u8, rec->f03 * 0x2C + PS1_A(St0b_homing_shot_collision_bounds) - 0xF));
    /* the three halfword copies come before f1C */
    *(u16 *)((u8 *)rec + 0xAC) = rec->pos.x; /* PS1-layout */
    rec->fAE = rec->pos.y;
    rec->fB0 = rec->pos.z; /* kept as written: reread `rec->pos.z` x2 cached in a local changes 26 lines (936 -> 932 B) */
    rec->f1C = (u32)(s32)rec->pos.x << 16;
    rec->f02 = 0;
    rec->f20 = (u32)(s32)rec->pos.y << 16;
    rec->f24 = (u32)(s32)rec->pos.z << 16;
    *(StgPos32 *)((u8 *)rec + 0x34) = *(StgPos32 *)((u8 *)rec + 0x1C); /* PS1-layout */
    /* kept as written: reread `rec->pos` x2 cached in a local changes 61 lines (936 -> 968 B) */
    *(StgPos *)((u8 *)rec + 0x2C) = rec->pos; /* PS1-layout */
    *(StgPos *)((u8 *)rec + 0xD4) = rec->pos; /* PS1-layout */
    *(StgPos *)((u8 *)rec + 0xDC) = *(StgPos *)((u8 *)rec + 0xD4); /* PS1-layout */
    *(StgPos *)((u8 *)rec + 0xE4) = *(StgPos *)((u8 *)rec + 0xDC); /* PS1-layout */
    *(StgPos *)((u8 *)rec + 0xEC) = *(StgPos *)((u8 *)rec + 0xE4); /* PS1-layout */
    rec->fB4 = 0x808080;
    rec->f08++;
    rec->f0B = St0b_homing_shot_homing_frames[rec->f03 * 0x2C]; /* PS1-layout: row of the 0x2C-byte spawn table */
    Stg_homing_shot_add_near_entry(rec);
    PS1_FN(StgFn, St0b_homing_shot_launch_cues[St0b_homing_shot_cue_indices[rec->f03 * 0x2C]])(rec); /* PS1-layout: row of the 0x2C-byte spawn table */
}

void Stg_homing_shot_draw_quads(u8 *);
void Stg_homing_shot_face_velocity(StgRec *);
extern u8 St0b_homing_shot_max_speeds[];
extern u8 St0b_homing_shot_turn_side_components[];
extern u8 St0b_homing_shot_turn_dot_limits[];
extern u8 St0b_homing_shot_damage[];
extern u8 St0b_homing_shot_end_masks[];
extern u32 St0b_homing_shot_flight_cues[];
extern u32 St0b_homing_effect_spawners[];

/* The same body as st19 Stg_homing_shot_step (a homing projectile's per-frame step; see there).
 * Slot 1 of the homing projectile's state table (by f08) St0b_homing_shot_states, after Stg_homing_shot_init. */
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

    hit = Contact_probe_and_damage((u8 *)proj, St0b_homing_shot_damage[proj->f03 * 0x2C]);
    if (hit != 0) {
        if (hit != 0x7FFF) {
            goto done;
        }
        if (proj->fC4 & *(u32 *)(St0b_homing_shot_end_masks + proj->f03 * 0x2C)) {
            PS1_FN(StgFn, St0b_homing_effect_spawners[St0b_homing_shot_cue_indices[proj->f03 * 0x2C]])(proj);
            Pool_defer_class60_free((u8 *)proj);
        }
    }
    ((StgMove *)proj)->fix2 = ((StgMove *)proj)->fix;
    ((StgMove *)proj)->pos2 = ((StgMove *)proj)->pos;
    ((St0bPosTrailRec *)proj)->hist[3] = ((St0bPosTrailRec *)proj)->hist[2];
    ((St0bPosTrailRec *)proj)->hist[2] = ((St0bPosTrailRec *)proj)->hist[1];
    ((St0bPosTrailRec *)proj)->hist[1] = ((St0bPosTrailRec *)proj)->hist[0];
    ((St0bPosTrailRec *)proj)->hist[0] = proj->pos;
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
        turn_a = *(s32 *)(St0b_homing_shot_turn_side_components + proj->f03 * 0x2C);
        turn_b = *(s32 *)(St0b_homing_shot_turn_dot_limits + proj->f03 * 0x2C);
        Math_steer_direction(&heading, &dir, (SVECTOR *)((u8 *)proj + 0xCC), turn_a, turn_b); /* PS1-layout */
        *(SVECTOR *)((u8 *)proj + 0xCC) = heading; /* PS1-layout */
        speed = proj->f6E; /* f6E read again below: one cached local gives 18 differing lines, 1144 -> 1140 B (formlint) */
        proj->vel_x = (heading.vx * speed) >> 4;
        proj->vel_y = (heading.vy * speed) >> 4;
        proj->vel_z = (heading.vz * speed) >> 4;
        speed = proj->f6E + St0b_homing_shot_accelerations[proj->f03 * 0x16];
        speed_max = *(u16 *)(St0b_homing_shot_max_speeds + proj->f03 * 0x2C);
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
        PS1_FN(StgFn, St0b_homing_effect_spawners[St0b_homing_shot_cue_indices[proj->f03 * 0x2C]])(proj);
        Pool_defer_class60_free((u8 *)proj);
        return;
    }
    Stg_homing_shot_add_near_entry(proj);
    Stg_homing_shot_draw_quads((u8 *)proj);
    PS1_FN(StgFn, St0b_homing_shot_flight_cues[St0b_homing_shot_cue_indices[proj->f03 * 0x2C]])(proj);
}

/* Slot 2 of the homing shot table St0b_homing_shot_states returns without updating the record. */
void Stg_idle_homing_shot_2(StgRec *unused) {}

/* Calls Sound_queue_command_at(0x144, &pos). */
void Stg_play_sound_144_at_pos(StgRec *rec) {
    Sound_queue_command_at(0x144, &rec->pos);
}

/* Sets f0C = 0xA, calls Sound_queue_command_at(0x141, &pos). */
void Stg_homing_shot_launch_sound_141(StgRec *rec) {
    rec->f0C = 0xA;
    Sound_queue_command_at(0x141, &rec->pos);
}

/* Slot 0 of the homing shot sound table St0b_homing_shot_flight_cues returns without updating the record. */
void Stg_idle_homing_shot_sound_0(StgRec *unused) {}

/* When f0C is nonzero: Sound_queue_command_at(0x142, &pos) if it is 1, then f0C--. */
void Stg_homing_shot_delayed_sound_142(StgRec *rec) {
    s32 delay = rec->f0C;

    if (delay != 0) {
        if (delay == 1) {
            Sound_queue_command_at(0x142, &rec->pos);
        }
        rec->f0C--;
    }
}

/* Calls Stg_fx_spawn_kind5_at_pos(rec). */
void St0b_spawn_kind5_effect_at_pos_F1B4(StgRec *rec) {
    Stg_fx_spawn_kind5_at_pos(rec);
}

/* Calls Stg_fx_spawn_kind5_at_pos(rec). */
void St0b_spawn_kind5_effect_at_pos_F1D4(StgRec *rec) {
    Stg_fx_spawn_kind5_at_pos(rec);
}

extern u8 St0b_homing_shot_near_radii[];
extern u8 St0b_homing_shot_near_entry_bits[];

/* Nearobj_append_single(rec + 0x14, St0b_homing_shot_near_radii[f03 * 0x2C], 0, 0x8000, f01, rec + 0xC4, St0b_homing_shot_near_entry_bits[f03 *
 * 0x2C] | 0x040A0000, 0, 0x80); then fC4 = 0. */
void Stg_homing_shot_add_near_entry(StgRec *rec) {
    Nearobj_append_single((u8 *)rec + 0x14 /* PS1-layout */, St0b_homing_shot_near_radii[rec->f03 * 0x2C], 0, 0x8000, rec->f01, (u8 *)rec + 0xC4 /* PS1-layout */,
                  St0b_homing_shot_near_entry_bits[rec->f03 * 0x2C] | 0x040A0000, 0, 0x80);
    rec->fC4 = 0;
}

/* Builds SVECTOR (vx = ratan2(f46, SquareRoot0(f44 * f44 + f48 * f48)), vy = ratan2(f44, f48) +
 * 0x800, vz = 0), with f44, f46, f48 as s16; RotMatrixYXZ into the matrix at +0x8C, then
 * ScaleMatrix by (0x200, 0x200, 0x200). */
void Stg_homing_shot_face_velocity(StgRec *rec) {
    SVECTOR rot;
    VECTOR scale;
    MATRIX *mat;
    s32 dz;
    s32 dx;

    dx = rec->vel_x;
    dz = rec->vel_z;
    rot.vx = ratan2(rec->vel_y, SquareRoot0((dx * dx) + (dz * dz)));
    mat = (MATRIX *)((u8 *)rec + 0x8C); /* PS1-layout */
    rot.vy = ratan2(dx, dz) + 0x800;
    rot.vz = 0;
    scale.vz = 0x200;
    scale.vy = 0x200;
    scale.vx = 0x200;
    RotMatrixYXZ(&rot, mat);
    ScaleMatrix(mat, &scale);
}

/* fx = Pool_take_small_effect(); when non-NULL: kind = 5, f2 = 0x80, f3 = 0x42, f38 = the record's pos x,
 * y, z. */
void Stg_fx_spawn_kind5_at_pos(void *rec) {
    StgFx *fx;

    fx = (StgFx *)Pool_take_small_effect();
    if (fx != NULL) {
        fx->flag = 5;
        fx->kind = 0x80;
        fx->f3 = 0x42;
        fx->pos.x = ((StgMove *)rec)->pos.x;
        fx->pos.y = ((StgMove *)rec)->pos.y;
        fx->pos.z = ((StgMove *)rec)->pos.z;
    }
}

typedef struct { u8 u, v; } St0bTexUV;
PS1_LAYOUT(St0bTexUV, 2);
extern St0bTexUV St0b_homing_shot_quad_uvs[];
typedef struct { u8 pad[0xD4]; struct { u32 xy0, xy1; } quad[4]; } St0bQuadRec; /* PS1-layout, partial */
PS1_LAYOUT(St0bQuadRec, 0xF4);

/* Fills four textured-quad packets: the screen words come from the record's four quads at 0xD4,
 * the texture corners from the overlay's u/v table (a 0x1F-texel square per quad). Same as st19 Stg_homing_shot_draw_quads. */
void Stg_homing_shot_draw_quads(u8 *rec) {
    u32 *packet;
    St0bQuadRec *obj = (St0bQuadRec *)rec;
    s32 count;
    u32 u;
    u32 v;

    for (count = 0; count < 4; count++) {
        u = St0b_homing_shot_quad_uvs[count].u;
        v = St0b_homing_shot_quad_uvs[count].v;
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

extern u32 St0b_sprite_drop_states[];
/* Copies pos, fix, rot to pos2, fix2, rot2, then calls St0b_sprite_drop_states[f08](rec).
 * The same function as st0c's Stg_sprite_drop_run (identical asm: tools/families.py): copies pos, fix and rot to pos2, fix2 and rot2, then runs state f08 of its table. */
void Stg_sprite_drop_run(ObjHdr *h) {
    ((StgMove *)h)->pos2 = ((StgMove *)h)->pos;
    ((StgMove *)h)->fix2 = ((StgMove *)h)->fix;
    ((StgMove *)h)->rot2 = ((StgMove *)h)->rot;
    PS1_FN(StgFn, St0b_sprite_drop_states[((StgRec *)h)->f08])(((StgRec *)h));
}

s32 Contact_probe_actor(u8 *rec);
/* The billboard-sprite kinds of this file (the sprite drop, the homing orb, the throwable, the homing trail) keep one sprite at
 * 0x88: the GPU tag word f88 and colour word f8C of the generic record, then the sprite's position halfwords, its texture
 * frame bytes (u, v), its size and the halfword f9A (m7-subrec2). Form 2 of docs/record-kinds.md: the handlers keep StgRec *rec
 * and cast at each access. Readers: sprite_x..z Stg_sprite_drop_init, Stg_homing_orb_init, Stg_throwable_run, _launch, _break
 * and _draw_still, St0b_step_homing_trail (pos x, y, z copied in), Stg_homing_orb_fly (pos.y copied in; m7-subrec18; Stg_homing_orb_grow keeps its signed StgPos stores raw, m7-subrec18fix1); sprite_u/v and sprite_size Stg_sprite_drop_init and _step,
 * Stg_homing_orb_init, Stg_throwable_launch, _break and _draw_still; f9A Stg_sprite_drop_init (cleared) and Stg_sprite_drop_step
 * ((it + 8) & 0x3F). */
typedef struct St0bSpriteRec {
    STG_REC_HEAD_PREFIX
    u8 f0F;           /* 0x0F */
    STG_REC_010_A
    STG_REC_048_GENERIC
    s16 accel_x;      /* 0x4C */
    STG_REC_04E_TO_090
    u16 sprite_x;     /* 0x90 */
    u16 sprite_y;     /* 0x92 */
    u16 sprite_z;     /* 0x94 */
    u8 sprite_u;      /* 0x96, the texture frame column */
    u8 sprite_v;      /* 0x97, the texture frame row */
    u16 sprite_size;  /* 0x98 */
    u16 f9A;          /* 0x9A */
} St0bSpriteRec;
PS1_LAYOUT(St0bSpriteRec, 0x9C);
STATIC_ASSERT(STG_OFF(St0bSpriteRec, f8C) == 0x8C, st0b_sprite_rec_f8c);
STATIC_ASSERT(STG_OFF(St0bSpriteRec, sprite_x) == 0x90, st0b_sprite_rec_x);
STATIC_ASSERT(STG_OFF(St0bSpriteRec, f9A) == 0x9A, st0b_sprite_rec_f9a);

/* Two tables of 2-byte rows (PS1-layout: St0b_sprite_drop_flag8_clear_frame_bytes_97 and St0b_sprite_drop_flag8_set_frame_bytes_97 are the second column of St0b_sprite_drop_flag8_clear_frame_bytes_96 and St0b_sprite_drop_flag8_set_frame_bytes_96) */
extern u8 St0b_sprite_drop_flag8_clear_frame_bytes_96[11];
extern u8 St0b_sprite_drop_flag8_clear_frame_bytes_97[11];
extern u8 St0b_sprite_drop_flag8_set_frame_bytes_96[11];
extern u8 St0b_sprite_drop_flag8_set_frame_bytes_97[11];

/* The stores of f88/f8C, f0E and f0B sit in each arm of their branches (as the original: shared stores or a local for the value change the code). */
/* f0F is read again at each test, as the original does: caching it in a local changes 27 lines and shrinks the function from 452 to 432 bytes.
 * Slot 0 of the sprite drop's state table (by f08) St0b_sprite_drop_states. */
void Stg_sprite_drop_init(StgRec *rec) {
    s32 next;

    rec->f00 |= 0x22;
    ((St0bSpriteRec *)rec)->f9A = 0;
    /* NEEDED (formlint plain variants): f0F is read at each test, as the original: caching it changes 27 lines, 452 -> 432 B. */
    if (!(rec->f0F & 1)) {
        ((St0bSpriteRec *)rec)->sprite_u = 0x40;
        ((St0bSpriteRec *)rec)->sprite_v = 0x80;
        if (!(rec->f0F & 0x10)) {
            rec->f8C = 0x2C808080;
        } else {
            rec->f8C = 0x2C6060C0;
        }
        rec->f88 = 0x3D08000E;
    } else {
        if (!(rec->f0F & 8)) {
            ((St0bSpriteRec *)rec)->sprite_u = St0b_sprite_drop_flag8_clear_frame_bytes_96[0];
            ((St0bSpriteRec *)rec)->sprite_v = St0b_sprite_drop_flag8_clear_frame_bytes_97[0];
        } else {
            ((St0bSpriteRec *)rec)->sprite_u = St0b_sprite_drop_flag8_set_frame_bytes_96[0];
            ((St0bSpriteRec *)rec)->sprite_v = St0b_sprite_drop_flag8_set_frame_bytes_97[0];
        }
        rec->f8C = 0x2C808080;
        rec->f88 = 0x3D48000E;
    }
    ((St0bSpriteRec *)rec)->sprite_x = ((StgMove *)rec)->pos.x;
    ((St0bSpriteRec *)rec)->sprite_y = ((StgMove *)rec)->pos.y;
    ((St0bSpriteRec *)rec)->sprite_z = ((StgMove *)rec)->pos.z;
    if (!(rec->f0F & 2)) {
        ((St0bSpriteRec *)rec)->sprite_size = 0x20;
        if (!(rec->f0F & 0x10)) {
            rec->f0E = 4;
        } else {
            rec->f0E = 0x20;
        }
    } else {
        ((St0bSpriteRec *)rec)->sprite_size = 0x10;
        rec->f0E = 8;
    }
    if (!(rec->f0F & 0x20)) {
        rec->f0B = 0xF0;
    } else {
        rec->f0B = 0x4B;
    }
    rec->f10 = 0;
    rec->f78 = 0;
    STG_SET_HALF_PAIR(rec->fBC, rec->fBE, 0, 0); /* fBC and fBE as one word */
    Nearobj_append_single((u8 *)rec + 0x14 /* PS1-layout */, ((St0bSpriteRec *)rec)->sprite_size /* PS1-layout */, 0, 0xA000, rec->f01, (u8 *)rec + 0xBC /* PS1-layout */,
                  *(s8 *)&rec->f0E | 0x08000000, 0, 0x80);
    /* the call result is reused as the new state (a separate local puts the 2 in another register: 3 lines differ) */
    next = Contact_probe_actor((u8 *)rec);
    if (next != 0) {
        next = 2;
    } else {
        next = rec->f08 + 1;
    }
    rec->f08 = next;
}

void Shadow_queue_at_ground(void *, s32, s32, s32);
void Stage_idx_damage_hit_mask(s32 a, s32 b);
/* Timer step: f0B is decremented (as a u8). With f0F mask 0x01 clear, the halfword at +0x9A =
 * (it + 8) & 0x3F. Otherwise idx = (0xF0 - f0B) % 6; bytes +0x96 and +0x97 = entries idx * 2 of
 * St0b_sprite_drop_flag8_clear_frame_bytes_96 and St0b_sprite_drop_flag8_clear_frame_bytes_97 (St0b_sprite_drop_flag8_set_frame_bytes_96 and St0b_sprite_drop_flag8_set_frame_bytes_97 when f0F mask 0x08 is set); f8C =
 * 0x2C808080; Shadow_queue_at_ground(&pos, 0x30, 0x200, 0). When f0B is nonzero and pos.y < 0: f44, f46,
 * f48 += f4C, f4E, f50; f1C, f20, f24 += the sign-extended f44, f46, f48 << 8;
 * Math_round_fixed_to_s16(fix, pos); halfwords at +0x90, +0x92, +0x94 = pos x, y, z. Otherwise f00 = 0 and
 * Pool_defer_class60_free(rec). Then when the word at +0xBC has mask 0x02000000: that word = 0, f08++,
 * return. Else Nearobj_append_single(rec + 0x14, halfword +0x98, 0, 0xA000, f01, rec + 0xBC, (s8)f0E |
 * 0x08000000, 0, 0x80); word +0xBC = 0; v = Contact_probe_actor(rec); f08++ when v is nonzero; when
 * f0F mask 0x04 is clear, Stage_idx_damage_hit_mask(v, 0x28).
 * Slot 1 of the sprite drop's state table (by f08) St0b_sprite_drop_states. */
void Stg_sprite_drop_step(StgRec *rec) {
    s32 hit;
    s32 idx;
    u32 flags;
    /* Widening `timer`: u8 -> u32: formlint 19 differing lines, size 616 -> 608 B. */
    /* Widening `timer`: u8 -> s32: formlint 18 differing lines, size 616 -> 612 B. */
    u8 timer;

    flags = rec->f0F;
    timer = rec->f0B - 1;
    rec->f0B = timer;
    if (!(flags & 1)) {
        ((St0bSpriteRec *)rec)->f9A = (((St0bSpriteRec *)rec)->f9A + 8) & 0x3F;
    } else {
        idx = (0xF0 - timer) % 6;
        if (!(flags & 8)) {
            ((St0bSpriteRec *)rec)->sprite_u = St0b_sprite_drop_flag8_clear_frame_bytes_96[idx * 2];
            ((St0bSpriteRec *)rec)->sprite_v = St0b_sprite_drop_flag8_clear_frame_bytes_97[idx * 2];
        } else {
            ((St0bSpriteRec *)rec)->sprite_u = St0b_sprite_drop_flag8_set_frame_bytes_96[idx * 2];
            ((St0bSpriteRec *)rec)->sprite_v = St0b_sprite_drop_flag8_set_frame_bytes_97[idx * 2];
        }
        rec->f8C = 0x2C808080;
        Shadow_queue_at_ground(&((StgMove *)rec)->pos, 0x30, 0x200, 0);
    }
    if (rec->f0B != 0 && rec->pos.y < 0) {
        rec->vel_x += rec->accel_x;
        rec->vel_y += rec->accel_y;
        rec->vel_z += rec->f50;
        rec->f1C += (u32)(s32)rec->vel_x << 8;
        rec->f20 += (u32)(s32)rec->vel_y << 8;
        rec->f24 += (u32)(s32)rec->vel_z << 8;
        Math_round_fixed_to_s16(((StgMotionArr *)rec)->fix.values, ((StgMotionArr *)rec)->pos.values);
        *(u16 *)&rec->f90 = rec->pos.x;
        ((St0bSpriteRec *)rec)->sprite_y = rec->pos.y;
        *(u16 *)&rec->f94 = rec->pos.z;
    } else {
        rec->f00 = 0;
        Pool_defer_class60_free((u8 *)rec);
    }
    if (((StgRecWords *)rec)->wBC & 0x02000000) { /* PS1-layout */
        STG_SET_HALF_PAIR(rec->fBC, rec->fBE, 0, 0);
        rec->f08 += 1;
        return;
    }
    Nearobj_append_single((u8 *)rec + 0x14 /* PS1-layout */, ((St0bSpriteRec *)rec)->sprite_size /* PS1-layout */, 0, 0xA000, rec->f01,
                  (u8 *)rec + 0xBC /* PS1-layout */, (s8)rec->f0E | 0x08000000, 0, 0x80);
    STG_SET_HALF_PAIR(rec->fBC, rec->fBE, 0, 0);
    hit = Contact_probe_actor((u8 *)rec);
    if (hit != 0) {
        rec->f08 += 1;
    }
    if (!(rec->f0F & 4)) {
        Stage_idx_damage_hit_mask(hit, 0x28);
    }
}

void Stg_sprite_drop_set_end_fx_kind7(StgRec *rec, StgFx *effect);
void Stg_sprite_drop_set_end_fx_kind3(StgRec *rec, StgFx *effect);
/* fx = Pool_take_small_effect(). When non-NULL: Stg_sprite_drop_set_end_fx_kind7(rec, fx) if f0F mask 0x01 is set, else
 * Stg_sprite_drop_set_end_fx_kind3(rec, fx). f00 = 0 in every case, then Pool_defer_class60_free(rec).
 * Slot 2 of the sprite drop's state table (by f08) St0b_sprite_drop_states. */
void Stg_sprite_drop_end(StgRec *rec) {
    StgFx *fx;

    fx = (StgFx *)Pool_take_small_effect();
    if (fx != NULL) {
        /* f00 = 0 is stored in each arm (a shared store after the if compiles differently) */
        if (rec->f0F & 1) {
            Stg_sprite_drop_set_end_fx_kind7(rec, fx);
            rec->f00 = 0;
        } else {
            Stg_sprite_drop_set_end_fx_kind3(rec, fx);
            rec->f00 = 0;
        }
    } else {
        rec->f00 = 0;
    }
    Pool_defer_class60_free((u8 *)rec);
}

/* Fills the effect: kind = 7, f2 = 0x80, f3 = 0x42, f38 = the record's pos. */
void Stg_sprite_drop_set_end_fx_kind7(StgRec *rec, StgFx *effect) {
    effect->flag = 7;
    effect->kind = 0x80;
    effect->f3 = 0x42;
    effect->pos = rec->pos;
}

/* Fills the effect: kind = 3, f2 = 0x83, f3 = 0, f1C = the record's pos.x, f1E = -1, f20 =
 * pos.z. */
void Stg_sprite_drop_set_end_fx_kind3(StgRec *rec, StgFx *effect) {
    effect->flag = 3;
    effect->kind = 0x83;
    effect->f3 = 0;
    effect->f1C = rec->pos.x;
    effect->f1E = -1;
    effect->f20 = rec->pos.z;
}

extern u32 St0b_homing_orb_handlers[];

/* Runs the state handler of a stage record: calls the function that the table St0b_homing_orb_handlers holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void St0b_dispatch_homing_orb(ObjHdr *hdr) {
    PS1_FN(StgFn, St0b_homing_orb_handlers[((StgRec *)hdr)->f08])(((StgRec *)hdr));
}

/* Init: f08 = 1, f0B = 0x18, bytes +0x96 = 0x60, +0x97 = 0x20, halfword +0x98 = 8, f00 |= 2, f88
 * = 0x3D48002E, f8C = 0x2E40E040; f09, state, f0C, f0E, f0F, fCC, f9C = 0. pos and the halfwords
 * at +0x90, +0x92, +0x94 = the halfwords at +0x1E, +0x22, +0x26; fix2 = fix, pos2 = pos;
 * Sound_queue_command_at(0xF0, &pos).
 * Slot 0 of the homing orb's four-entry f08 table St0b_homing_orb_handlers (slots 1-3 grow, fly, fade). */
void Stg_homing_orb_init(StgRec *rec) {
    s32 x;
    s32 y;
    s32 z;

    rec->f08 = 1;
    rec->f0B = 0x18;
    ((St0bSpriteRec *)rec)->sprite_u = 0x60;
    ((St0bSpriteRec *)rec)->sprite_v = 0x20;
    ((St0bSpriteRec *)rec)->sprite_size = 8;
    rec->f00 |= 2;
    rec->f88 = 0x3D48002E;
    rec->f8C = 0x2E40E040;
    x = ((StgRecPosHalves *)rec)->f1C_hi; /* PS1-layout */
    y = ((StgRecPosHalves *)rec)->f20_hi; /* PS1-layout */
    z = ((StgRecPosHalves *)rec)->f24_hi; /* PS1-layout */
    rec->f09 = 0;
    rec->state = 0;
    rec->f0C = 0;
    rec->f0E = 0;
    rec->f0F = 0;
    rec->fCC = 0;
    rec->pos.x = x;
    ((St0bSpriteRec *)rec)->sprite_x = x;
    rec->pos.y = y;
    ((St0bSpriteRec *)rec)->sprite_y = y;
    rec->pos.z = z;
    ((St0bSpriteRec *)rec)->sprite_z = z;
    ((StgMove *)rec)->fix2 = ((StgMove *)rec)->fix;
    ((StgMove *)rec)->pos2 = ((StgMove *)rec)->pos;
    rec->f9C = 0;
    Sound_queue_command_at(0xF0, &rec->pos);
}

StgPos *Stg_unit_dir_to_player(StgPos *, StgRec *);
void Stg_ring_rows_emit_expand(StgRec *, u16, u8);

/* fCC++; the halfwords at +0x90, +0x92, +0x94 = pos x, y, z. When f0B is 0: f0C = 1, f08++,
 * Stg_unit_dir_to_player(&out, rec) with out copied to +0xA4, Sound_queue_command_at(0xF1, &pos), return.
 * Otherwise Stg_ring_rows_emit_expand(rec, pos.z, f0B).
 * Slot 1 of the homing orb's f08 table St0b_homing_orb_handlers: expands its rings while f0B counts, then aims (func_8011092C) and moves to the flight slot. */
void Stg_homing_orb_grow(StgRec *rec) {
    StgPos out;
    /* NEEDED (formlint plain variants): local pz: u16 -> u32: 7 differing lines, size 172 -> 176
     * B. local pz: u16 -> s32: 7 differing lines, size 172 -> 176 B.
     */
    u16 pz;

    rec->fCC = rec->fCC + 1;
    ((StgPos *)((u8 *)rec + 0x90))->x = rec->pos.x; /* PS1-layout */
    ((StgPos *)((u8 *)rec + 0x90))->y = rec->pos.y; /* PS1-layout */
    pz = rec->pos.z;
    ((StgPos *)((u8 *)rec + 0x90))->z = pz; /* PS1-layout */
    if (rec->f0B == 0) {
        rec->f0C = 1;
        rec->f08 = rec->f08 + 1;
        Stg_unit_dir_to_player(&out, rec);
        *(StgPos *)((u8 *)rec + 0xA4) = out; /* PS1-layout */
        Sound_queue_command_at(0xF1, &rec->pos);
        return;
    }
    Stg_ring_rows_emit_expand(rec, pz, rec->f0B);
}


extern u32 St0b_homing_orb_near_entry_bits[];
extern u32 St0b_homing_orb_damage[];
void Stg_row_prims_emit(u8 *obj);

/* Per-frame step of a homing projectile (table words St0b_homing_orb_near_entry_bits and St0b_homing_orb_damage indexed by f0D): a hit (Contact_probe_actor) or a flag in
 * f9C ends the flight (the 0x18-frame burst and the next state); while f0C >= 0 it only shifts in the position history (six 8-byte entries from 0xD4) and returns;
 * after that the life counter f0B runs down and the shot steers toward the point Stg_unit_dir_to_player gives (Math_steer_direction turns the heading at +0xA4), moving
 * by 25/4 of the heading. The shot is drawn (Nearobj_append_single) while f00 bit 0 is set.
 * Slot 2 of the homing orb's f08 table St0b_homing_orb_handlers: steers toward its target with a six-slot trail until it hits (damage) or runs out. */
void Stg_homing_orb_fly(StgRec *obj) {
    SVECTOR heading;
    StgPos target;
    s32 hit;
    u8 life; /* a byte: the original truncates the counter before the zero test (an s32 gives 1084 B) */

    hit = Contact_probe_actor((u8 *)obj);
    if (hit != 0) {
        Stage_idx_damage_hit_mask(hit, St0b_homing_orb_damage[obj->f0D]);
    }
    if (hit != 0 || (obj->f9C & 0x02000000)) {
        obj->f0B = 0x18;
        obj->fCC = 0;
        obj->f08 += 1;
        Sound_queue_command_at(0xF2, &obj->pos);
        return;
    }
    ((StgMove *)obj)->fix2 = ((StgMove *)obj)->fix;
    ((StgMove *)obj)->pos2 = ((StgMove *)obj)->pos;
    if (obj->f0C >= 0) {
        *(u16 *)&obj->f90 = obj->pos.x;
        ((St0bSpriteRec *)obj)->sprite_y = obj->pos.y;
        *(u16 *)&obj->f94 = obj->pos.z;
        ((St0bPosTrailRec *)obj)->hist[0] = obj->pos;
        ((St0bPosTrailRec *)obj)->hist[1] = ((St0bPosTrailRec *)obj)->hist[0];
        ((St0bPosTrailRec *)obj)->hist[2] = ((St0bPosTrailRec *)obj)->hist[1];
        ((St0bPosTrailRec *)obj)->hist[3] = ((St0bPosTrailRec *)obj)->hist[2];
        ((St0bPosTrailRec *)obj)->hist[4] = ((St0bPosTrailRec *)obj)->hist[3];
        ((St0bPosTrailRec *)obj)->hist[5] = ((St0bPosTrailRec *)obj)->hist[4];
        return;
    } else {
        life = obj->f0B - 1;
        obj->f0B = life;
        if (life == 0) {
            Pool_defer_class60_free((u8 *)obj);
        } else {
            Stg_unit_dir_to_player(&target, obj);
            Math_steer_direction(&heading, (SVECTOR *)&target, (SVECTOR *)((u8 *)obj + 0xA4), 0x32, 0x0FFFB10B); /* PS1-layout */
            *(SVECTOR *)((u8 *)obj + 0xA4) = heading; /* PS1-layout */
            /* the three velocity stores come before the three position updates (interleaved: 25 differing lines) */
            obj->vel_x = heading.vx * 0x19 >> 2;
            obj->vel_y = heading.vy * 0x19 >> 2;
            obj->vel_z = heading.vz * 0x19 >> 2;
            obj->f1C += (u32)(s32)obj->vel_x << 8;
            obj->f20 += (u32)(s32)obj->vel_y << 8;
            obj->f24 += (u32)(s32)obj->vel_z << 8;
            Math_round_fixed_to_s16(((StgMotionArr *)obj)->fix.values, ((StgMotionArr *)obj)->pos.values);
            Stg_row_prims_emit((u8 *)obj);
            ((St0bPosTrailRec *)obj)->hist[5] = ((St0bPosTrailRec *)obj)->hist[4];
            ((St0bPosTrailRec *)obj)->hist[4] = ((St0bPosTrailRec *)obj)->hist[3];
            ((St0bPosTrailRec *)obj)->hist[3] = ((St0bPosTrailRec *)obj)->hist[2];
            ((St0bPosTrailRec *)obj)->hist[2] = ((St0bPosTrailRec *)obj)->hist[1];
            ((St0bPosTrailRec *)obj)->hist[1] = ((St0bPosTrailRec *)obj)->hist[0];
            ((St0bPosTrailRec *)obj)->hist[0] = obj->pos;
            *(u16 *)&obj->f90 = obj->pos.x;
            ((St0bSpriteRec *)obj)->sprite_y = obj->pos.y;
            *(u16 *)&obj->f94 = obj->pos.z;
        }
    }
    if (obj->f00 & 1) {
        Nearobj_append_single((u8 *)obj + 0x14 /* PS1-layout */, 0xC0, 0, 0xA000, obj->f01, (u8 *)obj + 0x9C /* PS1-layout */, St0b_homing_orb_near_entry_bits[obj->f0D] | 0x49000000, 0, 0x80);
    }
    obj->f9C = 0;
}

void Stg_ring_rows_emit_fade(u8 *);
/* A fade-out step of an actor's colour word (the 0x2E polygon code over three bytes): while the counter fCC is below 4 the colour fades by 0x10
 * (red and blue) and 0x38 (green) per step; then the colour is reset and bit 1 of the flags cleared. The byte at 0x0B then picks Pool_defer_class60_free
 * (0) or the next handler.
 * The same function as st0a's Stg_homing_orb_fade (identical asm: tools/families.py).
 * Slot 3 of the homing orb's f08 table St0b_homing_orb_handlers: fades its colour word over four steps, then frees the record or steps on by f0B. */
void Stg_homing_orb_fade(StgRec *rec) {
    u8 c; /* NEEDED: a byte (as a word 176 B against 180, 4 lines differ) */
    s32 g;

    if ((u32)rec->fCC < 4) {
        c = 0x40 - rec->fCC * 0x10;
        g = 0xE0 - rec->fCC * 0x38;
        rec->f8C = 0x2E000000 | ((u32)c << 16) | ((g & 0xFF) << 8) | c;
    } else {
        rec->f8C = 0x2E000000;
        rec->f00 &= 0xFD;
    }
    rec->fCC = rec->fCC + 1;
    if (rec->f0B == 0) {
        Pool_defer_class60_free((u8 *)rec);
    } else {
        Stg_ring_rows_emit_fade((u8 *)rec);
    }
}

/* *out = the VectorNormalS direction from the record's pos to the player's pos (returns out).
 * The difference is first shifted right by 2 in all three components when any one of them is
 * outside -0x687E..0x687E (unsigned test (d + 0x687E) > 0xD0FC). */
StgPos *Stg_unit_dir_to_player(StgPos *out, StgRec *rec) {
    SVECTOR dir;
    VECTOR d;
    PL_WORK *pl = (PL_WORK *)Player_work;

    d.vx = pl->pos.x - rec->pos.x;
    d.vy = pl->pos.y - rec->pos.y;
    d.vz = pl->pos.z - rec->pos.z;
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

extern s16 St0b_ring_emission_rows[][4];

/* Draws the expanding ring: for each of the 24 rows of St0b_ring_emission_rows (start count, radius, angle, height) whose window
 * start < fCC < start + 16 holds, one sprite packet (Effect_take_sprite_primitive) at pos plus the row's shrinking radius turned by
 * its angle (rsin/rcos), brightening for 8 counts; when fCC reaches start + 16 the row ends: f0B counts down and the ring kind's
 * halfword f98 grows by 8. Called by the ring's state step while f0B is non-zero; the z and count arguments are unused. */
void Stg_ring_rows_emit_expand(StgRec *r, u16 unused_z, u8 unused_count) {
    u8 i; /* u8: the asm masks the counter with `andi 0xFF` at each row index and at the `sltiu 0x18` loop test */

    (void)unused_z;
    (void)unused_count;
    for (i = 0; i < 24; i++) {
        s16 phase = r->fCC; /* s16: the asm keeps phase as a halfword (`sh`/`lhu` at sp+0x18, `sll`/`sra` 16); s32: 79 differing lines, 648 B */

        if (St0b_ring_emission_rows[i][0] < phase && phase < St0b_ring_emission_rows[i][0] + 16) {
            u32 *packet;
            s32 red, green, blue;
            s16 height; /* s16 each (s32: height 46 differing lines, radial 72 (664 B), angle 57): radial's `sll`/`sra` 16 before the mult */
            s16 radial;
            s16 angle;
            SVECTOR point;

            PC_HOOK(key_part, i);
            packet = Effect_take_sprite_primitive();
            phase = r->fCC - St0b_ring_emission_rows[i][0];
            angle = (St0b_ring_emission_rows[i][2] + phase * 24) & 0xFFF;
            height = St0b_ring_emission_rows[i][3] - phase * (St0b_ring_emission_rows[i][3] / 16);
            radial = St0b_ring_emission_rows[i][1] - phase * (St0b_ring_emission_rows[i][1] / 16);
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
        if (phase == St0b_ring_emission_rows[i][0] + 16) {
            r->f0B--;
            ((StgRingRec *)r)->f98 += 8;
        }
    }
}


/* Draws the fading ring: for each of the 24 rows of St0b_ring_emission_rows (start count, radius, angle, height) with fCC < start + 16, one
 * sprite packet (Effect_take_sprite_primitive) at pos plus the row's radius turned by its angle (rsin/rcos): growing at full colour
 * before the start, then dimming and growing at half speed; f0B counts down as each row ends (fCC == start + 16). Called by the ring's
 * state step (obj is the ring's StgRec). */
void Stg_ring_rows_emit_fade(u8 *obj) {
    StgRec *r = (StgRec *)obj;
    u8 i; /* u8: the asm masks the counter with `andi 0xFF` at each row index and at the `sltiu 0x18` loop test (s32: 85 differing lines, 748 B) */

    for (i = 0; i < 24; i++) {
        if ((u32)r->fCC < (u32)(St0b_ring_emission_rows[i][0] + 16)) {
            u32 *packet;
            s32 red, green, blue;
            s16 height; /* s16: 45 differing lines as s32 (768 B) */
            s16 radial; /* s16: the asm's `sll`/`sra` 16 before the mult (s32: 49 differing lines, 760 B) */
            s16 angle; /* s16: the asm narrows it with `sll`/`sra` 16 at the join (s32: 34 differing lines, 756 B) */
            SVECTOR point;

            PC_HOOK(key_part, i);
            packet = Effect_take_sprite_primitive();
            if ((u32)r->fCC < (u32)St0b_ring_emission_rows[i][0]) {
                red = 0x60;
                green = 0xE0;
                blue = 0x60;
                angle = St0b_ring_emission_rows[i][2];
                height = (St0b_ring_emission_rows[i][3] / 16) * r->fCC;
                radial = (St0b_ring_emission_rows[i][1] / 16) * r->fCC;
            } else {
                s16 phase = r->fCC - St0b_ring_emission_rows[i][0]; /* s16: the asm sign-extends it (`sll`/`sra` 16) for the colours (s32: 30 differing lines, 760 B) */

                red = 0x60 - phase * 6;
                green = -0x20 - phase * 14;
                blue = red;
                angle = St0b_ring_emission_rows[i][2];
                height = St0b_ring_emission_rows[i][0] * (St0b_ring_emission_rows[i][3] / 16);
                radial = St0b_ring_emission_rows[i][0] * (St0b_ring_emission_rows[i][1] / 16);
                height += phase * (St0b_ring_emission_rows[i][3] / 32);
                radial += phase * (St0b_ring_emission_rows[i][1] / 32);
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
        if (r->fCC == St0b_ring_emission_rows[i][0] + 16) {
            r->f0B--;
        }
    }
}


void Shadow_queue_actor(u8 *actor, s32 flags8, s32 div64, s32 top2);
void Hit_queue_target(u8 *);
extern u32 St0b_throwable_handlers[];

/* Calls St0b_throwable_handlers[f08](rec). When f03 mask 0x01 is clear, f0F++; when (s8)f0F == 6, f0F = 0.
 * With f03 mask 0x01 clear: Nearobj_append_single(the halfwords at +0x90, +0x92, +0x94, 0x20, 0, 0x4000
 * if state != 0 else 0x8000, f01, rec + 0x9C, 0x08000000, 0, 0x80), then Hit_queue_target(rec).
 * Always ends with Shadow_queue_actor(rec, 0x3C, 0x200, 0).
 * The throwable object's per-frame wrapper: runs its five-entry handler row St0b_throwable_handlers (slot 0 Stg_throwable_launch). */
void Stg_throwable_run(ObjHdr *h) {
    StgRec *rec = (StgRec *)h;
    u16 pos[4];

    PS1_FN(StgFn, St0b_throwable_handlers[rec->f08])(rec);
    if (!(rec->f03 & 1)) {
        /* NEEDED (formlint): reread `rec->f0F` x2 cached in a new local of the field's own type: 10 differing
         * lines, size 296 -> 292 B. */
        rec->f0F = rec->f0F + 1;
    }
    if ((s8)rec->f0F == 6) {
        rec->f0F = 0;
    }
    pos[0] = ((St0bSpriteRec *)rec)->sprite_x;
    pos[1] = ((St0bSpriteRec *)rec)->sprite_y;
    pos[2] = ((St0bSpriteRec *)rec)->sprite_z;
    PS1_RESIDUE(pos[3]); /* Original PS1 stack residue; zero on the host. */
    if (!(rec->f03 & 1)) {
        if (rec->state != 0) { /* the call is written in each arm: matching form (cc1 cross-jumps the tails) */
            Nearobj_append_single((u8 *)pos, 0x20, 0, 0x4000, rec->f01, (u8 *)rec + 0x9C, 0x08000000, 0, 0x80); /* PS1-layout */
        } else {
            Nearobj_append_single((u8 *)pos, 0x20, 0, 0x8000, rec->f01, (u8 *)rec + 0x9C, 0x08000000, 0, 0x80); /* PS1-layout */
        }
        Hit_queue_target((u8 *)rec);
    }
    Shadow_queue_actor((u8 *)rec, 0x3C, 0x200, 0);
}

extern u16 St0b_launched_mask80_shape_u[];
extern u16 St0b_launched_mask80_shape_v[];
extern u16 St0b_launched_shape_u[];
extern u16 St0b_launched_shape_v[];
s32 Stg_throwable_hit_bounce(StgRec *);
/* State 0 of the record's handler row: clears the state bytes and the animation frame, sets the velocity words +0x44/+0x48 from the yaw +0x64
 * (-sin and -cos times the speed +0x9C, shifted down by 4; +0x46 = -(+0xA0 << 8)), the fixed-point position +0x34/+0x3C behind the record, the
 * shape bytes +0x96/+0x97 from the frame table (St0b_launched_mask80_shape_u with flag 0x80 of byte +3, else St0b_launched_shape_u), and starts the motion: Stg_throwable_hit_bounce may
 * jump to state 3; +0x90..+0x94 get the position, +0x92 less 0x10. Then the state is stepped.
 * The same function as st00's Stg_throwable_launch (identical asm: tools/families.py).
 * Launch state of a throwable object (the handler row's state 0); its hits go to Stg_throwable_hit_bounce. */
void Stg_throwable_launch(StgRec *rec) {
    /* unused frame slot shared with the sibling functions Stg_throwable_break, Stg_throwable_draw_still (in this file): the same 40 B frame, registers saved at sp+32/36, unused local area sp+16..31 */
    s32 frame_pad[4]; /* unused: the original's frame has these 16 bytes */

    rec->f0B = 0;
    rec->state = 0;
    rec->f0C = 0;
    rec->f0E = 0;
    rec->f0F = 0;
    rec->f7C = 0;
    rec->vel_x = (u32)(-rsin(rec->f64) * rec->f9C) >> 4;
    rec->vel_y = -rec->fA0 << 8;
    rec->vel_z = (u32)(-rcos(rec->f64) * rec->f9C) >> 4;
    rec->accel_x = 0;
    rec->f50 = 0;
    rec->f9C = 0;
    rec->f88 = 0x3D48000E;
    rec->accel_y = 0x200;
    rec->f8C = 0x2C808080;
    Math_round_fixed_to_s16(((StgMotionArr *)rec)->fix.values, ((StgMotionArr *)rec)->pos.values); /* PS1-layout */
    ((StgMove *)rec)->fix2.x = rec->f1C - ((u32)rec->vel_x << 10);
    ((StgMove *)rec)->fix2.y = rec->f20;
    ((StgMove *)rec)->fix2.z = rec->f24 - ((u32)rec->vel_z << 10);
    Math_round_fixed_to_s16(((StgMoveArr *)rec)->fix2.values, ((StgMoveArr *)rec)->pos2.values); /* PS1-layout */
    rec->f78 = 0;
    if (rec->f03 & 0x80) {
        /* kept as written: reread `rec->f0F` x4 cached in a local changes 34 lines (504 -> 516 B) */
        ((St0bSpriteRec *)rec)->sprite_u = St0b_launched_mask80_shape_u[*(s8 *)&rec->f0F * 2];
        ((St0bSpriteRec *)rec)->sprite_v = St0b_launched_mask80_shape_v[*(s8 *)&rec->f0F * 2];
    } else {
        ((St0bSpriteRec *)rec)->sprite_u = St0b_launched_shape_u[*(s8 *)&rec->f0F * 2];
        ((St0bSpriteRec *)rec)->sprite_v = St0b_launched_shape_v[*(s8 *)&rec->f0F * 2];
    }
    ((St0bSpriteRec *)rec)->sprite_size = 0x20;
    rec->f74 = 1;
    rec->f00 |= 2;
    if ((s16)Stg_throwable_hit_bounce(rec)) { /* kept as written: cast `(s16)` removed changes 2 lines (504 -> 500 B) */
        rec->f08 = 3;
        rec->f0D = 0;
    }
    ((St0bSpriteRec *)rec)->sprite_x = rec->pos.x;
    ((St0bSpriteRec *)rec)->sprite_y = rec->pos.y - 0x10;
    ((St0bSpriteRec *)rec)->sprite_z = rec->pos.z;
    rec->f0E &= 0xFB;
    rec->f08++;
}

/* Two tables of 4-byte rows (halfword pairs, f0F rows each; PS1-layout: St0b_launched_shape_v and St0b_launched_mask80_shape_v are the second column of St0b_launched_shape_u and St0b_launched_mask80_shape_u) */

void Stg_integrate_clamped_velocity(StgRec *);
void Stg_throwable_set_break_fx(StgRec *, StgFx *);

/* Launches the object along the player's heading or releases it in
 * response to contact flags. While active, saves the position, steps
 * clamped velocity and updates the effect position until a hit or timeout.
 * Slot 1 of the throwable's handler row St0b_throwable_handlers: its flight after a launch: integrates the velocity until a bounce or the f0C timeout moves it to slot 3; a 0x20000000 hit kicks it again, other hits end it. */
/* FAKEMATCH(frame-pad, D7, edited body): unused local sizes the original frame (2026-11-07), and the player yaw address is held across rsin for rcos (2026-10-26). */
void Stg_throwable_fly(StgRec *rec) {
    s32 pad[6]; /* unused: the original frame is 0x18 bytes larger than the locals need */
    u32 flags = rec->f9C;
    s16 *yaw;
    u8 *fx;

    if (flags & 0x20000000) {
        yaw = &((PL_WORK *)Player_work)->rot.y; /* a pointer to the yaw: the original holds its address in a register across the rsin/rcos calls, direct field expressions reload it */
        rec->vel_x = (-rsin(*yaw) * 0x20) >> 4;
        rec->vel_y = -0x1000;
        rec->vel_z = (-rcos(*yaw) * 0x20) >> 4;
        rec->state = 1;
        rec->f9C = 0;
        goto settle;
    }
    if (rec->state != 0) {
        if (!(flags & 0x1C000000)) {
            goto settle;
        }
        goto spawn_fx_and_free;
    }
    if (flags & 0x1A000000) {
        goto spawn_fx_and_free;
    }
settle:
    rec->f9C = 0;
    if (!(rec->f03 & 1)) {
        if (rec->f7C != 0) {
spawn_fx_and_free:
            rec->f9C = 0;
            fx = Pool_take_small_effect();
            if (fx != NULL) {
                Stg_throwable_set_break_fx(rec, (StgFx *)fx);
            }
            rec->f00 = 0;
            Pool_defer_class60_free((u8 *)rec);
            return;
        }
    } else {
        rec->f7C = 0;
    }
    ((StgMove *)rec)->fix2 = ((StgMove *)rec)->fix;
    ((StgMove *)rec)->pos2 = ((StgMove *)rec)->pos;
    rec->f8C = 0x2C808080;
    if (rec->f03 & 0x80) {
        /* kept as written: reread `rec->f0F` x4 cached in a local changes 36 lines (628 -> 636 B) */
        ((StgEffectMotionRec *)rec)->shape_u = St0b_launched_mask80_shape_u[(s8)rec->f0F * 2];
        ((StgEffectMotionRec *)rec)->shape_v = St0b_launched_mask80_shape_v[(s8)rec->f0F * 2];
    } else {
        ((StgEffectMotionRec *)rec)->shape_u = St0b_launched_shape_u[(s8)rec->f0F * 2];
        ((StgEffectMotionRec *)rec)->shape_v = St0b_launched_shape_v[(s8)rec->f0F * 2];
    }
    Stg_integrate_clamped_velocity(rec);
    Math_round_fixed_to_s16(((StgMoveArr *)rec)->fix2.values, ((StgMoveArr *)rec)->pos2.values);
    Math_round_fixed_to_s16(((StgMotionArr *)rec)->fix.values, ((StgMotionArr *)rec)->pos.values);
    if ((Stg_throwable_hit_bounce(rec) << 0x10) != 0) {
        rec->f08 = 3;
        rec->f0D = 0;
    }
    if ((u8)rec->f0C >= 0x96U) {
        rec->f08 = 3;
        rec->f0D = 0;
    } else {
        rec->f0C = rec->f0C + 1;
    }
    ((StgEffectMotionRec *)rec)->effect_x = ((StgMove *)rec)->pos.x;
    ((StgEffectMotionRec *)rec)->effect_y = ((StgMove *)rec)->pos.y - 0x10;
    ((StgEffectMotionRec *)rec)->effect_z = ((StgMove *)rec)->pos.z;
    rec->f76 = 0;
}

/* Init: f88 = 0x3D48000E, f8C = 0x2C808080; pos and the halfwords at +0x90, +0x92, +0x94 = the
 * halfwords at +0x1E, +0x22, +0x26; bytes +0x96, +0x97 from St0b_launched_mask80_shape_u/St0b_launched_mask80_shape_v (f03 mask 0x80
 * set) or St0b_launched_shape_u/St0b_launched_shape_v at (s8)f0F * 2; halfword +0x98 = 0x20. Then Pool_take_small_effect()
 * record (if non-NULL: Stg_throwable_set_break_fx(rec, it)), f00 = 0, Pool_defer_class60_free(rec).
 * Slot 2 of the throwable's handler row St0b_throwable_handlers: ends the object with its break effect and frees the record. */
void Stg_throwable_break(StgRec *rec) {
    /* unused frame slot shared with the sibling functions Stg_throwable_launch, Stg_throwable_draw_still, Stg_bob_accelerate_step (in this unit): the same 40 B frame, registers saved at sp+32/36, unused local area sp+16..31 */
    s32 pad[4]; /* unused: the original frame is 16 bytes larger */
    s32 tx;
    s32 ty;
    s32 tz;
    u8 *fx;

    tx = ((StgRecPosHalves *)rec)->f1C_hi; /* PS1-layout */
    ty = ((StgRecPosHalves *)rec)->f20_hi; /* PS1-layout */
    tz = ((StgRecPosHalves *)rec)->f24_hi; /* PS1-layout */
    rec->f88 = 0x3D48000E;
    rec->f8C = 0x2C808080;
    ((StgMove *)rec)->pos.x = tx;
    ((St0bSpriteRec *)rec)->sprite_x = tx;
    ((StgMove *)rec)->pos.y = ty;
    ((St0bSpriteRec *)rec)->sprite_y = ty;
    ((StgMove *)rec)->pos.z = tz;
    ((St0bSpriteRec *)rec)->sprite_z = tz;
    /* f0F is read again for each table byte, as the original does: a cached local changes 44 lines and grows the function from 268 to 276 bytes */
    if (rec->f03 & 0x80) {
        ((St0bSpriteRec *)rec)->sprite_u = St0b_launched_mask80_shape_u[*(s8 *)&rec->f0F * 2];
        ((St0bSpriteRec *)rec)->sprite_v = St0b_launched_mask80_shape_v[*(s8 *)&rec->f0F * 2];
    } else {
        ((St0bSpriteRec *)rec)->sprite_u = St0b_launched_shape_u[*(s8 *)&rec->f0F * 2];
        ((St0bSpriteRec *)rec)->sprite_v = St0b_launched_shape_v[*(s8 *)&rec->f0F * 2];
    }
    ((St0bSpriteRec *)rec)->sprite_size = 0x20;
    fx = Pool_take_small_effect();
    if (fx != NULL) {
        Stg_throwable_set_break_fx(rec, (StgFx *)fx);
    }
    rec->f00 = 0;
    Pool_defer_class60_free((u8 *)rec);
}

extern s16 D_800B5206[];
/* Updates an object that a hit can launch along the player's heading.
 * Steps clamped velocity and flashes the colour while active. On a hit
 * or expiry, starts the effect and releases the record.
 * Same body as st00's Stg_step_launched_object_blink_out (tools/families.py).
 * Slot 3 of the throwable's handler row St0b_throwable_handlers (st00's Stg_step_launched_object_blink_out). */
/* FAKEMATCH(frame-pad, edited body): unused local sizes the original frame (2026-11-07). */
void Stg_step_launched_object_blink_out(StgRec *rec) {
    s32 frame_pad[4]; /* unused: the original's frame has these 16 bytes */
    StgFx *fx;
    s16 m;

    if (rec->f9C & 0x20000000) {
        rec->vel_x = (s32)((u32)-rsin(D_800B5206[0]) << 5) >> 4;
        rec->vel_y = -0x1000;
        rec->vel_z = (s32)((u32)-rcos(D_800B5206[0]) << 5) >> 4;
        rec->state = 1;
        rec->f08 = 1;
        rec->accel_x = 0;
        rec->accel_y = 0x200;
        rec->f50 = 0;
        rec->f9C = 0;
    } else if (rec->state != 0) {
        if (rec->f9C & 0x1C000000) {
            rec->f9C = 0;
            fx = (StgFx *)Pool_take_small_effect();
            if (fx != NULL) {
                Stg_throwable_set_break_fx(rec, fx);
            }
            rec->f00 = 0;
            Pool_defer_class60_free((u8 *)rec);
            return;
        }
    } else if (rec->f9C & 0x1A000000) {
        rec->f9C = 0;
        fx = (StgFx *)Pool_take_small_effect();
        if (fx != NULL) {
            Stg_throwable_set_break_fx(rec, fx);
        }
        rec->f00 = 0;
        Pool_defer_class60_free((u8 *)rec);
        return;
    }
    rec->f9C = 0;
    if (rec->vel_x != 0 || rec->vel_y != 0 || rec->vel_z != 0) {
        if (rec->f03 & 0x80) {
            /* kept as written: reread `rec->f0F` x4 cached in a local changes 39 lines (660 -> 664 B) */
            ((StgEffectMotionRec *)rec)->shape_u = St0b_launched_mask80_shape_u[(s8)rec->f0F * 2];
            ((StgEffectMotionRec *)rec)->shape_v = St0b_launched_mask80_shape_v[(s8)rec->f0F * 2];
        } else {
            ((StgEffectMotionRec *)rec)->shape_u = St0b_launched_shape_u[(s8)rec->f0F * 2];
            ((StgEffectMotionRec *)rec)->shape_v = St0b_launched_shape_v[(s8)rec->f0F * 2];
        }
    }
    ((StgMove *)rec)->fix2 = ((StgMove *)rec)->fix;
    ((StgMove *)rec)->pos2 = rec->pos;
    Stg_integrate_clamped_velocity(rec);
    Math_round_fixed_to_s16(((StgMoveArr *)rec)->fix2.values, ((StgMoveArr *)rec)->pos2.values); /* PS1-layout */
    Math_round_fixed_to_s16(((StgMotionArr *)rec)->fix.values, ((StgMotionArr *)rec)->pos.values); /* PS1-layout */
    Stg_throwable_hit_bounce(rec);
    ((StgEffectMotionRec *)rec)->effect_x = rec->pos.x;
    ((StgEffectMotionRec *)rec)->effect_y = rec->pos.y - 0x10;
    ((StgEffectMotionRec *)rec)->effect_z = rec->pos.z;
    if (rec->f0D < 0x1E) {
        if (rec->f0D < 0xF) {
            m = 1;
        } else {
            m = -1;
        }
        if (rec->f0D & m) {
            if ((u8)rec->f8C == 0xFF) {
                rec->f8C = 0x2C808080;
            } else {
                rec->f8C = 0x2CFFFFFF;
            }
        }
        rec->f0D = rec->f0D + 1;
    } else {
        fx = (StgFx *)Pool_take_small_effect();
        if (fx != NULL) {
            Stg_throwable_set_break_fx(rec, fx);
        }
        rec->f00 = 0;
        Pool_defer_class60_free((u8 *)rec);
    }
}
/* f88 = 0x3D48000E, f8C = 0x2C808080, f7C = 0, byte +0x76 = 0; Math_round_fixed_to_s16(fix, pos); the
 * halfwords at +0x90, +0x92, +0x94 = pos.x, pos.y - 0x10, pos.z; fix2 = fix, pos2 = pos; bytes
 * +0x96, +0x97 from St0b_launched_mask80_shape_u/St0b_launched_mask80_shape_v (f03 mask 0x80 set) or St0b_launched_shape_u/St0b_launched_shape_v at
 * (s8)f0F * 2; halfword +0x98 = 0x20; f00 |= 2.
 * Slot 4 of the throwable's handler row St0b_throwable_handlers: holds the object still, refreshing its sprite fields at its position. */
void Stg_throwable_draw_still(StgRec *rec) {
    /* unused frame slot shared with the sibling functions Stg_throwable_launch, Stg_throwable_break, Stg_bob_accelerate_step (in this unit): the same 40 B frame, registers saved at sp+32/36, unused local area sp+16..31 */
    s32 pad[4]; /* unused: the original frame is 0x10 bytes larger than the locals need */

    rec->f88 = 0x3D48000E;
    rec->f8C = 0x2C808080;
    rec->f7C = 0;
    rec->f76 = 0;
    Math_round_fixed_to_s16(((StgMotionArr *)rec)->fix.values, ((StgMotionArr *)rec)->pos.values);
    ((St0bSpriteRec *)rec)->sprite_x = ((StgMove *)rec)->pos.x;
    ((St0bSpriteRec *)rec)->sprite_y = ((StgMove *)rec)->pos.y - 0x10;
    ((St0bSpriteRec *)rec)->sprite_z = ((StgMove *)rec)->pos.z;
    ((StgMove *)rec)->fix2 = ((StgMove *)rec)->fix;
    ((StgMove *)rec)->pos2 = ((StgMove *)rec)->pos;
    if (rec->f03 & 0x80) {
        /* kept as written: reread `rec->f0F` x4 cached in a local changes 31 lines (332 -> 336 B) */
        ((St0bSpriteRec *)rec)->sprite_u = St0b_launched_mask80_shape_u[*(s8 *)&rec->f0F * 2];
        ((St0bSpriteRec *)rec)->sprite_v = St0b_launched_mask80_shape_v[*(s8 *)&rec->f0F * 2];
    } else {
        ((St0bSpriteRec *)rec)->sprite_u = St0b_launched_shape_u[*(s8 *)&rec->f0F * 2];
        ((St0bSpriteRec *)rec)->sprite_v = St0b_launched_shape_v[*(s8 *)&rec->f0F * 2];
    }
    ((St0bSpriteRec *)rec)->sprite_size = 0x20;
    rec->f00 |= 2;
}

typedef struct { s32 w[13]; } StgBlk52; /* 0x34 bytes copied word by word */
PS1_LAYOUT(StgBlk52, 0x34);
extern s8 Game_stage[];
void Stg_fill_position_effect_19(StgRec *, StgFx *);
/* Returns 1 only in the first case below, else 0; does nothing when Contact_move_actor(rec) gives 0
 * (hit). Hit mask 0x1000: when |f46| <= 0xA00, ret = 1 and f44, f46, f48, f4C, f4E, f50 = 0;
 * otherwise f46 = |f46 * 0xA0| >> 8 and f44, f48 are halved. Then, when Game_stage[0] == STAGE_LAKE_JYUN and
 * pos.y == -1: Pool_defer_child_effect_free(rec), Sound_queue_command_at(0x102, &pos), a Pool_take_small_effect() record gets the
 * StgBlk52 block at rec + 0x88 copied to +0x14 when non-NULL, and Stg_fill_position_effect_19(rec, it) is
 * called even when it is NULL; otherwise Sound_queue_command_at(0xB3, &pos) and a new record (when non-
 * NULL) gets kind = 1, f2 = 0x83, f3 = 0 and the same copy. Hit mask 0x1000 clear:
 * Sound_queue_command_at(0xB3, &pos) unless stage 0xB and pos.y == -1, then the same kind-1 record. With
 * any hit, Contact_reflect_speed(rec + 0x44, hit) follows.
 * The bounce hit test of a throwable object (called from Stg_throwable_launch and the flight states). */
s32 Stg_throwable_hit_bounce(StgRec *rec) {
    s32 ret = 0;
    s32 hit = Contact_move_actor((u8 *)rec);
    StgFx *fx;

    if (hit != 0) {
        if (hit & 0x1000) {
            if (rec->vel_y >= 0 ? rec->vel_y <= 0xA00 : -rec->vel_y <= 0xA00) {
                ret = 1;
                rec->vel_x = 0;
                rec->vel_y = 0;
                rec->vel_z = 0;
                rec->accel_x = 0;
                rec->accel_y = 0;
                rec->f50 = 0;
            } else {
                s32 t = rec->vel_y * 0xA0;
                u32 r;

                r = (u32)t >> 8;
                if (t < 0) {
                    r = (u32)-t >> 8;
                }
                rec->vel_y = r;
                rec->vel_x = rec->vel_x >> 1;
                rec->vel_z = rec->vel_z >> 1;
            }
            if (Game_stage[0] == STAGE_LAKE_JYUN && rec->pos.y == -1) {
                Pool_defer_child_effect_free((u8 *)rec);
                Sound_queue_command_at(0x102, &rec->pos);
                fx = (StgFx *)Pool_take_small_effect();
                if (fx != 0) {
                    *(StgBlk52 *)((u8 *)fx + 0x14) = *(StgBlk52 *)((u8 *)rec + 0x88); /* PS1-layout */
                }
                Stg_fill_position_effect_19(rec, fx);
            } else {
                Sound_queue_command_at(0xB3, &rec->pos);
                fx = (StgFx *)Pool_take_small_effect();
                if (fx != 0) {
                    fx->flag = 1;
                    fx->kind = 0x83;
                    fx->f3 = 0;
                    *(StgBlk52 *)((u8 *)fx + 0x14) = *(StgBlk52 *)((u8 *)rec + 0x88); /* PS1-layout */
                }
            }
        } else {
            if (!(Game_stage[0] == STAGE_LAKE_JYUN && rec->pos.y == -1)) {
                Sound_queue_command_at(0xB3, &rec->pos);
            }
            fx = (StgFx *)Pool_take_small_effect();
            if (fx != 0) {
                fx->flag = 1;
                fx->kind = 0x83;
                fx->f3 = 0;
                *(StgBlk52 *)((u8 *)fx + 0x14) = *(StgBlk52 *)((u8 *)rec + 0x88); /* PS1-layout */
            }
        }
        Contact_reflect_speed((SVECTOR *)((u8 *)rec + 0x44), hit); /* PS1-layout */
    }
    return ret;
}

/* Velocity step: adds the accelerations f4C/f4E/f50 to the speeds f44/f46/f48, clamps each to +-0x6000 and adds each << 8 to the fixed-point position
 * f1C/f20/f24. The original then rewrites pos unchanged (STG_REWRITE_HALF). */
void Stg_integrate_clamped_velocity(StgRec *rec) {
    rec->vel_x += rec->accel_x;
    rec->vel_y += rec->accel_y;
    rec->vel_z += rec->f50;
    if (rec->vel_x < -0x6000) {
        rec->vel_x = -0x6000;
    } else if (rec->vel_x > 0x6000) {
        rec->vel_x = 0x6000;
    }
    if (rec->vel_y < -0x6000) {
        rec->vel_y = -0x6000;
    } else if (rec->vel_y > 0x6000) {
        rec->vel_y = 0x6000;
    }
    if (rec->vel_z < -0x6000) {
        rec->vel_z = -0x6000;
    } else if (rec->vel_z > 0x6000) {
        rec->vel_z = 0x6000;
    }
    rec->f1C += (u32)rec->vel_x << 8;
    rec->f20 += (u32)rec->vel_y << 8;
    rec->f24 += (u32)rec->vel_z << 8;
    STG_REWRITE_HALF(rec->pos.x);
    STG_REWRITE_HALF(rec->pos.y);
    STG_REWRITE_HALF(rec->pos.z);
}

/* Fills the effect: kind = 5, f2 = 0x80, f3 = 0x42 when state is 0 else 2, f38 = the record's
 * pos. */
void Stg_throwable_set_break_fx(StgRec *rec, StgFx *effect) {
    effect->flag = 5;
    effect->kind = 0x80;
    if (rec->state == 0) {
        effect->f3 = 0x42;
    } else {
        effect->f3 = 2;
    }
    effect->pos = rec->pos;
}

/* Fills an effect record as kind 1, variant 0x19 at the record's position (shl_05's Stg_fill_position_effect_19).
 * Fills the effect: kind = 1, f2 = 0x19, f3 = 0, f38 = the record's pos. */
void Stg_fill_position_effect_19(StgRec *rec, StgFx *effect) {
    effect->flag = 1;
    effect->kind = 0x19;
    effect->f3 = 0;
    effect->pos = rec->pos;
}

extern u32 St0b_slot0_follower_handlers[];

/* Runs the state handler of a stage record: calls the function that the table St0b_slot0_follower_handlers holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void St0b_dispatch_slot0_follower(ObjHdr *hdr) {
    PS1_FN(StgFn, St0b_slot0_follower_handlers[((StgRec *)hdr)->f08])(((StgRec *)hdr));
}

extern VECTOR St0b_slot0_follower_scale[1];

/* Copies pos and fix from the record at Scene_slot_actors[0]; f00 |= 6; Table_lookup_entry_stage(rec, NULL); fB4 =
 * 0x808080; f78 = 0; f8C, f90, f94, f98, f9C, fA0 = 0x1000, 0, 0x1000, 0, 0x1000, 0, and the
 * word at +0xA4 (fA4..fA7) and fA8 = 0; f08++; ScaleMatrix(matrix at +0x8C, St0b_slot0_follower_scale); pos
 * copied to +0xAC. */
void Stg_follow_slot0_init(StgRec *rec) {
    StgMove *src = PS1_P(StgMove, Scene_slot_actors[0]);

    ((StgMove *)rec)->pos = src->pos;
    ((StgMove *)rec)->fix = src->fix;
    rec->f00 |= 6;
    Table_lookup_entry_stage((u8 *)rec, NULL);
    rec->fB4 = 0x808080;
    rec->f78 = 0;
    /* matrix components initialized word-wise: typed MATRIX component stores change the schedule and grow the function by 20 bytes */
    rec->f8C = 0x1000;
    rec->f90 = 0;
    rec->f94 = 0x1000;
    rec->f98 = 0;
    rec->f9C = 0x1000;
    rec->fA0 = 0;
    /* fA4..fA7 cleared together by one word store: four byte clears change the schedule and grow the function by 12 bytes */
    *(u32 *)((u8 *)rec + 0xA4) = 0; /* PS1-layout; the four bytes fA4..fA7 cleared by one word store */
    rec->fA8 = 0;
    rec->f08 += 1;
    ScaleMatrix((MATRIX *)((u8 *)rec + 0x8C) /* PS1-layout */, St0b_slot0_follower_scale);
    *(StgPos *)((u8 *)rec + 0xAC) = ((StgMove *)rec)->pos; /* PS1-layout */
}

/* Copies pos and fix from the record at Scene_slot_actors[0], sets rot.z = 0, and copies pos to +0xAC. */
void Stg_follow_slot0_step(StgRec *rec) {
    StgMove *src = PS1_P(StgMove, Scene_slot_actors[0]);
    ((StgMove *)rec)->pos = src->pos;
    ((StgMove *)rec)->fix = src->fix;
    ((StgMove *)rec)->rot.z = 0;
    *(StgPos *)((u8 *)rec + 0xAC) = ((StgMove *)rec)->pos; /* PS1-layout */
}

/* Four words (0x1C..0x2B of the record). */
typedef struct {
    u32 w0, w1, w2, w3;
} StgQuad;
PS1_LAYOUT(StgQuad, 0x10);

/* Copies pos from the record at Scene_slot_actors[0] and the StgQuad at +0x1C from the source's +0x1C;
 * f0C ^= 1; pos copied to +0xAC, then the halfword at +0xAC (pos.x) is changed by +8 when f0C
 * mask 0x01 is set, by -8 otherwise. */
void Stg_follow_slot0_jitter_step(StgRec *rec) {
    StgMove *src = PS1_P(StgMove, Scene_slot_actors[0]);
    u8 *s = (u8 *)src;
    u32 v;

    ((StgMove *)rec)->pos = src->pos;
    *(StgQuad *)((u8 *)rec + 0x1C) = *(StgQuad *)((u8 *)s + 0x1C); /* PS1-layout */
    rec->f0C = (u8)rec->f0C ^ 1;
    *(StgPos *)((u8 *)rec + 0xAC) = ((StgMove *)rec)->pos; /* PS1-layout */
    /* matching form: `rec->f0C` read twice (cached in a local: 13 differing lines, 176 -> 168 B) */
    if (rec->f0C & 1) {
        v = *(u16 *)((u8 *)rec + 0xAC) /* PS1-layout */ + 8;
    } else {
        v = *(u16 *)((u8 *)rec + 0xAC) /* PS1-layout */ - 8;
    }
    *(u16 *)((u8 *)rec + 0xAC) /* PS1-layout */ = v;
}

extern u32 St0b_bob_variant_frame_updates[];

/* ObjCallR handler (objhdr.h): no result. */
void Stg_variant_dispatch(ObjHdr *h) {
    /* PS1-layout: the second argument is the record's bytes from +0xCC on */
    PS1_FN(StgFn2, St0b_bob_variant_frame_updates[((StgRec *)h)->f03])((StgRec *)h, (s32 *)((u8 *)(StgRec *)h + 0xCC));
}

extern u32 St0b_bob_accelerate_state_handlers[];
extern s32 St0b_shared_actor_scale[4];
void Hit_queue_test(u8 *rec, s32 kind, s32 arg, u32 val);

/* Loads scale from St0b_shared_actor_scale; pos2, fix2, rot2 = pos, fix, rot; calls St0b_bob_accelerate_state_handlers[f08](rec,
 * sub); RotMatrixYXZ(rot at +0x54 -> matrix at +0x8C); ScaleMatrix(matrix, scale); pos copied to
 * +0xAC; Hit_queue_test(rec, 1, -1, 0). */
void Stg_bob_accelerate_frame_update(StgRec *rec, s32 *sub) {
    StgPos32 scale;

    scale = *(StgPos32 *)St0b_shared_actor_scale;
    ((StgMove *)rec)->pos2 = ((StgMove *)rec)->pos;
    ((StgMove *)rec)->fix2 = ((StgMove *)rec)->fix;
    ((StgMove *)rec)->rot2 = ((StgMove *)rec)->rot;
    PS1_FN(StgFn2, St0b_bob_accelerate_state_handlers[rec->f08])(rec, sub);
    RotMatrixYXZ((SVECTOR *)((u8 *)rec + 0x54), (MATRIX *)((u8 *)rec + 0x8C)); /* PS1-layout: rotation at +0x54, matrix at +0x8C */
    ScaleMatrix((MATRIX *)((u8 *)rec + 0x8C), (VECTOR *)&scale); /* PS1-layout: matrix at +0x8C */
    *(StgPos *)((u8 *)rec + 0xAC) = ((StgMove *)rec)->pos; /* PS1-layout */
    Hit_queue_test((u8 *)rec, 1, -1, 0);
}

/* f00 |= 6; Table_lookup_entry_alt(rec, 0) when Game_stage[0] == STAGE_BOAT_SHOP, else Table_lookup_entry_stage(rec, NULL); fB4
 * = 0x808080, f10 = 0; state_data's halfword 0 = 0, halfword 1 = pos.y; f44, f46, f48 = 0. Then two
 * Pool_take_small_effect() records, each when non-NULL: kind = 1, f2 = 0x15, f3 = 0 (first) or 1
 * (second), f0C = f01, f06 |= 0x20 (the first also f0D = 0). f08++. */
void Stg_bob_init_spawn_fx_pair(StgRec *rec, s32 *state_data) {
    StgFx *fx;
    u16 *halves = (u16 *)state_data; /* the table's StgFn2 passes the record's sub-record as s32 *; its first two halfwords are used here */

    rec->f00 |= 6;
    if (Game_stage[0] == STAGE_BOAT_SHOP) {
        Table_lookup_entry_alt((u8 *)rec, 0);
    } else {
        Table_lookup_entry_stage((u8 *)rec, NULL);
    }
    rec->fB4 = 0x808080;
    rec->f10 = 0;
    halves[0] = 0;
    halves[1] = rec->pos.y;
    rec->vel_x = 0;
    rec->vel_y = 0;
    rec->vel_z = 0;
    fx = (StgFx *)Pool_take_small_effect();
    if (fx != NULL) {
        fx->flag = 1;
        fx->kind = 0x15;
        fx->f3 = 0;
        fx->f0C = rec->f01;
        fx->mask |= 0x20;
        fx->f0D = 0;
    }
    fx = (StgFx *)Pool_take_small_effect();
    if (fx != NULL) {
        fx->flag = 1;
        fx->kind = 0x15;
        fx->f3 = 1;
        fx->f0C = rec->f01;
        fx->mask |= 0x20;
    }
    rec->f08++;
}

/* The record's sub-record halfwords h[0] (counter) and h[1] (base y) drive pos.y. f09 0: pos.y =
 * h[1] + ((D_800BBCF8[h[0] & 0x3F] * 5) >> 12), h[0]++, fix.y = pos.y << 16. f09 1: f0C = 1,
 * pos.y = h[1], fix.y = pos.y << 16, f09++, then falls into 2. f09 2: f44 += 8 while f44 <
 * 0x190; with the word at +0x10 of D_800C4C48 w: f56 += 8 when (u32)(w - 0x14) < 0x64, else
 * f09++ when w == 0x78. f09 3: f44 += 0x10 while f44 < 0x300. Always ends with
 * Actor_move_by_heading(rec, f44, 0, 0) and Math_round_fixed_to_s16(fix, pos). */
void Stg_bob_accelerate_step(StgRec *r, s32 *h) {
    u8 *scene = D_800C4C48; /* PS1-layout: scene[0x10] is the scene counter word, read as an s32 */
    u32 base_y;

    switch (r->f09) {
    case 0:
        ((StgMove *)r)->pos.y = ((u16 *)h)[1] + ((D_800BBCF8[((u16 *)h)[0] & 0x3F] * 5) >> 12);
        ((u16 *)h)[0] = ((u16 *)h)[0] + 1;
        ((StgMove *)r)->fix.y = (u32)((StgMove *)r)->pos.y << 16;
        break;
    case 1:
        r->f0C = 1;
        base_y = ((u16 *)h)[1];
        ((StgMove *)r)->pos.y = base_y;
        ((StgMove *)r)->fix.y = (u32)base_y << 16;
        r->f09++;
        /* fall through */
    case 2:
        if (r->vel_x < 0x190) {
            r->vel_x += 8;
        }
        if ((u32)(*(s32 *)&scene[0x10] - 0x14) < 0x64) {
            r->f56 += 8;
        } else if (*(s32 *)&scene[0x10] == 0x78) {
            r->f09++;
        }
        break;
    case 3:
        if (r->vel_x < 0x300) {
            r->vel_x += 0x10;
        }
        break;
    }
    Actor_move_by_heading((u8 *)r, r->vel_x, 0, 0);
    Math_round_fixed_to_s16(((StgMotionArr *)r)->fix.values, ((StgMotionArr *)r)->pos.values);
}

void Hit_queue_test(u8 *rec, s32 kind, s32 arg, u32 val);
void Stg_actor_queue_near_pair(StgRec *, s32 *);
extern u32 St0b_aim_state_handlers[];

/* Loads scale from St0b_shared_actor_scale; pos2, fix2, rot2 = pos, fix, rot; calls St0b_aim_state_handlers[f08](rec, rec +
 * 0xCC); RotMatrixYXZ(rot at +0x54 -> matrix at +0x8C); ScaleMatrix(matrix, scale); pos copied to
 * +0xAC; Hit_queue_test(rec, 1, -1, 0); Stg_actor_queue_near_pair(rec, rec + 0xCC); the word at +0xBC = 0,
 * fC4 = 0. sub_arg is unused. */
void Stg_aim_frame_update(StgRec *rec, s32 *sub_arg) {
    StgPos32 scale;

    scale = *(StgPos32 *)St0b_shared_actor_scale;
    ((StgMove *)rec)->pos2 = ((StgMove *)rec)->pos;
    ((StgMove *)rec)->fix2 = ((StgMove *)rec)->fix;
    ((StgMove *)rec)->rot2 = ((StgMove *)rec)->rot;
    PS1_FN(StgFn2, St0b_aim_state_handlers[rec->f08])(rec, (s32 *)((u8 *)rec + 0xCC)); /* PS1-layout: sub-record at +0xCC */
    RotMatrixYXZ((SVECTOR *)((u8 *)rec + 0x54), (MATRIX *)((u8 *)rec + 0x8C)); /* PS1-layout: rotation at +0x54, matrix at +0x8C */
    ScaleMatrix((MATRIX *)((u8 *)rec + 0x8C), (VECTOR *)&scale); /* PS1-layout: matrix at +0x8C */
    *(StgPos *)((u8 *)rec + 0xAC) = ((StgMove *)rec)->pos; /* PS1-layout */
    Hit_queue_test((u8 *)rec, 1, -1, 0);
    Stg_actor_queue_near_pair(rec, (s32 *)((u8 *)rec + 0xCC)); /* PS1-layout: sub-record at +0xCC */
    *(u32 *)&rec->fBC = 0; /* PS1-layout */
    rec->fC4 = 0;
}

/* The four halfwords an aim record copies from the table entry it points to (PS1-layout, entry offsets 2..0xB). */
typedef struct {
    s16 warp;        /* 0x00 */
    s16 x;        /* 0x02 */
    s16 z;        /* 0x04 */
    u16 yaw;        /* 0x06 */
    u16 frames;        /* 0x08 */
    u16 link;        /* 0x0A */
} StgAimSrc;
PS1_LAYOUT(StgAimSrc, 0xC);

/* The sub-record at +0xCC of a record, as the aim step sees it: the halfword copies at 4..0xC, the per-step deltas at 0x18, 0x1C and 0x24, the entry address at 0x2C (PS1-layout). */
typedef struct {
    u8 pad0[0x4];
    u16 frames_left;        /* 0x04 */
    s16 target_vel_x;        /* 0x06 */
    s16 target_vel_z;        /* 0x08 */
    s16 target_yaw;        /* 0x0A */
    s16 link;        /* 0x0C */
    u8 pad0E[0x2];
    s32 vel_x_fix;        /* 0x10 */
    s32 vel_z_fix;        /* 0x14 */
    s32 vel_x_step;        /* 0x18 */
    s32 vel_z_step;        /* 0x1C */
    s32 yaw_fix;        /* 0x20 */
    s32 yaw_step;        /* 0x24 */
    u32 rowtab;        /* 0x28, address of a record (PS1_P) */
    u32 path_entry;        /* 0x2C */
} StgAimRec;
PS1_LAYOUT(StgAimRec, 0x30);

void Stg_aim_load_path_step(StgRec *rec, StgAimRec *aim);
extern u8 St0b_aim_path_variant1[];
extern u8 St0b_aim_path_default[];
u8 *Stg_rowtab_create(StgRec *owner, s8 count_arg, s32 first_word);
#ifdef NON_MATCHING
/* Starts the aim state (state 0): sets mask 6 in f00, runs Table_lookup_entry_stage(rec, 0), sets f44 = 0x100, the colour 0x808080, clears f10 f46 f48, and gives
 * the aim record (aim) the start position f44/f48/f56 << 16 and the entry table that f03 picks (1: St0b_aim_path_variant1, else St0b_aim_path_default). Stg_aim_load_path_step loads
 * the first entry. The two effect slots (Pool_take_small_effect) get kind 1, f2 0x15, f3 0/1 and the owner's f01, and Stg_rowtab_create makes the row table
 * on the position at +0x14. The state counter f08 advances. */
void Stg_aim_state_start(StgRec *rec, s32 *state_data) {
    StgAimRec *aim = (StgAimRec *)state_data; /* the table calls it with an s32 * */
    StgFx *fx;

    rec->f00 |= 6;
    Table_lookup_entry_stage((u8 *)rec, NULL);
    rec->vel_x = 0x100;
    rec->fB4 = 0x808080;
    rec->f10 = 0;
    rec->vel_y = 0;
    rec->vel_z = 0;
    aim->vel_x_fix = rec->vel_x * 0x10000;
    aim->vel_z_fix = rec->vel_z * 0x10000;
    aim->yaw_fix = rec->f56 * 0x10000;
    if (rec->f03 == 1) {
        aim->path_entry = PS1_A(St0b_aim_path_variant1);
    } else {
        aim->path_entry = PS1_A(St0b_aim_path_default);
    }
    Stg_aim_load_path_step(rec, aim);
    *(u32 *)((u8 *)rec + 0xBC) = 0; /* PS1-layout */
    rec->fC0 = 0;
    rec->fC4 = 0;
    *(u32 *)((u8 *)rec + 0xC8) = 0; /* PS1-layout */
    fx = (StgFx *)Pool_take_small_effect();
    if (fx != NULL) {
        fx->flag = 1;
        fx->kind = 0x15;
        fx->f3 = 0;
        fx->f0D = 0;
        fx->f0C = rec->f01;
        fx->mask |= 0x20;
    }
    fx = (StgFx *)Pool_take_small_effect();
    if (fx != NULL) {
        fx->kind = 0x15;
        fx->flag = 1;
        fx->f3 = 1;
        fx->f0C = rec->f01;
        fx->mask |= 0x20;
    }
    aim->rowtab = PS1_A(Stg_rowtab_create(rec, 2, PS1_A(&rec->pos)));
    rec->f09 = 0;
    rec->f08++;
}
#else
/* PS1EXACT(M37 R2): Save the same position address in both stack words before creating the row table. */
void Stg_aim_state_start(StgRec *rec, s32 *state_data) {
    StgAimRec *aim = (StgAimRec *)state_data; /* the table calls it with an s32 * */
    StgFx *fx;
    s32 row_pos[2];

    rec->f00 |= 6;
    Table_lookup_entry_stage((u8 *)rec, NULL);
    rec->vel_x = 0x100;
    rec->fB4 = 0x808080;
    rec->f10 = 0;
    rec->vel_y = 0;
    rec->vel_z = 0;
    aim->vel_x_fix = rec->vel_x * 0x10000;
    aim->vel_z_fix = rec->vel_z * 0x10000;
    aim->yaw_fix = (u32)(s32)rec->f56 << 16;
    if (rec->f03 == 1) {
        aim->path_entry = PS1_A(St0b_aim_path_variant1);
    } else {
        aim->path_entry = PS1_A(St0b_aim_path_default);
    }
    Stg_aim_load_path_step(rec, aim);
    STG_SET_HALF_PAIR(rec->fBC, rec->fBE, 0, 0); /* PS1-layout */
    rec->fC0 = 0;
    rec->fC4 = 0;
    STG_SET_HALF_BYTE_BYTE_WORD(rec->fC8, rec->fCA, rec->fCB, 0); /* PS1-layout */
    fx = (StgFx *)Pool_take_small_effect();
    if (fx != NULL) {
        fx->flag = 1;
        fx->kind = 0x15;
        fx->f3 = 0;
        fx->f0C = rec->f01;
        fx->mask |= 0x20;
        fx->f0D = 0;
    }
    fx = (StgFx *)Pool_take_small_effect();
    if (fx != NULL) {
        fx->flag = 1;
        fx->kind = 0x15;
        fx->f3 = 1;
        fx->f0C = rec->f01;
        fx->mask |= 0x20;
    }
    row_pos[1] = PS1_A(&rec->pos);
    row_pos[0] = row_pos[1];
    aim->rowtab = PS1_A(Stg_rowtab_create(rec, 2, row_pos[0]));
    rec->f09 = 0;
    rec->f08++;
}
#endif

extern s32 Player_work_fix[]; /* Player_work + 0x1C: [0] fix.x, [2] fix.z, [6] fix2.x, [8] fix2.z */
extern s16 D_800C1B6C;
extern u16 D_800C1B6E;
extern u32 D_800C1C84[]; /* read as a halfword below */
extern StgAimSrc St0b_aim_second_path[];
extern u16 St0b_aim_second_path_initial_f04;
extern u8 St0b_aim_second_path_trigger_pos[];
s32 Math_horizontal_distance(s16 *, s16 *);
void Camera_set_shake_from_distance(s32 power, u32 near, u32 far, s16 *pos);

#define HIT_DAMAGE_MASK 0xFFFFFF /* the damage: the low 24 bits of a hit word, not an OT link */
/* State 1 of the aim object (table St0b_aim_state_handlers; state 0 Stg_aim_state_start): follows its path table and carries the player.
 * One step of an aim record: the countdown f04 runs out and the record takes the next table entry (its target position and angle: Stg_aim_load_path_step sets
 * the per-step deltas); an entry whose first halfword is set also moves the record and the player by the difference to the entry's position. The
 * deltas then advance the aim position and the record's position and heading, which Actor_move_by_heading applies. The record's first step from its start
 * (f09 == 0) near St0b_aim_second_path_trigger_pos starts the table. A hit on either damage word (a 24-bit amount with a hit flag in 0x1C000000) takes the larger from the
 * health D_800C1B6C, outside the pause (D_800C1C84), and sets bit 0 of byte +0xC of the record at f28 once health is down to half the maximum. */
void Stg_aim_state_follow_path(StgRec *rec, s32 *state_data) {
    StgAimRec *aim = (StgAimRec *)state_data; /* the table calls it with an s32 * */
    StgAimSrc *entry;
    StgAimSrc *first;
    s16 next; /* s16 needed: s32 is 37 differing lines, 956 -> 952 B */
    s32 dmg;
    s32 dx;
    s32 dz;
    s32 hitA;
    s32 hitB;

    hitA = 0;
    aim->frames_left = aim->frames_left - 1;
    hitB = 0;
    /* f04 is re-read (u16 field, tested as s16): cached in a local, 20 differing lines, 956 -> 952 B */
    if ((s16)aim->frames_left <= 0) {
        if ((s16)aim->frames_left == 0) {
            aim->vel_x_fix = (u32)(s32)aim->target_vel_x << 16;
            aim->vel_z_fix = (u32)(s32)aim->target_vel_z << 16;
            aim->yaw_fix = (u32)(s32)aim->target_yaw << 16;
            next = aim->link;
            if (next < 0) {
                if (next != -1) {
                    aim->path_entry = PS1_A(St0b_aim_second_path) + (next & 0x7F) * 0xC;
                }
            } else {
                aim->path_entry += 0xC;
            }
        }
        entry = PS1_P(StgAimSrc, aim->path_entry);
        if (entry->warp != 0) {
            dx = (entry->x - rec->pos.x) << 16;
            dz = (entry->z - rec->pos.z) << 16;
            ((StgMove *)rec)->fix.x += dx;
            ((StgMove *)rec)->fix.z += dz;
            ((StgMove *)rec)->fix2.x += dx;
            ((StgMove *)rec)->fix2.z += dz;
            Math_round_fixed_to_s16(((StgMotionArr *)rec)->fix.values, ((StgMotionArr *)rec)->pos.values);
            Math_round_fixed_to_s16(((StgMoveArr *)rec)->fix2.values, ((StgMoveArr *)rec)->pos2.values);
            Player_work_fix[0] += dx;
            Player_work_fix[2] += dz;
            Player_work_fix[6] += dx;
            Player_work_fix[8] += dz;
            Math_round_fixed_to_s16(PS1_P(StgMoveArr, PS1_A(Player_work_fix) - STG_OFF(StgMoveArr, fix))->fix.values, PS1_P(StgMoveArr, PS1_A(Player_work_fix) - STG_OFF(StgMoveArr, fix))->pos.values); /* Player_work base from the PS1 address of its fix field. */
            Math_round_fixed_to_s16(PS1_P(StgMoveArr, PS1_A(Player_work_fix) - STG_OFF(StgMoveArr, fix))->fix2.values, PS1_P(StgMoveArr, PS1_A(Player_work_fix) - STG_OFF(StgMoveArr, fix))->pos2.values);
            aim->path_entry += 0xC;
        }
        Stg_aim_load_path_step(rec, aim);
    }
    aim->vel_x_fix += aim->vel_x_step;
    rec->vel_x = aim->vel_x_fix >> 16;
    aim->vel_z_fix += aim->vel_z_step;
    rec->vel_z = aim->vel_z_fix >> 16;
    aim->yaw_fix += aim->yaw_step;
    rec->f56 = aim->yaw_fix >> 16;
    Actor_move_by_heading((u8 *)rec, rec->vel_x, 0, rec->vel_z);
    if (rec->f09 == 0 && (u32)Math_horizontal_distance(&rec->pos.x, (s16 *)St0b_aim_second_path_trigger_pos) < 0x40) {
        first = St0b_aim_second_path;
        aim->path_entry = PS1_A(first);
        if (first->warp != 0) {
            aim->frames_left = St0b_aim_second_path_initial_f04;
        } else {
            Stg_aim_load_path_step(rec, aim);
        }
        rec->f09++;
    }
    /* fBC is re-read, not cached in a local: the local puts the mask constant after the load, 42 differing lines, 956 -> 964 B */
    if ((*(s32 *)((u8 *)rec + 0xBC) & HIT_DAMAGE_MASK) != 0 && (*(s32 *)((u8 *)rec + 0xBC) & 0x1C000000)) { /* PS1-layout: the hit word at +0xBC */
        hitA = *(s32 *)((u8 *)rec + 0xBC) & HIT_DAMAGE_MASK; /* PS1-layout */
    }
    dmg = rec->fC4;
    if ((dmg & HIT_DAMAGE_MASK) != 0 && (dmg & 0x1C000000)) {
        hitB = dmg & HIT_DAMAGE_MASK;
    }
    if (hitA < hitB) {
        hitA = hitB;
    }
    if (hitA != 0 && *(u16 *)D_800C1C84 == 0) { /* PS1-layout: low halfword */
        Camera_set_shake_from_distance(0x1E, 0x400, 0x2800, &rec->pos.x);
        D_800C1B6C -= hitA;
        if (D_800C1B6C < 0) {
            D_800C1B6C = 0;
        }
        if (((s16)D_800C1B6E / 2) >= D_800C1B6C) {
            *(u8 *)(PS1_P(u8, aim->rowtab) + 0xC) |= 1; /* PS1-layout: byte +0xC of the record at f28 */
        }
    }
}

/* Loads the aim path entry at aim->f2C: its frame count into f04, its target x, z and angle into f06, f08 and f0A, and its link
 * halfword into f0C. Then sets the 16.16 per-frame deltas toward the target over f04 frames: f18 (x), f1C (z) and f24 (the
 * angle difference wrapped to a signed 12-bit turn). Called by Stg_aim_state_start and Stg_aim_state_follow_path. */
void Stg_aim_load_path_step(StgRec *rec, StgAimRec *state_data) {
    StgAimSrc *src;
    s32 a;

    src = PS1_P(StgAimSrc, state_data->path_entry);
    state_data->frames_left = src->frames;
    state_data->target_vel_x = src->x;
    state_data->target_vel_z = src->z;
    state_data->target_yaw = src->yaw;
    state_data->link = src->link;
    /* f04 is re-read and divided by as s16 (a u16 field): cached in a local, 21 differing lines, 332 -> 320 B */
    state_data->vel_x_step = (s32)((u32)(state_data->target_vel_x - rec->vel_x) << 0x10) / (s16)state_data->frames_left;
    state_data->vel_z_step = (s32)((u32)(state_data->target_vel_z - rec->vel_z) << 0x10) / (s16)state_data->frames_left;
    a = (state_data->target_yaw - rec->f56) & 0xFFF;
    if (a >= 0x801) {
        a -= 0x1000;
    }
    if (a < -0x800) {
        a = 0x1000 - a;
    }
    state_data->yaw_step = (s32)((u32)a << 0x10) / (s16)state_data->frames_left;
}

/* Only when f00 mask 0x01 is set: copies pos to sub+0x38 and to sub+0x30, lowers the y of
 * sub+0x38 by 0x280, then Nearobj_append_single(sub+0x30, 0x100, 0, 0, f01, rec+0xBC, 0x02000000, 0, 0)
 * and Nearobj_append_single(sub+0x38, 0x60, 0, 0, f01, rec+0xC4, 0x02000000, 0, 0). */
void Stg_actor_queue_near_pair(StgRec *rec, s32 *sub_words) {
    u8 *sub = (u8 *)sub_words;

    if (rec->f00 & 1) {
        *(StgPos *)(sub + 0x38) = *(StgPos *)((u8 *)rec + 0x14); /* PS1-layout: pos at +0x14 */
        *(StgPos *)(sub + 0x30) = *(StgPos *)(sub + 0x38); /* PS1-layout */
        ((StgPos *)(sub + 0x38))->y -= 0x280;
        Nearobj_append_single(sub + 0x30 /* PS1-layout */, 0x100, 0, 0, rec->f01, (u8 *)rec + 0xBC, 0x02000000, 0, 0); /* PS1-layout */
        Nearobj_append_single(sub + 0x38 /* PS1-layout */, 0x60, 0, 0, rec->f01, (u8 *)rec + 0xC4, 0x02000000, 0, 0); /* PS1-layout */
    }
}

typedef void StgFnS16(StgRec *, s16 *);
extern u32 St0b_hover_bob_state_handlers[];

/* Per-frame step of the hovering object (slot 3 of the variant table St0b_bob_variant_frame_updates, run on f03): it bobs
 * by up to 5 units around its base height over 64 frames. Loads scale from St0b_shared_actor_scale; pos2, fix2,
 * rot2 = pos, fix, rot; calls St0b_hover_bob_state_handlers[f08](rec, bob). Then with bob's halfwords h[0] (counter) and
 * h[1] (base y): pos.y = h[1] +
 * ((D_800BBCF8[h[0] & 0x3F] * 5) >> 12), h[0]++, fix.x, fix.y, fix.z = pos.x, pos.y, pos.z <<
 * 16; RotMatrixYXZ(rot at +0x54 -> matrix at +0x8C); ScaleMatrix(matrix, scale); pos copied to
 * +0xAC; Hit_queue_test(rec, 1, -1, 0). */
void Stg_hover_bob_frame_update(StgRec *rec, s32 *bob) {
    StgPos32 scale;

    scale = *(StgPos32 *)St0b_shared_actor_scale;
    ((StgMove *)rec)->pos2 = ((StgMove *)rec)->pos;
    ((StgMove *)rec)->fix2 = ((StgMove *)rec)->fix;
    ((StgMove *)rec)->rot2 = ((StgMove *)rec)->rot;
    PS1_FN(StgFnS16, St0b_hover_bob_state_handlers[rec->f08])(rec, (s16 *)bob);
    /* PS1-layout: bob's halfwords at +0 and +2 are the counter and base height */
    ((StgMove *)rec)->pos.y = ((u16 *)bob)[1] + ((D_800BBCF8[((u16 *)bob)[0] & 0x3F] * 5) >> 12);
    ((u16 *)bob)[0] = ((u16 *)bob)[0] + 1;
    ((StgMove *)rec)->fix.x = (u32)((StgMove *)rec)->pos.x << 0x10;
    ((StgMove *)rec)->fix.y = (u32)((StgMove *)rec)->pos.y << 0x10;
    ((StgMove *)rec)->fix.z = (u32)((StgMove *)rec)->pos.z << 0x10;
    RotMatrixYXZ((SVECTOR *)((u8 *)rec + 0x54) /* PS1-layout: rotation */, (MATRIX *)((u8 *)rec + 0x8C) /* PS1-layout: matrix */);
    ScaleMatrix((MATRIX *)((u8 *)rec + 0x8C) /* PS1-layout: matrix */, (VECTOR *)&scale);
    *(StgPos *)((u8 *)rec + 0xAC) = ((StgMove *)rec)->pos; /* PS1-layout */
    Hit_queue_test((u8 *)rec, 1, -1, 0);
}

extern u8 St0b_hover_bob_reach_box[];

/* f00 |= 6; Table_lookup_entry_alt(rec, 0) when Game_stage[0] == STAGE_BOAT_SHOP, else Table_lookup_entry_stage(rec, NULL); fB4
 * = 0x808080; f10 = the address of St0b_hover_bob_reach_box; f0C = 0, f0E = 1; state_data[0] = 0, state_data[1] = pos.y;
 * f44, f46, f48 = 0; f09 = 0; f08++. */
void Stg_hover_bob_init(StgRec *rec, s16 *state_data) {
    rec->f00 |= 6;
    if (Game_stage[0] == STAGE_BOAT_SHOP) {
        Table_lookup_entry_alt((u8 *)rec, 0);
    } else {
        Table_lookup_entry_stage((u8 *)rec, NULL);
    }
    rec->fB4 = 0x808080;
    rec->f10 = (s32)PS1_A(&St0b_hover_bob_reach_box);
    rec->f0C = 0;
    rec->f0E = 1;
    state_data[0] = 0;
    state_data[1] = rec->pos.y;
    rec->vel_x = 0;
    rec->vel_y = 0;
    rec->vel_z = 0;
    rec->f09 = 0;
    rec->f08++;
}

INCLUDE_RODATA("asm/us/ovl/st0b/nonmatchings/effects_and_shots", St0b_lake_sway_base_heights);

INCLUDE_RODATA("asm/us/ovl/st0b/nonmatchings/effects_and_shots", St0b_shared_actor_scale);

void Contact_clear_carry_links(s32 object_addr);
void Sce_flag_set(u32);
extern s32 St0b_stage_exit_message_ids[5];
extern s32 St0b_stage_exit_set_flags[5];
extern s32 St0b_stage_exit_entries[5];
extern s32 St0b_stage_exit_test_flags[5];

/* Steps on f09, with a1 = St0b_stage_exit_message_ids[f0D], s1 = St0b_stage_exit_set_flags[f0D], a0 = St0b_stage_exit_test_flags[f0D]
 * (0x7FFFFFFF means none). 0: when Player_work.f184 is this record, f184 = 0, mask 0x40 set in
 * the player's fBD, f09++. 1: Moji_start_stage_message(0, a1) when a1 is set; f09++. 2: when a1 is set, waits while
 * D_80098A58 has mask 0x08000000; then when a0 is set, Sce_flag_test(a0) nonzero gives
 * Fade_start_task(0xA), f09 = 3, otherwise f0E = 0, f09 = 4; with a0 not set, f09 = 4 (the a1 not
 * set case does the same test with a0 != a1). 3: waits while Fade_timer != 0, then f09++. 4:
 * clears mask 0x40 in the player's fBD, f09++. 5: Sce_flag_set(s1) when s1 is set and (a0 is
 * not set or Sce_flag_test(a0) != 0); when (s8)f0E == 1: with an entry col = St0b_stage_exit_entries[f0D]
 * that is set, copies its halfwords at +0, +2, +4, +6 to D_800C3560, D_800C3562, D_800C3564,
 * D_800C356A and its bytes at +8, +9, +0xA to D_800C356C, Stage_request_stage, Stage_request_entry, sets
 * D_800C356D = 0, D_800C3571 = 0xFF, D_800C3570 = 0xFF (f0D == 4) or 2; then Contact_clear_carry_links(rec)
 * and Pool_defer_class60_free(rec); otherwise f0E = 1, f09 = 0. */
/* A stage exit taken when the player binds to this record (named m7-stgapply43 r1; the owning actor is still unidentified): the
 * entry it copies is the stage request (Stage_request_stage stage, Stage_request_entry entry), not a camera setup as earlier comments said. */
void Stg_step_stage_exit_when_bound(StgRec *rec, s16 *unused) {
    PL_WORK *player = (PL_WORK *)Player_work;
    s32 event_id = St0b_stage_exit_message_ids[rec->f0D];
    s32 sequence_id = St0b_stage_exit_set_flags[rec->f0D];
    u32 flag_id = St0b_stage_exit_test_flags[rec->f0D];

    switch (rec->f09) {
    case 0:
        if (player->f184 == PS1_A(rec)) {
            player->f184 = 0;
            player->fBD |= 0x40;
            rec->f09++;
        }
        return;
    case 1:
        if (event_id != 0x7FFFFFFF) {
            Moji_start_stage_message(0, event_id);
        }
        rec->f09++;
        return;
    case 2:
        if (event_id != 0x7FFFFFFF) {
            if (D_80098A58 & 0x08000000) {
                return;
            }
            if (flag_id != 0x7FFFFFFF) {
                if (Sce_flag_test(flag_id) != 0) {
                    Fade_start_task(0xA);
                    rec->f09 = 3;
                    return;
                }
                rec->f0E = 0;
                rec->f09 = 4;
                return;
            }
            rec->f09 = 4;
            return;
        }
        if (flag_id != event_id) {
            if (Sce_flag_test(flag_id) != 0) {
                Fade_start_task(0xA);
                rec->f09 = 3;
                return;
            }
            rec->f0E = 0;
            rec->f09 = 4;
            return;
        }
        rec->f09 = 4;
        return;
    case 3:
        if (Fade_timer != 0) {
            return;
        }
        rec->f09++;
        return;
    case 4:
        player->fBD &= 0xBF;
        rec->f09++;
        return;
    case 5:
        if ((sequence_id != 0x7FFFFFFF) && ((flag_id == 0x7FFFFFFF) || (Sce_flag_test(flag_id) != 0))) {
            Sce_flag_set(sequence_id);
        }
        if (*(s8 *)&rec->f0E == 1) {
            u32 exit_address = St0b_stage_exit_entries[rec->f0D];
            if (exit_address != 0x7FFFFFFF) {
                u8 *exit_entry = PS1_P(u8, exit_address); /* the stage exit entry (PS1-layout): s16 x, y, z and a fourth halfword at 0..6, then bytes mode, stage, entry at 8, 9, 0xA */
                D_800C356C = exit_entry[8]; /* PS1-layout */
                Stage_request_stage = exit_entry[9]; /* PS1-layout */
                Stage_request_entry = exit_entry[0xA]; /* PS1-layout */
                D_800C3560 = *(u16 *)exit_entry; /* PS1-layout */
                D_800C3562 = *(u16 *)(exit_entry + 2); /* PS1-layout */
                D_800C3564 = *(u16 *)(exit_entry + 4); /* PS1-layout */
                /* Carry Q1 (user 2026-11-11): exit_entry may alias the stage request globals. The asm
                 * loads exit_entry+6 before D_800C356D/D_800C3571; a later load cannot move above them. */
                D_800C356A = *(u16 *)(exit_entry + 6); /* PS1-layout */
                D_800C356D = 0;
                D_800C3571 = 0xFF;
                if (rec->f0D == 4) {
                    D_800C3570 = 0xFF;
                } else {
                    D_800C3570 = 2;
                }
            }
            Contact_clear_carry_links(PS1_A(rec));
            Pool_defer_class60_free((u8 *)rec);
            return;
        }
        rec->f0E = 1;
        rec->f09 = 0;
        return;
    default:
        return;
    }
}

typedef struct {
    u8 b[8];
} Bytes8; /* unaligned-capable 8-byte copy unit */
extern u32 St0b_bob_no_hit_state_handlers[];
/* The same function as st0d's Stg_bob_frame_update_no_hit (identical asm: tools/families.py). */
/* Saves the transform, dispatches St0b_bob_no_hit_state_handlers[f08] with the supplied data,
 * then builds and scales the rotation matrix at +0x8C and copies position
 * to +0xAC. The actor identity and handler data are unknown. */
void Stg_bob_frame_update_no_hit(StgRec *rec, s32 *handler_data) {
    StgMove *motion = (StgMove *)rec;
    VECTOR scale;
    MATRIX *rotation;

    scale = *(VECTOR *)St0b_shared_actor_scale; /* the unit declares the constant as s32[4] */
    *(Bytes8 *)&motion->pos2 = *(Bytes8 *)&motion->pos;
    motion->fix2 = motion->fix;
    *(Bytes8 *)&motion->rot2 = *(Bytes8 *)&motion->rot;
    PS1_FN(StgFn2, St0b_bob_no_hit_state_handlers[rec->f08])(rec, handler_data);
    rotation = (MATRIX *)((u8 *)rec + 0x8C); /* PS1-layout */
    RotMatrixYXZ((SVECTOR *)&motion->rot, rotation);
    ScaleMatrix(rotation, &scale);
    *(Bytes8 *)((u8 *)rec + 0xAC) = *(Bytes8 *)((u8 *)rec + 0x14); /* PS1-layout */
}

/* With state_data's halfwords h[0] (counter) and h[1] (base y): when f0C == 0, pos.y = h[1] +
 * ((D_800BBCF8[h[0] & 0x3F] * 5) >> 12) and h[0]++; otherwise pos.y = h[1]. Then fix.x, fix.y,
 * fix.z = pos.x, pos.y, pos.z << 16. */
void Stg_bob_hover_or_hold(StgRec *rec, s32 *state_data) {
    /* typed like its table (StgFn2); the record's first two halfwords are used */
    if (((StgRec *)rec)->f0C == 0) {
        ((StgMove *)rec)->pos.y = ((u16 *)state_data)[1] + ((D_800BBCF8[((u16 *)state_data)[0] & 0x3F] * 5) >> 12);
        ((u16 *)state_data)[0] = ((u16 *)state_data)[0] + 1;
    } else {
        ((StgMove *)rec)->pos.y = ((u16 *)state_data)[1];
    }
    ((StgMove *)rec)->fix.x = (u32) ((StgMove *)rec)->pos.x << 0x10;
    ((StgMove *)rec)->fix.y = (u32) ((StgMove *)rec)->pos.y << 0x10;
    ((StgMove *)rec)->fix.z = (u32) ((StgMove *)rec)->pos.z << 0x10;
}

void St0b_check_homing_trail_release(StgRec *rec);
void St0b_register_homing_trail_near(StgRec *);
extern u32 St0b_homing_trail_handlers[];

/* ObjCallR handler (objhdr.h): no result. */
void St0b_homing_trail_obj_call(ObjHdr *h) {
    if (((StgRec *)h)->f08 != 0) {
        St0b_check_homing_trail_release((StgRec *)h);
    }
    PS1_FN(StgFn, St0b_homing_trail_handlers[((StgRec *)h)->f08])((StgRec *)h);
    St0b_register_homing_trail_near((StgRec *)h);
}

extern u8 St0b_homing_trail_collision_bounds[0xC];
typedef struct { u8 u, v; } StgUvPair; /* a texture-page (u, v) corner */
STATIC_ASSERT(sizeof(StgUvPair) == 2, stguvpair_size);
extern StgUvPair St0b_homing_trail_uvs[]; /* (u, v) pairs; splat labels the v of entry 0 as D_8011BC4D */

/* The homing trail's five saved positions at +0xCC (PS1-layout, partial view; m7-subrec18): 8-byte positions, newest first, each
 * frame shifted one slot down. Readers: St0b_init_homing_trail (fills trail[0..4] from the spawn position) and St0b_step_homing_trail. */
typedef struct {
    u8 pad00[0xCC];
    StgPos trail[5]; /* 0xCC */
} St0bHomingTrailRec;
PS1_LAYOUT(St0bHomingTrailRec, 0xF4);

/* Initializes the trail texture and head pose, fills all five saved positions from the spawn
 * position, and starts the initial motion and 180-tick lifetime. */
void St0b_init_homing_trail(StgRec *rec) {
    /* unused frame slot shared with the sibling function St0b_check_homing_trail_release (in this unit; both run under St0b_homing_trail_obj_call, this one
     * through St0b_homing_trail_handlers): the same 40 B frame, registers saved at sp+32/36, unused local area sp+16..31 */
    s32 pad[4]; /* unused: the original frame is 16 bytes larger */
    StgPosUV *trail_head = (StgPosUV *)((u8 *)rec + 0x90); /* PS1-layout */

    rec->f78 = PS1_A(St0b_homing_trail_collision_bounds);
    rec->f88 = 0x3DC8002A; /* store order f88, f8C kept for the match */
    rec->f8C = 0x2E808080;
    rec->f00 |= 2;
    rec->f1C = (u32)(s32)rec->pos.x << 0x10; /* matching form: pos.x read twice (a cached local: 32 differing lines, 520 -> 516 B) */
    rec->fC4 = 0;
    STG_SET_HALF_BYTE_BYTE(rec->fC8, rec->fCA, rec->fCB, 0, 0, 0);
    trail_head->y = rec->pos.y; /* matching form: pos.y read twice (a cached local: 15 differing lines, 520 -> 516 B) */
    trail_head->z = rec->pos.z; /* matching form: pos.z read twice (a cached local: 20 differing lines, 520 -> 516 B) */
    rec->f20 = (u32)(s32)rec->pos.y << 0x10;
    rec->f24 = (u32)(s32)rec->pos.z << 0x10;
    trail_head->x = rec->pos.x;
    ((StgMove *)rec)->fix2 = ((StgMove *)rec)->fix;
    ((StgMove *)rec)->pos2 = ((StgMove *)rec)->pos;
    /* trail of position copies, each from the previous one */
    ((St0bHomingTrailRec *)rec)->trail[0] = rec->pos;
    ((St0bHomingTrailRec *)rec)->trail[1] = ((St0bHomingTrailRec *)rec)->trail[0];
    ((St0bHomingTrailRec *)rec)->trail[2] = ((St0bHomingTrailRec *)rec)->trail[1];
    ((St0bHomingTrailRec *)rec)->trail[3] = ((St0bHomingTrailRec *)rec)->trail[2];
    ((St0bHomingTrailRec *)rec)->trail[4] = ((St0bHomingTrailRec *)rec)->trail[3];
    trail_head->u = St0b_homing_trail_uvs[0].u;
    trail_head->v = St0b_homing_trail_uvs[0].v;
    *(u16 *)&rec->f98 = 0x64; /* PS1-layout */
    rec->vel_x = (u32)(-rsin(rec->f56) * 5) >> 1;
    rec->vel_y = 0;
    rec->vel_z = (u32)(-rcos(rec->f56) * 5) >> 1;
    rec->accel_x = 0;
    rec->accel_y = 0;
    rec->f50 = 0;
    rec->state = 0;
    rec->f0B = 0xB4;
    rec->f7C = 0;
    rec->f08 += 1;
    St0b_register_homing_trail_near(rec);
}

void St0b_draw_homing_trail_quads(StgRec *);
extern u8 D_800B5558[];
void St0b_spawn_trail_burst(StgRec *actor);

/* Shifts the five saved positions, moves the trail object and turns it toward the target. Updates
 * the trail geometry until the lifetime expires, then bursts and releases the object. */
void St0b_step_homing_trail(StgRec *rec) {
    ((St0bHomingTrailRec *)rec)->trail[4] = ((St0bHomingTrailRec *)rec)->trail[3];
    ((St0bHomingTrailRec *)rec)->trail[3] = ((St0bHomingTrailRec *)rec)->trail[2];
    ((St0bHomingTrailRec *)rec)->trail[2] = ((St0bHomingTrailRec *)rec)->trail[1];
    ((St0bHomingTrailRec *)rec)->trail[1] = ((St0bHomingTrailRec *)rec)->trail[0];
    ((St0bHomingTrailRec *)rec)->trail[0] = rec->pos;
    rec->f1C += (u32)(s32)rec->vel_x << 8;
    rec->f20 += (u32)(s32)rec->vel_y << 8;
    rec->f24 += (u32)(s32)rec->vel_z << 8;
    rec->pos.x = ((StgRecPosHalves *)rec)->f1C_hi; /* PS1-layout: the upper half of the 16.16 x */
    ((St0bSpriteRec *)rec)->sprite_x = rec->pos.x;
    rec->pos.y = ((StgRecPosHalves *)rec)->f20_hi; /* PS1-layout */
    ((St0bSpriteRec *)rec)->sprite_y = rec->pos.y;
    rec->pos.z = ((StgRecPosHalves *)rec)->f24_hi; /* PS1-layout */
    ((St0bSpriteRec *)rec)->sprite_z = rec->pos.z;
    rec->f56 = rec->f56 + Bearing_step_yaw((SVECTOR *)&rec->pos, (SVECTOR *)D_800B5558, rec->f56 & 0xFFF, 0x40);
    rec->vel_x = (u32)(-rsin(rec->f56) * 5) >> 1;
    rec->vel_y = 0;
    rec->vel_z = (u32)(-rcos(rec->f56) * 5) >> 1;
    rec->f0B -= 1;
    if (rec->f0B == 0) {
        St0b_spawn_trail_burst(rec);
        Pool_defer_class60_free((u8 *)rec);
        return;
    }
    if (rec->f0B < 0x9D) {
        rec->state += 1;
        if (rec->state >= 0xA) {
            rec->state = 0;
            Sound_queue_command_at(0x14B, &rec->pos);
        }
    }
    St0b_draw_homing_trail_quads(rec);
}

s32 Map_probe_floor(u8 *, s32 *, s32, u32);

/* When any of: fC4 has any of mask 0x1A000000, Map_probe_floor(&pos, 0, 0, 0xFFFF) < -0x10, f7C !=
 * 0, (u32)f80 <= 0xFFFF: St0b_spawn_trail_burst(rec), Pool_defer_class60_free(rec), return. Otherwise fix2 = fix
 * and pos2 = pos. */
void St0b_check_homing_trail_release(StgRec *rec) {
    /* unused frame slot shared with the sibling functions Stg_throwable_launch, Stg_throwable_break, Stg_throwable_draw_still (in this unit): the same 40 B frame, registers saved at sp+32/36, unused local area sp+16..31 */
    s32 frame_pad[4]; /* unused: the original's frame has these 16 bytes */

    if ((rec->fC4 & 0x1A000000) || (Map_probe_floor((u8 *)&((StgMove *)rec)->pos, 0, 0, 0xFFFF) < -0x10) || (rec->f7C != 0) ||
        ((u32)rec->f80 <= 0xFFFFU)) {
        St0b_spawn_trail_burst(rec);
        Pool_defer_class60_free((u8 *)rec);
        return;
    }
    ((StgMove *)rec)->fix2 = ((StgMove *)rec)->fix;
    ((StgMove *)rec)->pos2 = ((StgMove *)rec)->pos;
}

extern u32 Stage_class_60_kind_table;

/* Nearobj_append_single(&pos, 0x64, 0, 0x8000, f01, rec + 0xC4, (f09 of the record at Stage_class_60_kind_table[f02]) |
 * 0x04000000, 0, 0). */
void St0b_register_homing_trail_near(StgRec *rec) {
    Nearobj_append_single((u8 *)&rec->pos, 0x64, 0, 0x8000, rec->f01, (u8 *)rec + 0xC4 /* PS1-layout */,
                  PS1_P(StgRec, PS1_P(u32, Stage_class_60_kind_table)[rec->f02])->f09 | 0x04000000, 0, 0);
}

void Stg_fx_spawn_radial_burst(s32, s32, s32, StgPos *);

/* Called when either trail update releases the actor. Places the two kind-5 effect variants at
 * the actor's position when their slots are available, then requests an eight-part radial burst. */
void St0b_spawn_trail_burst(StgRec *actor) {
    StgFx *fx;

    fx = (StgFx *)Pool_take_small_effect();
    if (fx != NULL) {
        fx->flag = 5;
        fx->kind = 0x10;
        fx->f3 = 0;
        fx->f0C = 0;
        fx->pos = ((StgMove *)actor)->pos;
    }
    fx = (StgFx *)Pool_take_small_effect();
    if (fx != NULL) {
        fx->flag = 5;
        fx->kind = 0x10;
        fx->f3 = 1;
        fx->f0C = 0;
        fx->pos = ((StgMove *)actor)->pos;
    }
    Stg_fx_spawn_radial_burst(1, 0, 8, &((StgMove *)actor)->pos);
}

typedef struct { u32 xy0, xy1; } StgQuadSource;
PS1_LAYOUT(StgQuadSource, 8);
typedef StgQuadSource StgQuadSources[5];
PS1_LAYOUT(StgQuadSources, 0x28);

/* Allocates five textured-quad packets, copying the five sources at obj + 0xCC
 * and using coordinate-table entries 1..5 from St0b_homing_trail_uvs (entry 0 is the trail head's,
 * set by St0b_init_homing_trail). Called once per frame at the end of St0b_step_homing_trail:
 * the homing shot's trail segments. The table keeps its address name. */
void St0b_draw_homing_trail_quads(StgRec *obj) {
    u32 *packet;
    s32 count;
    s32 entry_index;
    u32 u;
    u32 v;
    u32 right_u;
    u32 bottom_v;
    for (count = 0; count < 5; count++) {
        entry_index = count + 1;
        u = St0b_homing_trail_uvs[entry_index].u;
        v = St0b_homing_trail_uvs[entry_index].v;
        PC_HOOK(key_part, count);
        packet = (u32 *)Effect_take_sprite_primitive();
        packet[1] = 0x2E808080;
        packet[2] = (*(StgQuadSources *)((u8 *)obj + 0xCC))[count].xy0; /* PS1-layout: five two-word entries from record offset 0xCC, stride 8 */
        /* Independent source reads and packet stores (11-01/11-02 rulings). */
        packet[4] = (*(StgQuadSources *)((u8 *)obj + 0xCC))[count].xy1; /* PS1-layout */
        packet[3] = ((v << 8) | 0x3DC80000) | u;
        right_u = u + 0x1F;
        bottom_v = (v + 0x1F) << 8;
        packet[5] = ((v << 8) | 0x2A0000) | right_u;
        packet[7] = bottom_v | u;
        packet[9] = bottom_v | right_u;
        packet[6] = 0x64;
    }
}

/* The unsigned halfword at +0x24 of the particle and sprite-effect records (PS1-layout, partial view; m7-subrec18; StgFx has an s16
 * there): it grows each frame while the effect fades. Readers (lhu, add, sh): Stg_particle_fade_step, Stg_sprite_fx_fade_grow and
 * Stg_sprite_fx_fade_spread. The colour word at +0x18 in the same functions is StgFx's f18. */
typedef struct {
    u8 pad00[0x24];
    u16 f24; /* 0x24 */
} St0bFxGrow;
PS1_LAYOUT(St0bFxGrow, 0x26);

/* f0D-- (s8); when f0D is 0 or the record at f2C (the parent) has f08 == 2: f0D = 0, f08++. Then
 * the word at +0x18 = c + (c << 8) + (c << 16) + 0x2E000000 with c = f0D; the halfword at +0x24
 * += (s8)f0F; the halfword at +0x1E += f28. */
void Stg_particle_fade_step(StgRec *rec) {
    StgRec *parent = PS1_P(StgRec, rec->f2C);
    s32 c;

    rec->f0D--;
    if (rec->f0D == 0 || parent->f08 == 2) {
        rec->f0D = 0;
        rec->f08++;
    }
    c = rec->f0D;
    ((StgFx *)rec)->f18 = c + ((u32)c << 8) + ((u32)c << 16) + 0x2E000000;
    /* (s8) kept: without it 5 differing lines (140 -> 132 B) (formlint) */
    ((St0bFxGrow *)rec)->f24 += (s8)rec->f0F;
    *(u16 *)((u8 *)rec + 0x1E) += rec->f28;
}

/* f00 |= 2; f08++; calls Stg_particle_fade_step(rec). */
void Stg_particle_start(StgRec *rec) {
    rec->f00 |= 2;
    rec->f08++;
    Stg_particle_fade_step(rec);
}

/* Hands the record `rec` back to the 0x48-byte record pool at Pool_class80_records: one call of Pool_release_small_effect, which marks its slot for deferred release (a pending bit, masked by the in-use word) and clears its first byte; Pool_flush_pending_frees frees the slot later. */
void St0b_defer_record_48_free_34D0(StgRec *rec) {
    Pool_release_small_effect((u8 *)rec);
}

extern u32 St0b_particle_handlers[];

/* Dispatch by f08 through St0b_particle_handlers.
 * The handlers initialize the particle, fade it and defer release. */
void Stg_dispatch_fading_particle_state(StgRec *obj) {
    PS1_FN(StgFn, St0b_particle_handlers[obj->f08])(obj);
}

/* f0B is incremented on every call; when it reaches 8, a Pool_take_small_effect() record p (when non-
 * NULL) is filled and the rest runs. p: byte 0 = 1, byte 3 = 1, byte 6 = f06, byte 0xC = 0, byte
 * 0xD = (rand() & 7) * 2 + 0x40, the halfwords at +0x1C and +0x20 = this record's plus (rand() &
 * 0xF), the halfword at +0x1E copied, the word at +0x14 = 0x3D48004E, byte 0x22 = (rand() & 3) *
 * 0x20 + 0x20, byte 0x23 = 0, the halfword at +0x24 = (s8)f0E, byte 0xF = f0F, the word at +0x28
 * = f28, the word at +0x2C = this record's address. Then Stg_dispatch_fading_particle_state(p) is called once for
 * each count in the halfword at +0x26, that halfword is cleared, and f0B = rand() & 3. */
void Stg_particle_emitter_step(StgRec *rec) {
    u8 *p;
    s32 i;
    s32 r;

    if (++rec->f0B == 8) {
        p = Pool_take_small_effect();
        if (p != NULL) {
            p[0] = 1;
            p[3] = 1;
            p[6] = rec->f06;
            p[0xC] = 0;
            p[0xD] = (rand() & 7) * 2 + 0x40;
            *(u16 *)(p + 0x1C) = ((StgRecPosHalves *)rec)->f1C_lo + (rand() & 0xF); /* PS1-layout */
            *(u16 *)(p + 0x1E) = *(u16 *)((u8 *)rec + 0x1E);
            r = rand() & 0xF;
            *(u16 *)(p + 0x20) = ((StgRecPosHalves *)rec)->f20_lo + r; /* PS1-layout */
            *(u32 *)(p + 0x14) = 0x3D48004E;
            p[0x22] = (rand() & 3) * 0x20 + 0x20;
            p[0x23] = 0;
            *(u16 *)(p + 0x24) = (s8)rec->f0E;
            p[0xF] = rec->f0F;
            *(u32 *)(p + 0x28) = rec->f28;
            *(u32 *)(p + 0x2C) = PS1_A(rec);
            for (i = 0; i < *(u16 *)((u8 *)rec + 0x26); i++) { /* PS1-layout */
                Stg_dispatch_fading_particle_state((StgRec *)p);
            }
            *(u16 *)((u8 *)rec + 0x26) = 0; /* PS1-layout */
            rec->f0B = rand() & 3;
        }
    }
}

/* An object-loop handler (St0b_effect_kind_handlers[0], slot 0x64): main calls it through ObjCall; the slot is viewed as a StgRec. */
void Stg_particle_emitter_run(ObjHdr *h) {
    if (((StgRec *)h)->f03 == 1) {
        Stg_dispatch_fading_particle_state((StgRec *)h);
        return;
    }
    if (((StgRec *)h)->f08 != 2) {
        Stg_particle_emitter_step((StgRec *)h);
        return;
    }
    Pool_release_small_effect((u8 *)h);
}

/* Returns a Pool_take_small_effect() record p (NULL if none). When non-NULL: byte 0 = 1, bytes 2, 3, 0xC
 * = 0, byte 0xE = a, byte 0xF = b, the halfwords at +0x1C, +0x1E, +0x20 = pos[0..2], the
 * halfword at +0x26 = n, mask 0x20 of byte 6 set when flag != 0 and cleared otherwise, the word
 * at +0x28 = w; then Stg_particle_emitter_step(p) is called n times. */
u8 *Stg_particle_emitter_spawn_warmed(u16 *pos, u8 a, u8 b, s16 n, u32 w, u8 flag) {
    u8 *p = Pool_take_small_effect();
    s32 i;

    if (p != NULL) {
        p[0] = 1;
        p[2] = 0;
        p[3] = 0;
        p[0xC] = 0;
        p[0xE] = a;
        p[0xF] = b;
        *(u16 *)(p + 0x1C) = pos[0]; /* PS1-layout */
        *(u16 *)(p + 0x1E) = pos[1];
        *(u16 *)(p + 0x20) = pos[2];
        *(u16 *)(p + 0x26) = n;
        if (flag != 0) {
            p[6] |= 0x20;
        } else {
            p[6] &= 0xDF;
        }
        *(u32 *)(p + 0x28) = w;
        for (i = 0; i < n; i++) {
            Stg_particle_emitter_step((StgRec *)p);
        }
    }
    return p;
}

extern u32 St0b_colour_pulse_fx_handlers[];
extern u32 St0b_colour_pulse_source_handlers[];

/* Calls St0b_colour_pulse_source_handlers[f03](rec) when f0D == 0, else St0b_colour_pulse_fx_handlers[f08](rec). */
void StgFx_dispatch_source_or_child(ObjHdr *h) {
    StgRec *rec = (StgRec *)h;
    u32 fn;

    if (rec->f0D == 0) {
        fn = St0b_colour_pulse_source_handlers[rec->f03];
    } else {
        fn = St0b_colour_pulse_fx_handlers[rec->f08];
    }
    PS1_FN(StgFn, fn)(rec);
}

/* When (f0B & 0xF) == 0: a Pool_take_small_effect() record n (not NULL-checked): kind = 3, f2 and f0C =
 * a.f0C, f3 and f0E, f1C, f1E, f20 copied, f0D = 1, f14 = 0x3D48000E when (s8)f0E == 7 else
 * 0x3D48002E, f18 = 0x2E000000, f22 = 0xA0, f23 = 0x60, f24 = 0x10, f0B = 0x4E when f3 == 0 else
 * 0xF0. Then, for every call, Pool_release_small_effect(rec) when f0B >= 0x10, and f0B++. */
void Stg_colour_pulse_emit_step(StgRec *rec) {
    StgFx *a = (StgFx *)rec;
    StgFx *n;

    if (!(a->f0B & 0xF)) {
        n = (StgFx *)Pool_take_small_effect();
        n->flag = 3;
        /* a->f0C re-read at each use: a local copy gives 7 differing lines (292 -> 284 B) (formlint) */
        n->kind = a->f0C;
        n->f3 = a->f3;
        n->f0C = a->f0C;
        n->f0D = 1;
        n->f0E = a->f0E;
        n->f1C = a->f1C;
        n->f1E = a->f1E;
        n->f20 = a->f20;
        if ((s8)n->f0E == 7) {
            n->f14 = 0x3D48000E;
        } else {
            n->f14 = 0x3D48002E;
        }
        n->f18 = 0x2E000000;
        n->f22 = 0xA0;
        n->f23 = 0x60;
        n->f24 = 0x10;
        if (n->f3 == 0) {
            n->f0B = 0x4E;
        } else {
            n->f0B = 0xF0;
        }
    }
    if (a->f0B >= 0x10) {
        Pool_release_small_effect((u8 *)a);
    }
    a->f0B++;
}

extern s32 St0b_colour_pulse_steps[];

/* Moves the word at +0x18 (pos.z) by St0b_colour_pulse_steps[(s8)f0E] times a factor, by f03. 0: f0B < 0x3F:
 * minus 4 times it when f0B < 0x21, nothing between; f0B >= 0x3F: plus 8 times it. 1: plus 8
 * times it when f0B >= 0xE1. Then f0B--, and f08++ when f0B reaches 0. */
void Stg_colour_pulse_step(StgRec *rec) {
    u32 left;

    switch (rec->f03) {
    case 0:
        /* rec->f0B re-read at each use: a local copy gives 22 differing lines (212 -> 188 B) (formlint) */
        if (rec->f0B < 0x3F) {
            if (rec->f0B < 0x21) {
                /* rec->f0E re-read at each use: a local copy gives 13 differing lines (212 -> 200 B) (formlint) */
                *(s32 *)&rec->pos.z -= St0b_colour_pulse_steps[(s8)rec->f0E] * 4; /* PS1-layout */
            }
        } else {
            *(s32 *)&rec->pos.z += St0b_colour_pulse_steps[(s8)rec->f0E] * 8; /* PS1-layout */
        }
        break;
    case 1:
        if (rec->f0B >= 0xE1) {
            *(s32 *)&rec->pos.z += St0b_colour_pulse_steps[(s8)rec->f0E] * 8; /* PS1-layout */
        }
        break;
    }
    left = rec->f0B - 1;
    rec->f0B = left;
    if (!(left & 0xFF)) {
        rec->f08 = rec->f08 + 1;
    }
}

/* Hands the record `rec` back to the 0x48-byte record pool at Pool_class80_records: one call of Pool_release_small_effect, which marks its slot for deferred release (a pending bit, masked by the in-use word) and clears its first byte; Pool_flush_pending_frees frees the slot later. */
void St0b_defer_record_48_free_3A40(StgRec *rec) {
    Pool_release_small_effect((u8 *)rec);
}

extern u32 St0b_puff_emitters[];
extern u32 St0b_puff_particles[];

/* Calls St0b_puff_emitters[f03](rec) when f0D == 0, else St0b_puff_particles[f03](rec).
 * The puff effect's step: emitter types (Stg_puff_emit_*) while f0D is 0, particle types (Stg_puff_particle_*) after. */
void Stg_puff_fx_step(ObjHdr *h) {
    StgRec *rec = (StgRec *)h;
    u32 fn;

    if (rec->f0D == 0) {
        fn = St0b_puff_emitters[rec->f03]; /* NEEDED (formlint): `rec->f03` is read in each arm; caching it in one local gives 10 differing lines, size 108 -> 84 B */
    } else {
        fn = St0b_puff_particles[rec->f03];
    }
    PS1_FN(StgFn, fn)(rec);
}

/* The effect-record steps below are entries of the tables D_80137AB0/C0 (called as StgFn, taking a StgRec); the record is an effect record (StgFx). */
#define FX(r) ((StgFx *)(r))
/* Step of a short-lived spark effect record (called by the pool dispatcher Effect_step_stage_pool once a frame): every 4th count of its age (f09 below 7) it takes a free record
 * (Pool_take_small_effect) and copies its position words, colour (f0C) and owner bytes into it as a kind-3 trail record living 8 frames (f0E) with the fixed colour words
 * 0x3D48004E / 0x2E404040, a start brightness of 0x20 and a size of 1 or 2; the age advances by 0 or 1 a frame, and at 7 the record frees itself (Pool_release_small_effect).
 * The same function as st05's Stg_puff_emit_short (identical asm: tools/families.py). */
void Stg_puff_emit_short(StgRec *rec) {
    StgFx *child;
    u32 age = FX(rec)->f09; /* frames the record has lived (f09) */

    if (age < 7) {
        if ((age & 3) == 0) {
            child = (StgFx *)Pool_take_small_effect();
            if (child != NULL) {
                child->flag = 3;
                child->kind = FX(rec)->kind;
                child->f3 = FX(rec)->f3;
                child->f0C = FX(rec)->f0C;
                child->f0D = 1;
                child->f0E = 8;
                child->f20 = FX(rec)->f20;
                child->f1C = FX(rec)->f1C;
                child->f1E = FX(rec)->f1E;
                child->f14 = 0x3D48004E;
                child->f18 = 0x2E404040;
                child->f22 = 0x20;
                child->f23 = 0;
                child->f24 = (rand() & 1) + 1;
            }
        }
        FX(rec)->f09 += rand() & 1;
    } else {
        Pool_release_small_effect((u8 *)rec);
    }
}

/* The effect-record steps below are entries of the tables D_80137AB0/C0 (called as StgFn, taking a StgRec); the record is an effect record (StgFx). */
#define FX(r) ((StgFx *)(r))
/* A third spark step with a life count (f0E, a signed byte of frames left; an odd/even count picks the drift): while it is above 0, every 3rd count the brightness f22 (below 0x80) rises by 0x20;
 * the position words f1C and f20 each drift by a random 0 or 1, f1E falls by 1 or 2 (the count's parity) plus a random 0 or 1, and on an even count the size f24 grows by 1; the word f18 steps by -0x20202
 * and the count falls by 1. At 0 or below the record frees itself (Pool_release_small_effect).
 * The same function as st05's Stg_puff_particle_short (identical asm: tools/families.py). */
void Stg_puff_particle_short(StgRec *rec) {
    s8 life = FX(rec)->f0E; /* signed byte local: an s32 gives 300 B (9 differing lines) instead of 316 B */

    if (life > 0) {
        if (life % 3 == 0 && FX(rec)->f22 < 0x80) {
            FX(rec)->f22 += 0x20;
        }
        FX(rec)->f1C += rand() & 1;
        FX(rec)->f20 += rand() & 1;
        if ((FX(rec)->f0E & 1) == 0) {
            FX(rec)->f1E -= 2 + (rand() & 1);
        } else {
            FX(rec)->f1E -= 1 + (rand() & 1);
        }
        if ((FX(rec)->f0E & 1) == 0) {
            FX(rec)->f24 += 1;
        }
        FX(rec)->f18 += 0xFFFDFDFE;
        FX(rec)->f0E--;
    } else {
        Pool_release_small_effect((u8 *)rec);
    }
}

/* The same step with a longer life (age below 0x30, a trail record every 16th count): the new kind-3 record lives 0x10 frames, its position is the parent's plus a random
 * 0..3 on each axis, its size is 2 or 3, and the age advances by 0..3 a frame.
 * The same function as st05's Stg_puff_emit_long (identical asm: tools/families.py). */
void Stg_puff_emit_long(StgRec *rec) {
    StgFx *child;
    s32 r;
    u32 age = FX(rec)->f09; /* frames the record has lived (f09) */

    if (age < 0x30) {
        if ((age & 0xF) == 0) {
            child = (StgFx *)Pool_take_small_effect();
            if (child != NULL) {
                child->flag = 3;
                child->kind = FX(rec)->kind;
                child->f3 = FX(rec)->f3;
                child->f0C = FX(rec)->f0C;
                child->f0D = 1;
                child->f0E = 0x10;
                child->f20 = FX(rec)->f20 + (rand() & 3);
                child->f1C = FX(rec)->f1C + (rand() & 3);
                r = rand();
                child->f1E = FX(rec)->f1E + (r & 3);
                child->f14 = 0x3D48004E;
                child->f18 = 0x2E404040;
                child->f22 = 0x20;
                child->f23 = 0;
                child->f24 = (rand() & 1) + 2;
            }
        }
        FX(rec)->f09 += rand() & 3;
    } else {
        Pool_release_small_effect((u8 *)rec);
    }
}

/* The effect-record steps below are entries of the tables D_80137AB0/C0 (called as StgFn, taking a StgRec); the record is an effect record (StgFx). */
#define FX(r) ((StgFx *)(r))
/* Step of a kind-3 trail record: f0E is its remaining life in frames. While it is above 0, every frame the position words f1C and f20 drift by a random 0 or 1 and f1E falls by
 * 1 or 2 plus a random 0 or 1 (2 on even lives, 1 on odd); on every 6th life (life % 6 == 0) the brightness f22 first grows by 0x20 while it is below 0x80; the size f24 grows on
 * even lives, the colour word f18 goes darker by 0x20202 and the life counts down. At 0 the record frees itself (Pool_release_small_effect).
 * The same function as st05's Stg_puff_particle_long (identical asm: tools/families.py). */
void Stg_puff_particle_long(StgRec *rec) {
    s8 life = FX(rec)->f0E; /* signed byte: the sign test and the `% 6` narrow to a byte in the original (s32 gives 304 B) */

    if (life > 0) {
        if (life % 6 == 0 && FX(rec)->f22 < 0x80) {
            FX(rec)->f22 += 0x20;
        }
        FX(rec)->f1C += rand() & 1;
        FX(rec)->f20 += rand() & 1;
        if ((FX(rec)->f0E & 1) == 0) {
            FX(rec)->f1E += -2 - (rand() & 1);
        } else {
            FX(rec)->f1E += -1 - (rand() & 1);
        }
        if ((FX(rec)->f0E & 1) == 0) {
            FX(rec)->f24 += 1;
        }
        FX(rec)->f18 += -0x20202;
        FX(rec)->f0E--;
    } else {
        Pool_release_small_effect((u8 *)rec);
    }
}

/* Only when f0F == 1: when (f09 & 7) == 0 and a Pool_take_small_effect() record fx is non-NULL: kind = 3,
 * f2, f3, f0C copied, f0D = 1, f0E = 0x40 - (rand() & 0xF), f0F copied, f1C and f20 = the
 * record's minus (rand() & 0x7F), f1E copied, f14 = 0x3D48004E, f18 = 0x2E404040, f22 = 0x20,
 * f23 = 0, f24 = (rand() & 0x3F) + 0xDC. Then f09 += rand() & 3 (whenever f0F == 1). */
void Stg_puff_emit_continuous(StgRec *r) {
    StgFx *effect = (StgFx *)r;
    StgFx *fx;

    if (effect->f0F == 1) {
        if (!(effect->f09 & 7)) {
            fx = (StgFx *)Pool_take_small_effect();
            if (fx != NULL) {
                fx->flag = 3;
                fx->kind = effect->kind;
                fx->f3 = effect->f3;
                fx->f0C = effect->f0C; /* f0C copied before the f0D store: store order kept for the match */
                fx->f0D = 1;
                fx->f0E = 0x40 - (rand() & 0xF);
                fx->f0F = effect->f0F;
                fx->f1C = effect->f1C - (rand() & 0x7F);
                fx->f20 = effect->f20 - (rand() & 0x7F);
                fx->f1E = effect->f1E; /* f1E before f14/f18: store order kept for the match */
                fx->f14 = 0x3D48004E;
                fx->f18 = 0x2E404040;
                fx->f22 = 0x20;
                fx->f23 = 0;
                fx->f24 = (rand() & 0x3F) + 0xDC;
            }
        }
        effect->f09 += rand() & 3;
    }
}

/* The record Stg_puff_particle_fast steps (a falling debris piece: PS1-layout, 0x26 bytes seen): a life counter at 0xE, a word at 0x18 and four halfwords at 0x1C..0x24. */
typedef struct {
    u8 pad00[0x0E];
    s8 life;    /* 0x0E */
    u8 pad0F[0x09];
    s32 colour;    /* 0x18 */
    u16 x;    /* 0x1C */
    u16 y;    /* 0x1E */
    u16 z;    /* 0x20 */
    u8 pad22[2];
    u16 size;    /* 0x24 */
} Stg114Debris;
PS1_LAYOUT(Stg114Debris, 0x28);

/* While the signed byte at +0x0E (life) is > 0: the halfwords at +0x1C and +0x20 -= rand() & 7,
 * the halfword at +0x1E = (u16)(f1E - 0xA) - (rand() & 7), life--, the halfword at +0x24 += 2,
 * the word at +0x18 += 0xFFFEFEFF, then return. Otherwise Pool_release_small_effect(rec). */
void Stg_puff_particle_fast(StgRec *h) {
    Stg114Debris *debris = (Stg114Debris *)h; /* PS1-layout */

    if (debris->life > 0) {
        debris->x = debris->x - (rand() & 7);
        debris->z = debris->z - (rand() & 7);
        debris->y = (u16)(debris->y - 0xA) - (rand() & 7); /* the narrow cast of the first step keeps cc1 from folding 0xA into the random term */
        debris->life--;
        debris->size += 2;
        debris->colour += 0xFFFEFEFF;
        return;
    }
    Pool_release_small_effect((u8 *)h);
}

/* The same function as st05's Stg_puff_emit_burst (identical asm: tools/families.py). */
/* While f09 is below 7, periodically allocates kind-3 effects with copied
 * fields and randomized position and size, then advances f09 randomly.
 * At 7 or above calls Pool_release_small_effect; the effect identity is unknown. */
void Stg_puff_emit_burst(StgRec *effect_record) {
    StgFx *spawned_effect; /* every use of effect_record is cast: a StgFx * local copy of it lands in s2 (308 B, 17 differing lines) */

    if (((StgFx *)effect_record)->f09 < 7U) {
        if (!(((StgFx *)effect_record)->f09 & 3)) {
            spawned_effect = (StgFx *)Pool_take_small_effect();
            if (spawned_effect != NULL) {
                spawned_effect->flag = 3;
                spawned_effect->kind = ((StgFx *)effect_record)->kind;
                spawned_effect->f3 = ((StgFx *)effect_record)->f3;
                spawned_effect->f0C = ((StgFx *)effect_record)->f0C; /* f0C copied before the f0D store: store order kept for the match */
                spawned_effect->f0D = 1;
                spawned_effect->f0E = ((StgFx *)effect_record)->f0E - (rand() & 0xF);
                spawned_effect->f0F = ((StgFx *)effect_record)->f0F;
                spawned_effect->f1C = ((StgFx *)effect_record)->f1C - (rand() & 0x3F);
                spawned_effect->f20 = ((StgFx *)effect_record)->f20 - (rand() & 0x3F);
                spawned_effect->f1E = ((StgFx *)effect_record)->f1E;
                spawned_effect->f14 = 0x3D48004E;
                spawned_effect->f18 = 0x2E404040;
                spawned_effect->f22 = 0x20;
                spawned_effect->f23 = 0;
                spawned_effect->f24 = (rand() & 0x1F) + 0xA0;
            }
        }
        ((StgFx *)effect_record)->f09 += rand() & 1;
        return;
    }
    Pool_release_small_effect((u8 *)effect_record);
}

/* While (s8)f0E > 0: f1C and f20 -= rand() & 3, f1E -= f0F + (rand() & 3), f0E--, f24 += 2, f18
 * += 0xFFFEFEFF, then return. Otherwise Pool_release_small_effect(rec). */
void Stg_puff_particle_burst(StgRec *rec) {
    if (*(s8 *)&((StgFx *)rec)->f0E > 0) {
        ((StgFx *)rec)->f1C = ((StgFx *)rec)->f1C - (rand() & 3);
        ((StgFx *)rec)->f20 = ((StgFx *)rec)->f20 - (rand() & 3);
        ((StgFx *)rec)->f1E = ((StgFx *)rec)->f1E - (((StgFx *)rec)->f0F + (rand() & 3));
        ((StgFx *)rec)->f0E--;
        ((StgFx *)rec)->f24 += 2;
        ((StgFx *)rec)->f18 += 0xFFFEFEFF;
        return;
    }
    Pool_release_small_effect((u8 *)rec);
}

extern u32 St0b_sprite_fx_handlers[];

/* Runs the state handler of a stage record: calls the function that the table St0b_sprite_fx_handlers holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void St0b_dispatch_sprite_fx(ObjHdr *hdr) {
    PS1_FN(StgFn, St0b_sprite_fx_handlers[((StgRec *)hdr)->f08])(((StgRec *)hdr));
}

INCLUDE_RODATA("asm/us/ovl/st0b/nonmatchings/effects_and_shots", St0b_sprite_fx_case3_f24_bytes);

INCLUDE_RODATA("asm/us/ovl/st0b/nonmatchings/effects_and_shots", St0b_sprite_fx_case3_f0C_bytes);

extern u8 St0b_sprite_fx_case3_f24_bytes[4];
extern u8 St0b_sprite_fx_case3_f0C_bytes[4];
typedef struct {
    u8 b[3];
} StgTri;

/* The set-up of an effect record (StgFx), variant fx->f3 (0..4): it fills the colour word f18 (0x2E = a textured, semi-transparent quad command), the
 * size/texture bytes f22/f23, the step f24 and the handler index f08 that the dispatcher St0b_dispatch_sprite_fx uses on the following frames (St0b_sprite_fx_handlers). Variant
 * 1 picks the colour by fx->f0C (0..2). Variant 3 indexes both three-byte tables by f0C and writes f24 and f0C.
 * What the effect is is not known.
 * Slot 0 of the sprite effect's state table (by f08) St0b_sprite_fx_handlers. */
void Stg_sprite_fx_init(StgRec *rec) {
    StgFx *fx = (StgFx *)rec;       /* the dispatcher's table (St0b_sprite_fx_handlers) calls it with a StgRec *; the record is an effect */
    StgTri lut_a;
    StgTri lut_b;

    fx->flag |= 2;
    /* f3 is read again in case 2, not cached: the cached form differs in 12 lines */
    switch (fx->f3) {
    case 0:
        fx->f14 = 0x3D48000E;
        fx->f22 = 0x40;
        fx->f23 = 0x20;
        fx->f24 = 0x30;
        fx->f08 = 1;
        fx->f18 = 0x2E808080;
        fx->f0B = 3;
        return;
    case 1:
        fx->f24 = 1;
        fx->f08 = 2;
        fx->f09 = 1;
        fx->f22 = 0x40;
        fx->f23 = 0x20;
        STG_SET_BYTE_PAIR(fx->f0A, fx->f0B, 0, 0);
        fx->f14 = 0x3D48000E; /* after the other stores: first, the f0C load below is scheduled ahead of the constant */
        switch ((s8)fx->f0C) {
        case 0:
            fx->f18 = 0x2E000080;
            fx->f26 = 8;
            return;
        case 1:
            fx->f18 = 0x2E008000;
            fx->f26 = 0x800;
            return;
        case 2:
            fx->f18 = 0x2E008080;
            fx->f26 = 0x808;
            return;
        }
        break;
    case 2:
        fx->f14 = 0x3D48000E;
        fx->f22 = 0x40;
        fx->f23 = 0x20;
        fx->f08 = 3;
        fx->f18 = 0x2E000080;
        fx->f26 = 0x10;
        STG_SET_BYTE_PAIR(fx->f0A, fx->f0B, 0, 0);
        fx->f24 = 0x28;
        fx->f09 = fx->f3;
        return;
    case 3:
        fx->f14 = 0x3D48002E;
        fx->f22 = 0xE0;
        fx->f23 = 0x60;
        fx->f08 = 4;
        fx->f09 = 0xC;
        STG_SET_BYTE_PAIR(fx->f0A, fx->f0B, 0, 0);
        fx->f18 = 0x2E808080;
        fx->f26 = 0;
        lut_a = *(StgTri *)St0b_sprite_fx_case3_f24_bytes;
        lut_b = *(StgTri *)St0b_sprite_fx_case3_f0C_bytes;
        fx->f24 = lut_a.b[(s8)fx->f0C];
        fx->f0C = lut_b.b[(s8)fx->f0C];
        fx->flag |= 0x20;
        return;
    case 4:
        fx->f14 = 0x3D08000E;
        fx->f22 = 0xE0;
        fx->f23 = 0x20;
        fx->f08 = 3;
        fx->f18 = 0x2E000080;
        fx->f09 = 0;
        STG_SET_BYTE_PAIR(fx->f0A, fx->f0B, 0, 0);
        fx->f26 = 0;
        fx->f24 = 0x28;
        fx->flag |= 0x20;
        break;
    }
}

/* f0B--; when it reaches 0: Pool_release_small_effect(rec), return. Otherwise the word at +0x18 +=
 * 0xFFDFDFE0 and the halfword at +0x24 += 8.
 * Slot 1 of the sprite effect's state table (by f08) St0b_sprite_fx_handlers. */
void Stg_sprite_fx_fade_grow(StgRec *rec) {
    rec->f0B--;
    if (rec->f0B == 0) {
        Pool_release_small_effect((u8 *)rec);
        return;
    }
    ((StgFx *)rec)->f18 += 0xFFDFDFE0;
    ((St0bFxGrow *)rec)->f24 += 8;
}

/* Steps on f09 (read as a signed int): values 2 and above return at once. With f09 == 0: f09 = 1
 * and by (s8)f0C: 0 gives f18 = 0x2E000080, f26 = 8; 1 gives f18 = 0x2E008000, f26 = 0x800; 2
 * gives f18 = 0x2E008080, f26 = 0x808; other values leave both. Then (f09 0 or 1): when f24 >=
 * 0x20, f09 = 2 and f24 = 0; otherwise f24 += 6 and f18 += f26.
 * Slot 2 of the sprite effect's state table (by f08) St0b_sprite_fx_handlers. */
void Stg_sprite_fx_brighten(StgRec *h) {
    StgFx *effect = (StgFx *)h;
    s16 temp; /* matching: temp stays an s16 (an s32 local removes the eight-byte frame, changes twelve listing lines and shrinks the function by twelve bytes) */
    s32 mode;

    mode = effect->f09; /* s32 local: the original compares signed (slti), a u8 field gives sltiu */
    if (mode != 1) {
        if (mode >= 2) {
            return;
        }
        if (mode != 0) {
            return;
        }
        effect->f09 = 1;
        switch (*(s8 *)&effect->f0C) {
        case 0:
            effect->f18 = 0x2E000080;
            effect->f26 = 8;
            break;
        case 1:
            effect->f18 = 0x2E008000;
            effect->f26 = 0x800;
            break;
        case 2:
            effect->f18 = 0x2E008080;
            effect->f26 = 0x808;
            break;
        }
    }
    temp = effect->f24;
    if (temp >= 0x20) {
        effect->f09 = 2;
        effect->f24 = 0;
        return;
    }
    effect->f24 = temp + 6;
    effect->f18 += effect->f26;
}

/* When f24 <= 0 (s16): Pool_release_small_effect(rec). Otherwise f24 -= 8 and f18 -= f26.
 * Slot 3 of the sprite effect's state table (by f08) St0b_sprite_fx_handlers. */
void Stg_sprite_fx_fade_shrink(StgRec *h) {
    if (((StgFx *)h)->f24 <= 0) {
        Pool_release_small_effect((u8 *)h);
        return;
    }
    ((StgFx *)h)->f24 -= 8;
    ((StgFx *)h)->f18 -= ((StgFx *)h)->f26;
}

/* When f09 == 0: Pool_release_small_effect(rec), return. Otherwise the word at +0x18 += 0xFFF5F5F6, the
 * halfword at +0x24 += f0C, f09--.
 * Slot 4 of the sprite effect's state table (by f08) St0b_sprite_fx_handlers. */
void Stg_sprite_fx_fade_spread(StgRec *rec) {
    if (rec->f09 == 0) {
        Pool_release_small_effect((u8 *)rec);
        return;
    }
    ((StgFx *)rec)->f18 += 0xFFF5F5F6;
    ((St0bFxGrow *)rec)->f24 += rec->f0C;
    rec->f09--;
}

extern u32 St0b_matrix_effect_handlers[];

/* Runs the state handler of a stage record: calls the function that the table St0b_matrix_effect_handlers holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void St0b_dispatch_matrix_effect(ObjHdr *hdr) {
    PS1_FN(StgFn, St0b_matrix_effect_handlers[((StgRec *)hdr)->f08])(((StgRec *)hdr));
}

extern u16 St0b_matrix_effect_scale_xz_speeds[3][4];
extern u16 St0b_matrix_effect_scale_xz_accelerations[3][4];
extern u16 St0b_matrix_effect_scale_y_speeds[12];
extern u16 St0b_matrix_effect_scale_y_accelerations[3][4];

/* Initializes the Lake Jyun effect variant and scale matrix.
 * Higher variants choose a frame and jump to one of two later states.
 * The others load a table position and start the effect's motion state. */
void St0b_init_matrix_effect(StgRec *rec) {
    s32 frame;
    s32 variant;

    rec->f00 |= 2;
    if (rec->f03 >= 2) {
        rec->f08 = 3;
        variant = rec->f03 - 2;
        PS1_RESIDUE(frame); /* Original PS1 stack residue (no case above 3 stores it); zero on the host. */
        switch (variant) {
        case 0:
        case 1:
            frame = 0;
            break;
        case 2:
            frame = 1;
            break;
        case 3:
            frame = 0;
            rec->f08 = 4;
            break;
        }
        Table_lookup_entry_stage((u8 *)rec, (u8 *)&frame);
        *(u32 *)((u8 *)rec + 0x18) = 0x1000; /* PS1-layout */
        *(u32 *)((u8 *)rec + 0x1C) = 0; /* PS1-layout */
        rec->f20 = 0x1000;
        rec->f24 = 0;
        rec->f28 = 0x1000;
        /* The three scale words are stored as 0x1000 and then their low halves as 0: both stores stay for the match. */
        *(u16 *)((u8 *)rec + 0x28) = 0; /* PS1-layout */
        ((StgRecPosHalves *)rec)->f20_lo = 0; /* PS1-layout */
        *(u16 *)((u8 *)rec + 0x18) = 0; /* PS1-layout */
        rec->f40 = 0x02808080;
        return;
    }
    ((StgMove *)rec)->pos2.z = 0;
    /* Reread f0C per lookup for the match. Caching it changes 32 listing lines (476 to 456 bytes). */
    ((StgMove *)rec)->pos2.x = St0b_matrix_effect_scale_xz_speeds[rec->f03][rec->f0C];
    ((StgMove *)rec)->pos2.y = St0b_matrix_effect_scale_xz_accelerations[rec->f03][rec->f0C];
    if (rec->f03 == 0) {
        ((StgMove *)rec)->pos2.w = St0b_matrix_effect_scale_y_speeds[rec->f0C];
        *(u16 *)((u8 *)rec + 0x34) = St0b_matrix_effect_scale_y_accelerations[rec->f03][rec->f0C]; /* PS1-layout */
        *(u16 *)((u8 *)rec + 0x36) = 0; /* PS1-layout */
        Sound_queue_command_at(0x14F, &rec->f38);
    }
    Table_lookup_entry_stage((u8 *)rec, (u8 *)rec + 3); /* PS1-layout */
    *(u32 *)((u8 *)rec + 0x18) = 0x1000; /* PS1-layout */
    rec->f20 = 0x1000;
    rec->f28 = 0x1000;
    rec->f40 = 0x02808080;
    *(u32 *)((u8 *)rec + 0x1C) = 0; /* PS1-layout */
    rec->f24 = 0;
    /* Low halves cleared after the 0x1000 word stores; both stores stay for the match. */
    *(u16 *)((u8 *)rec + 0x28) = 0; /* PS1-layout */
    ((StgRecPosHalves *)rec)->f20_lo = 0; /* PS1-layout */
    *(u16 *)((u8 *)rec + 0x18) = 0; /* PS1-layout */
    rec->f09 = 0;
    rec->state = 0;
    rec->f0B = 0x20;
    rec->f08++;
}

/* Fading effect step. The halfwords at +0x2C..+0x36 are two position/speed pairs: +0x2C += +0x2E, +0x30 += +0x2C, and for kind f3 == 0
 * also +0x32/+0x34/+0x36. Any other kind fades: f0B counts down to 0 and the colour word f40 becomes code 0x02 with a grey RGB of
 * f0B << 2 (the value before the count). A record whose +0x36 or +0x2C went negative is freed (Pool_release_small_effect); the others get a scale
 * matrix at +0x18 (+0x18 and +0x28 = +0x30, +0x20 = +0x36), f09++ and RotMatrixY(f09 << 7). */
void St0b_step_fading_matrix_effect(StgRec *rec) {
    StgFx *fx = (StgFx *)rec; /* called through St0b_matrix_effect_handlers with the stage record */
    u16 *mv = (u16 *)((u8 *)fx + 0x2C); /* PS1-layout */
    u32 frame;
    u8 fade; /* NEEDED: u8 width; u32 or s32 is 5 lines, 268 B */
    u32 scale;
    u32 grey;

    mv[0] += mv[1];
    mv[2] += mv[0];
    if (fx->f3 == 0) {
        mv[3] += mv[4];
        mv[5] += mv[3];
    } else {
        fade = fx->f0B;
        grey = fade << 2;
        if (fade != 0)
            fx->f0B = fade - 1;
        fx->f40 = 0x02000000 | (grey << 16) | (grey << 8) | grey;
    }
    if ((s16)mv[5] < 0 || (s16)mv[0] < 0) {
        Pool_release_small_effect((u8 *)fx);
        return;
    }
    fx->f18 = 0x1000;
    STG_SET_HALF_BYTE_BYTE(fx->f20, fx->f22, fx->f23, 0x1000, 0, 0);
    fx->f28 = 0x1000;
    STG_SET_HALF_PAIR(fx->f1C, fx->f1E, 0, 0);
    STG_SET_HALF_PAIR(fx->f24, fx->f26, 0, 0);
    frame = fx->f09 + 1;
    scale = mv[2];
    *(u16 *)((u8 *)fx + 0x28) = scale; /* PS1-layout */
    *(u16 *)((u8 *)fx + 0x18) = scale; /* PS1-layout */
    scale = mv[5];
    fx->f09 = frame;
    *(u16 *)((u8 *)fx + 0x20) = scale; /* PS1-layout */
    RotMatrixY((frame & 0xFF) << 7, (MATRIX *)((u8 *)fx + 0x18)); /* PS1-layout */
}

/* Hands the record `rec` back to the 0x48-byte record pool at Pool_class80_records: one call of Pool_release_small_effect, which marks its slot for deferred release (a pending bit, masked by the in-use word) and clears its first byte; Pool_flush_pending_frees frees the slot later. */
void St0b_defer_record_48_free_4B24(StgRec *rec) {
    Pool_release_small_effect((u8 *)rec);
}

/* Words at +0x18, +0x20, +0x28 = 0x1000 and at +0x1C, +0x24 = 0. scale = 0x80 when f0A is 0x80;
 * otherwise scale = min((f0A + 0x10) - f09, 0x80) and f0A = scale. f09++; ang = f09 << 7. By f3
 * - 2: 0 gives the halfwords at +0x28 and +0x18 = 0x300 and at +0x20 = scale * 0xC + rsin(ang) /
 * 32; 1 gives 0x200 there and +0x20 = scale * 0x10 + rcos(ang) / 16; 2 gives 0x300 at +0x28 and
 * +0x18. Then RotMatrixY(f09 << 7, matrix at +0x18). */
void St0b_step_timed_matrix_spin(StgRec *rec) {
    StgFx *fx = (StgFx *)rec;
    s32 old;
    u8 cnt; /* byte counter: a wider local changes 7 lines and shrinks the function from 336 to 332 bytes */
    s32 scale;
    s32 ang;
    int phase;

    old = fx->f0A;
    /* the matrix at 0x18 is cleared to the identity with word stores (the original does; halfword stores change the code) */
    *(u32 *)((u8 *)fx + 0x18) = 0x1000; /* PS1-layout */
    STG_SET_HALF_BYTE_BYTE(fx->f20, fx->f22, fx->f23, 0x1000, 0, 0);
    *(u32 *)((u8 *)fx + 0x28) = 0x1000; /* PS1-layout */
    STG_SET_HALF_PAIR(fx->f1C, fx->f1E, 0, 0);
    STG_SET_HALF_PAIR(fx->f24, fx->f26, 0, 0);
    if (old == 0x80) {
        scale = 0x80;
    } else {
        old += 0x10;
        scale = old - fx->f09;
        if (scale >= 0x80) {
            scale = 0x80;
        }
        fx->f0A = scale;
    }
    cnt = fx->f09 + 1;
    fx->f09 = cnt;
    phase = (u32)cnt << 7;
    /* the angle is copied from a second register (the original passes it through a move); a single variable loads f3 before the shift */
    ang = phase;
    switch (fx->f3 - 2) {
    case 0:
        *(s16 *)((u8 *)fx + 0x28) = 0x300; /* PS1-layout */
        *(s16 *)((u8 *)fx + 0x18) = 0x300; /* PS1-layout */
        fx->f20 = scale * 0xC + rsin(ang) / 32;
        break;
    case 1:
        *(s16 *)((u8 *)fx + 0x28) = 0x200; /* PS1-layout */
        *(s16 *)((u8 *)fx + 0x18) = 0x200; /* PS1-layout */
        fx->f20 = scale * 0x10 + rcos(ang) / 16;
        break;
    case 2:
        *(s16 *)((u8 *)fx + 0x28) = 0x300; /* PS1-layout */
        *(s16 *)((u8 *)fx + 0x18) = 0x300; /* PS1-layout */
        break;
    default:
        break;
    }
    RotMatrixY((u32)fx->f09 << 7, (MATRIX *)((u8 *)fx + 0x18)); /* PS1-layout */
}

extern u8 St0b_spinning_effect_y_scales[];

/* Words at +0x18, +0x20, +0x28 = 0x1000 and at +0x1C, +0x24 = 0; f09++. By f03 - 2: 0 gives the
 * halfwords at +0x28 and +0x18 = 0x300 and at +0x20 = state * 0xC; 1 gives 0x200 and +0x20 =
 * state * 0x10; 2 gives 0x300 at +0x28 and +0x18; 3 calls Pool_release_small_effect(rec) and returns when
 * f09 >= 0x20, else 0x300 at +0x28 and +0x18 and +0x20 = St0b_spinning_effect_y_scales[f09] * 0x10. Then
 * RotMatrixY(f09 << 7, matrix at +0x18). */
void St0b_step_spinning_matrix_effect(StgRec *rec) {
    /* PS1-layout: scale matrix at +0x18 */
    u32 cnt;
    s32 k;
    u32 st;
    u8 next; /* formlint: local `next` as u32 would give 27 differing lines, 280 -> 276 B, as s32 27 differing lines, 280 -> 276 B */

    ((StgFx *)rec)->f18 = 0x1000;
    ((StgMove *)rec)->fix.y = 0x1000;
    ((StgMove *)rec)->fix.w = 0x1000;
    st = rec->state;
    rec->f1C = 0;
    ((StgMove *)rec)->fix.z = 0;
    next = rec->f09 + 1;
    rec->f09 = next;
    cnt = next; /* widened before the switch: matching form (cc1 hoists the mask above the compares) */
    k = rec->f03 - 2;
    switch (k) {
    case 0:
        *(s16 *)((u8 *)rec + 0x28) = 0x300; /* PS1-layout; matching form: the +0x28 scale halfword is stored before +0x18 in every arm (reversed pairs change the codegen) */
        rec->pos.z = 0x300;
        ((StgFx *)rec)->f20 = st * 0xC;
        break;
    case 1:
        *(s16 *)((u8 *)rec + 0x28) = 0x200; /* PS1-layout */
        rec->pos.z = 0x200;
        ((StgFx *)rec)->f20 = st * 0x10;
        break;
    case 2:
        *(s16 *)((u8 *)rec + 0x28) = 0x300; /* PS1-layout */
        rec->pos.z = 0x300;
        break;
    case 3:
        if (cnt >= 0x20U) {
            Pool_release_small_effect((u8 *)rec);
            return;
        }
        *(s16 *)((u8 *)rec + 0x28) = 0x300; /* PS1-layout */
        rec->pos.z = 0x300;
        ((StgFx *)rec)->f20 = St0b_spinning_effect_y_scales[rec->f09] * 0x10;
        break;
    }
    RotMatrixY((u32)rec->f09 << 7, (MATRIX *)((u8 *)rec + 0x18)); /* PS1-layout */
}

/* Effect step St0b_matrix_effect_handlers[5] (a grey fade-out): f09 counts up, the countdown at +0x0A down; at 0 the record is freed.
 * A kind-4 record (f03) grows with f09 (halfwords +0x18 and +0x28 = (f09 + 12) * 64); the colour word f40 fades
 * as a grey of countdown << 3 (code 0x02). The fields go through `rec`: an `StgFx *` alias costs 17 lines. */
void St0b_step_grey_fade_out_effect(StgRec *rec) {
    u32 countdown;
    s32 size;

    rec->f09++;
    rec->state--;
    countdown = rec->state;
    if (countdown == 0) {
        Pool_release_small_effect((u8 *)rec);
    } else {
        u32 grey = countdown << 3; /* NEEDED: block initialiser; assigned just before the store it is 18 lines */

        if (rec->f03 == 4) {
            size = (rec->f09 + 0xC) << 6;
            *(s16 *)((u8 *)rec + 0x28) = size; /* PS1-layout */
            rec->pos.z = size;
        }
        rec->f40 = 0x02000000 | (grey << 16) | (grey << 8) | grey;
    }
}

/* Hands the record `rec` back to the 0x48-byte record pool at Pool_class80_records: one call of Pool_release_small_effect, which marks its slot for deferred release (a pending bit, masked by the in-use word) and clears its first byte; Pool_flush_pending_frees frees the slot later. */
void St0b_defer_record_48_free_4E3C(StgRec *rec) {
    Pool_release_small_effect((u8 *)rec);
}

extern u32 St0b_rising_sprite_effect_states[];
typedef void StgRawFn(u8 *); /* the St0b_rising_sprite_effect_states handlers take the record as a byte pointer (St0b_defer_record_48_free_5048 is shared with other files of the overlay) */

/* An object-loop handler (St0b_effect_kind_handlers slot): runs the per-state handler St0b_rising_sprite_effect_states[f08] on the record, then, when f03 is set, takes a packet from Effect_take_sprite_primitive and fills it with the record's
 * words (+0x18, +0x1C, +0x20, +0x34, +0x38, the low and high halves of +0x3C, and the halfword +0x24), copied in the
 * record's field order (the same copy as st0e Stg_object_step_then_fill_packet). */
void Stg_object_step_then_fill_packet(ObjHdr *h) {
    StgRec *r = (StgRec *)h;
    u32 *packet;
    u32 w;

    PS1_FN(StgRawFn, St0b_rising_sprite_effect_states[r->f08])((u8 *)r);
    if (r->f03 != 0) {
        PC_HOOK(key_part, 0);
        packet = (u32 *)Effect_take_sprite_primitive();
        packet[1] = *(u32 *)((u8 *)r + 0x18); /* PS1-layout */
        packet[2] = (u32)r->f1C;
        packet[4] = r->f20;
        packet[3] = r->f34;
        packet[5] = *(u32 *)&r->f38;
        w = *(u32 *)((u8 *)r + 0x3C); /* PS1-layout */
        packet[7] = w & 0xFFFF; /* NEEDED (formlint): mask removed: 2 differing lines, size 192 -> 188 B. */
        packet[9] = w >> 0x10;
        packet[6] = *(u16 *)&r->f24;
    }
}

/* When f03 == 0: f00 |= 2. Always: stores 0x10 to the halfword at f30, f08++. */
void Stg_effect_init_lifetime(u8 *h) {
    if (((StgRec *)h)->f03 == 0) {
        ((StgRec *)h)->f00 |= 2;
    }
    *(u16 *)&((StgRec *)h)->f30 = 0x10;
    ((StgRec *)h)->f08++;
}

/* The mover halfwords of the rising sprite effect's 0x48-byte record (PS1-layout, partial view; m7-subrec18): the position x, y, z at
 * 0x1C..0x21, the velocities at 0x28..0x2D and the vertical acceleration at 0x2E, all read and written as unsigned halfwords (lhu).
 * Readers of every field: Stg_effect_rise_to_apex and Stg_effect_fade_step; Stg_fx_spawn_arc_burst seeds vel_y and accel_y through
 * it and keeps its signed (s16) vel_x/vel_z stores raw (m7-subrec18fix1). StgFx has signed or word fields at these offsets. */
typedef struct {
    u8 pad00[0x1C];
    u16 x;       /* 0x1C */
    u16 y;       /* 0x1E */
    u16 z;       /* 0x20 */
    u8 pad22[0x6];
    u16 vel_x;   /* 0x28 */
    u16 vel_y;   /* 0x2A */
    u16 vel_z;   /* 0x2C */
    u16 accel_y; /* 0x2E */
} St0bRiseFx;
PS1_LAYOUT(St0bRiseFx, 0x30);

/* State 1 of the effect record's state table St0b_rising_sprite_effect_states, after Stg_effect_init_lifetime: moves the effect by its
 * velocity each tick (x +0x1C += +0x28; the vertical velocity +0x2A += the acceleration +0x2E, then y +0x1E += it;
 * z +0x20 += +0x2C, all halfwords). Once the vertical velocity is no longer negative (it has stopped rising,
 * negative Y is up) f08++ moves on to the fade step. */
void Stg_effect_rise_to_apex(u8 *b) {
    u32 vel_y;

    ((St0bRiseFx *)b)->x = ((St0bRiseFx *)b)->x + ((St0bRiseFx *)b)->vel_x;
    vel_y = ((St0bRiseFx *)b)->vel_y + ((St0bRiseFx *)b)->accel_y;
    ((St0bRiseFx *)b)->vel_y = vel_y;
    ((St0bRiseFx *)b)->y = ((St0bRiseFx *)b)->y + vel_y;
    ((St0bRiseFx *)b)->z = ((St0bRiseFx *)b)->z + ((St0bRiseFx *)b)->vel_z;
    if ((s16)((St0bRiseFx *)b)->vel_y >= 0) {
        ((StgFx *)b)->f08 = ((StgFx *)b)->f08 + 1;
    }
}

/* State 2 of the effect record's state table St0b_rising_sprite_effect_states: counts the lifetime halfword at +0x30 down (at zero the state byte at +0x08 moves on),
 * writes the record's packet colour word at +0x18 as code 0x2E with the remaining lifetime as a grey level (eight times it in each of the three
 * colour bytes: the effect fades out), and moves the record: its position halfwords +0x1C, +0x1E, +0x20 by the velocities +0x28, +0x2A, +0x2C,
 * the velocity +0x2A by the acceleration +0x2E first. Argument: the record. Runs once per frame from the record's object-loop handler
 * (Stg_object_step_then_fill_packet). */
void Stg_effect_fade_step(u8 *fx) {
    u32 ticks;
    u32 level;
    u32 grey;

    /* PS1-layout: fx is the record, viewed as its mover block with offsets from 0x1C */
    ticks = *(u16 *)(fx + 0x30) - 1;
    *(u16 *)(fx + 0x30) = ticks;
    if ((ticks << 16) == 0) {
        ((StgFx *)fx)->f08++;
    }
    level = *(s16 *)(fx + 0x30); /* PS1-layout */
    grey = level * 8;
    /* The code byte is stored first and read back into the colour word: the permuter's form. The plain one-expression word
     * `(((level << 11) | 0x2E000000) | (level << 19)) | grey` (the other operand orders are worse) swaps the two shifts: 2 differing lines, the same size. */
    *(u32 *)(fx + 0x18) = 0x2E000000; /* PS1-layout */
    *(u32 *)(fx + 0x18) = (level << 19) | ((level << 11) | *(u32 *)(fx + 0x18)) | grey; /* PS1-layout */
    /* the position and velocity halfwords */
    ((St0bRiseFx *)fx)->x = ((St0bRiseFx *)fx)->x + ((St0bRiseFx *)fx)->vel_x;
    ((St0bRiseFx *)fx)->vel_y = ((St0bRiseFx *)fx)->vel_y + ((St0bRiseFx *)fx)->accel_y;
    ((St0bRiseFx *)fx)->y = ((St0bRiseFx *)fx)->y + ((St0bRiseFx *)fx)->vel_y;
    ((St0bRiseFx *)fx)->z = ((St0bRiseFx *)fx)->z + ((St0bRiseFx *)fx)->vel_z;
}

/* Hands the record `rec` back to the 0x48-byte record pool at Pool_class80_records: one call of Pool_release_small_effect, which marks its slot for deferred release (a pending bit, masked by the in-use word) and clears its first byte; Pool_flush_pending_frees frees the slot later. */
void St0b_defer_record_48_free_5048(u8 *rec) {
    Pool_release_small_effect(rec);
}

typedef struct {
    s16 speed;
    u16 vel_y;
    u16 accel_y;
    u16 f6;
    u32 f8;
    u8 fC;
    u8 fD;
    u8 padE[2];
} StgSparkRowA;
STATIC_ASSERT(sizeof(StgSparkRowA) == 0x10, stgsparkrowa_size);

typedef struct {
    s16 speed;
    u16 vel_y;
    u16 accel_y;
    u16 f6;
    u32 f8;
    u32 fC;
    u32 f10;
} StgSparkRowB;
STATIC_ASSERT(sizeof(StgSparkRowB) == 0x14, stgsparkrowb_size);

/* The twelve bytes both spark rows begin with: the radial speed (scaled by rsin / rcos of the spark's angle), three halfwords the spark keeps as they are, and the word f8. */
typedef struct {
    s16 speed;
    u16 vel_y;
    u16 accel_y;
    u16 f6;
    u32 f8;
} StgSparkHead;
PS1_LAYOUT(StgSparkHead, 0x0C);

typedef union {
    StgSparkHead head;
    StgSparkRowA a;
    StgSparkRowB b;
} StgSparkRow;
PS1_LAYOUT(StgSparkRow, 0x14);

extern StgSparkRowA St0b_spark_burst_kind_0_rows[];
extern StgSparkRowB St0b_spark_burst_rows[];

/* Spawn a ring of sparks around pos. The first rand() sets the start angle even for a negative count.
 * Count must be nonzero (the original traps on zero). Each successful allocation takes the kind-specific
 * tail and the shared motion fields from the selected row. Even a missed allocation advances the angle
 * by one step plus a fresh random offset. */
void Stg_fx_spawn_radial_burst(s32 kind, s32 row_index, s32 count, StgPos *pos) {
    s32 angle = rand() & 0xFFF;
    s32 step = 0x1000 / count;
    s32 i;
    StgFx *fx;
    StgSparkHead *row;

    for (i = 0; i < count; i++) {
        fx = (StgFx *)Pool_take_small_effect();
        if (fx != NULL) {
            fx->flag = 1;
            fx->kind = 0x11;
            fx->f3 = kind;
            fx->f0C = row_index;
            fx->f18 = 0x2E808080;
            fx->f1C = pos->x;
            fx->f1E = pos->y;
            fx->f20 = pos->z;
            if (kind != 0) {
                row = (StgSparkHead *)&St0b_spark_burst_rows[row_index];
                /* formlint: each kind reads row->f8 once. Caching both sites in one u32 gives 15 differing lines, 520 -> 512 B. */
                fx->f34 = row->f8;
                STG_SET_HALF_PAIR_WORD(fx->pos.x, fx->pos.y, ((StgSparkRowB *)row)->fC);
                STG_SET_HALF_PAIR_WORD(fx->pos.z, fx->pos.w, ((StgSparkRowB *)row)->f10);
            } else {
                row = (StgSparkHead *)&St0b_spark_burst_kind_0_rows[row_index];
                fx->f14 = row->f8;
                fx->f22 = ((StgSparkRowA *)row)->fC;
                fx->f23 = ((StgSparkRowA *)row)->fD;
            }
            ((St0bRiseFx *)fx)->vel_x = (rsin(angle) * row->speed) >> 12;
            ((St0bRiseFx *)fx)->vel_z = (rcos(angle) * row->speed) >> 12;
            ((St0bRiseFx *)fx)->vel_y = row->vel_y;
            ((St0bRiseFx *)fx)->accel_y = row->accel_y;
            fx->f24 = row->f6;
        }
        angle += step + (rand() & 0x3F);
    }
}

/* An arc of `count` sparks (the partial-ring sibling of Stg_fx_spawn_radial_burst; nothing in st0b or st0e calls it, no jal and no
 * table word) around the position `pos` (three halfwords), the angle running from `start` by (end - start) / count plus rand() & 0x3F per spark (drawn after a missing record too); the same
 * spawner as st0e's Stg_fx_spawn_arc_burst. Each spark takes a record from Pool_take_small_effect (none: skipped); `kind` 0 reads row `idx` of the 0x10-byte table St0b_spark_burst_kind_0_rows, any other kind the 0x14-byte table St0b_spark_burst_rows.
 * Both rows begin with the head speed, three halfwords and a word, so one row pointer serves both arms (the target keeps only idx * 0x14 hoisted). count 0 divides by zero (the asm traps). */
void Stg_fx_spawn_arc_burst(s32 kind, s32 idx, s32 count, s16 *pos, s32 start, s32 end) {
    s32 angle = start;
    s32 step = (end - start) / count;
    s32 i;
    StgFx *fx;
    StgSparkRow *row;

    for (i = 0; i < count; i++) {
        fx = (StgFx *)Pool_take_small_effect();
        if (fx != NULL) {
            fx->flag = 1;
            fx->kind = 0x11;
            fx->f3 = kind;
            fx->f0C = idx;
            fx->f18 = 0x2E808080;
            fx->f1C = pos[0];
            fx->f1E = pos[1];
            fx->f20 = pos[2];
            if (kind != 0) {
                row = (StgSparkRow *)&St0b_spark_burst_rows[idx];
                fx->f34 = row->b.f8;
                STG_SET_HALF_PAIR_WORD(fx->pos.x, fx->pos.y, row->b.fC);
                STG_SET_HALF_PAIR_WORD(fx->pos.z, fx->pos.w, row->b.f10);
            } else {
                row = (StgSparkRow *)&St0b_spark_burst_kind_0_rows[idx];
                fx->f14 = row->a.f8;
                fx->f22 = row->a.fC;
                fx->f23 = row->a.fD;
            }
            *(s16 *)((u8 *)fx + 0x28) /* PS1-layout */ = (rsin(angle) * row->head.speed) >> 12;
            *(s16 *)((u8 *)fx + 0x2C) /* PS1-layout */ = (rcos(angle) * row->head.speed) >> 12;
            ((St0bRiseFx *)fx)->vel_y = row->head.vel_y;
            ((St0bRiseFx *)fx)->accel_y = row->head.accel_y;
            fx->f24 = row->head.f6;
        }
        angle += step + (rand() & 0x3F);
    }
}

extern u32 St0b_emitter_variant_handlers[];

/* Looks up Nearobj_lookup_id(f0C). Calls St0b_emitter_variant_handlers[f03](rec) unless Game_stage[0] == STAGE_BOAT_SHOP and the
 * signed byte at +0xC of that record is 0. */
void Stg_slot_emitter_run_variant(ObjHdr *h) {
    u8 *near = Nearobj_lookup_id(((StgRec *)h)->f0C);

    if (Game_stage[0] != STAGE_BOAT_SHOP || *(s8 *)(near + 0xC) /* PS1-layout */ != 0) {
        PS1_FN(StgFn, St0b_emitter_variant_handlers[((StgRec *)h)->f03])((StgRec *)h);
    }
}

extern u32 St0b_spiral_emitter_handlers[];

/* Runs the state handler of a stage record: calls the function that the table St0b_spiral_emitter_handlers holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void St0b_dispatch_spiral_emitter(StgRec *obj) {
    PS1_FN(StgFn, St0b_spiral_emitter_handlers[obj->f08])(obj);
}

/* f08 = 1; f09, state, f0B and f0F = 0; zeroes the 32 bytes from +0x28 (sixteen byte pairs). */
void Stg_slot_emitter_init(StgRec *rec) {
    u32 i;
    u8 *p;

    i = 0;
    p = (u8 *)rec + 0x28; /* PS1-layout: sixteen 2-byte entries from +0x28 */
    rec->f08 = 1;
    rec->f09 = 0;
    rec->state = 0;
    rec->f0B = 0;
    rec->f0F = 0;
    do {
        p[0] = 0;
        p[1] = 0;
        p += 2;
        i += 1;
    } while (i < 0x10U);
}

void Stg_draw_slot_pair_spiral(void *record, s32 angle, s8 step);
extern s32 St0b_spiral_emitter_distances[];
extern s32 St0b_spiral_emitter_heights[];

/* A 2-byte entry of the table at 0x28 of the record (PS1-layout, 6 entries): a flag byte and a step counter. */
typedef struct {
    u8 flags;       /* 0x00 */
    s8 step;        /* 0x01 */
} Stg115570Slot;
PS1_LAYOUT(Stg115570Slot, 2);

/* Looks up t = Nearobj_lookup_id(f0C). By f0D: 0 with mask 0x01 of the first byte of t clear, or 1
 * with the halfword at t+0x44 equal to 0, gives f08++ and return. Otherwise f0F (signed) += 1
 * while < 0x40; copies the x/y/z halfwords of t's pos to +0x1C/+0x1E/+0x20, then x += (rsin(a) *
 * k) >> 12, z += (rcos(a) * k) >> 12 with a = (rot.y + 0x800) & 0xFFF and k = St0b_spiral_emitter_distances[f0D],
 * and y -= St0b_spiral_emitter_heights[f0D]. For six byte-pair slots from +0x28: a slot with mask 0x01 of its
 * first byte set calls Stg_draw_slot_pair_spiral(rec, a, step), step++ and wraps to 0 at 0x19; an unset slot
 * i gets that mask set when i < (signed f0F >> 2). */
/* FAKEMATCH(D7): the +0x28 slot-array address is formed before Nearobj_lookup_id and held across the Stg_draw_slot_pair_spiral calls (early address retained across calls, refused 2026-10-26) */
void Stg_slot_emitter_spiral_step(StgRec *rec) {
    StgMove *t;
    Stg115570Slot *base;
    s32 k;
    u32 i;
    s8 f0F; /* NEEDED: s8; as s32, 23 differing lines, 496 -> 492 B. */
    s32 d;

    t = (StgMove *)Nearobj_lookup_id(rec->f0C);
    base = (Stg115570Slot *)((u8 *)rec + 0x28); /* PS1-layout */
    d = rec->f0D;
    /* The step-and-return is written in both arms (the original tests once after the two reads; only this form matches). */
    if (d == 0) {
        if (!(*(u8 *)t & 1)) {
            rec->f08++;
            return;
        }
    } else if (d == 1) {
        if (*(s16 *)((u8 *)t + 0x44) == 0) { /* PS1-layout */
            rec->f08++;
            return;
        }
    }
    f0F = rec->f0F;
    if (f0F < 0x40) {
        rec->f0F = f0F + 1;
    }
    *(u16 *)((u8 *)rec + 0x1C) = *(u16 *)&t->pos.x; /* PS1-layout */
    *(u16 *)((u8 *)rec + 0x1E) = *(u16 *)&t->pos.y; /* PS1-layout */
    *(u16 *)((u8 *)rec + 0x20) = *(u16 *)&t->pos.z; /* PS1-layout */
    k = St0b_spiral_emitter_distances[rec->f0D];
    *(u16 *)((u8 *)rec + 0x1C) += (u32)(rsin((t->rot.y + 0x800) & 0xFFF) * k) >> 12; /* PS1-layout */
    *(u16 *)((u8 *)rec + 0x20) += (u32)(rcos((t->rot.y + 0x800) & 0xFFF) * k) >> 12; /* PS1-layout */
    *(u16 *)((u8 *)rec + 0x1E) -= St0b_spiral_emitter_heights[rec->f0D]; /* PS1-layout */
    for (i = 0; i < 6; i++) {
        if (base[i].flags & 1) {
            Stg_draw_slot_pair_spiral(rec, ((u16)t->rot.y + 0x800) & 0xFFF, base[i].step);
            base[i].step += 1;
            if (base[i].step >= 0x19) {
                base[i].step = 0;
            }
        } else if (i < (u32)((s32)((u32)(u8)rec->f0F << 0x18) >> 0x1A)) { /* unsigned byte load, then sign-extended shift: a plain (s8)f0F >> 2 loads with lb and differs */
            base[i].flags |= 1;
        }
    }
}

/* Hands the record `rec` back to the 0x48-byte record pool at Pool_class80_records: one call of Pool_release_small_effect, which marks its slot for deferred release (a pending bit, masked by the in-use word) and clears its first byte; Pool_flush_pending_frees frees the slot later. */
void St0b_defer_record_48_free_5760(StgRec *rec) {
    Pool_release_small_effect((u8 *)rec);
}

extern s32 St0b_spiral_emitter_packet_word_6_bases[];

/* The fields of the record that Stg_draw_slot_pair_spiral reads: the table index byte and the position halfwords (PS1-layout). */
typedef struct SpiralRec {
    u8 pad00[0xD];
    s8 f0D;
    u8 pad0E[0xE];
    u16 x, y, z;
} SpiralRec;
/* Draws two sprite packets for step `step` of the record's spiral: first = (angle + 16 * step + 0x400) & 0xFFF and radius = 15 * step.
 * The first point is at (x + (rsin(first) * radius >> 12), y less (rsin((step << 7) & 0xFFF) * 40 >> 12) while step < 0x11,
 * z + (rcos(first) * radius >> 12)); the second has the angle (first - 0x800 - 32 * step) & 0xFFF and the same y.
 * Word 6 of each packet is St0b_spiral_emitter_packet_word_6_bases[f0D] - 2 * step. */
/* FAKEMATCH(ps1-split, parked-const, narrow-latch, edited body): the point is copied into each packet as two words (PS1_GET_HALF_PAIR_WORD) and its fourth halfword is never set (PS1_RESIDUE; R1/R2, user 2026-11-19); the colour bytes r, g, b and the texture corner u, v are constants parked in locals (declared `const` or written in place, cc1 folds them: 67 differing lines, 560 B against 620; 2026-11-18 ruling); `radius2` is a register-only s16 copy of `radius` for the second point, never loaded or stored at halfword width, and its source is 15 times the signed byte step, -1920..1905 (narrow-latch, P-Q1 2026-11-29). Functest st0b_Stg_draw_slot_pair_spiral (steps -128 and 127, both signs). */
void Stg_draw_slot_pair_spiral(void *record, s32 angle, s8 step_arg) {
    SpiralRec *rec = record;
    SVECTOR pos;
    s16 first;          /* the first angle, a halfword (as a word: 57 differing lines, 612 B against 620) */
    s8 step = step_arg; /* the step as its own byte local (as a word: 80 differing lines, 604 B) */
    s16 radius;         /* 15 * step as a halfword (as a word: 13 differing lines) */
    s32 turn;
    s16 radius2;        /* the radius again for the second point (as a word: 80 differing lines, 608 B) */
    s16 second;         /* the second angle, a halfword (as a word: 65 differing lines, 624 B) */
    s32 rise;
    u8 r;               /* the colour's low byte 0xA0 (as a word: 7 differing lines, 616 B) */
    u32 g, b;           /* the colour's middle and high bytes 0xA0 and 0xF0 */
    u8 u, v;            /* the texture corner 0x80, 0x40 (as words: 20 and 11 differing lines) */
    u32 *packet;

    PS1_RESIDUE(pos.pad);
    b = 0xF0;
    g = 0xA0;
    r = 0xA0;
    u = 0x80;
    v = 0x40;
    turn = step * 16 + 0x400;
    first = (angle + turn) & 0xFFF;
    rise = ((u32)(s32)step << 7) & 0xFFF;
    radius = step * 15;
    radius2 = radius;
    pos.vx = rec->x + ((rsin(first) * radius) >> 12);
    pos.vz = rec->z + ((rcos(first) * radius) >> 12);
    if (step < 0x11) {
        pos.vy = rec->y - ((rsin(rise) * 40) >> 12);
    } else {
        pos.vy = rec->y;
    }
    packet = Effect_take_sprite_primitive();
    packet[1] = 0x2E000000 | (b << 16) | (g << 8) | r;
    packet[3] = 0x3D480000 | ((u32)v << 8) | u;
    packet[5] = 0x000E0000 | ((u32)v << 8) | (u + 0x1F);
    packet[7] = ((v + 0x1F) << 8) | u;
    packet[9] = ((v + 0x1F) << 8) | (u + 0x1F);
    packet[2] = PS1_GET_HALF_PAIR_WORD(pos.vx, pos.vy);
    packet[4] = PS1_GET_HALF_PAIR_WORD(pos.vz, pos.pad);
    packet[6] = St0b_spiral_emitter_packet_word_6_bases[rec->f0D] - step * 2;
    packet[8] = 0;
    second = first - 0x800;
    second = (second - step * 32) & 0xFFF;
    pos.vx = rec->x + ((rsin(second) * radius2) >> 12);
    pos.vz = rec->z + ((rcos(second) * radius2) >> 12);
    packet = Effect_take_sprite_primitive();
    packet[1] = 0x2E000000 | (b << 16) | (g << 8) | r;
    packet[3] = 0x3D480000 | ((u32)v << 8) | u;
    packet[5] = 0x000E0000 | ((u32)v << 8) | (u + 0x1F);
    packet[7] = ((v + 0x1F) << 8) | u;
    packet[9] = ((v + 0x1F) << 8) | (u + 0x1F);
    packet[2] = PS1_GET_HALF_PAIR_WORD(pos.vx, pos.vy);
    packet[4] = PS1_GET_HALF_PAIR_WORD(pos.vz, pos.pad);
    packet[6] = St0b_spiral_emitter_packet_word_6_bases[rec->f0D] - step * 2;
    packet[8] = 0;
}

extern u32 St0b_spread_emitter_handlers[];

/* Runs the state handler of a stage record: calls the function that the table St0b_spread_emitter_handlers holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void St0b_dispatch_spread_emitter(StgRec *obj) {
    PS1_FN(StgFn, St0b_spread_emitter_handlers[obj->f08])(obj);
}

void Stg_draw_slot_pair_spread(StgRec *, s32, s8);

/* State 1 of the slot emitter (St0b_spread_emitter_handlers[1]): the spread form of the spiral step. Looks up the
 * owner = Nearobj_lookup_id(f0C); with mask 0x01 of its first byte clear (owner gone): f08++ and return.
 * Otherwise f0F (signed) += 1 while < 0x40; copies the x/y/z halfwords of the owner's pos to
 * +0x1C/+0x1E/+0x20, then x += (rsin(a) * 0x1F4) >> 12, z += (rcos(a) * 0x1F4) >> 12 with a =
 * rot.y & 0xFFF, and y -= 0x60. For six byte-pair slots from +0x28: a slot with mask 0x01 of its
 * first byte set calls Stg_draw_slot_pair_spread(rec, a, step), step++ and wraps to 0 at 0xD; an unset slot
 * i gets that mask set when i < (signed f0F >> 1). */
void Stg_slot_emitter_spread_step(StgRec *rec) {
    StgMove *owner;
    Stg115570Slot *base;
    u32 i;
    /* kept as a signed byte: widening changes the code (the function shrinks by 4 bytes) */
    s8 f0F;

    base = (Stg115570Slot *)((u8 *)rec + 0x28); /* PS1-layout: six 2-byte entries from +0x28 */
    owner = (StgMove *)Nearobj_lookup_id(rec->f0C);
    if (!(*(u8 *)owner & 1)) {
        rec->f08++;
        return;
    }
    f0F = rec->f0F;
    if (f0F < 0x40) {
        rec->f0F = f0F + 1;
    }
    ((SpiralRec *)rec)->x = *(u16 *)&owner->pos.x;
    ((SpiralRec *)rec)->y = *(u16 *)&owner->pos.y;
    ((SpiralRec *)rec)->z = *(u16 *)&owner->pos.z;
    ((SpiralRec *)rec)->x += (rsin((u16)owner->rot.y & 0xFFF) * 0x1F4) >> 12;
    i = 0; /* between the two calls, as in the original; the loop count is set here */
    ((SpiralRec *)rec)->z += (rcos((u16)owner->rot.y & 0xFFF) * 0x1F4) >> 12;
    ((SpiralRec *)rec)->y -= 0x60;
    do {
        if (base[i].flags & 1) {
            Stg_draw_slot_pair_spread(rec, (u16)owner->rot.y & 0xFFF, base[i].step);
            base[i].step += 1;
            if (base[i].step >= 0xD) {
                base[i].step = 0;
            }
        } else if (i < (u32)((s32)((u32)(u8)rec->f0F << 0x18) >> 0x19)) { /* unsigned byte load, then sign-extended shift: a plain (s8)f0F >> 1 loads with lb and differs */
            base[i].flags |= 1;
        }
        i++;
    } while (i < 6);
}

/* Draws two sprite packets for the slot: both at (f1C + (rsin(angle) * 30 * steps >> 12), f1E + 4 * steps, f20 + (rcos(angle) * 30 *
 * steps >> 12)), moved 100 units along side1 = (angle + 0x400) & 0xFFF for the first and side2 = (side1 - 0x800) & 0xFFF for the
 * second; constant words 0x2EF0A0A0, 0x3D484080, 0xE409F, 0x5F80, 0x5F9F, word 6 = 0x80 - 4 * steps. Functest st0b_Stg_draw_slot_pair_spread. */
/* FAKEMATCH(ps1-split, edited body): p's two words read through PS1_GET_HALF_PAIR_WORD and its never-set p.w through PS1_RESIDUE (R1/R2, user 2026-11-19), as in Stg_draw_slot_single */
void Stg_draw_slot_pair_spread(StgRec *rec, s32 angle, s8 steps) {
    StgFx *fx = (StgFx *)rec;
    StgPos p;
    s32 step;
    s32 side1;
    s32 side2;
    u32 *packet;
    s32 sx;
    s32 sz;

    sx = rsin((s16)angle) * 0x1E;
    p.x = fx->f1C + ((sx * steps) >> 12);
    sz = rcos((s16)angle) * 0x1E;
    p.z = fx->f20 + ((sz * steps) >> 12);
    step = steps * 4;
    p.y = fx->f1E + step;
    side1 = (angle + 0x400) & 0xFFF;
    p.x += (rsin(side1) * 100) >> 12;
    p.z += (rcos(side1) * 100) >> 12;
    packet = Effect_take_sprite_primitive();
    packet[1] = 0x2EF0A0A0;
    packet[3] = 0x3D484080;
    packet[5] = 0xE409F;
    packet[7] = 0x5F80;
    packet[9] = 0x5F9F;
    packet[6] = 0x80 - step;
    packet[8] = 0;
    PS1_RESIDUE(p.w);
    packet[2] = PS1_GET_HALF_PAIR_WORD(p.x, p.y);
    packet[4] = PS1_GET_HALF_PAIR_WORD(p.z, p.w);

    sx = rsin((s16)angle) * 0x1E;
    p.x = fx->f1C + ((sx * steps) >> 12);
    sz = rcos((s16)angle) * 0x1E;
    p.z = fx->f20 + ((sz * steps) >> 12);
    side2 = (side1 - 0x800) & 0xFFF;
    p.x += (rsin(side2) * 100) >> 12;
    p.z += (rcos(side2) * 100) >> 12;
    packet = Effect_take_sprite_primitive();
    packet[1] = 0x2EF0A0A0;
    packet[3] = 0x3D484080;
    packet[5] = 0xE409F;
    packet[7] = 0x5F80;
    packet[9] = 0x5F9F;
    packet[6] = 0x80 - step;
    packet[8] = 0;
    packet[2] = PS1_GET_HALF_PAIR_WORD(p.x, p.y);
    packet[4] = PS1_GET_HALF_PAIR_WORD(p.z, p.w);
}

extern u32 St0b_single_emitter_handlers[];

/* Runs the state handler of a stage record: calls the function that the table St0b_single_emitter_handlers holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void St0b_dispatch_single_emitter(StgRec *obj) {
    PS1_FN(StgFn, St0b_single_emitter_handlers[obj->f08])(obj);
}

void Stg_draw_slot_single(StgRec *, s32, s8);

/* Looks up t = Nearobj_lookup_id(f0C); with the halfword at t+0x44 equal to 0: f08++ and return.
 * Otherwise f0F (signed) += 1 while < 0x40; copies the x/y/z halfwords of t's pos to
 * +0x1C/+0x1E/+0x20, then x += (rsin(a) * 0x140) >> 12, z += (rcos(a) * 0x140) >> 12 with a =
 * rot.y & 0xFFF, and y -= 0x10. For four byte-pair slots from +0x28: a slot with mask 0x01 of
 * its first byte set calls Stg_draw_slot_single(rec, a, step), step++ and wraps to 0 at 9; an unset
 * slot i gets that mask set when i < (signed f0F >> 1). */
void Stg_slot_emitter_single_step(StgRec *rec) {
    StgMove *t;
    Stg115570Slot *base;
    u32 i;
    /* kept as a signed byte: widening changes the code (the function shrinks by 4 bytes) */
    s8 f0F;

    base = (Stg115570Slot *)((u8 *)rec + 0x28); /* PS1-layout: four 2-byte entries from +0x28 */
    t = (StgMove *)Nearobj_lookup_id(rec->f0C);
    if (((StgRec *)t)->vel_x == 0) {
        rec->f08++;
        return;
    }
    f0F = rec->f0F;
    if (f0F < 0x40) {
        rec->f0F = f0F + 1;
    }
    ((SpiralRec *)rec)->x = *(u16 *)&t->pos.x;
    ((SpiralRec *)rec)->y = *(u16 *)&t->pos.y;
    ((SpiralRec *)rec)->z = *(u16 *)&t->pos.z;
    ((SpiralRec *)rec)->x += (rsin((u16)t->rot.y & 0xFFF) * 0x140) >> 12;
    i = 0; /* between the two calls, as in the original; the loop count is set here */
    ((SpiralRec *)rec)->z += (rcos((u16)t->rot.y & 0xFFF) * 0x140) >> 12;
    ((SpiralRec *)rec)->y -= 0x10;
    do {
        if (base[i].flags & 1) {
            Stg_draw_slot_single(rec, (u16)t->rot.y & 0xFFF, base[i].step);
            base[i].step += 1;
            if (base[i].step >= 9) {
                base[i].step = 0;
            }
        } else if (i < (u32)((s32)((u32)(u8)rec->f0F << 0x18) >> 0x19)) { /* unsigned byte load, then sign-extended shift: a plain (s8)f0F >> 1 loads with lb and differs */
            base[i].flags |= 1;
        }
        i++;
    } while (i < 4);
}

/* Builds a position: x = f1C + ((rsin((s16)arg1) * 0x1E * arg2) >> 12), z = f20 +
 * ((rcos((s16)arg1) * 0x1E * arg2) >> 12), y = f1E + arg2 * 4. Takes a packet from
 * Effect_take_sprite_primitive() and fills words 1, 3, 5, 7, 9 with constants, words 2 and 4 with the position,
 * word 6 = 0x40 - arg2 * 4 and word 8 = 0. Functest st0b_Stg_draw_slot_single (st0d Stg_draw_slot_single's twin). */
/* FAKEMATCH(ps1-split, carry-temp, edited body): p's two words read through PS1_GET_HALF_PAIR_WORD and its never-set p.w through PS1_RESIDUE (R1/R2, user 2026-11-19); the two words carried across the packet stores (refused 2026-11-02) */
void Stg_draw_slot_single(StgRec *rec, s32 angle, s8 dist) {
    StgFx *fx = (StgFx *)rec;
    StgPos p;
    s32 sx;
    s32 sz;
    s32 step;
    u32 *packet;
    u32 px;
    u32 pz;

    sx = rsin((s16)angle) * 0x1E;
    p.x = fx->f1C + ((sx * dist) >> 12);
    sz = rcos((s16)angle) * 0x1E;
    p.z = fx->f20 + ((sz * dist) >> 12);
    step = dist * 4;
    p.y = fx->f1E + step;
    packet = Effect_take_sprite_primitive();
    packet[1] = 0x2EF0A0A0;
    packet[3] = 0x3D484080;
    packet[5] = 0xE409F;
    packet[7] = 0x5F80;
    packet[9] = 0x5F9F;
    PS1_RESIDUE(p.w); /* the word copy below also reads p.w, which the original never writes (stack residue on the PS1) */
    /* device: carry temp across a store, refused 2026-11-02 */
    px = PS1_GET_HALF_PAIR_WORD(p.x, p.y);
    /* device: carry temp across a store, refused 2026-11-02 */
    pz = PS1_GET_HALF_PAIR_WORD(p.z, p.w);
    packet[6] = 0x40 - step;
    packet[8] = 0;
    packet[2] = px;
    packet[4] = pz;
}

extern u32 St0b_phased_sprite_fx_handlers[];

/* Runs the state handler of a stage record: calls the function that the table St0b_phased_sprite_fx_handlers holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void St0b_dispatch_phased_sprite_fx(ObjHdr *hdr) {
    PS1_FN(StgFn, St0b_phased_sprite_fx_handlers[((StgRec *)hdr)->f08])(((StgRec *)hdr));
}

extern u8 St0b_phased_sprite_fx_frame_bytes_22[];
extern u8 St0b_phased_sprite_fx_frame_bytes_23[];
extern u8 St0b_phased_sprite_fx_phase_frames[];
extern u8 St0b_phased_sprite_fx_sizes[];

/* The table passes the slot as a StgRec; this handler starts an effect record, so every access casts to StgFx (PS1-layout). */
void St0b_start_phased_sprite_fx(StgRec *r) {
    ((StgFx *)r)->f14 = 0x3DC8000A;
    ((StgFx *)r)->f18 = 0x2E808080;
    ((StgFx *)r)->flag = ((StgFx *)r)->flag | 2;
    ((StgFx *)r)->f22 = *St0b_phased_sprite_fx_frame_bytes_22;
    ((StgFx *)r)->f23 = *St0b_phased_sprite_fx_frame_bytes_23;
    ((StgFx *)r)->f24 = *St0b_phased_sprite_fx_sizes;
    ((StgFx *)r)->f0B = *St0b_phased_sprite_fx_phase_frames;
    ((StgFx *)r)->f0A = 0;
    ((StgFx *)r)->f09 = 0;
    ((StgFx *)r)->f08 = ((StgFx *)r)->f08 + 1;
    if (*(s8 *)&((StgFx *)r)->f0C != 0) {
        Sound_queue_command_at(0x9B, (StgPos *)((u8 *)r + 0x1C)); /* PS1-layout */
    }
    ((StgFx *)r)->f0D = ((StgFx *)r)->f1E;
}

/* The table passes the slot as a StgRec; this handler ages an effect record, so every access casts to StgFx (PS1-layout). */
void St0b_age_phased_sprite_fx(StgRec *r) {
    /* unused frame slot shared with the sibling functions Stg_sprite_fx_fade_shrink (in this unit): the same 32 B frame, registers saved at sp+24, unused local area sp+16..23, sp+28..31 */
    s32 pad[2]; /* unused: the original frame is 8 bytes larger */
    u32 i;

    ((StgFx *)r)->f09++;
    ((StgFx *)r)->f0B--;
    if (((StgFx *)r)->f0B == 0) {
        ((StgFx *)r)->f0A++;
        i = ((StgFx *)r)->f0A;
        if (i >= 6) {
            Pool_release_small_effect((u8 *)r);
            return;
        }
        ((StgFx *)r)->f0B = St0b_phased_sprite_fx_phase_frames[i];
        ((StgFx *)r)->f22 = St0b_phased_sprite_fx_frame_bytes_22[i * 2];
        ((StgFx *)r)->f23 = St0b_phased_sprite_fx_frame_bytes_23[i * 2];
        ((StgFx *)r)->f24 = St0b_phased_sprite_fx_sizes[((StgFx *)r)->f09];
        ((StgFx *)r)->f1E = (s8)((StgFx *)r)->f0D - (St0b_phased_sprite_fx_sizes[((StgFx *)r)->f09] >> 1);
    }
}

extern u32 St0b_anim_handlers[];

/* The animation record's per-frame step: its state table holds Stg_anim_start (0) and Stg_anim_update (1).
 * Runs the state handler of a stage record: calls the function that the table St0b_anim_handlers holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void Stg_anim_run(ObjHdr *hdr) {
    PS1_FN(StgFn, St0b_anim_handlers[((StgRec *)hdr)->f08])(((StgRec *)hdr));
}

extern u8 D_800AD168[]; /* main's image-word table */
extern u32 St0b_anim_scripts[];
s32 Stg_anim_advance(StgAnim *a);

/* Starts the animation script of the object (the script table St0b_anim_scripts, indexed by the script number script_id): the script address goes to both the first entry (script) and the current entry (entry),
 * the tick counter starts at 0 for the entry's duration, the current frame's image words are addressed from the first entry's frame index (Stg_anim_advance then runs the first step; a non-zero result
 * hands the object to Pool_defer_classC0_free), and the state f08 becomes 1. (It takes the StgRec * of the dispatch type StgFn and works on its StgAnim view. The cleared ticks_shown comes before the
 * duration store, as in the st15 copy: the matching form keeps the duration in a local.) */
void Stg_anim_start(StgRec *obj) {
    StgAnimCmd *first;
    u32 script;
    u32 ticks;

    script = St0b_anim_scripts[((StgAnim *)obj)->script_id];
    ((StgAnim *)obj)->entry = script;
    ((StgAnim *)obj)->script = script;
    ticks = PS1_P(StgAnimCmd, ((StgAnim *)obj)->entry)->dur;
    ((StgAnim *)obj)->ticks_shown = 0;
    ((StgAnim *)obj)->entry_ticks = ticks;
    first = PS1_P(StgAnimCmd, ((StgAnim *)obj)->script);
    ((StgAnim *)obj)->cur_image = PS1_A(D_800AD168) + (first->lo + ((u32)first->hi << 8)) * 2;
    if (Stg_anim_advance((StgAnim *)obj)) {
        Pool_defer_classC0_free((u8 *)obj);
    }
    ((StgAnim *)obj)->mode = 1;
}

void Stg_anim_palette_step(StgAnim *);
/* State 1 of the animation record (after Stg_anim_start): ticks, Stg_anim_advance at the end of an entry, the palette step.
 * f0D++; when f0C < f0D (both signed bytes) and Stg_anim_advance(rec) is nonzero:
 * Pool_defer_classC0_free(rec). Always ends with Stg_anim_palette_step(rec). */
void Stg_anim_update(StgRec *rec) {
    rec->f0D++;
    if (rec->f0C < (s8)rec->f0D) {
        if (Stg_anim_advance((StgAnim *)rec)) {
            Pool_defer_classC0_free((u8 *)rec);
        }
    }
    Stg_anim_palette_step((StgAnim *)rec);
}

extern u16 St0b_anim_palette_bases[];
extern u16 St0b_anim_palette_counts[];
extern u16 St0b_anim_palette_fades[];

/* Per-frame step of an animation slot (called by Stg_anim_update): the script number (byte +3) selects a row of three halfwords in St0b_anim_palette_bases: the index of the first
 * halfword of the slot's area in main's image-word table D_800AD168, the number of halfwords, and a blend flag. With the flag set every halfword of the image at the address
 * in +0x14 is blended toward the one at the address in +0x18: each 5-bit channel moves by fD of fC ticks, and the result is stored with bit 15 set. With the flag clear
 * the halfwords at the address in +0x14 are copied into the area in blocks of 32 bytes (Memory_copy_blocks32), only when the tick fD is 0. */
void Stg_anim_palette_step(StgAnim *a) {
    /* unused frame slot shared with the sibling Stg_anim_palette_step functions (st00 sprite_palette_anim.c and the others): the same 48 B frame,
     * ra saved at sp+40 and nothing else live in it, so the original frame is 0x10 bytes larger than the live locals need (kept for the match) */
    s32 pad[4];
    s32 base = St0b_anim_palette_bases[a->script_id * 3];
    s32 fade = St0b_anim_palette_fades[a->script_id * 3];
    s32 n = St0b_anim_palette_counts[a->script_id * 3];
    if (fade != 0) {
        s32 i;
        for (i = 0; i < n; i++) {
            s32 t = a->ticks_shown; /* read in the loop, as in the st00 sibling */
            s32 p = PS1_P(u16, a->prev_image)[i];
            s32 q = PS1_P(u16, a->cur_image)[i];
            s32 r = p & 0x1F;
            s32 g = (p & 0x3E0) >> 5;
            s32 bl = (p & 0x7C00) >> 10;
            s32 d = a->entry_ticks;
            r += (((q & 0x1F) - r) * t) / d;
            g += (((((q & 0x3E0) >> 5)) - g) * t) / d;
            bl += (((((q & 0x7C00) >> 10)) - bl) * t) / d;
            /* shifted as u32 (the interpolated channel can go negative, and a signed << of that is UB); the (s32) on the green term keeps the ~0x7FFF OR signed, as in st00 */
            *(u16 *)(D_800AD168 + (base + i) * 2) = r | ((s32)((u32)g << 5) | ~0x7FFF) | ((u32)bl << 10);
        }
        return;
    }
    if (a->ticks_shown == 0) {
        Memory_copy_blocks32(PS1_P(u8, a->prev_image), D_800AD168 + base * 2, n / 16);
    }
}

/* Moves the animation record to its next command (called by Stg_anim_update); -1 when the list has ended.
 * Animation step: prev_image = cur_image, then by the signed ctl byte of the current entry: ctl
 * == -1 returns -1 when entry_ticks == ticks_shown (otherwise the entry stays); other negative
 * ctl sets entry = script + (ctl & 0x7F) * 4; ctl >= 0 advances entry by 4. Then entry_ticks =
 * the entry's dur, ticks_shown = 0, cur_image = D_800AD168 + (lo + (hi << 8)) * 2, return 0. */
s32 Stg_anim_advance(StgAnim *a) {
    StgAnimCmd *c;
    s8 ctl; /* s8: an s32 gives 9 differing lines (180 -> 172 B) */
    c = PS1_P(StgAnimCmd, a->entry);
    a->prev_image = a->cur_image;
    ctl = c->ctl;
    if (ctl < 0) {
        if (ctl == -1) {
            if (a->entry_ticks == a->ticks_shown) {
                return -1;
            }
        } else {
            a->entry = a->script + (ctl & 0x7F) * 4;
        }
    } else {
        a->entry = a->entry + 4;
    }
    c = PS1_P(StgAnimCmd, a->entry);
    a->entry_ticks = c->dur;
    a->ticks_shown = 0;
    a->cur_image = PS1_A(D_800AD168) + (c->lo + ((u32)c->hi << 8)) * 2;
    return 0;
}

extern u32 St0b_lake_boat_encounter_handlers[];

/* Runs the state handler of a stage record: calls the function that the table St0b_lake_boat_encounter_handlers holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void St0b_dispatch_lake_boat_encounter(ObjHdr *hdr) {
    PS1_FN(StgFn, St0b_lake_boat_encounter_handlers[((StgRec *)hdr)->f08])(((StgRec *)hdr));
}

void Hud_row5_setup(s16, s16, u8);
void St0b_spawn_kind_12_actor(StgRec *parent);
void St0b_spawn_kind_C_actor(StgRec *);
/* Setup flags and health used by the encounter initializer. */
extern u8 D_800A395E[];
extern u8 D_800C1B93[];
extern u32 St0b_kind_12_actor;

/* Initialize the encounter, selected flags and the player start state.
 * The third argument of Hud_row5_setup is u8 (read with lbu). */
void Stg_setup_lake_boat_encounter(StgRec *rec) {
    PL_WORK *pl;
    StgRec *stage;

    if ((Sce_flag_test(0x1D) != 0) || (D_800C1B62[0] != 5)) {
        rec->f08 = 2;
        return;
    }
    if (D_800C4C48[0] == 0) {
        stage = PS1_P(StgRec, *PS1_P(u32, Stage_class_60_kind_table + 0x48));
        *PS1_P(s16, PS1_A(D_800C1C84)) = 0; /* PS1-layout */
        D_800C1B6E = stage->f08 * 0x10;
        rec->f06 |= 0x20;
        if (Sce_flag_test(0x1B) == 0) {
            D_800C1B6C = D_800C1B6E;
            rec->f03 = 0;
        } else {
            if (Sce_flag_test(0x1C) == 0) {
                rec->f03 = 1;
                Sce_flag_set(0x1C);
                Fade_start_task(2);
            } else {
                rec->f03 = 2;
                D_800C1B6C = D_800C1B6E;
            }
            Sound_queue_command(0x10, 0, 0);
        }
        Sound_queue_command(0x100, 0, 0);
        Hud_row5_setup(0, 0, PS1_P(StgRec, *PS1_P(u32, Stage_class_60_kind_table + 0x48))->state);
        St0b_spawn_kind_12_actor(rec);
        if (rec->f03 != 0) {
            St0b_spawn_kind_C_actor(rec);
        }
        pl = (PL_WORK *)Player_work;
        pl->f449 = -1;
        pl->f00 |= 3;
        if (rec->f03 == 0) {
            pl->pos.x = 0x3200;
            pl->pos.y = -0x262;
            pl->pos.z = 0x400;
            pl->rot.y = 0x400;
        } else {
            pl->pos.x = 0xA00;
            pl->pos.y = -0x262;
            pl->pos.z = -0x2000;
            pl->rot.y = 0x600;
        }
        pl->rot.z = 0;
        pl->rot.x = 0;
        pl->fix.x = (u32)(s32)pl->pos.x << 16;
        pl->fix.y = (u32)(s32)pl->pos.y << 16;
        pl->fix.z = (u32)(s32)pl->pos.z << 16;
        pl->pos2 = pl->pos;
        pl->fix2 = pl->fix;
        pl->rot2 = pl->rot;
        pl->carry = 1;
        pl->f74 = 0;
        pl->carry_addr = St0b_kind_12_actor;
        rec->f1C = 0;
        D_800A395E[0] = 1;
        D_800C1B93[0] = 1;
        rec->f08 = 1;
        rec->f0C = 0;
        switch (rec->f03) {
        case 0:
            rec->f09 = 0;
            break;
        case 1:
            rec->f09 = 2;
            break;
        case 2:
            rec->f09 = 4;
            break;
        }
        rec->state = 0;
        rec->f0B = 0;
    }
}

extern u32 St0b_lake_boat_encounter_mode_handlers[];

/* Slot 1 of St0b_lake_boat_encounter_handlers (run by f08): runs the lake sequence's step by f09 (Stg_lake_step_spawn_waves, ..., Stg_lake_step_hud_encounter).
 * Runs the state handler of a stage record: calls the function that the table St0b_lake_boat_encounter_mode_handlers holds at the record's byte f09 (offset 0x09), with the record as its argument. */
void Stg_lake_step_run(StgRec *obj) {
    PS1_FN(StgFn, St0b_lake_boat_encounter_mode_handlers[obj->f09])(obj);
}

/* Hands the record `rec` back to the 0x24-byte actor pool at Pool_classC0_records: one call of Pool_defer_classC0_free, which marks its slot for deferred release (a pending bit, masked by the in-use word) and clears its first byte; Pool_flush_pending_frees frees the slot later. */
void St0b_defer_record_24_free_6A68(StgRec *rec) {
    Pool_defer_classC0_free((u8 *)rec);
}
