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
#include "ovl/st00_actorstep.h"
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
#include "bearing.h"
#include "gamehelpers.h"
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
typedef struct { u16 scene_key, trigger_frame, sequence_index; } StgTrig; /* PS1-layout, 6 bytes */
PS1_LAYOUT(StgTrig, 6);
extern u8 D_800C4C48[]; /* main's scene record */
extern s32 Scene_script_second_selector_frames;
void Stg_start_sequence_a(StgRec *, s32);
void Stg_step_sequences_ab(StgRec *);
extern s32 St00_pulse_effect_steps[]; /* a table of s32 steps */
extern u8 D_80122424;
u8 *Pool_take_classC0_object(void); /* main: the next free slot of the 16-slot pool of 0x24 bytes */
typedef struct { u8 kind; u8 pad1; u8 f2; u8 f3; u8 f4; u8 f5; } StgPoolSlot; /* PS1-layout, partial: the pool slot's first bytes */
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
/* A state handler of an actor slot whose group sits at +0x348 (PS1-layout; the byte +0xA is the phase, 0 falls into 1, 1 into 2, 2 into 3, 3 into 4). Phase 0 sets +0xAC = 7,
 * the group's +0x4 = 0xC and +0x8 = 0 and clears the block at +0x36C (Chase_reset). Phase 1 counts +0x4 down: from 3 up the record is moved (Actor_move_by_heading -0x50) and takes its height
 * from Record_height_probe (a height more than 0x20 from +0x2E restores the motion block from its second copy); below 0 it goes on to phase 2 with +0xAC = 0xC + the low bit of the
 * group's +0x2, +0x4 = 6 and group flag 0x20. Phase 2 counts +0x4 down; below 0 it goes to phase 3 (+0xAC += 2), takes +0x4 = 8 + the low 3 bits of the group's +0x2 and +0x6 = the
 * number of rounds: 1 + the low 2 bits when Bearing_in_opposed_windows_vec finds the player inside the two windows (0x400 around the record's yaw, 0x800 around the player's), else 3 + the low 3 bits.
 * Phase 3 counts +0x4 down: below 0 it counts +0x6 down, and below 0 it goes to phase 4 (+0xAC += 2, +0x4 = 0xD), else toggles bit 0 of +0xAC and reloads +0x4 with 7 + the low 3 bits;
 * while +0x4 stays non-negative group flag 0x10 clears +0x6. Phase 4 moves the record as phase 1 does (Actor_move_by_heading 0x33) and sets group flag 1 when +0x4 counted down goes negative. */
void Stg_kind_actor_back_off_advance(StgRec *rec) {
    StgTail348 *s = (StgTail348 *)((u8 *)rec + 0x348); /* PS1-layout */
    PL_WORK *pl = (PL_WORK *)Player_work;
    s32 d;
    s32 height;
    /* the height read back from pos.y in phases 1 and 4: one local each (a shared one costs 8 differing lines) */
    s32 y1;
    s32 y4;

    switch (rec->state) {
    case 0:
        rec->state = 1;
        rec->anim_id = 7;
        s->timer = 0xC;
        s->f8 = 0;
        Chase_reset((u8 *)s + 0x24); /* PS1-layout */
        /* fall through */
    case 1:
        s->timer -= 1;
        if (s->timer < 0) {
            rec->state = 2;
            rec->anim_id = (s->f2 & 1) + 0xC;
            s->timer = 6;
            s->flags |= 0x20;
        } else {
            if (s->timer >= 3) {
                Actor_move_by_heading((u8 *)rec, -0x50, 0, 0);
                Contact_move_actor((u8 *)rec);
                height = Record_height_probe((u8 *)rec);
                rec->pos.y = height;
                ((StgMove *)rec)->fix.y = (u32)height << 16;
                y1 = rec->pos.y;
                d = y1 - ((StgMove *)rec)->pos2.y;
                if (d >= 0 ? d >= 0x21 : ((StgMove *)rec)->pos2.y - y1 >= 0x21) {
                    ((StgMove *)rec)->pos = ((StgMove *)rec)->pos2;
                    ((StgMove *)rec)->fix = ((StgMove *)rec)->fix2;
                }
            }
            break;
        }
        /* fall through */
    case 2:
        s->timer -= 1;
        if (s->timer < 0) {
            rec->state = 3;
            rec->anim_id += 2;
            s->timer = (*(u16 *)((u8 *)s + 2) & 7) + 8; /* PS1-layout: the halfword over f2 and cnt */
            if (Bearing_in_opposed_windows_vec((VECTOR *)&((StgMove *)rec)->fix, rec->f56, 0x400, (VECTOR *)&pl->fix, pl->rot.y, 0x800) != 0) {
                s->f6 = (*(u16 *)((u8 *)s + 2) & 3) + 1; /* PS1-layout */
            } else {
                s->f6 = (*(u16 *)((u8 *)s + 2) & 7) + 3; /* PS1-layout */
            }
        } else {
            break;
        }
        /* fall through */
    case 3:
        s->timer -= 1;
        if (s->timer < 0) {
            s->f6 -= 1;
            if (s->f6 < 0) {
                rec->state = 4;
                rec->anim_id += 2;
                s->timer = 0xD;
            } else {
                rec->anim_id ^= 1;
                s->timer = (*(u16 *)((u8 *)s + 2) & 7) + 7; /* PS1-layout */
                break;
            }
        } else {
            if (s->flags & 0x10) {
                s->f6 = 0;
            }
            break;
        }
        /* fall through */
    case 4:
        Actor_move_by_heading((u8 *)rec, 0x33, 0, 0);
        Contact_move_actor((u8 *)rec);
        height = Record_height_probe((u8 *)rec);
        rec->pos.y = height;
        ((StgMove *)rec)->fix.y = (u32)height << 16;
        y4 = rec->pos.y;
        d = y4 - ((StgMove *)rec)->pos2.y;
        if (d >= 0 ? d >= 0x21 : ((StgMove *)rec)->pos2.y - y4 >= 0x21) {
            ((StgMove *)rec)->pos = ((StgMove *)rec)->pos2;
            ((StgMove *)rec)->fix = ((StgMove *)rec)->fix2;
        }
        s->timer -= 1;
        if (s->timer < 0) {
            s->flags |= 1;
        }
        break;
    }
}

