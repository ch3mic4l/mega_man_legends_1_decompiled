#include "common.h"
#include "ps1ptr.h"
#include "psyq/libgte.h"
#include "stgturn.h"
#include "stgmove.h"
#include "ovl/stgrec.h"
#include "ovl/titlectl.h"
#include "stgqueue.h"
#include "scene.h"
#include "psyq/libc.h"
#include "memmap.h"
#include "playerpos.h"
#include "plwork.h"
#include "ovl/stganim.h"
#include "gte.h"
#include "objhdr.h"
#include "stgreq_ids.h"
#include "stage_id.h"
void Stg_actor_reaction_turn_quarter(StgRec *arg0);
void Pool_release_small_effect(u8 *arg0);
s16 Stg_near_move_speed(StgRec *, s32);
void Moji_work_stop_all(void);
s32 Moji_start_stage_message(s32, s32);
extern s8 D_800C1B10;
void Stg_actor_enter_phase1_clip_0F(void *arg0);
void Pool_defer_classC0_free(u8 *arg0);
void Pool_defer_class20_free(u8 *arg0);
void Pool_defer_classE0_free(u8 *arg0);
void Pool_defer_class60_free(u8 *arg0);
void Pool_defer_class40_free(u8 *arg0);
extern u8 St13_pool_20_handler_rows[];
extern u8 St13_pool_40_handler_rows[];
extern u8 St13_pool_60_handlers[];
extern u8 St13_stage_effect_kind_handlers[];
extern u8 St13_pool_C0_handlers[];
extern u8 St13_pool_E0_handlers[];
void Stg_install_kind_handlers(void);
void Stg_area_start_transition_0_on_flag_7B0(TitleCtl *);
void St13_idle_area_0A_and_0D(TitleCtl *);
void Scene_spawn_list(void *);
extern u8 St13_area_11_spawn_list[];
void St13_spawn_list_set_FF_72A4_11(TitleCtl *);
void St13_clear_scene_flags_621_to_63A(void);
extern s32 St13_area_12_spawn_list;
void St13_start_entry_script_and_clear_scene_flags(TitleCtl *);
s32 Stg_flag_1FF_set(TitleCtl *);
void Sce_flag_clear(u32 arg0);
extern u32 St13_actor_chaser_handlers[];
void St13_dispatch_actor_chaser(ObjHdr *arg0);
void Stg_actor_idle_until_hit(StgRec *);
void Stg_actor_anim_then_return_to_chase(StgRec *);
void Stg_dispatch_zero_or_other_state(StgRec *arg0);
void Stg_actor_chase_lead_in(StgRec *);
void Stg_actor_chase_player(StgRec *);
void Stg_dispatch_zero_or_other_state_b(StgRec *arg0);
void Stg_step_actor_chaser_mode_03_idle(StgRec *);
void Stg_actor_charge_until_anim_end(StgRec *);
void Stg_actor_turn_until_anim_end(StgRec *);
void Stg_dispatch_zero_or_other_state_c(StgRec *arg0);
extern u32 St13_actor_chaser_knockdown_handlers[];
void Stg_dispatch_state(StgRec *arg0);
void Stg_actor_return_to_chase(u8 *arg0);
void St13_defer_class40_free_1D1C(StgRec *arg0);
extern u32 St13_spark_emitter_handlers[];
void St13_dispatch_spark_emitter(ObjHdr *arg0);
void Stg_throwable_set_break_fx(StgRec *arg0, StgFx *arg1);
void Stg_fill_position_effect_19(StgRec *arg0, StgFx *arg1);
extern u32 St13_enemy_shot_handlers[];
void St13_dispatch_enemy_shot(ObjHdr *arg0);
void Stg_enemy_shot_release(StgRec *arg0);
extern u32 St13_leaper_handlers[];
void St13_dispatch_leaper(ObjHdr *arg0);
void Stg_leaper_tilt_forward(StgRec *);
void Stg_leaper_walk_step(StgRec *);
void Stg_dispatch_zero_or_other_state_d(StgRec *arg0);
void Stg_leaper_turn_to_player(StgRec *);
void Stg_leaper_approach_step(StgRec *);
void Stg_dispatch_zero_or_other_state_e(StgRec *arg0);
void Stg_leaper_leap_air(StgRec *);
void Stg_leaper_leap_rebound_fall(StgRec *);
void Stg_dispatch_zero_or_other_state_f(StgRec *arg0);
void St13_defer_record_10C_free_45F8(StgRec *arg0);
extern u32 St13_sprite_fx_handlers[];
void St13_dispatch_sprite_fx(ObjHdr *arg0);
void Stg_sprite_fx_fade_shrink(StgRec *arg0);
extern u32 St13_fx_subtype_handlers[];
void Stg_dispatch_subtype(ObjHdr *arg0);
extern u32 St13_wandering_spark_handlers[];
void St13_dispatch_wandering_spark(StgFx *arg0);
extern u32 St13_watch_handlers[];
void St13_dispatch_watch(ObjHdr *arg0);
extern u32 St13_object_subtype_handlers[];
void Stg_dispatch_subtype_b(ObjHdr *arg0);
extern u32 St13_entry_object_handlers[];
void St13_dispatch_entry_object(StgFx *arg0);
void St13_defer_classE0_free_5EF4(StgRec *arg0);
extern u32 St13_burst_object_handlers[];
void St13_dispatch_burst_object(StgFx *arg0);
extern u32 St13_burst_object_phase_handlers[];
void Stg_dispatch_held_burst_phase(StgRec *arg0);
void St13_defer_classE0_free_69F4(StgRec *arg0);
void St13_dispatch_burst_object_b(StgFx *arg0);
void Stg_step_subtype_3_idle(StgFx *arg0);
extern u32 St13_player_contact_state_handlers[];
void Stg_player_contact_state_run(StgRec *arg0);
void Stg_player_contact_idle_after_tip_over(StgRec *arg0);
void Stg_player_contact_release(StgRec *arg0);
void Stg_step_subtype_5_idle(StgFx *arg0);
void St13_defer_classE0_free_7318(StgRec *);
void Stg_hit_switch_idle_unpressed(StgRec *);
void Stg_obj_child_release(u8 *arg0);
extern u32 St13_player_area_trigger_handlers[];
void St13_dispatch_player_area_trigger_states(ObjHdr *arg0);
void Stg_obj_squash_init(StgRec *arg0);
extern u32 St13_near_actor_handlers[];
void Stg_near_actor_run(ObjHdr *arg0);
void Stg_near_actor_release(StgRec *arg0);
extern u32 St13_idle_state_handlers[];
void Stg_idle_run(StgRec *arg0);
extern u8 St13_idle_wait_delays[][16];
s32 Stg_near_stand_anim(s32);
void Stg_idle_wait_start(StgRec *arg0);
s32 Stg_near_action_anim(s32);
void Stg_idle_wait(StgRec *arg0);
void Stg_idle_action_end(StgRec *arg0);
void Stg_idle_anim_wait(StgRec *arg0);
extern u32 St13_near_mode1_state_handlers[];
void Stg_near_mode1_run(StgRec *arg0);
void Stg_near_mode1_begin(StgRec *arg0);
extern u8 St13_near_mode1_delays[][16];
extern u8 St13_near_mode1_action_choices[];
s32 Stg_near_walk_anim(u8);
extern u8 St13_near_mode1_turn_delays[];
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
extern u32 St13_near_mode2_state_handlers[];
void Stg_near_mode2_run(StgRec *arg0);
void Stg_near_mode2_begin(StgRec *arg0);
extern u8 St13_near_mode2_delays[][16];
extern u8 St13_near_mode2_action_choices[];
void Stg_near_mode2_pick(StgRec *arg0);
void Stg_near_mode2_wait(StgRec *arg0);
void Stg_near_mode2_turn_around(StgRec *arg0);
void Stg_near_mode2_blocked_wait(StgRec *arg0);
extern u32 St13_wander_state_handlers[];
void Stg_wander_run(StgRec *arg0);
void Stg_wander_init(StgRec *arg0);
void Stg_wander_wait(StgRec *arg0);
void Stg_wander_circle(StgRec *arg0);
void Stg_wander_turn(StgRec *arg0);
void Stg_wander_turn_away(StgRec *arg0);
extern u32 St13_near_mode4_step_handlers[];
void Stg_near_mode4_run(StgRec *arg0);
void Player_post_request(s32, s32, s32, s32);
void Stg_near_mode4_face_begin(StgRec *arg0);
extern u32 D_80098A58;
extern s8 D_800987B0[];
void Stg_near_mode4_face_track(StgRec *arg0);
void Stg_near_mode4_face_anim_wait(StgRec *arg0);
u8 Stg_near_face_skip_turn_back(StgRec *);
void Stg_near_mode4_face_end(StgRec *arg0);
extern u32 St13_near_mode5_step_handlers[];
void Stg_near_mode5_run(StgRec *arg0);
void Stg_near_mode5_face_begin(StgRec *arg0);
void Stg_near_mode5_face_track(StgRec *arg0);
void Stg_near_mode5_face_end(StgRec *arg0);
extern u32 St13_near_mode6_step_handlers[];
void Stg_near_mode6_run(StgRec *arg0);
void Stg_near_mode6_begin(StgRec *arg0);
void Stg_near_mode6_behind_wait(StgRec *arg0);
void Stg_near_mode6_behind_end(StgRec *arg0);
extern u32 St13_near_mode7_step_handlers[];
void Stg_near_mode7_run(StgRec *arg0);
u32 Camera_is_blending(void);
void Stg_near_mode7_request_post(StgRec *arg0);
s32 Camera_move_end_scene_restore(void);
void Stg_near_mode7_face_track(StgRec *arg0);
void Stg_near_mode7_play_wait(StgRec *arg0);
extern u8 D_800B51B9;
extern u8 D_800B51BA;
void Stg_near_mode7_face_end(StgRec *arg0);
extern u32 St13_near_mode8_step_handlers[];
void Stg_near_mode8_run(StgRec *arg0);
void Stg_near_mode8_face_begin(StgRec *arg0);
void Stg_near_mode8_face_track(StgRec *arg0);
void Stg_near_mode8_face_end(StgRec *arg0);
extern u32 D_800B5334;
void Stg_near_selected_mode_set(StgRec *arg0);
extern u8 St13_near_walk_speeds[];
void St13_defer_record_3C0_free_C400(StgRec *arg0);
void Stg_actor_variant_release(StgRec *arg0);
void Stg_actor_patrol_wait_timer(StgRec *arg0);
void Stg_actor_approach_return_after_wait(StgRec *arg0);
extern u32 St13_close_range_states[];
void Stg_dispatch_state_b(StgRec *arg0);
void Stg_actor_close_wait_event(StgRec *arg0);
void Stg_actor_close_ramp_up(StgRec *arg0);
void Stg_actor_close_ramp_down(StgRec *arg0);
void Stg_actor_hop_start(StgRec *arg0);
void Stg_actor_reaction_turn_hold_tint(StgRec *arg0);
extern u32 St13_ground_obj_mode5_handlers[];
void Stg_ground_obj_mode5_run(StgRec *arg0);
void St13_defer_record_3C0_free_09F0(StgRec *arg0);
void Stg_walker_enter_step(StgRec *arg0);
void St13_defer_class40_free_1E70(StgRec *arg0);
extern u8 St13_script_cursor1_position;
extern u8 St13_script_cursor1_byte;
extern s8 St13_script_cursor1_byte_copy;
extern u32 St13_script_cursor1_scripts[];
extern u32 St13_script_cursor1_script;
void Stg_script_cursor1_select(s32 arg0);
extern u8 St13_script_cursor2_position;
extern u8 St13_script_cursor2_byte;
extern s8 St13_script_cursor2_byte_copy;
extern u32 St13_script_cursor2_scripts[];
extern u32 St13_script_cursor2_script;
void Stg_script_cursor2_select(s32 arg0);
void func_801138B8(void);
void Stg_run_row_handler(StgHdlRec *arg0);
extern u32 St13_anim_handlers[];
void Stg_anim_run(ObjHdr *arg0);
s32 Stg_anim_advance(StgAnim *a);
void Stg_anim_palette_step(StgAnim *);
void Stg_anim_update(StgRec *arg0);
s32 Actor_end_check(u8 *);
void Stg_tile_event_post_request(void);
extern u32 St13_tile_scripts[];
void Stg_tile_script_step(StgRec *arg0);
void Actor_work_clear(u8 *);
/* The same function as the st1b and st03 copies of Stg_tile_script_event_run: one masked instruction fingerprint (tools/families.py),
 * 344 bytes each; not byte-identical (the three raw hashes differ in their call and data addresses). */
