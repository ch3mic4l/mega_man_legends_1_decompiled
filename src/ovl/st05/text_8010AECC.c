/* DATA-OK: code, not data. The hex literals are record field offsets, masks, limits and flag values; the unit passed the hygiene check's 1024-literal limit
 * as more of its functions became C (the swarm run and lane 3 together). */
#include "common.h"
#include "actoranim.h"
#include "memmap.h"
#include "mojislot.h"
#include "objhdr.h"
#include "ovl/st05obj.h"
#include "ovl/stgrec.h"
#include "ovl/titlectl.h"
#include "plwork.h"
#include "ps1ptr.h"
#include "psyq/libgte.h"
#include "stgturn.h"
#include "stgmove.h"
#include "playerpos.h"
#include "bearing.h"
#include "psyq/libc.h"
#include "psyq/libgpu.h"
#include "scene.h"
#include "actorhelpers.h"
extern u16 Game_stage;
void Contact_clear_carry_links(s32 arg0);
void Stg_spawn_list_by_index(s32);
s32 Chase_step_toward_player(void *, u8 *);
void Camera_step_scene_script(void);
void Scene_step_script_record(void);
void Stg_leash_obj_hover(StgRec *);
void St05_spawn_timed_offset_effect(StgRec *, s32);
s16 Stg_near_move_speed(StgRec *, s32);
void Moji_work_stop_all(void);
extern s8 Game_work[];
void Pool_defer_classE0_free(u8 *arg0);
void Pool_defer_class60_free(u8 *arg0);
void Pool_defer_class40_free(u8 *arg0);
void Pool_defer_class20_free(u8 *arg0);
extern u32 St05_pool_20_handler_rows[], St05_pool_40_handler_rows[], St05_pool_60_handlers[], St05_effect_kind_handlers[], St05_pool_C0_handlers[], St05_pool_E0_handlers[];
void Stg_install_kind_handlers(void);
extern u32 St05_entry_backdrop_lists[], St05_entry_spawn_lists[], St05_entry_scratchpad50_words[], St05_entry_environment_indices[];
extern u32 St05_entry_environment_records[], St05_environment_blocks[]; /* 40-byte and 8-byte records, passed on by address */
extern s16 St05_entry_tile_swap_cells[];
extern s8 D_800C1B61[], D_800C356D[];
extern s8 D_800B5320[], D_800B5321[], D_800B55FE[];
extern u8 D_80164004[], D_80164005[], D_80164006[], D_80164007[];
extern u8 D_80164008[]; /* a word per entry (PS1-layout) */
void Map_overlay_select_stage_row(s32);
void St05_apply_chapter_lock_rows(void);
s32 Map_cell_tile(s16 *);
void Stg_entry_setup(void);
void Title_step_linked_actor_modes(TitleCtl *controller);
s32 Sound_queue_command_at(s32 arg0, StgPos *arg1);
extern u32 St05_player_work_addr;
void Title_step_actor_shift_z_and_sound_111(TitleCtl *h);
void Title_open_message_05_and_release_actor(TitleCtl *h);
void St05_idle_title_message_cue_1(TitleCtl *arg0);
void Title_open_message_0E_and_cue_paprika(TitleCtl *h);
void Model_rows_copy_with_delta(u32, u32, s32);
s32 Math_pack_divmod_scaled(u32, s32, s32, u32);
extern s8 St05_title_glyph_pair_first;
extern s8 St05_title_glyph_pair_second;
void Title_open_message_08_and_apply_model_cues(TitleCtl *h);
void Stg_run_row_handler(StgHdlRec *arg0);
void St05_idle_shared_title_cue(TitleCtl *arg0);
u8 *Pool_take_class20_actor(void);
u8 *Pool_take_class40_actor(void);
void Math_round_fixed_to_s16(s32 *, s16 *);
void St05_spawn_tron_talk_point_and_paprika(void);
extern u8 D_800A395A;
extern u8 D_800A395B;
extern s32 St05_title_camera_commands[0x1D];
extern s32 St05_title_scene_cues[4];
extern s8 St05_loader_eye_offset_mode;
extern s8 St05_loader_bg_enabled;
extern u32 D_800BC7F0;
void Camera_init_scene_motion(s32, s32, s32);
u8 *Scene_spawn_record(u8 *arg0);
void St05_init_title_scene_script(StgRec *arg0);
void Stg_run_row_handler_b(StgHdlRec *arg0);
void Cd_enqueue_6(s32 arg0);
void Pool_free_below_entry_area(u8 *);
extern s16 Player_work_kind;
void Title_request_stream_55(TitleCtl *handler);
typedef struct {
    u8 pad0[0xA];
    s16 fA;         /* 0x0A */
} StgHalfA;
STATIC_ASSERT(sizeof(StgHalfA) == 0xC, stghalfa_size);
void St05_set_stage_5_entry_request(s32);
void Title_cue_request_entry_3_actor_mode_0(TitleCtl *h);
extern s8 St05_loader_tile_0_channel_0;
extern s8 St05_loader_tile_0_channel_1;
extern s8 St05_loader_tile_0_channel_2;
extern s8 St05_loader_tile_1_channel_0;
extern s8 St05_loader_tile_1_channel_1;
extern s8 St05_loader_tile_1_channel_2;
void Title_cue_three_actors_state_2(TitleCtl *h);
void Title_cue_request_entry_3_actors_f08_2(TitleCtl *h);
void Title_cue_actor_mode_0_state_2(TitleCtl *h);
void Title_cue_actor_state_3(TitleCtl *h);
void Title_cue_actor_state_4(TitleCtl *h);
void Title_cue_request_entry_1_clear_actor_flag_02(TitleCtl *h);
extern u16 Player_work_saved_pos;
extern s16 D_800B55EA;
extern s16 D_800B55EC;
extern s32 Player_work_saved_fix;
extern s32 D_800B55DC;
extern s32 D_800B55E0;
extern s16 Player_work_saved_rot;
extern u16 D_800B55F2;
extern s16 D_800B55F4;
extern u8 D_800B55F8;
extern s8 D_800B5318;
extern s8 D_800B5319;
void St05_step_title_scene_channel_ramp(TitleCtl *arg0);
void Title_step_actor_mode_5_and_fade(TitleCtl *handler);
extern s8 D_800B5224[];
extern s16 St05_loader_player_y_step;
void Title_step_scene_player_arc(TitleCtl *h);
void Title_finish_scene_player_arc(TitleCtl *h);
void Title_cue_bump_actor_then_release_at_122(TitleCtl *h);
void Title_cue_clear_player_f168_f169(TitleCtl *arg0);
extern s16 D_800C3560;
extern s16 D_800C3562;
extern s16 D_800C3564;
extern s16 D_800C356A;
extern s8 D_800C356C;
extern u8 D_800C3570;
extern u8 D_800C3571;
void Memory_copy_blocks32(void *src, void *dst, s32 blocks);
extern u32 D_80098934[];
extern u8 St05_loader_bg_tiles[];
extern u8 St05_loader_bg_modes[];
void St05_draw_title_loader_background_tile(void);
extern u32 St05_f04_handlers[];
void Stg_dispatch_f04(StgRec *arg0);
void St05_idle_intro_cue_0(TitleCtl *arg0);
void St05_select_cursor_cue_scripts(s32);
void St05_step_cursor_cue_scripts(u8 *);
void St05_step_intro_cursor_cues(TitleCtl *h);
void St05_advance_intro_actor_mode(StgRec *rec);
void St05_finish_intro_cursor_cues(TitleCtl *h);
void Pool_release_small_effect(u8 *arg0);
extern u8 Pool_class80_records[];
extern u8 St05_intro_pool_release_spawn_record[0x14];
void St05_release_effect_pool_and_spawn_intro_actor(TitleCtl *arg0);
extern u8 St05_intro_cue_spawn_record[];
void St05_spawn_intro_actor_on_cue(TitleCtl *h);
void St05_idle_intro_cue_5(TitleCtl *arg0);
void St05_idle_intro_cue_6(TitleCtl *arg0);
typedef struct {
    u16 cur;        /* 0x00 */
    u16 prev;       /* 0x02, also the global St05_cue_cursor_a_previous */
    s16 idx;        /* 0x04, also the global St05_cue_cursor_a_index */
    u16 cur2;        /* 0x06 */
    u16 prev2;        /* 0x08 */
    s16 idx2;       /* 0x0A */
    u32 tab;        /* 0x0C PS1 address of a s16 table, also the global St05_cue_cursor_a_table */
    u32 tab2;       /* 0x10 PS1 address of a u16 table */
} StgCursor;
PS1_LAYOUT(StgCursor, 0x14);
extern StgCursor St05_cue_cursors;
extern u16 St05_cue_cursor_a_previous;
extern s16 St05_cue_cursor_a_index;
extern u32 St05_cue_cursor_a_table;
typedef struct {
    u8 flags;
    u8 pad1[3];
    u32 fn;
    u8 pad8[4];
} ObjSlot;
PS1_LAYOUT(ObjSlot, 12);
typedef void SlotFn(ObjSlot *);
extern ObjSlot St05_scene_slots[8];
extern u32 St05_scene_0C_0E_state_handlers[];
void Sce_flag_clear(u32 n);
/* The title screen's per-frame step: the handler of the controller's state St05_scene_0C_0E_state_handlers[c->state], then the code of every live slot of St05_scene_slots (called with the
 * slot), then Sce_flag_clear on the four flags 0x619..0x61C. */
