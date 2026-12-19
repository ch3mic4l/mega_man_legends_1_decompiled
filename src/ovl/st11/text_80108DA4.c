#include "common.h"
#include "ps1ptr.h"
#include "psyq/libgte.h"
#include "psyq/libgpu.h"
#include "stgturn.h"
#include "stgmove.h"
#include "ovl/stgrec.h"
#include "psyq/libc.h"
#include "memmap.h"
#include "scene.h"
#include "playerpos.h"
#include "plwork.h"
#include "objhdr.h"
#include "mojislot.h"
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
extern s8 D_800C1B10;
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
void Stg_sprite_fx_fade_shrink(StgRec *arg0);
extern u32 St11_tile_cube_handlers[];
void Stg_dispatch_tile_cube_state(ObjHdr *arg0);
void Stg_idle_tile_cube_5(StgRec *arg0);
void Stg_idle_tile_cube_6(StgRec *arg0);
extern u32 St11_hold_marker_set_flags[];
extern u32 St11_hold_marker_message_ids[];
s32 Actor_end_check(u8 *);
void Actor_work_clear(u8 *);
void Pool_defer_classE0_free(u8 *);
#define W18(r, off) (*(u32 *)((u8 *)(r) + (off))) /* PS1-layout: the matrix words at 0x18..0x34 */
/*
 * Step table (f09) of a stage event that takes hold of the player: step 0 waits until the player can be taken over
 * (Actor_end_check), sets the player's kind to 3 and clears its state bytes; 1 starts the player's pose 0x34 (f448); 2 waits 0x10
 * frames; 3 waits for the pose to end (fA7 < 0), plays a sound (Moji_start_row_message) and, for the main instance (f03 == 0), shows a
 * marker 0xC8 above the player; 4 spins the marker's matrix (scaled 0x400, yaw from the frame counter) while the button bit
 * 27 of D_80098A58 is held, then starts the player's pose 0x35; 5 waits for that pose to end; 10 plays a sound
 * (Sce_flag_set), gives the player back (Actor_work_clear, f184 = 0) and frees the event. What the event is in the stage was not seen.
 */
void Stg_hold_marker_hold_player(StgRec *evt) {
    PL_WORK *pl = (PL_WORK *)Player_work;
    MATRIX *m;
    VECTOR scale;

    switch (evt->f09) {
    case 0:
        if (Actor_end_check((u8 *)pl) != 0) {
            pl->kind = 3;
            pl->f09 = 0;
            STG_SET_BYTE_QUAD(pl->f0C, pl->f0D, pl->f0E, pl->f0F, 0, 0, 0, 0);
            evt->f09 = evt->f09 + 1;
        }
        break;
    case 1:
        pl->f448 = 0x34;
        evt->state = 0;
        evt->f09 = evt->f09 + 1;
        break;
    case 2:
        if (evt->state > 0x10) {
            evt->f00 &= 0xFD;
            evt->state = 0;
            evt->f09++;
        } else {
            evt->state = evt->state + 1;
        }
        break;
    case 3:
        if (pl->fA7 < 0) {
            Moji_start_row_message(2, 0, St11_hold_marker_message_ids[evt->f03], 0);
            if (evt->f03 == 0) {
                evt->f00 |= 2;
                evt->f38.x = pl->pos.x;
                evt->f38.y = pl->pos.y - 0xC8;
                evt->f38.z = pl->pos.z;
            }
            evt->f09 = evt->f09 + 1;
        }
        break;
    case 4:
        if (D_80098A58 & 0x08000000) {
            if (evt->f03 == 0) {
                m = (MATRIX *)((u8 *)evt + 0x18); /* PS1-layout */
                W18(evt, 0x18) = 0x1000;
                W18(evt, 0x20) = 0x1000;
                W18(evt, 0x28) = 0x1000;
                W18(evt, 0x1C) = 0;
                W18(evt, 0x24) = 0;
                W18(evt, 0x2C) = 0;
                W18(evt, 0x30) = 0;
                W18(evt, 0x34) = 0;
                scale.vz = 0x400;
                scale.vy = 0x400;
                scale.vx = 0x400;
                ScaleMatrix(m, &scale);
                RotMatrixZ(0, m);
                RotMatrixY(evt->state << 4, m);
                RotMatrixX(0, m);
            }
            evt->state = evt->state + 0xA;
        } else {
            if (evt->f03 == 0) {
                pl->f448 = 0x35;
                evt->f09 = evt->f09 + 1;
            } else {
                evt->f09 = 0xA;
            }
            evt->f00 &= 0xFD;
        }
        break;
    case 5:
        if (pl->fA7 < 0) {
            evt->f09 = 0xA;
        }
        break;
    case 10:
        Sce_flag_set(St11_hold_marker_set_flags[evt->f03]);
        Actor_work_clear((u8 *)pl);
        pl->f184 = 0;
        pl->f00 |= 2;
        Pool_defer_classE0_free((u8 *)evt);
        break;
    }
}

