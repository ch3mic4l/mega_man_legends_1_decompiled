/* Hooks for the callees pc_functest links with `--wrap` (tools/pc/configure_pc.py, rule `linkfunctest`): Map_probe_move_blocked (the move probe), Actor_probe_player_direction (C now; it calls SetRotMatrix, SetTransMatrix and RotTrans, which have an HLE since m7-gtemat2, so the double stays only for the recorded calls) and
 * Math_steer_direction (FUNCTIONAL since m7-userpath18, its own test; a recording double in Chase_step_toward_player_with_yaw.c and Chase_step_toward_object.c; a FUNCTEST_DOUBLES entry, wraps.c) and Stage_pickup_drop_row (asm; st00_Stg_actor_mode_update.c). A game call of one of them goes to `__wrap_<name>` (wraps.c): with the hook NULL it calls `__real_<name>`, the
 * production function, so a test that sets no hook sees the callee unchanged; a test that sets one replaces the callee for
 * its own run and puts the hook back to NULL at its end. */
#ifndef FT_WRAPS_H
#define FT_WRAPS_H

#include "common.h"
#include "psyq/libgte.h"
#include "ovl/stgrec.h"
#include "plwork.h"

/* The full-angle pose builder (st06_Stg_step_saved_path_return). */
typedef void FtPoseAngles(u8 *);
extern FtPoseAngles *ft_hook_Actor_pose_build_yxz;

typedef void FtLaunchAim(u8 *, PL_WORK *, s32, s32, s32);
extern FtLaunchAim *ft_hook_Math_aim_at_target_with_lead;

typedef StgFx *FtSt1aSpawn(u16 *, s8, s8, s16, s32, u8, u8);
typedef StgFx *FtSt1aBurst(s16, s16, s8, s16, s32, s32);
extern FtSt1aSpawn *ft_hook_st1a_B320;
extern FtSt1aBurst *ft_hook_st1a_B440;
/* st19 speed/flag helpers Stg_near_stand_anim / Stg_near_walk_anim / Stg_near_move_speed (st03_Stg_near_mode2_pick.c): one hook gets the
 * helper's low address halfword (0x373C, 0x374C, 0x378C), the record (378C only, else NULL) and the int argument. */
typedef s32 FtSt19Helper(s32 which, StgRec *rec, s32 arg);
extern FtSt19Helper *ft_hook_st19_helper;

typedef s32 FtHit37694(u8 *, s32);
typedef void FtVectorNormalS(VECTOR *, SVECTOR *);
extern FtHit37694 *ft_hook_hit37694;
extern FtVectorNormalS *ft_hook_VectorNormalS;
/* Primitive lighting fixture; NULL hooks always call the library implementation. */
typedef void FtOuterProduct(VECTOR *, VECTOR *, VECTOR *);
typedef s32 FtVectorNormal(VECTOR *, VECTOR *);
typedef void FtNormalColour(SVECTOR *, CVECTOR *, CVECTOR *);
extern FtOuterProduct *ft_hook_OuterProduct0;
extern FtVectorNormal *ft_hook_VectorNormal;
extern FtNormalColour *ft_hook_NormalColorCol;

/* Cone probe for st19_St19_step_aim_release_child. */
typedef s32 FtCone(VECTOR *, s32, s32, VECTOR *, s32, s32);
extern FtCone *ft_hook_Bearing_in_opposed_windows_vec;
typedef s32 FtShortCone(SVECTOR *, s32, s32, SVECTOR *, s32, s32);
extern FtShortCone *ft_hook_Bearing_in_opposed_windows_svec;

typedef s32 FtMoveProbe(SVECTOR *dst, SVECTOR *src, u8 *tab, u32 mask);
typedef s32 FtObjProbe(u8 *obj, u8 *pl, SVECTOR *a, VECTOR *b, s32 c);
typedef void FtSteer(SVECTOR *out, SVECTOR *dir, SVECTOR *cur, s32 a, s32 b);
typedef void FtHitFx(SVECTOR *vec, s32 found, u8 *rec, s32 index, s32 side); /* Player_start_hit_effect: Nearobj_pick_screen_centre's test replaces it by a recording stand-in */
typedef void FtFx47228(void *rec, void *pos, s32 arg);

/* st05_Stg_entry_setup_dbl.c's callees of func_801008F4 and of St05_apply_chapter_lock_rows (recording doubles; the hooks are NULL outside that test) */
typedef s32 FtFlagQuery(u32 n);                  /* Sce_flag_test */
typedef void FtStore54(u32 *tab);                /* Backdrop_load_layers */
typedef s32 FtCell(s16 *p);                      /* Map_cell_tile */
typedef s32 FtSwap(s32 slot, s32 key);           /* Stage_idx_swap_node */
typedef void FtSpawn(u8 *list, s32 place);       /* Stage_spawn_entry_list */
typedef void FtEnv(u8 *src, u8 *p);              /* Scene_apply_environment */
typedef void FtMode(s32 arg);                    /* Map_overlay_select_stage_row */
typedef void FtRow(void *a, void *b);            /* Scene_apply_area_lock_rows */
typedef void FtNone(void);                       /* st05__Stg_bind_window_node_to_tile */
extern FtNone *ft_hook_st0c_entry_tail;

/* Query doubles belong to their requesting test; other tests run these queries. */
typedef u32 FtBusyQuery(void);
extern FtBusyQuery *ft_hook_Camera_is_blending;

extern FtFlagQuery *ft_hook_Sce_flag_test;
/* SUPPORT weapon-list setup: NULL outside its requesting fixture. */
typedef void FtSupportLookup(void *rec, void *key);
extern FtSupportLookup *ft_hook_Table_lookup_entry_support;
extern FtStore54 *ft_hook_Backdrop_load_layers;
extern FtCell *ft_hook_Map_cell_tile;
extern FtSwap *ft_hook_Stage_idx_swap_node;
extern FtSpawn *ft_hook_Stage_spawn_entry_list;
extern FtEnv *ft_hook_Scene_apply_environment;
extern FtMode *ft_hook_Map_overlay_select_stage_row;
extern FtRow *ft_hook_Scene_apply_area_lock_rows;
extern FtNone *ft_hook_st05__Stg_bind_window_node_to_tile;

/* the callees of st00's Stg_actor_back_off_and_fire (st00_Stg_actor_back_off_and_fire.c): recording doubles, NULL outside that test */
typedef void FtMove(u8 *rec, s32 a, s32 b, s32 c);  /* Actor_move_by_heading */
typedef void FtPosMove(s16 *pos, s32 *fix, s32 ang, s32 a, s32 b, s32 c); /* Position_add_rotated_offset (st05_Stg_init_support_choice_actor.c) */
typedef s32 FtProbeRec(u8 *rec);                   /* Contact_move_actor, Record_height_probe */
typedef void FtSound(s16 id, void *pos);           /* Sound_queue_command_at */
typedef s32 FtHeight(u8 *pos, s32 *vec, s32 arg2, u32 arg3); /* Map_probe_floor, the height probe (Shadow_queue_at_ground.c) */
typedef u8 *FtAlloc(void);                         /* Pool_take_class60_actor */
extern FtMove *ft_hook_Actor_move_by_heading;
extern FtPosMove *ft_hook_Position_add_rotated_offset;
/* Memory_copy_blocks32 (include/actorhelpers.h), the 32-byte block copy, as st00 Stg_anim_palette16_step's test records it (st00_Stg_anim_palette16_step.c): a NULL hook calls the production function */
typedef void FtBlockCopy(void *src, void *dst, s32 blocks);
extern FtBlockCopy *ft_hook_Memory_copy_blocks32;
extern FtProbeRec *ft_hook_Contact_move_actor;
extern FtProbeRec *ft_hook_Record_height_probe;
extern FtProbeRec *ft_hook_Contact_probe_actor; /* st1a_Stg_enemy_shot_fly_aimed.c */
extern FtSound *ft_hook_Sound_queue_command_at;
extern FtHeight *ft_hook_Map_probe_floor;
extern FtAlloc *ft_hook_Pool_take_class60_actor;
typedef void FtPlSort(u8 *p);                      /* Buster_sort_parts_by_stat4 and its three siblings (Moji_cmd_97_choice_select's test) */
extern FtPlSort *ft_hook_Buster_sort_parts_by_stat4;
extern FtPlSort *ft_hook_Buster_sort_parts_by_stat1;
extern FtPlSort *ft_hook_Buster_sort_parts_by_stat2;
extern FtPlSort *ft_hook_Buster_sort_parts_by_stat3;

/* the callees of st00's Stg_actor_charge_at_player (st00_Stg_actor_charge_at_player.c): Bearing_step_yaw (the turn) and Pool_defer_class20_free (the record's pool slot is freed); NULL outside that test */
typedef s32 FtTurn(SVECTOR *a, SVECTOR *b, s16 base, s32 lim);
typedef void FtFree(u8 *rec);
extern FtTurn *ft_hook_Bearing_step_yaw;
extern FtFree *ft_hook_Pool_defer_class20_free;
extern FtFree *ft_hook_Pool_defer_classC0_free;
/* st13_Stg_start_hit_knockback.c: the bearing turn Bearing_turn_quadrant (pos is the record's StgPos, sub the bearing record the callee reads); NULL outside that test */
typedef s32 FtBearingTurn(void *pos, u8 *sub, s16 angle, s32 flag);
extern FtBearingTurn *ft_hook_Bearing_turn_quadrant;

