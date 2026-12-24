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
#include "objhdr.h"
#include "stgspawn.h"
#include "stagedata.h"
#include "ovl/stganim.h"
#include "ovl/titlectl.h"
#include "playerpos.h"
#include "stgscroll.h"
#include "actoranim.h"
#include "stgqueue.h"
#include "ovl/stgwatch.h"
#include "sndseq.h"
#include "actorhelpers.h"
#include "plwork.h"
#include "cdqueue.h"
#include "stgreq_ids.h"
#include "stgmodel.h"
#include "gamehelpers.h"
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
void Pool_defer_classC0_free(u8 *rec);
s32 Stg_anim_advance(StgAnim *);
void Stg_anim_palette_step(StgAnim *);
extern u16 St00_anim_palette_bases[], St00_anim_palette_counts[], St00_anim_palette_fades[]; /* a table of {u16 palette slot, u16 colour count, u16 fade flag}, 6 bytes per script */
extern u8 D_800AD168[]; /* main's image-word table */
void Stg_anim_palette16_step(StgAnim *);
void Memory_copy_blocks32(void *, void *, s32);
extern u16 St00_anim_palette16_slots[], St00_anim_palette16_fade_flags[]; /* a table of {u16 palette slot, u16 fade flag}, 4 bytes per script */
s32 Stg_anim_advance_b(StgAnim *);
typedef struct { u16 scene_key, trigger_frame, sequence_index; } StgTrig; /* PS1-layout, 6 bytes */
PS1_LAYOUT(StgTrig, 6);
extern u8 D_800C4C48[]; /* main's scene record */
extern s32 Scene_script_second_selector_frames;
void Stg_step_sequences_ab(StgRec *);
extern s32 St00_pulse_effect_steps[]; /* a table of s32 steps */
extern u8 D_80122424;
u8 *Pool_take_classC0_object(void); /* main: the next free slot of the 16-slot pool of 0x24 bytes */
typedef struct { u8 kind; u8 pad1; u8 f2; u8 f3; u8 f4; u8 f5; } StgPoolSlot; /* PS1-layout, partial: the pool slot's first bytes */
PS1_LAYOUT(StgPoolSlot, 6); /* the view's extent, not the allocator's 0x24-byte stride */
extern s8 St00_title_overlay_enabled, St00_title_overlay_red, St00_title_overlay_green, St00_title_overlay_blue, St00_title_overlay_blend_mode;
extern u32 St00_sequence_a_triggers[], St00_sequence_b_triggers[];
extern u32 St00_sequence_a_trigger_cursor, St00_sequence_b_trigger_cursor; /* stored addresses (u32 slots) */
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
void Pool_release_small_effect(u8 *rec);
void Pool_defer_classE0_free(u8 *rec);
void Pool_defer_class60_free(u8 *rec);
void Pool_defer_class40_free(u8 *rec);
void Pool_defer_class20_free(u8 *rec);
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
void Title_step_intro_cue_07_advance_actor_modes(TitleCtl *c);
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
 * +0x32A, runs the handler, restarts the animation (Actor_anim_select_yaw_pose) if it changed it or else steps it (Actor_anim_tick_b), runs Shadow_queue_actor with 0x30 and
 * 0x200 with record flag bit 2 and, with record flag bit 1 and group flag 4, copies the 8 bytes at +0x180 to +0x334 and starts the effect Nearobj_append_single
 * on them. Clears the word +0x33C. */
void Stg_actor_frame_update(ObjHdr *h);
extern u32 D_80098844; /* one word: the per-kind table's address (scalar, user ruling 2026-11-10 question 29) */
extern u8 St00_hopping_actor_ground_probe_vector[];
s32 Record_height_probe(u8 *);
void Chase_init(u8 *, u8, u32);
/* Sets an actor slot up (PS1-layout; the twin of St00_matrix_actor_setup with the group at +0x328 and its record at +0x32C..+0x378): flag bit 1, size words 0x200, the
 * group's flags 0 (flag bit 5 of +3) or 0xE, the record index +0x32E = 1 with bit 4 of +0xC, Chase_init on +0x34C with the descriptor byte +0xF of the table
 * D_80098844 (by the byte +2, then the record index), the halfwords +0x35C.. cleared and +0x362 = 4, +0x3A = +0x1A, the halfwords +0x6E, +0xB0, +0xB2 =
 * descriptor byte +8 * 16 * ((+0xF & 0x7F) + 1), the state handler row St00_hopping_actor_ground_probe_vector. With flag bit 6 of +3: state row 1, 8, y += 0x20 and animation 0xC; else on the
 * ground (Record_height_probe into y), animation 0. */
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
s32 Contact_move_actor(u8 *);
/* A state handler of an actor slot whose group sits at +0x328 (PS1-layout; the byte +0xA is the phase, 0 and 1 fall into 2). Phase 0 sets the animation 0xC and, with
 * record flag bit 6 of +3, the step table St00_slow_forward_hop_steps (group +0x3C holds its PS1 address, +0x2 = 7, +0x4 its first byte, +0x8 the descriptor byte +0xB; +0x44 = 8)
 * or else St00_forward_hop_steps (+0x44 = 0x10); group flag 4 clears when +0x6E is not positive. Phase 1 goes to 2 when the counter +0x4 is negative. Phase 2 counts +0x4 down,
 * sets +0x46 and moves the record (Actor_move_by_heading) by the table byte +0xB+1 less the counter; Contact_move_actor's result goes to +0x48: 0x1000 plays sound 0xDE and
 * steps +0xB by 2: below 0xA back to phase 1 with the next table byte as the counter, else flag 1 (when +0x6E is not positive) or phase 3 (animation 0x11, counter 0x12).
 * Phase 3 counts +0x4 down (flags 9 when it goes negative), else turns +0x56 by Bearing_step_yaw's angle toward the player. */
void Stg_actor_hops_forward(StgRec *rec);
extern s16 D_800B5206[];
s32 Bearing_between_svec(SVECTOR *, SVECTOR *);
/* A state handler of an actor slot whose group sits at +0x328 (PS1-layout, as Stg_actor_hops_forward's): +0x36E = the heading from the player (Player_work_pos) to the record less the player's yaw. Phase 0 sets
 * +0xAC = 1, the group's +0x4 = 0x5A and +0x8 = 0 and falls into phase 1. Phase 1 leaves with +0x9 = 3 (and +0xA, +0xB = 0) when +0x80 is above 0x480000 and group flag 0x10
 * is set; else it turns +0x56 by Bearing_step_yaw's angle (limit 0x20, kept in the group's +0x44), moves the record (Actor_move_by_heading), takes Contact_move_actor's result into +0x48
 * (sound 0xB0 when +0xA6 is 1) and the height +0x16 from Record_height_probe. A height more than 0x20 from +0x2E restores the motion block from its second copy, and it or a +0x48
 * with bits 0xF00 sends the record to +0x9 = 1, +0xA = 0, +0xE = 4. Otherwise group flag 1 is cleared (with +0x36 = 0 and +0x80 <= 0x11FFF, +0x9 = 0xA) or, unless
 * flag 0x10 is set, set; with +0x34 = 0, +0x80 <= 0x11FFFF, a turn |+0x44| < 0x10 and (+0x46 + 0x400) & 0xFFF < 0x800 the record goes to +0x9 = 4. */
void Stg_actor_approach_pick_attack(StgRec *rec);
/* A state handler of an actor slot whose group sits at +0x328 (PS1-layout; the twin of Stg_actor_approach_pick_attack's tail): phase 0 sets +0xAC = 4, the group's +0x4 = 0x2D and +0x8 =
 * the descriptor byte +0xA of D_80098844 (by the byte +2, then the group's halfword +6) and falls into phase 1, which plays sound 0xB5 when +0xA6 is 1, counts the group's
 * +0x4 down (at or below 0: +0x36 = 0x2D and flag 1), turns +0x56 by Bearing_step_yaw's angle (limit 0x20, kept in +0x44), moves the record, takes Contact_move_actor's result into
 * +0x48 and the height +0x16 from Record_height_probe; a height more than 0x20 from +0x2E restores the motion block from its second copy. */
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
 * (Actor_anim_tick_b), scales the matrix when the group's flag 0x20 is set, runs Shadow_queue_actor with 0x30 and 0x200 and, with flag 8, copies the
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
void St00_defer_record_3C0_free_7384(u8 *record_bytes);
void St00_defer_class40_free_ACE8(StgRec *rec);
void Stg_start_sequence_a(StgRec *rec, s32 table_index);
void Stg_start_sequence_b(StgRec *rec, s32 table_index);
/* The two cursors St00_sequence_a_trigger_cursor / St00_sequence_b_trigger_cursor walk a list of 6-byte triggers {u16 a, b, c}, terminated by a first byte of 0xFF: a
 * trigger fires when its a and b equal the scene record's pair (D_800C4C50/Scene_script_second_selector_frames for the first list, the record
 * D_800C4C48's +8 and +0x1C for the second), runs its handler with c and the cursor moves on. */
void Stg_step_sequence_triggers_ab(StgRec *a);
void St00_init_published_scene_actor(StgRec *rec);
void St00_start_anim_0(StgRec *rec);
void St00_start_anim_10(StgRec *rec);
extern u32 D_800C4C78; /* the address of a stage-object record (PS1_P), 0x10 below D_800C4C88 */
void St00_cue_slot3_actor_on_frame(StgRec *rec);
void St00_wait_anim_frame_3D(StgRec *rec);
void St00_start_anim_11(StgRec *rec);
void St00_wait_anim_frame_17_arm_timer_1E(StgRec *rec);
void St00_count_down_f0C_then_next_state(StgRec *rec);
void St00_step_move_z_until_frame_2C(StgRec *rec);
void St00_start_anim_12_on_pose_3D(StgRec *rec);
void St00_wait_anim_frame_20_arm_timer_1E(StgRec *rec);
void St00_countdown_reset_slot3_actor(StgRec *rec);
void St00_start_anim_14_after_frame_2D(StgRec *rec);
void St00_step_move_z_until_frame_3B(StgRec *rec);
void St00_idle_anim_10_sequence(StgRec *rec);
extern u32 D_8011C440[];
void Stg_dispatch_state(StgRec *obj);
void St00_start_anim_15_before_move_z(StgRec *rec);
void St00_step_actor_move_z(StgRec *rec);
extern u32 St00_actor_z_walk_state_handlers[];
void Sound_queue_command(u16, s32, s32);
void St00_step_actor_z_walk_with_pose_sound(StgRec *rec);
void St00_start_anim_16_once_a(StgRec *rec);
void St00_start_anim_17_and_set_f108_f114(StgRec *rec);
extern u32 D_800C4C70; /* addresses of three scene objects: two StgRec, one handed to Pool_release_small_effect */
extern u32 D_800C4CA8;
extern u32 D_800C4CAC;
void St00_step_pose_linked_actor_transition(StgRec *rec);
void Stg_dispatch_zero_or_other_state(StgRec *rec);
void St00_start_anim_19_and_set_other_mode(StgRec *rec);
void St00_start_anim_30(StgRec *rec);
void St00_wait_frame_26_start_anim_22(StgRec *rec);
void St00_move_x_minus_timed(StgRec *rec);
void St00_idle_timed_x_motion(StgRec *rec);
void Stg_dispatch_state_b(StgRec *obj);
void St00_start_anim_1A(StgRec *rec);
void St00_move_z_minus_until_frame(StgRec *rec);
void St00_idle_anim_1A_z_motion(StgRec *rec);
void Stg_dispatch_state_c(StgRec *obj);
void St00_start_anim_1B_once(StgRec *rec);
void St00_start_anim_1C(StgRec *rec);
void St00_wait_anim_frame_9(StgRec *rec);
void St00_step_move_x_until_pose_20(StgRec *rec);
void St00_idle_anim_1C_x_motion(StgRec *rec);
extern u32 St00_anim_1C_state_handlers[];
void Stg_dispatch_state_d(StgRec *obj);
void St00_start_anim_1D(StgRec *rec);
void St00_wait_anim_frame_8(StgRec *rec);
void St00_step_actor_z_minus_until_frame_0D(StgRec *rec);
void St00_move_down_until_frame(StgRec *rec);
void St00_idle_anim_1D_motion(StgRec *rec);
extern u32 St00_anim_1D_state_handlers[];
void Stg_dispatch_state_e(StgRec *obj);
void St00_start_anim_1E_and_cue_scene_actor(StgRec *rec);
void St00_step_move_z_minus_20(StgRec *rec);
extern u32 St00_anim_1E_state_handlers[];
void St00_step_with_frame_sound(StgRec *rec);
void St00_start_anim_1F(StgRec *rec);
void St00_step_move_z_until_pose_28(StgRec *rec);
void St00_step_move_z_minus_until_frame_3C(StgRec *rec);
void St00_wait_pose_3F(StgRec *rec);
void St00_start_anim_20(StgRec *rec);
void St00_idle_anim_1F_sequence(StgRec *rec);
extern u32 St00_anim_1F_state_handlers[];
void Stg_dispatch_state_f(StgRec *obj);
void St00_step_published_scene_actor_mode(StgRec *rec);
void St00_step_scene_actor_and_publish_position(ObjHdr *h);
void Stg_start_animation_0_a(StgRec *rec);
void Stg_start_animation_13(StgRec *rec);
void Stg_start_animation_0_b(StgRec *rec);
extern u32 St00_throwable_handlers[];
void Hit_queue_target(u8 *);
/* An object handler (row of St00_pool_60_handlers): runs the state handler (the row St00_throwable_handlers by byte +8), steps the animation frame +0xF (0..5) unless flag 1 of byte +3 is set and, with the flag
 * clear, starts the effect Nearobj_append_single at the three halfwords +0x90 (0x4000 when the state +0xA is set, else 0x8000) and calls Hit_queue_target, then Shadow_queue_actor. */
void Stg_throwable_run(ObjHdr *h);
extern u16 St00_launched_shape_u[], St00_launched_shape_v[], St00_launched_mask80_shape_u[], St00_launched_mask80_shape_v[];
s32 Stg_throwable_hit_bounce(StgRec *);
/* State 0 of the record's handler row: clears the state bytes and the animation frame, sets the velocity words +0x44/+0x48 from the yaw +0x64
 * (-sin and -cos times the speed +0x9C, shifted down by 4; +0x46 = -(+0xA0 << 8)), the fixed-point position +0x34/+0x3C behind the record, the
 * shape bytes +0x96/+0x97 from the frame table (St00_launched_mask80_shape_u with flag 0x80 of byte +3, else St00_launched_shape_u), and starts the motion: Stg_throwable_hit_bounce may
 * jump to state 3; +0x90..+0x94 get the position, +0x92 less 0x10. Then the state is stepped. */
void Stg_throwable_launch(StgRec *rec);
void Stg_throwable_set_break_fx(StgRec *, StgFx *);
/* State 1 of the record's handler row (see Stg_throwable_launch): the flags +0x9C decide. Bit 0x20000000 starts a throw along the player's yaw (speeds +0x44/+0x48
 * = -sin/-cos * 32 >> 4, +0x46 = -0x1000, state 1). Else any of the hit flags (0x1C000000 in state 1, 0x1A000000 in state 0) or, with flag 1 of byte +3
 * clear, a set +0x7C ends the record: effect Stg_throwable_set_break_fx, byte +0 = 0 and Pool_defer_class60_free. Otherwise +0x34 takes the fixed position +0x1C and +0x2C the
 * 16-bit one, the shape bytes +0x96/+0x97 come from the frame tables as in Stg_throwable_launch, Stg_integrate_clamped_velocity steps, Stg_throwable_hit_bounce and the counter +0xC (0x96
 * steps, then state 3) may end the motion, and +0x90..+0x94 get the position (+0x92 less 0x10). */
void Stg_throwable_fly(StgRec *rec);
typedef struct { s32 w[13]; } StgBlk52; /* 0x34 bytes copied word by word */
PS1_LAYOUT(StgBlk52, 0x34);
void Stg_fill_position_effect_19(StgRec *, StgFx *);
/* The hit handler of the record: Contact_move_actor's hit mask (0: nothing happens). With mask bit 0x1000 (a bounce) a vertical speed +0x46 within
 * +-0xA00 stops the record (the six speed halfwords cleared, returns 1), else +0x46 becomes |v * 0xA0| >> 8 and +0x44/+0x48 are halved. The hit
 * effect: in stage 0xB with the height +0x16 = -1 (bounce only) Pool_defer_child_effect_free, sound 0x102 and the effect Stg_fill_position_effect_19 (given Pool_take_small_effect's
 * record even when it is 0); else sound 0xB3 (not for the other mask in that stage case) and an effect record (kind 1, 0x83) that takes the 0x34
 * bytes at +0x88. Contact_reflect_speed gets the speeds and the mask. */
/* Steps the record's speeds and position: the speed halfwords +0x44/+0x46/+0x48 grow by the accelerations +0x4C/+0x4E/+0x50, are clamped to +-0x6000, and the
 * fixed-point position +0x1C/+0x20/+0x24 moves by them << 8. The three halfword self-stores of the position (+0x14..+0x18) are in the original's code. */
void Stg_integrate_clamped_velocity(StgRec *rec);
void St00_defer_record_10C_free_0834(StgRec *rec);
extern u32 St00_watch_handlers[];
void St00_dispatch_watch(ObjHdr *hdr);
extern u32 St00_watch_lists_by_stage[]; /* per stage: the PS1 address of a word table indexed by D_800C1B61 */
extern u8 St00_watch_spawn_pairs[], St00_watch_first_spawn_id[];
void Stg_watch_update(StgRec *);

/* The Stg_watch_init family (same asm, tools/families.py --extent; m7-extfam1 r1): also st13. */
/* The reset of a stage-object record at the start of a stage: byte 0 = 1, bytes 0x1C and 0x1D = -1, the word +0x14 = the entry D_800C1B61 (a signed
 * byte) of the table the current stage's slot of St00_watch_lists_by_stage addresses, +0x18 = 0, the two flag bytes St00_watch_spawn_pairs = -1 and St00_watch_first_spawn_id = 0xFF, the scenario
 * flag of the stage's opening cleared (stages 0: 0x630, 9 and 14: 0x610, 19: 0x620, 20: 0x609, 26: 0x605, 29: 0x604; the others none), byte +8 = 1, and then the
 * state handler Stg_watch_update. MATCHING again since m7-stagerule1 (F301), with the body of its MATCHING st09 sibling Stg_watch_init (0x801178B4): the three -1 bytes
 * are stored through s8 views, which keeps them apart from the 0xFF of St00_watch_first_spawn_id without the parked `none` local (devicelint D4) of the older
 * form. Each case calls Sce_flag_clear itself (the original's cases 9 and 14 keep their own branch). Equivalence test (kept):
 * src/pc/functest/st00_Stg_watch_init.c. */
void Stg_watch_init(StgRec *obj) {
    /* PS1-layout: the word at 0x18 and the bytes 0x1C and 0x1D of the record; the -1 stores are s8 so that they stay apart from the 0xFF below */
    obj->f00 = 1;
    *((s8 *)obj + 0x1D) = -1;
    *((s8 *)obj + 0x1C) = -1;
    *(u32 *)&obj->pos = PS1_P(u32, St00_watch_lists_by_stage[Game_stage[0]])[D_800C1B61[0]];
    STG_SET_HALF_PAIR(obj->pos.z, obj->pos.w, 0, 0);
    *(s8 *)St00_watch_spawn_pairs = -1;
    St00_watch_first_spawn_id[0] = 0xFF;
    switch (Game_stage[0]) {
    case STAGE_OPENING_RUIN:
        Sce_flag_clear(0x630);
        break;
    case STAGE_RUINS:
        Sce_flag_clear(0x610);
        break;
    case STAGE_CARDON_RUINS:
        Sce_flag_clear(0x610);
        break;
    case STAGE_CLOZER_RUINS:
        Sce_flag_clear(0x620);
        break;
    case STAGE_LAKE_RUINS:
        Sce_flag_clear(0x609);
        break;
    case STAGE_MAIN_GATE:
        Sce_flag_clear(0x605);
        break;
    case STAGE_SUB_CITY:
        Sce_flag_clear(0x604);
        break;
    }
    obj->f08 = 1;
    Stg_watch_update(obj);
}

/* MATCHING since m7-fableswarm1 (FUNCTIONAL before); its functest is kept (src/pc/functest/st00_Stg_watch_update.c). */
extern u8 St00_watch_spawn_pairs[], St00_watch_first_spawn_id[];
extern u32 Pool_class20_in_use, Pool_class40_in_use, Pool_class60_in_use, Pool_classE0_in_use;
extern u32 D_801224E0, D_801224DC, D_801224E4, D_801224E8;
s32 Pool_class_of_id(u32 id);
void Sce_flag_set(u32);

/* Walks the record's watch list (StgWatchArea `list`, the word +0x14; entries StgWatch up to the one whose first halfword is -1) with the pairs of bytes St00_watch_spawn_pairs
 * (a slot number of the entry's targets, a code; the list ends at a code of 0xFF, the first code is St00_watch_first_spawn_id, which is 0xFF for an empty list):
 *   - an entry whose key is the area's `key` (the record's signed byte +0x1C): for each pair whose code names one of the four pad classes and whose bit changed
 *     (set in the copy and different now: the bit 31 - (code & 0x1F)), the flag number at +0x14 of the entry's target record `slot` is set (Sce_flag_set);
 *   - another entry, when the player's cell is inside its box ((x >> 9) - x0 below w, same for z): the area's `current` (the record's word +0x18) = the entry's address and
 *     its byte +8 = 2 and, unless byte +0x1C is -1 or St00_watch_first_spawn_id is 0xFF, for each pair of a class: the object Nearobj_lookup_id(code) is
 *     set to state 2 and its handler called, or, when the bit changed, the flag set as above. The handler is picked from the scratchpad tables
 *     0x58 / 0x5C (by the object's bytes +2 and +4), 0x60 and 0x6C (by +2) for the classes 0x20, 0x40, 0x60 and 0xE0.
 * At the end the four pad words are copied to their copies. */
void Stg_watch_update(StgRec *rec) {
    StgWatchArea *watch = (StgWatchArea *)((u8 *)rec + 0x14); /* PS1-layout: the watch record's own fields, three of them used here, also across the calls; the asm keeps this address in its own register (addiu s7,fp,0x14) */
    u32 entry_addr = watch->list; /* the entry's address as stored (KSEG0 or KSEG1): `current` gets the same form */
    u8 *code, *slot;
    /* Two work words, each holding two values in turn (the asm keeps each in one register, $a1 and $v1, for both): the player's cell distances from
     * the box corner (x in work_a, z in work_b), then for a pair the bit number of its code (work_a) and the bits that were set and changed (work_b). */
    u32 work_a, work_b;

    if (PS1_P(StgWatch, entry_addr)->end != -1) {
        do {
            StgWatch *ent = PS1_P(StgWatch, entry_addr);
            s8 key = watch->key; /* the field's own type: read once per entry (one lb), compared sign-extended with the entry's key and with -1 */

            if (ent->key != key) {
                work_a = (Player_work_pos[0] >> 9) - ent->x;
                work_b = (D_800B51C8[0] >> 9) - ent->z;
                if (work_a < ent->w && work_b < ent->h) {
                    if (key != -1 && (slot = St00_watch_spawn_pairs, St00_watch_first_spawn_id[0] != 0xFF)) {
                        code = slot + 1; /* PS1-layout: a pair is two bytes (slot, code); `code` walks the code bytes */
                        do {
                            switch (Pool_class_of_id(*code)) {
                            case 0x20: {
                                StgRec *object = (StgRec *)Nearobj_lookup_id(*code);

                                work_b = (Pool_class20_in_use ^ D_801224E0) & D_801224E0;
                                work_a = *code & 0x1F;
                                if ((work_b & ((1u << 31) >> work_a)) != 0) {
                                    code += 2;
                                    Sce_flag_set(*(u32 *)(PS1_P(u8, ent->targets) + (s8)*slot * 24 + 0x14));
                                    break;
                                }
                                object->f08 = 2;
                                PS1_FN(ObjCall, PS1_P(u32, PS1_P(u32, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x58)))[object->f02])[object->f04])((ObjHdr *)object);
                                code += 2;
                                break;
                            }
                            case 0x40: {
                                StgRec *object = (StgRec *)Nearobj_lookup_id(*code);

                                work_b = (Pool_class40_in_use ^ D_801224DC) & D_801224DC;
                                work_a = *code & 0x1F;
                                if ((work_b & ((1u << 31) >> work_a)) != 0) {
                                    code += 2;
                                    Sce_flag_set(*(u32 *)(PS1_P(u8, ent->targets) + (s8)*slot * 24 + 0x14));
                                    break;
                                }
                                object->f08 = 2;
                                PS1_FN(ObjCall, PS1_P(u32, PS1_P(u32, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x5C)))[object->f02])[object->f04])((ObjHdr *)object);
                                code += 2;
                                break;
                            }
                            case 0x60: {
                                StgRec *object = (StgRec *)Nearobj_lookup_id(*code);

                                work_b = (Pool_class60_in_use ^ D_801224E4) & D_801224E4;
                                work_a = *code & 0x1F;
                                if ((work_b & ((1u << 31) >> work_a)) != 0) {
                                    code += 2;
                                    Sce_flag_set(*(u32 *)(PS1_P(u8, ent->targets) + (s8)*slot * 24 + 0x14));
                                    break;
                                }
                                object->f08 = 2;
                                PS1_FN(ObjCall, PS1_P(u32, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x60)))[object->f02])((ObjHdr *)object);
                                code += 2;
                                break;
                            }
                            case 0xE0: {
                                StgRec *object = (StgRec *)Nearobj_lookup_id(*code);

                                work_b = (Pool_classE0_in_use ^ D_801224E8) & D_801224E8;
                                work_a = *code & 0x1F;
                                if ((work_b & ((1u << 31) >> work_a)) != 0) {
                                    code += 2;
                                    Sce_flag_set(*(u32 *)(PS1_P(u8, ent->targets) + (s8)*slot * 24 + 0x14));
                                    break;
                                }
                                object->f08 = 2;
                                PS1_FN(ObjCall, PS1_P(u32, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x6C)))[object->f02])((ObjHdr *)object);
                                code += 2;
                                break;
                            }
                            default:
                                code += 2;
                                break;
                            }
                            slot += 2;
                        } while (*code != 0xFF);
                    }
                    watch->current = entry_addr;
                    rec->f08 = 2;
                }
            } else if (slot = St00_watch_spawn_pairs, St00_watch_first_spawn_id[0] != 0xFF) {
                code = slot + 1; /* PS1-layout: as above */
                do {
                    switch (Pool_class_of_id(*code)) {
                    case 0x20:
                        work_b = (Pool_class20_in_use ^ D_801224E0) & D_801224E0;
                        work_a = *code & 0x1F;
                        if ((work_b & ((1u << 31) >> work_a)) != 0) {
                            Sce_flag_set(*(u32 *)(PS1_P(u8, ent->targets) + (s8)*slot * 24 + 0x14));
                        }
                        code += 2;
                        break;
                    case 0x40:
                        work_b = (Pool_class40_in_use ^ D_801224DC) & D_801224DC;
                        work_a = *code & 0x1F;
                        if ((work_b & ((1u << 31) >> work_a)) != 0) {
                            Sce_flag_set(*(u32 *)(PS1_P(u8, ent->targets) + (s8)*slot * 24 + 0x14));
                        }
                        code += 2;
                        break;
                    case 0x60:
                        work_b = (Pool_class60_in_use ^ D_801224E4) & D_801224E4;
                        work_a = *code & 0x1F;
                        if ((work_b & ((1u << 31) >> work_a)) != 0) {
                            Sce_flag_set(*(u32 *)(PS1_P(u8, ent->targets) + (s8)*slot * 24 + 0x14));
                        }
                        code += 2;
                        break;
                    case 0xE0:
                        work_b = (Pool_classE0_in_use ^ D_801224E8) & D_801224E8;
                        work_a = *code & 0x1F;
                        if ((work_b & ((1u << 31) >> work_a)) != 0) {
                            Sce_flag_set(*(u32 *)(PS1_P(u8, ent->targets) + (s8)*slot * 24 + 0x14));
                        }
                        code += 2;
                        break;
                    default:
                        code += 2;
                        break;
                    }
                    slot += 2;
                } while (*code != 0xFF);
            }
            entry_addr += sizeof(StgWatch);
        } while (PS1_P(StgWatch, entry_addr)->end != -1);
    }
    D_801224E0 = Pool_class20_in_use;
    D_801224DC = Pool_class40_in_use;
    D_801224E4 = Pool_class60_in_use;
    D_801224E8 = Pool_classE0_in_use;
}

