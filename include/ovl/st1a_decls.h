#ifndef OVL_ST1A_DECLS_H
#define OVL_ST1A_DECLS_H

#include "common.h"
#include "ps1ptr.h"
#include "psyq/libgte.h"
#include "psyq/libgpu.h"
#include "stgturn.h"
#include "stgmove.h"
#include "ovl/stgrec.h"
#include "ovl/stgacttail.h"
#include "stgspawn.h"
#include "actoranim.h"
#include "scene.h"
#include "psyq/libc.h"
#include "memmap.h"
#include "objhdr.h"
#include "stagedata.h"
#include "actorhelpers.h"
#include "playerpos.h"
#include "plwork.h"
#include "ovl/titlectl.h"
#include "gte.h"
#include "stgqueue.h"
#include "nearobj.h"
#include "mojislot.h"
#include "bearing.h"
#include "ovl/stgspawnpass.h"
#include "ovl/stganim.h"
#include "stgreq_ids.h"

/* The declarations shared by the code files of the st1a overlay (src/ovl/st1a/): its types, the data its code reads and every function it calls. */
/* The display buffer D_80098934 points at (PS1-layout, partial): its ordering table head at 0x74. */
typedef struct {
    u8 pad0[0x74];
    u32 ot;
} StgDB;
PS1_LAYOUT(StgDB, 0x78);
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
/* The record seen up to its halfword counter at 0x386 (PS1-layout: StgRec has only a pad byte there). A struct member access keeps the store order
 * of the original; a plain u16 cast at +0x386 hoists the store. */
typedef struct {
    u8 pad0[0x386];
    u16 flinch_damage;       /* 0x386 */
} StgRec386;
PS1_LAYOUT(StgRec386, 0x388);
/* The record's tail from the counters at 0x348 to the target position at 0x398/0x39C (PS1-layout: StgRec has only pad bytes there). */
typedef struct {
    StgSub counters;
    u8 pad8[0x48];
    s16 x;          /* 0x50 */
    s16 pad52;
    s16 z;          /* 0x54 */
} SeekTail;
PS1_LAYOUT(SeekTail, 0x56);
typedef void StgFnU8(u8 *);
/* The tail of the record at 0x348 as this spawner reads it: the halfword at +0x6A (PS1-layout, 0x6C bytes from the record offset 0x348). */
typedef struct {
    u8 pad0[0x6A];
    u16 spread_seed;
} StgBurstSub;
PS1_LAYOUT(StgBurstSub, 0x6C);
/* The effect record Pool_take_class60_actor returns, as this spawner fills it (PS1-layout: the kind bytes, the byte at +0xF, the position at +0x14 and the
 * 16.16 position at +0x1C). */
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
typedef void StgFnArgs(StgRec *, void *, void *);
typedef void StgFxFnArgs(StgFx *, void *, void *); /* an effect handler also handed the scene record and the part at +0x48 (St1a_quad_actor_subtypes) */
typedef struct {
    u8 pad0[2];
    s16 clip_entry; /* 0x02 */
    u32 str;        /* 0x04 */
    u8 cur;         /* 0x08 */
    s8 prev;        /* 0x09 */
    s8 idx;         /* 0x0A */
    u8 draw_mode;   /* 0x0B */
} StgTextCur;
PS1_LAYOUT(StgTextCur, 0xC);
STATIC_ASSERT(STG_OFF(StgTextCur, clip_entry) == 0x02, st1a_text_cursor_clip_entry_off);
STATIC_ASSERT(STG_OFF(StgTextCur, draw_mode) == 0x0B, st1a_text_cursor_draw_mode_off);
typedef void StgFnRecArg(StgRec *, void *);
typedef void StgFnSub(void *, void *);

/* State-choice fields at +0x440 of a st1a actor (PS1-layout). */
typedef struct {
    u16 flags;
    u16 random;
    u8 pad04[0x6C];
    s16 movement;
    u8 pad72[0xA];
    u8 previous;
    u8 repeats;
} St1aChoice;
PS1_LAYOUT(St1aChoice, 0x7E);

/* Draw state at +0x88 of the spinning/fading effect (PS1-layout).
 * The union names both the library MATRIX and its word initialization. */
typedef union {
    MATRIX matrix;
    u32 words[8];
} St1aTransform;
PS1_LAYOUT(St1aTransform, 0x20);
typedef struct {
    u32 tag;
    St1aTransform transform;
    u16 f24;
    s16 depth;
    u32 f28;
    u32 color;
} St1aSpinDraw;
PS1_LAYOUT(St1aSpinDraw, 0x30);
#ifndef VERSION_PC
STATIC_ASSERT(STG_OFF(St1aSpinDraw, transform) == 4, st1aspin_transform);
STATIC_ASSERT(STG_OFF(St1aSpinDraw, depth) == 0x26, st1aspin_depth);
STATIC_ASSERT(STG_OFF(St1aSpinDraw, color) == 0x2C, st1aspin_color);
#endif

