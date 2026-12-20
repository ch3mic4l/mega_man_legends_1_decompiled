#include "poseangles.h"
/* The `--wrap` entry points of pc_functest and their hooks (wraps.h). */
#include "functest.h"
#include "wraps.h"
#include "pcbounds5_hooks.h"
#include "bearing.h"
#include "stgmove.h"
#include "actorhit.h"
#include "ovl/stgrec.h"
#include "stgqueue.h"
#include "stgturn.h"
#include "stgmodel.h"
#include "actorhelpers.h"
#include "cdqueue.h"
#include "gamehelpers.h"
#include "startscr.h"
#include "sndseq.h"
#include "movecheck.h"
#include "nearobj.h"
#include "mojislot.h"
#include "support.h"
#include "ovl/st05obj.h"
#include "ovl/shlrec.h"
#include "ovl/st19ent.h"
#include "ovl/st19_rec14.h"
#include "ovl/st19_scriptcur.h"
#include "ovl/st08_subhit.h"
#include "scene.h"
#include "islandmap.h"
#include "hud.h"
#include "cornerrec.h"
#include "ps1ptr.h"
#include "psyq/libcd.h"
#include "psyq/libgpu.h"
#include "psyq/libsnd.h"

#include <stdint.h>

FtMoveProbe *ft_hook_Map_probe_move_blocked;
FtObjProbe *ft_hook_Actor_probe_player_direction;
FtSteer *ft_hook_Math_steer_direction;
FtHitFx *ft_hook_Player_start_hit_effect;
FtFx47228 *ft_hook_Stage_pickup_drop_row;
void (*ft_hook_Effect_scale_spray_init)(u8 *rec);
void __real_Effect_scale_spray_init(u8 *rec);
void Effect_scale_spray_init(u8 *rec) {
    if (ft_hook_Effect_scale_spray_init) ft_hook_Effect_scale_spray_init(rec);
    else __real_Effect_scale_spray_init(rec);
}
FtCamAim *ft_hook_Camera_build_orbit_matrix;
FtSceneSetup *ft_hook_Scene_view_draw;
FtMapCull *ft_hook_Map_cell_cull;
FtMapQuad *ft_hook_Map_scan_columns;
FtMapQuad *ft_hook_Map_scan_rows;
FtMapDrain *ft_hook_Map_draw_queued_tiles;

s32 __real_Map_probe_move_blocked(u8 *pos, u8 *pos2, s32 *vec, u32 arg3);
s32 __real_Actor_probe_player_direction(u8 *obj, u8 *pl, SVECTOR *a, VECTOR *b, s32 c);
SVECTOR *__real_Math_steer_direction(SVECTOR *out, SVECTOR *dir, SVECTOR *cur, s32 a, s32 b);
void __real_Player_start_hit_effect(SVECTOR *vec, s32 found, u8 *rec, s32 index, s32 side);
void __real_Stage_pickup_drop_row(void *rec, void *pos, s32 arg);
void __real_Camera_build_orbit_matrix(s32 *vec, s32 a1, s32 a2, s32 a3);

void __real_Scene_view_draw(s32 *vec, s32 a1, s32 a2, s32 a3);

void __wrap_Scene_view_draw(s32 *vec, s32 a1, s32 a2, s32 a3) {
    if (ft_hook_Scene_view_draw != NULL) {
        ft_hook_Scene_view_draw(vec, a1, a2, a3);
    } else {
        __real_Scene_view_draw(vec, a1, a2, a3);
    }
}

/* a FUNCTEST_DOUBLES double (its callers Scene_view_draw and Camera_scene_step are in another object and in its own) */
void Camera_build_orbit_matrix(s32 *vec, s32 a1, s32 a2, s32 a3) {
    if (ft_hook_Camera_build_orbit_matrix != NULL) {
        ft_hook_Camera_build_orbit_matrix(vec, a1, a2, a3);
    } else {
        __real_Camera_build_orbit_matrix(vec, a1, a2, a3);
    }
}

/* the map walk's callees (game_800203A8.c; declared there only): FUNCTEST_DOUBLES with the production types */
void Map_cell_cull(s32 x, s32 y, s32 tile, SVECTOR *pos);
void Map_scan_columns(s32 x0, s32 x1, s32 y0, s32 y1);
void Map_scan_rows(s32 x0, s32 x1, s32 y0, s32 y1);
void Map_draw_queued_tiles(void);
void __real_Map_cell_cull(s32 x, s32 y, s32 tile, SVECTOR *pos);
void __real_Map_scan_columns(s32 x0, s32 x1, s32 y0, s32 y1);
void __real_Map_scan_rows(s32 x0, s32 x1, s32 y0, s32 y1);
void __real_Map_draw_queued_tiles(void);

void Map_cell_cull(s32 x, s32 y, s32 tile, SVECTOR *pos) {
    if (ft_hook_Map_cell_cull != NULL) {
        ft_hook_Map_cell_cull(x, y, tile, pos);
    } else {
        __real_Map_cell_cull(x, y, tile, pos);
    }
}

void Map_scan_columns(s32 x0, s32 x1, s32 y0, s32 y1) {
    if (ft_hook_Map_scan_columns != NULL) {
        ft_hook_Map_scan_columns(x0, x1, y0, y1);
    } else {
        __real_Map_scan_columns(x0, x1, y0, y1);
    }
}

void Map_scan_rows(s32 x0, s32 x1, s32 y0, s32 y1) {
    if (ft_hook_Map_scan_rows != NULL) {
        ft_hook_Map_scan_rows(x0, x1, y0, y1);
    } else {
        __real_Map_scan_rows(x0, x1, y0, y1);
    }
}

void Map_draw_queued_tiles(void) {
    if (ft_hook_Map_draw_queued_tiles != NULL) {
        ft_hook_Map_draw_queued_tiles();
    } else {
        __real_Map_draw_queued_tiles();
    }
}

/* the wrapper has the production type (movecheck.h); the recording hook keeps its own (SVECTOR) interface, the arguments are converted at the hook boundary */
s32 __wrap_Map_probe_move_blocked(u8 *pos, u8 *pos2, s32 *vec, u32 arg3) {
    return ft_hook_Map_probe_move_blocked != NULL ? ft_hook_Map_probe_move_blocked((SVECTOR *)pos, (SVECTOR *)pos2, (u8 *)vec, arg3) : __real_Map_probe_move_blocked(pos, pos2, vec, arg3);
}

s32 __wrap_Actor_probe_player_direction(u8 *obj, u8 *pl, SVECTOR *a, VECTOR *b, s32 c) {
    return ft_hook_Actor_probe_player_direction != NULL ? ft_hook_Actor_probe_player_direction(obj, pl, a, b, c) : __real_Actor_probe_player_direction(obj, pl, a, b, c);
}

/* Math_steer_direction is a test double (a FUNCTEST_DOUBLES entry; its callers are in game_800358F0.c and game_800426F8.c: the functest-only copy of actor_anim.c has the symbol weakened and the production
 * function kept as __real_Math_steer_direction), so this strong definition is what every caller reaches: the hook when a test sets one, else the production function */
SVECTOR *Math_steer_direction(SVECTOR *out, SVECTOR *dir, SVECTOR *cur, s32 a, s32 b) {
    if (ft_hook_Math_steer_direction != NULL) {
        ft_hook_Math_steer_direction(out, dir, cur, a, b);
        return out;
    }
    return __real_Math_steer_direction(out, dir, cur, a, b);
}

/* Player_start_hit_effect is also in its caller Nearobj_pick_screen_centre's translation unit (a FUNCTEST_DOUBLES entry): the recording stand-in of that test when it sets the hook, else the production function
 * (the equivalence test of src/pc/functest/Player_start_hit_effect.c) */
void Player_start_hit_effect(SVECTOR *vec, s32 found, u8 *rec, s32 index, s32 side) {
    if (ft_hook_Player_start_hit_effect != NULL) {
        ft_hook_Player_start_hit_effect(vec, found, rec, index, side);
        return;
    }
    __real_Player_start_hit_effect(vec, found, rec, index, side);
}

/* FUNCTEST_DOUBLES builds a separate copy of Bearing_between_svec in game_8002E3D0.c. This strong definition takes its place in pc_functest. */
FtBearing *ft_hook_Bearing_between_svec;
s32 __real_Bearing_between_svec(SVECTOR *a, SVECTOR *b);

s32 Bearing_between_svec(SVECTOR *a, SVECTOR *b) {
    return ft_hook_Bearing_between_svec != NULL ? ft_hook_Bearing_between_svec(a, b) : __real_Bearing_between_svec(a, b);
}

/* Bearing_between_vec is in the same unit (FUNCTEST_DOUBLES): the same arrangement for Bearing_in_opposed_windows_vec's test */
FtBearingW *ft_hook_Bearing_between_vec;
s32 __real_Bearing_between_vec(VECTOR *a, VECTOR *b);

s32 Bearing_between_vec(VECTOR *a, VECTOR *b) {
    return ft_hook_Bearing_between_vec != NULL ? ft_hook_Bearing_between_vec(a, b) : __real_Bearing_between_vec(a, b);
}

void __wrap_Stage_pickup_drop_row(void *rec, void *pos, s32 arg) {
    if (ft_hook_Stage_pickup_drop_row != NULL) {
        ft_hook_Stage_pickup_drop_row(rec, pos, arg);
    } else {
        __real_Stage_pickup_drop_row(rec, pos, arg);
    }
}

/* the callees of st05's Stg_entry_setup (and, through St05_apply_chapter_lock_rows, Scene_apply_area_lock_rows and Stg_bind_window_node_to_tile): same rule, a NULL hook calls the production function */
FtFlagQuery *ft_hook_Sce_flag_test;
FtSupportLookup *ft_hook_Table_lookup_entry_support;
void __real_Table_lookup_entry_support(void *rec, void *key);
void __wrap_Table_lookup_entry_support(void *rec, void *key) {
    if (ft_hook_Table_lookup_entry_support) ft_hook_Table_lookup_entry_support(rec, key);
    else __real_Table_lookup_entry_support(rec, key);
}
_Static_assert(FT_SAME_TYPE(__wrap_Table_lookup_entry_support, Table_lookup_entry_support), "weapon lookup prototype");
FtNone *ft_hook_st0c_entry_tail;
void __real_st0c__Stg_entry_finish_tracking_and_flags(void);
void st0c__Stg_entry_finish_tracking_and_flags(void) {
    if (ft_hook_st0c_entry_tail) {
        ft_hook_st0c_entry_tail();
    } else {
        __real_st0c__Stg_entry_finish_tracking_and_flags();
    }
}
FtStore54 *ft_hook_Backdrop_load_layers;
FtCell *ft_hook_Map_cell_tile;
FtSwap *ft_hook_Stage_idx_swap_node;
FtSpawn *ft_hook_Stage_spawn_entry_list;
FtEnv *ft_hook_Scene_apply_environment;
FtMode *ft_hook_Map_overlay_select_stage_row;
FtRow *ft_hook_Scene_apply_area_lock_rows;
FtNone *ft_hook_st05__Stg_bind_window_node_to_tile;

s32 __real_Sce_flag_test(u32 n);
void __real_Backdrop_load_layers(u32 *tab);
s32 __real_Map_cell_tile(s16 *p);
s32 __real_Stage_idx_swap_node(s32 slot, s32 key);
void __real_Stage_spawn_entry_list(u8 *list, s32 place);
void __real_Scene_apply_environment(u8 *src, u8 *p);
void __real_Map_overlay_select_stage_row(s32 arg);
void __real_Scene_apply_area_lock_rows(u8 *a, u8 *b);
void __real_st05__Stg_bind_window_node_to_tile(void);

s32 __wrap_Sce_flag_test(u32 n) {
    return ft_hook_Sce_flag_test != NULL ? ft_hook_Sce_flag_test(n) : __real_Sce_flag_test(n);
}

void __wrap_Backdrop_load_layers(u32 *tab) {
    if (ft_hook_Backdrop_load_layers != NULL) {
        ft_hook_Backdrop_load_layers(tab);
    } else {
        __real_Backdrop_load_layers(tab);
    }
}

s32 __wrap_Map_cell_tile(s16 *p) {
    return ft_hook_Map_cell_tile != NULL ? ft_hook_Map_cell_tile(p) : __real_Map_cell_tile(p);
}

s32 __wrap_Stage_idx_swap_node(s32 slot, s32 key) {
    return ft_hook_Stage_idx_swap_node != NULL ? ft_hook_Stage_idx_swap_node(slot, key) : __real_Stage_idx_swap_node(slot, key);
}

void __wrap_Stage_spawn_entry_list(u8 *list, s32 place) {
    if (ft_hook_Stage_spawn_entry_list != NULL) {
        ft_hook_Stage_spawn_entry_list(list, place);
    } else {
        __real_Stage_spawn_entry_list(list, place);
    }
}

void __wrap_Scene_apply_environment(u8 *src, u8 *p) {
    if (ft_hook_Scene_apply_environment != NULL) {
        ft_hook_Scene_apply_environment(src, p);
    } else {
        __real_Scene_apply_environment(src, p);
    }
}

void __wrap_Map_overlay_select_stage_row(s32 arg) {
    if (ft_hook_Map_overlay_select_stage_row != NULL) {
        ft_hook_Map_overlay_select_stage_row(arg);
    } else {
        __real_Map_overlay_select_stage_row(arg);
    }
}

void __wrap_Scene_apply_area_lock_rows(u8 *a, u8 *b) {
    if (ft_hook_Scene_apply_area_lock_rows != NULL) {
        ft_hook_Scene_apply_area_lock_rows(a, b);
    } else {
        __real_Scene_apply_area_lock_rows(a, b);
    }
}

/* C since the swarm's wave 6c, called by St05_apply_chapter_lock_rows in its own overlay: no --wrap reaches it (FUNCTEST_OVL_DOUBLES); the strong definition replaces the weakened original */
void st05__Stg_bind_window_node_to_tile(void) {
    if (ft_hook_st05__Stg_bind_window_node_to_tile != NULL) {
        ft_hook_st05__Stg_bind_window_node_to_tile();
    } else {
        __real_st05__Stg_bind_window_node_to_tile();
    }
}

/* the HED lookup: the strong definition over the weakened one of the functest-only copy of game_80037534.c (tools/pc/configure_pc.py, FUNCTEST_DOUBLES); NULL hook = the production body */
FtLookup *ft_hook_Stage_hed_find_node;

s32 Stage_hed_find_node(s32 key) {
    return ft_hook_Stage_hed_find_node != NULL ? ft_hook_Stage_hed_find_node(key) : ft_real_Stage_hed_find_node(key);
}

/* the callees of Stg_step_title_continue (st05_Stg_step_title_continue.c): one generic hook, a NULL hook calls the production function */
FtGenHook *ft_gen_hook;

#define FTG_ARG(x) ((long long)(intptr_t)(x))

/* the callees of st00's Stg_actor_back_off_and_fire: same rule, a NULL hook calls the production function (Pool_take_class60_actor: the actor allocation inside the real Stg_actor_spawn_shot (was func_80104078)) */
FtMove *ft_hook_Actor_move_by_heading;
FtPosMove *ft_hook_Position_add_rotated_offset;
FtProbeRec *ft_hook_Contact_move_actor;
FtProbeRec *ft_hook_Record_height_probe;
FtProbeRec *ft_hook_Contact_probe_actor;
FtSound *ft_hook_Sound_queue_command_at;
FtHeight *ft_hook_Map_probe_floor;
FtAlloc *ft_hook_Pool_take_class60_actor;
FtLaunchAim *ft_hook_Math_aim_at_target_with_lead;
void Math_aim_at_target_with_lead(u8 *, PL_WORK *, s32, s32, s32);
void __real_Math_aim_at_target_with_lead(u8 *, PL_WORK *, s32, s32, s32);
_Static_assert(FT_SAME_TYPE(__real_Math_aim_at_target_with_lead, Math_aim_at_target_with_lead), "aim real signature");
void __wrap_Math_aim_at_target_with_lead(u8 *obj, PL_WORK *pl, s32 speed, s32 cap, s32 gravity) {
    if (ft_hook_Math_aim_at_target_with_lead) ft_hook_Math_aim_at_target_with_lead(obj, pl, speed, cap, gravity);
    else __real_Math_aim_at_target_with_lead(obj, pl, speed, cap, gravity);
}
_Static_assert(FT_SAME_TYPE(__wrap_Math_aim_at_target_with_lead, Math_aim_at_target_with_lead), "aim wrapper signature");
FtPlSort *ft_hook_Buster_sort_parts_by_stat4;
FtPlSort *ft_hook_Buster_sort_parts_by_stat1;
FtPlSort *ft_hook_Buster_sort_parts_by_stat2;
FtPlSort *ft_hook_Buster_sort_parts_by_stat3;

void __real_Actor_move_by_heading(u8 *rec, s32 a, s32 b, s32 c);
void __real_Position_add_rotated_offset(s16 *pos, s32 *fix, s32 ang, s32 a, s32 b, s32 c);
s32 __real_Contact_move_actor(u8 *rec);
s32 __real_Record_height_probe(u8 *rec);
s32 __real_Contact_probe_actor(u8 *rec);
s32 __real_Map_probe_floor(u8 *pos, s32 *vec, s32 arg2, u32 arg3);
s32 __real_Sound_queue_command_at(s32 id, StgPos *pos);
u8 *__real_Pool_take_class60_actor(void);

void __wrap_Actor_move_by_heading(u8 *rec, s32 a, s32 b, s32 c) {
    if (ft_hook_Actor_move_by_heading != NULL) {
        ft_hook_Actor_move_by_heading(rec, a, b, c);
    } else {
        __real_Actor_move_by_heading(rec, a, b, c);
    }
}

void __wrap_Position_add_rotated_offset(s16 *pos, s32 *fix, s32 ang, s32 a, s32 b, s32 c) {
    if (ft_hook_Position_add_rotated_offset != NULL) {
        ft_hook_Position_add_rotated_offset(pos, fix, ang, a, b, c);
    } else {
        __real_Position_add_rotated_offset(pos, fix, ang, a, b, c);
    }
}

/* st00 Stg_anim_palette16_step's image copy (st00_Stg_anim_palette16_step.c): the hook records the call and may forward to __real_Memory_copy_blocks32 */
FtBlockCopy *ft_hook_Memory_copy_blocks32;
void __real_Memory_copy_blocks32(void *src, void *dst, s32 blocks);
void __wrap_Memory_copy_blocks32(void *src, void *dst, s32 blocks) {
    if (ft_hook_Memory_copy_blocks32 != NULL) {
        ft_hook_Memory_copy_blocks32(src, dst, blocks);
    } else {
        __real_Memory_copy_blocks32(src, dst, blocks);
    }
}

/* Contact_move_actor and Record_height_probe have two kinds of test double: their own hook (st00_Stg_actor_back_off_and_fire.c) and the generic one (st05_St05_step_phase_object_frame.c); one wrapper each,
 * the own hook first, then the generic hook, else the production function */
s32 __wrap_Contact_move_actor(u8 *rec) {
    if (ft_hook_Contact_move_actor != NULL) {
        return ft_hook_Contact_move_actor(rec);
    }
    return ft_gen_hook != NULL ? (s32)ft_gen_hook(FTG_B414, FTG_ARG(rec), 0, 0) : __real_Contact_move_actor(rec);
}

s32 __wrap_Record_height_probe(u8 *rec) {
    if (ft_hook_Record_height_probe != NULL) {
        return ft_hook_Record_height_probe(rec);
    }
    return ft_gen_hook != NULL ? (s32)ft_gen_hook(FTG_8E6C, FTG_ARG(rec), 0, 0) : __real_Record_height_probe(rec);
}

s32 __wrap_Map_probe_floor(u8 *pos, s32 *vec, s32 arg2, u32 arg3) {
    return ft_hook_Map_probe_floor != NULL ? ft_hook_Map_probe_floor(pos, vec, arg2, arg3) : __real_Map_probe_floor(pos, vec, arg2, arg3);
}

s32 __wrap_Sound_queue_command_at(s32 id, StgPos *pos) {
    if (ft_hook_Sound_queue_command_at_word != NULL) { ft_hook_Sound_queue_command_at_word(id, pos); return 0; }
    if (ft_hook_Sound_queue_command_at != NULL) {
        ft_hook_Sound_queue_command_at(id, pos);
        return 0;
    }
    __real_Sound_queue_command_at(id, pos);
    return 0;
}

/* the callees of st00's Stg_actor_charge_at_player: same rule */
FtTurn *ft_hook_Bearing_step_yaw;
FtFree *ft_hook_Pool_defer_class20_free;
FtFree *ft_hook_Pool_defer_classC0_free;
void __real_Pool_defer_classC0_free(u8 *rec);
void __wrap_Pool_defer_classC0_free(u8 *rec) {
    if (ft_hook_Pool_defer_classC0_free != NULL) ft_hook_Pool_defer_classC0_free(rec);
    else __real_Pool_defer_classC0_free(rec);
}

s32 __real_Bearing_step_yaw(SVECTOR *a, SVECTOR *b, s16 base, s32 lim);
void __real_Pool_defer_class20_free(u8 *rec);

/* st13_Stg_start_hit_knockback.c: the bearing turn; the hook takes the same arguments */
FtBearingTurn *ft_hook_Bearing_turn_quadrant;
s32 __real_Bearing_turn_quadrant(StgPos *pos, u8 *sub, s16 angle, s32 flag);

s32 __wrap_Bearing_turn_quadrant(StgPos *pos, u8 *sub, s16 angle, s32 flag) {
    return ft_hook_Bearing_turn_quadrant != NULL ? ft_hook_Bearing_turn_quadrant(pos, sub, angle, flag) : __real_Bearing_turn_quadrant(pos, sub, angle, flag);
}

s32 __wrap_Bearing_step_yaw(SVECTOR *a, SVECTOR *b, s16 base, s32 lim) {
    return ft_hook_Bearing_step_yaw != NULL ? ft_hook_Bearing_step_yaw(a, b, base, lim) : __real_Bearing_step_yaw(a, b, base, lim);
}

void __wrap_Pool_defer_class20_free(u8 *rec) {
    if (ft_hook_pcbounds5_waves) { ft_hook_pcbounds5_waves(PB5_RETIRE, FTG_ARG(rec), 0, 0); return; }
    if (ft_hook_Pool_defer_class20_free != NULL) {
        ft_hook_Pool_defer_class20_free(rec);
    } else {
        __real_Pool_defer_class20_free(rec);
    }
}

FtDrawList *ft_hook_Mesh_draw_indexed_colours;
void __real_Mesh_draw_indexed_colours(u32 list, s32 colour_table, s32 shade, s32 flags);

/* Mesh_draw_indexed_colours is C in its caller Stg_model_draw_indexed_colours's unit now (a FUNCTEST_DOUBLES entry, no --wrap reaches it): this strong definition is what every caller reaches, the recording hook of
 * Stg_model_draw_indexed_colours's test when it is set, else the production function (the equivalence test of src/pc/functest/Mesh_draw_indexed_colours.c) */
void Mesh_draw_indexed_colours(u32 list, s32 colour_table, s32 shade, s32 flags) {
    if (ft_hook_Mesh_draw_indexed_colours != NULL) {
        ft_hook_Mesh_draw_indexed_colours(list, colour_table, shade, flags);
    } else {
        __real_Mesh_draw_indexed_colours(list, colour_table, shade, flags);
    }
}

FtDrawList *ft_hook_Mesh_draw_sequential_colours;
void __real_Mesh_draw_sequential_colours(u32 list, s32 colour_table, s32 shade, s32 flags);

FtModelBlock *ft_hook_Model_draw_jointed_block;
void __real_Model_draw_jointed_block(void *head);
void Model_draw_jointed_block(void *head);

/* Model_draw_jointed_block is C in its caller Model_draw_jointed's unit (a FUNCTEST_DOUBLES entry, as Mesh_draw_indexed_colours above): this strong definition is what every caller reaches, the recording hook of
 * Model_draw_jointed's test when it is set, else the production function (the equivalence test of src/pc/functest/Model_draw_jointed_block.c) */
void Model_draw_jointed_block(void *head) {
    if (ft_hook_Model_draw_jointed_block != NULL) {
        ft_hook_Model_draw_jointed_block(head);
    } else {
        __real_Model_draw_jointed_block(head);
    }
}

/* Model_block_draw is C (FUNCTIONAL) in game_8002E3D0.c, its caller Model_draw_jointed_unflagged in model_jointed_unflagged.c (a FUNCTEST_DOUBLES entry, as Model_draw_jointed_block above): this strong definition is what the caller reaches, the recording
 * hook of Model_draw_jointed_unflagged's test when it is set, else the production function (the equivalence test of src/pc/functest/Model_block_draw.c) */
FtModelBlock *ft_hook_Model_block_draw;
void __real_Model_block_draw(void *head);
void Model_block_draw(void *head);
void Model_block_draw(void *head) {
    if (ft_hook_Model_block_draw != NULL) {
        ft_hook_Model_block_draw(head);
    } else {
        __real_Model_block_draw(head);
    }
}

/* Model_draw_jointed_unflagged is C (FAKEMATCH) in its caller Model_draw_jointed_pools_unflagged's unit (a FUNCTEST_DOUBLES entry, as Model_block_draw above): this strong definition is what the caller reaches, the recording
 * hook of Model_draw_jointed_pools_unflagged's test when it is set, else the production function (the equivalence test of the same file, src/pc/functest/Model_draw_jointed_unflagged.c) */
FtModelBlock *ft_hook_Model_draw_jointed_unflagged;
void __real_Model_draw_jointed_unflagged(u8 *obj);
void Model_draw_jointed_unflagged(u8 *obj);
void Model_draw_jointed_unflagged(u8 *obj) {
    if (ft_hook_Model_draw_jointed_unflagged != NULL) {
        ft_hook_Model_draw_jointed_unflagged(obj);
    } else {
        __real_Model_draw_jointed_unflagged(obj);
    }
}

/* Mesh_draw_sequential_colours is C in its caller Stg_model_draw_sequential_colours's unit now (a FUNCTEST_DOUBLES entry, as Mesh_draw_indexed_colours above): this strong definition is what every caller reaches, the recording hook of
 * Stg_model_draw_sequential_colours's test when it is set, else the production function (the equivalence test of src/pc/functest/Mesh_draw_sequential_colours.c) */
void Mesh_draw_sequential_colours(u32 list, s32 colour_table, s32 shade, s32 flags) {
    if (ft_hook_Mesh_draw_sequential_colours != NULL) {
        ft_hook_Mesh_draw_sequential_colours(list, colour_table, shade, flags);
    } else {
        __real_Mesh_draw_sequential_colours(list, colour_table, shade, flags);
    }
}

/* Buster_sort_parts_by_stat4 is C since m7-userpath58 (it was an asm stub); Buster_sort_parts_by_stat1, Buster_sort_parts_by_stat2 and Buster_sort_parts_by_stat3 are C since m7-userpath59 (the same): Moji_cmd_97_choice_select's test replaces it by a stand-in in its child processes (a hook of its own, NULL in every other test) */
void __real_Buster_sort_parts_by_stat4(u8 *p);
void __wrap_Buster_sort_parts_by_stat4(u8 *p) {
    if (ft_hook_Buster_sort_parts_by_stat4 != NULL) {
        ft_hook_Buster_sort_parts_by_stat4(p);
    } else {
        __real_Buster_sort_parts_by_stat4(p);
    }
}
_Static_assert(FT_SAME_TYPE(__real_Buster_sort_parts_by_stat4, Buster_sort_parts_by_stat4), "__real_Buster_sort_parts_by_stat4 vs its declaration");
_Static_assert(FT_SAME_TYPE(__wrap_Buster_sort_parts_by_stat4, Buster_sort_parts_by_stat4), "__wrap_Buster_sort_parts_by_stat4 vs its declaration");
void __real_Buster_sort_parts_by_stat1(u8 *p);
void __wrap_Buster_sort_parts_by_stat1(u8 *p) {
    if (ft_hook_Buster_sort_parts_by_stat1 != NULL) {
        ft_hook_Buster_sort_parts_by_stat1(p);
    } else {
        __real_Buster_sort_parts_by_stat1(p);
    }
}
_Static_assert(FT_SAME_TYPE(__real_Buster_sort_parts_by_stat1, Buster_sort_parts_by_stat1), "__real_Buster_sort_parts_by_stat1 vs its declaration");
_Static_assert(FT_SAME_TYPE(__wrap_Buster_sort_parts_by_stat1, Buster_sort_parts_by_stat1), "__wrap_Buster_sort_parts_by_stat1 vs its declaration");
void __real_Buster_sort_parts_by_stat2(u8 *p);
void __wrap_Buster_sort_parts_by_stat2(u8 *p) {
    if (ft_hook_Buster_sort_parts_by_stat2 != NULL) {
        ft_hook_Buster_sort_parts_by_stat2(p);
    } else {
        __real_Buster_sort_parts_by_stat2(p);
    }
}
_Static_assert(FT_SAME_TYPE(__real_Buster_sort_parts_by_stat2, Buster_sort_parts_by_stat2), "__real_Buster_sort_parts_by_stat2 vs its declaration");
_Static_assert(FT_SAME_TYPE(__wrap_Buster_sort_parts_by_stat2, Buster_sort_parts_by_stat2), "__wrap_Buster_sort_parts_by_stat2 vs its declaration");
void __real_Buster_sort_parts_by_stat3(u8 *p);
void __wrap_Buster_sort_parts_by_stat3(u8 *p) {
    if (ft_hook_Buster_sort_parts_by_stat3 != NULL) {
        ft_hook_Buster_sort_parts_by_stat3(p);
    } else {
        __real_Buster_sort_parts_by_stat3(p);
    }
}
_Static_assert(FT_SAME_TYPE(__real_Buster_sort_parts_by_stat3, Buster_sort_parts_by_stat3), "__real_Buster_sort_parts_by_stat3 vs its declaration");
_Static_assert(FT_SAME_TYPE(__wrap_Buster_sort_parts_by_stat3, Buster_sort_parts_by_stat3), "__wrap_Buster_sort_parts_by_stat3 vs its declaration");

u8 *__wrap_Pool_take_class60_actor(void) {
    return ft_hook_Pool_take_class60_actor != NULL ? ft_hook_Pool_take_class60_actor() : __real_Pool_take_class60_actor();
}

#define FTG_V(K, NAME, PARAMS, CALL, A, B, C)                                \
    void __real_##NAME PARAMS;                                               \
    void __wrap_##NAME PARAMS {                                              \
        if (ft_gen_hook != NULL) {                                           \
            ft_gen_hook(K, FTG_ARG(A), FTG_ARG(B), FTG_ARG(C));              \
        } else {                                                             \
            __real_##NAME CALL;                                              \
        }                                                                    \
    }
#define FTG_D(K, NAME, PARAMS, CALL, A, B, C)                                \
    void __real_##NAME PARAMS;                                               \
    void NAME PARAMS {                                                       \
        if (ft_gen_hook != NULL) {                                           \
            ft_gen_hook(K, FTG_ARG(A), FTG_ARG(B), FTG_ARG(C));              \
        } else {                                                             \
            __real_##NAME CALL;                                              \
        }                                                                    \
    }
#define FTG_DR(K, NAME, PARAMS, CALL, A, B, C)                               \
    s32 __real_##NAME PARAMS;                                                \
    s32 NAME PARAMS {                                                        \
        return ft_gen_hook != NULL ? (s32)ft_gen_hook(K, FTG_ARG(A), FTG_ARG(B), FTG_ARG(C)) : __real_##NAME CALL; \
    }
#define FTG_R(K, NAME, PARAMS, CALL, A, B, C)                                \
    s32 __real_##NAME PARAMS;                                                \
    s32 __wrap_##NAME PARAMS {                                               \
        return ft_gen_hook != NULL ? (s32)ft_gen_hook(K, FTG_ARG(A), FTG_ARG(B), FTG_ARG(C)) : __real_##NAME CALL; \
    }

/* st05_St05_step_tossed_bounce opts into collision IDs; st1a_St1a_bob_one_cycle_then_set_flag_58 opts
 * into FTG_D854. st08_func_801018CC opts into FTG_D854 / FTG_E3F0;
 * st05_func_80125880 and st06_St06_step_intro / 8011EEBC opt into
 * FTG_E3F0 only. Other generic-hook fixtures keep the real functions
 * (including Game_over_state). */
int ft_st05_collision_wrap;
int ft_st1a_tone_wrap;
int ft_st08_wrap;
int ft_st05_fade_wrap;
int ft_st06_event_wrap;
void __real_Sound_request_mix_fade(u8 a);
void __wrap_Sound_request_mix_fade(u8 a) {
    if (ft_st05_collision_wrap && ft_gen_hook) ft_gen_hook(FTG_1D854, FTG_ARG(a), 0, 0);
    else if ((ft_st1a_tone_wrap || ft_st08_wrap) && ft_gen_hook) ft_gen_hook(FTG_D854, FTG_ARG(a), 0, 0);
    else __real_Sound_request_mix_fade(a);
}
void __real_Scene_add_fade_step(s32 a);
void __wrap_Scene_add_fade_step(s32 a) {
    if (ft_st05_collision_wrap && ft_gen_hook) ft_gen_hook(FTG_1E3F0, FTG_ARG(a), 0, 0);
    else if ((ft_st08_wrap || ft_st05_fade_wrap || ft_st06_event_wrap) && ft_gen_hook) ft_gen_hook(FTG_E3F0, FTG_ARG(a), 0, 0);
    else __real_Scene_add_fade_step(a);
}
s32 __real_Contact_reflect_speed(SVECTOR *a, s32 b);
s32 __wrap_Contact_reflect_speed(SVECTOR *a, s32 b) {
    return ft_st05_collision_wrap && ft_gen_hook ? (s32)ft_gen_hook(FTG_4AC8C, FTG_ARG(a), FTG_ARG(b), 0) : __real_Contact_reflect_speed(a, b);
}
FTG_DR(FTG_ST0E_ECB0, st0e__St0e_test_pos_in_zone_box, (void *a, void *b), (a, b), a, b, 0)
FTG_D(FTG_ST06_338C, st06__St06_setup_intro_scene_cues, (StgRec *p), (p), p, 0, 0)
FTG_D(FTG_ST06_33F8, st06__Stg_run_row_handler, (StgHdlRec *p), (p), p, 0, 0)
FTG_D(FTG_ST06_201C, st06__St06_step_state_object_and_draw, (StgRec *p), (p), p, 0, 0)
FTG_D(FTG_ST06_7290, st06__Stg_update_flyer, (u8 *p), (p), p, 0, 0)
FTG_D(FTG_ST05_7490, st05__St05_offset_actor_frame_update_b, (StgRec *p), (p), p, 0, 0)
FTG_D(FTG_ST05_BD0C, st05__St05_offset_actor_frame_update, (StgRec *p), (p), p, 0, 0)
FTG_D(FTG_ST05_C37C, st05__St05_hopper_b_shadow_step, (StgRec *p), (p), p, 0, 0)
/* St05_actor_shadow_step and St05_set_message_value_by_count have functests of their own that set ft_gen_hook: their doubles answer only while
 * ft_st05_callee_dbl is set (st05_Stg_hopper_init / 8012C6A0), else the self-tests would run the double. */
int ft_st05_callee_dbl;
void __real_st05__St05_actor_shadow_step(StgRec *p);
void st05__St05_actor_shadow_step(StgRec *p) {
    if (ft_st05_callee_dbl && ft_gen_hook != NULL) ft_gen_hook(FTG_ST05_A9EC, FTG_ARG(p), 0, 0);
    else __real_st05__St05_actor_shadow_step(p);
}
FTG_D(FTG_ST05_B8FC, st05__St05_end_message_step, (StgRec *p), (p), p, 0, 0)
void __real_st05__St05_set_message_value_by_count(StgRec *p);
void st05__St05_set_message_value_by_count(StgRec *p) {
    if (ft_st05_callee_dbl && ft_gen_hook != NULL) ft_gen_hook(FTG_ST05_B948, FTG_ARG(p), 0, 0);
    else __real_st05__St05_set_message_value_by_count(p);
}
FTG_DR(FTG_ST05_BA14, st05__St05_insert_trial_time, (StgRec *p), (p), p, 0, 0)
/* St05_test_gate_crossed returns a byte: the double truncates the scripted result as the callee's own return would */
u8 __real_st05__St05_test_gate_crossed(StgRec *p);
u8 st05__St05_test_gate_crossed(StgRec *p) {
    return ft_gen_hook != NULL ? (u8)ft_gen_hook(FTG_ST05_B788, FTG_ARG(p), 0, 0) : __real_st05__St05_test_gate_crossed(p);
}
FTG_V(FTG_5D7C0, Hud_rows_clear, (void), (), 0, 0, 0)
FTG_D(FTG_SHL02_8F08, shl_02__Stg_shot_fx_spawn, (StgRec *p, s32 mode), (p, mode), p, mode, 0)
FTG_D(FTG_SHL02_REGISTER, shl_02__Stg_near_obj_register, (StgRec *p), (p), p, 0, 0)
_Static_assert(FT_SAME_TYPE(shl_02__Stg_shot_fx_spawn, __real_shl_02__Stg_shot_fx_spawn), "projectile setup signature");
_Static_assert(FT_SAME_TYPE(shl_02__Stg_near_obj_register, __real_shl_02__Stg_near_obj_register), "projectile register signature");
FTG_D(FTG_SHL03_8C6C, shl_03__Shl03_spawn_impact, (u8 *p), (p), p, 0, 0)
FTG_D(FTG_SHL03_8CF4, shl_03__Shl_spawn_trail_effect, (ShlSrc *p), (p), p, 0, 0)
FTG_D(FTG_SHL03_8D5C, shl_03__Shl03_register_collision, (StgRec *p), (p), p, 0, 0)
FTG_R(FTG_37634, Weapon_get_slot_range, (u8 *p, s32 n), (p, n), p, n, 0)
_Static_assert(FT_SAME_TYPE(__wrap_Weapon_get_slot_range, Weapon_get_slot_range), "projectile limit signature");
_Static_assert(FT_SAME_TYPE(shl_03__Shl03_spawn_impact, __real_shl_03__Shl03_spawn_impact), "impact signature");
_Static_assert(FT_SAME_TYPE(shl_03__Shl_spawn_trail_effect, __real_shl_03__Shl_spawn_trail_effect), "trail signature");
_Static_assert(FT_SAME_TYPE(shl_03__Shl03_register_collision, __real_shl_03__Shl03_register_collision), "registration signature");

