#include "common.h"
#include "ps1ptr.h"
#include "psyq/libgte.h"
#include "stgturn.h"
#include "stgmove.h"
#include "ovl/stgrec.h"
#include "ovl/titlectl.h"
#include "stgqueue.h"
#include "psyq/libc.h"
#include "scene.h"
#include "memmap.h"
#include "playerpos.h"
#include "plwork.h"
#include "objhdr.h"
#include "mojislot.h"
extern s8 Game_stage[];
void Camera_step_scene_script(void);
void Scene_step_script_record(void);
void Stg_leash_obj_hover(StgRec *);
extern u8 St10_spawn_list_0054[];
extern u8 St10_spawn_list_0084[];
void Scene_spawn_list(void *);
extern u8 St10_spawn_list_005C[];
void Pool_release_small_effect(u8 *arg0);
s16 Stg_near_move_speed(StgRec *, s32);
void Moji_work_stop_all(void);
s32 Moji_start_stage_message(s32, s32);
extern s8 Game_work;
void Stg_fx_spawn_kind5_at_pos(void *arg0);
void Pool_defer_class20_free(u8 *arg0);
extern u8 St10_pool_20_handler_rows[];
extern u8 St10_pool_40_handler_rows[];
extern u8 St10_pool_60_handlers[];
extern u8 St10_effect_kind_handlers[];
extern u8 St10_pool_C0_handlers[];
extern u8 St10_pool_E0_handlers[];
void Stg_install_kind_handlers(void);
void St10_idle_yass_area_entry(TitleCtl *h);
void St10_spawn_list_005C_once(TitleCtl *h);
void St10_spawn_list_0084_once(TitleCtl *h);
void St10_spawn_list_0054_once(TitleCtl *h);
void St10_idle_yass_area_entry_b(TitleCtl *h);
extern u8 St10_spawn_list_F98C_0[];
void St10_spawn_list_set_FF_F98C_0(TitleCtl *h);
extern u8 St10_spawn_list_F98C_4[];
void St10_spawn_list_set_FF_F98C_4(TitleCtl *h);
extern u8 St10_spawn_list_F9A4_0[];
void St10_spawn_list_set_FF_F9A4_0(TitleCtl *h);
void Stg_area_step_mark_done(TitleCtl *h);
extern u8 St10_spawn_list_F9BC_0[];
void St10_spawn_list_set_FF_F9BC_0(TitleCtl *h);
extern u8 St10_spawn_list_F9D4_0[];
void St10_spawn_list_set_FF_F9D4_0(TitleCtl *h);
s32 Stg_flag_1FF_set_areas_2_3(TitleCtl *h);
s32 Stg_flag_1FF_set_areas_4_5(TitleCtl *h);
extern u32 St10_scene_f04_handlers[];
void Stg_dispatch_f04(StgRec *arg0);
void Stg_step_camera_and_scene_scripts(StgHdlRec *arg0);
void St10_idle_yass_scene_cue(StgHdlRec *arg0);
void Stg_run_row_handler(StgHdlRec *arg0);
void Stg_actor_shadow_release(u8 *arg0);
extern u32 St10_near_actor_handlers[];
void Stg_near_actor_run(ObjHdr *arg0);
void Stg_near_actor_release(StgRec *arg0);
extern u32 St10_idle_state_handlers[];
void Stg_idle_run(StgRec *arg0);
extern u8 St10_idle_wait_delays[][16];
s32 Stg_near_stand_anim(s32);
void Stg_idle_wait_start(StgRec *arg0);
s32 Stg_near_action_anim(s32);
void Stg_idle_wait(StgRec *arg0);
void Stg_idle_action_end(StgRec *arg0);
void Stg_idle_anim_wait(StgRec *arg0);
extern u32 St10_near_mode1_state_handlers[];
void Stg_near_mode1_run(StgRec *arg0);
void Stg_near_mode1_begin(StgRec *arg0);
extern u8 St10_near_mode1_delays[][16];
extern u8 St10_near_mode1_action_choices[];
s32 Stg_near_walk_anim(u8);
extern u8 St10_near_mode1_turn_delays[];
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
extern u32 St10_near_mode2_state_handlers[];
void Stg_near_mode2_run(StgRec *arg0);
void Stg_near_mode2_begin(StgRec *arg0);
extern u8 St10_near_mode2_delays[][16];
extern u8 St10_near_mode2_action_choices[];
void Stg_near_mode2_pick(StgRec *arg0);
void Stg_near_mode2_wait(StgRec *arg0);
void Stg_near_mode2_turn_around(StgRec *arg0);
void Stg_near_mode2_blocked_wait(StgRec *arg0);
extern u32 St10_wander_state_handlers[];
void Stg_wander_run(StgRec *arg0);
void Stg_wander_init(StgRec *arg0);
void Stg_wander_wait(StgRec *arg0);
void Stg_wander_circle(StgRec *arg0);
void Stg_wander_turn(StgRec *arg0);
void Stg_wander_turn_away(StgRec *arg0);
extern u32 St10_near_mode4_step_handlers[];
void Stg_near_mode4_run(StgRec *arg0);
void Player_post_request(s32, s32, s32, s32);
void Stg_near_mode4_face_begin(StgRec *arg0);
extern u32 D_80098A58;
extern s8 D_800987B0[];
void Stg_near_mode4_face_track(StgRec *arg0);
void Stg_near_mode4_face_anim_wait(StgRec *arg0);
u8 Stg_near_face_skip_turn_back(StgRec *);
void Stg_near_mode4_face_end(StgRec *arg0);
extern u32 St10_near_mode5_step_handlers[];
void Stg_near_mode5_run(StgRec *arg0);
void Stg_near_mode5_face_begin(StgRec *arg0);
void Stg_near_mode5_face_track(StgRec *arg0);
void Stg_near_mode5_face_end(StgRec *arg0);
extern u32 St10_near_mode6_step_handlers[];
void Stg_near_mode6_run(StgRec *arg0);
void Stg_near_mode6_begin(StgRec *arg0);
void Stg_near_mode6_behind_wait(StgRec *arg0);
void Stg_near_mode6_behind_end(StgRec *arg0);
extern u32 St10_near_mode7_step_handlers[];
void Stg_near_mode7_run(StgRec *arg0);
u32 Camera_is_blending(void);
void Stg_near_mode7_request_post(StgRec *arg0);
s32 Camera_move_end_scene_restore(void);
void Stg_near_mode7_face_track(StgRec *arg0);
void Stg_near_mode7_play_wait(StgRec *arg0);
extern u8 D_800B51B9;
extern u8 D_800B51BA;
void Stg_near_mode7_face_end(StgRec *arg0);
extern u32 St10_near_mode8_step_handlers[];
void Stg_near_mode8_run(StgRec *arg0);
void Stg_near_mode8_face_begin(StgRec *arg0);
void Stg_near_mode8_face_track(StgRec *arg0);
void Stg_near_mode8_face_end(StgRec *arg0);
extern u32 D_800B5334;
void Stg_near_selected_mode_set(StgRec *arg0);
extern u8 St10_near_walk_speeds[];
extern u32 St10_watcher_handlers[];
void St10_dispatch_watcher(ObjHdr *arg0);
void St10_defer_record_3C0_free_5068(StgRec *arg0);
void Stg_set_slot2_flag(u8 *arg0, u8 arg1);
void Stg_set_slot01_flags(u8 *arg0, u8 arg1);
extern u32 St10_npc_rise_away_handlers[];
void Stg_npc_rise_away_run(ObjHdr *arg0);
void St10_defer_record_3C0_free_65FC(u8 *arg0);
void St10_defer_record_3C0_free_7B88(u8 *arg0);
void Stg_leash_obj_wander(StgRec *arg0);
void Stg_leash_obj_release(StgRec *arg0);
void Stg_leash_obj_pick_wander(StgRec *arg0);
void St10_defer_record_3C0_free_8C48(StgRec *arg0);
void Stg_walker_enter_step(StgRec *arg0);
extern u32 St10_homing_shot_states[];
void Stg_dispatch_homing_shot_state(ObjHdr *arg0);
void Stg_idle_homing_shot_2(StgRec *arg0);
void Stg_play_sound_144_at_pos(StgRec *arg0);
void Stg_homing_shot_launch_sound_141(StgRec *arg0);
void Stg_idle_homing_shot_sound_0(StgRec *arg0);
void Stg_homing_shot_delayed_sound_142(StgRec *arg0);
void St10_spawn_kind5_effect_at_pos_A380(StgRec *arg0);
void St10_spawn_kind5_effect_at_pos_A3A0(StgRec *arg0);
extern u32 St10_sprite_drop_states[];
void Stg_sprite_drop_run(ObjHdr *arg0);
void Stg_sprite_drop_set_end_fx_kind7(StgRec *arg0, StgFx *arg1);
void Stg_sprite_drop_set_end_fx_kind3(StgRec *arg0, StgFx *arg1);
extern u32 St10_tile_cube_handlers[];
void Stg_dispatch_tile_cube_state(ObjHdr *arg0);
void Stg_idle_tile_cube_5(StgRec *arg0);
void Stg_idle_tile_cube_6(StgRec *arg0);
extern u32 St10_event_object_mode_handlers[];
void Stg_event_object_run(StgRec *arg0);
void Stg_flag_681_set(u8 arg0, u8 arg1);
extern u32 St10_award_a_handlers[];
void Stg_award_a_run(ObjHdr *arg0);
void Pool_defer_classE0_free(u8 *);
void Stg_award_a_end(StgRec *arg0);
extern u32 St10_award_a_mode_handlers[];
void Stg_award_a_state_run(StgRec *arg0);
void Stg_award_b_end(StgRec *arg0);
s32 Actor_end_check(u8 *);
void Actor_work_clear(u8 *);
extern u32 St10_hold_marker_set_flags[];
extern u32 St10_hold_marker_message_ids[];