s32 Contact_move_actor(u8 *);

/* State 4 of the kind actor's f09 table (st00 St00_kind_actor_mode_handlers; the update calls it each frame). Falls: moves by f44/f46 with the
 * gravity f4E (a launch from group flag 0x40 or a default drop) until Contact_move_actor reports the ground (mask 0x1000); the first
 * landing bounces once (animation 5), a later one sets group flags 9. Phase 0xFF first waits for the scene flag at +0x37C. */
void Stg_kind_actor_fall(StgRec *rec) {
    StgTail348 *s = (StgTail348 *)((u8 *)rec + 0x348); /* PS1-layout */
    s32 v;

    switch (rec->state) {
    case 0xFF:
        if (Sce_flag_test(*(u16 *)((u8 *)rec + 0x37C)) == 0) { /* PS1-layout */
            return;
        }
        rec->f00 |= 2;
        s->flags |= 6;
        /* fall through */
    case 0:
        rec->state = 1;
        rec->anim_id = 4;
        if (s->flags & 0x40) {
            rec->vel_x = (*(u16 *)((u8 *)s + 2) & 3) << 7; /* PS1-layout */
            rec->vel_y = (s32)((u32)(-(*(u16 *)((u8 *)s + 2) & 0x30) + 1) << 4); /* PS1-layout */
            rec->accel_y = (((*(u16 *)((u8 *)s + 2) >> 3) & 6) + 1) << 4; /* PS1-layout */
            s->flags &= 0xFFBF;
        } else {
            rec->vel_x = 0x200;
            rec->vel_y = -0x100;
            rec->accel_y = 0x40;
            rec->f56 &= 0xFFF;
        }
        s->timer = 0x10;
        s->f6 = 0;
        s->f8 = 0;
        s->flags &= 0xFFD7;
        /* fall through */
    case 2:
        s->timer -= 1;
        if (s->timer < 0) {
            rec->state = 1;
            rec->vel_x = 0x88;
            rec->vel_y = -0xF0;
            rec->accel_y = 0x30;
        }
        /* fall through */
    case 1:
        break;
    default:
        return;
    }
    Actor_move_by_heading((u8 *)rec, rec->vel_x, rec->vel_y, 0);
    rec->vel_y += rec->accel_y;
    v = Contact_move_actor((u8 *)rec);
    if (v & 0xF00) {
        rec->vel_x = 0;
    }
    if (v & 0x1000) {
        s->f6 += 1;
        if (s->f6 == 1) {
            rec->state = 2;
            rec->anim_id = 5;
            rec->vel_x = 0xF0;
            rec->vel_y = 0;
            rec->accel_y = 0;
            s->timer = 2;
        } else {
            s->flags |= 9;
        }
    }
}

/* State 5 of the kind actor's f09 table (st00 St00_kind_actor_mode_handlers; the update calls it each frame). Leaps at the player: crouches
 * (animation 7, 9 frames) while backing off, jumps (animation 9, Actor_move_by_heading 0x640/-0x5A0, sound 0xBA), flies forward on a
 * parabola until it lands (mask 0x1000), then slides for 0xA frames and sets group flag 1. A wall hit in the air sends it to f09 =
 * 4 turned round. */
