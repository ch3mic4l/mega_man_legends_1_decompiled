#ifndef OVL_ST1D_DECLS_H
#define OVL_ST1D_DECLS_H

#include "nearobj.h"
#include "common.h"
#include "ps1ptr.h"
#include "memmap.h"
#include "ovl/stgrec.h"
#include "ovl/stgacttail.h"
#include "stgqueue.h"
#include "stgmove.h"
#include "actoranim.h"
#include "scene.h"
#include "objhdr.h"
#include "psyq/libc.h"
#include "plwork.h"
#include "psyq/libgpu.h"
#include "gamehelpers.h"
#include "stgturn.h"
#include "playerpos.h"
#include "gte.h"
#include "actorhelpers.h"
#include "bearing.h"
#include "psyq/libgte.h"
#include "stagedata.h"
#include "ovl/stganim.h"
#include "stgreq_ids.h"

/* The declarations shared by the code files of the st1d overlay (src/ovl/st1d/): its types, the data its code reads and every function it calls. */
/* The sub-record at 0x328 of this kind of stage object (PS1-layout, 0x50 bytes seen): flags, a shadow record at 0xC, a turn rate at 0x3C, the addresses of two
 * child records at 0x44 and a loop index at 0x4C. */
typedef struct {
    u16 flags;      /* 0x00 */
    u8 pad02[0x6];
    u16 attack;     /* 0x08 */
    u8 pad0A[0x2];
    StgPos pos;     /* 0x0C */
    u32 hit_word;   /* 0x14 */
    u8 pad18[0x24];
    u16 turn;       /* 0x3C */
    u8 pad3E[0x6];
    u32 children[2]; /* 0x44, addresses of child records (PS1_P) */
    s32 child_index; /* 0x4C */
} St1dRec328;
PS1_LAYOUT(St1dRec328, 0x50);
/* The group at 0x328 of the record as Stg_obj_links_step_head_track and Stg_actor_mode_update (was func_80105914) see it (PS1-layout, offsets from 0x328): the flags at the start, the halfword at +6
 * (a table index, Stage_pickup_drop_row's argument), the countdown halfwords at +0xA, +0x34, +0x36 and +0x38, the heading at +0x3C, the addresses of three objects at
 * +0x40, +0x44 and +0x48 and of the made effect record at +0x50 (the latter two functions' StgFx pool slot). */
typedef struct {
    u16 flags;      /* 0x00 */
    u8 pad02[0x4];
    s16 drop_row;   /* 0x06 */
    u8 pad08[0x2];
    s16 timer;      /* 0x0A */
    u8 pad0C[0x28];
    s16 f34;        /* 0x34 */
    s16 f36;        /* 0x36 */
    u16 defeat_timer; /* 0x38 */
    u8 pad3A[0x2];
    u16 turn;       /* 0x3C */
    u8 pad3E[0x2];
    u32 f40;        /* 0x40, address of an object (PS1_P) */
    u32 link_b;     /* 0x44, address of an object (PS1_P) */
    u32 link_c;     /* 0x48, address of an object (PS1_P) */
    u8 pad4C[0x4];
    u32 burst;      /* 0x50, address of the made effect record (PS1_P) */
} Stg1dGrp328D;
PS1_LAYOUT(Stg1dGrp328D, 0x54);
/* The group at 0x328 of the record as Stg_dash_and_slide_attack sees it (PS1-layout, offsets from 0x328): the flags at the start, a countdown halfword at +4 and a
 * second halfword at +8, the heading at +0x3C, the addresses of three objects at +0x40, +0x44 and +0x48, of the made record at +0x54 and of the player at +0x58. */