/* Switch on f09 (pl is Player_work).
 * Case 0: when Actor_end_check(pl) is nonzero: pl->kind = 3, pl->f09 = 0, the word at pl+0xC = 0, f09++.
 * Case 1: pl->f448 = 0x34, state = 0, f09++.
 * Case 2: when state is 0x11 or more: state = 0, f00 &= 0xFD, f09++; otherwise state++.
 * Case 3: when pl->fA7 is negative: Moji_start_row_message(2, 0, St10_hold_marker_message_ids[f03], 0); when f03 is 0: f00 |= 2 and f38 = (pl pos.x, pos.y - 0xC8, pos.z); then f09++.
 * Case 4: when D_80098A58 has mask 0x08000000: when f03 is 0, the 8 words at 0x18 are set (words 0, 2, 4 = 0x1000, the other five 0) and ScaleMatrix(m, (0x400, 0x400, 0x400)), RotMatrixZ(0, m), RotMatrixY(state << 4, m), RotMatrixX(0, m) follow; then, whether or not f03 was 0, state += 0xA. Otherwise (mask clear): when f03 is 0, pl->f448 = 0x35 and f09++, otherwise f09 = 0xA; f00 &= 0xFD.
 * Case 5: when pl->fA7 is negative: f09 = 0xA.
 * Case 10: Sce_flag_set(St10_hold_marker_set_flags[f03]); Actor_work_clear(pl); pl->f184 = 0; pl->f00 |= 2; Pool_defer_classE0_free(obj). */