/* st12_Stg_intro_step.c: the camera restore Camera_move_end_scene_restore of main (--wrap), recorded by the test; NULL outside it */
typedef void FtVoidHook(void);
extern FtVoidHook *ft_hook_camera_end_restore;
typedef void FtCamHoldHook(s32 *target, s32 dist, s32 yaw, s32 pitch);
extern FtCamHoldHook *ft_hook_camera_hold;

/* the list drawer Mesh_draw_indexed_colours (asm), called by Stg_model_draw_indexed_colours in its own unit (Stg_model_draw_indexed_colours.c); NULL outside that test */
typedef void FtDrawList(u32 list, s32 w30, s32 w2C, s32 flags);
extern FtDrawList *ft_hook_Mesh_draw_indexed_colours;
/* the second list drawer Mesh_draw_sequential_colours (asm), called by Stg_model_draw_sequential_colours (Stg_model_draw_sequential_colours.c); NULL outside that test */
extern FtDrawList *ft_hook_Mesh_draw_sequential_colours;
/* the model block drawer Model_draw_jointed_block, called by Model_draw_jointed in its own unit (Model_draw_jointed.c); NULL outside that test */
typedef void FtModelBlock(void *head);
extern FtModelBlock *ft_hook_Model_draw_jointed_block;
/* the model block drawer Model_block_draw, called by Model_draw_jointed_unflagged in model_jointed_unflagged.c (Model_draw_jointed_unflagged.c; a FUNCTEST_DOUBLES entry); NULL outside that test */
extern FtModelBlock *ft_hook_Model_block_draw;
/* the jointed model drawer Model_draw_jointed_unflagged, called by Model_draw_jointed_pools_unflagged in its own unit (Model_draw_jointed_unflagged.c; a FUNCTEST_DOUBLES entry); NULL outside that test */
extern FtModelBlock *ft_hook_Model_draw_jointed_unflagged;

/* Stage_hed_find_node (the HED lookup) is defined in the object of its caller Stage_idx_swap_node: pc_functest links a -fno-inline, weakened copy of that object (FUNCTEST_DOUBLES) and wraps.c defines
 * the strong Stage_hed_find_node, which calls the hook when set and else ft_real_Stage_hed_find_node, the copy's own body under a second name. Not in pc_game. */
typedef s32 FtLookup(s32 key);
extern FtLookup *ft_hook_Stage_hed_find_node;
s32 ft_real_Stage_hed_find_node(s32 key);

/* FUNCTEST_DOUBLES keeps the production Bearing_between_svec from game_8002E3D0.c as __real_Bearing_between_svec in pc_functest.
 * The strong definition in wraps.c calls the hook when set and the production body otherwise. */
typedef s32 FtBearing(SVECTOR *a, SVECTOR *b);
extern FtBearing *ft_hook_Bearing_between_svec;

/* Bearing_between_vec (the same bearing for word positions) likewise: the same functest-only copy, the production body kept as __real_Bearing_between_vec (the test of Bearing_in_opposed_windows_vec). */
typedef s32 FtBearingW(VECTOR *a, VECTOR *b);
extern FtBearingW *ft_hook_Bearing_between_vec;

extern FtMoveProbe *ft_hook_Map_probe_move_blocked;
extern FtObjProbe *ft_hook_Actor_probe_player_direction;
extern FtSteer *ft_hook_Math_steer_direction;
extern FtHitFx *ft_hook_Player_start_hit_effect;
extern FtFx47228 *ft_hook_Stage_pickup_drop_row;

/* Camera_build_orbit_matrix (the camera aim, game_80037534.c, FUNCTIONAL; it takes four arguments, one more than the generic hook) as Camera_scene_step's test replaces it (src/pc/functest/Camera_scene_step.c):
 * its own recording hook; NULL (every other test) calls the production function. */
extern void (*ft_hook_Effect_scale_spray_init)(u8 *rec);
typedef void FtCamAim(s32 *vec, s32 a1, s32 a2, s32 a3);
extern FtCamAim *ft_hook_Camera_build_orbit_matrix;

/* The map walk Map_draw_tiles's and Map_window_draw's callees (game_800203A8.c, their own unit; FUNCTIONAL C, FUNCTEST_DOUBLES), as Map_window_draw's and Map_draw_tiles's tests replace them
 * (src/pc/functest/Map_window_draw.c, Map_draw_tiles.c): recording hooks with the production types; NULL (every other test) calls the production function. */
typedef void FtMapCull(s32 x, s32 y, s32 tile, SVECTOR *pos);
typedef void FtMapQuad(s32 x0, s32 x1, s32 y0, s32 y1);
typedef void FtMapDrain(void);
extern FtMapCull *ft_hook_Map_cell_cull;
extern FtMapQuad *ft_hook_Map_scan_columns;
extern FtMapQuad *ft_hook_Map_scan_rows;
extern FtMapDrain *ft_hook_Map_draw_queued_tiles;

/* Scene_view_draw (the scene set-up, game_800203A8.c, MATCHING, no test of its own) as the SUPPORT draw's test replaces it (src/pc/functest/support_Support_draw_frame.c): a
 * recording stand-in with the same four arguments; NULL (every other test) calls the production function. The caller is in the overlay's object, a different one. */
typedef void FtSceneSetup(s32 *vec, s32 a1, s32 a2, s32 a3);
extern FtSceneSetup *ft_hook_Scene_view_draw;

/* st05_Stg_step_title_continue.c: the callees of the title controller's state handler Stg_step_title_continue, all through ONE recording hook: `ft_gen_hook(kind, a, b, c)` gets the callee's FTG_ number and
 * up to three arguments (a pointer as the host pointer cast to intptr_t, a value sign-extended) and returns the value the callee is to return (void callees: ignored). NULL (every other
 * test) calls the production function. These are test doubles of pc_functest only; pc_game links none of it. */
typedef long long FtGenHook(int kind, long long a, long long b, long long c);
extern FtGenHook *ft_gen_hook;
extern FtGenHook *ft_hook_st17_init; /* st17 init helpers; forwards when NULL */