/* The sub-record at 0x440 of the record, the part the per-frame update uses (PS1-layout: offsets from 0x440 in the comments). */
typedef struct {
    u16 flags;         /* 0x00, flag bits */
    u16 f02;         /* 0x02, a random halfword */
    u8 pad04[0x4];
    u16 f08;         /* 0x08 */
    s16 flinch_damage;          /* 0x0A */
    u32 fC;          /* 0x0C */
    s16 emit_x;         /* 0x10 */
    s16 emit_y;         /* 0x12 */
    s16 emit_z;         /* 0x14 */
    u8 pad16[0x22];
    SVECTOR emit_offset;     /* 0x38 */
    VECTOR emit_offset_rot;      /* 0x40 */
    u8 pad50[0x2];
    s8 f52;          /* 0x52 */
    s8 f53;          /* 0x53 */
    u8 pad54[0x1C];
    u16 f70;         /* 0x70 */
    u8 pad72[0x6];
    u16 cue_hold;         /* 0x78 */
    s16 cue_priority;         /* 0x7A */
} StgFoeSub;
PS1_LAYOUT(StgFoeSub, 0x7C);
/* The sub-record at 0x440 of the record, the part the hit handler uses (PS1-layout: offsets from 0x440 in the comments). */
typedef struct {
    u16 flags;         /* 0x00, flag bits */
    u8 pad02[0x8];
    u16 flinch_damage;          /* 0x0A */
    u8 pad0C[0xC];
    u32 hit_word;         /* 0x18 */
    u8 pad1C[0x58];
    u32 threshold_cursor;         /* 0x74, address of the next s32 threshold */
    s16 cue_hold;         /* 0x78 */
    s16 cue_priority;         /* 0x7A */
} StgHitSub;
PS1_LAYOUT(StgHitSub, 0x7C);
/* The sub-record at 0x440 of the record (PS1-layout: offsets from 0x440 in the comments). */
/* The effect object Pool_take_class60_actor hands out (PS1-layout: offsets in the comments). */
typedef struct {
    u8 flag;          /* 0x00 */
    u8 pad01;
    u8 kind;          /* 0x02 */
    u8 f03;          /* 0x03 */
    u8 pad04[0x08];
    u8 release;           /* 0x0C */
    u8 pad0D[0x7];
    StgPos pos;      /* 0x14 */
    u8 pad1C[0x28];
    SVECTOR dir;     /* 0x44 */
    u8 pad4C[0x6C];
    u32 target;         /* 0xB8 */
    u8 padBC[0x18];
    u32 carrier;         /* 0xD4 */
} StgEffObj;
PS1_LAYOUT(StgEffObj, 0xD8);
typedef struct {
    StgPos pos;      /* 0x00 */
    u8 pad8[0x90];
    s16 anim_request;         /* 0x98 */
    u8 anim_id;          /* 0x9A */
    u8 anim_entry;          /* 0x9B */
    s16 color_index;         /* 0x9C */
    u8 pad9E[0x3A];
    u32 carried_shot;         /* 0xD8, address of the effect object */
} StgSub440;
PS1_LAYOUT(StgSub440, 0xDC);
typedef struct {
    u8 b[8];
} Bytes8; /* unaligned-capable 8-byte copy unit */
/* The sub-record at 0xBC of the record: flags, a counter, and the address of the parent record (PS1-layout, 0x38 bytes). */
typedef struct {
    u16 flags;         /* 0x00, flags */
    u8 pad2[0x2];
    u16 countdown;         /* 0x04, counter */
    u8 pad6[0x2E];
    u32 parent;        /* 0x34, address of the parent StgRec (PS1_P) */
} StgSubBC;
PS1_LAYOUT(StgSubBC, 0x38);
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
    u8 b0, b1;
    s8 b2;
    u8 b3, b4, b5;
    s16 h6;
} Ent8; /* PS1-layout: an 8-byte entry of the table at record offset 0x28 */
extern u32 D_8008CE74;
extern u8 D_80098788;
extern s8 D_800987B0[];
extern u32 D_80098844;
extern u32 Stage_class_40_kind_table;
extern u32 D_80098934[];
extern u8 D_800989F8[];
extern u32 D_800989FC;
extern u32 D_80098A58;
extern s16 Fade_timer;
extern s8 D_800A395C;
extern u8 D_800A395F;
extern s32 D_800A396C;
extern u8 D_800AD168[];
extern s8 Player_work_kind;
extern u8 D_800B51B9;
extern u8 D_800B51BA;
extern s16 Player_work_pos[4]; /* Player_work + 0x14: the position halfwords and the pad halfword; the callers copy all eight bytes (PS1-layout) */
extern s16 D_800B5206[];
extern s8 D_800B5224;
extern s8 Player_work_carry;
extern s8 D_800B5320;
extern u32 D_800B5334;
extern u8 D_800B5558[];
extern s32 Player_work_saved_fix;
extern s32 D_800B55DC;
extern s32 D_800B55E0;
extern u16 Player_work_saved_pos;
extern u16 D_800B55EC;
extern u16 Player_work_saved_rot;
extern u16 D_800B55F2;
extern u16 D_800B55F4;
extern u8 D_800B55F8;
extern u8 D_800BBA90[]; /* eleven 0x38-byte title records; this overlay writes the first byte */
extern s32 D_800BBA94;
extern s32 D_800BBA98;
extern s16 D_800BBA9C;
extern s16 D_800BBA9E;
extern s8 D_800BBAC8;
extern s32 D_800BBACC;
extern s32 D_800BBAD0;
extern s16 D_800BBAD4;
extern s16 D_800BBAD6;
extern s8 D_800BBB00;
extern s32 D_800BBB04;
extern s32 D_800BBB08;
extern s16 D_800BBB0C;
extern s16 D_800BBB0E;
extern s8 D_800BBB38;
extern u32 D_800BC7F0;
extern u16 D_800C0F96[];
extern s8 Game_work;
extern s8 D_800C1B61[];
extern s8 Game_stage[];
extern s8 D_800C1B62[];
extern s8 Game_stage_mode[]; /* Game_work's mode byte (+0x5B), declared as in main (game.c) */
extern s32 D_800C1C84[];
extern u16 D_800C1C8A[];
extern u16 D_800C1C8C[];
extern s16 D_800C3560;
extern s16 D_800C3562;
extern s16 D_800C3564;
extern s16 D_800C356A;
extern s8 D_800C356C;
extern s8 D_800C356D;
extern u8 D_800C3570;
extern u8 D_800C3571;
extern u8 D_800C4C48[];
extern u8 D_800C4C4E;
extern u8 D_800C4C51;
extern s32 D_800C4C58;
extern StgPos St1a_area_01_swap_tile_point;
extern VECTOR D_8010069C;
extern u32 St1a_pool_20_handler_rows[], St1a_pool_40_handler_rows[], St1a_pool_60_handlers[], St1a_effect_kind_handlers[], St1a_pool_C0_handlers[], St1a_pool_E0_handlers[];
extern u32 St1a_area_handler_rows[];
extern s32 St1a_area_02_spawn_list;
extern u32 St1a_area_1_intro_phases[];
extern u8 St1a_area_1_intro_spawn_records[];
extern u32 St1a_sequence_pair_first_scripts_9700[];
extern u32 St1a_sequence_pair_second_scripts_9700[];
extern u8 St1a_screen_flash_shade_rows[];
extern u8 St1a_arena_intro_spawn_record[0x14]; /* a 0x14-byte spawn record */
extern u8 St1a_arena_cue_06_spawn_record[];
extern u8 St1a_arena_cue_08_spawn_record[0x14]; /* a 0x14-byte spawn record */
extern u8 St1a_arena_cue_09_spawn_record[0x14]; /* a 0x14-byte spawn record */
extern u8 St1a_arena_cue_0A_spawn_record[0x14]; /* a 0x14-byte spawn record */
extern u8 St1a_arena_cue_0C_spawn_records[];
extern u8 St1a_arena_intro_camera_commands[];
extern u8 St1a_arena_intro_scene_cues[];
extern u32 St1a_arena_intro_phases[];
extern u32 St1a_sequence_pair_first_scripts_9714[];
extern u32 St1a_sequence_pair_second_scripts_9714[];
extern u8 St1a_title_cue_03_spawn_record[0x14]; /* a 0x14-byte spawn record */
extern u8 St1a_title_cue_05_spawn_record[];
extern u32 St1a_title_sequence_phases[];
extern u32 St1a_finale_scene_phases[];
extern u8 St1a_finale_spawn_records[];
extern u8 St1a_finale_second_spawn_records[0x14]; /* a 0x14-byte spawn record */
extern u8 St1a_finale_cue_06_spawn_record[0x14]; /* a 0x14-byte spawn record */
extern u8 St1a_finale_cue_0E_spawn_record[];
extern u8 St1a_finale_cue_14_spawn_record[0x14]; /* a 0x14-byte spawn record */
extern u8 St1a_finale_cue_1B_spawn_records[];
extern u8 St1a_finale_camera_commands[];
extern u8 St1a_finale_scene_cues[];
extern u32 St1a_sequence_pair_first_scripts[];
extern u32 St1a_sequence_pair_second_scripts[];
extern u32 St1a_actor_mode_handlers[];
extern u8 St1a_hopping_actor_ground_probe_vector[];
extern u8 St1a_forward_hop_steps[];
extern u8 St1a_slow_forward_hop_steps[];
extern StgPos St1a_take_hit_bearing_origin;
extern u8 St1a_near_walk_speeds[];
extern u8 D_80131B84[];
extern u32 St1a_near_actor_handlers[];
extern u32 St1a_idle_state_handlers[];
extern u32 St1a_near_mode1_state_handlers[];
extern u8 St1a_near_mode1_action_choices[];
extern u8 St1a_near_mode1_turn_delays[];
extern u32 St1a_near_mode2_state_handlers[];
extern u8 St1a_near_mode2_action_choices[];
extern u32 St1a_wander_state_handlers[];
extern u32 St1a_near_mode4_step_handlers[];
extern u32 St1a_near_mode5_step_handlers[];
extern u32 St1a_near_mode6_step_handlers[];
extern u32 St1a_near_mode7_step_handlers[];
extern u32 St1a_near_mode8_step_handlers[];
extern u32 St1a_actor_slot_handlers[];
extern u32 St1a_interactive_object_handlers[];
extern u8 St1a_interactive_object_reach_box[];
extern u8 St1a_interactive_object_ground_probe_vector[];
extern u32 St1a_chase_actor_states[];
extern u32 St1a_chase_actor_modes[];
extern u32 St1a_dash_states[];
extern u32 St1a_ground_object_modes[];
extern u8 St1a_ground_object_ground_probe_vector[];
extern u32 St1a_ground_object_mode2_phases[];
extern u32 St1a_ground_object_mode3_phases[];
extern u32 St1a_ground_object_mode5_phases[];
extern u32 St1a_ground_object_mode6_phases[];
extern u8 St1a_table_object_kinds[]; /* 3-byte entries; St1a_table_object_variants and St1a_table_object_draw_parameters are the same table, each cc1 symbol named for its byte */
extern u8 St1a_table_object_variants[];
extern u8 St1a_table_object_draw_parameters[];
extern u32 St1a_gunner_handlers[];
extern u32 St1a_gunner_mode_handlers[];
extern u8 St1a_gunner_burst_point_indices[16]; /* 8 pairs (u8, u8): St1a_gunner_burst_effect_parameters is the second byte of each pair */
extern u8 St1a_gunner_burst_effect_parameters[15];
extern u16 St1a_burst_heading_offsets[];
extern u32 St1a_two_cursor_scene_actor_states[];
extern u32 St1a_first_script_cursor_scripts[];
extern u32 St1a_second_script_cursor_scripts[];
extern u16 St1a_kind_5_effect_offset_x[];
extern u16 St1a_kind_5_effect_offset_y[]; /* PS1-layout: the y and z columns of the 8-byte rows of St1a_kind_5_effect_offset_x, symbols of their own */
extern u16 St1a_kind_5_effect_offset_z[];
extern u32 St1a_script_track_0_scripts_a[];
extern u32 St1a_script_track_1_scripts_a[];
extern u32 St1a_actor_track_cue_handlers[];
extern u32 St1a_actor_track_states[];
extern u32 St1a_scripted_text_actor_states[];
extern u32 St1a_actor_cue_phases[];
extern u32 St1a_start_cursor_scripts[];
extern u32 St1a_script_actor_variant_cue_tables[];
extern u32 St1a_first_script_cursor_scripts_b[];
extern u32 St1a_second_script_cursor_scripts_b[];
extern u32 St1a_first_script_cursor_scripts_c[];
extern u32 St1a_second_script_cursor_scripts_c[];
extern u32 St1a_first_script_cursor_scripts_d[];
extern u32 St1a_second_script_cursor_scripts_d[];
extern u32 St1a_kind_0B_actor_states[];
extern u32 St1a_first_script_cursor_scripts_e[];
extern u32 St1a_second_script_cursor_scripts_e[];
extern u32 St1a_actor_chaser_states[];
extern u8 St1a_actor_chaser_ground_probe_vector[];
extern u32 St1a_actor_chaser_phases[7];
extern u32 St1a_fall_and_recover_states[];
extern u32 St1a_script_track_0_scripts_b[];
extern u32 St1a_kind_13_variant_0_states[];
extern u32 St1a_kind_13_variant_1_states[];
extern u32 St1a_kind_13_variants[];
extern u32 St1a_scene_synced_actor_states[];
extern u32 St1a_first_script_cursor_scripts_f[];
extern u32 St1a_second_script_cursor_scripts_f[];
extern u32 St1a_foe_combat_phases[];
extern s32 D_80132DE4[];
extern u32 D_80132DF0[];
extern u32 St1a_kind_16_actor_states[];
extern s8 D_80132F3C[28];
/* Two tables of 6 byte pairs (PS1-layout: St1a_sprite_drop_v and St1a_sprite_drop_alt_v are the second column of St1a_sprite_drop_u and St1a_sprite_drop_alt_u, named apart because
 * the original code addresses them as separate symbols; the index idx * 2 <= 10 stays inside the real 12-byte table). */