FTG_D(FTG_ST03_B2CC, st03__St03_init_dialog_actor_on_floor, (StgRec *p), (p), p, 0, 0)
_Static_assert(FT_SAME_TYPE(st03__St03_init_dialog_actor_on_floor, __real_st03__St03_init_dialog_actor_on_floor), "scene setup signature");
FTG_D(FTG_ST03_A788, st03__St03_forest_script_actor_run, (StgRec *p), (p), p, 0, 0)
_Static_assert(FT_SAME_TYPE(st03__St03_forest_script_actor_run, __real_st03__St03_forest_script_actor_run), "record update signature");
FTG_D(FTG_ST03_C7E8, st03__St03_slow_walk_actor_frame_update, (StgRec *p), (p), p, 0, 0)
_Static_assert(FT_SAME_TYPE(st03__St03_slow_walk_actor_frame_update, __real_st03__St03_slow_walk_actor_frame_update), "stage object step signature");
FTG_D(FTG_ST03_D268, st03__St03_fast_walk_actor_frame_update, (StgRec *p), (p), p, 0, 0)
_Static_assert(FT_SAME_TYPE(st03__St03_fast_walk_actor_frame_update, __real_st03__St03_fast_walk_actor_frame_update), "record update signature");
FTG_D(FTG_ST03_DAE8, st03__St03_fixed_point_walk_actor_frame_update, (StgRec *p), (p), p, 0, 0)
_Static_assert(FT_SAME_TYPE(st03__St03_fixed_point_walk_actor_frame_update, __real_st03__St03_fixed_point_walk_actor_frame_update), "record update signature");
FTG_D(FTG_SHL05_94C0, shl_05__Shl05_update_distance_value, (StgRec *p), (p), p, 0, 0)
FTG_DR(FTG_SHL05_90B0, shl_05__Shl05_resolve_shot_contact, (StgRec *p), (p), p, 0, 0)
_Static_assert(FT_SAME_TYPE(shl_05__Shl05_update_distance_value, __real_shl_05__Shl05_update_distance_value), "spawn distance signature");
_Static_assert(FT_SAME_TYPE(shl_05__Shl05_resolve_shot_contact, __real_shl_05__Shl05_resolve_shot_contact), "spawn landing signature");
typedef struct Shl06Rec Shl06Rec;
FTG_D(FTG_SHL06_8DD8, shl_06__Shl06_copy_shot, (Shl06Rec *p, Shl06Rec *q), (p, q), p, q, 0)
FTG_D(FTG_SHL06_8E44, shl_06__Shl06_launch_shot, (StgRec *p, s32 a, s32 b), (p, a, b), p, a, b)
FTG_V(FTG_NEARCLEAR, Nearobj_mask_clear, (s8 a), (a), a, 0, 0)
FTG_R(FTG_39B80, Camera_get_shot_pitch, (void), (), 0, 0, 0)
_Static_assert(FT_SAME_TYPE(shl_06__Shl06_copy_shot, __real_shl_06__Shl06_copy_shot), "projectile copy signature");
_Static_assert(FT_SAME_TYPE(shl_06__Shl06_launch_shot, __real_shl_06__Shl06_launch_shot), "projectile aim signature");
_Static_assert(FT_SAME_TYPE(__wrap_Nearobj_mask_clear, Nearobj_mask_clear), "near clear signature");
_Static_assert(FT_SAME_TYPE(__wrap_Camera_get_shot_pitch, Camera_get_shot_pitch), "heading signature");
FTG_D(FTG_SHL06_8C2C, shl_06__Shl06_spawn_impact, (StgRec *p), (p), p, 0, 0)
FTG_D(FTG_SHL06_8D28, shl_06__Shl06_register_collision, (StgRec *p), (p), p, 0, 0)
_Static_assert(FT_SAME_TYPE(shl_06__Shl06_spawn_impact, __real_shl_06__Shl06_spawn_impact), "flight burst signature");
_Static_assert(FT_SAME_TYPE(shl_06__Shl06_register_collision, __real_shl_06__Shl06_register_collision), "flight near signature");

/* st0f's scene phase: typed overlay doubles and main queries. */
FTG_D(FTG_ST0F_3C28, st0f__St0f_init_turn_sequence_actor, (StgRec *p), (p), p, 0, 0)
FTG_DR(FTG_ST0F_3CD8, st0f__Stg_talk_npc_wait_select, (StgRec *p), (p), p, 0, 0)
FTG_DR(FTG_ST0F_3E08, st0f__Stg_select_city_hall_turn_dialogue, (void), (), 0, 0, 0)
FTG_R(FTG_TURN1D5C, Bearing_step_toward_angle, (s32 a, s32 b, s32 c), (a, b, c), a, b, c)
FtBusyQuery *ft_hook_Camera_is_blending;
u32 __real_Camera_is_blending(void);
u32 __wrap_Camera_is_blending(void) {
    return ft_hook_Camera_is_blending ? ft_hook_Camera_is_blending() : __real_Camera_is_blending();
}
extern s32 Bearing_step_toward_angle(s32, s32, s32);
extern u32 Camera_is_blending(void);
extern void st0f__St0f_init_turn_sequence_actor(StgRec *);
extern s32 st0f__Stg_talk_npc_wait_select(StgRec *);
extern s32 st0f__Stg_select_city_hall_turn_dialogue(void);
_Static_assert(FT_SAME_TYPE(__wrap_Bearing_step_toward_angle, Bearing_step_toward_angle), "turn signature");
_Static_assert(FT_SAME_TYPE(__wrap_Camera_is_blending, Camera_is_blending), "busy signature");
_Static_assert(FT_SAME_TYPE(st0f__St0f_init_turn_sequence_actor, __real_st0f__St0f_init_turn_sequence_actor), "scene init signature");
_Static_assert(FT_SAME_TYPE(st0f__Stg_talk_npc_wait_select, __real_st0f__Stg_talk_npc_wait_select), "scene update signature");
_Static_assert(FT_SAME_TYPE(st0f__Stg_select_city_hall_turn_dialogue, __real_st0f__Stg_select_city_hall_turn_dialogue), "scene query signature");

FTG_R(FTG_42238, Actor_end_check, (u8 * p), (p), p, 0, 0)
u16 __real_Stage_trigger_test(u8 *p);
u16 __wrap_Stage_trigger_test(u8 *p) {
    return ft_gen_hook != NULL ? (u16)ft_gen_hook(FTG_50C2C, FTG_ARG(p), 0, 0) : __real_Stage_trigger_test(p);
}
typedef struct ShlFxRec ShlFxRec;
FTG_D(FTG_SHL0B_8E64, shl_0b__Shl_update_effect_contact, (ShlFxRec *p, s32 v), (p, v), p, v, 0)
FTG_D(FTG_SHL0B_8EF4, shl_0b__Shl_spawn_ending_effect, (u8 *p), (p), p, 0, 0)
void Shl_update_effect_contact(ShlFxRec *, s32);
void Shl_spawn_ending_effect(u8 *);
_Static_assert(FT_SAME_TYPE(shl_0b__Shl_update_effect_contact, Shl_update_effect_contact), "shl0b box double type");
_Static_assert(FT_SAME_TYPE(shl_0b__Shl_spawn_ending_effect, Shl_spawn_ending_effect), "shl0b effect double type");
FTG_V(FTG_42314, Actor_work_clear, (u8 * p), (p), p, 0, 0)
FTG_V(FTG_1F1DC, Scene_reset_script_counters, (void), (), 0, 0, 0)
FTG_V(FTG_E6C0, Camera_init_scene_motion, (s32 a, s32 b, s32 c), (a, b, c), a, b, c)
/* Sound_queue_command (the sound request) is also observed by Actor_action_jump_land's test (ft_obs_pre, below): the observer first, then the generic hook, else the production function */
FtObsPre *ft_obs_pre;
FtObsPost *ft_obs_post;
void __real_Sound_queue_command(u16 a, s32 b, s32 c);
void __wrap_Sound_queue_command(u16 a, s32 b, s32 c) {
    long long args[4];

    args[0] = a;
    args[1] = b;
    args[2] = c;
    args[3] = 0;
    if (ft_obs_pre != NULL) {
        ft_obs_pre(FTO_A008, args);
        a = (u16)args[0];
        b = (s32)args[1];
        c = (s32)args[2];
    }
    if (ft_gen_hook != NULL) {
        ft_gen_hook(FTG_A008, FTG_ARG(a), FTG_ARG(b), FTG_ARG(c));
    } else {
        __real_Sound_queue_command(a, b, c);
    }
    if (ft_obs_post != NULL) {
        ft_obs_post(FTO_A008);
    }
}
FTG_V(FTG_30150, Math_round_fixed_to_s16, (s32 *a, s16 *b), (a, b), a, b, 0)
FTG_R(FTG_DE84, Scene_check_skip_request, (void), (), 0, 0, 0)
FTG_V(FTG_63BA8, Player_clear_request, (void), (), 0, 0, 0)
FTG_V(FTG_ENQ2, Cd_enqueue_2, (s32 a, s32 b, s32 c), (a, b, c), a, b, c)
FTG_V(FTG_B314, Sound_key_off_voices_15_to_23, (void), (), 0, 0, 0)
FTG_R(FTG_53A08, Moji_start_stage_message, (s32 a, s32 b), (a, b), a, b, 0)
FTG_V(FTG_53A30, Moji_work_stop_all, (void), (), 0, 0, 0)
FTG_V(FTG_DA8C, Sce_flag_set, (u32 n), (n), n, 0, 0)
/* The message-window test runs this query for real with its generic hook set. */
FtCdReady *ft_hook_cd_ready;
s32 __real_Cd_is_reading(void);
s32 __wrap_Cd_is_reading(void) {
    return ft_hook_cd_ready ? ft_hook_cd_ready() : __real_Cd_is_reading();
}
FTG_V(FTG_DCD0, Sce_flag_clear, (u32 n), (n), n, 0, 0)
FTG_V(FTG_F158, Scene_advance_script_record, (void), (), 0, 0, 0)
/* C functions called from func_80103B10's own overlay: no --wrap reaches them (tools/pc/configure_pc.py, FUNCTEST_OVL_DOUBLES); the weakened
 * original is `__real_<name>`, this definition replaces the symbol */
FTG_D(FTG_5C18, st05__Stg_spawn_list_by_index, (s32 a), (a), a, 0, 0)
FTG_D(FTG_6098, st05__Stg_scene_slots_reset, (void), (), 0, 0, 0)
FTG_D(FTG_602C, st05__Stg_scene_slot_start, (s32 a, s32 b), (a, b), a, b, 0)
FTG_D(FTG_6074, st05__Stg_scene_slot_stop, (s32 a), (a), a, 0, 0)
FTG_D(FTG_ST0B_7938, st0b__St0b_spawn_kind_12_actor, (StgRec *a), (a), a, 0, 0)
FTG_D(FTG_ST0B_7A74, st0b__St0b_spawn_kind_C_actor, (StgRec *p), (p), 0, 0, 0)
FTG_D(FTG_ST05_FF58, st05__St05_update_mode_object, (StgRec * a), (a), a, 0, 0)
FTG_D(FTG_ST0E_50A0, st0e__St0e_apply_child_hit_damage, (StgRec * a), (a), a, 0, 0)
FTG_D(FTG_ST0E_5148, st0e__St0e_update_move_contact_flags, (StgRec * a), (a), a, 0, 0)
FTG_D(FTG_ST0E_51B0, st0e__St0e_add_actor_near_entry, (StgRec * a), (a), a, 0, 0)
FTG_D(FTG_ST05_6B70, st05__St05_update_support_choice_actor, (StgRec * a), (a), a, 0, 0)
FTG_D(FTG_ST05_D6F8, st05__St05_step_actor_response_transition, (StgRec * a), (a), a, 0, 0)
/* st1d_Stg_actor_variant_init_alt.c: the colour-table reset of main and the overlay's step Stg_actor_variant_step_alt (C, in the function's own unit) */
FTG_V(FTG_3354C, Actor_reset_13_joint_scales, (u8 * a), (a), a, 0, 0)
FTG_D(FTG_ST1D_D424, st1d__Stg_actor_variant_step_alt, (u8 * a), (a), a, 0, 0)
FTG_D(FTG_ST09_E33C, st09__Stg_actor_hop_wall_stop, (StgRec * a), (a), a, 0, 0)
FTG_D(FTG_ST09_E360, st09__Stg_actor_airborne_move, (StgRec * a), (a), a, 0, 0)
FTG_D(FTG_ST1A_E564, st1a__Stg_actor_hop_wall_stop, (StgRec * a), (a), a, 0, 0)
FTG_D(FTG_ST1A_E588, st1a__Stg_actor_airborne_move, (StgRec * a), (a), a, 0, 0)
FTG_D(FTG_5D08, st05__Stg_run_queued_obj_handlers, (void), (), 0, 0, 0)
FTG_D(FTG_5F2C, st05__Stg_run_queued_obj_slot_b, (s8 a), (a), a, 0, 0)

/* the callees of St05_step_phase_object_frame (st05_St05_step_phase_object_frame.c): the generic hook again, and Nearobj_append_single's own */
FTG_R(FTG_RAND, psyq_rand, (void), (), 0, 0, 0)
FTG_V(FTG_22A8, Actor_anim_select_yaw_pose, (u8 * a, s32 b, s32 c), (a, b, c), a, b, c)
FTG_V(FTG_2304, Actor_anim_select_no_yaw_pose, (u8 * a, s32 b, s32 c), (a, b, c), a, b, c)
FTG_V(FTG_2488, Actor_anim_tick_b, (void *a), (a), a, 0, 0)
FTG_V(FTG_2538, Actor_anim_step_pose, (void *a), (a), a, 0, 0)
FTG_V(FTG_346C, Actor_pose_build_yaw, (u8 * a), (a), a, 0, 0)
/* Contact_move_actor and Record_height_probe: hand-written wrappers above (they also have their own hooks) */

/* the callees of St05_init_kind0_stage_object (st05_St05_init_kind0_stage_object.c) */
FTG_V(FTG_6478, Chase_init, (u8 * a, u8 b, u32 c), (a, b, c), a, b, c)
FTG_V(FTG_F9C4, Table_lookup_entry_stage, (u8 * a, u8 * b), (a, b), a, b, 0)

/* st00 Stg_take_hit_stagger_or_defeat (src/pc/functest/st00_Stg_take_hit_stagger_or_defeat.c): the height probe, the generic hook again (the others are above) */
FTG_R(FTG_49448, Map_probe_record_ceiling, (u8 * a), (a), a, 0, 0)

/* the callees of Game_over_state (src/pc/functest/Game_over_state.c) that no other test replaces: the generic hook again */
FTG_V(FTG_63EF0, Screen_fx_clear_slots, (void), (), 0, 0, 0)
FTG_V(FTG_ENQ6, Cd_enqueue_6, (s32 a), (a), a, 0, 0)
/* st05 Stg_step_intro_player_walk (src/pc/functest/st05_Stg_step_intro_player_walk.c): the chunk request */
FTG_D(FTG_ENQ4ID, Cd_enqueue_4_id, (u32 a), (a), a, 0, 0)
FTG_V(FTG_IDLE, Cd_wait_idle, (void), (), 0, 0, 0)
FTG_V(FTG_17C30, Fade_start_task, (u32 a), (a), a, 0, 0)
/* Dbg_menu_step (src/pc/functest/Dbg_menu_step.c): the callees of the debug menu's four steps (src/main/game_80063058.c), the generic hook again */
FTG_V(FTG_1F5E4, Stage_sync_player_sounds, (void), (), 0, 0, 0)
FTG_V(FTG_425FC, Actor_pad_masks_load, (CornerRec * rec, s32 row), (rec, row), rec, row, 0)
FTG_V(FTG_47148, Stage_pickup_drop_first, (void *rec, void *pos), (rec, pos), rec, pos, 0)
FTG_V(FTG_51BAC, Hit_queue_target, (u8 * rec), (rec), rec, 0, 0)
_Static_assert(FT_SAME_TYPE(__real_Actor_pad_masks_load, Actor_pad_masks_load), "__real_Actor_pad_masks_load vs its declaration");
_Static_assert(FT_SAME_TYPE(__wrap_Actor_pad_masks_load, Actor_pad_masks_load), "__wrap_Actor_pad_masks_load vs its declaration");

/* the thread's end, called by Load_screen_end_step (src/pc/functest/Load_screen_end_step.c): the generic hook again, so the test does not switch threads */
FTG_V(FTG_12ECC, Thread_exit, (void), (), 0, 0, 0)

/* Light_fixed_models's callees (src/pc/functest/Light_fixed_models.c): the generic hook again; Light_bake_item_faces is C in the same translation unit (a FUNCTEST_DOUBLES entry: FTG_D) */
FTG_V(FTG_BACKCOL, SetBackColor, (s32 r, s32 g, s32 b), (r, g, b), r, g, b)
FTG_V(FTG_LIGHTM, SetLightMatrix, (MATRIX * m), (m), m, 0, 0)
FTG_V(FTG_COLORM, SetColorMatrix, (MATRIX * m), (m), m, 0, 0)
FTG_D(FTG_3A918, Light_bake_item_faces, (u32 * item), (item), item, 0, 0)

/* Support_roll_talk_step's callees (support_Support_roll_talk_step.c): the text starter (cross-object), the C functions of the overlay (FUNCTEST_OVL_DOUBLES: the strong definition replaces the weakened
 * original, `__real_` is the production body) and the asm step routines (strong stand-ins: the PC build has no body for them; no hook, no effect) */
/* Moji_start_slot_message (the text starter) is a FUNCTEST_DOUBLES entry: C in the unit of Moji_draw_D6_text_request, whose test records the call, and called from the overlays too */
s32 __real_Moji_start_slot_message(s32 slot, u32 text, s32 entry);
s32 Moji_start_slot_message(s32 slot, u32 text, s32 entry) {
    return ft_gen_hook != NULL ? (s32)ft_gen_hook(FTG_5382C, FTG_ARG(slot), FTG_ARG(text), FTG_ARG(entry)) : __real_Moji_start_slot_message(slot, text, entry);
}
FTG_D(FTG_SUP_8490, support__Support_draw_frame, (void), (), 0, 0, 0)
FTG_D(FTG_SUP_8B68, support__Support_interpolate_view, (void), (), 0, 0, 0)
/* Support_data_talk_step's fourth callee (support_Support_data_talk_step.c; C, the card screen's step, in the same overlay): FUNCTEST_OVL_DOUBLES again */
FTG_D(FTG_SUP_BBE0, support__Support_data_save_step, (void), (), 0, 0, 0)
/* Support_roll_menu_talk (step 4) is C since m7-card-t9t: a FUNCTEST_OVL_DOUBLES entry like Support_interpolate_view */
FTG_D(FTG_SUP_8DC0, support__Support_roll_menu_talk, (void), (), 0, 0, 0)
/* Support_roll_weapons_menu, Support_roll_item_menu, Support_roll_car_menu (steps 5, 6, 7) are C since m7-card-t9u: FUNCTEST_OVL_DOUBLES entries as well */
FTG_D(FTG_SUP_8E84, support__Support_roll_weapons_menu, (void), (), 0, 0, 0)
FTG_D(FTG_SUP_B1E0, support__Support_roll_item_menu, (void), (), 0, 0, 0)
FTG_D(FTG_SUP_B5B8, support__Support_roll_car_menu, (void), (), 0, 0, 0)

/* Support_roll_change_weapon's callees (support_Support_roll_change_weapon.c): Support_roll_change_weapon_cursor, Support_build_weapon_list and Support_weapon_list_frame (C, in the same overlay: FTG_D,
 * FUNCTEST_OVL_DOUBLES) and main's CD query (a cross-object call from the overlay: FTG_R, the hook's return value is the answer) */
FTG_D(FTG_SUP_9388, support__Support_build_weapon_list, (void), (), 0, 0, 0)
FTG_D(FTG_SUP_952C, support__Support_roll_change_weapon_cursor, (void), (), 0, 0, 0)
FTG_D(FTG_SUP_9504, support__Support_weapon_list_frame, (void), (), 0, 0, 0)
FTG_R(FTG_CDBUSY, Cd_is_busy, (void), (), 0, 0, 0)

/* Support_roll_enhance_weapon's callees (support_Support_roll_enhance_weapon.c): Support_roll_enhance_weapon_cursor and Support_weapon_list_frame_2 (C in the same overlay: FTG_D), Support_roll_enhance_choice (C since m7-card-t9zd: FTG_D) and four routines of main (cross-object calls
 * from the overlay: --wrap; the first and last are C there, the other two asm; the production functions run in every other test) */
FTG_D(FTG_SUP_9794, support__Support_roll_enhance_weapon_cursor, (void), (), 0, 0, 0)
FTG_D(FTG_SUP_99CC, support__Support_roll_enhance_choice, (void), (), 0, 0, 0)
FTG_D(FTG_SUP_B1C0, support__Support_weapon_list_frame_2, (void), (), 0, 0, 0)
FTG_V(FTG_C24C, Moji_set_text_param, (s32 value), (value), value, 0, 0)
FTG_V(FTG_53AA4, Moji_stop_slot, (s32 slot), (slot), slot, 0, 0)
/* Support_roll_enhance_choice's two main callees (support_Support_roll_enhance_choice.c): the price setter and the Zenny test (its result is the hook's) */
FTG_V(FTG_5C224, Moji_set_price, (s32 value), (value), value, 0, 0)
FTG_R(FTG_4327C, Game_zenny_cannot_pay, (s32 cost), (cost), cost, 0, 0)

/* St05_actor_shadow_step's two callees that no test replaced before (st05_func_8010A9EC.c; its other callees have their hooks above): main's effect starter, whose fourth argument rides in the upper half of the
 * hook's third (the generic hook has three), and the overlay's damage handler Stg_actor_shadow_take_hit (C now, called inside its overlay: a double like FTG_D's, but returning s32; with the hook set it records the call and returns 1) */
void Shadow_queue_actor(u8 *actor, s32 flags8, s32 div64, s32 top2);
void __real_Shadow_queue_actor(u8 *a, s32 b, s32 c, s32 d);
void __wrap_Shadow_queue_actor(u8 *a, s32 b, s32 c, s32 d) {
    if (ft_gen_hook != NULL) {
        ft_gen_hook(FTG_C8CC, FTG_ARG(a), FTG_ARG(b), FTG_ARG(((unsigned long long)(u32)c) | ((unsigned long long)(u32)d << 32)));
    } else {
        __real_Shadow_queue_actor(a, b, c, d);
    }
}
_Static_assert(FT_SAME_TYPE(__wrap_Shadow_queue_actor, Shadow_queue_actor), "__wrap_Shadow_queue_actor vs its declaration");
s32 __real_st05__Stg_actor_shadow_take_hit(StgRec *a);
s32 st05__Stg_actor_shadow_take_hit(StgRec *a) {
    if (ft_gen_hook != NULL) {
        ft_gen_hook(FTG_ST05_B5BC, FTG_ARG(a), 0, 0);
        return 1;
    }
    return __real_st05__Stg_actor_shadow_take_hit(a);
}
_Static_assert(FT_SAME_TYPE(st05__Stg_actor_shadow_take_hit, Stg_actor_shadow_take_hit), "st05__Stg_actor_shadow_take_hit vs Stg_actor_shadow_take_hit (include/ovl/st05obj.h)");
_Static_assert(FT_SAME_TYPE(__real_st05__Stg_actor_shadow_take_hit, Stg_actor_shadow_take_hit), "__real_st05__Stg_actor_shadow_take_hit vs Stg_actor_shadow_take_hit");

/* Stg_turn_shoot_substate's two callees that no test replaced before (st05_Stg_turn_shoot_substate.c; its other three, Bearing_step_yaw, Pool_take_class60_actor and Sound_queue_command_at, have their own hooks above): the pitch turn (the hook gets the two
 * vectors as host pointers and the base angle and the limit packed into one word) and the model-block routine */
s32 __real_Bearing_step_pitch(SVECTOR *a, SVECTOR *b, s16 base, s16 lim);
s32 __wrap_Bearing_step_pitch(SVECTOR *a, SVECTOR *b, s16 base, s16 lim) {
    return ft_gen_hook != NULL ? (s32)ft_gen_hook(FTG_CA4, FTG_ARG(a), FTG_ARG(b), (long long)(u16)base | (long long)((u32)(u16)lim << 16)) : __real_Bearing_step_pitch(a, b, base, lim);
}
FTG_V(FTG_36470, Chase_reset, (u8 * block), (block), block, 0, 0)
/* Actor_probe_target_direction as st05's St05_step_dash_to_point_face_player calls it (st05_St05_step_dash_to_point_face_player.c): the hook records the call and returns the test's result, NULL runs the production function */
FtPlProbe *ft_hook_Actor_probe_target_direction;
s32 __real_Actor_probe_target_direction(u8 *obj, u8 *pl, s16 *a, s32 *b);
s32 __wrap_Actor_probe_target_direction(u8 *obj, u8 *pl, s16 *a, s32 *b) {
    return ft_hook_Actor_probe_target_direction != NULL ? ft_hook_Actor_probe_target_direction(obj, pl, a, b) : __real_Actor_probe_target_direction(obj, pl, a, b);
}
/* st05's St05_spawn_kind3_fx_at_four_points (C now, called inside its overlay by Stg_landing_sequence_step: a double like the Stg_actor_shadow_take_hit one; with the hook set it records the call, else the production function runs) */
FtObjCall *ft_hook_st05_8011CF8C;
void __real_st05__St05_spawn_kind3_fx_at_four_points(StgRec *obj);
void st05__St05_spawn_kind3_fx_at_four_points(StgRec *obj) {
    if (ft_hook_st05_8011CF8C != NULL) {
        ft_hook_st05_8011CF8C((u8 *)obj);
        return;
    }
    __real_st05__St05_spawn_kind3_fx_at_four_points(obj);
}
_Static_assert(FT_SAME_TYPE(st05__St05_spawn_kind3_fx_at_four_points, St05_spawn_kind3_fx_at_four_points), "st05__St05_spawn_kind3_fx_at_four_points vs St05_spawn_kind3_fx_at_four_points (include/ovl/st05obj.h)");
_Static_assert(FT_SAME_TYPE(__real_st05__St05_spawn_kind3_fx_at_four_points, St05_spawn_kind3_fx_at_four_points), "__real_st05__St05_spawn_kind3_fx_at_four_points vs St05_spawn_kind3_fx_at_four_points");

/* Stg_step_animation_block's callees (st05_Stg_step_animation_block.c), through ft_hook_anim */
FtAnimHook *ft_hook_anim;
void __real_Model_rows_copy_with_delta(u32 a, u32 b, s32 c);
void __wrap_Model_rows_copy_with_delta(u32 a, u32 b, s32 c) {
    if (ft_hook_anim != NULL) {
        ft_hook_anim(FTA_D320, FTG_ARG(a), FTG_ARG(b), FTG_ARG(c), 0);
    } else {
        __real_Model_rows_copy_with_delta(a, b, c);
    }
}
s32 __real_Math_pack_divmod_scaled(u32 a, s32 b, s32 c, u32 d);
s32 __wrap_Math_pack_divmod_scaled(u32 a, s32 b, s32 c, u32 d) {
    if (ft_hook_anim != NULL) {
        return (s32)ft_hook_anim(FTA_D404, FTG_ARG(a), FTG_ARG(b), FTG_ARG(c), FTG_ARG(d));
    }
    return __real_Math_pack_divmod_scaled(a, b, c, d);
}

/* Pool_free_below_entry_area's callees (Pool_free_below_entry_area.c), through ft_hook_pool */
FtPoolHook *ft_hook_pool;
#define FTP_V(K, NAME, PARAMS, CALL, A)       \
    void __real_##NAME PARAMS;                \
    void __wrap_##NAME PARAMS {               \
        if (ft_hook_pool != NULL) {           \
            ft_hook_pool(K, FTG_ARG(A));      \
        } else {                              \
            __real_##NAME CALL;               \
        }                                     \
    }
FTP_V(FTP_REF, Contact_clear_carry_links, (s32 a), (a), a)
FTP_V(FTP_187C, Pool_defer_class40_free, (u8 * rec), (rec), rec)
FTP_V(FTP_1930, Pool_defer_child_effect_free, (u8 * rec), (rec), rec)
FTP_V(FTP_18D8, Pool_defer_class60_free, (u8 * rec), (rec), rec)
FtFadeHook *ft_hook_fade;
void __real_Fog_set_far_color_and_near(s32 r, s32 g, s32 b, s32 near);
void __wrap_Fog_set_far_color_and_near(s32 r, s32 g, s32 b, s32 near) {
    if (ft_hook_fade != NULL) ft_hook_fade(r, g, b, near);
    else __real_Fog_set_far_color_and_near(r, g, b, near);
}
FTP_V(FTP_1988, Pool_release_small_effect, (u8 * rec), (rec), rec)
FTP_V(FTP_1A4C, Pool_defer_classE0_free, (u8 * rec), (rec), rec)
/* Game_zenny_add is declared s32 (gamehelpers.h: the price handlers match only so) but its production body returns nothing, so the fallback calls it as a discarded expression and returns 0 (using the
 * fallthrough value would be undefined; no caller uses the result) */
s32 __real_Game_zenny_add(s32 amount, s32 mode, s32 which);
s32 __wrap_Game_zenny_add(s32 amount, s32 mode, s32 which) {
    if (ft_gen_hook != NULL) {
        return (s32)ft_gen_hook(FTG_43294, FTG_ARG(amount), FTG_ARG(mode), FTG_ARG(which));
    }
    (void)__real_Game_zenny_add(amount, mode, which);
    return 0;
}
FTG_V(FTG_43340, Player_change_life, (s32 amount, s32 mode), (amount, mode), amount, mode, 0)
FTG_V(FTG_37594, Player_refill_selected_weapon, (void), (), 0, 0, 0)
FTG_V(FTG_39820, Camera_reset_to_player, (void), (), 0, 0, 0)
/* Stage_idx_damage.c: the two routines it hands a record number to: Stage_idx_break_record and Stage_idx_push_break_cell (C in their own unit since m7-card-t9zr: FTG_D; the production function is __real_) */
FTG_D(FTG_37818, Stage_idx_break_record, (s32 rec), (rec), rec, 0, 0)
FTG_D(FTG_37C50, Stage_idx_push_break_cell, (u16 rec), (rec), rec, 0, 0)
/* Stage_idx_break_record.c: the routine it hands the shift to (C in its own unit since m7-card-t9zr: FTG_D) */
FTG_D(FTG_37890, Stage_idx_debris, (s32 arg0, s32 arg1, s32 rec), (arg0, arg1, rec), arg0, arg1, rec)
/* Stage_idx_debris.c: the callees of the debris spawner, a hook of their own (ft_hook_debris, not the generic one: the tests of Stage_pickup_spray and the st05 handlers set that one and run the real
 * pool allocator and angle functions). The pool allocator returns a pointer; Camera_set_shake_from_distance has four arguments: the hook gets the position it points at as a (host pointer), then the first argument,
 * then the other two packed (b << 32 | c) */
FtGenHook *ft_hook_debris;
u8 *__real_Pool_take_small_effect(void);
u8 *__wrap_Pool_take_small_effect(void) {
    return ft_hook_debris != NULL ? (u8 *)(intptr_t)ft_hook_debris(FTG_31618, 0, 0, 0) : __real_Pool_take_small_effect();
}
/* Camera_set_shake_from_distance is C in its caller's unit since m7-card-t9zr (a FUNCTEST_DOUBLES entry, no --wrap reaches it): this strong definition is what every caller reaches */
void __real_Camera_set_shake_from_distance(s32 power, u32 near, u32 far, s16 *pos);
void Camera_set_shake_from_distance(s32 power, u32 near, u32 far, s16 *pos) {
    if (ft_hook_debris != NULL) {
        ft_hook_debris(FTG_398F8, FTG_ARG(pos), power, ((long long)near << 32) | far);
    } else {
        __real_Camera_set_shake_from_distance(power, near, far, pos);
    }
}
s32 __real_rcos(s32 a);
s32 __wrap_rcos(s32 a) {
    return ft_hook_debris != NULL ? (s32)ft_hook_debris(FTG_RCOS, a, 0, 0) : __real_rcos(a);
}
s32 __real_rsin(s32 a);
s32 __wrap_rsin(s32 a) {
    return ft_hook_debris != NULL ? (s32)ft_hook_debris(FTG_RSIN, a, 0, 0) : __real_rsin(a);
}
/* st05_St05_step_chase_mode.c: the block test (gamehelpers.h declares it; the wrapper pair is checked against that declaration) */
FTG_R(FTG_364B0, Chase_step_toward_player_with_yaw, (u8 * blk, u8 * obj, s32 arg2), (blk, obj, arg2), blk, obj, arg2)

/* Start_down_menu_step's callees (Start_down_menu_step.c): the generic hook again. Moji_set_call_index is called with the unnarrowed sum (gamehelpers.h declares it with an s32 parameter, the definition stores the low byte), Start_buster_bars_begin_blend, Start_choice_cycle, Start_load_bar_targets and
 * Start_buster_bars_blend are C in the same unit (FUNCTEST_DOUBLES: FTG_D) */
FTG_V(FTG_63F28, Screen_fx_stop, (s32 idx), (idx), idx, 0, 0)
FTG_V(FTG_ENQ7, Cd_enqueue_7_file, (s32 a), (a), a, 0, 0)
FTG_V(FTG_SCRFX, Screen_fx_start, (s32 slot, s32 preset_mode), (slot, preset_mode), slot, preset_mode, 0)
FTG_V(FTG_61320, Buster_levels_rebuild, (void), (), 0, 0, 0) /* func_800598C8.c: the routine after the list swap */
FTG_V(FTG_5D6E8, Hud_row_remove_object, (u8 * h), (h), h, 0, 0) /* st1d_St1d_step_burst_then_fade.c: the HUD-row removal of state 1 (FAKEMATCH C in game_800485E4.c) */
/* Start_weapon_charge_draw's callees (its test, src/pc/functest/Start_weapon_charge_draw.c): the digit drawer (asm, u32 result; value and flags share the third argument) and the sprite-table value */
u32 __real_Start_pair_digits_draw(u32 prim, u32 xy, s32 value, s32 flags);
u32 Start_pair_digits_draw(u32 prim, u32 xy, s32 value, s32 flags) {
    return ft_gen_hook != NULL ? (u32)ft_gen_hook(FTG_6227C, FTG_ARG(prim), FTG_ARG(xy), ((unsigned long long)(u32)value << 32) | (u32)flags) : __real_Start_pair_digits_draw(prim, xy, value, flags);
}
FTG_R(FTG_37604, Weapon_get_slot_max_charge, (u8 * arg0, s32 arg1), (arg0, arg1), arg0, arg1, 0)
FTG_V(FTG_5C218, Moji_set_call_index, (s32 value), (value), value, 0, 0)
FTG_D(FTG_602A4, Start_buster_bars_blend, (u32 * state_word, s32 arg1), (state_word, arg1), state_word, arg1, 0)
FTG_D(FTG_60EC0, Start_choice_cycle, (u32 * state_word), (state_word), state_word, 0, 0)
FTG_D(FTG_61840, Start_load_bar_targets, (u32 * state_word, s32 slot), (state_word, slot), state_word, slot, 0)
FTG_D(FTG_60248, Start_buster_bars_begin_blend, (u32 * state_word), (state_word), state_word, 0, 0)

/* Island_map_step's callees (Island_map_step.c): the SELECT menu's two draws (C in its own unit, include/islandmap.h: doubles); Cd_enqueue_6, Cd_is_busy and Sound_queue_command have their entries above */
/* st00's Stg_interactive_object_state (st00_Stg_interactive_object_state.c): the overlay's routines func_80106974 (C, called inside its overlay: FUNCTEST_OVL_DOUBLES, FTG_D), Stg_interactive_object_available and Stg_interactive_object_facing_test (C since m7-userpath51/57: FUNCTEST_OVL_DOUBLES, FTG_DR; they answer with the hook's value), and the main routines
 * Pool_apply_flags, Hit_queue_test, Player_post_request and Moji_start_row_message (the 4-argument ones pack the third and fourth argument into the hook's third, low half first) */
FTG_D(FTG_ST00_6974, st00__Stg_interactive_object_setup, (u8 * a), (a), a, 0, 0)
FTG_DR(FTG_ST00_73A4, st00__Stg_interactive_object_available, (StgRec * a), (a), a, 0, 0)
FTG_DR(FTG_ST00_73F0, st00__Stg_interactive_object_facing_test, (u8 * a), (a), a, 0, 0)
FTG_V(FTG_EE90, Pool_apply_flags, (s32 a, s32 b), (a, b), a, b, 0)
FTG_V(FTG_5C150, Moji_start_row_message, (s32 a, u32 b, u32 c, s32 d), (a, b, c, d), a, b, ((unsigned long long)(u32)c) | ((unsigned long long)(u32)d << 32))
FTG_V(FTG_63BC8, Player_post_request, (s32 a, s32 b, s32 c, s32 d), (a, b, c, d), a, b, ((unsigned long long)(u32)c) | ((unsigned long long)(u32)d << 32))
FTG_V(FTG_51B68, Hit_queue_test, (u8 * a, s32 b, s32 c, u32 d), (a, b, c, d), a, b, ((unsigned long long)(u32)c) | ((unsigned long long)(u32)d << 32))
FTG_D(FTG_62880, Island_map_marker_draw, (void), (), 0, 0, 0)
FTG_D(FTG_627D8, Island_map_draw, (void), (), 0, 0, 0)