extern FtGenHook *ft_hook_st0c_camera; /* st0c_Stg_stage_start_step.c: st0c Stg_run_row_handler and Stg_cue_player_run; forwards when NULL */
extern FtGenHook *ft_hook_solsw118; /* scoped overlay doubles for initializer fixtures */
extern int ft_st05_collision_wrap; /* st05_St05_step_tossed_bounce opts into its three main-function doubles */
extern int ft_st1a_tone_wrap; /* st1a_St1a_bob_one_cycle_then_set_flag_58 opts into the shared tone double */
extern int ft_st08_wrap; /* st08_Stg_update_score_scene opts into FTG_D854 and FTG_E3F0 */
extern int ft_st05_fade_wrap; /* st05_Stg_hit_spin_step opts into FTG_E3F0 */
extern int ft_st05_callee_dbl; /* st05_Stg_hopper_init / 8012C6A0 opt into the St05_actor_shadow_step / St05_set_message_value_by_count doubles */
extern int ft_st06_event_wrap; /* st06_St06_step_intro / 8011EEBC opt into FTG_E3F0 */
extern int ft_st1a_wrap; /* gates shared main wrappers for st1a, st0e and st13 tests */
extern u8 *ft_eae8_ret; /* st06_St06_setup_scene_spawn_two_actors.c: what Scene_spawn_record returns while ft_st1a_wrap is set (NULL elsewhere) */
/* st08_Stg_react_with_periodic_effect: private hook, inactive for every other fixture. */
extern FtGenHook *ft_hook_st08_hit;
/* st05_Stg_near_mode2_walk: private call boundaries, inactive outside its fixture. */
extern FtGenHook *ft_hook_st05_countdown;
enum { FTG_ST05_FRONT = 5301, FTG_ST05_ANIM };
/* st05_St05_step_phase_object_modes.c: private hook for the five same-file helpers St05_step_phase_object_modes calls (FUNCTEST_OVL_DOUBLES; b = the record, c = the sub-block); NULL runs production code. */
extern FtGenHook *ft_hook_st05_phase_obj;
enum { FTG_ST05_93C8 = 5311, FTG_ST05_948C, FTG_ST05_9718, FTG_ST05_9A90, FTG_ST05_9BE0, FTG_ST05_953C };
/* st03_Stg_near_mode2_pick families: private recording hook for the idle-choice helpers (c = real result). */
extern FtGenHook *ft_hook_idle_choice;
enum { FTG_IDLE_SPEED = 108201, FTG_IDLE_WALK, FTG_IDLE_IDLE };
/* st13_Stg_throwable_fly: private typed call boundaries. */
extern FtGenHook *ft_hook_st13_hit;
enum { FTG_ST13_MOVE = 5101, FTG_ST13_HIT, FTG_ST13_CHECK };
enum { FTG_ST08_BCBC = 5001, FTG_ST08_BD3C, FTG_ST08_31418 };
extern FtGenHook *ft_hook_debris; /* Stage_idx_debris.c: its own hook for the pool allocator, Camera_set_shake_from_distance, rcos and rsin */
enum { FTG_ST1A_4B20 = 25232 };
enum { FTG_ST1A_4B48 = 25272 };
enum { FTG_ST1A_57D8 = 28488 };
enum { FTG_ST1A_5800 = 28528 };
enum { FTG_ST1A_65AC = 32028 };
enum { FTG_ST1A_65D4 = 32068 };
enum { FTG_ST1A_4478 = 23528 };
enum { FTG_ST1A_44A0 = 23568 };
enum { FTG_ST1A_44C8 = 23608 };
enum { FTG_ST1A_7820 = 36752 };
/* st13_Stg_actor_walk_toward_player.c (family 857): st1a Stg_actor_return_to_chase, called inside its own overlay by Stg_actor_walk_toward_player (C, FTG_D) */
enum { FTG_ST1A_77AC = 36753 };
enum { FTG_ST1A_7868 = 36824 };
enum { FTG_ST1A_77CC = 36668 };
enum { FTG_ST1A_76FC = 36460 };
enum { FTG_ST1A_4B70 = 25312 };
extern FtGenHook *ft_hook_solsw111_146D8;
enum { FTG_ST1A_4A7C = 25068 };
enum { FTG_ST1A_5828 = 28568 };
enum { FTG_ST1A_65FC = 32108 };
enum { FTG_ST1A_NEAR_STEP = 61111 };
enum {
    FTG_42238 = 1, FTG_42314, FTG_1F1DC, FTG_E6C0, FTG_A008, FTG_30150, FTG_DE84, FTG_63BA8, FTG_ENQ2, FTG_B314, FTG_53A08, FTG_53A30, FTG_DA8C, FTG_DCD0, FTG_F158, FTG_D854, FTG_D464,
    FTG_5C18, FTG_6098, FTG_602C, FTG_6074, FTG_5D08, FTG_5F2C,
    /* st05_St05_step_phase_object_frame.c (the stage object's step driver) */
    FTG_ST0B_7938, FTG_ST0B_7A74,
    FTG_SHL02_8F08, FTG_SHL02_REGISTER, FTG_SHL03_8C6C, FTG_SHL03_8CF4, FTG_SHL03_8D5C, FTG_37634,
    FTG_SHL05_94C0, FTG_SHL05_90B0, FTG_SHL06_8C2C, FTG_SHL06_8D28, FTG_SHL06_8DD8, FTG_SHL06_8E44, FTG_NEARCLEAR, FTG_39B80,
    FTG_ST0F_3C28, FTG_ST0F_3CD8, FTG_ST0F_3E08, FTG_TURN1D5C, FTG_BUSY3A13C,
    FTG_RAND, FTG_22A8, FTG_2304, FTG_2488, FTG_2538, FTG_346C, FTG_B414, FTG_8E6C,
    /* st05_St05_init_kind0_stage_object.c (the kind-0 set-up handler) */
    FTG_6478, FTG_F9C4,
    /* st03_Stg_entry_setup.c (the title controller's set-up of the draw parameters): its same-unit callee Stg_setup_area_locks */
    FTG_ST03_7B4, FTG_ST03_B2CC, FTG_ST03_A788, FTG_ST03_C7E8, FTG_ST03_D268, FTG_ST03_DAE8,
    /* st03_St03_step_area_2_scene_select.c (the title-style controller's state handler): the overlay's Stg_spawn_list_by_index (queue and spawn) and Stg_run_queued_obj_handlers (run the queue), C in its own translation unit */
    FTG_ST03_AB0, FTG_ST03_BA0,
    /* Game_over_state.c (a per-frame step of an actor record, case 2): the callees it has besides the ones above */
    FTG_63EF0, FTG_B33C, FTG_ENQ6, FTG_IDLE, FTG_17C30,
    /* Load_screen_end_step.c (a stage-load step that ends its thread): the thread's end */
    FTG_12ECC, FTG_BACKCOL, FTG_LIGHTM, FTG_COLORM, FTG_3A918,
    /* Scene_view_draw.c (the scene set-up): the model block it runs last (C in its own translation unit, a FUNCTEST_DOUBLES entry: FTG_D) */
    FTG_24E94,
    /* support_Support_draw_frame.c: the SUPPORT draw's last routine (Support_draw_models, C) hands each command buffer to this one */
    FTG_28F90,
    /* support_Support_roll_talk_step.c (the SUPPORT screen's third step): the text starter, the two C functions of its own overlay (FTG_D) and the four asm step routines (strong stand-ins in wraps.c) */
    FTG_5382C, FTG_SUP_8490, FTG_SUP_8B68, FTG_SUP_8DC0, FTG_SUP_8E84, FTG_SUP_B1E0, FTG_SUP_B5B8,
    /* support_Support_data_talk_step.c (the SUPPORT screen's "Talk to Data" step): the card-screen step, C in its own overlay (FTG_D) */
    FTG_SUP_BBE0,
    FTG_SUP_CHANGE, FTG_SUP_ENHANCE, FTG_SUP_ITEM, FTG_SUP_DEVELOP, FTG_SUP_LEAVE, FTG_SUP_SAVE,
    /* support_Support_roll_change_weapon.c ("Change Weapon"): the weapon list's set-up and rest routines (asm, wrapped), its per-frame routine (C, FTG_D) and the CD query */
    FTG_SUP_9388, FTG_SUP_9504, FTG_SUP_952C, FTG_CDBUSY,
    /* support_Support_roll_enhance_weapon.c ("Enhance Weapon"): two more asm routines of the overlay, its thin wrapper Support_weapon_list_frame_2 (C, FTG_D) and four main routines (wrapped) */
    FTG_SUP_9794, FTG_SUP_99CC, FTG_SUP_B1C0, FTG_C24C, FTG_53AA4, FTG_43294, FTG_37594,
    /* the init St05_init_mode_object's per-frame step St05_update_mode_object, C in its own overlay (FTG_D); its test (st05_func_8010FE4C.c) was removed by eaa2f76679 when the init became MATCHING, and no test calls this hook now */
    FTG_ST05_FF58,
    /* support_Support_draw_weapon_list.c (the weapon list's draw): the line draw (asm) and the model draw (main); the library's two matrix routines have their own hooks (below) */
    FTG_SUP_A7DC, FTG_2A160,
    /* Start_down_menu_step.c (the START-DOWN step): the callees that no test replaced before; Start_buster_bars_begin_blend is C in its own unit (FTG_D) */
    FTG_63F28, FTG_ENQ7, FTG_SCRFX, FTG_5C218, FTG_602A4, FTG_60EC0, FTG_61840, FTG_60248,
    /* st05_Stg_init_support_choice_actor.c (a stage object's second init): the object's per-frame step St05_update_support_choice_actor, C in its own overlay (FTG_D) */
    FTG_ST05_6B70,
    /* st09_Stg_actor_hit_hop_launch.c (a stage object's setup step): its two callees Stg_actor_hop_wall_stop and Stg_actor_airborne_move, C in its own overlay (FTG_D) */
    FTG_ST09_E33C, FTG_ST09_E360,
    /* st1a_Stg_actor_hit_hop_launch.c (the same setup step in st1a): its callees Stg_actor_hop_wall_stop and Stg_actor_airborne_move (FTG_D) */
    FTG_ST1A_E564, FTG_ST1A_E588,
    /* Player_change_life, the second pick-up routine (the first is FTG_43294), used by the Stage_effect_pickup_test fixture */
    FTG_43340,
    /* support_Support_roll_enhance_choice.c (the choice step of "Enhance Weapon"): the price setter and the Zenny test (main, C, called across objects from the overlay: --wrap) */
    FTG_5C224, FTG_4327C,
    /* st05_Stg_turn_shoot_substate.c (the turn-and-shoot sub-state of a stage object): the pitch turn (its arguments are host pointers, the lim packed above the base) and the block routine Chase_reset */
    FTG_CA4, FTG_36470,
    /* st05_St05_step_chase_mode.c (the mode-table steps of a stage object that dispatch the sub-states): the block test Chase_step_toward_player_with_yaw (main, FUNCTIONAL, called across objects from the overlay) */
    /* st05_func_8010A9EC.c (the throw's object step): main's effect starter (cross-object, --wrap) and the overlay's asm sub-record routine Stg_actor_shadow_take_hit (a strong stand-in) */
    FTG_C8CC, FTG_ST05_B5BC,
    FTG_364B0,
    /* Island_map_step.c (the SELECT menu's step machine): its two asm draws */
    FTG_62880, FTG_627D8,
    /* st00_Stg_interactive_object_state.c (an interactive stage object's state handler): the three asm routines of its overlay (cross-object, --wrap) and the main routines no test replaced before */
    FTG_ST00_6974, FTG_ST00_73A4, FTG_ST00_73F0, FTG_EE90, FTG_5C150, FTG_63BC8, FTG_51B68,
    /* Scene_door_phase2.c (phase 2 of the door transition): the camera set-up Camera_reset_to_player (main, FUNCTIONAL, called across objects) */
    FTG_39820,
    /* st05_Stg_route_choose_move_state.c (a stage object's next move): the turn-to-player step St05_step_actor_response_transition (C, in its own overlay: FTG_D) */
    FTG_ST05_D6F8,
    /* Stage_idx_damage.c (the damage to an IDX record): its two callees, C in its own unit (FTG_D) */
    FTG_37818, FTG_37C50,
    /* st00_Stg_take_hit_stagger_or_defeat.c (the damage step of an actor slot, group at +0x4E0): the height probe Map_probe_record_ceiling (main, asm, called across objects from the overlay) */
    FTG_49448,
    /* Stage_idx_break_record.c (kills an IDX record): its one callee, C in its own unit now (FTG_D) */
    FTG_37890,
    /* Stage_idx_debris.c (the debris bursts): its callees (--wrap) */
    FTG_31618, FTG_398F8, FTG_RCOS, FTG_RSIN,
    /* st05_Stg_step_intro_player_walk.c (an intro step): the CD chunk request (main, C, called across objects from the overlay) */
    FTG_ENQ4ID,
    /* Moji_cmd_E4_answer_swap.c (a message window's two-way answer with a list swap): the argument-less asm routine it calls after the swap (main, asm in game_8005ECE0.c, --wrap); its other callees have kinds above */
    FTG_61320,
    /* Hud_step.c (the HUD's per-frame step): the seven update and draw routines of its records, C in its own unit (FTG_D) */
    FTG_5C868, FTG_5C720, FTG_5C9BC, FTG_5CCF4, FTG_5C978, FTG_5CEFC, FTG_5D0FC,
    /* Stage_idx_apply_choices.c (the stage's choice walk): the stage 5 and 6 timers' set-up it calls first (main, C in game_8003B5B4.c, --wrap) */
    FTG_B5B4,
    /* st1d_St1d_step_burst_then_fade.c (an effect-timer step): the HUD-row removal its state 1 calls (main, FAKEMATCH C in game_800485E4.c, --wrap) */
    FTG_5D6E8,
    /* Camera_scene_step.c (the scene camera's step): the two steps it hands over to, Camera_build_eye (main, C in game_8001DDE4.c) and Camera_step_behind_player (C in its own unit: FTG_D, a FUNCTEST_DOUBLES double) */
    FTG_1E550, FTG_392CC,
    /* st08_Stg_update_bouncing_actor.c (a stage record's move step): main's Actor_anim_unpack_pose (--wrap) and the overlay's func_80105B9C (C, FTG_D) */
    FTG_33A28, FTG_ST08_5B9C,
    /* st05_St05_step_tossed_bounce.c: hand wrappers gated on ft_st05_collision_wrap */
    FTG_1D854, FTG_1E3F0, FTG_4AC8C,
    /* st1a_Stg_actor_chaser_frame_update.c (an actor record's per-frame step): the overlay's three routines (C, FTG_D) and main's block routine Chase_step_toward_player (--wrap) */
    FTG_ST1A_69B0, FTG_ST1A_6B78, FTG_ST1A_6C10, FTG_3648C,
    /* st0e_St0e_step_spawned_child_actor.c (an actor record's per-frame step): the overlay's three routines it calls (C, FTG_D) */
    FTG_ST0E_50A0, FTG_ST0E_5148, FTG_ST0E_51B0,
    /* st19_Stg_route_turn_advance.c (a record's turn step): the overlay's two routines (C, FTG_D) */
    FTG_ST19_B7F4, FTG_ST19_BD20,
    /* st0a_St0a_servbot_init.c (a stage record's set-up): the overlay's per-frame wrapper it ends on (C, FTG_D) */
    FTG_ST0A_4154,
    /* st0a_func_8010F774.c (a stage record's step): the overlay's two timer routines it calls (C, FTG_D) */
    /* st0a_func_8010F1F0.c (a stage record's scripted step): the same timer routine FA0C (C, FTG_D) and FTG_F9C4 */
    FTG_ST0A_FA0C, FTG_ST0A_FBD0,
    /* st0a_Stg_entry_setup.c (the stage entry set-up): the overlay's tail routine it ends on (C, FTG_D) */
    FTG_ST0A_04E4, FTG_ST07_020C,
    FTG_ST0D_0358, FTG_ST0F_0210, FTG_ST1C_01D0, FTG_ST14_03B0, FTG_ST15_0200, FTG_ST16_0270, FTG_ST17_0704, FTG_ST18_01D8,
    FTG_ST1D_0460, FTG_ST1E_028C,
    FTG_ST11_0284,
    FTG_ST1A_7AB4, FTG_ST1A_8138, FTG_ST1A_7910, FTG_ST1A_7930, FTG_ST1A_2CC8, FTG_ST1A_282C, FTG_ST1A_25F4,
    FTG_ST1A_3B34, FTG_ST1A_3A14, FTG_ST1A_39DC, FTG_ST1A_3A4C, FTG_ST1A_6FBC, FTG_ST1A_6FF4, FTG_ST1A_6F38, FTG_ST1A_2000,
    /* st1a_MainGate_setup_area_1_intro.c (the intro step of the stage): four effect starters of main (C, cross-object, --wrap) */
    FTG_F580, FTG_EAE8, FTG_EC0C, FTG_F070,
    /* Start_weapon_charge_draw's callees */
    FTG_6227C, FTG_37604,
    /* Dbg_menu_step.c (the debug menu's four cursor-menu steps): the sound sync Stage_sync_player_sounds and the player-record copy Actor_pad_masks_load (main, --wrap) */
    FTG_1F5E4, FTG_425FC,
    /* st0a_Stg_launch_from_third_point.c (an effect record's hand-over): main's Stage_pickup_drop_first (--wrap) */
    FTG_47148,
    /* st0a_St0a_step_homing_object_fall.c (a projectile step): main's Hit_queue_target (--wrap) */
    FTG_51BAC,
    /* st13_Stg_actor_chaser_frame_update.c (an actor record's per-frame step, st13): the overlay's three routines (C, FTG_D) */
    FTG_ST13_3A4C, FTG_ST13_0DDC, FTG_ST13_103C, FTG_ST13_0FA4,
    /* st13_Stg_actor_anim_then_return_to_chase.c (family 426, st13's two copies): the overlay's Stg_actor_return_to_chase (C, FTG_D) */
    FTG_ST13_1BD8,
    /* st1d_Stg_interactive_object_talk.c: the overlay's init routine func_8011309C, called inside it (C, FTG_D) */
    FTG_ST1D_309C,
    FTG_ST1D_3B18,
    /* st03_Stg_route_turn_advance.c (a walker's heading step): the overlay's func_80111524 (the arrival handler) and Stg_route_actor_hit_on_contact (the move probe), C in their own translation unit */
    FTG_ST03_1524, FTG_ST03_1A50,
    /* the 424 B family copies of st03_Stg_route_turn_advance: the snap and step callees of the walker's heading step in st12, st1b, st05, st08, st19 (walker424.h) */
    FTG_ST12_70D0, FTG_ST12_75FC,
    FTG_ST0C_9B1C, FTG_ST0C_A048, FTG_FAMPORT2_DAMAGE,
    FTG_ST1B_A528, FTG_ST1B_AA54,
    FTG_ST05_3A20, FTG_ST05_3F4C,
    /* st1d_Stg_actor_variant_init_alt.c (a stage record's set-up): main's joint-scale reset Actor_reset_13_joint_scales (--wrap) and the overlay's per-frame step Stg_actor_variant_step_alt (C, FTG_D) */
    FTG_3354C, FTG_ST1D_D424,
    FTG_ST08_B248, FTG_ST08_B774,
    FTG_ST19_4FC4, FTG_ST19_1C08, FTG_ST19_1B1C, FTG_ST19_1C6C,
    FTG_ST03_2324, FTG_ST05_44B8, FTG_ST0E_6E78, FTG_ST14_130C, FTG_ST1A_067C,
    FTG_ST0D_4800, FTG_ST0D_ROWTAB, FTG_ST0B_23C0, FTG_ST0B_ROWTAB,
    FTG_ST05_6254, FTG_ST05_6528, FTG_31DCC,
    FTG_D4C0, FTG_ST0B_6550, FTG_ST0B_6E4C,
    FTG_E3F0, FTG_C230, FTG_C23C, FTG_A0A8, FTG_ST08_1508, FTG_ST08_159C, FTG_ST08_1604, FTG_ST08_1798, FTG_ST08_1858,
    FTG_DIST303CC, FTG_ST0B_6C90, FTG_ST0B_6F6C,
    FTG_ST05_25FBC, FTG_ST05_25FF8, FTG_ST05_267B0,
    FTG_ST1A_22BC8,
    FTG_ST15_02B8,
    FTG_ST1E_1E3C,
    FTG_SHL_8A6C, FTG_SHL_9010, FTG_SHL_91FC, FTG_SHL_8AB8, FTG_SHL_8D08,
    FTG_SHL04_8ADC, FTG_SHL04_8AE4, FTG_SHL04_89F8,
    FTG_37694, FTG_50C2C, FTG_SHL0B_8E64, FTG_SHL0B_8EF4,
    FTG_ST0E_ECB0, FTG_ST06_338C, FTG_ST06_33F8, FTG_ST06_6A8C, FTG_1D878, FTG_5D7C0,
    FTG_ST17_7AEC,
    FTG_ST17_A3A8,
    FTG_F9EC,
    FTG_MUL0,
    FTG_ROOT0,
    FTG_ATAN2,
    FTG_ROTX,
    FTG_ST09_600C,
    FTG_ST09_B084,
    FTG_ST09_9FA0,
    FTG_ST09_AA1C,
    FTG_ST09_D838,
    FTG_ST09_DB84,
    FTG_ST09_DAFC,
    FTG_302E4,
    FTG_ST09_F8E8,
    FTG_ST14_E594,
    FTG_ST14_91D8,
    FTG_ST1D_8808,
    FTG_ST14_3B10,
    FTG_ST14_80F4,
    FTG_ST14_8B70,
    FTG_ST14_B98C,
    FTG_ST14_BCD8,
    FTG_ST14_BC50,
    FTG_ST1D_3ACC,
    FTG_ST06_SCENE_INIT,
    FTG_ST06_SCENE_DISPATCH,
    FTG_ST06_SCENE_CAMERA,
    FTG_ST06_SCENE_FINISH,
    FTG_ST19_13A2C,
    FTG_ST19_15008,
    FTG_SQROOT0,
    FTG_ST13_B9F0,
    FTG_ST13_C46C,
    FTG_ST13_1043C,
    FTG_ST13_B82C,
    FTG_ST13_B7DC,
    FTG_ST13_B7EC,
    FTG_ST13_CAD4,
    FTG_31734,
    FTG_ST13_7640,
    FTG_JOINTED17,
    FTG_CD_CONTROL_ALIAS, FTG_CD_POSITION, FTG_CD_VOLUME,
    FTG_FRAME_BOOT,
    FTG_FRAME_INIT,
    FTG_FRAME_PADS,
    FTG_FRAME_STARTUP,
    FTG_FRAME_STEP12C80,
    FTG_FRAME_THREAD,
    FTG_FRAME_STEP17734,
    FTG_FRAME_STEP178FC,
    FTG_FRAME_STEP17B24,
    FTG_FRAME_STEP1A110,
    FTG_FRAME_CD_SUPERVISE,
    FTG_FRAME_STEP203A8,
    FTG_FRAME_STEP53B40,
    FTG_FRAME_STEP64060,
    FTG_FRAME_DRAW_SYNC,
    FTG_FRAME_RESET_GRAPH,
    FTG_FRAME_DISP_ENV,
    FTG_FRAME_DRAW_ENV,
    FTG_FRAME_DRAW_OT,
    FTG_FRAME_CLEAR_OT,
    FTG_FRAME_IDLE,