/* Runs the player and actor sequence through Stg_tile_script_step and waits
 * on D_80098A58 before picking a script from St13_tile_scripts. Calls
 * Actor_work_clear for the player and clears event flag 0x60D at the end. */
void Stg_tile_script_event_run(StgRec *rec) {
    PL_WORK *pl = (PL_WORK *)Player_work;

    switch (rec->f09) {
    case 0:
        if (Actor_end_check((u8 *)pl) != 0) {
            pl->kind = 3;
            pl->f09 = 0;
            pl->f448 = 0x30;
            STG_SET_BYTE_QUAD(pl->f0C, pl->f0D, pl->f0E, pl->f0F, 0, 0, 0, 0);
            rec->f09 += 1;
        }
        return;
    case 2:
        Stg_tile_event_post_request();
        rec->f09 += 1;
        return;
    case 3:
        if (!(D_80098A58 & 0x08000000)) {
            rec->f0C = 2;
            rec->f0D = 0;
            rec->f0E = *PS1_P(u8, St13_tile_scripts[rec->f0C]);
            rec->f09 += 1;
        }
        return;
    case 1:
    case 4:
        Stg_tile_script_step(rec);
        if (rec->f0D == 4) {
            rec->f09 += 1;
        }
        return;
    case 5:
        Actor_work_clear((u8 *)pl);
        pl->f00 |= 2;
        Sce_flag_clear(0x60DU);
        rec->f0C = 1;
        rec->f0D = 0;
        rec->f0E = *PS1_P(u8, St13_tile_scripts[rec->f0C]);
        rec->f08 = 1;
        return;
    default:
        return;
    }
}