typedef struct {
    u16 flags;      /* 0x00 */
    u8 pad02[0x2];
    s16 timer;      /* 0x04 */
    u8 pad06[0x2];
    s16 attack;     /* 0x08 */
    u8 pad0A[0x32];
    u16 turn;       /* 0x3C */
    u8 pad3E[0x2];
    u32 link_a;     /* 0x40, address of an object (PS1_P) */
    u32 link_b;     /* 0x44, address of an object (PS1_P) */
    u32 link_c;     /* 0x48, address of an object (PS1_P) */
    u8 pad4C[0x8];
    u32 shot;       /* 0x54, address of the made record (PS1_P) */
    u32 player;     /* 0x58, address of the player record (PS1_P): Stg_approach_player and Stg_dash_and_slide_attack read it as PL_WORK */
} Stg1dGrp328C;
PS1_LAYOUT(Stg1dGrp328C, 0x5C);
typedef void StgFnU8(u8 *);
typedef struct {
    u8 b[8];
} Bytes8U; /* unaligned-capable 8-byte copy unit */
/* The effect record Pool_take_class60_actor returns, as this spawner fills it (PS1-layout: the kind bytes, the byte at +0xF, the position at +0x14 and the
 * 16.16 position at +0x1C). */
/* The tail of the record at 0x348 as this spawner reads it: the halfword at +0x6A (PS1-layout, 0x6C bytes from the record offset 0x348). */
typedef struct {
    u8 pad0[0x6A];
    u16 spread_seed;
} StgBurstSub;
PS1_LAYOUT(StgBurstSub, 0x6C);
typedef struct {
    u8 kind;        /* 0x00 */
    u8 pool_id; /* Byte 1: pool class and slot index, set by Pool_reset_actor_pools. */
    u8 f2;          /* 0x02 */
    u8 pad3;
    u8 f4;          /* 0x04 */
    u8 pad5[0xA];
    s8 shot_kind;          /* 0x0F */
    u8 pad10[0x4];
    StgPos pos;     /* 0x14 */
    StgPos32 fix;   /* 0x1C */
    u8 pad2C[0x28]; /* 0x2C: the helpers Effect_set_velocity_toward_point and Math_aim_at_target_with_lead write halfwords at 0x44..0x50 of the spawned record */
} StgBurst;
PS1_LAYOUT(StgBurst, 0x54);
/* The head of the record through its 0x90 trail, for the halfword/byte fields the compiler keeps apart from the char stores (PS1-layout). */
typedef struct {
    u8 pad0[0x90];
    u16 sample_x;        /* 0x90 */
    u16 sample_y;        /* 0x92 */
    u16 sample_z;        /* 0x94 */
    u8 shape_u;         /* 0x96 */
    u8 shape_v;         /* 0x97 */
    u16 base_radius;        /* 0x98 */
    u16 frame_phase;        /* 0x9A */
    u32 f9C;        /* 0x9C */
} StgTail90;
PS1_LAYOUT(StgTail90, 0xA0);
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
typedef struct { s16 a, b, c, d; } P8; /* two words copied as one unit (lwl/lwr pairs in the asm), halfword aligned */
PS1_LAYOUT(P8, 8);
/* The header of a stage's spawn list (PS1-layout): the list at +8. */
typedef struct {
    u16 h0, h2;
    u32 pad4;
    u32 list; /* 0x08: the PS1 address of the StgSpawnEnt list */
} StgSpawnHdr;
PS1_LAYOUT(StgSpawnHdr, 12);
typedef struct {
    s8 b[3];
} Row3;
PS1_LAYOUT(Row3, 3);
extern u8 D_80098788;
extern u32 D_80098844;
extern u8 D_800989F8[];
extern s32 D_800989FC;
extern u32 D_80098A58;
extern u8 D_800AD168[]; /* main's image-word table */
extern s16 D_800B51C8[];
extern u8 Player_work_fix[]; /* Player_work + 0x1C (PL_WORK fix), a symbol of its own in the original */
extern s16 D_800B5206[];
extern s8 D_800B5320;
extern s8 D_800C1B61[];
extern s8 D_800C1B62[];
extern s16 D_800C3560[];
extern s16 D_800C3562[];
extern s16 D_800C3564[];
extern s16 D_800C356A[];
extern s8 D_800C356C; /* scalar as main's game_800155A4.c: [0] twice in one block shares the address and breaks the match */
extern s8 D_800C356D[];
extern u8 D_800C3570[];
extern u8 D_800C3571[];
extern Row3 St1d_sprite_fx_kind_3_sizes;
extern Row3 St1d_sprite_fx_kind_3_modes;
extern s32 St1d_pool_20_handler_rows;
extern s32 St1d_pool_40_handler_rows;
extern s32 Subcity_pool_60_handlers;
extern s32 Subcity_stage_effect_kind_handlers;
extern s32 Subcity_pool_C0_handlers;
extern s32 St1d_pool_E0_handlers;
extern u32 St1d_area_handler_rows[];
extern u32 St1d_actor_and_child_handlers[];
extern u32 St1d_path_anim_handlers[];
extern u32 Subcity_path_motion_handlers[];
extern u8 Subcity_path_row_x[];
extern u8 Subcity_path_row_z[];
extern u8 St1d_path_target_x_offsets[];
extern u8 St1d_path_target_z_offsets[];
extern u32 St1d_obj_links_handlers[];
extern u32 St1d_linked_actor_modes[];
extern u8 St1d_linked_object_ground_probe_vector[]; /* the overlay table whose address f78 holds */
extern s16 Subcity_child_side_offsets[];
extern u8 St1d_branch_heading_offsets[];
extern u32 St1d_actor_mode_handlers[];
extern u8 St1d_hopping_actor_ground_probe_vector[];
extern u8 Subcity_forward_hop_steps[];
extern u8 St1d_slow_forward_hop_steps[];
extern StgPos St1d_take_hit_bearing_origin;
extern u32 St1d_actor_with_children_modes[];
extern u32 St1d_close_range_states[];
extern u32 St1d_actor_reaction_handlers[];
extern u32 Subcity_linked_part_handlers[];
extern u32 Subcity_linked_part_clip_handlers[];
extern u32 St1d_gunner_handlers[];
extern u32 St1d_gunner_mode_handlers[];
extern u8 St1d_gunner_burst_point_indices[];
extern u8 Subcity_gunner_burst_effect_parameters[];
extern u16 St1d_burst_heading_offsets[];
extern u32 Subcity_object_with_children_handlers[];
extern u8 St1d_alt_variant_actor_ground_probe_vector[];
extern u32 Subcity_alt_variant_handlers[];
extern u32 Subcity_alt_close_range_states[];
extern u32 Subcity_alt_hop_states[];
extern u8 St1d_sprite_drop_flag8_clear_frame_bytes_96[];
extern u8 St1d_sprite_drop_flag8_clear_frame_bytes_97[];
extern u8 St1d_sprite_drop_flag8_set_frame_bytes_96[];
extern u8 St1d_sprite_drop_flag8_set_frame_bytes_97[];
extern u32 St1d_sprite_drop_states[];
extern u32 St1d_enemy_shot_handlers[];
extern u8 St1d_enemy_shot_frame_bytes_96[];
extern u8 St1d_enemy_shot_frame_bytes_97[];
extern u32 St1d_watch_handlers[];
extern u8 Subcity_reentry_x[];
extern u8 Subcity_reentry_y[];
extern u8 Subcity_reentry_z[];
extern u8 Subcity_reentry_angle[];
extern u8 Subcity_reentry_entry[];
extern u32 Subcity_key_door_handlers[];
extern u32 St1d_sprite_fx_handlers[];
extern u32 St1d_anim_handlers[];
extern u32 Subcity_street_controller_states[];
extern u32 Subcity_street_controller_kinds[];
extern s16 St1d_street_message_entry_z_thresholds[];
extern u32 Subcity_street_message_flags[];
extern u32 Subcity_key_count_flags[];
extern u32 Subcity_fade_trigger_flags[];
extern u32 St1d_interactive_object_handlers[];
extern u8 St1d_interactive_object_reach_box[];
extern u8 St1d_interactive_object_ground_probe_vector[];
extern StgPos Subcity_child_step_saved_position;
extern StgPos32 Subcity_child_step_saved_fixed_position;
extern s8 Game_stage[];
void Sound_request_mix_fade(u8 arg0);
s32 Sce_flag_test(u32 n);
void Sce_flag_set(u32);
void Game_advance_pending_chapter(void);
void Scene_update_paired_slot_flags(s32 arg0, s32 arg1, s32 arg2);
void Shadow_queue_actor(u8 *actor, s32 flags8, s32 div64, s32 top2);
void Shadow_queue_at_ground(void *, s32, s32, s32);
void Table_lookup_entry_stage(u8 *, u8 *);
void Actor_move_by_heading(u8 *rec, s32 a, s32 b, s32 c);
void Math_aim_at_target_with_lead(u8 *, PL_WORK *, s32, s32, s32);
void Effect_set_velocity_toward_point(u8 *, StgPos *, s32);
s32 Bearing_between_svec(SVECTOR *, SVECTOR *);
u8 *Pool_take_class20_actor(void);
u8 *Pool_take_class40_actor(void);
u8 *Pool_take_class60_actor(void);
u8 *Pool_take_classE0_object(void);
u8 *Pool_take_classE0_object_at(s32 arg0);
void Pool_defer_class20_free(u8 *arg0);
void Pool_defer_class40_free(u8 *arg0);
void Pool_defer_class60_free(u8 *arg0);
void Pool_release_small_effect(u8 *arg0);
void Pool_defer_classC0_free(u8 *arg0);
void Pool_defer_classE0_free(u8 *arg0);
void Actor_anim_select_yaw_pose(u8 *, s32, s32);
void Actor_anim_select_no_yaw_pose(u8 *, s32, s32);
void Actor_anim_tick_b(void *rec);
void Actor_pose_build_yaw(u8 *);
void Actor_reset_13_joint_scales(u8 *);
void Actor_joint_pose_build(u8 *rec, MATRIX *m);
void Chase_init(u8 *, u8, u32);
s32 Chase_step_toward_player(void *, u8 *);
void Stage_idx_damage_hit_mask(s32 a, s32 b);
void Actor_work_clear(u8 *arg0);
void Stage_pickup_drop_first(void *, void *);
s32 Record_height_probe(u8 *);
s32 Contact_probe_actor(u8 *);
s32 Contact_move_actor(u8 *);
void Hit_queue_test(u8 *rec, s32 kind, s32 arg, u32 val);
s32 Moji_start_stage_message(s32, s32);
void Stg_install_object_tables(void);
void Stg_clear_entry_word(void);
void Stg_area_row_handler_run(void);
void Subcity_area_0_enable_slot_0_until_flag_616(StgRec *h);
void Subcity_area_1_enable_slot_0_until_flag_617(StgRec *h);
void Subcity_area_2_enable_slot_0_until_flag_618(StgRec *h);
void Subcity_step_area_03_idle(StgRec *arg0);
void Subcity_step_area_04_idle(StgRec *arg0);
void Subcity_step_area_05_idle(StgRec *arg0);
void St1d_actor_and_child_run(ObjHdr *h);
void St1d_defer_class40_free_0E38(StgRec *h);
void Stg_dispatch_f0B_handler(StgRec *arg0);
void Stg_link_wait_step(StgRec *rec);
void St1d_path_start_anim_by_link_byte(StgRec *h);
/* PS1-layout: the halfword at +0x430 counts frames up to 0x5A, then the byte at +0xAC is set to 4; before that the handler at
 * Subcity_path_motion_handlers[byte +9] runs on the record. */