    FTG_ST1A_7110,
    FTG_ST0E_28BC,
    FTG_ST0E_1090,
    FTG_ST0E_B9D0,
    FTG_ST1A_CA38,
    FTG_ST1A_D4B4,
    FTG_ST0E_12F0,
    FTG_ST0E_1D6C,
    FTG_ST1A_FB10,
    FTG_ST1A_DA60,
    FTG_ST1A_DDAC,
    FTG_ST1A_DD24,
    FTG_ST07_OPTANIM,
    FTG_ST07_3080,
    FTG_ST07_2CCC,
    FTG_ST16_16B0,
    FTG_ST16_2190,
    FTG_ST16_1264,
    FTG_ST16_14A4,
    FTG_ST16_14CC,
    FTG_ST16_14F4,
    FTG_ST16_1CE8,
    FTG_ST16_1F34,
    FTG_ST16_1F5C,
    FTG_ST16_1F84,
    FTG_ST16_1FAC,
    FTG_ST16_1FD4,
    FTG_ST07_SCHED,
    FTG_ST07_SCHEDALT,
    FTG_ST07_RESETBS,
    FTG_ST07_STEPBS,

    FTG_ST17_5A0C, FTG_ST17_1990,

    FTG_ST17_7AA4,
    FTG_ST17_919C,
    FTG_ST17_91C4,
    FTG_ST17_91EC,
    FTG_ST17_84C4,
    FTG_ST17_84E4,
    FTG_ST17_8504,
    FTG_ST17_7EA8,
    FTG_ST17_7ED0,
    FTG_ST17_7EF8,
    FTG_ST17_832C,
    FTG_ST17_8354,
    FTG_ST17_837C,
    FTG_ST17_72E0,
    FTG_ST17_7308,
    FTG_ST17_7330,
    FTG_ST17_7478,
    FTG_ST17_7498,
    FTG_ST17_74B8,