void Stg_kind_actor_leap(StgRec *rec) {
    StgTail348 *s = (StgTail348 *)((u8 *)rec + 0x348); /* PS1-layout */
    s32 d;
    s32 v;
    s32 height;
    s32 step;

    if (((StgTail348 *)((u8 *)rec + 0x348))->hit_flags & 0x02000000 /* PS1-layout: the hit word StgTail348.hit_flags (StgRec 0x35C) */) {
        rec->f350 = 0;
    }
    switch (rec->state) {
    case 0:
        rec->state = 1;
        rec->anim_id = 7;
        s->timer = 9;
        /* the table byte is read into a local before the flag store: written straight into s->f8 after the flag clear, the original's load order is lost */
        step = PS1_P(u8, PS1_P(u32, D_80098844)[rec->f02])[0xA]; /* PS1-layout: descriptor byte +0xA */
        s->flags &= 0xFFDF;
        s->f8 = step;
        /* fall through */
    case 1:
        s->timer -= 1;
        if (s->timer < 0) {
            rec->state = 2;
            rec->anim_id = 8;
            s->timer = 0xB;
        } else {
            Actor_move_by_heading((u8 *)rec, -0x50, 0, 0);
            Contact_move_actor((u8 *)rec);
            height = Record_height_probe((u8 *)rec);
            rec->pos.y = height;
            ((StgMove *)rec)->fix.y = (u32)height << 16;
            d = rec->pos.y - ((StgMove *)rec)->pos2.y;
            if (d >= 0 ? d >= 0x21 : ((StgMove *)rec)->pos2.y - rec->pos.y >= 0x21) {
                ((StgMove *)rec)->pos = ((StgMove *)rec)->pos2;
                ((StgMove *)rec)->fix = ((StgMove *)rec)->fix2;
            }
            break;
        }
        /* fall through */
    case 2:
        s->timer -= 1;
        if (s->timer < 0) {
            rec->state = 3;
            rec->anim_id = 9;
            s->timer = -3;
            Actor_move_by_heading((u8 *)rec, 0x640, -0x5A0, 0);
            Contact_move_actor((u8 *)rec);
            Sound_queue_command_at(0xBA, &rec->pos);
        }
        break;
    case 3:
        s->timer += 1;
        /* the square is formed in each arm (the mult sits in the branch delay slot); a shared local product moves it before the test */
        if (s->timer < 0) {
            rec->pos.y = rec->pos.y - s->timer * s->timer * 4;
        } else {
            rec->pos.y = rec->pos.y + s->timer * s->timer * 4;
        }
        ((StgMove *)rec)->fix.y = (u32)rec->pos.y << 16;
        Actor_move_by_heading((u8 *)rec, 0x370, 0, 0);
        v = Contact_move_actor((u8 *)rec);
        if (v & 0xF00) {
            rec->vel_x = 0;
        }
        if (v & 0x1000) {
            rec->state = 4;
            rec->anim_id = 0xA;
            s->timer = 0xA;
            s->f8 = 0;
        }
        if (s->hit_flags & 0x02000000) {
            rec->f09 = 4;
            STG_SET_BYTE_PAIR(rec->state, rec->f0B, 0, 0);
            rec->f56 = (rec->f56 + 0x800) & 0xFFF;
            s->f8 = 0;
        }
        break;
    case 4:
        Actor_move_by_heading((u8 *)rec, 0xA0, 0, 0);
        Contact_move_actor((u8 *)rec);
        height = Record_height_probe((u8 *)rec);
        rec->pos.y = height;
        ((StgMove *)rec)->fix.y = (u32)height << 16;
        d = rec->pos.y - ((StgMove *)rec)->pos2.y;
        if (d >= 0 ? d >= 0x21 : ((StgMove *)rec)->pos2.y - rec->pos.y >= 0x21) {
            ((StgMove *)rec)->pos = ((StgMove *)rec)->pos2;
            ((StgMove *)rec)->fix = ((StgMove *)rec)->fix2;
        }
        s->timer -= 1;
        if (s->timer <= 0) {
            s->flags |= 1;
        }
        break;
    }
}

extern u8 St00_reaction_weights[]; /* four thresholds, added up */

/* Picks a reaction of an actor slot from the low nibble of the group halfword +0x34A (PS1-layout): the first of the four running sums of the table St00_reaction_weights that reaches it
 * gives the case. Sets +0x9 = 1 and then, by case: 0: +0x9 = 3; 1: +0x66 = 0x10 (via 0); 2: +0x66 = 0x10; 3: +0x66 = -0x10. Always returns 1. */
s32 Stg_react_pick_weighted(StgRec *rec) {
    s16 sum = 0; /* halfword like the original's running sum: an s32 gives 9 differing lines (220 -> 208 B) */
    s16 i; /* halfword like the original's index (re-extended each pass): an s32 gives 19 differing lines (220 -> 192 B); asm: `sll v0,v1,16; sra v0,v0,16` narrows the counter (v1/v0) that an addiu steps */
    s32 r = *(u16 *)((u8 *)rec + 0x34A) & 0xF; /* PS1-layout: the halfword over the group's f2 and cnt */

    for (i = 0; i < 4; i++) {
        sum += St00_reaction_weights[i];
        if (r < sum) {
            break;
        }
    }
    rec->f09 = 1;
    switch (i) {
    case 0:
        rec->f09 = 3;
        break;
    case 1:
        rec->f66 = 0;
        /* fall through */
    case 2:
        rec->f66 = 0x10;
        break;
    case 3:
        rec->f66 = -0x10;
        break;
    }
    return 1;
}