void St05_run_scene_0E_with_slots(TitleCtl *c);
extern u8 D_800A395C;
extern s8 D_800C1B11;
extern u32 St05_title_continue_callback[], St05_title_continue_camera_script[];
s32 Actor_end_check(u8 *);
void Actor_work_clear(u8 *);
void Scene_reset_script_counters(void);
void Sound_queue_command(u16, s32, s32);
void Scene_advance_script_record(void);
s32 Scene_check_skip_request(void);
void Player_clear_request(void);
void Cd_enqueue_2(s32, s32, s32);
void Sound_key_off_voices_15_to_23(void);
void Stg_run_queued_obj_handlers(void);
void Stg_scene_slot_start(s32, s32);
void Stg_scene_slot_stop(s32);
void Stg_scene_slots_reset(void);
void Stg_step_title_continue(TitleCtl *c);
void St05_run_scene_0C_with_slots(TitleCtl *c);
void Stg_step_camera_and_scene_scripts(TitleCtl *arg0);
s32 Pool_class_of_id(u32 arg0);
extern u32 St05_pending_slot_mask;
extern u32 St05_spawned_slot_actors[];
extern u32 St05_scene_slot_handlers[];
void func_80106514(void);
void func_8010651C(void);
void Stg_run_row_handler_c(StgHdlRec *arg0);
void Fade_start_task(u32);
extern u32 D_80098A58;
void St05_scene_cue_message_78_then_fade(TitleCtl *h);
void St05_scene_cue_message_79_and_actor_anim_8(TitleCtl *h);
void St05_advance_scene_cue_after_message_frame_B6(TitleCtl *h);
void func_8010689C(void);
void Pool_apply_flags(s32 a, s32 b);
extern s32 St05_message_78_scene_cues;
void St05_init_scene_cue_script(StgRec *arg0);
void Stg_run_row_handler_d(StgHdlRec *arg0);
extern s32 St05_area_lock_ids;
extern StgEnt8 St05_area_lock_flag_rows[];
extern s32 D_800989FC;
extern s8 D_800C1B62[];
void Stg_bind_window_node_to_tile(void);
extern u32 St05_area_scene_handlers[], St05_area_handler_rows[];
extern TitleCtl D_800989F8;
/* Run the handler the current entry D_800C1B61 selects on the title controller: from the stage's own table while the scene
 * flag 0x1FF is clear (a stage byte of 0xB sets the flag instead), then from the table the stage byte D_800C1B62 selects
 * once the flag is set. */
void Stg_run_area_scene_handler(void);
extern s32 St05_area_lock_flag_rows_active, St05_area_lock_flag_rows_clear;
extern s16 St05_area_tile_swap_cell[];
void St05_spawn_uptown_kind_32_pair(void);
/* A title controller handler, a state machine on c->state: 0 starts the scene (flag 0x59 set: straight to 5, flag 9 set: to 3), 1 and 2 wait for the
 * flags 0x611 and 0x620, 3 applies a flag row, 4 waits for 0x660, 5 ends it (state 0xFF). The original has no jump table (cc1 makes
 * one for a six-way switch), only the balanced compare tree 3, 1, <2, 0, 5, <5, so the dispatch is written out with gotos. */
void Stg_step_uptown_attack(TitleCtl *c);
void St05_spawn_area_list_07(TitleCtl *arg0);
s32 Map_cell_tile_attr(s16 *point);
s32 St05_test_flag_200_and_arm_object(void);
extern s16 St05_area_list_probe_point[4]; /* a map point: x, y, z and a pad halfword */
void St05_spawn_area_list_08_once(TitleCtl *h);
void St05_spawn_area_lists_07_18(TitleCtl *h);
void St05_spawn_actor_list_0B_0854_2(TitleCtl *arg0);
void St05_spawn_actor_list_0B_0868_2(TitleCtl *arg0);
void St05_idle_area_entry_0868_4(TitleCtl *arg0);
void St05_spawn_actor_list_0C_087C_2(TitleCtl *arg0);
void St05_spawn_area_lists_0C_19(TitleCtl *arg0);
void St05_spawn_area_lists_0E_19(TitleCtl *arg0);
void St05_spawn_actor_list_0E_08B8_2(TitleCtl *arg0);
void St05_spawn_actor_list_0F_08CC_0(TitleCtl *h);
void St05_spawn_actor_list_10_08CC_2(TitleCtl *arg0);
void St05_spawn_actor_list_1A_08CC_4(TitleCtl *arg0);
void St05_spawn_actor_list_11_08E0_0(TitleCtl *h);
void St05_spawn_actor_list_12_08E0_2(TitleCtl *arg0);
void St05_spawn_actor_list_1A_08E0_4(TitleCtl *arg0);
void St05_spawn_actor_list_13_08F4_0(TitleCtl *h);
void St05_spawn_actor_list_14_08F4_2(TitleCtl *arg0);
void St05_spawn_actor_list_1B_08F4_4(TitleCtl *arg0);
void St05_spawn_actor_list_15_0908_0(TitleCtl *h);
s32 St05_reset_title_scenario_set_flag_1FF(TitleCtl *c);
/* Creates two objects of the pool Pool_take_class20_actor hands out: byte +0 = 1, +2 = 0x32, +3 and +4 = 0, +0xC = the index 0 or 1.
 * A full pool skips the object. */
u8 *Pool_take_classE0_object(void);
void Stg_roamer_clear_flag_02(StgRec *arg0);
extern u32 St05_hopper_handlers[];
void Stg_run_state_clear_f35C(ObjHdr *h);
void Stg_actor_shadow_release(StgRec *h);
s32 Bearing_turn_quadrant(StgPos *pos, u8 *sub, s16 angle, s32 flag);
extern u8 St05_hopper_puff_frames[4]; /* the f4 value that triggers the spawn, by f0B */
extern u8 St05_hopper_puff_points[4][4]; /* four rows of four f180 indexes, by f0B */
u8 *Pool_take_small_effect(void);
s32 Contact_move_actor(u8 *rec);
void Actor_move_by_heading(u8 *rec, s32 a, s32 b, s32 c);
void Stage_pickup_drop_row(void *rec, void *pos, s32 arg);