void Stg_hold_marker_hold_player(StgRec *obj) {
    PL_WORK *pl = (PL_WORK *)Player_work;
    VECTOR sc;
    u32 *m;

    switch (obj->f09) {
    case 0:
        if (Actor_end_check((u8 *)pl) != 0) {
            pl->kind = 3;
            pl->f09 = 0;
            STG_SET_BYTE_QUAD(pl->f0C, pl->f0D, pl->f0E, pl->f0F, 0, 0, 0, 0);
            obj->f09 = obj->f09 + 1;
        }
        break;
    case 1:
        pl->f448 = 0x34;
        obj->state = 0;
        obj->f09 = obj->f09 + 1;
        break;
    case 2:
        if (obj->state >= 0x11U) {
            /* f09 and f00 are read into locals first so the loads come in the original's order (f09, then f00) */
            u8 n = obj->f09 + 1;
            u32 fl = obj->f00;
            obj->state = 0;
            obj->f00 = fl & 0xFD;
            obj->f09 = n;
        } else {
            obj->state = obj->state + 1;
        }
        break;
    case 3:
        if (pl->fA7 < 0) {
            Moji_start_row_message(2, 0, St10_hold_marker_message_ids[obj->f03], 0);
            if (obj->f03 == 0) {
                obj->f00 |= 2;
                obj->f38.x = pl->pos.x;
                obj->f38.y = pl->pos.y - 0xC8;
                obj->f38.z = pl->pos.z;
            }
            obj->f09 = obj->f09 + 1;
        }
        break;
    case 4:
        if (D_80098A58 & 0x08000000) {
            if (obj->f03 == 0) {
                m = (u32 *)((u8 *)obj + 0x18) /* PS1-layout */;
                /* the matrix is cleared as eight words in this order (0, 2, 4, 1, 3, 5, 6, 7): typed MATRIX halfword stores change 24 listing lines and shrink the function by 16 bytes */
                m[0] = 0x1000;
                m[2] = 0x1000;
                m[4] = 0x1000;
                m[1] = 0;
                m[3] = 0;
                m[5] = 0;
                m[6] = 0;
                m[7] = 0;
                sc.vz = 0x400;
                sc.vy = 0x400;
                sc.vx = 0x400;
                ScaleMatrix((MATRIX *)m, &sc);
                RotMatrixZ(0, (MATRIX *)m);
                RotMatrixY((u32)obj->state << 4, (MATRIX *)m);
                RotMatrixX(0, (MATRIX *)m);
            }
            obj->state = obj->state + 0xA;
        } else {
            if (obj->f03 == 0) {
                pl->f448 = 0x35;
                obj->f09 = obj->f09 + 1;
            } else {
                obj->f09 = 0xA;
            }
            obj->f00 &= 0xFD;
        }
        break;
    case 5:
        if (pl->fA7 < 0) {
            obj->f09 = 0xA;
        }
        break;
    case 10:
        Sce_flag_set(St10_hold_marker_set_flags[obj->f03]);
        Actor_work_clear((u8 *)pl);
        pl->f184 = 0;
        pl->f00 |= 2;
        Pool_defer_classE0_free((u8 *)obj);
        break;
    }
}