s32 *Stage_node_pair_read(s32 *arg0, s32 arg1, s32 arg2, s32 arg3);
u8 *Table_copy_row8(u8 *arg0, u32 arg1, s32 arg2);
void Table_set_row8(s32 (*arg0)[2], s32 arg1, s32 *arg2);
extern u8 St13_tile_script_pair_indices[];
extern u8 St13_tile_script_uv_rows[][8];

/* One tick of a tile script (byte pairs at St13_tile_scripts[f0C], pair f0D; f0E ticks left, reloaded from the script's first byte):
 * a pair whose first byte is 0 stops it, 0xFF loops it to the start. Copies the current tile's 8-byte UV row of St13_tile_script_uv_rows
 * into row 0 of pair St13_tile_script_pair_indices[f03] of node f20 (Stage_node_pair_read, Table_copy_row8, Table_set_row8). Mode 1 of St13_tile_script_plain_states; also steps 1 and 4 of Stg_tile_script_event_run. */
void Stg_tile_script_step(StgRec *rec) {
    u8 uvs[8];
    s32 pair_info[4];
    u8 *entry;

    /* PS1-layout: entry walks the script's byte pairs (a go/stop/loop byte, then the tile index entry[1]) by 2 */
    entry = PS1_P(u8, St13_tile_scripts[rec->f0C]) + rec->f0D * 2;
    if (*entry != 0) {
        Stage_node_pair_read(pair_info, rec->f20, 0, St13_tile_script_pair_indices[rec->f03]);
        rec->f0E = rec->f0E - 1;
        if ((s8)rec->f0E == 0) { /* narrow test: the plain u8 compare masks with andi, the original shifts left 24 */
            entry += 2;
            rec->f0D = (u8)rec->f0D + 1;
            if (*entry == 0xFF) {
                rec->f0D = 0;
                entry = PS1_P(u8, St13_tile_scripts[rec->f0C]);
            } else if (*entry == 0) {
                return;
            }
            rec->f0E = *PS1_P(u8, St13_tile_scripts[rec->f0C]);
        }
        Table_copy_row8(uvs, pair_info[2], 0);
        /* PS1-layout: entry[1] is the tile index (read as s8), the row of St13_tile_script_uv_rows copied into uvs[0..7] */
        uvs[0] = St13_tile_script_uv_rows[(s8)entry[1]][0];
        uvs[1] = St13_tile_script_uv_rows[(s8)entry[1]][1];
        uvs[2] = St13_tile_script_uv_rows[(s8)entry[1]][2];
        uvs[3] = St13_tile_script_uv_rows[(s8)entry[1]][3];
        uvs[4] = St13_tile_script_uv_rows[(s8)entry[1]][4];
        uvs[5] = St13_tile_script_uv_rows[(s8)entry[1]][5];
        uvs[6] = St13_tile_script_uv_rows[(s8)entry[1]][6];
        uvs[7] = St13_tile_script_uv_rows[(s8)entry[1]][7];
        Table_set_row8((s32 (*)[2])PS1_P(s32, (u32)pair_info[2]), 0, (s32 *)uvs);
    }
}

