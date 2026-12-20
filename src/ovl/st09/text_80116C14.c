#include "common.h"
#include "plwork.h"
#include "nearobj.h"
#include "ps1ptr.h"
#include "ovl/stgrec.h"
#include "stgqueue.h"
#include "scene.h"
#include "memmap.h"
#include "objhdr.h"
#include "psyq/libc.h"
#include "psyq/libgte.h"
#include "stagedata.h"
#include "psyq/libgpu.h"
#include "actorhelpers.h"
typedef struct {
    u8 b[8];
} Bytes8; /* unaligned-capable 8-byte copy unit */
void Actor_anim_select_yaw_pose(u8 *arg0, s32 arg1, s32 arg2);
void Actor_anim_tick_b(void *rec);
void Shadow_queue_actor(u8 *actor, s32 flags8, s32 div64, s32 top2);
void Stg_actor_reaction_turn_quarter(StgRec *arg0);
void Camera_step_scene_script(void);
void Scene_step_script_record(void);
void Pool_release_small_effect(u8 *arg0);
void Pool_defer_classE0_free(u8 *arg0);
void Pool_defer_class60_free(u8 *arg0);
void Pool_defer_class20_free(u8 *arg0);
extern u8 St09_pool_20_handler_rows[];
extern u8 St09_pool_40_handler_rows[];
extern u8 St09_pool_60_handlers[];
extern u8 St09_effect_kind_handlers[];
extern u8 St09_pool_C0_handlers[];
extern u8 St09_pool_E0_handlers[];
void Stg_install_kind_handlers(void);
extern s32 D_800989FC;
void St09_entry_setup_set_flag_16(void);
extern s8 D_800C1B62[];
extern s8 D_800C1B61[];
extern u32 St09_area_handler_rows[];
extern u8 D_800989F8[];
void Stg_area_row_handler_run(void);
void Stg_area_start_transition_0_on_flag_7B0(StgRec *arg0);
extern u32 St09_scene_f04_handlers[];
void Stg_dispatch_f04(StgRec *arg0);
void Stg_step_camera_and_scene_scripts(void);
s32 Pool_class_of_id(u32 arg0);
extern s32 St09_spawned_slot_mask;
extern u32 St09_spawned_slot_actors[];
void Stg_spawn_queue_run_slot(s8 arg0);
void St09_defer_record_3C0_free_3A48(u8 *arg0);
extern u8 St09_turn_choice_weights[];
s32 Stg_turn_pick_weighted(StgRec *arg0);
void St09_defer_record_3C0_free_5D20(StgRec *arg0);
void St09_hit_pause_4_frames(StgRec *arg0);
u8 *Pool_take_small_effect(void);
s32 Contact_move_actor(u8 *rec);
void Actor_move_by_heading(u8 *rec, s32 a, s32 b, s32 c);
void St09_step_actor_impact_lunge(StgRec *arg0);
extern u8 St09_mode_pick_weights[];
s32 St09_mode_pick_weighted(StgRec *arg0);
void Hit_queue_test(u8 *, s32, s32, u32);
extern u32 St09_actor_with_children_modes[];
void Stg_actor_with_children_step(StgRec *arg0);
extern u32 St09_hopper_handlers[];
void Stg_run_state_clear_f35C(ObjHdr *h);
void St09_defer_record_3C0_free_8098(StgRec *h);
void Player_post_request(s32 a, s32 b, s32 c, s32 d);
extern s32 D_80098A58;
void Stg_step_husband_dialogue_cue(StgRec *arg0);
void St09_defer_record_3C0_free_8C70(u8 *arg0);
extern u8 St09_reaction_weights[];
s32 Stg_react_pick_weighted(StgRec *arg0);
extern u32 St09_actor_slot_handlers[];
typedef void StgFnV1(StgRec *, s32);
void Stg_actor_slot_run(ObjHdr *h);
s32 Chase_step_toward_player(void *arg0, u8 *arg1);
extern u32 St09_interactive_object_handlers[];
typedef void StgU8Fn(u8 *);
void Stg_interactive_object_run(StgRec *arg0, s32 arg1);
void St09_defer_record_3C0_free_A9B0(u8 *arg0);
void St09_defer_record_3C0_free_B998(u8 *arg0);
void Stg_actor_patrol_wait_timer(StgRec *arg0);
void Stg_actor_approach_return_after_wait(StgRec *arg0);
extern u32 St09_close_range_states[];
void Stg_dispatch_state(StgRec *arg0);
void Stg_actor_close_wait_event(StgRec *arg0);
void Stg_actor_close_ramp_up(StgRec *arg0);
void Stg_actor_close_ramp_down(StgRec *arg0);
s32 Record_height_probe(u8 *rec);
extern u32 St09_actor_hop_handlers[];
void Stg_actor_hop_step(StgRec *arg0);
void Stg_actor_hop_start(StgRec *arg0);
void Stg_actor_reaction_turn_hold_tint(u8 *arg0);
extern u32 St09_chase_actor_states[];
void Stg_actor_run(ObjHdr *h);
extern u32 St09_dash_states[];
void Stg_dispatch_state_b(StgRec *arg0);
void Stg_actor_hit_hop_launch(StgRec *);
void Stg_actor_hit_hop_land(StgRec *);
void Stg_dispatch_zero_or_other_state(StgRec *arg0);
void Stg_idle_chase_actor_7(StgRec *arg0);
void St09_defer_record_3C0_free_E460(StgRec *arg0);
s32 Stg_enemy_hit_step(StgRec *);
extern u32 St09_ground_object_mode2_phases[];
void Stg_ground_obj_mode2_run(StgRec *arg0);
s8 Stg_ground_obj_take_push_hit(StgRec *);
extern u32 St09_ground_object_mode3_phases[];
void Stg_ground_obj_mode3_run(StgRec *arg0);
extern u32 St09_ground_object_mode5_phases[];
void Stg_ground_obj_mode5_run(StgRec *arg0);
void Actor_pose_build_yaw(u8 *arg0);
void Actor_anim_unpack_pose(u8 *arg0);
extern u32 St09_two_child_actor_handlers[];
void Stg_two_child_actor_update(ObjHdr *h);
void Hud_row_remove_object(void *);
s32 Stg_take_hit_mark_children(StgRec *);
void Sce_flag_set(u32 n);
extern u32 St09_two_child_actor_mode_handlers[];
extern s8 Game_stage[];
void Stg_two_child_actor_step_hud(StgRec *arg0);
void Stg_throwable_set_break_fx(StgRec *arg0, StgFx *arg1);
void Stg_fill_position_effect_19(StgRec *arg0, StgFx *arg1);
extern u32 St09_enemy_shot_handlers[];
void St09_dispatch_enemy_shot(ObjHdr *h);
void Stg_enemy_shot_release(StgRec *arg0);
extern u32 St09_child_actor_handlers[];
void Stg_child_actor_run(ObjHdr *h);
void St09_defer_record_10C_free_49F0(StgRec *h);
void St09_idle_jumping_child_0(StgRec *arg0);
extern u32 St09_pacing_object_handlers[];
void St09_step_mode_handler(ObjHdr *h);
extern u32 St09_pacing_object_mode_handlers[];
extern s32 St09_pacing_object_scale[3]; /* the scale vector: x here, y = St09_pacing_object_scale_vy, z = St09_pacing_object_scale_vz (each also stored through its own symbol) */
extern s32 St09_pacing_object_scale_vy;
extern s32 St09_pacing_object_scale_vz;
void St09_update_pacing_object(StgRec *arg0);
void St09_defer_record_10C_free_5BD0(StgRec *h);
extern u32 St09_leaper_handlers[];
void St09_dispatch_leaper(ObjHdr *h);
void Stg_leaper_frame_update(StgRec *);
extern u16 St09_leaper_action_durations[];
void Stg_leaper_pick_action(StgRec *arg0);
void Stg_leaper_tilt_forward(StgRec *);
void Stg_leaper_walk_step(StgRec *);
void Stg_dispatch_zero_or_other_state_b(StgRec *arg0);
void Stg_leaper_turn_to_player(StgRec *);
void Stg_leaper_approach_step(StgRec *);
void Stg_dispatch_zero_or_other_state_c(StgRec *arg0);
void Stg_leaper_leap_air(StgRec *);
void Stg_leaper_leap_rebound_fall(StgRec *);
void Stg_dispatch_zero_or_other_state_d(StgRec *arg0);
void St09_defer_record_10C_free_6BB8(StgRec *arg0);
extern u32 St09_sprite_fx_handlers[];
void St09_dispatch_sprite_fx(ObjHdr *arg0);
/* Sets up a stage 9 effect record by the kind in its byte +3 (`h` is the record, an StgFx; the caller is not traced; it calls nothing). Every kind first sets bit 1 of the flag
 * byte; kinds above 4 do no more. It stores the three words of the picture (+0x14, +0x18 and the halfwords +0x24 / +0x26), the size bytes +0x22 / +0x23 and the state bytes
 * +8 / +9 (+0xA / +0xB) of each kind: kind 0 and kind 2 are the plain ones, kind 1 picks the colour word and the halfword +0x26 by the signed byte +0xC (0, 1, 2),
 * kind 4 is kind 2's twin with the flag 0x20. Kind 3 copies the two three-byte tables St09_sprite_fx_case3_f24_bytes and St09_sprite_fx_case3_f0C_bytes to the stack and sets the halfword +0x24 from the first by
 * the index in +0xC and replaces +0xC by the entry of the second, with flag 0x20. What the kinds stand for is not decoded. Its equivalence test, src/pc/functest/st09_Stg_sprite_fx_init.c, stays. */