/* MATCHING; its PC behaviour is checked by the native test src/pc/functest/st00_Stg_watch_spawn_list.c (pc_functest). */
extern u8 St00_watch_spawn_pairs[];
u8 *Pool_take_class20_actor(void);
u8 *Pool_take_class40_actor(void);
u8 *Pool_take_class60_actor(void);
u8 *Pool_take_classE0_object(void);

/* A 0x18-byte entry of the stage's spawn list (PS1-layout); the list ends at a first byte of -1. */
typedef struct {
    s8 id;       /* 0x00: becomes the object's byte 0 */
    u8 cls;      /* 0x01: the object class: 0x20, 0x40, 0x60 or 0xE0 (any other: the entry is skipped) */
    u8 b2, b3;   /* 0x02, 0x03: the object's bytes 2 and 3 */
    u8 b4, b5;   /* 0x04, 0x05: its bytes 4 and 5 (classes 0x20 and 0x40 only) */
    u8 pad6;
    u8 b7;       /* 0x07: the object's halfwords +0x56 and +0x5E get it << 4 (classes 0x20, 0x40, 0x60) */
    u32 w8;      /* 0x08: the object's word +0xC */
    s16 x, y, z; /* 0x0C, 0x0E, 0x10: the position */
    u16 pad12;
    u32 flag;    /* 0x14: a scene flag number: when set, the entry is skipped */
} StgSpawnEnt;
PS1_LAYOUT(StgSpawnEnt, 0x18);

/* The header of a stage's spawn list (PS1-layout): the list at +8. */
typedef struct {
    u16 h0, h2;
    u32 pad4;
    u32 list; /* 0x08: the PS1 address of the StgSpawnEnt list */
} StgSpawnHdr;
PS1_LAYOUT(StgSpawnHdr, 12);

/* Every store of an object that the asm follows with a load of the entry (or the object) can alias it: the barrier keeps the C's loads after those stores. */
#define OW(o, off) (*(u32 *)((o) + (off)))
#define OH(o, off) (*(u16 *)((o) + (off)))


/* The part the classes 0x20, 0x40 and 0x60 share, after the bytes 0..5 (PS1-layout: the entry's two words at +0xC, the object's at +0x14.. and +0x2C..). */
#define SPAWN_COMMON(o)                                  \
    OW(o, 0xC) = e->w8;                                  \
    PS1_ORDER();                                         \
    t = (s32)((u32)(s32)e->x << 16);                     \
    OW(o, 0x34) = t;                                     \
    OW(o, 0x1C) = t;                                     \
    PS1_ORDER();                                         \
    t = (s32)((u32)(s32)e->y << 16);                     \
    OW(o, 0x38) = t;                                     \
    OW(o, 0x20) = t;                                     \
    PS1_ORDER();                                         \
    t = (s32)((u32)(s32)e->z << 16);                     \
    OW(o, 0x3C) = t;                                     \
    OW(o, 0x24) = t;                                     \
    PS1_ORDER();                                         \
    *(P8 *)((o) + 0x2C) = *(P8 *)((u8 *)e + 0xC);        \
    PS1_ORDER();                                         \
    *(P8 *)((o) + 0x14) = *(P8 *)((o) + 0x2C);           \
    OH(o, 0x5C) = 0;                                     \
    OH(o, 0x54) = 0;                                     \
    PS1_ORDER();                                         \
    t = e->b7;                                           \
    code = (o)[1];                                       \
    PS1_ORDER();                                         \
    OH(o, 0x60) = 0;                                     \
    OH(o, 0x58) = 0;                                     \
    OH(o, 0x5E) = t << 4;                                \
    OH(o, 0x56) = t << 4;                                \
    PS1_ORDER()
#define SPAWN_B0(o)         \
    (o)[0] = e->id;         \
    PS1_ORDER();            \
    (o)[2] = e->b2;         \
    PS1_ORDER();            \
    (o)[3] = e->b3;         \
    PS1_ORDER()
#define SPAWN_B45(o)        \
    (o)[4] = e->b4;         \
    PS1_ORDER();            \
    (o)[5] = e->b5;         \
    PS1_ORDER()
#define SPAWN_RECORD()      \
    pair[1] = code;         \
    pair[0] = i;            \
    pair += 2

/* Spawns the objects of the stage's list at the start of a stage: for each entry (up to the one whose first byte is -1) whose flag (+0x14) is clear and
 * whose class has a free record in its pool (Pool_take_class20_actor, 98, 18 or 34 for the classes 0x20, 0x40, 0x60, 0xE0), the record gets the entry's bytes
 * 0, 2 and 3 (classes 0x20 and 0x40: also 4 and 5), the word +8 into +0xC, the position (16.16 in +0x1C/+0x20/+0x24 and +0x34/+0x38/+0x3C, and the two words
 * at +0xC and +0x10 as they are in +0x14/+0x18 and +0x2C/+0x30; the class 0xE0: the two words in +0x38/+0x3C and the halfwords in +0x1C/+0x1E/+0x20)
 * and, for the classes 0x20, 0x40, 0x60, the halfwords +0x54, +0x58, +0x5C and +0x60 cleared and +0x56 and +0x5E = (entry byte 7) << 4. The pair
 * (the entry's index in the list, the record's byte 1) is appended to St00_watch_spawn_pairs, which ends with 0xFF, 0xFF. Then the record's bytes 0x1C and 0x1D get
 * the low bytes of the header's halfwords +2 and +0 and its byte +8 = 1.
 * Slot 2 of the watch record's state table St00_watch_handlers (indexed by f08; slot 1 Stg_watch_update). */
void Stg_watch_spawn_list(StgRec *rec) {
    /* PS1-layout: the word +0x18 and the bytes 0x1C and 0x1D of the record */
    s32 i = 0;
    StgSpawnHdr *hdr = PS1_P(StgSpawnHdr, *(u32 *)((u8 *)rec + 0x18)); /* PS1-layout: word at +0x18 */
    StgSpawnEnt *e = PS1_P(StgSpawnEnt, hdr->list);
    u8 *pair = St00_watch_spawn_pairs;
    u8 *w = (u8 *)rec + 0x14;

    if (e->id != -1) {
        do {
            if (Sce_flag_test(e->flag) == 0) {
                switch (e->cls) {
                case 0x20: {
                    u8 *o = Pool_take_class20_actor();
                    if (o != 0) {
                        u32 code;
                        s32 t;

                        SPAWN_B0(o);
                        SPAWN_B45(o);
                        SPAWN_COMMON(o);
                        SPAWN_RECORD();
                    }
                    break;
                }
                case 0x40: {
                    u8 *o = Pool_take_class40_actor();
                    if (o != 0) {
                        u32 code;
                        s32 t;

                        SPAWN_B0(o);
                        SPAWN_B45(o);
                        SPAWN_COMMON(o);
                        SPAWN_RECORD();
                    }
                    break;
                }
                case 0x60: {
                    u8 *o = Pool_take_class60_actor();
                    if (o != 0) {
                        u32 code;
                        s32 t;

                        SPAWN_B0(o);
                        SPAWN_COMMON(o);
                        SPAWN_RECORD();
                    }
                    break;
                }
                case 0xE0: {
                    u8 *o = Pool_take_classE0_object();
                    if (o != 0) {
                        u32 code;
                        /* u16 kept: widening `h` to u32/s32 gives 1 differing line (formlint) */
                        u16 h;

                        SPAWN_B0(o);
                        OW(o, 0xC) = e->w8;
                        PS1_ORDER();
                        *(P8 *)(o + 0x38) = *(P8 *)((u8 *)e + 0xC);
                        PS1_ORDER();
                        h = e->x;
                        code = o[1];
                        OH(o, 0x1C) = h;
                        PS1_ORDER();
                        OH(o, 0x1E) = e->y;
                        PS1_ORDER();
                        OH(o, 0x20) = e->z;
                        PS1_ORDER();
                        SPAWN_RECORD();
                    }
                    break;
                }
                }
            }
            PS1_ORDER();
            e++;
            i++;
        } while (e->id != -1);
    }
    *(s8 *)pair = -1;
    pair[1] = 0xFF;
    PS1_ORDER();
    w[8] = hdr->h2;
    PS1_ORDER();
    w[9] = hdr->h0;
    rec->f08 = 1;
}

extern u32 St00_tile_trigger_handlers[];

/* Per-frame update of the floor trigger (kind table st00 St00_pool_E0_handlers; its state table St00_tile_trigger_handlers holds Stg_tile_trigger_wait; the
 * same code as st09 Stg_tile_trigger_update): runs the state, clears f00 mask 0x02 for kind 0xA (handing the word +0x30 to the stage
 * entry table as the node of entry +0x44) and, with scene flag 0x606, for kind 0x17. Unless scene flag 0x7B0 is set it projects the
 * player's point, the edge point (0x100, 0, 0) turned by the angles at +0x0C/+0x03 and moved to +0x38, and +0x38 itself, and tints
 * the trigger 0x2404040 when the player's projection lies between the other two on screen and its depth is in front of the line
 * through them, else 0x808080 (word +0x40). */
void Stg_tile_trigger_update(ObjHdr *h) {
    StgRec *obj = (StgRec *)h;
    SVECTOR scr_a, scr_b, scr_c, edge;
    VECTOR edge_off, view_a, view_b, view_c;
    MATRIX rot;
    s32 scr_b_x;
    s32 scr_a_x;
    s32 view_c_x;
    s32 view_b_x;
    s32 num;
    s32 den;
    s32 turn;
    s32 ang;

    PS1_FN(StgFn, St00_tile_trigger_handlers[obj->f08])(obj);
    if (obj->f0D == 0xA) {
        obj->f00 &= 0xFD;
        ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[PS1_GET_HALF_PAIR_WORD(obj->vel_x, obj->vel_y)].node = obj->f30;
    }
    if (Sce_flag_test(0x606) != 0 && obj->f0D == 0x17) {
        obj->f00 &= 0xFD;
    }
    if (Sce_flag_test(0x7B0) == 0) {
        edge.vx = 0x100;
        edge.vy = 0;
        edge.vz = 0;
        ((s32 *)&rot)[0] = 0x1000;
        ((s32 *)&rot)[1] = 0;
        ((s32 *)&rot)[2] = 0x1000;
        ((s32 *)&rot)[3] = 0;
        ((s32 *)&rot)[4] = 0x1000;
        turn = obj->f0C * 0x400;
        ang = obj->f03 * 0x800 + 0x800;
        RotMatrixY(turn + ang, &rot);
        ApplyMatrix(&rot, &edge, &edge_off);
        edge_off.vx += obj->f38.x;
        edge.vx = edge_off.vx;
        edge_off.vy += obj->f38.y;
        edge.vy = edge_off.vy;
        edge_off.vz += obj->f38.z;
        edge.vz = edge_off.vz;
        gte_ctc2_rt(MEMMAP_PTR(SCRATCHPAD(0x08)));
        gte_ctc2_tr(MEMMAP_PTR(SCRATCHPAD(0x08)));
        gte_lwc2(0, Player_work_pos, 0);
        gte_lwc2(1, Player_work_pos, 4);
        gte_ld_wait();
        gte_mvmva(1, 0, 0, 0, 0);
        gte_swc2(25, &view_a, 0);
        gte_swc2(26, &view_a, 4);
        gte_swc2(27, &view_a, 8);
        gte_ld_wait();
        gte_rtps();
        gte_swc2(14, &scr_a, 0);
        gte_lwc2(0, &edge, 0);
        gte_lwc2(1, &edge, 4);
        gte_ld_wait();
        gte_mvmva(1, 0, 0, 0, 0);
        gte_swc2(25, &view_b, 0);
        gte_swc2(26, &view_b, 4);
        gte_swc2(27, &view_b, 8);
        gte_ld_wait();
        gte_rtps();
        gte_swc2(14, &scr_b, 0);
        gte_lwc2(0, &obj->f38, 0);
        gte_lwc2(1, &obj->f38, 4);
        gte_ld_wait();
        gte_mvmva(1, 0, 0, 0, 0);
        gte_swc2(25, &view_c, 0);
        gte_swc2(26, &view_c, 4);
        gte_swc2(27, &view_c, 8);
        gte_ld_wait();
        gte_rtps();
        gte_swc2(14, &scr_c, 0);
        view_c_x = view_c.vx;
        view_b_x = view_b.vx;
        if (view_c_x != view_b_x) {
            /* matching form: view_b.vz is read twice, not cached; caching it in a local changes 2 listing lines */
            num = (s32)(((u32)view_c.vz - (u32)view_b.vz) * ((u32)view_a.vx - (u32)view_b_x));
            den = (s32)((u32)view_c_x - (u32)view_b_x);

            if ((s32)((u32)(num / den) + (u32)view_b.vz) < view_a.vz) {
                scr_a_x = scr_a.vx;
                scr_b_x = scr_b.vx;
                /* matching form: scr_c.vx is read twice, not cached; caching it in a local changes 10 listing lines (836 -> 828 B) */
                if ((scr_a_x < scr_b_x && scr_c.vx < scr_a_x) || (scr_b_x < scr_a_x && scr_a_x < scr_c.vx)) {
                    obj->f40 = 0x2404040;
                    return;
                }
            }
        }
    }
    obj->f40 = 0x808080;
}

s32 Stage_hed_find_node(s32);
s32 Map_cell_tile(s16 *);

/* State 0 of the floor trigger's state table (st00 St00_tile_trigger_handlers; run by Stg_tile_trigger_update): sets f00 mask 0x06, builds its
 * Y-turned matrix at +0x18 (f0C << 10), takes the map tile under it (Map_cell_tile, word +0x44), saves that tile's stage-entry
 * node (+0x2C) and the alternate node Stage_hed_find_node gives (+0x30), then goes to Stg_tile_trigger_wait. */
void Stg_tile_trigger_init(StgRec *rec) {
    /* PS1-layout: the words at 0x18..0x30 and 0x44 of the record */
    s32 *w = (s32 *)rec;
    rec->f00 |= 6;
    Table_lookup_entry_stage((u8 *)rec, &rec->f03);
    PS1_SET_HALF_PAIR(rec->pos.z, rec->pos.w, 0x1000, 0);
    w[7] = 0;
    w[8] = 0x1000;
    w[9] = 0;
    w[10] = 0x1000;
    RotMatrixY((s32)((u32)(s32)rec->f0C << 10), (MATRIX *)&w[6]);
    PS1_SET_HALF_PAIR_WORD(rec->vel_x, rec->vel_y, Map_cell_tile((s16 *)&rec->f38));
    rec->f08 += 1;
    w[11] = ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[w[17]].node;
    w[12] = Stage_hed_find_node(*PS1_KUSEG_P(s32, w[11] & PSX_TAG_ADDR_MASK) & ~0x1000);
}

extern u32 Effect_sprite_queue[];
extern u8 St00_tile_trigger_sprite_red_levels[];

/* A state handler of a stage-object record. Event 0x7B1 set, the tile of the player's point (Map_cell_tile) equal to the word +0x44 and the flag
 * 0x7E0 + (signed byte +0xD) clear: state byte +8 = 2, +0xB = 0x10, event 0x7B2 and the sound/effect 0x105 at the record's point (+0x38). Then, with the
 * signed byte +0xD equal to 4, the byte +3 non-zero and the event 0x7E1 set: a 0x28-byte effect record is taken from the primitive buffer (scratchpad 0x70) and
 * queued in Effect_sprite_queue (count Effect_sprite_queue_count, drawn by Effect_draw_queued_sprites): its word +4 is St00_tile_trigger_sprite_red_levels[byte +9] | 0x2E000000 (byte +9 counted up modulo 16), +8 and +0x10 the
 * corner (0x4F80, -0x216, 0x2BF0) as two words, +0xC colour 0x3EC0E0E0, +0x14 0x25E0FF, +0x18 0x20, +0x1C 0xFFE0, +0x20 0, +0x24 0xFFFF. The upper half of the
 * word at +0x10 (bytes +0x12 and +0x13) is stack residue in the original, which never writes the corner's fourth halfword; it is 0 on the host. */
typedef struct {
    u32 w0, w4, w8, wC, w10, w14, w18, w1C, w20, w24;
} Fx28; /* PS1-layout: the 0x28-byte effect record of Effect_sprite_queue */
STATIC_ASSERT(sizeof(Fx28) == 0x28, fx28_size);

/* FAKEMATCH(ps1-split, frame-pad, carry-temp, edited body): the corner's x/y pair is read as one word (PS1_GET_HALF_PAIR_WORD) and its z halfword is stored into a word whose upper half the original leaves unset (PS1_SET_WORD_HALF, PS1_RESIDUE; R1/R2, user 2026-11-19); the frame is 48 bytes larger than the C needs (pad local, refused for MATCHING 2026-11-07); z_word loads corner.vz_word early, is held across the six packet-field stores (wC, w1C, w24, w14, w18, w20) and is used only for the final p->w10 store (a carry temp, [M15]/[M39], refused 2026-11-02; [P3] carry-temp class). Functest: st00_Stg_tile_trigger_wait. */
void Stg_tile_trigger_wait(StgRec *rec) {
    struct {
        s16 vx, vy; /* s16: as s32 fields the function is 13 lines off */
        u32 vz_word; /* vz in the low half */
    } corner;
    s32 pad[12]; /* unused: the original's frame is 48 bytes larger than the C needs */
    Fx28 *p;
    u8 t; /* u8: as u32 or s32 the function is 5 lines off and 368 B */
    u32 x;
    u32 z_word;
    if (Sce_flag_test(0x7B1U) != 0) {
        s32 tile = Map_cell_tile(Player_work_pos);
        if ((s32)PS1_GET_HALF_PAIR_WORD(rec->vel_x, rec->vel_y) == tile && Sce_flag_test(rec->f0D + 0x7E0) == 0) {
            rec->f08 = 2;
            rec->f0B = 0x10;
            Sce_flag_set(0x7B2U);
            Sound_queue_command_at(0x105, &rec->f38);
        }
    }
    if (rec->f0D == 4 && rec->f03 != 0 && Sce_flag_test(0x7E1U) != 0) {
        u32 *prim_ptr = (u32 *)MEMMAP_PTR(SCRATCHPAD(0x70));
        s32 n = Effect_sprite_queue_count;
        u32 a = *prim_ptr;
        p = PS1_P(Fx28, a);
        Effect_sprite_queue[n] = a;
        *prim_ptr = a + 0x28;
        Effect_sprite_queue_count = n + 1;
        PC_HOOK(overlay_sprite, rec, n, p, 0);
        PS1_ORDER(); /* the record may lie on the count word: byte +9 is loaded after the count store */
        t = rec->f09;
        x = St00_tile_trigger_sprite_red_levels[t];
        rec->f09 = (t + 1) & 0xF;
        p->w4 = x | 0x2E000000;
        corner.vx = 0x4F80;
        corner.vy = -0x216;
        PS1_RESIDUE(corner.vz_word);
        PS1_SET_WORD_HALF(corner.vz_word, 0, 0x2BF0);
        p->w8 = PS1_GET_HALF_PAIR_WORD(corner.vx, corner.vy);
        z_word = corner.vz_word;
        p->wC = 0x3EC0E0E0;
        p->w1C = 0xFFE0;
        p->w24 = 0xFFFF;
        p->w14 = 0x25E0FF;
        p->w18 = 0x20;
        p->w20 = 0;
        p->w10 = z_word;
    }
}

/* State 2 of the stage object that Stg_tile_trigger_wait opens (the door: state 1 sets f08 = 2 and f0B = 0x10): each pass the matrix words at +0x18..+0x28 are rebuilt as a scale
 * of 0x1000 whose coefficient at +0x18 is f0B * 0x100 (it counts down with f0B), rotated about Y by (signed byte f0C) * 0x400. When f0B reaches 0: f08 + 1, the flag byte f00
 * loses the mask 0x02, sound 0x185 is played (Sound_queue_command), event 0x7B2 is cleared (Sce_flag_clear) and the IDX entry of the tile in word +0x44 gets the node word +0x30. */
void Stg_tile_trigger_open(StgRec *door) {
    /* PS1-layout: the matrix words at 0x18..0x28 and the words at 0x30 and 0x44 of the record */
    s32 *record_words = (s32 *)door;

    PS1_SET_HALF_PAIR(door->pos.z, door->pos.w, 0x1000, 0);
    record_words[8] = 0x1000;
    record_words[10] = 0x1000;
    record_words[7] = 0;
    record_words[9] = 0;
    *(s16 *)&record_words[6] = (u32)door->f0B << 8;
    RotMatrixY((s32)((u32)(s32)door->f0C << 10), (MATRIX *)&record_words[6]);
    door->f0B -= 1;
    if (door->f0B == 0) {
        door->f08 += 1;
        door->f00 &= 0xFD;
        Sound_queue_command(0x185, 0, 0);
        Sce_flag_clear(0x7B2);
        ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[record_words[17]].node = record_words[12];
    }
}

/* The door's state 3 (after Stg_tile_trigger_open): starts the next phase when event 0x7B0 is set and 0x7B1 is not, or, with 0x7B0 clear, when the player's tile is no longer the one
 * kept in word +0x44 (that arm also clears event 0x7B1 with Sce_flag_clear). The start is the same either way: timer f0B = 0x10, the matrix rebuilt (scale 0x1000, the
 * coefficient at +0x18 set to 0, rotated about Y by f0C), f08 + 1, the mask 0x02 set in the flag byte f00, event 0x7B2 set (Sce_flag_set), sound 0x106 at the door's point
 * (+0x38). (Named from the asm; what the next state does with the phase is for that state.) */
void Stg_tile_trigger_start_close(StgRec *door) {
    /* PS1-layout: the matrix words at 0x18..0x28 and the word at 0x44 of the record */
    s32 *record_words = (s32 *)door;

    if (Sce_flag_test(0x7B0) != 0) {
        if (Sce_flag_test(0x7B1) == 0) {
            door->f0B = 0x10;
            PS1_SET_HALF_PAIR(door->pos.z, door->pos.w, 0x1000, 0);
            record_words[8] = 0x1000;
            record_words[10] = 0x1000;
            record_words[7] = 0;
            record_words[9] = 0;
            *(s16 *)&record_words[6] = 0;
            /* codegen: the original counts f08 up in a block of its own just before the rotation call (a byte temporary stored first); the other forms tried left 8 differing lines */
            {
                u8 next_state = door->f08 + 1;
                door->f08 = next_state;
                RotMatrixY((s32)((u32)(s32)door->f0C << 10), (MATRIX *)&record_words[6]);
            }
            door->f00 |= 2;
            Sce_flag_set(0x7B2);
            Sound_queue_command_at(0x106, &door->f38);
        }
    } else if (record_words[17] != Map_cell_tile((s16 *)Player_work_pos)) {
        door->f0B = 0x10;
        PS1_SET_HALF_PAIR(door->pos.z, door->pos.w, 0x1000, 0);
        record_words[8] = 0x1000;
        record_words[10] = 0x1000;
        record_words[7] = 0;
        record_words[9] = 0;
        *(s16 *)&record_words[6] = 0;
        /* codegen: as in the arm above (the block with the byte temporary before the rotation call) */
        {
            u8 next_state = door->f08 + 1;
            door->f08 = next_state;
            RotMatrixY((s32)((u32)(s32)door->f0C << 10), (MATRIX *)&record_words[6]);
        }
        door->f00 |= 2;
        Sce_flag_set(0x7B2);
        Sound_queue_command_at(0x106, &door->f38);
        Sce_flag_clear(0x7B1);
    }
}

/* State 4 of the floor trigger's state table (st00 St00_tile_trigger_handlers): grows its X scale back from 0 to 0x1000 over 0x10 frames (the
 * halfword +0x18 = (0x10 - f0B) << 8, Y-turned by f0C << 10), the reverse of state 2's shrink; at the end goes to f08 5, plays
 * sound 0x186 and clears scene flag 0x7B2
 * (Sce_flag_clear). docs/emulator.md calls the object a door. */
void Stg_tile_trigger_close(StgRec *door) {
    /* PS1-layout: the matrix words at 0x18..0x28 of the record */
    s32 *record_words = (s32 *)door;

    PS1_SET_HALF_PAIR(door->pos.z, door->pos.w, 0x1000, 0);
    record_words[8] = 0x1000;
    record_words[10] = 0x1000;
    record_words[7] = 0;
    record_words[9] = 0;
    *(s16 *)&record_words[6] = (0x10 - door->f0B) << 8;
    RotMatrixY((s32)((u32)(s32)door->f0C << 10), (MATRIX *)&record_words[6]);
    door->f0B -= 1;
    if (door->f0B == 0) {
        door->f08 += 1;
        Sound_queue_command(0x186, 0, 0);
        Sce_flag_clear(0x7B2);
    }
}

/* The door's state 5: puts the IDX entry of the tile in word +0x44 back to the node kept in word +0x2C by the init (Stg_tile_trigger_init) and returns the door to its
 * state 0. */
void Stg_tile_trigger_restore_node(StgRec *door) {
    /* PS1-layout: the words at 0x2C and 0x44 of the record */
    s32 *record_words = (s32 *)door;

    ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[record_words[17]].node = record_words[11];
    door->f08 = 0;
}

