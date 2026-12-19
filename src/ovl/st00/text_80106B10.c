/* DATA-OK: code, not data. The hex literals are record field offsets, masks and flag values; the unit passed the hygiene check's 1024-literal limit as more of its
 * functions became C. */
#include "common.h"
#include "nearobj.h"
#include "memmap.h"
#include "ps1ptr.h"
#include "psyq/libc.h"
#include "psyq/libgpu.h"
#include "psyq/libgte.h"
#include "stgturn.h"
#include "stgmove.h"
#include "scene.h"
#include "gte.h"
#include "ovl/stgrec.h"
#include "ovl/stgnear.h"
#include "objhdr.h"
#include "stgspawn.h"
#include "stagedata.h"
#include "ovl/stganim.h"
#include "ovl/titlectl.h"
#include "playerpos.h"
#include "stgscroll.h"
#include "actoranim.h"
#include "stgqueue.h"
#include "sndseq.h"
#include "actorhelpers.h"
#include "plwork.h"
#include "stgreq_ids.h"
#include "mojislot.h"
#include "distbyte.h"
#include "bearing.h"
#include "stage_id.h"
extern u32 St00_anim_handlers[], St00_descent_shake_state_handlers[], St00_attachment_transform_mode_handlers[], St00_vertical_jitter_state_handlers[], St00_vertical_jitter_mode_handlers[], St00_matrix_motion_mode_handlers[], St00_z_motion_mode_handlers[], St00_fall_land_mode_handlers[], St00_texture_scroll_state_handlers[], St00_texture_scroll_mode_handlers[], St00_attachment_subtype_handlers[], St00_anim_script_switch_handlers[], D_8011C48C[];
extern u32 D_800C4C88[]; /* the main EXE's table of stage-object record addresses */
void Stg_dispatch_subtype(StgRec *);
void St00_spawn_effect_random_x(StgRec *);
void St00_init_object_unit_scale(StgRec *);
extern u16 D_8011CDA8[];
extern u32 D_8011CDC0[], D_8011CDC4[];
extern u8 D_8011CDCC[], D_8011CDCD[], D_8011CDCE[], D_8011CDCF[];
extern u32 St00_spin_matrix_state_handlers[], St00_pulse_fx_child_handlers[], St00_pulse_fx_source_handlers[], St00_jittered_sprite_child_handlers[], St00_jittered_sprite_source_handlers[], St00_sequence_b_scripts[], St00_sequence_a_scripts[], St00_published_scene_actor_mode_handlers[], D_8011C47C[];
extern volatile u32 St00_sequence_b_cursor; /* a stored address (u32 slot) */
extern u16 St00_sequence_b_tick_count;
extern volatile u32 St00_sequence_a_cursor; /* stored address (u32 slot) */
extern u16 St00_sequence_a_tick_count;
typedef struct { u8 id; u8 pad1; s16 ticks; } StgSeq; /* PS1-layout, 4 bytes */
PS1_LAYOUT(StgSeq, 4);
extern u32 St00_pool_20_handler_rows[], St00_pool_40_handler_rows[], St00_pool_60_handlers[], St00_effect_kind_handlers[], St00_pool_C0_handlers[], St00_pool_E0_handlers[];
typedef struct {
    u16 flag;
    u8 val;
    u8 pad3;
} Ent4;
extern Ent4 St00_event_transitions[]; /* the flag 0xFFFF ends the list */
void Model_rows_copy_with_delta(u32, u32, s32);
s32 Math_pack_divmod_scaled(u32, s32, s32, u32);
void Shadow_queue_actor(u8 *actor, s32 flags8, s32 div64, s32 top2);
void Table_lookup_entry_stage(u8 *, u8 *);
extern u32 St00_anim_scripts_b[], D_8011CF2C; /* the animation script addresses */
extern u8 St00_texture_frame_u[], St00_texture_frame_v[]; /* byte pairs: the u/v base of the six rounds of St00_step_model_texture_frames */
u8 *Model_table_entry(u32, u32);
extern u32 St00_anim_scripts[]; /* the second animation script table (Stg_anim_start) */
void Pool_defer_classC0_free(u8 *arg0);
s32 Stg_anim_advance(StgAnim *);
void Stg_anim_palette_step(StgAnim *);
extern u16 St00_anim_palette_bases[], St00_anim_palette_counts[], St00_anim_palette_fades[]; /* a table of {u16 palette slot, u16 colour count, u16 fade flag}, 6 bytes per script */
extern u8 D_800AD168[]; /* main's image-word table */
void Stg_anim_palette16_step(StgAnim *);
void Memory_copy_blocks32(void *, void *, s32);
extern u16 St00_anim_palette16_slots[], St00_anim_palette16_fade_flags[]; /* a table of {u16 palette slot, u16 fade flag}, 4 bytes per script */
s32 Stg_anim_advance_b(StgAnim *);
typedef struct { u16 f0, f2, f4; } StgTrig; /* PS1-layout, 6 bytes */
PS1_LAYOUT(StgTrig, 6);
extern u8 D_800C4C48[]; /* main's scene record */
extern s32 Scene_script_second_selector_frames;
void Stg_start_sequence_a(StgRec *, s32);
void Stg_step_sequences_ab(StgRec *);
extern s32 St00_pulse_effect_steps[]; /* a table of s32 steps */
extern u8 D_80122424;
u8 *Pool_take_classC0_object(void); /* main: the next free slot of the 16-slot pool of 0x24 bytes */
typedef struct { u8 kind; u8 pool_id; u8 f2; u8 f3; u8 f4; u8 f5; } StgPoolSlot; /* PS1-layout, partial: the pool slot's first bytes */
PS1_LAYOUT(StgPoolSlot, 6); /* the view's extent, not the allocator's 0x24-byte stride */
extern s8 St00_title_overlay_enabled, St00_title_overlay_red, St00_title_overlay_green, St00_title_overlay_blue, St00_title_overlay_blend_mode;
extern u32 St00_sequence_a_triggers[], St00_sequence_b_triggers[];
extern u32 St00_sequence_a_trigger_cursor, St00_sequence_b_trigger_cursor; /* stored addresses (u32 slots) */
void Stg_step_sequence_triggers_ab(StgRec *);
void St00_step_effect_piece_emitter(StgRec *);
void St00_step_drifting_effect_piece(StgRec *);
void StgFx_idle_growing_fade_source(StgRec *);
void StgFx_child_step_growing_fade(StgRec *);
void StgFx_step_growing_fade(StgFx *);
void StgFx_step_radial_fall(StgRec *);
void St00_dispatch_particle(StgRec *);
void Stg_particle_emitter_step(StgRec *);
void Stg_particle_fade_step(StgRec *);
void Actor_anim_select_yaw_pose(u8 *, s32, s32);
void Pool_release_small_effect(u8 *arg0);
void Pool_defer_classE0_free(u8 *arg0);
void Pool_defer_class60_free(u8 *arg0);
void Pool_defer_class40_free(u8 *arg0);
void Pool_defer_class20_free(u8 *arg0);
extern s8 D_800C1B61[], D_800C356D[], Game_stage[];
extern u32 Pool_player_in_use;
extern u32 St00_entry_backdrop_lists[], St00_entry_spawn_lists[], St00_entry_scratchpad50_words[], St00_entry_environment_records[], St00_entry_environment_indices[], St00_environment_blocks[], St00_entry_map_rows[];
/* The table at D_80164004 (outside this overlay's own data, loaded with the stage chunk): 8-byte entries of x, y, w, h and a
 * word; the original addresses each field as a symbol of its own. */
extern u8 D_80164004[], D_80164005[], D_80164006[], D_80164007[];
extern u8 D_80164008[]; /* a word per entry (PS1-layout) */
void Sce_flag_set(u32);
void Backdrop_load_layers(u32 *);
void Stage_spawn_entry_list(u8 *, s32);
void Scene_apply_environment(u8 *, u8 *);
void Map_overlay_select_stage_row(s32);
typedef struct {
    u8 pad0[0x74];
    u32 ot;
} StgDB;
PS1_LAYOUT(StgDB, 0x78);
extern u32 D_80098934[];
extern u32 D_800BC7F0;
extern u32 St00_title_camera_commands[], St00_title_spawn_records[], St00_title_scene_cues[];
extern u8 D_8011B377[];
void Camera_init_scene_motion(s32, s32, s32);
extern s16 Fade_timer;
extern s8 D_800C356C[], D_800C3570[];
extern s16 D_800C3560[], D_800C3562[], D_800C3564[], D_800C356A[];
extern u8 D_800C3571[];
s32 Actor_end_check(u8 *);
void Actor_work_clear(u8 *);
void Cd_enqueue_4_id(u32);
void Cd_enqueue_2(s32, s32, s32);
s32 Cd_is_reading(void);
void Fade_start_task(u32);
void Camera_step_scene_script(void);
void Scene_step_script_record(void);
s32 Scene_check_skip_request(void);
void Sce_flag_clear(u32);
void Stg_install_kind_handlers(void);
void Stg_entry_setup(void);
void St00_start_transition_from_event(void);
/* A semi-transparent full-screen tile (320 x 240 at 0,0, colour r, g, b) and a draw-mode packet (texture page t), both taken from
 * the primitive buffer (the pointer in scratchpad 0x70, 0x28 bytes for each) and put at the head of the display buffer's ordering table. */
void Stg_draw_color_overlay(u8 r, u8 g, u8 b, u16 t);
void Title_step_intro_cue_00_overlay_and_actor_modes(TitleCtl *c);
void St00_step_title_cue_01_reset_actors(TitleCtl *c);
void St00_step_intro_cue_02_slot0_mode_2(TitleCtl *c);
void St00_idle_intro_cue_03(TitleCtl *c);
void Title_cue_reset_actor_state(TitleCtl *c);
void St00_step_title_cue_05_place_actor(TitleCtl *c);
void St00_step_intro_cue_06_slot0_mode_3_and_effect(TitleCtl *c);
extern s8 D_800A2D0B;
void func_801009B0(TitleCtl *c);
void St00_step_title_cue_08_lower_actor(TitleCtl *c);
void St00_step_intro_cue_09_slot2_mode_2(TitleCtl *c);
void St00_step_title_actor_cues(TitleCtl *c);
void St00_cue_main_object_mode_A(TitleCtl *c);
void St00_cue_scene_object_modes(TitleCtl *c);
void St00_step_intro_cue_10_slot0_mode_C_shift_z(TitleCtl *c);
void St00_step_title_sprite_effects(TitleCtl *c);
void Title_cue_reset_actor_state_b(TitleCtl *c);
void St00_step_intro_cue_13_slot0_mode_B(TitleCtl *c);
/* Title controller state 5: sets up the 16 records of St00_title_spawn_records (each 0x14 bytes, a stored address per record from the table
 * at D_8011B377 for all but the first, colour 0x808080), colours the controller's three objects, makes the effect record the
 * controller keeps at 0x64 and points the callback record at St00_title_scene_cues. */
void St00_init_title_scene_records(TitleCtl *c);
void St00_step_cue_callback_with_scroll_sway(TitleCtl *c);
void St00_step_scene_01(TitleCtl *c);
typedef struct { s16 a, b, c, d; } P8; /* two words copied as one unit (lwl/lwr pairs in the asm), halfword aligned */
PS1_LAYOUT(P8, 8);
extern u32 St00_actor_frame_handlers[];
/* The per-frame wrapper of an actor slot whose group sits at +0x328 (PS1-layout; the twin of Stg_kind_actor_step with the state handler row St00_actor_frame_handlers): remembers
 * the animation (byte +0xAC into +0xAD), copies the motion block (pos2 = pos, fix2 = fix, rot2 = rot), sets the colour word 0x4210 and a random halfword at
 * +0x32A, runs the handler, restarts the animation (Actor_anim_select_yaw_pose) if it changed it or else steps it (func_80032488), runs Shadow_queue_actor with 0x30 and
 * 0x200 with record flag bit 2 and, with record flag bit 1 and group flag 4, copies the 8 bytes at +0x180 to +0x334 and starts the effect Nearobj_append_single
 * on them. Clears the word +0x33C. */
void Stg_actor_frame_update(ObjHdr *h);
extern u32 D_80098844; /* one word: the per-kind table's address (scalar, user ruling 2026-11-10 question 29) */
extern u8 St00_hopping_actor_ground_probe_vector[];
s32 func_80048E6C(u8 *);
void Chase_init(u8 *, u8, u32);
/* Sets an actor slot up (PS1-layout; the twin of St00_matrix_actor_setup with the group at +0x328 and its record at +0x32C..+0x378): flag bit 1, size words 0x200, the
 * group's flags 0 (flag bit 5 of +3) or 0xE, the record index +0x32E = 1 with bit 4 of +0xC, Chase_init on +0x34C with the descriptor byte +0xF of the table
 * D_80098844 (by the byte +2, then the record index), the halfwords +0x35C.. cleared and +0x362 = 4, +0x3A = +0x1A, the halfwords +0x6E, +0xB0, +0xB2 =
 * descriptor byte +8 * 16 * ((+0xF & 0x7F) + 1), the state handler row St00_hopping_actor_ground_probe_vector. With flag bit 6 of +3: state row 1, 8, y += 0x20 and animation 0xC; else on the
 * ground (func_80048E6C into y), animation 0. */
void Stg_actor_setup(StgRec *rec);
extern u32 St00_actor_mode_handlers[];
s32 Chase_step_toward_player(void *, u8 *);
void Stage_pickup_drop_row(void *, void *, s32);
s32 Stg_turn_pick_weighted(StgRec *);
/* The per-frame wrapper of an actor slot whose group sits at +0x328 (PS1-layout; the twin of Stg_kind_actor_update with the state handler row St00_actor_mode_handlers): group flag 4
 * of +0x10 follows Chase_step_toward_player on the group's +0x24 unless record flag bit 5 of +3; group flag bit 1 runs Stg_actor_take_hit; the handler runs; group flag bit 0 (state
 * done) picks the next state (1: from +0xE; 6: 5 below +0x6E < 0x33, else 9 with group flag 0x10, else Stg_turn_pick_weighted; any other: 9 or Stg_turn_pick_weighted), clears +0xA, flag
 * bit 6 of +3 and the group flag. Counts the group halfwords +0x34, +0x36, +0xA down; with group flag 0x40 counts +0x38 down and on underflow starts an effect record
 * (kind 5, 0x80, 0x41, the position) and the sound 0xA1 at +0x180. */
void Stg_actor_mode_update(StgRec *rec);
void St00_defer_record_3C0_free_2864(StgRec *h);
/* A state handler of an actor slot whose group sits at +0x328 (PS1-layout): phase 0 sets +0xAC = 1, takes +0x66 = |Bearing_step_yaw's turn toward the player (limit 0x800)| / 8,
 * the group's +0x4 = 8 and +0x8 = 0 and falls into phase 1, which counts +0x4 down (below 0: flag 1) and turns +0x56 by the turn (limit +0x66), kept in the group's +0x44. */
void Stg_actor_turn_to_player(StgRec *rec);
void Stg_actor_back_off_and_fire(StgRec *obj);
extern u8 St00_forward_hop_steps[];
extern u8 St00_slow_forward_hop_steps[];
s32 func_8004B414(u8 *);
/* A state handler of an actor slot whose group sits at +0x328 (PS1-layout; the byte +0xA is the phase, 0 and 1 fall into 2). Phase 0 sets the animation 0xC and, with
 * record flag bit 6 of +3, the step table St00_slow_forward_hop_steps (group +0x3C holds its PS1 address, +0x2 = 7, +0x4 its first byte, +0x8 the descriptor byte +0xB; +0x44 = 8)
 * or else St00_forward_hop_steps (+0x44 = 0x10); group flag 4 clears when +0x6E is not positive. Phase 1 goes to 2 when the counter +0x4 is negative. Phase 2 counts +0x4 down,
 * sets +0x46 and moves the record (Actor_move_by_heading) by the table byte +0xB+1 less the counter; func_8004B414's result goes to +0x48: 0x1000 plays sound 0xDE and
 * steps +0xB by 2: below 0xA back to phase 1 with the next table byte as the counter, else flag 1 (when +0x6E is not positive) or phase 3 (animation 0x11, counter 0x12).
 * Phase 3 counts +0x4 down (flags 9 when it goes negative), else turns +0x56 by Bearing_step_yaw's angle toward the player. */