typedef struct {
    s8 b[3];
} Bytes3;
extern Bytes3 St09_sprite_fx_case3_f24_bytes;
extern Bytes3 St09_sprite_fx_case3_f0C_bytes;

/* ORs mask 2 into kind, then sets fields by f3. Cases 0-4 set f14, f22, f23, f24, f08, f18 (f26 where noted; in case 1 f18 and f26 only for the (s8)f0C values listed); the halfword at +0xA is cleared in cases 1-4. Any other f3 only gets the OR into kind. 0: f14 = 0x3D48000E, f22 = 0x40, f23 = 0x20, f24 = 0x30, f08 = 1, f18 = 0x2E808080, f0B = 3. 1: f24 = 1, f14 = 0x3D48000E, f08 = 2, f09 = 1, f22 = 0x40, f23 = 0x20, and by (s8)f0C: 0 -> f18 = 0x2E000080, f26 = 8; 1 -> 0x2E008000, 0x800; 2 -> 0x2E008080, 0x808. 2: f14 = 0x3D48000E, f22 = 0x40, f23 = 0x20, f08 = 3, f18 = 0x2E000080, f26 = 0x10, f24 = 0x28, f09 = f3. 3: f14 = 0x3D48002E, f22 = 0xE0, f23 = 0x60, f08 = 4, f09 = 0xC, f18 = 0x2E808080, f26 = 0, f24 = byte (s8)f0C of St09_sprite_fx_case3_f24_bytes, f0C = byte (s8)f0C of St09_sprite_fx_case3_f0C_bytes, mask 0x20 ORed into kind. 4: f14 = 0x3D08000E, f22 = 0xE0, f23 = 0x20, f08 = 3, f18 = 0x2E000080, f09 = 0, f26 = 0, f24 = 0x28, mask 0x20 ORed into kind.
 * Slot 0 of the sprite effect's state table (by f08) St09_sprite_fx_handlers. */
