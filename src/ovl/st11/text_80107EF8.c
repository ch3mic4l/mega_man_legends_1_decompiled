#include "common.h"
#include "nearobj.h"
#include "ps1ptr.h"
#include "psyq/libgte.h"
#include "stgturn.h"
#include "stgmove.h"
#include "ovl/stgrec.h"
#include "psyq/libc.h"
#include "memmap.h"
#include "scene.h"
#include "playerpos.h"
#include "plwork.h"
#include "objhdr.h"
#include "psyq/libgpu.h"
#include "actorhelpers.h"
void Scene_clear_spawned_actor_tracking(void);
extern s32 D_800989FC;
extern s8 D_800C1B62[];
extern s32 St11_scene_lock_slot_ids;
extern StgEnt8 St11_area_lock_flag_rows[];
extern u8 St11_scene_spawn_list_e[];
extern u8 St11_scene_spawn_list_d[];
extern u8 St11_scene_spawn_list_c[];
extern u8 St11_clozer_pair_release_spawn_list[];
void Scene_spawn_list(void *);
extern u8 St11_scene_spawn_list_a[];
void Pool_release_small_effect(u8 *arg0);
s16 Stg_near_move_speed(StgRec *, s32);
void Moji_work_stop_all(void);
s32 Moji_start_stage_message(s32, s32);
extern s8 Game_work;
void Pool_defer_class20_free(u8 *arg0);
extern u8 St11_pool_20_handler_rows[];
extern u8 St11_pool_40_handler_rows[];
extern u8 St11_pool_60_handlers[];
extern u8 St11_effect_kind_handlers[];
extern u8 St11_pool_C0_handlers[];
extern u8 St11_pool_E0_handlers[];
void Stg_install_kind_handlers(void);
void Stg_entry_finish_tracking_and_flags(void);
void St11_spawn_list_9B8C_once(StgRec *arg0);
void St11_spawn_list_9B94_once(StgRec *arg0);
void St11_spawn_list_9B9C_once(StgRec *arg0);
void St11_spawn_list_9BA4_once(StgRec *arg0);
void St11_spawn_list_9BAC_once(StgRec *arg0);
void St11_defer_record_3C0_free_0A50(u8 *arg0);
extern u32 St11_near_actor_handlers[];
void Stg_near_actor_run(ObjHdr *arg0);
void Stg_near_actor_release(StgRec *arg0);
extern u32 St11_idle_state_handlers[];
void Stg_idle_run(StgRec *arg0);
extern u8 St11_idle_wait_delays[][16];
s32 Stg_near_stand_anim(s32);
void Stg_idle_wait_start(StgRec *arg0);
s32 Stg_near_action_anim(s32);
void Stg_idle_wait(StgRec *arg0);
void Stg_idle_action_end(StgRec *arg0);
void Stg_idle_anim_wait(StgRec *arg0);
extern u32 St11_near_mode1_state_handlers[];
void Stg_near_mode1_run(StgRec *arg0);
void Stg_near_mode1_begin(StgRec *arg0);
extern u8 St11_near_mode1_delays[][16];
extern u8 St11_near_mode1_action_choices[];
s32 Stg_near_walk_anim(u8);
extern u8 St11_near_mode1_turn_delays[];
void Stg_near_mode1_pick(StgRec *arg0);
u8 Stg_player_in_front_box(StgRec *, s32, s32);
void Stg_near_mode1_walk(StgRec *arg0);
void Stg_near_mode1_wait(StgRec *arg0);
s32 Bearing_step_toward_angle(s32, s32, s32);
void Stg_near_mode1_turn_around(StgRec *arg0);
void Stg_near_mode1_leg_end_turn(StgRec *arg0);
void Stg_near_mode1_action_start(StgRec *arg0);
void Stg_near_mode1_action_wait(StgRec *arg0);
void Stg_near_mode1_turn_home(StgRec *arg0);
void Stg_near_mode1_blocked_wait(StgRec *arg0);
void Stg_near_mode1_anim_wait(StgRec *arg0);
extern u32 St11_near_mode2_state_handlers[];
void Stg_near_mode2_run(StgRec *arg0);
void Stg_near_mode2_begin(StgRec *arg0);
extern u8 St11_near_mode2_delays[][16];
extern u8 St11_near_mode2_action_choices[];
void Stg_near_mode2_pick(StgRec *arg0);
void Stg_near_mode2_wait(StgRec *arg0);
void Stg_near_mode2_turn_around(StgRec *arg0);
void Stg_near_mode2_blocked_wait(StgRec *arg0);
extern u32 St11_wander_state_handlers[];
void Stg_wander_run(StgRec *arg0);
void Stg_wander_init(StgRec *arg0);
void Stg_wander_wait(StgRec *arg0);
void Stg_wander_circle(StgRec *arg0);
void Stg_wander_turn(StgRec *arg0);
void Stg_wander_turn_away(StgRec *arg0);
extern u32 St11_near_mode4_step_handlers[];
void Stg_near_mode4_run(StgRec *arg0);
void Player_post_request(s32, s32, s32, s32);
void Stg_near_mode4_face_begin(StgRec *arg0);
extern u32 D_80098A58;
extern s8 D_800987B0[];
void Stg_near_mode4_face_track(StgRec *arg0);
void Stg_near_mode4_face_anim_wait(StgRec *arg0);
u8 Stg_near_face_skip_turn_back(StgRec *);
void Stg_near_mode4_face_end(StgRec *arg0);
extern u32 St11_near_mode5_step_handlers[];
void Stg_near_mode5_run(StgRec *arg0);
void Stg_near_mode5_face_begin(StgRec *arg0);
void Stg_near_mode5_face_track(StgRec *arg0);
void Stg_near_mode5_face_end(StgRec *arg0);
extern u32 St11_near_mode6_step_handlers[];
void Stg_near_mode6_run(StgRec *arg0);
void Stg_near_mode6_begin(StgRec *arg0);
void Stg_near_mode6_behind_wait(StgRec *arg0);
void Stg_near_mode6_behind_end(StgRec *arg0);
extern u32 St11_near_mode7_step_handlers[];
void Stg_near_mode7_run(StgRec *arg0);
u32 Camera_is_blending(void);
void Stg_near_mode7_request_post(StgRec *arg0);
s32 Camera_move_end_scene_restore(void);
void Stg_near_mode7_face_track(StgRec *arg0);
void Stg_near_mode7_play_wait(StgRec *arg0);
extern u8 D_800B51B9;
extern u8 D_800B51BA;
void Stg_near_mode7_face_end(StgRec *arg0);
extern u32 St11_near_mode8_step_handlers[];
void Stg_near_mode8_run(StgRec *arg0);
void Stg_near_mode8_face_begin(StgRec *arg0);
void Stg_near_mode8_face_track(StgRec *arg0);
void Stg_near_mode8_face_end(StgRec *arg0);
extern u32 D_800B5334;
void Stg_near_selected_mode_set(StgRec *arg0);
extern u8 St11_near_walk_speeds[];
void Stg_set_slot2_flag(u8 *arg0, u8 arg1);
void Stg_set_slot01_flags(u8 *arg0, u8 arg1);
extern u32 St11_npc_rise_away_handlers[];
void Stg_npc_rise_away_run(StgRec *arg0);
void St11_defer_record_3C0_free_5214(StgRec *arg0);
void St11_defer_record_3C0_free_67A0(u8 *arg0);
extern u32 St11_sprite_drop_states[];
void Stg_sprite_drop_run(ObjHdr *arg0);
void Stg_sprite_drop_set_end_fx_kind7(StgRec *arg0, StgFx *arg1);
void Stg_sprite_drop_set_end_fx_kind3(StgRec *arg0, StgFx *arg1);
extern u32 St11_sprite_fx_handlers[];
void St11_dispatch_sprite_fx(ObjHdr *arg0);
/* Sets up a stage 9 effect record by the kind in its byte +3 (`h` is the record, an StgFx; the caller is not traced; it calls nothing). Every kind first sets bit 1 of the flag
 * byte; kinds above 4 do no more. It stores the three words of the picture (+0x14, +0x18 and the halfwords +0x24 / +0x26), the size bytes +0x22 / +0x23 and the state bytes
 * +8 / +9 (+0xA / +0xB) of each kind: kind 0 and kind 2 are the plain ones, kind 1 picks the colour word and the halfword +0x26 by the signed byte +0xC (0, 1, 2),
 * kind 4 is kind 2's twin with the flag 0x20. Kind 3 copies the two three-byte tables D_8010029C and D_801002A0 to the stack and sets the halfword +0x24 from the first by
 * the index in +0xC and replaces +0xC by the entry of the second, with flag 0x20. What the kinds stand for is not decoded. Its equivalence test, src/pc/functest/st09_Stg_sprite_fx_init.c, stays. */