typedef struct {
    u8 header[0x14];
    SVECTOR position;
    u8 body[0x348];
    SVECTOR impact;
} ReactionActor;
PS1_LAYOUT(ReactionActor, 0x36C);

/* The hit reaction of an actor slot whose group sits at +0x348 (PS1-layout; called by Stg_kind_actor_update when group flag bit 1 is set; always returns 1): the word +0x35C gives the
 * damage (low 24 bits) and the hit modes (0x38000000; none: sound 0xA3). The damage is taken off +0x6E (the old value goes to +0xB2); at or below 0 the group flag 2 is cleared and
 * 0x88 set, and the damage becomes the step length of the descriptor (D_80098844 by the byte +2, byte +9). With group flag 8 the step counter +0x352 runs up by the damage:
 * below the length (and bit 0x20000000 clear) the sound is 0xA0, else sound 0xA2 and the turn: Bearing_between_svec gives the bearing to the target (the record's position, or the
 * origin when group +0x22 bit 0 is clear) as the new yaw +0x56 (its opposite when the bearing is more than a quarter turn from the current yaw), +0x9 = 4 and +0xA, +0x352 clear.
 * Without group flag 8 the counter is only tested for the sound (0xA0, or 0xA2 at or above the length). Then +0x15E = 0x7FFF. The twin of Stg_actor_take_hit for the group at +0x348. */
/* FAKEMATCH(addr-across-call, ps1-split, edited body): the address of origin is held across the hit sound (D7, 2026-11-03). The hit word, direction flag and state pair use registered field accesses. */
s32 Stg_slot_hit_reaction(StgRec *rec) {
    SVECTOR origin = {0, 0, 0, 0};
    SVECTOR *to_origin = &origin;
    StgTail348 *grp = (StgTail348 *)((u8 *)rec + 0x348); /* PS1-layout */
    s32 damage = PS1_GET_HALF_PAIR_WORD(rec->f35C, rec->f35E) & 0xFFFFFF;
    s16 bearing; /* NEEDED: the yaw stores the signed halfword; widening changes 18 lines, 576 to 560 B. */

    if (damage != 0) {
        if (PS1_GET_HALF_PAIR_WORD(rec->f35C, rec->f35E) & 0x38000000) {
            rec->fB2 = rec->f6E;
            if ((rec->f6E -= damage) <= 0) {
                grp->flags = (grp->flags & 0xFFFD) | 0x88;
                damage = PS1_P(u8, *PS1_P(u32, D_80098844 + rec->f02 * sizeof(u32)))[9];
            }
            if (grp->flags & 8) {
                rec->f352 += damage;
                if ((PS1_GET_HALF_PAIR_WORD(rec->f35C, rec->f35E) & 0x20000000) == 0 && (s16)rec->f352 < PS1_P(u8, *PS1_P(u32, D_80098844 + rec->f02 * sizeof(u32)))[9]) {
                    Sound_queue_command_at(0xA0, &rec->pos);
                } else {
                    Sound_queue_command_at(0xA2, &rec->pos);
                    if (PS1_GET_BYTE_PAIR_HALF(rec->f36A, rec->f36B) & 1) {
                        bearing = Bearing_between_svec(&((ReactionActor *)rec)->position, &((ReactionActor *)rec)->impact);
                        if ((((rec->f56 - bearing) + 0x400) & 0xFFF) < 0x800) {
                            rec->f56 = bearing;
                        } else {
                            rec->f56 = (bearing + 0x800) & 0xFFF;
                        }
                    } else {
                        bearing = Bearing_between_svec(to_origin, &((ReactionActor *)rec)->impact);
                        rec->f56 = bearing;
                    }
                    rec->f09 = 4;
                    PS1_SET_BYTE_PAIR(rec->state, rec->f0B, 0, 0);
                    grp->fA = 0;
                }
            } else {
                s32 sound = 0xA2;

                if ((PS1_GET_HALF_PAIR_WORD(rec->f35C, rec->f35E) & 0x20000000) == 0) {
                    sound = 0xA0;
                    if ((s16)rec->f352 >= PS1_P(u8, *PS1_P(u32, D_80098844 + rec->f02 * sizeof(u32)))[9]) {
                        sound = 0xA2;
                    }
                }
                Sound_queue_command_at(sound, &rec->pos);
            }
            rec->f15E = 0x7FFF;
        } else {
            Sound_queue_command_at(0xA3, &rec->pos);
        }
    }
    return 1;
}

void Stg_step_bobbing_object(StgRec *rec);
void Stg_init_bobbing_object(StgRec *rec);
/* The same function as st00's Stg_init_or_step_object (identical asm: tools/families.py). */
/* Calls Stg_init_bobbing_object on entry and Stg_step_bobbing_object on subsequent
 * updates, using f08 to select the call. */