/* Hud_step's callees (Hud_step.c): the update and draw routines of the HUD records, C in its own unit (include/hud.h: doubles) */
FTG_D(FTG_5C868, Hud_weapon_charge_dispatch, (u8 * rec), (rec), rec, 0, 0)
FTG_D(FTG_5C720, Hud_life_gauge_dispatch, (u8 * rec), (rec), rec, 0, 0)
FTG_D(FTG_5C9BC, Hud_draw_life_gauge, (u8 * rec), (rec), rec, 0, 0)
FTG_D(FTG_5CCF4, Hud_draw_weapon_gauge, (u8 * rec), (rec), rec, 0, 0)
FTG_D(FTG_5C978, Hud_row_update, (u8 * rec), (rec), rec, 0, 0)
FTG_D(FTG_5CEFC, Hud_draw_object_bar, (u8 * rec), (rec), rec, 0, 0)
FTG_D(FTG_5D0FC, Hud_draw_stage_health_bar, (u8 * rec), (rec), rec, 0, 0)

/* Stage_idx_apply_choices's first callee (Stage_idx_apply_choices.c): the stage 5 and 6 timers' set-up, C in game_8003B5B4.c (--wrap; its own test calls it with the hook NULL) */
FTG_V(FTG_B5B4, Stage_choice_setup, (void), (), 0, 0, 0)
/* Camera_scene_step.c: the camera steps it hands over to */
FTG_V(FTG_1E550, Camera_build_eye, (void), (), 0, 0, 0)
FTG_D(FTG_392CC, Camera_step_behind_player, (void), (), 0, 0, 0) /* C in Camera_scene_step's own unit: a FUNCTEST_DOUBLES entry */
/* st08_Stg_update_bouncing_actor.c: the record step of main and the overlay's move step */
FTG_V(FTG_33A28, Actor_anim_unpack_pose, (u8 * a), (a), a, 0, 0)
FTG_D(FTG_ST08_5B9C, st08__St08_add_actor_near_entry_raised, (StgRec * a, StgSubHit * b), (a, b), a, b, 0)

/* Support_draw_weapon_list's callees (support_Support_draw_weapon_list.c): the line draw (C in its overlay, FUNCTIONAL since m7-card-t9x: FTG_D), the model draw (main, C) and the library's matrix scale and Y rotation (they return their matrix argument) */
FTG_D(FTG_SUP_A7DC, support__Support_draw_weapon_gauge, (s32 id, s32 off, s32 flag), (id, off, flag), id, off, flag)
FTG_V(FTG_2A160, Model_draw_placed, (u8 * rec, s32 flags), (rec, flags), rec, flags, 0)
/* the library's matrix scale and Y rotation: each has its OWN hook (a NULL hook calls the library, whatever other hook is installed: st05_orb_shift runs a generic hook for its bank lookup and
 * relies on the real RotMatrixY), set only by the test that records them (support_Support_draw_weapon_list.c) */
FtScaleMat *ft_hook_ScaleMatrix;
FtRotY *ft_hook_RotMatrixY;
MATRIX *__real_ScaleMatrix(MATRIX *m, VECTOR *v);
MATRIX *__wrap_ScaleMatrix(MATRIX *m, VECTOR *v) {
    return ft_hook_ScaleMatrix != NULL ? ft_hook_ScaleMatrix(m, v) : __real_ScaleMatrix(m, v);
}
MATRIX *__real_RotMatrixY(s32 r, MATRIX *m);
MATRIX *__wrap_RotMatrixY(s32 r, MATRIX *m) {
    return ft_hook_RotMatrixY != NULL ? ft_hook_RotMatrixY(r, m) : __real_RotMatrixY(r, m);
}

/* Model drawer calls across units and within the pool walker's unit use the same recording hook (FUNCTEST_DOUBLES). */
FTG_D(FTG_28F90, Model_draw_jointed, (u8 * obj), (obj), obj, 0, 0)

/* Scene_view_draw's model block (Scene_view_draw is MATCHING; its own test is dropped): C in the same translation unit as the caller (a FUNCTEST_DOUBLES entry: FTG_D) */
FTG_D(FTG_24E94, Model_draw_block_mode1, (u8 * data, s32 depth), (data, depth), data, depth, 0)

/* Start_strip_digits_draw (the number drawer, a FUNCTEST_DOUBLES entry: C in the same unit as Start_status_strip_draw) as that test replaces it (src/pc/functest/Start_status_strip_draw.c); a NULL hook calls the production function */
FtNumDraw *ft_hook_Start_strip_digits_draw;
u32 __real_Start_strip_digits_draw(u32 prim, u32 xy, s32 value, s32 flags);
u32 Start_strip_digits_draw(u32 prim, u32 xy, s32 value, s32 flags) {
    return ft_hook_Start_strip_digits_draw != NULL ? ft_hook_Start_strip_digits_draw(prim, xy, value, flags) : __real_Start_strip_digits_draw(prim, xy, value, flags);
}

/* the two helpers of Player_start_hit_effect (src/pc/functest/Player_start_hit_effect.c): own hooks, a NULL hook calls the production function */
FtFxAlloc *ft_hook_Pool_take_child_effect_slot;
FtFxLookup *ft_hook_Nearobj_slot_take;

u8 *__real_Pool_take_child_effect_slot(void);
s32 __real_Nearobj_slot_take(u8 *fx, s32 addr);

u8 *__wrap_Pool_take_child_effect_slot(void) {
    return ft_hook_Pool_take_child_effect_slot != NULL ? ft_hook_Pool_take_child_effect_slot() : __real_Pool_take_child_effect_slot();
}

/* Nearobj_slot_take is C in its caller Player_start_hit_effect's unit now (a FUNCTEST_DOUBLES entry, no --wrap reaches it): this strong definition replaces it in the test link */
s32 Nearobj_slot_take(u8 *fx, s32 addr) {
    return ft_hook_Nearobj_slot_take != NULL ? ft_hook_Nearobj_slot_take(fx, addr) : __real_Nearobj_slot_take(fx, addr);
}

FtSub426F8 *ft_hook_Weapon_dispatch_special;
void __real_Weapon_dispatch_special(u8 *arg0);
void __wrap_Weapon_dispatch_special(u8 *arg0) {
    if (ft_hook_Weapon_dispatch_special != NULL)
        ft_hook_Weapon_dispatch_special(arg0);
    else
        __real_Weapon_dispatch_special(arg0);
}

FtSub42734 *ft_hook_Weapon_dispatch_normal;
void __real_Weapon_dispatch_normal(u8 *arg0);
void __wrap_Weapon_dispatch_normal(u8 *arg0) {
    if (ft_hook_Weapon_dispatch_normal != NULL)
        ft_hook_Weapon_dispatch_normal(arg0);
    else
        __real_Weapon_dispatch_normal(arg0);
}

FTG_DR(FTG_SHL_8A6C, shl_0d__Shl_test_player_effect_end, (StgRec *a), (a), a, 0, 0)
FTG_DR(FTG_SHL_9010, shl_0d__Shl_probe_beam_path, (StgRec *a), (a), a, 0, 0)
FTG_DR(FTG_SHL_91FC, shl_0d__Shl_test_beam_contact, (StgRec *a), (a), a, 0, 0)
FTG_D(FTG_SHL_8AB8, shl_0d__Shl_update_beam_transform, (StgRec *a), (a), a, 0, 0)
FTG_D(FTG_SHL_8D08, shl_0d__Shl_append_beam_segments, (StgRec *a), (a), a, 0, 0)
FTG_D(FTG_SHL04_8ADC, shl_04__Shl04_follow_contact_nop, (StgRec *a, s32 b), (a, b), a, b, 0)
FTG_D(FTG_SHL04_8AE4, shl_04__Shl04_update_follow_matrix, (u8 *a, SVECTOR *b), (a, b), a, b, 0)
FTG_D(FTG_SHL04_89F8, shl_04__Shl04_register_follow_collision, (void *a), (a), a, 0, 0)
void Shl04_follow_contact_nop(StgRec *, s32);
void Shl04_update_follow_matrix(u8 *, SVECTOR *);
void func_800D89F8(void *);
_Static_assert(FT_SAME_TYPE(shl_04__Shl04_follow_contact_nop, Shl04_follow_contact_nop), "shl_04 hit double type");
_Static_assert(FT_SAME_TYPE(shl_04__Shl04_update_follow_matrix, Shl04_update_follow_matrix), "shl_04 matrix double type");
_Static_assert(FT_SAME_TYPE(shl_04__Shl04_register_follow_collision, func_800D89F8), "shl_04 register double type");
s32 func_800D8A6C(StgRec *);
s32 Shl_probe_beam_path(StgRec *);
s32 Shl_test_beam_contact(StgRec *);
void func_800D8AB8(StgRec *);
void Shl_append_beam_segments(StgRec *);
_Static_assert(FT_SAME_TYPE(shl_0d__Shl_test_player_effect_end, func_800D8A6C), "shl_0d completion double type");
_Static_assert(FT_SAME_TYPE(shl_0d__Shl_probe_beam_path, Shl_probe_beam_path), "shl_0d level double type");
_Static_assert(FT_SAME_TYPE(shl_0d__Shl_test_beam_contact, Shl_test_beam_contact), "shl_0d light double type");
_Static_assert(FT_SAME_TYPE(shl_0d__Shl_update_beam_transform, func_800D8AB8), "shl_0d draw double type");
_Static_assert(FT_SAME_TYPE(shl_0d__Shl_append_beam_segments, Shl_append_beam_segments), "shl_0d step double type");
FTG_D(FTG_ST15_02B8, st15__St15_set_stage15_entry_request, (s8 a), (a), a, 0, 0)
void St15_set_stage15_entry_request(s8);
_Static_assert(FT_SAME_TYPE(st15__St15_set_stage15_entry_request, St15_set_stage15_entry_request), "st15 lookup double type");
FTG_D(FTG_ST1E_1E3C, st1e__Ending_refresh_model_and_step_actor, (StgRec * a), (a), a, 0, 0)
void func_80101E3C(StgRec *);
_Static_assert(FT_SAME_TYPE(st1e__Ending_refresh_model_and_step_actor, func_80101E3C), "st1e step double type");
/* st03's Stg_setup_area_locks (C, called by Stg_entry_setup in its own translation unit: FUNCTEST_OVL_DOUBLES; st03_Stg_entry_setup.c) */
FTG_D(FTG_ST03_7B4, st03__Stg_setup_area_locks, (void), (), 0, 0, 0)
/* st03's Stg_spawn_list_by_index and Stg_run_queued_obj_handlers (C, called by func_80100BF8 in its own translation unit: FUNCTEST_OVL_DOUBLES; st03_func_80100BF8.c) */
FTG_D(FTG_ST03_AB0, st03__Stg_spawn_list_by_index, (s32 a), (a), a, 0, 0)
FTG_D(FTG_ST03_BA0, st03__Stg_run_queued_obj_handlers, (void), (), 0, 0, 0)
/* st03's Stg_route_point_event and Stg_route_actor_hit_on_contact (C, called by Stg_route_turn_advance in its own translation unit: FUNCTEST_OVL_DOUBLES; st03_Stg_route_turn_advance.c) */
FTG_D(FTG_ST03_1524, st03__Stg_route_point_event, (StgRec * a), (a), a, 0, 0)
FTG_D(FTG_ST03_1A50, st03__Stg_route_actor_hit_on_contact, (StgMove * a), (a), a, 0, 0)
/* st12's Stg_route_point_event and Stg_route_actor_hit_on_contact (C, called by Stg_route_turn_advance in its own translation unit: FUNCTEST_OVL_DOUBLES; st12_Stg_route_turn_advance.c) */
FTG_D(FTG_ST12_70D0, st12__Stg_route_point_event, (StgRec * a), (a), a, 0, 0)
FTG_D(FTG_ST12_75FC, st12__Stg_route_actor_hit_on_contact, (StgMove * a), (a), a, 0, 0)
/* st1b's Stg_route_point_event and Stg_route_actor_hit_on_contact (C, called by Stg_route_turn_advance in its own translation unit: FUNCTEST_OVL_DOUBLES; st1b_Stg_route_turn_advance.c) */
FTG_D(FTG_ST1B_A528, st1b__Stg_route_point_event, (StgRec * a), (a), a, 0, 0)
FTG_D(FTG_ST1B_AA54, st1b__Stg_route_actor_hit_on_contact, (StgMove * a), (a), a, 0, 0)
/* st05's Stg_route_point_event and Stg_route_actor_hit_on_contact (C, called by Stg_route_turn_advance in its own translation unit: FUNCTEST_OVL_DOUBLES; st05_Stg_route_turn_advance.c) */
FTG_D(FTG_ST05_3A20, st05__Stg_route_point_event, (StgRec * a), (a), a, 0, 0)
FTG_D(FTG_ST05_3F4C, st05__Stg_route_actor_hit_on_contact, (StgMove * a), (a), a, 0, 0)
/* st08's Stg_route_point_event and Stg_route_actor_hit_on_contact (C, called by Stg_route_turn_advance in its own translation unit: FUNCTEST_OVL_DOUBLES; st08_Stg_route_turn_advance.c) */
FTG_D(FTG_ST08_B248, st08__Stg_route_point_event, (StgRec * a), (a), a, 0, 0)
FTG_D(FTG_ST08_B774, st08__Stg_route_actor_hit_on_contact, (StgMove * a), (a), a, 0, 0)
/* st19's Stg_route_point_event and Stg_route_actor_hit_on_contact (C, called by Stg_route_turn_advance in its own translation unit: FUNCTEST_OVL_DOUBLES; st19_Stg_route_turn_advance.c) */
FTG_D(FTG_ST19_B7F4, st19__Stg_route_point_event, (StgRec * a), (a), a, 0, 0)
FTG_D(FTG_ST19_BD20, st19__Stg_route_actor_hit_on_contact, (StgMove * a), (a), a, 0, 0)
/* st19's Stg_select_halfword_script_pair and Stg_select_script_pair (C, called by St19_setup_stage_entry and St19_step_phase_02_stage_request in their own translation unit: FUNCTEST_OVL_DOUBLES; st19_St19_setup_stage_entry.c, st19_St19_step_phase_02_stage_request.c) */
FTG_D(FTG_ST19_4FC4, st19__Stg_select_halfword_script_pair, (u8 * a, St19Ent * b, s32 c), (a, b, c), a, b, c)
FTG_D(FTG_ST19_1C08, st19__Stg_select_script_pair, (s32 a), (a), a, 0, 0)
/* st19's Stg_script_pair_advance_player (C, called by St19_step_phase_02_stage_request in its own translation unit: FUNCTEST_OVL_DOUBLES) */
FTG_D(FTG_ST19_1C6C, st19__Stg_script_pair_advance_player, (u8 * a), (a), a, 0, 0)
/* st19's St19_load_stage_request (C, called inside its overlay by the f10 state handlers) */
FTG_D(FTG_ST19_1B1C, st19__St19_load_stage_request, (s32 a, s32 b), (a, b), a, b, 0)
FTG_DR(FTG_ST03_2324, st03__Stg_hoverer_chase_step_zero, (u8 * a), (a), a, 0, 0)
FTG_DR(FTG_ST05_44B8, st05__Stg_hoverer_chase_step_zero, (u8 * a), (a), a, 0, 0)
FTG_DR(FTG_ST0E_6E78, st0e__Stg_hoverer_chase_step_zero, (u8 * a), (a), a, 0, 0)
FTG_DR(FTG_ST14_130C, st14__Stg_hoverer_chase_step_zero, (u8 * a), (a), a, 0, 0)
FTG_DR(FTG_ST1A_067C, st1a__Stg_hoverer_chase_step_zero, (u8 * a), (a), a, 0, 0)
/* the 372 B family's loader and row-table maker (st0d_Stg_aim_state_start.c); the row-table maker returns a record pointer, so its double returns the hook's value as a pointer */
FTG_D(FTG_ST0D_4800, st0d__Stg_aim_load_path_step, (u8 * a, u8 * b), (a, b), a, b, 0)
FTG_D(FTG_ST0B_23C0, st0b__Stg_aim_load_path_step, (u8 * a, u8 * b), (a, b), a, b, 0)
u8 *__real_st0d__Stg_rowtab_create(u8 *owner, s8 count, s32 first);
u8 *st0d__Stg_rowtab_create(u8 *owner, s8 count, s32 first) {
    return ft_gen_hook != NULL ? (u8 *)(intptr_t)ft_gen_hook(FTG_ST0D_ROWTAB, FTG_ARG(owner), FTG_ARG(count), FTG_ARG(first)) : __real_st0d__Stg_rowtab_create(owner, count, first);
}
u8 *__real_st0b__Stg_rowtab_create(u8 *owner, s8 count, s32 first);
u8 *st0b__Stg_rowtab_create(u8 *owner, s8 count, s32 first) {
    return ft_gen_hook != NULL ? (u8 *)(intptr_t)ft_gen_hook(FTG_ST0B_ROWTAB, FTG_ARG(owner), FTG_ARG(count), FTG_ARG(first)) : __real_st0b__Stg_rowtab_create(owner, count, first);
}

/* Contact_probe_actor (the hit probe of an actor record, game_800485E4.c: cross-object) as st1a's Stg_enemy_shot_fly_aimed test replaces it (st1a_Stg_enemy_shot_fly_aimed.c); NULL (every other test) calls the production function */
s32 __wrap_Contact_probe_actor(u8 *rec) {
    return ft_hook_Contact_probe_actor != NULL ? ft_hook_Contact_probe_actor(rec) : __real_Contact_probe_actor(rec);
}

FtEffect430C *ft_hook_Nearobj_append_pair;
FtNearPair *ft_hook_near_pair;
s32 __real_Nearobj_append_pair(u8 *a, s32 b, u8 *a2, s32 b2, s32 c, s32 d, s32 e, u8 *f, s32 g, s32 h, s32 i);
s32 __wrap_Nearobj_append_pair(u8 *a, s32 b, u8 *a2, s32 b2, s32 c, s32 d, s32 e, u8 *f, s32 g, s32 h, s32 i) {
    if (ft_hook_Nearobj_append_pair) return ft_hook_Nearobj_append_pair(a, b, a2, b2, c, d, e, f, g, h, i);
    if (ft_hook_near_pair) return ft_hook_near_pair(a, b, a2, b2, c, d, e, f, g, h, i);
    return __real_Nearobj_append_pair(a, b, a2, b2, c, d, e, f, g, h, i);
}
_Static_assert(FT_SAME_TYPE(__wrap_Nearobj_append_pair, Nearobj_append_pair), "near pair wrapper type");

FtEffect41BC *ft_hook_Nearobj_append_single;
FtSt06SubStep *ft_hook_st06_Stg_step_model_row_halfword_script_pair_2A_40;
FtSt0eAngleTarget *ft_hook_st0e_Stg_leaper_pick_action;
void __real_st0e__Stg_leaper_pick_action(StgRec *rec);
void st0e__Stg_leaper_pick_action(StgRec *rec) {
    if (ft_hook_st0e_Stg_leaper_pick_action) ft_hook_st0e_Stg_leaper_pick_action(rec);
    else __real_st0e__Stg_leaper_pick_action(rec);
}
FtSt19SubStep *ft_hook_st19_Stg_init_script_pair_cursor;
void __real_st19__Stg_init_script_pair_cursor(void *rec, St19Rec14 *sub, s32 mode);
void st19__Stg_init_script_pair_cursor(void *rec, St19Rec14 *sub, s32 mode) {
    if (ft_hook_st19_Stg_init_script_pair_cursor) ft_hook_st19_Stg_init_script_pair_cursor(rec, sub, mode);
    else __real_st19__Stg_init_script_pair_cursor(rec, sub, mode);
}
void __real_st06__Stg_step_model_row_halfword_script_pair_2A_40(void *rec, void *sub);
void st06__Stg_step_model_row_halfword_script_pair_2A_40(void *rec, void *sub) {
    if (ft_hook_st06_Stg_step_model_row_halfword_script_pair_2A_40) ft_hook_st06_Stg_step_model_row_halfword_script_pair_2A_40(rec, sub);
    else __real_st06__Stg_step_model_row_halfword_script_pair_2A_40(rec, sub);
}
s32 __real_Nearobj_append_single(u8 *a, s32 b, s32 c, s32 d, s32 e, u8 *f, s32 g, s32 h, s32 i);
s32 __wrap_Nearobj_append_single(u8 *a, s32 b, s32 c, s32 d, s32 e, u8 *f, s32 g, s32 h, s32 i) {
    return ft_hook_Nearobj_append_single != NULL ? ft_hook_Nearobj_append_single(a, b, c, d, e, f, g, h, i) : __real_Nearobj_append_single(a, b, c, d, e, f, g, h, i);
}

/* the callees of Contact_test_object (Contact_test_object.c): own hooks, a NULL hook calls the production function (the three helpers are asm: their `__real_` is the stub) */
FtHitProbe *ft_hook_Contact_probe_floor;
FtHitPre *ft_hook_Contact_carry_position;
FtHitMove *ft_hook_Contact_push_out;
FtRotYXZ *ft_hook_RotMatrixYXZ;
FtApplyRot *ft_hook_Math_rotate_point_about_pivot;
FtCut *ft_hook_Map_part_slope_height;
FtRot *ft_hook_RotMatrix;
FtApplyMatrix *ft_hook_ApplyMatrix;
VECTOR *__real_ApplyMatrix(MATRIX *m, SVECTOR *v, VECTOR *out);
VECTOR *__wrap_ApplyMatrix(MATRIX *m, SVECTOR *v, VECTOR *out) {
    return ft_hook_ApplyMatrix != NULL ? ft_hook_ApplyMatrix(m, v, out) : __real_ApplyMatrix(m, v, out);
}
FtMulMatrix *ft_hook_MulMatrix;
FtMulMatrix *ft_hook_MulMatrix2;
MATRIX *__real_MulMatrix2(MATRIX *a, MATRIX *b);
MATRIX *__wrap_MulMatrix2(MATRIX *a, MATRIX *b) {
    return ft_hook_MulMatrix2 ? ft_hook_MulMatrix2(a, b) : __real_MulMatrix2(a, b);
}
MATRIX *__real_MulMatrix(MATRIX *a, MATRIX *b);
MATRIX *__wrap_MulMatrix(MATRIX *a, MATRIX *b) {
    return ft_hook_MulMatrix != NULL ? ft_hook_MulMatrix(a, b) : __real_MulMatrix(a, b);
}

MATRIX *__real_RotMatrix(SVECTOR *r, MATRIX *m);
void __real_Map_part_slope_height(s16 *box, u16 arg1);

void __real_RotMatrixYXZ(SVECTOR *r, MATRIX *m);
void __real_Math_rotate_point_about_pivot(MATRIX *m, VECTOR *a, VECTOR *b);
s32 __real_Contact_probe_floor(u32 target, u32 obj, s32 *vec, s32 flag, u32 mode);
void __real_Contact_carry_position(u32 obj, u32 target, s32 *v1, s32 *v2, s32 *cur, s32 *sav);
s32 __real_Contact_push_out(u32 obj, s32 *object_pos, s32 *cur, s32 *sav, s32 flag, u32 mode);

/* Contact_probe_floor is C in Contact_test_object's translation unit (a FUNCTEST_DOUBLES entry, like Math_steer_direction): this strong definition is what every caller reaches, the hook when a
 * test sets one, else the production function (kept as __real_Contact_probe_floor) */
s32 Contact_probe_floor(u32 target, u32 obj, s32 *vec, s32 flag, u32 mode) {
    return ft_hook_Contact_probe_floor != NULL ? ft_hook_Contact_probe_floor(target, obj, vec, flag, mode) : __real_Contact_probe_floor(target, obj, vec, flag, mode);
}

/* Contact_carry_position is C in Contact_test_object's translation unit since m7-card-t9n (a FUNCTEST_DOUBLES entry like Contact_probe_floor): a strong definition, the hook when a test sets one, else the production function */
void Contact_carry_position(u32 obj, u32 target, s32 *v1, s32 *v2, s32 *cur, s32 *sav) {
    if (ft_hook_Contact_carry_position != NULL) {
        ft_hook_Contact_carry_position(obj, target, v1, v2, cur, sav);
    } else {
        __real_Contact_carry_position(obj, target, v1, v2, cur, sav);
    }
}

/* Contact_push_out is C in Contact_test_object's translation unit since m7-card-t9o (a FUNCTEST_DOUBLES entry like Contact_carry_position): a strong definition, the hook when a test sets one, else the production
 * function */
s32 Contact_push_out(u32 obj, s32 *object_pos, s32 *cur, s32 *sav, s32 flag, u32 mode) {
    return ft_hook_Contact_push_out != NULL ? ft_hook_Contact_push_out(obj, object_pos, cur, sav, flag, mode) : __real_Contact_push_out(obj, object_pos, cur, sav, flag, mode);
}

/* Map_part_collide (the collision of the working position with one box part) is C in the same translation unit as its callers Contact_push_out and Map_collide_move (a FUNCTEST_DOUBLES entry): the strong
 * definition here forwards to the production body unless Contact_push_out's test sets a recording hook */
FtBdc8 *ft_hook_Map_part_collide;
s32 __real_Map_part_collide(s16 *box, u32 type, s32 res);
s32 Map_part_collide(s16 *box, u32 type, s32 res) {
    return ft_hook_Map_part_collide != NULL ? ft_hook_Map_part_collide(box, type, res) : __real_Map_part_collide(box, type, res);
}

/* Map_part_slope_height is C in the same translation unit as its callers Contact_probe_floor and the box walks (a FUNCTEST_DOUBLES entry): the strong definition here forwards to the production body */
void Map_part_slope_height(s16 *box, u16 arg1) {
    if (ft_hook_Map_part_slope_height != NULL) {
        ft_hook_Map_part_slope_height(box, arg1);
    } else {
        __real_Map_part_slope_height(box, arg1);
    }
}

MATRIX *__wrap_RotMatrix(SVECTOR *r, MATRIX *m) {
    return ft_hook_RotMatrix != NULL ? ft_hook_RotMatrix(r, m) : __real_RotMatrix(r, m);
}

void __wrap_RotMatrixYXZ(SVECTOR *r, MATRIX *m) {
    if (ft_hook_RotMatrixYXZ != NULL) {
        ft_hook_RotMatrixYXZ(r, m);
    } else {
        __real_RotMatrixYXZ(r, m);
    }
}

void __wrap_Math_rotate_point_about_pivot(MATRIX *m, VECTOR *a, VECTOR *b) {
    if (ft_hook_Math_rotate_point_about_pivot != NULL) {
        ft_hook_Math_rotate_point_about_pivot(m, a, b);
    } else {
        __real_Math_rotate_point_about_pivot(m, a, b);
    }
}

/* Every `__real_` and `__wrap_` entry point has the production type: the compiler compares each with the declaration the definition and its callers share (actorhelpers.h,
 * mojislot.h, movecheck.h, scene.h, stgmove.h, stgqueue.h). The recording hooks (wraps.h) are their own interface; the wrappers convert the arguments at that boundary.
 * Math_steer_direction and Stage_hed_find_node are defined here under the production name (a conflicting type is a compile error); st05's Stg_bind_window_node_to_tile (C, in an overlay, a FUNCTEST_OVL_DOUBLES entry) is `void (void)` like its production definition. */
_Static_assert(FT_SAME_TYPE(__real_Map_probe_move_blocked, Map_probe_move_blocked), "__real_Map_probe_move_blocked vs its declaration");
_Static_assert(FT_SAME_TYPE(__wrap_Map_probe_move_blocked, Map_probe_move_blocked), "__wrap_Map_probe_move_blocked vs its declaration");
_Static_assert(FT_SAME_TYPE(__real_Actor_probe_player_direction, Actor_probe_player_direction), "__real_Actor_probe_player_direction vs its declaration");
_Static_assert(FT_SAME_TYPE(__wrap_Actor_probe_player_direction, Actor_probe_player_direction), "__wrap_Actor_probe_player_direction vs its declaration");
_Static_assert(FT_SAME_TYPE(__real_Stage_pickup_drop_row, Stage_pickup_drop_row), "__real_Stage_pickup_drop_row vs its declaration");
_Static_assert(FT_SAME_TYPE(__wrap_Stage_pickup_drop_row, Stage_pickup_drop_row), "__wrap_Stage_pickup_drop_row vs its declaration");
_Static_assert(FT_SAME_TYPE(__real_Sce_flag_test, Sce_flag_test), "__real_Sce_flag_test vs its declaration");
_Static_assert(FT_SAME_TYPE(__wrap_Sce_flag_test, Sce_flag_test), "__wrap_Sce_flag_test vs its declaration");
_Static_assert(FT_SAME_TYPE(__real_Backdrop_load_layers, Backdrop_load_layers), "__real_Backdrop_load_layers vs its declaration");
_Static_assert(FT_SAME_TYPE(__wrap_Backdrop_load_layers, Backdrop_load_layers), "__wrap_Backdrop_load_layers vs its declaration");
_Static_assert(FT_SAME_TYPE(__real_Map_cell_tile, Map_cell_tile), "__real_Map_cell_tile vs its declaration");
_Static_assert(FT_SAME_TYPE(__wrap_Map_cell_tile, Map_cell_tile), "__wrap_Map_cell_tile vs its declaration");
_Static_assert(FT_SAME_TYPE(__real_Stage_idx_swap_node, Stage_idx_swap_node), "__real_Stage_idx_swap_node vs its declaration");
_Static_assert(FT_SAME_TYPE(__wrap_Stage_idx_swap_node, Stage_idx_swap_node), "__wrap_Stage_idx_swap_node vs its declaration");
_Static_assert(FT_SAME_TYPE(__real_Stage_spawn_entry_list, Stage_spawn_entry_list), "__real_Stage_spawn_entry_list vs its declaration");
_Static_assert(FT_SAME_TYPE(__wrap_Stage_spawn_entry_list, Stage_spawn_entry_list), "__wrap_Stage_spawn_entry_list vs its declaration");
_Static_assert(FT_SAME_TYPE(__real_Scene_apply_environment, Scene_apply_environment), "__real_Scene_apply_environment vs its declaration");
_Static_assert(FT_SAME_TYPE(__wrap_Scene_apply_environment, Scene_apply_environment), "__wrap_Scene_apply_environment vs its declaration");
_Static_assert(FT_SAME_TYPE(__real_Start_strip_digits_draw, Start_strip_digits_draw), "__real_Start_strip_digits_draw vs its declaration");
_Static_assert(FT_SAME_TYPE(FtNumDraw, Start_strip_digits_draw), "FtNumDraw (ft_hook_Start_strip_digits_draw) vs Start_strip_digits_draw");
_Static_assert(FT_SAME_TYPE(__real_Pool_take_child_effect_slot, Pool_take_child_effect_slot), "__real_Pool_take_child_effect_slot vs its declaration");
_Static_assert(FT_SAME_TYPE(__wrap_Pool_take_child_effect_slot, Pool_take_child_effect_slot), "__wrap_Pool_take_child_effect_slot vs its declaration");
_Static_assert(FT_SAME_TYPE(__real_Nearobj_slot_take, Nearobj_slot_take), "__real_Nearobj_slot_take vs its declaration");
_Static_assert(FT_SAME_TYPE(*ft_hook_Nearobj_slot_take, Nearobj_slot_take), "the lookup hook vs the declaration of Nearobj_slot_take");
_Static_assert(FT_SAME_TYPE(__real_Map_overlay_select_stage_row, Map_overlay_select_stage_row), "__real_Map_overlay_select_stage_row vs its declaration");
_Static_assert(FT_SAME_TYPE(__wrap_Map_overlay_select_stage_row, Map_overlay_select_stage_row), "__wrap_Map_overlay_select_stage_row vs its declaration");
_Static_assert(FT_SAME_TYPE(__real_Scene_apply_area_lock_rows, Scene_apply_area_lock_rows), "__real_Scene_apply_area_lock_rows vs its declaration");
_Static_assert(FT_SAME_TYPE(__wrap_Scene_apply_area_lock_rows, Scene_apply_area_lock_rows), "__wrap_Scene_apply_area_lock_rows vs its declaration");
_Static_assert(FT_SAME_TYPE(__real_Actor_move_by_heading, Actor_move_by_heading), "__real_Actor_move_by_heading vs its declaration");
_Static_assert(FT_SAME_TYPE(__wrap_Actor_move_by_heading, Actor_move_by_heading), "__wrap_Actor_move_by_heading vs its declaration");
_Static_assert(FT_SAME_TYPE(__real_Position_add_rotated_offset, Position_add_rotated_offset), "__real_Position_add_rotated_offset vs its declaration");
_Static_assert(FT_SAME_TYPE(__wrap_Position_add_rotated_offset, Position_add_rotated_offset), "__wrap_Position_add_rotated_offset vs its declaration");
_Static_assert(FT_SAME_TYPE(*ft_hook_Position_add_rotated_offset, Position_add_rotated_offset), "the position hook vs the declaration of Position_add_rotated_offset");
_Static_assert(FT_SAME_TYPE(__real_Memory_copy_blocks32, Memory_copy_blocks32), "__real_Memory_copy_blocks32 vs its declaration");
_Static_assert(FT_SAME_TYPE(__wrap_Memory_copy_blocks32, Memory_copy_blocks32), "__wrap_Memory_copy_blocks32 vs its declaration");
_Static_assert(FT_SAME_TYPE(*ft_hook_Memory_copy_blocks32, Memory_copy_blocks32), "the block copy hook vs the declaration of Memory_copy_blocks32");
_Static_assert(FT_SAME_TYPE(__real_Contact_move_actor, Contact_move_actor), "__real_Contact_move_actor vs its declaration");
_Static_assert(FT_SAME_TYPE(__wrap_Contact_move_actor, Contact_move_actor), "__wrap_Contact_move_actor vs its declaration");
_Static_assert(FT_SAME_TYPE(__real_Nearobj_append_single, Nearobj_append_single), "__real_Nearobj_append_single vs its declaration");
_Static_assert(FT_SAME_TYPE(__wrap_Nearobj_append_single, Nearobj_append_single), "__wrap_Nearobj_append_single vs its declaration");
_Static_assert(FT_SAME_TYPE(__real_Contact_probe_actor, Contact_probe_actor), "__real_Contact_probe_actor vs its declaration");
_Static_assert(FT_SAME_TYPE(__wrap_Contact_probe_actor, Contact_probe_actor), "__wrap_Contact_probe_actor vs its declaration");
_Static_assert(FT_SAME_TYPE(__real_Record_height_probe, Record_height_probe), "__real_Record_height_probe vs its declaration");
_Static_assert(FT_SAME_TYPE(__wrap_Record_height_probe, Record_height_probe), "__wrap_Record_height_probe vs its declaration");
_Static_assert(FT_SAME_TYPE(__real_Map_probe_floor, Map_probe_floor), "__real_Map_probe_floor vs its declaration");
_Static_assert(FT_SAME_TYPE(__wrap_Map_probe_floor, Map_probe_floor), "__wrap_Map_probe_floor vs its declaration");
_Static_assert(FT_SAME_TYPE(*ft_hook_Map_probe_floor, Map_probe_floor), "the height hook vs the declaration of Map_probe_floor");
_Static_assert(FT_SAME_TYPE(__real_Sound_queue_command_at, Sound_queue_command_at), "__real_Sound_queue_command_at vs its declaration");
_Static_assert(FT_SAME_TYPE(__wrap_Sound_queue_command_at, Sound_queue_command_at), "__wrap_Sound_queue_command_at vs its declaration");
_Static_assert(FT_SAME_TYPE(__real_Bearing_step_yaw, Bearing_step_yaw), "__real_Bearing_step_yaw vs its declaration");
_Static_assert(FT_SAME_TYPE(__wrap_Bearing_step_yaw, Bearing_step_yaw), "__wrap_Bearing_step_yaw vs its declaration");
_Static_assert(FT_SAME_TYPE(__real_Mesh_draw_indexed_colours, Mesh_draw_indexed_colours), "__real_Mesh_draw_indexed_colours vs its declaration");
_Static_assert(FT_SAME_TYPE(*ft_hook_Mesh_draw_indexed_colours, Mesh_draw_indexed_colours), "the list drawer's hook vs the declaration of Mesh_draw_indexed_colours");
_Static_assert(FT_SAME_TYPE(__real_Model_draw_jointed_block, Model_draw_jointed_block), "__real_Model_draw_jointed_block vs its declaration");
_Static_assert(FT_SAME_TYPE(*ft_hook_Model_draw_jointed_block, Model_draw_jointed_block), "the block drawer's hook vs the declaration of Model_draw_jointed_block");
_Static_assert(FT_SAME_TYPE(__real_Mesh_draw_sequential_colours, Mesh_draw_sequential_colours), "__real_Mesh_draw_sequential_colours vs its declaration");
_Static_assert(FT_SAME_TYPE(*ft_hook_Mesh_draw_sequential_colours, Mesh_draw_sequential_colours), "the second list drawer's hook vs the declaration of Mesh_draw_sequential_colours");
void Pool_defer_classC0_free(u8 *rec);
_Static_assert(FT_SAME_TYPE(__real_Pool_defer_classC0_free, Pool_defer_classC0_free), "__real_Pool_defer_classC0_free type");
_Static_assert(FT_SAME_TYPE(__wrap_Pool_defer_classC0_free, Pool_defer_classC0_free), "__wrap_Pool_defer_classC0_free type");
_Static_assert(FT_SAME_TYPE(*ft_hook_Pool_defer_classC0_free, Pool_defer_classC0_free), "Pool_defer_classC0_free hook type");
_Static_assert(FT_SAME_TYPE(__real_Pool_defer_class20_free, Pool_defer_class20_free), "__real_Pool_defer_class20_free vs its declaration");
_Static_assert(FT_SAME_TYPE(__wrap_Bearing_turn_quadrant, __real_Bearing_turn_quadrant), "__wrap_Bearing_turn_quadrant vs __real_Bearing_turn_quadrant");
_Static_assert(FT_SAME_TYPE(__wrap_Pool_defer_class20_free, Pool_defer_class20_free), "__wrap_Pool_defer_class20_free vs its declaration");
_Static_assert(FT_SAME_TYPE(*ft_hook_Pool_defer_class20_free, Pool_defer_class20_free), "the free hook vs the declaration of Pool_defer_class20_free");
_Static_assert(FT_SAME_TYPE(__real_Pool_take_class60_actor, Pool_take_class60_actor), "__real_Pool_take_class60_actor vs its declaration");
_Static_assert(FT_SAME_TYPE(__wrap_Pool_take_class60_actor, Pool_take_class60_actor), "__wrap_Pool_take_class60_actor vs its declaration");
_Static_assert(FT_SAME_TYPE(__real_Moji_start_stage_message, Moji_start_stage_message), "__real_Moji_start_stage_message vs its declaration");
_Static_assert(FT_SAME_TYPE(__wrap_Moji_start_stage_message, Moji_start_stage_message), "__wrap_Moji_start_stage_message vs its declaration");
_Static_assert(FT_SAME_TYPE(__real_Moji_start_slot_message, Moji_start_slot_message), "__real_Moji_start_slot_message vs its declaration");
/* the SUPPORT doubles and stand-ins of the step tests (support.h's types); __real_ is the production body of an overlay double */
_Static_assert(FT_SAME_TYPE(support__Support_draw_frame, Support_draw_fn), "support__Support_draw_frame vs Support_draw_fn");
_Static_assert(FT_SAME_TYPE(__real_support__Support_draw_frame, Support_draw_fn), "__real_support__Support_draw_frame vs Support_draw_fn");
_Static_assert(FT_SAME_TYPE(support__Support_interpolate_view, Support_step_fn), "support__Support_interpolate_view vs Support_step_fn");
_Static_assert(FT_SAME_TYPE(__real_support__Support_interpolate_view, Support_step_fn), "__real_support__Support_interpolate_view vs Support_step_fn");
_Static_assert(FT_SAME_TYPE(support__Support_data_save_step, Support_step_fn), "support__Support_data_save_step vs Support_step_fn");
_Static_assert(FT_SAME_TYPE(__real_support__Support_data_save_step, Support_step_fn), "__real_support__Support_data_save_step vs Support_step_fn");
_Static_assert(FT_SAME_TYPE(support__Support_roll_menu_talk, Support_step_fn), "support__Support_roll_menu_talk vs Support_step_fn");
_Static_assert(FT_SAME_TYPE(support__Support_roll_weapons_menu, Support_step_fn), "support__Support_roll_weapons_menu vs Support_step_fn");
_Static_assert(FT_SAME_TYPE(support__Support_roll_item_menu, Support_step_fn), "support__Support_roll_item_menu vs Support_step_fn");
_Static_assert(FT_SAME_TYPE(support__Support_roll_car_menu, Support_step_fn), "support__Support_roll_car_menu vs Support_step_fn");
_Static_assert(FT_SAME_TYPE(__real_Math_steer_direction, Math_steer_direction), "__real_Math_steer_direction vs its declaration");
_Static_assert(FT_SAME_TYPE(__real_Player_start_hit_effect, Player_start_hit_effect), "__real_Player_start_hit_effect vs its declaration");
_Static_assert(FT_SAME_TYPE(__real_Weapon_dispatch_normal, Weapon_dispatch_normal), "__real_Weapon_dispatch_normal vs its declaration");
_Static_assert(FT_SAME_TYPE(__wrap_Weapon_dispatch_normal, Weapon_dispatch_normal), "__wrap_Weapon_dispatch_normal vs its declaration");
_Static_assert(FT_SAME_TYPE(__real_Weapon_dispatch_special, Weapon_dispatch_special), "__real_Weapon_dispatch_special vs its declaration");
_Static_assert(FT_SAME_TYPE(__wrap_Weapon_dispatch_special, Weapon_dispatch_special), "__wrap_Weapon_dispatch_special vs its declaration");
_Static_assert(FT_SAME_TYPE(ft_real_Stage_hed_find_node, Stage_hed_find_node), "ft_real_Stage_hed_find_node vs its declaration");
_Static_assert(FT_SAME_TYPE(__real_Contact_probe_floor, Contact_probe_floor), "__real_Contact_probe_floor vs its declaration");
_Static_assert(FT_SAME_TYPE(__real_Contact_carry_position, Contact_carry_position), "__real_Contact_carry_position vs its declaration");
_Static_assert(FT_SAME_TYPE(__real_Contact_push_out, Contact_push_out), "__real_Contact_push_out vs its declaration");
_Static_assert(FT_SAME_TYPE(__real_Map_part_collide, Map_part_collide), "__real_Map_part_collide vs its declaration");
_Static_assert(FT_SAME_TYPE(__real_Map_part_slope_height, Map_part_slope_height), "__real_Map_part_slope_height vs its declaration");
_Static_assert(FT_SAME_TYPE(__real_RotMatrix, RotMatrix), "__real_RotMatrix vs its declaration");
_Static_assert(FT_SAME_TYPE(__real_ApplyMatrix, ApplyMatrix), "__real_ApplyMatrix vs its declaration");
_Static_assert(FT_SAME_TYPE(__wrap_ApplyMatrix, ApplyMatrix), "__wrap_ApplyMatrix vs its declaration");
_Static_assert(FT_SAME_TYPE(__real_MulMatrix, MulMatrix), "__real_MulMatrix vs its declaration");
_Static_assert(FT_SAME_TYPE(__wrap_MulMatrix, MulMatrix), "__wrap_MulMatrix vs its declaration");
_Static_assert(FT_SAME_TYPE(__wrap_RotMatrix, RotMatrix), "__wrap_RotMatrix vs its declaration");
_Static_assert(FT_SAME_TYPE(__real_RotMatrixYXZ, RotMatrixYXZ), "__real_RotMatrixYXZ vs its declaration");
_Static_assert(FT_SAME_TYPE(__wrap_RotMatrixYXZ, RotMatrixYXZ), "__wrap_RotMatrixYXZ vs its declaration");
_Static_assert(FT_SAME_TYPE(__real_Math_rotate_point_about_pivot, Math_rotate_point_about_pivot), "__real_Math_rotate_point_about_pivot vs its declaration");
_Static_assert(FT_SAME_TYPE(__wrap_Math_rotate_point_about_pivot, Math_rotate_point_about_pivot), "__wrap_Math_rotate_point_about_pivot vs its declaration");