/* Sub-state 2 of St05_shadow_actor_mode_handlers (the mode handler table of St05_actor_shadow_step) of the object Stg_hopper_init sets up, a hop: state 0 sets the animation 0x25, the offset pair +0x44 / +0x46 (-0xB, -0x18), +0x110 = 7, the
 * countdown +4 = 4, clears the sub-record's +8 and its flags bit 3. State 1 counts down; at 1 and 0 the record is moved by the pair (Actor_move_by_heading, then the collision Contact_move_actor); below 0 the countdown becomes 0xB and the
 * animation 0x26. State 2 moves it by f44 * 0x10 and a rise growing by 8 per step (+0x46 = (8 - countdown) * 8), stopping the forward step (+0x44 = 0) on a wall hit (bits 8..11 of the result); on a floor hit
 * (bit 12) with the countdown spent the countdown is 0x26 and the animation 0x27. State 3 counts 0x26 down to the animation 0x28 and the countdown 0x11, state 4 counts it down and sets the flags 0x109 and +0x110 = 6. */
void Stg_hopper_hop_back(StgRec *obj) {
    StgTail348 *sub;
    s32 hit;
    s32 rise;
    s32 next_countdown;
    /* NEEDED (formlint plain variants): local countdown: u16 -> u32: 3 differing lines; u16 ->
     * s32: 3 differing lines.
     */
    u16 countdown;

    sub = (StgTail348 *)((u8 *)obj + 0x348); /* PS1-layout */
    switch (obj->state) {
    case 0:
        obj->anim_id = 0x25;
        obj->vel_x = -0xB;
        obj->vel_y = -0x18;
        obj->f110 = 7;
        obj->state++;
        sub->timer = 4;
        sub->f8 = 0;
        sub->flags &= 0xFFF7;
        /* fall through */
    case 1:
        countdown = sub->timer - 1;
        sub->timer = countdown;
        if ((s16)countdown >= 0) {
            if ((s16)countdown < 2) {
                Actor_move_by_heading((u8 *)obj, obj->vel_x, obj->vel_y, 0);
                Contact_move_actor((u8 *)obj);
            }
            return;
        }
        sub->timer = 0xB;
        obj->anim_id = 0x26;
        obj->state++;
        /* fall through */
    case 2:
        next_countdown = (u16)sub->timer - 1; /* unsigned load into an int: the plain u16 local masks the subtract */
        rise = 8 - next_countdown;
        sub->timer = next_countdown;
        obj->vel_y = rise * 8;
        Actor_move_by_heading((u8 *)obj, obj->vel_x * 0x10, (s32)((u32)rise << 0x13) >> 0xC, 0);
        hit = Contact_move_actor((u8 *)obj);
        if (hit != 0) {
            if (hit & 0xF00) {
                obj->vel_x = 0;
            }
            if ((hit & 0x1000) && sub->timer <= 0) {
                sub->timer = 0x26;
                obj->anim_id = 0x27;
                obj->state++;
            }
        }
        return;
    case 3:
        countdown = sub->timer - 1;
        sub->timer = countdown;
        if ((s16)countdown >= 0) {
            return;
        }
        sub->timer = 0x11;
        obj->anim_id = 0x28;
        obj->state++;
        /* fall through */
    case 4:
        countdown = sub->timer - 1;
        sub->timer = countdown;
        if ((s16)countdown < 0) {
            sub->flags |= 0x109;
            obj->f110 = 6;
        }
        return;
    }
}

/* Switch on state, with t = the group at +0x348. State 4: when the word at +0x35C has no mask 0x20000000: if t f4 (+0x34C) == St05_hopper_puff_frames[f0B] and the halfword at +0x37C is < 3, up to 4 records
 * from Pool_take_small_effect (kind 3, f2 = 0x83, f3 = 0) are placed at the vertex f180[St05_hopper_puff_points[f0B][i]] with y - i * 0xC, then f0B = (f0B + 1) & 3 (both tests gate the records and f0B only); t f4 = (t f4 + 1) & 0x3F runs whenever that mask is clear. With the mask set:
 * f56 turns toward the point at +0x364 (Bearing_turn_quadrant), the halfword at +0xA is cleared and state 0 follows. State 0: fAC = 4, f0B = 0, f110 = 7, state++, t f8 = t f4 = 0, t flags = (t flags | 0x20) & 0xFFB3,
 * f44 = 0x100, f46 = -0x300, f4E = 0x80, Sound_queue_command_at(0xA2, pos), then the body shared by states 1 and 2 in the same call. States 1 and 2: Actor_move_by_heading(rec, f44, f46, 0), f46 += f4E, Contact_move_actor hit mask: hit & 0xF00 turns f56 by 0x800;
 * hit & 0x1000: when t flag 0x40 is clear, sets it and, if t flag 0x80 is set and the halfword at +0x37C is < 3, increments that halfword and calls Stage_pickup_drop_row(rec, pos, 1), then sets t flag 0x80;
 * in either case Sound_queue_command_at(0xDA, pos), f44 = 0x60, f46 = -0x200, state++. State 3: when fA4 == 0: f0B = 0, fAC = 5, state++. Always f15E = 0x190C.
 * Mode 3 of the hopping actor's mode table St05_shadow_actor_mode_handlers: bounces high (f46 -0x300), dropping a pickup (Stage_pickup_drop_row) on landings, up to three. */
void Stg_hopper_bounce_drop(StgRec *obj) {
    StgTail348 *t = (StgTail348 *)((u8 *)obj + 0x348); /* PS1-layout */
    StgFx *fx;
    s32 i;
    s32 r;

    switch (obj->state) {
    case 4:
        if (!(t->hit_flags & 0x20000000)) {
            if (t->timer == St05_hopper_puff_frames[obj->f0B]) {
                if (*(s16 *)((u8 *)t + 0x34) /* PS1-layout */ < 3) {
                    i = 0;
                    do {
                        fx = (StgFx *)Pool_take_small_effect();
                        if (fx == NULL) {
                            break;
                        }
                        fx->flag = 3;
                        fx->kind = 0x83;
                        fx->f3 = 0;
                        fx->f1C = obj->f180[St05_hopper_puff_points[obj->f0B][i]].vx;
                        fx->f1E = (u16)obj->f180[St05_hopper_puff_points[obj->f0B][i]].vy - i * 0xC;
                        fx->f20 = obj->f180[St05_hopper_puff_points[obj->f0B][i]].vz;
                        i++;
                    } while (i < 4);
                    obj->f0B = (obj->f0B + 1) & 3;
                }
            }
            t->timer = (t->timer + 1) & 0x3F;
            break;
        }
        r = Bearing_turn_quadrant(&((StgMove *)obj)->pos, (u8 *)t + 0x1C /* PS1-layout */, obj->f56, 0);
        if (r & 0xFFFF0000) {
            obj->f56 = (r + 0x800) & 0xFFF;
        } else {
            obj->f56 = r;
        }
        STG_SET_BYTE_PAIR(obj->state, obj->f0B, 0, 0);
        /* fall through */
    case 0:
        obj->anim_id = 4;
        /* the first f44/f46 pair is overwritten below, but the stores must stay for matching: without them the function is 16 bytes shorter */
        obj->vel_x = -0x100;
        obj->vel_y = 0x300;
        obj->f0B = 0;
        obj->f110 = 7;
        obj->state = obj->state + 1;
        t->f8 = 0;
        t->timer = 0;
        t->flags = (t->flags | 0x20) & 0xFFB3;
        obj->vel_x = 0x100;
        obj->vel_y = -0x300;
        obj->accel_y = 0x80;
        Sound_queue_command_at(0xA2, &((StgMove *)obj)->pos);
        /* fall through */
    case 1:
    case 2:
        Actor_move_by_heading((u8 *)obj, obj->vel_x, obj->vel_y, 0);
        obj->vel_y = obj->vel_y + obj->accel_y;
        r = Contact_move_actor((u8 *)obj);
        if (r != 0) {
            if (r & 0xF00) {
                obj->f56 = (obj->f56 + 0x800) & 0xFFF;
            }
            if (r & 0x1000) {
                if (!(t->flags & 0x40)) {
                    t->flags |= 0x40;
                    if (t->flags & 0x80) {
                        if (*(s16 *)((u8 *)t + 0x34) /* PS1-layout */ < 3) {
                            *(s16 *)((u8 *)t + 0x34) /* PS1-layout */ += 1;
                            Stage_pickup_drop_row(obj, &((StgMove *)obj)->pos, 1);
                        }
                    }
                    t->flags |= 0x80;
                }
                Sound_queue_command_at(0xDA, &((StgMove *)obj)->pos);
                obj->vel_x = 0x60;
                obj->vel_y = -0x200;
                obj->state = obj->state + 1;
            }
        }
        break;
    case 3:
        if (obj->fA4 == 0) {
            obj->f0B = 0;
            obj->anim_id = 5;
            obj->state = obj->state + 1;
        }
        break;
    }
    obj->f15E = 0x190C;
}