s32 Stg_tile_event_choices_done(void);
s32 Sce_flag_test(u32 arg0);
void Sce_flag_set(u32 n);
extern s8 D_800C1B88;
/* If Stg_tile_event_choices_done() (low byte) is nonzero: when Sce_flag_test(0x235) is 0, Player_post_request(0, 2, 0,
 * 1), Sce_flag_set with 0x7E5, 0x7E6, 0x7E7, 0x235 and 0x212, D_800C1B88 = 0 and return; when
 * that flag is set, Player_post_request(0, 2, 0, 2). If it is zero, Player_post_request(0, 2, 0, 0x22). */
void Stg_tile_event_post_request(void) {
    /* `& 0xFF` kept: without it 4 differing lines (168 -> 164 B) (formlint) */
    if (Stg_tile_event_choices_done() & 0xFF) {
        if (Sce_flag_test(0x235U) == 0) {
            Player_post_request(0, 2, 0, 1);
            Sce_flag_set(0x7E5U);
            Sce_flag_set(0x7E6U);
            Sce_flag_set(0x7E7U);
            Sce_flag_set(0x235U);
            Sce_flag_set(0x212U);
            D_800C1B88 = 0;
            return;
        }
        Player_post_request(0, 2, 0, 2);
    } else {
        Player_post_request(0, 2, 0, 0x22);
    }
}

extern s8 Game_stage[];
s32 Stage_choice_get_for_stage(s32 arg0, s32 arg1);
/* Returns 0 when Game_stage[0] == STAGE_CLOZER_RUINS, when Sce_flag_test(0x214) is nonzero, when
 * Sce_flag_test(0x52) is 0, when Sce_flag_test(0x522) is 0, or when Stage_choice_get_for_stage(6, 0xFC) != 3;
 * otherwise returns Stage_choice_get_for_stage(6, 0x120) == 3. */
s32 Stg_tile_event_choices_done(void) {
    if (Game_stage[0] == STAGE_CLOZER_RUINS) {
        goto ret_zero;
    }
    if (Sce_flag_test(0x214U) != 0) {
        return 0;
    }
    if (Sce_flag_test(0x52U) == 0) {
        return 0;
    }
    if (Sce_flag_test(0x522U) == 0) {
        goto ret_zero;
    }
    if (Stage_choice_get_for_stage(6, 0xFC) == 3) {
        goto ret_test;
    }
ret_zero:
    return 0;
ret_test:
    return Stage_choice_get_for_stage(6, 0x120) == 3;
}

extern u32 St13_five_tile_animation_handlers[];