/* f22 = (halfword at scratchpad 0x2 << 3) & 0x60. */
void Stg_hold_marker_cycle_sprite_u(StgFx *fx) {
    u32 t = *(u16 *)MEMMAP_PTR(SCRATCHPAD(0x2));
    t = t << 3;
    fx->f22 = t & 0x60;
}

extern u32 St10_puff_emitters[];
extern u32 St10_puff_particles[];

/* Calls St10_puff_emitters[f03](obj) when f0D is 0, otherwise St10_puff_particles[f03](obj).
 * The puff effect's step: emitter types (Stg_puff_emit_*) while f0D is 0, particle types (Stg_puff_particle_*) after. */
void Stg_puff_fx_step(ObjHdr *obj) {
    if (((StgRec *)obj)->f0D == 0) {
        PS1_FN(StgFn, St10_puff_emitters[((StgRec *)obj)->f03])((StgRec *)obj);
    } else {
        PS1_FN(StgFn, St10_puff_particles[((StgRec *)obj)->f03])((StgRec *)obj);
    }
}

/* The effect-record steps below are entries of the tables D_80137AB0/C0 (called as StgFn, taking a StgRec); the record is an effect record (StgFx). */
#define FX(r) ((StgFx *)(r))
/* Step of a short-lived spark effect record (called by the pool dispatcher Effect_step_stage_pool once a frame): on each update while its age f09 is below 7 it tests
 * (f09 & 3) == 0; when that passes and Pool_take_small_effect returns a free record (non-NULL), it copies its position words,
 * colour (f0C) and owner bytes into it as a kind-3 trail record living 8 frames (f0E) with the fixed colour words 0x3D48004E / 0x2E404040, a start
 * brightness of 0x20 and a size of 1 or 2; the age advances by rand() & 1 a frame, and once f09 >= 7 the record frees itself (Pool_release_small_effect).
 * The same function as st05's Stg_puff_emit_short (identical asm: tools/families.py). */