/* Steering step: on state 0 sets state 1, speed f44 = 0xC0, turn limit f66 = 0x18 and animation fAC = 9, then falls into the state 1 body
 * (any other state returns). Each call sets f56 to (f56 + Bearing_step_yaw(player pos, own pos, f56, 0x18)) & 0xFFF, moves by f44 with
 * Actor_move_by_heading, reads the hit mask (Contact_move_actor) and the ground height (Record_height_probe), which it stores in pos.y and in f20 (shifted
 * left 16). If any of the hit mask bits 0xF00 is set, or pos.y differs from the saved pos2.y by more than 0x10, it copies the saved pos2
 * and fix2 back over pos and fix and adds 0x800 to f56. When the low nine bits of the sub-record halfword at +2 are 0 it sets f09 to 1 and
 * clears the state and f0B.
 * Mode 4 of the hopping actor's mode table St05_shadow_actor_mode_handlers: chases the player on the ground (speed 0xC0), turning back off walls and ledges, until mode 1. */
/* FAKEMATCH(D7, edited body): s2 (&rec->sub) is formed at the top and read once after the calls (D7, refused 2026-11-02); the +2 halfword over f2 and cnt goes through PS1_GET_BYTE_PAIR_HALF and the +0xA halfword clear over state and f0B through STG_SET_BYTE_PAIR (the pair rulings 2026-11-08/11-10); functest st05_Stg_hopper_chase_player */
void Stg_hopper_chase_player(StgRec *rec) {
    StgSub *sub = &rec->sub;
    s32 hit;
    s32 ground;
    u32 state;
    s32 pos_y;
    PL_WORK *player;
    StgPos *player_pos;

    state = rec->state;
    player = (PL_WORK *)Player_work; /* read after state: matching order */
    if (state != 0) {
        if (state == 1) {
            goto steer;
        }
        return;
    }
    rec->state = 1;
    rec->vel_x = 0xC0;
    rec->f66 = 0x18;
    rec->anim_id = 9;
steer: /* shared tail of the first-call setup and state 1 */
    player_pos = &player->pos;
    rec->f56 = (rec->f56 + Bearing_step_yaw((SVECTOR *)player_pos, (SVECTOR *)&rec->pos, rec->f56, 0x18)) & 0xFFF;
    Actor_move_by_heading((u8 *)rec, rec->vel_x, 0, 0);
    hit = Contact_move_actor((u8 *)rec);
    ground = Record_height_probe((u8 *)rec);
    rec->pos.y = ground;
    rec->f20 = (u32)(s32)ground << 16;
    if ((hit & 0xF00) == 0) {
        pos_y = rec->pos.y;
        if ((s32)(pos_y - ((StgMove *)rec)->pos2.y) >= 0) {
            if ((s32)(pos_y - ((StgMove *)rec)->pos2.y) >= 0x11) {
                goto turn;
            }
        } else if ((s32)(((StgMove *)rec)->pos2.y - pos_y) >= 0x11) {
            goto turn;
        }
    } else {
turn: /* shared: snap back to the saved position and half-turn */
        ((StgMove *)rec)->pos = ((StgMove *)rec)->pos2;
        ((StgMove *)rec)->fix = ((StgMove *)rec)->fix2;
        rec->f56 = (rec->f56 + 0x800) & 0xFFF;
    }
    if ((PS1_GET_BYTE_PAIR_HALF(sub->f2, sub->cnt) & 0x1FF) == 0) {
        rec->f09 = 1;
        STG_SET_BYTE_PAIR(rec->state, rec->f0B, 0, 0);
    }
}

extern u32 D_80098844;
/* The damage handler of the object Stg_hopper_init sets up (called by St05_actor_shadow_step when sub flags bits 2 and 8 are set): the low 24 bits of +0x35C are the damage taken this frame, bits 27..29 mark it as a
 * hit it takes. The hit points +0x6E (the previous value goes to +0xB2) run out: the object's flags lose bits 2 and 3, four effect objects (Pool_take_small_effect, kind 1, +2 = 0x83, +3 = 3) are made at the f180
 * positions St05_hopper_burst_points picks and the mode becomes 3. With flag bit 3 it adds the damage to the counter +0x352 and, when that reaches the limit (byte +0x19 of the record D_80098844 gives for f02) or the link
 * word's bit 29 is set, turns by the result of Bearing_turn_quadrant (mode 1 or 2). Always returns 1. */
extern u8 St05_hopper_burst_points[4]; /* the four f180 indexes the shower below takes its positions from */
s32 Stg_actor_shadow_take_hit(StgRec *obj) {
    StgTail348 *sub = (StgTail348 *)((u8 *)obj + 0x348); /* PS1-layout */
    StgFx *fx;
    s16 i; /* asm: `sll a0,s0,16; sra a0,a0,16` narrows the counter (s0/a0) that an addiu steps */
    s32 turn_result;
    s16 damage_total;
    u32 damage_word;
    u32 damage;

    damage_word = sub->hit_flags;
    damage = damage_word & 0xFFFFFF;
    if (damage != 0) {
        if (damage_word & 0x38000000) {
            obj->fB2 = obj->f6E;
            obj->f6E = obj->f6E - damage;
            if ((s16)obj->f6E <= 0) {
                sub->flags &= 0xFFF3;
                obj->fB2 = -1;
                obj->f6E = -1;
                damage = PS1_P(u8, PS1_P(u32, D_80098844)[obj->f02])[0x19]; /* the variable now holds the counter limit, which the code below adds (the asm reuses the register) */
                i = 0;
                do {
                    fx = (StgFx *)Pool_take_small_effect();
                    if (fx == NULL) {
                        break;
                    }
                    fx->flag = 1;
                    fx->kind = 0x83;
                    fx->f3 = 3;
                    fx->f1C = obj->f180[St05_hopper_burst_points[i]].vx;
                    fx->f1E = obj->f180[St05_hopper_burst_points[i]].vy - i * 0xC;
                    fx->f20 = obj->f180[St05_hopper_burst_points[i]].vz;
                    i++;
                } while (i < 4);
                obj->f09 = 3;
                STG_SET_BYTE_PAIR(obj->state, obj->f0B, 0, 0);
            }
            if (sub->flags & 8) {
                damage_total = sub->fA + damage;
                sub->fA = damage_total;
                if ((sub->hit_flags & 0x20000000) || !(damage_total < PS1_P(u8, PS1_P(u32, D_80098844)[obj->f02])[0x19])) {
                    Sound_queue_command_at(0xA2, &((StgMove *)obj)->pos);
                    turn_result = Bearing_turn_quadrant(&((StgMove *)obj)->pos, (u8 *)sub + 0x1C /* PS1-layout */, obj->f56, 0);
                    obj->f56 = turn_result + 0x800;
                    obj->f09 = (turn_result & 0xFFFF0000) ? 1 : 2;
                    sub->fA = 0;
                }
                STG_SET_BYTE_PAIR(obj->state, obj->f0B, 0, 0);
            } else {
                Sound_queue_command_at(0xA0, &((StgMove *)obj)->pos);
            }
            obj->f15E = 0x7FFF;
        } else {
            Sound_queue_command_at(0xA3, &((StgMove *)obj)->pos);
        }
    }
    return 1;
}