/* Runs the state handler of a stage record: calls the function that the table St13_five_tile_animation_handlers holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void St13_dispatch_five_tile_animation(ObjHdr *hdr) {
    StgRec *obj = (StgRec *)hdr;
    PS1_FN(StgFn, St13_five_tile_animation_handlers[obj->f08])(obj);
}

s32 Stage_hed_find_node(s32 arg0);
extern u8 St13_tile_strip_0_ticks;
extern u8 St13_tile_strip_1_ticks[];
extern u8 St13_tile_strip_2_ticks[];
extern u8 St13_tile_strip_3_ticks[];
extern u8 St13_tile_strip_4_ticks[];

/* Mode 0 of the five-tile animation (f08 table St13_five_tile_animation_handlers): resolves HED nodes 0x130000 (f1C) and 0x130200 (f20)
 * with Stage_hed_find_node, releasing the record (Pool_defer_classC0_free) when either is missing; else clears the five frame
 * indices +0x0C..+0x10, seeds the tick counters +0x11..+0x15 from each strip's first entry and steps to mode 1. */
void Stg_five_tile_anim_init(StgRec *rec) {
    u8 *record_bytes;
    s32 first_node;
    s32 second_node;

    record_bytes = (u8 *)rec; /* PS1-layout */
    first_node = Stage_hed_find_node(0x130000);
    rec->f1C = first_node;
    if ((first_node == 0) || (second_node = Stage_hed_find_node(0x130200), rec->f20 = second_node, (second_node == 0))) {
        Pool_defer_classC0_free((u8 *)rec);
        return;
    }
    /* PS1-layout: record offsets 0x0C, 0x0D and 0x10..0x15 stay raw (f0C/f0D are s8 in StgRec and 0x10..0x15 lie over f10 and pos; unsigned bytes here). */
    record_bytes[0xD] = 0;
    record_bytes[0x10] = 0;
    rec->f0F = 0;
    rec->f0E = 0;
    record_bytes[0xC] = 0;
    record_bytes[0x11] = St13_tile_strip_0_ticks;
    record_bytes[0x12] = St13_tile_strip_1_ticks[record_bytes[0xD] * 2];
    record_bytes[0x13] = St13_tile_strip_2_ticks[rec->f0E * 2];
    record_bytes[0x14] = St13_tile_strip_3_ticks[rec->f0F * 2];
    /* 2026-11-02 field-order ruling: neither moved statement reads a field the other writes. */
    record_bytes[0x15] = St13_tile_strip_4_ticks[record_bytes[0x10] * 2]; /* PS1-layout: animation countdown byte +0x15 */
    rec->f08 = rec->f08 + 1;
}

typedef struct {
    u8 frame;
    u8 time;
} AnimStep;
PS1_LAYOUT(AnimStep, 2);
extern AnimStep St13_tile_strip_frames[][29];
extern u8 St13_tile_strip_u_bases[][4];
extern u8 St13_tile_strip_rows[];
extern u8 St13_tile_strip_node_indices[];

/* Mode 1 of the five-tile animation (f08 table St13_five_tile_animation_handlers): for each strip i of five, counts its ticks (+0x11 + i) down and
 * at 0 takes the next (frame, ticks) entry (+0x0C + i; 0xFF loops). It then rewrites the four U bytes of the strip's UV row
 * in pair 2 of node f1C or f20 as the base U + frame * 64 (Stage_node_pair_read, Table_copy_row8, Table_set_row8). */
void Stg_five_tile_anim_step(StgRec *rec) {
    u8 uvs[8];
    s32 pair_info[4];
    s16 strip_count; /* asm: `sll v0,s3,16; sra s1,v0,16` narrows the counter (s3/s1) that an addiu steps */
    s32 strip;
    u8 *strip_bytes;

    strip_count = 0; /* narrow s16 counter strip_count with a separate widened copy strip, as the original keeps both registers */
    do {
        strip = strip_count;
        strip_bytes = (u8 *)rec + strip; /* PS1-layout */
        /* PS1-layout: strip_bytes is the byte-strided animation state of the strip: strip_bytes[0xC] frame index, strip_bytes[0x11] frame countdown */
        strip_bytes[0x11] = strip_bytes[0x11] - 1;
        if (strip_bytes[0x11] == 0) {
            strip_bytes[0xC] = strip_bytes[0xC] + 1; /* PS1-layout */
            if (St13_tile_strip_frames[strip][strip_bytes[0xC]].frame == 0xFF) { /* PS1-layout */
                strip_bytes[0xC] = 0; /* PS1-layout */
            }
            strip_bytes[0x11] = St13_tile_strip_frames[strip][strip_bytes[0xC]].time; /* PS1-layout */
            Stage_node_pair_read(pair_info, *(s32 *)((u8 *)rec + St13_tile_strip_node_indices[strip] * 4 + 0x1C) /* PS1-layout */, 0, 2);
            Table_copy_row8(uvs, pair_info[2], St13_tile_strip_rows[strip]);
            uvs[0] = St13_tile_strip_u_bases[strip][0] + ((u32)St13_tile_strip_frames[strip][strip_bytes[0xC]].frame << 6); /* PS1-layout */
            uvs[2] = St13_tile_strip_u_bases[strip][1] + ((u32)St13_tile_strip_frames[strip][strip_bytes[0xC]].frame << 6); /* PS1-layout */
            uvs[4] = St13_tile_strip_u_bases[strip][2] + ((u32)St13_tile_strip_frames[strip][strip_bytes[0xC]].frame << 6); /* PS1-layout */
            uvs[6] = St13_tile_strip_u_bases[strip][3] + ((u32)St13_tile_strip_frames[strip][strip_bytes[0xC]].frame << 6); /* PS1-layout */
            Table_set_row8((s32 (*)[2])PS1_P(s32, (u32)pair_info[2]), St13_tile_strip_rows[strip], (s32 *)uvs);
        }
        strip_count++;
    } while (strip_count < 5);
}