void Stg_actor_hops_forward(StgRec *rec);
extern s16 D_800B5206[];
s32 Bearing_between_svec(SVECTOR *, SVECTOR *);
/* A state handler of an actor slot whose group sits at +0x328 (PS1-layout, as Stg_actor_hops_forward's): +0x36E = the heading from the player (D_800B51C4) to the record less the player's yaw. Phase 0 sets
 * +0xAC = 1, the group's +0x4 = 0x5A and +0x8 = 0 and falls into phase 1. Phase 1 leaves with +0x9 = 3 (and +0xA, +0xB = 0) when +0x80 is above 0x480000 and group flag 0x10
 * is set; else it turns +0x56 by Bearing_step_yaw's angle (limit 0x20, kept in the group's +0x44), moves the record (Actor_move_by_heading), takes func_8004B414's result into +0x48
 * (sound 0xB0 when +0xA6 is 1) and the height +0x16 from func_80048E6C. A height more than 0x20 from +0x2E restores the motion block from its second copy, and it or a +0x48
 * with bits 0xF00 sends the record to +0x9 = 1, +0xA = 0, +0xE = 4. Otherwise group flag 1 is cleared (with +0x36 = 0 and +0x80 <= 0x11FFF, +0x9 = 0xA) or, unless
 * flag 0x10 is set, set; with +0x34 = 0, +0x80 <= 0x11FFFF, a turn |+0x44| < 0x10 and (+0x46 + 0x400) & 0xFFF < 0x800 the record goes to +0x9 = 4. */
void Stg_actor_approach_pick_attack(StgRec *rec);
/* A state handler of an actor slot whose group sits at +0x328 (PS1-layout; the twin of Stg_actor_approach_pick_attack's tail): phase 0 sets +0xAC = 4, the group's +0x4 = 0x2D and +0x8 =
 * the descriptor byte +0xA of D_80098844 (by the byte +2, then the group's halfword +6) and falls into phase 1, which plays sound 0xB5 when +0xA6 is 1, counts the group's
 * +0x4 down (at or below 0: +0x36 = 0x2D and flag 1), turns +0x56 by Bearing_step_yaw's angle (limit 0x20, kept in +0x44), moves the record, takes func_8004B414's result into
 * +0x48 and the height +0x16 from func_80048E6C; a height more than 0x20 from +0x2E restores the motion block from its second copy. */
void Stg_actor_walk_at_player_timed(StgRec *rec);
u8 *Pool_take_class60_actor(void);
/* Starts the effect of an actor slot (PS1-layout): an actor of Pool_take_class60_actor (its PS1 address goes to +0x374; none: nothing more) is marked live (byte +0 = 1) and, by the group
 * halfword +6 (+0x32E): 0: byte +2 = 6, +3 = 0, the height word +0x20 = the record's less 0x3C0000, +0x9C = 0x20, +0xA0 = 0x10 and sound 0xB2; else byte +2 = 9, +3 = 3 and the height
 * less 0x500000. The effect gets the record's words +0x1C and +0x24 and the yaw +0x56 (at +0x64), Math_round_fixed_to_s16 on its +0x1C / +0x14 and Position_add_rotated_offset (yaw, 0x6E0). */
void Stg_actor_spawn_shot(StgRec *rec);
extern StgPos St00_take_hit_bearing_origin;
/* The animation step of an actor slot whose group sits at +0x328 (PS1-layout; called by Stg_actor_mode_update when group flag bit 1 is set; always returns 1): the group
 * word +0x14 gives the tick (low 24 bits) and the mode bits (0x38000000; none: sound 0xA3). The tick is taken off +0x6E (the old value goes to +0xB2); at or below
 * 0 the group flag 2 is cleared and 0x48 set and the tick becomes the step length of the descriptor (D_80098844 by the byte +2, the halfword group +6, byte +9).
 * With group flag 8 the step counter +0xA runs up by the tick: below the length (and bit 0x20000000 clear) the sound is 0xA0 (the first descriptor sets the
 * animation 6), else, unless the animation is 5, sound 0xA2 and the turn: Bearing_between_svec gives the angle to the target (the position, or St00_take_hit_bearing_origin when group
 * flag +0x22 bit 0 is clear) into +0x44, the animation becomes 7 or 8 by which side the angle lies and +0x56 the angle (or its opposite), +0xA and +0x332 clear.
 * Without group flag 8 the counter is only tested for the sound (0xA0, or 0xA2 unless the animation is 5). Then +0x15E = 0x7FFF and record flag bit 6 of +3 clears. */
s32 Stg_actor_take_hit(StgRec *rec);
extern u32 St00_kind_actor_handlers[];
/* The same wrapper as St00_matrix_actor_frame_update for the actor slots whose record has no matrix (state handler row St00_kind_actor_handlers): after the handler, Shadow_queue_actor
 * runs only with flag bit 2 of the record, and the effect Nearobj_append_single (0x30, no last argument) only with record flag bit 1 and group flag 4. */
void Stg_kind_actor_step(ObjHdr *h);
void Stg_kind_actor_init(StgRec *actor);
extern u32 St00_kind_actor_mode_handlers[];
void Stage_pickup_drop_first(void *, void *);
void Stg_kind_actor_update(StgRec *rec);
void Stg_kind_actor_release(StgRec *rec);
void Stg_kind_actor_fall(StgRec *rec);
extern u32 St00_matrix_actor_frame_handlers[];
/* An actor slot's per-frame wrapper (PS1-layout: the matrix at +0x208, the group at +0x348 and its record at +0x37C): remembers the animation
 * (byte +0xAC into +0xAD), copies the motion block (pos2 = pos, fix2 = fix, rot2 = rot), sets the colour word 0x4210 and a random halfword at
 * +0x34A, runs the state handler St00_matrix_actor_frame_handlers[byte +8], then restarts the animation (Actor_anim_select_yaw_pose) if the handler changed it or else steps it
 * (func_80032488), scales the matrix when the group's flag 0x20 is set, runs Shadow_queue_actor with 0x30 and 0x200 and, with flag 8, copies the
 * 8 bytes at +0x180 to +0x354 and starts the effect Nearobj_append_single on them. Clears the word +0x35C. */
void St00_matrix_actor_frame_update(ObjHdr *h);
extern u8 D_8011C014[];
/* Sets an actor slot up (PS1-layout: the halfwords +0x54, +0x58, the word +0x64, the group at +0x348 and its record at +0x34C..+0x384, the table
 * D_80098844 of object descriptors by the byte +2 whose byte +8 goes into the halfwords +0x6E, +0xB0 and +0xB2): flag bit 1, size words 0x200, the group's
 * flags 0x2C, Chase_init on +0x36C, the state handler row D_8011C014, state 1 and animation 0, colour 0x4210 and the byte +0xFF = -1. */
void St00_matrix_actor_setup(StgRec *rec);
extern u32 St00_matrix_actor_mode_handlers[];
void St00_step_actor_contact_dispatch(StgRec *rec);
void St00_defer_record_3C0_free_66B8(StgRec *rec);
void St00_matrix_actor_wait_until_near(StgRec *rec);
/* A two-phase action of a stage record (PS1-layout), phase byte +0xA: phase 0 starts it (phase 1, +0xAC and +0xFF cleared, a counter of 8 at +0x34C, +0x350 cleared) and
 * falls into phase 1, which counts +0x34C down: while it stays non-negative Actor_move_by_heading(rec, 0x40, 0, 0) and +0x384 += 0x100; once it goes negative
 * Actor_move_by_heading(rec, 0x200, 0, 0), +0x384 += 0x800 and bit 0 of the halfword +0x348 is set. */
void St00_matrix_actor_dash_and_stretch(StgRec *rec);
void Stg_interactive_object_setup(StgRec *);
s32 Stg_interactive_object_available(StgRec *);
s32 Stg_interactive_object_facing_test(u8 *);
s32 Sound_queue_command_at(s32, StgPos *);
void Pool_apply_flags(s32, s32);
void Player_post_request(s32, s32, s32, s32);
void Hit_queue_test(u8 *, s32, s32, u32);
extern u32 D_80098A58;

/* The state handler of an interactive stage object (PS1-layout: the group flags are the halfword at +0x308), state byte +8: 0 runs Stg_interactive_object_setup and goes on; 1 starts the
 * animation 0 when Stg_interactive_object_available answers nonzero, else animation 2 (speed 0x10) and sets group flag 2; 2 waits for the player to be bound to the record (PL_WORK f184) and
 * lets Stg_interactive_object_facing_test end the wait (nonzero: next state; zero: the player is released); 3 waits for Actor_end_check on the player, then puts the player in state 3 with the
 * animation 0x30, clears his word +0xC, Pool_apply_flags(0x3FE, 1) and marks the record (flag bits 1); 4 goes on; 5 starts the animation 1 and sound 0x103 until the group
 * flag 2 comes up; 7 (nonzero Stg_interactive_object_available) acts by the signed bytes +0xD, +0xE and +0xC: kind 0 / 1 Player_post_request, bit 0x80 Moji_start_row_message and scene flag 0x400 + byte +0xC,
 * else Moji_start_row_message / Player_post_request (+0xC = 0x40 or 0x42) and scene flag 0x400 + byte +0xC and the player's animation 0x35; zero: Moji_start_row_message(2, 2, 0, 0); 8 (unless
 * D_80098A58 has bit 0x08000000) animation 2 and sound 0x104 until the group flag 2; 6 and 9 step the animation, moving on when the signed byte +0xA7 goes negative; 10
 * releases the player (Pool_apply_flags(0x3FE, 2), Actor_work_clear, f184 = 0, his flag 2) and clears group flag 2, back to state 1. Every call ends with Hit_queue_test and the
 * effect Nearobj_append_single (0x28) with the group's word at +0x320, cleared afterwards. */
void Stg_interactive_object_state(StgRec *obj) {
    StgEffect308 *grp = (StgEffect308 *)((u8 *)obj + 0x308); /* PS1-layout: group flags and effect vector */
    PL_WORK *pl = (PL_WORK *)D_800B51B0;

    switch (obj->f08) {
    case 0:
        Stg_interactive_object_setup(obj);
        obj->f08 = obj->f08 + 1;
        /* fallthrough */
    case 1:
        if (Stg_interactive_object_available(obj) & 0xFF) {
            Actor_anim_select_yaw_pose((u8 *)obj, 0, 0);
        } else {
            Actor_anim_select_yaw_pose((u8 *)obj, 2, 0x10);
            grp->f308 |= 2;
        }
        obj->f08 = obj->f08 + 1;
        /* fallthrough */
    case 2:
        if (pl->f184 != PS1_A(obj)) {
            break;
        }
        if (Stg_interactive_object_facing_test((u8 *)obj) & 0xFF) { /* a byte answer: without the mask, 28 differing lines, 1076 B (tools/formlint.py) */
            obj->f08 = obj->f08 + 1;
        } else {
            pl->f184 = 0;
        }
        break;
    case 3:
        if (Actor_end_check((u8 *)pl) != 0) {
            pl->kind = 3;
            pl->f09 = 0;
            pl->f448 = 0x30;
            PS1_SET_BYTE_QUAD(pl->f0C, pl->f0D, pl->f0E, pl->f0F, 0, 0, 0, 0);
            Pool_apply_flags(0x3FE, 1);
            obj->f00 |= 1;
            obj->f06 |= 1;
            obj->f08++; /* `++`: as `obj->f08 = obj->f08 + 1`, 11 differing lines (the loads of f00 and f06 come after the stores) */
        }
        break;
    case 4:
        obj->f08 = obj->f08 + 1;
        break;
    case 5:
        if (!(grp->f308 & 2)) {
            Actor_anim_select_yaw_pose((u8 *)obj, 1, 0);
            Sound_queue_command_at(0x103, &obj->pos);
        } else {
            obj->f08 = obj->f08 + 1;
        }
        obj->f08 = obj->f08 + 1;
        break;
    case 7:
        if (Stg_interactive_object_available(obj) & 0xFF) { /* a byte answer: without the mask, 23 differing lines, 1076 B (tools/formlint.py) */
            s8 v = obj->f0D; /* s8: as an s32, 36 differing lines, 1072 B (tools/formlint.py) */

            if (v == 0) {
                Player_post_request(PS1_A(&obj->pos), 2, 0, (s8)obj->f0E);
            } else if (v == 1) {
                Player_post_request(PS1_A(&obj->pos), 2, 0, 0);
            } else if (v & 0x80) {
                s32 amount = (((v & 0x7F) << 8) | obj->f0E) * 10; /* multiplied by 10 here and divided back at the call, as the original does (ruling FP5-Q1 (a), user 2026-12-01) */

                Moji_start_row_message(2, 1, amount / 10, 0);
                Sce_flag_set((s8)obj->f0C + 0x400);
            } else if ((s8)obj->f0E == -1) {
                Moji_start_row_message(2, 2, 0, 0);
            } else {
                s32 c = obj->f0C;

                if (c == 0x40 || c == 0x42) {
                    Player_post_request(PS1_A(&obj->pos), 2, 0, 0xC);
                } else {
                    Moji_start_row_message(2, 0, obj->f0E, 0);
                }
                Sce_flag_set((s8)obj->f0C + 0x400);
                pl->f448 = 0x35;
            }
        } else {
            Moji_start_row_message(2, 2, 0, 0);
        }
        obj->f08 = obj->f08 + 1;
        break;
    case 8:
        if (D_80098A58 & 0x08000000) {
            break;
        }
        if (!(grp->f308 & 2)) {
            Actor_anim_select_yaw_pose((u8 *)obj, 2, 0);
            Sound_queue_command_at(0x104, &obj->pos);
        } else {
            obj->f08 = obj->f08 + 1;
        }
        obj->f08 = obj->f08 + 1;
        break;
    case 6:
    case 9:
        if (obj->fA7 < 0) {
            obj->f08 = obj->f08 + 1;
        }
        func_80032488(obj);
        break;
    case 10:
        Pool_apply_flags(0x3FE, 2);
        Actor_work_clear((u8 *)pl);
        pl->f184 = 0;
        pl->f00 = pl->f00 | 2;
        grp->f308 &= 0xFFFD;
        obj->f08 = 1;
        break;
    }
    Hit_queue_test((u8 *)obj, 1, 0, 0);
    Nearobj_append_single((u8 *)&obj->pos, 0x28, 0, 0x8000, obj->f01, (u8 *)&grp->f320, 0x04000000, 0, 0x80); /* PS1-layout */
    STG_SET_HALF_PAIR(grp->f320.vx, grp->f320.vy, 0, 0);
}

typedef void StgU8Fn(u8 *);
extern u32 St00_interactive_object_handlers[];
/* The same function as st09's Stg_interactive_object_run (identical asm: tools/families.py). */
/* Updates f308 from the probe when active and dispatches the actor through
 * St00_interactive_object_handlers. Advances animation if fAC matches the saved selection, then
 * clears the status word at 0x320.
 * Slot 1 of the interactive object's two-entry table St00_actor_slot_handlers (slot 0 Stg_interactive_object_state): its per-frame run through the five-entry f08 table. */