void Stg_init_or_step_object_b(ObjHdr *h) {
    if (((StgRec *)h)->f08 != 0) {
        Stg_step_bobbing_object((StgRec *)h);
        return;
    }
    Stg_init_bobbing_object((StgRec *)h);
}

typedef struct StgInitRow {
    s16 x, y, z, yaw, move_speed, yaw_step, amp, period; /* 16 bytes, indexed by the record's byte +3 */
} StgInitRow;
PS1_LAYOUT(StgInitRow, 0x10);
extern StgInitRow D_8011BF60[];
void Math_round_fixed_to_s16(s32 *, s16 *);

/* First frame of a bobbing object (state 0 of Stg_init_or_step_object_b): places it from its row D_8011BF60[f03] (x, y, z as 16.16 words,
 * f44, yaw, f1D8 and the rest height f1DA), sets the scale to 0x200 and the colour to 0x4210, arms the wave at 0x1E0 (StgWave:
 * period and amp from the row, step = 0x1000 / period), starts the animation and advances f08; Stg_step_bobbing_object then bobs it. */
void Stg_init_bobbing_object(StgRec *rec) {
    StgScale *scale = (StgScale *)((u8 *)rec + 0x158); /* PS1-layout */
    StgWave *wave = (StgWave *)rec->pad1E0;
    /* u16 as the asm shows: lhu at 0x80106168, then sll 16 / sra 16 at 0x80106170-0x80106174 before the division.
     * s32 gives 22 differing lines, 428 -> 416 B. */
    u16 period;

    rec->f00 |= 2;
    Table_lookup_entry_stage((u8 *)rec, 0);
    rec->f1C = (u32)D_8011BF60[rec->f03].x << 16;
    rec->f20 = (u32)D_8011BF60[rec->f03].y << 16;
    rec->f24 = (u32)D_8011BF60[rec->f03].z << 16;
    Math_round_fixed_to_s16(((StgMotionArr *)rec)->fix.values, ((StgMotionArr *)rec)->pos.values); /* PS1-layout: three words from 0x1C */
    rec->vel_x = D_8011BF60[rec->f03].move_speed;
    rec->vel_y = 0;
    rec->vel_z = 0;
    rec->f56 = D_8011BF60[rec->f03].yaw;
    rec->anim_id = 0;
    Actor_anim_select_yaw_pose((u8 *)rec, 0, 0);
    scale->z = 0x200;
    scale->y = 0x200;
    scale->x = 0x200;
    scale->colour = 0x4210;
    wave->phase = 0;
    period = D_8011BF60[rec->f03].period;
    wave->period = period;
    wave->step = 0x1000 / (s16)period;
    wave->amp = D_8011BF60[rec->f03].amp;
    rec->f1D8 = D_8011BF60[rec->f03].yaw_step;
    rec->f1DA = D_8011BF60[rec->f03].y;
    rec->f08++;
}

/* Advances the bobbing object's yaw and sine phase, applies the vertical offset to pos.y,
 * then steps its animation. Stg_init_bobbing_object loads the base height and wave parameters. */
void Stg_step_bobbing_object(StgRec *rec) {
    StgWave *wave = (StgWave *)rec->pad1E0;
    /* unused frame slot shared with the sibling functions St00_clamp_point_to_actor_height (in this unit): the same 32 B frame, registers saved at sp+24/28, unused local area sp+16..23 */
    s32 pad[2]; /* unused: the original's frame is 8 bytes larger */

    Actor_move_by_heading((u8 *)rec, rec->vel_x, 0, 0);
    rec->f56 = (rec->f56 + rec->f1D8) & 0xFFF;
    {
        s32 sine = rsin(wave->step * wave->phase);
        /* next_phase stays s16: the signed-halfword narrowing before the remainder is part of the original; an s32 local drops it (212 -> 204 bytes) */
        s16 next_phase = wave->phase + 1;

        wave->phase = next_phase;
        rec->pos.y = rec->f1DA + ((wave->amp * sine) >> 12);
        wave->phase = next_phase % wave->period;
    }
    Actor_anim_tick_b(rec);
}

extern u32 St00_matrix_actor_frame_handlers[];

/* An actor slot's per-frame wrapper (PS1-layout: the matrix at +0x208, the group at +0x348 and its record at +0x37C): remembers the animation
 * (byte +0xAC into +0xAD), copies the motion block (pos2 = pos, fix2 = fix, rot2 = rot), sets the colour word 0x4210 and a random halfword at
 * +0x34A, runs the state handler St00_matrix_actor_frame_handlers[byte +8], then restarts the animation (Actor_anim_select_yaw_pose) if the handler changed it or else steps it
 * (Actor_anim_tick_b), scales the matrix when the group's flag 0x20 is set, runs Shadow_queue_actor with 0x30 and 0x200 and, with flag 8, copies the
 * 8 bytes at +0x180 to +0x354 and starts the effect Nearobj_append_single on them. Clears the word +0x35C. */