void Stg_scaling_object_init(StgRec *);
void St00_scaling_object_step(StgRec *);

/* An object-loop handler (St00_pool_E0_handlers[2], slot 0x6C): main calls it through ObjCall, the slot is viewed as a StgRec: the object that scales a model about the Y axis; state 0 is the init (Stg_scaling_object_init), later passes run St00_scaling_object_step. */
void Stg_init_or_step_object_e(ObjHdr *h) {
    if (((StgRec *)h)->f08 != 0) {
        St00_scaling_object_step((StgRec *)h);
    } else {
        Stg_scaling_object_init((StgRec *)h);
    }
}

extern u16 St00_scaling_object_point_x[], St00_scaling_object_point_y[], St00_scaling_object_point_z[];

/* The init of the scaling object (Stg_init_or_step_object_e state 0): flags |= 6, the entry lookup of the record (Table_lookup_entry_stage with the key at +3), its point from the table
 * St00_scaling_object_point_x (three halfwords per key), scale kind 100 (f0D, in percent), colour word 0x2C808080 at +0x40, pos.z = 0x1000 with pos.w = 0 (one word store on the
 * PS1, PS1_SET_HALF_PAIR), f20 and f28 = 0x1000, f1C, f24 and f2C..f34 cleared, f08 + 1. */
#ifdef NON_MATCHING
void Stg_scaling_object_init(StgRec *obj) {
    obj->f00 |= 6;
    Table_lookup_entry_stage((u8 *)obj, &obj->f03);
    obj->f38.x = St00_scaling_object_point_x[obj->f03 * 3];
    obj->f38.y = St00_scaling_object_point_y[obj->f03 * 3];
    obj->f38.z = St00_scaling_object_point_z[obj->f03 * 3];
    obj->f0D = 100;
    obj->f40 = 0x2C808080;
    PS1_SET_HALF_PAIR(obj->pos.z, obj->pos.w, 0x1000, 0); /* one word store on the PS1 */
    obj->f1C = 0;
    obj->f20 = 0x1000;
    obj->f24 = 0;
    obj->f28 = 0x1000;
    obj->f2C = 0;
    obj->f30 = 0;
    obj->f34 = 0;
    obj->f08 += 1;
}
#else
/* PS1EXACT(M26): advance the f08 read across independent stores. */
void Stg_scaling_object_init(StgRec *obj) {
    obj->f00 |= 6;
    Table_lookup_entry_stage((u8 *)obj, &obj->f03);
    obj->f38.x = St00_scaling_object_point_x[obj->f03 * 3];
    obj->f38.y = St00_scaling_object_point_y[obj->f03 * 3];
    obj->f38.z = St00_scaling_object_point_z[obj->f03 * 3];
    obj->f40 = 0x2C808080;
    obj->f08++;
    obj->f0D = 100;
    PS1_SET_HALF_PAIR(obj->pos.z, obj->pos.w, 0x1000, 0); /* one word store on the PS1 */
    obj->f1C = 0;
    obj->f20 = 0x1000;
    obj->f24 = 0;
    obj->f28 = 0x1000;
    obj->f2C = 0;
    obj->f30 = 0;
    obj->f34 = 0;
}
#endif

/* Entry 0 of St00_scaling_object_mode_handlers (the sub-state table of the scaling object, indexed by f09): the object takes the sub-state its controller left in f0C. */
void St00_scaling_object_take_queued_substate(StgRec *obj) {
    obj->f09 = obj->f0C;
}

/* Entry 1 of St00_scaling_object_mode_handlers: the scale kind f0D (percent) counts down to 10, then the sub-state and f0C go back to 0. */
void St00_scaling_object_step_toward_10_percent(StgRec *obj) {
    if (obj->f0D != 10) {
        obj->f0D -= 1;
    } else {
        obj->f09 = 0;
        obj->f0C = 0;
    }
}

/* Entry 2 of St00_scaling_object_mode_handlers: the scale kind f0D (percent) counts up to 100, then the sub-state and f0C go back to 0. */
void St00_scaling_object_step_toward_100_percent(StgRec *obj) {
    if (obj->f0D == 100) {
        obj->f09 = 0;
        obj->f0C = 0;
    } else {
        obj->f0D += 1;
    }
}

extern u32 St00_scaling_object_mode_handlers[];

/* The per-pass step of the scaling object: runs the sub-state St00_scaling_object_mode_handlers[f09], then the x and z scale halfwords of the matrix (+0x18 and +0x28) are f0D percent of 0x1000. */
void St00_scaling_object_step(StgRec *obj) {
    /* PS1-layout: the matrix words at 0x18 and 0x28 of the record */
    s32 *record_words = (s32 *)obj;
    s32 scale;

    PS1_FN(StgFn, St00_scaling_object_mode_handlers[obj->f09])(obj);
    scale = (s32)((u32)obj->f0D << 12) / 100;
    *(s16 *)&record_words[6] = scale;
    *(s16 *)&record_words[10] = scale;
}

/* Sixth init-or-step copy, object-loop slot St00_pool_E0_handlers[3] (0x6C), called through ObjCall.
 * At f08 == 0 calls St00_init_object_unit_scale; otherwise Stg_dispatch_subtype.
 * Argument: the object header viewed as a StgRec; no return value. */
void Stg_init_or_step_object_f(ObjHdr *h) {
    if (((StgRec *)h)->f08 != 0) {
        Stg_dispatch_subtype((StgRec *)h);
    } else {
        St00_init_object_unit_scale((StgRec *)h);
    }
}

/* f00 |= 6 (|= 0xE when f03 is 0 or 0xA); when f03 is 8, Table_lookup_entry_stage(rec, 0); the eight words 6..13 (bytes 0x18..0x37) = 0x1000, 0, 0x1000, 0, 0x1000, 0, 0, 0; f08++. */
void St00_init_object_unit_scale(StgRec *rec) {
    u32 f = rec->f00;
    u32 t = rec->f03;
    s32 *w;
    rec->f00 = f | 6;
    if (t == 0 || t == 0xA) {
        rec->f00 = f | 0xE;
    }
    if (rec->f03 == 8) {
        Table_lookup_entry_stage((u8 *)rec, 0);
    }
    w = (s32 *)rec;
    PS1_SET_HALF_PAIR(rec->pos.z, rec->pos.w, 0x1000, 0);
    w[7] = 0;
    w[8] = 0x1000;
    w[9] = 0;
    w[10] = 0x1000;
    w[11] = 0;
    w[12] = 0;
    w[13] = 0;
    rec->f08++;
}

/* The word holding f44 and f46 = 0, state++. */
void St00_init_spin_angle(StgRec *rec) {
    ((StgMove *)rec)->ang.x = 0; /* the 16.16 spin angle over f44/f46 (St00_step_spin_matrix_about_y turns by its upper half) */
    rec->state++;
}

/* The word holding f44 and f46 += 0x91A2B. */
void St00_step_spin_angle(StgRec *rec) {
    ((StgMove *)rec)->ang.x += 0x91A2B;
}

/* Calls the handler St00_spin_matrix_state_handlers[state]; then the eight words 6..13 (bytes 0x18..0x37) = 0x1000, 0, 0x1000, 0, 0x1000, 0, 0, 0; RotMatrixY(f46, the matrix at word 6). */
void St00_step_spin_matrix_about_y(StgRec *rec) {
    /* PS1-layout: the words at 0x18..0x34 of the record */
    s32 *w;
    PS1_FN(StgFn, St00_spin_matrix_state_handlers[rec->state])(rec);
    w = (s32 *)rec;
    PS1_SET_HALF_PAIR(rec->pos.z, rec->pos.w, 0x1000, 0);
    w[7] = 0;
    w[8] = 0x1000;
    w[9] = 0;
    w[10] = 0x1000;
    w[11] = 0;
    w[12] = 0;
    w[13] = 0;
    RotMatrixY(rec->vel_y, (MATRIX *)&w[6]);
}

extern u32 Scene_slot_actors[32]; /* 32 address words, 0x800C4C6C..0x800C4CEB; only slot 0 read here */
SVECTOR *ApplyMatrixSV(MATRIX *m, SVECTOR *v0, SVECTOR *v1); /* v1 = m * v0, halfword vectors in and out (no HLE yet) */

/* Rebuilds the attachment matrix from actor slot 0, with a fixed
 * quarter turn about X and scale. Places it at a fixed offset in
 * the actor's frame and sets the draw colour. */
void St00_step_slot0_offset_attachment(StgRec *rec) {
    /* PS1-layout: the words at 0x18..0x34 of the record hold a MATRIX, the halfwords at 0x38..0x3C a position */
    s32 *words = (s32 *)rec;
    u8 *actor;
    VECTOR scale;
    SVECTOR angles;
    SVECTOR offset;
    MATRIX rotation;
    MATRIX combined;

    if (rec->f0C != 0) {
        Pool_release_small_effect((u8 *)rec);
    }
    actor = PS1_P(u8, Scene_slot_actors[0]); /* PS1-layout: the actor at slot 0 */
    angles.vx = 0x400;
    angles.vy = 0;
    angles.vz = 0;
    RotMatrix(&angles, &rotation);
    MulMatrix0((MATRIX *)(actor + 0x2A0), &rotation, &combined); /* PS1-layout: actor matrix at +0x2A0 */
    /* MulMatrix0 leaves combined's translation alone, so the three words copied to 0x2C..0x34 below are stack contents on the PS1. Nothing uses
     * them: the model draw functions (Model_slot_draw_handlers: Model_draw_placed and the three behind Stg_model_draw_colour_attributes/B2C8/BD48) take the block at +0x14 and use
     * only its +0 head, the rotation at +4..0x15, +0x24 position, +0x2A, +0x2C colour and +0x30 (Model_draw_placed's asm loads 0x18..0x23 of the
     * block only to copy them into stack words it never reads again; measured in Redux, docs/pc-port.md "matrix_trans_zero: measured"), the
     * handlers beside this one that build the same matrix write 0 there (St00_step_spin_matrix_about_y) or leave the old words (St00_set_matrix_at_slot0_actor_midpoint), and no
     * rotation call on the record (RotMatrix, RotMatrixY, ScaleMatrix) touches them. So the PC gives them a defined value. */
    PC_HOOK(matrix_trans_zero, &combined);
    PS1_SET_HALF_PAIR_WORD(rec->pos.z, rec->pos.w, ((s32 *)&combined)[0]);
    words[7] = ((s32 *)&combined)[1];
    words[8] = ((s32 *)&combined)[2];
    words[9] = ((s32 *)&combined)[3];
    words[10] = ((s32 *)&combined)[4];
    words[11] = ((s32 *)&combined)[5];
    words[12] = ((s32 *)&combined)[6];
    words[13] = ((s32 *)&combined)[7];
    scale.vz = 0x8000;
    scale.vy = 0x8000;
    scale.vx = 0x8000;
    ScaleMatrix((MATRIX *)&words[6], &scale);
    angles.vx = 0x50;
    angles.vy = 0;
    angles.vz = -0x140;
    ApplyMatrixSV(&combined, &angles, &offset);
    rec->f38.x = offset.vx + *(u16 *)(actor + 0x198); /* PS1-layout */
    rec->f38.y = offset.vy + *(u16 *)(actor + 0x19A); /* PS1-layout */
    rec->f38.z = offset.vz + *(u16 *)(actor + 0x19C); /* PS1-layout */
    rec->f40 = 0x02808080;
}

/* Builds the record's matrix: a rotation about x by 0x400 (RotMatrix), multiplied by the matrix at +0x2A0 of the actor Scene_slot_actors[0]
 * (MulMatrix0) into the MATRIX at +0x18 and scaled by 0x8000 on every axis (ScaleMatrix). Sets f38 to the midpoint of two halfword
 * position triples of that actor (at +0x1A0 and +0x1B8) and f40 to 0x02808080. */
void St00_set_matrix_at_slot0_actor_midpoint(StgRec *rec) {
    /* PS1-layout: the MATRIX at 0x18 of the record; the actor's halfword positions at 0x1A0..0x1A4 and 0x1B8..0x1BC */
    u8 *actor;
    VECTOR scale;
    SVECTOR angle;
    /* result and product are unused: frame slots shared with the sibling St00_step_slot0_offset_attachment, whose asm frame holds its res and mul live at the
     * same sp+0x28 and sp+0x50 */
    SVECTOR result;
    MATRIX rotation;
    MATRIX product; /* the sibling St00_step_slot0_offset_attachment's slot */

    actor = PS1_P(u8, Scene_slot_actors[0]);
    angle.vx = 0x400;
    angle.vy = 0;
    angle.vz = 0;
    RotMatrix(&angle, &rotation);
    MulMatrix0((MATRIX *)(actor + 0x2A0) /* PS1-layout */, &rotation, (MATRIX *)((u8 *)rec + 0x18)); /* PS1-layout */
    scale.vz = 0x8000;
    scale.vy = 0x8000;
    scale.vx = 0x8000;
    ScaleMatrix((MATRIX *)((u8 *)rec + 0x18), &scale); /* PS1-layout */
    rec->f38.x = (*(s16 *)(actor + 0x1A0) + *(s16 *)(actor + 0x1B8)) / 2; /* PS1-layout */
    rec->f38.y = (*(s16 *)(actor + 0x1A2) + *(s16 *)(actor + 0x1BA)) / 2; /* PS1-layout */
    rec->f38.z = (*(s16 *)(actor + 0x1A4) + *(s16 *)(actor + 0x1BC)) / 2; /* PS1-layout */
    rec->f40 = 0x02808080;
}

/* Class E0 kind 3 (St00_pool_E0_handlers[3]), subtype 0, state 3 of St00_attachment_transform_mode_handlers.
 * All four states use the matrix at 0x18; state 3 sets position and colour.
 * Actor_step_pool_E0 supplies 0x50-byte slots; this layout ends at 0x44. */
typedef struct {
    STG_REC_HEAD_PREFIX
    s32 f10;
    s16 f14, f16;
    MATRIX matrix;
    StgPos position;
    u32 colour;
} St00PointActorRec;
PS1_LAYOUT(St00PointActorRec, 0x44);
STATIC_ASSERT(STG_OFF(St00PointActorRec, matrix) == 0x18, st00_point_matrix);
STATIC_ASSERT(STG_OFF(St00PointActorRec, position) == 0x38, st00_point_position);
STATIC_ASSERT(STG_OFF(St00PointActorRec, colour) == 0x40, st00_point_colour);

/* The matrix at 0x18 becomes the rotation of 0x400 about x (St00_set_matrix_at_slot0_actor_midpoint's rotation without the actor's matrix); the position is the halfwords
 * at 0x180..0x184 of the actor at slot 0 (x less 0x14), the colour 0x02808080. */
/* FAKEMATCH(ps1-split, frame-pad, edited body): named matrix word-store macros (2026-11-19); same-file sibling St00_step_slot0_offset_attachment frame slots retained. Per-kind member casts use form 2 (2026-11-18). */
void St00_place_at_actor_point(StgRec *rec) {
    MATRIX *matrix = &((St00PointActorRec *)rec)->matrix; /* PS1-layout: the record's MATRIX at 0x18..0x37 (St00_set_matrix_at_slot0_actor_midpoint builds it with MulMatrix0) */
    StgRec *actor = PS1_P(StgRec, Scene_slot_actors[0]);
    /* sc, res, rot and mul are unused: frame slots of the same-file sibling St00_step_slot0_offset_attachment, whose asm frame holds its sc, res, rot and mul at
     * the same sp+0x10, sp+0x28, sp+0x30 and sp+0x50, around the same ang at sp+0x20 (local area sp+0x10..0x6F in both) */
    VECTOR scale;
    SVECTOR angle;
    SVECTOR result;
    MATRIX rot;
    MATRIX mul;
    PS1_SET_HALF_PAIR_WORD(matrix->m[0][0], matrix->m[0][1], 0x1000);
    PS1_SET_HALF_PAIR_WORD(matrix->m[1][1], matrix->m[1][2], 0x1000);
    PS1_SET_MATRIX_PAD_WORD(*matrix, 0x1000);
    PS1_SET_HALF_PAIR_WORD(matrix->m[0][2], matrix->m[1][0], 0);
    PS1_SET_HALF_PAIR_WORD(matrix->m[2][0], matrix->m[2][1], 0);
    matrix->t[0] = 0;
    matrix->t[1] = 0;
    matrix->t[2] = 0;
    angle.vx = 0x400;
    angle.vy = 0;
    angle.vz = 0;
    RotMatrix(&angle, matrix);
    ((St00PointActorRec *)rec)->position.x = actor->f180[0].vx - 0x14;
    ((St00PointActorRec *)rec)->position.y = actor->f180[0].vy;
    ((St00PointActorRec *)rec)->position.z = actor->f180[0].vz;
    ((St00PointActorRec *)rec)->colour = 0x02808080;
}

/* Runs the state handler of a stage record: calls the function that the table St00_attachment_transform_mode_handlers holds at the record's byte f09 (offset 0x09), with the record as its argument. */
void St00_dispatch_attachment_transform_phase(StgRec *obj) {
    PS1_FN(StgFn, St00_attachment_transform_mode_handlers[obj->f09])(obj);
}

/* Entry 0 of St00_vertical_jitter_mode_handlers leaves the record unchanged.
 * The next table entry selects St00_step_y_by_scratchpad_parity. */
void St00_idle_vertical_jitter_phase(StgRec *actor) {
}

/* f38.y += 2 when bit 0 of the halfword at SCRATCHPAD(2) is set, else f38.y -= 2. */
void St00_step_y_by_scratchpad_parity(StgRec *rec) {
    if (*(u16 *)MEMMAP_PTR(SCRATCHPAD(2)) & 1) {
        rec->f38.y += 2;
    } else {
        rec->f38.y -= 2;
    }
}

/* The word holding f44 and f46 = f38.y << 16, state++. */
void St00_init_jitter_base_from_y(StgRec *rec) {
    *(s32 *)&rec->vel_x = rec->f38.y << 16; /* PS1-layout: f44 = 0 and f46 = y as one word */
    rec->state++;
}

/* The word holding f44 and f46 += 0x1999A. */
void St00_step_sink_jitter_base(StgRec *rec) {
    *(s32 *)&rec->vel_x += 0x1999A; /* PS1-layout: the 16.16 word at 0x44 (f44, f46) */
}

/* Calls the handler St00_vertical_jitter_state_handlers[state]; then f38.y = f46 + 2 when bit 0 of the halfword at SCRATCHPAD(2) is set, else f46 - 2. */
void St00_step_object_vertical_jitter(StgRec *rec) {
    s32 y;

    PS1_FN(StgFn, St00_vertical_jitter_state_handlers[rec->state])(rec);
    y = rec->vel_y;
    rec->f38.y = y;
    if (*(u16 *)MEMMAP_PTR(SCRATCHPAD(2)) & 1) {
        rec->f38.y = y + 2;
    } else {
        rec->f38.y = y - 2;
    }
}

/* Runs the state handler of a stage record: calls the function that the table St00_vertical_jitter_mode_handlers holds at the record's byte f09 (offset 0x09), with the record as its argument. */
void St00_dispatch_vertical_jitter_phase(StgRec *obj) {
    PS1_FN(StgFn, St00_vertical_jitter_mode_handlers[obj->f09])(obj);
}

/* the eight words 6..13 (bytes 0x18..0x37) = 0x1000, 0, 0x1000, 0, 0x1000, 0, 0, 0. */
void St00_reset_identity_matrix(StgRec *rec) {
    /* PS1-layout: the words at 0x18..0x34 of the record */
    s32 *w = (s32 *)rec;
    PS1_SET_HALF_PAIR(rec->pos.z, rec->pos.w, 0x1000, 0);
    w[7] = 0;
    w[8] = 0x1000;
    w[9] = 0;
    w[10] = 0x1000;
    w[11] = 0;
    w[12] = 0;
    w[13] = 0;
}

/* the eight words 6..13 (bytes 0x18..0x37) = 0x1000, 0, 0x1000, 0, 0x1000, 0, 0, 0; f38.y = the halfword at +0x1BA of the record whose address is Scene_slot_actors[0]; state++. */
void St00_init_identity_matrix_at_actor_height(StgRec *rec) {
    /* PS1-layout: the words at 0x18..0x34 of the record */
    s32 *w = (s32 *)rec;
    PS1_SET_HALF_PAIR(rec->pos.z, rec->pos.w, 0x1000, 0);
    w[7] = 0;
    w[8] = 0x1000;
    w[9] = 0;
    w[10] = 0x1000;
    w[11] = 0;
    w[12] = 0;
    w[13] = 0;
    rec->f38.y = *(u16 *)(PS1_P(u8, Scene_slot_actors[0]) + 0x1BA); /* PS1-layout: a halfword of the actor at slot 0 */
    rec->state++;
}

extern u32 D_8011C9FC[]; /* by the actor's signed byte at 0xE: the address of a byte table indexed by the first byte of the linked object */

/* With a = the record at Scene_slot_actors[0], k = its signed byte f0E, h = its halfword at 0x1BA and d = the byte at address D_8011C9FC[k] + (the byte a->f98 points to):
 * if f38.y is not below h - d, f38.y = h - d and, when rand() % 6 == 0, it calls St00_spawn_effect_random_x(rec). */
void St00_clamp_point_to_actor_height(StgRec *rec) {
    StgRec *a = PS1_P(StgRec, Scene_slot_actors[0]);
    s8 k = a->f0E; /* formlint: local `k`: s8 -> s32 would give 1 differing line */
    u32 l = a->f98;
    s16 h = a->f180[7].vy; /* formlint: local `h`: s16 -> s32 would give 12 differing lines, 168 -> 164 B */
    s32 d = *PS1_P(u8, D_8011C9FC[k] + *PS1_P(u8, l)); /* formlint: local `d`: u8 -> u32 would give 1 differing line */
    if (!(rec->f38.y < h - d)) {
        rec->f38.y = h - d;
        if (rand() % 6 == 0) {
            St00_spawn_effect_random_x(rec);
        }
    }
}

extern u32 St00_identity_matrix_state_handlers[];

/* Runs the state handler of a stage record: calls the function that the table St00_identity_matrix_state_handlers holds at the record's state byte state (offset 0x0A), with the record as its argument. */
/* Calls this record's state-indexed table entry with the record. */
void Stg_dispatch_state_l(StgRec *obj) {
    PS1_FN(StgFn, St00_identity_matrix_state_handlers[obj->state])(obj);
}

extern u32 D_800C4C94; /* entry 3 of D_800C4C88: the address of a stage-object record */

/* The word holding f0C..f0F = 0, state++; the record at D_800C4C94 gets f09 = 1 and state = 0. */
void St00_init_rise_set_scene_obj_mode_1(StgRec *rec) {
    STG_SET_BYTE_QUAD(rec->f0C, rec->f0D, rec->f0E, rec->f0F, 0, 0, 0, 0);
    rec->state++;
    PS1_P(StgRec, D_800C4C94)->f09 = 1;
    PS1_P(StgRec, D_800C4C94)->state = 0;
}

/* The word holding f0C..f0F (16.16) += -0x14000; once it is <= -0x320000: state++ and the record at D_800C4C94 gets f09 = 0 and state = 0.
 * The word is stored back and f38.y = word >> 16. */
void St00_step_vertical_offset_to_minus_32(StgRec *rec) {
    s32 v = *(s32 *)&rec->f0C; /* PS1-layout: f0C..f0F as one 16.16 word */
    v += -0x14000;
    if (v <= -0x320000) {
        rec->state++;
        PS1_P(StgRec, D_800C4C94)->f09 = 0;
        PS1_P(StgRec, D_800C4C94)->state = 0;
    }
    *(s32 *)&rec->f0C = v;
    rec->f38.y = v >> 16;
}

/* Entry 2 of St00_vertical_motion_state_handlers leaves the record unchanged.
 * The dispatcher can keep selecting this entry until its index changes. */
void St00_idle_scene_object_vertical_motion(StgRec *actor) {
}

extern u32 St00_vertical_motion_state_handlers[];

/* Runs the state handler of a stage record: calls the function that the table St00_vertical_motion_state_handlers holds at the record's state byte state (offset 0x0A), with the record as its argument. */
void St00_dispatch_state(StgRec *rec) {
    /* unused frame slot shared with the sibling functions st09:func_8011661C, st0a:Stg_step_woods_partner_turn_away, st0e:func_80106898 (in other stage overlays): the same 40 B frame, registers saved at sp+32, unused local area sp+16..31, sp+36..39 */
    u8 pad[16]; /* unused: the original reserves 16 bytes of frame */
    PS1_FN(StgFn, St00_vertical_motion_state_handlers[rec->state])(rec);
}

/* f0C = 0x12, the word at 0x44 = f38.y << 16, state++. */
void St00_init_descent_from_y(StgRec *rec) {
    rec->f0C = 0x12;
    *(s32 *)&rec->vel_x = rec->f38.y << 16; /* PS1-layout: the word at 0x44 */
    rec->state++;
}

/* The word at 0x44 += 0x14000, f38.y = word >> 16; when rand() % 6 == 0 it calls St00_spawn_effect_random_x(rec); once f38.y > 0: state++. */
void St00_step_descend_to_y0_with_random_fx(StgRec *rec) {
    s32 v = *(s32 *)&rec->vel_x + 0x14000; /* PS1-layout: the word at 0x44 */
    s32 r;
    *(s32 *)&rec->vel_x = v;
    rec->f38.y = v >> 16;
    r = rand();
    if (r % 6 == 0) {
        St00_spawn_effect_random_x(rec);
    }
    if (rec->f38.y > 0) {
        rec->state++;
    }
}

/* State 2 of the state table St00_descent_shake_state_handlers (after St00_step_descend_to_y0_with_random_fx); the same function as St00_step_y_shake_countdown_b (identical asm). */
/* Sets f38.y to -2 when mask 0x01 of the halfword at scratchpad +2 is set, else to 2. Then
 * f0C--; when f0C == 0: f38.y = 0 and state++. */
void St00_step_y_shake_countdown_a(StgRec *rec) {
    if (*(u16 *)MEMMAP_PTR(SCRATCHPAD(2)) & 1) {
        rec->f38.y = -2;
    } else {
        rec->f38.y = 2;
    }
    rec->f0C--;
    if (rec->f0C == 0) {
        rec->f38.y = 0;
        rec->state++;
    }
}

/* Entry 3 of St00_descent_shake_state_handlers leaves the record unchanged.
 * The dispatcher can keep selecting this entry until its index changes. */
void St00_idle_vertical_shake_sequence(StgRec *actor) {
}

/* Runs the state handler of a stage record: calls the function that the table St00_descent_shake_state_handlers holds at the record's state byte state (offset 0x0A), with the record as its argument. */
/* Calls this record's state-indexed table entry with the record. */
void Stg_dispatch_state_m(StgRec *obj) {
    PS1_FN(StgFn, St00_descent_shake_state_handlers[obj->state])(obj);
}