typedef struct {
    s8 b[3];
} Bytes3;
extern Bytes3 St11_sprite_fx_kind3_f24_values;
extern Bytes3 St11_sprite_fx_kind3_f0c_values;
/* The same function as st09's Stg_sprite_fx_init (identical asm: tools/families.py).
 * Slot 0 of the sprite effect's state table (by f08) St11_sprite_fx_handlers. */
void Stg_sprite_fx_init(StgRec *h) {
    StgFx *obj = (StgFx *)h;
    Bytes3 f24_values;
    Bytes3 f0c_values;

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
        f24_values = St11_sprite_fx_kind3_f24_values;
        f0c_values = St11_sprite_fx_kind3_f0c_values;
        obj->f24 = *((u8 *)&f24_values + (s8)obj->f0C);
        obj->f0C = *((u8 *)&f0c_values + (s8)obj->f0C);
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

/* f0B--; when it reaches 0: Pool_release_small_effect(obj) and return. Otherwise the word at 0x18 += 0xFFDFDFE0 and the halfword at 0x24 += 8.
 * Slot 1 of the sprite effect's state table (by f08) St11_sprite_fx_handlers. */
void Stg_sprite_fx_fade_grow(StgRec *obj) {
    obj->f0B--;
    if (obj->f0B == 0) {
        Pool_release_small_effect((u8 *)obj);
        return;
    }
    ((StgFx *)obj)->f18 += 0xFFDFDFE0;
    ((StgRecPosHalves *)obj)->f24_lo += 8; /* PS1-layout */
}

/* Switch on f09 (signed). 0: f09 = 1; by the byte f0C: 0: f18 = 0x2E000080, f26 = 8; 1: f18 = 0x2E008000, f26 = 0x800; 2: f18 = 0x2E008080, f26 = 0x808; then, as for 1: when f24 >= 0x20: f09 = 2, f24 = 0, return; otherwise f24 += 6 and f18 += f26. 2 and above: return.
 * Slot 2 of the sprite effect's state table (by f08) St11_sprite_fx_handlers. */
void Stg_sprite_fx_brighten(StgRec *h) {
    StgFx *obj = (StgFx *)h;
    s16 cur; /* matching: cur (the f24 value) stays an s16 (an s32 local removes the eight-byte frame, changes twelve listing lines and shrinks the function by 12 bytes) */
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
    cur = obj->f24;
    if (cur >= 0x20) {
        obj->f09 = 2;
        obj->f24 = 0;
        return;
    }
    obj->f24 = cur + 6;
    obj->f18 += obj->f26;
}

/* When f24 <= 0: Pool_release_small_effect(h) and return. Otherwise f24 -= 8 and f18 -= f26.
 * Slot 3 of the sprite effect's state table (by f08) St11_sprite_fx_handlers. */
void Stg_sprite_fx_fade_shrink(StgRec *h) {
    if (((StgFx *)h)->f24 <= 0) {
        Pool_release_small_effect((u8 *)h);
        return;
    }
    ((StgFx *)h)->f24 -= 8;
    ((StgFx *)h)->f18 -= ((StgFx *)h)->f26;
}

/* When f09 is 0: Pool_release_small_effect(obj) and return. Otherwise the word at 0x18 += 0xFFF5F5F6, the halfword at 0x24 += f0C, f09--.
 * Slot 4 of the sprite effect's state table (by f08) St11_sprite_fx_handlers. */
void Stg_sprite_fx_fade_spread(StgRec *obj) {
    if (obj->f09 == 0) {
        Pool_release_small_effect((u8 *)obj);
        return;
    }
    ((StgFx *)obj)->f18 += 0xFFF5F5F6;
    ((StgRecPosHalves *)obj)->f24_lo += obj->f0C; /* PS1-layout */
    obj->f09--;
}

extern u32 St11_tile_cube_handlers[];

/* Dispatch the tile cube by f08. The state table waits on the event flag
 * and switches between the flattened and restored tile shapes. */
void Stg_dispatch_tile_cube_state(ObjHdr *hdr) {
    PS1_FN(StgFn, St11_tile_cube_handlers[((StgRec *)hdr)->f08])(((StgRec *)hdr));
}

/* The record func_801272EC sets up (PS1-layout, offsets in the comments): +0x18 is a MATRIX whose rotation part is five words, +0x44 the PS1 address of a
 * 12-byte table entry (Model_table_entry on the model at +0x14) that receives eight words of (u, v) pairs (the UV rows, not colours) picked by the byte at +3. */
typedef struct {
    u8 flag;
    u8 pad01[2];
    u8 variant;
    u8 pad04[4];
    u8 mode;
    u8 pad09[3];
    s8 yaw_quarters;
    u8 pad0D[7];
    u32 model;
    u32 m[5];
    u8 pad2C[0x40 - 0x2C];
    u32 f40;
    u32 uv_rows;
} St05Cube;
PS1_LAYOUT(St05Cube, 0x48);
#define CUBE_W(o, n, v) (*PS1_P(u32, (o)->uv_rows + (n)) = (v))
void Table_lookup_entry_stage(u8 *, u8 *);
u8 *Model_table_entry(u32, u32);
/* Init: f00 |= 6; Table_lookup_entry_stage(o, o + 3); the matrix words m[0..4] = 0x1000, 0, 0x1000, 0, 0x1000; RotMatrixY(f0C << 10, matrix); f40 = 0x808080; f08++; f44 = the address of Model_table_entry(f14, 0x10000). Then, by f03 (0..3), eight constant words at offsets 0x0, 0x4, 0xC, 0x10, 0x18, 0x1C, 0x24, 0x28 of that entry at f44 (a different set for each f03).
 * Slot 0 of the tile cube's seven-entry handler table St11_tile_cube_handlers (slots 1-4 wait, flatten, wait, restore; 5-6 no-ops). */
void Stg_tile_cube_init(StgRec *obj) {
    St05Cube *o = (St05Cube *)obj;

    o->flag |= 6;
    Table_lookup_entry_stage((u8 *)o, (u8 *)o + 3);
    o->m[0] = 0x1000;
    o->m[1] = 0;
    o->m[2] = 0x1000;
    o->m[3] = 0;
    o->m[4] = 0x1000;
    RotMatrixY((s32)((u32)(s32)o->yaw_quarters << 10), (MATRIX *)o->m);
    o->f40 = 0x808080;
    o->mode = o->mode + 1;
    o->uv_rows = PS1_A(Model_table_entry(o->model, 0x10000));
    switch (o->variant) {
    case 0:
        CUBE_W(o, 0x0, 0xB7D0B7E7);
        CUBE_W(o, 0x4, 0xA0D0A0E7);
        CUBE_W(o, 0xC, 0xA0FFA0E8);
        CUBE_W(o, 0x10, 0xB7FFB7E8);
        CUBE_W(o, 0x18, 0xCFD0CFE7);
        CUBE_W(o, 0x1C, 0xB8D0B8E7);
        CUBE_W(o, 0x24, 0xB8FFB8E8);
        CUBE_W(o, 0x28, 0xCFFFCFE8);
        break;
    case 1:
        CUBE_W(o, 0x0, 0xE7D0E7E7);
        CUBE_W(o, 0x4, 0xD0D0D0E7);
        CUBE_W(o, 0xC, 0xD0FFD0E8);
        CUBE_W(o, 0x10, 0xE7FFE7E8);
        CUBE_W(o, 0x18, 0xFFD0FFE7);
        CUBE_W(o, 0x1C, 0xE8D0E8E7);
        CUBE_W(o, 0x24, 0xE8FFE8E8);
        CUBE_W(o, 0x28, -0x18);
        break;
    case 2:
        CUBE_W(o, 0x0, 0xA7A0A7B7);
        CUBE_W(o, 0x4, 0x90A090B7);
        CUBE_W(o, 0xC, 0x90CF90B8);
        CUBE_W(o, 0x10, 0xA7CFA7B8);
        CUBE_W(o, 0x18, 0xBFA0BFB7);
        CUBE_W(o, 0x1C, 0xA8A0A8B7);
        CUBE_W(o, 0x24, 0xA8CFA8B8);
        CUBE_W(o, 0x28, 0xBFCFBFB8);
        break;
    case 3:
        CUBE_W(o, 0x0, 0x87D087E7);
        CUBE_W(o, 0x4, 0x70D070E7);
        CUBE_W(o, 0xC, 0x70FF70E8);
        CUBE_W(o, 0x10, 0x87FF87E8);
        CUBE_W(o, 0x18, 0x9FD09FE7);
        CUBE_W(o, 0x1C, 0x88D088E7);
        CUBE_W(o, 0x24, 0x88FF88E8);
        CUBE_W(o, 0x28, 0x9FFF9FE8);
        break;
    }
}

s32 Map_cell_tile(s16 *);
s32 Sce_flag_test(u32 arg0);
/* When Map_cell_tile(&f38) equals Map_cell_tile(Player_work_pos) and Sce_flag_test(0x7B1) is non-zero: f0B = 0x18; f08++.
 * Slot 1 of the tile cube's handler table St11_tile_cube_handlers: waits until the player stands on the cube's tile with event 0x7B1 set. */
void Stg_tile_cube_wait_event_set(StgRec *obj) {
    s32 a = Map_cell_tile((s16 *)&obj->f38);
    s32 b = Map_cell_tile(Player_work_pos);

    if (a == b && Sce_flag_test(0x7B1) != 0) {
        obj->f0B = 0x18;
        obj->f08 = obj->f08 + 1;
    }
}

extern u8 St11_tile_vertex_0_v_offsets[13];
extern u8 St11_tile_vertex_1_v_offsets[13];
extern u8 St11_tile_vertex_2_v_offsets[13];
extern u8 St11_tile_vertex_3_v_offsets[13];
/* The same function as st04's Stg_tile_cube_flatten (identical asm: tools/families.py).
 * Slot 2 of the tile cube's handler table St11_tile_cube_handlers: flattens the cube over 24 frames (Y scale f0B/24) while shifting its colours. */
void Stg_tile_cube_flatten(StgRec *obj) {
    s32 i;
    s32 tab;
    s32 ent;
    /* unused frame slot shared with the sibling functions Stg_tile_cube_restore (in this file): the same 48 B frame, registers saved at sp+40/44, unused local area sp+16..39 */
    s32 pad[4]; /* unused: the original's frame is 16 bytes larger */

    if (obj->f0B != 0) {
        obj->f0B--;
        /* raw word stores for the matrix, as in the original: typed halfword stores change 16 lines and grow the function */
        *(u32 *)((u8 *)obj + 0x1C) = 0; /* PS1-layout: the St05Cube matrix words */
        *(u32 *)((u8 *)obj + 0x24) = 0; /* PS1-layout */
        STG_SET_HALF_PAIR(obj->pos.z, obj->pos.w, 0x1000, 0);
        *(u32 *)((u8 *)obj + 0x20) = 0x1000; /* PS1-layout */
        *(u32 *)((u8 *)obj + 0x28) = 0x1000; /* PS1-layout */
        *(s16 *)((u8 *)obj + 0x20) /* PS1-layout */ = (s32)((u32)obj->f0B << 0xC) / 24;
        RotMatrixY((s32)((u32)(s32)obj->f0C << 0xA), (MATRIX *)((u8 *)obj + 0x18) /* PS1-layout */);
        i = 0;
        tab = 0;
        ent = 0;
        do {
            u8 *p = PS1_P(u8, ((St05Cube *)obj)->uv_rows + ent);

            p[1] = p[1] + St11_tile_vertex_0_v_offsets[tab]; /* PS1-layout */
            i++;
            p[3] = p[3] + St11_tile_vertex_1_v_offsets[tab]; /* PS1-layout */
            ent += 0xC;
            p[5] = p[5] + St11_tile_vertex_2_v_offsets[tab]; /* PS1-layout */
            p[7] = p[7] + St11_tile_vertex_3_v_offsets[tab]; /* PS1-layout */
            tab += 4;
        } while (i < 4);
    } else {
        obj->f08 = obj->f08 + 1;
    }
}

/* When Map_cell_tile(&f38) equals Map_cell_tile(Player_work_pos) and Sce_flag_test(0x7B1) is 0: f0B = 0; f08++.
 * Slot 3 of the tile cube's handler table St11_tile_cube_handlers: waits until the player stands on the cube's tile with event 0x7B1 clear. */
void Stg_tile_cube_wait_event_clear(StgRec *obj) {
    s32 tile;

    tile = Map_cell_tile((s16 *)&obj->f38); /* PS1-layout */
    if ((tile == Map_cell_tile(Player_work_pos)) && (Sce_flag_test(0x7B1U) == 0)) {
        obj->f0B = 0;
        obj->f08 = obj->f08 + 1;
    }
}

/* The fade-in twin of func_80108D18: for 24 passes it steps f0B up, rebuilds the scaled Y rotation matrix at +0x18 and darkens the four
 * 12-byte colour entries behind +0x44 by the table's column bytes; once f0B reaches 24 it moves on to state 1.
 * The same function as st04's Stg_tile_cube_restore (identical asm: tools/families.py).
 * Slot 4 of the tile cube's handler table St11_tile_cube_handlers: raises the cube back over 24 frames (the reverse of Stg_tile_cube_flatten), then slot 1 again. */
void Stg_tile_cube_restore(StgRec *obj) {
    s32 i;
    s32 tab;
    s32 ent;
    /* unused frame slot shared with the sibling functions Stg_tile_cube_flatten (in this file): the same 48 B frame, registers saved at sp+40/44, unused local area sp+16..39 */
    s32 pad[4]; /* unused: the original's frame is 16 bytes larger */

    if (obj->f0B < 0x18) {
        obj->f0B++;
        /* raw word stores for the matrix, as in the original (func_80108D18 has the same form) */
        *(u32 *)((u8 *)obj + 0x1C) = 0; /* PS1-layout: the matrix words at +0x18 */
        *(u32 *)((u8 *)obj + 0x24) = 0; /* PS1-layout */
        STG_SET_HALF_PAIR(obj->pos.z, obj->pos.w, 0x1000, 0);
        *(u32 *)((u8 *)obj + 0x20) = 0x1000; /* PS1-layout */
        *(u32 *)((u8 *)obj + 0x28) = 0x1000; /* PS1-layout */
        *(s16 *)((u8 *)obj + 0x20) /* PS1-layout */ = (s32)((u32)obj->f0B << 0xC) / 24;
        RotMatrixY((s32)((u32)(s32)obj->f0C << 0xA), (MATRIX *)((u8 *)obj + 0x18) /* PS1-layout */);
        i = 0;
        tab = 0;
        ent = 0;
        do {
            u8 *p = PS1_P(u8, ((St05Cube *)obj)->uv_rows + ent);

            p[1] = p[1] - St11_tile_vertex_0_v_offsets[tab]; /* PS1-layout */
            i++;
            p[3] = p[3] - St11_tile_vertex_1_v_offsets[tab]; /* PS1-layout */
            ent += 0xC;
            p[5] = p[5] - St11_tile_vertex_2_v_offsets[tab]; /* PS1-layout */
            p[7] = p[7] - St11_tile_vertex_3_v_offsets[tab]; /* PS1-layout */
            tab += 4;
        } while (i < 4);
    } else {
        obj->f08 = 1;
    }
}

/* Slot 5 of the tile cube table St11_tile_cube_handlers returns without updating the record. */
void Stg_idle_tile_cube_5(StgRec *unused) {}

/* Slot 6 of the tile cube table St11_tile_cube_handlers returns without updating the record. */
void Stg_idle_tile_cube_6(StgRec *unused) {}

extern u32 St11_hold_marker_handlers[];

/* Calls St11_hold_marker_handlers[f08](rec), then the word at 0x48 = 0. */
void Stg_run_state_clear_f48(ObjHdr *hdr) {
    StgRec *r = (StgRec *)hdr;
    PS1_FN(StgFn, St11_hold_marker_handlers[r->f08])(r);
    STG_SET_HALF_PAIR(r->vel_z, r->f4A, 0, 0);
}

void Pool_defer_classE0_free(u8 *arg0);
extern u8 St11_hold_marker_f10_data[];
extern s8 Game_stage[];

/* A row of the table at St11_hold_marker_stage_rows (8 bytes, ended by a negative stage byte; PS1-layout). */
typedef struct {
    s8 stage;   /* 0x00 */
    u8 tpage_mode;      /* 0x01 */
    u8 tpage_abr;      /* 0x02 */
    u8 tpage_base;      /* 0x03 */
    s16 clut_x;     /* 0x04 */
    s16 clut_y;     /* 0x06 */
} StgFxRow;
PS1_LAYOUT(StgFxRow, 8);
extern StgFxRow St11_hold_marker_stage_rows[];
extern u8 St11_hold_marker_kind_params[][4];

/* Init: f00 |= 2. When f03 is 0: f00 |= 6; Table_lookup_entry_stage(o, o + 3); the words at 0x18, 0x20, 0x28 = 0x1000 and at 0x1C, 0x24, 0x2C, 0x30, 0x34 = 0; ScaleMatrix(the matrix at 0x18, (0x300, 0x300, 0x300)); RotMatrixX(0x400, the matrix at 0x18); f40 = 0x808080.
 * Otherwise: idx = the first entry of St11_hold_marker_stage_rows whose stage byte equals the low byte of Game_stage; when an entry with a negative stage comes first, Pool_defer_classE0_free(o) and return. Then f00 |= 0x28; bytes 0x22, 0x23 and halfwords 0x24, 0x26 = St11_hold_marker_kind_params[f03][0..3]; the word at 0x18 = 0x808080; halfwords 0x1C, 0x1E, 0x20 = f38.x, y, z; the word at 0x14 = a combination of the fields f1, f2, f3 (and for f03 other than 3, also f4 / 16 and f6) of that St11_hold_marker_stage_rows entry (for f03 = 3 it ORs 0x3EC00000 and subtracts the halfword at 0x24 from the halfword at 0x1E).
 * In both cases (unless it returned above): f10 = the address of St11_hold_marker_f10_data; the words at 0x48, 0x4C = 0; f08++. */
void Stg_hold_marker_init(StgRec *obj) {
    VECTOR sc;
    u32 flags;
    u8 idx; /* narrow index: an s32 index changes the code (46 listing lines, the function size); asm: `andi v0,a3,0xff` narrows the counter (a3) that an addiu steps */

    flags = obj->f00;
    obj->f00 = flags | 2;
    if (obj->f03 == 0) {
        obj->f00 = flags | 6;
        Table_lookup_entry_stage((u8 *)obj, (u8 *)obj + 3); /* PS1-layout */
        /* the matrix is cleared as words in this order: typed halfword stores (with the alignment halfword and the translation words) change 39 listing lines and the size */
        STG_SET_HALF_PAIR(obj->pos.z, obj->pos.w, 0x1000, 0);
        *(u32 *)((u8 *)obj + 0x20) = 0x1000; /* PS1-layout */
        *(u32 *)((u8 *)obj + 0x28) = 0x1000; /* PS1-layout */
        *(u32 *)((u8 *)obj + 0x1C) = 0; /* PS1-layout */
        *(u32 *)((u8 *)obj + 0x24) = 0; /* PS1-layout */
        *(u32 *)((u8 *)obj + 0x2C) = 0; /* PS1-layout */
        *(u32 *)((u8 *)obj + 0x30) = 0; /* PS1-layout */
        *(u32 *)((u8 *)obj + 0x34) = 0; /* PS1-layout */
        sc.vz = 0x300;
        sc.vy = 0x300;
        sc.vx = 0x300;
        ScaleMatrix((MATRIX *)((u8 *)obj + 0x18), &sc); /* PS1-layout */
        RotMatrixX(0x400, (MATRIX *)((u8 *)obj + 0x18)); /* PS1-layout */
        obj->f40 = 0x808080;
    } else {
        idx = 0;
        while (St11_hold_marker_stage_rows[idx].stage != Game_stage[0]) {
            if (St11_hold_marker_stage_rows[idx].stage < 0) {
                Pool_defer_classE0_free((u8 *)obj);
                return;
            }
            idx++;
        }
        obj->f00 |= 0x28;
        ((StgFx *)obj)->f22 = St11_hold_marker_kind_params[obj->f03][0];
        ((StgFx *)obj)->f23 = St11_hold_marker_kind_params[obj->f03][1];
        ((StgFx *)obj)->f24 = St11_hold_marker_kind_params[obj->f03][2];
        ((StgFx *)obj)->f26 = St11_hold_marker_kind_params[obj->f03][3];
        STG_SET_HALF_PAIR(obj->pos.z, obj->pos.w, 0x8080, 0x80); /* the store order of 0x18/0x1C/0x1E/0x20 is the one that matches */
        ((StgFx *)obj)->f1C = obj->f38.x;
        ((StgFx *)obj)->f1E = obj->f38.y;
        ((StgFx *)obj)->f20 = obj->f38.z;
        if (obj->f03 != 3) {
            ((StgFx *)obj)->f14 =
                ((((u32)(s32)St11_hold_marker_stage_rows[idx].clut_y << 6) | (u32)(St11_hold_marker_stage_rows[idx].clut_x / 16)) << 0x10) |
                (((u32)St11_hold_marker_stage_rows[idx].tpage_mode << 7) | ((u32)St11_hold_marker_stage_rows[idx].tpage_abr << 5) | St11_hold_marker_stage_rows[idx].tpage_base);
        } else {
            ((StgFx *)obj)->f14 =
                ((u32)St11_hold_marker_stage_rows[idx].tpage_mode << 7) | ((u32)St11_hold_marker_stage_rows[idx].tpage_abr << 5) | St11_hold_marker_stage_rows[idx].tpage_base | 0x3EC00000;
            *(u16 *)((u8 *)obj + 0x1E) = *(u16 *)((u8 *)obj + 0x1E) - *(u16 *)((u8 *)obj + 0x24); /* PS1-layout */
        }
    }
    obj->f10 = (s32)PS1_A(St11_hold_marker_f10_data);
    STG_SET_HALF_PAIR(obj->vel_z, obj->f4A, 0, 0);
    STG_SET_HALF_PAIR(obj->accel_x, obj->accel_y, 0, 0);
    obj->f08++;
}

void Stg_hold_marker_cycle_sprite_u(StgFx *fx);
/* Step 1 of the hold marker's f08 table (St11_hold_marker_handlers[1], after Stg_hold_marker_init): f08++ once the player's current selection
 * (D_800B5334) is this record. Every frame its point is f38 when f3 is 0, else the halfwords +0x1C/+0x1E/+0x20, and for f3
 * nonzero and not 3 it first steps the sprite (Stg_hold_marker_cycle_sprite_u); then it queues the marker at that point as a near
 * object (Nearobj_append_single). Same family as the
 * st0c and st10 copies (relocation-masked match). */
void Stg_hold_marker_wait_interact(StgRec *h) {
    StgFx *obj = (StgFx *)h;
    StgPos sp;

    if (D_800B5334 == PS1_A(obj)) {
        obj->f08++;
    }
    /* NEEDED (formlint plain variants): reread obj->f3 x2 cached in a new local of the field's own
     * type: 4 differing lines, size 236 -> 232 B.
     */
    if (obj->f3 == 0) {
        sp = obj->pos;
    } else {
        sp.x = obj->f1C;
        sp.y = obj->f1E;
        sp.z = obj->f20;
        sp.w = 0;
        if (obj->f3 != 3) {
            Stg_hold_marker_cycle_sprite_u(obj);
        }
    }
    Nearobj_append_single((u8 *)&sp, 0x28, 0, 0x8000, obj->pool_id, (u8 *)(StgRec *)obj + 0x48 /* PS1-layout */, 0x04000000, 0, 0x80);
}