extern u32 St13_life_refill_handlers[];

/* Runs the state handler of a stage record: calls the function that the table St13_life_refill_handlers holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void St13_dispatch_life_refill(ObjHdr *hdr) {
    StgRec *obj = (StgRec *)hdr;
    PS1_FN(StgFn, St13_life_refill_handlers[obj->f08])(obj);
}

/* Sets f08 = 1. */
/* Sets the mode byte f08 to 1. */
void Stg_set_mode_1(StgRec *rec) {
    rec->f08 = 1;
}

/* Mode 1 of the life-refill event (f08 table St13_life_refill_handlers): waits for scene flag 0x60C, then mode 2 from step 0. */
void Stg_life_refill_wait_flag(StgRec *rec) {
    if (Sce_flag_test(0x60CU) != 0) {
        rec->f08 = 2;
        rec->f09 = 0;
    }
}

void Player_change_life(s32 arg0, s32 arg1);
void Sound_queue_command(u16 arg0, s32 arg1, s32 arg2);
s32 Moji_start_slot_message(s32 slot, u32 text, s32 entry);
extern s32 D_8008CE04;
extern s32 D_8008CE3C;

/* Mode 2 of the life-refill event (f08 table St13_life_refill_handlers): takes the player into a scripted state (kind 3), plays its animations
 * 0x30, 0x36 and 0x35 around two messages (Moji_start_slot_message, sound 0x13F) and refills its life to life_max
 * (Player_change_life); when the text ends hands the player back, returns to mode 1 and clears scene flag 0x60C. */
void Stg_life_refill_run(StgRec *rec) {
    PL_WORK *pl = (PL_WORK *)Player_work;

    switch (rec->f09) {
    case 0:
        if (Actor_end_check((u8 *)pl) != 0) {
            pl->kind = 3;
            pl->f09 = 0;
            STG_SET_BYTE_QUAD(pl->f0C, pl->f0D, pl->f0E, pl->f0F, 0, 0, 0, 0);
            rec->f09++;
        }
        break;
    case 1:
        pl->f448 = 0x30;
        rec->f09++;
        break;
    case 2:
        if (!(D_80098A58 & 0x08000000)) {
            pl->f448 = 0x36;
            Moji_start_slot_message(0, D_8008CE04, -1);
            Sound_queue_command(0x13F, 0, 0);
            rec->f09++;
        }
        break;
    case 3:
        if (pl->fA7 < 0) {
            Player_change_life(pl->life_max, 0);
            rec->f09++;
        }
        break;
    case 4:
        if (!(D_80098A58 & 0x08000000)) {
            Moji_start_slot_message(0, D_8008CE3C, -1);
            pl->f448 = 0x35;
            rec->f09++;
        }
        break;
    case 5:
        if (!(D_80098A58 & 0x08000000) && (pl->fA7 < 0)) {
            rec->f09++;
        }
        break;
    case 6:
        if (Camera_is_blending() == 0) {
            Actor_work_clear((u8 *)Player_work);
            pl->f184 = 0;
            pl->f00 |= 2;
            rec->f08 = 1;
            rec->f09 = 0;
            Sce_flag_clear(0x60C);
        }
        break;
    }
}

extern u32 St13_boss_trio_controller_handlers[];

/* Calls the handler whose address is St13_boss_trio_controller_handlers[f08] with the record. */
void St13_dispatch_boss_trio_controller(ObjHdr *h) {
    StgRec *rec = (StgRec *)h;
    PS1_FN(StgFn, St13_boss_trio_controller_handlers[rec->f08])(rec);
}
u8 *Pool_take_class40_actor(void);
/* a table of three (x, z) halfword pairs */
typedef struct {
    u16 x;
    u16 z;
} HPair;
PS1_LAYOUT(HPair, 4);
extern HPair St13_boss_trio_spawn_positions[3];
extern u32 St13_boss_trio_actors[3];
extern u32 St13_boss_trio_actor_1;
extern u32 St13_boss_trio_actor_2;
void Scene_update_paired_slot_flags(s32 arg0, s32 arg1, s32 arg2);

/* Spawns and places three kind-0x11 boss actors while flag 0x53 is clear.
 * Keeps their addresses in St13_boss_trio_actors through St13_boss_trio_actor_2 for the battle controller. */