extern u32 St05_scene_cue_actor_handlers[];
/* Per-frame entry of st05's scene-cue actor (slot 3 of the kind table St05_pool_20_kind_00_subhandlers): copies pos, fix and rot to pos2,
 * fix2 and rot2, then runs mode f08 of its table St05_scene_cue_actor_handlers (St05_play_anim_C_on_ground_once,
 * St05_step_actor_animation_pair, then 0x8010BAD0: sets Scene_work byte 7 to 3 and frees the record). The st05 copy
 * of family 13 (Stg_npc_rise_away_run, Stg_sprite_drop_run). */
void St05_scene_cue_actor_run(ObjHdr *h) {
    StgRec *obj = (StgRec *)h;
    ((StgMove *)obj)->pos2 = ((StgMove *)obj)->pos;
    ((StgMove *)obj)->fix2 = ((StgMove *)obj)->fix;
    ((StgMove *)obj)->rot2 = ((StgMove *)obj)->rot;
    PS1_FN(StgFn, St05_scene_cue_actor_handlers[obj->f08])(obj);
}

void Table_lookup_entry_stage(u8 *, u8 *);
void Actor_anim_select_yaw_pose(u8 *, s32, s32);
void Actor_anim_tick_b(void *);

/* A mode of a stage object (kind not known; f08 selects it). Sub-state 0: mask 0x02 of f00, Table_lookup_entry_stage, the scale words and colour
 * 0x4210, the object put on the ground (Record_height_probe, f20 its 16.16 copy), the previous-frame copies of pos/fix/rot, animation 0xC.
 * Sub-state 1 plays it (Actor_anim_tick_b) until fA7 is -1, then returns to sub-state 0 and advances f08. */
void St05_play_anim_C_on_ground_once(StgRec *obj) {
    s32 ground_offset;

    if (obj->f09 == 0) {
        obj->f00 |= 2;
        Table_lookup_entry_stage((u8 *)obj, NULL);
        obj->scale_xy = 0x02000200;
        STG_SET_SCALEZ_COLOUR(obj, 0x200, 0);
        obj->f0C = 0;
        obj->f15E = 0x4210;
        obj->f78 = 0;
        ground_offset = Record_height_probe((u8 *)obj); /* called before pos.y is read, as in the asm */
        obj->pos.y = obj->pos.y + ground_offset;
        obj->f20 = (u32)(s32)obj->pos.y << 16;
        ((StgMove *)obj)->pos2 = ((StgMove *)obj)->pos;
        ((StgMove *)obj)->fix2 = ((StgMove *)obj)->fix;
        ((StgMove *)obj)->rot2 = ((StgMove *)obj)->rot;
        Actor_anim_select_yaw_pose((u8 *)obj, 0xC, 0);
        obj->f09 = obj->f09 + 1;
        return;
    }
    if (obj->fA7 == -1) {
        obj->f09 = 0;
        obj->f08 = obj->f08 + 1;
    }
    Actor_anim_tick_b(obj);
}

/* Play animation 0xD to completion, then run animation 0x2A for 32 frames.
 * Clear the local animation state and advance the actor mode. */
void St05_step_actor_animation_pair(StgRec *actor) {
    switch (actor->f09) {
    case 0:
        Actor_anim_select_yaw_pose((u8 *)actor, 0xD, 0);
        actor->f09 = actor->f09 + 1;
        return;
    case 1:
        if (actor->fA7 == -1) {
            actor->f09 = actor->f09 + 1;
        }
        Actor_anim_tick_b(actor);
        return;
    case 2:
        Actor_anim_select_yaw_pose((u8 *)actor, 0x2A, 0);
        actor->f09 = actor->f09 + 1;
        return;
    case 3:
        actor->f0C = actor->f0C + 1; /* matching: the counter is reread from the record; a local copy gives 240 B for 236 */
        if (actor->f0C == 0x20) {
            actor->f0C = 0;
            actor->f09 = 0;
            actor->f08 = actor->f08 + 1;
        }
        Actor_anim_tick_b(actor);
        return;
    }
}

extern u8 D_800C4C4F;


/* Switch on f09. 0: Actor_anim_select_yaw_pose(rec, 0x2A, 7), f0C++; when f0C == 3, D_800C4C4F = 3; when f0C == 0xF, f09++. 1: Actor_anim_select_yaw_pose(rec, 0xE, 0), f09++. 2: Pool_defer_class20_free when fA7 == -1, then Actor_anim_tick_b. */
void St05_step_actor_cue_scene_3_then_free(StgRec *obj) {
    /* NEEDED (formlint): local `counter`: u8 -> u32: 1 differing line. */
    /* NEEDED (formlint): local `counter`: u8 -> s32: 1 differing line. */
    u8 counter;

    switch (obj->f09) {
    case 0:
        Actor_anim_select_yaw_pose((u8 *)obj, 0x2A, 7);
        counter = obj->f0C + 1;
        obj->f0C = counter;
        /* NEEDED (formlint): cast `(s8)` removed (expression): 7 differing lines, size 240 -> 236 B. */
        if ((s8)counter == 3) {
            D_800C4C4F = 3;
        }
        if ((s8)obj->f0C != 0xF) {
            return;
        }
        goto advance_state;
    case 1:
        Actor_anim_select_yaw_pose((u8 *)obj, 0xE, 0);
advance_state:
        obj->f09 = obj->f09 + 1;
        return;
    case 2:
        if (obj->fA7 == -1) {
            Pool_defer_class20_free((u8 *)obj);
        }
        Actor_anim_tick_b(obj);
        return;
    }
}

extern u32 St05_offset_actor_handlers[];

/* Runs the state handler of a stage record: calls the function that the table St05_offset_actor_handlers holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void St05_dispatch_offset_actor(ObjHdr *hdr) {
    StgRec *obj = (StgRec *)hdr;
    PS1_FN(StgFn, St05_offset_actor_handlers[obj->f08])(obj);
}

/* Kind 0, sub 5 in the 0x3C0-byte stage pool. The step routine copies the motion
 * block at +0x14 to +0x2C. This initializer also keeps an indexed point at +0x374. */
typedef struct {
    STG_REC_HEAD_PREFIX
    u8 f0F;
    s32 f10;
    StgPos pos;
    StgPos32Arr fix;
    StgPos previous_pos;
    StgPos32 previous_fix;
    StgPos32 angles;
    StgPos rot;
    StgPos previous_rot;
    s16 f64;
    s16 f66;
    STG_REC_068_TO_090
    STG_REC_090_GENERIC
    STG_REC_0C4_GENERIC
    STG_REC_0CC
    STG_REC_180_GENERIC
    STG_REC_2C8
    STG_REC_308
    STG_REC_350_GENERIC
    STG_REC_354
    STG_REC_364_GENERIC
    STG_REC_36C_GENERIC
    u32 f370;
    StgPosArr offset_position;
} St05Kind0Sub5Rec;
PS1_LAYOUT(St05Kind0Sub5Rec, 0x37C);
STATIC_ASSERT(STG_OFF(St05Kind0Sub5Rec, fix) == 0x1C, st05_kind0sub5_fix);
STATIC_ASSERT(STG_OFF(St05Kind0Sub5Rec, offset_position) == 0x374, st05_kind0sub5_offset_position);