/* Runs the state handler of a stage record: calls the function that the table St00_matrix_motion_mode_handlers holds at the record's byte f09 (offset 0x09), with the record as its argument. */
void St00_dispatch_matrix_motion_phase(StgRec *obj) {
    PS1_FN(StgFn, St00_matrix_motion_mode_handlers[obj->f09])(obj);
}

/* Entry 0 of St00_z_motion_mode_handlers leaves the record unchanged.
 * The next table entry selects Stg_dispatch_state_n. */
void St00_idle_z_motion_phase(StgRec *actor) {
}

/* The word at 0x44 = f38.z << 16, state++. */
void St00_init_z_motion_word(StgRec *rec) {
    *(s32 *)&rec->vel_x = rec->f38.z << 16; /* PS1-layout: the word at 0x44 */
    rec->state++;
}

/* The word at 0x44 += -0x28000, f38.z = word >> 16. */
void St00_step_decrease_z_motion_word(StgRec *rec) {
    s32 v = *(s32 *)&rec->vel_x; /* PS1-layout: the word at 0x44 */
    v += -0x28000;
    *(s32 *)&rec->vel_x = v;
    rec->f38.z = v >> 16;
}

extern u32 St00_z_motion_word_state_handlers[];

/* Runs the state handler of a stage record: calls the function that the table St00_z_motion_word_state_handlers holds at the record's state byte state (offset 0x0A), with the record as its argument. */
/* Calls this record's state-indexed table entry with the record. */
void Stg_dispatch_state_n(StgRec *obj) {
    PS1_FN(StgFn, St00_z_motion_word_state_handlers[obj->state])(obj);
}

/* Runs the state handler of a stage record: calls the function that the table St00_z_motion_mode_handlers holds at the record's byte f09 (offset 0x09), with the record as its argument. */
void St00_dispatch_z_motion_phase(StgRec *obj) {
    PS1_FN(StgFn, St00_z_motion_mode_handlers[obj->f09])(obj);
}

/* Entry 0 of St00_fall_land_mode_handlers leaves the record unchanged.
 * The next table entry selects Stg_dispatch_state_o. */
void St00_idle_landing_phase(StgRec *actor) {
}

/* f0C = 0x12, the word at 0x44 = 0, state++. */
void St00_init_fall_velocity(StgRec *rec) {
    rec->f0C = 0x12;
    *(s32 *)&rec->vel_x = 0; /* PS1-layout: the word at 0x44 */
    rec->state++;
}

void St00_spawn_land_fx(StgRec *rec);
void St00_spawn_fx_at_random_side(StgRec *rec);

/* The word at 0x44 (16.16) grows by 0x14E80 per call and adds its high half to f38.y; once that is positive: St00_spawn_land_fx, the scroll word
 * Camera_motion_pos_y[0] moves by 0x100000 and state++; until then one call in four (rand() & 3) runs St00_spawn_fx_at_random_side. */
void St00_step_fall_to_y0_then_land_fx(StgRec *rec) {
    s32 v = *(s32 *)&rec->vel_x; /* PS1-layout: the word at 0x44 */
    v += 0x14E80;
    *(s32 *)&rec->vel_x = v;
    rec->f38.y += v >> 16;
    if (rec->f38.y > 0) {
        St00_spawn_land_fx(rec);
        Camera_motion_pos_y[0] += 0x100000;
        rec->state++;
    } else {
        if ((rand() & 3) == 0) {
            St00_spawn_fx_at_random_side(rec);
        }
    }
}

/* State 2 of the state table St00_fall_land_state_handlers (after St00_step_fall_to_y0_then_land_fx): the scroll word Camera_motion_pos_y (16.16) loses 0x10; the same function as St00_scroll_back_16_and_advance_b. */
/* Adds 0xFFF00000 to the word Camera_motion_pos_y[0]; state++. */
void St00_scroll_back_16_and_advance_a(StgRec *rec) {
    Camera_motion_pos_y[0] += 0xFFF00000;
    rec->state++;
}

/* State 3 of the state table St00_fall_land_state_handlers; the same function as St00_step_y_shake_countdown_a (identical asm). */
/* Sets f38.y to -2 when mask 0x01 of the halfword at scratchpad +2 is set, else to 2. Then
 * f0C--; when f0C == 0: f38.y = 0 and state++. */
void St00_step_y_shake_countdown_b(StgRec *rec) {
    if (*(u16 *)MEMMAP_PTR(SCRATCHPAD(2)) & 1) {
        rec->f38.y = -2;
    } else {
        rec->f38.y = 2;
    }
    rec->f0C--;
    if (rec->f0C == 0) {
        rec->f38.y = 0;
        rec->state++;
    }
}

/* Entry 4 of St00_fall_land_state_handlers leaves the record unchanged.
 * The dispatcher can keep selecting this entry until its index changes. */
void St00_idle_landing_sequence(StgRec *actor) {
}

extern u32 St00_fall_land_state_handlers[];

/* Runs the state handler of a stage record: calls the function that the table St00_fall_land_state_handlers holds at the record's state byte state (offset 0x0A), with the record as its argument. */
/* Calls this record's state-indexed table entry with the record. */
void Stg_dispatch_state_o(StgRec *obj) {
    PS1_FN(StgFn, St00_fall_land_state_handlers[obj->state])(obj);
}

/* Runs the state handler of a stage record: calls the function that the table St00_fall_land_mode_handlers holds at the record's byte f09 (offset 0x09), with the record as its argument. */
void St00_dispatch_fall_land_phase(StgRec *obj) {
    PS1_FN(StgFn, St00_fall_land_mode_handlers[obj->f09])(obj);
}

/* When f0C != 0: the words at 0x18..0x34 = 0x1000, 0, 0x1000, 0, 0x1000, 0, 0, 0; f40 = 0x808080, f0C = 0, f00 |= 6. */
void St00_reset_display_matrix(StgRec *rec) {
    if (rec->f0C != 0) {
        /* PS1-layout: the identity matrix words at 0x18..0x34 and the colour word at 0x40 of the record */
        s32 *w = (s32 *)rec;
        PS1_SET_HALF_PAIR(rec->pos.z, rec->pos.w, 0x1000, 0);
        w[7] = 0;
        w[8] = 0x1000;
        w[9] = 0;
        w[10] = 0x1000;
        w[11] = 0;
        w[12] = 0;
        w[13] = 0;
        rec->f40 = 0x808080;
        rec->f0C = 0;
        rec->f00 |= 6;
    }
}

/* Entry 0 of St00_texture_scroll_mode_handlers leaves the record unchanged.
 * The next table entry selects Stg_dispatch_state_p. */
void St00_idle_texture_scroll_phase(StgRec *actor) {
}

/* f0E = 0, f0D = 0, state++. */
void St00_step_reset_counters(StgRec *rec) {
    rec->f0E = 0;
    rec->f0D = 0;
    rec->state++;
}

/* Advances two model texture quads every third call and moves to the next state after six texture updates.
 * The signed f0E read and shift by one keep cc1 from spilling the repeated address. */
void St00_step_model_texture_frames(StgRec *rec) {
    u8 *uv;
    rec->f0D++;
    if (rec->f0D == 3) {
        rec->f0D = 0;
        uv = Model_table_entry(*(u32 *)&rec->pos, 0x10001); /* PS1-layout: the word at 0x14 */
        uv[0] = uv[2] = St00_texture_frame_u[(*(s8 *)&rec->f0E) << 1] + 1; /* PS1-layout */
        uv[4] = uv[6] = St00_texture_frame_u[(*(s8 *)&rec->f0E) << 1] + 0x1F; /* PS1-layout */
        uv[1] = St00_texture_frame_v[(*(s8 *)&rec->f0E) << 1] + 0x2F; /* PS1-layout */
        uv[3] = St00_texture_frame_v[(*(s8 *)&rec->f0E) << 1] + 0x10; /* PS1-layout */
        uv[5] = St00_texture_frame_v[(*(s8 *)&rec->f0E) << 1] + 0x3E; /* PS1-layout */
        uv[7] = St00_texture_frame_v[(*(s8 *)&rec->f0E) << 1] + 1; /* PS1-layout */
        uv = Model_table_entry(*(u32 *)&rec->pos, 0x10000); /* PS1-layout: the word at 0x14 */
        uv[0] = uv[2] = St00_texture_frame_u[(*(s8 *)&rec->f0E) << 1] + 0x1F; /* PS1-layout */
        uv[4] = uv[6] = St00_texture_frame_u[(*(s8 *)&rec->f0E) << 1] + 0x3E; /* PS1-layout */
        uv[1] = St00_texture_frame_v[(*(s8 *)&rec->f0E) << 1] + 0x3E; /* PS1-layout */
        uv[3] = St00_texture_frame_v[(*(s8 *)&rec->f0E) << 1] + 1; /* PS1-layout */
        uv[5] = St00_texture_frame_v[(*(s8 *)&rec->f0E) << 1] + 0x2F; /* PS1-layout */
        uv[7] = St00_texture_frame_v[(*(s8 *)&rec->f0E) << 1] + 0x10; /* PS1-layout */
        (*(s8 *)&rec->f0E)++;
        if ((*(s8 *)&rec->f0E) == 6) {
            rec->f0D = 0;
            rec->state++;
        }
    }
}

void St00_spawn_effect_beside_source(StgRec *rec);

/* A tick of the state family after St00_step_model_texture_frames: every seventh call (fD) it clears fD, state++ and moves the scroll word Camera_motion_pos_y[0] by 0x100000;
 * f38.z goes down by 0x49 each call, and one call in four (rand() & 3) runs St00_spawn_effect_beside_source. */
void St00_tick_scroll_and_spawn_side_effects(StgRec *rec) {
    rec->f0D++;
    if (rec->f0D == 7) {
        rec->f0D = 0;
        rec->state++;
        Camera_motion_pos_y[0] += 0x100000;
    }
    rec->f38.z -= 0x49;
    if ((rand() & 3) == 0) {
        St00_spawn_effect_beside_source(rec);
    }
}

/* State 3 of the state table St00_texture_scroll_state_handlers: the scroll word Camera_motion_pos_y (16.16) loses 0x10; the same function as St00_scroll_back_16_and_advance_a. */
/* Adds 0xFFF00000 to the word Camera_motion_pos_y[0]; state++. */
void St00_scroll_back_16_and_advance_b(StgRec *rec) {
    Camera_motion_pos_y[0] += 0xFFF00000;
    rec->state++;
}

/* f0D++, and when it reaches 2: state++; f38.z += 0x20 on every call. */
void St00_step_move_z_two_frames(StgRec *rec) {
    rec->f0D++;
    if (rec->f0D == 2) {
        rec->state++;
    }
    rec->f38.z += 0x20;
}

/* Entry 5 of St00_texture_scroll_state_handlers leaves the record unchanged.
 * The dispatcher can keep selecting this entry until its index changes. */
void St00_idle_texture_scroll_sequence(StgRec *actor) {
}

/* Runs the state handler of a stage record: calls the function that the table St00_texture_scroll_state_handlers holds at the record's state byte state (offset 0x0A), with the record as its argument. */
/* Calls this record's state-indexed table entry with the record. */
void Stg_dispatch_state_p(StgRec *obj) {
    PS1_FN(StgFn, St00_texture_scroll_state_handlers[obj->state])(obj);
}

/* Runs the state handler of a stage record: calls the function that the table St00_texture_scroll_mode_handlers holds at the record's byte f09 (offset 0x09), with the record as its argument. */
void St00_dispatch_texture_scroll_phase(StgRec *obj) {
    PS1_FN(StgFn, St00_texture_scroll_mode_handlers[obj->f09])(obj);
}

/* A state of the same family: puts the record at the position of another scene object. Copies f38.x, f38.y and f38.z
 * from the record at D_800C4C88[f0C] (f28[6] of the scene slot table, include/scene.h). */
void St00_copy_f38_from_indexed_record(StgRec *rec) {
    StgRec *src = PS1_P(StgRec, D_800C4C88[rec->f0C]);
    rec->f38.x = src->f38.x;
    rec->f38.y = src->f38.y;
    rec->f38.z = src->f38.z;
}

/* The landing effect of St00_step_fall_to_y0_then_land_fx (its only caller, once f38.y passes 0): spawns a kind-1, sub-kind-4 effect at the
 * record's f38 x/z position, y 0. */
void St00_spawn_land_fx(StgRec *rec) {
    StgFx *fx;
    fx = (StgFx *)Pool_take_small_effect();
    if (fx != NULL) {
        fx->flag = 1;
        fx->kind = 4;
        fx->f3 = 0;
        fx->f0C = 4;
        fx->f0D = 0;
        /* Carry Q1 (2026-11-11): fx comes from a call and may alias rec. */
        fx->f1C = rec->f38.x;
        fx->f1E = 0;
        fx->f20 = rec->f38.z;
        fx->f08 = 0;
        fx->f09 = 0;
    }
}

/* Spawns a kind-1 effect (sub-kind 3) beside the record: x is f38.x - 0x182 or + 0x182 by a random bit, y is f38.y + (rand() & 0x1FF) - 0xCF,
 * z is f38.z - 0x40 or + 0x40 by a random bit. The first rand() result is not used. */
void St00_spawn_fx_at_random_side(StgRec *rec) {
    StgFx *e;
    s32 x;
    s32 z;
    e = (StgFx *)Pool_take_small_effect();
    if (e != NULL) {
        rand();
        e->flag = 1;
        e->kind = 3;
        e->f3 = 0;
        e->f0C = 3;
        e->f0D = 0;
        e->f0F = 0;
        x = rec->f38.x;
        if (rand() & 1) {
            e->f1C = x - 0x182;
        } else {
            e->f1C = x + 0x182;
        }
        e->f1E = (u16)rec->f38.y + (rand() & 0x1FF) - 0xCF;
        z = rec->f38.z;
        if (rand() & 1) {
            e->f20 = z - 0x40;
        } else {
            e->f20 = z + 0x40;
        }
        e->f08 = 0;
        e->f09 = 0;
    }
}

/* Spawns a kind-1 effect (sub-kind 3) beside the record: x is f38.x - 0x80 when a random bit is set, else f38.x + 0x80, y is f38.y - 0x20, z is f38.z.
 * The first rand() result is not used. */
void St00_spawn_effect_beside_source(StgRec *rec) {
    StgFx *e;
    s32 x;
    e = (StgFx *)Pool_take_small_effect();
    if (e != NULL) {
        rand();
        e->flag = 1;
        e->kind = 3;
        e->f3 = 0;
        e->f0C = 3;
        e->f0D = 0;
        e->f0F = 0;
        x = rec->f38.x;
        if (rand() & 1) {
            e->f1C = x - 0x80;
        } else {
            e->f1C = x + 0x80;
        }
        e->f1E = rec->f38.y - 0x20;
        e->f20 = rec->f38.z;
        e->f08 = 0;
        e->f09 = 0;
    }
}

/* Spawns a kind-1 effect (sub-kind 3) at the record's f38 position, x spread by a random byte (-0x7F..0x80). */
void St00_spawn_effect_random_x(StgRec *rec) {
    StgFx *e;
    e = (StgFx *)Pool_take_small_effect();
    if (e != NULL) {
        e->flag = 1;
        e->kind = 3;
        e->f3 = 0;
        e->f0C = 3;
        e->f0D = 0;
        e->f0F = 1;
        e->f1C = rec->f38.x + (rand() & 0xFF) - 0x7F; /* formlint: mask `& 0xFF` removed would give 1 differing line */
        e->f1E = rec->f38.y;
        e->f20 = rec->f38.z;
        e->f08 = 0;
        e->f09 = 0;
    }
}

/* Entry 6 of St00_attachment_subtype_handlers leaves the record unchanged.
 * The next table entry selects St00_copy_f38_from_indexed_record. */
void St00_idle_attachment_subtype_6(StgRec *actor) {
}

/* Runs the handler of a stage record: calls the function that the table St00_attachment_subtype_handlers holds at the record's byte f03 (offset 0x03), with the record as its argument. */
void Stg_dispatch_subtype(StgRec *rec) {
    PS1_FN(StgFn, St00_attachment_subtype_handlers[rec->f03])(rec);
}

extern u32 St00_shootable_object_handlers[];

/* The per-frame handler of an effect record that has hit points and a colour (called through the object call slot St00_pool_E0_handlers with the record): runs the handler
 * St00_shootable_object_handlers[byte +8] on it (row 0 is Stg_shootable_object_init, the set-up, which moves the byte to 1: Stg_shootable_object_frame_update, the per-frame step; row 2 is St00_defer_classE0_free_4148) and then clears
 * the hit word +0x30, so each frame's damage starts from nothing. */
void Stg_shootable_object_update(ObjHdr *hdr) {
    StgRec *obj = (StgRec *)hdr;

    PS1_FN(StgFn, St00_shootable_object_handlers[obj->f08])(obj);
    obj->f30 = 0;
}

void Stg_shootable_object_frame_update(StgRec *);

/* The set-up of that record (row 0 of St00_shootable_object_handlers): the 3x3 matrix at +0x18 gets 0x1000 on its diagonal and zeros elsewhere, the hit word +0x30 and the word +0x34
 * are cleared, record flag bits 1 and 2 are set, Table_lookup_entry_stage runs on the record, the colour +0x40 is grey 0x808080, the flag halfword +0x2C is 0xE (bit 1: takes
 * damage, bit 2: glow effect, bit 3: colour held grey), the rows move to 1 (+8) and 0 (+9), and the hit points +0x44 are 0x22 when the high nibble of the byte +3 is
 * not 0, else 0xA0. The halfword +0x46 takes the record's +0x3E. Ends with one run of the per-frame step. */
void Stg_shootable_object_init(StgRec *obj) {
    u32 *words;
    s32 variant;

    PS1_SET_HALF_PAIR(obj->pos.z, obj->pos.w, 0x1000, 0);
    obj->f1C = 0;
    obj->f20 = 0x1000;
    obj->f24 = 0;
    obj->f28 = 0x1000;
    obj->f2C = 0;
    obj->f30 = 0;
    obj->f34 = 0;
    obj->f00 |= 6;
    words = (u32 *)((u8 *)obj + 0x2C); /* PS1-layout */
    Table_lookup_entry_stage((u8 *)obj, 0);
    variant = obj->f03 & 0xF0;
    obj->f40 = 0x808080;
    *(s16 *)&obj->f2C = 0xE;
    obj->f08 = 1;
    obj->f09 = 0;
    ((StgStateHw *)obj)->state_f0B = 0;
    obj->vel_x = variant ? 0x22 : 0xA0;
    obj->vel_y = *(u16 *)((u8 *)obj + 0x3E); /* PS1-layout */
    words[1] = 0;
    words[2] = 0;
    Stg_shootable_object_frame_update(obj);
}

s32 Stg_shootable_object_take_hit(StgRec *);
void Hit_queue_test(u8 *, s32, s32, u32);
extern u32 St00_shootable_object_mode_handlers[], St00_shootable_glow_arg7[], St00_shootable_glow_arg4[];

/* The per-frame step of that record (row 1 of St00_shootable_object_handlers): flag bit 3 of +0x2C resets the colour to grey; a random halfword goes to +0x2E; flag bit 1 takes the
 * damage (Stg_shootable_object_take_hit); the state handler St00_shootable_object_mode_handlers[byte +9] runs; and while the record is live (record flag bit 0), any state but 1 calls Hit_queue_test with 5 and
 * -1, and flag bit 2 of +0x2C starts the glow effect Nearobj_append_single on the point lifted by 0x80, the high nibble of +3 picking its two table words St00_shootable_glow_arg4 and
 * St00_shootable_glow_arg7. */
void Stg_shootable_object_frame_update(StgRec *obj) {
    if (*(u16 *)&obj->f2C & 8) {
        obj->f40 = 0x808080;
    }
    ((u16 *)&obj->f2C)[1] = rand();
    if (*(u16 *)&obj->f2C & 2) {
        Stg_shootable_object_take_hit(obj);
    }
    PS1_FN(StgFn, St00_shootable_object_mode_handlers[obj->f09])(obj); /* NEEDED: obj->f09 is read again after this call; the value cached in a local is 19 differing lines */
    if (obj->f00 & 1) {
        if (obj->f09 != 1) {
            Hit_queue_test((u8 *)obj, 5, -1, 0);
        }
        if ((obj->f00 & 1) && (*(u16 *)&obj->f2C & 4)) {
            obj->f38.y = (u16)obj->f38.y - 0x80;
            /* NEEDED: obj->f03 is read twice here; cached in a local it is 17 differing lines, 348 -> 336 B */
            Nearobj_append_single((u8 *)obj + 0x38 /* PS1-layout */, 0xA0, 0, St00_shootable_glow_arg4[obj->f03 >> 4], obj->f01, (u8 *)obj + 0x30 /* PS1-layout */, St00_shootable_glow_arg7[obj->f03 >> 4], 0, 0x80);
            obj->f38.y = (u16)obj->f38.y + 0x80;
        }
    }
}

/* Row 2 of St00_shootable_object_handlers: calls Pool_defer_classE0_free on the record (the call the dying state also makes at its end). */
void St00_defer_classE0_free_4148(StgRec *obj) {
    Pool_defer_classE0_free((u8 *)obj);
}

/* State 0 of St00_shootable_object_mode_handlers (indexed by byte +9), the live state: leaves the record unchanged.
 * Stg_shootable_object_take_hit sets byte +9 to 1 (Stg_shootable_object_die) when its hit points run out. */
void St00_idle_shootable_object_mode(StgRec *actor) {
}

void Contact_clear_carry_links(s32);
extern VECTOR St00_shootable_death_scale[1];

/* State 1 of St00_shootable_object_mode_handlers, the dying state (byte +0xA is its phase, byte +0xC a counter): phase 0 sets the colour grey, clears flag bit 3 of +0x2C, calls Contact_clear_carry_links on
 * the record and spawns a kind-5 effect (0x80, 0x42) at the record's point lifted by 0x80; phase 1 counts +0xC down from 1 and, at 0, moves on with the colour
 * 0x2E808080; phase 2 counts it up to 5 while the colour fades and the matrix scale St00_shootable_death_scale grows by 0x14 times +0xC. At 5 it calls Pool_defer_classE0_free on the record
 * and Stage_pickup_drop_row on its point (the argument 2 when the low nibble of +3 is 1, else the random bit of +0x2E); with the low nibble 1 or 2 it also sets the scene
 * flag Sce_flag_set numbered by +0x46. */
/* FAKEMATCH(ps1-split, D7, edited body): the low half of f2C cleared through PS1_AND_WORD_LO_U16 and its high half read through PS1_GET_WORD_HI_U16 (R1, user 2026-11-19); the &f2C pointer is formed at entry and used after the calls (D7, refused 2026-11-02). Functest st00_Stg_shootable_object_die. */
void Stg_shootable_object_die(StgRec *obj) {
    u32 *flag_hw = &obj->f2C;
    StgFx *e;
    s8 cnt; /* NEEDED: s8; an s32 local changes 8 lines (512 -> 508 B) */

    switch (obj->state) {
    case 0:
        obj->state = 1;
        ((u8 *)obj)[0xC] = 1; /* PS1-layout */
        obj->f40 = 0x808080;
        PS1_AND_WORD_LO_U16(obj->f2C, 0xFFF7);
        Contact_clear_carry_links(PS1_A(obj));
        e = (StgFx *)Pool_take_small_effect();
        if (e != NULL) {
            e->flag = 5;
            e->kind = 0x80;
            e->f3 = 0x42;
            e->pos = obj->f38;
            e->pos.y = (u16)e->pos.y - 0x80;
        }
    case 1:
        cnt = ((u8 *)obj)[0xC] - 1; /* PS1-layout */
        ((u8 *)obj)[0xC] = cnt; /* PS1-layout */
        if (cnt != 0) {
            return;
        }
        obj->state = 2;
        ((u8 *)obj)[0xC] = 1; /* PS1-layout */
        obj->f40 = 0x2E808080;
    case 2:
        ((u8 *)obj)[0xC]++; /* PS1-layout */
        if ((s8)((u8 *)obj)[0xC] == 5) { /* PS1-layout */
            Pool_defer_classE0_free((u8 *)obj);
            if ((obj->f03 & 0xF) == 1) {
                Stage_pickup_drop_row(obj, &obj->f38, 2);
                Sce_flag_set(obj->vel_y);
                return;
            }
            if ((obj->f03 & 0xF) == 2) {
                Sce_flag_set(obj->vel_y);
            }
            Stage_pickup_drop_row(obj, &obj->f38, PS1_GET_WORD_HI_U16(*flag_hw) & 1);
            return;
        }
        obj->f40 += 0xFFDFDFE0;
        St00_shootable_death_scale[0].vx += obj->f0C * 0x14;
        St00_shootable_death_scale[0].vy = St00_shootable_death_scale[0].vz = St00_shootable_death_scale[0].vx;
        ScaleMatrix((MATRIX *)((u8 *)obj + 0x18), St00_shootable_death_scale); /* PS1-layout */
        break;
    }
}

/* The damage taken by that record (called from Stg_shootable_object_frame_update when flag bit 1 of +0x2C is set; always returns 1): the hit word +0x30 gives the damage (low 24 bits)
 * and the source (mask 0x1C000000). No damage: nothing happens; damage from another source: sound 0xA3; else the hit points +0x44 go down by it, at or below 0 the
 * record goes to state 1 (the dying state), clears flag bit 1 and plays 0xA2 (otherwise 0xA0), and the colour +0x40 flashes white. */
s32 Stg_shootable_object_take_hit(StgRec *obj) {
    u32 hit;
    s32 amount;
    s16 hp; /* hp stays s16 (the asm's width): s32 changes 7 differing lines, size 180 -> 176 B (formlint NEEDED) */

    hit = obj->f30;
    amount = hit & 0xFFFFFF;
    if (amount != 0) {
        if (hit & 0x1C000000) {
            hp = (u16)obj->vel_x - amount;
            obj->vel_x = hp;
            if (hp <= 0) {
                obj->f09 = 1;
                ((StgStateHw *)obj)->state_f0B = 0;
                *(u16 *)&obj->f2C &= 0xFFFD;
                Sound_queue_command_at(0xA2, &obj->f38);
            } else {
                Sound_queue_command_at(0xA0, &obj->f38);
            }
            obj->f40 = 0xFFFFFF;
        } else {
            Sound_queue_command_at(0xA3, &obj->f38);
        }
    }
    return 1;
}

extern u32 St00_entry_op_object_handlers[];

/* Dispatches the entry-op record by its state byte at +0x08.
 * St00_entry_op_object_handlers starts by clearing list state, then runs the area-specific op list. */
void St00_dispatch_entry_op_state(ObjHdr *hdr) {
    StgRec *rec = (StgRec *)hdr;
    PS1_FN(StgFn, St00_entry_op_object_handlers[rec->f08])(rec);
}