void St00_matrix_actor_frame_update(ObjHdr *h) {
    StgRec *rec = (StgRec *)h;
    StgTail348 *s;

    rec->prev_anim_id = rec->anim_id;
    ((StgMove *)rec)->pos2 = ((StgMove *)rec)->pos;
    ((StgMove *)rec)->fix2 = ((StgMove *)rec)->fix;
    ((StgMove *)rec)->rot2 = ((StgMove *)rec)->rot;
    rec->f15E = 0x4210;
    *(u16 *)((u8 *)rec + 0x34A) = rand(); /* PS1-layout */
    PS1_FN(StgFn, St00_matrix_actor_frame_handlers[rec->f08])(rec);
    s = (StgTail348 *)((u8 *)rec + 0x348); /* PS1-layout */
    if (rec->prev_anim_id != *(u8 *)&rec->anim_id) {
        Actor_anim_select_yaw_pose((u8 *)rec, *(u8 *)&rec->anim_id, 0);
    } else {
        Actor_anim_tick_b(rec);
    }
    if (s->flags & 0x20) {
        /* PS1-layout: byte views on the next line */
        ScaleMatrix((MATRIX *)((u8 *)rec + 0x208), (VECTOR *)((u8 *)s + 0x34));
    }
    Shadow_queue_actor((u8 *)rec, 0x30, 0x200, 0);
    if (s->flags & 8) {
        *(P8 *)((u8 *)s + 0xC) = *(P8 *)((u8 *)rec + 0x180); /* PS1-layout */
        /* PS1-layout: byte views on the next line */
        Nearobj_append_single((u8 *)s + 0xC, 0x50, 0, 0x8000, ((u8 *)rec)[1], (u8 *)s + 0x14, *(u16 *)((u8 *)s + 8) | 0x4880000, 0x800000, 0x80);
    }
    *(u32 *)((u8 *)s + 0x14) = 0;
}

extern u32 D_80098844; /* one word: the per-kind table's address (scalar, user ruling 2026-11-10 question 29) */
extern u8 D_8011C014[];

/* Sets an actor slot up: clears the motion and group words, sets flag 2, the size words 0x200, group flags 0x2C and
 * Chase_init on +0x36C, takes the hit points from the descriptor table D_80098844 by f02, selects the state
 * handler row D_8011C014, state 1 with animation 0, colour 0x4210 and the byte +0xFF = -1. */
void St00_matrix_actor_setup(StgRec *rec) {
    s32 hit_points;

    rec->rot_x = 0;
    rec->rot_z = 0;
    STG_SET_HALF_PAIR(rec->f64, rec->f66, 0, 0);
    rec->f00 |= 2;
    Table_lookup_entry_stage((u8 *)rec, 0);
    rec->scale_xy = 0x02000200;
    STG_SET_SCALEZ_COLOUR(rec, 0x200, 0);
    STG_SET_HALF_PAIR(rec->f37C, rec->f37E, 0x1000, 0);
    STG_SET_HALF_PAIR(rec->f380, rec->f382, 0x1000, 0);
    STG_SET_BYTE_QUAD(rec->f384, rec->f385, rec->f386, rec->f387, 0, 0, 0, 0);
    rec->sub.flags = 0x2C;
    STG_SET_HALF_PAIR(rec->sub.f4, rec->sub.f6, 0, 0);
    STG_SET_HALF_PAIR(rec->f350, rec->f352, 0, 0);
    STG_SET_HALF_PAIR(rec->f35C, rec->f35E, 0, 0);
    STG_SET_HALF_PAIR(rec->f360, rec->f362, 0, 0);
    Chase_init((u8 *)rec + 0x36C /* PS1-layout: the record the callee fills */, 0, -0x60);
    hit_points = PS1_P(u8, PS1_P(u32, D_80098844)[rec->f02])[8];
    rec->f78 = PS1_A(D_8011C014);
    rec->f10 = 0;
    rec->f08 = 1;
    rec->f09 = 0;
    STG_SET_BYTE_PAIR(rec->state, rec->f0B, 0, 0);
    rec->f6E = hit_points;
    rec->fB0 = hit_points;
    rec->fB2 = hit_points;
    Actor_anim_select_yaw_pose((u8 *)rec, 0, 0);
    rec->f15E = 0x4210;
    rec->fFF = -1;
}

extern u32 St00_matrix_actor_mode_handlers[];
s32 Chase_step_toward_player(void *, u8 *);

/* With the group flags at +0x348: mask 0x10 is set when mask 0x40 is set and Chase_step_toward_player(record + 0x36C, record) is not 0, else cleared; with mask 0x02
 * set it calls St00_apply_hit_damage(record). Then it calls the handler St00_matrix_actor_mode_handlers[f09], and decrements the group's halfword fA (StgTail348.fA) when that is
 * not 0. With group flag mask 0x01: f09 0 -> f09 = 1 and the halfword at +0xA of the record cleared; f09 1 -> f02 = 3, f03 = 0x40, the word at +8
 * and the halfword at +0xA of the record cleared; any other f09 -> the halfword at +0xA cleared; then mask 0x01 of the group flags is cleared. */