void Stg_interactive_object_run(StgRec *rec) {
    u8 *sub;
    s32 flags;

    rec->prev_anim_id = rec->anim_id;
    sub = (u8 *)rec + 0x308; /* PS1-layout */
    rec->f15E = 0x4210;
    if (rec->f08 != 0) {
        if (Chase_step_toward_player((u8 *)rec + 0x328, (u8 *)rec) != 0) { /* PS1-layout */
            /* f308 is read in each arm: cached in a local the function differs (23 differing lines, 280 -> 272 B) */
            flags = rec->f308 | 1;
        } else {
            flags = rec->f308 & 0xFFFE;
        }
        rec->f308 = flags;
    }
    PS1_FN(StgU8Fn, St00_interactive_object_handlers[rec->f08])((u8 *)rec);
    if (rec->f08 == 0) {
        Hit_queue_test((u8 *)rec, 1, -1, 0x01000000);
    } else {
        Nearobj_append_single(sub + 8 /* PS1-layout */, *(s16 *)(sub + 0x16) /* PS1-layout */, 0, 0x8000, rec->f01, sub + 0x18 /* PS1-layout */, *(s32 *)(sub + 4) /* PS1-layout */, 0, 0);
    }
    if (rec->prev_anim_id == (u8)rec->anim_id) {
        func_80032488(rec);
    }
    *(u32 *)(sub + 0x18) = 0; /* PS1-layout */
}

extern u32 D_8008CE74;

/* A timed step handler on f09, the state byte its countdown: 0 calls Stg_interactive_object_setup and animation 0; 1 waits until Player_work f184 holds this
 * record and Stg_interactive_object_facing_test answers nonzero in its low byte (else clears f184); 3 starts text slot 4, animation 1 and sound 0x103, then 4 clears
 * f184 and sets the countdown to 1; 5 counts it down and at 0 sets f08 = 1, f09 = 0, the countdown 0x2D and f30C/f30E = 2/0x48C. Family
 * F164: st00 Stg_interactive_object_talk, st09 Stg_interactive_object_talk, st0e Stg_interactive_object_talk, st13 Stg_interactive_object_talk, st14 Stg_interactive_object_talk, st1a Stg_interactive_object_talk, st1d Stg_interactive_object_talk.
 * Slot 0 of the interactive object's f08 table St00_interactive_object_handlers: waits to be the player's selection, then shows text slot 4. */
void Stg_interactive_object_talk(u8 *obj) {
    StgRec *rec = (StgRec *)obj; /* the table passes the record as u8 * */
    PL_WORK *pl = (PL_WORK *)D_800B51B0;
    StgArea308 *group = (StgArea308 *)((u8 *)rec + 0x308); /* PS1-layout: D7 R1, the asm forms this address at the top (addiu a0,s0,0x308 in the delay slot before the switch) and stores the f30C/f30E pair through it in case 5, with no call between */

    switch (rec->f09) {
    case 0:
        Stg_interactive_object_setup(rec);
        Actor_anim_select_yaw_pose((u8 *)rec, 0, 0);
        rec->f09 = rec->f09 + 1;
        break;
    case 1:
        if (pl->f184 == PS1_A(rec)) {
            if (Stg_interactive_object_facing_test((u8 *)rec) & 0xFF) { /* the mask is the original's (andi 0xFF on the s32 answer): without it 11 lines differ, 348 B vs 352 B */
                rec->f09 = rec->f09 + 1;
            } else {
                pl->f184 = 0;
            }
        }
        break;
    case 2:
        rec->f09 = rec->f09 + 1;
        break;
    case 3:
        Moji_start_slot_message(4, D_8008CE74, -1);
        Actor_anim_select_yaw_pose((u8 *)rec, 1, 0);
        Sound_queue_command_at(0x103, &rec->pos);
        rec->f09 = rec->f09 + 1;
        /* fallthrough */
    case 4:
        pl->f184 = 0;
        rec->state = 1;
        rec->f09 = rec->f09 + 1;
        break;
    case 5:
        rec->state = rec->state - 1;
        if (rec->state == 0) { /* reread of the stored state: caching it in a u8 local gives 8 differing lines, 352 -> 348 B (formlint) */
            rec->f08 = 1;
            rec->f09 = 0;
            rec->state = 0x2D;
            PS1_SET_HALF_PAIR(group->f30C, group->f30E, 2, 0x48C);
        }
        break;
    }
}

void Stg_interactive_object_take_damage(StgRec *);
/* The same function as st09's Stg_interactive_object_countdown (identical asm: tools/families.py). */
/* Ticks the linked countdown and advances the actor state when it expires.
 * Calls Stg_interactive_object_take_damage to process damage.
 * Slot 1 of the interactive object's f08 table St00_interactive_object_handlers: ticks its countdown and steps on when it runs out; damage through Stg_interactive_object_take_damage. */
void Stg_interactive_object_countdown(u8 *obj) {
    StgRec *rec = (StgRec *)obj; /* the handler table calls it with a u8 * */
    /* u8 kept: widening `step` to s32/u32 gives 5 differing lines (112 -> 104 B) (formlint) */
    u8 step = rec->f09;
    /* u8 kept: widening `left` to s32/u32 gives 5 differing lines (112 -> 108 B) (formlint) */
    u8 left;

    switch (step) {
    case 0:
        rec->f09 = step + 1;
    case 1:
        left = rec->state - 1; /* the countdown byte (state) */
        rec->state = left;
        if (left == 0) {
            rec->f08 = 3;
            rec->f09 = 0;
        }
        break;
    }
    Stg_interactive_object_take_damage(rec);
}

s32 Stg_interactive_object_spawn_ahead(StgRec *);
/* The same function as st09's Stg_interactive_object_spawn_three (identical asm: tools/families.py). */
/* Waits for mask 0x01 of f308 before running the timed animation sequence.
 * Calls Stg_interactive_object_take_damage to process damage.
 * Slot 3 of the interactive object's five-entry f08 table St00_interactive_object_handlers (slot 0 Stg_interactive_object_talk, slot 1 Stg_interactive_object_countdown): once group flag 1 of +0x308 is set it tries a spawn (Stg_interactive_object_spawn_ahead) on each update until one succeeds (a failed allocation is retried on a later update); each success starts a four-update countdown in state before the next attempt, and after the third spawn's countdown it goes back to slot 1 with state 0x1E. */
void Stg_interactive_object_spawn_three(u8 *h) {
    StgRec *rec = (StgRec *)h; /* the table passes the record as u8 * */
    u16 *pad;

    pad = &rec->f308; /* the original forms this address before the switch (addiu a0,s0,0x308); reading rec->f308 in the case compiles lhu 0x308(s0) instead */
    switch (rec->f09) {
    case 0:
        if (*pad & 1) {
            rec->f09 += 1;
        }
        break;
    case 1:
    case 3:
    case 5:
        /* the & 0xFF mask is the original's (andi v0,v0,0xff after the call); without it 10 lines differ and the function shrinks from 220 to 216 bytes */
        if (Stg_interactive_object_spawn_ahead(rec) & 0xFF) {
            rec->state = 4;
            rec->f09 += 1;
        }
        break;
    case 2:
    case 4:
    case 6:
        rec->state -= 1;
        if (rec->state == 0) {
            rec->f09 += 1;
        }
        break;
    case 7:
        rec->f08 = 1;
        rec->f09 = 0;
        rec->state = 0x1E;
        break;
    }
    Stg_interactive_object_take_damage(rec);
}

/* The same function as st09's Stg_interactive_object_destroy (identical asm: tools/families.py). */
/* Tries to allocate and initialize a kind 5 effect using the position at 0x310.
 * On success calls Stage_pickup_drop_first and releases the actor through Pool_defer_class20_free.
 * Slot 4 of the interactive object's f08 table St00_interactive_object_handlers; Stg_interactive_object_take_damage selects it when f6E <= 0 after a hit. */
void Stg_interactive_object_destroy(u8 *h) {
    StgRec *rec = (StgRec *)h; /* the table passes the record as u8 * */
    StgFx *fx = (StgFx *)Pool_take_small_effect();

    if (fx != 0) {
        fx->kind = 5;
        fx->f2 = 0x80;
        fx->f3 = 0;
        fx->f38 = *(StgPos *)((u8 *)rec + 0x310); /* PS1-layout */
        Stage_pickup_drop_first(rec, &rec->pos);
        Pool_defer_class20_free((u8 *)rec);
    }
}

/* Calls Pool_defer_class20_free(record_bytes). */
void St00_defer_record_3C0_free_7384(u8 *record_bytes) {
    Pool_defer_class20_free(record_bytes);
}

s32 Sce_flag_test(u32 n);

/* Readiness test of a stage record: 1 when scene flag 0x400 + f0C is still clear and the
 * signed byte f0E is set (not -1), else 0. States 1 and 7 of Stg_interactive_object_state wait on it; they
 * test only the low byte. Written as an early return: a single `return a && b` form turns
 * into gcc's store-flag tail. */
s32 Stg_interactive_object_available(StgRec *obj) {
    if (Sce_flag_test(obj->f0C + 0x400) != 0 || (s8)obj->f0E == -1) {
        return 0;
    }
    return 1;
}

/* The check of Stg_interactive_object_state's state 2 (the player is bound to the record): copies the record's 8-byte point +0x180 to its +0xC4 and the player's position into the player's
 * word group at +0xC4, then asks Actor_probe_target_direction whether the player is blocked toward the record (the probe {2, 9, 4}): returns 1 (go on) when bit 0x10 of its answer is clear,
 * else 0 (the caller releases the player). */
s32 Actor_probe_target_direction(u8 *, u8 *, s16 *, s32 *);
/* Copies the position block at +0x180 of obj to +0xC4 of obj and the pos of D_800B51B0 to its fC4, calls Actor_probe_target_direction(obj, D_800B51B0, {2, 9, 4},
 * buffer); returns 0 when the result has bit 0x10 set, else 1. */
s32 Stg_interactive_object_facing_test(u8 *obj) {
    s32 res[4];
    s16 probe[3];

    *(StgPos *)(obj + 0xC4) = *(StgPos *)(obj + 0x180); /* PS1-layout */
    ((PL_WORK *)D_800B51B0)->fC4 = ((PL_WORK *)D_800B51B0)->pos;
    probe[0] = 2;
    probe[1] = 9;
    probe[2] = 4;
    if (Actor_probe_target_direction(obj, D_800B51B0, probe, res) & 0x10) {
        return 0;
    }
    return 1;
}

/* The same function as st09's Stg_interactive_object_take_damage (identical asm: tools/families.py). */
/* Reads the packed hit word and updates the actor's health and colour.
 * Sets the defeat state when f6E <= 0 after the hit.
 * Called each frame by Stg_interactive_object_countdown and Stg_interactive_object_spawn_three; at f6E <= 0 it selects slot 4 (Stg_interactive_object_destroy). */
void Stg_interactive_object_take_damage(StgRec *rec) {
    u32 amt;
    u32 w;

    w = *(u32 *)&rec->f320; /* vx and vy as one word */
    amt = w & (0x1000000 - 1); /* low 24 bits: the damage amount */
    if ((amt != 0) && (w & 0x38000000)) {
        rec->fB2 = rec->f6E;
        rec->f6E -= amt;
        rec->f30A = 0xA;
        if (rec->f6E <= 0) {
            rec->f08 = 4;
            rec->f09 = 0;
        }
        rec->f15E = 0x7FFF;
    }
}

/* The point an offset (x, y, z) from an object's origin lands on when the object is turned by `yaw` about Y (PS1-layout: a rotation matrix of the angle on the stack, the vector
 * (z, y, -x) rotated by it): an offset whose x is negative is mirrored first (x and z negated, the angle turned half a circle, 0x800). Stores the rotated vector (x, y, z, w)
 * in `out` and returns it.
 * Stg_interactive_object_setup turns its box corner by the heading f56 with it. */
StgPos *Stg_turn_offset_by_heading(StgPos *out, s32 yaw, s16 x, s16 y, s16 z) {
    SVECTOR v;
    StgPos r;
    MATRIX m;

    if (x < 0) {
        x = -x;
        z = -z;
        yaw += 0x800;
    }
    /* matching form: the matrix is initialised with word stores */
    *(s32 *)&m = 0x1000; /* PS1-layout */
    *(s32 *)((u8 *)&m + 0x4) = 0; /* PS1-layout */
    *(s32 *)((u8 *)&m + 0x8) = 0x1000; /* PS1-layout */
    *(s32 *)((u8 *)&m + 0xC) = 0; /* PS1-layout */
    *(s32 *)((u8 *)&m + 0x10) = 0x1000; /* PS1-layout */
    m.t[0] = 0;
    m.t[1] = 0;
    m.t[2] = 0;
    RotMatrixY(yaw, &m);
    v.vx = z;
    v.vy = y;
    v.vz = -x;
    ApplyMatrixSV(&m, &v, (SVECTOR *)&r);
    *out = r;
    return out;
}

/* Takes a record from Pool_take_class60_actor; if there is one it becomes a kind-3 effect at rec's position raised by 0x3C, with f64 from rec->f56.
 * Calls Actor_move_by_heading(rec, 0x6E, 0, 0) and Sound_queue_command_at(0xB2, &rec->pos) with rec's pos and fix restored from pos2 and fix2.
 * Returns whether a record was taken. The same function as st09's Stg_interactive_object_spawn_ahead (identical asm: tools/families.py).
 * Called by Stg_interactive_object_spawn_three (slot 3 of the interactive object's f08 table) once per spawn. */
s32 Stg_interactive_object_spawn_ahead(StgRec *rec) {
    StgRec *obj;
    StgMove *r;
    StgMove *m;

    obj = (StgRec *)Pool_take_class60_actor();
    if (obj != NULL) {
        m = (StgMove *)obj;
        r = (StgMove *)rec;
        obj->f00 = 3;
        obj->f02 = 6;
        obj->f03 = 0;
        Actor_move_by_heading((u8 *)rec, 0x6E, 0, 0);
        r->pos.y -= 0x3C;
        m->pos = r->pos;
        m->fix.x = (s32)((u32)m->pos.x << 0x10);
        m->fix.y = (s32)((u32)m->pos.y << 0x10);
        m->fix.z = (s32)((u32)m->pos.z << 0x10);
        *(u16 *)((u8 *)obj + 0x64) = rec->f56; /* PS1-layout: a u16 store, f64 is s16 */
        obj->f9C = 0x20;
        obj->fA0 = 0x10;
        r->pos = r->pos2;
        r->fix = r->fix2;
        Sound_queue_command_at(0xB2, &r->pos);
    }
    return obj != NULL;
}

typedef struct {
    u8 b[8];
} Bytes8; /* unaligned-capable 8-byte copy unit */
/* The sub-record at 0x4E0 and the two words after it, as Stg_two_child_actor_update keeps its address in a register (PS1-layout: the StgTabRec members, then the flags/link word
 * at 0x14 (0x4F4) and the word Nearobj_append_single reads and writes after it). */
typedef struct {
    s16 f00;        /* 0x00 */
    s16 f02;        /* 0x02 */
    s16 f04;        /* 0x04 */
    s16 f06;        /* 0x06 */
    s16 f08;        /* 0x08 */
    s16 f0A;        /* 0x0A */
    u8 posblk[8];   /* 0x0C, the position pair (StgTabRec f0C and f10) */
    u32 f14;        /* 0x14 */
    u32 f18;        /* 0x18 */
} StgTabLink;
PS1_LAYOUT(StgTabLink, 0x1C);
extern u32 St00_two_child_actor_handlers[];
void Actor_anim_unpack_pose(u8 *arg0);
void Actor_pose_build_yaw(u8 *arg0);
/* Per-frame update of the two-child actor (kind table D_8011A4A8): copies pos, fix and rot to their second copies, sets f15E
 * to 0x4210, seeds the tail halfword +0x4E2 with rand() and runs the mode St00_two_child_actor_handlers[f08]; then animates (Actor_anim_select_yaw_pose on an fAC
 * change or func_80032488 with tail mask 0x10, else Actor_anim_unpack_pose and Actor_pose_build_yaw), calls Shadow_queue_actor on f00 mask 0x02,
 * Nearobj_append_single at +0x4EC on f00 mask 0x01 with tail mask 0x08, and clears the link word +0x4F4. */