/* A 16-byte row of the lists the table St00_entry_op_lists addresses: a tag byte (-1 ends the list) and a word at +8 (PS1-layout). */
typedef struct { s8 tag; u8 pad1[7]; u32 f8; u8 padC[4]; } StgRow;
PS1_LAYOUT(StgRow, 0x10);

extern u32 St00_entry_op_lists[];

/* State 0 of the entry-op object (St00_entry_op_object_handlers[0]; state 1 is St00_run_entry_op_list, which runs the list St00_entry_op_lists[D_800C1B61[0]]): sets f08 = 1
 * with f09, state and f0B cleared, then walks the pointer table St00_entry_op_lists (ends at -1): every non-null entry points to a list of
 * 0x10-byte entries ending in tag -1, and each entry's word at +8 (f8, its state byte included) is cleared, so every entry's event can run again. */
void St00_init_entry_op_lists(StgRec *rec) {
    s16 slot; /* asm: `sll v0,a1,16; sra v0,v0,14` sign-extends the s16 counter a1 (stepped by `addiu v0,a1,1`) and scales it for the table index */
    StgRow *row;

    rec->f08 = 1;
    rec->f09 = 0;
    PS1_SET_BYTE_PAIR(rec->state, rec->f0B, 0, 0);
    for (slot = 0; St00_entry_op_lists[slot] != -1; slot++) {
        if (St00_entry_op_lists[slot] != 0) {
            row = PS1_P(StgRow, St00_entry_op_lists[slot]);
            while (row->tag != -1) {
                row->f8 = 0;
                row++;
            }
        }
    }
}

/* A 0x10-byte entry of a stage object's table (PS1-layout; the dispatch of St00_run_entry_op_list steps by 0x10 and passes it): the opcode and the message
 * byte f1 (signed: the prompt handlers St00_step_scene_flag_614_prompt, Stg_step_area_clear_dialog, St00_step_scene_flag_616_prompt and the others hand it to
 * Moji_start_stage_message through `lb`), the offsets from the record's position, then the extents, the state byte the handlers keep at +8 (read signed by the prompt
 * handlers' switches, set by them and by the two stream-cue handlers) and seven bytes: the halfword +0xC is a counter of two handlers that read it with
 * different signedness (St00_step_scene_flag_618_pose_prompt `lh`, St00_step_scene_flag_621_delayed_prompt `lhu`), so it stays padding. */
typedef struct {
    u8 f0;
    s8 message_base;
    s8 ox, oy;
    u16 w, h;
    s8 state;
    u8 pad9[7];
} StgBoxEnt;
PS1_LAYOUT(StgBoxEnt, 0x10);

extern u32 St00_entry_op_lists[], St00_entry_op_handlers[];
typedef void StgOpFn(StgRec *, u8 *);

/* Sets f38.x and f38.y to the halfwords Player_work_pos[0] and D_800B51C8[0] shifted right by 9
 * (arithmetic). Then walks the 0x10-byte entries from the address St00_entry_op_lists[D_800C1B61[0]]
 * until one whose first byte (signed) is -1, calling St00_entry_op_handlers[(s8)first byte](rec, entry)
 * for each. */
void St00_run_entry_op_list(StgRec *rec) {
    u8 *next_entry = PS1_P(u8, St00_entry_op_lists[D_800C1B61[0]]);
    /* Byte opcode: widening changes 25 lines and grows 208 to 228 bytes. */
    u8 opcode;
    u8 *entry;

    rec->f38.x = (s32)((u32)(u16)Player_work_pos[0] << 16) >> 25;
    rec->f38.y = (s32)((u32)(u16)D_800B51C8[0] << 16) >> 25;
    opcode = *next_entry;
    if (*(s8 *)next_entry != -1) {
        do {
            entry = next_entry;
            next_entry += 0x10;
            PS1_FN(StgOpFn, St00_entry_op_handlers[(s8)opcode])(rec, entry);
            opcode = *next_entry;
            entry = next_entry;
        } while (*(s8 *)next_entry != -1);
    }
}

/* Calls Pool_defer_classE0_free(h). */
void St00_defer_classE0_free_45D4(StgRec *h) {
    u8 *record_bytes = (u8 *)h;
    Pool_defer_classE0_free(record_bytes);
}

s32 St00_test_record_in_entry_box(StgRec *, u8 *);
void Cd_enqueue_7_id(u32);

/* Request stream cue 0 in the entry bounds while flag 0x610 is clear. */
void St00_step_scene_flag_610_stream_cue(StgRec *rec, u8 *entry) {
    /* NEEDED: widening the signed state local changes one instruction. */
    s8 state;

    if (Sce_flag_test(0x610) == 0) {
        state = entry[8]; /* PS1-layout */
        if (state < 2) {
            if (state >= 0) {
                if (St00_test_record_in_entry_box(rec, entry) != 0) {
                    ((StgBoxEnt *)entry)->state = 1;
                    Cd_enqueue_7_id(0);
                }
            }
        }
    }
}

s32 Moji_start_stage_message(s32, s32);
extern u32 D_80098A58;
extern u8 D_800B526D;

/* Open the entry prompt when the player reaches its bounds and play the first sound cue.
 * On dismissal, release the prompt, set flag 0x610 and play the second cue. */
void St00_step_scene_flag_610_prompt(StgRec *rec, u8 *entry) {
    if (Sce_flag_test(0x622) == 0 && Sce_flag_test(0x610) == 0) {
        switch ((s8)entry[8]) { /* PS1-layout. NEEDED: removing the signed state cast changes one instruction. */
        case 0:
            if (St00_test_record_in_entry_box(rec, entry) != 0) {
                ((StgBoxEnt *)entry)->state = 1;
                Moji_start_stage_message(0, (s8)entry[1]); /* PS1-layout. NEEDED: removing the signed message cast changes one instruction. */
                D_800B526D |= 0x40;
                Pool_apply_flags(0x27E, 1);
                rec->f00 |= 1;
            }
            break;
        case 1:
            if (!(D_80098A58 & 0x08000000)) {
                Cd_enqueue_7_id(5);
                Sce_flag_set(0x610);
                D_800B526D &= 0xBF;
                Pool_apply_flags(0x27E, 2);
                rec->f00 |= 1;
            }
            break;
        }
    }
}

/* Open the entry message when the player reaches its bounds.
 * On dismissal, request stream cue 6 and set flag 0x612. */
void St00_step_scene_flag_612_prompt(StgRec *rec, u8 *entry) {
    if (Sce_flag_test(0x622) == 0 && Sce_flag_test(0x612) == 0) {
        switch ((s8)entry[8]) { /* PS1-layout. NEEDED: removing the signed state cast changes one instruction. */
        case 0:
            if (St00_test_record_in_entry_box(rec, entry) != 0) {
                ((StgBoxEnt *)entry)->state = 1;
                Moji_start_stage_message(0, (s8)entry[1]); /* PS1-layout. NEEDED: removing the signed message cast changes one instruction. */
            }
            break;
        case 1:
            if (!(D_80098A58 & 0x08000000)) {
                Cd_enqueue_7_id(6);
                Sce_flag_set(0x612);
            }
            break;
        }
    }
}

/* Open the entry message when the player reaches its bounds.
 * Set flag 0x613 when the player dismisses the message. */
void St00_step_scene_flag_613_prompt(StgRec *rec, u8 *entry) {
    if (Sce_flag_test(0x622) == 0 && Sce_flag_test(0x613) == 0) {
        switch ((s8)entry[8]) { /* PS1-layout. NEEDED: removing the signed state cast changes one instruction. */
        case 0:
            if (St00_test_record_in_entry_box(rec, entry) != 0) {
                ((StgBoxEnt *)entry)->state = 1;
                Moji_start_stage_message(0, (s8)entry[1]); /* PS1-layout. NEEDED: removing the signed message cast changes one instruction. */
            }
            break;
        case 1:
            if (!(D_80098A58 & 0x08000000)) {
                Sce_flag_set(0x613);
            }
            break;
        }
    }
}

extern s16 D_800B5206[];

/* Opens one of two messages at the script entry according to the
 * player's facing. Releases the hold and sets flag 0x614 on close. */
void St00_step_scene_flag_614_prompt(StgRec *rec, u8 *entry) {
    if (Sce_flag_test(0x622) == 0 && Sce_flag_test(0x614) == 0) {
        PL_WORK *player = PS1_P(PL_WORK, PS1_A(Player_work));
        switch (((StgBoxEnt *)entry)->state) {
        case 0:
            if (St00_test_record_in_entry_box(rec, entry) != 0) {
                ((StgBoxEnt *)entry)->state = 1;
                if (((D_800B5206[0] - 0x200) & 0xFFF) < 0x400) {
                    Moji_start_stage_message(0, ((StgBoxEnt *)entry)->message_base);
                } else {
                    Moji_start_stage_message(0, ((StgBoxEnt *)entry)->message_base + 1);
                }
                player->fBD |= 0x40;
                Pool_apply_flags(0x27E, 1);
                rec->f00 |= 1;
            }
            break;
        case 1:
            if (!(D_80098A58 & 0x08000000)) {
                Sce_flag_set(0x614);
                PS1_RAM_REF(u8, D_800B526D) &= 0xBF;
                Pool_apply_flags(0x27E, 2);
                rec->f00 |= 1;
            }
            break;
        }
    }
}

/* Request stream cue 0xA in the entry bounds while flag 0x615 is clear. */
void St00_step_scene_flag_615_stream_cue(StgRec *rec, u8 *entry) {
    /* NEEDED: widening the signed state local changes one instruction. */
    s8 state;

    if (Sce_flag_test(0x615) == 0) {
        state = entry[8]; /* PS1-layout */
        if (state < 2) {
            if (state >= 0) {
                if (St00_test_record_in_entry_box(rec, entry) != 0) {
                    ((StgBoxEnt *)entry)->state = 1;
                    Cd_enqueue_7_id(0xA);
                }
            }
        }
    }
}

extern u8 D_8009F108[];

/* Start the area dialogue when the player enters after flag 0x607.
 * Advance the dialogue and set 0x61F once no active slot is in the box. */
void Stg_step_area_clear_dialog(StgRec *rec, u8 *entry) {
    s32 i;
    u8 *slot;

    if (Sce_flag_test(0x60A) == 0) {
        switch (((StgBoxEnt *)entry)->state) {
        case 0:
            if (St00_test_record_in_entry_box(rec, entry) != 0) {
                if (Sce_flag_test(0x607) != 0) {
                    ((StgBoxEnt *)entry)->state = 1;
                    *(u16 *)(entry + 0xC) = 0; /* PS1-layout */
                    Sce_flag_set(0x615);
                    if (Sce_flag_test(0x622) == 0) {
                        Moji_start_stage_message(0, ((StgBoxEnt *)entry)->message_base);
                    }
                }
            }
            break;
        case 1:
            if (!(D_80098A58 & 0x08000000) || Sce_flag_test(0x622) != 0) {
                /* PS1-layout: D_8009F108 is 16 slots of 0x3C0 bytes, the flags in byte 0 and the position at +0x14 */
                i = 0;
                slot = D_8009F108;
                for (; i < 16; i++) {
                    if (slot[0] & 1) {
                        u32 dx = ((s32)((u32)(u16)((StgRec *)slot)->pos.x << 16) >> 25) - ((StgBoxEnt *)entry)->ox;
                        u32 dy = ((s32)((u32)(u16)((StgRec *)slot)->pos.z << 16) >> 25) - ((StgBoxEnt *)entry)->oy;
                        if (dx < ((StgBoxEnt *)entry)->w && dy < ((StgBoxEnt *)entry)->h) {
                            break;
                        }
                    }
                    slot += 0x3C0;
                }
                if (i == 16) {
                    ((StgBoxEnt *)entry)->state = 2;
                    if (Sce_flag_test(0x622) == 0) {
                        Moji_start_stage_message(0, ((StgBoxEnt *)entry)->message_base + 1);
                    }
                    Sce_flag_set(0x61F);
                }
            }
            break;
        case 2:
            if (!(D_80098A58 & 0x08000000) || Sce_flag_test(0x622) != 0) {
                ((StgBoxEnt *)entry)->state = 3;
            }
            break;
        }
    }
}

/* Opens the box prompt once and sets flag 0x616 after it closes.
 * The dismissal requests voice 0xE and advances sound 0x27E. */
void St00_step_scene_flag_616_prompt(StgRec *rec, u8 *trigger) {
    if (Sce_flag_test(0x622) == 0 && Sce_flag_test(0x616) == 0) {
        switch (((StgBoxEnt *)trigger)->state) {
        case 0:
            if (St00_test_record_in_entry_box(rec, trigger) != 0) {
                ((StgBoxEnt *)trigger)->state = 1;
                Moji_start_stage_message(0, ((StgBoxEnt *)trigger)->message_base);
                D_800B526D |= 0x40;
                Pool_apply_flags(0x27E, 1);
                rec->f00 |= 1;
            }
            break;
        case 1:
            if (!(D_80098A58 & 0x08000000)) {
                Cd_enqueue_7_id(0xE);
                Sce_flag_set(0x616);
                D_800B526D &= 0xBF;
                Pool_apply_flags(0x27E, 2);
                rec->f00 |= 1;
            }
            break;
        }
    }
}

/* Opens the box prompt once and sets flag 0x617 after it closes.
 * The dismissal requests voice 7 and advances sound 0x27E. */
void St00_step_scene_flag_617_prompt(StgRec *rec, u8 *trigger) {
    if (Sce_flag_test(0x622) == 0 && Sce_flag_test(0x617) == 0) {
        switch (((StgBoxEnt *)trigger)->state) {
        case 0:
            if (St00_test_record_in_entry_box(rec, trigger) != 0) {
                ((StgBoxEnt *)trigger)->state = 1;
                Moji_start_stage_message(0, ((StgBoxEnt *)trigger)->message_base);
                D_800B526D |= 0x40;
                Pool_apply_flags(0x27E, 1);
                rec->f00 |= 1;
            }
            break;
        case 1:
            if (!(D_80098A58 & 0x08000000)) {
                Cd_enqueue_7_id(7);
                Sce_flag_set(0x617);
                D_800B526D &= 0xBF;
                Pool_apply_flags(0x27E, 2);
                rec->f00 |= 1;
            }
            break;
        }
    }
}

/* Wait for the player pose, then run the prompt that sets scene flag 0x618. */
void St00_step_scene_flag_618_pose_prompt(StgRec *actor, u8 *entry) {
    if (Sce_flag_test(0x622) == 0 && Sce_flag_test(0x618) == 0) {
        switch (((StgBoxEnt *)entry)->state) {
        case 0:
            if (St00_test_record_in_entry_box(actor, entry) != 0 && D_800B51C6[0] == -0xC1) {
                /* s16 kept: widening `pose_frames` to s32 gives 19 differing lines (328 -> 324 B) (formlint) */
                s16 pose_frames = *(s16 *)(entry + 0xC); /* PS1-layout */
                if (pose_frames >= 0x5A) {
                    ((StgBoxEnt *)entry)->state = 1;
                    Moji_start_stage_message(0, ((StgBoxEnt *)entry)->message_base);
                    D_800B526D |= 0x40;
                    Pool_apply_flags(0x27E, 1);
                    actor->f00 |= 1;
                } else {
                    *(s16 *)(entry + 0xC) = pose_frames + 1; /* PS1-layout */
                    return;
                }
            } else {
                *(s16 *)(entry + 0xC) = 0; /* PS1-layout */
                return;
            }
            break;
        case 1:
            if (!(D_80098A58 & 0x08000000)) {
                Cd_enqueue_7_id(0x15);
                Sce_flag_set(0x618);
                D_800B526D &= 0xBF;
                Pool_apply_flags(0x27E, 2);
                actor->f00 |= 1;
            }
            break;
        }
    }
}

/* Open the entry prompt and set the linked flags 0x618 and 0x60B.
 * At dismissal, set flag 0x619 and release the prompt. */
void St00_step_scene_flag_619_prompt(StgRec *rec, u8 *entry) {
    if (Sce_flag_test(0x622) == 0 && Sce_flag_test(0x619) == 0) {
        switch ((s8)entry[8]) { /* PS1-layout. NEEDED: removing the signed state cast changes one instruction. */
        case 0:
            if (St00_test_record_in_entry_box(rec, entry) != 0) {
                ((StgBoxEnt *)entry)->state = 1;
                Moji_start_stage_message(0, (s8)entry[1]); /* PS1-layout. NEEDED: removing the signed message cast changes one instruction. */
                Sce_flag_set(0x618);
                Sce_flag_set(0x60B);
                D_800B526D |= 0x40;
            }
            break;
        case 1:
            if (!(D_80098A58 & 0x08000000)) {
                Sce_flag_set(0x619);
                D_800B526D &= 0xBF;
            }
            break;
        }
    }
}

s32 Record_height_probe(u8 *);

/* Waits for the player to reach the entry and touch the ground before
 * opening its message. Releases the hold and sets flag 0x61A on close. */
void St00_step_scene_flag_61A_prompt(StgRec *rec, u8 *entry) {
    if (Sce_flag_test(0x622) == 0 && Sce_flag_test(0x61A) == 0) {
        switch (((StgBoxEnt *)entry)->state) {
        case 0:
            if (St00_test_record_in_entry_box(rec, entry) != 0) {
                ((StgBoxEnt *)entry)->state = 1;
                D_800B526D |= 0x40;
                Pool_apply_flags(0x256, 1);
                rec->f00 |= 1;
            }
            break;
        case 1:
            if (D_800B51C6[0] == Record_height_probe(Player_work)) {
                ((StgBoxEnt *)entry)->state = 2;
                Moji_start_stage_message(0, ((StgBoxEnt *)entry)->message_base);
                return;
            }
            break;
        case 2:
            if (!(D_80098A58 & 0x08000000)) {
                Sce_flag_set(0x61A);
                D_800B526D &= 0xBF;
                Pool_apply_flags(0x256, 2);
                rec->f00 |= 1;
            }
            break;
        }
    }
}

/* Opens the script prompt and holds player input while it is active.
 * When the prompt closes, sets flag 0x61B and releases the hold. */
void St00_step_scene_flag_61B_prompt(StgRec *rec, u8 *entry) {
    if (Sce_flag_test(0x622) == 0 && Sce_flag_test(0x61B) == 0 && (Sce_flag_test(0x608) == 0 || Sce_flag_test(0x609) == 0)) {
        switch (((StgBoxEnt *)entry)->state) {
        case 0:
            if (St00_test_record_in_entry_box(rec, entry) != 0) {
                ((StgBoxEnt *)entry)->state = 1;
                Moji_start_stage_message(0, ((StgBoxEnt *)entry)->message_base);
                D_800B526D |= 0x40;
                Pool_apply_flags(0x27E, 1);
                rec->f00 |= 1;
            }
            break;
        case 1:
            if (!(D_80098A58 & 0x08000000)) {
                Sce_flag_set(0x61B);
                D_800B526D &= 0xBF;
                Pool_apply_flags(0x27E, 2);
                rec->f00 |= 1;
            }
            break;
        }
    }
}

/* Opens the prompt at the script entry and chooses its message using
 * flag 0x61B. Releases the hold and sets 0x61C when the message closes. */
void St00_step_scene_flag_61C_prompt(StgRec *rec, u8 *entry) {
    if (Sce_flag_test(0x622) == 0 && Sce_flag_test(0x61C) == 0) {
        PL_WORK *player = PS1_P(PL_WORK, PS1_A(Player_work));
        switch (((StgBoxEnt *)entry)->state) {
        case 0:
            if (St00_test_record_in_entry_box(rec, entry) != 0 && (Sce_flag_test(0x608) == 0 || Sce_flag_test(0x609) == 0)) {
                ((StgBoxEnt *)entry)->state = 1;
                if (Sce_flag_test(0x61B) != 0) {
                    Moji_start_stage_message(0, ((StgBoxEnt *)entry)->message_base);
                } else {
                    Moji_start_stage_message(0, ((StgBoxEnt *)entry)->message_base + 1);
                }
                player->fBD |= 0x40;
                Pool_apply_flags(0x27E, 1);
                rec->f00 |= 1;
            }
            break;
        case 1:
            if (!(D_80098A58 & 0x08000000)) {
                Sce_flag_set(0x61C);
                PS1_RAM_REF(u8, D_800B526D) &= 0xBF;
                Pool_apply_flags(0x27E, 2);
                rec->f00 |= 1;
            }
            break;
        }
    }
}

/* Run the prompt for event 0x60E and set scene flag 0x61D. */
void St00_step_scene_flag_61D_prompt(StgRec *actor, u8 *entry) {
    if (Sce_flag_test(0x622) == 0 && Sce_flag_test(0x61D) == 0) {
        switch (((StgBoxEnt *)entry)->state) {
        case 0:
            if (Sce_flag_test(0x60E) != 0) {
                ((StgBoxEnt *)entry)->state = 1;
                Moji_start_stage_message(0, ((StgBoxEnt *)entry)->message_base);
                D_800B526D |= 0x40;
                Pool_apply_flags(0x27E, 1);
                actor->f00 |= 1;
                Sce_flag_clear(0x60E);
            }
            break;
        case 1:
            if (!(D_80098A58 & 0x08000000)) {
                Sce_flag_set(0x61D);
                D_800B526D &= 0xBF;
                Pool_apply_flags(0x27E, 2);
                actor->f00 |= 1;
            }
            break;
        }
    }
}

/* Open the prompt inside the cue bounds and set scene flags 0x61E and 0x622. */
void St00_step_scene_flag_61E_prompt(StgRec *actor, u8 *entry) {
    if (Sce_flag_test(0x622) == 0 && Sce_flag_test(0x61E) == 0) {
        switch (((StgBoxEnt *)entry)->state) {
        case 0:
            if (St00_test_record_in_entry_box(actor, entry) != 0) {
                ((StgBoxEnt *)entry)->state = 1;
                Moji_start_stage_message(0, ((StgBoxEnt *)entry)->message_base);
                D_800B526D |= 0x40;
                Pool_apply_flags(0x27E, 1);
                actor->f00 |= 1;
            }
            break;
        case 1:
            if (!(D_80098A58 & 0x08000000)) {
                Sce_flag_set(0x61E);
                D_800B526D &= 0xBF;
                Pool_apply_flags(0x27E, 2);
                actor->f00 |= 1;
                Sce_flag_set(0x622);
            }
            break;
        }
    }
}

/* Wait for event 0x620 and the cue delay before opening the prompt for flag 0x621. */
void St00_step_scene_flag_621_delayed_prompt(StgRec *actor, u8 *entry) {
    /* PS1-layout: the table entry's halfword counter at +0xC (read as u16 here, as s16 by St00_step_scene_flag_618_pose_prompt: StgBoxEnt leaves it padding) */
    u16 *countdown = (u16 *)(entry + 0xC);

    if (Sce_flag_test(0x621) == 0) {
        switch (((StgBoxEnt *)entry)->state) {
        case 0:
            if (St00_test_record_in_entry_box(actor, entry) != 0) {
                if (Sce_flag_test(0x620) != 0) {
                    ((StgBoxEnt *)entry)->state = 1;
                    D_800B526D |= 0x40;
                    Pool_apply_flags(0x256, 1);
                    actor->f00 |= 1;
                    *countdown = 0x3C;
                }
            }
            Sce_flag_clear(0x620);
            break;
        case 1:
            *countdown = *countdown - 1;
            if ((s16)*countdown < 0) {
                ((StgBoxEnt *)entry)->state = 2;
                Pool_apply_flags(0x20, 1);
                Moji_start_stage_message(0, ((StgBoxEnt *)entry)->message_base);
            }
            break;
        case 2:
            if (!(D_80098A58 & 0x08000000)) {
                Sce_flag_set(0x621);
                D_800B526D &= 0xBF;
                Pool_apply_flags(0x276, 2);
                actor->f00 |= 1;
            }
            break;
        }
    }
}

extern u32 St00_disc_cue_cd_requests[];
extern u32 St00_disc_cue_wait_ticks;

/* Processes a disc cue while flag 0x608 is clear. Waits for the cue's trigger, queues the
 * selected CD request and releases the player flag before setting 0x608. */
void St00_step_script_disc_cue(StgRec *rec, u8 *cue) {
    PL_WORK *player;
    s32 track;

    if (Sce_flag_test(0x608) == 0) {
        player = (PL_WORK *)Player_work;
        switch (((StgBoxEnt *)cue)->state) {
        case 0:
            ((StgBoxEnt *)cue)->state = 1;
            player->fBD |= 0x40;
            /* fall through */
        case 1:
            if (St00_disc_cue_wait_ticks >= 0x3D) {
                if (St00_test_record_in_entry_box(rec, cue) != 0) {
                    ((StgBoxEnt *)cue)->state = 2;
                    Fade_start_task(0xA);
                }
            } else {
                St00_disc_cue_wait_ticks += 1;
            }
            break;
        case 2:
            if (Fade_timer == 0) {
                ((StgBoxEnt *)cue)->state = 3;
                Moji_start_stage_message(0, ((StgBoxEnt *)cue)->message_base);
                Pool_apply_flags(0x2FF, 5);
            }
            break;
        case 3:
            if (!(D_80098A58 & 0x08000000)) {
                ((StgBoxEnt *)cue)->state = 4;
                track = D_80098A58 + 1;
                Cd_enqueue_6(*(u32 *)((u8 *)St00_disc_cue_cd_requests + ((s32)((u32)track << 24) >> 22))); /* PS1-layout */
                Cd_wait_idle();
                player->f170 = track;
                Pool_apply_flags(0x2FF, 0xA);
                Fade_start_task(2);
            }
            break;
        case 4:
            if (Fade_timer == 0) {
                player->fBD &= 0xBF;
                Sce_flag_set(0x608);
            }
            break;
        }
    }
}

/* Is the player's point (the record's position +0x38) inside the entry's box? The entry's signed offsets ox/oy from that point, then the extents w/h, each
 * difference taken as a 16-bit number and compared unsigned: 1 inside, 0 outside. Written as two nested ifs with `return 1`: cc1 turns the inner test into
 * the `sltu` that is returned (the `&&`, `?:`, early-return and result-variable forms give 7 to 21 differing lines, docs/hard/hard-m7-swfix13.md). */
s32 St00_test_record_in_entry_box(StgRec *rec, u8 *entry) {
    StgBoxEnt *box = (StgBoxEnt *)entry;

    if ((u16)(rec->f38.x - box->ox) < box->w) {
        if ((u16)(rec->f38.y - box->oy) < box->h) {
            return 1;
        }
    }
    return 0;
}

extern u32 St00_flag_607_object_handlers[];

/* Dispatches St00_flag_607_object_handlers by the record's state byte at +0x08.
 * The initial handler releases the record if flag 0x607 is set. */
void St00_dispatch_flag_607_object_state(ObjHdr *hdr) {
    StgRec *rec = (StgRec *)hdr;
    PS1_FN(StgFn, St00_flag_607_object_handlers[rec->f08])(rec);
}