void St13_spawn_boss_actor_trio(StgRec *stage) {
    u32 slot;

    if (Sce_flag_test(0x53) != 0) {
        stage->f08 = 2;
        return;
    }
    (&PS1_RAM_REF(u32, St13_boss_trio_actors[0]))[0] = 0;
    St13_boss_trio_actor_1 = 0;
    St13_boss_trio_actor_2 = 0;
    for (slot = 0; slot < 3; slot++) {
        StgRec *actor = (StgRec *)Pool_take_class40_actor();

        if (actor != 0) {
            actor->f00 = 1;
            actor->f02 = 0x11;
            actor->f03 = slot;
            actor->f0C = 0;
            actor->f0D = 0;
            actor->pos.x = St13_boss_trio_spawn_positions[slot].x;
            actor->pos.y = -1;
            actor->pos.z = St13_boss_trio_spawn_positions[slot].z;
            actor->f1C = actor->pos.x * 65536;
            actor->f20 = actor->pos.y * 65536;
            actor->f24 = actor->pos.z * 65536;
            actor->rot_x = 0;
            actor->f56 = 0;
            actor->rot_z = 0;
            (&PS1_RAM_REF(u32, St13_boss_trio_actors[0]))[slot] = PS1_A(actor);
        }
    }
    Scene_update_paired_slot_flags(0xC, 1, 3);
    stage->f08 = 1;
    stage->f09 = 0;
}

extern u32 St13_boss_trio_controller_phase_handlers[];

/* Calls the handler whose address is St13_boss_trio_controller_phase_handlers[f09] with the record. */
void St13_dispatch_boss_trio_controller_phase(StgRec *rec) {
    PS1_FN(StgFn, St13_boss_trio_controller_phase_handlers[rec->f09])(rec);
}
void Hud_life_gauge_blink_hold(void);

extern u8 D_80098788;

/* Waits for the player's upper approach and control handoff before starting the boss introduction.
 * Saves the player's pose and requests message 0x14. */
void St13_start_boss_intro_at_upper_height(StgRec *controller) {
    PL_WORK *player = (PL_WORK *)Player_work;
    /* NEEDED: widening `px` from s16 to s32 gives 1 differing line (formlint). */
    s16 player_x;
    /* NEEDED: widening `pz` from s16 to s32 gives 1 differing line (formlint). */
    s16 player_z;

    if (((u16)player->pos.y > 0xFFD7U) && !(player->f06 & 0x40) && (D_80098788 == 0) && (Actor_end_check((u8 *)player) != 0)) {
        Sound_queue_command(0x32, 0, 0);
        Sce_flag_set(0x64BU);
        Hud_life_gauge_blink_hold();
        player->kind = 3;
        player->f09 = 1;
        player->fBD |= 0x10;
        player_x = player->pos.x;
        player->savedPos.x = player_x;
        player->savedPos.y = player->pos.y;
        player_z = player->pos.z;
        player->savedPos.z = player_z;
        player->savedFix.x = (u32)(u16)player_x << 0x10;
        player->savedFix.y = (u32)(u16)player->pos.y << 0x10;
        player->savedFix.z = (u32)(u16)player_z << 0x10;
        player->f448 = 0;
        player->savedRot.x = player->rot.x;
        player->savedRot.y = player->rot.y;
        player->savedRot.z = player->rot.z;
        Moji_start_stage_message(0, 0x14);
        controller->f09++;
    }
}

void Hud_row_take(u8 *, s32, s32, s32, s32);
extern s32 St13_boss_trio_actor_0_hud_w10;
extern s32 St13_boss_trio_actor_1_hud_w10;
extern s32 St13_boss_trio_actor_2_hud_w10;

/* Releases player control after the intro and activates the three boss actors.
 * Assigns their HUD rows at Y positions 0, 0x14 and 0x28. */
void St13_activate_boss_actor_trio(StgRec *controller) {
    if (!(D_80098A58 & 0x08000000)) {
        Actor_work_clear(Player_work);
        ((PL_WORK *)Player_work)->fBD &= 0xBF;
        PS1_P(StgRec, St13_boss_trio_actors[0])->f0D = 1;
        PS1_P(StgRec, St13_boss_trio_actor_1)->f0D = 1;
        PS1_P(StgRec, St13_boss_trio_actor_2)->f0D = 1;
        Hud_row_take(PS1_P(u8, St13_boss_trio_actors[0]), 0, 0, 0x51, St13_boss_trio_actor_0_hud_w10);
        Hud_row_take(PS1_P(u8, St13_boss_trio_actor_1), 0, 0x14, 0x51, St13_boss_trio_actor_1_hud_w10);
        Hud_row_take(PS1_P(u8, St13_boss_trio_actor_2), 0, 0x28, 0x51, St13_boss_trio_actor_2_hud_w10);
        controller->f09++;
    }
}
void Sound_request_mix_fade(u8 arg0);
void Hud_life_gauge_blink_clear(void);
void Hud_rows_clear(void);

/* ORs the halfwords at +0x6E of the three records at St13_boss_trio_actors[0..2]. If that value is 0 as a
 * halfword and D_80098788 == 0: Sound_request_mix_fade(0x10), Sce_flag_clear(0x64B), Sce_flag_set(0x53),
 * Hud_life_gauge_blink_clear(), Moji_start_stage_message(0, 0x15), Scene_update_paired_slot_flags(0xC, 0, 3), Hud_rows_clear(); f09++. */