extern u8 St05_offset_actor_collision_bounds[];
void St05_offset_actor_frame_update(StgRec *arg0);
/* Init: f00 |= 2; Table_lookup_entry_stage; words at +0x158/+0x15C set, f15E = 0x4210; f368 = 0, word at +0x36C = 0; the point at +0x374 = pos moved by Position_add_rotated_offset (distance 0x100, direction f56);
 * f6E = fB0 = fB2 = 0x80; f78 = St05_offset_actor_collision_bounds; f10 = f54 = f58 = 0; words at +0x44/+0x48 cleared; f08 = 1, f09 = 0, halfword at +0xA = 0; Actor_anim_select_yaw_pose(rec, 0, 0); St05_offset_actor_frame_update(rec). */
void St05_init_offset_actor(StgRec *obj) {
    StgPos32Arr fix;

    obj->f00 |= 2;
    Table_lookup_entry_stage((u8 *)obj, NULL);
    obj->scale_xy = 0x02000200;
    STG_SET_SCALEZ_COLOUR(obj, 0x200, 0);
    obj->f15E = 0x4210;
    obj->f368 = 0;
    PS1_SET_HALF_BYTE_BYTE(obj->f36C, obj->f36E, obj->f36F, 0, 0, 0);
    fix = ((St05Kind0Sub5Rec *)obj)->fix;
    ((St05Kind0Sub5Rec *)obj)->offset_position.point = ((St05Kind0Sub5Rec *)obj)->pos;
    Position_add_rotated_offset(((St05Kind0Sub5Rec *)obj)->offset_position.values, fix.values, ((St05Kind0Sub5Rec *)obj)->rot.y, 0x100, 0, 0);
    obj->f6E = 0x80;
    obj->fB0 = 0x80;
    obj->fB2 = 0x80;
    obj->f78 = (s32)PS1_A(St05_offset_actor_collision_bounds);
    obj->f10 = 0;
    ((St05Kind0Sub5Rec *)obj)->rot.x = 0;
    ((St05Kind0Sub5Rec *)obj)->rot.z = 0;
    ((St05Kind0Sub5Rec *)obj)->angles.x = 0;
    ((St05Kind0Sub5Rec *)obj)->angles.y = 0;
    obj->f08 = 1;
    obj->f09 = 0;
    STG_SET_BYTE_PAIR(obj->state, obj->f0B, 0, 0);
    Actor_anim_select_yaw_pose((u8 *)obj, 0, 0);
    St05_offset_actor_frame_update(obj);
}

extern u32 St05_offset_actor_mode_handlers[];
void Shadow_queue_actor(u8 *actor, s32 flags8, s32 div64, s32 top2);

/* fAD = fAC; saves pos2, fix2 and rot2; f15E = 0x4210; f36A = rand(); calls St05_offset_actor_mode_handlers[f09]; when f368 & 1: f09 = 0, the state halfword and that bit cleared. Then Actor_anim_select_yaw_pose(rec, fAC, 0) if fAC
 * changed, else Actor_anim_tick_b; if f00 & 2, Shadow_queue_actor(rec, 0x30, 0x200, 0). */
void St05_offset_actor_frame_update(StgRec *obj) {
    u8 anim;

    obj->prev_anim_id = obj->anim_id;
    ((StgMove *)obj)->pos2 = ((StgMove *)obj)->pos;
    ((StgMove *)obj)->fix2 = ((StgMove *)obj)->fix;
    ((StgMove *)obj)->rot2 = ((StgMove *)obj)->rot;
    obj->f15E = 0x4210;
    STG_SET_BYTE_PAIR_HALF(obj->f36A, obj->f36B, rand());
    PS1_FN(StgFn, St05_offset_actor_mode_handlers[obj->f09])(obj);
    if (obj->f368 & 1) {
        obj->f09 = 0;
        STG_SET_BYTE_PAIR(obj->state, obj->f0B, 0, 0);
        obj->f368 = obj->f368 & 0xFFFE;
    }
    anim = obj->anim_id;
    if (obj->prev_anim_id != anim) {
        Actor_anim_select_yaw_pose((u8 *)obj, (s32) anim, 0);
    } else {
        Actor_anim_tick_b(obj);
    }
    if (obj->f00 & 2) {
        Shadow_queue_actor((u8 *)obj, 0x30, 0x200, 0);
    }
}

/* Hands the record `rec` back to the 0x3C0-byte actor pool at D_8009F108: one call of Pool_defer_class20_free, which marks its slot for deferred release (a pending bit, masked by the in-use word) and clears its first byte; Pool_flush_pending_frees frees the slot later. */
void St05_defer_record_3C0_free_BE44(StgRec *rec) {
    Pool_defer_class20_free((u8 *)rec);
}

/* Start animation 9 and a ten-frame countdown. Alternate
 * animation IDs 9 and 0xA, using five frames for 0xA and
 * the low six seed bits plus 0x10 for subsequent ID 9 waits. */
void St05_step_actor_animation_timer(StgRec *actor) {
    switch (actor->state) {
    case 0:
        actor->state = actor->state + 1;
        actor->f110 = 9;
        actor->anim_id = 0;
        actor->f36C = 0xA;
        break;
    case 1:
        if ((s16)--actor->f36C < 0) {
            actor->f110 = 0xA;
            actor->f36C = 5;
            actor->state++;
        }
        break;
    case 2:
        if ((s16)--actor->f36C < 0) {
            actor->f110 = 9;
            actor->f36C = (STG_GET_BYTE_PAIR_HALF(actor->f36A, actor->f36B) & 0x3F) + 0x10;
            actor->state--;
        }
        break;
    }
}

/* Start animation 0x13 and set f110 to 0xA. After the animation
 * ends, return to animation 0 and restore f110 to 9. */
void St05_step_offset_actor_animation_13(StgRec *actor) {
    s32 step = actor->state; /* signed copy: comparing the u8 field directly gives sltiu, the original has slti */

    if (step != 1) {
        if (step >= 2) {
            return;
        }
        if (step != 0) {
            return;
        }
        actor->state = actor->state + 1;
        actor->anim_id = 0x13;
        actor->f110 = 0xA;
        return;
    }
    if (actor->fA7 < 0) {
        actor->anim_id = 0;
        actor->f110 = 9;
        actor->state = actor->state + 1;
    }
}

/* Mode 3 of St05_offset_actor_mode_handlers (beside St05_step_offset_actor_animation_13): on its first frame starts animation 0x21 and
 * sound 0xDA at the actor's position and sets the group f110 = 7.
 * State 0: state = 1, fAC = 0x21, Sound_queue_command_at(0xDA, pos), f110 = 7. */
void St05_step_offset_actor_animation_21(StgRec *obj) {
    /* NEEDED (formlint): local `state`: u8 -> u32: 1 differing line. */
    /* NEEDED (formlint): local `state`: u8 -> s32: 1 differing line. */
    u8 state;

    state = obj->state;
    if (state == 0) {
        obj->state = state + 1;
        obj->anim_id = 0x21;
        Sound_queue_command_at(0xDA, &((StgMove *)obj)->pos);
        obj->f110 = 7;
    }
}

/* The three waypoints of the walker St05_step_flag_waypoint_walk steers to, one per f03 (x, y, z and the turn limit it uses as f64). */
extern StgPos St05_flag_walk_waypoints[3];