void Stg_puff_emit_short(StgRec *rec) {
    StgFx *child;
    u32 age = FX(rec)->f09; /* frames the record has lived (f09) */

    if (age < 7) {
        if ((age & 3) == 0) {
            child = (StgFx *)Pool_take_small_effect();
            if (child != NULL) {
                child->flag = 3;
                child->kind = FX(rec)->kind;
                child->f3 = FX(rec)->f3;
                child->f0C = FX(rec)->f0C;
                child->f0D = 1;
                child->f0E = 8;
                child->f20 = FX(rec)->f20;
                child->f1C = FX(rec)->f1C;
                child->f1E = FX(rec)->f1E;
                child->f14 = 0x3D48004E;
                child->f18 = 0x2E404040;
                child->f22 = 0x20;
                child->f23 = 0;
                child->f24 = (rand() & 1) + 1;
            }
        }
        FX(rec)->f09 += rand() & 1;
    } else {
        Pool_release_small_effect((u8 *)rec);
    }
}

/* The effect-record steps below are entries of the tables D_80137AB0/C0 (called as StgFn, taking a StgRec); the record is an effect record (StgFx). */
#define FX(r) ((StgFx *)(r))
/* A third spark step with a life count (f0E, a signed byte of frames left; an odd/even count picks the drift): while it is above 0, every 3rd count the brightness f22 (below 0x80) rises by 0x20;
 * the position words f1C and f20 each drift by a random 0 or 1, f1E falls by 1 or 2 (the count's parity) plus a random 0 or 1, and on an even count the size f24 grows by 1; the word f18 steps by -0x20202
 * and the count falls by 1. At 0 or below the record frees itself (Pool_release_small_effect).
 * The same function as st05's Stg_puff_particle_short (identical asm: tools/families.py). */
void Stg_puff_particle_short(StgRec *rec) {
    s8 life = FX(rec)->f0E; /* signed byte local: an s32 gives 300 B (9 differing lines) instead of 316 B */

    if (life > 0) {
        if (life % 3 == 0 && FX(rec)->f22 < 0x80) {
            FX(rec)->f22 += 0x20;
        }
        FX(rec)->f1C += rand() & 1;
        FX(rec)->f20 += rand() & 1;
        if ((FX(rec)->f0E & 1) == 0) {
            FX(rec)->f1E -= 2 + (rand() & 1);
        } else {
            FX(rec)->f1E -= 1 + (rand() & 1);
        }
        if ((FX(rec)->f0E & 1) == 0) {
            FX(rec)->f24 += 1;
        }
        FX(rec)->f18 += 0xFFFDFDFE;
        FX(rec)->f0E--;
    } else {
        Pool_release_small_effect((u8 *)rec);
    }
}

/* The same step with a longer life (age f09 below 0x30; each update tests (f09 & 0xF) == 0, and only when that passes and
 * Pool_take_small_effect returns a free record is a trail record made): the new kind-3 record lives 0x10 frames, its position is the parent's plus a random
 * 0..3 on each axis, its size is 2 or 3, and the age advances by 0..3 a frame.
 * The same function as st05's Stg_puff_emit_long (identical asm: tools/families.py). */
void Stg_puff_emit_long(StgRec *rec) {
    StgFx *child;
    s32 r;
    u32 age = FX(rec)->f09; /* frames the record has lived (f09) */

    if (age < 0x30) {
        if ((age & 0xF) == 0) {
            child = (StgFx *)Pool_take_small_effect();
            if (child != NULL) {
                child->flag = 3;
                child->kind = FX(rec)->kind;
                child->f3 = FX(rec)->f3;
                child->f0C = FX(rec)->f0C;
                child->f0D = 1;
                child->f0E = 0x10;
                child->f20 = FX(rec)->f20 + (rand() & 3);
                child->f1C = FX(rec)->f1C + (rand() & 3);
                r = rand();
                child->f1E = FX(rec)->f1E + (r & 3);
                child->f14 = 0x3D48004E;
                child->f18 = 0x2E404040;
                child->f22 = 0x20;
                child->f23 = 0;
                child->f24 = (rand() & 1) + 2;
            }
        }
        FX(rec)->f09 += rand() & 3;
    } else {
        Pool_release_small_effect((u8 *)rec);
    }
}