/* the sound request's entry points have the production type (actorhelpers.h) */
_Static_assert(FT_SAME_TYPE(__real_Sound_queue_command, Sound_queue_command), "__real_Sound_queue_command vs its declaration");
_Static_assert(FT_SAME_TYPE(__wrap_Sound_queue_command, Sound_queue_command), "__wrap_Sound_queue_command vs its declaration");

/* the new wrappers with a shared declaration (cdqueue.h, sndseq.h, gamehelpers.h) have its type */
_Static_assert(FT_SAME_TYPE(__real_Screen_fx_clear_slots, Screen_fx_clear_slots), "__real_Screen_fx_clear_slots vs its declaration");
_Static_assert(FT_SAME_TYPE(__wrap_Screen_fx_clear_slots, Screen_fx_clear_slots), "__wrap_Screen_fx_clear_slots vs its declaration");
_Static_assert(FT_SAME_TYPE(__real_Fade_start_task, Fade_start_task), "__real_Fade_start_task vs its declaration");
_Static_assert(FT_SAME_TYPE(__wrap_Fade_start_task, Fade_start_task), "__wrap_Fade_start_task vs its declaration");
_Static_assert(FT_SAME_TYPE(__real_Thread_exit, Thread_exit), "__real_Thread_exit vs its declaration");
_Static_assert(FT_SAME_TYPE(__real_Light_bake_item_faces, Light_bake_item_faces), "__real_Light_bake_item_faces vs its declaration");
_Static_assert(FT_SAME_TYPE(__real_SetBackColor, SetBackColor), "__real_SetBackColor vs its declaration");
_Static_assert(FT_SAME_TYPE(__real_SetLightMatrix, SetLightMatrix), "__real_SetLightMatrix vs its declaration");
_Static_assert(FT_SAME_TYPE(__real_SetColorMatrix, SetColorMatrix), "__real_SetColorMatrix vs its declaration");
_Static_assert(FT_SAME_TYPE(__wrap_SetBackColor, SetBackColor), "__wrap_SetBackColor vs its declaration");
_Static_assert(FT_SAME_TYPE(__wrap_SetLightMatrix, SetLightMatrix), "__wrap_SetLightMatrix vs its declaration");
_Static_assert(FT_SAME_TYPE(__wrap_SetColorMatrix, SetColorMatrix), "__wrap_SetColorMatrix vs its declaration");
_Static_assert(FT_SAME_TYPE(__wrap_Thread_exit, Thread_exit), "__wrap_Thread_exit vs its declaration");
_Static_assert(FT_SAME_TYPE(__real_Cd_enqueue_6, Cd_enqueue_6), "__real_Cd_enqueue_6 vs its declaration");
_Static_assert(FT_SAME_TYPE(__real_Cd_enqueue_4_id, Cd_enqueue_4_id), "__real_Cd_enqueue_4_id vs its declaration");
_Static_assert(FT_SAME_TYPE(__wrap_Cd_enqueue_6, Cd_enqueue_6), "__wrap_Cd_enqueue_6 vs its declaration");
_Static_assert(FT_SAME_TYPE(__real_Player_change_life, Player_change_life), "__real_Player_change_life vs its declaration");
_Static_assert(FT_SAME_TYPE(__wrap_Player_change_life, Player_change_life), "__wrap_Player_change_life vs its declaration");
_Static_assert(FT_SAME_TYPE(__real_Moji_set_call_index, Moji_set_call_index), "__real_Moji_set_call_index vs its declaration");
_Static_assert(FT_SAME_TYPE(__wrap_Moji_set_call_index, Moji_set_call_index), "__wrap_Moji_set_call_index vs its declaration");
_Static_assert(FT_SAME_TYPE(__real_Screen_fx_stop, Screen_fx_stop), "__real_Screen_fx_stop vs its declaration");
_Static_assert(FT_SAME_TYPE(__wrap_Screen_fx_stop, Screen_fx_stop), "__wrap_Screen_fx_stop vs its declaration");
_Static_assert(FT_SAME_TYPE(__real_Cd_enqueue_7_file, Cd_enqueue_7_file), "__real_Cd_enqueue_7_file vs its declaration");
_Static_assert(FT_SAME_TYPE(__wrap_Cd_enqueue_7_file, Cd_enqueue_7_file), "__wrap_Cd_enqueue_7_file vs its declaration");
_Static_assert(FT_SAME_TYPE(__real_Screen_fx_start, Screen_fx_start), "__real_Screen_fx_start vs its declaration");
_Static_assert(FT_SAME_TYPE(__wrap_Screen_fx_start, Screen_fx_start), "__wrap_Screen_fx_start vs its declaration");
_Static_assert(FT_SAME_TYPE(__real_Buster_levels_rebuild, Buster_levels_rebuild), "__real_Buster_levels_rebuild vs its declaration");
_Static_assert(FT_SAME_TYPE(__wrap_Buster_levels_rebuild, Buster_levels_rebuild), "__wrap_Buster_levels_rebuild vs its declaration");
_Static_assert(FT_SAME_TYPE(__real_Start_pair_digits_draw, Start_pair_digits_draw), "__real_Start_pair_digits_draw vs its declaration");

_Static_assert(FT_SAME_TYPE(__real_Weapon_get_slot_max_charge, Weapon_get_slot_max_charge), "__real_Weapon_get_slot_max_charge vs its declaration");
_Static_assert(FT_SAME_TYPE(__wrap_Weapon_get_slot_max_charge, Weapon_get_slot_max_charge), "__wrap_Weapon_get_slot_max_charge vs its declaration");
_Static_assert(FT_SAME_TYPE(__real_Start_buster_bars_blend, Start_buster_bars_blend), "__real_Start_buster_bars_blend vs its declaration");
_Static_assert(FT_SAME_TYPE(__real_Start_choice_cycle, Start_choice_cycle), "__real_Start_choice_cycle vs its declaration");
_Static_assert(FT_SAME_TYPE(__real_Start_load_bar_targets, Start_load_bar_targets), "__real_Start_load_bar_targets vs its declaration");
_Static_assert(FT_SAME_TYPE(__real_Start_buster_bars_begin_blend, Start_buster_bars_begin_blend), "__real_Start_buster_bars_begin_blend vs its declaration");
_Static_assert(FT_SAME_TYPE(__real_Cd_wait_idle, Cd_wait_idle), "__real_Cd_wait_idle vs its declaration");
_Static_assert(FT_SAME_TYPE(__wrap_Cd_wait_idle, Cd_wait_idle), "__wrap_Cd_wait_idle vs its declaration");
_Static_assert(FT_SAME_TYPE(__real_Scene_view_draw, Scene_view_draw), "__real_Scene_view_draw vs its declaration");
_Static_assert(FT_SAME_TYPE(__wrap_Scene_view_draw, Scene_view_draw), "__wrap_Scene_view_draw vs its declaration");
_Static_assert(FT_SAME_TYPE(__real_Model_draw_jointed, Model_draw_jointed), "__real_Model_draw_jointed vs its declaration");
_Static_assert(FT_SAME_TYPE(__real_Camera_build_orbit_matrix, Camera_build_orbit_matrix), "__real_Camera_build_orbit_matrix vs its declaration");
_Static_assert(FT_SAME_TYPE(__real_Model_draw_block_mode1, Model_draw_block_mode1), "__real_Model_draw_block_mode1 vs its declaration");
_Static_assert(FT_SAME_TYPE(Model_draw_block_mode1, __real_Model_draw_block_mode1), "Model_draw_block_mode1 (the double) vs its declaration");
_Static_assert(FT_SAME_TYPE(*ft_hook_Camera_build_orbit_matrix, Camera_build_orbit_matrix), "FtCamAim vs Camera_build_orbit_matrix");
_Static_assert(FT_SAME_TYPE(__real_Map_cell_cull, Map_cell_cull), "__real_Map_cell_cull vs its declaration");
_Static_assert(FT_SAME_TYPE(*ft_hook_Map_cell_cull, Map_cell_cull), "FtMapCull vs Map_cell_cull");
_Static_assert(FT_SAME_TYPE(__real_Map_scan_columns, Map_scan_columns), "__real_Map_scan_columns vs its declaration");
_Static_assert(FT_SAME_TYPE(*ft_hook_Map_scan_columns, Map_scan_columns), "FtMapQuad vs Map_scan_columns");
_Static_assert(FT_SAME_TYPE(__real_Map_scan_rows, Map_scan_rows), "__real_Map_scan_rows vs its declaration");
_Static_assert(FT_SAME_TYPE(*ft_hook_Map_scan_rows, Map_scan_rows), "FtMapQuad vs Map_scan_rows");
_Static_assert(FT_SAME_TYPE(__real_Map_draw_queued_tiles, Map_draw_queued_tiles), "__real_Map_draw_queued_tiles vs its declaration");
_Static_assert(FT_SAME_TYPE(*ft_hook_Map_draw_queued_tiles, Map_draw_queued_tiles), "FtMapDrain vs Map_draw_queued_tiles");
_Static_assert(FT_SAME_TYPE(__real_Island_map_marker_draw, Island_map_marker_draw), "__real_Island_map_marker_draw vs its declaration");
_Static_assert(FT_SAME_TYPE(__real_Island_map_draw, Island_map_draw), "__real_Island_map_draw vs its declaration");
_Static_assert(FT_SAME_TYPE(__real_Hud_weapon_charge_dispatch, Hud_weapon_charge_dispatch), "__real_Hud_weapon_charge_dispatch vs its declaration");
_Static_assert(FT_SAME_TYPE(__real_Hud_life_gauge_dispatch, Hud_life_gauge_dispatch), "__real_Hud_life_gauge_dispatch vs its declaration");
_Static_assert(FT_SAME_TYPE(__real_Hud_draw_life_gauge, Hud_draw_life_gauge), "__real_Hud_draw_life_gauge vs its declaration");
_Static_assert(FT_SAME_TYPE(__real_Hud_draw_weapon_gauge, Hud_draw_weapon_gauge), "__real_Hud_draw_weapon_gauge vs its declaration");
_Static_assert(FT_SAME_TYPE(__real_Hud_row_update, Hud_row_update), "__real_Hud_row_update vs its declaration");
_Static_assert(FT_SAME_TYPE(__real_Hud_draw_object_bar, Hud_draw_object_bar), "__real_Hud_draw_object_bar vs its declaration");
_Static_assert(FT_SAME_TYPE(__real_Hud_draw_stage_health_bar, Hud_draw_stage_health_bar), "__real_Hud_draw_stage_health_bar vs its declaration");

/* the doubles, wrappers and real aliases of the weapon tests (support_Support_roll_change_weapon.c, support_Support_roll_enhance_weapon.c): the SUPPORT routines have support.h's Support_step_fn type (the doubles of the
 * overlay's C functions and the --wrap functions of its asm ones), the main routines and the CD query the type of their shared declaration (gamehelpers.h, cdqueue.h) */
_Static_assert(FT_SAME_TYPE(support__Support_build_weapon_list, Support_step_fn), "support__Support_build_weapon_list vs Support_step_fn");
_Static_assert(FT_SAME_TYPE(__real_support__Support_build_weapon_list, Support_step_fn), "__real_support__Support_build_weapon_list vs Support_step_fn");
_Static_assert(FT_SAME_TYPE(support__Support_weapon_list_frame, Support_step_fn), "support__Support_weapon_list_frame vs Support_step_fn");
_Static_assert(FT_SAME_TYPE(__real_support__Support_weapon_list_frame, Support_step_fn), "__real_support__Support_weapon_list_frame vs Support_step_fn");
_Static_assert(FT_SAME_TYPE(support__Support_weapon_list_frame_2, Support_step_fn), "support__Support_weapon_list_frame_2 vs Support_step_fn");
_Static_assert(FT_SAME_TYPE(__real_support__Support_weapon_list_frame_2, Support_step_fn), "__real_support__Support_weapon_list_frame_2 vs Support_step_fn");
_Static_assert(FT_SAME_TYPE(__real_support__Support_roll_change_weapon_cursor, Support_roll_change_weapon_cursor), "__real_support__Support_roll_change_weapon_cursor vs its declaration");
_Static_assert(FT_SAME_TYPE(support__Support_roll_change_weapon_cursor, Support_roll_change_weapon_cursor), "support__Support_roll_change_weapon_cursor (the FTG_D double) vs its declaration");
_Static_assert(FT_SAME_TYPE(support__Support_roll_enhance_weapon_cursor, Support_step_fn), "support__Support_roll_enhance_weapon_cursor (the FTG_D double) vs Support_step_fn");
_Static_assert(FT_SAME_TYPE(__real_support__Support_roll_enhance_weapon_cursor, Support_step_fn), "__real_support__Support_roll_enhance_weapon_cursor vs Support_step_fn");
_Static_assert(FT_SAME_TYPE(support__Support_roll_enhance_choice, Support_step_fn), "support__Support_roll_enhance_choice (the FTG_D double) vs Support_step_fn");
_Static_assert(FT_SAME_TYPE(__real_support__Support_roll_enhance_choice, Support_step_fn), "__real_support__Support_roll_enhance_choice vs Support_step_fn");
_Static_assert(FT_SAME_TYPE(__real_support__Support_draw_weapon_gauge, Support_draw_weapon_gauge), "__real_support__Support_draw_weapon_gauge vs its declaration");
_Static_assert(FT_SAME_TYPE(support__Support_draw_weapon_gauge, Support_draw_weapon_gauge), "support__Support_draw_weapon_gauge (the FTG_D double) vs its declaration");
_Static_assert(FT_SAME_TYPE(__real_Model_draw_placed, Model_draw_placed), "__real_Model_draw_placed vs its declaration");
_Static_assert(FT_SAME_TYPE(__wrap_Model_draw_placed, Model_draw_placed), "__wrap_Model_draw_placed vs its declaration");
_Static_assert(FT_SAME_TYPE(__real_ScaleMatrix, ScaleMatrix), "__real_ScaleMatrix vs its declaration");
_Static_assert(FT_SAME_TYPE(__wrap_ScaleMatrix, ScaleMatrix), "__wrap_ScaleMatrix vs its declaration");
_Static_assert(FT_SAME_TYPE(__real_RotMatrixY, RotMatrixY), "__real_RotMatrixY vs its declaration");
_Static_assert(FT_SAME_TYPE(__wrap_RotMatrixY, RotMatrixY), "__wrap_RotMatrixY vs its declaration");
_Static_assert(FT_SAME_TYPE(__real_Cd_is_busy, Cd_is_busy), "__real_Cd_is_busy vs its declaration");
_Static_assert(FT_SAME_TYPE(__wrap_Cd_is_busy, Cd_is_busy), "__wrap_Cd_is_busy vs its declaration");
_Static_assert(FT_SAME_TYPE(__real_Moji_set_text_param, Moji_set_text_param), "__real_Moji_set_text_param vs its declaration");
_Static_assert(FT_SAME_TYPE(__wrap_Moji_set_text_param, Moji_set_text_param), "__wrap_Moji_set_text_param vs its declaration");
_Static_assert(FT_SAME_TYPE(__real_Moji_stop_slot, Moji_stop_slot), "__real_Moji_stop_slot vs its declaration");
_Static_assert(FT_SAME_TYPE(__wrap_Moji_stop_slot, Moji_stop_slot), "__wrap_Moji_stop_slot vs its declaration");
_Static_assert(FT_SAME_TYPE(__real_Bearing_step_pitch, Bearing_step_pitch), "__real_Bearing_step_pitch vs its declaration");
_Static_assert(FT_SAME_TYPE(__wrap_Bearing_step_pitch, Bearing_step_pitch), "__wrap_Bearing_step_pitch vs its declaration");
_Static_assert(FT_SAME_TYPE(__real_Chase_reset, Chase_reset), "__real_Chase_reset vs its declaration");
_Static_assert(FT_SAME_TYPE(__wrap_Chase_reset, Chase_reset), "__wrap_Chase_reset vs its declaration");
_Static_assert(FT_SAME_TYPE(__real_Moji_set_price, Moji_set_price), "__real_Moji_set_price vs its declaration");
_Static_assert(FT_SAME_TYPE(__wrap_Moji_set_price, Moji_set_price), "__wrap_Moji_set_price vs its declaration");
_Static_assert(FT_SAME_TYPE(__real_Game_zenny_cannot_pay, Game_zenny_cannot_pay), "__real_Game_zenny_cannot_pay vs its declaration");
_Static_assert(FT_SAME_TYPE(__wrap_Game_zenny_cannot_pay, Game_zenny_cannot_pay), "__wrap_Game_zenny_cannot_pay vs its declaration");
_Static_assert(FT_SAME_TYPE(__real_Game_zenny_add, Game_zenny_add), "__real_Game_zenny_add vs its declaration");
_Static_assert(FT_SAME_TYPE(__wrap_Game_zenny_add, Game_zenny_add), "__wrap_Game_zenny_add vs its declaration");
_Static_assert(FT_SAME_TYPE(__real_Player_refill_selected_weapon, Player_refill_selected_weapon), "__real_Player_refill_selected_weapon vs its declaration");
_Static_assert(FT_SAME_TYPE(__wrap_Player_refill_selected_weapon, Player_refill_selected_weapon), "__wrap_Player_refill_selected_weapon vs its declaration");
_Static_assert(FT_SAME_TYPE(__real_Chase_step_toward_player_with_yaw, Chase_step_toward_player_with_yaw), "__real_Chase_step_toward_player_with_yaw vs its declaration");
_Static_assert(FT_SAME_TYPE(__wrap_Chase_step_toward_player_with_yaw, Chase_step_toward_player_with_yaw), "__wrap_Chase_step_toward_player_with_yaw vs its declaration");

/* Actor_action_jump_land's four callees in its own translation unit (FUNCTEST_DOUBLES: the functest-only, -fno-inline copy of game_8003BE40.c has the symbols weakened and the production bodies as
 * `__real_<name>`): these strong definitions are what every call reaches, the caller's and Actor_stick_step's own, the observer around the production body (wraps.h) */
void __real_Actor_action_flags_reset(u8 *rec);
void __real_Actor_action_set_flag0(u8 *rec);
void __real_Actor_anim_request(void *rec, u8 anim, s16 phase, u8 force);
void __real_Actor_stick_step(u8 *rec, s16 idx);
s32 __real_Actor_turn_accel_from_input(u8 *rec, s32 a1, s32 a2);

void Actor_action_flags_reset(u8 *rec) {
    long long a[4] = {FTG_ARG(rec), 0, 0, 0};

    if (ft_obs_pre != NULL) {
        ft_obs_pre(FTO_423A0, a);
        rec = (u8 *)(intptr_t)a[0];
    }
    __real_Actor_action_flags_reset(rec);
    if (ft_obs_post != NULL) {
        ft_obs_post(FTO_423A0);
    }
}

void Actor_action_set_flag0(u8 *rec) {
    long long a[4] = {FTG_ARG(rec), 0, 0, 0};

    if (ft_obs_pre != NULL) {
        ft_obs_pre(FTO_423C8, a);
        rec = (u8 *)(intptr_t)a[0];
    }
    __real_Actor_action_set_flag0(rec);
    if (ft_obs_post != NULL) {
        ft_obs_post(FTO_423C8);
    }
}
_Static_assert(FT_SAME_TYPE(__real_Actor_action_flags_reset, Actor_action_flags_reset), "__real_Actor_action_flags_reset vs its declaration");
_Static_assert(FT_SAME_TYPE(__real_Actor_action_set_flag0, Actor_action_set_flag0), "__real_Actor_action_set_flag0 vs its declaration");

/* set by Actor_turn_heading's test only: the observed call is made without running the production body (the test scripts its effect in the observer) */
int ft_skip_Actor_anim_request;

void Actor_anim_request(void *rec, u8 anim, s16 phase, u8 force) {
    long long a[4] = {FTG_ARG(rec), anim, phase, force};

    if (ft_obs_pre != NULL) {
        ft_obs_pre(FTO_41DDC, a);
        rec = (void *)(intptr_t)a[0];
        anim = (u8)a[1];
        phase = (s16)a[2];
        force = (u8)a[3];
    }
    if (ft_skip_Actor_anim_request) {
        if (ft_obs_post != NULL) {
            ft_obs_post(FTO_41DDC);
        }
        return;
    }
    __real_Actor_anim_request(rec, anim, phase, force);
    if (ft_obs_post != NULL) {
        ft_obs_post(FTO_41DDC);
    }
}

/* set by Actor_action_held_turn's test only: the observed call is made without running the production body */
int ft_skip_Actor_turn_accel_from_input;

s32 Actor_turn_accel_from_input(u8 *rec, s32 a1, s32 a2) {
    long long a[4] = {FTG_ARG(rec), a1, a2, 0};
    s32 ret = 0;

    if (ft_obs_pre != NULL) {
        ft_obs_pre(FTO_42044, a);
        rec = (u8 *)(intptr_t)a[0];
        a1 = (s32)a[1];
        a2 = (s32)a[2];
    }
    if (!ft_skip_Actor_turn_accel_from_input)
        ret = __real_Actor_turn_accel_from_input(rec, a1, a2);
    if (ft_obs_post != NULL) {
        ft_obs_post(FTO_42044);
    }
    return ret;
}

void Actor_stick_step(u8 *rec, s16 idx) {
    long long a[4] = {FTG_ARG(rec), idx, 0, 0};

    if (ft_obs_pre != NULL) {
        ft_obs_pre(FTO_E068, a);
        rec = (u8 *)(intptr_t)a[0];
        idx = (s16)a[1];
    }
    __real_Actor_stick_step(rec, idx);
    if (ft_obs_post != NULL) {
        ft_obs_post(FTO_E068);
    }
}

/* Model_split_quad in its callers' translation unit (FUNCTEST_DOUBLES): this strong definition is what every call reaches, the observers around the production body (wraps.h) */
FtSplitObs *ft_obs_pre_Model_split_quad;
FtSplitObs *ft_obs_post_Model_split_quad;

u32 Model_split_quad(void) {
    u32 ret;

    if (ft_obs_pre_Model_split_quad != NULL) {
        ft_obs_pre_Model_split_quad();
    }
    ret = __real_Model_split_quad();
    if (ft_obs_post_Model_split_quad != NULL) {
        ft_obs_post_Model_split_quad();
    }
    return ret;
}

/* Offset_rotate_y as st03's Stg_player_in_front_box (a cross-object call) reaches it: the hook when a test sets one, else the production function */
FtTurnVec *ft_hook_Offset_rotate_y;
s32 *__real_Offset_rotate_y(s32 *out, s32 ang, s16 a2, s16 a3, s16 d);
FtTurnObsPre *ft_obs_pre_Offset_rotate_y;
FtTurnObsPost *ft_obs_post_Offset_rotate_y;
/* The production signature (three s16 offsets, include/stgmove.h). The recording hook and the observers keep word parameters: the halfwords are widened into locals for them and narrowed again for the real call. */
s32 *__wrap_Offset_rotate_y(s32 *out, s32 ang, s16 a2, s16 a3, s16 d) {
    s32 *ret;
    s32 w2 = a2;
    s32 w3 = a3;
    s32 wd = d;

    if (ft_obs_pre_Offset_rotate_y != NULL) {
        ft_obs_pre_Offset_rotate_y(&out, &ang, &w2, &w3, &wd);
    }
    ret = ft_hook_Offset_rotate_y != NULL ? ft_hook_Offset_rotate_y(out, ang, w2, w3, wd) : __real_Offset_rotate_y(out, ang, (s16)w2, (s16)w3, (s16)wd);
    if (ft_obs_post_Offset_rotate_y != NULL) {
        ft_obs_post_Offset_rotate_y();
    }
    return ret;
}

/* Actor_action_aim_target's seven asm callees (wraps.h, FTE_*): the hook when a test sets one, else the production function (a stub on the PC) */
FtEecHook *ft_hook_Actor_action_aim_target;

#define FTE_R(K, NAME, PARAMS, CALL, A, B, C, D)                                                                                                          \
    s32 __real_##NAME PARAMS;                                                                                                                             \
    s32 __wrap_##NAME PARAMS {                                                                                                                            \
        return ft_hook_Actor_action_aim_target != NULL ? (s32)ft_hook_Actor_action_aim_target(K, FTG_ARG(A), FTG_ARG(B), FTG_ARG(C), FTG_ARG(D)) : __real_##NAME CALL;         \
    }
#define FTE_V(K, NAME, PARAMS, CALL, A, B, C, D)                                                                                                          \
    void __real_##NAME PARAMS;                                                                                                                            \
    void __wrap_##NAME PARAMS {                                                                                                                           \
        if (ft_hook_Actor_action_aim_target != NULL) {                                                                                                              \
            ft_hook_Actor_action_aim_target(K, FTG_ARG(A), FTG_ARG(B), FTG_ARG(C), FTG_ARG(D));                                                                     \
        } else {                                                                                                                                          \
            __real_##NAME CALL;                                                                                                                           \
        }                                                                                                                                                 \
    }

/* Actor_manual_aim_requested and Actor_turn_heading are C in Actor_action_aim_target's own unit (FUNCTEST_DOUBLES): the strong definition below is what the caller reaches, the production body is `__real_Actor_manual_aim_requested` */
s32 __real_Actor_manual_aim_requested(u8 *rec);
s32 Actor_manual_aim_requested(u8 *rec) {
    return ft_hook_Actor_action_aim_target != NULL ? (s32)ft_hook_Actor_action_aim_target(FTE_3F224, FTG_ARG(rec), 0, 0, 0) : __real_Actor_manual_aim_requested(rec);
}
void __real_Actor_turn_heading(u8 *rec, s32 a, s32 b);
void Actor_turn_heading(u8 *rec, s32 a, s32 b) {
    if (ft_hook_Actor_action_aim_target != NULL) {
        ft_hook_Actor_action_aim_target(FTE_3F188, FTG_ARG(rec), FTG_ARG(a), FTG_ARG(b), 0);
    } else {
        __real_Actor_turn_heading(rec, a, b);
    }
}
/* Actor_aim_pitch_from_input is C in Actor_action_aim_target's own unit too (FUNCTEST_DOUBLES) */
void __real_Actor_aim_pitch_from_input(u8 *rec, s32 a, s32 b);
void Actor_aim_pitch_from_input(u8 *rec, s32 a, s32 b) {
    if (ft_hook_Actor_action_aim_target != NULL) {
        ft_hook_Actor_action_aim_target(FTE_41EF4, FTG_ARG(rec), FTG_ARG(a), FTG_ARG(b), 0);
    } else {
        __real_Actor_aim_pitch_from_input(rec, a, b);
    }
}
/* Actor_aim_turn_step is C in Actor_action_aim_target's own unit too (FUNCTEST_DOUBLES; its own test calls the double with no hook set, which runs the production body) */
s32 __real_Actor_aim_turn_step(u8 *rec, s32 turn_step, s32 turn_limit, s32 force);
s32 Actor_aim_turn_step(u8 *rec, s32 turn_step, s32 turn_limit, s32 force) {
    if (ft_hook_Actor_action_aim_target != NULL) {
        ft_hook_Actor_action_aim_target(FTE_42094, FTG_ARG(rec), FTG_ARG(turn_step), FTG_ARG(turn_limit), FTG_ARG(force));
        return 0;
    }
    return __real_Actor_aim_turn_step(rec, turn_step, turn_limit, force);
}
/* Actor_turn_accel (the turn stepping routine of Actor_turn_accel_from_input and Actor_aim_turn_step) in the same unit: Actor_aim_turn_step's test replaces it by a hook that records the call and returns a scripted value */
FtStep *ft_hook_Actor_turn_accel;
s32 __real_Actor_turn_accel(u8 *rec, s32 a1, s32 a2, s32 a3);
s32 Actor_turn_accel(u8 *rec, s32 a1, s32 a2, s32 a3) {
    return ft_hook_Actor_turn_accel != NULL ? ft_hook_Actor_turn_accel(rec, a1, a2, a3) : __real_Actor_turn_accel(rec, a1, a2, a3);
}
/* Stage_choice_setup's four callees (wraps.h, FTT_*), C in game_80037534.c and game_8003B8B0.c (FUNCTEST_DOUBLES): the hook when a test sets one, else the production function */
FtTimerHook *ft_hook_Stage_choice_setup;
s32 __real_Stage_choice_get(s32 rec);
s32 __real_Stage_choice_set(s32 stage, s32 rec, s32 state);
void __real_Stage_apply_record_level(u32 *rec, u32 limit, u32 tag, s32 stage, s32 flag);
void __real_Stage_apply_city_hall_level(u32 *rec, u32 limit, u32 tag, s32 stage);

s32 Stage_choice_get(s32 rec) {
    return ft_hook_Stage_choice_setup != NULL ? (s32)ft_hook_Stage_choice_setup(FTT_B360, rec, 0, 0, 0, 0) : __real_Stage_choice_get(rec);
}
s32 Stage_choice_set(s32 stage, s32 rec, s32 state) {
    if (ft_hook_Stage_choice_setup != NULL) {
        ft_hook_Stage_choice_setup(FTT_B540, stage, rec, state, 0, 0);
        return 1;
    }
    return __real_Stage_choice_set(stage, rec, state);
}
void Stage_apply_record_level(u32 *rec, u32 limit, u32 tag, s32 stage, s32 flag) {
    if (ft_hook_Stage_choice_setup != NULL) {
        ft_hook_Stage_choice_setup(FTT_B8B0, FTG_ARG(rec), limit, tag, stage, flag);
    } else {
        __real_Stage_apply_record_level(rec, limit, tag, stage, flag);
    }
}
void Stage_apply_city_hall_level(u32 *rec, u32 limit, u32 tag, s32 stage) {
    if (ft_hook_Stage_choice_setup != NULL) {
        ft_hook_Stage_choice_setup(FTT_BA58, FTG_ARG(rec), limit, tag, stage, 0);
    } else {
        __real_Stage_apply_city_hall_level(rec, limit, tag, stage);
    }
}
FTE_V(FTE_39630, Camera_set_aim_pitch, (s32 a, s32 b), (a, b), a, b, 0, 0)
FTE_R(FTE_31268, Math_bearing_between_positions, (void *from, void *to), (from, to), from, to, 0, 0)
FTE_R(FTE_3129C, Math_pitch_between_positions, (void *from, void *to), (from, to), from, to, 0, 0)
_Static_assert(FT_SAME_TYPE(__wrap_Math_bearing_between_positions, Math_bearing_between_positions), "__wrap_Math_bearing_between_positions vs its declaration");
_Static_assert(FT_SAME_TYPE(__wrap_Math_pitch_between_positions, Math_pitch_between_positions), "__wrap_Math_pitch_between_positions vs its declaration");
_Static_assert(FT_SAME_TYPE(__wrap_Camera_set_aim_pitch, Camera_set_aim_pitch), "__wrap_Camera_set_aim_pitch vs its declaration");
_Static_assert(FT_SAME_TYPE(__real_Camera_set_aim_pitch, Camera_set_aim_pitch), "__real_Camera_set_aim_pitch vs its declaration");
_Static_assert(FT_SAME_TYPE(__real_Actor_aim_pitch_from_input, Actor_aim_pitch_from_input), "__real_Actor_aim_pitch_from_input vs its declaration");
_Static_assert(FT_SAME_TYPE(__real_Actor_aim_turn_step, Actor_aim_turn_step), "__real_Actor_aim_turn_step vs its declaration");
_Static_assert(FT_SAME_TYPE(__real_Actor_turn_accel, Actor_turn_accel), "__real_Actor_turn_accel vs its declaration");
_Static_assert(FT_SAME_TYPE(__real_Actor_manual_aim_requested, Actor_manual_aim_requested), "__real_Actor_manual_aim_requested vs its declaration");
_Static_assert(FT_SAME_TYPE(__real_Actor_turn_heading, Actor_turn_heading), "__real_Actor_turn_heading vs its declaration");
_Static_assert(FT_SAME_TYPE(__real_Actor_anim_request, Actor_anim_request), "__real_Actor_anim_request vs its declaration");
_Static_assert(FT_SAME_TYPE(__real_Actor_turn_accel_from_input, Actor_turn_accel_from_input), "__real_Actor_turn_accel_from_input vs its declaration");
_Static_assert(FT_SAME_TYPE(__real_Math_bearing_between_positions, Math_bearing_between_positions), "__real_Math_bearing_between_positions vs its declaration");
_Static_assert(FT_SAME_TYPE(__real_Math_pitch_between_positions, Math_pitch_between_positions), "__real_Math_pitch_between_positions vs its declaration");