void Stg_two_child_actor_update(ObjHdr *h) {
    StgRec *rec = (StgRec *)h;
    StgMove *move = (StgMove *)rec;
    StgTabLink *tail;
    u8 anim; /* u8: widened to s32/u32 the function differs (2 differing lines) */

    rec->prev_anim_id = rec->anim_id;
    *(Bytes8 *)&move->pos2 = *(Bytes8 *)&move->pos;
    move->fix2 = move->fix;
    *(Bytes8 *)&move->rot2 = *(Bytes8 *)&move->rot;
    rec->f15E = 0x4210;
    tail = (StgTabLink *)((u8 *)rec + 0x4E0); /* PS1-layout: the sub-record and the words after it (0x4EC position, 0x4F4 flags/link) */
    tail->f02 = rand();
    PS1_FN(StgFn, St00_two_child_actor_handlers[rec->f08])(rec);
    if (tail->f00 & 0x10) {
        anim = rec->anim_id;
        if (rec->prev_anim_id != anim) {
            Actor_anim_select_yaw_pose((u8 *)rec, anim, 0);
        } else {
            func_80032488(rec);
        }
    } else {
        Actor_anim_unpack_pose((u8 *)rec);
        Actor_pose_build_yaw((u8 *)rec);
    }
    if (rec->f00 & 2) {
        Shadow_queue_actor((u8 *)rec, 0x100, 0x200, 0);
    }
    if ((rec->f00 & 1) && (tail->f00 & 8)) {
        *(Bytes8 *)((u8 *)tail + 0xC) = *(Bytes8 *)((u8 *)rec + 0x180); /* PS1-layout: the 8 bytes at 0x180 to 0x4EC */
        Nearobj_append_single((u8 *)tail + 0xC /* PS1-layout */, 0xD0, 0, 0x8000, rec->f01, (u8 *)tail + 0x14 /* PS1-layout */, (u16)tail->f08 | 0x04880008, 0x800000, 0);
    }
    tail->f14 = 0; /* the word at 0x4F4 */
}

typedef struct {
    u16 flags;      /* 0x00 */
    u8 pad2[2];
    s32 f4;         /* 0x04 */
    s32 f8;         /* 0x08 */
    u8 padC[8];
    s32 f14;        /* 0x14 */
    s32 f18;        /* 0x18 */
    u8 pad1C[0x18];
    u32 link34;     /* 0x34, address of a child object (a StgRec) */
    u32 link38;     /* 0x38, address of a child object (a StgRec) */
} Stg4E0Grp;
PS1_LAYOUT(Stg4E0Grp, 0x3C);

extern u32 Stage_class_40_kind_table;
extern u8 D_8011C0A4[];
void Hud_row_take(u8 *, s32, s32, s32, s32);

/* Init of the two-child actor: takes two type 0x25 child records (Pool_take_class60_actor) into its +0x4E0 group (on a failed
 * take it lets the first go: Pool_defer_class40_free, Pool_defer_class60_free), sets its flags, draw words, life and ground height; f03 nonzero
 * starts it in mode 1 with a HUD row (Hud_row_take), else mode 4 with f09 0xE. Also in st09. */
void Stg_two_child_actor_init(StgRec *obj) {
    Stg4E0Grp *grp = (Stg4E0Grp *)((u8 *)obj + 0x4E0); /* PS1-layout */
    u8 *child;
    s32 life;
    s32 height;

    child = Pool_take_class60_actor();
    grp->link34 = PS1_A(child);
    if (child != 0) {
        PS1_P(StgRec, grp->link34)->f00 = 0x25;
        PS1_P(StgRec, grp->link34)->f02 = 0xA;
        PS1_P(StgRec, grp->link34)->f03 = 0;
        PS1_P(StgRec, grp->link34)->f0C = obj->f01;
        PS1_P(StgRec, grp->link34)->f0D = 2;
        PS1_P(StgRec, grp->link34)->f0E = 0x40;
        PS1_P(StgRec, grp->link34)->f0F = 1;
    } else {
        Pool_defer_class40_free((u8 *)obj);
    }
    child = Pool_take_class60_actor();
    grp->link38 = PS1_A(child);
    if (child != 0) {
        /* NEEDED: the child is reached through the group's link word (PS1_P(..., grp->link38)) at each store; a local holding the pointer is 34 lines off and 28 B shorter (656 -> 628 B). */
        PS1_P(StgRec, grp->link38)->f00 = 0x25;
        PS1_P(StgRec, grp->link38)->f02 = 0xA;
        PS1_P(StgRec, grp->link38)->f03 = 1;
        PS1_P(StgRec, grp->link38)->f0C = obj->f01;
        PS1_P(StgRec, grp->link38)->f0D = 4;
        if (obj->f03 != 0) {
            PS1_P(StgRec, grp->link38)->f0E = 1;
        } else {
            PS1_P(StgRec, grp->link38)->f0E = 0;
        }
    } else {
        Pool_defer_class40_free((u8 *)obj);
        Pool_defer_class60_free(PS1_P(u8, grp->link34));
    }
    obj->rot_x = 0;
    obj->rot_z = 0;
    STG_SET_HALF_PAIR(obj->f64, obj->f66, 0, 0);
    obj->f00 |= 2;
    Table_lookup_entry_stage((u8 *)obj, 0);
    obj->scale_xy = 0x02000200;
    STG_SET_SCALEZ_COLOUR(obj, 0x200, 0);
    grp->flags = 0x1E;
    grp->f4 = 0;
    grp->f8 = 0;
    grp->f14 = 0;
    grp->f18 = 0;
    /* NEEDED: the table row is read again through obj->f02 / obj->f03 for the descriptor bytes +0xF and +8; caching obj->f02 in a local is 75 lines off (656 -> 648 B). */
    Chase_init((u8 *)grp + 0x24, PS1_P(u8, PS1_P(u32, Stage_class_40_kind_table)[obj->f02])[obj->f03 * 0x10 + 0xF], -0x60); /* PS1-layout */
    life = PS1_P(u8, PS1_P(u32, Stage_class_40_kind_table)[obj->f02])[obj->f03 * 0x10 + 8] << 5;
    obj->f78 = PS1_A(D_8011C0A4);
    obj->f10 = 0;
    obj->f6E = life;
    obj->fB0 = life;
    obj->fB2 = life;
    height = func_80048E6C((u8 *)obj);
    ((StgMove *)obj)->pos.y = height;
    ((StgMove *)obj)->fix.y = (u32)(s32)height << 16;
    if (obj->f03 != 0) {
        obj->f107 = -1;
        obj->f08 = 1;
        obj->f09 = 0;
        STG_SET_BYTE_PAIR(obj->state, obj->f0B, 0, 0);
        Actor_anim_select_yaw_pose((u8 *)obj, 0, 0);
        Hud_row_take((u8 *)obj, 0, 0, 0x51, 0x203050);
    } else {
        obj->f08 = 4;
        obj->f09 = 0xE;
        STG_SET_BYTE_PAIR(obj->state, obj->f0B, 0, 0);
        Actor_anim_select_yaw_pose((u8 *)obj, 1, 0);
    }
    obj->f15E = 0x4210;
}

s32 Stg_take_hit_mark_children(StgRec *);
extern u32 St00_two_child_actor_mode_handlers[];
void Hud_row_remove_object(void *);
/* Mode 1 step of the two-child actor (the HUD-row mode its init picks when f03 is nonzero): the same contact, hit and
 * f09 handler calls as Stg_two_child_actor_step; on the done flag a dead actor goes to f09 0 (in the opening ruin once:
 * scene flag 0x606 and Hud_row_remove_object), a live one follows its own f09 order. Also in st09. */
void Stg_two_child_actor_step_hud(StgRec *rec) {
    u16 *fl = (u16 *)rec->f4E0;
    s32 fv;

    if (Chase_step_toward_player((u8 *)rec + 0x504, (u8 *)rec) != 0) { /* PS1-layout */
        fl[0] |= 0x20;
    } else {
        fl[0] &= 0xFFDF;
    }
    if (fl[0] & 2) {
        Stg_take_hit_mark_children(rec);
    }
    PS1_FN(StgFn, St00_two_child_actor_mode_handlers[rec->f09])(rec);
    if (fl[0] & 1) {
        if (rec->f6E <= 0) {
            rec->f09 = 0;
            if (Game_stage[0] == STAGE_OPENING_RUIN) {
                fv = fl[0];
                if (!(fv & 0x40)) {
                    fl[0] = fv | 0x40;
                    Sce_flag_set(0x606);
                    Hud_row_remove_object((u8 *)rec);
                }
            }
        } else {
            s32 m = rec->f09;
            switch (m) {
            case 2:
                rec->f09 = 1;
                break;
            case 3:
                rec->f09 = rec->f0D;
                break;
            case 0:
            case 4:
                rec->f09 = 3;
                rec->f0D = 1;
                break;
            default:
                if (fl[0] & 0x20) {
                    rec->f09 = 1;
                } else {
                    rec->f09 = 0;
                }
                break;
            }
        }
        STG_SET_BYTE_PAIR(rec->state, rec->f0B, 0, 0);
        fl[0] &= 0xFFFE;
    }
    if (((StgTabRec *)fl)->f0A != 0) {
        ((StgTabRec *)fl)->f0A = ((StgTabRec *)fl)->f0A - 1;
    }
}

/* The sub-record at 0x4E0 as func_801101D4 steps it (PS1-layout, 0x40 bytes): a flag halfword, two countdowns (0x0A and 0x3C), the position pair at 0x0C and
 * the block at 0x14 whose first word Nearobj_append_single reads and clears. */
typedef struct {
    u16 f00;        /* 0x00 */
    u8 pad02[0x6];
    u16 f08;        /* 0x08 */
    s16 f0A;        /* 0x0A */
    u8 posblk[8];   /* 0x0C */
    u8 blk14[0x28]; /* 0x14, the word Nearobj_append_single reads and clears and the 4 bytes after it (it touches 8) */
    s16 f3C;        /* 0x3C */
    u8 pad3E[0x2];
} StgFlagTab;
PS1_LAYOUT(StgFlagTab, 0x40);
/* Mode 4 step of the two-child actor (no HUD row): contact flag (Chase_step_toward_player), Stg_take_hit_mark_children on group
 * flag 2, the f09 handler, then on the done flag the next f09 (f0D after 3 and 0xA, 5 when a hit-walk ends dead, else
 * 8); counts down its timers, pushes the player (Shadow_queue_actor) and registers its hit box (Nearobj_append_single). Also in st09. */
void Stg_two_child_actor_step(StgRec *rec) {
    StgFlagTab *t = (StgFlagTab *)((u8 *)rec + 0x4E0); /* PS1-layout: sub-record behind the record */

    if (Chase_step_toward_player((u8 *)rec + 0x504, (u8 *)rec) != 0) { /* PS1-layout */
        t->f00 |= 0x20;
    } else {
        t->f00 &= 0xFFDF;
    }
    if (t->f00 & 2) {
        Stg_take_hit_mark_children(rec);
    }
    PS1_FN(StgFn, St00_two_child_actor_mode_handlers[rec->f09])(rec); /* f09 is reread here, not cached in a local: a local changes 36 lines */
    if (t->f00 & 1) {
        switch (rec->f09) {
        case 3:
        case 10:
            rec->f09 = rec->f0D;
            break;
        case 4:
            if (rec->f6E <= 0) {
                rec->f09 = 5;
            } else {
                rec->f09 = 8;
            }
            break;
        default:
            rec->f09 = 8;
            break;
        }
        STG_SET_BYTE_PAIR(rec->state, rec->f0B, 0, 0);
        t->f00 &= 0xFFFE;
    }
    if (t->f0A != 0) {
        t->f0A = t->f0A - 1;
    }
    if (t->f3C != 0) {
        t->f3C = t->f3C - 1;
    }
    if (rec->f00 & 2) {
        Shadow_queue_actor((u8 *)rec, 0x100, 0x200, 0);
    }
    if ((rec->f00 & 1) && (t->f00 & 8)) {
        *(Bytes8 *)t->posblk = *(Bytes8 *)((u8 *)rec + 0x180); /* PS1-layout: the 8 bytes at 0x180 to 0x4EC */
        Nearobj_append_single(t->posblk, 0xD0, 0, 0x8000, rec->f01, t->blk14, t->f08 | 0x04880000, 0x800000, 0);
    }
    *(u32 *)t->blk14 = 0;
}

/* Entry 2 of the two-child actor's mode table: returns the actor (Pool_defer_class40_free) and its two linked child records
 * (Pool_defer_class60_free) to their pools. Also in st09. */
void Stg_two_child_actor_release(StgRec *rec) {
    Pool_defer_class40_free((u8 *)rec);
    Pool_defer_class60_free(PS1_P(u8, ((Stg4E0Grp *)((u8 *)rec + 0x4E0))->link34)); /* PS1-layout: the group's first child link (0x514), as Stg_two_child_actor_init sets and reads it */
    Pool_defer_class60_free(PS1_P(u8, ((Stg4E0Grp *)((u8 *)rec + 0x4E0))->link38)); /* PS1-layout: the second child link (0x518) */
}

/* Entry 0 of the two-child actor's f09 table: idle with animation 0 until its contact flag (group mask 0x20) or a hit
 * word (+0x4F4) is set, then it sets the done flag (group mask 1). Also in st09. */
void Stg_idle_until_contact_or_hit(StgRec *rec) {
    StgTabLink *t = (StgTabLink *)((u8 *)rec + 0x4E0); /* PS1-layout: the sub-record and the words after it */

    switch (rec->state) {
    case 0:
        rec->state = 1;
        rec->anim_id = 0;
        t->f08 = 0;
        /* fall through */
    case 1:
        if ((t->f00 & 0x20) || (t->f14 & PSX_TAG_ADDR_MASK) != 0) {
            t->f00 = t->f00 | 1;
        }
        break;
    }
}

typedef struct {
    u8 pad0[4];
    s16 cnt;
    s16 f6;
    s16 f8;
    u8 padA[0xA];
    u32 f14;
} Stg4E0;

/* Entry 1 of the two-child actor's f09 table: for up to 0x50 frames turns toward the player and walks to it on the ground
 * (footstep 0xC8); close, it picks f09 6 when the player is in its bearing window (else the turn, f09 3); on time-out f09 2
 * the same way; a height step or a wall sends it to f09 3 with f0D 1. Also in st09. */