    FTG_ST12_NEAR_STEP,

    FTG_ST14_F934,
    FTG_ST14_F900,
    FTG_ST14_F8E4,
    FTG_ST14_F8B8,
    FTG_ST14_F888_FORWARD,
    FTG_ST14_ED0C,
    FTG_ST14_EE98,
    FTG_ST14_EFF8,

    FTG_ST0D_283C,
    FTG_ST0D_2864,
    FTG_ST0D_3690,
    FTG_ST0D_36B8,
    FTG_ST09_7E54,
    FTG_ST0F_NEARSTEP,
    FTG_ST0D_288C,
    FTG_ST0D_390C,
    FTG_ST0D_3CB8,
    FTG_ST0D_3C90,

    FTG_ST09_3878,
    FTG_ST09_35DC,
    FTG_ST09_396C,

    FTG_ST05_20120,
    FTG_ST1C_NEAR_STEP,
    FTG_ST13_1B28,
    FTG_ST13_1BF8,
    FTG_ST13_1C4C,
    FTG_ST13_1C94,
    FTG_ST05_200DC,
    FTG_ST05_20268,
    FTG_ST05_20348,

    FTG_ST04_4CB8,
    FTG_ST04_55F0,
    FTG_ST0C_1E90,
    FTG_ST04_NEAR_STEP,
    FTG_ST05_NEAR_STEP,
    FTG_ST0A_NEAR_STEP,
    FTG_ST0C_NEAR_STEP,
    /* st0c_Stg_stage_start_step.c: the two st0c callees of the case-5 camera copy (ft_hook_st0c_camera) */
    FTG_ST0C_1968, FTG_ST0C_14BC,

    /* st06_St06_init_offset_waypoint_actor.c, st06_func_80117160.c: the per-frame updates their set-ups end with */
    FTG_ST06_201C, FTG_ST06_7290,
    /* st05_St05_init_offset_actor_b.c: the per-frame update its set-up ends with */
    FTG_ST05_7490,
    /* st05_St05_init_offset_actor.c, st05_St05_init_variant_actor.c, st05_Stg_hopper_init.c: the same-overlay routines their set-ups end with */
    FTG_ST05_BD0C, FTG_ST05_C37C, FTG_ST05_A9EC,
    /* st05_St05_step_message_37.c, st05_St05_step_message_35.c, st05_St05_step_timed_trial.c: the same-overlay helpers of the 8012xxxx machines */
    FTG_ST05_B8FC, FTG_ST05_B948, FTG_ST05_B788, FTG_ST05_BA14,

    FTG_ST0A_80101F80,
    FTG_ST10_80101510,
    FTG_ST11_801007CC,
    FTG_ST10_4EC4,
    FTG_ST11_NEAR_STEP,
    FTG_N
};

/* Pool_free_below_entry_area.c (the pools' clean-up): a recording hook of its own (not the generic one: other tests run these callees for real while ft_gen_hook is set) for the holders' reference clear and the five pool
 * releases; `kind` is one of the FTP_ numbers, `a` the argument (a record as the host pointer cast to intptr_t, Contact_clear_carry_links's address as given). NULL (every other test) calls the production function. */
typedef void FtPoolHook(int kind, long long a);
extern FtPoolHook *ft_hook_pool;
enum { FTP_REF = 1, FTP_187C, FTP_1930, FTP_18D8, FTP_1988, FTP_1A4C };

/* st1a's colour fades: capture all four signed channels and allow callee writes. */
typedef void FtFadeHook(s32 r, s32 g, s32 b, s32 near);
extern FtFadeHook *ft_hook_fade;
/* Only the st1a phase test replaces the CD-ready query. */
typedef s32 FtCdReady(void);
extern FtCdReady *ft_hook_cd_ready;