/* St05_init_mode_object's step (its test was removed by eaa2f76679 at MATCHING): the overlay's step (the double and its real alias) has the production type St05_update_mode_object (include/ovl/st05obj.h), the dispatch type of the state table */
_Static_assert(FT_SAME_TYPE(st05__Stg_run_queued_obj_handlers, Stg_run_queued_obj_handlers), "st05__Stg_run_queued_obj_handlers (the FTG_D double) vs Stg_run_queued_obj_handlers");
_Static_assert(FT_SAME_TYPE(__real_st05__Stg_run_queued_obj_handlers, Stg_run_queued_obj_handlers), "__real_st05__Stg_run_queued_obj_handlers vs Stg_run_queued_obj_handlers");
_Static_assert(FT_SAME_TYPE(Stg_roamer_frame, ObjCall), "Stg_roamer_frame (include/ovl/st05obj.h, as defined) vs the dispatch type ObjCall of St05_pool_20_kind_00_subhandlers");
_Static_assert(FT_SAME_TYPE(St05_step_paired_actor_frame, ObjCall), "St05_step_paired_actor_frame (include/ovl/st05obj.h, as defined) vs the dispatch type ObjCall of St05_pool_20_kind_1C_subhandlers");
_Static_assert(FT_SAME_TYPE(Stg_update_actor_and_companion, ObjCall), "Stg_update_actor_and_companion (include/ovl/st05obj.h, as defined) vs the dispatch type ObjCall of St05_pool_20_kind_1A_subhandlers");
_Static_assert(FT_SAME_TYPE(Stg_eighth_scale_actor_frame_update, ObjCall), "Stg_eighth_scale_actor_frame_update (include/ovl/st05obj.h, as defined) vs the dispatch type ObjCall of D_8012DB2C");
_Static_assert(FT_SAME_TYPE(St05_defer_record_10C_free_2C34, StgFn), "St05_defer_record_10C_free_2C34 (include/ovl/st05obj.h, as defined) vs the StgFn of the sub-handler table D_80132184");
_Static_assert(FT_SAME_TYPE(st05__St05_update_mode_object, St05_update_mode_object), "st05__St05_update_mode_object (the FTG_D double) vs St05_update_mode_object");
_Static_assert(FT_SAME_TYPE(__real_st05__St05_update_mode_object, St05_update_mode_object), "__real_st05__St05_update_mode_object vs St05_update_mode_object");
_Static_assert(FT_SAME_TYPE(st05__St05_update_mode_object, StgFn), "st05__St05_update_mode_object vs the StgFn of the state tables");
/* st05_Stg_init_support_choice_actor.c: the second init's step */
_Static_assert(FT_SAME_TYPE(st05__St05_update_support_choice_actor, St05_update_support_choice_actor), "st05__St05_update_support_choice_actor (the FTG_D double) vs St05_update_support_choice_actor");
_Static_assert(FT_SAME_TYPE(__real_st05__St05_update_support_choice_actor, St05_update_support_choice_actor), "__real_st05__St05_update_support_choice_actor vs St05_update_support_choice_actor");
_Static_assert(FT_SAME_TYPE(st05__St05_update_support_choice_actor, StgFn), "st05__St05_update_support_choice_actor vs the StgFn of the state tables");

/* Sound_mixer_step's library calls (wraps.h, FtSndMix): the hook records each call in place of the stub; without it the stub runs */
FtSndMix *ft_hook_sndmix;
u32 ft_sndmix_atv;
#define FTS_V(K, NAME, PARAMS, CALL, A, B, C, D)                             \
    void __real_##NAME PARAMS;                                               \
    void __wrap_##NAME PARAMS {                                              \
        if (ft_hook_sndmix != NULL) {                                        \
            ft_hook_sndmix(K, A, B, C, D);                                   \
        } else {                                                             \
            __real_##NAME CALL;                                              \
        }                                                                    \
    }