/* Walks toward the waypoint for this actor variant and plays the cue
 * during its walk animation. Arrival stops movement and sets scene flag
 * 0x61A plus the waypoint index. */
void St05_step_flag_waypoint_walk(StgRec *obj) {
    s32 phase = obj->state; /* signed copy: comparing the u8 field directly gives sltiu, the original has slti */
    s32 dx;
    s32 dz;

    if (phase != 1) {
        if (phase >= 2) {
            return;
        }
        if (phase != 0) {
            return;
        }
        obj->state = obj->state + 1;
        obj->anim_id = 2;
        obj->vel_x = 0x80;
        obj->f64 = St05_flag_walk_waypoints[obj->f03].w; /* stored between f44 and f110, in field order */
        obj->f110 = 9;
        obj->f36C = 0xA;
        return;
    }
    if ((s16)--obj->f36C < 0) {
        if (obj->f110 == 9) {
            obj->f110 = 0xA;
            obj->f36C = 5;
        } else {
            obj->f110 = 9;
            obj->f36C = (STG_GET_BYTE_PAIR_HALF(obj->f36A, obj->f36B) & 0x1F) + 0x10;
        }
    }
    if (obj->fA6 != 0) {
        Sound_queue_command_at(0xD7, &obj->pos);
    }
    obj->f56 = (obj->f56 + Bearing_step_yaw((SVECTOR *)&obj->pos, (SVECTOR *)&St05_flag_walk_waypoints[obj->f03], obj->f56, obj->f64)) & 0xFFF;
    Actor_move_by_heading((u8 *)obj, obj->vel_x, obj->vel_y, obj->vel_z);
    dx = obj->pos.x - St05_flag_walk_waypoints[obj->f03].x;
    dz = obj->pos.z - St05_flag_walk_waypoints[obj->f03].z;
    if (dx * dx + dz * dz < 0x800) {
        obj->anim_id = 0;
        obj->vel_x = 0;
        obj->state++;
        Sce_flag_set(0x61A + obj->f03); /* operand order kept: `obj->f03 + 0x61A` loads f03 before the state byte (4 lines) */
    }
}

extern u32 St05_hopper_b_handlers[];

/* Calls St05_hopper_b_handlers[f08]; clears the word at +0x35C. The second st05 copy of family 158 (suffix rule; the first,
 * Stg_run_state_clear_f35C at 0x8010A814, runs St05_hopper_handlers). */
void Stg_run_state_clear_f35C_b(ObjHdr *h) {
    StgRec *obj = (StgRec *)h;
    PS1_FN(StgFn, St05_hopper_b_handlers[obj->f08])(obj);
    STG_SET_HALF_PAIR(obj->f35C, obj->f35E, 0, 0);
}

extern u8 St05_hopper_b_collision_bounds[];

void Chase_init(u8 *, u8, u32);

/* Init: f00 |= 2; Table_lookup_entry_stage; words at +0x158/+0x15C set, f15E = 0x4210; f54 = f58 = 0; words at +0x64, +0x44, +0x48 cleared; sub flags = 0xE; words at +0x34C, +0x350, +0x35C, +0x360 cleared;
 * halfword at +0x37C = 0; Chase_init(rec + 0x36C, 0, -0x60). The descriptor D_80098844[f02] byte 0x18 goes to f6E, fB0 and fB2; f78 = St05_hopper_b_collision_bounds; f10 = 0. Switch on f03, each case f08 = 1, state
 * halfword 0, Actor_anim_select_yaw_pose: 0 -> f09 = 0, animation 0; 1 -> f09 = 2, animation 0; 2 -> f09 = 3, animation 0; 3 -> f09 = 5, animation 0x21. Then St05_hopper_b_shadow_step(rec). */
void St05_init_variant_actor(StgRec *obj) {
    s32 descriptor_value;

    obj->f00 |= 2;
    Table_lookup_entry_stage((u8 *)obj, 0);
    obj->scale_xy = 0x02000200;
    STG_SET_SCALEZ_COLOUR(obj, 0x200, 0);
    obj->f15E = 0x4210;
    obj->rot_x = 0;
    obj->rot_z = 0;
    STG_SET_HALF_PAIR(obj->f64, obj->f66, 0, 0);
    STG_SET_HALF_PAIR(obj->vel_x, obj->vel_y, 0, 0);
    STG_SET_HALF_PAIR(obj->vel_z, obj->f4A, 0, 0);
    obj->sub.flags = 0xE;
    STG_SET_HALF_PAIR(obj->sub.f4, obj->sub.f6, 0, 0);
    STG_SET_HALF_PAIR(obj->f350, obj->f352, 0, 0);
    STG_SET_HALF_PAIR(obj->f35C, obj->f35E, 0, 0);
    STG_SET_HALF_PAIR(obj->f360, obj->f362, 0, 0);
    obj->f37C = 0;
    Chase_init((u8 *)obj + 0x36C, 0, -0x60U); /* PS1-layout */
    descriptor_value = PS1_P(u8, PS1_P(u32, D_80098844)[obj->f02])[0x18];
    obj->f78 = PS1_A(St05_hopper_b_collision_bounds);
    obj->f6E = descriptor_value;
    obj->fB0 = descriptor_value;
    obj->fB2 = descriptor_value;
    obj->f10 = 0;
    switch (obj->f03) {
    case 0:
        obj->f08 = 1;
        obj->f09 = 0;
        STG_SET_BYTE_PAIR(obj->state, obj->f0B, 0, 0);
        Actor_anim_select_yaw_pose((u8 *)obj, 0, 0);
        break;
    case 1:
        obj->f08 = 1;
        obj->f09 = 2;
        STG_SET_BYTE_PAIR(obj->state, obj->f0B, 0, 0);
        Actor_anim_select_yaw_pose((u8 *)obj, 0, 0);
        break;
    case 2:
        obj->f08 = 1;
        obj->f09 = 3;
        STG_SET_BYTE_PAIR(obj->state, obj->f0B, 0, 0);
        Actor_anim_select_yaw_pose((u8 *)obj, 0, 0);
        break;
    case 3:
        obj->f08 = 1;
        obj->f09 = 5;
        STG_SET_BYTE_PAIR(obj->state, obj->f0B, 0, 0);
        Actor_anim_select_yaw_pose((u8 *)obj, 0x21, 0);
        break;
    }
    St05_hopper_b_shadow_step(obj);
}

s32 Stg_actor_shadow_take_hit_b(StgRec *);
s32 Nearobj_append_single(u8 *a, s32 b, s32 c, s32 d, s32 e, u8 *f, s32 g, s32 h, s32 i);

/* Per-frame step of a stage object with the flag group at +0x348 (the tail: flags, a countdown at +0xA, the shadow position at +0xC, the link at +0x14):
 * saves the last animation index and the position, vector and rotation (pos2, fix2, rot2), re-seeds the halfword at +0x34A from rand(), sets or clears flag 0x10
 * by the block test Chase_step_toward_player on the record at +0x36C (only while flag 0x20 is clear), runs Stg_actor_shadow_take_hit_b when flag 4 is set, and then the handler of
 * D_80130B48[f09]. Flag 1 (the handler finished) puts sub-states 0..2, 4 and 5 back to 4, clears state/f0B and the flag; the countdown at +0xA runs down.
 * A changed animation index is applied with Actor_anim_select_yaw_pose, else Actor_anim_tick_b steps the animation; bit 1 of f00 starts the effect Shadow_queue_actor; with bit 0 of
 * f00 and flag 2 the shadow record (position raised by 0x28) is queued with Nearobj_append_single (flag 0x20 selects its last argument). Called by the init St05_init_variant_actor
 * and through the state table St05_hopper_b_handlers. */
