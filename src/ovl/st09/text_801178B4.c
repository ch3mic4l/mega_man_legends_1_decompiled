#include "common.h"
#include "nearobj.h"
#include "ps1ptr.h"
#include "ovl/stgrec.h"
#include "ovl/stgspawnpass.h"
#include "ovl/stgwatch.h"
#include "stgqueue.h"
#include "scene.h"
#include "memmap.h"
#include "objhdr.h"
#include "psyq/libc.h"
#include "psyq/libgte.h"
#include "psyq/libgpu.h"
#include "gte.h"
#include "stagedata.h"
#include "stgmodel.h"
#include "actorhelpers.h"
#include "plwork.h"
#include "playerpos.h"
#include "gamehelpers.h"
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
void Stg_sprite_fx_fade_shrink(StgRec *arg0);
extern u32 St09_block_pair_handlers[];
void Stg_dispatch_block_pair_cycle(StgRec *arg0);
void Stg_idle_block_pair_2(StgRec *arg0);
void Stg_idle_block_pair_3(StgRec *arg0);
extern u32 St09_three_tile_offset_handlers[];
void St09_dispatch_three_tile_trigger_offsets(ObjHdr *arg0);
extern u32 St09_vram_strip_scroll_handlers[];
void St09_dispatch_vram_strip_scroll(ObjHdr *arg0);
void Stg_vram_strip_scroll_init(StgRec *arg0);
extern u32 St09_watch_handlers[];
void St09_dispatch_watch(ObjHdr *arg0);
void Stg_watch_update(StgRec *);
extern u32 St09_watch_lists_by_stage[];
extern u8 St09_watch_spawn_pairs[];
extern u8 St09_watch_first_spawn_id;

/* Game_stage seen as a member of a one-byte record (PS1-layout): a member access is reloaded after the stores below, a plain read of the scalar is kept
 * in a register from the first use. The overlay now shares an array declaration for the spawn pass; this existing member view is retained here. */
typedef struct { s8 v; } Stage1;
PS1_LAYOUT(Stage1, 1);

/* The Stg_watch_init family (same asm, tools/families.py --extent; m7-extfam1 r1): also st13. */
/* Init: f00 = 1, bytes +0x1C and +0x1D = -1, pos word = St09_watch_lists_by_stage[Game_stage.v] indexed by D_800C1B61[0], word +0x18 = 0, byte pair St09_watch_spawn_pairs/St09_watch_first_spawn_id = -1/0xFF. Then calls Sce_flag_clear by stage (0: 0x630, 9 and 14: 0x610, 19: 0x620, 20: 0x609, 26: 0x605, 29: 0x604; other stages none), sets f08 = 1 and calls Stg_watch_update. */
void Stg_watch_init(StgRec *r) {
    /* PS1-layout: the word at 0x18 and the bytes 0x1C and 0x1D of the record; the -1 stores are s8 so that they stay apart from the 0xFF below (u8 shares one register) */
    r->f00 = 1;
    *((s8 *)r + 0x1D) = -1;
    *((s8 *)r + 0x1C) = -1;
    *(u32 *)&r->pos = PS1_P(u32, St09_watch_lists_by_stage[((Stage1 *)&Game_stage)->v])[D_800C1B61[0]];
    STG_SET_HALF_PAIR(r->pos.z, r->pos.w, 0, 0);
    *(s8 *)St09_watch_spawn_pairs = -1;
    St09_watch_first_spawn_id = 0xFF;
    switch (((Stage1 *)&Game_stage)->v) {
    case 0:
        Sce_flag_clear(0x630);
        break;
    case 9:
        Sce_flag_clear(0x610);
        break;
    case 14: /* a separate arm: the merged case 9/14 label changes 18 lines and shrinks the function by 8 bytes */
        Sce_flag_clear(0x610);
        break;
    case 19:
        Sce_flag_clear(0x620);
        break;
    case 20:
        Sce_flag_clear(0x609);
        break;
    case 26:
        Sce_flag_clear(0x605);
        break;
    case 29:
        Sce_flag_clear(0x604);
        break;
    }
    r->f08 = 1;
    Stg_watch_update(r);
}

/* MATCHING since m7-fableswarm1 (FUNCTIONAL before); its functest is kept (src/pc/functest/st00_Stg_watch_update.c, its fourth unit). */
extern u32 Pool_class20_in_use, Pool_class60_in_use, Pool_classE0_in_use;
extern u32 Pool_class40_in_use[];
extern u32 St09_watch_prev_class40_mask, St09_watch_prev_class20_mask, St09_watch_prev_class60_mask, St09_watch_prev_classE0_mask;