/* When flag 0x607 is set, calls Pool_defer_classE0_free(arg0) and returns. Otherwise sets mask 0x06 of
 * f00, calls Table_lookup_entry_stage(arg0, &f03), stores 0x1000, 0, 0x1000, 0, 0x1000 in the words at
 * 0x18..0x28 and f40 = 0x808080. With f03 != 0 it sets f08 = 5. With f03 == 0 it sets f08 = 1,
 * the halfword at 0x20 = 0, the word at 0x44 = Map_cell_tile(&f38), the word at 0x2C = the
 * node of that STAGE_IDX record and the word at 0x30 = Stage_hed_find_node(0x40500). Either way it
 * ends with Sce_flag_clear(0x607). */
void St00_init_object_unless_flag_607(StgRec *rec) {
    /* PS1-layout: the words at 0x18..0x30 and 0x44 of the record */
    s32 *w;
    s32 v;
    if (Sce_flag_test(0x607U) != 0) {
        Pool_defer_classE0_free((u8 *)rec);
        return;
    }
    rec->f00 |= 6;
    Table_lookup_entry_stage((u8 *)rec, &rec->f03);
    w = (s32 *)rec;
    PS1_SET_HALF_PAIR(rec->pos.z, rec->pos.w, 0x1000, 0);
    w[7] = 0;
    w[8] = 0x1000;
    w[9] = 0;
    w[10] = 0x1000;
    rec->f40 = 0x808080;
    if (rec->f03 != 0) {
        rec->f08 = 5;
    } else {
        rec->f08 = 1;
        *(s16 *)&w[8] = 0;
        v = Map_cell_tile((s16 *)&rec->f38);
        PS1_SET_HALF_PAIR_WORD(rec->vel_x, rec->vel_y, v);
        w[11] = ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[v].node;
        w[12] = Stage_hed_find_node(0x40500);
    }
    Sce_flag_clear(0x607);
}

/* A state step of an st00 stage object: once scene flag 0x607 is set, the countdown byte +0x0B = 8, the next state, the sound or effect 0x119 at the
 * point +0x38 (Sound_queue_command_at), and the word +0x30 into the IDX node word of the record numbered by the word +0x44 (St00_step_shrink_y_scale_then_free does the same
 * with +0x2C). */
void St00_wait_flag_607_swap_idx_node(StgRec *obj) {
    /* PS1-layout: the words at 0x30 and 0x44 of the record */
    s32 *words;
    if (Sce_flag_test(0x607U) != 0) {
        obj->f0B = 8;
        obj->f08++;
        Sound_queue_command_at(0x119, &obj->f38);
        words = (s32 *)obj;
        ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[words[17]].node = words[12];
    }
}

void Camera_set_shake_offset(s32 power);

/* A step of an st00 actor with a countdown in the byte +0x0B (St00_wait_flag_607_swap_idx_node sets it to 8 as it advances to this step; the step runs once per frame): decrements it, and when it reaches 0 advances the step
 * byte +0x08, calls Camera_set_shake_offset(0x1E) and starts the sound or effect 0x118 at the position +0x38 (Sound_queue_command_at). Every frame the halfword +0x20 is set to (8 - the count) << 9, so it
 * rises from 0x200 to 0x1000 over the eight frames. The actor identity is unverified. */
void St00_step_grow_y_scale_then_shake(StgRec *rec) {
    rec->f0B--;
    if (rec->f0B == 0) {
        rec->f08++;
        Camera_set_shake_offset(0x1E);
        Sound_queue_command_at(0x118, &rec->f38);
    }
    *(s16 *)&rec->f20 = (8 - rec->f0B) << 9;
}

/* A waiting step of an st00 actor: once the scene flag 0x61F is set, loads the countdown byte +0x0B with 0x40, advances the step byte +0x08, sets the scene flag 0x60A and starts the
 * sound or effect 0x119 at the position +0x38 (Sound_queue_command_at). The actor identity is unverified. */
void St00_wait_flag_61F_set_flag_60A(StgRec *rec) {
    if (Sce_flag_test(0x61FU) != 0) {
        rec->f0B = 0x40;
        rec->f08++;
        Sce_flag_set(0x60A);
        Sound_queue_command_at(0x119, &rec->f38);
    }
}

/* The countdown step that follows St00_wait_flag_61F_set_flag_60A (which loads +0x0B with 0x40): decrements the byte +0x0B; at 0 it calls Sound_key_off_voice(0xF) and Pool_defer_classE0_free on the record (the call the dying
 * state also makes at its end). When the count reaches 0x10 it copies the word +0x2C into the IDX node word of the record numbered by the word +0x44 (St00_wait_flag_607_swap_idx_node stores its word +0x30 the same way). On every frame that does not end the step it sets the halfword +0x20 to the count << 6. The actor identity is unverified. */
void St00_step_shrink_y_scale_then_free(StgRec *obj) {
    /* PS1-layout: the words at 0x2C and 0x44 of the record */
    s32 *record_words;
    /* f0B is read again after the decrement, not cached: a local set right after it, or two locals in the else, give 8 differing lines (148 -> 140 B) */
    obj->f0B--;
    if (obj->f0B == 0) {
        Sound_key_off_voice(0xF);
        Pool_defer_classE0_free((u8 *)obj);
    } else {
        if (obj->f0B == 0x10) {
            record_words = (s32 *)obj;
            ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[record_words[17]].node = record_words[11];
        }
        *(s16 *)&obj->f20 = obj->f0B << 6;
    }
}

/* State step of a stage object: when the player (Player_work_pos/C6/C8) is within 0x3C of the record's point (+0x38) on x and z and within -0xA..0xA0
 * of it in height (each difference offset and compared unsigned), scene flag 0x607 is set, sound/effect 0x11E is queued at the point
 * (Sound_queue_command_at), f0B = 0x10 and the next state.
 * codegen: the limits are locals and the height difference is computed before its limit is set: the original holds 0x78 in a register for the
 * first two tests and loads 0xAA right before the third. 0xAA written in the test gives `sltiu 0xAB` (3 differing lines, 188 -> 184 B); `lim`
 * reused for it, 4 lines (188 -> 184 B); the second local set at the top, 12 lines. The same order as one `||` chain (dy and the limit assigned
 * in its third operand), as nested ifs, or with a block-scoped limit also matches (docs/hard/hard-m7-swfix13.md). */
void St00_wait_player_near_set_flag_607(StgRec *rec) {
    u32 lim = 0x78;
    u32 dy;
    u32 limy;

    if ((u32)(Player_work_pos[0] - rec->f38.x + 0x3C) > lim || (u32)(D_800B51C8[0] - rec->f38.z + 0x3C) > lim) {
        return;
    }
    dy = D_800B51C6[0] - rec->f38.y + 0xA;
    limy = 0xAA;
    if (dy > limy) {
        return;
    }
    Sce_flag_set(0x607);
    Sound_queue_command_at(0x11E, &rec->f38);
    rec->f0B = 0x10;
    rec->f08++;
}

/* The state after St00_wait_player_near_set_flag_607 (which arms the countdown f0B at 0x10 when the player stands within the box near the record): f0B counts down once a pass and at 0 the record
 * goes on to the next state (f08 + 1); the halfword at +0x20 (m11 of the matrix at +0x18, the y scale of the model if that is what it is) follows f0B << 8, from 0x1000 down to 0. */
void St00_step_shrink_y_scale_to_zero(StgRec *obj) {
    obj->f0B--;
    if (obj->f0B == 0) {
        obj->f08++;
    }
    /* f0B is read again, not cached: a local gives 8 differing lines (64 -> 52 B) */
    *(s16 *)&obj->f20 = (u32)obj->f0B << 8; /* PS1-layout: the halfword at +0x20 */
}

/* f08 += 1: steps the record's state byte at +0x08 on. The Stg_advance_record_state family: eleven
 * copies of this body in st00, st02, st05, st06, st16 and st1a (tools/families.py --extent). */
void Stg_advance_record_state(StgRec *h) {
    u8 *record_bytes = (u8 *)h;
    /* PS1-layout: byte counter at +8 of an unidentified record */
    record_bytes[8]++;
}

/* Entry 8 of St00_flag_607_object_handlers leaves the record unchanged.
 * The next table entry selects St00_defer_classE0_free_5E50. */
void St00_idle_flag_607_object_state(StgRec *actor) {
}

/* Hands the record `rec` back to the 0x50-byte actor pool at Pool_classE0_records: one call of Pool_defer_classE0_free, which marks its slot for deferred release (a pending bit, masked by the in-use word) and clears its first byte; Pool_flush_pending_frees frees the slot later. */
void St00_defer_classE0_free_5E50(StgRec *rec) {
    Pool_defer_classE0_free((u8 *)rec);
}

extern u32 St00_flagged_ruin_object_handlers[]; /* per state byte +8: the PS1 code address of the state's handler */

/* Dispatches St00_flagged_ruin_object_handlers by the record's state byte at +0x08.
 * Its initial handler branches on variant and the ruin flags 0x608 and 0x609. */
void St00_dispatch_flagged_ruin_object_state(ObjHdr *hdr) {
    StgRec *rec = (StgRec *)hdr;

    PS1_FN(StgFn, St00_flagged_ruin_object_handlers[rec->f08])(rec);
}

typedef struct { u8 b[8]; } Eight; /* PS1-layout, 8 bytes at byte alignment: the copy is two lwl/lwr pairs */
PS1_LAYOUT(Eight, 8);
typedef struct { s32 w0, w1, w2, w3; } StgCell; /* PS1-layout, 16 bytes */
PS1_LAYOUT(StgCell, 16);
/* PS1_COPY_BYTES8_WORDS reads w2 and w3 as one adjacent pair. */
STATIC_ASSERT(STG_OFF(StgCell, w3) == STG_OFF(StgCell, w2) + 4, st00_cell_w2_w3_adjacent);
extern u32 St00_ruin_image_keys[];
extern u8 St00_ruin_low_variant_f10[], St00_ruin_high_variant_f10[];
extern u8 St00_ruin_saved_model_entries[], St00_ruin_saved_model_byte2[], St00_ruin_saved_model_byte4[], St00_ruin_saved_model_byte6[]; /* 16 entries of 8 bytes: four halfword-spaced byte fields at +0, +2, +4, +6 */
extern u16 St00_ruin_saved_palette[];
extern StgCell D_80122620[];

/* The init of an actor slot of this overlay (state 0 of St00_flagged_ruin_object_handlers; the key is the byte at +3): flags |= 6. A key >= 0x80 is released (Pool_defer_classE0_free) when both scene
 * events 0x608 and 0x609 are set, a smaller one when event 0x608 (0x609 if key & 0x1F) is set. The rest is the set-up of the record: the entry lookup, the matrix,
 * the two small tables, and for keys >= 0x80 state 5 with the IDX tile of the point. */
#define W(n) (((s32 *)obj)[n])
/* Sets mask 0x06 of f00. With f03 >= 0x80, a return after Pool_defer_classE0_free(obj) when flags 0x608
 * and 0x609 are both set, else Table_lookup_entry_stage(obj, 1), f40 = 0x2808080, f10 = the address of
 * St00_ruin_high_variant_f10. With f03 < 0x80, a return after Pool_defer_classE0_free(obj) when flag 0x608 (0x609 when
 * f03 & 0x1F) is set, else f09 = 0, Table_lookup_entry_stage(obj, 0), f40 = 0x808080, f10 = the address
 * of St00_ruin_low_variant_f10. Then stores 0x1000, 0, 0x1000, 0, 0x1000 in the words at 0x18..0x28 (f03 <
 * 0x80 also puts 0x200 in the low halfword of the words at 0x18, 0x20, 0x28 and lowers f38.y
 * by 0x20), RotMatrixY((f03 & 0x60) << 5) on that matrix and zeroes the four words of
 * D_80122620[f03 & 1]. With f03 >= 0x80, f03 == 0x81 first copies 16 model table entries into
 * St00_ruin_saved_model_entries and 0x19 halfwords into St00_ruin_saved_palette; then f08 = 5, state = 0, mask 0x40 of f00
 * set, and when f03 & 0x4F the words at 0x44, 0x0C, 0x2C get the tile index, its STAGE_IDX
 * node and Stage_hed_find_node(St00_ruin_image_keys[f03 & 0xF]). With f03 < 0x80, f08 = 1 and state = 0x64.
 * Ends with the word at 0x48 = (rand() & 7) * 3. */
void Stg_init_flagged_ruin_object(StgRec *obj) {
    /* PS1-layout: the words at 0x0C, 0x14 (the model's address), 0x18..0x28, 0x2C, 0x44 and 0x48 of the record */
    u32 key;
    u32 event;

    obj->f00 |= 6;
    if (obj->f03 >= 0x80) {
        if (Sce_flag_test(0x608) != 0 && Sce_flag_test(0x609) != 0) {
            Pool_defer_classE0_free((u8 *)obj);
            return;
        }
        key = 1;
        Table_lookup_entry_stage((u8 *)obj, (u8 *)&key);
        obj->f40 = 0x2808080;
        obj->f10 = PS1_A(St00_ruin_high_variant_f10);
    } else {
        event = 0x608;
        if (obj->f03 & 0x1F) {
            event = 0x609;
        }
        if (Sce_flag_test(event) != 0) {
            Pool_defer_classE0_free((u8 *)obj);
            return;
        }
        key = 0;
        obj->f09 = 0;
        Table_lookup_entry_stage((u8 *)obj, (u8 *)&key);
        obj->f40 = 0x808080;
        obj->f10 = PS1_A(St00_ruin_low_variant_f10);
    }
    W(6) = 0x1000;
    W(7) = 0;
    W(8) = 0x1000;
    W(9) = 0;
    W(10) = 0x1000;
    if (obj->f03 < 0x80) {
        *(s16 *)&W(10) = 0x200;
        *(s16 *)&W(8) = 0x200;
        *(s16 *)&W(6) = 0x200;
        *(u16 *)&obj->f38.y = *(u16 *)&obj->f38.y - 0x20;
    }
    RotMatrixY((obj->f03 & 0x60) << 5, (MATRIX *)&W(6));
    D_80122620[obj->f03 & 1].w0 = 0;
    D_80122620[obj->f03 & 1].w1 = 0;
    D_80122620[obj->f03 & 1].w2 = 0;
    D_80122620[obj->f03 & 1].w3 = 0;
    if (obj->f03 >= 0x80) {
        if (obj->f03 == 0x81) {
            u32 m, tbl;

            key = 0;
            do {
                *(Eight *)(St00_ruin_saved_model_entries + key * 8) = *(Eight *)Model_table_entry(W(5), key | 0x10000);
                key++;
            } while (key < 0x10);
            m = *PS1_P(u32, W(5) + 0x70);
            key = 0;
            tbl = *PS1_P(u32, m + 0x24);
            do {
                u32 k = key;
                key++;
                St00_ruin_saved_palette[k] = *PS1_P(u16, tbl + k * 8 + 2);
            } while (key < 0x19);
        }
        obj->f08 = 5;
        obj->state = 0;
        obj->f00 |= 0x40;
        if (obj->f03 & 0x4F) {
            W(17) = Map_cell_tile((s16 *)&obj->f38);
            W(3) = ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[W(17)].node;
            W(11) = Stage_hed_find_node(St00_ruin_image_keys[obj->f03 & 0xF]);
        }
    } else {
        obj->f08 = 1;
        obj->state = 0x64;
    }
    W(18) = (rand() & 7) * 3;
}
#undef W


/* A per-pass handler of a breakable stage object (the cell D_80122620[key & 1] collects the hits, 24 bits of damage in its first word, bit 29 a kill): the colour
 * word +0x40 flashes; a selection of this object (the player's PL_WORK.f184) is released with event 0x60E, and event 0x61D drops it; the hits come off the hit points in byte +0xA, and
 * when they are used up or the kill bit is set it turns (the heading word +0x30 from the recorded hit direction unless its 4th halfword is set), counts
 * f08 up and sets the event 0x608 (0x609 if key & 0x1F); else the cell is cleared. At the end the effect Nearobj_append_single and Hit_queue_test are started on the object. */
/* FAKEMATCH(ps1-split, D7, edited body): PS1_COPY_BYTES8_WORDS, PS1_COPY_BYTES8_VIEW, PS1_GET_BYTES_S16, PS1_GET_BYTES_HALF, PS1_SET_BYTES_HALF and PS1_SET_WORD_SCALAR (R1, 2026-11-19); selected-player address retained across calls (refused 2026-10-26). Functest st00_Stg_step_breakable_ruin_hit. */
void Stg_step_breakable_ruin_hit(StgRec *obj) {
    /* PS1-layout: the word at +0x30 of the record */
    Ps1Bytes8_ pos;
    u32 hit;
    u32 *sel;

    hit = D_80122620[obj->f03 & 1].w0 & 0x00FFFFFF; /* the low 24 bits are the damage; not an OT link */
    if (hit != 0) {
        obj->f40 = 0x00FFFFFF;
    } else {
        obj->f09--;
        if (obj->f09 == 0) {
            obj->f09 = ((rand() & 8) + 1) * 2;
            obj->f40 = 0xFFC080;
            Sound_queue_command_at(0x11C, &obj->f38);
        } else {
            obj->f40 = 0x808080;
        }
    }
    sel = &((PL_WORK *)Player_work)->f184;
    if (*sel == PS1_A(obj)) {
        Sce_flag_set(0x60E);
        *sel = 0;
        obj->f10 = 0;
    }
    if (Sce_flag_test(0x61D) != 0) {
        *sel = 0;
        obj->f10 = 0;
    }
    if ((s32)(obj->state - hit) < 0 || (D_80122620[obj->f03 & 1].w0 & 0x20000000)) {
        PS1_COPY_BYTES8_WORDS(pos, D_80122620[obj->f03 & 1].w2, D_80122620[obj->f03 & 1].w3);
        if (PS1_GET_BYTES_S16(&pos.b[6]) == 0) {
            PS1_SET_WORD_SCALAR(obj->f30, -ratan2(PS1_GET_BYTES_S16(&pos.b[0]), -PS1_GET_BYTES_S16(&pos.b[4])));
        }
        obj->f0B = 0x10;
        obj->f40 = 0x808080;
        obj->f08++;
        Sound_queue_command_at(0xA2, &obj->f38);
        if (obj->f03 & 0x1F) {
            Sce_flag_set(0x609);
        } else {
            Sce_flag_set(0x608);
        }
    } else {
        obj->state = obj->state - hit;
        D_80122620[obj->f03 & 1].w0 = 0;
        if (hit != 0) {
            Sound_queue_command_at(0xA0, &obj->f38);
        }
    }
    PS1_COPY_BYTES8_VIEW(pos, obj->f38);
    PS1_SET_BYTES_HALF(&pos.b[2], PS1_GET_BYTES_HALF(&pos.b[2]) - 0x28);
    Nearobj_append_single(pos.b, 0x50, 0, 0x8000, obj->f01, (u8 *)&D_80122620[obj->f03 & 1], 0x4000000, 0x800000, 0);
    Hit_queue_test((u8 *)obj, 5, -1, 0);
}

/* The tipping-over state of a breakable stage object (the state after Stg_step_breakable_ruin_hit's hit turn, which sets the countdown f0B to 0x10): the matrix at +0x18 is
 * rebuilt every pass as an identity turned by the heading +0x30 (and by bits 5..6 of f03), tipped over by an angle whose cosine is 0x1000 - 16 * elapsed^2 (elapsed =
 * 0x10 - f0B, so the tip is computed for elapsed 0 to 15 and the last pass, with f0B at 1, has the cosine 0x1F0: nearly flat, the elapsed-16 pose is never built) and scaled to
 * one eighth (0x200 in 4.12 on all three axes). When f0B reaches 0 it is reset to 8, f08 goes up and three effects
 * (kind 1, sub-kind 0x83) are spawned in a row along the heading, one step (sin/cos of the heading << 6) apart, 0x10 below the record's position. */
/* PS1EXACT(P5/M34/D5): The matrix translation overlaps the live heading at +0x30. pad[8] shapes the frame. */
void Stg_breakable_tip_over(StgRec *obj) {
    /* PS1-layout: the MATRIX at 0x18 of the record */
    MATRIX *mat;
    u32 *w;
    VECTOR sc;
    s32 pad[8]; /* codegen: reserves the 0x20 bytes of frame the original has */
    s32 elapsed;
    s32 cosTilt;
    s32 i;
    StgFx *fx;

    mat = (MATRIX *)((u8 *)obj + 0x18); /* PS1-layout */
    w = (u32 *)mat;
    w[0] = 0x1000;
    w[1] = 0;
    w[2] = 0x1000;
    w[3] = 0;
    w[4] = 0x1000;
    RotMatrixY((obj->f03 & 0x60) << 5, mat);
    RotMatrixY(-obj->f30, mat);
    elapsed = 0x10 - obj->f0B;
    cosTilt = 0x1000 - (elapsed * 0x10) * elapsed;
    RotMatrixX(ratan2(SquareRoot0(0x01000000 - cosTilt * cosTilt), cosTilt), mat);
    RotMatrixY(obj->f30, mat);
    sc.vz = 0x200;
    sc.vy = 0x200;
    sc.vx = 0x200;
    ScaleMatrix(mat, &sc);
    obj->f0B--;
    if (obj->f0B == 0) {
        obj->f0B = 8;
        obj->f08++;
        for (i = 0; i < 3; i++) {
            fx = (StgFx *)Pool_take_small_effect();
            if (fx != NULL) {
                fx->flag = 1;
                fx->kind = 0x83;
                fx->f3 = 2;
                fx->f1C = obj->f38.x - ((((s32)((u32)rsin(obj->f30) << 6)) * i) >> 12);
                fx->f1E = obj->f38.y - 0x10;
                fx->f20 = obj->f38.z - ((((s32)((u32)rcos(obj->f30) << 6)) * i) >> 12);
            }
        }
    }
}

/* main's StgFx_countdown_next is the same code.
 * A wait state of the object Stg_breakable_tip_over tips over (the state after it, in its f08 order): the countdown f0B (8 after the tipping) runs down once a pass, and at 0 the
 * object goes on to the next state (f08 + 1). */
void Stg_fx_countdown_next(StgRec *obj) {
    obj->f0B--;
    if (obj->f0B == 0) {
        obj->f08++;
    }
}

/* The state that follows Stg_fx_countdown_next's wait: spawns one kind-5 effect (0x80, 0x82) at the record's position moved back along the heading +0x30 by 100 (x and z by
 * sin/cos, the height unchanged) and sets f08 to 9. */
void St00_spawn_kind5_fx_behind_heading(StgRec *obj) {
    StgFx *fx;

    fx = (StgFx *)Pool_take_small_effect();
    if (fx != NULL) {
        fx->flag = 5;
        fx->kind = 0x80;
        fx->f3 = 0x82;
        fx->pos.x = obj->f38.x - ((rsin(obj->f30) * 100) >> 12);
        fx->pos.y = obj->f38.y;
        fx->pos.z = obj->f38.z - ((rcos(obj->f30) * 100) >> 12);
    }
    obj->f08 = 9;
}

void Model_table_entry_set(u32 model, u32 index, u8 *entry);
/* codegen: the original ORs its colour and index words through a helper that was inlined (found by the permuter); written as an inline function it gets the target's registers */
static inline int or_word(u32 a, int b) {
    return a | b;
}

/* A per-pass handler of the actor slot of Stg_init_flagged_ruin_object (key 0xA0 pulses the model: byte +0xA counts up by 2 and wraps at 0x40, the 16 colour entries of the model
 * tables St00_ruin_saved_model_entries.. are brightened by it into Model_table_entry_set and the 25 palette halfwords of the model are jittered by rand); flickers the colour word +0x40 and counts
 * the word +0x48 up; with both scene events 0x608 and 0x609 set the record's IDX tile gets the node back and the slot goes on to the next state (f08 + 1, f0B = 8). */
#define W(n) (((s32 *)obj)[n])
/* With f03 == 0xA0, state += 2 (wrapped to 0 once it reaches 0x40) and the 16 model table
 * entries (via Model_table_entry_set) get the bytes 0, 2, 4, 6 of St00_ruin_saved_model_entries's copies plus
 * state, then 0x19 halfwords of the model's table are set to St00_ruin_saved_palette[k] - ((rand() & 7) -
 * 4). Always increments the word at 0x48. When flag 0x608 or 0x609 is set: if both are set it
 * writes the word at 0x2C into the node of record [word 0x44] when f03 & 0x4F, then sets f0B = 8
 * and f08++; either way f40 = 0x02000000 | shade in the three color bytes with shade = (rand()
 * & 0x1F) + 0x10, and when the word at 0x48 >= 0x1F and f03 & 0x40: Sound_queue_command_at(0x11B, &f38)
 * and the word = 0. With neither set, shade = (rand() & 0x3F) + 0x40, threshold 0x19,
 * Sound_queue_command_at(0x11A, &f38). */
void Stg_step_ruin_model_pulse(StgRec *obj) {
    /* PS1-layout: the words at +0x14 (the model's address), +0x2C, +0x44 and +0x48 of the record */
    Eight entry;
    u32 key;
    u32 phase;
    u32 shade;
    u32 sub;
    u32 entries;
    u32 byte_off;
    u32 index_flag;
    u16 *palette;
    Eight *entry_src;
    /* unused frame slot shared with the sibling functions st06:func_80106B98 (in other stage overlays): the same 72 B frame, registers saved at sp+40/44/48/52/56/60/64, unused local area sp+28..39, sp+68..71 */
    s32 pad[4]; /* unused: the original frame is 0x10 larger */

    if (obj->f03 == 0xA0) {
        obj->state += 2;
        if (obj->state >= 0x40) {
            obj->state = 0;
        }
        phase = obj->state;
        key = 0;
        index_flag = 0x10000;
        entry_src = (Eight *)St00_ruin_saved_model_entries;
        byte_off = 0;
        do {
            entry = *entry_src;
            entry.b[0] = St00_ruin_saved_model_entries[byte_off] + phase;
            entry.b[2] = St00_ruin_saved_model_byte2[byte_off] + phase;
            entry.b[4] = St00_ruin_saved_model_byte4[byte_off] + phase;
            entry.b[6] = St00_ruin_saved_model_byte6[byte_off] + phase;
            Model_table_entry_set(W(5), or_word(key, index_flag), entry.b);
            byte_off += 8;
            entry_src++;
            key++;
        } while (key < 0x10);
        key = 0;
        palette = St00_ruin_saved_palette;
        sub = *PS1_P(u32, W(5) + 0x70);
        entries = *PS1_P(u32, sub + 0x24);
        do {
            *PS1_P(u16, entries + key * 8 + 2) = *palette++ - ((rand() & 7) - 4);
            key++;
        } while (key < 0x19);
    }
    W(18)++;
    if (Sce_flag_test(0x608) != 0 || Sce_flag_test(0x609) != 0) {
        if (Sce_flag_test(0x608) != 0 && Sce_flag_test(0x609) != 0) {
            if (obj->f03 & 0x4F) {
                ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[W(17)].node = W(11);
            }
            obj->f0B = 8;
            obj->f08++;
        }
        shade = (rand() & 0x1F) + 0x10;
        obj->f40 = or_word(or_word(shade << 16, or_word(shade << 8, 0x02000000)), shade);
        if ((u32)W(18) >= 0x1F && (obj->f03 & 0x40)) {
            Sound_queue_command_at(0x11B, &obj->f38);
            W(18) = 0;
        }
    } else {
        shade = (rand() & 0x3F) + 0x40;
        obj->f40 = or_word(or_word(shade << 16, or_word(shade << 8, 0x02000000)), shade);
        if ((u32)W(18) >= 0x19 && (obj->f03 & 0x40)) {
            Sound_queue_command_at(0x11A, &obj->f38);
            W(18) = 0;
        }
    }
}
#undef W