void Stg_approach_player_step(StgRec *obj) {
    Stg4E0 *t = (Stg4E0 *)((u8 *)obj + 0x4E0); /* PS1-layout */
    PL_WORK *pl = (PL_WORK *)D_800B51B0;
    s32 hit;
    s32 h;
    s32 y;

    switch (obj->state) {
    case 0:
        obj->state = 1;
        obj->anim_id = 1;
        t->cnt = 0x50;
        t->f8 = 0;
        /* fall through */
    case 1:
        if ((u32)obj->f80 <= 0xC7FFF) {
            obj->anim_id = obj->prev_anim_id;
            if (Bearing_in_opposed_windows_vec((VECTOR *)((u8 *)obj + 0x1C /* PS1-layout */), obj->f56, 0x80, (VECTOR *)&pl->fix, (s32)pl->rot.y, 0x800) != 0) {
                obj->f09 = 6;
            } else {
                obj->f09 = 3;
                obj->f0D = 6;
            }
            STG_SET_BYTE_PAIR(obj->state, obj->f0B, 0, 0);
            return;
        }
        t->cnt--;
        if (t->cnt < 0) {
            if (Bearing_in_opposed_windows_vec((VECTOR *)((u8 *)obj + 0x1C /* PS1-layout */), obj->f56, 0x80, (VECTOR *)&pl->fix, (s32)pl->rot.y, 0x800) != 0) {
                obj->f09 = 2;
            } else {
                obj->f09 = 3;
                obj->f0D = 2;
            }
            STG_SET_BYTE_PAIR(obj->state, obj->f0B, 0, 0);
            t->f6 = 0x3C;
        }
        obj->f56 = (obj->f56 + Bearing_step_yaw((SVECTOR *)&obj->pos, (SVECTOR *)&pl->pos, obj->f56, 0x20)) & 0xFFF;
        Actor_move_by_heading((u8 *)obj, 0x100, 0, 0);
        hit = func_8004B414((u8 *)obj);
        if ((obj->fA4 & 3) == 0) {
            Sound_queue_command_at(0xC8, &obj->pos);
        }
        h = func_80048E6C((u8 *)obj);
        obj->pos.y = h;
        ((StgMove *)obj)->fix.y = (u32)(s32)h << 16;
        y = obj->pos.y;
        if (y - ((StgMove *)obj)->pos2.y >= 0 ? y - ((StgMove *)obj)->pos2.y >= 0x21 : ((StgMove *)obj)->pos2.y - y >= 0x21) {
            obj->f09 = 3;
            obj->f0D = 1;
            STG_SET_BYTE_PAIR(obj->state, obj->f0B, 0, 0);
            obj->anim_id = obj->prev_anim_id;
            ((StgMove *)obj)->pos = ((StgMove *)obj)->pos2;
            ((StgMove *)obj)->fix = ((StgMove *)obj)->fix2;
            return;
        }
        if (hit & 0xF00) {
            obj->f09 = 3;
            obj->f0D = 1;
            STG_SET_BYTE_PAIR(obj->state, obj->f0B, 0, 0);
            obj->anim_id = obj->prev_anim_id;
        }
        return;
    }
}

typedef struct {
    u8 pad00[8];
    u16 f08;
    u8 pad0A[0x32];
    s16 f3C;
} St00Patrol;
PS1_LAYOUT(St00Patrol, 0x3E);

extern s16 St00_arena_player_trigger_box[4];
extern s16 St00_arena_walker_bounds[4];
extern s16 St00_arena_player_bounds[4];

/* Entry 8 of the two-child actor's f09 table: walks forward on the ground (footstep 0xC8) inside its area; the player in
 * the trigger box sends it to f09 0xA (then 9), the player out of the arena to 0, a near player to 0xD and a far one to 0xC
 * (each through the turn, f09 3, when not in view); leaving its own area it steps back and goes to 0xB. Also in st09. */
void Stg_walk_in_arena(StgRec *rec) {
    St00Patrol *tail = (St00Patrol *)((u8 *)rec + 0x4E0); /* PS1-layout */
    PL_WORK *player = (PL_WORK *)D_800B51B0;
    s32 ground_y;
    u32 dist_x;
    u32 dist_z;

    switch (rec->state) {
    case 0:
        rec->state = 1;
        rec->anim_id = 1;
        tail->f08 = 0;
        /* fall through */
    case 1:
        dist_x = player->pos.x - St00_arena_player_trigger_box[0];
        dist_z = player->pos.z - St00_arena_player_trigger_box[1];
        if (dist_x < (u32)St00_arena_player_trigger_box[2] && dist_z < (u32)St00_arena_player_trigger_box[3]) {
            rec->f09 = 0xA;
            rec->f0D = 9;
            STG_SET_BYTE_PAIR(rec->state, rec->f0B, 0, 0);
            return;
        }
        dist_x = D_800B51C4[0] - St00_arena_player_bounds[0];
        dist_z = D_800B51C8[0] - St00_arena_player_bounds[1];
        if ((u32)St00_arena_player_bounds[2] < dist_x || (u32)St00_arena_player_bounds[3] < dist_z) {
            rec->f09 = 0;
            STG_SET_BYTE_PAIR(rec->state, rec->f0B, 0, 0);
            /* NEEDED: fAD is read again below; caching it in a local gives 688 B, 21 lines off against 692 B, 0 off */
            rec->anim_id = rec->prev_anim_id;
            return;
        }
        if ((u32)rec->f80 <= 0xC7FFF) {
            rec->anim_id = rec->prev_anim_id;
            if (Bearing_in_opposed_windows_vec((VECTOR *)((u8 *)rec + 0x1C /* PS1-layout */), rec->f56, 0x80, (VECTOR *)&player->fix, (s32)player->rot.y, 0x800) != 0) {
                rec->f09 = 0xD;
            } else {
                rec->f09 = 3;
                rec->f0D = 0xD;
            }
            STG_SET_BYTE_PAIR(rec->state, rec->f0B, 0, 0);
            return;
        }
        if (tail->f3C == 0 && (u32)rec->f80 > 0x200000) {
            if (Bearing_in_opposed_windows_vec((VECTOR *)((u8 *)rec + 0x1C /* PS1-layout */), rec->f56, 0x400, (VECTOR *)&player->fix, (s32)player->rot.y, 0x800) != 0) {
                rec->f09 = 0xC;
            } else {
                rec->f09 = 3;
                rec->f0D = 0xC;
            }
            STG_SET_BYTE_PAIR(rec->state, rec->f0B, 0, 0);
            return;
        }
        Actor_move_by_heading((u8 *)rec, 0x100, 0, 0);
        func_8004B414((u8 *)rec);
        if ((rec->fA4 & 3) == 0) {
            Sound_queue_command_at(0xC8, &rec->pos);
        }
        ground_y = func_80048E6C((u8 *)rec);
        rec->pos.y = ground_y;
        ((StgMove *)rec)->fix.y = (u32)(s32)ground_y << 16;
        dist_x = rec->pos.x - St00_arena_walker_bounds[0];
        dist_z = rec->pos.z - St00_arena_walker_bounds[1];
        if ((u32)St00_arena_walker_bounds[2] < dist_x || (u32)St00_arena_walker_bounds[3] < dist_z) {
            ((StgMove *)rec)->pos = ((StgMove *)rec)->pos2;
            ((StgMove *)rec)->fix = ((StgMove *)rec)->fix2;
            rec->f09 = 0xB;
            STG_SET_BYTE_PAIR(rec->state, rec->f0B, 0, 0);
        }
        return;
    }
}

s32 Bearing_in_windows_vec(VECTOR *, s32, s32, VECTOR *, s32, s32);
extern s16 St00_charge_effect_forward_offsets[3];

/* Entry 2 of the two-child actor's f09 table: with animation 2 it runs forward (0x200 a frame) on the ground until its
 * count runs out, a hit or the player is close (done flag); a height step or wall stops it (f09 3, f0D 2), the player in its
 * bearing window gives f0D 1; animation cue 1 throws three effects with sound 0xC2. Also in st09. */
void Stg_charge_forward(StgRec *obj) {
    Stg4E0 *t = (Stg4E0 *)((u8 *)obj + 0x4E0); /* PS1-layout */
    PL_WORK *pl = (PL_WORK *)D_800B51B0;
    StgFx *fx;
    s32 hit;
    s32 y;
    s32 h;
    s32 i;

    switch (obj->state) {
    case 0:
        obj->state = 1;
        obj->anim_id = 2;
        t->f8 = 0;
        t->cnt = t->f6;
        /* fall through */
    case 1:
        t->cnt--;
        if (t->cnt < 0 || (t->f14 & 0x02000000) || (u32)obj->f80 <= 0x47FFF) {
            *(u16 *)t |= 1;
            return;
        }
        Actor_move_by_heading((u8 *)obj, 0x200, 0, 0);
        hit = func_8004B414((u8 *)obj);
        h = func_80048E6C((u8 *)obj);
        obj->pos.y = h;
        ((StgMove *)obj)->fix.y = (u32)(s32)h << 16;
        y = obj->pos.y;
        if (y - ((StgMove *)obj)->pos2.y >= 0 ? y - ((StgMove *)obj)->pos2.y >= 0x21 : ((StgMove *)obj)->pos2.y - y >= 0x21) {
            obj->f09 = 3;
            obj->f0D = 2;
            STG_SET_BYTE_PAIR(obj->state, obj->f0B, 0, 0);
            obj->anim_id = obj->prev_anim_id;
            ((StgMove *)obj)->pos = ((StgMove *)obj)->pos2;
            ((StgMove *)obj)->fix = ((StgMove *)obj)->fix2;
            t->f6 = t->cnt;
            return;
        }
        if (hit & 0xF00) {
            obj->f09 = 3;
            obj->f0D = 2;
            STG_SET_BYTE_PAIR(obj->state, obj->f0B, 0, 0);
            obj->anim_id = obj->prev_anim_id;
            t->f6 = t->cnt;
            return;
        }
        if (Bearing_in_windows_vec((VECTOR *)&pl->fix, (s32)pl->rot.y, 0x800, (VECTOR *)((u8 *)obj + 0x1C /* PS1-layout */), obj->f56, 0x400) != 0) {
            obj->f09 = 3;
            obj->f0D = 1;
            STG_SET_BYTE_PAIR(obj->state, obj->f0B, 0, 0);
            obj->anim_id = obj->prev_anim_id;
            t->f6 = t->cnt;
            return;
        }
        if (obj->fA6 == 1) {
            for (i = 0; i < 3; i++) {
                fx = (StgFx *)Pool_take_small_effect();
                if (fx != NULL) {
                    fx->kind = 5;
                    fx->f2 = 0x80;
                    fx->f3 = 0x42;
                    Actor_move_by_heading((u8 *)obj, St00_charge_effect_forward_offsets[i], 0, 0);
                    fx->f38 = ((StgMove *)obj)->pos;
                    fx->f38.y = func_80048E6C((u8 *)obj);
                    ((StgMove *)obj)->pos = ((StgMove *)obj)->pos2;
                    ((StgMove *)obj)->fix = ((StgMove *)obj)->fix2;
                }
            }
            Camera_set_shake_from_distance(0x1E, 0x7D0, 0x1388, (s16 *)&((StgMove *)obj)->pos);
            Sound_queue_command_at(0xC2, &((StgMove *)obj)->pos);
        }
        return;
    }
}

/* The sub-record at 0x4E0 as func_80110CA0 steps it (PS1-layout, 0x44 bytes): a flag halfword, a frame countdown, a spare halfword, the index of the
 * current table entry and the address of the entry table (StgSeqEnt). */
typedef struct {
    u16 f00;        /* 0x00 */
    u8 pad02[0x2];
    u16 f04;        /* 0x04 */
    u8 pad06[0x2];
    s16 f08;        /* 0x08 */
    u8 pad0A[0x34];
    s16 f3E;        /* 0x3E */
    u32 f40;        /* 0x40, address of a StgSeqEnt table (PS1_P) */
} StgSeqTab;
PS1_LAYOUT(StgSeqTab, 0x44);
/* One 12-byte entry of that table: a heading step and the box (origin and extent) the record must stay in. */
typedef struct {
    u16 f00;        /* 0x00 */
    u8 pad02[0x2];
    s16 f04;        /* 0x04 */
    s16 f06;        /* 0x06 */
    s16 f08;        /* 0x08 */
    s16 f0A;        /* 0x0A */
} StgSeqEnt;
PS1_LAYOUT(StgSeqEnt, 0xC);
extern u8 St00_four_point_route_high_heading[];
extern u8 St00_four_point_route_low_heading[];
extern s16 St00_four_point_route_effect_offsets[3];
/* Entry 9 of the two-child actor's f09 table: walks a four-point route (one of two tables by its heading), turning in
 * each point's rectangle for 0x20 frames and walking on the ground between them; animation cues throw kind 5 effects with
 * sound 0xC2. Sets the done flag after the last point. Also in st09. */
void Stg_follow_four_point_route(StgRec *rec) {
    StgSeqTab *t;
    StgSeqEnt *e;
    StgFx *fx;
    s32 i;
    s16 y; /* narrow: the result is stored to pos.y and shifted from the same register */
    u32 dx; /* both differences are taken before the test: the second subtraction then fills the branch delay slot */
    u32 dz;

    t = (StgSeqTab *)((u8 *)rec + 0x4E0); /* PS1-layout: sub-record behind the record */
    switch (rec->state) {
    case 0:
        rec->state = 1;
        rec->anim_id = 2;
        t->f04 = 0x20;
        t->f08 = 0;
        t->f3E = 0;
        t->f00 &= 0xFFFB;
        if (rec->f56 >= 0x801) {
            t->f40 = PS1_A(St00_four_point_route_high_heading);
        } else {
            t->f40 = PS1_A(St00_four_point_route_low_heading);
        }
        /* fall through */
    case 1:
        e = PS1_P(StgSeqEnt, t->f3E * 0xC + t->f40); /* index scaled first, then the base, as the original adds them */
        dx = ((StgMove *)rec)->pos.x - e->f04;
        dz = ((StgMove *)rec)->pos.z - e->f06;
        if (dx < (u32)e->f08 && dz < (u32)e->f0A) {
            t->f04 = t->f04 - 1;
            if ((s16)t->f04 < 0) {
                t->f04 = 0x20;
                t->f3E = t->f3E + 1;
                if (t->f3E >= 4) {
                    rec->state = 2;
                    rec->anim_id = 2;
                    t->f04 = 0x20;
                    goto step_fall;
                }
            } else {
                rec->anim_id = 3;
                rec->f56 = (rec->f56 + PS1_P(StgSeqEnt, t->f3E * 0xC + t->f40)->f00) & 0xFFF;
                return;
            }
        } else {
            rec->anim_id = 2;
            Actor_move_by_heading((u8 *)rec, 0x200, 0, 0);
            func_8004B414((u8 *)rec);
            y = func_80048E6C((u8 *)rec);
            ((StgMove *)rec)->pos.y = y;
            rec->f20 = (u32)y << 16;
        }
        if (rec->fA6 & 1) {
            for (i = 0; i < 3; i++) {
                fx = (StgFx *)Pool_take_small_effect();
                if (fx != NULL) {
                    fx->kind = 5;
                    fx->f2 = 0x80;
                    fx->f3 = 0x42;
                    fx->f0D = 2;
                    Actor_move_by_heading((u8 *)rec, St00_four_point_route_effect_offsets[i], 0, 0);
                    fx->f38 = ((StgMove *)rec)->pos;
                    fx->f38.y = func_80048E6C((u8 *)rec);
                    ((StgMove *)rec)->pos = ((StgMove *)rec)->pos2;
                    ((StgMove *)rec)->fix = ((StgMove *)rec)->fix2;
                }
            }
            Camera_set_shake_from_distance(0x1E, 0x7D0, 0x1388, (s16 *)&((StgMove *)rec)->pos);
            Sound_queue_command_at(0xC2, &((StgMove *)rec)->pos);
        }
        break;
    case 2:
step_fall:
        Actor_move_by_heading((u8 *)rec, 0x200, 0, 0);
        func_8004B414((u8 *)rec);
        y = func_80048E6C((u8 *)rec);
        ((StgMove *)rec)->pos.y = y;
        rec->f20 = (u32)y << 16;
        if (rec->fA6 & 1) {
            for (i = 0; i < 3; i++) {
                fx = (StgFx *)Pool_take_small_effect();
                if (fx != NULL) {
                    fx->kind = 5;
                    fx->f2 = 0x80;
                    fx->f3 = 0x42;
                    fx->f0D = 2;
                    Actor_move_by_heading((u8 *)rec, St00_four_point_route_effect_offsets[i], 0, 0);
                    fx->f38 = ((StgMove *)rec)->pos;
                    ((StgMove *)rec)->pos = ((StgMove *)rec)->pos2;
                    ((StgMove *)rec)->fix = ((StgMove *)rec)->fix2;
                }
            }
            Camera_set_shake_from_distance(0x1E, 0x7D0, 0x1388, (s16 *)&((StgMove *)rec)->pos);
            Sound_queue_command_at(0xC2, &((StgMove *)rec)->pos);
        }
        t->f04 = t->f04 - 1;
        if ((s16)t->f04 < 0) {
            t->f00 |= 5;
        }
        break;
    }
}