/* The effect-record steps below are entries of the tables D_80137AB0/C0 (called as StgFn, taking a StgRec); the record is an effect record (StgFx). */
#define FX(r) ((StgFx *)(r))
/* Step of a kind-3 trail record: f0E is its remaining life in frames. While it is above 0, every frame the position words f1C and f20 drift by a random 0 or 1 and f1E falls by
 * 1 or 2 plus a random 0 or 1 (2 on even lives, 1 on odd); on every 6th life (life % 6 == 0) the brightness f22 first grows by 0x20 while it is below 0x80; the size f24 grows on
 * even lives, the colour word f18 goes darker by 0x20202 and the life counts down. When the signed life byte is <= 0 the record frees itself (Pool_release_small_effect).
 * The same function as st05's Stg_puff_particle_long (identical asm: tools/families.py). */
void Stg_puff_particle_long(StgRec *rec) {
    s8 life = FX(rec)->f0E; /* signed byte: the sign test and the `% 6` narrow to a byte in the original (s32 gives 304 B) */

    if (life > 0) {
        if (life % 6 == 0 && FX(rec)->f22 < 0x80) {
            FX(rec)->f22 += 0x20;
        }
        FX(rec)->f1C += rand() & 1;
        FX(rec)->f20 += rand() & 1;
        if ((FX(rec)->f0E & 1) == 0) {
            FX(rec)->f1E += -2 - (rand() & 1);
        } else {
            FX(rec)->f1E += -1 - (rand() & 1);
        }
        if ((FX(rec)->f0E & 1) == 0) {
            FX(rec)->f24 += 1;
        }
        FX(rec)->f18 += -0x20202;
        FX(rec)->f0E--;
    } else {
        Pool_release_small_effect((u8 *)rec);
    }
}

/* Does nothing unless f0F is 1. Then, when f09 has none of the bits of mask 0x07 set: fx = Pool_take_small_effect(); when it is non-null: fx->kind = 3; f2, f3, f0C, f0F copied from obj; f0D = 1; f0E = 0x40 - (rand() & 0xF); f1C = obj's f1C - (rand() & 0x7F); f20 likewise; f1E copied; f14 = 0x3D48004E; f18 = 0x2E404040; f22 = 0x20; f23 = 0; f24 = (rand() & 0x3F) + 0xDC. In either case f09 += rand() & 3. */
void Stg_puff_emit_continuous(StgRec *r) {
    StgFx *obj = (StgFx *)r;
    StgFx *fx;

    if (obj->f0F == 1) {
        if (!(obj->f09 & 7)) {
            fx = (StgFx *)Pool_take_small_effect();
            if (fx != NULL) {
                fx->flag = 3;
                fx->kind = obj->kind;
                fx->f3 = obj->f3;
                fx->f0C = obj->f0C; /* f0C copied before the f0D store: store order kept for the match */
                fx->f0D = 1;
                fx->f0E = 0x40 - (rand() & 0xF);
                fx->f0F = obj->f0F;
                fx->f1C = obj->f1C - (rand() & 0x7F);
                fx->f20 = obj->f20 - (rand() & 0x7F);
                fx->f1E = obj->f1E; /* f1E before f14/f18: store order kept for the match */
                fx->f14 = 0x3D48004E;
                fx->f18 = 0x2E404040;
                fx->f22 = 0x20;
                fx->f23 = 0;
                fx->f24 = (rand() & 0x3F) + 0xDC;
            }
        }
        obj->f09 += rand() & 3;
    }
}

/* The record func_8011408C steps (a falling debris piece: PS1-layout, 0x26 bytes seen): a life counter at 0xE, a word at 0x18 and four halfwords at 0x1C..0x24. */
typedef struct {
    u8 pad00[0x0E];
    s8 life;    /* 0x0E */
    u8 pad0F[0x09];
    s32 f18;    /* 0x18 */
    u16 f1C;    /* 0x1C */
    u16 f1E;    /* 0x1E */
    u16 f20;    /* 0x20 */
    u8 pad22[2];
    u16 f24;    /* 0x24 */
} Stg114Debris;
PS1_LAYOUT(Stg114Debris, 0x28);
/* When life is above 0: f1C -= rand() & 7; f20 -= rand() & 7; f1E = f1E - 0xA - (rand() & 7); life--; f24 += 2; f18 += 0xFFFEFEFF. Otherwise Pool_release_small_effect(h). */
void Stg_puff_particle_fast(StgRec *h) {
    Stg114Debris *debris = (Stg114Debris *)h; /* PS1-layout */

    if (debris->life > 0) {
        debris->f1C = debris->f1C - (rand() & 7);
        debris->f20 = debris->f20 - (rand() & 7);
        debris->f1E = (u16)(debris->f1E - 0xA) - (rand() & 7); /* the narrow cast of the first step keeps cc1 from folding 0xA into the random term */
        debris->life--;
        debris->f24 += 2;
        debris->f18 += 0xFFFEFEFF;
        return;
    }
    Pool_release_small_effect((u8 *)h);
}