void Stg_sprite_fx_init(StgRec *h) {
    StgFx *obj = (StgFx *)h;
    Bytes3 f24_vals;
    Bytes3 f0C_vals;

    obj->flag |= 2;
    switch (obj->f3) {
    case 0:
        obj->f14 = 0x3D48000E;
        obj->f22 = 0x40;
        obj->f23 = 0x20;
        obj->f24 = 0x30;
        obj->f08 = 1;
        obj->f18 = 0x2E808080;
        obj->f0B = 3;
        break;
    case 1:
        obj->f24 = 1;
        obj->f14 = 0x3D48000E;
        obj->f08 = 2;
        obj->f09 = 1;
        obj->f22 = 0x40;
        obj->f23 = 0x20;
        STG_SET_BYTE_PAIR(obj->f0A, obj->f0B, 0, 0);
        switch ((s8)obj->f0C) {
        case 0:
            obj->f18 = 0x2E000080;
            obj->f26 = 8;
            break;
        case 1:
            obj->f18 = 0x2E008000;
            obj->f26 = 0x800;
            break;
        case 2:
            obj->f18 = 0x2E008080;
            obj->f26 = 0x808;
            break;
        }
        break;
    case 2:
        obj->f14 = 0x3D48000E;
        obj->f22 = 0x40;
        obj->f23 = 0x20;
        obj->f08 = 3;
        obj->f18 = 0x2E000080;
        obj->f26 = 0x10;
        STG_SET_BYTE_PAIR(obj->f0A, obj->f0B, 0, 0);
        obj->f24 = 0x28;
        obj->f09 = obj->f3; /* re-reads f3 after the stores: a local copy of the kind changes the code (12 differing lines) */
        break;
    case 3:
        obj->f14 = 0x3D48002E;
        obj->f22 = 0xE0;
        obj->f23 = 0x60;
        obj->f08 = 4;
        obj->f09 = 0xC;
        STG_SET_BYTE_PAIR(obj->f0A, obj->f0B, 0, 0);
        obj->f18 = 0x2E808080;
        obj->f26 = 0;
        f24_vals = St09_sprite_fx_case3_f24_bytes;
        f0C_vals = St09_sprite_fx_case3_f0C_bytes;
        obj->f24 = *((u8 *)&f24_vals + (s8)obj->f0C);
        obj->f0C = *((u8 *)&f0C_vals + (s8)obj->f0C);
        obj->flag |= 0x20;
        break;
    case 4:
        obj->f14 = 0x3D08000E;
        obj->f22 = 0xE0;
        obj->f23 = 0x20;
        obj->f08 = 3;
        obj->f18 = 0x2E000080;
        obj->f09 = 0;
        STG_SET_BYTE_PAIR(obj->f0A, obj->f0B, 0, 0);
        obj->f26 = 0;
        obj->f24 = 0x28;
        obj->flag |= 0x20;
        break;
    }
}