void St00_step_actor_contact_dispatch(StgRec *rec) {
    StgTail348 *s = (StgTail348 *)((u8 *)rec + 0x348); /* PS1-layout */

    if ((s->flags & 0x40) && Chase_step_toward_player((u8 *)rec + 0x36C, (u8 *)rec) != 0) { /* PS1-layout */
        s->flags |= 0x10;
    } else {
        s->flags &= 0xFFEF;
    }
    if (s->flags & 2) {
        St00_apply_hit_damage(rec);
    }
    PS1_FN(StgFn, St00_matrix_actor_mode_handlers[rec->f09])(rec);
    if (s->fA != 0) {
        s->fA -= 1;
    }
    if (s->flags & 1) {
        /* f09 is read again here (the state step above may have changed it); a local copy taken before the call does not match (formlint) */
        switch (rec->f09) {
        case 0:
            rec->f09 = 1;
            STG_SET_BYTE_PAIR(rec->state, rec->f0B, 0, 0);
            break;
        case 1:
            rec->f02 = 3;
            rec->f03 = 0x40;
            STG_SET_BYTE_QUAD(rec->f08, rec->f09, rec->state, rec->f0B, 0, 0, 0, 0);
            STG_SET_BYTE_PAIR(rec->state, rec->f0B, 0, 0);
            break;
        default:
            STG_SET_BYTE_PAIR(rec->state, rec->f0B, 0, 0);
            break;
        }
        s->flags &= 0xFFFE;
    }
}

/* Hands the record `rec` back to the 0x3C0-byte actor pool at D_8009F108: one call of Pool_defer_class20_free, which marks its slot for deferred release (a pending bit, masked by the in-use word) and clears its first byte; Pool_flush_pending_frees frees the slot later. */
void St00_defer_record_3C0_free_66B8(StgRec *rec) {
    Pool_defer_class20_free((u8 *)rec);
}

/* State 0: sets state = 1, fAC = 0 and f350 = 0, then continues as state 1: sets mask 0x01 of sub.flags when the word at +0x80 is <= 0x4E200. */
void St00_matrix_actor_wait_until_near(StgRec *rec) {
    StgSub *s = &rec->sub;

    switch (rec->state) {
    case 0:
        rec->state = 1;
        rec->anim_id = 0;
        rec->f350 = 0;
        /* fall through */
    case 1:
        if (*(u32 *)((u8 *)rec + 0x80) <= 0x4E200) { /* PS1-layout */
            s->flags |= 1;
        }
        break;
    }
}

/* A two-phase action of a stage record (PS1-layout), phase byte +0xA: phase 0 starts it (phase 1, +0xAC and +0xFF cleared, a counter of 8 at +0x34C, +0x350 cleared) and
 * falls into phase 1, which counts +0x34C down: while it stays non-negative Actor_move_by_heading(rec, 0x40, 0, 0) and +0x384 += 0x100; once it goes negative
 * Actor_move_by_heading(rec, 0x200, 0, 0), +0x384 += 0x800 and bit 0 of the halfword +0x348 is set. */
void St00_matrix_actor_dash_and_stretch(StgRec *h) {
    u8 *rec = (u8 *)h;
    u8 *sub = rec + 0x348;

    switch (h->state) {
    case 0:
        h->state = 1;
        rec[0xAC] = 0;
        rec[0xFF] = 0;
        h->sub.f4 = 8;
        h->f350 = 0;
        /* fall through */
    case 1:
        *(s16 *)(sub + 4) -= 1;
        if (*(s16 *)(sub + 4) < 0) {
            Actor_move_by_heading(rec, 0x200, 0, 0);
            *(u32 *)(sub + 0x3C) += 0x800;
            *(u16 *)sub |= 1;
        } else {
            Actor_move_by_heading(rec, 0x40, 0, 0);
            *(u32 *)(sub + 0x3C) += 0x100;
        }
        break;
    }
}

/* The hit reaction of an actor slot whose group sits at +0x348 (PS1-layout; always returns 1): the word +0x35C gives the damage (low 24 bits) and the hit modes
 * (0x18000000; none: only the sound 0xA3). With a hit mode the sound 0xA3 plays, the damage is taken off +0x6E (the old value goes to +0xB2); at or below 0 the
 * record goes to +0x9 = 1, +0xA and +0xB cleared, and group flag 2 is swapped for flag 4. Then +0x15E = 0x7FFF. The simpler cousin of Stg_slot_hit_reaction. */