/* st05's Stg_step_animation_block (st05_Stg_step_animation_block.c): the sound-effect starter Model_rows_copy_with_delta and the effect-id lookup Math_pack_divmod_scaled (main), through a hook of their own (not the generic one: that one has three
 * arguments and Math_pack_divmod_scaled has four); `kind` is FTA_D320 or FTA_D404, a..d the arguments; the return value is Math_pack_divmod_scaled's (Model_rows_copy_with_delta's is ignored). NULL (every other test) calls the production function. */
typedef long long FtAnimHook(int kind, long long a, long long b, long long c, long long d);
extern FtAnimHook *ft_hook_anim;
enum { FTA_D320 = 1, FTA_D404 };

/* st05's Stg_landing_sequence_step (st05_Stg_landing_sequence_step.c): its callee St05_spawn_kind3_fx_at_four_points (C in the same overlay: a FUNCTEST_OVL_DOUBLES entry); the double in wraps.c records the call through this hook (`obj` the host pointer
 * of the record) and runs the production function without it. These are test doubles of pc_functest only; pc_game links none of it. */
typedef void FtObjCall(u8 *obj);
extern FtObjCall *ft_hook_st05_8011CF8C;

/* Actor_probe_target_direction (main, C: the probe of the player against a stage record's box, src/main/game_8002E3D0.c) as st05's St05_step_dash_to_point_face_player calls it (st05_St05_step_dash_to_point_face_player.c): a recording hook that also gives the result;
 * NULL (every other test) calls the production function. */
typedef s32 FtPlProbe(u8 *obj, u8 *pl, s16 *a, s32 *b);
extern FtPlProbe *ft_hook_Actor_probe_target_direction;

/* Sound_queue_command's production body, reached through `--wrap` (wraps.c compares it with the declaration in actorhelpers.h): a recording hook may forward to it */
void __real_Sound_queue_command(u16 arg0, s32 arg1, s32 arg2);

/* Offset_rotate_y (the turned offset vector; src/main/game_8002E3D0.c, FUNCTIONAL) as st03's Stg_player_in_front_box calls it (src/pc/functest/st03_Stg_player_in_front_box.c): its own recording hook with all five arguments
 * (`out` the host pointer of the caller's vector); NULL (every other test) calls the production function. A call inside its own translation unit (Actor_move_by_heading, Position_add_rotated_offset) is not reached. */
typedef s32 *FtTurnVec(s32 *out, s32 ang, s32 a2, s32 a3, s32 d);
extern FtTurnVec *ft_hook_Offset_rotate_y;
/* An observer around every call of Offset_rotate_y that reaches the wrapper (st03_Stg_player_in_front_box.c's real section; both NULL in every other test): `pre` runs at the callee's entry with the five
 * arguments by address (the observer may change them: the call is made with what it leaves, and it reads the state the callee sees: the sine table, the GTE, RAM), `post` after the callee returned
 * (to put back what `pre` changed). The recording hook, when set, still replaces the callee between the two. */
typedef void FtTurnObsPre(s32 **out, s32 *ang, s32 *a2, s32 *a3, s32 *d);
typedef void FtTurnObsPost(void);
extern FtTurnObsPre *ft_obs_pre_Offset_rotate_y;
extern FtTurnObsPost *ft_obs_post_Offset_rotate_y;

/* Model_split_quad (the 3 x 3 split of the model-block renderers, src/main/game_800203A8.c) lives in its callers' translation unit (a FUNCTEST_DOUBLES entry): the strong definition in wraps.c runs
 * the observers around the production body (`__real_Model_split_quad`); both pointers are NULL in every other test. It takes no argument: its inputs are the scratchpad, RAM and the GTE, which
 * `pre` (at the callee's entry) may log and change and `post` (after its return) may put back (src/pc/functest/Model_draw_entry_mode0.c). */
u32 Model_split_quad(void);
u32 __real_Model_split_quad(void);
typedef void FtSplitObs(void);
extern FtSplitObs *ft_obs_pre_Model_split_quad;
extern FtSplitObs *ft_obs_post_Model_split_quad;

/* Nearobj_append_single takes nine arguments, more than the generic hook: its own recording hook (st05_St05_step_phase_object_frame.c; NULL = the production function) */
typedef s32 FtEffect41BC(u8 *a, s32 b, s32 c, s32 d, s32 e, u8 *f, s32 g, s32 h, s32 i);
extern FtEffect41BC *ft_hook_Nearobj_append_single;
/* st06's final sub-record step; NULL forwards to the real overlay helper. */
typedef void FtSt06SubStep(void *rec, void *sub);
extern FtSt06SubStep *ft_hook_st06_Stg_step_model_row_halfword_script_pair_2A_40;
typedef void FtSt19SubStep(void *rec, void *sub, s32 mode);
extern FtSt19SubStep *ft_hook_st19_Stg_init_script_pair_cursor;
typedef void FtSt0eAngleTarget(StgRec *rec);
extern FtSt0eAngleTarget *ft_hook_st0e_Stg_leaper_pick_action;

/* Contact_test_object (src/main/game_800485E4.c, include/actorhit.h): its callees that pc_functest replaces by recording doubles (src/pc/functest/Contact_test_object.c; each hook is NULL in every
 * other test, so the wrapper calls the production function): the three asm helpers, Math_rotate_point_about_pivot (game_8002E3D0.c) and the library's RotMatrixYXZ. Math_round_fixed_to_s16 goes through the
 * generic hook (FTG_30150); Contact_read_part_positions (C now), Map_set_probe_vector and Pool_class_of_id run for real (the test reads the scratchpad words the first one writes). */
typedef s32 FtHitProbe(u32 target, u32 obj, s32 *vec, s32 flag, u32 mode);            /* Contact_probe_floor */
typedef void FtHitPre(u32 obj, u32 target, s32 *v1, s32 *v2, s32 *cur, s32 *sav);     /* Contact_carry_position */
typedef s32 FtHitMove(u32 obj, s32 *object_pos, s32 *cur, s32 *sav, s32 flag, u32 mode);      /* Contact_push_out */
typedef void FtRotYXZ(SVECTOR *r, MATRIX *m);                                         /* RotMatrixYXZ */
typedef void FtApplyRot(MATRIX *m, VECTOR *a, VECTOR *b);                             /* Math_rotate_point_about_pivot */
typedef void FtCut(s16 *box, u16 type);                                               /* Map_part_slope_height (Contact_probe_floor.c's test too) */
typedef MATRIX *FtRot(SVECTOR *r, MATRIX *m);                                         /* RotMatrix */
typedef VECTOR *FtApplyMatrix(MATRIX *m, SVECTOR *v, VECTOR *out);
extern FtApplyMatrix *ft_hook_ApplyMatrix;
typedef MATRIX *FtMulMatrix(MATRIX *a, MATRIX *b);
extern FtMulMatrix *ft_hook_MulMatrix;
extern FtMulMatrix *ft_hook_MulMatrix2;
extern FtCut *ft_hook_Map_part_slope_height;
extern FtRot *ft_hook_RotMatrix;
/* ScaleMatrix and RotMatrixY (src/pc/functest/support_Support_draw_weapon_list.c): own hooks, NULL (every other test, whatever generic hook is installed) = the library's routine */
typedef MATRIX *FtScaleMat(MATRIX *m, VECTOR *v);
typedef MATRIX *FtRotY(s32 r, MATRIX *m);
extern FtScaleMat *ft_hook_ScaleMatrix;
extern FtRotY *ft_hook_RotMatrixY;
/* st05_Stg_award_a_turn: inactive outside its fixture. */
extern FtRotY *ft_hook_RotMatrixZ;
extern FtHitProbe *ft_hook_Contact_probe_floor;
extern FtHitPre *ft_hook_Contact_carry_position;
extern FtHitMove *ft_hook_Contact_push_out;
/* Map_part_collide as Contact_push_out calls it (src/pc/functest/Contact_push_out.c; NULL in every other test: the production function) */
typedef s32 FtBdc8(s16 *box, u32 type, s32 res);
extern FtBdc8 *ft_hook_Map_part_collide;
extern FtRotYXZ *ft_hook_RotMatrixYXZ;
extern FtApplyRot *ft_hook_Math_rotate_point_about_pivot;

/* Actor_action_jump_land's callees (src/pc/functest/Actor_action_jump_land.c): an observer around every call of the five, in the test's two runs and nowhere else (both pointers NULL in every other test, so the
 * callee runs unchanged). `ft_obs_pre(fn, a)` runs before the call with the arguments in `a` (a pointer as the host pointer cast to long long, a value sign-extended or zero-extended per its
 * declared type; the observer may change them: the call is made with what it leaves) and `ft_obs_post(fn)` after the production function returned. Four of the callees live in the translation
 * unit of their caller (FUNCTEST_DOUBLES: the functest-only copy of game_8003BE40.c is compiled without inlining, its symbols weakened, the production bodies kept as `__real_<name>`) and
 * wraps.c defines the strong symbols; Sound_queue_command is reached by `--wrap`. A call made inside another observed call (Actor_stick_step's own fall) is observed too, the test tells the depth. */
