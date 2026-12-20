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
extern u32 St05_scene_cue_actor_handlers[];
void St05_scene_cue_actor_run(ObjHdr *arg0);
extern u8 D_800C4C4F;
void Actor_anim_select_yaw_pose(u8 *, s32, s32);
void Actor_anim_tick_b(void *);
void St05_step_actor_cue_scene_3_then_free(StgRec *arg0);
extern u32 St05_offset_actor_handlers[];
void St05_dispatch_offset_actor(ObjHdr *arg0);
extern u32 St05_offset_actor_mode_handlers[];
void Shadow_queue_actor(u8 *actor, s32 flags8, s32 div64, s32 top2);
void Actor_anim_tick_b(void *rec);
void St05_offset_actor_frame_update(StgRec *arg0);
void St05_defer_record_3C0_free_BE44(StgRec *arg0);
void St05_step_offset_actor_animation_21(StgRec *arg0);
extern u32 St05_hopper_b_handlers[];
void Stg_run_state_clear_f35C_b(ObjHdr *h);
extern u32 D_80098844;
extern u8 St05_hopper_b_collision_bounds[];
void Table_lookup_entry_stage(u8 *, u8 *);
void Chase_init(u8 *, u8, u32);
void St05_init_variant_actor(StgRec *arg0);
void St05_defer_record_3C0_free_C644(StgRec *h);
/* Switch on state. Case 0: fAC = 0x25, f44 = -0xB, f46 = -0x18, f110 = 7, state += 1, the halfword at sub+4 = 4,
 * the halfword at sub+8 = 0, clears mask 0x0008 of the halfword at sub+0, then falls into case 1. Case 1:
 * decrements the halfword at sub+4; when the result is 0 or 1 (as an s16): Actor_move_by_heading(rec, f44, f46, 0),
 * Contact_move_actor(rec) and return; when it is >= 2: nothing; when it went negative: sub+4 = 0xB, fAC = 0x26, state
 * += 1 and falls into case 2. Case 2: t = the halfword at sub+4 minus 1, stored back; f46 = (8 - t) * 8;
 * Actor_move_by_heading(rec, f44 * 0x10, (s32)((8 - t) << 0x13) >> 0xC, 0); with v = Contact_move_actor(rec): v == 0 returns;
 * otherwise mask 0xF00 of v sets f44 = 0, and when mask 0x1000 of v is set and the halfword at sub+4 is <= 0:
 * sub+4 = 0x26, fAC = 0x27, state += 1 and return. Case 3: decrements the halfword at sub+4; when it goes
 * negative: sub+4 = 0x11, fAC = 0x28, state += 1 and falls into case 4. Case 4: decrements the halfword at sub+4;
 * when it goes negative: sets mask 0x0009 in the halfword at sub+0 and f110 = 6. */
void St05_step_one_shot_hop(StgRec *h) {
    StgTail348 *sub = (StgTail348 *)((u8 *)h + 0x348) /* PS1-layout */;
    s32 vertical_step;
    s32 hit_flags;
    /* NEEDED (formlint): local `initial_countdown`: u16 -> u32: 1 differing line. */
    /* NEEDED (formlint): local `initial_countdown`: u16 -> s32: 1 differing line. */
    u16 initial_countdown;
    /* NEEDED (formlint): local `landing_countdown`: u16 -> u32: 1 differing line. */
    /* NEEDED (formlint): local `landing_countdown`: u16 -> s32: 1 differing line. */
    u16 landing_countdown;
    /* NEEDED (formlint): local `final_countdown`: u16 -> u32: 1 differing line. */
    /* NEEDED (formlint): local `final_countdown`: u16 -> s32: 1 differing line. */
    u16 final_countdown;
    s32 move_countdown;

    switch (h->state) {
    case 0:
        h->anim_id = 0x25;
        h->vel_x = -0xB;
        h->vel_y = -0x18;
        h->f110 = 7;
        h->state = h->state + 1;
        sub->timer = 4;
        ((StgSubTail *)sub)->countdown = 0;
        sub->flags = sub->flags & 0xFFF7;
        /* fallthrough */
    case 1:
        initial_countdown = sub->timer - 1;
        sub->timer = initial_countdown;
        /* NEEDED (formlint): cast `(s16)` removed (expression): 13 differing lines, size 504 -> 472 B. */
        if ((s16)initial_countdown >= 0) {
            /* NEEDED (formlint): cast `(s16)` removed (expression): 10 differing lines, size 504 -> 508 B. */
            if ((s16)initial_countdown < 2) {
                Actor_move_by_heading((u8 *)h, h->vel_x, h->vel_y, 0);
                Contact_move_actor((u8 *)h);
                return;
            }
        } else {
            sub->timer = 0xB;
            h->anim_id = 0x26;
            h->state = h->state + 1;
        case 2:
            /* NEEDED (formlint): cast `(u16)` removed (expression): 1 differing line. */
            move_countdown = (u16)sub->timer - 1;
            vertical_step = 8 - move_countdown;
            sub->timer = move_countdown;
            h->vel_y = vertical_step * 8;
            Actor_move_by_heading((u8 *)h, h->vel_x * 0x10, (s32)((u32)vertical_step << 0x13) >> 0xC, 0);
            hit_flags = Contact_move_actor((u8 *)h);
            if (hit_flags != 0) {
                if (hit_flags & 0xF00) {
                    h->vel_x = 0;
                }
                if ((hit_flags & 0x1000) && ((s16)sub->timer <= 0)) {
                    sub->timer = 0x26;
                    h->anim_id = 0x27;
                    h->state = h->state + 1;
                    return;
                }
            } else {
            default:
                return;
            }
        }
        break;
    case 3:
        landing_countdown = sub->timer - 1;
        sub->timer = landing_countdown;
        /* NEEDED (formlint): cast `(s16)` removed (expression): 12 differing lines, size 504 -> 472 B. */
        if ((s16)landing_countdown < 0) {
            sub->timer = 0x11;
            h->anim_id = 0x28;
            h->state = h->state + 1;
        case 4:
            final_countdown = sub->timer - 1;
            sub->timer = final_countdown;
            /* NEEDED (formlint): cast `(s16)` removed (expression): 11 differing lines, size 504 -> 468 B. */
            if ((s16)final_countdown < 0) {
                sub->flags = sub->flags | 9;
                h->f110 = 6;
            }
        }
        break;
    }
}

s32 Bearing_turn_quadrant(StgPos *pos, u8 *sub, s16 angle, s32 flag);
u8 *Pool_take_small_effect(void);
extern u8 St05_leap_puff_frames[4]; /* the f4 value that triggers the spawn, by f0B */
extern u8 St05_leap_puff_points[4][4]; /* four rows of four f180 indexes, by f0B */

/* Per-frame handler of a stage object: it moves the object and responds to its collisions (turning it
 * around, playing a sound, sometimes spawning a hit effect); between moves it spawns groups of child effect
 * records at its stored points, then re-aims and starts over. Past a limit it frees itself. */