/* A spawner: makes kind-3 copies of this record at random offsets from pool records (Pool_take_small_effect)
 * until its count f09 reaches 7, and frees itself (Pool_release_small_effect) when done.
 * The same function as st05's Stg_puff_emit_burst (identical asm: tools/families.py). */
void Stg_puff_emit_burst(StgRec *obj) {
    StgFx *fx; /* every use of obj is cast: a StgFx * local copy of it lands in s2 (308 B, 17 differing lines) */

    if (((StgFx *)obj)->f09 < 7U) {
        if (!(((StgFx *)obj)->f09 & 3)) {
            fx = (StgFx *)Pool_take_small_effect();
            if (fx != NULL) {
                fx->flag = 3;
                fx->kind = ((StgFx *)obj)->kind;
                fx->f3 = ((StgFx *)obj)->f3;
                fx->f0C = ((StgFx *)obj)->f0C; /* f0C copied before the f0D store: store order kept for the match */
                fx->f0D = 1;
                fx->f0E = ((StgFx *)obj)->f0E - (rand() & 0xF);
                fx->f0F = ((StgFx *)obj)->f0F;
                fx->f1C = ((StgFx *)obj)->f1C - (rand() & 0x3F);
                fx->f20 = ((StgFx *)obj)->f20 - (rand() & 0x3F);
                fx->f1E = ((StgFx *)obj)->f1E;
                fx->f14 = 0x3D48004E;
                fx->f18 = 0x2E404040;
                fx->f22 = 0x20;
                fx->f23 = 0;
                fx->f24 = (rand() & 0x1F) + 0xA0;
            }
        }
        ((StgFx *)obj)->f09 += rand() & 1;
        return;
    }
    Pool_release_small_effect((u8 *)obj);
}

/* When the signed byte at f0E is above 0: f1C -= rand() & 3; f20 -= rand() & 3; f1E -= f0F + (rand() & 3); f0E--; f24 += 2; f18 += 0xFFFEFEFF. Otherwise Pool_release_small_effect(obj). */
void Stg_puff_particle_burst(StgRec *obj) {
    if (*(s8 *)&((StgFx *)obj)->f0E > 0) {
        ((StgFx *)obj)->f1C = ((StgFx *)obj)->f1C - (rand() & 3);
        ((StgFx *)obj)->f20 = ((StgFx *)obj)->f20 - (rand() & 3);
        ((StgFx *)obj)->f1E = ((StgFx *)obj)->f1E - (((StgFx *)obj)->f0F + (rand() & 3));
        ((StgFx *)obj)->f0E--;
        ((StgFx *)obj)->f24 += 2;
        ((StgFx *)obj)->f18 += 0xFFFEFEFF;
        return;
    }
    Pool_release_small_effect((u8 *)obj);
}

extern u32 St10_sprite_fx_handlers[];

/* Runs the state handler of a stage record: calls the function that the table St10_sprite_fx_handlers holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void St10_dispatch_sprite_fx(ObjHdr *hdr) {
    StgRec *obj = (StgRec *)hdr;
    PS1_FN(StgFn, St10_sprite_fx_handlers[obj->f08])(obj);
}

INCLUDE_RODATA("asm/us/ovl/st10/nonmatchings/text_8010DFB8", St10_sprite_fx_case3_f24_bytes);

INCLUDE_RODATA("asm/us/ovl/st10/nonmatchings/text_8010DFB8", St10_sprite_fx_case3_f0C_bytes);