enum { FTO_423A0 = 1, FTO_423C8, FTO_41DDC, FTO_E068, FTO_A008, FTO_42044, FTO_N };
typedef void FtObsPre(int fn, long long a[4]);
typedef void FtObsPost(int fn);
extern FtObsPre *ft_obs_pre;
extern FtObsPost *ft_obs_post;
extern int ft_skip_Actor_anim_request; /* nonzero: Actor_anim_request runs only the observers (Actor_turn_heading's and Actor_action_held_turn's tests) */
extern int ft_skip_Actor_turn_accel_from_input; /* nonzero: Actor_turn_accel_from_input runs only the observers (Actor_action_held_turn's test) */
/* Actor_turn_accel (src/main/game_8003BE40.c): when set, Actor_aim_turn_step's test replaces it by this function (the call's arguments in, the scripted result out); NULL in every other test */
typedef s32 FtStep(u8 *rec, s32 a1, s32 a2, s32 a3);
extern FtStep *ft_hook_Actor_turn_accel;

/* Player_start_hit_effect (src/main/game_8003545C.c, include/actorhelpers.h): its two asm helpers, the effect record allocation Pool_take_child_effect_slot and the animation lookup Nearobj_slot_take, as recording
 * doubles of src/pc/functest/Player_start_hit_effect.c (each hook is NULL in every other test, so the wrapper calls the production function). */
typedef u8 *FtFxAlloc(void);
typedef s32 FtFxLookup(u8 *fx, s32 addr);
extern FtFxAlloc *ft_hook_Pool_take_child_effect_slot;
extern FtFxLookup *ft_hook_Nearobj_slot_take;

/* Weapon_dispatch_normal (C since m7-userpath23): Actor_action_step's test replaces it by the effect-less stand-in the asm stub was; a NULL hook calls the production function */
typedef void FtSub42734(u8 *arg0);
extern FtSub42734 *ft_hook_Weapon_dispatch_normal;
/* Weapon_dispatch_special (C since m7-userpath29): the same stand-in for the other direct callee of Actor_action_step */
typedef void FtSub426F8(u8 *arg0);
extern FtSub426F8 *ft_hook_Weapon_dispatch_special;

/* Actor_action_aim_target (src/main/game_8003BE40.c, FUNCTIONAL; src/pc/functest/Actor_action_aim_target.c): its seven asm callees through ONE recording hook, `ft_hook_Actor_action_aim_target(fn, a, b, c, d)` (FTE_ number,
 * up to four arguments, a pointer as the host pointer cast to long long, a value sign-extended); the hook returns the callee's result (void callees: ignored). NULL (every other test) calls the
 * production function. */
typedef long long FtEecHook(int fn, long long a, long long b, long long c, long long d);
extern FtEecHook *ft_hook_Actor_action_aim_target;
enum { FTE_3F224 = 1, FTE_3F188, FTE_41EF4, FTE_42094, FTE_39630, FTE_31268, FTE_3129C };

/* Stage_choice_setup (src/main/game_8003B5B4.c, MATCHING since m7-q34type1, its functest dropped; the hook is NULL now, kept for a later test): its four asm callees through ONE recording hook, `ft_hook_Stage_choice_setup(fn, a, b, c, d, e)` (FTT_ number, up to five
 * arguments, a pointer as the host pointer cast to long long, a value sign-extended); the hook returns the callee's result (Stage_choice_get's answer; the others: ignored). NULL (every other test)
 * calls the production function. */
typedef long long FtTimerHook(int fn, long long a, long long b, long long c, long long d, long long e);
extern FtTimerHook *ft_hook_Stage_choice_setup;
enum { FTT_B360 = 1, FTT_B540, FTT_B8B0, FTT_BA58 };

/* Start_strip_digits_draw (the number drawer, asm in src/main/game_8005ECE0.c; include/gamehelpers.h) as Start_status_strip_draw's test replaces it (src/pc/functest/Start_status_strip_draw.c): a recording stand-in that takes
 * the primitive address and returns the one after the digits it "drew"; NULL (every other test) calls the production function. */
typedef u32 FtNumDraw(u32 prim, u32 xy, s32 value, s32 flags);
extern FtNumDraw *ft_hook_Start_strip_digits_draw;

/* Sound_mixer_step.c (the sound mixer): its thirteen library calls (the stubs of src/pc/psyq/libsnd.c and libcd.c, other objects than its own game_80017618.c,
 * so `ld --wrap` reaches them: FUNCTEST_FIXED_WRAPS), all through one recording hook, which replaces the stub while it is set; NULL outside that test.
 * The arguments as the callee receives them (16-bit ones sign-extended); CdMix gives its four bytes in a..d (the PS1 address of the record is ft_sndmix_atv). */
typedef void FtSndMix(int kind, s32 a, s32 b, s32 c, s32 d);
enum {
    FTS_MVOL = 1, FTS_SERIALVOL, FTS_CDMIX, FTS_MONO, FTS_STEREO, FTS_70634, FTS_70694, FTS_70974, FTS_RESERVED, FTS_RVTYPE, FTS_RVON, FTS_RVDEPTH, FTS_RVOL,
    FTS_70114, FTS_SNDPLAY /* Sound_stop_used_slots's two slot calls (Sound_stop_used_slots.c) */
};
extern FtSndMix *ft_hook_sndmix;
extern u32 ft_sndmix_atv;

/* Cd_state_read_chunks.c (the loader's chunk dispatcher): its own recording hook, NULL in every other test, for the four CD routines and Sound_stop_used_slots (C in its unit:
 * FUNCTEST_DOUBLES entries, strong definitions in wraps.c) and the five library calls (FUNCTEST_FIXED_WRAPS); `kind` is an FTL_ number, pointers come as host
 * addresses (FTG_ARG) */
enum { FTL_PAUSE = 1, FTL_MODE, FTL_OPEN, FTL_FINISH, FTL_B33C, FTL_LOADIMAGE, FTL_VABCLOSE, FTL_VABOPEN, FTL_VABTRANS, FTL_VABDONE };
extern FtGenHook *ft_hook_ldr;
void Cd_pause_drive(void);
void Cd_set_mode(u8 mode);
void Cd_ring_read_start(s32 file);
void Cd_request_finish(void);

/* The near-object pair appender, recorded by shl_0d_Shl_append_beam_segments. */
typedef s32 FtEffect430C(u8 *, s32, u8 *, s32, s32, s32, s32, u8 *, s32, s32, s32);
extern FtEffect430C *ft_hook_Nearobj_append_pair;

extern s32 (*ft_hook_terrain_probe)(s16 *);


/* Effect_scale_start: observe the four-argument spray call; NULL runs production. */
typedef void FtSpray(void *pos, u32 count, u32 odds, u32 row);
extern FtSpray *ft_hook_StgFx_spray;

/* st1a segment-registration test: the complete eleven-argument call. */
typedef s32 FtNearPair(u8 *, s32, u8 *, s32, s32, s32, s32, u8 *, s32, s32, s32);
extern FtNearPair *ft_hook_near_pair;
/* st1a matrix-follow handler: preserve pointer returns on a 64-bit host. */
typedef SVECTOR *FtApplySV(MATRIX *, SVECTOR *, SVECTOR *);
typedef u8 *FtObjectLookup(s32);
extern FtApplySV *ft_hook_ApplyMatrixSV;
/* Nearobj_lookup_id */
extern FtObjectLookup *ft_hook_Nearobj_lookup_id;
/* st0a heading family: one hook for each overlay's actor-step callee. */
struct StgRec;
typedef void FtStage34Step(struct StgRec *);
extern FtStage34Step *ft_hook_stage34_step;

/* st0e marker initialization/reset: map entry lookup, cross-object call. */
typedef s32 FtMapValue(s32, s16 *);
extern FtMapValue *ft_hook_Map_tile_in_stage_rect;

typedef MATRIX *FtTransposeMatrix(MATRIX *, MATRIX *);
typedef VECTOR *FtApplyMatrixLV(MATRIX *, VECTOR *, VECTOR *);
extern FtTransposeMatrix *ft_hook_TransposeMatrix;
extern FtApplyMatrixLV *ft_hook_ApplyMatrixLV;
/* st05 route-step selectors: exact s16 production return, forwarding when idle. */
typedef s16 FtSt05Direction(StgRec *);
extern FtSt05Direction *ft_hook_st05_direction, *ft_hook_st05_alternate;

extern int ft_st0c_walker_wrap;
extern int ft_famport2_actor_wrap;
/* stagefix1 fixtures: private same-overlay call boundary, NULL elsewhere. */
extern FtGenHook *ft_hook_stagefix1;
enum { FT_STAGEFIX_SPEED = 6101, FT_STAGEFIX_EBC, FT_STAGEFIX_ECC,
       FT_STAGEFIX_ROLL_STEP, FT_STAGEFIX_REGISTER };

extern FtGenHook *ft_hook_st06_Stg_step_actor_motion_snapshot;
extern FtGenHook *ft_hook_st00_St00_set_matrix_at_slot0_actor_midpoint;
extern FtGenHook *ft_hook_st00_Stg_breakable_tip_over;

enum { FTG_ST0B_3BC8 = 45304 };