extern u8 St1a_sprite_drop_u[12];
extern u8 St1a_sprite_drop_v[11];
extern u8 St1a_sprite_drop_alt_u[12];
extern u8 St1a_sprite_drop_alt_v[11];
extern u32 St1a_sprite_drop_states[];
extern u32 St1a_spark_emitter_handlers[];
extern u32 St1a_enemy_shot_handlers[];
extern u8 D_801330AC[];
extern u32 St1a_hoverer_mode_handlers[];
extern u32 St1a_hoverer_handlers[];
extern s32 D_801330D0[3];
extern u32 St1a_owner_aimed_mover_states[];
extern u32 St1a_velocity_trail_states[];
extern u32 St1a_carried_shot_effect_states[];
extern u32 St1a_watch_handlers[];
extern u32 St1a_kind_26_quad_actor_states[];
extern u32 St1a_quad_actor_subtypes[];
extern u16 St1a_quad_actor_variant_z_angles[];
extern u32 St1a_kind_31_vertical_effect_states[];
extern u32 St1a_kind_31_vertical_effect_subtypes[];
extern u32 St1a_kind_36_tile_pair_states[];
extern u32 St1a_kind_36_tile_pair_init_subtypes[];
extern u32 St1a_kind_36_tile_pair_step_subtypes[];
extern u8 St1a_key_shutter_0_tile_point[];
extern u8 St1a_key_shutter_1_tile_point[];
extern u8 St1a_key_shutter_2_tile_point[];
extern u8 St1a_south_shutter_tile_point[];
extern u32 St1a_kind_37_contact_states[];
extern u32 St1a_kind_37_init_subtypes[];
extern u32 St1a_kind_37_step_subtypes[];
extern u8 St1a_intro_swap_tile_points[];
extern u32 St1a_kind_3B_vertical_actor_states[];
extern u32 St1a_kind_3B_vertical_phases[];
extern u32 St1a_sprite_fx_handlers[];
extern u32 St1a_wandering_spark_subtypes[];
extern u32 St1a_wandering_spark_handlers[];
extern u8 D_80138D08[];
extern u8 D_80138D0A[];
extern u8 D_80138D0C[];
extern u32 St1a_spark_states[];
extern u16 St1a_offset_sprite_x_offsets[];
extern u16 St1a_offset_sprite_y_offsets[];
extern u16 St1a_offset_sprite_z_offsets[];
extern u16 St1a_owner_sprite_x_offsets[];
extern u16 St1a_owner_sprite_y_offsets[];
extern u16 St1a_owner_sprite_z_offsets[];
extern u16 St1a_owner_sprite_initial_f24[];
extern u8 St1a_owner_sprite_scene_cues[];
extern u8 St1a_offset_sprite_frame_first[];
extern u8 St1a_offset_sprite_frame_second[];
extern u32 St1a_sprite_effect_subtypes[];
extern u32 St1a_offset_sprite_states[];
extern u32 St1a_timed_panel_effect_states[];
extern u32 St1a_owner_sprite_states[];
extern u32 St1a_camera_offset_sprite_states[];
extern u32 St1a_owner_orbit_sprite_states[];
extern u32 St1a_indexed_near_effect_states[];
/* PS1-layout: one table of 6-byte entries (halfword, halfword, ...) whose columns have their own symbols St1a_texture_zero_frame_first / St1a_texture_zero_frame_second and St1a_texture_growing_frame_first / St1a_texture_growing_frame_second */
extern u16 St1a_texture_zero_frame_first[];
extern u16 St1a_texture_zero_frame_second[];
extern u8 St1a_texture_zero_frame_ticks[];
extern u16 St1a_texture_growing_frame_first[];
extern u16 St1a_texture_growing_frame_second[];
extern u8 St1a_texture_growing_frame_ticks[];
extern u32 St1a_effect_texture_frame_states[];
extern u32 St1a_anim_scripts[];
extern u16 D_80139618[];
extern u16 D_8013961A[];
extern u16 D_8013961C[];
extern u32 St1a_anim_handlers[];
extern u32 St1a_trigger_states[];
extern u32 St1a_trigger_subtypes[];
extern s16 St1a_area_1_intro_tile;
extern s32 St1a_arena_intro_flags;
extern u8 St1a_sequence_pair_cursor_9700;
extern u8 St1a_sequence_pair_first_previous_value_9700;
extern u8 St1a_sequence_pair_first_position_9700;
extern u8 St1a_sequence_pair_second_value_9700;
extern u8 St1a_sequence_pair_second_previous_value_9700;
extern u8 St1a_sequence_pair_second_position_9700;
extern u32 St1a_sequence_pair_first_script_9700;
extern u32 St1a_sequence_pair_second_script_9700;
extern u32 St1a_title_flags;
extern u8 St1a_sequence_pair_cursor_9714;
extern u8 St1a_sequence_pair_first_previous_value_9714;
extern u8 St1a_sequence_pair_first_position_9714;
extern u8 St1a_sequence_pair_second_value_9714;
extern u8 St1a_sequence_pair_second_previous_value_9714;
extern u8 St1a_sequence_pair_second_position_9714;
extern u32 St1a_sequence_pair_first_script_9714;
extern u32 St1a_sequence_pair_second_script_9714;
/* PS1-layout: two sequence cursors in one block: the data address (data0 / data1), then bytes 8..D of state (f08, f09, signed index f0A; f0B, f0C, signed index f0D) */
typedef struct {
    u32 first_script;  /* 0x00 St1a_sequence_pair_cursors */
    u32 second_script;  /* 0x04 D_80139728 */
    u8 first_value;     /* D_8013972C */
    u8 first_previous;
    s8 first_index;
    u8 second_value;
    u8 second_previous;
    s8 second_index;
} SeqPair;
extern SeqPair St1a_sequence_pair_cursors;
extern s8 St1a_screen_fade_frames;
extern u8 St1a_idle_wait_delays[][16];
extern u8 St1a_near_mode1_delays[][16];
extern u8 St1a_near_mode2_delays[][16];
void Cd_enqueue_2(s32, s32, s32);
void Cd_enqueue_4_id(u32);
void Cd_enqueue_6(s32);
s32 Cd_is_busy(void);
void Fade_start_task(u32);
void Sound_queue_command(u16, s32, s32);
s32 Sound_queue_command_at(s32, StgPos *);
void Sound_request_mix_fade(u8);
s32 Cd_is_reading(void);
void Game_advance_pending_chapter(void);
s32 Sce_flag_test(u32 n);
void Sce_flag_clear(u32 id);
s32 Scene_check_skip_request(void);
void Scene_spawn_list(void *);
void Camera_init_scene_motion(s32, s32, s32);
s32 Math_heading_xz(s32, s32, s32, s32);
void Camera_step_scene_script(void);
void Scene_step_script_record(void);
void Scene_advance_script_record(void);
void Scene_reset_script_counters(void);
void Stage_queue_sound_entry(s16, s32, s32);
void Shadow_queue_actor(u8 *actor, s32 flags8, s32 div64, s32 top2);
void Shadow_queue_at_ground(void *, s32, s32, s32);
void Model_rows_copy_with_delta(u32, u32, s32);
s32 Math_pack_divmod_scaled(u32, s32, s32, u32);
void Pool_apply_flags(s32, s32);
void Table_lookup_entry_stage(u8 *, u8 *);
void Actor_move_by_heading(u8 *, s32, s32, s32);
s32 Math_horizontal_distance(s16 *, s16 *);
void Math_aim_at_target_with_lead(u8 *, PL_WORK *, s32, s32, s32);
void Effect_set_velocity_toward_point(u8 *, StgPos *, s32);
s32 Bearing_between_svec(SVECTOR *, SVECTOR *);
u8 *Pool_take_class20_actor(void);
u8 *Pool_take_class40_actor(void);
u8 *Pool_take_class60_actor(void);
u8 *Pool_take_small_effect(void);
u8 *Pool_take_classE0_object(void);
u8 *Pool_take_classE0_object_at(s32 slot_index);
void Pool_defer_class20_free(u8 *rec);
void Pool_defer_class40_free(u8 *rec);
void Pool_defer_class60_free(u8 *rec);
void Pool_release_small_effect(u8 *rec);
void Pool_defer_classC0_free(u8 *rec);
void Pool_defer_classE0_free(u8 *rec);
s32 Bearing_step_toward_angle(s32, s32, s32);
s32 Bearing_turn_quadrant(StgPos *pos, u8 *sub, s16 angle, s32 flag);
void Actor_anim_select_yaw_pose(u8 *, s32, s32);
void Actor_anim_tick_b(void *);
void Actor_pose_build_yaw(u8 *);
void Actor_anim_unpack_pose(u8 *);
s32 Nearobj_append_single(u8 *, s32, s32, s32, s32, u8 *, s32, s32, s32);
void Chase_init(u8 *, u8, u32);
s32 Chase_step_toward_player(void *, u8 *);
void Fog_first_setup(void);
void Stage_idx_damage_hit_mask(s32 a, s32 b);
void Camera_reset_to_player(void);
#include "distbyte.h"
s32 Camera_move_end_scene_restore(void);
void Camera_move_start_scene_hold(s32 *, s32, s32, s32);
u32 Camera_is_blending(void);
s32 Stage_idx_swap_node(s32 slot, s32 key);
s32 Player_disable_hits_if_alive(void);
s32 Actor_end_check(u8 *);
void Actor_work_clear(u8 *);
void Stage_pickup_drop_first(void *, void *);
void Stage_pickup_drop_row(void *, void *, s32);
s32 Map_cell_tile(s16 *point);
s32 Record_height_probe(u8 *);
s32 Map_probe_floor(u8 *pos, s32 *vec, s32 dy, u32 cls);
s32 Contact_probe_actor(u8 *);
s32 Contact_move_actor(u8 *);
void Hit_queue_test(u8 *, s32, s32, u32);
s32 Moji_start_stage_message(s32, s32);
void Moji_work_stop_all(void);
void Hud_life_gauge_blink_hold(void);
void Hud_life_gauge_blink_clear(void);
void Hud_row_take(u8 *, s32, s32, s32, s32);
void Hud_rows_clear(void);
void Player_post_request(s32, s32, s32, s32);
void Stg_install_object_tables(void);
void Stg_clear_entry_word(void);
void Stg_area_row_handler_run(void);
void MainGate_step_area_02_intro(StgRec *area);
void Stg_area_start_transition_0_on_flag_7B0_1(StgRec *rec);
void Stg_actor_spawn_shot(StgRec *rec);
void MainGate_step_area_04_idle(StgRec *unused);
void Stg_area_start_transition_0_on_flag_7B0_2(StgRec *rec);
void MainGate_step_area_06_idle(StgRec *unused);
void MainGate_step_area_07_idle(StgRec *unused);
void MainGate_step_area_08_idle(StgRec *unused);
void MainGate_step_area_09_idle(StgRec *unused);
void MainGate_step_area_0A_idle(StgRec *unused);
void MainGate_step_area_0B_idle(StgRec *unused);
void MainGate_step_area_0C_idle(StgRec *unused);
void MainGate_step_area_0D_idle(StgRec *unused);
void MainGate_step_area_0E_idle(StgRec *unused);
void MainGate_step_area_10_idle(StgRec *unused);
void Stg_dispatch_f04(StgRec *rec);
void MainGate_cue_00_start_cd_sequence(StgRec *scene);
void MainGate_step_opening_cue_01_idle(StgRec *unused);
void MainGate_cue_02_set_tile_and_spawn_actors(StgRec *scene);
void MainGate_step_opening_cue_04_idle(StgRec *unused);
void MainGate_step_opening_cue_05_idle(StgRec *unused);
void MainGate_opening_cue_07_clear_linked_actor_flags(StgRec *scene);
void MainGate_step_opening_cue_08_idle(StgRec *unused);
void MainGate_step_opening_cue_09_idle(StgRec *unused);
void MainGate_step_opening_cue_0A_idle(StgRec *unused);
void MainGate_step_opening_cue_0B_idle(StgRec *unused);
void MainGate_step_opening_cue_0C_idle(StgRec *unused);
void MainGate_step_opening_cue_0E_idle(StgRec *unused);
void MainGate_step_opening_cue_0F_idle(StgRec *unused);
void MainGate_step_opening_cue_10_idle(StgRec *unused);
void MainGate_step_opening_cue_11_idle(StgRec *unused);
void MainGate_step_opening_cue_12_idle(StgRec *unused);
void MainGate_step_opening_cue_13_idle(StgRec *unused);
void MainGate_step_opening_cue_14_idle(StgRec *unused);
void MainGate_cue_15_place_linked_actor(StgRec *rec);
void MainGate_step_opening_cue_16_idle(StgRec *unused);
void MainGate_step_opening_cue_17_idle(StgRec *unused);
void MainGate_step_opening_cue_18_idle(StgRec *unused);
void MainGate_cue_19_place_actor_and_spawn_group(StgRec *scene);
void MainGate_step_opening_cue_1A_idle(StgRec *unused);
void MainGate_cue_1C_draw_delayed_flash(StgRec *rec);
void MainGate_cue_1D_spawn_flash_actor(StgRec *scene);
void MainGate_cue_1E_draw_flash_mode_1(StgRec *scene);
void MainGate_cue_1F_draw_flash_mode_2(StgRec *scene);
void MainGate_opening_cue_21_step_linked_actor_z(StgRec *scene);
void MainGate_step_opening_cue_01_group_01_idle(StgRec *unused);
void MainGate_cue_group1_02_place_linked_actors(StgRec *scene);
void MainGate_cue_group1_04_draw_screen_flash(StgRec *scene);
void MainGate_cue_group1_05_place_linked_actors(StgRec *scene);
void MainGate_step_opening_cue_07_group_01_idle(StgRec *unused);
void MainGate_step_opening_cue_08_group_01_idle(StgRec *unused);
void MainGate_cue_group1_09_place_linked_actor(StgRec *rec);
void MainGate_cue_group1_0A_place_linked_actors(StgRec *scene);
void MainGate_step_opening_cue_0B_group_01_idle(StgRec *unused);
void MainGate_cue_group1_0C_start_fade(StgRec *rec);
void St1a_draw_screen_flash(s32 unused, s32 row_index);
void Stg_sequence_pair_select_first_9700(s32 sequence_index);
void Stg_sequence_pair_select_second_9700(s32 sequence_index);
void Stg_sequence_pair_step_player(void);
void MainGate_set_stage1A_entry_request(s32 event_index);
void MainGate_spawn_arena_effect(StgRec *rec, s32 effect_variant);
void MainGate_arena_cue_01_advance_linked_actor(StgRec *scene);
void MainGate_arena_cue_02_advance_linked_actor(StgRec *scene);
void MainGate_arena_cue_04_step_actor_and_tracks(StgRec *scene);
void MainGate_arena_cue_05_reset_linked_actor_cue(StgRec *scene);
void MainGate_arena_cue_08_place_rotating_record(StgRec *scene);
void MainGate_arena_cue_09_step_linked_effect(StgRec *rec);
void MainGate_arena_cue_0A_step_linked_effect(StgRec *rec);
void MainGate_arena_cue_0B_request_entry(StgRec *rec);
void MainGate_arena_cue_0C_spawn_seven_actors(StgRec *scene);
void MainGate_arena_cue_0D_release_actor_and_fade(StgRec *rec);
void MainGate_arena_cue_10_advance_linked_actor(StgRec *scene);
void Stg_dispatch_f04_b(StgRec *obj);
void Stg_sequence_pair_select_first_9714(s32 sequence_index);
void Stg_sequence_pair_select_second_9714(s32 sequence_index);
void Stg_sequence_pair_step_player_b(void);
void MainGate_set_stage1A_entry_request_at(s8 event_index, s16 field_3560, s16 field_3562, s16 field_3564, u16 field_356a);
/* A tile (TILE, 0x10 bytes) and the draw-mode word (DR_MODE, 0xC bytes) after it, both linked into the display buffer's
 * ordering-table head (0x74) with addPrim. */