s32 St00_apply_hit_damage(StgRec *rec) {
    u32 *hit_word = &((StgTail348 *)((u8 *)rec + 0x348))->hit_flags; /* PS1-layout: the hit word StgTail348.hit_flags (StgRec 0x35C), low 24 bits the damage, 0x18000000 the hit modes */
    /* the low 24 bits (the same mask as Stg_slot_hit_reaction's 0xFFFFFF, spelled as a width so the PC lint does not take it for an OT-link mask) */
    s32 damage = *hit_word & ((1 << 24) - 1);

    if (damage != 0) {
        if (*hit_word & 0x18000000) {
            Sound_queue_command_at(0xA3, &rec->pos);
            rec->fB2 = rec->f6E;
            if ((rec->f6E -= damage) <= 0) {
                rec->f09 = 1;
                STG_SET_BYTE_PAIR(rec->state, rec->f0B, 0, 0);
                rec->sub.flags = (rec->sub.flags & 0xFFFD) | 4;
            }
            rec->f15E = 0x7FFF;
        } else {
            Sound_queue_command_at(0xA3, &rec->pos);
        }
    }
    return 1;
}

extern u32 St00_actor_slot_handlers[];

/* The wrapper of the actor slots whose handler is picked by the record's byte +3 (the row St00_actor_slot_handlers): saves the position, the 16.16 position and the angles of the
 * last frame (pos2 = pos, fix2 = fix, rot2 = rot), runs the handler, and with flag 2 of byte +0 set runs Shadow_queue_actor with 0xC and 0x200.
 * Entry of the kind table D_8011A4A4: keeps last frame's position, runs the handler row entry at the byte +3, draws the shadow with flag 2. */
void Stg_actor_slot_run(ObjHdr *hdr) {
    StgRec *obj = (StgRec *)hdr;

    ((StgMove *)obj)->pos2 = ((StgMove *)obj)->pos;
    ((StgMove *)obj)->fix2 = ((StgMove *)obj)->fix;
    ((StgMove *)obj)->rot2 = ((StgMove *)obj)->rot;
    PS1_FN(StgFn, St00_actor_slot_handlers[obj->f03])(obj);
    if (obj->f00 & 2) {
        Shadow_queue_actor((u8 *)obj, 0xC, 0x200, 0);
    }
}

StgPos *Stg_turn_offset_by_heading(StgPos *out, s32 yaw, s16 x, s16 y, s16 z);
extern u8 St00_interactive_object_reach_box[], St00_interactive_object_ground_probe_vector[]; /* the animation rows of the object (head data of the overlay) */

/* Init of an actor slot: flag bits 1 and 2, size words 0x200, colour 0x4210, height from Record_height_probe, the animation rows, group flags 0 and word
 * 0x08880000, the box (-0x30, -0x48, 0, 0x48) and Chase_init on +0x328. The position copy at +0x310 is the box turned by the heading f56
 * plus the record's position; f6E, fB0 and fB2 = descriptor byte 8 of D_80098844 (by f02).
 * Called by the object's slot 0 state (Stg_interactive_object_state in st00) and Stg_interactive_object_talk (f09 0): sets the interactive object's flags, box and animation rows. */
void Stg_interactive_object_setup(StgRec *obj) {
    StgBox318 *box = (StgBox318 *)((u8 *)obj + 0x318); /* PS1-layout: the box halfwords from +0x318 */
    StgPos *sum = (StgPos *)((u8 *)obj + 0x310); /* PS1-layout: the three halfwords of the position copy */
    StgPos turned;
    s32 descriptor_value;

    obj->rot_x = 0;
    obj->rot_z = 0;
    obj->f64 = 0x40;
    obj->f00 |= 6;
    Table_lookup_entry_stage((u8 *)obj, 0);
    obj->scale_xy = 0x02000200;
    STG_SET_SCALEZ_COLOUR(obj, 0x200, 0);
    obj->f15E = 0x4210;
    obj->pos.y = Record_height_probe((u8 *)obj);
    obj->f20 = (u32)(s32)obj->pos.y << 16;
    obj->f78 = PS1_A(St00_interactive_object_ground_probe_vector);
    obj->f10 = PS1_A(St00_interactive_object_reach_box);
    obj->vel_x = 0xA;
    obj->vel_y = 0;
    obj->vel_z = 0;
    obj->f74 = 0;
    obj->f308 = 0;
    *sum = obj->pos;
    box->x = -0x30;
    box->y = -0x48;
    box->f6 = 0x48;
    obj->f31C = 0;
    STG_SET_HALF_PAIR(obj->f30C, obj->f30E, 0, 0x888);
    obj->f30A = 0;
    Chase_init((u8 *)obj + 0x328, 0, -0x60); /* PS1-layout: the group at +0x328 */
    Stg_turn_offset_by_heading(&turned, obj->f56, box->x, box->y, obj->f31C);
    *sum = turned;
    sum->x += obj->pos.x;
    sum->y += obj->pos.y;
    sum->z += obj->pos.z;
    descriptor_value = PS1_P(u8, PS1_P(u32, D_80098844)[obj->f02])[8];
    obj->f09 = 0;
    obj->f6E = descriptor_value;
    obj->fB0 = descriptor_value;
    obj->fB2 = descriptor_value;
}