/* Turn state at the actor's +0x4E0. */
typedef struct {
    u16 flags, f02, countdown, f06, f08;
} St00TurnState;
PS1_LAYOUT(St00TurnState, 10);

/* Turns toward the player over 12 frames (a step of one twelfth of the first bearing, Bearing_step_yaw) with animation 3
 * and sound 0xC8 on frames with fA4 mask 1; sets group flag 1 when the count runs out. Also in st09. */
void Stg_timed_turn_to_player(StgRec *rec) {
    St00TurnState *turnState = (St00TurnState *)rec->f4E0;
    PL_WORK *pl = (PL_WORK *)D_800B51B0;
    s16 turn; /* NEEDED: s32 is 8 lines off, 296 vs 304 bytes; asm sign-extends the quotient with sll/sra. */

    switch (rec->state) {
    case 0:
        rec->state = 1;
        rec->anim_id = 3;
        turn = Bearing_step_yaw((SVECTOR *)&rec->pos, (SVECTOR *)&pl->pos, rec->f56, 0x800) / 12;
        turnState->countdown = 12;
        turnState->f08 = 0;
        rec->f66 = turn < 0 ? -turn : turn;
        /* fall through */
    case 1:
        turnState->countdown--;
        if ((s16)turnState->countdown <= 0)
            turnState->flags |= 1;
        turn = Bearing_step_yaw((SVECTOR *)&rec->pos, (SVECTOR *)&pl->pos, rec->f56, rec->f66);
        rec->f56 = ((u32)rec->f56 + (u32)turn) & 0xFFF;
        if (rec->fA4 & 1)
            Sound_queue_command_at(0xC8, &rec->pos);
        break;
    }
}

extern u16 St00_turn_to_midpoint_alternate_box[4];
extern u16 St00_turn_to_midpoint_near_box[4];
/* The same function as st09's Stg_turn_to_box_midpoint (identical asm: tools/families.py). */
/* Chooses a box midpoint using player position and actor facing.
 * Steps the actor's yaw and sets mask 0x01 of the linked flags on completion. */
void Stg_turn_to_box_midpoint(StgRec *rec) {
    St00TurnState *turnState = (St00TurnState *)rec->f4E0;
    PL_WORK *pl = (PL_WORK *)D_800B51B0; /* held in a register across the switch, as the original does */
    SVECTOR goal;

    switch (rec->state) {
    case 0:
        rec->state = 1;
        rec->anim_id = 3;
        if (rec->f56 > 0x800) {
            if (Bearing_in_opposed_windows_vec((VECTOR *)((u8 *)rec + 0x1C /* PS1-layout */), rec->f56, 0x400, (VECTOR *)&pl->fix, (s32)pl->rot.y, 0x800) == 0) {
                goal.vy = 0;
                goal.vx = St00_turn_to_midpoint_alternate_box[0] + ((s16)St00_turn_to_midpoint_alternate_box[2] >> 1);
                goal.vz = St00_turn_to_midpoint_alternate_box[1] + ((s16)St00_turn_to_midpoint_alternate_box[3] >> 1);
            } else {
                goto near_box; /* both branches reach one shared copy of the near-box code */
            }
        } else if (Bearing_in_opposed_windows_vec((VECTOR *)((u8 *)rec + 0x1C /* PS1-layout */), rec->f56, 0x400, (VECTOR *)&pl->fix, (s32)pl->rot.y, 0x800) != 0) {
            goal.vy = 0;
            goal.vx = St00_turn_to_midpoint_alternate_box[0] + ((s16)St00_turn_to_midpoint_alternate_box[2] >> 1);
            goal.vz = St00_turn_to_midpoint_alternate_box[1] + ((s16)St00_turn_to_midpoint_alternate_box[3] >> 1);
        } else {
near_box:
            goal.vy = 0;
            goal.vx = St00_turn_to_midpoint_near_box[0] + ((s16)St00_turn_to_midpoint_near_box[2] >> 1);
            goal.vz = St00_turn_to_midpoint_near_box[1] + ((s16)St00_turn_to_midpoint_near_box[3] >> 1);
        }
        rec->f66 = Bearing_step_yaw((SVECTOR *)&rec->pos, &goal, rec->f56, 0x800) / 12;
        turnState->countdown = 0xC;
        turnState->f08 = 0;
        /* fallthrough */
    case 1:
        rec->f56 = (rec->f56 + rec->f66) & 0xFFF;
        if (rec->fA4 & 1) {
            Sound_queue_command_at(0xC8, &rec->pos);
        }
        turnState->countdown--;
        if ((s16)turnState->countdown <= 0) {
            if (rec->f56 > 0x800) {
                rec->f56 = 0xC00;
            } else {
                rec->f56 = 0x400;
            }
            turnState->flags |= 1;
        }
        return;
    }
}

/* Spins (f56 + 0x80 a frame) for 0x10 frames with animation 3 and sound 0xC8 on frames with fA4 mask 1; sets group
 * flag 1 at the end. Also in st09. */
void Stg_timed_spin(StgRec *rec) {
    StgTabRec *t = (StgTabRec *)rec->f4E0; /* f00, f04 and f08 only: inside the record's own 0x14-byte f4E0 */

    switch (rec->state) {
    case 0:
        rec->state = 1;
        rec->anim_id = 3;
        t->f04 = 0x10;
        t->f08 = 0;
        /* fall through */
    case 1:
        rec->f56 = (rec->f56 + 0x80) & 0xFFF;
        if (rec->fA4 & 1) {
            Sound_queue_command_at(0xC8, &rec->pos);
        }
        /* t->f04 is reread for the test: cached in a local it gives 4 differing lines, 184 -> 180 B (formlint) */
        t->f04 = t->f04 - 1;
        if (t->f04 <= 0) {
            t->f00 = t->f00 | 1;
        }
        break;
    }
}

/* Walks forward (Actor_move_by_heading with f44 * 8) for 0x1C frames with animation 4, setting the ground height each frame
 * (func_80048E6C); a step of more than 0x20 up or down puts back the previous position. Sets group flags 5 at the end.
 * Also in st09. */
void Stg_timed_ground_walk(StgRec *rec) {
    St00TurnState *turnState = (St00TurnState *)rec->f4E0;
    s32 v;
    s32 d;

    switch (rec->state) {
    case 0:
        rec->state = 1;
        rec->anim_id = 4;
        rec->vel_x = 0;
        turnState->countdown = 0x1C;
        turnState->f08 = 0;
        turnState->flags &= 0xFFFB;
        /* fallthrough */
    case 1:
        turnState->countdown--;
        if ((s16)turnState->countdown <= 0) {
            turnState->flags |= 5;
        }
        Actor_move_by_heading((u8 *)rec, (s32)((u32)(s32)rec->vel_x << 3), 0, 0);
        func_8004B414((u8 *)rec);
        v = func_80048E6C((u8 *)rec);
        ((StgMove *)rec)->pos.y = v;
        ((StgMove *)rec)->fix.y = (s32)((u32)v << 0x10);
        d = ((StgMove *)rec)->pos.y - ((StgMove *)rec)->pos2.y;
        if (d >= 0) {
            if (d < 0x21) {
                return;
            }
            /* the copy is written in both arms (a shared tail or a goto does not match) */
            ((StgMove *)rec)->pos = ((StgMove *)rec)->pos2;
            ((StgMove *)rec)->fix = ((StgMove *)rec)->fix2;
            return;
        }
        if (((StgMove *)rec)->pos2.y - ((StgMove *)rec)->pos.y >= 0x21) {
            ((StgMove *)rec)->pos = ((StgMove *)rec)->pos2;
            ((StgMove *)rec)->fix = ((StgMove *)rec)->fix2;
        }
        return;
    }
}

/* The sub-record at 0x4E0 of the record func_80111B08 steps (PS1-layout: only the fields seen): a flag halfword, a frame countdown, a spare halfword
 * and the addresses of two linked objects (StgRec). */
typedef struct {
    u16 f00;        /* 0x00 */
    u8 pad02[0x2];
    u16 f04;        /* 0x04 */
    u8 pad06[0x2];
    s16 f08;        /* 0x08 */
    s16 f0A;        /* 0x0A */
    u8 pad0C[0x8];
    u32 f14;        /* 0x14, the hit word (0x4F4): low 24 bits the damage, bits 27-28 hit flags */
    u8 pad18[0x1C];
    u32 f34;        /* 0x34, address of an object (a StgRec) */
    u32 f38;        /* 0x38, address of an object (a StgRec) */
    u8 pad3C[0x4];  /* 0x3C, the group goes on (Stg_cue_children_then_midpoint stores a halfword at 0x3C) */
} StgSeq4E0;
PS1_LAYOUT(StgSeq4E0, 0x40);
extern u16 St00_defeat_burst_yaw_offsets[];
/* Defeat state (entry 5 of its kind's f09 table) of an actor with two linked child records (+0x4E0 group, +0x34/+0x38):
 * kind 5 bursts at its f180 points every fourth frame, then it sinks while turning until the ground hit (func_8004B414),
 * stops the children and bursts again; once both children report done (f0E mask 1) it releases itself and them
 * (Hud_row_remove_object, Pool_defer_class40_free, Pool_defer_class60_free) and drops a pickup row (Stage_pickup_drop_row). Also in st09. */
void Stg_defeat_bursts_sink_release(StgRec *actor) {
    StgSeq4E0 *seq;
    StgFx *effect;
    StgPos saved_pos;
    StgPos32 saved_fix;
    PL_WORK *player;
    StgRec *linked;
    s16 i; /* s16 needed: s32 is 96 differing lines, 1208 -> 1188 B; asm: `sll v0,s2,16; sra v0,v0,16` narrows the counter (s2/v0) that an addiu steps */
    u32 frames;
    u16 step; /* u16 needed: u32 or s32 is 2 differing lines */

    seq = (StgSeq4E0 *)((u8 *)actor + 0x4E0); /* PS1-layout: sub-record behind the record */
    player = (PL_WORK *)D_800B51B0;
    switch (actor->state) {
    case 0:
        actor->state = 1;
        actor->f0B = 0;
        seq->f04 = 0x12;
    case 1:
        frames = seq->f04 - 1;
        seq->f04 = frames;
        if ((s16)frames < 0) { /* (s16) kept: without it 22 differing lines, 1208 -> 1164 B */
            actor->state = 2;
            actor->anim_id = 4;
            actor->prev_anim_id = 0xFF;
            seq->f04 = 4;
            goto case2;
        }
        if ((frames & 3) == 0) {
            effect = (StgFx *)Pool_take_small_effect();
            if (effect != NULL) {
                effect->kind = 5;
                effect->f2 = 0x80;
                effect->f3 = 0x40;
                saved_pos = actor->pos;
                saved_fix = ((StgMove *)actor)->fix;
                actor->f56 = (actor->f56 + St00_defeat_burst_yaw_offsets[actor->f0B]) & 0xFFF;
                actor->pos = *(StgPos *)&actor->f180[actor->f0B];
                Actor_move_by_heading((u8 *)actor, 0xB40, 0, 0);
                effect->f38 = actor->pos;
                actor->pos = saved_pos;
                ((StgMove *)actor)->fix = saved_fix;
                actor->f56 = (actor->f56 - St00_defeat_burst_yaw_offsets[actor->f0B]) & 0xFFF;
            }
            actor->f0B = actor->f0B + 1;
        }
        break;
    case 2:
    case2:
        seq->f04 = seq->f04 - 1;
        if ((s16)seq->f04 >= 0) { /* (s16) kept: without it 29 differing lines, 1208 -> 1132 B */
            break;
        }
        actor->state = 3;
        actor->vel_y = 0;
        actor->accel_y = 4;
        for (i = 6; i < 12; i++) {
            *(s8 *)((u8 *)actor + ((u32)(s32)i << 2) + 0xFB) = -1; /* PS1-layout: the top byte of the word at 0xF8 + 4 * i */
        }
    case 3:
        Actor_move_by_heading((u8 *)actor, 0, actor->vel_y * 16, 0); /* f46 is read twice, not cached: a local changes 43 lines, 1208 -> 1204 B */
        step = actor->vel_y;
        step = step + actor->accel_y;
        actor->vel_y = step;
        actor->f20 = (u32)(*(u16 *)&actor->pos.y = actor->pos.y - 0x46) << 16; /* the stored halfword, shifted up: the original shifts the register it stored */
        if (func_8004B414((u8 *)actor) & 0x1000) {
            actor->f00 &= 0xFD;
            i = Bearing_in_windows_vec((VECTOR *)&player->fix, (s32)player->rot.y, 0x800, (VECTOR *)&((StgMove *)actor)->fix, actor->f56, 0x400);
            linked = PS1_P(StgRec, seq->f34);
            if (!(linked->f0E & 1)) { /* linked->f0E is read four times, not cached: a local changes 6 lines, 1208 -> 1196 B */
                linked->f09 = ((linked->f0E & 0x10) || i != 0) ? 2 : 1;
            }
            linked = PS1_P(StgRec, seq->f38);
            if (!(linked->f0E & 1)) {
                linked->f09 = ((linked->f0E & 0x10) || i != 0) ? 2 : 1;
            }
            ((StgStateHw *)PS1_P(StgRec, seq->f34))->state_f0B = 0;
            ((StgStateHw *)PS1_P(StgRec, seq->f38))->state_f0B = 0;
            for (i = 0; i < 6; i++) {
                effect = (StgFx *)Pool_take_small_effect();
                if (effect == NULL) {
                    break;
                }
                effect->kind = 5;
                effect->f2 = 0x80;
                effect->f3 = 0x40;
                effect->f38 = *(StgPos *)&actor->f180[i];
                *(s8 *)((u8 *)actor + ((u32)(s32)i << 2) + 0xFB) = -1; /* PS1-layout */
            }
            actor->state = 4;
        }
        actor->f20 = (u32)(*(u16 *)&actor->pos.y = actor->pos.y + 0x46) << 16;
        break;
    case 4:
        if ((PS1_P(StgRec, seq->f34)->f0E & 1) && (PS1_P(StgRec, seq->f38)->f0E & 1)) {
            Hud_row_remove_object((u8 *)actor);
            Pool_defer_class40_free((u8 *)actor);
            Pool_defer_class60_free((u8 *)PS1_P(StgRec, seq->f34));
            Pool_defer_class60_free((u8 *)PS1_P(StgRec, seq->f38));
            Stage_pickup_drop_row(actor, &actor->f180[0], actor->f03);
        }
        break;
    }
}

extern s16 St00_ground_slam_child_effect_offsets[3];
/* Entry 6 of the two-child actor's f09 table: a wind-up (animation 0xB, sound 0xBF) that cues both children (f09 3),
 * then the slam: kind 5 effects at points ahead of it, a distance-scaled shake (Camera_set_shake_from_distance) and sound 0xC1, and a
 * timed recovery before the done flag. Also in st09. */