void St13_finish_boss_when_trio_is_defeated(StgRec *rec) {
    s32 merged;
    u32 acc;
    u32 i;
    u32 *cur;
    u32 w;

    acc = 0;
    i = 0;
    cur = St13_boss_trio_actors;
    do {
        w = *cur;
        cur++;
        i++;
        merged = acc | *(u16 *)((u8 *)PS1_P(StgRec, w) + 0x6E) /* PS1-layout */;
        acc = merged;
    } while (i < 3U);
    if ((((u32)merged << 0x10) == 0) && (D_80098788 == 0)) {
        Sound_request_mix_fade(0x10);
        Sce_flag_clear(0x64B);
        Sce_flag_set(0x53);
        Hud_life_gauge_blink_clear();
        Moji_start_stage_message(0, 0x15);
        Scene_update_paired_slot_flags(0xC, 0, 3);
        Hud_rows_clear();
        rec->f09++;
    }
}

/* Waits for D_80098788 to clear, plays sound 0x31 and advances the boss sequence. */
void St13_cue_boss_completion_sound(StgRec *controller) {
    if (D_80098788 == 0) {
        Sound_queue_command(0x31, 0, 0);
        controller->f09++;
    }
}


/* Moves the boss controller to state 2 after the message flag clears. */
void St13_finish_boss_controller(StgRec *controller) {
    if (!(D_80098A58 & 0x08000000)) {
        controller->f08 = 2;
    }
}

/* Hands the record `rec` back to the 0x24-byte actor pool at Pool_classC0_records: one call of Pool_defer_classC0_free, which marks its slot for deferred release (a pending bit, masked by the in-use word) and clears its first byte; Pool_flush_pending_frees frees the slot later. */
void St13_defer_record_24_free_50D4(StgRec *rec) {
    Pool_defer_classC0_free((u8 *)rec);
}

void Fade_start_task(u32 arg0);
extern s16 Fade_timer;
extern s16 D_800C3560[], D_800C3562[], D_800C3564[], D_800C356A[];
extern s8 D_800C356C;
extern s8 D_800C356D[], D_800C3570[], D_800C3571[];
extern u32 St13_stage16_exit_flags[];

/* Switch on f08. 0: if Sce_flag_test(St13_stage16_exit_flags[f03]) != 0: player fBD |= 0x40, f08++. 1: if
 * D_80098A58 mask 0x08000000 is clear: Fade_start_task(0xA), Sound_request_mix_fade(0x10), f08++. 2: if
 * Fade_timer == 0 and D_80098788 == 0: D_800C356C = 2, Stage_request_stage = 0x16, Stage_request_entry = 2 if f03 ==
 * 0 else 0, D_800C3560, D_800C3562, D_800C3564, D_800C356A and D_800C356D = 0, D_800C3571 and
 * D_800C3570 = 0xFF, Pool_defer_classC0_free(rec). */
void Stg_step_exit_to_stage16_on_scene_flag(ObjHdr *h) {
    StgRec *rec = (StgRec *)h;
    u8 *flags;

    switch (rec->f08) {
    case 0:
        if (Sce_flag_test(St13_stage16_exit_flags[rec->f03]) != 0) {
            /* the flag byte through a pointer: cc1 shares its address between the load and the store; PL_WORK->fBD |= 0x40 forms it twice */
            flags = &((PL_WORK *)Player_work)->fBD;
            *flags |= 0x40;
            rec->f08 = rec->f08 + 1;
        }
        break;
    case 1:
        if (!(D_80098A58 & 0x08000000)) {
            Fade_start_task(0xA);
            Sound_request_mix_fade(0x10);
            rec->f08 = rec->f08 + 1;
        }
        break;
    case 2:
        if ((Fade_timer == 0) && (D_80098788 == 0)) {
            D_800C356C = 2;
            Stage_request_stage = 0x16;
            Stage_request_entry = (rec->f03 == 0) * 2; /* stored here, not last: this order makes cc1 load f03 before the halfword stores */
            D_800C3560[0] = 0;
            D_800C3562[0] = 0;
            D_800C3564[0] = 0;
            D_800C356A[0] = 0;
            D_800C356D[0] = 0;
            *(u8 *)D_800C3571 = 0xFF; /* u8 store: an s8 store of 0xFF would load -1 */
            *(u8 *)D_800C3570 = 0xFF;
            Pool_defer_classC0_free((u8 *)rec);
        }
        break;
    }
}

u8 *Pool_take_classE0_object_at(s32 arg0);
/* Calls Pool_take_classE0_object_at(i) for i = 0x1F down to 0, stopping at the first nonzero result p, where
 * p[0] = 1 and p[2] = 0. Then, in every case, Pool_defer_classC0_free(hdr). */
void Stg_take_top_classE0_slot_and_free(ObjHdr *hdr) {
    s32 i = 0x1F;
    u8 *p;

    do {
        p = Pool_take_classE0_object_at(i);
        if (p != NULL) {
            p[0] = 1;
            p[2] = 0;
            break;
        }
    } while (--i >= 0);
    Pool_defer_classC0_free((u8 *)hdr);
}