/* f0B--; when it reaches 0 the record is freed with Pool_release_small_effect. Otherwise the word at +0x18 -= 0x202020 (added as 0xFFDFDFE0) and the halfword at +0x24 += 8.
 * Slot 1 of the sprite effect's state table (by f08) St09_sprite_fx_handlers. */
void Stg_sprite_fx_fade_grow(StgRec *r) {
    r->f0B--;
    if (r->f0B == 0) {
        Pool_release_small_effect((u8 *)r);
        return;
    }
    ((StgFx *)r)->f18 += 0xFFDFDFE0;
    ((StgRecPosHalves *)r)->f24_lo += 8; /* PS1-layout */
}

/* f09 0: f09 = 1 and (s8)f0C selects f18 and f26 (0 -> 0x2E000080, 8; 1 -> 0x2E008000, 0x800; 2 -> 0x2E008080, 0x808); then the step below. f09 1: the step. f09 2 or more: nothing. Step: with t = (s16)f24, when t >= 0x20, f09 = 2 and f24 = 0; otherwise f24 = t + 6 and f18 += f26.
 * Slot 2 of the sprite effect's state table (by f08) St09_sprite_fx_handlers. */
void Stg_sprite_fx_brighten(StgRec *h) {
    StgFx *obj = (StgFx *)h;
    s16 t; /* matching: t stays an s16 (an s32 local removes the eight-byte frame, changes twelve listing lines and shrinks the function by twelve bytes) */
    s32 mode;

    mode = obj->f09; /* s32 local: the original compares signed (slti), a u8 field gives sltiu */
    if (mode != 1) {
        if (mode >= 2) {
            return;
        }
        if (mode != 0) {
            return;
        }
        obj->f09 = 1;
        switch (*(s8 *)&obj->f0C) {
        case 0:
            obj->f18 = 0x2E000080;
            obj->f26 = 8;
            break;
        case 1:
            obj->f18 = 0x2E008000;
            obj->f26 = 0x800;
            break;
        case 2:
            obj->f18 = 0x2E008080;
            obj->f26 = 0x808;
            break;
        }
    }
    t = obj->f24;
    if (t >= 0x20) {
        obj->f09 = 2;
        obj->f24 = 0;
        return;
    }
    obj->f24 = t + 6;
    obj->f18 += obj->f26;
}

/* When f24 is 0 or less, the record is freed with Pool_release_small_effect. Otherwise f24 -= 8 and f18 -= f26.
 * Slot 3 of the sprite effect's state table (by f08) St09_sprite_fx_handlers. */
void Stg_sprite_fx_fade_shrink(StgRec *h) {
    if (((StgFx *)h)->f24 <= 0) {
        Pool_release_small_effect((u8 *)h);
        return;
    }
    ((StgFx *)h)->f24 -= 8;
    ((StgFx *)h)->f18 -= ((StgFx *)h)->f26;
}