void St1d_path_step_90_frames_then_anim_4(StgRec *h);
void St1d_path_wait_fa7_then_reset(StgRec *h);
void St1d_path_wait_fa7_then_anim_2(StgRec *arg0);
void St1d_path_wait_link_fa7_then_anim_3(StgRec *h);
void St1d_step_burst_then_fade(StgRec *h);
/* PS1-layout: a table of 10-byte rows indexed by the byte at +0x438; the halfwords at +0x14, +0x18, +0x420 and +0x424 are set from
 * the rows, and the words at +0x1C and +0x20 from the halfwords at +0x14 and +0x16 (shifted up by 16). */
void Stg_path_load_row_and_target(u8 *arg0);
/* PS1-layout: the halfword at +0x56 advances by +0x426 (masked to 12 bits); the halfwords at +0x14 and +0x18 are +0x420 and +0x424
 * moved by the sine and cosine of the angle at +0x428 scaled by +0x42A, and the words at +0x1C, +0x20 and +0x24 are the halfwords
 * at +0x14, +0x16 and +0x18 shifted up by 16. */
void St1d_path_step_arc(u8 *arg0);
void Stg_path_load_row_position(u8 *arg0);
s32 Stg_obj_links_check_hit(StgRec *arg0);
void St1d_defer_record_3C0_free_5B78(StgRec *arg0);
s32 Stg_turn_pick_weighted(StgRec *);
void Stg_actor_spawn_shot(StgRec *arg0);
s32 Stg_actor_take_hit(StgRec *arg0);
void Stg_actor_with_children_step(StgRec *rec);
s32 Stg_actor_damage_take(StgRec *arg0);
void Stg_actor_variant_release(StgRec *arg0);
void Stg_actor_reaction_turn_quarter(StgRec *arg0);
void Stg_actor_patrol_wait_timer(StgRec *arg0);
void Stg_actor_patrol_turn_back(StgRec *arg0);
void Stg_actor_approach_give_up(StgRec *);
void Stg_actor_approach_return_after_wait(StgRec *arg0);
void Stg_actor_update_fade(StgRec *);
void Stg_dispatch_state(StgRec *arg0);
void Stg_actor_close_wait_event(StgRec *arg0);
void Stg_actor_close_ramp_up(StgRec *arg0);
void Stg_actor_close_ramp_down(StgRec *arg0);
void Stg_actor_hop_start(StgRec *arg0);
void Stg_actor_reaction_turn_hold_tint(StgRec *);
void St1d_defer_record_3C0_free_B5B4(u8 *arg0);
void Stg_dispatch_state_b(StgRec *arg0);
void Subcity_start_actor_clip_5_unless_f0E_bit_2(StgRec *arg0);
void Subcity_wait_actor_fa7_then_mode_0(StgRec *arg0);
void St1d_step_countdown_point_fx(StgRec *o);
/* PS1-layout: the 8 bytes at +0x14 go to +0x2C and the 8 at +0x54 to +0x5C (unaligned), the words at +0x1C..+0x28 to +0x34..+0x40,
 * the halfword at +0x15E is 0x4210, the one at +0x3B2 a random value, the handler at St1d_gunner_handlers[byte +8] runs on the record, and
 * the word at +0x350 is cleared. */