/* Per-frame step of a stage object that counts down: writes its counter f0B into the three 8-bit fields at bits 3, 11 and
 * 19 of the word f40 (the middle one with bit 25 set, 0x02000000), then decrements f0B and, when it reaches 0, sets the
 * state f08 to 9. Argument: obj, the stage object record. No return value. What f40 drives is not known (the fields look like
 * a colour fade), so the name stays func_. */
void St00_step_colour_fade_out(StgRec *obj) {
    u32 level = obj->f0B;
    u32 low_field = level << 3;
    u32 high_field = level << 0x13;
    u32 mid_field = (level << 0xB) | 0x02000000;

    obj->f40 = high_field | mid_field | low_field;
    if (--obj->f0B == 0) {
        obj->f08 = 9;
    }
}

/* f08 += 1: steps the record's state byte at +0x08 on. The Stg_advance_record_state family (its b copy in st00 by the suffix rule): eleven
 * copies of this body in st00, st02, st05, st06, st16 and st1a (tools/families.py --extent). */
void Stg_advance_record_state_b(StgRec *obj) {
    obj->f08++;
}

/* f08 += 1: steps the record's state byte at +0x08 on. The Stg_advance_record_state family (its c copy in st00 by the suffix rule): eleven
 * copies of this body in st00, st02, st05, st06, st16 and st1a (tools/families.py --extent). */
void Stg_advance_record_state_c(StgRec *obj) {
    obj->f08++;
}

/* Hands the record `rec` back to the 0x50-byte actor pool at Pool_classE0_records: one call of Pool_defer_classE0_free, which marks its slot for deferred release (a pending bit, masked by the in-use word) and clears its first byte; Pool_flush_pending_frees frees the slot later. */
void St00_defer_classE0_free_6A7C(StgRec *rec) {
    Pool_defer_classE0_free((u8 *)rec);
}

/* The same function as st02's Stg_particle_fade_step (identical asm: tools/families.py). */
/* Ticks the effect countdown and advances its state on expiry or when
 * the parent reaches f08 == 2. Updates colour and the halfword positions. */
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
    ((StgRecPosHalves *)rec)->f24_lo += (s8)rec->f0F; /* PS1-layout: read with `lhu`, StgFx f24 is s16 */
    *(u16 *)((u8 *)rec + 0x1E) += rec->f28; /* PS1-layout: read with `lhu`, StgFx f1E is s16 */
}

/* Sets mask 0x02 of f00, f08++, then calls Stg_particle_fade_step(arg0). */
void Stg_particle_start(StgRec *rec) {
    rec->f00 |= 2;
    rec->f08++;
    Stg_particle_fade_step(rec);
}

/* Hands the record `rec` back to the 0x48-byte record pool at Pool_class80_records: one call of Pool_release_small_effect, which marks its slot for deferred release (a pending bit, masked by the in-use word) and clears its first byte; Pool_flush_pending_frees frees the slot later. */
void St00_defer_record_48_free_6B5C(StgRec *rec) {
    Pool_release_small_effect((u8 *)rec);
}

extern u32 St00_particle_handlers[];

/* State dispatcher of a stage object: calls the handler St00_particle_handlers[f08] with the object. */
void St00_dispatch_particle(StgRec *obj) {
    PS1_FN(StgFn, St00_particle_handlers[obj->f08])(obj);
}

/* The same function as st02's Stg_particle_emitter_step (identical asm: tools/families.py). */
/* The particle emitter's step: increments f0B and, only when it then equals 8, tries to take a pool record (Pool_take_small_effect); on
 * success it places it at the emitter's position plus a random 0..15 on x and z, copies the emitter's settings into it, runs the
 * particle's dispatcher +0x26 times, clears +0x26 and resets f0B to 0..3 (rand() & 3). A failed take leaves f0B at 8, so no take is
 * tried again until the byte wraps round. Stg_particle_emitter_spawn_warmed calls it n times to warm a new emitter up (the precedent
 * is st1a MainGate_step_particle_emitter). */
void Stg_particle_emitter_step(StgRec *rec) {
    u8 *p;
    s32 i;
    s32 r;

    if (++rec->f0B == 8) {
        p = Pool_take_small_effect();
        if (p != NULL) {
            ((StgFx *)p)->flag = 1;
            ((StgFx *)p)->f3 = 1;
            ((StgFx *)p)->mask = rec->f06;
            ((StgFx *)p)->f0C = 0;
            ((StgFx *)p)->f0D = (rand() & 7) * 2 + 0x40;
            *(u16 *)(p + 0x1C) = ((StgRecPosHalves *)rec)->f1C_lo + (rand() & 0xF); /* PS1-layout */
            *(u16 *)(p + 0x1E) = *(u16 *)((u8 *)rec + 0x1E); /* PS1-layout */
            r = rand() & 0xF;
            *(u16 *)(p + 0x20) = ((StgRecPosHalves *)rec)->f20_lo + r; /* PS1-layout */
            ((StgFx *)p)->f14 = 0x3D48004E;
            ((StgFx *)p)->f22 = (rand() & 3) * 0x20 + 0x20;
            ((StgFx *)p)->f23 = 0;
            /* (s8) kept: without it 2 differing lines (328 -> 320 B) (formlint) */
            ((StgFx *)p)->f24 = (s8)rec->f0E;
            ((StgFx *)p)->f0F = rec->f0F;
            ((StgFx *)p)->f28 = rec->f28;
            ((StgFx *)p)->f2C = PS1_A(rec);
            for (i = 0; i < ((StgFx *)rec)->f26; i++) {
                St00_dispatch_particle((StgRec *)p);
            }
            ((StgFx *)rec)->f26 = 0;
            rec->f0B = rand() & 3;
        }
    }
}

/* An object-loop handler (St00_effect_kind_handlers[0], slot 0x64): main calls it through ObjCall; the slot is viewed as a StgRec. */
void Stg_particle_emitter_run(ObjHdr *h) {
    if (((StgRec *)h)->f03 == 1) {
        St00_dispatch_particle((StgRec *)h);
        return;
    }
    if (((StgRec *)h)->f08 != 2) {
        Stg_particle_emitter_step((StgRec *)h);
        return;
    }
    Pool_release_small_effect((u8 *)h);
}

/* The same function as st02's Stg_particle_emitter_spawn_warmed (identical asm: tools/families.py). */
/* Allocates a kind 1 record (the particle emitter) and initializes it from the position and settings provided, then
 * calls Stg_particle_emitter_step n times to warm it up (st1a MainGate_spawn_warmed_particle_emitter is the precedent). */
u8 *Stg_particle_emitter_spawn_warmed(u16 *pos, u8 a, u8 b, s16 n, u32 w, u8 flag) {
    StgFx *p = (StgFx *)Pool_take_small_effect();
    s32 i;

    if (p != NULL) {
        p->flag = 1;
        p->kind = 0;
        p->f3 = 0;
        p->f0C = 0;
        p->f0E = a;
        p->f0F = b;
        p->f1C = pos[0];
        p->f1E = pos[1];
        p->f20 = pos[2];
        p->f26 = n;
        if (flag != 0) {
            p->mask |= 0x20;
        } else {
            p->mask &= 0xDF;
        }
        p->f28 = w;
        for (i = 0; i < n; i++) {
            Stg_particle_emitter_step((StgRec *)p);
        }
    }
    return (u8 *)p;
}

/* An effect pool slot's handler (St00_effect_kind_handlers[2], slot 0x64: main calls it through ObjCall): run the handler the byte at +3 selects from
 * St00_pulse_fx_source_handlers (byte +0xD is 0) or the one the byte at +8 selects from St00_pulse_fx_child_handlers (StgFxFn, on the slot viewed as a StgFx). */
void StgFx_dispatch_source_or_child_a(ObjHdr *h) {
    if ((s8)((StgFx *)h)->f0D == 0) {
        PS1_FN(StgFxFn, St00_pulse_fx_source_handlers[((StgFx *)h)->f3])((StgFx *)h);
    } else {
        PS1_FN(StgFxFn, St00_pulse_fx_child_handlers[((StgFx *)h)->f08])((StgFx *)h);
    }
}

/* Every fourth call (f0B counts them) spawns a kind-3 effect at the object's position (f1C/f1E/f20) spread by a random offset
 * per axis (-10..9, -19..18, -10..9), colour word by f0E == 7, and ages itself. MATCHING (m7-swfix16; was FUNCTIONAL): each axis adds
 * the random term with its offset (`+= rand() % 20 - 10`), so the position is read after the call and the offset taken off it, as the
 * original does, and f0E is tested as a signed byte (as St00_emit_fx_every_eighth_call_then_free does). Measured in place with tools/diff.py St00_emit_jittered_fx_every_fourth_call: the
 * FUNCTIONAL form (`fx->f1C = fx->f1C - 10 + rand() % 20`, f0E unsigned), 35 differing lines, 444 vs 448 B; `+=` on the first axis
 * only, 23 lines, 444 B; `+=` on all three with f0E unsigned, 1 line. */
void St00_emit_jittered_fx_every_fourth_call(StgFx *src) {
    StgFx *fx;
    if ((src->f0B & 3) == 0) {
        fx = (StgFx *)Pool_take_small_effect();
        fx->flag = 3;
        fx->kind = 2;
        fx->f0C = 2;
        fx->f3 = 0;
        fx->f0D = 1;
        fx->f0E = src->f0E;
        fx->f1C = src->f1C;
        fx->f1E = src->f1E;
        fx->f20 = src->f20;
        fx->f1C += rand() % 20 - 10;
        fx->f1E += (rand() >> 8) % 38 - 0x13;
        fx->f20 += (rand() >> 4) % 20 - 10;
        if ((s8)fx->f0E == 7) {
            fx->f14 = 0x3D48000E;

        } else {
            fx->f14 = 0x3D48002E;
        }
        fx->f18 = 0x2E000000;
        fx->f22 = 0xA0;
        fx->f23 = 0x60;
        fx->f24 = 3;
        fx->f0B = 0x18;
    }
    src->f0B++;
}

/* Every eighth call (f0B counts them) spawns a kind-3 effect at the object's position with the colour word picked by f0E == 7 and
 * the table step St00_pulse_effect_steps[f0E] in f18; after 0x10 calls it hands the object to Pool_release_small_effect. */
void St00_emit_fx_every_eighth_call_then_free(StgFx *emitter) {
    StgFx *fx;
    s32 table_step;
    if ((emitter->f0B & 7) == 0) {
        fx = (StgFx *)Pool_take_small_effect();
        fx->flag = 3;
        fx->kind = 2;
        fx->f3 = 1;
        fx->f0C = 2;
        fx->f0D = 1;
        fx->f0E = emitter->f0E;
        fx->f1C = emitter->f1C;
        fx->f20 = emitter->f20;
        fx->f1E = emitter->f1E;
        if ((s8)fx->f0E == 7) { /* codegen: fx->f0E is read here and at the table index (cached in a u8 local: 15 differing lines, 304 -> 308 B) */
            fx->f14 = 0x3C880006;
        } else {
            fx->f14 = 0x3C880026;
        }
        table_step = St00_pulse_effect_steps[(s8)fx->f0E];
        fx->f22 = 0x80;
        fx->f24 = 1;
        fx->f0B = 0x20;
        fx->f28 = 0x100;
        fx->f23 = 0;
        fx->f18 = ((u32)table_step << 7) | 0x2E000000;
        fx->f2C = (u32)(u16)fx->f24 << 8;
    }
    emitter->f0B++;
    if (emitter->f0B > 0x10) {
        Pool_release_small_effect((u8 *)emitter);
    }
}

/* Entry 2 of St00_pulse_fx_source_handlers leaves the record unchanged.
 * The dispatcher can keep selecting this entry until its index changes. */
void St00_idle_periodic_emitter_kind_2(StgFx *effect) {}

/* Advances the emitted piece by kind and ticks down its lifetime.
 * Keep the signed table index and repeated reads in kind 0. In kind 1
 * the table read precedes integration, and the old speed is integrated.
 * The empty case 2 retains the original compare tree. */
void St00_step_pulse_effect_piece(StgFx *effect) {
    s32 table_step;

    switch (effect->f3) {
    case 0: /* codegen: f0E is read at each use (cached in effect local: 11 differing lines, 272 -> 248 B) */
        if (effect->f0B >= 9) {
            effect->f18 += St00_pulse_effect_steps[(s8)effect->f0E] * 8;
        } else {
            effect->f18 -= St00_pulse_effect_steps[(s8)effect->f0E] * 0x10;
        }
        break;
    case 1:
        table_step = St00_pulse_effect_steps[(s8)effect->f0E];
        effect->f2C += effect->f28;
        effect->f28 -= 8;
        effect->f18 -= table_step * 4;
        effect->f24 = effect->f2C >> 8;
        break;
    case 2:
        break;
    }
    effect->f0B--;
    if (effect->f0B == 0) {
        effect->f08++;
    }
}

/* Calls Pool_release_small_effect with the record. */
void St00_defer_record_48_free_72DC(StgFx *a) { /* St00_pulse_fx_child_handlers[1], called through StgFxFn */
    Pool_release_small_effect((u8 *)a);
}

/* The effect dispatcher of another table pair: the handler St00_jittered_sprite_source_handlers[kind byte +3] (byte +0xD is 0) or St00_jittered_sprite_child_handlers[byte +8]. */
void StgFx_dispatch_source_or_child_b(ObjHdr *h) {
    if ((s8)((StgFx *)h)->f0D == 0) {
        PS1_FN(StgFxFn, St00_jittered_sprite_source_handlers[((StgFx *)h)->f3])(((StgFx *)h));
    } else {
        PS1_FN(StgFxFn, St00_jittered_sprite_child_handlers[((StgFx *)h)->f08])(((StgFx *)h));
    }
}

/* Emit kind-3 sprites on ticks 0 and 4, with random X/Z offsets of -3..4 and a Y offset of 0x30 or 0x18.
 * At tick 4, advance the emitter to the next step and dispatcher phase.
 * codegen: f20 is set before the two word constants (set after them: 11 differing lines), f22 before f23 (the other way: 3 lines,
 * 340 -> 344 B), and f24 by an if/else (a `?:`: 7 lines). */
void Stg_emit_jittered_sprites(StgFx *emitter) {
    StgFx *sprite;
    if ((emitter->f09 & 3) == 0) {
        sprite = (StgFx *)Pool_take_small_effect();
        if (sprite == NULL) {
            return;
        }
        sprite->flag = 3;
        sprite->kind = 3;
        sprite->f0C = 3;
        sprite->f3 = 0;
        sprite->f0D = 1;
        sprite->f0E = 0;
        sprite->f1C = emitter->f1C + (rand() & 7) - 3;
        if (emitter->f0F == 0) { /* f1E read in each arm (read once into a local: 11 differing lines, 340 -> 320 B) */
            sprite->f1E = emitter->f1E + 0x30;
        } else {
            sprite->f1E = emitter->f1E + 0x18;
        }
        sprite->f20 = emitter->f20 + (rand() & 7) - 3;
        sprite->f14 = 0x3D080026;
        sprite->f18 = 0x2C804040;
        sprite->f22 = D_8011CDA8[0];
        sprite->f23 = 0;
        if (emitter->f0F == 0) {
            sprite->f24 = 0x30;
        } else {
            sprite->f24 = 0x18;
        }
        sprite->f08 = 0;
        sprite->f0A = 1;
    }
    if (emitter->f09 >= 4) {
        emitter->f08++;
        emitter->f0D++;
    }
    emitter->f09++;
}

/* Entry 1 of St00_jittered_sprite_source_handlers leaves the record unchanged.
 * The dispatcher can keep selecting this entry until its index changes. */
void St00_idle_jittered_sprite_emitter_kind_1(StgFx *effect) {}

/* Entry 2 of St00_jittered_sprite_source_handlers leaves the record unchanged.
 * The dispatcher can keep selecting this entry until its index changes. */
void St00_idle_jittered_sprite_emitter_kind_2(StgFx *effect) {}

/* Move the sprite vertically and advance its texture U coordinate. The -1 terminator advances to the release step. */
void Stg_step_jittered_sprite(StgFx *sprite) {
    sprite->f1E += 6;
    sprite->f22 = D_8011CDA8[sprite->f0A];
    sprite->f0A++;
    if ((s16)D_8011CDA8[sprite->f0A] == -1) {
        sprite->f08++;
    }
}

/* Calls Pool_release_small_effect(h). */
void St00_defer_record_48_free_7538(StgFx *h) {
    u8 *record_bytes = (u8 *)h;
    Pool_release_small_effect(record_bytes);
}

/* The effect dispatcher of a third table pair: the handler D_8011CDC0[kind byte +3] (byte +0xD is 0) or D_8011CDC4[byte +8]. */
void StgFx_dispatch_source_or_child_c(ObjHdr *h) {
    if ((s8)((StgFx *)h)->f0D == 0) {
        PS1_FN(StgFxFn, D_8011CDC0[((StgFx *)h)->f3])(((StgFx *)h));
    } else {
        PS1_FN(StgFxFn, D_8011CDC4[((StgFx *)h)->f08])(((StgFx *)h));
    }
}

void Stg_spawn_effect_rows(StgFx *a);

/* Every fourth call (f09 counts them) runs Stg_spawn_effect_rows on the effect; from the fifth call on f08 and f0D are stepped too; f09 counts up. */
void St00_spawn_effect_rows_twice_then_advance(StgFx *a) {
    if ((a->f09 & 3) == 0) {
        Stg_spawn_effect_rows(a);
    }
    if (a->f09 >= 4) {
        a->f08++;
        a->f0D++;
    }
    a->f09++;
}

/* Steps the effect along the 4-byte rows of D_8011CDCC (row f0A: {f22, f1E step, duration, f24 step}): f20 moves by the signed byte f0E, f1E and
 * f24 by the row's steps, f22 is the row's; when the duration f09 runs out, f0A takes the next row, its duration is loaded and a duration of 0 advances f08. */
void St00_step_effect_motion_rows(StgFx *a) {
    u32 step;
    u32 left;
    s8 step24; /* formlint: local `step24`: s8 -> s32 would give 18 differing lines, 224 -> 216 B */
    step = D_8011CDCD[a->f0A * 4];
    a->f20 += (s8)a->f0E; /* formlint: cast `(s8)` removed would give 18 differing lines, 224 -> 216 B */
    a->f1E += (s8)step; /* formlint: cast `(s8)` removed would give 34 differing lines, 224 -> 216 B */
    a->f22 = D_8011CDCC[a->f0A * 4];
    step24 = D_8011CDCF[a->f0A * 4];
    a->f09--;
    left = a->f09;
    a->f24 += step24;
    if (left == 0) {
        a->f0A++;
        a->f09 = D_8011CDCE[a->f0A * 4];
        if (a->f09 == 0) {
            a->f08++;
        }
    }
}

/* Calls Pool_release_small_effect(h). */
void St00_defer_record_48_free_7720(StgFx *h) {
    u8 *record_bytes = (u8 *)h;
    Pool_release_small_effect(record_bytes);
}

/* Spawn two rows of up to twelve kind-3 effects around the source.
 * A full pool skips the slot without a random draw.
 * MATCHING (m7-farmperm3): keep the third rand() in a local before the
 * slot sum. Inlining it moves the sign shift of i / 12 after the andi (2 lines). */
void Stg_spawn_effect_rows(StgFx *source) {
    s16 i;
    StgFx *effect;
    s32 r;
    s32 rnd;
    for (i = 0; i < 0x18; i++) {
        effect = (StgFx *)Pool_take_small_effect();
        if (effect == NULL) {
            continue;
        }
        effect->flag = 3;
        effect->kind = 4;
        effect->f0C = 4;
        effect->f0D = 1;
        effect->f3 = 0;
        if (i < 0xC) {
            s32 t1 = (rand() & 0xF) - 0x40;
            effect->f20 = (u16)source->f20 + t1 - 7;
            r = -(rand() & 0xF) + 7;
        } else {
            s32 t2 = (rand() & 0xF) + 0x40;
            effect->f20 = (u16)source->f20 + t2 - 7;
            r = (rand() & 7) + 8;
        }
        effect->f0E = r;
        rnd = rand();
        {
            s32 t4 = (s16)(i % 12) * 64 + 0x40;
            s32 t3 = (rnd & 0x3F) - 0x180;
            effect->f1C = (u16)source->f1C + t4 + t3 - 0x1F;
        }
        effect->f1E = source->f1E;
        effect->f14 = 0x3D48002E;
        effect->f18 = 0x2E403028;
        effect->f22 = D_8011CDCC[0];
        effect->f23 = 0;
        effect->f24 = (rand() & 7) + 0x1D;
        effect->f08 = 0;
        effect->f09 = D_8011CDCC[2] + (rand() & 3);
        effect->f0A = 0;
    }
}

extern u32 St00_colour_pulse_child_handlers[], St00_colour_pulse_source_handlers[];
typedef void StgBytesFn(u8 *);
/* Per-frame dispatcher of a short-lived effect record (StgFx, pool of Pool_take_small_effect): while byte f0D is 0 it calls the handler St00_colour_pulse_source_handlers[f3] with the record,
 * otherwise the handler St00_colour_pulse_child_handlers[f08] (byte-argument type). Caller unknown (object table). Argument: the effect record. No return value. */
void StgFx_dispatch_source_or_child_d(ObjHdr *h) {
    /* the object table calls it with the slot header: viewed as the effect record at each use */
    if (*(s8 *)&((StgFx *)h)->f0D == 0) { /* lb: f0D is u8 here */
        PS1_FN(StgFxFn, St00_colour_pulse_source_handlers[((StgFx *)h)->f3])((StgFx *)h);
    } else {
        PS1_FN(StgBytesFn, St00_colour_pulse_child_handlers[((StgFx *)h)->f08])((u8 *)h);
    }
}

/* When the low four bits of f0B are 0: n = Pool_take_small_effect(); n->kind = 3, n->f2 and n->f0C = a->f0C, n->f3 = a->f3, n->f0D = 1,
 * n->f0E, f1C, f1E and f20 copied from a; n->f14 = 0x3D48000E if (s8)n->f0E == 7, else 0x3D48002E; n->f18 = 0x2E000000,
 * f22 = 0xA0, f23 = 0x60, f24 = 0x10; n->f0B = 0x4E if n->f3 == 0, else 0xF0. Then, if a->f0B >= 0x10, Pool_release_small_effect(a); f0B++ on every call. */