void Stg_ground_slam_with_children(StgRec *rec) {
    StgSeq4E0 *t;
    StgFx *fx;
    s32 i;

    t = (StgSeq4E0 *)((u8 *)rec + 0x4E0); /* PS1-layout: sub-record behind the record */
    switch (rec->state) {
    case 0:
        rec->state = 1;
        rec->anim_id = 0xB;
        t->f04 = 0xD;
        t->f08 = 0;
        Sound_queue_command_at(0xBF, &rec->pos);
        /* fallthrough */
    case 1:
        t->f04 = t->f04 - 1;
        if ((s16)t->f04 >= 0) {
            break;
        }
        rec->state = 2;
        t->f04 = 0xA;
        PS1_P(StgRec, t->f34)->f09 = 3;
        PS1_P(StgRec, t->f38)->f09 = 3;
        ((StgStateHw *)PS1_P(StgRec, t->f34))->state_f0B = 0;
        ((StgStateHw *)PS1_P(StgRec, t->f38))->state_f0B = 0;
        /* fallthrough */
    case 2:
        t->f04 = t->f04 - 1;
        if ((s16)t->f04 >= 0) {
            break;
        }
        rec->state = 3;
        rec->anim_id = rec->anim_id + 1;
        t->f04 = 0x14;
        Sound_queue_command_at(0xC0, &rec->pos);
        /* fallthrough */
    case 3:
        t->f04 = t->f04 - 1;
        if ((s16)t->f04 < 0) {
            rec->state = 4;
            t->f04 = 0xA;
            goto count_pause;
        }
        if ((s16)t->f04 == 3) {
            for (i = 0; i < 3; i++) {
                fx = (StgFx *)Pool_take_small_effect();
                if (fx != NULL) {
                    fx->kind = 5;
                    fx->f2 = 0x80;
                    fx->f3 = 0x42;
                    Actor_move_by_heading((u8 *)rec, St00_ground_slam_child_effect_offsets[i], 0, 0);
                    fx->f38 = ((StgMove *)rec)->pos;
                    ((StgMove *)rec)->pos = ((StgMove *)rec)->pos2;
                    ((StgMove *)rec)->fix = ((StgMove *)rec)->fix2;
                }
            }
            Camera_set_shake_from_distance(0x1E, 0x7D0, 0x1388, (s16 *)&rec->pos);
            Sound_queue_command_at(0xC1, &rec->pos);
        }
        break;
    case 4:
    count_pause: /* case 4, also entered from case 3 once its countdown runs out */
        t->f04 = t->f04 - 1;
        if ((s16)t->f04 >= 0) {
            break;
        }
        rec->state = 5;
        rec->anim_id = rec->anim_id + 1;
        t->f04 = 0xF;
        /* fallthrough */
    case 5:
        t->f04 = t->f04 - 1;
        if ((s16)t->f04 < 0) {
            t->f00 = t->f00 | 1;
        }
        break;
    }
}

extern s16 St00_ground_slam_midpoint_effect_offsets[3];
/* Entry 13 of the two-child actor's f09 table: the slam of Stg_ground_slam_with_children (effects with f0D 2, its own
 * offset table); at the end a close player gets another slam (f09 3, then 0xD), otherwise it goes to
 * Stg_turn_to_box_midpoint (f09 0xA, f0D 8). Also in st09. */
void Stg_ground_slam_then_midpoint(StgRec *rec) {
    StgSeq4E0 *t;
    StgFx *fx;
    s32 i;
    s32 prev;

    t = (StgSeq4E0 *)((u8 *)rec + 0x4E0); /* PS1-layout: sub-record behind the record */
    switch (rec->state) {
    case 0:
        rec->state = 1;
        rec->anim_id = 0xB;
        t->f04 = 0xD;
        t->f08 = 0;
        Sound_queue_command_at(0xBF, &rec->pos);
        /* fallthrough */
    case 1:
        t->f04 = t->f04 - 1;
        if ((s16)t->f04 >= 0) {
            break;
        }
        rec->state = 2;
        t->f04 = 0xA;
        PS1_P(StgRec, t->f34)->f09 = 3;
        PS1_P(StgRec, t->f38)->f09 = 3;
        ((StgStateHw *)PS1_P(StgRec, t->f34))->state_f0B = 0;
        ((StgStateHw *)PS1_P(StgRec, t->f38))->state_f0B = 0;
        /* fallthrough */
    case 2:
        t->f04 = t->f04 - 1;
        if ((s16)t->f04 >= 0) {
            break;
        }
        rec->state = 3;
        rec->anim_id = rec->anim_id + 1;
        t->f04 = 0x14;
        Sound_queue_command_at(0xC0, &rec->pos);
        /* fallthrough */
    case 3:
        t->f04 = t->f04 - 1;
        if ((s16)t->f04 < 0) {
            rec->state = 4;
            t->f04 = 0xA;
            goto count_pause;
        }
        if ((s16)t->f04 == 3) {
            for (i = 0; i < 3; i++) {
                fx = (StgFx *)Pool_take_small_effect();
                if (fx != NULL) {
                    fx->kind = 5;
                    fx->f2 = 0x80;
                    fx->f3 = 0x42;
                    fx->f0D = 2;
                    Actor_move_by_heading((u8 *)rec, St00_ground_slam_midpoint_effect_offsets[i], 0, 0);
                    fx->f38 = ((StgMove *)rec)->pos;
                    ((StgMove *)rec)->pos = ((StgMove *)rec)->pos2;
                    ((StgMove *)rec)->fix = ((StgMove *)rec)->fix2;
                }
            }
            Camera_set_shake_from_distance(0x1E, 0x7D0, 0x1388, (s16 *)&rec->pos);
            Sound_queue_command_at(0xC1, &rec->pos);
        }
        break;
    case 4:
    count_pause: /* case 4, also entered from case 3 once its countdown runs out */
        t->f04 = t->f04 - 1;
        if ((s16)t->f04 >= 0) {
            break;
        }
        rec->state = 5;
        rec->anim_id = rec->anim_id + 1;
        t->f04 = 0xF;
        /* fallthrough */
    case 5:
        t->f04 = t->f04 - 1;
        if ((s16)t->f04 < 0) {
            if ((u32)rec->f80 <= 0xC7FFF) {
                prev = rec->prev_anim_id; /* read in each arm, as the original loads it before the stores */
                rec->f09 = 3;
                rec->f0D = 0xD;
            } else {
                prev = rec->prev_anim_id;
                rec->f09 = 0xA;
                rec->f0D = 8;
            }
            ((StgStateHw *)rec)->state_f0B = 0;
            rec->anim_id = prev;
        }
        break;
    }
}

/* Entry 7 of the two-child actor's f09 table: animation 6 and sound 0xC3, then a countdown that cues both children (their
 * f09 4, sound 0xC4) unless the player leaves its window; it waits for the children's flags (4, then 2) and ends in f09 2
 * or 3 by the player's bearing. Also in st09. */
void Stg_cue_children_and_wait(StgRec *obj) {
    StgSeq4E0 *g = (StgSeq4E0 *)((u8 *)obj + 0x4E0); /* PS1-layout: sub-record behind the record */
    PL_WORK *pl = (PL_WORK *)D_800B51B0;
    u32 t;

    switch (obj->state) {
    case 0:
        obj->state = 1;
        obj->anim_id = 6;
        g->f04 = 0x32;
        *(u16 *)((u8 *)g + 8) = 0; /* PS1-layout */
        g->f00 &= 0xFFFB;
        Sound_queue_command_at(0xC3, &obj->pos);
    case 1:
        t = g->f04 - 1;
        g->f04 = t;
        if ((s32)((u32)t << 16) < 0) {
            obj->state = 2;
            obj->anim_id = obj->anim_id + 1;
            g->f04 = 0x14;
        } else {
            if (Bearing_in_opposed_windows_vec((VECTOR *)((u8 *)obj + 0x1C /* PS1-layout */), obj->f56, 0x100, (VECTOR *)&pl->fix, (s32)pl->rot.y, 0x800) == 0) {
                obj->state = 4;
                obj->anim_id = 9;
                g->f04 = 0xB;
                return;
            }
            if ((s16)g->f04 == 8) {
                if (!(PS1_P(StgRec, g->f34)->f0E & 1)) {
                    PS1_P(StgRec, g->f34)->f09 = 4;
                }
                if (!(PS1_P(StgRec, g->f38)->f0E & 1)) {
                    PS1_P(StgRec, g->f38)->f09 = 4;
                }
                ((StgStateHw *)PS1_P(StgRec, g->f34))->state_f0B = 0;
                ((StgStateHw *)PS1_P(StgRec, g->f38))->state_f0B = 0;
                Sound_queue_command_at(0xC4, &obj->pos);
            }
            return;
        }
    case 2:
        if ((s16)g->f04 == 0 && (PS1_P(StgRec, g->f34)->f0E & 5) && (PS1_P(StgRec, g->f38)->f0E & 5)) {
            obj->state = 3;
            obj->anim_id = obj->anim_id + 1;
            g->f04 = 0xA;
            *(s8 *)&PS1_P(StgRec, g->f34)->f0E &= ~4; /* PS1-layout; an s8 view of the byte: with u8 the mask folds into andi, the original loads the constant into a register */
            *(s8 *)&PS1_P(StgRec, g->f38)->f0E &= ~4; /* PS1-layout; an s8 view of the byte: with u8 the mask folds into andi, the original loads the constant into a register */
        } else {
            if ((s16)g->f04 != 0) {
                g->f04 = g->f04 - 1;
            }
            return;
        }
    case 3:
        if ((s16)g->f04 == 0 && (PS1_P(StgRec, g->f34)->f0E & 3) && (PS1_P(StgRec, g->f38)->f0E & 3)) {
            obj->state = 4;
            obj->anim_id = obj->anim_id + 1;
            g->f04 = 0xB;
            *(s8 *)&PS1_P(StgRec, g->f34)->f0E &= ~2; /* PS1-layout; an s8 view of the byte: with u8 the mask folds into andi, the original loads the constant into a register */
            *(s8 *)&PS1_P(StgRec, g->f38)->f0E &= ~2; /* PS1-layout; an s8 view of the byte: with u8 the mask folds into andi, the original loads the constant into a register */
        } else {
            if ((s16)g->f04 != 0) {
                g->f04 = g->f04 - 1;
            } else {
                PS1_P(StgRec, g->f34)->f0E |= 8;
                PS1_P(StgRec, g->f38)->f0E |= 8;
            }
            return;
        }
    case 4:
        t = g->f04 - 1;
        g->f04 = t;
        if ((s32)((u32)t << 16) < 0) {
            if (Bearing_in_opposed_windows_vec((VECTOR *)((u8 *)obj + 0x1C /* PS1-layout */), obj->f56, 0x80, (VECTOR *)&pl->fix, (s32)pl->rot.y, 0x800) != 0) {
                obj->f09 = 2;
            } else {
                obj->f09 = 3;
                obj->f0D = 2;
            }
            STG_SET_BYTE_PAIR(obj->state, obj->f0B, 0, 0);
            *(u16 *)((u8 *)g + 6) = 0x3C; /* PS1-layout */
            g->f00 |= 4;
        }
        break;
    }
}

/* Entry 12 of the two-child actor's f09 table: the sequence of Stg_cue_children_and_wait (cue both children, wait for
 * their flags), ending instead in f09 0xA (Stg_turn_to_box_midpoint) with f0D 8. Also in st09. */
void Stg_cue_children_then_midpoint(StgRec *obj) {
    StgSeq4E0 *g = (StgSeq4E0 *)((u8 *)obj + 0x4E0); /* PS1-layout: sub-record behind the record */
    PL_WORK *pl = (PL_WORK *)D_800B51B0;
    u32 t;

    switch (obj->state) {
    case 0:
        obj->state = 1;
        obj->anim_id = 6;
        g->f04 = 0x32;
        *(u16 *)((u8 *)g + 8) = 0; /* PS1-layout */
        g->f00 &= 0xFFFB;
        Sound_queue_command_at(0xC3, &obj->pos);
    case 1:
        t = g->f04 - 1;
        g->f04 = t;
        if ((s32)((u32)t << 16) < 0) {
            obj->state = 2;
            obj->anim_id = obj->anim_id + 1;
            g->f04 = 0x14;
        } else {
            if (Bearing_in_opposed_windows_vec((VECTOR *)((u8 *)obj + 0x1C /* PS1-layout */), obj->f56, 0x100, (VECTOR *)&pl->fix, (s32)pl->rot.y, 0x800) == 0) {
                obj->state = 4;
                obj->anim_id = 9;
                g->f04 = 0xB;
                return;
            }
            if ((s16)g->f04 == 8) {
                if (!(PS1_P(StgRec, g->f34)->f0E & 1)) {
                    PS1_P(StgRec, g->f34)->f09 = 4;
                }
                if (!(PS1_P(StgRec, g->f38)->f0E & 1)) {
                    PS1_P(StgRec, g->f38)->f09 = 4;
                }
                ((StgStateHw *)PS1_P(StgRec, g->f34))->state_f0B = 0;
                ((StgStateHw *)PS1_P(StgRec, g->f38))->state_f0B = 0;
                Sound_queue_command_at(0xC4, &obj->pos);
            }
            return;
        }
    case 2:
        if ((s16)g->f04 == 0 && (PS1_P(StgRec, g->f34)->f0E & 5) && (PS1_P(StgRec, g->f38)->f0E & 5)) {
            obj->state = 3;
            obj->anim_id = obj->anim_id + 1;
            g->f04 = 0xA;
            *(s8 *)&PS1_P(StgRec, g->f34)->f0E &= ~4; /* PS1-layout; an s8 view of the byte: with u8 the mask folds into andi, the original loads the constant into a register */
            *(s8 *)&PS1_P(StgRec, g->f38)->f0E &= ~4; /* PS1-layout; an s8 view of the byte: with u8 the mask folds into andi, the original loads the constant into a register */
        } else {
            if ((s16)g->f04 != 0) {
                g->f04 = g->f04 - 1;
            }
            return;
        }
    case 3:
        if ((s16)g->f04 == 0 && (PS1_P(StgRec, g->f34)->f0E & 3) && (PS1_P(StgRec, g->f38)->f0E & 3)) {
            obj->state = 4;
            obj->anim_id = obj->anim_id + 1;
            g->f04 = 0xB;
            *(s8 *)&PS1_P(StgRec, g->f34)->f0E &= ~2; /* PS1-layout; an s8 view of the byte: with u8 the mask folds into andi, the original loads the constant into a register */
            *(s8 *)&PS1_P(StgRec, g->f38)->f0E &= ~2; /* PS1-layout; an s8 view of the byte: with u8 the mask folds into andi, the original loads the constant into a register */
        } else {
            if ((s16)g->f04 != 0) {
                g->f04 = g->f04 - 1;
            } else {
                PS1_P(StgRec, g->f34)->f0E |= 8;
                PS1_P(StgRec, g->f38)->f0E |= 8;
            }
            return;
        }
    case 4:
        t = g->f04 - 1;
        g->f04 = t;
        if ((s32)((u32)t << 16) < 0) {
            obj->f09 = 0xA;
            obj->f0D = 8;
            STG_SET_BYTE_PAIR(obj->state, obj->f0B, 0, 0);
            *(u16 *)((u8 *)g + 6) = 0x3C; /* PS1-layout */
            *(u16 *)((u8 *)g + 0x3C) = 0x78; /* PS1-layout */
            g->f00 |= 4;
        }
        break;
    }
}

/* The sub-record at 0x4E0 of the record as func_801127A4 sees it (PS1-layout: offsets from 0x4E0 in the comments, 0x44 bytes). */
typedef struct {
    u16 flags;      /* 0x00 */
    u8 pad2[0x2];
    s16 f04;        /* 0x04 */
    u8 pad6[0x2];
    s16 f08;        /* 0x08, record 0x4E8 */
    u8 padA[0x34];
    s16 f3E;        /* 0x3E */
    u32 f40;        /* 0x40, address of a data table */
} Stg4E0View;
PS1_LAYOUT(Stg4E0View, 0x44);
extern s16 St00_entry_wait_box_a_x[];
extern s16 St00_entry_wait_box_a_z;
extern s16 St00_entry_wait_box_a_width;
extern s16 St00_entry_wait_box_a_depth;
extern s16 St00_entry_wait_box_b_x[];
extern s16 St00_entry_wait_box_b_z;
extern s16 St00_entry_wait_box_b_width;
extern s16 St00_entry_wait_box_b_depth;
/* Waits until the player stands in one of two rectangles of the stage's data; then starts f09 9 (animation 2,
 * countdown 0x20) facing in from that side (heading 0, or 0x800 with pos.z + 0x200) with that side's path table in the
 * +0x4E0 group (+0x3E, +0x40). Also in st09. */