void MainGate_draw_grey_screen_tile(s8 shade);
void MainGate_title_cue_02_start_player_tracks(StgRec *scene);
void MainGate_title_cue_03_step_effect_pair(StgRec *scene);
void MainGate_step_title_cue_04_idle(StgRec *unused);
void MainGate_title_cue_05_start_actor_motion(StgRec *scene);
void MainGate_title_cue_08_place_actor(StgRec *scene);
void MainGate_title_cue_0A_set_actor_motion(StgRec *scene);
void MainGate_title_cue_0C_place_actor_and_shift_tiles(StgRec *scene);
void Stg_dispatch_f04_c(StgRec *obj);
void Stg_dispatch_f04_d(StgRec *obj);
void MainGate_step_finale_cue_01_idle(StgRec *unused);
void MainGate_step_finale_cue_02_idle(StgRec *unused);
void MainGate_cue_03_spawn_actor_and_fade(StgRec *scene);
void MainGate_cue_04_spawn_fade_actors(StgRec *scene);
void MainGate_cue_05_draw_screen_fade(StgRec *unused);
void MainGate_cue_06_spawn_actor_and_request_scene(StgRec *scene);
void MainGate_cue_07_set_actor_flags_and_request_scene(StgRec *scene);
void MainGate_step_finale_cue_09_idle(StgRec *unused);
void MainGate_cue_0B_set_player_flag(StgRec *rec);
void MainGate_cue_0D_select_timed_sequences(StgRec *scene);
void MainGate_cue_0E_spawn_record(StgRec *rec);
void MainGate_cue_0F_set_actor_flags_and_fade(StgRec *scene);
void MainGate_cue_10_set_actor_flags_and_fade(StgRec *scene);
void MainGate_cue_11_run_screen_fade(StgRec *scene);
void MainGate_step_finale_cue_13_idle(StgRec *unused);
void MainGate_cue_16_select_player_sequences(StgRec *scene);
void MainGate_cue_18_select_player_sequences(StgRec *scene);
void MainGate_cue_19_select_player_sequences(StgRec *scene);
void MainGate_step_finale_cue_1A_idle(StgRec *unused);
void MainGate_cue_1B_spawn_two_actors(StgRec *scene);
void MainGate_cue_20_place_linked_actor(StgRec *scene);
void MainGate_set_stage17_entry_request(s8 event_index);
void Stg_sequence_pair_select_first(s32 sequence_index);
void Stg_sequence_pair_select_second(s32 sequence_index);
void Stg_sequence_pair_step(void);
s32 MainGate_draw_screen_fade(s32 mode);
void St1a_defer_record_3C0_free_7930(StgRec *header);
s32 Stg_turn_pick_weighted(StgRec *);
s32 Stg_actor_take_hit(StgRec *);
void Stg_near_actor_run(ObjHdr *hdr);
void Stg_near_actor_step(StgRec *);
void Stg_near_actor_release(StgRec *rec);
void Stg_idle_run(StgRec *obj);
void Stg_idle_wait_start(StgRec *record);
void Stg_idle_wait(StgRec *record);
void Stg_idle_action_end(StgRec *record);
void Stg_idle_anim_wait(StgRec *record);
void Stg_near_mode1_run(StgRec *obj);
void Stg_near_mode1_begin(StgRec *record);
void Stg_near_mode1_pick(StgRec *rec);
void Stg_near_mode1_walk(StgRec *rec);
void Stg_near_mode1_wait(StgRec *hdr);
void Stg_near_mode1_turn_around(StgRec *record);
void Stg_near_mode1_leg_end_turn(StgRec *record);
void Stg_near_mode1_action_start(StgRec *record);
void Stg_near_mode1_action_wait(StgRec *rec);
void Stg_near_mode1_turn_home(StgRec *rec);
void Stg_near_mode1_blocked_wait(StgRec *record);
void Stg_near_mode1_anim_wait(StgRec *record);
void Stg_near_mode2_run(StgRec *obj);
void Stg_near_mode2_begin(StgRec *rec);
void Stg_near_mode2_pick(StgRec *rec);
void Stg_near_mode2_wait(StgRec *hdr);
void Stg_near_mode2_turn_around(StgRec *record);
void Stg_near_mode2_blocked_wait(StgRec *record);
void Stg_wander_run(StgRec *obj);
void Stg_wander_init(StgRec *record);
void Stg_wander_wait(StgRec *hdr);
void Stg_wander_circle(StgRec *rec);
void Stg_wander_turn(StgRec *record);
void Stg_wander_turn_away(StgRec *record);
void Stg_near_mode4_run(StgRec *obj);
void Stg_near_mode4_face_begin(StgRec *obj);
void Stg_near_mode4_face_track(StgRec *obj);
void Stg_near_mode4_face_anim_wait(StgRec *rec);
u8 Stg_near_face_skip_turn_back(StgRec *rec);
void Stg_near_mode4_face_end(StgRec *obj);
void Stg_near_mode5_run(StgRec *obj);
void Stg_near_mode5_face_begin(StgRec *obj);
void Stg_near_mode5_face_track(StgRec *obj);
void Stg_near_mode5_face_end(StgRec *obj);
void Stg_near_mode6_run(StgRec *obj);
void Stg_near_mode6_begin(StgRec *rec);
void Stg_near_mode6_behind_wait(StgRec *record);
void Stg_near_mode6_behind_end(StgRec *record);
void Stg_near_mode7_run(StgRec *obj);
void Stg_near_mode7_request_post(StgRec *rec);
void Stg_near_mode7_face_track(StgRec *record);
void Stg_near_mode7_play_wait(StgRec *record);
void Stg_near_mode7_face_end(StgRec *record);
void Stg_near_mode8_run(StgRec *obj);
void Stg_near_mode8_face_begin(StgRec *rec);
void Stg_near_mode8_face_track(StgRec *record);
void Stg_near_mode8_face_end(StgRec *record);
void Stg_near_selected_mode_set(StgRec *rec);
s32 Stg_near_action_anim(s32);
s32 Stg_near_stand_anim(s32);
s32 Stg_near_walk_anim(u8);
s16 Stg_near_move_speed(StgRec *, s32);
u8 Stg_player_in_front_box(StgRec *, s32, s32);
/* Two signed halfwords in the scene 14 actor's work area at +0x348. */
typedef struct {
    s16 clip_flags;
    s16 active;
} MainGateScene14Work;
STATIC_ASSERT(sizeof(MainGateScene14Work) == 4, maingate_scene14work_size);
STATIC_ASSERT(STG_OFF(MainGateScene14Work, active) == 2, maingate_scene14work_active);