void Stg_colour_pulse_emit_step(StgFx *a) {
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

extern u32 St00_colour_pulse_steps[];
/* Per-frame step of a short-lived effect record (StgFx; caller unknown, object table): kind f3 0 or 1 moves the word f18 by an amount from St00_colour_pulse_steps[f0E] (kind 0: down by
 * four times it while f0B is below 0x21, up by eight times it from 0x3F on; kind 1: up by eight times it from 0xE1 on); then counts f0B down and advances f08 when it reaches 0. */
void Stg_colour_pulse_step(u8 *record_bytes) {
    StgFx *fx = (StgFx *)record_bytes;

    switch (fx->f3) {
    case 0:
        if (fx->f0B >= 0x3F) {
            fx->f18 += St00_colour_pulse_steps[(s8)fx->f0E] << 3; /* NEEDED: f0E is re-read at each use (a local copy changes the codegen) */
        } else if (fx->f0B < 0x21) {
            fx->f18 -= St00_colour_pulse_steps[(s8)fx->f0E] << 2;
        }
        break;
    case 1:
        if (fx->f0B >= 0xE1) {
            fx->f18 += St00_colour_pulse_steps[(s8)fx->f0E] << 3;
        }
        break;
    }
    fx->f0B--;
    if (fx->f0B == 0) {
        fx->f08++;
    }
}

/* Hands the record `rec` back to the 0x48-byte record pool at Pool_class80_records: one call of Pool_release_small_effect, which marks its slot for deferred release (a pending bit, masked by the in-use word) and clears its first byte; Pool_flush_pending_frees frees the slot later. */
void St00_defer_record_48_free_7B68(u8 *rec) {
    Pool_release_small_effect(rec);
}

/* The same function as st02's StgFx_step_radial_fall (identical asm: tools/families.py). */
/* The stage copy of st16 StgFx_step_radial_fall: radial motion under acceleration.
 * Updates the effect's radial movement and rotates its offset into
 * world position relative to its parent. Releases it through Pool_release_small_effect
 * when the radius becomes negative. */
void StgFx_step_radial_fall(StgRec *rec) {
    StgMove *m = (StgMove *)rec;
    StgFx *fx = (StgFx *)rec;
    s32 mtx[8]; /* the MATRIX, built by word stores like func_80104FF8's */
    SVECTOR in;
    SVECTOR out;
    s32 fall;
    s32 prod;
    s32 rot;
    s32 angular_step;

    fall = m->fix2.y - 0x147A;
    rec->f34 += 0x8000;
    m->fix2.y = fall;
    m->pos2.y += fall >> 16;
    angular_step = m->fix2.x >> 16;
    m->pos2.x = (m->pos2.x + angular_step) & 0xFFF;
    if (m->pos2.y < 0) {
        Pool_release_small_effect((u8 *)rec);
        return;
    }
    in.vx = (rcos(m->pos2.x) * m->pos2.y) >> 12;
    prod = rsin(m->pos2.x) * m->pos2.y;
    in.vz = 0;
    mtx[1] = 0;
    mtx[3] = 0;
    mtx[5] = 0;
    mtx[6] = 0;
    mtx[7] = 0;
    mtx[2] = 0x1000;
    mtx[4] = 0x1000;
    in.vy = prod >> 12;
    rot = m->pos2.z;
    mtx[0] = 0x1000;
    RotMatrixY(rot, (MATRIX *)mtx);
    ApplyMatrixSV((MATRIX *)mtx, &in, &out);
    /* the parent address is read again for each halfword: caching it in a local changes 4 listing lines */
    fx->f1C = PS1_P(StgFx, rec->f28)->f1C + out.vx;
    fx->f1E = PS1_P(StgFx, rec->f28)->f1E + out.vy;
    fx->f20 = PS1_P(StgFx, rec->f28)->f20 + out.vz;
}

/* The step of a detached particle child (f0D != 0, run by StgFx_particle_source_or_radial_child_update): on its first
 * frame (f08 == 0) sets mask 0x02 of f00 and f08 += 1, then always moves it with StgFx_step_radial_fall. Family 264
 * with StgFx_child_step_growing_fade: the same body in st00, st02 and st16. */
void StgFx_child_step_radial(StgRec *rec) {
    if (rec->f08 == 0) {
        rec->f00 |= 2;
        rec->f08++;
    }
    StgFx_step_radial_fall(rec);
}

/* The same function as st02's StgFx_init_particle_emitter (identical asm: tools/families.py). */
/* The stage copy of st16 StgFx_init_particle_emitter: sets up the emitter sprite.
 * Initializes the effect's sprite with the texture selected by Game_stage
 * and advances f08. */
void StgFx_init_particle_emitter(StgFx *fx) {
    fx->f0E = 0;
    fx->flag |= 2;
    if (Game_stage[0] == STAGE_FLUTTER_FLIGHT) {
        fx->f14 = 0x3CC80027;
    } else {
        fx->f14 = 0x3C880026;
    }
    fx->f18 = 0x2E808080;
    *(u32 *)&fx->pos = 0xA0000; /* PS1-layout: the word at 0x38 of the StgPos */
    fx->f26 = 0;
    fx->f34 = 0;
    STG_SET_HALF_PAIR(fx->pos.z, fx->pos.w, 0, 0xFFFF);
    fx->f08++;
}

extern u8 D_8011CE10[];
extern u8 D_8011CE11[];

void StgFx_step_particle_emitter(StgFx *);

/* Effect step: rotates the offset held at +0x2C..+0x30 about Y by the parent's yaw (f28 -> f56)
 * and sets the position to the parent's plus that offset. Advances the animation (f34, f26 ->
 * f22/f23 from the table); every 4th call spawns a child effect (Pool_take_small_effect) that takes
 * over this one's offset state. The emitter's per-frame step after StgFx_init_particle_emitter.
 * Family 532: the same code in st02 and st16. */
void StgFx_step_particle_emitter(StgFx *fx) {
    s32 yaw_mtx[8];
    SVECTOR in;
    SVECTOR out;
    StgRec *parent;
    u16 yaw; /* narrow: widening it to u32/s32 changes 7 lines and shrinks the function from 532 to 528 bytes (the yaw is read, passed as s16 and stored as a halfword) */
    s32 off_x;
    s16 off_y; /* narrow: an s32 local changes 4 lines (the second rand's mask and add are scheduled later) */

    parent = PS1_P(StgRec, fx->f28);
    yaw = parent->f56;
    in.vx = *(u16 *)((u8 *)fx + 0x2C); /* PS1-layout */
    in.vy = *(u16 *)((u8 *)fx + 0x2E); /* PS1-layout */
    yaw_mtx[0] = 0x1000;
    in.vz = *(u16 *)((u8 *)fx + 0x30); /* PS1-layout */
    yaw_mtx[1] = 0;
    yaw_mtx[2] = 0x1000;
    yaw_mtx[3] = 0;
    yaw_mtx[4] = 0x1000;
    yaw_mtx[5] = 0;
    yaw_mtx[6] = 0;
    yaw_mtx[7] = 0;
    RotMatrixY((s16)yaw, (MATRIX *)yaw_mtx);
    ApplyMatrixSV((MATRIX *)yaw_mtx, &in, &out);
    fx->f1C = ((s32)parent->f1C >> 16) + (u16)out.vx;
    fx->f1E = ((s32)parent->f20 >> 16) + (u16)out.vy;
    fx->f20 = ((s32)parent->f24 >> 16) + (u16)out.vz;
    if ((s32)fx->f34 <= 0x8FFFFF) {
        fx->f34 = fx->f34 + 0x170A3;
        STG_SET_HALF_PAIR_WORD(fx->pos.x, fx->pos.y, ((StgMove *)fx)->fix2.y + 0x8000);
        STG_SET_HALF_PAIR_WORD(fx->pos.z, fx->pos.w, ((StgMove *)fx)->fix2.z - 0x147A);
    }
    fx->f26 = (fx->f26 + 1) & 3; /* f26 is reread below (not cached in a local): caching it changes 10 lines and shrinks the function from 532 to 524 bytes */
    fx->f24 = (s32)fx->f34 >> 16;
    fx->f22 = D_8011CE10[fx->f26 * 4];
    fx->f23 = D_8011CE11[fx->f26 * 4];
    fx->f0E++;
    if ((s8)fx->f0E == 4) {
        StgFx *child = (StgFx *)Pool_take_small_effect();
        if (child != NULL) {
            child->flag = 1;
            child->kind = 6;
            child->f3 = 0;
            child->f0C = 6;
            child->f0D = 1;
            off_x = rand() & 0xFFF;
            off_y = (rand() & 0x1F) + 0x64;
            child->f14 = 0x3C48002E;
            child->f24 = 0x12;
            child->f22 = 0x80;
            child->f18 = 0x2E202020;
            child->f23 = 0xA0;
            child->f28 = (s32)PS1_A(fx);
            *(u16 *)((u8 *)child + 0x2C) = off_x; /* PS1-layout */
            *(u16 *)((u8 *)child + 0x2E) = off_y; /* PS1-layout */
            *(u16 *)((u8 *)child + 0x30) = yaw; /* PS1-layout */
            ((StgMove *)child)->fix2.x = ((StgMove *)fx)->fix2.y;
            STG_SET_HALF_PAIR_WORD(child->pos.x, child->pos.y, ((StgMove *)fx)->fix2.z);
        }
        fx->f0E = 0;
    }
}

void StgFx_init_particle_emitter(StgFx *);
/* A St00_fx6_handlers effect handler. For the source record (f0D == 0): on its first frame StgFx_init_particle_emitter, then
 * always its orbiting step StgFx_step_particle_emitter. For a detached child (f0D != 0): StgFx_child_step_radial. Family 257 with
 * StgFx_sprite_pair_source_or_fading_child_update: the same body in st00, st02 and st16 (identical asm). */
void StgFx_particle_source_or_radial_child_update(StgFx *fx) { /* a St00_fx6_handlers handler, called through StgFxFn */
    if (((StgRec *)fx)->f0D == 0) { /* StgRec's f0D is s8: lb */
        if (fx->f08 == 0) {
            StgFx_init_particle_emitter(fx);
        }
        StgFx_step_particle_emitter(fx);
        return;
    }
    StgFx_child_step_radial((StgRec *)fx);
}

/* The same function as st02's StgFx_init_attached_sprite (identical asm: tools/families.py). */
/* The stage copy of st16 StgFx_init_attached_sprite: sets up the attached sprite.
 * Initializes the effect's sprite from Game_stage and advances f08. */
void StgFx_init_attached_sprite(StgFx *fx) {
    fx->flag |= 2;
    if (Game_stage[0] == STAGE_FLUTTER_FLIGHT) {
        fx->f14 = 0x3CC80027;
    } else {
        fx->f14 = 0x3C880026;
    }
    fx->f18 = 0x2E808080;
    fx->f26 = 0;
    fx->f08++;
}

/* One frame of the 4-entry sprite table (4 bytes each, PS1-layout): two bytes and a halfword. */
typedef struct {
    u8 brightness;
    u8 sprite_f23;
    u16 size;
} StgFxFrame;
extern StgFxFrame St00_fx_parent_sprite_frames[4];
/* The stage copy of st16 StgFx_step_attached_sprite: follows the parent, four-frame cycle.
 * Places the effect at its parent's position offset by pos2 rotated about the parent's heading, then steps its 4-frame animation cycle.
 * The same function as st02's StgFx_step_attached_sprite (identical asm: tools/families.py). */
void StgFx_step_attached_sprite(StgRec *rec) {
    s32 mtx[8]; /* the MATRIX, built by word stores: matching (see func_80104FF8) */
    SVECTOR in;
    SVECTOR out;
    StgMove *parent;
    s32 ang;

    parent = PS1_P(StgMove, ((StgFx *)rec)->f28);
    ang = *(u16 *)&parent->rot.y; /* read as a halfword (lhu) and narrowed again at the call */
    in.vx = ((StgMove *)rec)->pos2.x;
    in.vy = ((StgMove *)rec)->pos2.y;
    mtx[0] = 0x1000;
    in.vz = ((StgMove *)rec)->pos2.z;
    mtx[1] = 0;
    mtx[2] = 0x1000;
    mtx[3] = 0;
    mtx[4] = 0x1000;
    mtx[5] = 0;
    mtx[6] = 0;
    mtx[7] = 0;
    RotMatrixY((s16)ang, (MATRIX *)mtx);
    ApplyMatrixSV((MATRIX *)mtx, &in, &out);
    ((StgFx *)rec)->f1C = out.vx + (parent->fix.x >> 16);
    ((StgFx *)rec)->f1E = out.vy + (parent->fix.y >> 16);
    ((StgFx *)rec)->f20 = out.vz + (parent->fix.z >> 16);
    ((StgFx *)rec)->f26++;
    if (((StgFx *)rec)->f26 == 4) {
        ((StgFx *)rec)->f26 = 0;
    }
    ((StgFx *)rec)->f22 = St00_fx_parent_sprite_frames[((StgFx *)rec)->f26].brightness;
    ((StgFx *)rec)->f23 = St00_fx_parent_sprite_frames[((StgFx *)rec)->f26].sprite_f23;
    ((StgFx *)rec)->f24 = St00_fx_parent_sprite_frames[((StgFx *)rec)->f26].size;
}

void StgFx_step_attached_sprite(StgRec *);
/* The same function as st02's Stg_fx_parent_sprite_update (identical asm: tools/families.py). */
/* Runs the sprite update when f0D is zero, initializing it on entry
 * through StgFx_init_attached_sprite before calling StgFx_step_attached_sprite. */
void Stg_fx_parent_sprite_update(StgFx *fx) { /* a St00_fx6_handlers handler, called through StgFxFn */
    if (((StgRec *)fx)->f0D == 0) { /* StgRec's f0D is s8: lb */
        if (fx->f08 == 0) {
            StgFx_init_attached_sprite(fx);
        }
        StgFx_step_attached_sprite((StgRec *)fx);
    }
}

extern s32 St00_growing_fade_frame_values[];
/* The stage copy of st16 StgFx_step_growing_fade: grows and fades the sprite.
 * Step of an effect record that fades out: counts f0F up; at 8 frees the record (Pool_release_small_effect) and returns, otherwise loads f18 from the table St00_growing_fade_frame_values
 * indexed by f0F and adds 0x10 to f24, clamped to 0x120. Called by StgFx_child_step_growing_fade and installed as a handler elsewhere. Argument: the effect record. No return value. */
void StgFx_step_growing_fade(StgFx *fx) {
    fx->f0F++;
    if (fx->f0F == 8) {
        Pool_release_small_effect((u8 *)fx);
        return;
    }
    fx->f18 = St00_growing_fade_frame_values[fx->f0F];
    fx->f24 += 0x10;
    if ((u16)fx->f24 > 0x120) {
        fx->f24 = 0x120;
    }
}

/* The step of a fading sprite child (f0D != 0, run by StgFx_sprite_pair_source_or_fading_child_update and
 * StgFx_idle_source_or_child_update): on its first frame (f08 == 0) sets mask 0x02 of f00 and f08 += 1, then always
 * calls StgFx_step_growing_fade. StgFx_child_step_radial with the other step; copies in st00, st02 and st16. */
void StgFx_child_step_growing_fade(StgRec *rec) {
    if (rec->f08 == 0) {
        rec->f00 |= 2;
        rec->f08++;
    }
    StgFx_step_growing_fade((StgFx *)rec); /* the same effect record seen as StgFx (PS1-layout) */
}

/* f08 += 1: steps the record's state byte at +0x08 on. The Stg_advance_record_state family (its d copy in st00 by the suffix rule): eleven
 * copies of this body in st00, st02, st05, st06, st16 and st1a (tools/families.py --extent). */
void Stg_advance_record_state_d(u8 *record_bytes) {
    /* PS1-layout: byte counter at +8 of an unidentified record */
    record_bytes[8]++;
}

/* The same function as st02's StgFx_spawn_sprite_pair (identical asm: tools/families.py). */
/* The stage copy of st16 StgFx_spawn_sprite_pair: spawns two parent-relative sprites.
 * Rotates the record's offset by the parent yaw and adds the parent
 * position. Tries to allocate two kind 1 effects at the resulting position. */
void StgFx_spawn_sprite_pair(StgRec *rec) {
    s32 mtx[8]; /* the MATRIX, built by word stores: matching (a typed MATRIX with equivalent component stores changes 16 listing lines and grows the function by 20 bytes) */
    SVECTOR in;
    SVECTOR out;
    StgMove *parent;
    StgFx *fx;
    s32 ang;

    parent = PS1_P(StgMove, rec->f28);
    ang = *(u16 *)&parent->rot.y; /* read as a halfword (lhu) and narrowed again at the call */
    in.vx = ((StgMove *)rec)->pos2.x;
    in.vy = ((StgMove *)rec)->pos2.y;
    mtx[0] = 0x1000;
    in.vz = ((StgMove *)rec)->pos2.z;
    mtx[1] = 0;
    mtx[2] = 0x1000;
    mtx[3] = 0;
    mtx[4] = 0x1000;
    mtx[5] = 0;
    mtx[6] = 0;
    mtx[7] = 0;
    RotMatrixY((s16)ang, (MATRIX *)mtx);
    ApplyMatrixSV((MATRIX *)mtx, &in, &out);
    fx = (StgFx *)Pool_take_small_effect();
    if (fx != NULL) {
        fx->flag = 1;
        fx->kind = 6;
        fx->f3 = 2;
        fx->f0C = 6;
        fx->f0D = 1;
        fx->f0E = 0;
        fx->f0F = 0;
        if (Game_stage[0] == STAGE_FLUTTER_FLIGHT) {
            fx->f14 = 0x3CC80027;
        } else {
            fx->f14 = 0x3C880026;
        }
        fx->f24 = 0x90;
        fx->f22 = 0xA0;
        fx->f23 = 0x20;
        fx->f1C = out.vx + (s16)(parent->fix.x >> 0x10);
        fx->f1E = out.vy + (s16)(parent->fix.y >> 0x10);
        fx->f20 = out.vz + (s16)(parent->fix.z >> 0x10);
        fx->f18 = 0x2E808080;
    }
    fx = (StgFx *)Pool_take_small_effect();
    if (fx != NULL) {
        fx->flag = 1;
        fx->kind = 6;
        fx->f3 = 2;
        fx->f0C = 6;
        fx->f0D = 1;
        fx->f0E = 1;
        fx->f0F = 0;
        if (Game_stage[0] == STAGE_FLUTTER_FLIGHT) {
            fx->f14 = 0x3CC80027;
        } else {
            fx->f14 = 0x3C880026;
        }
        fx->f24 = 0x24;
        fx->f22 = 0xA0;
        fx->f23 = 0x20;
        fx->f1C = out.vx + (s16)(parent->fix.x >> 0x10);
        fx->f1E = out.vy + (s16)(parent->fix.y >> 0x10);
        fx->f20 = out.vz + (s16)(parent->fix.z >> 0x10);
        fx->f18 = 0x2E808080;
    }
}

/* A St00_fx6_handlers effect handler. For the source record (f0D == 0): on its first frame Stg_advance_record_state_d (f08 += 1),
 * then always StgFx_spawn_sprite_pair. For a child (f0D != 0): StgFx_child_step_growing_fade. The family 257 twin of
 * StgFx_particle_source_or_radial_child_update; the same body in st00, st02 and st16. */
void StgFx_sprite_pair_source_or_fading_child_update(StgFx *fx) { /* a St00_fx6_handlers handler, called through StgFxFn */
    if (((StgRec *)fx)->f0D == 0) { /* StgRec's f0D is s8: lb */
        if (fx->f08 == 0) {
            Stg_advance_record_state_d((u8 *)fx);
        }
        StgFx_spawn_sprite_pair((StgRec *)fx);
        return;
    }
    StgFx_child_step_growing_fade((StgRec *)fx);
}

/* Source step for the growing-fade effect. The dispatcher selects this empty
 * handler when byte +0x0D is zero and updates a child otherwise. */
void StgFx_idle_growing_fade_source(StgRec *source) {}

/* St00_fx6_handlers handler: dispatches to StgFx_idle_growing_fade_source when f0D is zero, otherwise StgFx_child_step_growing_fade. */
void StgFx_idle_source_or_child_update(StgFx *fx) { /* a St00_fx6_handlers handler, called through StgFxFn */
    if (((StgRec *)fx)->f0D == 0) { /* StgRec's f0D is s8: lb */
        StgFx_idle_growing_fade_source((StgRec *)fx);
        return;
    }
    StgFx_child_step_growing_fade((StgRec *)fx);
}

extern u32 St00_fx6_handlers[];
/* Object step: with f08 == 2 frees the record (Pool_release_small_effect), else runs the handler St00_fx6_handlers[f3]. */
void Stg_fx6_dispatch(ObjHdr *h) {
    if (((StgFx *)h)->f08 == 2) {
        Pool_release_small_effect((u8 *)h);
    } else {
        PS1_FN(StgFxFn, St00_fx6_handlers[((StgFx *)h)->f3])((StgFx *)h);
    }
}

/* The same function as st02's StgFx_spawn_attached (identical asm: tools/families.py). */
/* Allocates a kind 1 effect and stores the supplied parent address,
 * local offset and subtype. Returns the effect pointer. */
StgFx *StgFx_spawn_attached(u32 parent_address, s16 offset_x, s16 offset_y, s16 offset_z, u8 subtype) {
    StgFx *fx;

    fx = (StgFx *)Pool_take_small_effect();
    if (fx != NULL) {
        fx->flag = 1;
        fx->kind = 6;
        fx->f3 = subtype;
        fx->f0D = 0;
        fx->f28 = parent_address;
        ((StgMove *)fx)->pos2.x = offset_x;
        ((StgMove *)fx)->pos2.y = offset_y;
        ((StgMove *)fx)->pos2.z = offset_z;
        return fx;
    }
    return NULL;
}

/* e = Pool_take_small_effect(); when non-NULL fills it with kind = 1, f2 = 9, f3 = subtype, f0C = 9, f0D =
 * 1, f0E = 0x1E, f14 = 0x3D48002E, f22 = ((rand() & 3) << 5) + 0x20, f23 = 0, f18 =
 * 0x2E202020, f24 = 6. Adds rand() & 3 to each of position[0..2], then f28, f2C, f30 = those
 * halfwords (sign-extended) << 16, f38.x = pos38_x, f38.y = pos38_y and the word at f38.z = word3C. */
void St00_spawn_emitter_piece_fx(s16 *position, s16 pos38_x, s16 pos38_y, s32 word3C, u8 subtype) {
    StgFx *e;

    e = (StgFx *)Pool_take_small_effect();
    if (e != NULL) {
        e->flag = 1;
        e->kind = 9;
        e->f3 = subtype;
        e->f0C = 9;
        e->f0D = 1;
        e->f0E = 0x1E;
        e->f14 = 0x3D48002E;
        e->f22 = ((rand() & 3) << 5) + 0x20;
        e->f23 = 0;
        e->f18 = 0x2E202020;
        e->f24 = 6;
        position[0] = (u16)position[0] + (rand() & 3);
        position[1] = (u16)position[1] + (rand() & 3);
        position[2] = (u16)position[2] + (rand() & 3);
        e->f28 = (u32)(s32)position[0] << 0x10;
        e->f2C = (u32)(s32)position[1] << 0x10;
        e->f30 = (u32)(s32)position[2] << 0x10; /* stored before the f38 fields: the original's store order */
        e->pos.x = pos38_x;
        e->pos.y = pos38_y;
        STG_SET_HALF_PAIR_WORD(e->pos.z, e->pos.w, word3C);
    }
}

/* Spawns an effect record of kind 1 / type 9 (Pool_take_small_effect; does nothing when the pool is full): its position f28/f2C/f30 is the position src
 * as 16.16 fixed point, f0C = 9, f0D = f0E = 0, and the two angle halfwords f38.x and f38.y (read by the stepper St00_step_drifting_effect_piece) are ang_x and ang_y.
 * Arguments: src position, two angles. No return value. */
void St00_spawn_drifting_effect_at_angles(StgPos *src, s16 ang_x, s16 ang_y) {
    StgFx *fx;

    fx = (StgFx *)Pool_take_small_effect();
    if (fx != NULL) {
        fx->flag = 1;
        fx->kind = 9;
        fx->f0C = 9;
        fx->f0D = 0;
        fx->f0E = 0;
        fx->f28 = (u32)(s32)src->x << 16;
        fx->f2C = (u32)(s32)src->y << 16;
        fx->f30 = (u32)(s32)src->z << 16;
        fx->pos.x = ang_x;
        fx->pos.y = ang_y;
    }
}

/* The integer halves of the 16.16 position words +0x28, +0x2C and +0x30 of an effect piece or its emitter (StgFx f28/f2C/f30; the upper halfwords of
 * the little-endian words, read `lh`): St00_step_drifting_effect_piece copies them to the display halfwords f1C..f20, St00_step_effect_piece_emitter into the
 * position it hands St00_spawn_emitter_piece_fx. */
typedef struct {
    u8 pad0[0x2A];
    s16 x;          /* 0x2A */
    u8 pad2C[0x2];
    s16 y;          /* 0x2E */
    u8 pad30[0x2];
    s16 z;          /* 0x32 */
    u8 pad34[0x14];
} St00FxPosInt;
PS1_LAYOUT(St00FxPosInt, 0x48);

/* Updates the effect piece and frees it when its lifetime expires.
 * Moving pieces use the emitter's reach and their saved angles. Copies
 * the resulting position into the display coordinates. */
void St00_step_drifting_effect_piece(StgRec *obj) {
    s32 rot[8]; /* a MATRIX written as words: identity, translation 0 */
    VECTOR step;
    VECTOR motion;
    s32 life;
    u16 age; /* a u16 local: as a u32 or an s32, 14 differing lines (formlint) */
    s32 colour;
    s32 reach;
    s32 x;
    s32 y;
    s32 z;
    u32 pitch; /* the pitch angle, read before the matrix is set up (RotMatrixX takes an unsigned) */

    if (obj->f08 == 0) {
        obj->f00 |= 2;
    }
    life = obj->f0E - 1;
    obj->f0E = life;
    if ((s8)life == 0) {
        Pool_release_small_effect((u8 *)obj);
        return;
    }
    age = ((StgRecPosHalves *)obj)->f24_lo + 1; /* PS1-layout: read with `lhu`, StgFx f24 is s16 */
    colour = ((StgFx *)obj)->f18 + 0xFFFEFEFF;
    ((StgFx *)obj)->f18 = colour;
    ((StgFx *)obj)->f24 = age;
    if (obj->f03 != 0) {
        step.vx = 0;
        step.vy = 0;
        reach = *(s32 *)(PS1_P(u8, *(u32 *)((u8 *)obj + 0x3C)) + 0x34); /* PS1-layout */
        rot[1] = 0;
        rot[2] = 0x1000;
        rot[3] = 0;
        rot[4] = 0x1000;
        rot[5] = 0;
        rot[6] = 0;
        rot[7] = 0;
        step.vz = reach;
        pitch = obj->f38.x;
        rot[0] = 0x1000;
        RotMatrixX(pitch, (MATRIX *)rot);
        RotMatrixY(obj->f38.y, (MATRIX *)rot);
        ApplyMatrixLV((MATRIX *)rot, &step, &motion);
        obj->f28 += motion.vx;
        obj->f2C += motion.vy;
        obj->f30 += motion.vz;
    }
    x = ((St00FxPosInt *)obj)->x;
    y = ((St00FxPosInt *)obj)->y;
    z = ((St00FxPosInt *)obj)->z;
    ((StgFx *)obj)->f1C = x;
    ((StgFx *)obj)->f1E = y;
    ((StgFx *)obj)->f20 = z;
}

/* Emits one piece per frame until its timer advances the mode.
 * The second mode emits twice and increases the travel distance until
 * the emitter expires. */
void St00_step_effect_piece_emitter(StgRec *rec) {
    StgFx *emitter = (StgFx *)rec;
    s16 pos[3];
    s32 mode;
    s32 x, y, z; /* word temporaries: copying the halfwords straight narrows the loads from lh to lhu (3 lines differ) */

    if (emitter->f08 == 0) {
        emitter->f34 = 0x10000;
        emitter->f08++;
    }
    x = ((St00FxPosInt *)emitter)->x;
    pos[0] = x;
    y = ((St00FxPosInt *)emitter)->y;
    pos[1] = y;
    z = ((St00FxPosInt *)emitter)->z;
    pos[2] = z;
    mode = emitter->f09;
    switch (mode) {
    case 0:
        emitter->f0E++;
        if ((s8)emitter->f0E == 0xF) {
            emitter->f09++;
        }
        St00_spawn_emitter_piece_fx(pos, emitter->pos.x, emitter->pos.y, (s32)PS1_A(emitter), 0);
        break;
    case 1:
        St00_spawn_emitter_piece_fx(pos, emitter->pos.x, emitter->pos.y, (s32)PS1_A(emitter), mode);
        St00_spawn_emitter_piece_fx(pos, emitter->pos.x, emitter->pos.y, (s32)PS1_A(emitter), mode);
        emitter->f0E++;
        emitter->f34 += 0x10000;
        if ((s8)emitter->f0E == 0x1E) {
            Pool_release_small_effect((u8 *)emitter);
        }
        break;
    }
}

/* An object-loop handler (St00_effect_kind_handlers[9], slot 0x64): main calls it through ObjCall; the slot is viewed as a StgRec. */
void St00_step_piece_emitter_or_piece(ObjHdr *h) {
    if (((StgRec *)h)->f0D == 0) {
        St00_step_effect_piece_emitter((StgRec *)h);
        return;
    }
    St00_step_drifting_effect_piece((StgRec *)h);
}

extern u32 St00_sprite_fx_handlers[];
/* Object step (St00_effect_kind_handlers entry, ObjCall): runs the handler St00_sprite_fx_handlers[f08] on the slot viewed as a StgRec. */
void St00_dispatch_sprite_fx(ObjHdr *h) {
    PS1_FN(StgFn, St00_sprite_fx_handlers[((StgRec *)h)->f08])((StgRec *)h);
}

INCLUDE_RODATA("asm/us/ovl/st00/nonmatchings/ruin_objects", St00_sprite_fx_kind_3_sizes);

INCLUDE_RODATA("asm/us/ovl/st00/nonmatchings/ruin_objects", St00_sprite_fx_kind_3_modes);