/* When f09 is 0, the record is freed with Pool_release_small_effect. Otherwise the word at +0x18 -= 0xA0A0A (added as 0xFFF5F5F6), the halfword at +0x24 += f0C and f09--.
 * Slot 4 of the sprite effect's state table (by f08) St09_sprite_fx_handlers. */
void Stg_sprite_fx_fade_spread(StgRec *r) {
    if (r->f09 == 0) {
        Pool_release_small_effect((u8 *)r);
        return;
    }
    ((StgFx *)r)->f18 += 0xFFF5F5F6;
    ((StgRecPosHalves *)r)->f24_lo += r->f0C; /* PS1-layout */
    r->f09--;
}

extern u32 St09_block_pair_handlers[];

/* Dispatch by f08 through St09_block_pair_handlers.
 * The first two handlers initialize and advance the block pair cycle. */
void Stg_dispatch_block_pair_cycle(StgRec *obj) {
    PS1_FN(StgFn, St09_block_pair_handlers[obj->f08])(obj);
}

void Pool_defer_classC0_free(u8 *arg0);
extern u32 St09_block_pair_block_a;
extern u32 St09_block_pair_block_b;
/* key = Stage_hed_find_node(0x50000). When key is 0: Pool_defer_classC0_free(rec). Otherwise n = the node at key & PSX_TAG_ADDR_MASK; f08++; St09_block_pair_block_a = n->sub[0]; St09_block_pair_block_b = n->sub[1]; f1C = word 9 (offset 0x24) of the block at the PS1 address n->sub[0]; f20 = word 9 of the block at n->sub[1]. */
void Stg_block_pair_cycle_init(StgRec *r) {
    StgNode *n;
    s32 key = Stage_hed_find_node(0x50000);
    u32 b;

    if (key == 0) {
        Pool_defer_classC0_free((u8 *)r);
    } else {
        key = key & PSX_TAG_ADDR_MASK;
        r->f08++;
        n = PS1_KUSEG_P(StgNode, key);
        St09_block_pair_block_a = n->sub[0];
        b = n->sub[1];
        r->f1C = PS1_P(u32, n->sub[0])[9];
        St09_block_pair_block_b = b;
        r->f20 = PS1_P(u32, n->sub[1])[9];
    }
}

/* Twice (i = 0, 1): the word at +0x1C, +0x20 of the record (p advances by 4) is the PS1 address of a block. a = block word 0 + 0x10001, b = block word 1 + 0x10001; when a > 0xC0C0FEBF, a = 0xC080FE80 and b = 0xC0BFFEBF. Block words 0..7 = a, b, a, b, a, b, a, b. */
void Stg_block_pair_cycle_step(StgRec *r) {
    u8 *p;
    s32 i;
    u32 a;
    u32 b;
    u32 *temp;

    p = (u8 *)r;
    i = 0;
    do {
        temp = PS1_P(u32, *(u32 *)(p + 0x1C));
        a = temp[0];
        b = temp[1];
        a += 0x10001;
        b += 0x10001;
        if (a > 0xC0C0FEBFU) {
            a = 0xC080FE80;
            b = 0xC0BFFEBF;
        }
        p += 4;
        i += 1;
        temp[0] = a;
        temp[1] = b;
        temp[2] = a;
        temp[3] = b;
        temp[4] = a;
        temp[5] = b;
        temp[6] = a;
        temp[7] = b;
    } while (i < 2);
}

/* Slot 2 of the block pair table St09_block_pair_handlers returns without updating the record. */
void Stg_idle_block_pair_2(StgRec *r) {}

/* Slot 3 of the block pair table St09_block_pair_handlers returns without updating the record. */
void Stg_idle_block_pair_3(StgRec *r) {}

extern u32 St09_three_tile_offset_handlers[];

/* Runs the state handler of a stage record: calls the function that the table St09_three_tile_offset_handlers holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void St09_dispatch_three_tile_trigger_offsets(ObjHdr *hdr) {
    PS1_FN(StgFn, St09_three_tile_offset_handlers[((StgRec *)hdr)->f08])(((StgRec *)hdr));
}

extern StgPos St09_three_tile_positions[3];

/* Mode 0 of St09_three_tile_offset_handlers, before St09_step_three_tile_offsets: sets up the three map tiles that the step then offsets.
 * Sets up the three entries: each one's tile index (0xC + 2 * i) from the position St09_three_tile_positions[i], the halfword at 0x14 + 2 * i to 0x80,
 * the delay byte (5 + i) to i * 64 and the tile row's y to -0x180; then clears the state bytes 8..0xB and steps the mode. */