enum { FTG_ST0B_2D90 = 41664 };

enum { FTG_ST0B_4404 = 47412 };

enum { FTG_ST0B_33C8 = 43256 };

enum { FTG_ST0B_2DD8 = 41736 };

enum { FTG_ST0B_3410 = 43328 };

enum { FTG_ST0B_3C10 = 45376 };

enum { FTG_ST0B_444C = 47484 };

enum { FTG_ST0B_CD90 = 82624 };

enum { FTG_ST0B_B8D4 = 77316 };

enum { FTG_ST0B_48FC = 48684 };

enum { FTG_ST19_7DD4 = 62212 };

enum { FTG_ST19_4668 = 120100, FTG_ST19_4690 = 120101, FTG_ST19_41B8 = 120102, FTG_ST19_46B8 = 120103,
       FTG_ST19_6060 = 120104, FTG_ST19_6038 = 120105, FTG_ST19_5888 = 120106, FTG_ST19_6088 = 120107 };

enum { FTG_SOLSW100_F9EC = 67500 };
extern int ft_solsw100_entry_wrap;

extern FtAlloc *ft_hook_Pool_take_classE0_object;

extern FtGenHook *ft_hook_st14_B840;

extern FtGenHook *ft_hook_st06_St06_cutscene_stage_step;

extern FtGenHook *ft_hook_solsw105;

/* Optional CdReadyCallback recorder (defined in Cd_supervise.c): when set and that test is not running, the wrap hands it the callback and returns NULL. */
typedef void FtCdReadyHook(void (*cb)(u8 intr, u8 *result));
extern FtCdReadyHook *ft_hook_cdready;

/* Optional number-formatter recorder (defined in Debug_text_append.c): when set, the Debug_text_format_number double hands it its four arguments and returns its result. */
typedef s32 FtNumFmtHook(u32 flags, u32 value, u32 buf, s32 width);
extern FtNumFmtHook *ft_hook_numfmt;

/* Optional word-wide sound-ID recorder; NULL preserves the legacy hook. */
typedef void FtSoundWord(s32 id, void *pos);
extern FtSoundWord *ft_hook_Sound_queue_command_at_word;

extern int ft_solsw109_wrap;

enum { FTG_SOLSW109_ST1A_9114 = 71004 };

enum { FTG_SOLSW109_SHL_BURST = 71002 };

enum { FTG_SOLSW109_SHL_REGISTER = 71003 };


enum { FTG_SOLSW109_ST19_NEAR = 71001 };

enum {
    FTG_ST06_D4_DEA8 = 112001,
    FTG_ST06_D4_DC0C,
    FTG_ST06_D4_DF9C
};
extern FtGenHook *ft_hook_st06_d4;

enum {
    FTG_ST00_FM3_INTEG = 113001,
    FTG_ST00_FM3_FDD4,
    FTG_ST00_FM3_0164
};
extern FtGenHook *ft_hook_st00_fm3;
/* m7-fakematch4: the 628 B / 660 B families' three same-overlay callees in st05, st0a, st0b and st14 (one private hook: one overlay per test) */
enum { FTG_FM4_INTEG = 113201, FTG_FM4_FDD4, FTG_FM4_0164 };
extern FtGenHook *ft_hook_fm4;
enum { FTG_ST09_A9D0 = 113101, FTG_ST1A_D468 = 113102 }; /* m7-fakematch3: the F270 copies */
enum { FTG_ST13_C420 = 113111, FTG_ST0E_1D20, FTG_ST14_8B24 }; /* m7-d16sweep5: the F270 copies' first answer callee */

enum { FTG_ST17_A364 = 68117 };

enum { FTG_ST17_B7A4 = 68118, FTG_5D4E8 };
extern int ft_st17_timer_wrap;

enum { FTG_ST03_NEAR_STEP = 68120 };

enum { FTG_ST06_NEAR_STEP = 68121 };

enum { FTG_ST06_8520 = 68122 };

enum { FTG_ST08_NEAR_STEP = 119001 };

enum { FTG_ST1B_93EC = 120003 };

enum { FTG_ST05_B680 = 120004 };

enum { FTG_ST05_B544 = 120005 };

extern int ft_solsw122_wrap;

enum { FTG_SOLSW122_NEAR_STEP = 72201 };

enum { FTG_SOLSW122_2918 = 72202 };

/* m7-ftcov1d2: typed overlay call boundaries, enabled only by its fixtures. */
extern int ft_st1a_ftcov1d2_wrap;
enum { FTG_ST1A_11BF0 = 7201, FTG_ST1A_11C18, FTG_ST1A_124D0,
       FTG_ST1A_130A8, FTG_ST1A_190C4, FTG_ST1A_190EC };

/* m7-ftcov1n: inactive hooks forward to the real st17 helpers. */
extern FtGenHook *ft_hook_st17_ftcov1n;
enum { FTG_ST17_971C = 57001, FTG_ST17_9744, FTG_ST17_976C,
       FTG_ST17_98B4, FTG_ST17_98D4, FTG_ST17_98F4,
       FTG_ST17_6E94, FTG_ST17_6EBC, FTG_ST17_6EE4,
       FTG_ST17_ROW, FTG_ST17_EBC0 };
typedef void FtSt17Brightness(StgRec *, u8 *, s32, s32);
extern FtSt17Brightness *ft_hook_st17_brightness;
/* m7-ftcov1k: exact-signature callees of the st1a initializers. */
extern int ft_st1a_ftcov1k_wrap;
enum { FTG_K_14610 = 8110, FTG_K_19714, FTG_K_33500, FTG_K_177CC };

/* st17 pool B recording boundaries. */
enum { FTG_53158 = 99102 };
extern int ft_st17_ftcov1o_wrap;

typedef s32 FtEntryBox(StgRec *, u8 *);
extern FtEntryBox *ft_hook_st00_entry_box;

/* st00 child-step same-overlay callee; NULL delegates to production. */
typedef s32 FtChildHit(StgRec *);
extern FtChildHit *ft_hook_st00_Stg_child_take_hit;
extern FtChildHit *ft_hook_st09_Stg_child_take_hit;

/* pcbounds5: st06 area spawn handlers. */
enum { FTG_PCBOUNDS5_SPAWN = 680501, FTG_PCBOUNDS5_MAP, FTG_PCBOUNDS5_SLOT };
extern FtGenHook *ft_hook_pcbounds5;

/* Stg_slot_emitter_spiral_step's same-overlay draw in st0b and st0d (stg_slot_emitter_spiral_step.c): FUNCTEST_OVL_DOUBLES entries, through the generic hook
 * (the record, the angle, the signed step); a NULL hook runs the production draw */
enum { FTG_ST0B_SPIRAL_DRAW = 99211, FTG_ST0D_SPIRAL_DRAW = 99212 };

/* St05_step_attack_actor_shadow's test (st05_St05_step_attack_actor_shadow.c): its same-overlay effect St05_append_attack_near_objects (a FUNCTEST_OVL_DOUBLES
 * entry, FTG_DR through the generic hook) and the shadow queue, whose wrapper is in st02_St02_step_tumbling_arc_fx.c: while that test is inactive this hook,
 * when set, takes the call (NULL: the production function) */
enum { FTG_ST05_APPEND_ATTACK_NEAR = 99213, FTG_ST06_APPEND_NEAR_B = 99214 };
typedef void FtShadowGround(void *pos, s32 flags, s32 divisor, s32 low);
extern FtShadowGround *ft_hook_shadow_ground;

#endif

extern int ft_st09_d6ec_wrap;

extern int ft_st09_e94c_wrap;

extern int ft_stage_event_wrap;

extern int ft_st0e_init_wrap;

extern int ft_stage_sixmode_wrap;

extern int ft_st1a_damage_step_wrap;

extern int ft_st1a_motion_wrap;

/* Initializer fixtures: observe all five HUD row arguments. */
typedef void FtHudTake(u8 *, s32, s32, s32, s32);
extern FtHudTake *ft_hook_Hud_row_take;

/* Camera_build_eye.c: its two camera calls (FUNCTEST_FIXED_WRAPS, game_80037534.c) */
typedef void FtCamOrbit(s32 *vec, s32 dist, s32 yaw, s32 pitch);
typedef void FtCamLook(s32 *eye, s32 *target);
extern FtCamOrbit *ft_hook_Camera_set_orbit_view;
extern FtCamLook *ft_hook_Camera_aim_scene_at_point;

/* Nullable same-overlay distance hook; NULL delegates to production. */
typedef u32 FtStgDistance(StgPos *, StgPos *);
extern FtStgDistance *ft_hook_Stg_distance_3s16;

extern FtNone *ft_hook_st08_entry_tail;

extern FtNone *ft_hook_st19_entry_tail;

extern FtNone *ft_hook_st1b_entry_tail;

extern FtNone *ft_hook_Moji_format_clear_time;

/* ftcover3: NULL outside the variant fixture. */
typedef void FtSt13Ground(StgRec *);
extern FtSt13Ground *ft_hook_st13_ground_follow;