void St05_hopper_b_shadow_step(StgRec *obj) {
    StgTail348 *tail;
    StgPos *shadow_pos;
    u8 anim; /* NEEDED (formlint): as s32 or u32, 2 differing lines */

    obj->prev_anim_id = obj->anim_id;
    ((StgMove *)obj)->pos2 = ((StgMove *)obj)->pos;
    ((StgMove *)obj)->fix2 = ((StgMove *)obj)->fix;
    ((StgMove *)obj)->rot2 = ((StgMove *)obj)->rot;
    obj->f15E = 0x4210;
    STG_SET_BYTE_PAIR_HALF(obj->sub.f2, obj->sub.cnt, rand()); /* the halfword over sub.f2 and sub.cnt, taken from the record base */
    tail = (StgTail348 *)((u8 *)obj + 0x348); /* PS1-layout: the StgSub and the tail (+0xC position, +0x14 flags/link) from the record base */
    if (!(tail->flags & 0x20) && Chase_step_toward_player((u8 *)obj + 0x36C, (u8 *)obj) != 0) { /* PS1-layout */
        tail->flags |= 0x10;
    } else {
        tail->flags &= 0xFFEF;
    }
    if (tail->flags & 4) {
        Stg_actor_shadow_take_hit_b(obj);
    }
    PS1_FN(StgFn, St05_hopper_b_handlers[3 + obj->f09])(obj); /* the handler table starts at D_80130B48, entry 3 of St05_hopper_b_handlers */
    if (tail->flags & 1) {
        switch (obj->f09) { /* matching form: the compare tree of this switch is the original's (an if chain gives other branches) */
        case 0:
        case 1:
        case 2:
        case 4:
        case 5:
            obj->f09 = 4;
            break;
        }
        STG_SET_BYTE_PAIR(obj->state, obj->f0B, 0, 0);
        tail->flags &= 0xFFFE;
    }
    if (tail->fA != 0) {
        tail->fA = tail->fA - 1;
    }
    anim = obj->anim_id;
    if (obj->prev_anim_id != anim) {
        Actor_anim_select_yaw_pose((u8 *)obj, anim, 0);
    } else {
        Actor_anim_tick_b(obj);
    }
    if (obj->f00 & 2) {
        Shadow_queue_actor((u8 *)obj, 0x30, 0x200, 0);
    }
    if ((obj->f00 & 1) && (tail->flags & 2)) {
        shadow_pos = (StgPos *)((u8 *)tail + 0xC); /* PS1-layout */
        *shadow_pos = obj->pos;
        shadow_pos->y -= 0x28;
        if (tail->flags & 0x20) { /* matching form: the call is written out in both arms (the last argument is 0x80 or 0) */
            Nearobj_append_single((u8 *)shadow_pos, 0x28, 0, 0x8000, obj->f01, (u8 *)tail + 0x14 /* PS1-layout */, 0x04000000, 0x800000, 0x80);
        } else {
            Nearobj_append_single((u8 *)shadow_pos, 0x28, 0, 0x8000, obj->f01, (u8 *)tail + 0x14 /* PS1-layout */, 0x04000000, 0x800000, 0);
        }
    }
}

/* Hands the record `rec` back to the 0x3C0-byte actor pool at D_8009F108: one call of Pool_defer_class20_free, which marks its slot for deferred release (a pending bit, masked by the in-use word) and clears its first byte; Pool_flush_pending_frees frees the slot later. */
void St05_defer_record_3C0_free_C644(StgRec *rec) {
    Pool_defer_class20_free((u8 *)rec);
}

/* The Stg_hopper_wait_hit family (same asm, tools/families.py --extent; m7-extfam3 r1): also st06, st0a, st10, st11 and st05's own Stg_hopper_wait_hit. The second copy in st05 (the suffix rule, docs/naming.md). */
/* Per-frame step of a stage object (st05): state 0 arms it (state 1, fAC cleared) and falls into state 1, which sets sub flag bit 0 once flag bit 4 is set
 * or damage (the low 24 bits of +0x35C) has been taken. */
void Stg_hopper_wait_hit_b(StgRec *obj) {
    StgTail348 *tail = (StgTail348 *)((u8 *)obj + 0x348); /* PS1-layout */
    u32 flags;

    switch (obj->state) {
    case 0:
        obj->state = obj->state + 1;
        obj->anim_id = 0;
        /* fallthrough */
    case 1:
        flags = tail->flags;
        if ((flags & 0x10) || (tail->hit_flags & 0x00FFFFFF)) { /* the low 24 bits of the word at +0x35C are the damage taken, not an OT link */
            tail->flags = flags | 1;
        }
        break;
    }
}

/* St05_step_low_hop, entry 1 of the handler table D_80130B48 (run by St05_hopper_b_shadow_step): the low hop, St05_step_high_hop's shape
 * with f44 = 0xD and f46 = -0x18 (a smaller rise; negative Y is up) and no landing sound. */
/* Switch on state, with t = the group at +0x348 (state 0 falls into state 1, and state 1 into state 2 once its count is below 0, in the same call). State 0: fAC = 0x21, f44 = 0xD, f46 = -0x18, f110 = 7, t f4 = 4, f350 = 0, t flags &= 0xFFF7, state 1. State 1: count t f4 down; while >= 0 and < 2,
 * Actor_move_by_heading(rec, f44, f46, 0) and Contact_move_actor; below 0: t f4 = 7, fAC = 0x22, state 2. State 2: t f4 counts down, f46 = (4 - t f4) * 8, Actor_move_by_heading(rec, f44 * 0x10, ...); Contact_move_actor hit mask:
 * hit & 0xF00 clears f44; hit & 0x1000 with t f4 <= 0 -> t f4 = 0x12, fAC = 0x23, state 3. State 3: count t f4 down; below 0: f110 = 6, t flags |= 9. */
void St05_step_low_hop(StgRec *obj) {
    StgTail348 *sub = (StgTail348 *)((u8 *)obj + 0x348); /* PS1-layout */
    u16 countdown; /* narrow: widening it to u32 or s32 changes 2 lines (the 16-bit shift pair on the countdown) */
    s32 next_countdown;
    s32 rise;
    s32 hit;

    switch (obj->state) {
    case 0:
        obj->state = obj->state + 1;
        obj->anim_id = 0x21;
        obj->vel_x = 0xD;
        obj->vel_y = -0x18;
        obj->f110 = 7;
        obj->sub.f4 = 4;
        obj->f350 = 0;
        obj->sub.flags = obj->sub.flags & 0xFFF7;
    case 1:
        countdown = sub->timer - 1;
        sub->timer = countdown;
        if ((s16)countdown >= 0) {
            if ((s16)countdown < 2) {
                Actor_move_by_heading((u8 *)obj, obj->vel_x, obj->vel_y, 0);
                Contact_move_actor((u8 *)obj);
            }
            return;
        }
        sub->timer = 7;
        obj->anim_id = 0x22;
        obj->state = obj->state + 1;
    case 2:
        next_countdown = *(u16 *)&sub->timer - 1;
        rise = 4 - next_countdown;
        sub->timer = next_countdown;
        obj->vel_y = rise * 8;
        Actor_move_by_heading((u8 *)obj, obj->vel_x * 0x10, (s32)((u32)rise << 19) >> 12, 0);
        hit = Contact_move_actor((u8 *)obj);
        if (hit != 0) {
            if (hit & 0xF00) {
                obj->vel_x = 0;
            }
            if ((hit & 0x1000) && sub->timer <= 0) {
                sub->timer = 0x12;
                obj->anim_id = 0x23;
                obj->state = obj->state + 1;
            }
        }
        break;
    case 3:
        countdown = obj->sub.f4 - 1;
        obj->sub.f4 = countdown;
        if ((s16)countdown < 0) {
            obj->f110 = 6;
            obj->sub.flags = obj->sub.flags | 9;
        }
        break;
    }
}