/* The same function as st00's Stg_watch_update, st13's Stg_watch_update and st1d's Stg_watch_update (identical asm under masking of the relocations; include/ovl/stgwatch.h). Walks the record's watch list (StgWatchArea `list`, the word +0x14; entries StgWatch up to the one whose first halfword is -1) with the pairs of bytes St09_watch_spawn_pairs
 * (a slot number of the entry's targets, a code; the list ends at a code of 0xFF, the first code is St09_watch_first_spawn_id, which is 0xFF for an empty list):
 *   - an entry whose key is the area's `key` (the record's signed byte +0x1C): for each pair whose code names one of the four pad classes and whose bit changed
 *     (set in the copy and different now: the bit 31 - (code & 0x1F)), the flag number at +0x14 of the entry's target record `slot` is set (Sce_flag_set);
 *   - another entry, when the player's cell is inside its box ((x >> 9) - x0 below w, same for z): the area's `current` (the record's word +0x18) = the entry's address and
 *     its byte +8 = 2 and, unless byte +0x1C is -1 or St09_watch_first_spawn_id is 0xFF, for each pair of a class: the object Nearobj_lookup_id(code) is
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
                    if (key != -1 && (slot = St09_watch_spawn_pairs, St09_watch_first_spawn_id != 0xFF)) {
                        code = slot + 1; /* PS1-layout: a pair is two bytes (slot, code); `code` walks the code bytes */
                        do {
                            switch (Pool_class_of_id(*code)) {
                            case 0x20: {
                                StgRec *object = (StgRec *)Nearobj_lookup_id(*code);

                                work_b = (Pool_class20_in_use ^ St09_watch_prev_class20_mask) & St09_watch_prev_class20_mask;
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

                                work_b = (Pool_class40_in_use[0] ^ St09_watch_prev_class40_mask) & St09_watch_prev_class40_mask;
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

                                work_b = (Pool_class60_in_use ^ St09_watch_prev_class60_mask) & St09_watch_prev_class60_mask;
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

                                work_b = (Pool_classE0_in_use ^ St09_watch_prev_classE0_mask) & St09_watch_prev_classE0_mask;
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
            } else if (slot = St09_watch_spawn_pairs, St09_watch_first_spawn_id != 0xFF) {
                code = slot + 1; /* PS1-layout: as above */
                do {
                    switch (Pool_class_of_id(*code)) {
                    case 0x20:
                        work_b = (Pool_class20_in_use ^ St09_watch_prev_class20_mask) & St09_watch_prev_class20_mask;
                        work_a = *code & 0x1F;
                        if ((work_b & ((1u << 31) >> work_a)) != 0) {
                            Sce_flag_set(*(u32 *)(PS1_P(u8, ent->targets) + (s8)*slot * 24 + 0x14));
                        }
                        code += 2;
                        break;
                    case 0x40:
                        work_b = (Pool_class40_in_use[0] ^ St09_watch_prev_class40_mask) & St09_watch_prev_class40_mask;
                        work_a = *code & 0x1F;
                        if ((work_b & ((1u << 31) >> work_a)) != 0) {
                            Sce_flag_set(*(u32 *)(PS1_P(u8, ent->targets) + (s8)*slot * 24 + 0x14));
                        }
                        code += 2;
                        break;
                    case 0x60:
                        work_b = (Pool_class60_in_use ^ St09_watch_prev_class60_mask) & St09_watch_prev_class60_mask;
                        work_a = *code & 0x1F;
                        if ((work_b & ((1u << 31) >> work_a)) != 0) {
                            Sce_flag_set(*(u32 *)(PS1_P(u8, ent->targets) + (s8)*slot * 24 + 0x14));
                        }
                        code += 2;
                        break;
                    case 0xE0:
                        work_b = (Pool_classE0_in_use ^ St09_watch_prev_classE0_mask) & St09_watch_prev_classE0_mask;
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
    St09_watch_prev_class20_mask = Pool_class20_in_use;
    St09_watch_prev_class40_mask = Pool_class40_in_use[0];
    St09_watch_prev_class60_mask = Pool_class60_in_use;
    St09_watch_prev_classE0_mask = Pool_classE0_in_use;
}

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
#define SPAWN_RECORD()      \
    pair[1] = code;         \
    pair[0] = i;            \
    pair += 2
#define OW(o, off) (*(u32 *)((o) + (off)))
#define OH(o, off) (*(u16 *)((o) + (off)))
u8 *Pool_take_class20_actor(void);
u8 *Pool_take_class40_actor(void);
u8 *Pool_take_class60_actor(void);
u8 *Pool_take_classE0_object(void);
/* Walks the entry list of the header whose pointer is the word at +0x18 (header list field) until an entry has id -1. Entries whose Sce_flag_test(flag) is 0 ask for a record from Pool_take_class20_actor (cls 0x20), Pool_take_class40_actor (0x40), Pool_take_class60_actor (0x60) or Pool_take_classE0_object (0xE0) and, when they get one, fill it in; other cls values are skipped. Afterwards the byte pair St09_watch_spawn_pairs/St09_watch_first_spawn_id = -1/0xFF, bytes +0x1C and +0x1D = the header's h2 and h0, and f08 = 1. */
void Stg_watch_spawn_list(StgRec *r) {
    /* PS1-layout: the word +0x18 and the bytes 0x1C and 0x1D of the record */
    s32 i = 0;
    StgSpawnHdr *hdr = PS1_P(StgSpawnHdr, *(u32 *)((u8 *)r + 0x18)); /* PS1-layout */
    StgSpawnEnt *e = PS1_P(StgSpawnEnt, hdr->list);
    u8 *pair = St09_watch_spawn_pairs;
    u8 *w = (u8 *)r + 0x14;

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
    r->f08 = 1;
}

extern u32 St09_tile_trigger_handlers[];

/* The tile-node view of a floor-trigger / door record (file-local, m7-subrec78): the map tile under the object and the tile's own stage-entry
 * node, both set by Stg_tile_trigger_init; the restore states put that node back on the tile. The words are signed as the restore states'
 * raw views read them; +0x30 (the node set while the trigger is open) has no second reader through a parameter register and stays padding. */
typedef struct {
    u8 pad00[0x2C];
    s32 node;     /* 0x2C: the tile's own stage-entry node (STAGE_IDX[cell].node at set-up) */
    u8 pad30[0x14];
    s32 cell;     /* 0x44: the map tile index under the object (Map_cell_tile of f38) */
} St09TileNodeRec;
PS1_LAYOUT(St09TileNodeRec, 0x48);

/* Per-frame update of the floor trigger (kind table st09 St09_pool_E0_handlers; its state table St09_tile_trigger_handlers holds Stg_tile_trigger_wait): runs
 * the state, clears f00 mask 0x02 for kind 0xA (handing the word +0x30 to the stage entry table as the node of entry +0x44) and,
 * with scene flag 0x606, for kind 0x17. Unless scene flag 0x7B0 is set it tints the trigger 0x2404040 when the player's screen
 * point lies past its edge line, else 0x808080 (word +0x40). */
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
    /* PS1-layout: the words at 0x30 (the entry's new node) and 0x44 (the entry index) of the record */
    u32 *w = (u32 *)obj;

    PS1_FN(StgFn, St09_tile_trigger_handlers[obj->f08])(obj);
    if (obj->f0D == 0xA) {
        obj->f00 &= 0xFD;
        ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[w[17]].node = w[12];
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

void Table_lookup_entry_stage(u8 *, u8 *);
s32 Map_cell_tile(s16 *);
s32 Stage_hed_find_node(s32);
/* State 0 of the floor trigger's state table (st09 St09_tile_trigger_handlers; run by Stg_tile_trigger_update): sets f00 mask 0x06, builds its
 * Y-turned matrix at +0x18 (f0C << 10), takes the map tile under it (Map_cell_tile, word +0x44), saves that tile's stage-entry
 * node (+0x2C) and the alternate node Stage_hed_find_node gives (+0x30), then goes to Stg_tile_trigger_wait. */
void Stg_tile_trigger_init(StgRec *r) {
    /* PS1-layout: the words at 0x18..0x30 and 0x44 of the record */
    s32 *w = (s32 *)r;
    r->f00 |= 6;
    Table_lookup_entry_stage((u8 *)r, &r->f03);
    w[6] = 0x1000;
    w[7] = 0;
    w[8] = 0x1000;
    w[9] = 0;
    w[10] = 0x1000;
    RotMatrixY((s32)((u32)(s32)r->f0C << 10), (MATRIX *)&w[6]);
    w[17] = Map_cell_tile((s16 *)&r->f38);
    r->f08 += 1;
    w[11] = ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[w[17]].node;
    w[12] = Stage_hed_find_node(*PS1_KUSEG_P(s32, w[11] & PSX_TAG_ADDR_MASK) & ~0x1000);
}

extern u32 Effect_sprite_queue[];
extern u8 St09_tile_trigger_sprite_red_levels[];

/* A state handler of a stage-object record. Event 0x7B1 set, the tile of the player's point (Map_cell_tile) equal to the word +0x44 and the flag
 * 0x7E0 + (signed byte +0xD) clear: state byte +8 = 2, +0xB = 0x10, event 0x7B2 and the sound/effect 0x105 at the record's point (+0x38). Then, with the
 * signed byte +0xD equal to 4, the byte +3 non-zero and the event 0x7E1 set: a 0x28-byte effect record is taken from the primitive buffer (scratchpad 0x70) and
 * queued in Effect_sprite_queue (count Effect_sprite_queue_count, drawn by Effect_draw_queued_sprites): its word +4 is St09_tile_trigger_sprite_red_levels[byte +9] | 0x2E000000 (byte +9 counted up modulo 16), +8 and +0x10 the
 * corner (0x4F80, -0x216, 0x2BF0) as two words, +0xC colour 0x3EC0E0E0, +0x14 0x25E0FF, +0x18 0x20, +0x1C 0xFFE0, +0x20 0, +0x24 0xFFFF. The upper half of the
 * word at +0x10 (bytes +0x12 and +0x13) is stack residue in the original, which never writes the corner's fourth halfword; it is 0 on the host. Same function as st00 Stg_tile_trigger_wait. */
typedef struct {
    u32 w0, w4, w8, wC, w10, w14, w18, w1C, w20, w24;
} Fx28; /* PS1-layout: the 0x28-byte effect record of Effect_sprite_queue */
STATIC_ASSERT(sizeof(Fx28) == 0x28, fx28_size);

/* FAKEMATCH(ps1-split, frame-pad, carry-temp, edited body): the corner's x/y pair is read as one word (PS1_GET_HALF_PAIR_WORD) and its z halfword is stored into a word whose upper half the original leaves unset (PS1_SET_WORD_HALF, PS1_RESIDUE; R1/R2, user 2026-11-19); the frame is 48 bytes larger than the C needs (pad local, refused for MATCHING 2026-11-07); z_word loads corner.vz_word early, is held across the six packet-field stores (wC, w1C, w24, w14, w18, w20) and is used only for the final p->w10 store (a carry temp, [M15]/[M39], refused 2026-11-02; [P3] carry-temp class). Functest: st09_Stg_tile_trigger_wait. */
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
        PS1_ORDER(); /* the record may lie on the count word: byte +9 is loaded after the count store */
        t = rec->f09;
        x = St09_tile_trigger_sprite_red_levels[t];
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

/* Matrix step: writes the diagonal 0x1000 words and zeros at +0x18..+0x28, sets the halfword at +0x18 to f0B << 8, calls RotMatrixY with f0C << 10 on it, then decrements f0B. When f0B reaches 0: f08 += 1, f00 &= 0xFD, Sound_queue_command(0x185, 0, 0), Sce_flag_clear(0x7B2), and STAGE_IDX[word +0x44].node = word +0x30. */
void Stg_tile_trigger_open(StgRec *door) {
    /* PS1-layout: the matrix words at 0x18..0x28 and the words at 0x30 and 0x44 of the record */
    s32 *record_words = (s32 *)door;

    record_words[6] = 0x1000; /* matching: word-wise matrix initialization in this store order (typed matrix component stores, including the alignment halfword, change ten listing lines and add twenty bytes) */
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

/* If Sce_flag_test(0x7B0) is set and 0x7B1 is clear, or if 0x7B0 is clear and word +0x44 differs from Map_cell_tile(Player_work_pos): f0B = 0x10, identity matrix at +0x18 with RotMatrixY(f0C << 10), f08 += 1, f00 |= 2, Sce_flag_set(0x7B2), Sound_queue_command_at(0x106, &f38). The second case also calls Sce_flag_clear(0x7B1). */
void Stg_tile_trigger_start_close(StgRec *r) {
    if (Sce_flag_test(0x7B0U) != 0) {
        if (Sce_flag_test(0x7B1U) == 0) {
            /* u8 kept: widening `n` to u32/s32 gives 4 differing lines (formlint) */
            u8 n;
            s32 rot;

            r->f0B = 0x10;
            STG_SET_HALF_PAIR(r->pos.z, r->pos.w, 0x1000, 0);
            r->f20 = 0x1000;
            r->f28 = 0x1000;
            n = (r->f08 + 1);
            rot = r->f0C;
            r->f1C = 0;
            r->f24 = 0;
            r->pos.z = 0;
            r->f08 = n;
            RotMatrixY((s32)((u32)rot << 10), (MATRIX *)((u8 *)r + 0x18) /* PS1-layout */);
            r->f00 = (r->f00 | 2);
            Sce_flag_set(0x7B2U);
            Sound_queue_command_at(0x106, &r->f38);
        }
    } else if (*(s32 *)((u8 *)r + 0x44) /* PS1-layout */ != Map_cell_tile(Player_work_pos)) {
        /* u8 kept: widening `n` to u32/s32 gives 4 differing lines (formlint) */
        u8 n;
        s32 rot;

        r->f0B = 0x10;
        STG_SET_HALF_PAIR(r->pos.z, r->pos.w, 0x1000, 0);
        r->f20 = 0x1000;
        r->f28 = 0x1000;
        n = (r->f08 + 1);
        rot = r->f0C;
        r->f1C = 0;
        r->f24 = 0;
        r->pos.z = 0;
        r->f08 = n;
        RotMatrixY((s32)((u32)rot << 10), (MATRIX *)((u8 *)r + 0x18) /* PS1-layout */);
        r->f00 = (r->f00 | 2);
        Sce_flag_set(0x7B2U);
        Sound_queue_command_at(0x106, &r->f38);
        Sce_flag_clear(0x7B1U);
    }
}

/* State 4 of the floor trigger's state table (st09 St09_tile_trigger_handlers): grows its X scale back from 0 to 0x1000 over 0x10 frames (the
 * halfword +0x18 = (0x10 - f0B) << 8, Y-turned by f0C << 10), the reverse of state 2's shrink; at the end goes to f08 5, plays
 * sound 0x186 and clears scene flag 0x7B2
 * (Sce_flag_clear). docs/emulator.md calls the object a door. */
void Stg_tile_trigger_close(StgRec *door) {
    /* PS1-layout: the matrix words at 0x18..0x28 of the record */
    s32 *record_words = (s32 *)door;

    record_words[6] = 0x1000; /* matching: word-wise matrix initialization in this store order (typed matrix component stores, including the alignment halfword, change ten listing lines and grow the function from 156 to 176 bytes) */
    record_words[8] = 0x1000;
    record_words[10] = 0x1000;
    record_words[7] = 0;
    record_words[9] = 0;
    *(s16 *)&record_words[6] = (u32)(0x10 - door->f0B) << 8;
    RotMatrixY((s32)((u32)(s32)door->f0C << 10), (MATRIX *)&record_words[6]);
    door->f0B -= 1;
    if (door->f0B == 0) {
        door->f08 += 1;
        Sound_queue_command(0x186, 0, 0);
        Sce_flag_clear(0x7B2);
    }
}

/* STAGE_IDX[word +0x44].node = word +0x2C; f08 = 0. */
void Stg_tile_trigger_restore_node(StgRec *door) {
    ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[((St09TileNodeRec *)door)->cell].node = ((St09TileNodeRec *)door)->node;
    door->f08 = 0;
}

extern u32 St09_shootable_object_handlers[];

/* The per-frame call slot of the shootable object (the twin of st00's): runs its row handler St09_shootable_object_handlers[f08] (row 0 Stg_shootable_object_init,
 * row 1 Stg_shootable_object_frame_update) with the record, then clears the hit word f30 so each frame's damage starts from nothing. */
void Stg_shootable_object_update(ObjHdr *h) {
    StgRec *r = (StgRec *)h;
    PS1_FN(StgFn, St09_shootable_object_handlers[r->f08])(r);
    r->f30 = 0;
}

void Stg_shootable_object_frame_update(StgRec *);

/* Init: identity matrix at +0x18 with words +0x2C, +0x30 and +0x34 cleared, f00 |= 6, Table_lookup_entry_stage on the record, f40 = 0x808080, halfword +0x2C = 0xE, f08 = 1, f09 = 0, state at +0x0B = 0, f44 = 0x22 if the high nibble of f03 is set, otherwise 0xA0, f46 = f38.w, words +0x30 and +0x34 = 0, then calls Stg_shootable_object_frame_update. */
void Stg_shootable_object_init(StgRec *r) {
    /* PS1-layout: the words at 0x30/0x34 through a pointer to 0x2C taken up front (a plain f30/f34 store takes another register) */
    u32 *tail = (u32 *)((u8 *)r + 0x2C);
    STG_SET_HALF_PAIR(r->pos.z, r->pos.w, 0x1000, 0);
    r->f1C = 0;
    r->f20 = 0x1000;
    r->f24 = 0;
    r->f28 = 0x1000;
    r->f2C = 0;
    r->f30 = 0;
    r->f34 = 0;
    r->f00 |= 6;
    Table_lookup_entry_stage((u8 *)r, NULL);
    r->f40 = 0x808080;
    *(u16 *)&r->f2C = 0xE;
    r->f08 = 1;
    r->f09 = 0;
    ((StgStateHw *)r)->state_f0B = 0;
    if (r->f03 & 0xF0) {
        r->vel_x = 0x22;
    } else {
        r->vel_x = 0xA0;
    }
    r->vel_y = r->f38.w;
    tail[1] = 0;
    tail[2] = 0;
    Stg_shootable_object_frame_update(r);
}

s32 Stg_shootable_object_take_hit(StgRec *);
extern u32 St09_shootable_object_mode_handlers[];
extern s32 St09_shootable_nearobj_entry_values[];
extern s32 St09_shootable_nearobj_shape_flags[];

/* Per-frame: halfword +0x2C holds flags, halfword +0x2E gets rand() (after the first test). Mask 8 of the flags resets f40 to 0x808080 (before the rand); mask 2 calls Stg_shootable_object_take_hit. Dispatches St09_shootable_object_mode_handlers[f09]. If f00 mask 0x01 is still set: calls Hit_queue_test(record, 5, -1, 0) unless f09 is 1, and when f00 mask 0x01 is still set after that and mask 4 of the flags is set calls Nearobj_append_single at f38 with y lowered by 0x80 (restored afterwards), using St09_shootable_nearobj_shape_flags and St09_shootable_nearobj_entry_values indexed by f03 >> 4. */
void Stg_shootable_object_frame_update(StgRec *r) {
    u16 *flags = (u16 *)((u8 *)r + 0x2C); /* PS1-layout: the halfwords at 0x2C and 0x2E */
    if (flags[0] & 8) {
        r->f40 = 0x808080;
    }
    flags[1] = rand();
    if (flags[0] & 2) {
        Stg_shootable_object_take_hit(r);
    }
    PS1_FN(StgFn, St09_shootable_object_mode_handlers[r->f09])(r);
    if (r->f00 & 1) {
        /* f09 is read again after the handler call (a cached local changes 19 lines) */
        if (r->f09 != 1) {
            Hit_queue_test((u8 *)r, 5, -1, 0U);
        }
        if ((r->f00 & 1) && (flags[0] & 4)) {
            r->f38.y = r->f38.y - 0x80;
            /* f03 is read for each table index (a cached local changes 17 lines and shrinks the function from 348 to 336 bytes) */
            Nearobj_append_single((u8 *)r + 0x38 /* PS1-layout */, 0xA0, 0, St09_shootable_nearobj_shape_flags[r->f03 >> 4], r->f01, (u8 *)r + 0x30 /* PS1-layout */, St09_shootable_nearobj_entry_values[r->f03 >> 4], 0, 0x80);
            r->f38.y = r->f38.y + 0x80;
        }
    }
}

/* Hands the record `rec` back to the 0x50-byte actor pool at Pool_classE0_records: one call of Pool_defer_classE0_free, which marks its slot for deferred release (a pending bit, masked by the in-use word) and clears its first byte; Pool_flush_pending_frees frees the slot later. */
void St09_defer_classE0_free_8D98(StgRec *rec) {
    Pool_defer_classE0_free((u8 *)rec);
}

/* Slot 0 of the shootable object table St09_shootable_object_mode_handlers returns without updating the record. */
void St09_idle_shootable_object_0(StgRec *r) {}

void Contact_clear_carry_links(s32 arg0);
extern VECTOR St09_shootable_die_scale[1];

/* State handler that spawns a kind-5 effect from f38, then counts down before
 * fading f40 and scaling the matrix with growing St09_shootable_die_scale components. At count 5
 * it releases the record; f03 and the flag pair select effects and scene-flag writes.
 * The stage object is unidentified, so its function and flag fields keep their names. */
/* FAKEMATCH(ps1-split, D7, edited body): the low half of f2C cleared through PS1_AND_WORD_LO_U16 and its high half read through PS1_GET_WORD_HI_U16 (R1, user 2026-11-19); the &f2C pointer is formed at entry and used after the calls (D7, refused 2026-11-02). Functest st09_Stg_shootable_object_die. */
void Stg_shootable_object_die(StgRec *rec) {
    u32 *p2C = &rec->f2C;
    u32 hit_kind;
    StgFx *effect;
    s32 scale;

    switch (rec->state) {
    case 0:
        rec->state = 1;
        rec->f0C = 1;
        rec->f40 = 0x808080;
        PS1_AND_WORD_LO_U16(rec->f2C, 0xFFF7);
        Contact_clear_carry_links(PS1_A(rec));
        effect = (StgFx *)Pool_take_small_effect();
        if (effect != NULL) {
            effect->flag = 5;
            effect->kind = 0x80;
            effect->f3 = 0x42;
            effect->pos = rec->f38;
            effect->pos.y -= 0x80;
        }
        /* fall through */
    case 1:
        rec->f0C -= 1;
        if (rec->f0C != 0) {
            return;
        }
        rec->state = 2;
        rec->f0C = 1;
        rec->f40 = 0x2E808080;
        /* fall through */
    case 2:
        rec->f0C += 1;
        if (rec->f0C == 5) {
            Pool_defer_classE0_free((u8 *)rec);
            hit_kind = rec->f03 & 0xF;
            if (hit_kind == 1) {
                Stage_pickup_drop_row(rec, &rec->f38, 2);
                Sce_flag_set(rec->vel_y);
                return;
            }
            if (hit_kind == 2) {
                Sce_flag_set(rec->vel_y);
            }
            Stage_pickup_drop_row(rec, &rec->f38, PS1_GET_WORD_HI_U16(*p2C) & 1);
            return;
        }
        rec->f40 += 0xFFDFDFE0;
        /* The original addu wraps the growing component at 32 bits. */
        scale = (s32)((u32)St09_shootable_die_scale[0].vx + (u32)(rec->f0C * 0x14));
        St09_shootable_die_scale[0].vx = scale;
        St09_shootable_die_scale[0].vz = scale;
        St09_shootable_die_scale[0].vy = scale;
        ScaleMatrix((MATRIX *)((u8 *)rec + 0x18), St09_shootable_die_scale); /* PS1-layout */
        break;
    }
}

/* Returns 1. When f30 & 0x00FFFFFF (damage) is nonzero: with mask 0x1C000000 of f30 set, f44 -=
 * damage; at f44 <= 0 sets f09 = 1, zeroes the halfword over state and f0B, clears mask 0x0002 of
 * the halfword at f2C and calls Sound_queue_command_at(0xA2, &f38), else Sound_queue_command_at(0xA0, &f38); then
 * f40 = 0x00FFFFFF in both cases. Without that mask: Sound_queue_command_at(0xA3, &f38). */
s32 Stg_shootable_object_take_hit(StgRec *r) {
    s32 hit = r->f30;
    s32 dmg = hit & 0x00FFFFFF;
    if (dmg != 0) {
        if (hit & 0x1C000000) {
            r->vel_x -= dmg;
            if (r->vel_x <= 0) {
                r->f09 = 1;
                ((StgStateHw *)r)->state_f0B = 0;
                *(u16 *)&r->f2C &= 0xFFFD;
                Sound_queue_command_at(0xA2, &r->f38);
            } else {
                Sound_queue_command_at(0xA0, &r->f38);
            }
            r->f40 = 0x00FFFFFF;
        } else {
            Sound_queue_command_at(0xA3, &r->f38);
        }
    }
    return 1;
}

void Stg_spawn_pass_class21(void);
extern u32 St09_door_squash_object_states[];

/*
 * Per-frame step of a stage object (st09; the shape of st13 Stg_obj_squash_run and st14 Stg_obj_squash_run, with another edge point and angle) with a state table St09_door_squash_object_states (indexed by the byte at +0x08).
 * When the byte at +0x03 is 0xFF it calls Stg_spawn_pass_class21 and Pool_defer_classE0_free(obj) and returns. Otherwise it runs the state handler and, unless scene flag 0x7B0 is set, sets
 * the colour word at +0x40: it projects three points (the player's Player_work_pos, an edge point at (0x100, 0, 0)
 * turned by the angles at +0x0C and +0x03 and moved by the position at +0x38, and that position itself), tests where the player's projection lies against the other two (by depth, then by screen x) and stores 0x2404040 when the test says
 * "behind", else 0x808080. Class 0x21's handler (St09_pool_E0_handlers[0x21]): the squash/regrow tile object of Stg_obj_squash_run, whose handlers its
 * state table shares (St09_door_squash_object_states[3] Stg_obj_regrow_start_on_flags_E5CC, [4] Stg_obj_regrow_x_E5CC).
 */
void St09_obj_squash_run_E5CC(ObjHdr *h) {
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

    if (obj->f03 == 0xFF) {
        Stg_spawn_pass_class21();
        Pool_defer_classE0_free((u8 *)obj);
        return;
    }
    PS1_FN(StgFn, St09_door_squash_object_states[obj->f08])(obj);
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
                /* matching form: scr_c.vx is read twice, not cached; caching it in a local changes 12 listing lines (756 -> 748 B) */
                if ((scr_a_x < scr_b_x && scr_c.vx < scr_a_x) || (scr_b_x < scr_a_x && scr_a_x < scr_c.vx)) {
                    obj->f40 = 0x2404040;
                    return;
                }
            }
        }
    }
    obj->f40 = 0x808080;
}

/* Slot 0 of the squash object's state table St09_door_squash_object_states: f00 |= 2; f08 += 1. */
void Stg_obj_squash_init_E5CC(StgRec *r) {
    r->f00 |= 2;
    r->f08++;
}

/* If Sce_flag_test(0x7B1) is set and word +0x44 equals Map_cell_tile of the player position: f08 = 2, f0B = 0x10, Sce_flag_set(0x7B2), Sound_queue_command_at(0x105, &f38). */
void Stg_door_open_on_flag_7B1_at_tile(StgRec *r) {
    /* unused frame slot shared with the sibling functions Stg_door_open_on_flag_7B1_at_tile_b (in this unit): the same 80 B frame, registers saved at sp+72/76, unused local area sp+16..71 */
    s32 pad[14]; /* unused: the original frame is larger than the locals need */

    if ((Sce_flag_test(0x7B1U) != 0) && (((StgRecWords *)r)->w44 == Map_cell_tile((s16 *)&((PL_WORK *)Player_work)->pos))) { /* PS1-layout: word over f44/f46 */
        r->f08 = 2;
        r->f0B = 0x10;
        Sce_flag_set(0x7B2U);
        Sound_queue_command_at(0x105, &r->f38);
    }
}

/* Matrix step: writes the diagonal 0x1000 words and zeros at +0x18..+0x28, sets the halfword at +0x18 to f0B << 8, calls RotMatrixY with f0C << 10 on it, then decrements f0B. When f0B reaches 0: f08 += 1, f00 &= 0xFD, Sound_queue_command(0x185, 0, 0), Sce_flag_clear(0x7B2), and STAGE_IDX[word +0x44].node = word +0x30. */
void Stg_obj_squash_x_hide_E5CC(StgRec *door) {
    /* PS1-layout: the matrix words at 0x18..0x28 and the words at 0x30 and 0x44 of the record */
    s32 *record_words = (s32 *)door;

    record_words[6] = 0x1000; /* matching: word-wise matrix initialization in this store order (typed matrix component stores, including the alignment halfword, change ten listing lines and add twenty bytes) */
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

/* Same body as Stg_tile_trigger_start_close: if Sce_flag_test(0x7B0) is set and 0x7B1 is clear, or if 0x7B0 is clear and word +0x44 differs from Map_cell_tile(Player_work_pos): f0B = 0x10, identity matrix at +0x18 with RotMatrixY(f0C << 10), f08 += 1, f00 |= 2, Sce_flag_set(0x7B2), Sound_queue_command_at(0x106, &f38). The second case also calls Sce_flag_clear(0x7B1). */
void Stg_obj_regrow_start_on_flags_E5CC(StgRec *r) {
    if (Sce_flag_test(0x7B0U) != 0) {
        if (Sce_flag_test(0x7B1U) == 0) {
            /* u8 kept: widening `n` to u32/s32 gives 4 differing lines (formlint) */
            u8 n;
            s32 rot;

            r->f0B = 0x10;
            STG_SET_HALF_PAIR(r->pos.z, r->pos.w, 0x1000, 0);
            r->f20 = 0x1000;
            r->f28 = 0x1000;
            n = (r->f08 + 1);
            rot = r->f0C;
            r->f1C = 0;
            r->f24 = 0;
            r->pos.z = 0;
            r->f08 = n;
            RotMatrixY((s32)((u32)rot << 10), (MATRIX *)((u8 *)r + 0x18) /* PS1-layout */);
            r->f00 = (r->f00 | 2);
            Sce_flag_set(0x7B2U);
            Sound_queue_command_at(0x106, &r->f38);
        }
    } else if (*(s32 *)((u8 *)r + 0x44) /* PS1-layout */ != Map_cell_tile(Player_work_pos)) {
        /* u8 kept: widening `n` to u32/s32 gives 4 differing lines (formlint) */
        u8 n;
        s32 rot;

        r->f0B = 0x10;
        STG_SET_HALF_PAIR(r->pos.z, r->pos.w, 0x1000, 0);
        r->f20 = 0x1000;
        r->f28 = 0x1000;
        n = (r->f08 + 1);
        rot = r->f0C;
        r->f1C = 0;
        r->f24 = 0;
        r->pos.z = 0;
        r->f08 = n;
        RotMatrixY((s32)((u32)rot << 10), (MATRIX *)((u8 *)r + 0x18) /* PS1-layout */);
        r->f00 = (r->f00 | 2);
        Sce_flag_set(0x7B2U);
        Sound_queue_command_at(0x106, &r->f38);
        Sce_flag_clear(0x7B1U);
    }
}

/* Decrements f0B; at 0: f08 += 1, Sound_queue_command(0x186, 0, 0), Sce_flag_clear(0x7B2). Then the matrix at +0x18 gets the diagonal 0x1000, zeros, halfword +0x18 = (0x10 - f0B) << 8, and RotMatrixY with f0C << 10. */
void Stg_obj_regrow_x_E5CC(StgRec *r) {
    r->f0B = r->f0B - 1;
    if (r->f0B == 0) {
        r->f08++;
        Sound_queue_command(0x186, 0, 0);
        Sce_flag_clear(0x7B2U);
    }
    /* word stores into the matrix at +0x18 (diagonal 0x1000), then the first halfword rewritten: kept as the original does */
    STG_SET_HALF_PAIR(r->pos.z, r->pos.w, 0x1000, 0);
    r->f20 = 0x1000;
    r->f28 = 0x1000;
    *(u32 *)((u8 *)r + 0x1C) = 0; /* PS1-layout */
    r->f24 = 0;
    r->pos.z = (u32)(0x10 - r->f0B) << 8;
    RotMatrixY((u32)(s32)r->f0C << 0xA, (MATRIX *)((u8 *)r + 0x18) /* PS1-layout */);
}

/* STAGE_IDX[word +0x44].node = word +0x2C; f08 = 0. */
void Stg_tile_trigger_restore_node_2(StgRec *door) {
    ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[((St09TileNodeRec *)door)->cell].node = ((St09TileNodeRec *)door)->node;
    door->f08 = 0;
}

extern u8 D_800C1B8E[];
extern StgSpawnMap St09_class21_spawn_maps[];
#ifdef NON_MATCHING
extern u16 St09_class21_spawn_offsets[];

/* PC form tested by src/pc/functest/stg_spawn_pass.c. Omits the unused stack copy of the tile position.
 * The stage spawn pass in the shape of st0e Stg_spawn_pass and st1a Stg_spawn_pass (include/ovl/stgspawnpass.h), but NOT the st13/st14/st1d body: the objects differ. When the table St09_class21_spawn_maps
 * has an entry for the stage and entry point (Game_stage, D_800C1B61), it walks the tiles of the scratchpad window (x from TILEWIN_X0 to X1, y from Y0 to Y1) and, for each tile index > 0,
 * the entry's list of spawn rows (ended by a row whose head word is 0). Each row whose key word equals the first word of the tile's node makes two objects (class 0x21, state 5): the
 * object's index k (0, 1) is its f03, and the whole byte kind[k] of the row is its f0C, the turn (a signed byte, in quarters). The position is the tile's plus the row's offsets plus the pair
 * of the table St09_class21_spawn_offsets at the byte offset 4 * f03 + 8 * f0C (st13 indexes it by the turn alone), with the matrix at +0x18 turned about Y. The counter D_800C1B8E is bumped once per row,
 * and the running count goes into each object's f0D. */
void Stg_spawn_pass_class21(void) {
    StgSpawnMap *m;
    StgSpawnRow *row;
    StgRec *o;
    s16 *tiles;
    u32 rows = 0;
    s32 found = 0;
    s32 x, y, x0, y0, x1, y1, k, cnt, cell, off, nodekey;

    for (m = St09_class21_spawn_maps; m->stage != 0xFF; m++) {
        if (Game_stage[0] == m->stage && D_800C1B61[0] == m->entry) {
            rows = m->rows;
            found = 1;
            break;
        }
    }
    if (found) {
        cnt = D_800C1B8E[0];
        y0 = TILEWIN_Y0;
        y1 = TILEWIN_Y1;
        x0 = TILEWIN_X0;
        x1 = TILEWIN_X1;
        for (y = y0; y < y1; y++) {
            for (x = x0; x < x1; x++) {
                tiles = PS1_P(s16, TILEWIN_MAP);
                cell = tiles[(y - y0) * TILEWIN_WIDTH + (x - x0)];
                if (cell <= 0)
                    continue;
                off = cell * 12;
                nodekey = *PS1_P(s32, IDX_TILE_NODE(off));
                row = PS1_P(StgSpawnRow, rows);
                do {
                    if (row->key == (u32)nodekey) {
                        for (k = 0; k < 2; k++) {
                            o = (StgRec *)Pool_take_classE0_object();
                            if (o == NULL)
                                continue;
                            o->f00 = 5;
                            o->f02 = 0x21;
                            o->f03 = k;
                            Table_lookup_entry_stage((u8 *)o, (u8 *)o + 3); /* PS1-layout: the address of f03 as a byte pointer */
                            o->f0D = cnt;
                            o->f0C = row->kind[k];
                            o->f38.x = St09_class21_spawn_offsets[o->f03 * 2 + o->f0C * 4] + IDX_TILE_X(off) + row->dx;
                            o->f38.z = St09_class21_spawn_offsets[o->f03 * 2 + o->f0C * 4 + 1] + IDX_TILE_Z(off) + row->dz;
                            o->f38.y = IDX_TILE_Y(off) + row->dy;
                            *(s32 *)((u8 *)o + 0x18) /* PS1-layout */ = 0x1000;
                            o->f1C = 0;
                            o->f20 = 0x1000;
                            o->f24 = 0;
                            o->f28 = 0x1000;
                            RotMatrixY((u32)(s32)o->f0C << 10, (MATRIX *)((u8 *)o + 0x18) /* PS1-layout */);
                            *(s32 *)((u8 *)o + 0x44) /* PS1-layout: a word over f44/f46 */ = cell;
                            o->f2C = IDX_TILE_NODE(off);
                            o->f30 = Stage_hed_find_node(row->head);
                        }
                        cnt++;
                        D_800C1B8E[0]++;
                    }
                    row++;
                } while (row->head != 0);
            }
        }
    }
}
#else
extern StgSpawnTurn St09_class21_spawn_offsets[][2];

/* PS1EXACT(M6/P5): The signed kind can index before the first pair of turn offsets. */
void Stg_spawn_pass_class21(void) {
    s32 row;
    StgRec *obj;
    StgPos tile_pos; /* the tile's IDX position, copied here and never read (the original's dead 8-byte copy to the stack at sp+0x10) */
    s32 found;
    s32 map;
    s32 x0, x1, y0, y1, x, y, which, count, tile_index;
    u32 node_key;
    u32 rows; /* the address of the entry's spawn list (PS1_P); its first value 1 is never followed (a found entry overwrites it, a miss returns) */

    rows = 1;
    found = 0;
    for (map = 0; St09_class21_spawn_maps[map].stage != 0xFF; map++) {
        if (Game_stage[0] == St09_class21_spawn_maps[map].stage && Game_stage[1] == St09_class21_spawn_maps[map].entry) {
            rows = St09_class21_spawn_maps[map].rows;
            found = 1;
            break;
        }
    }
    if (found) {
        count = D_800C1B8E[0];
        y0 = TILEWIN_Y0;
        y1 = TILEWIN_Y1;
        x0 = TILEWIN_X0;
        x1 = TILEWIN_X1;
        for (y = y0; y < y1; y++) {
            for (x = x0; x < x1; x++) {
                tile_index = (PS1_P(s16, TILEWIN_MAP) + (x - x0))[(y - y0) * TILEWIN_WIDTH];
                if (tile_index > 0) {
                    node_key = *PS1_P(u32, IDX_TILES[tile_index].rec.node);
                    row = 0;
                    do {
                        if (PS1_P(StgSpawnRow, rows)[row].key == node_key) {
                            for (which = 0; which < 2; which++) {
                                obj = (StgRec *)Pool_take_classE0_object();
                                if (obj != NULL) {
                                    obj->f00 = 5;
                                    obj->f02 = 0x21;
                                    obj->f03 = which;
                                    Table_lookup_entry_stage((u8 *)obj, &obj->f03);
                                    obj->f0C = PS1_P(StgSpawnRow, rows)[row].kind[which];
                                    obj->f0D = count;
                                    tile_pos = IDX_TILES[tile_index].tile.pos;
                                    obj->f38.x = IDX_TILES[tile_index].rec.a + PS1_P(StgSpawnRow, rows)[row].dx + St09_class21_spawn_offsets[obj->f0C][obj->f03].dx;
                                    obj->f38.z = St09_class21_spawn_offsets[obj->f0C][obj->f03].dz + (IDX_TILES[tile_index].rec.c + PS1_P(StgSpawnRow, rows)[row].dz);
                                    obj->f38.y = IDX_TILES[tile_index].rec.b + PS1_P(StgSpawnRow, rows)[row].dy;
                                    STG_SET_HALF_PAIR(obj->pos.z, obj->pos.w, 0x1000, 0);
                                    obj->f1C = 0;
                                    obj->f20 = 0x1000;
                                    obj->f24 = 0;
                                    obj->f28 = 0x1000;
                                    RotMatrixY((u32)(s32)obj->f0C << 10, (MATRIX *)((u8 *)obj + 0x18) /* PS1-layout */);
                                    STG_SET_HALF_PAIR(obj->vel_x, obj->vel_y, tile_index, 0);
                                    obj->f2C = IDX_TILES[tile_index].rec.node;
                                    obj->f30 = Stage_hed_find_node(PS1_P(StgSpawnRow, rows)[row].head);
                                }
                            }
                            count++;
                            D_800C1B8E[0]++;
                        }
                        row++;
                    } while (PS1_P(StgSpawnRow, rows)[row].head != 0);
                }
            }
        }
    }
}
#endif

void Stg_spawn_pass(void);
extern u32 St09_squash_object_states[];

/* Per-frame. If f03 is 0xFF: calls Stg_spawn_pass and frees the record with Pool_defer_classE0_free. Otherwise dispatches St09_squash_object_states[f08]. While Sce_flag_test(0x7B0) is clear it transforms three points through the GTE (the player position, a point at f38 offset by the matrix-rotated (-0x200, 0, 0) with RotMatrixY(f0C * 0x400 + 0x800), and f38), compares their view and screen coordinates, and sets f40 = 0x2404040 when both comparisons pass. Every other path sets f40 = 0x808080. */
void Stg_obj_squash_run(ObjHdr *h) {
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

    if (obj->f03 == 0xFF) {
        Stg_spawn_pass();
        Pool_defer_classE0_free((u8 *)obj);
        return;
    }
    PS1_FN(StgFn, St09_squash_object_states[obj->f08])(obj);
    if (Sce_flag_test(0x7B0) == 0) {
        edge.vx = -0x200;
        edge.vy = 0;
        edge.vz = 0;
        PS1_RESIDUE(edge.pad); /* never written: gte_lwc2(1, &edge, 4) loads vz with this stack residue */
        /* the identity rotation and its alignment pad, stored as five words (PS1-layout); the nine plain rot.m[i][j] assignments change 14 lines and grow the function from 756 to 772 bytes */
        ((s32 *)&rot)[0] = 0x1000;
        ((s32 *)&rot)[1] = 0;
        ((s32 *)&rot)[2] = 0x1000;
        ((s32 *)&rot)[3] = 0;
        ((s32 *)&rot)[4] = 0x1000;
        RotMatrixY(obj->f0C * 0x400 + 0x800, &rot);
        ApplyMatrix(&rot, &edge, &edge_off);
        edge_off.vx += obj->f38.x;
        edge.vx = edge_off.vx;
        edge_off.vy += obj->f38.y;
        edge.vy = edge_off.vy;
        edge_off.vz += obj->f38.z;
        edge.vz = edge_off.vz;
        gte_ctc2_rt(MEMMAP_PTR(SCRATCHPAD(0x08)));
        gte_ctc2_tr(MEMMAP_PTR(SCRATCHPAD(0x08)));
        gte_lwc2(0, &((PL_WORK *)Player_work)->pos, 0);
        gte_lwc2(1, &((PL_WORK *)Player_work)->pos, 4);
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
                /* matching form: scr_c.vx is read twice, not cached; caching it in a local changes 12 listing lines (756 -> 748 B) */
                if ((scr_a_x < scr_b_x && scr_c.vx < scr_a_x) || (scr_b_x < scr_a_x && scr_a_x < scr_c.vx)) {
                    obj->f40 = 0x2404040;
                    return;
                }
            }
        }
    }
    obj->f40 = 0x808080;
}

/* Slot 0 of the squash object's state table St09_squash_object_states: f00 |= 2; f08 += 1. */
void Stg_obj_squash_init_E914(StgRec *r) {
    r->f00 |= 2;
    r->f08++;
}

/* If Sce_flag_test(0x7B1) is set and word +0x44 equals Map_cell_tile of the player position: f08 = 2, f0B = 0x10, Sce_flag_set(0x7B2), Sound_queue_command_at(0x105, &f38). */
void Stg_door_open_on_flag_7B1_at_tile_b(StgRec *r) {
    /* unused frame slot shared with the sibling functions Stg_door_open_on_flag_7B1_at_tile (in this unit): the same 80 B frame, registers saved at sp+72/76, unused local area sp+16..71 */
    s32 pad[14]; /* unused: the original frame is larger than the locals need */

    if ((Sce_flag_test(0x7B1U) != 0) && (((StgRecWords *)r)->w44 == Map_cell_tile((s16 *)&((PL_WORK *)Player_work)->pos))) { /* PS1-layout: word over f44/f46 */
        r->f08 = 2;
        r->f0B = 0x10;
        Sce_flag_set(0x7B2U);
        Sound_queue_command_at(0x105, &r->f38);
    }
}

/* Matrix step: writes the diagonal 0x1000 words and zeros at +0x18..+0x28, sets the halfword at +0x18 to f0B << 8, calls RotMatrixY with f0C << 10 on it, then decrements f0B. When f0B reaches 0: f08 += 1, f00 &= 0xFD, Sound_queue_command(0x185, 0, 0), Sce_flag_clear(0x7B2), and STAGE_IDX[word +0x44].node = word +0x30. */
void Stg_obj_squash_x_hide_E914(StgRec *door) {
    /* PS1-layout: the matrix words at 0x18..0x28 and the words at 0x30 and 0x44 of the record */
    s32 *record_words = (s32 *)door;

    record_words[6] = 0x1000; /* matching: word-wise matrix initialization in this store order (typed matrix component stores, including the alignment halfword, change ten listing lines and add twenty bytes) */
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

/* Same body as Stg_tile_trigger_start_close: if Sce_flag_test(0x7B0) is set and 0x7B1 is clear, or if 0x7B0 is clear and word +0x44 differs from Map_cell_tile(Player_work_pos): f0B = 0x10, identity matrix at +0x18 with RotMatrixY(f0C << 10), f08 += 1, f00 |= 2, Sce_flag_set(0x7B2), Sound_queue_command_at(0x106, &f38). The second case also calls Sce_flag_clear(0x7B1). */
void Stg_obj_regrow_start_on_flags_E914(StgRec *r) {
    if (Sce_flag_test(0x7B0U) != 0) {
        if (Sce_flag_test(0x7B1U) == 0) {
            /* u8 kept: widening `n` to u32/s32 gives 4 differing lines (formlint) */
            u8 n;
            s32 rot;

            r->f0B = 0x10;
            STG_SET_HALF_PAIR(r->pos.z, r->pos.w, 0x1000, 0);
            r->f20 = 0x1000;
            r->f28 = 0x1000;
            n = (r->f08 + 1);
            rot = r->f0C;
            r->f1C = 0;
            r->f24 = 0;
            r->pos.z = 0;
            r->f08 = n;
            RotMatrixY((s32)((u32)rot << 10), (MATRIX *)((u8 *)r + 0x18) /* PS1-layout */);
            r->f00 = (r->f00 | 2);
            Sce_flag_set(0x7B2U);
            Sound_queue_command_at(0x106, &r->f38);
        }
    } else if (*(s32 *)((u8 *)r + 0x44) /* PS1-layout */ != Map_cell_tile(Player_work_pos)) {
        /* u8 kept: widening `n` to u32/s32 gives 4 differing lines (formlint) */
        u8 n;
        s32 rot;

        r->f0B = 0x10;
        STG_SET_HALF_PAIR(r->pos.z, r->pos.w, 0x1000, 0);
        r->f20 = 0x1000;
        r->f28 = 0x1000;
        n = (r->f08 + 1);
        rot = r->f0C;
        r->f1C = 0;
        r->f24 = 0;
        r->pos.z = 0;
        r->f08 = n;
        RotMatrixY((s32)((u32)rot << 10), (MATRIX *)((u8 *)r + 0x18) /* PS1-layout */);
        r->f00 = (r->f00 | 2);
        Sce_flag_set(0x7B2U);
        Sound_queue_command_at(0x106, &r->f38);
        Sce_flag_clear(0x7B1U);
    }
}

/* Decrements f0B; at 0: f08 += 1, Sound_queue_command(0x186, 0, 0), Sce_flag_clear(0x7B2). Then the matrix at +0x18 gets the diagonal 0x1000, zeros, halfword +0x18 = (0x10 - f0B) << 8, and RotMatrixY with f0C << 10. */
void Stg_obj_regrow_x_E914(StgRec *r) {
    r->f0B = r->f0B - 1;
    if (r->f0B == 0) {
        r->f08++;
        Sound_queue_command(0x186, 0, 0);
        Sce_flag_clear(0x7B2U);
    }
    /* word stores into the matrix at +0x18 (diagonal 0x1000), then the first halfword rewritten: kept as the original does */
    STG_SET_HALF_PAIR(r->pos.z, r->pos.w, 0x1000, 0);
    r->f20 = 0x1000;
    r->f28 = 0x1000;
    *(u32 *)((u8 *)r + 0x1C) = 0; /* PS1-layout */
    r->f24 = 0;
    r->pos.z = (u32)(0x10 - r->f0B) << 8;
    RotMatrixY((u32)(s32)r->f0C << 0xA, (MATRIX *)((u8 *)r + 0x18) /* PS1-layout */);
}

/* STAGE_IDX[word +0x44].node = word +0x2C; f08 = 0. */
void Stg_tile_trigger_restore_node_3(StgRec *door) {
    ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[((St09TileNodeRec *)door)->cell].node = ((St09TileNodeRec *)door)->node;
    door->f08 = 0;
}

extern StgSpawnMap St09_spawn_maps[];
extern StgSpawnTurn St09_spawn_turn_offsets[];

/* For the current stage/entry, walk the scratchpad tile window and spawn two class-0x2F records per matching row.
 * Set their turn, position, matrix and node through the pool, entry lookup and RotMatrixY calls; bump the row count even if allocation fails. */
void Stg_spawn_pass(void) {
    s32 row;
    StgRec *obj;
    StgPos tile_pos; /* the tile's IDX position, copied here and never read (the original's dead 8-byte copy to the stack at sp+0x10) */
    s32 found;
    s32 map;
    s32 x0, x1, y0, y1, x, y, which, count, tile_index;
    u32 node_key;
    u32 rows; /* the address of the entry's spawn list (PS1_P); its first value 1 is never followed (a found entry overwrites it, a miss returns) */

    rows = 1;
    found = 0;
    for (map = 0; St09_spawn_maps[map].stage != 0xFF; map++) {
        if (Game_stage[0] == St09_spawn_maps[map].stage && Game_stage[1] == St09_spawn_maps[map].entry) {
            rows = St09_spawn_maps[map].rows;
            found = 1;
            break;
        }
    }
    if (found) {
        count = D_800C1B8E[0];
        y0 = TILEWIN_Y0;
        y1 = TILEWIN_Y1;
        x0 = TILEWIN_X0;
        x1 = TILEWIN_X1;
        for (y = y0; y < y1; y++) {
            for (x = x0; x < x1; x++) {
                tile_index = (PS1_P(s16, TILEWIN_MAP) + (x - x0))[(y - y0) * TILEWIN_WIDTH];
                if (tile_index > 0) {
                    node_key = *PS1_P(u32, IDX_TILES[tile_index].rec.node);
                    row = 0;
                    do {
                        if (PS1_P(StgSpawnRow, rows)[row].key == node_key) {
                            for (which = 0; which < 2; which++) {
                                obj = (StgRec *)Pool_take_classE0_object();
                                if (obj != NULL) {
                                    obj->f00 = 5;
                                    obj->f02 = 0x2F;
                                    obj->f03 = PS1_P(StgSpawnRow, rows)[row].kind[which] >> 4;
                                    Table_lookup_entry_stage((u8 *)obj, &obj->f03);
                                    obj->f0C = PS1_P(StgSpawnRow, rows)[row].kind[which] & 0xF;
                                    obj->f0D = count;
                                    tile_pos = IDX_TILES[tile_index].tile.pos;
                                    obj->f38.x = IDX_TILES[tile_index].rec.a + PS1_P(StgSpawnRow, rows)[row].dx + St09_spawn_turn_offsets[obj->f0C].dx;
                                    obj->f38.z = St09_spawn_turn_offsets[obj->f0C].dz + (IDX_TILES[tile_index].rec.c + PS1_P(StgSpawnRow, rows)[row].dz);
                                    obj->f38.y = IDX_TILES[tile_index].rec.b + PS1_P(StgSpawnRow, rows)[row].dy;
                                    STG_SET_HALF_PAIR(obj->pos.z, obj->pos.w, 0x1000, 0);
                                    obj->f1C = 0;
                                    obj->f20 = 0x1000;
                                    obj->f24 = 0;
                                    obj->f28 = 0x1000;
                                    RotMatrixY((u32)(s32)obj->f0C << 10, (MATRIX *)((u8 *)obj + 0x18) /* PS1-layout */);
                                    STG_SET_HALF_PAIR(obj->vel_x, obj->vel_y, tile_index, 0);
                                    obj->f2C = IDX_TILES[tile_index].rec.node;
                                    obj->f30 = Stage_hed_find_node(PS1_P(StgSpawnRow, rows)[row].head);
                                }
                            }
                            count++;
                            D_800C1B8E[0]++;
                        }
                        row++;
                    } while (PS1_P(StgSpawnRow, rows)[row].head != 0);
                }
            }
        }
    }
}


u8 *Pool_take_classE0_object_at(s32 arg0);
void Pool_defer_classC0_free(u8 *arg0);
/* Looks for the first non-null Pool_take_classE0_object_at(i) for i from 0x1F down to 0; that record gets byte 0 = 1 and byte 2 = 0. Then calls Pool_defer_classC0_free on the argument. */
void Stg_take_top_classE0_slot_and_free(ObjHdr *obj) {
    s32 i = 0x1F;
    u8 *p;

    do {
        p = Pool_take_classE0_object_at(i);
        if (p != NULL) {
            p[0] = 1;
            p[2] = 0;
            break;
        }
    } while (--i >= 0);
    Pool_defer_classC0_free((u8 *)obj);
}