void St05_step_two_bounce_leap(StgRec *obj) {
    StgTail348 *tail = (StgTail348 *)((u8 *)obj + 0x348); /* PS1-layout */
    StgFx *fx;
    s32 i;
    s32 result;

    switch (obj->state) {
    case 4:
        if (!(tail->hit_flags & 0x20000000)) {
            if (tail->timer == St05_leap_puff_frames[obj->f0B]) {
                if (*(s16 *)((u8 *)tail + 0x34) /* PS1-layout */ < 3) {
                    i = 0;
                    do {
                        fx = (StgFx *)Pool_take_small_effect();
                        if (fx == NULL) {
                            break;
                        }
                        fx->flag = 3;
                        fx->kind = 0x83;
                        fx->f3 = 0;
                        fx->f1C = obj->f180[St05_leap_puff_points[obj->f0B][i]].vx;
                        fx->f1E = (u16)obj->f180[St05_leap_puff_points[obj->f0B][i]].vy - i * 0xC;
                        fx->f20 = obj->f180[St05_leap_puff_points[obj->f0B][i]].vz;
                        i++;
                    } while (i < 4);
                    obj->f0B = (obj->f0B + 1) & 3;
                }
            }
            tail->timer = (tail->timer + 1) & 0x3F;
            break;
        }
        result = Bearing_turn_quadrant(&((StgMove *)obj)->pos, (u8 *)tail + 0x1C /* PS1-layout */, obj->f56, 0);
        if (result & 0xFFFF0000) {
            obj->f56 = (result + 0x800) & 0xFFF;
        } else {
            obj->f56 = result;
        }
        STG_SET_BYTE_PAIR(obj->state, obj->f0B, 0, 0);
        /* fall through */
    case 0:
        obj->anim_id = 4;
        /* the first f44/f46 pair is overwritten later, but the stores must stay for matching: without them the function is 16 bytes shorter */
        obj->vel_x = -0x100;
        obj->vel_y = 0x300;
        obj->f0B = 0;
        obj->f110 = 7;
        obj->state = obj->state + 1;
        tail->f8 = 0;
        tail->timer = 0;
        tail->flags = (tail->flags | 0x20) & 0xFFB3;
        obj->vel_x = 0x100;
        obj->vel_y = -0x300;
        obj->accel_y = 0x80;
        Sound_queue_command_at(0xA2, &((StgMove *)obj)->pos);
        /* fall through */
    case 1:
    case 2:
        Actor_move_by_heading((u8 *)obj, obj->vel_x, obj->vel_y, 0);
        obj->vel_y = obj->vel_y + obj->accel_y;
        result = Contact_move_actor((u8 *)obj);
        if (result != 0) {
            if (result & 0xF00) {
                obj->f56 = (obj->f56 + 0x800) & 0xFFF;
            }
            if (result & 0x1000) {
                if (!(tail->flags & 0x40)) {
                    tail->flags |= 0x40;
                    if (tail->flags & 0x80) {
                        if (*(s16 *)((u8 *)tail + 0x34) /* PS1-layout */ < 3) {
                            *(s16 *)((u8 *)tail + 0x34) /* PS1-layout */ += 1;
                            Stage_pickup_drop_row(obj, &((StgMove *)obj)->pos, 1);
                        }
                    }
                    tail->flags |= 0x80;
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
    if ((u32)obj->f80 > 0x800000U && !(obj->f06 & 0x80)) {
        Pool_defer_class20_free((u8 *)obj);
    }
}

/* Steering step (state 0 first sets f44 = 0xC0, f66 = 0x18, fAC = 9): turns f56 toward the player (Bearing_step_yaw), moves by f44 and sets
 * pos.y / f20 from the ground height. A wall hit (mask 0xF00) or a rise of 0x11 or more over pos2 restores pos and fix and half-turns; the
 * low nine bits of the sub f2/cnt halfword at 0 set f09 = 1 and clear state and f0B. Plays sound 0xD7 on animation frames 0 and 8.
 * Single copy, so the St05_ prefix (the earlier comment proposed Stg_steer_with_ground_limit). */
/* D7 R2 (user 2026-11-11): the asm forms &rec->sub in s2 at entry (addiu s2, s1, 0x348) and keeps it across the four calls for its one
 * read (lhu 0x2(s2), the f2/cnt halfword: STG_GET_BYTE_PAIR_HALF, user 2026-11-10 question 31); tail is a real member's own type. */
/* Equivalence test (kept): src/pc/functest/st05_St05_steer_with_ground_limit.c (the wall and rise tests, the restore copy, the 0x1FF test, the frame sound, the re-reads after each call). */
/* FAKEMATCH(D7): the &rec->sub pointer formed at entry is held across four calls (Bearing_step_yaw, Actor_move_by_heading, Contact_move_actor, Record_height_probe) to its one read (D7, refused 2026-11-02; R2 scope: exactly one call, 2026-11-11 11:25) */
void St05_steer_with_ground_limit(StgRec *rec) {
    s32 collision_flags;
    s32 result;
    u32 frame;
    StgSub *tail = &rec->sub;
    PL_WORK *pl = (PL_WORK *)Player_work;

    switch (rec->state) {
    case 0:
        rec->state = 1;
        rec->vel_x = 0xC0;
        rec->f66 = 0x18;
        rec->anim_id = 9;
        /* falls into the running state */
    case 1:
        result = Bearing_step_yaw((SVECTOR *)&pl->pos, (SVECTOR *)&rec->pos, rec->f56, 0x18);
        rec->f56 = ((u16)rec->f56 + result) & 0xFFF;
        Actor_move_by_heading((u8 *)rec, rec->vel_x, 0, 0);
        collision_flags = Contact_move_actor((u8 *)rec);
        result = Record_height_probe((u8 *)rec);
        rec->pos.y = result;
        rec->f20 = (u32)result << 16;
        if ((collision_flags & 0xF00) != 0 || rec->pos.y - ((StgMove *)rec)->pos2.y >= 0x11) {
            ((StgMove *)rec)->pos = ((StgMove *)rec)->pos2;
            ((StgMove *)rec)->fix = ((StgMove *)rec)->fix2;
            rec->f56 = ((u16)rec->f56 + 0x800) & 0xFFF;
        }
        if ((STG_GET_BYTE_PAIR_HALF(tail->f2, tail->cnt) & 0x1FF) == 0) {
            rec->f09 = 1;
            STG_SET_BYTE_PAIR(rec->state, rec->f0B, 0, 0);
        }
        break;
    }
    frame = rec->fA4;
    if (frame == 0 || frame == 8) {
        Sound_queue_command_at(0xD7, &rec->pos);
    }
}

/* St05_step_high_hop, entry 5 of the handler table D_80130B48 (run by St05_hopper_b_shadow_step): a hop that rises (f46 = -0x40 and a
 * step that starts negative: negative Y is up), falls as the step grows and lands on the floor with animation 0x23 and sound 0xD8;
 * St05_step_low_hop is the same hop with a smaller rise. */
/* A four-state attack handler of the st05 boss (the twin of St05_step_one_shot_hop with animation 0x21..0x23): state 0 sets animation 0x21, the step f44 = 0x12 / f46 = -0x40,
 * the group 7, the countdown sub.f4 = 4 and clears flag bit 3; state 1 counts sub.f4 down and moves the object (Actor_move_by_heading, Contact_move_actor) on its last two
 * ticks, then reloads it with 12 and goes to animation 0x22; state 2 moves it with a step that grows as the countdown runs (f46 = (4 - f4) * 8), zeroes f44 on
 * a wall hit (bits 0xF00) and, on a floor hit (bit 0x1000) once the countdown is spent, reloads it with 0x12, goes to animation 0x23 and plays sound 0xD8;
 * state 3 counts sub.f4 down and then goes to group 6 with flag bits 0 and 3 set. */
void St05_step_high_hop(StgRec *h) {
    StgSub *sub = &h->sub; /* states 1 and 2 reach the tail through this pointer (s1), states 0 and 3 through the record (s0) */
    s32 reload = 0xC;      /* the state-1 reload, held in a register from the entry: a1 is loaded at the top, a literal is loaded at the store */
    s32 step;
    s32 hit;
    s32 cnt;

    switch (h->state) {
    case 0:
        h->state = h->state + 1;
        h->anim_id = 0x21;
        h->vel_x = 0x12;
        h->vel_y = -0x40;
        h->f110 = 7;
        h->sub.f4 = 4;
        h->f350 = 0;
        h->sub.flags = h->sub.flags & 0xFFF7;
        /* fallthrough */
    case 1:
        if (--sub->f4 >= 0) {
            if (sub->f4 < 2) {
                Actor_move_by_heading((u8 *)h, h->vel_x, h->vel_y, 0);
                Contact_move_actor((u8 *)h);
                return;
            }
            break;
        }
        sub->f4 = reload;
        h->anim_id = 0x22;
        h->state = h->state + 1;
        /* fallthrough */
    case 2:
        cnt = (u16)sub->f4 - 1;
        step = 4 - cnt;
        sub->f4 = cnt;
        h->vel_y = step * 8;
        Actor_move_by_heading((u8 *)h, h->vel_x * 0x10, (s32)((u32)step << 0x13) >> 0xC, 0);
        hit = Contact_move_actor((u8 *)h);
        if (hit != 0) {
            if (hit & 0xF00) {
                h->vel_x = 0;
            }
            if ((hit & 0x1000) && (sub->f4 <= 0)) {
                sub->f4 = 0x12;
                h->anim_id = 0x23;
                h->state = h->state + 1;
                Sound_queue_command(0xD8, 0, 0);
                return;
            }
        } else {
            return;
        }
        break;
    case 3:
        if (--h->sub.f4 < 0) {
            h->f110 = 6;
            h->sub.flags = h->sub.flags | 9;
        }
        break;
    }
}

extern u8 St05_hopper_b_burst_points[4]; /* the four f180 indexes the shower below takes its positions from */
/* The Stg_actor_shadow_take_hit family (same asm, tools/families.py --extent; m7-extfam3 r1): also st06, st0a, st0c, st10, st11 and st05's own Stg_actor_shadow_take_hit. The second copy in st05 (the suffix rule, docs/naming.md), on its own position table St05_hopper_b_burst_points. */
/* Damage handler of a stage enemy (returns 1). The hit word at +0x35C holds the damage in its low 24 bits and the kind of hit
 * in its top bits (0x38000000: struck by the player's attack). The damage comes off the hit points f6E (the old value goes to
 * fB2); at zero or below the object spawns four effect records at the part positions listed in St05_hopper_b_burst_points, enters state 3 and
 * clears the tail flags 0xC. While tail flag 8 is set the damage is totalled in the tail's fA; when the total reaches the
 * limit read through D_80098844 (or the hit carries 0x20000000) the object turns by Bearing_turn_quadrant's result and picks f09 1 or
 * 2. Plays the sounds 0xA0, 0xA2 and 0xA3; sets the colour halfword f15E to 0x7FFF (a flash). Its callers are the enemy's
 * state handlers (not read yet). */
s32 Stg_actor_shadow_take_hit_b(StgRec *obj) {
    StgTail348 *sub = (StgTail348 *)((u8 *)obj + 0x348); /* PS1-layout */
    StgFx *fx;
    s16 i; /* a halfword counter: as an s32, 69 differing lines, size 600 -> 588 B (formlint) */
    s32 turn_result;
    s16 damage_total; /* a halfword sum: as an s32, 6 differing lines (formlint) */
    u32 damage_word;
    u32 damage;

    damage_word = sub->hit_flags;
    damage = damage_word & 0x00FFFFFF; /* the low 24 bits: the damage */
    if (damage != 0) {
        if (damage_word & 0x38000000) {
            obj->fB2 = obj->f6E;
            obj->f6E = obj->f6E - damage;
            if (obj->f6E <= 0) {
                sub->flags &= 0xFFF3;
                obj->fB2 = -1;
                obj->f6E = -1;
                damage = PS1_P(u8, PS1_P(u32, D_80098844)[obj->f02])[0x19];
                i = 0;
                do {
                    fx = (StgFx *)Pool_take_small_effect();
                    if (fx == NULL) {
                        break;
                    }
                    fx->flag = 1;
                    fx->kind = 0x83;
                    fx->f3 = 3;
                    fx->f1C = obj->f180[St05_hopper_b_burst_points[i]].vx;
                    fx->f1E = obj->f180[St05_hopper_b_burst_points[i]].vy - i * 0xC;
                    fx->f20 = obj->f180[St05_hopper_b_burst_points[i]].vz;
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

extern u32 St05_near_actor_handlers[];

/* The per-frame step of the record whose state table starts Stg_near_actor_init: runs the handler by f08.
 * Runs the state handler of a stage record: calls the function that the table St05_near_actor_handlers holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void Stg_near_actor_run(ObjHdr *hdr) {
    StgRec *obj = (StgRec *)hdr;
    PS1_FN(StgFn, St05_near_actor_handlers[obj->f08])(obj);
}

/* The block at 0x348 of the record as this initialiser keeps its address in a register (PS1-layout: offsets from 0x348 in the comments; StgRec's sub, f350, f352,
 * f354 and f368). */
typedef struct {
    u16 flags;      /* 0x00 */
    u8 pad2[0x6];
    s16 f8;         /* 0x08 (StgRec f350) */
    u16 home_heading;         /* 0x0A (StgRec f352) */
    StgPos pos;     /* 0x0C (StgRec f354) */
    u8 pad14[0xC];
    u16 near_range;        /* 0x20 (StgRec f368) */
} StgSub348;
STATIC_ASSERT(sizeof(StgSub348) == 0x22, stgsub348_size);
extern u8 St05_near_actor_reach_box[];
void Stg_near_actor_step(StgRec *);
/* Set-up of a "near actor", a stage object that is stepped, drawn and tested for collision only while the player is near (every stage overlay with such
 * objects carries a copy of this function and of Stg_near_actor_step; identical asm: tools/families.py). Sets bit 1 of the flag byte f00 and registers the record
 * with Table_lookup_entry_stage (passing the address of f03 when f03 is non-zero, else 0; what that does is not read). The kind f02 picks two 16-bit size words: f158 holds
 * the pair and f15C the second one (kind 0x26: 0x1D7; 0x24, 0x30, 0x42, 0x53, 0x5C, 0x44: 0x21A; 0x5E: 0x1C0 and 0x180; any other kind: 0x200). Sets the tint
 * f15E to 0x4210. Fills the block at 0x348 (StgSub348): flags = 2, f8 = 0, the half-width f368 of the near box (0x2710 when bit 4 of f0D is set, else 0x1388), a
 * copy of the position and the heading f56. Then points f10 at a stage-local table, clears f54, f58, f44, f48, f6E, fB0, fB2 and f78, sets f08 = 1 (the state
 * of the table whose handler is Stg_near_actor_step), state = 0, f0B = 0 and f09 = f0D & 7 (the mode), starts animation 0 (Actor_anim_select_yaw_pose) and runs
 * Stg_near_actor_step once. Argument: the actor record. Returns nothing. */
void Stg_near_actor_init(StgRec *actor) {
    StgSub348 *sub = (StgSub348 *)((u8 *)actor + 0x348); /* PS1-layout */
    u32 size_b;
    u32 kind;

    actor->f00 |= 2;
    if (actor->f03 != 0) {
        Table_lookup_entry_stage((u8 *)actor, &actor->f03);
    } else {
        Table_lookup_entry_stage((u8 *)actor, 0);
    }
    kind = actor->f02;
    if (kind == 0x26) {
        actor->scale_xy = 0x1D701D7;
        size_b = 0x1D7;
    } else if (kind == 0x24 || kind == 0x30 || kind == 0x42 || kind == 0x53 || kind == 0x5C || kind == 0x44) {
        actor->scale_xy = 0x21A021A;
        size_b = 0x21A;
    } else if (kind == 0x5E) {
        actor->scale_xy = 0x20001C0;
        size_b = 0x180;
    } else {
        actor->scale_xy = 0x2000200;
        size_b = 0x200;
    }
    STG_SET_SCALEZ_COLOUR(actor, size_b, 0);
    actor->f15E = 0x4210;
    sub->flags = 2;
    sub->f8 = 0;
    /* f0D read twice: caching it in a local gives 16 differing lines (448 -> 444 B) (formlint) */
    if (actor->f0D & 0x10) {
        sub->near_range = 0x2710;
    } else {
        sub->near_range = 0x1388;
    }
    sub->pos = actor->pos;
    sub->home_heading = actor->f56;
    actor->f10 = PS1_A(St05_near_actor_reach_box);
    actor->rot_x = 0;
    actor->rot_z = 0;
    actor->vel_x = 0;
    actor->vel_z = 0;
    actor->f6E = 0;
    actor->fB0 = 0;
    actor->fB2 = 0;
    actor->f78 = 0;
    actor->f08 = 1;
    actor->state = 0;
    actor->f0B = 0;
    actor->f09 = actor->f0D & 7;
    Actor_anim_select_yaw_pose((u8 *)actor, 0, 0);
    Stg_near_actor_step(actor);
}

extern u32 St05_near_actor_draw_parameters[][3];
extern u32 St05_near_actor_mode_handlers[];
void Stg_near_selected_mode_set(StgRec *);
u8 Stg_player_in_front_box(StgRec *, s32, s32);
void Hit_queue_test(u8 *, s32, s32, u32);

/* An actor's per-frame step while the player is near (state 1 of the state table; Stg_near_actor_init runs it once at the end of its set-up): only when the player
 * is inside the box of half-width f368 around the actor (Stg_player_in_front_box with no look-ahead) it keeps last frame's animation number (fAD = fAC), copies the position,
 * the fixed-point position and the rotation to their second copies, resets the tint f15E to 0x4210, calls Stg_near_selected_mode_set when the sub-record's flag 2 is set, runs the
 * mode handler St05_near_actor_mode_handlers[f09], puts the height f16/f20 on the ground (Record_height_probe) unless bit 0x20 of f0D is set, starts the new animation (Actor_anim_select_yaw_pose) when fAC
 * changed or else steps the current one (Actor_anim_tick_b), draws with the three words of the row St05_near_actor_draw_parameters[f02] (Shadow_queue_actor) when flag 2 of byte f00 is set, and
 * queues the collision test (Hit_queue_test) with kind 1, or 3 when the sub-record's flag 2 is clear. Argument: the actor record. The same function in every stage
 * overlay that has near actors (identical asm: tools/families.py); the two calls with the two kinds stay two calls, a single call with a ternary or a variable
 * for the kind changes 5 lines and the size (440 B vs 444 B). */
void Stg_near_actor_step(StgRec *actor) {
    StgSub *sub = &actor->sub;
    u32 *shape = St05_near_actor_draw_parameters[actor->f02];
    s32 ground_y;
    u8 animation; /* matching: the animation byte as an unsigned byte (a wider type adds 2 differing lines) */

    if (Stg_player_in_front_box(actor, 0, actor->f368)) {
        actor->prev_anim_id = actor->anim_id;
        ((StgMove *)actor)->pos2 = ((StgMove *)actor)->pos;
        ((StgMove *)actor)->fix2 = ((StgMove *)actor)->fix;
        ((StgMove *)actor)->rot2 = ((StgMove *)actor)->rot;
        actor->f15E = 0x4210;
        if (sub->flags & 2) {
            Stg_near_selected_mode_set(actor);
        }
        PS1_FN(StgFn, St05_near_actor_mode_handlers[actor->f09])(actor);
        if (!(actor->f0D & 0x20)) {
            ground_y = Record_height_probe((u8 *)actor);
            actor->pos.y = ground_y;
            actor->f20 = (u32)ground_y << 16;
        }
        animation = actor->anim_id;
        if (actor->prev_anim_id != animation) {
            Actor_anim_select_yaw_pose((u8 *)actor, animation, 0);
        } else {
            Actor_anim_tick_b(actor);
        }
        if (actor->f00 & 2) {
            Shadow_queue_actor((u8 *)actor, shape[0], shape[1], shape[2]);
        }
        if (sub->flags & 2) {
            Hit_queue_test((u8 *)actor, 1, -1, 0U); /* matching: two calls; a `mode` local or a ternary argument gives 5 differing lines and 440 B for 444 */
        } else {
            Hit_queue_test((u8 *)actor, 3, -1, 0U);
        }
    }
}

/* State 2 of the near-actor record (the table of Stg_near_actor_run): the release.
 * Hands the record `rec` back to the 0x3C0-byte actor pool at D_8009F108: one call of Pool_defer_class20_free, which marks its slot for deferred release (a pending bit, masked by the in-use word) and clears its first byte; Pool_flush_pending_frees frees the slot later. */
void Stg_near_actor_release(StgRec *rec) {
    Pool_defer_class20_free((u8 *)rec);
}

extern u32 St05_idle_state_handlers[];

/* Mode 0 of a near actor (the mode table of Stg_near_actor_step): stands, waits and plays its kind's idle action.
 * Runs the state handler of a stage record: calls the function that the table St05_idle_state_handlers holds at the record's state byte state (offset 0x0A), with the record as its argument. */
void Stg_idle_run(StgRec *obj) {
    PS1_FN(StgFn, St05_idle_state_handlers[obj->state])(obj);
}

extern u8 St05_idle_wait_delays[][16];
s32 Stg_near_stand_anim(s32);
/* State 0 of the idle mode: the stand animation and a random wait f350 from the row f0E & 3, then state 1.
 * fAC = Stg_near_stand_anim(f02); f350 = the byte St05_idle_wait_delays[f0E & 3][rand() & 0xF]; state += 1. */
void Stg_idle_wait_start(StgRec *obj) {
    u8 *row = St05_idle_wait_delays[obj->f0E & 3];

    obj->anim_id = Stg_near_stand_anim(obj->f02);
    obj->f350 = row[rand() & 0xF];
    obj->state++;
}

s32 Stg_near_action_anim(s32);

/* State 1 of the idle mode: counts the wait f350 down, then starts the kind's idle action animation (state 2; f350 = 0x78 for kind 0x49, else 1).
 * f350 -= 1; when it reaches 0: f350 = 0x78 if f02 == 0x49, else 1; fAC = Stg_near_action_anim(f02); state += 1. */
void Stg_idle_wait(StgRec *obj) {
    obj->f350--;
    if (obj->f350 == 0) {
        if (obj->f02 == 0x49) {
            obj->f350 = 0x78;
        } else {
            obj->f350 = 1;
        }
        obj->anim_id = Stg_near_action_anim(obj->f02);
        obj->state++;
    }
}

/* State 2 of the idle mode: after the countdown f350, waits for the animation's end mark (fA7 < 0): kind 0x49 then plays animation 9 (state 3), the others start over (state 0).
 * When f350 is 0, or decrementing it gives 0 (f350 is only decremented when it was nonzero), and fA7 < 0: f02 ==
 * 0x49 sets fAC = 9 and state += 1; any other f02 sets state = 0. */
void Stg_idle_action_end(StgRec *obj) {
    if (obj->f350 == 0 || --obj->f350 == 0) {
        if (obj->fA7 < 0) {
            if (obj->f02 == 0x49) {
                obj->anim_id = 9;
                obj->state++;
            } else {
                obj->state = 0;
            }
        }
    }
}

/* State 3 of the idle mode (the table of Stg_idle_run): waits for the action animation to end, then the idle starts again.
 * Sets state = 0 when fA7 < 0. */
void Stg_idle_anim_wait(StgRec *obj) {
    if (obj->fA7 < 0) {
        obj->state = 0;
    }
}

extern u32 St05_near_mode1_state_handlers[];

/* Mode 1 of a near actor (the mode table of Stg_near_actor_step; the name keeps the number while the mode's meaning is open): one of the modes f0D & 7 can start an actor in (a walk along its path with turns and waits).
 * Runs the state handler of a stage record: calls the function that the table St05_near_mode1_state_handlers holds at the record's state byte state (offset 0x0A), with the record as its argument. */
void Stg_near_mode1_run(StgRec *obj) {
    PS1_FN(StgFn, St05_near_mode1_state_handlers[obj->state])(obj);
}


/* State 0 of near-actor mode 1 (the table of Stg_near_mode1_run): sets up the walk leg.
 * f35C = 0; f35E = f366 = f0E * 8; f44 = Stg_near_move_speed(rec, 1); f46 = 0; f48 = 0; state += 1. */
void Stg_near_mode1_begin(StgRec *obj) {
    obj->f35C = 0;
    obj->f35E = obj->f366 = obj->f0E * 8;
    obj->vel_x = Stg_near_move_speed(obj, 1);
    obj->vel_y = 0;
    obj->vel_z = 0;
    obj->state++;
}

extern u8 St05_near_mode1_delay_rows[][16];
extern u8 St05_near_mode1_action_choices[];
s32 Stg_near_walk_anim(u8);
extern u8 St05_near_mode1_turn_delays[];
/* State 1 of near-actor mode 1 (the table of Stg_near_mode1_run): picks the next step of the walk.
 * With a byte s = St05_near_mode1_action_choices[(f0D & 0x30) + (rand() & 0xF)] and the tail at +0x348 as t, s == 0: fAC =
 * Stg_near_walk_anim(f02) and f44 = Stg_near_move_speed(rec, 1). s == 1: fAC = Stg_near_stand_anim(f02), row = St05_near_mode1_delay_rows[1]. Any
 * other s: when f35E == (s16)f366, s = 0xFF and the arm is left; otherwise fAC = Stg_near_walk_anim(f02), f64 = f352
 * when f35C != 0 else (f352 + 0x800) & 0xFFF, row = St05_near_mode1_turn_delays. Then f350 = row[rand() & 0xF] (row is
 * St05_near_mode1_delay_rows[0] unless set above), and when s != 0xFF: state = state + 1 + s. */
void Stg_near_mode1_pick(StgRec *rec) {
    StgSubTail *t;
    u8 *row = St05_near_mode1_delay_rows[0];
    u8 *idx = St05_near_mode1_action_choices + ((u8)rec->f0D & 0x30);
    /* NEEDED: Widening the selector to u32 or s32 changes 14 lines (356 -> 352 B). */
    u8 s;

    s = idx[rand() & 0xF];
    /* NEEDED: Reading the separate StgRec tail members changes 42 lines (356 -> 336 B). */
    t = (StgSubTail *)((u8 *)rec + 0x348); /* PS1-layout: the st05 tail at +0x348 */
    switch (s) {
    case 0:
        rec->anim_id = Stg_near_walk_anim(rec->f02);
        rec->vel_x = Stg_near_move_speed(rec, 1);
        break;
    case 1:
        rec->anim_id = Stg_near_stand_anim(rec->f02);
        row = St05_near_mode1_delay_rows[1];
        break;
    default:
        if (t->f16 == (s16)t->f1E) {
            s = 0xFF;
            break;
        }
        rec->anim_id = Stg_near_walk_anim(rec->f02);
        /* NEEDED: Caching the tail heading changes 19 lines (356 -> 340 B). */
        rec->f64 = (t->f14 != 0) ? t->home_heading : (t->home_heading + 0x800) & 0xFFF;
        row = St05_near_mode1_turn_delays;
        break;
    }
    t->countdown = row[rand() & 0xF];
    if (s != 0xFF) {
        s32 st = rec->state + 1;

        rec->state = s + st;
    }
}

/* State 2 of near-actor mode 1 (the table of Stg_near_mode1_run): walks one frame of the leg.
 * Actor_move_by_heading(rec, f44, 0, 0). Then f35E -= 1: at 0, f64 = (f35C != 0 ? f0F & 0xF : f0F >> 4) << 8 and state =
 * 5. Otherwise f350 -= 1: at 0, state = 1; otherwise when Stg_player_in_front_box(rec, 0x40, 0x64) is nonzero: fAC
 * = Stg_near_stand_anim(f02), f350 = 0x3C, state = 9. */
void Stg_near_mode1_walk(StgRec *obj) {
    Actor_move_by_heading((u8 *)obj, obj->vel_x, 0, 0);
    if (--obj->f35E == 0) {
        /* NEEDED (formlint): reread `obj->f0F` x2 cached in a new local of the field's own type: 12 differing
         * lines, size 228 -> 216 B. */
        obj->f64 = ((obj->f35C != 0) ? ((u8)obj->f0F & 0xF) : ((u8)obj->f0F >> 4)) << 8;
        obj->state = 5;
    } else if (--obj->f350 == 0) {
        obj->state = 1;
    } else if (Stg_player_in_front_box(obj, 0x40, 0x64) != 0) {
        obj->anim_id = Stg_near_stand_anim(obj->f02);
        obj->f350 = 0x3C;
        obj->state = 9;
    }
}

/* State 3 of near-actor mode 1 (the table of Stg_near_mode1_run); the same code is Stg_near_mode2_wait and Stg_wander_wait.
 * Countdown step: decrements the halfword at offset 0x350 of a stage record and, when it reaches zero, sets the record's state byte (offset 0x0A) to 1. */
void Stg_near_mode1_wait(StgRec *hdr) {
    /* PS1-layout: halfword countdown at +0x350, loaded with lhu (StgRec.f350 is s16, so it stays raw) */
    if (--*(s16 *)((u8 *)hdr + 0x350) == 0) {
        hdr->state = 1;
    }
}

s32 Bearing_step_toward_angle(s32, s32, s32);

/* State 4 of near-actor mode 1 (the table of Stg_near_mode1_run): turns to walk the leg back.
 * delta = Bearing_step_toward_angle(f64, f56, 0x40). When delta == 0: state = 1, f35C = 1 - f35C, f35E = f366 - f35E. Then
 * always f56 = (f56 + delta) & 0xFFF. */
void Stg_near_mode1_turn_around(StgRec *obj) {
    /* NEEDED (formlint): local `delta`: s16 -> s32: 2 differing lines, size 124 -> 120 B. */
    s16 delta;

    delta = Bearing_step_toward_angle(obj->f64, obj->f56, 0x40);
    if (delta == 0) {
        obj->state = 1;
        obj->f35C = 1 - obj->f35C;
        obj->f35E = obj->f366 - obj->f35E;
    }
    obj->f56 = (obj->f56 + delta) & 0xFFF;
}

/* State 5 of near-actor mode 1 (the table of Stg_near_mode1_run): turns to the heading at the end of the leg.
 * delta = Bearing_step_toward_angle(f64, f56, 0x40). When delta == 0: f350 = 0x14, fAC = Stg_near_stand_anim(f02), state += 1. Then
 * always f56 = (f56 + delta) & 0xFFF. */
void Stg_near_mode1_leg_end_turn(StgRec *obj) {
    /* NEEDED (formlint): local `delta`: s16 -> s32: 3 differing lines, size 124 -> 120 B. */
    s16 delta = Bearing_step_toward_angle(obj->f64, obj->f56, 0x40);

    if (delta == 0) {
        obj->f350 = 0x14;
        obj->anim_id = Stg_near_stand_anim(obj->f02);
        obj->state++;
    }
    obj->f56 = (obj->f56 + delta) & 0xFFF;
}


/* State 6 of near-actor mode 1 (the table of Stg_near_mode1_run): starts the action at the end of the leg.
 * f350 -= 1; when it reaches 0: fAC = Stg_near_action_anim(f02), f350 = 0x46, state += 1. */
void Stg_near_mode1_action_start(StgRec *obj) {
    obj->f350--;
    if (obj->f350 == 0) {
        obj->anim_id = Stg_near_action_anim(obj->f02);
        obj->f350 = 0x46;
        obj->state++;
    }
}

/* State 7 of near-actor mode 1 (the table of Stg_near_mode1_run): waits out the action, then heads back along the leg.
 * When fA7 < 0 and f02 != 0x49: fAC = Stg_near_stand_anim(f02). Then f350 -= 1; when it reaches 0: f02 == 0x49 sets fAC
 * = 9 and state = 10, otherwise fAC = Stg_near_walk_anim(f02) and state += 1; then in both cases f64 = f352 when f35C
 * != 0 else (f352 + 0x800) & 0xFFF, and f35E = f366. */
void Stg_near_mode1_action_wait(StgRec *rec) {
    /* NEEDED: Reading the separate StgRec tail members changes 24 lines (232 -> 220 B). */
    StgSubTail *t = (StgSubTail *)((u8 *)rec + 0x348); /* PS1-layout: the st05 tail at +0x348 */

    if (rec->fA7 < 0 && rec->f02 != 0x49) {
        rec->anim_id = Stg_near_stand_anim(rec->f02);
    }
    if (--t->countdown == 0) {
        if (rec->f02 == 0x49) {
            rec->anim_id = 9;
            rec->state = 10;
        } else {
            rec->anim_id = Stg_near_walk_anim(rec->f02);
            rec->state++;
        }
        /* NEEDED: Caching the tail heading changes 12 lines (232 -> 216 B). */
        rec->f64 = (t->f14 != 0) ? t->home_heading : (t->home_heading + 0x800) & 0xFFF;
        t->f16 = t->f1E;
    }
}

/* State 8 of near-actor mode 1 (the table of Stg_near_mode1_run): turns to the leg heading, back at the start when the leg is done.
 * delta = Bearing_step_toward_angle(f64, f56, 0x40); f56 = (f56 + delta) & 0xFFF. When delta == 0: state = 1; when f35C != 0
 * also pos = f354, the 16.16 position (fix) = each pos halfword << 16, and f56 = f352; then f35C = 1 - f35C. */
void Stg_near_mode1_turn_home(StgRec *obj) {
    StgMove *m = (StgMove *)obj;
    /* NEEDED (formlint): local `delta`: s16 -> s32: 1 differing line, size 188 -> 184 B. */
    s16 delta = Bearing_step_toward_angle(obj->f64, obj->f56, 0x40);

    obj->f56 = (obj->f56 + delta) & 0xFFF;
    if (delta == 0) {
        obj->state = 1;
        if (obj->f35C != 0) {
            obj->pos = obj->f354;
            m->fix.x = (s32)((u32)m->pos.x << 16);
            m->fix.y = (s32)((u32)m->pos.y << 16);
            m->fix.z = (s32)((u32)m->pos.z << 16);
            obj->f56 = obj->f352;
        }
        obj->f35C = 1 - obj->f35C;
    }
}

/* State 9 of near-actor mode 1 (the table of Stg_near_mode1_run): waits while the player blocks the way.
 * f350 -= 1; when it reaches 0: with Stg_player_in_front_box(rec, 0x40, 0x64) nonzero, f35E >= f366 - 5 sets f350
 * = 0x3C, otherwise fAC = Stg_near_walk_anim(f02), state = 4 and f64 = (f56 + 0x800) & 0xFFF; with it zero, state = 1. */
void Stg_near_mode1_blocked_wait(StgRec *obj) {
    if (--obj->f350 == 0) {
        if (Stg_player_in_front_box(obj, 0x40, 0x64)) {
            if (obj->f35E >= obj->f366 - 5) {
                obj->f350 = 0x3C;
            } else {
                obj->anim_id = Stg_near_walk_anim(obj->f02);
                obj->state = 4;
                obj->f64 = (obj->f56 + 0x800) & 0xFFF;
            }
        } else {
            obj->state = 1;
        }
    }
}


/* State 10 of near-actor mode 1 (the table of Stg_near_mode1_run): waits for the animation to end.
 * When fA7 < 0: state = 8, fAC = Stg_near_walk_anim(f02). */
void Stg_near_mode1_anim_wait(StgRec *obj) {
    if (obj->fA7 < 0) {
        obj->state = 8;
        obj->anim_id = Stg_near_walk_anim(obj->f02);
    }
}

extern u32 St05_near_mode2_state_handlers[];

/* Mode 2 of a near actor (the mode table of Stg_near_actor_step; the name keeps the number while the mode's meaning is open): one of the modes f0D & 7 can start an actor in (a walk to and fro; the meaning of its tail flags is not read).
 * Runs the state handler of a stage record: calls the function that the table St05_near_mode2_state_handlers holds at the record's state byte state (offset 0x0A), with the record as its argument. */
void Stg_near_mode2_run(StgRec *obj) {
    PS1_FN(StgFn, St05_near_mode2_state_handlers[obj->state])(obj);
}

/* State 0 of near-actor mode 2 (the table of Stg_near_mode2_run): sets up the to-and-fro walk.
 * f35C = f35E = f362 = f46 = f48 = 0; f360 = f366 = f0E << 3; state += 1. */
void Stg_near_mode2_begin(StgRec *obj) {
    u32 state = obj->state;
    u32 e = obj->f0E;
    s32 v;
    obj->f35C = 0;
    obj->f35E = 0;
    obj->f362 = 0;
    obj->vel_y = 0;
    obj->vel_z = 0;
    state++;
    v = e << 3;
    obj->f366 = v;
    obj->f360 = v;
    obj->state = state;
}

extern u8 St05_near_mode2_delays[][16];
extern u8 St05_near_mode2_action_choices[];
/* State 1 of near-actor mode 2 (the table of Stg_near_mode2_run): picks the next step of the walk.
 * Chooses a random row, advances the actor state and selects its animation/speed.
 * The row supplies a second random value for the tail countdown; mask 0x08
 * selects the fixed animation. Actor identity and row meanings remain unknown. */
/* FAKEMATCH(countdown-row): the countdowns row pointer is formed before rand() and read once after it (refused 2026-11-07) */
void Stg_near_mode2_pick(StgRec *rec) {
    /* Two distinct tail fields: f16 selects the state step; f8 receives the delay.
     * The typed pointer therefore has two honest uses across calls (D7 ruling). */
    StgSubTail *tail;
    u8 *delay_row = St05_near_mode2_delays[0];
    s32 choice = St05_near_mode2_action_choices[rand() & 0xF];

    tail = (StgSubTail *)((u8 *)rec + 0x348); /* PS1-layout */
    switch (choice) {
    case 0:
        if (tail->f16 == 0) {
            rec->state++;
        } else {
            rec->state += 2;
        }
        if (rec->f0D & 8) {
            rec->vel_x = Stg_near_move_speed(rec, 2);
            rec->anim_id = 2;
        } else {
            rec->vel_x = Stg_near_move_speed(rec, 1);
            rec->anim_id = Stg_near_walk_anim(rec->f02);
        }
        delay_row = St05_near_mode2_delays[0];
        break;
    case 1:
        rec->anim_id = Stg_near_stand_anim(rec->f02);
        delay_row = St05_near_mode2_delays[1];
        rec->state += 3;
        break;
    case 2:
        rec->anim_id = Stg_near_walk_anim(rec->f02);
        delay_row = St05_near_mode2_delays[2];
        rec->f364 = (rec->f56 + 0x800) & 0xFFF;
        rec->state += 4;
        break;
    }
    tail->countdown = delay_row[rand() & 0xF];
}

/* State 2 of near-actor mode 2 (the table of Stg_near_mode2_run): walks one frame of the to-and-fro leg.
 * Steps movement and two countdowns, snapping the record position at the turn gates.
 * Calls movement, player-front and animation helpers; updates heading and state.
 * The actor's game identity is unknown. MATCHING since m7-stagerule1 (F62): the first gate when the tail's f1A (StgRec f362) is 0, the
 * second when it is not; equivalence test (kept): src/pc/functest/st05_Stg_near_mode2_walk.c. */
void Stg_near_mode2_walk(StgRec *rec) {
    StgSubTail *tail;

    tail = (StgSubTail *)((u8 *)rec + 0x348); /* PS1-layout: the tail of the record from +0x348 */
    if (tail->f1A == 0 && rec->f35C == 0 && rec->f360 == rec->f366) { /* f1A is read again by the second gate: the first gate fails on any of its three tests */
        rec->f56 = rec->f352;
        rec->pos = rec->f354;
    } else if (tail->f1A != 0 && tail->f14 == 0 && tail->f18 == 1) {
        rec->f56 = (tail->home_heading + 0x800) & 0xFFF;
        rec->pos = *(StgPos *)((u8 *)tail + 0xC); /* PS1-layout */
    } else {
        goto step;
    }
    rec->f1C = (s32)((u32)(s32)rec->pos.x << 16);
    rec->f20 = (u32)(s32)rec->pos.y << 16; /* the position's y, between x and z */
    rec->f24 = (u32)(s32)rec->pos.z << 16;
step:
    Actor_move_by_heading((u8 *)rec, rec->vel_x, 0, 0);
    tail->f18--;
    if (tail->f18 == 0) {
        rec->f64 = (rec->f56 + 0x800) & 0xFFF;
        tail->f16 = 1 - tail->f16;
        rec->state = 1;
    } else {
        tail->countdown--;
        if (tail->countdown == 0) {
            rec->state = 1;
        } else if (Stg_player_in_front_box(rec, 0x40, 0x64)) {
            rec->anim_id = Stg_near_stand_anim(rec->f02);
            tail->countdown = 0x3C;
            rec->state = 6;
        }
    }
}

/* Stg_turn_step: heading step of a stage record, a mode handler the overlay's handler table calls with the record (obj). turn is the shortest signed turn
 * Bearing_step_toward_angle returns for the record's f64, its heading f56 and the byte f0F; it is made non-negative when f362 is 0 and non-positive otherwise. A zero
 * turn flips two flags of the tail block at +0x348 (f14 and f16 each become 1 - f), copies the tail's f1E to f18 and sets state 1; otherwise a countdown in
 * the tail (f8) ends in state 1, or, when Stg_player_in_front_box(obj, 0x40, 0x64) reports a hit, the countdown is reloaded with 0x3C, fAC gets Stg_near_stand_anim(f02),
 * state 6 is set and the function returns. In the other cases the heading f56 advances by turn (mod 0x1000) and Actor_move_by_heading is called with the record, f44,
 * 0 and 0. What the tail flags and the countdown stand for is not known. */
void Stg_turn_step(StgRec *obj) {
    StgSubTail *tail;
    s32 turn;

    turn = Bearing_step_toward_angle(obj->f64, obj->f56, (s8)obj->f0F);
    tail = (StgSubTail *)((u8 *)obj + 0x348); /* PS1-layout: the tail of the record from +0x348 */
    if (obj->f362 == 0 ? (s16)turn < 0 : (s16)turn > 0) { /* codegen: one combined condition and one negation reproduce the original branch layout; two nested ifs do not */
        turn = -turn;
    }
    if ((s16)turn == 0) {
        tail->f14 = 1 - tail->f14;
        tail->f18 = tail->f1E;
        tail->f16 = 1 - tail->f16;
        obj->state = 1;
    } else if (--tail->countdown == 0) {
        obj->state = 1;
    } else if (Stg_player_in_front_box(obj, 0x40, 0x64) & 0xFF) {
        obj->anim_id = Stg_near_stand_anim(obj->f02);
        tail->countdown = 0x3C;
        obj->state = 6;
        return;
    }
    obj->f56 = (obj->f56 + (s16)turn) & 0xFFF;
    Actor_move_by_heading((u8 *)obj, obj->vel_x, 0, 0);
}

/* State 4 of near-actor mode 2 (the table of Stg_near_mode2_run); the same code as Stg_near_mode1_wait.
 * Countdown step: decrements the halfword at offset 0x350 of a stage record and, when it reaches zero, sets the record's state byte (offset 0x0A) to 1. */
void Stg_near_mode2_wait(StgRec *hdr) {
    /* PS1-layout: halfword countdown at +0x350, loaded with lhu (StgRec.f350 is s16, so it stays raw) */
    if (--*(s16 *)((u8 *)hdr + 0x350) == 0) {
        hdr->state = 1;
    }
}

/* State 5 of near-actor mode 2 (the table of Stg_near_mode2_run): turns to walk the leg back.
 * delta = Bearing_step_toward_angle(f364, f56, f350). When (s16)delta == 0: f35C = 1 - f35C if f35E != 0, then state = 1, f362
 * = 1 - f362, f360 = f366 - f360 + 1. Then always f56 = (f56 + (s16)delta) & 0xFFF. */
void Stg_near_mode2_turn_around(StgRec *obj) {
    s32 delta = Bearing_step_toward_angle(obj->f364, obj->f56, obj->f350);

    /* NEEDED (formlint): cast `(s16)` removed (expression): 2 differing lines, size 168 -> 164 B. */
    if ((s16)delta == 0) {
        if (obj->f35E != 0) {
            obj->f35C = 1 - obj->f35C;
        }
        obj->state = 1;
        obj->f362 = 1 - obj->f362;
        obj->f360 = obj->f366 - obj->f360 + 1;
    }
    obj->f56 = (obj->f56 + (s16)delta) & 0xFFF;
}

/* State 6 of near-actor mode 2 (the table of Stg_near_mode2_run): waits while the player blocks the way.
 * f350 -= 1; when it reaches 0: with Stg_player_in_front_box(rec, 0x40, 0x64) nonzero: fAC = Stg_near_walk_anim(f02),
 * f350 = 0x64, state = 5, f364 = (f56 + 0x800) & 0xFFF; with it zero: state = 1. */
void Stg_near_mode2_blocked_wait(StgRec *obj) {
    if (--obj->f350 == 0) {
        if (Stg_player_in_front_box(obj, 0x40, 0x64)) {
            obj->anim_id = Stg_near_walk_anim(obj->f02);
            obj->f350 = 0x64;
            obj->state = 5;
            obj->f364 = (obj->f56 + 0x800) & 0xFFF;
        } else {
            obj->state = 1;
        }
    }
}

extern u32 St05_wander_state_handlers[];

/* Mode 3 of a near actor (the mode table of Stg_near_actor_step): wanders around its home position inside a box.
 * Runs the state handler of a stage record: calls the function that the table St05_wander_state_handlers holds at the record's state byte state (offset 0x0A), with the record as its argument. */
void Stg_wander_run(StgRec *obj) {
    PS1_FN(StgFn, St05_wander_state_handlers[obj->state])(obj);
}

/* State 0 of the wander mode: the walk speed and the home box size (f35C = f0E * 16, f35E = f0F * 16), then state 1 (Stg_wander_pick).
 * f44 = Stg_near_move_speed(rec, 1); f46 = 0; f48 = 0; f35C = f0E * 0x10; f35E = f0F * 0x10; state += 1. */
void Stg_wander_init(StgRec *obj) {
    obj->vel_x = Stg_near_move_speed(obj, 1);
    obj->vel_y = 0;
    obj->vel_z = 0;
    obj->f35C = obj->f0E * 0x10;
    obj->f35E = obj->f0F * 0x10;
    obj->state++;
}

/* The tail at 0x348 of the record as Stg_wander_pick sees it (PS1-layout: offsets from 0x348 in the comments): the home position at +0xC (StgRec f354) and the
 * box width / depth at +0x14 / +0x16 (f35C / f35E; inside means |pos - home| < size / 2), the countdown at +8 (f350) and the flag at +0x1E (f366). */
typedef struct {
    u8 pad0[0x8];
    s16 countdown;         /* 0x08 (StgRec f350) */
    u8 padA[0x2];
    StgPos pos;     /* 0x0C (StgRec f354) */
    u16 box_extent_x;        /* 0x14 (StgRec f35C) */
    u16 box_extent_z;        /* 0x16 (StgRec f35E) */
    u8 pad18[0x6];
    u16 state_after_turn;        /* 0x1E (StgRec f366) */
} StgSubBox;
PS1_LAYOUT(StgSubBox, 0x20);
extern u8 St05_wander_action_choices[], St05_wander_kind_2A_action_choices[], St05_wander_fast_walk_choices[], St05_wander_kind_2A_fast_walk_choices[], St05_wander_delays[]; /* 16-byte random rows */
/* State 1 of the wander mode (Stg_wander_run): draws an action from a random row (one row for kind 0x2A, one for the others): 0 walk
 * (state 2; animation 2 and Stg_near_move_speed sel 2 when f0D has mask 0x08 or a second random row says so), 1 stand (state 3), 2 walk in a circle
 * (state 4; only while the actor is inside its home box, f354 +- half of f35C / f35E, else no action this time), 3 turn to a random
 * heading (state 5, then back to 1). Then draws the countdown f350 from a third row. */
void Stg_wander_pick(StgRec *enemy) {
    StgSubBox *box = (StgSubBox *)((u8 *)enemy + 0x348); /* PS1-layout */
    u8 *row; /* the action table for this kind of enemy */
    u8 *away; /* the table that decides whether a walk goes away from the player */
    u8 *pause_row; /* the table the next pause (box f8) is drawn from */
    s32 box_w;
    s32 box_d;
    u16 dx; /* u16: the box test is unsigned on the halfword (andi at the compare); widening dx changes 32 lines (552 -> 548 B), dz 22 */
    u16 dz;
    u8 action; /* u8: the row byte is kept narrow (andi 0xFF at the 0xFF test); widening it changes 33 lines (552 -> 548 B) */

    if (enemy->f02 == 0x2A) {
        row = St05_wander_kind_2A_action_choices;
        away = St05_wander_kind_2A_fast_walk_choices;
        pause_row = St05_wander_delays; /* set in each arm: cc1 cross-jumps the two loads to the join, before rand() (one assignment after the if is scheduled after the call) */
    } else {
        row = St05_wander_action_choices;
        away = St05_wander_fast_walk_choices;
        pause_row = St05_wander_delays;
    }
    action = row[rand() & 0xF];
    switch (action) {
    case 0:
        if ((enemy->f0D & 8) || away[rand() & 0xF] != 0) {
            enemy->anim_id = 2;
            enemy->vel_x = Stg_near_move_speed(enemy, 2);
        } else {
            enemy->anim_id = Stg_near_walk_anim(enemy->f02);
            enemy->vel_x = Stg_near_move_speed(enemy, 1);
        }
        break;
    case 1:
        enemy->anim_id = Stg_near_stand_anim(enemy->f02);
        break;
    case 2:
        box_w = box->box_extent_x;
        box_d = box->box_extent_z;
        dx = enemy->pos.x - box->pos.x + ((s16)box_w >> 1);
        dz = enemy->pos.z - box->pos.z + ((s16)box_d >> 1);
        if (dx < (s16)box_w && dz < (s16)box_d) {
            enemy->vel_x = Stg_near_move_speed(enemy, 1);
            enemy->anim_id = 2;
        } else {
            action = 0xFF;
        }
        break;
    default:
        enemy->f64 = rand() & 0xFFF;
        enemy->anim_id = Stg_near_walk_anim(enemy->f02);
        box->state_after_turn = 1;
        break;
    }
    box->countdown = pause_row[rand() & 0xF];
    if (action != 0xFF) {
        s32 next = enemy->state + 1;

        enemy->state = action + next;
    }
}

/* State 2 of the wander mode: walks along the heading, kept inside the home box (at an edge it mirrors the heading and turns, state 5) until the countdown f350 ends; a player in front ends it (state 1, or for kind 0x2A the turn away, state 6).
 * When Stg_player_in_front_box(rec, 0x40, 0x64) & 0xFF is nonzero: f02 == 0x2A sets f360 = state, f362 = (u8)fAC,
 * state = 6; any other f02 sets state = 1; either way returns. Otherwise Actor_move_by_heading(rec, f44, 0, 0), then per
 * axis with the centre (f354.x, and the halfword at 0x358) and the half range (f35C for x, f35E for z): when pos
 * is above centre + half, pos is set to that value, or when below centre - half to that one; either way state = 5,
 * and x also sets f366 = 2, f64 = 0x1000 - f56, f350 += 0xA, while z sets f64 = (0x800 - f56) & 0xFFF, f366 = 2,
 * f350 += 0xA. Then f1C, f20, f24 = pos.x, pos.y, pos.z << 16, and f350 -= 1: at 0, state = 1. */
void Stg_wander_walk(StgRec *obj) {
    StgSubTail *t = (StgSubTail *)((u8 *)obj + 0x348); /* PS1-layout */
    /* matching form: separate locals per axis, and the clamp arm written twice (cc1 would otherwise share it and change the registers) */
    /* NEEDED (formlint): local `lo`: s16 -> s32: 19 differing lines, size 416 -> 412 B. */
    s16 lo;
    /* NEEDED (formlint): local `half`: s16 -> s32: 18 differing lines, size 416 -> 412 B. */
    s16 half;
    s32 cur;
    /* NEEDED (formlint): local `lo2`: s16 -> s32: 18 differing lines, size 416 -> 412 B. */
    s16 lo2;
    /* NEEDED (formlint): local `half2`: s16 -> s32: 17 differing lines, size 416 -> 412 B. */
    s16 half2;
    s32 cur2;

    if (Stg_player_in_front_box(obj, 0x40, 0x64)) {
        if (obj->f02 == 0x2A) {
            u32 old = obj->state;

            obj->state = 6;
            obj->f360 = old;
            /* NEEDED (formlint): cast `(u8)` removed: 10 differing lines, size 416 -> 424 B. */
            obj->f362 = (u8)obj->anim_id;
            return;
        }
        obj->state = 1;
        return;
    }
    Actor_move_by_heading((u8 *)obj, obj->vel_x, 0, 0);
    lo = obj->f354.x;
    half = obj->f35C;
    cur = obj->pos.x;
    if ((lo + half) < cur) {
        obj->pos.x = lo + half;
        obj->state = 5;
        obj->f366 = 2;
        /* NEEDED (formlint): reread `obj->f56` x4 cached in a new local of the field's own type: 11 differing
         * lines, size 416 -> 412 B. */
        obj->f64 = 0x1000 - obj->f56;
        obj->f350 = obj->f350 + 0xA;
    } else if (cur < (lo - half)) {
        obj->pos.x = lo - half;
        obj->state = 5;
        obj->f366 = 2;
        obj->f64 = 0x1000 - obj->f56;
        obj->f350 = obj->f350 + 0xA;
    }
    lo2 = t->centre_z;
    half2 = t->f16;
    cur2 = obj->pos.z;
    if ((lo2 + half2) < cur2) {
        obj->pos.z = lo2 + half2;
        obj->state = 5;
        obj->f64 = (0x800 - obj->f56) & 0xFFF;
        t->f1E = 2;
        t->countdown = t->countdown + 0xA;
    } else if (cur2 < (lo2 - half2)) {
        obj->pos.z = lo2 - half2;
        obj->state = 5;
        obj->f64 = (0x800 - obj->f56) & 0xFFF;
        t->f1E = 2;
        t->countdown = t->countdown + 0xA;
    }
    obj->f1C = (s32)((u32)(s32)obj->pos.x << 16);
    obj->f20 = (u32)(s32)obj->pos.y << 16;
    obj->f24 = (u32)(s32)obj->pos.z << 16;
    if (--t->countdown == 0) {
        obj->state = 1;
    }
}

/* State 3 of the wander mode (the table of Stg_wander_run); the same code as Stg_near_mode1_wait.
 * Countdown step: decrements the halfword at offset 0x350 of a stage record and, when it reaches zero, sets the record's state byte (offset 0x0A) to 1. */
void Stg_wander_wait(StgRec *hdr) {
    /* PS1-layout: halfword countdown at +0x350, loaded with lhu (StgRec.f350 is s16, so it stays raw) */
    if (--*(s16 *)((u8 *)hdr + 0x350) == 0) {
        hdr->state = 1;
    }
}

/* State 4 of the wander mode: walks in a circle (heading + 0x80 a frame) until the countdown f350 ends; a player in front starts the turn away (state 6).
 * When Stg_player_in_front_box(rec, 0x40, 0x64) is nonzero: f360 = state, f362 = (u8)fAC, state = 6, fAC =
 * Stg_near_stand_anim(f02). Otherwise f350 -= 1 (state = 1 at 0), Actor_move_by_heading(rec, f44, 0, 0) and f56 = (f56 + 0x80) &
 * 0xFFF. */
void Stg_wander_circle(StgRec *obj) {
    if (Stg_player_in_front_box(obj, 0x40, 0x64)) {
        obj->f360 = obj->state;
        /* NEEDED (formlint): cast `(u8)` removed: 9 differing lines, size 168 -> 176 B. */
        obj->f362 = (u8)obj->anim_id;
        obj->state = 6;
        obj->anim_id = Stg_near_stand_anim(obj->f02);
    } else {
        if (--obj->f350 == 0) {
            obj->state = 1;
        }
        Actor_move_by_heading((u8 *)obj, obj->vel_x, 0, 0);
        obj->f56 = (obj->f56 + 0x80) & 0xFFF;
    }
}

s32 Bearing_step_toward_angle(s32, s32, s32);

/* State 5 of the wander mode: turns the heading toward f64 by the step Bearing_step_toward_angle(f64, f56, 0x40) returns; once there, the state f366 (1, or 2 back to the walk).
 * delta = Bearing_step_toward_angle(f64, f56, 0x40); when delta == 0: state = f366. Then always f56 = (f56 + delta) & 0xFFF. */
void Stg_wander_turn(StgRec *obj) {
    /* NEEDED (formlint): local `delta`: s16 -> s32: 2 differing lines, size 100 -> 96 B. */
    s16 delta;

    delta = Bearing_step_toward_angle(obj->f64, obj->f56, 0x40);
    if (delta == 0) {
        obj->state = obj->f366;
    }
    obj->f56 = (obj->f56 + delta) & 0xFFF;
}

/* State 6 of the wander mode (the player stood in front): f64 = the heading + 0x800, the walk animation, then the turn (state 5) and back to state 1.
 * f64 = (f56 + 0x800) & 0xFFF; fAC = Stg_near_walk_anim(f02); f366 = 1; state = 5. */
void Stg_wander_turn_away(StgRec *obj) {
    obj->f64 = (obj->f56 + 0x800) & 0xFFF;
    obj->anim_id = Stg_near_walk_anim(obj->f02);
    obj->f366 = 1;
    obj->state = 5;
}

extern u32 St05_near_mode4_step_handlers[];

/* Mode 4 of a near actor (the mode table of Stg_near_actor_step; the name keeps the number while the mode's meaning is open): its state table starts with a turn to face the player.
 * Runs the state handler of a stage record: calls the function that the table St05_near_mode4_step_handlers holds at the record's sub-state counter sub.cnt (offset 0x34B, in the sub-record at 0x348), with the record as its argument. */
void Stg_near_mode4_run(StgRec *obj) {
    PS1_FN(StgFn, St05_near_mode4_step_handlers[obj->sub.cnt])(obj);
}

void Player_post_request(s32, s32, s32, s32);
/*
 * State 0 of near-actor mode 4 (the table of Stg_near_mode4_run): saves heading and animation, starts the turn to face the player.
 * Sub-state 0 of a stage object's "turn to face the player" routine: a handler picked by the object's sub-state counter
 * obj->sub.cnt (entry 0 of the state tables of near-actor modes 4 and 5: the mode 4 and mode 5 copies are identical code).
 *   - steps sub.cnt on, keeps the current heading f56 in sub.f4 and the animation byte fAC in sub.f2 (the last state puts
 *     the animation back);
 *   - sets fAC to the animation the stage helper picks for the object's kind (f02);
 *   - sets the turn limit sub.f6 to an eighth of the absolute angle from the heading to the player's position
 *     (Bearing_step_yaw with the limit 0x800, so the angle comes back unlimited);
 *   - calls Player_post_request with the object's position, 0, 0 and its byte f0C (what that starts is not read).
 * Reads Player_work_pos (the player's position). Returns nothing.
 */
void Stg_near_mode4_face_begin(StgRec *obj) {
    StgSub *sub;

    obj->sub.cnt++;
    obj->sub.f4 = obj->f56;
    obj->sub.f2 = obj->anim_id;
    obj->anim_id = Stg_near_stand_anim(obj->f02);
    sub = &obj->sub;
    /* (s16) casts kept: removing one gives 4, 8 or 6 differing lines (236 -> 228 B) (formlint) */
    sub->f6 = ((s16)Bearing_step_yaw((SVECTOR *)&obj->pos, (SVECTOR *)Player_work_pos, obj->f56, 0x800) < 0) ? ((u32)-(s16)Bearing_step_yaw((SVECTOR *)&obj->pos, (SVECTOR *)Player_work_pos, obj->f56, 0x800) >> 3)
                                                              : ((s16)Bearing_step_yaw((SVECTOR *)&obj->pos, (SVECTOR *)Player_work_pos, obj->f56, 0x800) >> 3);
    Player_post_request((s32)PS1_A(&obj->pos), 0, 0, (u8)obj->f0C);
}

extern u32 D_80098A58;
extern s8 D_800987B0[];
/*
 * State 1 of near-actor mode 4 (also state 1 of mode 6): faces the player until the window flag, then the animation wait.
 * Sub-state 1 of a stage object's "turn to face the player" routine (the mode 4 copy, also state 1 of mode 6; the mode 5 copy is identical code). Every frame, unless bit 6 of f0D is set, it turns the heading f56 toward the player's position
 * by at most the turn limit sub.f6 (Bearing_step_yaw, result added modulo 0x1000). When bit 21 of the message window flags D_80098A58
 * is set it switches fAC to the stage helper's second animation pick for the object's kind (f02) and steps sub.cnt on.
 * Independently, when the byte D_800987B0[0] is 0 it aborts: sub.cnt = 3, clears bit 2 of sub.flags and sets fAC back to the
 * first animation pick. Reads Player_work (the player record). Returns nothing.
 */
void Stg_near_mode4_face_track(StgRec *obj) {
    StgSub *sub = &obj->sub;
    PL_WORK *pl = (PL_WORK *)Player_work;

    if (!((u8)obj->f0D & 0x40)) {
        obj->f56 = (obj->f56 + Bearing_step_yaw((SVECTOR *)&obj->pos, (SVECTOR *)&pl->pos, obj->f56, sub->f6)) & 0xFFF;
        if (D_80098A58 & 0x200000) {
            obj->anim_id = Stg_near_action_anim(obj->f02);
            sub->cnt++;
        }
    }
    if (D_800987B0[0] == 0) {
        sub->cnt = 3;
        sub->flags &= 0xFFFB;
        obj->anim_id = Stg_near_stand_anim(obj->f02);
    }
}

extern s8 D_800987B0[];
/* State 2 of near-actor mode 4 (also of mode 6): keeps facing the player; when the animation ends (fA7 < 0) back to state 1.
 * f56 = (f56 + (s16)Bearing_step_yaw(&pos, Player_work_pos, f56, sub.f6)) & 0xFFF. When fA7 < 0: fAC = Stg_near_stand_anim(f02)
 * and sub.cnt -= 1. When D_800987B0[0] == 0: sub.cnt = 3, clears mask 0x0004 of sub.flags, fAC =
 * Stg_near_stand_anim(f02). */
void Stg_near_mode4_face_anim_wait(StgRec *obj) {
    obj->f56 = (obj->f56 + Bearing_step_yaw((SVECTOR *)&obj->pos, (SVECTOR *)Player_work_pos, obj->f56, obj->sub.f6)) & 0xFFF;
    if (obj->fA7 < 0) {
        obj->anim_id = Stg_near_stand_anim(obj->f02);
        obj->sub.cnt--;
    }
    if (D_800987B0[0] == 0) {
        obj->sub.cnt = 3;
        obj->sub.flags &= 0xFFFB;
        obj->anim_id = Stg_near_stand_anim(obj->f02);
    }
}

/* The early-end test of the face-the-player routine's last state (Stg_near_mode4_face_end and its mode 5 twin).
 * Returns a u8 by sub.f2 and state. sub.f2 == 1: 1 when state is 4, 5 or 8, else 0. sub.f2 == 3: 1 when state is 4
 * or 5, else 0. Any other sub.f2: 0. */
u8 Stg_near_face_skip_turn_back(StgRec *obj) {
    s32 s;

    switch (obj->sub.f2) {
    case 1:
        /* NEEDED (formlint): reread `obj->state` x2 cached in a new local of the field's own type: 8 differing
         * lines, size 132 -> 124 B. */
        s = obj->state;
        if (s >= 4) {
            if (s < 6) {
                return 1;
            }
            if (s == 8) {
                return 1;
            }
        }
        return 0;
    case 3:
        s = obj->state;
        if (s < 6) {
            if (s < 4) {
                return 0;
            }
            return 1;
        }
        return 0;
    default:
        return 0;
    }
    s = 0; /* dead code: the original has 8 more bytes after the switch */
    do {
    } while (s);
}

u8 Stg_near_face_skip_turn_back(StgRec *arg0);
/*
 * State 3 of near-actor mode 4 (also of mode 6): turns back to the saved heading and hands the actor back to its mode f0D & 7.
 * Last sub-state (sub.cnt 3) of a stage object's "turn to face the player" routine (the mode 4 copy, also state 3 of mode 6; the mode 5 copy is identical code): turns the heading f56 back toward the heading saved in sub.f4 by at most sub.f6 per call (Bearing_step_toward_angle gives
 * the limited signed turn). When that turn is 0, or bit 7 of f0D is set, or the stage's own predicate on the object (it
 * looks at sub.f2 and the state byte) says so, the routine ends: fAC gets the animation byte saved in sub.f2, bit 1 of
 * sub.flags is set and f09 = f0D & 7. Otherwise f56 is turned by the delta (modulo 0x1000). Returns nothing.
 */
void Stg_near_mode4_face_end(StgRec *obj) {
    StgSub *sub = &obj->sub;
    /* s16 kept: widening `delta` to s32 gives 3 differing lines (196 -> 192 B) (formlint) */
    s16 delta = Bearing_step_toward_angle(sub->f4, obj->f56, sub->f6);

    if (delta == 0 || ((u8)obj->f0D & 0x80) || Stg_near_face_skip_turn_back(obj)) {
        obj->anim_id = sub->f2;
        sub->flags |= 2;
        obj->f09 = (u8)obj->f0D & 7;
    } else {
        obj->f56 = (obj->f56 + delta) & 0xFFF;
    }
}

extern u32 St05_near_mode5_step_handlers[];

/* Mode 5 of a near actor (the mode table of Stg_near_actor_step; the name keeps the number while the mode's meaning is open): its state table starts with a turn to face the player.
 * Runs the state handler of a stage record: calls the function that the table St05_near_mode5_step_handlers holds at the record's sub-state counter sub.cnt (offset 0x34B, in the sub-record at 0x348), with the record as its argument. */
void Stg_near_mode5_run(StgRec *obj) {
    PS1_FN(StgFn, St05_near_mode5_step_handlers[obj->sub.cnt])(obj);
}

/*
 * State 0 of near-actor mode 5 (the table of Stg_near_mode5_run): the same code as Stg_near_mode4_face_begin.
 * Sub-state 0 of a stage object's "turn to face the player" routine: a handler picked by the object's sub-state counter
 * obj->sub.cnt (entry 0 of the state tables of near-actor modes 4 and 5: the mode 4 and mode 5 copies are identical code).
 *   - steps sub.cnt on, keeps the current heading f56 in sub.f4 and the animation byte fAC in sub.f2 (the last state puts
 *     the animation back);
 *   - sets fAC to the animation the stage helper picks for the object's kind (f02);
 *   - sets the turn limit sub.f6 to an eighth of the absolute angle from the heading to the player's position
 *     (Bearing_step_yaw with the limit 0x800, so the angle comes back unlimited);
 *   - calls Player_post_request with the object's position, 0, 0 and its byte f0C (what that starts is not read).
 * Reads Player_work_pos (the player's position). Returns nothing.
 */
void Stg_near_mode5_face_begin(StgRec *obj) {
    StgSub *sub;

    obj->sub.cnt++;
    obj->sub.f4 = obj->f56;
    obj->sub.f2 = obj->anim_id;
    obj->anim_id = Stg_near_stand_anim(obj->f02);
    sub = &obj->sub;
    /* (s16) casts kept: removing one gives 4, 8 or 6 differing lines (236 -> 228 B) (formlint) */
    sub->f6 = ((s16)Bearing_step_yaw((SVECTOR *)&obj->pos, (SVECTOR *)Player_work_pos, obj->f56, 0x800) < 0) ? ((u32)-(s16)Bearing_step_yaw((SVECTOR *)&obj->pos, (SVECTOR *)Player_work_pos, obj->f56, 0x800) >> 3)
                                                              : ((s16)Bearing_step_yaw((SVECTOR *)&obj->pos, (SVECTOR *)Player_work_pos, obj->f56, 0x800) >> 3);
    Player_post_request((s32)PS1_A(&obj->pos), 0, 0, (u8)obj->f0C);
}

/*
 * State 1 of near-actor mode 5: the same code as Stg_near_mode4_face_track; here sub.cnt + 1 is the turn back.
 * Sub-state 1 of a stage object's "turn to face the player" routine (the mode 5 copy; the mode 4 copy is identical code). Every frame, unless bit 6 of f0D is set, it turns the heading f56 toward the player's position
 * by at most the turn limit sub.f6 (Bearing_step_yaw, result added modulo 0x1000). When bit 21 of the message window flags D_80098A58
 * is set it switches fAC to the stage helper's second animation pick for the object's kind (f02) and steps sub.cnt on.
 * Independently, when the byte D_800987B0[0] is 0 it aborts: sub.cnt = 3, clears bit 2 of sub.flags and sets fAC back to the
 * first animation pick. Reads Player_work (the player record). Returns nothing.
 */
void Stg_near_mode5_face_track(StgRec *obj) {
    StgSub *sub = &obj->sub;
    PL_WORK *pl = (PL_WORK *)Player_work;

    if (!((u8)obj->f0D & 0x40)) {
        obj->f56 = (obj->f56 + Bearing_step_yaw((SVECTOR *)&obj->pos, (SVECTOR *)&pl->pos, obj->f56, sub->f6)) & 0xFFF;
        if (D_80098A58 & 0x200000) {
            obj->anim_id = Stg_near_action_anim(obj->f02);
            sub->cnt++;
        }
    }
    if (D_800987B0[0] == 0) {
        sub->cnt = 3;
        sub->flags &= 0xFFFB;
        obj->anim_id = Stg_near_stand_anim(obj->f02);
    }
}

/*
 * State 2 of near-actor mode 5: the same code as Stg_near_mode4_face_end.
 * Last sub-state (sub.cnt 2 in mode 5) of a stage object's "turn to face the player" routine (the mode 5 copy; the mode 4 copy is identical code): turns the heading f56 back toward the heading saved in sub.f4 by at most sub.f6 per call (Bearing_step_toward_angle gives
 * the limited signed turn). When that turn is 0, or bit 7 of f0D is set, or the stage's own predicate on the object (it
 * looks at sub.f2 and the state byte) says so, the routine ends: fAC gets the animation byte saved in sub.f2, bit 1 of
 * sub.flags is set and f09 = f0D & 7. Otherwise f56 is turned by the delta (modulo 0x1000). Returns nothing.
 */
void Stg_near_mode5_face_end(StgRec *obj) {
    StgSub *sub = &obj->sub;
    /* s16 kept: widening `delta` to s32 gives 3 differing lines (196 -> 192 B) (formlint) */
    s16 delta = Bearing_step_toward_angle(sub->f4, obj->f56, sub->f6);

    if (delta == 0 || ((u8)obj->f0D & 0x80) || Stg_near_face_skip_turn_back(obj)) {
        obj->anim_id = sub->f2;
        sub->flags |= 2;
        obj->f09 = (u8)obj->f0D & 7;
    } else {
        obj->f56 = (obj->f56 + delta) & 0xFFF;
    }
}

extern u32 St05_near_mode6_step_handlers[];

/* Mode 6 of a near actor (the mode table of Stg_near_actor_step; the name keeps the number while the mode's meaning is open): the mode Stg_near_selected_mode_set picks for kind 0x34 when the player selects the actor.
 * Runs the state handler of a stage record: calls the function that the table St05_near_mode6_step_handlers holds at the record's sub-state counter sub.cnt (offset 0x34B, in the sub-record at 0x348), with the record as its argument. */
void Stg_near_mode6_run(StgRec *obj) {
    PS1_FN(StgFn, St05_near_mode6_step_handlers[obj->sub.cnt])(obj);
}

/* State 0 of near-actor mode 6 (kind 0x34 when selected): a player in front gets the face-the-player states 1..3 (message f0C), else states 4..5 (f0C + 1).
 * sub.f4 = f56; sub.f2 = fAC; with r = Stg_player_in_front_box(rec, 0xFA, 0xC8) (as a u8): when nonzero: fAC =
 * Stg_near_stand_anim(f02), sub.f6 = |turn| >> 3 where turn = (s16)Bearing_step_yaw(&pos, player pos, f56, 0x800), sub.cnt
 * += 1, k = (u8)f0C; when zero: g = (s16)Bearing_step_yaw(&pos, player pos, f56, 0x20) > 0, sub.f6 = g, fAC = g ? 3 :
 * 4, sub.cnt = 4, k = (u8)f0C + 1. Then Player_post_request(&pos, 0, 0, (u8)k) in both cases. */
void Stg_near_mode6_begin(StgRec *obj) {
    StgSub *sub;
    u32 r;
    PL_WORK *pl = (PL_WORK *)Player_work;
    s32 k;

    obj->sub.f4 = obj->f56;
    obj->sub.f2 = obj->anim_id;
    r = Stg_player_in_front_box(obj, 0xFA, 0xC8);
    sub = &obj->sub;
    if (r) {
        obj->anim_id = Stg_near_stand_anim(obj->f02);
        /* NEEDED (formlint): cast `(s16)` removed: 6 differing lines, size 340 -> 336 B. */
        /* NEEDED (formlint): cast `(s16)` removed: 7 differing lines, size 340 -> 332 B. */
        sub->f6 = ((s16)Bearing_step_yaw((SVECTOR *)&obj->pos, (SVECTOR *)&pl->pos, obj->f56, 0x800) < 0) ? ((u32)-(s16)Bearing_step_yaw((SVECTOR *)&obj->pos, (SVECTOR *)&pl->pos, obj->f56, 0x800) >> 3)
                                                                      /* NEEDED (formlint): cast `(s16)` removed: 9 differing lines,
                                                                       * size 340 -> 332 B. */
                                                                      : ((s16)Bearing_step_yaw((SVECTOR *)&obj->pos, (SVECTOR *)&pl->pos, obj->f56, 0x800) >> 3);
        sub->cnt++;
        /* NEEDED (formlint): cast `(u8)` removed: 1 differing line. */
        k = (u8)obj->f0C;
    } else {
        /* NEEDED (formlint): cast `(s16)` removed: 5 differing lines, size 340 -> 336 B. */
        s32 g = (s16)Bearing_step_yaw((SVECTOR *)&obj->pos, (SVECTOR *)&pl->pos, obj->f56, 0x20) > 0;

        sub->f6 = g;
        obj->anim_id = g ? 3 : 4;
        sub->cnt = 4;
        /* NEEDED (formlint): cast `(u8)` removed (expression): 1 differing line. */
        k = (u8)obj->f0C + 1;
    }
    /* NEEDED (formlint): cast `(u8)` removed (expression): 6 differing lines, size 340 -> 336 B. */
    Player_post_request((s32)PS1_A(&obj->pos), 0, 0, (u8)k);
}

extern s8 D_800987B0[];

/* State 4 of near-actor mode 6 (the player was not in front): waits for the posted request (D_800987B0) to end, then animation 5 or 6 by the side.
 * When D_800987B0[0] == 0: clears mask 0x0004 of sub.flags, fAC = 5 if sub.f6 != 0 else 6, sub.cnt += 1. */
void Stg_near_mode6_behind_wait(StgRec *obj) {
    StgSub *s = &obj->sub;

    if (D_800987B0[0] == 0) {
        s->flags &= 0xFFFB;
        if (s->f6 != 0) {
            obj->anim_id = 5;
        } else {
            obj->anim_id = 6;
        }
        s->cnt++;
    }
}


/* State 5 of near-actor mode 6: when the animation ends, restores the saved animation and hands the actor back to its mode f0D & 7.
 * When fA7 < 0: fAC = Stg_near_stand_anim(f02), then overwritten by fAC = sub.f2; sets mask 0x0002 of sub.flags; f09 =
 * f0D & 7. */
void Stg_near_mode6_behind_end(StgRec *obj) {
    if (obj->fA7 < 0) {
        obj->anim_id = Stg_near_stand_anim(obj->f02);
        obj->anim_id = obj->sub.f2;
        obj->sub.flags |= 2;
        obj->f09 = obj->f0D & 7;
    }
}

extern u32 St05_near_mode7_step_handlers[];

/* Mode 7 of a near actor (the mode table of Stg_near_actor_step; the name keeps the number while the mode's meaning is open): the mode Stg_near_selected_mode_set picks for kind 0x11 when the player selects the actor.
 * Runs the state handler of a stage record: calls the function that the table St05_near_mode7_step_handlers holds at the record's sub-state counter sub.cnt (offset 0x34B, in the sub-record at 0x348), with the record as its argument. */
void Stg_near_mode7_run(StgRec *obj) {
    PS1_FN(StgFn, St05_near_mode7_step_handlers[obj->sub.cnt])(obj);
}

extern u8 D_800B51B9;
extern u8 D_800B51BA;
void Camera_move_start_scene_hold(s32 *, s32, s32, s32);
extern s32 D_800A396C;
/* State 0 of near-actor mode 7 (kind 0x11 when selected): player byte +9 = 0x10 and flag 2 off, the scene camera on the actor, the turn to face the player.
 * sub.f4 = f56; sub.f2 = fAC; D_800B51B9 = 0x10; D_800B51BA = 0; clears mask 0x02 of the player's f00. Builds v =
 * (pos.x, pos.y - 0x30, pos.z, 0 on the host) and calls Camera_move_start_scene_hold(v, 0x100, Bearing_between_svec(&pos
 * copy, player pos), D_800A396C + 0x6C). Then fAC = Stg_near_stand_anim(f02), sub.f6 = |turn| >> 3 where turn =
 * (s16)Bearing_step_yaw(&pos, player pos, f56, 0x800), and sub.cnt += 1. */
void Stg_near_mode7_camera_begin(StgRec *obj) {
    s32 v[4]; /* Camera_move_start_scene_hold passes it on to a copy of four words */
    SVECTOR from;
    PL_WORK *pl = (PL_WORK *)Player_work;
    StgSub *sub;

    obj->sub.f4 = obj->f56;
    obj->sub.f2 = obj->anim_id;
    D_800B51B9 = 0x10;
    D_800B51BA = 0;
    pl->f00 &= 0xFD;
    from = *(SVECTOR *)&obj->pos;
    v[0] = obj->pos.x;
    v[1] = obj->pos.y - 0x30;
    v[2] = obj->pos.z;
    PS1_RESIDUE(v[3]); /* the fourth word is stack residue on the PS1; the copy reads it, so it is zero on the host */
    Camera_move_start_scene_hold(v, 0x100, Bearing_between_svec(&from, (SVECTOR *)&pl->pos), D_800A396C + 0x6C);
    obj->anim_id = Stg_near_stand_anim(obj->f02);
    sub = &obj->sub;
    /* Matching form: repeat the bearing call in each arm, as in the original; do not cache the sign-test result. */
    /* NEEDED (formlint): cast `(s16)` removed: 8 differing lines, size 352 -> 344 B. */
    sub->f6 = ((s16)Bearing_step_yaw((SVECTOR *)&obj->pos, (SVECTOR *)&pl->pos, obj->f56, 0x800) < 0)
                  /* NEEDED (formlint): cast `(s16)` removed: 4 differing lines, size 352 -> 344 B. */
                  ? ((u32)-(s16)Bearing_step_yaw((SVECTOR *)&obj->pos, (SVECTOR *)&pl->pos, obj->f56, 0x800) >> 3)
                  /* NEEDED (formlint): cast `(s16)` removed: 6 differing lines, size 352 -> 344 B. */
                  : ((s16)Bearing_step_yaw((SVECTOR *)&obj->pos, (SVECTOR *)&pl->pos, obj->f56, 0x800) >> 3); /* matching: the (s16) cast of the turn (without it 6 differing lines, 352 -> 344 B) */
    sub->cnt++;
}

u32 Camera_is_blending(void);
void Player_post_request(s32, s32, s32, s32);
/* State 1 of near-actor mode 7: once Camera_is_blending is 0, posts request 0xD (f0C) and goes on; faces the player meanwhile.
 * When Camera_is_blending() == 0: Player_post_request(&pos, 0xD, 0, (u8)f0C) and sub.cnt += 1. Then always f56 = (f56 +
 * (s16)Bearing_step_yaw(&pos, player pos (Player_work +0x14), f56, sub.f6)) & 0xFFF. */
void Stg_near_mode7_request_post(StgRec *rec) {
    PL_WORK *pl = (PL_WORK *)Player_work;

    if (Camera_is_blending() == 0) {
        Player_post_request((s32)PS1_A(&rec->pos), 0xD, 0, (u8)rec->f0C);
        rec->sub.cnt++;
    }
    rec->f56 = (rec->f56 + Bearing_step_yaw((SVECTOR *)&rec->pos, (SVECTOR *)&pl->pos, rec->f56, rec->sub.f6)) & 0xFFF;
}

s32 Camera_move_end_scene_restore(void);
/* State 2 of near-actor mode 7: faces the player; request done: camera back and state 4; main state 6 entered: state 3.
 * f56 = (f56 + Bearing_step_yaw(&pos, Player_work_pos, f56, sub.f6)) & 0xFFF. Then when D_800987B0[0] == 0: clears mask
 * 0x0004 of sub.flags, sub.cnt += 2, fAC = Stg_near_stand_anim(f02), Camera_move_end_scene_restore(); otherwise, when
 * Game_work == 6: sub.cnt += 1. */
void Stg_near_mode7_face_track(StgRec *obj) {
    obj->f56 = (obj->f56 + Bearing_step_yaw((SVECTOR *)&obj->pos, (SVECTOR *)Player_work_pos, obj->f56, obj->sub.f6)) & 0xFFF;
    if (D_800987B0[0] == 0) {
        obj->sub.flags &= 0xFFFB;
        obj->sub.cnt += 2;
        obj->anim_id = Stg_near_stand_anim(obj->f02);
        Camera_move_end_scene_restore();
    } else if (Game_work[0] == 6) {
        obj->sub.cnt++;
    }
}

/* State 3 of near-actor mode 7: waits for main state 3 (Game_play_state) to come back, stops the texts and goes back to state 2.
 * When Game_work == 3: Moji_work_stop_all(), Moji_start_stage_message(0, 0xDC), sub.cnt -= 1. */
void Stg_near_mode7_play_wait(StgRec *obj) {
    if (Game_work[0] == 3) {
        Moji_work_stop_all();
        Moji_start_stage_message(0, 0xDC);
        obj->sub.cnt--;
    }
}

/* State 4 of near-actor mode 7: turns back to the saved heading; then clears player byte +9, sets its flag 2 and hands the actor back to its mode f0D & 7.
 * delta = Bearing_step_toward_angle(sub.f4, f56, sub.f6). When (s16)delta == 0 or mask 0x80 of f0D is set, and Camera_is_blending()
 * == 0: D_800B51B9 = 0, D_800B51BA = 0, sets mask 0x02 of the player's f00, fAC = sub.f2, sets mask 0x0002 of
 * sub.flags, f09 = f0D & 7. Then always f56 = (f56 + (s16)delta) & 0xFFF. */
void Stg_near_mode7_face_end(StgRec *obj) {
    StgSub *sub = &obj->sub;
    PL_WORK *pl = (PL_WORK *)Player_work;
    s32 delta = Bearing_step_toward_angle(sub->f4, obj->f56, sub->f6);

    /* NEEDED (formlint): cast `(s16)` removed (expression): 3 differing lines, size 212 -> 208 B. */
    /* NEEDED (formlint): cast `(u8)` removed (expression): 1 differing line. */
    if ((s16)delta == 0 || ((u8)obj->f0D & 0x80)) {
        if (Camera_is_blending() == 0) {
            D_800B51B9 = 0;
            D_800B51BA = 0;
            pl->f00 |= 2;
            obj->anim_id = sub->f2;
            sub->flags |= 2;
            obj->f09 = (u8)obj->f0D & 7;
        }
    }
    obj->f56 = (obj->f56 + (s16)delta) & 0xFFF;
}

extern u32 St05_near_mode8_step_handlers[];

/* Mode 8 of a near actor (the mode table of Stg_near_actor_step; the name keeps the number while the mode's meaning is open): the mode Stg_near_selected_mode_set picks for kind 0x49 when the player selects the actor.
 * Runs the state handler of a stage record: calls the function that the table St05_near_mode8_step_handlers holds at the record's sub-state counter sub.cnt (offset 0x34B, in the sub-record at 0x348), with the record as its argument. */
void Stg_near_mode8_run(StgRec *obj) {
    PS1_FN(StgFn, St05_near_mode8_step_handlers[obj->sub.cnt])(obj);
}

/* State 0 of near-actor mode 8 (kind 0x49 when selected): animation 8, saves heading and animation, starts the turn to face the player (request f0C).
 * fAC = 8 (the old fAC is saved to sub.f2); sub.cnt += 1; sub.f4 = f56; sub.f6 = |turn| >> 3 where turn =
 * (s16)Bearing_step_yaw(&pos, Player_work_pos, f56, 0x800); Player_post_request(&pos, 0, 0, (u8)f0C). */
void Stg_near_mode8_face_begin(StgRec *obj) {
    StgSub *sub;
    /* NEEDED (formlint): local `old`: u8 -> u32: 1 differing line. */
    /* NEEDED (formlint): local `old`: u8 -> s32: 1 differing line. */
    u8 old = obj->anim_id;

    obj->anim_id = 8;
    obj->sub.cnt++;
    obj->sub.f4 = obj->f56;
    obj->sub.f2 = old;
    sub = &obj->sub;
    /* NEEDED (formlint): cast `(s16)` removed: 7 differing lines, size 232 -> 224 B. */
    /* NEEDED (formlint): cast `(s16)` removed: 3 differing lines, size 232 -> 224 B. */
    sub->f6 = ((s16)Bearing_step_yaw((SVECTOR *)&obj->pos, (SVECTOR *)Player_work_pos, obj->f56, 0x800) < 0) ? ((u32)-(s16)Bearing_step_yaw((SVECTOR *)&obj->pos, (SVECTOR *)Player_work_pos, obj->f56, 0x800) >> 3)
                                                              /* NEEDED (formlint): cast `(s16)` removed: 5 differing lines,
                                                               * size 232 -> 224 B. */
                                                              : ((s16)Bearing_step_yaw((SVECTOR *)&obj->pos, (SVECTOR *)Player_work_pos, obj->f56, 0x800) >> 3);
    /* NEEDED (formlint): cast `(u8)` removed (expression): 1 differing line. */
    Player_post_request((s32)PS1_A(&obj->pos), 0, 0, (u8)obj->f0C);
}

/* State 1 of near-actor mode 8: faces the player until the posted request (D_800987B0) ends, then animation 9.
 * f56 = (f56 + Bearing_step_yaw(&pos, Player_work_pos, f56, sub.f6)) & 0xFFF. When D_800987B0[0] == 0: fAC = 9, clears
 * mask 0x0004 of sub.flags, sub.cnt += 1. */
void Stg_near_mode8_face_track(StgRec *obj) {
    obj->f56 = (obj->f56 + Bearing_step_yaw((SVECTOR *)&obj->pos, (SVECTOR *)Player_work_pos, obj->f56, obj->sub.f6)) & 0xFFF;
    if (D_800987B0[0] == 0) {
        obj->anim_id = 9;
        obj->sub.flags &= 0xFFFB;
        obj->sub.cnt++;
    }
}

/* State 2 of near-actor mode 8: turns back to the saved heading; with the animation ended, restores it and hands the actor back to its mode f0D & 7.
 * delta = Bearing_step_toward_angle(sub.f4, f56, sub.f6). When fA7 < 0 and (s16)delta == 0: fAC = Stg_near_stand_anim(f02), then
 * overwritten by fAC = sub.f2; sets mask 0x0002 of sub.flags; f09 = f0D & 7. Then always f56 = (f56 + (s16)delta)
 * & 0xFFF. */
void Stg_near_mode8_face_end(StgRec *obj) {
    s32 delta = Bearing_step_toward_angle(obj->sub.f4, obj->f56, obj->sub.f6);

    /* NEEDED (formlint): cast `(s16)` removed (expression): 3 differing lines, size 160 -> 156 B. */
    if (obj->fA7 < 0 && (s16)delta == 0) {
        obj->anim_id = Stg_near_stand_anim(obj->f02);
        obj->anim_id = obj->sub.f2;
        obj->sub.flags |= 2;
        obj->f09 = obj->f0D & 7;
    }
    obj->f56 = (obj->f56 + (s16)delta) & 0xFFF;
}

extern u32 D_800B5334;

/* Called by Stg_near_actor_step when the sub-record's flag 2 is set: switches the actor the player has selected to its mode for the kind.
 * With obj = the record at address D_800B5334: when obj == rec: obj->f09 = 6 if f02 == 0x34, 7 if 0x11, 8 if 0x49,
 * else 4; then sub.cnt = 0 and sub.flags = (sub.flags | 0x0004) & 0xFFFD. */
void Stg_near_selected_mode_set(StgRec *record) {
    StgRec *obj;
    StgSub *sub; __typeof__(obj->f02) _fl1;

    obj = PS1_P(StgRec, D_800B5334);
    sub = &record->sub;
    if (obj == record) {
        _fl1 = obj->f02; if (_fl1 == 0x34) {
            obj->f09 = 6;
        } else if (_fl1 == 0x11) {
            obj->f09 = 7;
        } else if (_fl1 == 0x49) {
            obj->f09 = 8;
        } else {
            obj->f09 = 4;
        }
        sub->cnt = 0;
        sub->flags = (sub->flags | 4) & 0xFFFD;
    }
}

/* The action animation of a near actor of kind f02, which the idle and other mode handlers play after a wait (stored in fAC).
 * Switch on (kind & 0xFF): 0, 0x39, 0x50 return 0; 0x11 returns 1; 0x2A returns 9; 0x53 returns (rand() & 1) | 8;
 * anything else returns 8. */
s32 Stg_near_action_anim(s32 kind) {
    /* NEEDED (formlint): mask `& 0xFF` removed (expression): 6 differing lines, size 160 -> 156 B. */
    switch (kind & 0xFF) {
    case 0:
    case 0x39:
    case 0x50:
        return 0;
    case 0x11:
        return 1;
    case 0x2A:
        return 9;
    case 0x53:
        return (rand() & 1) | 8;
    default:
        return 8;
    }
}

/* Returns 1 when (kind & 0xFF) == 0x11, else 0. */
s32 Stg_near_stand_anim(s32 kind) {
    /* NEEDED (formlint): mask `& 0xFF` removed (expression): 2 differing lines, size 16 -> 12 B. */
    return (kind & 0xFF) == 0x11;
}

/* The walk animation of a near actor of kind f02 (callers store it in fAC beside the walk speed of Stg_near_move_speed).
 * Returns 0 for 0x39, 0x4C and 0x4D, and 1 for any other value. */
s32 Stg_near_walk_anim(u8 kind) {
    switch (kind) {
    case 0x39:
    case 0x4C:
    case 0x4D:
        return 0;
    }
    return 1;
}

extern u8 St05_near_walk_speeds[];

/* The move speed of a near actor (stored in f44): sel 1 the kind's walk speed from its byte table, else a run speed by kind (0x40, 0x140 or 0x180).
 * When (u8)mode == 1: returns St05_near_walk_speeds[f02]. Otherwise returns 0x40 when f02 == 0x2A, 0x140 when f02 == 5, else
 * 0x180. */
s16 Stg_near_move_speed(StgRec *obj, s32 mode) {
    /* NEEDED (formlint): cast `(u8)` removed (expression): 5 differing lines, size 80 -> 76 B. */
    if ((u8)mode != 1) {
        /* NEEDED (formlint): reread `obj->f02` x3 cached in a new local of the field's own type: 5 differing
         * lines. */
        if (obj->f02 == 0x2A) {
            return 0x40;
        }
        if (obj->f02 == 5) {
            return 0x140;
        }
        return 0x180;
    }
    return St05_near_walk_speeds[obj->f02];
}

/* Whether the player is within a box in front of the object: the centre is the object's x and z (+0x14, +0x18) displaced by about `ahead` position units along its heading f56
 * (the `<< 4` only adapts the scale of Offset_rotate_y, which takes the offset as a fixed-point value and turns it by the heading; the two offset halfwords used here are the upper halves of
 * its x and z words), and the box reaches `margin` either side: the 16-bit distances to the player (Player_work_pos, D_800B51C8), plus `margin`, are both below twice `margin` (unsigned
 * halfwords). The two offset halfwords are read into s32 temporaries first (matching: reading them inside the sums changes the load order and the signedness). */
u8 Stg_player_in_front_box(StgRec *obj, s32 ahead, s32 margin) {
    s32 offset[4]; /* a VECTOR: Offset_rotate_y writes all four words; the halfwords at +2 and +10 are read (PS1-layout) */
    s32 lim;
    u16 dx; /* matching: u16 (a wider local gives 164 B) */
    s32 dz;
    s32 offset_x;
    s32 offset_z;

    Offset_rotate_y(offset, obj->f56, (s16)((u32)ahead << 4), 0, 0);
    offset_x = ((s16 *)offset)[1];
    offset_z = ((s16 *)offset)[5];
    dx = margin + (obj->pos.x + offset_x - Player_work_pos[0]);
    dz = margin + ((u16)obj->pos.z + offset_z - (u16)D_800B51C8[0]);
    lim = (u16)margin << 1;
    if (dx < lim) {
        if ((u16)dz < lim) {
            return 1;
        }
    }
    return 0;
}

extern u32 St05_mode_object_handlers[];

/* Runs the state handler of a stage record: calls the function that the table St05_mode_object_handlers holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void St05_dispatch_mode_object(ObjHdr *hdr) {
    StgRec *obj = (StgRec *)hdr;
    PS1_FN(StgFn, St05_mode_object_handlers[obj->f08])(obj);
}

/* The sub-record at +0x368 of the object St05_init_mode_object starts (PS1-layout; the same layout as its twin Stg_init_support_choice_actor's at +0x348): a flag
 * halfword, two halfwords cleared together (+4 is the step countdown Stg_run_turn_countdown reads), a halfword at +0xA and a position at +0xC. */
typedef struct {
    u16 flags;      /* 0x0 (StgRec 0x368) */
    u8 pad2[2];
    s16 countdown;  /* 0x4 (0x36C) */
    s16 f6;         /* 0x6 (0x36E) */
    u8 pad8[2];
    s16 fA;         /* 0xA (0x372) */
    StgPos pos;     /* 0xC (0x374) */
} St05Sub368;
PS1_LAYOUT(St05Sub368, 0x14);

/* Step 0 of a stage object (table St05_mode_object_handlers, dispatched by St05_dispatch_mode_object on f08): sets mask 0x02 of f00, looks its entry up
 * (Table_lookup_entry_stage, key f03 when nonzero), sets scale 0x200 and colour 0x4210, clears sub-record +0x368 (its position set to
 * (-0xDFC, 0, 0x190)) and the motion words, sets f08 = 1, f09 = 0, starts animation 2 and runs St05_update_mode_object. Object kind unknown.
 * codegen: the dead copy of fix into a local is the original's (without it 29 lines, 268 -> 236 B). */
void St05_init_mode_object(StgRec *obj) {
    St05Sub368 *sub = (St05Sub368 *)((u8 *)obj + 0x368); /* PS1-layout */
    StgPos32 unused_fix;

    obj->f00 |= 2;
    if (obj->f03 != 0) {
        Table_lookup_entry_stage((u8 *)obj, &obj->f03);
    } else {
        Table_lookup_entry_stage((u8 *)obj, 0);
    }
    obj->scale_xy = 0x02000200;
    STG_SET_SCALEZ_COLOUR(obj, 0x200, 0);
    obj->f15E = 0x4210;
    sub->flags = 0;
    STG_SET_HALF_PAIR(sub->countdown, sub->f6, 0, 0);
    unused_fix = ((StgMove *)obj)->fix; /* an unused read, the original's dead copy of the 16-byte position: the asm loads it and nothing reads it */
    sub->pos.x = -0xDFC;
    sub->pos.z = 0x190;
    sub->pos.y = 0;
    sub->fA = 0;
    obj->rot_x = 0;
    obj->rot_z = 0;
    ((StgMove *)obj)->ang.x = 0;
    ((StgMove *)obj)->ang.y = 0;
    obj->f6E = 0;
    obj->fB0 = 0;
    obj->fB2 = 0;
    obj->f78 = 0;
    obj->f10 = 0;
    obj->f08 = 1;
    obj->f09 = 0;
    STG_SET_BYTE_PAIR(obj->state, obj->f0B, 0, 0);
    Actor_anim_select_yaw_pose((u8 *)obj, 2, 0);
    St05_update_mode_object(obj);
}

extern u32 St05_mode_object_mode_handlers[];

void Pool_defer_class20_free(u8 *);
void Actor_anim_select_no_yaw_pose(u8 *, s32, s32);
void Actor_pose_build_yaw(u8 *);

/* St05_update_mode_object, the per-frame step of this stage object (entry 1 of St05_mode_object_handlers, run by St05_dispatch_mode_object after the
 * init St05_init_mode_object, which also runs it once): saves the motion, runs the mode handler St05_mode_object_mode_handlers[f09], releases the record
 * when the handler asks, then runs the animation and the calls func_8003346C,
 * Shadow_queue_actor (with mask 0x02 of f00) and Hit_queue_test. */
/* fAD = (u8)fAC; copies pos, fix and rot into pos2, fix2 and rot2 (as St05_offset_actor_frame_update); f15E = 0x4210; the
 * f36A/f36B halfword = rand(); calls
 * St05_mode_object_mode_handlers[f09](rec). When mask 0x0001 of f368 is set: Pool_defer_class20_free(rec), the halfword at +0x0A (state and f0B)
 * = 0, clears that mask. Then Actor_anim_select_no_yaw_pose(rec, fAC, 0) when fAD != fAC, else Actor_anim_step_pose(rec). Then scratchpad
 * halfword 0x132 = the halfword at +0x372, Actor_pose_build_yaw(rec), Shadow_queue_actor(rec, 0x30, 0x200, 0) when mask 0x02
 * of f00 is set, and Hit_queue_test(rec, 1, -1, 0). */
void St05_update_mode_object(StgRec *obj) {
    /* NEEDED (formlint): local `animation`: u8 -> u32: 2 differing lines. */
    /* NEEDED (formlint): local `animation`: u8 -> s32: 2 differing lines. */
    u8 animation;

    obj->prev_anim_id = obj->anim_id;
    ((StgMove *)obj)->pos2 = ((StgMove *)obj)->pos;
    ((StgMove *)obj)->fix2 = ((StgMove *)obj)->fix;
    ((StgMove *)obj)->rot2 = ((StgMove *)obj)->rot;
    obj->f15E = 0x4210;
    STG_SET_BYTE_PAIR_HALF(obj->f36A, obj->f36B, rand());
    PS1_FN(StgFn, St05_mode_object_mode_handlers[obj->f09])(obj);
    if (obj->f368 & 1) {
        Pool_defer_class20_free((u8 *)obj);
        ((StgStateHw *)obj)->state_f0B = 0;
        obj->f368 = obj->f368 & 0xFFFE;
    }
    animation = obj->anim_id;
    if (obj->prev_anim_id != animation) {
        Actor_anim_select_no_yaw_pose((u8 *)obj, (s32)animation, 0);
    } else {
        Actor_anim_step_pose((u8 *)obj);
    }
    *(u16 *)MEMMAP_PTR(SCRATCHPAD(0x132)) = *(u16 *)((u8 *)obj + 0x372); /* PS1-layout */
    Actor_pose_build_yaw((u8 *)obj);
    if (obj->f00 & 2) {
        Shadow_queue_actor((u8 *)obj, 0x30, 0x200, 0);
    }
    Hit_queue_test((u8 *)obj, 1, -1, 0U);
}

/* Hands the record `rec` back to the 0x3C0-byte actor pool at D_8009F108: one call of Pool_defer_class20_free, which marks its slot for deferred release (a pending bit, masked by the in-use word) and clears its first byte; Pool_flush_pending_frees frees the slot later. */
void St05_defer_record_3C0_free_00BC(StgRec *rec) {
    Pool_defer_class20_free((u8 *)rec);
}

/* When state is 0: state = 1 and fAC = 0; unlike the start-animation steps it starts no clip. The
 * Stg_advance_from_state_0_clear_fAC family: ten copies in st03, st05, st06, st0a and st0b (tools/families.py --extent). */
void Stg_advance_from_state_0_clear_fAC(StgRec *obj) {
    if (obj->state == 0) {
        obj->state++;
        obj->anim_id = 0;
    }
}

/* Mode 1 of St05_mode_object_mode_handlers (beside St05_step_raid_actor_animation_11 / _12): plays animation 0x13 once, then hands over
 * to mode 4 when the animation-end byte fA7 goes negative.
 * Switch on state. Case 0: state += 1, fAC = 0x13. Case 1: when fA7 < 0: f09 = 4 and the halfword at +0x0A (state
 * and f0B) = 0. Other states: nothing. */
void St05_step_raid_actor_animation_13(StgRec *obj) {
    /* NEEDED (formlint): local `st`: u8 -> u32: 5 differing lines, size 88 -> 80 B. */
    /* NEEDED (formlint): local `st`: u8 -> s32: 5 differing lines, size 88 -> 80 B. */
    u8 st = obj->state;
    s32 temp = st;

    switch (temp) {
    case 0:
        obj->state = st + 1;
        obj->anim_id = 0x13;
        break;
    case 1:
        if (obj->fA7 < 0) {
            obj->f09 = 4;
            ((StgStateHw *)obj)->state_f0B = 0;
        }
        break;
    }
}

/* Play raid dialogue animation 0x11, then return to animation 0
 * and signal flag 0x61F when the animation ends. */
void St05_step_raid_actor_animation_11(StgRec *actor) {
    /* NEEDED: step as u32 changes 7 listing lines (108 -> 96 B).
     * As s32 it changes 9 listing lines (108 -> 100 B). */
    u8 step = actor->state;

    switch (step) {
    case 0:
        actor->state = step + 1;
        actor->anim_id = 0x11;
        break;
    case 1:
        if (actor->fA7 < 0) {
            actor->state = step + 1;
            actor->anim_id = 0;
            Sce_flag_set(0x61F);
        }
        break;
    case 2: /* nothing to do in step 2; the empty case is also what gives the original's dispatch (a search tree, not a chain) */
        break;
    }
}

/* Play raid dialogue animation 0x12 and return to animation 0
 * at the end. */
void St05_step_raid_actor_animation_12(StgRec *actor) {
    /* NEEDED: step as u32 changes 7 listing lines (84 -> 72 B).
     * As s32 it changes 9 listing lines (84 -> 76 B). */
    u8 step = actor->state;

    switch (step) {
    case 0:
        actor->state = step + 1;
        actor->anim_id = 0x12;
        break;
    case 1:
        if (actor->fA7 < 0) {
            actor->state = step + 1;
            actor->anim_id = 0;
        }
        break;
    case 2:
        break;
    }
}