void Stg_gunner_run(ObjHdr *h);
void St1d_defer_record_3C0_free_BE74(StgRec *h);
void Stg_gunner_defeat_bursts(StgRec *r);
void St1d_defer_record_3C0_free_D084(u8 *arg0);
void Stg_actor_variant_step_alt(u8 *);
void St1d_defer_record_3C0_free_DD38(u8 *arg0);
void Stg_actor_reaction_turn_quarter_alt(StgRec *arg0);
void Stg_actor_patrol_resume_walk_alt(StgRec *arg0);
void Stg_actor_patrol_wait_timer_b(StgRec *arg0);
void St1d_actor_turn_to_f380_then_patrol_walk(StgRec *arg0);
void St1d_actor_move_on_or_turn_at_wall(StgRec *arg0);
void St1d_actor_count_f385_then_patrol(StgRec *arg0);
void Stg_actor_update_fade_alt(StgRec *);
void Stg_dispatch_state_c(StgRec *arg0);
void Stg_actor_close_wait_event_b(StgRec *arg0);
void Stg_actor_close_ramp_up_b(StgRec *arg0);
void Stg_actor_close_ramp_down_b(StgRec *arg0);
void St1d_actor_hop_launch_on_fa6(StgRec *arg0);
void St1d_actor_hop_end_then_patrol(StgRec *arg0);
void Stg_actor_reaction_turn_hold_tint_alt(StgRec *arg0);
void Subcity_start_actor_anim_02(StgRec *actor);
void Stg_sprite_drop_run(ObjHdr *arg0);
void Stg_sprite_drop_set_end_fx_kind7(StgRec *arg0, StgFx *arg1);
void Stg_sprite_drop_set_end_fx_kind3(StgRec *arg0, StgFx *arg1);
void St1d_dispatch_enemy_shot(ObjHdr *arg0);
void Stg_enemy_shot_release(StgRec *arg0);
void St1d_dispatch_watch(ObjHdr *arg0);
void Subcity_wait_key_door_transfer(StgRec *door);
void Subcity_request_area_reentry(StgRec *arg0);
void St1d_defer_classE0_free_1D4C(StgRec *arg0);
void Stg_set_mode_1(StgRec *arg0);
void St1d_dispatch_sprite_fx(ObjHdr *arg0);
void Stg_sprite_fx_fade_shrink(StgRec *arg0);
void Stg_anim_run(ObjHdr *arg0);
void Stg_anim_update(StgRec *arg0);
void Stg_anim_palette_step(StgAnim *);
s32 Stg_anim_advance(StgAnim *a);
void St1d_dispatch_subtype(ObjHdr *arg0);
void Stg_dispatch_subtype(StgRec *arg0);
void St1d_defer_record_24_free_2B90(StgRec *arg0);
void Subcity_step_street_sequence_fade(StgFx *ctl);
void *Stg_turn_offset_by_heading(void *, s32, s16, s16, s16);
s32 rcos(s32);
s32 rsin(s32);
extern u8 St1d_child_spawn_rows[];
extern u8 St1d_parent_actor_ground_probe_vector[];
extern u8 St1d_backward_hop_steps[];
extern u8 Subcity_back_hop_vertical_steps[]; /* the asm reaches the second byte of the table through its own symbol */
extern u32 St1d_actor_hop_handlers[];
extern u32 D_8008CE74;
extern u8 St1d_turn_choice_weights[];
extern u32 St1d_approach_states[];