void MainGate_init_scene_14_actor(StgRec *, MainGateScene14Work *);
void MainGate_step_scene_14_actor_clips(StgRec *, MainGateScene14Work *);
void MainGate_init_kind_table_actor(StgRec *, s16 *);
void MainGate_step_actor_idle_toggle(StgRec *actor);
void St1a_defer_record_3C0_free_D448(StgRec *);
s32 Stg_interactive_object_facing_test(StgRec *);
s32 Stg_interactive_object_available(StgRec *);
void Stg_interactive_object_take_damage(StgRec *);
void *Stg_turn_offset_by_heading(void *, s32, s16, s16, s32);
s32 Stg_interactive_object_spawn_ahead(StgRec *rec);
void Stg_actor_run(ObjHdr *hdr);
void Stg_take_hit_stun_threshold(StgRec *);
void Stg_actor_hit_hop_start(void *);
void Stg_actor_queue_near_record(StgRec *);
void Stg_ground_check_flags(StgRec *);
void Stg_dispatch_state(StgRec *obj);
void Stg_dispatch_zero_or_other_state(StgRec *obj);
void Stg_actor_hit_hop_launch(StgRec *);
void Stg_actor_hit_hop_land(StgRec *obj);
void Stg_actor_hop_wall_stop(StgRec *obj);
void Stg_actor_airborne_move(StgRec *obj);
void Stg_idle_chase_actor_7(StgRec *);
void Stg_actor_start_walk(StgRec *obj);
void Stg_actor_start_turn_around(StgRec *rec);
void Stg_actor_start_back_off(StgRec *obj);
void Stg_actor_release(StgRec *rec);
void Stg_ground_obj_mode2_run(StgRec *rec);
void Stg_ground_obj_mode3_run(StgRec *rec);
void Stg_ground_obj_mode5_run(StgRec *obj);
s32 Stg_enemy_hit_step(StgRec *);
s8 Stg_ground_obj_take_push_hit(StgRec *);
void Stg_gunner_run(ObjHdr *hdr);
void St1a_defer_record_3C0_free_057C(u8 *rec);
void Stg_start_first_script_cursor(void *unused, StgInitA *cursor, s32 index);
void Stg_start_second_script_cursor(void *unused, StgInitB *cursor, s32 index);
void St1a_step_model_row_script_pair_rows_04_06(StgRec *, u8 *);
void St1a_start_script_track_0_a(StgRec *owner, s32 script);
void St1a_start_script_track_1_a(StgRec *owner, s32 script);
void MainGate_step_actor_script_pair(void *, void *);
void MainGate_bob_track_actor_height(StgRec *actor);
void MainGate_cue_03_select_actor_tracks(StgRec *actor, StgRec *tracks);
void MainGate_cue_05_step_track_actor_height(StgRec *actor, StgRec *tracks);
void MainGate_cue_07_step_track_actor_motion(StgRec *actor, StgRec *tracks);
void MainGate_cue_08_step_track_actor_motion(StgRec *, StgRec *);
void MainGate_step_actor_tracks(ObjHdr *header);
void MainGate_init_scripted_text_actor(StgRec *actor, StgRec *unused_scene, StgRec *cursor);
void MainGate_step_actor_cue_run(StgRec *, StgRec *, StgRec *);
void MainGate_step_actor_cue_07_idle(StgRec *, StgRec *, StgRec *);
void MainGate_start_cursor_script(void *, StgRec *, s32);
void Stg_text_advance_cursor(StgRec *rec, StgTextCur *cursor);
void MainGate_dispatch_script_actor_variant(ObjHdr *h);
void Stg_start_first_script_cursor_b(void *unused, StgInitA *cursor, s32 script_index);
void Stg_start_second_script_cursor_b(void *unused, StgInitB *cursor, s32 script_index);
void Stg_step_model_row_script_pair_7E(u8 *, void *);
void MainGate_step_player_script_cursors(u8 *, void *);
void MainGate_init_timed_actor(StgRec *, void *);
void Stg_start_first_script_cursor_c(void *unused, StgInitA *cursor, s32 script_index);
void Stg_start_second_script_cursor_c(void *unused, StgInitB *cursor, s32 script_index);
void Stg_step_model_row_script_pair_3F(StgRec *, void *);
void Stg_start_first_script_cursor_d(void *unused, StgInitA *cursor, s32 script_index);
void Stg_start_second_script_cursor_d(void *unused, StgInitB *cursor, s32 script_index);
void MainGate_step_kind_0B_actor(ObjHdr *h);
void Stg_start_first_script_cursor_e(void *unused, StgInitA *cursor, s32 script_index);
void Stg_start_second_script_cursor_e(void *unused, StgInitB *cursor, s32 script_index);
void Stg_step_model_row_script_pair_2A_40(StgRec *, void *);
void St1a_dispatch_actor_chaser(ObjHdr *hdr);
void Stg_dispatch_zero_or_other_state_b(StgRec *record);
void Stg_actor_idle_until_hit(StgRec *r);
void Stg_actor_anim_then_return_to_chase(StgRec *record);
void Stg_dispatch_zero_or_other_state_c(StgRec *record);
void Stg_actor_chase_lead_in(StgRec *record);
void Stg_actor_chase_player(StgRec *rec);
void Stg_step_actor_chaser_mode_03_idle(StgRec *unused);
void Stg_dispatch_zero_or_other_state_d(StgRec *record);
void Stg_actor_charge_until_anim_end(StgRec *);
void Stg_actor_turn_until_anim_end(StgRec *r);
void Stg_dispatch_state_b(StgRec *obj);
void Stg_actor_set_anim_keep_frame(StgRec *rec, s32 anim_id);
void Stg_actor_enter_phase1_clip_0F(void *record);
void Stg_actor_return_to_chase(u8 *record_bytes);
void Stg_actor_enter_phase2_clip_01(StgRec *record);
void Stg_actor_start_spark_attack(StgRec *record);
void Stg_actor_start_charge(StgRec *r);
void St1a_defer_class40_free_78F0(StgRec *rec);
void St1a_start_script_track_0_b(StgRec *rec, s32 index);
void St1a_start_script_track_1_b(void *, s32);
void MainGate_step_kind_13_script_pair(StgRec *, s32);
void St1a_init_record_eighth_scale(StgRec *record, void *owner);
void St1a_actor_init_with_owner(void *record, void *owner);
void MainGate_step_kind_13_scene_indexed_mode(void *record, void *owner);
void MainGate_begin_actor_anim_11_tracks(StgRec *actor, StgRec *tracks);
void MainGate_step_kind_13_scene_04_anims_14_00(StgRec *rec, StgRec *other);
void St1a_step_actor_animation_801C(StgRec *record, StgRec *unused);
void MainGate_step_kind_13_variant_0(void *record, void *unused);
void MainGate_step_kind_13_variant_1_scene_cues(void *record, void *owner);
void MainGate_step_kind_13_variant_1(void *, void *);
void MainGate_step_kind_13_sub_1_actor(ObjHdr *h);
void Stg_step_scene_synced_actor_state_02_idle(StgRec *unused, void *unused1, void *unused2);
void Stg_start_first_script_cursor_f(void *unused, StgInitA *cursor, s32 script_index);
void Stg_start_second_script_cursor_f(void *unused, StgInitB *cursor, s32 script_index);
void St1a_step_model_row_script_pair_rows_0D_0F(StgRec *, void *);
void St1a_defer_class40_free_9AF8(StgRec *rec);
s32 MainGate_spawn_kind_13_actor(void);
s32 St1a_choose_next_state(StgRec *);
s32 St1a_foe_apply_hit_damage(StgRec *);
void MainGate_step_kind_16_actor(ObjHdr *h);
void Stg_boss_step_enter_defeat(StgRec *record);
s32 MainGate_pos_in_circle_900_at_z_400(s16 *pos);
s32 MainGate_add_height_clamp_at_minus_33(StgRec *, s32);
void Stg_boss_spawn_kind_32_above_player(void);
void MainGate_step_kind_16_sub_1_actor(ObjHdr *h);
void Stg_sprite_drop_run(ObjHdr *h);
void Stg_sprite_drop_set_end_fx_kind7(StgRec *record, StgFx *effect);
void Stg_sprite_drop_set_end_fx_kind3(StgRec *record, StgFx *effect);
void St1a_dispatch_spark_emitter(ObjHdr *hdr);
void St1a_dispatch_enemy_shot(ObjHdr *hdr);
void Stg_enemy_shot_release(StgRec *rec);
s32 Stg_hoverer_chase_step_nonzero(u8 *record_bytes);
s32 Stg_hoverer_chase_step_zero(u8 *record_bytes);
void St1a_defer_record_10C_free_0E50(StgRec *);
void St1a_dispatch_owner_aimed_mover(ObjHdr *hdr);
void MainGate_init_owner_aimed_mover(StgRec *record);
void MainGate_place_along_owner_matrix(StgRec *);
void St1a_register_motion_segments(StgRec *);
s32 MainGate_mover_find_blocked_step(StgRec *);
s32 MainGate_any_cc_slot_tag_length_set(StgRec *);
void St1a_dispatch_velocity_trail(ObjHdr *hdr);
void MainGate_queue_scaled_motion_near_object(StgRec *record);
void MainGate_step_velocity_trail_until_probe(StgRec *rec);
void St1a_dispatch_carried_shot_effect(ObjHdr *h);
void Stg_advance_record_state(StgRec *h);
void Stg_advance_record_state_b(StgRec *h);
void Stg_advance_record_state_c(StgRec *h);
void St1a_step_flash_fade_out(StgRec *rec);
void St1a_step_kind_FE_count_up(StgRec *rec);
void St1a_defer_record_10C_free_367C(StgRec *rec);
void MainGate_step_foe_part_idle(StgRec *unused);
void St1a_dispatch_watch(ObjHdr *hdr);
void MainGate_step_kind_26_quad_actor(ObjHdr *h);
void MainGate_init_quad_actor_transform(StgRec *actor, void *unused, void *sub_data);
void Stg_dispatch_subtype(StgRec *h, void *partner_data, void *sub_data);
void MainGate_apply_actor_scale_and_rotation(StgRec *, s16 *);
void MainGate_spawn_kind_1C_effect(StgRec *record);
void Stg_obj_squash_init(StgRec *record);
void MainGate_step_kind_31_vertical_effect(ObjHdr *h);
void MainGate_init_kind_31_vertical_effect(StgRec *actor, void *unused_scene, void *unused_subrecord);
void Stg_dispatch_subtype_b(StgRec *h, void *scene_data, void *sub_data);
void MainGate_apply_effect_yaw(void *, void *);
void MainGate_step_kind_36_tile_pair(ObjHdr *header);
void Stg_dispatch_subtype_c(StgRec *h);
void Stg_init_tile_pair_flag_5A(StgFx *h);
void Stg_init_tile_pair_flag_5B(StgFx *h);
void Stg_init_tile_pair_flag_5C(StgFx *h);
void MainGate_init_kind_36_variant_3_and_companion(StgFx *h);
void Stg_init_tile_pair_flag_56(StgFx *fx);
void MainGate_init_kind_36_variant_5(StgFx *fx);
void MainGate_init_kind_36_variants_6_7(StgFx *fx);
void Stg_dispatch_subtype_d(StgRec *h);
void MainGate_step_key_shutter_0(StgFx *shutter);
void MainGate_step_key_shutter_1(StgFx *shutter);
void MainGate_step_key_shutter_2(StgFx *shutter);
void MainGate_step_south_shutter(StgFx *shutter);
void MainGate_step_kind_36_variant_5_follow_link(StgFx *h);
void St1a_defer_classE0_free_7380(StgRec *h);
void MainGate_set_companion_scale_and_yaw(StgRec *);
void MainGate_init_kind_36_common(StgRec *record);
void MainGate_spawn_companion_kind_36(StgRec *);
void MainGate_shade_tile_companion(StgRec *);
void Stg_dispatch_and_queue_contact(ObjHdr *h);
void Stg_dispatch_subtype_e(StgRec *h);
void MainGate_init_kind_37_variant_0(StgFx *h);
void MainGate_init_kind_37_variant_1(StgFx *h);
void MainGate_init_kind_37_variant_3(StgFx *effect);
void MainGate_init_kind_37_variants_4_5(StgFx *effect);
void Stg_dispatch_subtype_f(StgRec *h);
void MainGate_step_kind_37_variant_1_follow_link(StgFx *h);
void MainGate_step_kind_37_variant_2_advance_angle(StgFx *h);
void MainGate_step_kind_37_variant_3_copy_link_angle(StgFx *h);
void MainGate_step_kind_37_variant_4_5_idle(StgFx *unused);
void St1a_defer_classE0_free_7F1C(StgRec *h);
void MainGate_set_effect_variant_matrix(void *);
void MainGate_init_kind_37_common(StgRec *);
void MainGate_spawn_kind_37_variant_1_partner(StgRec *);
void MainGate_spawn_kind_37_variant_3_partner(StgRec *rec);
void MainGate_init_effect_matrix(ObjHdr *h);
void MainGate_step_kind_3B_vertical_actor(ObjHdr *obj);
void MainGate_run_kind_3B_vertical_phase(StgRec *record);
void MainGate_step_kind_3B_initial_vertical_motion(StgRec *actor, s32 *scene);
void St1a_dispatch_sprite_fx(ObjHdr *hdr);
void Stg_sprite_fx_fade_shrink(StgRec *h);
void Stg_dispatch_subtype_g(ObjHdr *h);
void St1a_dispatch_wandering_spark(StgFx *hdr);
void St1a_dispatch_sparks(ObjHdr *hdr);
void Stg_fx_sparks_init(StgRec *fx);
void St1a_defer_record_48_free_928C(StgRec *rec);
void Stg_dispatch_subtype_h(ObjHdr *h);
void St1a_dispatch_offset_sprite(StgFx *hdr);
void St1a_defer_record_48_free_95A0(StgRec *rec);
void St1a_dispatch_timed_panel_effect(StgFx *hdr);
void MainGate_init_timed_panel_effect(StgRec *record);
void MainGate_wait_for_panel_motion(StgRec *record);
void MainGate_step_panel_row_motion(StgRec *h);
void St1a_defer_record_48_free_96F4(StgRec *rec);
void St1a_draw_packet_row(void *);
void St1a_dispatch_owner_sprite(StgFx *hdr);
void St1a_defer_record_48_free_9A04(StgRec *rec);
void St1a_dispatch_camera_offset_sprite(StgFx *hdr);
void MainGate_place_camera_offset_sprite(void *);
void St1a_dispatch_owner_orbit_sprite(StgFx *hdr);
void Stg_place_owner_orbit_sprite(u8 *);
void St1a_dispatch_indexed_near_effect(ObjHdr *h);
void MainGate_step_scaled_fade_mode_01_idle(StgRec *unused);
void MainGate_step_scaled_fade_mode_02_idle(StgRec *unused);
void St1a_defer_record_48_free_A6D4(StgRec *rec);
void St1a_dispatch_effect_texture_frame(ObjHdr *hdr);
void St1a_defer_record_48_free_A964(StgRec *h);
void MainGate_step_fading_particle(StgFx *);
void MainGate_step_particle_emitter(StgFx *);
void Stg_step_spinning_sprite(StgFx *);
void MainGate_dispatch_particle_variant(ObjHdr *h);
StgFx *MainGate_spawn_warmed_particle_emitter(u16 *position, s8 f24_start, s8 f24_step, s16 warmup_steps, s32 vertical_step, u8 flag_20, u8 f18_init);
StgFx *MainGate_spawn_spinning_particle(s16 pos_x, s16 pos_y, s8 f0C_init, s16 vertical_step, s32 f2C_init, s32 f30_init);
void St1a_dispatch_animation(ObjHdr *hdr);
void Stg_anim_start(StgRec *record);
void Stg_anim_update(StgRec *record);
void Stg_anim_palette_step(StgRec *);
s32 Stg_anim_advance(StgAnim *a);
void St1a_dispatch_subtype_i(ObjHdr *hdr);
void Stg_dispatch_subtype_i(StgRec *h);
void St1a_defer_record_24_free_B95C(StgRec *rec);
s32 MainGate_step_terminal_screen_effect(StgRec *terminal);
extern u8 St1a_wander_kind_2A_action_choices[];
extern u8 St1a_wander_kind_2A_fast_walk_choices[];
extern u8 St1a_wander_action_choices[];
extern u8 St1a_wander_fast_walk_choices[];
extern u8 St1a_wander_delays[];
extern s32 St1a_spark_ground_probe_vector[3];
s32 Map_probe_move_blocked(u8 *pos, u8 *pos2, s32 *vec, u32 cls);
extern u8 St1a_spark_frame_first[0x10];
extern u8 St1a_spark_frame_second[];
extern u8 St1a_backward_hop_steps[];
extern u8 St1a_back_hop_vertical_steps[]; /* the asm reaches the second byte of the table through its own symbol */
extern u32 St1a_near_actor_draw_parameters[][3];
extern u32 St1a_near_actor_mode_handlers[];
extern u8 St1a_turn_choice_weights[];

#endif