void Stg_wait_player_in_entry_box(StgRec *rec) {
    PL_WORK *pl;
    u32 st = rec->state; /* read before the player pointer is formed (matching: the plain switch (rec->state) loads it after) */
    s16 *r1; /* the rectangle's address is formed in each test (matching: it is also the base of the table address stored below) */
    s16 *r2;
    s32 dx; /* both offsets are computed before the first test (matching order) */
    s32 dz;
    Stg4E0View *sub = (Stg4E0View *)((u8 *)rec + 0x4E0); /* PS1-layout */

    pl = (PL_WORK *)D_800B51B0;
    switch (st) {
    case 0:
        rec->state = 1;
        rec->anim_id = 0;
        sub->f08 = 0;
        /* fall through */
    case 1:
        r1 = St00_entry_wait_box_a_x;
        /* `pl->pos.x` is read 2 times: cached in a local it gives 65 differing lines (372 -> 388 B) (formlint) */
        dx = pl->pos.x - *r1;
        /* `pl->pos.z` is read 2 times: cached in a local it gives 69 differing lines (372 -> 388 B) (formlint) */
        dz = pl->pos.z - St00_entry_wait_box_a_z;
        if ((u32)dx < (u32)St00_entry_wait_box_a_width && (u32)dz < (u32)St00_entry_wait_box_a_depth) {
            rec->f09 = 9;
            rec->state = 1;
            rec->anim_id = 2;
            sub->f04 = 0x20;
            sub->flags &= 0xFFFB;
            rec->f56 = 0;
            sub->f3E = 3;
            sub->f40 = PS1_A(r1) - 0x70 /* PS1-layout: the table D_8011E1C8, 0x70 bytes before the rectangle */;
            return;
        }
        r2 = St00_entry_wait_box_b_x;
        dx = pl->pos.x - *r2;
        dz = pl->pos.z - St00_entry_wait_box_b_z;
        if ((u32)dx < (u32)St00_entry_wait_box_b_width && (u32)dz < (u32)St00_entry_wait_box_b_depth) {
            rec->f09 = 9;
            rec->state = 1;
            rec->anim_id = 2;
            rec->pos.z += 0x200;
            rec->f24 = (u32)(u16)rec->pos.z << 0x10;
            sub->f04 = 0x20;
            sub->flags &= 0xFFFB;
            rec->f56 = 0x800;
            sub->f3E = 1;
            sub->f40 = PS1_A(r2) - 0x4C /* PS1-layout: the table D_8011E1F8, 0x4C bytes before the rectangle */;
        }
        return;
    }
}
void func_80032488(void *rec);
void func_8010BCC8(u8 *);
extern u8 D_8011CCBC[];
extern u8 D_8011CDCC[];
extern u8 D_8011CDD8[];
extern u8 D_8011CE28[];
extern u8 D_8011CE68[];
extern u8 D_8011CEF0[];
void func_80100330(void);
extern s32 D_800989FC;
void func_801005F4(void);
extern s8 D_800C1B62[];
extern s8 D_800C1B61[];
extern u32 D_8011DD20[];
extern u8 D_800989F8[];
void func_8010061C(void);
void func_8010071C(StgRec *arg0);
extern u32 D_8011DD64[];
void func_8010074C(StgRec *arg0);
void func_80100AF8(void);
s32 Pool_class_of_id(u32 arg0);
extern s32 D_8011DD60;
extern u32 D_8011EA60[];
void func_80100D14(s8 arg0);
void func_80103A48(u8 *arg0);
extern u8 D_8011DEA4[];
s32 func_80105190(StgRec *arg0);
void func_80105D20(u8 *arg0);
void func_801063A4(StgRec *arg0);
u8 *Pool_take_small_effect(void);
void Actor_move_by_heading(u8 *rec, s32 a, s32 b, s32 c);
void func_80106424(StgRec *arg0);
extern u8 D_8011DF08[];
s32 func_80106C44(StgRec *arg0);
extern u32 D_8011DF18[];
void func_801076FC(StgRec *arg0);
extern u32 D_8011DF34[];
void func_80107CDC(ObjHdr *h);
void func_80108098(StgRec *h);
void func_80108384(StgRec *arg0);
void func_80108C70(u8 *arg0);
extern u8 D_8011DFB8[];
s32 func_80109BB8(StgRec *arg0);
extern u32 D_8011DFBC[];
typedef void StgFnV1(StgRec *, s32);
void func_80109ED4(ObjHdr *h);
extern u32 D_8011DFC4[];
void func_8010A574(StgRec *arg0, s32 arg1);
void func_8010A9B0(u8 *arg0);
void func_8010B998(u8 *arg0);
void func_8010BE0C(StgRec *arg0);
void func_8010C470(StgRec *arg0);
extern u32 D_8011E060[];
void func_8010C5F8(StgRec *arg0);
void func_8010C6DC(StgRec *arg0);
void func_8010C6F8(StgRec *arg0);
void func_8010C720(StgRec *arg0);
extern u32 D_8011E07C[];
void func_8010CAB4(StgRec *arg0);
void func_8010CC98(StgRec *arg0);
void func_8010D2FC(u8 *arg0);
extern u32 D_8011E09C[];
void func_8010D584(ObjHdr *h);
extern u32 D_8011E0D8[];
void func_8010DED8(StgRec *arg0);
void St00_start_anim_1C_once(StgRec *);
void func_8010E2C8(StgRec *);
void func_8010E208(StgRec *arg0);
void func_8010E3B0(void);
void func_8010E460(u8 *arg0);
extern u32 D_8011E110[];
void St00_step_actor_move_and_turn_on_pose_36(StgRec *obj);
s8 func_8010FA68(StgRec *);
extern u32 D_8011E128[];
void St00_start_anim_10_and_advance_b(StgRec *rec);
extern u32 D_8011E134[];
void func_8010F020(StgRec *arg0);
extern u32 D_8011E154[];
void func_8010FBB8(ObjHdr *h);
s32 func_80112918(StgRec *);
extern u32 D_8011E168[];
void func_80110018(StgRec *arg0);
#define HIT_TAB_BYTE9(rec) (PS1_P(u8, *PS1_P(u32, Stage_class_40_kind_table + (rec)->f02 * 4))[(rec)->f03 * 0x10 + 9]) /* PS1-layout: byte +9 of the 16-byte entry (f03) of the table (f02) */
s32 Player_disable_hits_if_alive(void);
/* Hit test of the two-child actor (its +0x4E0 group): a hit word whose low 24 bits are the damage and with mask
 * 0x18000000 takes it from f6E (f09 4 at 0, except in the opening ruin where Player_disable_hits_if_alive keeps it alive), flashes it
 * (f15E 0x7FFF), marks both linked children (f0E mask 0x20) and plays 0xA0 or 0xA2; other hits play 0xA3. Returns 1.
 * Also in st09. */
s32 Stg_take_hit_mark_children(StgRec *rec) {
    StgSeq4E0 *t = (StgSeq4E0 *)((u8 *)rec + 0x4E0); /* PS1-layout: sub-record behind the record */
    u32 w;
    s32 dmg;
    s32 nhp;
    s32 lim;
    s32 id;

    w = t->f14;
    dmg = w & 0x00FFFFFF; /* the damage in the low 24 bits (not an OT link) */
    if (dmg != 0) {
        if (w & 0x18000000) {
            rec->fB2 = rec->f6E;
            rec->f6E -= dmg;
            nhp = rec->f6E;
            if (nhp <= 0) {
                if (Game_stage[0] != STAGE_OPENING_RUIN) {
                    rec->f6E = 0;
                    t->f00 = (t->f00 & 0xFFFD) | 4;
                    dmg = HIT_TAB_BYTE9(rec);
                    rec->f09 = 4;
                    STG_SET_BYTE_PAIR(rec->state, rec->f0B, 0, 0);
                } else if (Player_disable_hits_if_alive() != 0) {
                    rec->f6E = 0;
                    t->f00 &= 0xFFFD;
                } else {
                    rec->f6E = 1;
                }
            }
            if (t->f00 & 4) {
                t->f0A += (dmg < 10) ? 10 : dmg;
                lim = HIT_TAB_BYTE9(rec) * 4;
                if ((dmg < lim) && (t->f0A < lim)) {
                    Sound_queue_command_at(0xA0, &rec->pos);
                } else {
                    Sound_queue_command_at(0xA2, &rec->pos);
                    rec->f09 = 4;
                    STG_SET_BYTE_PAIR(rec->state, rec->f0B, 0, 0);
                    t->f0A = 0;
                }
            } else {
                lim = HIT_TAB_BYTE9(rec) * 4;
                id = 0xA2;
                if (dmg < lim) {
                    id = 0xA0;
                    if (t->f0A >= lim) {
                        id = 0xA2;
                    }
                }
                Sound_queue_command_at(id, &rec->pos);
            }
            rec->f15E = 0x7FFF;
            PS1_P(StgRec, t->f34)->f0E |= 0x20; /* the linked object's f0E */
            PS1_P(StgRec, t->f38)->f0E |= 0x20;
        } else {
            Sound_queue_command_at(0xA3, &rec->pos);
        }
    }
    return 1;
}

extern u32 St00_actor4e0_frame_handlers[];
void Actor_anim_select_no_yaw_pose(u8 *, s32, s32);

/* Per-frame step of the +0x4E0 actor (the one-slot ObjCall table D_8011A4AC; the twin of Stg_actor_frame_update, whose group is
 * at +0x328): saves fAC into fAD, snapshots pos/fix/rot, sets colour 0x4210 and a rand() halfword at +0x4E2, runs the state
 * handler St00_actor4e0_frame_handlers[f08] (0 Stg_actor4e0_init, 1 Stg_actor4e0_step), restarts or steps the animation, then the common tail; with
 * f00 mask 0x01 and group flag 8 it queues a near object from +0x180, and it clears the word +0x4F4. Same family as st13's copy
 * (relocation-masked match). The group is the typed StgNear4E0 sub-record (D7 ruling 2026-10-26). */
void Stg_actor4e0_frame_update(ObjHdr *hdr) {
    StgRec *obj = (StgRec *)hdr;
    StgNear4E0 *grp;

    obj->prev_anim_id = obj->anim_id;
    ((StgMove *)obj)->pos2 = ((StgMove *)obj)->pos;
    ((StgMove *)obj)->fix2 = ((StgMove *)obj)->fix;
    ((StgMove *)obj)->rot2 = ((StgMove *)obj)->rot;
    obj->f15E = 0x4210;
    ((StgNear4E0 *)((u8 *)obj + 0x4E0))->rand_value = rand(); /* PS1-layout */
    PS1_FN(StgFn, St00_actor4e0_frame_handlers[obj->f08])(obj);
    grp = (StgNear4E0 *)((u8 *)obj + 0x4E0); /* PS1-layout */
    if (obj->prev_anim_id != *(u8 *)&obj->anim_id) {
        Actor_anim_select_no_yaw_pose((u8 *)obj, *(u8 *)&obj->anim_id, 0);
    } else {
        Actor_anim_step_pose(obj);
    }
    *(u16 *)MEMMAP_PTR(SCRATCHPAD(0x13C)) = grp->f38;
    Actor_pose_build_yaw((u8 *)obj);
    if (obj->f00 & 2) {
        Shadow_queue_actor((u8 *)obj, 0x80, 0x200, 0);
    }
    if ((obj->f00 & 1) && (grp->flags & 8)) {
        grp->pos = obj->f180[0];
        Nearobj_append_single((u8 *)&grp->pos, 0x50, 0, 0x8000, obj->f01, (u8 *)grp + 0x14 /* PS1-layout */, grp->attr | 0x5880000, 0x800000, 0);
    }
    grp->f14 = 0;
}

extern u8 D_8011C1B4[];
s32 Map_probe_record_ceiling(u8 *);

/* The actor slot's group at +0x4E0 as this setup writes it (PS1-layout; the same view as st13's text_80110A10.c, whose
 * func_801119CC is this function's twin). */
typedef struct {
    u16 flags;      /* 0x00 */
    u8 pad02[0x2];
    s16 f04;        /* 0x04, a countdown */
    s16 f06;        /* 0x06, its reload */
    s16 f08;        /* 0x08 */
    s16 f0A;        /* 0x0A, a countdown */
    u8 pad0C[0x8];
    u32 f14;        /* 0x14, the hit word */
    u32 f18;        /* 0x18 */
    u8 pad1C[0x8];
    u8 f24[0x10];   /* 0x24, set up by Chase_init */
    s16 f34;        /* 0x34, a countdown */
    s16 f36;        /* 0x36, a countdown */
    s16 f38;        /* 0x38 */
    s16 f3A;        /* 0x3A, the step of f38 */
    u16 f3C;        /* 0x3C, the flag id (set from the record's pos.w) */
    s16 f3E;        /* 0x3E, the height */
} StgSlot4E0;
PS1_LAYOUT(StgSlot4E0, 0x40);
/* Mode 0 (init) of the +0x4E0 actor: scale, colour, the group at +0x4E0 (flags 0x2E), life from the
 * descriptor row into f6E/fB0/fB2 and the f09 handler row; starts in the air (f09 1) or on the ground (f09 0).
 * Also in st13. */
void Stg_actor4e0_init(StgRec *obj) {
    StgSlot4E0 *grp;
    s32 life;
    s16 height; /* codegen: s16 (s32: 21 differing lines) */

    obj->rot_x = 0;
    obj->rot_z = 0;
    STG_SET_HALF_PAIR(obj->f64, obj->f66, 0, 0);
    obj->f00 |= 2;
    Table_lookup_entry_stage((u8 *)obj, 0);
    obj->scale_xy = 0x02000200;
    STG_SET_SCALEZ_COLOUR(obj, 0x200, 0); /* f15E is set again at the end */
    grp = (StgSlot4E0 *)((u8 *)obj + 0x4E0); /* PS1-layout: the group runs past f4E0 to +0x51F */
    grp->flags = 0x2E;
    STG_SET_HALF_PAIR(grp->f04, grp->f06, 0, 0);
    STG_SET_HALF_PAIR(grp->f08, grp->f0A, 0, 0);
    grp->f14 = 0;
    grp->f18 = 0;
    /* codegen: obj->f02 and obj->f0D are read at each use (f02 cached in a local: 67 differing lines; f0D: 69, 388 -> 392 B) */
    Chase_init(grp->f24, PS1_P(u8, PS1_P(u32, Stage_class_40_kind_table)[obj->f02])[obj->f0D * 16 + 0xF], -0x60);
    STG_SET_HALF_PAIR(grp->f34, grp->f36, 0, 0);
    STG_SET_HALF_PAIR(grp->f38, grp->f3A, 0, 0);
    grp->f3C = obj->pos.w;
    life = PS1_P(u8, PS1_P(u32, Stage_class_40_kind_table)[obj->f02])[obj->f0D * 16 + 8] << 4;
    obj->f78 = PS1_A(D_8011C1B4);
    obj->f10 = 0;
    obj->f6E = life;
    obj->fB0 = life;
    obj->fB2 = life;
    if ((obj->f03 & 0x7F) == 0) {
        height = Map_probe_record_ceiling((u8 *)obj);
        grp->f3E = height;
        obj->pos.y = height;
        obj->f20 = (u32)(s32)height << 16;
        obj->f08 = 1;
        obj->f09 = 1;
        STG_SET_BYTE_PAIR(obj->state, obj->f0B, 0, 0);
        Actor_anim_select_yaw_pose((u8 *)obj, 1, 0);
    } else {
        height = grp->f3E = func_80048E6C((u8 *)obj);
        obj->f20 = (u32)(s32)height << 16;
        obj->pos.y = height;
        obj->f08 = 1;
        obj->f09 = 0;
        STG_SET_BYTE_PAIR(obj->state, obj->f0B, 0, 0);
        Actor_anim_select_yaw_pose((u8 *)obj, 0, 0);
    }
    obj->f15E = 0x4210;
}