FTS_V(FTS_MVOL, SsSetMVol, (s16 l, s16 r), (l, r), l, r, 0, 0)
FTS_V(FTS_SERIALVOL, SsSetSerialVol, (s32 n, s16 l, s16 r), (n, l, r), n, l, r, 0)
FTS_V(FTS_MONO, SsSetMono, (void), (), 0, 0, 0, 0)
FTS_V(FTS_STEREO, SsSetStereo, (void), (), 0, 0, 0, 0)
FTS_V(FTS_70634, func_80070634, (s16 v, s16 l, s16 r), (v, l, r), v, l, r, 0)
FTS_V(FTS_70694, func_80070694, (s16 v, s16 x, s16 l, s16 r), (v, x, l, r), v, x, l, r)
FTS_V(FTS_70974, func_80070974, (s32 a), (a), a, 0, 0, 0)
FTS_V(FTS_RVON, SsUtReverbOn, (void), (), 0, 0, 0, 0)
FTS_V(FTS_RVDEPTH, SsUtSetReverbDepth, (s16 l, s16 r), (l, r), l, r, 0, 0)
FTS_V(FTS_RVOL, SsSetRVol, (s16 l, s16 r), (l, r), l, r, 0, 0)
FTS_V(FTS_70114, func_80070114, (s32 voice), (voice), voice, 0, 0, 0)
FTS_V(FTS_SNDPLAY, _SsSndPlay_8007013c, (s32 voice, s32 seq), (voice, seq), voice, seq, 0, 0)
#undef FTS_V
void __real_CdMix(CdlATV *vol);
void __wrap_CdMix(CdlATV *vol) {
    if (ft_hook_sndmix != NULL) {
        ft_sndmix_atv = PS1_A(vol);
        ft_hook_sndmix(FTS_CDMIX, vol->val0, vol->val1, vol->val2, vol->val3);
    } else {
        __real_CdMix(vol);
    }
}
s16 __real_SsUtSetReverbType(s16 type);
s16 __wrap_SsUtSetReverbType(s16 type) {
    if (ft_hook_sndmix != NULL) {
        ft_hook_sndmix(FTS_RVTYPE, type, 0, 0, 0);
        return 0;
    }
    return __real_SsUtSetReverbType(type);
}
s8 __real_SsSetReservedVoice(u8 voices);
s8 __wrap_SsSetReservedVoice(u8 voices) {
    if (ft_hook_sndmix != NULL) {
        ft_hook_sndmix(FTS_RESERVED, voices, 0, 0, 0);
        return 0;
    }
    return __real_SsSetReservedVoice(voices);
}
#define FTS_TYPES(NAME)                                                                          \
    _Static_assert(FT_SAME_TYPE(__real_##NAME, NAME), "__real_" #NAME " vs its declaration"); \
    _Static_assert(FT_SAME_TYPE(__wrap_##NAME, NAME), "__wrap_" #NAME " vs its declaration");
FTS_TYPES(SsSetMVol)
FTS_TYPES(SsSetSerialVol)
FTS_TYPES(CdMix)
FTS_TYPES(SsSetMono)
FTS_TYPES(SsSetStereo)
FTS_TYPES(func_80070634)
FTS_TYPES(func_80070694)
FTS_TYPES(func_80070974)
FTS_TYPES(SsSetReservedVoice)
FTS_TYPES(SsUtSetReverbType)
FTS_TYPES(SsUtReverbOn)
FTS_TYPES(SsUtSetReverbDepth)
FTS_TYPES(SsSetRVol)
FTS_TYPES(func_80070114)
FTS_TYPES(_SsSndPlay_8007013c)
#undef FTS_TYPES

/* Cd_state_read_chunks, the loader's chunk dispatcher (src/pc/functest/Cd_state_read_chunks.c): its four CD routines and Sound_stop_used_slots are C in its own unit (FUNCTEST_DOUBLES
 * entries), so these strong definitions are what every call reaches: the test's recording hook when it is set, else the production function (Sound_stop_used_slots: the
 * generic hook of Game_over_state's test first). Its library calls are `ld --wrap`s (FUNCTEST_FIXED_WRAPS) with the same hook. */
FtGenHook *ft_hook_ldr;
void __real_Cd_pause_drive(void);
void __real_Cd_set_mode(u8 mode);
void __real_Cd_ring_read_start(s32 file);
void __real_Cd_request_finish(void);
void __real_Sound_stop_used_slots(void);
void __real_LoadImage(RECT *rect, u8 *p);
void __real_SsVabClose(s16 vab_id);
s16 __real_SsVabOpenHeadSticky(u8 *addr, s16 vab_id, s32 sb_addr);
s16 __real_SsVabTransBodyPartly(u8 *addr, s32 size, s16 vab_id);
s16 __real_SsVabTransCompleted(s32 mode);

void Cd_pause_drive(void) {
    if (ft_hook_ldr != NULL) {
        ft_hook_ldr(FTL_PAUSE, 0, 0, 0);
    } else {
        __real_Cd_pause_drive();
    }
}
void Cd_set_mode(u8 mode) {
    if (ft_hook_ldr != NULL) {
        ft_hook_ldr(FTL_MODE, mode, 0, 0);
    } else {
        __real_Cd_set_mode(mode);
    }
}
void Cd_ring_read_start(s32 file) {
    if (ft_hook_ldr != NULL) {
        ft_hook_ldr(FTL_OPEN, file, 0, 0);
    } else {
        __real_Cd_ring_read_start(file);
    }
}
void Cd_request_finish(void) {
    if (ft_hook_ldr != NULL) {
        ft_hook_ldr(FTL_FINISH, 0, 0, 0);
    } else {
        __real_Cd_request_finish();
    }
}
void Sound_stop_used_slots(void) {
    if (ft_hook_ldr != NULL) {
        ft_hook_ldr(FTL_B33C, 0, 0, 0);
    } else if (ft_gen_hook != NULL) {
        ft_gen_hook(FTG_B33C, 0, 0, 0);
    } else {
        __real_Sound_stop_used_slots();
    }
}
void __wrap_LoadImage(RECT *rect, u8 *p) {
    if (ft_hook_ldr != NULL) {
        ft_hook_ldr(FTL_LOADIMAGE, FTG_ARG(rect), FTG_ARG(p), 0);
    } else {
        __real_LoadImage(rect, p);
    }
}
void __wrap_SsVabClose(s16 vab_id) {
    if (ft_hook_ldr != NULL) {
        ft_hook_ldr(FTL_VABCLOSE, vab_id, 0, 0);
    } else {
        __real_SsVabClose(vab_id);
    }
}
s16 __wrap_SsVabOpenHeadSticky(u8 *addr, s16 vab_id, s32 sb_addr) {
    return ft_hook_ldr != NULL ? (s16)ft_hook_ldr(FTL_VABOPEN, FTG_ARG(addr), vab_id, sb_addr) : __real_SsVabOpenHeadSticky(addr, vab_id, sb_addr);
}
s16 __wrap_SsVabTransBodyPartly(u8 *addr, s32 size, s16 vab_id) {
    return ft_hook_ldr != NULL ? (s16)ft_hook_ldr(FTL_VABTRANS, FTG_ARG(addr), size, vab_id) : __real_SsVabTransBodyPartly(addr, size, vab_id);
}
s16 __wrap_SsVabTransCompleted(s32 mode) {
    return ft_hook_ldr != NULL ? (s16)ft_hook_ldr(FTL_VABDONE, mode, 0, 0) : __real_SsVabTransCompleted(mode);
}
_Static_assert(FT_SAME_TYPE(__real_Sound_stop_used_slots, Sound_stop_used_slots), "__real_Sound_stop_used_slots vs its declaration");
_Static_assert(FT_SAME_TYPE(__wrap_LoadImage, LoadImage), "__wrap_LoadImage vs its declaration");
_Static_assert(FT_SAME_TYPE(__wrap_MulMatrix2, MulMatrix2), "matrix multiply wrapper type");
_Static_assert(FT_SAME_TYPE(__wrap_SsVabClose, SsVabClose), "__wrap_SsVabClose vs its declaration");
_Static_assert(FT_SAME_TYPE(__wrap_SsVabOpenHeadSticky, SsVabOpenHeadSticky), "__wrap_SsVabOpenHeadSticky vs its declaration");
_Static_assert(FT_SAME_TYPE(__wrap_SsVabTransBodyPartly, SsVabTransBodyPartly), "__wrap_SsVabTransBodyPartly vs its declaration");
_Static_assert(FT_SAME_TYPE(__wrap_SsVabTransCompleted, SsVabTransCompleted), "__wrap_SsVabTransCompleted vs its declaration");

/* Earlier lane coverage note; the current scope is expanded below. */
/* st1a Stg_actor_chaser_frame_update (src/pc/functest/st1a_Stg_actor_chaser_frame_update.c): three C routines of its own overlay (FTG_D, called inside the overlay) and main's block routine (--wrap); Chase_step_toward_player returns what the hook returns.
 * st1a MainGate_setup_area_1_intro (src/pc/functest/st1a_MainGate_setup_area_1_intro.c): main's effect starters (cross-object, --wrap); Scene_spawn_record's result is not used by that caller.
 * The five --wrap routines of main (Chase_step_toward_player, Stage_queue_sound_entry, Scene_spawn_record, Camera_step_scene_script, Scene_step_script_record) are doubles only while `ft_st1a_wrap` is set (the two st1a tests and st13_Stg_actor_chaser_frame_update): other tests (st03 St03_step_area_2_scene_select
 * runs Scene_spawn_record for real, with ft_gen_hook set) call the production function. */
/* st1a Stg_actor_chaser_frame_update (src/pc/functest/st1a_Stg_actor_chaser_frame_update.c): three C routines of its own overlay (FTG_D, called inside the overlay) and main's block routine (--wrap); Chase_step_toward_player returns what the hook returns.
 * st1a MainGate_setup_area_1_intro (src/pc/functest/st1a_MainGate_setup_area_1_intro.c): main's effect starters (cross-object, --wrap); Scene_spawn_record's result is not used by that caller.
 * The five --wrap routines of main (Chase_step_toward_player, Stage_queue_sound_entry, Scene_spawn_record, Camera_step_scene_script, Scene_step_script_record) are doubles only while `ft_st1a_wrap` is set (the st1a tests, st0e St0e_step_spawned_child_actor and st13_Stg_actor_chaser_frame_update): other tests (st03 St03_step_area_2_scene_select
 * runs Scene_spawn_record for real, with ft_gen_hook set) call the production function. */
int ft_st1a_wrap;
#define FTG_ST1A_ON (ft_gen_hook != NULL && ft_st1a_wrap)
FTG_D(FTG_ST1A_69B0, st1a__Stg_take_hit_knock_back, (StgRec * a), (a), a, 0, 0)
FTG_D(FTG_ST1A_6B78, st1a__Stg_actor_queue_hit_test, (StgRec * a), (a), a, 0, 0)
FTG_D(FTG_ST1A_6C10, st1a__Stg_actor_chaser_check_wall_and_ground, (StgRec * a), (a), a, 0, 0)
FTG_D(FTG_ST0A_4154, st0a__St0a_servbot_run, (u8 * a), (a), a, 0, 0)
FTG_D(FTG_ST0A_FA0C, st0a__St0a_reset_timer_from_table, (void *a, void *b, s32 c), (a, b, c), a, b, c)
FTG_D(FTG_ST0A_FBD0, st0a__St0a_init_scripted_actor_timer_rows, (void *a, void *b), (a, b), a, b, 0)
FTG_D(FTG_ST0A_04E4, st0a__St0a_setup_area_locks, (void), (), 0, 0, 0)
FTG_D(FTG_ST07_020C, st07__Stg_clear_entry_word, (void), (), 0, 0, 0)
FTG_D(FTG_ST0D_0358, st0d__Stg_entry_finish_tracking_and_flags, (void), (), 0, 0, 0)
FTG_D(FTG_ST0F_0210, st0f__Stg_entry_finish_tracking_and_flags, (void), (), 0, 0, 0)
FTG_D(FTG_ST1C_01D0, st1c__Stg_clear_entry_word, (void), (), 0, 0, 0)
FTG_D(FTG_ST14_03B0, st14__Stg_apply_scene_area_locks, (void), (), 0, 0, 0)
FTG_D(FTG_ST15_0200, st15__Stg_clear_entry_word, (void), (), 0, 0, 0)
FTG_D(FTG_ST16_0270, st16__Stg_clear_entry_word, (void), (), 0, 0, 0)
FTG_D(FTG_ST17_0704, st17__St17_finish_entry_setup_idle, (void), (), 0, 0, 0)
FTG_D(FTG_ST18_01D8, st18__Stg_clear_entry_word, (void), (), 0, 0, 0)
FTG_D(FTG_ST1D_0460, st1d__Stg_clear_entry_word, (void), (), 0, 0, 0)
FTG_D(FTG_ST1E_028C, st1e__Stg_clear_entry_word, (void), (), 0, 0, 0)
/* st07_Stg_init_animated_actor.c (with Stg_step_actor_animation for Stg_init_animated_actor_b), st07_St07_init_scheduled_actor_alt.c (covers both scheduled-actor initializers): the tail handlers of the st07 init steps */
FTG_D(FTG_ST07_OPTANIM, st07__Stg_step_optional_actor_animation, (StgRec * a), (a), a, 0, 0)
FTG_D(FTG_ST07_3080, st07__Stg_step_actor_animation_b, (StgRec * a), (a), a, 0, 0)
FTG_D(FTG_ST07_2CCC, st07__Stg_step_actor_animation, (StgRec * a), (a), a, 0, 0)
/* st16_Stg_init_flight_model_A.c: the tail callees of the 116 B pair */
FTG_D(FTG_ST16_16B0, st16__Stg_select_flight_model_A_clip, (u8 * a), (a), a, 0, 0)
FTG_D(FTG_ST16_2190, st16__Stg_select_flight_model_B_clip, (u8 * a), (a), a, 0, 0)
/* st16_func_801012A0.c, st16_func_80101D24.c: the phase dispatchers and script callees of the two vertex steppers */
FTG_D(FTG_ST16_1264, st16__Stg_dispatch_vertex_A_phase, (void *a), (a), a, 0, 0)
FTG_D(FTG_ST16_14A4, st16__Stg_start_first_script_cursor, (void *a, void *b, s32 c), (a, b, c), a, b, c)
FTG_D(FTG_ST16_14CC, st16__Stg_start_second_script_cursor, (void *a, void *b, s32 c), (a, b, c), a, b, c)
FTG_D(FTG_ST16_14F4, st16__Stg_step_model_row_script_pair_33_37_a, (u8 * a, void *b), (a, b), a, b, 0)
FTG_D(FTG_ST16_1CE8, st16__Stg_dispatch_vertex_B_phase, (void *a), (a), a, 0, 0)
FTG_D(FTG_ST16_1F34, st16__Stg_start_first_script_cursor_b, (void *a, void *b, s32 c), (a, b, c), a, b, c)
FTG_D(FTG_ST16_1F5C, st16__Stg_start_second_script_cursor_b, (void *a, void *b, s32 c), (a, b, c), a, b, c)
FTG_D(FTG_ST16_1F84, st16__Stg_start_first_script_cursor_c, (void *a, void *b, s32 c), (a, b, c), a, b, c)
FTG_D(FTG_ST16_1FAC, st16__Stg_start_second_script_cursor_c, (void *a, void *b, s32 c), (a, b, c), a, b, c)
FTG_D(FTG_ST16_1FD4, st16__Stg_step_model_row_script_pair_33_37_b, (u8 * a, void *b), (a, b), a, b, 0)
FTG_D(FTG_ST07_SCHED, st07__Stg_step_scheduled_actor, (StgRec * a), (a), a, 0, 0)
FTG_D(FTG_ST07_SCHEDALT, st07__Stg_step_scheduled_actor_alt, (StgRec * a), (a), a, 0, 0)
/* st07_Stg_step_scripted_actor.c: the byte-script pair behind the record (the sub-record is StgSeq in st07's text.c) */
FTG_D(FTG_ST07_RESETBS, st07__Stg_reset_byte_scripts, (StgRec * a, void *q, s32 n), (a, q, n), a, q, n)
FTG_D(FTG_ST07_STEPBS, st07__Stg_step_byte_scripts, (StgRec * a, void *q), (a, q), a, q, 0)
/* st13_Stg_actor_chaser_frame_update.c: the same shape, three routines of the st13 overlay (main's doubles above are shared through ft_st1a_wrap) */
FTG_D(FTG_ST13_0DDC, st13__Stg_take_hit_knock_back, (StgRec * a), (a), a, 0, 0)
FTG_D(FTG_ST13_103C, st13__Stg_actor_chaser_check_wall_and_ground, (StgRec * a), (a), a, 0, 0)
FTG_D(FTG_ST13_0FA4, st13__Stg_actor_queue_hit_test, (StgRec * a), (a), a, 0, 0)
/* st13_Stg_actor_anim_then_return_to_chase.c (family 426): the routine both st13 copies call when fA7 is set */
FTG_D(FTG_ST13_1BD8, st13__Stg_actor_return_to_chase, (u8 * a), (a), a, 0, 0)
/* st1d Stg_interactive_object_talk's test (src/pc/functest/st1d_Stg_interactive_object_talk.c): the init routine it calls in state 0 */
FTG_D(FTG_ST1D_309C, st1d__Stg_interactive_object_setup, (StgRec * a), (a), a, 0, 0)
FTG_DR(FTG_ST1D_3B18, st1d__Stg_interactive_object_facing_test, (StgRec * a), (a), a, 0, 0)
s32 __real_Chase_step_toward_player(void *a, u8 *b);
s32 __wrap_Chase_step_toward_player(void *a, u8 *b) {
    return FTG_ST1A_ON ? (s32)ft_gen_hook(FTG_3648C, FTG_ARG(a), FTG_ARG(b), 0) : __real_Chase_step_toward_player(a, b);
}
void __real_Stage_queue_sound_entry(s16 id, s32 pool, s32 keep);
void __wrap_Stage_queue_sound_entry(s16 id, s32 pool, s32 keep) {
    if (FTG_ST1A_ON) {
        ft_gen_hook(FTG_F580, FTG_ARG(id), FTG_ARG(pool), FTG_ARG(keep));
    } else {
        __real_Stage_queue_sound_entry(id, pool, keep);
    }
}
u8 *ft_eae8_ret;
u8 *__real_Scene_spawn_record(u8 *rec);
u8 *__wrap_Scene_spawn_record(u8 *rec) {
    if (FTG_ST1A_ON) {
        return (u8 *)(intptr_t)ft_gen_hook(FTG_EAE8, FTG_ARG(rec), 0, 0); /* the st1a tests script 0 (NULL); st06_St06_setup_scene_spawn_two_actors a RAM pointer */
    }
    return __real_Scene_spawn_record(rec);
}
void __real_Camera_step_scene_script(void);
void __wrap_Camera_step_scene_script(void) {
    if (FTG_ST1A_ON) {
        ft_gen_hook(FTG_EC0C, 0, 0, 0);
    } else {
        __real_Camera_step_scene_script();
    }
}
void __real_Scene_step_script_record(void);
void __wrap_Scene_step_script_record(void) {
    if (FTG_ST1A_ON) {
        ft_gen_hook(FTG_F070, 0, 0, 0);
    } else {
        __real_Scene_step_script_record();
    }
}

/* st12 Stg_intro_step and st03 Stg_intro_step (src/pc/functest/st12_Stg_intro_step.c): the camera restore of main, a recording hook of its own (not the generic one: other tests run it for real while ft_gen_hook is set);
 * NULL outside that test. The caller ignores the result. */
FtVoidHook *ft_hook_camera_end_restore;
s32 __real_Camera_move_end_scene_restore(void);
s32 __wrap_Camera_move_end_scene_restore(void) {
    s32 rv;

    if (ft_hook_camera_end_restore != NULL) {
        ft_hook_camera_end_restore();
        return 0;
    }
    rv = __real_Camera_move_end_scene_restore();
    return rv;
}

/* st08 St08_step_painter_talk_camera_on_kind_50 (src/pc/functest/st08_St08_step_painter_talk_camera_on_kind_50.c): the scene-hold camera start of main, a recording hook of its own; NULL outside that test. */
FtCamHoldHook *ft_hook_camera_hold;
void __real_Camera_move_start_scene_hold(s32 *target, s32 dist, s32 yaw, s32 pitch);
void __wrap_Camera_move_start_scene_hold(s32 *target, s32 dist, s32 yaw, s32 pitch) {
    if (ft_hook_camera_hold != NULL) {
        ft_hook_camera_hold(target, dist, yaw, pitch);
        return;
    }
    __real_Camera_move_start_scene_hold(target, dist, yaw, pitch);
}

/* st08 terrain tilt test: inspect the full terrain-probe position. */
s32 (*ft_hook_terrain_probe)(s16 *);
s32 __real_Map_ground_height(s16 *p);
s32 __wrap_Map_ground_height(s16 *p) {
    return ft_hook_terrain_probe ? ft_hook_terrain_probe(p) : __real_Map_ground_height(p);
}

FtSpray *ft_hook_StgFx_spray;
void __real_StgFx_spray(void *pos, u32 count, u32 odds, u32 row);
void __wrap_StgFx_spray(void *pos, u32 count, u32 odds, u32 row) {
    if (ft_hook_StgFx_spray) ft_hook_StgFx_spray(pos, count, odds, row);
    else __real_StgFx_spray(pos, count, odds, row);
}

/* st1a actor-entry tests: preserve the production signatures, including the
 * two void-pointer arguments of the sub-record handler. */
FTG_D(FTG_ST1A_7AB4, st1a__St1a_init_record_eighth_scale, (StgRec *a, void *b), (a, b), a, 0, 0)
FTG_D(FTG_ST1A_8138, st1a__MainGate_step_kind_13_scene_indexed_mode, (void *a, void *b), (a, b), a, b, 0)
FTG_D(FTG_ST1A_7910, st1a__St1a_start_script_track_0_b, (StgRec *a, s32 b), (a, b), a, b, 0)
FTG_D(FTG_ST1A_7930, st1a__St1a_start_script_track_1_b, (void *a, s32 b), (a, b), a, b, 0)

FTG_D(FTG_ST1A_2CC8, st1a__MainGate_set_matrix_from_velocity, (StgRec *a), (a), a, 0, 0)
FTG_D(FTG_ST1A_282C, st1a__MainGate_spawn_arena_effect, (StgRec *a, s32 b), (a, b), a, b, 0)
FTG_D(FTG_ST1A_25F4, st1a__MainGate_draw_red_fan, (s16 a, s16 b, s16 c, s16 d), (a, b, c, d), a, b, ((u32)(u16)c << 16) | (u16)d)

/* Stage camera calls made inside st1a; pack three 16-bit setup arguments losslessly. */
FTG_D(FTG_ST1A_3B34, st1a__MainGate_set_stage1A_entry_request_at, (s8 a, s16 b, s16 c, s16 d, u16 e), (a,b,c,d,e), a,b, ((uint64_t)(u16)c << 32) | ((u32)(u16)d << 16) | e)
FTG_D(FTG_ST1A_3A14, st1a__Stg_sequence_pair_select_second_9714, (s32 a), (a), a,0,0)
FTG_D(FTG_ST1A_39DC, st1a__Stg_sequence_pair_select_first_9714, (s32 a), (a), a,0,0)
FTG_D(FTG_ST1A_3A4C, st1a__Stg_sequence_pair_step_player_b, (void), (), 0,0,0)

/* SDK matrix input/output and the stage anchor lookup are independent boundaries. */
FtApplySV *ft_hook_ApplyMatrixSV;
FtObjectLookup *ft_hook_Nearobj_lookup_id;
SVECTOR *__real_ApplyMatrixSV(MATRIX *, SVECTOR *, SVECTOR *);
u8 *__real_Nearobj_lookup_id(s32);
SVECTOR *__wrap_ApplyMatrixSV(MATRIX *m, SVECTOR *in, SVECTOR *out) {
    return ft_hook_ApplyMatrixSV ? ft_hook_ApplyMatrixSV(m,in,out) : __real_ApplyMatrixSV(m,in,out);
}
u8 *__wrap_Nearobj_lookup_id(s32 id) {
    return ft_hook_Nearobj_lookup_id ? ft_hook_Nearobj_lookup_id(id) : __real_Nearobj_lookup_id(id);
}

/* Track/view calls inside the st1a cutscene and the radial packet allocator. */
FTG_D(FTG_ST1A_6FBC, st1a__Stg_sequence_pair_select_first, (s32 a), (a), a,0,0)
FTG_D(FTG_ST1A_6FF4, st1a__Stg_sequence_pair_select_second, (s32 a), (a), a,0,0)
FTG_D(FTG_ST1A_6F38, st1a__MainGate_set_stage17_entry_request, (s8 a), (a), a,0,0)
u32 *__real_Effect_take_sprite_primitive(void);
u32 *__wrap_Effect_take_sprite_primitive(void) {
    return ft_gen_hook ? (u32 *)(intptr_t)ft_gen_hook(FTG_D464,0,0,0) : __real_Effect_take_sprite_primitive();
}

/* st1a initializer: preserve the production StgFn entry type. */
FTG_D(FTG_ST1A_2000, st1a__MainGate_queue_scaled_motion_near_object, (StgRec *a), (a), a,0,0)
/* m7-ovlbig2: exact-type doubles for the +308 actor dispatcher. */
/* Cone probe for the st19 body-part test. */
FtCone *ft_hook_Bearing_in_opposed_windows_vec;
s32 __real_Bearing_in_opposed_windows_vec(VECTOR *a, s32 b, s32 c, VECTOR *d, s32 e, s32 f);
s32 __wrap_Bearing_in_opposed_windows_vec(VECTOR *a, s32 b, s32 c, VECTOR *d, s32 e, s32 f) {
    if (ft_hook_Bearing_in_opposed_windows_vec) return ft_hook_Bearing_in_opposed_windows_vec(a,b,c,d,e,f);
    return __real_Bearing_in_opposed_windows_vec(a,b,c,d,e,f);
}
_Static_assert(FT_SAME_TYPE(__wrap_Bearing_in_opposed_windows_vec, Bearing_in_opposed_windows_vec), "cone double type");
FTG_DR(FTG_ST05_6254, st05__St05_paired_actor_take_hit, (StgRec *a), (a), a, 0, 0)
FTG_D(FTG_ST05_6528, st05__St05_swap_route_descriptors, (StgRec *a), (a), a, 0, 0)

/* m7-ovlbig2 st0b dispatcher: preserve all six bearing arguments. */
FtShortCone *ft_hook_Bearing_in_opposed_windows_svec;
s32 __real_Bearing_in_opposed_windows_svec(SVECTOR *a,s32 b,s32 c,SVECTOR *d,s32 e,s32 f);
s32 __wrap_Bearing_in_opposed_windows_svec(SVECTOR *a,s32 b,s32 c,SVECTOR *d,s32 e,s32 f) {
    if(ft_hook_Bearing_in_opposed_windows_svec) return ft_hook_Bearing_in_opposed_windows_svec(a,b,c,d,e,f);
    return __real_Bearing_in_opposed_windows_svec(a,b,c,d,e,f);
}
_Static_assert(FT_SAME_TYPE(__wrap_Bearing_in_opposed_windows_svec, Bearing_in_opposed_windows_svec), "short cone double type");
FTG_V(FTG_D4C0, Hud_life_gauge_blink_once, (void), (), 0, 0, 0)
FTG_DR(FTG_ST0B_6550, st0b__St0b_apply_multi_part_damage, (StgRec *a), (a), a, 0, 0)
FTG_D(FTG_ST0B_6E4C, st0b__Stg_emit_lake_actor_effect, (StgRec *a), (a), a, 0, 0)

/* m7-ovlbig2 st08 scene controller. The four signed halfwords of 159C
 * are packed losslessly into the generic hook's third word pair. */
FTG_V(FTG_C230, Moji_set_timer_value, (s32 a), (a), a, 0, 0)
FTG_V(FTG_C23C, Moji_set_number_value, (s32 a), (a), a, 0, 0)
FTG_R(FTG_A0A8, Sound_seq_slot_is_playing, (s32 a), (a), a, 0, 0)
FTG_DR(FTG_ST08_1508, st08__St08_insert_score_rank, (u8 *a, u32 b), (a,b), a, b, 0)
FTG_D(FTG_ST08_159C, st08__St08_set_uptown_entry_request, (s16 a,s16 b,s16 c,s16 d), (a,b,c,d), a, b, ((unsigned long long)(u32)(s32)c)|((unsigned long long)(u32)(s32)d<<32))
FTG_D(FTG_ST08_1604, st08__Stg_step_score_round, (StgRec *a), (a), a, 0, 0)
FTG_D(FTG_ST08_1798, st08__Stg_spawn_score_scene_objects, (void), (), 0, 0, 0)
FTG_D(FTG_ST08_1858, st08__St08_set_message_value_by_count, (void), (), 0, 0, 0)


/* m7-ovlbig3: exact production types; same-overlay calls need strong doubles. */
FTG_R(FTG_DIST303CC, Math_horizontal_distance_squared, (StgPos *a, StgPos *b), (a,b), a,b,0)
FTG_D(FTG_ST0B_6C90, st0b__St0b_spawn_burst_near_player, (StgRec *a), (a), a,0,0)
FTG_D(FTG_ST0B_6F6C, st0b__Stg_spawn_lake_actor_forward_burst, (StgRec *a), (a), a,0,0)

/* st05 hit/spin controller: exact production callee signatures. */
FTG_D(FTG_ST05_25FBC, st05__Stg_dispatch_f0B_handler, (StgRec *a), (a), a,0,0)
FTG_D(FTG_ST05_25FF8, st05__St05_dispatch_f0C_handler_b, (StgRec *a), (a), a,0,0)
FTG_D(FTG_ST05_267B0, st05__St05_spawn_timed_offset_effect, (StgRec *a, s32 b), (a,b), a,b,0)

/* st19 speed/flag helpers: exact production signatures; NULL hook runs the production function. */
FtSt19Helper *ft_hook_st19_helper;
s32 __real_st19__Stg_near_stand_anim(s32);
s32 st19__Stg_near_stand_anim(s32 a) {
    return ft_hook_st19_helper ? ft_hook_st19_helper(0x373C,NULL,a) : __real_st19__Stg_near_stand_anim(a);
}
s32 __real_st19__Stg_near_walk_anim(u8);
s32 st19__Stg_near_walk_anim(u8 a) {
    return ft_hook_st19_helper ? ft_hook_st19_helper(0x374C,NULL,a) : __real_st19__Stg_near_walk_anim(a);
}
s16 __real_st19__Stg_near_move_speed(StgRec *,s32);
s16 st19__Stg_near_move_speed(StgRec *r,s32 a) {
    return ft_hook_st19_helper ? (s16)ft_hook_st19_helper(0x378C,r,a) : __real_st19__Stg_near_move_speed(r,a);
}

/* st1a intro effects: exact production signatures, restored hooks per test. */
FtSt1aSpawn *ft_hook_st1a_B320;
FtSt1aBurst *ft_hook_st1a_B440;
StgFx *__real_st1a__MainGate_spawn_warmed_particle_emitter(u16 *,s8,s8,s16,s32,u8,u8);
StgFx *st1a__MainGate_spawn_warmed_particle_emitter(u16 *a,s8 b,s8 c,s16 d,s32 e,u8 f,u8 g) {
    return ft_hook_st1a_B320 ? ft_hook_st1a_B320(a,b,c,d,e,f,g) : __real_st1a__MainGate_spawn_warmed_particle_emitter(a,b,c,d,e,f,g);
}
StgFx *__real_st1a__MainGate_spawn_spinning_particle(s16,s16,s8,s16,s32,s32);
StgFx *st1a__MainGate_spawn_spinning_particle(s16 a,s16 b,s8 c,s16 d,s32 e,s32 f) {
    return ft_hook_st1a_B440 ? ft_hook_st1a_B440(a,b,c,d,e,f) : __real_st1a__MainGate_spawn_spinning_particle(a,b,c,d,e,f);
}

/* st1a homing trail: hit/normalization and the two tail helpers. */
FTG_D(FTG_ST1A_22BC8, st1a__MainGate_queue_homing_trail_near_object, (StgRec *a), (a), a,0,0)
FtHit37694 *ft_hook_hit37694;
FtVectorNormalS *ft_hook_VectorNormalS;
s32 __real_Contact_probe_and_damage(u8 *, s32);
s32 __wrap_Contact_probe_and_damage(u8 *a, s32 b) {
    if (ft_hook_hit37694) return ft_hook_hit37694(a,b);
    return ft_gen_hook ? (s32)ft_gen_hook(FTG_37694, FTG_ARG(a), FTG_ARG(b), 0) : __real_Contact_probe_and_damage(a,b);
}
void __real_VectorNormalS(VECTOR *, SVECTOR *);
void __wrap_VectorNormalS(VECTOR *a, SVECTOR *b) {
    if (ft_hook_VectorNormalS) ft_hook_VectorNormalS(a,b); else __real_VectorNormalS(a,b);
}

/* The four same-overlay actor-step callees are weakened only in functests. */
FtStage34Step *ft_hook_stage34_step;
void __real_st0a__Stg_turning_actor_check_attack(StgRec *);
void st0a__Stg_turning_actor_check_attack(StgRec *r) {
    if (ft_hook_stage34_step) ft_hook_stage34_step(r);
    else __real_st0a__Stg_turning_actor_check_attack(r);
}
void __real_st0c__Stg_turning_actor_check_attack(StgRec *);
void st0c__Stg_turning_actor_check_attack(StgRec *r) {
    if (ft_hook_stage34_step) ft_hook_stage34_step(r);
    else __real_st0c__Stg_turning_actor_check_attack(r);
}
void __real_st10__Stg_turning_actor_check_attack(StgRec *);
void st10__Stg_turning_actor_check_attack(StgRec *r) {
    if (ft_hook_stage34_step) ft_hook_stage34_step(r);
    else __real_st10__Stg_turning_actor_check_attack(r);
}
void __real_st11__Stg_turning_actor_check_attack(StgRec *);
void st11__Stg_turning_actor_check_attack(StgRec *r) {
    if (ft_hook_stage34_step) ft_hook_stage34_step(r);
    else __real_st11__Stg_turning_actor_check_attack(r);
}
_Static_assert(FT_SAME_TYPE(__wrap_Bearing_in_opposed_windows_vec, Bearing_in_opposed_windows_vec), "cone wrapper signature");

/* Cross-object pose call; the hook is set only by st06_Stg_step_saved_path_return. */
FtPoseAngles *ft_hook_Actor_pose_build_yxz;
void __real_Actor_pose_build_yxz(u8 *);
void __wrap_Actor_pose_build_yxz(u8 *rec) {
    if (ft_hook_Actor_pose_build_yxz) ft_hook_Actor_pose_build_yxz(rec);
    else __real_Actor_pose_build_yxz(rec);
}
_Static_assert(FT_SAME_TYPE(__wrap_Actor_pose_build_yxz, __real_Actor_pose_build_yxz), "pose wrapper signature");
_Static_assert(FT_SAME_TYPE(*ft_hook_Actor_pose_build_yxz, __real_Actor_pose_build_yxz), "pose hook signature");

FtMapValue *ft_hook_Map_tile_in_stage_rect;
s32 __real_Map_tile_in_stage_rect(s32, s16 *);
s32 __wrap_Map_tile_in_stage_rect(s32 n, s16 *pos) {
    if (ft_hook_Map_tile_in_stage_rect != NULL) return ft_hook_Map_tile_in_stage_rect(n, pos);
    return __real_Map_tile_in_stage_rect(n, pos);
}
_Static_assert(FT_SAME_TYPE(__wrap_Map_tile_in_stage_rect, __real_Map_tile_in_stage_rect), "map lookup wrapper type");
_Static_assert(FT_SAME_TYPE(*ft_hook_Map_tile_in_stage_rect, __real_Map_tile_in_stage_rect), "map lookup hook type");

_Static_assert(FT_SAME_TYPE(__real_Map_tile_in_stage_rect, Map_tile_in_stage_rect), "map production prototype");
_Static_assert(FT_SAME_TYPE(__real_Actor_pose_build_yxz, Actor_pose_build_yxz), "pose production prototype");

FtOuterProduct *ft_hook_OuterProduct0;
FtVectorNormal *ft_hook_VectorNormal;
FtNormalColour *ft_hook_NormalColorCol;
void __real_OuterProduct0(VECTOR *, VECTOR *, VECTOR *);
s32 __real_VectorNormal(VECTOR *, VECTOR *);
void __real_NormalColorCol(SVECTOR *, CVECTOR *, CVECTOR *);
void __wrap_OuterProduct0(VECTOR *a, VECTOR *b, VECTOR *out) {
    if (ft_hook_OuterProduct0) ft_hook_OuterProduct0(a,b,out); else __real_OuterProduct0(a,b,out);
}
s32 __wrap_VectorNormal(VECTOR *in, VECTOR *out) {
    return ft_hook_VectorNormal ? ft_hook_VectorNormal(in,out) : __real_VectorNormal(in,out);
}
void __wrap_NormalColorCol(SVECTOR *in, CVECTOR *rgb, CVECTOR *out) {
    if (ft_hook_NormalColorCol) ft_hook_NormalColorCol(in,rgb,out); else __real_NormalColorCol(in,rgb,out);
}
_Static_assert(FT_SAME_TYPE(__real_OuterProduct0, OuterProduct0), "cross product production prototype");
_Static_assert(FT_SAME_TYPE(__wrap_OuterProduct0, OuterProduct0), "cross product wrapper prototype");
_Static_assert(FT_SAME_TYPE(*ft_hook_OuterProduct0, OuterProduct0), "cross product hook prototype");
_Static_assert(FT_SAME_TYPE(__real_VectorNormal, VectorNormal), "normal production prototype");
_Static_assert(FT_SAME_TYPE(__wrap_VectorNormal, VectorNormal), "normal wrapper prototype");
_Static_assert(FT_SAME_TYPE(*ft_hook_VectorNormal, VectorNormal), "normal hook prototype");
_Static_assert(FT_SAME_TYPE(__real_NormalColorCol, NormalColorCol), "colour production prototype");
_Static_assert(FT_SAME_TYPE(__wrap_NormalColorCol, NormalColorCol), "colour wrapper prototype");
_Static_assert(FT_SAME_TYPE(*ft_hook_NormalColorCol, NormalColorCol), "colour hook prototype");

/* Camera fixture hooks are inactive for every other test. */
FtTransposeMatrix *ft_hook_TransposeMatrix;
FtApplyMatrixLV *ft_hook_ApplyMatrixLV;
MATRIX *__real_TransposeMatrix(MATRIX *, MATRIX *);
VECTOR *__real_ApplyMatrixLV(MATRIX *, VECTOR *, VECTOR *);
MATRIX *__wrap_TransposeMatrix(MATRIX *in, MATRIX *out) {
    return ft_hook_TransposeMatrix ? ft_hook_TransposeMatrix(in, out) : __real_TransposeMatrix(in, out);
}
VECTOR *__wrap_ApplyMatrixLV(MATRIX *m, VECTOR *in, VECTOR *out) {
    return ft_hook_ApplyMatrixLV ? ft_hook_ApplyMatrixLV(m, in, out) : __real_ApplyMatrixLV(m, in, out);
}
_Static_assert(FT_SAME_TYPE(__real_TransposeMatrix, TransposeMatrix), "transpose production prototype");
_Static_assert(FT_SAME_TYPE(__wrap_TransposeMatrix, TransposeMatrix), "transpose wrapper prototype");
_Static_assert(FT_SAME_TYPE(*ft_hook_TransposeMatrix, TransposeMatrix), "transpose hook prototype");
_Static_assert(FT_SAME_TYPE(__real_ApplyMatrixLV, ApplyMatrixLV), "apply production prototype");
_Static_assert(FT_SAME_TYPE(__wrap_ApplyMatrixLV, ApplyMatrixLV), "apply wrapper prototype");
_Static_assert(FT_SAME_TYPE(*ft_hook_ApplyMatrixLV, ApplyMatrixLV), "apply hook prototype");
/* Only the st0c walker fixture intercepts these production calls. */
int ft_st0c_walker_wrap;
void __real_st0c__Stg_route_point_event(StgRec *rec);
void st0c__Stg_route_point_event(StgRec *rec) {
    if (ft_st0c_walker_wrap && ft_gen_hook)
        ft_gen_hook(FTG_ST0C_9B1C, FTG_ARG(rec), 0, 0);
    else __real_st0c__Stg_route_point_event(rec);
}
void __real_st0c__Stg_route_actor_hit_on_contact(StgRec *rec);
void st0c__Stg_route_actor_hit_on_contact(StgRec *rec) {
    if (ft_st0c_walker_wrap && ft_gen_hook)
        ft_gen_hook(FTG_ST0C_A048, FTG_ARG(rec), 0, 0);
    else __real_st0c__Stg_route_actor_hit_on_contact(rec);
}

/* The actor-tick fixture records damage-helper entry independently per copy. */
int ft_famport2_actor_wrap;
s32 __real_st0c__Stg_actor_shadow_take_hit(StgRec *rec);
s32 st0c__Stg_actor_shadow_take_hit(StgRec *rec) {
    if (ft_famport2_actor_wrap && ft_gen_hook)
        return (s32)ft_gen_hook(FTG_FAMPORT2_DAMAGE, FTG_ARG(rec), 0, 0);
    return __real_st0c__Stg_actor_shadow_take_hit(rec);
}
s32 __real_st10__Stg_actor_shadow_take_hit(StgRec *rec);
s32 st10__Stg_actor_shadow_take_hit(StgRec *rec) {
    if (ft_famport2_actor_wrap && ft_gen_hook)
        return (s32)ft_gen_hook(FTG_FAMPORT2_DAMAGE, FTG_ARG(rec), 0, 0);
    return __real_st10__Stg_actor_shadow_take_hit(rec);
}
s32 __real_st11__Stg_actor_shadow_take_hit(StgRec *rec);
s32 st11__Stg_actor_shadow_take_hit(StgRec *rec) {
    if (ft_famport2_actor_wrap && ft_gen_hook)
        return (s32)ft_gen_hook(FTG_FAMPORT2_DAMAGE, FTG_ARG(rec), 0, 0);
    return __real_st11__Stg_actor_shadow_take_hit(rec);
}
FtSt05Direction *ft_hook_st05_direction, *ft_hook_st05_alternate;
s16 __real_st05__St05_select_adjacent_route_exit(StgRec *);
s32 __real_st05__St05_select_actor_exit_direction(StgRec *);
s16 st05__St05_select_adjacent_route_exit(StgRec *rec) {
    return ft_hook_st05_direction ? ft_hook_st05_direction(rec) : __real_st05__St05_select_adjacent_route_exit(rec);
}
s32 st05__St05_select_actor_exit_direction(StgRec *rec) {
    return ft_hook_st05_alternate ? ft_hook_st05_alternate(rec) : __real_st05__St05_select_actor_exit_direction(rec);
}
_Static_assert(FT_SAME_TYPE(st05__St05_select_adjacent_route_exit, St05_select_adjacent_route_exit), "route direction type");
_Static_assert(FT_SAME_TYPE(st05__St05_select_actor_exit_direction, St05_select_actor_exit_direction), "route alternate type");

/* st08 hit handler: preserve the real signatures and forward when inactive. */
FtGenHook *ft_hook_st08_hit;
u8 *__real_Pool_take_class20_actor(void);
u8 *__wrap_Pool_take_class20_actor(void) {
    return ft_hook_st08_hit ? (u8 *)(intptr_t)ft_hook_st08_hit(FTG_ST08_31418, 0, 0, 0) : __real_Pool_take_class20_actor();
}
void __real_st08__Stg_fx_matrix_build(StgFx *, s16);
void st08__Stg_fx_matrix_build(StgFx *rec, s16 scale) {
    if (ft_hook_st08_hit) ft_hook_st08_hit(FTG_ST08_BCBC, FTG_ARG(rec), scale, 0);
    else __real_st08__Stg_fx_matrix_build(rec, scale);
}
void __real_st08__St08_add_struck_object_near_entry(StgRec *);
void st08__St08_add_struck_object_near_entry(StgRec *rec) {
    if (ft_hook_st08_hit) ft_hook_st08_hit(FTG_ST08_BD3C, FTG_ARG(rec), 0, 0);
    else __real_st08__St08_add_struck_object_near_entry(rec);
}
_Static_assert(FT_SAME_TYPE(__real_st08__Stg_fx_matrix_build, st08__Stg_fx_matrix_build), "hit matrix signature");
_Static_assert(FT_SAME_TYPE(__real_st08__St08_add_struck_object_near_entry, st08__St08_add_struck_object_near_entry), "hit collision signature");

/* st13 hit handler: fixture-private hooks; inactive calls retain production behavior. */
FtGenHook *ft_hook_st13_hit;
void __real_st13__Stg_integrate_clamped_velocity(StgRec *);
void st13__Stg_integrate_clamped_velocity(StgRec *rec) {
    if (ft_hook_st13_hit) ft_hook_st13_hit(FTG_ST13_MOVE, FTG_ARG(rec), 0, 0);
    else __real_st13__Stg_integrate_clamped_velocity(rec);
}
void __real_st13__Stg_throwable_set_break_fx(StgRec *, StgFx *);
void st13__Stg_throwable_set_break_fx(StgRec *rec, StgFx *child) {
    if (ft_hook_st13_hit) ft_hook_st13_hit(FTG_ST13_HIT, FTG_ARG(rec), FTG_ARG(child), 0);
    else __real_st13__Stg_throwable_set_break_fx(rec, child);
}
s32 __real_st13__Stg_throwable_hit_bounce(StgRec *);
s32 st13__Stg_throwable_hit_bounce(StgRec *rec) {
    return ft_hook_st13_hit ? (s32)ft_hook_st13_hit(FTG_ST13_CHECK, FTG_ARG(rec), 0, 0) : __real_st13__Stg_throwable_hit_bounce(rec);
}
_Static_assert(FT_SAME_TYPE(__real_st13__Stg_integrate_clamped_velocity, st13__Stg_integrate_clamped_velocity), "st13 movement signature");
_Static_assert(FT_SAME_TYPE(__real_st13__Stg_throwable_set_break_fx, st13__Stg_throwable_set_break_fx), "st13 hit signature");
_Static_assert(FT_SAME_TYPE(__real_st13__Stg_throwable_hit_bounce, st13__Stg_throwable_hit_bounce), "st13 check signature");

/* st02_St02_step_tumbling_arc_fx and st05_Stg_award_a_turn install this hook only while active;
 * all other calls retain the real library behavior. */
FtRotY *ft_hook_RotMatrixZ;
MATRIX *__real_RotMatrixZ(s32 r, MATRIX *m);
MATRIX *__wrap_RotMatrixZ(s32 r, MATRIX *m) {
    return ft_hook_RotMatrixZ ? ft_hook_RotMatrixZ(r, m) : __real_RotMatrixZ(r, m);
}
_Static_assert(FT_SAME_TYPE(__real_RotMatrixZ, RotMatrixZ), "RotMatrixZ real signature");
_Static_assert(FT_SAME_TYPE(__wrap_RotMatrixZ, RotMatrixZ), "RotMatrixZ wrapper signature");

/* st05_Stg_near_mode2_walk: these C callees live in the caller's translation unit;
 * the functest-only overlay copy weakens them. NULL runs production code. */
FtGenHook *ft_hook_st05_countdown;
u8 __real_st05__Stg_player_in_front_box(StgRec *, s32, s32);
u8 st05__Stg_player_in_front_box(StgRec *r, s32 a, s32 b) {
    return ft_hook_st05_countdown ? (u8)ft_hook_st05_countdown(FTG_ST05_FRONT, FTG_ARG(r), a, b)
                                : __real_st05__Stg_player_in_front_box(r, a, b);
}
s32 __real_st05__Stg_near_stand_anim(s32);
s32 st05__Stg_near_stand_anim(s32 a) {
    return ft_hook_st05_countdown ? (s32)ft_hook_st05_countdown(FTG_ST05_ANIM, a, 0, 0)
                                : __real_st05__Stg_near_stand_anim(a);
}
_Static_assert(FT_SAME_TYPE(__real_st05__Stg_player_in_front_box, st05__Stg_player_in_front_box), "st05 front-box signature");
_Static_assert(FT_SAME_TYPE(__real_st05__Stg_near_stand_anim, st05__Stg_near_stand_anim), "st05 animation lookup signature");

/* st05_St05_step_phase_object_modes: the five helpers of the phase object's per-frame handler live in its own translation unit (text_80116F7C.c);
 * the functest-only overlay copy weakens them. NULL runs production code. St05_apply_hit_damage's production parameters are the unit's
 * file-local record types (St05Hit, St05HitSub), so the double takes them as byte pointers, as its own test declares it. */
FtGenHook *ft_hook_st05_phase_obj;
#define FT_ST05_PHASE_DOUBLE(KIND, NAME, T1, T2)                                                   \
    void __real_st05__##NAME(T1 *, T2 *);                                                          \
    void st05__##NAME(T1 *r, T2 *s) {                                                              \
        if (ft_hook_st05_phase_obj) ft_hook_st05_phase_obj(KIND, 0, FTG_ARG(r), FTG_ARG(s));       \
        else __real_st05__##NAME(r, s);                                                            \
    }                                                                                              \
    _Static_assert(FT_SAME_TYPE(__real_st05__##NAME, st05__##NAME), "st05 " #NAME " double signature");
FT_ST05_PHASE_DOUBLE(FTG_ST05_93C8, St05_apply_hit_damage, u8, u8)
FT_ST05_PHASE_DOUBLE(FTG_ST05_948C, St05_tick_timer_and_test_walk_bounds, u8, u16)
FT_ST05_PHASE_DOUBLE(FTG_ST05_9718, St05_step_turn_angle_ramp, u8, u16)
FT_ST05_PHASE_DOUBLE(FTG_ST05_9A90, St05_turn_tilt_or_sway, u8, u16)
FT_ST05_PHASE_DOUBLE(FTG_ST05_9BE0, St05_ease_height_to_selected_level, u8, u16)
#undef FT_ST05_PHASE_DOUBLE
/* st05_St05_tick_timer_and_test_walk_bounds: its same-file callee, the walk-box test (x, z, quarter): the hook gets the arguments and answers for it. */
s32 __real_st05__St05_is_outside_walk_bounds(s16, s16, u32);
s32 st05__St05_is_outside_walk_bounds(s16 x, s16 z, u32 d) {
    if (ft_hook_st05_phase_obj) return (s32)ft_hook_st05_phase_obj(FTG_ST05_953C, x, z, d);
    return __real_st05__St05_is_outside_walk_bounds(x, z, d);
}
_Static_assert(FT_SAME_TYPE(__real_st05__St05_is_outside_walk_bounds, st05__St05_is_outside_walk_bounds), "st05 St05_is_outside_walk_bounds double signature");

/* st03_Stg_near_mode2_pick (idle-choice families): the speed, walk-kind and idle-kind
 * helpers of each copy run for real; with the private hook set the call is also
 * reported with its arguments and the real result (c), and the hook's value is
 * returned. st05 uses the Stg_near_stand_anim double above for the idle-kind call. */
FtGenHook *ft_hook_idle_choice;
#define FT_IDLE_SPEED(NAME)                                                         \
    s16 __real_##NAME(StgRec *, s32);                                               \
    s16 NAME(StgRec *r, s32 m) {                                                    \
        s16 v = __real_##NAME(r, m);                                                \
        return ft_hook_idle_choice ? (s16)ft_hook_idle_choice(FTG_IDLE_SPEED, FTG_ARG(r), m, v) : v; \
    }                                                                               \
    _Static_assert(FT_SAME_TYPE(__real_##NAME, NAME), #NAME " signature");
#define FT_IDLE_KIND(K, NAME, T)                                                    \
    s32 __real_##NAME(T);                                                           \
    s32 NAME(T a) {                                                                 \
        s32 v = __real_##NAME(a);                                                   \
        return ft_hook_idle_choice ? (s32)ft_hook_idle_choice(K, a, 0, v) : v;      \
    }                                                                               \
    _Static_assert(FT_SAME_TYPE(__real_##NAME, NAME), #NAME " signature");
FT_IDLE_SPEED(st03__Stg_near_move_speed) FT_IDLE_KIND(FTG_IDLE_WALK, st03__Stg_near_walk_anim, u8) FT_IDLE_KIND(FTG_IDLE_IDLE, st03__Stg_near_stand_anim, s32)
FT_IDLE_SPEED(st04__Stg_near_move_speed) FT_IDLE_KIND(FTG_IDLE_WALK, st04__Stg_near_walk_anim, u8) FT_IDLE_KIND(FTG_IDLE_IDLE, st04__Stg_near_stand_anim, s32)
FT_IDLE_SPEED(st05__Stg_near_move_speed) FT_IDLE_KIND(FTG_IDLE_WALK, st05__Stg_near_walk_anim, u8)
FT_IDLE_SPEED(st08__Stg_near_move_speed) FT_IDLE_KIND(FTG_IDLE_WALK, st08__Stg_near_walk_anim, u8) FT_IDLE_KIND(FTG_IDLE_IDLE, st08__Stg_near_stand_anim, s32)
FT_IDLE_SPEED(st0b__Stg_near_move_speed) FT_IDLE_KIND(FTG_IDLE_WALK, st0b__Stg_near_walk_anim, u8) FT_IDLE_KIND(FTG_IDLE_IDLE, st0b__Stg_near_stand_anim, s32)
FT_IDLE_SPEED(st06__Stg_near_move_speed) FT_IDLE_KIND(FTG_IDLE_WALK, st06__Stg_near_walk_anim, u8) FT_IDLE_KIND(FTG_IDLE_IDLE, st06__Stg_near_stand_anim, s32)
FT_IDLE_SPEED(st0c__Stg_near_move_speed) FT_IDLE_KIND(FTG_IDLE_WALK, st0c__Stg_near_walk_anim, u8) FT_IDLE_KIND(FTG_IDLE_IDLE, st0c__Stg_near_stand_anim, s32)
FT_IDLE_SPEED(st1a__Stg_near_move_speed) FT_IDLE_KIND(FTG_IDLE_WALK, st1a__Stg_near_walk_anim, u8) FT_IDLE_KIND(FTG_IDLE_IDLE, st1a__Stg_near_stand_anim, s32)
FT_IDLE_SPEED(st1b__Stg_near_move_speed) FT_IDLE_KIND(FTG_IDLE_WALK, st1b__Stg_near_walk_anim, u8) FT_IDLE_KIND(FTG_IDLE_IDLE, st1b__Stg_near_stand_anim, s32)

/* stagefix1 row tail: signatures from st11/text.c; inactive outside its fixture. */
FtGenHook *ft_hook_stagefix1;
s16 __real_st11__Stg_near_move_speed(StgRec *, s32);
s16 st11__Stg_near_move_speed(StgRec *r, s32 mode) {
    if (ft_hook_stagefix1) return (s16)ft_hook_stagefix1(FT_STAGEFIX_SPEED, FTG_ARG(r), mode, 0);
    return __real_st11__Stg_near_move_speed(r, mode);
}
s32 __real_st11__Stg_near_stand_anim(s32);
s32 st11__Stg_near_stand_anim(s32 kind) {
    if (ft_hook_stagefix1) return (s32)ft_hook_stagefix1(FT_STAGEFIX_EBC, kind, 0, 0);
    return __real_st11__Stg_near_stand_anim(kind);
}
s32 __real_st11__Stg_near_walk_anim(u8);
s32 st11__Stg_near_walk_anim(u8 kind) {
    if (ft_hook_stagefix1) return (s32)ft_hook_stagefix1(FT_STAGEFIX_ECC, kind, 0, 0);
    return __real_st11__Stg_near_walk_anim(kind);
}

/* stagefix1 roll: same-overlay boundaries, forwarding unless fixture active. */
void __real_st11__Stg_shot_fx_spawn(StgRec *, s32);
void st11__Stg_shot_fx_spawn(StgRec *r, s32 mode) {
    if (ft_hook_stagefix1) ft_hook_stagefix1(FT_STAGEFIX_ROLL_STEP, FTG_ARG(r), mode, 0);
    else __real_st11__Stg_shot_fx_spawn(r, mode);
}
void __real_st11__Stg_near_obj_register(StgRec *);
void st11__Stg_near_obj_register(StgRec *r) {
    if (ft_hook_stagefix1) ft_hook_stagefix1(FT_STAGEFIX_REGISTER, FTG_ARG(r), 0, 0);
    else __real_st11__Stg_near_obj_register(r);
}

/* st11 stage-entry controller, void(void), same-TU C double. */
FTG_D(FTG_ST11_0284, st11__Stg_entry_finish_tracking_and_flags, (void), (), 0, 0, 0)

FTG_D(FTG_ST13_3A4C, st13__Stg_leaper_pick_action, (StgRec * a), (a), a, 0, 0)

FTG_D(FTG_ST17_7AEC, st17__St17_step_actor_script_pair, (void *a, void *b), (a, b), a, b, 0)

FTG_D(FTG_ST17_A3A8, st17__Stg_step_model_row_halfword_script_pair_2A_40, (void *a, void *b), (a, b), a, b, 0)

/* st17 init fixtures opt in; all other tests retain the real helper bodies. */
FtGenHook *ft_hook_st17_init;
s32 __real_st17__St17_alloc_kind_effect(StgRec *, s32, void *);
s32 st17__St17_alloc_kind_effect(StgRec *obj, s32 kind, void *base) {
    return ft_hook_st17_init
        ? (s32)ft_hook_st17_init(FTG_ST17_5A0C, FTG_ARG(obj), kind, FTG_ARG(base))
        : __real_st17__St17_alloc_kind_effect(obj, kind, base);
}
void __real_st17__St17_spawn_flyby_fx_set_18(StgRec *);
void st17__St17_spawn_flyby_fx_set_18(StgRec *obj) {
    if (ft_hook_st17_init) ft_hook_st17_init(FTG_ST17_1990, FTG_ARG(obj), 0, 0);
    else __real_st17__St17_spawn_flyby_fx_set_18(obj);
}

FtGenHook *ft_hook_st06_Stg_step_actor_motion_snapshot;


FtGenHook *ft_hook_st00_St00_set_matrix_at_slot0_actor_midpoint;

MATRIX *__real_MulMatrix0(MATRIX *, MATRIX *, MATRIX *);

MATRIX *__wrap_MulMatrix0(MATRIX *a, MATRIX *b, MATRIX *c) { if (ft_hook_st00_St00_set_matrix_at_slot0_actor_midpoint) { ft_hook_st00_St00_set_matrix_at_slot0_actor_midpoint(FTG_MUL0, FTG_ARG(a), FTG_ARG(b), FTG_ARG(c)); return c; } return __real_MulMatrix0(a, b, c); }

_Static_assert(FT_SAME_TYPE(__wrap_MulMatrix0, MulMatrix0), "MulMatrix0 wrapper type");

FtGenHook *ft_hook_st00_Stg_breakable_tip_over;

s32 __real_SquareRoot0(s32);

s32 __wrap_SquareRoot0(s32 a) { if (ft_hook_st00_Stg_breakable_tip_over) return (s32)ft_hook_st00_Stg_breakable_tip_over(FTG_ROOT0, a, 0, 0); if (ft_hook_solsw105) return (s32)ft_hook_solsw105(FTG_SQROOT0, FTG_ARG(a), 0, 0); return __real_SquareRoot0(a); }

s32 __real_ratan2(s32, s32);

s32 __wrap_ratan2(s32 a, s32 b) { if (ft_hook_st00_Stg_breakable_tip_over) return (s32)ft_hook_st00_Stg_breakable_tip_over(FTG_ATAN2, a, b, 0); if (ft_hook_solsw105) return (s32)ft_hook_solsw105(FTG_ATAN2, FTG_ARG(a), FTG_ARG(b), 0); return __real_ratan2(a, b); }

MATRIX *__real_RotMatrixX(s32, MATRIX *);

MATRIX *__wrap_RotMatrixX(s32 a, MATRIX *b) { if (ft_hook_st00_Stg_breakable_tip_over) { ft_hook_st00_Stg_breakable_tip_over(FTG_ROTX, a, FTG_ARG(b), 0); return b; } return __real_RotMatrixX(a, b); }

_Static_assert(FT_SAME_TYPE(__wrap_SquareRoot0, SquareRoot0), "SquareRoot0 wrapper type");

_Static_assert(FT_SAME_TYPE(__wrap_ratan2, ratan2), "ratan2 wrapper type");

_Static_assert(FT_SAME_TYPE(__wrap_RotMatrixX, RotMatrixX), "RotMatrixX wrapper type");

FTG_D(FTG_ST0B_3BC8, st0b__Stg_init_script_pair_cursor_c, (void *a, StgTabRec *b, s32 c), (a,b,c), a,b,c)

FTG_D(FTG_ST0B_2D90, st0b__Stg_init_script_pair_cursor, (void *a, StgTabRec *b, s32 c), (a,b,c), a,b,c)

FTG_D(FTG_ST0B_4404, st0b__Stg_init_script_pair_cursor_d, (void *a, StgTabRec *b, s32 c), (a,b,c), a,b,c)

FTG_D(FTG_ST0B_33C8, st0b__Stg_init_script_pair_cursor_b, (void *a, StgTabRec *b, s32 c), (a,b,c), a,b,c)

FTG_D(FTG_ST0B_2DD8, st0b__Stg_step_model_row_halfword_script_pair_rows_10_12, (void *a, void *b), (a,b), a,b,0)

FTG_D(FTG_ST0B_3410, st0b__Stg_step_model_row_halfword_script_pair_rows_10_12_b, (void *a, void *b), (a,b), a,b,0)

FTG_D(FTG_ST0B_3C10, st0b__Stg_step_model_row_halfword_script_pair_2A_40_a, (void *a, void *b), (a,b), a,b,0)

FTG_D(FTG_ST0B_444C, st0b__Stg_step_model_row_halfword_script_pair_2A_40_b, (void *a, void *b), (a,b), a,b,0)
/* st0b's St0b_step_lake_multipart_companion and St0b_set_actor_or_parts_tint (C, called by St0b_init_lake_multipart_companion and St0b_init_actor_chase_group in their own translation unit: FUNCTEST_OVL_DOUBLES) */
FTG_D(FTG_ST0B_CD90, st0b__St0b_step_lake_multipart_companion, (StgRec * a), (a), a, 0, 0)
void St0b_step_lake_multipart_companion(StgRec *);
_Static_assert(FT_SAME_TYPE(st0b__St0b_step_lake_multipart_companion, St0b_step_lake_multipart_companion), "st0b step double type");
FTG_D(FTG_ST0B_B8D4, st0b__St0b_set_actor_or_parts_tint, (StgRec * a, s16 b), (a, b), a, b, 0)
void St0b_set_actor_or_parts_tint(StgRec *, s16);
_Static_assert(FT_SAME_TYPE(st0b__St0b_set_actor_or_parts_tint, St0b_set_actor_or_parts_tint), "st0b setup double type");
/* st0b's Stg_update_multi_part_actor (C, called by Stg_init_lake_multipart_actor in its own translation unit: FUNCTEST_OVL_DOUBLES) */
FTG_D(FTG_ST0B_48FC, st0b__Stg_update_multi_part_actor, (StgRec * a), (a), a, 0, 0)
void Stg_update_multi_part_actor(StgRec *);
_Static_assert(FT_SAME_TYPE(st0b__Stg_update_multi_part_actor, Stg_update_multi_part_actor), "st0b component step double type");
/* st19's St19_update_proximity_actor (the step func_80107724 runs last, in its own translation unit: FUNCTEST_OVL_DOUBLES) */
FTG_D(FTG_ST19_7DD4, st19__St19_update_proximity_actor, (StgRec * a), (a), a, 0, 0)
void St19_update_proximity_actor(StgRec *);
_Static_assert(FT_SAME_TYPE(st19__St19_update_proximity_actor, St19_update_proximity_actor), "st19 step double type");
/* st19's callees of St19_step_group_09_actor_cues and St19_step_group_0B_actor_cues (the two scene-script steps, own overlay: FUNCTEST_OVL_DOUBLES) */
FTG_D(FTG_ST19_4668, st19__Stg_start_first_script_cursor, (void * a, St19ScriptCur * b, s32 c), (a, b, c), a, b, c)
FTG_D(FTG_ST19_4690, st19__Stg_start_second_script_cursor, (void * a, St19ScriptCur * b, s32 c), (a, b, c), a, b, c)
FTG_D(FTG_ST19_41B8, st19__St19_dispatch_group_09_phase, (StgRec * a), (a), a, 0, 0)
FTG_D(FTG_ST19_46B8, st19__Stg_step_model_row_script_pair_rows_10_12, (StgRec * a, St19ScriptCur * b), (a, b), a, b, 0)
FTG_D(FTG_ST19_6060, st19__Stg_start_first_script_cursor_b, (void * a, St19ScriptCur * b, s32 c), (a, b, c), a, b, c)
FTG_D(FTG_ST19_6038, st19__Stg_start_second_script_cursor_b, (void * a, St19ScriptCur * b, s32 c), (a, b, c), a, b, c)
FTG_D(FTG_ST19_5888, st19__St19_dispatch_group_0B_phase, (StgRec * a), (a), a, 0, 0)
FTG_D(FTG_ST19_6088, st19__Stg_step_model_row_script_pair_2A_40, (StgRec * a, St19ScriptCur * b), (a, b), a, b, 0)
void func_80114668(void *, St19ScriptCur *, s32);
void func_80114690(void *, St19ScriptCur *, s32);
void St19_dispatch_group_09_phase(StgRec *);
void Stg_step_model_row_script_pair_rows_10_12(StgRec *, St19ScriptCur *);
void func_80116060(void *, St19ScriptCur *, s32);
void func_80116038(void *, St19ScriptCur *, s32);
void St19_dispatch_group_0B_phase(StgRec *);
void Stg_step_model_row_script_pair_2A_40(StgRec *, St19ScriptCur *);
_Static_assert(FT_SAME_TYPE(st19__Stg_start_first_script_cursor, func_80114668), "st19 init A double type");
_Static_assert(FT_SAME_TYPE(st19__Stg_start_second_script_cursor, func_80114690), "st19 init B double type");
_Static_assert(FT_SAME_TYPE(st19__St19_dispatch_group_09_phase, St19_dispatch_group_09_phase), "st19 dispatch double type");
_Static_assert(FT_SAME_TYPE(st19__Stg_step_model_row_script_pair_rows_10_12, Stg_step_model_row_script_pair_rows_10_12), "st19 tail double type");
_Static_assert(FT_SAME_TYPE(st19__Stg_start_first_script_cursor_b, func_80116060), "st19 init A2 double type");
_Static_assert(FT_SAME_TYPE(st19__Stg_start_second_script_cursor_b, func_80116038), "st19 init B2 double type");
_Static_assert(FT_SAME_TYPE(st19__St19_dispatch_group_0B_phase, St19_dispatch_group_0B_phase), "st19 dispatch2 double type");
_Static_assert(FT_SAME_TYPE(st19__Stg_step_model_row_script_pair_2A_40, Stg_step_model_row_script_pair_2A_40), "st19 tail2 double type");

int ft_solsw100_entry_wrap;
void __real_Table_lookup_entry_alt(u8 *, u8 *);
/* shared by st06 Stg_step_actor_motion_snapshot's test (own hook) and st0b St0b_start_animation_0_script_row_0's (flag + generic hook) */
void __wrap_Table_lookup_entry_alt(u8 *a, u8 *b) {
    if (ft_hook_st06_Stg_step_actor_motion_snapshot) ft_hook_st06_Stg_step_actor_motion_snapshot(FTG_F9EC, FTG_ARG(a), FTG_ARG(b), 0);
    else if (ft_hook_st17_ftcov1n) ft_hook_st17_ftcov1n(FTG_F9EC, FTG_ARG(a), FTG_ARG(b), 0);
    else if (ft_solsw100_entry_wrap && ft_gen_hook) ft_gen_hook(FTG_SOLSW100_F9EC, FTG_ARG(a), FTG_ARG(b), 0);
    else __real_Table_lookup_entry_alt(a, b);
}

FTG_D(FTG_ST09_600C, st09__Stg_leaper_pick_action, (StgRec *a), (a), a, 0, 0)

FTG_D(FTG_ST09_B084, st09__Stg_actor_variant_step, (u8 *a), (a), a, 0, 0)

FTG_D(FTG_ST09_9FA0, st09__Stg_interactive_object_setup, (StgRec *a), (a), a, 0, 0)
FTG_DR(FTG_ST09_AA1C, st09__Stg_interactive_object_facing_test, (StgRec *a), (a), a, 0, 0)
FTG_DR(FTG_ST09_A9D0, st09__Stg_interactive_object_available, (StgRec *a), (a), a, 0, 0) /* st09_Stg_interactive_object_state.c (m7-fakematch3) */

int ft_st09_d6ec_wrap;
void __real_st09__Stg_take_hit_stun_threshold(StgRec *a);
void st09__Stg_take_hit_stun_threshold(StgRec *a) { if (ft_st09_d6ec_wrap && ft_gen_hook) ft_gen_hook(FTG_ST09_D838, FTG_ARG(a), 0, 0); else __real_st09__Stg_take_hit_stun_threshold(a); }
void __real_st09__Stg_ground_check_flags(StgRec *a);
void st09__Stg_ground_check_flags(StgRec *a) { if (ft_st09_d6ec_wrap && ft_gen_hook) ft_gen_hook(FTG_ST09_DB84, FTG_ARG(a), 0, 0); else __real_st09__Stg_ground_check_flags(a); }
void __real_st09__Stg_actor_queue_near_record(StgRec *a);
void st09__Stg_actor_queue_near_record(StgRec *a) { if (ft_st09_d6ec_wrap && ft_gen_hook) ft_gen_hook(FTG_ST09_DAFC, FTG_ARG(a), 0, 0); else __real_st09__Stg_actor_queue_near_record(a); }

int ft_st09_e94c_wrap;
s32 __real_Math_distance_3s16_rec(u8 *a, u8 *b);
s32 __wrap_Math_distance_3s16_rec(u8 *a, u8 *b) { if ((ft_st09_e94c_wrap || ft_st1a_damage_step_wrap) && ft_gen_hook) return (s32)ft_gen_hook(FTG_302E4, FTG_ARG(a), FTG_ARG(b), 0); if (ft_hook_solsw105) return (s32)ft_hook_solsw105(FTG_302E4, FTG_ARG(a), FTG_ARG(b), 0); return __real_Math_distance_3s16_rec(a,b); }
s32 __real_st09__Stg_enemy_hit_step(StgRec *a);
s32 st09__Stg_enemy_hit_step(StgRec *a) { return ft_st09_e94c_wrap && ft_gen_hook ? (s32)ft_gen_hook(FTG_ST09_F8E8, FTG_ARG(a), 0, 0) : __real_st09__Stg_enemy_hit_step(a); }

FTG_D(FTG_ST14_E594, st14__Stg_init_script_pair_cursor, (s32 a, StgTabRec *b, s32 c), (a, b, c), a, b, c)

FTG_D(FTG_ST14_91D8, st14__Stg_actor_variant_step, (u8 *a), (a), a, 0, 0)

FTG_D(FTG_ST1D_8808, st1d__Stg_actor_variant_step, (StgRec *a), (a), a, 0, 0)

FTG_D(FTG_ST14_3B10, st14__Stg_scene_flag_wait_and_shrink, (u8 *a), (a), a, 0, 0)

FtAlloc *ft_hook_Pool_take_classE0_object;
u8 *__real_Pool_take_classE0_object(void);
u8 *Pool_take_classE0_object(void) { if (ft_hook_Pool_take_classE0_object) return ft_hook_Pool_take_classE0_object(); if (ft_hook_solsw105) return (u8 *)(intptr_t)ft_hook_solsw105(FTG_31734, 0, 0, 0); return __real_Pool_take_classE0_object(); }

FTG_D(FTG_ST14_80F4, st14__Stg_interactive_object_setup, (StgRec *a), (a), a, 0, 0)

FTG_DR(FTG_ST14_8B70, st14__Stg_interactive_object_facing_test, (StgRec *a), (a), a, 0, 0)
FTG_DR(FTG_ST14_8B24, st14__Stg_interactive_object_available, (StgRec *a), (a), a, 0, 0) /* st14_Stg_interactive_object_state.c (m7-d16sweep5) */

FtGenHook *ft_hook_st14_B840;

void __real_st14__Stg_take_hit_stun_threshold(StgRec *a);
void st14__Stg_take_hit_stun_threshold(StgRec *a) { if (ft_hook_st14_B840) ft_hook_st14_B840(FTG_ST14_B98C, FTG_ARG(a), 0, 0); else __real_st14__Stg_take_hit_stun_threshold(a); }

void __real_st14__Stg_ground_check_flags(StgRec *a);
void st14__Stg_ground_check_flags(StgRec *a) { if (ft_hook_st14_B840) ft_hook_st14_B840(FTG_ST14_BCD8, FTG_ARG(a), 0, 0); else __real_st14__Stg_ground_check_flags(a); }

void __real_st14__Stg_actor_queue_near_record(StgRec *a);
void st14__Stg_actor_queue_near_record(StgRec *a) { if (ft_hook_st14_B840) ft_hook_st14_B840(FTG_ST14_BC50, FTG_ARG(a), 0, 0); else __real_st14__Stg_actor_queue_near_record(a); }

FTG_DR(FTG_ST1D_3ACC, st1d__Stg_interactive_object_available, (StgRec *a), (a), a, 0, 0)

FtGenHook *ft_hook_st06_St06_cutscene_stage_step;
void __real_st06__St06_select_scene_script_by_flag_629(StgRec *);
void st06__St06_select_scene_script_by_flag_629(StgRec *r) { if (ft_hook_st06_St06_cutscene_stage_step) ft_hook_st06_St06_cutscene_stage_step(FTG_ST06_SCENE_INIT, FTG_ARG(r), 0, 0); else __real_st06__St06_select_scene_script_by_flag_629(r); }
void __real_st06__Stg_run_row_handler_b(StgHdlRec *);
void st06__Stg_run_row_handler_b(StgHdlRec *r) { if (ft_hook_st06_St06_cutscene_stage_step) ft_hook_st06_St06_cutscene_stage_step(FTG_ST06_SCENE_DISPATCH, FTG_ARG(r), 0, 0); else __real_st06__Stg_run_row_handler_b(r); }
void __real_Fog_first_setup(void);
void __wrap_Fog_first_setup(void) { if (ft_hook_st06_St06_cutscene_stage_step) ft_hook_st06_St06_cutscene_stage_step(FTG_ST06_SCENE_CAMERA, 0, 0, 0); else __real_Fog_first_setup(); }
void __real_Game_advance_pending_chapter(void);
void __wrap_Game_advance_pending_chapter(void) { if (ft_hook_st06_St06_cutscene_stage_step) ft_hook_st06_St06_cutscene_stage_step(FTG_ST06_SCENE_FINISH, 0, 0, 0); else __real_Game_advance_pending_chapter(); }

FtGenHook *ft_hook_solsw105;
void __real_st19__Stg_step_model_row_halfword_script_pair_rows_10_12(void *, void *);
void st19__Stg_step_model_row_halfword_script_pair_rows_10_12(void *a, void *b) { if (ft_hook_solsw105) ft_hook_solsw105(FTG_ST19_13A2C, FTG_ARG(a), FTG_ARG(b), 0); else __real_st19__Stg_step_model_row_halfword_script_pair_rows_10_12(a,b); }
void __real_st19__Stg_step_model_row_halfword_script_pair_2A_40(void *a, void *b);
void st19__Stg_step_model_row_halfword_script_pair_2A_40(void *a, void *b) { if (ft_hook_solsw105) ft_hook_solsw105(FTG_ST19_15008, FTG_ARG(a), FTG_ARG(b), 0); else __real_st19__Stg_step_model_row_halfword_script_pair_2A_40(a,b); }
s32 __real_SquareRoot0(s32 a);
s32 __real_ratan2(s32 a, s32 b);
void __real_st13__Stg_interactive_object_setup(StgRec *a);
void st13__Stg_interactive_object_setup(StgRec *a) { if (ft_hook_solsw105) ft_hook_solsw105(FTG_ST13_B9F0, FTG_ARG(a), 0, 0); else __real_st13__Stg_interactive_object_setup(a); }
s32 __real_st13__Stg_interactive_object_facing_test(StgRec *a);
s32 st13__Stg_interactive_object_facing_test(StgRec *a) { return ft_hook_solsw105 ? (s32)ft_hook_solsw105(FTG_ST13_C46C, FTG_ARG(a), 0, 0) : __real_st13__Stg_interactive_object_facing_test(a); }
s32 __real_st13__Stg_interactive_object_available(StgRec *a);
s32 st13__Stg_interactive_object_available(StgRec *a) { return ft_hook_solsw105 ? (s32)ft_hook_solsw105(FTG_ST13_C420, FTG_ARG(a), 0, 0) : __real_st13__Stg_interactive_object_available(a); } /* st13_Stg_interactive_object_state.c (m7-d16sweep5) */
s32 __real_st13__Stg_enemy_hit_step(StgRec *a);
s32 st13__Stg_enemy_hit_step(StgRec *a) { return ft_hook_solsw105 ? (s32)ft_hook_solsw105(FTG_ST13_1043C, FTG_ARG(a), 0, 0) : __real_st13__Stg_enemy_hit_step(a); }
s16 __real_st13__Stg_near_move_speed(StgRec *a, s32 b);
s16 st13__Stg_near_move_speed(StgRec *a, s32 b) { return ft_hook_solsw105 ? (s16)ft_hook_solsw105(FTG_ST13_B82C, FTG_ARG(a), FTG_ARG(b), 0) : __real_st13__Stg_near_move_speed(a,b); }
s32 __real_st13__Stg_near_stand_anim(s32 a);
s32 st13__Stg_near_stand_anim(s32 a) { return ft_hook_solsw105 ? (s32)ft_hook_solsw105(FTG_ST13_B7DC, FTG_ARG(a), 0, 0) : __real_st13__Stg_near_stand_anim(a); }
s32 __real_st13__Stg_near_walk_anim(u8 a);
s32 st13__Stg_near_walk_anim(u8 a) { return ft_hook_solsw105 ? (s32)ft_hook_solsw105(FTG_ST13_B7EC, FTG_ARG(a), 0, 0) : __real_st13__Stg_near_walk_anim(a); }
void __real_st13__Stg_actor_variant_step(StgRec *a);
void st13__Stg_actor_variant_step(StgRec *a) { if (ft_hook_solsw105) ft_hook_solsw105(FTG_ST13_CAD4, FTG_ARG(a), 0, 0); else __real_st13__Stg_actor_variant_step(a); }
void __real_st13__Stg_scene_flag_wait_and_shrink(u8 *a);
void st13__Stg_scene_flag_wait_and_shrink(u8 *a) { if (ft_hook_solsw105) ft_hook_solsw105(FTG_ST13_7640, FTG_ARG(a), 0, 0); else __real_st13__Stg_scene_flag_wait_and_shrink(a); }
void __real_Model_draw_jointed_st17(u8 *a);
void Model_draw_jointed_st17(u8 *a) { if (ft_hook_solsw105) ft_hook_solsw105(FTG_JOINTED17, FTG_ARG(a), 0, 0); else __real_Model_draw_jointed_st17(a); }

/* Wrap the existing double's fallback alias; its private active path is unchanged. */
void __real___real_Cd_control_b_retry(u8 a,u8 *b,u8 *c);
void __wrap___real_Cd_control_b_retry(u8 a,u8 *b,u8 *c) { if(ft_hook_solsw105)ft_hook_solsw105(FTG_CD_CONTROL_ALIAS,FTG_ARG(a),FTG_ARG(b),FTG_ARG(c));else __real___real_Cd_control_b_retry(a,b,c); }
u8 *__real_CdIntToPos(s32 a,u8 *b);
u8 *__wrap_CdIntToPos(s32 a,u8 *b) { return ft_hook_solsw105?(u8 *)(intptr_t)ft_hook_solsw105(FTG_CD_POSITION,FTG_ARG(a),FTG_ARG(b),0):__real_CdIntToPos(a,b); }
void __real_Cd_set_mix_volume(u8 a);
void Cd_set_mix_volume(u8 a) { if(ft_hook_solsw105)ft_hook_solsw105(FTG_CD_VOLUME,FTG_ARG(a),0,0);else __real_Cd_set_mix_volume(a); }

/* Bounded main frame-loop fixture: private hook; NULL forwards to production. */
void __real_Game_system_init(void);
void Game_system_init(void) { if(ft_hook_solsw105)ft_hook_solsw105(FTG_FRAME_INIT,0,0,0);else __real_Game_system_init(); }
void __real_Pads_update(void);
void Pads_update(void) { if(ft_hook_solsw105)ft_hook_solsw105(FTG_FRAME_PADS,0,0,0);else __real_Pads_update(); }
void __real_Debug_install_crash_handler(void);
void Debug_install_crash_handler(void) { if(ft_hook_solsw105)ft_hook_solsw105(FTG_FRAME_STARTUP,0,0,0);else __real_Debug_install_crash_handler(); }
void __real_Thread_slots_run(void);
void Thread_slots_run(void) { if(ft_hook_solsw105)ft_hook_solsw105(FTG_FRAME_STEP12C80,0,0,0);else __real_Thread_slots_run(); }
void __real_Cd_flush_marked_image_pages(void);
void Cd_flush_marked_image_pages(void) { if(ft_hook_solsw105)ft_hook_solsw105(FTG_FRAME_STEP17734,0,0,0);else __real_Cd_flush_marked_image_pages(); }
void __real_Stage_image_upload(void);
void Stage_image_upload(void) { if(ft_hook_solsw105)ft_hook_solsw105(FTG_FRAME_STEP178FC,0,0,0);else __real_Stage_image_upload(); }
void __real_Fade_draw_overlay(void);
void Fade_draw_overlay(void) { if(ft_hook_solsw105)ft_hook_solsw105(FTG_FRAME_STEP17B24,0,0,0);else __real_Fade_draw_overlay(); }
void __real_Sound_frame_step(void);
void Sound_frame_step(void) { if(ft_hook_solsw105)ft_hook_solsw105(FTG_FRAME_STEP1A110,0,0,0);else __real_Sound_frame_step(); }
void __real_Cd_supervise(void);
void Cd_supervise(void) { if(ft_hook_solsw105)ft_hook_solsw105(FTG_FRAME_CD_SUPERVISE,0,0,0);else __real_Cd_supervise(); }
void __real_Debug_draw_text(void);
void Debug_draw_text(void) { if(ft_hook_solsw105)ft_hook_solsw105(FTG_FRAME_STEP203A8,0,0,0);else __real_Debug_draw_text(); }
void __real_Moji_run_windows(void);
void Moji_run_windows(void) { if(ft_hook_solsw105)ft_hook_solsw105(FTG_FRAME_STEP53B40,0,0,0);else __real_Moji_run_windows(); }
void __real_Screen_fx_step(void);
void Screen_fx_step(void) { if(ft_hook_solsw105)ft_hook_solsw105(FTG_FRAME_STEP64060,0,0,0);else __real_Screen_fx_step(); }
void __real_Thread_open_slot(s32 a,void (*b)(void));
void Thread_open_slot(s32 a,void (*b)(void)) { if(ft_hook_solsw105)ft_hook_solsw105(FTG_FRAME_THREAD,a,(long long)(intptr_t)b,0);else __real_Thread_open_slot(a,b); }
void __real___main(void);
void __wrap___main(void) { if(ft_hook_solsw105)ft_hook_solsw105(FTG_FRAME_BOOT,0,0,0);else __real___main(); }
s32 __real_DrawSync(s32 a);
s32 __wrap_DrawSync(s32 a) { return ft_hook_solsw105?(s32)ft_hook_solsw105(FTG_FRAME_DRAW_SYNC,a,0,0):__real_DrawSync(a); }
void __real_ResetGraph(s32 a);
void __wrap_ResetGraph(s32 a) { if(ft_hook_solsw105)ft_hook_solsw105(FTG_FRAME_RESET_GRAPH,a,0,0);else __real_ResetGraph(a); }
void * __real_PutDispEnv(void *a);
void * __wrap_PutDispEnv(void *a) { return ft_hook_solsw105?(void *)(intptr_t)ft_hook_solsw105(FTG_FRAME_DISP_ENV,FTG_ARG(a),0,0):__real_PutDispEnv(a); }
void * __real_PutDrawEnv(void *a);
void * __wrap_PutDrawEnv(void *a) { return ft_hook_solsw105?(void *)(intptr_t)ft_hook_solsw105(FTG_FRAME_DRAW_ENV,FTG_ARG(a),0,0):__real_PutDrawEnv(a); }
void __real_DrawOTag(u32 *a);
void __wrap_DrawOTag(u32 *a) { if(ft_hook_solsw105)ft_hook_solsw105(FTG_FRAME_DRAW_OT,FTG_ARG(a),0,0);else __real_DrawOTag(a); }
u32 * __real_ClearOTagR(u32 *a,s32 b);
u32 * __wrap_ClearOTagR(u32 *a,s32 b) { return ft_hook_solsw105?(u32 *)(intptr_t)ft_hook_solsw105(FTG_FRAME_CLEAR_OT,FTG_ARG(a),b,0):__real_ClearOTagR(a,b); }
void __real_pc_hook_idle(int a);
void __wrap_pc_hook_idle(int a) { if(ft_hook_solsw105)ft_hook_solsw105(FTG_FRAME_IDLE,a,0,0);else __real_pc_hook_idle(a); }

FtSoundWord *ft_hook_Sound_queue_command_at_word;

int ft_stage_event_wrap;

s32 __real_st1a__MainGate_draw_screen_fade(s32 a);
s32 st1a__MainGate_draw_screen_fade(s32 a) { return ft_stage_event_wrap && ft_gen_hook ? (s32)ft_gen_hook(FTG_ST1A_7110, FTG_ARG(a), FTG_ARG(0), FTG_ARG(0)) : __real_st1a__MainGate_draw_screen_fade(a); }

int ft_st0e_init_wrap;

void __real_st0e__Stg_actor_variant_step(StgRec *a);
void st0e__Stg_actor_variant_step(StgRec *a) { if (ft_st0e_init_wrap && ft_gen_hook) ft_gen_hook(FTG_ST0E_28BC, FTG_ARG(a), FTG_ARG(0), FTG_ARG(0)); else __real_st0e__Stg_actor_variant_step(a); }

void __real_st0e__Stg_init_script_pair_cursor(s32 a, StgTabRec *b, s32 c);
void st0e__Stg_init_script_pair_cursor(s32 a, StgTabRec *b, s32 c) { if (ft_st0e_init_wrap && ft_gen_hook) ft_gen_hook(FTG_ST0E_1090, FTG_ARG(a), FTG_ARG(b), FTG_ARG(c)); else __real_st0e__Stg_init_script_pair_cursor(a, b, c); }

void __real_st0e__Stg_scene_flag_wait_and_shrink(StgRec *a);
void st0e__Stg_scene_flag_wait_and_shrink(StgRec *a) { if (ft_st0e_init_wrap && ft_gen_hook) ft_gen_hook(FTG_ST0E_B9D0, FTG_ARG(a), FTG_ARG(0), FTG_ARG(0)); else __real_st0e__Stg_scene_flag_wait_and_shrink(a); }

int ft_stage_sixmode_wrap;

void __real_st1a__Stg_interactive_object_setup(StgRec *a);
void st1a__Stg_interactive_object_setup(StgRec *a) { if (ft_stage_sixmode_wrap && ft_gen_hook) ft_gen_hook(FTG_ST1A_CA38, FTG_ARG(a), FTG_ARG(0), FTG_ARG(0)); else __real_st1a__Stg_interactive_object_setup(a); }

s32 __real_st1a__Stg_interactive_object_facing_test(StgRec *a);
s32 st1a__Stg_interactive_object_facing_test(StgRec *a) { return ft_stage_sixmode_wrap && ft_gen_hook ? (s32)ft_gen_hook(FTG_ST1A_D4B4, FTG_ARG(a), FTG_ARG(0), FTG_ARG(0)) : __real_st1a__Stg_interactive_object_facing_test(a); }
/* st1a_Stg_interactive_object_state.c (m7-fakematch3) */
s32 __real_st1a__Stg_interactive_object_available(StgRec *a);
s32 st1a__Stg_interactive_object_available(StgRec *a) { return ft_stage_sixmode_wrap && ft_gen_hook ? (s32)ft_gen_hook(FTG_ST1A_D468, FTG_ARG(a), FTG_ARG(0), FTG_ARG(0)) : __real_st1a__Stg_interactive_object_available(a); }

void __real_st0e__Stg_interactive_object_setup(StgRec *a);
void st0e__Stg_interactive_object_setup(StgRec *a) { if (ft_stage_sixmode_wrap && ft_gen_hook) ft_gen_hook(FTG_ST0E_12F0, FTG_ARG(a), FTG_ARG(0), FTG_ARG(0)); else __real_st0e__Stg_interactive_object_setup(a); }

s32 __real_st0e__Stg_interactive_object_facing_test(StgRec *a);
s32 st0e__Stg_interactive_object_facing_test(StgRec *a) { return ft_stage_sixmode_wrap && ft_gen_hook ? (s32)ft_gen_hook(FTG_ST0E_1D6C, FTG_ARG(a), FTG_ARG(0), FTG_ARG(0)) : __real_st0e__Stg_interactive_object_facing_test(a); }
s32 __real_st0e__Stg_interactive_object_available(StgRec *a);
s32 st0e__Stg_interactive_object_available(StgRec *a) { return ft_stage_sixmode_wrap && ft_gen_hook ? (s32)ft_gen_hook(FTG_ST0E_1D20, FTG_ARG(a), FTG_ARG(0), FTG_ARG(0)) : __real_st0e__Stg_interactive_object_available(a); } /* st0e_Stg_interactive_object_state.c (m7-d16sweep5) */

int ft_st1a_damage_step_wrap;

s32 __real_st1a__Stg_enemy_hit_step(StgRec *a);
s32 st1a__Stg_enemy_hit_step(StgRec *a) { return ft_st1a_damage_step_wrap && ft_gen_hook ? (s32)ft_gen_hook(FTG_ST1A_FB10, FTG_ARG(a), FTG_ARG(0), FTG_ARG(0)) : __real_st1a__Stg_enemy_hit_step(a); }

int ft_st1a_motion_wrap;

void __real_st1a__Stg_take_hit_stun_threshold(StgRec *a);
void st1a__Stg_take_hit_stun_threshold(StgRec *a) { if (ft_st1a_motion_wrap && ft_gen_hook) ft_gen_hook(FTG_ST1A_DA60, FTG_ARG(a), FTG_ARG(0), FTG_ARG(0)); else __real_st1a__Stg_take_hit_stun_threshold(a); }

void __real_st1a__Stg_ground_check_flags(StgRec *a);
void st1a__Stg_ground_check_flags(StgRec *a) { if (ft_st1a_motion_wrap && ft_gen_hook) ft_gen_hook(FTG_ST1A_DDAC, FTG_ARG(a), FTG_ARG(0), FTG_ARG(0)); else __real_st1a__Stg_ground_check_flags(a); }

void __real_st1a__Stg_actor_queue_near_record(StgRec *a);
void st1a__Stg_actor_queue_near_record(StgRec *a) { if (ft_st1a_motion_wrap && ft_gen_hook) ft_gen_hook(FTG_ST1A_DD24, FTG_ARG(a), FTG_ARG(0), FTG_ARG(0)); else __real_st1a__Stg_actor_queue_near_record(a); }

FTG_D(FTG_ST06_6A8C, st06__Stg_init_script_pair_cursor, (void *a, StgTabRec *b, s32 c), (a, b, c), a, b, c)

FTG_D(FTG_ST17_7AA4, st17__Stg_init_script_pair_cursor, (StgRec *a, void *b, s32 c), (a, b, c), a, b, c)

FTG_D(FTG_ST17_919C, st17__Stg_start_first_script_cursor_e, (StgRec *a, void *b, s32 c), (a, b, c), a, b, c)

FTG_D(FTG_ST17_91C4, st17__Stg_start_second_script_cursor_e, (StgRec *a, void *b, s32 c), (a, b, c), a, b, c)

FTG_D(FTG_ST17_91EC, st17__Stg_step_model_row_script_pair_2A_40_a, (StgRec *a, void *b), (a, b), a, b, 0)

FTG_D(FTG_ST17_84C4, st17__St17_text_pair_select_first_b, (void *a, s32 b), (a, b), a, b, 0)

FTG_D(FTG_ST17_84E4, st17__St17_text_pair_select_second_b, (void *a, s32 b), (a, b), a, b, 0)

FTG_D(FTG_ST17_8504, st17__St17_group_09_step_text_cursors, (void *a, void *b), (a, b), a, b, 0)

FTG_D(FTG_ST17_7EA8, st17__Stg_start_first_script_cursor_c, (StgRec *a, void *b, s32 c), (a, b, c), a, b, c)

FTG_D(FTG_ST17_7ED0, st17__Stg_start_second_script_cursor_c, (StgRec *a, void *b, s32 c), (a, b, c), a, b, c)

FTG_D(FTG_ST17_7EF8, st17__Stg_step_model_row_script_pair_rows_10_12_a, (void *a, void *b), (a, b), a, b, 0)

FTG_D(FTG_ST17_832C, st17__Stg_start_first_script_cursor_d, (StgRec *a, void *b, s32 c), (a, b, c), a, b, c)

FTG_D(FTG_ST17_8354, st17__Stg_start_second_script_cursor_d, (StgRec *a, void *b, s32 c), (a, b, c), a, b, c)

FTG_D(FTG_ST17_837C, st17__Stg_step_model_row_script_pair_rows_10_12_b, (void *a, void *b), (a, b), a, b, 0)

FTG_D(FTG_ST17_72E0, st17__Stg_start_first_script_cursor_b, (StgRec *a, void *b, s32 c), (a, b, c), a, b, c)

FTG_D(FTG_ST17_7308, st17__Stg_start_second_script_cursor_b, (StgRec *a, void *b, s32 c), (a, b, c), a, b, c)

FTG_D(FTG_ST17_7330, st17__Stg_step_model_row_script_pair_33_37_b, (void *a, void *b), (a, b), a, b, 0)

FTG_D(FTG_ST17_7478, st17__St17_text_pair_select_first, (void *a, s32 b), (a, b), a, b, 0)

FTG_D(FTG_ST17_7498, st17__St17_text_pair_select_second, (void *a, s32 b), (a, b), a, b, 0)

FTG_D(FTG_ST17_74B8, st17__St17_group_06_step_text_cursors, (void *a, void *b), (a, b), a, b, 0)

int ft_solsw109_wrap;

void __real_st1a__St1a_step_model_row_script_pair_rows_0D_0F(StgRec *a, void *b);
void st1a__St1a_step_model_row_script_pair_rows_0D_0F(StgRec *a, void *b) { if (ft_solsw109_wrap && ft_gen_hook) ft_gen_hook(FTG_SOLSW109_ST1A_9114, FTG_ARG(a), FTG_ARG(b), FTG_ARG(0)); else __real_st1a__St1a_step_model_row_script_pair_rows_0D_0F(a, b); }

void __real_shl_0a__Shl_spawn_shell_burst(StgRec *a);
void shl_0a__Shl_spawn_shell_burst(StgRec *a) { if (ft_solsw109_wrap && ft_gen_hook) ft_gen_hook(FTG_SOLSW109_SHL_BURST, FTG_ARG(a), FTG_ARG(0), FTG_ARG(0)); else __real_shl_0a__Shl_spawn_shell_burst(a); }

void __real_shl_0a__Shl_update_shell_contact(StgRec *a);
void shl_0a__Shl_update_shell_contact(StgRec *a) { if (ft_solsw109_wrap && ft_gen_hook) ft_gen_hook(FTG_SOLSW109_SHL_REGISTER, FTG_ARG(a), FTG_ARG(0), FTG_ARG(0)); else __real_shl_0a__Shl_update_shell_contact(a); }


void __real_st19__Stg_near_actor_step(StgRec *a);
void st19__Stg_near_actor_step(StgRec *a) { if (ft_solsw109_wrap && ft_gen_hook) ft_gen_hook(FTG_SOLSW109_ST19_NEAR, FTG_ARG(a), 0, 0); else __real_st19__Stg_near_actor_step(a); }

FTG_D(FTG_ST12_NEAR_STEP, st12__Stg_near_actor_step, (StgRec *r), (r), r, 0, 0)

FTG_D(FTG_ST1A_4B20, st1a__Stg_start_first_script_cursor_c, (void *a, void *b, s32 c), (a,b,c), a,b,c)

FTG_D(FTG_ST1A_4B48, st1a__Stg_start_second_script_cursor_c, (void *a, void *b, s32 c), (a,b,c), a,b,c)

FTG_D(FTG_ST1A_57D8, st1a__Stg_start_first_script_cursor_d, (void *a, void *b, s32 c), (a,b,c), a,b,c)

FTG_D(FTG_ST1A_5800, st1a__Stg_start_second_script_cursor_d, (void *a, void *b, s32 c), (a,b,c), a,b,c)

FTG_D(FTG_ST1A_65AC, st1a__Stg_start_first_script_cursor_e, (void *a, void *b, s32 c), (a,b,c), a,b,c)

FTG_D(FTG_ST1A_65D4, st1a__Stg_start_second_script_cursor_e, (void *a, void *b, s32 c), (a,b,c), a,b,c)

FTG_D(FTG_ST1A_4478, st1a__Stg_start_first_script_cursor_b, (void *a, void *b, s32 c), (a,b,c), a,b,c)

FTG_D(FTG_ST1A_44A0, st1a__Stg_start_second_script_cursor_b, (void *a, void *b, s32 c), (a,b,c), a,b,c)

FTG_D(FTG_ST1A_44C8, st1a__Stg_step_model_row_script_pair_7E, (void *a, void *b), (a,b), a,b,0)

FTG_D(FTG_ST1A_7820, st1a__Stg_actor_start_spark_attack, (StgRec *a), (a), a,0,0)
FTG_D(FTG_ST1A_77AC, st1a__Stg_actor_return_to_chase, (u8 *a), (a), a, 0, 0)

FTG_D(FTG_ST1A_7868, st1a__Stg_actor_start_charge, (StgRec *a), (a), a,0,0)

FTG_D(FTG_ST1A_77CC, st1a__Stg_actor_enter_phase2_clip_01, (StgRec *a), (a), a,0,0)

FTG_D(FTG_ST1A_76FC, st1a__Stg_actor_set_anim_keep_frame, (StgRec *a, s32 b), (a,b), a,b,0)

FTG_D(FTG_ST1A_4B70, st1a__Stg_step_model_row_script_pair_3F, (void *a, void *b), (a,b), a,b,0)

/* The initializer is also tested directly: only its state-handler fixture replaces it. */
FtGenHook *ft_hook_solsw111_146D8;
void __real_st1a__MainGate_init_timed_actor(StgRec *a, void *b);
void st1a__MainGate_init_timed_actor(StgRec *a, void *b) { if (ft_hook_solsw111_146D8) ft_hook_solsw111_146D8(FTG_ST1A_4A7C, FTG_ARG(a), FTG_ARG(b), 0); else __real_st1a__MainGate_init_timed_actor(a,b); }

FTG_D(FTG_ST1A_5828, st1a__Stg_step_model_row_script_pair_rows_10_12, (void *a, void *b), (a,b), a,b,0)

FTG_D(FTG_ST1A_65FC, st1a__Stg_step_model_row_script_pair_2A_40, (void *a, void *b), (a,b), a,b,0)

FTG_D(FTG_ST1A_NEAR_STEP, st1a__Stg_near_actor_step, (StgRec *a), (a), a,0,0)

/* st06_Stg_throwable_fly: private doubles; inactive for each callee's own test. */
FtGenHook *ft_hook_st06_d4;
void __real_st06__Stg_integrate_clamped_velocity(StgRec *a);
s32 __real_st06__Stg_throwable_hit_bounce(StgRec *a);
void __real_st06__Stg_throwable_set_break_fx(StgRec *a, StgFx *b);
void st06__Stg_integrate_clamped_velocity(StgRec *a) { if (ft_hook_st06_d4) ft_hook_st06_d4(FTG_ST06_D4_DEA8, FTG_ARG(a), 0, 0); else __real_st06__Stg_integrate_clamped_velocity(a); }
s32 st06__Stg_throwable_hit_bounce(StgRec *a) { return ft_hook_st06_d4 ? (s32)ft_hook_st06_d4(FTG_ST06_D4_DC0C, FTG_ARG(a), 0, 0) : __real_st06__Stg_throwable_hit_bounce(a); }
void st06__Stg_throwable_set_break_fx(StgRec *a, StgFx *b) { if (ft_hook_st06_d4) ft_hook_st06_d4(FTG_ST06_D4_DF9C, FTG_ARG(a), FTG_ARG(b), 0); else __real_st06__Stg_throwable_set_break_fx(a, b); }

/* st00_Stg_throwable_fly.c, st00_Stg_step_launched_object_blink_out.c (m7-fakematch3): the same three callees in st00; private, inactive for every other test. */
FtGenHook *ft_hook_st00_fm3;
void __real_st00__Stg_integrate_clamped_velocity(StgRec *a);
s32 __real_st00__Stg_throwable_hit_bounce(StgRec *a);
void __real_st00__Stg_throwable_set_break_fx(StgRec *a, StgFx *b);
void st00__Stg_integrate_clamped_velocity(StgRec *a) { if (ft_hook_st00_fm3) ft_hook_st00_fm3(FTG_ST00_FM3_INTEG, FTG_ARG(a), 0, 0); else __real_st00__Stg_integrate_clamped_velocity(a); }
s32 st00__Stg_throwable_hit_bounce(StgRec *a) { return ft_hook_st00_fm3 ? (s32)ft_hook_st00_fm3(FTG_ST00_FM3_FDD4, FTG_ARG(a), 0, 0) : __real_st00__Stg_throwable_hit_bounce(a); }
void st00__Stg_throwable_set_break_fx(StgRec *a, StgFx *b) { if (ft_hook_st00_fm3) ft_hook_st00_fm3(FTG_ST00_FM3_0164, FTG_ARG(a), FTG_ARG(b), 0); else __real_st00__Stg_throwable_set_break_fx(a, b); }

/* st05/st0a/st0b/st14 copies of st00_Stg_throwable_fly.c / st00_Stg_step_launched_object_blink_out.c (m7-fakematch4): the same three callees; private, inactive for every other test. */
FtGenHook *ft_hook_fm4;
void __real_st05__Stg_integrate_clamped_velocity(StgRec *a);
s32 __real_st05__Stg_throwable_hit_bounce(StgRec *a);
void __real_st05__Stg_throwable_set_break_fx(StgRec *a, StgFx *b);
void st05__Stg_integrate_clamped_velocity(StgRec *a) { if (ft_hook_fm4) ft_hook_fm4(FTG_FM4_INTEG, FTG_ARG(a), 0, 0); else __real_st05__Stg_integrate_clamped_velocity(a); }
s32 st05__Stg_throwable_hit_bounce(StgRec *a) { return ft_hook_fm4 ? (s32)ft_hook_fm4(FTG_FM4_FDD4, FTG_ARG(a), 0, 0) : __real_st05__Stg_throwable_hit_bounce(a); }
void st05__Stg_throwable_set_break_fx(StgRec *a, StgFx *b) { if (ft_hook_fm4) ft_hook_fm4(FTG_FM4_0164, FTG_ARG(a), FTG_ARG(b), 0); else __real_st05__Stg_throwable_set_break_fx(a, b); }
void __real_st0a__Stg_integrate_clamped_velocity(StgRec *a);
s32 __real_st0a__Stg_throwable_hit_bounce(StgRec *a);
void __real_st0a__Stg_throwable_set_break_fx(StgRec *a, StgFx *b);
void st0a__Stg_integrate_clamped_velocity(StgRec *a) { if (ft_hook_fm4) ft_hook_fm4(FTG_FM4_INTEG, FTG_ARG(a), 0, 0); else __real_st0a__Stg_integrate_clamped_velocity(a); }
s32 st0a__Stg_throwable_hit_bounce(StgRec *a) { return ft_hook_fm4 ? (s32)ft_hook_fm4(FTG_FM4_FDD4, FTG_ARG(a), 0, 0) : __real_st0a__Stg_throwable_hit_bounce(a); }
void st0a__Stg_throwable_set_break_fx(StgRec *a, StgFx *b) { if (ft_hook_fm4) ft_hook_fm4(FTG_FM4_0164, FTG_ARG(a), FTG_ARG(b), 0); else __real_st0a__Stg_throwable_set_break_fx(a, b); }
void __real_st0b__Stg_integrate_clamped_velocity(StgRec *a);
s32 __real_st0b__Stg_throwable_hit_bounce(StgRec *a);
void __real_st0b__Stg_throwable_set_break_fx(StgRec *a, StgFx *b);
void st0b__Stg_integrate_clamped_velocity(StgRec *a) { if (ft_hook_fm4) ft_hook_fm4(FTG_FM4_INTEG, FTG_ARG(a), 0, 0); else __real_st0b__Stg_integrate_clamped_velocity(a); }
s32 st0b__Stg_throwable_hit_bounce(StgRec *a) { return ft_hook_fm4 ? (s32)ft_hook_fm4(FTG_FM4_FDD4, FTG_ARG(a), 0, 0) : __real_st0b__Stg_throwable_hit_bounce(a); }
void st0b__Stg_throwable_set_break_fx(StgRec *a, StgFx *b) { if (ft_hook_fm4) ft_hook_fm4(FTG_FM4_0164, FTG_ARG(a), FTG_ARG(b), 0); else __real_st0b__Stg_throwable_set_break_fx(a, b); }
void __real_st14__Stg_integrate_clamped_velocity(StgRec *a);
s32 __real_st14__Stg_throwable_hit_bounce(StgRec *a);
void __real_st14__Stg_throwable_set_break_fx(StgRec *a, StgFx *b);
void st14__Stg_integrate_clamped_velocity(StgRec *a) { if (ft_hook_fm4) ft_hook_fm4(FTG_FM4_INTEG, FTG_ARG(a), 0, 0); else __real_st14__Stg_integrate_clamped_velocity(a); }
s32 st14__Stg_throwable_hit_bounce(StgRec *a) { return ft_hook_fm4 ? (s32)ft_hook_fm4(FTG_FM4_FDD4, FTG_ARG(a), 0, 0) : __real_st14__Stg_throwable_hit_bounce(a); }
void st14__Stg_throwable_set_break_fx(StgRec *a, StgFx *b) { if (ft_hook_fm4) ft_hook_fm4(FTG_FM4_0164, FTG_ARG(a), FTG_ARG(b), 0); else __real_st14__Stg_throwable_set_break_fx(a, b); }

/* st14_St14_boss_step_close_turn.c: the guard and its three early-exit handlers. */
FTG_DR(FTG_ST14_F934, st14__St14_boss_test_hit_and_enter_state_4_or_5, (StgRec *a), (a), a, 0, 0)
FTG_D(FTG_ST14_F900, st14__St14_boss_enter_state_6, (StgRec *a), (a), a, 0, 0)
FTG_D(FTG_ST14_F8E4, st14__St14_boss_enter_turn_cue_state, (StgRec *a), (a), a, 0, 0)
FTG_D(FTG_ST14_F8B8, st14__St14_boss_enter_charge_state, (StgRec *a), (a), a, 0, 0)

/* The existing countdown fixture privately doubles F888 and forwards here when inactive. */
FTG_V(FTG_ST14_F888_FORWARD, __real_st14__St14_boss_enter_state_1, (StgRec *a), (a), a, 0, 0)

/* st14_func_8010EB70.c: its damage, height and six-row update calls. */
FTG_D(FTG_ST14_ED0C, st14__St14_boss_apply_hits, (StgRec *a), (a), a, 0, 0)
FTG_D(FTG_ST14_EE98, st14__St14_boss_update_near_slots, (StgRec *a), (a), a, 0, 0)
FTG_D(FTG_ST14_EFF8, st14__St14_boss_update_contact_flags, (StgRec *a), (a), a, 0, 0)

FTG_D(FTG_ST0D_283C, st0d__Stg_start_first_script_cursor, (void *a, StgInitA *b, s32 c), (a, b, c), a, b, c)
FTG_D(FTG_ST0D_2864, st0d__Stg_start_second_script_cursor, (void *a, StgInitB *b, s32 c), (a, b, c), a, b, c)
FTG_D(FTG_ST0D_3690, st0d__Stg_start_first_script_cursor_b, (void *a, StgInitA *b, s32 c), (a, b, c), a, b, c)
FTG_D(FTG_ST0D_36B8, st0d__Stg_start_second_script_cursor_b, (void *a, StgInitA *b, s32 c), (a, b, c), a, b, c)
FTG_D(FTG_ST09_7E54, st09__St09_three_mode_actor_run, (StgRec *a), (a), a, 0, 0)
FTG_D(FTG_ST0F_NEARSTEP, st0f__Stg_near_actor_step, (StgRec *a), (a), a, 0, 0)
FTG_D(FTG_ST0D_288C, st0d__Stg_step_model_row_script_pair_7E, (u8 *a, void *b), (a, b), a, b, 0)
FTG_D(FTG_ST0D_390C, st0d__Stg_step_scene_animation, (StgRec *a, s32 b, StgInitA *c), (a, b, c), a, b, c)
FTG_D(FTG_ST0D_3CB8, st0d__St0d_step_model_row_script_7E, (StgRec *a, StgInitA *b), (a, b), a, b, 0)
FTG_D(FTG_ST0D_3C90, st0d__Stg_start_first_script_cursor_c, (void *a, StgInitA *b, s32 c), (a, b, c), a, b, c)

/* st1d_St1d_init_actor_and_child.c: the cross-unit HUD call. */
FtHudTake *ft_hook_Hud_row_take;
void __real_Hud_row_take(u8 *, s32, s32, s32, s32);
void __wrap_Hud_row_take(u8 *r, s32 a, s32 b, s32 c, s32 d) { if (ft_hook_Hud_row_take) ft_hook_Hud_row_take(r, a, b, c, d); else __real_Hud_row_take(r, a, b, c, d); }
/* st09_Stg_step_launched_object_blink_out.c: same-unit motion/effect callees. */
FTG_D(FTG_ST09_3878, st09__Stg_integrate_clamped_velocity, (StgRec *r), (r), r, 0, 0)
FTG_DR(FTG_ST09_35DC, st09__Stg_throwable_hit_bounce, (StgRec *r), (r), r, 0, 0)
FTG_D(FTG_ST09_396C, st09__Stg_throwable_set_break_fx, (StgRec *r, StgFx *f), (r, f), r, f, 0)

FTG_D(FTG_ST05_20120, st05__St05_step_halfword_table_pair, (StgRec *a, StgTabRec *b), (a, b), a, b, 0)

FTG_D(FTG_ST1C_NEAR_STEP, st1c__Stg_near_actor_step, (StgRec *a), (a), a, 0, 0)

FTG_D(FTG_ST13_1B28, st13__Stg_actor_set_anim_keep_frame, (StgRec *a, s32 b), (a, b), a, b, 0)

FTG_D(FTG_ST13_1BF8, st13__Stg_actor_enter_phase2_clip_01, (StgRec *a), (a), a, 0, 0)

FTG_D(FTG_ST13_1C4C, st13__Stg_actor_start_spark_attack, (StgRec *a), (a), a, 0, 0)

FTG_D(FTG_ST13_1C94, st13__Stg_actor_start_charge, (StgRec *a), (a), a, 0, 0)

FTG_D(FTG_ST05_200DC, st05__St05_init_halfword_table_pair, (u8 *a, s32 b), (a, b), a, b, 0)

FTG_D(FTG_ST05_20268, st05__St05_spawn_eight_effects, (StgRec *a), (a), a, 0, 0)

FTG_D(FTG_ST05_20348, st05__St05_spawn_eight_effects_above, (StgRec *a), (a), a, 0, 0)

FTG_D(FTG_ST17_A364, st17__Stg_select_halfword_script_pair, (u8 *a, St19Ent *b, s32 c), (a, b, c), a, b, c)

int ft_st17_timer_wrap;
void __real_st17__St17_step_cursor_effect_group(u8 *);
void st17__St17_step_cursor_effect_group(u8 *a) { if (ft_st17_timer_wrap && ft_gen_hook) ft_gen_hook(FTG_ST17_B7A4, FTG_ARG(a), 0, 0); else __real_st17__St17_step_cursor_effect_group(a); }
void __real_Hud_life_gauge_blink_clear(void);
void __wrap_Hud_life_gauge_blink_clear(void) { if (ft_st17_timer_wrap && ft_gen_hook) ft_gen_hook(FTG_5D4E8, 0, 0, 0); else __real_Hud_life_gauge_blink_clear(); }

FTG_D(FTG_ST03_NEAR_STEP, st03__Stg_near_actor_step, (StgRec *a), (a), a, 0, 0)

FTG_D(FTG_ST06_NEAR_STEP, st06__Stg_near_actor_step, (StgRec *a), (a), a, 0, 0)

FTG_D(FTG_ST06_8520, st06__Stg_actor_shadow_step, (StgRec *a), (a), a, 0, 0)

/* Wave-C initializer fixtures: other generic-hook tests execute these steps for real. */
FtGenHook *ft_hook_solsw118;
#define FTG_SOLSW118_D(K, NAME, TYPE)                                      \
    void __real_##NAME(TYPE *);                                           \
    void NAME(TYPE *a) {                                                  \
        if (ft_hook_solsw118 != NULL)                                     \
            ft_hook_solsw118(K, FTG_ARG(a), 0, 0);                         \
        else                                                             \
            __real_##NAME(a);                                             \
    }
FTG_SOLSW118_D(FTG_ST04_4CB8, st04__St04_step_scene_mark_walker, StgRec)
FTG_SOLSW118_D(FTG_ST04_55F0, st04__Stg_watcher_frame_update, StgRec)
FTG_SOLSW118_D(FTG_ST0C_1E90, st0c__Stg_actor_shadow_step, u8)
/* st0c_Stg_stage_start_step.c: the case-5 callees of st0c Stg_stage_start_step (the fA4 table handler and the player step), scoped to their own hook */
FtGenHook *ft_hook_st0c_camera;
void __real_st0c__Stg_run_row_handler(StgHdlRec *);
void st0c__Stg_run_row_handler(StgHdlRec *a) {
    if (ft_hook_st0c_camera != NULL)
        ft_hook_st0c_camera(FTG_ST0C_1968, FTG_ARG(a), 0, 0);
    else
        __real_st0c__Stg_run_row_handler(a);
}
void __real_st0c__Stg_cue_player_run(u8 *);
void st0c__Stg_cue_player_run(u8 *a) {
    if (ft_hook_st0c_camera != NULL)
        ft_hook_st0c_camera(FTG_ST0C_14BC, FTG_ARG(a), 0, 0);
    else
        __real_st0c__Stg_cue_player_run(a);
}
FTG_SOLSW118_D(FTG_ST04_NEAR_STEP, st04__Stg_near_actor_step, StgRec)
FTG_SOLSW118_D(FTG_ST05_NEAR_STEP, st05__Stg_near_actor_step, StgRec)
FTG_SOLSW118_D(FTG_ST0A_NEAR_STEP, st0a__Stg_near_actor_step, StgRec)
FTG_SOLSW118_D(FTG_ST0C_NEAR_STEP, st0c__Stg_near_actor_step, StgRec)

FTG_D(FTG_ST08_NEAR_STEP, st08__Stg_near_actor_step, (StgRec *a), (a), a, 0, 0)

FTG_D(FTG_ST1B_93EC, st1b__Flutter_begin_target_actor_talk, (s32 a), (a), a, 0, 0)

FTG_D(FTG_ST05_B680, st05__St05_set_trial_player_start_pose, (StgRec * a), (a), a, 0, 0)

FTG_D(FTG_ST05_B544, st05__St05_spawn_kind_1F_rows, (StgRec * a), (a), a, 0, 0)

/* The shared gate of the st1b and st09 boundaries below (its st1d joint-pose wrapper retired with st1d_func_8010ADCC, m7-matchsweep1). */
int ft_solsw122_wrap;

/* st1b_Stg_near_actor_init: same-overlay tail step. */
void __real_st1b__Stg_near_actor_step(StgRec *);
void st1b__Stg_near_actor_step(StgRec *a) { if (ft_solsw122_wrap && ft_gen_hook) ft_gen_hook(FTG_SOLSW122_NEAR_STEP, FTG_ARG(a), 0, 0); else __real_st1b__Stg_near_actor_step(a); }

/* st09_Stg_two_child_actor_step_hud: optional same-overlay helper. */
s32 __real_st09__Stg_take_hit_mark_children(StgRec *);
s32 st09__Stg_take_hit_mark_children(StgRec *a) { return ft_solsw122_wrap && ft_gen_hook ? (s32)ft_gen_hook(FTG_SOLSW122_2918, FTG_ARG(a), 0, 0) : __real_st09__Stg_take_hit_mark_children(a); }

FTG_D(FTG_ST0A_80101F80, st0a__Stg_actor_shadow_step, (u8 *a), (a), a, 0, 0)

FTG_D(FTG_ST10_80101510, st10__Stg_actor_shadow_step, (u8 *a), (a), a, 0, 0)

FTG_D(FTG_ST11_801007CC, st11__Stg_actor_shadow_step, (u8 *a), (a), a, 0, 0)

FTG_D(FTG_ST10_4EC4, st10__Stg_watcher_frame_update, (StgRec *a), (a), a, 0, 0)


FTG_D(FTG_ST11_NEAR_STEP, st11__Stg_near_actor_step, (StgRec *a), (a), a, 0, 0)

/* Same signatures as the six production definitions; weak originals are
 * reached whenever these fixtures are not active. */
int ft_st1a_ftcov1d2_wrap;
#define FC2_DOUBLE(K, NAME, PARAMS, CALL, A, B, C) \
    void __real_##NAME PARAMS; \
    void NAME PARAMS { \
        if (ft_st1a_ftcov1d2_wrap && ft_gen_hook) \
            ft_gen_hook(K, FTG_ARG(A), FTG_ARG(B), FTG_ARG(C)); \
        else __real_##NAME CALL; \
    }
FC2_DOUBLE(FTG_ST1A_11BF0, st1a__Stg_start_first_script_cursor, (void *a, StgInitA *b, s32 c), (a,b,c), a,b,c)
FC2_DOUBLE(FTG_ST1A_11C18, st1a__Stg_start_second_script_cursor, (void *a, StgInitB *b, s32 c), (a,b,c), a,b,c)
FC2_DOUBLE(FTG_ST1A_124D0, st1a__MainGate_dispatch_actor_track_cue, (StgRec *a, StgRec *b), (a,b), a,b,0)
FC2_DOUBLE(FTG_ST1A_130A8, st1a__MainGate_start_cursor_script, (void *a, StgRec *b, s32 c), (a,b,c), a,b,c)
FC2_DOUBLE(FTG_ST1A_190C4, st1a__Stg_start_first_script_cursor_f, (void *a, StgInitA *b, s32 c), (a,b,c), a,b,c)
FC2_DOUBLE(FTG_ST1A_190EC, st1a__Stg_start_second_script_cursor_f, (void *a, StgInitB *b, s32 c), (a,b,c), a,b,c)
#undef FC2_DOUBLE

FtCamOrbit *ft_hook_Camera_set_orbit_view;
FtCamLook *ft_hook_Camera_aim_scene_at_point;
void Camera_set_orbit_view(s32 *vec, s32 dist, s32 yaw, s32 pitch);
void Camera_aim_scene_at_point(s32 *eye, s32 *target);
void __real_Camera_set_orbit_view(s32 *vec, s32 dist, s32 yaw, s32 pitch);
void __real_Camera_aim_scene_at_point(s32 *eye, s32 *target);
void __wrap_Camera_set_orbit_view(s32 *vec, s32 dist, s32 yaw, s32 pitch) {
    if (ft_hook_Camera_set_orbit_view != NULL) {
        ft_hook_Camera_set_orbit_view(vec, dist, yaw, pitch);
    } else {
        __real_Camera_set_orbit_view(vec, dist, yaw, pitch);
    }
}
void __wrap_Camera_aim_scene_at_point(s32 *eye, s32 *target) {
    if (ft_hook_Camera_aim_scene_at_point != NULL) {
        ft_hook_Camera_aim_scene_at_point(eye, target);
    } else {
        __real_Camera_aim_scene_at_point(eye, target);
    }
}
_Static_assert(FT_SAME_TYPE(__real_Camera_set_orbit_view, Camera_set_orbit_view), "__real_Camera_set_orbit_view vs its declaration");
_Static_assert(FT_SAME_TYPE(__wrap_Camera_set_orbit_view, Camera_set_orbit_view), "__wrap_Camera_set_orbit_view vs its declaration");
_Static_assert(FT_SAME_TYPE(*ft_hook_Camera_set_orbit_view, Camera_set_orbit_view), "FtCamOrbit vs Camera_set_orbit_view");
_Static_assert(FT_SAME_TYPE(__real_Camera_aim_scene_at_point, Camera_aim_scene_at_point), "__real_Camera_aim_scene_at_point vs its declaration");
_Static_assert(FT_SAME_TYPE(__wrap_Camera_aim_scene_at_point, Camera_aim_scene_at_point), "__wrap_Camera_aim_scene_at_point vs its declaration");
_Static_assert(FT_SAME_TYPE(*ft_hook_Camera_aim_scene_at_point, Camera_aim_scene_at_point), "FtCamLook vs Camera_aim_scene_at_point");

#include "ovl/stganim.h"
FtGenHook *ft_hook_st17_ftcov1n;
#define FTG_N(K, NAME, PARAMS, CALL, A, B, C) \
    void __real_##NAME PARAMS; \
    void NAME PARAMS { \
        if (ft_hook_st17_ftcov1n) ft_hook_st17_ftcov1n(K,FTG_ARG(A),FTG_ARG(B),FTG_ARG(C)); \
        else __real_##NAME CALL; \
    }

FTG_N(FTG_ST17_971C, st17__Stg_start_first_script_cursor_f, (void *a, StgInitA *b, s32 c), (a, b, c), a, b, c)

FTG_N(FTG_ST17_9744, st17__Stg_start_second_script_cursor_f, (void *a, StgInitB *b, s32 c), (a, b, c), a, b, c)

FTG_N(FTG_ST17_6E94, st17__Stg_start_first_script_cursor, (void *a, StgInitA *b, s32 c), (a, b, c), a, b, c)

FTG_N(FTG_ST17_6EBC, st17__Stg_start_second_script_cursor, (void *a, StgInitB *b, s32 c), (a, b, c), a, b, c)

FTG_N(FTG_ST17_976C, st17__Stg_step_model_row_script_pair_2A_40_b, (u8 *a, StgTabRec *b), (a, b), a, b, 0)

FTG_N(FTG_ST17_98F4, st17__St17_group_0B_step_text_cursors, (void *a, void *b), (a, b), a, b, 0)

FTG_N(FTG_ST17_6EE4, st17__Stg_step_model_row_script_pair_33_37_a, (u8 *a, void *b), (a, b), a, b, 0)

FTG_N(FTG_ST17_98B4, st17__St17_text_pair_select_first_c, (u8 *a, s32 b), (a, b), a, b, 0)

FTG_N(FTG_ST17_98D4, st17__St17_text_pair_select_second_c, (u8 *a, s32 b), (a, b), a, b, 0)

FtSt17Brightness *ft_hook_st17_brightness;
void __real_st17__St17_set_point_brightness(StgRec *, u8 *, s32, s32);
void st17__St17_set_point_brightness(StgRec *a, u8 *b, s32 c, s32 d) {
    if (ft_hook_st17_brightness) ft_hook_st17_brightness(a,b,c,d);
    else __real_st17__St17_set_point_brightness(a,b,c,d);
}
u8 *__real_st17__Stg_row_table_alloc(StgRec *, s8, u8 *);
u8 *st17__Stg_row_table_alloc(StgRec *a, s8 b, u8 *c) {
    if (ft_hook_st17_ftcov1n) return (u8 *)(intptr_t)ft_hook_st17_ftcov1n(FTG_ST17_ROW,FTG_ARG(a),b,FTG_ARG(c));
    else if (ft_st17_ftcov1o_wrap && ft_gen_hook)
        return (u8 *)(intptr_t)ft_gen_hook(FTG_ST17_ROW, FTG_ARG(a), b, FTG_ARG(c));
    return __real_st17__Stg_row_table_alloc(a,b,c);
}

#undef FTG_N
/* m7-ftcov1k: intra-overlay calls use weakened definitions, main calls --wrap. */
int ft_st1a_ftcov1k_wrap;
void __real_st1a__MainGate_step_player_script_cursors(u8 *a, void *b);
void st1a__MainGate_step_player_script_cursors(u8 *a, void *b) {
    if (ft_st1a_ftcov1k_wrap && ft_gen_hook) ft_gen_hook(FTG_K_14610, FTG_ARG(a), FTG_ARG(b), 0);
    else __real_st1a__MainGate_step_player_script_cursors(a, b);
}
void __real_st1a__Stg_foe_step_combat_actor(StgRec *a);
void st1a__Stg_foe_step_combat_actor(StgRec *a) {
    if (ft_st1a_ftcov1k_wrap && ft_gen_hook) ft_gen_hook(FTG_K_19714, FTG_ARG(a), 0, 0);
    else __real_st1a__Stg_foe_step_combat_actor(a);
}
typedef struct ActAnimColor ActAnimColor;
void __real_Actor_reset_24_joint_scales(ActAnimColor *a);
void __wrap_Actor_reset_24_joint_scales(ActAnimColor *a) {
    if (ft_st1a_ftcov1k_wrap && ft_gen_hook) ft_gen_hook(FTG_K_33500, FTG_ARG(a), 0, 0);
    else __real_Actor_reset_24_joint_scales(a);
}
void __real_Memory_range_zero(void *a, void *b);
void __wrap_Memory_range_zero(void *a, void *b) {
    if (ft_st1a_ftcov1k_wrap && ft_gen_hook) ft_gen_hook(FTG_K_177CC, FTG_ARG(a), FTG_ARG(b), 0);
    else __real_Memory_range_zero(a, b);
}

/* Pool B: row allocator is C inside the overlay; retain its real fallback. */
int ft_st17_ftcov1o_wrap;
void __real_Contact_carry_actor_pose(u8 *, u8 *);
void __wrap_Contact_carry_actor_pose(u8 *a, u8 *b) {
    if (ft_st17_ftcov1o_wrap && ft_gen_hook) ft_gen_hook(FTG_53158, FTG_ARG(a), FTG_ARG(b), 0);
    else __real_Contact_carry_actor_pose(a,b);
}

/* Same-overlay child-step callee, weakened only for functest; NULL runs real C. */
FtChildHit *ft_hook_st00_Stg_child_take_hit;
s32 __real_st00__Stg_child_take_hit(StgRec *);
s32 st00__Stg_child_take_hit(StgRec *p) {
    return ft_hook_st00_Stg_child_take_hit ? ft_hook_st00_Stg_child_take_hit(p) : __real_st00__Stg_child_take_hit(p);
}

/* Same-overlay box test; a NULL hook delegates to the real definition. */
FtEntryBox *ft_hook_st00_entry_box;
s32 __real_st00__St00_test_record_in_entry_box(StgRec *, u8 *);
s32 st00__St00_test_record_in_entry_box(StgRec *p, u8 *e) {
    return ft_hook_st00_entry_box ? ft_hook_st00_entry_box(p,e) : __real_st00__St00_test_record_in_entry_box(p,e);
}

/* SUPPORT menu fixtures: inactive hooks forward to the real callees. */
FTG_D(FTG_SUP_CHANGE, support__Support_roll_change_weapon, (void), (), 0, 0, 0)
FTG_D(FTG_SUP_ENHANCE, support__Support_roll_enhance_weapon, (void), (), 0, 0, 0)
FTG_D(FTG_SUP_ITEM, support__Support_roll_item_ok, (void), (), 0, 0, 0)
FTG_D(FTG_SUP_LEAVE, support__Support_roll_car_leave, (void), (), 0, 0, 0)
s32 __real_support__Support_develop_items(void);
s32 support__Support_develop_items(void) {
    return ft_gen_hook ? (s32)ft_gen_hook(FTG_SUP_DEVELOP, 0, 0, 0) : __real_support__Support_develop_items();
}
FTG_V(FTG_SUP_SAVE, Stage_idx_save_choices, (void), (), 0, 0, 0)

FtChildHit *ft_hook_st09_Stg_child_take_hit;
s32 __real_st09__Stg_child_take_hit(StgRec *);
s32 st09__Stg_child_take_hit(StgRec *p) {
    return ft_hook_st09_Stg_child_take_hit ? ft_hook_st09_Stg_child_take_hit(p) : __real_st09__Stg_child_take_hit(p);
}

FtStgDistance *ft_hook_Stg_distance_3s16;
u32 __real_st05__Stg_distance_3s16(StgPos *, StgPos *);
u32 st05__Stg_distance_3s16(StgPos *a, StgPos *b) {
    return ft_hook_Stg_distance_3s16 ? ft_hook_Stg_distance_3s16(a, b) : __real_st05__Stg_distance_3s16(a, b);
}

FtNone *ft_hook_st08_entry_tail;
void __real_st08__St08_setup_area_locks(void);
void st08__St08_setup_area_locks(void) {
    if(ft_hook_st08_entry_tail)ft_hook_st08_entry_tail();
    else __real_st08__St08_setup_area_locks();
}

FtNone *ft_hook_st19_entry_tail;
void __real_st19__Stg_entry_finish_tracking_and_flags(void);
void st19__Stg_entry_finish_tracking_and_flags(void) {
    if(ft_hook_st19_entry_tail)ft_hook_st19_entry_tail();
    else __real_st19__Stg_entry_finish_tracking_and_flags();
}

FtNone *ft_hook_st1b_entry_tail;
void __real_st1b__Stg_entry_finish_tracking_and_flags(void);
void st1b__Stg_entry_finish_tracking_and_flags(void) {
    if(ft_hook_st1b_entry_tail)ft_hook_st1b_entry_tail();
    else __real_st1b__Stg_entry_finish_tracking_and_flags();
}

FtNone *ft_hook_Moji_format_clear_time;
extern void __real_Moji_format_clear_time(void);
void Moji_format_clear_time(void) {
    if(ft_hook_Moji_format_clear_time) ft_hook_Moji_format_clear_time();
    else __real_Moji_format_clear_time();
}

/* Scoped pcbounds5 doubles do not intercept another fixture's generic hook. */
FtGenHook *ft_hook_pcbounds5;
void __real_st06__St06_spawn_list_into_slots(s32);
void st06__St06_spawn_list_into_slots(s32 n) {
    if (ft_hook_pcbounds5) ft_hook_pcbounds5(FTG_PCBOUNDS5_SPAWN,n,0,0);
    else __real_st06__St06_spawn_list_into_slots(n);
}
void __real_st06__Stg_run_queued_obj_slot(s8);
void st06__Stg_run_queued_obj_slot(s8 n) {
    if (ft_hook_pcbounds5) ft_hook_pcbounds5(FTG_PCBOUNDS5_SLOT,n,0,0);
    else __real_st06__Stg_run_queued_obj_slot(n);
}
s32 __real_Map_cell_tile_attr(s16 *);
s32 __wrap_Map_cell_tile_attr(s16 *p) {
    return ft_hook_pcbounds5 ? (s32)ft_hook_pcbounds5(FTG_PCBOUNDS5_MAP,FTG_ARG(p),0,0) : __real_Map_cell_tile_attr(p);
}

void __real_Scene_start_transition(s32);
void __wrap_Scene_start_transition(s32 n) {
    if(ft_hook_pcbounds5) ft_hook_pcbounds5(PB5_TRANSITION,n,0,0);
    else __real_Scene_start_transition(n);
}
s32 __real_st05__St05_test_flag_200_and_arm_object(void);
s32 st05__St05_test_flag_200_and_arm_object(void) {
    return ft_hook_pcbounds5 ? (s32)ft_hook_pcbounds5(PB5_BUSY,0,0,0) : __real_st05__St05_test_flag_200_and_arm_object();
}
void __real_st05__St05_spawn_tron_talk_point_and_paprika(void);
void st05__St05_spawn_tron_talk_point_and_paprika(void) {
    if(ft_hook_pcbounds5) ft_hook_pcbounds5(PB5_TRON,0,0,0);
    else __real_st05__St05_spawn_tron_talk_point_and_paprika();
}
void __real_st05__St05_spawn_uptown_kind_32_pair(void);
void st05__St05_spawn_uptown_kind_32_pair(void) {
    if(ft_hook_pcbounds5) ft_hook_pcbounds5(PB5_UPTOWN,0,0,0);
    else __real_st05__St05_spawn_uptown_kind_32_pair();
}
void __real_st05__Stg_run_queued_obj_slot_a(s8);
void st05__Stg_run_queued_obj_slot_a(s8 n) {
    if(ft_hook_pcbounds5) ft_hook_pcbounds5(PB5_SLOT_A,n,0,0);
    else __real_st05__Stg_run_queued_obj_slot_a(n);
}

void __real_Scene_clear_spawned_actor_tracking(void);
void __wrap_Scene_clear_spawned_actor_tracking(void) {
    if(ft_hook_pcbounds5) ft_hook_pcbounds5(PB5_CLEAR_TRACKING,0,0,0);
    else __real_Scene_clear_spawned_actor_tracking();
}
void __real_Scene_spawn_list(void *);
void __wrap_Scene_spawn_list(void *p) {
    if(ft_hook_pcbounds5) ft_hook_pcbounds5(PB5_SPAWN_LIST,FTG_ARG(p),0,0);
    else __real_Scene_spawn_list(p);
}
void __real_st0d__Stg_configure_boat_shop_tile(s32);
void st0d__Stg_configure_boat_shop_tile(s32 n) {
    if(ft_hook_pcbounds5) ft_hook_pcbounds5(PB5_BOAT_TILE,n,0,0);
    else __real_st0d__Stg_configure_boat_shop_tile(n);
}
void __real_st0d__St0d_set_stage_entry_request(s8,s8);
void st0d__St0d_set_stage_entry_request(s8 a,s8 b) {
    if(ft_hook_pcbounds5) ft_hook_pcbounds5(PB5_BOAT_ENTRY,a,b,0);
    else __real_st0d__St0d_set_stage_entry_request(a,b);
}
void __real_st0d__St0d_load_boat_shop_stage_request(s8);
void st0d__St0d_load_boat_shop_stage_request(s8 n) {
    if(ft_hook_pcbounds5) ft_hook_pcbounds5(PB5_BOAT_LOAD,n,0,0);
    else __real_st0d__St0d_load_boat_shop_stage_request(n);
}

void __real_Stage_reset_tagged_counter(u8 *,s32);
void Stage_reset_tagged_counter(u8 *p,s32 t) {
    if(ft_hook_pcbounds5)ft_hook_pcbounds5(PB5_RESET,FTG_ARG(p),t,0);
    else __real_Stage_reset_tagged_counter(p,t);
}
void __real_Stage_count_tagged_records(u8 *,s32,u32);
void Stage_count_tagged_records(u8 *p,s32 t,u32 m) {
    if(ft_hook_pcbounds5)ft_hook_pcbounds5(PB5_COUNT,FTG_ARG(p),t,m);
    else __real_Stage_count_tagged_records(p,t,m);
}

void __real_Scene_update_paired_slot_flags(s32,s32,s32);
void __wrap_Scene_update_paired_slot_flags(s32 a,s32 b,s32 c){
    if(ft_hook_pcbounds5)ft_hook_pcbounds5(PB5_PAIR_FLAGS,a,b,c);
    else __real_Scene_update_paired_slot_flags(a,b,c);
}

u8 *__real_Scene_spawn_preserving_slot(u8 *);
u8 *__wrap_Scene_spawn_preserving_slot(u8 *p){
    return ft_hook_pcbounds5 ? (u8 *)(uintptr_t)ft_hook_pcbounds5(PB5_PRESERVE_SLOT,FTG_ARG(p),0,0) : __real_Scene_spawn_preserving_slot(p);
}
FtPB5Resolve *ft_hook_pb5_resolve;
FtPB5Fn __real_pc_ps1_fn_as(u32,u32);
FtPB5Fn __wrap_pc_ps1_fn_as(u32 a,u32 k){
    return ft_hook_pb5_resolve ? ft_hook_pb5_resolve(a,k) : __real_pc_ps1_fn_as(a,k);
}

FtPB5Env *ft_hook_pb5_env;
void *__real_SetDefDrawEnv(void *,s32,s32,s32,s32);
void *__wrap_SetDefDrawEnv(void *p,s32 x,s32 y,s32 w,s32 h){
    return ft_hook_pb5_env ? ft_hook_pb5_env(PB5_DRAW,p,x,y,w,h) : __real_SetDefDrawEnv(p,x,y,w,h);
}
void *__real_SetDefDispEnv(void *,s32,s32,s32,s32);
void *__wrap_SetDefDispEnv(void *p,s32 x,s32 y,s32 w,s32 h){
    return ft_hook_pb5_env ? ft_hook_pb5_env(PB5_DISP,p,x,y,w,h) : __real_SetDefDispEnv(p,x,y,w,h);
}
void __real_Game_buf_reset(void *);
void Game_buf_reset(void *p){
    if(ft_hook_pcbounds5)ft_hook_pcbounds5(PB5_BUF_RESET,FTG_ARG(p),0,0);
    else __real_Game_buf_reset(p);
}
void __real_SetFarColor(s32,s32,s32);
void __wrap_SetFarColor(s32 a,s32 b,s32 c){
    if(ft_hook_pcbounds5)ft_hook_pcbounds5(PB5_FAR,a,b,c);
    else __real_SetFarColor(a,b,c);
}
void __real_SetFogNear(s32,s32);
void __wrap_SetFogNear(s32 a,s32 b){
    if(ft_hook_pcbounds5)ft_hook_pcbounds5(PB5_FOG,a,b,0);
    else __real_SetFogNear(a,b);
}
u8 *__real_Pool_take_class40_actor(void);
u8 *__wrap_Pool_take_class40_actor(void){
    return ft_hook_pcbounds5 ? (u8 *)(uintptr_t)ft_hook_pcbounds5(PB5_ALLOC,0,0,0) : __real_Pool_take_class40_actor();
}

FtGenHook *ft_hook_pcbounds5_late;
void __real_Player_place_at_spawn(void *,void *,s32);
void Player_place_at_spawn(void *p,void *s,s32 c){
    if(ft_hook_pcbounds5_late)ft_hook_pcbounds5_late(PB5_PLACE,FTG_ARG(p),FTG_ARG(s),c);
    else __real_Player_place_at_spawn(p,s,c);
}
void __real_Sound_wait_for_fade_and_key_off(void);
void Sound_wait_for_fade_and_key_off(void){
    if(ft_hook_pcbounds5_late)ft_hook_pcbounds5_late(PB5_SOUND_WAIT,0,0,0);
    else __real_Sound_wait_for_fade_and_key_off();
}
void __real_Camera_scene_reset(void);
void __wrap_Camera_scene_reset(void){
    if(ft_hook_pcbounds5_late)ft_hook_pcbounds5_late(PB5_CAMERA_RESET,0,0,0);
    else __real_Camera_scene_reset();
}
s32 __real_Stage_enter_selected_area(void);
s32 __wrap_Stage_enter_selected_area(void){
    return ft_hook_pcbounds5_late ? ft_hook_pcbounds5_late(PB5_STAGE_ENTER,0,0,0) : __real_Stage_enter_selected_area();
}
void __real_Moji_write_number(s32,u32,s32);
void Moji_write_number(s32 a,u32 b,s32 c){
    if(ft_hook_pcbounds5_late)ft_hook_pcbounds5_late(PB5_NUMBER,a,b,c);
    else __real_Moji_write_number(a,b,c);
}
void __real_Hud_life_gauge_blink_hold(void);
void __wrap_Hud_life_gauge_blink_hold(void){
    if(ft_hook_pcbounds5_late)ft_hook_pcbounds5_late(PB5_HUD,0,0,0);
    else __real_Hud_life_gauge_blink_hold();
}

FtGenHook *ft_hook_pcbounds5_trial, *ft_hook_pcbounds5_waves;
s32 __real_st08__St08_trial_round_over(void *p);
s32 st08__St08_trial_round_over(void *p){
    return ft_hook_pcbounds5_trial?(s32)ft_hook_pcbounds5_trial(PB5_ROUND,FTG_ARG(p),0,0):__real_st08__St08_trial_round_over(p);
}
void __real_st08__St08_set_trial_message_value(void *p);
void st08__St08_set_trial_message_value(void *p){
    if(ft_hook_pcbounds5_trial)ft_hook_pcbounds5_trial(PB5_MESSAGE,FTG_ARG(p),0,0);else __real_st08__St08_set_trial_message_value(p);
}
u8 __real_st08__St08_insert_trial_time_rank(u32 *p,u32 t);
u8 st08__St08_insert_trial_time_rank(u32 *p,u32 t){
    return ft_hook_pcbounds5_trial?(u8)ft_hook_pcbounds5_trial(PB5_RANK,FTG_ARG(p),t,0):__real_st08__St08_insert_trial_time_rank(p,t);
}
void __real_st08__Stg_spawn_trial_round_objects(void *p);
void st08__Stg_spawn_trial_round_objects(void *p){
    if(ft_hook_pcbounds5_trial)ft_hook_pcbounds5_trial(PB5_SPAWN_ROUND,FTG_ARG(p),0,0);else __real_st08__Stg_spawn_trial_round_objects(p);
}
void __real_st08__St08_place_player_at_saved_pose_b(s32 a,s32 b,s32 c,s32 d);
void st08__St08_place_player_at_saved_pose_b(s32 a,s32 b,s32 c,s32 d){
    if(ft_hook_pcbounds5_trial)FT_CHECK(d==0);
    if(ft_hook_pcbounds5_trial)ft_hook_pcbounds5_trial(PB5_POSE,a,b,c);else __real_st08__St08_place_player_at_saved_pose_b(a,b,c,d);
}
s32 __real_st0b__Stg_lake_trigger_row_reached(void *p,s32 a);
s32 st0b__Stg_lake_trigger_row_reached(void *p,s32 a){
    return ft_hook_pcbounds5_waves?(s32)ft_hook_pcbounds5_waves(PB5_READY,FTG_ARG(p),a,0):__real_st0b__Stg_lake_trigger_row_reached(p,a);
}
void __real_st0b__Stg_spawn_lake_encounter_actor(void *p,s32 k,s32 s,u8 *e);
void st0b__Stg_spawn_lake_encounter_actor(void *p,s32 k,s32 s,u8 *e){
    if(ft_hook_pcbounds5_waves)ft_hook_pcbounds5_waves(PB5_WAVE_SPAWN,FTG_ARG(p),(long long)((unsigned long long)(u32)k*0x100000000ULL | (u32)s),FTG_ARG(e));else __real_st0b__Stg_spawn_lake_encounter_actor(p,k,s,e);
}
void __real_st0b__St0b_enter_mode_5_when_health_bar_empty(void *p);
void st0b__St0b_enter_mode_5_when_health_bar_empty(void *p){
    if(ft_hook_pcbounds5_waves)ft_hook_pcbounds5_waves(PB5_END_WAVE,FTG_ARG(p),0,0);else __real_st0b__St0b_enter_mode_5_when_health_bar_empty(p);
}
s32 __real_Actor_has_weapon_action(s8 *p);
s32 __wrap_Actor_has_weapon_action(s8 *p){
    return ft_hook_pcbounds5_waves?(s32)ft_hook_pcbounds5_waves(PB5_ACTION,FTG_ARG(p),0,0):__real_Actor_has_weapon_action(p);
}

/* Stg_slot_emitter_spiral_step's same-overlay draw in st0b and st0d (stg_slot_emitter_spiral_step.c; FUNCTEST_OVL_DOUBLES): FTG_D, the generic hook */
FTG_D(FTG_ST0B_SPIRAL_DRAW, st0b__Stg_draw_slot_pair_spiral, (void *a, s32 b, s8 c), (a, b, c), a, b, c)
FTG_D(FTG_ST0D_SPIRAL_DRAW, st0d__Stg_draw_slot_pair_spiral, (void *a, s32 b, s8 c), (a, b, c), a, b, c)

/* St05_step_attack_actor_shadow's same-overlay effect (st05_St05_step_attack_actor_shadow.c; FUNCTEST_OVL_DOUBLES) and the shadow-queue hook (wraps.h) */
FTG_DR(FTG_ST05_APPEND_ATTACK_NEAR, st05__St05_append_attack_near_objects, (StgRec * a), (a), a, 0, 0)
FtShadowGround *ft_hook_shadow_ground;

/* P046 same-overlay effect: retain the production fallback outside its fixture. */
FTG_DR(FTG_ST06_APPEND_NEAR_B, st06__St06_actor_append_near_object_b, (StgRec *a), (a), a, 0, 0)

/* ftcover3: a strong double over the weakened no-inline production definition.
 * Other fixtures use the real function unless this hook is installed. */
FtSt13Ground *ft_hook_st13_ground_follow;
void __real_st13__Stg_actor_ground_follow(StgRec *);
void st13__Stg_actor_ground_follow(StgRec *r) {
    if (ft_hook_st13_ground_follow) ft_hook_st13_ground_follow(r);
    else __real_st13__Stg_actor_ground_follow(r);
}