/* The hit-mask bytes at +0xC4 of the record as the foe handlers hold them through one pointer (PS1-layout, offsets from the record start in
 * the comments; m7-subrec3): f6 is StgRec fCA (flag bits), f7 is fCB (cleared when the 0x80 flag is set), f4 is fC8 (the descriptor flags
 * halfword). Readers: Stg_actor_variant_step and Stg_actor_variant_step_alt (f4, f6, f7), Stg_actor_close_end, Stg_actor_close_end_alt,
 * Stg_actor_update_fade and Stg_actor_update_fade_alt (f6, f7). Same layout as st09's St09GrpC4 and st13's St13GrpC4; StgHitC4 (stgrec.h) has
 * no fCB byte. */
typedef struct {
    u8 pad0[0x4];
    u16 near_attr;         /* 0xC8 (StgRec fC8) */
    u8 hit_flags;          /* 0xCA (StgRec fCA) */
    u8 f7;          /* 0xCB (StgRec fCB) */
} St1dGrpC4;
PS1_LAYOUT(St1dGrpC4, 8);


/* The record tail from +0x348 as the foe's fade handlers address it through one pointer (PS1-layout, offsets from 0x348 with the StgRec
 * offsets the same bytes have; m7-subrec3): f3A is StgRec f382 and f3E is f386, both set when the fade ends. Readers: Stg_actor_update_fade and
 * Stg_actor_update_fade_alt (f3A, f3E). StgTail348 stops at 0x3C, before f3E. */
typedef struct {
    u8 pad0[0x3A];
    s16 turn_step;        /* 0x3A (StgRec f382) */
    u8 pad3C[0x2];
    s8 cooldown;         /* 0x3E (StgRec f386) */
} St1dTail348;
PS1_LAYOUT(St1dTail348, 0x40);


/* The four bytes at +0x64..+0x67 of the record as the variant foe's per-frame run handlers read them through one signed pointer (PS1-layout,
 * offsets from 0x64; m7-subrec3): f0 and f2 are the first and third colour bytes (as StgBytes64), f3 a latch that remembers which of the two
 * sounds 0x190 / 0x191 played last. Readers: Stg_actor_variant_run and Stg_actor_variant_run_alt (f0, f2, f3). */
typedef struct {
    s8 red;          /* 0x00 (StgRec 0x64) */
    u8 pad1;        /* 0x01 (StgRec 0x65) */
    s8 blue;          /* 0x02 (StgRec 0x66) */
    s8 sound_latch;          /* 0x03 (StgRec 0x67) */
} St1dSnd64;
PS1_LAYOUT(St1dSnd64, 4);

#endif