/* f22 = (the halfword at scratchpad 0x2 << 3) & 0x60. */
void Stg_hold_marker_cycle_sprite_u(StgFx *fx) {
    u32 t = *(u16 *)MEMMAP_PTR(SCRATCHPAD(0x2));
    t = t << 3;
    fx->f22 = t & 0x60;
}

extern u32 St11_vram_strip_scroll_handlers[];

/* Runs the state handler of a stage record: calls the function that the table St11_vram_strip_scroll_handlers holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void St11_dispatch_vram_strip_scroll(ObjHdr *hdr) {
    StgRec *obj = (StgRec *)hdr;
    PS1_FN(StgFn, St11_vram_strip_scroll_handlers[obj->f08])(obj);
}

/* Slot 0 of the VRAM strip scroller's state table St11_vram_strip_scroll_handlers (slot 1 Stg_vram_strip_scroll): f09 = 0; state = 0; f0B = 0; f08++. */
void Stg_vram_strip_scroll_init(StgRec *obj) {
    obj->f09 = 0;
    obj->state = 0;
    obj->f0B = 0;
    obj->f08++;
}

/* One 12-byte scroll configuration row. */
typedef struct {
    s16 x0, y0, x1, y1;
    u8 step, pad;
    u16 flag;
} St11ScrollRow;
PS1_LAYOUT(St11ScrollRow, 12);
typedef struct { u8 pad[0x88]; u32 ot; } St11ScrollDB;
PS1_LAYOUT(St11ScrollDB, 0x8c);
extern St11ScrollRow St11_vram_strip_scroll_rows[];
extern u32 D_80098934[];

/* Texture scroll step: copy of st09 Stg_vram_strip_scroll (see there); functest st14_Stg_vram_strip_scroll runs all four.
 * Slot 1 of the scroll record's two-entry table St11_vram_strip_scroll_handlers: scrolls two VRAM texture strips by its phase while the row's scene flag is set. */
void Stg_vram_strip_scroll(StgRec *rec) {
    s32 row_index = rec->f03;
    s32 phase = rec->state;
    u32 *ot;
    DR_MOVE *move;
    RECT rect;
    if (!Sce_flag_test(St11_vram_strip_scroll_rows[row_index].flag)) return;
    if ((s8)rec->f0C != 2) {
        *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x70)) += sizeof(*move); move = PS1_P(DR_MOVE, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x70)) - sizeof(*move));
        rect.x = St11_vram_strip_scroll_rows[row_index].x0; rect.y = St11_vram_strip_scroll_rows[row_index].y0 + phase; rect.w = 16; rect.h = 64 - phase;
        SetDrawMove(move, &rect, St11_vram_strip_scroll_rows[row_index].x0, St11_vram_strip_scroll_rows[row_index].y0 - 64);
        ot = &PS1_P(St11ScrollDB, D_80098934[0])->ot; addPrim(ot, move);
        if (phase) {
            *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x70)) += sizeof(*move); move = PS1_P(DR_MOVE, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x70)) - sizeof(*move));
            rect.y = St11_vram_strip_scroll_rows[row_index].y0; rect.h = phase;
            SetDrawMove(move, &rect, St11_vram_strip_scroll_rows[row_index].x0, St11_vram_strip_scroll_rows[row_index].y0 - phase);
            ot = &PS1_P(St11ScrollDB, D_80098934[0])->ot; addPrim(ot, move);
        }
    }
    phase >>= 1;
    if ((s8)rec->f0C != 1) {
        *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x70)) += sizeof(*move); move = PS1_P(DR_MOVE, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x70)) - sizeof(*move));
        rect.x = St11_vram_strip_scroll_rows[row_index].x1; rect.y = St11_vram_strip_scroll_rows[row_index].y1 + phase; rect.w = 8; rect.h = 32 - phase;
        SetDrawMove(move, &rect, St11_vram_strip_scroll_rows[row_index].x1, St11_vram_strip_scroll_rows[row_index].y1 - 32);
        ot = &PS1_P(St11ScrollDB, D_80098934[0])->ot; addPrim(ot, move);
        if (phase) {
            *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x70)) += sizeof(*move); move = PS1_P(DR_MOVE, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x70)) - sizeof(*move));
            rect.y = St11_vram_strip_scroll_rows[row_index].y1; rect.h = phase;
            SetDrawMove(move, &rect, St11_vram_strip_scroll_rows[row_index].x1, St11_vram_strip_scroll_rows[row_index].y1 - phase);
            ot = &PS1_P(St11ScrollDB, D_80098934[0])->ot; addPrim(ot, move);
        }
    }
    if (rec->f0B) rec->state = (rec->state + St11_vram_strip_scroll_rows[row_index].step) & 0x3f;
    else rec->state = (rec->state - St11_vram_strip_scroll_rows[row_index].step) & 0x3f;
}