void St09_init_three_tile_offsets(StgRec *r) {
    u32 i;

    for (i = 0; i < 3; i++) {
        ((u16 *)r)[6 + i] = Map_cell_tile((s16 *)&St09_three_tile_positions[i]); /* PS1-layout */
        ((u16 *)r)[10 + i] = 0x80; /* PS1-layout */
        /* base first: `((u8 *)arg0)[5 + i]` gives `addu v1,s1,s3` (1 line) */
        ((u8 *)r + i)[5] = i << 6; /* PS1-layout */
        /* an s16 store: through the u16 field the constant is `li v1,0xfe80` (1 line) */
        *(s16 *)&((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[((u16 *)r)[6 + i]].b = -0x180; /* PS1-layout */
    }
    STG_SET_BYTE_QUAD(r->f08, r->f09, r->state, r->f0B, 0, 0, 0, 0);
    r->f04++;
}

s32 Map_cell_tile(s16 *);

/* When Map_cell_tile at the player's pos equals the halfword at +0xC, f04 += 1. */
void St09_wait_player_on_trigger_tile(StgRec *r) {
    PL_WORK *pl = (PL_WORK *)Player_work;

    if (Map_cell_tile((s16 *)&pl->pos) == *(u16 *)((u8 *)r + 0xC) /* PS1-layout */) {
        r->f04 += 1;
    }
}

#define IDX_ROW(i) (((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[i])

/* Drives three tile offsets between their lower and upper limits.
 * Each tile keeps its own direction and delay. */
/* Walks the three entries (bytes 5 and 8 per entry, the tile index at 0xC + 2 * i). The tile index is read as `((u16 *)r + i)[6]` and the
 * state tested by a switch: a stepped 2-byte cursor folds the 0xC into its base register, and an if/else chain puts the state-1 test between
 * the two bodies. */
void St09_step_three_tile_offsets(StgRec *rec) {
    u8 *r = (u8 *)rec;
    u32 i;

    for (i = 0; i < 3; i++) {
        u8 *entry = r + i; /* PS1-layout: per-entry bytes at 5 (delay) and 8 (state) */

        if (entry[5] != 0) { /* PS1-layout */
            entry[5] -= 1; /* PS1-layout */
            continue;
        }
        switch (*(s8 *)(entry + 8)) { /* PS1-layout */
        case 0:
            IDX_ROW(((u16 *)r + i)[6]).b -= 3; /* PS1-layout */
            if ((s16)IDX_ROW(((u16 *)r + i)[6]).b < -0x2FF) { /* PS1-layout */
                entry[8] = 1; /* PS1-layout */
            }
            break;
        case 1:
            IDX_ROW(((u16 *)r + i)[6]).b += 3; /* PS1-layout */
            if ((s16)IDX_ROW(((u16 *)r + i)[6]).b >= -0x180) { /* PS1-layout */
                entry[8] = 0; /* PS1-layout */
            }
            break;
        }
    }
}

extern u32 St09_vram_strip_scroll_handlers[];

/* Runs the state handler of a stage record: calls the function that the table St09_vram_strip_scroll_handlers holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void St09_dispatch_vram_strip_scroll(ObjHdr *hdr) {
    PS1_FN(StgFn, St09_vram_strip_scroll_handlers[((StgRec *)hdr)->f08])(((StgRec *)hdr));
}

/* Slot 0 of the VRAM strip scroller's state table St09_vram_strip_scroll_handlers (slot 1 Stg_vram_strip_scroll): f09 = 0, state = 0, f0B = 0, f08++. */
void Stg_vram_strip_scroll_init(StgRec *r) {
    r->f09 = 0;
    r->state = 0;
    r->f0B = 0;
    r->f08++;
}

/* Proposed Stg_scroll_vram_strips: scrolls the enabled full/half-height VRAM strips.
 * Reads the record and its configuration row, calls SetDrawMove, links packets to
 * the active display OT and advances the phase modulo 64. The owning object is unknown. */
/* One 12-byte scroll configuration row. */
typedef struct { s16 x, y; } St09ScrollOrigin;
PS1_LAYOUT(St09ScrollOrigin, 4);
typedef struct {
    St09ScrollOrigin origin[2];
    u8 step, pad;
    u16 flag;
} St09ScrollRow;
PS1_LAYOUT(St09ScrollRow, 12);
typedef struct { u8 pad[0x88]; u32 ot; } St09ScrollDB;
PS1_LAYOUT(St09ScrollDB, 0x8c);
extern St09ScrollRow St09_vram_strip_scroll_rows[];
extern u32 D_80098934[];

/* Texture scroll step: with the row's scene flag set, emits DR_MOVE pairs
 * that rotate a 16x64 and an 8x32 VRAM strip by the phase (f0C 2 or 1 skips one strip), then steps the phase
 * (state) by the row's step, up or down by f0B, wrapping at 64. Copies in st0e, st11 and st14.
 * Slot 1 of the scroll record's two-entry table St09_vram_strip_scroll_handlers: scrolls two VRAM texture strips by its phase while the row's scene flag is set. */
void Stg_vram_strip_scroll(StgRec *rec) {
    s32 row_index = rec->f03;
    s32 phase = rec->state;
    u32 *ot;
    DR_MOVE *packet;
    RECT rect;
    if (!Sce_flag_test(St09_vram_strip_scroll_rows[row_index].flag)) return;
    if ((s8)rec->f0C != 2) {
        *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x70)) += sizeof(*packet); packet = PS1_P(DR_MOVE, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x70)) - sizeof(*packet));
        rect.x = St09_vram_strip_scroll_rows[row_index].origin[0].x; rect.y = St09_vram_strip_scroll_rows[row_index].origin[0].y + phase; rect.w = 16; rect.h = 64 - phase;
        SetDrawMove(packet, &rect, St09_vram_strip_scroll_rows[row_index].origin[0].x, St09_vram_strip_scroll_rows[row_index].origin[0].y - 64);
        ot = &PS1_P(St09ScrollDB, D_80098934[0])->ot; addPrim(ot, packet);
        if (phase) {
            *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x70)) += sizeof(*packet); packet = PS1_P(DR_MOVE, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x70)) - sizeof(*packet));
            rect.y = St09_vram_strip_scroll_rows[row_index].origin[0].y; rect.h = phase;
            SetDrawMove(packet, &rect, St09_vram_strip_scroll_rows[row_index].origin[0].x, St09_vram_strip_scroll_rows[row_index].origin[0].y - phase);
            ot = &PS1_P(St09ScrollDB, D_80098934[0])->ot; addPrim(ot, packet);
        }
    }
    phase >>= 1;
    if ((s8)rec->f0C != 1) {
        *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x70)) += sizeof(*packet); packet = PS1_P(DR_MOVE, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x70)) - sizeof(*packet));
        rect.x = St09_vram_strip_scroll_rows[row_index].origin[1].x; rect.y = St09_vram_strip_scroll_rows[row_index].origin[1].y + phase; rect.w = 8; rect.h = 32 - phase;
        SetDrawMove(packet, &rect, St09_vram_strip_scroll_rows[row_index].origin[1].x, St09_vram_strip_scroll_rows[row_index].origin[1].y - 32);
        ot = &PS1_P(St09ScrollDB, D_80098934[0])->ot; addPrim(ot, packet);
        if (phase) {
            *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x70)) += sizeof(*packet); packet = PS1_P(DR_MOVE, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x70)) - sizeof(*packet));
            rect.y = St09_vram_strip_scroll_rows[row_index].origin[1].y; rect.h = phase;
            SetDrawMove(packet, &rect, St09_vram_strip_scroll_rows[row_index].origin[1].x, St09_vram_strip_scroll_rows[row_index].origin[1].y - phase);
            ot = &PS1_P(St09ScrollDB, D_80098934[0])->ot; addPrim(ot, packet);
        }
    }
    if (rec->f0B) rec->state = (rec->state + St09_vram_strip_scroll_rows[row_index].step) & 0x3f;
    else rec->state = (rec->state - St09_vram_strip_scroll_rows[row_index].step) & 0x3f;
}

extern u32 St09_watch_handlers[];

/* Runs the state handler of a stage record: calls the function that the table St09_watch_handlers holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void St09_dispatch_watch(ObjHdr *hdr) {
    PS1_FN(StgFn, St09_watch_handlers[((StgRec *)hdr)->f08])(((StgRec *)hdr));
}
